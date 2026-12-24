"""Reusable proof-generativity, Farkas inverse-receiver, and factored-certificate engine (P25; ADR 0226).

Implements:
  1. Standard free/fixed-format MPS parser converting public Netlib/MIPLIB LP files into
     canonical inequality form `A_ub x <= b_ub` (splitting equalities and variable bounds cleanly
     so every constraint row maps directly to a Farkas multiplier coordinate).
  2. Exact Farkas infeasibility certificate extractor via Phase-I LP duals in HiGHS, verified
     independently by residual check (`y >= 0`, `||A^T y||_inf <= tol`, `y^T b < -tol`).
  3. Three inverse receivers on `A x <= b` (`Vol V Ch. 3`):
       - `B_<=` threshold cone reuse (`y^T b' < 0`, `Prop A3`),
       - `B_eq` exact affine equality receiver (`Vol V Thm 3.1`),
       - `D` universal cone-spanning family (`Vol V Thm 3.2`).
  4. Duplicate-free diamond network generator (`Vol V Prop 4.1`: `4n + 1` all-distinct rows,
     `2^n` minimal negative cycles) with:
       - `O(n)` factored provenance circuit (`Eq. 4.1`),
       - `n + 1` affine-basis / single-seed reuse,
       - fresh Bellman-Ford graph-aware shortest-path comparator,
       - fresh HiGHS LP solver comparator.
  5. Coupled proof-carrying section return-map dynamics (`Vol V Eq. 2.5`) and anonymized
     contributor-credit auditor (`P25.md`).
"""

from __future__ import annotations

from collections import Counter, deque
from dataclasses import dataclass
from fractions import Fraction
import hashlib
import hmac
from itertools import product
import math
import pathlib
import re
import time
from typing import Sequence

import numpy as np
from scipy import sparse
from scipy.optimize import linprog, minimize_scalar


@dataclass
class CanonicalLP:
    """Canonical inequality-form LP: `{x in R^n : A x <= b}` (all equalities & bounds expanded)."""
    name: str
    A: sparse.csc_matrix  # shape (m, n)
    b: np.ndarray         # shape (m,)
    c: np.ndarray         # shape (n,)
    row_names: list[str]
    col_names: list[str]


def parse_mps_to_canonical(path: pathlib.Path) -> CanonicalLP:
    """Parse a standard MPS file into canonical `A x <= b` form (ignoring integer markers -> LP relaxation)."""
    name = path.stem
    section = None
    row_types: dict[str, str] = {}
    row_order: list[str] = []
    obj_name: str | None = None

    col_idx: dict[str, int] = {}
    col_names: list[str] = []
    entries: list[tuple[str, int, float]] = []
    rhs_map: dict[str, float] = {}
    rhs_name_chosen: str | None = None
    bounds_lo: dict[int, float] = {}
    bounds_up: dict[int, float] = {}
    bnd_name_chosen: str | None = None
    ranges_map: dict[str, float] = {}
    rng_name_chosen: str | None = None

    with path.open("r", encoding="utf-8", errors="replace") as f:
        for raw in f:
            line = raw.rstrip("\r\n")
            if not line or line.startswith("*"):
                continue
            if not line[0].isspace():
                toks = line.split()
                head = toks[0].upper()
                if head == "NAME":
                    if len(toks) > 1:
                        name = toks[1]
                    section = "NAME"
                elif head in ("ROWS", "COLUMNS", "RHS", "RANGES", "BOUNDS", "ENDATA"):
                    section = head
                    if head == "ENDATA":
                        break
                else:
                    section = head
                continue

            toks = line.split()
            if not toks:
                continue
            if section == "ROWS":
                rtype, rname = toks[0].upper(), toks[1]
                if rtype == "N":
                    if obj_name is None:
                        obj_name = rname
                else:
                    row_types[rname] = rtype
                    row_order.append(rname)
            elif section == "COLUMNS":
                if len(toks) >= 3 and toks[1] == "'MARKER'":
                    continue
                cname = toks[0]
                if cname not in col_idx:
                    col_idx[cname] = len(col_names)
                    col_names.append(cname)
                ci = col_idx[cname]
                i = 1
                while i + 1 < len(toks):
                    rname = toks[i]
                    val = float(toks[i + 1])
                    entries.append((rname, ci, val))
                    i += 2
            elif section == "RHS":
                # Handle optional omitted RHS vector name (2 or 4 tokens vs 3 or 5 tokens)
                if len(toks) % 2 == 1:
                    rvec = toks[0]
                    start = 1
                else:
                    rvec = ""
                    start = 0
                if rhs_name_chosen is None:
                    rhs_name_chosen = rvec
                if rvec != rhs_name_chosen:
                    continue
                i = start
                while i + 1 < len(toks):
                    rhs_map[toks[i]] = float(toks[i + 1])
                    i += 2
            elif section == "RANGES":
                if len(toks) % 2 == 1:
                    rvec = toks[0]
                    start = 1
                else:
                    rvec = ""
                    start = 0
                if rng_name_chosen is None:
                    rng_name_chosen = rvec
                if rvec != rng_name_chosen:
                    continue
                i = start
                while i + 1 < len(toks):
                    ranges_map[toks[i]] = float(toks[i + 1])
                    i += 2
            elif section == "BOUNDS":
                btype = toks[0].upper()
                if btype in ("FR", "MI", "PL", "BV"):
                    # BV/FR/MI/PL may have 3 tokens: btype bnd_name col_name (or 2 if bnd_name omitted)
                    if len(toks) >= 3:
                        bvec, cname = toks[1], toks[2]
                    else:
                        bvec, cname = "", toks[1]
                    val = 0.0
                else:
                    if len(toks) >= 4:
                        bvec, cname, val = toks[1], toks[2], float(toks[3])
                    else:
                        bvec, cname, val = "", toks[1], float(toks[2])
                if bnd_name_chosen is None:
                    bnd_name_chosen = bvec
                if bvec != bnd_name_chosen:
                    continue
                if cname not in col_idx:
                    continue
                ci = col_idx[cname]
                if btype == "LO":
                    bounds_lo[ci] = val
                elif btype == "UP":
                    bounds_up[ci] = val
                elif btype == "FX":
                    bounds_lo[ci] = val
                    bounds_up[ci] = val
                elif btype == "FR":
                    bounds_lo[ci] = -math.inf
                    bounds_up[ci] = math.inf
                elif btype == "MI":
                    bounds_lo[ci] = -math.inf
                elif btype == "PL":
                    bounds_up[ci] = math.inf
                elif btype == "BV":
                    bounds_lo[ci] = 0.0
                    bounds_up[ci] = 1.0
                elif btype == "LI":
                    bounds_lo[ci] = val
                elif btype == "UI":
                    bounds_up[ci] = val

    n = len(col_names)
    c = np.zeros(n, dtype=float)
    row_to_idx = {rn: i for i, rn in enumerate(row_order)}
    raw_rows: list[list[tuple[int, float]]] = [[] for _ in row_order]
    for rname, ci, val in entries:
        if rname == obj_name:
            c[ci] += val
        elif rname in row_to_idx:
            raw_rows[row_to_idx[rname]].append((ci, val))

    # Build canonical A x <= b
    data: list[float] = []
    rows_i: list[int] = []
    cols_j: list[int] = []
    b_list: list[float] = []
    out_names: list[str] = []

    def add_row(terms: list[tuple[int, float]], rhs_val: float, rlabel: str, sign: float = 1.0) -> None:
        r_idx = len(b_list)
        for ci, val in terms:
            if val != 0.0:
                rows_i.append(r_idx)
                cols_j.append(ci)
                data.append(sign * val)
        b_list.append(sign * rhs_val)
        out_names.append(rlabel)

    for i, rname in enumerate(row_order):
        rtype = row_types[rname]
        rhs = rhs_map.get(rname, 0.0)
        terms = raw_rows[i]
        if rtype == "L":
            add_row(terms, rhs, f"{rname}_le", +1.0)
            if rname in ranges_map:
                add_row(terms, rhs - abs(ranges_map[rname]), f"{rname}_rng_ge", -1.0)
        elif rtype == "G":
            add_row(terms, rhs, f"{rname}_ge", -1.0)
            if rname in ranges_map:
                add_row(terms, rhs + abs(ranges_map[rname]), f"{rname}_rng_le", +1.0)
        elif rtype == "E":
            if rname in ranges_map:
                rg = ranges_map[rname]
                if rg >= 0:
                    add_row(terms, rhs + rg, f"{rname}_eq_u", +1.0)
                    add_row(terms, rhs, f"{rname}_eq_l", -1.0)
                else:
                    add_row(terms, rhs, f"{rname}_eq_u", +1.0)
                    add_row(terms, rhs + rg, f"{rname}_eq_l", -1.0)
            else:
                add_row(terms, rhs, f"{rname}_eq+", +1.0)
                add_row(terms, rhs, f"{rname}_eq-", -1.0)

    # Default MPS variable bounds: 0 <= x_j < +inf unless overridden
    for ci, cname in enumerate(col_names):
        lo = bounds_lo.get(ci, 0.0)
        up = bounds_up.get(ci, math.inf)
        if math.isfinite(lo):
            add_row([(ci, 1.0)], lo, f"bnd_lo_{cname}", -1.0)
        if math.isfinite(up):
            add_row([(ci, 1.0)], up, f"bnd_up_{cname}", +1.0)

    A = sparse.csc_matrix((data, (rows_i, cols_j)), shape=(len(b_list), n))
    return CanonicalLP(name=name, A=A, b=np.array(b_list, dtype=float), c=c, row_names=out_names, col_names=col_names)


def _to_exact_fraction(v: object) -> Fraction:
    """Convert `Fraction`, Python `int`, `np.integer`, or finite float to exact `Fraction`.

    NEVER casts Python `int` or `np.integer` through `float`, avoiding 53-bit precision loss
    on large integers such as `2**54 - 1`.
    """
    if isinstance(v, Fraction):
        return v
    if isinstance(v, (int, np.integer)):
        return Fraction(int(v))
    if isinstance(v, (float, np.floating)):
        fv = float(v)
        if not math.isfinite(fv):
            raise ValueError(f"Non-finite numeric value in exact verifier: {v}")
        return Fraction(fv)
    return Fraction(v)  # type: ignore[arg-type]


class BoundFarkasArray(np.ndarray):
    """`np.ndarray` subclass carrying the constraint matrix `A` against which the ray was certified."""

    _bound_A: sparse.spmatrix | np.ndarray | None = None

    def __new__(cls, input_array: np.ndarray, bound_A: sparse.spmatrix | np.ndarray | None = None):
        obj = np.asarray(input_array, dtype=float).view(cls)
        obj._bound_A = bound_A
        return obj

    def __array_finalize__(self, obj) -> None:
        if obj is None:
            return
        self._bound_A = getattr(obj, "_bound_A", None)


def check_lp_feasibility(
    A: sparse.csc_matrix | np.ndarray,
    b: np.ndarray,
    radius_l1: float | None = None,
) -> tuple[bool, float]:
    """Check feasibility of `A x <= b` (optionally subject to `||x||_1 <= radius_l1`) using HiGHS.

    Applies positive row-infinity-norm scaling on nonzero rows of `(A, b)` before calling HiGHS
    so extreme tiny/large row scales (e.g. `1e-10 * x <= -1`) are never silently dropped by
    HiGHS's `small_matrix_value` threshold.
    When `radius_l1` is finite, enforces `sum_j |x_j| <= radius_l1` explicitly via split
    nonnegative variables `x = u - v`, `u, v >= 0`, `sum(u + v) <= radius_l1` so the fallback
    solver obeys the exact same domain as radius-certified Farkas checks.
    Returns `(feasible, elapsed_sec)`.
    """
    A_csc = A.tocsc() if sparse.issparse(A) else sparse.csc_matrix(np.asarray(A, dtype=float))
    b_arr = np.asarray(b, dtype=float)
    m, n = A_csc.shape
    t0 = time.perf_counter()

    # Exact positive row normalization preserves {x : A x <= b} identically while preventing
    # HiGHS small_matrix_value truncation on tiny nonzero rows like 1e-10 * x <= -1.
    row_max = np.asarray(np.abs(A_csc).max(axis=1).toarray()).ravel() if m > 0 else np.zeros(0)
    needs_scale = bool(m > 0 and np.any((row_max > 0.0) & ((row_max < 1e-6) | (row_max > 1e6))))
    if needs_scale:
        inv_scale = np.where((row_max > 0.0) & ((row_max < 1e-6) | (row_max > 1e6)), 1.0 / np.where(row_max > 0.0, row_max, 1.0), 1.0)
        A_use = sparse.diags(inv_scale) @ A_csc
        b_use = b_arr * inv_scale
    else:
        A_use = A_csc
        b_use = b_arr

    if radius_l1 is None:
        res = linprog(c=np.zeros(n), A_ub=A_use, b_ub=b_use, bounds=(None, None), method="highs")
    else:
        if radius_l1 < 0.0:
            raise ValueError(f"radius_l1 must be nonnegative, got {radius_l1}")
        ones_row = sparse.csc_matrix(np.ones((1, 2 * n), dtype=float))
        A_split = sparse.vstack([sparse.hstack([A_use, -A_use], format="csc"), ones_row], format="csc")
        b_split = np.concatenate([b_use, np.array([float(radius_l1)], dtype=float)])
        res = linprog(
            c=np.zeros(2 * n),
            A_ub=A_split,
            b_ub=b_split,
            bounds=(0.0, None),
            method="highs",
        )
    dt = time.perf_counter() - t0
    return (res.status == 0), dt


def extract_farkas_certificate(
    A: sparse.csc_matrix,
    b: np.ndarray,
    tol: float = 1e-8,
    radius_l1: float | None = None,
) -> tuple[np.ndarray | None, float, dict]:
    """Extract an independently verified Farkas ray `y >= 0, A^T y = 0, y^T b < 0` via Phase-I HiGHS.

    Solves:  min  t   s.t.  A x - t * 1 <= b,  t >= 0, x free (or `||x||_1 <= radius_l1`).
    If optimal t* > tol, the dual multipliers `y = -res.ineqlin.marginals` satisfy:
      y >= 0,  A^T y = 0,  sum(y) = 1,  y^T b = -t* < 0.
    Returns `(y_bound, elapsed_sec, diagnostics)` where `y_bound` is a `BoundFarkasArray`
    bound to `A` (preserving `A` across `.reshape(...)`).
    """
    m, n = A.shape
    t0 = time.perf_counter()
    if radius_l1 is None:
        ones_col = sparse.csc_matrix(-np.ones((m, 1), dtype=float))
        A_p1 = sparse.hstack([A, ones_col], format="csc")
        c_p1 = np.zeros(n + 1, dtype=float)
        c_p1[-1] = 1.0
        bounds = [(None, None)] * n + [(0.0, None)]
        b_p1 = b
    else:
        if radius_l1 < 0.0:
            raise ValueError(f"radius_l1 must be nonnegative, got {radius_l1}")
        A_csc = A.tocsc() if sparse.issparse(A) else sparse.csc_matrix(A)
        ones_col = sparse.csc_matrix(-np.ones((m, 1), dtype=float))
        top = sparse.hstack([A_csc, -A_csc, ones_col], format="csc")
        bot = sparse.csc_matrix(np.concatenate([np.ones(2 * n, dtype=float), np.array([0.0])])[None, :])
        A_p1 = sparse.vstack([top, bot], format="csc")
        c_p1 = np.zeros(2 * n + 1, dtype=float)
        c_p1[-1] = 1.0
        bounds = [(0.0, None)] * (2 * n + 1)
        b_p1 = np.concatenate([np.asarray(b, dtype=float), np.array([float(radius_l1)], dtype=float)])

    res = linprog(c=c_p1, A_ub=A_p1, b_ub=b_p1, bounds=bounds, method="highs")
    dt = time.perf_counter() - t0

    if res.status != 0 or res.fun is None or res.fun <= tol:
        return None, dt, {"feasible": True, "t_opt": float(res.fun) if res.fun is not None else 0.0}

    y = -np.asarray(res.ineqlin.marginals[:m], dtype=float)
    y = np.maximum(y, 0.0)
    # Normalize so y^T b = -1 if strictly negative (when radius_l1 is None) or margin = -1
    yb = float(y @ b)
    if radius_l1 is None:
        if yb >= -tol:
            return None, dt, {"feasible": False, "error": "dual_extraction_failed", "yb": yb}
        y = y / (-yb)
        dual_res = float(np.max(np.abs(A.T @ y)))
        min_y = float(np.min(y))
        yb_norm = float(y @ b)
        verified = (min_y >= -tol) and (dual_res <= 1e-6) and (yb_norm <= -1.0 + 1e-5)
    else:
        dual_res = float(np.max(np.abs(A.T @ y)))
        margin = yb + dual_res * float(radius_l1)
        if margin >= -tol:
            return None, dt, {"feasible": False, "error": "bounded_dual_extraction_failed", "margin": margin}
        y = y / (-margin)
        dual_res = float(np.max(np.abs(A.T @ y)))
        min_y = float(np.min(y))
        yb_norm = float(y @ b)
        verified = (min_y >= -tol) and (yb_norm + dual_res * float(radius_l1) <= -1.0 + 1e-5)

    out_y = BoundFarkasArray(y, bound_A=A) if verified else None
    return out_y, dt, {
        "feasible": False,
        "verified": verified,
        "dual_residual_inf": dual_res,
        "min_y": min_y,
        "yb": yb_norm,
        "nnz_y": int(np.sum(y > 1e-10)),
    }


def detect_paired_equality_rows(lp: CanonicalLP, tol: float = 1e-12) -> dict:
    """Detect all exact negatively proportional row pairs and antiparallel equality/range pairs (P25-1).

    Uses exact rational row normalization (NO rounded float keys and NO greedy pair dropping for
    2-row conflict scanning) so EVERY negatively proportional pair `A_i / s_i + A_j / s_j == 0`
    (`s_i, s_j > 0`) is captured by the trivial 2-row baseline (including `WOODINFE`'s 2-row ray!).

    Returns:
      - `eq_pairs`: exact equality constraints `a^T x = rhs` (`A_i == -A_j`, `b_i + b_j == 0`).
      - `range_pairs`: ranged constraints `l <= a^T x <= u` (`A_i == -A_j`, `b_i + b_j > 0`).
      - `all_antiparallel_pairs`: unit-antiparallel pairs `eq_pairs + range_pairs`.
      - `neg_proportional_groups`: list of `(pos_rows, neg_rows)` where each entry is
        `(row_idx, abs_scale_Fraction)` sharing an identical exact rational direction key.
      - `all_neg_proportional_pairs`: all exact negatively proportional pairs
        `(i, j, scale_i, scale_j)` without greedy omission.
      - `logical_non_bnd_constraints` / `logical_multivar_constraints`: consistent perturbation groups.
    """
    m = lp.A.shape[0]
    A_csr = lp.A.tocsr()

    def _exact_row_entries(r_idx: int) -> list[tuple[int, Fraction]]:
        start, end = A_csr.indptr[r_idx], A_csr.indptr[r_idx + 1]
        entries: list[tuple[int, Fraction]] = []
        for p in range(start, end):
            val = _to_exact_fraction(A_csr.data[p])
            if val != 0:
                entries.append((int(A_csr.indices[p]), val))
        entries.sort()
        return entries

    # Exact rational normalized direction groups (captures ALL negatively proportional rows!)
    dir_pos: dict[tuple[tuple[int, Fraction], ...], list[tuple[int, Fraction]]] = {}
    dir_neg: dict[tuple[tuple[int, Fraction], ...], list[tuple[int, Fraction]]] = {}
    exact_sig_to_rows: dict[tuple[tuple[int, Fraction], ...], list[int]] = {}
    row_entries_cache: list[list[tuple[int, Fraction]]] = []

    for i in range(m):
        entries = _exact_row_entries(i)
        row_entries_cache.append(entries)
        if not entries:
            continue
        exact_sig = tuple(entries)
        exact_sig_to_rows.setdefault(exact_sig, []).append(i)
        first_val = entries[0][1]
        scale = abs(first_val)
        canon_key = tuple((col, val / first_val) for col, val in entries)
        if first_val > 0:
            dir_pos.setdefault(canon_key, []).append((i, scale))
        else:
            dir_neg.setdefault(canon_key, []).append((i, scale))

    neg_proportional_groups: list[tuple[list[tuple[int, Fraction]], list[tuple[int, Fraction]]]] = []
    all_neg_proportional_pairs: list[tuple[int, int, Fraction, Fraction]] = []
    for key, pos_list in dir_pos.items():
        neg_list = dir_neg.get(key)
        if neg_list:
            neg_proportional_groups.append((pos_list, neg_list))
            for i_pos, s_pos in pos_list:
                for j_neg, s_neg in neg_list:
                    all_neg_proportional_pairs.append((i_pos, j_neg, s_pos, s_neg))

    def _neg_exact_sig(entries: list[tuple[int, Fraction]]) -> tuple[tuple[int, Fraction], ...]:
        return tuple((col, -val) for col, val in entries)

    used_pair: set[int] = set()
    eq_pairs: list[tuple[int, int]] = []
    range_pairs: list[tuple[int, int]] = []
    name_to_idx = {rn: i for i, rn in enumerate(lp.row_names)}

    # Pass 1: explicit named equality / range pairs (_eq+/_eq-, _eq_u/_eq_l, _le/_rng_ge, _ge/_rng_le)
    for i, rn in enumerate(lp.row_names):
        if i in used_pair:
            continue
        mate_name = None
        if rn.endswith("_eq+"):
            mate_name = rn[:-4] + "_eq-"
        elif rn.endswith("_eq_u"):
            mate_name = rn[:-5] + "_eq_l"
        elif rn.endswith("_le") and (rn[:-3] + "_rng_ge") in name_to_idx:
            mate_name = rn[:-3] + "_rng_ge"
        elif rn.endswith("_ge") and (rn[:-3] + "_rng_le") in name_to_idx:
            mate_name = rn[:-3] + "_rng_le"
        if mate_name is not None and mate_name in name_to_idx:
            j = name_to_idx[mate_name]
            if j != i and j not in used_pair:
                if tuple(row_entries_cache[i]) == _neg_exact_sig(row_entries_cache[j]):
                    used_pair.add(i)
                    used_pair.add(j)
                    if abs(float(lp.b[i] + lp.b[j])) <= tol:
                        eq_pairs.append((i, j))
                    else:
                        range_pairs.append((i, j))

    # Pass 2: remaining exact unit-antiparallel rows (including FX bounds bnd_lo / bnd_up)
    for i in range(m):
        if i in used_pair or not row_entries_cache[i]:
            continue
        neg_sig = _neg_exact_sig(row_entries_cache[i])
        for j in exact_sig_to_rows.get(neg_sig, []):
            if j > i and j not in used_pair:
                used_pair.add(i)
                used_pair.add(j)
                if abs(float(lp.b[i] + lp.b[j])) <= tol:
                    eq_pairs.append((i, j))
                else:
                    range_pairs.append((i, j))
                break

    pair_lookup: dict[int, tuple[str, int, int]] = {}
    for i, j in eq_pairs:
        pair_lookup[i] = ("eq", i, j)
        pair_lookup[j] = ("eq", i, j)
    for i, j in range_pairs:
        pair_lookup[i] = ("range", i, j)
        pair_lookup[j] = ("range", i, j)

    # Logical non-bound constraints (each equality/range pair counted ONCE)
    logical_non_bnd: list[tuple[str, int, int]] = []
    logical_multivar: list[tuple[str, int, int]] = []
    seen_logical: set[int] = set()
    for i, rn in enumerate(lp.row_names):
        if i in seen_logical or rn.startswith("bnd_"):
            continue
        row_nnz = int(A_csr.indptr[i + 1] - A_csr.indptr[i])
        if i in pair_lookup:
            kind, p_i, p_j = pair_lookup[i]
            if lp.row_names[p_j].startswith("bnd_") or lp.row_names[p_i].startswith("bnd_"):
                seen_logical.add(i)
                logical_non_bnd.append(("ineq", i, -1))
            else:
                seen_logical.add(p_i)
                seen_logical.add(p_j)
                logical_non_bnd.append((kind, p_i, p_j))
                if row_nnz >= 2:
                    logical_multivar.append((kind, p_i, p_j))
        else:
            seen_logical.add(i)
            logical_non_bnd.append(("ineq", i, -1))
            if row_nnz >= 2:
                logical_multivar.append(("ineq", i, -1))

    return {
        "eq_pairs": eq_pairs,
        "range_pairs": range_pairs,
        "all_antiparallel_pairs": eq_pairs + range_pairs,
        "neg_proportional_groups": neg_proportional_groups,
        "all_neg_proportional_pairs": all_neg_proportional_pairs,
        "logical_non_bnd_constraints": logical_non_bnd,
        "logical_multivar_constraints": logical_multivar,
    }


def scan_exact_2row_proportional_conflicts(
    b: Sequence[Fraction | int | float] | np.ndarray,
    neg_proportional_groups: Sequence[tuple[Sequence[tuple[int, Fraction]], Sequence[tuple[int, Fraction]]]],
) -> tuple[bool, list[tuple[int, int, Fraction]]]:
    """Exact rational scan over ALL negatively proportional row groups (2-row Farkas baseline).

    For each normalized direction group `(pos_list, neg_list)` where `A_i / s_i + A_j / s_j == 0`
    identically in `Fraction`, detects a genuine 2-row contradiction iff:
        `min_{i in pos_list} (b_i / s_i) + min_{j in neg_list} (b_j / s_j) < 0`.
    Returns `(has_conflict, list_of_(i_min, j_min, exact_margin))`.
    """
    conflicts: list[tuple[int, int, Fraction]] = []
    for pos_list, neg_list in neg_proportional_groups:
        best_pos_i, best_pos_val = -1, None
        for i_pos, s_pos in pos_list:
            v = _to_exact_fraction(b[i_pos]) / s_pos
            if best_pos_val is None or v < best_pos_val:
                best_pos_val = v
                best_pos_i = i_pos
        best_neg_j, best_neg_val = -1, None
        for j_neg, s_neg in neg_list:
            v = _to_exact_fraction(b[j_neg]) / s_neg
            if best_neg_val is None or v < best_neg_val:
                best_neg_val = v
                best_neg_j = j_neg
        assert best_pos_val is not None and best_neg_val is not None
        margin = best_pos_val + best_neg_val
        if margin < 0:
            conflicts.append((best_pos_i, best_neg_j, margin))
    return (len(conflicts) > 0), conflicts


def count_antiparallel_self_contradictions(
    b: np.ndarray,
    antiparallel_pairs: Sequence[tuple],
    tol: float = 1e-12,
) -> int:
    """Exact rational 2-row negatively proportional contradiction counter.

    Supports both unscaled pairs `(i, j)` (`A_i == -A_j`) and exact scaled pairs
    `(i, j, scale_i, scale_j)` (`A_i / scale_i == -A_j / scale_j`).
    """
    cnt = 0
    for item in antiparallel_pairs:
        if len(item) == 2:
            i, j = item
            if _to_exact_fraction(b[i]) + _to_exact_fraction(b[j]) < 0:
                cnt += 1
        else:
            i, j, si, sj = item
            if (_to_exact_fraction(b[i]) / si) + (_to_exact_fraction(b[j]) / sj) < 0:
                cnt += 1
    return cnt


def _extract_exact_matrix_rows(
    A: sparse.spmatrix | np.ndarray | Sequence[Sequence[Fraction | int | float]],
    row_subset: Sequence[int] | None = None,
    reject_duplicate_coords: bool = False,
) -> tuple[int, int, dict[int, dict[int, Fraction]], bool]:
    """Extract exact `Fraction` row maps `{row_idx: {col_idx: Fraction}}` from sparse or dense `A`.

    CRITICAL SOUNDNESS INVARIANTS (Review IX / R57):
      - NEVER converts exact Python `int`, `np.integer`, or `Fraction` entries through `float`.
      - NEVER calls `.tocsr()` / `.tocsc()` / `.sum_duplicates()` in float64 on a COO/CSR/CSC
        matrix before rationalizing (avoiding catastrophic duplicate cancellation such as
        `(2^54, 1.0, -2^54)` collapsing to `0.0`!).
      - Sums duplicate sparse coordinates strictly in exact `Fraction` arithmetic (or raises
        `ValueError` when `reject_duplicate_coords=True`).
    Returns `(m, n, exact_rows_dict, had_duplicate_coords)`.
    """
    subset_set = set(int(r) for r in row_subset) if row_subset is not None else None
    had_dups = False
    rows: dict[int, dict[int, Fraction]] = {}

    def _accum(r: int, c: int, raw_v: object) -> None:
        nonlocal had_dups
        if subset_set is not None and r not in subset_set:
            return
        fv = _to_exact_fraction(raw_v)
        rmap = rows.setdefault(r, {})
        if c in rmap:
            had_dups = True
            if reject_duplicate_coords:
                raise ValueError(f"Duplicate sparse coordinate ({r}, {c}) rejected in exact mode")
            rmap[c] = rmap[c] + fv
        else:
            rmap[c] = fv

    if sparse.issparse(A):
        m, n = A.shape
        fmt = A.format
        if fmt == "coo":
            for r_i, c_i, val in zip(A.row, A.col, A.data):
                _accum(int(r_i), int(c_i), val)
        elif fmt == "csr":
            iter_rows = sorted(subset_set) if subset_set is not None else range(m)
            for r_i in iter_rows:
                start, end = int(A.indptr[r_i]), int(A.indptr[r_i + 1])
                for p in range(start, end):
                    _accum(r_i, int(A.indices[p]), A.data[p])
        elif fmt == "csc":
            for c_i in range(n):
                start, end = int(A.indptr[c_i]), int(A.indptr[c_i + 1])
                for p in range(start, end):
                    _accum(int(A.indices[p]), c_i, A.data[p])
        else:
            A_coo = A.tocoo()
            for r_i, c_i, val in zip(A_coo.row, A_coo.col, A_coo.data):
                _accum(int(r_i), int(c_i), val)
    else:
        m = len(A)
        n = len(A[0]) if m > 0 else 0
        iter_rows = sorted(subset_set) if subset_set is not None else range(m)
        for r_i in iter_rows:
            row_i = A[r_i]
            for c_i in range(n):
                val = row_i[c_i]
                if val != 0:
                    _accum(r_i, c_i, val)

    # Prune exact cancellations to zero AFTER all exact coordinate additions complete
    for r_i in list(rows.keys()):
        cleaned = {c_i: v for c_i, v in rows[r_i].items() if v != 0}
        if cleaned:
            rows[r_i] = cleaned
        else:
            rows.pop(r_i, None)
    return int(m), int(n), rows, had_dups


def _exact_matrix_fingerprint(
    m: int,
    n: int,
    exact_rows: dict[int, dict[int, Fraction]],
) -> str:
    """Canonical SHA-256 fingerprint of exact rational matrix `(m, n, rows)` invariant under encoding."""
    h = hashlib.sha256()
    h.update(f"{m}x{n}:".encode("ascii"))
    for r_i in sorted(exact_rows.keys()):
        for c_i, val in sorted(exact_rows[r_i].items()):
            h.update(f"{r_i},{c_i}={val.numerator}/{val.denominator};".encode("ascii"))
    return h.hexdigest()


def verify_farkas_exact_rational(
    A: sparse.spmatrix | np.ndarray | Sequence[Sequence[Fraction | int | float]],
    b: Sequence[Fraction | int | float] | np.ndarray,
    y: Sequence[Fraction | int | float] | np.ndarray,
    radius_l1: Fraction | int | float | None = None,
    reject_duplicate_coords: bool = False,
) -> dict:
    """Exact rational Farkas certificate verifier (R57; Lean `farkas_radius_certified_infeasibility`).

    Preserves exact Python `int`, `np.integer`, and `fractions.Fraction` values throughout
    `A`, `b`, `y`, and `radius_l1` (NEVER casting integers through binary64 `float` and NEVER
    compressing duplicate sparse COO/CSR/CSC entries in float64!).
    Verifies:
      1. `y_i >= 0` for all `i`,
      2. `eps_inf = max_j | (A^T y)_j |` and `eps_l1 = sum_j | (A^T y)_j |` in exact `Fraction`,
      3. If `radius_l1 is None` (unrestricted `x in R^n`): requires exact annihilation `eps_inf == 0`
         and strict negativity `y^T b < 0`.
      4. If `radius_l1 is not None` (`||x||_1 <= R`): requires `y^T b + eps_inf * R < 0`
         in exact `Fraction` arithmetic (and also reports the box bound `y^T b + eps_l1 * R`).
    """
    y_q = [_to_exact_fraction(v) for v in y]
    nz_rows = [i for i, yi in enumerate(y_q) if yi != 0]
    m, n, exact_rows, had_dups = _extract_exact_matrix_rows(
        A, row_subset=nz_rows, reject_duplicate_coords=reject_duplicate_coords
    )
    if len(y_q) != m or len(b) != m:
        raise ValueError(f"Dimension mismatch: A has {m} rows, len(y)={len(y_q)}, len(b)={len(b)}")
    nonneg = all(v >= 0 for v in y_q)

    at_y_map: dict[int, Fraction] = {}
    yb_q = Fraction(0)
    for i in nz_rows:
        yi = y_q[i]
        bi = _to_exact_fraction(b[i])
        yb_q += yi * bi
        for col, aval in exact_rows.get(i, {}).items():
            at_y_map[col] = at_y_map.get(col, Fraction(0)) + yi * aval

    dual_res_q = max((abs(v) for v in at_y_map.values()), default=Fraction(0))
    dual_res_l1_q = sum((abs(v) for v in at_y_map.values()), Fraction(0))
    exact_annihilator = (dual_res_q == 0)
    if radius_l1 is None:
        certified = bool(nonneg and exact_annihilator and yb_q < 0)
        margin_q = yb_q
        margin_l1_q = yb_q
    else:
        R_q = _to_exact_fraction(radius_l1)
        if R_q < 0:
            raise ValueError(f"radius_l1 must be nonnegative; got {radius_l1}")
        margin_q = yb_q + dual_res_q * R_q
        margin_l1_q = yb_q + dual_res_l1_q * R_q
        certified = bool(nonneg and margin_q < 0)
    return {
        "certified": certified,
        "valid": certified,
        "nonneg": nonneg,
        "exact_annihilator": exact_annihilator,
        "dual_residual_exact": dual_res_q,
        "dual_residual_l1_exact": dual_res_l1_q,
        "dual_residual_inf": float(dual_res_q),
        "yb_exact": yb_q,
        "yb": float(yb_q),
        "certified_margin_exact": margin_q,
        "certified_margin_l1_box_exact": margin_l1_q,
        "certified_margin": float(margin_q),
        "radius_l1": None if radius_l1 is None else float(radius_l1),
        "had_duplicate_sparse_coords": bool(had_dups),
    }


@dataclass
class ExactRationalFarkasRay:
    """Sparse exact-rational Farkas ray certified to satisfy `y >= 0` and `A^T y == 0` identically."""
    support: tuple[int, ...]
    weights: tuple[Fraction, ...]
    nnz: int
    dual_residual_exact: Fraction = Fraction(0)
    matrix_fingerprint: str | None = None
    m_rows: int | None = None
    verified_against_original_A: bool = True


def refine_farkas_exact_rational(
    A: sparse.spmatrix | np.ndarray | Sequence[Sequence[Fraction | int | float]],
    b: Sequence[Fraction | int | float] | np.ndarray,
    y_float: np.ndarray | Sequence[Fraction | int | float],
    max_support: int = 180,
    reject_duplicate_coords: bool = False,
) -> tuple[ExactRationalFarkasRay | None, float]:
    """Refine a float64 HiGHS Farkas ray into a sparse exact-rational Farkas ray satisfying
    `y >= 0`, `A^T y == 0` identically in `fractions.Fraction`, and `y^T b < 0` against the
    EXACT original matrix `A` and exact original seed RHS `b`.

    Preserves exact `int` / `np.integer` / `Fraction` entries in `A` and `b` (never casting
    through binary64 `float` and never rounding duplicate COO entries!).
    Returns `(exact_ray, elapsed_sec)`.
    """
    t0 = time.perf_counter()
    y_arr = np.asarray([float(v) for v in y_float], dtype=float)
    supp = np.where(y_arr > 1e-10)[0]
    k = int(len(supp))
    if k == 0 or k > max_support:
        return None, time.perf_counter() - t0

    supp_list = [int(i) for i in supp]
    m_rows, n_cols, sub_rows, _ = _extract_exact_matrix_rows(
        A, row_subset=supp_list, reject_duplicate_coords=reject_duplicate_coords
    )
    act_cols_set: set[int] = set()
    for r_i in supp_list:
        act_cols_set.update(sub_rows.get(r_i, {}).keys())
    act_cols = sorted(act_cols_set)
    c = len(act_cols)
    if c == 0:
        # All support rows of A are identically zero -> any nonnegative y with y^T b < 0 annihilates A^T!
        y_sub = [_to_exact_fraction(y_float[r_i]) for r_i in supp_list]
        nz_pairs = [(supp_list[i], y_sub[i]) for i in range(k) if y_sub[i] > 0]
        if not nz_pairs:
            return None, time.perf_counter() - t0
        yb_q = sum((yv * _to_exact_fraction(b[r_idx]) for r_idx, yv in nz_pairs), Fraction(0))
        if yb_q >= 0:
            return None, time.perf_counter() - t0
        ray = ExactRationalFarkasRay(
            support=tuple(r_idx for r_idx, _ in nz_pairs),
            weights=tuple(yv for _, yv in nz_pairs),
            nnz=len(nz_pairs),
            dual_residual_exact=Fraction(0),
            matrix_fingerprint=_exact_matrix_fingerprint(m_rows, n_cols, sub_rows),
            m_rows=m_rows,
            verified_against_original_A=True,
        )
        return ray, time.perf_counter() - t0

    col_to_loc = {col: idx for idx, col in enumerate(act_cols)}

    # Sparse exact-rational RREF on M = A_sub^T (shape c x k) using exact Fraction entries (ZERO float casts!)
    M_rows: list[dict[int, Fraction]] = [{} for _ in range(c)]
    for r_loc, r_orig in enumerate(supp_list):
        for col_orig, val in sub_rows.get(r_orig, {}).items():
            if val != 0:
                M_rows[col_to_loc[col_orig]][r_loc] = val

    piv_cols: list[tuple[int, int]] = []
    row = 0
    for col in range(k):
        piv = None
        piv_len = 10**9
        for r in range(row, c):
            if col in M_rows[r]:
                ln = len(M_rows[r])
                if ln < piv_len:
                    piv_len = ln
                    piv = r
                    if ln <= 2:
                        break
        if piv is None:
            continue
        if piv != row:
            M_rows[row], M_rows[piv] = M_rows[piv], M_rows[row]
        pv = M_rows[row][col]
        if pv != 1:
            M_rows[row] = {j: v / pv for j, v in M_rows[row].items()}
        piv_row = M_rows[row]
        for r in range(c):
            if r != row and col in M_rows[r]:
                fac = M_rows[r].pop(col)
                target_r = M_rows[r]
                for j, pv_j in piv_row.items():
                    if j == col:
                        continue
                    nv = target_r.get(j, Fraction(0)) - fac * pv_j
                    if nv == 0:
                        target_r.pop(j, None)
                    else:
                        target_r[j] = nv
        piv_cols.append((row, col))
        row += 1
        if row == c:
            break

    piv_set = {col for _, col in piv_cols}
    free_cols = [j for j in range(k) if j not in piv_set]
    if not free_cols:
        return None, time.perf_counter() - t0

    y_sub = [Fraction(0)] * k
    if len(free_cols) == 1:
        y_sub[free_cols[0]] = Fraction(1)
    else:
        for fc in free_cols:
            y_sub[fc] = _to_exact_fraction(y_float[supp_list[fc]]).limit_denominator(10**6)
    for r, pc in piv_cols:
        acc = Fraction(0)
        for fc in free_cols:
            coeff = M_rows[r].get(fc)
            if coeff is not None:
                acc += coeff * y_sub[fc]
        y_sub[pc] = -acc

    if all(v <= 0 for v in y_sub):
        y_sub = [-v for v in y_sub]
    if any(v < 0 for v in y_sub) or all(v == 0 for v in y_sub):
        return None, time.perf_counter() - t0

    nz_pairs = [(supp_list[i], y_sub[i]) for i in range(k) if y_sub[i] > 0]
    if not nz_pairs:
        return None, time.perf_counter() - t0

    # Independent EXACT verification of y >= 0, A^T y == 0, AND y^T b < 0 directly on original A & b!
    nz_support = [r_idx for r_idx, _ in nz_pairs]
    _, _, orig_rows, _ = _extract_exact_matrix_rows(
        A, row_subset=nz_support, reject_duplicate_coords=reject_duplicate_coords
    )
    at_y: dict[int, Fraction] = {}
    yb_q = Fraction(0)
    for r_idx, yv in nz_pairs:
        if yv < 0:
            return None, time.perf_counter() - t0
        yb_q += yv * _to_exact_fraction(b[r_idx])
        for col_j, aval in orig_rows.get(r_idx, {}).items():
            at_y[col_j] = at_y.get(col_j, Fraction(0)) + yv * aval
    if any(v != 0 for v in at_y.values()) or yb_q >= 0:
        return None, time.perf_counter() - t0

    ray = ExactRationalFarkasRay(
        support=tuple(r_idx for r_idx, _ in nz_pairs),
        weights=tuple(yv for _, yv in nz_pairs),
        nnz=len(nz_pairs),
        dual_residual_exact=Fraction(0),
        matrix_fingerprint=_exact_matrix_fingerprint(m_rows, n_cols, orig_rows),
        m_rows=m_rows,
        verified_against_original_A=True,
    )
    return ray, time.perf_counter() - t0


def admit_farkas_ray_to_cache(
    cache: list[ExactRationalFarkasRay],
    A: sparse.spmatrix | np.ndarray | Sequence[Sequence[Fraction | int | float]],
    b_seed: Sequence[Fraction | int | float] | np.ndarray,
    y_candidate: ExactRationalFarkasRay | Sequence[Fraction | int | float] | np.ndarray,
    reject_duplicate_coords: bool = False,
) -> tuple[bool, ExactRationalFarkasRay | None, dict]:
    """Strictly validate a candidate Farkas ray against the EXACT original matrix `A` and seed `b_seed`
    BEFORE admitting it to `cache`.

    Enforces `y >= 0`, `A^T y == 0` identically in `Fraction`, and `y^T b_seed < 0` on original `(A, b_seed)`.
    Rejects any ray with nonzero `v = A^T y` (blocking the universal `x = -v, b' = A x` shift attack)
    and any ray failing strict seed negativity.
    """
    m = A.shape[0] if (sparse.issparse(A) or isinstance(A, np.ndarray)) else len(A)
    if isinstance(y_candidate, ExactRationalFarkasRay):
        y_full = [Fraction(0)] * m
        for r_idx, w in zip(y_candidate.support, y_candidate.weights):
            if r_idx < 0 or r_idx >= m:
                return False, None, {"certified": False, "reason": "support_index_out_of_range"}
            y_full[r_idx] += _to_exact_fraction(w)
    else:
        y_full = [_to_exact_fraction(v) for v in y_candidate]

    ver = verify_farkas_exact_rational(
        A, b_seed, y_full, radius_l1=None, reject_duplicate_coords=reject_duplicate_coords
    )
    if not ver["certified"]:
        return False, None, ver

    nz_pairs = [(i, v) for i, v in enumerate(y_full) if v > 0]
    nz_support = [i for i, _ in nz_pairs]
    m_rows, n_cols, orig_rows, _ = _extract_exact_matrix_rows(
        A, row_subset=nz_support, reject_duplicate_coords=reject_duplicate_coords
    )
    ray = ExactRationalFarkasRay(
        support=tuple(i for i, _ in nz_pairs),
        weights=tuple(v for _, v in nz_pairs),
        nnz=len(nz_pairs),
        dual_residual_exact=Fraction(0),
        matrix_fingerprint=_exact_matrix_fingerprint(m_rows, n_cols, orig_rows),
        m_rows=m_rows,
        verified_against_original_A=True,
    )
    cache.append(ray)
    return True, ray, ver


def verify_farkas_exact_rational_cache(
    exact_rays: Sequence[ExactRationalFarkasRay],
    b_new: np.ndarray | Sequence[Fraction | int | float],
    A: sparse.spmatrix | np.ndarray | Sequence[Sequence[Fraction | int | float]] | None = None,
    reject_duplicate_coords: bool = False,
) -> tuple[bool, int, float]:
    """Screen certified exact-rational Farkas rays (`A^T y == 0` identically) against `b_new`.

    Uses exact `Fraction` inner-product confirmation `y^T b_new < 0` (preserving exact int/Fraction)
    and rejects any ray with negative weights or nonzero `dual_residual_exact`. When `A` is supplied,
    additionally validates `A^T y == 0` directly against the EXACT original matrix `A` on each ray's
    support (blocking any forged or mismatched-matrix ray!).
    """
    t0 = time.perf_counter()
    for idx, ray in enumerate(exact_rays):
        if ray.dual_residual_exact != 0 or not ray.verified_against_original_A:
            continue
        if any(yv < 0 for yv in ray.weights) or len(ray.support) != len(ray.weights):
            continue
        if A is not None:
            m_a, n_a, sub_rows, _ = _extract_exact_matrix_rows(
                A, row_subset=ray.support, reject_duplicate_coords=reject_duplicate_coords
            )
            if len(b_new) != m_a:
                raise ValueError(f"Dimension mismatch: A has {m_a} rows, len(b_new)={len(b_new)}")
            if ray.matrix_fingerprint is not None:
                if ray.matrix_fingerprint != _exact_matrix_fingerprint(m_a, n_a, sub_rows):
                    continue
            at_y: dict[int, Fraction] = {}
            for r_idx, yv in zip(ray.support, ray.weights):
                for col_j, aval in sub_rows.get(r_idx, {}).items():
                    at_y[col_j] = at_y.get(col_j, Fraction(0)) + yv * aval
            if any(v != 0 for v in at_y.values()):
                continue
        # Exact rational inner product on sparse support
        yb_q = Fraction(0)
        for r_idx, yv in zip(ray.support, ray.weights):
            yb_q += yv * _to_exact_fraction(b_new[r_idx])
        if yb_q < 0:
            return True, idx, time.perf_counter() - t0
    return False, -1, time.perf_counter() - t0


def screen_farkas_heuristic_float(
    Y_store: np.ndarray,
    b_new: np.ndarray,
    tol: float = 1e-7,
) -> tuple[bool, int, float]:
    """EXPLICITLY HEURISTIC (UNVERIFIED) float64 dot-product screen without matrix `A`.

    Does NOT certify infeasibility; intended only as a fast pre-filter before exact verification.
    """
    t0 = time.perf_counter()
    if Y_store.shape[0] == 0:
        return False, -1, time.perf_counter() - t0
    vals = np.asarray(Y_store, dtype=float) @ np.asarray(b_new, dtype=float)
    min_idx = int(np.argmin(vals))
    hit = bool(vals[min_idx] < -tol)
    return hit, (min_idx if hit else -1), time.perf_counter() - t0


def verify_farkas_reuse(
    Y_store: np.ndarray,
    b_new: np.ndarray | Sequence[Fraction | int | float],
    tol: float = 1e-7,
    A: sparse.spmatrix | np.ndarray | Sequence[Sequence[Fraction | int | float]] | None = None,
    dual_residuals: np.ndarray | Sequence[float] | None = None,
    radius_l1: Fraction | int | float | None = None,
) -> tuple[bool, int, float]:
    """Sound exact-rational Farkas certificate reuse verifier (R57 / Vol VIII hardened).

    Soundness contract:
      1. REQUIRES a constraint matrix `A` (either passed explicitly or bound onto `Y_store`
         via `BoundFarkasArray._bound_A` from `extract_farkas_certificate(A, b)`). Unbound
         raw arrays with `A=None` are strictly DECLINED (never certified!).
      2. Every proposed hit is confirmed in EXACT `Fraction` arithmetic via
         `verify_farkas_exact_rational(A_eff, b_new, Y_store[idx], radius_l1=radius_l1)`:
         - verifies `y >= 0` identically,
         - for `radius_l1 is None`: requires exact `A^T y == 0` and exact `y^T b_new < 0`,
         - for finite `radius_l1 >= 0`: requires exact `y^T b_new + ||A^T y||_inf * R < 0`
           (eliminating float64 catastrophic cancellation on large-magnitude systems such as
           `M = 2**52`, `A = (M, 1, -M, -1)^T`, `b = -3A`, `R = 3`).
      - Returns `(refuted, winning_ray_idx, elapsed_sec)`.
    """
    t0 = time.perf_counter()
    Y_arr = np.asarray(Y_store)
    if Y_arr.ndim == 1:
        Y_arr = Y_arr.reshape(1, -1)
    if Y_arr.shape[0] == 0:
        return False, -1, time.perf_counter() - t0

    A_eff = A if A is not None else getattr(Y_store, "_bound_A", None)
    if A_eff is None:
        # Strict soundness: NEVER certify an unvalidated matrix Y_store without constraint matrix A!
        return False, -1, time.perf_counter() - t0

    if radius_l1 is not None and _to_exact_fraction(radius_l1) < 0:
        raise ValueError(f"radius_l1 must be nonnegative; got {radius_l1}")
    R_q = None if radius_l1 is None else _to_exact_fraction(radius_l1)

    # Extract exact Fraction rows of A_eff and exact b_new ONCE across all candidate rays
    m_a, _n_a, exact_rows_A, _ = _extract_exact_matrix_rows(A_eff)
    if len(b_new) != m_a or Y_arr.shape[1] != m_a:
        raise ValueError(
            f"Dimension mismatch: A has {m_a} rows, Y has {Y_arr.shape[1]} cols, len(b)={len(b_new)}"
        )
    b_q = [_to_exact_fraction(v) for v in b_new]

    best_idx = -1
    best_margin: Fraction | None = None
    for idx in range(Y_arr.shape[0]):
        row_y = Y_arr[idx]
        # Fast sign reject (exact check follows below)
        try:
            if float(np.min(row_y)) < 0.0:
                continue
        except (TypeError, ValueError):
            pass
        y_q = [_to_exact_fraction(v) for v in row_y]
        if any(v < 0 for v in y_q):
            continue
        at_y_map: dict[int, Fraction] = {}
        yb_q = Fraction(0)
        for i, yi in enumerate(y_q):
            if yi == 0:
                continue
            yb_q += yi * b_q[i]
            for col, aval in exact_rows_A.get(i, {}).items():
                at_y_map[col] = at_y_map.get(col, Fraction(0)) + yi * aval
        dual_res_q = max((abs(v) for v in at_y_map.values()), default=Fraction(0))
        if R_q is None:
            certified = (dual_res_q == 0) and (yb_q < 0)
            margin_q = yb_q
        else:
            margin_q = yb_q + dual_res_q * R_q
            certified = margin_q < 0
        if certified:
            if best_margin is None or margin_q < best_margin:
                best_margin = margin_q
                best_idx = idx
    dt = time.perf_counter() - t0
    return (best_idx >= 0), best_idx, dt


# ---------------------------------------------------------------------------
# Duplicate-Free Diamond Network Family (Vol V Prop 4.1: 4n+1 rows, 2^n cycles)
# ---------------------------------------------------------------------------

def build_diamond_network(n: int) -> tuple[list[tuple[int, int]], sparse.csc_matrix]:
    """Build duplicate-free diamond difference-constraint system `x_j - x_i <= b_e`.

    Vertices: `0..n` backbone + `2n` private midpoints (`3n + 1` vertices).
    Edges: `4n` diamond branch edges + `1` return edge `(n, 0)` (`4n + 1` all-distinct rows).
    """
    edges: list[tuple[int, int]] = []
    for i in range(n):
        for j in range(2):
            mid = n + 1 + 2 * i + j
            edges.append((i, mid))
            edges.append((mid, i + 1))
    edges.append((n, 0))
    num_v = 3 * n + 1
    rows_i, cols_j, data = [], [], []
    for r, (u, v) in enumerate(edges):
        rows_i.extend([r, r])
        cols_j.extend([v, u])
        data.extend([1.0, -1.0])
    A = sparse.csc_matrix((data, (rows_i, cols_j)), shape=(len(edges), num_v))
    return edges, A


def diamond_factored_refute(
    n: int,
    b: np.ndarray | Sequence[Fraction | int | float],
    tol: float = 0.0,
) -> tuple[bool, float, float]:
    """Exact O(n) factored provenance certificate on the n-diamond network (`Vol V Eq. 4.1`).

    Uses a rigorous IEEE-754 Higham summation error bound on `float64` arrays with automatic
    exact `Fraction` fallback whenever rounding could affect the sign (or whenever non-float64
    exact `int`/`Fraction` inputs are supplied!). Mathematically guarantees ZERO rounding false
    positives AND ZERO rounding false negatives:
      - the 3-stage `M = 2^54` feasible diamond (`costs = (1, -M, -1)`, return `M`, 13 tight
        equalities) triggers exact `Fraction` fallback (`err_bound ~ 120 >> |total_f| = 1`),
        evaluates to exact `0`, and is DECLINED (`False`, NOT falsely refuted!), and
      - tiny genuine negative cycles such as `-2^-40` are certified strictly negative (`True`)!
    Returns `(infeasible, min_cycle_cost, elapsed_sec)`.
    """
    t0 = time.perf_counter()
    use_fast_float = isinstance(b, np.ndarray) and np.issubdtype(b.dtype, np.floating)
    if use_fast_float:
        b_list = b.tolist()
        total_f = float(b_list[4 * n])
        abs_sum = abs(total_f)
        for i in range(n):
            b0 = float(b_list[4 * i])
            b1 = float(b_list[4 * i + 1])
            b2 = float(b_list[4 * i + 2])
            b3 = float(b_list[4 * i + 3])
            c0 = b0 + b1
            c1 = b2 + b3
            total_f += c0 if c0 <= c1 else c1
            abs_sum += abs(b0) + abs(b1) + abs(b2) + abs(b3)
        # Rigorous IEEE-754 Higham rounding bound: |total_exact - total_f| <= (2n + 4) * eps * abs_sum
        err_bound = (2 * n + 4) * 2.220446049250313e-16 * abs_sum
        gap_to_thresh = abs(total_f + float(tol))
        if math.isfinite(total_f) and math.isfinite(err_bound) and gap_to_thresh > 8.0 * err_bound:
            dt = time.perf_counter() - t0
            return bool(total_f < -float(tol)), total_f, dt

    # Exact Fraction evaluation (guaranteed exact whenever rounding bound is not strictly separated!)
    total_q = _to_exact_fraction(b[4 * n])
    for i in range(n):
        c0 = _to_exact_fraction(b[4 * i]) + _to_exact_fraction(b[4 * i + 1])
        c1 = _to_exact_fraction(b[4 * i + 2]) + _to_exact_fraction(b[4 * i + 3])
        total_q += c0 if c0 <= c1 else c1
    dt = time.perf_counter() - t0
    if tol <= 0.0:
        infeasible = bool(total_q < 0)
    else:
        infeasible = bool(total_q < -_to_exact_fraction(tol))
    return infeasible, float(total_q), dt


def diamond_signed_basis_synthesize_and_verify(
    n: int,
    b: np.ndarray | Sequence[Fraction | int | float],
    edges: Sequence[tuple[int, int]] | None = None,
    A: sparse.csc_matrix | None = None,
) -> dict:
    """Separate signed-basis synthesis + tropical decoder from passive flat/conic lookup (Review X).

    1. Tropical min-plus decoder selects the optimal branch bitvector `beta in {0, 1}^n` in exact
       `Fraction` arithmetic (`beta_i = 0` if `b[4i]+b[4i+1] <= b[4i+2]+b[4i+3]` else `1`).
    2. Signed basis synthesis constructs `y^beta = (1 - |beta|) y^0 + sum_{i: beta_i=1} y^{e_i}`
       directly from the `n + 1` affine basis cycles (`O(n)` sparse difference work), explicitly
       recording whether `|beta| > 1` (requiring a negative seed coefficient, unreachable by
       passive lookup or nonnegative conic combination!).
    3. Final validity check independently verifies:
       - the selected support forms a valid simple directed cycle `0 -> mid -> 1 -> ... -> n -> 0`,
       - `y^beta >= 0`, `A^T y^beta == 0` identically in `Fraction`, and exact `y^beta . b < 0` iff
         infeasible via `verify_farkas_exact_rational(A, b, y_beta)`.
    """
    if edges is None or A is None:
        edges, A = build_diamond_network(n)
    m = 4 * n + 1
    assert len(b) == m

    # 1. Exact tropical min-plus selection of branch bitvector beta
    beta: list[int] = []
    min_cost_q = _to_exact_fraction(b[4 * n])
    for i in range(n):
        c0 = _to_exact_fraction(b[4 * i]) + _to_exact_fraction(b[4 * i + 1])
        c1 = _to_exact_fraction(b[4 * i + 2]) + _to_exact_fraction(b[4 * i + 3])
        if c0 <= c1:
            beta.append(0)
            min_cost_q += c0
        else:
            beta.append(1)
            min_cost_q += c1

    # 2. Signed basis synthesis: y^beta = (1 - |beta|) y^0 + sum_{i: beta_i = 1} y^{e_i}
    #    Equivalently: y^0 + sum_{i: beta_i = 1} (y^{e_i} - y^0) in O(n) sparse differences!
    hamming = sum(beta)
    seed_coeff = 1 - hamming
    y_synth = [0] * m
    y_synth[4 * n] = 1
    for i in range(n):
        y_synth[4 * i] = 1
        y_synth[4 * i + 1] = 1
    for i, bit in enumerate(beta):
        if bit == 1:
            y_synth[4 * i] -= 1
            y_synth[4 * i + 1] -= 1
            y_synth[4 * i + 2] += 1
            y_synth[4 * i + 3] += 1

    # 3. Verify valid directed cycle topology from active edges
    active_edges = [edges[e_idx] for e_idx, val in enumerate(y_synth) if val == 1]
    in_deg: Counter[int] = Counter()
    out_deg: Counter[int] = Counter()
    nxt: dict[int, int] = {}
    for u, v in active_edges:
        out_deg[u] += 1
        in_deg[v] += 1
        nxt[u] = v
    valid_cycle_deg = all(out_deg[v] == 1 and in_deg[v] == 1 for v in set(in_deg) | set(out_deg))
    cur = 0
    visited_v: set[int] = set()
    for _ in range(len(active_edges)):
        if cur not in nxt or cur in visited_v:
            break
        visited_v.add(cur)
        cur = nxt[cur]
    valid_simple_cycle = bool(
        valid_cycle_deg and cur == 0 and len(visited_v) == len(active_edges) == 2 * n + 1
    )

    # 4. Exact rational Farkas verification against constraint matrix A and RHS b
    ver = verify_farkas_exact_rational(A, b, y_synth, radius_l1=None)
    assert ver["nonneg"] and ver["exact_annihilator"] and ver["yb_exact"] == min_cost_q
    assert valid_simple_cycle

    # Compare against passive flat/nonnegative lookup over the n+1 basis cycles
    basis_min_q = _to_exact_fraction(b[4 * n]) + sum(
        (_to_exact_fraction(b[4 * i]) + _to_exact_fraction(b[4 * i + 1]) for i in range(n)),
        Fraction(0),
    )
    seed_hits = bool(basis_min_q < 0)
    passive_basis_hits = seed_hits
    if not passive_basis_hits:
        for i in range(n):
            c0 = _to_exact_fraction(b[4 * i]) + _to_exact_fraction(b[4 * i + 1])
            c1 = _to_exact_fraction(b[4 * i + 2]) + _to_exact_fraction(b[4 * i + 3])
            if basis_min_q - c0 + c1 < 0:
                passive_basis_hits = True
                break

    return {
        "n": int(n),
        "selected_beta": beta,
        "hamming_weight": int(hamming),
        "signed_seed_coefficient": int(seed_coeff),
        "requires_signed_subtraction": bool(hamming > 1),
        "valid_simple_directed_cycle": valid_simple_cycle,
        "exact_annihilator": bool(ver["exact_annihilator"]),
        "min_cycle_cost_exact": min_cost_q,
        "min_cycle_cost_float": float(min_cost_q),
        "certified_infeasible": bool(ver["certified"]),
        "passive_seed_lookup_hits": seed_hits,
        "passive_basis_lookup_or_nonneg_cone_hits": passive_basis_hits,
        "synthesized_ray": y_synth,
    }


def verify_diamond_3stage_feasible_and_signed_basis() -> dict:
    """Verify all Review X diamond numerical & structural soundness properties:
      1. 3-stage `M = 2^54` feasible diamond: all 13 tight equalities verified in exact int arithmetic;
         both `diamond_factored_refute` and `diamond_signed_basis_synthesize_and_verify` DECLINE!
      2. 1-stage tiny negative cycle `-2^-40`: DETECTED and certified!
      3. `n = 8` signed basis synthesis: recovers all `256` valid integer cycles (`247` requiring
         negative seed coefficient `1 - |beta| < 0`), each refuting a targeted RHS missed by
         passive lookup / nonnegative cone whenever `|beta| > 1`!
    """
    # 1. 3-stage feasible diamond (M = 2^54, 13 tight equalities!)
    n3 = 3
    edges3, A3 = build_diamond_network(n3)
    m_big = 2**54
    costs = (1, -m_big, -1)
    b_int = [a for t in costs for a in (t, 0, t, 0)] + [m_big]
    x_pot = [0, 1, 1 - m_big, -m_big] + [k for k in (1, 1 - m_big, -m_big) for _ in range(2)]
    all_13_tight = all(x_pot[v] - x_pot[u] == rhs for (u, v), rhs in zip(edges3, b_int))
    assert len(edges3) == 13 and all_13_tight

    # Test BOTH exact int list AND float64 array (every entry of b_int is exact in binary64!)
    rep_int, val_int, _ = diamond_factored_refute(n3, b_int)
    rep_flt, val_flt, _ = diamond_factored_refute(n3, np.array(b_int, dtype=float))
    dec_3 = diamond_signed_basis_synthesize_and_verify(n3, np.array(b_int, dtype=float), edges=edges3, A=A3)
    assert (not rep_int) and val_int == 0.0
    assert (not rep_flt) and val_flt == 0.0
    assert (not dec_3["certified_infeasible"]) and dec_3["min_cycle_cost_exact"] == 0

    # 2. 1-stage tiny negative cycle -2^-40
    rep_tiny, val_tiny, _ = diamond_factored_refute(1, np.array([0.0, 0.0, 0.0, 0.0, -(2.0**-40)]))
    dec_tiny = diamond_signed_basis_synthesize_and_verify(1, np.array([0.0, 0.0, 0.0, 0.0, -(2.0**-40)]))
    assert rep_tiny and val_tiny < 0.0 and dec_tiny["certified_infeasible"]

    # 3. Full n=8 signed basis synthesis across all 256 cycles
    n8 = 8
    edges8, A8 = build_diamond_network(n8)
    total_256 = 0
    needing_subtraction = 0
    all_valid_cycles = True
    all_strictly_beyond_passive = True
    for beta in product((0, 1), repeat=n8):
        b_target = [v for k in beta for v in (k, 0, 1 - k, 0)] + [-1]
        res8 = diamond_signed_basis_synthesize_and_verify(n8, b_target, edges=edges8, A=A8)
        total_256 += 1
        if res8["requires_signed_subtraction"]:
            needing_subtraction += 1
            if res8["passive_basis_lookup_or_nonneg_cone_hits"]:
                all_strictly_beyond_passive = False
        if not (res8["certified_infeasible"] and res8["valid_simple_directed_cycle"] and res8["selected_beta"] == list(beta)):
            all_valid_cycles = False
    assert total_256 == 256 and needing_subtraction == 247 and all_valid_cycles and all_strictly_beyond_passive

    return {
        "stage3_feasible_diamond_13_tight_equalities_verified": all_13_tight,
        "stage3_feasible_diamond_int_declined": not rep_int,
        "stage3_feasible_diamond_float_declined": not rep_flt,
        "stage3_feasible_diamond_exact_cost": 0.0,
        "stage1_neg_2_pow_minus40_detected": bool(rep_tiny and dec_tiny["certified_infeasible"]),
        "stage1_neg_2_pow_minus40_cost": float(val_tiny),
        "n8_signed_basis_total_cycles_recovered": total_256,
        "n8_signed_basis_requiring_negative_seed_coeff": needing_subtraction,
        "n8_all_valid_simple_cycles_certified": all_valid_cycles,
        "n8_all_247_beyond_passive_or_nonneg_cone": all_strictly_beyond_passive,
    }


def diamond_bellman_ford_refute(n: int, edges: Sequence[tuple[int, int]], b: np.ndarray, tol: float = 1e-9) -> tuple[bool, float]:
    """Fresh graph-aware Bellman-Ford negative-cycle detector (fair structure-aware baseline)."""
    num_v = 3 * n + 1
    t0 = time.perf_counter()
    dist = [0.0] * num_v
    b_list = b.tolist()
    infeasible = False
    for step in range(num_v):
        changed = False
        for idx_e, (u, v) in enumerate(edges):
            cand = dist[u] + b_list[idx_e]
            if cand < dist[v] - tol:
                dist[v] = cand
                changed = True
        if not changed:
            break
        if step == num_v - 1:
            infeasible = True
    dt = time.perf_counter() - t0
    return infeasible, dt


# ---------------------------------------------------------------------------
# Coupled Proof-Carrying Sections Return Map (Vol V Eq. 2.5)
# ---------------------------------------------------------------------------

def coupled_section_return_map(a: float, b: float, t0: float, steps: int = 12) -> dict:
    """Exact trajectory of `q_1 s_2 q_2 s_1(t) = (b * a) * t` on coupled linear sections."""
    lam = b * a
    traj = [t0 * (lam**k) for k in range(steps + 1)]
    regime = "contractive" if abs(lam) < 1.0 else ("marginal" if abs(lam) == 1.0 else "expanding")
    return {"a": a, "b": b, "multiplier_ba": lam, "regime": regime, "trajectory": traj}


# ---------------------------------------------------------------------------
# Quadratic S-Lemma / Spectrahedral Inverse Receivers & Degree-4 Choi-Lam Gap
# ---------------------------------------------------------------------------

def quadratic_homogenized_matrix(A: np.ndarray, g: np.ndarray, b: float) -> np.ndarray:
    """Build homogenized symmetric matrix `M = [[A, g], [g^T, -b]]` for `x^T A x + 2 g^T x <= b`."""
    d = A.shape[0]
    M = np.empty((d + 1, d + 1), dtype=float)
    M[:d, :d] = 0.5 * (A + A.T)
    M[:d, d] = g
    M[d, :d] = g
    M[d, d] = -float(b)
    return M


def _exact_int_scale(values: Sequence[object]) -> list[int]:
    """Scale a sequence of exact rationals/ints/floats by a positive common denominator into Python ints."""
    fracs = [_to_exact_fraction(v) for v in values]
    den = 1
    for f in fracs:
        d = f.denominator
        if d != 1:
            den = math.lcm(den, d)
    return [f.numerator * (den // f.denominator) for f in fracs]


def _bareiss_positive_definite(mat_int: list[list[int]]) -> bool:
    """Exact fraction-free Bareiss Sylvester test for strict positive definiteness of a symmetric int matrix.

    Returns True iff ALL leading principal minors are strictly positive (`> 0`) in exact
    arbitrary-precision integer arithmetic — zero floating-point rounding or diagonal-shift loss.
    """
    n = len(mat_int)
    if n == 0:
        return True
    mat = [list(row) for row in mat_int]
    old = 1
    for k in range(n):
        pivot = mat[k][k]
        if pivot <= 0:
            return False
        for i in range(k + 1, n):
            mik = mat[i][k]
            for j in range(i, n):
                q, r = divmod(mat[i][j] * pivot - mik * mat[k][j], old)
                if r != 0:
                    raise RuntimeError("Non-exact division in Bareiss elimination")
                mat[j][i] = mat[i][j] = q
        old = pivot
    return True


def _is_strictly_pd(M: np.ndarray, tol: float = 1e-9) -> bool:
    """Certify strict positive definiteness of symmetric part `(M + M^T) / 2 > 0`.

    - For small/medium matrices (`n <= 24`): uses exact integer Bareiss Sylvester leading-principal-minor
      verification on the exact symmetrized matrix `M + M^T` (zero roundoff, never fooled by large-norm
      singular matrices such as `2e7 * ones((2, 2))` where tiny float shifts round away!).
    - For larger matrices (`n > 24`): enforces scale-aware diagonal shift plus Weyl residual bound
      `||L L^T - (M_sym - shift * I)||_2 < 0.5 * shift` with strictly positive Cholesky pivots.
    """
    M_arr = np.asarray(M, dtype=float)
    if M_arr.ndim != 2 or M_arr.shape[0] != M_arr.shape[1] or not np.all(np.isfinite(M_arr)):
        return False
    n = M_arr.shape[0]
    M_sym = 0.5 * (M_arr + M_arr.T)
    max_abs = float(np.max(np.abs(M_sym))) if n > 0 else 0.0
    if max_abs == 0.0:
        return False
    # Fast scale-aware float pre-screen
    scale_shift = max(float(tol), 64.0 * np.finfo(float).eps * max_abs)
    try:
        L = np.linalg.cholesky(M_sym - scale_shift * np.eye(n))
        if np.any(np.diag(L) <= 0.0):
            return False
    except np.linalg.LinAlgError:
        if n > 24:
            return False
        # Still allow exact integer Bareiss check when n <= 24 (in case genuine PD matrix has
        # tiny positive min eigenvalue below scale_shift, e.g. 1e-13 on moderate scale)
        if np.any(np.diag(M_sym) <= 0.0):
            return False

    if n <= 24:
        flat_vals = [M_arr[i, j] for i in range(n) for j in range(n)]
        ints = _exact_int_scale(flat_vals)
        sym_int = [[ints[i * n + j] + ints[j * n + i] for j in range(n)] for i in range(n)]
        return _bareiss_positive_definite(sym_int)

    # Large-matrix rigorous Weyl residual verification
    res_norm = float(np.linalg.norm(L @ L.T - (M_sym - scale_shift * np.eye(n)), ord="fro"))
    return bool(res_norm < 0.5 * scale_shift)


def _exact_int_scale_with_denom(values: Sequence[object]) -> tuple[list[int], int]:
    """Scale a sequence of exact rationals/ints/floats by a positive common denominator `den`."""
    fracs = [_to_exact_fraction(v) for v in values]
    den = 1
    for f in fracs:
        d = f.denominator
        if d != 1:
            den = math.lcm(den, d)
    return [f.numerator * (den // f.denominator) for f in fracs], den


def _is_strictly_pd_exact_combo(lam: Sequence[float] | np.ndarray, M_list: Sequence[np.ndarray]) -> bool:
    """Certify `sum_k lam_k * (M_k + M_k^T) > 0` with `lam_k >= 0` rigorously for ALL orders `n` (R58).

    1. ALWAYS accumulates the exact symmetric aggregate `C_exact = sum_k lam_k * (M_k + M_k^T)/2`
       in exact arbitrary-precision Python integer arithmetic (eliminating catastrophic float64
       assembly cancellation at ALL orders, including `n = 25` `B + H - B` with `N = 2^54`!).
    2. For `n <= 24`: runs exact integer Bareiss Sylvester leading-principal-minor certification.
    3. For `n > 24`: computes float64 Cholesky `L` of `C_exact - s I` (after exact assembly!) and
       rigorously certifies the exact rational Weyl residual bound `||C_exact - s I - L L^T||_F < s`
       in exact integer arithmetic (`C_exact = s I + L L^T + E > 0` mathematically guaranteed!).
    """
    lam_arr = np.asarray(lam, dtype=float)
    if lam_arr.ndim != 1 or len(lam_arr) != len(M_list) or len(M_list) == 0:
        return False
    if not np.all(np.isfinite(lam_arr)) or float(np.min(lam_arr)) < 0.0 or float(np.max(lam_arr)) <= 0.0:
        return False
    n = M_list[0].shape[0]
    raw_M: list[object] = []
    for M_k in M_list:
        Mk = np.asarray(M_k)
        if Mk.shape != (n, n) or not np.all(np.isfinite(Mk)):
            return False
        for i in range(n):
            for j in range(n):
                raw_M.append(Mk[i, j])
    ints_M, den_M = _exact_int_scale_with_denom(raw_M)
    ints_lam, den_lam = _exact_int_scale_with_denom(list(lam_arr))
    if min(ints_lam) < 0 or max(ints_lam) <= 0:
        return False
    sym_combo = [[0] * n for _ in range(n)]
    stride = n * n
    for k, uk in enumerate(ints_lam):
        if uk == 0:
            continue
        off = k * stride
        for i in range(n):
            for j in range(n):
                sym_combo[i][j] += uk * (ints_M[off + i * n + j] + ints_M[off + j * n + i])
    if n <= 24:
        return _bareiss_positive_definite(sym_combo)

    # Order n > 24: exact assembly ALREADY eliminated float64 cancellation!
    # C_exact[i][j] = sym_combo[i][j] / scale_C where scale_C = 2 * den_M * den_lam.
    scale_C = 2 * den_M * den_lam
    C_float = np.array(
        [[float(Fraction(sym_combo[i][j], scale_C)) for j in range(n)] for i in range(n)],
        dtype=float,
    )
    if not np.all(np.isfinite(C_float)) or np.any(np.diag(C_float) <= 0.0):
        return False
    max_abs = float(np.max(np.abs(C_float)))
    if max_abs == 0.0:
        return False

    try:
        eigs = np.linalg.eigvalsh(C_float)
    except np.linalg.LinAlgError:
        return False
    min_eig = float(eigs[0])
    if min_eig <= 0.0:
        return False

    # Try shift s = 0.5 * min_eig (optimal Weyl margin!), falling back to smaller shifts if needed
    candidate_shifts = [0.5 * min_eig, 0.25 * min_eig]
    eye = np.eye(n, dtype=float)
    for s_val in candidate_shifts:
        if s_val <= 0.0 or not math.isfinite(s_val):
            continue
        try:
            L = np.linalg.cholesky(C_float - s_val * eye)
        except np.linalg.LinAlgError:
            continue
        if np.any(np.diag(L) <= 0.0) or not np.all(np.isfinite(L)):
            continue
        # Rigorous exact rational Weyl certificate: ||C_exact - s*I - L L^T||_F^2 < s^2
        # Scale L entries and s to exact common integer denominators
        L_flat = [float(L[i, j]) if j <= i else 0.0 for i in range(n) for j in range(n)]
        ints_L, den_L = _exact_int_scale_with_denom(L_flat)
        s_q = _to_exact_fraction(s_val)
        den_L2 = den_L * den_L
        D_all = math.lcm(scale_C, s_q.denominator, den_L2)
        mul_C = D_all // scale_C
        mul_L2 = D_all // den_L2
        s_int = s_q.numerator * (D_all // s_q.denominator)
        err_sq_sum = 0
        s_sq = s_int * s_int
        L_rows = [ints_L[i * n : (i + 1) * n] for i in range(n)]
        exceeded = False
        for i in range(n):
            Li = L_rows[i]
            for j in range(i, n):
                Lj = L_rows[j]
                # Exact dot product of lower-triangular rows up to min(i, j) = i
                dot_ij = sum(Li[p] * Lj[p] for p in range(i + 1))
                c_ij = sym_combo[i][j] * mul_C
                if i == j:
                    diff = c_ij - s_int - dot_ij * mul_L2
                    err_sq_sum += diff * diff
                else:
                    diff = c_ij - dot_ij * mul_L2
                    err_sq_sum += 2 * diff * diff
                if err_sq_sum >= s_sq:
                    exceeded = True
                    break
            if exceeded:
                break
        if not exceeded and err_sq_sum < s_sq:
            return True
    return False


def _find_verified_quadratic_feasible_point(
    A0: np.ndarray,
    g0: np.ndarray,
    b0: float,
    A1: np.ndarray,
    g1: np.ndarray,
    b1: float,
) -> np.ndarray | None:
    """Search for an explicit feasible point `x` minimizing `q_1(x)` over ellipsoid `{q_0(x) <= 0}`
    and verify BOTH inequalities `q_0(x) <= 0` and `q_1(x) <= 0` in exact integer arithmetic!
    """
    A0s = 0.5 * (A0 + A0.T)
    A1s = 0.5 * (A1 + A1.T)
    M0 = quadratic_homogenized_matrix(A0s, g0, b0)
    M1 = quadratic_homogenized_matrix(A1s, g1, b1)
    n = len(g0) + 1

    def _exact_feasible(x_cand: np.ndarray) -> bool:
        if not np.all(np.isfinite(x_cand)):
            return False
        raw = [M0[i, j] for i in range(n) for j in range(n)] + [M1[i, j] for i in range(n) for j in range(n)]
        ints_M = _exact_int_scale(raw)
        x_int = _exact_int_scale([*x_cand.tolist(), 1.0])
        for off in (0, n * n):
            val = 0
            for i in range(n):
                xi = x_int[i]
                for j in range(n):
                    # Use symmetrized 2*M_ij = M_ij + M_ji (positive factor 2 preserves sign!)
                    val += xi * (ints_M[off + i * n + j] + ints_M[off + j * n + i]) * x_int[j]
            if val > 0:
                return False
        return True

    # Try ellipsoid center first: x_c = -A0^{-1} g0
    try:
        L0 = np.linalg.cholesky(A0s)
    except np.linalg.LinAlgError:
        return None
    x_c = np.linalg.solve(L0.T, np.linalg.solve(L0, -g0))
    if _exact_feasible(x_c):
        return x_c

    r0_sq = float(b0 + x_c @ A0s @ x_c)
    if r0_sq < 0.0:
        return None
    if r0_sq == 0.0:
        return x_c if _exact_feasible(x_c) else None

    # Transform x = x_c + T z with ||z|| <= 1 where T = sqrt(r0_sq) * L0^{-T} @ Q
    T0 = np.linalg.inv(L0.T) * math.sqrt(r0_sq)
    A1_t = T0.T @ A1s @ T0
    A1_t = 0.5 * (A1_t + A1_t.T)
    eig, Q = np.linalg.eigh(A1_t)
    T = T0 @ Q
    h = T.T @ (A1s @ x_c + g1)

    candidates_z: list[np.ndarray] = []
    if eig[0] < 0.0 and float(np.linalg.norm(h)) <= 1e-14:
        e0 = np.zeros(len(h))
        e0[0] = 1.0
        for scale in (1.0 - 1e-10, 1.0 - 1e-7, 1.0 - 1e-5, 1.0):
            candidates_z.extend([scale * e0, -scale * e0])
    elif eig[0] > 0.0 and float(np.linalg.norm(h / eig)) <= 1.0:
        z_in = -h / eig
        candidates_z.extend([z_in, (1.0 - 1e-10) * z_in, (1.0 - 1e-7) * z_in])
    else:
        lo = max(0.0, float(-eig[0]))
        hi = lo + float(np.linalg.norm(h)) + 1.0
        for _ in range(80):
            mid = 0.5 * (lo + hi)
            if mid == lo or mid == hi:
                break
            denom = eig + mid
            if np.any(denom <= 0.0):
                lo = mid
            elif float(np.linalg.norm(h / denom)) > 1.0:
                lo = mid
            else:
                hi = mid
        denom = eig + hi
        if np.all(denom > 0.0):
            z_opt = -h / denom
            candidates_z.append(z_opt)
            candidates_z.append((1.0 - 1e-10) * z_opt)
            candidates_z.append((1.0 - 1e-7) * z_opt)

    for z in candidates_z:
        x_cand = x_c + T @ z
        if _exact_feasible(x_cand):
            return x_cand
    return None


def extract_slemma_certificate(
    A0: np.ndarray,
    g0: np.ndarray,
    b0: float,
    A1: np.ndarray,
    g1: np.ndarray,
    b1: float,
    tol: float = 1e-8,
    t_max: float = 1e10,
) -> tuple[np.ndarray | None, float, dict]:
    """Extract an independently exact-Sylvester-verified quadratic S-lemma certificate `lam >= 0`
    refuting `{x : x^T A_0 x + 2 g_0^T x <= b_0 and x^T A_1 x + 2 g_1^T x <= b_1}` for PD `A_0`
    and GENERAL symmetric `A_1` (positive definite, negative definite, or indefinite!).

    Scale-invariant & sound:
      1. Normalizes both quadratic forms by their Frobenius/max-abs norms before searching.
      2. Sweeps multiplier brackets logarithmically from `1e-10` to `max(t_max, 1e10)` (or across
         the exact whitened PD interval `(0, t_upper)` when `A_1` has negative curvature).
      3. Verifies strict positive definiteness of `lam_0 M_0 + lam_1 M_1` on the ORIGINAL unscaled
         matrices via exact integer Bareiss Sylvester leading principal minors (`n <= 24`).
      4. If no PD certificate is found, explicitly searches for and verifies a feasible witness `x`;
         returns `status="unknown"` (`feasible=None`) if NEITHER a verified feasible witness NOR a
         verified PD S-lemma multiplier is found (NEVER falsely claiming feasible!).
    """
    t0 = time.perf_counter()
    A0s = 0.5 * (np.asarray(A0, dtype=float) + np.asarray(A0, dtype=float).T)
    A1s = 0.5 * (np.asarray(A1, dtype=float) + np.asarray(A1, dtype=float).T)
    g0a = np.asarray(g0, dtype=float)
    g1a = np.asarray(g1, dtype=float)
    M0 = quadratic_homogenized_matrix(A0s, g0a, b0)
    M1 = quadratic_homogenized_matrix(A1s, g1a, b1)

    # Check degenerate single-constraint infeasibility first (exact Bareiss verification!)
    if _is_strictly_pd_exact_combo([1.0, 0.0], [M0, M1]):
        dt = time.perf_counter() - t0
        min_eig = float(np.min(np.linalg.eigvalsh(M0)))
        return np.array([1.0, 0.0]), dt, {
            "status": "infeasible",
            "feasible": False,
            "verified": True,
            "min_eig": min_eig,
            "t_opt": 0.0,
        }
    if _is_strictly_pd_exact_combo([0.0, 1.0], [M0, M1]):
        dt = time.perf_counter() - t0
        min_eig = float(np.min(np.linalg.eigvalsh(M1)))
        return np.array([0.0, 1.0]), dt, {
            "status": "infeasible",
            "feasible": False,
            "verified": True,
            "min_eig": min_eig,
            "t_opt": math.inf,
        }

    # Normalize constraint norms BEFORE searching so arbitrarily rescaled constraints (e.g., 1e-4 or 1e-8)
    # sit well inside O(1) multiplier brackets!
    s0 = float(np.max(np.abs(M0)))
    s1 = float(np.max(np.abs(M1)))
    if s0 <= 0.0 or s1 <= 0.0:
        x_wit = _find_verified_quadratic_feasible_point(A0s, g0a, b0, A1s, g1a, b1)
        dt = time.perf_counter() - t0
        if x_wit is not None:
            return None, dt, {"status": "feasible", "feasible": True, "verified": True, "feasible_witness": x_wit.tolist()}
        return None, dt, {"status": "unknown", "feasible": None, "verified": False}

    A0n, g0n, b0n = A0s / s0, g0a / s0, float(b0) / s0
    A1n, g1n, b1n = A1s / s1, g1a / s1, float(b1) / s1

    try:
        L0 = np.linalg.cholesky(A0n)
    except np.linalg.LinAlgError:
        dt = time.perf_counter() - t0
        return None, dt, {"status": "unknown", "feasible": None, "verified": False, "error": "A0_not_pd"}

    L0_inv = np.linalg.inv(L0)
    S_white = L0_inv @ A1n @ L0_inv.T
    S_white = 0.5 * (S_white + S_white.T)
    min_s_eig = float(np.min(np.linalg.eigvalsh(S_white)))

    if min_s_eig < -1e-14:
        t_upper = (-1.0 / min_s_eig) * (1.0 - 1e-10)
        brackets = [
            (0.0, t_upper),
            (0.0, 0.5 * t_upper),
            (0.5 * t_upper, t_upper),
            (0.9 * t_upper, t_upper),
            (0.99 * t_upper, t_upper),
            (0.9999 * t_upper, t_upper),
        ]
        probe_ts = [t_upper * f for f in (1e-6, 1e-3, 0.1, 0.5, 0.9, 0.99, 0.9999, 1.0 - 1e-6)]
    else:
        hi_cap = max(float(t_max), 1e10)
        # Logarithmic decade sweep from 1e-10 to 1e10
        edges = [0.0, 1e-10, 1e-8, 1e-6, 1e-4, 1e-2, 1.0, 1e2, 1e4, 1e6, 1e8, hi_cap]
        brackets = [(edges[i], edges[i + 1]) for i in range(len(edges) - 1) if edges[i + 1] > edges[i]]
        probe_ts = [10.0 ** k for k in range(-10, 11)]

    def neg_phi(t: float) -> float:
        At = A0n + t * A1n
        gt = g0n + t * g1n
        bt = b0n + t * b1n
        try:
            L = np.linalg.cholesky(At)
        except np.linalg.LinAlgError:
            return 1e12
        y = np.linalg.solve(L, -gt)
        x = np.linalg.solve(L.T, y)
        val = float(-bt + gt @ x)
        return -val

    best_t = probe_ts[len(probe_ts) // 2]
    best_val = -neg_phi(best_t)
    for pt in probe_ts:
        v = -neg_phi(pt)
        if v > best_val:
            best_val = v
            best_t = pt

    for lo, hi in brackets:
        if hi <= lo:
            continue
        res = minimize_scalar(neg_phi, bounds=(lo, hi), method="bounded", options={"xatol": 1e-10})
        val = -float(res.fun)
        if val > best_val:
            best_val = val
            best_t = float(res.x)

    # Map normalized multiplier back to original unnormalized (M0, M1)
    if best_val > 0.0:
        lam_raw = np.array([1.0 / s0, best_t / s1], dtype=float)
        lam = lam_raw / float(np.sum(lam_raw))
        if _is_strictly_pd_exact_combo(lam, [M0, M1]):
            dt = time.perf_counter() - t0
            M_comb = lam[0] * M0 + lam[1] * M1
            min_eig = float(np.min(np.linalg.eigvalsh(M_comb)))
            return lam, dt, {
                "status": "infeasible",
                "feasible": False,
                "verified": True,
                "max_phi": best_val,
                "min_eig": min_eig,
                "t_opt": float(lam[1] / max(lam[0], 1e-300)),
            }

    # No verified S-lemma refutation found: check for an explicit exact-verified feasible point!
    x_wit = _find_verified_quadratic_feasible_point(A0s, g0a, b0, A1s, g1a, b1)
    dt = time.perf_counter() - t0
    if x_wit is not None:
        return None, dt, {
            "status": "feasible",
            "feasible": True,
            "verified": True,
            "max_phi": best_val,
            "t_opt": float(best_t * (s0 / s1)),
            "feasible_witness": x_wit.tolist(),
        }
    return None, dt, {
        "status": "unknown",
        "feasible": None,
        "verified": False,
        "max_phi": best_val,
        "t_opt": float(best_t * (s0 / s1)),
    }


def extract_hahn_banach_hyperplane(
    A0: np.ndarray,
    g0: np.ndarray,
    A1: np.ndarray,
    g1: np.ndarray,
    lam: np.ndarray,
) -> np.ndarray | None:
    """Extract the exact Hahn-Banach separating hyperplane unit normal `w` for two disjoint
    convex ellipsoids (`A0 > 0, A1 > 0`) from an S-lemma refutation multiplier `lam`.

    At the unconstrained minimizer `x* = -(lam_0 A0 + lam_1 A1)^{-1}(lam_0 g0 + lam_1 g1)`,
    the parallel gradient `w = A0 x* + g0` separates `{q_0 <= 0}` from `{q_1 <= 0}` strictly!
    """
    A_comb = lam[0] * A0 + lam[1] * A1
    g_comb = lam[0] * g0 + lam[1] * g1
    try:
        x_star = np.linalg.solve(A_comb, -g_comb)
    except np.linalg.LinAlgError:
        return None
    w = A0 @ x_star + g0
    nw = float(np.linalg.norm(w))
    if nw < 1e-12:
        w = -(A1 @ x_star + g1)
        nw = float(np.linalg.norm(w))
    if nw < 1e-12:
        return None
    return w / nw


def verify_hahn_banach_hyperplane_cache(
    W_store: np.ndarray,
    A0: np.ndarray,
    u0: np.ndarray,
    r0_sq: float,
    A1: np.ndarray,
    u1: np.ndarray,
    r1_sq: float,
    tol: float = 1e-10,
) -> tuple[bool, int, float]:
    """Screen a cache of harvested unit separating hyperplane normals `W_store` (K x d)
    against two convex ellipsoids `E_0 = {(x-u0)^T A0 (x-u0) <= r0_sq}` and `E_1`.

    By exact Cauchy-Schwarz support functions of convex ellipsoids:
      max_{x in E_0} w^T x = w^T u0 + sqrt(r0_sq * w^T A0^{-1} w),
      min_{x in E_1} w^T x = w^T u1 - sqrt(r1_sq * w^T A1^{-1} w).
    A single hyperplane `w` certifies `E_0 cap E_1 = empty` with ZERO false positives iff
    `|w^T (u1 - u0)| > sqrt(r0_sq * w^T A0^{-1} w) + sqrt(r1_sq * w^T A1^{-1} w) + tol`.
    """
    t0 = time.perf_counter()
    if W_store.shape[0] == 0:
        return False, -1, time.perf_counter() - t0
    if r0_sq < 0.0 or r1_sq < 0.0:
        return True, 0, time.perf_counter() - t0
    A0_inv_WT = np.linalg.solve(A0, W_store.T)
    A1_inv_WT = np.linalg.solve(A1, W_store.T)
    s0 = np.sqrt(np.maximum(0.0, float(r0_sq) * np.sum(W_store.T * A0_inv_WT, axis=0)))
    s1 = np.sqrt(np.maximum(0.0, float(r1_sq) * np.sum(W_store.T * A1_inv_WT, axis=0)))
    sep = np.abs(W_store @ (u1 - u0)) - (s0 + s1)
    best_i = int(np.argmax(sep))
    hit = bool(sep[best_i] > tol)
    return hit, (best_i if hit else -1), time.perf_counter() - t0


def check_linear_separation_nonconvex_shell(
    W_candidates: np.ndarray,
    A0: np.ndarray,
    u0: np.ndarray,
    r0_sq: float,
    A1: np.ndarray,
    u1: np.ndarray,
    r1_sq: float,
) -> dict:
    """Explicitly test linear hyperplane separation between a convex ellipsoid
    `E_0 = {(x-u0)^T A0 (x-u0) <= r0_sq}` and a nonconvex quadratic set
    `S_1 = {(x-u1)^T A1 (x-u1) >= r1_sq}` (hollow shell exterior, or indefinite quadratic
    with at least one positive direction `v^T A1 v > 0`).

    Because `v^T A1 v > 0` implies both `+t v` and `-t v` lie in `S_1` for all large `t`,
    for EVERY nonzero hyperplane normal `w`, `sup_{x in S_1} w^T x = +inf` and
    `inf_{x in S_1} w^T x = -inf` (i.e. `conv(S_1) = R^d`), so NO linear hyperplane can
    separate `E_0` from `S_1` (witnessed explicitly by constructing points `x_+, x_- in S_1`
    bracketing `E_0` along every candidate normal `w`!).
    """
    A1s = 0.5 * (A1 + A1.T)
    eigvals, eigvecs = np.linalg.eigh(A1s)
    max_eig = float(eigvals[-1])
    max_vec = eigvecs[:, -1]
    n_tested = int(W_candidates.shape[0])
    n_separated = 0
    all_bracketed_by_witnesses = True
    if max_eig <= 1e-12:
        all_bracketed_by_witnesses = False
    else:
        A0_inv = np.linalg.inv(A0)
        for idx in range(n_tested):
            w = W_candidates[idx]
            nw = float(np.linalg.norm(w))
            if nw < 1e-12:
                continue
            # Support interval of E_0 along w: [lo_0, hi_0]
            rad0 = math.sqrt(max(0.0, r0_sq * float(w @ A0_inv @ w)))
            c0 = float(w @ u0)
            lo_0, hi_0 = c0 - rad0, c0 + rad0
            # Find a direction d_vec with d_vec^T A1 d_vec > 0 and w^T d_vec != 0
            # Perturb w slightly toward max_vec if needed so d_vec^T A1 d_vec > 0 and w^T d_vec > 0
            if float(w @ A1s @ w) > 1e-10:
                d_vec = w / nw
            else:
                sgn = 1.0 if float(w @ max_vec) >= 0.0 else -1.0
                d_vec = sgn * max_vec + 1e-3 * (w / nw)
                if float(w @ d_vec) <= 1e-12:
                    d_vec = -d_vec
            q_dir = float(d_vec @ A1s @ d_vec)
            wd = float(w @ d_vec)
            if q_dir <= 1e-12 or abs(wd) <= 1e-12:
                all_bracketed_by_witnesses = False
                continue
            # Choose t large enough that BOTH u1 + t*d_vec and u1 - t*d_vec lie in S_1 AND bracket [lo_0, hi_0]
            t_in_s1 = math.sqrt(max(0.0, r1_sq) / q_dir) + 1.0
            t_bracket = (max(abs(hi_0 - float(w @ u1)), abs(lo_0 - float(w @ u1))) + 1.0) / abs(wd)
            t_wit = max(t_in_s1, t_bracket)
            x_plus = u1 + t_wit * d_vec
            x_minus = u1 - t_wit * d_vec
            in_s1_plus = float((x_plus - u1) @ A1s @ (x_plus - u1)) >= r1_sq - 1e-9
            in_s1_minus = float((x_minus - u1) @ A1s @ (x_minus - u1)) >= r1_sq - 1e-9
            w_p, w_m = float(w @ x_plus), float(w @ x_minus)
            brackets = (min(w_p, w_m) < lo_0) and (max(w_p, w_m) > hi_0)
            if not (in_s1_plus and in_s1_minus and brackets):
                all_bracketed_by_witnesses = False
                n_separated += 1
    return {
        "candidates_tested": n_tested,
        "hyperplanes_separating": n_separated,
        "all_candidates_explicitly_refuted_by_S1_bracketing_witnesses": bool(all_bracketed_by_witnesses),
        "convex_hull_is_Rd_certified": bool(max_eig > 1e-12),
    }


def verify_spectrahedral_reuse(
    lam_store: np.ndarray,
    M_list: Sequence[np.ndarray],
    tol: float = 1e-10,
) -> tuple[bool, int, float]:
    """Screen stored S-lemma multipliers `lam_store` (K x k) against homogenized matrices `M_list`
    with exact positive-pivot certification of `sum_i lam_i M_i > 0` (`lam_i >= 0`).

    Uses fast scale-aware float pre-screening followed by exact integer Bareiss Sylvester
    leading-principal-minor certification (`n <= 24`, or Weyl-residual-verified Cholesky for
    `n > 24`), guaranteeing ZERO false positives even on large-norm singular matrices such as
    `2e7 * ones((2, 2))`.
    Returns `(refuted, winning_idx, elapsed_sec)`.
    """
    t0 = time.perf_counter()
    L_arr = np.asarray(lam_store, dtype=float)
    if L_arr.ndim == 1:
        L_arr = L_arr.reshape(1, -1)
    if L_arr.shape[0] == 0:
        return False, -1, time.perf_counter() - t0
    M_stack = np.stack([np.asarray(M, dtype=float) for M in M_list], axis=0)  # (k, d+1, d+1)
    n = M_stack.shape[1]
    eye = np.eye(n, dtype=float)
    for idx in range(L_arr.shape[0]):
        lam_i = L_arr[idx]
        if float(np.min(lam_i)) < 0.0 or float(np.max(lam_i)) <= 0.0:
            continue
        M_comb = np.tensordot(lam_i, M_stack, axes=(0, 0))
        M_sym = 0.5 * (M_comb + M_comb.T)
        max_abs = float(np.max(np.abs(M_sym)))
        term_scale = float(sum(abs(float(l_k)) * float(np.max(np.abs(M_k))) for l_k, M_k in zip(lam_i, M_stack)))
        # Only use fast float pre-filter when no catastrophic assembly cancellation is present
        if term_scale <= 1e3 * max(max_abs, 1e-300):
            if np.any(np.diag(M_sym) <= 0.0):
                continue
            scale_shift = max(float(tol), 1e-12 * max_abs)
            try:
                np.linalg.cholesky(M_sym - scale_shift * eye)
            except np.linalg.LinAlgError:
                continue
        # Exact assembly + Bareiss (n<=24) or exact rational Weyl-residual Cholesky (n>24) confirmation
        if _is_strictly_pd_exact_combo(lam_i, M_list):
            return True, idx, time.perf_counter() - t0
    return False, -1, time.perf_counter() - t0


def choi_lam_quartic_min_and_sos(
    alpha: Fraction | int | float,
    beta: Fraction | int | float,
    b: Fraction | int | float,
) -> dict:
    """Exact rational analysis of the parametric degree-4 Choi-Lam quartic inequality:
       `P_{alpha, beta}(x,y,z) = x^2 y^2 + y^2 z^2 + z^2 x^2 + alpha*(x^2+y^2+z^2) - beta*x*y*z + 1 <= b`
    for `alpha >= 0, beta >= 0`.

    Zero floating-point tolerances! Uses exact algebraic radical elimination in `Fraction`:
      - `D = beta^2 - 32 * alpha`.
      - If `D < 0`: infeasible iff `b < 1`.
      - If `D >= 0`: let `H = 512 * (1 - b) + 48 * alpha * beta^2 - beta^4 - 384 * alpha^2`.
        At the stationary root `r_+ = (beta + sqrt(D)) / 8`, `512 * (f(r_+) - b) = H - beta * D * sqrt(D)`,
        so strictly infeasible iff `b < 1 and H > 0 and H^2 > beta^2 * D^3`.
      - Exact degree-4 SOS Gram-matrix certifiability: `alpha >= beta^2 / 36` and `b < 1`
        (rank 4 on boundary `alpha == beta^2 / 36`, rank 7 in strict interior `alpha > beta^2 / 36`).
    """
    alpha_q = _to_exact_fraction(alpha)
    beta_q = _to_exact_fraction(beta)
    b_q = _to_exact_fraction(b)
    if alpha_q < 0 or beta_q < 0:
        raise ValueError(f"choi_lam_quartic_min_and_sos requires alpha >= 0, beta >= 0; got ({alpha}, {beta})")

    # Float minimizer / infimum solely for reporting; infeasibility & SOS decisions are 100% EXACT rational!
    alpha_f, beta_f, b_f = float(alpha_q), float(beta_q), float(b_q)
    cand_r = [0.0]
    disc_f = beta_f * beta_f - 32.0 * alpha_f
    if disc_f >= 0.0:
        sq = math.sqrt(disc_f)
        for r in ((beta_f - sq) / 8.0, (beta_f + sq) / 8.0):
            if r > 0.0:
                cand_r.append(r)
    vals = [3.0 * (r**4) - beta_f * (r**3) + 3.0 * alpha_f * (r**2) + 1.0 for r in cand_r]
    min_idx = int(np.argmin(vals))
    f_min = float(vals[min_idx])
    r_star = float(cand_r[min_idx])

    # Exact algebraic radical test in Fraction (ZERO float tolerance!)
    D_q = beta_q * beta_q - 32 * alpha_q
    if D_q < 0:
        infeasible = bool(b_q < 1)
    else:
        H_q = 512 * (1 - b_q) + 48 * alpha_q * beta_q * beta_q - (beta_q ** 4) - 384 * alpha_q * alpha_q
        infeasible = bool((b_q < 1) and (H_q > 0) and (H_q * H_q > beta_q * beta_q * (D_q ** 3)))

    sos_boundary_q = (beta_q * beta_q) / Fraction(36)
    sos_boundary = float(sos_boundary_q)
    sos_certifiable = bool((alpha_q >= sos_boundary_q) and (b_q < Fraction(1)))
    if not sos_certifiable:
        gram_rank: int | None = None
    elif alpha_q == sos_boundary_q:
        gram_rank = 4
    else:
        gram_rank = 7
    return {
        "alpha": alpha_f,
        "beta": beta_f,
        "b": b_f,
        "global_infimum": f_min,
        "minimizer_r": r_star,
        "infeasible": infeasible,
        "sos_alpha_threshold": sos_boundary,
        "deg4_sos_certifiable": sos_certifiable,
        "deg4_sos_gram_rank": gram_rank,
        "in_sos_blind_zone": bool(infeasible and not sos_certifiable),
    }


def classify_choi_lam_unrestricted_gram_rank(
    alpha: Fraction | int | float,
    beta: Fraction | int | float,
    b: Fraction | int | float,
) -> dict:
    """Exact three-regime real degree-2 Gram-rank classification for the shifted Choi-Lam quartic
    `F(x,y,z) = x^2 y^2 + y^2 z^2 + z^2 x^2 + alpha*(x^2+y^2+z^2) - beta*x*y*z + (1 - b)`
    for `alpha >= 0, beta >= 0` (attributing the unrestricted constant-mixing characterization
    to the Review X supplement `P25-General-Gram.md`).

    Put `a = sqrt(alpha) >= 0`, `s = beta / 2 >= 0`, `c = 1 - b`, `u = s / 3 = beta / 6`,
    and `d = alpha - u^2 = alpha - beta^2 / 36`.
    Inside the strict degree-4 SOS certifiable wedge (`d >= 0` and `c > 0`, i.e., `0 <= s <= 3a`
    and `b < 1`), evaluates and verifies ALL THREE Gram-rank specifications with exact symbolic
    polynomial coefficient matching in `Q(sqrt(alpha))[x,y,z]` and `Q[x,y,z]`:
      1. **Displayed permutation-symmetric block matrix** (manuscript §5):
         `rank = 4` iff `d == 0` (`s = 3a`), else `rank = 7`.
      2. **Minimum real Gram rank with isolated constant block (`1 - b` separated)**:
         `rank = 4` iff `s == a` or `s == 3a`, else `rank = 5` (achieved by
         `(yz - r1 x)^2 + (zx - r2 y)^2 + (xy - r3 z)^2 + (a^2 - r3^2) z^2 + c`).
      3. **Unrestricted real Gram rank allowing constant mixing** (Review X `P25-General-Gram.md`):
         `rank = 4` iff `s == a`, `s == 3a`, OR `c == d * (3*d + u^2)`, else `rank = 5`
         (under the third condition, achieved by the pure-rational 4-square identity
         `(yz - u x - d)^2 + (zx - u y - d)^2 + (xy - u z - d)^2 + d*(x + y + z - u)^2`).
         Verified witness: `a = 1, s = 0, c = 3` (`alpha = 1, beta = 0, b = -2`) gives
         displayed rank `7`, isolated-constant rank `5`, and unrestricted rank `4`!
    """
    alpha_q = _to_exact_fraction(alpha)
    beta_q = _to_exact_fraction(beta)
    b_q = _to_exact_fraction(b)
    if alpha_q < 0 or beta_q < 0:
        raise ValueError(f"alpha and beta must be nonnegative; got ({alpha}, {beta})")

    s_q = beta_q / Fraction(2)
    c_q = Fraction(1) - b_q
    u_q = beta_q / Fraction(6)
    u_sq_q = u_q * u_q
    d_q = alpha_q - u_sq_q  # alpha - beta^2 / 36

    sos_certifiable = bool(d_q >= 0 and c_q > 0)
    if not sos_certifiable:
        return {
            "alpha": float(alpha_q),
            "beta": float(beta_q),
            "b": float(b_q),
            "c": float(c_q),
            "sos_certifiable": False,
            "displayed_symmetric_gram_rank": None,
            "isolated_constant_min_gram_rank": None,
            "unrestricted_min_gram_rank": None,
            "regime_conditions": {
                "s_equals_a": False,
                "s_equals_3a": False,
                "c_equals_d_times_3d_plus_u2": False,
            },
            "symbolic_identities_verified": {
                "displayed_symmetric": False,
                "isolated_constant": False,
                "unrestricted_constant_mixing": False,
            },
        }

    # Exact rational predicates (ZERO floating-point square-root error!)
    # Since s_q >= 0 and a = sqrt(alpha_q) >= 0:
    #   s == a  <=>  s_q^2 == alpha_q
    #   s == 3a <=>  s_q^2 == 9 * alpha_q  <=>  d_q == 0
    s_eq_a = bool(s_q * s_q == alpha_q)
    s_eq_3a = bool(d_q == 0)
    c_eq_mix = bool(c_q == d_q * (3 * d_q + u_sq_q))
    s_le_a = bool(s_q * s_q <= alpha_q)

    displayed_rank = 4 if s_eq_3a else 7
    isolated_rank = 4 if (s_eq_a or s_eq_3a) else 5
    unrestricted_rank = 4 if (s_eq_a or s_eq_3a or c_eq_mix) else 5

    # Helper for exact polynomial arithmetic in Q(sqrt(alpha))[x, y, z]
    # Elements of Q(sqrt(alpha)) are pairs (p0, p1) representing p0 + p1 * sqrt(alpha)
    Z0 = (Fraction(0), Fraction(0))

    def _qadd(x: tuple[Fraction, Fraction], y: tuple[Fraction, Fraction]) -> tuple[Fraction, Fraction]:
        return (x[0] + y[0], x[1] + y[1])

    def _qmul(x: tuple[Fraction, Fraction], y: tuple[Fraction, Fraction]) -> tuple[Fraction, Fraction]:
        return (x[0] * y[0] + alpha_q * x[1] * y[1], x[0] * y[1] + x[1] * y[0])

    def _add_sq(
        poly: dict[tuple[int, int, int], tuple[Fraction, Fraction]],
        terms: dict[tuple[int, int, int], tuple[Fraction, Fraction]],
        weight: tuple[Fraction, Fraction] = (Fraction(1), Fraction(0)),
    ) -> None:
        for e1, c1 in terms.items():
            for e2, c2 in terms.items():
                exp = (e1[0] + e2[0], e1[1] + e2[1], e1[2] + e2[2])
                prod = _qmul(weight, _qmul(c1, c2))
                poly[exp] = _qadd(poly.get(exp, Z0), prod)

    def _prune(poly: dict[tuple[int, int, int], tuple[Fraction, Fraction]]) -> dict[tuple[int, int, int], tuple[Fraction, Fraction]]:
        return {k: v for k, v in poly.items() if v != Z0}

    # Target shifted Choi-Lam polynomial F(x,y,z) in Q(sqrt(alpha))[x,y,z]
    one_m = (0, 0, 0)
    mx, my, mz = (1, 0, 0), (0, 1, 0), (0, 0, 1)
    myz, mzx, mxy = (0, 1, 1), (1, 0, 1), (1, 1, 0)
    target_poly: dict[tuple[int, int, int], tuple[Fraction, Fraction]] = _prune({
        (2, 2, 0): (Fraction(1), Fraction(0)),
        (0, 2, 2): (Fraction(1), Fraction(0)),
        (2, 0, 2): (Fraction(1), Fraction(0)),
        (2, 0, 0): (alpha_q, Fraction(0)),
        (0, 2, 0): (alpha_q, Fraction(0)),
        (0, 0, 2): (alpha_q, Fraction(0)),
        (1, 1, 1): (-beta_q, Fraction(0)),
        one_m: (c_q, Fraction(0)),
    })

    # 1. Verify displayed permutation-symmetric block identity:
    #    (yz - u x)^2 + (zx - u y)^2 + (xy - u z)^2 + d*(x^2 + y^2 + z^2) + c == F
    p_sym: dict[tuple[int, int, int], tuple[Fraction, Fraction]] = {one_m: (c_q, Fraction(0))}
    for mm, lin in ((myz, mx), (mzx, my), (mxy, mz)):
        _add_sq(p_sym, {mm: (Fraction(1), Fraction(0)), lin: (-u_q, Fraction(0))})
        _add_sq(p_sym, {lin: (Fraction(1), Fraction(0))}, weight=(d_q, Fraction(0)))
    sym_verified = (_prune(p_sym) == target_poly)

    # 2. Verify isolated-constant minimal identity in Q(sqrt(alpha))[x,y,z]:
    #    (r1, r2, r3) = (a, -a, s) if s <= a else (a, a, s - 2a)
    #    (yz - r1 x)^2 + (zx - r2 y)^2 + (xy - r3 z)^2 + (a^2 - r3^2) z^2 + c == F
    a_elem = (Fraction(0), Fraction(1))  # sqrt(alpha)
    if s_le_a:
        r1, r2, r3 = a_elem, (Fraction(0), Fraction(-1)), (s_q, Fraction(0))
    else:
        r1, r2, r3 = a_elem, a_elem, (s_q, Fraction(-2))
    r3_sq = _qmul(r3, r3)
    rem_z_coeff = (alpha_q - r3_sq[0], -r3_sq[1])
    p_iso: dict[tuple[int, int, int], tuple[Fraction, Fraction]] = {one_m: (c_q, Fraction(0))}
    for mm, lin, r_i in ((myz, mx, r1), (mzx, my, r2), (mxy, mz, r3)):
        _add_sq(p_iso, {mm: (Fraction(1), Fraction(0)), lin: (-r_i[0], -r_i[1])})
    _add_sq(p_iso, {mz: (Fraction(1), Fraction(0))}, weight=rem_z_coeff)
    iso_verified = (_prune(p_iso) == target_poly)
    # Also verify nonnegativity of remaining z^2 coefficient: a^2 - r3^2 >= 0
    rem_z_float = float(rem_z_coeff[0]) + float(rem_z_coeff[1]) * math.sqrt(float(alpha_q))
    iso_nonneg = bool(rem_z_float >= -1e-15)

    # 3. Verify unrestricted constant-mixing rank-4 identity when c == d*(3d + u^2) (pure Q[x,y,z]!):
    #    (yz - u x - d)^2 + (zx - u y - d)^2 + (xy - u z - d)^2 + d*(x + y + z - u)^2 == F
    mix_verified = False
    if c_eq_mix:
        p_mix: dict[tuple[int, int, int], tuple[Fraction, Fraction]] = {}
        for mm, lin in ((myz, mx), (mzx, my), (mxy, mz)):
            _add_sq(
                p_mix,
                {
                    mm: (Fraction(1), Fraction(0)),
                    lin: (-u_q, Fraction(0)),
                    one_m: (-d_q, Fraction(0)),
                },
            )
        _add_sq(
            p_mix,
            {
                mx: (Fraction(1), Fraction(0)),
                my: (Fraction(1), Fraction(0)),
                mz: (Fraction(1), Fraction(0)),
                one_m: (-u_q, Fraction(0)),
            },
            weight=(d_q, Fraction(0)),
        )
        mix_verified = (_prune(p_mix) == target_poly)
        assert mix_verified, f"Unrestricted constant-mixing rank-4 identity failed for ({alpha}, {beta}, {b})"

    assert sym_verified and iso_verified and iso_nonneg
    return {
        "alpha": float(alpha_q),
        "beta": float(beta_q),
        "b": float(b_q),
        "a": math.sqrt(float(alpha_q)),
        "s": float(s_q),
        "c": float(c_q),
        "u": float(u_q),
        "d": float(d_q),
        "sos_certifiable": True,
        "displayed_symmetric_gram_rank": int(displayed_rank),
        "isolated_constant_min_gram_rank": int(isolated_rank),
        "unrestricted_min_gram_rank": int(unrestricted_rank),
        "regime_conditions": {
            "s_equals_a": s_eq_a,
            "s_equals_3a": s_eq_3a,
            "c_equals_d_times_3d_plus_u2": c_eq_mix,
        },
        "symbolic_identities_verified": {
            "displayed_symmetric": sym_verified,
            "isolated_constant": bool(iso_verified and iso_nonneg),
            "unrestricted_constant_mixing": mix_verified if c_eq_mix else None,
        },
        "attribution_note": (
            "Unrestricted constant-mixing rank-4 characterization (rank 4 iff s=a, s=3a, or c=d(3d+u^2), "
            "else rank 5) follows the Review X supplement P25-General-Gram.md."
        ),
    }


def run_farkas_adversarial_soundness_audit() -> dict:
    """Comprehensive R57/R58 adversarial soundness audit verifying 0% false positives across:
      1. `N = 2^54` sparse integer column `A = (N-1, -N-2)^T`, seed `(-1, 0)^T`, shift `b' = A` (`x = 1` feasible).
      2. Universal adversarial shift generator: for any non-annihilating `y >= 0` with `v = A^T y != 0`,
         `x = -v`, `b' = A x` is feasible while `y^T b' = -||v||_2^2 < 0` -> 100% REJECTED at admission
         and `A`-bound screening!
      3. Duplicate COO coordinate `(2^54, 1.0, -2^54)` across all 6 entry permutations -> exact sum `1`,
         feasible `x = -1` declined (`certified = False`), and strict duplicate rejection raises `ValueError`.
      4. RHS-only exact seed admission (`A = [[1,0],[0,1],[-1,-1]]`, `b = [2^54, -1, 1-2^54]` int64) -> rejected.
      5. Order-25 spectrahedral cancellation `B + H + (-B)` (`N = 2^54`) -> singular `H` declined (`False`)
         while genuinely PD `B + (H + 0.01 I) + (-B)` at order 25 is certified (`True`)!
    """
    from itertools import permutations as _perms

    N = 2**54
    # 1. N = 2^54 sparse integer column
    a_int = np.array([N - 1, -N - 2], dtype=np.int64)
    A_int = sparse.csc_matrix(a_int[:, None])
    seed_int = np.array([-1, 0], dtype=np.int64)
    y_true = (Fraction(1), Fraction(N - 1, N + 2))
    assert verify_farkas_exact_rational(A_int, seed_int, y_true)["certified"]
    ray_ref, _ = refine_farkas_exact_rational(A_int, seed_int, np.asarray(y_true, dtype=float))
    assert ray_ref is not None and ray_ref.support == (0, 1)
    assert ray_ref.weights[0] * y_true[1] == ray_ref.weights[1] * y_true[0]
    assert ray_ref.dual_residual_exact == 0
    hit_shift_exact, _, _ = verify_farkas_exact_rational_cache([ray_ref], a_int, A=A_int)
    assert hit_shift_exact is False
    # Forged ray (1, 1) (what old float64 refinement produced!) MUST be rejected at admission & A-bound cache
    forged_cache: list[ExactRationalFarkasRay] = []
    admitted_forged, _, _ = admit_farkas_ray_to_cache(forged_cache, A_int, seed_int, [1, 1])
    assert admitted_forged is False and len(forged_cache) == 0
    forged_obj = ExactRationalFarkasRay(support=(0, 1), weights=(Fraction(1), Fraction(1)), nnz=2)
    hit_forged_bound, _, _ = verify_farkas_exact_rational_cache([forged_obj], a_int, A=A_int)
    assert hit_forged_bound is False

    # 2. Universal v = A^T y != 0 -> x = -v, b' = A x adversarial shift generator (20 cases)
    rng = np.random.default_rng(20261215)
    n_universal_cases = 20
    universal_rejected_admission = 0
    universal_rejected_cache = 0
    universal_rejected_reuse = 0
    for idx in range(n_universal_cases):
        if idx == 0:
            # Tiny 1e-12 residual attack
            A_u = [[Fraction(1, 10**12)], [Fraction(-1)]]
            y_u = [Fraction(1), Fraction(0)]
        elif idx == 1:
            # Large integer N = 2^54 attack
            A_u = [[Fraction(N - 1)], [Fraction(-N - 2)]]
            y_u = [Fraction(1), Fraction(1)]
        else:
            m_u, n_u = 4, 3
            A_u = [[Fraction(int(v)) for v in row] for row in rng.integers(-5, 6, size=(m_u, n_u))]
            y_u = [Fraction(int(v)) for v in rng.integers(0, 4, size=m_u)]
            if all(v == 0 for v in y_u):
                y_u[0] = Fraction(1)
        m_u, n_u = len(A_u), len(A_u[0])
        v_u = [sum(A_u[i][j] * y_u[i] for i in range(m_u)) for j in range(n_u)]
        if all(vj == 0 for vj in v_u):
            A_u[0][0] += Fraction(1)
            v_u = [sum(A_u[i][j] * y_u[i] for i in range(m_u)) for j in range(n_u)]
        x_u = [-vj for vj in v_u]
        b_adv = [sum(A_u[i][j] * x_u[j] for j in range(n_u)) for i in range(m_u)]
        yb_adv = sum(y_u[i] * b_adv[i] for i in range(m_u))
        assert yb_adv == -sum(vj * vj for vj in v_u) < 0  # y^T b' < 0 even though x = -v is feasible!
        tmp_cache: list[ExactRationalFarkasRay] = []
        ok_adm, _, _ = admit_farkas_ray_to_cache(tmp_cache, A_u, b_adv, y_u)
        if not ok_adm:
            universal_rejected_admission += 1
        fake_ray = ExactRationalFarkasRay(
            support=tuple(i for i, yi in enumerate(y_u) if yi > 0),
            weights=tuple(yi for yi in y_u if yi > 0),
            nnz=sum(1 for yi in y_u if yi > 0),
        )
        if not verify_farkas_exact_rational_cache([fake_ray], b_adv, A=A_u)[0]:
            universal_rejected_cache += 1
        if not verify_farkas_reuse(np.array([[float(yi) for yi in y_u]]), b_adv, A=A_u)[0]:
            universal_rejected_reuse += 1
    assert universal_rejected_admission == n_universal_cases
    assert universal_rejected_cache == n_universal_cases
    assert universal_rejected_reuse == n_universal_cases

    # 3. Duplicate COO (2^54, 1.0, -2^54) invariance across all 6 permutations + strict reject mode
    coo_perms_ok = 0
    for perm in _perms([float(N), 1.0, -float(N)]):
        A_coo = sparse.coo_matrix((list(perm), ([0, 0, 0], [0, 0, 0])), shape=(1, 1))
        ver_coo = verify_farkas_exact_rational(A_coo, [-1], [1])
        assert (not ver_coo["certified"]) and ver_coo["dual_residual_exact"] == Fraction(1)
        assert ver_coo["had_duplicate_sparse_coords"] is True
        coo_perms_ok += 1
    strict_dup_rejected = False
    try:
        verify_farkas_exact_rational(
            sparse.coo_matrix(([float(N), 1.0, -float(N)], ([0, 0, 0], [0, 0, 0])), shape=(1, 1)),
            [-1],
            [1],
            reject_duplicate_coords=True,
        )
    except ValueError:
        strict_dup_rejected = True
    assert coo_perms_ok == 6 and strict_dup_rejected

    # 4. RHS-only exact seed validation (Review X generativity.py)
    A_rhs = sparse.csc_matrix([[1.0, 0.0], [0.0, 1.0], [-1.0, -1.0]])
    b_rhs = np.array([N, -1, 1 - N], dtype=np.int64)
    ray_rhs, _ = refine_farkas_exact_rational(A_rhs, b_rhs, np.ones(3))
    assert ray_rhs is None

    # 5. Order-25 spectrahedral exact assembly vs rounding attack (Review IX cert4.py)
    n25 = 25
    B25 = np.zeros((n25, n25))
    B25[-2:, -2:] = np.diag([float(N), -float(N)])
    H25_sing = np.eye(n25)
    H25_sing[-2:, -2:] = np.array([[3.0, -3.0], [-3.0, 3.0]])
    H25_pd = H25_sing + 0.01 * np.eye(n25)
    hit_25_sing = verify_spectrahedral_reuse(np.ones(3), [B25, H25_sing, -B25])[0]
    hit_25_pd = verify_spectrahedral_reuse(np.ones(3), [B25, H25_pd, -B25])[0]
    assert hit_25_sing is False and hit_25_pd is True

    return {
        "n_2pow54_exact_ray_recovered_and_shift_declined": True,
        "n_2pow54_forged_ray_rejected": True,
        "universal_v_nonzero_shift_cases_tested": n_universal_cases,
        "universal_v_nonzero_rejected_admission": universal_rejected_admission,
        "universal_v_nonzero_rejected_cache": universal_rejected_cache,
        "universal_v_nonzero_rejected_reuse": universal_rejected_reuse,
        "coo_duplicate_6_permutations_exact_and_declined": coo_perms_ok == 6,
        "coo_strict_duplicate_rejection_verified": strict_dup_rejected,
        "rhs_only_feasible_seed_rejected": ray_rhs is None,
        "order25_singular_cancellation_declined": not hit_25_sing,
        "order25_genuinely_pd_cancellation_certified": hit_25_pd,
    }


# ---------------------------------------------------------------------------
# Harsanyi Synergy Dividends, Mathlib4 Dependency DAG, & Provenance Audit
# ---------------------------------------------------------------------------

def harsanyi_interaction_dividend(v_empty: float, v_a: float, v_b: float, v_ab: float) -> dict:
    """Compute exact pairwise Harsanyi interaction dividend `I(A,B) = v(A u B) - v(A) - v(B) + v(0)`
    and two-party Shapley attributions `(phi_A, phi_B)` satisfying `phi_A + phi_B = v(A u B) - v(0)`.
    """
    interaction = float(v_ab - v_a - v_b + v_empty)
    phi_a = float((v_a - v_empty) + 0.5 * interaction)
    phi_b = float((v_b - v_empty) + 0.5 * interaction)
    regime = "synergistic" if interaction > 0 else ("redundant" if interaction < 0 else "additive")
    return {
        "I_AB": interaction,
        "phi_A": phi_a,
        "phi_B": phi_b,
        "regime": regime,
    }


_DECL_RE = re.compile(
    r"^\s*(?:private\s+|protected\s+|noncomputable\s+|@\[[^\]]*\]\s*)*(?:theorem|lemma)\s+",
    re.M,
)


def parse_lean_header_imports(txt: str) -> list[str]:
    """Parse genuine Lean 4 header `import` declarations while skipping comments and docstrings."""
    imps: list[str] = []
    in_block = 0
    for line in txt.splitlines():
        s = line.strip()
        if in_block > 0:
            in_block += s.count("/-") - s.count("-/")
            if in_block < 0:
                in_block = 0
            continue
        if not s or s.startswith("--"):
            continue
        if s.startswith("/-"):
            in_block = s.count("/-") - s.count("-/")
            if in_block < 0:
                in_block = 0
            continue
        if "--" in s:
            s = s.split("--", 1)[0].strip()
        if s.startswith("import "):
            parts = s.split()
            if len(parts) >= 2:
                imps.append(parts[1])
        elif s.startswith(("module", "public ", "meta ")):
            parts = s.split()
            if "import" in parts:
                idx = parts.index("import")
                if idx + 1 < len(parts):
                    imps.append(parts[idx + 1])
            elif s == "module":
                continue
            else:
                break
        else:
            break
    return imps


def parse_lean_module_graph(mathlib_root: pathlib.Path) -> dict:
    """Parse a live `mathlib4` directory into its exact cross-module import DAG, declaration counts,
    topological ordering, and bitset transitive ancestor/descendant closures.
    """
    files = sorted(mathlib_root.rglob("*.lean"))
    mods: list[str] = []
    mod_idx: dict[str, int] = {}
    for p in files:
        mod = ".".join(p.relative_to(mathlib_root.parent).with_suffix("").parts)
        mod_idx[mod] = len(mods)
        mods.append(mod)

    n = len(mods)
    deps: list[list[int]] = [[] for _ in range(n)]
    rdeps: list[list[int]] = [[] for _ in range(n)]
    decls = np.zeros(n, dtype=int)
    areas: list[str] = []

    for i, p in enumerate(files):
        txt = p.read_text(encoding="utf-8", errors="replace")
        decls[i] = len(_DECL_RE.findall(txt))
        parts = mods[i].split(".")
        areas.append(parts[1] if len(parts) >= 2 else "Root")
        for m in sorted(set(parse_lean_header_imports(txt))):
            j = mod_idx.get(m)
            if j is not None and j != i:
                deps[i].append(j)
                rdeps[j].append(i)

    indeg = [len(deps[i]) for i in range(n)]
    q = deque([i for i in range(n) if indeg[i] == 0])
    topo: list[int] = []
    while q:
        u = q.popleft()
        topo.append(u)
        for v in rdeps[u]:
            indeg[v] -= 1
            if indeg[v] == 0:
                q.append(v)

    anc = [1 << i for i in range(n)]
    depth = np.zeros(n, dtype=int)
    for u in topo:
        m_bits = anc[u]
        dmax = 0
        for p_idx in deps[u]:
            m_bits |= anc[p_idx]
            if depth[p_idx] + 1 > dmax:
                dmax = int(depth[p_idx]) + 1
        anc[u] = m_bits
        depth[u] = dmax

    desc = [0] * n
    for u in reversed(topo):
        m_bits = 0
        for c_idx in rdeps[u]:
            m_bits |= (1 << c_idx) | desc[c_idx]
        desc[u] = m_bits

    return {
        "n_modules": n,
        "n_edges": int(sum(len(d) for d in deps)),
        "is_exact_dag": len(topo) == n,
        "mods": mods,
        "areas": areas,
        "decls": decls,
        "deps": deps,
        "rdeps": rdeps,
        "topo": topo,
        "depth": depth,
        "anc": anc,
        "desc": desc,
    }


def _evaluate_archive_protocol(
    n_pairs: int,
    seed: int,
    side_channel_leak_prob: float = 0.0,
    cert_corruption_rate: float = 0.0,
    redundant_backup_cert: bool = True,
    label_tamper_rate: float = 0.0,
) -> dict:
    """Execute a real, non-tautological proof-archive verification & attribution leakage audit (P25-4).

    For each of `n_pairs` concrete infeasible LP tasks `(A_k, b_k)` (a 3-row conflicting triangle
    with TWO distinct exact-rational Farkas rays `y_0, y_1` submitted by contributors 0 and 1):
      1. **Proof validity** is genuinely checked via `verify_farkas_exact_rational(A_k, b_k, y)`.
         Corrupted certificates (`cert_corruption_rate > 0`) genuinely FAIL verification!
      2. **Withdrawal resilience** actually removes the withdrawn contributor's archive entry and
         re-runs `verify_farkas_exact_rational` on the remaining entries. Without a redundant
         backup (`redundant_backup_cert = False`), withdrawal genuinely FAILS!
      3. **Anonymized attribution leakage** constructs the real serialized canonical archive token
         `q(record) = (canonical_stmt_sha256, padded_byte_len, coarse_ts_bucket, side_channel_bit)`
         across swapped contributor pairs `(x, sigma(x))`, fits the **exact empirical Bayes
         optimal deterministic decoder** `g*(q) = argmax_c P(c | q)` on the observed `(q, c)`
         corpus (with deterministic hash tie-break when `P(0|q) == P(1|q)`), and computes
         exact empirical mutual information `I(C; Q)` in bits!
         - When `side_channel_leak_prob == 0.0`, `q(x) == q(sigma(x))` identically across every
           swapped pair, so `g*(q)` attains exact 50.0% error and `I(C; Q) == 0.0` bits!
         - When `side_channel_leak_prob > 0.0` (Harness #6 falsification input!), the side channel
           leaks contributor identity -> `g*(q)` achieves `< 50%` error, `I(C; Q) > 0`, and
           `anonymity_audit_passed` genuinely flips to `False`!
      4. **Labeled provenance attribution** verifies an actual HMAC-SHA256 tag binding
         `(canonical_stmt_sha256, contributor_id)`. Faithful tags decode with 0% error;
         tampered tags (`label_tamper_rate > 0`) are genuinely caught by HMAC verification AND
         induce nonzero attribution error!
    """
    rng = np.random.default_rng(seed)
    secret_key = hashlib.sha256(f"p25-provenance-key-{seed}".encode("utf-8")).digest()

    # Build concrete 3-constraint / 2-variable infeasible LP family with TWO distinct exact Farkas rays:
    #   row 0:  x1 + x2 <= b0
    #   row 1: -x1      <= b1
    #   row 2:      -x2 <= b2
    #   row 3: 2x1 + 2x2 <= 2*b0  (alternative proof ray using row 3 instead of row 0!)
    # Exact Farkas rays: y_A = [1, 1, 1, 0], y_B = [0, 2, 2, 1] whenever b0 + b1 + b2 < 0!
    A_base = np.array([
        [1.0, 1.0],
        [-1.0, 0.0],
        [0.0, -1.0],
        [2.0, 2.0],
    ], dtype=float)
    y_ray_a = [Fraction(1), Fraction(1), Fraction(1), Fraction(0)]
    y_ray_b = [Fraction(0), Fraction(2), Fraction(2), Fraction(1)]
    y_ray_forged = [Fraction(1), Fraction(0), Fraction(1), Fraction(0)]  # A^T y != 0 (INVALID!)

    records: list[dict] = []
    validity_errors = 0
    withdrawal_errors = 0
    labeled_errors = 0
    hmac_tamper_caught = 0
    hmac_tamper_injected = 0

    for pair_id in range(n_pairs):
        # Mathematical statement class (NO pair_id in digest so unique pair identifiers never leak!)
        b0 = Fraction(-int(rng.integers(1, 5)))
        b1 = Fraction(0)
        b2 = Fraction(-int(rng.integers(1, 5)))
        b_vec = [b0, b1, b2, 2 * b0]
        stmt_hash = hashlib.sha256(f"stmt:{b0}:{b1}:{b2}".encode("utf-8")).hexdigest()[:16]
        coarse_epoch = 1000  # Shared coarse epoch bucket (never per-pair identifying timestamp)
        padded_len = 256

        # Swapped pair of worlds: world 0 credits contributor 0, world 1 swaps roles -> credits contributor 1
        for true_contrib in (0, 1):
            # Primary proof certificate (possibly corrupted in falsification test)
            corrupt_primary = bool(rng.random() < cert_corruption_rate)
            primary_ray = y_ray_forged if corrupt_primary else (y_ray_a if true_contrib == 0 else y_ray_b)
            backup_ray = y_ray_b if true_contrib == 0 else y_ray_a

            # Build actual archive entries: primary contributor (+ optional independent backup contributor)
            archive_entries = [{"contributor": true_contrib, "ray": primary_ray}]
            if redundant_backup_cert:
                archive_entries.append({"contributor": 1 - true_contrib, "ray": backup_ray})

            # 1. Real proof validity audit on primary archived certificate
            val_res = verify_farkas_exact_rational(A_base, b_vec, primary_ray, radius_l1=None)
            if not val_res["certified"]:
                validity_errors += 1

            # 2. Real single-contributor withdrawal audit: delete `true_contrib` and re-verify remaining proofs
            remaining = [e for e in archive_entries if e["contributor"] != true_contrib]
            still_provable = any(
                verify_farkas_exact_rational(A_base, b_vec, e["ray"], radius_l1=None)["certified"]
                for e in remaining
            )
            if not still_provable:
                withdrawal_errors += 1

            # 3. Construct real anonymized feature tuple q(record) WITHOUT pair_id!
            if side_channel_leak_prob > 0.0:
                # Side channel bit correlates with contributor iff side_channel_leak_prob != 0.5;
                # at 0.5 it is an independent fair bit carrying 0 population information!
                leaked_bit = true_contrib if (rng.random() < side_channel_leak_prob) else (1 - true_contrib)
            else:
                # Strictly canonicalized: zero contributor-dependent metadata
                leaked_bit = 0
            q_token = (stmt_hash, padded_len, coarse_epoch, leaked_bit)
            # Low-cardinality anonymized metadata summary observed by population decoder
            q_pop_feat = (padded_len, coarse_epoch, leaked_bit)

            # 4. Real HMAC-signed labeled provenance archive (binds statement + pair record + contributor)
            rec_key_id = f"{stmt_hash}:{pair_id}"
            true_tag = hmac.new(secret_key, f"{rec_key_id}:{true_contrib}".encode("utf-8"), hashlib.sha256).hexdigest()
            stored_contrib = true_contrib
            stored_tag = true_tag
            if rng.random() < label_tamper_rate:
                hmac_tamper_injected += 1
                # Tamper the recorded contributor label without possessing the signing key
                stored_contrib = 1 - true_contrib
            expected_tag = hmac.new(secret_key, f"{rec_key_id}:{stored_contrib}".encode("utf-8"), hashlib.sha256).hexdigest()
            tag_valid = hmac.compare_digest(stored_tag, expected_tag)
            if not tag_valid:
                hmac_tamper_caught += 1
            if (not tag_valid) or (stored_contrib != true_contrib):
                labeled_errors += 1

            records.append({
                "pair_id": pair_id,
                "true_contrib": true_contrib,
                "q_token": q_token,
                "q_pop_feat": q_pop_feat,
            })

    total_worlds = 2 * n_pairs
    # Strict OUT-OF-SAMPLE evaluation on DISJOINT train/test pairs (never fitting on the test sample!)
    split_pair = max(1, n_pairs // 2)
    train_records = [rec for rec in records if rec["pair_id"] < split_pair]
    test_records = [rec for rec in records if rec["pair_id"] >= split_pair]
    n_test_worlds = len(test_records)

    # Fit empirical Bayes optimal deterministic decoder strictly on TRAINING pairs over q_pop_feat
    train_counts: dict[tuple, list[int]] = {}
    for rec in train_records:
        c_list = train_counts.setdefault(rec["q_pop_feat"], [0, 0])
        c_list[rec["true_contrib"]] += 1

    det_anon_errors = 0
    rand_anon_errors = 0
    test_counts: dict[tuple, list[int]] = {}
    for rec in test_records:
        qf = rec["q_pop_feat"]
        t_list = test_counts.setdefault(qf, [0, 0])
        t_list[rec["true_contrib"]] += 1

        c0, c1 = train_counts.get(qf, [0, 0])
        if c0 > c1:
            pred_det = 0
        elif c1 > c0:
            pred_det = 1
        else:
            # Deterministic hash tie-break (depends ONLY on q_token, never on true_contrib!)
            h_byte = hashlib.sha256(repr(rec["q_token"]).encode("utf-8")).digest()[0]
            pred_det = int(h_byte & 1)
        if pred_det != rec["true_contrib"]:
            det_anon_errors += 1
        if int(rng.integers(0, 2)) != rec["true_contrib"]:
            rand_anon_errors += 1

    # Out-of-sample test-set empirical mutual information I(C; Q_pop_feat) in bits (non-identifying features!)
    p_c = [0.5, 0.5]
    mi_bits = 0.0
    for qf, (c0, c1) in test_counts.items():
        nq = c0 + c1
        pq = nq / max(1, n_test_worlds)
        for c_idx, cnt in ((0, c0), (1, c1)):
            if cnt > 0:
                p_cq = cnt / max(1, n_test_worlds)
                mi_bits += p_cq * math.log2(p_cq / (pq * p_c[c_idx]))
    mi_bits = max(0.0, float(mi_bits))

    # Pair-level exact invariance check: fraction of swapped pairs with identical anonymized digest
    # (Cleanly distinguished from population-level OOS attribution leakage!)
    q_by_pair: dict[int, list[tuple]] = {}
    for rec in records:
        q_by_pair.setdefault(rec["pair_id"], []).append(rec["q_token"])
    pair_invariance_rate = float(
        sum(1 for qs in q_by_pair.values() if len(qs) == 2 and qs[0] == qs[1]) / max(1, n_pairs)
    )

    validity_err = validity_errors / total_worlds
    withdrawal_err = withdrawal_errors / total_worlds
    det_anon_err = det_anon_errors / max(1, n_test_worlds)
    rand_anon_err = rand_anon_errors / max(1, n_test_worlds)
    labeled_err = labeled_errors / total_worlds

    # Genuine audit predicates distinguishing exact pair invariance from population OOS leakage
    validity_audit_passed = bool(validity_err == 0.0)
    withdrawal_audit_passed = bool(withdrawal_err == 0.0)
    exact_pair_invariance_passed = bool(pair_invariance_rate == 1.0)
    population_leakage_detected = bool((mi_bits > 0.05) or (det_anon_err < 0.40))
    anonymity_audit_passed = bool(exact_pair_invariance_passed and (not population_leakage_detected) and mi_bits <= 1e-12)
    labeled_audit_passed = bool(labeled_err == 0.0)
    overall_audit_passed = bool(
        validity_audit_passed and withdrawal_audit_passed and anonymity_audit_passed and labeled_audit_passed
    )

    return {
        "n_pairs": n_pairs,
        "train_pairs": split_pair,
        "test_pairs": n_pairs - split_pair,
        "total_worlds": total_worlds,
        "oos_test_worlds": n_test_worlds,
        "oos_disjoint_eval": True,
        "pair_id_in_digest": False,
        "decoder_feature_set": ["padded_len", "coarse_epoch", "leaked_bit"],
        "tie_break_feature_set": ["stmt_hash", "padded_len", "coarse_epoch", "leaked_bit"],
        "tie_break_includes_stmt_digest": True,
        "validity_error_rate": validity_err,
        "withdrawal_error_rate": withdrawal_err,
        "deterministic_anon_error_rate": det_anon_err,
        "randomized_anon_error_rate": rand_anon_err,
        "labeled_archive_error_rate": labeled_err,
        "empirical_mutual_info_bits": mi_bits,
        "swapped_pair_q_invariance_rate": pair_invariance_rate,
        "exact_pair_invariance_passed": exact_pair_invariance_passed,
        "population_leakage_detected": population_leakage_detected,
        "hmac_tamper_injected": hmac_tamper_injected,
        "hmac_tamper_caught": hmac_tamper_caught,
        "validity_audit_passed": validity_audit_passed,
        "withdrawal_audit_passed": withdrawal_audit_passed,
        "anonymity_audit_passed": anonymity_audit_passed,
        "labeled_audit_passed": labeled_audit_passed,
        "overall_audit_passed": overall_audit_passed,
    }


def anonymized_attribution_audit(n_pairs: int = 200, seed: int = 2026) -> dict:
    """Reproduce the Vol V P25.md provenance experiment with genuine executable verification,
    strict out-of-sample train/test evaluation, an independent fair-bit null control, and
    explicit falsification controls that MUST FAIL the audit (P25-4 / Harness #6).

    Runs:
      1. Clean strictly anonymized & HMAC-labeled dual-contributor archive (passes all checks).
      2. Fair-bit null control (`side_channel_leak_prob = 0.5`, seed `2127`): verifies ~0.0 bits
         OOS MI and ~50% OOS error (separating exact pair invariance from population leakage).
      3. Falsification A — Leaky side-channel anonymized archive (`side_channel_leak_prob = 0.90`):
         proves the OOS decoder catches real population leakage (`anonymity_audit_passed == False`).
      4. Falsification B — Corrupted certificates, single-source withdrawal & tampered labels:
         proves the auditor catches invalid proofs, withdrawal failure & label forgery.
    """
    clean = _evaluate_archive_protocol(
        n_pairs=n_pairs,
        seed=seed,
        side_channel_leak_prob=0.0,
        cert_corruption_rate=0.0,
        redundant_backup_cert=True,
        label_tamper_rate=0.0,
    )
    fair_bit_ctrl = _evaluate_archive_protocol(
        n_pairs=n_pairs,
        seed=2127,
        side_channel_leak_prob=0.5,
        cert_corruption_rate=0.0,
        redundant_backup_cert=True,
        label_tamper_rate=0.0,
    )
    falsif_leaky = _evaluate_archive_protocol(
        n_pairs=n_pairs,
        seed=seed + 101,
        side_channel_leak_prob=0.90,
        cert_corruption_rate=0.0,
        redundant_backup_cert=True,
        label_tamper_rate=0.0,
    )
    falsif_corrupt = _evaluate_archive_protocol(
        n_pairs=n_pairs,
        seed=seed + 202,
        side_channel_leak_prob=0.0,
        cert_corruption_rate=0.15,
        redundant_backup_cert=False,
        label_tamper_rate=0.10,
    )

    falsif_all_failed_as_expected = bool(
        (not falsif_leaky["anonymity_audit_passed"])
        and falsif_leaky["population_leakage_detected"]
        and (not falsif_leaky["overall_audit_passed"])
        and (not fair_bit_ctrl["population_leakage_detected"])
        and (not falsif_corrupt["validity_audit_passed"])
        and (not falsif_corrupt["withdrawal_audit_passed"])
        and (not falsif_corrupt["labeled_audit_passed"])
        and (not falsif_corrupt["overall_audit_passed"])
        and (falsif_corrupt["hmac_tamper_caught"] == falsif_corrupt["hmac_tamper_injected"])
    )
    assert clean["overall_audit_passed"], "Clean archive audit unexpectedly failed!"
    assert falsif_all_failed_as_expected, "Falsification or fair-bit audit failed!"

    return {
        **clean,
        "fair_bit_control_oos_seed2127": fair_bit_ctrl,
        "falsification_leaky_side_channel": falsif_leaky,
        "falsification_corrupted_certs_and_labels": falsif_corrupt,
        "falsification_suite_all_detected_failure": falsif_all_failed_as_expected,
    }


# ---------------------------------------------------------------------------
# Real Branch-and-Bound Node-LP Infeasibility Stream (Claude §4.4)
# ---------------------------------------------------------------------------

def solve_mip_bnb_with_farkas_cache(
    name: str,
    c: np.ndarray,
    A_cons: np.ndarray | sparse.csc_matrix,
    b_cons: np.ndarray,
    max_nodes: int = 1200,
    cache_cap: int = 64,
    int_tol: float = 1e-6,
) -> dict:
    """Solve a binary combinatorial MIP `min c^T x s.t. A_cons x <= b_cons, x in {0, 1}^n`
    via a real depth-first Branch-and-Bound tree (branching cuts `x_j <= floor(x_j*)` /
    `x_j >= ceil(x_j*)`) and measure exact-rational Farkas certificate reuse across the
    genuine B&B infeasible node-LP stream!

    Every node LP shares the EXACT same canonical matrix `A = [A_cons; I; -I]` (where the last
    `2n` rows encode variable upper/lower bounds `x_j <= u_j` and `-x_j <= -l_j`), so branching
    perturbs ONLY the RHS vector `b_node` naturally as part of real combinatorial search.

    Also runs an uncached fresh-HiGHS B&B tree on the identical instance and verifies:
      - exact match of optimal MIP objective value,
      - 0 false positives (every exact-rational cache hit independently confirmed infeasible by HiGHS),
      - exact separation between trivial 2-row proportional hits and multi-constraint (`nnz > 2`) hits.
    """
    A_c = A_cons.tocsc() if sparse.issparse(A_cons) else sparse.csc_matrix(np.asarray(A_cons, dtype=float))
    b_c = np.asarray(b_cons, dtype=float)
    c_vec = np.asarray(c, dtype=float)
    m_cons, n = A_c.shape

    eye_n = sparse.eye(n, format="csc", dtype=float)
    A_full = sparse.vstack([A_c, eye_n, -eye_n], format="csc")
    row_names = (
        [f"cons_{i}" for i in range(m_cons)]
        + [f"bnd_up_x{j}" for j in range(n)]
        + [f"bnd_lo_x{j}" for j in range(n)]
    )
    b_root = np.concatenate([b_c, np.ones(n, dtype=float), np.zeros(n, dtype=float)])
    lp_stub = CanonicalLP(
        name=name,
        A=A_full,
        b=b_root,
        c=c_vec,
        row_names=row_names,
        col_names=[f"x{j}" for j in range(n)],
    )
    pair_info = detect_paired_equality_rows(lp_stub)
    neg_prop_groups = pair_info["neg_proportional_groups"]

    def _make_b_node(lo: list[int], up: list[int]) -> np.ndarray:
        bn = b_root.copy()
        for j in range(n):
            bn[m_cons + j] = float(up[j])
            bn[m_cons + n + j] = float(-lo[j])
        return bn

    # --- 1. Fresh-HiGHS Branch-and-Bound baseline (no certificate cache) ---
    t_fresh0 = time.perf_counter()
    best_obj_fresh = math.inf
    best_x_fresh: list[int] | None = None
    # Stack entries: (lo, up, parent_lp_lower_bound) — preserves exact LIFO DFS order!
    stack_f: list[tuple[list[int], list[int], float]] = [([0] * n, [1] * n, -math.inf)]
    nodes_fresh = 0
    infeas_nodes_fresh = 0
    solver_error_nodes_fresh = 0
    while stack_f and nodes_fresh < max_nodes:
        lo, up, _node_lb = stack_f.pop()
        nodes_fresh += 1
        bn = _make_b_node(lo, up)
        res = linprog(c=c_vec, A_ub=A_full, b_ub=bn, bounds=(None, None), method="highs")
        if res.status == 2:
            infeas_nodes_fresh += 1
            continue
        if res.status != 0:
            solver_error_nodes_fresh += 1
            continue
        if res.fun >= best_obj_fresh - 1e-7:
            continue
        x = np.asarray(res.x, dtype=float)
        frac_idx = -1
        best_dist = 1.0
        for j in range(n):
            d = abs(x[j] - round(x[j]))
            if d > int_tol and abs(x[j] - 0.5) < best_dist:
                best_dist = abs(x[j] - 0.5)
                frac_idx = j
        if frac_idx == -1:
            best_obj_fresh = float(res.fun)
            best_x_fresh = [int(round(v)) for v in x]
        else:
            # Push right (x_j >= 1) and left (x_j <= 0)
            lo_r, up_r = list(lo), list(up)
            lo_r[frac_idx] = 1
            lo_l, up_l = list(lo), list(up)
            up_l[frac_idx] = 0
            stack_f.append((lo_r, up_r, float(res.fun)))
            stack_f.append((lo_l, up_l, float(res.fun)))
    t_fresh_sec = time.perf_counter() - t_fresh0

    def _finalize_bnb_status(
        best_obj: float,
        remaining_stack: list[tuple[list[int], list[int], float]],
        err_nodes: int,
    ) -> tuple[str, float | None, float | None]:
        if err_nodes > 0:
            return "solver_error", None, None
        if not remaining_stack:
            if math.isinf(best_obj):
                return "infeasible", None, None
            return "optimal", round(best_obj, 6), 0.0
        open_lb = min(item[2] for item in remaining_stack)
        if not math.isinf(best_obj):
            bb = min(best_obj, open_lb) if not math.isinf(open_lb) else open_lb
        else:
            bb = open_lb
        best_bound = None if math.isinf(bb) else round(float(bb), 6)
        gap = (
            None
            if (math.isinf(best_obj) or best_bound is None)
            else round(max(0.0, float(best_obj - bb)), 6)
        )
        return "node_cap_reached", best_bound, gap

    status_fresh, best_bound_fresh, gap_fresh = _finalize_bnb_status(
        best_obj_fresh, stack_f, solver_error_nodes_fresh
    )

    # --- 2. Branch-and-Bound with Exact-Rational Farkas Certificate Cache ---
    t_cached0 = time.perf_counter()
    best_obj_cached = math.inf
    best_x_cached: list[int] | None = None
    stack_c: list[tuple[list[int], list[int], float]] = [([0] * n, [1] * n, -math.inf)]
    exact_cache: list[ExactRationalFarkasRay] = []
    nodes_cached = 0
    infeas_nodes_cached = 0
    solver_error_nodes_cached = 0
    trivial_2row_hits = 0
    cache_hits = 0
    cache_hits_nnz_gt2 = 0
    false_positives = 0
    refine_attempts = 0
    refine_successes = 0
    t_check_sec = 0.0
    t_extract_sec = 0.0
    t_refine_sec = 0.0
    ray_nnzs: list[int] = []

    while stack_c and nodes_cached < max_nodes:
        lo, up, _node_lb = stack_c.pop()
        nodes_cached += 1
        bn = _make_b_node(lo, up)

        # Check trivial exact 2-row proportional baseline
        has_2row, _ = scan_exact_2row_proportional_conflicts(bn, neg_prop_groups)
        if has_2row:
            trivial_2row_hits += 1

        # Screen exact-rational Farkas cache BEFORE calling HiGHS
        hit_q, win_q, dt_chk = verify_farkas_exact_rational_cache(exact_cache, bn)
        t_check_sec += dt_chk
        if hit_q:
            infeas_nodes_cached += 1
            cache_hits += 1
            if exact_cache[win_q].nnz > 2:
                cache_hits_nnz_gt2 += 1
            # Independent soundness audit (timed outside cached wall-clock!)
            t_aud0 = time.perf_counter()
            f_audit, _ = check_lp_feasibility(A_full, bn)
            t_cached0 += (time.perf_counter() - t_aud0)
            if f_audit:
                false_positives += 1
            continue

        res = linprog(c=c_vec, A_ub=A_full, b_ub=bn, bounds=(None, None), method="highs")
        if res.status == 2:
            infeas_nodes_cached += 1
            if len(exact_cache) < cache_cap:
                y_cert, dt_ex, _ = extract_farkas_certificate(A_full, bn)
                t_extract_sec += dt_ex
                if y_cert is not None:
                    refine_attempts += 1
                    ray_q, dt_ref = refine_farkas_exact_rational(A_full, bn, y_cert)
                    t_refine_sec += dt_ref
                    if ray_q is not None:
                        refine_successes += 1
                        exact_cache.append(ray_q)
                        ray_nnzs.append(ray_q.nnz)
            continue
        if res.status != 0:
            solver_error_nodes_cached += 1
            continue

        if res.fun >= best_obj_cached - 1e-7:
            continue
        x = np.asarray(res.x, dtype=float)
        frac_idx = -1
        best_dist = 1.0
        for j in range(n):
            d = abs(x[j] - round(x[j]))
            if d > int_tol and abs(x[j] - 0.5) < best_dist:
                best_dist = abs(x[j] - 0.5)
                frac_idx = j
        if frac_idx == -1:
            best_obj_cached = float(res.fun)
            best_x_cached = [int(round(v)) for v in x]
        else:
            lo_r, up_r = list(lo), list(up)
            lo_r[frac_idx] = 1
            lo_l, up_l = list(lo), list(up)
            up_l[frac_idx] = 0
            stack_c.append((lo_r, up_r, float(res.fun)))
            stack_c.append((lo_l, up_l, float(res.fun)))

    t_cached_sec = time.perf_counter() - t_cached0
    status_cached, best_bound_cached, gap_cached = _finalize_bnb_status(
        best_obj_cached, stack_c, solver_error_nodes_cached
    )

    assert false_positives == 0, f"B&B exact-rational Farkas false positive on {name}!"
    both_finite_match = (
        (not math.isinf(best_obj_fresh))
        and (not math.isinf(best_obj_cached))
        and abs(best_obj_fresh - best_obj_cached) <= 1e-6
    )
    both_proven_infeasible = (status_fresh == "infeasible" and status_cached == "infeasible")
    incumbent_match = bool(both_finite_match or both_proven_infeasible)
    if (not math.isinf(best_obj_fresh)) or (not math.isinf(best_obj_cached)):
        assert both_finite_match, f"B&B incumbent mismatch on {name}: {best_obj_fresh} vs {best_obj_cached}"
    certified_optimal = bool(
        status_fresh == "optimal" and status_cached == "optimal" and both_finite_match
    )

    incumbent_slacks_cached: list[float] | None = None
    if best_x_cached is not None:
        slacks_arr = b_c - (A_c @ np.asarray(best_x_cached, dtype=float))
        incumbent_slacks_cached = [
            int(round(v)) if abs(v - round(v)) < 1e-9 else round(float(v), 6)
            for v in slacks_arr
        ]

    inc_fresh_val = None if math.isinf(best_obj_fresh) else round(best_obj_fresh, 6)
    inc_cached_val = None if math.isinf(best_obj_cached) else round(best_obj_cached, 6)

    return {
        "name": name,
        "vars_n": int(n),
        "cons_m": int(m_cons),
        "total_rows_with_bounds": int(A_full.shape[0]),
        "max_nodes_cap": int(max_nodes),
        "nodes_explored": int(nodes_cached),
        "nodes_fresh_baseline": int(nodes_fresh),
        "open_nodes_remaining_cached": int(len(stack_c)),
        "open_nodes_remaining_fresh": int(len(stack_f)),
        "infeasible_nodes": int(infeas_nodes_cached),
        "solver_error_nodes_fresh": int(solver_error_nodes_fresh),
        "solver_error_nodes_cached": int(solver_error_nodes_cached),
        "trivial_2row_proportional_hits": int(trivial_2row_hits),
        "exact_farkas_cache_hits": int(cache_hits),
        "exact_farkas_hits_nnz_gt_2": int(cache_hits_nnz_gt2),
        "raw_infeas_reuse_rate": float(cache_hits / max(1, infeas_nodes_cached)),
        "nnz_gt2_infeas_reuse_rate": float(cache_hits_nnz_gt2 / max(1, infeas_nodes_cached)),
        "rays_stored": int(len(exact_cache)),
        "ray_nnz_min": int(min(ray_nnzs)) if ray_nnzs else 0,
        "ray_nnz_median": float(np.median(ray_nnzs)) if ray_nnzs else 0.0,
        "ray_nnz_max": int(max(ray_nnzs)) if ray_nnzs else 0,
        "exact_refine_attempts": int(refine_attempts),
        "exact_refine_successes": int(refine_successes),
        "false_positives": int(false_positives),
        # Explicit separation of incumbent, best_bound, gap, and termination status (Review IX)
        "status": status_cached,
        "status_fresh": status_fresh,
        "status_cached": status_cached,
        "incumbent": inc_cached_val,
        "incumbent_fresh": inc_fresh_val,
        "incumbent_cached": inc_cached_val,
        "best_bound": best_bound_cached,
        "best_bound_fresh": best_bound_fresh,
        "best_bound_cached": best_bound_cached,
        "gap": gap_cached,
        "gap_fresh": gap_fresh,
        "gap_cached": gap_cached,
        "certified_optimal": certified_optimal,
        "incumbent_exact_match": incumbent_match,
        "incumbent_solution_cached": best_x_cached,
        "incumbent_slacks_cached": incumbent_slacks_cached,
        # Legacy key aliases preserved for backward compatibility (documented as incumbent unless status=='optimal')
        "optimal_obj_fresh": inc_fresh_val,
        "optimal_obj_cached": inc_cached_val,
        "optimal_obj_exact_match": incumbent_match,
        "fresh_bnb_ms": round(t_fresh_sec * 1000.0, 2),
        "cached_bnb_all_in_ms": round(t_cached_sec * 1000.0, 2),
        "cache_check_ms": round(t_check_sec * 1000.0, 2),
        "cache_extract_ms": round(t_extract_sec * 1000.0, 2),
        "cache_refine_ms": round(t_refine_sec * 1000.0, 2),
        "net_bnb_speedup": round(t_fresh_sec / max(t_cached_sec, 1e-9), 3),
    }
