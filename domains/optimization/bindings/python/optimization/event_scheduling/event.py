"""Immutable Event hierarchy with fluent `.define_cost`, `.define_proposal`, `.define_pruning`, and `.with_info`."""

from __future__ import annotations

import abc
from dataclasses import dataclass, field, replace
from typing import Any, Callable, Dict, List, Literal, Mapping, Optional, Tuple, Union

from .context import ExecutionContext, ScheduleState, ScheduleTime
from .cost import CostEvalCallable, CostStrategy, ensure_cost_strategy
from .proposal import ProposalCallable, ProposalMergeMode, ProposalStrategy, ensure_proposal_strategy

PruningMergeMode = Literal["augment", "replace"]
EventPruneCallable = Callable[["Event", ExecutionContext, ScheduleState, Tuple[float, ...]], bool]


@dataclass(frozen=True)
class EventPruneRule:
    fn: EventPruneCallable
    description: str = "event_prune_rule"
    mode: PruningMergeMode = "augment"

    def __call__(
        self, event: "Event", ctx_before: ExecutionContext, state_after: ScheduleState, internal_costs: Tuple[float, ...]
    ) -> bool:
        return bool(self.fn(event, ctx_before, state_after, internal_costs))


def ensure_event_prune_rule(
    rule: Union[EventPruneRule, EventPruneCallable],
    *,
    description: str = "event_prune_rule",
    mode: PruningMergeMode = "augment",
) -> EventPruneRule:
    if isinstance(rule, EventPruneRule):
        return rule
    return EventPruneRule(fn=rule, description=description, mode=mode)


@dataclass(frozen=True)
class Event(abc.ABC):
    cost_overrides: Tuple[Tuple[str, CostStrategy], ...] = field(default=(), kw_only=True, repr=False, compare=False)
    proposal_overrides: Tuple[Tuple[str, ProposalStrategy], ...] = field(
        default=(), kw_only=True, repr=False, compare=False
    )
    pruning_overrides: Tuple[Tuple[str, EventPruneRule], ...] = field(
        default=(), kw_only=True, repr=False, compare=False
    )
    metadata: Tuple[Tuple[str, Any], ...] = field(default=(), kw_only=True, repr=False, compare=False)

    def with_info(self, **kwargs: Any) -> "Event":
        """Attach arbitrary immutable node/event information accessible inside cost, proposal, and pruning lambdas."""
        merged = dict(self.metadata)
        merged.update(kwargs)
        return replace(self, metadata=tuple(merged.items()))

    def with_metadata(self, info_map: Mapping[str, Any]) -> "Event":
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

    def define_pruning(
        self,
        pruning_key_or_fn: Union[str, EventPruneRule, EventPruneCallable],
        predicate: Optional[Union[EventPruneRule, EventPruneCallable]] = None,
        *,
        mode: PruningMergeMode = "augment",
        description: str = "event_pruning_override",
    ) -> "Event":
        """Attach an event-distributed pruning rule (keyed augment/replace OR keyless shorthand).

        Examples:
          - Keyed override of a centered gate: `ev.define_pruning("winter_dusk_gate", fn, mode="replace")`
          - Keyless local stop condition:      `ev.define_pruning(lambda ev, ctx, nxt, c: nxt.hour > 15.0)`
        """
        if isinstance(pruning_key_or_fn, str):
            if predicate is None:
                raise ValueError("define_pruning(key, predicate) requires a predicate callable")
            key = pruning_key_or_fn
            rule = ensure_event_prune_rule(predicate, description=description, mode=mode)
        else:
            key = f"__local_{len(self.pruning_overrides)}_{description}"
            rule = ensure_event_prune_rule(pruning_key_or_fn, description=description, mode=mode)
        merged = dict(self.pruning_overrides)
        merged[key] = rule
        return replace(self, pruning_overrides=tuple(merged.items()))

    def get_pruning_rule(self, pruning_key: str) -> Optional[EventPruneRule]:
        for k, rule in self.pruning_overrides:
            if k == pruning_key:
                return rule
        return None

    def define_cost(
        self,
        cost_key: str,
        strategy: Union[CostStrategy, CostEvalCallable, float, int],
        *,
        description: str = "instance_override",
        non_monotone_tags: Tuple[str, ...] = (),
    ) -> "Event":
        wrapped = ensure_cost_strategy(strategy, description=description, non_monotone_tags=non_monotone_tags)
        merged = dict(self.cost_overrides)
        merged[cost_key] = wrapped
        return replace(self, cost_overrides=tuple(merged.items()))

    def get_cost_strategy(self, cost_key: str) -> Optional[CostStrategy]:
        for k, strat in self.cost_overrides:
            if k == cost_key:
                return strat
        return None

    def define_proposal(
        self,
        proposal_key: str,
        strategy: Union[ProposalStrategy, ProposalCallable],
        *,
        mode: ProposalMergeMode = "augment",
        description: str = "event_proposal_override",
    ) -> "Event":
        wrapped = ensure_proposal_strategy(strategy, description=description, mode=mode)
        merged = dict(self.proposal_overrides)
        merged[proposal_key] = wrapped
        return replace(self, proposal_overrides=tuple(merged.items()))

    def get_proposal_strategy(self, proposal_key: str) -> Optional[ProposalStrategy]:
        for k, strat in self.proposal_overrides:
            if k == proposal_key:
                return strat
        return None

    @property
    @abc.abstractmethod
    def kind(self) -> str:
        raise NotImplementedError

    @abc.abstractmethod
    def apply(self, ctx: ExecutionContext) -> Optional[ScheduleState]:
        raise NotImplementedError

    @abc.abstractmethod
    def describe(self, ctx_before: ExecutionContext, state_after: ScheduleState) -> str:
        raise NotImplementedError

    def scheduled_start_time(self, ctx_before: ExecutionContext, state_after: ScheduleState) -> ScheduleTime:
        """Expected start time of this event when executed from `ctx_before` to `state_after`."""
        return ScheduleTime(ctx_before.state.period, ctx_before.state.clock)

    def scheduled_end_time(self, ctx_before: ExecutionContext, state_after: ScheduleState) -> ScheduleTime:
        """Expected end time of this event when executed from `ctx_before` to `state_after`."""
        return ScheduleTime(state_after.period, state_after.clock)

    def schedule_annotations(self, ctx_before: ExecutionContext, state_after: ScheduleState) -> Dict[str, Any]:
        """Extensible per-execution annotations (e.g. WGS84 lat/lon/elev_m in travel_route)."""
        return {}


@dataclass(frozen=True)
class ScheduledEvent:
    """One executed event in a finalized EventSchedule with expected start/end times, cost deltas, and annotations."""

    event: Event
    start_time: ScheduleTime
    end_time: ScheduleTime
    incremental_costs: Tuple[float, ...] = ()
    description: str = ""
    annotations: Tuple[Tuple[str, Any], ...] = ()

    @property
    def kind(self) -> str:
        return self.event.kind

    def annotation(self, key: str, default: Any = None) -> Any:
        for k, v in self.annotations:
            if k == key:
                return v
        return default

    def annotations_dict(self) -> Dict[str, Any]:
        return dict(self.annotations)


@dataclass(frozen=True)
class EventSchedule:
    """Structured timeline of ScheduledEvent instances representing a complete scheduling solution."""

    entries: Tuple[ScheduledEvent, ...] = ()

    def __len__(self) -> int:
        return len(self.entries)

    def __iter__(self):
        return iter(self.entries)

    def __getitem__(self, idx: int) -> ScheduledEvent:
        return self.entries[idx]

    def to_rows(self) -> List[Dict[str, Any]]:
        rows: List[Dict[str, Any]] = []
        for idx, e in enumerate(self.entries, 1):
            row: Dict[str, Any] = {
                "step": idx,
                "kind": e.kind,
                "start_period": e.start_time.period,
                "start_clock": round(e.start_time.clock, 3),
                "end_period": e.end_time.period,
                "end_clock": round(e.end_time.clock, 3),
                "description": e.description,
            }
            row.update(e.annotations_dict())
            rows.append(row)
        return rows


@dataclass(frozen=True)
class TransitionBundle:
    label: str
    events: Tuple[Event, ...]
    target_key: str = ""
