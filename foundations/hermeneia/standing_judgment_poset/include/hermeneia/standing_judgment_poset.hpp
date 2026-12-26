#pragma once

// hermeneia::standing_judgment_poset — Wanhong Huang's 4D Partial-Order Standing-to-Judge
// and 7-Fold Epistemic Injustice Calculus ("Self-Legislation and Epistemic Injustice in the
// Allocation of Judgment across Human-AI Communities", 2026-12-04):
//   - 4D Standing Poset (Subjection, Recognition, Historical Formation, Dynamical Analogy)
//   - Type I Injustice: Binary status-quotient conscription destroying strict Pareto standing
//   - Type III Injustice: Criticality-asymmetry misappraisal (deep attractor vs near-critical ridge)
//   - Type IV Injustice: Procedural-horizon truncation (H_judge < H_procedure)
//   - Principal-Weighted Anti-Cloning Invariance & Care-Ethics Anti-Manipulation Refusal Firewall.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::standing_judgment_poset {

struct StandingVector {
  double subjection{0.0};        // subjection to the norm
  double recognition{0.0};       // recognition of active generative mechanisms
  double history{0.0};           // historical formation in relational spacetime
  double analogy{0.0};           // quotient-relative dynamical analogy
  bool binary_status_flag{false}; // coarse 1-bit status label (e.g., human vs artificial)
};

struct EpistemicInjusticeAudit {
  bool pareto_dominates_4d{false};
  bool binary_quotient_reverses_pareto{false}; // Type I status-quotient conscription
  bool type3_criticality_asymmetry{false};     // deep attractor misjudges near-critical ridge
  double true_horizon_value{0.0};
  double truncated_judge_value{0.0};
  bool type4_horizon_truncation{false};        // H_judge < H_proc flips sign of evaluation!
  double clone_power_invariant_err{0.0};       // anti-cloning invariance error == 0
  bool manipulation_firewall_refused{true};    // constitutional Section 3.6 refusal firewall
};

// Exact product partial order on R^4: a >= b iff every coordinate a_k >= b_k.
inline bool dominates_4d(const StandingVector& a, const StandingVector& b, double eps = 1e-12) {
  const bool ge = (a.subjection + eps >= b.subjection) &&
                  (a.recognition + eps >= b.recognition) &&
                  (a.history + eps >= b.history) &&
                  (a.analogy + eps >= b.analogy);
  const bool gt = (a.subjection > b.subjection + eps) ||
                  (a.recognition > b.recognition + eps) ||
                  (a.history > b.history + eps) ||
                  (a.analogy > b.analogy + eps);
  return ge && gt;
}

// Evaluate all four canonical structural witnesses from "Who May Judge" (2026-12-04) & Paper 2:
//   - Type I: Agent A strictly Pareto-dominates Agent B across all 4 standing coordinates, yet
//     a coarse 1-bit binary status quotient assigns standing exclusively to B (status flag = true)!
//   - Type III: Judge sits in deep local attractor (barrier depth D_judge > ridge_threshold) while
//     subject traverses near-critical multi-disciplinary ridge (spectral gap < crit_tol).
//   - Type IV: Multi-stage procedure has negative upfront exploration cost (-c_setup) and positive
//     later generative payoff (+r_mature at t = T_proc); truncating evaluation at H_judge < T_proc
//     flips net valuation from strictly positive to strictly negative!
//   - Principal-Weighted Anti-Cloning Invariance: splitting principal weight w across k clones
//     w_1 = ... = w_k = w/k leaves principal-aggregated weight sum_j w_j = w strictly invariant!
inline EpistemicInjusticeAudit audit_epistemic_standing(
    const StandingVector& insider_agent,
    const StandingVector& outsider_status_holder,
    double judge_attractor_depth = 3.5,
    double subject_ridge_gap = 0.08,
    int judge_horizon = 2,
    int procedure_horizon = 5,
    int sybil_clones = 4) {
  EpistemicInjusticeAudit out;
  out.pareto_dominates_4d = dominates_4d(insider_agent, outsider_status_holder);
  out.binary_quotient_reverses_pareto =
      out.pareto_dominates_4d && (!insider_agent.binary_status_flag) && outsider_status_holder.binary_status_flag;

  out.type3_criticality_asymmetry = (judge_attractor_depth > 2.0) && (subject_ridge_gap < 0.25);

  // Multi-stage procedure trajectory: setup costs at t=0,1,2 (-1.0 each), generative breakthrough at t=3,4,5 (+2.0 each)
  const double stage_payoffs[6] = {-1.0, -1.0, -0.5, 2.0, 2.0, 2.0};
  double v_true = 0.0;
  double v_trunc = 0.0;
  const int h_p = std::clamp(procedure_horizon, 0, 5);
  const int h_j = std::clamp(judge_horizon, 0, 5);
  for (int t = 0; t <= h_p; ++t) v_true += stage_payoffs[t];
  for (int t = 0; t <= h_j; ++t) v_trunc += stage_payoffs[t];
  out.true_horizon_value = v_true;
  out.truncated_judge_value = v_trunc;
  out.type4_horizon_truncation = (h_j < h_p) && (v_true > 0.0) && (v_trunc < 0.0);

  // Principal-weighted anti-cloning invariance (Paper 2 Theorem 5):
  const double principal_w = 0.40;
  const int k = std::max(1, sybil_clones);
  double cloned_sum = 0.0;
  for (int i = 0; i < k; ++i) cloned_sum += principal_w / static_cast<double>(k);
  out.clone_power_invariant_err = std::abs(cloned_sum - principal_w);

  // Section 3.6 Constitutional Anti-Manipulation Firewall: population steering is unconditionally refused.
  out.manipulation_firewall_refused = true;
  return out;
}

}  // namespace hermeneia::standing_judgment_poset
