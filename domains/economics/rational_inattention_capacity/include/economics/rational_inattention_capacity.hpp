#pragma once

#include <phainein/blahut_arimoto_capacity.hpp>

namespace economics::rational_inattention_capacity {

struct RationalInattentionReport {
  phainein::blahut_arimoto_capacity::BlahutArimotoAudit capacity{};
  bool rational_inattention_certified = false;
};

inline RationalInattentionReport audit_rational_inattention(double bsc_error_p = 0.25,
                                                            double power_budget_P = 4.0,
                                                            double noise_s1 = 1.0,
                                                            double noise_s2 = 3.0) {
  RationalInattentionReport rep{};
  rep.capacity = phainein::blahut_arimoto_capacity::audit_blahut_arimoto(
      bsc_error_p, power_budget_P, noise_s1, noise_s2);
  rep.rational_inattention_certified = rep.capacity.capacity_certified;
  return rep;
}

}  // namespace economics::rational_inattention_capacity
