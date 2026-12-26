#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::renyi_divergence_sandwiched {

struct RenyiParams {
  double alpha{2.0};          // Rényi order alpha > 0
  double stress_crisis_p{0.4};// Stressed probability of crisis state (state 2)
  double base_crisis_q{0.1};  // Baseline probability of crisis state (state 2)
};

struct RenyiResult {
  double alpha{0.0};
  std::array<double, 3> P{0.0, 0.0, 0.0};
  std::array<double, 3> Q{0.0, 0.0, 0.0};
  double d_alpha{0.0};           // D_alpha(P || Q)
  double d_half{0.0};            // D_{1/2}(P || Q) = 2 * Bhattacharyya
  double d_kl{0.0};              // D_1(P || Q) = KL
  double d_chi2_renyi{0.0};      // D_2(P || Q) = ln(1 + chi^2)
  double d_infty{0.0};           // D_infty(P || Q) = max ln(p_i / q_i)
  double hellinger_sq{0.0};      // 1 - sum sqrt(p_i q_i)
  double bhattacharyya_err{0.0}; // |exp(-D_{1/2}/2) - (1 - H^2)|
  double chi2_identity_err{0.0}; // |D_2 - ln(1 + chi^2(P||Q))|
  double skew_symmetry_err{0.0}; // |(1-0.25)*D_{0.25}(P||Q) - 0.25*D_{0.75}(Q||P)|
  double dpi_coarse_d_alpha{0.0};// D_alpha(W P || W Q) merging states 0 & 1
  double dpi_contraction{0.0};   // D_alpha(P||Q) - D_alpha(WP||WQ) >= 0
  double additivity_err{0.0};    // |D_alpha(P^2 || Q^2) - 2*D_alpha(P||Q)|
  bool monotonicity_holds{false};// D_{1/2} <= D_1 <= D_2 <= D_infty
  std::vector<double> alpha_sweep;
  std::vector<double> d_alpha_sweep;
  std::vector<double> coarse_sweep;
  bool certified{false};
};

template <std::size_t N>
inline double compute_renyi(const std::array<double, N>& p,
                            const std::array<double, N>& q,
                            double alpha) noexcept {
  if (std::abs(alpha - 1.0) < 1e-8) {
    double kl = 0.0;
    for (std::size_t i = 0; i < N; ++i) {
      if (p[i] > 0.0) kl += p[i] * std::log(p[i] / q[i]);
    }
    return kl;
  }
  double acc = 0.0;
  for (std::size_t i = 0; i < N; ++i) {
    if (p[i] > 0.0) acc += std::pow(p[i], alpha) * std::pow(q[i], 1.0 - alpha);
  }
  return std::log(acc) / (alpha - 1.0);
}

inline RenyiResult analyze_renyi_divergence(const RenyiParams& params) {
  RenyiResult r{};
  const double alpha = std::clamp(params.alpha, 0.1, 20.0);
  const double pc = std::clamp(params.stress_crisis_p, 0.02, 0.90);
  const double qc = std::clamp(params.base_crisis_q, 0.02, 0.90);

  // Split remaining probability 60% Normal / 40% Boom
  r.alpha = alpha;
  r.P = {0.4 * (1.0 - pc), 0.6 * (1.0 - pc), pc};
  r.Q = {0.4 * (1.0 - qc), 0.6 * (1.0 - qc), qc};

  r.d_alpha = compute_renyi(r.P, r.Q, alpha);
  r.d_half = compute_renyi(r.P, r.Q, 0.5);
  r.d_kl = compute_renyi(r.P, r.Q, 1.0);
  r.d_chi2_renyi = compute_renyi(r.P, r.Q, 2.0);
  r.d_infty = std::max({std::log(r.P[0] / r.Q[0]),
                        std::log(r.P[1] / r.Q[1]),
                        std::log(r.P[2] / r.Q[2])});

  // Exact Hellinger-Bhattacharyya bridge
  double bc = 0.0;
  double chi2 = 0.0;
  for (std::size_t i = 0; i < 3; ++i) {
    bc += std::sqrt(r.P[i] * r.Q[i]);
    const double d = r.P[i] - r.Q[i];
    chi2 += (d * d) / r.Q[i];
  }
  r.hellinger_sq = 1.0 - bc;
  r.bhattacharyya_err = std::abs(std::exp(-0.5 * r.d_half) - bc);
  r.chi2_identity_err = std::abs(r.d_chi2_renyi - std::log1p(chi2));

  // Exact skew symmetry: (1 - a) D_a(P||Q) == a D_{1-a}(Q||P) at a = 0.25
  const double d_qtr = compute_renyi(r.P, r.Q, 0.25);
  const double d_3qtr_rev = compute_renyi(r.Q, r.P, 0.75);
  r.skew_symmetry_err = std::abs(0.75 * d_qtr - 0.25 * d_3qtr_rev);

  // Coarse-graining stochastic channel W: merges states 1 & 2 into {Normal+Crisis} vs Boom (0)
  // Wait: to test non-trivial DPI contraction (since P/Q ratios on states 0 and 1 are identical!),
  // merge states 1 (Normal) and 2 (Crisis) so P_coarse = (P[0], P[1]+P[2])!
  const std::array<double, 2> Pc{r.P[0], r.P[1] + r.P[2]};
  const std::array<double, 2> Qc{r.Q[0], r.Q[1] + r.Q[2]};
  r.dpi_coarse_d_alpha = compute_renyi(Pc, Qc, alpha);
  r.dpi_contraction = r.d_alpha - r.dpi_coarse_d_alpha;

  // Exact tensor additivity on 9-state product P^{\otimes 2} || Q^{\otimes 2}
  std::array<double, 9> P2{};
  std::array<double, 9> Q2{};
  for (std::size_t i = 0; i < 3; ++i) {
    for (std::size_t j = 0; j < 3; ++j) {
      P2[3 * i + j] = r.P[i] * r.P[j];
      Q2[3 * i + j] = r.Q[i] * r.Q[j];
    }
  }
  const double d_prod = compute_renyi(P2, Q2, alpha);
  r.additivity_err = std::abs(d_prod - 2.0 * r.d_alpha);

  r.monotonicity_holds = (r.d_half <= r.d_kl + 1e-12) &&
                         (r.d_kl <= r.d_chi2_renyi + 1e-12) &&
                         (r.d_chi2_renyi <= r.d_infty + 1e-12) &&
                         (r.d_half >= -1e-12);

  // Order sweep across alpha in [0.25 .. 6.0]
  const std::array<double, 13> grid{0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 4.5, 5.0, 6.0};
  r.alpha_sweep.reserve(grid.size());
  r.d_alpha_sweep.reserve(grid.size());
  r.coarse_sweep.reserve(grid.size());
  for (double a : grid) {
    r.alpha_sweep.push_back(a);
    r.d_alpha_sweep.push_back(compute_renyi(r.P, r.Q, a));
    r.coarse_sweep.push_back(compute_renyi(Pc, Qc, a));
  }

  r.certified = r.monotonicity_holds &&
                (r.bhattacharyya_err < 1e-12) &&
                (r.chi2_identity_err < 1e-12) &&
                (r.skew_symmetry_err < 1e-12) &&
                (r.additivity_err < 1e-11) &&
                (r.dpi_contraction >= -1e-12);
  return r;
}

} // namespace phainein::renyi_divergence_sandwiched
