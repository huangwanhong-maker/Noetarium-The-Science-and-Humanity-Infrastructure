#pragma once

#include <phainein/large_deviations_cramer.hpp>

namespace economics::cramer_sanov_tail_risk {

struct CramerTailRiskReport {
  phainein::large_deviations_cramer::CramerSanovAudit cramer{};
  bool tail_risk_certified = false;
};

inline CramerTailRiskReport audit_cramer_tail_risk(double base_prob_p = 0.25,
                                                   double threshold_x = 0.50,
                                                   int sample_n = 20) {
  CramerTailRiskReport rep{};
  rep.cramer = phainein::large_deviations_cramer::audit_cramer_sanov(base_prob_p, threshold_x, sample_n);
  rep.tail_risk_certified =
      (rep.cramer.cramer_sanov_err < 1e-13 && rep.cramer.pinsker_holds && rep.cramer.chernoff_bound_holds);
  return rep;
}

}  // namespace economics::cramer_sanov_tail_risk
