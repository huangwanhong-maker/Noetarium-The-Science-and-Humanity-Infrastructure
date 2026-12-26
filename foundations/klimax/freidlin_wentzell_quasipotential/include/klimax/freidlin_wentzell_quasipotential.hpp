#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::freidlin_wentzell_quasipotential {

// Exact Freidlin-Wentzell Large Deviations & Eyring-Kramers Double-Well Crisis Escape:
// Symmetric Landau stability potential U(x) = (a / 4) * (x^2 - 1)^2, minima at x = +/-1 (U=0), saddle at x = 0 (U=a/4).
// - Exact barrier height: Delta_U = a / 4
// - Exact Freidlin-Wentzell quasipotential (inf_phi (1/2) int |phi' + U'(phi)|^2 dt): V(1, 0) = 2 * Delta_U = a / 2
// - Exact curvatures: U''(1) = 2*a, |U''(0)| = a => sqrt(U''(1)*|U''(0)|) = sqrt(2)*a
// - Exact Eyring-Kramers escape time: tau(eps) = (2*pi / (sqrt(2)*a)) * exp(V / eps^2) = (sqrt(2)*pi / a) * exp(a / (2*eps^2))
// - Exact halving-noise log-ratio: ln(tau(eps/2) / tau(eps)) = 3 * V / eps^2 identically!
struct FreidlinWentzellAudit {
  double stiffness_a = 4.0;
  double noise_eps = 1.0;

  double barrier_height = 0.0;        // a / 4 = 1.0
  double quasipotential_V = 0.0;      // 2 * barrier = a / 2 = 2.0
  double well_curvature = 0.0;        // 2 * a = 8.0
  double saddle_curvature = 0.0;      // a = 4.0
  double kramers_prefactor = 0.0;     // sqrt(2)*pi / a
  double kramers_escape_time = 0.0;   // prefactor * exp(V / eps^2)
  double log_escape_halving_ratio = 0.0; // ln(tau(eps/2)/tau(eps)) == 3 * V / eps^2
  double arrhenius_slope_err = 0.0;
  bool instanton_action_exact = false;

  std::vector<double> eps_sweep;
  std::vector<double> log_tau_sweep;
  std::vector<double> inv_eps_sq_sweep;
};

inline double kramers_tau(double a, double eps) noexcept {
  constexpr double pi = 3.14159265358979323846;
  const double pref = std::sqrt(2.0) * pi / a;
  return pref * std::exp((0.5 * a) / (eps * eps));
}

inline FreidlinWentzellAudit audit_freidlin_wentzell(double stiffness_a = 4.0, double noise_eps = 1.0) {
  FreidlinWentzellAudit rep{};
  rep.stiffness_a = std::clamp(stiffness_a, 1.0, 12.0);
  rep.noise_eps = std::clamp(noise_eps, 0.35, 2.5);

  rep.barrier_height = 0.25 * rep.stiffness_a;
  rep.quasipotential_V = 2.0 * rep.barrier_height;
  rep.well_curvature = 2.0 * rep.stiffness_a;
  rep.saddle_curvature = rep.stiffness_a;
  constexpr double pi = 3.14159265358979323846;
  rep.kramers_prefactor = std::sqrt(2.0) * pi / rep.stiffness_a;
  rep.kramers_escape_time = kramers_tau(rep.stiffness_a, rep.noise_eps);

  const double tau_half = kramers_tau(rep.stiffness_a, 0.5 * rep.noise_eps);
  rep.log_escape_halving_ratio = std::log(tau_half / rep.kramers_escape_time);
  const double exact_halving = 3.0 * rep.quasipotential_V / (rep.noise_eps * rep.noise_eps);
  rep.arrhenius_slope_err = std::abs(rep.log_escape_halving_ratio - exact_halving);

  // Direct numerical quadrature of instanton action S = (1/2) * int_1^0 4 * (U'(x))^2 / U'(x) dx = 2 * int_0^1 |U'(x)| dx
  // Simpson verification of 2 * int_0^1 a*x*(1 - x^2) dx == a / 2:
  constexpr int n_sub = 200;
  const double h = 1.0 / static_cast<double>(n_sub);
  double integral = 0.0;
  for (int i = 0; i < n_sub; ++i) {
    const double xa = h * static_cast<double>(i);
    const double xm = xa + 0.5 * h;
    const double xb = xa + h;
    auto up = [&](double x) { return rep.stiffness_a * x * (1.0 - x * x); };
    integral += (h / 6.0) * (up(xa) + 4.0 * up(xm) + up(xb));
  }
  rep.instanton_action_exact = (std::abs(2.0 * integral - rep.quasipotential_V) < 1e-13);

  for (int i = 0; i <= 8; ++i) {
    const double e = 0.45 + 0.15 * static_cast<double>(i);  // 0.45 .. 1.65
    rep.eps_sweep.push_back(e);
    rep.inv_eps_sq_sweep.push_back(1.0 / (e * e));
    rep.log_tau_sweep.push_back(std::log(kramers_tau(rep.stiffness_a, e)));
  }
  return rep;
}

}  // namespace klimax::freidlin_wentzell_quasipotential
