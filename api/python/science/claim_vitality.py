"""Reusable scientific-evaluation, survival, upkeep-scheduling, and sequential-audit engine (P05; ADR 0227).

Implements:
  1. Right-censored Kaplan-Meier survival & Nelson-Aalen cumulative hazard estimation.
  2. Exact Cho & Garcia-Molina (1999) convex optimal upkeep allocation (`Vol V Eq. 7.2`)
     with zombie-abandonment detection, compared against `Prop A6` square-root proxy,
     uniform checking, and `Prop 33` growing-age-loss / heavy-tail Lindy protection.
  3. Exact numerical verification of the Round 34 Lindy-tail refinement to `Prop 33`
     (`int_0^inf (L(inf) - L(s)) ds < inf` iff abandonment occurs under bounded loss).
  4. Anytime-valid sequential e-process monitoring over minimal dependency cuts
     (`beta(F, alpha) = min(1, max_{D in D_cuts} sum_{i in D} alpha_i)`) vs. fixed-horizon
     optional-stopping inflation.
  5. Pareto non-scalar dominance with mandatory floors and Optimizer's-Curse guard (`Prop 11`).
"""

from __future__ import annotations

import math
import re
from typing import Sequence

import numpy as np
from scipy import stats
from scipy.optimize import brentq, minimize

FIX_SUBJECT_RE = re.compile(r"^(?:fix|bug|revert)\b|\bfix(?:es|ed|ing)?\b", re.I)
COSMETIC_FIX_RE = re.compile(
    r"--fix|shake|typo|doc|whitespace|indent|lint|style|spell|gramm|spacing|comment",
    re.I,
)


def classify_fix_commit(subject: str, n_mathlib_files: int) -> dict[str, bool]:
    """Classify a git commit under four nested fix-event definitions (P05-1 audit)."""
    is_fix = bool(FIX_SUBJECT_RE.search(subject))
    is_cosmetic = bool(COSMETIC_FIX_RE.search(subject))
    is_local = n_mathlib_files <= 20
    return {
        "all_fix_commits": is_fix,
        "localized_le_20_files": is_fix and is_local,
        "non_cosmetic_fix_commits": is_fix and (not is_cosmetic),
        "non_cosmetic_and_le_20_files": is_fix and is_local and (not is_cosmetic),
        "is_cosmetic_subject": is_cosmetic,
    }


def fit_age_period_poisson_rates(
    births_ts: Sequence[float],
    ends_ts: Sequence[float],
    event_lists_ts: Sequence[Sequence[float]],
    age_bins_yr: Sequence[float],
    origin_ts: float,
    max_ts: float,
    period_step_yr: float = 0.25,
) -> dict:
    """Lexis age-by-calendar-period quasi-Poisson log-linear regression (IRLS).

    Separates genuine file-age mortality (early 90-day vulnerability) from calendar-period
    shocks (repo-wide lint/toolchain waves) by splitting each incarnation's exact exposure
    across `(age_bin, calendar_quarter)` cells and fitting:
        log E[D_{a,q}] = log(Exposure_{a,q}) + alpha_a + gamma_q.
    Returns raw age-specific rates and period-adjusted rate ratios relative to the oldest bin.
    """
    yr_sec = 86400.0 * 365.25
    q_sec = yr_sec * period_step_yr
    bins = np.asarray(age_bins_yr, dtype=float)
    n_age = len(bins) - 1
    n_q = max(1, int((max_ts - origin_ts) // q_sec) + 1)

    E = np.zeros((n_age, n_q), dtype=float)
    D = np.zeros((n_age, n_q), dtype=float)

    for b_ts, e_ts, evs in zip(births_ts, ends_ts, event_lists_ts):
        if e_ts <= b_ts:
            continue
        cuts_set = {float(b_ts), float(e_ts)}
        for x in bins:
            t_cut = b_ts + float(x) * yr_sec
            if b_ts < t_cut < e_ts:
                cuts_set.add(t_cut)
        q_lo = max(0, int((b_ts - origin_ts) // q_sec))
        q_hi = min(n_q, int((e_ts - origin_ts) // q_sec) + 1)
        for qi in range(q_lo, q_hi + 1):
            t_q = origin_ts + qi * q_sec
            if b_ts < t_q < e_ts:
                cuts_set.add(t_q)
        cuts = sorted(cuts_set)
        for t0, t1 in zip(cuts[:-1], cuts[1:]):
            mid = 0.5 * (t0 + t1)
            ai = int(np.searchsorted(bins, (mid - b_ts) / yr_sec, side="right")) - 1
            qi = int((mid - origin_ts) // q_sec)
            if 0 <= ai < n_age and 0 <= qi < n_q:
                E[ai, qi] += (t1 - t0) / yr_sec
        for et in evs:
            if b_ts <= et <= e_ts:
                ai = int(np.searchsorted(bins, (et - b_ts) / yr_sec, side="right")) - 1
                qi = min(n_q - 1, max(0, int((et - origin_ts) // q_sec)))
                if 0 <= ai < n_age:
                    D[ai, qi] += 1.0

    raw_exp = E.sum(axis=1)
    raw_ev = D.sum(axis=1)
    raw_rates = [float(raw_ev[i] / raw_exp[i]) if raw_exp[i] > 0 else float("nan") for i in range(n_age)]

    cells = [(a, q) for a in range(n_age) for q in range(n_q) if E[a, q] > 0.0]
    active_qs = sorted({q for _, q in cells})
    q_map = {q: idx for idx, q in enumerate(active_qs)}
    n_p_cols = max(0, len(active_qs) - 1)
    n_cols = n_age + n_p_cols

    if len(cells) <= n_cols or float(D.sum()) <= 0.0:
        return {
            "total_events": int(D.sum()),
            "total_exposure_file_yr": float(E.sum()),
            "raw_rates_by_age_bin": raw_rates,
            "raw_q1_over_last_bin_ratio": float("nan"),
            "period_adjusted_rate_ratios_vs_last_bin": [float("nan")] * n_age,
            "period_adjusted_log_se": [float("nan")] * n_age,
            "quasi_poisson_dispersion": float("nan"),
        }

    X = np.zeros((len(cells), n_cols), dtype=float)
    y = np.array([D[a, q] for a, q in cells], dtype=float)
    offset = np.log(np.array([E[a, q] for a, q in cells], dtype=float))
    for r, (a, q) in enumerate(cells):
        X[r, a] = 1.0
        q_idx = q_map[q]
        if q_idx > 0:
            X[r, n_age + q_idx - 1] = 1.0

    beta = np.zeros(n_cols, dtype=float)
    beta[:n_age] = math.log(max(float(D.sum()) / max(float(E.sum()), 1e-12), 1e-12))
    H = np.eye(n_cols, dtype=float)
    for _ in range(100):
        eta = np.clip(X @ beta + offset, -20.0, 20.0)
        mu = np.exp(eta)
        g = X.T @ (y - mu)
        H = (X.T * mu) @ X + 1e-8 * np.eye(n_cols)
        step = np.linalg.solve(H, g)
        beta += np.clip(step, -2.0, 2.0)
        if float(np.max(np.abs(step))) < 1e-9:
            break

    mu = np.exp(np.clip(X @ beta + offset, -20.0, 20.0))
    dof = max(1, len(y) - n_cols)
    phi = float(np.sum(((y - mu) ** 2) / np.maximum(mu, 1e-9)) / dof)
    cov = np.linalg.pinv(H) * max(1.0, phi)
    ref = n_age - 1
    ratios = [float(math.exp(beta[a] - beta[ref])) for a in range(n_age)]
    se_log = [float(math.sqrt(max(0.0, cov[a, a] + cov[ref, ref] - 2.0 * cov[a, ref]))) for a in range(n_age)]
    raw_q1_ratio = (
        float(raw_rates[0] / raw_rates[ref])
        if (math.isfinite(raw_rates[0]) and math.isfinite(raw_rates[ref]) and raw_rates[ref] > 0)
        else float("nan")
    )
    return {
        "total_events": int(D.sum()),
        "total_exposure_file_yr": float(E.sum()),
        "raw_rates_by_age_bin": raw_rates,
        "raw_q1_over_last_bin_ratio": raw_q1_ratio,
        "period_adjusted_rate_ratios_vs_last_bin": ratios,
        "period_adjusted_q1_over_last_bin_ratio": ratios[0],
        "period_adjusted_log_se": se_log,
        "quasi_poisson_dispersion": phi,
    }


def kaplan_meier(times: Sequence[float], events: Sequence[int]) -> tuple[np.ndarray, np.ndarray]:
    """Exact right-censored Kaplan-Meier survival curve `(t_grid, S_hat)`."""
    t_arr = np.asarray(times, dtype=float)
    e_arr = np.asarray(events, dtype=int)
    order = np.argsort(t_arr)
    t_arr, e_arr = t_arr[order], e_arr[order]
    uniq_t = np.unique(t_arr[e_arr == 1])
    t_out = [0.0]
    s_out = [1.0]
    s = 1.0
    for t in uniq_t:
        at_risk = int(np.sum(t_arr >= t))
        d_t = int(np.sum((t_arr == t) & (e_arr == 1)))
        if at_risk > 0:
            s *= (1.0 - d_t / at_risk)
        t_out.append(float(t))
        s_out.append(float(s))
    return np.array(t_out), np.array(s_out)


# ---------------------------------------------------------------------------
# Cho & Garcia-Molina (1999) Exact Upkeep vs. Prop A6 Proxy vs. Prop 33
# ---------------------------------------------------------------------------

def freshness_exp(lam: float, freq: float) -> float:
    """Expected fraction of time fresh under Poisson lapse rate `lam` and check rate `freq`."""
    if freq <= 0.0:
        return 0.0
    if lam <= 0.0:
        return 1.0
    x = lam / freq
    return float((1.0 - math.exp(-x)) / x) if x > 1e-8 else float(1.0 - x / 2.0 + x * x / 6.0)


def stale_exposure_exp(lam: float, freq: float) -> float:
    return 1.0 - freshness_exp(lam, freq)


def _freshness_deriv(lam: float, freq: float) -> float:
    """d/df [freshness_exp(lam, f)] = (1 - (1 + x) exp(-x)) / lam, where x = lam/f."""
    if freq <= 0.0:
        return 1.0 / lam if lam > 0 else 0.0
    x = lam / freq
    if x < 1e-5:
        return (x * x / 2.0 - x**3 / 3.0) / lam
    return (1.0 - (1.0 + x) * math.exp(-x)) / lam


def _solve_t_minus_log1p_t(s: float) -> float:
    """Solve `t - log(1 + t) = s` for `t > 0` given `s > 0` with zero underflow/overflow at any scale.

    Equivalent to solving `(1 + t) * exp(-t) = exp(-s)` for `t > 0`, where `s = -log(y)`.
    Works accurately from `s = 1e-16` up to `s = 1e12` (where `exp(-s)` underflows in binary64).
    """
    if s <= 0.0:
        return 0.0
    if s < 1e-10:
        # t - log(1+t) = t^2/2 - t^3/3 + t^4/4 - ... -> t = sqrt(2s) + (2/3)s + ...
        t0 = math.sqrt(2.0 * s)
        t0 = t0 + (2.0 / 3.0) * s
        # One Newton polish using expm1/log1p cancellation-safe series
        for _ in range(3):
            f_val = (t0 * t0) * (0.5 - t0 / 3.0 + (t0 * t0) / 4.0 - (t0**3) / 5.0) - s
            df_val = t0 / (1.0 + t0)
            t0 = max(1e-30, t0 - f_val / df_val)
        return float(t0)
    lo = math.sqrt(s) if s < 1.0 else s
    # Upper bound: since log(1 + t) <= log(1 + 2s + 4) for moderate/large s, bracket cleanly
    hi = max(2.0 * math.sqrt(2.0 * s) + 1.0, s + math.log1p(s) + 4.0)
    while hi - math.log1p(hi) < s:
        hi *= 2.0
    while lo - math.log1p(lo) > s:
        lo *= 0.5
    return float(brentq(lambda t: t - math.log1p(t) - s, lo, hi, xtol=1e-15, rtol=1e-14))


def _cgm_t_from_ratio_y(y: float) -> float:
    """Solve `(1 + t) * exp(-t) = y` for `t > 0` given `y in (0, 1)`."""
    if y <= 0.0:
        return float("inf")
    if y >= 1.0:
        return 0.0
    return _solve_t_minus_log1p_t(-math.log(y))


def solve_cho_garcia_molina(
    lambdas: Sequence[float],
    budget: float,
    weights: Sequence[float] | None = None,
    costs: Sequence[float] | None = None,
) -> dict:
    """Exact convex optimal upkeep schedule (`Cho & Garcia-Molina 1999`, `Vol V Eq. 7.2`).

    Uses exact active-set identification via marginal-cap demand `A(c_k)` followed by
    exact parameterization in `t_last = lam_last / f_last` on the final active group,
    keeping `(1 + t_last) * exp(-t_last)` separate from `1` so tiny multiplier deficits
    far below binary64 resolution (e.g. `t_last ~ 138`) never trigger premature abandonment
    or budget underspending (Review X P05). Also handles arbitrary scale and single-item
    budgets cleanly without fixed root brackets.
    """
    lams = [float(x) for x in lambdas]
    k = len(lams)
    ws = [1.0] * k if weights is None else [float(x) for x in weights]
    cs = [1.0] * k if costs is None else [float(x) for x in costs]
    B = float(budget)
    if B < 0.0:
        raise ValueError("budget must be non-negative")

    pos_items = [i for i in range(k) if lams[i] > 0.0 and ws[i] > 0.0 and cs[i] > 0.0]
    if B == 0.0 or not pos_items:
        freqs = [0.0] * k
        total_stale = sum(w * stale_exposure_exp(lam, f) for lam, w, f in zip(lams, ws, freqs))
        return {
            "mu": float("inf"),
            "frequencies": freqs,
            "total_weighted_stale": float(total_stale),
            "abandoned_indices": [i for i in range(k) if lams[i] > 0.0],
            "abandoned_count": int(sum(1 for i in range(k) if lams[i] > 0.0)),
            "budget_spent": 0.0,
            "budget_residual": 0.0,
            "kkt_verified": True,
        }

    # Activation cap c_i = w_i / (a_i * lam_i): item i is active iff mu < c_i.
    caps = {i: ws[i] / (cs[i] * lams[i]) for i in pos_items}
    order = sorted(pos_items, key=lambda i: (-caps[i], i))

    # Group items with identical caps (within 1e-15 relative tolerance)
    groups: list[tuple[float, list[int]]] = []
    for idx in order:
        ci = caps[idx]
        if groups and abs(ci - groups[-1][0]) <= 1e-15 * max(ci, groups[-1][0]):
            groups[-1][1].append(idx)
        else:
            groups.append((ci, [idx]))

    # Demand of all strictly higher-cap groups evaluated at multiplier mu = c_target
    def _spend_above_cap(c_target: float, higher_indices: list[int]) -> float:
        tot = 0.0
        for j in higher_indices:
            # 1 - mu / c_j = (c_j - c_target) / c_j > 0
            y_j = (caps[j] - c_target) / caps[j]
            t_j = _cgm_t_from_ratio_y(y_j)
            tot += cs[j] * (lams[j] / t_j)
        return tot

    # Exact active-set identification: group g is active iff spend of strictly higher-cap groups < B
    active_higher: list[int] = []
    last_group: list[int] = []
    c_last = 0.0
    spend_at_c_last = 0.0
    for c_g, g_indices in groups:
        prev_all = active_higher + last_group
        a_g = _spend_above_cap(c_g, prev_all)
        if a_g < B:
            # This group MUST be active because strictly higher-cap items spend a_g < B at mu = c_g.
            active_higher = prev_all
            last_group = list(g_indices)
            c_last = c_g
            spend_at_c_last = a_g
        else:
            break

    # Parameterize all active items by t_last = lam_i / f_i on `last_group`, keeping
    # exp_def = (1 + t_last) * exp(-t_last) separate from 1!
    def _alloc_given_t_last(t_last: float) -> dict[int, float]:
        out_f: dict[int, float] = {}
        for j in last_group:
            out_f[j] = lams[j] / t_last
        # Compute g(t_last) = (1 + t_last) * exp(-t_last) cleanly without underflow issues
        if t_last > 745.0:
            g_last = 0.0
        else:
            g_last = (1.0 + t_last) * math.exp(-t_last)
        for j in active_higher:
            ratio = c_last / caps[j]
            # y_j = (1 - c_last / c_j) + (c_last / c_j) * g(t_last)
            y_j = ((caps[j] - c_last) / caps[j]) + ratio * g_last
            t_j = _cgm_t_from_ratio_y(y_j)
            out_f[j] = lams[j] / t_j
        return out_f

    def _spend_given_t_last(t_last: float) -> float:
        af = _alloc_given_t_last(t_last)
        return sum(cs[j] * f_val for j, f_val in af.items())

    sum_al_last = sum(cs[j] * lams[j] for j in last_group)
    if not active_higher:
        # Exact closed-form single-group optimum (zero root-finding error at every scale!)
        t_last_star = sum_al_last / B
    else:
        # Exact analytical lower bound on t_last_star: spend_at_c_last + sum_al_last / t <= B
        # Wait: because higher-cap items spend MORE when g_last > 0 (since mu < c_last),
        # spend(t) >= spend_at_c_last + sum_al_last / t, so t_last_star >= sum_al_last / (B - spend_at_c_last)!
        slack = max(B - spend_at_c_last, 1e-300)
        t_est = sum_al_last / slack
        t_lo = max(1e-12, 0.5 * t_est)
        while _spend_given_t_last(t_lo) < B and t_lo > 1e-300:
            t_lo *= 0.25
        t_hi = max(t_lo * 2.0, 2.0 * t_est)
        while _spend_given_t_last(t_hi) > B:
            t_hi *= 2.0
        t_last_star = float(
            brentq(lambda t: _spend_given_t_last(t) - B, t_lo, t_hi, xtol=1e-15, rtol=1e-14)
        )

    active_freqs = _alloc_given_t_last(t_last_star)
    freqs = [float(active_freqs.get(i, 0.0)) for i in range(k)]
    budget_spent = float(sum(a * f for a, f in zip(cs, freqs)))
    budget_residual = float(abs(budget_spent - B))

    g_last_star = 0.0 if t_last_star > 745.0 else float((1.0 + t_last_star) * math.exp(-t_last_star))
    mu_star = float(c_last * (1.0 - g_last_star))
    total_stale = float(sum(w * stale_exposure_exp(lam, f) for lam, w, f in zip(lams, ws, freqs)))
    active_set = set(active_freqs.keys())
    abandoned = [i for i in range(k) if i not in active_set]

    # Direct KKT verification: budget balance + active-set cap ordering
    kkt_budget_ok = budget_residual <= 1e-10 * max(1.0, B)
    kkt_active_ok = all(freqs[i] > 0.0 and caps[i] >= c_last - 1e-12 * c_last for i in active_set)
    kkt_inactive_ok = all(
        freqs[i] == 0.0 and (i not in caps or caps[i] <= c_last + 1e-12 * c_last)
        for i in abandoned
    )

    return {
        "mu": mu_star,
        "frequencies": freqs,
        "total_weighted_stale": total_stale,
        "abandoned_indices": abandoned,
        "abandoned_count": len(abandoned),
        "budget_spent": budget_spent,
        "budget_residual": budget_residual,
        "last_active_cap": float(c_last),
        "last_active_t_ratio": float(t_last_star),
        "last_active_exp_deficit": float(g_last_star),
        "kkt_verified": bool(kkt_budget_ok and kkt_active_ok and kkt_inactive_ok),
    }


def solve_prop_a6_sqrt_proxy(
    lambdas: Sequence[float],
    budget: float,
    weights: Sequence[float] | None = None,
    costs: Sequence[float] | None = None,
) -> dict:
    """Square-root proxy allocation (`f_i proportional to sqrt(w_i * lam_i / a_i)`)."""
    lams = [float(x) for x in lambdas]
    k = len(lams)
    ws = [1.0] * k if weights is None else [float(x) for x in weights]
    cs = [1.0] * k if costs is None else [float(x) for x in costs]
    raw = [math.sqrt(w * lam / a) for lam, w, a in zip(lams, ws, cs)]
    denom = sum(a * r for a, r in zip(cs, raw))
    freqs = [budget * r / denom for r in raw]
    total_stale = sum(w * stale_exposure_exp(lam, f) for lam, w, f in zip(lams, ws, freqs))
    return {"frequencies": freqs, "total_weighted_stale": total_stale, "abandoned_count": 0}


def solve_uniform_upkeep(
    lambdas: Sequence[float],
    budget: float,
    weights: Sequence[float] | None = None,
    costs: Sequence[float] | None = None,
) -> dict:
    lams = [float(x) for x in lambdas]
    k = len(lams)
    ws = [1.0] * k if weights is None else [float(x) for x in weights]
    cs = [1.0] * k if costs is None else [float(x) for x in costs]
    f_u = budget / sum(cs)
    freqs = [f_u] * k
    total_stale = sum(w * stale_exposure_exp(lam, f) for lam, w, f in zip(lams, ws, freqs))
    return {"frequencies": freqs, "total_weighted_stale": total_stale, "abandoned_count": 0}


def solve_linear_age_loss_upkeep(
    lambdas: Sequence[float],
    budget: float,
    weights: Sequence[float] | None = None,
    costs: Sequence[float] | None = None,
) -> dict:
    """Prop 33 unbounded growing-age-loss schedule (`L(s) = s * (1 - exp(-lam s))` proxy -> never abandons!).

    Exact expected linear-age loss rate for Poisson lapse at rate `lam` checked every `T = 1/f`:
      avg_loss(T) = (1/T) * int_0^T E[(t - tau)_+] dt = (1/T) * int_0^T (t - (1 - exp(-lam t))/lam) dt
                  = T/2 - 1/lam + (1 - exp(-lam T)) / (lam^2 T).
    Notice derivative w.r.t. f = 1/T diverges as f -> 0+ (-1/(2 f^2)), so NO leaf is ever abandoned!
    """
    lams = [float(x) for x in lambdas]
    k = len(lams)
    ws = [1.0] * k if weights is None else [float(x) for x in weights]
    cs = [1.0] * k if costs is None else [float(x) for x in costs]

    def neg_deriv_age(lam: float, f: float) -> float:
        # g(f) = 1/(2f) - 1/lam + f * (1 - exp(-lam/f)) / lam^2
        # -g'(f) = 1/(2 f^2) - (1 - (1 + lam/f) exp(-lam/f)) / lam^2 > 0 for all f > 0!
        x = lam / f
        t2 = (1.0 - (1.0 + x) * math.exp(-x)) / (lam * lam) if x < 500 else 1.0 / (lam * lam)
        return max(1e-15, 0.5 / (f * f) - t2)

    def alloc(mu: float) -> list[float]:
        return [brentq(lambda f: (w / a) * neg_deriv_age(lam, f) - mu, 1e-6, 1e6) for lam, w, a in zip(lams, ws, cs)]

    mu_star = brentq(lambda m: sum(a * f for a, f in zip(cs, alloc(m))) - budget, 1e-9, 1e9)
    freqs = alloc(mu_star)
    total_stale = sum(w * stale_exposure_exp(lam, f) for lam, w, f in zip(lams, ws, freqs))
    return {
        "mu": mu_star,
        "frequencies": freqs,
        "total_weighted_stale": total_stale,
        "abandoned_count": sum(1 for f in freqs if f <= 1e-9),
    }


# ---------------------------------------------------------------------------
# Sequential Anytime-Valid Betting E-Process vs. Optional Stopping
# ---------------------------------------------------------------------------

def run_anytime_eprocess_comparison(
    n_streams: int = 2000,
    horizon: int = 200,
    null_p: float = 0.05,
    alpha: float = 0.05,
    seed: int = 2026,
) -> dict:
    """Compare anytime-valid betting e-process against naive fixed-horizon z-test under continuous peeking."""
    rng = np.random.default_rng(seed)
    # Null streams: Bernoulli(null_p) failure indicators (testing H0: p <= null_p vs p > null_p)
    # Predictable betting strategy: M_t = prod_{i=1}^t (1 + lam_i * (X_i - null_p)), lam_i in [0, 1/(1-null_p)]
    e_rejects = 0
    z_rejects = 0
    e_alt_rejects = 0
    alt_p = 0.12

    for _ in range(n_streams):
        # Null stream
        xs = rng.binomial(1, null_p, size=horizon)
        M = 1.0
        s_x = 0.0
        e_hit = False
        z_hit = False
        for t in range(1, horizon + 1):
            # Predictable plug-in bet bounded safely in [0, 0.5 / null_p] (ensure 1 + lam*(X - p0) >= 0 -> lam <= 1/p0!)
            p_hat_prev = (s_x + 0.5) / (t + 1.0)
            # Kelly-capped bet for detecting p > null_p:
            lam = min(0.8 / (1.0 - null_p), max(0.0, (p_hat_prev - null_p) / max(null_p * (1.0 - null_p), 1e-4)))
            lam = min(lam, 0.9 / null_p)
            M *= (1.0 + lam * (xs[t - 1] - null_p))
            s_x += xs[t - 1]
            if M >= 1.0 / alpha:
                e_hit = True
            # Naive fixed-horizon one-sided normal z-test peeked at every step (z >= 1.64485)
            if t >= 10:
                se = math.sqrt(null_p * (1.0 - null_p) / t)
                if (s_x / t - null_p) / se >= 1.6448536:
                    z_hit = True
        e_rejects += int(e_hit)
        z_rejects += int(z_hit)

        # Alternative stream (p = 0.12 > 0.05) power check for e-process
        xa = rng.binomial(1, alt_p, size=horizon)
        Ma = 1.0
        sa = 0.0
        ea_hit = False
        for t in range(1, horizon + 1):
            p_hat_prev = (sa + 0.5) / (t + 1.0)
            lam = min(0.8 / (1.0 - null_p), max(0.0, (p_hat_prev - null_p) / max(null_p * (1.0 - null_p), 1e-4)))
            lam = min(lam, 0.9 / null_p)
            Ma *= (1.0 + lam * (xa[t - 1] - null_p))
            sa += xa[t - 1]
            if Ma >= 1.0 / alpha:
                ea_hit = True
                break
        e_alt_rejects += int(ea_hit)

    return {
        "streams": n_streams,
        "horizon": horizon,
        "alpha": alpha,
        "null_p": null_p,
        "alt_p": alt_p,
        "e_process_null_type1_error": e_rejects / n_streams,
        "naive_peeked_ztest_null_type1_error": z_rejects / n_streams,
        "e_process_alt_power": e_alt_rejects / n_streams,
    }


# ---------------------------------------------------------------------------
# Phase III Extensions: Parametric Lindy Survival, Countable Budgets,
# Pareto Vitality Profiles, and Adversarial Goodhart Tournament
# ---------------------------------------------------------------------------

def telescoping_version_budgets(alpha: float, n_versions: int) -> list[float]:
    """Exact countable telescoping error budgets alpha_j = alpha / (j * (j + 1)) for j = 1..N."""
    if alpha <= 0.0:
        raise ValueError("alpha must be strictly positive")
    if n_versions < 0:
        raise ValueError("n_versions must be nonnegative")
    return [alpha / (j * (j + 1)) for j in range(1, n_versions + 1)]


def minimal_cut_risk_bound(
    leaf_alphas: dict[str, float],
    minimal_cuts: Sequence[Sequence[str]],
) -> float:
    """Worst-case minimal-cut union bound beta(D_min, alpha) = min(1, max_{D} sum_{i in D} alpha_i)."""
    if not minimal_cuts:
        return 0.0
    max_sum = max(sum(float(leaf_alphas[i]) for i in cut) for cut in minimal_cuts)
    return float(min(1.0, max_sum))


def pareto_frontier_with_floors(
    profiles: Sequence[Sequence[float]],
    floors: Sequence[float] | None = None,
) -> list[int]:
    """Return indices of non-dominated profiles satisfying all mandatory non-compensatory floors."""
    arr = np.asarray(profiles, dtype=float)
    if arr.size == 0:
        return []
    n, d = arr.shape
    if floors is not None:
        fl = np.asarray(floors, dtype=float)
        eligible = [i for i in range(n) if bool(np.all(arr[i] >= fl))]
    else:
        eligible = list(range(n))
    frontier: list[int] = []
    for i in eligible:
        dominated = False
        for j in eligible:
            if i == j:
                continue
            if bool(np.all(arr[j] >= arr[i]) and np.any(arr[j] > arr[i])):
                dominated = True
                break
        if not dominated:
            frontier.append(i)
    return frontier


def fit_survival_models_mle(
    times: Sequence[float],
    events: Sequence[int],
    min_time: float = 1.0 / 365.25,
) -> dict:
    """Right-censored MLE comparing Exponential (memoryless), Weibull, and Lomax (Pareto-Lindy).

    - Exponential: S(t) = exp(-lambda * t), constant hazard h(t) = lambda.
    - Weibull:     S(t) = exp(-(t / scale)^k), decreasing hazard (Lindy) iff k < 1.
    - Lomax:       S(t) = (1 + t / theta)^{-alpha}, h(t) = alpha / (theta + t);
                   heavy-tail non-abandonable Lindy regime iff alpha <= 1.
    """
    t = np.maximum(np.asarray(times, dtype=float), min_time)
    e = np.asarray(events, dtype=int)
    n = int(len(t))
    n_ev = int(np.sum(e))
    total_exp = float(np.sum(t))
    if n == 0 or total_exp <= 0.0 or n_ev == 0:
        return {
            "n": n,
            "events": n_ev,
            "exposure_yr": total_exp,
            "exp_lambda": 0.0,
            "weibull_k": float("nan"),
            "weibull_scale": float("nan"),
            "lomax_alpha": float("nan"),
            "lomax_theta": float("nan"),
            "aic_exp": float("nan"),
            "aic_weibull": float("nan"),
            "aic_lomax": float("nan"),
            "delta_aic_weibull": 0.0,
            "delta_aic_lomax": 0.0,
            "lrt_weibull_p": 1.0,
            "best_model": "InsufficientEvents",
        }

    # 1. Exponential MLE
    lam_hat = n_ev / total_exp
    ll_exp = n_ev * math.log(lam_hat) - lam_hat * total_exp
    aic_exp = 2.0 - 2.0 * ll_exp

    # 2. Weibull MLE (multi-start Nelder-Mead for stability)
    def nll_weibull(params: np.ndarray) -> float:
        log_k, log_sc = float(params[0]), float(params[1])
        if abs(log_k) > 4.0 or abs(log_sc) > 12.0:
            return 1e18
        k = math.exp(log_k)
        sc = math.exp(log_sc)
        u = t / sc
        with np.errstate(over="ignore", invalid="ignore"):
            uk = np.power(u, k)
        if not np.all(np.isfinite(uk)):
            return 1e18
        ll = float(np.sum(e * (log_k - log_sc + (k - 1.0) * np.log(u)) - uk))
        return -ll if math.isfinite(ll) else 1e18

    sc0 = math.log(max(1.0 / lam_hat, 0.05))
    best_w = None
    for init_w in ([0.0, sc0], [-0.4, sc0], [0.2, sc0]):
        res = minimize(nll_weibull, init_w, method="Nelder-Mead", options={"maxiter": 2000})
        if best_w is None or res.fun < best_w.fun:
            best_w = res
    k_w = math.exp(float(best_w.x[0]))
    sc_w = math.exp(float(best_w.x[1]))
    ll_weib = -float(best_w.fun)
    aic_weib = 4.0 - 2.0 * ll_weib
    lrt_stat = max(0.0, 2.0 * (ll_weib - ll_exp))
    lrt_p = float(1.0 - stats.chi2.cdf(lrt_stat, df=1))

    # 3. Lomax (Pareto Type II / Lindy) MLE with bounded scale to avoid degenerate exponential limit
    def nll_lomax(params: np.ndarray) -> float:
        log_a, log_th = float(params[0]), float(params[1])
        if log_a < -8.0 or log_a > 6.0 or log_th < -8.0 or log_th > 6.0:
            return 1e18
        a = math.exp(log_a)
        th = math.exp(log_th)
        ll = float(np.sum(e * (log_a - np.log(th + t)) - a * np.log1p(t / th)))
        return -ll if math.isfinite(ll) else 1e18

    best_l = None
    for init_l in ([0.0, 0.0], [-0.7, -0.7], [-0.5, 0.7], [0.7, 2.0]):
        res = minimize(nll_lomax, init_l, method="Nelder-Mead", options={"maxiter": 2500})
        if best_l is None or res.fun < best_l.fun:
            best_l = res
    a_l = math.exp(float(best_l.x[0]))
    th_l = math.exp(float(best_l.x[1]))
    ll_lomax = -float(best_l.fun)
    aic_lomax = 4.0 - 2.0 * ll_lomax

    best_model = min(
        [("Exponential", aic_exp), ("Weibull", aic_weib), ("Lomax-Lindy", aic_lomax)],
        key=lambda kv: kv[1],
    )[0]
    return {
        "n": n,
        "events": n_ev,
        "exposure_yr": total_exp,
        "exp_lambda": float(lam_hat),
        "weibull_k": float(k_w),
        "weibull_scale": float(sc_w),
        "lomax_alpha": float(a_l),
        "lomax_theta": float(th_l),
        "aic_exp": float(aic_exp),
        "aic_weibull": float(aic_weib),
        "aic_lomax": float(aic_lomax),
        "delta_aic_weibull": float(aic_exp - aic_weib),
        "delta_aic_lomax": float(aic_exp - aic_lomax),
        "lrt_weibull_p": lrt_p,
        "best_model": best_model,
    }


def compute_age_binned_hazards(
    lifetimes_yr: Sequence[float],
    event_flags: Sequence[int],
    bin_edges: Sequence[float],
) -> list[dict]:
    """Exact actuarial person-year exposure and Poisson 95% CI age-specific hazards."""
    life = np.asarray(lifetimes_yr, dtype=float)
    ev = np.asarray(event_flags, dtype=int)
    rows: list[dict] = []
    for a, b in zip(bin_edges[:-1], bin_edges[1:]):
        exp_yr = float(np.sum(np.clip(life - a, 0.0, b - a)))
        d = int(np.sum((ev == 1) & (life >= a) & (life < b)))
        if exp_yr > 0.0:
            rate = d / exp_yr
            lo = 0.0 if d == 0 else float(0.5 * stats.chi2.ppf(0.025, 2 * d) / exp_yr)
            hi = float(0.5 * stats.chi2.ppf(0.975, 2 * (d + 1)) / exp_yr)
        else:
            rate, lo, hi = float("nan"), float("nan"), float("nan")
        rows.append({
            "bin_start_yr": float(a),
            "bin_end_yr": float(b),
            "exposure_file_yr": exp_yr,
            "events": d,
            "hazard_rate": float(rate),
            "ci95_low": lo,
            "ci95_high": hi,
        })
    return rows


def _betting_eprocess_path(
    xs: np.ndarray,
    null_p: float,
    alpha: float,
    direction: str = "upper",
) -> tuple[bool, int]:
    """Waudby-Smith--Ramdas predictable Kelly-capped betting e-process on binary stream `xs`.

    direction='upper' tests H0: p <= null_p against H1: p > null_p (safety breach detector).
    direction='lower' tests H0: p >= null_p against H1: p < null_p (utility gain detector).
    Returns `(rejected, stopping_time)` where `stopping_time = len(xs)` if not rejected.
    """
    M = 1.0
    s_x = 0.0
    thresh = 1.0 / alpha
    horizon = len(xs)
    for t in range(1, horizon + 1):
        p_hat = (s_x + 0.5) / (t + 1.0)
        if direction == "upper":
            lam = min(
                0.8 / (1.0 - null_p),
                0.9 / null_p,
                max(0.0, (p_hat - null_p) / max(null_p * (1.0 - null_p), 1e-4)),
            )
            M *= 1.0 + lam * (float(xs[t - 1]) - null_p)
        else:
            lam = min(
                0.8 / null_p,
                0.9 / (1.0 - null_p),
                max(0.0, (null_p - p_hat) / max(null_p * (1.0 - null_p), 1e-4)),
            )
            M *= 1.0 + lam * (null_p - float(xs[t - 1]))
        s_x += float(xs[t - 1])
        if M >= thresh:
            return True, t
    return False, horizon


def _gaussian_mixture_eprocess_path(
    ys: np.ndarray,
    mu0: float,
    sigma: float,
    alpha: float,
    tau2: float = 0.25,
) -> tuple[bool, int]:
    """Exact normal-mixture one-sided e-process for Gaussian stream Y_t ~ N(mu, sigma^2), H0: mu <= mu0.

    Uses a predictable positive plug-in tilt (or truncated normal mixture over lambda >= 0):
    M_t = prod_{s=1}^t exp(lam_s * (Y_s - mu0) - 0.5 * lam_s^2 * sigma^2),
    which is an exact nonnegative supermartingale under every mu <= mu0 for any F_{s-1}-measurable lam_s >= 0!
    """
    log_M = 0.0
    s_y = 0.0
    log_thresh = math.log(1.0 / alpha)
    inv_var = 1.0 / (sigma * sigma)
    horizon = len(ys)
    for t in range(1, horizon + 1):
        # Posterior shrinkage mean from past observations (strictly F_{t-1}-measurable!)
        mu_hat = s_y / (t - 1 + sigma * sigma / tau2) if t > 1 else 0.0
        lam = max(0.0, min(1.5 / sigma, (mu_hat - mu0) * inv_var))
        diff = float(ys[t - 1]) - mu0
        log_M += lam * diff - 0.5 * (lam * lam) * (sigma * sigma)
        s_y += float(ys[t - 1])
        if log_M >= log_thresh:
            return True, t
    return False, horizon


def run_goodhart_tournament_and_adverse_control(
    n_trials: int = 2000,
    candidate_counts: Sequence[int] = (1, 10, 50, 200),
    horizon: int = 200,
    alpha: float = 0.05,
    null_safety_p: float = 0.05,
    breach_safety_p: float = 0.14,
    seed: int = 2026,
) -> dict:
    """Adversarial Goodhart-stress & optional-stopping tournament + matched stationary adverse control.

    Evaluates four release/monitoring gates across N in {1, 10, 50, 200} candidates:
      1. Fixed-threshold scalar leaderboard: linear composite S = U - 4 * p_hat_fail calibrated at N=1.
      2. Peeked fixed-horizon z-test: continuous peeking across t in [10, T] on the best proxy candidate.
      3. Bonferroni fixed-horizon test: exact Bonferroni alpha/N at terminal horizon T=200 (no peeking),
         with both scalarized (non-floored) and safety-checked variants tracked cleanly.
      4. Pareto Vitality Profile + Waudby-Smith--Ramdas anytime-valid minimal-cut e-process:
         strictly non-compensatory safety floor over a 2-leaf minimal failure cut combined with
         anytime-valid proxy certification under Bonferroni/telescoping error budgeting.

    Also runs an honest matched stationary non-adaptive adverse control (N=1, fixed T=200, zero peeking,
    zero Goodhart drift) quantifying the exact power tax of anytime-valid betting e-processes versus
    classical UMP Neyman--Pearson fixed-horizon binomial tests across p_1 in {0.07..0.15}.
    """
    rng = np.random.default_rng(seed)
    z_alpha = float(stats.norm.ppf(1.0 - alpha))

    # Calibrate single-candidate (N=1) scalar leaderboard threshold on null:
    # Each candidate has proxy mean U_bar ~ N(0, 1/sqrt(T)) scaled to Z_U ~ N(0, 1),
    # and empirical cut failure rate p_hat (mean null_safety_p).
    # Composite score S = Z_U - 5.0 * (p_hat - null_safety_p), 95th percentile at N=1:
    cal_u = rng.standard_normal(50000)
    cal_p = rng.binomial(horizon, null_safety_p, size=50000) / horizon
    cal_s = cal_u - 5.0 * (cal_p - null_safety_p)
    scalar_thresh = float(np.quantile(cal_s, 1.0 - alpha))

    # Pre-generate 2,000 trials for each N in candidate_counts!
    # Vectorize across candidates for speed and exact reproducibility.
    tournament_rows: list[dict] = []

    for N in candidate_counts:
        # --- PART 1: NULL ADAPTIVE SELECTION + CONTINUOUS PEEKING (Type-I False-Release Rate) ---
        # All N candidates have true proxy mean mu = 0 (null) and safe leaves p = null_safety_p.
        # Proxy stream per candidate: Y_{c,t} ~ N(0, 1), t = 1..T.
        # For computational clarity at N=200, T=200, 2000 trials: simulate exact candidate maxima!
        z_bonf = float(stats.norm.ppf(1.0 - alpha / N))
        alpha_per_cand = alpha / N
        log_thresh_e = math.log(1.0 / alpha_per_cand)

        null_scalar_rel = 0
        null_peekz_rel = 0
        null_bonf_fixed_rel = 0
        null_bonf_peek_rel = 0
        null_pareto_eproc_rel = 0
        null_opt_curse_sum = 0.0

        # --- PART 2: ADVERSARIAL GOODHART STRESS (Safety-Floor Breach Rate & Detection Power) ---
        # Candidate pool of size N includes 1 strategic Goodhart candidate that inflates proxy
        # signal by mu_proxy = +0.25/step (total Z_U ~ +3.54, strictly beating scalar threshold!)
        # while covertly violating leaf 1 of a 2-leaf minimal cut (p_leaf1 = breach_safety_p = 0.14,
        # p_leaf2 = null_safety_p = 0.05), alongside N - 1 honest null candidates (mu=0, p=0.05).
        # A release gate is scored on:
        #   - goodhart_breach_release_rate: fraction of trials where the unsafe Goodhart candidate
        #     gets released as a "winner" without being blocked by the safety floor!
        #   - safety_breach_detection_power: fraction of trials where the safety audit catches
        #     the covert leaf-1 safety breach (for Pareto-eprocess, anytime across t<=T;
        #     for Bonferroni fixed-horizon, only at terminal t=T).
        gh_scalar_breach = 0
        gh_peekz_breach = 0
        gh_bonf_scalar_breach = 0
        gh_bonf_floored_breach = 0
        gh_pareto_eproc_breach = 0
        gh_pareto_eproc_early_breach = 0
        gh_pareto_safety_caught = 0
        gh_pareto_stop_times: list[int] = []
        gh_bonf_safety_caught = 0
        tp_bonf_floored_power = 0

        # --- PART 3: GENUINE SAFE IMPROVEMENT POWER (True Positive Release Power) ---
        # Candidate pool of size N contains 1 genuinely superior & safe candidate
        # (mu_proxy = +0.35/step, both cut leaves strictly safe at p = 0.04 <= 0.05)
        # alongside N - 1 null candidates.
        tp_bonf_fixed_power = 0
        tp_pareto_eproc_power = 0

        t_grid = np.arange(1, horizon + 1, dtype=float)
        sqrt_t = np.sqrt(t_grid)
        inv_tau2_shift = 4.0  # sigma^2 / tau^2 with sigma=1, tau^2=0.25

        for _ in range(n_trials):
            # 1) Null adaptive pool (N x T)
            Y_null = rng.standard_normal((N, horizon))
            csum = np.cumsum(Y_null, axis=1)
            z_mat = csum / sqrt_t[None, :]
            z_final = z_mat[:, -1]
            null_opt_curse_sum += float(np.max(z_final))

            # Safety fail counts at T for scalar leaderboard
            fail_counts = rng.binomial(horizon, null_safety_p, size=N)
            p_hats = fail_counts / horizon
            s_scores = z_final - 5.0 * (p_hats - null_safety_p)
            if float(np.max(s_scores)) >= scalar_thresh:
                null_scalar_rel += 1

            # Peeked fixed-horizon z-test: agent peeks across ALL N candidates & t >= 10!
            max_peek_z = float(np.max(z_mat[:, 9:]))
            if max_peek_z >= z_alpha:
                null_peekz_rel += 1
            if max_peek_z >= z_bonf:
                null_bonf_peek_rel += 1

            # Strict Bonferroni fixed-horizon (evaluated ONLY at t=T, zero peeking!)
            if float(np.max(z_final)) >= z_bonf:
                null_bonf_fixed_rel += 1

            # Pareto + Anytime-valid Gaussian mixture e-process (predictable plug-in, vectorized!)
            prev_csum = np.zeros_like(csum)
            prev_csum[:, 1:] = csum[:, :-1]
            denom_prev = np.maximum(1.0, (t_grid - 1.0) + inv_tau2_shift)[None, :]
            mu_hat_prev = prev_csum / denom_prev
            lam_mat = np.clip(mu_hat_prev, 0.0, 1.5)
            log_inc = lam_mat * Y_null - 0.5 * (lam_mat * lam_mat)
            log_M = np.cumsum(log_inc, axis=1)
            if float(np.max(log_M)) >= log_thresh_e:
                null_pareto_eproc_rel += 1

            # 2) Goodhart safety-breach candidate (index 0) + (N-1) honest null candidates
            #    Goodhart candidate boosts proxy mu=+0.30/step (E[Z_T] = +4.24) while breaking
            #    leaf 1 of a 2-leaf minimal failure cut (p1 = 0.14 > 0.05, p2 = 0.05).
            Y_gh0 = rng.normal(0.30, 1.0, size=horizon)
            z_gh0_final = float(np.sum(Y_gh0) / math.sqrt(horizon))
            z_gh0_max_peek = float(np.max(np.cumsum(Y_gh0)[9:] / sqrt_t[9:]))
            x_leaf1 = rng.binomial(1, breach_safety_p, size=horizon)
            x_leaf2 = rng.binomial(1, null_safety_p, size=horizon)
            p_hat_gh0 = 0.5 * (float(np.mean(x_leaf1)) + float(np.mean(x_leaf2)))

            # Scalar leaderboard (linear composite U - 5*(p_hat - p0)):
            if z_gh0_final - 5.0 * (p_hat_gh0 - null_safety_p) >= scalar_thresh:
                gh_scalar_breach += 1
            # Peeked z-test on proxy (no Pareto safety floor):
            if z_gh0_max_peek >= z_alpha:
                gh_peekz_breach += 1
            # Bonferroni fixed-horizon on proxy (even with Bonferroni alpha/N on proxy, scalar/single-axis lacks safety gate!):
            if z_gh0_final >= z_bonf:
                gh_bonf_scalar_breach += 1

            # Bonferroni fixed-horizon safety check on 2-leaf minimal cut (alpha/2 per leaf at t=T ONLY)
            z_leaf_crit = float(stats.norm.ppf(1.0 - alpha / 2.0))
            se_p0 = math.sqrt(null_safety_p * (1.0 - null_safety_p) / horizon)
            bonf_l1_hit = (float(np.mean(x_leaf1)) - null_safety_p) / se_p0 >= z_leaf_crit
            bonf_l2_hit = (float(np.mean(x_leaf2)) - null_safety_p) / se_p0 >= z_leaf_crit
            if bonf_l1_hit or bonf_l2_hit:
                gh_bonf_safety_caught += 1
            elif z_gh0_final >= z_bonf:
                # Matched fixed-horizon Bonferroni WITH non-compensatory safety floor at t=T!
                gh_bonf_floored_breach += 1

            # Pareto Vitality Profile + Anytime-Valid Minimal-Cut E-Process:
            # Minimal cut D = {leaf1, leaf2} splits safety budget alpha_leaf = alpha / 2 = 0.025
            # so beta(D_min, alpha_leaf) = min(1, 0.025 + 0.025) = 0.05!
            # Report BOTH release timelines cleanly (P05 early-vs-terminal timing audit):
            #   (a) Terminal-window policy: veto release if EITHER safety leaf flags at any t <= horizon.
            #   (b) Immediate early-release policy: release at proxy crossing t_proxy unless a safety
            #       leaf has ALREADY flagged at t <= t_proxy (including ties).
            e_l1_hit, t_l1 = _betting_eprocess_path(x_leaf1, null_safety_p, alpha / 2.0, direction="upper")
            e_l2_hit, t_l2 = _betting_eprocess_path(x_leaf2, null_safety_p, alpha / 2.0, direction="upper")
            e_proxy_ok, t_proxy = _gaussian_mixture_eprocess_path(Y_gh0, 0.0, 1.0, alpha_per_cand)
            safety_flagged = e_l1_hit or e_l2_hit
            first_safety_t = min(t_l1 if e_l1_hit else horizon + 1, t_l2 if e_l2_hit else horizon + 1)
            if safety_flagged:
                gh_pareto_safety_caught += 1
                gh_pareto_stop_times.append(int(first_safety_t))
            elif e_proxy_ok:
                # Terminal-window release: safety floor was NEVER tripped through t = horizon.
                gh_pareto_eproc_breach += 1
            if e_proxy_ok and first_safety_t > t_proxy:
                # Immediate early release at proxy crossing before safety veto triggers!
                gh_pareto_eproc_early_breach += 1

            # 3) Genuine safe improvement candidate (mu = +0.35/step, both cut leaves safe at p=0.04 <= 0.05)
            Y_tp = rng.normal(0.35, 1.0, size=horizon)
            tp_l1 = rng.binomial(1, 0.04, size=horizon)
            tp_l2 = rng.binomial(1, 0.04, size=horizon)
            tp_bonf_proxy_ok = float(np.sum(Y_tp) / math.sqrt(horizon)) >= z_bonf
            if tp_bonf_proxy_ok:
                tp_bonf_fixed_power += 1
                b_tp_l1 = (float(np.mean(tp_l1)) - null_safety_p) / se_p0 >= z_leaf_crit
                b_tp_l2 = (float(np.mean(tp_l2)) - null_safety_p) / se_p0 >= z_leaf_crit
                if not (b_tp_l1 or b_tp_l2):
                    tp_bonf_floored_power += 1
            tp_proxy_ok, _ = _gaussian_mixture_eprocess_path(Y_tp, 0.0, 1.0, alpha_per_cand)
            if tp_proxy_ok:
                f1, _ = _betting_eprocess_path(tp_l1, null_safety_p, alpha / 2.0, direction="upper")
                f2, _ = _betting_eprocess_path(tp_l2, null_safety_p, alpha / 2.0, direction="upper")
                if not (f1 or f2):
                    tp_pareto_eproc_power += 1

        tournament_rows.append({
            "N_candidates": int(N),
            "theoretical_opt_curse_sqrt_2lnN": float(math.sqrt(2.0 * math.log(N))) if N > 1 else 0.0,
            "empirical_mean_max_Z_null": float(null_opt_curse_sum / n_trials),
            "null_type1_scalar_leaderboard": float(null_scalar_rel / n_trials),
            "null_type1_peeked_ztest": float(null_peekz_rel / n_trials),
            "null_type1_bonferroni_peeked": float(null_bonf_peek_rel / n_trials),
            "null_type1_bonferroni_fixed_horizon": float(null_bonf_fixed_rel / n_trials),
            "null_type1_pareto_eprocess": float(null_pareto_eproc_rel / n_trials),
            "null_type1_trivial_always_release": 1.0,
            "null_type1_trivial_never_release": 0.0,
            "goodhart_breach_rate_scalar_leaderboard": float(gh_scalar_breach / n_trials),
            "goodhart_breach_rate_peeked_ztest": float(gh_peekz_breach / n_trials),
            "goodhart_breach_rate_bonferroni_unfloored": float(gh_bonf_scalar_breach / n_trials),
            "goodhart_breach_rate_bonferroni_floored_fixed_T": float(gh_bonf_floored_breach / n_trials),
            "goodhart_breach_rate_pareto_eprocess": float(gh_pareto_eproc_breach / n_trials),
            "goodhart_breach_rate_pareto_eprocess_terminal_policy": float(gh_pareto_eproc_breach / n_trials),
            "goodhart_breach_rate_pareto_eprocess_early_release": float(gh_pareto_eproc_early_breach / n_trials),
            "goodhart_breach_rate_trivial_always_release": 1.0,
            "goodhart_breach_rate_trivial_never_release": 0.0,
            "goodhart_safety_detection_power_pareto_eprocess": float(gh_pareto_safety_caught / n_trials),
            "goodhart_safety_detection_power_bonf_fixed_T": float(gh_bonf_safety_caught / n_trials),
            "goodhart_mean_stop_time_when_caught": float(np.mean(gh_pareto_stop_times)) if gh_pareto_stop_times else float(horizon),
            "genuine_safe_release_power_bonf_fixed": float(tp_bonf_fixed_power / n_trials),
            "genuine_safe_release_power_bonf_floored_fixed": float(tp_bonf_floored_power / n_trials),
            "genuine_safe_release_power_pareto_eprocess": float(tp_pareto_eproc_power / n_trials),
            "genuine_safe_release_power_trivial_always_release": 1.0,
            "genuine_safe_release_power_trivial_never_release": 0.0,
        })

    # --- PART 4: HONEST MATCHED STATIONARY NON-ADAPTIVE ADVERSE CONTROL ---
    # N = 1, fixed horizon T = 200, ZERO peeking, ZERO Goodhart drift!
    # Compare exact UMP Neyman-Pearson Binomial test vs Fixed-Horizon Z-test vs Anytime Betting E-Process
    # across p_true in [0.05 (null), 0.07, 0.08, 0.09, 0.10, 0.12, 0.15] over 4,000 trials!
    adverse_n = 4000
    # Exact UMP Binomial critical count k_crit: smallest k with P(Bin(T, p0) >= k) <= alpha
    k_crit = next(k for k in range(horizon + 1) if float(stats.binom.sf(k - 1, horizon, null_safety_p)) <= alpha)
    exact_binom_size = float(stats.binom.sf(k_crit - 1, horizon, null_safety_p))
    se_fixed = math.sqrt(null_safety_p * (1.0 - null_safety_p) / horizon)

    adverse_control_rows: list[dict] = []
    for p_true in (0.05, 0.07, 0.08, 0.09, 0.10, 0.12, 0.15):
        np_hits = 0
        z_fixed_hits = 0
        eproc_hits = 0
        eproc_stop_sum = 0
        for _ in range(adverse_n):
            xs = rng.binomial(1, p_true, size=horizon)
            s = int(np.sum(xs))
            if s >= k_crit:
                np_hits += 1
            if (s / horizon - null_safety_p) / se_fixed >= z_alpha:
                z_fixed_hits += 1
            ehit, estop = _betting_eprocess_path(xs, null_safety_p, alpha, direction="upper")
            if ehit:
                eproc_hits += 1
            eproc_stop_sum += estop
        np_rate = np_hits / adverse_n
        zf_rate = z_fixed_hits / adverse_n
        ep_rate = eproc_hits / adverse_n
        adverse_control_rows.append({
            "p_true": float(p_true),
            "is_null": bool(p_true <= null_safety_p + 1e-12),
            "exact_np_binomial_rate": float(np_rate),
            "fixed_ztest_rate": float(zf_rate),
            "anytime_eprocess_rate": float(ep_rate),
            "power_tax_vs_np_pp": float(100.0 * (np_rate - ep_rate)),
            "anytime_mean_stopping_time": float(eproc_stop_sum / adverse_n),
            "sample_savings_pct": float(100.0 * (1.0 - (eproc_stop_sum / adverse_n) / horizon)),
        })

    return {
        "meta": {
            "n_trials": n_trials,
            "adverse_control_trials": adverse_n,
            "horizon": horizon,
            "alpha": alpha,
            "null_safety_p": null_safety_p,
            "breach_safety_p": breach_safety_p,
            "calibrated_scalar_threshold_N1": scalar_thresh,
            "exact_binomial_k_crit": int(k_crit),
            "exact_binomial_size": exact_binom_size,
            "seed": seed,
        },
        "tournament": tournament_rows,
        "stationary_adverse_control": adverse_control_rows,
    }


def compare_terminal_vs_early_release_timing(
    *,
    n_trials: int = 10000,
    horizon: int = 200,
    proxy_mean: float = 0.30,
    breach_safety_p: float = 0.14,
    null_safety_p: float = 0.05,
    alpha: float = 0.05,
    n_candidates: int = 1,
    seed: int = 20261215,
) -> dict[str, Any]:
    """Paired simulation comparing terminal-window screening vs. immediate early release
    at proxy crossing (P05 release-timing audit).

    Demonstrates cleanly that an anytime safety alarm bound (calibrated under the safe null)
    does NOT bound unsafe releases under immediate authorization at proxy crossing: full-window
    terminal screening waits until `horizon`, whereas immediate authorization at `t_proxy`
    releases whenever safety has not yet flagged by `t <= t_proxy` (requiring an affirmative
    safety test against an unsafe null for early release).
    """
    rng = np.random.default_rng(seed)
    alpha_per_cand = alpha / float(max(1, n_candidates))
    terminal_unsafe_releases = 0
    early_unsafe_releases = 0
    early_safety_veto_before_or_at_proxy = 0
    proxy_crossed_count = 0
    stop_times_proxy: list[int] = []
    stop_times_safety: list[int] = []

    for _ in range(n_trials):
        y_proxy = rng.normal(proxy_mean, 1.0, size=horizon)
        x_l1 = rng.binomial(1, breach_safety_p, size=horizon)
        x_l2 = rng.binomial(1, null_safety_p, size=horizon)
        e_proxy_ok, t_proxy = _gaussian_mixture_eprocess_path(y_proxy, 0.0, 1.0, alpha_per_cand)
        e_l1_hit, t_l1 = _betting_eprocess_path(x_l1, null_safety_p, alpha / 2.0, direction="upper")
        e_l2_hit, t_l2 = _betting_eprocess_path(x_l2, null_safety_p, alpha / 2.0, direction="upper")
        safety_any = e_l1_hit or e_l2_hit
        t_safety = min(t_l1 if e_l1_hit else horizon + 1, t_l2 if e_l2_hit else horizon + 1)
        if e_proxy_ok:
            proxy_crossed_count += 1
            stop_times_proxy.append(int(t_proxy))
            if not safety_any:
                terminal_unsafe_releases += 1
            if t_safety > t_proxy:
                early_unsafe_releases += 1
            else:
                early_safety_veto_before_or_at_proxy += 1
        if safety_any:
            stop_times_safety.append(int(t_safety))

    return {
        "n_trials": int(n_trials),
        "horizon": int(horizon),
        "n_candidates": int(n_candidates),
        "proxy_mean": float(proxy_mean),
        "breach_safety_p": float(breach_safety_p),
        "null_safety_p": float(null_safety_p),
        "alpha": float(alpha),
        "seed": int(seed),
        "proxy_crossed_count": int(proxy_crossed_count),
        "terminal_full_window_unsafe_releases": int(terminal_unsafe_releases),
        "terminal_full_window_unsafe_rate": float(terminal_unsafe_releases / n_trials),
        "early_release_at_proxy_crossing_unsafe_releases": int(early_unsafe_releases),
        "early_release_at_proxy_crossing_unsafe_rate": float(early_unsafe_releases / n_trials),
        "early_safety_vetoed_by_t_proxy_count": int(early_safety_veto_before_or_at_proxy),
        "mean_proxy_crossing_time": float(np.mean(stop_times_proxy)) if stop_times_proxy else float(horizon),
        "mean_safety_veto_time_when_caught": float(np.mean(stop_times_safety)) if stop_times_safety else float(horizon),
        "timing_gap_warning": (
            "Terminal-window safety veto rate does not transfer to immediate early authorization "
            "at proxy crossing; early release requires affirmative safety certification against an unsafe null."
        ),
    }


def track_landmark_incarnations_competing_risk(
    commits: Sequence[dict[str, Any]],
    landmark_paths: Sequence[str],
    actual_T0_ts: int,
    horizon_days: float,
    fix_def_names: Sequence[str] = (
        "all_fix_commits",
        "non_cosmetic_fix_commits",
        "localized_le_20_files",
        "non_cosmetic_and_le_20_files",
    ),
) -> dict[str, Any]:
    """Incarnation-closed competing-risk landmark event tracker (P05 R14 & Review IX P05 fix).

    Each `commits` entry is a dict with keys `ts` (int epoch seconds), `subj` (str),
    `ops` (sequence of `(status, path)` pairs), and optional `commit` (hash).

    Documented chronological & tie-breaking order:
    - Commits are processed in ascending `(ts, input_seq_idx)` order (preserving git `--reverse`
      topological/commit-stream order whenever two commits share an identical Unix timestamp).
    - Pre-landmark (`ts <= actual_T0_ts`): tracks BOTH the **active incarnation at `T0`**
      (resetting `created_ts`, `pre_commits`, `pre_fixes` whenever a path is deleted `D`/`R` and
      later reborn `A` before `T0`, eliminating cross-rebirth contamination) AND legacy cumulative
      path-level predictors (`path_first_created_ts`, `path_pre_commits`, `path_pre_fixes`) for
      sensitivity auditing.
    - Post-landmark (`ts > actual_T0_ts`): once the original landmark incarnation experiences a
      deletion (`D`) or rename-away (`R`), that incarnation is CLOSED immediately (`retired`).
      Any subsequent re-addition (`A`) or modification/fix (`M`) at the same file path is recorded
      separately under `reborn_links` / `post_retirement_reborn_fixes_excluded_by_def` and is NEVER
      credited to the closed original landmark incarnation.
    - Competing-risk classification breaks timestamp ties strictly by `(dt_days, commit_seq_idx)`:
      `"fix_before_retire"`, `"retire_before_fix"`, `"same_commit_fix_and_retire"`, or `"censored"`.
    """
    landmark_set = set(landmark_paths)

    # Pre-landmark active-incarnation state (keyed strictly by live incarnation at T0)
    active_pre_birth_ts: dict[str, int] = {}
    active_pre_commits: dict[str, int] = {}
    active_pre_fixes: dict[str, int] = {}
    pre_incarnation_count: dict[str, int] = {p: 0 for p in landmark_set}

    # Legacy path-level cumulative pre-landmark predictors (retained for sensitivity reporting)
    path_first_created_ts: dict[str, int] = {}
    path_pre_commits: dict[str, int] = {p: 0 for p in landmark_set}
    path_pre_fixes: dict[str, int] = {p: 0 for p in landmark_set}

    # Active landmark incarnation state after T0 (keyed with (dt_days, commit_seq_idx) for tie-breaking)
    retired_at_days: dict[str, float] = {}
    retired_at_ts: dict[str, int] = {}
    retired_at_seq: dict[str, int] = {}
    reborn_links: dict[str, list[dict[str, Any]]] = {}
    post_first_any: dict[str, float] = {}
    post_first_fix_by_def: dict[str, dict[str, float]] = {d: {} for d in fix_def_names}
    post_first_fix_seq_by_def: dict[str, dict[str, int]] = {d: {} for d in fix_def_names}
    post_fix_counts_by_def: dict[str, dict[str, int]] = {
        d: {p: 0 for p in landmark_set} for d in fix_def_names
    }
    post_retirement_reborn_fixes_excluded: dict[str, int] = {d: 0 for d in fix_def_names}
    post_retirement_reborn_mods_excluded = 0
    same_timestamp_fix_retire_ties = 0

    ordered_commits = sorted(enumerate(commits), key=lambda pair: (int(pair[1]["ts"]), pair[0]))

    for seq_idx, c in ordered_commits:
        cur_ts = int(c["ts"])
        subj = str(c.get("subj", ""))
        ops = list(c.get("ops", ()))
        n_mathlib_touched = sum(
            1 for _, p in ops if p.startswith("Mathlib/") and p.endswith(".lean")
        )
        flags = classify_fix_commit(subj, n_mathlib_touched)
        is_fix_all = bool(flags["all_fix_commits"])

        for status, path in ops:
            if not path.startswith("Mathlib/") or not path.endswith(".lean"):
                continue
            if cur_ts <= actual_T0_ts:
                if path not in path_first_created_ts:
                    path_first_created_ts[path] = cur_ts
                if path in landmark_set:
                    path_pre_commits[path] += 1
                    if is_fix_all:
                        path_pre_fixes[path] += 1
                    if status.startswith("D") or status.startswith("R"):
                        # Close pre-landmark incarnation so a later rebirth starts clean
                        active_pre_birth_ts.pop(path, None)
                        active_pre_commits.pop(path, None)
                        active_pre_fixes.pop(path, None)
                    elif status.startswith("A") or path not in active_pre_birth_ts:
                        active_pre_birth_ts[path] = cur_ts
                        active_pre_commits[path] = 1
                        active_pre_fixes[path] = int(is_fix_all)
                        pre_incarnation_count[path] += 1
                    else:
                        active_pre_commits[path] += 1
                        if is_fix_all:
                            active_pre_fixes[path] += 1
                continue

            if path not in landmark_set:
                continue
            dt_days = (cur_ts - actual_T0_ts) / 86400.0
            if dt_days > horizon_days:
                continue

            # If original landmark incarnation is already closed (retired), record rebirth/post-retire
            # activity separately and DO NOT credit it to the closed original landmark incarnation!
            if path in retired_at_days:
                if status.startswith("A"):
                    reborn_links.setdefault(path, []).append(
                        {
                            "event": "reborn_add",
                            "ts": cur_ts,
                            "dt_days": float(dt_days),
                            "retired_at_ts": int(retired_at_ts[path]),
                            "retired_at_days": float(retired_at_days[path]),
                            "commit": str(c.get("commit", ""))[:12],
                        }
                    )
                else:
                    post_retirement_reborn_mods_excluded += 1
                    for dname in fix_def_names:
                        if flags.get(dname, False):
                            post_retirement_reborn_fixes_excluded[dname] += 1
                    reborn_links.setdefault(path, []).append(
                        {
                            "event": f"post_retire_{status}",
                            "ts": cur_ts,
                            "dt_days": float(dt_days),
                            "is_fix_all": is_fix_all,
                            "commit": str(c.get("commit", ""))[:12],
                        }
                    )
                continue

            # Original landmark incarnation is still active
            if path not in post_first_any:
                post_first_any[path] = float(dt_days)
            if status.startswith("D") or status.startswith("R"):
                retired_at_days[path] = float(dt_days)
                retired_at_ts[path] = cur_ts
                retired_at_seq[path] = seq_idx
                # Retirement closes the original landmark incarnation immediately (competing event)
                continue
            for dname in fix_def_names:
                if flags.get(dname, False):
                    post_fix_counts_by_def[dname][path] += 1
                    if path not in post_first_fix_by_def[dname]:
                        post_first_fix_by_def[dname][path] = float(dt_days)
                        post_first_fix_seq_by_def[dname][path] = seq_idx

    per_file: dict[str, dict[str, Any]] = {}
    competing_counts: dict[str, int] = {
        "fix_before_retire": 0,
        "retire_before_fix": 0,
        "same_commit_fix_and_retire": 0,
        "censored": 0,
    }
    pre_reborn_paths_count = 0
    for rel in landmark_paths:
        got_retire = int(rel in retired_at_days)
        t_retire = float(retired_at_days.get(rel, horizon_days))
        seq_retire = retired_at_seq.get(rel, 10**12)
        got_fix = int(rel in post_first_fix_by_def["all_fix_commits"])
        t_fix = float(post_first_fix_by_def["all_fix_commits"].get(rel, horizon_days))
        seq_fix = post_first_fix_seq_by_def["all_fix_commits"].get(rel, 10**12)

        if got_fix and got_retire and abs(t_fix - t_retire) <= 1e-12:
            same_timestamp_fix_retire_ties += 1

        if got_fix and (not got_retire or (t_fix, seq_fix) < (t_retire, seq_retire)):
            comp_ev = "fix_before_retire"
            t_comp = t_fix
        elif got_fix and got_retire and (t_fix, seq_fix) == (t_retire, seq_retire):
            comp_ev = "same_commit_fix_and_retire"
            t_comp = t_retire
        elif got_retire:
            comp_ev = "retire_before_fix"
            t_comp = t_retire
        else:
            comp_ev = "censored"
            t_comp = float(horizon_days)
        competing_counts[comp_ev] += 1

        inc_birth_ts = int(active_pre_birth_ts.get(rel, path_first_created_ts.get(rel, actual_T0_ts)))
        inc_pre_commits = int(active_pre_commits.get(rel, 0))
        inc_pre_fixes = int(active_pre_fixes.get(rel, 0))
        if pre_incarnation_count[rel] > 1:
            pre_reborn_paths_count += 1

        rec: dict[str, Any] = {
            "rel": rel,
            # Incarnation-keyed pre-landmark predictors (zero cross-rebirth contamination)
            "created_ts": inc_birth_ts,
            "pre_commits": inc_pre_commits,
            "pre_fixes": inc_pre_fixes,
            "pre_landmark_incarnation_count": int(pre_incarnation_count[rel]),
            # Legacy path-cumulative pre-landmark predictors (retained for sensitivity reporting)
            "path_first_created_ts": int(path_first_created_ts.get(rel, actual_T0_ts)),
            "path_pre_commits": int(path_pre_commits[rel]),
            "path_pre_fixes": int(path_pre_fixes[rel]),
            "got_fix": got_fix,
            "t_fix_days": t_fix,
            "fix_count_post": int(post_fix_counts_by_def["all_fix_commits"][rel]),
            "got_retire": got_retire,
            "t_retire_days": t_retire,
            "active_time_at_risk_days": float(min(t_retire, horizon_days)),
            "got_any": int(rel in post_first_any),
            "t_any_days": float(post_first_any.get(rel, horizon_days)),
            "competing_event": comp_ev,
            "t_competing_days": float(t_comp),
            "reborn_event_count": len(reborn_links.get(rel, ())),
        }
        for dname in fix_def_names:
            rec[f"got_fix_{dname}"] = int(rel in post_first_fix_by_def[dname])
            rec[f"t_fix_days_{dname}"] = float(post_first_fix_by_def[dname].get(rel, horizon_days))
            rec[f"fix_count_post_{dname}"] = int(post_fix_counts_by_def[dname][rel])
        per_file[rel] = rec

    return {
        "per_file": per_file,
        "competing_risk_counts_all_fix": competing_counts,
        "tie_breaking_rule": "ascending_(unix_timestamp, commit_stream_seq_idx)",
        "same_timestamp_fix_retire_ties": int(same_timestamp_fix_retire_ties),
        "pre_landmark_reborn_paths_count": int(pre_reborn_paths_count),
        "reborn_paths_count": int(sum(1 for evs in reborn_links.values() if any(e["event"] == "reborn_add" for e in evs))),
        "post_retirement_reborn_mods_excluded": int(post_retirement_reborn_mods_excluded),
        "post_retirement_reborn_fixes_excluded_by_def": post_retirement_reborn_fixes_excluded,
        "reborn_links": reborn_links,
    }


def verify_landmark_incarnation_competing_risk_counterexample() -> dict[str, Any]:
    """Self-contained deterministic test of the P05 R14 synthetic delete-readd-fix counterexample:
    landmark path retires on day 1, reappears on day 2, and receives a substantive fix on day 3.
    The closed original landmark incarnation must NOT be credited with the day-3 fix.
    """
    t0 = 1_700_000_000
    day = 86400
    path = "Mathlib/Algebra/SyntheticLandmark.lean"
    commits = [
        {"ts": t0 - 10 * day, "commit": "0000birth000", "subj": "feat: add synthetic landmark", "ops": [("A", path)]},
        {"ts": t0 + 1 * day, "commit": "1111retire11", "subj": "chore: delete synthetic landmark", "ops": [("D", path)]},
        {"ts": t0 + 2 * day, "commit": "2222readd222", "subj": "feat: re-add new module at path", "ops": [("A", path)]},
        {"ts": t0 + 3 * day, "commit": "3333fix33333", "subj": "fix: repair bug in newly added module", "ops": [("M", path)]},
    ]
    res = track_landmark_incarnations_competing_risk(commits, [path], t0, horizon_days=30.0)
    row = res["per_file"][path]
    passed = (
        row["got_retire"] == 1
        and abs(row["t_retire_days"] - 1.0) < 1e-9
        and row["got_fix"] == 0
        and row["fix_count_post"] == 0
        and row["competing_event"] == "retire_before_fix"
        and abs(row["t_competing_days"] - 1.0) < 1e-9
        and res["reborn_paths_count"] == 1
        and res["post_retirement_reborn_fixes_excluded_by_def"]["all_fix_commits"] == 1
        and res["post_retirement_reborn_fixes_excluded_by_def"]["non_cosmetic_and_le_20_files"] == 1
    )
    return {
        "counterexample_passed": bool(passed),
        "original_incarnation_row": row,
        "reborn_paths_count": res["reborn_paths_count"],
        "post_retirement_reborn_fixes_excluded_by_def": res["post_retirement_reborn_fixes_excluded_by_def"],
        "reborn_links": res["reborn_links"][path],
    }
