"""Decentralized CostStrategy protocol and CostDimension objectives with dominance hooks."""

from __future__ import annotations

import abc
from typing import TYPE_CHECKING, Any, Callable, Optional, Tuple, Union

from ..problem import ObjectiveSense, ObjectiveSpec

if TYPE_CHECKING:
    from .context import ExecutionContext, ScheduleState, StaticContextBase
    from .event import Event

CostEvalCallable = Callable[["Event", "ExecutionContext", "ScheduleState"], float]


class CostStrategy(abc.ABC):
    def __init__(self, description: str = "", non_monotone_tags: Tuple[str, ...] = ()) -> None:
        self.description = description
        self.non_monotone_tags = tuple(non_monotone_tags)

    @abc.abstractmethod
    def __call__(self, event: "Event", ctx_before: "ExecutionContext", state_after: "ScheduleState") -> float:
        raise NotImplementedError


class FunctionalCostStrategy(CostStrategy):
    def __init__(
        self,
        fn: Union[CostEvalCallable, float, int],
        description: str = "custom_fn",
        non_monotone_tags: Tuple[str, ...] = (),
    ) -> None:
        super().__init__(description=description, non_monotone_tags=non_monotone_tags)
        if isinstance(fn, (int, float)):
            c = float(fn)
            self._fn: CostEvalCallable = lambda ev, ctx, nxt: c
        else:
            self._fn = fn

    def __call__(self, event: "Event", ctx_before: "ExecutionContext", state_after: "ScheduleState") -> float:
        return float(self._fn(event, ctx_before, state_after))


def ensure_cost_strategy(
    strategy: Union[CostStrategy, CostEvalCallable, float, int],
    description: str = "local_override",
    non_monotone_tags: Tuple[str, ...] = (),
) -> CostStrategy:
    if isinstance(strategy, CostStrategy):
        return strategy
    return FunctionalCostStrategy(strategy, description=description, non_monotone_tags=non_monotone_tags)


class CostDimension(abc.ABC):
    def __init__(
        self,
        key: str,
        name: str,
        unit: str = "",
        sense: ObjectiveSense = "min",
        default_strategy: Optional[Union[CostStrategy, CostEvalCallable]] = None,
    ) -> None:
        self.spec = ObjectiveSpec(key=key, name=name, unit=unit, sense=sense)
        self.key = key
        self.name = name
        self.unit = unit
        self.sense = sense
        self.default_strategy: CostStrategy = (
            ensure_cost_strategy(default_strategy, description=f"default:{key}")
            if default_strategy is not None
            else self.build_default_strategy()
        )

    @abc.abstractmethod
    def build_default_strategy(self) -> CostStrategy:
        raise NotImplementedError

    def bind_to_context(self, static: "StaticContextBase") -> None:
        static.register_cost_strategy(self.key, self.default_strategy, overwrite=False)

    def evaluate(self, event: "Event", ctx_before: "ExecutionContext", state_after: "ScheduleState") -> float:
        local_strategy = event.get_cost_strategy(self.key)
        if local_strategy is not None:
            return float(local_strategy(event, ctx_before, state_after))
        ctx_strategy = ctx_before.static.cost_strategies.get(self.key, self.default_strategy)
        return float(ctx_strategy(event, ctx_before, state_after))

    def initial_value(self, static: "StaticContextBase", init_state: "ScheduleState") -> float:
        return 0.0

    def project_tag_for_equality(self, tag_name: str, state: "ScheduleState") -> Any:
        return state.get_tag(tag_name, None)

    def state_dominance_le(
        self, state_a: "ScheduleState", state_b: "ScheduleState", static: "StaticContextBase"
    ) -> bool:
        return True

    def state_strictly_better(
        self, state_a: "ScheduleState", state_b: "ScheduleState", static: "StaticContextBase"
    ) -> bool:
        return False
