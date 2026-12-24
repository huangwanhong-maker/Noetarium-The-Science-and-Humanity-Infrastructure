"""Centered default CostDimension proposals for travel-route scheduling."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Dict, Optional, Union

from ..context import ExecutionContext
from ..cost import CostDimension, CostEvalCallable, CostStrategy, FunctionalCostStrategy
from ..event import Event
from .context import TravelState, TravelStaticContext
from .events import ActivityEvent, MarkDepotReturnEvent, MountainClimbActivity, MoveEvent, OvernightStayEvent


class ElapsedDurationCost(CostDimension):
    KEY = "elapsed_duration"

    def __init__(
        self,
        key: str = KEY,
        name: str = "Elapsed Duration",
        unit: str = "days",
        origin_hour: float = 7.0,
        default_strategy: Optional[Union[CostStrategy, CostEvalCallable]] = None,
    ) -> None:
        self.origin_hour = origin_hour
        super().__init__(key=key, name=name, unit=unit, sense="min", default_strategy=default_strategy)

    def build_default_strategy(self) -> CostStrategy:
        h0 = self.origin_hour

        def _default(event: Event, ctx_before: ExecutionContext, state_after: TravelState) -> float:
            t0 = ctx_before.state.day + (ctx_before.state.hour - h0) / 24.0
            t1 = state_after.day + (state_after.hour - h0) / 24.0
            return max(0.0, t1 - t0)

        return FunctionalCostStrategy(_default, description="default_elapsed_duration")


class FullTripMonetaryCost(CostDimension):
    KEY = "monetary_cost"

    def __init__(
        self,
        key: str = KEY,
        name: str = "Monetary Cost",
        unit: str = "JPY",
        default_strategy: Optional[Union[CostStrategy, CostEvalCallable]] = None,
    ) -> None:
        super().__init__(key=key, name=name, unit=unit, sense="min", default_strategy=default_strategy)

    def build_default_strategy(self) -> CostStrategy:
        def _default(event: Event, ctx_before: ExecutionContext, state_after: TravelState) -> float:
            total = 0.0
            st: TravelStaticContext = ctx_before.static
            if isinstance(event, MoveEvent):
                total += float(event.strategy.fare)
            elif isinstance(event, OvernightStayEvent):
                total += float(event.lodge_cost_per_night(st) * event.nights)
            elif isinstance(event, ActivityEvent) and event.overnight_in_activity:
                total += float(event.activity_lodge_cost or st.locations[event.location_key].default_lodge_cost)

            new_food_days = state_after.food_charged_days - ctx_before.state.food_charged_days
            total += float(len(new_food_days) * st.locations[state_after.current_loc].default_food_cost)
            return total

        return FunctionalCostStrategy(_default, description="default_transit_lodge_food_cost")


class TransitBurdenCost(CostDimension):
    KEY = "transit_burden"

    def __init__(
        self,
        key: str = KEY,
        transfer_weight: float = 0.35,
        name: str = "Transit Burden",
        unit: str = "h*",
    ) -> None:
        self.transfer_weight = transfer_weight
        super().__init__(key=key, name=name, unit=unit, sense="min")

    def build_default_strategy(self) -> CostStrategy:
        tw = self.transfer_weight

        def _default(event: Event, ctx_before: ExecutionContext, state_after: TravelState) -> float:
            if not isinstance(event, MoveEvent):
                return 0.0
            return event.strategy.effective_in_vehicle_hours + tw * event.strategy.transfers

        return FunctionalCostStrategy(_default, description="default_transit_burden")


class AlpineFatigueAndRiskCost(CostDimension):
    KEY = "alpine_fatigue_and_risk"

    def __init__(
        self,
        key: str = KEY,
        back_to_back_climb_penalty: float = 4.5,
        congestion_penalty: float = 2.5,
        transit_hour_weight: float = 0.30,
        name: str = "Fatigue & Exposure Risk",
        unit: str = "idx",
    ) -> None:
        self.back_to_back_climb_penalty = back_to_back_climb_penalty
        self.congestion_penalty = congestion_penalty
        self.transit_hour_weight = transit_hour_weight
        super().__init__(key=key, name=name, unit=unit, sense="min")

    def build_default_strategy(self) -> CostStrategy:
        pen = self.back_to_back_climb_penalty
        cong_pen = self.congestion_penalty
        thw = self.transit_hour_weight

        def _default(event: Event, ctx_before: ExecutionContext, state_after: TravelState) -> float:
            st: TravelStaticContext = ctx_before.static
            s_prev: TravelState = ctx_before.state
            if isinstance(event, MoveEvent):
                return thw * event.strategy.effective_in_vehicle_hours + event.strategy.onboard_fatigue_penalty
            if isinstance(event, ActivityEvent):
                val = event.base_fatigue + event.weather_exposure
                if st.date_at(s_prev.day) in st.congestion_dates.get(event.activity_id, frozenset()):
                    val += cong_pen
                if isinstance(event, MountainClimbActivity) and self.recent_climb_flag(s_prev) == 1:
                    val += pen
                return val
            return 0.0

        return FunctionalCostStrategy(_default, description="default_alpine_fatigue_and_risk")

    @staticmethod
    def recent_climb_flag(s: TravelState) -> int:
        lc = s.get_tag("last_climb_day", None)
        return 1 if (lc is not None and (s.day - int(lc)) <= 1) else 0

    def project_tag_for_equality(self, tag_name: str, state: TravelState) -> Any:
        if tag_name == "last_climb_day":
            return self.recent_climb_flag(state)
        return state.get_tag(tag_name, None)

    def state_dominance_le(self, state_a: TravelState, state_b: TravelState, static: TravelStaticContext) -> bool:
        return self.recent_climb_flag(state_a) <= self.recent_climb_flag(state_b)

    def state_strictly_better(self, state_a: TravelState, state_b: TravelState, static: TravelStaticContext) -> bool:
        return self.recent_climb_flag(state_a) < self.recent_climb_flag(state_b)


@dataclass(frozen=True)
class CalendarPreferenceParams:
    initial_weight: float = 1.5
    overnight_weight: float = 0.5
    default_category_weight: float = 0.7
    category_weights: Dict[str, float] = field(default_factory=lambda: {"sacred": 1.2})
    congestion_penalty: float = -2.0
    default_date_score: float = 0.5
    return_date_bonuses: Dict[str, float] = field(default_factory=dict)


class CalendarPreferenceObjective(CostDimension):
    KEY = "calendar_preference"

    def __init__(
        self,
        key: str = KEY,
        params: Optional[CalendarPreferenceParams] = None,
        name: str = "Calendar Preference",
        unit: str = "pt",
    ) -> None:
        self.params = params or CalendarPreferenceParams()
        super().__init__(key=key, name=name, unit=unit, sense="max")

    def initial_value(self, static: TravelStaticContext, init_state: TravelState) -> float:
        return self.params.initial_weight * static.calendar_scores.get(
            static.date_at(0), self.params.default_date_score
        )

    def build_default_strategy(self) -> CostStrategy:
        p = self.params

        def _default(event: Event, ctx_before: ExecutionContext, state_after: TravelState) -> float:
            st: TravelStaticContext = ctx_before.static
            if isinstance(event, OvernightStayEvent):
                return p.overnight_weight * st.calendar_scores.get(st.date_at(state_after.day), p.default_date_score)
            if isinstance(event, MoveEvent) and event.strategy.covers_overnight_lodging:
                return p.overnight_weight * st.calendar_scores.get(st.date_at(state_after.day), p.default_date_score)
            if isinstance(event, ActivityEvent):
                ymd = st.date_at(ctx_before.state.day)
                w = p.category_weights.get(event.category, p.default_category_weight)
                pen = p.congestion_penalty if ymd in st.congestion_dates.get(event.activity_id, frozenset()) else 0.0
                return w * st.calendar_scores.get(ymd, p.default_date_score) + pen
            if isinstance(event, MarkDepotReturnEvent):
                return p.return_date_bonuses.get(st.date_at(state_after.day), 0.0)
            return 0.0

        return FunctionalCostStrategy(_default, description="default_calendar_preference")


class TripValueObjective(CostDimension):
    """Maximizes total experiential value across visited activities (0 for skipped activities)."""

    KEY = "trip_value"

    def __init__(self, key: str = KEY, name: str = "Trip Value", unit: str = "pt") -> None:
        super().__init__(key=key, name=name, unit=unit, sense="max")

    def build_default_strategy(self) -> CostStrategy:
        def _default(event: Event, ctx_before: ExecutionContext, state_after: TravelState) -> float:
            if isinstance(event, ActivityEvent):
                return float(event.value_score)
            return 0.0

        return FunctionalCostStrategy(_default, description="default_trip_value")
