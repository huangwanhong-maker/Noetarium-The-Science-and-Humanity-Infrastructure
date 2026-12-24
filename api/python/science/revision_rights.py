"""Reusable revision-rights, signed-graph frustration, cycle-localization, and
checked-cell soundness engine for evolving formal systems and frame graphs (P08; ADR 0225).

Provides exact algorithms with zero heuristic approximations on finite instances:
  1. Linear interface decomposition (`Bk + Cu = z` over `F_q`): computes `(b, c, d, g, h)`,
     exact rank-nullity identity `log_q rank_R(T_z) + g = b`, minimal fixed revision space,
     and dual infeasibility certificates (`l B = l C = 0, l z = 1`).
  2. Nonlinear finite group/monoid merge analysis (`p * u = z`): computes average/worst-case
     ranks, existential message alphabet `M`, minimal reopening menu size, left-vs-right
     non-abelian order asymmetry, and 3-way order-3 tensor constructive vs. signed ranks.
  3. Signed-graph balance, exact frustration index (`Prop 31`), and minimal revision-set
     enumeration (with symmetry-orbit check exposing when no equivariant tie-breaker exists).
  4. Graph cycle-space fault visibility & 2-edge-cut localization (`Prop 32`): partitions all
     edges of an arbitrary connected multigraph into (a) silent bridges, (b) detectable but
     ambiguous 2-edge-cut equivalence classes, and (c) uniquely localizable edges.
  5. Tree repair-vs.-degree tradeoff (`Prop 30`, `R * D >= n - 1`) and continuous Laplacian
     seam-energy vs. repair blast-radius auditor (`Vol VI Eq. 3.2a`).
  6. Hierarchical checked-cell soundness RG (`Prop 34`, `f_c = 1 - 1/(bl)`) for both
     ambiguous (`{right, wrong}`) and silent sign-flip (`{wrong}`) error regimes.
  7. Six-group finite non-abelian compatibility spectrum (`Z4, V4, S3, D4, Q8, A4`):
     subgroup-lattice normality, Dedekind message-alphabet symmetry vs. reopening-menu
     asymmetry, and order-3 real/complex/constructive group-algebra tensor ranks.
  8. Exact discrete Hodge 2-complex conflict decomposition (`C^1 = im d0 + im d1* + ker Delta1`)
     on recursive diamond complexes `D_k`, matched abelian-tree controls, and arbitrary 2-complexes.
  9. Finite-scale adversarial DP, correlated-cluster, and i.i.d. silent-flip percolation
     on recursive `(2, 2)` diamonds (fail-open Fibonacci hijack law vs. fail-closed quorum).
"""

from __future__ import annotations

from collections import Counter, deque
from dataclasses import dataclass
from fractions import Fraction
from itertools import combinations, product
import math
from typing import Any, Callable, Hashable, Iterable, Sequence

import networkx as nx
import numpy as np


# ---------------------------------------------------------------------------
# 1. Exact Linear Interface Revision Rights (F_p)
# ---------------------------------------------------------------------------

def _is_prime(n: int) -> bool:
    if not isinstance(n, int) or isinstance(n, bool) or n < 2:
        return False
    if n % 2 == 0:
        return n == 2
    d = 3
    while d * d <= n:
        if n % d == 0:
            return False
        d += 2
    return True


def _validate_rectangular_matrix(matrix: Sequence[Sequence[Any]], name: str = "matrix") -> None:
    if matrix:
        width = len(matrix[0])
        for idx, row in enumerate(matrix):
            if len(row) != width:
                raise ValueError(
                    f"Ragged {name} rejected at row {idx}: expected length {width}, got {len(row)}"
                )


def _validate_prime_and_matrix(matrix: Sequence[Sequence[int]], p: int) -> None:
    if not _is_prime(p):
        raise ValueError(f"Prime modulus required for F_p arithmetic; got p={p!r}")
    _validate_rectangular_matrix(matrix, name="matrix")


def _validate_linear_interface_inputs(
    B_cols: Sequence[Sequence[int]],
    C_cols: Sequence[Sequence[int]],
    p: int,
    dim_Z: int | None = None,
    z: Sequence[int] | None = None,
) -> int:
    """Shared prime-modulus and column/demand shape validator across all F_p constructors & verifiers (R21)."""
    if not _is_prime(p):
        raise ValueError(f"Prime modulus required for F_p interface arithmetic; got p={p!r}")
    if B_cols:
        _validate_rectangular_matrix(B_cols, name="B_cols")
    if C_cols:
        _validate_rectangular_matrix(C_cols, name="C_cols")
    inferred_dim: int | None = None
    if B_cols:
        inferred_dim = len(B_cols[0])
    if C_cols:
        if inferred_dim is not None and len(C_cols[0]) != inferred_dim:
            raise ValueError(
                f"Column dimension mismatch between B_cols ({inferred_dim}) and C_cols ({len(C_cols[0])})"
            )
        inferred_dim = len(C_cols[0])
    if z is not None:
        z_len = len(z)
        if inferred_dim is not None and z_len != inferred_dim:
            raise ValueError(
                f"Demand vector z length ({z_len}) disagrees with column dimension ({inferred_dim})"
            )
        if dim_Z is not None and z_len != dim_Z:
            raise ValueError(
                f"Explicit dim_Z={dim_Z} disagrees with demand vector z length ({z_len})"
            )
        return z_len
    if dim_Z is None:
        return inferred_dim if inferred_dim is not None else 0
    if dim_Z < 0:
        raise ValueError(f"dim_Z must be nonnegative; got {dim_Z}")
    if inferred_dim is not None and dim_Z != inferred_dim:
        raise ValueError(f"Explicit dim_Z={dim_Z} disagrees with column length {inferred_dim}")
    return dim_Z


def gf_rank(matrix: Sequence[Sequence[int]], p: int) -> int:
    """Exact Gaussian elimination rank over prime field F_p (rejects composite p or ragged rows)."""
    _validate_prime_and_matrix(matrix, p)
    if not matrix or not matrix[0]:
        return 0
    A = [[x % p for x in row] for row in matrix]
    rows, cols = len(A), len(A[0])
    r = 0
    for c in range(cols):
        piv = next((i for i in range(r, rows) if A[i][c] % p != 0), None)
        if piv is None:
            continue
        A[r], A[piv] = A[piv], A[r]
        inv = pow(A[r][c], p - 2, p)
        A[r] = [(v * inv) % p for v in A[r]]
        for i in range(r + 1, rows):
            fac = A[i][c] % p
            if fac:
                A[i] = [(A[i][j] - fac * A[r][j]) % p for j in range(cols)]
        r += 1
    return r


def rational_rank(matrix: Sequence[Sequence[int | Fraction]]) -> int:
    """Exact rank over Q (equals real rank for integer/0-1 incidence matrices)."""
    _validate_rectangular_matrix(matrix, name="matrix")
    if not matrix or not matrix[0]:
        return 0
    A = [[Fraction(x) for x in row] for row in matrix]
    rows, cols = len(A), len(A[0])
    r = 0
    for c in range(cols):
        piv = next((i for i in range(r, rows) if A[i][c] != 0), None)
        if piv is None:
            continue
        A[r], A[piv] = A[piv], A[r]
        pv = A[r][c]
        for i in range(r + 1, rows):
            if A[i][c] != 0:
                fac = A[i][c] / pv
                A[i] = [u - fac * v for u, v in zip(A[i], A[r])]
        r += 1
    return r


@dataclass(frozen=True)
class LinearInterfaceProfile:
    p: int
    dim_Z: int
    b: int  # dim(BK)
    c: int  # dim(CU)
    h: int  # dim(BK cap CU)
    g: int  # dim((BK + CU) / CU) = b - h (minimum fixed revision dimension)
    d: int  # dim Z - dim(BK + CU) (demand obstruction codimension)
    frozen_success_feasible: Fraction  # p^{-g}
    full_success_uniform: Fraction     # p^{-d}
    frozen_success_uniform: Fraction   # p^{-(d+g)}
    exact_real_rank_feasible: int      # p^{h}


def analyze_linear_interface(
    B_cols: Sequence[Sequence[int]],
    C_cols: Sequence[Sequence[int]],
    p: int,
    dim_Z: int | None = None,
) -> LinearInterfaceProfile:
    """Compute exact revision-rights dimensions for `Bk + Cu = z` over prime field F_p.

    `B_cols` and `C_cols` are lists of column vectors in `F_p^{dim_Z}`.
    Rejects composite `p` and ragged column widths (R21). Accepts empty `B_cols` and `C_cols`
    with explicit or zero `dim_Z`.
    """
    dim_Z = _validate_linear_interface_inputs(B_cols, C_cols, p, dim_Z=dim_Z)
    b = gf_rank(B_cols, p) if B_cols else 0
    c = gf_rank(C_cols, p) if C_cols else 0
    r = gf_rank(list(B_cols) + list(C_cols), p) if (B_cols or C_cols) else 0
    h = b + c - r
    g = b - h
    d = dim_Z - r
    return LinearInterfaceProfile(
        p=p,
        dim_Z=dim_Z,
        b=b,
        c=c,
        h=h,
        g=g,
        d=d,
        frozen_success_feasible=Fraction(1, p**g),
        full_success_uniform=Fraction(1, p**d),
        frozen_success_uniform=Fraction(1, p ** (d + g)),
        exact_real_rank_feasible=p**h,
    )


# ---------------------------------------------------------------------------
# 2. Signed-Graph Balance, Frustration Index & Symmetry-Authority (Prop 31)
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class FrustrationReport:
    num_vertices: int
    num_edges: int
    frustration_index: int
    optimal_revision_sets: tuple[tuple[int, ...], ...]  # edge indices of all minimal sets
    is_balanced: bool
    canonical_potential: dict[Hashable, int] | None  # if balanced, vertex bit assignment


def analyze_signed_graph(
    vertices: Sequence[Hashable],
    signed_edges: Sequence[tuple[Hashable, Hashable, int]],
) -> FrustrationReport:
    """Exact frustration index and enumeration of ALL minimum edge-revision sets.

    Each edge `(u, v, sign)` has `sign in {0, 1}` where `0` = preserve (`x_u = x_v`),
    `1` = reverse (`x_u != x_v`, i.e., `x_u XOR x_v = 1`).
    Exact enumeration over vertex potentials in `{0, 1}^{|V|-c}` (for `|V| <= 20`).
    """
    v_list = list(vertices)
    idx = {v: i for i, v in enumerate(v_list)}
    n = len(v_list)
    edges = [(idx[u], idx[v], int(s) & 1) for u, v, s in signed_edges]

    # Build connected components to fix 1 root vertex per component (cuts 2^c redundancy)
    adj: list[list[int]] = [[] for _ in range(n)]
    for u, v, _ in edges:
        adj[u].append(v)
        adj[v].append(u)
    comp_roots: list[int] = []
    seen = [False] * n
    for i in range(n):
        if not seen[i]:
            comp_roots.append(i)
            q = deque([i])
            seen[i] = True
            while q:
                x = q.popleft()
                for y in adj[x]:
                    if not seen[y]:
                        seen[y] = True
                        q.append(y)

    free_verts = [i for i in range(n) if i not in set(comp_roots)]
    if len(free_verts) > 20:
        raise ValueError(f"Exact signed-graph exhaustion limited to <=20 free vertices (got {len(free_verts)}).")

    best_k = len(edges) + 1
    best_sets: set[tuple[int, ...]] = set()
    best_pot: list[int] | None = None

    for bits in range(1 << len(free_verts)):
        pot = [0] * n
        for b_i, v_i in enumerate(free_verts):
            pot[v_i] = (bits >> b_i) & 1
        violated = tuple(e_i for e_i, (u, v, s) in enumerate(edges) if (pot[u] ^ pot[v]) != s)
        k = len(violated)
        if k < best_k:
            best_k = k
            best_sets = {violated}
            best_pot = pot
        elif k == best_k:
            best_sets.add(violated)

    pot_map = {v_list[i]: best_pot[i] for i in range(n)} if (best_k == 0 and best_pot is not None) else None
    return FrustrationReport(
        num_vertices=n,
        num_edges=len(edges),
        frustration_index=best_k,
        optimal_revision_sets=tuple(sorted(best_sets)),
        is_balanced=(best_k == 0),
        canonical_potential=pot_map,
    )


# ---------------------------------------------------------------------------
# 3. Cycle-Space Fault Visibility & 2-Edge-Cut Localization (Prop 32)
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class FaultLocalizationReport:
    num_vertices: int
    num_edges: int
    num_components: int
    cycle_rank: int
    silent_bridges: tuple[int, ...]               # undetectable single-edge faults
    uniquely_localizable: tuple[int, ...]         # visible AND not in any 2-edge cut
    ambiguous_classes: tuple[tuple[int, ...], ...]  # size >= 2 equivalence classes (2-edge cuts)
    edge_labels: tuple[str, ...]


def analyze_fault_localization(
    vertices: Sequence[Hashable],
    edges: Sequence[tuple[Hashable, Hashable, str]],
) -> FaultLocalizationReport:
    """Exact Prop 32 classification of every edge in an arbitrary multigraph.

    Under abelian-group edge equations, a single-edge fault on `e` is:
      - SILENT iff `e` is a bridge (lies on no cycle; deleting `e` increases component count);
      - VISIBLE iff `e` lies on a cycle;
      - UNIQUELY LOCALIZABLE iff `e` is visible and no other edge `e'` forms a 2-edge cut with `e`
        (equivalently, deleting `{e, e'}` leaves component count unchanged for every `e' != e`).
    Edges whose cycle-space incidence columns coincide form exact indistinguishable fault classes.
    """
    G = nx.MultiGraph()
    G.add_nodes_from(vertices)
    edge_keys: list[tuple[Hashable, Hashable, int, str]] = []
    for idx_e, (u, v, label) in enumerate(edges):
        k = G.add_edge(u, v, key=idx_e, label=label)
        edge_keys.append((u, v, k, label))

    n = G.number_of_nodes()
    m = G.number_of_edges()
    c0 = nx.number_connected_components(G)
    beta1 = m - n + c0

    silent: list[int] = []
    visible: list[int] = []
    for idx_e, (u, v, k, _) in enumerate(edge_keys):
        G.remove_edge(u, v, key=k)
        c_after = nx.number_connected_components(G)
        G.add_edge(u, v, key=k)
        if c_after > c0:
            silent.append(idx_e)
        else:
            visible.append(idx_e)

    # Pairwise 2-edge-cut equivalence relation on visible edges (exact!)
    parent = {e: e for e in visible}

    def find(x: int) -> int:
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x

    def union(a: int, b: int) -> None:
        ra, rb = find(a), find(b)
        if ra != rb:
            parent[rb] = ra

    for i_a in range(len(visible)):
        ea = visible[i_a]
        ua, va, ka, _ = edge_keys[ea]
        G.remove_edge(ua, va, key=ka)
        for i_b in range(i_a + 1, len(visible)):
            eb = visible[i_b]
            ub, vb, kb, _ = edge_keys[eb]
            G.remove_edge(ub, vb, key=kb)
            if nx.number_connected_components(G) > c0:
                union(ea, eb)
            G.add_edge(ub, vb, key=kb)
        G.add_edge(ua, va, key=ka)

    groups: dict[int, list[int]] = {}
    for e in visible:
        groups.setdefault(find(e), []).append(e)

    unique = sorted(g[0] for g in groups.values() if len(g) == 1)
    ambig = tuple(sorted(tuple(sorted(g)) for g in groups.values() if len(g) >= 2))

    return FaultLocalizationReport(
        num_vertices=n,
        num_edges=m,
        num_components=c0,
        cycle_rank=beta1,
        silent_bridges=tuple(sorted(silent)),
        uniquely_localizable=tuple(unique),
        ambiguous_classes=ambig,
        edge_labels=tuple(lbl for _, _, _, lbl in edge_keys),
    )


# ---------------------------------------------------------------------------
# 4. Continuous Seam Energy vs. Repair Blast Radius (Vol VI Eq. 3.2a)
# ---------------------------------------------------------------------------

def seam_energy_and_repair(
    G: nx.Graph,
    u: Hashable,
    v: Hashable,
    weight: float = 1.0,
    discrepancy: float = 1.0,
) -> dict[str, float]:
    """Exact Eq. (3.2a) energy jump, effective resistance, and median-centered l1/l2 repair shift."""
    nodes = list(G.nodes())
    idx = {x: i for i, x in enumerate(nodes)}
    L = nx.laplacian_matrix(G, nodelist=nodes).toarray().astype(float)
    L_pinv = np.linalg.pinv(L)
    alpha = np.zeros(len(nodes), dtype=float)
    alpha[idx[u]] = 1.0
    alpha[idx[v]] = -1.0
    r_eff = float(alpha @ L_pinv @ alpha)
    dE = weight * (discrepancy**2) / (1.0 + weight * r_eff)
    shift = (weight * discrepancy / (1.0 + weight * r_eff)) * (L_pinv @ alpha)
    shift_med = shift - float(np.median(shift))
    return {
        "effective_resistance": r_eff,
        "delta_energy": dE,
        "l2_shift": float(np.linalg.norm(shift)),
        "l1_shift_mean_centered": float(np.sum(np.abs(shift))),
        "l1_shift_median_centered": float(np.sum(np.abs(shift_med))),
    }


# ---------------------------------------------------------------------------
# 5. Checked-Cell Soundness RG (Prop 34: f_c = 1 - 1/(bl))
# ---------------------------------------------------------------------------

_SER_F2 = {
    (0, 0): 0, (0, 1): 0, (0, 2): 0, (0, 3): 0,
    (1, 0): 0, (1, 1): 1, (1, 2): 2, (1, 3): 3,
    (2, 0): 0, (2, 1): 2, (2, 2): 1, (2, 3): 3,
    (3, 0): 0, (3, 1): 3, (3, 2): 3, (3, 3): 3,
}


def checked_cell_rg_step(
    state: tuple[float, float, float, float],
    b: int,
    l: int,
    f: float,
) -> tuple[float, float, float, float]:
    """One exact RG generation for `b` parallel routes of `l` steps over F_2.

    `state = (p_empty, p_right, p_wrong, p_both)` summing to 1 (strictly nonnegative finite).
    When at least 2 routes are open, a checked cell (prob `f`) outputs their intersection
    and an unchecked cell (prob `1 - f`) outputs their union.
    """
    if len(state) != 4:
        raise ValueError(f"Expected 4-tuple state distribution, got length {len(state)}")
    cur = [float(x) for x in state]
    if any((not math.isfinite(x)) or x < 0.0 for x in cur):
        raise ValueError(f"State distribution weights must be finite and nonnegative; got {state!r}")
    s_tot = math.fsum(cur)
    if not math.isfinite(s_tot) or s_tot <= 0.0:
        raise ValueError(f"State distribution must have positive sum; got {state!r}")
    if not math.isfinite(f) or f < 0.0 or f > 1.0:
        raise ValueError(f"Check density f must be finite in [0, 1]; got {f!r}")
    if b < 1 or l < 1:
        raise ValueError(f"Branching b and length l must be >= 1; got b={b}, l={l}")
    cur = [x / s_tot for x in cur]
    for _ in range(l - 1):
        nxt = [0.0, 0.0, 0.0, 0.0]
        for a, pa in enumerate(cur):
            if pa == 0.0:
                continue
            for c, pc in enumerate(state):
                if pc == 0.0:
                    continue
                nxt[_SER_F2[(a, c)]] += pa * pc
        cur = nxt

    # Fold b parallel branches via exact DP on (open_count_capped_at_2, union_mask, inter_mask)
    dp: dict[tuple[int, int, int], float] = {(0, 0, 3): 1.0}
    for _ in range(b):
        ndp: dict[tuple[int, int, int], float] = {}
        for (k, u_m, i_m), w in dp.items():
            for v, pv in enumerate(cur):
                if pv == 0.0:
                    continue
                key = (min(k + 1, 2), u_m | v, i_m & v) if v != 0 else (k, u_m, i_m)
                ndp[key] = ndp.get(key, 0.0) + w * pv
        dp = ndp

    out = [0.0, 0.0, 0.0, 0.0]
    for (k, u_m, i_m), w in dp.items():
        if k < 2:
            out[u_m] += w
        else:
            out[u_m] += (1.0 - f) * w
            out[i_m] += f * w
    tot = sum(out)
    return (out[0] / tot, out[1] / tot, out[2] / tot, out[3] / tot)


def checked_cell_error_tolerance(
    b: int,
    l: int,
    f: float,
    error_mode: str = "silent_flip",
    steps: int = 120,
) -> float:
    """Binary-search maximum tolerable microscopic error rate at check density `f`.

    `error_mode`:
      - `'silent_flip'`: errors output `{wrong}` singleton (MRI left-right flip model).
      - `'ambiguous'`: errors output `{right, wrong}` (Prop 34 prose model).
    """
    lo, hi = 0.0, 0.5
    for _ in range(32):
        mid = 0.5 * (lo + hi)
        if error_mode == "silent_flip":
            st = (0.0, 1.0 - mid, mid, 0.0)
        elif error_mode == "ambiguous":
            st = (0.0, 1.0 - mid, 0.0, mid)
        else:
            raise ValueError(f"Unknown error_mode: {error_mode}")
        for _ in range(steps):
            st = checked_cell_rg_step(st, b, l, f)
        if st[1] > 0.99:
            lo = mid
        else:
            hi = mid
    return lo


# ---------------------------------------------------------------------------
# 6. Six-Group Non-Abelian Compatibility Spectrum (Z4, V4, S3, D4, Q8, A4)
# ---------------------------------------------------------------------------

def build_finite_group(name: str) -> tuple[tuple[str, ...], list[list[int]]]:
    """Return `(element_labels, mul_table)` for finite groups Z4, V4, S3, D4, Q8, A4."""
    from itertools import permutations as _perms

    if name == "Z4":
        labels = ("0", "1", "2", "3")
        mul = [[(i + j) % 4 for j in range(4)] for i in range(4)]
        return labels, mul
    if name == "V4":
        labels = ("00", "01", "10", "11")
        mul = [[i ^ j for j in range(4)] for i in range(4)]
        return labels, mul
    if name == "S3":
        elems = [(0, 1, 2), (1, 2, 0), (2, 0, 1), (1, 0, 2), (0, 2, 1), (2, 1, 0)]
        labels = ("e", "(123)", "(132)", "(12)", "(23)", "(13)")
        idx = {g: i for i, g in enumerate(elems)}
        mul = [[idx[tuple(elems[i][x] for x in elems[j])] for j in range(6)] for i in range(6)]
        return labels, mul
    if name == "D4":
        elems = [(k, eps) for eps in (0, 1) for k in range(4)]
        labels = ("e", "r", "r^2", "r^3", "s", "rs", "r^2s", "r^3s")
        idx = {g: i for i, g in enumerate(elems)}
        mul = [
            [idx[((a + (c if b == 0 else -c)) % 4, b ^ d)] for (c, d) in elems]
            for (a, b) in elems
        ]
        return labels, mul
    if name == "Q8":
        elems = [(s, a) for a in range(4) for s in (1, -1)]
        labels = ("1", "-1", "i", "-i", "j", "-j", "k", "-k")
        idx = {g: i for i, g in enumerate(elems)}
        q_tab = {
            (0, 0): (1, 0), (0, 1): (1, 1), (0, 2): (1, 2), (0, 3): (1, 3),
            (1, 0): (1, 1), (1, 1): (-1, 0), (1, 2): (1, 3), (1, 3): (-1, 2),
            (2, 0): (1, 2), (2, 1): (-1, 3), (2, 2): (-1, 0), (2, 3): (1, 1),
            (3, 0): (1, 3), (3, 1): (1, 2), (3, 2): (-1, 1), (3, 3): (-1, 0),
        }
        mul = [
            [idx[(s1 * s2 * q_tab[(a1, a2)][0], q_tab[(a1, a2)][1])] for (s2, a2) in elems]
            for (s1, a1) in elems
        ]
        return labels, mul
    if name == "A4":
        def _parity(p: tuple[int, ...]) -> int:
            return sum(1 for i in range(len(p)) for j in range(i + 1, len(p)) if p[i] > p[j]) % 2

        elems = [p for p in _perms(range(4)) if _parity(p) == 0]
        labels = tuple("".join(str(x + 1) for x in p) for p in elems)
        idx = {g: i for i, g in enumerate(elems)}
        mul = [[idx[tuple(elems[i][x] for x in elems[j])] for j in range(12)] for i in range(12)]
        return labels, mul
    raise ValueError(f"Unsupported finite group: {name}")


def enumerate_subgroups(mul: Sequence[Sequence[int]]) -> list[frozenset[int]]:
    """Exact BFS enumeration of all subgroups of a finite group given its Cayley table."""
    n = len(mul)
    e = next(i for i in range(n) if all(mul[i][j] == j and mul[j][i] == j for j in range(n)))
    seen: set[frozenset[int]] = {frozenset([e])}
    queue: deque[frozenset[int]] = deque([frozenset([e])])
    while queue:
        H = queue.popleft()
        for g in range(n):
            if g in H:
                continue
            S = set(H) | {g}
            changed = True
            while changed:
                changed = False
                add_set = {mul[a][b] for a in S for b in S} - S
                if add_set:
                    S |= add_set
                    changed = True
            fs = frozenset(S)
            if fs not in seen:
                seen.add(fs)
                queue.append(fs)
    return sorted(seen, key=lambda s: (len(s), sorted(s)))


def is_normal_subgroup(H: frozenset[int], mul: Sequence[Sequence[int]]) -> bool:
    """Return True iff subgroup `H` is normal in the finite group with Cayley table `mul`."""
    n = len(mul)
    e = next(i for i in range(n) if all(mul[i][j] == j and mul[j][i] == j for j in range(n)))
    inv = [next(j for j in range(n) if mul[i][j] == e) for i in range(n)]
    for g in range(n):
        ig = inv[g]
        for h in H:
            if mul[mul[g][h]][ig] not in H:
                return False
    return True


def _min_menu_bitmasks(masks: Sequence[int], target: int) -> int:
    uniq = tuple(dict.fromkeys(masks))
    if target in uniq:
        return 1
    for k in range(2, len(uniq) + 1):
        for comb in combinations(uniq, k):
            u = 0
            for m in comb:
                u |= m
            if u == target:
                return k
    return len(uniq)


def analyze_subgroup_pair_asymmetry(mul: Sequence[Sequence[int]]) -> dict[str, Any]:
    """Exhaustive subgroup-pair order-asymmetry census `(K, U)` over a finite group."""
    n = len(mul)
    is_abelian = all(mul[i][j] == mul[j][i] for i in range(n) for j in range(n))
    subgroups = enumerate_subgroups(mul)
    sub_set = set(subgroups)
    normal_flags = [is_normal_subgroup(H, mul) for H in subgroups]
    num_sub = len(subgroups)
    num_norm = sum(normal_flags)

    ku_ne_uk = 0
    not_subgroup = 0
    size_asym = 0
    msg_asym = 0
    menu_asym = 0
    for K in subgroups:
        for U in subgroups:
            L = [frozenset(mul[p][u] for u in U) for p in K]
            R = [frozenset(mul[u][p] for u in U) for p in K]
            KU = frozenset().union(*L)
            UK = frozenset().union(*R)
            if KU != UK:
                ku_ne_uk += 1
            if KU not in sub_set:
                not_subgroup += 1
            if len(KU) != len(UK):
                size_asym += 1
            if len(set(L)) != len(set(R)):
                msg_asym += 1
            # Subgroup translates are cosets (disjoint), so min menu equals distinct coset count
            if len(set(L)) != len(set(R)):
                menu_asym += 1
    total_pairs = num_sub * num_sub
    return {
        "order": n,
        "is_abelian": is_abelian,
        "num_subgroups": num_sub,
        "num_normal_subgroups": num_norm,
        "is_dedekind": (num_norm == num_sub),
        "is_hamiltonian": (not is_abelian and num_norm == num_sub),
        "total_subgroup_pairs": total_pairs,
        "ku_ne_uk_count": ku_ne_uk,
        "ku_ne_uk_rate": ku_ne_uk / total_pairs,
        "not_subgroup_count": not_subgroup,
        "size_asym_count": size_asym,
        "msg_asym_count": msg_asym,
        "menu_asym_count": menu_asym,
    }


def analyze_subset_pair_asymmetry(
    mul: Sequence[Sequence[int]],
    labels: Sequence[str] | None = None,
    max_subset_size: int | None = None,
    compute_menu: bool = True,
) -> dict[str, Any]:
    """Exhaustive (or size-capped) nonempty subset-pair `(P, N)` order-asymmetry census."""
    n = len(mul)
    lbls = tuple(labels) if labels is not None else tuple(str(i) for i in range(n))
    max_sz = n if max_subset_size is None else min(n, max_subset_size)

    masks: list[int] = []
    for k in range(1, max_sz + 1):
        for comb in combinations(range(n), k):
            m = 0
            for x in comb:
                m |= 1 << x
            masks.append(m)

    mask_elems = {m: tuple(i for i in range(n) if (m >> i) & 1) for m in masks}
    pN: list[dict[int, int]] = [{} for _ in range(n)]
    Np: list[dict[int, int]] = [{} for _ in range(n)]
    for p in range(n):
        for m in masks:
            lm = 0
            rm = 0
            for u in mask_elems[m]:
                lm |= 1 << mul[p][u]
                rm |= 1 << mul[u][p]
            pN[p][m] = lm
            Np[p][m] = rm

    pn_ne_np = 0
    size_asym = 0
    msg_asym = 0
    menu_asym = 0
    ex_msg = None
    ex_menu = None
    ex_size = None

    for P in masks:
        p_el = mask_elems[P]
        for N in masks:
            lm = [pN[p][N] for p in p_el]
            rm = [Np[p][N] for p in p_el]
            uL = 0
            for x in lm:
                uL |= x
            uR = 0
            for x in rm:
                uR |= x
            if uL != uR:
                pn_ne_np += 1
            sL = uL.bit_count()
            sR = uR.bit_count()
            if sL != sR:
                size_asym += 1
                if ex_size is None:
                    ex_size = {
                        "P": [lbls[i] for i in p_el],
                        "N": [lbls[i] for i in mask_elems[N]],
                        "abs_PN": sL,
                        "abs_NP": sR,
                        "M_L": len(set(lm)),
                        "M_R": len(set(rm)),
                    }
            ML = len(set(lm))
            MR = len(set(rm))
            if ML != MR:
                msg_asym += 1
                if ex_msg is None:
                    ex_msg = {
                        "P": [lbls[i] for i in p_el],
                        "N": [lbls[i] for i in mask_elems[N]],
                        "abs_PN": sL,
                        "abs_NP": sR,
                        "M_L": ML,
                        "M_R": MR,
                    }
            if compute_menu:
                mL = _min_menu_bitmasks(lm, uL)
                mR = _min_menu_bitmasks(rm, uR)
                if mL != mR:
                    menu_asym += 1
                    if ex_menu is None:
                        ex_menu = {
                            "P": [lbls[i] for i in p_el],
                            "N": [lbls[i] for i in mask_elems[N]],
                            "abs_PN": sL,
                            "abs_NP": sR,
                            "M_L": ML,
                            "M_R": MR,
                            "menu_L": mL,
                            "menu_R": mR,
                        }

    total_pairs = len(masks) ** 2
    return {
        "order": n,
        "max_subset_size": max_sz,
        "exhaustive": (max_sz == n),
        "num_subsets": len(masks),
        "total_subset_pairs": total_pairs,
        "pn_ne_np_count": pn_ne_np,
        "pn_ne_np_rate": pn_ne_np / total_pairs,
        "size_asym_count": size_asym,
        "size_asym_rate": size_asym / total_pairs,
        "msg_asym_count": msg_asym,
        "msg_asym_rate": msg_asym / total_pairs,
        "menu_asym_count": menu_asym if compute_menu else None,
        "menu_asym_rate": (menu_asym / total_pairs) if compute_menu else None,
        "witness_msg_asym": ex_msg,
        "witness_size_asym": ex_size,
        "witness_menu_asym": ex_menu,
    }


def verify_order3_flattening_and_nonneg(mul: Sequence[Sequence[int]]) -> dict[str, int]:
    """Verify exact flattening rank `|G|` and nonzero support count `|G|^2` of `T_G(x,y,z)=1[xyz=e]`."""
    n = len(mul)
    e = next(i for i in range(n) if all(mul[i][j] == j and mul[j][i] == j for j in range(n)))
    mat = np.zeros((n, n * n), dtype=float)
    nnz = 0
    for x in range(n):
        for y in range(n):
            xy = mul[x][y]
            for z in range(n):
                if mul[xy][z] == e:
                    mat[x, y * n + z] = 1.0
                    nnz += 1
    flat_rank = int(np.linalg.matrix_rank(mat))
    return {"order": n, "flattening_rank": flat_rank, "support_size_nonneg_rank": nnz}


# ---------------------------------------------------------------------------
# 7. Exact Discrete Hodge 2-Complex Conflict Localization
# ---------------------------------------------------------------------------

def build_coboundary_matrices(
    num_vertices: int,
    directed_edges: Sequence[tuple[int, int]],
    face_boundaries: Sequence[Sequence[tuple[int, int]]],
) -> tuple[np.ndarray, np.ndarray]:
    """Construct exact discrete coboundary `B0 (m x n)` and curl `B1 (f x m)` with `B1 @ B0 = 0`.

    `directed_edges`: list of `(src, tgt)` vertex pairs (`0 <= src, tgt < num_vertices`).
    `face_boundaries`: list of oriented 2-cell boundaries, each a sequence of `(edge_idx, sign)`
    pairs (`sign in {+1, -1}`).
    """
    if num_vertices < 0:
        raise ValueError(f"num_vertices must be nonnegative; got {num_vertices}")
    m = len(directed_edges)
    f = len(face_boundaries)
    B0 = np.zeros((m, num_vertices), dtype=float)
    for e_i, (u, v) in enumerate(directed_edges):
        if not (0 <= u < num_vertices and 0 <= v < num_vertices):
            raise ValueError(
                f"Directed edge {e_i} endpoints {(u, v)} out of range [0, {num_vertices})"
            )
        # Accumulate signed incidences so self-loops (u == v) cancel cleanly to 0 (R21).
        B0[e_i, u] -= 1.0
        B0[e_i, v] += 1.0
    B1 = np.zeros((f, m), dtype=float)
    for t_i, boundary in enumerate(face_boundaries):
        for e_i, sgn in boundary:
            if not (0 <= e_i < m):
                raise ValueError(f"Face {t_i} references edge index {e_i} outside [0, {m})")
            B1[t_i, e_i] += float(sgn)
    if f > 0 and num_vertices > 0:
        prod = B1 @ B0
        err = float(np.max(np.abs(prod))) if prod.size > 0 else 0.0
        if err > 1e-10:
            raise ValueError(f"Cochain exactness failed: max |B1 @ B0| = {err}")
    return B0, B1


def _entry_to_exact_fraction(val: Any) -> Fraction:
    if isinstance(val, Fraction):
        return val
    if isinstance(val, bool):
        raise TypeError(f"Boolean is not a valid matrix entry: {val!r}")
    if isinstance(val, (int, np.integer)):
        return Fraction(int(val))
    fval = float(val)
    if not math.isfinite(fval):
        raise ValueError(f"Non-finite matrix entry rejected: {fval!r}")
    rval = round(fval)
    if fval == float(rval):
        return Fraction(int(rval))
    return Fraction(fval)


def _sparse_rational_rank_and_independent_rows(mat: np.ndarray) -> tuple[int, list[int]]:
    """Exact rank over Q (and independent row indices) using sparse Fraction row elimination."""
    arr = np.asarray(mat)
    if arr.ndim != 2 or arr.shape[0] == 0 or arr.shape[1] == 0:
        return 0, []
    m_rows, _n_cols = arr.shape
    pivots_by_col: dict[int, dict[int, Fraction]] = {}
    indep_rows: list[int] = []
    for i in range(m_rows):
        row: dict[int, Fraction] = {}
        for j in range(arr.shape[1]):
            v = arr[i, j]
            if v != 0:
                q = _entry_to_exact_fraction(v)
                if q != 0:
                    row[j] = q
        while row:
            lead = min(row.keys())
            if lead not in pivots_by_col:
                piv_val = row[lead]
                if piv_val != 1:
                    row = {c: v / piv_val for c, v in row.items()}
                pivots_by_col[lead] = row
                indep_rows.append(i)
                break
            prow = pivots_by_col[lead]
            fac = row[lead]
            for c, pv in prow.items():
                nv = row.get(c, Fraction(0)) - fac * pv
                if nv == 0:
                    row.pop(c, None)
                else:
                    row[c] = nv
    return len(indep_rows), indep_rows


def _solve_exact_rational_system(
    A_q: list[list[Fraction]],
    b_q: list[Fraction],
) -> list[Fraction]:
    """Solve nonsingular square system A_q x = b_q over Q via exact Gaussian elimination."""
    n = len(A_q)
    if n == 0:
        return []
    aug = [list(A_q[i]) + [b_q[i]] for i in range(n)]
    for col in range(n):
        piv = next((i for i in range(col, n) if aug[i][col] != 0), None)
        if piv is None:
            raise ValueError("Singular Gram matrix in exact rational projection")
        aug[col], aug[piv] = aug[piv], aug[col]
        pv = aug[col][col]
        aug[col] = [v / pv for v in aug[col]]
        for i in range(n):
            if i != col and aug[i][col] != 0:
                fac = aug[i][col]
                aug[i] = [u - fac * v for u, v in zip(aug[i], aug[col])]
    return [aug[i][n] for i in range(n)]


def _exact_orthogonal_projection_rowspace(
    M_arr: np.ndarray,
    indep_rows: list[int],
    c_q: list[Fraction],
) -> tuple[list[Fraction], list[Fraction]]:
    """Exact orthogonal projection of `c_q` onto `rowspace(M_arr)` over Q.

    Returns `(proj_vec, full_coeffs)` where `proj_vec = M_arr^T @ full_coeffs`.
    """
    m_rows, n_cols = M_arr.shape
    if not indep_rows:
        return [Fraction(0)] * n_cols, [Fraction(0)] * m_rows
    R_q = [[_entry_to_exact_fraction(M_arr[r, j]) for j in range(n_cols)] for r in indep_rows]
    k = len(indep_rows)
    G_q = [
        [sum((R_q[a][j] * R_q[b][j] for j in range(n_cols)), Fraction(0)) for b in range(k)]
        for a in range(k)
    ]
    rhs_q = [sum((R_q[a][j] * c_q[j] for j in range(n_cols)), Fraction(0)) for a in range(k)]
    alpha_q = _solve_exact_rational_system(G_q, rhs_q)
    proj_q = [
        sum((alpha_q[a] * R_q[a][j] for a in range(k)), Fraction(0))
        for j in range(n_cols)
    ]
    full_coeffs = [Fraction(0)] * m_rows
    for a, r_idx in enumerate(indep_rows):
        full_coeffs[r_idx] = alpha_q[a]
    return proj_q, full_coeffs


def discrete_hodge_decompose(
    B0: np.ndarray,
    B1: np.ndarray,
    cochain: np.ndarray,
    *,
    exact_fallback_max_dim: int = 128,
) -> dict[str, Any]:
    """Discrete Hodge decomposition `c = c_grad + c_curl + c_harm` with certified exact rational ranks.

    Computes exact boundary ranks `(r0_exact, r1_exact, dim_harm = m - r0_exact - r1_exact)` over Q
    independently of floating-point SVD thresholds, discloses SVD cutoffs and rank-consistency flags,
    and automatically falls back to exact rational projection whenever ill-conditioned matrices
    (such as a determinant-1 52x52 upper-bidiagonal coboundary) cause SVD rank loss.
    """
    B0_arr = np.asarray(B0, dtype=float)
    B1_arr = np.asarray(B1, dtype=float)
    c = np.asarray(cochain, dtype=float).reshape(-1)
    m = B0_arr.shape[0]
    if c.shape[0] != m:
        raise ValueError(f"Cochain length ({c.shape[0]}) disagrees with edge count ({m})")
    if not (np.all(np.isfinite(B0_arr)) and np.all(np.isfinite(B1_arr)) and np.all(np.isfinite(c))):
        raise ValueError("B0, B1, and cochain must contain only finite entries")

    # 1. Certified exact integer/rational boundary ranks over Q
    r0_exact, indep_cols_B0 = _sparse_rational_rank_and_independent_rows(B0_arr.T)
    r1_exact, indep_rows_B1 = _sparse_rational_rank_and_independent_rows(B1_arr)
    dim_harm_exact = m - r0_exact - r1_exact

    # 2. Floating-point SVD diagnostics and cutoffs
    eps_f = float(np.finfo(float).eps)
    if B0_arr.size > 0:
        s0 = np.linalg.svd(B0_arr, compute_uv=False)
        cutoff0 = float(max(B0_arr.shape) * eps_f * s0[0]) if s0.size > 0 else 0.0
        svd_r0 = int(np.sum(s0 > cutoff0))
    else:
        cutoff0 = 0.0
        svd_r0 = 0

    if B1_arr.size > 0:
        s1 = np.linalg.svd(B1_arr, compute_uv=False)
        cutoff1 = float(max(B1_arr.shape) * eps_f * s1[0]) if s1.size > 0 else 0.0
        svd_r1 = int(np.sum(s1 > cutoff1))
        svd_min_s1 = float(s1[-1]) if s1.size > 0 else 0.0
    else:
        cutoff1 = 0.0
        svd_r1 = 0
        svd_min_s1 = 0.0
    svd_dim_harm = m - svd_r0 - svd_r1
    ranks_consistent = (svd_r0 == r0_exact) and (svd_r1 == r1_exact)

    # 3. Projection: fast SVD when numerically consistent with exact rank; exact Q projection when SVD drops rank
    used_exact_proj = False
    if ranks_consistent:
        phi = np.linalg.pinv(B0_arr) @ c if B0_arr.shape[1] > 0 else np.zeros(0, dtype=float)
        c_grad = (B0_arr @ phi) if B0_arr.shape[1] > 0 else np.zeros(m, dtype=float)
        if B1_arr.shape[0] > 0:
            psi = np.linalg.pinv(B1_arr.T) @ c
            c_curl = B1_arr.T @ psi
        else:
            psi = np.zeros(0, dtype=float)
            c_curl = np.zeros(m, dtype=float)
        c_harm = c - c_grad - c_curl
    elif dim_harm_exact == 0 and r0_exact == 0:
        # Exact identity: im(B0) = {0} and H^1 = {0} => every cochain lies 100% in im(B1^T)
        used_exact_proj = True
        phi = np.zeros(B0_arr.shape[1], dtype=float)
        c_grad = np.zeros(m, dtype=float)
        c_curl = c.copy()
        c_harm = np.zeros(m, dtype=float)
        if B1_arr.shape[0] == m and m <= exact_fallback_max_dim:
            c_q = [_entry_to_exact_fraction(v) for v in c]
            B1T_q = [[_entry_to_exact_fraction(B1_arr[j, i]) for j in range(m)] for i in range(m)]
            psi_q = _solve_exact_rational_system(B1T_q, c_q)
            psi = np.array([float(v) for v in psi_q], dtype=float)
        else:
            psi = np.linalg.pinv(B1_arr.T) @ c if B1_arr.shape[0] > 0 else np.zeros(0, dtype=float)
    elif m <= exact_fallback_max_dim:
        used_exact_proj = True
        c_q = [_entry_to_exact_fraction(v) for v in c]
        cg_q, phi_q = _exact_orthogonal_projection_rowspace(B0_arr.T, indep_cols_B0, c_q)
        if dim_harm_exact == 0:
            cc_q = [cq - gq for cq, gq in zip(c_q, cg_q)]
            ch_q = [Fraction(0)] * m
            psi = np.linalg.pinv(B1_arr.T) @ np.array([float(v) for v in cc_q], dtype=float) if B1_arr.shape[0] > 0 else np.zeros(0, dtype=float)
        else:
            cc_q, psi_q = _exact_orthogonal_projection_rowspace(B1_arr, indep_rows_B1, c_q)
            ch_q = [cq - gq - uq for cq, gq, uq in zip(c_q, cg_q, cc_q)]
            psi = np.array([float(v) for v in psi_q], dtype=float)
        phi = np.array([float(v) for v in phi_q], dtype=float)
        c_grad = np.array([float(v) for v in cg_q], dtype=float)
        c_curl = np.array([float(v) for v in cc_q], dtype=float)
        c_harm = np.array([float(v) for v in ch_q], dtype=float)
    else:
        phi = np.linalg.pinv(B0_arr) @ c if B0_arr.shape[1] > 0 else np.zeros(0, dtype=float)
        c_grad = (B0_arr @ phi) if B0_arr.shape[1] > 0 else np.zeros(m, dtype=float)
        if B1_arr.shape[0] > 0:
            psi = np.linalg.pinv(B1_arr.T) @ c
            c_curl = B1_arr.T @ psi
        else:
            psi = np.zeros(0, dtype=float)
            c_curl = np.zeros(m, dtype=float)
        c_harm = c - c_grad - c_curl

    e_tot = float(c @ c)
    e_grad = float(c_grad @ c_grad)
    e_curl = float(c_curl @ c_curl)
    e_harm = float(c_harm @ c_harm)
    audit_vec = (B1_arr @ c) if B1_arr.shape[0] > 0 else np.zeros(0, dtype=float)
    audit_norm = float(np.linalg.norm(audit_vec)) if audit_vec.size > 0 else 0.0

    return {
        "c_grad": c_grad,
        "c_curl": c_curl,
        "c_harm": c_harm,
        "phi": phi,
        "psi": psi,
        "dim_edges": m,
        "dim_grad": r0_exact,
        "dim_curl": r1_exact,
        "dim_harm": dim_harm_exact,
        "dim_grad_exact": r0_exact,
        "dim_curl_exact": r1_exact,
        "dim_harm_exact": dim_harm_exact,
        "svd_dim_grad": svd_r0,
        "svd_dim_curl": svd_r1,
        "svd_dim_harm": svd_dim_harm,
        "svd_cutoff_B0": cutoff0,
        "svd_cutoff_B1": cutoff1,
        "svd_min_singular_B1": svd_min_s1,
        "numerical_projection_consistent_with_exact_rank": bool(ranks_consistent),
        "exact_projection_fallback_used": bool(used_exact_proj),
        "energy_total": e_tot,
        "energy_grad": e_grad,
        "energy_curl": e_curl,
        "energy_harm": e_harm,
        "distance_to_gradients": float(math.sqrt(max(0.0, e_curl + e_harm))),
        "local_audit_values": audit_vec.tolist(),
        "local_audit_alarm": bool(audit_norm > 1e-12),
        "frac_grad": e_grad / e_tot if e_tot > 0 else 0.0,
        "frac_curl": e_curl / e_tot if e_tot > 0 else 0.0,
        "frac_harm": e_harm / e_tot if e_tot > 0 else 0.0,
        "pythagorean_residual": abs(e_tot - (e_grad + e_curl + e_harm)),
        "max_orthogonality_dot": max(
            abs(float(c_grad @ c_curl)),
            abs(float(c_grad @ c_harm)),
            abs(float(c_curl @ c_harm)),
        ),
        "curl_residual_harm": float(np.linalg.norm(B1_arr @ c_harm)) if B1_arr.shape[0] > 0 else 0.0,
        "div_residual_harm": float(np.linalg.norm(B0_arr.T @ c_harm)) if B0_arr.shape[1] > 0 else 0.0,
    }


def hodge_single_face_energy_gain(
    B0: np.ndarray,
    B1: np.ndarray,
    cochain: np.ndarray,
    candidate_face: np.ndarray,
) -> dict[str, Any]:
    """Constructive audit-addition rule (Review X / P08): compute harmonic energy transferred to curl.

    For an oriented cycle boundary `w` with `B0^T w = 0`, puts `r = P_H w`. If `r == 0`, the face
    adds no independent audit direction (`energy_gain = 0`). Otherwise the new harmonic component is
    `h_new = h - r * <r, h> / ||r||^2` and the exact energy moved from harmonic to curl is
    `<r, h>^2 / ||r||^2`.
    """
    w = np.asarray(candidate_face, dtype=float).reshape(-1)
    dec_c = discrete_hodge_decompose(B0, B1, cochain)
    dec_w = discrete_hodge_decompose(B0, B1, w)
    r = dec_w["c_harm"]
    h = dec_c["c_harm"]
    r_norm_sq = float(r @ r)
    if r_norm_sq <= 1e-24:
        return {
            "adds_independent_audit": False,
            "residual_norm_sq": 0.0,
            "energy_transferred_to_curl": 0.0,
            "new_harmonic_energy": float(h @ h),
            "h_new": h.copy(),
        }
    dot_rh = float(r @ h)
    gain = (dot_rh * dot_rh) / r_norm_sq
    h_new = h - (dot_rh / r_norm_sq) * r
    return {
        "adds_independent_audit": True,
        "residual_norm_sq": r_norm_sq,
        "energy_transferred_to_curl": float(gain),
        "new_harmonic_energy": float(h_new @ h_new),
        "h_new": h_new,
    }


def build_recursive_diamond_complex(
    k: int,
) -> tuple[int, list[tuple[int, int]], list[list[tuple[int, int]]]]:
    """Construct the exact recursive `(b=2, l=2)` planar diamond 2-complex `D_k`.

    Returns `(num_vertices, directed_edges, face_boundaries)` where:
      - `|V_k| = (2 * 4^k + 4) / 3`
      - `|E_k| = 4^k`
      - `|F_k| = (4^k - 1) / 3 = beta_1(D_k^{(1)})` independent oriented diamond 2-cells.
    """
    if k < 1:
        raise ValueError("Recursive diamond complex requires k >= 1.")
    num_v = 2
    edges: list[tuple[int, int]] = [(0, 1)]
    faces: list[list[tuple[int, int]]] = []

    # At each generation, subdivide every old edge e=(u,v) into 4 new edges:
    #   upper path: (u, m_top), (m_top, v)  -> indices 4*e + 0, 4*e + 1
    #   lower path: (u, m_bot), (m_bot, v)  -> indices 4*e + 2, 4*e + 3
    # Every existing face boundary replaces old edge (e, sgn) with its upper path
    # (4*e+0, sgn), (4*e+1, sgn), and each subdivided old edge births 1 new elementary 2-cell:
    #   upper path forward minus lower path = [(4e+0,+1),(4e+1,+1),(4e+3,-1),(4e+2,-1)].
    for _ in range(k):
        new_edges: list[tuple[int, int]] = []
        new_faces: list[list[tuple[int, int]]] = []
        for old_face in faces:
            sub_face: list[tuple[int, int]] = []
            for e_i, sgn in old_face:
                if sgn == 1:
                    sub_face.append((4 * e_i + 0, 1))
                    sub_face.append((4 * e_i + 1, 1))
                else:
                    sub_face.append((4 * e_i + 1, -1))
                    sub_face.append((4 * e_i + 0, -1))
            new_faces.append(sub_face)
        for e_i, (u, v) in enumerate(edges):
            m_top = num_v
            m_bot = num_v + 1
            num_v += 2
            new_edges.extend([(u, m_top), (m_top, v), (u, m_bot), (m_bot, v)])
            new_faces.append([
                (4 * e_i + 0, 1),
                (4 * e_i + 1, 1),
                (4 * e_i + 3, -1),
                (4 * e_i + 2, -1),
            ])
        edges = new_edges
        faces = new_faces
    return num_v, edges, faces


# ---------------------------------------------------------------------------
# 8. Finite-Scale Diamond Percolation & Adversarial Minimum-Cost DP
# ---------------------------------------------------------------------------

def _par_out_f2(s1: int, s2: int, checked: bool, fail_closed: bool = False) -> int:
    if s1 == 0 and s2 == 0:
        return 0
    if s1 == 0 or s2 == 0:
        if fail_closed and checked:
            return 0
        return s2 if s1 == 0 else s1
    return (s1 & s2) if checked else (s1 | s2)


def sample_checked_diamond_tree(
    k: int,
    f: float,
    rng: np.random.Generator,
) -> tuple[bool, list[Any]] | None:
    """Sample an i.i.d. checked-cell tree of depth `k` with check density `f`."""
    if k == 0:
        return None
    chk = bool(rng.random() < f)
    return (chk, [sample_checked_diamond_tree(k - 1, f, rng) for _ in range(4)])


def full_checked_diamond_tree(k: int) -> tuple[bool, list[Any]] | None:
    """Construct the deterministic 100%-checked (`f = 1`) depth-`k` diamond tree."""
    if k == 0:
        return None
    return (True, [full_checked_diamond_tree(k - 1) for _ in range(4)])


def diamond_eval(
    k: int,
    checked_tree: tuple[bool, list[Any]] | None,
    leaf_states: Sequence[int],
    fail_closed: bool = False,
    offset: int = 0,
) -> tuple[int, int]:
    """Evaluate root state in `{0=empty, 1={r}, 2={w}, 3={r,w}}` on finite diamond `D_k`."""
    if k == 0:
        return int(leaf_states[offset]), offset + 1
    assert checked_tree is not None
    chk, children = checked_tree
    vals: list[int] = []
    pos = offset
    for ch in children:
        v, pos = diamond_eval(k - 1, ch, leaf_states, fail_closed=fail_closed, offset=pos)
        vals.append(v)
    b0 = _SER_F2[(vals[0], vals[1])]
    b1 = _SER_F2[(vals[2], vals[3])]
    return _par_out_f2(b0, b1, chk, fail_closed=fail_closed), pos


def diamond_min_flip_costs_dp(
    k: int,
    checked_tree: tuple[bool, list[Any]] | None,
    fail_closed: bool = False,
) -> tuple[int, int, int, int]:
    """Exact minimum microscopic edge flips `{r}->{w}` to force root state `(0, 1, 2, 3)`.

    Returns `(cost_empty, cost_right, cost_wrong, cost_ambig)` where `10**9` denotes unreachable.
    """
    INF = 10**9
    if k == 0:
        return (INF, 0, 1, INF)
    assert checked_tree is not None
    chk, children = checked_tree
    c = [diamond_min_flip_costs_dp(k - 1, ch, fail_closed=fail_closed) for ch in children]
    b_costs: list[list[int]] = []
    for idx0, idx1 in ((0, 1), (2, 3)):
        bc = [INF, INF, INF, INF]
        for s0 in range(4):
            if c[idx0][s0] >= INF:
                continue
            for s1 in range(4):
                if c[idx1][s1] >= INF:
                    continue
                so = _SER_F2[(s0, s1)]
                val = c[idx0][s0] + c[idx1][s1]
                if val < bc[so]:
                    bc[so] = val
        b_costs.append(bc)
    out = [INF, INF, INF, INF]
    for s0 in range(4):
        if b_costs[0][s0] >= INF:
            continue
        for s1 in range(4):
            if b_costs[1][s1] >= INF:
                continue
            so = _par_out_f2(s0, s1, chk, fail_closed=fail_closed)
            val = b_costs[0][s0] + b_costs[1][s1]
            if val < out[so]:
                out[so] = val
    return (out[0], out[1], out[2], out[3])


# ---------------------------------------------------------------------------
# Phase V Extensions (R20 arbitrary-demand coset quantile, R21 torsion H^1)
# ---------------------------------------------------------------------------

def optimal_list_coverage_arbitrary_demand(
    coset_masses: Sequence[float],
    m: int,
) -> dict[str, Any]:
    """Exact optimal list coverage over quotient `(P + N) / N` under arbitrary demand law `nu` (R20).

    An allowed list of `m` old states covers at most the sum of the `m` largest atoms of `nu`,
    attained with equality by choosing one representative in `P` from each top coset.
    Strictly validates that every weight is finite and nonnegative (`>= 0.0`, no negative-tolerance
    bypass) and that total mass is strictly positive and finite.
    """
    if isinstance(m, bool) or not isinstance(m, (int, np.integer)) or m < 0:
        raise ValueError(f"List size m must be a nonnegative integer; got {m!r}")
    masses: list[float] = []
    for idx, raw in enumerate(coset_masses):
        if isinstance(raw, bool):
            raise ValueError(f"coset_masses[{idx}] must be numeric, got bool {raw!r}")
        x = float(raw)
        if not math.isfinite(x):
            raise ValueError(f"coset_masses[{idx}] must be finite; got {raw!r}")
        if x < 0.0:
            raise ValueError(f"coset_masses[{idx}] must be strictly nonnegative (>= 0); got {x!r}")
        masses.append(x)
    total = math.fsum(masses)
    if not math.isfinite(total) or total <= 0.0:
        raise ValueError("coset_masses must sum to a finite positive value")
    normed = sorted((x / total for x in masses), reverse=True)
    k = min(int(m), len(normed))
    coverage = min(1.0, math.fsum(normed[:k]))
    return {
        "list_size": int(m),
        "num_cosets": len(normed),
        "sorted_masses": normed,
        "optimal_coverage": float(coverage),
        "residual_loss": float(max(0.0, 1.0 - coverage)),
    }


def f2_vs_real_torsion_h1_example() -> dict[str, Any]:
    """Explicit 2-torsion CW complex (1 vertex, 1 loop, 1 degree-2 2-cell; R21).

    Constructed directly via `build_coboundary_matrices(1, [(0, 0)], [[(0, 1), (0, 1)]])` so
    self-loop incidence accumulation (`B0 = [[0]]`, `B1 = [[2]]`, `B1 @ B0 = [[0]]`) is verified
    on the actual 2-complex. Demonstrates coefficient-field sensitivity: `d_1 = [2]` has rank 1
    over `R` (`dim H^1(R) = 0`) and vanishes identically over `F_2` (`dim H^1(F_2) = 1`), showing
    a real harmonic audit can miss discrete torsion classes.
    """
    B0, B1 = build_coboundary_matrices(1, [(0, 0)], [[(0, 1), (0, 1)]])
    B0_int = [[int(round(v)) for v in row] for row in B0.tolist()]
    B1_int = [[int(round(v)) for v in row] for row in B1.tolist()]
    rank_B0_R = rational_rank(B0_int)
    rank_B0_F2 = gf_rank(B0_int, p=2)
    rank_R = rational_rank(B1_int)
    rank_F2 = gf_rank(B1_int, p=2)
    m_edges = len(B0_int)
    h1_R = m_edges - rank_B0_R - rank_R
    h1_F2 = m_edges - rank_B0_F2 - rank_F2
    return {
        "attaching_degree": 2,
        "built_via_build_coboundary_matrices": True,
        "B0_matrix": B0_int,
        "B1_matrix": B1_int,
        "cochain_exactness_max_abs_B1B0": float(np.max(np.abs(B1 @ B0))),
        "d0_rank_real": rank_B0_R,
        "d0_rank_f2": rank_B0_F2,
        "d1_rank_real": rank_R,
        "d1_rank_f2": rank_F2,
        "dim_h1_real": h1_R,
        "dim_h1_f2": h1_F2,
        "real_audit_misses_f2_torsion": bool(h1_R == 0 and h1_F2 == 1),
    }


# ---------------------------------------------------------------------------
# Phase VI Engine Integrity Additions (P08-1..P08-4)
# ---------------------------------------------------------------------------


def _enum_fp_subspaces(dim_k: int, p: int) -> list[tuple[int, frozenset[tuple[int, ...]]]]:
    """Enumerate all linear subspaces of `F_p^{dim_k}` ordered by dimension."""
    if not _is_prime(p):
        raise ValueError(f"Prime modulus required for F_p subspaces; got p={p!r}")
    if dim_k < 0:
        raise ValueError(f"dim_k must be nonnegative; got {dim_k}")
    vec_zero = (0,) * dim_k
    all_vecs = list(product(range(p), repeat=dim_k))
    by_dim: list[tuple[int, frozenset[tuple[int, ...]]]] = [(0, frozenset({vec_zero}))]
    if dim_k == 0:
        return by_dim
    # 1D subspaces
    seen_1d: set[frozenset[tuple[int, ...]]] = set()
    for v in all_vecs:
        if v == vec_zero:
            continue
        span = frozenset(tuple((a * x) % p for x in v) for a in range(p))
        if span not in seen_1d:
            seen_1d.add(span)
            by_dim.append((1, span))
    if dim_k == 1:
        return by_dim
    # Higher-dimensional subspaces up to dim_k
    prev_spaces = list(seen_1d)
    for d in range(2, dim_k):
        seen_d: set[frozenset[tuple[int, ...]]] = set()
        for sp in prev_spaces:
            for v in all_vecs:
                if v in sp:
                    continue
                span = frozenset(
                    tuple((u[j] + a * v[j]) % p for j in range(dim_k))
                    for u in sp
                    for a in range(p)
                )
                if len(span) == p**d and span not in seen_d:
                    seen_d.add(span)
                    by_dim.append((d, span))
        prev_spaces = list(seen_d)
    by_dim.append((dim_k, frozenset(all_vecs)))
    return by_dim


def build_compatibility_matrix_fp(
    B_cols: Sequence[Sequence[int]],
    C_cols: Sequence[Sequence[int]],
    p: int,
    z: Sequence[int],
) -> list[list[int]]:
    """Construct the explicit 0-1 compatibility indicator matrix `T_z` over prime field `F_p`:
    `T_z[k, u] = 1` iff `B k + C u == z (mod p)` for `k in F_p^{dim_K}`, `u in F_p^{dim_U}`.

    Shares the strict prime-modulus and column/demand shape validator with `analyze_linear_interface` (R21).
    """
    dim_z = _validate_linear_interface_inputs(B_cols, C_cols, p, z=z)
    dim_k = len(B_cols)
    dim_u = len(C_cols)
    z_tup = tuple(x % p for x in z)
    K_vecs = list(product(range(p), repeat=dim_k))
    U_vecs = list(product(range(p), repeat=dim_u))
    im_B = [
        tuple(sum(B_cols[col][row] * k[col] for col in range(dim_k)) % p for row in range(dim_z))
        for k in K_vecs
    ]
    im_C = [
        tuple(sum(C_cols[col][row] * u[col] for col in range(dim_u)) % p for row in range(dim_z))
        for u in U_vecs
    ]
    return [
        [
            1 if tuple((bk[r] + cu[r]) % p for r in range(dim_z)) == z_tup else 0
            for cu in im_C
        ]
        for bk in im_B
    ]


def verify_linear_interface_rank_revision_identity(
    B_cols: Sequence[Sequence[int]],
    C_cols: Sequence[Sequence[int]],
    p: int,
    *,
    subspaces_k: list[tuple[int, frozenset[tuple[int, ...]]]] | None = None,
    rank_cache: dict[tuple[tuple[int, ...], ...], int] | None = None,
) -> dict[str, Any]:
    """Independently verify `log_p(rank_R(T_z)) + g == b` for a linear interface over `F_p` (P08-1).

    Computes all three quantities independently WITHOUT `g = b - h` or `rank = p**h`:
      1. `b_indep = log_p(|{B k : k in F_p^{dim_K}}|)` from explicit image enumeration.
      2. `g_indep`: smallest dimension of a subspace `R <= F_p^{dim_K}` satisfying
         `B(R) + im(C) == im(B) + im(C)` (enumerated over all subspaces of `F_p^{dim_K}`).
      3. `rank_R(T_z)`: exact rational rank via `rational_rank` on the explicitly built 0-1
         compatibility indicator matrix `T_z` for every feasible `z in F_p^{dim_Z}`.
    """
    dim_z = _validate_linear_interface_inputs(B_cols, C_cols, p)
    dim_k = len(B_cols)
    dim_u = len(C_cols)
    if subspaces_k is None:
        subspaces_k = _enum_fp_subspaces(dim_k, p)

    K_vecs = list(product(range(p), repeat=dim_k))
    U_vecs = list(product(range(p), repeat=dim_u))
    Z_vecs = list(product(range(p), repeat=dim_z))

    bk_map = {
        k: tuple(sum(B_cols[col][row] * k[col] for col in range(dim_k)) % p for row in range(dim_z))
        for k in K_vecs
    }
    im_B_list = [bk_map[k] for k in K_vecs]
    im_C_list = [
        tuple(sum(C_cols[col][row] * u[col] for col in range(dim_u)) % p for row in range(dim_z))
        for u in U_vecs
    ]
    im_B_set = set(im_B_list)
    im_C_set = set(im_C_list)
    full_feas = {
        tuple((b_v[r] + c_v[r]) % p for r in range(dim_z))
        for b_v in im_B_set
        for c_v in im_C_set
    }

    # 1. Independent b = log_p(|im B|)
    b_indep = int(round(math.log(len(im_B_set), p)))
    assert p**b_indep == len(im_B_set)

    # 2. Independent g via subspace adequacy enumeration (ZERO `b - h` subtraction!)
    g_indep: int | None = None
    for dim_r, sub_r in subspaces_k:
        br_set = {bk_map[k] for k in sub_r}
        covered = {
            tuple((b_v[r] + c_v[r]) % p for r in range(dim_z))
            for b_v in br_set
            for c_v in im_C_set
        }
        if covered == full_feas:
            g_indep = dim_r
            break
    assert g_indep is not None

    # 3. Independent exact rational rank of explicitly constructed T_z for every z in F_p^{dim_Z}
    total_demands = len(Z_vecs)
    feasible_demands = 0
    rank_gt1_feasible = 0
    violations = 0
    observed_ranks: set[int] = set()

    for z in Z_vecs:
        T_z = [
            [
                1 if tuple((bk[r] + cu[r]) % p for r in range(dim_z)) == z else 0
                for cu in im_C_list
            ]
            for bk in im_B_list
        ]
        # Deduplicate rows preserves exact rational rank identically
        nonzero_unique = tuple(sorted({tuple(row) for row in T_z if any(row)}))
        if not nonzero_unique:
            continue
        feasible_demands += 1
        if rank_cache is not None and nonzero_unique in rank_cache:
            rk = rank_cache[nonzero_unique]
        else:
            rk = rational_rank([list(row) for row in nonzero_unique])
            if rank_cache is not None:
                rank_cache[nonzero_unique] = rk
        observed_ranks.add(rk)
        if rk > 1:
            rank_gt1_feasible += 1
        # Independent check of log_p(rank_R(T_z)) + g_indep == b_indep
        if rk != p ** (b_indep - g_indep):
            violations += 1

    return {
        "b_indep": b_indep,
        "g_indep": g_indep,
        "total_demands": total_demands,
        "feasible_demands": feasible_demands,
        "feasible_with_rank_gt_1": rank_gt1_feasible,
        "observed_feasible_ranks": sorted(observed_ranks),
        "violations": violations,
    }


def compute_monoid_t2_exact_boundary() -> dict[str, Any]:
    """Exhaustively compute the transformation monoid `T_2` (225 nonempty subset pairs)
    via explicit compatibility matrices `T_z` and exact `rational_rank` (fixing P08-2 literals).
    """
    el = [(0, 0), (1, 1), (0, 1), (1, 0)]
    mul = lambda f, g: (f[g[0]], f[g[1]])
    subs = [s for k in range(1, 5) for s in combinations(el, k)]
    avg_breaks = 0
    worst_breaks = 0
    rank_lt_support = 0
    for P in subs:
        for N in subs:
            prof = [frozenset(mul(p, u) for u in N) for p in P]
            Z = set().union(*prof)
            M = len(set(prof))
            ranks: list[int] = []
            for z in Z:
                T_z = [[1 if mul(p, u) == z else 0 for u in N] for p in P]
                r = rational_rank(T_z)
                ranks.append(r)
                supp = sum(1 for row in T_z if any(row))
                if r < supp:
                    rank_lt_support += 1
            rho = Fraction(len(N), len(Z))
            r_bar = Fraction(sum(ranks), len(Z))
            if r_bar / rho != len(P):
                avg_breaks += 1
            if M * max(ranks) < len(P):
                worst_breaks += 1
    return {
        "subset_pairs": len(subs) ** 2,
        "avg_identity_breaks": avg_breaks,
        "worst_case_bound_breaks": worst_breaks,
        "real_rank_lt_support_instances": rank_lt_support,
        "computed_exhaustively_from_T_z": True,
    }


def verify_s3_thm21_exact() -> dict[str, Any]:
    """Exhaustively verify Theorem 2.1 identities and order asymmetry over all 3,969 subset pairs of `S_3`."""
    S3 = [(0, 1, 2), (1, 2, 0), (2, 0, 1), (1, 0, 2), (0, 2, 1), (2, 1, 0)]
    s3_idx = {g: i for i, g in enumerate(S3)}
    mul_s3 = [[s3_idx[tuple(S3[i][x] for x in S3[j])] for j in range(6)] for i in range(6)]
    subs = [tuple(x for x in range(6) if (m >> x) & 1) for m in range(1, 64)]

    def min_menu(sets_list: list[frozenset[int]]) -> int:
        target = set().union(*sets_list)
        uniq = list(set(sets_list))
        for k in range(1, len(uniq) + 1):
            for comb in combinations(uniq, k):
                if set().union(*comb) == target:
                    return k
        return len(uniq)

    msg_asym = menu_asym = rho_asym = 0
    avg_identity_violations = 0
    worst_bound_violations = 0
    rank_eq_support_violations = 0

    for P in subs:
        for N in subs:
            L = [frozenset(mul_s3[p][u] for u in N) for p in P]
            R = [frozenset(mul_s3[u][p] for u in N) for p in P]
            if len(set(L)) != len(set(R)):
                msg_asym += 1
            if min_menu(L) != min_menu(R):
                menu_asym += 1
            Z_L = set().union(*L)
            Z_R = set().union(*R)
            if len(Z_L) != len(Z_R):
                rho_asym += 1

            # Explicit T_z check for left action on every z in Z_L
            M_L = len(set(L))
            ranks: list[int] = []
            for z in Z_L:
                # In a group, each row/col has <= 1 nonzero entry; compute exact rational_rank directly!
                T_z = [[1 if mul_s3[p][u] == z else 0 for u in N] for p in P]
                supp = sum(1 for row in T_z if any(row))
                # Quick exact check: for partial permutation matrices, rational_rank == number of 1s
                # Verify via rational_rank on deduplicated rows
                r = rational_rank([row for row in T_z if any(row)])
                if r != supp:
                    rank_eq_support_violations += 1
                ranks.append(r)
            rho = Fraction(len(N), len(Z_L))
            r_bar = Fraction(sum(ranks), len(Z_L))
            if r_bar / rho != len(P):
                avg_identity_violations += 1
            if M_L * max(ranks) < len(P):
                worst_bound_violations += 1

    return {
        "subset_pairs": len(subs) ** 2,
        "thm21_avg_identity_violations": avg_identity_violations,
        "thm21_worst_bound_violations": worst_bound_violations,
        "rank_eq_support_violations": rank_eq_support_violations,
        "thm21_preserved_all": bool(
            avg_identity_violations == 0
            and worst_bound_violations == 0
            and rank_eq_support_violations == 0
        ),
        "message_alphabet_asymmetry": msg_asym,
        "least_reopening_menu_asymmetry": menu_asym,
        "frozen_success_asymmetry": rho_asym,
        "computed_exhaustively_from_T_z": True,
    }


def clopper_pearson_ci(k: int, n: int, alpha: float = 0.05) -> tuple[float, float]:
    """Exact two-sided (1 - alpha) Clopper-Pearson confidence interval for Binomial(n, p)."""
    if n <= 0 or k < 0 or k > n:
        raise ValueError(f"Invalid binomial counts k={k}, n={n}")

    def binom_cdf(p: float, m: int) -> float:
        if m < 0:
            return 0.0
        if m >= n:
            return 1.0
        return sum(math.comb(n, i) * (p**i) * ((1.0 - p) ** (n - i)) for i in range(m + 1))

    if k == 0:
        lo = 0.0
    else:
        a, b = 0.0, 1.0
        for _ in range(70):
            mid = 0.5 * (a + b)
            # P(X >= k) = 1 - P(X <= k - 1)
            if 1.0 - binom_cdf(mid, k - 1) < alpha / 2.0:
                a = mid
            else:
                b = mid
        lo = 0.5 * (a + b)

    if k == n:
        hi = 1.0
    else:
        a, b = 0.0, 1.0
        for _ in range(70):
            mid = 0.5 * (a + b)
            if binom_cdf(mid, k) > alpha / 2.0:
                a = mid
            else:
                b = mid
        hi = 0.5 * (a + b)

    return (float(lo), float(hi))


def verify_k3_symmetry_and_fair_lottery() -> dict[str, Any]:
    """Exhaustive verification of K_3^- symmetry obstruction AND the C_3-equivariant
    fair-lottery randomized tie-breaker (P08-4).

    Proves by complete enumeration over all 3^8 = 6,561 deterministic selectors on {0,1}^3:
      - Zero deterministic C_3-equivariant single-edge selectors exist over all 8 signings
        (under both +1 and -1 rotation-index conventions);
      - Exactly 9 deterministic equivariant selectors exist on the 6 non-constant signings
        (only constant signings 000 and 111 obstruct; "concede the odd edge out" obeys -1);
      - A C_3-equivariant uniform fair lottery q(s, e) = 1/3 over minimal single-edge
        concessions is strictly equivariant under BOTH +1 and -1 conventions, repairs every
        odd triangle at minimal cost 1 with probability 1, and can be sampled without any
        central authority via binding commitment sum (x_0 + x_1 + x_2) mod 3 (uniform if
        at least one party chooses uniformly).
      - Also verifies deterministic symmetric non-minimal / real alternatives: flipping all
        3 edges of 111 -> 000 (balanced, cost 3) and equal Hodge split h/3 on real offsets.
    """
    S = list(product((0, 1), repeat=3))
    rot = lambda s: (s[1], s[2], s[0])
    non_const = [s for s in S if rot(s) != s]

    det_counts: dict[str, Any] = {}
    for sg_label, sg in (("plus_1", 1), ("minus_1_natural_relabel", -1)):
        n_all = sum(
            1
            for f in product(range(3), repeat=8)
            if all(f[S.index(rot(s))] == (f[S.index(s)] + sg) % 3 for s in S)
        )
        n_nonconst = sum(
            1
            for f in product(range(3), repeat=len(non_const))
            if all(
                f[non_const.index(rot(s))] == (f[non_const.index(s)] + sg) % 3
                for s in non_const
            )
        )
        marked_rule = lambda s: [e for e in range(3) if s.count(s[e]) == 1][0]
        marked_equiv = all(marked_rule(rot(s)) == (marked_rule(s) + sg) % 3 for s in non_const)
        det_counts[sg_label] = {
            "deterministic_equivariant_on_all_8": n_all,
            "deterministic_equivariant_on_6_nonconstant": n_nonconst,
            "odd_edge_out_rule_equivariant_on_nonconstant": marked_equiv,
        }

    # Fair-lottery C_3-equivariant randomized kernel over minimal single-edge concessions
    odd_signings = [s for s in S if sum(s) % 2 == 1]
    q_lottery = {s: [Fraction(1, 3), Fraction(1, 3), Fraction(1, 3)] for s in S}
    lottery_equiv_plus = all(
        q_lottery[rot(s)][(e + 1) % 3] == q_lottery[s][e] for s in S for e in range(3)
    )
    lottery_equiv_minus = all(
        q_lottery[rot(s)][(e - 1) % 3] == q_lottery[s][e] for s in S for e in range(3)
    )
    every_draw_repairs_odd = all(
        (sum(s) + 1) % 2 == 0 for s in odd_signings for _e in range(3)
    )
    # Decentralized commitment-protocol joint draw (x0 + x1 + x2) mod 3 uniformity check
    joint_draw_uniform_if_one_honest = all(
        sorted((a + b + x) % 3 for x in range(3)) == [0, 1, 2]
        for a in range(3)
        for b in range(3)
    )
    # Deterministic symmetric alternatives
    flip_all_111 = tuple(1 - x for x in (1, 1, 1))
    real_equal_split_residual = Fraction(1, 3) - 3 * Fraction(1, 9)

    return {
        "total_signings": len(S),
        "odd_signings_count": len(odd_signings),
        "deterministic_selector_exhaustion": det_counts,
        "fair_lottery_c3_equivariant_randomized_tie_breaker": {
            "equivariant_plus_1": lottery_equiv_plus,
            "equivariant_minus_1": lottery_equiv_minus,
            "repairs_every_odd_triangle_at_min_cost_1": every_draw_repairs_odd,
            "decentralized_mod3_commitment_uniform_with_one_honest_party": joint_draw_uniform_if_one_honest,
            "requires_central_authority": False,
        },
        "deterministic_symmetric_alternatives": {
            "flip_all_three_on_111_balanced": (sum(flip_all_111) % 2 == 0),
            "flip_all_three_cost": 3,
            "real_hodge_equal_split_residual": float(real_equal_split_residual),
        },
    }


def checked_cell_asymptotic_vs_finite_horizon_audit(
    b: int,
    l: int,
    f: float,
    *,
    error_mode: str = "ambiguous",
    horizon: int = 100,
    purity_threshold: float = 0.99,
    search_ceiling: float = 0.5,
) -> dict[str, Any]:
    """Explicitly separate asymptotic clean-basin radius from finite-horizon purity tolerance (X P08).

    On the ambiguous-error line, the exact scalar recurrence is
      `F(t) = (1 - f) * [1 - (1 - t)^(b*l)] + f * [1 - (1 - t)^l]^b`,
    with Jacobian derivative `F'(0) = b * l * (1 - f)` and critical density `f_c = 1 - 1 / (b * l)`.
    When `f < f_c` (`F'(0) > 1`), the asymptotic clean basin of attraction is strictly `{0}`
    (`asymptotic_clean_basin_radius = 0.0`), even when finite-horizon `99%`-purity tolerance after
    `100` generations is large (e.g., `0.452777` at `(b=3, l=2, f=0.83)` due to a low endemic fixed point).
    """
    f_c = 1.0 - 1.0 / float(b * l)
    f_prime_0 = float(b * l) * (1.0 - float(f))
    if error_mode == "ambiguous":
        if f_prime_0 >= 1.0:
            asymptotic_basin = 0.0
        else:
            # Largest t in [0, search_ceiling] whose orbit decays to 0 (F(t) < t on (0, t_star))
            lo, hi = 0.0, float(search_ceiling)
            for _ in range(48):
                mid = 0.5 * (lo + hi)
                t_val = mid
                for _ in range(600):
                    t_val = (1.0 - f) * (1.0 - (1.0 - t_val) ** (b * l)) + f * (
                        (1.0 - (1.0 - t_val) ** l) ** b
                    )
                if t_val < 1e-12:
                    lo = mid
                else:
                    hi = mid
            asymptotic_basin = lo
    else:
        # Silent-flip line: test convergence to p_right -> 1 over long horizon
        lo, hi = 0.0, float(search_ceiling)
        for _ in range(40):
            mid = 0.5 * (lo + hi)
            st = (0.0, 1.0 - mid, mid, 0.0)
            for _ in range(600):
                st = checked_cell_rg_step(st, b, l, f)
            if st[1] > 1.0 - 1e-12:
                lo = mid
            else:
                hi = mid
        asymptotic_basin = lo

    # Operational finite-horizon purity tolerance (parameterized explicitly)
    lo_op, hi_op = 0.0, float(search_ceiling)
    for _ in range(32):
        mid = 0.5 * (lo_op + hi_op)
        st = (0.0, 1.0 - mid, mid, 0.0) if error_mode == "silent_flip" else (0.0, 1.0 - mid, 0.0, mid)
        for _ in range(horizon):
            st = checked_cell_rg_step(st, b, l, f)
        if st[1] > purity_threshold:
            lo_op = mid
        else:
            hi_op = mid

    return {
        "b": int(b),
        "l": int(l),
        "f": float(f),
        "f_c": float(f_c),
        "error_mode": error_mode,
        "jacobian_at_zero": float(f_prime_0),
        "subcritical_f_lt_fc": bool(f < f_c),
        "asymptotic_clean_basin_radius": float(asymptotic_basin),
        "finite_horizon_tolerance": float(lo_op),
        "horizon_generations": int(horizon),
        "purity_threshold": float(purity_threshold),
        "search_ceiling": float(search_ceiling),
    }


def verify_phase8_p08_controls() -> dict[str, Any]:
    """Run all Phase VIII (Reviews IX & X) mathematical controls for P08."""
    # 1. Determinant-1 52x52 upper-bidiagonal Hodge conditioning stress test (IX P08)
    n52 = 52
    faces52 = [[(i, 1)] + ([(i + 1, 1)] * 2 if i < n52 - 1 else []) for i in range(n52)]
    B0_52, B1_52 = build_coboundary_matrices(1, [(0, 0)] * n52, faces52)
    hodge_52 = discrete_hodge_decompose(B0_52, B1_52, np.eye(n52)[0])
    assert hodge_52["dim_grad"] == 0 and hodge_52["dim_curl"] == 52 and hodge_52["dim_harm"] == 0
    assert hodge_52["frac_harm"] == 0.0 and hodge_52["frac_curl"] == 1.0
    assert hodge_52["svd_dim_harm"] == 1
    assert hodge_52["numerical_projection_consistent_with_exact_rank"] is False
    assert hodge_52["exact_projection_fallback_used"] is True

    # 2. Strict weight validation: reject negative / NaN / inf (IX P08)
    rejected_invalid_weights: dict[str, bool] = {}
    for label, bad_w in (
        ("tiny_negative_1e12", [1e-12, -5e-13]),
        ("nan_weight", [float("nan"), 1.0]),
        ("inf_weight", [float("inf"), 1.0]),
        ("all_zero", [0.0, 0.0]),
    ):
        try:
            optimal_list_coverage_arbitrary_demand(bad_w, 1)
            rejected_invalid_weights[label] = False
        except ValueError:
            rejected_invalid_weights[label] = True
    assert all(rejected_invalid_weights.values())

    # 3. Two-triangle mixed cochain (curl vs. harmonic invisibility + constructive rule; X P08)
    edges_fig8 = [(0, 1), (1, 2), (2, 0), (0, 3), (3, 4), (4, 0)]
    B0_f8, _ = build_coboundary_matrices(5, edges_fig8, [])
    a_vec = np.array([1.0, 1.0, 1.0, 0.0, 0.0, 0.0])
    b_vec = np.array([0.0, 0.0, 0.0, 1.0, 1.0, 1.0])
    fig8_cases: list[dict[str, Any]] = []
    for name, checks, c_vec, exp_e in (
        ("first_filled_mixed_a_plus_b", [a_vec], a_vec + b_vec, (3.0, 3.0)),
        ("first_filled_pure_harmonic_b", [a_vec], b_vec, (0.0, 3.0)),
        ("concatenated_walk_a_plus_b_on_a", [a_vec + b_vec], a_vec, (1.5, 1.5)),
        ("both_filled_on_a_plus_b", [a_vec, b_vec], a_vec + b_vec, (6.0, 0.0)),
    ):
        d1_mat = np.vstack(checks)
        dec = discrete_hodge_decompose(B0_f8, d1_mat, c_vec)
        assert abs(dec["energy_curl"] - exp_e[0]) < 1e-12
        assert abs(dec["energy_harm"] - exp_e[1]) < 1e-12
        fig8_cases.append(
            {
                "case": name,
                "audit_values": dec["local_audit_values"],
                "local_audit_alarm": dec["local_audit_alarm"],
                "energy_curl": dec["energy_curl"],
                "energy_harm": dec["energy_harm"],
                "distance_to_gradients": dec["distance_to_gradients"],
            }
        )
    # Constructive face addition: starting with no faces and c = a, adding w = a + b transfers 1.5 to curl
    gain_res = hodge_single_face_energy_gain(B0_f8, np.zeros((0, 6)), a_vec, a_vec + b_vec)
    assert abs(gain_res["energy_transferred_to_curl"] - 1.5) < 1e-12
    assert abs(gain_res["new_harmonic_energy"] - 1.5) < 1e-12

    # 4. Subcritical f = 0.83 on (b=3, l=2): finite 100-gen 99%-purity tolerance vs asymptotic clean basin (X P08)
    f_q = Fraction(83, 100)
    L_q, U_q = Fraction(1, 1000), Fraction(9, 1000)

    def _step_q(t: Fraction) -> Fraction:
        return (1 - f_q) * (1 - (1 - t) ** 6) + f_q * ((1 - (1 - t) ** 2) ** 3)

    drift_L = _step_q(L_q) - L_q
    drift_U = _step_q(U_q) - U_q
    assert drift_L > 0 and drift_U < 0
    rg_audit = checked_cell_asymptotic_vs_finite_horizon_audit(
        3, 2, 0.83, error_mode="ambiguous", horizon=100, purity_threshold=0.99, search_ceiling=0.5
    )
    assert rg_audit["asymptotic_clean_basin_radius"] == 0.0
    assert abs(rg_audit["finite_horizon_tolerance"] - 0.4527770427521318) < 1e-6

    # Pure erasure decay check below transition (e' = [1 - (1 - e)^l]^b = O(e^b))
    e0 = 0.05
    e1 = checked_cell_rg_step((e0, 1.0 - e0, 0.0, 0.0), 3, 2, 0.83)[0]
    assert abs(e1 - ((1.0 - (1.0 - e0) ** 2) ** 3)) < 1e-12 and e1 < e0

    return {
        "det1_52x52_hodge_conditioning": {
            "exact_dim_grad": hodge_52["dim_grad"],
            "exact_dim_curl": hodge_52["dim_curl"],
            "exact_dim_harm": hodge_52["dim_harm"],
            "exact_frac_curl": hodge_52["frac_curl"],
            "exact_frac_harm": hodge_52["frac_harm"],
            "svd_dim_harm": hodge_52["svd_dim_harm"],
            "svd_cutoff_B1": hodge_52["svd_cutoff_B1"],
            "svd_min_singular_B1": hodge_52["svd_min_singular_B1"],
            "numerical_projection_consistent_with_exact_rank": hodge_52["numerical_projection_consistent_with_exact_rank"],
            "exact_projection_fallback_used": hodge_52["exact_projection_fallback_used"],
        },
        "strict_weight_validation_rejected": rejected_invalid_weights,
        "two_triangle_curl_vs_harmonic": {
            "cases": fig8_cases,
            "constructive_add_walk_a_plus_b_to_a": {
                "energy_transferred_to_curl": gain_res["energy_transferred_to_curl"],
                "new_harmonic_energy": gain_res["new_harmonic_energy"],
            },
        },
        "subcritical_f083_b3_l2_basin_vs_tolerance": {
            **rg_audit,
            "exact_drift_at_L_0001": float(drift_L),
            "exact_drift_at_U_0009": float(drift_U),
            "invariant_endemic_interval": [0.001, 0.009],
            "pure_erasure_e0_005_next": float(e1),
        },
    }

