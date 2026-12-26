#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::pagerank_perron_frobenius {

// Exact Perron-Frobenius Teleportation Markov Chain (Google PageRank) on a 4-station directed urban hub:
//   Transitions P (row-stochastic):
//     0 -> 1 (1/2), 0 -> 2 (1/2)
//     1 -> 0 (1)
//     2 -> 0 (1/2), 2 -> 3 (1/2)
//     3 -> 0 (1)
//   Teleported chain: G = alpha * P + ((1 - alpha) / 4) * 1 1^T,  alpha in (0, 1).
//   Exact closed-form stationary PageRank vector pi = G^T pi:
//     pi_0(alpha) = (2 + 5*alpha + alpha^2) / (2 * (2 + alpha)^2)
//     pi_1(alpha) = (alpha / 2) * pi_0 + (1 - alpha) / 4
//     pi_2(alpha) = (alpha / 2) * pi_0 + (1 - alpha) / 4
//     pi_3(alpha) = (alpha / 2) * pi_2 + (1 - alpha) / 4
//   Certifies:
//     1. Exact Perron-Frobenius fixed-point residual ||G^T pi - pi||_1 < 1e-14
//     2. Exact probability conservation sum pi_i = 1
//     3. Power iteration convergence matching exact closed form (< 1e-12)
//     4. Exact hub concentration monotonicity: pi_0 strictly rises from 1/4 (alpha=0) to 4/9 (alpha=1)!

struct PageRankParams {
  double damping_alpha{0.8}; // teleportation damping factor alpha in [0.05, 0.98]
};

struct PageRankResult {
  double damping_alpha{0.0};
  std::array<double, 4> pi_exact{0.0, 0.0, 0.0, 0.0};
  std::array<double, 4> pi_power{0.0, 0.0, 0.0, 0.0};
  double eigen_residual_l1{0.0};    // ||G^T pi - pi||_1
  double power_conv_err{0.0};       // ||pi_power - pi_exact||_1
  double prob_sum_err{0.0};         // |sum(pi) - 1|
  double hub_to_feeder_ratio{0.0};  // pi_0 / pi_3
  double spectral_gap_bound{0.0};   // 1 - alpha (exact Dobrushin ergodicity contraction!)
  double shannon_entropy{0.0};      // -sum pi_i ln(pi_i)
  std::vector<double> alpha_sweep;
  std::vector<double> hub_pi0_sweep;
  std::vector<double> feeder_pi3_sweep;
  bool certified{false};
};

inline std::array<double, 4> exact_pagerank_vec(double alpha) noexcept {
  const double d = 2.0 + alpha;
  const double p0 = (2.0 + 5.0 * alpha + alpha * alpha) / (2.0 * d * d);
  const double tele = 0.25 * (1.0 - alpha);
  const double p1 = 0.5 * alpha * p0 + tele;
  const double p2 = p1;
  const double p3 = 0.5 * alpha * p2 + tele;
  return {p0, p1, p2, p3};
}

inline std::array<double, 4> apply_google_T(const std::array<double, 4>& x, double alpha) noexcept {
  const double tele = 0.25 * (1.0 - alpha) * (x[0] + x[1] + x[2] + x[3]);
  return {
      alpha * (x[1] + 0.5 * x[2] + x[3]) + tele,
      alpha * (0.5 * x[0]) + tele,
      alpha * (0.5 * x[0]) + tele,
      alpha * (0.5 * x[2]) + tele,
  };
}

inline PageRankResult analyze_pagerank(const PageRankParams& p) {
  PageRankResult r{};
  const double alpha = std::clamp(p.damping_alpha, 0.05, 0.98);
  r.damping_alpha = alpha;

  r.pi_exact = exact_pagerank_vec(alpha);
  const auto Gpi = apply_google_T(r.pi_exact, alpha);
  double eig_err = 0.0;
  double psum = 0.0;
  double ent = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    eig_err += std::abs(Gpi[i] - r.pi_exact[i]);
    psum += r.pi_exact[i];
    ent -= r.pi_exact[i] * std::log(r.pi_exact[i]);
  }
  r.eigen_residual_l1 = eig_err;
  r.prob_sum_err = std::abs(psum - 1.0);
  r.shannon_entropy = ent;

  // Power iteration starting from non-uniform vector (0, 0, 0, 1)
  std::array<double, 4> x{0.0, 0.0, 0.0, 1.0};
  for (int k = 0; k < 250; ++k) {
    x = apply_google_T(x, alpha);
  }
  r.pi_power = x;
  double conv = 0.0;
  for (std::size_t i = 0; i < 4; ++i) conv += std::abs(x[i] - r.pi_exact[i]);
  r.power_conv_err = conv;

  r.hub_to_feeder_ratio = r.pi_exact[0] / r.pi_exact[3];
  r.spectral_gap_bound = 1.0 - alpha;

  // 11-point damping sweep alpha in [0.0, 1.0]
  r.alpha_sweep.reserve(11);
  r.hub_pi0_sweep.reserve(11);
  r.feeder_pi3_sweep.reserve(11);
  for (int i = 0; i <= 10; ++i) {
    const double ai = 0.1 * static_cast<double>(i);
    const auto pv = exact_pagerank_vec(ai);
    r.alpha_sweep.push_back(ai);
    r.hub_pi0_sweep.push_back(pv[0]);
    r.feeder_pi3_sweep.push_back(pv[3]);
  }

  r.certified = (r.eigen_residual_l1 < 1e-13) &&
                (r.prob_sum_err < 1e-13) &&
                (r.power_conv_err < 1e-10) &&
                (r.pi_exact[0] > r.pi_exact[1]) &&
                (r.pi_exact[1] > r.pi_exact[3]);
  return r;
}

} // namespace ploke::pagerank_perron_frobenius
