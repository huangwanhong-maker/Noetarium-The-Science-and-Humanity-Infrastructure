"""Context separation for discrete-event scheduling: StaticContext x RuntimeState -> ExecutionContext."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import TYPE_CHECKING, Any, Callable, Dict, FrozenSet, Generic, List, Literal, Optional, Tuple, TypeVar, Union

if TYPE_CHECKING:
    from .cost import CostEvalCallable, CostStrategy
    from .event import Event, EventPruneRule, TransitionBundle
    from .proposal import ProposalCallable, ProposalMergeMode, ProposalStrategy

PruningMergeMode = Literal["augment", "replace"]
EventPruneCallable = Callable[["Event", "ExecutionContext", "ScheduleState", Tuple[float, ...]], bool]

SStatic = TypeVar("SStatic", bound="StaticContextBase")
SState = TypeVar("SState", bound="ScheduleState")


@dataclass(frozen=True)
class ScheduleTime:
    """Discrete-continuous scheduling timestamp (e.g. day & hour, shift & clock)."""

    period: int = 0
    clock: float = 0.0

    def elapsed_periods(self, period_length: float = 24.0, origin_clock: float = 0.0) -> float:
        return float(self.period) + (self.clock - origin_clock) / period_length


@dataclass
class StaticContextBase:
    """Base static context holding centered default Cost, Proposal, AND Pruning strategy registries."""

    cost_strategies: Dict[str, "CostStrategy"] = field(default_factory=dict)
    proposal_strategies: Dict[str, "ProposalStrategy"] = field(default_factory=dict)
    pruning_strategies: Dict[str, "EventPruneRule"] = field(default_factory=dict)

    def register_cost_strategy(
        self,
        cost_key: str,
        strategy: Union["CostStrategy", "CostEvalCallable", float, int],
        overwrite: bool = False,
    ) -> "StaticContextBase":
        from .cost import ensure_cost_strategy

        if overwrite or cost_key not in self.cost_strategies:
            self.cost_strategies[cost_key] = ensure_cost_strategy(strategy, description=f"default:{cost_key}")
        return self

    def eval_default_cost(
        self,
        cost_key: str,
        event: "Event",
        ctx_before: "ExecutionContext",
        state_after: "ScheduleState",
    ) -> float:
        return float(self.cost_strategies[cost_key](event, ctx_before, state_after))

    def register_proposal_strategy(
        self,
        proposal_key: str,
        strategy: Union["ProposalStrategy", "ProposalCallable"],
        overwrite: bool = False,
        mode: "ProposalMergeMode" = "replace",
    ) -> "StaticContextBase":
        from .proposal import ensure_proposal_strategy

        if overwrite or proposal_key not in self.proposal_strategies:
            self.proposal_strategies[proposal_key] = ensure_proposal_strategy(
                strategy, description=f"default:{proposal_key}", mode=mode
            )
        return self

    def propose_default(
        self,
        proposal_key: str,
        anchor_event: "Event",
        ctx: "ExecutionContext",
    ) -> List["TransitionBundle"]:
        strat = self.proposal_strategies.get(proposal_key)
        return list(strat(anchor_event, ctx)) if strat is not None else []

    def resolve_proposals(
        self,
        proposal_key: str,
        anchor_event: "Event",
        ctx: "ExecutionContext",
    ) -> List["TransitionBundle"]:
        local = anchor_event.get_proposal_strategy(proposal_key)
        if local is None:
            return self.propose_default(proposal_key, anchor_event, ctx)
        if local.mode == "replace":
            return list(local(anchor_event, ctx))
        return self.propose_default(proposal_key, anchor_event, ctx) + list(local(anchor_event, ctx))

    def register_pruning_strategy(
        self,
        pruning_key: str,
        predicate: Union["EventPruneRule", EventPruneCallable],
        overwrite: bool = False,
        mode: PruningMergeMode = "augment",
        description: Optional[str] = None,
    ) -> "StaticContextBase":
        """Register a centered event-level pruning rule under `pruning_key` (e.g. 'winter_dusk_gate')."""
        from .event import ensure_event_prune_rule

        if overwrite or pruning_key not in self.pruning_strategies:
            self.pruning_strategies[pruning_key] = ensure_event_prune_rule(
                predicate, description=description or f"default:{pruning_key}", mode=mode
            )
        return self

    def eval_default_pruning(
        self,
        pruning_key: str,
        event: "Event",
        ctx_before: "ExecutionContext",
        state_after: "ScheduleState",
        internal_costs: Tuple[float, ...],
    ) -> bool:
        rule = self.pruning_strategies.get(pruning_key)
        return bool(rule(event, ctx_before, state_after, internal_costs)) if rule is not None else False

    def resolve_event_pruning(
        self,
        event: "Event",
        ctx_before: "ExecutionContext",
        state_after: "ScheduleState",
        internal_costs: Tuple[float, ...],
    ) -> bool:
        """Dual centered + event-distributed pruning check for a single applied event.

        For every pruning key in `self.pruning_strategies | event.pruning_overrides`:
          - No local override -> evaluate centered rule.
          - Local `mode == 'replace'` -> evaluate local rule only (may call `eval_default_pruning`).
          - Local `mode == 'augment'` -> prune if EITHER centered OR local rule returns True.
        """
        local_map = dict(event.pruning_overrides)
        for key, centered_rule in self.pruning_strategies.items():
            local = local_map.pop(key, None)
            if local is None:
                if centered_rule(event, ctx_before, state_after, internal_costs):
                    return True
            elif local.mode == "replace":
                if local(event, ctx_before, state_after, internal_costs):
                    return True
            else:
                if centered_rule(event, ctx_before, state_after, internal_costs) or local(
                    event, ctx_before, state_after, internal_costs
                ):
                    return True
        for local in local_map.values():
            if local(event, ctx_before, state_after, internal_costs):
                return True
        return False


@dataclass(frozen=True)
class ScheduleState:
    """Domain-agnostic immutable persistent state for discrete-event scheduling."""

    period: int = 0
    clock: float = 0.0
    completed_events: FrozenSet[str] = frozenset()
    tags: Tuple[Tuple[str, Any], ...] = ()

    def get_tag(self, key: str, default: Any = None) -> Any:
        for k, v in self.tags:
            if k == key:
                return v
        return default

    def with_updates(
        self,
        *,
        period: Optional[int] = None,
        clock: Optional[float] = None,
        add_completed: Optional[str] = None,
        update_tags: Optional[Dict[str, Any]] = None,
    ) -> "ScheduleState":
        comp = self.completed_events | ({add_completed} if add_completed else set())
        tag_dict = dict(self.tags)
        if update_tags:
            tag_dict.update(update_tags)
        return ScheduleState(
            period=self.period if period is None else period,
            clock=round(self.clock if clock is None else clock, 4),
            completed_events=comp,
            tags=tuple(sorted(tag_dict.items())),
        )


@dataclass(frozen=True)
class ExecutionContext(Generic[SStatic, SState]):
    static: SStatic
    state: SState
    trajectory: Tuple["Event", ...] = ()
