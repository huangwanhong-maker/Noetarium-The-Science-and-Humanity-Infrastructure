"""Horizon-stratified invariants, survival-constrained probing, switching-cost
reversals, non-ergodic multiplicative survival, and Wimsatt DAG entrenchment.

Reusable scientific engine for Wave 6 Paper P23 (ADR 0244), paired directly
with the machine-checked F2 Lean 4.36.0 module
``Noetarium.Field.HorizonEntrenchment``.
"""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from fractions import Fraction
import math
from pathlib import Path
import re
from typing import Any, Iterable, Mapping, Sequence

import numpy as np
from scipy import stats


# ---------------------------------------------------------------------------
# 1. Horizon-Indexed Operational Depth Quantifiers (D_H, M_H)
# ---------------------------------------------------------------------------

def compute_horizon_depth_curves(
    edges: Mapping[str, Sequence[tuple[str, float]]],
    invariant_nodes: Iterable[str],
    start_node: str,
    max_horizon: int,
    safe_nodes: Iterable[str] | None = None,
    target_nodes: Iterable[str] | None = None,
) -> dict[str, Any]:
    """Compute exact horizon-indexed stability depth D_H and migration cost M_H.

    Implements the finite Bellman shortest-path recurrence:
        D_0(y) = inf if y in I else 0
        D_{h+1}(y) = min(D_h(y), min_{e: y -> z} (c(e) + D_h(z)))  for y in I.
    """
    all_nodes: set[str] = set(edges.keys()) | {start_node}
    for src, outs in edges.items():
        all_nodes.add(src)
        for dst, _ in outs:
            all_nodes.add(dst)

    inv_set = set(invariant_nodes)
    safe_set = set(safe_nodes) if safe_nodes is not None else set(all_nodes)
    tgt_set = set(target_nodes) if target_nodes is not None else set()

    d_cur = {u: (math.inf if u in inv_set else 0.0) for u in all_nodes}
    m_cur = {
        u: (0.0 if (u in safe_set and u in tgt_set) else math.inf)
        for u in all_nodes
    }

    d_curve: list[float] = [d_cur[start_node]]
    m_curve: list[float] = [m_cur[start_node]]

    for _ in range(max_horizon):
        d_next: dict[str, float] = {}
        m_next: dict[str, float] = {}
        for u in all_nodes:
            if u not in inv_set:
                d_next[u] = 0.0
            else:
                best_d = d_cur[u]
                for v, c in edges.get(u, ()):
                    cand = c + d_cur[v]
                    if cand < best_d:
                        best_d = cand
                d_next[u] = best_d

            if u not in safe_set:
                m_next[u] = math.inf
            elif u in tgt_set:
                m_next[u] = 0.0
            else:
                best_m = m_cur[u]
                for v, c in edges.get(u, ()):
                    cand = c + m_cur[v]
                    if cand < best_m:
                        best_m = cand
                m_next[u] = best_m

        d_cur = d_next
        m_cur = m_next
        d_curve.append(d_cur[start_node])
        m_curve.append(m_cur[start_node])

    return {
        "horizons": list(range(max_horizon + 1)),
        "stability_depth_D_H": d_curve,
        "migration_cost_M_H": m_curve,
    }


def compute_horizon_stealth_and_breach_curves(
    edges: Mapping[str, Sequence[tuple[str, float, str]]],
    invariant_nodes: Iterable[str],
    start_node: str,
    max_horizon: int,
) -> dict[str, Any]:
    """Compute exact horizon-indexed exit depth D_H and stealth cost U_H under BOTH
    endpoint invariance and history-sensitive (breach-flag) invariance.

    Each directed edge from `u` is a triple `(v, cost, obs_symbol)` with `cost >= 0`.
    For any transcript `o = (obs_1, ..., obs_k)` (`0 <= k <= H`):
      - Endpoint test:
          `a_o` = min cost of a path of length `<= H` from `start_node` with transcript `o`
                  ending INSIDE `I` (`node in I`, even if an intermediate vertex exited `I`).
          `b_o` = min cost of a path of length `<= H` from `start_node` with transcript `o`
                  ending OUTSIDE `I` (`node not in I`).
      - History-sensitive (breach-flag) test:
          State is lifted to `(node, breached)` where `breached` latches `True` upon visiting
          any node outside `I`; `a_o_hist` requires `breached == False`, `b_o_hist` requires
          `breached == True`.
    In BOTH semantics:
      `D_H = min_o b_o`,   `U_H = min_o max(a_o, b_o) >= D_H` (stealth costs at least exit depth).
    """
    inv_set = set(invariant_nodes)
    start_breached = start_node not in inv_set

    # Map (transcript, node, breached) -> min cost at exact length h
    layer: dict[tuple[tuple[str, ...], str, bool], float] = {
        ((), start_node, start_breached): 0.0
    }
    # Cumulative min costs over lengths <= h
    ep_in: dict[tuple[str, ...], float] = {}
    ep_out: dict[tuple[str, ...], float] = {}
    hist_safe: dict[tuple[str, ...], float] = {}
    hist_breached: dict[tuple[str, ...], float] = {}

    def _update_min(table: dict[tuple[str, ...], float], key: tuple[str, ...], val: float) -> None:
        if val < table.get(key, math.inf):
            table[key] = val

    def _absorb(states: Mapping[tuple[tuple[str, ...], str, bool], float]) -> None:
        for (tr, node, breached), cost in states.items():
            if node in inv_set:
                _update_min(ep_in, tr, cost)
            else:
                _update_min(ep_out, tr, cost)
            if not breached:
                _update_min(hist_safe, tr, cost)
            else:
                _update_min(hist_breached, tr, cost)

    def _eval_du(
        safe_tbl: Mapping[tuple[str, ...], float],
        viol_tbl: Mapping[tuple[str, ...], float],
    ) -> tuple[float, float, tuple[str, ...] | None]:
        d_val = min(viol_tbl.values(), default=math.inf)
        u_val = math.inf
        best_o: tuple[str, ...] | None = None
        for tr, b_cost in viol_tbl.items():
            a_cost = safe_tbl.get(tr, math.inf)
            cand = max(a_cost, b_cost)
            if cand < u_val:
                u_val = cand
                best_o = tr
        return d_val, u_val, best_o

    _absorb(layer)
    d_ep_curve: list[float] = []
    u_ep_curve: list[float] = []
    d_hist_curve: list[float] = []
    u_hist_curve: list[float] = []
    ep_witness_o: list[list[str] | None] = []
    hist_witness_o: list[list[str] | None] = []
    exit_and_return_paths_observed = False

    for h in range(max_horizon + 1):
        d_ep, u_ep, o_ep = _eval_du(ep_in, ep_out)
        d_hi, u_hi, o_hi = _eval_du(hist_safe, hist_breached)
        assert u_ep >= d_ep - 1e-12, f"Endpoint stealth bound U_H >= D_H failed at H={h}"
        assert u_hi >= d_hi - 1e-12, f"History stealth bound U_H >= D_H failed at H={h}"
        d_ep_curve.append(d_ep)
        u_ep_curve.append(u_ep)
        d_hist_curve.append(d_hi)
        u_hist_curve.append(u_hi)
        ep_witness_o.append(list(o_ep) if o_ep is not None else None)
        hist_witness_o.append(list(o_hi) if o_hi is not None else None)

        if h == max_horizon:
            break
        next_layer: dict[tuple[tuple[str, ...], str, bool], float] = {}
        for (tr, u, breached), cost in layer.items():
            for v, c_edge, sym in edges.get(u, ()):
                if c_edge < 0.0:
                    raise ValueError(f"Negative edge cost {c_edge} on {u}->{v}")
                new_breached = breached or (v not in inv_set)
                if new_breached and (v in inv_set):
                    exit_and_return_paths_observed = True
                key = (tr + (sym,), v, new_breached)
                cand_cost = cost + c_edge
                if cand_cost < next_layer.get(key, math.inf):
                    next_layer[key] = cand_cost
        layer = next_layer
        _absorb(layer)

    clean = lambda seq: [None if math.isinf(v) else float(v) for v in seq]
    return {
        "horizons": list(range(max_horizon + 1)),
        "endpoint_D_H": clean(d_ep_curve),
        "endpoint_U_H": clean(u_ep_curve),
        "endpoint_U_ge_D_all_horizons": all(u >= d - 1e-12 for u, d in zip(u_ep_curve, d_ep_curve)),
        "endpoint_witness_transcripts": ep_witness_o,
        "history_breach_D_H": clean(d_hist_curve),
        "history_breach_U_H": clean(u_hist_curve),
        "history_U_ge_D_all_horizons": all(u >= d - 1e-12 for u, d in zip(u_hist_curve, d_hist_curve)),
        "history_witness_transcripts": hist_witness_o,
        "exit_and_return_path_observed": bool(exit_and_return_paths_observed),
    }


def exit_and_return_stealth_witness() -> dict[str, Any]:
    """Canonical exit-and-return witness proving:
      1. `U_H >= D_H` across every horizon `H` under BOTH endpoint and history-sensitive tests;
      2. Worked separation where `U_H` drops from `inf` (`H=1`) to `2.0` (`H=2`) while `D_H` stays `2.0`;
      3. An exit-and-return path (`s0 -> out_tmp -> s0`, transcript `("a", "b")`, total cost `2.0`)
         is classified as safe under the endpoint test (enabling stealth pair with `s0 -> safe_mid -> out_end`
         at `U_2^endpoint = 2.0`), yet flagged breached under the history-sensitive breach-flag test
         (`U_2^history = inf`), separating endpoint predicates from history-invariant conservation.
    """
    # Witness 1: Worked example from Review X (D_1 = D_2 = 2, U_1 = inf, U_2 = 2)
    #   H=1: only exit is s0 -> out_direct (cost 2, obs "x"); safe path s0 -> safe_mid (cost 1, obs "a") -> U_1 = inf, D_1 = 2.
    #   H=2: s0 -> safe_mid -> out_end (cost 2, obs "a","b") pairs with s0 -> safe_mid -> safe_end (cost 2, obs "a","b")
    #        -> D_2 = 2, U_2 = 2!
    edges_worked = {
        "s0": [
            ("out_direct", 2.0, "x"),
            ("safe_mid", 1.0, "a"),
        ],
        "safe_mid": [
            ("safe_end", 1.0, "b"),
            ("out_end", 1.0, "b"),
        ],
        "safe_end": [],
        "out_direct": [],
        "out_end": [],
    }
    worked = compute_horizon_stealth_and_breach_curves(
        edges_worked, ["s0", "safe_mid", "safe_end"], "s0", max_horizon=2
    )

    # Witness 2: Exit-and-return endpoint vs history-sensitive breach-flag separation:
    #   Path 1 (exit-and-return): s0 -> out_tmp (cost 1, "a") -> s0 (cost 1, "b"), total cost 2, ends IN I, breached=True.
    #   Path 2 (exit-and-stay):   s0 -> out_tmp (cost 1, "a") -> out_end (cost 1, "b"), total cost 2, ends OUT of I, breached=True.
    #   Under endpoint test: Path 1 ends inside I and shares transcript ("a","b") with Path 2 -> U_2^endpoint = 2.0 >= D_2^endpoint = 1.0!
    #   Under history-sensitive breach-flag test: BOTH paths visit out_tmp (breached=True), so NO unbreached path produces ("a","b")
    #   -> U_2^history = inf!
    edges_reenter = {
        "s0": [("out_tmp", 1.0, "a")],
        "out_tmp": [
            ("s0", 1.0, "b"),       # re-enters I!
            ("out_end", 1.0, "b"),  # stays outside I
        ],
        "out_end": [],
    }
    reenter = compute_horizon_stealth_and_breach_curves(
        edges_reenter, ["s0"], "s0", max_horizon=2
    )
    assert worked["endpoint_D_H"] == [None, 2.0, 2.0]
    assert worked["endpoint_U_H"] == [None, None, 2.0]
    assert reenter["endpoint_D_H"] == [None, 1.0, 1.0]
    assert reenter["endpoint_U_H"] == [None, None, 2.0]
    assert reenter["history_breach_D_H"] == [None, 1.0, 1.0]
    assert reenter["history_breach_U_H"] == [None, None, None]
    assert reenter["exit_and_return_path_observed"] is True
    return {
        "worked_U_drops_inf_to_2_while_D_stays_2": worked,
        "exit_and_return_endpoint_vs_breach_flag": reenter,
        "stealth_always_ge_exit_depth_verified": bool(
            worked["endpoint_U_ge_D_all_horizons"]
            and worked["history_U_ge_D_all_horizons"]
            and reenter["endpoint_U_ge_D_all_horizons"]
            and reenter["history_U_ge_D_all_horizons"]
        ),
    }


# ---------------------------------------------------------------------------
# 2. Embedded-Observer Horizon Principle & Survival-Constrained Probing
# ---------------------------------------------------------------------------

def survival_constrained_probing_error(
    delta: float,
    r_risk: float,
    alpha_budget: float,
) -> dict[str, float | bool]:
    """Exact optimal Bayes error under survival-constrained probing.

    Matches Theorem ``survival_constrained_probing_bound`` in
    ``Noetarium.Field.HorizonEntrenchment``:
        err_* = 1/2 - delta * (1 - r) * min(1, alpha / r)    for r > 0,
        err_* = 1/2 - delta                                   for r = 0.

    Parameters
    ----------
    delta : float
        Signal bias in [0, 0.5] of a surviving diagnostic probe.
    r_risk : float
        Probability in [0, 1] that deploying the probe destroys the observer.
    alpha_budget : float
        Hard ceiling in [0, 1] on allowable mortality probability ``v * r``.
    """
    if not (0.0 <= delta <= 0.5):
        raise ValueError(f"delta must lie in [0, 0.5], got {delta}")
    if not (0.0 <= r_risk <= 1.0):
        raise ValueError(f"r_risk must lie in [0, 1], got {r_risk}")
    if not (0.0 <= alpha_budget <= 1.0):
        raise ValueError(f"alpha_budget must lie in [0, 1], got {alpha_budget}")

    if r_risk == 0.0:
        v_star = 1.0
        constraint_binds = False
    else:
        ratio = alpha_budget / r_risk
        v_star = min(1.0, ratio)
        constraint_binds = r_risk > alpha_budget

    unconstrained_gain = delta * (1.0 - r_risk)
    achievable_gain = unconstrained_gain * v_star
    err_star = 0.5 - achievable_gain
    tv_distance = 2.0 * achievable_gain
    mortality_used = v_star * r_risk

    return {
        "delta": float(delta),
        "r_risk": float(r_risk),
        "alpha_budget": float(alpha_budget),
        "v_star": float(v_star),
        "err_star": float(err_star),
        "tv_distance": float(tv_distance),
        "achievable_gain": float(achievable_gain),
        "unconstrained_gain": float(unconstrained_gain),
        "shrinkage_factor": float(v_star),
        "mortality_used": float(mortality_used),
        "constraint_binds": bool(constraint_binds),
    }


def simulate_survival_constrained_probing(
    delta: float,
    r_risk: float,
    alpha_budget: float,
    n_trials: int = 50000,
    seed: int = 20261213,
) -> dict[str, float]:
    """Monte Carlo verification of the 4-outcome survival-constrained probing bound."""
    exact = survival_constrained_probing_error(delta, r_risk, alpha_budget)
    v_star = float(exact["v_star"])
    rng = np.random.default_rng(seed)

    # Equal prior over M_0 (0) and M_1 (1)
    true_model = rng.integers(0, 2, size=n_trials)
    probe_deployed = rng.random(size=n_trials) < v_star
    killed = probe_deployed & (rng.random(size=n_trials) < r_risk)
    survived_probe = probe_deployed & (~killed)

    # Under M_0 bit=0 with prob 0.5+delta; under M_1 bit=1 with prob 0.5+delta
    correct_prob = np.where(survived_probe, 0.5 + delta, 0.5)
    decisions_correct = rng.random(size=n_trials) < correct_prob
    # Fair guess on non-probed or killed outcomes
    empirical_err = float(1.0 - np.mean(decisions_correct))
    empirical_mortality = float(np.mean(killed))

    return {
        "n_trials": int(n_trials),
        "exact_err_star": float(exact["err_star"]),
        "empirical_err": empirical_err,
        "abs_error_diff": float(abs(empirical_err - float(exact["err_star"]))),
        "exact_mortality": float(exact["mortality_used"]),
        "empirical_mortality": empirical_mortality,
        "v_star": v_star,
    }


def unequal_hazard_probing_risk(
    delta: float,
    r0: float,
    r1: float,
    v: float = 1.0,
    prior0: float = 0.5,
    alpha_budget: float | None = None,
    n_mc_trials: int = 0,
    seed: int = 20261215,
) -> dict[str, Any]:
    """Exact survivor-conditional vs. population vs. external-transcript Bayes risk under unequal hazards (R54).

    Distinguishes who observes the outcome and who bears loss when destruction probabilities
    differ across worlds (`r0` in world 0, `r1` in world 1) and probing rate is `v in [0, 1]`:
      - Outcome space per world: `[no_probe, dead, alive_bit0, alive_bit1]`.
      - Requires strictly positive survival probability `p_surv = prior0*(1 - v*r0) + (1 - prior0)*(1 - v*r1) > 0`
        for conditional survivor risk to be well-defined (`1 - v*r > 0` on at least one world).
      - Canonical ChatGPT Vol VIII test (`delta=0.0, r0=0.1, r1=0.7, v=1.0, prior0=0.5`):
          * Survivor posterior for world 0: `0.9 / (0.9 + 0.3) = 0.75`,
          * Embedded survivor conditional Bayes error: `0.25`,
          * Zero-bias common-hazard / prior population risk: `0.50`,
          * Embedded population risk (dead observer defaults to chance `0.5`): `0.6*0.25 + 0.4*0.5 = 0.35`,
          * External all-transcript classifier observing death too: `(0.1 + 0.3)/2 = 0.20`
            (NOT implementable by the lost embedded observer!).
    """
    if not (0.0 <= delta <= 0.5):
        raise ValueError(f"delta must lie in [0, 0.5], got {delta}")
    if not (0.0 <= r0 <= 1.0 and 0.0 <= r1 <= 1.0):
        raise ValueError(f"r0, r1 must lie in [0, 1], got ({r0}, {r1})")
    if not (0.0 <= v <= 1.0):
        raise ValueError(f"v must lie in [0, 1], got {v}")
    if not (0.0 < prior0 < 1.0):
        raise ValueError(f"prior0 must lie strictly in (0, 1), got {prior0}")

    prior1 = 1.0 - prior0
    surv0 = 1.0 - v * r0
    surv1 = 1.0 - v * r1
    p_surv = prior0 * surv0 + prior1 * surv1
    p_dead = 1.0 - p_surv
    if p_surv <= 0.0:
        raise ValueError(
            f"Conditional survivor risk requires positive survival mass (1 - v*r > 0); got p_surv={p_surv}"
        )

    # 4-outcome distributions over [no_probe, dead, alive_bit0, alive_bit1]
    P = np.array(
        [1.0 - v, v * r0, v * (1.0 - r0) * (0.5 + delta), v * (1.0 - r0) * (0.5 - delta)],
        dtype=float,
    )
    Q = np.array(
        [1.0 - v, v * r1, v * (1.0 - r1) * (0.5 - delta), v * (1.0 - r1) * (0.5 + delta)],
        dtype=float,
    )
    alive_idx = [0, 2, 3]
    alive_err_mass = float(sum(min(prior0 * P[i], prior1 * Q[i]) for i in alive_idx))
    dead_err_mass = float(min(prior0 * P[1], prior1 * Q[1]))

    survivor_cond_err = alive_err_mass / p_surv
    external_all_transcript_err = alive_err_mass + dead_err_mass
    # Embedded population risks under three explicitly named death-loss rules:
    #   1. Fixed prior-error penalty `m = min(prior0, prior1)` on lost observers (`0.02` at prior=0.9, delta=0.5, r=0.2)
    #   2. Fair-coin chance penalty `0.5` on lost observers (`0.10` at prior=0.9, delta=0.5, r=0.2; `0.35` at prior=0.5, delta=0, r0=0.1, r1=0.7)
    #   3. Unit loss `1.0` on lost observers (`0.20` at prior=0.9, delta=0.5, r=0.2; `0.55` at prior=0.5, delta=0, r0=0.1, r1=0.7)
    m_prior = min(prior0, prior1)
    embedded_pop_dead_prior_err = alive_err_mass + p_dead * m_prior
    embedded_pop_dead_fair_coin = alive_err_mass + p_dead * 0.5
    embedded_pop_dead_unit = alive_err_mass + p_dead * 1.0

    # Exact common-hazard reference Bayes risk (equal hazard r_avg = prior0*r0 + prior1*r1 across worlds):
    # Sum min(prior0 * P_ref[o], prior1 * Q_ref[o]) separately per observation o in {no_probe, dead, alive_b0, alive_b1}.
    # Identically equals (1 - s)*m + s*min(m, 0.5 - delta) where s = v*(1 - r_avg), m = min(prior0, prior1):
    # guaranteed nonnegative, prior-symmetric under equal hazards, and exact at endpoints (0.02 at prior=0.9, delta=0.5, r=0.2).
    r_avg = prior0 * r0 + prior1 * r1
    P_ref = np.array(
        [1.0 - v, v * r_avg, v * (1.0 - r_avg) * (0.5 + delta), v * (1.0 - r_avg) * (0.5 - delta)],
        dtype=float,
    )
    Q_ref = np.array(
        [1.0 - v, v * r_avg, v * (1.0 - r_avg) * (0.5 - delta), v * (1.0 - r_avg) * (0.5 + delta)],
        dtype=float,
    )
    ref_alive_err = float(sum(min(prior0 * P_ref[i], prior1 * Q_ref[i]) for i in alive_idx))
    ref_dead_prior_err = float(min(prior0 * P_ref[1], prior1 * Q_ref[1]))
    prior_population_err = ref_alive_err + ref_dead_prior_err
    common_hazard_dead_chance_err = ref_alive_err + (v * r_avg) * 0.5
    common_hazard_dead_unit_err = ref_alive_err + (v * r_avg) * 1.0

    # Enforce loss-range invariants strictly: every risk lies in [0, 1] (and Bayes risks <= m_prior or 0.5)
    for _name, _val in (
        ("survivor_conditional_bayes_error", survivor_cond_err),
        ("common_hazard_population_reference_error", prior_population_err),
        ("embedded_population_risk_dead_prior_error", embedded_pop_dead_prior_err),
        ("embedded_population_risk_dead_chance", embedded_pop_dead_fair_coin),
        ("embedded_population_risk_dead_unit_loss", embedded_pop_dead_unit),
        ("external_all_transcript_bayes_error", external_all_transcript_err),
    ):
        if not (-1e-15 <= _val <= 1.0 + 1e-15):
            raise RuntimeError(f"Risk invariant violated for {_name}: {_val}")

    # Survivor posteriors given bit0 or bit1 when probed and alive
    def _post0(idx: int) -> float | None:
        den = prior0 * P[idx] + prior1 * Q[idx]
        return None if den <= 0.0 else float((prior0 * P[idx]) / den)

    out: dict[str, Any] = {
        "delta": float(delta),
        "r0": float(r0),
        "r1": float(r1),
        "v": float(v),
        "prior0": float(prior0),
        "P_world0_noProbe_dead_b0_b1": [float(x) for x in P],
        "Q_world1_noProbe_dead_b0_b1": [float(x) for x in Q],
        "survival_prob_world0": float(surv0),
        "survival_prob_world1": float(surv1),
        "overall_survival_prob": float(p_surv),
        "overall_mortality_prob": float(p_dead),
        "survivor_posterior_world0_given_alive_bit0": _post0(2),
        "survivor_posterior_world0_given_alive_bit1": _post0(3),
        "survivor_conditional_bayes_error": float(survivor_cond_err),
        "common_hazard_population_reference_error": float(prior_population_err),
        "common_hazard_population_reference_error_dead_chance": float(common_hazard_dead_chance_err),
        "common_hazard_population_reference_error_dead_unit_loss": float(common_hazard_dead_unit_err),
        "embedded_population_risk_dead_prior_error": float(embedded_pop_dead_prior_err),
        "embedded_population_risk_dead_chance": float(embedded_pop_dead_fair_coin),
        "embedded_population_risk_dead_unit_loss": float(embedded_pop_dead_unit),
        "external_all_transcript_bayes_error": float(external_all_transcript_err),
        "external_classifier_implementable_by_lost_observer": False,
        "loss_bearer_and_cap_semantics": (
            "Conditional survivor risk (0.25 in the 0.1/0.7 zero-bias witness) is borne solely "
            "by surviving embedded observers (posterior 0.75 on world 0); external all-transcript "
            "risk (0.20) requires an external classifier observing observer death and cannot be "
            "implemented by a lost observer; common-hazard reference Bayes risk sums "
            "min(pi_0*P_ref[o], pi_1*Q_ref[o]) per observation o (0.50 at equal prior zero-bias, "
            "0.02 under prior-error death penalty at pi_0=0.9, delta=0.5, r=0.2; 0.10 under fair-coin 0.5 penalty)."
        ),
    }

    if alpha_budget is not None:
        if not (0.0 <= alpha_budget <= 1.0):
            raise ValueError(f"alpha_budget must lie in [0, 1], got {alpha_budget}")
        r_max = max(r0, r1)
        per_world_max_v = 1.0 if r_max == 0.0 else float(min(1.0, alpha_budget / r_max))
        average_max_v = 1.0 if r_avg == 0.0 else float(min(1.0, alpha_budget / r_avg))
        out["mortality_cap_comparison"] = {
            "alpha_budget": float(alpha_budget),
            "per_world_cap_max_v": per_world_max_v,
            "average_cap_max_v": average_max_v,
            "per_world_binds_strictly_tighter_than_average": bool(per_world_max_v < average_max_v - 1e-15),
        }

    if n_mc_trials > 0:
        rng = np.random.default_rng(seed)
        w = (rng.random(size=n_mc_trials) >= prior0).astype(np.int8)  # 0 or 1
        probed = rng.random(size=n_mc_trials) < v
        r_vec = np.where(w == 0, r0, r1)
        dead = probed & (rng.random(size=n_mc_trials) < r_vec)
        alive = ~dead
        # Bit draw for probed survivors
        bit1_prob = np.where(w == 0, 0.5 - delta, 0.5 + delta)
        bit = (rng.random(size=n_mc_trials) < bit1_prob).astype(np.int8)
        # Optimal Bayes decision for each outcome index in {0:no_probe, 1:dead, 2:alive_b0, 3:alive_b1}
        opt_pred = [0 if prior0 * P[i] >= prior1 * Q[i] else 1 for i in range(4)]
        outcome = np.where(~probed, 0, np.where(dead, 1, np.where(bit == 0, 2, 3)))
        pred_ext = np.array([opt_pred[o] for o in outcome], dtype=np.int8)
        mc_ext_err = float(np.mean(pred_ext != w))
        mc_surv_err = float(np.mean(pred_ext[alive] != w[alive]))
        out["monte_carlo"] = {
            "n_trials": int(n_mc_trials),
            "mc_survivor_conditional_error": mc_surv_err,
            "mc_external_all_transcript_error": mc_ext_err,
            "mc_survival_rate": float(np.mean(alive)),
            "abs_err_survivor": float(abs(mc_surv_err - survivor_cond_err)),
            "abs_err_external": float(abs(mc_ext_err - external_all_transcript_err)),
        }
    return out


# ---------------------------------------------------------------------------
# 3. Fanout vs. Adapter vs. Retained Bridge & Shared-Cause Reversal
# ---------------------------------------------------------------------------

def switching_cost_regime_comparison(
    d_vals: Sequence[int] | int,
    r_rate: float = 0.9,
    shared_shock_prob: float = 0.0,
    c_dual: float = 0.0,
    c_adapter: float = 0.0,
) -> dict[str, Any]:
    """Compare direct fanout, common adapter, retained bridge, and shared-cause reversal.

    Under per-edge marginal compatibility probability ``r_rate in (0, 1)``:
    - Direct independent fanout (``p_shared = 0``): ``r^(-d)`` (at ``r=0.9, d=50``: ``194.0325``).
    - Single common adapter: ``1 / r + c_adapter`` (at ``r=0.9, c_adapter=0``: ``1.1111``).
    - Client-by-client retained bridge: ``d / r + c_dual`` (at ``r=0.9, d=50, c_dual=0``: ``55.5556``).
    - Direct pure shared-cause (``p_shared = 1``): ``1 / r`` independent of ``d``,
      strictly beating ``d / r + c_dual`` for every ``d >= 2`` (Vol V reversal).
    - Mixed common-shock factor model with shared loading ``p = shared_shock_prob in [0, 1]``:
      each dependent passes a shared gate (prob ``r^p``) and an independent gate
      (prob ``r^(1 - p)``), preserving exact marginal compatibility ``P(A_i) = r``
      and yielding joint compatibility ``r^(d - (d - 1) * p)`` and expected direct
      attempts ``r^(-(d - (d - 1) * p))``.
    """
    if not (0.0 < r_rate < 1.0):
        raise ValueError(f"r_rate must lie strictly in (0, 1), got {r_rate}")
    if not (0.0 <= shared_shock_prob <= 1.0):
        raise ValueError(
            f"shared_shock_prob must lie in [0, 1], got {shared_shock_prob}"
        )
    if c_dual < 0.0 or c_adapter < 0.0:
        raise ValueError("c_dual and c_adapter must be non-negative")

    scalar_input = isinstance(d_vals, (int, np.integer))
    d_list = [int(d_vals)] if scalar_input else [int(d) for d in d_vals]

    log_inv_r = math.log(1.0 / r_rate)
    rows: list[dict[str, Any]] = []

    for d in d_list:
        if d < 1:
            raise ValueError(f"Fanout d must be >= 1, got {d}")

        direct_ind = r_rate ** (-d)
        adapter_cost = (1.0 / r_rate) + c_adapter
        bridge_cost = (d / r_rate) + c_dual
        direct_shared = 1.0 / r_rate
        eff_exponent = d - (d - 1) * shared_shock_prob
        direct_mixed = r_rate ** (-eff_exponent)

        if d == 1:
            p_star_zero_dual = 0.0
            p_star_with_dual = 0.0
        else:
            p_star_zero_dual = 1.0 - math.log(d) / ((d - 1) * log_inv_r)
            p_star_with_dual = 1.0 - (
                (math.log(bridge_cost) / log_inv_r) - 1.0
            ) / (d - 1)

        rows.append(
            {
                "d": d,
                "r_rate": float(r_rate),
                "shared_shock_prob": float(shared_shock_prob),
                "c_dual": float(c_dual),
                "c_adapter": float(c_adapter),
                "direct_independent": float(direct_ind),
                "common_adapter": float(adapter_cost),
                "retained_bridge": float(bridge_cost),
                "direct_shared_exact": float(direct_shared),
                "direct_mixed": float(direct_mixed),
                "effective_independent_fanout": float(eff_exponent),
                "phase_boundary_p_star_raw": float(p_star_zero_dual),
                "phase_boundary_p_star_is_clipped": bool(p_star_zero_dual < 0.0 or p_star_zero_dual > 1.0),
                "phase_boundary_p_star_clamped": float(
                    min(1.0, max(0.0, p_star_zero_dual))
                ),
                "phase_boundary_p_star_with_dual_raw": float(p_star_with_dual),
                "phase_boundary_p_star_with_dual": float(
                    min(1.0, max(0.0, p_star_with_dual))
                ),
                "direct_beats_bridge_at_p": bool(direct_mixed < bridge_cost),
                "direct_beats_bridge_pure_shared": bool(direct_shared < bridge_cost),
                "adapter_beats_bridge": bool(adapter_cost < bridge_cost),
                "adapter_beats_direct_mixed": bool(adapter_cost < direct_mixed),
                "cheapest_route_at_p": min(
                    [
                        ("common_adapter", adapter_cost),
                        ("direct_mixed", direct_mixed),
                        ("retained_bridge", bridge_cost),
                    ],
                    key=lambda kv: kv[1],
                )[0],
                "cheapest_route_excluding_adapter": (
                    "direct_mixed" if direct_mixed < bridge_cost else "retained_bridge"
                ),
                "shared_cause_reversal_gap": float(bridge_cost - direct_shared),
                "frechet_lower_joint_prob": float(max(0.0, 1.0 - d * (1.0 - r_rate))),
                "frechet_upper_joint_prob": float(r_rate),
                "star_peak_serial_bridge_load": int((d + 1) // 2),
            }
        )

    return {
        "r_rate": float(r_rate),
        "shared_shock_prob": float(shared_shock_prob),
        "c_dual": float(c_dual),
        "c_adapter": float(c_adapter),
        "rows": rows,
        "single": rows[0] if scalar_input else None,
    }


def simulate_switching_cost_trials(
    d: int,
    r_rate: float = 0.9,
    shared_shock_prob: float = 0.0,
    n_reps: int = 20000,
    seed: int = 20261213,
) -> dict[str, float]:
    """Monte Carlo verification of mixed shared-cause direct vs. bridged attempts."""
    rng = np.random.default_rng(seed)
    p_joint = r_rate ** (d - (d - 1) * shared_shock_prob)
    direct_sim = float(rng.geometric(p_joint, size=n_reps).mean())
    adapter_sim = float(rng.geometric(r_rate, size=n_reps).mean())
    bridge_sim = float(rng.geometric(r_rate, size=(n_reps, d)).sum(axis=1).mean())
    return {
        "d": int(d),
        "r_rate": float(r_rate),
        "shared_shock_prob": float(shared_shock_prob),
        "direct_closed_form": float(1.0 / p_joint),
        "direct_simulated": direct_sim,
        "adapter_closed_form": float(1.0 / r_rate),
        "adapter_simulated": adapter_sim,
        "bridge_closed_form": float(d / r_rate),
        "bridge_simulated": bridge_sim,
    }


# ---------------------------------------------------------------------------
# 4. Multiplicative Non-Ergodic Absorbing-Survival Mutation Law
# ---------------------------------------------------------------------------

def multiplicative_nonergodic_survival(
    g_up: float,
    g_down: float,
    p_up: float,
    steps: int,
    trials: int,
    seed: int = 20261213,
    ruin_prob: float = 0.0,
    x0: float = 1.0,
) -> dict[str, Any]:
    """Simulate multiplicative non-ergodic trajectories with optional absorbing ruin.

    At each step ``t = 0 .. steps - 1``, each lineage experiences:
    - absorbing zero ruin (multiplier ``0.0``) with probability ``ruin_prob``,
    - otherwise multiplier ``g_up`` with conditional probability ``p_up`` and
      ``g_down`` with conditional probability ``1 - p_up``.
    Setting ``g_down = 0.0`` with ``ruin_prob = 0.0`` directly models a lethal
    mutation risk of ``1 - p_up`` per step.
    """
    if not (0.0 <= p_up <= 1.0):
        raise ValueError(f"p_up must lie in [0, 1], got {p_up}")
    if not (0.0 <= ruin_prob <= 1.0):
        raise ValueError(f"ruin_prob must lie in [0, 1], got {ruin_prob}")
    if g_up < 0.0 or g_down < 0.0 or x0 <= 0.0:
        raise ValueError("g_up, g_down must be >= 0 and x0 > 0")

    rng = np.random.default_rng(seed)

    # Effective event probabilities
    p_ruin_total = ruin_prob + (1.0 - ruin_prob) * ((1.0 - p_up) if g_down == 0.0 else 0.0)
    p_survive_step = 1.0 - p_ruin_total
    p_eff_up = (1.0 - ruin_prob) * p_up
    p_eff_down = (1.0 - ruin_prob) * (1.0 - p_up)

    ensemble_step_mean = p_eff_up * g_up + p_eff_down * g_down
    ensemble_log_rate = math.log(ensemble_step_mean) if ensemble_step_mean > 0 else -math.inf

    has_absorbing_zero = (ruin_prob > 0.0) or (g_down == 0.0 and p_up < 1.0) or (g_up == 0.0 and p_up > 0.0)
    if not has_absorbing_zero:
        time_avg_log_rate = p_up * math.log(g_up) + (1.0 - p_up) * math.log(g_down)
        cond_survivor_log_rate = time_avg_log_rate
    else:
        time_avg_log_rate = -math.inf
        if g_down > 0.0 and g_up > 0.0:
            cond_survivor_log_rate = p_up * math.log(g_up) + (1.0 - p_up) * math.log(g_down)
        elif g_up > 0.0:
            cond_survivor_log_rate = math.log(g_up)
        else:
            cond_survivor_log_rate = -math.inf

    wealth = np.full(trials, float(x0), dtype=np.float64)
    ensemble_mean_trace: list[float] = [float(x0)]
    median_trace: list[float] = [float(x0)]
    p10_trace: list[float] = [float(x0)]
    p90_trace: list[float] = [float(x0)]
    survival_frac_trace: list[float] = [1.0]
    geom_survivor_trace: list[float] = [float(x0)]

    for _ in range(steps):
        u = rng.random(size=trials)
        factors = np.where(
            u < ruin_prob,
            0.0,
            np.where(u < ruin_prob + p_eff_up, g_up, g_down),
        )
        wealth = wealth * factors
        alive = wealth > 0.0
        ensemble_mean_trace.append(float(np.mean(wealth)))
        median_trace.append(float(np.median(wealth)))
        p10_trace.append(float(np.percentile(wealth, 10)))
        p90_trace.append(float(np.percentile(wealth, 90)))
        survival_frac_trace.append(float(np.mean(alive)))
        if np.any(alive):
            geom_survivor_trace.append(float(np.exp(np.mean(np.log(wealth[alive])))))
        else:
            geom_survivor_trace.append(0.0)

    final_alive = wealth > 0.0
    n_survivors = int(np.sum(final_alive))
    empirical_survival_prob = float(n_survivors / trials)
    theoretical_survival_prob = float(p_survive_step ** steps)
    theoretical_ensemble_final = float(x0 * (ensemble_step_mean ** steps))
    empirical_ensemble_final = float(np.mean(wealth))
    empirical_median_final = float(np.median(wealth))
    fraction_above_initial = float(np.mean(wealth > x0))

    if not has_absorbing_zero:
        theoretical_median_approx = float(x0 * math.exp(steps * time_avg_log_rate))
    else:
        theoretical_median_approx = 0.0 if theoretical_survival_prob < 0.5 else float(
            x0 * math.exp(steps * cond_survivor_log_rate)
        )

    return {
        "g_up": float(g_up),
        "g_down": float(g_down),
        "p_up": float(p_up),
        "ruin_prob": float(ruin_prob),
        "steps": int(steps),
        "trials": int(trials),
        "x0": float(x0),
        "ensemble_step_mean": float(ensemble_step_mean),
        "ensemble_log_rate": float(ensemble_log_rate),
        "time_avg_log_rate": (
            None if math.isinf(time_avg_log_rate) else float(time_avg_log_rate)
        ),
        "time_avg_log_rate_is_neg_inf": bool(math.isinf(time_avg_log_rate)),
        "cond_survivor_log_rate": (
            None if math.isinf(cond_survivor_log_rate) else float(cond_survivor_log_rate)
        ),
        "theoretical_ensemble_final": theoretical_ensemble_final,
        "empirical_ensemble_final": empirical_ensemble_final,
        "theoretical_median_approx": theoretical_median_approx,
        "empirical_median_final": empirical_median_final,
        "theoretical_survival_prob": theoretical_survival_prob,
        "empirical_survival_prob": empirical_survival_prob,
        "n_survivors": n_survivors,
        "fraction_above_initial": fraction_above_initial,
        "ensemble_mean_trace": ensemble_mean_trace,
        "median_trace": median_trace,
        "p10_trace": p10_trace,
        "p90_trace": p90_trace,
        "survival_frac_trace": survival_frac_trace,
        "geom_survivor_trace": geom_survivor_trace,
    }


# ---------------------------------------------------------------------------
# 5. Wimsatt Generative Entrenchment on Finite Acyclic DAGs
# ---------------------------------------------------------------------------

def _extract_dag_adjacency(G_dag: Any) -> tuple[list[str], dict[str, list[str]]]:
    """Accept either a networkx.DiGraph or a dict mapping node -> iterable of dependents."""
    if hasattr(G_dag, "nodes") and hasattr(G_dag, "successors"):
        nodes = sorted(str(n) for n in G_dag.nodes())
        adj = {
            str(u): sorted(str(v) for v in G_dag.successors(u))
            for u in G_dag.nodes()
        }
        return nodes, adj
    if isinstance(G_dag, Mapping):
        node_set: set[str] = set()
        for u, vs in G_dag.items():
            node_set.add(str(u))
            for v in vs:
                node_set.add(str(v))
        nodes = sorted(node_set)
        adj = {u: sorted(set(str(v) for v in G_dag.get(u, ()))) for u in nodes}
        return nodes, adj
    raise TypeError(
        "G_dag must be a networkx.DiGraph or a Mapping[node, Iterable[dependents]]"
    )


def analyze_wimsatt_dag_entrenchment(
    G_dag: Any,
    change_counts: Mapping[str, float] | None = None,
    retirement_flags: Mapping[str, int] | None = None,
    shock_counts: Mapping[str, float] | None = None,
    core_quantile: float = 0.90,
) -> dict[str, Any]:
    """Compute exact Wimsatt generative entrenchment across a finite acyclic DAG.

    Edge direction convention: ``u -> v`` means downstream module ``v`` directly
    depends on upstream module ``u`` (so mutating ``u`` propagates to ``v``).
    Uses reverse topological bitset propagation to compute exact transitive
    downstream descendant counts (``entrenchment[u]``) and upstream ancestor
    counts (``ancestors[u]``) in O(V * E / 64) time.
    """
    nodes, adj = _extract_dag_adjacency(G_dag)
    n_nodes = len(nodes)
    idx_of = {u: i for i, u in enumerate(nodes)}

    # Build integer adjacency and in-degrees for Kahn topological sort
    out_edges: list[list[int]] = [[] for _ in range(n_nodes)]
    in_edges: list[list[int]] = [[] for _ in range(n_nodes)]
    indeg = [0] * n_nodes
    n_edges = 0

    for u, vs in adj.items():
        ui = idx_of[u]
        for v in vs:
            vi = idx_of[v]
            if ui == vi:
                continue
            out_edges[ui].append(vi)
            in_edges[vi].append(ui)
            indeg[vi] += 1
            n_edges += 1

    queue = deque(i for i in range(n_nodes) if indeg[i] == 0)
    topo_order: list[int] = []
    indeg_work = indeg[:]
    while queue:
        u = queue.popleft()
        topo_order.append(u)
        for v in out_edges[u]:
            indeg_work[v] -= 1
            if indeg_work[v] == 0:
                queue.append(v)

    is_dag = len(topo_order) == n_nodes
    if not is_dag:
        raise ValueError(
            f"Input graph is not acyclic: topological sort covered {len(topo_order)}/{n_nodes} nodes"
        )

    # Exact transitive downstream descendants via bitsets (reverse topological order)
    desc_masks = [0] * n_nodes
    for u in reversed(topo_order):
        m = 0
        for v in out_edges[u]:
            m |= (1 << v) | desc_masks[v]
        desc_masks[u] = m

    # Exact transitive upstream ancestors and longest path depth (topological order)
    anc_masks = [0] * n_nodes
    topo_depth = [0] * n_nodes
    for u in topo_order:
        m = 0
        d_max = 0
        for p in in_edges[u]:
            m |= (1 << p) | anc_masks[p]
            if topo_depth[p] + 1 > d_max:
                d_max = topo_depth[p] + 1
        anc_masks[u] = m
        topo_depth[u] = d_max

    entrenchment_arr = np.array([m.bit_count() for m in desc_masks], dtype=np.int64)
    affected_cone_arr = entrenchment_arr + 1
    ancestors_arr = np.array([m.bit_count() for m in anc_masks], dtype=np.int64)
    direct_fanout_arr = np.array([len(out_edges[i]) for i in range(n_nodes)], dtype=np.int64)
    direct_indeg_arr = np.array([len(in_edges[i]) for i in range(n_nodes)], dtype=np.int64)
    depth_arr = np.array(topo_depth, dtype=np.int64)

    # Verify Wimsatt DAG monotonicity invariants directly on the computed graph
    edge_monotonicity_violations = 0
    for u in range(n_nodes):
        eu = int(entrenchment_arr[u])
        for v in out_edges[u]:
            if not (int(entrenchment_arr[v]) < eu):
                edge_monotonicity_violations += 1

    # Three-stratum classification:
    # Stratum 2 (Periphery Leaves): entrenchment == 0 (zero downstream dependents)
    # Stratum 1 (Core Waists): top quantile (default >= 90th percentile, strictly > 0)
    # Mid-Tier Bridges: 0 < entrenchment < core_threshold
    core_threshold = int(np.quantile(entrenchment_arr, core_quantile)) if n_nodes > 0 else 0
    if core_threshold < 1 and np.any(entrenchment_arr > 0):
        core_threshold = 1

    strata: list[str] = []
    for e in entrenchment_arr:
        if e == 0:
            strata.append("stratum2_periphery_leaf")
        elif e >= core_threshold:
            strata.append("stratum1_core_waist")
        else:
            strata.append("mid_tier_bridge")

    per_node: dict[str, dict[str, Any]] = {}
    for i, u in enumerate(nodes):
        rec: dict[str, Any] = {
            "entrenchment": int(entrenchment_arr[i]),
            "affected_cone_size": int(affected_cone_arr[i]),
            "upstream_ancestors": int(ancestors_arr[i]),
            "direct_fanout": int(direct_fanout_arr[i]),
            "direct_imports": int(direct_indeg_arr[i]),
            "topo_depth": int(depth_arr[i]),
            "stratum": strata[i],
        }
        if change_counts is not None:
            rec["change_count"] = float(change_counts.get(u, 0.0))
        if retirement_flags is not None:
            rec["retired"] = int(retirement_flags.get(u, 0))
        if shock_counts is not None:
            rec["shock_count"] = float(shock_counts.get(u, 0.0))
        per_node[u] = rec

    stratum_names = [
        "stratum1_core_waist",
        "mid_tier_bridge",
        "stratum2_periphery_leaf",
    ]
    strata_summary: dict[str, dict[str, Any]] = {}
    for s_name in stratum_names:
        idxs = [i for i, s in enumerate(strata) if s == s_name]
        s_ent = entrenchment_arr[idxs] if idxs else np.array([], dtype=np.int64)
        s_fan = direct_fanout_arr[idxs] if idxs else np.array([], dtype=np.int64)
        s_dep = depth_arr[idxs] if idxs else np.array([], dtype=np.int64)
        entry: dict[str, Any] = {
            "count": int(len(idxs)),
            "fraction": float(len(idxs) / n_nodes) if n_nodes > 0 else 0.0,
            "mean_entrenchment": float(np.mean(s_ent)) if len(idxs) else 0.0,
            "median_entrenchment": float(np.median(s_ent)) if len(idxs) else 0.0,
            "max_entrenchment": int(np.max(s_ent)) if len(idxs) else 0,
            "mean_direct_fanout": float(np.mean(s_fan)) if len(idxs) else 0.0,
            "mean_topo_depth": float(np.mean(s_dep)) if len(idxs) else 0.0,
        }
        if change_counts is not None and len(idxs):
            vals = np.array([float(change_counts.get(nodes[i], 0.0)) for i in idxs])
            entry["mean_change_count"] = float(np.mean(vals))
            entry["median_change_count"] = float(np.median(vals))
            entry["total_changes"] = float(np.sum(vals))
        if retirement_flags is not None and len(idxs):
            rvals = np.array([int(retirement_flags.get(nodes[i], 0)) for i in idxs])
            entry["retired_count"] = int(np.sum(rvals))
            entry["retirement_rate"] = float(np.mean(rvals))
        if shock_counts is not None and len(idxs):
            shvals = np.array([float(shock_counts.get(nodes[i], 0.0)) for i in idxs])
            entry["mean_shock_count"] = float(np.mean(shvals))
            entry["median_shock_count"] = float(np.median(shvals))
            entry["any_shock_rate"] = float(np.mean(shvals > 0))
            entry["total_shocks"] = float(np.sum(shvals))
        strata_summary[s_name] = entry

    correlations: dict[str, Any] = {}
    if change_counts is not None and n_nodes >= 3:
        chg_arr = np.array([float(change_counts.get(u, 0.0)) for u in nodes])
        rho_chg, p_chg = stats.spearmanr(entrenchment_arr, chg_arr)
        correlations["entrenchment_vs_changes"] = {
            "spearman_rho": float(rho_chg),
            "p_value": float(p_chg),
        }
    if retirement_flags is not None and n_nodes >= 3:
        ret_arr = np.array([int(retirement_flags.get(u, 0)) for u in nodes])
        rho_ret, p_ret = stats.spearmanr(entrenchment_arr, ret_arr)
        correlations["entrenchment_vs_retirement"] = {
            "spearman_rho": float(rho_ret),
            "p_value": float(p_ret),
        }
        # Contingency test: Core Waist vs. Periphery Leaf retirement
        core_idxs = [i for i, s in enumerate(strata) if s == "stratum1_core_waist"]
        leaf_idxs = [i for i, s in enumerate(strata) if s == "stratum2_periphery_leaf"]
        if core_idxs and leaf_idxs:
            c_ret = int(np.sum(ret_arr[core_idxs]))
            c_surv = len(core_idxs) - c_ret
            l_ret = int(np.sum(ret_arr[leaf_idxs]))
            l_surv = len(leaf_idxs) - l_ret
            odds_ratio, fisher_p = stats.fisher_exact([[c_ret, c_surv], [l_ret, l_surv]])
            correlations["core_vs_leaf_retirement_fisher"] = {
                "core_retired": c_ret,
                "core_total": len(core_idxs),
                "core_rate": float(c_ret / len(core_idxs)),
                "leaf_retired": l_ret,
                "leaf_total": len(leaf_idxs),
                "leaf_rate": float(l_ret / len(leaf_idxs)),
                "odds_ratio_core_over_leaf": float(odds_ratio),
                "fisher_two_sided_p": float(fisher_p),
            }
    if shock_counts is not None and n_nodes >= 3:
        sh_arr = np.array([float(shock_counts.get(u, 0.0)) for u in nodes])
        rho_sh, p_sh = stats.spearmanr(entrenchment_arr, sh_arr)
        correlations["entrenchment_vs_shocks"] = {
            "spearman_rho": float(rho_sh),
            "p_value": float(p_sh),
        }
        if change_counts is not None:
            chg_arr = np.array([float(change_counts.get(u, 0.0)) for u in nodes])
            total_arr = chg_arr + sh_arr
            active = total_arr > 0
            if int(np.sum(active)) >= 3:
                shock_share = sh_arr[active] / total_arr[active]
                rho_share, p_share = stats.spearmanr(entrenchment_arr[active], shock_share)
                correlations["entrenchment_vs_shock_share_active"] = {
                    "n_active": int(np.sum(active)),
                    "spearman_rho": float(rho_share),
                    "p_value": float(p_share),
                }

    top_order = np.argsort(-entrenchment_arr)[:15]
    top_entrenched = [
        {
            "node": nodes[int(i)],
            "entrenchment": int(entrenchment_arr[int(i)]),
            "affected_cone_size": int(affected_cone_arr[int(i)]),
            "direct_fanout": int(direct_fanout_arr[int(i)]),
            "topo_depth": int(depth_arr[int(i)]),
        }
        for i in top_order
    ]

    return {
        "n_nodes": int(n_nodes),
        "n_edges": int(n_edges),
        "is_dag": bool(is_dag),
        "edge_monotonicity_violations": int(edge_monotonicity_violations),
        "core_quantile": float(core_quantile),
        "core_entrenchment_threshold": int(core_threshold),
        "max_entrenchment": int(np.max(entrenchment_arr)) if n_nodes else 0,
        "median_entrenchment": float(np.median(entrenchment_arr)) if n_nodes else 0.0,
        "mean_entrenchment": float(np.mean(entrenchment_arr)) if n_nodes else 0.0,
        "max_topo_depth": int(np.max(depth_arr)) if n_nodes else 0,
        "strata_summary": strata_summary,
        "correlations": correlations,
        "top_entrenched_nodes": top_entrenched,
        "per_node": per_node,
    }


_IMPORT_RE = re.compile(r"^\s*(?:public\s+|meta\s+)?import\s+(?:all\s+)?(Mathlib(?:\.[A-Za-z0-9_']+)+)")


def _extract_lean_header_imports(text: str) -> list[str]:
    """Extract genuine top-of-file Lean 4 ``import Mathlib.*`` statements.

    Skips nested ``/- ... -/`` block comments, ``--`` line comments, and
    ``module`` / ``prelude`` header directives; stops once executable body
    code begins so example ``import`` lines inside docstrings are ignored.
    """
    imports: list[str] = []
    block_depth = 0
    for raw_line in text.splitlines():
        # Strip nested block comments on this line
        i = 0
        n = len(raw_line)
        cleaned_chars: list[str] = []
        while i < n:
            if block_depth == 0 and raw_line[i : i + 2] == "--":
                break
            if raw_line[i : i + 2] == "/-":
                block_depth += 1
                i += 2
            elif block_depth > 0 and raw_line[i : i + 2] == "-/":
                block_depth -= 1
                i += 2
            else:
                if block_depth == 0:
                    cleaned_chars.append(raw_line[i])
                i += 1
        line = "".join(cleaned_chars).strip()
        if not line:
            continue
        if line in ("prelude", "module"):
            continue
        m = _IMPORT_RE.match(line)
        if m:
            imports.append(m.group(1))
        elif line.startswith("import ") or line.startswith("public import ") or line.startswith("meta import "):
            continue
        else:
            break
    return imports


def parse_mathlib4_import_dag(mathlib_root: str | Path) -> dict[str, list[str]]:
    """Parse real Mathlib 4 `.lean` files into a directed dependency DAG.

    Returns adjacency mapping ``upstream_path -> list_of_downstream_dependents``,
    where keys are repo-relative POSIX paths ``Mathlib/.../*.lean``.
    """
    root = Path(mathlib_root)
    if not root.exists():
        raise FileNotFoundError(f"Mathlib root not found: {root}")

    lean_files = sorted(root.rglob("*.lean"))
    module_to_relpath: dict[str, str] = {}
    for fp in lean_files:
        rel_inside = fp.relative_to(root).with_suffix("")
        mod_name = "Mathlib." + ".".join(rel_inside.parts)
        rel_repo = "Mathlib/" + fp.relative_to(root).as_posix()
        module_to_relpath[mod_name] = rel_repo

    adj: dict[str, list[str]] = {rp: [] for rp in module_to_relpath.values()}
    for fp in lean_files:
        rel_inside = fp.relative_to(root).with_suffix("")
        downstream_mod = "Mathlib." + ".".join(rel_inside.parts)
        downstream_path = module_to_relpath[downstream_mod]
        try:
            text = fp.read_text(encoding="utf-8", errors="ignore")
        except OSError:
            continue
        seen_up: set[str] = set()
        for up_mod in _extract_lean_header_imports(text):
            up_path = module_to_relpath.get(up_mod)
            if up_path is not None and up_path != downstream_path and up_path not in seen_up:
                seen_up.add(up_path)
                adj[up_path].append(downstream_path)

    return adj


# ---------------------------------------------------------------------------
# 6. Phase IV Extensions: Upkeep Phase Boundary, Multi-Shot Probing,
#    Matched Additive-Ergodic Control, 3-Horizon Chain, & Quintile Analytics
# ---------------------------------------------------------------------------

def shared_cause_phase_boundary_with_upkeep(
    q: float,
    d: int,
    c_bridge: float = 0.0,
) -> float:
    """Exact shared-cause phase boundary with dual-support bridge upkeep overhead.

    Matches Theorem ``sharedCausePhaseBoundaryWithUpkeep_crossover`` in
    ``Noetarium.Field.HorizonEntrenchment``:
        p_shared*(q, c_bridge, d) = 1 - ln(d + c_bridge * q) / ((d - 1) * ln(1 / q)).
    """
    if not (0.0 < q < 1.0):
        raise ValueError(f"q must lie strictly in (0, 1), got {q}")
    if d < 2:
        raise ValueError(f"fanout d must be >= 2, got {d}")
    if c_bridge < 0.0:
        raise ValueError(f"c_bridge must be >= 0, got {c_bridge}")
    return float(
        1.0 - math.log(d + c_bridge * q) / ((d - 1) * math.log(1.0 / q))
    )


def exact_critical_fanout(
    q: Fraction | float,
    c_bridge: Fraction | float = 0,
    c_adapter: Fraction | float = 0,
    max_d: int = 5000,
) -> dict[str, Any]:
    """Exact rational search for the smallest fanout `d >= 2` where a retained bridge
    strictly beats independent direct conversion: `(d + c_bridge * q) * q^(d - 1) < 1`.

    Uses exact `fractions.Fraction` arithmetic (zero floating-point log/power error!),
    verifying:
      - `q = 9/10` (`0.90`, zero upkeep): critical fanout `d* = 35` (`34 -> 1.050707`, `35 -> 0.973449`),
      - `q = 19/20` (`0.95`, zero upkeep): critical fanout `d* = 89` (`88 -> 1.014931`, `89 -> 0.975141`),
      - `q = 49/50` (`0.98`, zero upkeep): critical fanout `d* = 280` (`279 -> 1.014970`, `280 -> 0.998236`;
        stale `277` gives `1.049244 > 1` where direct still beats bridge!).
    Also reports the feasible common-adapter route cost `1/q + c_adapter` alongside
    bridge `d/q + c_bridge` and direct `q^(-d)` at the crossing fanout `d*`.
    """
    q_frac = q if isinstance(q, Fraction) else Fraction(str(q))
    c_br = c_bridge if isinstance(c_bridge, Fraction) else Fraction(str(c_bridge))
    c_ad = c_adapter if isinstance(c_adapter, Fraction) else Fraction(str(c_adapter))
    if not (Fraction(0) < q_frac < Fraction(1)):
        raise ValueError(f"q must lie strictly in (0, 1), got {q}")
    if c_br < 0 or c_ad < 0:
        raise ValueError("c_bridge and c_adapter must be non-negative")

    d_crit: int | None = None
    q_pow = q_frac  # q^(d-1) starting at d=2
    prev_ratio = Fraction(2) * q_frac + c_br * q_frac * q_frac
    cur_ratio = prev_ratio
    for d in range(2, max_d + 1):
        cur_ratio = (Fraction(d) + c_br * q_frac) * q_pow
        if cur_ratio < 1:
            d_crit = d
            break
        prev_ratio = cur_ratio
        q_pow *= q_frac

    if d_crit is None:
        raise RuntimeError(f"Critical fanout exceeded max_d={max_d} for q={q_frac}, c_bridge={c_br}")

    direct_at_d = float(q_frac ** (-d_crit))
    bridge_at_d = float(Fraction(d_crit) / q_frac + c_br)
    adapter_cost = float(Fraction(1) / q_frac + c_ad)
    out: dict[str, Any] = {
        "q_rational": f"{q_frac.numerator}/{q_frac.denominator}",
        "q_float": float(q_frac),
        "c_bridge": float(c_br),
        "c_adapter": float(c_ad),
        "critical_fanout_d": int(d_crit),
        "ratio_bridge_over_direct_at_d_minus_1": float(prev_ratio),
        "ratio_bridge_over_direct_at_d": float(cur_ratio),
        "direct_cost_at_d": direct_at_d,
        "bridge_cost_at_d": bridge_at_d,
        "adapter_cost": adapter_cost,
        "adapter_strictly_beats_bridge_at_d": bool(adapter_cost < bridge_at_d),
        "adapter_strictly_beats_direct_at_d": bool(adapter_cost < direct_at_d),
        "bridge_strictly_beats_direct_at_d": bool(cur_ratio < 1),
        "direct_still_beats_bridge_at_d_minus_1": bool(prev_ratio >= 1),
    }
    if q_frac == Fraction(49, 50) and c_br == 0:
        out["ratio_at_277"] = float(Fraction(277) * (q_frac ** 276))
        out["ratio_at_279"] = float(Fraction(279) * (q_frac ** 278))
        out["ratio_at_280"] = float(Fraction(280) * (q_frac ** 279))
    return out


def multi_shot_probing_cap(
    r_risk: float,
    alpha_total: float,
    n_shots: int,
) -> dict[str, float]:
    """Exact per-round probe intensity cap under T-round cumulative survival floor.

    Matches Theorem ``multi_shot_geometric_ruin_intensity_cap``:
    maintaining ``(1 - v * r)^T >= 1 - alpha_total`` requires
    ``v <= (1 - (1 - alpha_total)^(1 / T)) / r`` and enforces the uniform
    cumulative exposure ceiling ``T * v * r <= -ln(1 - alpha_total)``.
    """
    if not (0.0 < r_risk <= 1.0):
        raise ValueError(f"r_risk must lie in (0, 1], got {r_risk}")
    if not (0.0 <= alpha_total < 1.0):
        raise ValueError(f"alpha_total must lie in [0, 1), got {alpha_total}")
    if n_shots < 1:
        raise ValueError(f"n_shots must be >= 1, got {n_shots}")

    exact_per_step_mortality = 1.0 - (1.0 - alpha_total) ** (1.0 / n_shots)
    v_exact = min(1.0, exact_per_step_mortality / r_risk)
    cumulative_survival = (1.0 - v_exact * r_risk) ** n_shots
    cumulative_exposure = n_shots * v_exact * r_risk
    log_ceiling = -math.log(1.0 - alpha_total)
    v_log_upper = log_ceiling / (n_shots * r_risk)
    return {
        "r_risk": float(r_risk),
        "alpha_total": float(alpha_total),
        "n_shots": int(n_shots),
        "v_exact_cap": float(v_exact),
        "cumulative_survival": float(cumulative_survival),
        "cumulative_exposure_Tvr": float(cumulative_exposure),
        "uniform_log_ceiling": float(log_ceiling),
        "v_log_upper_bound": float(v_log_upper),
        "respects_ceiling": bool(cumulative_exposure <= log_ceiling + 1e-12),
    }


def multi_shot_probing_bayes_error(
    delta: float,
    r_risk: float,
    alpha_total: float,
    n_shots: int,
) -> dict[str, Any]:
    """Exact T-round sequential survival-constrained Bayes error (P23-6 / §5 scope audit).

    Evaluates a T-round protocol probing at exact feasible intensity
    ``v = min(1, (1 - (1 - alpha_total)^(1 / T)) / r_risk)`` so cumulative
    survival ``(1 - v * r_risk)^T >= 1 - alpha_total``.

    Computes exact optimal likelihood-ratio-test Bayes error under:
      1. ``err_transcript_retained``: pre-death probe outcomes remain logged even if
         a later probe destroys the observer.
      2. ``err_transcript_lost_on_death``: observer death erases the transcript,
         forcing a coin-flip guess (error 0.5) upon death.

    Explicitly establishes the true scope condition:
      - When ``r_risk < alpha_total`` (small hazard, e.g. r=0.001, alpha=0.05),
        spreading probes across T=50 rounds cuts Bayes error from 0.1004 to 0.0008
        (or 0.0244 if death erases transcript), evading the single-shot error.
      - When ``r_risk >= alpha_total`` (high hazard binding regime), spreading probes
        cannot beat the single-shot optimal error ``err_star(T=1)``.
    """
    if not (0.0 <= delta <= 0.5):
        raise ValueError(f"delta must lie in [0, 0.5], got {delta}")
    cap = multi_shot_probing_cap(r_risk=r_risk, alpha_total=alpha_total, n_shots=n_shots)
    v = float(cap["v_exact_cap"])
    single = survival_constrained_probing_error(delta=delta, r_risk=r_risk, alpha_budget=alpha_total)
    single_err = float(single["err_star"])

    s = v * (1.0 - r_risk)
    z = 1.0 - v
    kill = v * r_risk

    # Exact DP over k = number of surviving informative bits collected
    dead_dist = np.zeros(n_shots + 1, dtype=np.float64)
    alive_dist = np.zeros(n_shots + 1, dtype=np.float64)
    alive_dist[0] = 1.0
    for _ in range(n_shots):
        dead_dist += alive_dist * kill
        next_alive = alive_dist * z
        next_alive[1:] += alive_dist[:-1] * s
        alive_dist = next_alive

    total_dist = dead_dist + alive_dist
    p = 0.5 + delta
    q = 0.5 - delta

    def _lrt_err(k: int) -> float:
        if k == 0:
            return 0.5
        xs = np.arange(k + 1)
        p1 = stats.binom.pmf(xs, k, p)
        p0 = stats.binom.pmf(xs, k, q)
        return float(0.5 * np.sum(np.minimum(p1, p0)))

    err_retained = 0.0
    err_lost = 0.5 * float(np.sum(dead_dist))
    for k in range(n_shots + 1):
        wk = float(total_dist[k])
        wa = float(alive_dist[k])
        if wk > 0.0 or wa > 0.0:
            ek = _lrt_err(k)
            err_retained += wk * ek
            err_lost += wa * ek

    survival_prob = float(np.sum(alive_dist))
    return {
        "delta": float(delta),
        "r_risk": float(r_risk),
        "alpha_total": float(alpha_total),
        "n_shots": int(n_shots),
        "v_exact_cap": v,
        "cumulative_survival": survival_prob,
        "hazard_regime": (
            "high_hazard_r_ge_alpha" if r_risk >= alpha_total - 1e-15 else "small_hazard_r_lt_alpha"
        ),
        "single_shot_err_star": single_err,
        "multi_shot_err_transcript_retained": float(err_retained),
        "multi_shot_err_transcript_lost_on_death": float(err_lost),
        "beats_single_shot_retained": bool(err_retained < single_err - 1e-9),
        "beats_single_shot_lost_on_death": bool(err_lost < single_err - 1e-9),
    }


def run_multi_probe_scope_audit() -> dict[str, Any]:
    """Audit §5 / P23-6 across BOTH small-hazard (r < alpha) and high-hazard (r >= alpha) regimes."""
    scenarios = [
        ("small_hazard_d04_r0001_a005", 0.4, 0.001, 0.05, [1, 2, 5, 10, 25, 50]),
        ("small_hazard_d01_r00001_a005", 0.1, 0.0001, 0.05, [1, 10, 50, 100, 500]),
        ("small_hazard_d04_r002_a005", 0.4, 0.02, 0.05, [1, 2, 5, 10, 25]),
        ("boundary_hazard_d04_r005_a005", 0.4, 0.05, 0.05, [1, 2, 5, 10, 25, 50]),
        ("high_hazard_d04_r020_a005", 0.4, 0.20, 0.05, [1, 2, 5, 10, 25, 50]),
        ("high_hazard_d04_r080_a005", 0.4, 0.80, 0.05, [1, 2, 5, 10, 25, 50]),
    ]
    out: dict[str, Any] = {}
    for name, d_val, r_val, a_val, ts in scenarios:
        rows = [multi_shot_probing_bayes_error(d_val, r_val, a_val, T) for T in ts]
        best_ret = min(rows, key=lambda x: x["multi_shot_err_transcript_retained"])
        best_lost = min(rows, key=lambda x: x["multi_shot_err_transcript_lost_on_death"])
        out[name] = {
            "delta": d_val,
            "r_risk": r_val,
            "alpha_total": a_val,
            "hazard_regime": rows[0]["hazard_regime"],
            "single_shot_err_star": rows[0]["single_shot_err_star"],
            "best_T_retained": best_ret["n_shots"],
            "best_err_retained": best_ret["multi_shot_err_transcript_retained"],
            "best_survival_retained": best_ret["cumulative_survival"],
            "best_T_lost_on_death": best_lost["n_shots"],
            "best_err_lost_on_death": best_lost["multi_shot_err_transcript_lost_on_death"],
            "multi_shot_evades_single_shot": bool(best_ret["beats_single_shot_retained"]),
            "by_T": rows,
        }
    return {
        "scope_statement": (
            "Multi-probe horizon non-evasion holds strictly when per-probe hazard r >= mortality budget alpha. "
            "When r < alpha (e.g. r=0.001, alpha=0.05), T=50 probes cut Bayes error from 0.1004 to 0.0008 "
            "(transcript retained) or 0.0244 (transcript lost on death)."
        ),
        "small_hazard_evades_single_shot": bool(out["small_hazard_d04_r0001_a005"]["multi_shot_evades_single_shot"]),
        "high_hazard_r_ge_alpha_cannot_evade": bool(
            (not out["high_hazard_d04_r020_a005"]["multi_shot_evades_single_shot"])
            and (not out["high_hazard_d04_r080_a005"]["multi_shot_evades_single_shot"])
            and (not out["boundary_hazard_d04_r005_a005"]["multi_shot_evades_single_shot"])
        ),
        "scenarios": out,
    }


def additive_ergodic_control_simulation(
    delta_up: float,
    delta_down: float,
    p_up: float,
    steps: int,
    trials: int,
    seed: int = 20261214,
    x0: float = 1.0,
) -> dict[str, Any]:
    """Simulate matched additive-ergodic adverse control A_{t+1} = A_t + Delta_t.

    Matches Theorem ``additive_ergodic_control_zero_divergence``:
    ensemble arithmetic mean drift and expected time-average drift coincide
    identically (zero theoretical divergence).
    """
    if not (0.0 <= p_up <= 1.0):
        raise ValueError(f"p_up must lie in [0, 1], got {p_up}")
    if steps < 1 or trials < 1:
        raise ValueError("steps and trials must be >= 1")

    rng = np.random.default_rng(seed)
    step_mean = p_up * delta_up + (1.0 - p_up) * delta_down
    step_var = p_up * (delta_up - step_mean) ** 2 + (1.0 - p_up) * (delta_down - step_mean) ** 2

    wealth = np.full(trials, float(x0), dtype=np.float64)
    ensemble_mean_trace = [float(x0)]
    median_trace = [float(x0)]
    p10_trace = [float(x0)]
    p90_trace = [float(x0)]

    for _ in range(steps):
        u = rng.random(size=trials)
        inc = np.where(u < p_up, delta_up, delta_down)
        wealth = wealth + inc
        ensemble_mean_trace.append(float(np.mean(wealth)))
        median_trace.append(float(np.median(wealth)))
        p10_trace.append(float(np.percentile(wealth, 10)))
        p90_trace.append(float(np.percentile(wealth, 90)))

    per_traj_drift = (wealth - x0) / float(steps)
    emp_mean_final = float(np.mean(wealth))
    emp_med_final = float(np.median(wealth))
    theo_final = float(x0 + steps * step_mean)
    emp_mean_drift = float(np.mean(per_traj_drift))
    emp_med_drift = float(np.median(per_traj_drift))

    return {
        "delta_up": float(delta_up),
        "delta_down": float(delta_down),
        "p_up": float(p_up),
        "steps": int(steps),
        "trials": int(trials),
        "x0": float(x0),
        "theoretical_step_mean": float(step_mean),
        "theoretical_step_std": float(math.sqrt(step_var)),
        "theoretical_final_mean": theo_final,
        "empirical_final_mean": emp_mean_final,
        "empirical_final_median": emp_med_final,
        "empirical_mean_drift": emp_mean_drift,
        "empirical_median_drift": emp_med_drift,
        "theoretical_ensemble_minus_time_divergence": 0.0,
        "empirical_drift_gap": float(abs(emp_mean_drift - step_mean)),
        "relative_median_to_mean_gap": float(
            abs(emp_med_final - emp_mean_final) / max(abs(emp_mean_final), 1e-12)
        ),
        "fraction_above_initial": float(np.mean(wealth > x0)),
        "ensemble_mean_trace": ensemble_mean_trace,
        "median_trace": median_trace,
        "p10_trace": p10_trace,
        "p90_trace": p90_trace,
    }


def three_horizon_reversal_witness() -> dict[str, Any]:
    """Compute exact Bellman D_H curves for the 3-horizon reversal chain (Thm 36)."""
    inv = ["s0", "s1", "s2"]
    edges_p1 = {"s0": [("violated", 6.0)], "s1": [], "s2": [], "violated": []}
    edges_p2 = {
        "s0": [("violated", 9.0), ("s1", 2.0)],
        "s1": [("violated", 2.0)],
        "s2": [],
        "violated": [],
    }
    edges_p3 = {
        "s0": [("violated", 12.0), ("s1", 1.0)],
        "s1": [("s2", 1.0)],
        "s2": [("violated", 1.0)],
        "violated": [],
    }
    r1 = compute_horizon_depth_curves(edges_p1, inv, "s0", max_horizon=3)["stability_depth_D_H"]
    r2 = compute_horizon_depth_curves(edges_p2, inv, "s0", max_horizon=3)["stability_depth_D_H"]
    r3 = compute_horizon_depth_curves(edges_p3, inv, "s0", max_horizon=3)["stability_depth_D_H"]
    clean = lambda seq: [None if math.isinf(v) else float(v) for v in seq]
    return {
        "P1_D_H": clean(r1),
        "P2_D_H": clean(r2),
        "P3_D_H": clean(r3),
        "H1_order_P1_lt_P2_lt_P3": bool(r1[1] < r2[1] < r3[1]),
        "H2_order_P2_lt_P1_lt_P3": bool(r2[2] < r1[2] < r3[2]),
        "H3_order_P3_lt_P2_lt_P1": bool(r3[3] < r2[3] < r1[3]),
    }


def compute_wimsatt_entrenchment_quintiles(
    per_node: Mapping[str, Mapping[str, Any]],
    retired_flags: Mapping[str, int],
    local_edits: Mapping[str, float],
    bump_shocks: Mapping[str, float],
    commit_ripple_sizes: Mapping[str, Sequence[int]] | None = None,
) -> list[dict[str, Any]]:
    """Partition DAG modules into 5 ordered Wimsatt Entrenchment Quintiles (Q1..Q5).

    Q1 consists of zero-entrenchment periphery leaves (or the bottom 20% by
    entrenchment); remaining nodes are split into equal-sized ordered quintiles
    up to Q5 (the top 20% deepest core modules).
    """
    nodes = sorted(
        per_node.keys(),
        key=lambda u: (int(per_node[u]["entrenchment"]), int(per_node[u]["direct_fanout"]), u),
    )
    n = len(nodes)
    if n == 0:
        return []

    labels = [
        ("Q1", "Periphery Leaves"),
        ("Q2", "Outer Adaptors"),
        ("Q3", "Middle Layer"),
        ("Q4", "Inner Bridges"),
        ("Q5", "Deep Core Waists"),
    ]
    edges_idx = [int(round(k * n / 5.0)) for k in range(6)]
    rows: list[dict[str, Any]] = []
    for q_idx in range(5):
        sub = nodes[edges_idx[q_idx] : edges_idx[q_idx + 1]]
        ents = np.array([int(per_node[u]["entrenchment"]) for u in sub], dtype=np.float64)
        ancs = np.array([int(per_node[u]["upstream_ancestors"]) for u in sub], dtype=np.float64)
        fans = np.array([int(per_node[u]["direct_fanout"]) for u in sub], dtype=np.float64)
        rets = np.array([int(retired_flags.get(u, 0)) for u in sub], dtype=np.float64)
        locs = np.array([float(local_edits.get(u, 0.0)) for u in sub], dtype=np.float64)
        bmps = np.array([float(bump_shocks.get(u, 0.0)) for u in sub], dtype=np.float64)
        rec: dict[str, Any] = {
            "quintile": labels[q_idx][0],
            "label": labels[q_idx][1],
            "count": int(len(sub)),
            "ent_min": int(np.min(ents)),
            "ent_max": int(np.max(ents)),
            "mean_entrenchment": float(np.mean(ents)),
            "median_entrenchment": float(np.median(ents)),
            "mean_ancestors": float(np.mean(ancs)),
            "mean_direct_fanout": float(np.mean(fans)),
            "retired_count": int(np.sum(rets)),
            "retirement_rate": float(np.mean(rets)),
            "mean_local_edits": float(np.mean(locs)),
            "mean_bump_shocks": float(np.mean(bmps)),
        }
        if commit_ripple_sizes is not None:
            ripples: list[int] = []
            for u in sub:
                ripples.extend(int(x) for x in commit_ripple_sizes.get(u, ()))
            if ripples:
                arr_r = np.array(ripples, dtype=np.float64)
                rec["n_commit_touches"] = int(len(ripples))
                rec["mean_commit_ripple"] = float(np.mean(arr_r))
                rec["median_commit_ripple"] = float(np.median(arr_r))
                rec["p90_commit_ripple"] = float(np.percentile(arr_r, 90))
            else:
                rec["n_commit_touches"] = 0
                rec["mean_commit_ripple"] = 0.0
                rec["median_commit_ripple"] = 0.0
                rec["p90_commit_ripple"] = 0.0
        rows.append(rec)
    return rows
