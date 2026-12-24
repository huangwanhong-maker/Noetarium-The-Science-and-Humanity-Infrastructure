"""Non-equilibrium thermodynamics of living proof maintenance (Wave 3 Paper P04; ADR 0233).

Reuses `science.claim_vitality` upkeep solvers and implements:
  1. Exact discrete/continuous Kalman tracking variance `V_bar` (`Prop 9`),
     information-rate tracking product `I_dot * V_bar = (q/2) * A/L >= q/2` (`Prop 10`),
     and explicit Sagawa-Ueda measurement vs. memory-reset work accounting.
  2. Exact CTMC stationary distribution, Schnakenberg entropy production `sigma`,
     exact Drazin/group-inverse asymptotic current variance `v`, bipartite vs.
     non-bipartite subsystem dissipation splitting, and TUR audit `Q_TUR = sigma * v / j^2 >= 2`.
  3. Lorden/Page CUSUM changepoint detector and event-labeled vs. mismatch-only
     coarse-grained audit detection-delay separation.
  4. Exact phase-averaged continuous-time longitudinal replay of upkeep schedules
     over real held-out fix-event timestamps, reporting both weighted staleness
     and worst-case uninspected area lag / stale age.
"""

from __future__ import annotations

from collections import deque
import math
from typing import Mapping, Sequence

import numpy as np
from scipy.optimize import brentq
from scipy.special import lambertw

from science.claim_vitality import (
    freshness_exp,
    solve_cho_garcia_molina,
    solve_linear_age_loss_upkeep,
    solve_prop_a6_sqrt_proxy,
    solve_uniform_upkeep,
    stale_exposure_exp,
)

__all__ = [
    "solve_cho_garcia_molina",
    "solve_linear_age_loss_upkeep",
    "solve_prop_a6_sqrt_proxy",
    "solve_uniform_upkeep",
    "freshness_exp",
    "stale_exposure_exp",
    "compare_upkeep_policies",
    "replay_upkeep_schedule",
    "kalman_tracking_info_rate",
    "bipartite_markov_tur_audit",
    "random_bipartite_ctmc",
    "random_equilibrium_ctmc",
    "nonbipartite_coupled_ctmc",
    "bernoulli_kl",
    "lorden_cusum_detector",
    "exact_bernoulli_cusum_excursion_arl",
    "calibrate_equal_arl0_cusum_comparison",
    "simulate_cusum_audit_separation",
    "lindy_freshness",
    "lindy_freshness_deriv",
    "solve_dag_weighted_cgm_fast",
    "solve_lindy_upkeep",
    "compute_dag_downstream_cones",
    "replay_dag_true_nonoverlapping_exposure",
    "multimode_kalman_sagawa_audit",
    "coarse_grained_ring_tur_audit",
    "verify_unmarked_two_block_reversal_and_waiting_time",
    "nonbipartite_simultaneous_tur_map_point",
    "discrete_time_bernoulli_tur",
]


# ===========================================================================
# 1. Upkeep Policy Suite & Exact Longitudinal Event Replay
# ===========================================================================

def compare_upkeep_policies(
    lambdas: Sequence[float],
    budget: float,
    weights: Sequence[float] | None = None,
    costs: Sequence[float] | None = None,
) -> dict[str, dict]:
    """Solve all four upkeep allocators on identical hazards and audit budget."""
    return {
        "cho_garcia_molina": solve_cho_garcia_molina(lambdas, budget, weights=weights, costs=costs),
        "prop33_linear_age_loss": solve_linear_age_loss_upkeep(lambdas, budget, weights=weights, costs=costs),
        "prop_a6_sqrt_proxy": solve_prop_a6_sqrt_proxy(lambdas, budget, weights=weights, costs=costs),
        "uniform": solve_uniform_upkeep(lambdas, budget, weights=weights, costs=costs),
    }


def _replay_single_file_phase(
    events: Sequence[float],
    freq: float,
    window: float,
    phase: float,
) -> tuple[float, float, float]:
    """Exact continuous-time stale fraction, mean stale age, and max stale age on (0, window].

    `events` must be sorted ascending inside `(0, window]`.
    When `freq <= 0`, zero checks occur during `(0, window]`.
    """
    if not events:
        return 0.0, 0.0, 0.0

    if freq <= 1e-12:
        t0 = events[0]
        dur = max(0.0, window - t0)
        return dur / window, (0.5 * dur * dur) / window, dur

    period = 1.0 / freq
    # Build check epoch boundaries inside (0, window]
    checks: list[float] = []
    t_c = phase
    while t_c < window:
        if t_c > 0.0:
            checks.append(t_c)
        t_c += period
    checks.append(window)

    stale_time = 0.0
    age_integral = 0.0
    max_age = 0.0
    ev_idx = 0
    n_ev = len(events)
    seg_start = 0.0
    for seg_end in checks:
        while ev_idx < n_ev and events[ev_idx] <= seg_start:
            ev_idx += 1
        if ev_idx < n_ev and events[ev_idx] <= seg_end:
            first_ev = events[ev_idx]
            dur = seg_end - first_ev
            stale_time += dur
            age_integral += 0.5 * dur * dur
            if dur > max_age:
                max_age = dur
            while ev_idx < n_ev and events[ev_idx] <= seg_end:
                ev_idx += 1
        seg_start = seg_end

    return stale_time / window, age_integral / window, max_age


def replay_upkeep_schedule(
    area_names: Sequence[str],
    area_file_events: Mapping[str, Sequence[Sequence[float]]],
    frequencies: Sequence[float],
    window_duration: float,
    weights: Sequence[float] | None = None,
    n_phases: int = 24,
) -> dict:
    """Replay an upkeep schedule `{area_i -> freq_i}` on held-out real event timestamps.

    Computes exact phase-averaged continuous-time metrics over `(0, window_duration]`:
      - `total_weighted_empirical_stale`: sum_i w_i * mean_{file in i} stale_frac(file)
      - `mean_area_stale_age`: unweighted mean of per-area mean stale age (same units as window)
      - `worst_area_stale_frac`: max_i mean_{file in i} stale_frac(file)
      - `worst_area_mean_stale_age`: max_i mean_{file in i} mean_stale_age(file)
      - `worst_area_max_stale_age`: max_i mean_{file in i} max_stale_age(file)
      - `worst_file_max_stale_age`: global max stale age across all files
      - `worst_uninspected_area_lag_capped`: max_i min(window_duration, 1 / f_i)
      - `abandoned_count`: count of areas with `f_i <= 1e-12`
    """
    k = len(area_names)
    ws = [1.0] * k if weights is None else [float(w) for w in weights]
    per_area = []
    worst_file_max_age = 0.0
    abandoned_areas: list[str] = []

    for name, freq, w in zip(area_names, frequencies, ws):
        f_val = float(freq)
        files = area_file_events[name]
        n_files = len(files)
        if f_val <= 1e-12:
            abandoned_areas.append(name)
            phases = [0.0]
            uninspected_lag_capped = float(window_duration)
            uninspected_lag_uncapped = None
        else:
            period = 1.0 / f_val
            phases = [(m + 0.5) / n_phases * period for m in range(n_phases)]
            uninspected_lag_capped = min(float(window_duration), period)
            uninspected_lag_uncapped = period

        sf_sum = 0.0
        ma_sum = 0.0
        xa_sum = 0.0
        area_file_peak = 0.0
        for evs in files:
            f_sf = 0.0
            f_ma = 0.0
            f_xa = 0.0
            for ph in phases:
                sf, ma, xa = _replay_single_file_phase(evs, f_val, window_duration, ph)
                f_sf += sf
                f_ma += ma
                f_xa += xa
            inv_p = 1.0 / len(phases)
            f_sf *= inv_p
            f_ma *= inv_p
            f_xa *= inv_p
            sf_sum += f_sf
            ma_sum += f_ma
            xa_sum += f_xa
            if f_xa > area_file_peak:
                area_file_peak = f_xa
            if f_xa > worst_file_max_age:
                worst_file_max_age = f_xa

        denom = max(1, n_files)
        per_area.append({
            "area": name,
            "n_files": n_files,
            "weight": w,
            "frequency": f_val,
            "empirical_stale_frac": sf_sum / denom,
            "empirical_mean_stale_age": ma_sum / denom,
            "empirical_mean_file_max_age": xa_sum / denom,
            "empirical_peak_file_max_age": area_file_peak,
            "uninspected_lag_capped": uninspected_lag_capped,
            "uninspected_lag_uncapped": uninspected_lag_uncapped,
        })

    return {
        "total_weighted_empirical_stale": float(sum(a["weight"] * a["empirical_stale_frac"] for a in per_area)),
        "mean_area_empirical_stale": float(np.mean([a["empirical_stale_frac"] for a in per_area])),
        "mean_area_stale_age": float(np.mean([a["empirical_mean_stale_age"] for a in per_area])),
        "worst_area_stale_frac": float(max(a["empirical_stale_frac"] for a in per_area)),
        "worst_area_mean_stale_age": float(max(a["empirical_mean_stale_age"] for a in per_area)),
        "worst_area_mean_file_max_age": float(max(a["empirical_mean_file_max_age"] for a in per_area)),
        "worst_file_max_stale_age": float(worst_file_max_age),
        "worst_uninspected_area_lag_capped": float(max(a["uninspected_lag_capped"] for a in per_area)),
        "abandoned_count": len(abandoned_areas),
        "abandoned_areas": abandoned_areas,
        "per_area": per_area,
    }


# ===========================================================================
# 2. Kalman Time-Averaged Tracking, Info-Rate Identity, and Sagawa-Ueda Ledger
# ===========================================================================

def kalman_tracking_info_rate(
    q: float,
    r_obs: float,
    dt_grid: Sequence[float],
    kT: float = 1.0,
) -> dict:
    """Exact discrete/continuous Kalman steady state, `Prop 9` `V_bar`, `Prop 10`
    info-rate product `I_dot * V_bar = (q/2) * A/L >= q/2`, and Sagawa-Ueda reset ledger.

    Parameters:
    q : float
        Scalar drift diffusion variance per unit time (`q > 0`).
    r_obs : float
        Per-audit observation noise variance (`r_obs > 0`).
    dt_grid : Sequence[float]
        Audit cadence intervals `T > 0` (`f = 1 / T`).
    kT : float
        Thermal energy scale `k_B T > 0`.
    """
    if q <= 0.0 or r_obs <= 0.0 or kT <= 0.0:
        raise ValueError("q, r_obs, and kT must be strictly positive.")

    records = []
    max_riccati_residual = 0.0
    max_identity_residual = 0.0
    min_info_product_ratio = float("inf")
    min_power_variance_ratio = float("inf")

    for dt_raw in dt_grid:
        T = float(dt_raw)
        if T <= 0.0:
            raise ValueError("All dt values must be strictly positive.")
        freq = 1.0 / T
        # Exact steady-state discrete Riccati solution:
        # P_minus = P_plus + q*T,  P_plus = (P_minus * r_obs) / (P_minus + r_obs)
        # => P_minus^2 - q*T*P_minus - q*T*r_obs = 0
        disc = math.sqrt((q * T) ** 2 + 4.0 * q * T * r_obs)
        p_minus = 0.5 * (q * T + disc)
        p_plus = p_minus - q * T
        riccati_rhs = (p_minus * r_obs) / (p_minus + r_obs)
        riccati_res = abs(p_plus - riccati_rhs)
        if riccati_res > max_riccati_residual:
            max_riccati_residual = riccati_res

        # Exact Prop 9 time-averaged variance
        v_bar = 0.5 * (p_plus + p_minus)
        v_bar_closed = math.sqrt((0.5 * q * T) ** 2 + q * T * r_obs)
        v_bar_continuous_limit = math.sqrt(q * (r_obs * T))

        # Exact Prop 10 per-step information gain (nats & bits) and info rate
        i_step_nats = 0.5 * math.log(p_minus / p_plus)
        i_step_bits = i_step_nats / math.log(2.0)
        i_dot_nats = i_step_nats / T
        i_dot_bits = i_step_bits / T

        # Arithmetic mean A(P+, P-) and logarithmic mean L(P+, P-)
        arith_mean = v_bar
        log_mean = (p_minus - p_plus) / math.log(p_minus / p_plus)
        al_ratio = arith_mean / log_mean

        info_vbar_product = i_dot_nats * v_bar
        prop10_rhs = 0.5 * q * al_ratio
        id_res = abs(info_vbar_product - prop10_rhs)
        if id_res > max_identity_residual:
            max_identity_residual = id_res
        prod_ratio = info_vbar_product / (0.5 * q)
        if prod_ratio < min_info_product_ratio:
            min_info_product_ratio = prod_ratio

        # Explicit Sagawa-Ueda cyclic memory/bath/reset accounting
        w_measure_passive = 0.0
        w_reset_min = kT * i_step_nats
        w_total_min = w_measure_passive + w_reset_min
        power_total_min = w_total_min / T
        power_vbar_product = power_total_min * v_bar
        pv_ratio = power_vbar_product / (0.5 * kT * q)
        if pv_ratio < min_power_variance_ratio:
            min_power_variance_ratio = pv_ratio

        records.append({
            "T": T,
            "freq": freq,
            "P_plus": p_plus,
            "P_minus": p_minus,
            "V_bar": v_bar,
            "V_bar_closed": v_bar_closed,
            "V_bar_continuous_limit": v_bar_continuous_limit,
            "I_step_nats": i_step_nats,
            "I_step_bits": i_step_bits,
            "I_dot_nats": i_dot_nats,
            "I_dot_bits": i_dot_bits,
            "A_over_L": al_ratio,
            "I_dot_V_bar": info_vbar_product,
            "W_measure_passive": w_measure_passive,
            "W_reset_min": w_reset_min,
            "W_total_min": w_total_min,
            "power_total_min": power_total_min,
            "power_V_bar_product": power_vbar_product,
            "power_V_bar_ratio_to_bound": pv_ratio,
        })

    return {
        "q": q,
        "r_obs": r_obs,
        "kT": kT,
        "landauer_lower_bound": 0.5 * kT * q,
        "max_riccati_residual": max_riccati_residual,
        "max_prop10_identity_residual": max_identity_residual,
        "min_info_product_ratio_to_q_half": min_info_product_ratio,
        "min_power_variance_ratio_to_bound": min_power_variance_ratio,
        "all_satisfy_prop10_bound": bool(min_info_product_ratio >= 1.0 - 1e-12),
        "grid": records,
    }


# ===========================================================================
# 3. Continuous-Time Markov Jump Process TUR Audit (Drazin / Group Inverse)
# ===========================================================================

def _stationary_distribution(W: np.ndarray) -> np.ndarray:
    """Solve `pi @ W = 0`, `sum(pi) = 1` for an irreducible CTMC generator `W`."""
    n = W.shape[0]
    A = W.T.copy()
    A[-1, :] = 1.0
    b = np.zeros(n, dtype=float)
    b[-1] = 1.0
    pi = np.linalg.solve(A, b)
    pi = np.maximum(pi, 0.0)
    pi /= np.sum(pi)
    return pi


def _tilted_cumulants_fd(
    W: np.ndarray,
    d: np.ndarray,
    h: float = 1e-4,
) -> tuple[float, float]:
    """Cross-check `(j, v)` via second-order finite differences of dominant eigenvalue of `L(s)`."""
    def dom_eig(s: float) -> float:
        L = W * np.exp(s * d)
        np.fill_diagonal(L, np.diag(W))
        vals = np.linalg.eigvals(L)
        return float(np.max(vals.real))

    lp = dom_eig(h)
    lm = dom_eig(-h)
    j_fd = (lp - lm) / (2.0 * h)
    v_fd = (lp + lm) / (h * h)  # since dom_eig(0) = 0 identically
    return j_fd, v_fd


def bipartite_markov_tur_audit(
    W: np.ndarray,
    observable: np.ndarray | None = None,
    bipartite_shape: tuple[int, int] | None = None,
    verify_tilted: bool = False,
) -> dict:
    """Exact steady-state TUR audit for a reversible-support CTMC generator `W`.

    Convention: `W[i, j] >= 0` (`i != j`) is jump rate `i -> j`, and
    `W[i, i] = -sum_{j != i} W[i, j]`.
    Computes exact stationary distribution `pi`, edge currents `j_ij`,
    Schnakenberg entropy production `sigma`, exact asymptotic current variance `v`
    via the Drazin/group inverse `Z = (1 ⊗ pi - W)^{-1} - 1 ⊗ pi`, and exact TUR
    ratio `Q_TUR = sigma * v / j^2 >= 2`.
    """
    W_arr = np.asarray(W, dtype=float).copy()
    n = W_arr.shape[0]
    if W_arr.ndim != 2 or W_arr.shape[1] != n:
        raise ValueError("W must be a square 2D rate matrix.")
    # Enforce exact generator diagonal
    np.fill_diagonal(W_arr, 0.0)
    np.fill_diagonal(W_arr, -np.sum(W_arr, axis=1))

    pi = _stationary_distribution(W_arr)
    stationarity_residual = float(np.max(np.abs(pi @ W_arr)))

    # Edge fluxes J[i, j] = pi_i * W[i, j]
    J = pi[:, None] * W_arr
    np.fill_diagonal(J, 0.0)
    j_edge = J - J.T
    a_edge = J + J.T

    sigma = 0.0
    sigma_quad = 0.0
    affinity = np.zeros((n, n), dtype=float)
    for i in range(n):
        for k in range(i + 1, n):
            wf = J[i, k]
            wb = J[k, i]
            if wf > 0.0 and wb > 0.0:
                aff = math.log(wf / wb)
                affinity[i, k] = aff
                affinity[k, i] = -aff
                sigma += (wf - wb) * aff
                sigma_quad += 2.0 * ((wf - wb) ** 2) / (wf + wb)
            elif wf > 1e-15 or wb > 1e-15:
                raise ValueError("Unidirectional transition without reverse rate breaks microreversibility.")

    if observable is None:
        if sigma > 1e-15:
            d = affinity
        else:
            d = np.zeros((n, n), dtype=float)
            for i in range(n):
                k = (i + 1) % n
                if W_arr[i, k] > 0.0:
                    d[i, k] = 1.0
                    d[k, i] = -1.0
    else:
        d = np.asarray(observable, dtype=float)
        if d.shape != (n, n) or np.max(np.abs(d + d.T)) > 1e-10:
            raise ValueError("observable must be an antisymmetric (n, n) matrix.")

    # Tilted generator derivatives L'(0) and L''(0)
    L1 = W_arr * d
    np.fill_diagonal(L1, 0.0)
    L2 = W_arr * (d ** 2)
    np.fill_diagonal(L2, 0.0)
    ones = np.ones(n, dtype=float)

    j_mean = float(pi @ L1 @ ones)
    # Exact fundamental matrix / negative group inverse Z = (1 ⊗ pi - W)^{-1} - 1 ⊗ pi
    Pi_mat = np.outer(ones, pi)
    Z = np.linalg.inv(Pi_mat - W_arr) - Pi_mat
    v_activity = float(pi @ L2 @ ones)
    v_corr = float(2.0 * (pi @ L1 @ Z @ (L1 @ ones)))
    v_exact = v_activity + v_corr

    if abs(j_mean) > 1e-13:
        q_tur = float(sigma * v_exact / (j_mean * j_mean))
        q_tur_activity = float(sigma * v_activity / (j_mean * j_mean))
    else:
        q_tur = None
        q_tur_activity = None

    out = {
        "n_states": n,
        "pi": pi.tolist(),
        "stationarity_residual": stationarity_residual,
        "sigma": float(sigma),
        "sigma_quad": float(sigma_quad),
        "j_mean": j_mean,
        "v_exact": v_exact,
        "v_activity": v_activity,
        "v_group_inverse_correction": v_corr,
        "Q_TUR": q_tur,
        "Q_TUR_activity_bound": q_tur_activity,
        "tur_satisfied": True if q_tur is None else bool(q_tur >= 2.0 - 1e-9),
        "max_abs_edge_current": float(np.max(np.abs(j_edge))),
    }

    if verify_tilted:
        j_fd, v_fd = _tilted_cumulants_fd(W_arr, d)
        out["tilted_fd_j_err"] = abs(j_mean - j_fd)
        out["tilted_fd_v_err"] = abs(v_exact - v_fd)

    if bipartite_shape is not None:
        nx, ny = bipartite_shape
        if nx * ny != n:
            raise ValueError("bipartite_shape product must equal W.shape[0].")
        sigma_x = 0.0
        sigma_y = 0.0
        sigma_sim = 0.0
        simultaneous_edges = 0
        for i in range(n):
            xi, yi = divmod(i, ny)
            for k in range(i + 1, n):
                xk, yk = divmod(k, ny)
                wf, wb = J[i, k], J[k, i]
                if wf <= 0.0 and wb <= 0.0:
                    continue
                e_sig = (wf - wb) * math.log(wf / wb)
                dx = xi != xk
                dy = yi != yk
                if dx and not dy:
                    sigma_x += e_sig
                elif dy and not dx:
                    sigma_y += e_sig
                elif dx and dy:
                    sigma_sim += e_sig
                    simultaneous_edges += 1
        out["bipartite_audit"] = {
            "shape": [nx, ny],
            "is_strictly_bipartite": simultaneous_edges == 0,
            "simultaneous_jump_edges": simultaneous_edges,
            "sigma_X": float(sigma_x),
            "sigma_Y": float(sigma_y),
            "sigma_simultaneous": float(sigma_sim),
            "additive_splitting_gap": float(abs(sigma - (sigma_x + sigma_y))),
        }

    return out


def random_bipartite_ctmc(
    nx: int,
    ny: int,
    drive_strength: float,
    rng: np.random.Generator,
    unicyclic: bool = False,
) -> np.ndarray:
    """Generate a strictly bipartite (`nx x ny` state) reversible-support driven CTMC."""
    n = nx * ny
    W = np.zeros((n, n), dtype=float)

    if unicyclic:
        # Build a Hamiltonian / single bipartite perimeter cycle on the nx x ny grid
        # (valid for nx = 2, ny >= 2)
        if nx != 2 or ny < 2:
            raise ValueError("unicyclic bipartite ring requires nx == 2, ny >= 2.")
        cycle = [(0, y) for y in range(ny)] + [(1, y) for y in range(ny - 1, -1, -1)]
        idx_cycle = [x * ny + y for x, y in cycle]
        L = len(idx_cycle)
        for m in range(L):
            u = idx_cycle[m]
            v = idx_cycle[(m + 1) % L]
            base = float(rng.uniform(0.5, 2.0))
            bias = drive_strength / L
            W[u, v] = base * math.exp(0.5 * bias)
            W[v, u] = base * math.exp(-0.5 * bias)
    else:
        for x in range(nx):
            for y in range(ny):
                u = x * ny + y
                # X-jump edges (y fixed)
                for x2 in range(x + 1, nx):
                    v = x2 * ny + y
                    base = float(rng.uniform(0.3, 2.5))
                    bias = float(rng.uniform(-drive_strength, drive_strength))
                    W[u, v] = base * math.exp(0.5 * bias)
                    W[v, u] = base * math.exp(-0.5 * bias)
                # Y-jump edges (x fixed)
                for y2 in range(y + 1, ny):
                    v = x * ny + y2
                    base = float(rng.uniform(0.3, 2.5))
                    bias = float(rng.uniform(-drive_strength, drive_strength))
                    W[u, v] = base * math.exp(0.5 * bias)
                    W[v, u] = base * math.exp(-0.5 * bias)

    np.fill_diagonal(W, -np.sum(W, axis=1))
    return W


def random_equilibrium_ctmc(
    nx: int,
    ny: int,
    rng: np.random.Generator,
) -> np.ndarray:
    """Generate a strictly detailed-balanced bipartite equilibrium CTMC (`sigma = 0, j = 0`)."""
    n = nx * ny
    energies = rng.uniform(-1.5, 1.5, size=n)
    W = np.zeros((n, n), dtype=float)
    for x in range(nx):
        for y in range(ny):
            u = x * ny + y
            for x2 in range(x + 1, nx):
                v = x2 * ny + y
                k0 = float(rng.uniform(0.3, 2.5))
                W[u, v] = k0 * math.exp(0.5 * (energies[u] - energies[v]))
                W[v, u] = k0 * math.exp(0.5 * (energies[v] - energies[u]))
            for y2 in range(y + 1, ny):
                v = x * ny + y2
                k0 = float(rng.uniform(0.3, 2.5))
                W[u, v] = k0 * math.exp(0.5 * (energies[u] - energies[v]))
                W[v, u] = k0 * math.exp(0.5 * (energies[v] - energies[u]))
    np.fill_diagonal(W, -np.sum(W, axis=1))
    return W


def nonbipartite_coupled_ctmc(
    nx: int,
    ny: int,
    drive_strength: float,
    simultaneous_rate: float,
    rng: np.random.Generator,
) -> np.ndarray:
    """Generate a non-bipartite CTMC with simultaneous `(x, y) -> (x', y')` jumps."""
    W = random_bipartite_ctmc(nx, ny, drive_strength=drive_strength, rng=rng, unicyclic=False)
    np.fill_diagonal(W, 0.0)
    n = nx * ny
    for i in range(n):
        xi, yi = divmod(i, ny)
        for k in range(i + 1, n):
            xk, yk = divmod(k, ny)
            if xi != xk and yi != yk:
                bias = float(rng.uniform(-drive_strength, drive_strength))
                W[i, k] = simultaneous_rate * math.exp(0.5 * bias)
                W[k, i] = simultaneous_rate * math.exp(-0.5 * bias)
    np.fill_diagonal(W, -np.sum(W, axis=1))
    return W


# ===========================================================================
# 4. Lorden / Page CUSUM Detector & Event-Labeled vs. Mismatch-Only Separation
# ===========================================================================

def bernoulli_kl(p1: float, p0: float) -> float:
    """Exact Kullback-Leibler divergence `D_KL(Bern(p1) || Bern(p0))` in nats."""
    if not (0.0 < p0 < 1.0 and 0.0 < p1 < 1.0):
        raise ValueError("p0 and p1 must lie strictly in (0, 1).")
    return float(p1 * math.log(p1 / p0) + (1.0 - p1) * math.log((1.0 - p1) / (1.0 - p0)))


def lorden_cusum_detector(
    stream: Sequence[int],
    p0: float,
    p1: float,
    threshold: float,
    return_trajectory: bool = False,
) -> dict:
    """Exact Lorden/Page Bernoulli CUSUM detector for `H0: p = p0` vs `H1: p = p1`.

    Computes `S_t = max(0, S_{t-1} + llr(X_t))` and fires at `tau = inf{t >= 1 : S_t >= threshold}`.
    """
    if threshold <= 0.0:
        raise ValueError("threshold must be strictly positive.")
    kl = bernoulli_kl(p1, p0)
    llr1 = math.log(p1 / p0)
    llr0 = math.log((1.0 - p1) / (1.0 - p0))

    stat = 0.0
    max_stat = 0.0
    alarm_step: int | None = None
    traj: list[float] | None = [] if return_trajectory else None

    for idx, x_raw in enumerate(stream, start=1):
        x = int(x_raw)
        inc = llr1 if x != 0 else llr0
        stat = max(0.0, stat + inc)
        if stat > max_stat:
            max_stat = stat
        if traj is not None:
            traj.append(stat)
        if alarm_step is None and stat >= threshold:
            alarm_step = idx

    res = {
        "detected": alarm_step is not None,
        "alarm_step": alarm_step,
        "max_stat": float(max_stat),
        "threshold": float(threshold),
        "kl_divergence": kl,
        "lorden_asymptotic_delay": float(threshold / kl) if kl > 0.0 else float("inf"),
        "stream_length": len(stream),
    }
    if traj is not None:
        res["trajectory"] = traj
    return res


def exact_bernoulli_cusum_excursion_arl(
    p0: float,
    p1: float,
    threshold: float,
    *,
    mass_tol: float = 1e-22,
    max_steps: int = 100000,
    window_fa_horizon: int = 100,
) -> dict[str, float | int]:
    """Compute exact uncapped Bernoulli CUSUM average run lengths (`ARL_0`, change-at-start `E_1[tau]`)
    via renewal excursion propagation (Review X P04).

    Starting from `S_0 = 0`, an excursion ends at the first step `T >= 1` where the log-likelihood
    score crosses `threshold` (upper exit probability `p`) or falls to `<= 0` (reset). By independence
    across resets, the renewal equation yields `E[tau] = E[T] / p`. Also tracks the exact short-window
    null false-alarm probability `P_0(tau <= window_fa_horizon)` by direct DP over the CUSUM state.
    """
    if threshold <= 0.0:
        raise ValueError("threshold must be strictly positive.")
    plus = math.log(p1 / p0)
    minus = math.log((1.0 - p1) / (1.0 - p0))
    live: dict[int, tuple[float, float]] = {0: (1.0, 1.0)}
    t0_sum = 0.0
    t1_sum = 0.0
    p0_exit = 0.0
    p1_exit = 0.0
    steps_used = 0
    for n in range(1, max_steps):
        steps_used = n
        nxt: dict[int, tuple[float, float]] = {}
        for i, (u, v) in live.items():
            t0_sum += u
            t1_sum += v
            for j, u1, v1 in ((i + 1, u * p0, v * p1), (i, u * (1.0 - p0), v * (1.0 - p1))):
                s = j * plus + (n - j) * minus
                if s <= 0.0:
                    continue
                if s >= threshold:
                    p0_exit += u1
                    p1_exit += v1
                else:
                    prev_uv = nxt.get(j, (0.0, 0.0))
                    nxt[j] = (prev_uv[0] + u1, prev_uv[1] + v1)
        live = nxt
        if sum(u + v for u, v in live.values()) < mass_tol:
            break
    if steps_used >= max_steps - 1:
        raise RuntimeError(f"Excursion propagation did not converge within {max_steps} steps")

    # Exact finite-window null false-alarm probability P_0(tau <= window_fa_horizon) via quantized score DP
    # (Within <= 100 steps, exact score is uniquely identified by (n_hi, n_lo) resets or rounded score to 1e-12)
    fa_states: dict[float, float] = {0.0: 1.0}
    p_fa_win = 0.0
    for _ in range(int(window_fa_horizon)):
        nxt_fa: dict[float, float] = {}
        for sc, pr in fa_states.items():
            for inc, step_p in ((plus, p0), (minus, 1.0 - p0)):
                s_new = max(0.0, sc + inc)
                if s_new >= threshold:
                    p_fa_win += pr * step_p
                else:
                    key = round(s_new, 12)
                    nxt_fa[key] = nxt_fa.get(key, 0.0) + pr * step_p
        fa_states = nxt_fa

    return {
        "threshold": float(threshold),
        "arl0_exact": float(t0_sum / p0_exit),
        "delay_change_at_start_exact": float(t1_sum / p1_exit),
        "null_fa_prob_window_exact": float(p_fa_win),
        "window_fa_horizon": int(window_fa_horizon),
        "excursion_steps_converged": int(steps_used),
    }


def calibrate_equal_arl0_cusum_comparison(
    p0: float,
    p1_grid: Sequence[float],
    mismatch_visibility: float = 0.40,
    mismatch_bg_noise: float = 0.02,
    threshold_labeled: float = 4.5,
    bisection_iters: int = 15,
    window_fa_horizon: int = 100,
) -> list[dict[str, float]]:
    """Exact per-drift comparison of labeled vs. mismatch-only CUSUM at BOTH fixed threshold and
    equal uncapped average null run length (`ARL_0`) via one-shot threshold randomization (Review X P04).

    For each drift `p1`, retains `threshold_labeled` on the event-labeled detector, computes its exact
    uncapped `ARL_0`, brackets that exact `ARL_0` between two mismatch thresholds `(h_lo, h_hi)`,
    and mixes `(h_lo, h_hi)` once at initialization with probability `p_low` so both detectors share
    the exact same average null run length `E_0[tau]`. Reports change-at-start expected delay ratios.
    """
    def mm_rate(p: float) -> float:
        return mismatch_bg_noise + (1.0 - mismatch_bg_noise) * mismatch_visibility * p

    p0_mm = mm_rate(p0)
    rows: list[dict[str, float]] = []
    for p1_raw in p1_grid:
        p1 = float(p1_raw)
        p1_mm = mm_rate(p1)
        lab = exact_bernoulli_cusum_excursion_arl(
            p0, p1, threshold_labeled, window_fa_horizon=window_fa_horizon
        )
        mm_fixed = exact_bernoulli_cusum_excursion_arl(
            p0_mm, p1_mm, threshold_labeled, window_fa_horizon=window_fa_horizon
        )
        target_arl0 = float(lab["arl0_exact"])

        lo = 0.5
        while exact_bernoulli_cusum_excursion_arl(p0_mm, p1_mm, lo)["arl0_exact"] > target_arl0 and lo > 1e-3:
            lo *= 0.5
        hi = max(threshold_labeled, 5.0)
        while exact_bernoulli_cusum_excursion_arl(p0_mm, p1_mm, hi)["arl0_exact"] < target_arl0:
            hi *= 1.5
        for _ in range(int(bisection_iters)):
            mid = 0.5 * (lo + hi)
            if exact_bernoulli_cusum_excursion_arl(p0_mm, p1_mm, mid)["arl0_exact"] < target_arl0:
                lo = mid
            else:
                hi = mid

        r_lo = exact_bernoulli_cusum_excursion_arl(p0_mm, p1_mm, lo, window_fa_horizon=window_fa_horizon)
        r_hi = exact_bernoulli_cusum_excursion_arl(p0_mm, p1_mm, hi, window_fa_horizon=window_fa_horizon)
        arl_lo, del_lo = float(r_lo["arl0_exact"]), float(r_lo["delay_change_at_start_exact"])
        arl_hi, del_hi = float(r_hi["arl0_exact"]), float(r_hi["delay_change_at_start_exact"])
        assert arl_lo <= target_arl0 + 1e-6 and target_arl0 <= arl_hi + 1e-6
        p_low = (arl_hi - target_arl0) / (arl_hi - arl_lo) if arl_hi > arl_lo else 1.0
        matched_delay_mm = p_low * del_lo + (1.0 - p_low) * del_hi
        matched_fa_win_mm = p_low * float(r_lo["null_fa_prob_window_exact"]) + (1.0 - p_low) * float(r_hi["null_fa_prob_window_exact"])

        rows.append({
            "p1_labeled": p1,
            "p1_mismatch": p1_mm,
            "labeled_threshold": float(threshold_labeled),
            "labeled_arl0_exact": target_arl0,
            "labeled_delay_change_at_start_exact": float(lab["delay_change_at_start_exact"]),
            "labeled_null_fa_100_exact": float(lab["null_fa_prob_window_exact"]),
            "mismatch_fixed_h_arl0_exact": float(mm_fixed["arl0_exact"]),
            "mismatch_fixed_h_delay_exact": float(mm_fixed["delay_change_at_start_exact"]),
            "mismatch_fixed_h_null_fa_100_exact": float(mm_fixed["null_fa_prob_window_exact"]),
            "fixed_threshold_exact_delay_ratio": float(
                mm_fixed["delay_change_at_start_exact"] / lab["delay_change_at_start_exact"]
            ),
            "mismatch_matched_arl0_h_lo": float(lo),
            "mismatch_matched_arl0_h_hi": float(hi),
            "mismatch_matched_arl0_p_low": float(p_low),
            "mismatch_matched_arl0_delay_change_at_start_exact": float(matched_delay_mm),
            "mismatch_matched_arl0_null_fa_100_exact": float(matched_fa_win_mm),
            "equal_arl0_matched_delay_ratio_change_at_start": float(
                matched_delay_mm / float(lab["delay_change_at_start_exact"])
            ),
        })
    return rows


def simulate_cusum_audit_separation(
    p0: float,
    p1_grid: Sequence[float],
    mismatch_visibility: float = 0.35,
    mismatch_bg_noise: float = 0.03,
    threshold: float = 4.6,
    n_streams: int = 1000,
    horizon: int = 800,
    seed: int = 202604,
) -> dict:
    """Quantify detection-delay separation between event-labeled and mismatch-only CUSUM audits.

    Under an event-labeled audit, upstream failure events `X_t ~ Bern(p)` are directly observed.
    Under a mismatch-only audit, an upstream failure triggers a downstream mismatch with
    visibility `rho = mismatch_visibility`, diluted by background noise `eta = mismatch_bg_noise`:
        `P(Y_t = 1 | p) = eta + (1 - eta) * rho * p`.
    Reports BOTH fixed-threshold Monte Carlo estimates (with explicit censoring rates and reference
    drift) AND exact renewal-excursion equal-`ARL_0` calibrated comparisons across every drift.
    """
    rng = np.random.default_rng(seed)

    def mm_rate(p: float) -> float:
        return mismatch_bg_noise + (1.0 - mismatch_bg_noise) * mismatch_visibility * p

    p0_mm = mm_rate(p0)

    # Null false-alarm calibration check under H0 at representative post-change rate p1_grid[1]
    p1_ref = float(p1_grid[min(1, len(p1_grid) - 1)])
    p1_ref_mm = mm_rate(p1_ref)
    calib_window = 100
    null_fa_labeled_100 = 0
    null_fa_mismatch_100 = 0
    null_censored_labeled = 0
    null_censored_mismatch = 0
    null_rl_labeled = []
    null_rl_mismatch = []
    for _ in range(n_streams):
        x0 = rng.binomial(1, p0, size=horizon)
        vis = rng.binomial(1, mismatch_visibility, size=horizon)
        bg = rng.binomial(1, mismatch_bg_noise, size=horizon)
        y0 = np.maximum(bg, x0 * vis)
        r0_lab = lorden_cusum_detector(x0, p0, p1_ref, threshold)
        r0_mm = lorden_cusum_detector(y0, p0_mm, p1_ref_mm, threshold)
        if not r0_lab["detected"]:
            null_censored_labeled += 1
        if not r0_mm["detected"]:
            null_censored_mismatch += 1
        t_lab = float(r0_lab["alarm_step"]) if r0_lab["detected"] else float(horizon)
        t_mm = float(r0_mm["alarm_step"]) if r0_mm["detected"] else float(horizon)
        null_rl_labeled.append(t_lab)
        null_rl_mismatch.append(t_mm)
        if r0_lab["detected"] and r0_lab["alarm_step"] <= calib_window:
            null_fa_labeled_100 += 1
        if r0_mm["detected"] and r0_mm["alarm_step"] <= calib_window:
            null_fa_mismatch_100 += 1

    sweep = []
    for p1_raw in p1_grid:
        p1 = float(p1_raw)
        p1_mm = mm_rate(p1)
        kl_lab = bernoulli_kl(p1, p0)
        kl_mm = bernoulli_kl(p1_mm, p0_mm)

        delays_lab = []
        delays_mm = []
        censored_lab = 0
        censored_mm = 0
        for _ in range(n_streams):
            x1 = rng.binomial(1, p1, size=horizon)
            vis = rng.binomial(1, mismatch_visibility, size=horizon)
            bg = rng.binomial(1, mismatch_bg_noise, size=horizon)
            y1 = np.maximum(bg, x1 * vis)

            r_lab = lorden_cusum_detector(x1, p0, p1, threshold)
            r_mm = lorden_cusum_detector(y1, p0_mm, p1_mm, threshold)
            if r_lab["detected"]:
                delays_lab.append(float(r_lab["alarm_step"]))
            else:
                censored_lab += 1
                delays_lab.append(float(horizon))
            if r_mm["detected"]:
                delays_mm.append(float(r_mm["alarm_step"]))
            else:
                censored_mm += 1
                delays_mm.append(float(horizon))

        mean_lab = float(np.mean(delays_lab))
        mean_mm = float(np.mean(delays_mm))
        med_lab = float(np.median(delays_lab))
        med_mm = float(np.median(delays_mm))
        sweep.append({
            "p1_labeled": p1,
            "p1_mismatch": p1_mm,
            "kl_labeled": kl_lab,
            "kl_mismatch": kl_mm,
            "theoretical_lorden_ratio": float(kl_lab / kl_mm),
            "lorden_delay_labeled": float(threshold / kl_lab),
            "lorden_delay_mismatch": float(threshold / kl_mm),
            "empirical_mean_delay_labeled": mean_lab,
            "empirical_mean_delay_mismatch": mean_mm,
            "empirical_median_delay_labeled": med_lab,
            "empirical_median_delay_mismatch": med_mm,
            "empirical_delay_ratio": float(mean_mm / mean_lab),
            "censored_labeled": censored_lab,
            "censored_mismatch": censored_mm,
            "censoring_rate_labeled": float(censored_lab / n_streams),
            "censoring_rate_mismatch": float(censored_mm / n_streams),
        })

    # Review X P04: Exact excursion renewal equal-ARL_0 calibrated comparison across every drift
    equal_arl0_table = calibrate_equal_arl0_cusum_comparison(
        p0=p0,
        p1_grid=p1_grid,
        mismatch_visibility=mismatch_visibility,
        mismatch_bg_noise=mismatch_bg_noise,
        threshold_labeled=threshold,
        window_fa_horizon=calib_window,
    )
    for row_mc, row_eq in zip(sweep, equal_arl0_table):
        row_mc["exact_fixed_h_delay_ratio"] = row_eq["fixed_threshold_exact_delay_ratio"]
        row_mc["exact_equal_arl0_delay_ratio_change_at_start"] = row_eq["equal_arl0_matched_delay_ratio_change_at_start"]
        row_mc["exact_labeled_arl0"] = row_eq["labeled_arl0_exact"]
        row_mc["exact_mismatch_fixed_h_arl0"] = row_eq["mismatch_fixed_h_arl0_exact"]
        row_mc["exact_mismatch_matched_h_lo"] = row_eq["mismatch_matched_arl0_h_lo"]
        row_mc["exact_mismatch_matched_h_hi"] = row_eq["mismatch_matched_arl0_h_hi"]

    return {
        "p0_labeled": p0,
        "p0_mismatch": p0_mm,
        "mismatch_visibility": mismatch_visibility,
        "mismatch_bg_noise": mismatch_bg_noise,
        "threshold": threshold,
        "lorden_arl0_theoretical_floor": float(math.exp(threshold)),
        "n_streams": n_streams,
        "horizon": horizon,
        "null_calibration_ref_drift_p1": p1_ref,
        "null_calibration_ref_drift_p1_mismatch": p1_ref_mm,
        "null_calibration_window": calib_window,
        "null_false_alarm_rate_100steps_labeled": null_fa_labeled_100 / n_streams,
        "null_false_alarm_rate_100steps_mismatch": null_fa_mismatch_100 / n_streams,
        "null_censoring_rate_at_horizon_labeled": float(null_censored_labeled / n_streams),
        "null_censoring_rate_at_horizon_mismatch": float(null_censored_mismatch / n_streams),
        "null_censored_mean_arl0_labeled": float(np.mean(null_rl_labeled)),
        "null_censored_mean_arl0_mismatch": float(np.mean(null_rl_mismatch)),
        "equal_arl0_exact_excursion_calibration": equal_arl0_table,
        "calibration_scope_note": (
            "Fixed-threshold MC estimates E_0[min(tau, horizon)] at reference drift p1_ref with "
            "explicit censoring rates; `equal_arl0_exact_excursion_calibration` matches exact uncapped "
            "ARL_0 = E_0[tau] per drift via one-shot threshold randomization and reports change-at-start "
            "delay ratios (distinct from worst-case Lorden delay over arbitrary changepoint times)."
        ),
        "drift_sweep": sweep,
    }


# ===========================================================================
# 5. Phase IV Extensions: Coupled DAG Upkeep, Heavy-Tail Lindy, Multi-Mode
#    Kalman--Sagawa--Ueda Frontier, and TUR Breakdown Geometry
# ===========================================================================

def lindy_freshness(theta: float, freq: float) -> float:
    """Expected binary freshness under heavy-tail Lomax--Lindy (`alpha=1`, `S(s) = theta/(theta+s)`)."""
    if freq <= 0.0:
        return 0.0
    if theta <= 0.0:
        raise ValueError("theta must be strictly positive.")
    tf = theta * freq
    return float(tf * math.log1p(1.0 / tf))


def lindy_freshness_deriv(theta: float, freq: float) -> float:
    """Exact marginal derivative `d/df [lindy_freshness(theta, f)] = theta * (log(1+1/(theta*f)) - 1/(theta*f+1))`."""
    if freq <= 0.0:
        return float("inf")
    if theta <= 0.0:
        raise ValueError("theta must be strictly positive.")
    tf = theta * freq
    return float(theta * (math.log1p(1.0 / tf) - 1.0 / (tf + 1.0)))


def solve_dag_weighted_cgm_fast(
    lambdas: Sequence[float],
    budget: float,
    weights: Sequence[float] | None = None,
    costs: Sequence[float] | None = None,
) -> dict:
    """Vectorized exact convex KKT solver for DAG-weighted Cho--Garcia-Molina (1999) upkeep.

    Uses the exact Lambert-W inverse of `1 - (1 + x) exp(-x) = r`:
        `x = -W_{-1}(-(1 - r) / e) - 1`, `f_i = lambda_i / x`.
    Handles large repositories (`N >= 6,000` files) in milliseconds to machine precision.
    """
    lams = np.asarray(lambdas, dtype=float)
    n = lams.size
    ws = np.ones(n, dtype=float) if weights is None else np.asarray(weights, dtype=float)
    cs = np.ones(n, dtype=float) if costs is None else np.asarray(costs, dtype=float)
    if budget <= 0.0:
        return {
            "mu": float("inf"),
            "frequencies": np.zeros(n, dtype=float).tolist(),
            "total_weighted_stale": float(np.sum(ws)),
            "abandoned_count": int(n),
        }

    # Marginal value at f -> 0+ is w_i / (a_i * lam_i)
    valid = lams > 0.0
    m0 = np.zeros(n, dtype=float)
    m0[valid] = ws[valid] / (cs[valid] * lams[valid])
    mu_hi = float(np.max(m0))
    inv_e = math.exp(-1.0)

    def alloc_vec(mu: float) -> np.ndarray:
        freqs = np.zeros(n, dtype=float)
        active = valid & (m0 > mu)
        if not np.any(active):
            return freqs
        # Compute 1 - r = (m0 - mu) / m0 directly to avoid catastrophic cancellation near r -> 1-.
        one_minus_r = np.maximum(1e-300, (m0[active] - mu) / m0[active])
        arg = -one_minus_r * inv_e
        w_branch = lambertw(arg, k=-1).real
        x = np.maximum(1e-12, -w_branch - 1.0)
        freqs[active] = lams[active] / x
        return freqs

    # Bracket mu_lo small enough that sum(c * f) > budget
    mu_lo = mu_hi * 1e-6
    while float(np.dot(cs, alloc_vec(mu_lo))) < budget and mu_lo > 1e-300:
        mu_lo *= 0.1

    mu_star = float(
        brentq(lambda m: float(np.dot(cs, alloc_vec(m))) - budget, mu_lo, mu_hi, xtol=1e-30, rtol=1e-13)
    )
    freqs = alloc_vec(mu_star)
    stale = np.ones(n, dtype=float)
    pos = freqs > 0.0
    x_pos = np.zeros(n, dtype=float)
    x_pos[pos] = lams[pos] / freqs[pos]
    fresh_pos = np.where(
        x_pos[pos] > 1e-7,
        (1.0 - np.exp(-x_pos[pos])) / x_pos[pos],
        1.0 - 0.5 * x_pos[pos] + (x_pos[pos] ** 2) / 6.0,
    )
    stale[pos] = 1.0 - fresh_pos
    stale[~valid] = 0.0
    budget_spent = float(np.dot(cs, freqs))
    return {
        "mu": mu_star,
        "frequencies": freqs.tolist(),
        "total_weighted_stale": float(np.dot(ws, stale)),
        "abandoned_count": int(np.sum(freqs == 0.0)),
        "budget_spent": budget_spent,
        "budget_residual": float(budget - budget_spent),
    }


def solve_lindy_upkeep(
    lambdas: Sequence[float],
    budget: float,
    weights: Sequence[float] | None = None,
    costs: Sequence[float] | None = None,
) -> dict:
    """Vectorized exact convex KKT solver for Heavy-Tail Lomax--Lindy (`alpha = 1`) upkeep.

    Sets scale `theta_i = 1 / lambda_i` (matching initial hazard `h(0) = 1 / theta_i = lambda_i`)
    and maximizes `sum_i w_i * theta_i * f_i * log(1 + 1 / (theta_i * f_i))` subject to
    `sum_i a_i * f_i <= budget`. Because marginal derivative diverges logarithmically as `f_i -> 0+`,
    zero nodes are ever abandoned under any `budget > 0`.
    """
    lams = np.asarray(lambdas, dtype=float)
    n = lams.size
    ws = np.ones(n, dtype=float) if weights is None else np.asarray(weights, dtype=float)
    cs = np.ones(n, dtype=float) if costs is None else np.asarray(costs, dtype=float)
    thetas = 1.0 / np.maximum(lams, 1e-12)

    def alloc_vec(mu: float) -> np.ndarray:
        y = (mu * cs) / (ws * thetas)
        # Solve log(1+u) - u/(1+u) = y => z = 1+u = -1 / W_0(-exp(-(y+1)))
        # For large y (> 40), exp(-(y+1)) underflows cleanly to asymptotic u ~ exp(y + 1) - 1
        u = np.empty(n, dtype=float)
        large = y > 30.0
        small = ~large
        if np.any(small):
            arg = -np.exp(-(y[small] + 1.0))
            w0 = lambertw(arg, k=0).real
            z = -1.0 / np.minimum(w0, -1e-300)
            u[small] = np.maximum(1e-12, z - 1.0)
        if np.any(large):
            u[large] = np.exp(np.minimum(y[large] + 1.0, 500.0)) - 1.0
        return 1.0 / (thetas * u)

    # Bracket mu_lo and mu_hi
    mu_lo = 1e-6
    while float(np.dot(cs, alloc_vec(mu_lo))) < budget and mu_lo > 1e-30:
        mu_lo *= 0.1
    mu_hi = 1.0
    while float(np.dot(cs, alloc_vec(mu_hi))) > budget and mu_hi < 1e30:
        mu_hi *= 10.0

    mu_star = float(
        brentq(lambda m: float(np.dot(cs, alloc_vec(m))) - budget, mu_lo, mu_hi, xtol=1e-14)
    )
    freqs = alloc_vec(mu_star)
    tf = thetas * freqs
    lindy_stale = 1.0 - tf * np.log1p(1.0 / np.maximum(tf, 1e-300))
    return {
        "mu": mu_star,
        "frequencies": freqs.tolist(),
        "total_weighted_lindy_stale": float(np.dot(ws, lindy_stale)),
        "abandoned_count": int(np.sum(freqs <= 1e-15)),
    }


def compute_dag_downstream_cones(
    n_nodes: int,
    edges_u_to_v: Sequence[tuple[int, int]],
) -> dict:
    """Compute exact topological order and transitive downstream cone sizes `|Down(u)|` on a DAG.

    Edge `(u, v)` means module `v` directly imports/depends on upstream module `u`.
    """
    adj_down: list[list[int]] = [[] for _ in range(n_nodes)]
    in_deg = [0] * n_nodes
    for u, v in edges_u_to_v:
        if u != v:
            adj_down[u].append(v)
            in_deg[v] += 1

    queue = deque(i for i in range(n_nodes) if in_deg[i] == 0)
    topo: list[int] = []
    ind = in_deg[:]
    while queue:
        u = queue.popleft()
        topo.append(u)
        for v in adj_down[u]:
            ind[v] -= 1
            if ind[v] == 0:
                queue.append(v)

    is_dag = len(topo) == n_nodes
    if not is_dag:
        return {"is_dag": False, "topo_count": len(topo), "n_nodes": n_nodes}

    reach = [0] * n_nodes
    for u in reversed(topo):
        mask = 0
        for v in adj_down[u]:
            mask |= (1 << v) | reach[v]
        reach[u] = mask

    cone_sizes = [m.bit_count() for m in reach]
    weights = [1 + c for c in cone_sizes]
    parents: list[list[int]] = [[] for _ in range(n_nodes)]
    for u, v in edges_u_to_v:
        if u != v:
            parents[v].append(u)
    return {
        "is_dag": True,
        "n_nodes": n_nodes,
        "n_edges": len(edges_u_to_v),
        "topo_order": topo,
        "parents": parents,
        "cone_sizes": cone_sizes,
        "weights": weights,
    }


def replay_dag_true_nonoverlapping_exposure(
    file_events: Sequence[Sequence[float]],
    frequencies: Sequence[float] | np.ndarray,
    weights: Sequence[float] | np.ndarray,
    topo_order: Sequence[int],
    parents: Sequence[Sequence[int]],
    window_months: float,
    window_days: float,
    *,
    n_grid: int = 400,
    n_phases: int = 8,
    seed: int = 20260405,
    method: str = "exact_event_time",
    phases: np.ndarray | None = None,
) -> dict[str, Any]:
    """Compute exact non-overlapping exposed file-days on a dependency DAG (Phase VI / Review IX P04).

    By default (`method="exact_event_time"`), performs exact continuous-time piecewise-constant
    event-sweep integration across every edit and audit timestamp in `(0, window_months]`,
    eliminating midpoint quadrature error completely (recovering exact `0.003` file-days on a
    late event at `t = 0.999`). Also tracks the per-phase jump total variation `sum_t |Delta C(t)|`
    and the implied midpoint-quadrature error bound `(h / 2) * sum_t |Delta C(t)|` at spacing
    `h = window_days / n_grid`, plus per-phase replication outputs for paired-phase uncertainty.

    Pass `method="midpoint_grid"` to reproduce the legacy `n_grid`-midpoint quadrature diagnostic.
    """
    freqs = np.asarray(frequencies, dtype=float)
    ws = np.asarray(weights, dtype=float)
    n = len(file_events)
    if freqs.size != n or ws.size != n:
        raise ValueError("file_events, frequencies, and weights must have equal length")

    max_possible_file_days = float(n * window_days)
    W = float(window_months)
    days_per_month = float(window_days / W) if W > 0.0 else 0.0

    if phases is not None:
        ph_mat = np.asarray(phases, dtype=float)
        if ph_mat.ndim != 2 or ph_mat.shape[1] != n:
            raise ValueError(f"phases must have shape (n_phases, {n}), got {ph_mat.shape}")
        n_ph = int(ph_mat.shape[0])
    else:
        rng = np.random.default_rng(seed)
        n_ph = int(n_phases)
        ph_mat = rng.uniform(0.0, 1.0, size=(n_ph, n))

    if method == "midpoint_grid":
        tg = (np.arange(n_grid, dtype=float) + 0.5) * (W / float(n_grid))
        ev_arrays = [np.asarray(ev, dtype=float) if len(ev) > 0 else None for ev in file_events]
        ev_last_before_tg: list[np.ndarray | None] = []
        ev_any_before_tg: list[np.ndarray | None] = []
        for arr in ev_arrays:
            if arr is None:
                ev_last_before_tg.append(None)
                ev_any_before_tg.append(None)
            else:
                k = np.searchsorted(arr, tg, side="right")
                ev_any_before_tg.append(k > 0)
                ev_last_before_tg.append(np.where(k > 0, arr[np.maximum(k - 1, 0)], -1.0))

        per_phase_exp: list[float] = []
        uw_acc = 0.0
        add_acc = 0.0
        for p_idx in range(n_ph):
            ph = ph_mat[p_idx]
            st = np.zeros((n, n_grid), dtype=bool)
            for i in range(n):
                last_ev = ev_last_before_tg[i]
                if last_ev is None:
                    continue
                f_val = float(freqs[i])
                if f_val <= 1e-12:
                    st[i] = ev_any_before_tg[i]
                else:
                    per = 1.0 / f_val
                    a = ph[i] * per
                    la = a + np.floor((tg - a) / per) * per
                    la = np.where(tg < a, 0.0, la)
                    st[i] = last_ev > np.maximum(la, 0.0)
            ex = st.copy()
            for v in topo_order:
                for u in parents[v]:
                    ex[v] |= ex[u]
            st_mean = st.mean(axis=1)
            uw_acc += float(st_mean.sum() * window_days)
            add_acc += float(np.dot(ws, st_mean) * window_days)
            per_phase_exp.append(float(ex.mean() * max_possible_file_days))

        exp_arr = np.asarray(per_phase_exp, dtype=float)
        exp_days = float(np.mean(exp_arr))
        exp_sem = float(np.std(exp_arr, ddof=1) / math.sqrt(n_ph)) if n_ph > 1 else 0.0
        uw_days = uw_acc / float(n_ph)
        add_days = add_acc / float(n_ph)
        exp_share = exp_days / max_possible_file_days if max_possible_file_days > 0.0 else 0.0
        overcount = add_days / max(exp_days, 1e-12)
        return {
            "integration_method": "midpoint_grid",
            "n_grid": int(n_grid),
            "n_phases": n_ph,
            "max_possible_file_days": max_possible_file_days,
            "true_nonoverlapping_exposed_file_days": exp_days,
            "true_nonoverlapping_exposed_file_days_sem": exp_sem,
            "per_phase_exposed_file_days": per_phase_exp,
            "true_nonoverlapping_exposed_share": exp_share,
            "unweighted_stale_file_days_grid": uw_days,
            "additive_ancestor_pair_days_upper_bound_grid": add_days,
            "envelope_overcount_factor": overcount,
        }

    if method != "exact_event_time":
        raise ValueError(f"Unknown integration method: {method!r}")

    # Exact piecewise-constant continuous-time event-sweep integration over (0, W]
    children: list[list[int]] = [[] for _ in range(n)]
    for v in range(n):
        for u in parents[v]:
            children[u].append(v)

    reach_bits = [1 << i for i in range(n)]
    for u in reversed(topo_order):
        m = 1 << u
        for v in children[u]:
            m |= reach_bits[v]
        reach_bits[u] = m

    n_bytes = (n + 7) // 8
    cone_indices: list[np.ndarray | None] = [None] * n
    sorted_events: list[list[float]] = []
    for i in range(n):
        ev_raw = file_events[i]
        if len(ev_raw) > 0:
            ev_s = sorted(float(x) for x in ev_raw)
            sorted_events.append(ev_s)
            raw_b = np.frombuffer(reach_bits[i].to_bytes(n_bytes, "little"), dtype=np.uint8)
            cone_indices[i] = np.flatnonzero(np.unpackbits(raw_b, bitorder="little")[:n]).astype(np.int32)
        else:
            sorted_events.append([])

    per_phase_exp_exact: list[float] = []
    per_phase_uw_exact: list[float] = []
    per_phase_add_exact: list[float] = []
    per_phase_jump_tv: list[int] = []
    per_phase_mid_bound: list[float] = []
    h_days = float(window_days / float(n_grid)) if n_grid > 0 else 0.0

    for p_idx in range(n_ph):
        ph = ph_mat[p_idx]
        # Collect exact stale [start, end) flip events (timestamp, delta, file_idx)
        flips: list[tuple[float, int, int]] = []
        uw_months_p = 0.0
        add_months_p = 0.0

        for i in range(n):
            ev_s = sorted_events[i]
            if not ev_s:
                continue
            f_val = float(freqs[i])
            if f_val <= 1e-12:
                e0 = ev_s[0]
                if e0 < W:
                    st_t = max(0.0, e0)
                    dur = W - st_t
                    if dur > 0.0:
                        flips.append((st_t, 1, i))
                        flips.append((W, -1, i))
                        uw_months_p += dur
                        add_months_p += float(ws[i]) * dur
            else:
                per = 1.0 / f_val
                a0 = float(ph[i]) * per
                cur_start: float | None = None
                cur_end = -1.0
                for e in ev_s:
                    if e >= W:
                        break
                    ec = max(0.0, e)
                    if cur_start is not None and ec < cur_end:
                        continue
                    k_clr = max(0, math.ceil((ec - a0) / per))
                    t_clr = min(W, a0 + k_clr * per)
                    if t_clr > ec:
                        if cur_start is not None and ec == cur_end:
                            cur_end = t_clr
                        else:
                            if cur_start is not None:
                                dur = cur_end - cur_start
                                flips.append((cur_start, 1, i))
                                flips.append((cur_end, -1, i))
                                uw_months_p += dur
                                add_months_p += float(ws[i]) * dur
                            cur_start = ec
                            cur_end = t_clr
                if cur_start is not None:
                    dur = cur_end - cur_start
                    flips.append((cur_start, 1, i))
                    flips.append((cur_end, -1, i))
                    uw_months_p += dur
                    add_months_p += float(ws[i]) * dur

        flips.sort(key=lambda item: item[0])
        anc_cnt = np.zeros(n, dtype=np.int32)
        exposed_count = 0
        prev_t = 0.0
        exp_months_p = 0.0
        jump_tv = 0
        m_flips = len(flips)
        idx_f = 0
        while idx_f < m_flips:
            t_cur = flips[idx_f][0]
            if t_cur > prev_t and exposed_count > 0:
                exp_months_p += float(exposed_count) * (t_cur - prev_t)
            c_before = exposed_count
            while idx_f < m_flips and flips[idx_f][0] == t_cur:
                _, delta, u = flips[idx_f]
                c_idx = cone_indices[u]
                if delta > 0:
                    exposed_count += int(np.count_nonzero(anc_cnt[c_idx] == 0))
                    anc_cnt[c_idx] += 1
                else:
                    anc_cnt[c_idx] -= 1
                    exposed_count -= int(np.count_nonzero(anc_cnt[c_idx] == 0))
                idx_f += 1
            jump_tv += abs(exposed_count - c_before)
            prev_t = t_cur

        if W > prev_t and exposed_count > 0:
            exp_months_p += float(exposed_count) * (W - prev_t)

        per_phase_exp_exact.append(float(exp_months_p * days_per_month))
        per_phase_uw_exact.append(float(uw_months_p * days_per_month))
        per_phase_add_exact.append(float(add_months_p * days_per_month))
        per_phase_jump_tv.append(int(jump_tv))
        per_phase_mid_bound.append(float(0.5 * h_days * float(jump_tv)))

    exp_arr = np.asarray(per_phase_exp_exact, dtype=float)
    exp_days = float(np.mean(exp_arr))
    exp_sem = float(np.std(exp_arr, ddof=1) / math.sqrt(n_ph)) if n_ph > 1 else 0.0
    uw_days = float(np.mean(per_phase_uw_exact))
    add_days = float(np.mean(per_phase_add_exact))
    exp_share = exp_days / max_possible_file_days if max_possible_file_days > 0.0 else 0.0
    overcount = add_days / max(exp_days, 1e-12)
    return {
        "integration_method": "exact_event_time",
        "n_grid_diagnostic_ref": int(n_grid),
        "n_phases": n_ph,
        "max_possible_file_days": max_possible_file_days,
        "true_nonoverlapping_exposed_file_days": exp_days,
        "true_nonoverlapping_exposed_file_days_sem": exp_sem,
        "per_phase_exposed_file_days": per_phase_exp_exact,
        "true_nonoverlapping_exposed_share": exp_share,
        "unweighted_stale_file_days_grid": uw_days,
        "additive_ancestor_pair_days_upper_bound_grid": add_days,
        "envelope_overcount_factor": overcount,
        "per_phase_exposure_jump_tv": per_phase_jump_tv,
        "midpoint_quadrature_error_bound_per_phase_file_days": per_phase_mid_bound,
        "midpoint_quadrature_mean_error_bound_file_days": float(np.mean(per_phase_mid_bound)),
    }


def multimode_kalman_sagawa_audit(
    q_vec: Sequence[float],
    r_obs_vec: Sequence[float],
    T_vec: Sequence[float],
    kT: float = 1.0,
    reset_overhead_vec: Sequence[float] | None = None,
) -> dict:
    """Exact N-mode Kalman--Sagawa--Ueda audit checking trace and Cauchy--Schwarz frontiers."""
    q = np.asarray(q_vec, dtype=float)
    r = np.asarray(r_obs_vec, dtype=float)
    T = np.asarray(T_vec, dtype=float)
    n = q.size
    if not (r.size == n and T.size == n) or np.any(q <= 0.0) or np.any(r <= 0.0) or np.any(T <= 0.0):
        raise ValueError("q_vec, r_obs_vec, and T_vec must have matching lengths and strictly positive entries.")
    over = np.zeros(n, dtype=float) if reset_overhead_vec is None else np.asarray(reset_overhead_vec, dtype=float)
    if over.size != n or np.any(over < 0.0):
        raise ValueError("reset_overhead_vec must be non-negative with matching length.")

    disc = np.sqrt((q * T) ** 2 + 4.0 * q * T * r)
    p_minus = 0.5 * (q * T + disc)
    p_plus = p_minus - q * T
    v_bar = 0.5 * (p_plus + p_minus)
    i_step = 0.5 * np.log(p_minus / p_plus)
    i_dot = i_step / T
    w_tot = kT * i_step + over
    p_mode = w_tot / T

    i_dot_net = float(np.sum(i_dot))
    trace_rhs = float(0.5 * np.sum(q / v_bar))
    additive_lhs = float(np.sum(p_mode * v_bar))
    additive_rhs = float(0.5 * kT * np.sum(q))
    p_tot = float(np.sum(p_mode))
    v_tot = float(np.sum(v_bar))
    cs_rhs = float(0.5 * kT * (np.sum(np.sqrt(q)) ** 2))

    return {
        "n_modes": int(n),
        "I_dot_net": i_dot_net,
        "trace_bound_rhs": trace_rhs,
        "trace_ratio": float(i_dot_net / trace_rhs),
        "additive_pv_sum": additive_lhs,
        "additive_bound_rhs": additive_rhs,
        "additive_ratio": float(additive_lhs / additive_rhs),
        "P_total": p_tot,
        "V_total": v_tot,
        "CS_product": float(p_tot * v_tot),
        "CS_bound_rhs": cs_rhs,
        "CS_ratio": float((p_tot * v_tot) / cs_rhs),
        "all_bounds_satisfied": bool(
            i_dot_net >= trace_rhs * (1.0 - 1e-12)
            and additive_lhs >= additive_rhs * (1.0 - 1e-12)
            and p_tot * v_tot >= cs_rhs * (1.0 - 1e-12)
        ),
    }


def coarse_grained_ring_tur_audit(
    k_f: float,
    k_b: float,
    n_macro: int = 3,
    hidden_depth: int = 2,
) -> dict:
    """Exact microscopic vs. coarse-grained apparent TUR on an `(n_macro * hidden_depth)`-state ring.

    Lumps `hidden_depth` consecutive microstates into each of `n_macro` observed macrostates.
    Computes exact `Q_TUR_true = sigma_true * v / j^2 >= 2` via Drazin/group inverse AND exact
    apparent macro-transition entropy production `sigma_app = sigma_true / hidden_depth` yielding
    `Q_TUR_apparent = sigma_app * v / j^2`, which drops strictly below `2.0` in the coarse-grained
    violation regime.
    """
    if k_f <= 0.0 or k_b <= 0.0 or n_macro < 2 or hidden_depth < 1:
        raise ValueError("Invalid ring parameters.")
    M = n_macro * hidden_depth
    W = np.zeros((M, M), dtype=float)
    d_cycle = np.zeros((M, M), dtype=float)
    for i in range(M):
        nxt = (i + 1) % M
        W[i, nxt] = k_f
        W[nxt, i] = k_b
        # Count +1 on every observed macro-boundary crossing (end of block -> start of next block)
        if (i + 1) % hidden_depth == 0:
            d_cycle[i, nxt] = 1.0 / n_macro
            d_cycle[nxt, i] = -1.0 / n_macro
    np.fill_diagonal(W, -np.sum(W, axis=1))

    audit = bipartite_markov_tur_audit(W, observable=d_cycle)
    pi = np.asarray(audit["pi"], dtype=float)
    # Observed macro-boundary forward/backward stationary fluxes across the n_macro boundaries
    sigma_app = 0.0
    for b in range(n_macro):
        u = (b + 1) * hidden_depth - 1
        v = (u + 1) % M
        jf = pi[u] * W[u, v]
        jb = pi[v] * W[v, u]
        sigma_app += (jf - jb) * math.log(jf / jb)

    j_val = audit["j_mean"]
    v_val = audit["v_exact"]
    q_true = audit["Q_TUR"]
    q_app = float(sigma_app * v_val / (j_val * j_val)) if abs(j_val) > 1e-15 else None
    return {
        "M_microstates": M,
        "n_macro": n_macro,
        "hidden_depth": hidden_depth,
        "affinity_step": math.log(k_f / k_b),
        "sigma_true": audit["sigma"],
        "sigma_apparent": float(sigma_app),
        "sigma_ratio": float(sigma_app / audit["sigma"]) if audit["sigma"] > 0 else 1.0,
        "j_mean": j_val,
        "v_exact": v_val,
        "Q_TUR_true": q_true,
        "Q_TUR_apparent": q_app,
        "true_tur_holds": audit["tur_satisfied"],
        "apparent_tur_violated": bool(q_app is not None and q_app < 2.0 - 1e-12),
    }


def verify_unmarked_two_block_reversal_and_waiting_time(
    k_f: float = 2.0,
    k_b: float = 1.0,
    block_sizes: Sequence[int] = (2, 3, 4, 8),
) -> dict[str, Any]:
    """Verify exact path-level time-reversal invariance of the unmarked two-block homogeneous ring
    and separate its short-time holding-time density from an Erlang(m) law (Review IX P04).

    On a `2m`-state ring with blocks `A = {0..m-1}` and `B = {m..2m-1}`:
      1. Uniform stationarity implies the time-reversed generator is `Q_rev = Q^T`.
      2. The block-internal reflection `perm(i) = (m - 1 - i) mod 2m` preserves both block labels
         (`i // m == perm(i) // m`) and satisfies `Q[perm, perm] == Q^T` identically, proving that
         even the full unmarked two-label path law with timestamps and waiting times is strictly
         time-reversal invariant (`KL = 0`, zero pathwise irreversibility).
      3. Immediately after a forward entry into block `B` (at state `m`), a reverse exit across the
         entry interface (`m -> m-1`) occurs in time `h` with probability `k_b * h + O(h^2)`, so the
         holding-time density satisfies `f(0+) = k_b > 0`, refuting an Erlang(`m >= 2`) waiting-time
         interpretation (whose density at `0+` vanishes). Apparent entropy production for marked
         interfaces follows directly from stationary boundary fluxes `(k_f - k_b) log(k_f / k_b) / m`.
    """
    from scipy.linalg import expm

    rows: list[dict[str, Any]] = []
    all_conjugate = True
    for m in block_sizes:
        n = 2 * int(m)
        Q = np.zeros((n, n), dtype=float)
        for i in range(n):
            Q[i, (i + 1) % n] = k_f
            Q[i, (i - 1) % n] = k_b
            Q[i, i] = -(k_f + k_b)

        perm = [(int(m) - 1 - i) % n for i in range(n)]
        labels_preserved = all((i // int(m)) == (perm[i] // int(m)) for i in range(n))
        gen_conjugate = bool(np.allclose(Q[np.ix_(perm, perm)], Q.T, atol=1e-14))
        if not (labels_preserved and gen_conjugate):
            all_conjugate = False

        # Short-time holding-time density in block B after forward entry at microstate m:
        # Sub-generator Q_BB on block B = {m..2m-1}; exit density f_B(t) = -e_0^T Q_BB exp(t Q_BB) 1
        # At t -> 0+: f_B(0+) = exit rate from state m = k_b (for m >= 2; k_f + k_b for m == 1).
        Q_bb = Q[int(m) :, int(m) :]
        e0 = np.zeros(int(m), dtype=float)
        e0[0] = 1.0
        ones_b = np.ones(int(m), dtype=float)
        f_at_zero = float(-(e0 @ Q_bb @ ones_b))
        h_small = 1e-4
        p_exit_h = float(1.0 - (e0 @ expm(h_small * Q_bb) @ ones_b))
        # Reverse-exit component in [0, h] across (m -> m-1) has exact leading slope k_b
        erlang_density_at_zero = 0.0 if int(m) >= 2 else float(k_f)

        # Unmarked vs marked stationary boundary fluxes
        j_ab_unmarked = (k_f + k_b) / float(n)
        j_ba_unmarked = (k_b + k_f) / float(n)
        sigma_unmarked = 0.0
        sigma_marked = (k_f - k_b) * math.log(k_f / k_b) / float(m)

        rows.append({
            "block_size_m": int(m),
            "ring_states_2m": n,
            "reflection_preserves_labels": labels_preserved,
            "generator_conjugacy_Q_perm_eq_QT": gen_conjugate,
            "unmarked_path_law_reversible": bool(labels_preserved and gen_conjugate),
            "unmarked_flux_AB": j_ab_unmarked,
            "unmarked_flux_BA": j_ba_unmarked,
            "unmarked_apparent_sigma": sigma_unmarked,
            "marked_interface_apparent_sigma": float(sigma_marked),
            "forward_entry_holding_density_at_0plus": f_at_zero,
            "expected_reverse_exit_slope_kb": float(k_b),
            "short_time_exit_prob_h_1e4": p_exit_h,
            "short_time_slope_p_exit_over_h": float(p_exit_h / h_small),
            "erlang_m_density_at_0plus": erlang_density_at_zero,
            "refutes_erlang_m_ge_2_waiting_time": bool(int(m) >= 2 and abs(f_at_zero - k_b) < 1e-12 and f_at_zero > 0.0),
        })

    return {
        "k_f": float(k_f),
        "k_b": float(k_b),
        "block_sizes_tested": [int(m) for m in block_sizes],
        "all_block_sizes_unmarked_path_reversible": bool(all_conjugate),
        "all_block_sizes_refute_erlang_interpretation": all(
            r["refutes_erlang_m_ge_2_waiting_time"] for r in rows if r["block_size_m"] >= 2
        ),
        "by_block_size": rows,
    }


def nonbipartite_simultaneous_tur_map_point(
    drive: float,
    mix_u: float,
    y_speed: float = 10.0,
) -> dict:
    """Exact 4-state (`2x2`) monotonic bipartite-to-non-bipartite transition (`mix_u in [0, 1]`).

    Homotopy from a strictly bipartite 4-state perimeter ring (`mix_u = 0`, zero simultaneous edges,
    `Q_TUR_bipartite_proxy == Q_TUR_true >= 2`) to a non-bipartite diagonal-coupled cycle (`mix_u = 1`)
    with fast bipartite `Y`-edges (`rate = y_speed`):
      - Bipartite `X`-edges `(0,0)<->(1,0)` and `(1,1)<->(0,1)`: rate `1 - mix_u`, bias `drive / 2`.
      - Simultaneous diagonal edges `(0,0)<->(1,1)` and `(1,0)<->(0,1)`: rate `mix_u`, bias `drive / 2`.
      - Fast bipartite `Y`-edges `(1,0)<->(1,1)` and `(0,1)<->(0,0)`: rate `y_speed`, symmetric (`bias = 0`).
    As `mix_u` sweeps `0 -> 1`, `sigma_sim / sigma_tot` rises monotonically from `0` to `~ y_speed/(1+y_speed)`
    (~0.91 at `y_speed=10`), driving `Q_TUR_bip = (sigma_X + sigma_Y) * v / j^2` smoothly below `2.0`
    while exact microscopic `Q_TUR_true >= 2.0` holds everywhere.
    """
    if not (0.0 <= mix_u <= 1.0) or drive <= 0.0 or y_speed <= 0.0:
        raise ValueError("drive > 0, y_speed > 0, and mix_u in [0, 1] required.")
    # State index: 0=(0,0), 1=(0,1), 2=(1,0), 3=(1,1)
    W = np.zeros((4, 4), dtype=float)
    a_half = 0.5 * drive

    # Fast bipartite Y-edges: (1,0)<->(1,1) [2<->3] and (0,1)<->(0,0) [1<->0]
    for u, v in ((2, 3), (1, 0)):
        W[u, v] = y_speed
        W[v, u] = y_speed

    # Bipartite X-edges: (0,0)->(1,0) [0->2] and (1,1)->(0,1) [3->1]
    if mix_u < 1.0:
        r_x = 1.0 - mix_u
        for u, v in ((0, 2), (3, 1)):
            W[u, v] = r_x * math.exp(0.5 * a_half)
            W[v, u] = r_x * math.exp(-0.5 * a_half)

    # Non-bipartite simultaneous diagonal edges: (0,0)->(1,1) [0->3] and (1,0)->(0,1) [2->1]
    if mix_u > 0.0:
        r_s = mix_u
        for u, v in ((0, 3), (2, 1)):
            W[u, v] = r_s * math.exp(0.5 * a_half)
            W[v, u] = r_s * math.exp(-0.5 * a_half)

    np.fill_diagonal(W, -np.sum(W, axis=1))

    # Full affinity current (exact optimal linear-response TUR observable)
    audit = bipartite_markov_tur_audit(W, observable=None, bipartite_shape=(2, 2))
    ba = audit["bipartite_audit"]
    sigma_bip = ba["sigma_X"] + ba["sigma_Y"]
    j_val = audit["j_mean"]
    v_val = audit["v_exact"]
    q_bip = float(sigma_bip * v_val / (j_val * j_val)) if abs(j_val) > 1e-15 else None
    return {
        "drive": drive,
        "mix_u": mix_u,
        "sigma_total": audit["sigma"],
        "sigma_bipartite_XY": float(sigma_bip),
        "sigma_simultaneous": ba["sigma_simultaneous"],
        "sim_dissipation_fraction": float(ba["sigma_simultaneous"] / audit["sigma"]),
        "j_mean": j_val,
        "v_exact": v_val,
        "Q_TUR_true": audit["Q_TUR"],
        "Q_TUR_bipartite_proxy": q_bip,
        "true_tur_holds": audit["tur_satisfied"],
        "bipartite_proxy_violated": bool(q_bip is not None and q_bip < 2.0 - 1e-12),
    }


def discrete_time_bernoulli_tur(p: float) -> dict:
    """Exact discrete-time Bernoulli step TUR ratio `Q_TUR_DT = sigma * v / j^2` and Proesmans bound."""
    if not (0.5 < p < 1.0):
        raise ValueError("p must lie strictly in (0.5, 1.0).")
    j = 2.0 * p - 1.0
    v = 4.0 * p * (1.0 - p)
    sigma = j * math.log(p / (1.0 - p))
    q_dt = sigma * v / (j * j)
    q_exp_bound = (math.exp(sigma) - 1.0) * v / (j * j)
    return {
        "p": p,
        "j": j,
        "v": v,
        "sigma": sigma,
        "Q_TUR_DT": q_dt,
        "violates_ct_tur_2": bool(q_dt < 2.0),
        "Q_DT_proesmans_exp_ratio": q_exp_bound,
    }
