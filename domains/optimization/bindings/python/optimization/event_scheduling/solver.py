"""Exact tag-protected Pareto DP solver and exhaustive trajectory tree verification oracle."""

from __future__ import annotations

import time
from dataclasses import dataclass, field
from typing import Any, Dict, FrozenSet, List, Sequence, Set, Tuple

from ..problem import OptimizationSolution, ParetoFront, non_dominated_indices
from .context import ExecutionContext, StaticContextBase
from .event import EventSchedule
from .problem import EventSchedulingProblem
from .pruning import ExactTagProtectedDominancePruning, PruningStrategy


@dataclass
class ScheduleLabel:
    ctx: ExecutionContext
    internal_costs: Tuple[float, ...]
    logs: Tuple[str, ...] = ()


@dataclass(frozen=True)
class ScheduleSolution:
    ctx: ExecutionContext
    logs: Tuple[str, ...] = ()
    schedule: EventSchedule = field(default_factory=EventSchedule)


@dataclass
class SolveReport:
    front: ParetoFront[ScheduleSolution]
    states_expanded: int = 0
    labels_pruned: int = 0
    terminal_count: int = 0
    elapsed_seconds: float = 0.0

    def unique_internal_cost_vectors(self) -> Set[Tuple[float, ...]]:
        return {sol.internal_costs for sol in self.front.solutions}


class ExactParetoDPSolver:
    def __init__(self, eps: float = 1e-9, bucket_pruner: Optional[PruningStrategy] = None) -> None:
        self.eps = eps
        self.bucket_pruner: PruningStrategy = bucket_pruner or ExactTagProtectedDominancePruning()

    def state_dominates(
        self,
        problem: EventSchedulingProblem,
        a: ScheduleLabel,
        b: ScheduleLabel,
        non_monotone_tags: FrozenSet[str],
    ) -> bool:
        return self.bucket_pruner.dominates_in_bucket(problem, a, b, non_monotone_tags, eps=self.eps)

    def _prune(
        self,
        problem: EventSchedulingProblem,
        labels: List[ScheduleLabel],
        nm_tags: FrozenSet[str],
    ) -> List[ScheduleLabel]:
        return self.bucket_pruner.prune_bucket(problem, labels, nm_tags, eps=self.eps)

    def solve(
        self,
        problem: EventSchedulingProblem,
        static_contexts: Sequence[StaticContextBase],
    ) -> SolveReport:
        t0 = time.perf_counter()
        terminals: List[ScheduleLabel] = []
        expanded = 0
        pruned = 0

        for static in static_contexts:
            problem.bind_context(static)
            nm_tags = problem.collect_non_monotone_tags(static)
            init_s = problem.initial_state(static)
            init_ctx = ExecutionContext(static, init_s, ())
            init_c = problem.initial_internal_costs(static, init_s)
            frontier: Dict[Any, List[ScheduleLabel]] = {
                problem.bucket_key(init_s): [ScheduleLabel(init_ctx, init_c, ())]
            }

            while frontier:
                nxt_map: Dict[Any, List[ScheduleLabel]] = {}
                for _, lbls in frontier.items():
                    for lb in lbls:
                        if problem.is_terminal(lb.ctx):
                            if not problem.should_prune_terminal(lb.ctx, lb.internal_costs):
                                terminals.append(lb)
                            continue
                        expanded += 1
                        for bundle in problem.expand_all_transitions(lb.ctx):
                            res = problem.execute_bundle(lb.ctx, bundle, lb.internal_costs)
                            if res is None:
                                continue
                            n_ctx, n_costs, s_logs = res
                            bkey = problem.bucket_key(n_ctx.state)
                            nxt_map.setdefault(bkey, []).append(
                                ScheduleLabel(n_ctx, n_costs, lb.logs + tuple(s_logs))
                            )
                frontier = {}
                for k, v in nxt_map.items():
                    kept = self._prune(problem, v, nm_tags)
                    pruned += len(v) - len(kept)
                    if kept:
                        frontier[k] = kept

        report = _build_pareto_report(problem, terminals, eps=self.eps)
        report.states_expanded = expanded
        report.labels_pruned = pruned
        report.elapsed_seconds = time.perf_counter() - t0
        return report


class ExhaustiveTreeSolver:
    """Unpruned exhaustive trajectory tree enumerator for formal DP equivalence verification."""

    def __init__(self, eps: float = 1e-9) -> None:
        self.eps = eps

    def solve(
        self,
        problem: EventSchedulingProblem,
        static_contexts: Sequence[StaticContextBase],
    ) -> SolveReport:
        t0 = time.perf_counter()
        terminals: List[ScheduleLabel] = []
        expanded = 0

        for static in static_contexts:
            problem.bind_context(static)
            init_s = problem.initial_state(static)
            init_ctx = ExecutionContext(static, init_s, ())
            init_c = problem.initial_internal_costs(static, init_s)
            stack: List[ScheduleLabel] = [ScheduleLabel(init_ctx, init_c, ())]
            while stack:
                cur = stack.pop()
                if problem.is_terminal(cur.ctx):
                    if not problem.should_prune_terminal(cur.ctx, cur.internal_costs):
                        terminals.append(cur)
                    continue
                expanded += 1
                for bundle in problem.expand_all_transitions(cur.ctx):
                    res = problem.execute_bundle(cur.ctx, bundle, cur.internal_costs)
                    if res is not None:
                        n_ctx, n_costs, s_logs = res
                        stack.append(ScheduleLabel(n_ctx, n_costs, cur.logs + tuple(s_logs)))

        report = _build_pareto_report(problem, terminals, eps=self.eps)
        report.states_expanded = expanded
        report.labels_pruned = 0
        report.elapsed_seconds = time.perf_counter() - t0
        return report


def _build_pareto_report(
    problem: EventSchedulingProblem,
    terminals: Sequence[ScheduleLabel],
    eps: float = 1e-9,
) -> SolveReport:
    vecs = [t.internal_costs for t in terminals]
    nd_idx = non_dominated_indices(vecs, eps=eps)

    solutions: List[OptimizationSolution[ScheduleSolution]] = []
    seen = set()
    for idx in nd_idx:
        cand = terminals[idx]
        sig = (cand.internal_costs, problem.terminal_signature(cand.ctx, cand.internal_costs))
        if sig in seen:
            continue
        seen.add(sig)
        pub = problem.objectives.to_public(cand.internal_costs)
        sched = problem.build_schedule(cand.ctx)
        solutions.append(
            OptimizationSolution(
                decision=ScheduleSolution(ctx=cand.ctx, logs=cand.logs, schedule=sched),
                internal_costs=cand.internal_costs,
                public_costs=pub,
            )
        )

    solutions.sort(key=lambda s: s.internal_costs)
    return SolveReport(
        front=ParetoFront(objectives=problem.objectives.specs, solutions=solutions),
        terminal_count=len(terminals),
    )
