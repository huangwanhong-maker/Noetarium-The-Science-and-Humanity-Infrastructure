#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::blahut_arimoto_capacity {

// Sims Rational Inattention: Blahut-Arimoto Discrete Channel Capacity & Gaussian Water-Filling:
// 1. Binary Symmetric Channel BSC(p), p in [0, 0.5]:
//    Runs iterative Blahut-Arimoto from skewed initial prior q0 = (0.8, 0.2) to exact symmetric optimum q* = (0.5, 0.5),
//    converging to exact Shannon capacity C_BSC(p) = 1 - H_2(p) bits with upper-lower sandwich gap < 1e-13!
//    At canonical p = 1/4: C_BSC(1/4) = (3/4)*log2(3) - 1 bits.
// 2. 2-Channel Gaussian Attention Water-Filling with noise variances sigma1^2 < sigma2^2 and total power P:
//    Water level nu = (P + s1 + s2)/2 (when active on both channels), P1* = nu - s1, P2* = nu - s2,
//    exact capacity C_WF = (1/2)*ln(1 + P1*/s1) + (1/2)*ln(1 + P2*/s2) strictly beats uniform allocation P1=P2=P/2!
//    At canonical s1=1, s2=3, P=4: nu=4, P1*=3, P2*=1, C_WF=(1/2)*ln(16/3), C_unif=(1/2)*ln(5), gain=(1/2)*ln(16/15)!
struct BlahutArimotoAudit {
  double bsc_error_p = 0.25;
  double power_budget_P = 4.0;
  double noise_s1 = 1.0;
  double noise_s2 = 3.0;

  double ba_capacity_bits = 0.0;
  double exact_bsc_capacity_bits = 0.0;
  double ba_convergence_err = 0.0;
  double ba_sandwich_gap = 0.0;
  double ba_opt_prior_q0 = 0.5;

  double wf_water_level = 0.0;
  double wf_power_1 = 0.0;
  double wf_power_2 = 0.0;
  double wf_capacity_nats = 0.0;
  double uniform_capacity_nats = 0.0;
  double wf_attention_gain = 0.0;
  bool capacity_certified = false;

  std::vector<double> p_sweep;
  std::vector<double> cap_sweep;
};

inline double binary_entropy_bits(double p) noexcept {
  if (p <= 0.0 || p >= 1.0) return 0.0;
  return -(p * std::log2(p) + (1.0 - p) * std::log2(1.0 - p));
}

inline BlahutArimotoAudit audit_blahut_arimoto(double bsc_error_p = 0.25,
                                               double power_budget_P = 4.0,
                                               double noise_s1 = 1.0,
                                               double noise_s2 = 3.0) {
  BlahutArimotoAudit rep{};
  rep.bsc_error_p = std::clamp(bsc_error_p, 0.01, 0.50);
  rep.noise_s1 = std::clamp(noise_s1, 0.25, 4.0);
  rep.noise_s2 = std::clamp(noise_s2, rep.noise_s1 + 0.25, 8.0);
  rep.power_budget_P = std::clamp(power_budget_P, rep.noise_s2 - rep.noise_s1 + 0.5, 20.0);

  const double p = rep.bsc_error_p;
  const double W[2][2] = {{1.0 - p, p}, {p, 1.0 - p}};
  double q[2] = {0.80, 0.20};
  double c_lo = 0.0;
  double c_hi = 0.0;
  for (int iter = 0; iter < 400; ++iter) {
    double out_p[2] = {q[0] * W[0][0] + q[1] * W[1][0], q[0] * W[0][1] + q[1] * W[1][1]};
    double D[2] = {0.0, 0.0};
    for (int x = 0; x < 2; ++x) {
      for (int y = 0; y < 2; ++y) {
        if (W[x][y] > 0.0) D[x] += W[x][y] * std::log2(W[x][y] / out_p[y]);
      }
    }
    c_lo = q[0] * D[0] + q[1] * D[1];
    c_hi = std::max(D[0], D[1]);
    double z0 = q[0] * std::exp2(D[0]);
    double z1 = q[1] * std::exp2(D[1]);
    q[0] = z0 / (z0 + z1);
    q[1] = z1 / (z0 + z1);
  }
  rep.ba_capacity_bits = c_lo;
  rep.exact_bsc_capacity_bits = 1.0 - binary_entropy_bits(p);
  rep.ba_convergence_err = std::abs(rep.ba_capacity_bits - rep.exact_bsc_capacity_bits);
  rep.ba_sandwich_gap = std::abs(c_hi - c_lo);
  rep.ba_opt_prior_q0 = q[0];

  rep.wf_water_level = 0.5 * (rep.power_budget_P + rep.noise_s1 + rep.noise_s2);
  rep.wf_power_1 = rep.wf_water_level - rep.noise_s1;
  rep.wf_power_2 = rep.wf_water_level - rep.noise_s2;
  rep.wf_capacity_nats =
      0.5 * std::log(1.0 + rep.wf_power_1 / rep.noise_s1) + 0.5 * std::log(1.0 + rep.wf_power_2 / rep.noise_s2);
  const double ph = 0.5 * rep.power_budget_P;
  rep.uniform_capacity_nats =
      0.5 * std::log(1.0 + ph / rep.noise_s1) + 0.5 * std::log(1.0 + ph / rep.noise_s2);
  rep.wf_attention_gain = rep.wf_capacity_nats - rep.uniform_capacity_nats;
  rep.capacity_certified =
      (rep.ba_convergence_err < 1e-12 && rep.ba_sandwich_gap < 1e-12 && rep.wf_attention_gain > 0.0);

  for (int i = 0; i <= 10; ++i) {
    const double pi = 0.05 * static_cast<double>(i);  // 0.0 .. 0.5
    rep.p_sweep.push_back(pi);
    rep.cap_sweep.push_back(1.0 - binary_entropy_bits(pi));
  }
  return rep;
}

}  // namespace phainein::blahut_arimoto_capacity
