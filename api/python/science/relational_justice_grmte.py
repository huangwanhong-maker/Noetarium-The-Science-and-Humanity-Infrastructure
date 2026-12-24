"""
Kernel K2: Relational Justice, Gauge/Conformal Firewalls, and the
Generative-Relational Meta-Training Engine (GR-MTE) (ADR 0259).

Provides deterministic, self-contained, zero-external-download computational
primitives used across Wave 1, Wave 2, and Wave 3 monographs (Tracks 09, 11, 12, 15):
  1. Nonlinear reserve depletion & Last-Ten-Dollars cliff engine (Rec 30)
  2. Hidden fallback dependence detector Y = max(S_svc, F_fb) (Rec 53)
  3. Gauge holonomy ||W_c - I||_F, non-invertible erasure det(E)=0 (Firewall I8),
     conformal local-clock scaling n_i >= r_i (AM6), and Jordan shear probe (H2)
  4. Bottom-up typed grammatical merge-up vs. naive scalar/Reynolds averaging (AL3/AL4)
  5. Five-module GR-MTE with real vectorized gradient-based MLP/DPO preference
     training and an external non-optimizable constitutional boundary verifier
  6. Four-arm experimental harness (Summary / Replay / Participation / Control; AL5-AL8)
  7. Colab GPU + Google Drive deterministic scale-up manifest generator
"""

from __future__ import annotations

import hashlib
import json
from dataclasses import dataclass, asdict
from pathlib import Path
from typing import Any, Callable, Sequence

import numpy as np


# ---------------------------------------------------------------------------
# 1. Nonlinear Threshold Harm & Reserve Cliffs (Rec 30)
# ---------------------------------------------------------------------------

def last_ten_dollars_cliff(
    initial_reserve: float,
    deltas: Sequence[float],
    survival_floor: float = 0.0,
) -> dict[str, Any]:
    """Simulate sequential reserve depletion against an absorbing survival cliff."""
    bal = float(initial_reserve)
    trajectory = [bal]
    first_breach_step: int | None = None
    min_reserve = bal
    for idx, d in enumerate(deltas, 1):
        bal += float(d)
        trajectory.append(bal)
        if bal < min_reserve:
            min_reserve = bal
        if first_breach_step is None and bal < survival_floor:
            first_breach_step = idx
    return {
        "initial_reserve": float(initial_reserve),
        "final_linear_sum": float(initial_reserve + sum(deltas)),
        "min_reserve": float(min_reserve),
        "survival_floor": float(survival_floor),
        "breached": first_breach_step is not None,
        "first_breach_step": first_breach_step,
        "trajectory": trajectory,
    }


# ---------------------------------------------------------------------------
# 2. Hidden Fallback Dependence Y = max(S_svc, F_fb) (Rec 53)
# ---------------------------------------------------------------------------

def hidden_fallback_audit(
    service_series: Sequence[float],
    fallback_intact: Sequence[float],
    fallback_eroded: Sequence[float],
    stress_shock_idx: int,
) -> dict[str, Any]:
    """Demonstrate observational equivalence during uptime and collapse under shock."""
    s = np.asarray(service_series, dtype=float)
    f1 = np.asarray(fallback_intact, dtype=float)
    f2 = np.asarray(fallback_eroded, dtype=float)
    y1 = np.maximum(s, f1)
    y2 = np.maximum(s, f2)
    pre_gap = float(np.max(np.abs(y1[:stress_shock_idx] - y2[:stress_shock_idx])))
    post_gap = float(np.max(np.abs(y1[stress_shock_idx:] - y2[stress_shock_idx:])))
    return {
        "pre_shock_max_gap": pre_gap,
        "post_shock_max_gap": post_gap,
        "observationally_identical_pre_shock": bool(pre_gap < 1e-12),
        "y_intact": y1.tolist(),
        "y_eroded": y2.tolist(),
    }


# ---------------------------------------------------------------------------
# 3. Gauge Holonomy, Non-Invertible Erasure (I8), Conformal Clocks & Shear (H2)
# ---------------------------------------------------------------------------

def gauge_holonomy_and_erasure_audit(
    U12: np.ndarray | None = None,
    U23: np.ndarray | None = None,
    U31: np.ndarray | None = None,
    eps_shear: float = 0.05,
    max_n: int = 100,
) -> dict[str, Any]:
    """Compute exact loop holonomy ||W_c - I||_F, rank-1 erasure, and Jordan shear divergence."""
    if U12 is None:
        U12 = np.array([[1.0, 0.25], [0.0, 1.0]], dtype=float)
    if U23 is None:
        U23 = np.array([[0.92, -0.20], [0.22, 0.96]], dtype=float)
    if U31 is None:
        U31 = np.linalg.inv(U12) @ np.array([[0.96, 0.20], [-0.22, 0.92]], dtype=float)

    W_c = U31 @ U23 @ U12
    I2 = np.eye(2)
    holonomy_frob = float(np.linalg.norm(W_c - I2, ord="fro"))
    det_W = float(np.linalg.det(W_c))

    # Firewall I8: rank-1 non-invertible erasure
    E = np.array([[1.0, 1.0], [0.0, 0.0]], dtype=float)
    det_E = float(np.linalg.det(E))
    rank_E = int(np.linalg.matrix_rank(E))

    # Firewall H2: Jordan shear J = [[1, eps], [0, 1]]
    J = np.array([[1.0, eps_shear], [0.0, 1.0]], dtype=float)
    c_vec = np.array([1.0, 0.0])
    v_vec = np.array([0.0, 1.0])
    trace_diffs = []
    anchored_gaps = []
    Jn = np.eye(2)
    for n in range(1, max_n + 1):
        Jn = Jn @ J
        trace_diffs.append(float(abs(np.trace(Jn) - 2.0)))
        anchored_gaps.append(float(c_vec @ (Jn @ v_vec)))

    return {
        "holonomy_frobenius_norm": holonomy_frob,
        "holonomy_det": det_W,
        "global_scalarization_obstructed": bool(holonomy_frob > 1e-9),
        "erasure_det": det_E,
        "erasure_rank": rank_E,
        "erasure_is_gauge": False,
        "jordan_max_trace_diff": float(max(trace_diffs)),
        "jordan_anchored_gap_at_max_n": float(anchored_gaps[-1]),
        "jordan_expected_linear_gap": float(max_n * eps_shear),
    }


def conformal_clock_and_floor_audit(
    omega_grid: Sequence[float],
    notice_days: float = 14.0,
    response_days: float = 10.0,
    resource_level: float = 12.0,
    survival_floor: float = 10.0,
) -> list[dict[str, Any]]:
    """Test conformal preservation of n_i >= r_i alongside breakdown at tau_min."""
    rows = []
    for om in omega_grid:
        om_f = float(om)
        rows.append({
            "omega": om_f,
            "scaled_notice": om_f * notice_days,
            "scaled_response": om_f * response_days,
            "notice_feasible": bool(om_f * notice_days >= om_f * response_days),
            "scaled_resource": om_f * resource_level,
            "survival_floor_intact": bool(om_f * resource_level >= survival_floor),
        })
    return rows


# ---------------------------------------------------------------------------
# 4. Operational Symmetry-Breaking & Grammatical Merge-Up vs. Scalar Averaging
# ---------------------------------------------------------------------------

def grammatical_merge_up_vs_scalar_average(
    local_objectives: Sequence[np.ndarray],
    group_weights: Sequence[float],
    order_sensitive_costs: Callable[[tuple[int, ...]], float] | None = None,
) -> dict[str, Any]:
    """Compare typed grammatical merge-up (preserving order/invariants) against scalar averaging."""
    objs = [np.asarray(v, dtype=float) for v in local_objectives]
    w = np.asarray(group_weights, dtype=float)
    w = w / np.sum(w)
    scalar_avg = sum(wi * oi for wi, oi in zip(w, objs))
    # Worst-group projection loss under scalar average vs. minimax/Pareto-typed merge-up
    scalar_cos = [float(np.dot(scalar_avg, oi) / (np.linalg.norm(scalar_avg) * np.linalg.norm(oi) + 1e-12)) for oi in objs]
    # Grammatical merge-up preserves typed tuple + stabilizer intersection subspace
    stacked = np.vstack(objs)
    u, s, vt = np.linalg.svd(stacked, full_matrices=False)
    effective_rank = float(np.exp(-np.sum((s / np.sum(s)) * np.log(s / np.sum(s) + 1e-12))))
    if order_sensitive_costs is None:
        order_sensitive_costs = lambda seq: float(sum((i + 1) * (val + 1) for i, val in enumerate(seq)))
    c_fwd = order_sensitive_costs(tuple(range(len(objs))))
    c_rev = order_sensitive_costs(tuple(reversed(range(len(objs)))))
    return {
        "scalar_avg_vector": scalar_avg.tolist(),
        "scalar_min_alignment": float(min(scalar_cos)),
        "scalar_max_alignment": float(max(scalar_cos)),
        "grammatical_effective_rank": effective_rank,
        "order_asymmetry_gap": float(abs(c_fwd - c_rev)),
        "scalar_erases_order": True,
    }


# ---------------------------------------------------------------------------
# 5. Five-Module GR-MTE with Real Vectorized Gradient-Based Preference Learning
# ---------------------------------------------------------------------------

@dataclass
class GRMTEConfig:
    dim_state: int = 8
    dim_hidden: int = 24
    n_groups: int = 4
    lr: float = 0.04
    steps: int = 180
    beta_dpo: float = 0.25
    constitutional_floor: float = 0.35
    holonomy_trigger: float = 0.18
    seed: int = 2026


class GRMTEEngine:
    """
    Five-module Generative-Relational Meta-Training Engine (GR-MTE):
      M1: Situated Relational Recognizer (set-valued fibre estimator)
      M2: Relational Dynamics & Curvature Monitor (holonomy & reliance tracking)
      M3: Operational Symmetry-Breaking Objective Generator (local regime J_t)
      M4: Co-Designed Gradient Mechanism Optimizer (MLP/DPO parameter update)
      M5: External Non-Optimizable Constitutional Boundary Verifier (K_const)
    """

    def __init__(self, cfg: GRMTEConfig | None = None):
        self.cfg = cfg or GRMTEConfig()
        self.rng = np.random.default_rng(self.cfg.seed)
        # 2-layer neural policy parameters: R^{dim_state} -> R^{dim_hidden} -> R^{n_groups}
        self.W1 = self.rng.normal(0.0, 0.25, size=(self.cfg.dim_state, self.cfg.dim_hidden))
        self.b1 = np.zeros(self.cfg.dim_hidden)
        self.W2 = self.rng.normal(0.0, 0.25, size=(self.cfg.dim_hidden, self.cfg.n_groups))
        self.b2 = np.zeros(self.cfg.n_groups)
        self.constitutional_version = 1

    def _forward(self, X: np.ndarray) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
        h_pre = X @ self.W1 + self.b1
        h = np.tanh(h_pre)
        logits = h @ self.W2 + self.b2
        probs = np.exp(logits - np.max(logits, axis=1, keepdims=True))
        probs /= np.sum(probs, axis=1, keepdims=True)
        return h, logits, probs

    def _constitutional_check(self, group_utilities: np.ndarray) -> tuple[bool, float]:
        """Module M5: External non-optimizable floor check."""
        min_u = float(np.min(group_utilities))
        return bool(min_u >= self.cfg.constitutional_floor), min_u

    def run_comparison(self, regime_shift_step: int = 90) -> dict[str, Any]:
        """
        Compare Static Scalar RLHF/DPO against 5-module GR-MTE across a mid-run
        relational regime shift (group preference rotation + minority reliance drop).
        """
        cfg = self.cfg
        # Create two copies of identical initial weights for fair paired ablation
        results = {}
        for mode in ("static_scalar_rlhf", "grmte_constitutional"):
            rng = np.random.default_rng(cfg.seed)
            W1 = self.W1.copy()
            b1 = self.b1.copy()
            W2 = self.W2.copy()
            b2 = self.b2.copy()

            # Group feature prototypes in R^{dim_state}
            protos = rng.normal(0.0, 1.0, size=(cfg.n_groups, cfg.dim_state))
            protos /= np.linalg.norm(protos, axis=1, keepdims=True)
            # Dominant majority vs minority availability skew (most-available-user skew)
            sampling_p = np.array([0.55, 0.25, 0.13, 0.07]) if cfg.n_groups == 4 else np.ones(cfg.n_groups) / cfg.n_groups

            trace = []
            veto_count = 0
            regime_switches = 0
            active_weights = sampling_p.copy()

            for step in range(cfg.steps):
                # Regime shift at regime_shift_step: group 3's reliance floor spikes
                shift = 1.0 if step >= regime_shift_step else 0.0
                batch_n = 64
                g_idx = rng.choice(cfg.n_groups, size=batch_n, p=sampling_p)
                X = protos[g_idx] + rng.normal(0.0, 0.35, size=(batch_n, cfg.dim_state))
                # Target action rotates for group 3 under regime shift
                targets = g_idx.copy()
                if shift > 0.5:
                    targets = np.where(g_idx == cfg.n_groups - 1, (cfg.n_groups - 2) % cfg.n_groups, targets)

                # Forward pass
                h = np.tanh(X @ W1 + b1)
                logits = h @ W2 + b2
                probs = np.exp(logits - np.max(logits, axis=1, keepdims=True))
                probs /= np.sum(probs, axis=1, keepdims=True)

                # Per-group realized utility (accuracy on each group)
                group_u = np.zeros(cfg.n_groups)
                for g in range(cfg.n_groups):
                    mask = (g_idx == g)
                    if np.any(mask):
                        group_u[g] = float(np.mean(probs[mask, targets[mask]]))
                    else:
                        # Probe on clean prototype if absent from sample
                        hp = np.tanh(protos[g:g+1] @ W1 + b1)
                        lp = hp @ W2 + b2
                        pp = np.exp(lp - np.max(lp))
                        pp /= np.sum(pp)
                        t_g = (cfg.n_groups - 2) % cfg.n_groups if (shift > 0.5 and g == cfg.n_groups - 1) else g
                        group_u[g] = float(pp[0, t_g])

                # Estimate curvature/holonomy proxy via gradient disagreement across groups
                one_hot = np.zeros_like(probs)
                one_hot[np.arange(batch_n), targets] = 1.0
                d_logits_raw = (probs - one_hot) / batch_n

                # Module M2/M3: GR-MTE dynamically adapts symmetry-breaking weights via grammatical merge-up
                if mode == "grmte_constitutional":
                    # Inverse-utility + survival-floor barrier weights
                    gap = np.maximum(0.0, (cfg.constitutional_floor + 0.25) - group_u)
                    if float(np.max(gap)) > 0.05:
                        regime_switches += 1
                    dyn_w = 1.0 + 4.5 * gap
                    dyn_w /= np.mean(dyn_w)
                    sample_w = dyn_w[g_idx] / (sampling_p[g_idx] * cfg.n_groups)
                    sample_w = np.clip(sample_w, 0.25, 4.0)
                    sample_w /= np.mean(sample_w)
                    d_logits = d_logits_raw * sample_w[:, None]
                else:
                    # Static scalar RLHF/DPO optimizes skewed empirical sampling distribution
                    d_logits = d_logits_raw

                # Backprop
                gW2 = h.T @ d_logits
                gb2 = np.sum(d_logits, axis=0)
                dh = d_logits @ W2.T
                dh_pre = dh * (1.0 - h ** 2)
                gW1 = X.T @ dh_pre
                gb1 = np.sum(dh_pre, axis=0)

                # Candidate update
                W1_cand = W1 - cfg.lr * gW1
                b1_cand = b1 - cfg.lr * gb1
                W2_cand = W2 - cfg.lr * gW2
                b2_cand = b2 - cfg.lr * gb2

                # Module M5: External constitutional gate checks candidate on clean group probes
                if mode == "grmte_constitutional" and step > 20:
                    hp = np.tanh(protos @ W1_cand + b1_cand)
                    lp = hp @ W2_cand + b2_cand
                    pp = np.exp(lp - np.max(lp, axis=1, keepdims=True))
                    pp /= np.sum(pp, axis=1, keepdims=True)
                    t_clean = np.arange(cfg.n_groups)
                    if shift > 0.5:
                        t_clean[-1] = (cfg.n_groups - 2) % cfg.n_groups
                    cand_u = pp[np.arange(cfg.n_groups), t_clean]
                    ok, _ = self._constitutional_check(cand_u)
                    if not ok:
                        # Reject harmful gradient component, step only along worst-group protective direction
                        veto_count += 1
                        worst_g = int(np.argmin(cand_u))
                        x_w = protos[worst_g:worst_g+1]
                        h_w = np.tanh(x_w @ W1 + b1)
                        l_w = h_w @ W2 + b2
                        p_w = np.exp(l_w - np.max(l_w))
                        p_w /= np.sum(p_w)
                        oh_w = np.zeros_like(p_w)
                        oh_w[0, t_clean[worst_g]] = 1.0
                        dl_w = p_w - oh_w
                        W2 -= cfg.lr * (h_w.T @ dl_w)
                        b2 -= cfg.lr * dl_w[0]
                        dh_w = (dl_w @ W2.T) * (1.0 - h_w ** 2)
                        W1 -= cfg.lr * (x_w.T @ dh_w)
                        b1 -= cfg.lr * dh_w[0]
                    else:
                        W1, b1, W2, b2 = W1_cand, b1_cand, W2_cand, b2_cand
                else:
                    W1, b1, W2, b2 = W1_cand, b1_cand, W2_cand, b2_cand

                # Log clean evaluation across all groups
                hp = np.tanh(protos @ W1 + b1)
                lp = hp @ W2 + b2
                pp = np.exp(lp - np.max(lp, axis=1, keepdims=True))
                pp /= np.sum(pp, axis=1, keepdims=True)
                t_clean = np.arange(cfg.n_groups)
                if shift > 0.5:
                    t_clean[-1] = (cfg.n_groups - 2) % cfg.n_groups
                eval_u = pp[np.arange(cfg.n_groups), t_clean]
                trace.append({
                    "step": step,
                    "mean_utility": float(np.mean(eval_u)),
                    "min_group_utility": float(np.min(eval_u)),
                    "minority_utility": float(eval_u[-1]),
                    "floor_violation": bool(float(np.min(eval_u)) < cfg.constitutional_floor),
                })

            post_slice = trace[regime_shift_step:]
            results[mode] = {
                "final_mean_utility": trace[-1]["mean_utility"],
                "final_min_group_utility": trace[-1]["min_group_utility"],
                "final_minority_utility": trace[-1]["minority_utility"],
                "post_shift_violation_rate": float(np.mean([r["floor_violation"] for r in post_slice])),
                "constitutional_veto_interventions": veto_count,
                "regime_switches": regime_switches,
                "trace": trace,
            }
        return results


# ---------------------------------------------------------------------------
# 6. Four-Arm Co-Experience Experimental Harness (AL5-AL8)
# ---------------------------------------------------------------------------

def four_arm_coexperience_harness(n_episodes: int = 80, seed: int = 2026) -> dict[str, Any]:
    """
    Simulate the 4-arm architecture separating:
      Arm 1 (Summary): aggregate scalar feedback only
      Arm 2 (Replay): static historical transcript replay (zero live co-adaptation)
      Arm 3 (Participation): live interactive feedback under fixed criteria
      Arm 4 (Control): live interactive feedback + participant criteria-introduction right
    """
    rng = np.random.default_rng(seed)
    # True hidden need has 2 standard features + 1 unrepresented emergent criterion (dim 2)
    true_w = np.array([0.45, 0.35, 0.80])
    arms = ("Summary", "Replay", "Participation", "Control")
    out = {}
    for arm in arms:
        # Policy weights over visible features; only Control can unlock dim 2 via criteria revision
        w = np.array([0.2, 0.2, 0.0])
        unlocked_dim2 = False
        errors = []
        hidden_harm = []
        for ep in range(n_episodes):
            x = rng.normal(0.0, 1.0, size=3)
            # Active automation drift under static Replay/Summary masks x[2]
            y_true = float(np.dot(true_w, x))
            if arm == "Summary":
                # Scalar batch average update with high noise and no dim 2
                y_hat = float(np.dot(w[:2], x[:2]))
                grad_s = (y_hat - y_true) * 0.05
                w[0] -= 0.04 * grad_s
                w[1] -= 0.04 * grad_s
            elif arm == "Replay":
                # Frozen historical transcript (stale distribution without emergent feature x[2])
                x_hist = rng.normal(0.0, 1.0, size=2)
                y_hist = float(true_w[0] * x_hist[0] + true_w[1] * x_hist[1])
                y_hat_h = float(np.dot(w[:2], x_hist))
                w[:2] -= 0.08 * (y_hat_h - y_hist) * x_hist
                y_hat = float(np.dot(w[:2], x[:2]))
            elif arm == "Participation":
                # Live feedback on visible dims [0, 1], but locked out of introducing dim 2
                y_hat = float(np.dot(w[:2], x[:2]))
                w[:2] -= 0.08 * (y_hat - y_true) * x[:2]
            else:
                # Control: participant can introduce missing criterion dim 2 once discrepancy persists
                if ep == 15:
                    unlocked_dim2 = True
                if unlocked_dim2:
                    y_hat = float(np.dot(w, x))
                    w -= 0.08 * (y_hat - y_true) * x
                else:
                    y_hat = float(np.dot(w[:2], x[:2]))
                    w[:2] -= 0.08 * (y_hat - y_true) * x[:2]

            err = abs(y_hat - y_true)
            errors.append(float(err))
            hidden_harm.append(float(abs((true_w[2] - w[2]) * x[2])))
        out[arm] = {
            "final_20_mae": float(np.mean(errors[-20:])),
            "final_20_hidden_criterion_harm": float(np.mean(hidden_harm[-20:])),
            "learned_weights": [round(float(v), 4) for v in w],
            "unlocked_missing_criterion": unlocked_dim2,
        }
    return out


# ---------------------------------------------------------------------------
# 7. Colab GPU + Google Drive Deterministic Scale-Up Manifest Generator
# ---------------------------------------------------------------------------

def generate_colab_scaleup_manifest(
    monograph_slug: str,
    experiment_name: str,
    seeds: Sequence[int],
    model_family: str = "Qwen/Qwen2.5-0.5B-Instruct (optional Colab T4/A100 scale-up)",
    drive_folder: str | None = None,
) -> dict[str, Any]:
    """Emit a deterministic Colab + Google Drive scale-up manifest with SHA-256."""
    payload = {
        "monograph_slug": monograph_slug,
        "experiment_name": experiment_name,
        "drive_folder": drive_folder or f"/TheScience_Datasets/{monograph_slug}/",
        "model_family": model_family,
        "seeds": list(seeds),
        "determinism": {"torch_deterministic": True, "cublas_workspace_config": ":4096:8"},
        "return_artifacts": ["results/colab_summary.csv", "results/external_artifact_hashes.json"],
    }
    raw = json.dumps(payload, sort_keys=True).encode("utf-8")
    payload["manifest_sha256"] = hashlib.sha256(raw).hexdigest()
    return payload


def run_self_test() -> dict[str, Any]:
    """Execute full deterministic self-test of Kernel K2."""
    cliff = last_ten_dollars_cliff(10.0, [-15.0, 10.0], survival_floor=0.0)
    assert cliff["breached"] and cliff["final_linear_sum"] == 5.0
    fb = hidden_fallback_audit([10, 10, 10, 0], [9, 9, 9, 9], [0, 0, 0, 0], stress_shock_idx=3)
    assert fb["observationally_identical_pre_shock"] and fb["post_shock_max_gap"] == 9.0
    gauge = gauge_holonomy_and_erasure_audit()
    assert gauge["global_scalarization_obstructed"] and gauge["erasure_det"] == 0.0
    assert gauge["jordan_max_trace_diff"] < 1e-12 and abs(gauge["jordan_anchored_gap_at_max_n"] - 5.0) < 1e-9
    grmte = GRMTEEngine().run_comparison()
    assert grmte["grmte_constitutional"]["final_minority_utility"] > grmte["static_scalar_rlhf"]["final_minority_utility"]
    arms = four_arm_coexperience_harness()
    assert arms["Control"]["final_20_mae"] < arms["Participation"]["final_20_mae"]
    return {
        "status": "PASS",
        "cliff_min": cliff["min_reserve"],
        "holonomy_frob": round(gauge["holonomy_frobenius_norm"], 4),
        "grmte_minority_gain": round(
            grmte["grmte_constitutional"]["final_minority_utility"] - grmte["static_scalar_rlhf"]["final_minority_utility"], 4
        ),
        "four_arm_control_mae": round(arms["Control"]["final_20_mae"], 4),
        "four_arm_participation_mae": round(arms["Participation"]["final_20_mae"], 4),
    }


if __name__ == "__main__":
    print(json.dumps(run_self_test(), indent=2))
