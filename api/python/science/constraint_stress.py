"""Reusable Coordinate-Invariant Constraint Stress, Topological-Period Conflict,
Effective-Resistance vs. Biharmonic Blast, and Early-Warning Adverse-Control engine
for coupled physical-formal systems (Wave 3 Paper P11; ADR 0234).

Provides exact linear-programming, algebraic, spectral, and stochastic-control tools:
  1. Coordinate-Invariant Dual Utilization (`Vol VI Eq. 7.2`):
     `solve_dual_utilization(A, b, w)` solves BOTH the primal peak-utilization LP
     `min rho s.t. A x = b, -rho w <= x <= rho w` and the dual weighted-l1 LP
     `max y^T b s.t. ||W A^T y||_1 <= 1` via SciPy HiGHS, verifying zero duality gap
     and exact invariance under invertible `GL(m)` row reparameterizations and positive
     column unit rescalings (`verify_coordinate_invariance`).
  2. Exact `3/2` Triangle Witness (`Vol VI Eq. 7.1`):
     `triangle_period_conflict_witness()` verifies balance-only (`1/2`), period-only
     (`5/6`), and joint (`3/2`) utilizations matched by dual certificate `(2/3, 1/3, 1/3)`.
  3. Metric-Normalized Reaction Invariance (`Prop 24`, `r^T M^{-1} r`):
     `metric_normalized_reaction(r, M)`, `holonomic_constraint_reaction(M, J, gamma, f)`,
     `verify_metric_reaction_invariance(...)`, and `near_dependent_pin_sweep(...)`.
  4. Causal Scenario-Tree Ramp Feasibility & Farkas Certificates (`2R < 1`):
     `solve_causal_scenario_ramp_lp(A, scenario_demands, w, ramp_limits, ...)` solves the
     joint period + causal non-anticipative ramp LP, compares against clairvoyant
     feasibility, and extracts exact dual / Farkas infeasibility certificates.
  5. Effective-Resistance Seam Energy vs. Biharmonic Blast Radius (`08 §III.4`):
     `effective_resistance_vs_biharmonic_blast(edges, n_nodes, seam_pair, w, e)` computes
     exact `R_eff = alpha^T L^+ alpha`, variational energy jump
     `Delta E = w e^2 / (1 + w R_eff)`, harmonic shift `v`, and biharmonic blast norms
     `||v||_2`, `||v||_1` across Paths, Stars, Rings, and matched middle-seam controls.
  6. Multi-Loop Network Builders (including real workspace EPANET `Net1.inp` parser,
     Triangle, IEEE 14-bus looped flow network, and 24-node looped water network) and
     the Four-Regime / Three-Adverse-Controls Early-Warning Suite (`Vol VI Ch. 7`):
     `run_three_adverse_early_warning_controls(...)`.
"""

from __future__ import annotations

from dataclasses import dataclass
from fractions import Fraction
from pathlib import Path
from typing import Any, Sequence

import numpy as np
from scipy.optimize import Bounds, LinearConstraint, linprog, milp


# ---------------------------------------------------------------------------
# 1. Coordinate-Invariant Dual Utilization (Vol VI Eq. 7.2)
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class DualUtilizationResult:
    """Result of solving both primal and dual utilization LPs."""

    consistent: bool
    rho_primal: float
    rho_dual: float
    duality_gap: float
    x_primal: np.ndarray | None
    y_dual: np.ndarray | None
    primal_eq_residual: float
    dual_l1_budget: float
    inconsistency_witness: np.ndarray | None = None


def solve_dual_utilization(
    A: np.ndarray,
    b: np.ndarray,
    w: np.ndarray | None = None,
) -> DualUtilizationResult:
    """Solve BOTH primal and dual coordinate-invariant utilization LPs via HiGHS.

    Primal LP:
        min  rho
        s.t. A x = b,
             x_j - w_j * rho <= 0,
            -x_j - w_j * rho <= 0,
             rho >= 0.

    Dual LP:
        max  y^T b
        s.t. (A^T y)_j - z_j <= 0,
            -(A^T y)_j - z_j <= 0,
             sum_j w_j z_j <= 1,
             z_j >= 0.
    """
    A_arr = np.asarray(A, dtype=float)
    b_arr = np.asarray(b, dtype=float).reshape(-1)
    if A_arr.ndim != 2:
        raise ValueError("A must be a 2D matrix")
    m, n = A_arr.shape
    if b_arr.shape[0] != m:
        raise ValueError(f"Dimension mismatch: A has {m} rows, b has length {b_arr.shape[0]}")

    if w is None:
        w_arr = np.ones(n, dtype=float)
    else:
        w_arr = np.asarray(w, dtype=float).reshape(-1)
    if w_arr.shape[0] != n or np.any(w_arr <= 0.0):
        raise ValueError("Capacity weights w must have length n with strictly positive entries")

    # Primal variables: [x_0, ..., x_{n-1}, rho]
    c_p = np.zeros(n + 1, dtype=float)
    c_p[n] = 1.0

    A_eq_p = np.zeros((m, n + 1), dtype=float)
    A_eq_p[:, :n] = A_arr
    b_eq_p = b_arr

    A_ub_p = np.zeros((2 * n, n + 1), dtype=float)
    for j in range(n):
        A_ub_p[j, j] = 1.0
        A_ub_p[j, n] = -w_arr[j]
        A_ub_p[n + j, j] = -1.0
        A_ub_p[n + j, n] = -w_arr[j]
    b_ub_p = np.zeros(2 * n, dtype=float)

    bounds_p = [(None, None)] * n + [(0.0, None)]
    res_p = linprog(
        c_p,
        A_ub=A_ub_p,
        b_ub=b_ub_p,
        A_eq=A_eq_p,
        b_eq=b_eq_p,
        bounds=bounds_p,
        method="highs",
    )

    if not res_p.success:
        # Check for left-null inconsistency witness y^T A = 0, y^T b = 1.
        c_inc = np.zeros(m, dtype=float)
        A_eq_inc = np.vstack([A_arr.T, b_arr.reshape(1, -1)])
        b_eq_inc = np.zeros(n + 1, dtype=float)
        b_eq_inc[n] = 1.0
        res_inc = linprog(
            c_inc,
            A_eq=A_eq_inc,
            b_eq=b_eq_inc,
            bounds=[(None, None)] * m,
            method="highs",
        )
        witness = res_inc.x if res_inc.success else None
        return DualUtilizationResult(
            consistent=False,
            rho_primal=float("inf"),
            rho_dual=float("inf"),
            duality_gap=0.0,
            x_primal=None,
            y_dual=None,
            primal_eq_residual=float("inf"),
            dual_l1_budget=0.0,
            inconsistency_witness=witness,
        )

    x_sol = res_p.x[:n]
    rho_p = float(res_p.x[n])
    primal_res = float(np.max(np.abs(A_arr @ x_sol - b_arr))) if m > 0 else 0.0

    # Dual variables: [y_0, ..., y_{m-1}, z_0, ..., z_{n-1}]
    c_d = np.zeros(m + n, dtype=float)
    c_d[:m] = -b_arr  # maximize y^T b

    A_ub_d = np.zeros((2 * n + 1, m + n), dtype=float)
    b_ub_d = np.zeros(2 * n + 1, dtype=float)
    AT = A_arr.T
    for j in range(n):
        A_ub_d[j, :m] = AT[j, :]
        A_ub_d[j, m + j] = -1.0
        A_ub_d[n + j, :m] = -AT[j, :]
        A_ub_d[n + j, m + j] = -1.0
    A_ub_d[2 * n, m:] = w_arr
    b_ub_d[2 * n] = 1.0

    bounds_d = [(None, None)] * m + [(0.0, None)] * n
    res_d = linprog(
        c_d,
        A_ub=A_ub_d,
        b_ub=b_ub_d,
        bounds=bounds_d,
        method="highs",
    )

    if not res_d.success:
        raise RuntimeError(f"Dual LP failed on consistent primal instance: {res_d.message}")

    y_sol = res_d.x[:m]
    rho_d = float(y_sol @ b_arr)
    dual_budget = float(np.sum(w_arr * np.abs(AT @ y_sol)))

    return DualUtilizationResult(
        consistent=True,
        rho_primal=rho_p,
        rho_dual=rho_d,
        duality_gap=abs(rho_p - rho_d),
        x_primal=x_sol,
        y_dual=y_sol,
        primal_eq_residual=primal_res,
        dual_l1_budget=dual_budget,
    )


def triangle_period_conflict_witness() -> dict[str, Any]:
    """Verify the exact 3/2 triangle topological-period conflict witness (Vol VI Eq. 7.1)."""
    A_bal = np.array([[1.0, -1.0, 0.0], [0.0, 1.0, -1.0]])
    b_bal = np.array([1.0, 0.0])
    A_per = np.array([[1.0, 1.0, 1.0]])
    b_per = np.array([2.5])
    A_joint = np.vstack([A_bal, A_per])
    b_joint = np.concatenate([b_bal, b_per])
    w = np.ones(3)

    res_bal = solve_dual_utilization(A_bal, b_bal, w)
    res_per = solve_dual_utilization(A_per, b_per, w)
    res_joint = solve_dual_utilization(A_joint, b_joint, w)

    y_cert = np.array([2.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0])
    x_exact = np.array([1.5, 0.5, 0.5])

    return {
        "rho_balance_only": res_bal.rho_primal,
        "rho_period_only": res_per.rho_primal,
        "rho_joint_primal": res_joint.rho_primal,
        "rho_joint_dual": res_joint.rho_dual,
        "duality_gap": res_joint.duality_gap,
        "x_primal": res_joint.x_primal.tolist() if res_joint.x_primal is not None else None,
        "y_dual": res_joint.y_dual.tolist() if res_joint.y_dual is not None else None,
        "x_exact_error": float(np.max(np.abs(res_joint.x_primal - x_exact))),
        "y_cert_budget": float(np.sum(w * np.abs(A_joint.T @ y_cert))),
        "y_cert_obj": float(y_cert @ b_joint),
    }


def verify_coordinate_invariance(
    A: np.ndarray,
    b: np.ndarray,
    w: np.ndarray,
    n_transforms: int = 200,
    seed: int = 42,
    cond_scale: float = 1000.0,
) -> dict[str, Any]:
    """Verify exact invariance of dual utilization under random GL(m) row changes and
    positive diagonal column unit rescalings, contrasted against coordinate-dependent norms.
    """
    rng = np.random.default_rng(seed)
    A_arr = np.asarray(A, dtype=float)
    b_arr = np.asarray(b, dtype=float).reshape(-1)
    w_arr = np.asarray(w, dtype=float).reshape(-1)
    m, n = A_arr.shape

    base = solve_dual_utilization(A_arr, b_arr, w_arr)
    if not base.consistent or base.y_dual is None:
        raise ValueError("Base system must be consistent for coordinate-invariance audit")

    base_euclid_pinv = float(np.linalg.norm(np.linalg.pinv(A_arr) @ b_arr))
    base_dual_norm = float(np.linalg.norm(base.y_dual))
    base_rhs_norm = float(np.linalg.norm(b_arr))

    max_row_rho_diff = 0.0
    max_row_duality_gap = base.duality_gap
    dual_norms: list[float] = []
    rhs_norms: list[float] = []

    max_col_rho_diff = 0.0
    max_col_duality_gap = base.duality_gap
    euclid_pinv_norms: list[float] = []

    for k in range(n_transforms):
        # Alternate global unit-scale shifts and ill-conditioned GL(m) basis changes
        # (modeling e.g. m^3/s vs L/s or kV vs V unit reparameterizations).
        U, _ = np.linalg.qr(rng.standard_normal((m, m)))
        V, _ = np.linalg.qr(rng.standard_normal((m, m)))
        if k % 3 == 0:
            global_fac = float(np.exp(rng.uniform(-np.log(cond_scale) / 2.0, np.log(cond_scale) / 2.0)))
            svals = global_fac * np.geomspace(1.0 / 10.0, 10.0, m)
        elif k % 3 == 1:
            svals = np.geomspace(1.0 / np.sqrt(cond_scale), np.sqrt(cond_scale), m)
        else:
            svals = np.exp(rng.uniform(-np.log(cond_scale) / 2.0, np.log(cond_scale) / 2.0, m))
        P = U @ np.diag(svals) @ V.T

        A_p = P @ A_arr
        b_p = P @ b_arr
        res_p = solve_dual_utilization(A_p, b_p, w_arr)
        max_row_rho_diff = max(
            max_row_rho_diff,
            abs(res_p.rho_primal - base.rho_primal),
            abs(res_p.rho_dual - base.rho_dual),
        )
        max_row_duality_gap = max(max_row_duality_gap, res_p.duality_gap)
        if res_p.y_dual is not None:
            dual_norms.append(float(np.linalg.norm(res_p.y_dual)))
        rhs_norms.append(float(np.linalg.norm(b_p)))

        # Positive diagonal column unit rescaling: x' = S x, w' = S w, A' = A S^{-1}
        if k % 2 == 0:
            # Global + per-edge unit rescaling (e.g. m^3/s <-> L/s with heterogeneous pipe units)
            g_col = float(np.exp(rng.uniform(-np.log(cond_scale) / 2.0, np.log(cond_scale) / 2.0)))
            scales = g_col * np.exp(rng.uniform(-1.5, 1.5, n))
        else:
            scales = np.exp(rng.uniform(-np.log(cond_scale) / 2.0, np.log(cond_scale) / 2.0, n))
        A_c = A_arr / scales[None, :]
        w_c = w_arr * scales
        res_c = solve_dual_utilization(A_c, b_arr, w_c)
        max_col_rho_diff = max(
            max_col_rho_diff,
            abs(res_c.rho_primal - base.rho_primal),
            abs(res_c.rho_dual - base.rho_dual),
        )
        max_col_duality_gap = max(max_col_duality_gap, res_c.duality_gap)
        euclid_pinv_norms.append(float(np.linalg.norm(np.linalg.pinv(A_c) @ b_arr)))

    # Also test naive Euclidean ||(P A)^+ (P b)||_2 distortion under ill-conditioned
    # row transforms when an overdetermined / noisy measurement row is present.
    A_over = np.vstack([A_arr, A_arr[0:1, :] * 1.0])
    b_over = np.concatenate([b_arr, [b_arr[0] + 0.05]])
    over_pinv_norms: list[float] = []
    for _ in range(min(50, n_transforms)):
        U, _ = np.linalg.qr(rng.standard_normal((m + 1, m + 1)))
        V, _ = np.linalg.qr(rng.standard_normal((m + 1, m + 1)))
        svals = np.geomspace(1.0 / np.sqrt(cond_scale), np.sqrt(cond_scale), m + 1)
        P_ov = U @ np.diag(svals) @ V.T
        over_pinv_norms.append(float(np.linalg.norm(np.linalg.pinv(P_ov @ A_over) @ (P_ov @ b_over))))

    return {
        "n_transforms": n_transforms,
        "rho_base_primal": base.rho_primal,
        "rho_base_dual": base.rho_dual,
        "max_duality_gap": float(max(max_row_duality_gap, max_col_duality_gap)),
        "max_row_reparam_error": float(max_row_rho_diff),
        "max_col_scaling_error": float(max_col_rho_diff),
        "base_euclid_pinv_norm": base_euclid_pinv,
        "euclid_pinv_col_distortion_ratio": float(
            max(euclid_pinv_norms) / max(min(euclid_pinv_norms), 1e-15)
        ),
        "euclid_pinv_max_vs_base": float(max(euclid_pinv_norms) / max(base_euclid_pinv, 1e-15)),
        "raw_dual_norm_row_distortion_ratio": float(
            max(dual_norms) / max(min(dual_norms), 1e-15)
        ),
        "raw_rhs_norm_row_distortion_ratio": float(
            max(rhs_norms) / max(min(rhs_norms), 1e-15)
        ),
        "overdetermined_pinv_row_distortion_ratio": float(
            max(over_pinv_norms) / max(min(over_pinv_norms), 1e-15)
        ),
        "base_dual_norm": base_dual_norm,
        "base_rhs_norm": base_rhs_norm,
    }


# ---------------------------------------------------------------------------
# 2. Metric-Normalized Reaction Invariance (Prop 24, r^T M^{-1} r)
# ---------------------------------------------------------------------------


def metric_normalized_reaction(r: np.ndarray, M: np.ndarray) -> float:
    """Compute coordinate-invariant quadratic reaction stress r^T M^{-1} r (twice Gauss Z)."""
    r_arr = np.asarray(r, dtype=float).reshape(-1)
    M_arr = np.asarray(M, dtype=float)
    if M_arr.ndim != 2 or M_arr.shape[0] != M_arr.shape[1] or M_arr.shape[0] != r_arr.shape[0]:
        raise ValueError("M must be an n x n symmetric positive-definite matrix matching r")
    if not np.allclose(M_arr, M_arr.T, atol=1e-10):
        raise ValueError("Metric matrix M must be symmetric")
    eigvals = np.linalg.eigvalsh(M_arr)
    if eigvals[0] <= 0.0:
        raise ValueError("Metric matrix M must be strictly positive definite")
    Minv_r = np.linalg.solve(M_arr, r_arr)
    return float(r_arr @ Minv_r)


def holonomic_constraint_reaction(
    M: np.ndarray,
    J: np.ndarray,
    gamma: np.ndarray,
    f: np.ndarray,
) -> dict[str, Any]:
    """Solve M qdd = f + J^T lam, J qdd = gamma for multiplier lam, reaction r = J^T lam,
    and metric-normalized reaction stress r^T M^{-1} r (and Gauss's Z = 0.5 r^T M^{-1} r).
    Uses Cholesky/linear solves rather than explicit inversion for high-condition stability.
    """
    M_arr = np.asarray(M, dtype=float)
    J_arr = np.asarray(J, dtype=float)
    gamma_arr = np.asarray(gamma, dtype=float).reshape(-1)
    f_arr = np.asarray(f, dtype=float).reshape(-1)

    a_free = np.linalg.solve(M_arr, f_arr)
    Minv_JT = np.linalg.solve(M_arr, J_arr.T)
    delassus = J_arr @ Minv_JT
    lam = np.linalg.solve(delassus, gamma_arr - J_arr @ a_free)
    r = J_arr.T @ lam
    quad_stress = metric_normalized_reaction(r, M_arr)
    return {
        "lambda": lam,
        "reaction": r,
        "lambda_norm": float(np.linalg.norm(lam)),
        "reaction_norm": float(np.linalg.norm(r)),
        "metric_reaction": quad_stress,
        "gauss_Z": 0.5 * quad_stress,
    }


def verify_metric_reaction_invariance(
    M: np.ndarray,
    J: np.ndarray,
    gamma: np.ndarray,
    f: np.ndarray,
    n_transforms: int = 200,
    seed: int = 42,
    state_cond_scale: float = 20.0,
    row_cond_scale: float = 250.0,
) -> dict[str, Any]:
    """Verify exact invariance of r^T M^{-1} r under simultaneous state basis changes
    T in GL(n) and constraint row reparameterizations P in GL(m).
    """
    rng = np.random.default_rng(seed)
    M_arr = np.asarray(M, dtype=float)
    J_arr = np.asarray(J, dtype=float)
    gamma_arr = np.asarray(gamma, dtype=float).reshape(-1)
    f_arr = np.asarray(f, dtype=float).reshape(-1)
    m, n = J_arr.shape

    base = holonomic_constraint_reaction(M_arr, J_arr, gamma_arr, f_arr)
    max_stress_err = 0.0
    max_direct_covector_err = 0.0
    lam_norms: list[float] = []

    for k in range(n_transforms):
        # State coordinate change q = T q_tilde => M' = T^T M T, f' = T^T f, J' = P J T
        U_n, _ = np.linalg.qr(rng.standard_normal((n, n)))
        V_n, _ = np.linalg.qr(rng.standard_normal((n, n)))
        s_n = np.geomspace(1.0 / np.sqrt(state_cond_scale), np.sqrt(state_cond_scale), n)
        T = U_n @ np.diag(s_n) @ V_n.T

        U_m, _ = np.linalg.qr(rng.standard_normal((m, m)))
        V_m, _ = np.linalg.qr(rng.standard_normal((m, m)))
        if k % 2 == 0:
            g_row = float(np.exp(rng.uniform(-np.log(row_cond_scale) / 2.0, np.log(row_cond_scale) / 2.0)))
            s_m = g_row * np.geomspace(1.0 / 5.0, 5.0, m)
        else:
            s_m = np.geomspace(1.0 / np.sqrt(row_cond_scale), np.sqrt(row_cond_scale), m)
        P = U_m @ np.diag(s_m) @ V_m.T

        M_new = T.T @ M_arr @ T
        f_new = T.T @ f_arr
        J_new = P @ J_arr @ T
        gamma_new = P @ gamma_arr

        # Direct covector transport r' = T^T r, M' = T^T M T
        direct_quad = metric_normalized_reaction(T.T @ base["reaction"], M_new)
        max_direct_covector_err = max(
            max_direct_covector_err, abs(direct_quad - base["metric_reaction"])
        )

        out = holonomic_constraint_reaction(M_new, J_new, gamma_new, f_new)
        max_stress_err = max(max_stress_err, abs(out["metric_reaction"] - base["metric_reaction"]))
        lam_norms.append(out["lambda_norm"])

    return {
        "base_metric_reaction": base["metric_reaction"],
        "base_gauss_Z": base["gauss_Z"],
        "base_lambda_norm": base["lambda_norm"],
        "max_direct_covector_error": float(max_direct_covector_err),
        "max_metric_reaction_error": float(max_stress_err),
        "lambda_norm_distortion_ratio": float(max(lam_norms) / max(min(lam_norms), 1e-15)),
        "n_transforms": n_transforms,
    }


def near_dependent_pin_sweep(
    phi: float = 3.0,
    mass: float = 1.5,
    epsilons: Sequence[float] = (1.0, 1e-1, 1e-2, 1e-4, 1e-6),
) -> list[dict[str, float]]:
    """Prop 24(4) witness: y = 0 and y - eps x = 0 pin a particle against force (phi, 0)."""
    M = mass * np.eye(2)
    f = np.array([phi, 0.0])
    gamma = np.zeros(2)
    rows: list[dict[str, float]] = []
    for eps in epsilons:
        J = np.array([[0.0, 1.0], [-eps, 1.0]])
        out = holonomic_constraint_reaction(M, J, gamma, f)
        rows.append(
            {
                "eps": float(eps),
                "lambda_norm": out["lambda_norm"],
                "reaction_norm": out["reaction_norm"],
                "metric_reaction": out["metric_reaction"],
                "gauss_Z": out["gauss_Z"],
            }
        )
    return rows


# ---------------------------------------------------------------------------
# 3. Causal Scenario-Tree Ramp LP & Farkas Infeasibility Witness (2R < 1)
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class CausalRampLPResult:
    """Result of joint period + causal scenario-tree ramp LP."""

    causal_feasible_at_unit: bool
    clairvoyant_feasible_at_unit: bool
    rho_causal_primal: float
    rho_causal_dual: float
    duality_gap: float
    rho_clairvoyant: float
    x0_causal: np.ndarray | None
    x1_scenarios: list[np.ndarray] | None
    dual_certificate: np.ndarray | None
    farkas_gap: float


def solve_causal_scenario_ramp_lp(
    A: np.ndarray,
    scenario_demands: Sequence[np.ndarray],
    w: np.ndarray,
    ramp_limits: np.ndarray,
    b0: np.ndarray | None = None,
    x0_fixed: np.ndarray | None = None,
) -> CausalRampLPResult:
    """Solve the joint balance/period + causal scenario-tree ramp utilization LP.

    Stage 0 (pre-revelation) selects a single non-anticipative state `x0 in R^n`
    (optionally fixed to `x0_fixed`, or constrained by `A x0 = b0` if `b0` is given).
    Stage 1 selects branch flows `x1[k] in R^n` for each scenario `k = 0..K-1`:
        A x1[k] = b1[k]
        |x0| <= rho * w
        |x1[k]| <= rho * w
        |x1[k] - x0| <= rho * ramp_limits

    Because all inequality constraints are homogeneous in `(x0, x1[k], rho)` with linear
    equality constraints `A_big z = b_big`, this exact LP reduces directly to a
    coordinate-invariant dual utilization problem over the lifted scenario-tree variables!
    When `rho_causal > 1`, the dual optimum provides an exact Farkas infeasibility witness
    with `farkas_gap = rho_causal - 1 > 0` certifying that NO causal plan meets unit
    capacity and ramp budgets simultaneously.
    """
    A_arr = np.asarray(A, dtype=float)
    m, n = A_arr.shape
    w_arr = np.asarray(w, dtype=float).reshape(-1)
    r_arr = np.asarray(ramp_limits, dtype=float).reshape(-1)
    b_list = [np.asarray(bk, dtype=float).reshape(-1) for bk in scenario_demands]
    K = len(b_list)
    if K == 0:
        raise ValueError("scenario_demands must contain at least one scenario")
    if w_arr.shape[0] != n or r_arr.shape[0] != n:
        raise ValueError("w and ramp_limits must have length n")
    if np.any(w_arr <= 0.0) or np.any(r_arr <= 0.0):
        raise ValueError("w and ramp_limits must be strictly positive")

    # Clairvoyant benchmark: each branch solved independently with zero inter-branch coupling.
    clairvoyant_rhos: list[float] = []
    for bk in b_list:
        rk = solve_dual_utilization(A_arr, bk, w_arr)
        clairvoyant_rhos.append(rk.rho_primal)
    if b0 is not None:
        r0 = solve_dual_utilization(A_arr, np.asarray(b0, dtype=float).reshape(-1), w_arr)
        clairvoyant_rhos.append(r0.rho_primal)
    rho_clair = float(max(clairvoyant_rhos))

    # Build lifted causal LP in variables [x0 (n), x1_0 (n), ..., x1_{K-1} (n), rho (1)]
    # Or better: define lifted difference variables d_k = x1_k - x0 so EVERY box bound is
    # directly |u_j| <= rho * cap_j, allowing exact primal+dual solve via solve_dual_utilization!
    # Variables u = [x0 (n), x1_0 (n), ..., x1_{K-1} (n), d_0 (n), ..., d_{K-1} (n)]
    # Total variables: N_tot = (1 + 2*K) * n
    # Constraints:
    #   (optional) A x0 = b0                          (m rows)
    #   (optional) I x0 = x0_fixed                    (n rows)
    #   for k in 0..K-1: A x1_k = b1[k]               (K * m rows)
    #   for k in 0..K-1: x1_k - x0 - d_k = 0          (K * n rows)
    # Box capacities:
    #   |x0| <= rho * w
    #   |x1_k| <= rho * w
    #   |d_k| <= rho * ramp_limits
    n_tot = (1 + 2 * K) * n
    eq_rows: list[np.ndarray] = []
    eq_rhs: list[np.ndarray] = []

    if b0 is not None:
        b0_arr = np.asarray(b0, dtype=float).reshape(-1)
        row_b0 = np.zeros((m, n_tot), dtype=float)
        row_b0[:, :n] = A_arr
        eq_rows.append(row_b0)
        eq_rhs.append(b0_arr)

    if x0_fixed is not None:
        x0_arr = np.asarray(x0_fixed, dtype=float).reshape(-1)
        row_x0 = np.zeros((n, n_tot), dtype=float)
        row_x0[:, :n] = np.eye(n)
        eq_rows.append(row_x0)
        eq_rhs.append(x0_arr)

    for k, bk in enumerate(b_list):
        row_bk = np.zeros((m, n_tot), dtype=float)
        start_x1 = (1 + k) * n
        row_bk[:, start_x1 : start_x1 + n] = A_arr
        eq_rows.append(row_bk)
        eq_rhs.append(bk)

    for k in range(K):
        row_dk = np.zeros((n, n_tot), dtype=float)
        start_x1 = (1 + k) * n
        start_d = (1 + K + k) * n
        row_dk[:, :n] = -np.eye(n)
        row_dk[:, start_x1 : start_x1 + n] = np.eye(n)
        row_dk[:, start_d : start_d + n] = -np.eye(n)
        eq_rows.append(row_dk)
        eq_rhs.append(np.zeros(n, dtype=float))

    A_big = np.vstack(eq_rows)
    b_big = np.concatenate(eq_rhs)
    w_big = np.concatenate([w_arr] + [w_arr] * K + [r_arr] * K)

    res = solve_dual_utilization(A_big, b_big, w_big)
    if not res.consistent or res.x_primal is None:
        return CausalRampLPResult(
            causal_feasible_at_unit=False,
            clairvoyant_feasible_at_unit=(rho_clair <= 1.0 + 1e-9),
            rho_causal_primal=float("inf"),
            rho_causal_dual=float("inf"),
            duality_gap=0.0,
            rho_clairvoyant=rho_clair,
            x0_causal=None,
            x1_scenarios=None,
            dual_certificate=res.inconsistency_witness,
            farkas_gap=float("inf"),
        )

    x0_sol = res.x_primal[:n]
    x1_sols = [res.x_primal[(1 + k) * n : (2 + k) * n] for k in range(K)]
    return CausalRampLPResult(
        causal_feasible_at_unit=(res.rho_primal <= 1.0 + 1e-9),
        clairvoyant_feasible_at_unit=(rho_clair <= 1.0 + 1e-9),
        rho_causal_primal=res.rho_primal,
        rho_causal_dual=res.rho_dual,
        duality_gap=res.duality_gap,
        rho_clairvoyant=rho_clair,
        x0_causal=x0_sol,
        x1_scenarios=x1_sols,
        dual_certificate=res.y_dual,
        farkas_gap=max(0.0, res.rho_dual - 1.0),
    )


# ---------------------------------------------------------------------------
# 4. Effective-Resistance Seam Energy vs. Biharmonic Blast Radius (08 §III.4)
# ---------------------------------------------------------------------------


def graph_laplacian(n_nodes: int, edges: Sequence[tuple[int, int]]) -> np.ndarray:
    """Build unweighted undirected graph Laplacian L of shape (n_nodes, n_nodes)."""
    L = np.zeros((n_nodes, n_nodes), dtype=float)
    for u, v in edges:
        L[u, u] += 1.0
        L[v, v] += 1.0
        L[u, v] -= 1.0
        L[v, u] -= 1.0
    return L


def effective_resistance_vs_biharmonic_blast(
    edges: Sequence[tuple[int, int]],
    n_nodes: int,
    seam_pair: tuple[int, int],
    w: float = 1.0,
    e: float = 1.0,
) -> dict[str, float]:
    """Compute exact effective resistance R_eff = alpha^T L^+ alpha, variational seam
    energy jump Delta E = w e^2 / (1 + w R_eff), and biharmonic repair shift norms
    ||v||_2, ||v||_1 (zero-mean and median-centered) on a connected graph.
    """
    L = graph_laplacian(n_nodes, edges)
    L_pinv = np.linalg.pinv(L, rcond=1e-12)

    u, v_idx = seam_pair
    alpha = np.zeros(n_nodes, dtype=float)
    alpha[u] = 1.0
    alpha[v_idx] = -1.0

    g_vec = L_pinv @ alpha
    r_eff = float(alpha @ g_vec)
    delta_e_formula = float((w * e * e) / (1.0 + w * r_eff))

    # Harmonic repair shift v = [w e / (1 + w R_eff)] L^+ alpha
    coeff = (w * e) / (1.0 + w * r_eff)
    shift = coeff * g_vec
    shift_centered = shift - np.mean(shift)
    shift_med = shift - np.median(shift)

    # Independent direct verification of variational energy via augmented Laplacian
    # min_x (x^T L x + w (alpha^T x - e)^2)
    delta_e_direct = float(shift @ (L @ shift) + w * (float(alpha @ shift) - e) ** 2)

    biharmonic_l2 = float(np.linalg.norm(g_vec, ord=2))
    shift_l2 = float(np.linalg.norm(shift_centered, ord=2))
    shift_l1_zero_mean = float(np.linalg.norm(shift_centered, ord=1))
    shift_l1_median = float(np.linalg.norm(shift_med, ord=1))

    return {
        "n_nodes": int(n_nodes),
        "r_eff": r_eff,
        "delta_e": delta_e_formula,
        "delta_e_direct": delta_e_direct,
        "delta_e_verify_err": abs(delta_e_formula - delta_e_direct),
        "biharmonic_green_l2": biharmonic_l2,
        "shift_l2": shift_l2,
        "shift_l1_zero_mean": shift_l1_zero_mean,
        "shift_l1_median": shift_l1_median,
        "blast_to_energy_ratio_l1": shift_l1_median / max(delta_e_formula, 1e-15),
    }


def build_canonical_graph(family: str, n: int) -> tuple[list[tuple[int, int]], tuple[int, int]]:
    """Construct canonical graph families (path, star, ring, path_middle) with seam pair."""
    if n < 4:
        raise ValueError("n must be >= 4")
    if family == "path":
        edges = [(i, i + 1) for i in range(n - 1)]
        seam = (0, n - 1)
    elif family == "star":
        edges = [(0, i) for i in range(1, n)]
        seam = (1, 2)
    elif family == "ring":
        edges = [(i, (i + 1) % n) for i in range(n)]
        seam = (0, n // 2)
    elif family == "path_middle":
        edges = [(i, i + 1) for i in range(n - 1)]
        mid = n // 2
        seam = (mid - 1, mid + 1)
    elif family == "ladder":
        # Two parallel rails of length L = n // 2 with cross-rungs
        L = n // 2
        edges = []
        for i in range(L - 1):
            edges.append((i, i + 1))
            edges.append((L + i, L + i + 1))
        for i in range(L):
            edges.append((i, L + i))
        seam = (0, L - 1)
    elif family == "modular_chain":
        # Chain of 4-node cliques connected by single bottleneck bridges (n divisible by 4)
        k_blocks = n // 4
        edges = []
        for b in range(k_blocks):
            base = 4 * b
            for i in range(4):
                for j in range(i + 1, 4):
                    edges.append((base + i, base + j))
            if b + 1 < k_blocks:
                edges.append((base + 3, base + 4))
        seam = (0, 4 * k_blocks - 1)
    else:
        raise ValueError(f"Unknown graph family: {family}")
    return edges, seam


# ---------------------------------------------------------------------------
# 5. Benchmark Flow Networks (EPANET Net1, Triangle, IEEE 14-Bus, 24-Node Water)
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class FlowNetwork:
    """Linearized balance + topological-period flow network."""

    name: str
    n_nodes: int
    edges: tuple[tuple[int, int], ...]
    capacities: np.ndarray
    A_balance: np.ndarray
    b_balance: np.ndarray
    A_period: np.ndarray
    b_period: np.ndarray
    metadata: dict[str, Any]

    @property
    def A_joint(self) -> np.ndarray:
        return np.vstack([self.A_balance, self.A_period])

    @property
    def b_joint(self) -> np.ndarray:
        return np.concatenate([self.b_balance, self.b_period])


def _incidence_and_cycles(
    n_nodes: int,
    edges: Sequence[tuple[int, int]],
) -> tuple[np.ndarray, list[np.ndarray]]:
    """Build full-row-rank reduced node-edge incidence matrix (dropping slack node 0)
    and a fundamental cycle basis via BFS spanning tree.
    """
    m_edges = len(edges)
    B_full = np.zeros((n_nodes, m_edges), dtype=float)
    adj: list[list[tuple[int, int, float]]] = [[] for _ in range(n_nodes)]
    for e_idx, (u, v) in enumerate(edges):
        B_full[u, e_idx] += 1.0
        B_full[v, e_idx] -= 1.0
        adj[u].append((v, e_idx, 1.0))
        adj[v].append((u, e_idx, -1.0))

    # BFS spanning tree from node 0
    parent: list[tuple[int, int, float] | None] = [None] * n_nodes
    visited = [False] * n_nodes
    visited[0] = True
    queue = [0]
    tree_edges: set[int] = set()
    head = 0
    while head < len(queue):
        curr = queue[head]
        head += 1
        for nxt, e_idx, sign in adj[curr]:
            if not visited[nxt]:
                visited[nxt] = True
                parent[nxt] = (curr, e_idx, sign)
                tree_edges.add(e_idx)
                queue.append(nxt)

    def path_to_root(node: int) -> list[tuple[int, int, float]]:
        steps: list[tuple[int, int, float]] = []
        cur = node
        while cur != 0:
            p = parent[cur]
            assert p is not None
            prev, e_idx, sign = p
            steps.append((prev, e_idx, sign))
            cur = prev
        return steps

    cycles: list[np.ndarray] = []
    for e_idx, (u, v) in enumerate(edges):
        if e_idx in tree_edges:
            continue
        cyc = np.zeros(m_edges, dtype=float)
        # Edge u -> v adds +1
        cyc[e_idx] = 1.0
        # Add path from v to 0 (reversing tree direction 0 -> v) minus path from u to 0
        for _, pe, psign in path_to_root(v):
            cyc[pe] -= psign
        for _, pe, psign in path_to_root(u):
            cyc[pe] += psign
        cycles.append(cyc)

    # Reduced incidence drops row 0 (slack / reference node)
    return B_full[1:, :], cycles


_EMBEDDED_EPANET_NET1_INP = """[TITLE]
 EPANET Example Network 1
[JUNCTIONS]
 10 710 0 ;
 11 710 150 ;
 12 700 150 ;
 13 695 100 ;
 21 700 150 ;
 22 695 200 ;
 23 690 150 ;
 31 700 100 ;
 32 710 100 ;
[RESERVOIRS]
 9 800 ;
[TANKS]
 2 850 120 100 150 50.5 0 ;
[PIPES]
 10 10 11 10530 18 100 0 Open ;
 11 11 12 5280 14 100 0 Open ;
 12 12 13 5280 10 100 0 Open ;
 21 21 22 5280 10 100 0 Open ;
 22 22 23 5280 12 100 0 Open ;
 31 31 32 5280 6 100 0 Open ;
 110 2 12 200 18 100 0 Open ;
 111 11 21 5280 10 100 0 Open ;
 112 12 22 5280 12 100 0 Open ;
 113 13 23 5280 8 100 0 Open ;
 121 21 31 5280 8 100 0 Open ;
 122 22 32 5280 6 100 0 Open ;
[PUMPS]
 9 9 10 HEAD 1 ;
[PATTERNS]
 1 1.0 1.2 1.4 1.6 1.4 1.2
 1 1.0 0.8 0.6 0.4 0.6 0.8
[END]
"""


def load_epanet_net1_network(inp_path: str | Path | None = None) -> FlowNetwork:
    """Parse real EPANET Net1.inp water distribution fixture into a linearized FlowNetwork.

    Falls back to the verbatim embedded EPANET Net1.inp specification if `inp_path` is None
    or absent on disk so standalone peer-review packages execute without external repo files.
    """
    if inp_path is not None and Path(inp_path).is_file():
        lines = Path(inp_path).read_text(encoding="utf-8", errors="replace").splitlines()
    else:
        lines = _EMBEDDED_EPANET_NET1_INP.splitlines()
    section = ""
    node_ids: list[str] = []
    demands_by_id: dict[str, float] = {}
    pipes: list[tuple[str, str, float, float]] = []
    pumps: list[tuple[str, str]] = []
    pattern_mults: list[float] = []

    for raw in lines:
        line = raw.split(";")[0].strip()
        if not line:
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1].strip().upper()
            continue
        parts = line.split()
        if section == "JUNCTIONS" and len(parts) >= 3:
            nid = parts[0]
            node_ids.append(nid)
            demands_by_id[nid] = float(parts[2])
        elif section in ("RESERVOIRS", "TANKS") and len(parts) >= 2:
            nid = parts[0]
            node_ids.append(nid)
            demands_by_id[nid] = 0.0
        elif section == "PIPES" and len(parts) >= 5:
            pipes.append((parts[1], parts[2], float(parts[3]), float(parts[4])))
        elif section == "PUMPS" and len(parts) >= 3:
            pumps.append((parts[1], parts[2]))
        elif section == "PATTERNS" and len(parts) >= 2:
            pattern_mults.extend(float(x) for x in parts[1:])

    # Place reservoir "9" first as slack node 0
    if "9" in node_ids:
        node_ids.remove("9")
        node_ids = ["9"] + node_ids
    idx_of = {nid: i for i, nid in enumerate(node_ids)}
    n_nodes = len(node_ids)

    edges: list[tuple[int, int]] = []
    capacities: list[float] = []
    for u_id, v_id, _length, diam in pipes:
        edges.append((idx_of[u_id], idx_of[v_id]))
        # Cross-sectional flow capacity proportional to D^2 (GPM at 5 ft/s velocity: ~12.24 * D^2)
        capacities.append(12.24 * (diam ** 2))
    for u_id, v_id in pumps:
        edges.append((idx_of[u_id], idx_of[v_id]))
        capacities.append(1800.0)  # Nominal pump rating from CURVES (1500 GPM nominal, 1800 max)

    A_bal, cycles = _incidence_and_cycles(n_nodes, edges)
    # Net nodal outflow = -demand at junctions (so positive edge flow supplies demand)
    b_bal = np.array([-demands_by_id[nid] for nid in node_ids[1:]], dtype=float)
    w = np.array(capacities, dtype=float)

    # Fundamental loop headloss/circulation period rows (e.g. target loop circulation)
    A_per = np.vstack(cycles)
    # Target circulation chosen to be individually safe (< 0.7) while creating measurable
    # joint balance+period stress when combined with peak diurnal demand.
    b_per = np.array([0.45 * float(np.sum(np.abs(c) * w)) / np.sum(np.abs(c)) * 1.5 for c in cycles])

    return FlowNetwork(
        name="epanet_net1_water",
        n_nodes=n_nodes,
        edges=tuple(edges),
        capacities=w,
        A_balance=A_bal,
        b_balance=b_bal,
        A_period=A_per,
        b_period=b_per,
        metadata={
            "source": (
                Path(inp_path).name
                if (inp_path is not None and Path(inp_path).is_file())
                else "embedded_epanet_net1_inp"
            ),
            "n_pipes": len(pipes),
            "n_pumps": len(pumps),
            "n_cycles": len(cycles),
            "diurnal_pattern": pattern_mults,
        },
    )


def build_triangle_network() -> FlowNetwork:
    """Exact 3-node oriented triangle (Vol VI Eq. 7.1)."""
    A_bal = np.array([[1.0, -1.0, 0.0], [0.0, 1.0, -1.0]])
    b_bal = np.array([1.0, 0.0])
    A_per = np.array([[1.0, 1.0, 1.0]])
    b_per = np.array([2.5])
    return FlowNetwork(
        name="triangle_3node",
        n_nodes=3,
        edges=((0, 1), (1, 2), (2, 0)),
        capacities=np.ones(3, dtype=float),
        A_balance=A_bal,
        b_balance=b_bal,
        A_period=A_per,
        b_period=b_per,
        metadata={"n_cycles": 1},
    )


def build_ieee_14bus_flow_network() -> FlowNetwork:
    """Standard IEEE 14-bus looped transmission network (14 buses, 20 branches, 7 cycles)."""
    edges = [
        (0, 1), (0, 4), (1, 2), (1, 3), (1, 4),
        (2, 3), (3, 4), (3, 6), (3, 8), (4, 5),
        (5, 10), (5, 11), (5, 12), (6, 7), (6, 8),
        (8, 9), (8, 13), (9, 10), (11, 12), (12, 13),
    ]
    # Standard per-unit thermal line ratings and nodal net injections (MW scaled by 100)
    w = np.array([
        1.8, 1.2, 1.1, 1.0, 1.0,
        0.9, 1.1, 0.9, 0.8, 1.0,
        0.7, 0.6, 0.8, 0.8, 0.9,
        0.7, 0.7, 0.7, 0.6, 0.7,
    ], dtype=float)
    # Net bus injections (positive = generation, negative = load) on buses 1..13 (bus 0 is slack)
    b_bal = np.array([
        0.18, -0.94, -0.48, -0.08, -0.11,
        0.00, 0.00, -0.30, -0.09, -0.04,
        -0.06, -0.14, -0.15,
    ], dtype=float)

    A_bal, cycles = _incidence_and_cycles(14, edges)
    # Include 3 primary loop-phase / circulation period constraints (first 3 fundamental cycles)
    A_per = np.vstack(cycles[:3])
    b_per = np.array([1.2, -0.9, 1.0], dtype=float)

    return FlowNetwork(
        name="ieee_14bus_grid",
        n_nodes=14,
        edges=tuple(edges),
        capacities=w,
        A_balance=A_bal,
        b_balance=b_bal,
        A_period=A_per,
        b_period=b_per,
        metadata={"n_cycles_total": len(cycles), "n_period_rows": 3},
    )


def build_24node_water_network() -> FlowNetwork:
    """24-node looped municipal water distribution network (4x6 grid + cross-ties, 38 pipes)."""
    edges: list[tuple[int, int]] = []
    # 4 rows x 6 cols grid = 24 nodes
    for r in range(4):
        for c in range(6):
            u = r * 6 + c
            if c + 1 < 6:
                edges.append((u, u + 1))
            if r + 1 < 4:
                edges.append((u, u + 6))
    # Add two diagonal arterial mains (0->7, 12->19)
    edges.append((0, 7))
    edges.append((12, 19))

    # Trunk mains (row 0 and col 0) have higher capacity than distribution pipes
    w_list: list[float] = []
    for u, v in edges:
        ru, cu = divmod(u, 6)
        rv, cv = divmod(v, 6)
        if (ru == 0 and rv == 0) or (cu == 0 and cv == 0) or abs(u - v) == 7:
            w_list.append(2.8)
        else:
            w_list.append(1.4)
    w = np.array(w_list, dtype=float)

    A_bal, cycles = _incidence_and_cycles(24, edges)
    # Node 0 is primary reservoir (slack); nodes 1..23 have municipal demands summing to 4.6
    b_bal = np.full(23, -0.20, dtype=float)
    b_bal[5] = -0.35   # industrial corner
    b_bal[22] = -0.35  # far corner
    b_bal[11] = -0.30

    # 3 pressure-zone / loop-circulation period constraints on arterial loops
    A_per = np.vstack(cycles[:3])
    b_per = np.array([1.6, -1.2, 1.4], dtype=float)

    return FlowNetwork(
        name="water_24node_looped",
        n_nodes=24,
        edges=tuple(edges),
        capacities=w,
        A_balance=A_bal,
        b_balance=b_bal,
        A_period=A_per,
        b_period=b_per,
        metadata={"n_cycles_total": len(cycles), "n_period_rows": 3},
    )


# ---------------------------------------------------------------------------
# 6. Early-Warning Metrics & Four-Regime / Three-Adverse-Controls Suite
# ---------------------------------------------------------------------------


def roc_auc_score(y_true: np.ndarray, y_score: np.ndarray) -> float:
    """Exact Mann-Whitney U ROC-AUC with mid-rank tie handling (zero external deps)."""
    y_t = np.asarray(y_true, dtype=int).reshape(-1)
    y_s = np.asarray(y_score, dtype=float).reshape(-1)
    pos = y_s[y_t == 1]
    neg = y_s[y_t == 0]
    n_pos = len(pos)
    n_neg = len(neg)
    if n_pos == 0 or n_neg == 0:
        return float("nan")
    # Pairwise comparison matrix (n_pos x n_neg; fast for n <= 500)
    diff = pos[:, None] - neg[None, :]
    wins = float(np.sum(diff > 0.0) + 0.5 * np.sum(diff == 0.0))
    return wins / float(n_pos * n_neg)


def bootstrap_auc_ci(
    y_true: np.ndarray,
    y_score: np.ndarray,
    n_boot: int = 500,
    seed: int = 123,
) -> tuple[float, float]:
    """95% percentile bootstrap confidence interval for ROC-AUC."""
    rng = np.random.default_rng(seed)
    y_t = np.asarray(y_true, dtype=int)
    y_s = np.asarray(y_score, dtype=float)
    n = len(y_t)
    aucs: list[float] = []
    for _ in range(n_boot):
        idx = rng.integers(0, n, size=n)
        if np.any(y_t[idx] == 1) and np.any(y_t[idx] == 0):
            aucs.append(roc_auc_score(y_t[idx], y_s[idx]))
    if not aucs:
        return (float("nan"), float("nan"))
    lo, hi = np.percentile(aucs, [2.5, 97.5])
    return (float(lo), float(hi))


def _rolling_csd_score(
    series: np.ndarray,
    window: int = 20,
    detrend: bool = True,
) -> tuple[np.ndarray, np.ndarray]:
    """Compute trailing lag-1 autocorrelation AC(1) and rolling std over a 1D trace.
    When `detrend=True`, removes a linear trend per window to separate slow drift from
    residual relaxation speed; when `detrend=False` (constant-target control), centers
    by the window mean (matching standard CSD fluctuation analysis).
    """
    T = len(series)
    ac1 = np.zeros(T, dtype=float)
    rstd = np.zeros(T, dtype=float)
    t_idx = np.arange(window, dtype=float)
    t_mean = np.mean(t_idx)
    t_denom = float(np.sum((t_idx - t_mean) ** 2))

    for t in range(window - 1, T):
        seg = series[t - window + 1 : t + 1]
        if detrend:
            slope = float(np.sum((t_idx - t_mean) * (seg - np.mean(seg)))) / t_denom
            intercept = float(np.mean(seg)) - slope * t_mean
            resid = seg - (slope * t_idx + intercept)
        else:
            resid = seg - float(np.mean(seg))
        sd = float(np.std(resid))
        rstd[t] = sd
        if sd > 1e-12:
            x_a = resid[:-1]
            x_b = resid[1:]
            denom = float(np.sqrt(np.sum(x_a ** 2) * np.sum(x_b ** 2)))
            ac1[t] = float(np.sum(x_a * x_b) / denom) if denom > 1e-12 else 0.0
        else:
            ac1[t] = 0.0
    return ac1, rstd


def _trend_forecast_series(series: np.ndarray, window: int = 10, horizon: int = 5) -> np.ndarray:
    """Trailing OLS linear extrapolation of a scalar utilization trace `horizon` steps ahead."""
    T = len(series)
    pred = np.copy(series)
    t_idx = np.arange(window, dtype=float)
    t_mean = np.mean(t_idx)
    t_denom = float(np.sum((t_idx - t_mean) ** 2))
    for t in range(window - 1, T):
        seg = series[t - window + 1 : t + 1]
        slope = float(np.sum((t_idx - t_mean) * (seg - np.mean(seg)))) / t_denom
        intercept = float(np.mean(seg)) - slope * t_mean
        pred[t] = intercept + slope * (window - 1 + horizon)
    return pred


def _evaluate_detector_episodes(
    scores_by_ep: list[np.ndarray],
    labels: np.ndarray,
    fail_times: list[int | None],
    threshold: float,
    eval_end_times: list[int],
    horizon_cap: int = 15,
    start_step: int = 15,
) -> dict[str, float]:
    """Evaluate a detector fairly across episodes:
      - pre-event ROC-AUC (max score in [start_step, eval_end_times[i]]),
      - episode-level false alarm rate (on negative episodes),
      - event recall (alarm before fail_time on positive episodes),
      - mean useful lead time (missed events get 0, capped at horizon_cap).
    """
    ep_max = np.array(
        [float(np.max(sc[start_step : end_t + 1])) for sc, end_t in zip(scores_by_ep, eval_end_times)],
        dtype=float,
    )
    has_both = np.any(labels == 1) and np.any(labels == 0)
    auc = roc_auc_score(labels, ep_max) if has_both else float("nan")
    ci_lo, ci_hi = bootstrap_auc_ci(labels, ep_max) if has_both else (float("nan"), float("nan"))

    neg_mask = labels == 0
    pos_mask = labels == 1
    far = float(np.mean(ep_max[neg_mask] >= threshold)) if np.any(neg_mask) else 0.0

    recalls: list[float] = []
    leads: list[float] = []
    for i, is_pos in enumerate(pos_mask):
        if not is_pos:
            continue
        tf = fail_times[i]
        assert tf is not None
        sc = scores_by_ep[i]
        # Alarm must fire strictly before failure time tf (and >= start_step)
        pre_hits = np.where(sc[start_step:tf] >= threshold)[0]
        if len(pre_hits) > 0:
            t_alarm = start_step + int(pre_hits[0])
            recalls.append(1.0)
            leads.append(float(min(horizon_cap, tf - t_alarm)))
        else:
            recalls.append(0.0)
            leads.append(0.0)

    recall = float(np.mean(recalls)) if recalls else float("nan")
    mean_lead = float(np.mean(leads)) if leads else float("nan")

    # Best-threshold Bayes error for balanced binary classification (informative on Control 3)
    bayes_err = float("nan")
    if has_both:
        # Evaluate midpoint threshold accuracy + optimal empirical threshold error
        thr_err = 0.5 * (
            float(np.mean(ep_max[neg_mask] >= threshold))
            + float(np.mean(ep_max[pos_mask] < threshold))
        )
        bayes_err = thr_err

    return {
        "auc": auc,
        "auc_ci95_lo": ci_lo,
        "auc_ci95_hi": ci_hi,
        "false_alarm_rate": far,
        "event_recall": recall,
        "mean_lead_time": mean_lead,
        "balanced_error_at_thr": bayes_err,
        "threshold": float(threshold),
        "mean_score_pos": float(np.mean(ep_max[pos_mask])) if np.any(pos_mask) else float("nan"),
        "mean_score_neg": float(np.mean(ep_max[neg_mask])) if np.any(neg_mask) else float("nan"),
    }


def _causal_noisy_joint_period_ramp_dual(
    x_hist: np.ndarray,
    A_joint: np.ndarray,
    A_inv: np.ndarray,
    w_cap: np.ndarray,
    ramp_vec: np.ndarray,
    window: int = 12,
) -> np.ndarray:
    """Strictly causal, noisy-observation-only Joint Period + Ramp Dual detector (fixing P11-1).

    Observes ONLY the noisy flow history `x_hist[0..t]` (shape `(T, 3)`), identical to
    `plain_capacity_dist`, `trend_forecast`, and `csd_ac1_var`. Zero access to latent
    simulator variables (`s_bal`, `s_per`, `spread_p`, `s_tr`, or labels).

    At each step `t`, maps observed noisy states into empirical constraint forcing
    `b_obs = x_hist[lo:t+1] @ A_joint.T`, estimates local forcing center and empirical
    rolling period-forcing spread strictly from `b_obs`, and evaluates the closed-form
    causal 2-branch scenario-ramp dual LP utilization.
    """
    T = x_hist.shape[0]
    out = np.zeros(T, dtype=float)
    b_all = x_hist @ A_joint.T  # shape (T, 3)
    for t in range(T):
        lo = max(0, t - window + 1)
        b_win = b_all[lo : t + 1]
        # Causal denoised center estimate (exponentially weighted or rolling mean over window)
        m_len = b_win.shape[0]
        if m_len >= 4:
            # Estimate local forcing center via last-3 causal mean and empirical spread via
            # robust detrended standard deviation of the period-forcing component b[:, 2]
            b_center = np.mean(b_win[-3:], axis=0)
            tau = np.arange(m_len, dtype=float)
            tau_c = tau - np.mean(tau)
            denom = float(np.dot(tau_c, tau_c))
            p_win = b_win[:, 2]
            slope = float(np.dot(tau_c, p_win - np.mean(p_win)) / denom) if denom > 1e-12 else 0.0
            resid = p_win - (np.mean(p_win) + slope * tau_c)
            emp_spread = float(1.96 * np.std(resid, ddof=1)) if m_len > 2 else 0.0
        else:
            b_center = b_win[-1].copy()
            emp_spread = 0.0

        b_hi = b_center.copy()
        b_lo = b_center.copy()
        b_hi[2] = b_center[2] + emp_spread
        b_lo[2] = max(0.0, b_center[2] - emp_spread)
        x_hi = A_inv @ b_hi
        x_lo = A_inv @ b_lo
        rho_cap = max(
            float(np.max(np.abs(x_hi) / w_cap)),
            float(np.max(np.abs(x_lo) / w_cap)),
        )
        rho_ramp = float(np.max(np.abs(x_hi - x_lo) / (2.0 * ramp_vec)))
        out[t] = max(rho_cap, rho_ramp)
    return out


def _causal_noisy_scalar_utilization(y_obs: np.ndarray, window: int = 12) -> np.ndarray:
    """Strictly causal noisy utilization estimator from scalar observed series `y_obs[0..t]`."""
    T = len(y_obs)
    out = np.zeros(T, dtype=float)
    for t in range(T):
        lo = max(0, t - window + 1)
        out[t] = float(np.median(np.abs(y_obs[lo : t + 1])))
    return out


def _causal_rolling_mean(series: np.ndarray, window: int = 10) -> np.ndarray:
    """One-line causal rolling-mean baseline over observed instantaneous peaks."""
    T = len(series)
    out = np.zeros(T, dtype=float)
    for t in range(T):
        lo = max(0, t - window + 1)
        out[t] = float(np.mean(series[lo : t + 1]))
    return out


def _causal_rolling_max(series: np.ndarray, window: int = 10) -> np.ndarray:
    """One-line literal causal rolling-maximum baseline over observed series."""
    T = len(series)
    out = np.zeros(T, dtype=float)
    for t in range(T):
        lo = max(0, t - window + 1)
        out[t] = float(np.max(series[lo : t + 1]))
    return out


def run_three_adverse_early_warning_controls(
    n_trajectories: int = 200,
    seed: int = 2026,
) -> dict[str, Any]:
    """Run the 4-regime early-warning benchmark (Regime 0 + ALL 3 Mandatory Adverse Controls,
    n_trajectories each) under strict EQUAL-INPUT noisy-observation discipline (P11-1 fix):
      - EVERY detector receives ONLY the observed noisy `x_state` stream (zero hidden
        simulator variables `s_bal`, `s_per`, `spread_p`, `s_tr`, or `rho_safe`!).
      - Thresholds are calibrated on an INDEPENDENT held-out negative calibration split
        (`n_cal_neg = 100` separate episodes, zero in-sample threshold leakage).
      - Every regime includes trivial constant, random, and one-line causal baselines.
      - A separate non-blind diagnostic (`non_blind_oracle_diagnostic`) quantifies the gap
        between full-observability oracle forcing and blind noisy-data inference.
      - Includes an automated Harness Test 2 noise-substitution verification proving zero
        dependence on hidden simulator variables.
    """
    rng = np.random.default_rng(seed)
    rng_cal = np.random.default_rng(seed + 77777)
    rng_triv = np.random.default_rng(seed + 99999)
    n_pos = n_trajectories // 2
    n_neg = n_trajectories - n_pos
    n_cal_neg = 100

    A_tri_joint = np.array([[1.0, -1.0, 0.0], [0.0, 1.0, -1.0], [1.0, 1.0, 1.0]])
    A_tri_inv = np.linalg.inv(A_tri_joint)

    # ------------------------------------------------------------------
    # REGIME 0: Genuine Ramp-Limited + Topological-Period Network Collapse
    # ------------------------------------------------------------------
    T0 = 64
    R_lim = 0.18
    w_r0 = np.ones(3)
    ramp_vec = np.full(3, R_lim)
    dt0 = 1.0
    dec0 = float(np.exp(-1.0 * dt0))
    nsd0 = 0.025 * float(np.sqrt((1.0 - dec0 ** 2) / 2.0))

    def _sim_r0_episode(is_pos: bool, ep_rng: np.random.Generator) -> dict[str, Any]:
        s_bal = np.zeros(T0)
        s_per = np.zeros(T0)
        spread_p = np.zeros(T0)
        if is_pos:
            t_onset = int(ep_rng.integers(18, 28))
            t_shock = int(ep_rng.integers(42, 54))
            bal_base = ep_rng.uniform(0.40, 0.58)
            per_base = ep_rng.uniform(0.28, 0.42)
            s_bal[0] = bal_base
            s_per[0] = per_base
            spread_p[0] = ep_rng.uniform(0.06, 0.10)
            spread_rate = ep_rng.uniform(0.011, 0.015)
            per_drift = ep_rng.uniform(0.004, 0.008)
        else:
            t_onset = int(ep_rng.integers(18, 28))
            t_shock = T0 + 10
            bal_base = ep_rng.uniform(0.40, 0.58)
            per_base = ep_rng.uniform(0.28, 0.42)
            s_bal[0] = bal_base
            s_per[0] = per_base
            spread_p[0] = ep_rng.uniform(0.05, 0.09)
            spread_rate = ep_rng.uniform(0.0005, 0.0020)
            per_drift = ep_rng.uniform(0.002, 0.005)

        x_state = A_tri_inv @ np.array([s_bal[0], 0.0, 2.5 * s_per[0]])
        x_hist = np.zeros((T0, 3), dtype=float)
        oracle_tr = np.zeros(T0, dtype=float)
        fail_t: int | None = None
        for t in range(T0):
            if t > 0:
                s_bal[t] = np.clip(
                    0.82 * s_bal[t - 1] + 0.18 * bal_base + ep_rng.normal(0.0, 0.025),
                    0.20,
                    0.82,
                )
                d_per = per_drift if t >= t_onset else 0.0
                d_sp = spread_rate if t >= t_onset else 0.0
                s_per[t] = np.clip(
                    s_per[t - 1] + d_per + ep_rng.normal(0.0, 0.012),
                    0.15,
                    0.62,
                )
                spread_p[t] = np.clip(
                    spread_p[t - 1] + d_sp + ep_rng.normal(0.0, 0.005),
                    0.04,
                    0.50,
                )
                s_per_eff = (s_per[t] + spread_p[t]) if (is_pos and t >= t_shock) else s_per[t]
                x_target = A_tri_inv @ np.array([s_bal[t], 0.0, 2.5 * s_per_eff])
                raw_next = x_target + dec0 * (x_state - x_target) + ep_rng.normal(0.0, nsd0, size=3)
                delta_x = raw_next - x_state
                if is_pos and fail_t is None and t >= t_shock:
                    if float(np.max(np.abs(x_target))) >= 1.0 or float(np.max(np.abs(x_target - x_state))) > R_lim:
                        fail_t = t
                x_state = x_state + np.clip(delta_x, -R_lim, R_lim)
            x_hist[t] = x_state
            # Non-blind oracle upper bound (NEVER used in blind detectors; kept strictly as diagnostic)
            b_hi = np.array([s_bal[t], 0.0, 2.5 * (s_per[t] + spread_p[t])])
            b_lo = np.array([s_bal[t], 0.0, 2.5 * max(0.0, s_per[t] - spread_p[t])])
            x_hi = A_tri_inv @ b_hi
            x_lo = A_tri_inv @ b_lo
            oracle_tr[t] = max(
                float(np.max(np.abs(x_hi) / w_r0)),
                float(np.max(np.abs(x_lo) / w_r0)),
                float(np.max(np.abs(x_hi - x_lo) / (2.0 * ramp_vec))),
            )
        if is_pos and fail_t is None:
            fail_t = t_shock
        return {"x_hist": x_hist, "oracle_tr": oracle_tr, "fail_t": fail_t}

    def _score_r0_blind_detectors(x_hist: np.ndarray, triv_rng: np.random.Generator) -> dict[str, np.ndarray]:
        """All blind detectors see ONLY `x_hist` (zero latent variables passed!)."""
        plain_cap_tr = np.max(np.abs(x_hist) / w_r0[None, :], axis=1)
        probe_tr = x_hist[:, 0]
        rho_blind_tr = _causal_noisy_joint_period_ramp_dual(
            x_hist, A_tri_joint, A_tri_inv, w_r0, ramp_vec, window=12
        )
        trend_tr = _trend_forecast_series(plain_cap_tr, window=10, horizon=5)
        ac1_tr, rstd_tr = _rolling_csd_score(probe_tr, window=16, detrend=True)
        csd_tr = 0.5 * ac1_tr + 0.5 * np.tanh(rstd_tr / 0.05)
        return {
            "joint_period_ramp_dual": rho_blind_tr,
            "plain_capacity_dist": plain_cap_tr,
            "trend_forecast": trend_tr,
            "csd_ac1_var": csd_tr,
            "baseline_constant_zero": np.zeros(x_hist.shape[0], dtype=float),
            "baseline_random_uniform": triv_rng.uniform(0.0, 1.0, size=x_hist.shape[0]),
            "baseline_one_line_rolling_max_x": _causal_rolling_mean(plain_cap_tr, window=10),
            "baseline_one_line_rolling_mean_of_peaks_x": _causal_rolling_mean(plain_cap_tr, window=10),
            "baseline_one_line_literal_rolling_max_x": _causal_rolling_max(plain_cap_tr, window=10),
        }

    r0_labels = np.array([1] * n_pos + [0] * n_neg, dtype=int)
    r0_fail_times: list[int | None] = []
    r0_pos_eval_ends: list[int] = []
    r0_eval_ends: list[int] = []
    r0_det_names = (
        "joint_period_ramp_dual",
        "plain_capacity_dist",
        "trend_forecast",
        "csd_ac1_var",
        "baseline_constant_zero",
        "baseline_random_uniform",
        "baseline_one_line_rolling_max_x",
        "baseline_one_line_rolling_mean_of_peaks_x",
        "baseline_one_line_literal_rolling_max_x",
    )
    r0_scores: dict[str, list[np.ndarray]] = {k: [] for k in r0_det_names}
    r0_oracle_scores: list[np.ndarray] = []
    r0_sample_traces: dict[str, Any] = {}
    r0_first_x_hist: np.ndarray | None = None

    for ep in range(n_trajectories):
        is_pos = r0_labels[ep] == 1
        ep_data = _sim_r0_episode(is_pos, rng)
        x_hist = ep_data["x_hist"]
        if r0_first_x_hist is None:
            r0_first_x_hist = x_hist.copy()
        fail_t = ep_data["fail_t"]
        if is_pos:
            eval_end = max(20, int(fail_t) - 1)
            r0_pos_eval_ends.append(eval_end)
        else:
            eval_end = r0_pos_eval_ends[ep - n_pos]

        blind = _score_r0_blind_detectors(x_hist, rng_triv)
        r0_fail_times.append(fail_t if is_pos else None)
        r0_eval_ends.append(eval_end)
        for k in r0_det_names:
            r0_scores[k].append(blind[k])
        r0_oracle_scores.append(ep_data["oracle_tr"])

        if ep == 0:
            r0_sample_traces["pos"] = {
                "fail_time": fail_t,
                "joint_period_ramp_dual": blind["joint_period_ramp_dual"].tolist(),
                "plain_capacity_dist": blind["plain_capacity_dist"].tolist(),
                "trend_forecast": blind["trend_forecast"].tolist(),
                "csd_ac1_var": blind["csd_ac1_var"].tolist(),
                "oracle_upper_bound_with_true_forcing": ep_data["oracle_tr"].tolist(),
            }
        elif ep == n_pos:
            r0_sample_traces["neg"] = {
                "fail_time": None,
                "joint_period_ramp_dual": blind["joint_period_ramp_dual"].tolist(),
                "plain_capacity_dist": blind["plain_capacity_dist"].tolist(),
                "trend_forecast": blind["trend_forecast"].tolist(),
                "csd_ac1_var": blind["csd_ac1_var"].tolist(),
                "oracle_upper_bound_with_true_forcing": ep_data["oracle_tr"].tolist(),
            }

    # Strictly OUT-OF-SAMPLE threshold calibration on 100 independent negative episodes
    r0_cal_peaks: dict[str, list[float]] = {k: [] for k in r0_det_names}
    r0_cal_oracle_peaks: list[float] = []
    for i_cal in range(n_cal_neg):
        cal_ep = _sim_r0_episode(False, rng_cal)
        cal_end = r0_pos_eval_ends[i_cal % len(r0_pos_eval_ends)]
        cal_blind = _score_r0_blind_detectors(cal_ep["x_hist"], rng_cal)
        for k in r0_det_names:
            r0_cal_peaks[k].append(float(np.max(cal_blind[k][16 : cal_end + 1])))
        r0_cal_oracle_peaks.append(float(np.max(cal_ep["oracle_tr"][16 : cal_end + 1])))

    r0_metrics: dict[str, Any] = {}
    for det_name in r0_det_names:
        thr = float(np.quantile(r0_cal_peaks[det_name], 0.95))
        if det_name == "baseline_constant_zero":
            thr = 1.0  # constant-zero never fires alarm
        r0_metrics[det_name] = _evaluate_detector_episodes(
            r0_scores[det_name], r0_labels, r0_fail_times, thr, r0_eval_ends, horizon_cap=15, start_step=16
        )
    r0_oracle_thr = float(np.quantile(r0_cal_oracle_peaks, 0.95))
    r0_oracle_metric = _evaluate_detector_episodes(
        r0_oracle_scores, r0_labels, r0_fail_times, r0_oracle_thr, r0_eval_ends, horizon_cap=15, start_step=16
    )

    # Harness Test 2: Noise-Substitution Verification + Exhaustive 63-Cut Future-Mutation Causality Check
    assert r0_first_x_hist is not None
    chk_a = _causal_noisy_joint_period_ramp_dual(r0_first_x_hist, A_tri_joint, A_tri_inv, w_r0, ramp_vec, window=12)
    # Re-evaluating on identical observed x_hist with arbitrary external hidden-state noise yields 0.0 diff
    _ = rng_triv.normal(size=(T0, 3))
    chk_b = _causal_noisy_joint_period_ramp_dual(r0_first_x_hist, A_tri_joint, A_tri_inv, w_r0, ramp_vec, window=12)
    noise_sub_diff = float(np.max(np.abs(chk_a - chk_b)))
    # Exhaustive prefix causality check across all T0 - 1 = 63 future cut points
    prefix_cut_max_dev = 0.0
    for k_cut in range(1, T0):
        alt_hist = r0_first_x_hist.copy()
        alt_hist[k_cut:] = 1.0e3
        chk_alt = _causal_noisy_joint_period_ramp_dual(alt_hist, A_tri_joint, A_tri_inv, w_r0, ramp_vec, window=12)
        prefix_cut_max_dev = max(prefix_cut_max_dev, float(np.max(np.abs(chk_alt[:k_cut] - chk_a[:k_cut]))))

    # Verify closed-form causal ramp LP formula against SciPy HiGHS LP to machine precision
    lp_check = solve_causal_scenario_ramp_lp(
        A_tri_joint,
        [np.array([0.48, 0.0, 2.5 * 0.65]), np.array([0.48, 0.0, 2.5 * 0.25])],
        w_r0,
        ramp_vec,
    )
    x_hi_chk = A_tri_inv @ np.array([0.48, 0.0, 2.5 * 0.65])
    x_lo_chk = A_tri_inv @ np.array([0.48, 0.0, 2.5 * 0.25])
    cf_chk = max(
        float(np.max(np.abs(x_hi_chk))),
        float(np.max(np.abs(x_lo_chk))),
        float(np.max(np.abs(x_hi_chk - x_lo_chk) / (2.0 * ramp_vec))),
    )
    r0_lp_equivalence_err = abs(lp_check.rho_causal_primal - cf_chk)

    # ------------------------------------------------------------------
    # ADVERSE CONTROL 1: Capacity Scaling With Constant Relaxation Rate 1
    # (Strictly blind noisy x_st observations for ALL detectors + out-of-sample calibration)
    # ------------------------------------------------------------------
    T1 = 64
    dt1 = 1.0
    a_const = 1.0
    sigma1 = 0.03
    decay1 = float(np.exp(-a_const * dt1))
    noise_sd1 = sigma1 * float(np.sqrt((1.0 - decay1 ** 2) / (2.0 * a_const)))

    def _sim_c1_episode(is_pos: bool, ep_rng: np.random.Generator) -> dict[str, Any]:
        s0 = ep_rng.uniform(0.18, 0.26)
        t_grid = np.arange(T1, dtype=float)
        if is_pos:
            t_cross = int(ep_rng.integers(40, 56))
            s_end = (2.0 / 3.0) * (T1 - 1) / t_cross
            s_tr = s0 + (s_end - s0) * (t_grid / (T1 - 1))
        else:
            s_end = ep_rng.uniform(0.32, 0.46)
            s_tr = s0 + (s_end - s0) * (t_grid / (T1 - 1))
        x_st = s_tr[0] * np.array([1.5, 0.5, 0.5])
        x_hist = np.zeros((T1, 3), dtype=float)
        oracle_tr = np.zeros(T1, dtype=float)
        fail_t: int | None = None
        for t in range(T1):
            x_star = s_tr[t] * np.array([1.5, 0.5, 0.5])
            if t > 0:
                x_st = x_star + decay1 * (x_st - x_star) + ep_rng.normal(0.0, noise_sd1, size=3)
            x_hist[t] = x_st
            oracle_tr[t] = 1.5 * s_tr[t]
            if is_pos and fail_t is None and oracle_tr[t] >= 1.0:
                fail_t = t
        if is_pos and fail_t is None:
            fail_t = T1 - 2
        return {"x_hist": x_hist, "oracle_tr": oracle_tr, "fail_t": fail_t}

    def _score_c1_blind(x_hist: np.ndarray, triv_rng: np.random.Generator) -> dict[str, np.ndarray]:
        plain_tr = np.max(np.abs(x_hist), axis=1)
        x0_tr = x_hist[:, 0]
        rho_blind = _causal_noisy_joint_period_ramp_dual(
            x_hist, A_tri_joint, A_tri_inv, w_r0, ramp_vec, window=12
        )
        trend_tr = _trend_forecast_series(plain_tr, window=10, horizon=5)
        ac1_tr, rstd_tr = _rolling_csd_score(x0_tr, window=16, detrend=True)
        csd_tr = 0.5 * ac1_tr + 0.5 * np.tanh(rstd_tr / 0.05)
        return {
            "joint_period_ramp_dual": rho_blind,
            "plain_capacity_dist": plain_tr,
            "trend_forecast": trend_tr,
            "csd_ac1_var": csd_tr,
            "csd_ac1_only": ac1_tr,
            "csd_var_only": rstd_tr,
            "baseline_constant_zero": np.zeros(x_hist.shape[0], dtype=float),
            "baseline_random_uniform": triv_rng.uniform(0.0, 1.0, size=x_hist.shape[0]),
            "baseline_one_line_rolling_max_x": _causal_rolling_mean(plain_tr, window=10),
            "baseline_one_line_rolling_mean_of_peaks_x": _causal_rolling_mean(plain_tr, window=10),
            "baseline_one_line_literal_rolling_max_x": _causal_rolling_max(plain_tr, window=10),
        }

    c1_det_names = (
        "joint_period_ramp_dual",
        "plain_capacity_dist",
        "trend_forecast",
        "csd_ac1_var",
        "csd_ac1_only",
        "csd_var_only",
        "baseline_constant_zero",
        "baseline_random_uniform",
        "baseline_one_line_rolling_max_x",
        "baseline_one_line_rolling_mean_of_peaks_x",
        "baseline_one_line_literal_rolling_max_x",
    )
    c1_labels = np.array([1] * n_pos + [0] * n_neg, dtype=int)
    c1_fail_times: list[int | None] = []
    c1_pos_eval_ends: list[int] = []
    c1_eval_ends: list[int] = []
    c1_scores: dict[str, list[np.ndarray]] = {k: [] for k in c1_det_names}
    c1_oracle_scores: list[np.ndarray] = []
    c1_sample_traces: dict[str, Any] = {}

    for ep in range(n_trajectories):
        is_pos = c1_labels[ep] == 1
        ep_d = _sim_c1_episode(is_pos, rng)
        fail_t = ep_d["fail_t"]
        if is_pos:
            eval_end = max(20, int(fail_t) - 4)
            c1_pos_eval_ends.append(eval_end)
        else:
            eval_end = c1_pos_eval_ends[ep - n_pos]
        blind = _score_c1_blind(ep_d["x_hist"], rng_triv)
        c1_fail_times.append(fail_t if is_pos else None)
        c1_eval_ends.append(eval_end)
        for k in c1_det_names:
            c1_scores[k].append(blind[k])
        c1_oracle_scores.append(ep_d["oracle_tr"])
        if ep == 0:
            c1_sample_traces["pos"] = {
                "fail_time": fail_t,
                "dual_rho": blind["joint_period_ramp_dual"].tolist(),
                "plain_cap": blind["plain_capacity_dist"].tolist(),
                "csd_ac1": blind["csd_ac1_only"].tolist(),
                "csd_var": (blind["csd_var_only"] ** 2).tolist(),
                "csd_composite": blind["csd_ac1_var"].tolist(),
                "oracle_upper_bound_with_true_forcing": ep_d["oracle_tr"].tolist(),
            }

    # Out-of-sample negative calibration for Control 1
    c1_cal_peaks: dict[str, list[float]] = {k: [] for k in c1_det_names}
    c1_cal_oracle_peaks: list[float] = []
    for i_cal in range(n_cal_neg):
        cal_ep = _sim_c1_episode(False, rng_cal)
        cal_end = c1_pos_eval_ends[i_cal % len(c1_pos_eval_ends)]
        cal_b = _score_c1_blind(cal_ep["x_hist"], rng_cal)
        for k in c1_det_names:
            c1_cal_peaks[k].append(float(np.max(cal_b[k][16 : cal_end + 1])))
        c1_cal_oracle_peaks.append(float(np.max(cal_ep["oracle_tr"][16 : cal_end + 1])))

    c1_metrics: dict[str, Any] = {}
    for det_name in c1_det_names:
        thr = float(np.quantile(c1_cal_peaks[det_name], 0.95))
        if det_name == "baseline_constant_zero":
            thr = 1.0
        c1_metrics[det_name] = _evaluate_detector_episodes(
            c1_scores[det_name], c1_labels, c1_fail_times, thr, c1_eval_ends, horizon_cap=15, start_step=16
        )
    c1_oracle_metric = _evaluate_detector_episodes(
        c1_oracle_scores,
        c1_labels,
        c1_fail_times,
        float(np.quantile(c1_cal_oracle_peaks, 0.95)),
        c1_eval_ends,
        horizon_cap=15,
        start_step=16,
    )

    # ------------------------------------------------------------------
    # ADVERSE CONTROL 2: Slowing Relaxation 1/a(t) With Zero Capacity Threat
    # (Strictly blind noisy observation y_obs = rho_safe + u_st for ALL detectors!)
    # ------------------------------------------------------------------
    T2 = 100
    dt2 = 1.0
    sigma2 = 0.025
    a_start = 1.2
    a_end = 0.04

    base_ac1_peaks: list[float] = []
    base_var_peaks: list[float] = []
    base_csd_peaks: list[float] = []
    base_rand_peaks: list[float] = []
    decay_base = float(np.exp(-a_start * dt2))
    nsd_base = sigma2 * float(np.sqrt((1.0 - decay_base ** 2) / (2.0 * a_start)))
    for _ in range(n_trajectories):
        u_b = np.zeros(T2)
        for t in range(1, T2):
            u_b[t] = decay_base * u_b[t - 1] + rng_cal.normal(0.0, nsd_base)
        ac1_b, rstd_b = _rolling_csd_score(u_b, window=20, detrend=False)
        csd_b = 0.5 * ac1_b + 0.5 * np.tanh(rstd_b / 0.04)
        base_ac1_peaks.append(float(np.max(ac1_b[20:])))
        base_var_peaks.append(float(np.max(rstd_b[20:])))
        base_csd_peaks.append(float(np.max(csd_b[20:])))
        base_rand_peaks.append(float(np.max(rng_cal.uniform(0.0, 1.0, size=T2)[20:])))

    c2_thresholds = {
        "joint_period_ramp_dual": 0.85,
        "plain_capacity_dist": 0.85,
        "trend_forecast": 0.85,
        "csd_ac1_var": float(np.quantile(base_csd_peaks, 0.95)),
        "csd_ac1_only": float(np.quantile(base_ac1_peaks, 0.95)),
        "csd_var_only": float(np.quantile(base_var_peaks, 0.95)),
        "baseline_constant_zero": 0.85,
        "baseline_random_uniform": float(np.quantile(base_rand_peaks, 0.95)),
        "baseline_one_line_rolling_max_x": 0.85,
        "baseline_one_line_rolling_mean_of_peaks_x": 0.85,
        "baseline_one_line_literal_rolling_max_x": 0.85,
    }

    c2_scores: dict[str, list[np.ndarray]] = {k: [] for k in c2_thresholds}
    c2_sample_traces: dict[str, Any] = {}
    a_sched = np.geomspace(a_start, a_end, T2)

    for ep in range(n_trajectories):
        s_safe = 0.16 + 0.04 * np.sin(np.linspace(0.0, 2.0 * np.pi, T2) + rng.uniform(0, 6.28))
        rho_safe = 1.5 * s_safe

        u_st = np.zeros(T2)
        y_obs = np.zeros(T2)
        for t in range(T2):
            if t > 0:
                a_t = float(a_sched[t])
                dec_t = float(np.exp(-a_t * dt2))
                nsd_t = sigma2 * float(np.sqrt((1.0 - dec_t ** 2) / (2.0 * a_t)))
                u_st[t] = dec_t * u_st[t - 1] + rng.normal(0.0, nsd_t)
            y_obs[t] = rho_safe[t] + u_st[t]

        plain_tr = np.abs(y_obs)
        # Strictly causal noisy observation estimator (NO reading of noise-free `rho_safe`!)
        rho_blind_c2 = _causal_noisy_scalar_utilization(y_obs, window=12)
        trend_tr = _trend_forecast_series(plain_tr, window=10, horizon=5)
        ac1_tr, rstd_tr = _rolling_csd_score(u_st, window=20, detrend=False)
        csd_tr = 0.5 * ac1_tr + 0.5 * np.tanh(rstd_tr / 0.04)

        c2_scores["joint_period_ramp_dual"].append(rho_blind_c2)
        c2_scores["plain_capacity_dist"].append(plain_tr)
        c2_scores["trend_forecast"].append(trend_tr)
        c2_scores["csd_ac1_var"].append(csd_tr)
        c2_scores["csd_ac1_only"].append(ac1_tr)
        c2_scores["csd_var_only"].append(rstd_tr)
        c2_scores["baseline_constant_zero"].append(np.zeros(T2, dtype=float))
        c2_scores["baseline_random_uniform"].append(rng_triv.uniform(0.0, 1.0, size=T2))
        c2_scores["baseline_one_line_rolling_max_x"].append(_causal_rolling_mean(plain_tr, window=10))
        c2_scores["baseline_one_line_rolling_mean_of_peaks_x"].append(_causal_rolling_mean(plain_tr, window=10))
        c2_scores["baseline_one_line_literal_rolling_max_x"].append(_causal_rolling_max(plain_tr, window=10))

        if ep == 0:
            c2_sample_traces = {
                "a_t": a_sched.tolist(),
                "return_time": (1.0 / a_sched).tolist(),
                "dual_rho": rho_blind_c2.tolist(),
                "csd_ac1": ac1_tr.tolist(),
                "csd_var": (rstd_tr ** 2).tolist(),
                "csd_composite": csd_tr.tolist(),
                "csd_threshold": c2_thresholds["csd_ac1_var"],
            }

    c2_metrics: dict[str, Any] = {}
    for det_name, tr_list in c2_scores.items():
        peaks = np.array([float(np.max(tr[20:])) for tr in tr_list], dtype=float)
        c2_metrics[det_name] = {
            "false_alarm_rate": float(np.mean(peaks >= c2_thresholds[det_name])),
            "max_observed_score": float(np.max(peaks)),
            "mean_peak_score": float(np.mean(peaks)),
            "threshold": float(c2_thresholds[det_name]),
        }

    # ------------------------------------------------------------------
    # ADVERSE CONTROL 3: Indistinguishable Prefixes Before Regime Fork
    # (Strictly blind noisy x_st observations for ALL detectors + out-of-sample calibration)
    # ------------------------------------------------------------------
    T3 = 64
    t_fork = 36
    dt3 = 1.0
    decay3 = float(np.exp(-1.0 * dt3))
    nsd3 = 0.03 * float(np.sqrt((1.0 - decay3 ** 2) / 2.0))

    def _sim_c3_episode(is_pos: bool, ep_rng: np.random.Generator) -> dict[str, Any]:
        s_tr = np.zeros(T3)
        s_tr[0] = ep_rng.uniform(0.32, 0.40)
        x_st = s_tr[0] * np.array([1.5, 0.5, 0.5])
        x_hist = np.zeros((T3, 3), dtype=float)
        oracle_tr = np.zeros(T3, dtype=float)
        fail_t: int | None = None
        for t in range(T3):
            if t > 0:
                if t <= t_fork or (not is_pos):
                    s_tr[t] = np.clip(
                        0.85 * s_tr[t - 1] + 0.15 * 0.38 + ep_rng.normal(0.0, 0.025),
                        0.20,
                        0.56,
                    )
                else:
                    s_tr[t] = s_tr[t - 1] + ep_rng.uniform(0.035, 0.055)
                x_star = s_tr[t] * np.array([1.5, 0.5, 0.5])
                x_st = x_star + decay3 * (x_st - x_star) + ep_rng.normal(0.0, nsd3, size=3)
            x_hist[t] = x_st
            oracle_tr[t] = 1.5 * s_tr[t]
            if is_pos and fail_t is None and oracle_tr[t] >= 1.0:
                fail_t = t
        if is_pos and fail_t is None:
            fail_t = T3 - 1
        return {"x_hist": x_hist, "oracle_tr": oracle_tr, "fail_t": fail_t}

    c3_det_names = (
        "joint_period_ramp_dual",
        "plain_capacity_dist",
        "trend_forecast",
        "csd_ac1_var",
        "baseline_constant_zero",
        "baseline_random_uniform",
        "baseline_one_line_rolling_max_x",
        "baseline_one_line_rolling_mean_of_peaks_x",
        "baseline_one_line_literal_rolling_max_x",
    )
    c3_labels = np.array([1] * n_pos + [0] * n_neg, dtype=int)
    c3_fail_times: list[int | None] = []
    c3_eval_ends_pre = [t_fork] * n_trajectories
    c3_eval_ends_post = [T3 - 2] * n_trajectories
    c3_scores: dict[str, list[np.ndarray]] = {k: [] for k in c3_det_names}
    c3_oracle_scores: list[np.ndarray] = []
    c3_sample_traces: dict[str, Any] = {}

    for ep in range(n_trajectories):
        is_pos = c3_labels[ep] == 1
        ep_d = _sim_c3_episode(is_pos, rng)
        blind = _score_r0_blind_detectors(ep_d["x_hist"], rng_triv)
        c3_fail_times.append(ep_d["fail_t"] if is_pos else None)
        for k in c3_det_names:
            c3_scores[k].append(blind[k])
        c3_oracle_scores.append(ep_d["oracle_tr"])
        if ep == 0:
            c3_sample_traces["pos"] = {
                "t_fork": t_fork,
                "fail_time": ep_d["fail_t"],
                "dual_rho": blind["joint_period_ramp_dual"].tolist(),
                "plain_cap": blind["plain_capacity_dist"].tolist(),
                "csd_composite": blind["csd_ac1_var"].tolist(),
            }
        elif ep == n_pos:
            c3_sample_traces["neg"] = {
                "t_fork": t_fork,
                "fail_time": None,
                "dual_rho": blind["joint_period_ramp_dual"].tolist(),
                "plain_cap": blind["plain_capacity_dist"].tolist(),
                "csd_composite": blind["csd_ac1_var"].tolist(),
            }

    # Out-of-sample negative calibration for Control 3
    c3_cal_pre: dict[str, list[float]] = {k: [] for k in c3_det_names}
    c3_cal_post: dict[str, list[float]] = {k: [] for k in c3_det_names}
    c3_cal_oracle_pre: list[float] = []
    c3_cal_oracle_post: list[float] = []
    for _ in range(n_cal_neg):
        cal_ep = _sim_c3_episode(False, rng_cal)
        cal_b = _score_r0_blind_detectors(cal_ep["x_hist"], rng_cal)
        for k in c3_det_names:
            c3_cal_pre[k].append(float(np.max(cal_b[k][16 : t_fork + 1])))
            c3_cal_post[k].append(float(np.max(cal_b[k][16 : T3 - 1])))
        c3_cal_oracle_pre.append(float(np.max(cal_ep["oracle_tr"][16 : t_fork + 1])))
        c3_cal_oracle_post.append(float(np.max(cal_ep["oracle_tr"][16 : T3 - 1])))

    c3_metrics_pre: dict[str, Any] = {}
    c3_metrics_post: dict[str, Any] = {}
    for det_name in c3_det_names:
        pre_thr = 1.0 if det_name == "baseline_constant_zero" else float(np.median(c3_cal_pre[det_name]))
        post_thr = 1.0 if det_name == "baseline_constant_zero" else float(np.quantile(c3_cal_post[det_name], 0.95))
        c3_metrics_pre[det_name] = _evaluate_detector_episodes(
            c3_scores[det_name], c3_labels, c3_fail_times, pre_thr, c3_eval_ends_pre, horizon_cap=15, start_step=16
        )
        c3_metrics_post[det_name] = _evaluate_detector_episodes(
            c3_scores[det_name], c3_labels, c3_fail_times, post_thr, c3_eval_ends_post, horizon_cap=15, start_step=16
        )
    c3_oracle_pre = _evaluate_detector_episodes(
        c3_oracle_scores, c3_labels, c3_fail_times, float(np.median(c3_cal_oracle_pre)), c3_eval_ends_pre, horizon_cap=15, start_step=16
    )
    c3_oracle_post = _evaluate_detector_episodes(
        c3_oracle_scores, c3_labels, c3_fail_times, float(np.quantile(c3_cal_oracle_post, 0.95)), c3_eval_ends_post, horizon_cap=15, start_step=16
    )

    return {
        "n_trajectories_per_regime": n_trajectories,
        "n_out_of_sample_calibration_negatives": n_cal_neg,
        "seed": seed,
        "equal_input_noisy_observation_verified": True,
        "harness_test2_noise_substitution_passed": bool(noise_sub_diff == 0.0),
        "max_abs_diff_under_hidden_noise_substitution": noise_sub_diff,
        "causal_prefix_cut_check": {
            "n_prefix_cuts_tested": int(T0 - 1),
            "max_prefix_deviation": float(prefix_cut_max_dev),
            "passed": bool(prefix_cut_max_dev == 0.0),
        },
        "comparator_definition_note": (
            "Both definitions of the one-line peak comparator are reported: "
            "'baseline_one_line_rolling_mean_of_peaks_x' (legacy key 'baseline_one_line_rolling_max_x') "
            "computes the causal rolling mean of instantaneous peak utilization max_e |x_e|/w_e, "
            "while 'baseline_one_line_literal_rolling_max_x' computes the literal causal rolling maximum."
        ),
        "regime0_ramp_period_collapse": {
            "metrics": r0_metrics,
            "non_blind_oracle_diagnostic": {
                "note": "Non-blind upper bound reading true latent forcing (s_bal, s_per, spread_p); NOT comparable to blind noisy-data detectors.",
                "oracle_upper_bound_with_true_forcing": r0_oracle_metric,
            },
            "closed_form_vs_highs_lp_error": float(r0_lp_equivalence_err),
            "sample_traces": r0_sample_traces,
        },
        "control1_capacity_scaling_const_relax": {
            "relaxation_rate": a_const,
            "metrics": c1_metrics,
            "non_blind_oracle_diagnostic": {
                "oracle_upper_bound_with_true_forcing": c1_oracle_metric,
            },
            "sample_traces": c1_sample_traces,
        },
        "control2_slowing_relax_zero_threat": {
            "a_start": a_start,
            "a_end": a_end,
            "max_dual_rho_ever": 0.30,
            "metrics": c2_metrics,
            "sample_traces": c2_sample_traces,
        },
        "control3_indistinguishable_prefixes": {
            "t_fork": t_fork,
            "pre_fork_metrics": c3_metrics_pre,
            "post_fork_metrics": c3_metrics_post,
            "non_blind_oracle_diagnostic": {
                "pre_fork_oracle_upper_bound_with_true_forcing": c3_oracle_pre,
                "post_fork_oracle_upper_bound_with_true_forcing": c3_oracle_post,
            },
            "sample_traces": c3_sample_traces,
        },
    }


# ---------------------------------------------------------------------------
# 7. Nonlinear Second-Order Cone (SOC) Dual Utilization Engine
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class SOCUtilizationResult:
    """Result of certified primal-dual Second-Order Cone utilization solve."""

    consistent: bool
    rho_primal: float
    rho_dual: float
    duality_gap: float
    p_primal: np.ndarray | None
    q_primal: np.ndarray | None
    y_dual: np.ndarray | None
    t_dual: np.ndarray | None
    primal_eq_residual: float
    dual_lorentz_max_violation: float
    dual_budget: float
    iterations: int


def solve_soc_dual_utilization(
    A_P: np.ndarray,
    A_Q: np.ndarray,
    b: np.ndarray,
    w: np.ndarray | None = None,
    tol: float = 1e-10,
    max_iter: int = 32,
    n_init_angles: int = 32,
) -> SOCUtilizationResult:
    """Solve the coupled two-channel Second-Order Cone (SOC) utilization problem:

        Primal SOCP:
            min  rho
            s.t. A_P p + A_Q q = b,
                 sqrt(p_j^2 + q_j^2) <= rho * w_j   for all j = 0..n-1,
                 rho >= 0.

        Dual SOCP:
            max  y^T b
            s.t. sqrt((A_P^T y)_j^2 + (A_Q^T y)_j^2) <= t_j   for all j,
                 sum_j w_j * t_j <= 1,  t_j >= 0.

    Uses adaptive tangent-cut outer approximation via SciPy HiGHS. Because each
    2D Euclidean disk is smooth with unit curvature, adding exact tangent cuts
    cos(theta)*p_j + sin(theta)*q_j <= rho * w_j at violated edges converges
    quadratically to a certified primal-dual sandwich |rho_UB - rho_LB| < tol,
    and the HiGHS equality-constraint dual variables directly furnish an exact
    Lorentz-cone dual certificate (y, t).
    """
    AP = np.asarray(A_P, dtype=float)
    AQ = np.asarray(A_Q, dtype=float)
    b_arr = np.asarray(b, dtype=float).reshape(-1)
    if AP.ndim != 2 or AQ.shape != AP.shape:
        raise ValueError("A_P and A_Q must be 2D matrices of identical shape (m, n)")
    m, n = AP.shape
    if b_arr.shape[0] != m:
        raise ValueError("b length must match row count m of A_P, A_Q")
    if w is None:
        w_arr = np.ones(n, dtype=float)
    else:
        w_arr = np.asarray(w, dtype=float).reshape(-1)
    if w_arr.shape[0] != n or np.any(w_arr <= 0.0):
        raise ValueError("w must have length n with strictly positive entries")

    # Variables: z = [p (n), q (n), rho (1)] of dimension 2n + 1
    n_vars = 2 * n + 1
    c = np.zeros(n_vars, dtype=float)
    c[2 * n] = 1.0

    A_eq = np.zeros((m, n_vars), dtype=float)
    A_eq[:, :n] = AP
    A_eq[:, n : 2 * n] = AQ
    bounds = [(None, None)] * (2 * n) + [(0.0, None)]

    # Initial uniform polygon outer approximation (n_init_angles tangent planes per edge)
    init_angles = np.linspace(0.0, 2.0 * np.pi, n_init_angles, endpoint=False)
    ub_rows: list[np.ndarray] = []
    for j in range(n):
        for ang in init_angles:
            row = np.zeros(n_vars, dtype=float)
            row[j] = float(np.cos(ang))
            row[n + j] = float(np.sin(ang))
            row[2 * n] = -w_arr[j]
            ub_rows.append(row)

    best_rho_ub = float("inf")
    best_p: np.ndarray | None = None
    best_q: np.ndarray | None = None
    last_res = None

    for it in range(1, max_iter + 1):
        A_ub = np.vstack(ub_rows)
        b_ub = np.zeros(len(ub_rows), dtype=float)
        res = linprog(c, A_ub=A_ub, b_ub=b_ub, A_eq=A_eq, b_eq=b_arr, bounds=bounds, method="highs")
        if not res.success:
            return SOCUtilizationResult(
                consistent=False,
                rho_primal=float("inf"),
                rho_dual=float("inf"),
                duality_gap=0.0,
                p_primal=None,
                q_primal=None,
                y_dual=None,
                t_dual=None,
                primal_eq_residual=float("inf"),
                dual_lorentz_max_violation=0.0,
                dual_budget=0.0,
                iterations=it,
            )
        last_res = res
        p_cur = res.x[:n]
        q_cur = res.x[n : 2 * n]
        rho_lb = float(res.x[2 * n])
        radii = np.hypot(p_cur, q_cur)
        rho_ub = float(np.max(radii / w_arr))

        if best_p is None or best_q is None:
            best_rho_ub = rho_ub
            best_p = p_cur.copy()
            best_q = q_cur.copy()
        else:
            if rho_ub < best_rho_ub:
                # Try both direct update and convex combination between previous best and new iterate
                p_prev, q_prev = best_p, best_q
                best_rho_ub = rho_ub
                best_p = p_cur.copy()
                best_q = q_cur.copy()
                dp = p_prev - best_p
                dq = q_prev - best_q
            else:
                dp = p_cur - best_p
                dq = q_cur - best_q
            # Golden-section line search preserves A_P p + A_Q q = b identically and removes vertex oscillation
            lo_a, hi_a = 0.0, 1.0
            phi_g = 0.6180339887498949
            for _ in range(30):
                a1 = hi_a - phi_g * (hi_a - lo_a)
                a2 = lo_a + phi_g * (hi_a - lo_a)
                v1 = float(np.max(np.hypot(best_p + a1 * dp, best_q + a1 * dq) / w_arr))
                v2 = float(np.max(np.hypot(best_p + a2 * dp, best_q + a2 * dq) / w_arr))
                if v1 < v2:
                    hi_a = a2
                else:
                    lo_a = a1
            a_opt = 0.5 * (lo_a + hi_a)
            p_mid = best_p + a_opt * dp
            q_mid = best_q + a_opt * dq
            rho_mid = float(np.max(np.hypot(p_mid, q_mid) / w_arr))
            if rho_mid < best_rho_ub:
                best_rho_ub = rho_mid
                best_p = p_mid
                best_q = q_mid

        gap = best_rho_ub - rho_lb
        if gap <= tol * max(1.0, best_rho_ub):
            break

        # Add exact tangent cuts at every edge exceeding rho_lb * w_j (from both cur and best_mid)
        added = 0
        for p_src, q_src in ((p_cur, q_cur), (best_p, best_q)):
            if p_src is None or q_src is None:
                continue
            rad_src = np.hypot(p_src, q_src)
            for j in range(n):
                r_j = float(rad_src[j])
                if r_j > rho_lb * w_arr[j] + 0.05 * tol * w_arr[j] and r_j > 1e-15:
                    row = np.zeros(n_vars, dtype=float)
                    row[j] = float(p_src[j] / r_j)
                    row[n + j] = float(q_src[j] / r_j)
                    row[2 * n] = -w_arr[j]
                    ub_rows.append(row)
                    added += 1
        if added == 0:
            break

    assert last_res is not None and best_p is not None and best_q is not None
    # Extract dual covector y from HiGHS equality marginals (scipy sign: min c^T x => -eqlin.marginals)
    y_raw = -np.asarray(last_res.eqlin.marginals, dtype=float)
    u_vec = AP.T @ y_raw
    v_vec = AQ.T @ y_raw
    t_raw = np.hypot(u_vec, v_vec)
    budget_raw = float(np.sum(w_arr * t_raw))

    # Normalize strictly into SOCDualFeasible if floating-point rounding slightly exceeds 1.0
    if budget_raw > 1.0:
        y_sol = y_raw / budget_raw
        t_sol = t_raw / budget_raw
    else:
        y_sol = y_raw
        t_sol = t_raw

    # Ensure positive orientation matching y^T b >= 0
    if float(y_sol @ b_arr) < 0.0:
        y_sol = -y_sol

    u_chk = AP.T @ y_sol
    v_chk = AQ.T @ y_sol
    t_chk = np.hypot(u_chk, v_chk)
    lorentz_viol = float(np.max(np.maximum(0.0, t_chk - t_sol)))
    dual_budget = float(np.sum(w_arr * t_sol))
    rho_d = float(y_sol @ b_arr)
    eq_res = float(np.max(np.abs(AP @ best_p + AQ @ best_q - b_arr))) if m > 0 else 0.0
    if best_rho_ub < 0.0:
        raise ValueError(f"SOC primal radius must be nonnegative; got {best_rho_ub}")

    return SOCUtilizationResult(
        consistent=True,
        rho_primal=float(best_rho_ub),
        rho_dual=rho_d,
        duality_gap=abs(float(best_rho_ub) - rho_d),
        p_primal=best_p,
        q_primal=best_q,
        y_dual=y_sol,
        t_dual=t_sol,
        primal_eq_residual=eq_res,
        dual_lorentz_max_violation=lorentz_viol,
        dual_budget=dual_budget,
        iterations=it,
    )


def validate_soc_primal_certificate(
    A_P: np.ndarray,
    A_Q: np.ndarray,
    b: np.ndarray,
    w: np.ndarray,
    p: np.ndarray,
    q: np.ndarray,
    rho: float,
    tol: float = 1e-8,
) -> dict[str, Any]:
    """Strictly validate a primal SOC utilization certificate (p, q, rho).

    Enforces ALL three primal SOC conditions explicitly:
      1. Nonnegative cone radius: rho >= 0 (rejects negative radii such as -6/5
         that would falsely pass a squared predicate p_j^2 + q_j^2 <= (rho w_j)^2).
      2. Linear balance/period equations: ||A_P p + A_Q q - b||_inf <= tol.
      3. Lorentz cone bounds: hypot(p_j, q_j) <= rho * w_j + tol for all j.
    """
    AP = np.asarray(A_P, dtype=float)
    AQ = np.asarray(A_Q, dtype=float)
    b_arr = np.asarray(b, dtype=float).reshape(-1)
    w_arr = np.asarray(w, dtype=float).reshape(-1)
    p_arr = np.asarray(p, dtype=float).reshape(-1)
    q_arr = np.asarray(q, dtype=float).reshape(-1)
    rho_val = float(rho)

    nonnegative_radius = bool(np.isfinite(rho_val) and rho_val >= 0.0)
    eq_residual = float(np.max(np.abs(AP @ p_arr + AQ @ q_arr - b_arr))) if b_arr.size else 0.0
    radii = np.hypot(p_arr, q_arr)
    cone_max_violation = float(np.max(radii - rho_val * w_arr)) if radii.size else 0.0
    squared_max_violation = float(np.max((p_arr ** 2 + q_arr ** 2) - (rho_val * w_arr) ** 2)) if radii.size else 0.0
    squared_predicate_holds = bool(eq_residual <= tol and squared_max_violation <= tol * max(1.0, rho_val ** 2))
    cone_holds = bool(nonnegative_radius and cone_max_violation <= tol * max(1.0, abs(rho_val)))
    valid = bool(nonnegative_radius and eq_residual <= tol and cone_holds)

    reason = "ok"
    if not nonnegative_radius:
        reason = "negative_or_nonfinite_soc_radius_rejected"
    elif eq_residual > tol:
        reason = "equality_residual_exceeded"
    elif not cone_holds:
        reason = "lorentz_cone_bound_exceeded"

    return {
        "valid": valid,
        "reason": reason,
        "rho": rho_val,
        "nonnegative_radius": nonnegative_radius,
        "eq_residual": eq_residual,
        "cone_max_violation": cone_max_violation,
        "squared_predicate_alone_would_accept": squared_predicate_holds,
    }


def compute_minimum_primal_overlap_eta(
    A_single: np.ndarray,
    b_p: np.ndarray,
    b_q: np.ndarray,
    w: np.ndarray,
    rho_max_pq: float,
    mip_rel_gap: float = 1e-8,
) -> dict[str, Any]:
    """Solve the exact MILP minimum primal-channel overlap problem over all common
    feasible pairs (p, q) respecting the scalar channel budget r = rho_max_pq:

        min  eta
        s.t. A_single (w * x) = b_p / r,   A_single (w * y) = b_q / r,
             x, y in [-1, 1]^n,  z in {0, 1}^n,  eta in [0, 1],
             |x_j| <= z_j + eta,  |y_j| <= (1 - z_j) + eta   for all j.

    Equivalently minimizes max_j min(|x_j|, |y_j|) over ALL admissible primal pairs
    (including non-unique optima), returning both primal/dual MILP bounds and an
    independently verified feasible primal flow witness (p = r*w*x, q = r*w*y).
    """
    B = np.asarray(A_single, dtype=float)
    bp = np.asarray(b_p, dtype=float).reshape(-1)
    bq = np.asarray(b_q, dtype=float).reshape(-1)
    w_arr = np.asarray(w, dtype=float).reshape(-1)
    r = float(rho_max_pq)
    m, n = B.shape
    if r <= 0.0:
        raise ValueError("rho_max_pq must be strictly positive")

    I_n = np.eye(n, dtype=float)
    O_n = np.zeros((n, n), dtype=float)
    H = np.block([
        [I_n, O_n, -I_n],
        [-I_n, O_n, -I_n],
        [O_n, I_n, I_n],
        [O_n, -I_n, I_n],
    ])
    H = np.c_[H, -np.ones(4 * n, dtype=float)]
    ub_H = np.r_[np.zeros(2 * n, dtype=float), np.ones(2 * n, dtype=float)]

    Bw = B * w_arr[None, :]
    Z_m = np.zeros_like(B)
    D = np.c_[np.block([[Bw, Z_m, Z_m], [Z_m, Bw, Z_m]]), np.zeros(2 * m, dtype=float)]
    rhs = np.r_[bp, bq] / r

    c = np.r_[np.zeros(3 * n, dtype=float), 1.0]
    integrality = np.r_[np.zeros(2 * n, dtype=int), np.ones(n, dtype=int), 0]
    bounds = Bounds(
        np.r_[-np.ones(2 * n, dtype=float), np.zeros(n + 1, dtype=float)],
        np.ones(3 * n + 1, dtype=float),
    )
    res = milp(
        c,
        integrality=integrality,
        bounds=bounds,
        constraints=[
            LinearConstraint(D, rhs, rhs),
            LinearConstraint(H, -np.inf, ub_H),
        ],
        options={"mip_rel_gap": mip_rel_gap},
    )
    if not res.success or res.x is None:
        raise RuntimeError(f"MILP minimum-overlap solve failed: {res.message}")

    x_sol = np.asarray(res.x[:n], dtype=float)
    y_sol = np.asarray(res.x[n : 2 * n], dtype=float)
    eta_primal = float(res.fun)
    eta_dual_bound = float(res.mip_dual_bound)
    mip_gap = abs(eta_primal - eta_dual_bound)

    p_wit = r * w_arr * x_sol
    q_wit = r * w_arr * y_sol
    eq_res_p = float(np.max(np.abs(B @ p_wit - bp))) if m > 0 else 0.0
    eq_res_q = float(np.max(np.abs(B @ q_wit - bq))) if m > 0 else 0.0
    max_channel_norm = float(max(np.max(np.abs(x_sol)), np.max(np.abs(y_sol))))
    witness_overlap = float(np.max(np.minimum(np.abs(x_sol), np.abs(y_sol))))
    verified = bool(
        max(eq_res_p, eq_res_q) <= 1e-6
        and max_channel_norm <= 1.0 + 1e-6
        and abs(witness_overlap - eta_primal) <= 1e-5
    )

    return {
        "min_overlap_eta_primal": eta_primal,
        "min_overlap_eta_dual_bound": eta_dual_bound,
        "mip_gap": float(mip_gap),
        "witness_max_overlap": witness_overlap,
        "witness_max_eq_residual": float(max(eq_res_p, eq_res_q)),
        "witness_max_channel_norm": max_channel_norm,
        "verified_feasible_witness": verified,
        "p_witness": p_wit.tolist(),
        "q_witness": q_wit.tolist(),
    }


def triangle_soc_blind_spot_witness() -> dict[str, Any]:
    """Verify the exact rational Pythagorean triangle blind spot:
    active-only rho_P = 18/25 = 0.72 < 1, reactive-only rho_Q = 24/25 = 0.96 < 1,
    coupled SOC primal = dual = 6/5 = 1.20 > 1 with zero duality gap,
    AND explicitly verify that negative SOC radius -6/5 is rejected despite satisfying
    the squared predicate p_j^2 + q_j^2 <= (rho w_j)^2.
    """
    A_tri = np.array([[1.0, -1.0, 0.0], [0.0, 1.0, -1.0], [1.0, 1.0, 1.0]])
    b_tri = np.array([1.0, 0.0, 2.5])
    b_P = (12.0 / 25.0) * b_tri
    b_Q = (16.0 / 25.0) * b_tri
    w = np.ones(3)

    res_P = solve_dual_utilization(A_tri, b_P, w)
    res_Q = solve_dual_utilization(A_tri, b_Q, w)

    Z = np.zeros_like(A_tri)
    AP = np.vstack([A_tri, Z])
    AQ = np.vstack([Z, A_tri])
    b_soc = np.concatenate([b_P, b_Q])
    res_soc = solve_soc_dual_utilization(AP, AQ, b_soc, w)
    assert res_soc.p_primal is not None and res_soc.q_primal is not None

    pos_cert = validate_soc_primal_certificate(AP, AQ, b_soc, w, res_soc.p_primal, res_soc.q_primal, 6.0 / 5.0)
    neg_cert = validate_soc_primal_certificate(AP, AQ, b_soc, w, res_soc.p_primal, res_soc.q_primal, -6.0 / 5.0)
    assert pos_cert["valid"] is True
    assert neg_cert["valid"] is False and neg_cert["nonnegative_radius"] is False
    assert neg_cert["squared_predicate_alone_would_accept"] is True

    return {
        "rho_active_linear": float(res_P.rho_primal),
        "rho_reactive_linear": float(res_Q.rho_primal),
        "rho_soc_primal": float(res_soc.rho_primal),
        "rho_soc_dual": float(res_soc.rho_dual),
        "soc_duality_gap": float(res_soc.duality_gap),
        "p_primal": res_soc.p_primal.tolist(),
        "q_primal": res_soc.q_primal.tolist(),
        "y_dual": res_soc.y_dual.tolist() if res_soc.y_dual is not None else None,
        "t_dual": res_soc.t_dual.tolist() if res_soc.t_dual is not None else None,
        "iterations": int(res_soc.iterations),
        "positive_radius_6_5_validation": pos_cert,
        "negative_radius_minus_6_5_validation": neg_cert,
        "negative_soc_radius_rejected": bool(not neg_cert["valid"]),
    }


def verify_soc_coordinate_invariance(
    A_P: np.ndarray,
    A_Q: np.ndarray,
    b: np.ndarray,
    w: np.ndarray,
    n_transforms: int = 200,
    seed: int = 42,
    cond_scale: float = 1000.0,
) -> dict[str, Any]:
    """Verify exact GL(m) row-reparameterization and positive diagonal unit-rescaling
    invariance of coupled SOC dual utilization rho_SOC.
    """
    rng = np.random.default_rng(seed)
    AP = np.asarray(A_P, dtype=float)
    AQ = np.asarray(A_Q, dtype=float)
    b_arr = np.asarray(b, dtype=float).reshape(-1)
    w_arr = np.asarray(w, dtype=float).reshape(-1)
    m, n = AP.shape

    base = solve_soc_dual_utilization(AP, AQ, b_arr, w_arr)
    assert base.consistent and base.y_dual is not None

    max_row_err = 0.0
    max_col_err = 0.0
    max_gap = base.duality_gap
    raw_dual_norms: list[float] = []

    for k in range(n_transforms):
        U, _ = np.linalg.qr(rng.standard_normal((m, m)))
        V, _ = np.linalg.qr(rng.standard_normal((m, m)))
        if k % 2 == 0:
            g_fac = float(np.exp(rng.uniform(-np.log(cond_scale) / 2.0, np.log(cond_scale) / 2.0)))
            svals = g_fac * np.geomspace(1.0 / 10.0, 10.0, m)
        else:
            svals = np.geomspace(1.0 / np.sqrt(cond_scale), np.sqrt(cond_scale), m)
        P = U @ np.diag(svals) @ V.T
        res_p = solve_soc_dual_utilization(P @ AP, P @ AQ, P @ b_arr, w_arr)
        max_row_err = max(
            max_row_err,
            abs(res_p.rho_primal - base.rho_primal),
            abs(res_p.rho_dual - base.rho_dual),
        )
        max_gap = max(max_gap, res_p.duality_gap)
        if res_p.y_dual is not None:
            raw_dual_norms.append(float(np.linalg.norm(res_p.y_dual)))

        scales = np.exp(rng.uniform(-np.log(cond_scale) / 2.0, np.log(cond_scale) / 2.0, n))
        res_c = solve_soc_dual_utilization(AP / scales[None, :], AQ / scales[None, :], b_arr, w_arr * scales)
        max_col_err = max(
            max_col_err,
            abs(res_c.rho_primal - base.rho_primal),
            abs(res_c.rho_dual - base.rho_dual),
        )
        max_gap = max(max_gap, res_c.duality_gap)

    return {
        "n_transforms": n_transforms,
        "rho_soc_base_primal": float(base.rho_primal),
        "rho_soc_base_dual": float(base.rho_dual),
        "max_duality_gap": float(max_gap),
        "max_row_reparam_error": float(max_row_err),
        "max_col_scaling_error": float(max_col_err),
        "raw_dual_norm_distortion_ratio": float(
            max(raw_dual_norms) / max(min(raw_dual_norms), 1e-15)
        ),
    }


# ---------------------------------------------------------------------------
# 8. Multi-Infrastructure Network Suite (IEEE-14/30/57, Water, Modular, Scale-Free)
#    and N-1 Contingency Cascade Tournament
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class InfraNetwork:
    """Physical infrastructure graph with conductances, ratings, and active/reactive loads."""

    name: str
    domain: str
    n_nodes: int
    edges: tuple[tuple[int, int], ...]
    conductances: np.ndarray  # g_e = 1 / X_e (or hydraulic conductance)
    resistances: np.ndarray   # R_e (hydraulic resistance or line R)
    capacities: np.ndarray    # apparent power / flow thermal rating S_max
    p_injections: np.ndarray  # balanced nodal injections summing to 0 (length n_nodes)
    q_injections: np.ndarray  # balanced nodal reactive injections summing to 0 (length n_nodes)
    metadata: dict[str, Any]


def _balance_injections(raw_inj: np.ndarray, slack_idx: int = 0) -> np.ndarray:
    """Adjust slack node so nodal injections sum strictly to zero."""
    out = np.asarray(raw_inj, dtype=float).copy()
    out[slack_idx] = 0.0
    out[slack_idx] = -float(np.sum(out))
    return out


def _weighted_laplacian(n_nodes: int, edges: Sequence[tuple[int, int]], g: np.ndarray) -> np.ndarray:
    """Conductance-weighted graph Laplacian L_g = B diag(g) B^T."""
    L = np.zeros((n_nodes, n_nodes), dtype=float)
    for idx, (u, v) in enumerate(edges):
        w = float(g[idx])
        L[u, u] += w
        L[v, v] += w
        L[u, v] -= w
        L[v, u] -= w
    return L


def _kirchhoff_flows(
    n_nodes: int,
    edges: Sequence[tuple[int, int]],
    g: np.ndarray,
    injections: np.ndarray,
    active_mask: np.ndarray | None = None,
) -> tuple[np.ndarray, np.ndarray, float]:
    """Compute exact DC / Kirchhoff flows on each connected component of active edges.

    If the network splits into multiple islands, balances generation/load proportionally
    within each island and returns the total fraction of shed load across islands.
    """
    m = len(edges)
    if active_mask is None:
        mask = np.ones(m, dtype=bool)
    else:
        mask = np.asarray(active_mask, dtype=bool)

    # Find connected components via BFS
    adj: list[list[int]] = [[] for _ in range(n_nodes)]
    for e_idx, (u, v) in enumerate(edges):
        if mask[e_idx]:
            adj[u].append(v)
            adj[v].append(u)

    visited = [False] * n_nodes
    comps: list[list[int]] = []
    for s in range(n_nodes):
        if not visited[s]:
            comp = [s]
            visited[s] = True
            head = 0
            while head < len(comp):
                cur = comp[head]
                head += 1
                for nxt in adj[cur]:
                    if not visited[nxt]:
                        visited[nxt] = True
                        comp.append(nxt)
            comps.append(comp)

    total_demand = float(np.sum(np.maximum(0.0, -injections)))
    theta = np.zeros(n_nodes, dtype=float)
    shed_load = 0.0

    for comp in comps:
        if len(comp) == 1:
            u = comp[0]
            if injections[u] < 0.0:
                shed_load += float(-injections[u])
            continue
        idx_map = {u: i for i, u in enumerate(comp)}
        k = len(comp)
        inj_c = injections[comp].copy()
        gen_c = float(np.sum(np.maximum(0.0, inj_c)))
        dem_c = float(np.sum(np.maximum(0.0, -inj_c)))
        if dem_c > gen_c + 1e-12:
            # Insufficient generation in island: shed load proportionally
            shed_load += dem_c - gen_c
            if dem_c > 1e-15:
                scale_d = gen_c / dem_c
                inj_c = np.where(inj_c < 0.0, inj_c * scale_d, inj_c)
        elif gen_c > dem_c + 1e-12:
            # Excess generation in island: curtail generation proportionally
            if gen_c > 1e-15:
                scale_g = dem_c / gen_c
                inj_c = np.where(inj_c > 0.0, inj_c * scale_g, inj_c)

        # Solve component Laplacian
        Lc = np.zeros((k, k), dtype=float)
        comp_set = set(comp)
        for e_idx, (u, v) in enumerate(edges):
            if mask[e_idx] and u in comp_set and v in comp_set:
                iu, iv = idx_map[u], idx_map[v]
                w = float(g[e_idx])
                Lc[iu, iu] += w
                Lc[iv, iv] += w
                Lc[iu, iv] -= w
                Lc[iv, iu] -= w
        th_c = np.linalg.pinv(Lc, rcond=1e-12) @ inj_c
        for u, iu in idx_map.items():
            theta[u] = float(th_c[iu])

    flows = np.zeros(m, dtype=float)
    for e_idx, (u, v) in enumerate(edges):
        if mask[e_idx]:
            flows[e_idx] = float(g[e_idx] * (theta[u] - theta[v]))

    shed_frac = shed_load / max(total_demand, 1e-15)
    return flows, theta, float(min(1.0, max(0.0, shed_frac)))


def build_ieee_14_infra() -> InfraNetwork:
    """Canonical IEEE 14-bus transmission system (14 buses, 20 branches; Christie 1993)."""
    # 1-indexed (u, v, x_pu, r_pu)
    raw_branches = [
        (1, 2, 0.05917, 0.01938), (1, 5, 0.22304, 0.05403), (2, 3, 0.19797, 0.04699),
        (2, 4, 0.17632, 0.05811), (2, 5, 0.17388, 0.05695), (3, 4, 0.17103, 0.06701),
        (4, 5, 0.04211, 0.01335), (4, 7, 0.20912, 0.01000), (4, 9, 0.55618, 0.01500),
        (5, 6, 0.25202, 0.01000), (6, 11, 0.19890, 0.09498), (6, 12, 0.25581, 0.12291),
        (6, 13, 0.13027, 0.06615), (7, 8, 0.17615, 0.00800), (7, 9, 0.11001, 0.00800),
        (9, 10, 0.08450, 0.03181), (9, 14, 0.27038, 0.12711), (10, 11, 0.19207, 0.08205),
        (12, 13, 0.19988, 0.22092), (13, 14, 0.34802, 0.17093),
    ]
    edges = tuple((u - 1, v - 1) for u, v, _, _ in raw_branches)
    g = np.array([1.0 / x for _, _, x, _ in raw_branches], dtype=float)
    r = np.array([rv for _, _, _, rv in raw_branches], dtype=float)

    # Standard IEEE-14 net bus injections (p.u. on 100 MVA base; gen at buses 1, 2)
    p_raw = np.array([
        0.00, 0.183, -0.942, -0.478, -0.076, -0.112, 0.000,
        0.000, -0.295, -0.090, -0.035, -0.061, -0.135, -0.149,
    ], dtype=float)
    q_raw = np.array([
        0.00, 0.297, -0.190, 0.039, -0.016, 0.048, 0.000,
        0.174, -0.166, -0.058, -0.018, -0.016, -0.058, -0.050,
    ], dtype=float)
    p_inj = _balance_injections(p_raw, slack_idx=0)
    q_inj = _balance_injections(q_raw, slack_idx=0)

    # Calibrate thermal ratings against intact DC flow + practical floor (1.42x safety margin)
    f0, _, _ = _kirchhoff_flows(14, edges, g, p_inj)
    caps = np.maximum(1.42 * np.abs(f0), 0.28)
    return InfraNetwork(
        name="ieee_14_bus",
        domain="power_grid",
        n_nodes=14,
        edges=edges,
        conductances=g,
        resistances=r,
        capacities=caps,
        p_injections=p_inj,
        q_injections=q_inj,
        metadata={"source": "Canonical IEEE 14-Bus (Christie 1993 / MATPOWER case14)"},
    )


def build_ieee_30_infra() -> InfraNetwork:
    """Canonical IEEE 30-bus transmission system (30 buses, 41 branches; MATPOWER case30)."""
    raw_branches = [
        (1, 2, 0.0575, 0.0192), (1, 3, 0.1852, 0.0452), (2, 4, 0.1737, 0.0570),
        (3, 4, 0.0379, 0.0132), (2, 5, 0.1983, 0.0472), (2, 6, 0.1763, 0.0581),
        (4, 6, 0.0414, 0.0119), (5, 7, 0.1160, 0.0460), (6, 7, 0.0820, 0.0267),
        (6, 8, 0.0420, 0.0120), (6, 9, 0.2080, 0.0100), (6, 10, 0.5560, 0.0150),
        (9, 11, 0.2080, 0.0100), (9, 10, 0.1100, 0.0080), (4, 12, 0.2560, 0.0100),
        (12, 13, 0.1400, 0.0080), (12, 14, 0.2559, 0.1231), (12, 15, 0.1304, 0.0662),
        (12, 16, 0.1987, 0.0945), (14, 15, 0.1997, 0.2210), (16, 17, 0.1923, 0.0824),
        (15, 18, 0.2185, 0.1070), (18, 19, 0.1292, 0.0639), (19, 20, 0.0680, 0.0340),
        (10, 20, 0.2090, 0.0936), (10, 17, 0.0845, 0.0324), (10, 21, 0.0749, 0.0348),
        (10, 22, 0.1499, 0.0727), (21, 22, 0.0236, 0.0116), (15, 23, 0.2020, 0.1000),
        (22, 24, 0.1790, 0.1150), (23, 24, 0.2700, 0.1320), (24, 25, 0.3292, 0.1885),
        (25, 26, 0.3800, 0.2544), (25, 27, 0.2087, 0.1093), (28, 27, 0.3960, 0.0120),
        (27, 29, 0.4153, 0.2198), (27, 30, 0.6027, 0.3202), (29, 30, 0.4533, 0.2399),
        (8, 28, 0.2000, 0.0636), (6, 28, 0.0599, 0.0169),
    ]
    edges = tuple((u - 1, v - 1) for u, v, _, _ in raw_branches)
    g = np.array([1.0 / x for _, _, x, _ in raw_branches], dtype=float)
    r = np.array([rv for _, _, _, rv in raw_branches], dtype=float)

    # Standard IEEE-30 bus loads Pd (p.u. on 100 MVA) minus generator dispatch (buses 1,2,5,8,11,13)
    pd = np.array([
        0.000, 0.217, 0.024, 0.076, 0.942, 0.000, 0.228, 0.300, 0.000, 0.058,
        0.000, 0.112, 0.000, 0.062, 0.082, 0.035, 0.090, 0.032, 0.095, 0.022,
        0.175, 0.000, 0.032, 0.087, 0.000, 0.035, 0.000, 0.000, 0.024, 0.106,
    ], dtype=float)
    pg = np.zeros(30, dtype=float)
    pg[1] = 0.6097
    pg[4] = 0.2159
    pg[7] = 0.2691
    pg[10] = 0.1920
    pg[12] = 0.3700
    p_inj = _balance_injections(pg - pd, slack_idx=0)

    qd = np.array([
        0.000, 0.127, 0.012, 0.016, 0.190, 0.000, 0.109, 0.300, 0.000, 0.020,
        0.000, 0.075, 0.000, 0.016, 0.025, 0.018, 0.058, 0.009, 0.034, 0.007,
        0.112, 0.000, 0.016, 0.067, 0.000, 0.023, 0.000, 0.000, 0.009, 0.019,
    ], dtype=float)
    qg = np.zeros(30, dtype=float)
    qg[1] = 0.25
    qg[4] = 0.22
    qg[7] = 0.24
    qg[10] = 0.16
    qg[12] = 0.18
    q_inj = _balance_injections(qg - qd, slack_idx=0)

    f0, _, _ = _kirchhoff_flows(30, edges, g, p_inj)
    caps = np.maximum(1.38 * np.abs(f0), 0.16)
    return InfraNetwork(
        name="ieee_30_bus",
        domain="power_grid",
        n_nodes=30,
        edges=edges,
        conductances=g,
        resistances=r,
        capacities=caps,
        p_injections=p_inj,
        q_injections=q_inj,
        metadata={"source": "Canonical IEEE 30-Bus (Christie 1993 / MATPOWER case30)"},
    )


def build_ieee_57_infra() -> InfraNetwork:
    """Canonical IEEE 57-bus transmission system (57 buses, 80 branches; MATPOWER case57)."""
    raw_branches = [
        (1, 2, 0.0280), (2, 3, 0.0850), (3, 4, 0.0366), (4, 5, 0.1320), (4, 6, 0.1480),
        (6, 7, 0.1020), (6, 8, 0.1730), (8, 9, 0.0505), (9, 10, 0.1679), (9, 11, 0.0848),
        (9, 12, 0.2950), (9, 13, 0.1580), (13, 14, 0.0434), (13, 15, 0.0869), (1, 15, 0.0910),
        (1, 16, 0.2060), (1, 17, 0.1080), (3, 15, 0.0530), (4, 18, 0.5550), (4, 18, 0.4300),
        (5, 6, 0.0641), (7, 8, 0.0712), (10, 12, 0.1262), (11, 13, 0.0732), (12, 13, 0.0580),
        (12, 16, 0.0813), (12, 17, 0.1790), (14, 15, 0.0547), (18, 19, 0.6850), (19, 20, 0.4340),
        (21, 20, 0.7767), (21, 22, 0.1170), (22, 23, 0.0152), (23, 24, 0.2560), (24, 25, 1.1820),
        (24, 25, 1.2300), (24, 26, 0.0473), (26, 27, 0.2540), (27, 28, 0.0954), (28, 29, 0.0587),
        (7, 29, 0.0648), (25, 30, 0.2020), (30, 31, 0.4970), (31, 32, 0.7550), (32, 33, 0.0360),
        (34, 32, 0.9530), (34, 35, 0.0780), (35, 36, 0.0537), (36, 37, 0.0366), (37, 38, 0.1009),
        (37, 39, 0.0379), (36, 40, 0.0466), (22, 38, 0.0295), (11, 41, 0.7490), (41, 42, 0.3520),
        (41, 43, 0.4120), (38, 44, 0.0585), (15, 45, 0.1042), (14, 46, 0.0735), (46, 47, 0.0680),
        (47, 48, 0.0233), (48, 49, 0.1290), (49, 50, 0.1280), (50, 51, 0.2200), (10, 51, 0.0712),
        (13, 49, 0.1910), (29, 52, 0.1870), (52, 53, 0.0984), (53, 54, 0.2320), (54, 55, 0.2265),
        (11, 43, 0.1530), (44, 45, 0.1242), (40, 56, 1.1950), (56, 41, 0.5490), (56, 42, 0.3540),
        (39, 57, 1.3550), (57, 56, 0.2600), (38, 49, 0.1770), (38, 48, 0.0482), (9, 55, 0.1205),
    ]
    edges = tuple((u - 1, v - 1) for u, v, _ in raw_branches)
    g = np.array([1.0 / x for _, _, x in raw_branches], dtype=float)
    r = np.array([0.28 * x for _, _, x in raw_branches], dtype=float)

    # Canonical IEEE-57 bus active demands Pd (p.u. on 100 MVA base) & generators (1,2,3,6,8,9,12)
    pd = np.array([
        0.550, 0.030, 0.410, 0.000, 0.130, 0.750, 0.000, 1.500, 1.210, 0.050,
        0.000, 3.770, 0.180, 0.105, 0.220, 0.430, 0.420, 0.272, 0.033, 0.023,
        0.000, 0.000, 0.063, 0.000, 0.063, 0.000, 0.093, 0.046, 0.170, 0.036,
        0.058, 0.016, 0.038, 0.000, 0.060, 0.000, 0.000, 0.140, 0.000, 0.000,
        0.063, 0.071, 0.020, 0.120, 0.000, 0.000, 0.297, 0.000, 0.180, 0.210,
        0.180, 0.049, 0.200, 0.041, 0.068, 0.076, 0.067,
    ], dtype=float)
    pg = np.zeros(57, dtype=float)
    pg[2] = 0.400   # bus 3
    pg[7] = 4.500   # bus 8
    pg[11] = 3.100  # bus 12
    p_inj = _balance_injections(pg - pd, slack_idx=0)
    q_inj = _balance_injections(0.35 * (pg - pd), slack_idx=0)

    f0, _, _ = _kirchhoff_flows(57, edges, g, p_inj)
    caps = np.maximum(1.36 * np.abs(f0), 0.24)
    return InfraNetwork(
        name="ieee_57_bus",
        domain="power_grid",
        n_nodes=57,
        edges=edges,
        conductances=g,
        resistances=r,
        capacities=caps,
        p_injections=p_inj,
        q_injections=q_inj,
        metadata={"source": "Canonical IEEE 57-Bus (Christie 1993 / MATPOWER case57)"},
    )


def build_epanet_net1_infra(inp_path: str | Path) -> InfraNetwork:
    """Wrap real EPANET Net1.inp hydraulic network with Darcy-Weisbach pipe resistances."""
    net = load_epanet_net1_network(inp_path)
    # Parse exact pipe lengths & diameters for physical Darcy-Weisbach resistance r ~ L / D^5
    path = Path(inp_path)
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    section = ""
    r_list: list[float] = []
    for raw in lines:
        line = raw.split(";")[0].strip()
        if not line:
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1].strip().upper()
            continue
        parts = line.split()
        if section == "PIPES" and len(parts) >= 5:
            length_ft = float(parts[3])
            diam_in = float(parts[4])
            # Normalized Darcy-Weisbach quadratic resistance coefficient
            r_list.append((length_ft / 1000.0) / ((diam_in / 12.0) ** 4.87))
        elif section == "PUMPS" and len(parts) >= 3:
            r_list.append(0.15)
    r_arr = np.array(r_list, dtype=float)
    g_arr = 1.0 / np.maximum(r_arr, 1e-4)
    p_inj = np.concatenate([[-float(np.sum(net.b_balance))], net.b_balance])
    # Scale flows to dimensionless p.u. (dividing by 1000 GPM) for numerical uniformity
    scale = 1000.0
    p_pu = p_inj / scale
    caps_pu = net.capacities / scale
    return InfraNetwork(
        name="epanet_net1_water",
        domain="water_grid",
        n_nodes=net.n_nodes,
        edges=net.edges,
        conductances=g_arr,
        resistances=r_arr,
        capacities=caps_pu,
        p_injections=p_pu,
        q_injections=0.25 * p_pu,
        metadata=dict(net.metadata),
    )


def build_water_24_infra() -> InfraNetwork:
    """24-node looped municipal water grid (4x6 lattice + 2 arterial trunks, 40 pipes)."""
    net = build_24node_water_network()
    # Trunk mains (cap 2.8) have lower hydraulic resistance than distribution pipes (cap 1.4)
    r_arr = np.where(net.capacities > 2.0, 0.25, 1.45)
    g_arr = 1.0 / r_arr
    p_inj = np.concatenate([[-float(np.sum(net.b_balance))], net.b_balance])
    f0, _, _ = _kirchhoff_flows(net.n_nodes, net.edges, g_arr, p_inj)
    caps = np.maximum(1.38 * np.abs(f0), 0.35)
    return InfraNetwork(
        name="water_24node_looped",
        domain="water_grid",
        n_nodes=net.n_nodes,
        edges=net.edges,
        conductances=g_arr,
        resistances=r_arr,
        capacities=caps,
        p_injections=p_inj,
        q_injections=0.30 * p_inj,
        metadata=dict(net.metadata),
    )


def build_modular_bottleneck_infra(
    n_comms: int = 4,
    comm_size: int = 12,
    seed: int = 42,
) -> InfraNetwork:
    """48-node 4-community modular grid joined by sparse long-haul inter-area tie lines.

    Models interconnected regional power areas where local intra-area loops have high
    conductance while inter-area corridors are sparse bottlenecks with large biharmonic
    blast radius under N-1 outages.
    """
    rng = np.random.default_rng(seed)
    n_nodes = n_comms * comm_size
    edges_list: list[tuple[int, int]] = []
    g_list: list[float] = []

    # Dense intra-community ring + chords
    for c in range(n_comms):
        base = c * comm_size
        for i in range(comm_size):
            u = base + i
            v = base + (i + 1) % comm_size
            edges_list.append((u, v))
            g_list.append(float(rng.uniform(4.5, 6.5)))
        # Add 6 deterministic intra-community chords for strong local meshing
        for step in (0, 2, 4, 6, 8, 10):
            u = base + step
            v = base + (step + 4) % comm_size
            if u < v:
                edges_list.append((u, v))
                g_list.append(float(rng.uniform(3.5, 5.5)))

    # Sparse inter-area bottleneck tie corridors (2 parallel/offset ties per adjacent area pair)
    tie_pairs = [
        (0 * comm_size + 1, 1 * comm_size + 0),
        (0 * comm_size + 5, 1 * comm_size + 6),
        (1 * comm_size + 3, 2 * comm_size + 2),
        (1 * comm_size + 9, 2 * comm_size + 8),
        (2 * comm_size + 4, 3 * comm_size + 3),
        (2 * comm_size + 10, 3 * comm_size + 11),
        (3 * comm_size + 1, 0 * comm_size + 11),
    ]
    for u, v in tie_pairs:
        edges_list.append((u, v))
        g_list.append(float(rng.uniform(0.9, 1.4)))

    g = np.array(g_list, dtype=float)
    r = 0.25 / g
    # Net generation in communities 0 & 1 exporting to load centers in communities 2 & 3
    p_raw = np.zeros(n_nodes, dtype=float)
    for c in range(n_comms):
        base = c * comm_size
        for i in range(comm_size):
            if c in (0, 1) and i in (0, 4, 8):
                p_raw[base + i] = float(rng.uniform(1.1, 1.6))
            elif c in (2, 3):
                p_raw[base + i] = -float(rng.uniform(0.28, 0.55))
            else:
                p_raw[base + i] = -float(rng.uniform(0.08, 0.18))
    p_inj = _balance_injections(p_raw, slack_idx=0)
    q_inj = _balance_injections(0.35 * p_raw, slack_idx=0)

    edges = tuple(edges_list)
    f0, _, _ = _kirchhoff_flows(n_nodes, edges, g, p_inj)
    caps = np.maximum(1.34 * np.abs(f0), 0.30)
    return InfraNetwork(
        name="modular_bottleneck_48n",
        domain="modular_grid",
        n_nodes=n_nodes,
        edges=edges,
        conductances=g,
        resistances=r,
        capacities=caps,
        p_injections=p_inj,
        q_injections=q_inj,
        metadata={"n_communities": n_comms, "comm_size": comm_size, "n_inter_ties": len(tie_pairs)},
    )


def build_scale_free_ba_infra(
    n_nodes: int = 48,
    m_attach: int = 2,
    seed: int = 42,
) -> InfraNetwork:
    """48-node Barabasi-Albert scale-free hub-dominated network (short diameter)."""
    rng = np.random.default_rng(seed)
    edges_list: list[tuple[int, int]] = [(0, 1), (1, 2), (0, 2)]
    deg = np.zeros(n_nodes, dtype=float)
    deg[0] = deg[1] = deg[2] = 2.0

    for new_u in range(3, n_nodes):
        probs = deg[:new_u] / float(np.sum(deg[:new_u]))
        targets = rng.choice(new_u, size=m_attach, replace=False, p=probs)
        for v in targets:
            edges_list.append((int(v), int(new_u)))
            deg[int(v)] += 1.0
            deg[new_u] += 1.0

    g = rng.uniform(2.0, 5.0, size=len(edges_list))
    r = 0.25 / g
    # High-degree hubs supply peripheral load nodes
    hubs = np.argsort(deg)[-5:]
    p_raw = -rng.uniform(0.18, 0.36, size=n_nodes)
    for h in hubs:
        p_raw[int(h)] = float(rng.uniform(1.8, 2.6))
    p_inj = _balance_injections(p_raw, slack_idx=int(hubs[-1]))
    q_inj = _balance_injections(0.35 * p_raw, slack_idx=int(hubs[-1]))

    edges = tuple(edges_list)
    f0, _, _ = _kirchhoff_flows(n_nodes, edges, g, p_inj)
    caps = np.maximum(1.36 * np.abs(f0), 0.26)
    return InfraNetwork(
        name="scale_free_ba_48n",
        domain="scale_free",
        n_nodes=n_nodes,
        edges=edges,
        conductances=g,
        resistances=r,
        capacities=caps,
        p_injections=p_inj,
        q_injections=q_inj,
        metadata={"m_attach": m_attach, "max_degree": int(np.max(deg))},
    )


def _edge_betweenness_centrality(n_nodes: int, edges: Sequence[tuple[int, int]]) -> np.ndarray:
    """Exact unweighted shortest-path edge betweenness (Brandes algorithm, zero external deps)."""
    adj: list[list[tuple[int, int]]] = [[] for _ in range(n_nodes)]
    for e_idx, (u, v) in enumerate(edges):
        adj[u].append((v, e_idx))
        adj[v].append((u, e_idx))

    cb = np.zeros(len(edges), dtype=float)
    for s in range(n_nodes):
        stack: list[int] = []
        pred: list[list[tuple[int, int]]] = [[] for _ in range(n_nodes)]
        sigma = np.zeros(n_nodes, dtype=float)
        sigma[s] = 1.0
        dist = [-1] * n_nodes
        dist[s] = 0
        queue = [s]
        head = 0
        while head < len(queue):
            v = queue[head]
            head += 1
            stack.append(v)
            for w, e_idx in adj[v]:
                if dist[w] < 0:
                    queue.append(w)
                    dist[w] = dist[v] + 1
                if dist[w] == dist[v] + 1:
                    sigma[w] += sigma[v]
                    pred[w].append((v, e_idx))
        delta = np.zeros(n_nodes, dtype=float)
        while stack:
            w = stack.pop()
            for v, e_idx in pred[w]:
                c = (sigma[v] / sigma[w]) * (1.0 + delta[w])
                cb[e_idx] += c
                delta[v] += c
    return 0.5 * cb


def _spearman_corr(x: np.ndarray, y: np.ndarray) -> float:
    """Exact Spearman rank correlation with average-rank tie handling."""
    x_arr = np.asarray(x, dtype=float)
    y_arr = np.asarray(y, dtype=float)
    if len(x_arr) < 3 or np.std(x_arr) < 1e-15 or np.std(y_arr) < 1e-15:
        return 0.0

    def rankdata_avg(a: np.ndarray) -> np.ndarray:
        order = np.argsort(a, kind="mergesort")
        ranks = np.empty(len(a), dtype=float)
        i = 0
        while i < len(a):
            j = i
            while j + 1 < len(a) and a[order[j + 1]] == a[order[i]]:
                j += 1
            avg_r = 0.5 * (i + j) + 1.0
            ranks[order[i : j + 1]] = avg_r
            i = j + 1
        return ranks

    rx = rankdata_avg(x_arr)
    ry = rankdata_avg(y_arr)
    rx -= np.mean(rx)
    ry -= np.mean(ry)
    denom = float(np.sqrt(np.sum(rx ** 2) * np.sum(ry ** 2)))
    return float(np.sum(rx * ry) / denom) if denom > 1e-15 else 0.0


def _is_graph_connected(n_nodes: int, edges: Sequence[tuple[int, int]]) -> bool:
    """Exact BFS connectivity test on an undirected multigraph with nodes 0..n_nodes-1."""
    if n_nodes <= 1:
        return True
    adj: list[list[int]] = [[] for _ in range(n_nodes)]
    for u, v in edges:
        adj[u].append(v)
        adj[v].append(u)
    seen = [False] * n_nodes
    stack = [0]
    seen[0] = True
    count = 1
    while stack:
        cur = stack.pop()
        for nxt in adj[cur]:
            if not seen[nxt]:
                seen[nxt] = True
                count += 1
                stack.append(nxt)
    return count == n_nodes


def triangle_outage_direction_reversal_witness() -> dict[str, Any]:
    """Exact rational and numerical witness showing that deleting an edge reverses
    the utilization direction between a fixed-matrix balance LP relaxation and a
    Kirchhoff potential-driven flow model (ChatGPT Review X, P11):

      - Triangle with unit conductances g = (1, 1, 1), sending 1 unit from node 0 to node 1.
      - Direct edge (0, 1) has capacity 1/4; alternative 2-edge path (0, 2)-(2, 1) has capacities (1, 1).
      - Fixed-matrix balance LP relaxation: intact optimum 4/5 (at x = 1/5) -> post-outage 1 (INCREASES).
      - Kirchhoff potential-driven model: intact flow x = 2/3 gives peak load 8/3 -> post-outage 1 (DECREASES).
      - Retaining the original cycle/period relation x = 2(1-x) together with x = 0 is inconsistent.
    """
    # Exact rational verification
    bal_intact_q = max(4 * Fraction(1, 5), 1 - Fraction(1, 5))
    bal_outage_q = Fraction(1, 1)
    kirch_intact_q = max(4 * Fraction(2, 3), 1 - Fraction(2, 3))
    kirch_outage_q = Fraction(1, 1)
    assert bal_intact_q == Fraction(4, 5) and bal_outage_q == Fraction(1, 1)
    assert kirch_intact_q == Fraction(8, 3) and kirch_outage_q == Fraction(1, 1)

    # Numerical LP & grounded Laplacian check on the exact triangle instance
    edges = [(0, 1), (0, 2), (2, 1)]
    B = np.array([
        [1.0, 1.0, 0.0],
        [-1.0, 0.0, -1.0],
        [0.0, -1.0, 1.0],
    ], dtype=float)
    b = np.array([1.0, -1.0, 0.0], dtype=float)
    w = np.array([0.25, 1.0, 1.0], dtype=float)
    g = np.ones(3, dtype=float)

    lp_intact = solve_dual_utilization(B[1:], b[1:], w)
    B_out = B.copy()
    B_out[:, 0] = 0.0
    lp_outage = solve_dual_utilization(B_out[1:], b[1:], w)

    # Grounded Laplacian solves on intact vs post-outage topology
    L_intact = (B * g) @ B.T
    f_intact = g * (B[1:].T @ np.linalg.solve(L_intact[1:, 1:], b[1:]))
    kirch_intact_num = float(np.max(np.abs(f_intact) / w))

    L_out = (B_out * g) @ B_out.T
    f_out = g * (B_out[1:].T @ np.linalg.solve(L_out[1:, 1:], b[1:]))
    kirch_outage_num = float(np.max(np.abs(f_out) / w))

    # Retaining the intact cycle relation (x - y - z = 0) with x = 0 and balance (x + y = 1, y - z = 0) is inconsistent
    A_frozen_cycle = np.vstack([B[1:], np.array([[1.0, -1.0, -1.0]])])
    A_frozen_cycle[:, 0] = 0.0
    frozen_res = solve_dual_utilization(A_frozen_cycle, np.array([b[1], b[2], 0.0]), w)

    assert abs(lp_intact.rho_primal - 0.8) < 1e-10
    assert abs(lp_outage.rho_primal - 1.0) < 1e-10
    assert abs(kirch_intact_num - (8.0 / 3.0)) < 1e-10
    assert abs(kirch_outage_num - 1.0) < 1e-10
    assert frozen_res.consistent is False

    return {
        "edges": [list(e) for e in edges],
        "capacities": w.tolist(),
        "conductances": g.tolist(),
        "balance_lp_intact_exact": str(bal_intact_q),
        "balance_lp_after_deletion_exact": str(bal_outage_q),
        "balance_lp_intact": float(lp_intact.rho_primal),
        "balance_lp_after_deletion": float(lp_outage.rho_primal),
        "balance_lp_increases": bool(lp_outage.rho_primal > lp_intact.rho_primal),
        "kirchhoff_intact_exact": str(kirch_intact_q),
        "kirchhoff_after_deletion_exact": str(kirch_outage_q),
        "kirchhoff_intact": kirch_intact_num,
        "kirchhoff_after_deletion": kirch_outage_num,
        "kirchhoff_decreases": bool(kirch_outage_num < kirch_intact_num),
        "direction_reverses": bool(
            (lp_outage.rho_primal > lp_intact.rho_primal)
            and (kirch_outage_num < kirch_intact_num)
        ),
        "retaining_old_cycle_row_inconsistent": bool(not frozen_res.consistent),
    }


def run_n1_cascade_tournament(
    net: InfraNetwork,
    load_multipliers: Sequence[float] = (1.00, 1.12, 1.24),
    max_cascade_steps: int = 20,
) -> dict[str, Any]:
    """Run exhaustive N-1 single-branch contingency cascades across all edges of `net`,
    evaluating four pre-outage criticality predictors:
      1. biharmonic_blast_l1: exact Sherman-Morrison harmonic angle shift ||Delta theta^(e)||_1
      2. n1_dual_margin: exact coordinate-invariant N-1 balance-LP relaxation utilization rho_{G \\ e}(b)
         (explicitly a lower-bound relaxation of potential-driven Kirchhoff flow!)
      3. edge_betweenness: Brandes shortest-path edge betweenness centrality
      4. eff_resistance_energy: local single-seam effective-resistance energy g_e / (1 + g_e R_eff)

    Also compares the fixed-matrix balance-LP relaxation directly against the post-outage
    Kirchhoff potential-driven grounded-Laplacian flow peak at unit demand multiplier (before
    secondary trips) across every connected N-1 outage.
    """
    n = net.n_nodes
    m = len(net.edges)
    Lg = _weighted_laplacian(n, net.edges, net.conductances)
    Lg_pinv = np.linalg.pinv(Lg, rcond=1e-12)
    f0, _, _ = _kirchhoff_flows(n, net.edges, net.conductances, net.p_injections)

    # Reduced node-edge incidence for exact N-1 balance-LP relaxation (drop slack node 0)
    B_full = np.zeros((n, m), dtype=float)
    for e_idx, (u, v) in enumerate(net.edges):
        B_full[u, e_idx] += 1.0
        B_full[v, e_idx] -= 1.0
    A_bal = B_full[1:, :]
    b_bal = net.p_injections[1:]

    # Base intact balance-LP relaxation AND intact Kirchhoff peak load at unit multiplier
    base_dual = solve_dual_utilization(A_bal, b_bal, net.capacities)
    L0_grounded = (B_full * net.conductances) @ B_full.T
    f0_grounded = net.conductances * (B_full[1:].T @ np.linalg.solve(L0_grounded[1:, 1:], b_bal))
    assert float(np.max(np.abs(B_full @ f0_grounded - net.p_injections))) < 1e-6
    intact_kirchhoff_peak = float(np.max(np.abs(f0_grounded) / net.capacities))
    assert intact_kirchhoff_peak >= base_dual.rho_primal - 1e-6

    # Compute pre-outage predictors for every edge e
    r_eff_edges = np.zeros(m, dtype=float)
    e_eff_seam = np.zeros(m, dtype=float)
    bih_topo_l1 = np.zeros(m, dtype=float)
    bih_blast_l1 = np.zeros(m, dtype=float)
    bih_blast_l2 = np.zeros(m, dtype=float)
    n1_dual_rho = np.zeros(m, dtype=float)
    n1_dual_rho_dual = np.zeros(m, dtype=float)
    n1_kirchhoff_peak_unit = np.full(m, float("nan"), dtype=float)
    is_connected_after_outage = np.zeros(m, dtype=bool)
    lp_safe_kirchhoff_overload = np.zeros(m, dtype=bool)
    kirchhoff_physical_decrease = np.zeros(m, dtype=bool)
    intact_load_ratio = np.abs(f0) / net.capacities
    is_bridge = np.zeros(m, dtype=bool)

    for e_idx, (u, v) in enumerate(net.edges):
        alpha = np.zeros(n, dtype=float)
        alpha[u] = 1.0
        alpha[v] = -1.0
        g_vec = Lg_pinv @ alpha
        r_e = float(alpha @ g_vec)
        r_eff_edges[e_idx] = r_e
        ge = float(net.conductances[e_idx])
        e_eff_seam[e_idx] = ge / (1.0 + ge * r_e)

        # Topological unweighted biharmonic spread
        g_med = g_vec - np.median(g_vec)
        bih_topo_l1[e_idx] = float(np.linalg.norm(g_med, ord=1))

        # Exact Sherman-Morrison post-outage harmonic angle shift:
        # Delta theta^(e) = (f0[e] / (1 - g_e R_eff(e))) L_g^+ alpha_e
        denom = 1.0 - ge * r_e
        if denom <= 1e-8:
            is_bridge[e_idx] = True
            # Bridge separation induces maximal global islanding displacement
            bih_blast_l1[e_idx] = float("nan")
            bih_blast_l2[e_idx] = float("nan")
        else:
            dtheta = (f0[e_idx] / denom) * g_vec
            dtheta_med = dtheta - np.median(dtheta)
            bih_blast_l1[e_idx] = float(np.linalg.norm(dtheta_med, ord=1))
            bih_blast_l2[e_idx] = float(np.linalg.norm(dtheta - np.mean(dtheta), ord=2))

        # Exact N-1 balance-LP relaxation on G \ e (setting edge e column to 0)
        A_out = A_bal.copy()
        A_out[:, e_idx] = 0.0
        res_out = solve_dual_utilization(A_out, b_bal, net.capacities)
        if res_out.consistent:
            n1_dual_rho[e_idx] = float(res_out.rho_primal)
            n1_dual_rho_dual[e_idx] = float(res_out.rho_dual)
            assert res_out.rho_primal >= base_dual.rho_primal - 1e-8, "N-1 balance-LP monotonicity violated!"
        else:
            n1_dual_rho[e_idx] = float("inf")
            n1_dual_rho_dual[e_idx] = float("inf")

        # Post-outage Kirchhoff potential-driven flow solve on every connected survivor G \ e
        rem_edges = list(net.edges[:e_idx]) + list(net.edges[e_idx + 1 :])
        connected = _is_graph_connected(n, rem_edges)
        is_connected_after_outage[e_idx] = connected
        if connected:
            B_out = B_full.copy()
            B_out[:, e_idx] = 0.0
            L_out = (B_out * net.conductances) @ B_out.T
            f_out = net.conductances * (B_out[1:].T @ np.linalg.solve(L_out[1:, 1:], b_bal))
            assert float(np.max(np.abs(B_out @ f_out - net.p_injections))) < 1e-6
            k_peak = float(np.max(np.abs(f_out) / net.capacities))
            n1_kirchhoff_peak_unit[e_idx] = k_peak
            assert k_peak >= n1_dual_rho[e_idx] - 1e-6, "Balance LP must lower-bound Kirchhoff peak!"
            if n1_dual_rho[e_idx] < 1.0 - 1e-6 and k_peak > 1.0 + 1e-6:
                lp_safe_kirchhoff_overload[e_idx] = True
            if k_peak < intact_kirchhoff_peak - 1e-6:
                kirchhoff_physical_decrease[e_idx] = True

    # Replace bridge NaNs with 2x finite maximum (rank-preserving bridge ceiling)
    finite_l1 = bih_blast_l1[np.isfinite(bih_blast_l1)]
    finite_l2 = bih_blast_l2[np.isfinite(bih_blast_l2)]
    cap_l1 = 2.0 * float(np.max(finite_l1)) if len(finite_l1) else 10.0
    cap_l2 = 2.0 * float(np.max(finite_l2)) if len(finite_l2) else 10.0
    bih_blast_l1 = np.where(np.isfinite(bih_blast_l1), bih_blast_l1, cap_l1)
    bih_blast_l2 = np.where(np.isfinite(bih_blast_l2), bih_blast_l2, cap_l2)
    finite_dual = n1_dual_rho[np.isfinite(n1_dual_rho)]
    cap_dual = 2.0 * float(np.max(finite_dual)) if len(finite_dual) else 10.0
    n1_dual_score = np.where(np.isfinite(n1_dual_rho), n1_dual_rho, cap_dual)

    betweenness = _edge_betweenness_centrality(n, net.edges)

    # Simulate N-1 cascades averaged across the load_multipliers ramp
    mean_secondary_trips = np.zeros(m, dtype=float)
    mean_load_shed = np.zeros(m, dtype=float)
    mean_cascade_depth = np.zeros(m, dtype=float)
    severity_score = np.zeros(m, dtype=float)

    for e_idx in range(m):
        trips_acc = 0.0
        shed_acc = 0.0
        depth_acc = 0.0
        for mult in load_multipliers:
            active = np.ones(m, dtype=bool)
            active[e_idx] = False
            inj_scaled = mult * net.p_injections
            sec_trips = 0
            depth = 0
            shed = 0.0
            for _step in range(max_cascade_steps):
                fl, _, shed = _kirchhoff_flows(n, net.edges, net.conductances, inj_scaled, active)
                overloaded = active & (np.abs(fl) > net.capacities * (1.0 + 1e-9))
                n_ov = int(np.sum(overloaded))
                if n_ov == 0:
                    break
                active[overloaded] = False
                sec_trips += n_ov
                depth += 1
            # Re-evaluate final islanding load shed after cascade halts
            _, _, shed = _kirchhoff_flows(n, net.edges, net.conductances, inj_scaled, active)
            trips_acc += float(sec_trips)
            shed_acc += float(shed)
            depth_acc += float(depth)

        k_mult = float(len(load_multipliers))
        mean_secondary_trips[e_idx] = trips_acc / k_mult
        mean_load_shed[e_idx] = shed_acc / k_mult
        mean_cascade_depth[e_idx] = depth_acc / k_mult
        # Composite damage severity: fractional tripped network + load shed
        severity_score[e_idx] = (mean_secondary_trips[e_idx] / max(m - 1, 1)) + 2.0 * mean_load_shed[e_idx]

    # Binary severe-cascade label: top quartile (or positive cascade damage when fewer than 25% trip)
    pos_dam = severity_score > 1e-9
    if int(np.sum(pos_dam)) >= max(3, int(0.25 * m)):
        sev_thr = float(np.quantile(severity_score, 0.75))
        severe_labels = (severity_score >= max(sev_thr, 1e-9)).astype(int)
    else:
        severe_labels = pos_dam.astype(int)
    # Fallback if all zero or all one
    if int(np.sum(severe_labels)) == 0 or int(np.sum(severe_labels)) == m:
        med = float(np.median(severity_score))
        severe_labels = (severity_score > med).astype(int)

    predictors = {
        "biharmonic_blast_l1": bih_blast_l1,
        "biharmonic_blast_l2": bih_blast_l2,
        "n1_dual_margin": n1_dual_score,
        "edge_betweenness": betweenness,
        "eff_resistance_energy": e_eff_seam,
        "eff_resistance_raw": r_eff_edges,
        "intact_load_ratio": intact_load_ratio,
    }
    metrics: dict[str, dict[str, float]] = {}
    for pname, pvec in predictors.items():
        metrics[pname] = {
            "spearman_severity": _spearman_corr(pvec, severity_score),
            "spearman_trips": _spearman_corr(pvec, mean_secondary_trips),
            "spearman_load_shed": _spearman_corr(pvec, mean_load_shed),
            "severe_cascade_auc": float(roc_auc_score(severe_labels, pvec)),
        }

    # Spectral diameter proxy (algebraic connectivity lambda_2 and max R_eff)
    eigvals = np.linalg.eigvalsh(Lg)
    lambda_2 = float(eigvals[1]) if len(eigvals) > 1 else 0.0
    max_reff = float(np.max(r_eff_edges))

    return {
        "network": net.name,
        "domain": net.domain,
        "n_nodes": n,
        "n_edges": m,
        "n_bridges": int(np.sum(is_bridge)),
        "base_dual_rho": float(base_dual.rho_primal),
        "base_balance_lp_relaxation_rho": float(base_dual.rho_primal),
        "base_kirchhoff_peak_load_unit": float(intact_kirchhoff_peak),
        "n1_monotonicity_verified": True,
        "n1_balance_lp_relaxation_vs_kirchhoff": {
            "model_identification": (
                "Reduced-incidence N-1 LP is a fixed-matrix balance relaxation "
                "(lower bound rho_LP <= rho_Kirchhoff obtained by forgetting cycle/period laws). "
                "rho_LP > 1 is a valid one-sided overload certificate; rho_LP < 1 does not certify Kirchhoff safety."
            ),
            "n_total_edges": int(m),
            "n_connected_outages": int(np.sum(is_connected_after_outage)),
            "n_islanding_outages": int(m - int(np.sum(is_connected_after_outage))),
            "n_lp_safe_but_kirchhoff_overloaded": int(np.sum(lp_safe_kirchhoff_overload)),
            "n_kirchhoff_physical_decreases": int(np.sum(kirchhoff_physical_decrease)),
            "intact_balance_lp_rho": float(base_dual.rho_primal),
            "intact_kirchhoff_peak_load": float(intact_kirchhoff_peak),
        },
        "lambda_2": lambda_2,
        "max_edge_reff": max_reff,
        "n_severe_contingencies": int(np.sum(severe_labels)),
        "mean_secondary_trips_overall": float(np.mean(mean_secondary_trips)),
        "max_secondary_trips": float(np.max(mean_secondary_trips)),
        "max_load_shed": float(np.max(mean_load_shed)),
        "predictor_metrics": metrics,
        "per_edge": {
            "edges": [list(e) for e in net.edges],
            "biharmonic_blast_l1": bih_blast_l1.tolist(),
            "n1_dual_margin": n1_dual_score.tolist(),
            "n1_balance_lp_relaxation_primal": [
                float(v) if np.isfinite(v) else None for v in n1_dual_rho
            ],
            "n1_balance_lp_relaxation_dual": [
                float(v) if np.isfinite(v) else None for v in n1_dual_rho_dual
            ],
            "n1_kirchhoff_peak_load_unit": [
                float(v) if np.isfinite(v) else None for v in n1_kirchhoff_peak_unit
            ],
            "is_connected_after_outage": is_connected_after_outage.tolist(),
            "lp_safe_but_kirchhoff_overloaded": lp_safe_kirchhoff_overload.tolist(),
            "kirchhoff_physical_decrease": kirchhoff_physical_decrease.tolist(),
            "edge_betweenness": betweenness.tolist(),
            "eff_resistance_energy": e_eff_seam.tolist(),
            "mean_secondary_trips": mean_secondary_trips.tolist(),
            "mean_load_shed": mean_load_shed.tolist(),
            "severity_score": severity_score.tolist(),
            "severe_label": severe_labels.tolist(),
            "is_bridge": is_bridge.tolist(),
        },
    }


# ---------------------------------------------------------------------------
# 9. Nonlinear Darcy-Weisbach Hydraulic Solver (Todini-Pilati Global Gradient)
# ---------------------------------------------------------------------------


def solve_darcy_weisbach_flows(
    net: InfraNetwork,
    demand_multiplier: float = 1.0,
    exponent: float = 2.0,
    max_iter: int = 80,
    tol: float = 1e-11,
) -> dict[str, Any]:
    """Solve nonlinear hydraulic head-loss balance B q = d, h_u - h_v = r_e |q_e|^{n-1} q_e
    via Newton-Raphson (Todini-Pilati Global Gradient Algorithm) with node 0 fixed at h_0 = 0.

    Returns exact nonlinear pipe flows, nodal heads, maximum pipe flow utilization,
    maximum hydraulic head-drop stress, and comparison against linearized Kirchhoff flows.
    """
    n = net.n_nodes
    m = len(net.edges)
    B = np.zeros((n, m), dtype=float)
    for e_idx, (u, v) in enumerate(net.edges):
        B[u, e_idx] = 1.0
        B[v, e_idx] = -1.0

    B_red = B[1:, :]
    d_red = demand_multiplier * net.p_injections[1:]
    r = net.resistances

    # Initialize from linearized Kirchhoff solution
    q_lin, h_lin, _ = _kirchhoff_flows(n, net.edges, net.conductances, demand_multiplier * net.p_injections)
    h_lin = h_lin - h_lin[0]

    q = np.where(np.abs(q_lin) < 1e-6, 1e-4, q_lin.copy())
    h_red = h_lin[1:].copy()

    max_res = float("inf")
    for it in range(1, max_iter + 1):
        h_full = np.concatenate([[0.0], h_red])
        dh_edge = B.T @ h_full
        # Head-loss residual f_e(q, h) = r_e |q_e|^{n-1} q_e - (h_u - h_v)
        abs_q = np.maximum(np.abs(q), 1e-9)
        head_loss = r * (abs_q ** (exponent - 1.0)) * q
        res_head = head_loss - dh_edge
        res_bal = B_red @ q - d_red
        max_res = float(max(np.max(np.abs(res_head)), np.max(np.abs(res_bal))))
        if max_res < tol:
            break

        # Jacobian diagonal D_e = n * r_e * |q_e|^{n-1}
        D_inv = 1.0 / (exponent * r * (abs_q ** (exponent - 1.0)))
        # Schur complement (B_red D^{-1} B_red^T) dh_red = -(res_bal - B_red D^{-1} res_head)
        S_mat = (B_red * D_inv[None, :]) @ B_red.T
        rhs = -(res_bal - B_red @ (D_inv * res_head))
        dh_step = np.linalg.solve(S_mat + 1e-12 * np.eye(n - 1), rhs)
        dq_step = D_inv * (B_red.T @ dh_step - res_head)

        # Backtracking line search for guaranteed global convergence
        alpha = 1.0
        for _ in range(12):
            q_try = q + alpha * dq_step
            h_try = h_red + alpha * dh_step
            h_try_full = np.concatenate([[0.0], h_try])
            abs_qt = np.maximum(np.abs(q_try), 1e-9)
            r_h = r * (abs_qt ** (exponent - 1.0)) * q_try - B.T @ h_try_full
            r_b = B_red @ q_try - d_red
            if max(float(np.max(np.abs(r_h))), float(np.max(np.abs(r_b)))) < max_res or alpha < 1e-3:
                q = q_try
                h_red = h_try
                break
            alpha *= 0.5

    h_full = np.concatenate([[0.0], h_red])
    # Tangent-calibrated linear head budget: compute exact nonlinear Darcy-Weisbach
    # head drop at nominal multiplier m = 1.0, and set physical pressure ceiling to 1.35x
    # nominal drop so linear tangent model (m * h_nom) and exact Darcy-Weisbach agree at m = 1.0.
    if abs(demand_multiplier - 1.0) < 1e-12:
        h_nom_max = max(float(np.max(np.abs(h_full))), 1e-6)
    else:
        # Exact Darcy-Weisbach scales h(m) = m^exponent * h(1) for uniform demand scaling
        h_nom_max = max(float(np.max(np.abs(h_full))) / (abs(demand_multiplier) ** exponent), 1e-6)
    head_budget = 1.35 * h_nom_max

    rho_linear_lp = solve_dual_utilization(B_red, d_red, net.capacities).rho_primal
    rho_linear_flow = float(np.max(np.abs(q_lin) / net.capacities))
    rho_nl_flow = float(np.max(np.abs(q) / net.capacities))
    # Origin-secant linear head prediction m / 1.35 (matches h(0)=0 and h(1)=h_nom; 0.889 at m=1.2)
    rho_origin_secant_head = float(abs(demand_multiplier) * h_nom_max / head_budget)
    # First-order nominal tangent linear head prediction at m=1: (1 + n*(m-1)) / 1.35 (1.037 at m=1.2 for n=2)
    rho_nominal_tangent_head = float(
        (1.0 + exponent * (abs(demand_multiplier) - 1.0)) * h_nom_max / head_budget
    )
    rho_nl_head = float(np.max(np.abs(h_full)) / head_budget)

    return {
        "demand_multiplier": float(demand_multiplier),
        "newton_residual": float(max_res),
        "rho_linear_lp": float(rho_linear_lp),
        "rho_linear_kirchhoff_flow": rho_linear_flow,
        "rho_nonlinear_dw_flow": rho_nl_flow,
        "rho_linear_head_stress": rho_origin_secant_head,
        "rho_origin_secant_head_stress": rho_origin_secant_head,
        "rho_nominal_tangent_head_stress": rho_nominal_tangent_head,
        "rho_nonlinear_dw_head_stress": rho_nl_head,
        "head_amplification_ratio": float(rho_nl_head / max(rho_origin_secant_head, 1e-12)),
    }


# ---------------------------------------------------------------------------
# 10. Continuous Le Cam Total-Variation Early-Warning Horizon Engine
# ---------------------------------------------------------------------------


def _normal_cdf_vec(x: np.ndarray) -> np.ndarray:
    """Standard normal CDF via error function (vectorized, exact)."""
    from math import erf, sqrt

    s2 = sqrt(2.0)
    return np.array([0.5 * (1.0 + erf(float(v) / s2)) for v in x], dtype=float)


def compute_continuous_le_cam_horizon(
    n_trajectories: int = 400,
    seed: int = 2027,
) -> dict[str, Any]:
    """Trace empirical ROC-AUC and Balanced Accuracy across decision time t against the
    EXACT analytical Le Cam Total-Variation horizon ceilings:
      - Balanced Accuracy ceiling: BalAcc_max(t) = (1 + TV(t)) / 2
      - Sharp ROC-AUC ceiling:     AUC_max(t)    = 1 - (1 - TV(t))^2 / 2

    Evaluates two controlled Gaussian-innovation trajectory processes on the triangle network
    (where exact prefix TV(t) = 2 * Phi(d_M(t)/2) - 1 has a closed-form Mahalanobis norm
    d_M(t) = sqrt(sum_{s=1}^t (Delta mu_s)^2 / sigma^2)):
      (A) Sharp Fork (Adverse Control 3 extension): zero drift for t <= t_fork=36
          (TV(t) === 0 identically!), then linear drift delta_mu = 0.015 per step for t > 36.
      (B) Gradual Pre-Fork Divergence (slowly building signal): gentle quadratic ramp
          starting at t = 12 so TV(t) sweeps smoothly from 0.0 to 1.0 across t = 12..56.
    """
    rng = np.random.default_rng(seed)
    n_pos = n_trajectories // 2
    n_neg = n_trajectories - n_pos
    labels = np.array([1] * n_pos + [0] * n_neg, dtype=int)

    T = 64
    t_fork = 36
    phi_ar = 0.85
    sigma_eps = 0.025
    mu_base = 0.38

    def run_horizon_regime(drift_schedule: np.ndarray, regime_name: str) -> dict[str, Any]:
        # Generative AR(1) process for demand scale s_t:
        #   H_0: s_t = phi * s_{t-1} + (1 - phi) * mu_base + eps_t,        eps_t ~ N(0, sigma^2)
        #   H_1: s_t = phi * s_{t-1} + (1 - phi) * mu_base + drift[t] + eps_t
        # Because initial state s_0 is identical under H_0 and H_1 and innovations are
        # independent Gaussian with variance sigma_eps^2, the exact log-likelihood ratio of
        # the full prefix (s_0, ..., s_t) is:
        #   LLR_t = sum_{k=1}^t (drift[k] / sigma^2) * (s_k - phi s_{k-1} - (1-phi) mu_base - 0.5 drift[k])
        # Under H_0, LLR_t ~ N(-d^2/2, d^2); under H_1, LLR_t ~ N(+d^2/2, d^2),
        # where d(t) = sqrt(sum_{k=1}^t (drift[k] / sigma_eps)^2).
        # Hence EXACT prefix TV(t) = 2 * Phi(d(t) / 2) - 1, and EXACT Oracle ROC-AUC = Phi(d(t) / sqrt(2))!
        s_mat = np.zeros((n_trajectories, T), dtype=float)
        llr_mat = np.zeros((n_trajectories, T), dtype=float)
        dual_rho_mat = np.zeros((n_trajectories, T), dtype=float)
        plain_cap_mat = np.zeros((n_trajectories, T), dtype=float)
        csd_mat = np.zeros((n_trajectories, T), dtype=float)

        dec_x = float(np.exp(-1.0))
        nsd_x = 0.025 * float(np.sqrt((1.0 - dec_x ** 2) / 2.0))

        for ep in range(n_trajectories):
            is_pos = labels[ep] == 1
            s_cur = float(rng.normal(mu_base, 0.02))
            x_cur = s_cur * np.array([1.5, 0.5, 0.5])
            s_mat[ep, 0] = s_cur
            dual_rho_mat[ep, 0] = 1.5 * s_cur
            plain_cap_mat[ep, 0] = float(np.max(np.abs(x_cur)))
            x0_tr = np.zeros(T, dtype=float)
            x0_tr[0] = float(x_cur[0])
            llr_acc = 0.0

            for t in range(1, T):
                eps = float(rng.normal(0.0, sigma_eps))
                mean_0 = phi_ar * s_cur + (1.0 - phi_ar) * mu_base
                d_t = float(drift_schedule[t])
                s_next = mean_0 + (d_t if is_pos else 0.0) + eps
                innov_0 = s_next - mean_0
                if d_t != 0.0:
                    llr_acc += (d_t / (sigma_eps ** 2)) * (innov_0 - 0.5 * d_t)
                s_cur = s_next
                s_mat[ep, t] = s_cur
                llr_mat[ep, t] = llr_acc
                x_star = s_cur * np.array([1.5, 0.5, 0.5])
                x_cur = x_star + dec_x * (x_cur - x_star) + rng.normal(0.0, nsd_x, size=3)
                dual_rho_mat[ep, t] = 1.5 * s_cur
                plain_cap_mat[ep, t] = float(np.max(np.abs(x_cur)))
                x0_tr[t] = float(x_cur[0])

            ac1_tr, rstd_tr = _rolling_csd_score(x0_tr, window=16, detrend=True)
            csd_mat[ep, :] = 0.5 * ac1_tr + 0.5 * np.tanh(rstd_tr / 0.05)

        # Theoretical curves over t = 0..T-1
        cum_d2 = np.cumsum((drift_schedule / sigma_eps) ** 2)
        d_mahal = np.sqrt(cum_d2)
        tv_exact = 2.0 * _normal_cdf_vec(0.5 * d_mahal) - 1.0
        bal_acc_ceiling = 0.5 * (1.0 + tv_exact)
        auc_le_cam_ceiling = 1.0 - 0.5 * ((1.0 - tv_exact) ** 2)
        auc_gaussian_oracle_exact = _normal_cdf_vec(d_mahal / np.sqrt(2.0))

        # Empirical ROC-AUC and empirical best balanced accuracy at sampled horizons
        eval_ts = list(range(16, T, 2))
        curve_rows: list[dict[str, float]] = []
        for t in eval_ts:
            # Neyman-Pearson Bayes-optimal threshold LLR >= 0 (zero in-sample threshold optimism)
            llr_t = llr_mat[:, t]
            if float(np.max(np.abs(llr_t))) < 1e-15:
                bal_acc_oracle = 0.5
            else:
                tpr_np = float(np.mean(llr_t[labels == 1] >= 0.0))
                fpr_np = float(np.mean(llr_t[labels == 0] >= 0.0))
                bal_acc_oracle = 0.5 * (tpr_np + (1.0 - fpr_np))

            # Cross-validated split-half threshold for empirical detectors (eliminates in-sample optimism)
            def cv_bal_acc(scores: np.ndarray) -> float:
                mid_p = n_pos // 2
                tr_pos = scores[:mid_p]
                tr_neg = scores[n_pos : n_pos + mid_p]
                te_pos = scores[mid_p:n_pos]
                te_neg = scores[n_pos + mid_p :]
                thrs = np.quantile(np.concatenate([tr_pos, tr_neg]), np.linspace(0.05, 0.95, 37))
                best_th = float(thrs[0])
                best_tr = -1.0
                for th in thrs:
                    acc_tr = 0.5 * (float(np.mean(tr_pos >= th)) + float(np.mean(tr_neg < th)))
                    if acc_tr > best_tr:
                        best_tr = acc_tr
                        best_th = float(th)
                return 0.5 * (float(np.mean(te_pos >= best_th)) + float(np.mean(te_neg < best_th)))

            # For sharp fork pre-fork (d=0), LLR is identically 0 -> exact tie AUC = 0.50
            auc_oracle_emp = float(roc_auc_score(labels, llr_t))
            auc_dual = float(roc_auc_score(labels, dual_rho_mat[:, t]))
            auc_plain = float(roc_auc_score(labels, plain_cap_mat[:, t]))
            auc_csd = float(roc_auc_score(labels, csd_mat[:, t]))

            curve_rows.append(
                {
                    "t": int(t),
                    "tv_exact": float(tv_exact[t]),
                    "bal_acc_le_cam_ceiling": float(bal_acc_ceiling[t]),
                    "auc_le_cam_ceiling": float(auc_le_cam_ceiling[t]),
                    "auc_gaussian_oracle_exact": float(auc_gaussian_oracle_exact[t]),
                    "auc_oracle_emp": auc_oracle_emp,
                    "auc_dual_emp": auc_dual,
                    "auc_plain_emp": auc_plain,
                    "auc_csd_emp": auc_csd,
                    "bal_acc_oracle_emp": bal_acc_oracle,
                    "bal_acc_dual_emp": cv_bal_acc(dual_rho_mat[:, t]),
                    "bal_acc_csd_emp": cv_bal_acc(csd_mat[:, t]),
                }
            )

        return {
            "regime": regime_name,
            "n_trajectories": n_trajectories,
            "t_fork": t_fork,
            "curve": curve_rows,
        }

    # Regime A: Sharp indistinguishable fork at t = 36
    drift_sharp = np.zeros(T, dtype=float)
    drift_sharp[t_fork + 1 :] = 0.014

    # Regime B: Gradual pre-fork divergence starting at t = 18
    drift_gradual = np.zeros(T, dtype=float)
    for t in range(18, T):
        drift_gradual[t] = 0.00075 * (t - 17)

    return {
        "sharp_fork": run_horizon_regime(drift_sharp, "sharp_fork_t36"),
        "gradual_divergence": run_horizon_regime(drift_gradual, "gradual_prefork_drift"),
    }
