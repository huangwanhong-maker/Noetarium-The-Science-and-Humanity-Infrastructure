"""Concrete travel-route events specializing optimization.event_scheduling.Event."""

from __future__ import annotations

import datetime
from dataclasses import dataclass, field
from typing import Any, Dict, Optional

from ..context import ExecutionContext, ScheduleTime
from ..event import Event
from .context import TravelState, TravelStaticContext
from .transport import GeoPoint, TransportStrategy


@dataclass(frozen=True)
class TravelEvent(Event):
    """Spatial travel-route Event carrying WGS84 geo-position (lat, lon, elev_m) for TSP schedules."""

    def geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        return None

    def start_geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        return self.geo_position(static)

    def end_geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        return self.geo_position(static)

    def schedule_annotations(self, ctx_before: ExecutionContext, state_after: TravelState) -> Dict[str, Any]:
        st: TravelStaticContext = ctx_before.static
        t0 = self.scheduled_start_time(ctx_before, state_after)
        t1 = self.scheduled_end_time(ctx_before, state_after)
        ann: Dict[str, Any] = {
            "start_date": st.date_at(t0.period),
            "end_date": st.date_at(t1.period),
        }
        pt = self.geo_position(st)
        if pt is not None:
            ann["lat"] = round(pt.lat, 6)
            ann["lon"] = round(pt.lon, 6)
            ann["elev_m"] = int(pt.elev_m)
        p0 = self.start_geo_position(st)
        p1 = self.end_geo_position(st)
        if p0 is not None and p1 is not None and (abs(p0.lat - p1.lat) > 1e-9 or abs(p0.lon - p1.lon) > 1e-9):
            ann["origin_lat"] = round(p0.lat, 6)
            ann["origin_lon"] = round(p0.lon, 6)
            ann["dest_lat"] = round(p1.lat, 6)
            ann["dest_lon"] = round(p1.lon, 6)
        return ann


@dataclass(frozen=True)
class OvernightStayEvent(TravelEvent):
    location_key: str
    wake_hour: float = 7.0
    nights: int = 1
    reason: str = "Overnight hotel stay"
    custom_lodge_cost: Optional[int] = None

    @property
    def kind(self) -> str:
        return "overnight_stay"

    def lodge_cost_per_night(self, static: TravelStaticContext) -> int:
        if self.custom_lodge_cost is not None:
            return self.custom_lodge_cost
        loc = static.locations[self.location_key]
        return loc.default_lodge_cost if loc.default_lodge_cost > 0 else 12000

    def apply(self, ctx: ExecutionContext) -> Optional[TravelState]:
        s: TravelState = ctx.state
        return s.with_travel_updates(
            day=s.day + self.nights,
            hour=self.wake_hour,
            charge_food_days=[s.day + k for k in range(self.nights + 1)],
        )

    def geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        loc = static.locations.get(self.location_key)
        return loc.geo_point if loc is not None else None

    def schedule_annotations(self, ctx_before: ExecutionContext, state_after: TravelState) -> Dict[str, Any]:
        ann = super().schedule_annotations(ctx_before, state_after)
        st: TravelStaticContext = ctx_before.static
        ann["location_key"] = self.location_key
        ann["nights"] = self.nights
        ann["lodge_cost"] = self.lodge_cost_per_night(st) * self.nights
        return ann

    def describe(self, ctx_before: ExecutionContext, state_after: TravelState) -> str:
        st: TravelStaticContext = ctx_before.static
        loc_name = st.locations[self.location_key].name
        ymd = st.date_at(ctx_before.state.day)
        cost = self.lodge_cost_per_night(st) * self.nights
        return f"D{ctx_before.state.day+1}({ymd}) Stay @[{loc_name}] ({self.reason}, {self.nights}N {cost:,}, wake {state_after.hour:.1f}h)"


@dataclass(frozen=True)
class MoveEvent(TravelEvent):
    strategy: TransportStrategy

    @property
    def kind(self) -> str:
        return "move"

    def apply(self, ctx: ExecutionContext) -> Optional[TravelState]:
        st: TravelStaticContext = ctx.static
        s: TravelState = ctx.state
        if s.current_loc != self.strategy.origin_key:
            return None
        ready_dt = st.to_datetime(s.day, s.hour)
        if self.strategy.departure_dt < ready_dt - datetime.timedelta(seconds=60):
            return None

        dep_day, _ = st.from_datetime(self.strategy.departure_dt)
        arr_day, arr_hour = st.from_datetime(self.strategy.arrival_dt)
        if dep_day != s.day:
            return None

        if self.strategy.covers_overnight_lodging:
            if arr_day != s.day + 1:
                return None
            charged_days = (s.day, arr_day)
        else:
            if arr_day != s.day or arr_hour > st.day_curfew_hour + 1e-9:
                return None
            charged_days = (s.day,)

        return s.with_travel_updates(
            day=arr_day,
            hour=arr_hour,
            current_loc=self.strategy.destination_key,
            charge_food_days=charged_days,
        )

    def geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        return self.end_geo_position(static)

    def start_geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        loc = static.locations.get(self.strategy.origin_key)
        return loc.geo_point if loc is not None else None

    def end_geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        loc = static.locations.get(self.strategy.destination_key)
        return loc.geo_point if loc is not None else None

    def scheduled_start_time(self, ctx_before: ExecutionContext, state_after: TravelState) -> ScheduleTime:
        st: TravelStaticContext = ctx_before.static
        dep_d, dep_h = st.from_datetime(self.strategy.departure_dt)
        return ScheduleTime(dep_d, dep_h)

    def scheduled_end_time(self, ctx_before: ExecutionContext, state_after: TravelState) -> ScheduleTime:
        st: TravelStaticContext = ctx_before.static
        arr_d, arr_h = st.from_datetime(self.strategy.arrival_dt)
        return ScheduleTime(arr_d, arr_h)

    def schedule_annotations(self, ctx_before: ExecutionContext, state_after: TravelState) -> Dict[str, Any]:
        ann = super().schedule_annotations(ctx_before, state_after)
        st: TravelStaticContext = ctx_before.static
        p0 = self.start_geo_position(st)
        p1 = self.end_geo_position(st)
        if p0 is not None:
            ann["origin_lat"] = round(p0.lat, 6)
            ann["origin_lon"] = round(p0.lon, 6)
        if p1 is not None:
            ann["dest_lat"] = round(p1.lat, 6)
            ann["dest_lon"] = round(p1.lon, 6)
        ann["origin_key"] = self.strategy.origin_key
        ann["destination_key"] = self.strategy.destination_key
        ann["mode"] = self.strategy.mode
        ann["provider"] = self.strategy.provider_label
        ann["fare"] = self.strategy.fare
        ann["distance_km"] = round(self.strategy.distance_km, 2)
        ann["overnight"] = self.strategy.covers_overnight_lodging
        return ann

    def describe(self, ctx_before: ExecutionContext, state_after: TravelState) -> str:
        st: TravelStaticContext = ctx_before.static
        u_name = st.locations[self.strategy.origin_key].name
        v_name = st.locations[self.strategy.destination_key].name
        dep_d, dep_h = st.from_datetime(self.strategy.departure_dt)
        wait_h = max(
            0.0,
            (self.strategy.departure_dt - st.to_datetime(ctx_before.state.day, ctx_before.state.hour)).total_seconds()
            / 3600.0,
        )
        wait_str = f", slack/wait {wait_h:.1f}h" if wait_h >= 0.15 else ""
        if self.strategy.covers_overnight_lodging:
            span = f"D{dep_d+1}({st.date_at(dep_d)})->D{state_after.day+1}({st.date_at(state_after.day)})"
            night_tag = " [Overnight]"
        else:
            span = f"D{state_after.day+1}({st.date_at(state_after.day)})"
            night_tag = ""
        if self.strategy.mode == "last_mile_feeder" and self.strategy.origin_key == self.strategy.destination_key:
            return (
                f"D{state_after.day+1}({st.date_at(state_after.day)}) Feeder[{self.strategy.provider_label} -> {v_name}] "
                f"({dep_h:.1f}h->{state_after.hour:.1f}h{wait_str}, tr={self.strategy.transfers}, fare={self.strategy.fare:,})"
            )
        return (
            f"{span} Move[{u_name} -> {v_name}] [{self.strategy.provider_label}]{night_tag} "
            f"({dep_h:.1f}h->{state_after.hour:.1f}h{wait_str}, ~{self.strategy.distance_km:.0f}km, "
            f"tr={self.strategy.transfers}, fare={self.strategy.fare:,})"
        )


@dataclass(frozen=True)
class ActivityEvent(TravelEvent):
    activity_id: str
    location_key: str
    title: str
    category: str
    duration_hours: float
    earliest_start: float = 8.0
    latest_start: float = 15.0
    overnight_in_activity: bool = False
    activity_lodge_cost: int = 0
    base_fatigue: float = 2.0
    weather_exposure: float = 1.0
    value_score: float = field(default=5.0, kw_only=True)
    lodge_hub_name: str = field(default="", kw_only=True)

    @property
    def kind(self) -> str:
        return "activity"

    def is_open_on(self, static: TravelStaticContext, day_offset: int) -> bool:
        return static.date_at(day_offset) not in static.closed_dates.get(self.activity_id, frozenset())

    def apply(self, ctx: ExecutionContext) -> Optional[TravelState]:
        st: TravelStaticContext = ctx.static
        s: TravelState = ctx.state
        if s.current_loc != self.location_key or s.hour > self.latest_start + 1e-9:
            return None
        if not self.is_open_on(st, s.day):
            return None

        start_h = max(s.hour, self.earliest_start)
        ymd = st.date_at(s.day)
        cong_h = 2.0 if ymd in st.congestion_dates.get(self.activity_id, frozenset()) else 0.0

        if self.overnight_in_activity:
            d_end = s.day + 1
            h_end = min(13.5, self.earliest_start + 0.55 * self.duration_hours + cong_h)
            charged = (s.day, d_end)
        else:
            d_end = s.day
            h_end = start_h + self.duration_hours + cong_h
            charged = (s.day,)

        return s.with_travel_updates(
            day=d_end,
            hour=h_end,
            add_completed=self.activity_id,
            charge_food_days=charged,
            update_tags=self._update_domain_tags(s, d_end),
        )

    def _update_domain_tags(self, state_before: TravelState, end_day: int) -> Dict[str, Any]:
        return {}

    def geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        loc = static.locations.get(self.location_key)
        return loc.geo_point if loc is not None else None

    def scheduled_start_time(self, ctx_before: ExecutionContext, state_after: TravelState) -> ScheduleTime:
        return ScheduleTime(ctx_before.state.day, max(ctx_before.state.hour, self.earliest_start))

    def schedule_annotations(self, ctx_before: ExecutionContext, state_after: TravelState) -> Dict[str, Any]:
        ann = super().schedule_annotations(ctx_before, state_after)
        ann["activity_id"] = self.activity_id
        ann["location_key"] = self.location_key
        ann["category"] = self.category
        ann["title"] = self.title
        return ann

    def describe(self, ctx_before: ExecutionContext, state_after: TravelState) -> str:
        st: TravelStaticContext = ctx_before.static
        d0, d1 = ctx_before.state.day, state_after.day
        span = f"D{d0+1}({st.date_at(d0)})" if d0 == d1 else f"D{d0+1}({st.date_at(d0)})~D{d1+1}({st.date_at(d1)})"
        start_h = max(ctx_before.state.hour, self.earliest_start)
        ov_keys = [k for k, _ in self.cost_overrides]
        ov_tag = f" [custom_cost:{','.join(ov_keys)}]" if ov_keys else ""
        return f"{span} Activity[{self.title}] ({start_h:.1f}h->{state_after.hour:.1f}h){ov_tag}"


@dataclass(frozen=True)
class SiteVisitActivity(ActivityEvent):
    pass


@dataclass(frozen=True)
class MountainClimbActivity(ActivityEvent):
    summit_elev_m: int = 2000
    climb_gain_m: int = 800

    @property
    def kind(self) -> str:
        return "mountain_climb"

    def geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        loc = static.locations.get(self.location_key)
        if loc is None:
            return None
        return GeoPoint(lat=loc.lat, lon=loc.lon, elev_m=self.summit_elev_m or loc.elev_m)

    def _update_domain_tags(self, state_before: TravelState, end_day: int) -> Dict[str, Any]:
        return {"last_climb_day": end_day}

    def describe(self, ctx_before: ExecutionContext, state_after: TravelState) -> str:
        st: TravelStaticContext = ctx_before.static
        d0, d1 = ctx_before.state.day, state_after.day
        span = f"D{d0+1}({st.date_at(d0)})" if d0 == d1 else f"D{d0+1}({st.date_at(d0)})~D{d1+1}({st.date_at(d1)})"
        start_h = max(ctx_before.state.hour, self.earliest_start)
        hut = ", +1N hut" if self.overnight_in_activity else ""
        ov_keys = [k for k, _ in self.cost_overrides]
        ov_tag = f" [custom_cost:{','.join(ov_keys)}]" if ov_keys else ""
        return f"{span} SummitClimb[{self.title}] ({self.summit_elev_m}m / +{self.climb_gain_m}m{hut}, {start_h:.1f}h->{state_after.hour:.1f}h){ov_tag}"


@dataclass(frozen=True)
class SkipActivityEvent(TravelEvent):
    activity_id: str
    title: str
    reason: str = "Skipped (winter closure / optional budget trade-off)"
    location_key: str = ""

    @property
    def kind(self) -> str:
        return "skip_activity"

    def geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        loc = static.locations.get(self.location_key) if self.location_key else None
        return loc.geo_point if loc is not None else None

    def schedule_annotations(self, ctx_before: ExecutionContext, state_after: TravelState) -> Dict[str, Any]:
        ann = super().schedule_annotations(ctx_before, state_after)
        ann["activity_id"] = self.activity_id
        ann["skipped"] = True
        return ann

    def apply(self, ctx: ExecutionContext) -> Optional[TravelState]:
        s: TravelState = ctx.state
        if self.activity_id in s.completed_events:
            return None
        return s.with_travel_updates(add_completed=self.activity_id)

    def describe(self, ctx_before: ExecutionContext, state_after: TravelState) -> str:
        return f"Skip [{self.title}] ({self.reason})"


@dataclass(frozen=True)
class MarkDepotReturnEvent(TravelEvent):
    depot_key: str

    @property
    def kind(self) -> str:
        return "depot_arrival"

    def geo_position(self, static: TravelStaticContext) -> Optional[GeoPoint]:
        loc = static.locations.get(self.depot_key)
        return loc.geo_point if loc is not None else None

    def scheduled_start_time(self, ctx_before: ExecutionContext, state_after: TravelState) -> ScheduleTime:
        return ScheduleTime(state_after.day, state_after.hour)

    def schedule_annotations(self, ctx_before: ExecutionContext, state_after: TravelState) -> Dict[str, Any]:
        ann = super().schedule_annotations(ctx_before, state_after)
        ann["location_key"] = self.depot_key
        return ann

    def apply(self, ctx: ExecutionContext) -> Optional[TravelState]:
        s: TravelState = ctx.state
        if s.current_loc != self.depot_key:
            return None
        return s.with_travel_updates(update_tags={"returned_depot": True}, returned_depot=True)

    def describe(self, ctx_before: ExecutionContext, state_after: TravelState) -> str:
        st: TravelStaticContext = ctx_before.static
        ymd = st.date_at(state_after.day)
        return f"D{state_after.day+1}({ymd}) Return Depot[{st.locations[self.depot_key].name}] ({state_after.hour:.1f}h)"
