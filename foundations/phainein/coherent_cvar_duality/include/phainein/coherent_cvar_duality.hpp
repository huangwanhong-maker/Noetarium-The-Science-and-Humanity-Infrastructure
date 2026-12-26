#pragma once

// phainein::coherent_cvar_duality — Artzner-Delbaen-Eber-Heath Coherent Risk Axioms,
// VaR Subadditivity Failure Counterexample, and Exact Rockafellar-Uryasev Primal-Dual
// Conditional Value-at-Risk (CVaR) Equivalence.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <utility>
#include <vector>

namespace phainein::coherent_cvar_duality {

struct RiskMetrics {
  double var = 0.0;
  double cvar_primal_ru = 0.0;   // min_z { z + (1/(1-alpha)) E[(L - z)_+] }
  double cvar_dual_dist = 0.0;   // max_{0 <= q_i <= p_i/(1-alpha), sum q_i = 1} sum q_i L_i
  double primal_dual_err = 0.0;
};

[[nodiscard]] inline RiskMetrics compute_var_and_cvar(
    const std::vector<double>& losses,
    const std::vector<double>& probs,
    double alpha) {
  RiskMetrics out;
  const std::size_t m = losses.size();
  if (m == 0 || probs.size() != m || alpha <= 0.0 || alpha >= 1.0) return out;

  std::vector<std::size_t> ord(m);
  std::iota(ord.begin(), ord.end(), 0);
  std::sort(ord.begin(), ord.end(), [&](std::size_t a, std::size_t b) { return losses[a] < losses[b]; });

  // Exact discrete VaR_alpha = inf { z : P(L <= z) >= alpha }
  double cdf = 0.0;
  for (std::size_t idx : ord) {
    cdf += probs[idx];
    if (cdf >= alpha - 1e-14) {
      out.var = losses[idx];
      break;
    }
  }

  // 1. Exact Rockafellar-Uryasev primal convex objective evaluated across all breakpoints z in {L_i}
  const double tail_prob = 1.0 - alpha;
  double best_ru = 1e300;
  for (std::size_t k = 0; k < m; ++k) {
    const double z = losses[k];
    double exp_ex = 0.0;
    for (std::size_t i = 0; i < m; ++i) {
      exp_ex += probs[i] * std::max(0.0, losses[i] - z);
    }
    best_ru = std::min(best_ru, z + exp_ex / tail_prob);
  }
  out.cvar_primal_ru = best_ru;

  // 2. Exact dual worst-case probability distortion: load highest losses up to cap p_i / (1 - alpha)
  double rem = 1.0;
  double dual_val = 0.0;
  for (std::size_t step = m; step > 0 && rem > 1e-15; --step) {
    const std::size_t idx = ord[step - 1];
    const double cap = probs[idx] / tail_prob;
    const double q = std::min(rem, cap);
    dual_val += q * losses[idx];
    rem -= q;
  }
  out.cvar_dual_dist = dual_val;
  out.primal_dual_err = std::abs(out.cvar_primal_ru - out.cvar_dual_dist);
  return out;
}

struct CoherentRiskAuditReport {
  double alpha = 0.95;
  double default_prob_p = 0.04;
  double var_single = 0.0;
  double var_portfolio = 0.0;
  double var_subadditivity_violation = 0.0;   // VaR(L1+L2) - (VaR(L1)+VaR(L2)) > 0!
  double cvar_single = 0.0;
  double cvar_portfolio = 0.0;
  double cvar_diversification_gain = 0.0;     // (CVaR(L1)+CVaR(L2)) - CVaR(L1+L2) > 0!
  double max_primal_dual_err = 0.0;
  double translation_equiv_err = 0.0;
  double pos_homogeneity_err = 0.0;
  bool var_violates_subadditivity = false;
  bool cvar_coherence_certified = false;
  std::vector<double> alpha_sweep;
  std::vector<double> var_port_sweep;
  std::vector<double> cvar_port_sweep;
};

[[nodiscard]] inline CoherentRiskAuditReport audit_var_vs_cvar_subadditivity(
    double alpha = 0.95,
    double default_prob_p = 0.04,
    double face_loss = 100.0) {
  CoherentRiskAuditReport rep;
  rep.alpha = alpha;
  rep.default_prob_p = default_prob_p;

  const std::vector<double> l_single = {0.0, face_loss};
  const std::vector<double> p_single = {1.0 - default_prob_p, default_prob_p};

  const double q0 = (1.0 - default_prob_p) * (1.0 - default_prob_p);
  const double q1 = 2.0 * default_prob_p * (1.0 - default_prob_p);
  const double q2 = default_prob_p * default_prob_p;
  const std::vector<double> l_port = {0.0, face_loss, 2.0 * face_loss};
  const std::vector<double> p_port = {q0, q1, q2};

  const auto r1 = compute_var_and_cvar(l_single, p_single, alpha);
  const auto rp = compute_var_and_cvar(l_port, p_port, alpha);

  // Translation equivariance L + 15 and positive homogeneity 2.5 * L checks
  const auto rp_shift = compute_var_and_cvar({15.0, face_loss + 15.0, 2.0 * face_loss + 15.0}, p_port, alpha);
  const auto rp_scale = compute_var_and_cvar({0.0, 2.5 * face_loss, 5.0 * face_loss}, p_port, alpha);

  rep.var_single = r1.var;
  rep.var_portfolio = rp.var;
  rep.var_subadditivity_violation = rp.var - 2.0 * r1.var;
  rep.cvar_single = r1.cvar_primal_ru;
  rep.cvar_portfolio = rp.cvar_primal_ru;
  rep.cvar_diversification_gain = 2.0 * r1.cvar_primal_ru - rp.cvar_primal_ru;
  rep.max_primal_dual_err = std::max(r1.primal_dual_err, rp.primal_dual_err);
  rep.translation_equiv_err = std::abs(rp_shift.cvar_primal_ru - (rp.cvar_primal_ru + 15.0));
  rep.pos_homogeneity_err = std::abs(rp_scale.cvar_primal_ru - (2.5 * rp.cvar_primal_ru));

  rep.var_violates_subadditivity = (rep.var_subadditivity_violation > 1e-9);
  rep.cvar_coherence_certified = (rep.cvar_diversification_gain >= -1e-12 &&
                                  rep.max_primal_dual_err < 1e-12 &&
                                  rep.translation_equiv_err < 1e-12 &&
                                  rep.pos_homogeneity_err < 1e-12);

  const std::vector<double> alphas = {0.88, 0.90, 0.92, 0.94, 0.95, 0.96, 0.97, 0.98, 0.99};
  for (double a : alphas) {
    const auto ra = compute_var_and_cvar(l_port, p_port, a);
    rep.alpha_sweep.push_back(a);
    rep.var_port_sweep.push_back(ra.var);
    rep.cvar_port_sweep.push_back(ra.cvar_primal_ru);
  }
  return rep;
}

}  // namespace phainein::coherent_cvar_duality
