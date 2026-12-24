"""Reusable computational engine for Wave 3 Paper P03:
Mortal Invariants and Survivable Failure in Evolving Formal Systems.

Provides exact numerical and combinatorial implementations paired with the
machine-checked Lean 4.36.0 theorems in `Noetarium.Semantics.MortalInvariants`
(ADR 0232):

1. Le Cam two-point total-variation testing lower bounds and exact common-mode
   redundancy floor curves (`le_cam_tv_bound`, `common_mode_failure_curve`).
2. Three-way witness evaluation separating pointwise survival `P_u`, common
   named witness `W_u`, and authorized witness `A_u` with explicit empty-fiber
   interception (`evaluate_three_way_witnesses`).
3. Exact Minimal-Obstruction Test-Selection MILP (`scipy.optimize.milp` via
   lazy inclusion-minimal obstruction cutting planes) for resolving invariant
   breaches, witness obstructions, and empty-fiber misspecification
   (`solve_minimal_obstruction_test_ilp`).
4. Active-Recovery Belief Dynamic Programming (`R_b(B)`):
   - Quantitative belief-grid Bellman DP trading off diagnostic probes,
     quarantine containment, and model-class expansion under misspecification
     (`solve_active_recovery_belief_dp`).
   - Exact finite belief-set uniform recovery DP `R_b(B)` with state-changing
     and destructive probes (`solve_exact_belief_set_recovery_dp`).
5. Quarantined Blast-Radius Membrane analysis and budgeted min-cut interface
   firewall synthesis on directed dependency graphs
   (`quarantine_membrane_blast_analysis`, `select_budgeted_quarantine_cut`).
"""

from __future__ import annotations

from collections import defaultdict, deque
from dataclasses import dataclass, field
from fractions import Fraction
from functools import lru_cache
import math
import pathlib
import re
from typing import Any, Callable, Iterable, Mapping, Sequence

import networkx as nx
import numpy as np
from scipy import sparse
from scipy.optimize import Bounds, LinearConstraint, milp
from scipy.sparse.linalg import eigsh
from scipy.special import betainc


BREACH_SENTINEL = "__BREACH_QUARANTINE__"


# ---------------------------------------------------------------------------
# 1. Le Cam TV Bound & Common-Mode Redundancy Floor
# ---------------------------------------------------------------------------

def le_cam_tv_bound(p0: Sequence[float], p1: Sequence[float]) -> dict[str, Any]:
    """Compute exact Le Cam two-point testing lower bound on finite laws (p0, p1).

    For any randomized test `0 <= phi(y) <= 1`, false-positive rate `alpha` and
    miss rate `beta` satisfy `alpha + beta >= 1 - TV(p0, p1)`, attained by the
    likelihood-ratio indicator `{y : p1(y) > p0(y)}`.
    """
    a0 = np.asarray(p0, dtype=float)
    a1 = np.asarray(p1, dtype=float)
    if a0.shape != a1.shape or a0.ndim != 1 or a0.size == 0:
        raise ValueError("p0 and p1 must be nonempty 1D probability vectors of equal length")
    if np.any(a0 < -1e-12) or np.any(a1 < -1e-12):
        raise ValueError("Probabilities must be nonnegative")
    if abs(float(np.sum(a0)) - 1.0) > 1e-8 or abs(float(np.sum(a1)) - 1.0) > 1e-8:
        raise ValueError("p0 and p1 must each sum to 1")

    tv = 0.5 * float(np.sum(np.abs(a0 - a1)))
    min_error_sum = max(0.0, 1.0 - tv)
    bayes_min_error = 0.5 * min_error_sum
    opt_alarm = (a1 > a0).astype(float)
    alpha_opt = float(np.dot(a0, opt_alarm))
    beta_opt = float(np.dot(a1, 1.0 - opt_alarm))
    return {
        "tv_distance": tv,
        "min_error_sum": min_error_sum,
        "bayes_min_error": bayes_min_error,
        "attained_alpha": alpha_opt,
        "attained_beta": beta_opt,
        "attained_error_sum": alpha_opt + beta_opt,
        "optimality_gap": abs((alpha_opt + beta_opt) - min_error_sum),
    }


def exact_binomial_majority_error(k: int, p_indep: float) -> float:
    """Exact strict-majority error probability for `k` independent binary channels."""
    if k < 1:
        raise ValueError("Replica count k must be >= 1")
    if not (0.0 <= p_indep <= 1.0):
        raise ValueError("p_indep must lie in [0, 1]")
    thresh = (k // 2) + 1  # strictly more than k / 2 replicas fail (2 * j > k)
    q = 1.0 - p_indep
    total = 0.0
    for j in range(thresh, k + 1):
        total += math.comb(k, j) * (p_indep ** j) * (q ** (k - j))
    return float(min(1.0, max(0.0, total)))


def common_mode_failure_curve(
    k_vals: Sequence[int],
    p_indep: float,
    p_common: float,
) -> dict[str, Any]:
    """Compute exact majority, all-fail, and Le Cam TV floor curves across replica counts.

    Model:
      - With probability `p_common`, a shared common-mode shock corrupts all `k`
        replicas identically (fail-silent mask forcing all outputs to `0`).
      - With probability `1 - p_common`, each of the `k` replicas fails
        independently with probability `p_indep`.

    Returns exact curves for:
      - `indep_majority_error`: strict majority error when `p_common = 0`.
      - `total_majority_error`: `p_common + (1 - p_common) * indep_majority_error`.
      - `indep_all_fail`: `p_indep ** k`.
      - `total_all_fail`: `p_common + (1 - p_common) * (p_indep ** k)`.
      - `le_cam_min_error_sum`: exact `1 - TV(P0, P1)` on the `k`-replica transcript.
      - `le_cam_floor`: irreducible common-mode floor `p_common`.
    """
    if not (0.0 <= p_indep <= 1.0):
        raise ValueError("p_indep must lie in [0, 1]")
    if not (0.0 <= p_common <= 1.0):
        raise ValueError("p_common must lie in [0, 1]")

    ks = [int(k) for k in k_vals]
    if any(k < 1 for k in ks):
        raise ValueError("All k values must be >= 1")

    rows: list[dict[str, float | int]] = []
    for k in ks:
        p_ind_maj = exact_binomial_majority_error(k, p_indep)
        p_tot_maj = p_common + (1.0 - p_common) * p_ind_maj
        p_ind_all = float(p_indep ** k)
        p_tot_all = p_common + (1.0 - p_common) * p_ind_all

        # Exact sufficient-statistic laws P0(S = s) and P1(S = s) for s = 0..k
        # Under H0 (healthy, true bit 0) vs H1 (breached, true bit 1), with
        # common-mode fail-silent shock forcing S = 0 under both H0 and H1.
        s_vals = np.arange(k + 1)
        binom_p0 = np.array(
            [math.comb(k, int(s)) * (p_indep ** int(s)) * ((1.0 - p_indep) ** (k - int(s))) for s in s_vals],
            dtype=float,
        )
        binom_p1 = binom_p0[::-1].copy()
        law0 = (1.0 - p_common) * binom_p0
        law1 = (1.0 - p_common) * binom_p1
        law0[0] += p_common
        law1[0] += p_common
        lc = le_cam_tv_bound(law0, law1)

        rows.append(
            {
                "k": k,
                "indep_majority_error": p_ind_maj,
                "total_majority_error": p_tot_maj,
                "indep_all_fail": p_ind_all,
                "total_all_fail": p_tot_all,
                "tv_distance": lc["tv_distance"],
                "le_cam_min_error_sum": lc["min_error_sum"],
                "le_cam_bayes_min_error": lc["bayes_min_error"],
                "excess_above_floor": p_tot_maj - p_common,
            }
        )

    return {
        "p_indep": float(p_indep),
        "p_common": float(p_common),
        "le_cam_floor": float(p_common),
        "k_vals": ks,
        "curves": rows,
        "all_above_floor": all(r["total_majority_error"] >= p_common - 1e-15 for r in rows),
        "all_le_cam_above_floor": all(r["le_cam_min_error_sum"] >= p_common - 1e-15 for r in rows),
    }


# ---------------------------------------------------------------------------
# 2. Three-Way Witness Evaluation (P_u, W_u, A_u)
# ---------------------------------------------------------------------------

def evaluate_three_way_witnesses(
    belief_states: Iterable[Any],
    valid_certs: Mapping[Any, Iterable[Any]] | Sequence[Iterable[Any]],
    authorized_certs: Mapping[Any, Iterable[Any]] | Sequence[Iterable[Any]] | None = None,
) -> dict[str, Any]:
    """Evaluate PointwiseSurvival (P_u), CommonWitness (W_u), and AuthorizedWitness (A_u).

    Explicitly intercepts empty belief sets (`len(B) == 0`) as `empty_fiber = True`
    instead of allowing vacuous universal quantification.
    """
    B = list(belief_states)
    if len(B) == 0:
        return {
            "empty_fiber": True,
            "belief_size": 0,
            "pointwise_survival": False,
            "common_witness": False,
            "authorized_witness": False,
            "common_witness_set": [],
            "authorized_witness_set": [],
            "action": "ESCALATE_EMPTY_FIBER",
        }

    def _get_set(container: Mapping[Any, Iterable[Any]] | Sequence[Iterable[Any]], s: Any) -> set[Any]:
        return set(container[s])

    c_sets = [_get_set(valid_certs, s) for s in B]
    if authorized_certs is None:
        g_sets = [set(cs) for cs in c_sets]
    else:
        g_sets = [_get_set(authorized_certs, s) for s in B]

    p_u = all(len(cs) > 0 for cs in c_sets)
    common_set = set.intersection(*c_sets)
    w_u = len(common_set) > 0

    auth_per_state = [cs & gs for cs, gs in zip(c_sets, g_sets)]
    auth_set = set.intersection(*auth_per_state)
    a_u = len(auth_set) > 0

    assert (not a_u) or w_u, "Invariant violation: A_u must imply W_u"
    assert (not w_u) or p_u, "Invariant violation: W_u must imply P_u"

    if a_u:
        action = "CERTIFY_AUTHORIZED"
    elif w_u:
        action = "HOLD_UNAUTHORIZED_WITNESS"
    elif p_u:
        action = "PROBE_RESOLVE_OBSTRUCTION"
    else:
        action = "BREACH_OR_QUARANTINE"

    return {
        "empty_fiber": False,
        "belief_size": len(B),
        "pointwise_survival": p_u,
        "common_witness": w_u,
        "authorized_witness": a_u,
        "common_witness_set": sorted(common_set, key=str),
        "authorized_witness_set": sorted(auth_set, key=str),
        "action": action,
    }


# ---------------------------------------------------------------------------
# 3. Exact Minimal-Obstruction Test-Selection MILP (scipy.optimize.milp)
# ---------------------------------------------------------------------------

def _extract_effective_decision_sets(
    hypotheses: Sequence[Any],
    authorized: Sequence[Iterable[Any]] | None = None,
    allow_breach_action: bool = True,
) -> tuple[list[frozenset[Any]], list[bool]]:
    """Normalize hypothesis certificates into effective decision sets per state."""
    eff_sets: list[frozenset[Any]] = []
    is_breached: list[bool] = []
    for idx, h in enumerate(hypotheses):
        if isinstance(h, Mapping):
            c_set = set(h.get("valid_certs", ()))
            if "authorized_certs" in h and h["authorized_certs"] is not None:
                c_set &= set(h["authorized_certs"])
        else:
            c_set = set(h)
        if authorized is not None:
            c_set &= set(authorized[idx])

        if len(c_set) == 0:
            is_breached.append(True)
            if allow_breach_action:
                eff_sets.append(frozenset([BREACH_SENTINEL]))
            else:
                eff_sets.append(frozenset())
        else:
            is_breached.append(False)
            eff_sets.append(frozenset(c_set))
    return eff_sets, is_breached


def _cell_common_decision(cell: Sequence[int], eff_sets: Sequence[frozenset[Any]]) -> frozenset[Any]:
    if not cell:
        return frozenset()
    inter = set(eff_sets[cell[0]])
    for s in cell[1:]:
        inter &= eff_sets[s]
        if not inter:
            return frozenset()
    return frozenset(inter)


def _shrink_to_minimal_obstruction(
    cell: Sequence[int],
    eff_sets: Sequence[frozenset[Any]],
) -> tuple[int, ...]:
    """Shrink an obstruction `cell` to an exact inclusion-minimal obstruction."""
    obs = list(cell)
    i = 0
    while i < len(obs):
        cand = obs[:i] + obs[i + 1 :]
        if len(cand) > 0 and len(_cell_common_decision(cand, eff_sets)) == 0:
            obs = cand
        else:
            i += 1
    return tuple(sorted(obs))


def solve_minimal_obstruction_test_ilp(
    hypotheses: Sequence[Any],
    tests: Sequence[Sequence[Any]] | np.ndarray,
    costs: Sequence[float],
    authorized: Sequence[Iterable[Any]] | None = None,
    allow_breach_action: bool = True,
    max_cutting_rounds: int = 200,
) -> dict[str, Any]:
    """Exact MILP (`scipy.optimize.milp`) for minimum-cost minimal-obstruction test selection.

    Implements Equation (3) via exact lazy inclusion-minimal obstruction cutting planes:
      min_{z in {0,1}^T} sum_j c_j z_j
      s.t. sum_{j : |o_j(O)| > 1} z_j >= 1  for every inclusion-minimal obstruction O subset B.

    Parameters
    ----------
    hypotheses : sequence of length m
        Each entry is either a set/iterable of surviving certificate IDs `C_u(s)`
        (empty set represents an invariant-breach state with no surviving certificate),
        or a dict `{"valid_certs": ..., "authorized_certs": ...}`.
    tests : array-like of shape (n_tests, m)
        Deterministic test outcomes `o_j(s)` for test `j` and hypothesis `s`.
    costs : sequence of length n_tests
        Nonnegative cost `c_j` of running test `j`.
    authorized : optional sequence of length m
        Optional governing authorization sets `G_u(s)` intersected with `C_u(s)`.
    allow_breach_action : bool, default True
        When True, breached states (`C_u(s) = empty`) share the terminal action
        `BREACH_QUARANTINE`, so tests must separate every breached state from every
        healthy state and separate every obstruction among healthy states. When False,
        any empty singleton immediately yields infeasibility (strict Eq. 3 witness-only).

    Returns
    -------
    dict with keys:
      `feasible`, `verified_optimal`, `selected_tests`, `total_cost`,
      `n_cutting_rounds`, `obstructions`, `max_obstruction_size`,
      `output_cells`, `cell_decisions`, `breached_states`, `status`.
    """
    m = len(hypotheses)
    tests_arr = [list(row) for row in tests]
    n_tests = len(tests_arr)
    cost_vec = np.asarray(costs, dtype=float)

    if m == 0:
        return {
            "feasible": False,
            "verified_optimal": False,
            "selected_tests": [],
            "total_cost": math.inf,
            "n_cutting_rounds": 0,
            "obstructions": [],
            "max_obstruction_size": 0,
            "output_cells": {},
            "cell_decisions": {},
            "breached_states": [],
            "status": "EMPTY_FIBER_INPUT",
        }
    if cost_vec.shape != (n_tests,):
        raise ValueError("costs length must match number of tests")
    if any(len(row) != m for row in tests_arr):
        raise ValueError("Every test row must have length equal to len(hypotheses)")
    if np.any(cost_vec < 0):
        raise ValueError("Test costs must be nonnegative")

    eff_sets, is_breached = _extract_effective_decision_sets(
        hypotheses, authorized=authorized, allow_breach_action=allow_breach_action
    )

    # Immediate check for unsplittable empty singletons (when allow_breach_action=False)
    for s in range(m):
        if len(eff_sets[s]) == 0:
            return {
                "feasible": False,
                "verified_optimal": True,
                "selected_tests": [],
                "total_cost": math.inf,
                "n_cutting_rounds": 0,
                "obstructions": [(s,)],
                "max_obstruction_size": 1,
                "output_cells": {},
                "cell_decisions": {},
                "breached_states": [i for i, b in enumerate(is_breached) if b],
                "status": "INFEASIBLE_EMPTY_SINGLETON",
            }

    def _partition_cells(sel: Sequence[int]) -> dict[tuple[Any, ...], list[int]]:
        cells: dict[tuple[Any, ...], list[int]] = defaultdict(list)
        for s in range(m):
            sig = tuple(tests_arr[j][s] for j in sel)
            cells[sig].append(s)
        return dict(cells)

    # Check global feasibility using all tests
    all_cells = _partition_cells(list(range(n_tests)))
    for cell in all_cells.values():
        if len(_cell_common_decision(cell, eff_sets)) == 0:
            obs = _shrink_to_minimal_obstruction(cell, eff_sets)
            return {
                "feasible": False,
                "verified_optimal": True,
                "selected_tests": [],
                "total_cost": math.inf,
                "n_cutting_rounds": 0,
                "obstructions": [obs],
                "max_obstruction_size": len(obs),
                "output_cells": {},
                "cell_decisions": {},
                "breached_states": [i for i, b in enumerate(is_breached) if b],
                "status": "INFEASIBLE_UNSPLITTABLE_OBSTRUCTION",
            }

    # Check if zero tests already suffice
    if len(_cell_common_decision(list(range(m)), eff_sets)) > 0:
        dec = sorted(_cell_common_decision(list(range(m)), eff_sets), key=str)
        return {
            "feasible": True,
            "verified_optimal": True,
            "selected_tests": [],
            "total_cost": 0.0,
            "n_cutting_rounds": 0,
            "obstructions": [],
            "max_obstruction_size": 0,
            "output_cells": {(): list(range(m))},
            "cell_decisions": {(): dec},
            "breached_states": [i for i, b in enumerate(is_breached) if b],
            "status": "OPTIMAL_ZERO_TESTS",
        }

    # Exact lazy cutting-plane MILP loop
    discovered_set: set[tuple[int, ...]] = set()
    discovered_list: list[tuple[int, ...]] = []
    constraint_rows: list[np.ndarray] = []

    def _add_obstruction(obs: tuple[int, ...]) -> bool:
        if obs in discovered_set:
            return False
        discovered_set.add(obs)
        discovered_list.append(obs)
        row = np.zeros(n_tests, dtype=float)
        for j in range(n_tests):
            first = tests_arr[j][obs[0]]
            if any(tests_arr[j][s] != first for s in obs[1:]):
                row[j] = 1.0
        constraint_rows.append(row)
        return True

    # Seed with minimal obstruction(s) extracted from the initial full set
    rem = list(range(m))
    while len(rem) > 0 and len(_cell_common_decision(rem, eff_sets)) == 0:
        obs = _shrink_to_minimal_obstruction(rem, eff_sets)
        _add_obstruction(obs)
        rem = [s for s in rem if s not in obs]

    integrality = np.ones(n_tests, dtype=int)
    bounds = Bounds(np.zeros(n_tests), np.ones(n_tests))

    selected: list[int] = []
    total_cost = 0.0
    rounds = 0

    for rounds in range(1, max_cutting_rounds + 1):
        A = np.vstack(constraint_rows)
        lb = np.ones(A.shape[0], dtype=float)
        ub = np.full(A.shape[0], np.inf, dtype=float)
        res = milp(
            c=cost_vec,
            integrality=integrality,
            bounds=bounds,
            constraints=LinearConstraint(A, lb, ub),
        )
        if not res.success or res.x is None:
            return {
                "feasible": False,
                "verified_optimal": False,
                "selected_tests": [],
                "total_cost": math.inf,
                "n_cutting_rounds": rounds,
                "obstructions": discovered_list,
                "max_obstruction_size": max((len(o) for o in discovered_list), default=0),
                "output_cells": {},
                "cell_decisions": {},
                "breached_states": [i for i, b in enumerate(is_breached) if b],
                "status": f"MILP_FAILED:{res.message}",
            }

        selected = [j for j in range(n_tests) if res.x[j] > 0.5]
        total_cost = float(np.sum(cost_vec[selected]))

        cells = _partition_cells(selected)
        added_any = False
        for cell in cells.values():
            rem_cell = list(cell)
            while len(rem_cell) > 0 and len(_cell_common_decision(rem_cell, eff_sets)) == 0:
                obs = _shrink_to_minimal_obstruction(rem_cell, eff_sets)
                if _add_obstruction(obs):
                    added_any = True
                obs_set = set(obs)
                rem_cell = [s for s in rem_cell if s not in obs_set]

        if not added_any:
            cell_decisions = {
                sig: sorted(_cell_common_decision(cell, eff_sets), key=str)
                for sig, cell in cells.items()
            }
            return {
                "feasible": True,
                "verified_optimal": True,
                "selected_tests": selected,
                "total_cost": total_cost,
                "n_cutting_rounds": rounds,
                "obstructions": discovered_list,
                "max_obstruction_size": max((len(o) for o in discovered_list), default=0),
                "output_cells": cells,
                "cell_decisions": cell_decisions,
                "breached_states": [i for i, b in enumerate(is_breached) if b],
                "status": "OPTIMAL",
            }

    raise RuntimeError(f"Minimal-obstruction cutting planes exceeded {max_cutting_rounds} rounds")


# ---------------------------------------------------------------------------
# 4. Active-Recovery Belief Dynamic Programming R_b(B)
# ---------------------------------------------------------------------------

def solve_active_recovery_belief_dp(
    belief_grid: Sequence[float] | np.ndarray,
    budget: int,
    p_misspec: float,
    *,
    probe_cost: float = 2.5,
    loss_silent_breach: float = 100.0,
    loss_misspec_deploy: float = 120.0,
    loss_quarantine_breach: float = 12.0,
    loss_quarantine_false_alarm: float = 22.0,
    loss_quarantine_misspec: float = 37.0,
    cost_expand_model: float = 20.0,
    expand_in_model_overhead: float = 6.0,
    obs_matrix: np.ndarray | None = None,
    allow_expand: bool = True,
    misspec_grid_points: int = 21,
) -> dict[str, Any]:
    """Bilinearly interpolated belief-grid Bellman DP approximation for Active-Recovery Value `R_b(B)`.

    Approximates the optimal recovery value `R_b(B) = -E[total_loss]` across
    remaining probe budgets `b = 0..budget` over the 3-regime belief simplex
    `(b_ok, b_breach, b_misspec)` by bilinear interpolation onto `(belief_grid, misspec_grid)`.
    For exact finite-horizon tree values (avoiding bilinear optimism bias on concave value
    surfaces), use `solve_active_recovery_exact_tree` or `audit_grid_dp_vs_exact_tree`.
      - `H_ok`: in-model and witness holds,
      - `H_breach`: in-model invariant breach,
      - `H_misspec`: out-of-model misspecification (empty-fiber regime).

    At each belief point and budget `b`, chooses the optimal action among:
      1. `certify` (release current witness; cost 0, risks silent breach / misspec),
      2. `quarantine` (contain blast radius; bounded loss, avoids catastrophic leak),
      3. `expand_model` (explicit empty-fiber / out-of-model escape; enabled if `allow_expand`),
      4. `probe` (if `b >= 1`, pay `probe_cost`, observe 3-way signal `{pass, fail, anomaly}`,
         apply exact Bayes update, and continue optimally with budget `b - 1`).

    Parameters
    ----------
    belief_grid : 1D array-like in [0, 1]
        Grid of conditional in-model breach probabilities `q = P(H_breach | in-model)`.
    budget : int
        Maximum number of sequential diagnostic probes (`>= 0`).
    p_misspec : float
        Target prior misspecification probability `P(H_misspec) in [0, 1]` at which
        the slice `value_slice[b, i]` and `policy_slice[b, i]` are extracted.

    Returns
    -------
    dict containing:
      - `belief_grid`, `misspec_grid`, `budget`, `p_misspec`,
      - `value_surface`: shape `(budget + 1, n_q, n_m)` exact `R_b(q, m)`,
      - `policy_surface`: shape `(budget + 1, n_q, n_m)` optimal action codes
        (`0=certify`, `1=quarantine`, `2=expand_model`, `3=probe`),
      - `value_slice`: shape `(budget + 1, n_q)` exact `R_b(B)` at `m = p_misspec`,
      - `policy_slice`: shape `(budget + 1, n_q)` optimal action names at `m = p_misspec`,
      - `action_names`, `monotone_in_budget`, `mean_value_by_budget`,
      - `value_at_prior(q, m, b)` helper summary for quick querying.
    """
    q_grid = np.sort(np.asarray(belief_grid, dtype=float))
    if q_grid.ndim != 1 or q_grid.size < 2:
        raise ValueError("belief_grid must be a 1D array with at least 2 points in [0, 1]")
    if q_grid[0] < -1e-12 or q_grid[-1] > 1.0 + 1e-12:
        raise ValueError("belief_grid entries must lie in [0, 1]")
    q_grid = np.clip(q_grid, 0.0, 1.0)
    if budget < 0:
        raise ValueError("budget must be >= 0")
    if not (0.0 <= p_misspec <= 1.0):
        raise ValueError("p_misspec must lie in [0, 1]")

    # Ensure p_misspec lies directly on the misspecification discretization grid
    m_base = np.linspace(0.0, 1.0, max(5, int(misspec_grid_points)))
    if not np.any(np.isclose(m_base, p_misspec, atol=1e-9)):
        m_grid = np.sort(np.append(m_base, float(p_misspec)))
    else:
        m_grid = m_base
    m_idx_target = int(np.argmin(np.abs(m_grid - p_misspec)))

    # Default 3x3 sensor likelihood matrix P(y | regime):
    # rows = (H_ok, H_breach, H_misspec), cols = (pass, fail, anomaly)
    if obs_matrix is None:
        O = np.array(
            [
                [0.88, 0.09, 0.03],  # H_ok
                [0.08, 0.87, 0.05],  # H_breach
                [0.12, 0.18, 0.70],  # H_misspec (triggers empty-fiber anomaly)
            ],
            dtype=float,
        )
    else:
        O = np.asarray(obs_matrix, dtype=float)
        if O.shape[0] != 3 or np.any(O < 0) or not np.allclose(O.sum(axis=1), 1.0, atol=1e-6):
            raise ValueError("obs_matrix must have shape (3, n_obs) with rows summing to 1")

    n_q = q_grid.size
    n_m = m_grid.size
    n_obs = O.shape[1]
    action_names = ["certify", "quarantine", "expand_model", "probe"]

    # Mesh of 3-regime belief vectors (b_ok, b_breach, b_misspec)
    Q, M = np.meshgrid(q_grid, m_grid, indexing="ij")  # shape (n_q, n_m)
    B_misspec = M
    B_breach = (1.0 - M) * Q
    B_ok = (1.0 - M) * (1.0 - Q)

    # Terminal expected values R_0 = -E[loss]
    V_cert = -(B_breach * loss_silent_breach + B_misspec * loss_misspec_deploy)
    V_quar = -(
        B_ok * loss_quarantine_false_alarm
        + B_breach * loss_quarantine_breach
        + B_misspec * loss_quarantine_misspec
    )
    if allow_expand:
        V_exp = -(cost_expand_model + (1.0 - B_misspec) * expand_in_model_overhead)
    else:
        V_exp = np.full((n_q, n_m), -1e12, dtype=float)

    term_stack = np.stack([V_cert, V_quar, V_exp], axis=0)  # (3, n_q, n_m)
    best_term_val = np.max(term_stack, axis=0)
    best_term_act = np.argmax(term_stack, axis=0).astype(int)

    # Precompute exact Bayesian posterior coordinates (q', m') and observation weights P(y | q, m)
    # plus bilinear interpolation indices and weights onto (q_grid, m_grid)
    obs_probs = np.zeros((n_obs, n_q, n_m), dtype=float)
    qi0 = np.zeros((n_obs, n_q, n_m), dtype=int)
    qi1 = np.zeros((n_obs, n_q, n_m), dtype=int)
    qw = np.zeros((n_obs, n_q, n_m), dtype=float)
    mi0 = np.zeros((n_obs, n_q, n_m), dtype=int)
    mi1 = np.zeros((n_obs, n_q, n_m), dtype=int)
    mw = np.zeros((n_obs, n_q, n_m), dtype=float)

    for y in range(n_obs):
        p_ok_y = B_ok * O[0, y]
        p_br_y = B_breach * O[1, y]
        p_ms_y = B_misspec * O[2, y]
        py = p_ok_y + p_br_y + p_ms_y
        obs_probs[y] = py
        safe_py = np.where(py > 1e-15, py, 1.0)
        post_ms = np.where(py > 1e-15, p_ms_y / safe_py, B_misspec)
        in_mod = p_ok_y + p_br_y
        post_q = np.where(in_mod > 1e-15, p_br_y / np.where(in_mod > 1e-15, in_mod, 1.0), Q)
        post_q = np.clip(post_q, q_grid[0], q_grid[-1])
        post_ms = np.clip(post_ms, m_grid[0], m_grid[-1])

        iq_hi = np.clip(np.searchsorted(q_grid, post_q, side="right"), 1, n_q - 1)
        iq_lo = iq_hi - 1
        dq = q_grid[iq_hi] - q_grid[iq_lo]
        wq = np.where(dq > 1e-15, (post_q - q_grid[iq_lo]) / np.where(dq > 1e-15, dq, 1.0), 0.0)

        im_hi = np.clip(np.searchsorted(m_grid, post_ms, side="right"), 1, n_m - 1)
        im_lo = im_hi - 1
        dm = m_grid[im_hi] - m_grid[im_lo]
        wm = np.where(dm > 1e-15, (post_ms - m_grid[im_lo]) / np.where(dm > 1e-15, dm, 1.0), 0.0)

        qi0[y], qi1[y], qw[y] = iq_lo, iq_hi, wq
        mi0[y], mi1[y], mw[y] = im_lo, im_hi, wm

    value_surface = np.zeros((budget + 1, n_q, n_m), dtype=float)
    policy_surface = np.zeros((budget + 1, n_q, n_m), dtype=int)
    value_surface[0] = best_term_val
    policy_surface[0] = best_term_act

    for b in range(1, budget + 1):
        prev = value_surface[b - 1]
        exp_next = np.zeros((n_q, n_m), dtype=float)
        for y in range(n_obs):
            v00 = prev[qi0[y], mi0[y]]
            v10 = prev[qi1[y], mi0[y]]
            v01 = prev[qi0[y], mi1[y]]
            v11 = prev[qi1[y], mi1[y]]
            interp_v = (
                (1.0 - qw[y]) * (1.0 - mw[y]) * v00
                + qw[y] * (1.0 - mw[y]) * v10
                + (1.0 - qw[y]) * mw[y] * v01
                + qw[y] * mw[y] * v11
            )
            exp_next += obs_probs[y] * interp_v
        V_probe = -probe_cost + exp_next

        # Tie-break conservatively in favor of terminal actions unless probe strictly improves
        probe_wins = V_probe > best_term_val + 1e-12
        value_surface[b] = np.where(probe_wins, V_probe, best_term_val)
        policy_surface[b] = np.where(probe_wins, 3, best_term_act)

    value_slice = value_surface[:, :, m_idx_target]
    policy_codes_slice = policy_surface[:, :, m_idx_target]
    policy_slice = [
        [action_names[int(code)] for code in policy_codes_slice[b]]
        for b in range(budget + 1)
    ]

    monotone = bool(np.all(np.diff(value_surface, axis=0) >= -1e-10))
    return {
        "belief_grid": q_grid.tolist(),
        "misspec_grid": m_grid.tolist(),
        "target_misspec_index": m_idx_target,
        "p_misspec": float(p_misspec),
        "budget": int(budget),
        "allow_expand": bool(allow_expand),
        "action_names": action_names,
        "value_surface": value_surface,
        "policy_surface": policy_surface,
        "value_slice": value_slice.tolist(),
        "policy_codes_slice": policy_codes_slice.tolist(),
        "policy_slice": policy_slice,
        "monotone_in_budget": monotone,
        "mean_value_by_budget": [float(np.mean(value_slice[b])) for b in range(budget + 1)],
        "obs_matrix": O.tolist(),
    }


def _to_exact_fraction_p03(val: Any) -> Fraction:
    if isinstance(val, Fraction):
        return val
    if isinstance(val, int):
        return Fraction(val)
    return Fraction(str(float(val)))


def _lcm_ints(vals: Iterable[int]) -> int:
    acc = 1
    for v in vals:
        acc = math.lcm(acc, abs(int(v))) if v else acc
    return acc


def solve_active_recovery_exact_tree(
    prior_weights: Sequence[Any],
    budget: int,
    *,
    probe_cost: Any = Fraction(5, 2),
    loss_silent_breach: Any = 100,
    loss_misspec_deploy: Any = 120,
    loss_quarantine_breach: Any = 12,
    loss_quarantine_false_alarm: Any = 22,
    loss_quarantine_misspec: Any = 37,
    cost_expand_model: Any = 20,
    expand_in_model_overhead: Any = 6,
    obs_matrix: Sequence[Sequence[Any]] | np.ndarray | None = None,
    allow_expand: bool = True,
) -> dict[str, Any]:
    """Exact rational finite-tree enumeration of the active-recovery Bellman recursion (Review X P03).

    Uses unnormalized integer belief masses `w = (w_ok, w_breach, w_misspec)` so Bayes
    denominators cancel via homogeneity:
      `J_0(w) = min_a (w . ell_a)`,
      `J_{b+1}(w) = min(J_0(w), c * ||w||_1 + sum_y J_b(w * O[:, y]))`.

    Returns exact rational (`fractions.Fraction`) optimal expected loss, optimal value `-loss`,
    per-action exact losses at the root, and the exact optimal first action.
    """
    if budget < 0:
        raise ValueError("budget must be >= 0")
    w_fracs = tuple(_to_exact_fraction_p03(x) for x in prior_weights)
    if len(w_fracs) != 3 or any(x < 0 for x in w_fracs) or sum(w_fracs) <= 0:
        raise ValueError("prior_weights must be 3 nonnegative numbers with positive sum")

    if obs_matrix is None:
        o_rows_f = (
            (Fraction(88, 100), Fraction(9, 100), Fraction(3, 100)),
            (Fraction(8, 100), Fraction(87, 100), Fraction(5, 100)),
            (Fraction(12, 100), Fraction(18, 100), Fraction(70, 100)),
        )
    else:
        o_rows_f = tuple(tuple(_to_exact_fraction_p03(x) for x in row) for row in obs_matrix)
        if len(o_rows_f) != 3 or any(sum(r) != 1 for r in o_rows_f):
            raise ValueError("obs_matrix must have 3 rows each summing exactly to 1")

    n_obs = len(o_rows_f[0])
    l_exp_in = _to_exact_fraction_p03(cost_expand_model) + _to_exact_fraction_p03(expand_in_model_overhead)
    loss_rows_f: list[tuple[Fraction, Fraction, Fraction]] = [
        (Fraction(0), _to_exact_fraction_p03(loss_silent_breach), _to_exact_fraction_p03(loss_misspec_deploy)),
        (
            _to_exact_fraction_p03(loss_quarantine_false_alarm),
            _to_exact_fraction_p03(loss_quarantine_breach),
            _to_exact_fraction_p03(loss_quarantine_misspec),
        ),
    ]
    if allow_expand:
        loss_rows_f.append((l_exp_in, l_exp_in, _to_exact_fraction_p03(cost_expand_model)))
    c_frac = _to_exact_fraction_p03(probe_cost)

    d_o = _lcm_ints(x.denominator for row in o_rows_f for x in row)
    d_l = _lcm_ints([c_frac.denominator] + [x.denominator for row in loss_rows_f for x in row])
    d_w = _lcm_ints(x.denominator for x in w_fracs)

    o_int = tuple(tuple(int(x * d_o) for x in row) for row in o_rows_f)
    l_int = tuple(tuple(int(x * d_l) for x in row) for row in loss_rows_f)
    c_int = int(c_frac * d_l)
    w_int = tuple(int(x * d_w) for x in w_fracs)

    action_names = ["certify", "quarantine", "expand_model", "probe"]

    def _choices(w: tuple[int, int, int], b: int, fn: Callable[[tuple[int, int, int], int], int]) -> dict[int, int]:
        do_b = d_o ** b
        out = {
            a: do_b * (w[0] * l_int[a][0] + w[1] * l_int[a][1] + w[2] * l_int[a][2])
            for a in range(len(l_int))
        }
        if b > 0:
            w_sum = w[0] + w[1] + w[2]
            probe_val = c_int * w_sum * do_b
            for y in range(n_obs):
                wy = (w[0] * o_int[0][y], w[1] * o_int[1][y], w[2] * o_int[2][y])
                if wy[0] + wy[1] + wy[2] > 0:
                    probe_val += fn(wy, b - 1)
            out[3] = probe_val
        return out

    @lru_cache(maxsize=None)
    def _opt(w: tuple[int, int, int], b: int) -> int:
        return min(_choices(w, b, _opt).values())

    root_choices = _choices(w_int, budget, _opt)
    best_code = min(root_choices, key=lambda a: (root_choices[a], a))
    scale_den = d_l * sum(w_int) * (d_o ** budget)
    opt_loss_q = Fraction(root_choices[best_code], scale_den)
    action_losses_q = {
        action_names[a]: Fraction(val, scale_den) for a, val in root_choices.items()
    }
    return {
        "budget": int(budget),
        "allow_expand": bool(allow_expand),
        "prior_weights_exact": [str(x) for x in w_fracs],
        "optimal_action_code": int(best_code),
        "optimal_action": action_names[int(best_code)],
        "optimal_loss_exact": f"{opt_loss_q.numerator}/{opt_loss_q.denominator}",
        "optimal_loss_float": float(opt_loss_q),
        "optimal_value_exact": f"{(-opt_loss_q).numerator}/{(-opt_loss_q).denominator}",
        "optimal_value_float": float(-opt_loss_q),
        "root_action_losses_exact": {
            k: f"{v.numerator}/{v.denominator}" for k, v in action_losses_q.items()
        },
        "root_action_losses_float": {k: float(v) for k, v in action_losses_q.items()},
    }


def audit_grid_dp_vs_exact_tree(
    grid_points: int = 21,
    budget: int = 4,
    m_slices: Sequence[float] = (0.0, 0.2, 0.5),
    *,
    probe_cost: Any = Fraction(5, 2),
    loss_silent_breach: Any = 100,
    loss_misspec_deploy: Any = 120,
    loss_quarantine_breach: Any = 12,
    loss_quarantine_false_alarm: Any = 22,
    loss_quarantine_misspec: Any = 37,
    cost_expand_model: Any = 20,
    expand_in_model_overhead: Any = 6,
    obs_matrix: Sequence[Sequence[Any]] | np.ndarray | None = None,
) -> dict[str, Any]:
    """Compare the bilinear grid DP (`solve_active_recovery_belief_dp`) against exact rational
    finite-tree enumeration (`J_b^*`) and exact tree evaluation of the deployed nearest-grid
    policy across all grid points, budgets `1..budget`, and fixed-`m` slices (Review X P03)."""
    g = int(grid_points)
    grid = np.linspace(0.0, 1.0, g)
    if obs_matrix is None:
        o_rows_f = (
            (Fraction(88, 100), Fraction(9, 100), Fraction(3, 100)),
            (Fraction(8, 100), Fraction(87, 100), Fraction(5, 100)),
            (Fraction(12, 100), Fraction(18, 100), Fraction(70, 100)),
        )
        o_arr = np.array([[float(x) for x in row] for row in o_rows_f], dtype=float)
    else:
        o_rows_f = tuple(tuple(_to_exact_fraction_p03(x) for x in row) for row in obs_matrix)
        o_arr = np.asarray(obs_matrix, dtype=float)

    n_obs = len(o_rows_f[0])
    l_exp_in = _to_exact_fraction_p03(cost_expand_model) + _to_exact_fraction_p03(expand_in_model_overhead)
    base_losses_f = [
        (Fraction(0), _to_exact_fraction_p03(loss_silent_breach), _to_exact_fraction_p03(loss_misspec_deploy)),
        (
            _to_exact_fraction_p03(loss_quarantine_false_alarm),
            _to_exact_fraction_p03(loss_quarantine_breach),
            _to_exact_fraction_p03(loss_quarantine_misspec),
        ),
        (l_exp_in, l_exp_in, _to_exact_fraction_p03(cost_expand_model)),
    ]
    c_frac = _to_exact_fraction_p03(probe_cost)
    d_o = _lcm_ints(x.denominator for row in o_rows_f for x in row)
    d_l = _lcm_ints([c_frac.denominator] + [x.denominator for row in base_losses_f for x in row])
    o_int = tuple(tuple(int(x * d_o) for x in row) for row in o_rows_f)
    l_int = tuple(tuple(int(x * d_l) for x in row) for row in base_losses_f)
    c_int = int(c_frac * d_l)
    action_names = ["certify", "quarantine", "expand_model", "probe"]

    def _choices(
        w: tuple[int, int, int],
        b: int,
        escape: bool,
        fn: Callable[[tuple[int, int, int], int, bool], int],
    ) -> dict[int, int]:
        do_b = d_o ** b
        n_term = 3 if escape else 2
        out = {
            a: do_b * (w[0] * l_int[a][0] + w[1] * l_int[a][1] + w[2] * l_int[a][2])
            for a in range(n_term)
        }
        if b > 0:
            w_sum = w[0] + w[1] + w[2]
            probe_val = c_int * w_sum * do_b
            for y in range(n_obs):
                wy = (w[0] * o_int[0][y], w[1] * o_int[1][y], w[2] * o_int[2][y])
                if wy[0] + wy[1] + wy[2] > 0:
                    probe_val += fn(wy, b - 1, escape)
            out[3] = probe_val
        return out

    @lru_cache(maxsize=None)
    def _opt(w: tuple[int, int, int], b: int, escape: bool) -> int:
        return min(_choices(w, b, escape, _opt).values())

    by_escape: dict[str, Any] = {}
    dp_by_escape: dict[bool, dict[str, Any]] = {}
    for esc in (True, False):
        dp_res = solve_active_recovery_belief_dp(
            grid,
            budget=budget,
            p_misspec=0.5,
            probe_cost=float(c_frac),
            loss_silent_breach=float(loss_silent_breach),
            loss_misspec_deploy=float(loss_misspec_deploy),
            loss_quarantine_breach=float(loss_quarantine_breach),
            loss_quarantine_false_alarm=float(loss_quarantine_false_alarm),
            loss_quarantine_misspec=float(loss_quarantine_misspec),
            cost_expand_model=float(cost_expand_model),
            expand_in_model_overhead=float(expand_in_model_overhead),
            obs_matrix=o_arr,
            allow_expand=esc,
            misspec_grid_points=g,
        )
        dp_by_escape[esc] = dp_res
        pol_surf = dp_res["policy_surface"]
        val_surf = dp_res["value_surface"]

        def _lookup(w: tuple[int, int, int], b: int) -> int:
            s = w[0] + w[1] + w[2]
            m_val = w[2] / s
            in_m = w[0] + w[1]
            q_val = (w[1] / in_m) if in_m > 0 else 0.5
            iq = int(np.argmin(np.abs(grid - q_val)))
            im = int(np.argmin(np.abs(grid - m_val)))
            return int(pol_surf[b, iq, im])

        @lru_cache(maxsize=None)
        def _deployed(w: tuple[int, int, int], b: int, escape_flag: bool) -> int:
            return _choices(w, b, escape_flag, _deployed)[_lookup(w, b)]

        # Evaluate at main prior (0.25, 0.25, 0.50) -> integer weights (1, 1, 2)
        prior_main = (1, 1, 2)
        scale_main = d_l * sum(prior_main) * (d_o ** budget)
        opt_main_q = Fraction(_opt(prior_main, budget, esc), scale_main)
        dep_main_q = Fraction(_deployed(prior_main, budget, esc), scale_main)
        est_main = float(-val_surf[budget, g // 2, g // 2])

        # Audit strictly suboptimal first actions across all (i, j, b)
        suboptimal_switches: list[dict[str, Any]] = []
        for i in range(g):
            for j in range(g):
                w_ij = ((g - 1 - i) * (g - 1 - j), i * (g - 1 - j), j * (g - 1))
                w_sum = sum(w_ij)
                for b in range(1, budget + 1):
                    chs = _choices(w_ij, b, esc, _opt)
                    act_grid = int(pol_surf[b, i, j])
                    best_val = min(chs.values())
                    if chs[act_grid] != best_val:
                        best_act = min(chs, key=lambda a: (chs[a], a))
                        sc = d_l * w_sum * (d_o ** b)
                        regret_q = Fraction(chs[act_grid] - best_val, sc)
                        suboptimal_switches.append({
                            "i_q": int(i),
                            "j_m": int(j),
                            "q": float(grid[i]),
                            "m": float(grid[j]),
                            "budget": int(b),
                            "grid_action": action_names[act_grid],
                            "exact_optimal_action": action_names[best_act],
                            "grid_estimated_loss": float(-val_surf[b, i, j]),
                            "exact_optimal_loss": float(Fraction(best_val, sc)),
                            "exact_grid_action_loss": float(Fraction(chs[act_grid], sc)),
                            "action_regret": float(regret_q),
                        })
        suboptimal_switches.sort(key=lambda r: -r["action_regret"])
        by_escape["with_escape" if esc else "no_escape"] = {
            "allow_expand": esc,
            "main_prior_025_025_050": {
                "grid_estimated_loss": est_main,
                "exact_optimal_loss_exact": f"{opt_main_q.numerator}/{opt_main_q.denominator}",
                "exact_optimal_loss": float(opt_main_q),
                "deployed_grid_policy_exact_loss_exact": f"{dep_main_q.numerator}/{dep_main_q.denominator}",
                "deployed_grid_policy_exact_loss": float(dep_main_q),
                "deployed_policy_exact_regret": float(dep_main_q - opt_main_q),
            },
            "strictly_suboptimal_first_action_count": len(suboptimal_switches),
            "max_action_regret": suboptimal_switches[0]["action_regret"] if suboptimal_switches else 0.0,
            "suboptimal_switches": suboptimal_switches,
        }

    # Exact rational mean values & escape gains across the g-point q-grid for each m in m_slices
    slice_gains: dict[str, Any] = {}
    for m_val in m_slices:
        m_q = _to_exact_fraction_p03(m_val)
        # Represent each (q_i, m) with exact integer weights
        exact_mean_by_esc: dict[bool, Fraction] = {}
        approx_mean_by_esc: dict[bool, float] = {}
        for esc in (True, False):
            vals_q: list[Fraction] = []
            for i in range(g):
                q_i = Fraction(i, g - 1)
                w_f = ((1 - m_q) * (1 - q_i), (1 - m_q) * q_i, m_q)
                dw = _lcm_ints(x.denominator for x in w_f)
                wi = tuple(int(x * dw) for x in w_f)
                sc = d_l * sum(wi) * (d_o ** budget)
                vals_q.append(-Fraction(_opt(wi, budget, esc), sc))
            exact_mean_by_esc[esc] = sum(vals_q, Fraction(0)) / Fraction(g)
            dp_s = solve_active_recovery_belief_dp(
                grid,
                budget=budget,
                p_misspec=float(m_val),
                probe_cost=float(c_frac),
                loss_silent_breach=float(loss_silent_breach),
                loss_misspec_deploy=float(loss_misspec_deploy),
                loss_quarantine_breach=float(loss_quarantine_breach),
                loss_quarantine_false_alarm=float(loss_quarantine_false_alarm),
                loss_quarantine_misspec=float(loss_quarantine_misspec),
                cost_expand_model=float(cost_expand_model),
                expand_in_model_overhead=float(expand_in_model_overhead),
                obs_matrix=o_arr,
                allow_expand=esc,
                misspec_grid_points=g,
            )
            approx_mean_by_esc[esc] = float(dp_s["mean_value_by_budget"][-1])

        exact_gain_q = exact_mean_by_esc[True] - exact_mean_by_esc[False]
        approx_gain = approx_mean_by_esc[True] - approx_mean_by_esc[False]
        slice_gains[f"{float(m_val):.1f}"] = {
            "p_misspec": float(m_val),
            "grid_approx_mean_value_with_escape": approx_mean_by_esc[True],
            "grid_approx_mean_value_no_escape": approx_mean_by_esc[False],
            "grid_approx_escape_gain": approx_gain,
            "exact_tree_mean_value_with_escape_exact": f"{exact_mean_by_esc[True].numerator}/{exact_mean_by_esc[True].denominator}",
            "exact_tree_mean_value_with_escape": float(exact_mean_by_esc[True]),
            "exact_tree_mean_value_no_escape_exact": f"{exact_mean_by_esc[False].numerator}/{exact_mean_by_esc[False].denominator}",
            "exact_tree_mean_value_no_escape": float(exact_mean_by_esc[False]),
            "exact_tree_escape_gain_exact": f"{exact_gain_q.numerator}/{exact_gain_q.denominator}",
            "exact_tree_escape_gain": float(exact_gain_q),
        }

    return {
        "grid_points": g,
        "budget": int(budget),
        "obs_matrix": o_arr.tolist(),
        "by_escape": by_escape,
        "slice_mean_escape_gains_at_budget": slice_gains,
    }


def audit_signature_cell_likelihoods(
    tests: Sequence[Sequence[int]],
    selected_tests: Sequence[int],
    output_cells: Mapping[tuple[int, ...], Sequence[int]],
    m_states: int,
    p_misspec_levels: Sequence[float] = (0.2, 0.5),
) -> dict[str, Any]:
    """Compute exact per-cell-size vs. pooled external posterior likelihoods (Review X P03).

    Under uniform in-model state prior (1/M) and uniform pre-edit external signature over
    `K = prod_{j in selected_tests} |alphabet_j|`:
      - Likelihood of a specific modeled cell of size `s`: `s / M` in-model, `1 / K` external.
      - Exact cell-size-conditioned external posterior at prior `pi`:
        `Pr(external | cell of size s) = (pi * M) / (pi * M + (1 - pi) * K * s)`.
      - Coarsened pooled-matching-cell posterior across all `C = len(output_cells)` occupied cells:
        `Pr(external | any matched cell) = (pi * C) / (pi * C + (1 - pi) * K)`.
      - Upper bound on full-signature collision-edit probability: `M / N`, where
        `N = prod_{all tests j} |alphabet_j|`.
    """
    M = int(m_states)
    K = 1
    for j in selected_tests:
        K *= len(set(tests[j]))
    N = 1
    for row in tests:
        N *= len(set(row))
    cell_sizes = sorted(len(c) for c in output_cells.values())
    n_cells = len(cell_sizes)
    unique_sizes = sorted(set(cell_sizes))

    by_prior: dict[str, Any] = {}
    for pm in p_misspec_levels:
        pi_q = _to_exact_fraction_p03(pm)
        pooled_q = (pi_q * n_cells) / (pi_q * n_cells + (1 - pi_q) * K)
        per_size: dict[str, dict[str, Any]] = {}
        for s in unique_sizes:
            post_q = (pi_q * M) / (pi_q * M + (1 - pi_q) * K * s)
            per_size[str(s)] = {
                "cell_size_s": int(s),
                "count_of_cells_with_size_s": int(sum(1 for cs in cell_sizes if cs == s)),
                "external_posterior_exact": f"{post_q.numerator}/{post_q.denominator}",
                "external_posterior_float": float(post_q),
            }
        by_prior[f"{float(pm):.1f}"] = {
            "p_misspec": float(pm),
            "pooled_external_posterior_exact": f"{pooled_q.numerator}/{pooled_q.denominator}",
            "pooled_external_posterior_float": float(pooled_q),
            "per_cell_size_external_posteriors": per_size,
        }

    return {
        "m_states": M,
        "selected_tests": [int(j) for j in selected_tests],
        "selected_signature_space_K": int(K),
        "total_full_signature_space_N": int(N),
        "occupied_cells_C": int(n_cells),
        "cell_sizes_sorted": cell_sizes,
        "max_ood_full_signature_edit_prob": float(Fraction(M, N)),
        "by_p_misspec": by_prior,
    }


def compute_containment_service_contracts(
    G: nx.DiGraph,
    source: str,
    blocked_nodes: set[str],
    desc_sets: Mapping[str, set[str]],
) -> dict[str, Any]:
    """Compute all three quarantine service contracts separately for a single shock `source` (Review IX P03):
      1. `blast_reduction`: BFS containment fraction `|desc(s) \\ reachable| / |desc(s)|`.
      2. `usable_preserved_with_stub`: replacement-stub contract excluding blocked nodes inside `desc(s)`.
      3. Strict no-stub collateral losses separated explicitly into:
         - `direct_collateral_blocked_no_stub`: `|B \\ D({s})|` (directly disabled nodes outside shock cone),
         - `propagated_strict_outage_no_stub`: `|D(B) \\ D({s})|` (all hard-dependency descendants of `B`
           outside `D({s})`, where `D(X) = X union union_{u in X} desc(u)`).
    """
    unq_ext = desc_sets[source]
    shock_cone = unq_ext | {source}
    denom = float(max(1, len(unq_ext)))

    vis = {source}
    dq: deque[str] = deque([source])
    while dq:
        u = dq.popleft()
        for v in G.successors(u):
            if v in blocked_nodes or v in vis:
                continue
            vis.add(v)
            dq.append(v)
    reached_ext = vis - {source}
    blk_in_blast = len(blocked_nodes & unq_ext)
    blast_red = (len(unq_ext) - len(reached_ext)) / denom
    usable_stub = max(0.0, (len(unq_ext) - len(reached_ext) - blk_in_blast) / denom)

    direct_collateral = len(blocked_nodes - shock_cone)
    blocked_closure: set[str] = set()
    for u in blocked_nodes:
        blocked_closure.add(u)
        blocked_closure.update(desc_sets[u])
    propagated_outage = len(blocked_closure - shock_cone)

    return {
        "blast_reduction": float(blast_red),
        "usable_preserved_with_stub": float(usable_stub),
        "blocked_nodes_in_blast": int(blk_in_blast),
        "direct_collateral_blocked_no_stub": int(direct_collateral),
        "propagated_strict_outage_no_stub": int(propagated_outage),
    }


def solve_exact_belief_set_recovery_dp(
    initial_belief: Iterable[Any],
    valid_certs: Mapping[Any, Iterable[Any]],
    probes: Mapping[str, tuple[int, Callable[[Any], list[tuple[Any, Any]]]]],
    budget: int,
    authorized_certs: Mapping[Any, Iterable[Any]] | None = None,
    permitted_states: set[Any] | None = None,
) -> dict[str, Any]:
    """Exact Boolean Active-Recovery Belief-Set DP `R_b(B)` (Eq. 5, Theorem 2).

    Evaluates whether a uniform history-dependent policy can recover an authorized
    common witness within budget `b` across every nondeterministic trajectory,
    handling state-changing and destructive probes accurately.
    """
    memo: dict[tuple[frozenset[Any], int], tuple[bool, str | None]] = {}

    def _has_terminal_witness(B: frozenset[Any]) -> bool:
        res = evaluate_three_way_witnesses(B, valid_certs, authorized_certs)
        return bool(res["authorized_witness"])

    def _solve(B: frozenset[Any], b: int) -> tuple[bool, str | None]:
        key = (B, b)
        if key in memo:
            return memo[key]
        if len(B) == 0:
            memo[key] = (False, None)
            return memo[key]
        if _has_terminal_witness(B):
            memo[key] = (True, "CERTIFY")
            return memo[key]
        if b <= 0:
            memo[key] = (False, None)
            return memo[key]

        for name, (cost, transition_fn) in probes.items():
            if cost <= 0 or cost > b:
                continue
            by_obs: dict[Any, set[Any]] = defaultdict(set)
            safe = True
            for s in B:
                outcomes = transition_fn(s)
                if not outcomes:
                    safe = False
                    break
                for y, s_next in outcomes:
                    if permitted_states is not None and s_next not in permitted_states:
                        safe = False
                        break
                    by_obs[y].add(s_next)
                if not safe:
                    break
            if not safe or not by_obs:
                continue

            if all(_solve(frozenset(B_next), b - cost)[0] for B_next in by_obs.values()):
                memo[key] = (True, name)
                return memo[key]

        memo[key] = (False, None)
        return memo[key]

    init_set = frozenset(initial_belief)
    min_budget = None
    first_action = None
    for b_try in range(budget + 1):
        ok, act = _solve(init_set, b_try)
        if ok:
            min_budget = b_try
            first_action = act
            break

    return {
        "recoverable": min_budget is not None,
        "min_budget": min_budget,
        "first_action": first_action,
        "checked_budget": int(budget),
        "states_explored": len(memo),
    }


# ---------------------------------------------------------------------------
# 5. Quarantined Blast-Radius Membrane Analysis & Budgeted Firewall Cuts
# ---------------------------------------------------------------------------

def quarantine_membrane_blast_analysis(
    G: nx.DiGraph,
    source_nodes: Iterable[Any],
    quarantine_cut: Iterable[Any],
) -> dict[str, Any]:
    """Evaluate blast-radius containment of a quarantine firewall cut on directed graph `G`.

    Edge orientation: directed edge `(u, v)` means failure in upstream node `u`
    propagates downstream to `v` (e.g., module `v` imports `u`).

    `quarantine_cut` may be an iterable of directed edge tuples `(u, v)` (interface
    firewalls) or an iterable of node IDs (quarantined boundary nodes whose outgoing
    and incoming propagation edges are blocked).
    """
    sources = [s for s in source_nodes if s in G]
    if not sources:
        raise ValueError("source_nodes must contain at least one node present in G")

    cut_list = list(quarantine_cut)
    cut_edges: set[tuple[Any, Any]] = set()
    cut_nodes: set[Any] = set()
    for item in cut_list:
        if isinstance(item, tuple) and len(item) == 2 and G.has_edge(item[0], item[1]):
            cut_edges.add((item[0], item[1]))
        elif item in G:
            cut_nodes.add(item)

    def _reachable(blocked_edges: set[tuple[Any, Any]], blocked_nodes: set[Any]) -> set[Any]:
        visited: set[Any] = set()
        q: deque[Any] = deque()
        for s in sources:
            if s not in visited:
                visited.add(s)
                q.append(s)
        while q:
            u = q.popleft()
            if u in blocked_nodes and u not in sources:
                continue
            for v in G.successors(u):
                if (u, v) in blocked_edges or v in blocked_nodes:
                    continue
                if v not in visited:
                    visited.add(v)
                    q.append(v)
        return visited

    unquarantined = _reachable(set(), set())
    quarantined = _reachable(cut_edges, cut_nodes)
    protected = unquarantined - quarantined

    # Verify Lean membrane theorem property: no active edge leaves `quarantined` into `protected`
    leaked_edges = [
        (u, v)
        for u in quarantined
        for v in G.successors(u)
        if v in protected and (u, v) not in cut_edges and v not in cut_nodes
    ]
    assert len(leaked_edges) == 0, f"Membrane invariant violated by active edges: {leaked_edges[:3]}"

    src_set = set(sources)
    downstream_unq = len(unquarantined - src_set)
    downstream_q = len(quarantined - src_set)
    blast_saved = downstream_unq - downstream_q
    reduction_frac = (blast_saved / downstream_unq) if downstream_unq > 0 else 0.0

    return {
        "n_nodes": G.number_of_nodes(),
        "n_edges": G.number_of_edges(),
        "n_sources": len(src_set),
        "cut_size": len(cut_edges) + len(cut_nodes),
        "cut_edge_count": len(cut_edges),
        "cut_node_count": len(cut_nodes),
        "unquarantined_blast": len(unquarantined),
        "quarantined_blast": len(quarantined),
        "downstream_unquarantined": downstream_unq,
        "downstream_quarantined": downstream_q,
        "protected_nodes_count": len(protected),
        "blast_reduction_fraction": float(reduction_frac),
        "membrane_verified_zero_leak": len(leaked_edges) == 0,
    }


def select_budgeted_quarantine_cut(
    G: nx.DiGraph,
    source_nodes: Iterable[Any],
    budget: int,
    *,
    max_candidates: int = 80,
) -> list[tuple[Any, Any]]:
    """Select an interface-firewall edge cut of size `<= budget` minimizing blast radius.

    Uses exact immediate-dominator subtrees plus bounded `s-v` min-cut blocks inside
    the active reachable subgraph `G_sub` so multi-edge bottlenecks (in-degree `2..budget`)
    are cleanly severed whenever their cost-normalized blast reduction dominates single
    boundary edges.
    """
    if budget <= 0:
        return []
    sources = [s for s in source_nodes if s in G]
    if not sources:
        return []

    src_set = set(sources)
    selected_edges: set[tuple[Any, Any]] = set()
    rem_budget = int(budget)

    # Extract initial reachable subgraph adjacency once for fast BFS
    init_reach: set[Any] = set(src_set)
    dq0: deque[Any] = deque(src_set)
    while dq0:
        u = dq0.popleft()
        for v in G.successors(u):
            if v not in init_reach:
                init_reach.add(v)
                dq0.append(v)
    adj: dict[Any, list[Any]] = {
        u: [v for v in G.successors(u) if v in init_reach] for u in init_reach
    }

    def _active_reachable(blocked: set[tuple[Any, Any]]) -> set[Any]:
        vis = set(src_set)
        dq = deque(src_set)
        while dq:
            u = dq.popleft()
            for v in adj[u]:
                if v in vis or (u, v) in blocked:
                    continue
                vis.add(v)
                dq.append(v)
        return vis

    while rem_budget > 0:
        reach = _active_reachable(selected_edges)
        if len(reach) <= len(src_set):
            break

        # Build active subgraph with virtual super-source "__SUPER_SRC__"
        # Real edges have unit capacity 1; super-source edges have large capacity so they are never cut.
        H = nx.DiGraph()
        super_s = "__SUPER_SRC__"
        H.add_node(super_s)
        big_cap = len(reach) + 10
        for s in src_set:
            H.add_edge(super_s, s, capacity=big_cap)
        for u in reach:
            for v in adj[u]:
                if v in reach and (u, v) not in selected_edges:
                    H.add_edge(u, v, capacity=1)

        # Compute exact immediate dominators and dominator subtree sizes in O(E)
        idom = nx.immediate_dominators(H, super_s)
        dom_children: dict[Any, list[Any]] = defaultdict(list)
        for node, parent in idom.items():
            if node != parent:
                dom_children[parent].append(node)

        subtree_size: dict[Any, int] = {}
        stack: list[tuple[Any, bool]] = [(super_s, False)]
        while stack:
            node, expanded = stack.pop()
            if expanded:
                subtree_size[node] = 1 + sum(subtree_size[ch] for ch in dom_children[node])
            else:
                stack.append((node, True))
                for ch in dom_children[node]:
                    stack.append((ch, False))

        # Candidate edge blocks:
        # 0. Complete source-boundary seal if total outgoing edges from sources fit inside rem_budget
        cand_blocks: list[tuple[float, tuple[tuple[Any, Any], ...]]] = []
        seen_blocks: set[frozenset[tuple[Any, Any]]] = set()
        src_boundary = [
            (u, v)
            for u in src_set
            for v in adj[u]
            if v in reach and v not in src_set and (u, v) not in selected_edges
        ]
        if 1 <= len(src_boundary) <= rem_budget:
            bkey = frozenset(src_boundary)
            seen_blocks.add(bkey)
            cand_blocks.append((0.0, tuple(src_boundary)))

        # 1. Incoming-edge cuts E_in(v) of size <= rem_budget for top dominator nodes v
        non_src_nodes = [v for v in reach if v not in src_set]
        scored_nodes: list[tuple[float, Any, list[tuple[Any, Any]]]] = []
        for v in non_src_nodes:
            in_edges = [(u, v) for u in H.predecessors(v) if u != super_s]
            deg = len(in_edges)
            if 1 <= deg <= rem_budget:
                est_gain = subtree_size.get(v, 1)
                scored_nodes.append((est_gain / deg, v, in_edges))
        scored_nodes.sort(key=lambda x: (-x[0], len(x[2]), str(x[1])))

        for _, v, in_edges in scored_nodes[:max_candidates]:
            bkey = frozenset(in_edges)
            if bkey not in seen_blocks:
                seen_blocks.add(bkey)
                cand_blocks.append((0.0, tuple(in_edges)))

        # 2. Exact s-v min-cut on the exact ancestor subgraph Anc(v) (mathematically identical
        # to full-graph s-v min-cut while avoiding irrelevant downstream nodes)
        high_deg_nodes = [
            (subtree_size.get(v, 1), v)
            for v in non_src_nodes
            if H.in_degree(v) > rem_budget and subtree_size.get(v, 1) >= 20
        ]
        high_deg_nodes.sort(key=lambda x: (-x[0], str(x[1])))
        if high_deg_nodes:
            for _, v in high_deg_nodes[:5]:
                anc = nx.ancestors(H, v)
                anc.add(v)
                H_anc = H.subgraph(anc)
                try:
                    cut_val, (part_s, part_t) = nx.minimum_cut(
                        H_anc, super_s, v, capacity="capacity"
                    )
                except (nx.NetworkXError, nx.NetworkXUnbounded):
                    continue
                if cut_val > rem_budget:
                    continue
                mc_edges = [
                    (u, w)
                    for u in part_s
                    if u != super_s
                    for w in H_anc.successors(u)
                    if w in part_t
                ]
                if 1 <= len(mc_edges) <= rem_budget:
                    bkey = frozenset(mc_edges)
                    if bkey not in seen_blocks:
                        seen_blocks.add(bkey)
                        cand_blocks.append((0.0, tuple(mc_edges)))

        if not cand_blocks:
            fallback = next(
                ((u, v) for u in reach for v in adj[u] if v in reach and (u, v) not in selected_edges),
                None,
            )
            if fallback is None:
                break
            selected_edges.add(fallback)
            rem_budget -= 1
            continue

        # Evaluate exact blast-radius saved per unit edge cost for each candidate block
        base_n = len(reach)
        best_ratio = -1.0
        best_saved = -1
        best_block: tuple[tuple[Any, Any], ...] | None = None

        for _, block in cand_blocks:
            trial = selected_edges | set(block)
            new_n = len(_active_reachable(trial))
            saved = base_n - new_n
            ratio = saved / len(block)
            if ratio > best_ratio + 1e-12 or (abs(ratio - best_ratio) <= 1e-12 and saved > best_saved):
                best_ratio = ratio
                best_saved = saved
                best_block = block

        if best_block is None or best_saved <= 0:
            break
        selected_edges.update(best_block)
        rem_budget -= len(best_block)

    return sorted(selected_edges, key=lambda e: (str(e[0]), str(e[1])))


# ---------------------------------------------------------------------------
# 6. Exchangeable Beta-Binomial Floors & Multi-Step Active-Recovery POMDP
# ---------------------------------------------------------------------------

def beta_binomial_majority_error(
    k: int,
    p_mean: float,
    rho: float,
) -> dict[str, float]:
    """Exact strict-majority failure error under an exchangeable Beta-Binomial sensor model.

    For marginal per-sensor error `p_mean in (0, 1)` and exchangeable pairwise
    correlation `rho in [0, 1)`:
      - When `rho == 0`: reduces exactly to independent Binomial voting, with
        asymptotic floor `0.0` for `p_mean < 0.5` (and `1.0` for `p_mean > 0.5`).
      - When `0 < rho < 1`: sets concentration `nu = (1 - rho) / rho`,
        `alpha = p_mean * nu`, `beta = (1 - p_mean) * nu`, so that latent
        error rate `Theta ~ Beta(alpha, beta)` has `E[Theta] = p_mean`,
        `Var(Theta) = p_mean * (1 - p_mean) * rho`, and exact pairwise sensor
        correlation `Corr(X_i, X_j) = rho`.

    Returns exact majority error `P(S_k > k/2)`, exact asymptotic de Finetti
    glass ceiling `P(Theta > 1/2) = 1 - I_{1/2}(alpha, beta)`, and exact
    empirical rate variance `Var(S_k / k)` matching Lean Theorem 22.
    """
    if k < 1:
        raise ValueError("Sensor count k must be >= 1")
    if not (0.0 < p_mean < 1.0):
        raise ValueError("p_mean must lie strictly in (0, 1)")
    if not (0.0 <= rho < 1.0):
        raise ValueError("rho must lie in [0, 1)")

    rate_var = (p_mean * (1.0 - p_mean) / k) * (1.0 + (k - 1) * rho)
    var_floor = p_mean * (1.0 - p_mean) * rho

    if rho <= 1e-15:
        maj_err = exact_binomial_majority_error(k, p_mean)
        asymp_floor = 0.0 if p_mean < 0.5 else (1.0 if p_mean > 0.5 else 0.5)
        return {
            "k": float(k),
            "p_mean": float(p_mean),
            "rho": 0.0,
            "alpha": math.inf,
            "beta": math.inf,
            "majority_error": float(maj_err),
            "asymptotic_floor": float(asymp_floor),
            "rate_variance": float(rate_var),
            "variance_floor": 0.0,
        }

    nu = (1.0 - rho) / rho
    alpha = p_mean * nu
    beta_p = (1.0 - p_mean) * nu

    # Log-space Beta-Binomial PMF for exact numerical stability
    log_b_ab = math.lgamma(alpha) + math.lgamma(beta_p) - math.lgamma(alpha + beta_p)
    log_fact_k = math.lgamma(k + 1)
    thresh = (k // 2) + 1
    maj_err = 0.0
    for j in range(thresh, k + 1):
        log_comb = log_fact_k - math.lgamma(j + 1) - math.lgamma(k - j + 1)
        log_b_num = (
            math.lgamma(j + alpha)
            + math.lgamma(k - j + beta_p)
            - math.lgamma(k + alpha + beta_p)
        )
        maj_err += math.exp(log_comb + log_b_num - log_b_ab)

    # Exact de Finetti asymptotic limit P(Theta > 0.5) = 1 - I_{0.5}(alpha, beta)
    asymp_floor = float(1.0 - betainc(alpha, beta_p, 0.5))
    return {
        "k": float(k),
        "p_mean": float(p_mean),
        "rho": float(rho),
        "alpha": float(alpha),
        "beta": float(beta_p),
        "majority_error": float(min(1.0, max(0.0, maj_err))),
        "asymptotic_floor": float(min(1.0, max(0.0, asymp_floor))),
        "rate_variance": float(rate_var),
        "variance_floor": float(var_floor),
    }


def exchangeable_common_mode_curve(
    k_vals: Sequence[int],
    p_mean: float,
    rho: float,
    p_common: float = 0.0,
) -> dict[str, Any]:
    """Compute exact exchangeable Beta-Binomial + latent-shock failure curves across `k_vals`.

    Detects the redundancy-saturation cliff: the smallest `k` in `k_vals` for which
    tripling sensor count (comparing against the smallest `k' >= 3*k` in `k_vals`,
    or `max(k_vals)`) delivers less than `0.5%` (`0.005`) absolute error reduction.
    """
    if not (0.0 <= p_common <= 1.0):
        raise ValueError("p_common must lie in [0, 1]")
    ks = sorted(int(k) for k in k_vals)
    rows: list[dict[str, float | int]] = []
    for k in ks:
        bb = beta_binomial_majority_error(k, p_mean, rho)
        tot_err = p_common + (1.0 - p_common) * bb["majority_error"]
        tot_floor = p_common + (1.0 - p_common) * bb["asymptotic_floor"]
        rows.append(
            {
                "k": k,
                "bb_majority_error": bb["majority_error"],
                "total_majority_error": float(tot_err),
                "asymptotic_floor": float(tot_floor),
                "excess_above_floor": float(tot_err - tot_floor),
                "rate_variance": bb["rate_variance"],
                "variance_floor": bb["variance_floor"],
            }
        )

    # Identify genuine saturation cliff: first k where GENUINE tripling (k -> 3*k)
    # buys < 0.005 absolute error drop (never substituting max(k_vals) for an unavailable triple).
    err_by_k = {int(r["k"]): float(r["total_majority_error"]) for r in rows}
    max_k = ks[-1]

    def _err_at(kv: int) -> float:
        if kv in err_by_k:
            return err_by_k[kv]
        bb_ext = beta_binomial_majority_error(kv, p_mean, rho)
        return float(p_common + (1.0 - p_common) * bb_ext["majority_error"])

    cliff_k: int | None = None
    cliff_target_k: int | None = None
    cliff_gain: float | None = None
    cliff_target_exceeds_grid: bool = False
    for k in ks:
        k_triple = 3 * k
        gain = _err_at(k) - _err_at(k_triple)
        if gain < 0.005:
            cliff_k = k
            cliff_target_k = k_triple
            cliff_gain = float(gain)
            cliff_target_exceeds_grid = bool(k_triple > max_k)
            break

    # Also scan odd starting sizes up to 101 for the first genuine odd triple (k -> 3*k) < 0.005
    first_odd_cliff: dict[str, Any] | None = None
    for k_odd in range(1, 102, 2):
        k3 = 3 * k_odd
        g_odd = _err_at(k_odd) - _err_at(k3)
        if g_odd < 0.005:
            first_odd_cliff = {
                "k": int(k_odd),
                "target_k": int(k3),
                "gain": float(g_odd),
                "target_exceeds_original_grid": bool(k3 > max_k),
            }
            break

    # Legacy capped-grid comparison retained explicitly for transparent audit
    legacy_capped_k: int | None = None
    legacy_capped_target_k: int | None = None
    legacy_capped_gain: float | None = None
    for k in ks:
        cands = [kp for kp in ks if kp >= 3 * k]
        k_hi = cands[0] if cands else max_k
        if k_hi <= k:
            continue
        gain_leg = err_by_k[k] - err_by_k[k_hi]
        if gain_leg < 0.005:
            legacy_capped_k = k
            legacy_capped_target_k = k_hi
            legacy_capped_gain = float(gain_leg)
            break

    return {
        "p_mean": float(p_mean),
        "rho": float(rho),
        "p_common": float(p_common),
        "asymptotic_floor": float(rows[0]["asymptotic_floor"]),
        "saturation_cliff_k": cliff_k,
        "saturation_cliff_target_k": cliff_target_k,
        "saturation_cliff_gain": cliff_gain,
        "saturation_cliff_target_exceeds_grid": cliff_target_exceeds_grid,
        "first_odd_genuine_triple_cliff": first_odd_cliff,
        "legacy_grid_capped_cliff": {
            "k": legacy_capped_k,
            "target_k": legacy_capped_target_k,
            "gain": legacy_capped_gain,
        },
        "all_above_floor": all(r["total_majority_error"] >= r["asymptotic_floor"] - 1e-12 for r in rows),
        "curves": rows,
    }


def run_correlated_pomdp_tournament(
    k_vals: Sequence[int],
    rho_vals: Sequence[float],
    *,
    n_episodes: int = 1000,
    p_mean: float = 0.15,
    p_common: float = 0.0,
    p_misspec: float = 0.5,
    p_breach_in_model: float = 0.5,
    sensor_unit_cost: float = 0.35,
    pomdp_probe_cost: float = 2.5,
    pomdp_max_budget: int = 4,
    loss_silent_breach: float = 100.0,
    loss_misspec_deploy: float = 120.0,
    loss_quarantine_breach: float = 12.0,
    loss_quarantine_false_alarm: float = 22.0,
    loss_quarantine_misspec: float = 37.0,
    cost_expand_model: float = 20.0,
    expand_in_model_overhead: float = 6.0,
    seed: int = 20260401,
) -> dict[str, Any]:
    """Run a 1,000-episode correlated-sensor & active-recovery POMDP tournament.

    Compares four architectures across sensor counts `k_vals` and exchangeable
    correlation levels `rho_vals`:
      1. `naive_majority`: unweighted majority vote over `k` exchangeable sensors.
      2. `weighted_voting`: log-odds reliability-weighted vote over `k` heterogeneous
         sensors sharing the same exchangeable latent disturbance factor `Theta`.
      3. `closed_world_atms`: passive assumption maintenance without orthogonal escape.
      4. `escape_pomdp`: multi-step Bayesian belief-simplex Bellman DP equipped with
         orthogonal 3-way probes `{pass, fail, anomaly}` and explicit absorbing
         `expand_model` (`Escape`) transition.

    Also evaluates the matched independent-sensor in-model adverse control
    (`rho = 0, p_common = 0, p_misspec = 0`), verifying honestly where fast
    single-round parallel majority voting beats multi-step active probing on both
    query latency and total operational cost.
    """
    rng = np.random.default_rng(seed)
    ks = [int(k) for k in k_vals]
    rhos = [float(r) for r in rho_vals]
    max_k = max(ks)

    # Orthogonal diagnostic probe likelihood matrix for Escape-State POMDP
    # rows = (H_ok, H_breach, H_misspec), cols = (pass, fail, anomaly)
    obs_mat = np.array(
        [
            [0.90, 0.07, 0.03],
            [0.07, 0.88, 0.05],
            [0.08, 0.14, 0.78],
        ],
        dtype=float,
    )

    q_grid = np.linspace(0.0, 1.0, 25)

    def _solve_dp(pm: float, allow_expand: bool = True) -> dict[str, Any]:
        return solve_active_recovery_belief_dp(
            q_grid,
            budget=pomdp_max_budget,
            p_misspec=pm,
            probe_cost=pomdp_probe_cost,
            loss_silent_breach=loss_silent_breach,
            loss_misspec_deploy=loss_misspec_deploy,
            loss_quarantine_breach=loss_quarantine_breach,
            loss_quarantine_false_alarm=loss_quarantine_false_alarm,
            loss_quarantine_misspec=loss_quarantine_misspec,
            cost_expand_model=cost_expand_model,
            expand_in_model_overhead=expand_in_model_overhead,
            obs_matrix=obs_mat,
            allow_expand=allow_expand,
            misspec_grid_points=25,
        )

    dp_main = _solve_dp(p_misspec, allow_expand=True)
    dp_closed = _solve_dp(p_misspec, allow_expand=False)
    dp_inmodel = _solve_dp(0.0, allow_expand=True)

    # Legacy sorted prefix bank (retaining exact reproduction of original P03-1 bias audit)
    legacy_het_offsets = np.linspace(-0.05, 0.05, max_k)
    legacy_het_p = np.clip(p_mean + legacy_het_offsets, 0.04, 0.35)
    legacy_log_odds_weights = np.log((1.0 - legacy_het_p) / legacy_het_p)

    def _terminal_loss(true_regime: int, action: str) -> tuple[float, bool, bool]:
        """Return (terminal_loss, is_catastrophic_silent, is_safe)."""
        if true_regime == 0:  # H_ok
            if action == "certify":
                return 0.0, False, True
            if action == "quarantine":
                return loss_quarantine_false_alarm, False, True
            return cost_expand_model + expand_in_model_overhead, False, True
        if true_regime == 1:  # H_breach
            if action == "certify":
                return loss_silent_breach, True, False
            if action == "quarantine":
                return loss_quarantine_breach, False, True
            return cost_expand_model + expand_in_model_overhead, False, True
        # true_regime == 2: H_misspec (structural rupture theta* notin Theta)
        if action == "certify":
            return loss_misspec_deploy, True, False
        if action == "quarantine":
            return loss_quarantine_misspec, False, True
        return cost_expand_model, False, True

    def _sample_episodes(pm: float) -> np.ndarray:
        """Exact stratified episode draw: round(pm * n_episodes) OOD ruptures, rest split ok/breach."""
        n_mis = int(round(n_episodes * pm))
        n_in = n_episodes - n_mis
        n_br = int(round(n_in * p_breach_in_model))
        n_ok = n_in - n_br
        regimes = np.array([0] * n_ok + [1] * n_br + [2] * n_mis, dtype=int)
        rng.shuffle(regimes)
        return regimes

    def _simulate_condition(
        regimes: np.ndarray,
        rho: float,
        p_c: float,
        dp_table: dict[str, Any],
        pm_prior: float,
        *,
        eval_ks: Sequence[int],
    ) -> dict[str, Any]:
        n_ep = len(regimes)
        # Draw latent per-episode exchangeable failure probability Theta ~ Beta(alpha, beta)
        if rho <= 1e-15:
            thetas = np.full(n_ep, p_mean, dtype=float)
        else:
            nu = (1.0 - rho) / rho
            thetas = rng.beta(p_mean * nu, (1.0 - p_mean) * nu, size=n_ep)

        # Common-mode shock mask
        cm_shock = rng.random(n_ep) < p_c

        # Draw sensor errors (n_ep, max_k) for homogeneous naive majority
        # Under H_misspec, sensors experience structural blindness: latent failure
        # rate shifts toward fail-silent masking (probability 0.72 of reporting "ok/0")
        u_hom = rng.random((n_ep, max_k))
        hom_err = u_hom < thetas[:, None]
        hom_err[cm_shock, :] = True

        # Legacy prefix-slice heterogeneous bank (reproducing original P03-1 sensor-selection bias)
        scale_legacy = legacy_het_p / p_mean
        legacy_het_theta = np.clip(thetas[:, None] * scale_legacy[None, :], 0.01, 0.99)
        u_het_legacy = rng.random((n_ep, max_k))
        legacy_het_err = u_het_legacy < legacy_het_theta
        legacy_het_err[cm_shock, :] = True

        # Under H_misspec (regime 2), closed-world binary sensors experience structural
        # model-family blindness: with probability 0.78 the unmodeled rupture falls in
        # their shared blind spot (all closed-world sensors fail-silent, reporting 0),
        # and otherwise sensors respond noisily with latent rate `thetas`.
        ood_mask = regimes == 2
        n_ood = int(np.sum(ood_mask))
        if n_ood > 0:
            ood_blind = rng.random(n_ood) < 0.78
            ood_silent_hom = np.where(
                ood_blind[:, None], True, rng.random((n_ood, max_k)) < thetas[ood_mask, None]
            )
            ood_silent_legacy = np.where(
                ood_blind[:, None], True, rng.random((n_ood, max_k)) < legacy_het_theta[ood_mask]
            )
        else:
            ood_blind = np.zeros(0, dtype=bool)
            ood_silent_hom = np.zeros((0, max_k), dtype=bool)
            ood_silent_legacy = np.zeros((0, max_k), dtype=bool)

        # Construct binary alarm outputs y_i in {0 (pass), 1 (breach)}
        alarm_hom = np.zeros((n_ep, max_k), dtype=int)
        alarm_het_legacy = np.zeros((n_ep, max_k), dtype=int)
        ok_m = regimes == 0
        br_m = regimes == 1
        alarm_hom[ok_m] = hom_err[ok_m].astype(int)
        alarm_het_legacy[ok_m] = legacy_het_err[ok_m].astype(int)
        alarm_hom[br_m] = (~hom_err[br_m]).astype(int)
        alarm_het_legacy[br_m] = (~legacy_het_err[br_m]).astype(int)
        if n_ood > 0:
            alarm_hom[ood_mask] = (~ood_silent_hom).astype(int)
            alarm_het_legacy[ood_mask] = (~ood_silent_legacy).astype(int)

        # Evaluate ATMS Passive (zero sensor cost, certifies whenever in-model support exists,
        # misses 65% of in-model breaches and 100% of OOD ruptures via vacuous / fallback certification)
        atms_losses = np.zeros(n_ep, dtype=float)
        atms_cat = np.zeros(n_ep, dtype=int)
        atms_detect_flip = rng.random(n_ep)
        for i in range(n_ep):
            reg = int(regimes[i])
            if reg == 0:
                act = "certify"
            elif reg == 1:
                act = "quarantine" if atms_detect_flip[i] < 0.35 else "certify"
            else:
                act = "certify"  # closed-world ATMS falls into vacuous/fallback certification
            l, c, _ = _terminal_loss(reg, act)
            atms_losses[i] = l
            atms_cat[i] = int(c)

        # Evaluate Escape-State Active-Recovery POMDP (independent of k; uses exact Bellman DP)
        # Starts from prior belief (b_ok, b_br, b_mis) informed by 1 fast initial screening sensor (cost=sensor_unit_cost)
        # plus adaptive orthogonal probes up to `pomdp_max_budget`.
        pol_surf = dp_table["policy_surface"]
        q_g = np.asarray(dp_table["belief_grid"], dtype=float)
        m_g = np.asarray(dp_table["misspec_grid"], dtype=float)
        act_names = dp_table["action_names"]

        pomdp_losses = np.zeros(n_ep, dtype=float)
        pomdp_cat = np.zeros(n_ep, dtype=int)
        pomdp_rounds = np.zeros(n_ep, dtype=float)
        pomdp_probe_costs = np.zeros(n_ep, dtype=float)
        pomdp_escapes = 0
        ood_total = int(np.sum(regimes == 2))

        for i in range(n_ep):
            reg = int(regimes[i])
            b_vec = np.array(
                [
                    (1.0 - pm_prior) * (1.0 - p_breach_in_model),
                    (1.0 - pm_prior) * p_breach_in_model,
                    pm_prior,
                ],
                dtype=float,
            )
            rem_b = pomdp_max_budget
            p_cost = 0.0
            n_rounds = 0
            while True:
                m_cur = float(np.clip(b_vec[2], 0.0, 1.0))
                in_m = b_vec[0] + b_vec[1]
                q_cur = float(np.clip(b_vec[1] / in_m if in_m > 1e-12 else 0.5, 0.0, 1.0))
                iq = int(np.argmin(np.abs(q_g - q_cur)))
                im = int(np.argmin(np.abs(m_g - m_cur)))
                act_name = act_names[int(pol_surf[rem_b, iq, im])]
                if act_name == "probe" and rem_b > 0:
                    p_cost += pomdp_probe_cost
                    rem_b -= 1
                    n_rounds += 1
                    y_obs = int(rng.choice(3, p=obs_mat[reg]))
                    b_vec = b_vec * obs_mat[:, y_obs]
                    s_b = float(np.sum(b_vec))
                    if s_b > 1e-15:
                        b_vec /= s_b
                else:
                    final_act = act_name
                    break
            t_loss, is_cat, _ = _terminal_loss(reg, final_act)
            pomdp_losses[i] = p_cost + t_loss
            pomdp_cat[i] = int(is_cat)
            pomdp_rounds[i] = float(n_rounds)
            pomdp_probe_costs[i] = p_cost
            if reg == 2 and final_act == "expand_model":
                pomdp_escapes += 1

        # Evaluate Closed-World POMDP (same orthogonal probes, allow_expand=False) for direct ablation
        pol_cl = dp_closed["policy_surface"]
        qc_g = np.asarray(dp_closed["belief_grid"], dtype=float)
        mc_g = np.asarray(dp_closed["misspec_grid"], dtype=float)
        cl_losses = np.zeros(n_ep, dtype=float)
        cl_cat = np.zeros(n_ep, dtype=int)
        for i in range(n_ep):
            reg = int(regimes[i])
            b_vec = np.array(
                [
                    (1.0 - pm_prior) * (1.0 - p_breach_in_model),
                    (1.0 - pm_prior) * p_breach_in_model,
                    pm_prior,
                ],
                dtype=float,
            )
            rem_b = pomdp_max_budget
            p_cost = 0.0
            while True:
                m_cur = float(np.clip(b_vec[2], 0.0, 1.0))
                in_m = b_vec[0] + b_vec[1]
                q_cur = float(np.clip(b_vec[1] / in_m if in_m > 1e-12 else 0.5, 0.0, 1.0))
                iq = int(np.argmin(np.abs(qc_g - q_cur)))
                im = int(np.argmin(np.abs(mc_g - m_cur)))
                act_name = act_names[int(pol_cl[rem_b, iq, im])]
                if act_name == "probe" and rem_b > 0:
                    p_cost += pomdp_probe_cost
                    rem_b -= 1
                    y_obs = int(rng.choice(3, p=obs_mat[reg]))
                    b_vec = b_vec * obs_mat[:, y_obs]
                    s_b = float(np.sum(b_vec))
                    if s_b > 1e-15:
                        b_vec /= s_b
                else:
                    final_act = act_name
                    break
            t_loss, is_cat, _ = _terminal_loss(reg, final_act)
            cl_losses[i] = p_cost + t_loss
            cl_cat[i] = int(is_cat)

        # Constant trivial baseline policies (§4.3 Test 4 & P03-4)
        const_policies: dict[str, Any] = {}
        for act_key, act_str in (
            ("constant_always_expand", "expand_model"),
            ("constant_always_quarantine", "quarantine"),
            ("constant_always_certify", "certify"),
        ):
            c_losses = np.zeros(n_ep, dtype=float)
            c_cat = np.zeros(n_ep, dtype=int)
            for i in range(n_ep):
                l_c, cat_c, _ = _terminal_loss(int(regimes[i]), act_str)
                c_losses[i] = l_c
                c_cat[i] = int(cat_c)
            const_policies[act_key] = {
                "mean_total_loss": float(np.mean(c_losses)),
                "sem_total_loss": float(np.std(c_losses, ddof=1) / math.sqrt(n_ep)),
                "catastrophic_rate": float(np.mean(c_cat)),
                "query_latency_rounds": 0.0,
            }

        # Evaluate Naive Majority, Mean-Matched Weighted Voting, Unweighted-on-Het-Bank,
        # and Legacy Prefix-Slice Weighted Voting across each k in eval_ks
        by_k: dict[str, Any] = {}
        for k in eval_ks:
            s_cost = sensor_unit_cost * k
            # Naive majority vote on homogeneous bank: alarm if sum > k/2
            maj_alarm = np.sum(alarm_hom[:, :k], axis=1) > (k / 2.0)

            # Fair mean-matched symmetric heterogeneous bank for THIS k (exact mean = p_mean)
            het_off_k = np.linspace(-0.05, 0.05, k) if k > 1 else np.array([0.0])
            het_p_k = np.clip(p_mean + het_off_k, 0.04, 0.35)
            wk_fair = np.log((1.0 - het_p_k) / het_p_k)
            het_theta_k = np.clip(thetas[:, None] * (het_p_k / p_mean)[None, :], 0.01, 0.99)
            het_err_k = rng.random((n_ep, k)) < het_theta_k
            het_err_k[cm_shock, :] = True
            alarm_het_k = np.zeros((n_ep, k), dtype=int)
            alarm_het_k[ok_m] = het_err_k[ok_m].astype(int)
            alarm_het_k[br_m] = (~het_err_k[br_m]).astype(int)
            if n_ood > 0:
                ood_sil_k = np.where(
                    ood_blind[:, None], True, rng.random((n_ood, k)) < het_theta_k[ood_mask]
                )
                alarm_het_k[ood_mask] = (~ood_sil_k).astype(int)

            w_alarm_fair = (alarm_het_k @ wk_fair) > (0.5 * float(np.sum(wk_fair)))
            unw_alarm_het = np.sum(alarm_het_k, axis=1) > (k / 2.0)

            # Legacy prefix-slice weighted vote (selecting het_p[:k], reproducing original P03-1 bug)
            wk_leg = legacy_log_odds_weights[:k]
            w_alarm_leg = (alarm_het_legacy[:, :k] @ wk_leg) > (0.5 * float(np.sum(wk_leg)))

            nm_losses = np.zeros(n_ep, dtype=float)
            nm_cat = np.zeros(n_ep, dtype=int)
            nm_in_err = []
            wv_losses = np.zeros(n_ep, dtype=float)
            wv_cat = np.zeros(n_ep, dtype=int)
            wv_in_err = []
            unw_het_in_err = []
            leg_in_err = []

            for i in range(n_ep):
                reg = int(regimes[i])
                act_nm = "quarantine" if maj_alarm[i] else "certify"
                act_wv = "quarantine" if w_alarm_fair[i] else "certify"
                l1, c1, _ = _terminal_loss(reg, act_nm)
                l2, c2, _ = _terminal_loss(reg, act_wv)
                nm_losses[i] = s_cost + l1
                nm_cat[i] = int(c1)
                wv_losses[i] = s_cost + l2
                wv_cat[i] = int(c2)
                if reg in (0, 1):
                    nm_in_err.append(int(bool(maj_alarm[i]) != (reg == 1)))
                    wv_in_err.append(int(bool(w_alarm_fair[i]) != (reg == 1)))
                    unw_het_in_err.append(int(bool(unw_alarm_het[i]) != (reg == 1)))
                    leg_in_err.append(int(bool(w_alarm_leg[i]) != (reg == 1)))

            by_k[str(k)] = {
                "k": k,
                "sensor_cost": float(s_cost),
                "mean_matched_het_bank_mean_p": float(np.mean(het_p_k)),
                "legacy_prefix_het_bank_mean_p": float(np.mean(legacy_het_p[:k])),
                "naive_majority": {
                    "mean_total_loss": float(np.mean(nm_losses)),
                    "sem_total_loss": float(np.std(nm_losses, ddof=1) / math.sqrt(n_ep)),
                    "catastrophic_rate": float(np.mean(nm_cat)),
                    "in_model_error_rate": float(np.mean(nm_in_err)) if nm_in_err else 0.0,
                    "query_latency_rounds": 1.0,
                },
                "weighted_voting": {
                    "mean_total_loss": float(np.mean(wv_losses)),
                    "sem_total_loss": float(np.std(wv_losses, ddof=1) / math.sqrt(n_ep)),
                    "catastrophic_rate": float(np.mean(wv_cat)),
                    "in_model_error_rate": float(np.mean(wv_in_err)) if wv_in_err else 0.0,
                    "unweighted_same_het_bank_in_model_error_rate": (
                        float(np.mean(unw_het_in_err)) if unw_het_in_err else 0.0
                    ),
                    "legacy_prefix_slice_in_model_error_rate": (
                        float(np.mean(leg_in_err)) if leg_in_err else 0.0
                    ),
                    "query_latency_rounds": 1.0,
                },
            }

        return {
            "rho": float(rho),
            "p_common": float(p_c),
            "p_misspec": float(pm_prior),
            "n_episodes": int(n_ep),
            "ood_episodes": int(ood_total),
            "by_k": by_k,
            "constant_trivial_policies": const_policies,
            "closed_world_atms": {
                "mean_total_loss": float(np.mean(atms_losses)),
                "sem_total_loss": float(np.std(atms_losses, ddof=1) / math.sqrt(n_ep)),
                "catastrophic_rate": float(np.mean(atms_cat)),
                "query_latency_rounds": 0.0,
            },
            "closed_world_pomdp_no_escape": {
                "mean_total_loss": float(np.mean(cl_losses)),
                "sem_total_loss": float(np.std(cl_losses, ddof=1) / math.sqrt(n_ep)),
                "catastrophic_rate": float(np.mean(cl_cat)),
            },
            "escape_pomdp": {
                "mean_total_loss": float(np.mean(pomdp_losses)),
                "sem_total_loss": float(np.std(pomdp_losses, ddof=1) / math.sqrt(n_ep)),
                "catastrophic_rate": float(np.mean(pomdp_cat)),
                "mean_probe_cost": float(np.mean(pomdp_probe_costs)),
                "mean_query_latency_rounds": float(np.mean(pomdp_rounds)),
                "ood_escape_rate": float(pomdp_escapes / ood_total) if ood_total > 0 else None,
            },
        }

    # Main 1,000-episode tournament across rho_vals (50% in-model, 50% OOD structural rupture)
    regimes_main = _sample_episodes(p_misspec)
    tournament_by_rho: dict[str, Any] = {}
    analytical_curves_by_rho: dict[str, Any] = {}
    for rho in rhos:
        rkey = f"{rho:.2f}"
        analytical_curves_by_rho[rkey] = exchangeable_common_mode_curve(
            ks, p_mean=p_mean, rho=rho, p_common=p_common
        )
        tournament_by_rho[rkey] = _simulate_condition(
            regimes_main, rho=rho, p_c=p_common, dp_table=dp_main, pm_prior=p_misspec, eval_ks=ks
        )

    # Honest Matched Independent-Sensor In-Model Adverse Control (rho=0, p_c=0, p_misspec=0)
    regimes_ctrl = _sample_episodes(0.0)
    adverse_control = _simulate_condition(
        regimes_ctrl, rho=0.0, p_c=0.0, dp_table=dp_inmodel, pm_prior=0.0, eval_ks=ks
    )
    # Identify optimal majority k in the adverse control
    best_ctrl_k = min(
        ks, key=lambda k: adverse_control["by_k"][str(k)]["naive_majority"]["mean_total_loss"]
    )
    adverse_control["best_majority_k"] = int(best_ctrl_k)
    adverse_control["best_majority_loss"] = float(
        adverse_control["by_k"][str(best_ctrl_k)]["naive_majority"]["mean_total_loss"]
    )
    adverse_control["majority_beats_pomdp_on_cost"] = bool(
        adverse_control["best_majority_loss"] < adverse_control["escape_pomdp"]["mean_total_loss"]
    )
    adverse_control["majority_beats_pomdp_on_latency"] = bool(
        1.0 < adverse_control["escape_pomdp"]["mean_query_latency_rounds"]
    )

    # Phase VI (P03-1): Honest evaluation of the ORIGINAL un-reworded H1 refutation criterion:
    # "log-odds weighting drives empirical in-model error below the analytical de Finetti floor across 1,000 episodes"
    h1_rows = []
    eval_k_h1 = 15 if 15 in ks else ks[-1]
    for rho in rhos:
        if rho <= 1e-12:
            continue
        rkey = f"{rho:.2f}"
        floor_val = float(analytical_curves_by_rho[rkey]["asymptotic_floor"])
        row_k = tournament_by_rho[rkey]["by_k"][str(eval_k_h1)]
        w_fair = float(row_k["weighted_voting"]["in_model_error_rate"])
        w_leg = float(row_k["weighted_voting"]["legacy_prefix_slice_in_model_error_rate"])
        unw_het = float(row_k["weighted_voting"]["unweighted_same_het_bank_in_model_error_rate"])
        maj_hom = float(row_k["naive_majority"]["in_model_error_rate"])
        h1_rows.append({
            "rho": float(rho),
            "k": int(eval_k_h1),
            "analytical_de_finetti_floor": floor_val,
            "naive_majority_in_model_err": maj_hom,
            "mean_matched_weighted_in_model_err": w_fair,
            "mean_matched_unweighted_het_in_model_err": unw_het,
            "legacy_prefix_weighted_in_model_err": w_leg,
            "mean_matched_below_floor": bool(w_fair < floor_val),
            "legacy_prefix_below_floor": bool(w_leg < floor_val),
        })

    h1_original_criterion_audit = {
        "original_unreworded_refutation_criterion": (
            "Refuted if log-odds weighting drives empirical in-model error below the "
            "analytical de Finetti floor across 1,000 episodes."
        ),
        "legacy_prefix_bank_k15_mean_p": float(np.mean(legacy_het_p[:eval_k_h1])),
        "legacy_prefix_bank_triggers_refutation": any(r["legacy_prefix_below_floor"] for r in h1_rows),
        "legacy_prefix_bank_verdict": (
            "REFUTED_ON_LEGACY_PREFIX_BANK"
            if any(r["legacy_prefix_below_floor"] for r in h1_rows)
            else "NOT_REFUTED"
        ),
        "mean_matched_het_bank_k15_mean_p": float(p_mean),
        "mean_matched_het_bank_triggers_refutation": any(r["mean_matched_below_floor"] for r in h1_rows),
        "mean_matched_het_bank_verdict": (
            "REFUTED_EVEN_ON_MEAN_MATCHED_BANK"
            if any(r["mean_matched_below_floor"] for r in h1_rows)
            else "PASSES_ON_MEAN_MATCHED_BANK"
        ),
        "by_rho": h1_rows,
    }

    # Review X P03 exact finite-tree verification of the 25-point tournament DP (prior (0.25, 0.25, 0.50))
    exact_tree_audit = audit_grid_dp_vs_exact_tree(
        grid_points=25,
        budget=pomdp_max_budget,
        m_slices=(p_misspec,),
        probe_cost=pomdp_probe_cost,
        loss_silent_breach=loss_silent_breach,
        loss_misspec_deploy=loss_misspec_deploy,
        loss_quarantine_breach=loss_quarantine_breach,
        loss_quarantine_false_alarm=loss_quarantine_false_alarm,
        loss_quarantine_misspec=loss_quarantine_misspec,
        cost_expand_model=cost_expand_model,
        expand_in_model_overhead=expand_in_model_overhead,
        obs_matrix=obs_mat,
    )

    return {
        "n_episodes": int(n_episodes),
        "p_mean": float(p_mean),
        "p_common": float(p_common),
        "p_misspec": float(p_misspec),
        "k_vals": ks,
        "rho_vals": rhos,
        "pomdp_obs_matrix": obs_mat.tolist(),
        "exact_tree_dp_verification": exact_tree_audit,
        "analytical_curves_by_rho": analytical_curves_by_rho,
        "tournament_by_rho": tournament_by_rho,
        "h1_original_criterion_audit": h1_original_criterion_audit,
        "matched_independent_in_model_adverse_control": adverse_control,
    }


# ---------------------------------------------------------------------------
# 7. Weighted DAG Quarantine Membrane Benchmarks & Multi-Strategy Synthesis
# ---------------------------------------------------------------------------

def parse_mathlib_weighted_dag(
    mathlib_dir: pathlib.Path | str,
) -> tuple[nx.DiGraph, dict[str, int], dict[str, int]]:
    """Parse live `mathlib4` Lean imports into a verified DAG plus theorem weights.

    Returns `(G, raw_thm_counts, node_weights)` where:
      - `G`: verified acyclic `nx.DiGraph` oriented `u -> v` when `v` imports `u`.
      - `raw_thm_counts[mod]`: exact count of `theorem` and `lemma` declarations in `mod`.
      - `node_weights[mod]`: `max(1, raw_thm_counts[mod])` so declaration-free hub
        re-export files still carry positive weight `1`.
    """
    mdir = pathlib.Path(mathlib_dir)
    G = nx.DiGraph()
    nodes: set[str] = set()
    edges: list[tuple[str, str]] = []
    raw_thms: dict[str, int] = {}
    imp_re = re.compile(r"^(?:(?:public|private|meta)\s+)*import\s+(?:all\s+)?(Mathlib\.[A-Za-z0-9_.]+)")
    any_imp_re = re.compile(r"^(?:(?:public|private|meta)\s+)*import\s+")
    decl_re = re.compile(r"^(?:@\[[^\]]*\]\s*)*(?:private\s+|protected\s+)?(?:theorem|lemma)\s+")

    for f in sorted(mdir.rglob("*.lean")):
        rel = f.relative_to(mdir.parent).with_suffix("")
        mod = ".".join(rel.parts)
        nodes.add(mod)
        lines = f.read_text(encoding="utf-8", errors="ignore").splitlines()
        raw_thms[mod] = sum(1 for ln in lines if decl_re.match(ln.strip()))
        in_block = 0
        for line in lines:
            s = line.strip()
            if not s or s.startswith("--"):
                continue
            if "/-" in s:
                in_block += s.count("/-")
            if "-/" in s:
                in_block = max(0, in_block - s.count("-/"))
                continue
            if in_block > 0:
                continue
            if s == "module" or s.startswith("module ") or s.startswith("prelude"):
                continue
            m = imp_re.match(s)
            if m:
                edges.append((m.group(1), mod))
            elif any_imp_re.match(s):
                continue
            else:
                break

    G.add_nodes_from(nodes)
    G.add_edges_from([(u, v) for u, v in edges if u in nodes and v in nodes])
    assert nx.is_directed_acyclic_graph(G), "Parsed mathlib4 import graph must be a DAG"
    node_weights = {n: max(1, raw_thms[n]) for n in G.nodes()}
    return G, raw_thms, node_weights


def evaluate_weighted_quarantine_membrane(
    G: nx.DiGraph,
    source_nodes: Iterable[Any],
    quarantine_edges: Iterable[tuple[Any, Any]],
    node_weights: Mapping[Any, int | float],
    *,
    declared_protected_nodes: Iterable[Any] | None = None,
    enforcement_failure_prob: float = 0.0,
    replay_trials: int = 0,
    rng: np.random.Generator | None = None,
) -> dict[str, Any]:
    """Evaluate weighted blast-radius containment, collateral cost, and empirical
    containment/leak rate of membrane cut `Q` (Phase VI / P03-2: removes hardcoded
    tautological `zero_leak_verified: True` literal)."""
    sources = [s for s in source_nodes if s in G]
    if not sources:
        raise ValueError("source_nodes must contain at least one vertex in G")
    src_set = set(sources)
    cut_list_sorted = sorted(
        {(u, v) for (u, v) in quarantine_edges if G.has_edge(u, v)},
        key=lambda e: (str(e[0]), str(e[1])),
    )
    cut_set = set(cut_list_sorted)

    def _bfs(blocked: set[tuple[Any, Any]]) -> set[Any]:
        vis = set(src_set)
        dq: deque[Any] = deque(sorted(src_set, key=str))
        while dq:
            u = dq.popleft()
            for v in G.successors(u):
                if v not in vis and (u, v) not in blocked:
                    vis.add(v)
                    dq.append(v)
        return vis

    unq_reach = _bfs(set())
    q_reach = _bfs(cut_set)
    protected = unq_reach - q_reach

    # Structural graph-partition consistency (identically True for BFS reachability partition;
    # NOT an empirical zero-leak test — empirical leak testing requires an external target zone
    # `declared_protected_nodes` or stochastic enforcement replays below).
    leaks = [
        (u, v)
        for u in q_reach
        for v in G.successors(u)
        if v in protected and (u, v) not in cut_set
    ]
    partition_consistent = len(leaks) == 0

    total_w = float(sum(node_weights[n] for n in G.nodes()))
    total_n = G.number_of_nodes()
    unq_ext = unq_reach - src_set
    q_ext = q_reach - src_set

    unq_ext_w = float(sum(node_weights[n] for n in unq_ext))
    q_ext_w = float(sum(node_weights[n] for n in q_ext))
    saved_w = unq_ext_w - q_ext_w
    w_red = (saved_w / unq_ext_w) if unq_ext_w > 0 else 0.0
    n_red = ((len(unq_ext) - len(q_ext)) / len(unq_ext)) if len(unq_ext) > 0 else 0.0

    surv_w_frac = float(sum(node_weights[n] for n in G.nodes() if n not in q_reach)) / total_w
    surv_n_frac = float(total_n - len(q_reach)) / total_n
    unq_surv_w_frac = float(sum(node_weights[n] for n in G.nodes() if n not in unq_reach)) / total_w

    wasted_bypass = sum(1 for (u, v) in cut_set if v in q_reach)
    clean_upstream = sum(1 for (u, v) in cut_set if u not in q_reach and v not in q_reach)
    effective_cuts = sum(1 for (u, v) in cut_set if u in q_reach and v in protected)
    collateral_cuts = wasted_bypass + clean_upstream
    collateral_cut_frac = (collateral_cuts / len(cut_set)) if cut_set else 0.0
    shimmed_protected_nodes = len({v for (_, v) in cut_set if v in protected})
    collateral_shim_footprint = (
        shimmed_protected_nodes / len(protected) if len(protected) > 0 else (1.0 if cut_set else 0.0)
    )

    # Empirical containment leak rate against externally declared protected target zone
    target_set: set[Any] | None = (
        {n for n in declared_protected_nodes if n in G}
        if declared_protected_nodes is not None
        else None
    )
    empirical_leak_rate: float | None = None
    declared_zone_leaked_nodes: int | None = None
    declared_zone_leaked_weight: float | None = None
    if target_set is not None:
        breached_target = q_reach & target_set
        declared_zone_leaked_nodes = len(breached_target)
        declared_zone_leaked_weight = float(sum(node_weights[n] for n in breached_target))
        empirical_leak_rate = float(len(breached_target) / max(len(target_set), 1))

    # Empirical stochastic containment replay under imperfect membrane enforcement (prob p_fail per cut edge)
    replay_leak_episode_rate: float | None = None
    replay_mean_leaked_nodes: float | None = None
    if replay_trials > 0:
        rep_rng = rng if rng is not None else np.random.default_rng(20260410)
        zone_check = target_set if target_set is not None else protected
        leaked_eps = 0
        leaked_counts: list[int] = []
        for _ in range(int(replay_trials)):
            if enforcement_failure_prob > 0.0 and cut_list_sorted:
                surviving_mask = rep_rng.random(len(cut_list_sorted)) >= enforcement_failure_prob
                active_cut = {e for e, ok in zip(cut_list_sorted, surviving_mask) if ok}
            else:
                active_cut = cut_set
            rep_reach = _bfs(active_cut)
            n_leaked = len(rep_reach & zone_check)
            leaked_counts.append(n_leaked)
            if n_leaked > 0:
                leaked_eps += 1
        replay_leak_episode_rate = float(leaked_eps / int(replay_trials))
        replay_mean_leaked_nodes = float(np.mean(leaked_counts))

    return {
        "cut_size": len(cut_set),
        "effective_cuts": int(effective_cuts),
        "wasted_bypass_cuts": int(wasted_bypass),
        "clean_upstream_cuts": int(clean_upstream),
        "false_quarantine_collateral_rate": float(collateral_cut_frac),
        "shimmed_protected_modules": int(shimmed_protected_nodes),
        "collateral_shim_footprint": float(collateral_shim_footprint),
        "unquarantined_surviving_weight_frac": float(unq_surv_w_frac),
        "surviving_weight_frac": float(surv_w_frac),
        "surviving_module_frac": float(surv_n_frac),
        "weighted_blast_reduction": float(w_red),
        "module_blast_reduction": float(n_red),
        "saved_theorem_weight": float(saved_w),
        "unquarantined_external_weight": float(unq_ext_w),
        "quarantined_external_weight": float(q_ext_w),
        "protected_modules": len(protected),
        "graph_partition_cut_consistent": bool(partition_consistent),
        "empirical_leak_rate": empirical_leak_rate,
        "declared_zone_leaked_nodes": declared_zone_leaked_nodes,
        "declared_zone_leaked_weight": declared_zone_leaked_weight,
        "replay_leak_episode_rate": replay_leak_episode_rate,
        "replay_mean_leaked_nodes": replay_mean_leaked_nodes,
    }


def run_membrane_containment_falsification_audit(
    G: nx.DiGraph,
    source_nodes: Iterable[Any],
    membrane_edges: Iterable[tuple[Any, Any]],
    node_weights: Mapping[Any, int | float],
    *,
    replay_trials: int = 200,
    seed: int = 20260410,
) -> dict[str, Any]:
    """Run an empirical containment & falsification audit (§4.3 Test 6 / P03-2).

    Evaluates the membrane against an externally fixed target protected zone `T`
    (the nodes isolated by the intact membrane) across:
      1. Intact exact enforcement (`p_fail = 0.0`): confirms 0.0% empirical leak into `T`.
      2. Imperfect shim enforcement (`p_fail = 0.05` and `p_fail = 0.15` over `replay_trials`):
         measures real non-zero empirical leak rates when individual interface shims fail.
      3. Deliberately flawed membrane falsification input (drops 1 effective cut edge):
         confirms the harness detects real breaches (`empirical_leak_rate > 0`, `leaked_nodes > 0`).
    """
    sources = [s for s in source_nodes if s in G]
    src_set = set(sources)
    cut_sorted = sorted(
        {(u, v) for (u, v) in membrane_edges if G.has_edge(u, v)},
        key=lambda e: (str(e[0]), str(e[1])),
    )
    base_ev = evaluate_weighted_quarantine_membrane(G, sources, cut_sorted, node_weights)
    # Identify externally declared protected zone T (nodes reachable without cut, not reachable with cut)
    def _reach_set(blocked: set[tuple[Any, Any]]) -> set[Any]:
        vis = set(src_set)
        dq: deque[Any] = deque(sorted(src_set, key=str))
        while dq:
            u = dq.popleft()
            for v in G.successors(u):
                if v not in vis and (u, v) not in blocked:
                    vis.add(v)
                    dq.append(v)
        return vis

    unq = _reach_set(set())
    q_intact = _reach_set(set(cut_sorted))
    target_zone = sorted(unq - q_intact, key=str)

    rng = np.random.default_rng(seed)
    ev_intact = evaluate_weighted_quarantine_membrane(
        G, sources, cut_sorted, node_weights,
        declared_protected_nodes=target_zone, enforcement_failure_prob=0.0,
        replay_trials=replay_trials, rng=rng,
    )
    ev_imp05 = evaluate_weighted_quarantine_membrane(
        G, sources, cut_sorted, node_weights,
        declared_protected_nodes=target_zone, enforcement_failure_prob=0.05,
        replay_trials=replay_trials, rng=rng,
    )
    ev_imp15 = evaluate_weighted_quarantine_membrane(
        G, sources, cut_sorted, node_weights,
        declared_protected_nodes=target_zone, enforcement_failure_prob=0.15,
        replay_trials=replay_trials, rng=rng,
    )

    # Deliberately flawed membrane: remove the highest-impact effective cut edge
    effective_edges = [(u, v) for (u, v) in cut_sorted if u in q_intact and v not in q_intact]
    if effective_edges:
        drop_edge = effective_edges[0]
        flawed_cut = [e for e in cut_sorted if e != drop_edge]
    else:
        drop_edge = None
        flawed_cut = cut_sorted[:-1] if cut_sorted else []

    ev_flawed = evaluate_weighted_quarantine_membrane(
        G, sources, flawed_cut, node_weights,
        declared_protected_nodes=target_zone, enforcement_failure_prob=0.0,
        replay_trials=50, rng=rng,
    )

    return {
        "target_protected_zone_nodes": len(target_zone),
        "intact_cut_size": len(cut_sorted),
        "intact_exact_empirical_leak_rate": float(ev_intact["empirical_leak_rate"] or 0.0),
        "imperfect_enforcement_5pct_replay_leak_episode_rate": float(ev_imp05["replay_leak_episode_rate"] or 0.0),
        "imperfect_enforcement_5pct_mean_leaked_nodes": float(ev_imp05["replay_mean_leaked_nodes"] or 0.0),
        "imperfect_enforcement_15pct_replay_leak_episode_rate": float(ev_imp15["replay_leak_episode_rate"] or 0.0),
        "imperfect_enforcement_15pct_mean_leaked_nodes": float(ev_imp15["replay_mean_leaked_nodes"] or 0.0),
        "flawed_membrane_dropped_edge": list(drop_edge) if drop_edge is not None else None,
        "flawed_membrane_empirical_leak_rate": float(ev_flawed["empirical_leak_rate"] or 0.0),
        "flawed_membrane_leaked_nodes": int(ev_flawed["declared_zone_leaked_nodes"] or 0),
        "flawed_membrane_leaked_weight": float(ev_flawed["declared_zone_leaked_weight"] or 0.0),
        "falsification_input_produced_measurable_leak": bool(
            (ev_flawed["declared_zone_leaked_nodes"] or 0) > 0
        ),
        "base_weighted_blast_reduction": float(base_ev["weighted_blast_reduction"]),
    }


def _compute_dag_flow_centrality_edges(
    subG: nx.DiGraph,
    src_set: set[Any],
    node_weights: Mapping[Any, int | float],
) -> list[tuple[float, tuple[Any, Any]]]:
    """Compute weighted DAG upstream-downstream bottleneck flow score per active edge."""
    topo = list(nx.topological_sort(subG))
    # Upstream source-path exposure count (log-scaled to avoid overflow on deep DAGs)
    up_paths: dict[Any, float] = {n: (1.0 if n in src_set else 0.0) for n in topo}
    for u in topo:
        val = up_paths[u]
        if val <= 0.0:
            continue
        for v in subG.successors(u):
            up_paths[v] += min(val, 1e9)
    # Exact downstream weighted reachability approximation via reverse DP (sum of child weights / in_deg)
    down_load: dict[Any, float] = {n: float(node_weights[n]) for n in topo}
    for u in reversed(topo):
        if u in src_set:
            continue
        for v in subG.successors(u):
            ind = max(1, subG.in_degree(v))
            down_load[u] += down_load[v] / ind

    scored: list[tuple[float, tuple[Any, Any]]] = []
    for u, v in subG.edges():
        if v in src_set:
            continue
        score = math.log1p(up_paths[u]) * down_load[v]
        scored.append((score, (u, v)))
    scored.sort(key=lambda x: (-x[0], str(x[1][0]), str(x[1][1])))
    return scored


def select_quarantine_strategy_edges(
    G: nx.DiGraph,
    source_nodes: Iterable[Any],
    budget: int,
    strategy: str,
    node_weights: Mapping[Any, int | float],
    *,
    rng: np.random.Generator | None = None,
    max_dominator_cands: int = 40,
) -> list[tuple[Any, Any]]:
    """Synthesize up to `budget` quarantine edges under one of 5 benchmark strategies:
      1. `unquarantined`: returns `[]`.
      2. `random`: uniform random `budget` edges from the active reachable subgraph.
      3. `high_out_degree`: top-`budget` active edges ordered by upstream out-degree `d_out(u)`.
      4. `flow_centrality`: top-`budget` active edges ordered by directed DAG flow centrality.
      5. `spectral_mincut`: Spectral Fiedler + Cross-Area & Dominator Exact Min-Cut Boundary
         quarantine membranes maximizing exact verified-theorem weight saved per edge cut.
    """
    if budget <= 0 or strategy == "unquarantined":
        return []
    sources = [s for s in source_nodes if s in G]
    if not sources:
        return []
    src_set = set(sources)

    # Extract active reachable subgraph
    init_reach: set[Any] = set(src_set)
    dq0: deque[Any] = deque(src_set)
    while dq0:
        u = dq0.popleft()
        for v in G.successors(u):
            if v not in init_reach:
                init_reach.add(v)
                dq0.append(v)

    active_edges = sorted(
        [(u, v) for u in init_reach for v in G.successors(u) if v in init_reach and v not in src_set],
        key=lambda e: (str(e[0]), str(e[1])),
    )
    if not active_edges:
        return []

    if strategy == "seal_source_if_affordable":
        src_bdy = sorted(
            [(u, v) for u in src_set for v in G.successors(u) if v in init_reach and v not in src_set],
            key=lambda e: (str(e[0]), str(e[1])),
        )
        return src_bdy if len(src_bdy) <= budget else []

    if strategy == "random":
        if rng is None:
            rng = np.random.default_rng(20260409)
        k_take = min(budget, len(active_edges))
        idxs = rng.choice(len(active_edges), size=k_take, replace=False)
        return sorted([active_edges[int(i)] for i in idxs], key=lambda e: (str(e[0]), str(e[1])))

    if strategy == "high_out_degree":
        out_deg = dict(G.out_degree())
        scored = sorted(
            active_edges,
            key=lambda e: (-out_deg[e[0]], -float(node_weights[e[1]]), str(e[0]), str(e[1])),
        )
        return scored[:budget]

    if strategy == "flow_centrality":
        subG = G.subgraph(init_reach)
        scored_fc = _compute_dag_flow_centrality_edges(subG, src_set, node_weights)
        return [e for _, e in scored_fc[:budget]]

    if strategy != "spectral_mincut":
        raise ValueError(f"Unknown quarantine strategy: {strategy}")

    # Strategy 5: Spectral / Min-Cut Boundary-Area Quarantine Membranes
    adj: dict[Any, list[Any]] = {
        u: [v for v in G.successors(u) if v in init_reach] for u in init_reach
    }

    def _active_reach(blocked: set[tuple[Any, Any]]) -> set[Any]:
        vis = set(src_set)
        dq = deque(src_set)
        while dq:
            u = dq.popleft()
            for v in adj[u]:
                if v not in vis and (u, v) not in blocked:
                    vis.add(v)
                    dq.append(v)
        return vis

    selected: set[tuple[Any, Any]] = set()
    rem = int(budget)
    last_heavy_reach_n = -1
    heavy_calls = 0

    while rem > 0:
        reach = _active_reach(selected)
        ext_nodes = sorted([n for n in reach if n not in src_set], key=str)
        if not ext_nodes:
            break

        H = nx.DiGraph()
        super_s = "__SUPER_SRC__"
        H.add_node(super_s)
        big_cap = len(reach) + 20
        for s in src_set:
            H.add_edge(super_s, s, capacity=big_cap)
        for u in reach:
            for v in adj[u]:
                if v in reach and (u, v) not in selected:
                    H.add_edge(u, v, capacity=1)

        seen_blocks: set[frozenset[tuple[Any, Any]]] = set()
        cand_blocks: list[tuple[tuple[Any, Any], ...]] = []

        def _add_block(edges_iter: Iterable[tuple[Any, Any]]) -> None:
            blk = tuple(sorted(set(edges_iter), key=lambda e: (str(e[0]), str(e[1]))))
            if 1 <= len(blk) <= rem:
                key = frozenset(blk)
                if key not in seen_blocks:
                    seen_blocks.add(key)
                    cand_blocks.append(blk)

        # (a) Complete source-boundary seal if within remaining budget
        src_bdy = [
            (u, v)
            for u in src_set
            for v in adj[u]
            if v in reach and v not in src_set and (u, v) not in selected
        ]
        _add_block(src_bdy)

        # (b) Weighted Lengauer-Tarjan dominator tree incoming cuts
        idom = nx.immediate_dominators(H, super_s)
        dom_ch: dict[Any, list[Any]] = defaultdict(list)
        for node, par in idom.items():
            if node != par:
                dom_ch[par].append(node)
        dom_weight: dict[Any, float] = {}
        st: list[tuple[Any, bool]] = [(super_s, False)]
        while st:
            node, exp = st.pop()
            if exp:
                base_w = 0.0 if (node == super_s or node in src_set) else float(node_weights[node])
                dom_weight[node] = base_w + sum(dom_weight[ch] for ch in dom_ch[node])
            else:
                st.append((node, True))
                for ch in dom_ch[node]:
                    st.append((ch, False))

        dom_scored: list[tuple[float, Any, list[tuple[Any, Any]]]] = []
        for v in ext_nodes:
            in_e = [(u, v) for u in H.predecessors(v) if u != super_s]
            if 1 <= len(in_e) <= rem:
                dom_scored.append((dom_weight.get(v, 1.0) / len(in_e), v, in_e))
        dom_scored.sort(key=lambda x: (-x[0], len(x[2]), str(x[1])))
        for _, _, in_e in dom_scored[:max_dominator_cands]:
            _add_block(in_e)

        # Refresh expensive exact area/spectral min-cut candidates initially and whenever
        # active reachability drops meaningfully (up to 4 heavy sweeps per budget solve).
        do_heavy = (
            heavy_calls == 0
            or (heavy_calls < 4 and len(reach) <= 0.85 * last_heavy_reach_n)
        )
        if do_heavy:
            heavy_calls += 1
            last_heavy_reach_n = len(reach)

            # (c) Exact cross-area & sub-area s*-D min-cut boundary membranes
            area_groups: dict[str, list[Any]] = defaultdict(list)
            subarea_groups: dict[str, list[Any]] = defaultdict(list)
            for v in ext_nodes:
                parts = str(v).split(".")
                if len(parts) >= 2:
                    area_groups[parts[1]].append(v)
                if len(parts) >= 3:
                    subarea_groups[f"{parts[1]}.{parts[2]}"].append(v)

            top_areas = sorted(
                area_groups.items(),
                key=lambda kv: -sum(node_weights[n] for n in kv[1]),
            )[:8]
            top_subareas = sorted(
                subarea_groups.items(),
                key=lambda kv: -sum(node_weights[n] for n in kv[1]),
            )[:5]

            for grp_name, tnodes in top_areas + top_subareas:
                if len(tnodes) < 5:
                    continue
                sink = f"__AREA_SINK_{grp_name}__"
                for tv in tnodes:
                    H.add_edge(tv, sink, capacity=big_cap)
                try:
                    cv, (ps, pt) = nx.minimum_cut(H, super_s, sink, capacity="capacity")
                except (nx.NetworkXError, nx.NetworkXUnbounded):
                    cv = rem + 1
                    ps, pt = set(), set()
                H.remove_node(sink)
                if 1 <= cv <= rem:
                    mc_e = [
                        (u, w)
                        for u in ps
                        if u != super_s
                        for w in H.successors(u)
                        if w in pt and w != sink
                    ]
                    _add_block(mc_e)

            # (d) Fast spectral Fiedler sweep via largest eigenvalues of normalized adjacency
            #     M_norm = D^{-1/2} A D^{-1/2} (2nd largest = 2nd smallest of L_sym = I - M_norm)
            if len(ext_nodes) >= 12:
                idx_map = {n: i for i, n in enumerate(ext_nodes)}
                n_ext = len(ext_nodes)
                rows_s, cols_s = [], []
                for u in ext_nodes:
                    iu = idx_map[u]
                    for v in adj[u]:
                        if v in idx_map and (u, v) not in selected:
                            iv = idx_map[v]
                            rows_s.extend([iu, iv])
                            cols_s.extend([iv, iu])
                if rows_s:
                    A_sp = sparse.csr_matrix(
                        (np.ones(len(rows_s), dtype=float), (rows_s, cols_s)),
                        shape=(n_ext, n_ext),
                    )
                    deg = np.asarray(A_sp.sum(axis=1)).ravel()
                    inv_sqrt = np.where(deg > 0, 1.0 / np.sqrt(np.maximum(deg, 1e-12)), 0.0)
                    D_inv = sparse.diags(inv_sqrt)
                    M_norm = D_inv @ A_sp @ D_inv
                    try:
                        v0_det = np.random.default_rng(20260409 + n_ext).standard_normal(n_ext)
                        vals_ev, vecs = eigsh(M_norm, k=2, which="LA", tol=1e-2, maxiter=200, v0=v0_det)
                        # Second largest eigenvalue corresponds to the Fiedler vector
                        f_idx = int(np.argsort(vals_ev)[-2])
                        fiedler = vecs[:, f_idx]
                        order = np.argsort(fiedler)
                        for q_frac in (0.30, 0.50, 0.70):
                            cut_idx = max(4, min(n_ext - 4, int(round(q_frac * n_ext))))
                            for side_nodes in (
                                [ext_nodes[int(i)] for i in order[:cut_idx]],
                                [ext_nodes[int(i)] for i in order[cut_idx:]],
                            ):
                                sink = "__SPEC_SINK__"
                                for tv in side_nodes:
                                    H.add_edge(tv, sink, capacity=big_cap)
                                try:
                                    cv, (ps, pt) = nx.minimum_cut(
                                        H, super_s, sink, capacity="capacity"
                                    )
                                except (nx.NetworkXError, nx.NetworkXUnbounded):
                                    cv = rem + 1
                                    ps, pt = set(), set()
                                H.remove_node(sink)
                                if 1 <= cv <= rem:
                                    mc_e = [
                                        (u, w)
                                        for u in ps
                                        if u != super_s
                                        for w in H.successors(u)
                                        if w in pt and w != sink
                                    ]
                                    _add_block(mc_e)
                    except Exception:
                        pass

            # (e) Ancestor-restricted exact s*-v min-cut for top high-weight dominators
            high_dom = sorted(
                [
                    (dom_weight.get(v, 1.0), v)
                    for v in ext_nodes
                    if H.in_degree(v) > rem and dom_weight.get(v, 1.0) >= 250.0
                ],
                key=lambda x: (-x[0], str(x[1])),
            )[:3]
            for _, v in high_dom:
                anc = nx.ancestors(H, v)
                anc.add(v)
                H_anc = H.subgraph(anc)
                try:
                    cv, (ps, pt) = nx.minimum_cut(H_anc, super_s, v, capacity="capacity")
                except (nx.NetworkXError, nx.NetworkXUnbounded):
                    continue
                if 1 <= cv <= rem:
                    mc_e = [
                        (u, w)
                        for u in ps
                        if u != super_s
                        for w in H_anc.successors(u)
                        if w in pt
                    ]
                    _add_block(mc_e)

        if not cand_blocks:
            break

        # Evaluate exact theorem-weight saved per edge cut across all candidate blocks
        base_w = float(sum(node_weights[n] for n in reach))
        best_ratio = -1.0
        best_saved = -1.0
        best_blk: tuple[tuple[Any, Any], ...] | None = None
        for blk in cand_blocks:
            new_reach = _active_reach(selected | set(blk))
            saved_w = base_w - float(sum(node_weights[n] for n in new_reach))
            ratio = saved_w / len(blk)
            if ratio > best_ratio + 1e-12 or (abs(ratio - best_ratio) <= 1e-12 and saved_w > best_saved):
                best_ratio = ratio
                best_saved = saved_w
                best_blk = blk

        if best_blk is None or best_saved <= 0.0:
            break
        selected.update(best_blk)
        rem -= len(best_blk)

    return sorted(selected, key=lambda e: (str(e[0]), str(e[1])))
