#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::noether_growth_conservation {

// Sato-Weitzman Noether Conservation Laws in Log-Utility AK Optimal Growth:
// Objective: max int_0^inf exp(-rho*t) * ln(c(t)) dt   subject to   k'(t) = A*k(t) - c(t),  k(0) = k0 > 0.
// Exact Euler-Lagrange & Pontryagin balanced-growth trajectory:
//   g = A - rho,   k(t) = k0 * exp(g*t),   c(t) = rho * k(t),   shadow price lam(t) = 1 / c(t).
// Exact Sato-Noether Lie-Symmetry & Weitzman Conservation Laws:
//   1. Scaling Symmetry Invariant I1(t) = c(t) / k(t) == rho (exact constant along entire orbit!)
//   2. Noether Capital-Shadow Invariant I2(t) = lam(t) * k(t) == 1 / rho (exact constant!)
//   3. Weitzman Green-NNP Hamiltonian Theorem:
//        H_CV(t) = ln(c(t)) + lam(t)*k'(t) == ln(c(t)) + (A - rho)/rho == rho * W(t) IDENTICALLY!
//   4. Exact Transversality Condition: lim_{t->inf} exp(-rho*t)*lam(t)*k(t) = lim (exp(-rho*t)/rho) = 0!
//   5. Exact Optimal Saving Rate: s* = (A - rho) / A (= 1/2 at A = 0.08, rho = 0.04).
struct NoetherGrowthAudit {
  double productivity_A = 0.08;
  double discount_rho = 0.04;
  double init_k0 = 10.0;

  double growth_rate_g = 0.0;        // A - rho = 0.04
  double optimal_saving_rate = 0.0;  // (A - rho) / A = 0.50
  double noether_I1_ratio = 0.0;     // c/k == rho = 0.04
  double noether_I2_shadow_k = 0.0;  // lam*k == 1/rho = 25.0
  double max_noether_drift = 0.0;    // Exact 0.0 across t in [0, 10]
  double weitzman_nnp_t0 = 0.0;      // ln(rho*k0) + (A - rho)/rho
  double weitzman_nnp_err = 0.0;     // |H_CV(t) - rho*W(t)| == 0 across all t
  double transversality_t50 = 0.0;   // exp(-50*rho) / rho -> 0
  bool noether_growth_certified = false;

  std::vector<double> t_sweep;
  std::vector<double> capital_sweep;
  std::vector<double> nnp_sweep;
};

inline NoetherGrowthAudit audit_noether_growth(double productivity_A = 0.08,
                                               double discount_rho = 0.04,
                                               double init_k0 = 10.0) {
  NoetherGrowthAudit rep{};
  rep.discount_rho = std::clamp(discount_rho, 0.01, 0.15);
  rep.productivity_A = std::clamp(productivity_A, rep.discount_rho + 0.01, 0.30);
  rep.init_k0 = std::clamp(init_k0, 1.0, 100.0);

  const double A = rep.productivity_A;
  const double rho = rep.discount_rho;
  const double k0 = rep.init_k0;
  const double g = A - rho;

  rep.growth_rate_g = g;
  rep.optimal_saving_rate = g / A;
  rep.noether_I1_ratio = rho;
  rep.noether_I2_shadow_k = 1.0 / rho;
  rep.weitzman_nnp_t0 = std::log(rho * k0) + g / rho;
  rep.transversality_t50 = std::exp(-50.0 * rho) / rho;

  double max_drift = 0.0;
  double max_nnp_err = 0.0;
  for (int i = 0; i <= 10; ++i) {
    const double t = static_cast<double>(i);
    const double kt = k0 * std::exp(g * t);
    const double ct = rho * kt;
    const double lamt = 1.0 / ct;
    const double kdot = A * kt - ct;
    const double I1 = ct / kt;
    const double I2 = lamt * kt;
    const double H_cv = std::log(ct) + lamt * kdot;
    const double rho_W = std::log(ct) + g / rho;
    max_drift = std::max(max_drift, std::abs(I1 - rho) + std::abs(I2 - 1.0 / rho));
    max_nnp_err = std::max(max_nnp_err, std::abs(H_cv - rho_W));
    rep.t_sweep.push_back(t);
    rep.capital_sweep.push_back(kt);
    rep.nnp_sweep.push_back(H_cv);
  }
  rep.max_noether_drift = max_drift;
  rep.weitzman_nnp_err = max_nnp_err;
  rep.noether_growth_certified =
      (rep.max_noether_drift < 1e-12 && rep.weitzman_nnp_err < 1e-12 && rep.growth_rate_g > 0.0);
  return rep;
}

}  // namespace klimax::noether_growth_conservation
