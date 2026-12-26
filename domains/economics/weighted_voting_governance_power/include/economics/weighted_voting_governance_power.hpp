#pragma once

#include <hermeneia/shapley_shubik_banzhaf_power.hpp>

namespace economics::weighted_voting_governance_power {

struct GovernancePowerReport {
  hermeneia::shapley_shubik_banzhaf_power::VotingPowerAudit power{};
  bool governance_power_certified = false;
};

inline GovernancePowerReport audit_governance_power(int quota_q = 6,
                                                    int w0 = 4,
                                                    int w1 = 2,
                                                    int w2 = 2,
                                                    int w3 = 1) {
  GovernancePowerReport rep{};
  rep.power = hermeneia::shapley_shubik_banzhaf_power::audit_weighted_voting_power(quota_q, w0, w1, w2, w3);
  rep.governance_power_certified =
      (rep.power.shapley_sum_err < 1e-13 && rep.power.banzhaf_sum_err < 1e-13);
  return rep;
}

}  // namespace economics::weighted_voting_governance_power
