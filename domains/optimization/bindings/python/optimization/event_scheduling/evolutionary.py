"""Open-system multi-objective evolutionary / genetic scheduler (NSGA-II + dynamic queue discovery)."""

from __future__ import annotations

import math
import random
import time
from dataclasses import dataclass, field
from typing import Any, Callable, Dict, List, Optional, Sequence, Set, Tuple

from ..problem import pareto_dominates
from .context import ExecutionContext, StaticContextBase
from .problem import EventSchedulingProblem
from .solver import ScheduleLabel, SolveReport, _build_pareto_report


@dataclass
class OpenScheduleGenome:
    priority_order: List[str]
    branch_keys: List[float]
    regime_tokens: List[str]
    token_bias: float = 0.45
    context_index: int = 0


@dataclass
class EvolutionaryOptions:
    population_size: int = 64
    generations: int = 60
    crossover_rate: float = 0.85
    mutation_rate: float = 0.35
    seed: int = 42
    max_steps: int = 64
    eps: float = 1e-9
    on_generation: Optional[Callable[[int, int, List[StaticContextBase]], None]] = None


@dataclass
class EvolutionarySolveReport:
    report: SolveReport
    generations_run: int = 0
    evaluations: int = 0
    feasible_evaluations: int = 0
    discovered_tokens: Set[str] = field(default_factory=set)


@dataclass
class _Individual:
    genome: OpenScheduleGenome
    feasible: bool = False
    completed_steps: int = 0
    costs: Tuple[float, ...] = ()
    terminal: Optional[ScheduleLabel] = None
    rank: int = 0
    crowding: float = 0.0


def _fast_non_dominated_sort(pop: Sequence[_Individual], eps: float) -> Tuple[List[List[int]], List[int]]:
    n = len(pop)
    dominated: List[List[int]] = [[] for _ in range(n)]
    dom_count = [0] * n
    rank = [0] * n

    def prec(i: int, j: int) -> bool:
        a, b = pop[i], pop[j]
        if a.feasible != b.feasible:
            return a.feasible
        if not a.feasible and not b.feasible:
            return a.completed_steps > b.completed_steps
        return pareto_dominates(a.costs, b.costs, eps=eps)

    for p in range(n):
        for q in range(p + 1, n):
            if prec(p, q):
                dominated[p].append(q)
                dom_count[q] += 1
            elif prec(q, p):
                dominated[q].append(p)
                dom_count[p] += 1

    fronts: List[List[int]] = []
    cur = [i for i in range(n) if dom_count[i] == 0]
    k = 0
    while cur:
        nxt: List[int] = []
        for p in cur:
            rank[p] = k
            for q in dominated[p]:
                dom_count[q] -= 1
                if dom_count[q] == 0:
                    nxt.append(q)
        fronts.append(cur)
        cur = sorted(nxt)
        k += 1
    return fronts, rank


class OpenEvolutionaryScheduler:
    """NSGA-II evolutionary scheduler designed for large, open, dynamically expanding event queues."""

    def solve(
        self,
        problem: EventSchedulingProblem,
        static_contexts: Sequence[StaticContextBase],
        options: Optional[EvolutionaryOptions] = None,
    ) -> EvolutionarySolveReport:
        opts = options or EvolutionaryOptions()
        t0 = time.perf_counter()
        ctxs = list(static_contexts)
        if not ctxs:
            return EvolutionarySolveReport(report=_build_pareto_report(problem, [], eps=opts.eps))
        for st in ctxs:
            problem.bind_context(st)

        rng = random.Random(opts.seed)
        pop_n = max(4, opts.population_size)
        base_targets = list(problem.target_keys())
        seeded_orders = [list(o) for o in problem.seed_priority_orders(ctxs[0])]
        vocab: Set[str] = {"", "Night", "NightBus", "Shinkansen", "DayHighwayBus", "LocalRail", "Taxi", "Stage[", "StayOrigin", "skip_"}
        archive: List[ScheduleLabel] = []
        archive_sigs: Set[Any] = set()
        total_evals = 0
        feasible_evals = 0

        def extract_tokens(label: str) -> None:
            for m in ("NightBus", "Night", "Shinkansen", "DayHighwayBus", "RegionalExp",
                      "LocalRail", "Taxi", "Stage[", "StayOrigin"):
                if m in label:
                    vocab.add(m)
            if "_via_" in label:
                tok = label.split("_via_", 1)[1]
                if tok and len(tok) <= 40:
                    vocab.add(tok)

        def decode(ind: _Individual) -> None:
            nonlocal total_evals, feasible_evals
            total_evals += 1
            ind.feasible = False
            ind.terminal = None
            ind.completed_steps = 0

            st = ctxs[ind.genome.context_index % len(ctxs)]
            init_s = problem.initial_state(st)
            cur_ctx = ExecutionContext(st, init_s, ())
            cur_costs = problem.initial_internal_costs(st, init_s)
            logs: List[str] = []

            for step in range(opts.max_steps):
                if problem.is_terminal(cur_ctx):
                    if not problem.should_prune_terminal(cur_ctx, cur_costs):
                        ind.feasible = True
                        ind.costs = cur_costs
                        ind.terminal = ScheduleLabel(cur_ctx, cur_costs, tuple(logs))
                        feasible_evals += 1
                    return

                lazy_target = next((t for t in ind.genome.priority_order if t not in cur_ctx.state.completed_events), "")
                lazy_q = problem.expand_transitions_for_target(cur_ctx, lazy_target)
                if lazy_q is not None and len(lazy_q) > 0:
                    queue = list(lazy_q)
                    for b in queue:
                        extract_tokens(b.label)
                    candidates = list(range(len(queue)))
                else:
                    queue = list(problem.expand_all_transitions(cur_ctx))
                    if not queue:
                        return
                    for b in queue:
                        extract_tokens(b.label)
                    by_target: Dict[str, List[int]] = {}
                    for i, b in enumerate(queue):
                        by_target.setdefault(problem.bundle_target_key(b), []).append(i)
                    chosen_target = next((t for t in ind.genome.priority_order if t in by_target), None)
                    if chosen_target is None:
                        chosen_target = sorted(by_target.keys())[0]
                    candidates = by_target[chosen_target]

                while len(ind.genome.branch_keys) <= step:
                    ind.genome.branch_keys.append(rng.random())
                while len(ind.genome.regime_tokens) <= step:
                    ind.genome.regime_tokens.append("")

                u = min(1.0 - 1e-12, max(0.0, ind.genome.branch_keys[step]))
                pref = ind.genome.regime_tokens[step]
                pool = candidates
                if pref and u < ind.genome.token_bias:
                    matched = [idx for idx in candidates if pref in queue[idx].label]
                    if matched:
                        pool = matched

                start_pick = int(math.floor(u * len(pool))) % len(pool)
                stepped = False
                tried: Set[int] = set()
                for off in range(len(pool)):
                    c_idx = pool[(start_pick + off) % len(pool)]
                    tried.add(c_idx)
                    bundle = queue[c_idx]
                    res = problem.execute_bundle(cur_ctx, bundle, cur_costs)
                    if res is not None:
                        cur_ctx, cur_costs, s_logs = res
                        logs.extend(s_logs)
                        ind.completed_steps += 1
                        stepped = True
                        break
                if not stepped and len(pool) < len(candidates):
                    for c_idx in candidates:
                        if c_idx in tried:
                            continue
                        bundle = queue[c_idx]
                        res = problem.execute_bundle(cur_ctx, bundle, cur_costs)
                        if res is not None:
                            cur_ctx, cur_costs, s_logs = res
                            logs.extend(s_logs)
                            ind.completed_steps += 1
                            stepped = True
                            break
                if not stepped:
                    return

            if problem.is_terminal(cur_ctx) and not problem.should_prune_terminal(cur_ctx, cur_costs):
                ind.feasible = True
                ind.costs = cur_costs
                ind.terminal = ScheduleLabel(cur_ctx, cur_costs, tuple(logs))
                feasible_evals += 1

        def update_archive(pop: Sequence[_Individual]) -> None:
            nonlocal archive, archive_sigs
            added = False
            for ind in pop:
                if not ind.feasible or ind.terminal is None:
                    continue
                sig = (ind.terminal.internal_costs, problem.terminal_signature(ind.terminal.ctx, ind.terminal.internal_costs))
                if sig in archive_sigs:
                    continue
                if any(pareto_dominates(a.internal_costs, ind.terminal.internal_costs, eps=opts.eps) for a in archive):
                    continue
                archive_sigs.add(sig)
                archive.append(ind.terminal)
                added = True
            if not added:
                return
            kept = [
                a for i, a in enumerate(archive)
                if not any(pareto_dominates(archive[j].internal_costs, a.internal_costs, eps=opts.eps) for j in range(len(archive)) if j != i)
            ]
            archive = kept
            archive_sigs = {
                (a.internal_costs, problem.terminal_signature(a.ctx, a.internal_costs)) for a in archive
            }

        def random_token() -> str:
            return rng.choice(sorted(vocab)) if vocab else ""

        def make_random_genome(init_idx: int) -> OpenScheduleGenome:
            if seeded_orders and init_idx < min(pop_n // 2, len(seeded_orders) * 3):
                ord_list = list(seeded_orders[init_idx % len(seeded_orders)])
            else:
                ord_list = list(base_targets)
                if init_idx > 0 and len(ord_list) > 1:
                    rng.shuffle(ord_list)
            steps = max(len(base_targets) + 2, 4)
            seed_map = {1: "Shinkansen", 2: "Night", 3: "DayHighwayBus", 4: "Taxi"}
            seed_tok = seed_map.get(init_idx % 5, "")
            return OpenScheduleGenome(
                priority_order=ord_list,
                branch_keys=[rng.random() for _ in range(steps)],
                regime_tokens=[seed_tok if (init_idx % 5 != 0) else random_token() for _ in range(steps)],
                token_bias=0.85 if (init_idx % 5 != 0) else rng.random(),
                context_index=rng.randrange(len(ctxs)),
            )

        def assign_rank_crowding(pop: List[_Individual]) -> None:
            fronts, ranks = _fast_non_dominated_sort(pop, opts.eps)
            for i, ind in enumerate(pop):
                ind.rank = ranks[i]
                ind.crowding = 0.0
            m = len(problem.objectives)
            for front in fronts:
                if len(front) <= 2:
                    for idx in front:
                        pop[idx].crowding = float("inf")
                    continue
                for d in range(m):
                    f_sorted = sorted(front, key=lambda idx: pop[idx].costs[d] if pop[idx].feasible else float("inf"))
                    pop[f_sorted[0]].crowding = float("inf")
                    pop[f_sorted[-1]].crowding = float("inf")
                    if not (pop[f_sorted[0]].feasible and pop[f_sorted[-1]].feasible):
                        continue
                    span = pop[f_sorted[-1]].costs[d] - pop[f_sorted[0]].costs[d]
                    if span <= 1e-12:
                        continue
                    for k in range(1, len(f_sorted) - 1):
                        if math.isfinite(pop[f_sorted[k]].crowding):
                            pop[f_sorted[k]].crowding += (
                                pop[f_sorted[k + 1]].costs[d] - pop[f_sorted[k - 1]].costs[d]
                            ) / span

        def better(a: _Individual, b: _Individual) -> bool:
            return (a.rank < b.rank) if a.rank != b.rank else (a.crowding > b.crowding)

        def tournament(pop: Sequence[_Individual]) -> OpenScheduleGenome:
            i, j = rng.randrange(len(pop)), rng.randrange(len(pop))
            return pop[i].genome if better(pop[i], pop[j]) else pop[j].genome

        def crossover(p1: OpenScheduleGenome, p2: OpenScheduleGenome) -> OpenScheduleGenome:
            if rng.random() > opts.crossover_rate:
                return OpenScheduleGenome(
                    list(p1.priority_order), list(p1.branch_keys), list(p1.regime_tokens), p1.token_bias, p1.context_index
                )
            ord_c = list(p1.priority_order)
            n = len(p1.priority_order)
            if n >= 2 and len(p2.priority_order) == n:
                a, b = sorted((rng.randrange(n), rng.randrange(n)))
                ord_c = [""] * n
                taken = set()
                for i in range(a, b + 1):
                    ord_c[i] = p1.priority_order[i]
                    taken.add(ord_c[i])
                w = (b + 1) % n
                for step in range(n):
                    gene = p2.priority_order[(b + 1 + step) % n]
                    if gene not in taken:
                        ord_c[w] = gene
                        taken.add(gene)
                        w = (w + 1) % n

            klen = max(len(p1.branch_keys), len(p2.branch_keys))
            bkeys = []
            rtoks = []
            for i in range(klen):
                k1 = p1.branch_keys[i] if i < len(p1.branch_keys) else rng.random()
                k2 = p2.branch_keys[i] if i < len(p2.branch_keys) else rng.random()
                bkeys.append(k1 if rng.random() < 0.5 else 0.5 * (k1 + k2))
                t1 = p1.regime_tokens[i] if i < len(p1.regime_tokens) else ""
                t2 = p2.regime_tokens[i] if i < len(p2.regime_tokens) else ""
                rtoks.append(t1 if rng.random() < 0.5 else t2)
            return OpenScheduleGenome(
                priority_order=ord_c,
                branch_keys=bkeys,
                regime_tokens=rtoks,
                token_bias=p1.token_bias if rng.random() < 0.5 else p2.token_bias,
                context_index=p1.context_index if rng.random() < 0.5 else p2.context_index,
            )

        def mutate(g: OpenScheduleGenome) -> None:
            n = len(g.priority_order)
            if n >= 2 and rng.random() < opts.mutation_rate:
                op = rng.randrange(4)
                a, b = sorted((rng.randrange(n), rng.randrange(n)))
                if op == 0:
                    g.priority_order[a], g.priority_order[b] = g.priority_order[b], g.priority_order[a]
                elif op == 1 and a < b:
                    g.priority_order[a : b + 1] = list(reversed(g.priority_order[a : b + 1]))
                elif op == 2 and a < b:
                    moved = g.priority_order.pop(b)
                    g.priority_order.insert(a, moved)
                elif n >= 4:
                    blen = min(2 + rng.randrange(2), n - 1)
                    start = rng.randrange(n - blen + 1)
                    block = g.priority_order[start : start + blen]
                    del g.priority_order[start : start + blen]
                    ins = rng.randrange(len(g.priority_order) + 1)
                    g.priority_order[ins:ins] = block
            for i in range(len(g.branch_keys)):
                if rng.random() < opts.mutation_rate * 0.6:
                    g.branch_keys[i] = rng.random()
                if i < len(g.regime_tokens) and rng.random() < opts.mutation_rate * 0.5:
                    g.regime_tokens[i] = "" if rng.random() < 0.35 else random_token()
            if rng.random() < opts.mutation_rate * 0.4:
                g.token_bias = rng.random()
            if len(ctxs) > 1 and rng.random() < opts.mutation_rate * 0.3:
                g.context_index = rng.randrange(len(ctxs))

        pop = [_Individual(genome=make_random_genome(i)) for i in range(pop_n)]
        for ind in pop:
            decode(ind)
        update_archive(pop)
        assign_rank_crowding(pop)

        for gen in range(opts.generations):
            if opts.on_generation is not None:
                opts.on_generation(gen, len(archive), ctxs)
            offspring: List[_Individual] = []
            for i in range(pop_n):
                if i == 0 and gen % 5 == 0:
                    child_g = make_random_genome(gen + i + 1)
                else:
                    child_g = crossover(tournament(pop), tournament(pop))
                    mutate(child_g)
                ind = _Individual(genome=child_g)
                decode(ind)
                offspring.append(ind)
            update_archive(offspring)
            combined = pop + offspring
            assign_rank_crowding(combined)
            combined.sort(key=lambda x: (x.rank, -x.crowding))
            pop = combined[:pop_n]

        rep = _build_pareto_report(problem, archive, eps=opts.eps)
        rep.states_expanded = total_evals
        rep.elapsed_seconds = time.perf_counter() - t0
        return EvolutionarySolveReport(
            report=rep,
            generations_run=opts.generations,
            evaluations=total_evals,
            feasible_evaluations=feasible_evals,
            discovered_tokens=vocab,
        )
