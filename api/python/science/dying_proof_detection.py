"""Online Detection of Dying Proofs During Live Proof Construction (Wave 5 Paper P14; ADR 0239).

Reusable scientific engine paired with the machine-checked Lean 4.36.0 formalization in
`formal/lean/Noetarium/Semantics/DyingProofDetection.lean`.

Core abstractions (strictly separating semantics, signals, decision policies, and auditing):
  1. `ProofHypergraph`: Directed bipartite tactic-obligation hypergraph preserving shared
     metavariable constraints, closed-obligation completion, and verified commuting 2-cells.
  2. `compute_ollivier_ricci_curvature`: Exact discrete half-lazy Ollivier-Ricci curvature
     `kappa(u, v) = 1 - W_1(mu_u, mu_v) / d(u, v)` solved via exact Wasserstein-1 optimal
     transport LP (`scipy.optimize.linprog` with HiGHS), with degree/size summaries for
     degree-controlled residualization.
  3. `compute_parity_obstruction_witness`: Exact Z/2Z parity obstruction witness and
     dual-solution constructor for Vol VI Ch. 8 matched signed-cycle counterexamples.
  4. `evaluate_stopping_policies`: Crosses all 5 signal families (length, recurrence,
     progress estimator, degree-controlled Ollivier-Ricci curvature, structural witness)
     with all 3 decision policies (Fixed Threshold, anytime-valid E-valuator e-process,
     Luby Restarts) under the optimal action rule `stop iff p_r > p_c` with full compute
     accounting and single-coin first-stop audited continuation.
  5. `single_coin_audit_sample_size` and `simulate_single_coin_vs_multistep_audit`:
     Exact binomial audit sample-size calculator (verifying `N = 6,545` stops for `>= 299`
     audits at `5%` rate and `95%` confidence) and empirical Horvitz-Thompson IPW audit
     simulator contrasting single-coin auditing against `k`-step exponential collapse.
"""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass, field
from fractions import Fraction
import hashlib
import math
import os
import pathlib
import re
from typing import Any, Callable, Iterable, Mapping, Sequence

import numpy as np
from scipy.optimize import linprog
from scipy.stats import binom, beta as beta_dist


# ---------------------------------------------------------------------------
# 1. Directed Hypergraph Tactic-Obligation Semantics
# ---------------------------------------------------------------------------


@dataclass
class GoalNode:
    """An obligation node inside a live proof-search hypergraph."""

    goal_id: int
    depth: int
    term_length: int
    state_hash: str
    shared_metavars: frozenset[str] = field(default_factory=frozenset)
    metavar_reqs: dict[str, int] = field(default_factory=dict)
    status: str = "open"  # "open", "closed", "failed"


@dataclass
class TacticHyperedge:
    """A directed tactic hyperedge expanding one parent goal into zero or more child goals."""

    edge_id: int
    step: int
    parent_goal: int
    child_goals: tuple[int, ...]
    tactic_family: str
    cost: float = 1.0
    shared_constraints: dict[str, int] = field(default_factory=dict)


@dataclass
class CommutingFace:
    """A verified commuting 2-cell identifying two distinct proof routes with matching endpoints."""

    source_goal: int
    target_goal: int
    route_a: tuple[int, ...]
    route_b: tuple[int, ...]
    verified: bool = True


class ProofHypergraph:
    """Directed bipartite tactic-obligation hypergraph preserving shared metavariables.

    Unlike a label-blind undirected projection, `ProofHypergraph` explicitly preserves:
      - conjunctive child obligations emitted by multi-goal tactics,
      - shared metavariable requirements across sibling obligations,
      - global metavariable unification store constraints, and
      - independently verified commuting 2-cells killing spurious diamond 1-cycles.
    """

    def __init__(self) -> None:
        self.goals: dict[int, GoalNode] = {}
        self.tactics: dict[int, TacticHyperedge] = {}
        self.global_store: dict[str, int] = {}
        self.commuting_faces: list[CommutingFace] = []
        self._next_goal_id: int = 0
        self._next_edge_id: int = 0
        self.state_visit_counts: dict[str, int] = {}
        self.trajectory_hashes: list[str] = []

    def add_goal(
        self,
        depth: int,
        term_length: int,
        state_hash: str,
        shared_metavars: Iterable[str] = (),
        metavar_reqs: Mapping[str, int] | None = None,
        status: str = "open",
        goal_id: int | None = None,
    ) -> int:
        """Add an obligation node and return its assigned integer ID.

        When `goal_id` is supplied explicitly, validates that it is unused and binds
        that immutable vertex ID directly (advancing `_next_goal_id` past it).
        """
        if goal_id is not None:
            gid = int(goal_id)
            if gid < 0:
                raise ValueError(f"goal_id must be nonnegative, got {gid}")
            if gid in self.goals:
                raise ValueError(f"Duplicate immutable goal_id {gid}")
            if gid >= self._next_goal_id:
                self._next_goal_id = gid + 1
        else:
            gid = self._next_goal_id
            self._next_goal_id += 1
        node = GoalNode(
            goal_id=gid,
            depth=depth,
            term_length=term_length,
            state_hash=state_hash,
            shared_metavars=frozenset(shared_metavars),
            metavar_reqs=dict(metavar_reqs or {}),
            status=status,
        )
        self.goals[gid] = node
        self.state_visit_counts[state_hash] = self.state_visit_counts.get(state_hash, 0) + 1
        self.trajectory_hashes.append(state_hash)
        return gid

    def apply_tactic_hyperedge(
        self,
        step: int,
        parent_goal: int,
        child_specs: Sequence[dict[str, Any]],
        tactic_family: str = "apply",
        cost: float = 1.0,
        shared_constraints: Mapping[str, int] | None = None,
    ) -> int:
        """Expand an open obligation `parent_goal` via a directed tactic hyperedge."""
        if parent_goal not in self.goals:
            raise KeyError(f"Unknown parent goal {parent_goal}")
        child_ids: list[int] = []
        for spec in child_specs:
            explicit_gid = spec.get("goal_id")
            cid = self.add_goal(
                depth=int(spec.get("depth", self.goals[parent_goal].depth + 1)),
                term_length=int(spec.get("term_length", self.goals[parent_goal].term_length)),
                state_hash=str(spec.get("state_hash", f"g_{self._next_goal_id}")),
                shared_metavars=spec.get("shared_metavars", ()),
                metavar_reqs=spec.get("metavar_reqs"),
                status=str(spec.get("status", "open")),
                goal_id=int(explicit_gid) if explicit_gid is not None else None,
            )
            child_ids.append(cid)
        self.goals[parent_goal].status = "closed"
        eid = self._next_edge_id
        self._next_edge_id += 1
        edge = TacticHyperedge(
            edge_id=eid,
            step=step,
            parent_goal=parent_goal,
            child_goals=tuple(child_ids),
            tactic_family=tactic_family,
            cost=float(cost),
            shared_constraints=dict(shared_constraints or {}),
        )
        self.tactics[eid] = edge
        if shared_constraints:
            for k, v in shared_constraints.items():
                self.global_store[k] = v
        return eid

    def add_commuting_face(
        self,
        source_goal: int,
        target_goal: int,
        route_a: Sequence[int],
        route_b: Sequence[int],
        verified: bool = True,
    ) -> None:
        """Attach a verified commuting 2-cell identifying two routes with identical endpoints."""
        self.commuting_faces.append(
            CommutingFace(
                source_goal=source_goal,
                target_goal=target_goal,
                route_a=tuple(route_a),
                route_b=tuple(route_b),
                verified=verified,
            )
        )

    def open_goals(self) -> list[GoalNode]:
        """Return currently open obligation nodes."""
        return [g for g in self.goals.values() if g.status == "open"]

    def check_coupled_vs_independent_solvability(self) -> dict[str, Any]:
        """Compare naive independent subgoal solvability against coupled metavariable solvability.

        Mirrors Lean Theorem `shared_metavar_breaks_independent_split`: each open goal is
        checked against `global_store` individually, and all open goals are checked jointly
        for conflicting assignments to any shared metavariable.
        """
        open_nodes = self.open_goals()
        independent_ok = True
        for g in open_nodes:
            for mvar, req_val in g.metavar_reqs.items():
                if mvar in self.global_store and self.global_store[mvar] != req_val:
                    independent_ok = False
                    break

        joint_store: dict[str, int] = dict(self.global_store)
        conflicts: list[dict[str, Any]] = []
        for g in open_nodes:
            for mvar, req_val in g.metavar_reqs.items():
                if mvar in joint_store and joint_store[mvar] != req_val:
                    conflicts.append(
                        {
                            "metavar": mvar,
                            "existing_value": joint_store[mvar],
                            "conflicting_value": req_val,
                            "goal_id": g.goal_id,
                        }
                    )
                else:
                    joint_store[mvar] = req_val

        coupled_ok = independent_ok and len(conflicts) == 0
        return {
            "open_goal_count": len(open_nodes),
            "independently_solvable": independent_ok,
            "coupled_solvable": coupled_ok,
            "independent_split_fails": independent_ok and (not coupled_ok),
            "metavar_conflicts": conflicts,
        }

    def to_undirected_projection(self, collapse_by_hash: bool = False) -> dict[Any, set[Any]]:
        """Build the unweighted undirected graph projection of the observed hypergraph.

        If `collapse_by_hash=True`, vertices sharing identical `state_hash` are merged
        (creating cycles upon state recurrence); otherwise goal IDs remain distinct nodes
        with undirected edges connecting parents to children and sharing metavariables.
        """
        adj: dict[Any, set[Any]] = {}

        def _vid(gid: int) -> Any:
            return self.goals[gid].state_hash if collapse_by_hash else gid

        for gid in self.goals:
            adj.setdefault(_vid(gid), set())

        for edge in self.tactics.values():
            u = _vid(edge.parent_goal)
            adj.setdefault(u, set())
            for cid in edge.child_goals:
                v = _vid(cid)
                adj.setdefault(v, set())
                if u != v:
                    adj[u].add(v)
                    adj[v].add(u)

        # Connect sibling open goals sharing a metavariable so projection exposes coupling topology
        mvar_to_nodes: dict[str, list[Any]] = {}
        for gid, g in self.goals.items():
            v = _vid(gid)
            for m in g.shared_metavars:
                mvar_to_nodes.setdefault(m, []).append(v)
        for nodes in mvar_to_nodes.values():
            uniq = list(dict.fromkeys(nodes))
            for i in range(len(uniq)):
                for j in range(i + 1, len(uniq)):
                    u, v = uniq[i], uniq[j]
                    if u != v:
                        adj[u].add(v)
                        adj[v].add(u)
        return adj

    def betti_1(self, include_commuting_faces: bool = True, collapse_by_hash: bool = False) -> int:
        """Compute first Betti number `beta_1 = |E| - |V| + C - |verified_faces|` (floored at 0)."""
        adj = self.to_undirected_projection(collapse_by_hash=collapse_by_hash)
        n_nodes = len(adj)
        if n_nodes == 0:
            return 0
        n_edges = sum(len(nbrs) for nbrs in adj.values()) // 2
        n_comp = _count_connected_components(adj)
        raw_b1 = max(0, n_edges - n_nodes + n_comp)
        if include_commuting_faces:
            n_faces = sum(1 for f in self.commuting_faces if f.verified)
            return max(0, raw_b1 - n_faces)
        return raw_b1


# ---------------------------------------------------------------------------
# 2. Exact Discrete Half-Lazy Ollivier-Ricci Curvature (Exact W_1 via HiGHS)
# ---------------------------------------------------------------------------


@dataclass
class OllivierCurvatureResult:
    """Summary and per-edge exact discrete Ollivier-Ricci curvature on an unweighted graph."""

    edge_curvatures: dict[tuple[Any, Any], float]
    mean_curvature: float
    min_curvature: float
    max_curvature: float
    std_curvature: float
    n_nodes: int
    n_edges: int
    n_components: int
    betti_1: int
    mean_degree: float
    degree_sequence: list[int]
    alpha: float


def _normalize_graph(
    graph: Mapping[Any, Iterable[Any]] | tuple[int, Sequence[tuple[int, int]]] | ProofHypergraph,
) -> dict[Any, set[Any]]:
    """Normalize supported graph inputs into a symmetric loopless adjacency dictionary."""
    if isinstance(graph, ProofHypergraph):
        return graph.to_undirected_projection(collapse_by_hash=False)
    if isinstance(graph, tuple) and len(graph) == 2 and isinstance(graph[0], int):
        n_nodes, edges = graph
        adj: dict[Any, set[Any]] = {i: set() for i in range(n_nodes)}
        for u, v in edges:
            adj.setdefault(u, set())
            adj.setdefault(v, set())
            if u != v:
                adj[u].add(v)
                adj[v].add(u)
        return adj
    if isinstance(graph, Mapping):
        adj = {u: set() for u in graph}
        for u, nbrs in graph.items():
            for v in nbrs:
                adj.setdefault(v, set())
                if u != v:
                    adj[u].add(v)
                    adj[v].add(u)
        return adj
    raise TypeError(f"Unsupported graph representation: {type(graph)!r}")


def _count_connected_components(adj: Mapping[Any, set[Any]]) -> int:
    visited: set[Any] = set()
    comps = 0
    for node in adj:
        if node in visited:
            continue
        comps += 1
        q = deque([node])
        visited.add(node)
        while q:
            cur = q.popleft()
            for nb in adj[cur]:
                if nb not in visited:
                    visited.add(nb)
                    q.append(nb)
    return comps


def _bfs_distances_from(adj: Mapping[Any, set[Any]], sources: Iterable[Any]) -> dict[Any, dict[Any, int]]:
    """Compute exact shortest-path distances from each node in `sources` via BFS."""
    dists: dict[Any, dict[Any, int]] = {}
    for src in sources:
        if src in dists:
            continue
        dmap: dict[Any, int] = {src: 0}
        q = deque([src])
        while q:
            cur = q.popleft()
            cd = dmap[cur]
            for nb in adj[cur]:
                if nb not in dmap:
                    dmap[nb] = cd + 1
                    q.append(nb)
        dists[src] = dmap
    return dists


_W1_EXACT_LP_CACHE: dict[tuple[float, int, int, tuple[int, ...]], float] = {}


def _exact_wasserstein_1_lp(
    supp_u: list[Any],
    mass_u: np.ndarray,
    supp_v: list[Any],
    mass_v: np.ndarray,
    dist_matrix: np.ndarray,
    alpha: float = 0.5,
) -> float:
    """Solve exact discrete Wasserstein-1 distance via `scipy.optimize.linprog` (HiGHS).

    Uses an exact in-memory cache keyed by `(alpha, m, k, dist_matrix)` for uniform half-lazy
    marginals so repeated local neighborhood distance matrices reuse the exact HiGHS optimum
    with zero approximation error.
    """
    m = len(supp_u)
    k = len(supp_v)
    cache_key = (round(alpha, 12), m, k, tuple(int(x) for x in dist_matrix.ravel()))
    cached = _W1_EXACT_LP_CACHE.get(cache_key)
    if cached is not None:
        return cached

    c = dist_matrix.reshape(m * k)

    # Row-marginal and column-marginal equality constraints (drop last redundant eq for conditioning)
    n_eq = m + k - 1
    A_eq = np.zeros((n_eq, m * k), dtype=float)
    b_eq = np.zeros(n_eq, dtype=float)
    for i in range(m):
        A_eq[i, i * k : (i + 1) * k] = 1.0
        b_eq[i] = mass_u[i]
    for j in range(k - 1):
        A_eq[m + j, j : m * k : k] = 1.0
        b_eq[m + j] = mass_v[j]

    res = linprog(c, A_eq=A_eq, b_eq=b_eq, bounds=(0.0, None), method="highs")
    if not res.success or res.fun is None:
        raise RuntimeError(f"Wasserstein-1 LP failed: {res.message}")
    val = float(res.fun)
    if len(_W1_EXACT_LP_CACHE) < 50000:
        _W1_EXACT_LP_CACHE[cache_key] = val
    return val


def compute_ollivier_ricci_curvature(
    G: Mapping[Any, Iterable[Any]] | tuple[int, Sequence[tuple[int, int]]] | ProofHypergraph,
    alpha: float = 0.5,
) -> OllivierCurvatureResult:
    """Compute exact discrete Ollivier-Ricci curvature `1 - W_1(mu_u, mu_v) / d(u, v)`.

    Implements Vol VI Ch. 8's exact specification: unweighted shortest-path ground metric
    and half-lazy (`alpha = 0.5`) neighbor distribution at every non-isolated node, with
    `W_1` solved to machine precision via `scipy.optimize.linprog` (HiGHS).
    """
    if not (0.0 <= alpha < 1.0):
        raise ValueError(f"Laziness alpha must lie in [0, 1); got {alpha}")
    adj = _normalize_graph(G)
    # Sort nodes and edges deterministically so HiGHS LP / cache never depends on set hash order
    nodes = sorted(adj.keys(), key=lambda x: (type(x).__name__, str(x)))
    n_nodes = len(nodes)
    deg_seq = sorted(len(adj[u]) for u in nodes)
    n_edges = sum(deg_seq) // 2
    n_comps = _count_connected_components(adj)
    betti_1 = max(0, n_edges - n_nodes + n_comps) if n_nodes > 0 else 0
    mean_deg = float(sum(deg_seq) / n_nodes) if n_nodes > 0 else 0.0

    # Unique undirected edges in deterministic order
    node_idx = {u: i for i, u in enumerate(nodes)}
    edges: list[tuple[Any, Any]] = []
    for u in nodes:
        iu = node_idx[u]
        for v in sorted(adj[u], key=lambda x: node_idx[x]):
            if iu < node_idx[v]:
                edges.append((u, v))

    if not edges:
        return OllivierCurvatureResult(
            edge_curvatures={},
            mean_curvature=0.0,
            min_curvature=0.0,
            max_curvature=0.0,
            std_curvature=0.0,
            n_nodes=n_nodes,
            n_edges=0,
            n_components=n_comps,
            betti_1=betti_1,
            mean_degree=mean_deg,
            degree_sequence=deg_seq,
            alpha=alpha,
        )

    # Precompute BFS distances from all nodes participating in any edge neighborhood
    needed_sources: list[Any] = []
    seen_src: set[Any] = set()
    for u, v in edges:
        for cand in [u] + sorted(adj[u], key=lambda x: node_idx[x]):
            if cand not in seen_src:
                seen_src.add(cand)
                needed_sources.append(cand)
    dists = _bfs_distances_from(adj, needed_sources)

    edge_curvatures: dict[tuple[Any, Any], float] = {}
    for u, v in edges:
        nbrs_u = sorted(adj[u], key=lambda x: node_idx[x])
        nbrs_v = sorted(adj[v], key=lambda x: node_idx[x])
        supp_u = [u] + nbrs_u
        supp_v = [v] + nbrs_v
        mass_u = np.array([alpha] + [(1.0 - alpha) / len(nbrs_u)] * len(nbrs_u), dtype=float)
        mass_v = np.array([alpha] + [(1.0 - alpha) / len(nbrs_v)] * len(nbrs_v), dtype=float)

        dist_mat = np.zeros((len(supp_u), len(supp_v)), dtype=float)
        for i, a in enumerate(supp_u):
            da = dists[a]
            for j, b in enumerate(supp_v):
                dist_mat[i, j] = float(da[b])

        w1 = _exact_wasserstein_1_lp(supp_u, mass_u, supp_v, mass_v, dist_mat, alpha=alpha)
        # Adjacent edge has shortest-path distance d(u, v) = 1
        kappa = 1.0 - w1
        edge_curvatures[(u, v)] = kappa

    vals = np.array(list(edge_curvatures.values()), dtype=float)
    return OllivierCurvatureResult(
        edge_curvatures=edge_curvatures,
        mean_curvature=float(np.mean(vals)),
        min_curvature=float(np.min(vals)),
        max_curvature=float(np.max(vals)),
        std_curvature=float(np.std(vals)),
        n_nodes=n_nodes,
        n_edges=n_edges,
        n_components=n_comps,
        betti_1=betti_1,
        mean_degree=mean_deg,
        degree_sequence=deg_seq,
        alpha=alpha,
    )


# ---------------------------------------------------------------------------
# 3. Vol VI Ch. 8 Matched Parity-Cycle Obstruction Witness
# ---------------------------------------------------------------------------


@dataclass
class ParityObstructionWitness:
    """Exact parity satisfiability / unsatisfiability witness on a signed binary cycle."""

    cycle_length: int
    edge_signs: tuple[int, ...]
    parity_mod2: int
    satisfiable: bool
    witness_solutions: tuple[tuple[int, ...], ...]
    obstruction_certificate: tuple[int, ...] | None
    verified: bool


def compute_parity_obstruction_witness(signed_cycle: Sequence[int]) -> ParityObstructionWitness:
    """Compute exact Z/2Z parity witness for `x_i + x_{i+1} = z_i (mod 2)` on a cycle.

    - If `sum(z_i) mod 2 == 0`: constructs and independently verifies BOTH distinct
      solutions `x_0` (with `x_0[0] = 0`) and `x_1` (with `x_1[0] = 1`).
    - If `sum(z_i) mod 2 == 1`: returns an exact unsatisfiability parity certificate
      citing the full edge cycle whose mod-2 sum is `1 != 0`.
    """
    signs = tuple(int(z) & 1 for z in signed_cycle)
    n = len(signs)
    if n < 3:
        raise ValueError(f"Cycle length must be at least 3; got {n}")
    parity = sum(signs) & 1
    if parity == 0:
        sols: list[tuple[int, ...]] = []
        for b in (0, 1):
            x = [0] * n
            x[0] = b
            for i in range(n - 1):
                x[i + 1] = x[i] ^ signs[i]
            # Independent equation-by-equation verification
            ok = all((x[i] ^ x[(i + 1) % n]) == signs[i] for i in range(n))
            if not ok:
                raise AssertionError("Internal witness verification failed")
            sols.append(tuple(x))
        return ParityObstructionWitness(
            cycle_length=n,
            edge_signs=signs,
            parity_mod2=0,
            satisfiable=True,
            witness_solutions=tuple(sols),
            obstruction_certificate=None,
            verified=True,
        )
    return ParityObstructionWitness(
        cycle_length=n,
        edge_signs=signs,
        parity_mod2=1,
        satisfiable=False,
        witness_solutions=(),
        obstruction_certificate=tuple(range(n)),
        verified=True,
    )


def build_cycle_graph(n: int) -> dict[int, set[int]]:
    """Construct the unlabeled undirected `n`-cycle graph `C_n`."""
    if n < 3:
        raise ValueError(f"Cycle length must be at least 3; got {n}")
    return {i: {(i - 1) % n, (i + 1) % n} for i in range(n)}


def generate_matched_parity_cycle_pair(
    cycle_length: int,
    rng: np.random.Generator,
) -> tuple[dict[str, Any], dict[str, Any]]:
    """Construct a Vol VI Ch. 8 matched even/odd signed cycle pair of length `cycle_length`.

    Both instances share:
      - the exact same unlabeled cycle graph `C_n`,
      - the exact same degree sequence (`[2, ..., 2]`),
      - the exact same first Betti number (`beta_1 = 1`),
      - the exact same half-lazy Ollivier-Ricci curvature, and
      - the exact same random `(n - 1)`-edge prefix of binary signs.
    Only the closing edge `n - 1` differs, yielding one SAT instance (even parity, 2 solutions)
    and one UNSAT instance (odd parity, 0 solutions).
    """
    prefix = [int(b) for b in rng.integers(0, 2, size=cycle_length - 1)]
    prefix_parity = sum(prefix) & 1
    even_signs = tuple(prefix + [prefix_parity])
    odd_signs = tuple(prefix + [1 - prefix_parity])
    graph = build_cycle_graph(cycle_length)

    w_even = compute_parity_obstruction_witness(even_signs)
    w_odd = compute_parity_obstruction_witness(odd_signs)
    assert w_even.satisfiable and not w_odd.satisfiable

    inst_even = {
        "cycle_length": cycle_length,
        "graph": graph,
        "signs": even_signs,
        "prefix": tuple(prefix),
        "satisfiable": True,
        "witness": w_even,
    }
    inst_odd = {
        "cycle_length": cycle_length,
        "graph": graph,
        "signs": odd_signs,
        "prefix": tuple(prefix),
        "satisfiable": False,
        "witness": w_odd,
    }
    return inst_even, inst_odd


# ---------------------------------------------------------------------------
# 4. Single-Coin First-Stop Audit Sample Size & Empirical Simulator
# ---------------------------------------------------------------------------


def min_zero_failure_audits(max_false_stop_rate: float = 0.01, conf: float = 0.95) -> int:
    """Exact minimum zero-failure audits certifying `false_stop_rate <= max_false_stop_rate`."""
    alpha = 1.0 - conf
    n = math.ceil(math.log(alpha) / math.log(1.0 - max_false_stop_rate))
    while (1.0 - max_false_stop_rate) ** (n - 1) <= alpha:
        n -= 1
    while (1.0 - max_false_stop_rate) ** n > alpha:
        n += 1
    return int(n)


def single_coin_audit_sample_size(
    target_audits: int = 299,
    p_audit: float = 0.05,
    conf: float = 0.95,
) -> dict[str, Any]:
    """Compute exact minimum number of first stops `N` guaranteeing `P(Bin(N, p) >= target) >= conf`.

    For the Vol VI Ch. 8 benchmark defaults (`target_audits=299`, `p_audit=0.05`, `conf=0.95`),
    returns exact `N = 6,545` stops (`P(X >= 299 | N = 6544) = 0.949769 < 0.95 <= 0.950057`).
    """
    if target_audits < 1 or not (0.0 < p_audit < 1.0) or not (0.0 < conf < 1.0):
        raise ValueError("Invalid parameters for binomial audit sample size")

    lo = target_audits
    hi = max(target_audits + 1, int(math.ceil(target_audits / p_audit)) + 50)
    while binom.sf(target_audits - 1, hi, p_audit) < conf:
        hi *= 2

    while lo < hi:
        mid = (lo + hi) // 2
        if binom.sf(target_audits - 1, mid, p_audit) >= conf:
            hi = mid
        else:
            lo = mid + 1

    n_exact = int(lo)
    prob_at_n = float(binom.sf(target_audits - 1, n_exact, p_audit))
    prob_at_n_minus_1 = float(binom.sf(target_audits - 1, n_exact - 1, p_audit))
    exp_audits = n_exact * p_audit
    var_audits = n_exact * p_audit * (1.0 - p_audit)
    return {
        "n_stops_required": n_exact,
        "target_audits": int(target_audits),
        "p_audit": float(p_audit),
        "confidence": float(conf),
        "prob_at_n": prob_at_n,
        "prob_at_n_minus_1": prob_at_n_minus_1,
        "expected_audits": float(exp_audits),
        "audit_variance": float(var_audits),
        "audit_std": float(math.sqrt(var_audits)),
    }


def clopper_pearson_upper(k_successes: int, n_trials: int, conf: float = 0.95) -> float:
    """Exact one-sided Clopper-Pearson upper confidence bound on Bernoulli failure rate."""
    if n_trials <= 0:
        return 1.0
    if k_successes >= n_trials:
        return 1.0
    return float(beta_dist.ppf(conf, k_successes + 1, n_trials - k_successes))


def simulate_single_coin_vs_multistep_audit(
    n_stops: int = 6545,
    p_audit: float = 0.05,
    k_steps: int = 5,
    true_false_stop_rate: float = 0.02,
    n_replicates: int = 1000,
    target_audits: int = 299,
    seed: int = 20260514,
) -> dict[str, Any]:
    """Empirically verify single-coin first-stop auditing vs. k-step chained coin collapse."""
    rng = np.random.default_rng(seed)

    # Single-coin first-stop audit replicates
    audit_counts = np.empty(n_replicates, dtype=int)
    ipw_estimates = np.empty(n_replicates, dtype=float)
    naive_multistep_counts = np.empty(n_replicates, dtype=int)
    multistep_prob = p_audit ** k_steps

    for r in range(n_replicates):
        # Latent continuation outcome Y ~ Bernoulli(true_false_stop_rate)
        y = rng.random(n_stops) < true_false_stop_rate
        # Single coin at first stop
        i_single = rng.random(n_stops) < p_audit
        audit_counts[r] = int(np.sum(i_single))
        ipw_estimates[r] = float(np.mean((i_single.astype(float) * y.astype(float)) / p_audit))
        # Naive k-step chained overrides (survives only if all k coins succeed)
        naive_multistep_counts[r] = int(rng.binomial(n_stops, multistep_prob))

    return {
        "n_stops": int(n_stops),
        "p_audit": float(p_audit),
        "k_steps": int(k_steps),
        "true_false_stop_rate": float(true_false_stop_rate),
        "n_replicates": int(n_replicates),
        "target_audits": int(target_audits),
        "single_coin": {
            "theoretical_mean_audits": float(n_stops * p_audit),
            "empirical_mean_audits": float(np.mean(audit_counts)),
            "theoretical_var_audits": float(n_stops * p_audit * (1.0 - p_audit)),
            "empirical_var_audits": float(np.var(audit_counts, ddof=1)),
            "empirical_prob_ge_target": float(np.mean(audit_counts >= target_audits)),
            "theoretical_prob_ge_target": float(binom.sf(target_audits - 1, n_stops, p_audit)),
            "ipw_mean_estimate": float(np.mean(ipw_estimates)),
            "ipw_bias": float(np.mean(ipw_estimates) - true_false_stop_rate),
            "ipw_rmse": float(math.sqrt(np.mean((ipw_estimates - true_false_stop_rate) ** 2))),
        },
        "multistep_chained": {
            "theoretical_survival_prob": float(multistep_prob),
            "collapse_factor_vs_single": float(p_audit / multistep_prob),
            "theoretical_mean_complete": float(n_stops * multistep_prob),
            "empirical_mean_complete": float(np.mean(naive_multistep_counts)),
            "fraction_zero_complete_runs": float(np.mean(naive_multistep_counts == 0)),
        },
    }


# ---------------------------------------------------------------------------
# 5. Optimal Stopping Action Rule, E-valuator, Luby Schedule, Policy Matrix
# ---------------------------------------------------------------------------


def optimal_stop_decision(p_c: float, p_r: float) -> bool:
    """Exact optimal action rule from Lean Theorem `stop_iff_restart_beats_continuation`:
    stop and restart iff fresh-restart probability `p_r` strictly exceeds continuation `p_c`."""
    return bool(p_r > p_c)


def luby_sequence_value(i: int) -> int:
    """Return the 1-indexed i-th term of the universal Luby restart sequence (1,1,2,1,1,2,4,...)."""
    if i < 1:
        raise ValueError("Luby sequence index must be >= 1")
    k = 1
    while (1 << k) - 1 < i:
        k += 1
    if i == (1 << k) - 1:
        return 1 << (k - 1)
    return luby_sequence_value(i - (1 << (k - 1)) + 1)


def compute_roc_auc(y_true: Sequence[int] | np.ndarray, scores: Sequence[float] | np.ndarray) -> float:
    """Compute exact Mann-Whitney / Wilcoxon ROC AUC handling ties properly."""
    y = np.asarray(y_true, dtype=int)
    s = np.asarray(scores, dtype=float)
    pos = s[y == 1]
    neg = s[y == 0]
    if len(pos) == 0 or len(neg) == 0:
        return 0.5
    # Rank-based exact AUC with tie handling (average ranks)
    order = np.argsort(s, kind="mergesort")
    ranks = np.empty(len(s), dtype=float)
    sorted_s = s[order]
    i = 0
    n = len(s)
    while i < n:
        j = i + 1
        while j < n and sorted_s[j] == sorted_s[i]:
            j += 1
        avg_rank = 0.5 * (i + 1 + j)
        ranks[order[i:j]] = avg_rank
        i = j
    n_pos = len(pos)
    n_neg = len(neg)
    sum_pos_ranks = float(np.sum(ranks[y == 1]))
    auc = (sum_pos_ranks - n_pos * (n_pos + 1) / 2.0) / (n_pos * n_neg)
    return float(auc)


def degree_residualize_curvature(
    raw_curvatures: np.ndarray,
    mean_degrees: np.ndarray,
    graph_sizes: np.ndarray,
    fit_mask: np.ndarray | None = None,
) -> np.ndarray:
    """Residualize Ollivier-Ricci curvature against degree and graph size (OLS on `fit_mask`).

    Implements Vol VI Ch. 8's degree-control protocol: any predictive lift attributable to
    degree or graph size alone is regressed out before using curvature as a stopping signal.
    """
    X = np.column_stack(
        [
            np.ones_like(raw_curvatures, dtype=float),
            mean_degrees.astype(float),
            np.log1p(graph_sizes.astype(float)),
        ]
    )
    if fit_mask is None:
        fit_mask = np.ones(len(raw_curvatures), dtype=bool)
    coef, _, _, _ = np.linalg.lstsq(X[fit_mask], raw_curvatures[fit_mask], rcond=None)
    return raw_curvatures - X @ coef


def fit_deterministic_logistic(
    X: np.ndarray,
    y: np.ndarray,
    l2: float = 1e-2,
    max_iter: int = 30,
    tol: float = 1e-12,
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Deterministic L2-regularized Newton-IRLS logistic regression (bit-exact across runs)."""
    X_arr = np.asarray(X, dtype=np.float64)
    y_arr = np.asarray(y, dtype=np.float64)
    mu = np.mean(X_arr, axis=0)
    sd = np.std(X_arr, axis=0)
    sd = np.where(sd < 1e-8, 1.0, sd)
    Xs = (X_arr - mu) / sd
    n, d = Xs.shape
    Xa = np.column_stack([np.ones(n, dtype=np.float64), Xs])
    w = np.zeros(d + 1, dtype=np.float64)
    reg_mat = np.eye(d + 1, dtype=np.float64) * float(l2)
    reg_mat[0, 0] = 0.0

    for _ in range(max_iter):
        z = np.clip(Xa @ w, -30.0, 30.0)
        p = 1.0 / (1.0 + np.exp(-z))
        grad = (Xa.T @ (p - y_arr)) / float(n) + reg_mat @ w
        wt = np.maximum(p * (1.0 - p), 1e-12)
        H = (Xa.T * wt) @ Xa / float(n) + reg_mat + 1e-10 * np.eye(d + 1, dtype=np.float64)
        step = np.linalg.solve(H, grad)
        w = w - step
        if float(np.max(np.abs(step))) < tol:
            break
    return w, mu, sd


def predict_deterministic_logistic(
    X: np.ndarray,
    w: np.ndarray,
    mu: np.ndarray,
    sd: np.ndarray,
) -> np.ndarray:
    X_arr = np.asarray(X, dtype=np.float64)
    Xs = (X_arr - mu) / sd
    Xa = np.column_stack([np.ones(len(Xs), dtype=np.float64), Xs])
    z = np.clip(Xa @ w, -30.0, 30.0)
    return 1.0 / (1.0 + np.exp(-z))


def fit_deterministic_ridge(
    X: np.ndarray,
    y: np.ndarray,
    l2: float = 1.0,
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Deterministic L2-regularized ridge regression (bit-exact closed form)."""
    X_arr = np.asarray(X, dtype=np.float64)
    y_arr = np.asarray(y, dtype=np.float64)
    mu = np.mean(X_arr, axis=0)
    sd = np.std(X_arr, axis=0)
    sd = np.where(sd < 1e-8, 1.0, sd)
    Xs = (X_arr - mu) / sd
    n, d = Xs.shape
    Xa = np.column_stack([np.ones(n, dtype=np.float64), Xs])
    reg_mat = np.eye(d + 1, dtype=np.float64) * float(l2)
    reg_mat[0, 0] = 0.0
    gram = (Xa.T @ Xa) / float(max(n, 1)) + reg_mat + 1e-10 * np.eye(d + 1, dtype=np.float64)
    rhs = (Xa.T @ y_arr) / float(max(n, 1))
    w = np.linalg.solve(gram, rhs)
    return w, mu, sd


def predict_deterministic_ridge(
    X: np.ndarray,
    w: np.ndarray,
    mu: np.ndarray,
    sd: np.ndarray,
) -> np.ndarray:
    X_arr = np.asarray(X, dtype=np.float64)
    Xs = (X_arr - mu) / sd
    Xa = np.column_stack([np.ones(len(Xs), dtype=np.float64), Xs])
    return Xa @ w


def _affine_e_factor(p_c_hat: float, p_null: float) -> float:
    """Strictly nonnegative affine e-variable factor (fixes P14-4 convexity bias).

    Uses `e = 1 + lam * (p_null - p_c_hat)` with `lam = min(0.95 / (1 - p_null), 0.95 / p_null)`.
    Since `e` is strictly affine in `p_c_hat` and >= 0.05 on `[0, 1]`, any calibrated
    predictor with `E_{H0}[p_c_hat] >= p_null` satisfies `E_{H0}[e] <= 1.0` identically.
    """
    lam = min(0.95 / max(1.0 - p_null, 1e-3), 0.95 / max(p_null, 1e-3))
    return float(1.0 + lam * (p_null - p_c_hat))


def _evaluate_trivial_stopping_baselines(
    traces: Sequence[dict[str, Any]],
    unstopped_solved: np.ndarray,
    unstopped_costs: np.ndarray,
    compute_budget_per_task: float,
    p_audit: float,
    luby_unit: int,
    seed: int,
) -> dict[str, dict[str, Any]]:
    """Evaluate signal-free trivial stopping rules on identical traces & restart draws (P14-2 / §4.3 Test 4).

    Every rule shares the EXACT SAME per-trace `restart_solved` and `restart_cost` outcomes:
      - `never_stop` (constant rule: never stops)
      - `random_stop` (random rule: stops at each checkpoint with Bernoulli prob 0.18)
      - `fixed_cutoff_s12`, `fixed_cutoff_s18`, `fixed_cutoff_s24`, `fixed_cutoff_s30`, `fixed_cutoff_s36`
        (blind one-line cutoff rules: abandon everything unsolved at step s, restart once)
      - `blind_luby` (signal-free Luby cutoff at step `luby_unit`)
    """
    n_tasks = len(traces)
    n_solvable = int(np.sum(unstopped_solved))
    baseline_solve_rate = float(np.mean(unstopped_solved))
    baseline_mean_cost = float(np.mean(unstopped_costs))
    baseline_solved_per_1k = float(
        1000.0 * np.sum(unstopped_solved) / max(float(np.sum(unstopped_costs)), 1e-9)
    )

    specs: list[tuple[str, str, int]] = [
        ("never_stop", "never", 0),
        ("random_stop", "random", 0),
        ("blind_luby", "cutoff", int(luby_unit)),
        ("fixed_cutoff_s12", "cutoff", 12),
        ("fixed_cutoff_s18", "cutoff", 18),
        ("fixed_cutoff_s24", "cutoff", 24),
        ("fixed_cutoff_s30", "cutoff", 30),
        ("fixed_cutoff_s36", "cutoff", 36),
    ]
    base_rng = np.random.default_rng(seed + 414141)
    out: dict[str, dict[str, Any]] = {}

    for name, kind, cutoff_s in specs:
        pol_rng = np.random.default_rng(int(base_rng.integers(0, 2**31 - 1)))
        solved_flags = np.zeros(n_tasks, dtype=int)
        total_costs = np.zeros(n_tasks, dtype=float)
        stopped_flags = np.zeros(n_tasks, dtype=int)
        stop_steps = np.zeros(n_tasks, dtype=float)
        false_stop_true = np.zeros(n_tasks, dtype=int)
        audited_flags = np.zeros(n_tasks, dtype=int)
        audited_false_stops = np.zeros(n_tasks, dtype=int)
        ipw_false_terms = np.zeros(n_tasks, dtype=float)

        for i, tr in enumerate(traces):
            ckpts: list[int] = tr["checkpoints"]
            solve_step: int | None = tr["solve_step"]
            stop_step: int | None = None

            if kind == "never":
                stop_step = None
            elif kind == "random":
                for step in ckpts:
                    if solve_step is not None and solve_step <= step:
                        break
                    if pol_rng.random() < 0.18:
                        stop_step = step
                        break
            elif kind == "cutoff":
                if solve_step is None or solve_step > cutoff_s:
                    stop_step = cutoff_s

            if stop_step is None:
                solved_flags[i] = unstopped_solved[i]
                total_costs[i] = min(float(tr["total_unstopped_cost"]), compute_budget_per_task)
            else:
                stopped_flags[i] = 1
                stop_steps[i] = float(stop_step)
                y_cont = int(unstopped_solved[i])
                false_stop_true[i] = y_cont
                is_audited = bool(pol_rng.random() < p_audit)
                if is_audited:
                    audited_flags[i] = 1
                    audited_false_stops[i] = y_cont
                    ipw_false_terms[i] = float(y_cont) / p_audit
                    solved_flags[i] = y_cont
                    total_costs[i] = float(tr["total_unstopped_cost"])
                else:
                    rem_budget = max(0.0, compute_budget_per_task - stop_step)
                    r_cost = float(tr["restart_cost"])
                    r_solved = bool(tr["restart_solved"]) and (r_cost <= rem_budget)
                    solved_flags[i] = 1 if r_solved else 0
                    total_costs[i] = stop_step + min(r_cost, rem_budget)

        n_stopped = int(np.sum(stopped_flags))
        n_audited = int(np.sum(audited_flags))
        n_aud_false = int(np.sum(audited_false_stops))
        true_fs_rate = float(np.sum(false_stop_true) / n_stopped) if n_stopped > 0 else 0.0
        fs_given_solv = float(np.sum(false_stop_true) / max(n_solvable, 1))
        ipw_fs_rate = float(np.sum(ipw_false_terms) / n_stopped) if n_stopped > 0 else 0.0
        emp_aud_fs_rate = float(n_aud_false / n_audited) if n_audited > 0 else 0.0
        cp_upper_95 = clopper_pearson_upper(n_aud_false, n_audited, conf=0.95)
        mean_cost = float(np.mean(total_costs))
        solve_rate = float(np.mean(solved_flags))
        compute_saved_pct = float(100.0 * (baseline_mean_cost - mean_cost) / max(baseline_mean_cost, 1e-9))
        solved_per_1k_steps = float(1000.0 * np.sum(solved_flags) / max(float(np.sum(total_costs)), 1e-9))

        out[name] = {
            "solve_rate": solve_rate,
            "solve_rate_delta_vs_unstopped": float(solve_rate - baseline_solve_rate),
            "mean_compute_cost": mean_cost,
            "compute_saved_pct": compute_saved_pct,
            "solved_per_1k_steps": solved_per_1k_steps,
            "throughput_gain_pct": float(
                100.0 * (solved_per_1k_steps - baseline_solved_per_1k) / max(baseline_solved_per_1k, 1e-9)
            ),
            "n_stopped": n_stopped,
            "stop_rate": float(n_stopped / n_tasks),
            "mean_stop_step": float(np.mean(stop_steps[stopped_flags == 1])) if n_stopped > 0 else 0.0,
            "n_audited": n_audited,
            "n_audited_false_stops": n_aud_false,
            "true_false_stop_rate": true_fs_rate,
            "false_stop_rate_given_solvable": fs_given_solv,
            "audited_false_stop_rate_emp": emp_aud_fs_rate,
            "audited_false_stop_rate_ipw": ipw_fs_rate,
            "false_stop_clopper_pearson_95_upper": cp_upper_95,
        }
    return out


def evaluate_stopping_policies(
    traces: Sequence[dict[str, Any]],
    signal_families: Sequence[str] = (
        "length",
        "recurrence",
        "progress",
        "ollivier_ricci_deg_ctrl",
        "structural_witness",
    ),
    policies: Sequence[str] = ("fixed_threshold", "e_valuator", "luby_restarts"),
    p_restart: float = 0.42,
    compute_budget_per_task: float = 64.0,
    p_audit: float = 0.05,
    e_alpha: float = 0.05,
    luby_unit: int = 8,
    seed: int = 20260514,
    strict_overhead_budget: bool = True,
    overhead_scale: float = 1.0,
) -> dict[str, Any]:
    """Evaluate all `(signal_family x policy)` pairs on a corpus of live proof-search traces.

    Each trace dict must provide:
      - `checkpoints`: list of checkpoint step integers (e.g. `[4, 8, 12, 16, 20, 24, 28, 32]`)
      - `solve_step`: int step at which unstopped continuation solves (`None` if unsolved in budget)
      - `total_unstopped_cost`: float full unstopped compute cost
      - `restart_solved`: bool whether a fresh independent restart succeeds in remaining budget
      - `restart_cost`: float compute consumed by the fresh restart attempt
      - `signals`: dict mapping each `signal_family` to a list of calibrated continuation
        solve-probability estimates `p_c_hat[t]` (and optional `e_factor[t]` / `hard_witness[t]`)
        aligned with `checkpoints`, plus `feature_cost` float per trace.

    For every `(signal, policy)` pair, charges full compute (prefix + restart + feature extraction
    + audit continuation), runs single-coin first-stop auditing at rate `p_audit`, and reports:
      - unstopped baseline solve rate & mean compute,
      - policy solve rate at fixed compute budget,
      - exact compute saved vs. unstopped baseline,
      - true false-stop rate, Horvitz-Thompson IPW audited estimate, audit counts (`n_stopped`,
        `n_audited`), and exact 95% Clopper-Pearson upper confidence bound on false-stop rate.
    """
    n_tasks = len(traces)
    if n_tasks == 0:
        raise ValueError("traces must be non-empty")

    # Unstopped comparator metrics
    unstopped_solved = np.array(
        [
            1 if (tr["solve_step"] is not None and tr["solve_step"] <= compute_budget_per_task) else 0
            for tr in traces
        ],
        dtype=int,
    )
    unstopped_costs = np.array([float(tr["total_unstopped_cost"]) for tr in traces], dtype=float)
    baseline_solve_rate = float(np.mean(unstopped_solved))
    baseline_mean_cost = float(np.mean(unstopped_costs))

    # Signal-level discrimination diagnostics at first mid-proof checkpoint (step index 1)
    y_dying = 1 - unstopped_solved
    signal_diagnostics: dict[str, dict[str, float]] = {}
    for sig in signal_families:
        # Score = 1 - p_c_hat at the last checkpoint before trace ends (or checkpoint index 2)
        risk_scores = np.array(
            [1.0 - float(tr["signals"][sig]["p_c_hat"][min(2, len(tr["checkpoints"]) - 1)]) for tr in traces],
            dtype=float,
        )
        signal_diagnostics[sig] = {
            "dying_detection_auc": compute_roc_auc(y_dying, risk_scores),
            "mean_risk_on_dying": float(np.mean(risk_scores[y_dying == 1])) if np.any(y_dying == 1) else 0.0,
            "mean_risk_on_alive": float(np.mean(risk_scores[y_dying == 0])) if np.any(y_dying == 0) else 0.0,
        }

    # Pre-generate Luby restart cumulative checkpoint thresholds
    luby_thresholds: list[int] = []
    acc = 0
    idx = 1
    while acc < compute_budget_per_task:
        acc += luby_unit * luby_sequence_value(idx)
        luby_thresholds.append(acc)
        idx += 1

    matrix_results: dict[str, dict[str, Any]] = {}
    n_solvable = int(np.sum(unstopped_solved))

    for sig in signal_families:
        matrix_results[sig] = {}
        for pol in policies:
            cell_seed = int.from_bytes(
                hashlib.sha256(f"{seed}:{sig}:{pol}".encode("utf-8")).digest()[:8], "little"
            )
            pol_rng = np.random.default_rng(cell_seed)

            solved_flags = np.zeros(n_tasks, dtype=int)
            total_costs = np.zeros(n_tasks, dtype=float)
            stopped_flags = np.zeros(n_tasks, dtype=int)
            stop_steps = np.zeros(n_tasks, dtype=float)
            false_stop_true = np.zeros(n_tasks, dtype=int)
            audited_flags = np.zeros(n_tasks, dtype=int)
            audited_false_stops = np.zeros(n_tasks, dtype=int)
            ipw_false_terms = np.zeros(n_tasks, dtype=float)
            unstopped_over_budget_count = 0
            audited_over_budget_count = 0

            e_threshold = 1.0 / e_alpha

            for i, tr in enumerate(traces):
                ckpts: list[int] = tr["checkpoints"]
                solve_step: int | None = tr["solve_step"]
                sig_data = tr["signals"][sig]
                p_c_seq: list[float] = sig_data["p_c_hat"]
                hard_wit: list[bool] = sig_data.get("hard_witness", [False] * len(ckpts))
                feat_cost_per_ckpt = float(sig_data.get("feature_cost_per_ckpt", 0.08))

                stop_step: int | None = None
                ckpts_evaluated = 0
                e_wealth = 1.0

                for t_idx, step in enumerate(ckpts):
                    if solve_step is not None and solve_step <= step:
                        break
                    ckpts_evaluated += 1
                    p_c_hat = float(np.clip(p_c_seq[t_idx], 1e-4, 1.0 - 1e-4))
                    is_witness_dead = bool(hard_wit[t_idx])

                    if pol == "fixed_threshold":
                        if is_witness_dead or optimal_stop_decision(p_c_hat, p_restart):
                            stop_step = step
                            break
                    elif pol == "e_valuator":
                        if is_witness_dead:
                            stop_step = step
                            break
                        # Strictly affine, nonnegative e-factor (E_{H0}[e] <= 1 whenever E[p_c_hat] >= p_restart)
                        e_wealth *= _affine_e_factor(p_c_hat, p_restart)
                        if e_wealth >= e_threshold:
                            stop_step = step
                            break
                    elif pol == "luby_restarts":
                        if is_witness_dead:
                            stop_step = step
                            break
                        if step >= luby_thresholds[0]:
                            if optimal_stop_decision(p_c_hat, p_restart + 0.10):
                                stop_step = step
                                break
                    else:
                        raise ValueError(f"Unknown policy: {pol}")

                feat_overhead = ckpts_evaluated * feat_cost_per_ckpt * float(overhead_scale)

                if stop_step is None:
                    base_cost = min(float(tr["total_unstopped_cost"]), compute_budget_per_task)
                    if unstopped_solved[i] == 1 and (float(solve_step) + feat_overhead > compute_budget_per_task):
                        unstopped_over_budget_count += 1
                    if strict_overhead_budget:
                        if solve_step is not None and (float(solve_step) + feat_overhead <= compute_budget_per_task):
                            solved_flags[i] = 1
                            total_costs[i] = float(solve_step) + feat_overhead
                        else:
                            solved_flags[i] = 0
                            total_costs[i] = float(compute_budget_per_task)
                    else:
                        solved_flags[i] = unstopped_solved[i]
                        total_costs[i] = base_cost + feat_overhead
                else:
                    stopped_flags[i] = 1
                    stop_steps[i] = float(stop_step)
                    y_cont = int(unstopped_solved[i])
                    false_stop_true[i] = y_cont

                    is_audited = bool(pol_rng.random() < p_audit)
                    if is_audited:
                        audited_flags[i] = 1
                        # Unrestricted counterfactual continuation label (strictly for false-stop auditing)
                        audited_false_stops[i] = y_cont
                        ipw_false_terms[i] = float(y_cont) / p_audit
                        # Capped operational budgeted reward & cost (separate from unrestricted label!)
                        if strict_overhead_budget:
                            if solve_step is not None and (float(solve_step) + feat_overhead <= compute_budget_per_task):
                                solved_flags[i] = 1
                                total_costs[i] = float(solve_step) + feat_overhead
                            else:
                                if y_cont == 1:
                                    audited_over_budget_count += 1
                                solved_flags[i] = 0
                                total_costs[i] = float(compute_budget_per_task)
                        else:
                            audit_cost = float(tr["total_unstopped_cost"])
                            solved_flags[i] = y_cont
                            total_costs[i] = audit_cost + feat_overhead
                    else:
                        rem_budget = max(0.0, compute_budget_per_task - stop_step - feat_overhead)
                        r_cost = float(tr["restart_cost"])
                        r_solved = bool(tr["restart_solved"]) and (r_cost <= rem_budget)
                        solved_flags[i] = 1 if r_solved else 0
                        total_costs[i] = stop_step + min(r_cost, rem_budget) + feat_overhead

            n_stopped = int(np.sum(stopped_flags))
            n_audited = int(np.sum(audited_flags))
            n_aud_false = int(np.sum(audited_false_stops))
            true_fs_rate = float(np.sum(false_stop_true) / n_stopped) if n_stopped > 0 else 0.0
            fs_given_solv = float(np.sum(false_stop_true) / max(n_solvable, 1))
            ipw_fs_rate = float(np.sum(ipw_false_terms) / n_stopped) if n_stopped > 0 else 0.0
            emp_aud_fs_rate = float(n_aud_false / n_audited) if n_audited > 0 else 0.0
            cp_upper_95 = clopper_pearson_upper(n_aud_false, n_audited, conf=0.95)

            mean_cost = float(np.mean(total_costs))
            solve_rate = float(np.mean(solved_flags))
            compute_saved_pct = float(100.0 * (baseline_mean_cost - mean_cost) / max(baseline_mean_cost, 1e-9))

            solved_per_1k_steps = float(1000.0 * np.sum(solved_flags) / max(float(np.sum(total_costs)), 1e-9))
            baseline_solved_per_1k = float(
                1000.0 * np.sum(unstopped_solved) / max(float(np.sum(unstopped_costs)), 1e-9)
            )

            matrix_results[sig][pol] = {
                "solve_rate": solve_rate,
                "solve_rate_delta_vs_unstopped": float(solve_rate - baseline_solve_rate),
                "mean_compute_cost": mean_cost,
                "compute_saved_pct": compute_saved_pct,
                "solved_per_1k_steps": solved_per_1k_steps,
                "throughput_gain_pct": float(
                    100.0 * (solved_per_1k_steps - baseline_solved_per_1k) / max(baseline_solved_per_1k, 1e-9)
                ),
                "n_stopped": n_stopped,
                "stop_rate": float(n_stopped / n_tasks),
                "mean_stop_step": float(np.mean(stop_steps[stopped_flags == 1])) if n_stopped > 0 else 0.0,
                "n_audited": n_audited,
                "n_audited_false_stops": n_aud_false,
                "true_false_stop_rate": true_fs_rate,
                "false_stop_rate_given_solvable": fs_given_solv,
                "audited_false_stop_rate_emp": emp_aud_fs_rate,
                "audited_false_stop_rate_ipw": ipw_fs_rate,
                "false_stop_clopper_pearson_95_upper": cp_upper_95,
                "meets_299_audit_threshold": bool(n_audited >= 299),
                "n_unstopped_over_budget_due_to_overhead": int(unstopped_over_budget_count),
                "n_audited_over_budget_due_to_overhead": int(audited_over_budget_count),
                "max_task_compute_cost": float(np.max(total_costs)),
                "operational_budget_capped_uniformly": bool(
                    (not strict_overhead_budget) or float(np.max(total_costs)) <= compute_budget_per_task + 1e-12
                ),
            }

    trivial_baselines = _evaluate_trivial_stopping_baselines(
        traces=traces,
        unstopped_solved=unstopped_solved,
        unstopped_costs=unstopped_costs,
        compute_budget_per_task=compute_budget_per_task,
        p_audit=p_audit,
        luby_unit=luby_unit,
        seed=seed,
    )

    return {
        "n_tasks": n_tasks,
        "p_restart": float(p_restart),
        "compute_budget_per_task": float(compute_budget_per_task),
        "p_audit": float(p_audit),
        "e_alpha": float(e_alpha),
        "equal_restart_prob_across_all_policies": True,
        "baseline_unstopped": {
            "solve_rate": baseline_solve_rate,
            "mean_compute_cost": baseline_mean_cost,
            "solved_per_1k_steps": float(
                1000.0 * np.sum(unstopped_solved) / max(float(np.sum(unstopped_costs)), 1e-9)
            ),
        },
        "trivial_baselines": trivial_baselines,
        "signal_diagnostics": signal_diagnostics,
        "policy_matrix": matrix_results,
    }


# ---------------------------------------------------------------------------
# 6. Real mathlib4 Proof-Block & Tactic-Structure Corpus Extractor
# ---------------------------------------------------------------------------


_THEOREM_RE = re.compile(r"^(?:private\s+|protected\s+)?(?:theorem|lemma)\s+")
_BRANCH_RE = re.compile(
    r"^(?:·|\.|case\s|induction\b|cases\b|rcases\b|constructor\b|refine\b|have\s|suffices\s|by_cases\b|obtain\b|ext\b|apply\b)"
)
_REWRITE_RE = re.compile(r"^(?:rw\b|simp\b|ring\b|linarith\b|omega\b|norm_num\b|aesop\b|exact\b)")


def extract_mathlib4_corpus_stats(
    mathlib_root: str | pathlib.Path | None = None,
    max_files: int | None = None,
) -> dict[str, Any]:
    """Scan real `mathlib4` `.lean` files to extract empirical proof-block lengths & branching."""
    candidates: list[pathlib.Path] = []
    if mathlib_root is not None:
        candidates.append(pathlib.Path(mathlib_root))
    env_ml = os.environ.get("NOETARIUM_MATHLIB_ROOT")
    if env_ml:
        candidates.append(pathlib.Path(env_ml))
    env_dd = os.environ.get("NOETARIUM_DATA_DIR")
    if env_dd:
        candidates.append(pathlib.Path(env_dd) / "p05/mathlib_T0/Mathlib")
    candidates.append(pathlib.Path("/tmp/noetarium-lean/.lake/packages/mathlib/Mathlib"))
    candidates.append(pathlib.Path("/tmp/wave1_data/p05/mathlib_T0/Mathlib"))

    root: pathlib.Path | None = None
    for cand in candidates:
        if cand.exists():
            root = cand
            break
    if root is None:
        tried = ", ".join(str(c) for c in candidates)
        raise FileNotFoundError(f"mathlib4 corpus root not found (tried: {tried})")
    lean_files = sorted(root.rglob("*.lean"))
    if max_files is not None:
        lean_files = lean_files[:max_files]

    proof_lengths: list[int] = []
    branch_counts: list[int] = []
    rewrite_counts: list[int] = []
    family_counts: dict[str, int] = {}

    for fpath in lean_files:
        rel_parts = fpath.relative_to(root).parts
        family = rel_parts[0] if len(rel_parts) > 1 else "Root"
        txt = fpath.read_text(encoding="utf-8", errors="ignore")
        in_proof = False
        cur_len = 0
        cur_branch = 0
        cur_rw = 0

        for line in txt.splitlines():
            s = line.strip()
            if _THEOREM_RE.match(s):
                if in_proof and cur_len > 0:
                    proof_lengths.append(cur_len)
                    branch_counts.append(cur_branch)
                    rewrite_counts.append(cur_rw)
                    family_counts[family] = family_counts.get(family, 0) + 1
                in_proof = (":= by" in s) or s.endswith(" by") or s == "by"
                cur_len = 0
                cur_branch = 0
                cur_rw = 0
            elif in_proof:
                if line and (not line[0].isspace()) and (not s.startswith("--")):
                    if cur_len > 0:
                        proof_lengths.append(cur_len)
                        branch_counts.append(cur_branch)
                        rewrite_counts.append(cur_rw)
                        family_counts[family] = family_counts.get(family, 0) + 1
                    in_proof = False
                elif s and (not s.startswith("--")):
                    cur_len += 1
                    if _BRANCH_RE.match(s):
                        cur_branch += 1
                    if _REWRITE_RE.match(s):
                        cur_rw += 1
            elif (":= by" in s) and (not s.startswith("--")):
                in_proof = True
                cur_len = 0
                cur_branch = 0
                cur_rw = 0

        if in_proof and cur_len > 0:
            proof_lengths.append(cur_len)
            branch_counts.append(cur_branch)
            rewrite_counts.append(cur_rw)
            family_counts[family] = family_counts.get(family, 0) + 1

    lengths_arr = np.asarray(proof_lengths, dtype=int)
    branches_arr = np.asarray(branch_counts, dtype=int)
    rewrites_arr = np.asarray(rewrite_counts, dtype=int)
    branch_ratio = np.divide(
        branches_arr.astype(float),
        np.maximum(lengths_arr.astype(float), 1.0),
    )

    top_families = sorted(family_counts.items(), key=lambda kv: kv[1], reverse=True)[:10]
    return {
        "mathlib_root": root.name,
        "n_lean_files_scanned": len(lean_files),
        "n_proof_blocks_extracted": int(len(lengths_arr)),
        "proof_length_stats": {
            "min": int(np.min(lengths_arr)),
            "median": float(np.median(lengths_arr)),
            "mean": float(np.mean(lengths_arr)),
            "p75": float(np.percentile(lengths_arr, 75)),
            "p90": float(np.percentile(lengths_arr, 90)),
            "p95": float(np.percentile(lengths_arr, 95)),
            "p99": float(np.percentile(lengths_arr, 99)),
            "max": int(np.max(lengths_arr)),
        },
        "branching_stats": {
            "mean_branch_markers": float(np.mean(branches_arr)),
            "p90_branch_markers": float(np.percentile(branches_arr, 90)),
            "max_branch_markers": int(np.max(branches_arr)),
            "mean_branch_density": float(np.mean(branch_ratio)),
            "fraction_branching_proofs": float(np.mean(branches_arr > 0)),
        },
        "rewrite_stats": {
            "mean_rewrite_steps": float(np.mean(rewrites_arr)),
            "fraction_with_rewrite": float(np.mean(rewrites_arr > 0)),
        },
        "top_theorem_families": [{"family": k, "proof_blocks": int(v)} for k, v in top_families],
        "empirical_lengths_sample": lengths_arr,
        "empirical_branches_sample": branches_arr,
    }


# ---------------------------------------------------------------------------
# 7. Phase IV Extended Engine: Spectral Bottleneck, General H^1(G; Z/2Z)
#    Parity Cocycle Witness, Multi-Family Geometric Twins, and 6x5 Policy Matrix
# ---------------------------------------------------------------------------


@dataclass
class GraphSpectralSummary:
    """Exact spectral and degree-dispersion summary of an unweighted undirected graph."""

    n_nodes: int
    n_edges: int
    betti_1: int
    adjacency_eigenvalues: tuple[float, ...]
    adjacency_spectral_gap: float
    normalized_laplacian_fiedler: float
    mean_degree: float
    std_degree: float
    degree_histogram: tuple[int, ...]


def compute_spectral_bottleneck(
    G: Mapping[Any, Iterable[Any]] | tuple[int, Sequence[tuple[int, int]]] | ProofHypergraph,
) -> GraphSpectralSummary:
    """Compute exact adjacency spectral gap and normalized Laplacian Fiedler value lambda_2."""
    adj = _normalize_graph(G)
    nodes = sorted(adj.keys(), key=lambda x: str(x))
    n = len(nodes)
    if n == 0:
        return GraphSpectralSummary(0, 0, 0, (), 0.0, 0.0, 0.0, 0.0, ())
    idx = {u: i for i, u in enumerate(nodes)}
    A = np.zeros((n, n), dtype=float)
    for u in nodes:
        iu = idx[u]
        for v in adj[u]:
            A[iu, idx[v]] = 1.0
    degs = np.sum(A, axis=1)
    n_edges = int(round(float(np.sum(degs)) / 2.0))
    n_comps = _count_connected_components(adj)
    betti_1 = max(0, n_edges - n + n_comps)

    adj_evals = np.sort(np.linalg.eigvalsh(A))[::-1]
    adj_gap = float(adj_evals[0] - adj_evals[1]) if n >= 2 else 0.0

    d_inv_sqrt = np.where(degs > 0.0, 1.0 / np.sqrt(np.maximum(degs, 1e-12)), 0.0)
    L_norm = np.eye(n, dtype=float) - (d_inv_sqrt[:, None] * A * d_inv_sqrt[None, :])
    L_norm = 0.5 * (L_norm + L_norm.T)
    lap_evals = np.sort(np.linalg.eigvalsh(L_norm))
    fiedler = float(max(0.0, lap_evals[1])) if n >= 2 else 0.0

    return GraphSpectralSummary(
        n_nodes=n,
        n_edges=n_edges,
        betti_1=betti_1,
        adjacency_eigenvalues=tuple(float(x) for x in adj_evals),
        adjacency_spectral_gap=adj_gap,
        normalized_laplacian_fiedler=fiedler,
        mean_degree=float(np.mean(degs)),
        std_degree=float(np.std(degs)),
        degree_histogram=tuple(sorted(int(round(d)) for d in degs)),
    )


@dataclass
class GraphParityCocycleWitness:
    """Exact H^1(G; Z/2Z) satisfiability / odd closed-walk witness on an arbitrary signed graph."""

    n_nodes: int
    n_edges: int
    satisfiable: bool
    assignment: dict[Any, int] | None
    odd_cycle_vertices: tuple[Any, ...] | None
    odd_cycle_parity: int
    verified: bool


def compute_graph_parity_cocycle_witness(
    G: Mapping[Any, Iterable[Any]] | tuple[int, Sequence[tuple[int, int]]],
    edge_signs: Mapping[tuple[Any, Any], int],
) -> GraphParityCocycleWitness:
    """Solve `x[u] ^ x[v] = z(u, v) (mod 2)` on any finite graph `G` in linear time.

    Instantiates Lean Theorem `signed_graph_odd_walk_unsat`:
      - If satisfiable: returns and independently verifies a satisfying assignment `x : V -> {0,1}`.
      - If unsatisfiable: extracts and verifies an explicit closed cycle of vertices whose
        mod-2 edge-sign sum equals `1` (a nonzero `H^1(G; Z/2Z)` obstruction cocycle).
    """
    adj = _normalize_graph(G)
    nodes = sorted(adj.keys(), key=lambda x: (type(x).__name__, str(x)))
    n_edges = sum(len(nbrs) for nbrs in adj.values()) // 2

    def _get_sign(u: Any, v: Any) -> int:
        if (u, v) in edge_signs:
            return int(edge_signs[(u, v)]) & 1
        if (v, u) in edge_signs:
            return int(edge_signs[(v, u)]) & 1
        raise KeyError(f"Missing sign for edge ({u}, {v})")

    assign: dict[Any, int] = {}
    parent: dict[Any, Any] = {}
    depth: dict[Any, int] = {}

    for root in nodes:
        if root in assign:
            continue
        assign[root] = 0
        parent[root] = None
        depth[root] = 0
        q = deque([root])
        while q:
            u = q.popleft()
            for v in sorted(adj[u], key=lambda x: (type(x).__name__, str(x))):
                z = _get_sign(u, v)
                if v not in assign:
                    assign[v] = assign[u] ^ z
                    parent[v] = u
                    depth[v] = depth[u] + 1
                    q.append(v)
                elif (assign[u] ^ assign[v]) != z:
                    # Reconstruct exact odd fundamental cycle through LCA(u, v)
                    path_u: list[Any] = []
                    path_v: list[Any] = []
                    a, b = u, v
                    while depth[a] > depth[b]:
                        path_u.append(a)
                        a = parent[a]
                    while depth[b] > depth[a]:
                        path_v.append(b)
                        b = parent[b]
                    while a != b:
                        path_u.append(a)
                        path_v.append(b)
                        a = parent[a]
                        b = parent[b]
                    lca = a
                    cycle = path_u + [lca] + list(reversed(path_v))
                    # Independently verify closed walk adjacency and odd mod-2 parity sum
                    parity = 0
                    m = len(cycle)
                    for i in range(m):
                        x_i = cycle[i]
                        x_next = cycle[(i + 1) % m]
                        if x_next not in adj[x_i]:
                            raise AssertionError("Extracted walk is not adjacent in G")
                        parity ^= _get_sign(x_i, x_next)
                    if parity != 1:
                        raise AssertionError("Extracted cycle does not have odd parity")
                    return GraphParityCocycleWitness(
                        n_nodes=len(nodes),
                        n_edges=n_edges,
                        satisfiable=False,
                        assignment=None,
                        odd_cycle_vertices=tuple(cycle),
                        odd_cycle_parity=1,
                        verified=True,
                    )

    # Independently verify assignment on every undirected edge
    for u in nodes:
        for v in adj[u]:
            if (assign[u] ^ assign[v]) != _get_sign(u, v):
                raise AssertionError("Internal assignment verification failed")

    return GraphParityCocycleWitness(
        n_nodes=len(nodes),
        n_edges=n_edges,
        satisfiable=True,
        assignment=assign,
        odd_cycle_vertices=None,
        odd_cycle_parity=0,
        verified=True,
    )


def build_shrikhande_and_rook_twins() -> tuple[dict[int, set[int]], dict[int, set[int]]]:
    """Construct the classic non-isomorphic strongly regular srg(16, 6, 2, 2) cospectral pair:
    4x4 Rook's graph L_2(4) and the Shrikhande graph (identical adjacency & Laplacian spectra,
    identical 6-regular degree sequence, identical Betti_1 = 33, distinct Ollivier curvature 1/3 vs 1/6)."""
    rook: dict[int, set[int]] = {i: set() for i in range(16)}
    for r1 in range(4):
        for c1 in range(4):
            u = 4 * r1 + c1
            for r2 in range(4):
                for c2 in range(4):
                    v = 4 * r2 + c2
                    if u != v and (r1 == r2 or c1 == c2):
                        rook[u].add(v)
    shrikhande: dict[int, set[int]] = {i: set() for i in range(16)}
    gens = [(1, 0), (3, 0), (0, 1), (0, 3), (1, 1), (3, 3)]
    for r in range(4):
        for c in range(4):
            u = 4 * r + c
            for dr, dc in gens:
                v = 4 * ((r + dr) % 4) + ((c + dc) % 4)
                shrikhande[u].add(v)
    return rook, shrikhande


def build_gm_cospectral_twins() -> list[tuple[str, dict[int, set[int]], dict[int, set[int]]]]:
    """Return certified non-isomorphic connected cospectral twin pairs sharing exact adjacency
    spectra, identical degree sequences, and identical Betti_1 (Godsil-McKay switched pairs + srg(16,6,2,2))."""
    def _to_adj(n: int, edges: Sequence[tuple[int, int]]) -> dict[int, set[int]]:
        adj: dict[int, set[int]] = {i: set() for i in range(n)}
        for u, v in edges:
            adj[u].add(v)
            adj[v].add(u)
        return adj

    gm8_a = _to_adj(8, [(0, 1), (0, 4), (0, 5), (0, 6), (1, 4), (1, 7), (2, 3), (2, 5), (2, 7), (3, 6), (4, 5), (4, 6), (5, 6), (5, 7), (6, 7)])
    gm8_b = _to_adj(8, [(0, 1), (0, 7), (1, 5), (1, 6), (2, 3), (2, 4), (2, 6), (3, 4), (3, 5), (3, 7), (4, 5), (4, 6), (5, 6), (5, 7), (6, 7)])
    gm10_a = _to_adj(10, [(0, 1), (0, 4), (0, 5), (0, 6), (0, 7), (1, 6), (1, 7), (1, 9), (2, 3), (2, 4), (2, 9), (3, 5), (4, 7), (4, 8), (5, 6), (8, 9)])
    gm10_b = _to_adj(10, [(0, 1), (0, 9), (1, 4), (1, 5), (2, 3), (2, 5), (2, 6), (2, 7), (3, 4), (3, 6), (3, 7), (3, 9), (4, 7), (4, 8), (5, 6), (8, 9)])
    gm12_a = _to_adj(12, [(0, 1), (0, 4), (0, 7), (0, 8), (0, 10), (1, 5), (2, 3), (2, 4), (2, 5), (2, 6), (2, 7), (2, 9), (2, 10), (3, 6), (3, 8), (3, 9), (4, 5), (5, 6), (5, 8), (6, 7), (6, 8), (6, 10), (6, 11), (7, 8), (7, 9), (8, 9), (8, 10), (8, 11), (9, 10), (9, 11)])
    gm12_b = _to_adj(12, [(0, 1), (0, 5), (0, 6), (0, 9), (1, 4), (1, 6), (1, 7), (1, 8), (1, 9), (1, 10), (2, 3), (2, 8), (3, 4), (3, 5), (3, 7), (3, 10), (4, 5), (5, 6), (5, 8), (6, 7), (6, 8), (6, 10), (6, 11), (7, 8), (7, 9), (8, 9), (8, 10), (8, 11), (9, 10), (9, 11)])
    rook, shrik = build_shrikhande_and_rook_twins()
    return [
        ("GM-8", gm8_a, gm8_b),
        ("GM-10", gm10_a, gm10_b),
        ("GM-12", gm12_a, gm12_b),
        ("Rook-vs-Shrikhande", rook, shrik),
    ]


def build_cayley_mobius_expander(half_n: int) -> dict[int, set[int]]:
    """Construct the 3-regular Cayley graph Cay(Z_{2k}, {+1, -1, k}) (Mobius ladder M_{2k}, k >= 4)."""
    if half_n < 4:
        raise ValueError(f"half_n must be >= 4; got {half_n}")
    n = 2 * half_n
    return {i: {(i - 1) % n, (i + 1) % n, (i + half_n) % n} for i in range(n)}


def generate_matched_signed_graph_pair(
    adj: Mapping[int, set[int]],
    rng: np.random.Generator,
) -> tuple[dict[tuple[int, int], int], dict[tuple[int, int], int], int]:
    """Construct a matched SAT/UNSAT edge-sign pair on any connected graph with beta_1 >= 1.

    Assigns a random vertex potential `x` so every edge starts globally SAT, then selects one
    closing chord edge `e*` outside a BFS spanning tree: `signs_sat` leaves `e*` consistent
    (SAT, exact H^1 cocycle 0) while `signs_unsat` flips ONLY `e*` (UNSAT, exact odd cycle).
    Both instances agree on all `|E| - 1` prefix edges and share identical graph topology.
    Returns `(signs_sat, signs_unsat, prefix_parity_mod2)`.
    """
    nodes = sorted(adj.keys())
    edges = sorted({(min(u, v), max(u, v)) for u in nodes for v in adj[u] if u != v})
    # BFS spanning tree
    visited = {nodes[0]}
    tree_edges: set[tuple[int, int]] = set()
    q = deque([nodes[0]])
    while q:
        u = q.popleft()
        for v in sorted(adj[u]):
            if v not in visited:
                visited.add(v)
                tree_edges.add((min(u, v), max(u, v)))
                q.append(v)
    chords = [e for e in edges if e not in tree_edges]
    if not chords:
        raise ValueError("Graph must have beta_1 >= 1 (at least one non-tree chord)")
    closing_edge = chords[int(rng.integers(0, len(chords)))]
    # Random vertex potential -> guaranteed globally SAT coboundary
    x = {u: int(rng.integers(0, 2)) for u in nodes}
    signs_sat = {e: (x[e[0]] ^ x[e[1]]) for e in edges}
    signs_unsat = dict(signs_sat)
    signs_unsat[closing_edge] = 1 ^ signs_sat[closing_edge]
    prefix_parity = sum(v for e, v in signs_sat.items() if e != closing_edge) & 1
    return signs_sat, signs_unsat, int(prefix_parity)


def evaluate_extended_stopping_policies(
    traces: Sequence[dict[str, Any]],
    signal_families: Sequence[str] = (
        "length",
        "recurrence",
        "ollivier_ricci_deg_ctrl",
        "spectral_bottleneck",
        "progress",
        "hybrid_witness",
    ),
    policies: Sequence[str] = (
        "fixed_threshold",
        "luby_restarts",
        "e_valuator",
        "optimal_action_rule",
        "hybrid_structural_evalue",
    ),
    p_restart: float = 0.34,
    c_restart: float = 18.0,
    compute_budget_per_task: float = 64.0,
    p_audit: float = 0.05,
    e_alpha: float = 0.05,
    luby_unit: int = 8,
    seed: int = 20260521,
    strict_overhead_budget: bool = True,
    overhead_scale: float = 1.0,
    paired_audit_coins: Sequence[bool] | np.ndarray | None = None,
) -> dict[str, Any]:
    """Evaluate the Phase IV 6-Signal x 5-Policy matrix with single-coin auditing and
    5-step chained override survivorship-collapse comparison.

    Phase VIII (v5) Separation:
      - Unrestricted counterfactual continuation labels (`solve_step <= compute_budget_per_task`)
        are used strictly for false-stop auditing (`audited_false_stops`, IPW, Clopper-Pearson).
      - Operational budgeted rewards and costs under `strict_overhead_budget=True` enforce
        `total_cost <= compute_budget_per_task` uniformly across unstopped, restarted, AND
        audited branches (a step-64 solution with 0.16 feature overhead is capped at cost 64.0
        with budgeted reward 0, never counted at cost 64.16!).
      - Optional `paired_audit_coins` enables preassigned trajectory-specific audit draws shared
        across policies.
    """
    n_tasks = len(traces)
    if n_tasks == 0:
        raise ValueError("traces must be non-empty")

    unstopped_solved = np.array(
        [1 if (tr["solve_step"] is not None and tr["solve_step"] <= compute_budget_per_task) else 0 for tr in traces],
        dtype=int,
    )
    unstopped_costs = np.array([float(tr["total_unstopped_cost"]) for tr in traces], dtype=float)
    baseline_solve_rate = float(np.mean(unstopped_solved))
    baseline_mean_cost = float(np.mean(unstopped_costs))
    baseline_solved_per_1k = float(1000.0 * np.sum(unstopped_solved) / max(float(np.sum(unstopped_costs)), 1e-9))

    y_dying = 1 - unstopped_solved
    signal_diagnostics: dict[str, dict[str, float]] = {}
    for sig in signal_families:
        risk_scores = np.array(
            [1.0 - float(tr["signals"][sig]["p_c_hat"][min(2, len(tr["checkpoints"]) - 1)]) for tr in traces],
            dtype=float,
        )
        signal_diagnostics[sig] = {
            "dying_detection_auc": compute_roc_auc(y_dying, risk_scores),
            "mean_risk_on_dying": float(np.mean(risk_scores[y_dying == 1])) if np.any(y_dying == 1) else 0.0,
            "mean_risk_on_alive": float(np.mean(risk_scores[y_dying == 0])) if np.any(y_dying == 0) else 0.0,
        }

    luby_thresholds: list[int] = []
    acc = 0
    idx = 1
    while acc < compute_budget_per_task:
        acc += luby_unit * luby_sequence_value(idx)
        luby_thresholds.append(acc)
        idx += 1

    matrix_results: dict[str, dict[str, Any]] = {}
    n_solvable = int(np.sum(unstopped_solved))

    for sig in signal_families:
        matrix_results[sig] = {}
        for pol in policies:
            cell_seed = int.from_bytes(
                hashlib.sha256(f"{seed}:{sig}:{pol}".encode("utf-8")).digest()[:8], "little"
            )
            pol_rng = np.random.default_rng(cell_seed)

            solved_flags = np.zeros(n_tasks, dtype=int)
            total_costs = np.zeros(n_tasks, dtype=float)
            stopped_flags = np.zeros(n_tasks, dtype=int)
            stop_steps = np.zeros(n_tasks, dtype=float)
            false_stop_true = np.zeros(n_tasks, dtype=int)
            audited_flags = np.zeros(n_tasks, dtype=int)
            audited_false_stops = np.zeros(n_tasks, dtype=int)
            ipw_false_terms = np.zeros(n_tasks, dtype=float)
            multistep5_survived = 0
            unstopped_over_budget_count = 0
            audited_over_budget_count = 0
            if paired_audit_coins is not None and len(paired_audit_coins) != n_tasks:
                raise ValueError("paired_audit_coins must have length equal to len(traces)")

            e_threshold = 1.0 / e_alpha
            restart_yield_per_step = p_restart / max(c_restart, 1e-6)

            for i, tr in enumerate(traces):
                ckpts: list[int] = tr["checkpoints"]
                solve_step: int | None = tr["solve_step"]
                sig_data = tr["signals"][sig]
                p_c_seq: list[float] = sig_data["p_c_hat"]
                hard_wit: list[bool] = sig_data.get("hard_witness", [False] * len(ckpts))
                feat_cost_per_ckpt = float(sig_data.get("feature_cost_per_ckpt", 0.08))

                stop_step: int | None = None
                ckpts_evaluated = 0
                e_wealth = 1.0

                for t_idx, step in enumerate(ckpts):
                    if solve_step is not None and solve_step <= step:
                        break
                    ckpts_evaluated += 1
                    p_c_hat = float(np.clip(p_c_seq[t_idx], 1e-4, 1.0 - 1e-4))
                    is_witness_dead = bool(hard_wit[t_idx])
                    rem_cost_seq = sig_data.get("est_rem_cost", tr.get("est_rem_cost", [24.0] * len(ckpts)))
                    rem_cost_est = max(6.0, float(rem_cost_seq[t_idx]))

                    if pol == "fixed_threshold":
                        if is_witness_dead or optimal_stop_decision(p_c_hat, p_restart):
                            stop_step = step
                            break
                    elif pol == "luby_restarts":
                        if is_witness_dead:
                            stop_step = step
                            break
                        if step >= luby_thresholds[0] and optimal_stop_decision(p_c_hat, p_restart + 0.10):
                            stop_step = step
                            break
                    elif pol == "e_valuator":
                        if is_witness_dead:
                            stop_step = step
                            break
                        e_wealth *= _affine_e_factor(p_c_hat, p_restart)
                        if e_wealth >= e_threshold:
                            stop_step = step
                            break
                    elif pol == "optimal_action_rule":
                        if is_witness_dead:
                            stop_step = step
                            break
                        cont_yield_per_step = p_c_hat / rem_cost_est
                        if restart_yield_per_step > cont_yield_per_step:
                            stop_step = step
                            break
                    elif pol == "hybrid_structural_evalue":
                        if is_witness_dead:
                            stop_step = step
                            break
                        p_hurdle = min(0.95, restart_yield_per_step * rem_cost_est)
                        e_wealth *= _affine_e_factor(p_c_hat, p_hurdle)
                        if e_wealth >= e_threshold:
                            stop_step = step
                            break
                    else:
                        raise ValueError(f"Unknown policy: {pol}")

                feat_overhead = ckpts_evaluated * feat_cost_per_ckpt * float(overhead_scale)

                if stop_step is None:
                    base_cost = min(float(tr["total_unstopped_cost"]), compute_budget_per_task)
                    if unstopped_solved[i] == 1 and (float(solve_step) + feat_overhead > compute_budget_per_task):
                        unstopped_over_budget_count += 1
                    if strict_overhead_budget:
                        if solve_step is not None and (float(solve_step) + feat_overhead <= compute_budget_per_task):
                            solved_flags[i] = 1
                            total_costs[i] = float(solve_step) + feat_overhead
                        else:
                            solved_flags[i] = 0
                            total_costs[i] = float(compute_budget_per_task)
                    else:
                        solved_flags[i] = unstopped_solved[i]
                        total_costs[i] = base_cost + feat_overhead
                else:
                    stopped_flags[i] = 1
                    stop_steps[i] = float(stop_step)
                    y_cont = int(unstopped_solved[i])
                    false_stop_true[i] = y_cont

                    is_audited = (
                        bool(paired_audit_coins[i])
                        if paired_audit_coins is not None
                        else bool(pol_rng.random() < p_audit)
                    )
                    if pol_rng.random() < (p_audit ** 5):
                        multistep5_survived += 1

                    if is_audited:
                        audited_flags[i] = 1
                        # Unrestricted counterfactual continuation label (strictly for false-stop audit!)
                        audited_false_stops[i] = y_cont
                        ipw_false_terms[i] = float(y_cont) / p_audit
                        # Capped operational budgeted reward & cost (separate from unrestricted label!)
                        if strict_overhead_budget:
                            if solve_step is not None and (float(solve_step) + feat_overhead <= compute_budget_per_task):
                                solved_flags[i] = 1
                                total_costs[i] = float(solve_step) + feat_overhead
                            else:
                                if y_cont == 1:
                                    audited_over_budget_count += 1
                                solved_flags[i] = 0
                                total_costs[i] = float(compute_budget_per_task)
                        else:
                            total_costs[i] = float(tr["total_unstopped_cost"]) + feat_overhead
                            solved_flags[i] = y_cont
                    else:
                        rem_budget = max(0.0, compute_budget_per_task - stop_step - feat_overhead)
                        r_cost = float(tr["restart_cost"])
                        r_solved = bool(tr["restart_solved"]) and (r_cost <= rem_budget)
                        solved_flags[i] = 1 if r_solved else 0
                        total_costs[i] = stop_step + min(r_cost, rem_budget) + feat_overhead

            n_stopped = int(np.sum(stopped_flags))
            n_audited = int(np.sum(audited_flags))
            n_aud_false = int(np.sum(audited_false_stops))
            true_fs_rate = float(np.sum(false_stop_true) / n_stopped) if n_stopped > 0 else 0.0
            fs_given_solv = float(np.sum(false_stop_true) / max(n_solvable, 1))
            ipw_fs_rate = float(np.sum(ipw_false_terms) / n_stopped) if n_stopped > 0 else 0.0
            emp_aud_fs_rate = float(n_aud_false / n_audited) if n_audited > 0 else 0.0
            cp_upper_95 = clopper_pearson_upper(n_aud_false, n_audited, conf=0.95)
            ht_var_exact = (true_fs_rate * (1.0 - p_audit) / (n_stopped * p_audit)) if n_stopped > 0 else 0.0
            ht_var_bound = ((1.0 - p_audit) / (4.0 * n_stopped * p_audit)) if n_stopped > 0 else 0.0

            mean_cost = float(np.mean(total_costs))
            solve_rate = float(np.mean(solved_flags))
            compute_saved_pct = float(100.0 * (baseline_mean_cost - mean_cost) / max(baseline_mean_cost, 1e-9))
            solved_per_1k_steps = float(1000.0 * np.sum(solved_flags) / max(float(np.sum(total_costs)), 1e-9))

            matrix_results[sig][pol] = {
                "solve_rate": solve_rate,
                "solve_rate_delta_vs_unstopped": float(solve_rate - baseline_solve_rate),
                "mean_compute_cost": mean_cost,
                "compute_saved_pct": compute_saved_pct,
                "solved_per_1k_steps": solved_per_1k_steps,
                "throughput_gain_pct": float(
                    100.0 * (solved_per_1k_steps - baseline_solved_per_1k) / max(baseline_solved_per_1k, 1e-9)
                ),
                "n_stopped": n_stopped,
                "stop_rate": float(n_stopped / n_tasks),
                "mean_stop_step": float(np.mean(stop_steps[stopped_flags == 1])) if n_stopped > 0 else 0.0,
                "n_audited": n_audited,
                "n_audited_false_stops": n_aud_false,
                "multistep5_complete_audits": int(multistep5_survived),
                "true_false_stop_rate": true_fs_rate,
                "false_stop_rate_given_solvable": fs_given_solv,
                "audited_false_stop_rate_emp": emp_aud_fs_rate,
                "audited_false_stop_rate_ipw": ipw_fs_rate,
                "false_stop_clopper_pearson_95_upper": cp_upper_95,
                "ht_exact_variance": float(ht_var_exact),
                "ht_quarter_variance_bound": float(ht_var_bound),
                "meets_299_audit_threshold": bool(n_audited >= 299),
                "n_unstopped_over_budget_due_to_overhead": int(unstopped_over_budget_count),
                "n_audited_over_budget_due_to_overhead": int(audited_over_budget_count),
                "max_task_compute_cost": float(np.max(total_costs)),
                "operational_budget_capped_uniformly": bool(
                    (not strict_overhead_budget) or float(np.max(total_costs)) <= compute_budget_per_task + 1e-12
                ),
            }

    trivial_baselines = _evaluate_trivial_stopping_baselines(
        traces=traces,
        unstopped_solved=unstopped_solved,
        unstopped_costs=unstopped_costs,
        compute_budget_per_task=compute_budget_per_task,
        p_audit=p_audit,
        luby_unit=luby_unit,
        seed=seed,
    )

    return {
        "n_tasks": n_tasks,
        "p_restart": float(p_restart),
        "c_restart": float(c_restart),
        "compute_budget_per_task": float(compute_budget_per_task),
        "p_audit": float(p_audit),
        "e_alpha": float(e_alpha),
        "equal_restart_prob_across_all_policies": True,
        "baseline_unstopped": {
            "solve_rate": baseline_solve_rate,
            "mean_compute_cost": baseline_mean_cost,
            "solved_per_1k_steps": baseline_solved_per_1k,
        },
        "trivial_baselines": trivial_baselines,
        "signal_diagnostics": signal_diagnostics,
        "policy_matrix": matrix_results,
    }


# ---------------------------------------------------------------------------
# Phase V Repairs (R32 hypergeometric variance, R33 completed-audit e-process)
# ---------------------------------------------------------------------------

def hypergeometric_audit_variance(N: int, m: int, f: float) -> float:
    """Exact conditional variance of audited sample mean given `M = m` without replacement (R32).

        Var(y_bar_aud | M = m) = (f * (1 - f) / m) * ((N - m) / (N - 1)).

    For a full census `m == N` (e.g., `N = m = 2, f = 0.5`), returns exact `0.0` (not `1/8`).
    """
    if N < 2:
        raise ValueError(f"Population size N must be >= 2; got {N}")
    if m < 1 or m > N:
        raise ValueError(f"Audit count m must lie in [1, N]; got m={m}, N={N}")
    if not (0.0 <= f <= 1.0):
        raise ValueError(f"False-stop fraction f must lie in [0, 1]; got {f}")
    return float((f * (1.0 - f) / float(m)) * ((float(N - m)) / float(N - 1)))


def completed_audit_e_process(
    audit_outcomes: Sequence[int],
    p_null: float,
    bet_fraction: float = 0.5,
    alpha: float = 0.05,
) -> dict[str, Any]:
    """True anytime-valid sequential e-process on realized binary audit outcomes `Y_t in {0, 1}` (R33).

    Tests the live-branch null `H_0: E[Y_t | F_{t-1}] >= p_null` (where `Y_t = 1` denotes a
    realized solve/survival on an audited branch) using nonnegative predictable factors

        E_t = 1 + lam * (p_null - Y_t),   0 <= lam <= 1 / (1 - p_null),

    which satisfy `E[E_t | F_{t-1}] = 1 + lam * (p_null - E[Y_t | F_{t-1}]) <= 1` under `H_0`.
    Rejects (stops/flags excess dead-branch rate) at the first time `M_t >= 1 / alpha`.
    """
    if not (0.0 < p_null < 1.0):
        raise ValueError(f"p_null must lie in (0, 1); got {p_null}")
    if not (0.0 < alpha < 1.0):
        raise ValueError(f"alpha must lie in (0, 1); got {alpha}")
    lam_max = 1.0 / (1.0 - p_null)
    lam = float(bet_fraction) * lam_max
    if lam < 0.0 or lam > lam_max + 1e-12:
        raise ValueError(f"bet_fraction must lie in [0, 1]; got {bet_fraction}")

    threshold = 1.0 / alpha
    wealth = 1.0
    trajectory: list[float] = [1.0]
    stop_index: int | None = None
    for idx, y_raw in enumerate(audit_outcomes, start=1):
        if y_raw not in (0, 1):
            raise ValueError(f"Audit outcomes must be binary 0/1; got {y_raw!r}")
        factor = 1.0 + lam * (p_null - float(y_raw))
        wealth *= max(0.0, factor)
        trajectory.append(wealth)
        if stop_index is None and wealth >= threshold:
            stop_index = idx
    return {
        "p_null": float(p_null),
        "lambda_bet": float(lam),
        "alpha": float(alpha),
        "threshold": float(threshold),
        "final_wealth": float(wealth),
        "rejected_null": stop_index is not None,
        "stop_index": stop_index,
        "trajectory": trajectory,
        "is_anytime_valid_supermartingale": True,
    }


def calibrated_two_group_forecast_counterexample(
    p_low: float = 0.01,
    p_high: float = 0.67,
    group_prob: float = 0.5,
    p_null: float = 0.34,
    n_repeated_forecasts: int = 8,
    alpha: float = 0.05,
) -> dict[str, Any]:
    """Exact R33 two-group calibrated forecast counterexample proving Ville's bound
    applies strictly to the conditional null with predictable bets, not repeated forecasts.

    Half of branches have calibrated probability `p_low = 0.01` and half `p_high = 0.67`,
    revealed once, with the binary outcome observed only after `n_repeated_forecasts = 8`
    identical forecasts. Although marginal live probability equals `p_null = 0.34` and each
    forecast is calibrated, conditional validity under `H_0` fails after group revelation:
    the low group reaches `_affine_e_factor(0.01, 0.34) ** 8 = 22.405012... >= 20`, crossing
    threshold `1 / alpha = 20` with overall probability `0.5 >> alpha = 0.05`.
    """
    marginal_live_prob = float(group_prob * p_low + (1.0 - group_prob) * p_high)
    factor_low = _affine_e_factor(p_low, p_null)
    factor_high = _affine_e_factor(p_high, p_null)
    wealth_low_after_k = float(factor_low ** n_repeated_forecasts)
    wealth_high_after_k = float(factor_high ** n_repeated_forecasts)
    threshold = 1.0 / float(alpha)
    low_crosses = bool(wealth_low_after_k >= threshold)
    high_crosses = bool(wealth_high_after_k >= threshold)
    crossing_prob_overall = float(
        (group_prob if low_crosses else 0.0) + ((1.0 - group_prob) if high_crosses else 0.0)
    )
    four_at_017 = float(_affine_e_factor(0.17, p_null) ** 4)
    return {
        "p_low": float(p_low),
        "p_high": float(p_high),
        "group_prob": float(group_prob),
        "p_null": float(p_null),
        "marginal_live_prob": marginal_live_prob,
        "marginal_matches_p_null": bool(abs(marginal_live_prob - p_null) < 1e-12),
        "n_repeated_forecasts": int(n_repeated_forecasts),
        "alpha": float(alpha),
        "threshold": float(threshold),
        "factor_low": float(factor_low),
        "factor_high": float(factor_high),
        "wealth_low_after_k": wealth_low_after_k,
        "wealth_high_after_k": wealth_high_after_k,
        "four_forecasts_at_017_wealth": four_at_017,
        "crossing_prob_overall": crossing_prob_overall,
        "violates_marginal_ville_alpha": bool(crossing_prob_overall > alpha),
        "reason": (
            "Conditional forecast validity E[p_hat_t | F_{t-1}] >= p_null fails after "
            "group revelation at t=1; Ville's <= alpha guarantee applies strictly to "
            "the conditional null with predictable bets on realized outcomes."
        ),
    }


def hypergeometric_zero_failure_upper_count(
    N: int,
    m: int,
    alpha: Fraction | float = Fraction(1, 20),
) -> dict[str, Any]:
    """Exact finite-population (without-replacement) upper failure count K for 0/m failures (R34).

    Using exact rational arithmetic, computes the largest failure count `K in {0, ..., N}`
    such that `P(0 failures in SRS(m) | N, K) = C(N - K, m) / C(N, m) >= alpha`.
    For `N = 6934, m = 347`:
      - pointwise `alpha = 1/20`: `K = 58` (prob 0.050273 >= 0.05; K = 59 gives 0.047736 < 0.05)
      - Bonferroni `alpha = 1/600` (30 cells): `K = 123`.
    """
    if N < 1:
        raise ValueError(f"Population size N must be >= 1; got {N}")
    if m < 1 or m > N:
        raise ValueError(f"Sample size m must lie in [1, N]; got m={m}, N={N}")
    alpha_frac = alpha if isinstance(alpha, Fraction) else Fraction(str(alpha))
    if not (Fraction(0) < alpha_frac < Fraction(1)):
        raise ValueError(f"alpha must lie in (0, 1); got {alpha}")

    k = 0
    prob = Fraction(1)
    prev_prob = Fraction(1)
    while k < N - m and prob >= alpha_frac:
        prev_prob = prob
        k += 1
        prob *= Fraction(N - m - k + 1, N - k + 1)

    if prob >= alpha_frac:
        upper_count = N - m
        prob_at_upper = prob
        first_rejected = N - m + 1
        prob_at_rejected = Fraction(0)
    else:
        upper_count = k - 1
        prob_at_upper = prev_prob
        first_rejected = k
        prob_at_rejected = prob

    alpha_f = float(alpha_frac)
    binomial_upper = float(1.0 - (alpha_f ** (1.0 / float(m))))
    return {
        "N": int(N),
        "m": int(m),
        "alpha": float(alpha_f),
        "alpha_exact": f"{alpha_frac.numerator}/{alpha_frac.denominator}",
        "upper_count": int(upper_count),
        "upper_fraction": float(upper_count / float(N)),
        "prob_zero_at_upper_count": float(prob_at_upper),
        "first_rejected_count": int(first_rejected),
        "prob_zero_at_first_rejected": float(prob_at_rejected),
        "binomial_upper_rate": binomial_upper,
    }
