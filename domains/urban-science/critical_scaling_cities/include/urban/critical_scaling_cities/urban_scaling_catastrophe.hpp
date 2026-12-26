// Bettencourt-West Allometric Urban Scaling (Superlinear Innovation / Sublinear
// Infrastructure), Urban Transit Cusp-Catastrophe Hysteresis, and Symplectic
// Land-Rent / Creative-Density Cycles (`urban::critical_scaling_cities`, ADR 0306).
//
// Composes `klimax::nonlinear_rg_criticality` and `ploke::symplectic_integrators`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <klimax/nonlinear_rg_criticality.hpp>
#include <ploke/symplectic_integrators.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace urban::critical_scaling_cities {

// ============================================================================
// 1. Bettencourt-West Allometric Urban Scaling Derived from Network Dimension
//    delta = 1 / (d * (d + 1)) -> for planar d=2, H=1: delta = 1 / (2*3) = 1/6
//    General fractal street dimension D_f: delta = 1 / (D_f * (D_f + 1))?
//    Canonical Bettencourt (Science 2013): delta = 1 / (d + H * (d + 1))
//    With spatial dim d = 2, fractal access H = 1 -> delta = 1 / 6 = 0.166667:
//      beta_soc = 1 + delta = 7/6 (superlinear GDP / patents / social ties)
//      beta_inf = 1 - delta = 5/6 (sublinear road / utility infrastructure)
//      beta_soc + beta_inf == 2 identically!
// ============================================================================

struct UrbanAllometricAudit {
  double spatial_dim{2.0};
  double fractal_H{1.0};
  double bettencourt_delta{1.0 / 6.0};
  double beta_superlinear{7.0 / 6.0};
  double beta_sublinear{5.0 / 6.0};
  double conservation_sum{2.0};          // beta_super + beta_sub == 2
  double conservation_residual{0.0};
  double ten_x_innovation_factor{0.0};   // 10^(beta_super)
  double ten_x_infra_factor{0.0};        // 10^(beta_sub)
  double per_capita_gain_10x{0.0};       // 10^(+delta)
  double per_capita_infra_saving_10x{0.0};  // 1 - 10^(-delta)
  double rg_nu{0.0};
  bool rg_hyperscaling_exact{false};
  std::vector<double> log10_pop_grid{};
  std::vector<double> log10_gdp_curve{};
  std::vector<double> log10_infra_curve{};
};

inline UrbanAllometricAudit audit_urban_allometric_scaling(double fractal_H = 1.0,
                                                           double spatial_dim = 2.0) {
  if (spatial_dim <= 1.0 || fractal_H <= 0.1 || fractal_H > 2.5) {
    throw std::invalid_argument("Require spatial_dim > 1 and fractal_H in (0.1, 2.5]");
  }
  // Bettencourt (Science 2013) exact scaling formula: delta = H / (d * (d + H)) -> 1/6 at d=2, H=1
  const double delta = fractal_H / (spatial_dim * (spatial_dim + fractal_H));
  const double beta_sup = 1.0 + delta;
  const double beta_sub = 1.0 - delta;

  const auto wf = klimax::nonlinear_rg_criticality::audit_wilson_fisher_rg(3.0, 0.05, 8.0, 160);

  UrbanAllometricAudit out{};
  out.spatial_dim = spatial_dim;
  out.fractal_H = fractal_H;
  out.bettencourt_delta = delta;
  out.beta_superlinear = beta_sup;
  out.beta_sublinear = beta_sub;
  out.conservation_sum = beta_sup + beta_sub;
  out.conservation_residual = std::abs(out.conservation_sum - 2.0);
  out.ten_x_innovation_factor = std::pow(10.0, beta_sup);
  out.ten_x_infra_factor = std::pow(10.0, beta_sub);
  out.per_capita_gain_10x = std::pow(10.0, delta);
  out.per_capita_infra_saving_10x = 1.0 - std::pow(10.0, -delta);
  out.rg_nu = wf.exponents.nu;
  out.rg_hyperscaling_exact = wf.exponents.all_scaling_laws_exact;

  for (int k = 4; k <= 7; ++k) {
    const double lp = static_cast<double>(k);
    out.log10_pop_grid.push_back(lp);
    out.log10_gdp_curve.push_back(beta_sup * (lp - 4.0));
    out.log10_infra_curve.push_back(beta_sub * (lp - 4.0));
  }
  return out;
}

// ============================================================================
// 2. Urban Transit Mode-Share Cusp Catastrophe & Car-Dependency Lock-In
//    V(x; a, b) = x^4/4 + a*x^2/2 + b*x, with a = -sprawl_strength < 0
// ============================================================================

struct UrbanTransitHysteresisAudit {
  double sprawl_strength{1.5};
  double fold_tipping_b{0.0};
  double exact_hysteresis_width{0.0};
  double numeric_hysteresis_width{0.0};
  double width_error{0.0};
  double transit_branch_at_zero{0.0};    // +sqrt(sprawl_strength)
  double car_branch_at_zero{0.0};        // -sqrt(sprawl_strength)
  double yoshida_urban_cycle_H_err{0.0};
  bool yoshida_urban_symplectic{false};
  std::vector<double> b_sweep{};
  std::vector<double> transit_forward{};
  std::vector<double> car_backward{};
};

inline UrbanTransitHysteresisAudit audit_urban_transit_hysteresis(double sprawl_strength = 1.5,
                                                                  double rent_dt = 0.05) {
  if (sprawl_strength <= 0.1 || rent_dt <= 0.0) {
    throw std::invalid_argument("sprawl_strength > 0.1 and rent_dt > 0 required");
  }
  const auto cusp =
      klimax::nonlinear_rg_criticality::audit_cusp_hysteresis(-sprawl_strength, 161);

  // Also audit symplectic land-rent (q=ln R) vs creative activity (p=ln C) urban cycle
  using namespace ploke::symplectic_integrators;
  const double a_u = 0.9, b_u = 1.2, g_u = 0.7, d_u = 1.1;
  auto H_urb = [&](const PhasePoint& z) {
    return (d_u * std::exp(z.p[0]) - g_u * z.p[0]) + (b_u * std::exp(z.q[0]) - a_u * z.q[0]);
  };
  auto gT = [&](const std::vector<double>& p) { return std::vector<double>{d_u * std::exp(p[0]) - g_u}; };
  auto gV = [&](const std::vector<double>& q) { return std::vector<double>{b_u * std::exp(q[0]) - a_u}; };
  PhasePoint z{{std::log(0.9)}, {std::log(0.8)}};
  const double H0 = H_urb(z);
  double max_err = 0.0;
  for (int k = 0; k < 300; ++k) {
    z = step_yoshida4(z, rent_dt, gT, gV);
    max_err = std::max(max_err, std::abs(H_urb(z) - H0));
  }
  const auto sym = audit_symplecticity(z, [&](const PhasePoint& pt) {
    return step_yoshida4(pt, rent_dt, gT, gV);
  });

  const std::size_t mid = cusp.b_sweep.size() / 2;
  UrbanTransitHysteresisAudit out{};
  out.sprawl_strength = sprawl_strength;
  out.fold_tipping_b = cusp.exact_b_fold;
  out.exact_hysteresis_width = cusp.exact_hysteresis_width;
  out.numeric_hysteresis_width = cusp.numeric_hysteresis_width;
  out.width_error = cusp.width_error;
  out.transit_branch_at_zero = cusp.x_forward[mid];
  out.car_branch_at_zero = cusp.x_backward[mid];
  out.yoshida_urban_cycle_H_err = max_err;
  out.yoshida_urban_symplectic = sym.is_symplectic;
  out.b_sweep = cusp.b_sweep;
  out.transit_forward = cusp.x_forward;
  out.car_backward = cusp.x_backward;
  return out;
}

}  // namespace urban::critical_scaling_cities
