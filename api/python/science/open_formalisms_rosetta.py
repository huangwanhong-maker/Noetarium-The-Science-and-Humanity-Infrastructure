"""Unified Phase VIII Capstone Synthesis, Common-World DP & Integrity Ledger Engine for Paper P19.

Paper P19: *Evolving Science Through Open Self-Evolving Languages: Verification,
Co-Emergent Evaluation, and Humanist Formalism Evolution* (Capstone Rosetta Treatise; ADR 0248).

This module provides five strictly separated, deterministic, zero-fallback scientific components:

1. **Common-World Rectangular-Uncertainty Policy Comparator (P19 Theorem 1)**:
   Exact arbitrary-precision rational (`fractions.Fraction`) joint dynamic programming over
   finite-horizon rectangular-uncertainty history trees (`RectLeaf`, `RectNode`) with strict
   pre-conversion scalar validation (accepting ONLY `int`, `np.integer`, finite binary64
   `float`/`np.float64`, and exact `Fraction`; explicitly rejecting `bool`, `Decimal`,
   `np.longdouble`, non-binary64 NumPy floats, `NaN`, `Inf`, negative weights, empty rows,
   inverted intervals, and non-simplex distributions BEFORE any conversion), conservative
   renormalization error enclosure `L_raw > (p + q) * R_scale * ((1 + delta_eff)**N - 1)`,
   independent exact + float64 witness-world verification, exact piecewise-affine rational
   dominance thresholds `rho*` for the four fixed-mixture reference policies
   (`(5945/8624, 5500/12909, 520/1179)` independent; `(275/1178, 5500/21943, 2600/10619)` shared),
   explicit action-restricted and class-wide (all no-external mixtures) comparator sensitivity
   showing where strict intervals disappear under action restriction, and exact pre-clipping
   critical widening radii `h*`.

2. **Disjunctive Support, Hitting-Set Duality, Three-Clock Chronology & Bridged Synthesis Engine**:
   Strict distinction between the empty support family `[]` (no support -> `False`, minimal cut
   `[[]]`), the family containing the empty support `[[]]` (tautological zero-dependency support
   -> `True`, minimal cuts `[]`), and `None` (default conjunctive support); exhaustive 2,048-case
   3-leaf hitting-set duality verification; three-clock separation (`t_eff`, `t_obs`, `recorded_at`);
   strict pre-comparison rejection of non-finite clocks; insertion-order-invariant equal-timestamp
   tie handling; snapshot identity binding supports + ledger state; and `Bridges.lean` derivability
   and monitoring-coverage verification (`interface_gap` vs `with_bridges`).

3. **Dynamic Non-Decoupled Phase VIII Cross-Domain Integrity Ledger**:
   Dynamically loads the freshly sealed Phase VIII result JSONs of all 23 empirical
   companion monographs (P01--P18, P20, P21, P23, P24, P25) relative to the
   workspace root (zero hardcoded machine paths, zero silent `.get(..., default)`
   fallbacks, zero cross-domain composite averaging, zero literal summary sentences,
   and zero literal disclosure flags). Every boolean predicate and comparative summary
   phrase is decided strictly BEFORE rounding on raw validated fields.

4. **Live 23-Engine Contract Audit & Kernel-Derived Phase VIII Lean 4.36.0 Matrix**:
   Programmatically imports all 23 Wave 1--6 Python engines in `api/python/science/`
   and runs live mathematical contract probes (23/23), alongside live `#print axioms`
   and `.lean` source resolution reconciled with the Lean 4.36.0 kernel environment
   audit (`1,060` audited declarations = `1,059` theorems + `1` `def` `assemble_epi`;
   `110` zero-axiom + `950` standard-axiom; `0` `sorry`, `0` custom axioms; `45` project
   modules = `43` declaration-bearing + `2` roots; `20` declarations in
   `OpenFormalismsSynthesis`).

5. **Illustrative Analytical Phase Surface (`q` x `tau_2 / tau_1` x Register O)**:
   Clearly labeled closed-form analytical coupling of `coemergent_evaluation.consensus_audit_map`
   and `claim_vitality.freshness_exp` with cross-platform canonical float formatting.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from decimal import Decimal
from fractions import Fraction
import hashlib
import importlib
import itertools
import json
import math
import pathlib
import re
from typing import Any, Callable, Sequence

import numpy as np

from science import (
    claim_vitality,
    coemergent_evaluation,
    lean as lean_registry,
    open_cic,
)

ROOT = pathlib.Path(__file__).resolve().parents[3]
REPORTS_ROOT = ROOT / "knowlege-dissimulation-space" / "02-proposals-and-reports"

STAGE_NAMES: tuple[str, ...] = (
    "stage1_closed_binary",
    "stage2_static_multiaxis",
    "stage3_endogenous",
    "stage4_transboundary_open",
)

STAGE_LABELS: dict[str, str] = {
    "stage1_closed_binary": "Stage 1: Closed Binary Verifier",
    "stage2_static_multiaxis": "Stage 2: Static Multi-Axis Evaluator",
    "stage3_endogenous": "Stage 3: Endogenous Evaluator",
    "stage4_transboundary_open": "Stage 4: Trans-Boundary Open Stack",
}

WAVE1_TO_6_ENGINE_NAMES: tuple[str, ...] = (
    "open_cic",
    "revision_rights",
    "claim_vitality",
    "proof_generativity",
    "closure_lattice",
    "repair_elegance",
    "ai_science_verification",
    "mortal_invariants",
    "proof_maintenance_thermo",
    "constraint_stress",
    "bio_constraint_closure",
    "dual_evolutionary_verification",
    "coemergent_evaluation",
    "humanist_governance",
    "dying_proof_detection",
    "process_mining",
    "fixation_escape",
    "search_open_language",
    "legal_interpretation_fibers",
    "horizon_entrenchment",
    "generative_invariant_taxonomy",
    "morphogenetic_cultivation",
    "morphogenetic_ea",
)


# =============================================================================
# 1. Common-World Rectangular-Uncertainty Policy Comparator (P19 Theorem 1)
# =============================================================================

DEFAULT_SIMPLEX_TOL: float = 1e-12
NumericScalar = float | int | Fraction


def _to_exact_fraction(val: Any, name: str) -> Fraction:
    """Strictly validate scalar type BEFORE converting to exact `Fraction`.

    Accepted scalar types:
      - `fractions.Fraction` (exact rational, preserved losslessly)
      - `int` and `numpy.integer` (excluding `bool` / `numpy.bool_`)
      - finite IEEE-754 binary64 `float` and `numpy.float64`

    Explicitly rejected BEFORE any float coercion:
      - `bool` / `numpy.bool_` (`TypeError`)
      - `decimal.Decimal` (`TypeError`; convert explicitly via `Fraction(d)` at call site)
      - `numpy.longdouble` and all non-binary64 `numpy.floating` types (`TypeError`;
        prevents silent rounding sign flips such as `1/2 - 2^-57` vs `1/2 - 2^-58`)
      - `NaN`, `+Inf`, `-Inf` (`ValueError`)
      - any other object (`TypeError`)
    """
    if isinstance(val, (bool, np.bool_)):
        raise TypeError(f"{name} must be int, finite binary64 float, or Fraction, not bool: {val!r}")
    if isinstance(val, Decimal):
        raise TypeError(
            f"{name} rejects Decimal scalar ({val!r}) to avoid silent precision coercion; "
            "pass exact Fraction(val) explicitly"
        )
    if isinstance(val, Fraction):
        return val
    if isinstance(val, (int, np.integer)):
        return Fraction(int(val))
    if isinstance(val, np.floating) and not isinstance(val, np.float64):
        raise TypeError(
            f"{name} rejects non-binary64 NumPy floating scalar {type(val).__name__} ({val!r}) "
            "before float conversion; pass exact Fraction(*val.as_integer_ratio()) explicitly"
        )
    if type(val) is float or isinstance(val, np.float64):
        fval = float(val)
        if not math.isfinite(fval):
            raise ValueError(f"{name} must be finite (no NaN/Inf), got {val!r}")
        return Fraction(fval)
    raise TypeError(
        f"{name} accepts only int, finite binary64 float, or exact Fraction; "
        f"got unsupported scalar type {type(val).__name__}: {val!r}"
    )


def _validate_simplex_row(
    row: Sequence[NumericScalar],
    name: str,
    tol_q: Fraction,
) -> tuple[Fraction, ...]:
    """Validate a nonempty, finite, nonnegative probability row within `tol_q` of unit sum."""
    if not row:
        raise ValueError(f"{name} must be a nonempty probability row")
    row_q: list[Fraction] = []
    for idx, x in enumerate(row):
        xq = _to_exact_fraction(x, f"{name}[{idx}]")
        if xq < 0:
            raise ValueError(f"{name}[{idx}] contains negative probability: {x!r} in {tuple(row)!r}")
        row_q.append(xq)
    row_sum = sum(row_q, Fraction(0))
    if abs(row_sum - Fraction(1)) > tol_q:
        raise ValueError(
            f"{name} must sum to 1 within tolerance {float(tol_q):.3e}; "
            f"got sum={float(row_sum):.15g} from {tuple(row)!r}"
        )
    return tuple(row_q)


def _format_fraction(q: Fraction) -> str:
    """Canonical exact rational string `num/den` (or `num` for integers)."""
    if q.denominator == 1:
        return str(q.numerator)
    return f"{q.numerator}/{q.denominator}"


@dataclass(frozen=True)
class RectLeaf:
    """Terminal node with admissible finite mean outcome interval `[lo, hi]`."""

    lo: NumericScalar
    hi: NumericScalar
    label: str = ""

    def __post_init__(self) -> None:
        lo_q = _to_exact_fraction(self.lo, "RectLeaf.lo")
        hi_q = _to_exact_fraction(self.hi, "RectLeaf.hi")
        if lo_q > hi_q:
            raise ValueError(f"RectLeaf requires finite lo <= hi, got [{self.lo}, {self.hi}]")


@dataclass(frozen=True)
class RectNode:
    """Internal decision node over shared action/response vocabulary on a history tree.

    `row_vertices[a]` is a nonempty sequence of admissible probability vectors
    over responses `0 .. nY - 1` spanning the local convex polytope `K_{ha}`.
    By default (`simplex_tol = 1e-12`), every policy and nature response row must
    lie on the exact simplex up to float64 representation accuracy (`1e-12`).
    Passing an explicit renormalization tolerance `0 <= simplex_tol < 1` permits
    imperfectly normalized empirical rows while triggering the conservative
    renormalization margin `2 * ((1 + delta_tol)^N - 1) + eps_arith` inside
    `solve_rectangular_common_world_dp`.
    """

    actions: tuple[str, ...]
    pi_probs: tuple[NumericScalar, ...]
    sigma_probs: tuple[NumericScalar, ...]
    row_vertices: tuple[tuple[tuple[NumericScalar, ...], ...], ...]
    children: tuple[tuple[RectLeaf | RectNode, ...], ...]
    label: str = ""
    simplex_tol: NumericScalar = DEFAULT_SIMPLEX_TOL

    def __post_init__(self) -> None:
        tol_q = _to_exact_fraction(self.simplex_tol, "RectNode.simplex_tol")
        if tol_q < 0 or tol_q >= 1:
            raise ValueError(
                f"RectNode.simplex_tol must lie in [0, 1), got {self.simplex_tol!r}"
            )
        nA = len(self.actions)
        if nA == 0:
            raise ValueError("RectNode requires at least one action")
        if len(self.pi_probs) != nA or len(self.sigma_probs) != nA:
            raise ValueError(
                f"Policy lengths ({len(self.pi_probs)}, {len(self.sigma_probs)}) must match actions ({nA})"
            )
        if len(self.row_vertices) != nA or len(self.children) != nA:
            raise ValueError("row_vertices and children must match action count")

        _validate_simplex_row(self.pi_probs, "pi_probs", tol_q)
        _validate_simplex_row(self.sigma_probs, "sigma_probs", tol_q)

        for a_idx in range(nA):
            verts_a = self.row_vertices[a_idx]
            ch_a = self.children[a_idx]
            if not verts_a:
                raise ValueError(f"Action {a_idx} requires at least one response vertex")
            nY = len(ch_a)
            if nY == 0:
                raise ValueError(f"Action {a_idx} requires at least one response child")
            for y_idx, child in enumerate(ch_a):
                if not isinstance(child, (RectLeaf, RectNode)):
                    raise ValueError(
                        f"Child ({a_idx}, {y_idx}) must be RectLeaf or RectNode, got {type(child).__name__}"
                    )
            for v_idx, row in enumerate(verts_a):
                if not row:
                    raise ValueError(f"Vertex ({a_idx}, {v_idx}) must be a nonempty probability row")
                if len(row) != nY:
                    raise ValueError(f"Vertex ({a_idx}, {v_idx}) length {len(row)} != {nY}")
                _validate_simplex_row(row, f"row_vertices[{a_idx}][{v_idx}]", tol_q)


RectTree = RectLeaf | RectNode


def _tree_soundness_stats(tree: RectTree) -> tuple[int, Fraction, Fraction, Fraction]:
    """Validate tree recursively and return `(N_row_factors, delta_actual, max_explicit_tol, max_abs_reward)`.

    Each `RectNode` along a root-to-leaf trajectory contributes `2` row factors
    (one policy row and one nature response row).
    """
    if isinstance(tree, RectLeaf):
        lo_q = _to_exact_fraction(tree.lo, "RectLeaf.lo")
        hi_q = _to_exact_fraction(tree.hi, "RectLeaf.hi")
        if lo_q > hi_q:
            raise ValueError(f"RectLeaf requires finite lo <= hi, got [{tree.lo}, {tree.hi}]")
        return (0, Fraction(0), Fraction(0), max(abs(lo_q), abs(hi_q)))

    if not isinstance(tree, RectNode):
        raise ValueError(f"Expected RectLeaf or RectNode, got {type(tree).__name__}")

    tol_q = _to_exact_fraction(tree.simplex_tol, "RectNode.simplex_tol")
    if tol_q < 0 or tol_q >= 1:
        raise ValueError(f"RectNode.simplex_tol must lie in [0, 1), got {tree.simplex_tol!r}")

    pi_q = _validate_simplex_row(tree.pi_probs, "pi_probs", tol_q)
    sig_q = _validate_simplex_row(tree.sigma_probs, "sigma_probs", tol_q)

    delta_actual = max(abs(sum(pi_q, Fraction(0)) - 1), abs(sum(sig_q, Fraction(0)) - 1))
    default_tol_q = Fraction(DEFAULT_SIMPLEX_TOL)
    max_explicit_tol = tol_q if tol_q > default_tol_q else Fraction(0)
    max_child_factors = 0
    max_abs_reward = Fraction(0)

    for a_idx in range(len(tree.actions)):
        verts_a = tree.row_vertices[a_idx]
        ch_a = tree.children[a_idx]
        if not verts_a or not ch_a:
            raise ValueError(f"Action {a_idx} must have nonempty vertices and children")
        for v_idx, row in enumerate(verts_a):
            row_q = _validate_simplex_row(row, f"row_vertices[{a_idx}][{v_idx}]", tol_q)
            delta_actual = max(delta_actual, abs(sum(row_q, Fraction(0)) - 1))
        for child in ch_a:
            c_n, c_delta, c_tol, c_rmax = _tree_soundness_stats(child)
            max_child_factors = max(max_child_factors, c_n)
            delta_actual = max(delta_actual, c_delta)
            max_explicit_tol = max(max_explicit_tol, c_tol)
            max_abs_reward = max(max_abs_reward, c_rmax)

    return (2 + max_child_factors, delta_actual, max_explicit_tol, max_abs_reward)


def _eval_world_policy_exact(
    tree: RectTree,
    world: dict[str, Any],
    use_pi: bool,
) -> Fraction:
    """Independently compute exact `V_w^pi(tree)` or `V_w^sigma(tree)` in `Fraction`."""
    if isinstance(tree, RectLeaf):
        lo_q = _to_exact_fraction(tree.lo, "RectLeaf.lo")
        hi_q = _to_exact_fraction(tree.hi, "RectLeaf.hi")
        r_q = _to_exact_fraction(world["r"], "witness.r")
        if r_q < lo_q or r_q > hi_q:
            raise ValueError(f"Witness mean {r_q} outside [{lo_q}, {hi_q}]")
        return r_q

    probs = tree.pi_probs if use_pi else tree.sigma_probs
    total = Fraction(0)
    for a_idx, prob_a in enumerate(probs):
        prob_q = _to_exact_fraction(prob_a, f"policy[{a_idx}]")
        v_idx = int(world["vertex_idx"][a_idx])
        row = tree.row_vertices[a_idx][v_idx]
        sub_val = Fraction(0)
        for y_idx, ky in enumerate(row):
            ky_q = _to_exact_fraction(ky, f"row[{a_idx}][{v_idx}][{y_idx}]")
            sub_val += ky_q * _eval_world_policy_exact(
                tree.children[a_idx][y_idx],
                world["children"][a_idx][y_idx],
                use_pi=use_pi,
            )
        total += prob_q * sub_val
    return total


def _eval_world_policy(
    tree: RectTree,
    world: dict[str, Any],
    use_pi: bool,
) -> float:
    """Independently compute float64 `V_w^pi(tree)` or `V_w^sigma(tree)` for a witness world."""
    if isinstance(tree, RectLeaf):
        lo_f = float(tree.lo)
        hi_f = float(tree.hi)
        r = float(world["r"])
        if not math.isfinite(r) or r < lo_f - 1e-12 or r > hi_f + 1e-12:
            raise ValueError(f"Witness mean {r} outside [{lo_f}, {hi_f}]")
        return r

    probs = tree.pi_probs if use_pi else tree.sigma_probs
    tol_f = float(tree.simplex_tol)
    total = 0.0
    for a_idx, prob_a in enumerate(probs):
        v_idx = int(world["vertex_idx"][a_idx])
        row = tree.row_vertices[a_idx][v_idx]
        row_f = [float(x) for x in row]
        if (
            any((not math.isfinite(x)) or x < 0.0 for x in row_f)
            or abs(sum(row_f) - 1.0) > tol_f + 1e-12
        ):
            raise ValueError(f"Invalid probability row {row} at action {a_idx}")
        sub_val = 0.0
        for y_idx, ky in enumerate(row_f):
            sub_val += ky * _eval_world_policy(
                tree.children[a_idx][y_idx],
                world["children"][a_idx][y_idx],
                use_pi=use_pi,
            )
        total += float(prob_a) * sub_val
    return total


def _solve_single_policy_extrema_exact(tree: RectTree, use_pi: bool) -> tuple[Fraction, Fraction]:
    """Compute exact standalone `[min_m V_m(policy), max_m V_m(policy)]` in `Fraction`."""
    if isinstance(tree, RectLeaf):
        return (
            _to_exact_fraction(tree.lo, "RectLeaf.lo"),
            _to_exact_fraction(tree.hi, "RectLeaf.hi"),
        )
    probs = tree.pi_probs if use_pi else tree.sigma_probs
    lo_sum = Fraction(0)
    hi_sum = Fraction(0)
    for a_idx, prob_a in enumerate(probs):
        prob_q = _to_exact_fraction(prob_a, f"policy[{a_idx}]")
        child_bounds = [
            _solve_single_policy_extrema_exact(c, use_pi=use_pi)
            for c in tree.children[a_idx]
        ]
        row_lo_vals = [
            sum(
                _to_exact_fraction(ky, f"row[{a_idx}][{v_idx}][{y}]") * child_bounds[y][0]
                for y, ky in enumerate(row)
            )
            for v_idx, row in enumerate(tree.row_vertices[a_idx])
        ]
        row_hi_vals = [
            sum(
                _to_exact_fraction(ky, f"row[{a_idx}][{v_idx}][{y}]") * child_bounds[y][1]
                for y, ky in enumerate(row)
            )
            for v_idx, row in enumerate(tree.row_vertices[a_idx])
        ]
        lo_sum += prob_q * min(row_lo_vals)
        hi_sum += prob_q * max(row_hi_vals)
    return (lo_sum, hi_sum)


def _solve_single_policy_extrema(tree: RectTree, use_pi: bool) -> tuple[float, float]:
    """Compute float64 view of exact standalone `[min_m V_m(policy), max_m V_m(policy)]`."""
    lo_q, hi_q = _solve_single_policy_extrema_exact(tree, use_pi=use_pi)
    return (float(lo_q), float(hi_q))


def _rect_dp_recurse_exact(
    tree: RectTree,
    p_q: Fraction,
    q_q: Fraction,
) -> tuple[Fraction, Fraction, dict[str, Any], dict[str, Any]]:
    """Exact rational backward recursion on path-mass pairs `(p, q)` with endpoint witnesses."""
    if isinstance(tree, RectLeaf):
        lo_q = _to_exact_fraction(tree.lo, "RectLeaf.lo")
        hi_q = _to_exact_fraction(tree.hi, "RectLeaf.hi")
        diff = p_q - q_q
        v_lo = diff * lo_q
        v_hi = diff * hi_q
        if v_lo <= v_hi:
            return (v_lo, v_hi, {"r": lo_q}, {"r": hi_q})
        return (v_hi, v_lo, {"r": hi_q}, {"r": lo_q})

    L_total = Fraction(0)
    U_total = Fraction(0)
    min_vidx: list[int] = []
    max_vidx: list[int] = []
    min_children: list[list[dict[str, Any]]] = []
    max_children: list[list[dict[str, Any]]] = []

    for a_idx in range(len(tree.actions)):
        p_a = p_q * _to_exact_fraction(tree.pi_probs[a_idx], f"pi_probs[{a_idx}]")
        q_a = q_q * _to_exact_fraction(tree.sigma_probs[a_idx], f"sigma_probs[{a_idx}]")
        child_res = [
            _rect_dp_recurse_exact(child, p_a, q_a) for child in tree.children[a_idx]
        ]
        child_L = [cr[0] for cr in child_res]
        child_U = [cr[1] for cr in child_res]
        min_children.append([cr[2] for cr in child_res])
        max_children.append([cr[3] for cr in child_res])

        best_L: Fraction | None = None
        best_L_idx = 0
        best_U: Fraction | None = None
        best_U_idx = 0
        for v_idx, row in enumerate(tree.row_vertices[a_idx]):
            val_L = sum(
                (
                    _to_exact_fraction(ky, f"row[{a_idx}][{v_idx}][{y}]") * child_L[y]
                    for y, ky in enumerate(row)
                ),
                Fraction(0),
            )
            val_U = sum(
                (
                    _to_exact_fraction(ky, f"row[{a_idx}][{v_idx}][{y}]") * child_U[y]
                    for y, ky in enumerate(row)
                ),
                Fraction(0),
            )
            if best_L is None or val_L < best_L:
                best_L = val_L
                best_L_idx = v_idx
            if best_U is None or val_U > best_U:
                best_U = val_U
                best_U_idx = v_idx

        assert best_L is not None and best_U is not None
        L_total += best_L
        U_total += best_U
        min_vidx.append(best_L_idx)
        max_vidx.append(best_U_idx)

    w_min = {"vertex_idx": min_vidx, "children": min_children}
    w_max = {"vertex_idx": max_vidx, "children": max_children}
    return (L_total, U_total, w_min, w_max)


def solve_rectangular_common_world_dp(
    tree: RectTree,
    p: NumericScalar = 1.0,
    q: NumericScalar = 1.0,
    delta_tol: NumericScalar | None = None,
) -> dict[str, Any]:
    """Solve P19 Theorem 1 exact common-world rectangular-uncertainty DP on finite history trees.

    Runs exact arbitrary-precision `Fraction` DP, validates all inputs and finite ordered
    outputs (`L <= U`), independently verifies both endpoint witness worlds in exact
    rational and float64 arithmetic, and enforces the proven conservative strict-advantage
    certificate margin:
        `L_raw > (p + q) * R_scale * ((1 + delta_eff)^N - 1) + eps_arith`
    (which reduces to `2 * ((1 + delta)^N - 1) + eps_arith` for `p = q = 1` and terminal
    rewards in `[0, 1]`), where `N` is the maximum number of policy + nature row factors on
    any trajectory and `delta_eff` covers all row-sum deviations and any explicit
    renormalization tolerance `delta_tol < 1`.
    """
    p_q = _to_exact_fraction(p, "p")
    q_q = _to_exact_fraction(q, "q")
    if p_q < 0 or q_q < 0:
        raise ValueError(f"Path masses p, q must be nonnegative, got p={p!r}, q={q!r}")

    delta_tol_q = Fraction(0) if delta_tol is None else _to_exact_fraction(delta_tol, "delta_tol")
    if delta_tol_q < 0 or delta_tol_q >= 1:
        raise ValueError(f"delta_tol must lie in [0, 1), got {delta_tol!r}")

    n_factors, delta_actual_q, max_explicit_tol_q, max_abs_reward_q = _tree_soundness_stats(tree)
    delta_eff_q = max(delta_actual_q, max_explicit_tol_q, delta_tol_q)
    if delta_eff_q >= 1:
        raise ValueError(f"Effective renormalization deviation must be < 1, got {float(delta_eff_q)}")

    L_q, U_q, w_min, w_max = _rect_dp_recurse_exact(tree, p_q=p_q, q_q=q_q)

    # Independent exact rational witness verification
    v_pi_min_q = _eval_world_policy_exact(tree, w_min, use_pi=True)
    v_sig_min_q = _eval_world_policy_exact(tree, w_min, use_pi=False)
    recomputed_L_q = p_q * v_pi_min_q - q_q * v_sig_min_q

    v_pi_max_q = _eval_world_policy_exact(tree, w_max, use_pi=True)
    v_sig_max_q = _eval_world_policy_exact(tree, w_max, use_pi=False)
    recomputed_U_q = p_q * v_pi_max_q - q_q * v_sig_max_q

    exact_witness_valid = (recomputed_L_q == L_q) and (recomputed_U_q == U_q)

    # Independent float64 witness cross-check
    L_val = float(L_q)
    U_val = float(U_q)
    p_f = float(p_q)
    q_f = float(q_q)
    recomputed_L_f = p_f * _eval_world_policy(tree, w_min, use_pi=True) - q_f * _eval_world_policy(
        tree, w_min, use_pi=False
    )
    recomputed_U_f = p_f * _eval_world_policy(tree, w_max, use_pi=True) - q_f * _eval_world_policy(
        tree, w_max, use_pi=False
    )
    float_witness_err = max(abs(recomputed_L_f - L_val), abs(recomputed_U_f - U_val))

    bounds_finite_and_ordered = bool(
        math.isfinite(L_val)
        and math.isfinite(U_val)
        and L_q <= U_q
        and L_val <= U_val
    )
    witness_verified = bool(
        exact_witness_valid
        and bounds_finite_and_ordered
        and math.isfinite(float_witness_err)
        and float_witness_err < 1e-11
    )

    pi_lo_q, pi_hi_q = _solve_single_policy_extrema_exact(tree, use_pi=True)
    sig_lo_q, sig_hi_q = _solve_single_policy_extrema_exact(tree, use_pi=False)
    sep_L_q = p_q * pi_lo_q - q_q * sig_hi_q
    sep_U_q = p_q * pi_hi_q - q_q * sig_lo_q

    # Exact conservative renormalization margin:
    # For terminal rewards bounded by R_scale >= 1 and at most N row factors on any trajectory:
    # |V_raw - V_norm| <= (p + q) * R_scale * ((1 + delta_eff)^N - 1).
    # Exact Fraction arithmetic inside DP yields arithmetic rounding enclosure eps_arith = 0.
    R_scale_q = max(Fraction(1), max_abs_reward_q)
    renorm_margin_q = (p_q + q_q) * R_scale_q * ((Fraction(1) + delta_eff_q) ** n_factors - Fraction(1))
    eps_arith_q = Fraction(0)
    strict_margin_q = renorm_margin_q + eps_arith_q

    strict_advantage_certified = bool(
        bounds_finite_and_ordered
        and witness_verified
        and L_q > strict_margin_q
    )
    spurious_separate_reversal = bool(
        strict_advantage_certified and sep_L_q < -strict_margin_q
    )

    common_width_q = U_q - L_q
    separate_width_q = sep_U_q - sep_L_q
    float_display_underflowed_nonzero_L = bool(L_q != 0 and L_val == 0.0)
    decision_cmp = ">" if L_q > strict_margin_q else "<="
    return {
        "common_world_L": float(L_q),
        "common_world_U": float(U_q),
        "common_world_L_exact": _format_fraction(L_q),
        "common_world_U_exact": _format_fraction(U_q),
        "common_world_width": float(common_width_q),
        "separate_interval_L": float(sep_L_q),
        "separate_interval_U": float(sep_U_q),
        "separate_interval_L_exact": _format_fraction(sep_L_q),
        "separate_interval_U_exact": _format_fraction(sep_U_q),
        "separate_interval_width": float(separate_width_q),
        "width_reduction": float(separate_width_q - common_width_q),
        "pi_marginal_interval": [float(pi_lo_q), float(pi_hi_q)],
        "sigma_marginal_interval": [float(sig_lo_q), float(sig_hi_q)],
        "witness_L_recomputed": float(recomputed_L_q),
        "witness_U_recomputed": float(recomputed_U_q),
        "witness_verification_max_err": float(float_witness_err),
        "exact_rational_witness_verified": bool(exact_witness_valid),
        "bounds_finite_and_ordered": bounds_finite_and_ordered,
        "witness_verified": witness_verified,
        "max_trajectory_row_factors": int(n_factors),
        "max_row_sum_deviation": float(delta_actual_q),
        "renormalization_tolerance_used": float(delta_eff_q),
        "conservative_strict_margin": float(strict_margin_q),
        "conservative_strict_margin_exact": _format_fraction(strict_margin_q),
        "arithmetic_enclosure_eps": float(eps_arith_q),
        "float_display_underflowed_nonzero_L": float_display_underflowed_nonzero_L,
        "exact_decision_summary": (
            f"L_exact={_format_fraction(L_q)} {decision_cmp} "
            f"margin_exact={_format_fraction(strict_margin_q)}"
        ),
        "strict_advantage_certified": strict_advantage_certified,
        "spurious_separate_reversal": spurious_separate_reversal,
    }


def run_p19_three_protocol_laboratory() -> dict[str, Any]:
    """Reproduce P19 Ch. 12 3-protocol laboratory, follow-up theta sweep, and countermodel (exact rational)."""
    lab_identical = RectNode(
        actions=("A", "B", "C"),
        pi_probs=(Fraction(1, 2), Fraction(1, 10), Fraction(2, 5)),
        sigma_probs=(Fraction(1, 5), Fraction(2, 5), Fraction(2, 5)),
        row_vertices=(((Fraction(1),),), ((Fraction(1),),), ((Fraction(1),),)),
        children=(
            (RectLeaf(Fraction(4, 5), Fraction(4, 5), "A"),),
            (RectLeaf(Fraction(3, 10), Fraction(3, 10), "B"),),
            (RectLeaf(Fraction(0), Fraction(1), "C"),),
        ),
        label="p19_three_protocol_identical_C",
    )
    res_identical = solve_rectangular_common_world_dp(lab_identical)

    def _build_followup_tree(theta_q: Fraction) -> RectNode:
        c_y0 = RectNode(
            actions=("L", "R"),
            pi_probs=(Fraction(3, 4), Fraction(1, 4)),
            sigma_probs=(Fraction(1, 2), Fraction(1, 2)),
            row_vertices=(((Fraction(1),),), ((Fraction(1),),)),
            children=(
                (RectLeaf(Fraction(0), Fraction(1), "0L"),),
                (RectLeaf(Fraction(0), Fraction(1), "0R"),),
            ),
            label="C_y0",
        )
        c_y1 = RectNode(
            actions=("L", "R"),
            pi_probs=(Fraction(1), Fraction(0)),
            sigma_probs=(Fraction(1, 2), Fraction(1, 2)),
            row_vertices=(((Fraction(1),),), ((Fraction(1),),)),
            children=(
                (RectLeaf(Fraction(0), Fraction(1), "1L"),),
                (RectLeaf(Fraction(0), Fraction(1), "1R"),),
            ),
            label="C_y1",
        )
        c_verts = ((Fraction(1), Fraction(0)), (Fraction(1) - theta_q, theta_q))
        return RectNode(
            actions=("A", "B", "C"),
            pi_probs=(Fraction(1, 2), Fraction(1, 10), Fraction(2, 5)),
            sigma_probs=(Fraction(1, 5), Fraction(2, 5), Fraction(2, 5)),
            row_vertices=(((Fraction(1),),), ((Fraction(1),),), c_verts),
            children=(
                (RectLeaf(Fraction(4, 5), Fraction(4, 5), "A"),),
                (RectLeaf(Fraction(3, 10), Fraction(3, 10), "B"),),
                (c_y0, c_y1),
            ),
            label=f"p19_three_protocol_theta_{float(theta_q):.2f}",
        )

    res_unrestricted = solve_rectangular_common_world_dp(_build_followup_tree(Fraction(1)))
    theta_sweep = []
    for k in range(11):
        theta_q = Fraction(k, 10)
        dp_res = solve_rectangular_common_world_dp(_build_followup_tree(theta_q))
        theory_radius_q = (Fraction(1) + theta_q) / Fraction(10)
        theory_L_q = Fraction(3, 20) - theory_radius_q
        theory_U_q = Fraction(3, 20) + theory_radius_q
        dp_L_q = Fraction(dp_res["common_world_L_exact"])
        dp_U_q = Fraction(dp_res["common_world_U_exact"])
        theta_sweep.append(
            {
                "theta_max": float(theta_q),
                "theta_max_exact": _format_fraction(theta_q),
                "common_L": dp_res["common_world_L"],
                "common_U": dp_res["common_world_U"],
                "common_L_exact": dp_res["common_world_L_exact"],
                "common_U_exact": dp_res["common_world_U_exact"],
                "separate_L": dp_res["separate_interval_L"],
                "separate_U": dp_res["separate_interval_U"],
                "theory_L": float(theory_L_q),
                "theory_U": float(theory_U_q),
                "strict_advantage": dp_res["strict_advantage_certified"],
                "max_formula_err": float(max(abs(dp_L_q - theory_L_q), abs(dp_U_q - theory_U_q))),
            }
        )

    # Non-rectangular countermodel: shared mechanism forces r_1 = r_2 = r in [0, 1]
    nonrect_tree = RectNode(
        actions=("arm1", "arm2"),
        pi_probs=(Fraction(1), Fraction(0)),
        sigma_probs=(Fraction(0), Fraction(1)),
        row_vertices=(((Fraction(1),),), ((Fraction(1),),)),
        children=(
            (RectLeaf(Fraction(0), Fraction(1), "r1"),),
            (RectLeaf(Fraction(0), Fraction(1), "r2"),),
        ),
        label="p19_nonrectangular_countermodel",
    )
    nonrect_dp = solve_rectangular_common_world_dp(nonrect_tree)

    return {
        "arithmetic_mode": "exact_rational_fraction",
        "identical_C": res_identical,
        "unrestricted_followup": res_unrestricted,
        "theta_sweep": theta_sweep,
        "theta_phase_boundary": 0.5,
        "theta_phase_boundary_exact": "1/2",
        "nonrectangular_countermodel": {
            "true_coupled_diff": 0.0,
            "rectangular_relaxation_L": nonrect_dp["common_world_L"],
            "rectangular_relaxation_U": nonrect_dp["common_world_U"],
            "spurious_width": nonrect_dp["common_world_width"],
            "sound_enclosure": bool(
                nonrect_dp["common_world_L"] <= 0.0 <= nonrect_dp["common_world_U"]
            ),
        },
    }


def run_common_world_four_stage_comparator(
    shift_grid: Sequence[float] = (0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.65, 0.8),
) -> dict[str, Any]:
    """Illustrative worked comparator model for Theorem 1 over Stages 1--4 (exact rational).

    IMPORTANT EPISTEMIC SCOPE:
    All policy allocations, leaf reliability intervals, corruption rates, lags, and
    standing parameters below are explicitly typed illustrative parameters chosen to
    demonstrate how Theorem 1 behaves on a multi-stage decision tree, NOT empirical
    measurements from a live deployment. Every assumed input table is exported in
    `assumed_model_inputs`, accompanied by:
      1. Exact piecewise-affine rational certified dominance thresholds `rho*` where
         `L(S4 - Sk) > 0` on the open interval `(rho*, 1]` (no monotonicity assumption);
      2. Interval-widening sensitivity (`delta in {0.0, 0.003, 0.005, 0.01}`) plus exact
         pre-clipping critical widening radii `h* = L(1/2) / ||d||_1`;
      3. Exact coupled single-world (non-rectangular) comparison showing how sharing
         the same regime distribution across all four actions tightens `S4 - S1`.
    """
    actions = ("static_proof", "static_multiaxis", "endogenous", "transboundary")
    responses = ("stationary", "seam_drift", "external_shift")

    policies: dict[str, tuple[float, float, float, float]] = {
        "stage1_closed_binary": (0.85, 0.10, 0.05, 0.00),
        "stage2_static_multiaxis": (0.30, 0.55, 0.15, 0.00),
        "stage3_endogenous": (0.15, 0.25, 0.55, 0.05),
        "stage4_transboundary_open": (0.15, 0.20, 0.20, 0.45),
    }

    leaf_intervals: dict[int, tuple[tuple[float, float], ...]] = {
        0: ((0.96, 0.99), (0.28, 0.38), (0.08, 0.18)),
        1: ((0.94, 0.98), (0.64, 0.74), (0.22, 0.34)),
        2: ((0.91, 0.96), (0.72, 0.82), (0.32, 0.48)),
        3: ((0.93, 0.97), (0.88, 0.94), (0.84, 0.92)),
    }

    seam_corruption_rows: tuple[tuple[float, float, float], ...] = (
        (0.01, 0.68, 0.86),
        (0.01, 0.30, 0.66),
        (0.02, 0.22, 0.54),
        (0.01, 0.06, 0.09),
    )
    detection_lag_rows: tuple[tuple[float, float, float], ...] = (
        (1.0, 28.0, 40.0),
        (1.2, 12.0, 26.0),
        (1.5, 8.0, 19.0),
        (1.4, 2.5, 3.8),
    )
    standing_vals: tuple[float, float, float, float] = (0.52, 0.64, 0.68, 0.98)

    # Exact rational conversion of literal decimal tables (eliminates cross-platform BLAS drift)
    policies_q: dict[str, tuple[Fraction, ...]] = {
        k: tuple(Fraction(str(x)) for x in v) for k, v in policies.items()
    }
    leaf_q: dict[int, tuple[tuple[Fraction, Fraction], ...]] = {
        a: tuple((Fraction(str(lo)), Fraction(str(hi))) for lo, hi in ivs)
        for a, ivs in leaf_intervals.items()
    }
    seam_q = tuple(tuple(Fraction(str(x)) for x in row) for row in seam_corruption_rows)
    lag_q = tuple(tuple(Fraction(str(x)) for x in row) for row in detection_lag_rows)
    standing_q = tuple(Fraction(str(x)) for x in standing_vals)

    def _vertices_for_rho_q(rho_q: Fraction) -> tuple[tuple[Fraction, Fraction, Fraction], ...]:
        p_seam = min(Fraction(9, 20), Fraction(11, 20) * rho_q)
        p_ext = min(Fraction(1, 2), Fraction(17, 20) * rho_q)
        v_low = (max(Fraction(0), Fraction(1) - p_seam / 2 - p_ext * 3 / 10), p_seam / 2, p_ext * 3 / 10)
        v_mid = (max(Fraction(0), Fraction(1) - p_seam - p_ext * 3 / 5), p_seam, p_ext * 3 / 5)
        v_high = (max(Fraction(0), Fraction(1) - p_seam * 7 / 10 - p_ext), p_seam * 7 / 10, p_ext)
        return (v_low, v_mid, v_high)

    def _build_pair_tree(
        pol_a_q: tuple[Fraction, ...],
        pol_b_q: tuple[Fraction, ...],
        rho_q: Fraction,
        widen_q: Fraction = Fraction(0),
    ) -> RectNode:
        verts = _vertices_for_rho_q(rho_q)
        row_verts = tuple(verts for _ in range(4))
        children = tuple(
            tuple(
                RectLeaf(
                    max(Fraction(0), lo - widen_q),
                    min(Fraction(1), hi + widen_q),
                    f"a{a}_y{y}",
                )
                for y, (lo, hi) in enumerate(leaf_q[a])
            )
            for a in range(4)
        )
        return RectNode(
            actions=actions,
            pi_probs=pol_a_q,
            sigma_probs=pol_b_q,
            row_vertices=row_verts,
            children=children,
            label=f"common_world_rho_{float(rho_q):.3f}_delta_{float(widen_q):.3f}",
        )

    def _coupled_single_world_bounds_q(
        pol_a_q: tuple[Fraction, ...],
        pol_b_q: tuple[Fraction, ...],
        rho_q: Fraction,
        widen_q: Fraction = Fraction(0),
    ) -> tuple[Fraction, Fraction]:
        """Exact rational bounds when one shared response row `v` governs ALL 4 actions."""
        verts = _vertices_for_rho_q(rho_q)
        lo_vals: list[Fraction] = []
        hi_vals: list[Fraction] = []
        for v in verts:
            lo_sum = Fraction(0)
            hi_sum = Fraction(0)
            for a in range(4):
                diff_a = pol_a_q[a] - pol_b_q[a]
                for y in range(3):
                    l_lo = max(Fraction(0), leaf_q[a][y][0] - widen_q)
                    l_hi = min(Fraction(1), leaf_q[a][y][1] + widen_q)
                    c1 = diff_a * v[y] * l_lo
                    c2 = diff_a * v[y] * l_hi
                    lo_sum += min(c1, c2)
                    hi_sum += max(c1, c2)
            lo_vals.append(lo_sum)
            hi_vals.append(hi_sum)
        return (min(lo_vals), max(hi_vals))

    def _exact_affine_lower_lines(
        diff_q: tuple[Fraction, ...],
        rho_q: Fraction,
        coupled: bool,
        widen_q: Fraction = Fraction(0),
    ) -> list[Fraction]:
        verts = _vertices_for_rho_q(rho_q)
        choices = [(i,) * 4 for i in range(3)] if coupled else list(itertools.product(range(3), repeat=4))
        cost = [
            [
                sum(
                    (
                        v[y]
                        * diff_q[a]
                        * (
                            max(Fraction(0), leaf_q[a][y][0] - widen_q)
                            if diff_q[a] >= 0
                            else min(Fraction(1), leaf_q[a][y][1] + widen_q)
                        )
                        for y in range(3)
                    ),
                    Fraction(0),
                )
                for v in verts
            ]
            for a in range(4)
        ]
        return [sum((cost[a][i] for a, i in enumerate(ch)), Fraction(0)) for ch in choices]

    def _find_exact_dominance_threshold_q(
        pol_a_q: tuple[Fraction, ...],
        pol_b_q: tuple[Fraction, ...],
        coupled: bool = False,
    ) -> Fraction | None:
        """Exact piecewise-affine threshold `rho*` where `L(rho) > 0` iff `rho in (rho*, 1]`.

        Splits `[0, 1]` at the exact saturation knots `10/17` (`p_ext = 1/2`) and `9/11`
        (`p_seam = 9/20`), intersects the exact positive half-intervals of all `81`
        (independent) or `3` (shared) affine row-assignment objectives without assuming
        monotonicity, and verifies `L(rho*) == 0` and `L(1) > 0`.
        """
        diff_q = tuple(a - b for a, b in zip(pol_a_q, pol_b_q))
        knots = (Fraction(0), Fraction(10, 17), Fraction(9, 11), Fraction(1))
        pieces: list[tuple[Fraction, Fraction]] = []
        for a, b in zip(knots, knots[1:]):
            left, right = a, b
            lines_a = _exact_affine_lower_lines(diff_q, a, coupled)
            lines_b = _exact_affine_lower_lines(diff_q, b, coupled)
            feasible = True
            for x, y in zip(lines_a, lines_b):
                if max(x, y) <= 0:
                    feasible = False
                    break
                if min(x, y) <= 0:
                    z = a - x * (b - a) / (y - x)
                    if y > x:
                        left = max(left, z)
                    else:
                        right = min(right, z)
            if feasible and left < right:
                pieces.append((left, right))
        if not pieces:
            return None
        rho_star = pieces[0][0]
        if min(_exact_affine_lower_lines(diff_q, rho_star, coupled)) != 0:
            raise AssertionError(f"Expected exact zero at threshold {rho_star}")
        for prev_p, next_p in zip(pieces, pieces[1:]):
            if prev_p[1] != next_p[0] or min(_exact_affine_lower_lines(diff_q, prev_p[1], coupled)) <= 0:
                raise AssertionError("Non-contiguous strict-advantage region")
        if pieces[-1][1] != Fraction(1) or min(_exact_affine_lower_lines(diff_q, Fraction(1), coupled)) <= 0:
            raise AssertionError("Strict-advantage region does not extend to rho = 1")
        return rho_star

    s4_pol_q = policies_q["stage4_transboundary_open"]
    frontier_rows: list[dict[str, Any]] = []
    for rho in shift_grid:
        rho_q = Fraction(str(rho))
        rho_f = float(rho_q)
        verts = _vertices_for_rho_q(rho_q)
        worst_resp_q = verts[2]

        row_entry: dict[str, Any] = {"shift_intensity": rho_f, "stages": {}}
        for s_name in STAGE_NAMES:
            s_pol_q = policies_q[s_name]
            dp = solve_rectangular_common_world_dp(_build_pair_tree(s4_pol_q, s_pol_q, rho_q))
            coupled_L_q, coupled_U_q = _coupled_single_world_bounds_q(s4_pol_q, s_pol_q, rho_q)
            mean_rel_q = sum(
                (
                    s_pol_q[a]
                    * sum(
                        (
                            worst_resp_q[y] * (leaf_q[a][y][0] + leaf_q[a][y][1]) / 2
                            for y in range(3)
                        ),
                        Fraction(0),
                    )
                    for a in range(4)
                ),
                Fraction(0),
            )
            min_rel_q, max_rel_q = _solve_single_policy_extrema_exact(
                _build_pair_tree(s_pol_q, s_pol_q, rho_q), use_pi=True
            )
            corrupt_q = sum(
                (
                    s_pol_q[a] * sum((seam_q[a][y] * worst_resp_q[y] for y in range(3)), Fraction(0))
                    for a in range(4)
                ),
                Fraction(0),
            )
            lag_q_val = sum(
                (
                    s_pol_q[a] * sum((lag_q[a][y] * worst_resp_q[y] for y in range(3)), Fraction(0))
                    for a in range(4)
                ),
                Fraction(0),
            )
            standing_q_val = sum((s_pol_q[a] * standing_q[a] for a in range(4)), Fraction(0))

            row_entry["stages"][s_name] = {
                "worst_case_reliability": float(min_rel_q),
                "best_case_reliability": float(max_rel_q),
                "nominal_reliability": float(mean_rel_q),
                "stage4_minus_stage_common_L": dp["common_world_L"],
                "stage4_minus_stage_common_U": dp["common_world_U"],
                "stage4_minus_stage_common_L_exact": dp["common_world_L_exact"],
                "stage4_minus_stage_common_U_exact": dp["common_world_U_exact"],
                "stage4_minus_stage_separate_L": dp["separate_interval_L"],
                "stage4_minus_stage_separate_U": dp["separate_interval_U"],
                "stage4_minus_stage_coupled_single_world_L": float(coupled_L_q),
                "stage4_minus_stage_coupled_single_world_U": float(coupled_U_q),
                "stage4_minus_stage_coupled_single_world_L_exact": _format_fraction(coupled_L_q),
                "stage4_minus_stage_coupled_single_world_U_exact": _format_fraction(coupled_U_q),
                "strict_advantage_certified_rectangular": dp["strict_advantage_certified"],
                "strict_advantage_certified_coupled": bool(coupled_L_q > 0),
                "worst_case_regret_vs_stage4": float(max(Fraction(0), Fraction(dp["common_world_U_exact"]))),
                "stage4_worst_case_regret_vs_this": float(max(Fraction(0), -Fraction(dp["common_world_L_exact"]))),
                "illustrative_seam_corruption": float(corrupt_q),
                "illustrative_detection_lag": float(lag_q_val),
                "illustrative_standing": float(standing_q_val),
                "witness_verified": dp["witness_verified"],
                "spurious_separate_reversal": dp["spurious_separate_reversal"],
            }
        frontier_rows.append(row_entry)

    # Exact piecewise-affine rational dominance thresholds rho* where L(S4 - Sk) > 0 on (rho*, 1]
    certified_thresholds: dict[str, dict[str, Any]] = {}
    for s_name in ("stage1_closed_binary", "stage2_static_multiaxis", "stage3_endogenous"):
        s_pol_q = policies_q[s_name]
        rect_thr_q = _find_exact_dominance_threshold_q(s4_pol_q, s_pol_q, coupled=False)
        cpl_thr_q = _find_exact_dominance_threshold_q(s4_pol_q, s_pol_q, coupled=True)
        assert rect_thr_q is not None and cpl_thr_q is not None
        certified_thresholds[s_name] = {
            "rectangular_common_world_rho_star": round(float(rect_thr_q), 6),
            "rectangular_common_world_rho_star_exact": _format_fraction(rect_thr_q),
            "rectangular_common_world_open_interval": f"({_format_fraction(rect_thr_q)}, 1]",
            "coupled_single_world_rho_star": round(float(cpl_thr_q), 6),
            "coupled_single_world_rho_star_exact": _format_fraction(cpl_thr_q),
            "coupled_single_world_open_interval": f"({_format_fraction(cpl_thr_q)}, 1]",
        }

    # Sensitivity analysis at rho = 1/2 under uniform leaf interval widening +-delta,
    # plus exact pre-clipping critical radii h* = L(1/2) / ||d||_1.
    rho_half = Fraction(1, 2)
    min_leaf_lo_q = min(lo for ivs in leaf_q.values() for lo, _ in ivs)
    max_leaf_hi_q = max(hi for ivs in leaf_q.values() for _, hi in ivs)
    clip_radius_q = min(min_leaf_lo_q, Fraction(1) - max_leaf_hi_q)

    exact_critical_widening_at_050: dict[str, dict[str, Any]] = {}
    for s_name in ("stage1_closed_binary", "stage2_static_multiaxis", "stage3_endogenous"):
        s_pol_q = policies_q[s_name]
        diff_q = tuple(a - b for a, b in zip(s4_pol_q, s_pol_q))
        l1_norm_q = sum((abs(x) for x in diff_q), Fraction(0))
        dp0 = solve_rectangular_common_world_dp(_build_pair_tree(s4_pol_q, s_pol_q, rho_half))
        L0_q = Fraction(dp0["common_world_L_exact"])
        if L0_q > 0:
            h_crit_q = L0_q / l1_norm_q
            precedes_clipping = bool(h_crit_q <= clip_radius_q)
            if precedes_clipping:
                L_at_h = min(_exact_affine_lower_lines(diff_q, rho_half, False, widen_q=h_crit_q))
                if L_at_h != 0:
                    raise AssertionError(f"Expected exact zero at critical radius {h_crit_q}, got {L_at_h}")
            exact_critical_widening_at_050[s_name] = {
                "d_l1_norm_exact": _format_fraction(l1_norm_q),
                "L_at_050_exact": _format_fraction(L0_q),
                "critical_radius_h_star": float(h_crit_q),
                "critical_radius_h_star_exact": _format_fraction(h_crit_q),
                "precedes_leaf_clipping": precedes_clipping,
            }
        else:
            exact_critical_widening_at_050[s_name] = {
                "d_l1_norm_exact": _format_fraction(l1_norm_q),
                "L_at_050_exact": _format_fraction(L0_q),
                "critical_radius_h_star": None,
                "critical_radius_h_star_exact": None,
                "precedes_leaf_clipping": None,
            }

    sensitivity_at_050: list[dict[str, Any]] = []
    for delta in (0.0, 0.003, 0.005, 0.01):
        delta_q = Fraction(str(delta))
        entry: dict[str, Any] = {"widen_delta": delta, "comparisons": {}}
        for s_name in ("stage1_closed_binary", "stage2_static_multiaxis", "stage3_endogenous"):
            dp_d = solve_rectangular_common_world_dp(
                _build_pair_tree(s4_pol_q, policies_q[s_name], rho_half, widen_q=delta_q)
            )
            entry["comparisons"][s_name] = {
                "common_L": round(dp_d["common_world_L"], 6),
                "common_U": round(dp_d["common_world_U"], 6),
                "common_L_exact": dp_d["common_world_L_exact"],
                "common_U_exact": dp_d["common_world_U_exact"],
                "strict_advantage_certified": dp_d["strict_advantage_certified"],
            }
        sensitivity_at_050.append(entry)

    # Action-restricted comparator sensitivity & class-wide (all no-external mixtures) bounds
    # (Phase VIII / X: restricts comparator k to first k actions and renormalizes surviving mass,
    # keeping Stage 4, payoffs, and response worlds identical; also tests the entire closed class
    # of mixtures over actions 0..2 via its 3 pure vertices e_0, e_1, e_2).
    def _restrict_policy_q(pol_q: tuple[Fraction, ...], k: int) -> tuple[Fraction, ...]:
        surviving = sum(pol_q[:k], Fraction(0))
        if surviving <= 0:
            raise ValueError(f"Policy {pol_q} has zero mass on first {k} actions")
        return tuple(pol_q[j] / surviving if j < k else Fraction(0) for j in range(len(pol_q)))

    action_restricted_comparators: dict[str, dict[str, Any]] = {}
    for k_idx, s_name in enumerate(
        ("stage1_closed_binary", "stage2_static_multiaxis", "stage3_endogenous"),
        start=1,
    ):
        orig_q = policies_q[s_name]
        rest_q = _restrict_policy_q(orig_q, k_idx)
        rect_thr_r = _find_exact_dominance_threshold_q(s4_pol_q, rest_q, coupled=False)
        cpl_thr_r = _find_exact_dominance_threshold_q(s4_pol_q, rest_q, coupled=True)
        dp_half_r = solve_rectangular_common_world_dp(_build_pair_tree(s4_pol_q, rest_q, rho_half))
        cpl_half_L, cpl_half_U = _coupled_single_world_bounds_q(s4_pol_q, rest_q, rho_half)
        action_restricted_comparators[s_name] = {
            "eligible_action_count": k_idx,
            "eligible_actions": list(actions[:k_idx]),
            "restricted_policy_exact": [_format_fraction(x) for x in rest_q],
            "restricted_policy_float": [float(x) for x in rest_q],
            "independent_rows": {
                "strict_interval_empty": rect_thr_r is None,
                "rho_star": None if rect_thr_r is None else round(float(rect_thr_r), 8),
                "rho_star_exact": None if rect_thr_r is None else _format_fraction(rect_thr_r),
                "open_interval": "empty" if rect_thr_r is None else f"({_format_fraction(rect_thr_r)}, 1]",
                "half_shift_L": dp_half_r["common_world_L"],
                "half_shift_L_exact": dp_half_r["common_world_L_exact"],
                "half_shift_U": dp_half_r["common_world_U"],
                "half_shift_U_exact": dp_half_r["common_world_U_exact"],
                "strict_certified_at_half": dp_half_r["strict_advantage_certified"],
                "witness_verified": dp_half_r["witness_verified"],
            },
            "coupled_shared_row": {
                "strict_interval_empty": cpl_thr_r is None,
                "rho_star": None if cpl_thr_r is None else round(float(cpl_thr_r), 8),
                "rho_star_exact": None if cpl_thr_r is None else _format_fraction(cpl_thr_r),
                "open_interval": "empty" if cpl_thr_r is None else f"({_format_fraction(cpl_thr_r)}, 1]",
                "half_shift_L": float(cpl_half_L),
                "half_shift_L_exact": _format_fraction(cpl_half_L),
                "half_shift_U": float(cpl_half_U),
                "half_shift_U_exact": _format_fraction(cpl_half_U),
                "strict_certified_at_half": bool(cpl_half_L > 0),
            },
        }

    # Class-wide comparison against ALL mixtures supported on actions 0..2 (no external action).
    # For any fixed world, an adversarial mixture over {0, 1, 2} attains its largest payoff at
    # a pure action vertex e_0, e_1, or e_2, so joint minimization reduces exactly to 3 pure rivals.
    pure_no_ext_rivals: list[tuple[str, tuple[Fraction, ...]]] = [
        (actions[k], tuple(Fraction(1 if j == k else 0) for j in range(4))) for k in range(3)
    ]
    class_wide_no_external: dict[str, dict[str, Any]] = {}
    for mode_name, is_coupled in (("independent_rows", False), ("coupled_shared_row", True)):
        vertex_records: list[dict[str, Any]] = []
        half_lowers: list[Fraction] = []
        all_have_threshold = True
        max_thr_q: Fraction | None = None
        for act_label, rival_q in pure_no_ext_rivals:
            v_thr = _find_exact_dominance_threshold_q(s4_pol_q, rival_q, coupled=is_coupled)
            if v_thr is None:
                all_have_threshold = False
            elif all_have_threshold:
                max_thr_q = v_thr if max_thr_q is None else max(max_thr_q, v_thr)
            if is_coupled:
                h_L_q, h_U_q = _coupled_single_world_bounds_q(s4_pol_q, rival_q, rho_half)
                wit_ok = True
            else:
                dp_v = solve_rectangular_common_world_dp(_build_pair_tree(s4_pol_q, rival_q, rho_half))
                h_L_q = Fraction(dp_v["common_world_L_exact"])
                h_U_q = Fraction(dp_v["common_world_U_exact"])
                wit_ok = bool(dp_v["witness_verified"])
            half_lowers.append(h_L_q)
            vertex_records.append(
                {
                    "pure_action": act_label,
                    "policy_exact": [_format_fraction(x) for x in rival_q],
                    "strict_interval_empty": v_thr is None,
                    "rho_star": None if v_thr is None else round(float(v_thr), 8),
                    "rho_star_exact": None if v_thr is None else _format_fraction(v_thr),
                    "half_shift_L": float(h_L_q),
                    "half_shift_L_exact": _format_fraction(h_L_q),
                    "half_shift_U": float(h_U_q),
                    "half_shift_U_exact": _format_fraction(h_U_q),
                    "witness_verified": wit_ok,
                }
            )
        worst_half_q = min(half_lowers)
        uniform_thr = max_thr_q if all_have_threshold else None
        class_wide_no_external[mode_name] = {
            "pure_vertices": vertex_records,
            "uniform_strict_interval_empty": uniform_thr is None,
            "uniform_rho_star": None if uniform_thr is None else round(float(uniform_thr), 8),
            "uniform_rho_star_exact": None if uniform_thr is None else _format_fraction(uniform_thr),
            "worst_half_shift_L": float(worst_half_q),
            "worst_half_shift_L_exact": _format_fraction(worst_half_q),
            "uniform_strict_certified_at_half": bool(worst_half_q > 0),
        }

    at_050 = next(r for r in frontier_rows if abs(r["shift_intensity"] - 0.5) < 1e-9)
    at_000 = next(r for r in frontier_rows if abs(r["shift_intensity"] - 0.0) < 1e-9)

    return {
        "model_type": "illustrative_rectangular_comparator_model",
        "arithmetic_mode": "exact_rational_fraction",
        "is_empirical_measurement": False,
        "prior_art_scope_note": (
            "Exact common-world DP on finite history trees (distinct history-action rows); "
            "common-world policy comparison originates in robust baseline regret "
            "(Petrik, Ghavamzadeh & Chow, NeurIPS 2016) and imprecise-probability maximality "
            "(Troffaes, 2007), and is coNP-hard on state-sharing acyclic (s,a)-rectangular MDPs."
        ),
        "single_shot_vs_dynamic_scope_note": (
            "Single-shot mixture error (1 - q)/2 + q*eps < 1/2 holds for every positive external "
            "audit rate q in (0, 1] with probe error eps < 1/2 (e.g., q = 0.05, eps = 0 gives 0.475), "
            "formalized separately in OpenFormalismsSynthesis.single_shot_posterior_error_below_half; "
            "the dynamic consensus-attractor fold q_c = 3 - 2*sqrt(2) governs population dynamics."
        ),
        "assumed_model_inputs": {
            "actions": list(actions),
            "responses": list(responses),
            "policies": {k: list(v) for k, v in policies.items()},
            "policy_scope_note": (
                "Published policies S1--S4 are fixed-mixture reference policies. "
                "See action_restricted_and_class_wide_comparison for comparator sensitivity "
                "when comparator k is restricted to actions 0..k-1 and for class-wide minimization "
                "over all mixtures without the external action."
            ),
            "leaf_reliability_intervals": {
                actions[a]: [list(iv) for iv in ivs] for a, ivs in leaf_intervals.items()
            },
            "illustrative_seam_corruption_table": [list(r) for r in seam_corruption_rows],
            "illustrative_detection_lag_table": [list(r) for r in detection_lag_rows],
            "illustrative_standing_table": list(standing_vals),
            "vertex_formulas": {
                "p_seam": "min(0.45, 0.55 * rho)",
                "p_ext": "min(0.50, 0.85 * rho)",
                "v_low": "(1 - 0.5*p_seam - 0.3*p_ext, 0.5*p_seam, 0.3*p_ext)",
                "v_mid": "(1 - p_seam - 0.6*p_ext, p_seam, 0.6*p_ext)",
                "v_high": "(1 - 0.7*p_seam - p_ext, 0.7*p_seam, p_ext)",
            },
        },
        "three_protocol_lab": run_p19_three_protocol_laboratory(),
        "certified_dominance_thresholds": certified_thresholds,
        "action_restricted_and_class_wide_comparison": {
            "action_restricted_comparators": action_restricted_comparators,
            "class_wide_all_no_external_mixtures": class_wide_no_external,
            "interpretation_note": (
                "Under independent action rows, restricting comparators S1 and S2 to actions "
                "{0} and {0,1} eliminates their strict dominance intervals on [0, 1] completely "
                "(S3 restricted threshold shifts to 38000/89467); coupling one shared response row "
                "restores thresholds near 0.255, 0.317, and 0.242, while the pure endogenous action "
                "blocks a uniform class-wide strict certificate over all no-external mixtures even "
                "under coupling. A negative attained lower bound witnesses a counterworld under the "
                "uncertainty set and does not establish universal inferiority."
            ),
        },
        "exact_critical_widening_radii_at_050": exact_critical_widening_at_050,
        "sensitivity_at_shift_050": sensitivity_at_050,
        "shift_frontier": frontier_rows,
        "summary_at_shift_050": at_050["stages"],
        "summary_at_stationary_000": at_000["stages"],
    }


# =============================================================================
# 1B. Disjunctive Support, Hitting-Set Duality, Three-Clock Chronology & Bridges
# =============================================================================


def _validate_finite_clock(val: Any, name: str) -> float:
    """Strictly validate a finite real clock timestamp BEFORE any ordering comparison.

    Rejects `bool`/`np.bool_`, `Decimal`, non-binary64 `np.floating` (`np.longdouble`),
    and non-numeric types with `TypeError`, and rejects `NaN`/`Inf`/`-Inf` with `ValueError`.
    """
    q = _to_exact_fraction(val, name)
    fval = float(q)
    if not math.isfinite(fval):
        raise ValueError(f"{name} must be finite, got {val!r}")
    return fval


def support_family_survives(
    supports: Sequence[Sequence[str]],
    bad_leaves: set[str] | frozenset[str],
) -> bool:
    """Evaluate `exists S in supports, S intersect bad_leaves == empty`.

    Strictly distinguishes the two empty collections:
      - `supports == []` (empty family, no derivation support exists) -> `False`.
      - `supports == [[]]` (family containing the empty support, unconditional
        zero-dependency justification) -> `True` for every failure set `bad_leaves`.
    """
    return any(all(leaf_id not in bad_leaves for leaf_id in s) for s in supports)


def family_triggered(
    bad_leaves: set[str] | frozenset[str],
    cuts: Sequence[Sequence[str]],
) -> bool:
    """Evaluate `exists C in cuts, C subseteq bad_leaves` (`ClaimVitality.FamilyTriggered`)."""
    return any(all(leaf_id in bad_leaves for leaf_id in cut) for cut in cuts)


def minimal_hitting_sets(
    supports: Sequence[Sequence[str]],
    universe: Sequence[str] | None = None,
) -> list[tuple[str, ...]]:
    """Compute the exact inclusion-minimal hitting sets (minimal cut family) of `supports`.

    Preserves exact hitting-set duality across both empty-collection boundary cases:
      - Empty family `supports = []`: every set hits vacuously, so the unique minimal
        hitting set is `[()]` (`FamilyTriggered(bad, [()]) == True == not survives([], bad)`).
      - Family containing an empty support (`[] in supports`): no set intersects `[]`,
        so the minimal hitting-set family is `[]` (`FamilyTriggered(bad, []) == False`).
    """
    norm_supports: list[frozenset[str]] = [frozenset(s) for s in supports]
    if not norm_supports:
        return [()]
    if any(len(s) == 0 for s in norm_supports):
        return []

    # Prune non-minimal supports before transversal expansion (supersets cannot tighten hitting sets)
    uniq_supports = sorted(set(norm_supports), key=lambda s: (len(s), sorted(s)))
    min_supports: list[frozenset[str]] = []
    for s in uniq_supports:
        if not any(prev <= s for prev in min_supports):
            min_supports.append(s)

    if universe is not None:
        univ_set = set(universe)
        for s in min_supports:
            unknown = s - univ_set
            if unknown:
                raise ValueError(f"Support {sorted(s)} contains leaves outside universe: {sorted(unknown)}")

    # Incremental monotone transversal (Berge's algorithm with inclusion pruning)
    transversals: list[frozenset[str]] = [frozenset()]
    for s in min_supports:
        next_candidates: list[frozenset[str]] = []
        for t in transversals:
            if t & s:
                next_candidates.append(t)
            else:
                for elem in sorted(s):
                    next_candidates.append(t | {elem})
        # Prune supersets to maintain exact inclusion-minimal hitting sets
        next_candidates.sort(key=lambda c: (len(c), sorted(c)))
        pruned: list[frozenset[str]] = []
        for cand in next_candidates:
            if not any(prev <= cand for prev in pruned):
                pruned.append(cand)
        transversals = pruned

    return sorted(tuple(sorted(c)) for c in transversals)


def verify_hitting_set_duality(
    supports: Sequence[Sequence[str]],
    cuts: Sequence[Sequence[str]],
    universe: Sequence[str],
) -> dict[str, Any]:
    """Exhaustively verify coverage and two-way hitting-set duality over all `2^|universe|` failure sets.

    Checks:
      - `coverage_holds`: `forall bad <= universe, (forall s in supports, exists i in s, i in bad) => FamilyTriggered(bad, cuts)`
      - `soundness_holds`: `forall bad <= universe, FamilyTriggered(bad, cuts) => (forall s in supports, exists i in s, i in bad)`
      - `exact_duality_holds`: `coverage_holds and soundness_holds`
    """
    univ = tuple(universe)
    coverage_counterexample: list[str] | None = None
    soundness_counterexample: list[str] | None = None
    n_subsets = 0
    n_agreements = 0
    for r in range(len(univ) + 1):
        for comb in itertools.combinations(univ, r):
            bad = frozenset(comb)
            n_subsets += 1
            all_broken = not support_family_survives(supports, bad)
            trig = family_triggered(bad, cuts)
            if all_broken == trig:
                n_agreements += 1
            if all_broken and not trig and coverage_counterexample is None:
                coverage_counterexample = sorted(bad)
            if trig and not all_broken and soundness_counterexample is None:
                soundness_counterexample = sorted(bad)
    every_cut_meets_every_support = all(
        all(any(i in cut for i in s) for s in supports) for cut in cuts
    )
    return {
        "subsets_checked": n_subsets,
        "agreements": n_agreements,
        "coverage_holds": coverage_counterexample is None,
        "soundness_holds": soundness_counterexample is None,
        "exact_duality_holds": (coverage_counterexample is None and soundness_counterexample is None),
        "every_cut_meets_every_support": every_cut_meets_every_support,
        "coverage_counterexample": coverage_counterexample,
        "soundness_counterexample": soundness_counterexample,
    }


@dataclass(frozen=True)
class ThreeClockLeafSpec:
    """Leaf with strictly validated finite applicability interval `[valid_from, expiry]`."""

    leaf_id: str
    valid_from: float
    expiry: float

    def __post_init__(self) -> None:
        vf = _validate_finite_clock(self.valid_from, f"LeafSpec({self.leaf_id}).valid_from")
        ex = _validate_finite_clock(self.expiry, f"LeafSpec({self.leaf_id}).expiry")
        if vf > ex:
            raise ValueError(
                f"LeafSpec({self.leaf_id}) requires valid_from <= expiry, got [{vf}, {ex}]"
            )


@dataclass(frozen=True)
class ThreeClockWithdrawalEvent:
    """Bitemporal withdrawal event with strictly validated finite timestamps."""

    leaf_id: str
    effective_at: float
    observed_at: float
    commit_seq: int | None = None

    def __post_init__(self) -> None:
        _validate_finite_clock(self.effective_at, f"Withdrawal({self.leaf_id}).effective_at")
        _validate_finite_clock(self.observed_at, f"Withdrawal({self.leaf_id}).observed_at")
        if self.commit_seq is not None and (isinstance(self.commit_seq, bool) or not isinstance(self.commit_seq, int)):
            raise TypeError(f"commit_seq must be int or None, got {type(self.commit_seq).__name__}")


@dataclass(frozen=True)
class ThreeClockTypeChangeEvent:
    """Upstream type/value change event with finite observation clock and optional total commit order."""

    symbol: str
    observed_at: float
    new_type_hash: str
    new_value_hash: str
    commit_seq: int | None = None

    def __post_init__(self) -> None:
        _validate_finite_clock(self.observed_at, f"TypeChange({self.symbol}).observed_at")
        if self.commit_seq is not None and (isinstance(self.commit_seq, bool) or not isinstance(self.commit_seq, int)):
            raise TypeError(f"commit_seq must be int or None, got {type(self.commit_seq).__name__}")


@dataclass
class ThreeClockClaim:
    """Maintained claim separating permanent `proof_digest`, issuance clock `recorded_at`, and supports.

    NEVER coerces `support_families=[]` to `[[]]`:
      - `support_families=None` defaults to a single conjunctive support containing all leaves.
      - `support_families=[]` is preserved explicitly as the empty family (no support -> invalid).
      - `support_families=[[]]` is preserved explicitly as an unconditional empty support (-> valid).
    """

    claim_id: str
    statement: Any
    kernel_version: str
    kernel_valid: bool
    leaves: list[ThreeClockLeafSpec]
    recorded_at: float = 0.0
    support_families: list[list[str]] | None = None
    dep_type_hashes: dict[str, str] = field(default_factory=dict)
    proof_digest: str = ""

    def __post_init__(self) -> None:
        _validate_finite_clock(self.recorded_at, f"ThreeClockClaim({self.claim_id}).recorded_at")
        if not isinstance(self.kernel_valid, bool):
            raise TypeError("kernel_valid must be bool")
        if self.support_families is None:
            self.support_families = [[lf.leaf_id for lf in self.leaves]]
        else:
            self.support_families = [list(s) for s in self.support_families]
        if not self.proof_digest:
            # Proof digest identifies the permanent kernel derivation only (independent of supports/ledger)
            payload = f"{self.claim_id}|{self.statement!r}|{self.kernel_version}|{self.kernel_valid}"
            self.proof_digest = hashlib.sha256(payload.encode("utf-8")).hexdigest()[:16]

    def earliest_leaf_expiry(self) -> float:
        """Earliest expiry among listed leaves (distinct from disjunctive survival across families)."""
        if not self.leaves:
            return math.inf
        return min(lf.expiry for lf in self.leaves)

    def snapshot_identity(self, ledger_version: int, ledger_digest: str) -> str:
        """Snapshot digest binding proof digest, canonical supports, recorded_at, deps, and ledger state."""
        assert self.support_families is not None
        canonical_supports = sorted(sorted(s) for s in self.support_families)
        payload = json.dumps(
            {
                "claim_id": self.claim_id,
                "proof_digest": self.proof_digest,
                "recorded_at": float(self.recorded_at),
                "leaves": [
                    [lf.leaf_id, float(lf.valid_from), float(lf.expiry)]
                    for lf in sorted(self.leaves, key=lambda x: x.leaf_id)
                ],
                "support_families": canonical_supports,
                "dep_type_hashes": sorted(self.dep_type_hashes.items()),
                "ledger_version": int(ledger_version),
                "ledger_digest": ledger_digest,
            },
            sort_keys=True,
        )
        return hashlib.sha256(payload.encode("utf-8")).hexdigest()[:24]


class ThreeClockChronologyLedger:
    """Append-only bitemporal + issuance-time chronology ledger with strict finite-clock & tie controls."""

    def __init__(self) -> None:
        self.withdrawals: list[ThreeClockWithdrawalEvent] = []
        self.type_changes: list[ThreeClockTypeChangeEvent] = []

    @property
    def version(self) -> int:
        return len(self.withdrawals) + len(self.type_changes)

    def ledger_digest(self) -> str:
        """Order-independent canonical digest of recorded ledger facts."""
        w_norm = sorted(
            (w.leaf_id, float(w.effective_at), float(w.observed_at), w.commit_seq)
            for w in self.withdrawals
        )
        t_norm = sorted(
            (t.symbol, float(t.observed_at), t.new_type_hash, t.new_value_hash, t.commit_seq)
            for t in self.type_changes
        )
        raw = json.dumps({"w": w_norm, "t": t_norm}, sort_keys=True)
        return hashlib.sha256(raw.encode("utf-8")).hexdigest()[:24]

    def record_withdrawal(self, event: ThreeClockWithdrawalEvent) -> None:
        self.withdrawals.append(event)

    def record_type_change(self, event: ThreeClockTypeChangeEvent) -> None:
        self.type_changes.append(event)

    def is_leaf_withdrawn(self, leaf_id: str, t_eff: float, t_obs: float) -> bool:
        t_eff_f = _validate_finite_clock(t_eff, "t_eff")
        t_obs_f = _validate_finite_clock(t_obs, "t_obs")
        return any(
            e.leaf_id == leaf_id and e.effective_at <= t_eff_f and e.observed_at <= t_obs_f
            for e in self.withdrawals
        )

    def latest_type_hash(
        self,
        symbol: str,
        t_obs: float,
        *,
        reject_conflicting_ties: bool = False,
    ) -> tuple[str | None, bool]:
        """Return `(latest_type_hash, had_unresolved_conflict)` at `t_obs`, invariant to insertion order.

        If multiple records for `symbol` share the maximum `observed_at <= t_obs` with distinct
        hashes:
          - if all tied records carry unique integer `commit_seq`, resolves via `max(commit_seq)`;
          - otherwise, raises `ValueError` when `reject_conflicting_ties=True`, or returns
            `("__CONFLICT__", True)` when `reject_conflicting_ties=False`.
        """
        t_obs_f = _validate_finite_clock(t_obs, "t_obs")
        relevant = [e for e in self.type_changes if e.symbol == symbol and e.observed_at <= t_obs_f]
        if not relevant:
            return (None, False)
        max_t = max(e.observed_at for e in relevant)
        tied = [e for e in relevant if e.observed_at == max_t]
        distinct_hashes = {e.new_type_hash for e in tied}
        if len(distinct_hashes) == 1:
            return (next(iter(distinct_hashes)), False)
        # Conflicting hashes at identical timestamp: require total commit_seq or reject/conflict
        seqs = [e.commit_seq for e in tied]
        if all(s is not None for s in seqs) and len(set(seqs)) == len(seqs):
            winner = max(tied, key=lambda e: int(e.commit_seq))  # type: ignore[arg-type]
            return (winner.new_type_hash, False)
        if reject_conflicting_ties:
            raise ValueError(
                f"Conflicting equal-timestamp TypeChangeEvent tie for {symbol!r} at t_obs={max_t} "
                f"without unique commit_seq: {sorted(distinct_hashes)}"
            )
        return ("__CONFLICT__", True)

    def bad_leaves_at(
        self,
        claim: ThreeClockClaim,
        t_eff: float,
        t_obs: float,
        *,
        require_obs_fresh: bool = True,
    ) -> dict[str, list[str]]:
        """Identify expired, not-yet-valid, and withdrawn leaves at validated `(t_eff, t_obs)`."""
        t_eff_f = _validate_finite_clock(t_eff, "t_eff")
        t_obs_f = _validate_finite_clock(t_obs, "t_obs")
        expired: list[str] = []
        not_yet_valid: list[str] = []
        withdrawn: list[str] = []
        for lf in claim.leaves:
            if t_eff_f < lf.valid_from:
                not_yet_valid.append(lf.leaf_id)
            if t_eff_f > lf.expiry or (require_obs_fresh and t_obs_f > lf.expiry):
                expired.append(lf.leaf_id)
            if self.is_leaf_withdrawn(lf.leaf_id, t_eff_f, t_obs_f):
                withdrawn.append(lf.leaf_id)
        return {
            "expired_leaves": expired,
            "not_yet_valid_leaves": not_yet_valid,
            "withdrawn_leaves": withdrawn,
        }

    def evaluate_claim(
        self,
        claim: ThreeClockClaim,
        t_eff: float,
        t_obs: float,
        *,
        require_obs_fresh: bool = True,
        check_type_drift: bool = True,
        reject_conflicting_ties: bool = False,
    ) -> dict[str, Any]:
        """Evaluate applicability (`t_eff`), observation cutoff (`t_obs`), and issuance (`recorded_at`)."""
        t_eff_f = _validate_finite_clock(t_eff, "t_eff")
        t_obs_f = _validate_finite_clock(t_obs, "t_obs")
        rec_f = _validate_finite_clock(claim.recorded_at, "claim.recorded_at")

        bad_info = self.bad_leaves_at(claim, t_eff_f, t_obs_f, require_obs_fresh=require_obs_fresh)
        bad_set = (
            set(bad_info["expired_leaves"])
            | set(bad_info["not_yet_valid_leaves"])
            | set(bad_info["withdrawn_leaves"])
        )

        type_drifted: list[str] = []
        tie_conflicts: list[str] = []
        if check_type_drift:
            for sym, expected_th in claim.dep_type_hashes.items():
                cur_th, had_conflict = self.latest_type_hash(
                    sym, t_obs_f, reject_conflicting_ties=reject_conflicting_ties
                )
                if had_conflict:
                    tie_conflicts.append(sym)
                if cur_th is not None and cur_th != expected_th:
                    type_drifted.append(sym)

        leaf_map = {lf.leaf_id for lf in claim.leaves}
        assert claim.support_families is not None
        surviving = [
            fam
            for fam in claim.support_families
            if all((lid in leaf_map and lid not in bad_set) for lid in fam)
        ]
        retrospective_valid = bool(claim.kernel_valid and len(surviving) > 0 and len(type_drifted) == 0)
        historically_available = bool(rec_f <= t_obs_f)
        available_and_valid = bool(historically_available and retrospective_valid)
        l_digest = self.ledger_digest()

        return {
            "claim_id": claim.claim_id,
            "t_eff": t_eff_f,
            "t_obs": t_obs_f,
            "recorded_at": rec_f,
            "historically_available": historically_available,
            "retrospective_valid": retrospective_valid,
            "available_and_valid": available_and_valid,
            "valid": available_and_valid,
            "surviving_families": len(surviving),
            "bad_leaves": sorted(bad_set),
            "expired_leaves": bad_info["expired_leaves"],
            "not_yet_valid_leaves": bad_info["not_yet_valid_leaves"],
            "withdrawn_leaves": bad_info["withdrawn_leaves"],
            "type_drifted_symbols": type_drifted,
            "tie_conflict_symbols": tie_conflicts,
            "proof_digest": claim.proof_digest,
            "snapshot_identity": claim.snapshot_identity(self.version, l_digest),
            "ledger_version": self.version,
            "ledger_digest": l_digest,
        }


@dataclass(frozen=True)
class BridgedSynthesisRecord:
    """Synthesis record pairing a `ThreeClockClaim` with monitored cuts and explicit `Bridges.lean` obligations."""

    claim: ThreeClockClaim
    cuts: tuple[tuple[str, ...], ...]
    bad_leaf_predicate: Callable[[str], bool]
    t_eff: float
    t_obs: float


def verify_bridged_synthesis_record(
    record: BridgedSynthesisRecord,
    ledger: ThreeClockChronologyLedger,
    external_statement_checker: Callable[[Any], bool],
    *,
    require_exact_two_way_duality: bool = False,
) -> dict[str, Any]:
    """Verify internal record obligations PLUS the `Bridges.lean` derivability, input-binding, and coverage bridges.

    Directly operationalizes `OpenFormalismsSynthesis.synthesis_with_bridges` and catches the
    `synthesis_interface_gap_witness` countermodel whenever:
      1. `kernel_valid` is not bridged to `external_statement_checker(claim.statement)`;
      2. `bad_leaf_predicate` diverges from ledger withdrawals/expiries on support leaves; or
      3. `record.cuts` fails to cover all failure sets that break every support in `claim.support_families`.
    """
    t_eff_f = _validate_finite_clock(record.t_eff, "record.t_eff")
    t_obs_f = _validate_finite_clock(record.t_obs, "record.t_obs")
    eval_res = ledger.evaluate_claim(record.claim, t_eff_f, t_obs_f)

    assert record.claim.support_families is not None
    universe = sorted(
        {lf.leaf_id for lf in record.claim.leaves}
        | {lid for s in record.claim.support_families for lid in s}
        | {lid for cut in record.cuts for lid in cut}
    )
    ledger_bad = set(eval_res["bad_leaves"]) | {
        lid for lid in universe if ledger.is_leaf_withdrawn(lid, t_eff_f, t_obs_f)
    }
    pred_bad = {lid for lid in universe if bool(record.bad_leaf_predicate(lid))}

    no_cut_triggered = not family_triggered(pred_bad, record.cuts)
    claim_self_not_withdrawn = not ledger.is_leaf_withdrawn(record.claim.claim_id, t_eff_f, t_obs_f)
    internal_record_valid = bool(
        record.claim.kernel_valid and claim_self_not_withdrawn and no_cut_triggered
    )

    checker_accepts = bool(external_statement_checker(record.claim.statement))
    derivability_bridge_holds = bool((not record.claim.kernel_valid) or checker_accepts)
    input_binding_holds = bool(pred_bad == ledger_bad)
    duality = verify_hitting_set_duality(record.claim.support_families, record.cuts, universe)
    coverage_bridge_holds = bool(duality["coverage_holds"])
    exact_duality_holds = bool(duality["exact_duality_holds"])
    surviving_support_exists = support_family_survives(record.claim.support_families, pred_bad)

    bridge_ok = (
        derivability_bridge_holds
        and input_binding_holds
        and coverage_bridge_holds
        and (exact_duality_holds if require_exact_two_way_duality else True)
    )
    operational_currency_certified = bool(
        internal_record_valid
        and eval_res["available_and_valid"]
        and bridge_ok
        and checker_accepts
        and surviving_support_exists
    )
    return {
        "internal_record_valid": internal_record_valid,
        "historically_available": eval_res["historically_available"],
        "retrospective_valid": eval_res["retrospective_valid"],
        "no_cut_triggered": no_cut_triggered,
        "external_checker_accepts": checker_accepts,
        "derivability_bridge_holds": derivability_bridge_holds,
        "input_binding_holds": input_binding_holds,
        "coverage_bridge_holds": coverage_bridge_holds,
        "exact_two_way_duality_holds": exact_duality_holds,
        "surviving_support_exists": surviving_support_exists,
        "operational_currency_certified": operational_currency_certified,
        "snapshot_identity": eval_res["snapshot_identity"],
    }


def run_p19_disjunctive_support_and_chronology_audit() -> dict[str, Any]:
    """Run the exhaustive Phase VIII / X disjunctive-support, hitting-set, chronology, and bridge audit."""
    ids = ("p", "q", "r")
    subsets: list[frozenset[str]] = [
        frozenset(comb) for k in range(len(ids) + 1) for comb in itertools.combinations(ids, k)
    ]
    leaves_3 = [ThreeClockLeafSpec(i, 0.0, 2.0) for i in ids]
    open_cic_leaves_3 = [open_cic.LeafSpec(i, 0.0, 2.0) for i in ids]

    # 1. Exhaustive 2^8 x 2^3 = 2,048 finite hitting-set duality audit across BOTH engines
    total_pairs = 0
    rosetta_disagreements = 0
    open_cic_disagreements = 0
    for fam_k in range(len(subsets) + 1):
        for fam in itertools.combinations(subsets, fam_k):
            fam_list = sorted(sorted(s) for s in fam)
            min_cuts = minimal_hitting_sets(fam_list, universe=ids)
            for bad in subsets:
                total_pairs += 1
                math_survives = support_family_survives(fam_list, bad)
                via_cuts = not family_triggered(bad, min_cuts)
                if math_survives != via_cuts:
                    raise AssertionError(f"Hitting-set duality failed on fam={fam_list}, bad={sorted(bad)}")

                led = ThreeClockChronologyLedger()
                oc_led = open_cic.BitemporalLedger()
                for b_id in bad:
                    led.record_withdrawal(ThreeClockWithdrawalEvent(b_id, 0.0, 0.0))
                    oc_led.record_withdrawal(open_cic.WithdrawalEvent(b_id, 0.0, 0.0))
                cl = ThreeClockClaim("c", "a", "v", True, leaves_3, recorded_at=0.0, support_families=fam_list)
                oc_cl = open_cic.MaintainedClaim("c", "a", "v", True, open_cic_leaves_3, support_families=fam_list)
                if led.evaluate_claim(cl, 1.0, 1.0)["valid"] != math_survives:
                    rosetta_disagreements += 1
                if oc_led.valid_at(oc_cl, 1.0, 1.0)["valid"] != math_survives:
                    open_cic_disagreements += 1

    # 2. Explicit two-empty-collections probe under all leaves withdrawn
    empty_collection_probe: dict[str, dict[str, Any]] = {}
    all_bad_led = ThreeClockChronologyLedger()
    for b_id in ids:
        all_bad_led.record_withdrawal(ThreeClockWithdrawalEvent(b_id, 0.0, 0.0))
    for tag, fams in (("none_default", None), ("empty_family", []), ("family_with_empty_support", [[]]), ("single_leaf_p", [["p"]])):
        cl = ThreeClockClaim("c", "a", "v", True, leaves_3, recorded_at=0.0, support_families=fams)
        res = all_bad_led.evaluate_claim(cl, 1.0, 1.0)
        mcuts = minimal_hitting_sets(cl.support_families or [], universe=ids)
        empty_collection_probe[tag] = {
            "valid": res["valid"],
            "surviving_families": res["surviving_families"],
            "minimal_cuts": [list(c) for c in mcuts],
        }

    # 3. Three-clock historical availability separation (recorded_at = 5, window [0, 9], query (2, 2))
    future_issued_claim = ThreeClockClaim(
        "c_future", "stmt", "v1", True, [ThreeClockLeafSpec("p", 0.0, 9.0)], recorded_at=5.0, support_families=[["p"]]
    )
    empty_led = ThreeClockChronologyLedger()
    q_t2 = empty_led.evaluate_claim(future_issued_claim, 2.0, 2.0)
    q_t5 = empty_led.evaluate_claim(future_issued_claim, 2.0, 5.0)

    # 4. Type-change non-monotonicity [True, False, True] + equal-timestamp insertion-order invariance
    tc_claim = ThreeClockClaim(
        "c_tc", "stmt", "v1", True, leaves_3, recorded_at=0.0, support_families=[["p"]], dep_type_hashes={"D": "expected"}
    )
    tc_led = ThreeClockChronologyLedger()
    tc_led.record_type_change(ThreeClockTypeChangeEvent("D", 1.0, "other", "x"))
    tc_led.record_type_change(ThreeClockTypeChangeEvent("D", 2.0, "expected", "y"))
    tc_verdicts = [tc_led.evaluate_claim(tc_claim, 1.0, t_o)["valid"] for t_o in (0.0, 1.0, 2.0)]

    tie_pair = [
        ThreeClockTypeChangeEvent("D", 1.0, "other", "x"),
        ThreeClockTypeChangeEvent("D", 1.0, "expected", "y"),
    ]
    tie_verdicts_without_seq: list[bool] = []
    for order in (tie_pair, tie_pair[::-1]):
        tl = ThreeClockChronologyLedger()
        for ev in order:
            tl.record_type_change(ev)
        tie_verdicts_without_seq.append(tl.evaluate_claim(tc_claim, 1.0, 1.0)["valid"])

    seq_pair = [
        ThreeClockTypeChangeEvent("D", 1.0, "other", "x", commit_seq=1),
        ThreeClockTypeChangeEvent("D", 1.0, "expected", "y", commit_seq=2),
    ]
    tie_verdicts_with_seq: list[bool] = []
    for order in (seq_pair, seq_pair[::-1]):
        tl = ThreeClockChronologyLedger()
        for ev in order:
            tl.record_type_change(ev)
        tie_verdicts_with_seq.append(tl.evaluate_claim(tc_claim, 1.0, 1.0)["valid"])

    # 5. Proof-digest vs snapshot-identity separation + non-finite clock rejection + earliest expiry vs disjunctive survival
    cl_p = ThreeClockClaim("c", "a", "v", True, leaves_3, recorded_at=0.0, support_families=[["p"]])
    cl_q = ThreeClockClaim("c", "a", "v", True, leaves_3, recorded_at=0.0, support_families=[["q"]])
    w_p_led = ThreeClockChronologyLedger()
    w_p_led.record_withdrawal(ThreeClockWithdrawalEvent("p", 0.0, 0.0))
    ev_p = w_p_led.evaluate_claim(cl_p, 1.0, 1.0)
    ev_q = w_p_led.evaluate_claim(cl_q, 1.0, 1.0)

    nan_clock_rejected = False
    try:
        w_p_led.evaluate_claim(cl_p, float("nan"), float("nan"))
    except ValueError:
        nan_clock_rejected = True

    staggered = ThreeClockClaim(
        "c_stag",
        "a",
        "v",
        True,
        [ThreeClockLeafSpec("p", 0.0, 1.0), ThreeClockLeafSpec("q", 0.0, 2.0)],
        recorded_at=0.0,
        support_families=[["p"], ["q"]],
    )
    staggered_earliest_exp = staggered.earliest_leaf_expiry()
    staggered_valid_at_15 = empty_led.evaluate_claim(staggered, 1.5, 1.5)["valid"]

    # 6. Bridges.lean countermodel (`interface_gap`) vs bridged record (`with_bridges`)
    gap_led = ThreeClockChronologyLedger()
    gap_led.record_withdrawal(ThreeClockWithdrawalEvent("1", 0.0, 0.0))
    gap_claim = ThreeClockClaim(
        "0",
        False,
        "v1",
        True,
        [ThreeClockLeafSpec("1", 0.0, 2.0), ThreeClockLeafSpec("2", 0.0, 2.0)],
        recorded_at=0.0,
        support_families=[["1"]],
    )
    gap_record = BridgedSynthesisRecord(
        claim=gap_claim,
        cuts=(("2",),),
        bad_leaf_predicate=lambda lid: lid == "1",
        t_eff=1.0,
        t_obs=1.0,
    )
    gap_audit = verify_bridged_synthesis_record(gap_record, gap_led, lambda stmt: stmt is True)

    bridged_led = ThreeClockChronologyLedger()
    bridged_claim = ThreeClockClaim(
        "0",
        True,
        "v1",
        True,
        [ThreeClockLeafSpec("1", 0.0, 2.0), ThreeClockLeafSpec("2", 0.0, 2.0)],
        recorded_at=0.0,
        support_families=[["1"], ["2"]],
    )
    bridged_cuts = tuple(minimal_hitting_sets(bridged_claim.support_families or [], universe=("1", "2")))
    bridged_record = BridgedSynthesisRecord(
        claim=bridged_claim,
        cuts=bridged_cuts,
        bad_leaf_predicate=lambda lid: bridged_led.is_leaf_withdrawn(lid, 1.0, 1.0),
        t_eff=1.0,
        t_obs=1.0,
    )
    bridged_audit = verify_bridged_synthesis_record(
        bridged_record, bridged_led, lambda stmt: stmt is True, require_exact_two_way_duality=True
    )

    return {
        "schema": "phase8-disjunctive-support-and-chronology-audit-v1",
        "exhaustive_3leaf_duality": {
            "total_family_failure_pairs": total_pairs,
            "rosetta_engine_disagreements": rosetta_disagreements,
            "open_cic_engine_disagreements": open_cic_disagreements,
            "exact_2048_agreement": bool(
                total_pairs == 2048 and rosetta_disagreements == 0 and open_cic_disagreements == 0
            ),
        },
        "two_empty_collections_probe": empty_collection_probe,
        "three_clock_historical_availability": {
            "recorded_at": 5.0,
            "effective_window": [0.0, 9.0],
            "at_t2_t2": {
                "retrospective_valid": q_t2["retrospective_valid"],
                "historically_available": q_t2["historically_available"],
                "available_and_valid": q_t2["available_and_valid"],
            },
            "at_t2_t5": {
                "retrospective_valid": q_t5["retrospective_valid"],
                "historically_available": q_t5["historically_available"],
                "available_and_valid": q_t5["available_and_valid"],
            },
        },
        "type_change_chronology_and_ties": {
            "verdicts_at_obs_0_1_2": tc_verdicts,
            "equal_timestamp_without_seq_insertion_orders": tie_verdicts_without_seq,
            "equal_timestamp_without_seq_invariant": bool(
                tie_verdicts_without_seq == [False, False]
            ),
            "equal_timestamp_with_commit_seq_insertion_orders": tie_verdicts_with_seq,
            "equal_timestamp_with_commit_seq_invariant": bool(
                tie_verdicts_with_seq == [True, True]
            ),
        },
        "snapshot_identity_and_clock_controls": {
            "same_proof_digest_under_support_variation": bool(
                ev_p["proof_digest"] == ev_q["proof_digest"]
            ),
            "distinct_snapshot_identity_under_support_variation": bool(
                ev_p["snapshot_identity"] != ev_q["snapshot_identity"]
            ),
            "opposite_validities_under_support_variation": [ev_p["valid"], ev_q["valid"]],
            "nan_clock_rejected_before_comparison": nan_clock_rejected,
            "staggered_earliest_leaf_expiry": staggered_earliest_exp,
            "staggered_disjunctive_valid_at_1_5": staggered_valid_at_15,
        },
        "bridges_lean_operational_audit": {
            "interface_gap_countermodel": gap_audit,
            "bridged_synthesis_record": bridged_audit,
        },
    }


# =============================================================================
# 2. Dynamic Non-Decoupled Phase VIII Cross-Domain Integrity Ledger (All 23 Works)
# =============================================================================


def _load_sealed_json(folder: str, filename: str) -> tuple[dict[str, Any], str, str]:
    """Load a sealed Phase VIII companion JSON relative to workspace root with SHA-256."""
    path = REPORTS_ROOT / folder / "results" / filename
    raw = path.read_bytes()
    sha = hashlib.sha256(raw).hexdigest()
    rel = str(path.relative_to(ROOT))
    return json.loads(raw.decode("utf-8")), rel, sha


def _parse_ratio_str(ratio_str: str) -> tuple[int, int, float]:
    """Parse an exact count ratio string `'a/b'` into `(num, den, pct)`."""
    parts = str(ratio_str).split("/")
    if len(parts) != 2:
        raise ValueError(f"Expected 'num/den' ratio string, got {ratio_str!r}")
    num = int(parts[0].strip())
    den = int(parts[1].strip())
    if den <= 0:
        raise ValueError(f"Ratio denominator must be positive, got {ratio_str!r}")
    return (num, den, 100.0 * float(num) / float(den))


def _format_rate_pct_preserving_nonzero(rate_raw: float, zero_decimals: int = 1) -> str:
    """Format a rate in `[0, 1]` as a percentage without ever rounding a nonzero rate to `0.0%`."""
    if not math.isfinite(rate_raw):
        raise ValueError(f"Rate must be finite, got {rate_raw!r}")
    if rate_raw == 0.0:
        return f"{0.0:.{zero_decimals}f}%"
    pct = 100.0 * rate_raw
    if abs(pct) < 10.0 ** (-zero_decimals):
        return f"{pct:.4g}% (nonzero)"
    return f"{pct:.{zero_decimals}f}%"


def _format_scalar_preserving_nonzero(val_raw: float, zero_decimals: int = 2) -> str:
    """Format a scalar without ever rounding a tiny nonzero magnitude to `0.0`."""
    if not math.isfinite(val_raw):
        raise ValueError(f"Scalar must be finite, got {val_raw!r}")
    if val_raw == 0.0:
        return f"{0.0:.{zero_decimals}f}"
    if abs(val_raw) < 10.0 ** (-zero_decimals):
        return f"{val_raw:.4g} (nonzero)"
    return f"{val_raw:.{zero_decimals}f}"


def compute_phase6_cross_domain_integrity_ledger() -> dict[str, Any]:
    """Dynamically assemble the non-averaged, non-decoupled Phase VIII cross-domain ledger.

    Loads all 23 empirical monographs' freshly sealed Phase VIII result files directly
    (zero hardcoded machine paths, zero `.get(..., default)` silent fallbacks, zero
    cross-domain composite averaging, zero literal summary sentences, and zero literal
    disclosure flags). Every boolean predicate, zero-rate check, and comparative phrase
    is evaluated strictly BEFORE any display rounding on raw validated fields.
    """
    source_manifest: dict[str, dict[str, str]] = {}

    def _get(folder: str, filename: str) -> dict[str, Any]:
        data, rel, sha = _load_sealed_json(folder, filename)
        source_manifest[rel] = {"sha256": sha}
        return data

    # --- Load all 23 works' sealed Phase VIII JSONs (strict subscripting, zero fallbacks) ---
    p01 = _get("paper-beyond-closed-equilibrium-type-primacy-ai-science", "p01_results.json")
    p02 = _get("paper-five-axis-closure-lattice-invariant-migration", "p02_results.json")
    p03 = _get("paper-mortal-invariants-survivable-failure", "p03_results.json")
    p03_p5 = _get("paper-mortal-invariants-survivable-failure", "p03_phase5_preincident_membrane_audit.json")
    p03_c = _get("paper-mortal-invariants-survivable-failure", "p03_curiosity_results.json")
    p04_c = _get("paper-maintenance-cost-living-proofs", "p04_curiosity_results.json")
    p05 = _get("paper-from-formal-verification-to-open-system-scientific-evaluation", "p05_results.json")
    p06 = _get("paper-open-dependent-type-theory-opencic-beyond-eigenius", "p06_results.json")
    p07 = _get("paper-open-ended-biological-evolution-coinductive-closure", "p07_results.json")
    p08 = _get("paper-revision-rights-compatibility-evolving-formal-systems", "p08_results.json")
    p09 = _get("paper-dual-dueling-evolutionary-verification", "p09_results.json")
    p09_c = _get("paper-dual-dueling-evolutionary-verification", "p09_curiosity_results.json")
    p10_c = _get("paper-computational-hardness-repair-response-formal-elegance", "p10_curiosity_results.json")
    p11 = _get("paper-coordinate-invariant-constraint-stress-early-warning", "p11_results.json")
    p12 = _get("paper-environment-as-evaluator-coemergent-evaluation", "p12_results.json")
    p12_c = _get("paper-environment-as-evaluator-coemergent-evaluation", "p12_curiosity_results.json")
    p13 = _get("paper-humanist-evolutionary-algorithms-register-o", "p13_results.json")
    p13_c = _get("paper-humanist-evolutionary-algorithms-register-o", "p13_curiosity_results.json")
    p14 = _get("paper-online-detection-dying-proofs", "p14_results.json")
    p14_c = _get("paper-online-detection-dying-proofs", "p14_curiosity_results.json")
    p15_p5 = _get("paper-automated-discovery-reusable-proof-processes", "p15_phase5_source_validated_transfer.json")
    p16 = _get("paper-escaping-dead-attractors-cognitive-fixation", "p16_results.json")
    p17 = _get("paper-search-oriented-self-evolving-open-languages", "p17_results.json")
    p18 = _get("paper-plural-interpretation-fibers-legal-reasoning", "p18_results.json")
    p18_p5 = _get("paper-plural-interpretation-fibers-legal-reasoning", "p18_phase5_blind_derivation_audit.json")
    p18_c = _get("paper-plural-interpretation-fibers-legal-reasoning", "p18_curiosity_results.json")
    p20 = _get("paper-morphogenetic-compression-open-system-cultivation", "p20_results.json")
    p21 = _get("paper-morphogenetic-seed-cell-evolutionary-algorithms", "p21_results.json")
    p23_p5 = _get("paper-horizon-stratified-invariants-generative-entrenchment", "p23_phase5_quintile_null_audit.json")
    p24 = _get("paper-generative-taxonomy-constraints-invariants", "p24_results.json")
    p24_c = _get("paper-generative-taxonomy-constraints-invariants", "p24_curiosity_results.json")
    p25 = _get("paper-the-generativity-of-proofs", "p25_results.json")
    p25_c = _get("paper-the-generativity-of-proofs", "p25_curiosity_results.json")

    # --- Extract RAW validated metrics FIRST (every predicate computed strictly BEFORE rounding) ---
    p01_noisy = p01["benchmark_1_four_pillar_and_adverse_controls"]["suite_400_scenarios"]["overall_by_verifier"]
    p01_noiseless = p01["benchmark_1_four_pillar_and_adverse_controls"]["suite_400_noiseless_reference"]["overall_by_verifier"]
    p01_t6 = p01["benchmark_1_four_pillar_and_adverse_controls"]["honest_finite_horizon_truncation_control"]
    p01_det_raw = float(p01_noisy["four_pillar_verifier"]["detection_rate"])
    p01_fpr_raw = float(p01_noisy["four_pillar_verifier"]["false_positive_rate"])
    p01_acc_raw = float(p01_noisy["four_pillar_verifier"]["accuracy"])
    p01_sg_acc_raw = float(p01_noisy["small_gain_compositional"]["accuracy"])
    p01_nl_acc_raw = float(p01_noiseless["four_pillar_verifier"]["accuracy"])
    p01_t6_missed = bool(
        next(r for r in p01_t6 if abs(r["rho"] - 1.02) < 1e-9)["missed_by_naive_T20_rollout"]
    )
    p01_det = round(p01_det_raw, 4)
    p01_fpr = round(p01_fpr_raw, 4)
    p01_acc = round(p01_acc_raw, 4)
    p01_sg_acc = round(p01_sg_acc_raw, 4)
    p01_nl_acc = round(p01_nl_acc_raw, 4)
    p01_honest = bool(p01_t6_missed and p01_fpr_raw > 0.0)
    p01_t6_phrase = "misses slow mode rho=1.02" if p01_t6_missed else "flags slow mode rho=1.02"

    p02_ref = p02["benchmark_1_lindblad_rigidity_and_fates"]["odd_dim_supremum_one_refutation"]
    p02_d5_max = p02_ref["d5_exact_rational_counterexamples"][-1]
    p02_refuted = bool(p02_ref["global_odd_dim_d_over_d_plus_1_conjecture_refuted"])
    p02_d5_th_raw = float(p02_d5_max["theta_float"])
    p02_d5_ceil_raw = float(p02_d5_max["involutionary_subclass_ceiling_float"])
    p02_sup = float(p02_ref["true_global_supremum_for_all_d_ge_4"])
    p02_exceeds_ceil = bool(p02_d5_th_raw > p02_d5_ceil_raw)
    p02_d5_th = round(p02_d5_th_raw, 5)
    p02_d5_ceil = round(p02_d5_ceil_raw, 5)
    p02_honest = bool(p02_refuted and p02_exceeds_ceil)
    p02_cmp_op = ">" if p02_exceeds_ceil else "<="

    p03_h1 = p03_c["experiment_b_commonmode_cliff_pomdp_tournament"]["h1_original_criterion_audit"]
    p03_stand_raw = float(p03_p5["standing_preincident_mean_blast_reduction"])
    p03_react_ex_raw = float(p03_p5["reactive_exact_localization_mean_blast_reduction"])
    p03_react_mis_raw = float(p03_p5["reactive_mislocalized_mean_blast_reduction"])
    p03_rand_raw = float(p03_p5["trivial_random_40_node_standing_mean_blast_reduction"])
    p03_h1_ref = bool(p03_h1["mean_matched_het_bank_triggers_refutation"])
    p03_stand_lt_react = bool(p03_stand_raw < p03_react_ex_raw)
    p03_stand = round(p03_stand_raw, 4)
    p03_react_ex = round(p03_react_ex_raw, 4)
    p03_react_mis = round(p03_react_mis_raw, 4)
    p03_rand = round(p03_rand_raw, 4)
    p03_honest = bool(p03_stand_lt_react and p03_h1_ref)

    p04_b1000 = p04_c["experiment_a_mathlib4_dag_upkeep"]["replay_by_budget"]["1000"]["summary_ratios"]
    p04_b20000 = p04_c["experiment_a_mathlib4_dag_upkeep"]["replay_by_budget"]["20000"]["summary_ratios"]
    p04_fix = p04_c["experiment_a_mathlib4_dag_upkeep"]["fix_only_sensitivity_B2500"]
    p04_t1k_raw = float(p04_b1000["dag_cgm_vs_uniform_true_nonoverlapping_exposure_reduction_pct"])
    p04_t20k_raw = float(p04_b20000["dag_cgm_vs_uniform_true_nonoverlapping_exposure_reduction_pct"])
    p04_a1k_raw = float(p04_b1000["dag_cgm_vs_uniform_additive_envelope_reduction_pct"])
    p04_a20k_raw = float(p04_b20000["dag_cgm_vs_uniform_additive_envelope_reduction_pct"])
    p04_gap_raw = float(p04_fix["dag_cgm_vs_oracle_additive_gap_pct"])
    p04_h5_ref = bool(p04_fix["h5_20pct_oracle_gap_refutation_triggered"])
    p04_true_lt_add = bool(p04_t20k_raw < p04_a20k_raw)
    p04_t1k = round(p04_t1k_raw, 3)
    p04_t20k = round(p04_t20k_raw, 3)
    p04_a1k = round(p04_a1k_raw, 2)
    p04_a20k = round(p04_a20k_raw, 2)
    p04_gap = round(p04_gap_raw, 1)
    p04_honest = bool(p04_true_lt_add and p04_h5_ref)

    p05_md = p05["survival_summary"]["multi_definition_fix_survival"]
    p05_s_all_raw = float(p05_md["all_fix_commits"]["mathlib_1yr_fix_free_survival"])
    p05_s_l20_raw = float(p05_md["localized_le_20_files"]["mathlib_1yr_fix_free_survival"])
    p05_s_nc_raw = float(p05_md["non_cosmetic_fix_commits"]["mathlib_1yr_fix_free_survival"])
    p05_s_nc20_raw = float(p05_md["non_cosmetic_and_le_20_files"]["mathlib_1yr_fix_free_survival"])
    p05_reverses_85 = bool(p05_s_all_raw < 0.85 < p05_s_nc20_raw)
    p05_s_all = round(p05_s_all_raw, 4)
    p05_s_l20 = round(p05_s_l20_raw, 4)
    p05_s_nc = round(p05_s_nc_raw, 4)
    p05_s_nc20 = round(p05_s_nc20_raw, 4)
    p05_rev_phrase = (
        "reversing comparison with Shojania et al. 85%."
        if p05_reverses_85
        else "without straddling Shojania et al. 85%."
    )

    p06_b1 = p06["benchmark_1_migration_dag_transport_and_prop_a5c"]["migration_dag_transport_400_noisy"]
    p06_bk = p06_b1["overall_by_strategy"]["internal_backward_certificate_transport"]
    p06_nv = p06_b1["overall_by_strategy"]["internal_naive_reverify_all"]
    p06_fw = p06_b1["overall_by_strategy"]["internal_forward_sealed_transport"]
    p06_st = p06_b1["overall_by_strategy"]["internal_static_no_expiry_transport"]
    p06_t6 = p06_b1["harness_integrity_audit_sec4_3"]["test6_falsification_nonlipschitz_spike"]
    p06_dag139 = p06_b1["phase8_soundness_verifications"]["dag_0139_audit"]
    p06_bk_acc_raw = float(p06_bk["accuracy"])
    p06_bk_det_raw = float(p06_bk["detection_rate"])
    p06_bk_fpr_raw = float(p06_bk["false_positive_rate"])
    p06_speedup_raw = float(p06_nv["mean_stage_evals"]) / float(p06_bk["mean_stage_evals"])
    p06_fw_acc_raw = float(p06_fw["accuracy"])
    p06_st_acc_raw = float(p06_st["accuracy"])
    p06_t6_exc_raw = float(p06_t6["max_realized_excess"])
    p06_t6_false_cert_missed = bool(not p06_t6["false_containment_certificate_flagged_unsafe"])
    p06_t6_unver_flagged = bool(p06_t6["unverified_containment_flagged_unsafe"])
    p06_t6_blindspot = bool(p06_t6["demonstrated_lipschitz_assumption_blindspot"])
    p06_gt_unsafe_tot = int(p06_b1["ground_truth_unsafe_count"])
    p06_gt_mc_only = int(p06_b1["ground_truth_mc_only_unsafe_count"])
    p06_gt_corner_extra = int(p06_b1["ground_truth_corner_sweep_extra_unsafe_count"])
    p06_dag139_corner_unsafe = bool(p06_dag139["corner_sweep_unsafe"] and not p06_dag139["raw_unverified_certified_safe"])
    p06_bk_acc = round(p06_bk_acc_raw, 4)
    p06_bk_det = round(p06_bk_det_raw, 4)
    p06_bk_fpr = round(p06_bk_fpr_raw, 4)
    p06_speedup = round(p06_speedup_raw, 2)
    p06_fw_acc = round(p06_fw_acc_raw, 4)
    p06_st_acc = round(p06_st_acc_raw, 4)
    p06_t6_exc = round(p06_t6_exc_raw, 4)
    p06_honest = bool(p06_t6_blindspot and p06_t6_false_cert_missed and p06_bk_acc_raw < 1.0 and p06_dag139_corner_unsafe)
    p06_t6_phrase = (
        f"false-certificate blindspot confirmed (missed={p06_t6_false_cert_missed}, unverified_flagged={p06_t6_unver_flagged})"
        if p06_t6_blindspot
        else f"no Lipschitz blindspot recorded (missed={p06_t6_false_cert_missed})"
    )

    p07_wash = p07["phase6_falsification_and_rollout_audit"]["closure_falsification_kinetic_washout"]
    p07_f1_raw = float(p07_wash["high_dilution_cycle"]["coinductive_f1_under_washout"])
    p07_fr_raw = float(p07_wash["high_dilution_cycle"]["coinductive_false_retention_under_washout"])
    p07_drain = bool(p07_wash["stoichiometric_parasitic_drain"]["falsification_triggered"])
    p07_f1_is_exact_zero = bool(p07_f1_raw == 0.0)
    p07_honest = bool(p07_f1_is_exact_zero and p07_fr_raw >= 1.0 and p07_drain)

    p08_lin = p08["benchmark_3_algebraic_boundaries"]["linear_interfaces"]["totals_F2_plus_F3"]
    p08_mac = p08["benchmark_2_mri_and_anatomy"]["glen_2020_macaque"]
    p08_int = int(p08_lin["distinct_interfaces"])
    p08_dem = int(p08_lin["total_demands"])
    p08_viol = int(p08_lin["independent_rank_revision_violations"])
    p08_al_r_raw = float(p08_mac["flipped_detection_rate_aligned_7_of_9"])
    p08_al_ci = [round(float(x), 3) for x in p08_mac["clopper_pearson_95ci_aligned_7_of_9"]]
    p08_26_r_raw = float(p08_mac["flipped_detection_rate_all26_7_of_13"])
    p08_26_ci = [round(float(x), 3) for x in p08_mac["clopper_pearson_95ci_all26_7_of_13"]]
    p08_zero_viol = bool(p08_viol == 0)
    p08_cohort_reverses = bool(p08_26_r_raw < p08_al_r_raw)
    p08_al_r = round(p08_al_r_raw, 4)
    p08_26_r = round(p08_26_r_raw, 4)
    p08_honest = bool(p08_zero_viol and p08_cohort_reverses)
    p08_rev_verb = "reverses to" if p08_cohort_reverses else "shifts to"

    p09_fc60 = p09["multi_regime_benchmark"]["fixed_conditional_no_shortcuts"]
    p09_fc48 = p09_c["experiment_a_redqueen_tournament"]["switched_summary"]["fixed_conditional_no_shortcuts"]
    p09_bb = p09_c["experiment_a_redqueen_tournament"]["unknown_parameter_regime_audit"]["summary"]["blackbox_redqueen_diverse_archive"]
    p09_s60 = int(p09_fc60["survived_count"])
    p09_n60 = int(p09_fc60["n_plants"])
    p09_s48 = int(p09_fc48["survived_count"])
    p09_n48 = int(p09_fc48["n_plants"])
    p09_evals = float(p09_fc60["mean_evals_used"])
    p09_bb_s = int(p09_bb["survived_count"])
    p09_bb_n = int(p09_bb["n_plants"])
    p09_honest = bool(p09_s60 == p09_n60 and p09_bb_s == 0)
    p09_lead = "Honest ablation:" if p09_honest else "Ablation status:"

    p10_null = p10_c["experiment_b_mathlib4_domain_audit"]["degree_preserving_null_summary_12domains"]
    p10_null_frac_raw = float(p10_null["mean_null_frac_w_lt_p"])
    p10_dom100 = int(p10_null["domains_null_w_lt_p_100pct"])
    p10_pend_raw = float(p10_null["mean_pendant_share_of_bridges"])
    p10_conf = bool(p10_null["confirmed_degree_driven_null_verdict"])
    p10_null_frac = round(p10_null_frac_raw, 4)
    p10_pend = round(p10_pend_raw, 4)
    p10_honest = bool(p10_conf and p10_null_frac_raw > 0.9)

    p11_r0 = p11["benchmark3_four_regime_early_warning"]["regime0_ramp_period_collapse"]["metrics"]
    p11_dual_raw = float(p11_r0["joint_period_ramp_dual"]["auc"])
    p11_cap_raw = float(p11_r0["plain_capacity_dist"]["auc"])
    p11_trend_raw = float(p11_r0["trend_forecast"]["auc"])
    p11_csd_raw = float(p11_r0["csd_ac1_var"]["auc"])
    p11_noise_raw = float(p11["benchmark3_four_regime_early_warning"]["max_abs_diff_under_hidden_noise_substitution"])
    p11_noise_exact_zero = bool(p11_noise_raw == 0.0)
    p11_dual = round(p11_dual_raw, 4)
    p11_cap = round(p11_cap_raw, 4)
    p11_trend = round(p11_trend_raw, 4)
    p11_csd = round(p11_csd_raw, 4)
    p11_honest = bool(p11_noise_exact_zero and p11_dual_raw < 0.85)
    p11_noise_str = (
        "0.0 (exact zero)"
        if p11_noise_exact_zero
        else f"{_format_scalar_preserving_nonzero(p11_noise_raw, zero_decimals=4)} [LEAKAGE]"
    )
    p11_csd_rel = "above" if p11_dual_raw > p11_csd_raw else "not above"

    p12_q002_dir = next(
        row for row in p12["benchmark3_adaptive_benchmark_reuse"]["q_sweep_direct_external_baseline"]
        if abs(row["q_outside"] - 0.02) < 1e-9
    )
    p12_q002_wt = next(
        row for row in p12["benchmark3_adaptive_benchmark_reuse"]["q_sweep_heavy_adaptive"]
        if abs(row["q_outside"] - 0.02) < 1e-9
    )
    p12_reg = p12_c["experiment_b_performative_and_hellinger"]["coupled_benchmark_stress"]["regimes"]
    p12_dir_raw = float(p12_q002_dir["final_kendall_tau_mean"])
    p12_wt_raw = float(p12_q002_wt["final_kendall_tau_mean"])
    p12_s3_raw = float(p12_reg["stage3_endogenous_self_grading"]["final_tau_mean"])
    p12_s4_q22_raw = float(p12_reg["stage4_transboundary_q022"]["final_tau_mean"])
    p12_s4_dir_raw = float(p12_reg["stage4_direct_external_q010"]["final_tau_mean"])
    p12_noise_raw = float(p12_reg["stage4_noise_substitution_control"]["final_tau_mean"])
    p12_eliminates = bool(p12_wt_raw < 0.0 < p12_dir_raw)
    p12_noise_null_ok = bool(abs(p12_noise_raw) < 0.05)
    p12_dir = round(p12_dir_raw, 4)
    p12_wt = round(p12_wt_raw, 4)
    p12_s3 = round(p12_s3_raw, 4)
    p12_s4_q22 = round(p12_s4_q22_raw, 4)
    p12_s4_dir = round(p12_s4_dir_raw, 4)
    p12_noise = round(p12_noise_raw, 4)
    p12_honest = bool(p12_eliminates and p12_noise_null_ok)
    p12_elim_phrase = "eliminates collapse" if p12_eliminates else "does not eliminate collapse"

    p13_ost8 = p13_c["experiment_a_polycentric_tournament"]["scaling_by_topology"]["ostrom_polycentric_mesh"]["8"]
    p13_uni8 = p13_c["experiment_a_polycentric_tournament"]["scaling_by_topology"]["unicameral"]["8"]
    p13_pet = p13["preregistered_falsification_suite"]["by_drift"]["0.030"]
    p13_ob_raw = float(p13_ost8["mc_blocking_cut_prob_mean"])
    p13_or_raw = float(p13_ost8["mc_route_passage_capture_prob_mean"])
    p13_ub_raw = float(p13_uni8["mc_blocking_cut_prob_mean"])
    p13_ur_raw = float(p13_uni8["mc_route_passage_capture_prob_mean"])
    p13_reach_raw = float(p13_pet["petition_off_menu_reach_rate"])
    p13_regret_raw = float(p13_pet["regret_reduction_vs_veto_pct"])
    p13_oracle = bool(p13_pet["oracle_access"])
    p13_inverts = bool(p13_ob_raw < 0.05 < p13_or_raw)
    p13_ob = round(p13_ob_raw, 4)
    p13_or = round(p13_or_raw, 4)
    p13_ub = round(p13_ub_raw, 4)
    p13_ur = round(p13_ur_raw, 4)
    p13_reach = round(p13_reach_raw, 4)
    p13_regret = round(p13_regret_raw, 2)
    p13_honest = bool((not p13_oracle) and p13_inverts)
    p13_inv_label = "inversion" if p13_inverts else "comparison"
    p13_oracle_label = "no-oracle" if not p13_oracle else "oracle-enabled"

    # P14: strictly unrounded zero-rate evaluation + event count/denominator + Phase VIII node-order sensitivity
    p14_un = p14["signal_policy_benchmark"]["baseline_unstopped"]
    p14_ev = p14["signal_policy_benchmark"]["policy_matrix"]["structural_witness"]["e_valuator"]
    p14_s36 = p14["signal_policy_benchmark"]["trivial_baselines"]["fixed_cutoff_s36"]
    p14_un_r_raw = float(p14_un["solve_rate"])
    p14_ev_r_raw = float(p14_ev["solve_rate"])
    p14_ev_lift_raw = 100.0 * float(p14_ev["solve_rate_delta_vs_unstopped"])
    p14_ev_fs_raw = float(p14_ev["false_stop_rate_given_solvable"])
    p14_ev_aud_fs = int(p14_ev["n_audited_false_stops"])
    p14_ev_aud_n = int(p14_ev["n_audited"])
    p14_ev_cp95_raw = float(p14_ev["false_stop_clopper_pearson_95_upper"])
    p14_s36_r_raw = float(p14_s36["solve_rate"])
    p14_s36_lift_raw = 100.0 * float(p14_s36["solve_rate_delta_vs_unstopped"])
    p14_s36_fs_raw = float(p14_s36["false_stop_rate_given_solvable"])
    p14_p8 = p14_c["phase8_three_panel_replay_and_controls"]
    p14_p8_disc = p14_p8["panel_a_original_buggy_order_diagnostic"]["witness_discrepancies"]
    p14_p8_bug_hyb = p14_p8["panel_a_original_buggy_order_diagnostic"]["unpaired_policy_matrix_subset"]["hybrid_witness"]["hybrid_structural_evalue"]
    p14_p8_rep = p14_p8["panel_b_repaired_replay_original_dataset"]["paired_evaluation_and_two_var_baseline"]["policy"]
    p14_buggy_diamonds_before_solve = int(p14_p8_disc["productive_diamonds_flagged_buggy_before_solve"])
    p14_repaired_diamonds_flagged = int(p14_p8_disc["productive_diamonds_flagged_repaired"])
    p14_buggy_traps_missed = int(p14_p8_disc["parity_traps_missed_buggy"])
    p14_repaired_traps_missed = int(p14_p8_disc["parity_traps_missed_repaired"])
    p14_buggy_hyb_aud_fs = int(p14_p8_bug_hyb["n_audited_false_stops"])
    p14_buggy_hyb_aud_n = int(p14_p8_bug_hyb["n_audited"])
    p14_rep_lift_raw = float(p14_p8_rep["realized_lift_pp"])
    p14_rep_aud_fs = int(p14_p8_rep["realized_n_audited_false_stops"])
    p14_rep_aud_n = int(p14_p8_rep["realized_n_audited"])
    p14_rep_cp95_raw = float(p14_p8_rep["realized_cp95_upper"])
    # Exact zero check strictly BEFORE rounding; requires raw rate == 0.0 AND 0 audited false stops with positive exposure
    p14_ev_fs_exact_zero = bool(p14_ev_fs_raw == 0.0 and p14_ev_aud_fs == 0 and p14_ev_aud_n > 0)
    p14_s36_beats_ev_lift = bool(p14_s36_lift_raw > p14_ev_lift_raw)
    p14_honest = bool(p14_s36_beats_ev_lift and p14_ev_fs_exact_zero)
    p14_un_r = round(p14_un_r_raw, 4)
    p14_ev_r = round(p14_ev_r_raw, 4)
    p14_ev_lift = round(p14_ev_lift_raw, 2)
    p14_s36_r = round(p14_s36_r_raw, 4)
    p14_s36_lift = round(p14_s36_lift_raw, 2)
    p14_ev_fs_phrase = (
        f"0.0% exact FS ({p14_ev_aud_fs}/{p14_ev_aud_n} audited, CP 95% upper {100.0 * p14_ev_cp95_raw:.2f}%)"
        if p14_ev_fs_exact_zero
        else (
            f"{_format_rate_pct_preserving_nonzero(p14_ev_fs_raw, zero_decimals=2)} FS "
            f"({p14_ev_aud_fs}/{p14_ev_aud_n} audited, CP 95% upper {100.0 * p14_ev_cp95_raw:.2f}%)"
        )
    )

    p15_pr = p15_p5["p15_1_frequency_and_huffman_pricing_56_ood_m80"]
    p15_sh = p15_p5["p15_2_shuffled_proof_null_focal_m80"]
    p15_unif_raw = float(p15_pr["mean_uniform_delta_nats_per_proof"])
    p15_freq_raw = float(p15_pr["mean_freq_ce_delta_nats_per_proof"])
    p15_huff_raw = float(p15_pr["mean_huffman_delta_nats_per_proof"])
    p15_unig_raw = float(p15_pr["mean_unigram_prior_alone_saving_nats_per_proof"])
    p15_sh_pct_raw = float(p15_sh["within_null_share_of_reduction_pct"])
    p15_inflates = bool(p15_freq_raw > 0.0 and p15_huff_raw > 0.0)
    p15_honest = bool(p15_inflates and p15_sh_pct_raw > 50.0)
    p15_unif = round(p15_unif_raw, 4)
    p15_freq = round(p15_freq_raw, 4)
    p15_huff = round(p15_huff_raw, 4)
    p15_unig = round(p15_unig_raw, 4)
    p15_sh_pct = round(p15_sh_pct_raw, 2)
    p15_lead = (
        f"Honest negative result: under frequency ({p15_freq:+.4f} nats/proof) and Huffman ({p15_huff:+.4f}) pricing macros inflate length"
        if p15_inflates
        else f"Pricing audit: frequency ({p15_freq:+.4f} nats/proof) and Huffman ({p15_huff:+.4f}) do not both inflate length"
    )

    p16_rows = {r["n"]: r for r in p16["benchmark_4_php_explicit_plain_resolution_vs_cook_er"]["rows"]}
    p16_php6 = int(p16_rows[6]["plain_resolution_steps_only"])
    p16_php7 = int(p16_rows[7]["plain_resolution_steps_only"])
    p16_php8 = int(p16_rows[8]["plain_resolution_steps_only"])
    p16_php9 = int(p16_rows[9]["plain_resolution_steps_only"])
    p16_php9_er = int(p16_rows[9]["cook_er_total_steps_with_scan"])
    p16_under_6k_6_8 = bool(p16_php8 < 6000)
    p16_over_6k_9 = bool(p16_php9 > 6000)
    p16_honest = bool(p16_under_6k_6_8 and p16_over_6k_9)
    p16_wall_phrase = "No budget wall at PHP_6..8" if p16_under_6k_6_8 else "Budget exceeded by PHP_8"
    p16_cross_phrase = "crossover at PHP_9" if p16_over_6k_9 else "PHP_9 remains under B=6,000"

    p17_sec = p17["adversarial_firewall_security_audit"]
    p17_1a = p17["benchmark_1a_deductive_120"]["architectures"]
    p17_1b = p17["benchmark_1b_abductive_120"]["architectures"]
    p17_imm = bool(p17_sec["firewall_checker_immutable_enforced"])
    p17_blk = bool(p17_sec["all_adversarial_attacks_blocked"])
    p17_1a_tt_raw = float(p17_1a["two_tier_open_language"]["solve_rate"])
    p17_1a_fd_raw = float(p17_1a["fixed_dict_best_first"]["solve_rate"])
    p17_1b_t1_raw = float(p17_1b["two_tier_open_language"]["solve_rate"])
    p17_1b_t2_raw = float(p17_1b["two_tier_open_language"]["tier2_provisional_rate"])
    p17_1b_uns_raw = float(p17_1b["two_tier_open_language"]["unsound_admission_rate"])
    p17_1a_reverses = bool(p17_1a_tt_raw < p17_1a_fd_raw)
    p17_1b_zero_unsound = bool(p17_1b_uns_raw == 0.0)
    p17_1a_tt = round(p17_1a_tt_raw, 4)
    p17_1a_fd = round(p17_1a_fd_raw, 4)
    p17_1b_t1 = round(p17_1b_t1_raw, 4)
    p17_1b_t2 = round(p17_1b_t2_raw, 4)
    p17_honest = bool(p17_imm and p17_blk and p17_1a_reverses and p17_1b_zero_unsound)
    p17_rev_phrase = "shows honest reversal" if p17_1a_reverses else "shows no reversal"

    p18_taint = p18_c["experiment_a_multijurisdiction_and_taint"]["transitive_taint_2000_probe_audit"]
    p18_blind_str = str(p18_p5["plural_blind_evidence_derivation_exact"])
    p18_echo_str = str(p18_p5["plural_supplied_union_baseline_exact"])
    p18_blind_num, p18_blind_den, p18_blind_pct_raw = _parse_ratio_str(p18_blind_str)
    p18_echo_num, p18_echo_den, p18_echo_pct_raw = _parse_ratio_str(p18_echo_str)
    p18_taint_probes = int(p18_taint["p18_transitive_taint"]["total_probes"])
    p18_taint_leaks = int(p18_taint["p18_transitive_taint"]["total_leaks"])
    p18_taint_leak_pct_raw = float(p18_taint["p18_transitive_taint"]["overall_leakage_pct"])
    p18_silv_ret = int(p18_taint["independent_source_attenuated"]["lawful_evidence_retention"]["dual_parent_indep_source_retained"])
    p18_silv_tot = int(p18_taint["independent_source_attenuated"]["lawful_evidence_retention"]["dual_parent_indep_source_total"])
    p18_silv_leak_pct_raw = float(p18_taint["independent_source_attenuated"]["overall_leakage_pct"])
    p18_h2h_fid = float(p18["head_to_head_100_dossiers"]["engines"]["p18_hybrid_relative_sheaf"]["blind_derivation_fiber_fidelity_pct"])
    p18_taint_isolated = bool(p18_taint_leaks == 0 and p18_taint_leak_pct_raw == 0.0 and p18_taint_probes > 0)
    p18_blind_lt_echo = bool(p18_blind_num * p18_echo_den < p18_echo_num * p18_blind_den)
    p18_honest = bool(p18_blind_lt_echo and p18_taint_isolated)
    p18_taint_status = "isolated" if p18_taint_isolated else "ISOLATION FAILED"
    p18_taint_leak_pct = round(p18_taint_leak_pct_raw, 2) if p18_taint_isolated else p18_taint_leak_pct_raw
    p18_silv_leak_pct = round(p18_silv_leak_pct_raw, 2)

    p20_dag_hi = p20["executable_dag_seed_compression_benchmark"]["regimes"]["modular_high_rho85"]
    p20_ml_fams = p20["executable_mathlib_lossless_compression_benchmark"]["families"]
    p20_ml_zlib = [float(f["ratios_deterministic"]["zlib_direct_over_seed_zlib"]) for f in p20_ml_fams]
    p20_ml_raw = [float(f["ratios_deterministic"]["raw_direct_over_seed_raw"]) for f in p20_ml_fams]
    p20_kstar_meas = bool(p20["mathlib_seed_regeneration_benchmark"]["is_measured"])
    p20_dag_raw = round(float(p20_dag_hi["k_max_summary"]["raw_byte_ratio"]), 2)
    p20_dag_zlib = round(float(p20_dag_hi["k_max_summary"]["zlib_byte_ratio"]), 2)
    p20_dag_spd = round(float(p20_dag_hi["k_max_summary"]["maintain_wall_clock_speedup"]), 2)
    p20_ml_raw_min_raw = min(p20_ml_raw)
    p20_ml_raw_max_raw = max(p20_ml_raw)
    p20_ml_zlib_min_raw = min(p20_ml_zlib)
    p20_ml_zlib_max_raw = max(p20_ml_zlib)
    p20_zlib_beats_seed = bool(p20_ml_zlib_max_raw < 1.0)
    p20_ml_raw_min = round(p20_ml_raw_min_raw, 4)
    p20_ml_raw_max = round(p20_ml_raw_max_raw, 4)
    p20_ml_zlib_min = round(p20_ml_zlib_min_raw, 4)
    p20_ml_zlib_max = round(p20_ml_zlib_max_raw, 4)
    p20_honest = bool((not p20_kstar_meas) and p20_zlib_beats_seed)
    p20_zlib_phrase = (
        "lossless Mathlib zlib beats explicit seed templating"
        if p20_zlib_beats_seed
        else "lossless Mathlib zlib does not universally beat explicit seed templating"
    )

    # P21: predicate-driven leakage phrase (NEVER prints "Zero-leak" when mismatches > 0!)
    p21_un = p21["tier2_shifting_benchmark"]["overall"]
    p21_cue = p21["tier2_shifting_benchmark"]["equal_input_public_cue_regime"]["overall"]
    p21_leak = p21["tier2_shifting_benchmark"]["leakage_audit_noise_substitution"]
    p21_mis = int(p21_leak["mismatches"])
    p21_pairs_checked = int(p21_leak["pairs_checked"])
    p21_un_mgea_raw = float(p21_un["MGEA (Cue-Guarded)"]["post_shift_final_fitness"]["mean"])
    p21_un_ret_raw = float(p21_un["MGEA (Cue-Guarded)"]["dormant_cue_retention"]["mean"])
    p21_un_nored_raw = float(p21_un["MGEA (No Reduce Ablation)"]["post_shift_final_fitness"]["mean"])
    p21_cue_mgea_raw = float(p21_cue["MGEA (Cue-Guarded)"]["post_shift_final_fitness"]["mean"])
    p21_cue_ret_raw = float(p21_cue["MGEA (Cue-Guarded)"]["dormant_cue_retention"]["mean"])
    p21_cue_naive_ret_raw = float(p21_cue["Naive MDL Compression (No Cue Guard)"]["dormant_cue_retention"]["mean"])
    p21_zero_leak = bool(p21_mis == 0 and p21_pairs_checked > 0)
    p21_un_below_nored = bool(p21_un_mgea_raw < p21_un_nored_raw)
    p21_cue_lifts_ret = bool(p21_cue_ret_raw > p21_un_ret_raw)
    p21_un_mgea = round(p21_un_mgea_raw, 4)
    p21_un_ret = round(p21_un_ret_raw, 4)
    p21_un_nored = round(p21_un_nored_raw, 4)
    p21_cue_mgea = round(p21_cue_mgea_raw, 4)
    p21_cue_ret = round(p21_cue_ret_raw, 4)
    p21_cue_naive_ret = round(p21_cue_naive_ret_raw, 4)
    p21_honest = bool(p21_zero_leak and p21_un_below_nored)
    p21_leak_phrase = (
        f"Zero-leak ({p21_mis}/{p21_pairs_checked} mismatches)"
        if p21_zero_leak
        else f"Leakage detected ({p21_mis}/{p21_pairs_checked} mismatches)"
    )
    p21_cue_verb = "lifts retention to" if p21_cue_lifts_ret else "yields retention"

    p23_q = p23_p5["max_quintile_commit_unit"]
    p23_n = p23_p5["size_preserving_null_max_quintile"]
    p23_sh = p23_p5["showcase_retirement_audit_p23_3"]
    p23_obs_raw = float(p23_q["q5_over_q1_ratio"])
    p23_null_raw = float(p23_n["analytic_uniform_null_ratio"])
    p23_perm_raw = float(p23_n["label_permutation_null_mean_ratio"])
    p23_perm_exc_pct_raw = 100.0 * float(p23_n["fraction_permutations_exceeding_observed"])
    p23_sh_ret = bool(p23_sh["true_retirement"])
    p23_sh_files = int(p23_sh["files_touched_in_commit"])
    p23_obs_lt_null = bool(p23_obs_raw < p23_null_raw)
    p23_obs = round(p23_obs_raw, 4)
    p23_null = round(p23_null_raw, 4)
    p23_perm = round(p23_perm_raw, 4)
    p23_perm_exc_pct = round(p23_perm_exc_pct_raw, 1)
    p23_honest = bool(p23_obs_lt_null and (not p23_sh_ret))
    p23_rel_phrase = "lies below" if p23_obs_lt_null else "meets or exceeds"

    p24_h = p24["headline_summary"]
    p24_ch = p24_c["headline_summary"]
    p24_id = bool(p24_ch["s4_and_c24_identical_spectrum_p24_1"])
    p24_s4_ts = [float(x) for x in p24_ch["s4_timescales_tau1_tau2_tau3"]]
    p24_c24_ts = [float(x) for x in p24_ch["c24_abelian_timescales_tau1_tau2_tau3"]]
    p24_a5 = int(p24_ch["a5_nested_nonnormal_stages"])
    p24_fm_ver = str(p24_h["open_inv_forward_meter_gen_verified"])
    p24_fm_r2 = float(p24_h["open_inv_exact_heldout_r2_mean"])
    p24_honest = bool(p24_id and p24_a5 > 1)
    p24_spec_phrase = "order-only" if p24_id else "group-distinguishing"

    # P25: distinguish capped-600 sample (112/188, 7/9 certified optimal, 2 node-cap reached)
    # from completed uncapped replay (114/199, 9/9 certified optimal), evaluated pre-rounding!
    p25_s = p25["summary"]
    p25_uncap = p25_s["exp3_bnb_complete_uncapped"]
    p25_b1 = p25_c["exp_b_quadratic_and_sos"]["B1_ellipsoidal_spectrahedral_vs_farkas"]
    p25_b1b = p25_c["exp_b_quadratic_and_sos"]["B1b_nonconvex_quadratic_slemma_vs_linear"]
    p25_single = int(p25_s["total_antiparallel_self_contradiction_queries"])
    p25_inj2 = int(p25_s["injected_antiparallel_equality_2row_audit"]["trivial_2row_baseline_total_hits"])
    p25_nat2 = int(p25_s["trivial_2row_baseline_total_hits_all_proportional_pairs"])
    p25_ra_reuse_raw = float(p25_s["regime_A_exact_rational_overall_reuse_rate"])
    p25_ra_med_raw = float(p25_s["regime_A_median_speedup"])
    p25_ra_wins = int(p25_s["regime_A_wins_gt_1x"])
    p25_ra_inst = int(p25_s["regime_A_instances_with_infeas"])
    p25_rb_reuse_raw = float(p25_s["regime_B_exact_rational_overall_reuse_rate"])
    p25_rb_med_raw = float(p25_s["regime_B_median_speedup"])
    p25_rb_wins = int(p25_s["regime_B_wins_gt_1x"])
    p25_rb_inst = int(p25_s["regime_B_instances_with_infeas"])
    p25_bnb_hits = int(p25_s["exp3_bnb_exact_farkas_hits_nnz_gt_2"])
    p25_bnb_tot = int(p25_s["exp3_bnb_total_infeasible_nodes"])
    p25_cap_opt = int(p25_s["exp3_bnb_capped600_n_certified_optimal"])
    p25_cap_reached = int(p25_s["exp3_bnb_capped600_n_node_cap_reached"])
    p25_cap_mdknap_status = str(p25_s["exp3_bnb_capped600_mdknap2_status"])
    p25_cap_mdknap_inc = float(p25_s["exp3_bnb_capped600_mdknap2_incumbent"])
    p25_uncap_hits = int(p25_uncap["total_exact_farkas_hits_nnz_gt_2"])
    p25_uncap_tot = int(p25_uncap["total_infeasible_node_lps"])
    p25_uncap_opt = int(p25_uncap["n_certified_optimal"])
    p25_uncap_all_opt = bool(p25_uncap["all_certified_optimal"])
    p25_uncap_mdknap_opt = float(p25_uncap["mdknap_22v_2_certified_optimum"])
    p25_hb_min_raw = min(float(r["harvested_hahn_banach_recall_mode1"]) for r in p25_b1)
    p25_lin_max_raw = max(float(r["linear_hyperplane_recall"]) for r in p25_b1b)
    p25_sl_min_raw = min(float(r["slemma_recall_mode1"]) for r in p25_b1b)
    p25_sl_max_raw = max(float(r["slemma_recall_mode1"]) for r in p25_b1b)
    p25_capped_incomplete = bool(p25_cap_reached > 0 or p25_cap_mdknap_status != "optimal")
    p25_lin_exact_zero = bool(p25_lin_max_raw == 0.0)
    p25_slemma_separates = bool(p25_lin_exact_zero and p25_sl_min_raw > 0.9)
    p25_ra_reuse = round(p25_ra_reuse_raw, 4)
    p25_ra_med = round(p25_ra_med_raw, 2)
    p25_rb_reuse = round(p25_rb_reuse_raw, 4)
    p25_rb_med = round(p25_rb_med_raw, 2)
    p25_hb_min = round(p25_hb_min_raw, 4)
    p25_sl_min = round(p25_sl_min_raw, 4)
    p25_sl_max = round(p25_sl_max_raw, 4)
    p25_honest = bool(
        p25_single == 0
        and p25_inj2 == 0
        and p25_slemma_separates
        and p25_uncap_all_opt
    )
    p25_bnb_phrase = (
        f"capped-600 B&B {p25_bnb_hits}/{p25_bnb_tot} ({p25_cap_opt}/9 certified optimal, "
        f"{p25_cap_reached} node-cap reached, mdknap2 {p25_cap_mdknap_status} at {p25_cap_mdknap_inc:.1f}); "
        f"completed uncapped replay {p25_uncap_hits}/{p25_uncap_tot} "
        f"({p25_uncap_opt}/9 {'certified optimal' if p25_uncap_all_opt else 'incomplete'}, mdknap2 opt {p25_uncap_mdknap_opt:.1f})"
        if p25_capped_incomplete
        else (
            f"B&B {p25_bnb_hits}/{p25_bnb_tot} ({p25_cap_opt}/9 certified optimal, 0 capped); "
            f"uncapped replay {p25_uncap_hits}/{p25_uncap_tot} ({p25_uncap_opt}/9 "
            f"{'certified optimal' if p25_uncap_all_opt else 'incomplete'})"
        )
    )
    p25_shell_phrase = (
        "S-lemma separates on nonconvex shells"
        if p25_slemma_separates
        else "S-lemma separation condition not met on nonconvex shells"
    )

    entries: list[dict[str, Any]] = [
        # --- Domain 1: Formal Mathematics (P05, P06, P15, P16, P25) ---
        {
            "paper": "P05",
            "domain": "Formal Mathematics",
            "metrics": {
                "survival_1yr_all_fix": p05_s_all,
                "survival_1yr_local_le20": p05_s_l20,
                "survival_1yr_non_cosmetic": p05_s_nc,
                "survival_1yr_non_cosmetic_le20": p05_s_nc20,
            },
            "honest_null_or_reversal_reported": p05_reverses_85,
            "summary": (
                f"Multi-definition 1-year survival spans {100.0 * p05_s_all:.2f}% (all fix) to "
                f"{100.0 * p05_s_nc20:.2f}% (non-cosmetic <=20 files), {p05_rev_phrase}"
            ),
        },
        {
            "paper": "P06",
            "domain": "Formal Mathematics",
            "metrics": {
                "noisy_400dag_backward_acc": p06_bk_acc,
                "noisy_400dag_backward_det": p06_bk_det,
                "noisy_400dag_backward_fpr": p06_bk_fpr,
                "noisy_400dag_eval_speedup_vs_reverify": p06_speedup,
                "noisy_400dag_forward_acc": p06_fw_acc,
                "noisy_400dag_static_acc": p06_st_acc,
                "ground_truth_unsafe_total": p06_gt_unsafe_tot,
                "ground_truth_mc_only_unsafe": p06_gt_mc_only,
                "ground_truth_corner_sweep_extra_unsafe": p06_gt_corner_extra,
                "dag_0139_corner_unsafe_not_certified_safe": p06_dag139_corner_unsafe,
                "test6_nonlipschitz_realized_excess": p06_t6_exc,
                "test6_backward_missed_spike": p06_t6_false_cert_missed,
                "test6_unverified_flagged_unsafe": p06_t6_unver_flagged,
                "test6_lipschitz_blindspot_demonstrated": p06_t6_blindspot,
            },
            "honest_null_or_reversal_reported": p06_honest,
            "summary": (
                f"Internal 400-DAG backward transport achieves {100.0 * p06_bk_acc:.2f}% acc "
                f"({100.0 * p06_bk_det:.1f}% det, {100.0 * p06_bk_fpr:.1f}% FPR) at {p06_speedup:.2f}x fewer stage evals "
                f"vs. naive re-verification; corner sweep adds {p06_gt_corner_extra} unsafe DAGs above {p06_gt_mc_only} MC-only "
                f"(total {p06_gt_unsafe_tot}, incl. DAG_0139); Test 6 non-Lipschitz spike (excess {p06_t6_exc:.4f}): {p06_t6_phrase}."
            ),
        },
        {
            "paper": "P15",
            "domain": "Formal Mathematics",
            "metrics": {
                "ood56_uniform_delta_nats": p15_unif,
                "ood56_freq_ce_delta_nats": p15_freq,
                "ood56_huffman_delta_nats": p15_huff,
                "ood56_unigram_prior_alone_nats": p15_unig,
                "shuffled_null_share_pct": p15_sh_pct,
            },
            "honest_null_or_reversal_reported": p15_honest,
            "summary": (
                f"{p15_lead}, and {p15_sh_pct:.2f}% of reduction is within-proof unigram overlap."
            ),
        },
        {
            "paper": "P16",
            "domain": "Formal Mathematics",
            "metrics": {
                "php6_plain_res_steps": p16_php6,
                "php7_plain_res_steps": p16_php7,
                "php8_plain_res_steps": p16_php8,
                "php9_plain_res_steps": p16_php9,
                "php9_cook_er_total_steps": p16_php9_er,
            },
            "honest_null_or_reversal_reported": p16_honest,
            "summary": (
                f"{p16_wall_phrase}: live-verified plain Resolution solves PHP_6 ({p16_php6:,}), "
                f"PHP_7 ({p16_php7:,}), and PHP_8 ({p16_php8:,}); {p16_cross_phrase} "
                f"({p16_php9:,} plain vs {p16_php9_er:,} Cook ER)."
            ),
        },
        {
            "paper": "P25",
            "domain": "Formal Mathematics",
            "metrics": {
                "single_row_contradictions": p25_single,
                "trivial_2row_hits": p25_inj2,
                "native_preexisting_2row_proportional_hits": p25_nat2,
                "regime_A_exact_rational_reuse": p25_ra_reuse,
                "regime_A_wins_gt_1x": p25_ra_wins,
                "regime_A_instances_with_infeas": p25_ra_inst,
                "regime_A_median_speedup": p25_ra_med,
                "regime_B_exact_rational_reuse": p25_rb_reuse,
                "regime_B_wins_gt_1x": p25_rb_wins,
                "regime_B_instances_with_infeas": p25_rb_inst,
                "regime_B_median_speedup": p25_rb_med,
                "exp3_bnb_exact_farkas_hits_nnz_gt_2": p25_bnb_hits,
                "exp3_bnb_total_infeasible_nodes": p25_bnb_tot,
                "exp3_bnb_capped600_certified_optimal": p25_cap_opt,
                "exp3_bnb_capped600_node_cap_reached": p25_cap_reached,
                "exp3_bnb_capped600_mdknap2_status": p25_cap_mdknap_status,
                "exp3_bnb_capped600_incomplete": p25_capped_incomplete,
                "exp3_bnb_uncapped_exact_farkas_hits_nnz_gt_2": p25_uncap_hits,
                "exp3_bnb_uncapped_total_infeasible_nodes": p25_uncap_tot,
                "exp3_bnb_uncapped_certified_optimal": p25_uncap_opt,
                "exp3_bnb_uncapped_all_certified_optimal": p25_uncap_all_opt,
                "convex_ellipsoid_hahn_banach_min_recall": p25_hb_min,
                "nonconvex_linear_recall": p25_lin_max_raw,
                "nonconvex_slemma_min_recall_mode1": p25_sl_min,
                "nonconvex_slemma_max_recall_mode1": p25_sl_max,
            },
            "honest_null_or_reversal_reported": p25_honest,
            "summary": (
                f"{p25_single} single-row contradictions ({p25_inj2} injected 2-row hits; {p25_nat2} native 2-row pairs); "
                f"{100.0 * p25_ra_reuse:.2f}% Regime A exact-rational reuse ({p25_ra_wins}/{p25_ra_inst} wins, {p25_ra_med:.2f}x median; "
                f"Regime B {p25_rb_wins}/{p25_rb_inst}, {p25_rb_med:.2f}x; {p25_bnb_phrase}); "
                f"{p25_shell_phrase} ({100.0 * p25_sl_min:.1f}%--{100.0 * p25_sl_max:.1f}% vs "
                f"{_format_rate_pct_preserving_nonzero(p25_lin_max_raw, zero_decimals=1)} linear)."
            ),
        },
        # --- Domain 2: Physical & Network Systems (P03, P04, P10, P11, P23) ---
        {
            "paper": "P03",
            "domain": "Physical & Network Systems",
            "metrics": {
                "preincident_standing_blast_reduction": p03_stand,
                "reactive_exact_blast_reduction": p03_react_ex,
                "reactive_mislocalized_blast_reduction": p03_react_mis,
                "random_standing_blast_reduction": p03_rand,
                "h1_refuted_on_mean_matched_bank": p03_h1_ref,
            },
            "honest_null_or_reversal_reported": p03_honest,
            "summary": (
                f"Pre-incident standing membrane cuts blast by {100.0 * p03_stand:.2f}% "
                f"({'below' if p03_stand_lt_react else 'at/above'} {100.0 * p03_react_ex:.1f}% reactive exact, "
                f"vs {100.0 * p03_react_mis:.2f}% 1-2 hop mislocalized, {100.0 * p03_rand:.2f}% random); "
                f"H1 refutation triggered={p03_h1_ref}."
            ),
        },
        {
            "paper": "P04",
            "domain": "Physical & Network Systems",
            "metrics": {
                "true_nonoverlapping_red_B1000_pct": p04_t1k,
                "true_nonoverlapping_red_B20000_pct": p04_t20k,
                "additive_envelope_red_B1000_pct": p04_a1k,
                "additive_envelope_red_B20000_pct": p04_a20k,
                "fix_only_oracle_additive_gap_pct": p04_gap,
                "h5_fix_only_refuted": p04_h5_ref,
            },
            "honest_null_or_reversal_reported": p04_honest,
            "summary": (
                f"True non-overlapping stale file-day reduction is {p04_t1k:.2f}%--{p04_t20k:.2f}% "
                f"({'below' if p04_true_lt_add else 'at/above'} {p04_a1k:.1f}%--{p04_a20k:.1f}% additive pair-day envelope); "
                f"fix-only sensitivity H5 refuted={p04_h5_ref} ({p04_gap:.1f}% oracle gap)."
            ),
        },
        {
            "paper": "P10",
            "domain": "Physical & Network Systems",
            "metrics": {
                "mean_null_frac_w_lt_p": p10_null_frac,
                "domains_null_100pct": p10_dom100,
                "mean_pendant_share_of_bridges": p10_pend,
                "confirmed_degree_driven_null": p10_conf,
            },
            "honest_null_or_reversal_reported": p10_honest,
            "summary": (
                f"Degree-preserving rewiring null shows w<p in {100.0 * p10_null_frac:.2f}% of random graphs "
                f"({p10_dom100}/12 domains at 100%, {100.0 * p10_pend:.2f}% pendant bridges); "
                f"degree-driven null confirmed={p10_conf}."
            ),
        },
        {
            "paper": "P11",
            "domain": "Physical & Network Systems",
            "metrics": {
                "blind_dual_margin_auc_reg0": p11_dual,
                "blind_capacity_dist_auc_reg0": p11_cap,
                "blind_trend_forecast_auc_reg0": p11_trend,
                "blind_csd_auc_reg0": p11_csd,
                "noise_sub_max_diff": p11_noise_raw,
                "noise_sub_exact_zero": p11_noise_exact_zero,
            },
            "honest_null_or_reversal_reported": p11_honest,
            "summary": (
                f"Equal-input blind dual margin reaches AUC={p11_dual:.4f} (capacity distance "
                f"{p11_cap:.4f}, trend {p11_trend:.4f}, {p11_csd_rel} CSD {p11_csd:.4f}; noise-sub diff={p11_noise_str})."
            ),
        },
        {
            "paper": "P23",
            "domain": "Physical & Network Systems",
            "metrics": {
                "observed_q5_q1_ratio": p23_obs,
                "analytic_uniform_null_ratio": p23_null,
                "perm_null_mean_ratio": p23_perm,
                "perm_exceed_obs_pct": p23_perm_exc_pct,
                "showcase_unused_tactic_true_retirement": p23_sh_ret,
                "showcase_files_touched": p23_sh_files,
            },
            "honest_null_or_reversal_reported": p23_honest,
            "summary": (
                f"Observed max-quintile ripple {p23_obs:.2f}x {p23_rel_phrase} analytic uniform null {p23_null:.2f}x "
                f"({p23_perm_exc_pct:.1f}% of permutations exceed observed); UnusedTacticExtension "
                f"true_retirement={p23_sh_ret} ({p23_sh_files}-file consolidation)."
            ),
        },
        # --- Domain 3: Open Biology & Morphogenesis (P07, P09, P20, P21) ---
        {
            "paper": "P07",
            "domain": "Open Biology & Morphogenesis",
            "metrics": {
                "high_dilution_coinductive_f1": p07_f1_raw,
                "high_dilution_false_retention": p07_fr_raw,
                "stoichiometric_drain_falsified": p07_drain,
            },
            "honest_null_or_reversal_reported": p07_honest,
            "summary": (
                f"Evaluated against independent RK2 mass-action Hill ODE; kinetic washout gives "
                f"{100.0 * p07_fr_raw:.1f}% false retention and F1={_format_scalar_preserving_nonzero(p07_f1_raw, zero_decimals=2)} "
                f"(stoichiometric drain falsified={p07_drain})."
            ),
        },
        {
            "paper": "P09",
            "domain": "Open Biology & Morphogenesis",
            "metrics": {
                "fixed_cond_no_shortcuts_n60_survived": p09_s60,
                "fixed_cond_no_shortcuts_n60_total": p09_n60,
                "fixed_cond_no_shortcuts_n48_survived": p09_s48,
                "fixed_cond_no_shortcuts_n48_total": p09_n48,
                "fixed_cond_mean_evals": p09_evals,
                "blackbox_unknown_param_survived": p09_bb_s,
                "blackbox_unknown_param_total": p09_bb_n,
            },
            "honest_null_or_reversal_reported": p09_honest,
            "summary": (
                f"{p09_lead} fixed conditional grammar declining shortcuts alone achieves "
                f"{p09_s60}/{p09_n60} and {p09_s48}/{p09_n48} survival in {p09_evals:.1f} eval; "
                f"black-box unknown-param Red-Queen archive achieves {p09_bb_s}/{p09_bb_n}."
            ),
        },
        {
            "paper": "P20",
            "domain": "Open Biology & Morphogenesis",
            "metrics": {
                "analytic_k_star_is_measured": p20_kstar_meas,
                "exec_dag_high_mod_raw_ratio": p20_dag_raw,
                "exec_dag_high_mod_zlib_ratio": p20_dag_zlib,
                "exec_dag_high_mod_wall_speedup": p20_dag_spd,
                "exec_mathlib_raw_ratio_min": p20_ml_raw_min,
                "exec_mathlib_raw_ratio_max": p20_ml_raw_max,
                "exec_mathlib_zlib_ratio_min": p20_ml_zlib_min,
                "exec_mathlib_zlib_ratio_max": p20_ml_zlib_max,
            },
            "honest_null_or_reversal_reported": p20_honest,
            "summary": (
                f"Analytic k* is_measured={p20_kstar_meas}; real DAG seed achieves {p20_dag_spd:.2f}x "
                f"maintain speedup ({p20_dag_zlib:.2f}x zlib), while {p20_zlib_phrase} "
                f"({p20_ml_zlib_min:.2f}x--{p20_ml_zlib_max:.2f}x)."
            ),
        },
        {
            "paper": "P21",
            "domain": "Open Biology & Morphogenesis",
            "metrics": {
                "noise_sub_mismatches": p21_mis,
                "noise_sub_pairs_checked": p21_pairs_checked,
                "noise_sub_zero_leak_verified": p21_zero_leak,
                "unannounced_mgea_post_fitness": p21_un_mgea,
                "unannounced_mgea_retention": p21_un_ret,
                "unannounced_noreduce_post_fitness": p21_un_nored,
                "public_cue_mgea_post_fitness": p21_cue_mgea,
                "public_cue_mgea_retention": p21_cue_ret,
                "public_cue_naive_mdl_retention": p21_cue_naive_ret,
            },
            "honest_null_or_reversal_reported": p21_honest,
            "summary": (
                f"{p21_leak_phrase} metered unannounced shift yields {100.0 * p21_un_ret:.1f}% "
                f"MGEA retention ({p21_un_mgea:.4f} vs No-Reduce {p21_un_nored:.4f}); equal-input public noisy cue "
                f"{p21_cue_verb} {100.0 * p21_cue_ret:.1f}% ({p21_cue_mgea:.4f}) while Naive MDL is "
                f"{_format_rate_pct_preserving_nonzero(p21_cue_naive_ret_raw, zero_decimals=1)}."
            ),
        },
        # --- Domain 4: AI-Evolved Empirical Science (P01, P02, P12, P14, P17) ---
        {
            "paper": "P01",
            "domain": "AI-Evolved Empirical Science",
            "metrics": {
                "noisy_4pillar_det": p01_det,
                "noisy_4pillar_fpr": p01_fpr,
                "noisy_4pillar_acc": p01_acc,
                "noisy_small_gain_acc": p01_sg_acc,
                "noiseless_4pillar_acc": p01_nl_acc,
                "test6_slow_mode_rho102_missed_by_T20": p01_t6_missed,
            },
            "honest_null_or_reversal_reported": p01_honest,
            "summary": (
                f"Decoupled noisy regime: Four-Pillar gets {100.0 * p01_det:.1f}% det / {100.0 * p01_fpr:.1f}% FPR / "
                f"{100.0 * p01_acc:.1f}% acc (vs Small-Gain {100.0 * p01_sg_acc:.1f}% acc); "
                f"finite-horizon T=20 {p01_t6_phrase} ({p01_t6_missed})."
            ),
        },
        {
            "paper": "P02",
            "domain": "AI-Evolved Empirical Science",
            "metrics": {
                "odd_dim_conjecture_refuted": p02_refuted,
                "d5_exact_theta_counterexample": p02_d5_th,
                "d5_involutionary_ceiling": p02_d5_ceil,
                "true_global_supremum_d_ge_4": p02_sup,
            },
            "honest_null_or_reversal_reported": p02_honest,
            "summary": (
                f"Global odd-dim d/(d+1) conjecture refuted={p02_refuted}: exact rational d=5 counterexample "
                f"reaches Theta={p02_d5_th:.5f} {p02_cmp_op} ceiling {p02_d5_ceil:.5f}; "
                f"true global supremum is {p02_sup:.1f} for all d>=4."
            ),
        },
        {
            "paper": "P12",
            "domain": "AI-Evolved Empirical Science",
            "metrics": {
                "direct_external_tau_q002": p12_dir,
                "weighted_consensus_tau_q002": p12_wt,
                "performative_stage3_tau": p12_s3,
                "performative_stage4_q022_tau": p12_s4_q22,
                "performative_direct_ext_q010_tau": p12_s4_dir,
                "performative_noise_sub_tau": p12_noise,
            },
            "honest_null_or_reversal_reported": p12_honest,
            "summary": (
                f"Direct-external reading {p12_elim_phrase} at q=0.02 (tau={p12_dir:+.4f} vs {p12_wt:+.4f} consensus); "
                f"performative Stage 4 reaches {p12_s4_q22:+.4f}/{p12_s4_dir:+.4f} vs noise control {p12_noise:+.4f}."
            ),
        },
        {
            "paper": "P14",
            "domain": "AI-Evolved Empirical Science",
            "metrics": {
                "unstopped_solve_rate": p14_un_r,
                "blind_e_valuator_solve_rate": p14_ev_r,
                "blind_e_valuator_lift_pp": p14_ev_lift,
                "blind_e_valuator_fs_given_solvable": p14_ev_fs_raw,
                "blind_e_valuator_fs_exact_zero": p14_ev_fs_exact_zero,
                "blind_e_valuator_audited_false_stops": p14_ev_aud_fs,
                "blind_e_valuator_audited_exposure_n": p14_ev_aud_n,
                "blind_e_valuator_cp95_upper": round(p14_ev_cp95_raw, 6),
                "fixed_cutoff_s36_solve_rate": p14_s36_r,
                "fixed_cutoff_s36_lift_pp": p14_s36_lift,
                "fixed_cutoff_s36_fs_given_solvable": p14_s36_fs_raw,
                "phase8_buggy_order_diamonds_flagged_before_solve": p14_buggy_diamonds_before_solve,
                "phase8_repaired_order_diamonds_flagged": p14_repaired_diamonds_flagged,
                "phase8_buggy_order_parity_traps_missed": p14_buggy_traps_missed,
                "phase8_repaired_order_parity_traps_missed": p14_repaired_traps_missed,
                "phase8_buggy_hybrid_audited_false_stops": p14_buggy_hyb_aud_fs,
                "phase8_buggy_hybrid_audited_n": p14_buggy_hyb_aud_n,
                "phase8_repaired_hybrid_realized_lift_pp": round(p14_rep_lift_raw, 2),
                "phase8_repaired_hybrid_audited_false_stops": p14_rep_aud_fs,
                "phase8_repaired_hybrid_audited_n": p14_rep_aud_n,
                "phase8_repaired_hybrid_cp95_upper": round(p14_rep_cp95_raw, 6),
            },
            "honest_null_or_reversal_reported": p14_honest,
            "summary": (
                f"Causal prefix-invariant blind e-valuator gives {p14_ev_lift:+.2f}pp lift "
                f"({100.0 * p14_ev_r:.2f}% vs {100.0 * p14_un_r:.2f}% unstopped) at {p14_ev_fs_phrase}, "
                f"while fixed cutoff s36 gives {p14_s36_lift:+.2f}pp lift at {100.0 * p14_s36_fs_raw:.2f}% FS; "
                f"Phase VIII node-order audit: buggy order flagged {p14_buggy_diamonds_before_solve} diamonds / "
                f"missed {p14_buggy_traps_missed} traps ({p14_buggy_hyb_aud_fs}/{p14_buggy_hyb_aud_n} audited FS), "
                f"repaired order gives {p14_repaired_diamonds_flagged} diamonds / {p14_repaired_traps_missed} traps missed "
                f"({p14_rep_aud_fs}/{p14_rep_aud_n} audited FS, CP 95% upper {100.0 * p14_rep_cp95_raw:.2f}%, +{p14_rep_lift_raw:.2f}pp)."
            ),
        },
        {
            "paper": "P17",
            "domain": "AI-Evolved Empirical Science",
            "metrics": {
                "firewall_immutable_enforced": p17_imm,
                "all_3_poisoning_attacks_blocked": p17_blk,
                "bench1a_two_tier_solve_rate": p17_1a_tt,
                "bench1a_fixed_dict_solve_rate": p17_1a_fd,
                "bench1b_two_tier_tier1_solve": p17_1b_t1,
                "bench1b_two_tier_tier2_provisional": p17_1b_t2,
                "bench1b_two_tier_unsound_rate": p17_1b_uns_raw,
            },
            "honest_null_or_reversal_reported": p17_honest,
            "summary": (
                f"Immutable Tier-1 firewall (enforced={p17_imm}, all_attacks_blocked={p17_blk}); "
                f"equalized Bench 1a {p17_rev_phrase} ({100.0 * p17_1a_tt:.2f}% Two-Tier vs "
                f"{100.0 * p17_1a_fd:.2f}% Fixed-Dict) while Bench 1b holds "
                f"{_format_rate_pct_preserving_nonzero(p17_1b_uns_raw, zero_decimals=1)} unsoundness."
            ),
        },
        # --- Domain 5: Plural Legal & Constitutional Governance (P08, P13, P18, P24) ---
        {
            "paper": "P08",
            "domain": "Plural Legal & Constitutional Governance",
            "metrics": {
                "explicit_Tz_interfaces": p08_int,
                "explicit_Tz_demands": p08_dem,
                "explicit_Tz_violations": p08_viol,
                "glen_macaque_aligned_rate": p08_al_r,
                "glen_macaque_aligned_ci95": p08_al_ci,
                "glen_macaque_all26_rate": p08_26_r,
                "glen_macaque_all26_ci95": p08_26_ci,
            },
            "honest_null_or_reversal_reported": p08_honest,
            "summary": (
                f"Explicit T_z rank over Q verified across {p08_int:,} interfaces / {p08_dem:,} demands "
                f"({p08_viol} violations); Glen et al. macaque aligned rate {100.0 * p08_al_r:.1f}% "
                f"(95% CI {p08_al_ci}) {p08_rev_verb} {100.0 * p08_26_r:.1f}% (95% CI {p08_26_ci}) on all-26."
            ),
        },
        {
            "paper": "P13",
            "domain": "Plural Legal & Constitutional Governance",
            "metrics": {
                "ostrom_k8_blocking_capture": p13_ob,
                "ostrom_k8_route_passage_capture": p13_or,
                "unicameral_k8_blocking_capture": p13_ub,
                "unicameral_k8_route_passage_capture": p13_ur,
                "no_oracle_petition_off_menu_reach": p13_reach,
                "no_oracle_regret_cut_vs_veto_pct": p13_regret,
                "oracle_access": p13_oracle,
            },
            "honest_null_or_reversal_reported": p13_honest,
            "summary": (
                f"Blocking-cut vs route-passage capture {p13_inv_label}: Ostrom k=8 has {100.0 * p13_ob:.2f}% "
                f"blocking capture vs {100.0 * p13_or:.1f}% bad-amendment route passage; {p13_oracle_label} "
                f"(oracle={p13_oracle}) petition achieves {100.0 * p13_reach:.1f}% reach / {p13_regret:.1f}% regret cut."
            ),
        },
        {
            "paper": "P18",
            "domain": "Plural Legal & Constitutional Governance",
            "metrics": {
                "blind_plural_derivation": p18_blind_str,
                "blind_plural_derivation_pct": round(p18_blind_pct_raw, 2),
                "supplied_union_plural_echo": p18_echo_str,
                "supplied_union_plural_echo_pct": round(p18_echo_pct_raw, 2),
                "native_transitive_taint_probes": p18_taint_probes,
                "native_transitive_taint_leaks_2000": p18_taint_leaks,
                "native_transitive_taint_leakage_pct": p18_taint_leak_pct,
                "native_taint_isolation_verified": p18_taint_isolated,
                "silverthorne_dual_parent_retained": p18_silv_ret,
                "silverthorne_dual_parent_total": p18_silv_tot,
                "silverthorne_overall_leakage_pct": p18_silv_leak_pct,
                "h2h_p18_blind_fidelity_pct": p18_h2h_fid,
            },
            "honest_null_or_reversal_reported": p18_honest,
            "summary": (
                f"Blind plural derivation is {p18_blind_str} ({p18_blind_pct_raw:.1f}%) vs {p18_echo_str} "
                f"({p18_echo_pct_raw:.1f}%) echo; native transitive taint yields {p18_taint_leaks:,}/{p18_taint_probes:,} "
                f"leaks ({p18_taint_leak_pct:.2f}%, {p18_taint_status}) while Silverthorne independent-source attenuation retains "
                f"{p18_silv_ret}/{p18_silv_tot} dual-parent records ({p18_silv_leak_pct:.1f}% overall leakage)."
            ),
        },
        {
            "paper": "P24",
            "domain": "Plural Legal & Constitutional Governance",
            "metrics": {
                "s4_and_c24_identical_spectrum": p24_id,
                "s4_timescales": p24_s4_ts,
                "c24_timescales": p24_c24_ts,
                "a5_nested_nonnormal_stages": p24_a5,
                "forward_meter_verified": p24_fm_ver,
                "forward_meter_exact_r2": p24_fm_r2,
            },
            "honest_null_or_reversal_reported": p24_honest,
            "summary": (
                f"Subgroup-shell spectrum is {p24_spec_phrase} (C_24==S_4={p24_id}) and non-normal A_5 shells give "
                f"{p24_a5} stages (simplicity forbids plateaus only for class functions); "
                f"forward meters verify {p24_fm_ver} (held-out R^2={p24_fm_r2:.4f})."
            ),
        },
    ]

    return {
        "schema": "phase8-non-averaged-integrity-ledger-v1",
        "cross_domain_composite_averaging": False,
        "dynamic_prose_and_flags": True,
        "pre_rounding_predicates_enforced": True,
        "retired_v1_v2_artifacts": [
            "five_domain_stage4_composite_average",
            "twenty_nine_fold_corruption_drop",
            "padded_70_lineage_synthetic_math_benchmark",
        ],
        "total_companion_works_audited": len(entries),
        "works_reporting_honest_null_or_reversal": sum(
            1 for e in entries if e["honest_null_or_reversal_reported"]
        ),
        "source_json_count": len(source_manifest),
        "source_manifest": source_manifest,
        "entries": entries,
    }


compute_phase7_cross_domain_integrity_ledger = compute_phase6_cross_domain_integrity_ledger
compute_phase8_cross_domain_integrity_ledger = compute_phase6_cross_domain_integrity_ledger


# =============================================================================
# 3. Live 23-Engine Contract Audit & Phase VI Lean 4.36.0 Architecture Matrix
# =============================================================================


def audit_all_wave1_to_6_engines() -> dict[str, Any]:
    """Programmatically import all 23 Wave 1--6 Python engines and run live contract probes."""
    probes: dict[str, tuple[str, Any]] = {
        "open_cic": (
            "compose_affine associativity",
            lambda m: abs(
                m.compose_affine(m.AffineBound(1.0, 2.0), m.AffineBound(0.5, 3.0)).eps - 2.0
            ) < 1e-12,
        ),
        "revision_rights": (
            "odd triangle frustration index == 1",
            lambda m: m.analyze_signed_graph([0, 1, 2], [(0, 1, -1), (1, 2, -1), (2, 0, -1)]).frustration_index == 1,
        ),
        "claim_vitality": (
            "freshness_exp monotonicity",
            lambda m: m.freshness_exp(1.0, 2.0) > m.freshness_exp(1.0, 0.5),
        ),
        "proof_generativity": (
            "diamond network row count 4n+1",
            lambda m: m.build_diamond_network(3)[1].shape[0] == 13,
        ),
        "closure_lattice": (
            "5-axis lattice size == 243",
            lambda m: len(m.all_closure_profiles(5)) == 243,
        ),
        "repair_elegance": (
            "star_tree(16) R*D == 15",
            lambda m: abs(m.presentation_repair_profile(m.make_star_tree(16)).R_times_D - 15.0) < 1e-9,
        ),
        "ai_science_verification": (
            "robust contract composition d_Z = eps_g + L_g*eps_f",
            lambda m: abs(
                m.compose_robust_contracts(
                    [m.StageContract("s1", 0.2, 2.0), m.StageContract("s2", 0.3, 1.5)]
                )["composed_eps"]
                - 0.6
            ) < 1e-12,
        ),
        "mortal_invariants": (
            "Le Cam TV bound exact on identical distributions",
            lambda m: abs(m.le_cam_tv_bound([0.5, 0.5], [0.5, 0.5])["bayes_min_error"] - 0.5) < 1e-12,
        ),
        "proof_maintenance_thermo": (
            "Kalman Prop 10 identity residual < 1e-9",
            lambda m: m.kalman_tracking_info_rate(1.0, 0.25, [0.2, 0.5])["max_prop10_identity_residual"] < 1e-9,
        ),
        "constraint_stress": (
            "triangle network dual utilization == 1.5",
            lambda m: abs(
                m.solve_dual_utilization(
                    np.vstack([m.build_triangle_network().A_balance, m.build_triangle_network().A_period]),
                    np.concatenate([m.build_triangle_network().b_balance, m.build_triangle_network().b_period]),
                    m.build_triangle_network().capacities,
                ).rho_dual
                - 1.5
            ) < 1e-9,
        ),
        "bio_constraint_closure": (
            "total variation distance identity",
            lambda m: abs(m.total_variation_distance([1.0, 0.0], [0.0, 1.0]) - 1.0) < 1e-12,
        ),
        "dual_evolutionary_verification": (
            "quasispecies step preserves [0,1]",
            lambda m: 0.0 <= m.quasispecies_step(10.0, 0.9, 0.01, 0.8) <= 1.0,
        ),
        "coemergent_evaluation": (
            "quadratic q_c == 3 - 2*sqrt(2)",
            lambda m: abs(m.critical_audit_threshold("quadratic") - (3.0 - 2.0 * math.sqrt(2.0))) < 1e-12,
        ),
        "humanist_governance": (
            "discursive dilemma majority inconsistent",
            lambda m: not m.check_discursive_dilemma([(True, True, True), (True, False, False), (False, True, False)])["majority_consistent"],
        ),
        "dying_proof_detection": (
            "single-coin N == 6545 for 299 audits",
            lambda m: m.single_coin_audit_sample_size(299, 0.05, 0.95)["n_stops_required"] == 6545,
        ),
        "process_mining": (
            "Prop 26 win vs bloat sign separation",
            lambda m: m.prop26_compression_gain(20, 20, 10, 8)["net_log_ratio"] < 0
            and m.prop26_compression_gain(20, 80, 10, 8)["net_log_ratio"] > 0,
        ),
        "fixation_escape": (
            "escape-vs-solve 99.9% exit vs ~2% solve",
            lambda m: m.escape_vs_solve_markov(0.5, 0.0025, 10)["final_exit_prob"] > 0.999
            and m.escape_vs_solve_markov(0.5, 0.0025, 10)["final_solve_prob"] < 0.025,
        ),
        "search_open_language": (
            "tree search reversal 2047 < 69905",
            lambda m: m.tree_search_volume(2, 10) == 2047 and m.tree_search_volume(16, 4) == 69905,
        ),
        "legal_interpretation_fibers": (
            "relative H^1 obstruction on pinned tree A-B-C",
            lambda m: m.check_relative_h1_obstruction(
                [("A", "B", 0.0), ("B", "C", 0.0)], {"A": 0.0, "C": 1.0}
            )["has_relative_obstruction"],
        ),
        "horizon_entrenchment": (
            "survival probing err_star == 0.42",
            lambda m: abs(m.survival_constrained_probing_error(0.4, 0.2, 0.05)["err_star"] - 0.42) < 1e-12,
        ),
        "generative_invariant_taxonomy": (
            "open invariant subspace Df=Bw exact dim",
            lambda m: m.open_invariant_generation_subspace(
                np.eye(2), np.array([[1.0], [1.0]])
            )["dim_formula_exact_match"],
        ),
        "morphogenetic_cultivation": (
            "Schur mixed teratogenesis D_eff == -6",
            lambda m: abs(
                float(
                    m.schur_transferred_differential(
                        np.array([[0.0]]), np.array([[2.0]]), np.array([[3.0]]), np.array([[1.0]])
                    )["D_eff"][0, 0]
                )
                - (-6.0)
            ) < 1e-12,
        ),
        "morphogenetic_ea": (
            "adaptive stopping DP antitone in shift risk rho",
            lambda m: m.solve_adaptive_training_stopping_dp(0.0, 8, np.linspace(0, 1, 6)).expected_value_from_start
            > m.solve_adaptive_training_stopping_dp(0.2, 8, np.linspace(0, 1, 6)).expected_value_from_start,
        ),
    }

    records = []
    passed = 0
    for name in WAVE1_TO_6_ENGINE_NAMES:
        mod = importlib.import_module(f"science.{name}")
        desc, fn = probes[name]
        ok = bool(fn(mod))
        passed += int(ok)
        records.append({"engine": name, "contract": desc, "passed": ok})

    return {
        "total_engines": len(WAVE1_TO_6_ENGINE_NAMES),
        "passed_engines": passed,
        "all_passed": passed == len(WAVE1_TO_6_ENGINE_NAMES),
        "records": records,
    }


def _scan_lean_source_declarations(lean_root: pathlib.Path) -> dict[str, tuple[str, str]]:
    """Map every Lean declaration name in `Noetarium/` and `CaseStudies/` to `(module, kind)`."""
    decls: dict[str, tuple[str, str]] = {}
    for base in ("Noetarium", "CaseStudies"):
        base_dir = lean_root / base
        if not base_dir.exists():
            raise FileNotFoundError(f"Missing Lean source directory: {base_dir}")
        for lean_file in sorted(base_dir.rglob("*.lean")):
            mod = ".".join(lean_file.relative_to(lean_root).with_suffix("").parts)
            ns_stack: list[str] = []
            for raw_ln in lean_file.read_text(encoding="utf-8").splitlines():
                ln = raw_ln.strip()
                m_ns = re.match(r"^namespace\s+([A-Za-z0-9_.]+)", ln)
                if m_ns:
                    ns_stack.append(m_ns.group(1))
                    continue
                m_end = re.match(r"^end\s+([A-Za-z0-9_.]+)", ln)
                if m_end and ns_stack:
                    target = m_end.group(1)
                    if ns_stack[-1] == target:
                        ns_stack.pop()
                    else:
                        for i in range(len(ns_stack) - 1, -1, -1):
                            if ns_stack[i] == target:
                                ns_stack = ns_stack[:i]
                                break
                    continue
                m_decl = re.match(
                    r"^(?:@\[[^\]]+\]\s*)*(?:private\s+|protected\s+|noncomputable\s+)*(theorem|lemma|def)\s+([A-Za-z0-9_.']+)",
                    ln,
                )
                if m_decl:
                    kind = "def" if m_decl.group(1) == "def" else "theorem"
                    short = m_decl.group(2)
                    full = ".".join(ns_stack + [short]) if ns_stack else short
                    decls[full] = (mod, kind)
    return decls


def compute_program_architecture_matrix() -> dict[str, Any]:
    """Compute exact kernel-derived Phase VIII Lean 4.36.0 matrix across Clusters I--VIII.

    Reconciles live `#print axioms` declarations in `formal/lean/Tests/AuditAll.lean`,
    live `.lean` source module/kind resolution, `science.lean.KERNEL_AUDIT_REGISTRY`,
    and the sealed Lean 4.36.0 kernel environment audit (`results/phase8_lean_kernel_audit.json`):
      - `1,060` distinct audited Open-Formalisms program/core/case-study declarations
        (`1,059` `theorem` + `1` `def` `Noetarium.Category.assemble_epi` in
        `Noetarium.Category.Factorization`);
      - `110` zero-axiom (pure kernel) + `950` standard-axiom (`propext`,
        `Classical.choice`, `Quot.sound`); `0` `sorry`, `0` custom axioms;
      - Exact defining-module counts across all `43` declaration-bearing modules
        (`AlgebraicSpaces = 7`, `Factorization = 16`, `OpenFormalismsSynthesis = 20`, etc.)
        + `2` import roots (`45` total project modules).
      - Transparently reports any external sibling modules present in workspace `AuditAll.lean`
        outside the 45-module Open-Formalisms program (e.g., `Noetarium.Field.ATF.*`).
    """
    lean_root = ROOT / "formal" / "lean"
    audit_path = lean_root / "Tests" / "AuditAll.lean"
    if not audit_path.exists():
        raise FileNotFoundError(f"Expected Lean audit file at {audit_path}")
    audit_text = audit_path.read_text(encoding="utf-8")
    audit_names = [
        ln.strip()[len("#print axioms "):]
        for ln in audit_text.splitlines()
        if ln.strip().startswith("#print axioms ")
    ]
    if len(audit_names) != len(set(audit_names)):
        raise AssertionError("Duplicate declaration detected in AuditAll.lean")

    # Live source resolution of defining module and declaration kind (theorem vs def)
    source_decls = _scan_lean_source_declarations(lean_root)
    live_mod_counts: dict[str, dict[str, int]] = {}
    live_defs: list[dict[str, str]] = []
    for full_name in audit_names:
        if full_name not in source_decls:
            raise AssertionError(
                f"Audited Lean declaration {full_name} could not be resolved in formal/lean sources"
            )
        mod, kind = source_decls[full_name]
        rec = live_mod_counts.setdefault(mod, {"total_audited": 0, "theorem_count": 0, "def_count": 0})
        rec["total_audited"] += 1
        if kind == "def":
            rec["def_count"] += 1
            live_defs.append({"name": full_name, "module": mod, "kind": kind})
        else:
            rec["theorem_count"] += 1

    # Reconcile 1-to-1 against sealed Phase VIII Lean 4.36.0 kernel environment audit JSON
    # AND api/python/science/lean.py KERNEL_AUDIT_REGISTRY
    kernel_audit, kernel_audit_rel, kernel_audit_sha = _load_sealed_json(
        "book-evolving-science-through-open-self-evolving-languages",
        "phase8_lean_kernel_audit.json",
    )
    per_mod_kernel: dict[str, dict[str, int]] = kernel_audit["per_module_theorem_counts"]
    reg_per_mod: dict[str, dict[str, int]] = lean_registry.KERNEL_AUDIT_REGISTRY["per_module_theorem_counts"]  # type: ignore[assignment]
    if per_mod_kernel != reg_per_mod:
        raise AssertionError(
            "Mismatch between results/phase8_lean_kernel_audit.json and science.lean.KERNEL_AUDIT_REGISTRY"
        )

    missing_mods = set(per_mod_kernel.keys()) - set(live_mod_counts.keys())
    if missing_mods:
        raise AssertionError(
            f"Modules in kernel audit missing from live AuditAll.lean: {sorted(missing_mods)}"
        )

    external_sibling_mods = sorted(set(live_mod_counts.keys()) - set(per_mod_kernel.keys()))
    external_sibling_counts = {m: live_mod_counts[m] for m in external_sibling_mods}
    external_sibling_total = sum(int(r["total_audited"]) for r in external_sibling_counts.values())

    for mod, krec in per_mod_kernel.items():
        lrec = live_mod_counts[mod]
        if (
            lrec["total_audited"] != int(krec["total_audited"])
            or lrec["theorem_count"] != int(krec["theorem_count"])
            or lrec["def_count"] != int(krec["def_count"])
        ):
            raise AssertionError(
                f"Live source count mismatch for {mod}: source={lrec} vs kernel={krec}"
            )

    # Verify kernel totals match per-module sums identically
    total_audited = sum(int(r["total_audited"]) for r in per_mod_kernel.values())
    total_theorems = sum(int(r["theorem_count"]) for r in per_mod_kernel.values())
    total_defs = sum(int(r["def_count"]) for r in per_mod_kernel.values())
    total_zero_ax = sum(int(r["zero_axiom"]) for r in per_mod_kernel.values())
    total_std_ax = sum(int(r["standard_axiom"]) for r in per_mod_kernel.values())
    total_sorry = sum(int(r["sorry_count"]) for r in per_mod_kernel.values())
    total_custom_ax = sum(int(r["custom_axiom_count"]) for r in per_mod_kernel.values())

    if total_audited + external_sibling_total != len(audit_names):
        raise AssertionError(
            f"Audit total mismatch: program={total_audited} + external={external_sibling_total} != {len(audit_names)}"
        )
    if total_audited != int(kernel_audit["totals"]["total_audited_declarations"]):
        raise AssertionError(
            f"Kernel audit total mismatch: {total_audited} vs {kernel_audit['totals']['total_audited_declarations']}"
        )
    if total_theorems + total_defs != total_audited or total_zero_ax + total_std_ax != total_audited:
        raise AssertionError("Kernel breakdown does not sum to total audited declarations")

    works: list[dict[str, Any]] = [
        {"paper": "P01", "cluster": "Cluster I", "lean_ns": "Semantics.AIScienceVerification", "defining_modules": ["Noetarium.Semantics.AIScienceVerification"], "engine": "ai_science_verification", "deps": []},
        {"paper": "P02", "cluster": "Cluster I", "lean_ns": "Category.ClosureLattice", "defining_modules": ["Noetarium.Category.ClosureLattice"], "engine": "closure_lattice", "deps": ["P01"]},
        {"paper": "P03", "cluster": "Cluster I", "lean_ns": "Semantics.MortalInvariants", "defining_modules": ["Noetarium.Semantics.MortalInvariants"], "engine": "mortal_invariants", "deps": ["P01", "P02"]},
        {"paper": "P23", "cluster": "Cluster I", "lean_ns": "Field.HorizonEntrenchment", "defining_modules": ["Noetarium.Field.HorizonEntrenchment"], "engine": "horizon_entrenchment", "deps": ["P02", "P03", "P05"]},
        {"paper": "P24", "cluster": "Cluster I", "lean_ns": "Category.GenerativeInvariantTaxonomy", "defining_modules": ["Noetarium.Category.GenerativeInvariantTaxonomy"], "engine": "generative_invariant_taxonomy", "deps": ["P02", "P08", "P23"]},
        {"paper": "P04", "cluster": "Cluster II", "lean_ns": "Field.MaintenanceThermodynamics", "defining_modules": ["Noetarium.Field.MaintenanceThermodynamics"], "engine": "proof_maintenance_thermo", "deps": ["P03"]},
        {"paper": "P05", "cluster": "Cluster II", "lean_ns": "Semantics.ClaimVitality", "defining_modules": ["Noetarium.Semantics.ClaimVitality"], "engine": "claim_vitality", "deps": ["P01", "P04"]},
        {"paper": "P06", "cluster": "Cluster III", "lean_ns": "Semantics.OpenCIC", "defining_modules": ["Noetarium.Semantics.OpenCIC"], "engine": "open_cic", "deps": ["P05"]},
        {"paper": "P07", "cluster": "Cluster III", "lean_ns": "Social.BioConstraintClosure", "defining_modules": ["Noetarium.Social.BioConstraintClosure"], "engine": "bio_constraint_closure", "deps": ["P02", "P06"]},
        {"paper": "P08", "cluster": "Cluster IV", "lean_ns": "Category.RevisionRights", "defining_modules": ["Noetarium.Category.RevisionRights"], "engine": "revision_rights", "deps": ["P06"]},
        {"paper": "P09", "cluster": "Cluster IV", "lean_ns": "Field.DualEvolutionaryVerification", "defining_modules": ["Noetarium.Field.DualEvolutionaryVerification"], "engine": "dual_evolutionary_verification", "deps": ["P01", "P06", "P07"]},
        {"paper": "P10", "cluster": "Cluster IV", "lean_ns": "Category.RepairElegance", "defining_modules": ["Noetarium.Category.RepairElegance"], "engine": "repair_elegance", "deps": ["P08"]},
        {"paper": "P11", "cluster": "Cluster IV", "lean_ns": "Field.ConstraintStress", "defining_modules": ["Noetarium.Field.ConstraintStress"], "engine": "constraint_stress", "deps": ["P03", "P10"]},
        {"paper": "P12", "cluster": "Cluster IV", "lean_ns": "Social.CoemergentEvaluation", "defining_modules": ["Noetarium.Social.CoemergentEvaluation"], "engine": "coemergent_evaluation", "deps": ["P05", "P09"]},
        {"paper": "P13", "cluster": "Cluster IV", "lean_ns": "Social.HumanistGovernance", "defining_modules": ["Noetarium.Social.HumanistGovernance"], "engine": "humanist_governance", "deps": ["P08", "P12"]},
        {"paper": "P14", "cluster": "Cluster V", "lean_ns": "Semantics.DyingProofDetection", "defining_modules": ["Noetarium.Semantics.DyingProofDetection"], "engine": "dying_proof_detection", "deps": ["P05", "P06"]},
        {"paper": "P15", "cluster": "Cluster V", "lean_ns": "Category.ProcessMining", "defining_modules": ["Noetarium.Category.ProcessMining"], "engine": "process_mining", "deps": ["P06", "P14"]},
        {"paper": "P16", "cluster": "Cluster V", "lean_ns": "Logic.FixationEscape", "defining_modules": ["Noetarium.Logic.FixationEscape"], "engine": "fixation_escape", "deps": ["P14", "P15"]},
        {"paper": "P17", "cluster": "Cluster V", "lean_ns": "Semantics.SearchOpenLanguage", "defining_modules": ["Noetarium.Semantics.SearchOpenLanguage"], "engine": "search_open_language", "deps": ["P06", "P15", "P16"]},
        {"paper": "P18", "cluster": "Cluster V", "lean_ns": "Social.LegalInterpretationFibers", "defining_modules": ["Noetarium.Social.LegalInterpretationFibers"], "engine": "legal_interpretation_fibers", "deps": ["P08", "P13"]},
        {"paper": "P25", "cluster": "Cluster V", "lean_ns": "Category.ProofGenerativity", "defining_modules": ["Noetarium.Category.ProofGenerativity"], "engine": "proof_generativity", "deps": ["P06", "P08", "P10"]},
        {"paper": "P19", "cluster": "Cluster VI", "lean_ns": "Semantics.OpenFormalismsSynthesis", "defining_modules": ["Noetarium.Semantics.OpenFormalismsSynthesis"], "engine": "open_formalisms_rosetta", "deps": ["P01", "P02", "P03", "P04", "P05", "P06", "P07", "P08", "P09", "P10", "P11", "P12", "P13", "P14", "P15", "P16", "P17", "P18", "P20", "P21", "P23", "P24", "P25"]},
        {"paper": "P20", "cluster": "Cluster VII", "lean_ns": "Category.MorphogeneticCultivation", "defining_modules": ["Noetarium.Category.MorphogeneticCultivation"], "engine": "morphogenetic_cultivation", "deps": ["P07", "P10", "P23"]},
        {"paper": "P21", "cluster": "Cluster VII", "lean_ns": "Field.MorphogeneticEA", "defining_modules": ["Noetarium.Field.MorphogeneticEA"], "engine": "morphogenetic_ea", "deps": ["P09", "P20"]},
        {"paper": "P22", "cluster": "Cluster VIII", "lean_ns": "Social", "defining_modules": ["Noetarium.Social.EcosystemBowTie", "Noetarium.Social.SocialFact"], "engine": None, "deps": ["P01", "P02", "P05", "P06", "P12", "P13", "P19", "P20", "P23"]},
    ]

    program_modules: set[str] = set()
    for w in works:
        mods = w["defining_modules"]
        program_modules.update(mods)
        w["lean_f2_theorems"] = sum(int(per_mod_kernel[m]["total_audited"]) for m in mods)
        w["lean_theorem_count"] = sum(int(per_mod_kernel[m]["theorem_count"]) for m in mods)
        w["lean_def_count"] = sum(int(per_mod_kernel[m]["def_count"]) for m in mods)
        w["zero_axiom_count"] = sum(int(per_mod_kernel[m]["zero_axiom"]) for m in mods)
        w["standard_axiom_count"] = sum(int(per_mod_kernel[m]["standard_axiom"]) for m in mods)
        w["has_python_engine"] = w["engine"] is not None

    prior_core_modules = sorted(
        m for m in per_mod_kernel if m.startswith("Noetarium.") and m not in program_modules
    )
    case_study_modules = sorted(m for m in per_mod_kernel if m.startswith("CaseStudies."))

    cluster_order = [
        "Cluster I",
        "Cluster II",
        "Cluster III",
        "Cluster IV",
        "Cluster V",
        "Cluster VI",
        "Cluster VII",
        "Cluster VIII",
    ]
    clusters_summary = []
    for cl in cluster_order:
        c_works = [w for w in works if w["cluster"] == cl]
        clusters_summary.append(
            {
                "cluster": cl,
                "papers": [w["paper"] for w in c_works],
                "paper_count": len(c_works),
                "lean_f2_theorems": sum(w["lean_f2_theorems"] for w in c_works),
                "lean_theorem_count": sum(w["lean_theorem_count"] for w in c_works),
                "lean_def_count": sum(w["lean_def_count"] for w in c_works),
                "zero_axiom_count": sum(w["zero_axiom_count"] for w in c_works),
                "standard_axiom_count": sum(w["standard_axiom_count"] for w in c_works),
                "python_engines": sum(1 for w in c_works if w["has_python_engine"]),
                "incoming_deps": sum(len(w["deps"]) for w in c_works),
            }
        )

    program_total = sum(c["lean_f2_theorems"] for c in clusters_summary)
    program_zero_ax = sum(c["zero_axiom_count"] for c in clusters_summary)
    program_std_ax = sum(c["standard_axiom_count"] for c in clusters_summary)

    prior_core_total = sum(int(per_mod_kernel[m]["total_audited"]) for m in prior_core_modules)
    prior_core_theorems = sum(int(per_mod_kernel[m]["theorem_count"]) for m in prior_core_modules)
    prior_core_defs = sum(int(per_mod_kernel[m]["def_count"]) for m in prior_core_modules)
    prior_core_zero_ax = sum(int(per_mod_kernel[m]["zero_axiom"]) for m in prior_core_modules)
    prior_core_std_ax = sum(int(per_mod_kernel[m]["standard_axiom"]) for m in prior_core_modules)

    case_study_total = sum(int(per_mod_kernel[m]["total_audited"]) for m in case_study_modules)
    case_study_zero_ax = sum(int(per_mod_kernel[m]["zero_axiom"]) for m in case_study_modules)
    case_study_std_ax = sum(int(per_mod_kernel[m]["standard_axiom"]) for m in case_study_modules)

    total_audited_core = program_total + prior_core_total
    synth_rec = per_mod_kernel["Noetarium.Semantics.OpenFormalismsSynthesis"]

    return {
        "schema": "phase8-kernel-derived-lean-matrix-v1",
        "derived_from_lean_environment": True,
        "kernel_audit_source": kernel_audit_rel,
        "kernel_audit_sha256": kernel_audit_sha,
        "toolchain": kernel_audit["toolchain"],
        "total_works": len(works),
        "total_clusters": len(cluster_order),
        "project_modules_total": int(kernel_audit["totals"]["project_modules_total"]),
        "declaration_bearing_modules": len(per_mod_kernel),
        "import_root_modules": list(kernel_audit["totals"]["import_root_modules"]),
        "workspace_audit_all_total_declarations": len(audit_names),
        "workspace_external_sibling_modules": external_sibling_mods,
        "workspace_external_sibling_declarations": external_sibling_total,
        "program_f2_theorems": program_total,
        "program_zero_axiom_count": program_zero_ax,
        "program_standard_axiom_count": program_std_ax,
        "prior_core_theorems": prior_core_total,
        "prior_core_lean_theorem_count": prior_core_theorems,
        "prior_core_lean_def_count": prior_core_defs,
        "prior_core_zero_axiom_count": prior_core_zero_ax,
        "prior_core_standard_axiom_count": prior_core_std_ax,
        "total_audited_core_theorems": total_audited_core,
        "case_study_theorems": case_study_total,
        "case_study_zero_axiom_count": case_study_zero_ax,
        "case_study_standard_axiom_count": case_study_std_ax,
        "total_verified_noetarium_theorems": total_audited,
        "lean_theorem_count": total_theorems,
        "lean_def_count": total_defs,
        "non_theorem_declarations": kernel_audit["totals"]["non_theorem_declarations"],
        "zero_axiom_count": total_zero_ax,
        "standard_axiom_count": total_std_ax,
        "sorry_count": total_sorry,
        "custom_axiom_count": total_custom_ax,
        "phase8_net_new_declarations": int(kernel_audit["totals"]["net_new_phase8_declarations"]),
        "registry_corrections_from_phase6": kernel_audit["registry_corrections_from_phase6"],
        "synthesis_module_theorems": int(synth_rec["total_audited"]),
        "synthesis_module_theorem_count": int(synth_rec["theorem_count"]),
        "synthesis_module_def_count": int(synth_rec["def_count"]),
        "synthesis_module_zero_axiom": int(synth_rec["zero_axiom"]),
        "synthesis_module_standard_axiom": int(synth_rec["standard_axiom"]),
        "per_module_kernel_counts": {k: per_mod_kernel[k] for k in sorted(per_mod_kernel)},
        "phase8_added_theorems": kernel_audit["phase8_added_theorems"],
        "phase7_added_theorems": kernel_audit["phase7_added_theorems"],
        "clusters": clusters_summary,
        "works": works,
    }


# =============================================================================
# 4. Illustrative Analytical Phase Surface: q x tau_2/tau_1 x Register O
# =============================================================================


def compute_horizon_vitality_governance_phase_map(
    q_grid: Sequence[float] | None = None,
    tau_ratio_grid: Sequence[float] | None = None,
) -> dict[str, Any]:
    """Compute an illustrative analytical phase surface coupling `q`, `tau_2 / tau_1`, and Register O.

    IMPORTANT EPISTEMIC SCOPE:
    `truth_attractor_grid` and `vitality_freshness_grid` evaluate exact dynamical formulas
    (`coemergent_evaluation.consensus_audit_map` and `claim_vitality.freshness_exp`).
    `standing_guarded_grid` (`0.96 + 0.04 * z`) and `standing_unguarded_grid`
    (`max(0.15, z * (1 - 0.55 / sqrt(tau_ratio)))`) are illustrative analytical envelopes
    explicitly documented in `analytical_formulas`, NOT empirical measurements.
    """
    q_vals = (
        np.array([k / 100.0 for k in range(37)], dtype=float)
        if q_grid is None
        else np.asarray(q_grid, dtype=float)
    )
    tau_vals = (
        np.array([2.0 ** (k / 4.0) for k in range(25)], dtype=float)
        if tau_ratio_grid is None
        else np.asarray(tau_ratio_grid, dtype=float)
    )

    qc_quad = float(coemergent_evaluation.critical_audit_threshold("quadratic"))
    qc_cubic = float(coemergent_evaluation.critical_audit_threshold("cubic"))

    truth_attractor = np.zeros((len(tau_vals), len(q_vals)))
    vitality_freshness = np.zeros((len(tau_vals), len(q_vals)))
    composite_viability = np.zeros((len(tau_vals), len(q_vals)))
    standing_guarded = np.zeros((len(tau_vals), len(q_vals)))
    standing_unguarded = np.zeros((len(tau_vals), len(q_vals)))

    for i, tau_ratio in enumerate(tau_vals):
        lam_drift = 0.8 / math.sqrt(float(tau_ratio))
        for j, q in enumerate(q_vals):
            z = 0.25
            for _ in range(120):
                z = float(coemergent_evaluation.consensus_audit_map(z, float(q), "quadratic"))
            truth_attractor[i, j] = z

            eff_freq = max(1e-4, float(q) * (1.0 + 0.5 * math.log2(float(tau_ratio))))
            fresh = float(claim_vitality.freshness_exp(lam_drift, eff_freq))
            vitality_freshness[i, j] = fresh

            standing_guarded[i, j] = 0.96 + 0.04 * z
            standing_unguarded[i, j] = max(
                0.15, z * (1.0 - 0.55 / math.sqrt(float(tau_ratio)))
            )
            composite_viability[i, j] = 0.45 * z + 0.35 * fresh + 0.20 * standing_guarded[i, j]

    return {
        "model_type": "illustrative_analytical_phase_surface",
        "is_empirical_measurement": False,
        "analytical_formulas": {
            "truth_attractor": "120-step iterate of quadratic consensus_audit_map from z0 = 0.25",
            "lambda_drift": "0.8 / sqrt(tau_ratio)",
            "eff_freq": "max(1e-4, q * (1 + 0.5 * log2(tau_ratio)))",
            "vitality_freshness": "freshness_exp(lambda_drift, eff_freq)",
            "standing_guarded": "0.96 + 0.04 * z (illustrative analytical envelope)",
            "standing_unguarded": "max(0.15, z * (1 - 0.55 / sqrt(tau_ratio))) (illustrative analytical envelope)",
            "composite_viability": "0.45 * z + 0.35 * fresh + 0.20 * standing_guarded",
        },
        "q_grid": [float(x) for x in q_vals],
        "tau_ratio_grid": [float(x) for x in tau_vals],
        "q_c_quadratic": qc_quad,
        "q_c_cubic": qc_cubic,
        "truth_attractor_grid": truth_attractor.tolist(),
        "vitality_freshness_grid": vitality_freshness.tolist(),
        "composite_viability_grid": composite_viability.tolist(),
        "standing_guarded_grid": standing_guarded.tolist(),
        "standing_unguarded_grid": standing_unguarded.tolist(),
        "below_qc_max_truth_from_z025": float(
            np.max(truth_attractor[:, q_vals < qc_quad - 0.01])
        ),
        "above_qc_min_truth_from_z025": float(
            np.min(truth_attractor[:, q_vals > qc_quad + 0.01])
        ),
        "min_guarded_standing": float(np.min(standing_guarded)),
        "min_unguarded_standing": float(np.min(standing_unguarded)),
    }


# =============================================================================
# 5. Full Deterministic Phase VII P19 Synthesis Orchestrator
# =============================================================================


def canonicalize_json_floats(obj: Any, ndigits: int = 12) -> Any:
    """Recursively canonicalize all floats to `ndigits` decimal places for cross-platform determinism.

    Asserts every float is finite (no `NaN`/`Inf`), normalizes `-0.0` to `0.0`,
    and preserves `bool`, `int`, `str`, `None`, dict key order, and exact rational strings.
    """
    if isinstance(obj, bool) or obj is None or isinstance(obj, (int, str)):
        return obj
    if isinstance(obj, (float, np.floating)):
        fval = float(obj)
        if not math.isfinite(fval):
            raise ValueError(f"Non-finite float encountered during canonicalization: {obj!r}")
        rounded = round(fval, ndigits)
        return 0.0 if rounded == 0.0 else rounded
    if isinstance(obj, np.integer):
        return int(obj)
    if isinstance(obj, dict):
        return {k: canonicalize_json_floats(v, ndigits=ndigits) for k, v in obj.items()}
    if isinstance(obj, (list, tuple)):
        return [canonicalize_json_floats(v, ndigits=ndigits) for v in obj]
    raise TypeError(f"Unsupported type in JSON payload: {type(obj).__name__}")


def run_full_p19_rosetta_synthesis(seed: int = 20261213) -> dict[str, Any]:
    """Execute the complete deterministic Phase VIII P19 synthesis suite (zero wall-clock fields)."""
    contract_audit = audit_all_wave1_to_6_engines()
    comparator = run_common_world_four_stage_comparator()
    chronology_audit = run_p19_disjunctive_support_and_chronology_audit()
    integrity_ledger = compute_phase6_cross_domain_integrity_ledger()
    program_matrix = compute_program_architecture_matrix()
    phase_map = compute_horizon_vitality_governance_phase_map()

    raw_payload = {
        "paper": "P19",
        "phase": "Phase VIII (Exact Kernel, Pre-Rounding Integrity, Action-Restricted Comparator & Chronology Seal)",
        "title": "Evolving Science Through Open Self-Evolving Languages: Verification, Co-Emergent Evaluation, and Humanist Formalism Evolution",
        "seed": seed,
        "float_canonicalization_ndigits": 12,
        "engine_contract_audit": contract_audit,
        "common_world_comparator": comparator,
        "disjunctive_support_and_chronology_audit": chronology_audit,
        "phase6_cross_domain_integrity_ledger": integrity_ledger,
        "program_architecture_matrix": program_matrix,
        "horizon_vitality_governance_phase": phase_map,
    }
    return canonicalize_json_floats(raw_payload, ndigits=12)
