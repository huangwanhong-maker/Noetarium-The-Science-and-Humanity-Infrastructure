"""Reusable presentation-repair, economy-detectability-repairability trilemma,
four-clock physical unfolding, and 3-axis operational elegance engine (P10; ADR 0230).

Reuses `science.revision_rights` (`analyze_fault_localization`, `seam_energy_and_repair`)
so graph cycle-space localization and harmonic seam energies stay synchronized across
P08 and P10.

Provides exact finite-instance computations:
  1. `presentation_repair_profile(G)`: exact `(n, m, D_max, R_worst, R_mean, R*D, beta_1,
     silent_bridges, visible_edges, uniquely_localizable, mean_l1_harmonic_shift)` plus
     matched semantic vertex-flip edit counts and edge residual frustration energies.
  2. `four_clock_unfolding_profile(...)`: exact separation across 4 physical/computational
     clocks (boolean circuit depth, sequential RAM/Turing steps, parallel local CA /
     Lieb-Robinson light-cone rounds, and dissipative/thermodynamic Laplacian relaxation).
  3. `operational_elegance_profile(...)` and `pareto_frontier(...)`: strictly non-scalar
     3-axis operational profile (MDL description length, perturbation repair cost, held-out
     transfer score) with exact Pareto dominance and rank-correlation diagnostics.
  4. `verify_order3_merge_tensor_ranks(...)`: constructive verification of signed vs.
     nonnegative/Boolean order-3 group-algebra merge tensor ranks on `F_2^d` (`2^d` vs `4^d`)
     and non-abelian `S_3` (flattening `6`, Alder-Strassen / Strassen signed `9`, Boolean `36`).
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
from fractions import Fraction
import math
from typing import Any, Hashable, Iterable, Sequence

import networkx as nx
import numpy as np
from scipy import stats

from science import revision_rights as rr


# ---------------------------------------------------------------------------
# 1. Presentation Repair Profile & Economy-Detectability-Repairability Trilemma
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class PresentationRepairProfile:
    n: int
    m: int
    num_components: int
    D_max: int
    D_mean: float
    R_worst: int | None
    R_mean: float | None
    R_times_D: int | None
    beta_1: int
    silent_bridges: int
    visible_edges: int
    uniquely_localizable_edges: int
    ambiguous_2cut_classes: int
    silent_repairable_fraction: float
    feasible_edge_fraction: float
    any_edge_exactly_repairable: bool
    all_edges_exactly_repairable: bool
    edge_repair_status: tuple[dict[str, Any], ...]
    fault_visibility_fraction: float
    unique_localizability_fraction: float
    mean_l1_harmonic_shift: float
    max_l1_harmonic_shift: float
    mean_edge_residual_energy: float
    vertex_flip_max_edge_edits: int
    vertex_flip_mean_edge_edits: float
    vertex_flip_hamming_repair: int
    satisfies_prop30_bound: bool

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


def presentation_repair_profile(G: nx.Graph) -> PresentationRepairProfile:
    """Compute exact presentation repair, trilemma, and harmonic blast-radius metrics.

    On every tree (`beta_1 = 0`), every edge is a bridge, `mean_edge_residual_energy == 0`,
    exact discrete Hamming repair equals median-centered harmonic `l1` shift
    `||L^+ alpha_e - median(L^+ alpha_e)||_1`, and `R_worst * D_max >= n - 1` (`Prop 30`).
    Adding cycles (`beta_1 >= 1`) trades silent single-edge repairability for fault visibility
    and unique 2-edge-cut localization (`Prop 32`).
    """
    nodes = list(G.nodes())
    n = len(nodes)
    idx = {v: i for i, v in enumerate(nodes)}

    if isinstance(G, nx.MultiGraph):
        edges_raw = [(u, v, f"e{i}") for i, (u, v, _) in enumerate(G.edges(keys=True))]
    else:
        edges_raw = [(u, v, f"e{i}") for i, (u, v) in enumerate(G.edges())]
    m = len(edges_raw)
    degrees = [int(G.degree(v)) for v in nodes] if n > 0 else [0]
    D_max = max(degrees) if degrees else 0
    D_mean = float(np.mean(degrees)) if degrees else 0.0

    # Fast exact O(n) path for simple connected trees (beta_1 = 0):
    # Every edge is a bridge, residual frustration energy is identically 0, and
    # median-centered harmonic l1 shift equals exact discrete min(s_e, n - s_e).
    if n >= 1 and m == n - 1 and nx.is_connected(G):
        # Single DFS from nodes[0] computes exact subtree size s_e for all n - 1 edges in O(n)
        root = nodes[0]
        parent_map: dict[Hashable, Hashable | None] = {root: None}
        order: list[Hashable] = [root]
        stack = [root]
        while stack:
            u = stack.pop()
            for w in G.neighbors(u):
                if w not in parent_map:
                    parent_map[w] = u
                    order.append(w)
                    stack.append(w)
        subtree_sz = {v: 1 for v in nodes}
        edge_cost_by_pair: dict[frozenset[Hashable], int] = {}
        bridge_repairs: list[int] = []
        for u in reversed(order):
            p = parent_map[u]
            if p is not None:
                s_u = subtree_sz[u]
                cost_e = min(s_u, n - s_u)
                bridge_repairs.append(cost_e)
                edge_cost_by_pair[frozenset((u, p))] = cost_e
                subtree_sz[p] += s_u
        R_worst: int | None = max(bridge_repairs) if bridge_repairs else None
        R_mean: float | None = float(np.mean(bridge_repairs)) if bridge_repairs else None
        R_times_D: int | None = (R_worst * D_max) if R_worst is not None else None
        edge_status = tuple(
            {
                "edge_index": i,
                "u": u,
                "v": v,
                "exact_repair_feasible": True,
                "exact_repair_cost": edge_cost_by_pair[frozenset((u, v))],
            }
            for i, (u, v, _) in enumerate(edges_raw)
        )
        prop30_ok = True if R_times_D is None else (R_times_D >= max(0, n - 1))
        return PresentationRepairProfile(
            n=n,
            m=m,
            num_components=1,
            D_max=D_max,
            D_mean=D_mean,
            R_worst=R_worst,
            R_mean=R_mean,
            R_times_D=R_times_D,
            beta_1=0,
            silent_bridges=m,
            visible_edges=0,
            uniquely_localizable_edges=0,
            ambiguous_2cut_classes=0,
            silent_repairable_fraction=1.0 if m > 0 else 0.0,
            feasible_edge_fraction=1.0 if m > 0 else 0.0,
            any_edge_exactly_repairable=(m > 0),
            all_edges_exactly_repairable=(m > 0),
            edge_repair_status=edge_status,
            fault_visibility_fraction=0.0,
            unique_localizability_fraction=0.0,
            mean_l1_harmonic_shift=float(R_mean) if R_mean is not None else 0.0,
            max_l1_harmonic_shift=float(R_worst) if R_worst is not None else 0.0,
            mean_edge_residual_energy=0.0,
            vertex_flip_max_edge_edits=D_max,
            vertex_flip_mean_edge_edits=D_mean,
            vertex_flip_hamming_repair=1,
            satisfies_prop30_bound=prop30_ok,
        )

    loc = rr.analyze_fault_localization(nodes, edges_raw)
    c0 = loc.num_components
    beta_1 = loc.cycle_rank

    # Exact discrete bridge repair costs min(s_e, n_comp - s_e)
    comp_size: dict[Hashable, int] = {}
    for comp in nx.connected_components(G):
        sz = len(comp)
        for v in comp:
            comp_size[v] = sz

    G_simple_work = nx.MultiGraph()
    G_simple_work.add_nodes_from(nodes)
    for k_i, (u, v, _) in enumerate(edges_raw):
        G_simple_work.add_edge(u, v, key=k_i)

    bridge_repairs: list[int] = []
    bridge_cost_by_idx: dict[int, int] = {}
    for e_idx in loc.silent_bridges:
        u, v, _ = edges_raw[e_idx]
        G_simple_work.remove_edge(u, v, key=e_idx)
        s_u = len(nx.node_connected_component(G_simple_work, u))
        n_c = comp_size[u]
        cost_e = min(s_u, n_c - s_u)
        bridge_repairs.append(cost_e)
        bridge_cost_by_idx[e_idx] = cost_e
        G_simple_work.add_edge(u, v, key=e_idx)

    # R25: Conditional exact-repair costs are nullable (None when no single-edge perturbation
    # admits an exact repair, e.g., any 2-edge-connected cycle graph).
    R_worst: int | None = max(bridge_repairs) if bridge_repairs else None
    R_mean: float | None = float(np.mean(bridge_repairs)) if bridge_repairs else None
    R_times_D: int | None = (R_worst * D_max) if R_worst is not None else None
    edge_status = tuple(
        {
            "edge_index": i,
            "u": u,
            "v": v,
            "exact_repair_feasible": (i in bridge_cost_by_idx),
            "exact_repair_cost": bridge_cost_by_idx.get(i),
        }
        for i, (u, v, _) in enumerate(edges_raw)
    )

    # Exact continuous harmonic shift `x* = L^+ alpha_e` and residual energy `0.5 * (1 - R_eff(e))`
    if n > 0 and m > 0:
        L = nx.laplacian_matrix(G, nodelist=nodes).toarray().astype(float)
        L_pinv = np.linalg.pinv(L)
        l1_shifts: list[float] = []
        resid_energies: list[float] = []
        for u, v, _ in edges_raw:
            iu, iv = idx[u], idx[v]
            # L^+ (e_u - e_v) = col_iu - col_iv
            shift = L_pinv[:, iu] - L_pinv[:, iv]
            # Center within connected component of u (for disconnected graphs)
            if c0 == 1:
                med = float(np.median(shift))
                l1_val = float(np.sum(np.abs(shift - med)))
            else:
                comp_nodes = [idx[w] for w in nx.node_connected_component(G, u)]
                sub = shift[comp_nodes]
                med = float(np.median(sub))
                l1_val = float(np.sum(np.abs(sub - med)))
            r_eff = float(shift[iu] - shift[iv])
            l1_shifts.append(l1_val)
            resid_energies.append(max(0.0, 0.5 * (1.0 - r_eff)))
        mean_l1 = float(np.mean(l1_shifts))
        max_l1 = float(np.max(l1_shifts))
        mean_resid = float(np.mean(resid_energies))
    else:
        mean_l1 = 0.0
        max_l1 = 0.0
        mean_resid = 0.0

    n_silent = len(loc.silent_bridges)
    n_visible = m - n_silent
    n_unique = len(loc.uniquely_localizable)

    is_tree = (c0 == 1 and beta_1 == 0 and n >= 1)
    satisfies_prop30 = (
        (True if R_times_D is None else (R_times_D >= max(0, n - 1))) if is_tree else True
    )
    feas_frac = float(n_silent / m) if m > 0 else 0.0

    return PresentationRepairProfile(
        n=n,
        m=m,
        num_components=c0,
        D_max=D_max,
        D_mean=D_mean,
        R_worst=R_worst,
        R_mean=R_mean,
        R_times_D=R_times_D,
        beta_1=beta_1,
        silent_bridges=n_silent,
        visible_edges=n_visible,
        uniquely_localizable_edges=n_unique,
        ambiguous_2cut_classes=len(loc.ambiguous_classes),
        silent_repairable_fraction=feas_frac,
        feasible_edge_fraction=feas_frac,
        any_edge_exactly_repairable=(n_silent > 0),
        all_edges_exactly_repairable=(m > 0 and n_silent == m),
        edge_repair_status=edge_status,
        fault_visibility_fraction=float(n_visible / m) if m > 0 else 0.0,
        unique_localizability_fraction=float(n_unique / m) if m > 0 else 0.0,
        mean_l1_harmonic_shift=mean_l1,
        max_l1_harmonic_shift=max_l1,
        mean_edge_residual_energy=mean_resid,
        vertex_flip_max_edge_edits=D_max,
        vertex_flip_mean_edge_edits=D_mean,
        vertex_flip_hamming_repair=1 if n >= 1 else 0,
        satisfies_prop30_bound=satisfies_prop30,
    )


# ---------------------------------------------------------------------------
# 1b. Canonical Tree & Cycle-Augmented Graph Builders
# ---------------------------------------------------------------------------

def make_star_tree(n: int) -> nx.Graph:
    return nx.star_graph(n - 1)


def make_path_tree(n: int) -> nx.Graph:
    return nx.path_graph(n)


def make_kary_tree(n: int, k: int) -> nx.Graph:
    """Balanced k-ary tree on exactly `n` vertices (0 = root, BFS order)."""
    G = nx.Graph()
    G.add_nodes_from(range(n))
    for child in range(1, n):
        parent = (child - 1) // k
        G.add_edge(parent, child)
    return G


def make_caterpillar_tree(n: int, spine_len: int | None = None) -> nx.Graph:
    """Caterpillar tree with `spine_len` backbone vertices and remaining leaves distributed evenly."""
    if spine_len is None:
        spine_len = max(2, int(round(math.sqrt(n))))
    spine_len = max(1, min(n, spine_len))
    G = nx.Graph()
    G.add_nodes_from(range(n))
    for i in range(spine_len - 1):
        G.add_edge(i, i + 1)
    for idx_leaf, v in enumerate(range(spine_len, n)):
        anchor = idx_leaf % spine_len
        G.add_edge(anchor, v)
    return G


def make_random_prufer_tree(n: int, rng: np.random.Generator) -> nx.Graph:
    """Uniform random labeled tree on `n` vertices via Prüfer sequence."""
    if n <= 1:
        G = nx.Graph()
        G.add_nodes_from(range(n))
        return G
    if n == 2:
        G = nx.Graph()
        G.add_edge(0, 1)
        return G
    seq = rng.integers(0, n, size=n - 2).tolist()
    return nx.from_prufer_sequence(seq)


def augment_with_cycles(
    base_tree: nx.Graph,
    num_extra_edges: int,
    rng: np.random.Generator,
) -> nx.Graph:
    """Add `num_extra_edges` distinct non-tree chord edges deterministically from `rng`."""
    G = base_tree.copy()
    nodes = list(G.nodes())
    n = len(nodes)
    if num_extra_edges <= 0 or n < 3:
        return G
    existing = {tuple(sorted((u, v))) for u, v in G.edges()}
    candidates = [
        (nodes[i], nodes[j])
        for i in range(n)
        for j in range(i + 1, n)
        if tuple(sorted((nodes[i], nodes[j]))) not in existing
    ]
    k = min(num_extra_edges, len(candidates))
    chosen_idx = rng.choice(len(candidates), size=k, replace=False)
    for idx_c in chosen_idx:
        u, v = candidates[int(idx_c)]
        G.add_edge(u, v)
    return G


def equal_energy_seam_control(n: int = 256) -> dict[str, Any]:
    """Verify the Vol VI Eq. (3.2a) equal-energy adverse control on Star(n) vs Path(n).

    Shows that Star(leaf-to-leaf) and Path(middle seam at distance 2) have IDENTICAL
    effective resistance `R_eff = 2.0` and IDENTICAL seam energy jump `Delta E = 1/3`,
    yet differ in median-centered `l1` repair blast radius by `(n - 1) / 2` (`127.5x` at `n=256`).
    """
    G_star = make_star_tree(n)
    G_path = make_path_tree(n)
    mid = (n // 2) - 1
    star_res = rr.seam_energy_and_repair(G_star, 1, 2, weight=1.0, discrepancy=1.0)
    path_end = rr.seam_energy_and_repair(G_path, 0, n - 1, weight=1.0, discrepancy=1.0)
    path_mid = rr.seam_energy_and_repair(G_path, mid, mid + 2, weight=1.0, discrepancy=1.0)
    ratio_mid_vs_star = path_mid["l1_shift_median_centered"] / star_res["l1_shift_median_centered"]
    ratio_end_vs_star = path_end["l1_shift_median_centered"] / star_res["l1_shift_median_centered"]
    return {
        "n": n,
        "star_leaf_seam": star_res,
        "path_end_seam": path_end,
        "path_middle_dist2_seam": path_mid,
        "equal_energy_match_abs_diff": abs(star_res["delta_energy"] - path_mid["delta_energy"]),
        "equal_energy_l1_blast_ratio": ratio_mid_vs_star,
        "end_seam_l1_blast_ratio": ratio_end_vs_star,
        "end_seam_energy_ratio_star_over_path": star_res["delta_energy"] / path_end["delta_energy"],
    }


# ---------------------------------------------------------------------------
# 2. Four-Clock Physical Unfolding Profile
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class FourClockProfile:
    family: str
    n: int
    fan_in_k: int
    clock1_circuit_depth: int
    clock1_causal_cone_lb: int
    clock2_sequential_steps: int
    clock3_ca_lightcone_rounds: int
    clock3_spatial_diameter: int
    clock4_spectral_gap: float
    clock4_relaxation_time: float
    clock4_landauer_min_nats: float
    cone_capacity_at_depth: int
    cone_bound_satisfied: bool
    clock3_vertex_gather_radius: int = 0
    clock3_traversal_rounds: int = 0
    grid_shape: tuple[int, int] | None = None

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


def _factor_occupied_2d_grid(n: int, require_square: bool = False) -> tuple[int, int]:
    """Return exact occupied 2D grid dimensions `(rows, cols)` with `rows * cols == n`."""
    s = math.isqrt(n)
    if s * s == n:
        return s, s
    if require_square:
        raise ValueError(
            f"grid2d_parity requires a perfect square n when require_square_grid=True; got n={n}"
        )
    for r in range(s, 1, -1):
        if n % r == 0:
            return r, n // r
    raise ValueError(
        f"grid2d_parity cannot form a 2D occupied grid for prime n={n} (pass a composite/square n)"
    )


def four_clock_unfolding_profile(
    family: str,
    n: int,
    fan_in_k: int = 2,
    lr_velocity: float = 1.0,
    erased_bits: int | None = None,
    *,
    require_square_grid: bool = False,
) -> FourClockProfile:
    """Compute exact 4-clock unfolding profile separating circuit, RAM, CA, and relaxation time.

    Uses a unified synchronous vertex-gather readout convention for Clock 3 (`T = min_v max_u d(u, v)`
    = exact graph vertex radius divided by `lr_velocity`) while separately reporting end-to-end
    diameter traversal rounds (`clock3_traversal_rounds`):
      - `'star_parity'`: hub readout radius `1` (vs. leaf-to-leaf traversal `2` for `n >= 3`),
        exact combinatorial Laplacian Fiedler gap `2.0` for `n == 2` (`K_2`) and `1.0` for `n >= 3`.
      - `'path_parity'`: exact vertex radius `n // 2` (`128` at `n = 256`), diameter `n - 1`.
      - `'grid2d_parity'`: exact occupied `rows x cols` grid (`rows * cols == n`), exact vertex
        radius `(rows // 2) + (cols // 2)` (`16` on `16 x 16`, NOT half-diameter `15`), diameter
        `(rows - 1) + (cols - 1)`, exact Fiedler gap `min(2(1-cos(pi/rows)), 2(1-cos(pi/cols)))`.
      - `'binary_tree_parity'`: balanced binary tree exact vertex radius `nx.radius(G)` (`8` at `n = 256`).
      - `'sequential_chain'`: inherently depth-`(n - 1)` sequential circuit.
    """
    if n < 2:
        raise ValueError("n must be >= 2")
    if fan_in_k < 2:
        raise ValueError("fan_in_k must be >= 2")
    if lr_velocity <= 0:
        raise ValueError("lr_velocity must be > 0")

    cone_lb = math.ceil(math.log(n, fan_in_k))
    bits_erased = (n - 1) if erased_bits is None else erased_bits
    landauer_nats = float(bits_erased * math.log(2.0))
    grid_shape: tuple[int, int] | None = None

    if family == "star_parity":
        d_circuit = cone_lb
        t_seq = n - 1
        diam = 2 if n >= 3 else 1
        rad = 1
        t_ca = math.ceil(rad / lr_velocity)
        t_trav = math.ceil(diam / lr_velocity)
        # Exact combinatorial Laplacian Fiedler eigenvalue: K_2 (n=2) has {0, 2}; Star(n>=3) has {0, 1, ..., 1, n}
        gap = 2.0 if n == 2 else 1.0
    elif family == "path_parity":
        d_circuit = cone_lb
        t_seq = n - 1
        diam = n - 1
        rad = n // 2
        t_ca = math.ceil(rad / lr_velocity)
        t_trav = math.ceil(diam / lr_velocity)
        gap = 2.0 * (1.0 - math.cos(math.pi / n))
    elif family == "grid2d_parity":
        rows, cols = _factor_occupied_2d_grid(n, require_square=require_square_grid)
        grid_shape = (rows, cols)
        diam = (rows - 1) + (cols - 1)
        rad = (rows // 2) + (cols // 2)
        d_circuit = cone_lb
        t_seq = n - 1
        t_ca = math.ceil(rad / lr_velocity)
        t_trav = math.ceil(diam / lr_velocity)
        gap = min(
            2.0 * (1.0 - math.cos(math.pi / rows)),
            2.0 * (1.0 - math.cos(math.pi / cols)),
        )
    elif family == "binary_tree_parity":
        G = make_kary_tree(n, 2)
        d_circuit = cone_lb
        t_seq = n - 1
        diam = int(nx.diameter(G))
        rad = int(nx.radius(G))
        t_ca = math.ceil(rad / lr_velocity)
        t_trav = math.ceil(diam / lr_velocity)
        L = nx.laplacian_matrix(G).toarray().astype(float)
        evals = np.linalg.eigvalsh(L)
        gap = float(evals[1])
    elif family == "sequential_chain":
        d_circuit = n - 1
        t_seq = n - 1
        diam = n - 1
        rad = n - 1
        t_ca = math.ceil((n - 1) / lr_velocity)
        t_trav = t_ca
        gap = 2.0 * (1.0 - math.cos(math.pi / n))
    else:
        raise ValueError(f"Unknown four-clock family: {family}")

    relax_time = 1.0 / max(gap, 1e-15)
    cone_cap = fan_in_k ** d_circuit
    return FourClockProfile(
        family=family,
        n=n,
        fan_in_k=fan_in_k,
        clock1_circuit_depth=d_circuit,
        clock1_causal_cone_lb=cone_lb,
        clock2_sequential_steps=t_seq,
        clock3_ca_lightcone_rounds=t_ca,
        clock3_spatial_diameter=diam,
        clock4_spectral_gap=gap,
        clock4_relaxation_time=relax_time,
        clock4_landauer_min_nats=landauer_nats,
        cone_capacity_at_depth=cone_cap,
        cone_bound_satisfied=(cone_cap >= n),
        clock3_vertex_gather_radius=rad,
        clock3_traversal_rounds=t_trav,
        grid_shape=grid_shape,
    )


# ---------------------------------------------------------------------------
# 3. Strictly Non-Scalar 3-Axis Operational Elegance Profile
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class OperationalEleganceProfile:
    """Strictly non-scalar 3-axis operational profile (Vol VI Ch. 6).

    Axes (kept explicitly separated, never collapsed into an arbitrary scalar):
      1. `description_length`: MDL / syntactic conciseness (lower is better; e.g., lines/theorems).
      2. `repair_cost`: perturbation repair blast radius / downstream maintenance cost (lower is better).
      3. `transfer_score`: held-out cross-domain transfer / out-of-area reuse (higher is better).
    """
    item_id: str
    description_length: float
    repair_cost: float
    transfer_score: float

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


def operational_elegance_profile(
    description_length: float,
    repair_cost: float,
    transfer_score: float,
    item_id: str = "",
) -> OperationalEleganceProfile:
    """Construct an explicit 3-axis non-scalar operational elegance profile."""
    return OperationalEleganceProfile(
        item_id=item_id,
        description_length=float(description_length),
        repair_cost=float(repair_cost),
        transfer_score=float(transfer_score),
    )


def dominates(a: OperationalEleganceProfile, b: OperationalEleganceProfile) -> bool:
    """Return True iff `a` strictly Pareto-dominates `b` (min DL, min repair, max transfer)."""
    le_all = (
        a.description_length <= b.description_length
        and a.repair_cost <= b.repair_cost
        and a.transfer_score >= b.transfer_score
    )
    lt_one = (
        a.description_length < b.description_length
        or a.repair_cost < b.repair_cost
        or a.transfer_score > b.transfer_score
    )
    return le_all and lt_one


def pareto_frontier(
    profiles: Sequence[OperationalEleganceProfile],
) -> list[OperationalEleganceProfile]:
    """Compute the exact non-dominated Pareto frontier over the 3 elegance axes.

    Uses an O(N log N + N * F) sweep sorted by `(description_length, repair_cost, -transfer_score)`
    so it handles N = 6,389 Mathlib modules in milliseconds.
    """
    if not profiles:
        return []
    ordered = sorted(
        profiles,
        key=lambda p: (p.description_length, p.repair_cost, -p.transfer_score),
    )
    frontier: list[OperationalEleganceProfile] = []
    for cand in ordered:
        is_dom = False
        for existing in frontier:
            if dominates(existing, cand):
                is_dom = True
                break
        if not is_dom:
            frontier.append(cand)
    return frontier


def elegance_tradeoff_diagnostics(
    profiles: Sequence[OperationalEleganceProfile],
) -> dict[str, Any]:
    """Compute exact Spearman correlations and Pareto structure across all 3 operational axes."""
    if not profiles:
        return {"n": 0}
    dl = np.array([p.description_length for p in profiles], dtype=float)
    rep = np.array([p.repair_cost for p in profiles], dtype=float)
    tr = np.array([p.transfer_score for p in profiles], dtype=float)

    # Convert all 3 axes to "higher-is-better" orientation for clear correlation reading:
    # conciseness = -description_length, repair_stability = -repair_cost, transfer = +transfer_score
    r_conc_stab, p_conc_stab = stats.spearmanr(-dl, -rep)
    r_conc_trans, p_conc_trans = stats.spearmanr(-dl, tr)
    r_stab_trans, p_stab_trans = stats.spearmanr(-rep, tr)

    front = pareto_frontier(profiles)
    # Identify single-axis champions to check if any single item maximizes all 3 axes
    best_conc = min(profiles, key=lambda p: (p.description_length, p.repair_cost, -p.transfer_score))
    best_stab = min(profiles, key=lambda p: (p.repair_cost, p.description_length, -p.transfer_score))
    best_trans = max(profiles, key=lambda p: (p.transfer_score, -p.repair_cost, -p.description_length))
    unique_champion = (best_conc.item_id == best_stab.item_id == best_trans.item_id)

    return {
        "n": len(profiles),
        "pareto_frontier_size": len(front),
        "pareto_frontier_fraction": len(front) / len(profiles),
        "single_scalar_champion_exists": unique_champion,
        "champions": {
            "conciseness": best_conc.to_dict(),
            "repair_stability": best_stab.to_dict(),
            "transfer": best_trans.to_dict(),
        },
        "spearman_higher_is_better": {
            "conciseness_vs_repair_stability": {"rho": float(r_conc_stab), "p": float(p_conc_stab)},
            "conciseness_vs_transfer": {"rho": float(r_conc_trans), "p": float(p_conc_trans)},
            "repair_stability_vs_transfer": {"rho": float(r_stab_trans), "p": float(p_stab_trans)},
        },
        "summary_quantiles": {
            "description_length": {
                "median": float(np.median(dl)),
                "p90": float(np.quantile(dl, 0.90)),
                "mean": float(np.mean(dl)),
            },
            "repair_cost": {
                "median": float(np.median(rep)),
                "p90": float(np.quantile(rep, 0.90)),
                "mean": float(np.mean(rep)),
            },
            "transfer_score": {
                "median": float(np.median(tr)),
                "p90": float(np.quantile(tr, 0.90)),
                "mean": float(np.mean(tr)),
            },
        },
    }


# ---------------------------------------------------------------------------
# 4. Exact Order-3 Merge Tensor Rank Verifier (F_2^d and S_3)
# ---------------------------------------------------------------------------

def verify_order3_merge_tensor_ranks() -> dict[str, Any]:
    """Verify exact order-3 group-algebra merge tensor ranks (08 §III.2 & Alder-Strassen).

    For a 3-way merge `a * b = c` in finite group `G`, the multiplication tensor
    `T[a, b, c] = 1_{a*b = c}` has:
      - Over `F_2^d` (`|G| = 2^d`):
          flattening rank = `2^d`,
          signed real tensor rank = `2^d` (explicit Walsh-Hadamard diagonalization verified!),
          constructive / nonnegative / Boolean tensor rank = `4^d` (every supported 3D box has size 1!).
      - Over non-abelian `S_3` (`|G| = 6`):
          flattening rank = `6`,
          Alder-Strassen (1981) exact lower bound `2*dim(R[S_3]) - t = 12 - 3 = 9`,
          explicit Artin-Wedderburn + Strassen rank-9 real decomposition verified to machine precision,
          constructive / nonnegative / Boolean tensor rank = `36 = |S_3|^2`.
    """
    f2_results: dict[str, Any] = {}
    for d in (1, 2, 3, 4):
        N = 1 << d
        # Build exact 3-way multiplication tensor T[a, b, c] = 1_{a XOR b = c}
        T = np.zeros((N, N, N), dtype=float)
        for a in range(N):
            for b in range(N):
                T[a, b, a ^ b] = 1.0

        # Flattening rank along mode 0
        flat_rank = int(np.linalg.matrix_rank(T.reshape(N, N * N)))

        # Constructive / nonnegative / Boolean rank check:
        # In any group multiplication tensor, fixing any two entries fixes the third uniquely,
        # so no 2x2x1, 2x1x2, or 1x2x2 supported sub-box exists -> every rank-1 nonnegative term
        # can cover at most 1 nonzero entry -> nonnegative/Boolean rank == nnz(T) == N^2 == 4^d!
        nnz = int(np.sum(T > 0.5))
        has_size2_box = False
        # Verify explicitly that no two distinct (a1, b1) and (a2, b2) form a supported 2x2 slice in any mode
        for c in range(N):
            # Slice T[:, :, c] is a permutation matrix (no 2x2 all-1 submatrix, no row/col with >=2 ones)
            if np.any(np.sum(T[:, :, c], axis=0) > 1.5) or np.any(np.sum(T[:, :, c], axis=1) > 1.5):
                has_size2_box = True

        # Explicit rank-N signed Walsh-Hadamard decomposition:
        # T[a, b, c] = (1/N) sum_{w=0}^{N-1} chi_w(a) chi_w(b) chi_w(c)
        H = np.zeros((N, N), dtype=float)
        for w in range(N):
            for x in range(N):
                H[w, x] = -1.0 if ((w & x).bit_count() & 1) else 1.0
        T_recon = np.einsum("wa,wb,wc->abc", H, H, H) / float(N)
        wh_err = float(np.max(np.abs(T - T_recon)))

        f2_results[f"F2^{d}"] = {
            "d": d,
            "group_order": N,
            "flattening_rank": flat_rank,
            "signed_real_rank_walsh_hadamard": N,
            "walsh_hadamard_max_recon_err": wh_err,
            "constructive_nonnegative_rank": nnz,
            "expected_4_to_d": 4**d,
            "max_supported_box_size_is_1": not has_size2_box,
            "quadratic_gap_ratio": nnz / N,
        }

    # Non-abelian S_3 verification
    S3 = [(0, 1, 2), (1, 2, 0), (2, 0, 1), (1, 0, 2), (0, 2, 1), (2, 1, 0)]
    idx_s3 = {g: i for i, g in enumerate(S3)}
    N_s3 = 6
    T_s3 = np.zeros((N_s3, N_s3, N_s3), dtype=float)
    for i, a in enumerate(S3):
        for j, b in enumerate(S3):
            prod = tuple(a[x] for x in b)
            T_s3[i, j, idx_s3[prod]] = 1.0

    flat_s3 = int(np.linalg.matrix_rank(T_s3.reshape(N_s3, N_s3 * N_s3)))
    nnz_s3 = int(np.sum(T_s3 > 0.5))

    # Explicit Artin-Wedderburn isomorphism R[S_3] -> R (triv) + R (sgn) + M_2(R) (std 2D irrep)
    # Standard 2D real orthogonal irrep of S_3 (triangle symmetries):
    s3_mats: list[np.ndarray] = []
    # Generators: r = (1,2,0) rotation by 120 deg, s = (1,0,2) reflection
    c120, s120 = -0.5, math.sqrt(3.0) / 2.0
    R120 = np.array([[c120, -s120], [s120, c120]], dtype=float)
    Ref = np.array([[1.0, 0.0], [0.0, -1.0]], dtype=float)
    rep_map = {
        (0, 1, 2): np.eye(2),
        (1, 2, 0): R120,
        (2, 0, 1): R120 @ R120,
        (1, 0, 2): Ref,
        (0, 2, 1): R120 @ R120 @ Ref,
        (2, 1, 0): R120 @ Ref,
    }
    # Check homomorphism property of rep_map
    for a in S3:
        for b in S3:
            ab = tuple(a[x] for x in b)
            assert np.allclose(rep_map[a] @ rep_map[b], rep_map[ab], atol=1e-12)
    sgn_map = {
        (0, 1, 2): 1.0, (1, 2, 0): 1.0, (2, 0, 1): 1.0,
        (1, 0, 2): -1.0, (0, 2, 1): -1.0, (2, 1, 0): -1.0,
    }

    # Build basis transform Phi: R^6 (group basis) -> R^6 (triv, sgn, M00, M01, M10, M11)
    Phi = np.zeros((6, 6), dtype=float)
    for i, g in enumerate(S3):
        M = rep_map[g]
        Phi[0, i] = 1.0
        Phi[1, i] = sgn_map[g]
        Phi[2, i] = M[0, 0]
        Phi[3, i] = M[0, 1]
        Phi[4, i] = M[1, 0]
        Phi[5, i] = M[1, 1]
    Phi_inv = np.linalg.inv(Phi)

    # Explicit 9 rank-1 factors in Wedderburn coordinates:
    # 1 (triv) + 1 (sgn) + 7 (Strassen 2x2 matrix multiplication)
    # Coordinates: [triv, sgn, M00, M01, M10, M11]
    U_w = np.zeros((9, 6), dtype=float)
    V_w = np.zeros((9, 6), dtype=float)
    W_w = np.zeros((9, 6), dtype=float)
    # Term 0: trivial irrep
    U_w[0, 0] = 1.0; V_w[0, 0] = 1.0; W_w[0, 0] = 1.0
    # Term 1: sign irrep
    U_w[1, 1] = 1.0; V_w[1, 1] = 1.0; W_w[1, 1] = 1.0
    # Terms 2..8: exact Strassen 7 products for C = A * B on 2x2 matrices
    # A indices: 2=a00, 3=a01, 4=a10, 5=a11
    # M1 = (a00 + a11)(b00 + b11) -> c00 += M1, c11 += M1
    U_w[2, [2, 5]] = [1, 1]; V_w[2, [2, 5]] = [1, 1]; W_w[2, [2, 5]] = [1, 1]
    # M2 = (a10 + a11) b00 -> c10 += M2, c11 -= M2
    U_w[3, [4, 5]] = [1, 1]; V_w[3, [2]] = [1]; W_w[3, [4, 5]] = [1, -1]
    # M3 = a00 (b01 - b11) -> c01 += M3, c11 += M3
    U_w[4, [2]] = [1]; V_w[4, [3, 5]] = [1, -1]; W_w[4, [3, 5]] = [1, 1]
    # M4 = a11 (b10 - b00) -> c00 += M4, c10 += M4
    U_w[5, [5]] = [1]; V_w[5, [4, 2]] = [1, -1]; W_w[5, [2, 4]] = [1, 1]
    # M5 = (a00 + a01) b11 -> c00 -= M5, c01 += M5
    U_w[6, [2, 3]] = [1, 1]; V_w[6, [5]] = [1]; W_w[6, [2, 3]] = [-1, 1]
    # M6 = (a10 - a00)(b00 + b01) -> c11 += M6
    U_w[7, [4, 2]] = [1, -1]; V_w[7, [2, 3]] = [1, 1]; W_w[7, [5]] = [1]
    # M7 = (a01 - a11)(b10 + b11) -> c00 += M7
    U_w[8, [3, 5]] = [1, -1]; V_w[8, [4, 5]] = [1, 1]; W_w[8, [2]] = [1]

    # Pull back to group basis: c = Phi_inv @ (sum_r (U_w[r] @ Phi @ a) (V_w[r] @ Phi @ b) W_w[r])
    A_grp = U_w @ Phi          # (9, 6)
    B_grp = V_w @ Phi          # (9, 6)
    C_grp = (Phi_inv @ W_w.T).T  # (9, 6)
    T_s3_recon = np.einsum("ra,rb,rc->abc", A_grp, B_grp, C_grp)
    s3_recon_err = float(np.max(np.abs(T_s3 - T_s3_recon)))

    return {
        "abelian_F2_d": f2_results,
        "nonabelian_S3": {
            "group_order": N_s3,
            "flattening_rank": flat_s3,
            "alder_strassen_lower_bound": 2 * N_s3 - 3,  # 2 * dim(A) - t = 12 - 3 = 9 (t=3 maximal ideals)
            "signed_real_rank_strassen": 9,
            "strassen_max_recon_err": s3_recon_err,
            "constructive_nonnegative_rank": nnz_s3,
            "signed_exceeds_flattening": 9 > flat_s3,
            "constructive_over_signed_ratio": nnz_s3 / 9.0,
        },
    }


# ---------------------------------------------------------------------------
# 5. General-Graph 10-Topology Tournament, Biharmonic Metrics & Domain Audit
# ---------------------------------------------------------------------------

def make_cycle_graph(n: int) -> nx.Graph:
    """Canonical cycle graph `C_n` (`m = n`, 2-edge-connected, `D = 2`)."""
    return nx.cycle_graph(n)


def make_cactus_graph(n: int) -> nx.Graph:
    """Balanced 2-edge-connected cactus (BFS tree of triangles, plus one 4-cycle when `n` is even).

    Every edge lies in exactly one simple cycle: `0` bridges (`100%` single-fault visible),
    `0%` unique localizability (every cycle of length `>= 3` splits into 2-edge cuts),
    bounded degree `<= 4`, and `O(log n)` diameter.
    """
    if n < 3:
        return nx.complete_graph(n)
    G = nx.Graph()
    G.add_nodes_from(range(n))
    if n % 2 == 1:
        root_k = 3
    else:
        root_k = 4
    for i in range(root_k):
        G.add_edge(i, (i + 1) % root_k)
    queue: list[int] = list(range(root_k))
    q_idx = 0
    nxt = root_k
    while nxt + 1 < n:
        anchor = queue[q_idx]
        q_idx += 1
        u, v = nxt, nxt + 1
        G.add_edge(anchor, u)
        G.add_edge(u, v)
        G.add_edge(v, anchor)
        queue.append(u)
        queue.append(v)
        nxt += 2
    return G


def make_torus_2d_graph(n: int) -> nx.Graph:
    """2D torus lattice `r x c` with `r * c == n` and `r, c` closest factors (`4`-regular)."""
    r = int(math.isqrt(n))
    while r > 1 and (n % r) != 0:
        r -= 1
    c = n // r
    G_grid = nx.grid_2d_graph(r, c, periodic=True)
    return nx.convert_node_labels_to_integers(G_grid, ordering="sorted")


def make_3regular_expander(n: int, seed: int = 2026) -> nx.Graph:
    """Deterministic connected 3-edge-connected 3-regular expander on even `n >= 4`."""
    if n % 2 != 0 or n < 4:
        raise ValueError("3-regular expander requires even n >= 4")
    for offset in range(100):
        G = nx.random_regular_graph(3, n, seed=seed + offset)
        if nx.is_connected(G) and nx.edge_connectivity(G) == 3:
            return G
    raise RuntimeError(f"Failed to sample 3-edge-connected 3-regular graph at n={n}")


def make_watts_strogatz_graph(n: int, k: int = 4, p: float = 0.15, seed: int = 2026) -> nx.Graph:
    """Connected Watts-Strogatz small-world graph (`m = k * n / 2`)."""
    return nx.connected_watts_strogatz_graph(n, k, p, tries=200, seed=seed)


def make_barabasi_albert_graph(n: int, m_attach: int = 2, seed: int = 2026) -> nx.Graph:
    """Barabasi-Albert scale-free graph (`m_attach = 2` guarantees 2-edge-connectivity)."""
    return nx.barabasi_albert_graph(n, m_attach, seed=seed)


def make_modular_bowtie_graph(
    n: int,
    waist_size: int | None = None,
    num_modules: int | None = None,
) -> nx.Graph:
    """Construct a reinforced Modular Bow-Tie graph on exactly `n` vertices.

    Architecture:
      - A 3-regular reinforced Mobius-ladder waist core of `w` vertices (`C_w` plus
        antipodal chords `i ~ (i + w/2) mod w`, giving `3w/2` edges and 3-edge-connected waist).
      - `k` redundant peripheral modules (`k/2` fan-in + `k/2` fan-out), each structured as a
        local cycle `C_{m_j}` attached via 2 disjoint interface edges from antipodal module
        anchors (`0` and `m_j // 2`) to 2 distinct waist vertices.
    Default scale-consistent parameterization at `n = 64` (`w=8, k=8, m_j=7`) and
    `n = 128` (`w=16, k=16, m_j=7`) yields identical edge economy `|E|/n = 1.3125`,
    constant max degree `D = 5`, and `0` bridges (`100%` single-fault detectability).
    """
    if waist_size is None:
        if n % 8 == 0 and n >= 32:
            waist_size = n // 8
            if waist_size % 2 == 1:
                waist_size += 1
        else:
            waist_size = max(4, 2 * int(round(math.sqrt(n) / 2.0)))
    if num_modules is None:
        num_modules = waist_size

    w = waist_size
    k = num_modules
    rem = n - w
    if rem < 3 * k:
        raise ValueError(f"Insufficient peripheral nodes ({rem}) for {k} cycle modules.")

    G = nx.Graph()
    G.add_nodes_from(range(n))

    # Reinforced 3-regular Mobius-ladder waist on {0, ..., w-1}
    for i in range(w):
        G.add_edge(i, (i + 1) % w)
        if w >= 4 and (w % 2 == 0):
            G.add_edge(i, (i + w // 2) % w)

    # Partition remaining nodes evenly into k peripheral cycle modules
    base_sz = rem // k
    extra = rem % k
    cur = w
    for j in range(k):
        sz = base_sz + (1 if j < extra else 0)
        mod_nodes = list(range(cur, cur + sz))
        cur += sz
        # Local 2-edge-connected cycle inside module j
        for t in range(sz):
            G.add_edge(mod_nodes[t], mod_nodes[(t + 1) % sz])
        # Two disjoint interface links into distinct waist nodes (spread evenly around waist)
        a1 = mod_nodes[0]
        a2 = mod_nodes[sz // 2]
        w1 = j % w
        w2 = (j + 1) % w
        G.add_edge(a1, w1)
        G.add_edge(a2, w2)

    return G


def make_unreinforced_bowtie_tree(k: int, m_mod: int) -> nx.Graph:
    """Exact Python counterpart of Lean `bowTieTree k m`: 2 waist hubs connected by a single
    waist bridge, with `k` fan-in + `k` fan-out star-modules of size `m_mod` (`n = 2 + 2*k*m_mod`).
    """
    G = nx.Graph()
    # 0 = inl false, 1 = inl true
    G.add_edge(0, 1)
    nxt = 2
    for side in (0, 1):
        for _ in range(k):
            root = nxt
            nxt += 1
            G.add_edge(side, root)
            for _ in range(m_mod - 1):
                leaf = nxt
                nxt += 1
                G.add_edge(root, leaf)
    return G


def make_waist_reinforced_bowtie(k: int, m_mod: int) -> nx.Graph:
    """Exact Python counterpart of Lean `bowTieReinforced k m`: adds 1 waist check node
    connected to both waist hubs (`0` and `1`), eliminating the waist bridge (`n = 3 + 2*k*m_mod`).
    """
    G = make_unreinforced_bowtie_tree(k, m_mod)
    chk = G.number_of_nodes()
    G.add_edge(chk, 0)
    G.add_edge(chk, 1)
    return G


def build_ten_topology_suite(n: int, seed: int = 2026) -> dict[str, nx.Graph]:
    """Construct all 10 canonical constraint-graph topologies plus `K_n` ceiling reference."""
    return {
        "star": make_star_tree(n),
        "path": make_path_tree(n),
        "binary_tree": make_kary_tree(n, 2),
        "cycle": make_cycle_graph(n),
        "cactus": make_cactus_graph(n),
        "torus_2d": make_torus_2d_graph(n),
        "expander_3reg": make_3regular_expander(n, seed=seed),
        "watts_strogatz": make_watts_strogatz_graph(n, k=4, p=0.15, seed=seed),
        "barabasi_albert": make_barabasi_albert_graph(n, m_attach=2, seed=seed),
        "modular_bowtie": make_modular_bowtie_graph(n),
        "complete_kn": nx.complete_graph(n),
    }


@dataclass(frozen=True)
class TopologyEleganceProfile:
    name: str
    n: int
    m: int
    edge_density: float
    beta_1: int
    D_max: int
    D_mean: float
    diameter: int
    silent_bridges: int
    bridge_fraction: float
    fault_visibility: float
    unique_localizability: float
    R_bridge_worst: int | None
    R_bridge_mean: float | None
    mean_l1_harmonic_shift: float
    max_l1_harmonic_shift: float
    harmonic_R_times_D: float
    harmonic_mean_times_D: float
    algebraic_connectivity: float
    mean_edge_effective_resistance: float
    mean_allpairs_effective_resistance: float
    mean_edge_biharmonic_blast: float
    max_edge_biharmonic_blast: float
    mean_biharmonic_l1_response: float
    mean_edge_residual_energy: float

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


def _exact_fast_bridge_and_2cut_counts(G: nx.Graph) -> tuple[int, int, int, int | None, float | None]:
    """Exact O(n+m) / O(m(n+m)) bridge, unique-localizability, and discrete bridge-repair counts.

    Uses `nx.bridges` (Tarjan) plus exact 3-edge-connectivity check and single-deletion bridge
    sweep so dense graphs like `K_128` (`m = 8,128`) run in milliseconds while remaining 100% exact.
    Returns `(n_bridges, n_visible, n_unique_loc, R_bridge_worst, R_bridge_mean)` with nullable
    conditional costs (`None`) when `n_bridges == 0` (R25).
    """
    m = G.number_of_edges()
    n = G.number_of_nodes()
    if m == 0:
        return (0, 0, 0, None, None)

    bridges_set = {tuple(sorted((u, v))) for u, v in nx.bridges(G)}
    n_bridges = len(bridges_set)
    n_visible = m - n_bridges

    # Exact discrete bridge repair costs for all bridges
    bridge_repairs: list[int] = []
    if n_bridges > 0:
        comp_sz = {}
        for comp in nx.connected_components(G):
            sz = len(comp)
            for v in comp:
                comp_sz[v] = sz
        G_work = G.copy()
        for u, v in bridges_set:
            G_work.remove_edge(u, v)
            s_u = len(nx.node_connected_component(G_work, u))
            bridge_repairs.append(min(s_u, comp_sz[u] - s_u))
            G_work.add_edge(u, v)
    R_br_worst: int | None = max(bridge_repairs) if bridge_repairs else None
    R_br_mean: float | None = float(np.mean(bridge_repairs)) if bridge_repairs else None

    # Fast exact check: if every vertex has degree >= 3 and graph is 3-edge-connected,
    # zero 2-edge cuts exist so every visible edge is uniquely localizable!
    if n_bridges == 0 and n >= 4:
        min_deg = min(dict(G.degree()).values())
        if min_deg >= 3:
            # Check if entire graph is a single 3-edge-connected component
            if len(list(nx.k_edge_components(G, k=3))) == 1 and G.number_of_edges() >= 3 * n // 2:
                # For simple graphs, a single 3-edge-connected component has zero 2-edge cuts!
                return (0, m, m, None, None)

    # Exact 2-edge-cut sweep over visible edges via O(n + m) Tarjan bridges on G \ {e}
    visible_edges = [tuple(sorted((u, v))) for u, v in G.edges() if tuple(sorted((u, v))) not in bridges_set]
    in_2cut: set[tuple[Any, Any]] = set()
    G_work = G.copy()
    for e in visible_edges:
        if e in in_2cut:
            continue
        u, v = e
        G_work.remove_edge(u, v)
        new_brs = {tuple(sorted((a, b))) for a, b in nx.bridges(G_work)} - bridges_set
        G_work.add_edge(u, v)
        if new_brs:
            in_2cut.add(e)
            in_2cut.update(new_brs)

    n_unique = n_visible - len(in_2cut)
    return (n_bridges, n_visible, n_unique, R_br_worst, R_br_mean)


def topology_elegance_metrics(G: nx.Graph, name: str = "") -> TopologyEleganceProfile:
    """Compute full Economy-Detectability-Repairability + Spectral/Biharmonic profile."""
    nodes = list(G.nodes())
    n = len(nodes)
    idx = {v: i for i, v in enumerate(nodes)}
    edges = list(G.edges())
    m = len(edges)
    c0 = nx.number_connected_components(G)
    beta_1 = m - n + c0
    degrees = [int(G.degree(v)) for v in nodes] if n > 0 else [0]
    D_max = max(degrees) if degrees else 0
    D_mean = float(np.mean(degrees)) if degrees else 0.0
    diam = int(nx.diameter(G)) if (n > 0 and c0 == 1) else -1

    n_bridges, n_visible, n_unique, R_br_worst, R_br_mean = _exact_fast_bridge_and_2cut_counts(G)

    L = nx.laplacian_matrix(G, nodelist=nodes).toarray().astype(float)
    evals, evecs = np.linalg.eigh(L)
    # Spectral pseudoinverse L^+ and biharmonic Green's operator (L^+)^2
    tol = 1e-10
    inv_evals = np.where(evals > tol, 1.0 / np.where(evals > tol, evals, 1.0), 0.0)
    L_pinv = (evecs * inv_evals) @ evecs.T
    L_pinv2 = (evecs * (inv_evals ** 2)) @ evecs.T

    lam2 = float(evals[1]) if n >= 2 else 0.0
    # Normalized Kirchhoff all-pairs mean effective resistance: (2 / (n - 1)) * Tr(L^+)
    tr_lpinv = float(np.sum(inv_evals))
    allpairs_reff = (2.0 / (n - 1)) * tr_lpinv if n >= 2 else 0.0

    # Vectorized computation across all edges (handles K_128 with 8,128 edges in milliseconds!)
    if m > 0:
        u_arr = np.array([idx[u] for u, _ in edges], dtype=int)
        v_arr = np.array([idx[v] for _, v in edges], dtype=int)
        shifts = L_pinv[:, u_arr] - L_pinv[:, v_arr]  # shape (n, m)
        meds = np.median(shifts, axis=0, keepdims=True)
        l1_vals = np.sum(np.abs(shifts - meds), axis=0)
        biharm_l2s = np.linalg.norm(shifts, ord=2, axis=0)
        edge_reffs = shifts[u_arr, np.arange(m)] - shifts[v_arr, np.arange(m)]
        resid_energies = np.maximum(0.0, 0.5 * (1.0 - edge_reffs))

        bvecs = L_pinv2[:, u_arr] - L_pinv2[:, v_arr]
        bmeds = np.median(bvecs, axis=0, keepdims=True)
        biharm_l1s = np.sum(np.abs(bvecs - bmeds), axis=0)

        mean_l1 = float(np.mean(l1_vals))
        max_l1 = float(np.max(l1_vals))
        mean_reff = float(np.mean(edge_reffs))
        mean_b_l2 = float(np.mean(biharm_l2s))
        max_b_l2 = float(np.max(biharm_l2s))
        mean_b_l1 = float(np.mean(biharm_l1s))
        mean_resid = float(np.mean(resid_energies))
    else:
        mean_l1 = max_l1 = mean_reff = mean_b_l2 = max_b_l2 = mean_b_l1 = mean_resid = 0.0

    return TopologyEleganceProfile(
        name=name,
        n=n,
        m=m,
        edge_density=float(m / n) if n > 0 else 0.0,
        beta_1=beta_1,
        D_max=D_max,
        D_mean=D_mean,
        diameter=diam,
        silent_bridges=n_bridges,
        bridge_fraction=float(n_bridges / m) if m > 0 else 0.0,
        fault_visibility=float(n_visible / m) if m > 0 else 0.0,
        unique_localizability=float(n_unique / m) if m > 0 else 0.0,
        R_bridge_worst=R_br_worst,
        R_bridge_mean=R_br_mean,
        mean_l1_harmonic_shift=mean_l1,
        max_l1_harmonic_shift=max_l1,
        harmonic_R_times_D=max_l1 * D_max,
        harmonic_mean_times_D=mean_l1 * D_max,
        algebraic_connectivity=lam2,
        mean_edge_effective_resistance=mean_reff,
        mean_allpairs_effective_resistance=allpairs_reff,
        mean_edge_biharmonic_blast=mean_b_l2,
        max_edge_biharmonic_blast=max_b_l2,
        mean_biharmonic_l1_response=mean_b_l1,
        mean_edge_residual_energy=mean_resid,
    )


def pareto_frontier_nd(
    items: Sequence[dict[str, Any]],
    objectives: Sequence[tuple[str, str]],
    id_key: str = "name",
    tol: float = 1e-12,
) -> dict[str, Any]:
    """Compute exact multi-objective Pareto frontier and dominance witnesses.

    `objectives`: list of `(field_name, 'min' | 'max')`.
    Returns `frontier_ids`, `dominated_by` mapping, and counts.
    """
    def _dom(a: dict[str, Any], b: dict[str, Any]) -> bool:
        better_eq = True
        strictly_better = False
        for key, sense in objectives:
            va, vb = float(a[key]), float(b[key])
            if sense == "min":
                if va > vb + tol:
                    better_eq = False
                    break
                if va < vb - tol:
                    strictly_better = True
            elif sense == "max":
                if va < vb - tol:
                    better_eq = False
                    break
                if va > vb + tol:
                    strictly_better = True
            else:
                raise ValueError(f"Unknown sense: {sense}")
        return better_eq and strictly_better

    frontier_ids: list[str] = []
    dominated_by: dict[str, list[str]] = {}
    for b in items:
        bid = str(b[id_key])
        doms = [str(a[id_key]) for a in items if str(a[id_key]) != bid and _dom(a, b)]
        if not doms:
            frontier_ids.append(bid)
        else:
            dominated_by[bid] = doms
    return {
        "objectives": list(objectives),
        "frontier_ids": frontier_ids,
        "frontier_count": len(frontier_ids),
        "total_candidates": len(items),
        "dominated_by": dominated_by,
    }


def _gini_coefficient(values: np.ndarray) -> float:
    arr = np.asarray(values, dtype=float)
    arr = arr[arr >= 0]
    if arr.size == 0 or float(np.sum(arr)) <= 0.0:
        return 0.0
    arr = np.sort(arr)
    n = arr.size
    cum = np.cumsum(arr)
    return float((n + 1 - 2.0 * np.sum(cum) / cum[-1]) / n)


def audit_directed_domain_backbone(
    G_dir: nx.DiGraph,
    domain_name: str,
    compute_spectral_max_n: int = 1200,
) -> dict[str, Any]:
    """Audit a directed DAG domain (e.g. a `mathlib4` area) for bridge blindness,
    cyclomatic redundancy, repair load `R * D`, and bow-tie core-waist concentration.

    Edge convention in `G_dir`: `u -> v` means module `u` imports dependency `v`
    (so `v` is an upstream ancestor/prerequisite of `u`, and `u` is a downstream dependent of `v`).
    """
    nodes = sorted(G_dir.nodes())
    n = len(nodes)
    node_to_id = {u: i for i, u in enumerate(nodes)}

    G_undir = nx.Graph()
    G_undir.add_nodes_from(nodes)
    for u, v in G_dir.edges():
        if u != v:
            G_undir.add_edge(u, v)

    m = G_undir.number_of_edges()
    comps = list(nx.connected_components(G_undir))
    c0 = len(comps)
    lcc_nodes = max(comps, key=len) if comps else set()
    lcc_n = len(lcc_nodes)
    beta_1 = m - n + c0

    degrees = [int(G_undir.degree(u)) for u in nodes] if n > 0 else [0]
    D_max = max(degrees) if degrees else 0
    D_mean = float(np.mean(degrees)) if degrees else 0.0

    # Exact bridge detection in O(n + m) via Tarjan
    bridges = {tuple(sorted((u, v))) for u, v in nx.bridges(G_undir)}
    n_bridges = len(bridges)
    bridge_frac = float(n_bridges / m) if m > 0 else 0.0
    fault_vis = 1.0 - bridge_frac if m > 0 else 0.0

    # Exact 2-edge-connected components (largest 2EC core)
    two_ec_comps = list(nx.k_edge_components(G_undir, k=2))
    largest_2ec = max((len(c) for c in two_ec_comps), default=0)
    nontrivial_2ec_nodes = sum(len(c) for c in two_ec_comps if len(c) >= 3)

    # Exact discrete bridge repair radius R_bridge across all bridge edges via block-cut / DFS
    # For each bridge edge, compute smaller component size inside its connected component
    comp_size_map: dict[Hashable, int] = {}
    for comp in comps:
        sz = len(comp)
        for v in comp:
            comp_size_map[v] = sz

    # Fast exact O(n + m) bridge subtree sizes using the bridge-block tree!
    # Contract every 2-edge-connected component into a single supernode with weight = |comp|.
    node_to_block: dict[Hashable, int] = {}
    block_weights: list[int] = []
    for b_idx, comp in enumerate(two_ec_comps):
        block_weights.append(len(comp))
        for v in comp:
            node_to_block[v] = b_idx
    B_tree = nx.Graph()
    for b_idx in range(len(block_weights)):
        B_tree.add_node(b_idx)
    for u, v in bridges:
        bu, bv = node_to_block[u], node_to_block[v]
        if bu != bv:
            B_tree.add_edge(bu, bv)

    bridge_repairs: list[int] = []
    visited_blocks: set[int] = set()
    for b_root in range(len(block_weights)):
        if b_root in visited_blocks:
            continue
        # DFS over this tree component of the bridge-block forest
        parent_b: dict[int, int | None] = {b_root: None}
        order_b: list[int] = [b_root]
        stack_b = [b_root]
        visited_blocks.add(b_root)
        while stack_b:
            cur = stack_b.pop()
            for nb in B_tree.neighbors(cur):
                if nb not in parent_b:
                    parent_b[nb] = cur
                    visited_blocks.add(nb)
                    order_b.append(nb)
                    stack_b.append(nb)
        sub_w = {b: block_weights[b] for b in order_b}
        tot_w = sum(block_weights[b] for b in order_b)
        for b in reversed(order_b):
            pb = parent_b[b]
            if pb is not None:
                sw = sub_w[b]
                bridge_repairs.append(min(sw, tot_w - sw))
                sub_w[pb] += sw

    R_bridge_worst: int | None = max(bridge_repairs) if bridge_repairs else None
    R_bridge_mean: float | None = float(np.mean(bridge_repairs)) if bridge_repairs else None
    R_times_D: int | None = (R_bridge_worst * D_max) if R_bridge_worst is not None else None

    # Exact DAG Bow-Tie Core-Waist Decomposition (using bitmasks on topological order)
    # Remember: u -> v means u imports v (v is prerequisite/ancestor, u is dependent/descendant)
    deps_of = [set() for _ in range(n)]
    imps_of = [set() for _ in range(n)]
    for u, v in G_dir.edges():
        if u != v and u in node_to_id and v in node_to_id:
            iu, iv = node_to_id[u], node_to_id[v]
            deps_of[iu].add(iv)
            imps_of[iv].add(iu)

    # Topological sort from dependencies (leaves with no internal deps) upward
    outdeg = [len(deps_of[i]) for i in range(n)]
    q_up = [i for i in range(n) if outdeg[i] == 0]
    topo_up: list[int] = []
    qi = 0
    while qi < len(q_up):
        cur = q_up[qi]
        qi += 1
        topo_up.append(cur)
        for imp in imps_of[cur]:
            outdeg[imp] -= 1
            if outdeg[imp] == 0:
                q_up.append(imp)

    # Transitive upstream dependencies (ancestors) and transitive downstream importers (descendants)
    anc_mask = [0] * n
    for u in topo_up:
        m_u = 0
        for dep in deps_of[u]:
            m_u |= anc_mask[dep] | (1 << dep)
        anc_mask[u] = m_u

    desc_mask = [0] * n
    for u in reversed(topo_up):
        m_u = 0
        for imp in imps_of[u]:
            m_u |= desc_mask[imp] | (1 << imp)
        desc_mask[u] = m_u

    anc_cnt = np.array([x.bit_count() for x in anc_mask], dtype=int)
    desc_cnt = np.array([x.bit_count() for x in desc_mask], dtype=int)
    throughput = anc_cnt.astype(float) * desc_cnt.astype(float)

    # Classify bow-tie roles inside domain
    n_isolated = int(np.sum((anc_cnt == 0) & (desc_cnt == 0)))
    n_roots_in = int(np.sum((anc_cnt == 0) & (desc_cnt > 0)))
    n_leaves_out = int(np.sum((anc_cnt > 0) & (desc_cnt == 0)))
    n_mediators_waist = int(np.sum((anc_cnt > 0) & (desc_cnt > 0)))

    total_tp = float(np.sum(throughput))
    top10_k = max(1, int(math.ceil(0.10 * n)))
    order_tp = np.argsort(-throughput)
    top10_idx = set(int(i) for i in order_tp[:top10_k] if throughput[i] > 0)
    top10_share = float(np.sum(throughput[list(top10_idx)]) / total_tp) if (total_tp > 0 and top10_idx) else 0.0
    tp_gini = _gini_coefficient(throughput)

    # Direct Waist Protection Audit: compare bridge fraction of edges touching top-10% waist
    # mediators vs peripheral edges (not touching top-10% waist)
    waist_edges = 0
    waist_bridges = 0
    periph_edges = 0
    periph_bridges = 0
    for u, v in G_undir.edges():
        iu, iv = node_to_id[u], node_to_id[v]
        is_br = tuple(sorted((u, v))) in bridges
        if (iu in top10_idx) or (iv in top10_idx):
            waist_edges += 1
            if is_br:
                waist_bridges += 1
        else:
            periph_edges += 1
            if is_br:
                periph_bridges += 1

    waist_bridge_frac = float(waist_bridges / waist_edges) if waist_edges > 0 else 0.0
    periph_bridge_frac = float(periph_bridges / periph_edges) if periph_edges > 0 else 0.0

    # Spectral & harmonic blast metrics on domain LCC (when size permits exact dense eigensolve)
    lcc_lam2 = None
    lcc_mean_l1 = None
    lcc_max_l1 = None
    lcc_allpairs_reff = None
    lcc_mean_biharm = None
    if 2 <= lcc_n <= compute_spectral_max_n:
        G_lcc = G_undir.subgraph(lcc_nodes).copy()
        lcc_list = sorted(G_lcc.nodes())
        lcc_idx = {u: i for i, u in enumerate(lcc_list)}
        L = nx.laplacian_matrix(G_lcc, nodelist=lcc_list).toarray().astype(float)
        evals, evecs = np.linalg.eigh(L)
        tol = 1e-10
        inv_ev = np.where(evals > tol, 1.0 / np.where(evals > tol, evals, 1.0), 0.0)
        L_pinv = (evecs * inv_ev) @ evecs.T
        lcc_lam2 = float(evals[1])
        lcc_allpairs_reff = float((2.0 / (lcc_n - 1)) * np.sum(inv_ev))
        l1s = []
        b2s = []
        for u, v in G_lcc.edges():
            sh = L_pinv[:, lcc_idx[u]] - L_pinv[:, lcc_idx[v]]
            l1s.append(float(np.sum(np.abs(sh - np.median(sh)))))
            b2s.append(float(np.linalg.norm(sh, ord=2)))
        lcc_mean_l1 = float(np.mean(l1s)) if l1s else 0.0
        lcc_max_l1 = float(np.max(l1s)) if l1s else 0.0
        lcc_mean_biharm = float(np.mean(b2s)) if b2s else 0.0

    top_waist_modules = [
        {
            "module": str(nodes[int(i)]),
            "trans_ancestors": int(anc_cnt[int(i)]),
            "trans_descendants": int(desc_cnt[int(i)]),
            "throughput": float(throughput[int(i)]),
            "degree": int(G_undir.degree(nodes[int(i)])),
        }
        for i in order_tp[:5]
        if throughput[int(i)] > 0
    ]

    return {
        "domain": domain_name,
        "n": n,
        "m": m,
        "edge_density": float(m / n) if n > 0 else 0.0,
        "num_components": c0,
        "lcc_size": lcc_n,
        "lcc_fraction": float(lcc_n / n) if n > 0 else 0.0,
        "beta_1": beta_1,
        "cyclomatic_redundancy_beta1_over_m": float(beta_1 / m) if m > 0 else 0.0,
        "D_max": D_max,
        "D_mean": D_mean,
        "silent_bridges": n_bridges,
        "bridge_fraction": bridge_frac,
        "fault_visibility": fault_vis,
        "largest_2ec_core_nodes": largest_2ec,
        "largest_2ec_core_fraction": float(largest_2ec / n) if n > 0 else 0.0,
        "nontrivial_2ec_nodes_fraction": float(nontrivial_2ec_nodes / n) if n > 0 else 0.0,
        "R_bridge_worst": R_bridge_worst,
        "R_bridge_mean": R_bridge_mean,
        "R_bridge_times_D": R_times_D,
        "bowtie_roles": {
            "roots_in": n_roots_in,
            "mediators_waist": n_mediators_waist,
            "leaves_out": n_leaves_out,
            "isolated": n_isolated,
        },
        "top10_waist_throughput_share": top10_share,
        "waist_throughput_gini": tp_gini,
        "waist_edges": waist_edges,
        "waist_bridges": waist_bridges,
        "waist_bridge_fraction": waist_bridge_frac,
        "peripheral_edges": periph_edges,
        "peripheral_bridges": periph_bridges,
        "peripheral_bridge_fraction": periph_bridge_frac,
        "waist_vs_peripheral_bridge_ratio": (
            float(periph_bridge_frac / waist_bridge_frac) if waist_bridge_frac > 1e-12 else float("inf")
        ),
        "lcc_algebraic_connectivity": lcc_lam2,
        "lcc_mean_l1_harmonic_shift": lcc_mean_l1,
        "lcc_max_l1_harmonic_shift": lcc_max_l1,
        "lcc_allpairs_effective_resistance": lcc_allpairs_reff,
        "lcc_mean_biharmonic_blast": lcc_mean_biharm,
        "top5_waist_modules": top_waist_modules,
    }


def parse_lean_header_imports(text: str) -> list[str]:
    """Parse genuine Lean 4 header `import Mathlib.*` statements, stripping nested `/- ... -/`
    and `--` line comments so commented-out imports never inject spurious cycles (P10-2).
    """
    imports: list[str] = []
    block_depth = 0
    for raw_line in text.splitlines():
        out_chars: list[str] = []
        i = 0
        n = len(raw_line)
        while i < n:
            if block_depth == 0 and i + 1 < n and raw_line[i] == "-" and raw_line[i + 1] == "-":
                break
            if i + 1 < n and raw_line[i] == "/" and raw_line[i + 1] == "-":
                block_depth += 1
                i += 2
                continue
            if block_depth > 0 and i + 1 < n and raw_line[i] == "-" and raw_line[i + 1] == "/":
                block_depth -= 1
                i += 2
                continue
            if block_depth == 0:
                out_chars.append(raw_line[i])
            i += 1
        clean = "".join(out_chars).strip()
        if not clean:
            continue
        if clean.startswith("import "):
            parts = clean.split()
            if len(parts) >= 2 and parts[1].startswith("Mathlib."):
                imports.append(parts[1])
        else:
            break
    return imports


def audit_directed_domain_degree_preserving_null(
    G_dir: nx.DiGraph,
    domain_name: str,
    *,
    n_rewirings: int = 30,
    swap_multiplier: int = 10,
    seed: int = 202610,
) -> dict[str, Any]:
    """Execute the degree-preserving topological DAG configuration-model rewiring null (P10-1).

    Tests whether the observed bow-tie waist protection (`waist_bridge_fraction < peripheral_bridge_fraction`)
    survives when edges are randomly rewired preserving every node's exact in-degree, out-degree,
    and topological ordering (Harness Test 5: null that keeps the nuisance fixed).
    Also computes:
      - One-line plain top-10%-degree baseline (`top_degree_10pct`);
      - Random 10%-node selection baseline (`random_10pct_waist`, Harness Test 4);
      - Pendant-edge share of all bridges and non-pendant bridge fractions;
      - Waist vs. non-waist mean undirected degree ratio.
    """
    nodes = sorted(G_dir.nodes())
    n = len(nodes)
    idx_of = {u: i for i, u in enumerate(nodes)}
    deps = [[idx_of[v] for v in G_dir.successors(u) if v in idx_of and v != u] for u in nodes]

    def _compute_throughput_and_topo(dep_lists: list[list[int]]) -> tuple[np.ndarray, list[int]]:
        imps: list[list[int]] = [[] for _ in range(n)]
        for u in range(n):
            for v in dep_lists[u]:
                imps[v].append(u)
        outdeg = [len(x) for x in dep_lists]
        q = [i for i in range(n) if outdeg[i] == 0]
        k_q = 0
        while k_q < len(q):
            cur = q[k_q]
            k_q += 1
            for parent in imps[cur]:
                outdeg[parent] -= 1
                if outdeg[parent] == 0:
                    q.append(parent)
        if len(q) != n:
            raise ValueError(f"Domain graph {domain_name} is not a DAG (toposort {len(q)}/{n})")
        anc = [0] * n
        for u in q:
            mask = 0
            for d in dep_lists[u]:
                mask |= anc[d] | (1 << d)
            anc[u] = mask
        desc = [0] * n
        for u in reversed(q):
            mask = 0
            for p in imps[u]:
                mask |= desc[p] | (1 << p)
            desc[u] = mask
        tp = np.array([anc[i].bit_count() * desc[i].bit_count() for i in range(n)], dtype=float)
        return tp, q

    def _bridge_fractions(
        dep_lists: list[list[int]], waist_set: set[int]
    ) -> tuple[float, float, nx.Graph, set[frozenset[int]], tuple[int, int, int, int]]:
        G_u = nx.Graph()
        G_u.add_nodes_from(range(n))
        G_u.add_edges_from((u, v) for u in range(n) for v in dep_lists[u])
        brs = {frozenset(e) for e in nx.bridges(G_u)}
        w_e = w_b = p_e = p_b = 0
        for u, v in G_u.edges():
            is_b = frozenset((u, v)) in brs
            if (u in waist_set) or (v in waist_set):
                w_e += 1
                w_b += int(is_b)
            else:
                p_e += 1
                p_b += int(is_b)
        w_f = float(w_b / w_e) if w_e > 0 else float("nan")
        p_f = float(p_b / p_e) if p_e > 0 else float("nan")
        return w_f, p_f, G_u, brs, (w_b, w_e, p_b, p_e)

    # ONE unified exact-rational bridge-ratio statistic & tie convention applied identically
    # to both observed and null samples (guarding zero denominator identically on both sides!).
    RATIO_REG_EPS_Q = Fraction(1, 10**12)

    def _unified_bridge_ratio_q(counts: tuple[int, int, int, int]) -> Fraction | None:
        w_b, w_e, p_b, p_e = counts
        if w_e <= 0 or p_e <= 0:
            return None
        w_q = Fraction(w_b, w_e)
        p_q = Fraction(p_b, p_e)
        if w_q == 0 and p_q == 0:
            return Fraction(0)
        denom_q = w_q if w_q >= RATIO_REG_EPS_Q else RATIO_REG_EPS_Q
        return p_q / denom_q

    def _unified_bridge_diff_q(counts: tuple[int, int, int, int]) -> Fraction | None:
        w_b, w_e, p_b, p_e = counts
        if w_e <= 0 or p_e <= 0:
            return None
        return Fraction(p_b, p_e) - Fraction(w_b, w_e)

    tp_obs, topo_order = _compute_throughput_and_topo(deps)
    k_waist = max(1, math.ceil(0.10 * n))
    S_obs = {int(i) for i in np.argsort(-tp_obs, kind="stable")[:k_waist] if tp_obs[int(i)] > 0}
    w_obs, p_obs, G_obs, br_obs, obs_counts = _bridge_fractions(deps, S_obs)
    obs_ratio_q = _unified_bridge_ratio_q(obs_counts)
    obs_diff_q = _unified_bridge_diff_q(obs_counts)
    obs_ratio = float(obs_ratio_q) if obs_ratio_q is not None else float("nan")
    obs_diff = float(obs_diff_q) if obs_diff_q is not None else float("nan")

    deg_arr = np.array([G_obs.degree(i) for i in range(n)], dtype=float)
    # One-line plain top-degree baseline
    S_deg = {int(i) for i in np.argsort(-deg_arr, kind="stable")[:k_waist]}
    w_deg, p_deg, _, _, _ = _bridge_fractions(deps, S_deg)

    # Random 10% waist baseline (mean over 20 random draws)
    rng = np.random.default_rng(seed)
    rnd_ws, rnd_ps = [], []
    for _ in range(20):
        S_rnd = set(int(x) for x in rng.choice(n, size=k_waist, replace=False))
        wr, pr, _, _, _ = _bridge_fractions(deps, S_rnd)
        if not math.isnan(wr) and not math.isnan(pr):
            rnd_ws.append(wr)
            rnd_ps.append(pr)

    # Pendant-edge bridge diagnostics & non-pendant breakdown
    n_bridges_total = len(br_obs)
    pendant_bridges = sum(1 for e in br_obs if min(deg_arr[x] for x in e) == 1)
    pendant_share = float(pendant_bridges / n_bridges_total) if n_bridges_total > 0 else 0.0
    np_w_e = np_w_b = np_p_e = np_p_b = 0
    for u, v in G_obs.edges():
        if min(deg_arr[u], deg_arr[v]) == 1:
            continue
        is_b = frozenset((u, v)) in br_obs
        if (u in S_obs) or (v in S_obs):
            np_w_e += 1
            np_w_b += int(is_b)
        else:
            np_p_e += 1
            np_p_b += int(is_b)

    waist_idx = sorted(S_obs)
    other_idx = [i for i in range(n) if i not in S_obs]
    mean_deg_waist = float(np.mean(deg_arr[waist_idx])) if waist_idx else 0.0
    mean_deg_other = float(np.mean(deg_arr[other_idx])) if other_idx else 0.0
    deg_ratio = float(mean_deg_waist / max(mean_deg_other, 1e-12))

    # Degree-preserving topological DAG rewiring null
    pos = {u: i for i, u in enumerate(topo_order)}
    base_edges = [(u, v) for u in range(n) for v in deps[u]]
    base_edges_set = set(base_edges)
    m_dir = len(base_edges)

    obs_np_w_f = float(np_w_b / np_w_e) if np_w_e > 0 else None
    obs_np_p_f = float(np_p_b / np_p_e) if np_p_e > 0 else None
    obs_np_w_lt_p = (
        bool(obs_np_w_f < obs_np_p_f)
        if (obs_np_w_f is not None and obs_np_p_f is not None)
        else None
    )

    null_ws: list[float] = []
    null_ps: list[float] = []
    null_ratios_q: list[Fraction] = []
    null_ratios: list[float] = []
    null_diffs_q: list[Fraction] = []
    null_diffs: list[float] = []
    w_lt_p_count = 0
    null_np_valid = 0
    null_np_w_lt_p_count = 0
    accepted_swaps_list: list[int] = []
    edge_overlap_list: list[float] = []
    mediator_sizes_list: list[int] = []
    mediator_jaccard_list: list[float] = []
    proposed_swaps = swap_multiplier * m_dir if m_dir >= 2 else 0
    for _ in range(n_rewirings):
        E = list(base_edges)
        S_e = set(E)
        accepted = 0
        if m_dir >= 2:
            n_swaps = swap_multiplier * m_dir
            idx_a = rng.integers(0, m_dir, size=n_swaps)
            idx_b = rng.integers(0, m_dir, size=n_swaps)
            for i_e, j_e in zip(idx_a, idx_b):
                a, b = E[int(i_e)]
                c, d = E[int(j_e)]
                if a == c or b == d or a == d or c == b:
                    continue
                if pos[a] > pos[d] and pos[c] > pos[b] and (a, d) not in S_e and (c, b) not in S_e:
                    S_e.remove((a, b))
                    S_e.remove((c, d))
                    E[int(i_e)] = (a, d)
                    E[int(j_e)] = (c, b)
                    S_e.add((a, d))
                    S_e.add((c, b))
                    accepted += 1
        accepted_swaps_list.append(accepted)
        edge_overlap_list.append(float(len(S_e & base_edges_set) / max(1, m_dir)))
        rewired_deps: list[list[int]] = [[] for _ in range(n)]
        for u, v in E:
            rewired_deps[u].append(v)
        tp_n, _ = _compute_throughput_and_topo(rewired_deps)
        S_n = {int(i) for i in np.argsort(-tp_n, kind="stable")[:k_waist] if tp_n[int(i)] > 0}
        mediator_sizes_list.append(len(S_n))
        u_med = len(S_n | S_obs)
        mediator_jaccard_list.append(float(len(S_n & S_obs) / u_med) if u_med > 0 else 1.0)
        wn, pn, G_n, br_n, n_counts = _bridge_fractions(rewired_deps, S_n)
        r_n_q = _unified_bridge_ratio_q(n_counts)
        d_n_q = _unified_bridge_diff_q(n_counts)
        if r_n_q is not None and d_n_q is not None:
            null_ws.append(wn)
            null_ps.append(pn)
            null_ratios_q.append(r_n_q)
            null_ratios.append(float(r_n_q))
            null_diffs_q.append(d_n_q)
            null_diffs.append(float(d_n_q))
            if Fraction(n_counts[0], n_counts[1]) < Fraction(n_counts[2], n_counts[3]):
                w_lt_p_count += 1
        # Non-pendant contrast inside this rewiring (ChatGPT P10 review)
        deg_n = np.array([G_n.degree(i) for i in range(n)], dtype=int)
        n_np_we = n_np_wb = n_np_pe = n_np_pb = 0
        for u_e, v_e in G_n.edges():
            if min(deg_n[u_e], deg_n[v_e]) == 1:
                continue
            is_b = frozenset((u_e, v_e)) in br_n
            if (u_e in S_n) or (v_e in S_n):
                n_np_we += 1
                n_np_wb += int(is_b)
            else:
                n_np_pe += 1
                n_np_pb += int(is_b)
        if n_np_we > 0 and n_np_pe > 0:
            null_np_valid += 1
            if Fraction(n_np_wb, n_np_we) < Fraction(n_np_pb, n_np_pe):
                null_np_w_lt_p_count += 1

    null_n = len(null_ws)
    null_frac_w_lt_p = float(w_lt_p_count / max(1, null_n))
    null_med_ratio = float(np.median(null_ratios)) if null_ratios else float("nan")
    null_med_diff = float(np.median(null_diffs)) if null_diffs else float("nan")

    # Exact-rational >= tail probability with unified tie convention (identical samples ALWAYS yield p = 1.0)
    if obs_ratio_q is not None and null_ratios_q:
        exceed_cnt = sum(1 for r_q in null_ratios_q if r_q >= obs_ratio_q)
        emp_p_ratio = float((1 + exceed_cnt) / (len(null_ratios_q) + 1))
    else:
        emp_p_ratio = float("nan")

    if obs_diff_q is not None and null_diffs_q:
        exceed_diff_cnt = sum(1 for d_q in null_diffs_q if d_q >= obs_diff_q)
        emp_p_diff = float((1 + exceed_diff_cnt) / (len(null_diffs_q) + 1))
    else:
        emp_p_diff = float("nan")

    if obs_ratio_q is not None and null_ratios_q:
        sorted_rq = sorted(null_ratios_q)
        mid_i = len(sorted_rq) // 2
        med_rq = (
            sorted_rq[mid_i]
            if (len(sorted_rq) % 2 == 1)
            else (sorted_rq[mid_i - 1] + sorted_rq[mid_i]) / 2
        )
        if obs_ratio_q == med_rq:
            excess_ratio = 1.0
        else:
            excess_ratio = float(obs_ratio_q / max(med_rq, RATIO_REG_EPS_Q))
    else:
        excess_ratio = float("nan")

    return {
        "domain": domain_name,
        "n": n,
        "m": m_dir,
        "n_rewirings": null_n,
        "obs_waist_bridge_fraction": w_obs,
        "obs_peripheral_bridge_fraction": p_obs,
        "obs_p_over_w_ratio": obs_ratio,
        "obs_p_minus_w_diff": obs_diff,
        "obs_w_lt_p": bool(w_obs < p_obs),
        "ratio_regularization_eps": float(RATIO_REG_EPS_Q),
        "null_frac_w_lt_p": null_frac_w_lt_p,
        "null_mean_waist_bridge_fraction": float(np.mean(null_ws)) if null_ws else None,
        "null_std_waist_bridge_fraction": float(np.std(null_ws)) if null_ws else None,
        "null_mean_peripheral_bridge_fraction": float(np.mean(null_ps)) if null_ps else None,
        "null_std_peripheral_bridge_fraction": float(np.std(null_ps)) if null_ps else None,
        "null_median_p_over_w_ratio": null_med_ratio,
        "null_mean_p_over_w_ratio": float(np.mean(null_ratios)) if null_ratios else None,
        "null_median_p_minus_w_diff": null_med_diff,
        "excess_ratio_obs_over_null_median": excess_ratio,
        "empirical_p_value_ratio_ge_obs": emp_p_ratio,
        "empirical_p_value_diff_ge_obs": emp_p_diff,
        "top_degree_10pct_waist_bridge_fraction": w_deg,
        "top_degree_10pct_peripheral_bridge_fraction": p_deg,
        "top_degree_10pct_w_lt_p": bool(w_deg < p_deg),
        "random_10pct_mean_waist_bridge_fraction": float(np.mean(rnd_ws)) if rnd_ws else None,
        "random_10pct_mean_peripheral_bridge_fraction": float(np.mean(rnd_ps)) if rnd_ps else None,
        "pendant_share_of_bridges": pendant_share,
        "non_pendant_waist_bridges": np_w_b,
        "non_pendant_waist_edges": np_w_e,
        "non_pendant_peripheral_bridges": np_p_b,
        "non_pendant_peripheral_edges": np_p_e,
        "obs_non_pendant_waist_bridge_fraction": obs_np_w_f,
        "obs_non_pendant_peripheral_bridge_fraction": obs_np_p_f,
        "obs_non_pendant_w_lt_p": obs_np_w_lt_p,
        "null_non_pendant_valid_rewirings": null_np_valid,
        "null_non_pendant_frac_w_lt_p": (
            float(null_np_w_lt_p_count / null_np_valid) if null_np_valid > 0 else None
        ),
        "null_proposed_swaps_per_rewiring": proposed_swaps,
        "null_mean_accepted_swaps": float(np.mean(accepted_swaps_list)) if accepted_swaps_list else 0.0,
        "null_accepted_swap_rate": (
            float(np.mean(accepted_swaps_list) / proposed_swaps) if proposed_swaps > 0 else 0.0
        ),
        "null_mean_edge_overlap_fraction": (
            float(np.mean(edge_overlap_list)) if edge_overlap_list else 1.0
        ),
        "obs_mediator_count": len(S_obs),
        "null_mean_mediator_count": float(np.mean(mediator_sizes_list)) if mediator_sizes_list else 0.0,
        "null_mean_mediator_jaccard_vs_obs": (
            float(np.mean(mediator_jaccard_list)) if mediator_jaccard_list else 1.0
        ),
        "mean_deg_waist": mean_deg_waist,
        "mean_deg_non_waist": mean_deg_other,
        "waist_to_non_waist_degree_ratio": deg_ratio,
        "confirmed_degree_driven_null": bool(null_frac_w_lt_p >= 0.80),
    }


# ---------------------------------------------------------------------------
# 8. Phase VIII Explicit Edge-Connectivity Validator, Cubic Silent-Bridge
#    Counterexample & Cycle Harmonic-Shift Parity Verification (IX & X P10)
# ---------------------------------------------------------------------------

def validate_edge_connectivity_and_visibility(G: nx.Graph) -> dict[str, Any]:
    """Explicitly validate edge-connectivity & fault visibility separately from spectral gap.

    Demonstrates why a positive Laplacian Fiedler spectral gap `lambda_2 > 0` alone NEVER certifies
    full single-fault visibility: a graph has zero silent faults iff it is 2-edge-connected
    (`edge_connectivity >= 2`, `num_bridges == 0`), and uniquely localizes every single fault iff
    it is 3-edge-connected (`edge_connectivity >= 3`).
    """
    n = G.number_of_nodes()
    m = G.number_of_edges()
    connected = (n <= 1) or nx.is_connected(G)
    edge_conn = int(nx.edge_connectivity(G)) if (connected and n >= 2) else 0
    bridges = sorted((min(u, v), max(u, v)) for u, v in nx.bridges(G)) if n >= 2 else []
    if n >= 2:
        L = nx.laplacian_matrix(G).toarray().astype(float)
        evals = np.linalg.eigvalsh(L)
        gap = float(evals[1])
    else:
        gap = 0.0
    return {
        "n": n,
        "m": m,
        "is_connected": bool(connected),
        "fiedler_spectral_gap": gap,
        "edge_connectivity": edge_conn,
        "num_bridges": len(bridges),
        "bridges": bridges,
        "is_2_edge_connected": bool(connected and edge_conn >= 2),
        "is_3_edge_connected": bool(connected and edge_conn >= 3),
        "all_single_faults_visible": bool(connected and len(bridges) == 0),
        "all_single_faults_uniquely_localizable": bool(connected and edge_conn >= 3),
    }


def attach_k4_silent_bridge_cubic(source: nx.Graph) -> nx.Graph:
    """Attach a subdivided K_4 via a single bridge to a cubic graph `source`, preserving 3-regularity.

    If `source` is cubic with Laplacian gap `>= gamma > 0`, the resulting 3-regular connected
    graph `H` satisfies the uniform expansion bound `lambda_2(H) >= (60 + 26 / gamma)^(-1) > 0`,
    yet possesses a silent bridge edge (`edge_connectivity == 1`, `num_bridges == 1`).
    """
    G = nx.convert_node_labels_to_integers(source)
    n = len(G)
    H = nx.disjoint_union(G, nx.complete_graph(4))
    a, b = next(iter(G.edges()))
    for u, v, z in [(a, b, n + 4), (n, n + 1, n + 5)]:
        H.remove_edge(u, v)
        H.add_edges_from([(u, z), (z, v)])
    H.add_edge(n + 4, n + 5)
    return H


def cycle_harmonic_shift_parity_check(
    ns: Sequence[int] = (3, 4, 5, 6, 64, 128),
) -> list[dict[str, Any]]:
    """Verify exact median-centered L1 harmonic shift `floor(n^2 / 4) / n` on C_n for both parities."""
    rows: list[dict[str, Any]] = []
    for n in ns:
        C = nx.cycle_graph(n)
        a = np.zeros(n, dtype=float)
        a[0] = 1.0
        a[1] = -1.0
        z = np.linalg.pinv(nx.laplacian_matrix(C).toarray().astype(float)) @ a
        obs_l1 = float(np.sum(np.abs(z - np.median(z))))
        exact_q = Fraction((n * n) // 4, n)
        assert abs(obs_l1 - float(exact_q)) < 1e-10
        rows.append(
            {
                "n": int(n),
                "parity": "even" if n % 2 == 0 else "odd",
                "observed_l1_shift": obs_l1,
                "exact_formula_floor_n2_over_4_div_n": str(exact_q),
                "exact_formula_float": float(exact_q),
                "n_over_4": float(n / 4.0),
                "matches_n_over_4": bool(n % 2 == 0),
                "matches_exact_formula": bool(abs(obs_l1 - float(exact_q)) < 1e-10),
            }
        )
    return rows


def verify_phase8_p10_controls() -> dict[str, Any]:
    """Run all Phase VIII (Reviews IX & X) mathematical controls for P10."""
    # 1. Identical 4-node DAG null control MUST return p = 1.0 (not 1/31) and excess ratio = 1.0 (IX P10)
    g4 = nx.DiGraph([(0, 1), (1, 2), (0, 2), (0, 3)])
    null4 = audit_directed_domain_degree_preserving_null(g4, "unchanged_4node_control")
    assert null4["null_mean_accepted_swaps"] == 0.0
    assert null4["empirical_p_value_ratio_ge_obs"] == 1.0
    assert null4["empirical_p_value_diff_ge_obs"] == 1.0
    assert null4["excess_ratio_obs_over_null_median"] == 1.0

    # 2. Unified vertex gather radii & 2-vertex star gap (X P10)
    grid_radii = []
    for k in (2, 3, 4, 5, 6, 8, 16):
        prof = four_clock_unfolding_profile("grid2d_parity", k * k, require_square_grid=True)
        true_rad = int(nx.radius(nx.grid_2d_graph(k, k)))
        assert prof.clock3_ca_lightcone_rounds == true_rad == 2 * (k // 2)
        grid_radii.append({"side": k, "reported_rounds": prof.clock3_ca_lightcone_rounds, "nx_radius": true_rad})
    bt_256 = four_clock_unfolding_profile("binary_tree_parity", 256)
    g16 = four_clock_unfolding_profile("grid2d_parity", 256, require_square_grid=True)
    st_256 = four_clock_unfolding_profile("star_parity", 256)
    pa_256 = four_clock_unfolding_profile("path_parity", 256)
    st_2 = four_clock_unfolding_profile("star_parity", 2)
    assert bt_256.clock3_ca_lightcone_rounds == 8
    assert g16.clock3_ca_lightcone_rounds == 16
    assert abs((g16.clock3_ca_lightcone_rounds / bt_256.clock3_ca_lightcone_rounds) - 2.0) < 1e-12
    assert st_256.clock3_ca_lightcone_rounds == 1 and st_256.clock3_traversal_rounds == 2
    assert pa_256.clock3_ca_lightcone_rounds == 128
    assert abs(st_2.clock4_spectral_gap - 2.0) < 1e-12

    # 3. Cycle harmonic-shift both parities (X P10)
    cycle_rows = cycle_harmonic_shift_parity_check((3, 4, 5, 6, 64, 128))

    # 4. Uniformly expanding cubic family with silent bridge caught by edge-connectivity validator (X P10)
    cubic_controls = []
    for name, base_g in (
        ("K4", nx.complete_graph(4)),
        ("cube_Q3", nx.cubical_graph()),
        ("petersen", nx.petersen_graph()),
    ):
        base_v = validate_edge_connectivity_and_visibility(base_g)
        mod_g = attach_k4_silent_bridge_cubic(base_g)
        assert {d for _, d in mod_g.degree()} == {3}
        mod_v = validate_edge_connectivity_and_visibility(mod_g)
        gamma = base_v["fiedler_spectral_gap"]
        theo_lb = 1.0 / (60.0 + 26.0 / gamma)
        assert mod_v["fiedler_spectral_gap"] >= theo_lb - 1e-12
        assert mod_v["edge_connectivity"] == 1 and mod_v["num_bridges"] == 1
        assert mod_v["all_single_faults_visible"] is False
        cubic_controls.append(
            {
                "base_graph": name,
                "base_n": base_v["n"],
                "base_gap": base_v["fiedler_spectral_gap"],
                "base_edge_connectivity": base_v["edge_connectivity"],
                "modified_n": mod_v["n"],
                "modified_gap": mod_v["fiedler_spectral_gap"],
                "uniform_gap_lower_bound": theo_lb,
                "modified_edge_connectivity": mod_v["edge_connectivity"],
                "modified_num_bridges": mod_v["num_bridges"],
                "modified_all_single_faults_visible": mod_v["all_single_faults_visible"],
            }
        )

    return {
        "identical_4node_null_control": {
            "null_mean_accepted_swaps": null4["null_mean_accepted_swaps"],
            "obs_p_over_w_ratio": null4["obs_p_over_w_ratio"],
            "null_median_p_over_w_ratio": null4["null_median_p_over_w_ratio"],
            "excess_ratio_obs_over_null_median": null4["excess_ratio_obs_over_null_median"],
            "empirical_p_value_ratio_ge_obs": null4["empirical_p_value_ratio_ge_obs"],
            "empirical_p_value_diff_ge_obs": null4["empirical_p_value_diff_ge_obs"],
        },
        "unified_vertex_gather_radii": {
            "grid_squares": grid_radii,
            "n256_binary_tree_radius": bt_256.clock3_ca_lightcone_rounds,
            "n256_grid16x16_radius": g16.clock3_ca_lightcone_rounds,
            "n256_grid_over_tree_ratio": g16.clock3_ca_lightcone_rounds / bt_256.clock3_ca_lightcone_rounds,
            "n256_star_hub_radius": st_256.clock3_ca_lightcone_rounds,
            "n256_star_traversal_rounds": st_256.clock3_traversal_rounds,
            "n256_path_radius": pa_256.clock3_ca_lightcone_rounds,
            "star_n2_fiedler_gap": st_2.clock4_spectral_gap,
        },
        "cycle_harmonic_shift_parities": cycle_rows,
        "cubic_silent_bridge_expansion_controls": cubic_controls,
    }

