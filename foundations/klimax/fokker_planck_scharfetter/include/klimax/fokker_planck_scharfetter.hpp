#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace klimax::fokker_planck_scharfetter {

// Exact Chang-Cooper / Scharfetter-Gummel Positivity-Preserving Finite-Volume Fokker-Planck Solver
// for Achdou-Han-Lasry-Lions-Moll (HACT) Continuous-Time Heterogeneous-Agent Wealth PDE:
//   dg/dt = d/dw [ -b(w) g + D dg/dw ],  with Ornstein-Uhlenbeck drift b(w) = -kappa * (w - w_bar), D > 0.
// Interface flux J_{i+1/2} = (D/h) * [ B(Pe_i) * g_{i+1} - B(-Pe_i) * g_i ],
// where B(z) = z / (exp(z) - 1) is the exact Bernoulli function and Pe_i = b_{i+1/2} * h / D.
// Certifies:
//   1. Exact Bernoulli identity B(z) - B(-z) = -z and strict positivity B(z) > 0 for all z.
//   2. Exact Discrete Boltzmann Detailed Balance: stationary density g*_i ~ exp(sum_{k<i} Pe_k) gives J_{i+1/2}(g*) == 0!
//   3. Exact Finite-Volume Mass Conservation sum_i g_i(t) == 1.0 across time integration.
//   4. Strict Positivity Preservation at high Peclet number (Pe > 2) where naive central differences turn negative!
struct FokkerPlanckSGAudit {
  double drift_kappa = 2.0;
  double diffusion_D = 0.25;
  double target_wbar = 2.5;

  double max_peclet = 0.0;
  double bernoulli_identity_err = 0.0;
  double detailed_balance_flux_err = 0.0;
  double mass_conservation_err = 0.0;
  double sg_min_density = 0.0;
  double central_diff_high_pe_coeff = 0.0;  // 1 - Pe/2 < 0 when Pe > 2 (violates positivity!)
  bool sg_positivity_preserved = false;
  bool central_diff_violates_positivity = false;

  std::vector<double> w_grid;
  std::vector<double> stationary_density;
  std::vector<double> evolved_density;
};

inline double bernoulli_fn(double z) noexcept {
  if (std::abs(z) < 1e-7) return 1.0 - 0.5 * z + (z * z) / 12.0;
  return z / (std::exp(z) - 1.0);
}

inline FokkerPlanckSGAudit audit_fokker_planck_sg(double drift_kappa = 2.0,
                                                  double diffusion_D = 0.25,
                                                  double target_wbar = 2.5) {
  FokkerPlanckSGAudit rep{};
  rep.drift_kappa = std::clamp(drift_kappa, 0.5, 6.0);
  rep.diffusion_D = std::clamp(diffusion_D, 0.10, 2.0);
  rep.target_wbar = std::clamp(target_wbar, 1.0, 4.0);

  constexpr int M = 11;  // Grid w_i = 0.0, 0.5, ..., 5.0 (h = 0.5)
  constexpr double h = 0.5;
  std::array<double, M> w{};
  for (int i = 0; i < M; ++i) w[static_cast<std::size_t>(i)] = h * static_cast<double>(i);

  std::array<double, M - 1> Pe{};
  double max_pe = 0.0;
  double b_err = 0.0;
  for (int i = 0; i < M - 1; ++i) {
    const double w_mid = 0.5 * (w[static_cast<std::size_t>(i)] + w[static_cast<std::size_t>(i + 1)]);
    const double b_mid = -rep.drift_kappa * (w_mid - rep.target_wbar);
    Pe[static_cast<std::size_t>(i)] = (b_mid * h) / rep.diffusion_D;
    max_pe = std::max(max_pe, std::abs(Pe[static_cast<std::size_t>(i)]));
    b_err = std::max(b_err, std::abs((bernoulli_fn(Pe[static_cast<std::size_t>(i)]) -
                                      bernoulli_fn(-Pe[static_cast<std::size_t>(i)])) + Pe[static_cast<std::size_t>(i)]));
  }
  rep.max_peclet = max_pe;
  rep.bernoulli_identity_err = b_err;
  rep.central_diff_high_pe_coeff = 1.0 - 0.5 * max_pe;
  rep.central_diff_violates_positivity = (rep.central_diff_high_pe_coeff < 0.0);

  // Exact discrete Boltzmann stationary distribution: g*_{i+1} / g*_i = B(-Pe_i) / B(Pe_i) = exp(Pe_i)!
  std::array<double, M> g_star{};
  double log_acc = 0.0;
  double max_log = 0.0;
  std::array<double, M> log_g{};
  log_g[0] = 0.0;
  for (int i = 0; i < M - 1; ++i) {
    log_acc += Pe[static_cast<std::size_t>(i)];
    log_g[static_cast<std::size_t>(i + 1)] = log_acc;
    max_log = std::max(max_log, log_acc);
  }
  double z_sum = 0.0;
  for (int i = 0; i < M; ++i) {
    g_star[static_cast<std::size_t>(i)] = std::exp(log_g[static_cast<std::size_t>(i)] - max_log);
    z_sum += g_star[static_cast<std::size_t>(i)];
  }
  for (int i = 0; i < M; ++i) g_star[static_cast<std::size_t>(i)] /= z_sum;

  // Verify exact zero flux on every interior face at g_star: J_{i+1/2} = (D/h)*(B(Pe_i)*g*_{i+1} - B(-Pe_i)*g*_i) == 0!
  double flux_err = 0.0;
  for (int i = 0; i < M - 1; ++i) {
    const double j_face = (rep.diffusion_D / h) *
                          (bernoulli_fn(Pe[static_cast<std::size_t>(i)]) * g_star[static_cast<std::size_t>(i + 1)] -
                           bernoulli_fn(-Pe[static_cast<std::size_t>(i)]) * g_star[static_cast<std::size_t>(i)]);
    flux_err = std::max(flux_err, std::abs(j_face));
  }
  rep.detailed_balance_flux_err = flux_err;

  // Explicit conservative Scharfetter-Gummel evolution from point-mass-like initial wealth at w = 0.5 (cell 1)
  std::array<double, M> g{};
  g[1] = 1.0;
  const double dt = 0.002;  // Strictly inside CFL stability bound
  for (int step = 0; step < 150; ++step) {
    std::array<double, M> dg{};
    for (int i = 0; i < M - 1; ++i) {
      const double j_face = (rep.diffusion_D / (h * h)) *
                            (bernoulli_fn(Pe[static_cast<std::size_t>(i)]) * g[static_cast<std::size_t>(i + 1)] -
                             bernoulli_fn(-Pe[static_cast<std::size_t>(i)]) * g[static_cast<std::size_t>(i)]);
      // Flux J flows from i+1 to i (Wait: B(Pe)*g_{i+1} - B(-Pe)*g_i > 0 moves mass INTO i from i+1!)
      dg[static_cast<std::size_t>(i)] += dt * j_face;
      dg[static_cast<std::size_t>(i + 1)] -= dt * j_face;
    }
    for (int i = 0; i < M; ++i) g[static_cast<std::size_t>(i)] += dg[static_cast<std::size_t>(i)];
  }
  double mass = 0.0;
  double min_g = 1e9;
  for (int i = 0; i < M; ++i) {
    mass += g[static_cast<std::size_t>(i)];
    min_g = std::min(min_g, g[static_cast<std::size_t>(i)]);
    rep.w_grid.push_back(w[static_cast<std::size_t>(i)]);
    rep.stationary_density.push_back(g_star[static_cast<std::size_t>(i)]);
    rep.evolved_density.push_back(g[static_cast<std::size_t>(i)]);
  }
  rep.mass_conservation_err = std::abs(mass - 1.0);
  rep.sg_min_density = min_g;
  rep.sg_positivity_preserved = (min_g > 0.0);
  return rep;
}

}  // namespace klimax::fokker_planck_scharfetter
