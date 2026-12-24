"""Travel-route specialization of StaticContextBase and ScheduleState."""

from __future__ import annotations

import datetime
from dataclasses import dataclass, field
from typing import Any, Dict, FrozenSet, Iterable, Optional, Tuple

from ..context import ScheduleState, StaticContextBase
from .transport import GeoLocation, RouteSearchOperator


@dataclass
class TravelStaticContext(StaticContextBase):
    locations: Dict[str, GeoLocation] = field(default_factory=dict)
    route_operator: Optional[RouteSearchOperator] = None
    start_date: str = "2027-01-05"
    num_travelers: int = 2
    day_curfew_hour: float = 22.0
    morning_departure_hour: float = 7.0
    enable_lookahead_horizon: bool = True
    enable_optional_origin_stay: bool = False
    probe_hours: Tuple[float, ...] = (13.0, 17.0, 22.5)
    closed_dates: Dict[str, FrozenSet[str]] = field(default_factory=dict)
    congestion_dates: Dict[str, FrozenSet[str]] = field(default_factory=dict)
    calendar_scores: Dict[str, float] = field(default_factory=dict)

    def date_at(self, day_offset: int) -> str:
        return (datetime.date.fromisoformat(self.start_date) + datetime.timedelta(days=day_offset)).isoformat()

    def to_datetime(self, day_offset: int, hour_float: float) -> datetime.datetime:
        base = datetime.datetime.fromisoformat(f"{self.start_date}T00:00:00")
        return base + datetime.timedelta(days=day_offset, seconds=round(hour_float * 3600))

    def from_datetime(self, dt: datetime.datetime) -> Tuple[int, float]:
        base = datetime.datetime.fromisoformat(f"{self.start_date}T00:00:00")
        sec = (dt - base).total_seconds()
        d = int(sec // 86400)
        return d, round((sec - d * 86400) / 3600.0, 4)


@dataclass(frozen=True)
class TravelState(ScheduleState):
    current_loc: str = ""
    food_charged_days: FrozenSet[int] = frozenset()
    returned_depot: bool = False

    @property
    def day(self) -> int:
        return self.period

    @property
    def hour(self) -> float:
        return self.clock

    @property
    def completed_activities(self) -> FrozenSet[str]:
        return self.completed_events

    def with_travel_updates(
        self,
        *,
        day: Optional[int] = None,
        hour: Optional[float] = None,
        current_loc: Optional[str] = None,
        add_completed: Optional[str] = None,
        charge_food_days: Iterable[int] = (),
        update_tags: Optional[Dict[str, Any]] = None,
        returned_depot: Optional[bool] = None,
    ) -> "TravelState":
        comp = self.completed_events | ({add_completed} if add_completed else set())
        f_days = self.food_charged_days | set(charge_food_days)
        tag_dict = dict(self.tags)
        if update_tags:
            tag_dict.update(update_tags)
        return TravelState(
            period=self.period if day is None else day,
            clock=round(self.clock if hour is None else hour, 4),
            completed_events=comp,
            tags=tuple(sorted(tag_dict.items())),
            current_loc=self.current_loc if current_loc is None else current_loc,
            food_charged_days=f_days,
            returned_depot=self.returned_depot if returned_depot is None else returned_depot,
        )
