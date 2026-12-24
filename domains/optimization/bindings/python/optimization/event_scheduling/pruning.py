"""Independent, composable PruningStrategy abstraction for multi-objective event scheduling.

Separates three orthogonal pruning mechanisms cleanly from problem dynamics and solver loops:
  1. Transition / prefix / branch-and-bound pruning (`should_prune_transition`):
     hard cost upper bounds, admissible lower bounds (`g(s) + h(s) > U`), category quotas,
     and domain feasibility filters (shared across Exact DP, Exhaustive Tree, and Open GA).
  2. Terminal validity gating (`should_prune_terminal`):
     post-completion acceptance constraints (e.g. minimum visited category quotas).
  3. State-bucket dominance & compression (`dominates_in_bucket` / `prune_bucket`):
     exact tag-protected Pareto dominance (default), epsilon-dominance approximation,
     and Pareto beam-width capping for scalable DP frontier control.
"""

from __future__ import annotations

from typing import TYPE_CHECKING, Callable, FrozenSet, List, Optional, Sequence, Tuple, Union

from ..problem import weakly_dominates

if TYPE_CHECKING:
    from .context import ExecutionContext
    from .event import TransitionBundle
    from .problem import EventSchedulingProblem
    from .solver import ScheduleLabel


TransitionPruneFn = Callable[
    ["EventSchedulingProblem", "ExecutionContext", "TransitionBundle", "ExecutionContext", Tuple[float, ...]], bool
]
TerminalPruneFn = Callable[["EventSchedulingProblem", "ExecutionContext", Tuple[float, ...]], bool]
LowerBoundFn = Callable[["EventSchedulingProblem", "ExecutionContext"], float]


class PruningStrategy:
    """Base protocol for composable pruning policies across DP, tree, and evolutionary solvers."""

    def __init__(self, description: str = "pruning_strategy") -> None:
        self.description = description

    def should_prune_transition(
        self,
        problem: "EventSchedulingProblem",
        ctx_before: "ExecutionContext",
        bundle: "TransitionBundle",
        ctx_after: "ExecutionContext",
        internal_costs_after: Tuple[float, ...],
    ) -> bool:
        return False

    def should_prune_terminal(
        self,
        problem: "EventSchedulingProblem",
        ctx: "ExecutionContext",
        internal_costs: Tuple[float, ...],
    ) -> bool:
        return False

    def dominates_in_bucket(
        self,
        problem: "EventSchedulingProblem",
        a: "ScheduleLabel",
        b: "ScheduleLabel",
        non_monotone_tags: FrozenSet[str],
        eps: float = 1e-9,
    ) -> bool:
        return False

    def prune_bucket(
        self,
        problem: "EventSchedulingProblem",
        labels: List["ScheduleLabel"],
        non_monotone_tags: FrozenSet[str],
        eps: float = 1e-9,
    ) -> List["ScheduleLabel"]:
        return labels


class ExactTagProtectedDominancePruning(PruningStrategy):
    """Exact Proposition-1 tag-protected Pareto dominance (zero false pruning)."""

    def __init__(self) -> None:
        super().__init__(description="exact_tag_protected_dominance")

    def dominates_in_bucket(
        self,
        problem: "EventSchedulingProblem",
        a: "ScheduleLabel",
        b: "ScheduleLabel",
        non_monotone_tags: FrozenSet[str],
        eps: float = 1e-9,
    ) -> bool:
        sa, sb = a.ctx.state, b.ctx.state
        st = a.ctx.static
        if not problem.states_comparable_for_dominance(sa, sb, st, eps=eps):
            return False

        for t_name in non_monotone_tags:
            for dim in problem.cost_dimensions:
                if dim.project_tag_for_equality(t_name, sa) != dim.project_tag_for_equality(t_name, sb):
                    return False

        for dim in problem.cost_dimensions:
            if not dim.state_dominance_le(sa, sb, st):
                return False

        if not weakly_dominates(a.internal_costs, b.internal_costs, eps=eps):
            return False

        return (
            problem.state_clock_strictly_better(sa, sb, st, eps=eps)
            or (
                not non_monotone_tags
                and any(dim.state_strictly_better(sa, sb, st) for dim in problem.cost_dimensions)
            )
            or any(ca < cb - eps for ca, cb in zip(a.internal_costs, b.internal_costs))
        )

    def prune_bucket(
        self,
        problem: "EventSchedulingProblem",
        labels: List["ScheduleLabel"],
        non_monotone_tags: FrozenSet[str],
        eps: float = 1e-9,
    ) -> List["ScheduleLabel"]:
        if len(labels) <= 1:
            return labels
        ordered = sorted(
            labels,
            key=lambda lb: (problem.state_period(lb.ctx.state), problem.state_clock(lb.ctx.state), lb.internal_costs),
        )
        kept: List["ScheduleLabel"] = []
        for cand in ordered:
            c_period = problem.state_period(cand.ctx.state)
            if any(
                self.dominates_in_bucket(problem, p, cand, non_monotone_tags, eps=eps)
                for p in kept
                if problem.state_period(p.ctx.state) == c_period
            ):
                continue
            kept.append(cand)
        return kept


class EpsilonDominancePruning(ExactTagProtectedDominancePruning):
    """Controlled approximate epsilon-dominance pruning for scalable DP frontiers.

    `tolerances` may be a scalar (applied to all internal objectives) or a per-objective tuple/list
    matching `problem.cost_dimensions`. Label A prunes B whenever A is comparable and
    `a.cost[k] <= b.cost[k] + tol[k]` for every objective k.
    """

    def __init__(self, tolerances: Union[float, Sequence[float]]) -> None:
        super().__init__()
        self.description = "epsilon_dominance"
        self.tolerances = tolerances

    def _tol_at(self, idx: int) -> float:
        if isinstance(self.tolerances, (int, float)):
            return float(self.tolerances)
        return float(self.tolerances[idx]) if idx < len(self.tolerances) else 0.0

    def dominates_in_bucket(
        self,
        problem: "EventSchedulingProblem",
        a: "ScheduleLabel",
        b: "ScheduleLabel",
        non_monotone_tags: FrozenSet[str],
        eps: float = 1e-9,
    ) -> bool:
        sa, sb = a.ctx.state, b.ctx.state
        st = a.ctx.static
        if not problem.states_comparable_for_dominance(sa, sb, st, eps=eps):
            return False
        for t_name in non_monotone_tags:
            for dim in problem.cost_dimensions:
                if dim.project_tag_for_equality(t_name, sa) != dim.project_tag_for_equality(t_name, sb):
                    return False
        for dim in problem.cost_dimensions:
            if not dim.state_dominance_le(sa, sb, st):
                return False
        return all(ca <= cb + max(eps, self._tol_at(k)) for k, (ca, cb) in enumerate(zip(a.internal_costs, b.internal_costs)))


class BeamWidthBucketPruning(PruningStrategy):
    """Pareto beam-search bucket cap: retains per-objective extremes + lowest utopia-distance labels up to `max_width`."""

    def __init__(self, max_width: int = 16, base_dominance: Optional[PruningStrategy] = None) -> None:
        super().__init__(description=f"beam_width({max_width})")
        self.max_width = max(1, int(max_width))
        self.base_dominance = base_dominance or ExactTagProtectedDominancePruning()

    def prune_bucket(
        self,
        problem: "EventSchedulingProblem",
        labels: List["ScheduleLabel"],
        non_monotone_tags: FrozenSet[str],
        eps: float = 1e-9,
    ) -> List["ScheduleLabel"]:
        kept = self.base_dominance.prune_bucket(problem, labels, non_monotone_tags, eps=eps)
        if len(kept) <= self.max_width:
            return kept
        m = len(kept[0].internal_costs)
        if m == 0:
            return kept[: self.max_width]
        mins = [min(lb.internal_costs[k] for lb in kept) for k in range(m)]
        spans = [max(lb.internal_costs[k] for lb in kept) - mins[k] for k in range(m)]
        spans = [s if s > 1e-9 else 1.0 for s in spans]

        chosen_idx = set()
        for k in range(m):
            best_i = min(range(len(kept)), key=lambda i: kept[i].internal_costs[k])
            chosen_idx.add(best_i)
            if len(chosen_idx) >= self.max_width:
                break

        def utopia_sq(i: int) -> float:
            return sum(((kept[i].internal_costs[k] - mins[k]) / spans[k]) ** 2 for k in range(m))

        for i in sorted(range(len(kept)), key=utopia_sq):
            if len(chosen_idx) >= self.max_width:
                break
            chosen_idx.add(i)
        return [kept[i] for i in sorted(chosen_idx)]


class CostUpperBoundPruning(PruningStrategy):
    """Hard monotone upper bound `public_cost[cost_key] <= max_public_value`."""

    def __init__(self, cost_key: str, max_public_value: float) -> None:
        super().__init__(description=f"cost_upper_bound({cost_key}<={max_public_value})")
        self.cost_key = cost_key
        self.max_public_value = float(max_public_value)

    def should_prune_transition(
        self,
        problem: "EventSchedulingProblem",
        ctx_before: "ExecutionContext",
        bundle: "TransitionBundle",
        ctx_after: "ExecutionContext",
        internal_costs_after: Tuple[float, ...],
    ) -> bool:
        if not problem.objectives.contains(self.cost_key):
            return False
        idx = problem.objectives.index_of(self.cost_key)
        pub = problem.objectives[idx].to_public(internal_costs_after[idx])
        return pub > self.max_public_value + 1e-9


class AdmissibleLowerBoundPruning(PruningStrategy):
    """Exact branch-and-bound pruning: prunes whenever `public_cost[cost_key] + h(ctx_after) > max_public_value`."""

    def __init__(
        self,
        cost_key: str,
        max_public_value: float,
        lower_bound_fn: LowerBoundFn,
        description: str = "admissible_lower_bound",
    ) -> None:
        super().__init__(description=description)
        self.cost_key = cost_key
        self.max_public_value = float(max_public_value)
        self.lower_bound_fn = lower_bound_fn

    def should_prune_transition(
        self,
        problem: "EventSchedulingProblem",
        ctx_before: "ExecutionContext",
        bundle: "TransitionBundle",
        ctx_after: "ExecutionContext",
        internal_costs_after: Tuple[float, ...],
    ) -> bool:
        if not problem.objectives.contains(self.cost_key):
            return False
        idx = problem.objectives.index_of(self.cost_key)
        pub = problem.objectives[idx].to_public(internal_costs_after[idx])
        lb = float(self.lower_bound_fn(problem, ctx_after))
        return (pub + lb) > self.max_public_value + 1e-9


class PredicatePruning(PruningStrategy):
    """User-defined functional transition and/or terminal pruner (quotas, safety constraints, lookahead)."""

    def __init__(
        self,
        transition_fn: Optional[TransitionPruneFn] = None,
        terminal_fn: Optional[TerminalPruneFn] = None,
        description: str = "predicate_pruning",
    ) -> None:
        super().__init__(description=description)
        self.transition_fn = transition_fn
        self.terminal_fn = terminal_fn

    def should_prune_transition(
        self,
        problem: "EventSchedulingProblem",
        ctx_before: "ExecutionContext",
        bundle: "TransitionBundle",
        ctx_after: "ExecutionContext",
        internal_costs_after: Tuple[float, ...],
    ) -> bool:
        return bool(self.transition_fn(problem, ctx_before, bundle, ctx_after, internal_costs_after)) if self.transition_fn else False

    def should_prune_terminal(
        self,
        problem: "EventSchedulingProblem",
        ctx: "ExecutionContext",
        internal_costs: Tuple[float, ...],
    ) -> bool:
        return bool(self.terminal_fn(problem, ctx, internal_costs)) if self.terminal_fn else False


class CompositePruningStrategy(PruningStrategy):
    """Composes multiple PruningStrategy layers (OR on transition/terminal prunes; sequential on bucket pruning)."""

    def __init__(self, strategies: Sequence[PruningStrategy], description: str = "composite_pruning") -> None:
        super().__init__(description=description)
        self.strategies: Tuple[PruningStrategy, ...] = tuple(strategies)

    def should_prune_transition(
        self,
        problem: "EventSchedulingProblem",
        ctx_before: "ExecutionContext",
        bundle: "TransitionBundle",
        ctx_after: "ExecutionContext",
        internal_costs_after: Tuple[float, ...],
    ) -> bool:
        return any(
            s.should_prune_transition(problem, ctx_before, bundle, ctx_after, internal_costs_after)
            for s in self.strategies
        )

    def should_prune_terminal(
        self,
        problem: "EventSchedulingProblem",
        ctx: "ExecutionContext",
        internal_costs: Tuple[float, ...],
    ) -> bool:
        return any(s.should_prune_terminal(problem, ctx, internal_costs) for s in self.strategies)

    def prune_bucket(
        self,
        problem: "EventSchedulingProblem",
        labels: List["ScheduleLabel"],
        non_monotone_tags: FrozenSet[str],
        eps: float = 1e-9,
    ) -> List["ScheduleLabel"]:
        cur = labels
        for s in self.strategies:
            cur = s.prune_bucket(problem, cur, non_monotone_tags, eps=eps)
            if not cur:
                break
        return cur
