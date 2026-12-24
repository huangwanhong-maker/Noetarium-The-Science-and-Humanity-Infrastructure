"""Pure gateway-catchment multi-modal route operator G(A) and time-bucketed horizon cache."""

from __future__ import annotations

import datetime
import math
from dataclasses import dataclass, replace
from typing import Callable, Dict, FrozenSet, List, Optional, Sequence, Tuple

from ..context import ExecutionContext
from .transport import (
    GeoLocation,
    RouteQuery,
    RouteSearchOperator,
    TransportStrategy,
    filter_sufficient_pareto_strategies,
    haversine_km,
)


@dataclass(frozen=True)
class GatewayConnectorSpec:
    site_key: str
    hub_name: str
    bus_operator: str
    bus_duration_hours: float
    bus_fare: int
    inbound_departures: Tuple[float, ...]
    last_outbound_hour: float = 18.5
    taxi_duration_hours: Optional[float] = None
    taxi_total_vehicle_cost: Optional[int] = None
    access_facility_fare: int = 0  # Optional mandatory ropeway/cablecar/lift one-way fare
    hub_lodge_cost: Optional[int] = None  # Optional hotel cost when staying overnight at gateway hub instead of site


@dataclass(frozen=True)
class DirectCorridorSpec:
    origin_key: str
    destination_key: str
    provider_label: str
    mode: str = "transit"
    duration_hours: float = 0.5
    fare: int = 300
    transfers: int = 0
    distance_km: float = 15.0
    earliest_dep_hour: float = 6.5
    latest_dep_hour: float = 20.5
    headway_minutes: int = 30
    fatigue_penalty: float = 0.0
    split_across_travelers: bool = False
    bidirectional: bool = True


@dataclass(frozen=True)
class RoadSegmentEstimate:
    distance_km: float
    drive_hours: float
    polyline: Tuple[Tuple[float, float], ...] = ()


RoadResolverFn = Callable[[GeoLocation, GeoLocation], RoadSegmentEstimate]
FerryPredicateFn = Callable[[GeoLocation, GeoLocation], bool]
NightBusCorridorFn = Callable[[GeoLocation, GeoLocation], bool]
ShinkansenCorridorFn = Callable[[GeoLocation, GeoLocation], bool]


def default_haversine_road_resolver(u: GeoLocation, v: GeoLocation) -> RoadSegmentEstimate:
    geo_km = haversine_km(u, v)
    km = round(geo_km * 1.36, 1)
    hrs = round((geo_km * 1.36) / 54.0, 2)
    return RoadSegmentEstimate(km, hrs, ((u.lat, u.lon), (v.lat, v.lon)))


@dataclass(frozen=True)
class MultiModalRegimeConfig:
    long_haul_km: float = 210.0
    regional_km: float = 80.0
    local_direct_km: float = 45.0
    long_haul_speed_kmh: float = 112.0
    long_haul_fare_per_km: float = 34.0
    long_haul_label: str = "Shinkansen/LtdExp"
    regional_speed_kmh: float = 66.0
    regional_fare_per_km: float = 28.5
    regional_label: str = "JR-RegionalExp"
    local_speed_kmh: float = 46.0
    local_fare_per_km: float = 24.0
    local_label: str = "LocalRail"
    trunk_base_fare: int = 450
    day_curfew_dep_hour: float = 20.5
    day_bus_min_km: float = 140.0
    day_bus_max_dep_hour: float = 17.5
    day_bus_duration_factor: float = 1.16
    day_bus_base_fare: int = 700
    day_bus_fare_per_km: float = 17.5
    day_bus_fatigue_penalty: float = 0.4
    day_bus_label: str = "DayHighwayBus"
    night_bus_min_km: float = 180.0
    night_bus_long_km: float = 480.0
    night_bus_std_dep_hour: float = 23.0
    night_bus_long_dep_hour: float = 22.25
    night_bus_min_stage_hour: float = 16.5
    night_bus_min_travel_hours: float = 7.25
    night_bus_max_travel_hours: float = 9.25
    night_bus_drive_factor: float = 1.25
    night_bus_extra_hours: float = 1.2
    night_bus_base_fare: int = 1200
    night_bus_fare_per_km: float = 15.0
    night_bus_fatigue_penalty: float = 3.2
    night_bus_label: str = "NightBus"
    ferry_surcharge: int = 3800
    ferry_extra_hours: float = 1.8
    rail_transfer_buffer_hours: float = 0.15
    inbound_bus_transfer_buffer_hours: float = 0.15
    taxi_trigger_wait_hours: float = 0.9
    high_elev_feeder_threshold_m: int = 1200
    high_elev_feeder_hours: float = 0.45
    accurate_staged_in_vehicle_hours: bool = False
    stage_overnight_at_hub: bool = False
    max_night_bus_wait_hours: float = 18.0
    non_shinkansen_long_speed_kmh: float = 68.0
    non_shinkansen_long_fare_per_km: float = 29.0
    non_shinkansen_long_label: str = "JR-LtdExp/Local"


class GatewayHorizonMultiModalOperator(RouteSearchOperator):
    """Pure multi-modal route search operator with catchment staging G(A) and injectable road resolver."""

    def __init__(
        self,
        gateway_registry: Optional[Dict[str, GatewayConnectorSpec]] = None,
        enable_night_bus: bool = True,
        enable_last_mile_taxi: bool = True,
        num_travelers: int = 2,
        road_resolver: Optional[RoadResolverFn] = None,
        ferry_predicate: Optional[FerryPredicateFn] = None,
        config: Optional[MultiModalRegimeConfig] = None,
        direct_corridors: Optional[Sequence[DirectCorridorSpec]] = None,
        night_bus_predicate: Optional[NightBusCorridorFn] = None,
        shinkansen_predicate: Optional[ShinkansenCorridorFn] = None,
    ) -> None:
        self.gateways = gateway_registry or {}
        self.enable_night_bus = enable_night_bus
        self.enable_last_mile_taxi = enable_last_mile_taxi
        self.num_travelers = max(1, num_travelers)
        self.road_resolver = road_resolver or default_haversine_road_resolver
        self.ferry_predicate = ferry_predicate
        self.cfg = config or MultiModalRegimeConfig()
        self.night_bus_predicate = night_bus_predicate
        self.shinkansen_predicate = shinkansen_predicate
        self._corridors: Dict[Tuple[str, str], List[DirectCorridorSpec]] = {}
        for c in direct_corridors or ():
            self._corridors.setdefault((c.origin_key, c.destination_key), []).append(c)
            if c.bidirectional:
                rev = replace(c, origin_key=c.destination_key, destination_key=c.origin_key)
                self._corridors.setdefault((rev.origin_key, rev.destination_key), []).append(rev)
        self._road_cache: Dict[Tuple[str, str], RoadSegmentEstimate] = {}

    def _resolve_road(self, u: GeoLocation, v: GeoLocation) -> RoadSegmentEstimate:
        pkey = (u.key, v.key)
        if pkey not in self._road_cache:
            self._road_cache[pkey] = self.road_resolver(u, v)
        return self._road_cache[pkey]

    def _outbound_feeder(self, u: GeoLocation) -> Tuple[Optional[GatewayConnectorSpec], float, int]:
        u_gw = self.gateways.get(u.key)
        if u_gw is not None:
            if (
                not u_gw.inbound_departures
                and u_gw.taxi_duration_hours is not None
                and u_gw.taxi_total_vehicle_cost is not None
            ):
                return (
                    u_gw,
                    u_gw.taxi_duration_hours,
                    int(round(u_gw.taxi_total_vehicle_cost / self.num_travelers)) + u_gw.access_facility_fare,
                )
            return u_gw, u_gw.bus_duration_hours, u_gw.bus_fare + u_gw.access_facility_fare
        out_h = self.cfg.high_elev_feeder_hours if u.elev_m >= self.cfg.high_elev_feeder_threshold_m else 0.0
        return None, out_h, 0

    def _trunk_regime(self, u: GeoLocation, v: GeoLocation, road_km: float) -> Tuple[float, float, int, str]:
        cfg = self.cfg
        if road_km >= cfg.long_haul_km:
            if self.shinkansen_predicate is None or self.shinkansen_predicate(u, v):
                return cfg.long_haul_speed_kmh, cfg.long_haul_fare_per_km, 1, cfg.long_haul_label
            return cfg.non_shinkansen_long_speed_kmh, cfg.non_shinkansen_long_fare_per_km, 2, cfg.non_shinkansen_long_label
        if road_km >= cfg.regional_km:
            return cfg.regional_speed_kmh, cfg.regional_fare_per_km, 1, cfg.regional_label
        return (
            cfg.local_speed_kmh,
            cfg.local_fare_per_km,
            0 if road_km < cfg.local_direct_km else 1,
            cfg.local_label,
        )

    def max_overnight_wait_hours(self) -> Optional[float]:
        return self.cfg.max_night_bus_wait_hours

    def gateway_hub_stay_info(self, destination: GeoLocation) -> Optional[Tuple[str, Optional[int]]]:
        if not self.cfg.stage_overnight_at_hub:
            return None
        gw = self.gateways.get(destination.key)
        if gw is None:
            return None
        return (gw.hub_name, gw.hub_lodge_cost)

    def search_hub_staged_arrival(
        self,
        query: RouteQuery,
        ctx: Optional[ExecutionContext] = None,
    ) -> Sequence[TransportStrategy]:
        if not self.cfg.stage_overnight_at_hub:
            return ()
        u, v = query.origin, query.destination
        v_gw = self.gateways.get(v.key)
        if v_gw is None:
            return ()

        day_base = query.departure_dt.replace(hour=0, minute=0, second=0, microsecond=0)
        q_hour = (query.departure_dt - day_base).total_seconds() / 3600.0
        cfg = self.cfg
        u_gw, out_feeder_h, out_feeder_fare = self._outbound_feeder(u)
        can_leave_rural_day = (u_gw is None) or (q_hour <= u_gw.last_outbound_hour + 1e-6)
        if q_hour > cfg.day_curfew_dep_hour or not can_leave_rural_day:
            return ()

        road = self._resolve_road(u, v)
        road_km, drive_hrs, poly = road.distance_km, road.drive_hours, road.polyline
        is_ferry = bool(self.ferry_predicate(u, v)) if self.ferry_predicate is not None else False
        spd, f_km, tr, tag = self._trunk_regime(u, v, road_km)

        q_min = max(360, int(math.ceil(q_hour * 60.0 / 30.0) * 30))
        dep_dt = day_base + datetime.timedelta(minutes=q_min)
        trunk_h = out_feeder_h + road_km / spd + (cfg.ferry_extra_hours if is_ferry else cfg.rail_transfer_buffer_hours)
        hub_arr = dep_dt + datetime.timedelta(seconds=round(trunk_h * 3600))
        trunk_fare = int(round(cfg.trunk_base_fare + road_km * f_km + out_feeder_fare + (cfg.ferry_surcharge if is_ferry else 0), -2))

        raw: List[TransportStrategy] = [
            TransportStrategy(
                origin_key=u.key,
                destination_key=v.key,
                provider_label=f"{tag}->[{v_gw.hub_name}]",
                mode="transit",
                departure_dt=dep_dt,
                arrival_dt=hub_arr,
                fare=trunk_fare,
                distance_km=road_km,
                transfers=tr,
                covers_overnight_lodging=False,
                onboard_fatigue_penalty=0.0,
                polyline=poly,
                in_vehicle_hours=trunk_h if cfg.accurate_staged_in_vehicle_hours else None,
                staged_at_dest_hub=True,
            )
        ]

        if road_km >= cfg.day_bus_min_km and not is_ferry and q_hour <= cfg.day_bus_max_dep_hour:
            bus_dep = day_base + datetime.timedelta(minutes=max(420, int(math.ceil(q_hour * 60.0 / 60.0) * 60)))
            bus_h = out_feeder_h + drive_hrs * cfg.day_bus_duration_factor
            bus_hub_arr = bus_dep + datetime.timedelta(seconds=round(bus_h * 3600))
            bus_fare = int(round(cfg.day_bus_base_fare + road_km * cfg.day_bus_fare_per_km + out_feeder_fare, -2))
            raw.append(
                TransportStrategy(
                    origin_key=u.key,
                    destination_key=v.key,
                    provider_label=f"{cfg.day_bus_label}->[{v_gw.hub_name}]",
                    mode="bus",
                    departure_dt=bus_dep,
                    arrival_dt=bus_hub_arr,
                    fare=bus_fare,
                    distance_km=road_km,
                    transfers=1,
                    covers_overnight_lodging=False,
                    onboard_fatigue_penalty=cfg.day_bus_fatigue_penalty,
                    polyline=poly,
                    in_vehicle_hours=bus_h if cfg.accurate_staged_in_vehicle_hours else None,
                    staged_at_dest_hub=True,
                )
            )
        return filter_sufficient_pareto_strategies(raw, query.departure_dt)

    def build_morning_inbound_feeders(
        self,
        destination: GeoLocation,
        next_day_midnight: datetime.datetime,
        earliest_activity_hour: float,
        latest_activity_hour: float,
    ) -> Sequence[Tuple[float, TransportStrategy]]:
        if not self.cfg.stage_overnight_at_hub:
            return ()
        gw = self.gateways.get(destination.key)
        if gw is None:
            return ()
        out: List[Tuple[float, TransportStrategy]] = []
        chosen_buses: List[float] = []
        valid_buses = [bh for bh in gw.inbound_departures if bh + gw.bus_duration_hours <= latest_activity_hour + 1e-6]
        if valid_buses:
            # Prefer latest bus arriving on/before earliest_activity_hour; plus earliest bus arriving after if distinct.
            before_open = [bh for bh in valid_buses if bh + gw.bus_duration_hours <= earliest_activity_hour + 0.15]
            if before_open:
                chosen_buses.append(max(before_open))
            after_open = [bh for bh in valid_buses if bh + gw.bus_duration_hours > earliest_activity_hour + 0.15]
            if after_open:
                first_after = min(after_open)
                if not chosen_buses or (earliest_activity_hour - (chosen_buses[0] + gw.bus_duration_hours)) > 0.45:
                    chosen_buses.append(first_after)
            for bh in chosen_buses:
                dep_dt = next_day_midnight + datetime.timedelta(seconds=round(bh * 3600))
                arr_dt = dep_dt + datetime.timedelta(seconds=round(gw.bus_duration_hours * 3600))
                out.append(
                    (
                        bh,
                        TransportStrategy(
                            origin_key=destination.key,
                            destination_key=destination.key,
                            provider_label=f"{gw.hub_name}→{gw.bus_operator}",
                            mode="last_mile_feeder",
                            departure_dt=dep_dt,
                            arrival_dt=arr_dt,
                            fare=gw.bus_fare + gw.access_facility_fare,
                            distance_km=0.0,
                            transfers=1,
                            covers_overnight_lodging=False,
                            onboard_fatigue_penalty=0.0,
                            polyline=(),
                            in_vehicle_hours=gw.bus_duration_hours,
                        ),
                    )
                )

        # Morning taxi option when taxi-only OR when first bus arrives significantly after earliest opening.
        earliest_bus_arr = min((bh + gw.bus_duration_hours for bh in chosen_buses), default=99.0)
        want_morning_taxi = (not valid_buses) or (earliest_bus_arr > earliest_activity_hour + 0.6)
        if (
            want_morning_taxi
            and self.enable_last_mile_taxi
            and gw.taxi_duration_hours is not None
            and gw.taxi_total_vehicle_cost is not None
        ):
            taxi_dep_h = max(6.0, earliest_activity_hour - gw.taxi_duration_hours)
            if taxi_dep_h + gw.taxi_duration_hours <= latest_activity_hour + 1e-6:
                dep_dt = next_day_midnight + datetime.timedelta(seconds=round(taxi_dep_h * 3600))
                arr_dt = dep_dt + datetime.timedelta(seconds=round(gw.taxi_duration_hours * 3600))
                taxi_pp = int(round(gw.taxi_total_vehicle_cost / self.num_travelers))
                out.append(
                    (
                        taxi_dep_h,
                        TransportStrategy(
                            origin_key=destination.key,
                            destination_key=destination.key,
                            provider_label=f"{gw.hub_name}朝Taxi",
                            mode="last_mile_feeder",
                            departure_dt=dep_dt,
                            arrival_dt=arr_dt,
                            fare=taxi_pp + gw.access_facility_fare,
                            distance_km=0.0,
                            transfers=0,
                            covers_overnight_lodging=False,
                            onboard_fatigue_penalty=0.0,
                            polyline=(),
                            in_vehicle_hours=gw.taxi_duration_hours,
                        ),
                    )
                )
        return out

    def _attach_inbound_gateway(
        self,
        hub_arr_dt: datetime.datetime,
        dest: GeoLocation,
        base_fare: int,
        base_transfers: int,
        base_label: str,
        dep_dt: datetime.datetime,
        road_km: float,
        covers_overnight: bool,
        fatigue_pen: float,
        poly: Tuple[Tuple[float, float], ...],
    ) -> List[TransportStrategy]:
        gw = self.gateways.get(dest.key)
        mode_str = "night_bus" if covers_overnight else "transit"
        if gw is None:
            return [
                TransportStrategy(
                    origin_key="",
                    destination_key=dest.key,
                    provider_label=base_label,
                    mode=mode_str,
                    departure_dt=dep_dt,
                    arrival_dt=hub_arr_dt,
                    fare=base_fare,
                    distance_km=road_km,
                    transfers=base_transfers,
                    covers_overnight_lodging=covers_overnight,
                    onboard_fatigue_penalty=fatigue_pen,
                    polyline=poly,
                )
            ]

        out: List[TransportStrategy] = []
        day0 = hub_arr_dt.replace(hour=0, minute=0, second=0, microsecond=0)
        arr_h = (hub_arr_dt - day0).total_seconds() / 3600.0

        later_buses = [bh for bh in gw.inbound_departures if bh >= arr_h + self.cfg.inbound_bus_transfer_buffer_hours]
        if later_buses:
            bus_dep_h = min(later_buses)
            final_arr = day0 + datetime.timedelta(seconds=round((bus_dep_h + gw.bus_duration_hours) * 3600))
            out.append(
                TransportStrategy(
                    origin_key="",
                    destination_key=dest.key,
                    provider_label=f"{base_label}+{gw.bus_operator}",
                    mode=mode_str,
                    departure_dt=dep_dt,
                    arrival_dt=final_arr,
                    fare=base_fare + gw.bus_fare + gw.access_facility_fare,
                    distance_km=road_km,
                    transfers=base_transfers + 1,
                    covers_overnight_lodging=covers_overnight,
                    onboard_fatigue_penalty=fatigue_pen,
                    polyline=poly,
                )
            )
            need_taxi = (bus_dep_h - arr_h) >= self.cfg.taxi_trigger_wait_hours
        else:
            need_taxi = True

        if (
            need_taxi
            and self.enable_last_mile_taxi
            and gw.taxi_duration_hours is not None
            and gw.taxi_total_vehicle_cost is not None
        ):
            taxi_pp = int(round(gw.taxi_total_vehicle_cost / self.num_travelers))
            final_taxi_arr = hub_arr_dt + datetime.timedelta(seconds=round(gw.taxi_duration_hours * 3600))
            out.append(
                TransportStrategy(
                    origin_key="",
                    destination_key=dest.key,
                    provider_label=f"{base_label}+{gw.hub_name}Taxi",
                    mode=mode_str,
                    departure_dt=dep_dt,
                    arrival_dt=final_taxi_arr,
                    fare=base_fare + taxi_pp + gw.access_facility_fare,
                    distance_km=road_km,
                    transfers=base_transfers + 1,
                    covers_overnight_lodging=covers_overnight,
                    onboard_fatigue_penalty=fatigue_pen,
                    polyline=poly,
                )
            )
        return out

    def search_at_time(
        self,
        query: RouteQuery,
        ctx: Optional[ExecutionContext] = None,
    ) -> Sequence[TransportStrategy]:
        u, v = query.origin, query.destination
        day_base = query.departure_dt.replace(hour=0, minute=0, second=0, microsecond=0)
        q_hour = (query.departure_dt - day_base).total_seconds() / 3600.0

        raw_out: List[TransportStrategy] = []
        has_direct_corridor = False

        # 0. Verified direct local/regional daytime corridors (never suppresses long-haul overnight night buses!).
        if (u.key, v.key) in self._corridors:
            for c in self._corridors[(u.key, v.key)]:
                if q_hour > c.latest_dep_hour + 1e-6:
                    continue
                hw = max(1, c.headway_minutes)
                dep_min = max(round(c.earliest_dep_hour * 60.0), int(math.ceil(q_hour * 60.0 / hw) * hw))
                if dep_min / 60.0 > c.latest_dep_hour + 1e-6:
                    continue
                dep_dt = day_base + datetime.timedelta(minutes=dep_min)
                arr_dt = dep_dt + datetime.timedelta(seconds=round(c.duration_hours * 3600))
                eff_fare = int(round(c.fare / self.num_travelers)) if c.split_across_travelers else c.fare
                raw_out.append(
                    TransportStrategy(
                        origin_key=u.key,
                        destination_key=v.key,
                        provider_label=c.provider_label,
                        mode=c.mode,
                        departure_dt=dep_dt,
                        arrival_dt=arr_dt,
                        fare=eff_fare,
                        distance_km=c.distance_km,
                        transfers=c.transfers,
                        covers_overnight_lodging=False,
                        onboard_fatigue_penalty=c.fatigue_penalty,
                        polyline=((u.lat, u.lon), (v.lat, v.lon)),
                        in_vehicle_hours=c.duration_hours,
                    )
                )
                has_direct_corridor = True

        road = self._resolve_road(u, v)
        road_km, drive_hrs, poly = road.distance_km, road.drive_hours, road.polyline
        is_ferry = bool(self.ferry_predicate(u, v)) if self.ferry_predicate is not None else False
        cfg = self.cfg

        u_gw, out_feeder_h, out_feeder_fare = self._outbound_feeder(u)

        can_leave_rural_day = (u_gw is None) or (q_hour <= u_gw.last_outbound_hour + 1e-6)
        if not has_direct_corridor and q_hour <= cfg.day_curfew_dep_hour and can_leave_rural_day:
            spd, f_km, tr, tag = self._trunk_regime(u, v, road_km)

            q_min = max(360, int(math.ceil(q_hour * 60.0 / 30.0) * 30))
            dep_dt = day_base + datetime.timedelta(minutes=q_min)
            trunk_h = out_feeder_h + road_km / spd + (cfg.ferry_extra_hours if is_ferry else cfg.rail_transfer_buffer_hours)
            hub_arr = dep_dt + datetime.timedelta(seconds=round(trunk_h * 3600))
            trunk_fare = int(round(cfg.trunk_base_fare + road_km * f_km + out_feeder_fare + (cfg.ferry_surcharge if is_ferry else 0), -2))

            for st_item in self._attach_inbound_gateway(hub_arr, v, trunk_fare, tr, tag, dep_dt, road_km, False, 0.0, poly):
                raw_out.append(replace(st_item, origin_key=u.key))

            if road_km >= cfg.day_bus_min_km and not is_ferry and q_hour <= cfg.day_bus_max_dep_hour:
                bus_dep = day_base + datetime.timedelta(minutes=max(420, int(math.ceil(q_hour * 60.0 / 60.0) * 60)))
                bus_hub_arr = bus_dep + datetime.timedelta(
                    seconds=round((out_feeder_h + drive_hrs * cfg.day_bus_duration_factor) * 3600)
                )
                bus_fare = int(round(cfg.day_bus_base_fare + road_km * cfg.day_bus_fare_per_km + out_feeder_fare, -2))
                for st_item in self._attach_inbound_gateway(
                    bus_hub_arr, v, bus_fare, 1, cfg.day_bus_label, bus_dep, road_km, False, cfg.day_bus_fatigue_penalty, poly
                ):
                    raw_out.append(replace(st_item, origin_key=u.key))

        allow_nb_corridor = (self.night_bus_predicate is None) or bool(self.night_bus_predicate(u, v))
        if (
            self.enable_night_bus
            and allow_nb_corridor
            and road_km >= cfg.night_bus_min_km
            and not is_ferry
            and q_hour <= cfg.night_bus_std_dep_hour
        ):
            nb_hub_dep_h = cfg.night_bus_std_dep_hour if road_km <= cfg.night_bus_long_km else cfg.night_bus_long_dep_hour
            eff_dep_h: Optional[float] = None
            stage_prefix = ""
            if u_gw is not None:
                if q_hour <= u_gw.last_outbound_hour + 1e-6:
                    eff_dep_h = min(max(q_hour, cfg.night_bus_min_stage_hour), u_gw.last_outbound_hour)
                    stage_prefix = f"Stage[{u_gw.hub_name}]+"
            elif q_hour <= nb_hub_dep_h + 1e-6:
                eff_dep_h = nb_hub_dep_h

            if eff_dep_h is not None and (eff_dep_h - q_hour) <= cfg.max_night_bus_wait_hours + 1e-6:
                eff_dep_dt = day_base + datetime.timedelta(seconds=round(eff_dep_h * 3600))
                nb_hub_dep_dt = day_base + datetime.timedelta(seconds=round(nb_hub_dep_h * 3600))
                nb_travel_h = max(
                    cfg.night_bus_min_travel_hours,
                    min(cfg.night_bus_max_travel_hours, drive_hrs * cfg.night_bus_drive_factor + cfg.night_bus_extra_hours),
                )
                nb_hub_arr = nb_hub_dep_dt + datetime.timedelta(seconds=round(nb_travel_h * 3600))
                nb_fare = int(round(cfg.night_bus_base_fare + road_km * cfg.night_bus_fare_per_km + out_feeder_fare, -2))
                for st_item in self._attach_inbound_gateway(
                    nb_hub_arr,
                    v,
                    nb_fare,
                    1 if u_gw else 0,
                    f"{stage_prefix}{cfg.night_bus_label}",
                    eff_dep_dt,
                    road_km,
                    True,
                    cfg.night_bus_fatigue_penalty,
                    poly,
                ):
                    raw_out.append(
                        replace(
                            st_item,
                            origin_key=u.key,
                            in_vehicle_hours=(
                                out_feeder_h
                                + nb_travel_h
                                + min(max(0.0, (st_item.arrival_dt - nb_hub_arr).total_seconds() / 3600.0), 2.0)
                                if cfg.accurate_staged_in_vehicle_hours
                                else None
                            ),
                        )
                    )

        return filter_sufficient_pareto_strategies(raw_out, query.departure_dt)


class CachedHorizonRouteOperator(RouteSearchOperator):
    def __init__(
        self,
        delegate: RouteSearchOperator,
        bucket_minutes: int = 30,
        holiday_dates: Optional[FrozenSet[str]] = None,
    ) -> None:
        self.delegate = delegate
        self.bucket_minutes = max(1, bucket_minutes)
        self.holiday_dates: FrozenSet[str] = frozenset(holiday_dates or ())
        self._at_cache: Dict[Tuple[str, str, str, int], Sequence[TransportStrategy]] = {}
        self._hub_cache: Dict[Tuple[str, str, str, int], Sequence[TransportStrategy]] = {}
        self.api_calls = 0
        self.cache_hits = 0

    def max_overnight_wait_hours(self) -> Optional[float]:
        return self.delegate.max_overnight_wait_hours()

    def gateway_hub_stay_info(self, destination: GeoLocation) -> Optional[Tuple[str, Optional[int]]]:
        return self.delegate.gateway_hub_stay_info(destination)

    def build_morning_inbound_feeders(
        self,
        destination: GeoLocation,
        next_day_midnight: datetime.datetime,
        earliest_activity_hour: float,
        latest_activity_hour: float,
    ) -> Sequence[Tuple[float, TransportStrategy]]:
        return self.delegate.build_morning_inbound_feeders(
            destination, next_day_midnight, earliest_activity_hour, latest_activity_hour
        )

    def search_hub_staged_arrival(
        self,
        query: RouteQuery,
        ctx: Optional[ExecutionContext] = None,
    ) -> Sequence[TransportStrategy]:
        day0 = query.departure_dt.replace(hour=0, minute=0, second=0, microsecond=0)
        q_min = int(
            math.ceil(((query.departure_dt - day0).total_seconds() / 60.0 - 1e-6) / self.bucket_minutes)
            * self.bucket_minutes
        )
        ckey = (query.origin.key, query.destination.key, self._day_type(query.departure_dt), q_min)
        if ckey in self._hub_cache:
            self.cache_hits += 1
            proto_list = self._hub_cache[ckey]
        else:
            self.api_calls += 1
            b_dt = day0 + datetime.timedelta(minutes=q_min)
            proto_list = self.delegate.search_hub_staged_arrival(RouteQuery(query.origin, query.destination, b_dt), ctx)
            self._hub_cache[ckey] = proto_list

        out: List[TransportStrategy] = []
        for s in proto_list:
            p_day0 = s.departure_dt.replace(hour=0, minute=0, second=0, microsecond=0)
            shift = day0 - p_day0
            dep = s.departure_dt + shift
            arr = s.arrival_dt + shift
            if dep >= query.departure_dt - datetime.timedelta(seconds=60):
                out.append(replace(s, departure_dt=dep, arrival_dt=arr))
        return out

    def _day_type(self, dt: datetime.datetime) -> str:
        ymd = dt.strftime("%Y-%m-%d")
        return "hol" if (dt.weekday() >= 5 or ymd in self.holiday_dates) else "wkd"

    def search_at_time(
        self,
        query: RouteQuery,
        ctx: Optional[ExecutionContext] = None,
    ) -> Sequence[TransportStrategy]:
        day0 = query.departure_dt.replace(hour=0, minute=0, second=0, microsecond=0)
        q_min = int(
            math.ceil(((query.departure_dt - day0).total_seconds() / 60.0 - 1e-6) / self.bucket_minutes)
            * self.bucket_minutes
        )
        ckey = (query.origin.key, query.destination.key, self._day_type(query.departure_dt), q_min)

        if ckey in self._at_cache:
            self.cache_hits += 1
            proto_list = self._at_cache[ckey]
        else:
            self.api_calls += 1
            b_dt = day0 + datetime.timedelta(minutes=q_min)
            proto_list = self.delegate.search_at_time(RouteQuery(query.origin, query.destination, b_dt), ctx)
            self._at_cache[ckey] = proto_list

        out: List[TransportStrategy] = []
        for s in proto_list:
            p_day0 = s.departure_dt.replace(hour=0, minute=0, second=0, microsecond=0)
            shift = day0 - p_day0
            dep = s.departure_dt + shift
            arr = s.arrival_dt + shift
            if dep >= query.departure_dt - datetime.timedelta(seconds=60):
                out.append(replace(s, departure_dt=dep, arrival_dt=arr))
        return out
