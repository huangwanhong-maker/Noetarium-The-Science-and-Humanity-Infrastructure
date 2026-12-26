#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::large_deviations_cramer {

// Exact Cramer Large Deviations Rate Function, Sanov KL Coincidence & Chernoff Tail Bound:
// i.i.d. Bernoulli(p) shocks (canonical p = 1/4, crisis threshold x = 1/2, sample size n = 20):
// - Cumulant generating function: Lambda(theta) = ln(1 - p + p * exp(theta))
// - Optimal Legendre-Fenchel tilt: theta* = ln((x*(1-p)) / ((1-x)*p))  (= ln(3) at p=1/4, x=1/2)
// - Cramer rate I(x) = theta* * x - Lambda(theta*) == D_KL(Bern(x) || Bern(p)) (exact Sanov coincidence!)
//   At p=1/4, x=1/2: I(1/2) = (1/2) * ln(4/3) > 2*(1/4)^2 = 1/8 (Pinsker lower bound!).
// - Exact Binomial tail P(X_bar_n >= x) <= exp(-n * I(x)) (Chernoff upper bound verified against exact sum!).
struct CramerSanovAudit {
  double base_prob_p = 0.25;
  double threshold_x = 0.50;
  int sample_n = 20;

  double optimal_tilt_theta = 0.0;   // ln(3)
  double cramer_rate_I = 0.0;        // (1/2)*ln(4/3)
  double sanov_kl_rate = 0.0;        // Identical to cramer_rate_I
  double cramer_sanov_err = 0.0;
  double pinsker_lower_bound = 0.0;  // 2 * (x - p)^2 = 1/8
  bool pinsker_holds = false;

  double exact_binomial_tail = 0.0;
  double chernoff_upper_bound = 0.0; // exp(-n * I(x))
  bool chernoff_bound_holds = false;

  std::vector<double> x_sweep;
  std::vector<double> cramer_sweep;
  std::vector<double> pinsker_sweep;
};

inline double bernoulli_cramer_rate(double x, double p) noexcept {
  if (x <= 0.0) return -std::log(1.0 - p);
  if (x >= 1.0) return -std::log(p);
  return x * std::log(x / p) + (1.0 - x) * std::log((1.0 - x) / (1.0 - p));
}

inline CramerSanovAudit audit_cramer_sanov(double base_prob_p = 0.25,
                                           double threshold_x = 0.50,
                                           int sample_n = 20) {
  CramerSanovAudit rep{};
  rep.base_prob_p = std::clamp(base_prob_p, 0.05, 0.70);
  rep.threshold_x = std::clamp(threshold_x, rep.base_prob_p + 0.05, 0.95);
  rep.sample_n = std::clamp(sample_n, 8, 40);

  const double p = rep.base_prob_p;
  const double x = rep.threshold_x;

  // Compute Cramer Legendre transform explicitly via theta* and CGF Lambda(theta*)
  rep.optimal_tilt_theta = std::log((x * (1.0 - p)) / ((1.0 - x) * p));
  const double cgf = std::log((1.0 - p) + p * std::exp(rep.optimal_tilt_theta));
  rep.cramer_rate_I = rep.optimal_tilt_theta * x - cgf;
  rep.sanov_kl_rate = bernoulli_cramer_rate(x, p);
  rep.cramer_sanov_err = std::abs(rep.cramer_rate_I - rep.sanov_kl_rate);

  rep.pinsker_lower_bound = 2.0 * (x - p) * (x - p);
  rep.pinsker_holds = (rep.cramer_rate_I >= rep.pinsker_lower_bound - 1e-14);

  // Exact combinatorial binomial upper tail sum_{k = ceil(n*x)}^n C(n,k) p^k (1-p)^(n-k)
  const int n = rep.sample_n;
  const int k_min = static_cast<int>(std::ceil(static_cast<double>(n) * x - 1e-12));
  double tail = 0.0;
  double binom = 1.0;
  for (int k = 0; k <= n; ++k) {
    if (k > 0) binom = binom * static_cast<double>(n - k + 1) / static_cast<double>(k);
    if (k >= k_min) tail += binom * std::pow(p, k) * std::pow(1.0 - p, n - k);
  }
  rep.exact_binomial_tail = tail;
  rep.chernoff_upper_bound = std::exp(-static_cast<double>(n) * rep.cramer_rate_I);
  rep.chernoff_bound_holds = (rep.exact_binomial_tail <= rep.chernoff_upper_bound + 1e-14);

  for (int i = 0; i <= 8; ++i) {
    const double xi = p + (0.90 - p) * (static_cast<double>(i) / 8.0);
    rep.x_sweep.push_back(xi);
    rep.cramer_sweep.push_back(bernoulli_cramer_rate(xi, p));
    rep.pinsker_sweep.push_back(2.0 * (xi - p) * (xi - p));
  }
  return rep;
}

}  // namespace phainein::large_deviations_cramer
