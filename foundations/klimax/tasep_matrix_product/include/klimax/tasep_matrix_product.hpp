#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::tasep_matrix_product {

// Derrida-Evans-Hakim-Pasquier Open-Boundary TASEP Matrix Product Ansatz (MPA):
// 1D lattice with injection rate alpha in (0, 1], extraction rate beta in (0, 1], bulk hop rate 1.
// Exact thermodynamic (L -> inf) phase diagram:
//   - Low-Density (LD):      alpha < 1/2 and alpha < beta  => rho = alpha,     J = alpha * (1 - alpha)
//   - High-Density (HD):     beta < 1/2 and beta < alpha   => rho = 1 - beta,  J = beta * (1 - beta)
//   - Maximal-Current (MC):  alpha >= 1/2 and beta >= 1/2  => rho = 1/2,       J = 1/4
//   - Shock Coexistence:     alpha == beta < 1/2           => J = alpha*(1-alpha), density jump Delta_rho = 1 - 2*alpha
// Exact finite-L Derrida MPA current at alpha = beta = 1:
//   J_L(1, 1) = (L + 2) / (2 * (2*L + 1)) -> 1/4 as L -> inf.
// Exact particle-hole symmetry: J(alpha, beta) == J(beta, alpha), rho(alpha, beta) + rho(beta, alpha) == 1.
// Exact scalar-MPA product-measure line (alpha + beta = 1): J_L = alpha * (1 - alpha) exact for EVERY L >= 1!
enum class TasepPhase { LowDensity = 0, HighDensity = 1, MaximalCurrent = 2, ShockLine = 3 };

struct TasepAudit {
  double alpha = 0.30;
  double beta = 0.60;
  int length_L = 10;

  TasepPhase phase = TasepPhase::LowDensity;
  double bulk_density = 0.0;
  double stationary_current = 0.0;
  double maximal_current_bound = 0.25;
  double shock_density_jump = 0.0;      // At beta = alpha < 0.5: 1 - 2*alpha
  double finite_L_mc_current = 0.0;     // Exact Derrida MPA at alpha=beta=1: (L+2)/(2*(2L+1))
  double particle_hole_current_err = 0.0;
  double particle_hole_density_err = 0.0;
  bool current_bounded_by_quarter = false;

  std::vector<double> alpha_sweep;
  std::vector<double> current_sweep;
  std::vector<double> density_sweep;
};

inline TasepPhase classify_phase(double a, double b) noexcept {
  if (a >= 0.5 && b >= 0.5) return TasepPhase::MaximalCurrent;
  if (std::abs(a - b) < 1e-12 && a < 0.5) return TasepPhase::ShockLine;
  if (a < b && a < 0.5) return TasepPhase::LowDensity;
  return TasepPhase::HighDensity;
}

inline double exact_density(double a, double b) noexcept {
  const auto ph = classify_phase(a, b);
  if (ph == TasepPhase::MaximalCurrent || ph == TasepPhase::ShockLine) return 0.5;
  if (ph == TasepPhase::LowDensity) return a;
  return 1.0 - b;
}

inline double exact_current(double a, double b) noexcept {
  const auto ph = classify_phase(a, b);
  if (ph == TasepPhase::MaximalCurrent) return 0.25;
  if (ph == TasepPhase::LowDensity || ph == TasepPhase::ShockLine) return a * (1.0 - a);
  return b * (1.0 - b);
}

inline TasepAudit audit_tasep_mpa(double alpha = 0.30, double beta = 0.60, int length_L = 10) {
  TasepAudit rep{};
  rep.alpha = std::clamp(alpha, 0.05, 1.0);
  rep.beta = std::clamp(beta, 0.05, 1.0);
  rep.length_L = std::clamp(length_L, 2, 200);

  rep.phase = classify_phase(rep.alpha, rep.beta);
  rep.bulk_density = exact_density(rep.alpha, rep.beta);
  rep.stationary_current = exact_current(rep.alpha, rep.beta);
  rep.maximal_current_bound = 0.25;
  rep.shock_density_jump = (rep.alpha < 0.5) ? (1.0 - 2.0 * rep.alpha) : 0.0;
  rep.finite_L_mc_current = static_cast<double>(rep.length_L + 2) /
                            static_cast<double>(2 * (2 * rep.length_L + 1));

  const double j_dual = exact_current(rep.beta, rep.alpha);
  const double rho_dual = exact_density(rep.beta, rep.alpha);
  rep.particle_hole_current_err = std::abs(rep.stationary_current - j_dual);
  rep.particle_hole_density_err = std::abs((rep.bulk_density + rho_dual) - 1.0);
  rep.current_bounded_by_quarter = (rep.stationary_current <= 0.25 + 1e-15);

  for (int i = 1; i <= 10; ++i) {
    const double ai = 0.1 * static_cast<double>(i);
    rep.alpha_sweep.push_back(ai);
    rep.current_sweep.push_back(exact_current(ai, rep.beta));
    rep.density_sweep.push_back(exact_density(ai, rep.beta));
  }
  return rep;
}

}  // namespace klimax::tasep_matrix_product
