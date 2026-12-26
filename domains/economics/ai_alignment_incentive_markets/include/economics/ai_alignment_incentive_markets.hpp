#pragma once

#include <hermeneia/alignment_capability_mechanism.hpp>

namespace economics::ai_alignment_incentive_markets {

struct AlignmentMarketReport {
  hermeneia::alignment_capability_mechanism::AlignmentMechanismAudit mechanism{};
  bool alignment_market_certified = false;
};

inline AlignmentMarketReport audit_alignment_markets(double effort_cost_cH = 2.0,
                                                     double drift_rent_rho = 3.0,
                                                     double high_value_vH = 12.0) {
  AlignmentMarketReport rep{};
  rep.mechanism = hermeneia::alignment_capability_mechanism::audit_alignment_mechanism(
      effort_cost_cH, drift_rent_rho, high_value_vH);
  rep.alignment_market_certified =
      (rep.mechanism.counterfeiting_blocked &&
       rep.mechanism.nested_cyclical_monotone &&
       rep.mechanism.max_one_sided_ic_regret <= 1e-12 &&
       rep.mechanism.naive_sandbagging_regret > 0.0 &&
       rep.mechanism.surplus_gain_over_pooling > 0.0);
  return rep;
}

}  // namespace economics::ai_alignment_incentive_markets
