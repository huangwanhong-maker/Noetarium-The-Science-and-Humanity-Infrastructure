#pragma once

#include <hermeneia/bayesian_persuasion_kamenica.hpp>

namespace economics::information_design_stress_tests {

struct StressTestDesignReport {
  hermeneia::bayesian_persuasion_kamenica::BayesianPersuasionAudit persuasion{};
  bool stress_test_certified = false;
};

inline StressTestDesignReport audit_stress_test_design(double prior_mu0 = 0.30,
                                                       double threshold_theta = 0.50) {
  StressTestDesignReport rep{};
  rep.persuasion = hermeneia::bayesian_persuasion_kamenica::audit_bayesian_persuasion(prior_mu0, threshold_theta);
  rep.stress_test_certified =
      (rep.persuasion.bayes_plausibility_err < 1e-13 &&
       rep.persuasion.optimal_cav_val >= rep.persuasion.full_disclosure_val - 1e-14 &&
       rep.persuasion.optimal_cav_val >= rep.persuasion.no_disclosure_val - 1e-14);
  return rep;
}

}  // namespace economics::information_design_stress_tests
