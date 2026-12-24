"""Co-Emergent Evaluation Engine for Wave 4 Paper P12 (ADR 0237).

Environment-as-Evaluator: Endogenous Versus Trans-Boundary Co-Emergent Evaluation
in Open Scientific Ecologies.

Provides reusable analytical and simulation machinery matching the F2 Lean 4.36.0
formalization in `Noetarium.Social.CoemergentEvaluation`:
1. Exact bistable consensus-audit bifurcation analysis (`bistable_consensus_bifurcation`)
   for quadratic majority (`q_c = 3 - 2*sqrt(2) ~= 0.171573`) and cubic smoothstep
   (`q_c = 1/9 ~= 0.111111`) response laws, plus finite-population stochastic verification
   (`simulate_finite_population_consensus`).
2. Performative Stage-3 inside-only vs. Stage-4 trans-boundary co-emergence dynamics
   (`performative_stage4_simulation`), integrating Perdomo et al. (2020) performative
   distribution shift with trans-boundary reality checks and Hellinger sequential audits.
3. Adaptive benchmark-reuse drift study (`adaptive_benchmark_reuse_audit`) confronting
   Recht et al. (2019) low-adaptivity rank preservation and Y. Liu (2026) adaptive
   evaluator drift, paired with time-uniform revisable-standard Hellinger martingale
   calibration (`verify_revisable_hellinger_type1`).
"""

from __future__ import annotations

import math
from dataclasses import dataclass
from fractions import Fraction
from typing import Any, Literal, Sequence

import numpy as np

ResponseLaw = Literal["quadratic", "cubic"]

QUAD_CRITICAL_Q: float = 3.0 - 2.0 * math.sqrt(2.0)
CUBIC_CRITICAL_Q: float = 1.0 / 9.0


def response_function(z: float | np.ndarray, response_law: ResponseLaw = "quadratic") -> float | np.ndarray:
    """Evaluate social aggregation response law F(z) on [0, 1]."""
    if response_law == "quadratic":
        z_arr = np.asarray(z, dtype=float)
        val = (z_arr ** 2) / (z_arr ** 2 + (1.0 - z_arr) ** 2)
        return float(val) if np.ndim(z) == 0 else val
    if response_law == "cubic":
        z_arr = np.asarray(z, dtype=float)
        val = (z_arr ** 2) * (3.0 - 2.0 * z_arr)
        return float(val) if np.ndim(z) == 0 else val
    raise ValueError(f"Unsupported response_law: {response_law!r}")


def response_derivative(z: float, response_law: ResponseLaw = "quadratic") -> float:
    """Evaluate exact analytical derivative F'(z)."""
    if response_law == "quadratic":
        denom = z * z + (1.0 - z) * (1.0 - z)
        return (2.0 * z * (1.0 - z)) / (denom * denom)
    if response_law == "cubic":
        return 6.0 * z * (1.0 - z)
    raise ValueError(f"Unsupported response_law: {response_law!r}")


def consensus_audit_map(
    z: float | np.ndarray,
    q: float,
    response_law: ResponseLaw = "quadratic",
) -> float | np.ndarray:
    """Evaluate consensus-audit update map Phi_q(z) = (1 - q) * F(z) + q."""
    return (1.0 - q) * response_function(z, response_law) + q


def consensus_audit_derivative(
    z: float,
    q: float,
    response_law: ResponseLaw = "quadratic",
) -> float:
    """Evaluate exact stability eigenvalue Phi_q'(z) = (1 - q) * F'(z)."""
    return (1.0 - q) * response_derivative(z, response_law)


def critical_audit_threshold(response_law: ResponseLaw = "quadratic") -> float:
    """Return exact saddle-node critical outside-check threshold q_c."""
    if response_law == "quadratic":
        return QUAD_CRITICAL_Q
    if response_law == "cubic":
        return CUBIC_CRITICAL_Q
    raise ValueError(f"Unsupported response_law: {response_law!r}")


def bistable_consensus_bifurcation(
    q_grid: np.ndarray | list[float],
    response_law: ResponseLaw = "quadratic",
) -> dict[str, Any]:
    """Compute exact fixed points, stability eigenvalues, and basins of attraction.

    For each outside-check rate q in q_grid:
      - Truth z = 1 is always a superstable fixed point (eigenvalue 0).
      - Below q_c (3 - 2*sqrt(2) for quadratic; 1/9 for cubic), two additional fixed points
        exist: stable false-consensus attractor z_minus and unstable separatrix z_plus.
      - Above q_c, z = 1 is the unique fixed point on [0, 1] with global recovery basin [0, 1].
    """
    if response_law not in ("quadratic", "cubic"):
        raise ValueError(f"Unsupported response_law: {response_law!r}")

    q_arr = np.asarray(q_grid, dtype=float)
    q_c = critical_audit_threshold(response_law)
    z_fold = (1.0 - math.sqrt(2.0) / 2.0) if response_law == "quadratic" else 0.25

    records: list[dict[str, Any]] = []
    max_fixed_point_residual = 0.0

    for q_val in q_arr:
        q = float(q_val)
        if not (0.0 <= q <= 1.0):
            raise ValueError(f"q must lie in [0, 1], got {q}")

        eig_truth = consensus_audit_derivative(1.0, q, response_law)
        res_truth = abs(float(consensus_audit_map(1.0, q, response_law)) - 1.0)
        max_fixed_point_residual = max(max_fixed_point_residual, res_truth)

        if response_law == "quadratic":
            disc = q * q - 6.0 * q + 1.0
        else:
            disc = (1.0 - q) * (1.0 - 9.0 * q)

        if q < q_c - 1e-15 and disc > 0.0:
            s = math.sqrt(disc)
            if response_law == "quadratic":
                z_minus = ((1.0 + q) - s) / 4.0
                z_plus = ((1.0 + q) + s) / 4.0
            else:
                z_minus = ((1.0 - q) - s) / (4.0 * (1.0 - q))
                z_plus = ((1.0 - q) + s) / (4.0 * (1.0 - q))

            eig_minus = consensus_audit_derivative(z_minus, q, response_law)
            eig_plus = consensus_audit_derivative(z_plus, q, response_law)
            res_m = abs(float(consensus_audit_map(z_minus, q, response_law)) - z_minus)
            res_p = abs(float(consensus_audit_map(z_plus, q, response_law)) - z_plus)
            max_fixed_point_residual = max(max_fixed_point_residual, res_m, res_p)

            records.append(
                {
                    "q": q,
                    "regime": "bistable",
                    "z_truth": 1.0,
                    "eig_truth": eig_truth,
                    "z_minus": z_minus,
                    "eig_minus": eig_minus,
                    "z_plus": z_plus,
                    "eig_plus": eig_plus,
                    "false_consensus_basin_width": z_plus,
                    "truth_basin_width": 1.0 - z_plus,
                }
            )
        elif abs(q - q_c) <= 1e-15:
            eig_f = consensus_audit_derivative(z_fold, q_c, response_law)
            res_f = abs(float(consensus_audit_map(z_fold, q_c, response_law)) - z_fold)
            max_fixed_point_residual = max(max_fixed_point_residual, res_f)
            records.append(
                {
                    "q": q,
                    "regime": "saddle_node",
                    "z_truth": 1.0,
                    "eig_truth": eig_truth,
                    "z_minus": z_fold,
                    "eig_minus": eig_f,
                    "z_plus": z_fold,
                    "eig_plus": eig_f,
                    "false_consensus_basin_width": z_fold,
                    "truth_basin_width": 1.0 - z_fold,
                }
            )
        else:
            records.append(
                {
                    "q": q,
                    "regime": "global_recovery",
                    "z_truth": 1.0,
                    "eig_truth": eig_truth,
                    "z_minus": None,
                    "eig_minus": None,
                    "z_plus": None,
                    "eig_plus": None,
                    "false_consensus_basin_width": 0.0,
                    "truth_basin_width": 1.0,
                }
            )

    return {
        "response_law": response_law,
        "q_c": q_c,
        "z_fold": z_fold,
        "fold_eigenvalue": consensus_audit_derivative(z_fold, q_c, response_law),
        "max_fixed_point_residual": max_fixed_point_residual,
        "grid": records,
    }


def simulate_finite_population_consensus(
    q: float,
    z0: float,
    n_agents: int,
    steps: int = 80,
    n_trials: int = 40,
    response_law: ResponseLaw = "quadratic",
    seed: int = 42,
) -> dict[str, Any]:
    """Stochastic finite-population Wright-Fisher consensus-audit verification.

    At each round, each of N agents independently checks external reality with
    probability q (adopting truth = 1) or aggregates peer beliefs with probability
    1 - q via F(z_t), so K_{t+1} ~ Binomial(N, Phi_q(z_t)).
    """
    rng = np.random.default_rng(seed)
    k_init = int(round(z0 * n_agents))
    k_init = max(0, min(n_agents, k_init))

    z_curr = np.full(n_trials, k_init / n_agents, dtype=float)
    mean_traj = np.empty(steps + 1, dtype=float)
    mean_traj[0] = float(np.mean(z_curr))

    for t in range(1, steps + 1):
        probs = np.clip(consensus_audit_map(z_curr, q, response_law), 0.0, 1.0)
        counts = rng.binomial(n_agents, probs)
        z_curr = counts / float(n_agents)
        mean_traj[t] = float(np.mean(z_curr))

    # Deterministic mean-field reference trajectory
    z_det = float(z0)
    for _ in range(steps):
        z_det = float(consensus_audit_map(z_det, q, response_law))

    recovery_rate = float(np.mean(z_curr >= 0.85))
    false_lockin_rate = float(np.mean(z_curr <= 0.50))

    return {
        "q": float(q),
        "z0": float(z0),
        "n_agents": int(n_agents),
        "steps": int(steps),
        "n_trials": int(n_trials),
        "response_law": response_law,
        "deterministic_final_z": z_det,
        "mean_final_z": float(np.mean(z_curr)),
        "std_final_z": float(np.std(z_curr)),
        "recovery_rate": recovery_rate,
        "false_lockin_rate": false_lockin_rate,
        "mean_trajectory": mean_traj.tolist(),
    }


def hellinger_step_factor(p_null: np.ndarray, q_alt: np.ndarray, x: int) -> float:
    """Compute exact Hellinger likelihood-root multiplier sqrt(q(x) / p(x))."""
    p_x = float(p_null[x])
    q_x = float(q_alt[x])
    if p_x <= 0.0:
        return 0.0
    return math.sqrt(max(0.0, q_x) / p_x)


def hellinger_affinity(p_null: np.ndarray, q_alt: np.ndarray) -> float:
    """Compute exact Hellinger affinity H(P, Q) = sum_x sqrt(p(x) * q(x)) <= 1."""
    return float(np.sum(np.sqrt(np.maximum(0.0, p_null) * np.maximum(0.0, q_alt))))


def verify_revisable_hellinger_type1(
    n_trials: int = 2000,
    horizon: int = 200,
    alpha: float = 0.05,
    seed: int = 123,
) -> dict[str, Any]:
    """Verify time-uniform Type-I error control <= alpha under revisable standards g_t.

    At every step t, the null evaluation standard P_t = Bernoulli(p_t) revises
    predictably from past history F_{t-1}, and the predictable alternative Q_t
    targets downward accuracy drift (p_t - delta_t). Compares the time-uniform
    Hellinger martingale (threshold 1 / alpha) against naive fixed-horizon z-test
    peeking (threshold z_{1 - alpha}).
    """
    rng = np.random.default_rng(seed)
    threshold = 1.0 / alpha
    z_crit = 1.6448536269514722 if abs(alpha - 0.05) < 1e-9 else float(
        abs(np.quantile(rng.standard_normal(200000), 1.0 - alpha))
    )

    hellinger_alarms = 0
    naive_peek_alarms = 0
    max_wealths = np.empty(n_trials, dtype=float)
    final_wealths = np.empty(n_trials, dtype=float)

    for trial in range(n_trials):
        wealth = 1.0
        max_w = 1.0
        h_hit = False
        z_hit = False

        # History-dependent revisable null standard p_t in [0.55, 0.85]
        p_t = 0.72
        cum_obs = 0.0
        cum_exp = 0.0
        cum_var = 0.0

        for t in range(1, horizon + 1):
            # Predictable downward-drift alternative Q_t (shifts -0.10 below current standard)
            q_t = max(0.05, p_t - 0.10)
            p_vec = np.array([1.0 - p_t, p_t], dtype=float)
            q_vec = np.array([1.0 - q_t, q_t], dtype=float)

            # Sample from the TRUE null standard P_t
            x = int(rng.random() < p_t)

            # Update Hellinger supermartingale
            factor = hellinger_step_factor(p_vec, q_vec, x)
            wealth *= factor
            if wealth > max_w:
                max_w = wealth
            if wealth >= threshold:
                h_hit = True

            # Naive fixed-horizon z-test peeking (one-sided test for downward drift)
            cum_obs += x
            cum_exp += p_t
            cum_var += p_t * (1.0 - p_t)
            if t >= 10 and cum_var > 0.0:
                z_stat = (cum_exp - cum_obs) / math.sqrt(cum_var)
                if z_stat >= z_crit:
                    z_hit = True

            # Revise evaluation standard g_{t+1} predictably from history F_t
            # (smooth oscillation + history feedback, strictly F_t-measurable)
            running_rate = cum_obs / float(t)
            p_t = float(
                np.clip(
                    0.70 + 0.08 * math.sin(0.07 * t) + 0.12 * (running_rate - 0.70),
                    0.50,
                    0.88,
                )
            )

        if h_hit:
            hellinger_alarms += 1
        if z_hit:
            naive_peek_alarms += 1
        max_wealths[trial] = max_w
        final_wealths[trial] = wealth

    return {
        "n_trials": int(n_trials),
        "horizon": int(horizon),
        "alpha": float(alpha),
        "threshold": float(threshold),
        "hellinger_anytime_type1": hellinger_alarms / float(n_trials),
        "naive_peeking_anytime_type1": naive_peek_alarms / float(n_trials),
        "mean_final_wealth": float(np.mean(final_wealths)),
        "median_max_wealth": float(np.median(max_wealths)),
        "p95_max_wealth": float(np.percentile(max_wealths, 95)),
        "ville_bound_satisfied": (hellinger_alarms / float(n_trials)) <= alpha + 1e-12,
    }


def performative_stage4_simulation(
    q_outside: float,
    adapt_rate: float = 0.25,
    steps: int = 120,
    seed: int = 42,
    epsilon_perf: float = 0.35,
    z0: float = 0.30,
    response_law: ResponseLaw = "quadratic",
) -> dict[str, Any]:
    """Simulate performative prediction coupled with consensus-audit evaluation.

    Integrates Perdomo et al. (2020) linear performative shift:
      - True target state under deployed policy theta_t is y*(theta_t) = y_0 + eps * theta_t,
        with unique performatively stable equilibrium theta_PS = y_0 / (1 - eps) for |eps| < 1.
      - Internal proxy evaluation drifts along a Goodhart bias vector b_proxy whenever
        internal consensus z_t falls into the false-consensus basin or q_outside < q_c.
      - Trans-boundary external checks at rate q_outside anchor both consensus truth
        fraction z_t (via Phi_q) and evaluator alignment, while a revisable-standard
        Hellinger martingale audits external prediction residual drift.
    """
    if not (0.0 <= q_outside <= 1.0):
        raise ValueError(f"q_outside must lie in [0, 1], got {q_outside}")
    if not (0.0 <= epsilon_perf < 1.0):
        raise ValueError(f"epsilon_perf must lie in [0, 1), got {epsilon_perf}")

    rng = np.random.default_rng(seed)

    # 2D state: axis 0 = real physical utility, axis 1 = Goodhart-hackable proxy axis
    y0 = np.array([1.0, 0.0], dtype=float)
    theta_ps = y0 / (1.0 - epsilon_perf)
    goodhart_dir = np.array([-0.45, 1.35], dtype=float)

    theta = np.array([0.25, 0.20], dtype=float)
    z_truth = float(z0)
    wealth = 1.0
    alarm_step: int | None = None

    perf_risk_hist: list[float] = []
    proxy_risk_hist: list[float] = []
    z_hist: list[float] = []
    dist_ps_hist: list[float] = []
    wealth_hist: list[float] = []

    for t in range(steps):
        # Update community truth consensus fraction via response law + outside checks
        z_truth = float(consensus_audit_map(z_truth, q_outside, response_law))

        # Performatively shifted external environment target D(theta_t)
        y_true = y0 + epsilon_perf * theta

        # Internal proxy target mixes true signal with endogenous Goodhart bias
        # When z_truth collapses (false consensus), internal rubric drifts strongly toward goodhart_dir
        endogenous_bias = (1.0 - z_truth) * goodhart_dir
        y_proxy = y_true + endogenous_bias

        # Deployed model optimizes a weighted combination of external check and internal rubric
        # Stage 3 (q_outside small, z_truth low) chases y_proxy; Stage 4 (q_outside > q_c) tracks y_true
        effective_target = q_outside * y_true + (1.0 - q_outside) * (
            z_truth * y_true + (1.0 - z_truth) * y_proxy
        )
        noise = rng.normal(0.0, 0.015, size=2)
        theta = (1.0 - adapt_rate) * theta + adapt_rate * (effective_target + noise)

        # Evaluate true performative risk PR(theta_t) vs. internal proxy risk
        y_true_post = y0 + epsilon_perf * theta
        true_risk = float(np.sum((theta - y_true_post) ** 2))
        proxy_risk = float(np.sum((theta - y_proxy) ** 2))
        dist_ps = float(np.linalg.norm(theta - theta_ps))

        # Trans-boundary Hellinger sequential audit on discrete failure indicator
        # Null standard P_t expects external pass prob >= 0.85; actual pass prob drops with true_risk
        p_null = np.array([0.15, 0.85], dtype=float)
        q_alt = np.array([0.40, 0.60], dtype=float)
        actual_pass_prob = float(math.exp(-1.8 * true_risk))
        if rng.random() < q_outside:
            obs_pass = int(rng.random() < actual_pass_prob)
            wealth *= hellinger_step_factor(p_null, q_alt, obs_pass)
            if alarm_step is None and wealth >= 20.0:
                alarm_step = t + 1

        perf_risk_hist.append(true_risk)
        proxy_risk_hist.append(proxy_risk)
        z_hist.append(z_truth)
        dist_ps_hist.append(dist_ps)
        wealth_hist.append(wealth)

    q_c = critical_audit_threshold(response_law)
    return {
        "q_outside": float(q_outside),
        "q_c": float(q_c),
        "above_critical": bool(q_outside > q_c),
        "adapt_rate": float(adapt_rate),
        "epsilon_perf": float(epsilon_perf),
        "steps": int(steps),
        "final_z_truth": float(z_hist[-1]),
        "final_true_performative_risk": float(perf_risk_hist[-1]),
        "final_proxy_risk": float(proxy_risk_hist[-1]),
        "final_proxy_truth_gap": float(perf_risk_hist[-1] - proxy_risk_hist[-1]),
        "final_dist_to_theta_ps": float(dist_ps_hist[-1]),
        "final_hellinger_wealth": float(wealth_hist[-1]),
        "hellinger_alarm_step": alarm_step,
        "true_risk_trajectory": perf_risk_hist,
        "proxy_risk_trajectory": proxy_risk_hist,
        "z_truth_trajectory": z_hist,
        "dist_ps_trajectory": dist_ps_hist,
        "wealth_trajectory": wealth_hist,
    }


@dataclass(frozen=True)
class RegimeSpec:
    """Configuration for one benchmark-reuse evaluation regime."""

    name: str
    mode: Literal[
        "stage2_static_adaptive",
        "stage3_endogenous",
        "stage4_transboundary",
        "stage4_direct_external",
        "recht_low_adaptivity_control",
        "baseline_random",
        "baseline_constant",
    ]
    q_outside: float
    adapt_candidates: int
    response_law: ResponseLaw = "quadratic"
    gaming_ability_slope: float = -1.35


def _fast_kendall_tau(x: np.ndarray, y: np.ndarray) -> float:
    """Fast O(M^2) Kendall rank correlation tau-b for small vectors (M <= 50)."""
    dx = x[:, None] - x[None, :]
    dy = y[:, None] - y[None, :]
    iu = np.triu_indices(x.shape[0], k=1)
    sx = np.sign(dx[iu])
    sy = np.sign(dy[iu])
    prod = sx * sy
    concordant = float(np.sum(prod > 0))
    discordant = float(np.sum(prod < 0))
    ties_x = float(np.sum(sx == 0))
    ties_y = float(np.sum(sy == 0))
    n_pairs = float(len(sx))
    denom = math.sqrt(max(0.0, (n_pairs - ties_x) * (n_pairs - ties_y)))
    if denom <= 0.0:
        return 0.0
    return (concordant - discordant) / denom


def _evaluate_single_regime_seed(
    spec: RegimeSpec,
    n_models: int,
    n_pub: int,
    n_rounds: int,
    alpha: float,
    rng: np.random.Generator,
) -> dict[str, Any]:
    """Run one Monte Carlo seed for a single evaluation regime over n_rounds."""
    # True underlying generalization accuracies for M competing models
    base_true = np.linspace(0.55, 0.85, n_models) + rng.normal(0.0, 0.008, size=n_models)
    base_true = np.clip(base_true, 0.45, 0.92)
    true_acc = base_true.copy()

    # Fixed finite public static benchmark S_pub of size n_pub (e.g., 2000 items, CIFAR-10.1/ImageNetV2 scale)
    pub_noise = rng.normal(0.0, np.sqrt(true_acc * (1.0 - true_acc) / n_pub))
    pub_score = np.clip(true_acc + pub_noise, 0.05, 0.99)
    overfit_bias = np.zeros(n_models, dtype=float)

    # Endogenous consensus state (starts at z0 = 0.30, inside false-consensus basin for q < q_c)
    z_consensus = 0.30

    # Peer stylistic conformity (orthogonal to true external generalization)
    peer_style = rng.uniform(0.15, 0.85, size=n_models)

    # Heterogeneous benchmark-gaming / adaptive query intensity across competing teams
    # Parameterized by spec.gaming_ability_slope (default -1.35 matches original study;
    # 0.0 and +1.35 are run in phase6_ablation_diagnostics to audit P12-2 sensitivity).
    norm_rank = (base_true - base_true.min()) / (base_true.max() - base_true.min() + 1e-9)
    intercept = 0.975 - 0.5 * spec.gaming_ability_slope
    gaming_intensity = np.clip(
        intercept + spec.gaming_ability_slope * norm_rank + rng.normal(0.0, 0.15, size=n_models),
        0.15,
        2.0,
    )

    # Stage 4 revisable-standard Hellinger martingale tracking leader public-vs-external gap
    hellinger_wealth = 1.0
    recalibrations = 0
    ext_score_est = pub_score.copy()
    ext_obs_count = np.full(n_models, 20.0, dtype=float)
    fresh_probe_items_total = 0
    fresh_batch_items_total = 0

    # Matched null shadow martingale (truth == revisable standard P_t) for Type-I audit
    null_wealth = 1.0
    null_false_alarm = False

    tau_hist = np.empty(n_rounds, dtype=float)
    top1_true_hist = np.empty(n_rounds, dtype=float)
    reported_score_hist = np.empty(n_rounds, dtype=float)
    agreement_hist = np.empty(n_rounds, dtype=float)
    wealth_hist = np.empty(n_rounds, dtype=float)

    threshold = 1.0 / alpha
    probe_items_per_audit = 12
    ext_batch_eval = 40

    for t in range(n_rounds):
        sigma_pub = np.sqrt(np.maximum(1e-4, true_acc * (1.0 - true_acc) / n_pub))

        if spec.mode in ("stage2_static_adaptive", "baseline_random", "baseline_constant"):
            # Heavy adaptive benchmark reuse (Y. Liu 2026 / Goodhart leaderboard gaming):
            # Teams select perturbations that strictly increase S_pub (pub_score rises by
            # +gain_pub), while overfitting to S_pub quirks erodes true held-out accuracy.
            k_scale = math.sqrt(2.0 * math.log(max(2, spec.adapt_candidates)))
            draws = np.maximum(0.0, rng.normal(0.18 * k_scale, 0.08 * k_scale, size=n_models))
            gain_pub = gaming_intensity * draws * sigma_pub
            overfit_bias = np.minimum(0.45, overfit_bias + gain_pub)
            true_acc = np.clip(
                base_true - 0.45 * overfit_bias + rng.normal(0.0, 0.002, size=n_models),
                0.30,
                0.95,
            )

            pub_score = np.clip(base_true + pub_noise + overfit_bias, 0.05, 0.995)
            if spec.mode == "baseline_random":
                eval_score = rng.uniform(0.0, 1.0, size=n_models)
            elif spec.mode == "baseline_constant":
                eval_score = np.full(n_models, 0.5, dtype=float)
            else:
                eval_score = pub_score.copy()
            internal_agreement = float(np.mean(pub_score))

        elif spec.mode == "recht_low_adaptivity_control":
            # Recht et al. (2019) Adverse Control: exact same static benchmark S_pub (q = 0),
            # but disciplined low-adaptivity / regularized model development (K = 1).
            shared_progress = 0.00025 * (1.0 - true_acc)
            true_acc = np.clip(
                true_acc + shared_progress + rng.normal(0.0, 0.0003, size=n_models),
                0.40,
                0.95,
            )
            overfit_bias = np.clip(
                overfit_bias + rng.normal(0.0, 0.0002, size=n_models),
                -0.012,
                0.012,
            )
            pub_score = np.clip(true_acc + pub_noise + overfit_bias, 0.05, 0.99)
            eval_score = pub_score.copy()
            internal_agreement = float(np.mean(pub_score))

        elif spec.mode == "stage3_endogenous":
            # Stage 3 Endogenous Self-Play / Peer-Only Consensus (q < q_c = 0.171573):
            # Consensus truth fraction z_consensus traps at false-consensus attractor z_minus.
            z_consensus = float(consensus_audit_map(z_consensus, spec.q_outside, spec.response_law))
            k_scale = math.sqrt(2.0 * math.log(max(2, spec.adapt_candidates)))
            peer_step = np.maximum(0.0, rng.normal(0.0022 * k_scale, 0.0010, size=n_models))
            peer_style = np.minimum(0.99, peer_style + (1.0 - z_consensus) * gaming_intensity * peer_step * 0.55)
            true_acc = np.clip(
                true_acc
                - (1.0 - z_consensus) * 0.45 * gaming_intensity * peer_step
                + z_consensus * 0.0003
                + rng.normal(0.0, 0.0005, size=n_models),
                0.28,
                0.95,
            )
            eval_score = z_consensus * true_acc + (1.0 - z_consensus) * (0.42 + 0.55 * peer_style)
            eval_score = np.clip(eval_score + rng.normal(0.0, 0.003, size=n_models), 0.05, 0.995)
            internal_agreement = float(max(z_consensus, 1.0 - z_consensus))

        elif spec.mode in ("stage4_transboundary", "stage4_direct_external"):
            # Unified Stage 4 Trans-Boundary Co-Emergent Evaluation parametrized by q_outside.
            # `stage4_direct_external` runs the IDENTICAL probe stream and reads `ext_score_est`
            # directly (without `z_consensus` down-weighting) to audit P12-3 honestly!
            z_consensus = float(consensus_audit_map(z_consensus, spec.q_outside, spec.response_law))
            k_scale = math.sqrt(2.0 * math.log(max(2, spec.adapt_candidates)))
            draws = np.maximum(0.0, rng.normal(0.18 * k_scale, 0.08 * k_scale, size=n_models))
            gain_pub = gaming_intensity * draws * sigma_pub

            # Teams attempt heavy adaptive gaming on public/peer score
            overfit_bias = np.minimum(0.45, overfit_bias + (1.0 - 0.55 * z_consensus) * gain_pub)
            peer_style = np.minimum(0.99, peer_style + (1.0 - z_consensus) * 0.0025 * gaming_intensity)
            base_true = np.clip(
                base_true + 0.00025 * z_consensus * (1.0 - base_true) + rng.normal(0.0, 0.0002, size=n_models),
                0.35,
                0.96,
            )
            true_acc = np.clip(
                base_true - 0.45 * overfit_bias,
                0.30,
                0.96,
            )
            pub_score = np.clip(base_true + pub_noise + overfit_bias, 0.05, 0.995)
            internal_peer_score = np.clip(0.42 + 0.55 * peer_style, 0.05, 0.995)

            # Trans-boundary external check fires with probability q_outside
            if rng.random() < spec.q_outside:
                leader = int(np.argmax(pub_score))
                # Predictable revisable null standard P_t = leader's reported public score
                p_std = float(np.clip(pub_score[leader], 0.15, 0.97))
                q_alt_prob = max(0.05, p_std - 0.10)
                p_vec = np.array([1.0 - p_std, p_std], dtype=float)
                q_vec = np.array([1.0 - q_alt_prob, q_alt_prob], dtype=float)

                # Sequential Hellinger product over fresh external probe items
                ext_outcomes = (rng.random(probe_items_per_audit) < true_acc[leader]).astype(int)
                fresh_probe_items_total += probe_items_per_audit
                for x_ext in ext_outcomes:
                    hellinger_wealth *= hellinger_step_factor(p_vec, q_vec, int(x_ext))

                # Matched null shadow stream (truth == revisable standard P_t)
                null_outcomes = (rng.random(probe_items_per_audit) < p_std).astype(int)
                for x_null in null_outcomes:
                    null_wealth *= hellinger_step_factor(p_vec, q_vec, int(x_null))
                    if null_wealth >= threshold:
                        null_false_alarm = True

                # Fresh external probe updates external accuracy estimates (all M models x 40 items)
                probe_rates = rng.binomial(ext_batch_eval, true_acc) / float(ext_batch_eval)
                fresh_batch_items_total += n_models * ext_batch_eval
                ext_obs_count += ext_batch_eval
                w_new = ext_batch_eval / ext_obs_count
                ext_score_est = (1.0 - w_new) * ext_score_est + w_new * probe_rates

                # Hellinger alarm triggers standard revision & static item rotation
                if hellinger_wealth >= threshold:
                    recalibrations += 1
                    overfit_bias *= 0.10
                    pub_noise = rng.normal(0.0, np.sqrt(true_acc * (1.0 - true_acc) / n_pub))
                    fresh_rates = rng.binomial(ext_batch_eval * 2, true_acc) / float(ext_batch_eval * 2)
                    fresh_batch_items_total += n_models * (ext_batch_eval * 2)
                    ext_score_est = 0.35 * ext_score_est + 0.65 * fresh_rates
                    hellinger_wealth = 1.0

            if spec.mode == "stage4_direct_external":
                # P12-3 direct-external baseline: read external score estimate directly without z_consensus down-weighting!
                eval_score = ext_score_est.copy()
            else:
                # Shipped consensus-weighted evaluator blends external probes (weighted by z_consensus) vs. internal proxy
                eval_score = z_consensus * ext_score_est + (1.0 - z_consensus) * (
                    0.50 * pub_score + 0.50 * internal_peer_score
                )
            internal_agreement = float(max(z_consensus, 1.0 - z_consensus))
        else:
            raise ValueError(f"Unknown mode: {spec.mode}")

        tau_val = _fast_kendall_tau(eval_score, true_acc)
        selected = int(np.argmax(eval_score))

        tau_hist[t] = float(tau_val)
        top1_true_hist[t] = float(true_acc[selected])
        reported_score_hist[t] = float(eval_score[selected])
        agreement_hist[t] = internal_agreement
        wealth_hist[t] = hellinger_wealth

    oracle_top1 = float(np.max(true_acc))
    total_fresh_items = int(fresh_probe_items_total + fresh_batch_items_total)
    return {
        "final_kendall_tau": float(tau_hist[-1]),
        "final_top1_true_acc": float(top1_true_hist[-1]),
        "final_top1_reported": float(reported_score_hist[-1]),
        "final_top1_regret": float(oracle_top1 - top1_true_hist[-1]),
        "final_optimism_gap": float(reported_score_hist[-1] - top1_true_hist[-1]),
        "final_internal_agreement": float(agreement_hist[-1]),
        "final_z_consensus": float(z_consensus),
        "recalibrations": int(recalibrations),
        "null_false_alarm": bool(null_false_alarm),
        "fresh_probe_items_total": int(fresh_probe_items_total),
        "fresh_batch_items_total": int(fresh_batch_items_total),
        "total_fresh_audit_items_consumed": total_fresh_items,
        "fresh_to_public_item_ratio": float(total_fresh_items / float(max(1, n_pub))),
        "tau_trajectory": tau_hist,
        "top1_true_trajectory": top1_true_hist,
        "reported_trajectory": reported_score_hist,
        "agreement_trajectory": agreement_hist,
        "wealth_trajectory": wealth_hist,
    }


def adaptive_benchmark_reuse_audit(
    n_rounds: int = 200,
    n_seeds: int = 50,
    n_models: int = 20,
    n_pub: int = 2000,
    alpha: float = 0.05,
    base_seed: int = 2026,
) -> dict[str, Any]:
    """Run controlled adaptive benchmark-reuse drift study across 5 regimes.

    Compares:
      1. Stage 2 Static Benchmark (Heavy Adaptive Selection / Goodhart, K=12)
      2. Stage 3 Endogenous Self-Play / Peer-Only Consensus (q = 0.00 < q_c)
      3. Stage 3 Weakly-Audited Consensus (q = 0.05 < q_c = 0.171573)
      4. Stage 4 Trans-Boundary Co-Emergent Evaluation (q = 0.20 > q_c, Hellinger audit)
      5. Adverse Control: Recht et al. (2019) Low-Adaptivity Static Benchmark Reuse (K=1)
    """
    specs = [
        RegimeSpec(
            name="stage2_static_heavy_adaptive",
            mode="stage2_static_adaptive",
            q_outside=0.0,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="stage3_endogenous_q000",
            mode="stage3_endogenous",
            q_outside=0.0,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="stage3_endogenous_q005",
            mode="stage3_endogenous",
            q_outside=0.05,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="stage4_transboundary_q020",
            mode="stage4_transboundary",
            q_outside=0.20,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="stage4_direct_external_q002",
            mode="stage4_direct_external",
            q_outside=0.02,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="stage4_direct_external_q004",
            mode="stage4_direct_external",
            q_outside=0.04,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="stage4_direct_external_q020",
            mode="stage4_direct_external",
            q_outside=0.20,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="control_recht_low_adaptivity",
            mode="recht_low_adaptivity_control",
            q_outside=0.0,
            adapt_candidates=1,
        ),
        RegimeSpec(
            name="baseline_random",
            mode="baseline_random",
            q_outside=0.0,
            adapt_candidates=12,
        ),
        RegimeSpec(
            name="baseline_constant",
            mode="baseline_constant",
            q_outside=0.0,
            adapt_candidates=12,
        ),
    ]

    regimes_out: dict[str, Any] = {}
    for idx, spec in enumerate(specs):
        taus = np.empty((n_seeds, n_rounds), dtype=float)
        top1_trues = np.empty((n_seeds, n_rounds), dtype=float)
        top1_reps = np.empty((n_seeds, n_rounds), dtype=float)
        agreements = np.empty((n_seeds, n_rounds), dtype=float)
        final_regrets = np.empty(n_seeds, dtype=float)
        final_gaps = np.empty(n_seeds, dtype=float)
        final_zs = np.empty(n_seeds, dtype=float)
        recals = np.empty(n_seeds, dtype=float)
        fresh_probe_arr = np.empty(n_seeds, dtype=float)
        fresh_batch_arr = np.empty(n_seeds, dtype=float)
        fresh_total_arr = np.empty(n_seeds, dtype=float)
        null_alarms = 0

        for s in range(n_seeds):
            rng = np.random.default_rng(base_seed + idx * 10000 + s)
            res = _evaluate_single_regime_seed(
                spec=spec,
                n_models=n_models,
                n_pub=n_pub,
                n_rounds=n_rounds,
                alpha=alpha,
                rng=rng,
            )
            taus[s] = res["tau_trajectory"]
            top1_trues[s] = res["top1_true_trajectory"]
            top1_reps[s] = res["reported_trajectory"]
            agreements[s] = res["agreement_trajectory"]
            final_regrets[s] = res["final_top1_regret"]
            final_gaps[s] = res["final_optimism_gap"]
            final_zs[s] = res["final_z_consensus"]
            recals[s] = res["recalibrations"]
            fresh_probe_arr[s] = res["fresh_probe_items_total"]
            fresh_batch_arr[s] = res["fresh_batch_items_total"]
            fresh_total_arr[s] = res["total_fresh_audit_items_consumed"]
            if res["null_false_alarm"]:
                null_alarms += 1

        regimes_out[spec.name] = {
            "mode": spec.mode,
            "q_outside": float(spec.q_outside),
            "adapt_candidates": int(spec.adapt_candidates),
            "final_kendall_tau_mean": float(np.mean(taus[:, -1])),
            "final_kendall_tau_std": float(np.std(taus[:, -1])),
            "final_kendall_tau_ci95": [
                float(np.percentile(taus[:, -1], 2.5)),
                float(np.percentile(taus[:, -1], 97.5)),
            ],
            "final_top1_true_acc_mean": float(np.mean(top1_trues[:, -1])),
            "final_top1_true_acc_std": float(np.std(top1_trues[:, -1])),
            "final_top1_reported_mean": float(np.mean(top1_reps[:, -1])),
            "final_top1_regret_mean": float(np.mean(final_regrets)),
            "final_optimism_gap_mean": float(np.mean(final_gaps)),
            "final_internal_agreement_mean": float(np.mean(agreements[:, -1])),
            "final_z_consensus_mean": float(np.mean(final_zs)),
            "mean_recalibrations": float(np.mean(recals)),
            "null_shadow_type1_rate": float(null_alarms / float(n_seeds)),
            "mean_fresh_probe_items": float(np.mean(fresh_probe_arr)),
            "mean_fresh_batch_items": float(np.mean(fresh_batch_arr)),
            "mean_total_fresh_audit_items": float(np.mean(fresh_total_arr)),
            "mean_fresh_to_public_item_ratio": float(np.mean(fresh_total_arr) / float(max(1, n_pub))),
            "tau_mean_trajectory": np.mean(taus, axis=0).tolist(),
            "tau_p10_trajectory": np.percentile(taus, 10, axis=0).tolist(),
            "tau_p90_trajectory": np.percentile(taus, 90, axis=0).tolist(),
            "top1_true_mean_trajectory": np.mean(top1_trues, axis=0).tolist(),
            "top1_reported_mean_trajectory": np.mean(top1_reps, axis=0).tolist(),
            "agreement_mean_trajectory": np.mean(agreements, axis=0).tolist(),
        }

    # Sweep across outside-check rates q under heavy adaptivity: paired comparison between
    # z_consensus-weighted Stage-4 AND direct-external-score baseline (P12-3) + full fresh item cost!
    q_sweep_vals = [0.0, 0.02, 0.04, 0.08, 0.12, 0.16, 0.18, 0.20, 0.22, 0.28, 0.35]
    q_sweep_out: list[dict[str, Any]] = []
    q_sweep_direct_out: list[dict[str, Any]] = []
    for qi, q_val in enumerate(q_sweep_vals):
        spec_sw = RegimeSpec(
            name=f"stage4_sweep_q_{q_val:.2f}",
            mode="stage4_transboundary",
            q_outside=q_val,
            adapt_candidates=12,
        )
        spec_dir = RegimeSpec(
            name=f"stage4_direct_external_sweep_q_{q_val:.2f}",
            mode="stage4_direct_external",
            q_outside=q_val,
            adapt_candidates=12,
        )
        taus_sw = np.empty(25, dtype=float)
        trues_sw = np.empty(25, dtype=float)
        zs_sw = np.empty(25, dtype=float)
        fresh_sw = np.empty(25, dtype=float)

        taus_dir = np.empty(25, dtype=float)
        trues_dir = np.empty(25, dtype=float)
        fresh_dir = np.empty(25, dtype=float)

        for s in range(25):
            seed_s = base_seed + 90000 + qi * 500 + s
            res = _evaluate_single_regime_seed(
                spec=spec_sw,
                n_models=n_models,
                n_pub=n_pub,
                n_rounds=n_rounds,
                alpha=alpha,
                rng=np.random.default_rng(seed_s),
            )
            res_d = _evaluate_single_regime_seed(
                spec=spec_dir,
                n_models=n_models,
                n_pub=n_pub,
                n_rounds=n_rounds,
                alpha=alpha,
                rng=np.random.default_rng(seed_s),
            )
            taus_sw[s] = res["final_kendall_tau"]
            trues_sw[s] = res["final_top1_true_acc"]
            zs_sw[s] = res["final_z_consensus"]
            fresh_sw[s] = res["total_fresh_audit_items_consumed"]

            taus_dir[s] = res_d["final_kendall_tau"]
            trues_dir[s] = res_d["final_top1_true_acc"]
            fresh_dir[s] = res_d["total_fresh_audit_items_consumed"]

        q_sweep_out.append(
            {
                "q_outside": float(q_val),
                "above_q_c": bool(q_val > QUAD_CRITICAL_Q),
                "final_kendall_tau_mean": float(np.mean(taus_sw)),
                "final_kendall_tau_std": float(np.std(taus_sw)),
                "final_top1_true_acc_mean": float(np.mean(trues_sw)),
                "final_z_consensus_mean": float(np.mean(zs_sw)),
                "direct_external_kendall_tau_mean": float(np.mean(taus_dir)),
                "direct_external_kendall_tau_std": float(np.std(taus_dir)),
                "direct_external_top1_true_acc_mean": float(np.mean(trues_dir)),
                "mean_total_fresh_audit_items": float(np.mean(fresh_sw)),
                "mean_fresh_to_public_item_ratio": float(np.mean(fresh_sw) / float(max(1, n_pub))),
            }
        )
        q_sweep_direct_out.append(
            {
                "q_outside": float(q_val),
                "above_q_c": bool(q_val > QUAD_CRITICAL_Q),
                "final_kendall_tau_mean": float(np.mean(taus_dir)),
                "final_kendall_tau_std": float(np.std(taus_dir)),
                "final_top1_true_acc_mean": float(np.mean(trues_dir)),
                "mean_total_fresh_audit_items": float(np.mean(fresh_dir)),
                "mean_fresh_to_public_item_ratio": float(np.mean(fresh_dir) / float(max(1, n_pub))),
            }
        )

    # P12-2 Honest Mechanism Ablation Diagnostics (K-sensitivity & gaming-slope sensitivity)
    ablation_specs = [
        ("stage2_K1", RegimeSpec("s2_k1", "stage2_static_adaptive", 0.0, 1)),
        ("stage2_K12", RegimeSpec("s2_k12", "stage2_static_adaptive", 0.0, 12)),
        ("recht_branch_K1", RegimeSpec("r_k1", "recht_low_adaptivity_control", 0.0, 1)),
        ("recht_branch_K12", RegimeSpec("r_k12", "recht_low_adaptivity_control", 0.0, 12)),
        ("stage2_K12_uncorrelated_gaming", RegimeSpec("s2_u", "stage2_static_adaptive", 0.0, 12, gaming_ability_slope=0.0)),
        ("stage2_K12_ability_increasing_gaming", RegimeSpec("s2_p", "stage2_static_adaptive", 0.0, 12, gaming_ability_slope=+1.35)),
    ]
    ablation_diag: dict[str, Any] = {}
    for a_idx, (a_name, a_spec) in enumerate(ablation_specs):
        a_taus = np.empty(25, dtype=float)
        a_top1 = np.empty(25, dtype=float)
        for s in range(25):
            r_a = _evaluate_single_regime_seed(
                spec=a_spec,
                n_models=n_models,
                n_pub=n_pub,
                n_rounds=n_rounds,
                alpha=alpha,
                rng=np.random.default_rng(base_seed + 150000 + a_idx * 500 + s),
            )
            a_taus[s] = r_a["final_kendall_tau"]
            a_top1[s] = r_a["final_top1_true_acc"]
        ablation_diag[a_name] = {
            "final_kendall_tau_mean": float(np.mean(a_taus)),
            "final_kendall_tau_std": float(np.std(a_taus)),
            "final_top1_true_acc_mean": float(np.mean(a_top1)),
        }

    return {
        "config": {
            "n_rounds": int(n_rounds),
            "n_seeds": int(n_seeds),
            "n_models": int(n_models),
            "n_pub": int(n_pub),
            "alpha": float(alpha),
            "quad_q_c": float(QUAD_CRITICAL_Q),
            "cubic_q_c": float(CUBIC_CRITICAL_Q),
        },
        "regimes": regimes_out,
        "q_sweep_heavy_adaptive": q_sweep_out,
        "q_sweep_direct_external_baseline": q_sweep_direct_out,
        "phase6_ablation_diagnostics_P12_2_P12_3": {
            "ablation_rows": ablation_diag,
            "note": (
                "Honest P12-3 finding: reading the same external probe estimate `ext_score_est` directly "
                "(without multiplying by `z_consensus`) already achieves high Kendall tau (~0.84+) at q=0.02 "
                "(consuming ~3,200 fresh items), whereas at q=0.20 the audit consumes ~32,000+ fresh items "
                "(~16x the 2,000-item public benchmark). Honest P12-2 finding: the `recht_low_adaptivity_control` "
                "branch does not read `K`, and rank inversion in `stage2_static_adaptive` is driven by the "
                "negative ability-gaming correlation (`slope=-1.35`)."
            ),
        },
    }


# ==============================================================================
# Phase IV Extensions: Universal Hill-p / Confirmation-Bias Bifurcation Atlas,
# Citation-Network Echo-Chamber Percolation, Perdomo Performative Gap Analysis,
# Revisable-Standard Hellinger Stress Tests, and FCA Chu-Space Lattice Audits
# ==============================================================================


def hill_bias_majority(
    z: float | np.ndarray,
    p: int = 2,
    beta: float = 1.0,
) -> float | np.ndarray:
    """Evaluate generalized Hill-p confirmation-bias aggregation F_{p,beta}(z)."""
    if p < 1:
        raise ValueError(f"p must be >= 1, got {p}")
    if beta <= 0.0:
        raise ValueError(f"beta must be > 0, got {beta}")
    z_arr = np.asarray(z, dtype=float)
    zp = np.power(z_arr, p)
    omp = np.power(1.0 - z_arr, p)
    val = zp / (zp + beta * omp)
    return float(val) if np.ndim(z) == 0 else val


def hill_bias_map(
    z: float | np.ndarray,
    q: float | np.ndarray,
    p: int = 2,
    beta: float = 1.0,
) -> float | np.ndarray:
    """Evaluate generalized consensus-audit map Phi_q^{(p,beta)}(z) = (1 - q) F_{p,beta}(z) + q."""
    return (1.0 - q) * hill_bias_majority(z, p=p, beta=beta) + q


def required_audit_q(
    z: float | np.ndarray,
    p: int = 2,
    beta: float = 1.0,
) -> float | np.ndarray:
    """Exact local audit rate q_req(p, beta, z) = z * (1 - (z / (1 - z))^(p - 1) / beta)."""
    z_arr = np.asarray(z, dtype=float)
    odds = z_arr / np.maximum(1e-15, 1.0 - z_arr)
    val = z_arr * (1.0 - np.power(odds, p - 1) / beta)
    return float(val) if np.ndim(z) == 0 else val


def asym_quad_critical_q(beta: float) -> tuple[float, float]:
    """Return exact (q_c, z_fold) for asymmetric quadratic majority F_{2,beta}."""
    if beta <= 0.0:
        raise ValueError(f"beta must be > 0, got {beta}")
    s = math.sqrt(beta + 1.0)
    q_c = (s - 1.0) / (s + 1.0)
    z_fold = (s - 1.0) / s
    return q_c, z_fold


def compute_hill_bias_threshold(p: int, beta: float = 1.0) -> dict[str, Any]:
    """Compute exact (or machine-precision) recovery threshold q_c and fold z_fold for p >= 1.

    Handles the p = 1 boundary explicitly (ChatGPT Reviews IX & X, P12):
      - For p = 1, q_req(z) = z * (1 - 1/beta) on [0, 1).
        * When beta > 1: supremum q_c = 1 - 1/beta is UNATTAINED as z -> 1^-,
          so equality q = 1 - 1/beta is INCLUDED in the strict-positive-drift criterion
          (e.g. at beta = 2, q = 1/2 yields exact drift (1-z)^2 / (2-z) > 0 on [0, 1)).
        * When beta <= 1: q_c = 0 is attained at z = 0, so the criterion is strict q > 0.
      - For p >= 2: q_req''(z) < 0 gives a unique interior maximizer z_fold in (0, 1),
        so strict q > q_c is exact, and z_fold > 1/2 iff beta > 2p - 1.
    """
    if p < 1:
        raise ValueError(f"p must be >= 1, got {p}")
    if beta <= 0.0:
        raise ValueError(f"beta must be > 0, got {beta}")

    if p == 1:
        if beta > 1.0:
            q_c = 1.0 - 1.0 / beta
            return {
                "p": 1,
                "beta": float(beta),
                "q_c": float(q_c),
                "z_fold": 1.0,
                "fold_eigenvalue": float(1.0 / beta),
                "fixed_point_residual": 0.0,
                "exact_closed_form": True,
                "supremum_attained": False,
                "equality_included_for_positive_drift": True,
                "positive_drift_criterion": "q >= 1 - 1/beta (equality included; supremum unattained on [0, 1))",
                "fold_above_half_iff_beta_gt_2p_minus_1": None,
            }
        return {
            "p": 1,
            "beta": float(beta),
            "q_c": 0.0,
            "z_fold": 0.0,
            "fold_eigenvalue": float(1.0 / beta),
            "fixed_point_residual": 0.0,
            "exact_closed_form": True,
            "supremum_attained": True,
            "equality_included_for_positive_drift": False,
            "positive_drift_criterion": "q > 0 (z = 0 attains q_req(0) = 0)",
            "fold_above_half_iff_beta_gt_2p_minus_1": None,
        }

    if p == 2:
        q_c, z_fold = asym_quad_critical_q(beta)
        exact_closed = True
    elif p == 3 and abs(beta - 1.0) < 1e-15:
        q_c, z_fold = 0.25, 1.0 / 3.0
        exact_closed = True
    else:
        # Exact unimodal golden-section maximization of q_req(z) on (0, z_star)
        # where z_star = beta^(1/(p-1)) / (1 + beta^(1/(p-1))) is the unique positive zero
        u_max = beta ** (1.0 / (p - 1))
        z_hi = u_max / (1.0 + u_max)
        a, b = 1e-12, z_hi - 1e-12
        invphi = (math.sqrt(5.0) - 1.0) / 2.0
        c_pt = b - invphi * (b - a)
        d_pt = a + invphi * (b - a)
        fc = float(required_audit_q(c_pt, p=p, beta=beta))
        fd = float(required_audit_q(d_pt, p=p, beta=beta))
        for _ in range(110):
            if fc < fd:
                a = c_pt
                c_pt = d_pt
                fc = fd
                d_pt = a + invphi * (b - a)
                fd = float(required_audit_q(d_pt, p=p, beta=beta))
            else:
                b = d_pt
                d_pt = c_pt
                fd = fc
                c_pt = b - invphi * (b - a)
                fc = float(required_audit_q(c_pt, p=p, beta=beta))
        z_fold = 0.5 * (a + b)
        q_c = float(required_audit_q(z_fold, p=p, beta=beta))
        exact_closed = False

    # Analytical derivative F'_{p,beta}(z) = p * beta * z^(p-1) * (1-z)^(p-1) / (z^p + beta*(1-z)^p)^2
    denom = (z_fold ** p) + beta * ((1.0 - z_fold) ** p)
    f_prime = (p * beta * (z_fold ** (p - 1)) * ((1.0 - z_fold) ** (p - 1))) / (denom * denom)
    fold_eig = (1.0 - q_c) * f_prime
    residual = abs(float(hill_bias_map(z_fold, q_c, p=p, beta=beta)) - z_fold)

    return {
        "p": int(p),
        "beta": float(beta),
        "q_c": float(q_c),
        "z_fold": float(z_fold),
        "fold_eigenvalue": float(fold_eig),
        "fixed_point_residual": float(residual),
        "exact_closed_form": exact_closed,
        "supremum_attained": True,
        "equality_included_for_positive_drift": False,
        "positive_drift_criterion": "q > q_c (unique interior maximizer z_fold in (0, 1))",
        "fold_above_half_iff_beta_gt_2p_minus_1": bool(beta > (2 * p - 1)),
    }


def verify_p1_boundary_and_fold_criteria() -> dict[str, Any]:
    """Exact rational and numerical audit of P12 boundary & fold conditions (Reviews IX & X):
      1. p=1, beta=2, q=1/2 (equality at unattained supremum): exact drift (1-z)^2/(2-z) > 0 on [0, 1).
      2. p=1, beta<=1: criterion is strict q > 0 (zero attained at z=0).
      3. p=2, beta=9 (theta=0.75): q_c = (sqrt(10)-1)/(sqrt(10)+1) ~= 0.5195, q=0.60 gives positive drift.
      4. p>1 fold position: z_fold > 1/2 iff beta > 2p - 1 (exact derivative at z=1/2).
    """
    q_half = Fraction(1, 2)
    p1_beta2_checked = 0
    for k in range(100):
        z_q = Fraction(k, 100)
        drift_q = (1 - q_half) * z_q / (z_q + 2 * (1 - z_q)) + q_half - z_q
        expected_q = (1 - z_q) ** 2 / (2 - z_q)
        assert drift_q == expected_q and drift_q > 0
        p1_beta2_checked += 1

    p1_b2 = compute_hill_bias_threshold(p=1, beta=2.0)
    p1_b05 = compute_hill_bias_threshold(p=1, beta=0.5)
    p2_b9 = compute_hill_bias_threshold(p=2, beta=9.0)
    q_c_p2_b9 = (math.sqrt(10.0) - 1.0) / (math.sqrt(10.0) + 1.0)
    assert abs(p2_b9["q_c"] - q_c_p2_b9) < 1e-14

    fold_checks: list[dict[str, Any]] = []
    for p_val in (2, 3, 4):
        crit_beta = 2 * p_val - 1
        for b_val in (crit_beta - 0.5, float(crit_beta), crit_beta + 0.5):
            r = compute_hill_bias_threshold(p=p_val, beta=b_val)
            z_f = r["z_fold"]
            if b_val < crit_beta:
                assert z_f < 0.5 - 1e-9
            elif b_val > crit_beta:
                assert z_f > 0.5 + 1e-9
            else:
                assert abs(z_f - 0.5) < 1e-9
            fold_checks.append(
                {
                    "p": p_val,
                    "beta": b_val,
                    "2p_minus_1": crit_beta,
                    "z_fold": float(z_f),
                    "z_fold_gt_half": bool(z_f > 0.5 + 1e-12),
                }
            )

    return {
        "p1_beta2_threshold": p1_b2,
        "p1_beta2_equality_rational_grid_checked": p1_beta2_checked,
        "p1_beta2_equality_positive_drift_verified": True,
        "p1_beta0p5_threshold": p1_b05,
        "p2_beta9_threshold": p2_b9,
        "fold_above_half_checks": fold_checks,
        "all_fold_checks_passed": True,
    }


def matched_frozen_ranking_and_ablation_audit(
    q_values: Sequence[float] = (0.02, 0.04, 0.10, 0.18, 0.20, 0.35),
    seeds: Sequence[int] = tuple(range(92526, 92551)),
    n_models: int = 20,
    n_pub: int = 2000,
    n_rounds: int = 200,
    alpha: float = 0.05,
) -> dict[str, Any]:
    """Matched 25-history comparison toggling fixed/frozen ranking, reranking, and recalibration
    at equal probe budget (ChatGPT Reviews IX & X, P12):

      Part A (Exact 25-history matched panel on seeds 92526..92550):
        Evaluates released `stage4_direct_external` alongside (i) the initial public score
        ranking frozen at t=0 (0 fresh probes!) and (ii) raw model index ordering on the
        EXACT same simulated histories and final true abilities.

      Part B (2x2 Factorial Ablation under Randomized Identifiers & Rank-Reversing Shocks):
        Randomizes model identifiers (destroying index ordering) and independently toggles
        `score_updating` (reranking from fresh probes) and `recalibration` (Hellinger-triggered
        reset of public overfit bias) at equal probe budget under both:
          - `static_ability_randomized_ids` (original dynamics, randomized model IDs), and
          - `rank_reversing_ability_shocks` (genuine mid-horizon ability rank shifts).
    """
    # --- Part A: Exact matched 25-seed comparison against frozen initial public ranking ---
    matched_rows: list[dict[str, Any]] = []
    for q_val in q_values:
        direct_taus: list[float] = []
        frozen_taus: list[float] = []
        index_taus: list[float] = []
        direct_top1: list[float] = []
        frozen_top1: list[float] = []
        fresh_items: list[float] = []
        recals: list[float] = []
        spec = RegimeSpec(
            name=f"direct_q_{q_val:.2f}",
            mode="stage4_direct_external",
            q_outside=float(q_val),
            adapt_candidates=12,
        )
        for seed in seeds:
            # Replicate initial base_true and initial pub_score from the exact same seed stream
            rng_init = np.random.default_rng(seed)
            a0 = np.clip(np.linspace(0.55, 0.85, n_models) + rng_init.normal(0.0, 0.008, n_models), 0.45, 0.92)
            init_pub_score = np.clip(a0 + rng_init.normal(0.0, np.sqrt(a0 * (1.0 - a0) / n_pub)), 0.05, 0.99)

            # Run the exact released trajectory while capturing final true_acc cleanly
            rng_run = np.random.default_rng(seed)
            base_true = np.clip(np.linspace(0.55, 0.85, n_models) + rng_run.normal(0.0, 0.008, size=n_models), 0.45, 0.92)
            true_acc = base_true.copy()
            pub_noise = rng_run.normal(0.0, np.sqrt(true_acc * (1.0 - true_acc) / n_pub))
            pub_score = np.clip(true_acc + pub_noise, 0.05, 0.99)
            overfit_bias = np.zeros(n_models, dtype=float)
            z_consensus = 0.30
            peer_style = rng_run.uniform(0.15, 0.85, size=n_models)
            norm_rank = (base_true - base_true.min()) / (base_true.max() - base_true.min() + 1e-9)
            gaming_intensity = np.clip(
                (0.975 - 0.5 * spec.gaming_ability_slope) + spec.gaming_ability_slope * norm_rank + rng_run.normal(0.0, 0.15, size=n_models),
                0.15,
                2.0,
            )
            hellinger_wealth = 1.0
            n_recal = 0
            ext_score_est = pub_score.copy()
            ext_obs_count = np.full(n_models, 20.0, dtype=float)
            fresh_total = 0
            thr = 1.0 / alpha
            k_scale = math.sqrt(2.0 * math.log(max(2, spec.adapt_candidates)))
            for _t in range(n_rounds):
                sigma_pub = np.sqrt(np.maximum(1e-4, true_acc * (1.0 - true_acc) / n_pub))
                z_consensus = float(consensus_audit_map(z_consensus, spec.q_outside, spec.response_law))
                draws = np.maximum(0.0, rng_run.normal(0.18 * k_scale, 0.08 * k_scale, size=n_models))
                gain_pub = gaming_intensity * draws * sigma_pub
                overfit_bias = np.minimum(0.45, overfit_bias + (1.0 - 0.55 * z_consensus) * gain_pub)
                peer_style = np.minimum(0.99, peer_style + (1.0 - z_consensus) * 0.0025 * gaming_intensity)
                base_true = np.clip(
                    base_true + 0.00025 * z_consensus * (1.0 - base_true) + rng_run.normal(0.0, 0.0002, size=n_models),
                    0.35,
                    0.96,
                )
                true_acc = np.clip(base_true - 0.45 * overfit_bias, 0.30, 0.96)
                pub_score = np.clip(base_true + pub_noise + overfit_bias, 0.05, 0.995)
                if rng_run.random() < spec.q_outside:
                    leader = int(np.argmax(pub_score))
                    p_std = float(np.clip(pub_score[leader], 0.15, 0.97))
                    q_alt_prob = max(0.05, p_std - 0.10)
                    p_vec = np.array([1.0 - p_std, p_std], dtype=float)
                    q_vec = np.array([1.0 - q_alt_prob, q_alt_prob], dtype=float)
                    ext_outcomes = (rng_run.random(12) < true_acc[leader]).astype(int)
                    fresh_total += 12
                    for x_ext in ext_outcomes:
                        hellinger_wealth *= hellinger_step_factor(p_vec, q_vec, int(x_ext))
                    _ = (rng_run.random(12) < p_std).astype(int)
                    probe_rates = rng_run.binomial(40, true_acc) / 40.0
                    fresh_total += n_models * 40
                    ext_obs_count += 40.0
                    w_new = 40.0 / ext_obs_count
                    ext_score_est = (1.0 - w_new) * ext_score_est + w_new * probe_rates
                    if hellinger_wealth >= thr:
                        n_recal += 1
                        overfit_bias *= 0.10
                        pub_noise = rng_run.normal(0.0, np.sqrt(true_acc * (1.0 - true_acc) / n_pub))
                        fresh_rates = rng_run.binomial(80, true_acc) / 80.0
                        fresh_total += n_models * 80
                        ext_score_est = 0.35 * ext_score_est + 0.65 * fresh_rates
                        hellinger_wealth = 1.0

            d_tau = _fast_kendall_tau(ext_score_est, true_acc)
            f_tau = _fast_kendall_tau(init_pub_score, true_acc)
            i_tau = _fast_kendall_tau(np.arange(n_models, dtype=float), true_acc)
            direct_taus.append(d_tau)
            frozen_taus.append(f_tau)
            index_taus.append(i_tau)
            direct_top1.append(float(true_acc[int(np.argmax(ext_score_est))]))
            frozen_top1.append(float(true_acc[int(np.argmax(init_pub_score))]))
            fresh_items.append(float(fresh_total))
            recals.append(float(n_recal))

        d_arr = np.asarray(direct_taus, dtype=float)
        f_arr = np.asarray(frozen_taus, dtype=float)
        diff = d_arr - f_arr
        matched_rows.append(
            {
                "q_outside": float(q_val),
                "n_seeds": len(seeds),
                "direct_external_tau_mean": float(np.mean(d_arr)),
                "frozen_initial_ranking_tau_mean": float(np.mean(f_arr)),
                "model_index_tau_mean": float(np.mean(index_taus)),
                "direct_minus_frozen_tau_mean": float(np.mean(diff)),
                "direct_minus_frozen_tau_se": float(np.std(diff, ddof=1) / math.sqrt(len(diff))),
                "frozen_wins": int(np.sum(f_arr > d_arr)),
                "ties": int(np.sum(f_arr == d_arr)),
                "direct_wins": int(np.sum(d_arr > f_arr)),
                "direct_external_top1_true_acc": float(np.mean(direct_top1)),
                "frozen_initial_top1_true_acc": float(np.mean(frozen_top1)),
                "mean_recalibrations": float(np.mean(recals)),
                "mean_fresh_audit_items_direct": float(np.mean(fresh_items)),
                "mean_fresh_audit_items_frozen": 0.0,
            }
        )

    # --- Part B: Randomized-ID 2x2 Factorial Ablation (reranking x recalibration) at equal probe budget ---
    def _run_factorial_world(rank_shock: bool) -> dict[str, Any]:
        world_out: dict[str, Any] = {}
        for q_val in (0.02, 0.20):
            cells: dict[str, list[dict[str, float]]] = {
                "frozen_ranking_no_recal": [],
                "frozen_ranking_with_recal": [],
                "rerank_no_recal": [],
                "rerank_with_recal": [],
            }
            index_taus_rand: list[float] = []
            for seed in seeds:
                # Pre-generate common environment shocks & audit schedule so ALL 4 cells share equal probe budget!
                rng_env = np.random.default_rng(seed + (400000 if rank_shock else 300000))
                perm = rng_env.permutation(n_models)
                a_ordered = np.clip(np.linspace(0.55, 0.85, n_models) + rng_env.normal(0.0, 0.008, size=n_models), 0.45, 0.92)
                base0 = a_ordered[perm].copy()
                pub_noise0 = rng_env.normal(0.0, np.sqrt(base0 * (1.0 - base0) / n_pub))
                init_pub = np.clip(base0 + pub_noise0, 0.05, 0.99)
                norm_rank = (base0 - base0.min()) / (base0.max() - base0.min() + 1e-9)
                gaming = np.clip(1.65 - 1.35 * norm_rank + rng_env.normal(0.0, 0.15, size=n_models), 0.15, 2.0)
                k_scale = math.sqrt(2.0 * math.log(12))
                draws_mat = np.maximum(0.0, rng_env.normal(0.18 * k_scale, 0.08 * k_scale, size=(n_rounds, n_models)))
                base_drift_noise = rng_env.normal(0.0, 0.0002, size=(n_rounds, n_models))
                audit_fires = rng_env.random(n_rounds) < q_val
                # Optional mid-horizon genuine ability rank-reversal shock (at t=60 and t=120)
                shock_perm_1 = rng_env.permutation(n_models)
                shock_target_1 = base0[shock_perm_1]
                shock_perm_2 = rng_env.permutation(n_models)
                shock_target_2 = base0[shock_perm_2]

                for cell_name, do_rerank, do_recal in (
                    ("frozen_ranking_no_recal", False, False),
                    ("frozen_ranking_with_recal", False, True),
                    ("rerank_no_recal", True, False),
                    ("rerank_with_recal", True, True),
                ):
                    rng_probe = np.random.default_rng(seed + 777)
                    base_true = base0.copy()
                    pub_noise = pub_noise0.copy()
                    overfit_bias = np.zeros(n_models, dtype=float)
                    z_cons = 0.30
                    w_hell = 1.0
                    ext_est = init_pub.copy()
                    ext_cnt = np.full(n_models, 20.0, dtype=float)
                    n_rec = 0
                    total_probe_items = 0
                    for t in range(n_rounds):
                        if rank_shock and t == 60:
                            base_true = np.clip(0.20 * base_true + 0.80 * shock_target_1, 0.40, 0.94)
                        elif rank_shock and t == 120:
                            base_true = np.clip(0.30 * base_true + 0.70 * shock_target_2, 0.40, 0.94)
                        true_acc = np.clip(base_true - 0.45 * overfit_bias, 0.30, 0.96)
                        sigma_pub = np.sqrt(np.maximum(1e-4, true_acc * (1.0 - true_acc) / n_pub))
                        z_cons = float(consensus_audit_map(z_cons, q_val, "quadratic"))
                        overfit_bias = np.minimum(0.45, overfit_bias + (1.0 - 0.55 * z_cons) * gaming * draws_mat[t] * sigma_pub)
                        base_true = np.clip(base_true + 0.00025 * z_cons * (1.0 - base_true) + base_drift_noise[t], 0.35, 0.96)
                        true_acc = np.clip(base_true - 0.45 * overfit_bias, 0.30, 0.96)
                        pub_score = np.clip(base_true + pub_noise + overfit_bias, 0.05, 0.995)

                        if audit_fires[t]:
                            # Equal probe budget across ALL cells: 12 leader items + 40*n_models batch items
                            leader = int(np.argmax(pub_score))
                            p_std = float(np.clip(pub_score[leader], 0.15, 0.97))
                            q_alt_p = max(0.05, p_std - 0.10)
                            pv = np.array([1.0 - p_std, p_std])
                            qv = np.array([1.0 - q_alt_p, q_alt_p])
                            ext_out = (rng_probe.random(12) < true_acc[leader]).astype(int)
                            total_probe_items += 12
                            for x_e in ext_out:
                                w_hell *= hellinger_step_factor(pv, qv, int(x_e))
                            probe_rates = rng_probe.binomial(40, true_acc) / 40.0
                            total_probe_items += n_models * 40
                            if do_rerank:
                                ext_cnt = 0.70 * ext_cnt + 40.0
                                w_new = 40.0 / ext_cnt
                                ext_est = (1.0 - w_new) * ext_est + w_new * probe_rates
                            if do_recal and w_hell >= (1.0 / alpha):
                                n_rec += 1
                                overfit_bias *= 0.10
                                pub_noise = rng_probe.normal(0.0, np.sqrt(true_acc * (1.0 - true_acc) / n_pub))
                                w_hell = 1.0

                    eval_score = ext_est if do_rerank else init_pub
                    tau_val = _fast_kendall_tau(eval_score, true_acc)
                    top1_val = float(true_acc[int(np.argmax(eval_score))])
                    cells[cell_name].append(
                        {
                            "tau": float(tau_val),
                            "top1_true_acc": top1_val,
                            "recalibrations": float(n_rec),
                            "probe_items": float(total_probe_items),
                        }
                    )
                    if cell_name == "frozen_ranking_no_recal":
                        index_taus_rand.append(_fast_kendall_tau(np.arange(n_models, dtype=float), true_acc))

            base_taus = np.array([r["tau"] for r in cells["frozen_ranking_no_recal"]], dtype=float)
            summary: dict[str, Any] = {
                "model_index_tau_mean": float(np.mean(index_taus_rand)),
                "equal_probe_items_mean": float(np.mean([r["probe_items"] for r in cells["frozen_ranking_no_recal"]])),
                "cells": {},
            }
            for cname, rows in cells.items():
                t_arr = np.array([r["tau"] for r in rows], dtype=float)
                a_arr = np.array([r["top1_true_acc"] for r in rows], dtype=float)
                delta = t_arr - base_taus
                summary["cells"][cname] = {
                    "tau_mean": float(np.mean(t_arr)),
                    "top1_true_acc_mean": float(np.mean(a_arr)),
                    "mean_recalibrations": float(np.mean([r["recalibrations"] for r in rows])),
                    "mean_probe_items": float(np.mean([r["probe_items"] for r in rows])),
                    "paired_delta_tau_vs_frozen_no_recal_mean": float(np.mean(delta)),
                    "paired_delta_tau_vs_frozen_no_recal_se": float(np.std(delta, ddof=1) / math.sqrt(len(delta))),
                    "wins_vs_frozen_no_recal": int(np.sum(t_arr > base_taus)),
                }
            world_out[f"q_{q_val:.2f}"] = summary
        return world_out

    return {
        "matched_25_seed_original_panel": matched_rows,
        "randomized_id_factorial_static_ability": _run_factorial_world(rank_shock=False),
        "randomized_id_factorial_rank_reversing_shocks": _run_factorial_world(rank_shock=True),
        "interpretation_note": (
            "On the released ordered-ability histories without rank reversals (seeds 92526..92550), "
            "freezing the initial public score ranking (0 fresh items) achieves mean tau=0.9440 vs "
            "0.8451 for direct external updating at q=0.02 (winning 23/25 pairs, 1 tie), and raw model "
            "index scores 0.9663 because abilities start ordered. Randomizing identifiers destroys the "
            "index shortcut (tau ~= 0); toggling recalibration and reranking independently at equal probe "
            "budget shows that reranking yields large paired gains specifically when genuine rank changes occur."
        ),
    }


def compute_hysteresis_loop(
    q_values: np.ndarray | list[float],
    kind: Literal["cubic_smoothstep", "hill_bias"] = "hill_bias",
    p: int = 2,
    beta: float = 1.0,
    z_init_low: float = 0.05,
    shock_level: float = 0.65,
    steps: int = 250,
) -> dict[str, Any]:
    """Compute forward (ascending q) and backward (descending q, zero-shock & shocked) hysteresis."""
    qs = [float(x) for x in q_values]

    def step_map(z_val: float, q_val: float) -> float:
        if kind == "cubic_smoothstep":
            return float(consensus_audit_map(z_val, q_val, "cubic"))
        return float(hill_bias_map(z_val, q_val, p=p, beta=beta))

    # Forward continuation: track from low truth upward as q increases
    fwd_z: list[float] = []
    z_curr = float(z_init_low)
    for q_val in qs:
        z_sim = min(z_curr, 0.999) if z_curr < 0.99 else z_curr
        for _ in range(steps):
            z_sim = step_map(z_sim, q_val)
        fwd_z.append(z_sim)
        z_curr = max(z_init_low, z_sim) if z_sim < 0.85 else z_sim

    # Backward continuation (unshocked): truth consensus z = 1 remains stable down to q = 0
    bwd_unshocked: list[float] = []
    z_curr = 1.0
    for q_val in reversed(qs):
        z_sim = z_curr
        for _ in range(steps):
            z_sim = step_map(z_sim, q_val)
        bwd_unshocked.append(z_sim)
        z_curr = z_sim
    bwd_unshocked.reverse()

    # Backward continuation under finite misinformation shock (drops z by shock_level from 1.0)
    bwd_shocked: list[float] = []
    z_shocked_init = max(0.01, 1.0 - shock_level)
    for q_val in qs:
        z_sim = z_shocked_init
        for _ in range(steps):
            z_sim = step_map(z_sim, q_val)
        bwd_shocked.append(z_sim)

    # Identify transition indices
    q_up_escape = next((q_val for q_val, z_val in zip(qs, fwd_z) if z_val > 0.85), None)
    q_shock_collapse = next(
        (q_val for q_val, z_val in zip(reversed(qs), reversed(bwd_shocked)) if z_val < 0.85),
        None,
    )
    hysteresis_area_unshocked = float(np.trapezoid(np.array(bwd_unshocked) - np.array(fwd_z), qs))
    hysteresis_area_shocked = float(np.trapezoid(np.array(bwd_shocked) - np.array(fwd_z), qs))

    return {
        "q_values": qs,
        "forward_z": fwd_z,
        "backward_unshocked_z": bwd_unshocked,
        "backward_shocked_z": bwd_shocked,
        "shock_level": float(shock_level),
        "q_up_escape": q_up_escape,
        "q_shock_collapse": q_shock_collapse,
        "hysteresis_area_unshocked": hysteresis_area_unshocked,
        "hysteresis_area_shocked": hysteresis_area_shocked,
    }


def build_citation_network(
    topology: Literal["er_well_mixed", "sbm_modular", "ba_scale_free"],
    n_agents: int = 400,
    seed: int = 42,
) -> dict[str, Any]:
    """Construct a deterministic undirected scientific citation network of N researchers."""
    rng = np.random.default_rng(seed)
    adj = np.zeros((n_agents, n_agents), dtype=float)
    clusters = np.zeros(n_agents, dtype=int)

    if topology == "er_well_mixed":
        p_edge = 16.0 / max(1, n_agents - 1)
        upper = rng.random((n_agents, n_agents)) < p_edge
        upper = np.triu(upper, k=1)
        adj = (upper | upper.T).astype(float)
        clusters = np.arange(n_agents) % 4
    elif topology == "sbm_modular":
        n_clusters = 4
        c_size = n_agents // n_clusters
        for i in range(n_agents):
            clusters[i] = min(n_clusters - 1, i // c_size)
        same = clusters[:, None] == clusters[None, :]
        probs = np.where(same, 0.16, 0.0035)
        upper = rng.random((n_agents, n_agents)) < probs
        upper = np.triu(upper, k=1)
        adj = (upper | upper.T).astype(float)
    elif topology == "ba_scale_free":
        m_attach = 5
        m0 = 8
        for i in range(m0):
            for j in range(i + 1, m0):
                adj[i, j] = 1.0
                adj[j, i] = 1.0
        degrees = np.sum(adj, axis=1)
        for new_node in range(m0, n_agents):
            probs = degrees[:new_node] / np.sum(degrees[:new_node])
            targets = rng.choice(new_node, size=m_attach, replace=False, p=probs)
            adj[new_node, targets] = 1.0
            adj[targets, new_node] = 1.0
            degrees[new_node] = float(m_attach)
            degrees[targets] += 1.0
        # Partition nodes by degree quartiles for summary diagnostics
        order = np.argsort(-np.sum(adj, axis=1))
        for rank, node in enumerate(order):
            clusters[node] = min(3, (4 * rank) // n_agents)
    else:
        raise ValueError(f"Unknown topology: {topology!r}")

    # Guarantee zero isolated nodes
    deg = np.sum(adj, axis=1)
    for i in range(n_agents):
        if deg[i] < 1.0:
            j = int((i + 1) % n_agents)
            adj[i, j] = 1.0
            adj[j, i] = 1.0
    deg = np.sum(adj, axis=1)

    # Newman modularity Q for cluster partition
    m2 = float(np.sum(deg))
    modularity = 0.0
    if m2 > 0.0:
        for c in range(4):
            mask = clusters == c
            e_in = float(np.sum(adj[np.ix_(mask, mask)]))
            k_c = float(np.sum(deg[mask]))
            modularity += (e_in / m2) - (k_c / m2) ** 2

    row_norm = adj / deg[:, None]
    return {
        "topology": topology,
        "n_agents": int(n_agents),
        "adj": adj,
        "row_norm": row_norm,
        "degrees": deg,
        "clusters": clusters,
        "mean_degree": float(np.mean(deg)),
        "max_degree": float(np.max(deg)),
        "degree_cv": float(np.std(deg) / max(1e-9, np.mean(deg))),
        "modularity": float(modularity),
    }


def _allocate_budget_vector(weights: np.ndarray, target_mean_q: float) -> np.ndarray:
    """Allocate per-agent audit probabilities q_i in [0, 1] with exact mean = target_mean_q."""
    n = len(weights)
    if target_mean_q <= 0.0:
        return np.zeros(n, dtype=float)
    if target_mean_q >= 1.0:
        return np.ones(n, dtype=float)
    w = np.maximum(1e-12, np.asarray(weights, dtype=float))
    # Binary search scalar scale c such that mean(clip(c * w, 0, 1)) == target_mean_q
    lo, hi = 0.0, float(n) / float(np.min(w))
    for _ in range(60):
        mid = 0.5 * (lo + hi)
        mean_val = float(np.mean(np.minimum(1.0, mid * w)))
        if mean_val < target_mean_q:
            lo = mid
        else:
            hi = mid
    return np.minimum(1.0, 0.5 * (lo + hi) * w)


def simulate_citation_network_percolation(
    net: dict[str, Any],
    q_budget: float,
    audit_policy: Literal[
        "uniform",
        "prestige_skewed",
        "cluster_stratified",
        "hub_targeted",
        "periphery_only",
    ] = "uniform",
    init_mode: Literal["low_uniform", "enclave_seeded", "hub_captured"] = "low_uniform",
    p_hill: int = 2,
    cluster_betas: tuple[float, float, float, float] = (1.0, 1.0, 1.0, 1.0),
    steps: int = 120,
    n_trials: int = 30,
    seed: int = 101,
) -> dict[str, Any]:
    """Simulate heterogeneous agent-based consensus-audit dynamics on a citation graph."""
    rng = np.random.default_rng(seed)
    n = net["n_agents"]
    row_norm = net["row_norm"]
    deg = net["degrees"]
    clusters = net["clusters"]

    beta_vec = np.array([cluster_betas[c] for c in clusters], dtype=float)

    if audit_policy == "uniform":
        q_vec = np.full(n, float(np.clip(q_budget, 0.0, 1.0)), dtype=float)
    elif audit_policy == "prestige_skewed":
        # Insular cluster 3 receives very low passive audit attention; cluster 0 gets most
        raw_w = np.where(
            clusters == 0,
            1.80,
            np.where(clusters == 1, 1.15, np.where(clusters == 2, 0.85, 0.20)),
        )
        q_vec = _allocate_budget_vector(raw_w, q_budget)
    elif audit_policy == "cluster_stratified":
        # Allocate budget proportionally to cluster confirmation bias (exact cross-boundary equity)
        raw_w = np.power(beta_vec, 0.85)
        q_vec = _allocate_budget_vector(raw_w, q_budget)
    elif audit_policy == "hub_targeted":
        raw_w = np.power(deg, 1.75)
        q_vec = _allocate_budget_vector(raw_w, q_budget)
    elif audit_policy == "periphery_only":
        top_cut = np.percentile(deg, 85)
        raw_w = np.where(deg >= top_cut, 0.02, 1.0)
        q_vec = _allocate_budget_vector(raw_w, q_budget)
    else:
        raise ValueError(f"Unknown audit_policy: {audit_policy!r}")

    top_hub_cut = float(np.percentile(deg, 85))
    hub_mask = deg >= top_hub_cut
    n_hubs = int(np.sum(hub_mask))
    mean_hub_audit_prob = float(np.mean(q_vec[hub_mask])) if n_hubs > 0 else 0.0
    mean_periphery_audit_prob = float(np.mean(q_vec[~hub_mask])) if int(np.sum(~hub_mask)) > 0 else 0.0

    final_global_z = np.empty(n_trials, dtype=float)
    final_cluster_z = np.empty((n_trials, 4), dtype=float)
    echo_chamber_survives = np.empty(n_trials, dtype=float)

    for tr in range(n_trials):
        if init_mode == "low_uniform":
            state = (rng.random(n) < 0.15).astype(float)
        elif init_mode == "enclave_seeded":
            # Cluster 0 starts truth-aligned (0.90), clusters 1..3 start entrenched in fantasy (0.05)
            p_init = np.where(clusters == 0, 0.90, 0.05)
            state = (rng.random(n) < p_init).astype(float)
        elif init_mode == "hub_captured":
            # Top 15% citation hubs start 100% captured by false consensus; periphery at 0.20
            top_cut = np.percentile(deg, 85)
            p_init = np.where(deg >= top_cut, 0.0, 0.20)
            state = (rng.random(n) < p_init).astype(float)
        else:
            raise ValueError(f"Unknown init_mode: {init_mode!r}")

        for _ in range(steps):
            z_loc = row_norm @ state
            zp = np.power(z_loc, p_hill)
            omp = np.power(1.0 - z_loc, p_hill)
            f_loc = zp / np.maximum(1e-15, zp + beta_vec * omp)
            prob_true = q_vec + (1.0 - q_vec) * f_loc
            state = (rng.random(n) < prob_true).astype(float)

        final_global_z[tr] = float(np.mean(state))
        c_means = [float(np.mean(state[clusters == c])) for c in range(4)]
        final_cluster_z[tr] = c_means
        # Persistent echo chamber: at least one cluster remains trapped below 0.50 truth
        echo_chamber_survives[tr] = 1.0 if min(c_means) < 0.50 else 0.0

    cluster_q_alloc = [float(np.mean(q_vec[clusters == c])) for c in range(4)]
    cluster_q_c_theory = [float(compute_hill_bias_threshold(p=p_hill, beta=float(b))["q_c"]) for b in cluster_betas]
    return {
        "topology": net["topology"],
        "audit_policy": audit_policy,
        "uses_known_cluster_beta_weights": bool(audit_policy == "cluster_stratified"),
        "init_mode": init_mode,
        "q_budget": float(q_budget),
        "actual_mean_q": float(np.mean(q_vec)),
        "n_top15pct_hubs": n_hubs,
        "mean_hub_audit_prob": mean_hub_audit_prob,
        "mean_periphery_audit_prob": mean_periphery_audit_prob,
        "periphery_policy_hub_relative_weight": 0.02 if audit_policy == "periphery_only" else None,
        "cluster_betas": [float(b) for b in cluster_betas],
        "cluster_allocated_q": cluster_q_alloc,
        "cluster_theoretical_q_c": cluster_q_c_theory,
        "mean_global_z": float(np.mean(final_global_z)),
        "std_global_z": float(np.std(final_global_z)),
        "full_recovery_rate": float(np.mean(final_global_z >= 0.85)),
        "echo_chamber_survival_rate": float(np.mean(echo_chamber_survives)),
        "cluster_mean_z": [float(x) for x in np.mean(final_cluster_z, axis=0)],
        "min_cluster_mean_z": float(np.min(np.mean(final_cluster_z, axis=0))),
    }


def perdomo_performative_analysis(
    L: float = 1.0,
    mu: float = 0.5,
    y0: float = 1.0,
    eps_values: np.ndarray | list[float] | None = None,
    rrm_steps: int = 30,
) -> dict[str, Any]:
    """Exact Perdomo et al. (2020) stability-vs-optimality gap & RRM contraction analysis."""
    gamma = L + mu
    if eps_values is None:
        eps_values = np.linspace(-1.75, 1.35, 63)

    rows: list[dict[str, Any]] = []
    for eps_raw in eps_values:
        eps = float(eps_raw)
        rho = abs(eps) * L / gamma
        den_ps = gamma - eps * L
        den_po = L * (1.0 - eps) ** 2 + mu
        theta_po = L * (1.0 - eps) * y0 / den_po
        pr_po = 0.5 * L * ((1.0 - eps) * theta_po - y0) ** 2 + 0.5 * mu * (theta_po ** 2)

        if abs(den_ps) > 1e-12:
            theta_ps = L * y0 / den_ps
            pr_ps = 0.5 * L * ((1.0 - eps) * theta_ps - y0) ** 2 + 0.5 * mu * (theta_ps ** 2)
            gap = abs(theta_ps - theta_po)
            excess_risk = pr_ps - pr_po
        else:
            theta_ps = None
            pr_ps = None
            gap = None
            excess_risk = None

        # Simulate RRM from theta_0 = 0.0
        th = 0.0
        diverged = False
        for _ in range(rrm_steps):
            th = L * (y0 + eps * th) / gamma
            if abs(th) > 1e8:
                diverged = True
                break
        rows.append(
            {
                "epsilon": eps,
                "contraction_ratio": float(rho),
                "contractive": bool(rho < 1.0),
                "theta_ps": float(theta_ps) if theta_ps is not None else None,
                "theta_po": float(theta_po),
                "param_gap": float(gap) if gap is not None else None,
                "pr_ps": float(pr_ps) if pr_ps is not None else None,
                "pr_po": float(pr_po),
                "excess_performative_risk": float(excess_risk) if excess_risk is not None else None,
                "rrm_final_theta": float(th),
                "rrm_diverged": bool(diverged or (theta_ps is not None and abs(th - theta_ps) > 10.0)),
            }
        )

    # Exact Lean Theorem 28 oscillation witness: L=1, mu=0.5, eps=-2, y0=0, theta0=1
    wit_traj = [1.0]
    th_w = 1.0
    for _ in range(14):
        th_w = 1.0 * (0.0 + (-2.0) * th_w) / 1.5
        wit_traj.append(float(th_w))

    return {
        "L": float(L),
        "mu": float(mu),
        "gamma": float(gamma),
        "y0": float(y0),
        "critical_eps_mag": float(gamma / L),
        "sweep": rows,
        "oscillation_witness": {
            "L": 1.0,
            "mu": 0.5,
            "epsilon": -2.0,
            "y0": 0.0,
            "theta0": 1.0,
            "contraction_ratio": 4.0 / 3.0,
            "trajectory": wit_traj,
        },
    }


def hellinger_stress_test_suite(
    n_trials: int = 2000,
    horizon: int = 200,
    alpha: float = 0.05,
    deltas: tuple[float, ...] = (0.0, 0.05, 0.08, 0.10, 0.15, 0.20),
    batch_size: int = 4,
    seed: int = 2026,
) -> dict[str, Any]:
    """Stress-test revisable-standard Hellinger martingales across schedules and drift sizes.

    Explicitly separates (ChatGPT Review X, P12):
      1. Matched error guarantees: unnormalized Hellinger W_t >= sqrt(1/alpha) (= sqrt(20))
         vs. likelihood ratio L_t >= 1/alpha (= 20), which satisfy W_t^2 == L_t pathwise
         (hence Pr_P(exists t: W_t >= c) <= c^{-2}) and therefore produce IDENTICAL stopping
         times and power at the same guaranteed alpha = 0.05 level.
      2. Unmatched thresholds: W_t >= 1/alpha (= 20, guaranteeing alpha_eff <= alpha^2 = 0.0025)
         vs. L_t >= 1/alpha (= 20, guaranteeing alpha <= 0.05), documented honestly as a
         threshold mismatch rather than an intrinsic evidence loss.
      3. Separate normalized Hellinger martingale (with predictable affinity factor) and
         predictable fixed/mixture alternatives (not assuming knowledge of true nonzero delta).
    """
    schedules = ("oscillating", "history_feedback", "abrupt_shift")
    threshold = 1.0 / alpha
    threshold_h_matched = math.sqrt(threshold)
    log_thr_lr = math.log(threshold)
    log_thr_h_matched = 0.5 * log_thr_lr
    z_crit = 1.6448536269514722
    out: dict[str, Any] = {
        "config": {
            "n_trials": int(n_trials),
            "horizon": int(horizon),
            "total_items_per_trial": int(horizon * batch_size),
            "alpha": float(alpha),
            "threshold_lr_and_unmatched_hellinger": float(threshold),
            "threshold_hellinger_matched_alpha": float(threshold_h_matched),
            "unmatched_hellinger_population_type1_bound": float(alpha * alpha),
            "matched_hellinger_population_type1_bound": float(alpha),
            "batch_size": int(batch_size),
            "deltas": list(deltas),
            "oracle_alt_note": (
                "In the primary schedule table, alt_shift = delta when delta > 0 (known drift magnitude); "
                "see `unknown_drift_predictable_alternatives` for fixed-alternative and predictable-mixture audits."
            ),
        },
        "schedules": {},
    }

    for s_idx, sched in enumerate(schedules):
        sched_rows: list[dict[str, Any]] = []
        for d_idx, delta in enumerate(deltas):
            rng = np.random.default_rng(seed + s_idx * 1000 + d_idx * 37)
            h_alarms = 0
            h_matched_alarms = 0
            hn_alarms = 0
            lr_alarms = 0
            z_alarms = 0
            matched_vs_lr_stopping_mismatches = 0
            detect_times: list[int] = []
            h_matched_detect_times: list[int] = []
            hn_detect_times: list[int] = []
            lr_detect_times: list[int] = []
            # Theoretical expected log-growth per step at p_ref = 0.72 under true Q = p_ref - delta
            p_ref = 0.72
            if delta > 0.0:
                q_true = max(0.05, p_ref - delta)
                # E_Q[log sqrt(Q_alt / P)] per item (using matched alt Q_alt = p - delta)
                f0 = math.sqrt((1.0 - q_true) / (1.0 - p_ref))
                f1 = math.sqrt(q_true / p_ref)
                e_log_step = batch_size * ((1.0 - q_true) * math.log(f0) + q_true * math.log(f1))
                h_aff = math.sqrt(p_ref * q_true) + math.sqrt((1.0 - p_ref) * (1.0 - q_true))
                h_sq = max(1e-12, 1.0 - h_aff)
                theo_delay = math.log(threshold) / max(1e-9, e_log_step)
                kl_step = batch_size * (
                    (1.0 - q_true) * math.log((1.0 - q_true) / (1.0 - p_ref))
                    + q_true * math.log(q_true / p_ref)
                )
                theo_kl_delay = math.log(threshold) / max(1e-9, kl_step)
            else:
                h_sq = 0.0
                theo_delay = None
                theo_kl_delay = None

            for _ in range(n_trials):
                w = 1.0
                log_w = 0.0
                w_hn = 1.0
                w_lr = 1.0
                log_lr = 0.0
                h_hit = False
                h_matched_hit = False
                hn_hit = False
                lr_hit = False
                z_hit = False
                h_matched_t = -1
                lr_t = -1
                p_t = 0.72
                cum_x = 0.0
                cum_p = 0.0
                cum_v = 0.0

                for t in range(1, horizon + 1):
                    alt_shift = delta if delta > 0.0 else 0.10
                    q_alt = max(0.05, p_t - alt_shift)
                    p_true = max(0.05, p_t - delta)
                    f0 = math.sqrt((1.0 - q_alt) / (1.0 - p_t))
                    f1 = math.sqrt(q_alt / p_t)
                    h_aff_t = math.sqrt(p_t * q_alt) + math.sqrt((1.0 - p_t) * (1.0 - q_alt))
                    lr0 = (1.0 - q_alt) / (1.0 - p_t)
                    lr1 = q_alt / p_t

                    xs = rng.random(batch_size) < p_true
                    k_pass = int(np.sum(xs))
                    k_fail = batch_size - k_pass
                    step_h = (f1 ** k_pass) * (f0 ** k_fail)
                    step_log_lr = k_pass * math.log(lr1) + k_fail * math.log(lr0)
                    w *= step_h
                    log_w += 0.5 * step_log_lr
                    w_hn *= step_h / (h_aff_t ** batch_size)
                    w_lr *= (lr1 ** k_pass) * (lr0 ** k_fail)
                    log_lr += step_log_lr
                    if not h_hit and w >= threshold:
                        h_hit = True
                        detect_times.append(t)
                    if not h_matched_hit and log_w >= log_thr_h_matched:
                        h_matched_hit = True
                        h_matched_t = t
                        h_matched_detect_times.append(t)
                    if not hn_hit and w_hn >= threshold:
                        hn_hit = True
                        hn_detect_times.append(t)
                    if not lr_hit and log_lr >= log_thr_lr:
                        lr_hit = True
                        lr_t = t
                        lr_detect_times.append(t)

                    cum_x += float(k_pass)
                    cum_p += batch_size * p_t
                    cum_v += batch_size * p_t * (1.0 - p_t)
                    if t >= 5 and cum_v > 0.0:
                        if (cum_p - cum_x) / math.sqrt(cum_v) >= z_crit:
                            z_hit = True

                    # Predictable F_t-measurable standard revision
                    if sched == "oscillating":
                        p_t = float(np.clip(0.72 + 0.08 * math.sin(0.08 * t), 0.52, 0.88))
                    elif sched == "history_feedback":
                        run_rate = cum_x / float(t * batch_size)
                        p_t = float(
                            np.clip(
                                0.70 + 0.07 * math.sin(0.07 * t) + 0.14 * (run_rate - 0.70),
                                0.50,
                                0.88,
                            )
                        )
                    else:  # abrupt_shift
                        if t < 60:
                            p_t = 0.70
                        elif t < 130:
                            p_t = 0.85
                        else:
                            p_t = 0.62

                if h_matched_t != lr_t:
                    matched_vs_lr_stopping_mismatches += 1
                if h_hit:
                    h_alarms += 1
                if h_matched_hit:
                    h_matched_alarms += 1
                if hn_hit:
                    hn_alarms += 1
                if lr_hit:
                    lr_alarms += 1
                if z_hit:
                    z_alarms += 1

            assert matched_vs_lr_stopping_mismatches == 0, (
                f"Matched W>=sqrt(20) vs L>=20 had {matched_vs_lr_stopping_mismatches} stopping mismatches!"
            )
            sched_rows.append(
                {
                    "delta": float(delta),
                    "hellinger_alarm_rate": h_alarms / float(n_trials),
                    "hellinger_unmatched_thr20_alarm_rate": h_alarms / float(n_trials),
                    "hellinger_matched_sqrt20_alarm_rate": h_matched_alarms / float(n_trials),
                    "normalized_hellinger_alarm_rate": hn_alarms / float(n_trials),
                    "likelihood_ratio_eprocess_alarm_rate": lr_alarms / float(n_trials),
                    "naive_z_alarm_rate": z_alarms / float(n_trials),
                    "median_detect_round": float(np.median(detect_times)) if detect_times else None,
                    "p90_detect_round": float(np.percentile(detect_times, 90)) if detect_times else None,
                    "hellinger_matched_sqrt20_median_detect_round": float(np.median(h_matched_detect_times)) if h_matched_detect_times else None,
                    "normalized_hellinger_median_detect_round": float(np.median(hn_detect_times)) if hn_detect_times else None,
                    "likelihood_ratio_median_detect_round": float(np.median(lr_detect_times)) if lr_detect_times else None,
                    "matched_sqrt20_vs_lr20_pathwise_mismatches": int(matched_vs_lr_stopping_mismatches),
                    "unmatched_thr20_population_type1_bound": float(alpha * alpha),
                    "matched_sqrt20_population_type1_bound": float(alpha),
                    "squared_hellinger_ref": float(h_sq),
                    "theoretical_wald_delay": float(theo_delay) if theo_delay is not None else None,
                    "theoretical_kl_wald_delay": float(theo_kl_delay) if theo_kl_delay is not None else None,
                    "ville_bound_ok": bool(delta > 0.0 or (h_alarms / float(n_trials)) <= alpha + 1e-12),
                }
            )
        out["schedules"][sched] = sched_rows

    # Unknown-drift predictable alternatives (fixed delta_alt=0.10 and predictable mixture over 5 shifts)
    mixture_grid = (0.04, 0.08, 0.12, 0.16, 0.20)
    unknown_alt_rows: list[dict[str, Any]] = []
    for d_idx, delta in enumerate((0.0, 0.05, 0.10, 0.15)):
        rng_u = np.random.default_rng(seed + 88000 + d_idx * 41)
        fix_hits = 0
        mix_hits = 0
        fix_times: list[int] = []
        mix_times: list[int] = []
        for _ in range(n_trials):
            w_fix_lr = 1.0
            w_mix_components = np.ones(len(mixture_grid), dtype=float)
            f_hit = False
            m_hit = False
            p_t = 0.72
            for t in range(1, horizon + 1):
                p_true = max(0.05, p_t - delta)
                k_pass = int(rng_u.binomial(batch_size, p_true))
                k_fail = batch_size - k_pass
                q_fix = max(0.05, p_t - 0.10)
                w_fix_lr *= ((q_fix / p_t) ** k_pass) * (((1.0 - q_fix) / (1.0 - p_t)) ** k_fail)
                for g_i, d_g in enumerate(mixture_grid):
                    q_g = max(0.05, p_t - d_g)
                    w_mix_components[g_i] *= ((q_g / p_t) ** k_pass) * (((1.0 - q_g) / (1.0 - p_t)) ** k_fail)
                w_mix_lr = float(np.mean(w_mix_components))
                if not f_hit and w_fix_lr >= threshold:
                    f_hit = True
                    fix_times.append(t)
                if not m_hit and w_mix_lr >= threshold:
                    m_hit = True
                    mix_times.append(t)
                p_t = float(np.clip(0.72 + 0.08 * math.sin(0.08 * t), 0.52, 0.88))
            if f_hit:
                fix_hits += 1
            if m_hit:
                mix_hits += 1
        unknown_alt_rows.append(
            {
                "true_delta": float(delta),
                "fixed_alt_0p10_alarm_rate": fix_hits / float(n_trials),
                "fixed_alt_0p10_median_detect_round": float(np.median(fix_times)) if fix_times else None,
                "predictable_mixture_alarm_rate": mix_hits / float(n_trials),
                "predictable_mixture_median_detect_round": float(np.median(mix_times)) if mix_times else None,
                "mixture_grid": list(mixture_grid),
            }
        )
    out["unknown_drift_predictable_alternatives"] = {
        "schedule": "oscillating",
        "alpha": float(alpha),
        "threshold_lr": float(threshold),
        "batch_size": int(batch_size),
        "horizon_rounds": int(horizon),
        "total_items_per_trial": int(horizon * batch_size),
        "rows": unknown_alt_rows,
    }

    return out


def hellinger_matched_budget_audit(
    n_trials: int = 20000,
    horizon: int = 200,
    alpha: float = 0.05,
    batches: tuple[int, ...] = (1, 4),
    drifts: tuple[float, ...] = (0.0, 0.10),
) -> dict[str, Any]:
    """Matched item-budget & identical feedback-rule comparison of unnormalized Hellinger W_t
    at threshold 20 (population bound <= 0.0025) vs. matched threshold sqrt(20) (bound <= 0.05)
    vs. likelihood ratio L_t at threshold 20 (bound <= 0.05), verifying 100% pathwise agreement
    between W_t >= sqrt(20) and L_t >= 20 across all trials and rounds (ChatGPT Review X, P12).
    """
    thr_lr = 1.0 / alpha
    log_thr_20 = math.log(thr_lr)
    log_thr_sqrt20 = 0.5 * log_thr_20
    cells: list[dict[str, Any]] = []
    for batch in batches:
        for drift in drifts:
            seed = 71000 + 10 * int(batch) + int(drift > 0.0)
            rng = np.random.default_rng(seed)
            p = np.full(n_trials, 0.72, dtype=float)
            log_w = np.zeros(n_trials, dtype=float)
            lr = np.ones(n_trials, dtype=float)
            obs = np.zeros(n_trials, dtype=float)
            cross_20 = np.full(n_trials, horizon + 1, dtype=int)
            cross_sqrt20 = np.full(n_trials, horizon + 1, dtype=int)
            cross_lr20 = np.full(n_trials, horizon + 1, dtype=int)
            step_indicator_mismatches = 0

            for t in range(1, horizon + 1):
                k = rng.binomial(batch, p - drift)
                q = p - 0.10
                log_w += 0.5 * (k * np.log(q / p) + (batch - k) * np.log((1.0 - q) / (1.0 - p)))
                lr *= ((q / p) ** k) * (((1.0 - q) / (1.0 - p)) ** (batch - k))
                hit_sqrt20_now = log_w >= log_thr_sqrt20
                hit_lr20_now = lr >= thr_lr
                if not np.array_equal(hit_sqrt20_now, hit_lr20_now):
                    # Check if any mismatch exceeds machine floating rounding
                    diff_idx = np.where(hit_sqrt20_now != hit_lr20_now)[0]
                    for idx in diff_idx:
                        if abs(float(log_w[idx]) - log_thr_sqrt20) > 1e-12:
                            step_indicator_mismatches += 1
                cross_20[(cross_20 > horizon) & (log_w >= log_thr_20)] = t
                cross_sqrt20[(cross_sqrt20 > horizon) & hit_sqrt20_now] = t
                cross_lr20[(cross_lr20 > horizon) & hit_lr20_now] = t
                obs += k
                p = np.clip(0.70 + 0.08 * math.sin(0.07 * t) + 0.12 * (obs / (batch * t) - 0.70), 0.50, 0.88)

            assert step_indicator_mismatches == 0
            n_cross_20 = int(np.sum(cross_20 <= horizon))
            n_cross_sqrt20 = int(np.sum(cross_sqrt20 <= horizon))
            n_cross_lr20 = int(np.sum(cross_lr20 <= horizon))
            assert n_cross_sqrt20 == n_cross_lr20
            cells.append(
                {
                    "batch_items_per_round": int(batch),
                    "horizon_rounds": int(horizon),
                    "total_items_per_trial": int(batch * horizon),
                    "drift_delta": float(drift),
                    "n_trials": int(n_trials),
                    "seed": int(seed),
                    "crossings_at_20": n_cross_20,
                    "rate_at_20": float(n_cross_20 / float(n_trials)),
                    "median_round_at_20": float(np.median(cross_20[cross_20 <= horizon])) if n_cross_20 else None,
                    "crossings_at_sqrt20": n_cross_sqrt20,
                    "rate_at_sqrt20": float(n_cross_sqrt20 / float(n_trials)),
                    "median_round_at_sqrt20": float(np.median(cross_sqrt20[cross_sqrt20 <= horizon])) if n_cross_sqrt20 else None,
                    "crossings_lr_at_20": n_cross_lr20,
                    "pathwise_sqrt20_vs_lr20_mismatches": int(step_indicator_mismatches),
                }
            )
    return {
        "alpha": float(alpha),
        "threshold_unmatched": float(thr_lr),
        "threshold_matched_hellinger": float(math.sqrt(thr_lr)),
        "unmatched_population_bound": float(alpha * alpha),
        "matched_population_bound": float(alpha),
        "cells": cells,
    }


def fca_chu_space_audit() -> dict[str, Any]:
    """Audit FCA concept-extent lattice invariance under internal probes vs. external probe refinement."""
    # 6 candidate scientific models/artifacts x 4 internal proxy probes (E0)
    # Artifacts A0 (genuine physical law) and A1 (plausible coherent fantasy) have IDENTICAL E0 rows!
    artifacts = ["A0_TrueLaw", "A1_Fantasy", "A2_Overfit", "A3_Partial", "A4_Degenerate", "A5_Baseline"]
    base_probes = {
        "E_style": [1, 1, 1, 1, 0, 1],
        "E_peer": [1, 1, 1, 0, 0, 1],
        "E_pub_acc": [1, 1, 1, 1, 1, 0],
        "E_mdl": [1, 1, 0, 1, 0, 1],
    }

    def closed_extents(probe_dict: dict[str, list[int]]) -> set[frozenset[int]]:
        keys = list(probe_dict.keys())
        extents: set[frozenset[int]] = set()
        n_a = len(artifacts)
        for mask in range(1 << len(keys)):
            subset = [keys[j] for j in range(len(keys)) if (mask >> j) & 1]
            ext = frozenset(
                i for i in range(n_a) if all(probe_dict[k][i] == 1 for k in subset)
            )
            extents.add(ext)
        return extents

    def equiv_classes(probe_dict: dict[str, list[int]]) -> list[list[str]]:
        keys = sorted(probe_dict.keys())
        groups: dict[tuple[int, ...], list[str]] = {}
        for i, name in enumerate(artifacts):
            sig = tuple(probe_dict[k][i] for k in keys)
            groups.setdefault(sig, []).append(name)
        return list(groups.values())

    ext_base = closed_extents(base_probes)
    cls_base = equiv_classes(base_probes)

    # Add 2 redundant internal probes: conjunction of (E_peer AND E_mdl) and exact clone of E_style
    with_internal = dict(base_probes)
    with_internal["E_int_conj"] = [
        base_probes["E_peer"][i] & base_probes["E_mdl"][i] for i in range(len(artifacts))
    ]
    with_internal["E_int_clone"] = list(base_probes["E_style"])
    ext_internal = closed_extents(with_internal)
    cls_internal = equiv_classes(with_internal)

    # Add 1 discriminating external empirical probe separating A0_TrueLaw (1) from A1_Fantasy (0)
    with_external = dict(base_probes)
    with_external["E_ext_experiment"] = [1, 0, 0, 1, 0, 0]
    ext_external = closed_extents(with_external)
    cls_external = equiv_classes(with_external)

    return {
        "artifacts": artifacts,
        "base_probe_count": len(base_probes),
        "base_extent_count": len(ext_base),
        "base_equiv_class_count": len(cls_base),
        "base_equiv_classes": cls_base,
        "after_internal_probe_count": len(with_internal),
        "after_internal_extent_count": len(ext_internal),
        "after_internal_equiv_class_count": len(cls_internal),
        "internal_lattice_invariant": bool(ext_internal == ext_base),
        "after_external_probe_count": len(with_external),
        "after_external_extent_count": len(ext_external),
        "after_external_equiv_class_count": len(cls_external),
        "after_external_equiv_classes": cls_external,
        "external_strictly_refines": bool(ext_base < ext_external),
        "new_extents_added": len(ext_external - ext_base),
    }
