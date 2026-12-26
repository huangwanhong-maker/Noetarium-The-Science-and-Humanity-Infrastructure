#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hermeneia::bayesian_persuasion_kamenica {

// Exact Kamenica-Gentzkow (2011) Bayesian Persuasion & Concavification Theorem:
// Binary state omega in {0, 1} with prior mu0 = P(omega = 1); Receiver invests iff posterior mu >= threshold theta.
// Sender utility V(mu) = 1[mu >= theta].
// - No disclosure value:   V_no = (mu0 >= theta) ? 1.0 : 0.0
// - Full disclosure value: V_full = mu0
// - Optimal Bayesian Persuasion (concavification cav(V)(mu0)):
//   If mu0 >= theta: cav(V)(mu0) = 1.0
//   If mu0 < theta:  splits prior onto {0, theta} with weights (1 - mu0/theta, mu0/theta),
//                    yielding cav(V)(mu0) = mu0 / theta, exact Bayes plausibility (1-w)*0 + w*theta = mu0,
//                    and insolvent pass-pooling rate P(Pass | omega=0) = (mu0*(1-theta)) / (theta*(1-mu0))!
struct BayesianPersuasionAudit {
  double prior_mu0 = 0.30;
  double threshold_theta = 0.50;

  double no_disclosure_val = 0.0;
  double full_disclosure_val = 0.0;
  double optimal_cav_val = 0.0;        // min(1, mu0 / theta) = 0.60
  double persuasion_gain_over_full = 0.0;
  double persuasion_gain_over_none = 0.0;
  double bayes_plausibility_err = 0.0;
  double insolvent_pass_prob = 0.0;    // (0.3*0.5)/(0.5*0.7) = 3/7
  bool strictly_improves_transparency = false;

  std::vector<double> mu_sweep;
  std::vector<double> cav_sweep;
  std::vector<double> full_sweep;
  std::vector<double> none_sweep;
};

inline BayesianPersuasionAudit audit_bayesian_persuasion(double prior_mu0 = 0.30,
                                                         double threshold_theta = 0.50) {
  BayesianPersuasionAudit rep{};
  rep.prior_mu0 = std::clamp(prior_mu0, 0.05, 0.95);
  rep.threshold_theta = std::clamp(threshold_theta, 0.20, 0.85);

  rep.no_disclosure_val = (rep.prior_mu0 >= rep.threshold_theta) ? 1.0 : 0.0;
  rep.full_disclosure_val = rep.prior_mu0;
  rep.optimal_cav_val = std::min(1.0, rep.prior_mu0 / rep.threshold_theta);
  rep.persuasion_gain_over_full = rep.optimal_cav_val - rep.full_disclosure_val;
  rep.persuasion_gain_over_none = rep.optimal_cav_val - rep.no_disclosure_val;

  if (rep.prior_mu0 < rep.threshold_theta) {
    const double w_pass = rep.prior_mu0 / rep.threshold_theta;
    const double mean_post = (1.0 - w_pass) * 0.0 + w_pass * rep.threshold_theta;
    rep.bayes_plausibility_err = std::abs(mean_post - rep.prior_mu0);
    // P(Pass) = w_pass = mu0 * 1 + (1 - mu0) * P(Pass | 0) => P(Pass | 0) = (w_pass - mu0) / (1 - mu0)
    rep.insolvent_pass_prob = (w_pass - rep.prior_mu0) / (1.0 - rep.prior_mu0);
  } else {
    rep.bayes_plausibility_err = 0.0;
    rep.insolvent_pass_prob = 1.0;
  }
  rep.strictly_improves_transparency = (rep.optimal_cav_val > rep.full_disclosure_val + 1e-12);

  for (int i = 0; i <= 10; ++i) {
    const double m = 0.1 * static_cast<double>(i);
    rep.mu_sweep.push_back(m);
    rep.cav_sweep.push_back(std::min(1.0, m / rep.threshold_theta));
    rep.full_sweep.push_back(m);
    rep.none_sweep.push_back((m >= rep.threshold_theta) ? 1.0 : 0.0);
  }
  return rep;
}

}  // namespace hermeneia::bayesian_persuasion_kamenica
