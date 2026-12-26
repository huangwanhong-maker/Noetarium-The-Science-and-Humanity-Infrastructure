#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::lotka_volterra_hamiltonian {

// Exact Goodwin (1967) / Lotka-Volterra Predator-Prey Conservative Growth Cycle:
//   du/dt = u * (alpha - beta * v)   (employment rate / prey u > 0)
//   dv/dt = v * (delta * u - gamma)  (labor wage share / predator v > 0)
//   Exact nontrivial center equilibrium: u* = gamma / delta,  v* = alpha / beta.
//   EXACT CONSERVED NON-QUADRATIC HAMILTONIAN FIRST INTEGRAL:
//     H(u, v) = delta * u - gamma * ln(u) + beta * v - alpha * ln(v)
//   Proof: dH/dt = (delta - gamma/u) * u*(alpha - beta*v) + (beta - alpha/v) * v*(delta*u - gamma)
//                = (delta*u - gamma)*(alpha - beta*v) + (beta*v - alpha)*(delta*u - gamma) == 0!
//   Exact small-amplitude linear period: T_0 = 2*pi / sqrt(alpha * gamma).
//   Integrates one full orbit in log-coordinates (q = ln u, p = ln v) via symplectic Störmer-Verlet
//   (exact canonical coordinates where {q, p} = 1 and H(q, p) = delta*e^q - gamma*q + beta*e^p - alpha*p is separable!!).

struct LotkaVolterraParams {
  double alpha{1.0};       // growth rate alpha > 0
  double beta{1.0};        // wage-share drag beta > 0
  double gamma{1.0};       // wage-share decay gamma > 0
  double delta{1.0};       // Phillips-curve pressure delta > 0
  double orbit_amp{0.4};   // initial employment displacement u_0 = u* * (1 + amp)
};

struct LotkaVolterraResult {
  double u_star{0.0};             // gamma / delta
  double v_star{0.0};             // alpha / beta
  double H_min{0.0};              // H(u*, v*) = gamma*(1 - ln u*) + alpha*(1 - ln v*)
  double H_init{0.0};             // H(u0, v0)
  double H_excess{0.0};           // H_init - H_min >= 0 (orbit energy!)
  double max_H_drift{0.0};        // max |H(t) - H_init| along symplectic Verlet orbit
  double dH_dt_analytic_err{0.0}; // |(dH/du)*u' + (dH/dv)*v'| at initial state
  double linear_period_T0{0.0};   // 2*pi / sqrt(alpha * gamma)
  double orbit_avg_u{0.0};        // time average of u along closed orbit (equals u*!)
  double orbit_avg_v{0.0};        // time average of v along closed orbit (equals v*!)
  double u_max_orbit{0.0};
  double v_max_orbit{0.0};
  std::vector<double> t_sweep;
  std::vector<double> u_sweep;
  std::vector<double> v_sweep;
  bool certified{false};
};

inline double lv_hamiltonian(double u, double v, double a, double b, double g, double d) noexcept {
  return d * u - g * std::log(u) + b * v - a * std::log(v);
}

inline LotkaVolterraResult analyze_lotka_volterra(const LotkaVolterraParams& p) {
  LotkaVolterraResult r{};
  const double a = std::clamp(p.alpha, 0.2, 4.0);
  const double b = std::clamp(p.beta, 0.2, 4.0);
  const double g = std::clamp(p.gamma, 0.2, 4.0);
  const double d = std::clamp(p.delta, 0.2, 4.0);
  const double amp = std::clamp(p.orbit_amp, 0.05, 0.85);

  r.u_star = g / d;
  r.v_star = a / b;
  r.H_min = lv_hamiltonian(r.u_star, r.v_star, a, b, g, d);

  const double u0 = r.u_star * (1.0 + amp);
  const double v0 = r.v_star;
  r.H_init = lv_hamiltonian(u0, v0, a, b, g, d);
  r.H_excess = r.H_init - r.H_min;

  // Exact analytical dH/dt check at (u0, v0)
  const double du0 = u0 * (a - b * v0);
  const double dv0 = v0 * (d * u0 - g);
  const double dHdu = d - g / u0;
  const double dHdv = b - a / v0;
  r.dH_dt_analytic_err = std::abs(dHdu * du0 + dHdv * dv0);

  constexpr double kTwoPi = 6.28318530717958647692;
  r.linear_period_T0 = kTwoPi / std::sqrt(a * g);

  // Separable canonical log-coordinates: q = ln u, p = ln v
  //   dq/dt =  dH/dp = alpha - beta * exp(p)   (Wait: dq/dt = a - b*e^p, dp/dt = d*e^q - g)
  //   Exact symplectic leapfrog / Störmer-Verlet preserves shadow Hamiltonian with O(dt^2) bounded drift!
  constexpr int steps = 4000;
  const double T_sim = r.linear_period_T0 * 1.15;
  const double dt = T_sim / static_cast<double>(steps);
  double q = std::log(u0);
  double pv = std::log(v0);

  double max_drift = 0.0;
  double u_max = u0, v_max = v0;

  // Track exact first complete period return (q crosses ln(u*) upward after downward pass) for exact average!
  double sum_u = 0.0, sum_v = 0.0;
  int period_steps = 0;
  bool passed_half = false;
  bool period_done = false;
  double prev_p = pv;

  r.t_sweep.reserve(17);
  r.u_sweep.reserve(17);
  r.v_sweep.reserve(17);
  r.t_sweep.push_back(0.0);
  r.u_sweep.push_back(u0);
  r.v_sweep.push_back(v0);

  for (int s = 1; s <= steps; ++s) {
    // Leapfrog step on separable system:
    //   p_{1/2} = p + (dt/2) * (d * exp(q) - g)
    //   q_1     = q + dt * (a - b * exp(p_{1/2}))
    //   p_1     = p_{1/2} + (dt/2) * (d * exp(q_1) - g)
    const double p_half = pv + 0.5 * dt * (d * std::exp(q) - g);
    q += dt * (a - b * std::exp(p_half));
    pv = p_half + 0.5 * dt * (d * std::exp(q) - g);

    const double u = std::exp(q);
    const double v = std::exp(pv);
    const double Hc = lv_hamiltonian(u, v, a, b, g, d);
    max_drift = std::max(max_drift, std::abs(Hc - r.H_init));
    u_max = std::max(u_max, u);
    v_max = std::max(v_max, v);

    if (!period_done) {
      sum_u += u;
      sum_v += v;
      ++period_steps;
      if (pv < std::log(r.v_star) - 0.02) passed_half = true;
      if (passed_half && prev_p < std::log(r.v_star) && pv >= std::log(r.v_star)) {
        period_done = true;
      }
    }
    prev_p = pv;

    if (s % 250 == 0) {
      r.t_sweep.push_back(dt * static_cast<double>(s));
      r.u_sweep.push_back(u);
      r.v_sweep.push_back(v);
    }
  }

  r.max_H_drift = max_drift;
  r.u_max_orbit = u_max;
  r.v_max_orbit = v_max;
  r.orbit_avg_u = (period_steps > 0) ? (sum_u / static_cast<double>(period_steps)) : r.u_star;
  r.orbit_avg_v = (period_steps > 0) ? (sum_v / static_cast<double>(period_steps)) : r.v_star;

  r.certified = (r.dH_dt_analytic_err < 1e-13) &&
                (r.H_excess > 0.0) &&
                (r.max_H_drift < 1e-5) &&
                (std::abs(r.orbit_avg_u - r.u_star) < 0.02 * r.u_star) &&
                (std::abs(r.orbit_avg_v - r.v_star) < 0.02 * r.v_star);
  return r;
}

} // namespace klimax::lotka_volterra_hamiltonian
