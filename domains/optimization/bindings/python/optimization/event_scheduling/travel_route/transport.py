"""Spatial anchors, TransportStrategy, 7-attribute sufficient Pareto interface Phi(S), and RouteSearchOperator."""

from __future__ import annotations

import abc
import datetime
import math
from dataclasses import dataclass, field, replace
from typing import TYPE_CHECKING, Any, Dict, List, Mapping, Optional, Sequence, Tuple

from ...problem import pareto_dominates

if TYPE_CHECKING:
    from ..context import ExecutionContext


@dataclass(frozen=True)
class GeoPoint:
    """WGS84 geographic coordinate (latitude, longitude, optional elevation in meters)."""

    lat: float
    lon: float
    elev_m: int = 0


@dataclass(frozen=True)
class GeoLocation:
    key: str
    name: str
    region: str
    lat: float
    lon: float
    elev_m: int = 0
    default_lodge_cost: int = 13000
    default_food_cost: int = 6000
    metadata: Tuple[Tuple[str, Any], ...] = field(default=(), kw_only=True, repr=False, compare=False)

    def with_info(self, **kwargs: Any) -> "GeoLocation":
        merged = dict(self.metadata)
        merged.update(kwargs)
        return replace(self, metadata=tuple(merged.items()))

    def with_metadata(self, info_map: Mapping[str, Any]) -> "GeoLocation":
        merged = dict(self.metadata)
        merged.update(info_map)
        return replace(self, metadata=tuple(merged.items()))

    def info(self, key: str, default: Any = None) -> Any:
        for k, v in self.metadata:
            if k == key:
                return v
        return default

    def info_dict(self) -> Dict[str, Any]:
        return dict(self.metadata)

    @property
    def geo_point(self) -> GeoPoint:
        return GeoPoint(lat=self.lat, lon=self.lon, elev_m=self.elev_m)


def haversine_km(u: GeoLocation, v: GeoLocation) -> float:
    earth_r = 6371.0088
    p1, p2 = math.radians(u.lat), math.radians(v.lat)
    a = (
        math.sin(math.radians(v.lat - u.lat) / 2.0) ** 2
        + math.cos(p1) * math.cos(p2) * math.sin(math.radians(v.lon - u.lon) / 2.0) ** 2
    )
    return 2.0 * earth_r * math.asin(math.sqrt(min(1.0, max(0.0, a))))


@dataclass(frozen=True)
class RouteQuery:
    origin: GeoLocation
    destination: GeoLocation
    departure_dt: datetime.datetime


@dataclass(frozen=True)
class TransportStrategy:
    origin_key: str
    destination_key: str
    provider_label: str
    mode: str  # 'transit' | 'bus' | 'night_bus' | 'driving' | 'taxi'
    departure_dt: datetime.datetime
    arrival_dt: datetime.datetime
    fare: int
    distance_km: float
    transfers: int = 0
    covers_overnight_lodging: bool = False
    onboard_fatigue_penalty: float = 0.0
    is_time_shiftable: bool = False
    polyline: Tuple[Tuple[float, float], ...] = ()
    in_vehicle_hours: Optional[float] = None
    staged_at_dest_hub: bool = False

    @property
    def fare_jpy(self) -> int:
        return self.fare

    @property
    def travel_hours(self) -> float:
        return max(0.0, (self.arrival_dt - self.departure_dt).total_seconds() / 3600.0)

    @property
    def effective_in_vehicle_hours(self) -> float:
        return max(0.0, self.in_vehicle_hours) if self.in_vehicle_hours is not None else self.travel_hours


def filter_sufficient_pareto_strategies(
    strategies: Sequence[TransportStrategy],
    ready_dt: datetime.datetime,
) -> List[TransportStrategy]:
    """Retain all strategies non-dominated under the 7-attribute sufficient Pareto interface Phi(S)."""
    valid = [s for s in strategies if s.departure_dt >= ready_dt - datetime.timedelta(seconds=60)]
    if len(valid) <= 1:
        return valid

    phis = []
    for s in valid:
        wait_h = max(0.0, (s.departure_dt - ready_dt).total_seconds() / 3600.0)
        phis.append(
            (
                s.arrival_dt.timestamp(),
                float(s.fare),
                round(s.effective_in_vehicle_hours, 4),
                round(wait_h, 4),
                float(s.transfers),
                -1.0 if s.covers_overnight_lodging else 0.0,
                round(s.onboard_fatigue_penalty, 4),
            )
        )

    kept: List[TransportStrategy] = []
    seen = set()
    for i, s_i in enumerate(valid):
        p_i = phis[i]
        if any(pareto_dominates(phis[j], p_i, eps=1e-6) for j in range(len(valid)) if i != j):
            continue
        sig = (round(p_i[0]), s_i.fare, round(p_i[2], 2), s_i.transfers, s_i.covers_overnight_lodging, s_i.mode)
        if sig not in seen:
            seen.add(sig)
            kept.append(s_i)
    return kept


class RouteSearchOperator(abc.ABC):
    @abc.abstractmethod
    def search_at_time(
        self,
        query: RouteQuery,
        ctx: Optional["ExecutionContext"] = None,
    ) -> Sequence[TransportStrategy]:
        raise NotImplementedError

    def max_overnight_wait_hours(self) -> Optional[float]:
        """Optional cap on idle wait before boarding an overnight transport service from ready_dt."""
        return None

    def search_same_day_horizon(
        self,
        origin: GeoLocation,
        destination: GeoLocation,
        ready_dt: datetime.datetime,
        probe_hours: Tuple[float, ...] = (13.0, 17.0, 22.5),
        ctx: Optional["ExecutionContext"] = None,
    ) -> List[TransportStrategy]:
        candidates: List[TransportStrategy] = list(
            self.search_at_time(RouteQuery(origin, destination, ready_dt), ctx)
        )
        day0 = ready_dt.replace(hour=0, minute=0, second=0, microsecond=0)
        ready_h = (ready_dt - day0).total_seconds() / 3600.0
        for ph in probe_hours:
            if ph > ready_h + 0.75:
                p_dt = day0 + datetime.timedelta(seconds=round(ph * 3600))
                candidates.extend(self.search_at_time(RouteQuery(origin, destination, p_dt), ctx))
        cap = self.max_overnight_wait_hours()
        if cap is not None:
            candidates = [
                s
                for s in candidates
                if (not s.covers_overnight_lodging)
                or ((s.departure_dt - ready_dt).total_seconds() / 3600.0) <= cap + 1e-6
            ]
        return filter_sufficient_pareto_strategies(candidates, ready_dt)

    def gateway_hub_stay_info(self, destination: GeoLocation) -> Optional[Tuple[str, Optional[int]]]:
        """Optional (hub_name, hub_lodge_cost) when overnight staging occurs at destination's gateway hub."""
        return None

    def search_hub_staged_arrival(
        self,
        query: RouteQuery,
        ctx: Optional["ExecutionContext"] = None,
    ) -> Sequence[TransportStrategy]:
        """Optional daytime trunk arrival terminating at destination's gateway hub without evening last-mile feeder."""
        return ()

    def build_morning_inbound_feeders(
        self,
        destination: GeoLocation,
        next_day_midnight: datetime.datetime,
        earliest_activity_hour: float,
        latest_activity_hour: float,
    ) -> Sequence[Tuple[float, TransportStrategy]]:
        """Optional morning last-mile feeder legs (wake_hour, strategy) from destination's gateway hub to destination."""
        return ()
