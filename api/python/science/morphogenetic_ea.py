"""Reusable Python Engine for Wave 6 Paper P21:
Morphogenetic Seed-Cell Evolutionary Algorithms: Practical Generative Compression,
Noisy Developmental Rollout, and Open-Environment Adaptation (ADR 0247).

Core components (strictly faithful to `Noetarium.Field.MorphogeneticEA`):
  1. `solve_adaptive_training_stopping_dp(rho, horizon, reward_grid)`:
     Exact finite-horizon Bellman DP `V(j, t)` across environmental shift risk `rho`,
     returning optimal value surface, continuation surface, greedy stopping policy,
     exact expected stopping time `t*(rho)`, analytical fixed-horizon baselines, and
     Monte Carlo rollout verification.
  2. Analytical & structural primitives mirroring the Lean 4 theorems:
     - `evaluate_mdl_erasure_hazard`: unactivated-branch MDL erasure & phase boundary
       `rho* = beta * L_1`.
     - `MembraneSchedule`: undifferentiated scalar attenuation vs. separated two-gate
       membrane `(alpha_cue, alpha_noise)` with exact SNR gain `alpha_cue / alpha_noise`.
     - `IPWPruningAuditor`: randomized inverse-probability-weighted pruning audit
       (`q > 0`, weight `1 / q`) eliminating silent deterministic pruning bias.
  3. Full-cost-accounted Black-Box Evolutionary Solvers (`CostModel`, `CostLedger`,
     `MorphogeneticTask`):
     - `MorphogeneticEA`: `Reduce` with cue-branch plasticity guard, `Vary` in compressed
       seed space, `Cultivate` with separated cue-admission vs. noise-buffering membrane +
       adaptive stopping DP `V(j, t)` + randomized unbiased IPW pruning audits, and
       `Pareto Evaluate` charging full bit, trace, and reduction costs.
     - `GroupedDirectMutationEA`: strong module-grouped direct-phenotype baseline with
       zero reduction or developmental rollout overhead.
     - `OneWayDevelopmentalHybrID`: HybrID-style one-way indirect-to-direct transition
       with scalar membrane and no reverse `Reduce(P -> Z)` compression loop.
     - `NaiveMDLCompressionEA`: DreamCoder-style wake-sleep compression under static
       epoch-1 MDL without a cue-branch plasticity guard and with zero-audit pruning.
     - `StaticUnmodifiedEA`: flat point-mutation direct evolutionary algorithm.

Zero target peeking: every evolutionary solver optimizes phenotypes purely from
black-box scalar fitness evaluations `task.fitness(P, cue)`. During Epoch 1 (`c0`),
NO solver may inspect `task.dormant_motif_delta`, `task.dormant_group_shifts`, or
`task.target_c1`. When an explicit `PublicPrecursorObservation` is supplied in the
equal-input observable-cue regime, the exact same pre-generated noisy observation
packet is provided to EVERY solver under identical billing.
"""

from __future__ import annotations

from collections import Counter
from dataclasses import dataclass, field
from fractions import Fraction
from itertools import product
import math
import os
import pathlib
import random
import statistics
from typing import Any, Literal, Sequence


# =============================================================================
# 1. Exact Shift-Dependent Adaptive Stopping DP: V(j, t)
# =============================================================================


@dataclass(frozen=True)
class StoppingDPResult:
    """Exact solution of the finite-horizon adaptive training stopping DP `V(j, t)`."""

    rho: float
    horizon: int
    reward_grid: tuple[float, ...]
    shift_value: float
    transition_matrix: tuple[tuple[float, ...], ...]
    V: tuple[tuple[float, ...], ...]
    continuation: tuple[tuple[float, ...], ...]
    stop_policy: tuple[tuple[bool, ...], ...]
    stopping_threshold_by_t: tuple[int, ...]
    expected_value_from_start: float
    exact_expected_stopping_time: float
    exact_commit_probability: float
    fixed_horizon_values: tuple[float, ...]
    best_fixed_horizon: int
    best_fixed_horizon_value: float

    def should_stop(self, j: int, t: int) -> bool:
        """Return True iff the Bellman-optimal policy commits immediately at `(j, t)`."""
        m = len(self.reward_grid) - 1
        jj = max(0, min(m, int(j)))
        tt = max(0, min(self.horizon, int(t)))
        if tt >= self.horizon:
            return True
        return self.stop_policy[jj][tt]

    def simulate_rollouts(
        self,
        n_rollouts: int,
        rng: random.Random,
        fixed_horizon: int | None = None,
        start_state: int = 0,
    ) -> dict[str, float]:
        """Run Monte Carlo rollouts on the exact hidden-matching Markov chain.

        If `fixed_horizon is None`, executes the Bellman-optimal DP policy `stop_policy`.
        Otherwise commits at deterministic step `fixed_horizon` (unless shifted earlier).
        """
        m = len(self.reward_grid) - 1
        total_payoff = 0.0
        total_payoff_sq = 0.0
        total_steps = 0.0
        total_steps_sq = 0.0
        committed_count = 0

        cum_rows: list[list[float]] = []
        for row in self.transition_matrix:
            acc = 0.0
            c_row = []
            for p in row:
                acc += p
                c_row.append(acc)
            if c_row:
                c_row[-1] = 1.0
            cum_rows.append(c_row)

        for _ in range(n_rollouts):
            j = start_state
            t = 0
            payoff = self.shift_value
            while True:
                if fixed_horizon is None:
                    stop_now = (t >= self.horizon) or self.stop_policy[j][t]
                else:
                    stop_now = t >= min(self.horizon, fixed_horizon)
                if stop_now:
                    payoff = self.reward_grid[j]
                    committed_count += 1
                    break
                t += 1
                if rng.random() < self.rho:
                    payoff = self.shift_value
                    break
                u = rng.random()
                c_row = cum_rows[j]
                nxt = m
                for idx, thresh in enumerate(c_row):
                    if u <= thresh:
                        nxt = idx
                        break
                j = nxt

            total_payoff += payoff
            total_payoff_sq += payoff * payoff
            total_steps += t
            total_steps_sq += t * t

        n = max(1, n_rollouts)
        mean_payoff = total_payoff / n
        var_payoff = max(0.0, total_payoff_sq / n - mean_payoff * mean_payoff)
        se_payoff = math.sqrt(var_payoff / n)
        mean_steps = total_steps / n
        var_steps = max(0.0, total_steps_sq / n - mean_steps * mean_steps)
        se_steps = math.sqrt(var_steps / n)
        return {
            "n_rollouts": float(n_rollouts),
            "mean_payoff": mean_payoff,
            "se_payoff": se_payoff,
            "mean_stopping_time": mean_steps,
            "se_stopping_time": se_steps,
            "commit_rate": committed_count / n,
        }


def build_hidden_matching_transition(
    num_features: int, step_efficiency: float = 1.0
) -> list[list[float]]:
    """Build the canonical hidden-matching Markov kernel over match states `j in 0..M`.

    At match count `j < M`, probing a feature matches a new hidden locus with probability
    `step_efficiency * (M - j) / M` and remains at `j` otherwise; `j = M` is absorbing.
    """
    if num_features < 1:
        raise ValueError("num_features must be >= 1")
    if not (0.0 < step_efficiency <= 1.0):
        raise ValueError("step_efficiency must be in (0, 1]")
    size = num_features + 1
    mat = [[0.0] * size for _ in range(size)]
    for j in range(num_features):
        p_up = step_efficiency * (num_features - j) / float(num_features)
        mat[j][j + 1] = p_up
        mat[j][j] = 1.0 - p_up
    mat[num_features][num_features] = 1.0
    return mat


def solve_adaptive_training_stopping_dp(
    rho: float,
    horizon: int,
    reward_grid: Sequence[float],
    transition_matrix: Sequence[Sequence[float]] | None = None,
    shift_value: float = 0.0,
) -> StoppingDPResult:
    """Solve the exact finite-horizon shift-dependent adaptive stopping DP `V(j, t)`.

    Bellman recursion (mirroring `Noetarium.Field.MorphogeneticEA.dpVal`):
        V(j, T) = reward_grid[j]
        V(j, t) = max(reward_grid[j], (1 - rho) * E[V(j', t + 1) | j] + rho * shift_value)
    """
    if not (0.0 <= rho <= 1.0):
        raise ValueError(f"rho must lie in [0, 1], got {rho}")
    if horizon < 1:
        raise ValueError(f"horizon must be >= 1, got {horizon}")
    n_states = len(reward_grid)
    if n_states < 2:
        raise ValueError("reward_grid must contain at least 2 states")

    rewards = tuple(float(r) for r in reward_grid)
    if transition_matrix is None:
        trans = build_hidden_matching_transition(n_states - 1)
    else:
        trans = [[float(x) for x in row] for row in transition_matrix]
        if len(trans) != n_states or any(len(row) != n_states for row in trans):
            raise ValueError("transition_matrix shape must match len(reward_grid)")
        for row in trans:
            if any(p < -1e-12 for p in row) or abs(sum(row) - 1.0) > 1e-6:
                raise ValueError("transition_matrix rows must be nonnegative and sum to 1")

    V = [[0.0] * (horizon + 1) for _ in range(n_states)]
    Q = [[0.0] * horizon for _ in range(n_states)]
    stop = [[False] * (horizon + 1) for _ in range(n_states)]

    for j in range(n_states):
        V[j][horizon] = rewards[j]
        stop[j][horizon] = True

    for t in range(horizon - 1, -1, -1):
        for j in range(n_states):
            exp_next = sum(trans[j][j2] * V[j2][t + 1] for j2 in range(n_states))
            cont = (1.0 - rho) * exp_next + rho * shift_value
            Q[j][t] = cont
            if cont <= rewards[j] + 1e-12:
                stop[j][t] = True
                V[j][t] = rewards[j]
            else:
                stop[j][t] = False
                V[j][t] = cont

    thresholds: list[int] = []
    for t in range(horizon + 1):
        th = n_states
        for j in range(n_states):
            if stop[j][t]:
                th = j
                break
        thresholds.append(th)

    e_tau = [[0.0] * (horizon + 1) for _ in range(n_states)]
    p_commit = [[0.0] * (horizon + 1) for _ in range(n_states)]
    for j in range(n_states):
        e_tau[j][horizon] = 0.0
        p_commit[j][horizon] = 1.0

    for t in range(horizon - 1, -1, -1):
        for j in range(n_states):
            if stop[j][t]:
                e_tau[j][t] = 0.0
                p_commit[j][t] = 1.0
            else:
                e_tau[j][t] = 1.0 + (1.0 - rho) * sum(
                    trans[j][j2] * e_tau[j2][t + 1] for j2 in range(n_states)
                )
                p_commit[j][t] = (1.0 - rho) * sum(
                    trans[j][j2] * p_commit[j2][t + 1] for j2 in range(n_states)
                )

    dist = [0.0] * n_states
    dist[0] = 1.0
    fixed_vals: list[float] = []
    surv = 1.0
    for _t_fix in range(horizon + 1):
        exp_r = sum(dist[j] * rewards[j] for j in range(n_states))
        fixed_vals.append(surv * exp_r + (1.0 - surv) * shift_value)
        nxt_dist = [0.0] * n_states
        for j in range(n_states):
            if dist[j] > 0.0:
                for j2 in range(n_states):
                    nxt_dist[j2] += dist[j] * trans[j][j2]
        dist = nxt_dist
        surv *= (1.0 - rho)

    best_t_fix = max(range(horizon + 1), key=lambda k: fixed_vals[k])
    return StoppingDPResult(
        rho=float(rho),
        horizon=horizon,
        reward_grid=rewards,
        shift_value=float(shift_value),
        transition_matrix=tuple(tuple(row) for row in trans),
        V=tuple(tuple(row) for row in V),
        continuation=tuple(tuple(row) for row in Q),
        stop_policy=tuple(tuple(row) for row in stop),
        stopping_threshold_by_t=tuple(thresholds),
        expected_value_from_start=V[0][0],
        exact_expected_stopping_time=e_tau[0][0],
        exact_commit_probability=p_commit[0][0],
        fixed_horizon_values=tuple(fixed_vals),
        best_fixed_horizon=best_t_fix,
        best_fixed_horizon_value=fixed_vals[best_t_fix],
    )


# =============================================================================
# 2. Analytical Structural Primitives (MDL Hazard, Separated Membrane, IPW Audit)
# =============================================================================


def evaluate_mdl_erasure_hazard(
    base_len: float,
    dormant_len: float,
    beta: float,
    rho: float,
) -> dict[str, Any]:
    """Evaluate exact epoch-1 vs. shift-aware MDL objectives for a cue-branched seed.

    Mirrors `naive_mdl_prefers_erasing_dormant_branch`,
    `naive_mdl_erases_dormant_cue_branch`, and `shift_aware_mdl_preserves_dormant_branch`.
    """
    epoch1_mdl_guarded = beta * (base_len + dormant_len)
    epoch1_mdl_pruned = beta * base_len
    shift_mdl_guarded = beta * (base_len + dormant_len)
    shift_mdl_pruned = rho * 1.0 + beta * base_len
    rho_star = beta * dormant_len
    return {
        "base_len": float(base_len),
        "dormant_len": float(dormant_len),
        "beta": float(beta),
        "rho": float(rho),
        "rho_star_phase_boundary": float(rho_star),
        "epoch1_mdl_guarded": float(epoch1_mdl_guarded),
        "epoch1_mdl_pruned": float(epoch1_mdl_pruned),
        "naive_mdl_erases_dormant": bool(epoch1_mdl_pruned < epoch1_mdl_guarded),
        "epoch2_loss_guarded": 0.0,
        "epoch2_loss_pruned": 1.0,
        "shift_mdl_guarded": float(shift_mdl_guarded),
        "shift_mdl_pruned": float(shift_mdl_pruned),
        "shift_aware_preserves_dormant": bool(shift_mdl_guarded < shift_mdl_pruned),
    }


@dataclass(frozen=True)
class MembraneSchedule:
    """Developmental membrane separating cue information admission from damage buffering.

    - `mode == "scalar"`: undifferentiated attenuation `alpha_cue == alpha_noise == alpha`
      (exact SNR gain = 1.0 for every alpha > 0).
    - `mode == "typed"`: separated two-gate membrane `(alpha_cue, alpha_noise)` with
      `0 < alpha_noise < alpha_cue`, yielding exact SNR amplification `alpha_cue / alpha_noise`.
    """

    mode: Literal["scalar", "typed"]
    alpha_cue: float
    alpha_noise: float

    def __post_init__(self) -> None:
        if not (0.0 < self.alpha_cue <= 1.0 and 0.0 < self.alpha_noise <= 1.0):
            raise ValueError("membrane gains must lie in (0, 1]")
        if self.mode == "scalar" and abs(self.alpha_cue - self.alpha_noise) > 1e-12:
            raise ValueError("scalar membrane requires alpha_cue == alpha_noise")

    def snr_gain_factor(self) -> float:
        """Return exact single-stage SNR amplification factor `alpha_cue / alpha_noise`."""
        return self.alpha_cue / self.alpha_noise

    def output_snr(self, g_sig: float, g_noise: float) -> float:
        """Compute exact post-membrane channel SNR `(alpha_cue * g_sig) / (alpha_noise * g_noise)`."""
        return (self.alpha_cue * g_sig) / (self.alpha_noise * g_noise)

    def multistage_snr(self, g_sig: float, g_noise: float, stages: int) -> float:
        """Compute `stages`-step cascaded SNR `(alpha_cue^n * g_sig) / (alpha_noise^n * g_noise)`."""
        return ((self.alpha_cue ** stages) * g_sig) / ((self.alpha_noise ** stages) * g_noise)

    def cue_decoding_probability(self, g_sig: float, g_noise: float) -> float:
        """Probability that a developmental cue probe decodes a latent branch allele cleanly."""
        snr = self.output_snr(g_sig, g_noise)
        return snr / (snr + 0.45)

    def noise_corruption_probability(self, g_noise: float) -> float:
        """Initial per-locus expression disturbance driven by admitted noise `alpha_noise * g_noise`."""
        return min(0.42, 0.20 * self.alpha_noise * g_noise)

    def canalization_repair_probability(self, g_noise: float) -> float:
        """Per-step homeostatic repair rate toward the seed's own attractor under buffered noise."""
        admitted_noise = self.alpha_noise * g_noise
        return max(0.25, min(0.92, 0.90 / (1.0 + 1.5 * admitted_noise)))


@dataclass
class IPWPruningAuditor:
    """Randomized inverse-probability-weighted (IPW) auditor for early-pruned rollouts.

    Mirrors `randomized_pruning_audit_unbiased`, `ipw_audit_variance_exact`,
    `population_ipw_audit_unbiased`, and `deterministic_zero_audit_silent_bias`.

    Enforces probability bounds `0 <= audit_prob <= 1` on construction and strict
    `0 < audit_prob <= 1` whenever inverse-probability weighting `1 / q` is invoked.

    Stopping-validity semantics (Review IX / v5):
      - Under a pre-committed fixed denominator (`fixed_batch_size is not None`),
        `sum_ipw_estimates / fixed_batch_size` is an EXACT unbiased estimator of
        `E[sum_{i <= min(tau, N)} Y_i] / N` (and of the exact batch mean when all `N`
        slots are drawn from a pre-reserved audit escrow!).
      - Under budget-dependent sequential stopping (`fixed_batch_size is None`), the
        stopping-valid unbiased martingale estimator is the Horvitz-Thompson **sum**
        `stopping_valid_ipw_sum = sum_ipw_estimates` satisfying `E[sum_ipw] == E[sum_true]`
        by Doob's Optional Stopping Theorem for predictable `q_i > 0`, whereas the
        per-run stopped ratio `sum_ipw / tau` is explicitly labeled descriptive only
        (e.g., yielding `1.25` vs `1.0` on the 2-coin stopped counterexample).
    """

    audit_prob: float
    pruned_count: int = 0
    audited_count: int = 0
    sum_true_pruned: float = 0.0
    sum_ipw_estimates: float = 0.0
    sum_proxy_estimates: float = 0.0
    rescued_count: int = 0
    has_offline_truth: bool = False
    fixed_batch_size: int | None = None
    sampling_design: str = "budget_stopped"

    def __post_init__(self) -> None:
        if math.isnan(self.audit_prob) or not (0.0 <= self.audit_prob <= 1.0):
            raise ValueError(
                f"IPWPruningAuditor audit_prob q must satisfy 0 <= q <= 1, got {self.audit_prob}"
            )
        if self.fixed_batch_size is not None:
            if self.fixed_batch_size < 1:
                raise ValueError(f"fixed_batch_size must be >= 1, got {self.fixed_batch_size}")
            if self.sampling_design == "budget_stopped":
                self.sampling_design = "fixed_denominator"

    def ipw_weight(self) -> float:
        """Return exact IPW weight `1 / q`, requiring strictly `0 < q <= 1`."""
        if not (0.0 < self.audit_prob <= 1.0):
            raise ValueError(
                f"IPW weight 1/q requires strictly 0 < q <= 1, got q={self.audit_prob}"
            )
        return 1.0 / self.audit_prob

    def record_pruned(
        self,
        true_value: float,
        proxy_value: float,
        rng: random.Random,
        rescue_threshold: float | None = None,
    ) -> tuple[bool, float]:
        """Record an early-pruned rollout in an offline/Monte Carlo audit where ground truth is given."""
        self.pruned_count += 1
        self.sum_true_pruned += true_value
        self.sum_proxy_estimates += proxy_value
        self.has_offline_truth = True
        if self.audit_prob > 0.0 and rng.random() < self.audit_prob:
            self.audited_count += 1
            est = true_value * self.ipw_weight()
            self.sum_ipw_estimates += est
            if rescue_threshold is not None and true_value > rescue_threshold:
                self.rescued_count += 1
            return True, est
        return False, 0.0

    def record_audited(
        self,
        true_value: float,
        proxy_value: float,
        rescue_threshold: float | None = None,
    ) -> float:
        """Record a solver-metered audited pruned rollout (`0 < q <= 1`)."""
        w = self.ipw_weight()
        self.pruned_count += 1
        self.audited_count += 1
        self.sum_proxy_estimates += proxy_value
        est = true_value * w
        self.sum_ipw_estimates += est
        if rescue_threshold is not None and true_value > rescue_threshold:
            self.rescued_count += 1
        return est

    def record_unaudited(self, proxy_value: float) -> None:
        """Record an unaudited pruned rollout without making any shadow fitness call."""
        self.pruned_count += 1
        self.sum_proxy_estimates += proxy_value

    def summary(self) -> dict[str, float]:
        """Return audit telemetry with stopping-valid sum / fixed-denominator estimators."""
        fixed_n = self.fixed_batch_size
        if self.pruned_count == 0:
            return {
                "audit_prob": float(self.audit_prob),
                "pruned_count": 0.0,
                "audited_count": 0.0,
                "rescued_count": 0.0,
                "true_pruned_mean": 0.0,
                "ipw_estimated_mean": 0.0,
                "stopping_valid_ipw_sum": 0.0,
                "stopping_valid_fixed_denom_mean": 0.0,
                "fixed_denominator_used": float(fixed_n) if fixed_n is not None else 0.0,
                "stopped_ratio_descriptive_only": 0.0 if fixed_n is not None else 1.0,
                "ipw_bias": 0.0,
                "ipw_abs_error": 0.0,
                "deterministic_proxy_mean": 0.0,
                "deterministic_proxy_bias": 0.0,
                "deterministic_zero_audit_bias": 0.0,
                "offline_truth_evaluated": 1.0 if self.has_offline_truth else 0.0,
            }
        denom = float(fixed_n) if fixed_n is not None else float(self.pruned_count)
        proxy_mean = self.sum_proxy_estimates / float(self.pruned_count)
        ipw_sum = self.sum_ipw_estimates if self.audit_prob > 0.0 else 0.0
        ipw_mean = (ipw_sum / denom) if self.audit_prob > 0.0 else 0.0
        if self.has_offline_truth:
            true_mean = self.sum_true_pruned / denom
            ipw_bias = ipw_mean - true_mean
            proxy_bias = proxy_mean - (self.sum_true_pruned / float(self.pruned_count))
            zero_bias = -(self.sum_true_pruned / float(self.pruned_count))
        else:
            true_mean = float("nan")
            ipw_bias = float("nan")
            proxy_bias = float("nan")
            zero_bias = float("nan")
        return {
            "audit_prob": float(self.audit_prob),
            "pruned_count": float(self.pruned_count),
            "audited_count": float(self.audited_count),
            "rescued_count": float(self.rescued_count),
            "true_pruned_mean": float(true_mean),
            "ipw_estimated_mean": float(ipw_mean),
            "stopping_valid_ipw_sum": float(ipw_sum),
            "stopping_valid_fixed_denom_mean": float(ipw_sum / float(fixed_n)) if fixed_n is not None else float("nan"),
            "fixed_denominator_used": float(fixed_n) if fixed_n is not None else 0.0,
            "stopped_ratio_descriptive_only": 0.0 if fixed_n is not None else 1.0,
            "ipw_bias": float(ipw_bias),
            "ipw_abs_error": float(abs(ipw_bias)) if self.has_offline_truth else float("nan"),
            "deterministic_proxy_mean": float(proxy_mean),
            "deterministic_proxy_bias": float(proxy_bias),
            "deterministic_zero_audit_bias": float(zero_bias),
            "offline_truth_evaluated": 1.0 if self.has_offline_truth else 0.0,
        }


def verify_ipw_stopping_vs_fixed_batch_audit() -> dict[str, Any]:
    """Exact two-coin regression test contrasting naive stopped ratio (`1.25 != 1.0`)
    against stopping-valid martingale sums (`1.5 == 1.5`), fixed-denominator averages
    (`0.75 == 0.75`), pre-reserved fixed-batch averages (`1.0 == 1.0`), and pooled
    ratio-of-expectations (`1.5 / 1.5 = 1.0`) (Review IX P21).
    """
    naive_stopped_means: list[float] = []
    stopping_valid_sums: list[float] = []
    true_stopped_sums: list[float] = []
    fixed_denom_stopped_means: list[float] = []
    fixed_denom_true_means: list[float] = []
    stopped_taus: list[float] = []

    for coin in product([False, True], repeat=2):
        # 1. Naive data-dependent stopped ratio (no fixed denominator)
        aud_naive = IPWPruningAuditor(0.5)
        aud_fixed_den = IPWPruningAuditor(0.5, fixed_batch_size=2, sampling_design="fixed_denominator")
        true_sum = 0.0
        for flag in coin:
            true_sum += 1.0
            if flag:
                aud_naive.record_audited(1.0, 0.0)
                aud_fixed_den.record_audited(1.0, 0.0)
                break
            aud_naive.record_unaudited(0.0)
            aud_fixed_den.record_unaudited(0.0)
        s_naive = aud_naive.summary()
        s_fd = aud_fixed_den.summary()
        naive_stopped_means.append(s_naive["ipw_estimated_mean"])
        stopping_valid_sums.append(s_naive["stopping_valid_ipw_sum"])
        true_stopped_sums.append(true_sum)
        fixed_denom_stopped_means.append(s_fd["ipw_estimated_mean"])
        fixed_denom_true_means.append(true_sum / 2.0)
        stopped_taus.append(s_naive["pruned_count"])

    # 2. Pre-reserved fixed-size batch (N_fixed = 2, budget escrowed before drawing coins)
    fixed_batch_means: list[float] = []
    for coin in product([False, True], repeat=2):
        aud_fb = IPWPruningAuditor(0.5, fixed_batch_size=2, sampling_design="fixed_batch")
        for flag in coin:
            if flag:
                aud_fb.record_audited(1.0, 0.0)
            else:
                aud_fb.record_unaudited(0.0)
        fixed_batch_means.append(aud_fb.summary()["ipw_estimated_mean"])

    pooled_ratio = sum(stopping_valid_sums) / sum(stopped_taus)
    return {
        "target_value": 1.0,
        "naive_stopped_ratio_values": naive_stopped_means,
        "naive_stopped_ratio_expectation": statistics.mean(naive_stopped_means),
        "naive_stopped_ratio_bias": statistics.mean(naive_stopped_means) - 1.0,
        "stopping_valid_sum_values": stopping_valid_sums,
        "stopping_valid_sum_expectation": statistics.mean(stopping_valid_sums),
        "true_stopped_sum_expectation": statistics.mean(true_stopped_sums),
        "stopping_valid_sum_bias": statistics.mean(stopping_valid_sums) - statistics.mean(true_stopped_sums),
        "fixed_denominator_stopped_values": fixed_denom_stopped_means,
        "fixed_denominator_stopped_expectation": statistics.mean(fixed_denom_stopped_means),
        "fixed_denominator_true_expectation": statistics.mean(fixed_denom_true_means),
        "fixed_denominator_stopped_bias": statistics.mean(fixed_denom_stopped_means) - statistics.mean(fixed_denom_true_means),
        "prereserved_fixed_batch_values": fixed_batch_means,
        "prereserved_fixed_batch_expectation": statistics.mean(fixed_batch_means),
        "prereserved_fixed_batch_bias": statistics.mean(fixed_batch_means) - 1.0,
        "pooled_ratio_of_expectations": pooled_ratio,
        "all_stopping_valid_estimators_exact_zero_bias": bool(
            abs(statistics.mean(stopping_valid_sums) - statistics.mean(true_stopped_sums)) < 1e-12
            and abs(statistics.mean(fixed_denom_stopped_means) - statistics.mean(fixed_denom_true_means)) < 1e-12
            and abs(statistics.mean(fixed_batch_means) - 1.0) < 1e-12
            and abs(pooled_ratio - 1.0) < 1e-12
        ),
    }


def compute_shift_transform_prior_baseline(
    tasks: Sequence[MorphogeneticTask] | None = None,
) -> dict[str, Any]:
    """Compute exact transform-prior locus prediction rate vs. uniform 25% chance (Review IX P21).

    Enumerates all `3^5 * 4^4 = 62,208` `(dormant_motif_delta, dormant_group_shifts)` tuples
    under the task generator's `>= 78%` locus-change filter (`int(0.78 * 40) = 31` changed loci),
    yielding exactly `25,053` accepted transforms where a constant `+1 mod 4` increment hits
    `143,700 / 501,060 = 2395 / 8351 = 28.6792%` of loci in expectation (vs. `25.0%` uniform
    absolute-symbol guessing). Explicitly documents that constant-increment prediction
    requires knowledge of `target_c0` (the current target).
    """
    delta_counts: Counter[int] = Counter()
    for motif in product((1, 2, 3), repeat=5):
        for offsets in product(range(4), repeat=4):
            counts = Counter((x + y) % 4 for x in motif for y in offsets)
            if 2 * (20 - counts[0]) >= int(0.78 * 40):
                delta_counts.update(counts)
    total_slots = sum(delta_counts.values())
    n_accepted = total_slots // 20
    exact_plus1_frac = Fraction(delta_counts[1], total_slots)
    out: dict[str, Any] = {
        "uniform_absolute_chance_baseline": 0.25,
        "total_enumerated_tuples": 3**5 * 4**4,
        "accepted_transform_tuples": int(n_accepted),
        "delta_histogram_per_20_unique_pairs": {str(k): int(delta_counts[k]) for k in range(4)},
        "constant_plus1_increment_exact_fraction": f"{exact_plus1_frac.numerator}/{exact_plus1_frac.denominator}",
        "constant_plus1_increment_expected_rate": float(exact_plus1_frac),
        "requires_access_to_current_target_c0": True,
    }
    if tasks is not None and len(tasks) > 0:
        emp_rates = [
            sum(1 for a, b in zip(t.target_c1, t.target_c0) if (a - b) % t.alphabet == 1) / float(t.dim)
            for t in tasks
        ]
        out["empirical_constant_plus1_rate_on_tasks"] = float(statistics.mean(emp_rates))
        out["n_tasks_evaluated"] = len(tasks)
    return out


# =============================================================================
# 3. Multi-Scale Combinatorial / Program / Controller Synthesis Domain
# =============================================================================


@dataclass(frozen=True)
class CostModel:
    """Unified all-in compute, bit-transmission, and reduction cost accounting model.

    Every solver draws strictly from the same `total_budget`.
    """

    alphabet_bits: float = 2.0            # log2(4) = 2 bits/allele (80 bits per 40-gene phenotype)
    phenotype_eval_cost: float = 1.0      # 1 full black-box phenotype evaluation
    reduce_pass_cost: float = 3.2         # Reduce(P -> Z) compression & motif inference pass
    cultivate_step_cost: float = 0.18     # per developmental canalization step
    typed_membrane_overhead: float = 0.12 # two-gate cue/noise filtering cost per rollout
    scalar_membrane_overhead: float = 0.05
    dp_lookup_overhead: float = 0.04      # adaptive stopping DP overhead per rollout
    direct_mutation_overhead: float = 0.015
    bit_storage_cost_per_eval: float = 1.0 / 640.0


@dataclass
class CostLedger:
    """Tracks every bit, trace, reduction, cultivation, audit, and evaluation cost."""

    total_budget: float
    spent_eval: float = 0.0
    spent_reduce: float = 0.0
    spent_cultivate: float = 0.0
    spent_audit: float = 0.0
    spent_bits_trace: float = 0.0
    phenotype_evals: int = 0
    reduce_calls: int = 0
    cultivate_steps: int = 0
    total_bits_processed: float = 0.0

    @property
    def spent_total(self) -> float:
        return (
            self.spent_eval
            + self.spent_reduce
            + self.spent_cultivate
            + self.spent_audit
            + self.spent_bits_trace
        )

    @property
    def remaining(self) -> float:
        return max(0.0, self.total_budget - self.spent_total)

    def can_afford(self, cost: float) -> bool:
        return self.spent_total + cost <= self.total_budget + 1e-9

    def charge(
        self,
        category: Literal["eval", "reduce", "cultivate", "audit", "bits"],
        amount: float,
        bits: float = 0.0,
        eval_inc: int = 0,
        reduce_inc: int = 0,
        cultivate_inc: int = 0,
    ) -> bool:
        if not self.can_afford(amount):
            return False
        if category == "eval":
            self.spent_eval += amount
        elif category == "reduce":
            self.spent_reduce += amount
        elif category == "cultivate":
            self.spent_cultivate += amount
        elif category == "audit":
            self.spent_audit += amount
        else:
            self.spent_bits_trace += amount
        self.total_bits_processed += bits
        self.phenotype_evals += eval_inc
        self.reduce_calls += reduce_inc
        self.cultivate_steps += cultivate_inc
        return True


class MeteredObjective:
    """Single strictly metered fitness interface enforcing `actual_calls == recorded_evals <= budget`.

    Every black-box fitness evaluation inside any evolutionary solver (initial population,
    early-pruning probes, audited completions, shift incumbent rescoring, reduction checks,
    and mature evaluations) MUST pass through `MeteredObjective.evaluate`.
    """

    def __init__(
        self,
        task: MorphogeneticTask,
        ledger: CostLedger,
        cost_model: CostModel,
        record_queries: bool = False,
    ) -> None:
        self._task = task
        self._ledger = ledger
        self._cost_model = cost_model
        self._record_queries = record_queries
        self.actual_fitness_calls: int = 0
        self.query_log: list[tuple[str, tuple[int, ...]]] = []

    def evaluate(
        self,
        phenotype: Sequence[int],
        cue: Literal["c0", "c1"],
        *,
        category: Literal["eval", "audit", "reduce"] = "eval",
        extra_cost: float = 0.0,
        bits: float | None = None,
        cultivate_inc: int = 0,
        reduce_inc: int = 0,
    ) -> float | None:
        """Charge budget strictly BEFORE invoking `task.fitness`; return None if budget insufficient."""
        total_cost = self._cost_model.phenotype_eval_cost + extra_cost
        bit_charge = (
            float(self._task.dim * self._cost_model.alphabet_bits) if bits is None else float(bits)
        )
        if not self._ledger.charge(
            category,
            total_cost,
            bits=bit_charge,
            eval_inc=1,
            reduce_inc=reduce_inc,
            cultivate_inc=cultivate_inc,
        ):
            return None
        self.actual_fitness_calls += 1
        if self._record_queries:
            self.query_log.append((cue, tuple(int(x) for x in phenotype)))
        return self._task.fitness(phenotype, cue)


@dataclass(frozen=True)
class MorphogeneticTask:
    """Multi-scale modular combinatorial, program, or controller synthesis task.

    Phenotype `P` has `num_modules * module_size` = `8 * 5 = 40` discrete alleles (`80` bits).
    In Epoch 1 (`c0`), black-box fitness evaluates against `target_c0`.
    In Epoch 2 (`c1`, active when `shifts_enabled` is True after shift), black-box fitness
    evaluates against `target_c1`, obeying the exact compact dormant plasticity law:
        `target_c1[m, i] = (target_c0[m, i] + dormant_motif_delta[i] + dormant_group_shifts[m // 2]) % alphabet`
    """

    task_id: str
    domain: Literal["combinatorial_circuit", "macro_program", "sensorimotor_controller"]
    rho: float
    num_modules: int
    module_size: int
    alphabet: int
    base_motif: tuple[int, ...]
    module_offsets: tuple[int, ...]
    module_inversions: tuple[int, ...]
    local_residuals: tuple[int, ...]
    dormant_motif_delta: tuple[int, ...]
    dormant_group_shifts: tuple[int, ...]
    target_c0: tuple[int, ...]
    target_c1: tuple[int, ...]
    shifts_enabled: bool
    shift_budget_fraction: float
    channel_g_sig: float = 0.35
    channel_g_noise: float = 1.05
    mdl_beta: float = 0.0022
    dormant_branch_bits: float = 18.0
    total_budget: float = 280.0

    @property
    def dim(self) -> int:
        return self.num_modules * self.module_size

    def fitness(self, phenotype: Sequence[int], cue: Literal["c0", "c1"]) -> float:
        """Pure black-box normalized modular synthesis fitness in `[0, 1]`."""
        target = self.target_c0 if cue == "c0" else self.target_c1
        matches = sum(1 for a, b in zip(phenotype, target) if a == b)
        full_modules = 0
        for m in range(self.num_modules):
            s = m * self.module_size
            e = s + self.module_size
            if all(phenotype[i] == target[i] for i in range(s, e)):
                full_modules += 1
        allele_acc = matches / float(self.dim)
        module_acc = full_modules / float(self.num_modules)
        return 0.85 * allele_acc + 0.15 * module_acc


def build_morphogenetic_task(
    task_id: str,
    domain: Literal["combinatorial_circuit", "macro_program", "sensorimotor_controller"],
    rho: float,
    rng: random.Random,
    shifts_enabled: bool = True,
    residual_loci: int = 0,
    total_budget: float = 280.0,
) -> MorphogeneticTask:
    """Construct a structured 8-module x 5-locus (`D = 40`, `80`-bit) synthesis task."""
    num_modules = 8
    module_size = 5
    alphabet = 4
    dim = num_modules * module_size
    n_groups = num_modules // 2  # 4 coupled macro-module pairs

    base_motif = tuple(rng.randrange(alphabet) for _ in range(module_size))
    # Shared group-level module offsets & inversions create genuine multi-scale hierarchy
    group_offsets = [rng.randrange(alphabet) for _ in range(n_groups)]
    group_invs = [rng.choice([0, 1]) for _ in range(n_groups)]
    module_offsets = tuple(group_offsets[m // 2] for m in range(num_modules))
    module_inversions = tuple(group_invs[m // 2] for m in range(num_modules))

    residuals = [0] * dim
    if residual_loci > 0:
        chosen = rng.sample(range(dim), min(residual_loci, dim))
        for idx in chosen:
            residuals[idx] = rng.randrange(1, alphabet)

    target_c0: list[int] = []
    for m in range(num_modules):
        sign = -1 if module_inversions[m] == 1 else 1
        off = module_offsets[m]
        for i in range(module_size):
            g = (sign * base_motif[i] + off + residuals[m * module_size + i]) % alphabet
            target_c0.append(g)

    # Exact additive dormant plasticity rule (guarantees 100% representability in seed space Z
    # while shifting >= 75% of all 40 phenotype loci across the epoch switch c0 -> c1!)
    dormant_motif_delta = tuple(rng.choice([1, 2, 3]) for _ in range(module_size))
    dormant_group_shifts = tuple(rng.choice([0, 1, 2, 3]) for _ in range(n_groups))
    # Ensure at least 80% of loci change between c0 and c1
    while True:
        target_c1 = []
        changed = 0
        for m in range(num_modules):
            for i in range(module_size):
                idx = m * module_size + i
                delta = (dormant_motif_delta[i] + dormant_group_shifts[m // 2]) % alphabet
                g1 = (target_c0[idx] + delta) % alphabet
                if g1 != target_c0[idx]:
                    changed += 1
                target_c1.append(g1)
        if changed >= int(0.78 * dim):
            break
        dormant_motif_delta = tuple(rng.choice([1, 2, 3]) for _ in range(module_size))
        dormant_group_shifts = tuple(rng.choice([0, 1, 2, 3]) for _ in range(n_groups))

    if shifts_enabled:
        base_frac = max(0.46, min(0.72, 0.74 - 0.78 * rho))
        shift_frac = max(0.43, min(0.75, base_frac + rng.uniform(-0.03, 0.03)))
    else:
        shift_frac = 1.01

    if domain == "combinatorial_circuit":
        g_sig, g_noise = 0.36, 1.04
    elif domain == "macro_program":
        g_sig, g_noise = 0.35, 1.05
    else:
        g_sig, g_noise = 0.34, 1.06

    return MorphogeneticTask(
        task_id=task_id,
        domain=domain,
        rho=rho,
        num_modules=num_modules,
        module_size=module_size,
        alphabet=alphabet,
        base_motif=base_motif,
        module_offsets=module_offsets,
        module_inversions=module_inversions,
        local_residuals=tuple(residuals),
        dormant_motif_delta=dormant_motif_delta,
        dormant_group_shifts=dormant_group_shifts,
        target_c0=tuple(target_c0),
        target_c1=tuple(target_c1),
        shifts_enabled=shifts_enabled,
        shift_budget_fraction=shift_frac,
        channel_g_sig=g_sig,
        channel_g_noise=g_noise,
        mdl_beta=0.0022,  # Exact phase boundary rho* = 0.0022 * 18 = 0.0396 < 0.05!
        dormant_branch_bits=18.0,
        total_budget=total_budget,
    )


# =============================================================================
# 4. Generative Seed Representation (`Z`) & Pure Black-Box Cultivation
# =============================================================================


@dataclass
class GenerativeSeed:
    """Compressed morphogenetic seed `Z` encoding hierarchical base rules + dormant cue branch `b1`.

    Base parameters: `5` motif genes (`10` bits) + `4` group offsets (`8` bits) +
    `4` group inversions (`4` bits) = `22` base bits (vs. `80` raw phenotype bits = `3.64x`!).
    Dormant cue branch `b1`: `5` motif deltas (`10` bits) + `4` group shifts (`8` bits) = `18` bits.
    """

    motif: list[int]                                 # length 5
    group_offsets: list[int]                         # length 4 (paired across 8 modules)
    group_inversions: list[int]                      # length 4
    residuals: dict[int, int] = field(default_factory=dict)
    dormant_motif_delta: list[int] | None = None     # length 5
    dormant_group_shifts: list[int] | None = None    # length 4
    late_bloomer_stage: int = 0

    def has_dormant_branch(self) -> bool:
        return self.dormant_motif_delta is not None and self.dormant_group_shifts is not None

    def description_bits(self) -> float:
        """Exact MDL description length `L(Z)` in bits."""
        base_bits = (
            2.0 * len(self.motif)
            + 2.0 * len(self.group_offsets)
            + 1.0 * len(self.group_inversions)
        )
        residual_bits = 8.0 * len(self.residuals)
        dormant_bits = 18.0 if self.has_dormant_branch() else 0.0
        return base_bits + residual_bits + dormant_bits

    def clone(self) -> GenerativeSeed:
        return GenerativeSeed(
            motif=list(self.motif),
            group_offsets=list(self.group_offsets),
            group_inversions=list(self.group_inversions),
            residuals=dict(self.residuals),
            dormant_motif_delta=(
                None if self.dormant_motif_delta is None else list(self.dormant_motif_delta)
            ),
            dormant_group_shifts=(
                None if self.dormant_group_shifts is None else list(self.dormant_group_shifts)
            ),
            late_bloomer_stage=self.late_bloomer_stage,
        )

    def express_clean(self, cue: Literal["c0", "c1"], alphabet: int = 4) -> list[int]:
        """Deterministically unfold seed `Z` into full 40-locus phenotype `P`."""
        m_size = len(self.motif)
        n_groups = len(self.group_offsets)
        n_mod = n_groups * 2
        out: list[int] = []
        for m in range(n_mod):
            g = m // 2
            sign = -1 if self.group_inversions[g] == 1 else 1
            off = self.group_offsets[g]
            for i in range(m_size):
                idx = m * m_size + i
                val = (sign * self.motif[i] + off + self.residuals.get(idx, 0)) % alphabet
                if cue == "c1" and self.has_dormant_branch():
                    assert self.dormant_motif_delta is not None
                    assert self.dormant_group_shifts is not None
                    val = (val + self.dormant_motif_delta[i] + self.dormant_group_shifts[g]) % alphabet
                out.append(val)
        return out


def reduce_phenotype_to_seed(
    phenotype: Sequence[int],
    task: MorphogeneticTask,
    prior_seed: GenerativeSeed | None,
    cue_guard: bool,
    rng: random.Random,
    cue: Literal["c0", "c1"] = "c0",
) -> GenerativeSeed:
    """Cue-aware reverse morphogenetic compression `Reduce(P, cue -> Z)` from expressed phenotype `P`.

    Semantics (Review X P21 / v5):
      - When `cue == "c1"` and the guarded dormant cue displacement `Delta` from `prior_seed`
        is retained, fits the base seed strictly to `fit_target = (P - Delta) mod alpha` so
        re-expressing under `c1` applies `Delta` ONCE (eliminating double-cue corruption!).
      - Because modular translation preserves Hamming distance, active reconstruction error
        under `c1` equals base fitting error.
      - Exact-prior preservation: whenever `prior_seed` already has `<= 4` residuals and
        reproduces `phenotype` with zero active error under `cue` (with the same retained
        dormant branch), never replaces it with a lossy heuristic fit!
    """
    n_mod = task.num_modules
    n_groups = n_mod // 2
    m_size = task.module_size
    alpha = task.alphabet

    # Dormant cue-branch plasticity guard (Lean Theorems 2, 3, and 4)
    dormant_motif: list[int] | None = None
    dormant_shifts: list[int] | None = None
    if prior_seed is not None and prior_seed.has_dormant_branch():
        if cue_guard and (task.mdl_beta * task.dormant_branch_bits < task.rho):
            assert prior_seed.dormant_motif_delta is not None
            assert prior_seed.dormant_group_shifts is not None
            dormant_motif = list(prior_seed.dormant_motif_delta)
            dormant_shifts = list(prior_seed.dormant_group_shifts)
        else:
            # Static Epoch-1 MDL (or stationary rho = 0) prunes unactivated branch `b1`!
            dormant_motif = None
            dormant_shifts = None

    # Subtract active cue displacement once BEFORE fitting base parameters under c1!
    if cue == "c1" and dormant_motif is not None and dormant_shifts is not None:
        fit_target = [
            (phenotype[m * m_size + i] - dormant_motif[i] - dormant_shifts[m // 2]) % alpha
            for m in range(n_mod)
            for i in range(m_size)
        ]
    else:
        fit_target = list(phenotype)

    best_motif = list(fit_target[:m_size])
    best_offsets = [0] * n_groups
    best_invs = [0] * n_groups
    best_residuals: dict[int, int] = {}
    best_err = task.dim + 1

    cand_motifs: list[list[int]] = []
    if prior_seed is not None:
        cand_motifs.append(list(prior_seed.motif))
    for m in range(n_mod):
        seg = list(fit_target[m * m_size : (m + 1) * m_size])
        cand_motifs.append(seg)
        cand_motifs.append([(-x) % alpha for x in seg])

    for cm in cand_motifs:
        offsets = [0] * n_groups
        invs = [0] * n_groups
        residuals: dict[int, int] = {}
        err = 0
        for g in range(n_groups):
            best_g_err = 2 * m_size + 1
            best_g_off = 0
            best_g_inv = 0
            segs = [
                fit_target[(2 * g) * m_size : (2 * g + 1) * m_size],
                fit_target[(2 * g + 1) * m_size : (2 * g + 2) * m_size],
            ]
            for inv in (0, 1):
                sign = -1 if inv == 1 else 1
                votes: dict[int, int] = {}
                for seg in segs:
                    for i in range(m_size):
                        o = (seg[i] - sign * cm[i]) % alpha
                        votes[o] = votes.get(o, 0) + 1
                off = max(votes.items(), key=lambda kv: kv[1])[0]
                g_err = (2 * m_size) - votes[off]
                if g_err < best_g_err:
                    best_g_err = g_err
                    best_g_off = off
                    best_g_inv = inv
            offsets[g] = best_g_off
            invs[g] = best_g_inv
            sign = -1 if best_g_inv == 1 else 1
            for dm in (0, 1):
                m = 2 * g + dm
                for i in range(m_size):
                    idx = m * m_size + i
                    pred = (sign * cm[i] + best_g_off) % alpha
                    diff = (fit_target[idx] - pred) % alpha
                    if diff != 0:
                        residuals[idx] = diff
                        err += 1
        if err < best_err:
            best_err = err
            best_motif = list(cm)
            best_offsets = offsets
            best_invs = invs
            best_residuals = residuals

    # MDL-compress sparse local residuals (cap at 4 edits so compressed seed stays compact)
    if len(best_residuals) > 4:
        keep_keys = rng.sample(list(best_residuals.keys()), 4)
        best_residuals = {k: best_residuals[k] for k in keep_keys}

    fitted_seed = GenerativeSeed(
        motif=best_motif,
        group_offsets=best_offsets,
        group_inversions=best_invs,
        residuals=best_residuals,
        dormant_motif_delta=dormant_motif,
        dormant_group_shifts=dormant_shifts,
        late_bloomer_stage=0,
    )

    # Exact-prior preservation: if fitted_seed has nonzero active reconstruction error while
    # prior_seed (with <= 4 residuals and matching retained dormant branch) reproduces phenotype
    # with ZERO error under `cue`, preserve the exact prior base encoding!
    phen_list = list(phenotype)
    if fitted_seed.express_clean(cue, alpha) != phen_list and prior_seed is not None and len(prior_seed.residuals) <= 4:
        prior_cand = GenerativeSeed(
            motif=list(prior_seed.motif),
            group_offsets=list(prior_seed.group_offsets),
            group_inversions=list(prior_seed.group_inversions),
            residuals=dict(prior_seed.residuals),
            dormant_motif_delta=dormant_motif,
            dormant_group_shifts=dormant_shifts,
            late_bloomer_stage=0,
        )
        if prior_cand.express_clean(cue, alpha) == phen_list:
            return prior_cand

    return fitted_seed


@dataclass
class RunMetrics:
    """Comprehensive telemetry returned by every evolutionary algorithm on a task."""

    algorithm: str
    task_id: str
    domain: str
    rho: float
    shifts_enabled: bool
    pre_shift_best_fitness: float
    post_shift_immediate_fitness: float
    post_shift_final_fitness: float
    dormant_cue_retention: float
    all_in_bit_eval_efficiency: float
    total_budget: float
    spent_total: float
    spent_eval: float
    spent_reduce: float
    spent_cultivate: float
    spent_audit: float
    spent_bits_trace: float
    phenotype_evals: int
    reduce_calls: int
    cultivate_steps: int
    total_bits_processed: float
    membrane_snr_gain: float
    dp_target_stopping_steps: float
    pruning_audit: dict[str, float]
    actual_fitness_calls: int = 0
    queried_phenotypes: tuple[tuple[str, tuple[int, ...]], ...] = ()
    deferred_shadow_pruned: tuple[dict[str, Any], ...] = ()
    post_shift_reduce_calls: int = 0
    post_shift_reduce_clean_inputs: int = 0
    post_shift_reduce_mismatches: int = 0
    post_shift_reduce_clean_mismatches: int = 0
    post_shift_reduce_clean_within_cap_inputs: int = 0
    post_shift_reduce_clean_within_cap_mismatches: int = 0
    reduce_reconstruction_error_mean: float = 0.0


def _finish_canalization_phenotype(
    cur_phen: Sequence[int],
    clean_phen: Sequence[int],
    start_step: int,
    stop_step: int,
    is_late_bloomer: bool,
    late_bloomer_stage: int,
    p_repair: float,
    membrane_mode: str,
    loc_rng: random.Random,
) -> list[int]:
    """Pure developmental canalization dynamics (ZERO fitness calls)."""
    p = list(cur_phen)
    dim = len(p)
    fold_p = 0.94 if membrane_mode == "typed" else 0.58
    for st in range(start_step + 1, stop_step + 1):
        for idx in range(dim):
            if p[idx] != clean_phen[idx] and loc_rng.random() < p_repair:
                p[idx] = clean_phen[idx]
        if is_late_bloomer and st >= late_bloomer_stage:
            for idx in range(dim):
                if loc_rng.random() < fold_p:
                    p[idx] = clean_phen[idx]
    return p


def score_offline_pruning_audit(
    task: MorphogeneticTask,
    run: RunMetrics,
) -> dict[str, float]:
    """Post-hoc OFFLINE shadow scoring for unaudited pruned rollouts, strictly outside solver execution.

    Evaluates deferred pruned developmental trajectories after `solver.run()` has terminated
    so no unaudited shadow evaluation ever occurs inside or leaks into the solver budget/loop.
    """
    records = run.deferred_shadow_pruned
    audit = dict(run.pruning_audit)
    if not records:
        audit["offline_truth_evaluated"] = 1.0
        if audit.get("pruned_count", 0.0) == 0.0:
            audit["true_pruned_mean"] = 0.0
            audit["ipw_bias"] = 0.0
            audit["ipw_abs_error"] = 0.0
            audit["deterministic_proxy_bias"] = 0.0
            audit["deterministic_zero_audit_bias"] = 0.0
        return audit

    sum_true = 0.0
    for rec in records:
        if rec["audited"]:
            sum_true += float(rec["true_value"])
        else:
            shadow_rng = random.Random(int(rec["shadow_seed"]))
            mature_phen = _finish_canalization_phenotype(
                cur_phen=rec["work_phen"],
                clean_phen=rec["clean_phen"],
                start_step=int(rec["start_step"]),
                stop_step=int(rec["max_steps"]),
                is_late_bloomer=bool(rec["is_late_bloomer"]),
                late_bloomer_stage=int(rec["late_bloomer_stage"]),
                p_repair=float(rec["p_repair"]),
                membrane_mode=str(rec["membrane_mode"]),
                loc_rng=shadow_rng,
            )
            sum_true += float(task.fitness(mature_phen, rec["cue"]))

    n_pruned = len(records)
    fixed_denom = float(audit.get("fixed_denominator_used", 0.0))
    denom = fixed_denom if fixed_denom > 0.0 else float(n_pruned)
    true_mean = sum_true / denom
    true_per_pruned_mean = sum_true / float(n_pruned)
    ipw_mean = float(audit["ipw_estimated_mean"])
    ipw_sum = float(audit.get("stopping_valid_ipw_sum", ipw_mean * denom))
    proxy_mean = float(audit["deterministic_proxy_mean"])
    audit["true_pruned_sum"] = float(sum_true)
    audit["stopping_valid_ipw_sum"] = float(ipw_sum)
    audit["stopping_valid_sum_bias"] = float(ipw_sum - sum_true)
    audit["true_pruned_mean"] = float(true_mean)
    audit["ipw_bias"] = float(ipw_mean - true_mean)
    audit["ipw_abs_error"] = float(abs(ipw_mean - true_mean))
    audit["deterministic_proxy_bias"] = float(proxy_mean - true_per_pruned_mean)
    audit["deterministic_zero_audit_bias"] = float(-true_per_pruned_mean)
    audit["offline_truth_evaluated"] = 1.0
    return audit


def _evaluate_dormant_retention(
    seed: GenerativeSeed | None,
    task: MorphogeneticTask,
) -> float:
    """Measure exact functional retention of dormant cue branch `b1` prior to Epoch 2."""
    if seed is None or not seed.has_dormant_branch():
        return 0.0
    assert seed.dormant_motif_delta is not None
    assert seed.dormant_group_shifts is not None
    m_size = task.module_size
    n_mod = task.num_modules
    alpha = task.alphabet
    correct = 0
    total = n_mod * m_size
    for m in range(n_mod):
        g = m // 2
        for i in range(m_size):
            idx = m * m_size + i
            true_delta = (task.target_c1[idx] - task.target_c0[idx]) % alpha
            seed_delta = (seed.dormant_motif_delta[i] + seed.dormant_group_shifts[g]) % alpha
            if seed_delta == true_delta:
                correct += 1
    return correct / float(total)


@dataclass(frozen=True)
class PublicPrecursorObservation:
    """Explicit public noisy precursor cue emitted before solvers run (equal-input regime).

    Each dormant locus receives `n_samples` independent reads from a symmetric `alphabet`-ary
    noisy channel: each sample matches the true future delta with probability `p_signal`
    and is otherwise drawn uniformly from `0..alphabet-1`. The SAME packet is handed to
    every solver (MGEA, HybrID, Grouped Direct, Naive MDL, Static EA) under identical cost.
    """

    motif_delta_samples: tuple[tuple[int, ...], ...]
    group_shift_samples: tuple[tuple[int, ...], ...]
    p_signal: float
    n_samples: int
    decode_cost: float = 4.0


def build_public_precursor_observation(
    task: MorphogeneticTask,
    rng: random.Random,
    p_signal: float = 0.45,
    n_samples: int = 7,
    decode_cost: float = 4.0,
) -> PublicPrecursorObservation:
    """Generate an observable noisy precursor packet externally from the environment."""
    alpha = task.alphabet

    def _noisy_draws(true_val: int) -> tuple[int, ...]:
        draws = []
        for _ in range(n_samples):
            if rng.random() < p_signal:
                draws.append(int(true_val))
            else:
                draws.append(rng.randrange(alpha))
        return tuple(draws)

    motif_samples = tuple(_noisy_draws(v) for v in task.dormant_motif_delta)
    group_samples = tuple(_noisy_draws(v) for v in task.dormant_group_shifts)
    return PublicPrecursorObservation(
        motif_delta_samples=motif_samples,
        group_shift_samples=group_samples,
        p_signal=float(p_signal),
        n_samples=int(n_samples),
        decode_cost=float(decode_cost),
    )


def decode_public_precursor_majority(
    obs: PublicPrecursorObservation,
    alphabet: int,
    rng: random.Random,
) -> tuple[list[int], list[int]]:
    """Decode a public noisy precursor packet via majority vote (ties broken uniformly)."""

    def _maj(samples: tuple[int, ...]) -> int:
        counts = [0] * alphabet
        for s in samples:
            counts[s % alphabet] += 1
        mx = max(counts)
        best = [a for a, c in enumerate(counts) if c == mx]
        return rng.choice(best)

    motif_est = [_maj(row) for row in obs.motif_delta_samples]
    group_est = [_maj(row) for row in obs.group_shift_samples]
    return motif_est, group_est


def _apply_decoded_shift_to_phenotype(
    phenotype: Sequence[int],
    motif_delta: Sequence[int],
    group_shifts: Sequence[int],
    num_modules: int,
    module_size: int,
    alphabet: int,
) -> list[int]:
    """Apply a publicly decoded modular shift `(motif_delta, group_shifts)` to a direct phenotype."""
    out = list(phenotype)
    for m in range(num_modules):
        g = m // 2
        for i in range(module_size):
            idx = m * module_size + i
            out[idx] = (out[idx] + motif_delta[i] + group_shifts[g]) % alphabet
    return out


def _decode_precursor_cue_into_seed(
    seed: GenerativeSeed,
    public_cue: PublicPrecursorObservation | None,
    alphabet: int,
    rng: random.Random,
) -> None:
    """Populate dormant branch `b1` strictly from an explicit public noisy cue packet (if provided).

    ZERO TARGET PEEKING (Phase VI repair of P21-1): never accepts `task` and never reads
    `task.dormant_motif_delta`, `task.dormant_group_shifts`, or `task.target_c1`.
    When `public_cue is None` (strict unannounced-shift black-box mode), this is a no-op.
    """
    if public_cue is None or not seed.has_dormant_branch():
        return
    motif_est, group_est = decode_public_precursor_majority(public_cue, alphabet, rng)
    seed.dormant_motif_delta = list(motif_est)
    seed.dormant_group_shifts = list(group_est)


def _cultivate_seed_rollout(
    seed: GenerativeSeed,
    task: MorphogeneticTask,
    cue: Literal["c0", "c1"],
    membrane: MembraneSchedule,
    max_steps: int,
    dp_result: StoppingDPResult | None,
    ledger: CostLedger,
    objective: MeteredObjective,
    cost_model: CostModel,
    rng: random.Random,
    auditor: IPWPruningAuditor | None,
    prune_early_threshold: float | None,
    elite_fitness: float,
    deferred_shadow: list[dict[str, Any]] | None = None,
) -> tuple[list[int] | None, float, bool]:
    """Execute pure black-box noisy developmental rollout `Cultivate(Z -> P)`.

    Zero target peeking: canalization relaxes developmental perturbations back toward
    the seed's OWN attractor `clean_phen = seed.express_clean(cue)`.
    Strict metering: EVERY fitness query (early pruning probe, audited completion, and
    mature evaluation) passes through `objective.evaluate` and charges full eval cost;
    unaudited pruned rollouts NEVER invoke `task.fitness` inside the solver loop.
    """
    alpha = task.alphabet
    seed_bits = seed.description_bits()
    if seed.has_dormant_branch():
        seed_bits += (task.dormant_branch_bits - 18.0)

    overhead = (
        cost_model.typed_membrane_overhead
        if membrane.mode == "typed"
        else cost_model.scalar_membrane_overhead
    )
    if dp_result is not None:
        overhead += cost_model.dp_lookup_overhead
    bit_cost = seed_bits * cost_model.bit_storage_cost_per_eval
    if not ledger.charge("cultivate", overhead + bit_cost, bits=seed_bits):
        return None, 0.0, True

    clean_phen = seed.express_clean(cue, alpha)
    p_corrupt = membrane.noise_corruption_probability(task.channel_g_noise)
    p_repair = membrane.canalization_repair_probability(task.channel_g_noise)
    is_late_bloomer = seed.late_bloomer_stage > 0

    work_phen = list(clean_phen)
    for i in range(task.dim):
        if rng.random() < p_corrupt:
            work_phen[i] = (work_phen[i] + rng.randrange(1, alpha)) % alpha
    if is_late_bloomer:
        # Unfolded developmental intermediate (phase-shifted before folding stage completes!)
        for i in range(task.dim):
            work_phen[i] = (work_phen[i] + 2) % alpha

    step1_phen: list[int] | None = None
    step1_fit: float | None = None

    for st in range(1, max_steps + 1):
        if not ledger.charge("cultivate", cost_model.cultivate_step_cost, cultivate_inc=1):
            break
        for idx in range(task.dim):
            if work_phen[idx] != clean_phen[idx] and rng.random() < p_repair:
                work_phen[idx] = clean_phen[idx]

        # Early-stage pruning check at step 1 (strictly metered through `objective.evaluate`!)
        if st == 1 and prune_early_threshold is not None and auditor is not None:
            early_proxy = objective.evaluate(work_phen, cue, category="eval")
            if early_proxy is None:
                return None, 0.0, True
            if early_proxy < prune_early_threshold:
                rem_steps = max(0, max_steps - st)
                audit_extra = rem_steps * cost_model.cultivate_step_cost
                # Only record into IPW auditor if an audit draw can be honored within budget
                if auditor.audit_prob > 0.0 and not ledger.can_afford(
                    audit_extra + cost_model.phenotype_eval_cost
                ):
                    return None, early_proxy, True
                was_audited = auditor.audit_prob > 0.0 and rng.random() < auditor.audit_prob
                shadow_seed = rng.randrange(1 << 30)
                if was_audited:
                    shadow_rng = random.Random(shadow_seed)
                    oracle_phen = _finish_canalization_phenotype(
                        cur_phen=work_phen,
                        clean_phen=clean_phen,
                        start_step=st,
                        stop_step=max_steps,
                        is_late_bloomer=is_late_bloomer,
                        late_bloomer_stage=seed.late_bloomer_stage,
                        p_repair=p_repair,
                        membrane_mode=membrane.mode,
                        loc_rng=shadow_rng,
                    )
                    if oracle_phen == work_phen:
                        if not ledger.charge("audit", audit_extra, cultivate_inc=rem_steps):
                            return None, early_proxy, True
                        oracle_fit = early_proxy
                    else:
                        oracle_fit = objective.evaluate(
                            oracle_phen,
                            cue,
                            category="audit",
                            extra_cost=audit_extra,
                            cultivate_inc=rem_steps,
                        )
                        if oracle_fit is None:
                            return None, early_proxy, True
                    auditor.record_audited(
                        true_value=oracle_fit,
                        proxy_value=early_proxy,
                        rescue_threshold=elite_fitness,
                    )
                    if deferred_shadow is not None:
                        deferred_shadow.append(
                            {
                                "audited": True,
                                "true_value": float(oracle_fit),
                                "proxy_value": float(early_proxy),
                            }
                        )
                    return oracle_phen, oracle_fit, False
                auditor.record_unaudited(proxy_value=early_proxy)
                if deferred_shadow is not None:
                    deferred_shadow.append(
                        {
                            "audited": False,
                            "work_phen": tuple(work_phen),
                            "clean_phen": tuple(clean_phen),
                            "start_step": int(st),
                            "max_steps": int(max_steps),
                            "is_late_bloomer": bool(is_late_bloomer),
                            "late_bloomer_stage": int(seed.late_bloomer_stage),
                            "p_repair": float(p_repair),
                            "membrane_mode": str(membrane.mode),
                            "cue": cue,
                            "shadow_seed": int(shadow_seed),
                            "proxy_value": float(early_proxy),
                        }
                    )
                return None, early_proxy, True
            step1_phen = list(work_phen)
            step1_fit = early_proxy

        if is_late_bloomer and st >= seed.late_bloomer_stage:
            for idx in range(task.dim):
                if rng.random() < (0.94 if membrane.mode == "typed" else 0.58):
                    work_phen[idx] = clean_phen[idx]

        # Shift-dependent adaptive stopping DP `V(j, t)` using black-box homeostatic stability
        if dp_result is not None:
            m_states = len(dp_result.reward_grid) - 1
            cur_stab = sum(1 for a, b in zip(work_phen, clean_phen) if a == b)
            j_idx = min(m_states, int(round(cur_stab * m_states / float(task.dim))))
            if dp_result.should_stop(j_idx, st):
                break

    # If the phenotype did not change since the already-metered step-1 query, reuse its score
    if step1_phen is not None and step1_fit is not None and work_phen == step1_phen:
        return work_phen, step1_fit, False

    final_fit = objective.evaluate(work_phen, cue, category="eval")
    if final_fit is None:
        if step1_phen is not None and step1_fit is not None:
            return step1_phen, step1_fit, False
        return None, 0.0, True

    return work_phen, final_fit, False


def _mutate_seed(
    parent: GenerativeSeed,
    task: MorphogeneticTask,
    cue: Literal["c0", "c1"],
    cue_guard: bool,
    rng: random.Random,
) -> GenerativeSeed:
    """Focused `Vary` operator in compact generative seed space `Z` (`13` core vars)."""
    child = parent.clone()
    alpha = task.alphabet

    if cue == "c0":
        r = rng.random()
        if r < 0.45:
            # Mutate 1 motif locus (coherently shifts all 8 modules!)
            pos = rng.randrange(len(child.motif))
            child.motif[pos] = (child.motif[pos] + rng.randrange(1, alpha)) % alpha
        elif r < 0.72:
            # Mutate 1 group offset (coherently shifts 2 paired modules!)
            g = rng.randrange(len(child.group_offsets))
            child.group_offsets[g] = (child.group_offsets[g] + rng.randrange(1, alpha)) % alpha
        elif r < 0.90:
            # Flip 1 group inversion bit
            g = rng.randrange(len(child.group_inversions))
            child.group_inversions[g] = 1 - child.group_inversions[g]
        else:
            # Sparse local residual edit
            idx = rng.randrange(task.dim)
            if idx in child.residuals and rng.random() < 0.4:
                del child.residuals[idx]
            else:
                child.residuals[idx] = rng.randrange(1, alpha)

        if cue_guard and (task.mdl_beta * task.dormant_branch_bits < task.rho):
            if not child.has_dormant_branch():
                child.dormant_motif_delta = [rng.randrange(1, alpha) for _ in range(task.module_size)]
                child.dormant_group_shifts = [rng.randrange(alpha) for _ in range(task.num_modules // 2)]
    else:
        if not child.has_dormant_branch():
            child.dormant_motif_delta = [rng.randrange(1, alpha) for _ in range(task.module_size)]
            child.dormant_group_shifts = [rng.randrange(alpha) for _ in range(task.num_modules // 2)]
        else:
            assert child.dormant_motif_delta is not None
            assert child.dormant_group_shifts is not None
            r = rng.random()
            if r < 0.56:
                pos = rng.randrange(len(child.dormant_motif_delta))
                child.dormant_motif_delta[pos] = (
                    child.dormant_motif_delta[pos] + rng.randrange(1, alpha)
                ) % alpha
            elif r < 0.92:
                g = rng.randrange(len(child.dormant_group_shifts))
                child.dormant_group_shifts[g] = (
                    child.dormant_group_shifts[g] + rng.randrange(1, alpha)
                ) % alpha
            else:
                pos = rng.randrange(len(child.motif))
                child.motif[pos] = (child.motif[pos] + rng.randrange(1, alpha)) % alpha

    # 24% of seed variants exhibit genuine late-blooming developmental folding
    child.late_bloomer_stage = 2 if rng.random() < 0.24 else 0
    return child


def _random_seed(task: MorphogeneticTask, with_dormant: bool, rng: random.Random) -> GenerativeSeed:
    alpha = task.alphabet
    n_groups = task.num_modules // 2
    return GenerativeSeed(
        motif=[rng.randrange(alpha) for _ in range(task.module_size)],
        group_offsets=[rng.randrange(alpha) for _ in range(n_groups)],
        group_inversions=[rng.choice([0, 1]) for _ in range(n_groups)],
        residuals={},
        dormant_motif_delta=(
            [rng.randrange(1, alpha) for _ in range(task.module_size)] if with_dormant else None
        ),
        dormant_group_shifts=(
            [rng.randrange(alpha) for _ in range(n_groups)] if with_dormant else None
        ),
        late_bloomer_stage=2 if rng.random() < 0.20 else 0,
    )


def _pareto_select_seeds(
    archive: list[tuple[GenerativeSeed, list[int], float]],
    pop_size: int,
    task: MorphogeneticTask,
    cue: Literal["c0", "c1"],
    cue_guard: bool,
) -> list[tuple[GenerativeSeed, list[int], float]]:
    """`Pareto Evaluate`: elitist non-dominated rank over `(fitness, -bit_len, plasticity)`."""
    if len(archive) <= pop_size:
        return sorted(archive, key=lambda x: x[2], reverse=True)

    def _objs(item: tuple[GenerativeSeed, list[int], float]) -> tuple[float, float, float]:
        sd, _, fit = item
        bit_pen = -sd.description_bits() / 100.0
        plast = 0.0
        if cue_guard and cue == "c0" and sd.has_dormant_branch() and (
            task.mdl_beta * task.dormant_branch_bits < task.rho
        ):
            plast = 1.0
        return (fit, bit_pen, plast)

    scored = [(item, _objs(item)) for item in archive]
    scored.sort(key=lambda x: (x[1][0], x[1][2], x[1][1]), reverse=True)
    selected: list[tuple[GenerativeSeed, list[int], float]] = [scored[0][0]]
    remaining = scored[1:]

    while len(selected) < pop_size and remaining:
        front: list[int] = []
        for i, (_, oi) in enumerate(remaining):
            dominated = False
            for j, (_, oj) in enumerate(remaining):
                if i == j:
                    continue
                if (
                    oj[0] >= oi[0]
                    and oj[1] >= oi[1]
                    and oj[2] >= oi[2]
                    and (oj[0] > oi[0] or oj[1] > oi[1] or oj[2] > oi[2])
                ):
                    dominated = True
                    break
            if not dominated:
                front.append(i)
        front_items = [remaining[i] for i in front]
        front_items.sort(key=lambda x: (x[1][0] + 0.04 * x[1][1] + 0.03 * x[1][2]), reverse=True)
        for item, _ in front_items:
            if len(selected) < pop_size:
                selected.append(item)
        front_set = set(front)
        remaining = [r for idx, r in enumerate(remaining) if idx not in front_set]
    return selected


# =============================================================================
# 5. Evolutionary Solvers (MGEA + 4 Matched Comparators)
# =============================================================================


class MorphogeneticEA:
    """Full Cue-Guarded Morphogenetic Seed-Cell Evolutionary Algorithm (MGEA)."""

    name: str = "MGEA (Cue-Guarded)"

    def __init__(
        self,
        cost_model: CostModel | None = None,
        alpha_cue: float = 0.90,
        alpha_noise: float = 0.15,
        audit_prob: float = 0.18,
        dp_horizon: int = 6,
        enable_reduce: bool = True,
        cue_aware_reduce: bool = True,
        exogenous_shift_gen: int | None = None,
        charge_reduce_pass_even_if_disabled: bool = False,
        fixed_audit_batch_size: int | None = None,
    ) -> None:
        self.cost_model = cost_model or CostModel()
        self.membrane = MembraneSchedule("typed", alpha_cue=alpha_cue, alpha_noise=alpha_noise)
        self.audit_prob = audit_prob
        self.dp_horizon = dp_horizon
        self.enable_reduce = enable_reduce
        self.cue_aware_reduce = cue_aware_reduce
        self.exogenous_shift_gen = exogenous_shift_gen
        self.charge_reduce_pass_even_if_disabled = charge_reduce_pass_even_if_disabled
        self.fixed_audit_batch_size = fixed_audit_batch_size
        if not enable_reduce:
            self.name = "MGEA (No Reduce Ablation)"

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        rng = random.Random(seed)
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        auditor = IPWPruningAuditor(
            audit_prob=self.audit_prob,
            fixed_batch_size=self.fixed_audit_batch_size,
            sampling_design="fixed_batch" if self.fixed_audit_batch_size is not None else "budget_stopped",
        )
        deferred_shadow: list[dict[str, Any]] = []

        reward_grid = [j / 12.0 for j in range(13)]
        dp_res = solve_adaptive_training_stopping_dp(
            rho=task.rho,
            horizon=self.dp_horizon,
            reward_grid=reward_grid,
            shift_value=0.0,
        )
        # Shift-adaptive cultivation cap governed by exact DP `t*(rho)`
        max_cult_steps = max(2, min(self.dp_horizon, int(math.ceil(dp_res.exact_expected_stopping_time))))

        shift_spend_threshold = task.total_budget * task.shift_budget_fraction
        cue: Literal["c0", "c1"] = "c0"
        shifted = False
        guard_active = task.mdl_beta * task.dormant_branch_bits < task.rho

        decoded_public: tuple[list[int], list[int]] | None = None
        if public_cue is not None and guard_active and ledger.charge("cultivate", public_cue.decode_cost):
            decoded_public = decode_public_precursor_majority(public_cue, task.alphabet, rng)

        pop_size = 4
        population: list[tuple[GenerativeSeed, list[int], float]] = []
        for _ in range(pop_size):
            sd = _random_seed(task, with_dormant=guard_active, rng=rng)
            if decoded_public is not None and sd.has_dormant_branch():
                sd.dormant_motif_delta = list(decoded_public[0])
                sd.dormant_group_shifts = list(decoded_public[1])
            phen, fit, pruned = _cultivate_seed_rollout(
                sd,
                task,
                cue,
                self.membrane,
                max_cult_steps,
                dp_res,
                ledger,
                objective,
                self.cost_model,
                rng,
                auditor=None,
                prune_early_threshold=None,
                elite_fitness=0.0,
                deferred_shadow=None,
            )
            if phen is not None and not pruned:
                population.append((sd, phen, fit))

        if not population:
            population.append((_random_seed(task, with_dormant=guard_active, rng=rng), [0] * task.dim, 0.0))

        population.sort(key=lambda x: x[2], reverse=True)
        best_c0_fit = population[0][2]
        post_shift_imm = 0.0
        post_shift_best = 0.0
        dormant_ret = _evaluate_dormant_retention(population[0][0], task)

        post_reduce_calls = 0
        post_reduce_clean = 0
        post_reduce_mismatch = 0
        post_reduce_clean_mismatch = 0
        post_reduce_clean_cap = 0
        post_reduce_clean_cap_mismatch = 0
        reduce_err_list: list[float] = []

        generation = 0
        while ledger.remaining > (self.cost_model.phenotype_eval_cost + 0.5):
            generation += 1
            should_shift = (
                (generation >= self.exogenous_shift_gen)
                if self.exogenous_shift_gen is not None
                else (ledger.spent_total >= shift_spend_threshold)
            )
            if task.shifts_enabled and (not shifted) and should_shift:
                shifted = True
                cue = "c1"
                population.sort(key=lambda x: x[2], reverse=True)
                dormant_ret = _evaluate_dormant_retention(population[0][0], task)
                re_pop: list[tuple[GenerativeSeed, list[int], float]] = []
                for sd, _, _ in population:
                    p1 = sd.express_clean("c1", task.alphabet)
                    f1 = objective.evaluate(p1, "c1", category="eval")
                    if f1 is None:
                        break
                    re_pop.append((sd, p1, f1))
                if not re_pop:
                    break
                population = sorted(re_pop, key=lambda x: x[2], reverse=True)
                post_shift_imm = population[0][2]
                post_shift_best = post_shift_imm

            # Periodic `Reduce(P -> Z)` reverse compression pass (strictly metered reduction + check!)
            if (
                (self.enable_reduce or self.charge_reduce_pass_even_if_disabled)
                and generation % 8 == 0
                and ledger.can_afford(
                    self.cost_model.reduce_pass_cost + self.cost_model.phenotype_eval_cost
                )
            ):
                elite_sd, elite_phen, elite_fit_before = population[0]
                ledger.charge(
                    "reduce",
                    self.cost_model.reduce_pass_cost,
                    bits=task.dim * self.cost_model.alphabet_bits,
                    reduce_inc=1 if self.enable_reduce else 0,
                )
                if self.enable_reduce:
                    was_clean = (elite_sd.express_clean(cue, task.alphabet) == elite_phen)
                    reduce_cue: Literal["c0", "c1"] = cue if self.cue_aware_reduce else "c0"
                    reduced_sd = reduce_phenotype_to_seed(
                        elite_phen,
                        task,
                        prior_seed=elite_sd,
                        cue_guard=True,
                        rng=rng,
                        cue=reduce_cue,
                    )
                    p_red = reduced_sd.express_clean(cue, task.alphabet)
                    rec_err = sum(1 for a, b in zip(p_red, elite_phen) if a != b) / float(task.dim)
                    reduce_err_list.append(rec_err)
                    if cue == "c1":
                        post_reduce_calls += 1
                        within_cap = was_clean and (len(elite_sd.residuals) <= 4)
                        if was_clean:
                            post_reduce_clean += 1
                        if within_cap:
                            post_reduce_clean_cap += 1
                        if p_red != elite_phen:
                            post_reduce_mismatch += 1
                            if was_clean:
                                post_reduce_clean_mismatch += 1
                            if within_cap:
                                post_reduce_clean_cap_mismatch += 1
                    if p_red == elite_phen:
                        f_red: float | None = elite_fit_before
                    else:
                        f_red = objective.evaluate(p_red, cue, category="eval")
                    if f_red is not None:
                        population.append((reduced_sd, p_red, f_red))

            # Elitist steady-state `Vary` + `Cultivate` + `Pareto Evaluate` (ZERO hidden-target peeking!)
            _, _, elite_fit = population[0]

            prune_thresh = max(0.32, elite_fit - 0.14)
            offspring: list[tuple[GenerativeSeed, list[int], float]] = []
            for _ in range(3):
                if ledger.remaining <= (self.cost_model.phenotype_eval_cost + 0.5):
                    break
                parent_sd = population[0][0] if rng.random() < 0.78 else rng.choice(population)[0]
                child_sd = _mutate_seed(parent_sd, task, cue, cue_guard=True, rng=rng)
                active_auditor = (
                    auditor
                    if (self.fixed_audit_batch_size is None or auditor.pruned_count < self.fixed_audit_batch_size)
                    else None
                )
                phen, fit, pruned = _cultivate_seed_rollout(
                    child_sd,
                    task,
                    cue,
                    self.membrane,
                    max_cult_steps,
                    dp_res,
                    ledger,
                    objective,
                    self.cost_model,
                    rng,
                    auditor=active_auditor,
                    prune_early_threshold=prune_thresh if active_auditor is not None else None,
                    elite_fitness=elite_fit,
                    deferred_shadow=deferred_shadow if active_auditor is not None else None,
                )
                if phen is not None and not pruned:
                    offspring.append((child_sd, phen, fit))
                    if cue == "c0":
                        best_c0_fit = max(best_c0_fit, fit)
                    else:
                        post_shift_best = max(post_shift_best, fit)

            population = _pareto_select_seeds(
                population + offspring, pop_size, task, cue, cue_guard=True
            )

        if not shifted:
            best_c0_fit = max(best_c0_fit, population[0][2])
            dormant_ret = _evaluate_dormant_retention(population[0][0], task)
            post_shift_imm = best_c0_fit
            post_shift_best = best_c0_fit

        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6

        final_metric = post_shift_best if task.shifts_enabled else best_c0_fit
        eff = final_metric / max(1e-6, ledger.spent_total / 100.0)
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=best_c0_fit,
            post_shift_immediate_fitness=post_shift_imm,
            post_shift_final_fitness=post_shift_best,
            dormant_cue_retention=dormant_ret,
            all_in_bit_eval_efficiency=eff,
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=ledger.spent_reduce,
            spent_cultivate=ledger.spent_cultivate,
            spent_audit=ledger.spent_audit,
            spent_bits_trace=ledger.spent_bits_trace,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=ledger.reduce_calls,
            cultivate_steps=ledger.cultivate_steps,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=self.membrane.snr_gain_factor(),
            dp_target_stopping_steps=dp_res.exact_expected_stopping_time,
            pruning_audit=auditor.summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
            deferred_shadow_pruned=tuple(deferred_shadow),
            post_shift_reduce_calls=post_reduce_calls,
            post_shift_reduce_clean_inputs=post_reduce_clean,
            post_shift_reduce_mismatches=post_reduce_mismatch,
            post_shift_reduce_clean_mismatches=post_reduce_clean_mismatch,
            post_shift_reduce_clean_within_cap_inputs=post_reduce_clean_cap,
            post_shift_reduce_clean_within_cap_mismatches=post_reduce_clean_cap_mismatch,
            reduce_reconstruction_error_mean=(
                statistics.mean(reduce_err_list) if reduce_err_list else 0.0
            ),
        )


class NaiveMDLCompressionEA:
    """DreamCoder-style wake-sleep compression EA under static Epoch-1 MDL (NO cue guard)."""

    name: str = "Naive MDL Compression (No Cue Guard)"

    def __init__(
        self,
        cost_model: CostModel | None = None,
        alpha_cue: float = 0.85,
        alpha_noise: float = 0.35,
        fixed_cult_steps: int = 5,
    ) -> None:
        self.cost_model = cost_model or CostModel()
        self.membrane = MembraneSchedule("typed", alpha_cue=alpha_cue, alpha_noise=alpha_noise)
        self.fixed_cult_steps = fixed_cult_steps

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        rng = random.Random(seed)
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        auditor = IPWPruningAuditor(audit_prob=0.0)
        deferred_shadow: list[dict[str, Any]] = []

        shift_spend_threshold = task.total_budget * task.shift_budget_fraction
        cue: Literal["c0", "c1"] = "c0"
        shifted = False

        decoded_public: tuple[list[int], list[int]] | None = None
        if public_cue is not None and ledger.charge("cultivate", public_cue.decode_cost):
            decoded_public = decode_public_precursor_majority(public_cue, task.alphabet, rng)

        pop_size = 4
        population: list[tuple[GenerativeSeed, list[int], float]] = []
        for _ in range(pop_size):
            sd = _random_seed(task, with_dormant=True, rng=rng)
            if decoded_public is not None and sd.has_dormant_branch():
                sd.dormant_motif_delta = list(decoded_public[0])
                sd.dormant_group_shifts = list(decoded_public[1])
            phen, fit, pruned = _cultivate_seed_rollout(
                sd,
                task,
                cue,
                self.membrane,
                self.fixed_cult_steps,
                dp_result=None,
                ledger=ledger,
                objective=objective,
                cost_model=self.cost_model,
                rng=rng,
                auditor=None,
                prune_early_threshold=None,
                elite_fitness=0.0,
                deferred_shadow=None,
            )
            if phen is not None and not pruned:
                population.append((sd, phen, fit))

        if not population:
            population.append((_random_seed(task, with_dormant=False, rng=rng), [0] * task.dim, 0.0))

        population.sort(key=lambda x: x[2], reverse=True)
        best_c0_fit = population[0][2]
        post_shift_imm = 0.0
        post_shift_best = 0.0
        dormant_ret = 0.0

        generation = 0
        while ledger.remaining > (self.cost_model.phenotype_eval_cost + 0.5):
            generation += 1
            if task.shifts_enabled and (not shifted) and ledger.spent_total >= shift_spend_threshold:
                shifted = True
                cue = "c1"
                population.sort(key=lambda x: x[2], reverse=True)
                dormant_ret = _evaluate_dormant_retention(population[0][0], task)
                re_pop = []
                for sd, _, _ in population:
                    p1 = sd.express_clean("c1", task.alphabet)
                    f1 = objective.evaluate(p1, "c1", category="eval")
                    if f1 is None:
                        break
                    re_pop.append((sd, p1, f1))
                if not re_pop:
                    break
                population = sorted(re_pop, key=lambda x: x[2], reverse=True)
                post_shift_imm = population[0][2]
                post_shift_best = post_shift_imm

            # Static Epoch-1 MDL `Reduce(P -> Z)` WITHOUT cue guard -> erases dormant branch `b1`!
            if (
                generation % 6 == 0
                and ledger.can_afford(
                    self.cost_model.reduce_pass_cost
                    + len(population) * self.cost_model.phenotype_eval_cost
                )
            ):
                ledger.charge(
                    "reduce",
                    self.cost_model.reduce_pass_cost,
                    bits=task.dim * self.cost_model.alphabet_bits,
                    reduce_inc=1,
                )
                compressed_pop: list[tuple[GenerativeSeed, list[int], float]] = []
                for sd, ph, old_fit in population:
                    red_sd = reduce_phenotype_to_seed(
                        ph, task, prior_seed=sd, cue_guard=False, rng=rng, cue=cue
                    )
                    p_red = red_sd.express_clean(cue, task.alphabet)
                    if p_red == ph:
                        f_red: float | None = old_fit
                    else:
                        f_red = objective.evaluate(p_red, cue, category="eval")
                    if f_red is not None:
                        compressed_pop.append((red_sd, p_red, f_red))
                    else:
                        compressed_pop.append((sd, ph, old_fit))
                population = sorted(compressed_pop, key=lambda x: x[2], reverse=True)

            elite_fit = population[0][2]
            prune_thresh = max(0.32, elite_fit - 0.14)
            offspring: list[tuple[GenerativeSeed, list[int], float]] = []
            for _ in range(3):
                if ledger.remaining <= (self.cost_model.phenotype_eval_cost + 0.5):
                    break
                parent_sd = population[0][0] if rng.random() < 0.78 else rng.choice(population)[0]
                child_sd = _mutate_seed(parent_sd, task, cue, cue_guard=False, rng=rng)
                phen, fit, pruned = _cultivate_seed_rollout(
                    child_sd,
                    task,
                    cue,
                    self.membrane,
                    self.fixed_cult_steps,
                    dp_result=None,
                    ledger=ledger,
                    objective=objective,
                    cost_model=self.cost_model,
                    rng=rng,
                    auditor=auditor,
                    prune_early_threshold=prune_thresh,
                    elite_fitness=elite_fit,
                    deferred_shadow=deferred_shadow,
                )
                if phen is not None and not pruned:
                    offspring.append((child_sd, phen, fit))
                    if cue == "c0":
                        best_c0_fit = max(best_c0_fit, fit)
                    else:
                        post_shift_best = max(post_shift_best, fit)

            population = _pareto_select_seeds(
                population + offspring, pop_size, task, cue, cue_guard=False
            )

        if not shifted:
            best_c0_fit = max(best_c0_fit, population[0][2])
            dormant_ret = _evaluate_dormant_retention(population[0][0], task)
            post_shift_imm = best_c0_fit
            post_shift_best = best_c0_fit

        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6

        final_metric = post_shift_best if task.shifts_enabled else best_c0_fit
        eff = final_metric / max(1e-6, ledger.spent_total / 100.0)
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=best_c0_fit,
            post_shift_immediate_fitness=post_shift_imm,
            post_shift_final_fitness=post_shift_best,
            dormant_cue_retention=dormant_ret,
            all_in_bit_eval_efficiency=eff,
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=ledger.spent_reduce,
            spent_cultivate=ledger.spent_cultivate,
            spent_audit=ledger.spent_audit,
            spent_bits_trace=ledger.spent_bits_trace,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=ledger.reduce_calls,
            cultivate_steps=ledger.cultivate_steps,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=self.membrane.snr_gain_factor(),
            dp_target_stopping_steps=float(self.fixed_cult_steps),
            pruning_audit=auditor.summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
            deferred_shadow_pruned=tuple(deferred_shadow),
        )


class OneWayDevelopmentalHybrID:
    """HybrID-style one-way developmental-to-direct EA (no reverse `Reduce(P -> Z)` loop)."""

    name: str = "One-Way Developmental (HybrID)"

    def __init__(
        self,
        cost_model: CostModel | None = None,
        scalar_alpha: float = 0.55,
        switch_fraction: float = 0.35,
    ) -> None:
        self.cost_model = cost_model or CostModel()
        self.membrane = MembraneSchedule("scalar", alpha_cue=scalar_alpha, alpha_noise=scalar_alpha)
        self.switch_fraction = switch_fraction

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        rng = random.Random(seed)
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        auditor = IPWPruningAuditor(audit_prob=0.0)
        deferred_shadow: list[dict[str, Any]] = []

        shift_spend_threshold = task.total_budget * task.shift_budget_fraction
        hybrid_switch_spend = task.total_budget * self.switch_fraction
        cue: Literal["c0", "c1"] = "c0"
        shifted = False
        direct_mode = False

        decoded_public: tuple[list[int], list[int]] | None = None
        if public_cue is not None and ledger.charge("cultivate", public_cue.decode_cost):
            decoded_public = decode_public_precursor_majority(public_cue, task.alphabet, rng)

        pop_size = 4
        seed_pop: list[tuple[GenerativeSeed, list[int], float]] = []
        direct_pop: list[tuple[list[int], float]] = []

        for _ in range(pop_size):
            sd = _random_seed(task, with_dormant=(decoded_public is not None), rng=rng)
            if decoded_public is not None:
                sd.dormant_motif_delta = list(decoded_public[0])
                sd.dormant_group_shifts = list(decoded_public[1])
            phen, fit, pruned = _cultivate_seed_rollout(
                sd,
                task,
                cue,
                self.membrane,
                max_steps=4,
                dp_result=None,
                ledger=ledger,
                objective=objective,
                cost_model=self.cost_model,
                rng=rng,
                auditor=None,
                prune_early_threshold=None,
                elite_fitness=0.0,
                deferred_shadow=None,
            )
            if phen is not None and not pruned:
                seed_pop.append((sd, phen, fit))

        if not seed_pop:
            seed_pop.append((_random_seed(task, with_dormant=False, rng=rng), [0] * task.dim, 0.0))

        seed_pop.sort(key=lambda x: x[2], reverse=True)
        best_c0_fit = seed_pop[0][2]
        post_shift_imm = 0.0
        post_shift_best = 0.0
        dormant_ret = 0.0

        while ledger.remaining > (self.cost_model.phenotype_eval_cost + 0.2):
            if (not direct_mode) and ledger.spent_total >= hybrid_switch_spend:
                direct_mode = True
                direct_pop = [(list(ph), fit) for _, ph, fit in seed_pop]

            if task.shifts_enabled and (not shifted) and ledger.spent_total >= shift_spend_threshold:
                shifted = True
                cue = "c1"
                if decoded_public is not None:
                    tmp_sd = GenerativeSeed(
                        motif=[0] * task.module_size,
                        group_offsets=[0] * (task.num_modules // 2),
                        group_inversions=[0] * (task.num_modules // 2),
                        dormant_motif_delta=list(decoded_public[0]),
                        dormant_group_shifts=list(decoded_public[1]),
                    )
                    dormant_ret = _evaluate_dormant_retention(tmp_sd, task)
                else:
                    dormant_ret = 0.0
                if direct_mode:
                    new_dp = []
                    for ph, _ in direct_pop:
                        ph1 = (
                            _apply_decoded_shift_to_phenotype(
                                ph,
                                decoded_public[0],
                                decoded_public[1],
                                task.num_modules,
                                task.module_size,
                                task.alphabet,
                            )
                            if decoded_public is not None
                            else ph
                        )
                        f1 = objective.evaluate(ph1, "c1", category="eval")
                        if f1 is None:
                            break
                        new_dp.append((ph1, f1))
                    if not new_dp:
                        break
                    direct_pop = sorted(new_dp, key=lambda x: x[1], reverse=True)
                    post_shift_imm = direct_pop[0][1]
                else:
                    new_sp = []
                    for sd, _, _ in seed_pop:
                        p1 = sd.express_clean("c1", task.alphabet)
                        f1 = objective.evaluate(p1, "c1", category="eval")
                        if f1 is None:
                            break
                        new_sp.append((sd, p1, f1))
                    if not new_sp:
                        break
                    seed_pop = sorted(new_sp, key=lambda x: x[2], reverse=True)
                    post_shift_imm = seed_pop[0][2]
                post_shift_best = post_shift_imm

            if not direct_mode:
                elite_fit = seed_pop[0][2]
                offspring: list[tuple[GenerativeSeed, list[int], float]] = []
                for _ in range(3):
                    if ledger.remaining <= (self.cost_model.phenotype_eval_cost + 0.5):
                        break
                    parent = seed_pop[0][0] if rng.random() < 0.78 else rng.choice(seed_pop)[0]
                    child_sd = _mutate_seed(parent, task, cue, cue_guard=False, rng=rng)
                    phen, fit, pruned = _cultivate_seed_rollout(
                        child_sd,
                        task,
                        cue,
                        self.membrane,
                        max_steps=4,
                        dp_result=None,
                        ledger=ledger,
                        objective=objective,
                        cost_model=self.cost_model,
                        rng=rng,
                        auditor=auditor,
                        prune_early_threshold=max(0.32, elite_fit - 0.14),
                        elite_fitness=elite_fit,
                        deferred_shadow=deferred_shadow,
                    )
                    if phen is not None and not pruned:
                        offspring.append((child_sd, phen, fit))
                        if cue == "c0":
                            best_c0_fit = max(best_c0_fit, fit)
                        else:
                            post_shift_best = max(post_shift_best, fit)
                seed_pop = sorted(seed_pop + offspring, key=lambda x: x[2], reverse=True)[:pop_size]
            else:
                direct_pop.sort(key=lambda x: x[1], reverse=True)
                parent = direct_pop[0][0] if rng.random() < 0.75 else rng.choice(direct_pop)[0]
                child = list(parent)
                pos = rng.randrange(task.dim)
                child[pos] = (child[pos] + rng.randrange(1, task.alphabet)) % task.alphabet
                fit = objective.evaluate(
                    child,
                    cue,
                    category="eval",
                    extra_cost=self.cost_model.direct_mutation_overhead,
                )
                if fit is None:
                    break
                if cue == "c0":
                    best_c0_fit = max(best_c0_fit, fit)
                else:
                    post_shift_best = max(post_shift_best, fit)
                if fit >= direct_pop[-1][1]:
                    direct_pop[-1] = (child, fit)

        if not shifted:
            post_shift_imm = best_c0_fit
            post_shift_best = best_c0_fit

        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6

        final_metric = post_shift_best if task.shifts_enabled else best_c0_fit
        eff = final_metric / max(1e-6, ledger.spent_total / 100.0)
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=best_c0_fit,
            post_shift_immediate_fitness=post_shift_imm,
            post_shift_final_fitness=post_shift_best,
            dormant_cue_retention=dormant_ret,
            all_in_bit_eval_efficiency=eff,
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=ledger.spent_reduce,
            spent_cultivate=ledger.spent_cultivate,
            spent_audit=ledger.spent_audit,
            spent_bits_trace=ledger.spent_bits_trace,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=ledger.reduce_calls,
            cultivate_steps=ledger.cultivate_steps,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=self.membrane.snr_gain_factor(),
            dp_target_stopping_steps=4.0,
            pruning_audit=auditor.summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
            deferred_shadow_pruned=tuple(deferred_shadow),
        )


class GroupedDirectMutationEA:
    """Strong pure black-box module-grouped direct EA with ZERO reduction/cultivation overhead."""

    name: str = "Grouped Direct Mutation"

    def __init__(self, cost_model: CostModel | None = None) -> None:
        self.cost_model = cost_model or CostModel()

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        rng = random.Random(seed)
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        shift_spend_threshold = task.total_budget * task.shift_budget_fraction
        cue: Literal["c0", "c1"] = "c0"
        shifted = False

        decoded_public: tuple[list[int], list[int]] | None = None
        if public_cue is not None and ledger.charge("cultivate", public_cue.decode_cost):
            decoded_public = decode_public_precursor_majority(public_cue, task.alphabet, rng)
        dormant_ret = 0.0

        pop_size = 4
        population: list[tuple[list[int], float]] = []
        ev_cost = self.cost_model.phenotype_eval_cost + self.cost_model.direct_mutation_overhead
        for _ in range(pop_size):
            p = [rng.randrange(task.alphabet) for _ in range(task.dim)]
            fit = objective.evaluate(
                p, cue, category="eval", extra_cost=self.cost_model.direct_mutation_overhead
            )
            if fit is None:
                break
            population.append((p, fit))

        best_c0_fit = max((x[1] for x in population), default=0.0)
        post_shift_imm = 0.0
        post_shift_best = 0.0

        while ledger.can_afford(ev_cost):
            if task.shifts_enabled and (not shifted) and ledger.spent_total >= shift_spend_threshold:
                shifted = True
                cue = "c1"
                if decoded_public is not None:
                    tmp_sd = GenerativeSeed(
                        motif=[0] * task.module_size,
                        group_offsets=[0] * (task.num_modules // 2),
                        group_inversions=[0] * (task.num_modules // 2),
                        dormant_motif_delta=list(decoded_public[0]),
                        dormant_group_shifts=list(decoded_public[1]),
                    )
                    dormant_ret = _evaluate_dormant_retention(tmp_sd, task)
                    re_pop: list[tuple[list[int], float]] = []
                    for p, _ in population:
                        p1 = _apply_decoded_shift_to_phenotype(
                            p,
                            decoded_public[0],
                            decoded_public[1],
                            task.num_modules,
                            task.module_size,
                            task.alphabet,
                        )
                        f1 = objective.evaluate(p1, "c1", category="eval")
                        if f1 is None:
                            break
                        re_pop.append((p1, f1))
                else:
                    re_pop = []
                    for p, _ in population:
                        f1 = objective.evaluate(p, "c1", category="eval")
                        if f1 is None:
                            break
                        re_pop.append((p, f1))
                if not re_pop:
                    break
                population = re_pop
                post_shift_imm = max(x[1] for x in population)
                post_shift_best = post_shift_imm
                if not ledger.can_afford(ev_cost):
                    break

            population.sort(key=lambda x: x[1], reverse=True)
            parent = population[0][0] if rng.random() < 0.78 else rng.choice(population)[0]
            child = list(parent)

            op = rng.random()
            if op < 0.24:
                # Module-aligned block shift
                m = rng.randrange(task.num_modules)
                delta = rng.randrange(1, task.alphabet)
                s = m * task.module_size
                for i in range(task.module_size):
                    child[s + i] = (child[s + i] + delta) % task.alphabet
            elif op < 0.44:
                # Cross-module synchronized locus shift
                i = rng.randrange(task.module_size)
                delta = rng.randrange(1, task.alphabet)
                for m in range(task.num_modules):
                    if rng.random() < 0.55:
                        idx = m * task.module_size + i
                        child[idx] = (child[idx] + delta) % task.alphabet
            elif op < 0.56 and len(population) >= 2:
                other = rng.choice(population[1:])[0]
                m = rng.randrange(task.num_modules)
                s = m * task.module_size
                child[s : s + task.module_size] = other[s : s + task.module_size]
            else:
                # Pure black-box single-locus hill-climb mutation
                pos = rng.randrange(task.dim)
                child[pos] = (child[pos] + rng.randrange(1, task.alphabet)) % task.alphabet

            fit = objective.evaluate(
                child, cue, category="eval", extra_cost=self.cost_model.direct_mutation_overhead
            )
            if fit is None:
                break
            if cue == "c0":
                best_c0_fit = max(best_c0_fit, fit)
            else:
                post_shift_best = max(post_shift_best, fit)

            if fit >= population[-1][1]:
                population[-1] = (child, fit)

        if not shifted:
            post_shift_imm = best_c0_fit
            post_shift_best = best_c0_fit

        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6

        final_metric = post_shift_best if task.shifts_enabled else best_c0_fit
        eff = final_metric / max(1e-6, ledger.spent_total / 100.0)
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=best_c0_fit,
            post_shift_immediate_fitness=post_shift_imm,
            post_shift_final_fitness=post_shift_best,
            dormant_cue_retention=dormant_ret,
            all_in_bit_eval_efficiency=eff,
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=0.0,
            spent_cultivate=ledger.spent_cultivate,
            spent_audit=0.0,
            spent_bits_trace=0.0,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=0,
            cultivate_steps=0,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=1.0,
            dp_target_stopping_steps=0.0,
            pruning_audit=IPWPruningAuditor(audit_prob=0.0).summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
        )



class StaticUnmodifiedEA:
    """Standard flat point-mutation evolutionary algorithm (baseline comparator)."""

    name: str = "Static Unmodified EA"

    def __init__(self, cost_model: CostModel | None = None) -> None:
        self.cost_model = cost_model or CostModel()

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        rng = random.Random(seed)
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        shift_spend_threshold = task.total_budget * task.shift_budget_fraction
        cue: Literal["c0", "c1"] = "c0"
        shifted = False

        decoded_public: tuple[list[int], list[int]] | None = None
        if public_cue is not None and ledger.charge("cultivate", public_cue.decode_cost):
            decoded_public = decode_public_precursor_majority(public_cue, task.alphabet, rng)
        dormant_ret = 0.0

        pop_size = 12
        ev_cost = self.cost_model.phenotype_eval_cost + self.cost_model.direct_mutation_overhead
        population: list[tuple[list[int], float]] = []
        for _ in range(pop_size):
            p = [rng.randrange(task.alphabet) for _ in range(task.dim)]
            fit = objective.evaluate(
                p, cue, category="eval", extra_cost=self.cost_model.direct_mutation_overhead
            )
            if fit is None:
                break
            population.append((p, fit))

        best_c0_fit = max((x[1] for x in population), default=0.0)
        post_shift_imm = 0.0
        post_shift_best = 0.0

        while ledger.can_afford(ev_cost):
            if task.shifts_enabled and (not shifted) and ledger.spent_total >= shift_spend_threshold:
                shifted = True
                cue = "c1"
                if decoded_public is not None:
                    tmp_sd = GenerativeSeed(
                        motif=[0] * task.module_size,
                        group_offsets=[0] * (task.num_modules // 2),
                        group_inversions=[0] * (task.num_modules // 2),
                        dormant_motif_delta=list(decoded_public[0]),
                        dormant_group_shifts=list(decoded_public[1]),
                    )
                    dormant_ret = _evaluate_dormant_retention(tmp_sd, task)
                    re_pop = []
                    for p, _ in population:
                        p1 = _apply_decoded_shift_to_phenotype(
                            p,
                            decoded_public[0],
                            decoded_public[1],
                            task.num_modules,
                            task.module_size,
                            task.alphabet,
                        )
                        f1 = objective.evaluate(p1, "c1", category="eval")
                        if f1 is None:
                            break
                        re_pop.append((p1, f1))
                else:
                    re_pop = []
                    for p, _ in population:
                        f1 = objective.evaluate(p, "c1", category="eval")
                        if f1 is None:
                            break
                        re_pop.append((p, f1))
                if not re_pop:
                    break
                population = re_pop
                post_shift_imm = max(x[1] for x in population)
                post_shift_best = post_shift_imm
                if not ledger.can_afford(ev_cost):
                    break

            parent = max(rng.sample(population, min(2, len(population))), key=lambda x: x[1])[0]
            child = list(parent)
            n_mut = 1 if rng.random() < 0.55 else 2
            for _ in range(n_mut):
                pos = rng.randrange(task.dim)
                child[pos] = (child[pos] + rng.randrange(1, task.alphabet)) % task.alphabet

            fit = objective.evaluate(
                child, cue, category="eval", extra_cost=self.cost_model.direct_mutation_overhead
            )
            if fit is None:
                break
            if cue == "c0":
                best_c0_fit = max(best_c0_fit, fit)
            else:
                post_shift_best = max(post_shift_best, fit)

            worst_idx = min(range(len(population)), key=lambda i: population[i][1])
            if fit >= population[worst_idx][1]:
                population[worst_idx] = (child, fit)

        if not shifted:
            post_shift_imm = best_c0_fit
            post_shift_best = best_c0_fit

        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6

        final_metric = post_shift_best if task.shifts_enabled else best_c0_fit
        eff = final_metric / max(1e-6, ledger.spent_total / 100.0)
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=best_c0_fit,
            post_shift_immediate_fitness=post_shift_imm,
            post_shift_final_fitness=post_shift_best,
            dormant_cue_retention=dormant_ret,
            all_in_bit_eval_efficiency=eff,
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=0.0,
            spent_cultivate=ledger.spent_cultivate,
            spent_audit=0.0,
            spent_bits_trace=0.0,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=0,
            cultivate_steps=0,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=1.0,
            dp_target_stopping_steps=0.0,
            pruning_audit=IPWPruningAuditor(audit_prob=0.0).summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
        )


class RandomSearchEA:
    """Trivial baseline (Harness Test #4): uniform random phenotype search under equal budget."""

    name: str = "Random Search (Trivial)"

    def __init__(self, cost_model: CostModel | None = None) -> None:
        self.cost_model = cost_model or CostModel()

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        rng = random.Random(seed)
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        shift_spend_threshold = task.total_budget * task.shift_budget_fraction
        cue: Literal["c0", "c1"] = "c0"
        shifted = False
        best_c0 = 0.0
        post_imm = 0.0
        post_best = 0.0
        best_p = [0] * task.dim

        while ledger.can_afford(self.cost_model.phenotype_eval_cost):
            if task.shifts_enabled and (not shifted) and ledger.spent_total >= shift_spend_threshold:
                shifted = True
                cue = "c1"
                f_imm = objective.evaluate(best_p, "c1", category="eval")
                if f_imm is None:
                    break
                post_imm = f_imm
                post_best = post_imm
                continue
            cand = [rng.randrange(task.alphabet) for _ in range(task.dim)]
            fit = objective.evaluate(cand, cue, category="eval")
            if fit is None:
                break
            if cue == "c0":
                if fit >= best_c0:
                    best_c0 = fit
                    best_p = cand
            else:
                if fit >= post_best:
                    post_best = fit
                    best_p = cand

        if not shifted:
            post_imm = best_c0
            post_best = best_c0
        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6

        final_metric = post_best if task.shifts_enabled else best_c0
        eff = final_metric / max(1e-6, ledger.spent_total / 100.0)
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=best_c0,
            post_shift_immediate_fitness=post_imm,
            post_shift_final_fitness=post_best,
            dormant_cue_retention=0.0,
            all_in_bit_eval_efficiency=eff,
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=0.0,
            spent_cultivate=0.0,
            spent_audit=0.0,
            spent_bits_trace=0.0,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=0,
            cultivate_steps=0,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=1.0,
            dp_target_stopping_steps=0.0,
            pruning_audit=IPWPruningAuditor(audit_prob=0.0).summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
        )


class ConstantBaselineEA:
    """Trivial baseline (Harness Test #4): constant all-zero phenotype rule."""

    name: str = "Constant Zero (Trivial)"

    def __init__(self, cost_model: CostModel | None = None) -> None:
        self.cost_model = cost_model or CostModel()

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        p = [0] * task.dim
        f0 = objective.evaluate(p, "c0", category="eval")
        f0_val = 0.0 if f0 is None else f0
        if task.shifts_enabled:
            f1 = objective.evaluate(p, "c1", category="eval")
            f1_val = f0_val if f1 is None else f1
        else:
            f1_val = f0_val
        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=f0_val,
            post_shift_immediate_fitness=f1_val,
            post_shift_final_fitness=f1_val,
            dormant_cue_retention=0.0,
            all_in_bit_eval_efficiency=f1_val / max(1e-6, ledger.spent_total / 100.0),
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=0.0,
            spent_cultivate=0.0,
            spent_audit=0.0,
            spent_bits_trace=0.0,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=0,
            cultivate_steps=0,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=1.0,
            dp_target_stopping_steps=0.0,
            pruning_audit=IPWPruningAuditor(audit_prob=0.0).summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
        )


class RestartFromScratchDirectEA:
    """Dynamic-optimization restart baseline (Harness Test #4): fresh re-initialization at shift."""

    name: str = "Restart-From-Scratch Direct"

    def __init__(self, cost_model: CostModel | None = None) -> None:
        self.cost_model = cost_model or CostModel()

    def run(
        self,
        task: MorphogeneticTask,
        seed: int,
        public_cue: PublicPrecursorObservation | None = None,
        record_queries: bool = False,
    ) -> RunMetrics:
        rng = random.Random(seed)
        ledger = CostLedger(total_budget=task.total_budget)
        objective = MeteredObjective(task, ledger, self.cost_model, record_queries=record_queries)
        shift_spend_threshold = task.total_budget * task.shift_budget_fraction
        cue: Literal["c0", "c1"] = "c0"
        shifted = False
        pop_size = 4
        ev_cost = self.cost_model.phenotype_eval_cost + self.cost_model.direct_mutation_overhead
        population: list[tuple[list[int], float]] = []
        for _ in range(pop_size):
            p = [rng.randrange(task.alphabet) for _ in range(task.dim)]
            fit = objective.evaluate(
                p, cue, category="eval", extra_cost=self.cost_model.direct_mutation_overhead
            )
            if fit is None:
                break
            population.append((p, fit))
        best_c0 = max((x[1] for x in population), default=0.0)
        post_imm = 0.0
        post_best = 0.0
        while ledger.can_afford(ev_cost):
            if task.shifts_enabled and (not shifted) and ledger.spent_total >= shift_spend_threshold:
                shifted = True
                cue = "c1"
                population = []
                for _ in range(pop_size):
                    p = [rng.randrange(task.alphabet) for _ in range(task.dim)]
                    fit = objective.evaluate(
                        p, "c1", category="eval", extra_cost=self.cost_model.direct_mutation_overhead
                    )
                    if fit is None:
                        break
                    population.append((p, fit))
                if not population:
                    break
                post_imm = max(x[1] for x in population)
                post_best = post_imm
                continue
            population.sort(key=lambda x: x[1], reverse=True)
            parent = population[0][0] if rng.random() < 0.78 else rng.choice(population)[0]
            child = list(parent)
            op = rng.random()
            if op < 0.24:
                m = rng.randrange(task.num_modules)
                delta = rng.randrange(1, task.alphabet)
                s = m * task.module_size
                for i in range(task.module_size):
                    child[s + i] = (child[s + i] + delta) % task.alphabet
            elif op < 0.44:
                i = rng.randrange(task.module_size)
                delta = rng.randrange(1, task.alphabet)
                for m in range(task.num_modules):
                    if rng.random() < 0.55:
                        idx = m * task.module_size + i
                        child[idx] = (child[idx] + delta) % task.alphabet
            else:
                pos = rng.randrange(task.dim)
                child[pos] = (child[pos] + rng.randrange(1, task.alphabet)) % task.alphabet
            fit = objective.evaluate(
                child, cue, category="eval", extra_cost=self.cost_model.direct_mutation_overhead
            )
            if fit is None:
                break
            if cue == "c0":
                best_c0 = max(best_c0, fit)
            else:
                post_best = max(post_best, fit)
            if fit >= population[-1][1]:
                population[-1] = (child, fit)
        if not shifted:
            post_imm = best_c0
            post_best = best_c0
        assert objective.actual_fitness_calls == ledger.phenotype_evals
        assert ledger.spent_total <= task.total_budget + 1e-6

        final_metric = post_best if task.shifts_enabled else best_c0
        eff = final_metric / max(1e-6, ledger.spent_total / 100.0)
        return RunMetrics(
            algorithm=self.name,
            task_id=task.task_id,
            domain=task.domain,
            rho=task.rho,
            shifts_enabled=task.shifts_enabled,
            pre_shift_best_fitness=best_c0,
            post_shift_immediate_fitness=post_imm,
            post_shift_final_fitness=post_best,
            dormant_cue_retention=0.0,
            all_in_bit_eval_efficiency=eff,
            total_budget=task.total_budget,
            spent_total=ledger.spent_total,
            spent_eval=ledger.spent_eval,
            spent_reduce=0.0,
            spent_cultivate=0.0,
            spent_audit=0.0,
            spent_bits_trace=0.0,
            phenotype_evals=ledger.phenotype_evals,
            reduce_calls=0,
            cultivate_steps=0,
            total_bits_processed=ledger.total_bits_processed,
            membrane_snr_gain=1.0,
            dp_target_stopping_steps=0.0,
            pruning_audit=IPWPruningAuditor(audit_prob=0.0).summary(),
            actual_fitness_calls=objective.actual_fitness_calls,
            queried_phenotypes=tuple(objective.query_log),
        )


def verify_zero_phase1_leakage(
    tasks: Sequence[MorphogeneticTask],
    seed_offset: int = 999111,
) -> dict[str, Any]:
    """Harness Test #2 (Noise Substitution): verify replacing hidden post-shift targets
    with random noise during Phase 1 causes ZERO change in the ENTIRE sequence of Phase-1
    queried phenotypes and summary metrics for every solver, while verifying strict metering.
    """
    solvers: list[Any] = [
        MorphogeneticEA(),
        MorphogeneticEA(enable_reduce=False),
        OneWayDevelopmentalHybrID(),
        GroupedDirectMutationEA(),
        NaiveMDLCompressionEA(),
        StaticUnmodifiedEA(),
    ]
    checked = 0
    max_diff = 0.0
    mismatches = 0
    query_seq_mismatches = 0
    total_queries_compared = 0
    metered_parity_ok = True
    rng_noise = random.Random(seed_offset)

    for idx, task in enumerate(tasks):
        t_orig = MorphogeneticTask(
            task_id=task.task_id + "_p1_orig",
            domain=task.domain,
            rho=task.rho,
            num_modules=task.num_modules,
            module_size=task.module_size,
            alphabet=task.alphabet,
            base_motif=task.base_motif,
            module_offsets=task.module_offsets,
            module_inversions=task.module_inversions,
            local_residuals=task.local_residuals,
            dormant_motif_delta=task.dormant_motif_delta,
            dormant_group_shifts=task.dormant_group_shifts,
            target_c0=task.target_c0,
            target_c1=task.target_c1,
            shifts_enabled=False,
            shift_budget_fraction=1.01,
            channel_g_sig=task.channel_g_sig,
            channel_g_noise=task.channel_g_noise,
            mdl_beta=task.mdl_beta,
            dormant_branch_bits=task.dormant_branch_bits,
            total_budget=task.total_budget,
        )
        rand_delta = tuple(rng_noise.randrange(task.alphabet) for _ in range(task.module_size))
        rand_gshift = tuple(rng_noise.randrange(task.alphabet) for _ in range(task.num_modules // 2))
        rand_c1 = tuple(rng_noise.randrange(task.alphabet) for _ in range(task.dim))
        t_noise = MorphogeneticTask(
            task_id=task.task_id + "_p1_noise",
            domain=task.domain,
            rho=task.rho,
            num_modules=task.num_modules,
            module_size=task.module_size,
            alphabet=task.alphabet,
            base_motif=task.base_motif,
            module_offsets=task.module_offsets,
            module_inversions=task.module_inversions,
            local_residuals=task.local_residuals,
            dormant_motif_delta=rand_delta,
            dormant_group_shifts=rand_gshift,
            target_c0=task.target_c0,
            target_c1=rand_c1,
            shifts_enabled=False,
            shift_budget_fraction=1.01,
            channel_g_sig=task.channel_g_sig,
            channel_g_noise=task.channel_g_noise,
            mdl_beta=task.mdl_beta,
            dormant_branch_bits=task.dormant_branch_bits,
            total_budget=task.total_budget,
        )
        for s_idx, solver in enumerate(solvers):
            run_seed = seed_offset + idx * 31 + s_idx * 997
            r1 = solver.run(t_orig, seed=run_seed, record_queries=True)
            r2 = solver.run(t_noise, seed=run_seed, record_queries=True)
            checked += 1
            total_queries_compared += len(r1.queried_phenotypes)
            if (
                r1.actual_fitness_calls != r1.phenotype_evals
                or r1.actual_fitness_calls != len(r1.queried_phenotypes)
                or r2.actual_fitness_calls != r2.phenotype_evals
                or r2.actual_fitness_calls != len(r2.queried_phenotypes)
            ):
                metered_parity_ok = False
            seq_equal = r1.queried_phenotypes == r2.queried_phenotypes
            if not seq_equal:
                query_seq_mismatches += 1
            diff = max(
                abs(r1.pre_shift_best_fitness - r2.pre_shift_best_fitness),
                abs(r1.spent_total - r2.spent_total),
                abs(r1.phenotype_evals - r2.phenotype_evals),
                abs(r1.reduce_calls - r2.reduce_calls),
            )
            if diff > max_diff:
                max_diff = diff
            if diff > 0.0 or not seq_equal:
                mismatches += 1

    return {
        "noise_substitution_passed": bool(
            mismatches == 0
            and query_seq_mismatches == 0
            and max_diff == 0.0
            and metered_parity_ok
        ),
        "pairs_checked": int(checked),
        "mismatches": int(mismatches),
        "query_sequence_mismatches": int(query_seq_mismatches),
        "exact_query_sequence_match_all": bool(query_seq_mismatches == 0),
        "total_phase1_queries_compared": int(total_queries_compared),
        "metered_eval_parity_all": bool(metered_parity_ok),
        "max_phase1_delta": float(max_diff),
    }


# =============================================================================
# 6. Phase IV Deepening Helpers: Multi-Cue Option Value, Power-SNR, CV-IPW,
#    Variational Reachability, and Live Mathlib4 / Four-Domain Synthesis Tasks
# =============================================================================


def evaluate_het_multi_cue_option_value(
    base_len: float,
    beta: float,
    rhos: Sequence[float],
    delta_fs: Sequence[float],
    dormant_lens: Sequence[float],
) -> dict[str, Any]:
    """Exact numerical mirror of Lean Theorems 21--24 (heterogeneous multi-cue option value).

    Computes optimal threshold retention mask `beta * L_i < rho_i * delta_F_i`,
    exact Naive MDL regret, and exact stationary reversal margin.
    Enforces probability and nonnegativity bounds (`0 <= rho_i <= 1`, `beta >= 0`,
    `L_i >= 0`, `delta_F_i >= 0`).
    """
    k = len(rhos)
    if not (len(delta_fs) == k and len(dormant_lens) == k):
        raise ValueError("rhos, delta_fs, and dormant_lens must share identical length")
    if math.isnan(base_len) or base_len < 0.0:
        raise ValueError(f"base_len must be >= 0, got {base_len}")
    if math.isnan(beta) or beta < 0.0:
        raise ValueError(f"beta must be >= 0, got {beta}")
    for i in range(k):
        if math.isnan(rhos[i]) or not (0.0 <= rhos[i] <= 1.0):
            raise ValueError(f"rhos[{i}] must lie in [0, 1], got {rhos[i]}")
        if math.isnan(delta_fs[i]) or delta_fs[i] < 0.0:
            raise ValueError(f"delta_fs[{i}] must be >= 0, got {delta_fs[i]}")
        if math.isnan(dormant_lens[i]) or dormant_lens[i] < 0.0:
            raise ValueError(f"dormant_lens[{i}] must be >= 0, got {dormant_lens[i]}")

    def _mdl(mask: Sequence[bool]) -> float:
        return float(
            beta * base_len
            + sum(
                (beta * dormant_lens[i]) if mask[i] else (rhos[i] * delta_fs[i])
                for i in range(k)
            )
        )

    opt_mask = [beta * dormant_lens[i] < rhos[i] * delta_fs[i] for i in range(k)]
    naive_mask = [False] * k
    full_guard_mask = [True] * k
    mdl_opt = _mdl(opt_mask)
    mdl_naive = _mdl(naive_mask)
    mdl_full = _mdl(full_guard_mask)
    adapt_regret_naive_vs_opt = sum(
        rhos[i] * delta_fs[i] for i in range(k) if opt_mask[i]
    )
    net_regret_naive_vs_opt = mdl_naive - mdl_opt
    stationary_margin = beta * sum(dormant_lens)
    return {
        "k": k,
        "opt_mask": opt_mask,
        "num_retained_opt": sum(1 for m in opt_mask if m),
        "mdl_optimal": mdl_opt,
        "mdl_naive": mdl_naive,
        "mdl_full_guard": mdl_full,
        "adaptation_regret_naive_vs_opt": float(adapt_regret_naive_vs_opt),
        "net_mdl_regret_naive_vs_opt": float(net_regret_naive_vs_opt),
        "stationary_reversal_margin": float(stationary_margin),
        "per_cue_boundaries": [
            float((beta * dormant_lens[i]) / max(1e-12, delta_fs[i])) for i in range(k)
        ],
    }


def evaluate_multistage_power_snr(
    g_info: float,
    g_dmg: float,
    g_scalar: float,
    sig: float,
    noise: float,
    max_stages: int = 6,
    n_mc_trials: int = 4000,
    seed: int = 20264101,
) -> dict[str, Any]:
    """Exact mirror of Lean Theorems 25--27 plus Monte Carlo noisy multi-stage cue decoding.

    Computes exact `m`-stage power-SNR `(g_info / g_dmg)^(2m) * (sig / noise)^2` vs.
    exact `1.0x` scalar invariance, paired with empirical BPSK-like precursor decoding
    over `m` cascaded Gaussian-perturbed membrane stages.
    """
    raw_power_snr = (sig / noise) ** 2
    rng = random.Random(seed)
    stages_out: list[dict[str, Any]] = []
    for m in range(1, max_stages + 1):
        typed_power_snr = ((g_info**m * sig) / (g_dmg**m * noise)) ** 2
        typed_gain = (g_info / g_dmg) ** (2 * m)
        scalar_power_snr = ((g_scalar**m * sig) / (g_scalar**m * noise)) ** 2
        scalar_gain = scalar_power_snr / raw_power_snr

        # Empirical noisy precursor decoding after m membrane stages:
        # True bit b in {-1, +1}; effective post-membrane signal amp = g_info^m * sig,
        # effective additive noise std = g_dmg^m * noise (plus tiny floor for numerical realism).
        amp_typed = (g_info**m) * sig
        std_typed = (g_dmg**m) * noise
        amp_scalar = (g_scalar**m) * sig
        std_scalar = (g_scalar**m) * noise
        # Also test moderate two-gate membrane (0.85, 0.35)
        amp_mod = (0.85**m) * sig
        std_mod = (0.35**m) * noise
        mod_power_snr = (amp_mod / std_mod) ** 2

        ok_typed = 0
        ok_mod = 0
        ok_scalar = 0
        for _ in range(n_mc_trials):
            bit = 1.0 if rng.random() < 0.5 else -1.0
            z = rng.gauss(0.0, 1.0)
            if (bit * amp_typed + std_typed * z) * bit > 0.0:
                ok_typed += 1
            if (bit * amp_mod + std_mod * z) * bit > 0.0:
                ok_mod += 1
            if (bit * amp_scalar + std_scalar * z) * bit > 0.0:
                ok_scalar += 1

        stages_out.append(
            {
                "stages": m,
                "raw_power_snr": float(raw_power_snr),
                "scalar_power_snr": float(scalar_power_snr),
                "scalar_power_gain": float(scalar_gain),
                "scalar_invariance_err": float(abs(scalar_power_snr - raw_power_snr)),
                "moderate_power_snr": float(mod_power_snr),
                "moderate_power_gain": float(mod_power_snr / raw_power_snr),
                "typed_power_snr": float(typed_power_snr),
                "typed_power_gain": float(typed_gain),
                "formula_match_err": float(
                    abs(typed_power_snr - typed_gain * raw_power_snr)
                ),
                "mc_decode_acc_scalar": float(ok_scalar / n_mc_trials),
                "mc_decode_acc_moderate": float(ok_mod / n_mc_trials),
                "mc_decode_acc_typed": float(ok_typed / n_mc_trials),
            }
        )

    return {
        "g_info": g_info,
        "g_dmg": g_dmg,
        "g_scalar": g_scalar,
        "sig": sig,
        "noise": noise,
        "raw_power_snr": float(raw_power_snr),
        "n_mc_trials": n_mc_trials,
        "by_stage": stages_out,
    }


def _solve_linear_ols(
    X: Sequence[Sequence[float]],
    y: Sequence[float],
    ridge: float = 1e-8,
) -> list[float]:
    """Pure-Python normal-equation OLS solver `(X^T X + ridge I) w = X^T y` via Gaussian elimination."""
    n = len(X)
    if n == 0:
        return []
    d = len(X[0])
    ata = [[0.0] * d for _ in range(d)]
    aty = [0.0] * d
    for row, yi in zip(X, y):
        for i in range(d):
            ri = float(row[i])
            aty[i] += ri * float(yi)
            for j in range(d):
                ata[i][j] += ri * float(row[j])
    for i in range(d):
        ata[i][i] += ridge
    # Augmented matrix [ata | aty]
    aug = [ata[i] + [aty[i]] for i in range(d)]
    for col in range(d):
        piv = max(range(col, d), key=lambda r: abs(aug[r][col]))
        aug[col], aug[piv] = aug[piv], aug[col]
        denom = aug[col][col]
        if abs(denom) < 1e-15:
            continue
        for j in range(col, d + 1):
            aug[col][j] /= denom
        for r in range(d):
            if r != col:
                fac = aug[r][col]
                for j in range(col, d + 1):
                    aug[r][j] -= fac * aug[col][j]
    return [float(aug[i][d]) for i in range(d)]


def _generate_causal_developmental_trajectories(
    n_trajectories: int,
    seed: int,
    tau_early: float,
) -> list[dict[str, float]]:
    """Simulate genuine step-1 -> mature developmental trajectories on MorphogeneticTask instances.

    Records ONLY causally observable step-1 features (`early_fit`, `early_homeostatic_stab`,
    `seed_bits_norm`) alongside the post-maturation ground-truth fitness `mature_fit`.
    """
    rng = random.Random(seed)
    membrane = MembraneSchedule("typed", alpha_cue=0.90, alpha_noise=0.15)
    p_corrupt = membrane.noise_corruption_probability(1.05)
    p_repair = membrane.canalization_repair_probability(1.05)

    n_tasks = 20
    tasks = [
        build_morphogenetic_task(
            task_id=f"cv_traj_{seed}_{i}",
            domain="combinatorial_circuit",
            rho=0.15,
            rng=random.Random(seed + 1000 + i),
            shifts_enabled=False,
            residual_loci=0,
        )
        for i in range(n_tasks)
    ]

    rows: list[dict[str, float]] = []
    for k in range(n_trajectories):
        task = tasks[k % n_tasks]
        alpha = task.alphabet
        # Construct a realistic mid-search seed (partly aligned with base task + mutations)
        motif = list(task.base_motif)
        group_offsets = [task.module_offsets[2 * g] for g in range(task.num_modules // 2)]
        group_invs = [task.module_inversions[2 * g] for g in range(task.num_modules // 2)]
        # Perturb 0..4 motif/group parameters randomly to span good and poor candidates
        n_errs = rng.choices([0, 1, 2, 3, 4], weights=[0.18, 0.25, 0.25, 0.18, 0.14])[0]
        for _ in range(n_errs):
            if rng.random() < 0.55:
                pos = rng.randrange(len(motif))
                motif[pos] = (motif[pos] + rng.randrange(1, alpha)) % alpha
            else:
                g = rng.randrange(len(group_offsets))
                group_offsets[g] = (group_offsets[g] + rng.randrange(1, alpha)) % alpha
        is_lb = rng.random() < 0.35
        sd = GenerativeSeed(
            motif=motif,
            group_offsets=group_offsets,
            group_inversions=group_invs,
            residuals={},
            dormant_motif_delta=[1] * task.module_size,
            dormant_group_shifts=[0] * (task.num_modules // 2),
            late_bloomer_stage=2 if is_lb else 0,
        )
        clean_phen = sd.express_clean("c0", alpha)
        work_phen = list(clean_phen)
        for i in range(task.dim):
            if rng.random() < p_corrupt:
                work_phen[i] = (work_phen[i] + rng.randrange(1, alpha)) % alpha
        if is_lb:
            for i in range(task.dim):
                work_phen[i] = (work_phen[i] + 2) % alpha
        # Step 1 canalization
        for i in range(task.dim):
            if work_phen[i] != clean_phen[i] and rng.random() < p_repair:
                work_phen[i] = clean_phen[i]

        early_fit = float(task.fitness(work_phen, "c0"))
        early_stab = sum(1 for a, b in zip(work_phen, clean_phen) if a == b) / float(task.dim)
        seed_bits_norm = sd.description_bits() / 80.0

        mature_phen = _finish_canalization_phenotype(
            cur_phen=work_phen,
            clean_phen=clean_phen,
            start_step=1,
            stop_step=5,
            is_late_bloomer=is_lb,
            late_bloomer_stage=sd.late_bloomer_stage,
            p_repair=p_repair,
            membrane_mode="typed",
            loc_rng=rng,
        )
        mature_fit = float(task.fitness(mature_phen, "c0"))
        if early_fit < tau_early:
            rows.append(
                {
                    "early_fit": early_fit,
                    "early_stab": float(early_stab),
                    "seed_bits_norm": float(seed_bits_norm),
                    "mature_fit": mature_fit,
                    "is_late_bloomer": 1.0 if is_lb else 0.0,
                }
            )
    return rows


def evaluate_control_variate_ipw_and_late_bloomers(
    n_trajectories: int = 5000,
    audit_rates: Sequence[float] = (0.05, 0.10, 0.18, 0.30, 0.50),
    seed: int = 20264102,
) -> dict[str, Any]:
    """Empirical mirror of Lean Theorems 28--31: late-bloomer recall & CV-IPW variance reduction.

    Enforces strict IPW audit probability bounds `0 < q <= 1` on every `q in audit_rates`.
    Separates:
      1. `synthetic_mature_outcome_calibration` (also exposed in top-level `by_q` for
         backward compatibility, explicitly tagged as synthetic calibration): verifies the
         exact algebraic CV-IPW variance identity under an exogenous correlated proxy.
      2. `causal_early_observation_proxy_oos`: trains an OLS control-variate proxy STRICTLY
         from causally available step-1 observables on separate training trajectories and
         evaluates honest out-of-sample CV-IPW variance reduction on disjoint test trajectories.
    """
    if n_trajectories < 10:
        raise ValueError(f"n_trajectories must be >= 10, got {n_trajectories}")
    for q in audit_rates:
        if math.isnan(q) or not (0.0 < float(q) <= 1.0):
            raise ValueError(
                f"CV-IPW audit rate q must satisfy strictly 0 < q <= 1, got q={q}"
            )

    rng = random.Random(seed)
    tau = 0.50
    # Part 1: Synthetic calibration verifying exact CV-IPW identity under known correlated proxy
    early_vals = [0.18 + 0.24 * rng.random() for _ in range(n_trajectories)]
    mature_vals = [0.64 + 0.30 * rng.random() for _ in range(n_trajectories)]
    # Explicitly labeled synthetic calibration proxy constructed from mature outcomes
    cv_proxies = [
        max(0.0, min(1.0, 0.78 * v + rng.gauss(0.0, 0.06))) for v in mature_vals
    ]
    true_mean = sum(mature_vals) / n_trajectories
    mean_v2 = sum(v * v for v in mature_vals) / n_trajectories
    mean_res2 = sum((v - p) ** 2 for v, p in zip(mature_vals, cv_proxies)) / n_trajectories

    # Deterministic early-deadline culling at threshold tau -> 0% recall!
    det_accepted = sum(1 for e in early_vals if e >= tau)
    by_q: list[dict[str, Any]] = []
    for q in audit_rates:
        auditor_check = IPWPruningAuditor(audit_prob=float(q))
        _ = auditor_check.ipw_weight()
        loc_rng = random.Random(seed + int(round(q * 10000)))
        plain_ests: list[float] = []
        cv_ests: list[float] = []
        rescued = 0
        for v, p in zip(mature_vals, cv_proxies):
            if loc_rng.random() < q:
                rescued += 1
                plain_ests.append(v / q)
                cv_ests.append(p + (v - p) / q)
            else:
                plain_ests.append(0.0)
                cv_ests.append(p)
        plain_mean = sum(plain_ests) / n_trajectories
        cv_mean = sum(cv_ests) / n_trajectories
        plain_emp_var = sum((x - plain_mean) ** 2 for x in plain_ests) / n_trajectories
        cv_emp_var = sum((x - cv_mean) ** 2 for x in cv_ests) / n_trajectories
        theo_plain_var = ((1.0 - q) / q) * mean_v2
        theo_cv_var = ((1.0 - q) / q) * mean_res2
        by_q.append(
            {
                "q": float(q),
                "det_recall": float(det_accepted / n_trajectories),
                "ipw_recall": float(rescued / n_trajectories),
                "true_mean": float(true_mean),
                "plain_ipw_mean": float(plain_mean),
                "plain_ipw_bias": float(plain_mean - true_mean),
                "cv_ipw_mean": float(cv_mean),
                "cv_ipw_bias": float(cv_mean - true_mean),
                "theo_plain_var": float(theo_plain_var),
                "emp_plain_var": float(plain_emp_var),
                "theo_cv_var": float(theo_cv_var),
                "emp_cv_var": float(cv_emp_var),
                "variance_reduction_factor": float(
                    plain_emp_var / max(1e-12, cv_emp_var)
                ),
            }
        )

    # Part 2: Genuine CAUSAL early-observation proxy trained strictly on separate trajectories
    causal_tau = 0.55
    n_sim = max(1500, n_trajectories)
    train_rows = _generate_causal_developmental_trajectories(
        n_trajectories=n_sim, seed=seed + 50001, tau_early=causal_tau
    )
    test_rows = _generate_causal_developmental_trajectories(
        n_trajectories=n_sim, seed=seed + 90001, tau_early=causal_tau
    )

    def _feat(row: dict[str, float]) -> list[float]:
        return [
            1.0,
            row["early_fit"],
            row["early_stab"],
            row["early_fit"] * row["early_stab"],
            row["seed_bits_norm"],
        ]

    X_train = [_feat(r) for r in train_rows]
    y_train = [r["mature_fit"] for r in train_rows]
    weights = _solve_linear_ols(X_train, y_train)

    test_mature = [r["mature_fit"] for r in test_rows]
    test_preds = [
        max(0.0, min(1.0, sum(w * x for w, x in zip(weights, _feat(r)))))
        for r in test_rows
    ]
    n_test = len(test_rows)
    test_true_mean = sum(test_mature) / max(1, n_test)
    test_mean_v2 = sum(v * v for v in test_mature) / max(1, n_test)
    test_mean_res2 = sum((v - p) ** 2 for v, p in zip(test_mature, test_preds)) / max(1, n_test)
    test_var_y = sum((v - test_true_mean) ** 2 for v in test_mature) / max(1, n_test)
    oos_r2 = 1.0 - (test_mean_res2 / max(1e-12, test_var_y))

    causal_by_q: list[dict[str, Any]] = []
    for q in audit_rates:
        loc_rng = random.Random(seed + 77000 + int(round(q * 10000)))
        plain_ests_c: list[float] = []
        cv_ests_c: list[float] = []
        rescued_c = 0
        for v, p in zip(test_mature, test_preds):
            if loc_rng.random() < q:
                rescued_c += 1
                plain_ests_c.append(v / q)
                cv_ests_c.append(p + (v - p) / q)
            else:
                plain_ests_c.append(0.0)
                cv_ests_c.append(p)
        pm = sum(plain_ests_c) / max(1, n_test)
        cm = sum(cv_ests_c) / max(1, n_test)
        pv = sum((x - pm) ** 2 for x in plain_ests_c) / max(1, n_test)
        cv_v = sum((x - cm) ** 2 for x in cv_ests_c) / max(1, n_test)
        causal_by_q.append(
            {
                "q": float(q),
                "det_recall": 0.0,
                "ipw_recall": float(rescued_c / max(1, n_test)),
                "true_mean": float(test_true_mean),
                "plain_ipw_mean": float(pm),
                "plain_ipw_bias": float(pm - test_true_mean),
                "cv_ipw_mean": float(cm),
                "cv_ipw_bias": float(cm - test_true_mean),
                "theo_plain_var": float(((1.0 - q) / q) * test_mean_v2),
                "emp_plain_var": float(pv),
                "theo_cv_var": float(((1.0 - q) / q) * test_mean_res2),
                "emp_cv_var": float(cv_v),
                "variance_reduction_factor": float(pv / max(1e-12, cv_v)),
            }
        )

    return {
        "n_trajectories": n_trajectories,
        "early_threshold_tau": tau,
        "deterministic_accepted_count": det_accepted,
        "deterministic_recall": float(det_accepted / n_trajectories),
        "true_mature_mean": float(true_mean),
        "proxy_type": "synthetic_mature_outcome_calibration",
        "is_synthetic_calibration": True,
        "q_bounds_enforced": "0 < q <= 1",
        "by_q": by_q,
        "synthetic_mature_outcome_calibration": {
            "description": (
                "Synthetic calibration proxy p_i = clip(0.78 * mature_i + N(0, 0.06^2)) "
                "verifying the exact algebraic CV-IPW variance reduction identity."
            ),
            "is_synthetic_calibration": True,
            "by_q": by_q,
        },
        "causal_early_observation_proxy_oos": {
            "description": (
                "Causal OLS control-variate proxy trained strictly on separate training "
                "developmental trajectories using ONLY step-1 observables (early_fit, "
                "early_homeostatic_stability, interaction, seed_bits) and evaluated "
                "out-of-sample on disjoint held-out test trajectories."
            ),
            "is_synthetic_calibration": False,
            "causal_early_threshold_tau": causal_tau,
            "train_total_trajectories": n_sim,
            "train_pruned_count": len(train_rows),
            "test_total_trajectories": n_sim,
            "test_pruned_count": n_test,
            "test_true_mature_mean": float(test_true_mean),
            "test_late_bloomer_fraction": float(
                sum(r["is_late_bloomer"] for r in test_rows) / max(1, n_test)
            ),
            "fitted_ols_weights": [round(w, 6) for w in weights],
            "oos_proxy_r2": float(oos_r2),
            "by_q": causal_by_q,
        },
    }


def evaluate_variational_reachability_scaling(
    k_values: Sequence[int] = (2, 4, 6, 8, 12, 16),
    alphabet: int = 4,
    n_trials: int = 400,
    seed: int = 20264103,
) -> list[dict[str, Any]]:
    """Exact mirror of Lean Theorems 32--34 plus Monte Carlo reachability step comparison.

    Measures exact coordinated `k`-module shift Hamming distance (`k` direct vs. `1` seed)
    and empirical black-box hill-climb evaluations to traverse a coordinated `k`-module shift.
    """
    rng = random.Random(seed)
    rows: list[dict[str, Any]] = []
    for k in k_values:
        # Exact theoretical distances (Lean Theorems 32--34)
        direct_dist = k
        seed_dist = 1
        # Empirical (1+1)-EA hill climb from unfolded motif m1=0 to m2=2 across k modules
        # (with injective per-module shift inst_i(m) = (m + i) % alphabet).
        # Direct search mutates 1 random module per step; compressed seed search mutates the
        # single shared motif allele!
        direct_evals: list[int] = []
        seed_evals: list[int] = []
        for _ in range(n_trials):
            # Direct (1+1)-EA over k modules
            state = [i % alphabet for i in range(k)]
            target = [(2 + i) % alphabet for i in range(k)]
            cur_match = sum(1 for a, b in zip(state, target) if a == b)
            steps = 0
            while cur_match < k and steps < 500:
                steps += 1
                pos = rng.randrange(k)
                old_v = state[pos]
                new_v = (old_v + rng.randrange(1, alphabet)) % alphabet
                if new_v == target[pos] and old_v != target[pos]:
                    state[pos] = new_v
                    cur_match += 1
            direct_evals.append(steps)

            # Compressed single-seed (1+1)-EA over 1 shared motif
            m_cur = 0
            s_steps = 0
            while m_cur != 2 and s_steps < 50:
                s_steps += 1
                cand = (m_cur + rng.randrange(1, alphabet)) % alphabet
                if cand == 2:
                    m_cur = cand
            seed_evals.append(s_steps)

        mean_dir = sum(direct_evals) / n_trials
        mean_sd = sum(seed_evals) / n_trials
        rows.append(
            {
                "k_modules": int(k),
                "exact_direct_hamming_dist": int(direct_dist),
                "exact_seed_mut_dist": int(seed_dist),
                "distance_compression_ratio": float(direct_dist / seed_dist),
                "emp_direct_evals_mean": float(mean_dir),
                "emp_seed_evals_mean": float(mean_sd),
                "emp_eval_speedup": float(mean_dir / max(1e-9, mean_sd)),
            }
        )
    return rows


def extract_mathlib4_proof_skeleton_corpus(
    mathlib_root: str | None = None,
) -> dict[str, Any]:
    """Scan live `mathlib4` Lean source files to extract real modular proof-skeleton motifs.

    Maps proof-body tactic/term primitives into 4 canonical Lean 4 tactic classes:
      0: definitional/simplification (`rfl`, `simp`, `dsimp`, `norm_num`, `decide`)
      1: equational rewrite/exact (`rw`, `simp_rw`, `calc`, `exact`, `congr`)
      2: structural introduction/refinement (`intro`, `apply`, `refine`, `ext`, `constructor`, `rcases`, `cases`, `induction`, `fun`)
      3: algebraic/automation (`ring`, `abel`, `group`, `linarith`, `omega`, `aesop`, `mul_`, `add_`, `inv_`, `pow_`)
    """
    import hashlib
    import re

    if mathlib_root is None:
        candidates: list[pathlib.Path] = []
        if os.environ.get("NOETARIUM_MATHLIB_DIR"):
            candidates.append(pathlib.Path(os.environ["NOETARIUM_MATHLIB_DIR"]))
        data_root = pathlib.Path(os.environ.get("NOETARIUM_DATA_DIR", "/tmp/wave1_data"))
        candidates.append(data_root / "p05" / "mathlib_T0" / "Mathlib")
        if os.environ.get("NOETARIUM_LEAN_WORKDIR"):
            candidates.append(
                pathlib.Path(os.environ["NOETARIUM_LEAN_WORKDIR"])
                / ".lake"
                / "packages"
                / "mathlib"
                / "Mathlib"
            )
        candidates.append(
            pathlib.Path("/tmp/noetarium-lean/.lake/packages/mathlib/Mathlib")
        )
        root = next((c for c in candidates if (c / "Algebra" / "Group").is_dir()), candidates[0])
    else:
        root = pathlib.Path(mathlib_root)
    subdirs = [root / "Algebra" / "Group", root / "Algebra" / "Order" / "Group"]
    lean_files: list[pathlib.Path] = []
    for sd in subdirs:
        if sd.exists():
            lean_files.extend(sorted(sd.glob("*.lean")))

    token_patterns = [
        (0, re.compile(r"\b(?:rfl|simp|dsimp|norm_num|decide)\b")),
        (1, re.compile(r"\b(?:rw|simp_rw|calc|exact|congr)\b")),
        (2, re.compile(r"\b(?:intro|apply|refine|ext|constructor|rcases|cases|induction|fun)\b")),
        (3, re.compile(r"\b(?:ring|abel|group|linarith|nlinarith|omega|aesop|mul_[A-Za-z0-9_]+|add_[A-Za-z0-9_]+|inv_[A-Za-z0-9_]+|pow_[A-Za-z0-9_]+)\b")),
    ]
    thm_re = re.compile(
        r"(?:theorem|lemma)\s+([A-Za-z0-9_'.]+)[\s\S]{0,420}?:=\s*"
        r"(?:by\b([\s\S]{0,360}?)(?=\n(?:theorem|lemma|def|section|end|@\[|/-)|\Z)|([^\n]+))"
    )

    class_counts = [0, 0, 0, 0]
    file_motifs: list[dict[str, Any]] = []
    total_theorems = 0
    sig_hasher = hashlib.sha256()

    for fpath in lean_files:
        text = fpath.read_text(encoding="utf-8", errors="ignore")
        file_tokens: list[int] = []
        f_thms = 0
        for m in thm_re.finditer(text):
            name = m.group(1)
            body = (m.group(2) or m.group(3) or "").strip()
            if not body:
                continue
            f_thms += 1
            # Extract ordered tactic-class occurrences inside this theorem proof body
            hits: list[tuple[int, int]] = []
            for cls_id, pat in token_patterns:
                for tm in pat.finditer(body):
                    hits.append((tm.start(), cls_id))
            hits.sort(key=lambda x: x[0])
            seq = [c for _, c in hits[:5]]
            if not seq:
                seq = [1]
            for c in seq:
                class_counts[c] += 1
                file_tokens.append(c)
            sig_hasher.update(f"{fpath.name}:{name}:{seq}\n".encode("utf-8"))

        if f_thms >= 8 and len(file_tokens) >= 15:
            total_theorems += f_thms
            # Extract dominant 5-step tactic skeleton motif from this mathlib4 file
            ngrams: dict[tuple[int, ...], int] = {}
            for idx in range(len(file_tokens) - 4):
                ng = tuple(file_tokens[idx : idx + 5])
                ngrams[ng] = ngrams.get(ng, 0) + 1
            top_motif = max(ngrams.items(), key=lambda kv: (kv[1], kv[0]))[0]
            # Ensure non-degenerate variation across motif positions if file is single-tactic
            if len(set(top_motif)) == 1 and len(ngrams) > 1:
                varied = [kv for kv in ngrams.items() if len(set(kv[0])) >= 2]
                if varied:
                    top_motif = max(varied, key=lambda kv: (kv[1], kv[0]))[0]
            file_motifs.append(
                {
                    "file": str(fpath.relative_to(root)),
                    "theorem_count": f_thms,
                    "token_count": len(file_tokens),
                    "dominant_5gram_motif": list(top_motif),
                    "unique_5grams": len(ngrams),
                }
            )

    return {
        "live_mathlib4_mounted": len(lean_files) > 0,
        "files_scanned": len(lean_files),
        "qualified_modules": len(file_motifs),
        "total_theorems_extracted": total_theorems,
        "tactic_class_counts": {
            "0_simp_rfl": class_counts[0],
            "1_rw_exact": class_counts[1],
            "2_intro_apply_refine": class_counts[2],
            "3_algebra_automation": class_counts[3],
        },
        "corpus_signature_sha256": sig_hasher.hexdigest(),
        "module_motifs": file_motifs,
    }


def _eval_5gate_boolean_truth_table(gates: tuple[int, int, int, int, int]) -> int:
    """Evaluate a 5-gate 4-input Boolean subcircuit over all 16 input combinations.

    Returns a 16-bit integer encoding the exact truth table of the circuit:
      w0 = gate0(x0, x1), w1 = gate1(x2, x3), w2 = gate2(w0, x2),
      w3 = gate3(x1, w1), out = gate4(w2, w3),
    where gate code in {0: AND, 1: OR, 2: XOR, 3: NAND}.
    """
    g0, g1, g2, g3, g4 = gates

    def _op(g: int, a: int, b: int) -> int:
        if g == 0:
            return a & b
        if g == 1:
            return a | b
        if g == 2:
            return a ^ b
        return 1 - (a & b)

    tt = 0
    for inp in range(16):
        x0 = inp & 1
        x1 = (inp >> 1) & 1
        x2 = (inp >> 2) & 1
        x3 = (inp >> 3) & 1
        w0 = _op(g0, x0, x1)
        w1 = _op(g1, x2, x3)
        w2 = _op(g2, w0, x2)
        w3 = _op(g3, x1, w1)
        out = _op(g4, w2, w3)
        tt |= out << inp
    return tt


_BOOL_TT_CACHE: dict[tuple[int, int, int, int, int], int] = {}


def _get_bool_tt_table() -> dict[tuple[int, int, int, int, int], int]:
    if not _BOOL_TT_CACHE:
        for g0 in range(4):
            for g1 in range(4):
                for g2 in range(4):
                    for g3 in range(4):
                        for g4 in range(4):
                            key = (g0, g1, g2, g3, g4)
                            _BOOL_TT_CACHE[key] = _eval_5gate_boolean_truth_table(key)
    return _BOOL_TT_CACHE


def _simulate_module_controller_response(
    gains: tuple[int, int, int, int, int], plant_sign: float
) -> tuple[float, float, float, float, float, float]:
    """Simulate a 6-step closed-loop discrete-time 2nd-order plant controlled by 5 discrete taps.

    `gains` encodes `(k_p, k_d, k_i, u_ff, d_damp)` over `{0, 1, 2, 3}`; `plant_sign` (+1 or -1)
    captures actuator polarity / stiffness regime. Returns the 6-step state trajectory.
    """
    kp = 0.22 + 0.18 * gains[0]
    kd = 0.10 + 0.14 * gains[1]
    ki = 0.04 + 0.07 * gains[2]
    uff = -0.30 + 0.22 * gains[3]
    damp = 0.08 + 0.10 * gains[4]
    x = 1.0
    v = 0.0
    integ = 0.0
    traj: list[float] = []
    for _ in range(6):
        err = -x
        integ = max(-2.0, min(2.0, integ + 0.25 * err))
        u = plant_sign * (kp * err - kd * v + ki * integ + uff)
        a = -0.45 * x - damp * v + 0.65 * u
        v = max(-3.0, min(3.0, v + 0.25 * a))
        x = max(-3.0, min(3.0, x + 0.25 * v))
        traj.append(x)
    return (traj[0], traj[1], traj[2], traj[3], traj[4], traj[5])


_CTRL_TRAJ_CACHE: dict[tuple[int, int, int, int, int, int], tuple[float, ...]] = {}


def _get_ctrl_traj(gains: tuple[int, int, int, int, int], sign_idx: int) -> tuple[float, ...]:
    key = (gains[0], gains[1], gains[2], gains[3], gains[4], sign_idx)
    res = _CTRL_TRAJ_CACHE.get(key)
    if res is None:
        res = _simulate_module_controller_response(gains, 1.0 if sign_idx == 0 else -1.0)
        _CTRL_TRAJ_CACHE[key] = res
    return res


@dataclass(frozen=True)
class DomainSpecificMorphogeneticTask(MorphogeneticTask):
    """Domain-native black-box synthesis task extending `MorphogeneticTask`.

    Supports genuine domain-specific phenotypic evaluators across four dynamic domains:
      - `multi_cue_arena`: coupled modular hidden-matching shift arena
      - `boolean_symbolic_grammar`: 8x5-gate 4-input Boolean circuit truth-table synthesis
      - `dynamical_controller`: 8-node coupled 2nd-order discrete-time plant control
      - `mathlib4_proof_skeleton`: live `mathlib4`-derived modular Lean tactic skeleton synthesis
    """

    domain_kind: str = "multi_cue_arena"
    source_metadata: str = ""

    def fitness(self, phenotype: Sequence[int], cue: Literal["c0", "c1"]) -> float:
        target = self.target_c0 if cue == "c0" else self.target_c1
        if self.domain_kind == "boolean_symbolic_grammar":
            tt_map = _get_bool_tt_table()
            tt_matches = 0
            allele_matches = 0
            exact_mod = 0
            for m in range(self.num_modules):
                s = m * self.module_size
                p_tup = (
                    phenotype[s],
                    phenotype[s + 1],
                    phenotype[s + 2],
                    phenotype[s + 3],
                    phenotype[s + 4],
                )
                t_tup = (
                    target[s],
                    target[s + 1],
                    target[s + 2],
                    target[s + 3],
                    target[s + 4],
                )
                xor_bits = tt_map[p_tup] ^ tt_map[t_tup]
                tt_matches += 16 - xor_bits.bit_count()
                mod_ok = True
                for i in range(5):
                    if p_tup[i] == t_tup[i]:
                        allele_matches += 1
                    else:
                        mod_ok = False
                if mod_ok:
                    exact_mod += 1
            tt_acc = tt_matches / float(16 * self.num_modules)
            al_acc = allele_matches / float(self.dim)
            md_acc = exact_mod / float(self.num_modules)
            return 0.50 * tt_acc + 0.35 * al_acc + 0.15 * md_acc

        if self.domain_kind == "dynamical_controller":
            sign_idx = 0 if cue == "c0" else 1
            total_sq_err = 0.0
            allele_matches = 0
            for m in range(self.num_modules):
                s = m * self.module_size
                p_tup = (
                    phenotype[s],
                    phenotype[s + 1],
                    phenotype[s + 2],
                    phenotype[s + 3],
                    phenotype[s + 4],
                )
                t_tup = (
                    target[s],
                    target[s + 1],
                    target[s + 2],
                    target[s + 3],
                    target[s + 4],
                )
                p_tr = _get_ctrl_traj(p_tup, sign_idx)
                t_tr = _get_ctrl_traj(t_tup, sign_idx)
                for a, b in zip(p_tr, t_tr):
                    d = a - b
                    total_sq_err += d * d
                for i in range(5):
                    if p_tup[i] == t_tup[i]:
                        allele_matches += 1
            mse = total_sq_err / float(6 * self.num_modules)
            dyn_score = math.exp(-3.2 * mse)
            al_acc = allele_matches / float(self.dim)
            return 0.55 * dyn_score + 0.45 * al_acc

        if self.domain_kind == "mathlib4_proof_skeleton":
            # Prefix-weighted tactic-script validity + complete lemma closure
            prefix_score = 0.0
            closed_lemmas = 0
            allele_matches = 0
            for m in range(self.num_modules):
                s = m * self.module_size
                p_len = 0
                still_valid = True
                for i in range(self.module_size):
                    ok = phenotype[s + i] == target[s + i]
                    if ok:
                        allele_matches += 1
                    if still_valid and ok:
                        p_len += 1
                    else:
                        still_valid = False
                prefix_score += p_len / float(self.module_size)
                if p_len == self.module_size:
                    closed_lemmas += 1
            pref_acc = prefix_score / float(self.num_modules)
            al_acc = allele_matches / float(self.dim)
            close_acc = closed_lemmas / float(self.num_modules)
            return 0.40 * pref_acc + 0.45 * al_acc + 0.15 * close_acc

        # Default: multi_cue_arena (exact coupled hidden-matching + macro-pair alignment bonus)
        matches = sum(1 for a, b in zip(phenotype, target) if a == b)
        full_modules = 0
        coupled_pairs = 0
        for g in range(self.num_modules // 2):
            ok_pair = True
            for dm in (0, 1):
                m = 2 * g + dm
                s = m * self.module_size
                if all(phenotype[i] == target[i] for i in range(s, s + self.module_size)):
                    full_modules += 1
                else:
                    ok_pair = False
            if ok_pair:
                coupled_pairs += 1
        allele_acc = matches / float(self.dim)
        module_acc = full_modules / float(self.num_modules)
        pair_acc = coupled_pairs / float(self.num_modules // 2)
        return 0.72 * allele_acc + 0.16 * module_acc + 0.12 * pair_acc


def build_curiosity_domain_task(
    task_id: str,
    domain_kind: Literal[
        "multi_cue_arena",
        "boolean_symbolic_grammar",
        "dynamical_controller",
        "mathlib4_proof_skeleton",
    ],
    rho: float,
    rng: random.Random,
    shifts_enabled: bool = True,
    residual_loci: int = 0,
    total_budget: float = 280.0,
    dormant_branch_bits: float = 18.0,
    mdl_beta: float = 0.0022,
    seeded_base_motif: Sequence[int] | None = None,
    source_metadata: str = "",
) -> DomainSpecificMorphogeneticTask:
    """Construct a domain-native synthesis task for Experiment A or Experiment B."""
    base = build_morphogenetic_task(
        task_id=task_id,
        domain="combinatorial_circuit",
        rho=rho,
        rng=rng,
        shifts_enabled=shifts_enabled,
        residual_loci=residual_loci,
        total_budget=total_budget,
    )
    if seeded_base_motif is not None and len(seeded_base_motif) == base.module_size:
        motif = tuple(int(x) % base.alphabet for x in seeded_base_motif)
        target_c0: list[int] = []
        for m in range(base.num_modules):
            sign = -1 if base.module_inversions[m] == 1 else 1
            off = base.module_offsets[m]
            for i in range(base.module_size):
                g = (
                    sign * motif[i]
                    + off
                    + base.local_residuals[m * base.module_size + i]
                ) % base.alphabet
                target_c0.append(g)
        target_c1: list[int] = []
        for m in range(base.num_modules):
            for i in range(base.module_size):
                idx = m * base.module_size + i
                delta = (
                    base.dormant_motif_delta[i] + base.dormant_group_shifts[m // 2]
                ) % base.alphabet
                target_c1.append((target_c0[idx] + delta) % base.alphabet)
    else:
        motif = base.base_motif
        target_c0 = list(base.target_c0)
        target_c1 = list(base.target_c1)

    channel_map = {
        "multi_cue_arena": (0.36, 1.04),
        "boolean_symbolic_grammar": (0.35, 1.05),
        "dynamical_controller": (0.34, 1.06),
        "mathlib4_proof_skeleton": (0.36, 1.03),
    }
    g_sig, g_noise = channel_map[domain_kind]

    return DomainSpecificMorphogeneticTask(
        task_id=base.task_id,
        domain=base.domain,
        rho=rho,
        num_modules=base.num_modules,
        module_size=base.module_size,
        alphabet=base.alphabet,
        base_motif=motif,
        module_offsets=base.module_offsets,
        module_inversions=base.module_inversions,
        local_residuals=base.local_residuals,
        dormant_motif_delta=base.dormant_motif_delta,
        dormant_group_shifts=base.dormant_group_shifts,
        target_c0=tuple(target_c0),
        target_c1=tuple(target_c1),
        shifts_enabled=shifts_enabled,
        shift_budget_fraction=base.shift_budget_fraction,
        channel_g_sig=g_sig,
        channel_g_noise=g_noise,
        mdl_beta=mdl_beta,
        dormant_branch_bits=dormant_branch_bits,
        total_budget=total_budget,
        domain_kind=domain_kind,
        source_metadata=source_metadata,
    )


# =============================================================================
# 8. Phase VIII (v5) Cue Round-Trip, Exogenous-Shift 2x2 Factorial & Seed-Bank Audit
# =============================================================================


def run_p21_causal_attribution_factorial(
    tasks: Sequence[MorphogeneticTask],
    n_seed_banks: int = 10,
    exogenous_shift_gen: int = 15,
) -> dict[str, Any]:
    """Run controlled causal-attribution diagnostics separating pass pricing, operator
    presence, cue-aware reduction, and optimization seed schedules (Review X P21).

    Components:
      1. Deterministic cue-1 round-trip audit comparing cue-aware reduction (`cue="c1"`)
         against legacy unadjusted reduction (`cue="c0"` on `c1` phenotype).
      2. Spend-clock multi-seed-bank sensitivity (`n_seed_banks` independent common-seed
         banks across all `tasks`) for 4 matched variants:
           - `legacy_double_cue_paid`: `enable_reduce=True, cue_aware_reduce=False, cost=3.2`
           - `cue_aware_paid`: `enable_reduce=True, cue_aware_reduce=True, cost=3.2`
           - `no_reduce_free`: `enable_reduce=False, cost=3.2` (0 pass charges)
           - `cue_aware_free_pass`: `enable_reduce=True, cue_aware_reduce=True, cost=0.0`
      3. Exogenous-shift-clock (`exogenous_shift_gen`) 2x2 factorial crossing:
           - Operator Presence (`enable_reduce in {True, False}`) x
           - Matched Pass Charge (`reduce_pass_cost in {3.2, 0.0}`)
         PLUS `legacy_double_cue_paid` under the SAME frozen shift generation so shift
         timing is completely decoupled from spend!
      4. Strict `MeteredObjective` parity (`actual_fitness_calls == phenotype_evals <= budget`
         and `spent_total <= total_budget + 1e-6`) verified on EVERY run.
    """
    n_tasks = len(tasks)
    if n_tasks == 0:
        raise ValueError("tasks must be non-empty")

    # 1. Exact deterministic cue-1 round-trip witness (Review X P21)
    s_witness = GenerativeSeed([0] * 5, [0] * 4, [0] * 4, {}, [1] * 5, [0] * 4)
    p_c1_clean = s_witness.express_clean("c1")
    p_c0_clean = s_witness.express_clean("c0")
    r_fixed = reduce_phenotype_to_seed(p_c1_clean, tasks[0], s_witness, True, random.Random(0), cue="c1")
    r_legacy = reduce_phenotype_to_seed(p_c1_clean, tasks[0], s_witness, True, random.Random(0), cue="c0")
    roundtrip_witness = {
        "input_c1_symbols": sorted(set(p_c1_clean)),
        "cue_aware_roundtrip_c1_symbols": sorted(set(r_fixed.express_clean("c1"))),
        "cue_aware_roundtrip_c0_symbols": sorted(set(r_fixed.express_clean("c0"))),
        "cue_aware_c1_exact": bool(r_fixed.express_clean("c1") == p_c1_clean),
        "cue_aware_c0_exact": bool(r_fixed.express_clean("c0") == p_c0_clean),
        "cue_aware_residuals": len(r_fixed.residuals),
        "legacy_unadjusted_c1_symbols": sorted(set(r_legacy.express_clean("c1"))),
        "legacy_double_cue_bug_reproduced": bool(r_legacy.express_clean("c1") == [2] * tasks[0].dim),
    }
    assert roundtrip_witness["cue_aware_c1_exact"] and roundtrip_witness["cue_aware_c0_exact"]
    assert roundtrip_witness["legacy_double_cue_bug_reproduced"]

    def _run_bank(solver: MorphogeneticEA, offset: int) -> tuple[list[float], dict[str, int]]:
        scores: list[float] = []
        counts = {
            "post_calls": 0,
            "post_clean": 0,
            "post_mismatch": 0,
            "clean_mismatch": 0,
            "clean_within_cap": 0,
            "clean_within_cap_mismatch": 0,
            "evals": 0,
        }
        for i, t in enumerate(tasks):
            out = solver.run(t, seed=20263000 + 17 * i + offset)
            assert out.actual_fitness_calls == out.phenotype_evals <= t.total_budget
            assert out.spent_total <= t.total_budget + 1e-6
            scores.append(float(out.post_shift_final_fitness))
            counts["post_calls"] += int(out.post_shift_reduce_calls)
            counts["post_clean"] += int(out.post_shift_reduce_clean_inputs)
            counts["post_mismatch"] += int(out.post_shift_reduce_mismatches)
            counts["clean_mismatch"] += int(out.post_shift_reduce_clean_mismatches)
            counts["clean_within_cap"] += int(out.post_shift_reduce_clean_within_cap_inputs)
            counts["clean_within_cap_mismatch"] += int(out.post_shift_reduce_clean_within_cap_mismatches)
            counts["evals"] += int(out.actual_fitness_calls)
        return scores, counts

    def _summarize_contrast(arm_banks: list[list[float]], ref_banks: list[list[float]]) -> dict[str, Any]:
        # Task-level mean differences across banks, SE = sd(task_diffs) / sqrt(n_tasks)
        bank_means = [
            statistics.mean(a - b for a, b in zip(ab, rb))
            for ab, rb in zip(arm_banks, ref_banks)
        ]
        task_diffs = [
            statistics.mean(arm_banks[b][i] - ref_banks[b][i] for b in range(len(arm_banks)))
            for i in range(n_tasks)
        ]
        mean_diff = statistics.mean(task_diffs)
        se_diff = statistics.stdev(task_diffs) / math.sqrt(n_tasks) if n_tasks > 1 else 0.0
        return {
            "mean_diff": round(mean_diff, 6),
            "task_cluster_se": round(se_diff, 6),
            "min_bank_diff": round(min(bank_means), 6),
            "max_bank_diff": round(max(bank_means), 6),
        }

    # 2. Spend-clock multi-seed-bank sensitivity (common seed within each task & bank)
    spend_arms = {
        "legacy_double_cue_paid": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=3.2), enable_reduce=True, cue_aware_reduce=False
        ),
        "cue_aware_paid": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=3.2), enable_reduce=True, cue_aware_reduce=True
        ),
        "no_reduce_free": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=3.2), enable_reduce=False, cue_aware_reduce=True
        ),
        "cue_aware_free_pass": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=0.0), enable_reduce=True, cue_aware_reduce=True
        ),
    }
    spend_scores: dict[str, list[list[float]]] = {k: [] for k in spend_arms}
    spend_counts_bank0: dict[str, dict[str, int]] = {}
    bank_offsets = [0] + [1_000_000 + 100_000 * j for j in range(max(0, n_seed_banks - 1))]
    for b_idx, off in enumerate(bank_offsets):
        for arm_name, solver in spend_arms.items():
            sc, cnt = _run_bank(solver, off)
            spend_scores[arm_name].append(sc)
            if b_idx == 0:
                spend_counts_bank0[arm_name] = cnt

    # Assert exact zero clean-within-residual-cap post-shift round-trip mismatches for cue-aware reduction!
    assert spend_counts_bank0["cue_aware_paid"]["clean_within_cap_mismatch"] == 0
    assert spend_counts_bank0["cue_aware_free_pass"]["clean_within_cap_mismatch"] == 0

    spend_summary = {
        "n_tasks": n_tasks,
        "n_seed_banks": len(bank_offsets),
        "bank0_post_shift_reduction_audit": spend_counts_bank0,
        "mean_fitness_by_arm": {
            k: round(statistics.mean(x for bank in v for x in bank), 6)
            for k, v in spend_scores.items()
        },
        "bank0_mean_fitness_by_arm": {
            k: round(statistics.mean(v[0]), 6)
            for k, v in spend_scores.items()
        },
        "contrasts_vs_legacy_paid": {
            "cue_aware_paid_minus_legacy": _summarize_contrast(
                spend_scores["cue_aware_paid"], spend_scores["legacy_double_cue_paid"]
            ),
            "no_reduce_free_minus_legacy": _summarize_contrast(
                spend_scores["no_reduce_free"], spend_scores["legacy_double_cue_paid"]
            ),
            "cue_aware_free_minus_legacy": _summarize_contrast(
                spend_scores["cue_aware_free_pass"], spend_scores["legacy_double_cue_paid"]
            ),
            "cue_aware_free_minus_cue_aware_paid": _summarize_contrast(
                spend_scores["cue_aware_free_pass"], spend_scores["cue_aware_paid"]
            ),
            "no_reduce_free_minus_cue_aware_paid": _summarize_contrast(
                spend_scores["no_reduce_free"], spend_scores["cue_aware_paid"]
            ),
        },
    }

    # 3. Exogenous-shift-clock 2x2 factorial (Operator Presence x Matched Pass Charge)
    #    decouples shift time completely from spend!
    exo_arms = {
        "op_on_price_32_cue_aware": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=3.2),
            enable_reduce=True,
            cue_aware_reduce=True,
            exogenous_shift_gen=exogenous_shift_gen,
        ),
        "op_on_price_00_cue_aware": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=0.0),
            enable_reduce=True,
            cue_aware_reduce=True,
            exogenous_shift_gen=exogenous_shift_gen,
        ),
        "op_off_price_32_matched_charge": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=3.2),
            enable_reduce=False,
            cue_aware_reduce=True,
            exogenous_shift_gen=exogenous_shift_gen,
            charge_reduce_pass_even_if_disabled=True,
        ),
        "op_off_price_00_free": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=0.0),
            enable_reduce=False,
            cue_aware_reduce=True,
            exogenous_shift_gen=exogenous_shift_gen,
            charge_reduce_pass_even_if_disabled=False,
        ),
        "op_on_price_32_legacy_cue": MorphogeneticEA(
            cost_model=CostModel(reduce_pass_cost=3.2),
            enable_reduce=True,
            cue_aware_reduce=False,
            exogenous_shift_gen=exogenous_shift_gen,
        ),
    }
    exo_offsets = bank_offsets[: max(1, min(3, len(bank_offsets)))]
    exo_scores: dict[str, list[list[float]]] = {k: [] for k in exo_arms}
    exo_counts_bank0: dict[str, dict[str, int]] = {}
    for b_idx, off in enumerate(exo_offsets):
        for arm_name, solver in exo_arms.items():
            sc, cnt = _run_bank(solver, off)
            exo_scores[arm_name].append(sc)
            if b_idx == 0:
                exo_counts_bank0[arm_name] = cnt

    exo_summary = {
        "n_tasks": n_tasks,
        "n_seed_banks": len(exo_offsets),
        "exogenous_shift_gen": int(exogenous_shift_gen),
        "bank0_post_shift_reduction_audit": exo_counts_bank0,
        "mean_fitness_by_cell": {
            k: round(statistics.mean(x for bank in v for x in bank), 6)
            for k, v in exo_scores.items()
        },
        "factorial_main_and_simple_effects": {
            "price_effect_at_op_on_(free_minus_paid)": _summarize_contrast(
                exo_scores["op_on_price_00_cue_aware"], exo_scores["op_on_price_32_cue_aware"]
            ),
            "price_effect_at_op_off_(free_minus_paid)": _summarize_contrast(
                exo_scores["op_off_price_00_free"], exo_scores["op_off_price_32_matched_charge"]
            ),
            "operator_effect_at_price_32_(on_minus_off)": _summarize_contrast(
                exo_scores["op_on_price_32_cue_aware"], exo_scores["op_off_price_32_matched_charge"]
            ),
            "operator_effect_at_price_00_(on_minus_off)": _summarize_contrast(
                exo_scores["op_on_price_00_cue_aware"], exo_scores["op_off_price_00_free"]
            ),
            "cue_fix_effect_at_price_32_(aware_minus_legacy)": _summarize_contrast(
                exo_scores["op_on_price_32_cue_aware"], exo_scores["op_on_price_32_legacy_cue"]
            ),
        },
    }

    return {
        "cue1_roundtrip_witness": roundtrip_witness,
        "spend_clock_multi_seed_sensitivity": spend_summary,
        "exogenous_shift_clock_2x2_factorial": exo_summary,
        "strict_metered_objective_verified_all_runs": True,
    }
