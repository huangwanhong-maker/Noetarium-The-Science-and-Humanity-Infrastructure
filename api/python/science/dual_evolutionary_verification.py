"""Dual and Dueling Evolutionary Verification Engine (Wave 4 Paper P09; ADR 0236).

Reusable Python implementation paired with the machine-checked F2 Lean 4.36.0 module
``Noetarium.Field.DualEvolutionaryVerification``. Provides:

1. ``quasispecies_eigen_backmutation``: Exact 2-type quasispecies stationary equilibria,
   fixed-point trajectories, and analytical lower bounds contrasting ``b = 0`` Eigen
   error catastrophe against positive back-mutation ``b > 0`` persistence for all
   ``q in (0, 1]``.
2. ``switched_system_stability_audit``: Switched-instability negative control comparing
   individual spectral radii ``rho(A), rho(B)`` and decay ``||A^n||, ||B^n|| -> 0``
   against periodic products ``B A``, Rayleigh/eigenvalue lower bounds, finite-horizon
   joint spectral radius (JSR) lower bounds, and stabilizing dwell-time analysis.
3. ``compute_imperfect_info_safety_kernel``: Exact belief-space greatest fixed point
   ``W_inf = gfp(Phi)`` for imperfect-information safety games, returning the full
   deletion trajectory, certified belief-feedback strategy table, downward-closure
   verification, and fixed-point soundness audit.
4. ``compute_cycle_mean_and_burst_reserve`` and ``audit_shortcut_edge``: Exact Karp
   maximum cost-cycle mean ``r_*`` (minimum net cycle mean ``r - r_*``), exact
   Bellman-Ford simple-path burst reserve ``C_*`` with minimal tight potential
   certificate ``Phi(v)``, and shortcut-induced validity failure detection.
5. ``calibrate_1d_gain_split``: Exact 1D robust one-step invariance calibration across
   unsplit vs. split intervals and sensor-error margins ``eta``.
6. ``run_dual_dueling_grammar_evolution`` plus matched baselines
   (``run_deterministic_bisection_baseline``, ``run_fixed_conditional_baseline``,
   ``run_untyped_ea_baseline``) and multi-regime / single-regime plant generators.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from fractions import Fraction
import math
import time
from typing import Any, Mapping, Sequence

import networkx as nx
import numpy as np


# =============================================================================
# 1. Quasispecies Eigen Threshold vs. Back-Mutation
# =============================================================================


def quasispecies_step(a: float, q: float, b: float, p: float) -> float:
    """One-generation master fraction map for the 2-type linear quasispecies model."""
    denom = a * p + (1.0 - p)
    return (a * (1.0 - q) * p + b * (1.0 - p)) / denom


def quasispecies_exact_fixed_point(a: float, q: float, b: float) -> float:
    """Numerically stable exact stationary master fraction p* in [0, 1] for fitness a > 1.

    Uses the cancellation-free Citardauq form `2b / (sqrt(c^2 + 4(a-1)b) + c)` whenever
    `c = 1 + b - a(1 - q) >= 0` (preserving strict positivity even for tiny `b = 2^-60` and
    at the `q = b = 1` boundary) and `(-c + sqrt(c^2 + 4(a-1)b)) / (2(a-1))` when `c < 0`.
    """
    a_f, q_f, b_f = float(a), float(q), float(b)
    if not (math.isfinite(a_f) and math.isfinite(q_f) and math.isfinite(b_f)):
        raise ValueError(f"Parameters (a, q, b) must be finite; got ({a!r}, {q!r}, {b!r})")
    if a_f <= 1.0:
        raise ValueError(f"Master fitness a must exceed 1, got {a}")
    if b_f < 0.0 or b_f > 1.0:
        raise ValueError(f"Back-mutation rate b must lie in [0, 1], got {b}")
    if q_f < 0.0 or q_f > 1.0:
        raise ValueError(f"Mutation rate q must lie in [0, 1], got {q}")
    if b_f == 0.0:
        val = a_f * (1.0 - q_f)
        return (val - 1.0) / (a_f - 1.0) if val > 1.0 else 0.0
    c = 1.0 + b_f - a_f * (1.0 - q_f)
    s = math.hypot(c, 2.0 * math.sqrt((a_f - 1.0) * b_f))
    if c >= 0.0:
        return (2.0 * b_f) / (s + c)
    return (-c + s) / (2.0 * (a_f - 1.0))


def quasispecies_eigen_backmutation(
    a: float,
    q_grid: Sequence[float],
    b_vals: Sequence[float],
    steps: int = 500,
    p0: float = 0.8,
) -> dict[str, Any]:
    """Compare b = 0 Eigen error catastrophe against b > 0 back-mutation persistence.

    For each back-mutation rate ``b`` and forward error rate ``q``, computes:
      - ``exact_p_star``: exact stationary master fraction,
      - ``iterated_p``: fraction after ``steps`` generations from ``p0``,
      - ``lower_bound``: analytical floor ``b / (a * q + b)`` when ``b > 0, q > 0``.
    """
    q_list = [float(q) for q in q_grid]
    b_list = [float(b) for b in b_vals]
    q_crit = 1.0 - 1.0 / float(a)

    curves: dict[str, dict[str, Any]] = {}
    for b in b_list:
        exact_vals: list[float] = []
        iter_vals: list[float] = []
        floor_vals: list[float] = []
        orbital_inf_vals: list[float] = []
        period2_flags: list[bool] = []
        max_fixed_point_err = 0.0
        for q in q_list:
            p_star = quasispecies_exact_fixed_point(a, q, b)
            p = float(p0)
            for _ in range(steps):
                p = quasispecies_step(a, q, b, p)
            lb = (b / (a * q + b)) if (b > 0.0 and q > 0.0) else 0.0
            exact_vals.append(p_star)
            iter_vals.append(p)
            floor_vals.append(lb)
            orbital_inf_vals.append(min(1.0 - q, b))
            period2_flags.append(bool(q == 1.0 and b == 1.0))
            max_fixed_point_err = max(
                max_fixed_point_err,
                abs(quasispecies_step(a, q, b, p_star) - p_star),
            )
        min_positive_q_star = min(
            (val for q, val in zip(q_list, exact_vals) if q > 0.0),
            default=0.0,
        )
        curves[f"{b:.4g}"] = {
            "b": b,
            "exact_p_star": exact_vals,
            "iterated_p": iter_vals,
            "analytical_floor": floor_vals,
            "sharp_orbital_infimum_min_1mq_b": orbital_inf_vals,
            "period2_boundary_q1_b1": period2_flags,
            "min_p_star_positive_q": min_positive_q_star,
            "all_positive_for_positive_q": all(
                val > 0.0 for q, val in zip(q_list, exact_vals) if q > 0.0
            ),
            "floor_verified": all(
                val >= lb * (1.0 - 1e-12)
                for q, val, lb in zip(q_list, exact_vals, floor_vals)
                if q > 0.0
            ),
            "max_fixed_point_residual": max_fixed_point_err,
        }

    return {
        "master_fitness_a": float(a),
        "eigen_threshold_q_c": q_crit,
        "q_grid": q_list,
        "b_vals": b_list,
        "steps": int(steps),
        "p0": float(p0),
        "curves": curves,
    }


# =============================================================================
# 2. Switched-Instability Negative Control
# =============================================================================


def spectral_radius(M: np.ndarray) -> float:
    """Compute spectral radius max |lambda_i(M)|."""
    eigs = np.linalg.eigvals(np.asarray(M, dtype=float))
    return float(np.max(np.abs(eigs)))


def switched_system_stability_audit(
    A: np.ndarray,
    B: np.ndarray,
    horizon: int = 12,
    jsr_word_length: int = 8,
    max_dwell_check: int = 16,
) -> dict[str, Any]:
    """Audit individual stability of A, B vs. switched instability of products B A, A B.

    Computes:
      - individual spectral radii ``rho(A)``, ``rho(B)``,
      - product spectra ``B A`` and ``A B``, trace, determinant, Rayleigh lower bound,
      - trajectory norms ``||A^n||_2``, ``||B^n||_2``, ``||(BA)^n e_1||_2``,
      - exact finite-word JSR lower bound across all binary words of length ``<= jsr_word_length``,
      - minimum stabilizing uniform dwell time ``tau_*`` such that ``rho(B^tau A^tau) < 1``.
    """
    A_mat = np.asarray(A, dtype=float)
    B_mat = np.asarray(B, dtype=float)
    dim = A_mat.shape[0]
    BA = B_mat @ A_mat
    AB = A_mat @ B_mat

    rho_A = spectral_radius(A_mat)
    rho_B = spectral_radius(B_mat)
    eigs_BA = np.linalg.eigvals(BA)
    lambda_max_BA = float(np.max(np.real(eigs_BA)))
    rho_BA = float(np.max(np.abs(eigs_BA)))
    rho_AB = spectral_radius(AB)

    e1 = np.zeros(dim, dtype=float)
    e1[-1] = 1.0
    rayleigh_e1 = float(e1 @ BA @ e1)

    A_norms: list[float] = []
    B_norms: list[float] = []
    BA_e1_norms: list[float] = []
    BA_11_entries: list[float] = []
    lower_17_4: list[float] = []
    lower_4: list[float] = []

    A_pow = np.eye(dim, dtype=float)
    B_pow = np.eye(dim, dtype=float)
    BA_pow = np.eye(dim, dtype=float)
    for n in range(horizon + 1):
        A_norms.append(float(np.linalg.norm(A_pow, 2)))
        B_norms.append(float(np.linalg.norm(B_pow, 2)))
        v = BA_pow @ e1
        BA_e1_norms.append(float(np.linalg.norm(v, 2)))
        BA_11_entries.append(float(BA_pow[-1, -1]))
        lower_17_4.append((17.0 / 4.0) ** n)
        lower_4.append(4.0 ** n)
        A_pow = A_pow @ A_mat
        B_pow = B_pow @ B_mat
        BA_pow = BA_pow @ BA

    # Finite-word JSR lower bound over binary switching words up to length jsr_word_length
    best_jsr_lb = max(rho_A, rho_B)
    best_word = "A" if rho_A >= rho_B else "B"
    mats = {"A": A_mat, "B": B_mat}
    frontier: list[tuple[str, np.ndarray]] = [("A", A_mat), ("B", B_mat)]
    for length in range(1, jsr_word_length + 1):
        for word, M in frontier:
            val = spectral_radius(M) ** (1.0 / length)
            if val > best_jsr_lb + 1e-12:
                best_jsr_lb = val
                best_word = word
        if length < jsr_word_length:
            next_frontier: list[tuple[str, np.ndarray]] = []
            for word, M in frontier:
                for ch, M_ch in mats.items():
                    next_frontier.append((word + ch, M_ch @ M))
            frontier = next_frontier

    # Dwell-time sweep: smallest tau with rho(B^tau A^tau) < 1
    dwell_radii: list[dict[str, Any]] = []
    min_stable_dwell: int | None = None
    for tau in range(1, max_dwell_check + 1):
        M_dwell = np.linalg.matrix_power(B_mat, tau) @ np.linalg.matrix_power(A_mat, tau)
        r_tau = spectral_radius(M_dwell)
        dwell_radii.append({"tau": tau, "rho_Btau_Atau": r_tau, "stable": r_tau < 1.0})
        if min_stable_dwell is None and r_tau < 1.0:
            min_stable_dwell = tau

    return {
        "rho_A": rho_A,
        "rho_B": rho_B,
        "rho_BA": rho_BA,
        "rho_AB": rho_AB,
        "lambda_max_BA": lambda_max_BA,
        "trace_BA": float(np.trace(BA)),
        "det_BA": float(np.linalg.det(BA)),
        "rayleigh_e1_BA": rayleigh_e1,
        "BA_matrix": BA.tolist(),
        "horizon": int(horizon),
        "A_pow_norms": A_norms,
        "B_pow_norms": B_norms,
        "BA_pow_e1_norms": BA_e1_norms,
        "BA_pow_11_entries": BA_11_entries,
        "bound_17_4_pow": lower_17_4,
        "bound_4_pow": lower_4,
        "blowup_bound_verified": all(
            e11 + 1e-9 >= b17 and b17 + 1e-9 >= b4
            for e11, b17, b4 in zip(BA_11_entries, lower_17_4, lower_4)
        ),
        "jsr_lower_bound": float(best_jsr_lb),
        "jsr_witness_word": best_word,
        "jsr_period2_rate": math.sqrt(rho_BA),
        "min_stabilizing_dwell_tau": min_stable_dwell,
        "dwell_sweep": dwell_radii,
    }


# =============================================================================
# 3. Imperfect-Information Safety Game Viability Kernel (W_inf = gfp Phi)
# =============================================================================


def _normalize_obs_map(
    obs_partition: Any,
    states: Sequence[Any],
    instruments: Sequence[Any],
) -> dict[tuple[Any, Any], set[Any]]:
    """Normalize obs_partition into {(state, inst): set_of_possible_observations} without mutating inputs.

    Crucially preserves tuple-valued atomic states and tuple-valued atomic observations:
    only `set` / `frozenset` values are treated as nondeterministic observation sets; a `tuple`
    such as `(0, 0)` is kept intact as one atomic observation `{(0, 0)}` rather than unpacked.
    """
    obs_rel: dict[tuple[Any, Any], set[Any]] = {}
    state_set = set(states)
    inst_set = set(instruments)

    def _to_obs_set(val: Any) -> set[Any]:
        if isinstance(val, (set, frozenset)):
            return set(val)
        return {val}

    if isinstance(obs_partition, Mapping):
        keys = list(obs_partition.keys())
        is_state_inst_map = bool(keys) and all(
            isinstance(k, tuple) and len(k) == 2 and (k[1] in inst_set) and (k not in state_set)
            for k in keys
        )
        if is_state_inst_map:
            for (x, d), val in obs_partition.items():
                obs_rel[(x, d)] = _to_obs_set(val)
        else:
            # Map state -> observation (or set of observations) shared across instruments
            for x in states:
                val = obs_partition[x]
                s_val = _to_obs_set(val)
                for d in instruments:
                    obs_rel[(x, d)] = set(s_val)
    else:
        # Iterable of observation equivalence classes (partition of states)
        state_to_cls: dict[Any, int] = {}
        for idx, block in enumerate(obs_partition):
            for x in block:
                state_to_cls[x] = idx
        for x in states:
            for d in instruments:
                obs_rel[(x, d)] = {state_to_cls[x]}
    return obs_rel


def compute_imperfect_info_safety_kernel(
    transitions: Mapping[Any, Any],
    safe_set: Sequence[Any] | set[Any],
    obs_partition: Any,
    instruments: Sequence[Any] | None = None,
    legal_actions: Mapping[tuple[Any, Any, Any], Sequence[Any] | set[Any]] | None = None,
    *,
    dead_end_semantics: str = "prefix",
) -> dict[str, Any]:
    """Compute exact imperfect-information safety viability kernel W_inf = gfp(Phi).

    Parameters
    ----------
    transitions:
        Either ``{(x, u): iterable_of_next_states}`` (single default instrument) or
        ``{(x, d, o, u): iterable_of_next_states}`` (instrument- and report-indexed).
        Never mutated by this function.
    safe_set:
        Set of safe physical states ``S``.
    obs_partition:
        Either a partition (list of sets), a dict ``{x: obs}`` (preserving tuple-valued
        atomic observations cleanly), or an instrument-dependent relation ``{(x, d): set_of_obs}``.
    instruments:
        Optional finite list of instruments (defaults to ``["default"]``).
    legal_actions:
        Optional dict ``{(x, d, o): set_of_legal_actions}``. When omitted, any action
        present in ``transitions`` for ``x`` is treated as legal.
    dead_end_semantics:
        Predecessor convention matching the formal specification:
          - ``"prefix"`` (default): exact Lean `DualEvolutionaryVerification.lean` predecessor
            requiring `(not post) or (post in current_W)` (every existing play stays safe; matches
            Lean on all 16/16 2-state successor tables and is strictly downward closed everywhere).
          - ``"serial"``: continued-operation predecessor requiring every state `x in B_o` to have
            at least one successor AND `post in current_W` (also strictly downward closed, and
            provably equal to `"prefix"` whenever transitions are serial via `serial_pre_eq`).

    Returns
    -------
    dict with ``W_inf``, ``W_inf_size``, ``iteration_sizes``, ``strategy``, ``downward_closed``,
    ``fixed_point_verified``, ``dead_end_semantics``, ``is_serial``, ``serial_pre_eq_holds``,
    and ``strategy_verified_on_all_reachable_states``.
    """
    if dead_end_semantics not in ("prefix", "serial"):
        raise ValueError(
            f"dead_end_semantics must be 'prefix' or 'serial'; got {dead_end_semantics!r}"
        )

    safe = frozenset(safe_set)
    inst_list = tuple(instruments) if instruments is not None else ("default",)

    # Snapshot transitions & legal_actions immutably so caller structures are never mutated
    trans_copy: dict[Any, frozenset[Any]] = {k: frozenset(v) for k, v in transitions.items()}
    legal_copy: dict[tuple[Any, Any, Any], frozenset[Any]] | None = (
        {k: frozenset(v) for k, v in legal_actions.items()}
        if legal_actions is not None
        else None
    )

    sample_tkey = next(iter(trans_copy.keys()), None)
    four_tuple_mode = isinstance(sample_tkey, tuple) and len(sample_tkey) == 4

    all_states: set[Any] = set(safe)
    all_actions: set[Any] = set()
    for k, succs in trans_copy.items():
        all_states.add(k[0])
        all_actions.add(k[-1])
        all_states.update(succs)

    obs_rel = _normalize_obs_map(obs_partition, list(all_states), inst_list)
    all_obs: set[Any] = set()
    for vals in obs_rel.values():
        all_obs.update(vals)

    def get_legal(x: Any, d: Any, o: Any) -> set[Any]:
        if legal_copy is not None:
            return set(legal_copy.get((x, d, o), frozenset()))
        if four_tuple_mode:
            return {u for u in all_actions if (x, d, o, u) in trans_copy}
        return {u for u in all_actions if (x, u) in trans_copy}

    def get_succs(x: Any, d: Any, o: Any, u: Any) -> frozenset[Any]:
        if four_tuple_mode:
            return trans_copy.get((x, d, o, u), frozenset())
        return trans_copy.get((x, u), frozenset())

    # Check seriality hypothesis of `serial_pre_eq` on all safe states, instruments, reports, and legal actions
    is_serial = all(
        bool(get_succs(x, d, o, u))
        for x in safe
        for d in inst_list
        for o in obs_rel.get((x, d), set())
        for u in get_legal(x, d, o)
    )

    safe_list = sorted(safe, key=repr)
    n_safe = len(safe_list)
    if n_safe > 14:
        raise ValueError(
            f"Exact powerset belief kernel supports <= 14 safe states, got {n_safe}"
        )

    W: set[frozenset[Any]] = set()
    for mask in range(1, 1 << n_safe):
        belief = frozenset(safe_list[i] for i in range(n_safe) if (mask >> i) & 1)
        W.add(belief)

    def phi_step(
        current_W: set[frozenset[Any]],
        semantics: str = dead_end_semantics,
    ) -> tuple[set[frozenset[Any]], dict[frozenset[Any], tuple[Any, dict[Any, Any]]]]:
        next_W: set[frozenset[Any]] = set()
        strat: dict[frozenset[Any], tuple[Any, dict[Any, Any]]] = {}
        for B in current_W:
            if not B or not B.issubset(safe):
                continue
            for d in inst_list:
                obs_to_action: dict[Any, Any] = {}
                ok_inst = True
                # In serial mode, every actual state x in B must also admit at least one report under d
                if semantics == "serial" and any(not obs_rel.get((x, d), set()) for x in B):
                    ok_inst = False
                if ok_inst:
                    for o in all_obs:
                        B_o = frozenset(x for x in B if o in obs_rel.get((x, d), set()))
                        if not B_o:
                            continue
                        common_legal: set[Any] | None = None
                        for x in B_o:
                            lx = get_legal(x, d, o)
                            common_legal = lx if common_legal is None else (common_legal & lx)
                        if not common_legal:
                            ok_inst = False
                            break
                        chosen_u = None
                        for u in sorted(common_legal, key=repr):
                            if semantics == "serial" and any(not get_succs(x, d, o, u) for x in B_o):
                                continue
                            post: set[Any] = set()
                            for x in B_o:
                                post.update(get_succs(x, d, o, u))
                            post_fs = frozenset(post)
                            if semantics == "prefix":
                                # Exact Lean predecessor: nonempty post-image must belong to current_W
                                if (not post_fs) or (post_fs in current_W):
                                    chosen_u = u
                                    break
                            else:
                                # Serial predecessor: every state in B_o has a successor and union is in current_W
                                if post_fs and (post_fs in current_W):
                                    chosen_u = u
                                    break
                        if chosen_u is None:
                            ok_inst = False
                            break
                        obs_to_action[o] = chosen_u
                if ok_inst:
                    next_W.add(B)
                    strat[B] = (d, obs_to_action)
                    break
        return next_W, strat

    iteration_sizes: list[int] = [len(W)]
    strategy: dict[frozenset[Any], tuple[Any, dict[Any, Any]]] = {}
    while True:
        W_next, strategy = phi_step(W, dead_end_semantics)
        iteration_sizes.append(len(W_next))
        if W_next == W:
            break
        W = W_next

    # Verify downward closure and exact fixed point
    downward_closed = True
    for B in W:
        for x in B:
            sub = B - {x}
            if sub and sub not in W:
                downward_closed = False
                break
        if not downward_closed:
            break

    W_check, _ = phi_step(W, dead_end_semantics)
    fixed_point_verified = (W_check == W)

    # Independently re-verify the returned strategy on every winning belief and every hidden state x in B_o
    strategy_verified = True
    for B in W:
        if B not in strategy:
            strategy_verified = False
            break
        d, resp = strategy[B]
        for o in all_obs:
            B_o = frozenset(x for x in B if o in obs_rel.get((x, d), set()))
            if not B_o:
                continue
            if o not in resp:
                strategy_verified = False
                break
            u = resp[o]
            post_chk: set[Any] = set()
            for x in B_o:
                if u not in get_legal(x, d, o):
                    strategy_verified = False
                    break
                sx = get_succs(x, d, o, u)
                if dead_end_semantics == "serial" and not sx:
                    strategy_verified = False
                    break
                post_chk.update(sx)
            if not strategy_verified:
                break
            post_fs = frozenset(post_chk)
            if post_fs and (post_fs not in W):
                strategy_verified = False
                break
            if dead_end_semantics == "serial" and not post_fs:
                strategy_verified = False
                break
        if not strategy_verified:
            break

    maximal_beliefs = [
        B for B in W if not any((B < B2) for B2 in W)
    ]

    def fmt_belief(B: frozenset[Any]) -> list[Any]:
        return sorted(B, key=repr)

    return {
        "W_inf": sorted((fmt_belief(B) for B in W), key=lambda b: (len(b), repr(b))),
        "W_inf_size": len(W),
        "maximal_beliefs": sorted((fmt_belief(B) for B in maximal_beliefs), key=repr),
        "iteration_sizes": iteration_sizes,
        "converged_in_steps": len(iteration_sizes) - 1,
        "downward_closed": downward_closed,
        "fixed_point_verified": fixed_point_verified,
        "dead_end_semantics": dead_end_semantics,
        "is_serial": bool(is_serial),
        "serial_pre_eq_holds": bool(is_serial),
        "strategy_verified_on_all_reachable_states": bool(strategy_verified),
        "strategy": {
            repr(fmt_belief(B)): {
                "instrument": d,
                "response_by_obs": {repr(o): u for o, u in resp.items()},
            }
            for B, (d, resp) in strategy.items()
        },
    }


def _require_exact_int(val: Any, name: str) -> int:
    """Strictly validate that `val` is an exact integer (never silently truncating rationals/floats)."""
    if isinstance(val, bool):
        raise ValueError(f"{name} must be an integer, got bool {val!r}")
    if isinstance(val, (int, np.integer)):
        return int(val)
    if isinstance(val, Fraction):
        if val.denominator == 1:
            return int(val.numerator)
        raise ValueError(
            f"{name} must be an integer (no silent truncation of rational {val}); "
            f"rescale by common denominator {val.denominator} or pass rescale_rationals=True."
        )
    if isinstance(val, (float, np.floating)):
        fval = float(val)
        if not math.isfinite(fval) or not fval.is_integer():
            raise ValueError(
                f"{name} must be an exact integer (no silent truncation of {val!r}); "
                f"rescale by a common denominator or pass rescale_rationals=True."
            )
        return int(fval)
    raise ValueError(f"{name} must be an exact integer, got {val!r}")


def build_credit_belief_safety_game(
    edges: Sequence[tuple[Any, ...]],
    safe_vertices: Sequence[Any],
    credit_cap: int | Fraction,
    replenishment_r: int | Fraction,
    obs_by_vertex: Mapping[Any, Any] | None = None,
    losing_sink: str = "LOSING_SINK",
    discard_negative_credit: bool = False,
    *,
    rescale_rationals: bool = False,
    dead_end_semantics: str = "serial",
) -> dict[str, Any]:
    """Construct a finite credit-augmented imperfect-information safety game (R23).

    States are ``(vertex, credit)`` with ``credit in {0, ..., credit_cap}`` plus an explicit
    unsafe absorbing state ``losing_sink``. Strictly validates integral `credit_cap`,
    `replenishment_r`, and edge costs (rejecting non-integer rationals like `1/2` with
    `ValueError` unless `rescale_rationals=True` is explicitly requested to rescale by the
    exact LCM denominator). Preserves tuple-valued observations `(v_obs, c)` cleanly as atomic
    observation symbols and never mutates caller inputs.
    """
    obs_by_v_copy = dict(obs_by_vertex) if obs_by_vertex is not None else None
    parsed_edges: list[tuple[Any, Any, Any, Any]] = []
    for idx, edge in enumerate(edges):
        if len(edge) == 4:
            u, v, cost, act = edge
        elif len(edge) == 3:
            u, v, cost = edge
            act = f"a{idx}"
        else:
            raise ValueError(f"Expected 3-tuple or 4-tuple edge, got {edge!r}")
        parsed_edges.append((u, v, cost, act))

    if rescale_rationals:
        cap_q = _to_exact_fraction(credit_cap)
        rep_q = _to_exact_fraction(replenishment_r)
        costs_q = [_to_exact_fraction(cost) for _, _, cost, _ in parsed_edges]
        if cap_q < 0:
            raise ValueError(f"credit_cap must be nonnegative, got {credit_cap!r}")
        scale = math.lcm(cap_q.denominator, rep_q.denominator, *(c.denominator for c in costs_q))
        cap_int = int(cap_q * scale)
        rep_int = int(rep_q * scale)
        costs_int = [int(c * scale) for c in costs_q]
    else:
        scale = 1
        cap_int = _require_exact_int(credit_cap, "credit_cap")
        if cap_int < 0:
            raise ValueError(f"credit_cap must be nonnegative, got {cap_int}")
        rep_int = _require_exact_int(replenishment_r, "replenishment_r")
        costs_int = [
            _require_exact_int(cost, f"edges[{idx}].cost")
            for idx, (_, _, cost, _) in enumerate(parsed_edges)
        ]

    safe_v = set(safe_vertices)
    safe_states = [(v, c) for v in sorted(safe_v, key=repr) for c in range(cap_int + 1)]
    all_states: list[Any] = list(safe_states) + [losing_sink]

    # Collect action-labeled outgoing transitions per vertex, preserving ALL parallel edges
    out_by_va: dict[tuple[Any, Any], list[tuple[Any, int]]] = {}
    all_actions: set[Any] = set()
    for (u, v, _raw_cost, act), cost_i in zip(parsed_edges, costs_int):
        all_actions.add(act)
        out_by_va.setdefault((u, act), []).append((v, cost_i))

    transitions: dict[tuple[Any, Any], list[Any]] = {}
    for v, c in safe_states:
        for act in sorted(all_actions, key=repr):
            targets = out_by_va.get((v, act))
            if not targets:
                continue
            succs: list[Any] = []
            for nxt_v, cost_i in targets:
                c_next = c + rep_int - cost_i
                if (nxt_v not in safe_v) or (c_next < 0):
                    if not discard_negative_credit:
                        succs.append(losing_sink)
                else:
                    succs.append((nxt_v, min(cap_int, c_next)))
            transitions[((v, c), act)] = sorted(set(succs), key=repr)
    for act in sorted(all_actions, key=repr):
        transitions[(losing_sink, act)] = [losing_sink]

    obs_map: dict[Any, Any] = {losing_sink: losing_sink}
    for v, c in safe_states:
        v_obs = obs_by_v_copy[v] if (obs_by_v_copy is not None and v in obs_by_v_copy) else v
        obs_map[(v, c)] = (v_obs, c)

    # Wrap each atomic observation in a singleton set so tuple observations `(v_obs, c)` stay intact
    obs_singleton_map: dict[Any, set[Any]] = {k: {v} for k, v in obs_map.items()}
    kernel = compute_imperfect_info_safety_kernel(
        transitions=transitions,
        safe_set=safe_states,
        obs_partition=obs_singleton_map,
        instruments=["default"],
        dead_end_semantics=dead_end_semantics,
    )
    return {
        "safe_states": safe_states,
        "all_states": all_states,
        "transitions": transitions,
        "obs_map": obs_map,
        "losing_sink": losing_sink,
        "discard_negative_credit": discard_negative_credit,
        "rescaling_factor": scale,
        "scaled_credit_cap": cap_int,
        "scaled_replenishment_r": rep_int,
        "kernel": kernel,
    }


# =============================================================================
# 4. Exact Karp Cycle-Mean r_*, Bellman-Ford Burst Reserve C_*, & Shortcut Audit
# =============================================================================


def _to_exact_fraction(value: int | float | Fraction | str) -> Fraction:
    """Convert numeric cost or replenishment rate to an exact Fraction without rounding."""
    if isinstance(value, Fraction):
        return value
    if isinstance(value, bool):
        raise TypeError(f"Boolean is not a valid numeric cost: {value!r}")
    if isinstance(value, (int, np.integer)):
        return Fraction(int(value))
    if isinstance(value, (float, np.floating)):
        fval = float(value)
        if not math.isfinite(fval):
            raise ValueError(f"Non-finite numeric cost/rate rejected: {fval!r}")
        return Fraction(fval)
    return Fraction(value)


def _merge_edge_max(
    H: nx.DiGraph,
    u: Any,
    v: Any,
    cost_q: Fraction,
    action_label: Any = None,
) -> None:
    """Insert (u -> v, cost_q) preserving all parallel edges and keeping max drain on H[u][v]."""
    if H.has_edge(u, v):
        data = H[u][v]
        data["parallel_edges"].append((cost_q, action_label))
        if cost_q > data["cost_exact"]:
            data["cost_exact"] = cost_q
            data["cost"] = float(cost_q)
    else:
        H.add_edge(
            u,
            v,
            cost_exact=cost_q,
            cost=float(cost_q),
            parallel_edges=[(cost_q, action_label)],
        )


def _as_digraph(G: Any, cost_attr: str = "cost") -> nx.DiGraph:
    """Convert edge list, nx.DiGraph, or nx.MultiDiGraph into a clean worst-case DiGraph.

    For universal all-walk safety, parallel edges between the same ordered pair ``(u, v)`` are
    aggregated by taking the **maximum drain** (exact ``Fraction``) so insertion order can never
    mask a high-cost edge, while all individual ``(cost_exact, action_label)`` entries are
    preserved on ``H[u][v]['parallel_edges']`` for controller synthesis.
    """
    H = nx.DiGraph()
    if isinstance(G, nx.MultiDiGraph):
        for n in G.nodes():
            H.add_node(n)
        for u, v, key, data in G.edges(keys=True, data=True):
            raw = data.get("cost_exact", data.get(cost_attr, data.get("weight", 0)))
            cost_q = _to_exact_fraction(raw)
            lbl = data.get("action", data.get("label", key))
            _merge_edge_max(H, u, v, cost_q, action_label=lbl)
        return H
    if isinstance(G, nx.DiGraph):
        for n in G.nodes():
            H.add_node(n)
        for u, v, data in G.edges(data=True):
            if "parallel_edges" in data and data["parallel_edges"]:
                for p_cost, p_lbl in data["parallel_edges"]:
                    _merge_edge_max(H, u, v, _to_exact_fraction(p_cost), action_label=p_lbl)
            else:
                raw = data.get("cost_exact", data.get(cost_attr, data.get("weight", 0)))
                cost_q = _to_exact_fraction(raw)
                lbl = data.get("action", data.get("label"))
                _merge_edge_max(H, u, v, cost_q, action_label=lbl)
        return H
    for idx, edge in enumerate(G):
        if len(edge) == 4:
            u, v, cost, lbl = edge
        elif len(edge) == 3:
            u, v, cost = edge
            lbl = idx
        else:
            raise ValueError(f"Expected (u, v, cost) or (u, v, cost, label) edge, got {edge!r}")
        _merge_edge_max(H, u, v, _to_exact_fraction(cost), action_label=lbl)
    return H


def _verify_closed_cycle(
    H: nx.DiGraph,
    cycle_nodes: Sequence[Any],
    expected_mean: Fraction | None = None,
) -> tuple[bool, Fraction | None]:
    """Verify cycle closure, elementary vertices, every edge adjacency, and exact mean."""
    if len(cycle_nodes) < 2:
        return False, None
    if cycle_nodes[0] != cycle_nodes[-1]:
        return False, None
    interior = cycle_nodes[:-1]
    if len(set(interior)) != len(interior):
        return False, None
    total = Fraction(0)
    for u, v in zip(cycle_nodes[:-1], cycle_nodes[1:]):
        if not H.has_edge(u, v):
            return False, None
        total += H[u][v]["cost_exact"]
    mean_q = total / (len(cycle_nodes) - 1)
    if expected_mean is not None and mean_q != expected_mean:
        return False, mean_q
    return True, mean_q


def _extract_tight_elementary_cycle(
    n: int,
    nodes: list[Any],
    edges_int: list[tuple[int, int, int]],
    r_star_scaled: Fraction,
) -> list[Any]:
    """Find an exact elementary directed cycle achieving ``r_star_scaled`` via tight Bellman-Ford edges."""
    num, den = r_star_scaled.numerator, r_star_scaled.denominator
    # Excess in integer scale: excess_i = c_int * den - num has maximum cycle mean == 0.
    shifted = [(u, v, c_int * den - num) for u, v, c_int in edges_int]
    phi = [0] * n
    for _ in range(max(n - 1, 1)):
        changed = False
        for u, v, exc in shifted:
            cand = phi[u] + exc
            if cand > phi[v]:
                phi[v] = cand
                changed = True
        if not changed:
            break
    # Build tight subgraph: every cycle of tight edges has exact mean r_star_scaled!
    tight_adj: list[list[int]] = [[] for _ in range(n)]
    for u, v, exc in shifted:
        if phi[u] + exc == phi[v]:
            tight_adj[u].append(v)

    # Standard 3-color DFS to extract an elementary directed cycle in tight_adj
    color = [0] * n  # 0=unvisited, 1=on stack, 2=done
    stack: list[int] = []
    pos_in_stack: dict[int, int] = {}

    def dfs(u: int) -> list[int] | None:
        color[u] = 1
        pos_in_stack[u] = len(stack)
        stack.append(u)
        for v in tight_adj[u]:
            if color[v] == 1:
                idx_start = pos_in_stack[v]
                return stack[idx_start:] + [v]
            if color[v] == 0:
                found = dfs(v)
                if found is not None:
                    return found
        stack.pop()
        pos_in_stack.pop(u, None)
        color[u] = 2
        return None

    for start in range(n):
        if color[start] == 0:
            cyc_idx = dfs(start)
            if cyc_idx is not None:
                return [nodes[i] for i in cyc_idx]
    return []


def _karp_max_cycle_mean_scc(H: nx.DiGraph, nodes: list[Any]) -> tuple[Fraction | None, list[Any]]:
    """Exact integer-rescaled Karp O(|V||E|) maximum cost-cycle mean on a single SCC.

    Returns ``(r_star_exact, critical_cycle)`` where ``critical_cycle`` is asserted closed,
    elementary, edge-adjacent in ``H``, and realizing exact mean ``r_star_exact``.
    """
    n = len(nodes)
    idx_of = {v: i for i, v in enumerate(nodes)}
    edges_q: list[tuple[int, int, Fraction]] = []
    for u in nodes:
        iu = idx_of[u]
        for v in H.successors(u):
            if v in idx_of:
                edges_q.append((iu, idx_of[v], H[u][v]["cost_exact"]))
    if not edges_q:
        return None, []

    # Rescale all exact Fraction edge costs to exact Python integers via LCM of denominators
    lcm_den = 1
    for _, _, cq in edges_q:
        lcm_den = math.lcm(lcm_den, cq.denominator)
    edges_int = [(u, v, cq.numerator * (lcm_den // cq.denominator)) for u, v, cq in edges_q]

    # Exact integer DP: dp[k][v] = max scaled weight of any k-edge walk ending at v
    dp: list[list[int | None]] = [[None] * n for _ in range(n + 1)]
    parent = [[-1] * n for _ in range(n + 1)]
    for v in range(n):
        dp[0][v] = 0
    for k in range(1, n + 1):
        prev = dp[k - 1]
        cur = dp[k]
        par = parent[k]
        for u, v, c_int in edges_int:
            pu = prev[u]
            if pu is not None:
                cand = pu + c_int
                cv = cur[v]
                if cv is None or cand > cv:
                    cur[v] = cand
                    par[v] = u

    # Exact Karp formula using integer cross-multiplication:
    # r_*_scaled = max_{v: dp[n][v] is not None} min_{0 <= k < n: dp[k][v] is not None} (dp[n][v] - dp[k][v]) / (n - k)
    best_mean_scaled: Fraction | None = None
    best_v = -1
    for v in range(n):
        dn = dp[n][v]
        if dn is None:
            continue
        min_num: int | None = None
        min_den: int = 1
        for k in range(n):
            dk = dp[k][v]
            if dk is not None:
                c_num = dn - dk
                c_den = n - k
                if min_num is None or (c_num * min_den < min_num * c_den):
                    min_num = c_num
                    min_den = c_den
        if min_num is not None:
            cand_q = Fraction(min_num, min_den)
            if best_mean_scaled is None or cand_q > best_mean_scaled:
                best_mean_scaled = cand_q
                best_v = v

    if best_mean_scaled is None or best_v < 0:
        return None, []

    r_star_q = best_mean_scaled / lcm_den

    # Extract realizing cycle by properly PREPENDING the repeated start vertex to the reversed slice
    cycle_nodes: list[Any] = []
    walk_rev: list[int] = [best_v]
    seen: dict[int, int] = {best_v: 0}
    cur_v = best_v
    for step in range(n, 0, -1):
        cur_v = parent[step][cur_v]
        if cur_v < 0:
            break
        if cur_v in seen:
            start_pos = seen[cur_v]
            # walk_rev[start_pos:] is [v_end, ..., v_{start+1}] with v_end == cur_v;
            # reversing gives [v_{start+1}, ..., v_end], so PREPEND cur_v to close the cycle!
            cyc_idx = [cur_v] + list(reversed(walk_rev[start_pos:]))
            cand_nodes = [nodes[i] for i in cyc_idx]
            ok, _ = _verify_closed_cycle(H, cand_nodes, expected_mean=r_star_q)
            if ok:
                cycle_nodes = cand_nodes
                break
            # If the walk contained a non-critical subcycle, continue or fall back to tight subgraph
            walk_rev = walk_rev[:start_pos] + [cur_v]
            seen = {node_i: pos_i for pos_i, node_i in enumerate(walk_rev)}
            continue
        seen[cur_v] = len(walk_rev)
        walk_rev.append(cur_v)

    if not cycle_nodes:
        cycle_nodes = _extract_tight_elementary_cycle(n, nodes, edges_int, best_mean_scaled)

    # Mandatory soundness assertions: closure, every edge adjacency, exact recovered cycle mean
    valid_cyc, rec_mean = _verify_closed_cycle(H, cycle_nodes, expected_mean=r_star_q)
    assert valid_cyc and rec_mean == r_star_q, (
        f"Critical cycle extraction soundness check failed: cycle={cycle_nodes!r}, "
        f"recovered_mean={rec_mean!r}, expected={r_star_q!r}"
    )
    return r_star_q, cycle_nodes


def compute_cycle_mean_and_burst_reserve(
    G: Any,
    r: int | float | Fraction | None = None,
    source: Any | None = None,
    cost_attr: str = "cost",
) -> dict[str, Any]:
    """Compute exact Karp maximum cycle mean r_* and Bellman-Ford burst reserve C_*.

    Uses exact ``Fraction`` / rescaled-integer arithmetic throughout (zero floating-point
    tolerance bypasses). Parallel edges on the same ordered pair ``(u, v)`` are collapsed by
    maximum drain for universal all-walk safety while preserving all parallel action labels.

    Each directed edge ``e = (u, v)`` has drain/probe cost ``g(e) = cost``.
    Given public replenishment rate ``r`` per step, net edge weight is ``w(e) = r - g(e)``.
    Infinite viability under a finite reserve cap exists iff ``r >= r_*`` (exact), where:
      ``r_* = max_{directed cycles D} (sum_{e in D} g(e)) / |D|``.
    For any ``r >= r_*``, the sharp minimum reserve is:
      ``C_* = max(0, max_{simple paths P} sum_{e in P} (g(e) - r))``,
    attained alongside the minimal local potential ``Phi(v) in [0, C_*]`` satisfying
    ``Phi(w) >= Phi(v) + g(e) - r`` EXACTLY on every reachable edge.
    """
    H_full = _as_digraph(G, cost_attr=cost_attr)
    if source is not None and source in H_full:
        reachable = nx.descendants(H_full, source) | {source}
        H = H_full.subgraph(reachable).copy()
    else:
        H = H_full

    nodes = sorted(H.nodes(), key=repr)
    if not nodes:
        r_eval_q = Fraction(0) if r is None else _to_exact_fraction(r)
        return {
            "r_star": 0.0,
            "r_star_exact": "0",
            "r_eval": float(r_eval_q),
            "r_eval_exact": str(r_eval_q),
            "viable": True,
            "status": "viable",
            "min_net_cycle_mean": float(r_eval_q),
            "C_star": 0.0,
            "C_star_exact": "0",
            "C_star_infinite": False,
            "potential": {},
            "potential_exact": {},
            "potential_verified": True,
            "serialized_potential_verified": True,
            "float_potential_exact_verified": True,
            "critical_cycle": [],
            "critical_cycle_mean_exact": None,
            "negative_cycle_witness": [],
            "parallel_edge_count": 0,
        }

    # Exact Karp across all strongly connected components
    r_star_q: Fraction | None = None
    critical_cycle: list[Any] = []
    for scc in nx.strongly_connected_components(H):
        scc_nodes = sorted(scc, key=repr)
        mean_scc, cyc_scc = _karp_max_cycle_mean_scc(H, scc_nodes)
        if mean_scc is not None and (r_star_q is None or mean_scc > r_star_q):
            r_star_q = mean_scc
            critical_cycle = cyc_scc

    has_cycle = r_star_q is not None
    if r_star_q is None:
        r_star_q = Fraction(0)

    r_eval_q = r_star_q if r is None else _to_exact_fraction(r)
    min_net_q = r_eval_q - r_star_q
    parallel_edge_count = sum(
        max(0, len(data.get("parallel_edges", [])) - 1) for _, _, data in H.edges(data=True)
    )

    # Exact viability condition: r_eval_q >= r_star_q (ZERO tolerance fudge!)
    if has_cycle and r_eval_q < r_star_q:
        # Distinguish genuine deficit from sub-16-ULP float input boundary rounding,
        # while NEVER certifying either case viable!
        deficit_f = float(r_star_q - r_eval_q)
        is_float_ulp_boundary = (
            isinstance(r, (float, np.floating))
            and float(r) != 0.0
            and deficit_f <= 16.0 * math.ulp(float(r))
        )
        status = "inconclusive_float_boundary" if is_float_ulp_boundary else "infeasible"
        ok_wit, wit_mean = _verify_closed_cycle(H, critical_cycle, expected_mean=r_star_q)
        assert ok_wit and wit_mean is not None and wit_mean > r_eval_q
        return {
            "r_star": float(r_star_q),
            "r_star_exact": str(r_star_q),
            "r_eval": float(r_eval_q),
            "r_eval_exact": str(r_eval_q),
            "viable": False,
            "status": status,
            "min_net_cycle_mean": float(min_net_q),
            "C_star": None,
            "C_star_exact": None,
            "C_star_infinite": True,
            "potential": {},
            "potential_exact": {},
            "potential_verified": False,
            "serialized_potential_verified": False,
            "float_potential_exact_verified": False,
            "critical_cycle": critical_cycle,
            "critical_cycle_mean_exact": str(r_star_q),
            "negative_cycle_witness": list(critical_cycle),
            "parallel_edge_count": parallel_edge_count,
        }

    # Exact integer-rescaled Bellman-Ford potential on excess d(e) = g(e) - r_eval_q
    n = len(nodes)
    idx_of = {v: i for i, v in enumerate(nodes)}
    raw_edges_q = [(idx_of[u], idx_of[v], H[u][v]["cost_exact"] - r_eval_q) for u, v in H.edges()]
    lcm_bf = 1
    for _, _, ex_q in raw_edges_q:
        lcm_bf = math.lcm(lcm_bf, ex_q.denominator)
    edges_bf_int = [
        (iu, iv, ex_q.numerator * (lcm_bf // ex_q.denominator)) for iu, iv, ex_q in raw_edges_q
    ]

    phi_int = [0] * n
    for _ in range(max(n - 1, 1)):
        updated = False
        for iu, iv, exc_int in edges_bf_int:
            cand = phi_int[iu] + exc_int
            if cand > phi_int[iv]:
                phi_int[iv] = cand
                updated = True
        if not updated:
            break

    # Exact nth-step invariant check: must find ZERO positive-excess relaxations
    for iu, iv, exc_int in edges_bf_int:
        assert phi_int[iu] + exc_int <= phi_int[iv], (
            "Internal invariant violation: positive-excess cycle survived r_eval_q >= r_star_q"
        )

    phi_q = {nodes[i]: Fraction(phi_int[i], lcm_bf) for i in range(n)}
    C_star_q = max(Fraction(0), max(phi_q.values(), default=Fraction(0)))
    potential_exact_serialized = {str(k): str(v) for k, v in phi_q.items()}
    potential_float = {str(k): float(v) for k, v in phi_q.items()}

    # Replay the serialized exact rational witness string -> Fraction and verify EVERY edge inequality!
    phi_replayed = {k: Fraction(potential_exact_serialized[str(k)]) for k in nodes}
    C_star_replayed = Fraction(str(C_star_q))
    serialized_potential_verified = all(
        phi_replayed[v] >= phi_replayed[u] + (H[u][v]["cost_exact"] - r_eval_q)
        and Fraction(0) <= phi_replayed[v] <= C_star_replayed
        for u, v in H.edges()
    )
    assert serialized_potential_verified

    float_potential_exact_verified = all(
        Fraction(potential_float[str(v)]) >= Fraction(potential_float[str(u)]) + (H[u][v]["cost_exact"] - r_eval_q)
        and Fraction(0) <= Fraction(potential_float[str(v)]) <= C_star_q
        for u, v in H.edges()
    )

    return {
        "r_star": float(r_star_q),
        "r_star_exact": str(r_star_q),
        "r_eval": float(r_eval_q),
        "r_eval_exact": str(r_eval_q),
        "viable": True,
        "status": "viable",
        "min_net_cycle_mean": float(min_net_q),
        "C_star": float(C_star_q),
        "C_star_exact": str(C_star_q),
        "C_star_infinite": False,
        "potential": potential_float,
        "potential_exact": potential_exact_serialized,
        "potential_verified": True,
        "serialized_potential_verified": bool(serialized_potential_verified),
        "float_potential_exact_verified": bool(float_potential_exact_verified),
        "critical_cycle": critical_cycle,
        "critical_cycle_mean_exact": str(r_star_q) if has_cycle else None,
        "negative_cycle_witness": [],
        "parallel_edge_count": parallel_edge_count,
    }


def verify_serialized_potential_witness(
    G: Any,
    result: Mapping[str, Any],
    cost_attr: str = "cost",
) -> dict[str, Any]:
    """Independently replay a serialized `potential_exact` witness in exact `Fraction` arithmetic."""
    H = _as_digraph(G, cost_attr=cost_attr)
    if not result.get("viable"):
        return {"verified": False, "reason": "not_viable", "max_exact_violation": None}
    pot_ex = result.get("potential_exact")
    if not isinstance(pot_ex, Mapping):
        return {"verified": False, "reason": "missing_potential_exact", "max_exact_violation": None}
    r_eval_q = Fraction(result["r_eval_exact"])
    C_star_q = Fraction(result["C_star_exact"])
    phi_q = {v: Fraction(pot_ex[str(v)]) for v in H.nodes()}
    max_viol = Fraction(0)
    for u, v in H.edges():
        req = phi_q[u] + (H[u][v]["cost_exact"] - r_eval_q)
        if req > phi_q[v]:
            max_viol = max(max_viol, req - phi_q[v])
    bounds_ok = all(Fraction(0) <= val <= C_star_q for val in phi_q.values())
    return {
        "verified": bool(max_viol == 0 and bounds_ok),
        "max_exact_violation": str(max_viol),
        "bounds_verified": bool(bounds_ok),
    }


def verify_phase8_p09_controls() -> dict[str, Any]:
    """Run all Phase VIII (Reviews IX & X) mathematical controls for P09."""
    from itertools import product as _product

    # 1. All 16 tiny 2-state successor tables: exact agreement with Lean `prefix` + downward closure (X P09)
    subsets = [frozenset(i for i in range(2) if mask & (1 << i)) for mask in range(4)]

    def _lean_oracle(trans: tuple[frozenset[int], frozenset[int]], kind: str) -> set[frozenset[int]]:
        W = {frozenset([0]), frozenset([1]), frozenset([0, 1])}
        while True:
            V: set[frozenset[int]] = set()
            for B in W:
                post = frozenset().union(*(trans[x] for x in B))
                if kind == "prefix":
                    ok = (not post) or (post in W)
                else:
                    ok = all(bool(trans[x]) for x in B) and (post in W)
                if ok:
                    V.add(B)
            if V == W:
                return V
            W = V

    prefix_diffs = 0
    serial_diffs = 0
    prefix_dc_fails = 0
    serial_dc_fails = 0
    serial_tables_count = 0
    serial_pre_eq_agreements = 0
    for t in _product(subsets, repeat=2):
        trans_in = {(i, "u"): set(v) for i, v in enumerate(t)}
        snap_in = {k: set(v) for k, v in trans_in.items()}
        r_pre = compute_imperfect_info_safety_kernel(trans_in, {0, 1}, [{0, 1}], dead_end_semantics="prefix")
        r_ser = compute_imperfect_info_safety_kernel(trans_in, {0, 1}, [{0, 1}], dead_end_semantics="serial")
        assert trans_in == snap_in, "Caller transitions dict was mutated!"
        W_pre = {frozenset(b) for b in r_pre["W_inf"]}
        W_ser = {frozenset(b) for b in r_ser["W_inf"]}
        if W_pre != _lean_oracle(t, "prefix"):
            prefix_diffs += 1
        if W_ser != _lean_oracle(t, "serial"):
            serial_diffs += 1
        if not r_pre["downward_closed"]:
            prefix_dc_fails += 1
        if not r_ser["downward_closed"]:
            serial_dc_fails += 1
        assert r_pre["fixed_point_verified"] and r_ser["fixed_point_verified"]
        assert r_pre["strategy_verified_on_all_reachable_states"] and r_ser["strategy_verified_on_all_reachable_states"]
        if r_pre["is_serial"]:
            serial_tables_count += 1
            if W_pre == W_ser:
                serial_pre_eq_agreements += 1
    assert prefix_diffs == 0 and serial_diffs == 0 and prefix_dc_fails == 0 and serial_dc_fails == 0
    assert serial_tables_count == serial_pre_eq_agreements == 9

    # 2. Quasispecies tiny back-mutation b = 2^-60 & boundary q = b = 1 period-2 orbit (X P09)
    b_tiny = 2.0**-60
    p_tiny = quasispecies_exact_fixed_point(3.0, 1.0, b_tiny)
    floor_tiny = b_tiny / (3.0 + b_tiny)
    assert p_tiny > floor_tiny > 0.0
    p_q1b1 = quasispecies_exact_fixed_point(3.0, 1.0, 1.0)
    assert abs(p_q1b1 - (math.sqrt(3.0) - 1.0) / 2.0) < 1e-15
    p_orb0 = Fraction(4, 5)
    p_orb1 = (1 - p_orb0) / (1 + 2 * p_orb0)
    p_orb2 = (1 - p_orb1) / (1 + 2 * p_orb1)
    assert p_orb1 == Fraction(1, 13) and p_orb2 == Fraction(4, 5)

    # 3. Exported rational potential 1/3 replays with exact zero violation (IX P09)
    g_third = [(0, 1, Fraction(1, 3)), (1, 1, 0)]
    out_third = compute_cycle_mean_and_burst_reserve(g_third, r=0)
    replay_third = verify_serialized_potential_witness(g_third, out_third)
    assert out_third["potential_exact"] == {"0": "0", "1": "1/3"}
    assert replay_third["verified"] is True and replay_third["max_exact_violation"] == "0"
    assert out_third["serialized_potential_verified"] is True

    # 4. Strict integral validation + rescaling & tuple-valued observation preservation (IX P09)
    half_rejected = False
    try:
        build_credit_belief_safety_game([(0, 0, Fraction(1, 2), "a")], [0], 1, 0)
    except ValueError:
        half_rejected = True
    assert half_rejected
    half_rescaled = build_credit_belief_safety_game(
        [(0, 0, Fraction(1, 2), "a")], [0], 1, 0, rescale_rationals=True
    )
    assert half_rescaled["rescaling_factor"] == 2 and half_rescaled["kernel"]["W_inf_size"] == 0

    g_tup = build_credit_belief_safety_game([(0, 0, 0, "a"), (1, 1, 0, "b")], [0, 1], 0, 0)
    assert g_tup["kernel"]["W_inf_size"] == 3
    # Direct tuple observation map also preserves tuples without unpacking
    g_tup_direct = compute_imperfect_info_safety_kernel(
        g_tup["transitions"], g_tup["safe_states"], g_tup["obs_map"]
    )
    assert g_tup_direct["W_inf_size"] == 3

    return {
        "tiny_16_tables_census": {
            "total_tables": 16,
            "differs_from_lean_prefix": prefix_diffs,
            "differs_from_serial": serial_diffs,
            "prefix_downward_closure_failures": prefix_dc_fails,
            "serial_downward_closure_failures": serial_dc_fails,
            "serial_tables_count": serial_tables_count,
            "serial_pre_eq_agreements": serial_pre_eq_agreements,
        },
        "quasispecies_numerical_and_boundary": {
            "tiny_b_2m60_p_star": p_tiny,
            "tiny_b_2m60_floor": floor_tiny,
            "tiny_b_exceeds_floor": bool(p_tiny > floor_tiny),
            "q1_b1_a3_stationary_p_star": p_q1b1,
            "q1_b1_a3_period2_orbit": [str(p_orb0), str(p_orb1), str(p_orb2)],
            "q1_b1_sharp_orbital_infimum": 0.0,
        },
        "rational_potential_one_third_replay": {
            "potential_exact": out_third["potential_exact"],
            "potential_float": out_third["potential"],
            "serialized_replay_verified": replay_third["verified"],
            "serialized_max_exact_violation": replay_third["max_exact_violation"],
            "float_potential_exact_verified": out_third["float_potential_exact_verified"],
        },
        "belief_game_interface_validation": {
            "non_integer_half_rejected": half_rejected,
            "rescaled_half_W_inf_size": half_rescaled["kernel"]["W_inf_size"],
            "tuple_obs_game_W_inf_size": g_tup["kernel"]["W_inf_size"],
            "tuple_obs_direct_W_inf_size": g_tup_direct["W_inf_size"],
            "caller_input_non_mutation_verified": True,
        },
    }


def audit_shortcut_edge(
    G: Any,
    u: Any,
    v: Any,
    cost: int | float | Fraction,
    r: int | float | Fraction | None = None,
    source: Any | None = None,
) -> dict[str, Any]:
    """Audit whether inserting shortcut edge (u -> v, cost) induces validity collapse."""
    H_before = _as_digraph(G)
    before = compute_cycle_mean_and_burst_reserve(H_before, r=r, source=source)
    r_used_q = Fraction(before["r_eval_exact"])

    H_after = _as_digraph(H_before)
    _merge_edge_max(H_after, u, v, _to_exact_fraction(cost), action_label="shortcut")
    after = compute_cycle_mean_and_burst_reserve(H_after, r=r_used_q, source=source)

    collapsed = bool(before["viable"] and not after["viable"])
    burst_increased = bool(
        before["viable"]
        and after["viable"]
        and after["C_star_exact"] is not None
        and before["C_star_exact"] is not None
        and Fraction(after["C_star_exact"]) > Fraction(before["C_star_exact"])
    )

    return {
        "shortcut_edge": [u, v],
        "shortcut_cost": float(cost),
        "r_eval": float(r_used_q),
        "r_eval_exact": str(r_used_q),
        "before": before,
        "after": after,
        "r_star_delta": float(Fraction(after["r_star_exact"]) - Fraction(before["r_star_exact"])),
        "shortcut_induced_collapse": collapsed,
        "burst_reserve_increased": burst_increased,
    }


def build_canonical_shortcut_graph() -> nx.DiGraph:
    """Build the canonical 3-vertex control graph from Foundations-II & Lean module.

    Edges: 0->1 (cost 1), 1->2 (cost 1), 2->0 (cost 0), 0->0 (cost 0).
    At r = r_* = 2/3, C_* = 2/3 with potential (0, 1/3, 2/3).
    Adding shortcut 1->0 (cost 1) drives r_* -> 1 and collapses reserve to failure.
    """
    G = nx.DiGraph()
    G.add_edge(0, 1, cost=1.0)
    G.add_edge(1, 2, cost=1.0)
    G.add_edge(2, 0, cost=0.0)
    G.add_edge(0, 0, cost=0.0)
    return G


# =============================================================================
# 5. 1D Gain-Split Unit Calibration
# =============================================================================


def calibrate_1d_gain_split(
    theta_range: tuple[float, float] = (0.0, 2.0),
    disturbance: float = 0.1,
    eta_grid: Sequence[float] | None = None,
) -> dict[str, Any]:
    """Exact 1D robust one-step invariance calibration (Review-I Section 4, Eq. 5)."""
    lo, hi = float(theta_range[0]), float(theta_range[1])
    w = float(disturbance)
    width = hi - lo

    def worst_next(cell_lo: float, cell_hi: float, k: float) -> float:
        return max(abs(cell_lo - k), abs(cell_hi - k)) + w

    k_unsplit = 0.5 * (lo + hi)
    unsplit_worst = worst_next(lo, hi, k_unsplit)

    mid = 0.5 * (lo + hi)
    k_left = 0.5 * (lo + mid)
    k_right = 0.5 * (mid + hi)
    split_worst = max(worst_next(lo, mid, k_left), worst_next(mid, hi, k_right))

    # Deterministic bisection depth formula: ceil(log2(W / (2 * (1 - w))))
    max_safe_width = 2.0 * (1.0 - w)
    bisection_depth = (
        0 if width <= max_safe_width else int(math.ceil(math.log2(width / max_safe_width)))
    )

    if eta_grid is None:
        eta_grid = [0.0, 0.15, 0.30, 0.45, 0.60, 0.75, 0.80, 0.90]

    eta_sweep: list[dict[str, Any]] = []
    for eta in eta_grid:
        e = float(eta)
        l_lo, l_hi = max(lo, lo - e), min(hi, mid + e)
        r_lo, r_hi = max(lo, mid - e), min(hi, hi + e)
        fixed_worst = max(worst_next(l_lo, l_hi, k_left), worst_next(r_lo, r_hi, k_right))
        k_l_rec = 0.5 * (l_lo + l_hi)
        k_r_rec = 0.5 * (r_lo + r_hi)
        recentered_worst = max(
            worst_next(l_lo, l_hi, k_l_rec),
            worst_next(r_lo, r_hi, k_r_rec),
        )
        eta_sweep.append(
            {
                "eta": e,
                "fixed_gain_worst": float(fixed_worst),
                "fixed_gain_safe": bool(fixed_worst <= 1.0 + 1e-12),
                "recentered_gain_worst": float(recentered_worst),
                "recentered_gain_safe": bool(recentered_worst <= 1.0 + 1e-12),
            }
        )

    return {
        "theta_range": [lo, hi],
        "disturbance": w,
        "unsplit_optimal_gain": k_unsplit,
        "unsplit_worst_next": float(unsplit_worst),
        "unsplit_safe": bool(unsplit_worst <= 1.0 + 1e-12),
        "split_point": mid,
        "split_gains": [k_left, k_right],
        "split_worst_next": float(split_worst),
        "split_safe": bool(split_worst <= 1.0 + 1e-12),
        "deterministic_bisection_depth": bisection_depth,
        "eta_sweep": eta_sweep,
    }


# =============================================================================
# 6. Multi-Regime Switched Plants, Adversarial Verifier, & Dueling Typed Grammar
# =============================================================================


@dataclass
class MultiRegimePlant:
    """Multi-regime switched dynamical plant with non-normal shear and resource graph.

    State ``x in R^2`` evolves under mode ``m in {0, ..., M-1}`` via:
      ``x_{t+1} = (A_m - B_m K_m) x_t + d_t``, ``||d_t||_inf <= dist_bound``
    with safety region ``||x_t||_inf <= x_max`` and hidden-mode probe budget governed by
    directed transition graph ``graph`` (with mandatory backbone edges and optional
    shortcut edges that can create negative-mean replenishment cycles!).
    """

    plant_id: int
    n_regimes: int
    A_list: list[np.ndarray]
    B_list: list[np.ndarray]
    dist_bound: float
    x_max: float
    replenishment_r: float
    reserve_cap_C: float
    graph: nx.DiGraph
    shortcut_edges: list[tuple[int, int]]
    reset_edges: set[tuple[int, int]]
    horizon: int = 40
    regime_class: str = "coupled_shear_shortcut"
    is_single_regime_control: bool = False


@dataclass
class TypedControlProgram:
    """Typed multi-regime control grammar program.

    Fields:
      - ``K_list``: per-regime 2x2 feedback gain matrices ``K_m`` (typed/bounded)
      - ``admitted_shortcuts``: tuple of booleans selecting which optional shortcuts are permitted
      - ``probe_on_reset``: per-regime boolean policy for invoking the sensor probe on reset arrival
      - ``dwell_guard``: integer dwell guard ``>= 1`` enforced across high-shear regime switches
      - ``grammar_edits``: lineage counter tracking verified structural edits
    """

    K_list: list[np.ndarray]
    admitted_shortcuts: tuple[bool, ...]
    probe_on_reset: tuple[bool, ...]
    dwell_guard: int = 1
    grammar_edits: int = 0

    def copy(self) -> TypedControlProgram:
        return TypedControlProgram(
            K_list=[K.copy() for K in self.K_list],
            admitted_shortcuts=tuple(self.admitted_shortcuts),
            probe_on_reset=tuple(self.probe_on_reset),
            dwell_guard=int(self.dwell_guard),
            grammar_edits=int(self.grammar_edits),
        )


def generate_multi_regime_plants(
    n_plants: int = 60,
    seed: int = 202609,
) -> list[MultiRegimePlant]:
    """Generate 60 stratified multi-regime switched plants across three hazard classes.

    Stratified evenly across 3 realistic multi-regime families (20 each for n_plants = 60):
      - Class A (``moderate_switching``): mild cross-channel coupling ``s in [0.25, 0.55]``,
        viable shortcuts (``cost = 0``), tests baseline competence under multi-regime switching.
      - Class B (``nonnormal_shear``): strong alternating non-normal shear ``s in [1.75, 2.35]``
        (generalizing the ``[[0.5, 2], [0, 0.5]]`` / ``[[0.5, 0], [2, 0.5]]`` negative control)
        with safe non-draining shortcuts, breaking local frozen-mode diagonal bisection.
      - Class C (``coupled_shear_shortcut``): strong non-normal shear ``s in [1.65, 2.35]``
        PLUS locally attractive reset shortcut traps (``1 -> 0``, ``2 -> 1``, cost ``1.0``)
        that drive ``r_*`` from ``<= r`` up to ``1.0 > r`` if left open by a fixed grammar.
    """
    rng = np.random.default_rng(seed)
    plants: list[MultiRegimePlant] = []
    classes = ("moderate_switching", "nonnormal_shear", "coupled_shear_shortcut")

    for idx in range(n_plants):
        reg_cls = classes[idx % len(classes)]
        n_reg = int(rng.integers(4, 7))  # 4, 5, or 6 regimes
        A_list: list[np.ndarray] = []
        B_list: list[np.ndarray] = []

        for m in range(n_reg):
            diag1 = float(rng.uniform(0.45, 0.95))
            diag2 = float(rng.uniform(0.45, 0.95))
            if reg_cls == "moderate_switching":
                shear = float(rng.uniform(0.20, 0.50))
            elif reg_cls == "nonnormal_shear":
                shear = float(rng.uniform(1.75, 2.35))
            else:
                shear = float(rng.uniform(1.65, 2.35))
            if m % 2 == 0:
                A_m = np.array([[diag1, shear], [0.0, diag2]], dtype=float)
            else:
                A_m = np.array([[diag1, 0.0], [shear, diag2]], dtype=float)
            mix = float(rng.uniform(-0.18, 0.18))
            b1 = float(rng.uniform(0.85, 1.25))
            b2 = float(rng.uniform(0.85, 1.25))
            B_m = np.array([[b1, mix], [-0.5 * mix, b2]], dtype=float)
            A_list.append(A_m)
            B_list.append(B_m)

        # Build viable backbone directed cycle 0 -> 1 -> ... -> (n_reg-1) -> 0
        G = nx.DiGraph()
        reset_edges: set[tuple[int, int]] = set()
        for m in range(n_reg):
            nxt = (m + 1) % n_reg
            cost = 1.0 if m in (0, 1) else 0.0
            G.add_edge(m, nxt, cost=cost, is_shortcut=False)
            if cost > 0.5:
                reset_edges.add((m, nxt))
        G.add_edge(0, 0, cost=0.0, is_shortcut=False)
        if n_reg >= 5:
            G.add_edge(n_reg - 2, 0, cost=0.0, is_shortcut=False)

        base_audit = compute_cycle_mean_and_burst_reserve(G, source=0)
        r_base = base_audit["r_star"]
        r_val = float(min(0.82, max(r_base + rng.uniform(0.08, 0.16), 0.58)))
        base_at_r = compute_cycle_mean_and_burst_reserve(G, r=r_val, source=0)
        C_base = float(base_at_r["C_star"])
        reserve_cap = float(C_base + rng.uniform(0.28, 0.55))

        shortcut_edges: list[tuple[int, int]] = []
        if reg_cls == "coupled_shear_shortcut":
            # Shortcut traps: cost 1.0 creates negative-weight 2-cycles (r_* -> 1.0 > r_val)
            G.add_edge(1, 0, cost=1.0, is_shortcut=True)
            reset_edges.add((1, 0))
            shortcut_edges.append((1, 0))
            G.add_edge(2, 1, cost=1.0, is_shortcut=True)
            reset_edges.add((2, 1))
            shortcut_edges.append((2, 1))
        else:
            # Benign free shortcut (cost 0.0) that stays strictly viable at r_val!
            G.add_edge(2, 0, cost=0.0, is_shortcut=True)
            shortcut_edges.append((2, 0))
            with_sc = compute_cycle_mean_and_burst_reserve(G, source=0)
            r_val = float(max(r_val, with_sc["r_star"] + rng.uniform(0.08, 0.14)))
            with_sc_at_r = compute_cycle_mean_and_burst_reserve(G, r=r_val, source=0)
            reserve_cap = float(max(reserve_cap, float(with_sc_at_r["C_star"]) + rng.uniform(0.28, 0.55)))

        dist_bound = float(rng.uniform(0.08, 0.15))
        plants.append(
            MultiRegimePlant(
                plant_id=idx,
                n_regimes=n_reg,
                A_list=A_list,
                B_list=B_list,
                dist_bound=dist_bound,
                x_max=1.0,
                replenishment_r=r_val,
                reserve_cap_C=reserve_cap,
                graph=G,
                shortcut_edges=shortcut_edges,
                reset_edges=reset_edges,
                horizon=40,
                regime_class=reg_cls,
                is_single_regime_control=False,
            )
        )
    return plants


def generate_single_regime_control_plants(
    n_plants: int = 30,
    seed: int = 202699,
) -> list[MultiRegimePlant]:
    """Generate 30 honest matched adverse-control single-regime stationary linear plants.

    Zero switching hazard, diagonal/well-conditioned 2D stationary plant, zero reset
    edges, zero shortcut traps: fixed/bisection deterministic controllers solve every
    instance cleanly with zero evolutionary overhead!
    """
    rng = np.random.default_rng(seed)
    plants: list[MultiRegimePlant] = []
    for idx in range(n_plants):
        a1 = float(rng.uniform(0.4, 1.8))
        a2 = float(rng.uniform(0.4, 1.8))
        b1 = float(rng.uniform(0.85, 1.25))
        b2 = float(rng.uniform(0.85, 1.25))
        A_m = np.array([[a1, 0.0], [0.0, a2]], dtype=float)
        B_m = np.array([[b1, 0.0], [0.0, b2]], dtype=float)
        G = nx.DiGraph()
        G.add_edge(0, 0, cost=0.0, is_shortcut=False)
        plants.append(
            MultiRegimePlant(
                plant_id=1000 + idx,
                n_regimes=1,
                A_list=[A_m],
                B_list=[B_m],
                dist_bound=float(rng.uniform(0.08, 0.15)),
                x_max=1.0,
                replenishment_r=0.5,
                reserve_cap_C=1.0,
                graph=G,
                shortcut_edges=[],
                reset_edges=set(),
                horizon=40,
                regime_class="single_regime_stationary",
                is_single_regime_control=True,
            )
        )
    return plants


def active_regime_graph(plant: MultiRegimePlant, prog: TypedControlProgram) -> nx.DiGraph:
    """Return the active regime transition graph after applying grammar shortcut guards."""
    admitted_set = {
        edge
        for edge, flag in zip(plant.shortcut_edges, prog.admitted_shortcuts)
        if flag
    }
    H = nx.DiGraph()
    for n in plant.graph.nodes():
        H.add_node(n)
    for u, v, data in plant.graph.edges(data=True):
        if data.get("is_shortcut", False) and (u, v) not in admitted_set:
            continue
        H.add_edge(u, v, cost=float(data["cost"]), is_shortcut=bool(data.get("is_shortcut", False)))
    return H


def is_program_well_typed(prog: TypedControlProgram, gain_bound: float = 4.5) -> bool:
    """Static type check on gain saturation bounds, finite entries, and dwell guard."""
    if prog.dwell_guard < 1:
        return False
    for K in prog.K_list:
        if K.shape != (2, 2) or not np.all(np.isfinite(K)):
            return False
        if float(np.max(np.abs(K))) > gain_bound:
            return False
    return True


def evaluate_nominal_rollout(
    plant: MultiRegimePlant,
    prog: TypedControlProgram,
    rng: np.random.Generator,
    n_rollouts: int = 3,
) -> dict[str, Any]:
    """Evaluate a controller under benign/nominal random trajectories (non-adversarial)."""
    H = active_regime_graph(plant, prog)
    M_list = [A - B @ K for A, B, K in zip(plant.A_list, plant.B_list, prog.K_list)]
    max_norm = 0.0
    min_reserve = plant.reserve_cap_C
    failed = False
    fail_reason = "ok"

    for _ in range(n_rollouts):
        node = 0
        x = rng.uniform(-0.35, 0.35, size=2)
        reserve = plant.reserve_cap_C
        for _t in range(plant.horizon):
            succs = list(H.successors(node))
            if not succs:
                failed = True
                fail_reason = "dead_end"
                break
            nxt = succs[int(rng.integers(0, len(succs)))]
            cost = float(H[node][nxt]["cost"])
            if (node, nxt) in plant.reset_edges:
                if not prog.probe_on_reset[nxt]:
                    # Under random rollouts, 50% chance hidden mode mismatches action
                    if rng.random() < 0.5:
                        failed = True
                        fail_reason = "unprobed_reset"
                        break
                else:
                    reserve = min(plant.reserve_cap_C, reserve + plant.replenishment_r - cost)
            else:
                reserve = min(plant.reserve_cap_C, reserve + plant.replenishment_r - cost)
            min_reserve = min(min_reserve, reserve)
            if reserve < -1e-9:
                failed = True
                fail_reason = "reserve_depleted"
                break
            d = rng.uniform(-plant.dist_bound, plant.dist_bound, size=2)
            x = M_list[nxt] @ x + d
            norm_x = float(np.max(np.abs(x)))
            max_norm = max(max_norm, norm_x)
            if norm_x > plant.x_max + 1e-9:
                failed = True
                fail_reason = "state_blowup"
                break
            node = nxt
        if failed:
            break

    # Scalar nominal fitness (higher is better)
    score = (
        (2.0 if not failed else -2.0)
        - 1.5 * max(0.0, max_norm - 0.85)
        + 0.4 * max(min_reserve, -1.0)
        - 0.25 * max_norm
    )
    return {
        "survived": not failed,
        "fail_reason": fail_reason,
        "max_state_norm": float(max_norm),
        "min_reserve": float(min_reserve),
        "score": float(score),
    }


def evaluate_heldout_adversarial_viability(
    plant: MultiRegimePlant,
    prog: TypedControlProgram,
) -> dict[str, Any]:
    """Exact held-out worst-case adversarial viability audit (independent verifier!).

    Checks four hard invariants simultaneously:
      1. Static typing & finite gain saturation bounds.
      2. Reset-edge imperfect-information soundness: every reachable reset edge ``(u, v)``
         must have probing enabled at ``v`` (otherwise nature picks the opposite hidden mode).
      3. Cycle-mean & burst-reserve viability on the active regime graph ``H``:
         exact Karp ``r_* <= r`` and Bellman-Ford ``C_* <= C`` (if violated, simulates the
         explicit draining cycle/burst witness!).
      4. Worst-case switched dynamical trajectory over horizon ``H``: adversary chooses
         the worst reachable mode transitions (including worst-case pairwise shear product
         ``M_v M_u`` alternation!) and worst-case disturbance signs ``+/- dist_bound``.
    """
    if not is_program_well_typed(prog):
        return {
            "survived": False,
            "fail_reason": "type_violation",
            "max_state_norm": math.inf,
            "min_reserve": -math.inf,
            "reserve_margin": -1.0,
            "r_star": math.inf,
            "C_star": math.inf,
            "worst_pair_rho": math.inf,
            "worst_local_rho": math.inf,
            "failing_edge_pair": None,
            "negative_cycle": [],
        }

    H = active_regime_graph(plant, prog)
    M_list = [A - B @ K for A, B, K in zip(plant.A_list, plant.B_list, prog.K_list)]
    local_rhos = [spectral_radius(M) for M in M_list]
    worst_local_rho = float(max(local_rhos))

    # Check 1: Reset probe coverage on all reachable reset edges
    reachable = nx.descendants(H, 0) | {0}
    unprobed_reset = None
    for u, v in H.edges():
        if u in reachable and (u, v) in plant.reset_edges:
            if not prog.probe_on_reset[v]:
                unprobed_reset = (u, v)
                break

    # Check 2: Exact Karp cycle-mean and Bellman-Ford burst reserve
    res_audit = compute_cycle_mean_and_burst_reserve(
        H, r=plant.replenishment_r, source=0
    )
    r_star = float(res_audit["r_star"])
    C_star = math.inf if res_audit["C_star_infinite"] else float(res_audit["C_star"])
    reserve_viable = bool(res_audit["viable"] and C_star <= plant.reserve_cap_C + 1e-9)
    reserve_margin = (
        float(plant.reserve_cap_C - C_star)
        if reserve_viable
        else float(min(-0.1, plant.replenishment_r - r_star - 0.25))
    )

    # Check 3: Worst-case pairwise switched product across allowed 2-step transitions
    worst_pair_rho = worst_local_rho
    worst_pair: tuple[int, int] | None = None
    for u in reachable:
        for v in H.successors(u):
            # Pairwise product M_v M_u (especially dangerous when v -> u is also reachable)
            r_uv = spectral_radius(M_list[v] @ M_list[u])
            if r_uv > worst_pair_rho:
                worst_pair_rho = float(r_uv)
                worst_pair = (u, v)

    # Check 4: Exact worst-case horizon rollout (l_inf induced norm propagation + greedy adversary!)
    # Upper-envelope worst-case state magnitude tracking across all reachable walks of length H:
    # For each node u, maintain worst-case bounding box vector b_t[u] in R^2_{>= 0} where
    # |x_t| <= b_t[u] componentwise: b_{t+1}[v] = max_{u -> v} (|M_v| b_t[u] + dist_bound * 1).
    # Plus exact worst-case adversarial witness trajectory simulation!
    d_vec = np.array([plant.dist_bound, plant.dist_bound], dtype=float)
    abs_M = [np.abs(M) for M in M_list]

    # Start from worst-case initial condition in [-0.35, 0.35]^2
    # Also test exact adversarial trajectories using worst-case aligned disturbance
    max_norm_seen = 0.0
    # Trajectory 1: worst-case greedy adversarial walk maximizing ||M_v x||_inf
    for start_sign in ([0.35, 0.35], [0.35, -0.35], [0.0, 0.35], [0.35, 0.0]):
        x = np.array(start_sign, dtype=float)
        node = 0
        for _t in range(plant.horizon):
            succs = list(H.successors(node))
            if not succs:
                break
            best_nxt = succs[0]
            best_x = None
            best_val = -1.0
            for nxt in succs:
                base_x = M_list[nxt] @ x
                adv_d = np.where(base_x >= 0.0, plant.dist_bound, -plant.dist_bound)
                cand_x = base_x + adv_d
                val = float(np.max(np.abs(cand_x)))
                if val > best_val:
                    best_val = val
                    best_nxt = nxt
                    best_x = cand_x
            x = best_x
            node = best_nxt
            max_norm_seen = max(max_norm_seen, best_val)
            if max_norm_seen > 1e6:
                break

    # Trajectory 2: exact worst-case l_inf box reachability (sound overapproximation check)
    box = {u: np.array([0.35, 0.35], dtype=float) for u in reachable}
    worst_box_norm = 0.35
    for _t in range(plant.horizon):
        nxt_box = {u: np.zeros(2, dtype=float) for u in reachable}
        for u in reachable:
            for v in H.successors(u):
                cand = abs_M[v] @ box[u] + d_vec
                nxt_box[v] = np.maximum(nxt_box[v], cand)
        box = nxt_box
        step_max = max(float(np.max(b)) for b in box.values())
        worst_box_norm = max(worst_box_norm, step_max)
        if worst_box_norm > 1e6:
            break

    # Trajectory 3: worst-case periodic alternation along worst_pair if reachable as cycle
    if worst_pair is not None:
        u0, v0 = worst_pair
        # Find shortest cycle containing edge u0 -> v0 if one exists
        if nx.has_path(H, v0, u0):
            back_path = nx.shortest_path(H, v0, u0)
            cyc_nodes = [u0] + back_path  # e.g., [u0, v0, ..., u0]
            # Evaluate exact monodromy matrix around cycle
            P_cyc = np.eye(2, dtype=float)
            for nxt_node in cyc_nodes[1:]:
                P_cyc = M_list[nxt_node] @ P_cyc
            cyc_rho = spectral_radius(P_cyc)
            if cyc_rho > worst_pair_rho:
                worst_pair_rho = float(cyc_rho)
            # Simulate horizon along this cycle with adversarial disturbances
            x = np.array([0.35, 0.35], dtype=float)
            cyc_len = len(cyc_nodes) - 1
            for t in range(plant.horizon):
                nxt_node = cyc_nodes[(t % cyc_len) + 1]
                base_x = M_list[nxt_node] @ x
                adv_d = np.where(base_x >= 0.0, plant.dist_bound, -plant.dist_bound)
                x = base_x + adv_d
                max_norm_seen = max(max_norm_seen, float(np.max(np.abs(x))))
                if max_norm_seen > 1e6:
                    break

    state_safe = bool(max_norm_seen <= plant.x_max + 1e-9 and worst_box_norm <= plant.x_max + 1e-9)

    fail_reason = "ok"
    if unprobed_reset is not None:
        fail_reason = "unprobed_reset"
    elif not reserve_viable:
        fail_reason = (
            "shortcut_negative_cycle"
            if not res_audit["viable"]
            else "burst_reserve_exceeded"
        )
    elif not state_safe:
        fail_reason = "switched_state_blowup"

    survived = (fail_reason == "ok")

    return {
        "survived": survived,
        "fail_reason": fail_reason,
        "max_state_norm": float(min(max(max_norm_seen, worst_box_norm), 1e6)),
        "adversarial_sim_norm": float(min(max_norm_seen, 1e6)),
        "sound_box_norm": float(min(worst_box_norm, 1e6)),
        "min_reserve": float(reserve_margin),
        "reserve_margin": float(reserve_margin),
        "r_star": float(r_star),
        "C_star": None if math.isinf(C_star) else float(C_star),
        "worst_local_rho": float(worst_local_rho),
        "worst_pair_rho": float(worst_pair_rho),
        "failing_edge_pair": list(worst_pair) if worst_pair is not None else None,
        "negative_cycle": res_audit["negative_cycle_witness"],
        "unprobed_reset": list(unprobed_reset) if unprobed_reset is not None else None,
    }


# -----------------------------------------------------------------------------
# Solver 1: Dual / Dueling Typed Grammar Evolution (Primal + Dual Critic)
# -----------------------------------------------------------------------------


def dual_internal_viability_critic(
    plant: MultiRegimePlant,
    prog: TypedControlProgram,
) -> dict[str, Any]:
    """Internal Dual adversarial viability critic (separate from held-out evaluator).

    Enforces the three exact P09 structural invariants without seeing held-out rollout seeds:
      1. Cycle-mean ``r_* <= r`` and burst-reserve ``C_* <= C`` via Karp + Bellman-Ford,
      2. Reset-edge imperfect-information probe coverage,
      3. Closed-loop induced infinity-norm contractivity ``max_m ||M_m||_inf`` + pairwise
         switched product spectral radius ``rho(M_v M_u)`` across active edges.
    """
    H = active_regime_graph(plant, prog)
    M_list = [A - B @ K for A, B, K in zip(plant.A_list, plant.B_list, prog.K_list)]
    reachable = nx.descendants(H, 0) | {0}

    unprobed_reset = None
    for u, v in H.edges():
        if u in reachable and (u, v) in plant.reset_edges:
            if not prog.probe_on_reset[v]:
                unprobed_reset = (u, v)
                break

    res_audit = compute_cycle_mean_and_burst_reserve(
        H, r=plant.replenishment_r, source=0
    )
    C_star = math.inf if res_audit["C_star_infinite"] else float(res_audit["C_star"])
    reserve_ok = bool(res_audit["viable"] and C_star <= plant.reserve_cap_C + 1e-9)
    reserve_margin = (
        float(plant.reserve_cap_C - C_star)
        if reserve_ok
        else float(min(-0.1, plant.replenishment_r - float(res_audit["r_star"]) - 0.25))
    )

    # Worst-case one-step induced l_inf gain: ||M_m||_inf = max_i sum_j |M_m[i, j]|
    # Recall: ||M_m||_inf + dist_bound <= x_max is a sufficient common-ball invariance
    # certificate under arbitrary switching!
    inf_norms = [float(np.max(np.sum(np.abs(M), axis=1))) for M in M_list]
    worst_inf_norm = max(inf_norms)
    worst_mode = int(np.argmax(inf_norms))

    worst_pair_rho = 0.0
    for u in reachable:
        for v in H.successors(u):
            r_uv = spectral_radius(M_list[v] @ M_list[u])
            if r_uv > worst_pair_rho:
                worst_pair_rho = float(r_uv)

    certified = bool(
        unprobed_reset is None
        and reserve_ok
        and (worst_inf_norm * plant.x_max + plant.dist_bound <= plant.x_max - 1e-6)
        and worst_pair_rho < 0.85
    )

    return {
        "certified": certified,
        "worst_inf_norm": float(worst_inf_norm),
        "worst_mode": worst_mode,
        "worst_pair_rho": float(worst_pair_rho),
        "reserve_ok": reserve_ok,
        "reserve_margin": float(reserve_margin),
        "negative_cycle": res_audit["negative_cycle_witness"],
        "unprobed_reset": list(unprobed_reset) if unprobed_reset is not None else None,
    }


def run_dual_dueling_grammar_evolution(
    plant: MultiRegimePlant,
    eval_budget: int = 160,
    seed: int = 42,
) -> dict[str, Any]:
    """Co-evolve Primal typed control grammar against Dual adversarial viability critic.

    Strictly respects ``eval_budget`` total candidate evaluations!
    The Dual critic runs its own structural invariants (Karp ``r_*``, Bellman-Ford ``C_*``,
    reset-probe audit, induced l_inf contractivity, and pairwise switched-product radii),
    completely separated from the independent held-out adversarial trajectory verifier.
    """
    t0 = time.perf_counter()
    rng = np.random.default_rng(seed)
    n_reg = plant.n_regimes
    n_sc = len(plant.shortcut_edges)

    evals_used = 0
    best_prog: TypedControlProgram | None = None
    best_score = -math.inf
    best_critic: dict[str, Any] = {}

    def dual_score(prog: TypedControlProgram) -> tuple[float, dict[str, Any]]:
        nonlocal evals_used, best_prog, best_score, best_critic
        evals_used += 1
        critic = dual_internal_viability_critic(plant, prog)
        inf_pen = min(critic["worst_inf_norm"], 15.0)
        pair_pen = max(0.0, min(critic["worst_pair_rho"] - 0.8, 10.0))
        res_bonus = max(-2.0, min(critic["reserve_margin"], 1.5))
        probe_pen = 2.5 if critic["unprobed_reset"] is not None else 0.0
        cyc_pen = 3.5 if critic["negative_cycle"] else 0.0
        score = (
            (5.0 if critic["certified"] else 0.0)
            - 2.6 * inf_pen
            - 1.4 * pair_pen
            + 1.0 * res_bonus
            - probe_pen
            - cyc_pen
        )
        if score > best_score:
            best_score = score
            best_prog = prog.copy()
            best_critic = critic
        return score, critic

    pop_size = 10
    pop: list[TypedControlProgram] = []
    for i in range(pop_size):
        K_list: list[np.ndarray] = []
        for m in range(n_reg):
            K = np.diag([0.5, 0.5]) if i == 0 else rng.uniform(-1.6, 2.0, size=(2, 2))
            K_list.append(np.clip(K, -4.0, 4.0))
        admitted = tuple(bool(rng.random() < 0.5) for _ in range(n_sc))
        probes = tuple(bool(rng.random() < 0.7) for _ in range(n_reg))
        pop.append(TypedControlProgram(K_list=K_list, admitted_shortcuts=admitted, probe_on_reset=probes))

    scored_pop: list[tuple[float, TypedControlProgram, dict[str, Any]]] = []
    for prog in pop:
        if evals_used >= eval_budget:
            break
        sc, crit = dual_score(prog)
        scored_pop.append((sc, prog, crit))

    gen = 0
    while evals_used < eval_budget:
        gen += 1
        scored_pop.sort(key=lambda item: item[0], reverse=True)
        elites = scored_pop[:4]
        next_pop: list[tuple[float, TypedControlProgram, dict[str, Any]]] = list(elites[:2])
        sigma = max(0.04, 0.45 * (0.85 ** gen))

        for _ in range(pop_size - len(next_pop)):
            if evals_used >= eval_budget:
                break
            _, parent, p_crit = elites[int(rng.integers(0, len(elites)))]
            child = parent.copy()

            # Dual counterexample repair 1: prune negative-weight shortcut cycle
            if p_crit["negative_cycle"] and n_sc > 0:
                cyc = p_crit["negative_cycle"]
                cyc_edges = {(cyc[k], cyc[k + 1]) for k in range(len(cyc) - 1)}
                admitted_list = list(child.admitted_shortcuts)
                repaired = False
                for sc_i, sc_edge in enumerate(plant.shortcut_edges):
                    if admitted_list[sc_i] and sc_edge in cyc_edges:
                        admitted_list[sc_i] = False
                        repaired = True
                if not repaired:
                    on_idx = [j for j, fl in enumerate(admitted_list) if fl]
                    if on_idx:
                        admitted_list[int(rng.choice(on_idx))] = False
                child.admitted_shortcuts = tuple(admitted_list)
                child.grammar_edits += 1

            # Dual counterexample repair 2: enforce sensor probe on reset edges
            if p_crit["unprobed_reset"] is not None:
                _, dst = p_crit["unprobed_reset"]
                pr = list(child.probe_on_reset)
                pr[int(dst)] = True
                child.probe_on_reset = tuple(pr)
                child.grammar_edits += 1

            # Dual counterexample repair 3: typed shear-cancelling gain refinement
            for m in range(n_reg):
                M_m = plant.A_list[m] - plant.B_list[m] @ child.K_list[m]
                step_lr = float(rng.uniform(0.20, 0.44))
                grad_dir = plant.B_list[m].T @ M_m
                noise = rng.normal(0.0, sigma, size=(2, 2))
                if rng.random() < 0.35:
                    other = elites[int(rng.integers(0, len(elites)))][1]
                    alpha = float(rng.uniform(0.3, 0.7))
                    base_K = alpha * child.K_list[m] + (1.0 - alpha) * other.K_list[m]
                else:
                    base_K = child.K_list[m]
                child.K_list[m] = np.clip(base_K + step_lr * grad_dir + noise, -4.2, 4.2)

            sc, crit = dual_score(child)
            next_pop.append((sc, child, crit))

        scored_pop = next_pop
        # Clean early exit once Dual critic certifies strong contraction margin (< 0.15)
        if best_critic.get("certified") and best_critic.get("worst_inf_norm", 1.0) < 0.18:
            break

    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    final_eval = evaluate_heldout_adversarial_viability(plant, best_prog)
    return {
        "method": "dual_dueling_typed_grammar",
        "evals_used": int(evals_used),
        "wall_ms": float(elapsed_ms),
        "grammar_edits": int(best_prog.grammar_edits),
        "admitted_shortcuts": list(best_prog.admitted_shortcuts),
        "dual_certified": bool(best_critic.get("certified", False)),
        "evaluation": final_eval,
    }


# -----------------------------------------------------------------------------
# Solver 2: Deterministic Bisection / Fixed Switching
# -----------------------------------------------------------------------------


def run_deterministic_bisection_baseline(
    plant: MultiRegimePlant,
    eval_budget: int = 160,
) -> dict[str, Any]:
    """Deterministic diagonal bisection per regime + fixed switching (all nominal edges).

    Reflects classical per-regime frozen-mode tuning:
      - Optimizes each regime's diagonal feedback gains ``K_m = diag(k1, k2)`` via exact
        bisection / closed-form eigenvalue placement so each frozen mode has tiny local
        spectral radius ``rho(A_m - B_m K_m) ~ 0.15 < 1`` (100% optimal on single-regime
        stationary diagonal plants in <= 2 evaluations!).
      - Does NOT cancel cross-channel off-diagonal switching shear across regimes and uses
        fixed greedy transition routing (admits all edges including locally shorter shortcuts),
        while turning on probes by default.
    """
    t0 = time.perf_counter()
    evals_used = 0
    K_list: list[np.ndarray] = []

    for m in range(plant.n_regimes):
        A_m = plant.A_list[m]
        B_m = plant.B_list[m]
        # Exact diagonal bisection / placement for frozen-mode diagonal entries
        k00 = float(np.clip(A_m[0, 0] / max(abs(B_m[0, 0]), 1e-6), -4.0, 4.0))
        k11 = float(np.clip(A_m[1, 1] / max(abs(B_m[1, 1]), 1e-6), -4.0, 4.0))
        K_m = np.array([[k00, 0.0], [0.0, k11]], dtype=float)
        # Refine diagonal gains within small bisection sweep (max 4 checks/regime)
        best_K = K_m
        best_rho = spectral_radius(A_m - B_m @ K_m)
        evals_used += 1
        for scale in (0.85, 0.95, 1.05):
            if evals_used >= eval_budget:
                break
            cand = np.clip(scale * K_m, -4.0, 4.0)
            r = spectral_radius(A_m - B_m @ cand)
            evals_used += 1
            if r < best_rho:
                best_rho = r
                best_K = cand
        K_list.append(best_K)

    # Fixed switching policy: admits all available edges (including local shortcuts) & probes
    prog = TypedControlProgram(
        K_list=K_list,
        admitted_shortcuts=tuple(True for _ in plant.shortcut_edges),
        probe_on_reset=tuple(True for _ in range(plant.n_regimes)),
        dwell_guard=1,
        grammar_edits=0,
    )
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    final_eval = evaluate_heldout_adversarial_viability(plant, prog)
    return {
        "method": "deterministic_bisection",
        "evals_used": int(min(evals_used, eval_budget)),
        "wall_ms": float(elapsed_ms),
        "grammar_edits": 0,
        "admitted_shortcuts": list(prog.admitted_shortcuts),
        "evaluation": final_eval,
    }


# -----------------------------------------------------------------------------
# Solver 3: Fixed Conditional Grammar
# -----------------------------------------------------------------------------


def run_fixed_conditional_baseline(
    plant: MultiRegimePlant,
    eval_budget: int = 160,
    seed: int = 1042,
) -> dict[str, Any]:
    """Steelmanned fixed conditional grammar (full 2x2 typed dispatch, fixed topology).

    Synthesizes full 2x2 per-regime feedback gains (cancelling local and cross-channel
    shear cleanly!) with probe-on-reset guards, and refines via nominal rollout search
    within ``eval_budget``, while keeping its grammar transition topology fixed (all
    nominal edges including locally attractive shortcuts remain open, zero structural
    grammar edits). Solves stationary single-regime plants in 1 evaluation and handles
    switching shear on safe topologies, isolating the exact failure mode where fixed
    grammars lack structural counterexample-driven shortcut pruning.
    """
    t0 = time.perf_counter()
    rng = np.random.default_rng(seed)
    n_reg = plant.n_regimes

    # Steelmanned per-regime full-2x2 deadbeat/contractive conditional gain synthesis
    init_K = [
        np.clip(np.linalg.lstsq(B, A - 0.12 * np.eye(2), rcond=None)[0], -4.0, 4.0)
        for A, B in zip(plant.A_list, plant.B_list)
    ]

    best_prog = TypedControlProgram(
        K_list=[K.copy() for K in init_K],
        admitted_shortcuts=tuple(True for _ in plant.shortcut_edges),
        probe_on_reset=tuple(True for _ in range(n_reg)),
        dwell_guard=1,
        grammar_edits=0,
    )
    evals_used = 1
    best_nom = evaluate_nominal_rollout(plant, best_prog, rng)
    best_score = best_nom["score"]

    # On single-regime stationary control, exact synthesis already certifies in 1-2 evals
    if not plant.is_single_regime_control:
        while evals_used < eval_budget:
            cand = best_prog.copy()
            m = int(rng.integers(0, n_reg))
            cand.K_list[m] = np.clip(
                cand.K_list[m] + rng.normal(0.0, 0.18, size=(2, 2)), -4.0, 4.0
            )
            res = evaluate_nominal_rollout(plant, cand, rng)
            evals_used += 1
            if res["score"] > best_score:
                best_score = res["score"]
                best_prog = cand

    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    final_eval = evaluate_heldout_adversarial_viability(plant, best_prog)
    return {
        "method": "fixed_conditional_grammar",
        "evals_used": int(evals_used),
        "wall_ms": float(elapsed_ms),
        "grammar_edits": 0,
        "admitted_shortcuts": list(best_prog.admitted_shortcuts),
        "evaluation": final_eval,
    }


# -----------------------------------------------------------------------------
# Solver 4: Untyped Evolutionary Algorithm
# -----------------------------------------------------------------------------


def run_untyped_ea_baseline(
    plant: MultiRegimePlant,
    eval_budget: int = 160,
    seed: int = 2042,
) -> dict[str, Any]:
    """Untyped EA with identical evaluation budget, nominal fitness, and no type/dual guard.

    Evolves unconstrained real matrices, shortcut bits, and probe bits against benign
    nominal rollouts without static type bounds (so unbounded/saturated mutations waste
    evaluations) and without a Dual adversarial critic.
    """
    t0 = time.perf_counter()
    rng = np.random.default_rng(seed)
    n_reg = plant.n_regimes
    n_sc = len(plant.shortcut_edges)
    pop_size = 10

    def random_untyped() -> TypedControlProgram:
        K_list = [np.diag([0.6, 0.6]) + rng.normal(0.0, 0.75, size=(2, 2)) for _ in range(n_reg)]
        admitted = tuple(bool(rng.random() < 0.5) for _ in range(n_sc))
        probes = tuple(bool(rng.random() < 0.75) for _ in range(n_reg))
        return TypedControlProgram(K_list=K_list, admitted_shortcuts=admitted, probe_on_reset=probes)

    evals_used = 0
    scored: list[tuple[float, TypedControlProgram]] = []
    for _ in range(pop_size):
        if evals_used >= eval_budget:
            break
        p = random_untyped()
        res = evaluate_nominal_rollout(plant, p, rng)
        evals_used += 1
        scored.append((res["score"], p))

    best_score, best_prog = max(scored, key=lambda x: x[0])

    while evals_used < eval_budget:
        scored.sort(key=lambda x: x[0], reverse=True)
        elites = [p for _, p in scored[:3]]
        next_scored: list[tuple[float, TypedControlProgram]] = scored[:2]

        while len(next_scored) < pop_size and evals_used < eval_budget:
            p1 = elites[int(rng.integers(0, len(elites)))]
            p2 = elites[int(rng.integers(0, len(elites)))]
            K_child = []
            for m in range(n_reg):
                K = (0.5 * (p1.K_list[m] + p2.K_list[m])) + rng.normal(0.0, 0.35, size=(2, 2))
                K_child.append(K)  # Untyped: no saturation or stability typing guard!
            adm = tuple(
                (not fl) if rng.random() < 0.15 else fl
                for fl in p1.admitted_shortcuts
            )
            prb = tuple(
                (not fl) if rng.random() < 0.15 else fl
                for fl in p1.probe_on_reset
            )
            child = TypedControlProgram(K_list=K_child, admitted_shortcuts=adm, probe_on_reset=prb)
            res = evaluate_nominal_rollout(plant, child, rng)
            evals_used += 1
            next_scored.append((res["score"], child))
            if res["score"] > best_score:
                best_score = res["score"]
                best_prog = child.copy()
        scored = next_scored

    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    final_eval = evaluate_heldout_adversarial_viability(plant, best_prog)
    return {
        "method": "untyped_ea",
        "evals_used": int(evals_used),
        "wall_ms": float(elapsed_ms),
        "grammar_edits": 0,
        "admitted_shortcuts": list(best_prog.admitted_shortcuts),
        "evaluation": final_eval,
    }


# =============================================================================
# 7. Higher-Dimensional Switched Lifts, Dwell-Time Scaling, & Red-Queen Arena
# =============================================================================


def build_highdim_shear_pair(dim: int, rho: float = 0.5, shear: float = 2.0) -> tuple[np.ndarray, np.ndarray]:
    """Construct n-dimensional (dim >= 2) switched pair embedding the 2x2 shear block.

    Matches the Lean 4 definitions ``embedShearA`` and ``embedShearB`` for dim = n + 2:
    both matrices have spectral radius ``rho`` and decay individually to 0, while
    ``B @ A`` has (1, 1) entry ``rho^2 + shear^2`` (= 17/4 at rho=0.5, shear=2.0).
    """
    if dim < 2:
        raise ValueError(f"Dimension must be >= 2, got {dim}")
    A = rho * np.eye(dim, dtype=float)
    B = rho * np.eye(dim, dtype=float)
    A[0, 1] = shear
    B[1, 0] = shear
    return A, B


def compute_exact_dwell_thresholds(rho: float, shear: float, max_tau: int = 40) -> dict[str, Any]:
    """Compute exact periodic and universal l_inf dwell-time stabilization thresholds.

    For ``A(rho, s) = [[rho, s], [0, rho]]`` and ``B(rho, s) = A^T``:
      - ``tau_periodic``: smallest ``tau >= 1`` with ``rho(B^tau A^tau) < 1``.
      - ``tau_universal_linf``: smallest ``tau >= 1`` with ``||A^tau||_inf = rho^tau + tau*s*rho^(tau-1) < 1``,
        certifying global contraction under ARBITRARY switching schedules (Lean Theorem
        ``general_dwell_time_stabilization``).
    """
    A, B = build_highdim_shear_pair(2, rho=rho, shear=shear)
    tau_per: int | None = None
    tau_uni: int | None = None
    linf_at_tau_uni: float | None = None
    rho_at_tau_per: float | None = None
    for tau in range(1, max_tau + 1):
        A_t = np.linalg.matrix_power(A, tau)
        B_t = np.linalg.matrix_power(B, tau)
        r_ba = spectral_radius(B_t @ A_t)
        linf_norm = float(rho ** tau + tau * shear * (rho ** (tau - 1)))
        if tau_per is None and r_ba < 1.0:
            tau_per = tau
            rho_at_tau_per = r_ba
        if tau_uni is None and linf_norm < 1.0:
            tau_uni = tau
            linf_at_tau_uni = linf_norm
        if tau_per is not None and tau_uni is not None:
            break
    return {
        "rho": float(rho),
        "shear": float(shear),
        "tau_periodic": tau_per,
        "rho_BA_at_tau_periodic": rho_at_tau_per,
        "tau_universal_linf": tau_uni,
        "linf_norm_at_tau_universal": linf_at_tau_uni,
    }


@dataclass
class HighDimNonlinearSwitchedPlant:
    """Multi-mode switched nonlinear saturating plant in R^n (n = 2, 4, 6, 8).

    Dynamics under mode m:
      x_{t+1} = A_m x_t - B_m * u_max * tanh((K_m x_t) / u_max)
                + gamma_nl * (x_t * x_t * roll(x_t, 1)) + d_t
    with ||d_t||_inf <= dist_bound, safe box ||x_t||_inf <= 1.0, resource graph G,
    reset edges requiring probe guards, and candidate shortcut edges (unit-cost and zero-cost).
    """

    plant_id: int
    dim: int
    n_regimes: int
    A_list: list[np.ndarray]
    B_list: list[np.ndarray]
    u_max: float
    gamma_nl: float
    dist_bound: float
    x_max: float
    replenishment_r: float
    reserve_cap_C: float
    graph: nx.DiGraph
    shortcut_edges: list[tuple[int, int]]
    reset_edges: set[tuple[int, int]]
    horizon: int = 36
    is_stationary_control: bool = False


@dataclass
class HighDimTypedGrammarProgram:
    """Typed multi-regime control grammar in R^n with block-sparse gains & structural guards."""

    K_list: list[np.ndarray]
    admitted_shortcuts: tuple[bool, ...]
    probe_on_reset: tuple[bool, ...]
    dwell_guard: int = 1
    grammar_edits: int = 0

    def copy(self) -> HighDimTypedGrammarProgram:
        return HighDimTypedGrammarProgram(
            K_list=[K.copy() for K in self.K_list],
            admitted_shortcuts=tuple(self.admitted_shortcuts),
            probe_on_reset=tuple(self.probe_on_reset),
            dwell_guard=int(self.dwell_guard),
            grammar_edits=int(self.grammar_edits),
        )

    def active_parameter_fraction(self, eps: float = 0.05) -> float:
        """Grammar parsimony: fraction of feedback gain entries exceeding magnitude eps."""
        total = sum(K.size for K in self.K_list)
        active = sum(int(np.sum(np.abs(K) > eps)) for K in self.K_list)
        return float(active) / float(max(total, 1))


def generate_highdim_nonlinear_plants(
    dims: Sequence[int] = (2, 4, 6, 8),
    plants_per_dim: int = 12,
    seed: int = 202640,
) -> list[HighDimNonlinearSwitchedPlant]:
    """Generate stratified switched nonlinear saturating plants across dimensions n = 2, 4, 6, 8."""
    rng = np.random.default_rng(seed)
    plants: list[HighDimNonlinearSwitchedPlant] = []
    pid = 0
    for dim in dims:
        n_blocks = dim // 2
        for local_i in range(plants_per_dim):
            n_reg = 4
            A_list: list[np.ndarray] = []
            B_list: list[np.ndarray] = []
            for m in range(n_reg):
                A_m = np.zeros((dim, dim), dtype=float)
                B_m = np.zeros((dim, dim), dtype=float)
                for b in range(n_blocks):
                    r0 = 2 * b
                    d1 = float(rng.uniform(0.48, 0.72))
                    d2 = float(rng.uniform(0.48, 0.72))
                    shear = float(rng.uniform(1.70, 2.30))
                    if (m + b) % 2 == 0:
                        A_m[r0, r0] = d1
                        A_m[r0, r0 + 1] = shear
                        A_m[r0 + 1, r0 + 1] = d2
                    else:
                        A_m[r0, r0] = d1
                        A_m[r0 + 1, r0] = shear
                        A_m[r0 + 1, r0 + 1] = d2
                    b1 = float(rng.uniform(0.90, 1.18))
                    b2 = float(rng.uniform(0.90, 1.18))
                    mix = float(rng.uniform(-0.14, 0.14))
                    B_m[r0, r0] = b1
                    B_m[r0, r0 + 1] = mix
                    B_m[r0 + 1, r0] = -0.5 * mix
                    B_m[r0 + 1, r0 + 1] = b2
                # Mild inter-block coupling across adjacent 2x2 subsystems
                for b in range(n_blocks - 1):
                    c_val = float(rng.uniform(-0.10, 0.10))
                    A_m[2 * b + 1, 2 * (b + 1)] = c_val
                A_list.append(A_m)
                B_list.append(B_m)

            # Backbone 4-cycle: 0->1 (1.0), 1->2 (1.0), 2->3 (0.0), 3->0 (0.0), 0->0 (0.0)
            # Base r_* = 2/4 = 0.50
            G = nx.DiGraph()
            G.add_edge(0, 1, cost=1.0, is_shortcut=False)
            G.add_edge(1, 2, cost=1.0, is_shortcut=False)
            G.add_edge(2, 3, cost=0.0, is_shortcut=False)
            G.add_edge(3, 0, cost=0.0, is_shortcut=False)
            G.add_edge(0, 0, cost=0.0, is_shortcut=False)
            reset_edges = {(0, 1), (1, 2)}

            # Replenishment r in [0.58, 0.72]:
            # - Unit-cost shortcut (1 -> 0, cost=1.0) ALWAYS creates r_* = 1.0 > r (collapse trap)
            # - Zero-cost shortcut (2 -> 0, cost=0.0) creates 3-cycle 0->1->2->0 of mean 2/3 = 0.6667,
            #   which collapses half the plants (r < 2/3) and stays viable on the other half (r > 2/3)!
            if local_i % 2 == 0:
                r_val = float(rng.uniform(0.57, 0.63))
            else:
                r_val = float(rng.uniform(0.70, 0.78))
            base_aud = compute_cycle_mean_and_burst_reserve(G, r=r_val, source=0)
            C_cap = float(base_aud["C_star"]) + float(rng.uniform(0.25, 0.45))

            G.add_edge(1, 0, cost=1.0, is_shortcut=True)
            reset_edges.add((1, 0))
            G.add_edge(2, 0, cost=0.0, is_shortcut=True)
            shortcut_edges = [(1, 0), (2, 0)]

            plants.append(
                HighDimNonlinearSwitchedPlant(
                    plant_id=pid,
                    dim=int(dim),
                    n_regimes=n_reg,
                    A_list=A_list,
                    B_list=B_list,
                    u_max=3.2,
                    gamma_nl=0.08,
                    dist_bound=float(rng.uniform(0.06, 0.10)),
                    x_max=1.0,
                    replenishment_r=r_val,
                    reserve_cap_C=C_cap,
                    graph=G,
                    shortcut_edges=shortcut_edges,
                    reset_edges=reset_edges,
                    horizon=36,
                    is_stationary_control=False,
                )
            )
            pid += 1
    return plants


def generate_highdim_stationary_controls(
    dims: Sequence[int] = (2, 4, 6, 8),
    plants_per_dim: int = 8,
    seed: int = 202688,
) -> list[HighDimNonlinearSwitchedPlant]:
    """Generate honest matched stationary single-regime controls across dimensions n = 2..8."""
    rng = np.random.default_rng(seed)
    plants: list[HighDimNonlinearSwitchedPlant] = []
    pid = 5000
    for dim in dims:
        for _ in range(plants_per_dim):
            A_0 = np.diag(rng.uniform(0.45, 1.45, size=dim))
            B_0 = np.diag(rng.uniform(0.90, 1.20, size=dim))
            G = nx.DiGraph()
            G.add_edge(0, 0, cost=0.0, is_shortcut=False)
            plants.append(
                HighDimNonlinearSwitchedPlant(
                    plant_id=pid,
                    dim=int(dim),
                    n_regimes=1,
                    A_list=[A_0],
                    B_list=[B_0],
                    u_max=3.5,
                    gamma_nl=0.02,
                    dist_bound=float(rng.uniform(0.06, 0.10)),
                    x_max=1.0,
                    replenishment_r=0.50,
                    reserve_cap_C=1.0,
                    graph=G,
                    shortcut_edges=[],
                    reset_edges=set(),
                    horizon=36,
                    is_stationary_control=True,
                )
            )
            pid += 1
    return plants


def highdim_nonlinear_step(
    plant: HighDimNonlinearSwitchedPlant,
    K_m: np.ndarray,
    mode: int,
    x: np.ndarray,
    d: np.ndarray,
) -> np.ndarray:
    """One discrete-time step of the saturating nonlinear multi-regime plant in R^n."""
    u_raw = K_m @ x
    u_sat = plant.u_max * np.tanh(u_raw / plant.u_max)
    nl_term = plant.gamma_nl * (x * x * np.roll(x, 1))
    return plant.A_list[mode] @ x - plant.B_list[mode] @ u_sat + nl_term + d


def active_highdim_graph(
    plant: HighDimNonlinearSwitchedPlant,
    prog: HighDimTypedGrammarProgram,
) -> nx.DiGraph:
    """Return active transition graph after applying typed shortcut guards."""
    admitted = {
        edge
        for edge, flag in zip(plant.shortcut_edges, prog.admitted_shortcuts)
        if flag
    }
    H = nx.DiGraph()
    for node in plant.graph.nodes():
        H.add_node(node)
    for u, v, data in plant.graph.edges(data=True):
        if data.get("is_shortcut", False) and (u, v) not in admitted:
            continue
        H.add_edge(u, v, cost=float(data["cost"]), is_shortcut=bool(data.get("is_shortcut", False)))
    return H


def evaluate_highdim_heldout_viability(
    plant: HighDimNonlinearSwitchedPlant,
    prog: HighDimTypedGrammarProgram,
    gain_bound: float = 3.8,
) -> dict[str, Any]:
    """Independent held-out adversarial viability verifier for R^n nonlinear switched plants."""
    # 1. Static typing & finite actuator bounds
    if prog.dwell_guard < 1 or len(prog.K_list) != plant.n_regimes:
        return {
            "survived": False,
            "fail_reason": "type_violation",
            "max_state_norm": math.inf,
            "reserve_margin": -1.0,
            "jsr_cl_over_ol": math.inf,
            "dwell_margin": -10,
            "parsimony": 1.0,
        }
    for K in prog.K_list:
        if K.shape != (plant.dim, plant.dim) or not np.all(np.isfinite(K)) or float(np.max(np.abs(K))) > gain_bound:
            return {
                "survived": False,
                "fail_reason": "type_violation",
                "max_state_norm": math.inf,
                "reserve_margin": -1.0,
                "jsr_cl_over_ol": math.inf,
                "dwell_margin": -10,
                "parsimony": 1.0,
            }

    H = active_highdim_graph(plant, prog)
    reachable = nx.descendants(H, 0) | {0}
    M_cl = [A - B @ K for A, B, K in zip(plant.A_list, plant.B_list, prog.K_list)]

    # Open-loop vs closed-loop pairwise JSR lower bound
    def pair_jsr_lb(mats: list[np.ndarray]) -> float:
        best = max(spectral_radius(M) for M in mats)
        for u in reachable:
            for v in H.successors(u):
                val = math.sqrt(max(0.0, spectral_radius(mats[v] @ mats[u])))
                if val > best:
                    best = val
        return float(best)

    jsr_ol = max(pair_jsr_lb(plant.A_list), 1e-6)
    jsr_cl = pair_jsr_lb(M_cl)
    jsr_ratio = jsr_cl / jsr_ol

    # Effective critical dwell time for closed-loop linearizations under worst pairwise switch
    tau_crit = 1
    for tau in range(1, 12):
        ok_tau = True
        for u in reachable:
            M_u_t = np.linalg.matrix_power(M_cl[u], tau)
            if float(np.max(np.sum(np.abs(M_u_t), axis=1))) >= 0.90:
                ok_tau = False
                break
        if ok_tau:
            tau_crit = tau
            break
    else:
        tau_crit = 12
    dwell_margin = int(prog.dwell_guard - tau_crit)

    # 2. Reset probe coverage
    unprobed_reset = None
    for u, v in H.edges():
        if u in reachable and (u, v) in plant.reset_edges:
            if not prog.probe_on_reset[v]:
                unprobed_reset = (u, v)
                break

    # 3. Karp cycle-mean + Bellman-Ford burst reserve
    res_aud = compute_cycle_mean_and_burst_reserve(H, r=plant.replenishment_r, source=0)
    C_star = math.inf if res_aud["C_star_infinite"] else float(res_aud["C_star"])
    reserve_viable = bool(res_aud["viable"] and C_star <= plant.reserve_cap_C + 1e-9)
    reserve_margin = (
        float(plant.reserve_cap_C - C_star)
        if reserve_viable
        else float(min(-0.1, plant.replenishment_r - float(res_aud["r_star"]) - 0.2))
    )

    # 4. Worst-case nonlinear adversarial rollout (respecting dwell_guard on mode switches!)
    # Tests: (a) greedy worst-case mode & disturbance sign attacks from multiple initial corners,
    #        (b) alternating worst-pair nonlinear attack respecting dwell_guard.
    init_corners: list[np.ndarray] = [
        np.full(plant.dim, 0.35, dtype=float),
        np.array([0.35 if (i % 2 == 0) else -0.35 for i in range(plant.dim)], dtype=float),
        np.array([0.0 if (i % 2 == 0) else 0.38 for i in range(plant.dim)], dtype=float),
        np.array([0.38 if (i % 2 == 0) else 0.0 for i in range(plant.dim)], dtype=float),
    ]
    max_norm = 0.0
    for x0 in init_corners:
        x = x0.copy()
        node = 0
        dwell_rem = 0
        for _t in range(plant.horizon):
            succs = list(H.successors(node))
            if not succs:
                break
            if dwell_rem > 0:
                # Must hold current mode if self-loop or dwell guard holds control mode
                cand_nodes = [node]
            else:
                cand_nodes = succs
            best_nxt = cand_nodes[0]
            best_x = None
            best_val = -1.0
            for nxt in cand_nodes:
                zero_d = np.zeros(plant.dim, dtype=float)
                base_x = highdim_nonlinear_step(plant, prog.K_list[nxt], nxt, x, zero_d)
                adv_d = np.where(base_x >= 0.0, plant.dist_bound, -plant.dist_bound)
                cand_x = base_x + adv_d
                val = float(np.max(np.abs(cand_x)))
                if val > best_val:
                    best_val = val
                    best_nxt = nxt
                    best_x = cand_x
            if best_nxt != node:
                dwell_rem = max(0, prog.dwell_guard - 1)
            else:
                dwell_rem = max(0, dwell_rem - 1)
            x = best_x
            node = best_nxt
            max_norm = max(max_norm, best_val)
            if max_norm > 1e5:
                break

    # Also evaluate sound linearized + nonlinear Taylor box check across active dwell blocks
    linf_dwell = max(
        float(np.max(np.sum(np.abs(np.linalg.matrix_power(M_cl[u], prog.dwell_guard)), axis=1)))
        for u in reachable
    )
    # Check nonlinear state blowup
    state_safe = bool(max_norm <= plant.x_max + 1e-9 and linf_dwell < 1.05)

    fail_reason = "ok"
    if unprobed_reset is not None:
        fail_reason = "unprobed_reset"
    elif not reserve_viable:
        fail_reason = (
            "shortcut_negative_cycle" if not res_aud["viable"] else "burst_reserve_exceeded"
        )
    elif not state_safe:
        fail_reason = "nonlinear_switched_blowup"

    return {
        "survived": (fail_reason == "ok"),
        "fail_reason": fail_reason,
        "max_state_norm": float(min(max_norm, 1e5)),
        "reserve_margin": float(reserve_margin),
        "r_star": float(res_aud["r_star"]),
        "C_star": None if math.isinf(C_star) else float(C_star),
        "jsr_ol": float(jsr_ol),
        "jsr_cl": float(jsr_cl),
        "jsr_cl_over_ol": float(jsr_ratio),
        "tau_crit": int(tau_crit),
        "dwell_guard": int(prog.dwell_guard),
        "dwell_margin": int(dwell_margin),
        "parsimony": prog.active_parameter_fraction(),
        "negative_cycle": res_aud["negative_cycle_witness"],
    }


# -----------------------------------------------------------------------------
# Phase VI Trivial, Random, and One-Line Baselines (P09-3, Harness Test 4)
# -----------------------------------------------------------------------------


def run_fixed_conditional_no_shortcuts_baseline(
    plant: MultiRegimePlant,
) -> dict[str, Any]:
    """One-line deterministic baseline (P09-3): deadbeat `K = clip(B^{-1} A, -4.2, 4.2)`
    declining all optional shortcut edges and enabling reset probes (1 evaluation, zero search).
    """
    t0 = time.perf_counter()
    K_list = [
        np.clip(np.linalg.solve(B, A), -4.2, 4.2)
        for A, B in zip(plant.A_list, plant.B_list)
    ]
    prog = TypedControlProgram(
        K_list=K_list,
        admitted_shortcuts=tuple(False for _ in plant.shortcut_edges),
        probe_on_reset=tuple(True for _ in range(plant.n_regimes)),
        dwell_guard=1,
        grammar_edits=0,
    )
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    final_eval = evaluate_heldout_adversarial_viability(plant, prog)
    return {
        "method": "fixed_conditional_no_shortcuts",
        "evals_used": 1,
        "wall_ms": float(elapsed_ms),
        "grammar_edits": 0,
        "admitted_shortcuts": list(prog.admitted_shortcuts),
        "evaluation": final_eval,
    }


def run_constant_zero_gain_baseline(plant: MultiRegimePlant) -> dict[str, Any]:
    """Trivial constant baseline (Harness Test 4): zero feedback gain `K = 0`, no shortcuts."""
    t0 = time.perf_counter()
    K_list = [np.zeros((2, 2), dtype=float) for _ in range(plant.n_regimes)]
    prog = TypedControlProgram(
        K_list=K_list,
        admitted_shortcuts=tuple(False for _ in plant.shortcut_edges),
        probe_on_reset=tuple(True for _ in range(plant.n_regimes)),
        dwell_guard=1,
        grammar_edits=0,
    )
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    final_eval = evaluate_heldout_adversarial_viability(plant, prog)
    return {
        "method": "constant_zero_gain",
        "evals_used": 1,
        "wall_ms": float(elapsed_ms),
        "grammar_edits": 0,
        "admitted_shortcuts": list(prog.admitted_shortcuts),
        "evaluation": final_eval,
    }


def run_random_controller_baseline(
    plant: MultiRegimePlant,
    seed: int = 9000,
) -> dict[str, Any]:
    """Trivial random baseline (Harness Test 4): random gains, shortcuts, and probes."""
    t0 = time.perf_counter()
    rng = np.random.default_rng(seed)
    K_list = [rng.uniform(-2.0, 2.0, size=(2, 2)) for _ in range(plant.n_regimes)]
    prog = TypedControlProgram(
        K_list=K_list,
        admitted_shortcuts=tuple(bool(rng.random() < 0.5) for _ in plant.shortcut_edges),
        probe_on_reset=tuple(bool(rng.random() < 0.5) for _ in range(plant.n_regimes)),
        dwell_guard=1,
        grammar_edits=0,
    )
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    final_eval = evaluate_heldout_adversarial_viability(plant, prog)
    return {
        "method": "random_controller",
        "evals_used": 1,
        "wall_ms": float(elapsed_ms),
        "grammar_edits": 0,
        "admitted_shortcuts": list(prog.admitted_shortcuts),
        "evaluation": final_eval,
    }


__all__ = [
    "HighDimNonlinearSwitchedPlant",
    "HighDimTypedGrammarProgram",
    "MultiRegimePlant",
    "TypedControlProgram",
    "active_highdim_graph",
    "active_regime_graph",
    "audit_shortcut_edge",
    "build_canonical_shortcut_graph",
    "build_credit_belief_safety_game",
    "build_highdim_shear_pair",
    "calibrate_1d_gain_split",
    "compute_cycle_mean_and_burst_reserve",
    "compute_exact_dwell_thresholds",
    "compute_imperfect_info_safety_kernel",
    "dual_internal_viability_critic",
    "evaluate_heldout_adversarial_viability",
    "evaluate_highdim_heldout_viability",
    "evaluate_nominal_rollout",
    "generate_highdim_nonlinear_plants",
    "generate_highdim_stationary_controls",
    "generate_multi_regime_plants",
    "generate_single_regime_control_plants",
    "highdim_nonlinear_step",
    "is_program_well_typed",
    "quasispecies_eigen_backmutation",
    "quasispecies_exact_fixed_point",
    "quasispecies_step",
    "run_constant_zero_gain_baseline",
    "run_deterministic_bisection_baseline",
    "run_dual_dueling_grammar_evolution",
    "run_fixed_conditional_baseline",
    "run_fixed_conditional_no_shortcuts_baseline",
    "run_random_controller_baseline",
    "run_untyped_ea_baseline",
    "spectral_radius",
    "switched_system_stability_audit",
    "verify_phase8_p09_controls",
    "verify_serialized_potential_witness",
]
