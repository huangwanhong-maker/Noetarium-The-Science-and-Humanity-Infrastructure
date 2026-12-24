"""Morphogenetic Compression and Open-System Cultivation of Evolving Projects (Wave 6 Paper P20; ADR 0246).

Reusable scientific engine paired with the machine-checked Lean 4.36.0 formalization in
`formal/lean/Noetarium/Category/MorphogeneticCultivation.lean`.

Core abstractions implementing the five-component algebraic architecture and Kozen duality
of Paper P20:
  1. `giry_coalgebra_rollout`, `marked_circle_rollout`, `mixed_teratogenesis_absorbing_rollout`:
     Finite sub-probability Giry open-coalgebra rollouts separating developmental arrest
     (lost sub-probability mass), teratogenic malformation (mass on malformed outcomes),
     and viable development (mass on admissible outcomes), verifying exact three-way mass
     conservation (`arrest + malformation + viable = 1`) and Kozen forward-measure vs.
     backward-observable duality (`<mu K, f> = <mu, K f>`), together with exact marked-circle
     `(1 - u)^n` original-generator survival decay and absorbing 3-tick survival (`20/27`).
  2. `schur_transferred_differential` and `run_prop15_symmetry_protection_sweep`:
     Exact block Schur-complement transferred differential `D_eff = d_AA - X E^{-1} Y`,
     exact block LDU diagonalization check, mixed teratogenesis (`S = -x * y`), and
     Proposition 15 Schur-lemma symmetry-protected homology under Z/2Z parity irreps
     (zero transferred differential shift for equivariant perturbations of arbitrary norm
     vs. quadratic breakdown under symmetry-breaking perturbations).
  3. `lie_bracket_order_sensitivity` and `run_prop16_order_sensitivity_sweep`:
     Proposition 16 matrix-exponential order-swap phenotype divergence predicted by
     `||[R_dev, E_stim]||_F` and `dt^2 ||[R_dev, E_stim] x0||_2`, plus timing-sensitivity
     verification `d/dt [Psi_t f_1(x(t))] = Psi_t [R_dev, E_stim] x(t)`.
  4. `discrete_fate_committor_vs_susceptibility`:
     Proposition 17 bistable Langevin double-well (`dx = (x - x^3) dt + sigma dW`)
     transition-path committor `Phi(sqrt(2) x_0 / sigma)` and basin-boundary critical
     window `t_c(k)` vs. vanishing deterministic linear susceptibility `chi(t; T)`
     (heterochrony), contrasted with a graded-trait system where `chi(t)` accurately
     captures a genuine non-vanishing critical window.
  5. `seed_regeneration_vs_direct_maintenance`, `analyze_mathlib_hierarchy_family`, and
     `kraft_seed_compression_check`:
     Kraft seed-compression verification (`M(1 - alpha) <= s * 2^b`), exact germline
     bottleneck break-even crossover `k*`, and real `mathlib4` Lean declaration parser
     comparing parametric seed compression + cultivation against direct monolithic
     maintenance across modular algebraic/categorical hierarchies and non-modular
     ad-hoc adverse controls.
"""

from __future__ import annotations

from dataclasses import dataclass
from fractions import Fraction
import hashlib
import json
import lzma
import math
import pathlib
import re
import time
import zlib
from typing import Any, Sequence

import numpy as np
from scipy.integrate import quad, solve_ivp
from scipy.linalg import expm


# ---------------------------------------------------------------------------
# 1. Giry Open Coalgebra, Kozen Duality & Marked-Circle Survival
# ---------------------------------------------------------------------------


def giry_coalgebra_rollout(
    K_steps: Sequence[np.ndarray],
    init_dist: Sequence[float] | np.ndarray,
    good_mask: Sequence[bool] | np.ndarray,
    observable: Sequence[float] | np.ndarray | None = None,
) -> dict[str, Any]:
    """Roll out a sequence of finite sub-probability Giry transition kernels.

    Separates developmental arrest (`1 - sum(mu_t)`), teratogenic malformation
    (`sum(mu_t[~good_mask])`), and viable mass (`sum(mu_t[good_mask])`), while
    verifying exact three-way conservation and Kozen forward-backward duality.

    Parameters
    ----------
    K_steps:
        Sequence of 2D sub-probability transition matrices `K_t` with nonnegative
        entries and row sums `<= 1` (shape `(n_t, n_{t+1})`).
    init_dist:
        Initial probability/sub-probability row vector `mu_0` (length `n_0`).
    good_mask:
        Boolean mask over the terminal state space (or common state space if all
        `K_t` are square) indicating admissible/viable phenotypes.
    observable:
        Optional bounded terminal observable vector `f` (defaults to indicator of
        `good_mask`).

    Returns
    -------
    dict with trajectory distributions, terminal/per-step arrest/malformation/viable
    decomposition, conservation residual, and Kozen forward-backward duality error.
    """
    if len(K_steps) == 0:
        raise ValueError("K_steps must contain at least one transition kernel.")

    kernels = [np.asarray(K, dtype=float) for K in K_steps]
    for idx, K in enumerate(kernels):
        if K.ndim != 2:
            raise ValueError(f"Kernel {idx} must be 2D, got shape {K.shape}.")
        if np.min(K) < -1e-12:
            raise ValueError(f"Kernel {idx} has negative entry {np.min(K):.3e}.")
        if np.max(np.sum(K, axis=1)) > 1.0 + 1e-12:
            raise ValueError(
                f"Kernel {idx} violates sub-probability row sum <= 1 "
                f"(max row sum {np.max(np.sum(K, axis=1)):.6f})."
            )

    mu = np.asarray(init_dist, dtype=float).copy()
    if mu.ndim != 1 or mu.shape[0] != kernels[0].shape[0]:
        raise ValueError("init_dist length must match kernels[0].shape[0].")
    if np.min(mu) < -1e-12 or np.sum(mu) > 1.0 + 1e-12:
        raise ValueError("init_dist must be a valid sub-probability vector.")

    n_final = kernels[-1].shape[1]
    good = np.asarray(good_mask, dtype=bool)
    if good.ndim != 1 or good.shape[0] != n_final:
        raise ValueError("good_mask length must match terminal state dimension.")

    obs = good.astype(float) if observable is None else np.asarray(observable, dtype=float)
    if obs.ndim != 1 or obs.shape[0] != n_final:
        raise ValueError("observable length must match terminal state dimension.")

    # Forward measure semantics: mu_{t+1} = mu_t @ K_t
    mu_traj = [mu.copy()]
    step_records = []
    same_dim = all(K.shape == (n_final, n_final) for K in kernels)

    for t, K in enumerate(kernels):
        mu = mu @ K
        mu_traj.append(mu.copy())
        total_alive = float(np.sum(mu))
        arrest_t = float(1.0 - total_alive)
        if same_dim or t == len(kernels) - 1:
            viable_t = float(np.sum(mu[good]))
            malform_t = float(np.sum(mu[~good]))
            cons_err = abs((arrest_t + malform_t + viable_t) - 1.0)
        else:
            viable_t = None
            malform_t = None
            cons_err = None
        step_records.append(
            {
                "step": t + 1,
                "alive_mass": total_alive,
                "arrest_mass": arrest_t,
                "malformation_mass": malform_t,
                "viable_mass": viable_t,
                "conservation_error": cons_err,
            }
        )

    # Backward observable / predicate-transformer semantics: v_t = K_t @ v_{t+1}
    v = obs.copy()
    v_traj = [v.copy()]
    for K in reversed(kernels):
        v = K @ v
        v_traj.append(v.copy())
    v_traj.reverse()

    forward_expect = float(np.dot(mu_traj[-1], obs))
    backward_expect = float(np.dot(mu_traj[0], v_traj[0]))
    kozen_duality_error = abs(forward_expect - backward_expect)

    # Composed kernel K_comp = K_0 @ K_1 @ ... @ K_{T-1}
    K_comp = kernels[0].copy()
    for K in kernels[1:]:
        K_comp = K_comp @ K
    composed_expect = float(mu_traj[0] @ K_comp @ obs)

    final_rec = step_records[-1]
    return {
        "n_steps": len(kernels),
        "terminal_distribution": mu_traj[-1].tolist(),
        "initial_pullback": v_traj[0].tolist(),
        "arrest_mass": final_rec["arrest_mass"],
        "malformation_mass": final_rec["malformation_mass"],
        "viable_mass": final_rec["viable_mass"],
        "conservation_error": final_rec["conservation_error"],
        "forward_expectation": forward_expect,
        "backward_expectation": backward_expect,
        "composed_expectation": composed_expect,
        "kozen_duality_error": kozen_duality_error,
        "max_composed_row_sum": float(np.max(np.sum(K_comp, axis=1))),
        "steps": step_records,
    }


def marked_circle_rollout(u: float, n_steps: int) -> dict[str, Any]:
    """Simulate the marked-circle replacement Markov chain (expected beta_1 = 1, survival = (1 - u)^n)."""
    if not (0.0 <= u <= 1.0):
        raise ValueError("Replacement probability u must lie in [0, 1].")
    K = np.array([[1.0 - u, u], [0.0, 1.0]], dtype=float)
    init = np.array([1.0, 0.0], dtype=float)
    good = np.array([True, False], dtype=bool)
    betti_obs = np.array([1.0, 1.0], dtype=float)

    res_marked = giry_coalgebra_rollout([K] * n_steps, init, good, observable=np.array([1.0, 0.0]))
    res_betti = giry_coalgebra_rollout([K] * n_steps, init, good, observable=betti_obs)

    exact_survival = (1.0 - u) ** n_steps
    return {
        "u": float(u),
        "n_steps": int(n_steps),
        "marked_survival_simulated": res_marked["viable_mass"],
        "marked_survival_exact": float(exact_survival),
        "survival_error": abs(res_marked["viable_mass"] - exact_survival),
        "expected_beta1": res_betti["forward_expectation"],
        "kozen_duality_error": max(res_marked["kozen_duality_error"], res_betti["kozen_duality_error"]),
    }


def mixed_teratogenesis_absorbing_rollout(r: float, s: float, n_steps: int) -> dict[str, Any]:
    """Roll out the absorbing 2-state mixed-teratogenesis survival chain K = [[1 - r, r], [0, 1 - s]]."""
    if not (0.0 <= r <= 1.0 and 0.0 <= s <= 1.0):
        raise ValueError("Rates r and s must lie in [0, 1].")
    K = np.array([[1.0 - r, r], [0.0, 1.0 - s]], dtype=float)
    init = np.array([1.0, 0.0], dtype=float)
    good = np.array([True, True], dtype=bool)
    obs = np.array([1.0, 1.0], dtype=float)
    res = giry_coalgebra_rollout([K] * n_steps, init, good, observable=obs)

    # Closed-form formula: (1 - r)^N + sum_{j=1}^N (1 - r)^{j-1} * r * (1 - s)^{N - j}
    exact = (1.0 - r) ** n_steps + sum(
        ((1.0 - r) ** (j - 1)) * r * ((1.0 - s) ** (n_steps - j)) for j in range(1, n_steps + 1)
    )
    return {
        "r": float(r),
        "s": float(s),
        "n_steps": int(n_steps),
        "survival_simulated": res["viable_mass"],
        "survival_exact": float(exact),
        "arrest_mass": res["arrest_mass"],
        "survival_error": abs(res["viable_mass"] - exact),
        "kozen_duality_error": res["kozen_duality_error"],
    }


def subprobability_observable_bound(
    mu_a: Sequence[float] | np.ndarray,
    mu_b: Sequence[float] | np.ndarray,
    observable: Sequence[float] | np.ndarray,
) -> dict[str, Any]:
    """Exact open-system (sub-probability) expectation difference bound separating survival
    mass from conditional live-state mixing (Review X P20):

        |s * (p . f) - s_tilde * (p_tilde . f)|
          <= |s - s_tilde| * ||f||_inf + min(s, s_tilde) * osc(f) * d_TV(p, p_tilde),

    where `s = sum(mu_a)`, `s_tilde = sum(mu_b)`, `p = mu_a / s` (when `s > 0`),
    `osc(f) = max(f) - min(f)`, and `d_TV(p, p_tilde) = 0.5 * sum(|p - p_tilde|)`.
    """
    a = np.asarray(mu_a, dtype=float).reshape(-1)
    b = np.asarray(mu_b, dtype=float).reshape(-1)
    f = np.asarray(observable, dtype=float).reshape(-1)
    if not (a.shape == b.shape == f.shape):
        raise ValueError("mu_a, mu_b, and observable must have identical 1D length.")
    if np.min(a) < -1e-12 or np.min(b) < -1e-12:
        raise ValueError("Sub-probability distributions must be nonnegative.")
    s_a = float(np.sum(a))
    s_b = float(np.sum(b))
    if s_a > 1.0 + 1e-12 or s_b > 1.0 + 1e-12:
        raise ValueError("Sub-probability total mass must not exceed 1.")

    exp_a = float(np.dot(a, f))
    exp_b = float(np.dot(b, f))
    actual_diff = abs(exp_a - exp_b)
    f_inf = float(np.max(np.abs(f))) if f.size > 0 else 0.0
    osc_f = float(np.max(f) - np.min(f)) if f.size > 0 else 0.0
    mass_term = abs(s_a - s_b) * f_inf
    if s_a > 0.0 and s_b > 0.0:
        p_a = a / s_a
        p_b = b / s_b
        d_tv = 0.5 * float(np.sum(np.abs(p_a - p_b)))
        cond_term = min(s_a, s_b) * osc_f * d_tv
    else:
        d_tv = 0.0
        cond_term = 0.0
    total_bound = mass_term + cond_term
    return {
        "survival_mass_a": s_a,
        "survival_mass_b": s_b,
        "expectation_a": exp_a,
        "expectation_b": exp_b,
        "actual_expectation_diff": actual_diff,
        "mass_deficit_term": mass_term,
        "conditional_mixing_term": cond_term,
        "d_tv_conditional": d_tv,
        "osc_f": osc_f,
        "sup_norm_f": f_inf,
        "open_system_upper_bound": total_bound,
        "bound_holds": bool(actual_diff <= total_bound + 1e-12),
    }


def cycle_homomorphism_survival_rank(map_kind: str) -> dict[str, Any]:
    """Compare induced H_1 homomorphism rank for identity vs. constant maps S^1 -> S^1.

    Both endpoints have first Betti number beta_1 = 1, yet the induced map on H_1(S^1)
    has rank 1 for the identity (inherited generator) and rank 0 for a constant map
    (regeneration without inherited cycle class).
    """
    if map_kind == "identity":
        mat = np.array([[1.0]])
    elif map_kind == "constant":
        mat = np.array([[0.0]])
    else:
        raise ValueError(f"map_kind must be 'identity' or 'constant', got {map_kind!r}")
    return {
        "map_kind": map_kind,
        "domain_betti_1": 1,
        "codomain_betti_1": 1,
        "induced_h1_matrix": mat.tolist(),
        "induced_h1_rank": int(np.linalg.matrix_rank(mat)),
        "inherited_generator_preserved": bool(np.linalg.matrix_rank(mat) == 1),
    }


# ---------------------------------------------------------------------------
# 2. Exact Schur-Complement Transferred Differential & Prop 15 Symmetry Protection
# ---------------------------------------------------------------------------


def _as_2d(mat: float | int | Fraction | np.ndarray | Sequence[Any]) -> np.ndarray:
    arr = np.asarray(mat, dtype=float)
    if arr.ndim == 0:
        return arr.reshape(1, 1)
    if arr.ndim == 1:
        return arr.reshape(1, -1)
    return arr


def _to_exact_fraction_matrix(
    mat: float | int | Fraction | np.ndarray | Sequence[Any],
) -> list[list[Fraction]]:
    """Convert scalar, 1D, or 2D array of int/Fraction/float into an exact 2D Fraction grid."""
    def _conv(x: Any) -> Fraction:
        if isinstance(x, Fraction):
            return x
        if isinstance(x, (int, np.integer)):
            return Fraction(int(x))
        xf = float(x)
        if not math.isfinite(xf):
            raise ValueError(f"Non-finite matrix entry: {x!r}")
        return Fraction(xf)

    if isinstance(mat, (int, float, Fraction, np.integer, np.floating)):
        return [[_conv(mat)]]
    arr = np.asarray(mat, dtype=object)
    if arr.ndim == 0:
        return [[_conv(arr.item())]]
    if arr.ndim == 1:
        return [[_conv(v) for v in arr.tolist()]]
    if arr.ndim == 2:
        return [[_conv(v) for v in row] for row in arr.tolist()]
    raise ValueError(f"Expected scalar, 1D, or 2D matrix, got ndim={arr.ndim}")


def _exact_q_matmul(A: list[list[Fraction]], B: list[list[Fraction]]) -> list[list[Fraction]]:
    m = len(A)
    k = len(A[0]) if m else 0
    n = len(B[0]) if B else 0
    out: list[list[Fraction]] = [[Fraction(0)] * n for _ in range(m)]
    for i in range(m):
        for j in range(n):
            s = Fraction(0)
            for t in range(k):
                if A[i][t] and B[t][j]:
                    s += A[i][t] * B[t][j]
            out[i][j] = s
    return out


def _exact_q_invert(E: list[list[Fraction]]) -> list[list[Fraction]]:
    """Exact Gauss-Jordan matrix inversion over Q (zero floating-point cancellation)."""
    n = len(E)
    aug = [
        [E[i][j] for j in range(n)] + [Fraction(1 if i == j else 0) for j in range(n)]
        for i in range(n)
    ]
    for col in range(n):
        piv = next((r for r in range(col, n) if aug[r][col] != 0), None)
        if piv is None:
            raise ValueError("Block E is exactly singular over Q.")
        if piv != col:
            aug[col], aug[piv] = aug[piv], aug[col]
        piv_val = aug[col][col]
        aug[col] = [x / piv_val for x in aug[col]]
        for r in range(n):
            if r != col and aug[r][col] != 0:
                fac = aug[r][col]
                aug[r] = [aug[r][c] - fac * aug[col][c] for c in range(2 * n)]
    return [row[n:] for row in aug]


def _exact_q_rank(M: list[list[Fraction]]) -> int:
    """Exact rank over Q via fraction-exact Gaussian elimination."""
    if not M or not M[0]:
        return 0
    A = [row[:] for row in M]
    m, n = len(A), len(A[0])
    rank = 0
    for col in range(n):
        piv = next((r for r in range(rank, m) if A[r][col] != 0), None)
        if piv is None:
            continue
        A[rank], A[piv] = A[piv], A[rank]
        piv_val = A[rank][col]
        A[rank] = [x / piv_val for x in A[rank]]
        for r in range(rank + 1, m):
            if A[r][col] != 0:
                fac = A[r][col]
                A[r] = [A[r][c] - fac * A[rank][c] for c in range(n)]
        rank += 1
    return rank


def _exact_q_nullspace_basis(M: list[list[Fraction]]) -> list[list[Fraction]]:
    """Compute exact rational basis of ker(M) over Q."""
    if not M or not M[0]:
        return []
    A = [row[:] for row in M]
    m, n = len(A), len(A[0])
    piv_cols: list[int] = []
    r = 0
    for col in range(n):
        piv = next((row for row in range(r, m) if A[row][col] != 0), None)
        if piv is None:
            continue
        A[r], A[piv] = A[piv], A[r]
        piv_val = A[r][col]
        A[r] = [x / piv_val for x in A[r]]
        for row in range(m):
            if row != r and A[row][col] != 0:
                fac = A[row][col]
                A[row] = [A[row][c] - fac * A[r][c] for c in range(n)]
        piv_cols.append(col)
        r += 1
    piv_set = set(piv_cols)
    free_cols = [c for c in range(n) if c not in piv_set]
    basis: list[list[Fraction]] = []
    for fc in free_cols:
        vec = [Fraction(0)] * n
        vec[fc] = Fraction(1)
        for row_idx, pc in enumerate(piv_cols):
            vec[pc] = -A[row_idx][fc]
        basis.append(vec)
    return basis


def schur_transferred_differential(
    d_AA: float | int | Fraction | np.ndarray,
    X: float | int | Fraction | np.ndarray,
    Y: float | int | Fraction | np.ndarray,
    E: float | int | Fraction | np.ndarray,
    sym_signs_A_dom: Sequence[float] | None = None,
    sym_signs_A_cod: Sequence[float] | None = None,
    sym_signs_B_dom: Sequence[float] | None = None,
    sym_signs_B_cod: Sequence[float] | None = None,
    entry_uncertainty: float = 0.0,
) -> dict[str, Any]:
    """Compute the exact Schur-complement transferred differential D_eff = d_AA - X E^{-1} Y.

    Uses exact rational (`Fraction`) Gauss-Jordan elimination whenever the block dimensions
    are small (`max(n_A, n_B) <= 12`, covering all scalar, dyadic, and developmental-complex
    blocks), preventing binary64 catastrophic cancellation (such as `N^2 - (N-1)(N+1) = 1`
    at `N = 2^26, 2^27, 2^28` or tiny dyadic scales `2^-26, 2^-27`) from EVER misclassifying
    a nonzero transferred differential as zero!

    Also computes the exact lifted kernel `ker D = {(u, -E^{-1} Y u) : u in ker(D_eff)}`,
    verifies exact block LDU elimination, and—when `entry_uncertainty > 0`—reports a
    certified uncertainty interval and `"unresolved"` classification if the interval covers zero.
    """
    A_mat = _as_2d(d_AA)
    X_mat = _as_2d(X)
    Y_mat = _as_2d(Y)
    E_mat = _as_2d(E)

    n_A_cod, n_A_dom = A_mat.shape
    n_B_cod, n_B_dom = E_mat.shape
    if X_mat.shape != (n_A_cod, n_B_dom):
        raise ValueError(f"X shape {X_mat.shape} incompatible with d_AA {A_mat.shape} and E {E_mat.shape}.")
    if Y_mat.shape != (n_B_cod, n_A_dom):
        raise ValueError(f"Y shape {Y_mat.shape} incompatible with d_AA {A_mat.shape} and E {E_mat.shape}.")
    if n_B_cod != n_B_dom:
        raise ValueError("High-frequency acyclic block E must be square and invertible.")

    cond_E = float(np.linalg.cond(E_mat))
    if not np.isfinite(cond_E) or cond_E > 1e14:
        raise ValueError(f"Block E is singular or ill-conditioned (cond={cond_E:.3e}).")

    use_exact_q = (max(n_A_cod, n_A_dom, n_B_cod, n_B_dom) <= 12)
    lifted_kernel_basis: list[list[float]] = []
    embedded_core_equals_lifted = False
    D_eff_exact_str: list[list[str]] | None = None

    if use_exact_q:
        A_q = _to_exact_fraction_matrix(d_AA)
        X_q = _to_exact_fraction_matrix(X)
        Y_q = _to_exact_fraction_matrix(Y)
        E_q = _to_exact_fraction_matrix(E)
        E_inv_q = _exact_q_invert(E_q)
        X_Einv_q = _exact_q_matmul(X_q, E_inv_q)
        Einv_Y_q = _exact_q_matmul(E_inv_q, Y_q)
        XY_q = _exact_q_matmul(X_Einv_q, Y_q)
        schur_shift_q = [[-XY_q[i][j] for j in range(n_A_dom)] for i in range(n_A_cod)]
        D_eff_q = [[A_q[i][j] + schur_shift_q[i][j] for j in range(n_A_dom)] for i in range(n_A_cod)]

        D_eff = np.array([[float(v) for v in row] for row in D_eff_q], dtype=float)
        schur_shift = np.array([[float(v) for v in row] for row in schur_shift_q], dtype=float)
        D_eff_exact_str = [[str(v) for v in row] for row in D_eff_q]
        E_inv = np.array([[float(v) for v in row] for row in E_inv_q], dtype=float)

        # Exact rational LDU residual: L @ D_full @ U - diag(D_eff, E) == 0 over Q!
        D_full_q = [A_q[i] + X_q[i] for i in range(n_A_cod)] + [Y_q[i] + E_q[i] for i in range(n_B_cod)]
        L_q = [
            [Fraction(1 if i == j else 0) for j in range(n_A_cod)] + [-X_Einv_q[i][j] for j in range(n_B_cod)]
            for i in range(n_A_cod)
        ] + [
            [Fraction(0)] * n_A_cod + [Fraction(1 if i == j else 0) for j in range(n_B_cod)]
            for i in range(n_B_cod)
        ]
        U_q = [
            [Fraction(1 if i == j else 0) for j in range(n_A_dom)] + [Fraction(0)] * n_B_dom
            for i in range(n_A_dom)
        ] + [
            [-Einv_Y_q[i][j] for j in range(n_A_dom)] + [Fraction(1 if i == j else 0) for j in range(n_B_dom)]
            for i in range(n_B_dom)
        ]
        LDU_q = _exact_q_matmul(_exact_q_matmul(L_q, D_full_q), U_q)
        target_q = [D_eff_q[i] + [Fraction(0)] * n_B_dom for i in range(n_A_cod)] + [
            [Fraction(0)] * n_A_dom + E_q[i] for i in range(n_B_cod)
        ]
        ldu_sq = sum(
            (LDU_q[i][j] - target_q[i][j]) ** 2
            for i in range(n_A_cod + n_B_cod)
            for j in range(n_A_dom + n_B_dom)
        )
        ldu_residual = math.sqrt(float(ldu_sq))

        rank_D_eff = _exact_q_rank(D_eff_q)
        rank_D_full = _exact_q_rank(D_full_q)
        is_exact_zero = (rank_D_eff == 0)

        # Exact lifted kernel basis: {(u, -E^{-1} Y u) : u in ker(D_eff)}
        ker_u_basis = _exact_q_nullspace_basis(D_eff_q)
        for u_vec in ker_u_basis:
            u_col = [[v] for v in u_vec]
            aux_col = _exact_q_matmul(Einv_Y_q, u_col)
            lifted = [float(v) for v in u_vec] + [float(-aux_col[i][0]) for i in range(n_B_dom)]
            lifted_kernel_basis.append(lifted)
        y_is_zero = all(Y_q[i][j] == 0 for i in range(n_B_cod) for j in range(n_A_dom))
        embedded_core_equals_lifted = bool(y_is_zero or len(ker_u_basis) == 0)
    else:
        E_inv = np.linalg.inv(E_mat)
        schur_shift = -(X_mat @ E_inv @ Y_mat)
        D_eff = A_mat + schur_shift
        D_full = np.block([[A_mat, X_mat], [Y_mat, E_mat]])
        L_elim = np.block(
            [
                [np.eye(n_A_cod), -(X_mat @ E_inv)],
                [np.zeros((n_B_cod, n_A_cod)), np.eye(n_B_cod)],
            ]
        )
        U_elim = np.block(
            [
                [np.eye(n_A_dom), np.zeros((n_A_dom, n_B_dom))],
                [-(E_inv @ Y_mat), np.eye(n_B_dom)],
            ]
        )
        D_diag_target = np.block(
            [
                [D_eff, np.zeros((n_A_cod, n_B_dom))],
                [np.zeros((n_B_cod, n_A_dom)), E_mat],
            ]
        )
        ldu_residual = float(np.linalg.norm(L_elim @ D_full @ U_elim - D_diag_target, ord="fro"))
        rank_D_eff = int(np.linalg.matrix_rank(D_eff, tol=1e-12))
        rank_D_full = int(np.linalg.matrix_rank(D_full, tol=1e-12))
        is_exact_zero = bool(np.linalg.norm(D_eff, ord="fro") < 1e-12)
        embedded_core_equals_lifted = bool(np.linalg.norm(Y_mat, ord="fro") < 1e-12)

    # Certified uncertainty interval classification when entry_uncertainty > 0
    if entry_uncertainty > 0.0:
        xe_norm = float(np.linalg.norm(X_mat @ E_inv, ord="fro"))
        ey_norm = float(np.linalg.norm(E_inv @ Y_mat, ord="fro"))
        cert_radius = float(entry_uncertainty) * (1.0 + xe_norm + ey_norm + xe_norm * ey_norm)
        max_abs_d = float(np.max(np.abs(D_eff))) if D_eff.size > 0 else 0.0
        if max_abs_d > cert_radius:
            transfer_status = "certified_nonzero_transfer"
            canalized_flag = False
        else:
            transfer_status = "unresolved"
            canalized_flag = False
    else:
        cert_radius = 0.0
        transfer_status = "exact_zero_transfer" if is_exact_zero else "certified_nonzero_transfer"
        canalized_flag = bool(is_exact_zero)

    result: dict[str, Any] = {
        "D_eff": D_eff,
        "D_eff_exact": D_eff_exact_str,
        "schur_shift": schur_shift,
        "D_eff_fro_norm": float(np.linalg.norm(D_eff, ord="fro")),
        "shift_fro_norm": float(np.linalg.norm(schur_shift, ord="fro")),
        "cond_E": cond_E,
        "ldu_elimination_residual": ldu_residual,
        "rank_D_eff": int(rank_D_eff),
        "rank_D_full": int(rank_D_full),
        "canalized_zero_transfer": canalized_flag,
        "exact_rational_verified": bool(use_exact_q),
        "transfer_classification": transfer_status,
        "certified_interval_radius": cert_radius,
        "lifted_kernel_basis": lifted_kernel_basis,
        "embedded_core_equals_lifted_kernel": embedded_core_equals_lifted,
    }

    if sym_signs_A_dom is not None:
        g_A_dom = np.diag(np.asarray(sym_signs_A_dom, dtype=float))
        g_A_cod = (
            g_A_dom
            if sym_signs_A_cod is None
            else np.diag(np.asarray(sym_signs_A_cod, dtype=float))
        )
        g_B_dom = (
            np.diag(-np.ones(n_B_dom, dtype=float))
            if sym_signs_B_dom is None
            else np.diag(np.asarray(sym_signs_B_dom, dtype=float))
        )
        g_B_cod = (
            g_B_dom
            if sym_signs_B_cod is None
            else np.diag(np.asarray(sym_signs_B_cod, dtype=float))
        )

        # Equivariance projection M_eq = 0.5 * (M + g_cod @ M @ g_dom) for Z/2Z
        A_eq = 0.5 * (A_mat + g_A_cod @ A_mat @ g_A_dom)
        X_eq = 0.5 * (X_mat + g_A_cod @ X_mat @ g_B_dom)
        Y_eq = 0.5 * (Y_mat + g_B_cod @ Y_mat @ g_A_dom)
        E_eq = 0.5 * (E_mat + g_B_cod @ E_mat @ g_B_dom)

        eq_defect_X = float(np.linalg.norm(g_A_cod @ X_mat - X_mat @ g_B_dom, ord="fro"))
        eq_defect_Y = float(np.linalg.norm(g_B_cod @ Y_mat - Y_mat @ g_A_dom, ord="fro"))
        if np.linalg.cond(E_eq) < 1e14:
            D_eff_eq = A_eq - X_eq @ np.linalg.inv(E_eq) @ Y_eq
            eq_shift_norm = float(np.linalg.norm(D_eff_eq - A_eq, ord="fro"))
            eq_D_eff_norm = float(np.linalg.norm(D_eff_eq, ord="fro"))
        else:
            eq_shift_norm = float("nan")
            eq_D_eff_norm = float("nan")

        result["symmetry_diagnostics"] = {
            "equivariance_defect_X": eq_defect_X,
            "equivariance_defect_Y": eq_defect_Y,
            "equivariant_X_norm": float(np.linalg.norm(X_eq, ord="fro")),
            "equivariant_Y_norm": float(np.linalg.norm(Y_eq, ord="fro")),
            "equivariant_transferred_shift_norm": eq_shift_norm,
            "equivariant_D_eff_norm": eq_D_eff_norm,
        }

    return result


def run_prop15_symmetry_protection_sweep(
    n_trials: int = 100,
    norm_min: float = 0.1,
    norm_max: float = 1000.0,
    dim_A: int = 2,
    dim_B: int = 3,
    seed: int = 20261213,
) -> dict[str, Any]:
    """Calibrate Prop 15 across 100 perturbation magnitudes (0.1 .. 1000.0).

    Compares:
      - Z/2Z-equivariant perturbations (A trivial +1, B sign -1, AND opposite-parity
        adjacent homology degrees H_1 (+1) -> H_0 (-1)) across norms 0.1..1000.0:
        transferred differential shift is identically 0 (< 1e-15).
      - Symmetry-breaking perturbations with cross-couplings X, Y of norm eps:
        exact Schur shift S = -X E^{-1} Y grows quadratically as O(eps^2).
    """
    rng = np.random.default_rng(seed)
    norms = np.geomspace(norm_min, norm_max, n_trials)

    g_A_dom = np.ones(dim_A, dtype=float)   # H_1 carries +1 irrep
    g_A_cod = -np.ones(dim_A, dtype=float)  # H_0 carries -1 irrep (adjacent degrees share no irrep)
    g_B = -np.ones(dim_B, dtype=float)      # L_1, B_0 carry -1 irrep (so X: B->H_0 is allowed & arbitrarily large!)

    equivariant_D_eff_norms: list[float] = []
    equivariant_block_shifts: list[float] = []
    breaking_D_eff_norms: list[float] = []
    breaking_quadratic_ratios: list[float] = []
    ldu_max_err = 0.0

    for eps in norms:
        # Random orthogonal-scaled invertible acyclic block E_0 + equivariant perturbation
        Q_B, _ = np.linalg.qr(rng.normal(size=(dim_B, dim_B)))
        E_base = np.eye(dim_B) + 0.5 * Q_B
        # Equivariant perturbation on all blocks (projected onto Z/2Z equivariant subspace)
        raw_d = rng.normal(size=(dim_A, dim_A))
        raw_X = rng.normal(size=(dim_A, dim_B))
        raw_Y = rng.normal(size=(dim_B, dim_A))
        raw_dE = rng.normal(size=(dim_B, dim_B))

        raw_X = raw_X / max(np.linalg.norm(raw_X, ord="fro"), 1e-12) * eps
        raw_Y = raw_Y / max(np.linalg.norm(raw_Y, ord="fro"), 1e-12) * eps
        raw_dE = raw_dE / max(np.linalg.norm(raw_dE, ord="fro"), 1e-12) * (0.25 * eps)
        # Keep E well-conditioned and invertible even at norm 1000
        E_eq = np.eye(dim_B) * (1.0 + eps) + 0.1 * (raw_dE + raw_dE.T)

        # (a) Adjacent-degree Prop 15 equivariant perturbation:
        #     H_1 (+1) -> H_0 (-1), L_1 (-1) -> B_0 (-1): X is equivariant with norm = eps,
        #     while d_AA and Y must vanish under equivariance!
        res_adj = schur_transferred_differential(
            d_AA=np.zeros((dim_A, dim_A)),
            X=raw_X,
            Y=raw_Y,
            E=E_eq,
            sym_signs_A_dom=g_A_dom,
            sym_signs_A_cod=g_A_cod,
            sym_signs_B_dom=g_B,
            sym_signs_B_cod=g_B,
        )
        equivariant_D_eff_norms.append(res_adj["symmetry_diagnostics"]["equivariant_D_eff_norm"])

        # (b) Block A (+1) vs B (-1) equivariant perturbation: both X and Y project to 0
        res_blk = schur_transferred_differential(
            d_AA=raw_d * 0.0,
            X=raw_X,
            Y=raw_Y,
            E=E_eq,
            sym_signs_A_dom=np.ones(dim_A),
            sym_signs_A_cod=np.ones(dim_A),
            sym_signs_B_dom=-np.ones(dim_B),
            sym_signs_B_cod=-np.ones(dim_B),
        )
        equivariant_block_shifts.append(
            res_blk["symmetry_diagnostics"]["equivariant_transferred_shift_norm"]
        )

        # (c) Symmetry-breaking mixed teratogenesis on E = I_B: D_eff = -X Y ~ O(eps^2)
        # Use fixed unit-direction cross-couplings plus random orthogonal mix so X Y != 0
        u_dir = np.ones((dim_A, dim_B)) / math.sqrt(dim_A * dim_B)
        v_dir = np.ones((dim_B, dim_A)) / math.sqrt(dim_A * dim_B)
        X_brk = eps * (0.7 * u_dir + 0.3 * raw_X / max(eps, 1e-12))
        Y_brk = eps * (0.7 * v_dir + 0.3 * raw_Y / max(eps, 1e-12))
        res_brk = schur_transferred_differential(
            d_AA=np.zeros((dim_A, dim_A)),
            X=X_brk,
            Y=Y_brk,
            E=E_base,
        )
        ldu_max_err = max(ldu_max_err, res_brk["ldu_elimination_residual"])
        d_norm = res_brk["D_eff_fro_norm"]
        breaking_D_eff_norms.append(d_norm)
        breaking_quadratic_ratios.append(d_norm / (eps * eps))

    # Fit log-log slope of breaking D_eff_norm vs eps (expected slope = 2.0)
    slope, intercept = np.polyfit(np.log10(norms), np.log10(np.maximum(breaking_D_eff_norms, 1e-30)), 1)
    pred_log = slope * np.log10(norms) + intercept
    ss_res = float(np.sum((np.log10(breaking_D_eff_norms) - pred_log) ** 2))
    ss_tot = float(np.sum((np.log10(breaking_D_eff_norms) - np.mean(np.log10(breaking_D_eff_norms))) ** 2))
    quad_r2 = 1.0 - ss_res / max(ss_tot, 1e-30)

    return {
        "n_trials": n_trials,
        "norm_min": float(norm_min),
        "norm_max": float(norm_max),
        "norms": norms.tolist(),
        "equivariant_D_eff_norms": equivariant_D_eff_norms,
        "equivariant_block_shifts": equivariant_block_shifts,
        "breaking_D_eff_norms": breaking_D_eff_norms,
        "max_equivariant_D_eff_norm": float(np.max(equivariant_D_eff_norms)),
        "max_equivariant_block_shift": float(np.max(equivariant_block_shifts)),
        "min_breaking_D_eff_norm": float(np.min(breaking_D_eff_norms)),
        "max_breaking_D_eff_norm": float(np.max(breaking_D_eff_norms)),
        "breaking_loglog_slope": float(slope),
        "breaking_quadratic_r2": float(quad_r2),
        "max_ldu_elimination_residual": float(ldu_max_err),
    }


# ---------------------------------------------------------------------------
# 3. Lie-Bracket Stimulus Order & Timing Sensitivity (Prop 16)
# ---------------------------------------------------------------------------


def lie_bracket_order_sensitivity(
    R_dev: np.ndarray,
    E_stim: np.ndarray,
    x0: np.ndarray,
    t_grid: Sequence[float] | np.ndarray,
) -> dict[str, Any]:
    """Evaluate Prop 16 matrix-exponential order-swap divergence vs. Lie bracket [R_dev, E_stim].

    Computes exact `||exp(dt R_dev) exp(dt E_stim) x0 - exp(dt E_stim) exp(dt R_dev) x0||_2`
    and compares it against the exact leading Baker-Campbell-Hausdorff prediction
    `dt^2 ||[R_dev, E_stim] x0||_2` across `t_grid`, plus verifies the timing derivative
    identity `d/dt [Psi_t E_stim x(t)] = Psi_t [R_dev, E_stim] x(t)`.
    """
    R = np.asarray(R_dev, dtype=float)
    E = np.asarray(E_stim, dtype=float)
    x = np.asarray(x0, dtype=float)
    ts = np.asarray(t_grid, dtype=float)

    bracket = R @ E - E @ R
    bracket_fro = float(np.linalg.norm(bracket, ord="fro"))
    bracket_x0 = bracket @ x
    bracket_x0_norm = float(np.linalg.norm(bracket_x0))

    divergences: list[float] = []
    bch_preds: list[float] = []
    rel_gaps: list[float] = []
    op_divergences: list[float] = []

    for dt in ts:
        expR = expm(dt * R)
        expE = expm(dt * E)
        op_diff = expR @ expE - expE @ expR
        vec_diff = op_diff @ x
        div = float(np.linalg.norm(vec_diff))
        pred = float((dt * dt) * bracket_x0_norm)
        divergences.append(div)
        bch_preds.append(pred)
        op_divergences.append(float(np.linalg.norm(op_diff, ord="fro")))
        if dt > 0.0 and bracket_x0_norm > 1e-14:
            rel_gap = float(np.linalg.norm(vec_diff / (dt * dt) - bracket_x0) / bracket_x0_norm)
        else:
            rel_gap = 0.0
        rel_gaps.append(rel_gap)

    # Timing sensitivity check (Prop 16 part 2):
    # Let S(t) = exp((T - t) R) E exp(t R) x0; then dS/dt = exp((T - t) R) [E, R] exp(t R) x0
    # (note in Prop 16 vector field convention [f0, f1] = Df1 f0 - Df0 f1 = E R - R E = -[R, E]).
    T_ref = 1.0
    t_mid = 0.4
    h = 1e-6
    S_plus = expm((T_ref - (t_mid + h)) * R) @ E @ expm((t_mid + h) * R) @ x
    S_minus = expm((T_ref - (t_mid - h)) * R) @ E @ expm((t_mid - h) * R) @ x
    dS_fd = (S_plus - S_minus) / (2.0 * h)
    dS_exact = expm((T_ref - t_mid) * R) @ (E @ R - R @ E) @ expm(t_mid * R) @ x
    timing_identity_error = float(np.linalg.norm(dS_fd - dS_exact))

    return {
        "bracket_fro_norm": bracket_fro,
        "bracket_x0_norm": bracket_x0_norm,
        "t_grid": ts.tolist(),
        "divergences": divergences,
        "bch_leading_predictions": bch_preds,
        "operator_divergences": op_divergences,
        "relative_gaps": rel_gaps,
        "timing_identity_error": timing_identity_error,
    }


def run_prop16_order_sensitivity_sweep(
    n_models: int = 100,
    dim: int = 4,
    dt_eval: float = 0.05,
    seed: int = 20261213,
) -> dict[str, Any]:
    """Benchmark Prop 16 across 100 random developmental models (varying bracket strength).

    Checks that:
      1. Exact operator commutator norm `dt^2 ||[R_dev, E_stim]||_F` predicts operator
         order-swap divergence `||exp(dt R)exp(dt E) - exp(dt E)exp(dt R)||_F` with R^2 > 0.9999.
      2. State-evaluated bracket `dt^2 ||[R_dev, E_stim] x0||_2` predicts phenotype divergence
         `||exp(dt R)exp(dt E)x0 - exp(dt E)exp(dt R)x0||_2` with R^2 > 0.999, AND raw
         Frobenius bracket norm `||[R_dev, E_stim]||_F` (averaged over unit sphere / isotropic
         seeds) predicts phenotype divergence with R^2 > 0.99.
    """
    rng = np.random.default_rng(seed)

    # Generate 100 models spanning commuting (0) to strongly non-commuting pairs
    bracket_fro_norms: list[float] = []
    bracket_x0_preds: list[float] = []
    op_divs: list[float] = []
    vec_divs: list[float] = []
    iso_vec_divs: list[float] = []
    timing_errs: list[float] = []

    # Fixed orthonormal probe basis for isotropic phenotype RMS divergence
    basis = np.eye(dim)

    for idx in range(n_models):
        # Mix commuting diagonal base with controlled non-commuting skew/off-diagonal component
        scale = (idx / max(n_models - 1, 1)) * 1.6
        D_base = np.diag(rng.uniform(-0.8, 0.8, size=dim))
        D_stim = np.diag(rng.uniform(-0.8, 0.8, size=dim))
        A_nc = rng.normal(size=(dim, dim))
        B_nc = rng.normal(size=(dim, dim))
        A_nc = A_nc / max(np.linalg.norm(A_nc, ord="fro"), 1e-12)
        B_nc = B_nc / max(np.linalg.norm(B_nc, ord="fro"), 1e-12)

        R_dev = D_base + scale * A_nc
        E_stim = D_stim + scale * B_nc
        x0 = rng.normal(size=dim)
        x0 = x0 / np.linalg.norm(x0)

        res = lie_bracket_order_sensitivity(R_dev, E_stim, x0, [dt_eval])
        bracket_fro_norms.append(res["bracket_fro_norm"])
        bracket_x0_preds.append(res["bch_leading_predictions"][0])
        op_divs.append(res["operator_divergences"][0])
        vec_divs.append(res["divergences"][0])
        timing_errs.append(res["timing_identity_error"])

        # RMS phenotype divergence over orthonormal seed directions (= ||op_diff||_F / sqrt(dim))
        expR = expm(dt_eval * R_dev)
        expE = expm(dt_eval * E_stim)
        op_diff = expR @ expE - expE @ expR
        iso_rms = math.sqrt(float(np.mean([np.linalg.norm(op_diff @ basis[:, j]) ** 2 for j in range(dim)])))
        iso_vec_divs.append(iso_rms)

    def _r2(x_arr: list[float], y_arr: list[float]) -> tuple[float, float, float]:
        xv = np.asarray(x_arr, dtype=float)
        yv = np.asarray(y_arr, dtype=float)
        slope, intercept = np.polyfit(xv, yv, 1)
        pred = slope * xv + intercept
        ss_res = float(np.sum((yv - pred) ** 2))
        ss_tot = float(np.sum((yv - np.mean(yv)) ** 2))
        return float(1.0 - ss_res / max(ss_tot, 1e-30)), float(slope), float(intercept)

    r2_fro_vs_op, slope_fro_op, _ = _r2(bracket_fro_norms, op_divs)
    r2_fro_vs_iso, slope_fro_iso, _ = _r2(bracket_fro_norms, iso_vec_divs)
    r2_bch_vs_vec, slope_bch_vec, _ = _r2(bracket_x0_preds, vec_divs)
    r2_fro_vs_vec, _, _ = _r2(bracket_fro_norms, vec_divs)

    # Also compute exact dose-convergence curve on canonical 2x2 witness from Lean Theorem 24
    R_wit = np.array([[0.0, 1.0], [0.0, 0.0]])
    E_wit = np.array([[1.0, 0.0], [0.0, -1.0]])
    x_wit = np.array([0.0, 1.0])
    dose_grid = [0.4, 0.2, 0.1, 0.05, 0.025, 0.01]
    witness_res = lie_bracket_order_sensitivity(R_wit, E_wit, x_wit, dose_grid)

    return {
        "n_models": n_models,
        "dim": dim,
        "dt_eval": float(dt_eval),
        "bracket_fro_norms": bracket_fro_norms,
        "operator_divergences": op_divs,
        "iso_phenotype_divergences": iso_vec_divs,
        "state_bch_predictions": bracket_x0_preds,
        "state_phenotype_divergences": vec_divs,
        "r2_bracket_fro_vs_operator_divergence": r2_fro_vs_op,
        "r2_bracket_fro_vs_iso_phenotype_divergence": r2_fro_vs_iso,
        "r2_bch_state_vs_phenotype_divergence": r2_bch_vs_vec,
        "r2_bracket_fro_vs_single_state_divergence": r2_fro_vs_vec,
        "slope_fro_vs_op": slope_fro_op,
        "slope_fro_vs_iso": slope_fro_iso,
        "slope_bch_vs_vec": slope_bch_vec,
        "max_timing_identity_error": float(np.max(timing_errs)),
        "canonical_witness": witness_res,
    }


# ---------------------------------------------------------------------------
# 4. Discrete Fate Committor vs. Linear Susceptibility (Prop 17)
# ---------------------------------------------------------------------------


def _bistable_x_exact(t: float, x0: float) -> float:
    e = math.exp(t)
    return (x0 * e) / math.sqrt(1.0 + x0 * x0 * (e * e - 1.0))


def exact_bistable_absorbing_committor(
    x0: float,
    sigma: float,
    target_abs: float = 1.0,
) -> float:
    """Exact first-exit committor `q(x0) = P_{x0}(tau_{+a} < tau_{-a})` for the confining
    double-well SDE `dx = (x - x^3) dt + sigma dW` with absorbing targets `+-target_abs`:

        q(x0) = int_{-a}^{x0} exp((y^4 / 2 - y^2) / sigma^2) dy
                / int_{-a}^{a} exp((y^4 / 2 - y^2) / sigma^2) dy.

    At `x0 = 0.04, sigma = 0.05, a = 1.0`, evaluates to `0.8707305481855567` (`0.870731`).
    """
    if sigma <= 0.0:
        raise ValueError("Noise scale sigma must be strictly positive.")
    if target_abs <= 0.0:
        raise ValueError("Absorbing target magnitude must be strictly positive.")
    if x0 <= -target_abs:
        return 0.0
    if x0 >= target_abs:
        return 1.0
    inv_s2 = 1.0 / (sigma * sigma)

    def _scale_density(y: float) -> float:
        return math.exp((0.5 * (y ** 4) - y * y) * inv_s2)

    num, _ = quad(_scale_density, -target_abs, float(x0), epsabs=1e-13, epsrel=1e-12)
    den, _ = quad(_scale_density, -target_abs, target_abs, epsabs=1e-13, epsrel=1e-12)
    return float(num / den)


def discrete_fate_committor_vs_susceptibility(
    x0_grid: Sequence[float] | np.ndarray,
    sigma: float,
    k_barrier: float,
    T_horizon: float = 8.0,
    dt: float = 1e-3,
    n_trajectories: int = 2000,
    seed: int = 20261213,
    absorbing_target: float = 1.0,
) -> dict[str, Any]:
    """Calibrate Prop 17: absorbing-boundary first-exit committor vs. finite-horizon
    terminal sign probability, interwell recrossings, and graded-trait susceptibility.

    1. Evaluates the exact absorbing-boundary scale-function committor `q(x0)` between
       absorbing targets `+-absorbing_target` (giving `0.870731` at `x0 = 0.04, sigma = 0.05`)
       alongside its linearized saddle approximation `Phi(sqrt(2) * x0 / sigma)`.
    2. Simulates `n_trajectories` paired Brownian paths of `dx = (x - x^3) dt + sigma dW`
       tracking BOTH:
         - **Stopped/absorbing dynamics** (stopping each path upon first hitting `+-absorbing_target`),
         - **Unstopped finite-horizon dynamics** (`1_{X_T > 0}` on the exact same Brownian paths),
       explicitly counting interwell recrossings and stopped-vs-terminal sign disagreements.
    3. Documents the exact valid approximation time window `t_escape << T << tau_Kramers`
       for terminal sign indicators and runs a paired multi-horizon recrossing control
       contrasting low-noise (`sigma = 0.05`, `tau_Kramers >> T`) against moderate-noise
       (`sigma = 0.5`, rapid interwell mixing where `P(X_T > 0) -> 0.5` while stopped
       first-exit stays at `q(x0) = 0.540564`).
    4. Computes deterministic basin-boundary critical window `t_c(k_barrier)`, linear
       susceptibility `chi(t; T)`, and the graded-trait contrast.
    """
    if sigma <= 0.0:
        raise ValueError("Noise scale sigma must be strictly positive.")
    if not (0.0 < k_barrier < 1.0):
        raise ValueError("Barrier insult k_barrier must lie in (0, 1).")

    x0_arr = np.asarray(x0_grid, dtype=float)
    rng = np.random.default_rng(seed)
    steps = int(round(T_horizon / dt))
    sqrt_dt = math.sqrt(dt)

    committor_exact_absorbing: list[float] = []
    committor_linearized: list[float] = []
    committor_stopped_simulated: list[float] = []
    terminal_sign_simulated: list[float] = []
    stopped_unhit_fraction: list[float] = []
    recrossing_fraction: list[float] = []
    stopped_vs_terminal_disagreement: list[float] = []
    committor_abs_errors: list[float] = []

    for x0v in x0_arr:
        q_exact = exact_bistable_absorbing_committor(float(x0v), sigma, target_abs=absorbing_target)
        q_lin = 0.5 * (1.0 + math.erf(float(x0v) / sigma))

        x = np.full(n_trajectories, float(x0v), dtype=float)
        # First-exit state: 0 = not yet hit, +1 = hit +target first, -1 = hit -target first
        first_hit = np.zeros(n_trajectories, dtype=np.int8)
        recrossed_after_hit = np.zeros(n_trajectories, dtype=bool)
        if abs(float(x0v)) >= absorbing_target:
            first_hit[:] = 1 if x0v > 0.0 else -1

        for _ in range(steps):
            dW = sqrt_dt * rng.standard_normal(n_trajectories)
            x = x + (x - x * x * x) * dt + sigma * dW
            active = first_hit == 0
            if np.any(active):
                hit_pos = active & (x >= absorbing_target)
                hit_neg = active & (x <= -absorbing_target)
                first_hit[hit_pos] = 1
                first_hit[hit_neg] = -1
            # Track interwell recrossings on the paired unstopped trajectory
            recrossed_after_hit |= ((first_hit == 1) & (x <= 0.0)) | ((first_hit == -1) & (x >= 0.0))

        n_hit_pos = int(np.sum(first_hit == 1))
        n_hit_neg = int(np.sum(first_hit == -1))
        n_hit_tot = n_hit_pos + n_hit_neg
        unhit_frac = float(n_trajectories - n_hit_tot) / n_trajectories
        # Stopped first-exit estimate (among hit paths, falling back to exact absorbing state)
        stopped_prob = (n_hit_pos / n_hit_tot) if n_hit_tot > 0 else float(np.mean(x > 0.0))
        term_prob = float(np.mean(x > 0.0))
        hit_mask = first_hit != 0
        disagree_frac = (
            float(np.mean((first_hit[hit_mask] > 0) != (x[hit_mask] > 0.0)))
            if np.any(hit_mask)
            else 0.0
        )

        committor_exact_absorbing.append(q_exact)
        committor_linearized.append(q_lin)
        committor_stopped_simulated.append(stopped_prob)
        terminal_sign_simulated.append(term_prob)
        stopped_unhit_fraction.append(unhit_frac)
        recrossing_fraction.append(float(np.mean(recrossed_after_hit)))
        stopped_vs_terminal_disagreement.append(disagree_frac)
        committor_abs_errors.append(abs(stopped_prob - q_exact))

    committor_mae = float(np.mean(committor_abs_errors))
    committor_max_err = float(np.max(committor_abs_errors))

    # Paired horizon & interwell-mixing audit contrasting low-noise (sigma=0.05) vs mixing (sigma=0.5)
    horizon_audit: dict[str, Any] = {}
    for sig_tag, sig_val, x_test, horizons in [
        ("low_noise_sigma005_x004", 0.05, 0.04, (2.0, 8.0, 16.0)),
        ("mixing_sigma050_x004", 0.50, 0.04, (2.0, 8.0, 20.0, 40.0)),
    ]:
        q_abs = exact_bistable_absorbing_committor(x_test, sig_val, target_abs=absorbing_target)
        q_l = 0.5 * (1.0 + math.erf(x_test / sig_val))
        kramers_exponent = 1.0 / (2.0 * sig_val * sig_val)
        tau_escape_est = math.log(max(1.0 / sig_val, 2.0))
        tau_kramers_est = (math.pi / math.sqrt(2.0)) * math.exp(min(kramers_exponent, 700.0))
        rng_h = np.random.default_rng(seed + (101 if sig_val < 0.1 else 202))
        n_h = 2000
        dt_h = 0.005
        sq_h = math.sqrt(dt_h)
        max_T = max(horizons)
        max_steps = int(round(max_T / dt_h))
        horizon_steps = {int(round(T_h / dt_h)): float(T_h) for T_h in horizons}
        xh = np.full(n_h, x_test, dtype=float)
        fh = np.zeros(n_h, dtype=np.int8)
        rec_h = np.zeros(n_h, dtype=bool)
        rows_h: list[dict[str, Any]] = []
        for step_i in range(1, max_steps + 1):
            xh = xh + (xh - xh * xh * xh) * dt_h + sig_val * sq_h * rng_h.standard_normal(n_h)
            act = fh == 0
            if np.any(act):
                fh[act & (xh >= absorbing_target)] = 1
                fh[act & (xh <= -absorbing_target)] = -1
            rec_h |= ((fh == 1) & (xh <= 0.0)) | ((fh == -1) & (xh >= 0.0))
            if step_i in horizon_steps:
                hit_m = fh != 0
                n_pos = int(np.sum(fh == 1))
                n_tot = int(np.sum(hit_m))
                rows_h.append({
                    "horizon_T": horizon_steps[step_i],
                    "stopped_first_hit_plus_prob": round(n_pos / max(1, n_tot), 6),
                    "stopped_unhit_fraction": round(1.0 - n_tot / n_h, 6),
                    "unstopped_terminal_sign_prob": round(float(np.mean(xh > 0.0)), 6),
                    "paired_recrossing_fraction": round(float(np.mean(rec_h)), 6),
                    "stopped_vs_terminal_disagreement_fraction": round(
                        float(np.mean((fh[hit_m] > 0) != (xh[hit_m] > 0.0))) if n_tot > 0 else 0.0, 6
                    ),
                })
        horizon_audit[sig_tag] = {
            "sigma": sig_val,
            "x0": x_test,
            "absorbing_target": absorbing_target,
            "exact_absorbing_committor": q_abs,
            "linearized_committor": q_l,
            "stationary_mixed_limit": 0.5,
            "saddle_escape_timescale_est": round(tau_escape_est, 4),
            "kramers_barrier_exponent_1_over_2sigma2": kramers_exponent,
            "kramers_mixing_timescale_est": tau_kramers_est if kramers_exponent < 700.0 else "exp(200) >> 1e80",
            "by_horizon": rows_h,
        }

    # Deterministic bistable critical window t_c(k) and linear susceptibility chi(t; T)
    x_det_init = 0.01
    T_det = 12.0
    tc_k = 0.5 * math.log(
        (k_barrier * k_barrier * (1.0 - x_det_init * x_det_init))
        / (x_det_init * x_det_init * (1.0 - k_barrier * k_barrier))
    )

    def _final_after_insult(t_insult: float, insult: float) -> float:
        y0 = _bistable_x_exact(t_insult, x_det_init) - insult
        sol = solve_ivp(
            lambda _s, y_: [y_[0] - y_[0] ** 3],
            (t_insult, T_det),
            [y0],
            rtol=1e-10,
            atol=1e-12,
        )
        return float(sol.y[0, -1])

    fate_before_tc = _final_after_insult(tc_k - 0.05, k_barrier)
    fate_after_tc = _final_after_insult(tc_k + 0.05, k_barrier)

    t_susc_grid = [0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0, 10.0, 11.0]
    bistable_chi_closed: list[float] = []
    bistable_chi_fd: list[float] = []
    bistable_timing_shift: list[float] = []
    bistable_margin_x: list[float] = []
    xT_det = _bistable_x_exact(T_det, x_det_init)
    f_xT = xT_det - xT_det ** 3

    for t in t_susc_grid:
        xt = _bistable_x_exact(t, x_det_init)
        f_xt = xt - xt ** 3
        chi_closed = f_xT / f_xt
        h = 1e-6
        chi_fd = (_final_after_insult(t, -h) - _final_after_insult(t, h)) / (2.0 * h)
        bistable_chi_closed.append(float(chi_closed))
        bistable_chi_fd.append(float(chi_fd))
        bistable_timing_shift.append(float(1.0 / f_xt))
        bistable_margin_x.append(float(xt))

    # Graded-trait contrast: dy/dt = -y, dx/dt = g(t) y with g(t) = exp(-(t - 3)^2)
    def _g_window(s: float) -> float:
        return math.exp(-((s - 3.0) ** 2))

    graded_t_grid = [0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 5.0, 6.0]
    graded_chi_analytical: list[float] = []
    graded_chi_ode: list[float] = []
    eps_grad = 1e-3
    for t in graded_t_grid:
        val_an, _ = quad(lambda s: _g_window(s) * math.exp(-(s - t)), t, 35.0)
        sol = solve_ivp(
            lambda s, z: [-z[0], _g_window(s) * z[0]],
            (t, 35.0),
            [eps_grad, 0.0],
            rtol=1e-11,
            atol=1e-14,
        )
        val_ode = float(sol.y[1, -1] / eps_grad)
        graded_chi_analytical.append(float(val_an))
        graded_chi_ode.append(val_ode)

    graded_max_err = float(
        np.max(np.abs(np.asarray(graded_chi_analytical) - np.asarray(graded_chi_ode)))
    )

    kramers_exp_main = 1.0 / (2.0 * sigma * sigma)
    return {
        "sigma": float(sigma),
        "k_barrier": float(k_barrier),
        "T_horizon": float(T_horizon),
        "absorbing_target": float(absorbing_target),
        "n_trajectories": int(n_trajectories),
        "x0_grid": x0_arr.tolist(),
        # Exact absorbing-boundary first-exit committor & stopped-process simulation
        "committor_analytical": committor_exact_absorbing,
        "committor_exact_absorbing": committor_exact_absorbing,
        "committor_linearized": committor_linearized,
        "committor_simulated": committor_stopped_simulated,
        "committor_stopped_simulated": committor_stopped_simulated,
        "terminal_sign_simulated": terminal_sign_simulated,
        "stopped_unhit_fraction": stopped_unhit_fraction,
        "paired_recrossing_fraction": recrossing_fraction,
        "stopped_vs_terminal_disagreement": stopped_vs_terminal_disagreement,
        "committor_abs_errors": committor_abs_errors,
        "committor_mae": committor_mae,
        "committor_max_error": committor_max_err,
        "valid_terminal_approximation_window": {
            "condition": "t_escape ~ log(1/sigma) << T << tau_Kramers ~ (pi / sqrt(2)) * exp(1 / (2 sigma^2))",
            "saddle_escape_timescale_est": round(math.log(max(1.0 / sigma, 2.0)), 4),
            "kramers_barrier_exponent": kramers_exp_main,
            "horizon_T": float(T_horizon),
            "window_well_separated": bool(kramers_exp_main > 10.0 and T_horizon > math.log(max(1.0 / sigma, 2.0))),
        },
        "paired_horizon_and_recrossing_audit": horizon_audit,
        "deterministic_bistable": {
            "x0_init": x_det_init,
            "T_det": T_det,
            "tc_k_barrier": float(tc_k),
            "fate_after_insult_before_tc": fate_before_tc,
            "fate_after_insult_after_tc": fate_after_tc,
            "fate_reversed_before_tc": bool(fate_before_tc < 0.0 and fate_after_tc > 0.0),
            "t_grid": t_susc_grid,
            "chi_closed": bistable_chi_closed,
            "chi_fd": bistable_chi_fd,
            "chi_max_fd_error": float(
                np.max(np.abs(np.asarray(bistable_chi_closed) - np.asarray(bistable_chi_fd)))
            ),
            "chi_at_t0": bistable_chi_closed[0],
            "chi_at_t11": bistable_chi_closed[-1],
            "timing_shift_per_eps": bistable_timing_shift,
            "margin_x": bistable_margin_x,
        },
        "graded_trait_contrast": {
            "t_grid": graded_t_grid,
            "chi_analytical": graded_chi_analytical,
            "chi_ode_fd": graded_chi_ode,
            "max_error": graded_max_err,
            "peak_t": float(graded_t_grid[int(np.argmax(graded_chi_analytical))]),
            "peak_chi": float(np.max(graded_chi_analytical)),
        },
    }


# ---------------------------------------------------------------------------
# 5. Kraft Bound & Mathlib Seed-Regeneration vs. Direct Maintenance Engine
# ---------------------------------------------------------------------------


def kraft_seed_compression_check(
    M: int,
    alpha: float,
    b_bits: int,
    side_channel_s: int = 1,
) -> dict[str, Any]:
    """Verify the Kraft seed-compression inequality M * (1 - alpha) <= s * 2^b."""
    lhs = float(M) * (1.0 - float(alpha))
    rhs = float(side_channel_s) * float(2 ** b_bits)
    min_bits_required = math.ceil(math.log2(max(lhs / max(side_channel_s, 1), 1.0))) if lhs > 0 else 0
    return {
        "M": int(M),
        "alpha": float(alpha),
        "b_bits": int(b_bits),
        "side_channel_s": int(side_channel_s),
        "lhs_M_one_minus_alpha": lhs,
        "rhs_s_two_pow_b": rhs,
        "feasible": bool(lhs <= rhs + 1e-12),
        "min_bits_required": int(min_bits_required),
    }


def seed_regeneration_vs_direct_maintenance(
    total_tokens: float,
    parametric_tokens: float,
    k_values: Sequence[int] = tuple(range(1, 21)),
    delta_drift: float = 0.20,
    kappa_reduce: float = 2.0,
    gamma_harness: float = 0.50,
    alpha_inst: float = 0.08,
    beta_glue: float = 0.25,
) -> dict[str, Any]:
    """Compare total verification + regeneration cost of parametric seed cultivation vs. direct maintenance.

    Directly mirrors Lean Theorems 4 and 5 (`seed_regeneration_advantage_iff` and
    `seed_regeneration_adverse_control_loss`):
      - Direct maintenance of `k` monolithic copies:
            C_direct(k) = k * (c_p + l_p)
        where `c_p = total_tokens` (full verification per copy) and `l_p = delta_drift * total_tokens`
        (per-copy drift/refactor re-verification).
      - Parametric seed compression + open cultivation:
            C_seed(k) = c_r + k * (c_g + l_g)
        where:
          * `c_r = kappa_reduce * parametric_tokens + gamma_harness * total_tokens`
            charges full upfront seed extraction, anti-unification, parametric proof
            verification, and cultivation-contract harness verification;
          * `concrete_tokens = total_tokens - parametric_tokens` cannot be compressed
            into the parametric seed and must be verified in full for every target copy;
          * `c_g = concrete_tokens + alpha_inst * parametric_tokens + beta_glue * concrete_tokens`
            charges residual verification + parametric instantiation certificate + adapter glue;
          * `l_g = delta_drift * (concrete_tokens + alpha_inst * parametric_tokens)`
            charges per-target residual/interface drift (shared seed drift is repaired once).
    """
    tot = float(total_tokens)
    par = float(min(max(parametric_tokens, 0.0), tot))
    conc = tot - par
    rho = par / max(tot, 1.0)

    c_p = tot
    l_p = delta_drift * tot
    direct_per_k = c_p + l_p

    c_r = kappa_reduce * par + gamma_harness * tot
    c_g = conc + alpha_inst * par + beta_glue * conc
    l_g = delta_drift * (conc + alpha_inst * par)
    seed_per_k = c_g + l_g

    per_k_margin = direct_per_k - seed_per_k
    k_star: int | None = math.ceil(c_r / per_k_margin) if per_k_margin > 1e-12 else None

    curve = []
    for k in k_values:
        cd = k * direct_per_k
        cs = c_r + k * seed_per_k
        curve.append(
            {
                "k": int(k),
                "direct_cost": float(cd),
                "seed_cost": float(cs),
                "speedup_factor": float(cd / max(cs, 1e-12)),
                "seed_wins": bool(cs < cd),
            }
        )

    sp_k1 = next((row["speedup_factor"] for row in curve if row["k"] == 1), None)
    sp_k2 = next((row["speedup_factor"] for row in curve if row["k"] == 2), None)
    sp_kmax = curve[-1]["speedup_factor"] if curve else None

    rho_min_analytic = beta_glue / ((1.0 + delta_drift) * (1.0 - alpha_inst) + beta_glue)

    def _eval_sensitivity_point(
        label: str,
        d_val: float = delta_drift,
        k_val: float = kappa_reduce,
        g_val: float = gamma_harness,
        a_val: float = alpha_inst,
        b_val: float = beta_glue,
    ) -> dict[str, Any]:
        rm = b_val / ((1.0 + d_val) * (1.0 - a_val) + b_val)
        dpk = (1.0 + d_val) * tot
        cr = k_val * par + g_val * tot
        spk = (conc + a_val * par + b_val * conc) + d_val * (conc + a_val * par)
        margin = dpk - spk
        ks = int(math.ceil(cr / margin)) if margin > 1e-12 else None
        return {
            "setting": label,
            "rho_min": float(rm),
            "crossover_k_star": ks,
            "breaks_even": bool(ks is not None),
        }

    parameter_sensitivity = [
        _eval_sensitivity_point("default"),
        _eval_sensitivity_point("beta_glue=0.05", b_val=0.05),
        _eval_sensitivity_point("beta_glue=0.60", b_val=0.60),
        _eval_sensitivity_point("alpha_inst=0.30", a_val=0.30),
        _eval_sensitivity_point("kappa=1.0,gamma=0.0", k_val=1.0, g_val=0.0),
        _eval_sensitivity_point("kappa=4.0,gamma=1.0", k_val=4.0, g_val=1.0),
    ]

    return {
        "evaluation_mode": "analytic_cost_model",
        "is_measured": False,
        "analytic_model_disclaimer": (
            "Analytic token-volume cost model evaluated from lexical parametricity rho "
            "and five chosen cost constants; no compression, regeneration, or timing is executed here."
        ),
        "total_tokens": tot,
        "parametric_tokens": par,
        "concrete_tokens": conc,
        "parametric_fraction": float(rho),
        "rho_min_analytic": float(rho_min_analytic),
        "c_r_upfront_seed_cost": float(c_r),
        "direct_per_instance_cost": float(direct_per_k),
        "seed_per_instance_cost": float(seed_per_k),
        "per_instance_margin": float(per_k_margin),
        "crossover_k_star": k_star,
        "speedup_at_k1": sp_k1,
        "speedup_at_k2": sp_k2,
        "speedup_at_kmax": sp_kmax,
        "parameters": {
            "delta_drift": delta_drift,
            "kappa_reduce": kappa_reduce,
            "gamma_harness": gamma_harness,
            "alpha_inst": alpha_inst,
            "beta_glue": beta_glue,
        },
        "parameter_sensitivity": parameter_sensitivity,
        "curve": curve,
    }


_DECL_START_RE = re.compile(
    r"^(?:@\[.*?\]\s*)*(?:(?:private|protected|noncomputable|scoped|local)\s+)*"
    r"(theorem|lemma|def|instance|structure|class|abbrev)\b"
)
_TOK_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_.']*|[0-9]+|[^\s]")
_GROUND_RE = re.compile(
    r"\b(Nat|Int|Rat|Real|Complex|Prime|ZMod|Fin|norm_num|omega|linarith|"
    r"nlinarith|positivity|interval_cases|decide)\b|[ℕℤℚℝℂ]"
)
_PARAM_ATTR_RE = re.compile(r"@\[[^\]]*(to_additive|simps|ext|reassoc|aesop_cat|simp)[^\]]*\]")
_TYPECLASS_RE = re.compile(
    r"\[[^\]]*[A-Z][A-Za-z0-9_]*[^\]]*\]|"
    r"\b(Category|ConcreteCategory|HasForget|FunLike|SetLike|HomClass|EquivLike|"
    r"Semigroup|Monoid|Group|Ring|Semiring|Module|Algebra|Preorder|PartialOrder|"
    r"Lattice|OrderHom|LinearMap|RingHom|MonoidHom)\b"
)


def parse_lean_declarations(path: str | pathlib.Path) -> tuple[bool, list[tuple[str, str]]]:
    """Parse top-level Lean 4 declarations from a real `.lean` source file."""
    raw = pathlib.Path(path).read_text(encoding="utf-8", errors="ignore")
    cleaned = re.sub(r"/-.*?-/", "", raw, flags=re.S)
    cleaned = re.sub(r"--.*", "", cleaned)
    file_has_tc_vars = bool(re.search(r"^\s*variable\b.*\[.*\]", cleaned, re.M))

    decls: list[tuple[str, str]] = []
    cur: list[str] = []
    cur_kind: str | None = None
    pending_attrs: list[str] = []

    for ln in cleaned.splitlines():
        s = ln.strip()
        if not s:
            continue
        if s.startswith("@["):
            pending_attrs.append(s)
            continue
        m = _DECL_START_RE.match(s)
        if m and not ln.startswith(" "):
            if cur and cur_kind is not None:
                decls.append((cur_kind, "\n".join(cur)))
            cur_kind = m.group(1)
            cur = pending_attrs + [s]
            pending_attrs = []
        else:
            if pending_attrs:
                if cur:
                    cur.extend(pending_attrs)
                pending_attrs = []
            if cur:
                cur.append(s)
    if cur and cur_kind is not None:
        decls.append((cur_kind, "\n".join(cur)))
    return file_has_tc_vars, decls


def analyze_mathlib_hierarchy_family(
    family_name: str,
    file_paths: Sequence[str | pathlib.Path],
    is_adverse_control: bool = False,
    k_values: Sequence[int] = tuple(range(1, 21)),
) -> dict[str, Any]:
    """Parse real `mathlib4` Lean files and evaluate seed regeneration vs. direct maintenance."""
    existing = [pathlib.Path(p) for p in file_paths if pathlib.Path(p).exists()]
    if not existing:
        raise FileNotFoundError(f"No existing Lean files found for family {family_name}.")

    total_decls = 0
    param_decls = 0
    total_tokens = 0
    param_tokens = 0
    to_additive_count = 0

    for fp in existing:
        file_has_tc_vars, decls = parse_lean_declarations(fp)
        for kind, body in decls:
            toks = len(_TOK_RE.findall(body))
            total_decls += 1
            total_tokens += toks
            if "to_additive" in body:
                to_additive_count += 1
            is_ground = bool(_GROUND_RE.search(body))
            is_param = (
                (kind in ("class", "structure", "instance"))
                or bool(_PARAM_ATTR_RE.search(body))
                or ((bool(_TYPECLASS_RE.search(body)) or file_has_tc_vars) and not is_ground)
            )
            if len(_GROUND_RE.findall(body)) >= 3 and kind in ("theorem", "lemma", "def"):
                is_param = False
            if is_param:
                param_decls += 1
                param_tokens += toks

    cost_eval = seed_regeneration_vs_direct_maintenance(
        total_tokens=total_tokens,
        parametric_tokens=param_tokens,
        k_values=k_values,
    )
    return {
        "family_name": family_name,
        "is_adverse_control": bool(is_adverse_control),
        "n_files": len(existing),
        "files": [p.name for p in existing],
        "n_declarations": int(total_decls),
        "n_parametric_declarations": int(param_decls),
        "n_to_additive_annotations": int(to_additive_count),
        **cost_eval,
    }


# ---------------------------------------------------------------------------
# 6. Nonlinear Turing-Waddington GRN Morphogenesis & Triple-Massey Helpers
# ---------------------------------------------------------------------------


def turing_dispersion_analysis(
    J: np.ndarray,
    D_u: float,
    D_v: float,
    k2_grid: Sequence[float] | np.ndarray,
) -> dict[str, Any]:
    """Evaluate exact 2-species Turing reaction-diffusion dispersion relation M(k^2) = J - k^2 diag(Du, Dv)."""
    J_mat = np.asarray(J, dtype=float)
    if J_mat.shape != (2, 2):
        raise ValueError("Jacobian J must be 2x2.")
    a, b = float(J_mat[0, 0]), float(J_mat[0, 1])
    c, d = float(J_mat[1, 0]), float(J_mat[1, 1])
    tr_J = a + d
    det_J = a * d - b * c
    k2_arr = np.asarray(k2_grid, dtype=float)

    dets = []
    max_re_eigs = []
    for k2 in k2_arr:
        M = np.array([[a - k2 * D_u, b], [c, d - k2 * D_v]], dtype=float)
        dets.append(float(np.linalg.det(M)))
        eigs = np.linalg.eigvals(M)
        max_re_eigs.append(float(np.max(np.real(eigs))))

    linear_term = D_v * a + D_u * d
    threshold = 2.0 * math.sqrt(max(D_u * D_v * det_J, 0.0))
    turing_margin = linear_term - threshold
    k2_star = linear_term / (2.0 * D_u * D_v) if (D_u > 0 and D_v > 0) else 0.0
    det_at_star = float(
        D_u * D_v * (k2_star ** 2) - linear_term * k2_star + det_J
    ) if k2_star > 0.0 else float(det_J)

    return {
        "trace_J": tr_J,
        "det_J": det_J,
        "D_u": float(D_u),
        "D_v": float(D_v),
        "homogeneously_stable": bool(tr_J < 0.0 and det_J > 0.0),
        "turing_linear_term": float(linear_term),
        "turing_threshold": float(threshold),
        "turing_margin": float(turing_margin),
        "turing_unstable": bool(tr_J < 0.0 and det_J > 0.0 and turing_margin > 0.0),
        "k2_star": float(max(k2_star, 0.0)),
        "det_at_k2_star": det_at_star,
        "k2_grid": k2_arr.tolist(),
        "det_grid": dets,
        "max_re_eig_grid": max_re_eigs,
        "peak_growth_rate": float(np.max(max_re_eigs)),
    }


def _solve_schnakenberg_1d(
    D_u: float,
    D_v: float,
    a: float = 0.1,
    b: float = 0.9,
    gamma_rd: float = 0.5,
    n_cells: int = 48,
    dx: float = 1.0,
    dt: float = 0.05,
    T_final: float = 60.0,
    init_noise: float = 0.01,
    seed: int = 20261213,
) -> dict[str, Any]:
    """Solve 1D periodic nonlinear Schnakenberg PDE via IMEX spectral diffusion + Heun reaction."""
    rng = np.random.default_rng(seed)
    u_star = a + b
    v_star = b / (u_star * u_star)
    u = u_star + init_noise * rng.standard_normal(n_cells)
    v = v_star + init_noise * rng.standard_normal(n_cells)

    # Discrete periodic Laplacian eigenvalues in Fourier space: -4/dx^2 * sin^2(pi*m/N)
    freqs = np.fft.rfftfreq(n_cells, d=1.0)
    lam_k = (4.0 / (dx * dx)) * (np.sin(math.pi * freqs) ** 2)
    inv_u = 1.0 / (1.0 + dt * D_u * lam_k)
    inv_v = 1.0 / (1.0 + dt * D_v * lam_k)

    n_steps = int(round(T_final / dt))
    sample_every = max(1, n_steps // 120)
    t_hist: list[float] = [0.0]
    u_std_hist: list[float] = [float(np.std(u))]
    u_peak_hist: list[float] = [float(np.max(u) - u_star)]

    for step in range(1, n_steps + 1):
        # Predictor (explicit reaction)
        u2v = u * u * v
        ru1 = gamma_rd * (a - u + u2v)
        rv1 = gamma_rd * (b - u2v)
        u_pred = np.fft.irfft(np.fft.rfft(u + dt * ru1) * inv_u, n=n_cells)
        v_pred = np.fft.irfft(np.fft.rfft(v + dt * rv1) * inv_v, n=n_cells)
        u_pred = np.maximum(u_pred, 1e-6)
        v_pred = np.maximum(v_pred, 1e-6)
        # Corrector (Heun reaction + implicit diffusion)
        u2v_p = u_pred * u_pred * v_pred
        ru2 = gamma_rd * (a - u_pred + u2v_p)
        rv2 = gamma_rd * (b - u2v_p)
        u = np.fft.irfft(np.fft.rfft(u + 0.5 * dt * (ru1 + ru2)) * inv_u, n=n_cells)
        v = np.fft.irfft(np.fft.rfft(v + 0.5 * dt * (rv1 + rv2)) * inv_v, n=n_cells)
        u = np.maximum(u, 1e-6)
        v = np.maximum(v, 1e-6)
        if step % sample_every == 0 or step == n_steps:
            t_hist.append(float(step * dt))
            u_std_hist.append(float(np.std(u)))
            u_peak_hist.append(float(np.max(u) - u_star))

    return {
        "D_u": float(D_u),
        "D_v": float(D_v),
        "u_star": float(u_star),
        "v_star": float(v_star),
        "t_hist": t_hist,
        "u_std_hist": u_std_hist,
        "u_peak_hist": u_peak_hist,
        "u_final": u.tolist(),
        "v_final": v.tolist(),
        "final_u_std": float(np.std(u)),
        "final_u_ptp": float(np.max(u) - np.min(u)),
        "pattern_amplification_ratio": float(np.std(u) / max(u_std_hist[0], 1e-12)),
    }


def _toggle_grn_rhs(
    gA: np.ndarray | float,
    gB: np.ndarray | float,
    v_max: float = 3.2,
    K_hill: float = 0.75,
    c_rep: float = 2.6,
    gamma_g: float = 1.0,
    bias_A: float = 0.0,
    bias_B: float = 0.0,
) -> tuple[np.ndarray | float, np.ndarray | float]:
    """Symmetric Z_2-equivariant 2-gene mutual-repression toggle-switch GRN vector field."""
    gA_pos = np.maximum(gA, 0.0)
    gB_pos = np.maximum(gB, 0.0)
    fA = (v_max * gA_pos * gA_pos) / (K_hill * K_hill + gA_pos * gA_pos + c_rep * gB_pos * gB_pos) - gamma_g * gA + bias_A
    fB = (v_max * gB_pos * gB_pos) / (K_hill * K_hill + gB_pos * gB_pos + c_rep * gA_pos * gA_pos) - gamma_g * gB + bias_B
    return fA, fB


def simulate_turing_waddington_grn(
    seed: int = 20261213,
    n_ensemble: int = 400,
) -> dict[str, Any]:
    """Run Experiment A: Nonlinear Schnakenberg Turing PDE coupled to a Waddington toggle-switch GRN.

    Measures four interlocking phenomena:
      1. Spontaneous Turing spatial morphogenesis under differential diffusion (Du=0.25, Dv=5.0)
         contrasted with two matched homogeneous-diffusion adverse controls (Du=Dv=0.25 and
         mean-matched Du=Dv=2.625) where pattern contrast decays to zero.
      2. Critical-window fate-switching committor curve P_switch(t_pulse) across pulse timings
         on the Turing-driven toggle-switch GRN SDE contrasted with deterministic linear
         susceptibility chi_GRN(t_pulse; T).
      3. Nonlinear order-reversal phenotypic divergence ||P(u1 -> u2) - P(u2 -> u1)||_2 across
         pulse durations dt compared against the tangent-space Lie bracket dt^2 ||[f1, f2](x0)||_2,
         alongside a commuting-pulse control yielding exact zero divergence.
      4. Nonlinear Z_2-equivariant vs. symmetry-breaking pulse canalization (Prop 15 lifted to a
         real nonlinear Hill toggle-switch GRN across amplitudes A in [0.1, 20.0]).
    """
    # --- (1) Schnakenberg PDE: Differential diffusion vs. equal-diffusion adverse controls ---
    a_rd, b_rd, g_rd = 0.1, 0.9, 0.5
    J_schnak = g_rd * np.array([[2.0 * (a_rd + b_rd) * (b_rd / (a_rd + b_rd) ** 2) - 1.0, (a_rd + b_rd) ** 2],
                                [-2.0 * (a_rd + b_rd) * (b_rd / (a_rd + b_rd) ** 2), -((a_rd + b_rd) ** 2)]], dtype=float)
    k2_grid = np.linspace(0.0, 2.5, 101)
    disp_turing = turing_dispersion_analysis(J_schnak, D_u=0.25, D_v=5.0, k2_grid=k2_grid)
    disp_ctrl_low = turing_dispersion_analysis(J_schnak, D_u=0.25, D_v=0.25, k2_grid=k2_grid)
    disp_ctrl_mean = turing_dispersion_analysis(J_schnak, D_u=2.625, D_v=2.625, k2_grid=k2_grid)

    pde_turing = _solve_schnakenberg_1d(D_u=0.25, D_v=5.0, seed=seed)
    pde_ctrl_low = _solve_schnakenberg_1d(D_u=0.25, D_v=0.25, seed=seed)
    pde_ctrl_mean = _solve_schnakenberg_1d(D_u=2.625, D_v=2.625, seed=seed)

    # Extract normalized Turing morphogen ramp m(t) driving the downstream GRN fate bias
    t_rd = np.asarray(pde_turing["t_hist"], dtype=float)
    peak_rd = np.asarray(pde_turing["u_peak_hist"], dtype=float)
    peak_scale = max(float(np.max(peak_rd)), 1e-12)

    def _morphogen_drive(t_val: float) -> float:
        # Map GRN time t in [0, 12] onto PDE morphogenesis window [0, 48]
        val = float(np.interp(4.0 * t_val, t_rd, peak_rd))
        return 0.20 * (val / peak_scale)

    # --- (2) Critical-window fate-switching committor vs. deterministic chi(t; T) ---
    rng = np.random.default_rng(seed + 101)
    T_grn = 12.0
    dt_grn = 0.01
    n_steps_grn = int(round(T_grn / dt_grn))
    sqrt_dt_grn = math.sqrt(dt_grn)
    sigma_grn = 0.08
    insult_amp = 0.55  # Finite counter-pulse against Fate A toward Fate B
    t_pulse_grid = np.linspace(0.5, 11.0, 16)

    # Precompute deterministic morphogen drive array
    t_arr = np.arange(n_steps_grn) * dt_grn
    drive_arr = np.array([_morphogen_drive(float(tv)) for tv in t_arr], dtype=float)

    def _run_grn_det(pulse_step: int, delta_diff: float) -> float:
        gA = 0.55
        gB = 0.50
        for s in range(n_steps_grn):
            d_u = float(drive_arr[s])
            fA, fB = _toggle_grn_rhs(gA, gB, bias_A=0.04 + d_u, bias_B=0.04)
            gA = max(0.0, gA + dt_grn * float(fA))
            gB = max(0.0, gB + dt_grn * float(fB))
            if s == pulse_step:
                gA = max(0.0, gA - delta_diff)
                gB = max(0.0, gB + delta_diff)
        return float(gA - gB)

    committor_switch_probs: list[float] = []
    det_susceptibility_chi: list[float] = []
    det_switch_flags: list[bool] = []
    eps_fd = 1e-4

    for tp in t_pulse_grid:
        p_step = int(round(float(tp) / dt_grn))
        # Stochastic ensemble for fate-switching probability P(gB(T) > gA(T))
        gA = np.full(n_ensemble, 0.55, dtype=float)
        gB = np.full(n_ensemble, 0.50, dtype=float)
        for s in range(n_steps_grn):
            d_u = float(drive_arr[s])
            fA, fB = _toggle_grn_rhs(gA, gB, bias_A=0.04 + d_u, bias_B=0.04)
            gA = np.maximum(0.0, gA + dt_grn * fA + sigma_grn * sqrt_dt_grn * rng.standard_normal(n_ensemble))
            gB = np.maximum(0.0, gB + dt_grn * fB + sigma_grn * sqrt_dt_grn * rng.standard_normal(n_ensemble))
            if s == p_step:
                gA = np.maximum(0.0, gA - insult_amp)
                gB = np.maximum(0.0, gB + insult_amp)
        switch_prob = float(np.mean(gB > gA))
        committor_switch_probs.append(switch_prob)

        # Deterministic finite insult & infinitesimal linear susceptibility chi = d(gA(T)-gB(T))/d(eps)
        diff_fin = _run_grn_det(p_step, insult_amp)
        det_switch_flags.append(bool(diff_fin < 0.0))
        diff_plus = _run_grn_det(p_step, -eps_fd)
        diff_minus = _run_grn_det(p_step, eps_fd)
        chi_val = abs(diff_plus - diff_minus) / (2.0 * eps_fd)
        det_susceptibility_chi.append(float(chi_val))

    # --- Missing controls audit (P20-4, P20-5): no-pulse floor, no-Turing-drive curve, init_noise sensitivity ---
    rng_ctrl = np.random.default_rng(seed + 1010)
    gA_np = np.full(n_ensemble, 0.55, dtype=float)
    gB_np = np.full(n_ensemble, 0.50, dtype=float)
    for s in range(n_steps_grn):
        d_u = float(drive_arr[s])
        fA, fB = _toggle_grn_rhs(gA_np, gB_np, bias_A=0.04 + d_u, bias_B=0.04)
        gA_np = np.maximum(0.0, gA_np + dt_grn * fA + sigma_grn * sqrt_dt_grn * rng_ctrl.standard_normal(n_ensemble))
        gB_np = np.maximum(0.0, gB_np + dt_grn * fB + sigma_grn * sqrt_dt_grn * rng_ctrl.standard_normal(n_ensemble))
    no_pulse_switch_prob = float(np.mean(gB_np > gA_np))

    no_turing_drive_switch_probs: list[float] = []
    rng_nt = np.random.default_rng(seed + 101)
    for tp in t_pulse_grid:
        p_step = int(round(float(tp) / dt_grn))
        gA = np.full(n_ensemble, 0.55, dtype=float)
        gB = np.full(n_ensemble, 0.50, dtype=float)
        for s in range(n_steps_grn):
            fA, fB = _toggle_grn_rhs(gA, gB, bias_A=0.04, bias_B=0.04)
            gA = np.maximum(0.0, gA + dt_grn * fA + sigma_grn * sqrt_dt_grn * rng_nt.standard_normal(n_ensemble))
            gB = np.maximum(0.0, gB + dt_grn * fB + sigma_grn * sqrt_dt_grn * rng_nt.standard_normal(n_ensemble))
            if s == p_step:
                gA = np.maximum(0.0, gA - insult_amp)
                gB = np.maximum(0.0, gB + insult_amp)
        no_turing_drive_switch_probs.append(float(np.mean(gB > gA)))

    init_noise_sensitivity = []
    for n_amp in (0.1, 0.01, 1e-3):
        p_sens = _solve_schnakenberg_1d(D_u=0.25, D_v=5.0, init_noise=n_amp, seed=seed)
        init_noise_sensitivity.append(
            {
                "init_noise": float(n_amp),
                "final_u_std": float(p_sens["final_u_std"]),
                "final_u_ptp": float(p_sens["final_u_ptp"]),
                "pattern_amplification_ratio": float(p_sens["pattern_amplification_ratio"]),
            }
        )

    # --- (3) Non-commuting timed pulses (u1 -> u2) vs. (u2 -> u1) & Lie-bracket prediction ---
    # Two nonlinear pulse vector fields acting on the 2-gene state x = (gA, gB):
    #   Pulse 1 (competence bias shift): f1(gA, gB) = f_GRN(gA, gB; v_max=3.2) + (+1.4, -1.4)
    #   Pulse 2 (epigenetic landscape deepening / bifurcation gain): f2(gA, gB) = f_GRN(gA, gB; v_max=6.8)
    def _f1(x: np.ndarray) -> np.ndarray:
        fA, fB = _toggle_grn_rhs(float(x[0]), float(x[1]), v_max=3.2, bias_A=1.4, bias_B=-1.4)
        return np.array([float(fA), float(fB)], dtype=float)

    def _f2(x: np.ndarray) -> np.ndarray:
        fA, fB = _toggle_grn_rhs(float(x[0]), float(x[1]), v_max=6.8, bias_A=0.0, bias_B=0.0)
        return np.array([float(fA), float(fB)], dtype=float)

    def _flow_rk4(vf, x0: np.ndarray, duration: float, n_sub: int = 80) -> np.ndarray:
        x = x0.copy()
        h = duration / n_sub
        for _ in range(n_sub):
            k1 = vf(x)
            k2 = vf(x + 0.5 * h * k1)
            k3 = vf(x + 0.5 * h * k2)
            k4 = vf(x + h * k3)
            x = x + (h / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4)
        return x

    def _lie_bracket_vf(vf1, vf2, x0: np.ndarray, h: float = 1e-6) -> np.ndarray:
        # [f1, f2](x0) = Df2(x0) f1(x0) - Df1(x0) f2(x0)
        d = len(x0)
        Df1 = np.zeros((d, d), dtype=float)
        Df2 = np.zeros((d, d), dtype=float)
        for j in range(d):
            ej = np.zeros(d, dtype=float)
            ej[j] = h
            Df1[:, j] = (vf1(x0 + ej) - vf1(x0 - ej)) / (2.0 * h)
            Df2[:, j] = (vf2(x0 + ej) - vf2(x0 - ej)) / (2.0 * h)
        return Df2 @ vf1(x0) - Df1 @ vf2(x0)

    x0_pulse = np.array([0.85, 0.72], dtype=float)
    bracket_vec = _lie_bracket_vf(_f1, _f2, x0_pulse)
    bracket_norm = float(np.linalg.norm(bracket_vec))

    dt_pulse_grid = np.geomspace(0.01, 0.25, 18)
    nl_order_divs: list[float] = []
    bch_order_preds: list[float] = []
    commuting_ctrl_divs: list[float] = []

    # Commuting pulse control: pure additive constant shifts (0.8, 0.8) and (1.2, 1.2) on linear decay
    def _fc1(x: np.ndarray) -> np.ndarray:
        return np.array([0.8, 0.8], dtype=float)

    def _fc2(x: np.ndarray) -> np.ndarray:
        return np.array([1.2, 1.2], dtype=float)

    for dtp in dt_pulse_grid:
        x_12 = _flow_rk4(_f2, _flow_rk4(_f1, x0_pulse, float(dtp)), float(dtp))
        x_21 = _flow_rk4(_f1, _flow_rk4(_f2, x0_pulse, float(dtp)), float(dtp))
        nl_order_divs.append(float(np.linalg.norm(x_12 - x_21)))
        bch_order_preds.append(float((dtp * dtp) * bracket_norm))

        xc_12 = _flow_rk4(_fc2, _flow_rk4(_fc1, x0_pulse, float(dtp)), float(dtp))
        xc_21 = _flow_rk4(_fc1, _flow_rk4(_fc2, x0_pulse, float(dtp)), float(dtp))
        commuting_ctrl_divs.append(float(np.linalg.norm(xc_12 - xc_21)))

    # Log-log slope on small-dt regime (first 10 points, dt <= 0.06)
    slope_order, _ = np.polyfit(np.log10(dt_pulse_grid[:10]), np.log10(np.maximum(nl_order_divs[:10], 1e-30)), 1)
    # R^2 between BCH prediction and exact nonlinear order divergence over full sweep
    xp = np.asarray(bch_order_preds)
    ym = np.asarray(nl_order_divs)
    sl_lin, ic_lin = np.polyfit(xp, ym, 1)
    r2_order = float(1.0 - np.sum((ym - (sl_lin * xp + ic_lin)) ** 2) / max(np.sum((ym - np.mean(ym)) ** 2), 1e-30))

    # --- (4) Nonlinear Z_2-equivariant vs. symmetry-breaking pulse canalization (Prop 15) ---
    amp_grid = np.geomspace(0.1, 20.0, 16)
    eq_det_asymmetry: list[float] = []
    brk_det_asymmetry: list[float] = []
    eq_stoch_fateA_prob: list[float] = []
    brk_stoch_fateA_prob: list[float] = []
    rng_sym = np.random.default_rng(seed + 202)

    for amp in amp_grid:
        # Deterministic trajectories starting on Z_2-invariant diagonal (gA = gB = 0.85)
        gA_eq, gB_eq = 0.85, 0.85
        gA_bk, gB_bk = 0.85, 0.85
        for s in range(600):
            pulse_on = 1.0 if (80 <= s < 140) else 0.0
            fA_e, fB_e = _toggle_grn_rhs(gA_eq, gB_eq, bias_A=pulse_on * float(amp), bias_B=pulse_on * float(amp))
            gA_eq = max(0.0, gA_eq + 0.01 * float(fA_e))
            gB_eq = max(0.0, gB_eq + 0.01 * float(fB_e))

            fA_b, fB_b = _toggle_grn_rhs(gA_bk, gB_bk, bias_A=pulse_on * float(amp), bias_B=-pulse_on * float(amp))
            gA_bk = max(0.0, gA_bk + 0.01 * float(fA_b))
            gB_bk = max(0.0, gB_bk + 0.01 * float(fB_b))
        eq_det_asymmetry.append(abs(gA_eq - gB_eq))
        brk_det_asymmetry.append(abs(gA_bk - gB_bk))

        # Stochastic toggle-switch ensemble (n_ensemble paths) measuring Fate A probability
        sA_e = np.full(n_ensemble, 0.85, dtype=float)
        sB_e = np.full(n_ensemble, 0.85, dtype=float)
        sA_b = np.full(n_ensemble, 0.85, dtype=float)
        sB_b = np.full(n_ensemble, 0.85, dtype=float)
        for s in range(400):
            pulse_on = 1.0 if (60 <= s < 110) else 0.0
            n1 = rng_sym.standard_normal(n_ensemble)
            n2 = rng_sym.standard_normal(n_ensemble)
            fA_e, fB_e = _toggle_grn_rhs(sA_e, sB_e, bias_A=pulse_on * float(amp), bias_B=pulse_on * float(amp))
            sA_e = np.maximum(0.0, sA_e + 0.01 * fA_e + 0.06 * 0.1 * n1)
            sB_e = np.maximum(0.0, sB_e + 0.01 * fB_e + 0.06 * 0.1 * n2)

            fA_b, fB_b = _toggle_grn_rhs(sA_b, sB_b, bias_A=pulse_on * float(amp), bias_B=-pulse_on * float(amp))
            sA_b = np.maximum(0.0, sA_b + 0.01 * fA_b + 0.06 * 0.1 * n1)
            sB_b = np.maximum(0.0, sB_b + 0.01 * fB_b + 0.06 * 0.1 * n2)
        eq_stoch_fateA_prob.append(float(np.mean(sA_e > sB_e)))
        brk_stoch_fateA_prob.append(float(np.mean(sA_b > sB_b)))

    return {
        "turing_pde": {
            "dispersion_turing": disp_turing,
            "dispersion_control_low": disp_ctrl_low,
            "dispersion_control_mean": disp_ctrl_mean,
            "pde_turing": pde_turing,
            "pde_control_low": pde_ctrl_low,
            "pde_control_mean": pde_ctrl_mean,
            "linear_peak_growth_rate": float(disp_turing["peak_growth_rate"]),
            "init_noise_sensitivity": init_noise_sensitivity,
        },
        "critical_window_grn": {
            "t_pulse_grid": t_pulse_grid.tolist(),
            "committor_switch_probs": committor_switch_probs,
            "no_turing_drive_switch_probs": no_turing_drive_switch_probs,
            "max_abs_turing_drive_effect": float(
                np.max(np.abs(np.asarray(committor_switch_probs) - np.asarray(no_turing_drive_switch_probs)))
            ),
            "no_pulse_baseline_switch_prob": no_pulse_switch_prob,
            "det_susceptibility_chi": det_susceptibility_chi,
            "det_switch_flags": det_switch_flags,
            "sigma_grn": sigma_grn,
            "insult_amp": insult_amp,
            "n_ensemble": int(n_ensemble),
            "early_switch_prob": committor_switch_probs[0],
            "late_switch_prob": committor_switch_probs[-1],
            "chi_at_early_window": det_susceptibility_chi[0],
            "chi_at_late_readout": det_susceptibility_chi[-1],
        },
        "order_reversal_grn": {
            "dt_pulse_grid": dt_pulse_grid.tolist(),
            "nonlinear_order_divergences": nl_order_divs,
            "bch_lie_predictions": bch_order_preds,
            "commuting_control_divergences": commuting_ctrl_divs,
            "lie_bracket_norm_at_x0": bracket_norm,
            "small_dt_loglog_slope": float(slope_order),
            "full_sweep_r2": r2_order,
            "max_commuting_control_divergence": float(np.max(commuting_ctrl_divs)),
        },
        "z2_nonlinear_canalization": {
            "amp_grid": amp_grid.tolist(),
            "equivariant_det_asymmetry": eq_det_asymmetry,
            "breaking_det_asymmetry": brk_det_asymmetry,
            "equivariant_stoch_fateA_prob": eq_stoch_fateA_prob,
            "breaking_stoch_fateA_prob": brk_stoch_fateA_prob,
            "max_equivariant_det_asymmetry": float(np.max(eq_det_asymmetry)),
            "min_breaking_det_asymmetry": float(np.min(brk_det_asymmetry)),
            "max_breaking_det_asymmetry": float(np.max(brk_det_asymmetry)),
            "mean_equivariant_stoch_fateA": float(np.mean(eq_stoch_fateA_prob)),
            "min_breaking_stoch_fateA": float(np.min(brk_stoch_fateA_prob)),
        },
    }


def triple_massey_developmental_sweep(
    n_sweeps: int = 500,
    eps_min: float = 1e-3,
    eps_max: float = 10.0,
    seed: int = 20261213,
) -> dict[str, Any]:
    """Numerically verify the 3-block triple-Massey developmental complex across 500 scale sweeps.

    Directly mirrors Lean Theorems 25-28 (`massey3_nilpotent_resolvent_exact`,
    `triple_massey_transfer_vanishes_below_order_three`,
    `triple_massey_escapes_all_pairwise_tests`, `triple_massey_parity_symmetry_protection`):
      - m_1 = p delta i = 0 identically across all 500 sweeps;
      - m_2 = -p delta h delta i = 0 identically across all 500 sweeps;
      - All three pairwise tests (alpha, beta, 0), (alpha, 0, gamma), (0, beta, gamma) give
        exact 0.0 transferred differential and full homology preservation (beta_0 = beta_1 = 1);
      - Triple perturbation (alpha, beta, gamma) scales as exact O(eps^3) (slope = 3.0000) and
        collapses homology (beta_0 = beta_1 : 1 -> 0);
      - Z_2-equivariant triple perturbations stay identically 0.0 across all 500 sweeps.
    """
    rng = np.random.default_rng(seed)
    eps_grid = np.geomspace(eps_min, eps_max, n_sweeps)
    d0 = np.diag([0.0, 1.0, 1.0])
    h_op = np.diag([0.0, 1.0, 1.0])
    incl = np.array([1.0, 0.0, 0.0])

    def _delta(al: float, be: float, ga: float) -> np.ndarray:
        return np.array([[0.0, 0.0, ga], [al, 0.0, 0.0], [0.0, be, 0.0]], dtype=float)

    m1_vals: list[float] = []
    m2_vals: list[float] = []
    m3_vals: list[float] = []
    det_vals: list[float] = []
    pair_max_vals: list[float] = []
    eq_triple_vals: list[float] = []
    nilpotency_errs: list[float] = []
    resolvent_errs: list[float] = []
    betti_triple: list[int] = []
    betti_pair: list[int] = []

    # Fixed normalized direction signs so cubic scaling is crisp and randomized per sweep
    for eps in eps_grid:
        c_a = float(rng.uniform(0.7, 1.3))
        c_b = float(rng.uniform(0.7, 1.3))
        c_g = float(rng.uniform(0.7, 1.3))
        al, be, ga = eps * c_a, eps * c_b, eps * c_g
        D_pert = _delta(al, be, ga)
        hd = h_op @ D_pert

        nilp_err = float(np.linalg.norm(hd @ hd @ hd, ord="fro"))
        inv_exact = np.eye(3) - hd + hd @ hd
        res_err = float(np.linalg.norm((np.eye(3) + hd) @ inv_exact - np.eye(3), ord="fro"))
        nilpotency_errs.append(nilp_err)
        resolvent_errs.append(res_err)

        m1 = abs(float((D_pert @ incl)[0]))
        m2 = abs(float(-(D_pert @ (h_op @ (D_pert @ incl)))[0]))
        m3 = abs(float((D_pert @ (h_op @ (D_pert @ (h_op @ (D_pert @ incl)))))[0]))
        det_d = abs(float(np.linalg.det(d0 + D_pert)))

        # All 3 pairwise safety tests
        p_ab = abs(float(np.linalg.det(d0 + _delta(al, be, 0.0))))
        p_ag = abs(float(np.linalg.det(d0 + _delta(al, 0.0, ga))))
        p_bg = abs(float(np.linalg.det(d0 + _delta(0.0, be, ga))))
        pair_max = max(p_ab, p_ag, p_bg)

        # Z_2 equivariant projection (H1=+1, A1=+1, A2=-1, H0=-1 => beta must flip +1->-1 => beta_eq = 0)
        al_eq, be_eq, ga_eq = al, 0.0, ga
        eq_m3 = abs(float(np.linalg.det(d0 + _delta(al_eq, be_eq, ga_eq))))

        m1_vals.append(m1)
        m2_vals.append(m2)
        m3_vals.append(m3)
        det_vals.append(det_d)
        pair_max_vals.append(pair_max)
        eq_triple_vals.append(eq_m3)

        # Kernel dimension (Betti number) of D_full = d0 + D_pert
        rk_triple = int(np.linalg.matrix_rank(d0 + D_pert, tol=1e-14))
        rk_pair = int(np.linalg.matrix_rank(d0 + _delta(al, be, 0.0), tol=1e-14))
        betti_triple.append(3 - rk_triple)
        betti_pair.append(3 - rk_pair)

    slope_m3, _ = np.polyfit(np.log10(eps_grid), np.log10(np.maximum(m3_vals, 1e-30)), 1)
    pred_log = slope_m3 * np.log10(eps_grid) + np.mean(np.log10(np.maximum(m3_vals, 1e-30)) - slope_m3 * np.log10(eps_grid))
    log_y = np.log10(np.maximum(m3_vals, 1e-30))
    r2_m3 = float(1.0 - np.sum((log_y - pred_log) ** 2) / max(np.sum((log_y - np.mean(log_y)) ** 2), 1e-30))

    # 2D phase map over (alpha, beta) at gamma = 0.5
    ab_grid = np.linspace(-1.0, 1.0, 41)
    phase_abs_m3 = np.zeros((len(ab_grid), len(ab_grid)), dtype=float)
    for i, a_v in enumerate(ab_grid):
        for j, b_v in enumerate(ab_grid):
            phase_abs_m3[i, j] = abs(float(a_v * b_v * 0.5))

    return {
        "n_sweeps": int(n_sweeps),
        "eps_grid": eps_grid.tolist(),
        "m1_vals": m1_vals,
        "m2_vals": m2_vals,
        "m3_vals": m3_vals,
        "det_vals": det_vals,
        "pairwise_max_vals": pair_max_vals,
        "equivariant_triple_vals": eq_triple_vals,
        "max_m1": float(np.max(m1_vals)),
        "max_m2": float(np.max(m2_vals)),
        "max_pairwise_defect": float(np.max(pair_max_vals)),
        "max_equivariant_triple": float(np.max(eq_triple_vals)),
        "max_nilpotency_err": float(np.max(nilpotency_errs)),
        "max_resolvent_err": float(np.max(resolvent_errs)),
        "m3_loglog_slope": float(slope_m3),
        "m3_cubic_r2": r2_m3,
        "min_m3": float(np.min(m3_vals)),
        "max_m3": float(np.max(m3_vals)),
        "triple_collapse_fraction": float(np.mean([b == 0 for b in betti_triple])),
        "pairwise_survival_fraction": float(np.mean([b == 1 for b in betti_pair])),
        "phase_ab_grid": ab_grid.tolist(),
        "phase_abs_m3_gamma05": phase_abs_m3.tolist(),
    }


def analyze_mathlib_multiscale_depth(
    mathlib_root: str | pathlib.Path,
    k_values: Sequence[int] = tuple(range(1, 36)),
) -> dict[str, Any]:
    """Deepen the real mathlib4 seed benchmark across 4 abstraction depths (L = 1..4) + ad-hoc control."""
    M = pathlib.Path(mathlib_root)
    if not M.exists():
        raise FileNotFoundError(f"Real Mathlib root not found: {M}")

    specs = [
        (
            0,
            "Control_AdHoc_NumberTheory",
            "Ad-Hoc Control (NumberTheory)",
            [
                M / "NumberTheory/Pell.lean", M / "NumberTheory/PythagoreanTriples.lean",
                M / "NumberTheory/LucasLehmer.lean", M / "NumberTheory/Bertrand.lean",
                M / "NumberTheory/SumTwoSquares.lean", M / "NumberTheory/SumFourSquares.lean",
                M / "NumberTheory/Ostrowski.lean", M / "NumberTheory/SelbergSieve.lean",
                M / "NumberTheory/EllipticDivisibilitySequence.lean", M / "NumberTheory/Dioph.lean",
            ],
            True,
        ),
        (
            1,
            "L1_Ground_Arithmetic",
            "Depth L=1: Ground Int Arithmetic",
            [
                M / "Data/Int/DivMod.lean", M / "Data/Int/GCD.lean", M / "Data/Int/ModEq.lean",
                M / "Data/Int/Sqrt.lean", M / "Data/Int/Bitwise.lean", M / "Data/Int/NatPrime.lean",
                M / "Data/Int/Log.lean", M / "Data/Int/Range.lean", M / "Data/Int/CardIntervalMod.lean",
                M / "Data/Int/Interval.lean",
            ],
            False,
        ),
        (
            2,
            "L2_Polynomial_Algebra",
            "Depth L=2: Polynomial Algebra",
            sorted((M / "Algebra/Polynomial").glob("*.lean"))[:10],
            False,
        ),
        (
            3,
            "L3_Polymorphic_GroupTheory",
            "Depth L=3: Polymorphic GroupTheory",
            [
                M / "GroupTheory/Abelianization.lean", M / "GroupTheory/Commensurable.lean",
                M / "GroupTheory/Complement.lean", M / "GroupTheory/Divisible.lean",
                M / "GroupTheory/DoubleCoset.lean", M / "GroupTheory/Exponent.lean",
                M / "GroupTheory/Finiteness.lean", M / "GroupTheory/Frattini.lean",
                M / "GroupTheory/FreeAbelianGroup.lean", M / "GroupTheory/Goursat.lean",
            ],
            False,
        ),
        (
            4,
            "L4_Category_Limits_Universal",
            "Depth L=4: Universal Category Limits",
            [
                M / "CategoryTheory/Limits/HasLimits.lean", M / "CategoryTheory/Limits/IsLimit.lean",
                M / "CategoryTheory/Limits/Cones.lean", M / "CategoryTheory/Limits/ConeCategory.lean",
                M / "CategoryTheory/Limits/Bicones.lean", M / "CategoryTheory/Limits/ColimitLimit.lean",
                M / "CategoryTheory/Limits/ExactFunctor.lean", M / "CategoryTheory/Limits/Yoneda.lean",
                M / "CategoryTheory/Limits/Presheaf.lean", M / "CategoryTheory/Limits/Opposites.lean",
            ],
            False,
        ),
    ]

    strata_results = []
    for depth_L, fam_id, label, paths, is_ctrl in specs:
        res = analyze_mathlib_hierarchy_family(
            family_name=fam_id,
            file_paths=paths,
            is_adverse_control=is_ctrl,
            k_values=k_values,
        )
        eff_per_inst_seed_tokens = res["concrete_tokens"] + 0.08 * res["parametric_tokens"]
        comp_ratio = float(res["total_tokens"] / max(eff_per_inst_seed_tokens, 1.0))
        sp_k20 = next((row["speedup_factor"] for row in res["curve"] if row["k"] == 20), None)
        sp_k35 = next((row["speedup_factor"] for row in res["curve"] if row["k"] == 35), None)
        strata_results.append(
            {
                "depth_L": depth_L,
                "display_label": label,
                "compression_ratio": comp_ratio,
                "speedup_at_k20": sp_k20,
                "speedup_at_k35": sp_k35,
                **res,
            }
        )

    # Theoretical critical threshold rho_min under default parameters
    rho_min = 0.25 / ((1.0 + 0.20) * (1.0 - 0.08) + 0.25)

    # Whole-directory resampling audit (P20-2) for NumberTheory and Data/Int
    rng_dir = np.random.default_rng(20261213)
    whole_directory_audit: dict[str, Any] = {}
    for dir_label, subdir in (("NumberTheory", M / "NumberTheory"), ("Data_Int", M / "Data/Int")):
        if subdir.exists():
            all_files = sorted(subdir.rglob("*.lean"))
            if all_files:
                full_res = analyze_mathlib_hierarchy_family(
                    family_name=f"FullDir_{dir_label}",
                    file_paths=all_files,
                    is_adverse_control=(dir_label == "NumberTheory"),
                    k_values=k_values,
                )
                # Precompute per-file (total_tokens, param_tokens) for fast bootstrap
                file_stats = []
                for fp in all_files:
                    f_tc, f_decls = parse_lean_declarations(fp)
                    ft, fp_tok = 0, 0
                    for kind, body in f_decls:
                        toks = len(_TOK_RE.findall(body))
                        ft += toks
                        is_g = bool(_GROUND_RE.search(body))
                        is_p = (
                            (kind in ("class", "structure", "instance"))
                            or bool(_PARAM_ATTR_RE.search(body))
                            or ((bool(_TYPECLASS_RE.search(body)) or f_tc) and not is_g)
                        )
                        if len(_GROUND_RE.findall(body)) >= 3 and kind in ("theorem", "lemma", "def"):
                            is_p = False
                        if is_p:
                            fp_tok += toks
                    file_stats.append((ft, fp_tok))
                sample_rhos = []
                n_draw = min(10, len(file_stats))
                for _ in range(300):
                    idxs = rng_dir.choice(len(file_stats), size=n_draw, replace=False)
                    st_tot = sum(file_stats[i][0] for i in idxs)
                    st_par = sum(file_stats[i][1] for i in idxs)
                    sample_rhos.append(st_par / max(st_tot, 1))
                q05, q50, q95 = np.percentile(sample_rhos, [5, 50, 95])
                whole_directory_audit[dir_label] = {
                    "evaluation_mode": "analytic_cost_model",
                    "n_files_whole_dir": len(all_files),
                    "whole_dir_rho": float(full_res["parametric_fraction"]),
                    "whole_dir_crossover_k_star": full_res["crossover_k_star"],
                    "random_10file_rho_p05": float(q05),
                    "random_10file_rho_p50": float(q50),
                    "random_10file_rho_p95": float(q95),
                    "fraction_10file_draws_above_rho_min": float(
                        np.mean([r > rho_min for r in sample_rhos])
                    ),
                }

    return {
        "evaluation_mode": "analytic_cost_model",
        "is_measured": False,
        "mathlib_root": str(M),
        "rho_min_threshold": float(rho_min),
        "total_files": int(sum(r["n_files"] for r in strata_results)),
        "total_declarations": int(sum(r["n_declarations"] for r in strata_results)),
        "total_tokens": int(sum(r["total_tokens"] for r in strata_results)),
        "strata": strata_results,
        "whole_directory_resampling_audit": whole_directory_audit,
    }


# ---------------------------------------------------------------------------
# 7. Real Executable Compression, Regeneration, Verification & Timing Benchmark (P20-1)
# ---------------------------------------------------------------------------

_EXPR_BINOPS = ("add", "sub", "mul", "max", "min")
_EXPR_UNOPS = ("neg", "abs", "sq", "half")


def _build_random_expr_ast(rng: np.random.Generator, depth: int, n_vars: int = 6) -> list[Any]:
    """Generate a deterministic structured expression-tree AST node as a canonical list."""
    if depth <= 0:
        if rng.random() < 0.65:
            return ["var", int(rng.integers(0, n_vars))]
        return ["const", round(float(rng.uniform(-4.0, 4.0)), 3)]
    if rng.random() < 0.22:
        op = str(_EXPR_UNOPS[int(rng.integers(0, len(_EXPR_UNOPS)))])
        return [op, _build_random_expr_ast(rng, depth - 1, n_vars)]
    op = str(_EXPR_BINOPS[int(rng.integers(0, len(_EXPR_BINOPS)))])
    return [
        op,
        _build_random_expr_ast(rng, depth - 1, n_vars),
        _build_random_expr_ast(rng, depth - 1, n_vars),
    ]


def _count_ast_nodes(node: list[Any]) -> int:
    tag = node[0]
    if tag in ("var", "const", "$slot"):
        return 1
    if len(node) == 2:
        return 1 + _count_ast_nodes(node[1])
    return 1 + _count_ast_nodes(node[1]) + _count_ast_nodes(node[2])


def _eval_expr_ast(node: list[Any], env: Sequence[float]) -> float:
    """Evaluate a structured expression-tree AST on a numeric environment vector."""
    tag = node[0]
    if tag == "var":
        return float(env[int(node[1])])
    if tag == "const":
        return float(node[1])
    if tag == "neg":
        return -_eval_expr_ast(node[1], env)
    if tag == "abs":
        return abs(_eval_expr_ast(node[1], env))
    if tag == "sq":
        v = _eval_expr_ast(node[1], env)
        return min(v * v, 1e6)
    if tag == "half":
        return 0.5 * _eval_expr_ast(node[1], env)
    a = _eval_expr_ast(node[1], env)
    b = _eval_expr_ast(node[2], env)
    if tag == "add":
        return a + b
    if tag == "sub":
        return a - b
    if tag == "mul":
        return max(-1e6, min(1e6, a * b))
    if tag == "max":
        return a if a >= b else b
    if tag == "min":
        return a if a <= b else b
    raise ValueError(f"Unknown AST tag: {tag}")


def _typecheck_and_hash_ast(node: list[Any], n_vars: int = 6) -> tuple[bool, str, int]:
    """Traverse, structurally type-check, and compute an exact structural Merkle digest."""
    tag = node[0]
    if tag == "var":
        idx = int(node[1])
        ok = 0 <= idx < n_vars
        h = hashlib.blake2b(f"v:{idx}".encode("ascii"), digest_size=8).hexdigest()
        return ok, h, 1
    if tag == "const":
        val = float(node[1])
        ok = math.isfinite(val)
        h = hashlib.blake2b(f"c:{val:.6f}".encode("ascii"), digest_size=8).hexdigest()
        return ok, h, 1
    if tag == "$slot":
        h = hashlib.blake2b(f"s:{int(node[1])}".encode("ascii"), digest_size=8).hexdigest()
        return True, h, 1
    if tag in _EXPR_UNOPS and len(node) == 2:
        ok1, h1, c1 = _typecheck_and_hash_ast(node[1], n_vars)
        h = hashlib.blake2b(f"u:{tag}:{h1}".encode("ascii"), digest_size=8).hexdigest()
        return ok1, h, c1 + 1
    if tag in _EXPR_BINOPS and len(node) == 3:
        ok1, h1, c1 = _typecheck_and_hash_ast(node[1], n_vars)
        ok2, h2, c2 = _typecheck_and_hash_ast(node[2], n_vars)
        h = hashlib.blake2b(f"b:{tag}:{h1}:{h2}".encode("ascii"), digest_size=8).hexdigest()
        return (ok1 and ok2), h, c1 + c2 + 1
    return False, "", 1


def _patch_ast_shared_op(node: list[Any], old_op: str = "add", new_op: str = "max") -> list[Any]:
    """Apply a concrete structural refactor (e.g. operator migration) across an AST or template."""
    tag = node[0]
    if tag in ("var", "const", "$slot"):
        return list(node)
    mapped = new_op if tag == old_op else tag
    if len(node) == 2:
        return [mapped, _patch_ast_shared_op(node[1], old_op, new_op)]
    return [
        mapped,
        _patch_ast_shared_op(node[1], old_op, new_op),
        _patch_ast_shared_op(node[2], old_op, new_op),
    ]


def _anti_unify_ast_family(instances: list[list[Any]]) -> tuple[list[Any], list[dict[int, list[Any]]]]:
    """Discover a shared parametric AST template and per-instance slot bindings by structural anti-unification.

    Strict equal-input discipline: takes ONLY the raw concrete target AST instances;
    never sees the generator's ground-truth template or modularity label.
    """
    k = len(instances)
    if k == 0:
        raise ValueError("instances must be non-empty.")
    bindings: list[dict[int, list[Any]]] = [{} for _ in range(k)]
    slot_counter = [0]

    def _au(nodes: list[list[Any]]) -> list[Any]:
        first = nodes[0]
        tag = first[0]
        arity = len(first)
        if all(n[0] == tag and len(n) == arity for n in nodes[1:]):
            if tag in ("var", "const"):
                if all(n[1] == first[1] for n in nodes[1:]):
                    return [tag, first[1]]
            elif arity == 2:
                return [tag, _au([n[1] for n in nodes])]
            elif arity == 3:
                return [tag, _au([n[1] for n in nodes]), _au([n[2] for n in nodes])]
        sid = slot_counter[0]
        slot_counter[0] += 1
        for i, nd in enumerate(nodes):
            bindings[i][sid] = nd
        return ["$slot", sid]

    template = _au(instances)
    return template, bindings


def _regenerate_ast_from_seed(template: list[Any], binding: dict[int, list[Any]]) -> list[Any]:
    """Losslessly regenerate a concrete AST instance from a parametric seed template + binding."""
    tag = template[0]
    if tag == "$slot":
        return binding[int(template[1])]
    if tag in ("var", "const"):
        return [tag, template[1]]
    if len(template) == 2:
        return [tag, _regenerate_ast_from_seed(template[1], binding)]
    return [
        tag,
        _regenerate_ast_from_seed(template[1], binding),
        _regenerate_ast_from_seed(template[2], binding),
    ]


def _naive_subtree_dedup_serialize(instances: list[list[Any]]) -> bytes:
    """Trivial baseline: exact-subtree hash-consing deduplication (no parametric anti-unification)."""
    pool: dict[str, int] = {}
    table: list[Any] = []

    def _intern(node: list[Any]) -> int:
        tag = node[0]
        if tag in ("var", "const"):
            entry = [tag, node[1]]
        elif len(node) == 2:
            entry = [tag, _intern(node[1])]
        else:
            entry = [tag, _intern(node[1]), _intern(node[2])]
        key = json.dumps(entry, separators=(",", ":"))
        if key not in pool:
            pool[key] = len(table)
            table.append(entry)
        return pool[key]

    roots = [_intern(inst) for inst in instances]
    return json.dumps({"t": table, "r": roots}, separators=(",", ":")).encode("utf-8")


def _generate_dag_instance_family(
    regime: str,
    k: int,
    n_modules_per_instance: int,
    seed: int,
) -> list[list[Any]]:
    """Generate k concrete structured expression-tree modules with controlled parametricity.

    Each instance is a balanced binary tree over `n_modules_per_instance` sub-expressions:
      - `modular_high_rho85`: 14/16 sub-expressions share a deep parametric template (only leaf
        constants/variable indices vary across the k instances); 2/16 are bespoke per instance.
      - `modular_mid_rho50`: 8/16 shared parametric sub-expressions + 8/16 bespoke sub-expressions.
      - `bespoke_low_rho05_control`: 1/16 shared + 15/16 bespoke sub-expressions.
      - `random_uncorrelated_falsification`: 0/16 shared — completely independent random trees.
    """
    rng = np.random.default_rng(seed)
    shared_map = {
        "modular_high_rho85": int(round(0.875 * n_modules_per_instance)),
        "modular_mid_rho50": int(round(0.50 * n_modules_per_instance)),
        "bespoke_low_rho05_control": max(1, int(round(0.0625 * n_modules_per_instance))),
        "random_uncorrelated_falsification": 0,
    }
    if regime not in shared_map:
        raise ValueError(f"Unknown regime: {regime}")
    n_shared = shared_map[regime]

    # Build shared backbone templates for the first n_shared slots (depth 4 = ~25 nodes each).
    # Each shared parametric module exposes 3 fixed formal parameter positions (like a real
    # generic/polymorphic definition M(p0, p1, p2)), instantiated per target instance.
    shared_backbones: list[tuple[list[Any], set[int]]] = []
    for _ in range(n_shared):
        tree = _build_random_expr_ast(rng, depth=4, n_vars=6)
        # Collect leaf preorder indices and designate 2 fixed formal parameter slots per module
        leaf_ids: list[int] = []

        def _collect_leaves(nd: list[Any], counter: list[int]) -> None:
            cid = counter[0]
            counter[0] += 1
            if nd[0] in ("var", "const"):
                leaf_ids.append(cid)
            elif len(nd) == 2:
                _collect_leaves(nd[1], counter)
            else:
                _collect_leaves(nd[1], counter)
                _collect_leaves(nd[2], counter)

        _collect_leaves(tree, [0])
        chosen_param_ids = set(
            int(x) for x in rng.choice(leaf_ids, size=min(2, len(leaf_ids)), replace=False)
        )
        shared_backbones.append((tree, chosen_param_ids))

    def _instantiate_backbone(
        node: list[Any], param_ids: set[int], inst_rng: np.random.Generator, counter: list[int]
    ) -> list[Any]:
        cid = counter[0]
        counter[0] += 1
        tag = node[0]
        if tag in ("const", "var"):
            if cid in param_ids:
                if tag == "const":
                    return ["const", round(float(inst_rng.uniform(-4.0, 4.0)), 3)]
                return ["var", int(inst_rng.integers(0, 6))]
            return [tag, node[1]]
        if len(node) == 2:
            return [tag, _instantiate_backbone(node[1], param_ids, inst_rng, counter)]
        return [
            tag,
            _instantiate_backbone(node[1], param_ids, inst_rng, counter),
            _instantiate_backbone(node[2], param_ids, inst_rng, counter),
        ]

    def _fold_balanced(subs: list[list[Any]]) -> list[Any]:
        cur = subs
        while len(cur) > 1:
            nxt = []
            for j in range(0, len(cur), 2):
                if j + 1 < len(cur):
                    nxt.append(["add", cur[j], cur[j + 1]])
                else:
                    nxt.append(cur[j])
            cur = nxt
        return cur[0]

    instances: list[list[Any]] = []
    for i in range(k):
        inst_rng = np.random.default_rng(seed + 1009 * (i + 1))
        subs: list[list[Any]] = []
        for s_idx in range(n_modules_per_instance):
            if s_idx < n_shared:
                bb_tree, bb_params = shared_backbones[s_idx]
                subs.append(_instantiate_backbone(bb_tree, bb_params, inst_rng, [0]))
            else:
                subs.append(_build_random_expr_ast(inst_rng, depth=4, n_vars=6))
        if regime == "random_uncorrelated_falsification":
            # Randomize top-level fold operators too so zero structural template exists
            cur = subs
            while len(cur) > 1:
                nxt = []
                for j in range(0, len(cur), 2):
                    if j + 1 < len(cur):
                        op = str(_EXPR_BINOPS[int(inst_rng.integers(0, len(_EXPR_BINOPS)))])
                        nxt.append([op, cur[j], cur[j + 1]])
                    else:
                        nxt.append(cur[j])
                cur = nxt
            instances.append(cur[0])
        else:
            instances.append(_fold_balanced(subs))
    return instances


def run_executable_dag_seed_benchmark(
    k_values: Sequence[int] = (1, 2, 3, 5, 10, 20, 35),
    n_modules_per_instance: int = 16,
    seed: int = 20261213,
    n_timing_repeats: int = 5,
) -> dict[str, Any]:
    """Execute real AST compression, regeneration, verification, and wall-clock timing (P20-1).

    For four artifact modularity regimes (high-modularity, mid-modularity, low-modularity
    adverse control, and zero-sharing random falsification control) and target multiplicities k:
      1. Discovers a parametric seed template purely from raw concrete AST instances via
         structural anti-unification (zero access to generator labels).
      2. Serializes raw, zlib, and lzma byte bundles for:
         - Direct monolithic copies (uncompressed, zlib, lzma)
         - Trivial exact-subtree hash-consing dedup baseline
         - Extracted parametric seed + per-instance bindings (raw, zlib, lzma)
      3. Losslessly regenerates every concrete AST instance and verifies 100% exact structural
         equality + functional evaluation equivalence across 16 deterministic input vectors.
      4. Measures real wall-clock timings (`time.perf_counter()`, median across repeats) AND
         deterministic AST node operation counts for both full cold extraction+regeneration and
         incremental structural maintenance (patching a shared operator and re-verifying).
    """
    rng_env = np.random.default_rng(seed + 777)
    test_envs = [rng_env.uniform(-2.0, 2.0, size=6).tolist() for _ in range(16)]

    regimes = [
        ("modular_high_rho85", "High-Modularity Parametric AST (87.5% shared)", False),
        ("modular_mid_rho50", "Mid-Modularity Mixed AST (50.0% shared)", False),
        ("bespoke_low_rho05_control", "Low-Modularity Bespoke Control (6.25% shared)", True),
        ("random_uncorrelated_falsification", "Random Uncorrelated AST (0% shared, falsification)", True),
    ]

    regime_reports: dict[str, Any] = {}
    for r_idx, (reg_id, reg_label, is_ctrl) in enumerate(regimes):
        k_records: list[dict[str, Any]] = []
        for k in k_values:
            instances = _generate_dag_instance_family(
                regime=reg_id,
                k=int(k),
                n_modules_per_instance=n_modules_per_instance,
                seed=seed + 100000 * r_idx + 100 * int(k),
            )

            # --- Deterministic byte measurements ---
            direct_raw = json.dumps(instances, separators=(",", ":")).encode("utf-8")
            direct_zlib = zlib.compress(direct_raw, level=6)
            direct_lzma = lzma.compress(direct_raw, preset=3)

            dedup_raw = _naive_subtree_dedup_serialize(instances)
            dedup_zlib = zlib.compress(dedup_raw, level=6)

            template, bindings = _anti_unify_ast_family(instances)
            n_slots = len(bindings[0]) if bindings else 0
            # Compact ordered-slot serialization (still pays manifest overhead at k=1)
            seed_payload = {
                "seed_schema_version": 1,
                "template": template,
                "bindings": [[b[sid] for sid in range(n_slots)] for b in bindings],
            }
            seed_raw = json.dumps(seed_payload, separators=(",", ":")).encode("utf-8")
            seed_zlib = zlib.compress(seed_raw, level=6)
            seed_lzma = lzma.compress(seed_raw, preset=3)

            # --- Exact lossless regeneration & functional verification ---
            n_exact_match = 0
            n_post_patch_exact = 0
            max_eval_err = 0.0
            total_ast_nodes_direct = 0
            patched_tpl_check = _patch_ast_shared_op(template, "add", "max")
            for i, orig in enumerate(instances):
                total_ast_nodes_direct += _count_ast_nodes(orig)
                regen = _regenerate_ast_from_seed(template, bindings[i])
                if regen == orig:
                    n_exact_match += 1
                # Verify post-patch functional equivalence: patching template + bindings == patching orig
                patched_orig = _patch_ast_shared_op(orig, "add", "max")
                patched_b_i = {sid: _patch_ast_shared_op(val, "add", "max") for sid, val in bindings[i].items()}
                regen_patched = _regenerate_ast_from_seed(patched_tpl_check, patched_b_i)
                if regen_patched == patched_orig:
                    n_post_patch_exact += 1
                for env in test_envs:
                    err = abs(_eval_expr_ast(orig, env) - _eval_expr_ast(regen, env))
                    if err > max_eval_err:
                        max_eval_err = err

            template_nodes = _count_ast_nodes(template)
            binding_nodes_total = sum(
                sum(_count_ast_nodes(v) for v in b.values()) for b in bindings
            )
            discovered_shared_fraction = float(
                max(0, template_nodes - len(bindings[0]))
                / max(total_ast_nodes_direct / max(int(k), 1), 1.0)
            ) if int(k) >= 2 else 0.0

            # Deterministic AST verification/refactor operation counts:
            # Direct maintenance: patch + typecheck/hash all k full ASTs
            direct_maintain_ops = int(total_ast_nodes_direct)
            # Seed maintenance: patch + typecheck/hash shared template ONCE + patch + typecheck/hash each binding
            seed_maintain_ops = int(template_nodes + binding_nodes_total)

            # --- Real wall-clock timing measurements (median over n_timing_repeats) ---
            direct_build_ms_samples: list[float] = []
            seed_build_ms_samples: list[float] = []
            direct_maint_ms_samples: list[float] = []
            seed_maint_ms_samples: list[float] = []

            for _ in range(n_timing_repeats):
                t0 = time.perf_counter()
                d_bytes = json.dumps(instances, separators=(",", ":")).encode("utf-8")
                _ = zlib.compress(d_bytes, level=6)
                for inst in instances:
                    ok_i, _, _ = _typecheck_and_hash_ast(inst)
                    assert ok_i
                direct_build_ms_samples.append((time.perf_counter() - t0) * 1000.0)

                t0 = time.perf_counter()
                tpl_t, bnd_t = _anti_unify_ast_family(instances)
                ns_t = len(bnd_t[0]) if bnd_t else 0
                s_bytes = json.dumps(
                    {
                        "seed_schema_version": 1,
                        "template": tpl_t,
                        "bindings": [[b[sid] for sid in range(ns_t)] for b in bnd_t],
                    },
                    separators=(",", ":"),
                ).encode("utf-8")
                _ = zlib.compress(s_bytes, level=6)
                for i in range(len(instances)):
                    rg = _regenerate_ast_from_seed(tpl_t, bnd_t[i])
                    ok_r, _, _ = _typecheck_and_hash_ast(rg)
                    assert ok_r
                seed_build_ms_samples.append((time.perf_counter() - t0) * 1000.0)

                # Maintenance refactor timing: direct patches & re-verifies all k copies
                t0 = time.perf_counter()
                direct_hashes = []
                for inst in instances:
                    patched = _patch_ast_shared_op(inst, "add", "max")
                    ok_p, hp, _ = _typecheck_and_hash_ast(patched)
                    assert ok_p
                    direct_hashes.append(hp)
                direct_maint_ms_samples.append((time.perf_counter() - t0) * 1000.0)

                # Maintenance refactor timing: seed patches & verifies shared template once + patches & verifies bindings
                t0 = time.perf_counter()
                patched_tpl = _patch_ast_shared_op(template, "add", "max")
                ok_tpl, h_tpl, _ = _typecheck_and_hash_ast(patched_tpl)
                assert ok_tpl
                seed_binding_ok = True
                for b in bindings:
                    for val in b.values():
                        p_val = _patch_ast_shared_op(val, "add", "max")
                        ok_v, _, _ = _typecheck_and_hash_ast(p_val)
                        seed_binding_ok = seed_binding_ok and ok_v
                assert seed_binding_ok and len(h_tpl) > 0
                seed_maint_ms_samples.append((time.perf_counter() - t0) * 1000.0)

            d_maint_med = float(np.median(direct_maint_ms_samples))
            s_maint_med = float(np.median(seed_maint_ms_samples))

            k_records.append(
                {
                    "k": int(k),
                    "verified_exact_instances": int(n_exact_match),
                    "verified_post_patch_exact_instances": int(n_post_patch_exact),
                    "all_instances_verified_exact": bool(
                        n_exact_match == int(k) and n_post_patch_exact == int(k)
                    ),
                    "max_functional_eval_error": float(max_eval_err),
                    "direct_ast_nodes_total": int(total_ast_nodes_direct),
                    "seed_template_nodes": int(template_nodes),
                    "seed_binding_nodes_total": int(binding_nodes_total),
                    "n_discovered_slots": int(len(bindings[0])),
                    "discovered_shared_node_fraction": discovered_shared_fraction,
                    "bytes": {
                        "direct_raw": len(direct_raw),
                        "direct_zlib": len(direct_zlib),
                        "direct_lzma": len(direct_lzma),
                        "naive_dedup_raw": len(dedup_raw),
                        "naive_dedup_zlib": len(dedup_zlib),
                        "seed_raw": len(seed_raw),
                        "seed_zlib": len(seed_zlib),
                        "seed_lzma": len(seed_lzma),
                    },
                    "ratios_deterministic": {
                        "raw_byte_compression_direct_over_seed": float(len(direct_raw) / max(len(seed_raw), 1)),
                        "zlib_byte_compression_direct_over_seed": float(len(direct_zlib) / max(len(seed_zlib), 1)),
                        "lzma_byte_compression_direct_over_seed": float(len(direct_lzma) / max(len(seed_lzma), 1)),
                        "raw_byte_compression_dedup_over_seed": float(len(dedup_raw) / max(len(seed_raw), 1)),
                        "ast_maintain_ops_direct_over_seed": float(direct_maintain_ops / max(seed_maintain_ops, 1)),
                    },
                    "wall_clock_ms_measured": {
                        "n_repeats": int(n_timing_repeats),
                        "direct_build_and_verify_median": float(np.median(direct_build_ms_samples)),
                        "seed_extract_regen_verify_median": float(np.median(seed_build_ms_samples)),
                        "direct_maintain_refactor_median": d_maint_med,
                        "seed_maintain_refactor_median": s_maint_med,
                        "maintain_wall_clock_speedup": float(d_maint_med / max(s_maint_med, 1e-9)),
                    },
                }
            )

        def _first_k_winning(key_fn) -> int | None:
            for rec in k_records:
                if key_fn(rec) > 1.0:
                    return int(rec["k"])
            return None

        regime_reports[reg_id] = {
            "label": reg_label,
            "is_adverse_control": bool(is_ctrl),
            "k_star_raw_bytes": _first_k_winning(lambda r: r["ratios_deterministic"]["raw_byte_compression_direct_over_seed"]),
            "k_star_zlib_bytes": _first_k_winning(lambda r: r["ratios_deterministic"]["zlib_byte_compression_direct_over_seed"]),
            "k_star_lzma_bytes": _first_k_winning(lambda r: r["ratios_deterministic"]["lzma_byte_compression_direct_over_seed"]),
            "k_star_maintain_ops": _first_k_winning(lambda r: r["ratios_deterministic"]["ast_maintain_ops_direct_over_seed"]),
            "k_max_summary": {
                "k": k_records[-1]["k"],
                "raw_byte_ratio": k_records[-1]["ratios_deterministic"]["raw_byte_compression_direct_over_seed"],
                "zlib_byte_ratio": k_records[-1]["ratios_deterministic"]["zlib_byte_compression_direct_over_seed"],
                "lzma_byte_ratio": k_records[-1]["ratios_deterministic"]["lzma_byte_compression_direct_over_seed"],
                "maintain_ops_ratio": k_records[-1]["ratios_deterministic"]["ast_maintain_ops_direct_over_seed"],
                "maintain_wall_clock_speedup": k_records[-1]["wall_clock_ms_measured"]["maintain_wall_clock_speedup"],
            },
            "curve": k_records,
        }

    return {
        "evaluation_mode": "executable_measured_compression_regeneration",
        "is_measured": True,
        "seed": int(seed),
        "n_modules_per_instance": int(n_modules_per_instance),
        "all_regimes_exact_regeneration_verified": all(
            all(rec["all_instances_verified_exact"] and rec["max_functional_eval_error"] == 0.0 for rec in rep["curve"])
            for rep in regime_reports.values()
        ),
        "falsification_control_never_wins_raw_bytes": (
            regime_reports["random_uncorrelated_falsification"]["k_star_raw_bytes"] is None
        ),
        "regimes": regime_reports,
    }


_IDENT_RE = re.compile(r"\b[A-Za-z_][A-Za-z0-9_'.]*\b")


def run_executable_mathlib_lossless_compression(
    families: Sequence[tuple[str, Sequence[pathlib.Path], bool]],
    min_template_count: int = 3,
    n_timing_repeats: int = 3,
) -> dict[str, Any]:
    """Run REAL lossless parametric line-template compression + regeneration on actual mathlib4 files.

    For each family of real `.lean` files:
      1. Extracts a lossless parametric line-template seed dictionary by abstracting identifier
         tokens into positional slots `§0, §1, ...` for normalized structural line templates that
         occur at least `min_template_count` times across the family.
      2. Encodes every line of every file either as a template reference `[tpl_id, [slot_args]]`
         or as a literal residual string, serializing both raw and compressed (`zlib`, `lzma`)
         seed bundles alongside monolithic direct baselines (`raw`, `zlib`, `lzma`).
      3. Losslessly regenerates EVERY `.lean` file byte-for-byte and verifies 100% SHA-256 match
         against the original on-disk file bytes.
      4. Measures real wall-clock extraction and regeneration times (`time.perf_counter()`).
    """
    family_reports: list[dict[str, Any]] = []

    for fam_name, paths, is_ctrl in families:
        existing = [pathlib.Path(p) for p in paths if pathlib.Path(p).exists()]
        if not existing:
            continue
        # Use unique relative identifiers so sibling files like */Basic.lean never collide
        file_texts = [
            (f"{idx:02d}:{fp.parent.name}/{fp.name}", fp.read_text(encoding="utf-8", errors="replace"))
            for idx, fp in enumerate(existing)
        ]
        orig_sha256 = {
            fid: hashlib.sha256(txt.encode("utf-8")).hexdigest() for fid, txt in file_texts
        }

        def _compress_family() -> tuple[bytes, dict[str, Any]]:
            # Pass 1: discover repeated structural templates across all files
            skeleton_counts: dict[str, int] = {}
            skeleton_fixed_len: dict[str, int] = {}
            parsed_files: list[tuple[str, list[tuple[str, list[str], str]]]] = []
            for fid, txt in file_texts:
                lines = txt.splitlines(keepends=True)
                parsed_lines = []
                for ln in lines:
                    args: list[str] = []

                    def _repl(m: re.Match[str]) -> str:
                        tok = m.group(0)
                        if tok in (
                            "theorem", "lemma", "def", "instance", "structure", "class", "abbrev",
                            "where", "by", "fun", "let", "in", "if", "then", "else", "match", "with",
                            "import", "open", "namespace", "end", "section", "variable", "universe",
                            "private", "protected", "noncomputable", "scoped", "local", "attribute",
                            "simp", "ext", "rfl", "exact", "apply", "intro", "intros", "rw", "have",
                            "show", "calc", "Prop", "Type", "Sort",
                        ):
                            return tok
                        idx_arg = len(args)
                        args.append(tok)
                        return f"\x01{idx_arg}\x02"

                    skel = _IDENT_RE.sub(_repl, ln)
                    parsed_lines.append((skel, args, ln))
                    # Fixed bytes saved per line = len(orig_ln) - sum(len(a)+1 for a in args) - ref_overhead
                    fixed_bytes = len(ln.encode("utf-8")) - sum(len(a.encode("utf-8")) + 1 for a in args)
                    if len(args) >= 1 and fixed_bytes >= 10:
                        skeleton_counts[skel] = skeleton_counts.get(skel, 0) + 1
                        skeleton_fixed_len[skel] = fixed_bytes
                parsed_files.append((fid, parsed_lines))

            # Only keep templates that yield strict positive raw-byte savings across the family
            kept_skels = sorted(
                [
                    sk
                    for sk, cnt in skeleton_counts.items()
                    if cnt >= min_template_count
                    and (cnt - 1) * skeleton_fixed_len[sk] > (cnt * 6 + len(sk.encode("utf-8")) + 4)
                ],
                key=lambda s: (-skeleton_counts[s] * skeleton_fixed_len[s], s),
            )
            skel_to_id = {sk: idx for idx, sk in enumerate(kept_skels)}

            encoded_files: list[dict[str, Any]] = []
            n_total_lines = 0
            n_templated_lines = 0
            for fid, parsed_lines in parsed_files:
                enc_lines: list[str] = []
                for skel, args, orig_ln in parsed_lines:
                    n_total_lines += 1
                    tid = skel_to_id.get(skel)
                    if tid is not None:
                        # Compact single-string template call: "\x03<tid>\x04arg0\x04arg1..."
                        enc_ref = "\x03" + str(tid) + "\x04" + "\x04".join(args)
                        if len(enc_ref.encode("utf-8")) < len(orig_ln.encode("utf-8")):
                            enc_lines.append(enc_ref)
                            n_templated_lines += 1
                            continue
                    # Literal line prefixed with "\x05" only if it starts with "\x03" or "\x05"
                    if orig_ln.startswith(("\x03", "\x05")):
                        enc_lines.append("\x05" + orig_ln)
                    else:
                        enc_lines.append(orig_ln)
                encoded_files.append({"f": fid, "t": "".join(
                    (e + "\x06") if e.startswith("\x03") else e for e in enc_lines
                )})

            # Serialize raw UTF-8 container (same binary framing as direct_raw; avoids JSON \u0003 bloat)
            header_blob = "\x1d".join(kept_skels)
            files_blob = "\x1c".join(f"{fr['f']}\x1f{fr['t']}" for fr in encoded_files)
            bundle_bytes = (header_blob + "\x1e" + files_blob).encode("utf-8")
            meta = {
                "n_templates_extracted": len(kept_skels),
                "n_total_lines": n_total_lines,
                "n_templated_lines": n_templated_lines,
                "templated_line_fraction": float(n_templated_lines / max(n_total_lines, 1)),
            }
            return bundle_bytes, meta

        def _regenerate_and_verify(bundle_bytes: bytes) -> tuple[int, int]:
            raw_str = bundle_bytes.decode("utf-8")
            header_blob, files_blob = raw_str.split("\x1e", 1)
            templates = header_blob.split("\x1d") if header_blob else []
            file_entries = files_blob.split("\x1c") if files_blob else []
            verified = 0
            for entry in file_entries:
                fid, blob = entry.split("\x1f", 1)
                out_chunks: list[str] = []
                pos = 0
                n_len = len(blob)
                while pos < n_len:
                    if blob[pos] == "\x03":
                        end_idx = blob.index("\x06", pos + 1)
                        parts = blob[pos + 1 : end_idx].split("\x04")
                        tid = int(parts[0])
                        args = parts[1:]
                        tpl = templates[tid]
                        out_chunks.append(re.sub(r"\x01(\d+)\x02", lambda m: args[int(m.group(1))], tpl))
                        pos = end_idx + 1
                    elif blob[pos] == "\x05":
                        # Literal line escaped at start
                        nl = blob.find("\n", pos + 1)
                        nxt = n_len if nl == -1 else nl + 1
                        out_chunks.append(blob[pos + 1 : nxt])
                        pos = nxt
                    else:
                        # Advance up to next control marker
                        c3 = blob.find("\x03", pos)
                        c5 = blob.find("\x05", pos)
                        cands = [c for c in (c3, c5) if c != -1]
                        nxt = min(cands) if cands else n_len
                        out_chunks.append(blob[pos:nxt])
                        pos = nxt
                rebuilt_text = "".join(out_chunks)
                if hashlib.sha256(rebuilt_text.encode("utf-8")).hexdigest() == orig_sha256[fid]:
                    verified += 1
            return verified, len(file_entries)

        direct_raw = ("\x1c".join(f"{fid}\x1f{t}" for fid, t in file_texts)).encode("utf-8")
        direct_zlib = zlib.compress(direct_raw, level=6)
        direct_lzma = lzma.compress(direct_raw, preset=3)

        extract_ms_samples: list[float] = []
        regen_ms_samples: list[float] = []
        direct_zlib_ms_samples: list[float] = []
        bundle_bytes = b""
        meta: dict[str, Any] = {}
        n_ver, n_tot = 0, 0
        for _ in range(n_timing_repeats):
            t0 = time.perf_counter()
            bundle_bytes, meta = _compress_family()
            extract_ms_samples.append((time.perf_counter() - t0) * 1000.0)

            t0 = time.perf_counter()
            n_ver, n_tot = _regenerate_and_verify(bundle_bytes)
            regen_ms_samples.append((time.perf_counter() - t0) * 1000.0)

            t0 = time.perf_counter()
            _ = zlib.decompress(zlib.compress(direct_raw, level=6))
            direct_zlib_ms_samples.append((time.perf_counter() - t0) * 1000.0)

        seed_zlib = zlib.compress(bundle_bytes, level=6)
        seed_lzma = lzma.compress(bundle_bytes, preset=3)

        family_reports.append(
            {
                "family_name": fam_name,
                "is_adverse_control": bool(is_ctrl),
                "n_files": len(existing),
                "n_files_sha256_verified": int(n_ver),
                "all_files_sha256_verified": bool(n_ver == n_tot and n_tot == len(existing)),
                **meta,
                "bytes": {
                    "direct_raw": len(direct_raw),
                    "direct_zlib": len(direct_zlib),
                    "direct_lzma": len(direct_lzma),
                    "seed_bundle_raw": len(bundle_bytes),
                    "seed_bundle_zlib": len(seed_zlib),
                    "seed_bundle_lzma": len(seed_lzma),
                },
                "ratios_deterministic": {
                    "raw_direct_over_seed_raw": float(len(direct_raw) / max(len(bundle_bytes), 1)),
                    "zlib_direct_over_seed_zlib": float(len(direct_zlib) / max(len(seed_zlib), 1)),
                    "lzma_direct_over_seed_lzma": float(len(direct_lzma) / max(len(seed_lzma), 1)),
                    "direct_raw_over_direct_zlib_baseline": float(len(direct_raw) / max(len(direct_zlib), 1)),
                    "direct_raw_over_direct_lzma_baseline": float(len(direct_raw) / max(len(direct_lzma), 1)),
                },
                "wall_clock_ms_measured": {
                    "extract_median_ms": float(np.median(extract_ms_samples)),
                    "regenerate_and_sha256_verify_median_ms": float(np.median(regen_ms_samples)),
                    "direct_zlib_roundtrip_median_ms": float(np.median(direct_zlib_ms_samples)),
                },
            }
        )

    return {
        "evaluation_mode": "executable_measured_mathlib_lossless_compression",
        "is_measured": True,
        "all_families_sha256_verified": all(r["all_files_sha256_verified"] for r in family_reports),
        "families": family_reports,
    }
