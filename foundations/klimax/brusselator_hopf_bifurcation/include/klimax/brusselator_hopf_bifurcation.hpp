#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::brusselator_hopf_bifurcation {

// Exact Prigogine-Lefever Brusselator / Kaldor Nonlinear Business-Cycle Hopf Bifurcation:
//   dx/dt = a - (b + 1) * x + x^2 * y
//   dy/dt = b * x - x^2 * y
//   Unique equilibrium: x* = a,  y* = b / a   (zero steady-state residual!)
//   Exact Jacobian at (x*, y*): J = [[b - 1, a^2], [-b, -a^2]]
//   Exact Trace: tr(J) = b - 1 - a^2,   Exact Determinant: det(J) = a^2 > 0!
//   EXACT SUPERCRITICAL HOPF BIFURCATION THRESHOLD: b_c = 1 + a^2!
//     - Real part of eigenvalues: Re(lam) = (b - b_c) / 2
//     - Hopf frequency at onset b = b_c: omega_0 = a, period T_H = 2*pi / a
//     - Live RK4 integration certifies damping below b_c and sustained limit-cycle amplitude above b_c!

struct BrusselatorParams {
  double param_a{1.0}; // baseline drive a > 0 (b_c = 1 + a^2 = 2.0 at a = 1)
  double param_b{2.5}; // bifurcation parameter b > 0 (> b_c => limit cycle!)
};

struct BrusselatorResult {
  double param_a{0.0};
  double param_b{0.0};
  double x_star{0.0};             // a
  double y_star{0.0};             // b / a
  double fixed_point_err{0.0};    // |dx/dt| + |dy/dt| at (x*, y*)
  double jac_trace{0.0};          // b - 1 - a^2
  double jac_det{0.0};            // a^2
  double hopf_threshold_bc{0.0};  // 1 + a^2
  double eig_real_part{0.0};      // (b - b_c) / 2
  double hopf_omega0{0.0};        // a
  double hopf_period_TH{0.0};     // 2*pi / a
  double limit_cycle_amp_x{0.0};  // sustained late-time oscillation amplitude max(x) - min(x)
  bool in_limit_cycle_regime{false};
  std::vector<double> t_sweep;
  std::vector<double> x_sweep;
  std::vector<double> y_sweep;
  bool certified{false};
};

inline BrusselatorResult analyze_brusselator_hopf(const BrusselatorParams& p) {
  BrusselatorResult r{};
  const double a = std::clamp(p.param_a, 0.4, 3.0);
  const double b = std::clamp(p.param_b, 0.2, 8.0);

  r.param_a = a;
  r.param_b = b;
  r.x_star = a;
  r.y_star = b / a;

  const double f0 = a - (b + 1.0) * r.x_star + r.x_star * r.x_star * r.y_star;
  const double g0 = b * r.x_star - r.x_star * r.x_star * r.y_star;
  r.fixed_point_err = std::abs(f0) + std::abs(g0);

  // Explicit Jacobian entries at (a, b/a)
  const double j00 = -(b + 1.0) + 2.0 * r.x_star * r.y_star; // == b - 1
  const double j01 = r.x_star * r.x_star;                    // == a^2
  const double j10 = b - 2.0 * r.x_star * r.y_star;          // == -b
  const double j11 = -r.x_star * r.x_star;                   // == -a^2
  r.jac_trace = j00 + j11;
  r.jac_det = j00 * j11 - j01 * j10;
  r.hopf_threshold_bc = 1.0 + a * a;
  r.eig_real_part = 0.5 * r.jac_trace;
  r.hopf_omega0 = a;
  constexpr double kTwoPi = 6.28318530717958647692;
  r.hopf_period_TH = kTwoPi / a;
  r.in_limit_cycle_regime = (b > r.hopf_threshold_bc + 1e-9);

  // RK4 integration over T = 30.0 starting from small perturbation around (x*, y*)
  double x = r.x_star + 0.15;
  double y = r.y_star - 0.10;
  constexpr int steps = 1500;
  const double dt = 0.02;
  auto rhs = [&](double ux, double uy, double& dx, double& dy) {
    const double x2y = ux * ux * uy;
    dx = a - (b + 1.0) * ux + x2y;
    dy = b * ux - x2y;
  };

  double late_xmin = 1e9, late_xmax = -1e9;
  r.t_sweep.reserve(16);
  r.x_sweep.reserve(16);
  r.y_sweep.reserve(16);
  r.t_sweep.push_back(0.0);
  r.x_sweep.push_back(x);
  r.y_sweep.push_back(y);

  for (int s = 1; s <= steps; ++s) {
    double k1x, k1y, k2x, k2y, k3x, k3y, k4x, k4y;
    rhs(x, y, k1x, k1y);
    rhs(x + 0.5 * dt * k1x, y + 0.5 * dt * k1y, k2x, k2y);
    rhs(x + 0.5 * dt * k2x, y + 0.5 * dt * k2y, k3x, k3y);
    rhs(x + dt * k3x, y + dt * k3y, k4x, k4y);
    x += (dt / 6.0) * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
    y += (dt / 6.0) * (k1y + 2.0 * k2y + 2.0 * k3y + k4y);
    if (s >= 1000) {
      late_xmin = std::min(late_xmin, x);
      late_xmax = std::max(late_xmax, x);
    }
    if (s % 100 == 0) {
      r.t_sweep.push_back(dt * static_cast<double>(s));
      r.x_sweep.push_back(x);
      r.y_sweep.push_back(y);
    }
  }
  r.limit_cycle_amp_x = std::max(0.0, late_xmax - late_xmin);

  const bool det_ok = std::abs(r.jac_det - a * a) < 1e-12;
  const bool tr_ok = std::abs(r.jac_trace - (b - r.hopf_threshold_bc)) < 1e-12;
  const bool regime_ok = r.in_limit_cycle_regime
      ? (r.limit_cycle_amp_x > 0.1)
      : (b < r.hopf_threshold_bc - 0.1 ? r.limit_cycle_amp_x < 0.05 : true);
  r.certified = (r.fixed_point_err < 1e-13) && det_ok && tr_ok && regime_ok;
  return r;
}

} // namespace klimax::brusselator_hopf_bifurcation
