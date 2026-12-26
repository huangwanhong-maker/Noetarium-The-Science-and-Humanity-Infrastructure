#pragma once

#include <phainein/renyi_divergence_sandwiched.hpp>

namespace economics::renyi_tail_risk_aggregation {

struct TailRiskParams {
  double aversion_alpha{2.0};
  double stressed_crisis_prob{0.4};
  double baseline_crisis_prob{0.1};
};

struct TailRiskReport {
  phainein::renyi_divergence_sandwiched::RenyiResult renyi;
  double tail_amplification_ratio{0.0}; // D_alpha / D_KL (1.0 if D_KL == 0)
  double worst_case_ratio_log{0.0};     // D_infty
  double coarsening_info_loss{0.0};     // DPI contraction
  bool tail_risk_certified{false};
};

inline TailRiskReport analyze_tail_risk(const TailRiskParams& p) {
  TailRiskReport rep{};
  phainein::renyi_divergence_sandwiched::RenyiParams rp{};
  rp.alpha = p.aversion_alpha;
  rp.stress_crisis_p = p.stressed_crisis_prob;
  rp.base_crisis_q = p.baseline_crisis_prob;

  rep.renyi = phainein::renyi_divergence_sandwiched::analyze_renyi_divergence(rp);
  rep.tail_amplification_ratio = (rep.renyi.d_kl > 1e-12)
      ? (rep.renyi.d_alpha / rep.renyi.d_kl)
      : 1.0;
  rep.worst_case_ratio_log = rep.renyi.d_infty;
  rep.coarsening_info_loss = rep.renyi.dpi_contraction;
  rep.tail_risk_certified = rep.renyi.certified;
  return rep;
}

} // namespace economics::renyi_tail_risk_aggregation
