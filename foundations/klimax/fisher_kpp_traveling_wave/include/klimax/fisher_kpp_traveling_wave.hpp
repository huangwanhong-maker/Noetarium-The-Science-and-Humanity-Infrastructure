#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::fisher_kpp_traveling_wave {

// Fisher-Kolmogorov-Petrovskii-Piskunov (Fisher-KPP) Reaction-Diffusion Fronts:
// PDE: u_t = D * u_xx + r * u * (1 - u),   r > 0, D > 0.
// Linearized leading-edge dispersion: D * lam^2 - c * lam + r = 0
//   => Exact minimal non-negative traveling wave speed: c_min = 2 * sqrt(r * D), critical decay lam* = sqrt(r / D).
//   => Sub-threshold speeds c < c_min have negative discriminant c^2 - 4*r*D < 0 (oscillatory sign violation!).
// Exact Ablowitz-Zeppetella (1979) analytic traveling-wave solution at c_AZ = (5 / sqrt(6)) * sqrt(r * D) > c_min:
//   u(xi) = (1 + exp(alpha * xi))^(-2),   alpha = sqrt(r / (6 * D)),   u(0) = 1/4,
//   satisfying D * u''(xi) + c_AZ * u'(xi) + r * u(xi) * (1 - u(xi)) == 0 IDENTICALLY for all xi in R!
struct FisherKppAudit {
  double growth_r = 2.0;
  double diffusion_D = 2.0;

  double c_min_speed = 0.0;          // 2 * sqrt(r * D) = 4.0
  double critical_decay_lam = 0.0;   // sqrt(r / D) = 1.0
  double az_wave_speed = 0.0;        // (5 / sqrt(6)) * sqrt(r * D)
  double az_over_cmin_ratio = 0.0;   // 5 / (2 * sqrt(6)) > 1
  double az_midpoint_u0 = 0.25;      // 1/4 exact
  double max_az_ode_residual = 0.0;  // Exact 0 across spatial profile
  double subcritical_disc = 0.0;     // (0.8*c_min)^2 - 4*r*D < 0
  bool kpp_front_certified = false;

  std::vector<double> xi_sweep;
  std::vector<double> u_profile;
  std::vector<double> ux_gradient;
};

inline FisherKppAudit audit_fisher_kpp(double growth_r = 2.0, double diffusion_D = 2.0) {
  FisherKppAudit rep{};
  rep.growth_r = std::clamp(growth_r, 0.25, 10.0);
  rep.diffusion_D = std::clamp(diffusion_D, 0.25, 10.0);
  const double r = rep.growth_r;
  const double D = rep.diffusion_D;

  rep.c_min_speed = 2.0 * std::sqrt(r * D);
  rep.critical_decay_lam = std::sqrt(r / D);
  rep.az_wave_speed = (5.0 / std::sqrt(6.0)) * std::sqrt(r * D);
  rep.az_over_cmin_ratio = rep.az_wave_speed / rep.c_min_speed;
  rep.az_midpoint_u0 = 0.25;
  const double c_sub = 0.8 * rep.c_min_speed;
  rep.subcritical_disc = c_sub * c_sub - 4.0 * r * D;

  const double alpha = std::sqrt(r / (6.0 * D));
  double max_res = 0.0;
  for (int i = -10; i <= 10; ++i) {
    const double xi = 0.5 * static_cast<double>(i);
    const double z = std::exp(alpha * xi);
    const double inv = 1.0 / (1.0 + z);
    const double inv2 = inv * inv;
    const double inv3 = inv2 * inv;
    const double inv4 = inv3 * inv;
    const double u = inv2;
    const double up = -2.0 * alpha * z * inv3;
    const double upp = 2.0 * alpha * alpha * z * (2.0 * z - 1.0) * inv4;
    const double res = std::abs(D * upp + rep.az_wave_speed * up + r * u * (1.0 - u));
    max_res = std::max(max_res, res);
    rep.xi_sweep.push_back(xi);
    rep.u_profile.push_back(u);
    rep.ux_gradient.push_back(-up);
  }
  rep.max_az_ode_residual = max_res;
  rep.kpp_front_certified =
      (rep.max_az_ode_residual < 1e-12 && rep.az_wave_speed > rep.c_min_speed && rep.subcritical_disc < 0.0);
  return rep;
}

}  // namespace klimax::fisher_kpp_traveling_wave
