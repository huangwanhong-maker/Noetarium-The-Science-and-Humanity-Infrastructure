"""Abstract EventSchedulingProblem contract bridging MultiObjectiveProblem with exact DP and open GA solvers."""

from __future__ import annotations

import abc
from typing import Any, Dict, FrozenSet, Iterable, List, Optional, Sequence, Tuple

from ..problem import MultiObjectiveProblem
from .context import ExecutionContext, ScheduleState, StaticContextBase
from .cost import CostDimension
from .event import Event, EventSchedule, ScheduledEvent, TransitionBundle
from .proposal import OpenProposalInjector
from .pruning import CostUpperBoundPruning, PruningStrategy


class EventSchedulingProblem(MultiObjectiveProblem, abc.ABC):
    def __init__(self, name: str, cost_rounding_decimals: Optional[int] = None) -> None:
        super().__init__(name=name)
        self.cost_rounding_decimals = cost_rounding_decimals
        self.cost_dimensions: List[CostDimension] = []
        self._dim_by_key: Dict[str, CostDimension] = {}
        self._cost_upper_bounds: Dict[str, float] = {}
        self.open_proposers: List[OpenProposalInjector] = []
        self.pruning_strategies: List[PruningStrategy] = []

    def add_cost(self, cost: CostDimension) -> "EventSchedulingProblem":
        self.objectives.add(cost.spec)
        self.cost_dimensions.append(cost)
        self._dim_by_key[cost.key] = cost
        return self

    def add_pruning(self, strategy: PruningStrategy) -> "EventSchedulingProblem":
        """Register an independent PruningStrategy (bounds, lower-bound branch-and-bound, quotas, feasibility)."""
        self.pruning_strategies.append(strategy)
        return self

    def set_cost_upper_bound(self, key: str, max_public_value: float) -> "EventSchedulingProblem":
        """Enforce a hard monotone upper bound (public scale) via CostUpperBoundPruning."""
        self._cost_upper_bounds[key] = float(max_public_value)
        self.pruning_strategies = [
            p for p in self.pruning_strategies if not (isinstance(p, CostUpperBoundPruning) and p.cost_key == key)
        ]
        self.pruning_strategies.append(CostUpperBoundPruning(key, float(max_public_value)))
        return self

    def should_prune_transition(
        self,
        ctx_before: ExecutionContext,
        bundle: TransitionBundle,
        ctx_after: ExecutionContext,
        internal_costs_after: Tuple[float, ...],
    ) -> bool:
        return any(
            p.should_prune_transition(self, ctx_before, bundle, ctx_after, internal_costs_after)
            for p in self.pruning_strategies
        )

    def should_prune_terminal(self, ctx: ExecutionContext, internal_costs: Tuple[float, ...]) -> bool:
        return any(p.should_prune_terminal(self, ctx, internal_costs) for p in self.pruning_strategies)

    def add_open_proposer(self, injector: OpenProposalInjector) -> "EventSchedulingProblem":
        self.open_proposers.append(injector)
        return self

    def bind_context(self, static: StaticContextBase) -> StaticContextBase:
        for dim in self.cost_dimensions:
            dim.bind_to_context(static)
        return static

    def collect_non_monotone_tags(self, static: StaticContextBase) -> FrozenSet[str]:
        tags = set()
        for dim in self.cost_dimensions:
            tags.update(static.cost_strategies.get(dim.key, dim.default_strategy).non_monotone_tags)
        for ev in self.iter_known_events():
            for dim_k, ov_strat in ev.cost_overrides:
                if dim_k in self._dim_by_key:
                    tags.update(ov_strat.non_monotone_tags)
        return frozenset(tags)

    def iter_known_events(self) -> Iterable[Event]:
        return ()

    def target_keys(self) -> Sequence[str]:
        return ()

    def seed_priority_orders(self, static: StaticContextBase) -> Sequence[Sequence[str]]:
        return ()

    def bundle_target_key(self, bundle: TransitionBundle) -> str:
        return bundle.target_key or bundle.label

    def initial_state(self, static: StaticContextBase) -> ScheduleState:
        return ScheduleState()

    def initial_internal_costs(self, static: StaticContextBase, init_state: ScheduleState) -> Tuple[float, ...]:
        return tuple(
            dim.spec.to_internal(dim.initial_value(static, init_state))
            for dim in self.cost_dimensions
        )

    def execute_bundle(
        self,
        ctx: ExecutionContext,
        bundle: TransitionBundle,
        acc_internal_costs: Tuple[float, ...],
    ) -> Optional[Tuple[ExecutionContext, Tuple[float, ...], List[str]]]:
        cur_ctx = ctx
        costs = list(acc_internal_costs)
        logs: List[str] = []
        for ev in bundle.events:
            nxt_state = ev.apply(cur_ctx)
            if nxt_state is None:
                return None
            for idx_d, dim in enumerate(self.cost_dimensions):
                delta = dim.evaluate(ev, cur_ctx, nxt_state)
                costs[idx_d] += dim.spec.to_internal(delta)
                ub = self._cost_upper_bounds.get(dim.key)
                if ub is not None and dim.spec.to_public(costs[idx_d]) > ub + 1e-9:
                    return None
            if (cur_ctx.static.pruning_strategies or ev.pruning_overrides) and cur_ctx.static.resolve_event_pruning(
                ev, cur_ctx, nxt_state, tuple(costs)
            ):
                return None
            logs.append(ev.describe(cur_ctx, nxt_state))
            cur_ctx = ExecutionContext(cur_ctx.static, nxt_state, cur_ctx.trajectory + (ev,))
        final_costs = (
            tuple(round(c, self.cost_rounding_decimals) for c in costs)
            if self.cost_rounding_decimals is not None
            else tuple(costs)
        )
        if self.pruning_strategies and self.should_prune_transition(ctx, bundle, cur_ctx, final_costs):
            return None
        return cur_ctx, final_costs, logs

    def build_schedule(self, terminal_ctx: ExecutionContext) -> EventSchedule:
        """Materialize a structured EventSchedule (start/end times, incremental public costs, annotations) from a trajectory."""
        st = terminal_ctx.static
        cur_state = self.initial_state(st)
        cur_ctx = ExecutionContext(st, cur_state, ())
        entries: List[ScheduledEvent] = []
        for ev in terminal_ctx.trajectory:
            nxt_state = ev.apply(cur_ctx)
            if nxt_state is None:
                break
            deltas = tuple(dim.evaluate(ev, cur_ctx, nxt_state) for dim in self.cost_dimensions)
            start_t = ev.scheduled_start_time(cur_ctx, nxt_state)
            end_t = ev.scheduled_end_time(cur_ctx, nxt_state)
            ann = tuple(ev.schedule_annotations(cur_ctx, nxt_state).items())
            desc = ev.describe(cur_ctx, nxt_state)
            entries.append(
                ScheduledEvent(
                    event=ev,
                    start_time=start_t,
                    end_time=end_t,
                    incremental_costs=deltas,
                    description=desc,
                    annotations=ann,
                )
            )
            cur_ctx = ExecutionContext(st, nxt_state, cur_ctx.trajectory + (ev,))
        return EventSchedule(entries=tuple(entries))

    def expand_all_transitions(self, ctx: ExecutionContext) -> List[TransitionBundle]:
        out = list(self.expand_transitions(ctx))
        for inj in self.open_proposers:
            out.extend(inj(ctx))
        return out

    def expand_transitions_for_target(
        self, ctx: ExecutionContext, target_key: str
    ) -> Optional[Sequence[TransitionBundle]]:
        """Optional O(1)-target lazy expansion for target-guided open evolutionary decoders."""
        return None

    def bucket_key(self, state: ScheduleState) -> Any:
        return state.completed_events

    def state_period(self, state: ScheduleState) -> int:
        return state.period

    def state_clock(self, state: ScheduleState) -> float:
        return state.clock

    def states_comparable_for_dominance(
        self, state_a: ScheduleState, state_b: ScheduleState, static: StaticContextBase, eps: float = 1e-9
    ) -> bool:
        return self.state_period(state_a) == self.state_period(state_b) and (
            self.state_clock(state_a) <= self.state_clock(state_b) + eps
        )

    def state_clock_strictly_better(
        self, state_a: ScheduleState, state_b: ScheduleState, static: StaticContextBase, eps: float = 1e-9
    ) -> bool:
        return self.state_clock(state_a) < self.state_clock(state_b) - eps

    def terminal_signature(self, ctx: ExecutionContext, internal_costs: Tuple[float, ...]) -> Any:
        return ()

    @abc.abstractmethod
    def expand_transitions(self, ctx: ExecutionContext) -> Sequence[TransitionBundle]:
        raise NotImplementedError

    @abc.abstractmethod
    def is_terminal(self, ctx: ExecutionContext) -> bool:
        raise NotImplementedError
