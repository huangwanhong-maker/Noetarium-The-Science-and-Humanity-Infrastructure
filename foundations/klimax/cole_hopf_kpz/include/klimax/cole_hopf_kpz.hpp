#pragma once

// klimax::cole_hopf_kpz — Exact Cole-Hopf Linearization of Viscous Burgers and
// Kardar-Parisi-Zhang (KPZ) Interfaces, Traveling-Wave Rankine-Hugoniot Shocks,
// Spectral Heat-to-KPZ Evolution, Inviscid Hopf-Lax Limit, and Exact 1D KPZ Exponents.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace klimax::cole_hopf_kpz {

constexpr double kPi = 3.14159265358979323846;

struct ShockEvaluation {
  double x{0.0};
  double t{0.0};
  double phi{0.0};
  double kpz_height{0.0};
  double burgers_velocity{0.0};
  double shock_speed{0.0};
  double analytic_tanh_velocity{0.0};
  double cole_hopf_match_err{0.0};
  double heat_pde_residual{0.0};
  double burgers_pde_residual{0.0};
  double kpz_pde_residual{0.0};
};

struct PeriodicColeHopfResult {
  double length{2.0 * kPi};
  double viscosity{0.1};
  double time{0.5};
  std::vector<double> x_grid;
  std::vector<double> u_initial;
  std::vector<double> u_evolved;
  std::vector<double> h_initial;
  std::vector<double> h_evolved;
  std::vector<double> h_hopf_lax_inviscid;
  double momentum_initial{0.0};
  double momentum_evolved{0.0};
  double momentum_conservation_err{0.0};
  double energy_initial{0.0};
  double energy_evolved{0.0};
  double max_shock_gradient{0.0};
  double min_phi{0.0};
  double burgers_pde_max_residual{0.0};
  double inviscid_hopf_lax_l2_gap{0.0};
};

struct KPZScalingExponents {
  double kpz_alpha{0.5};
  double kpz_z{1.5};
  double kpz_beta{1.0 / 3.0};
  double galilean_residual{0.0};     // |alpha + z - 2|
  double scaling_ratio_residual{0.0}; // |beta - alpha / z|
  double ew_alpha{0.5};
  double ew_z{2.0};
  double ew_beta{0.25};
};

inline KPZScalingExponents exact_1d_kpz_exponents() {
  KPZScalingExponents e;
  e.kpz_alpha = 0.5;
  e.kpz_z = 1.5;
  e.kpz_beta = 1.0 / 3.0;
  e.galilean_residual = std::abs(e.kpz_alpha + e.kpz_z - 2.0);
  e.scaling_ratio_residual = std::abs(e.kpz_beta - e.kpz_alpha / e.kpz_z);
  e.ew_alpha = 0.5;
  e.ew_z = 2.0;
  e.ew_beta = 0.25;
  return e;
}

// Exact 2-exponential Cole-Hopf traveling-wave shock:
//   phi(x, t) = exp(a_L) + exp(a_R) where a_k = -(u_k / (2*nu)) * x + (u_k^2 / (4*nu)) * t.
// Using log-sum-exp stabilization avoids overflow for small nu while keeping exact derivatives!
inline ShockEvaluation evaluate_exact_shock(
    double x, double t, double u_left, double u_right, double nu) {
  ShockEvaluation out;
  out.x = x;
  out.t = t;
  const double c = 0.5 * (u_left + u_right);
  out.shock_speed = c;

  const double kL = -u_left / (2.0 * nu);
  const double kR = -u_right / (2.0 * nu);
  const double wL = (u_left * u_left) / (4.0 * nu);
  const double wR = (u_right * u_right) / (4.0 * nu);

  const double aL = kL * x + wL * t;
  const double aR = kR * x + wR * t;
  const double a_max = std::max(aL, aR);
  const double eL = std::exp(aL - a_max);
  const double eR = std::exp(aR - a_max);
  const double sum_e = eL + eR;
  const double pL = eL / sum_e;
  const double pR = eR / sum_e;

  out.phi = std::exp(a_max) * sum_e;
  const double log_phi = a_max + std::log(sum_e);
  out.kpz_height = 2.0 * nu * log_phi;

  // Exact derivatives of log(phi):
  //   (log phi)_x  = pL*kL + pR*kR
  //   (log phi)_xx = pL*pR*(kL - kR)^2
  //   (log phi)_t  = pL*wL + pR*wR
  const double lpx = pL * kL + pR * kR;
  const double lpxx = pL * pR * (kL - kR) * (kL - kR);
  const double lpt = pL * wL + pR * wR;

  // Exact derivatives of scaled phi_tilde = eL + eR:
  //   phi_t / phi = lpt,  phi_xx / phi = lpxx + lpx^2
  out.heat_pde_residual = std::abs(lpt - nu * (lpxx + lpx * lpx));

  // KPZ height h = 2*nu*log(phi):
  //   h_t = 2*nu*lpt, h_x = 2*nu*lpx, h_xx = 2*nu*lpxx
  const double ht = 2.0 * nu * lpt;
  const double hx = 2.0 * nu * lpx;
  const double hxx = 2.0 * nu * lpxx;
  out.kpz_pde_residual = std::abs(ht - (nu * hxx + 0.5 * hx * hx));

  // Burgers velocity u = -h_x = -2*nu*(log phi)_x = pL*u_left + pR*u_right:
  const double u = -hx;
  out.burgers_velocity = u;

  // Exact derivatives of u:
  //   u_x  = -2*nu*lpxx
  //   u_t  = -2*nu*(pL*pR*(kL - kR)*(wL - wR))
  //   u_xx = -2*nu*(pL*pR*(pR - pL)*(kL - kR)^3)
  const double ux = -2.0 * nu * lpxx;
  const double ut = -2.0 * nu * (pL * pR * (kL - kR) * (wL - wR));
  const double uxx = -2.0 * nu * (pL * pR * (pR - pL) * (kL - kR) * (kL - kR) * (kL - kR));
  out.burgers_pde_residual = std::abs(ut + u * ux - nu * uxx);

  // Closed-form Rankine-Hugoniot tanh profile:
  const double arg = ((u_left - u_right) / (4.0 * nu)) * (x - c * t);
  out.analytic_tanh_velocity = c - 0.5 * (u_left - u_right) * std::tanh(arg);
  out.cole_hopf_match_err = std::abs(u - out.analytic_tanh_velocity);
  return out;
}

// Exact spectral periodic Cole-Hopf evolution on [0, L) with N grid points:
// Given initial periodic height h0(x), computes exact Fourier heat evolution of
// phi0(x) = exp(h0(x) / (2*nu)), recovers h(x, t) and u(x, t) = -h_x(x, t),
// checks exact Burgers PDE residual at time t using spectral time/space derivatives,
// and compares against the inviscid tropical Hopf-Lax formula max_y [h0(y) - d(x,y)^2 / (2t)].
inline PeriodicColeHopfResult evolve_periodic_cole_hopf(
    const std::vector<double>& h0, double length, double nu, double t) {
  PeriodicColeHopfResult res;
  const std::size_t n = h0.size();
  res.length = length;
  res.viscosity = nu;
  res.time = t;
  res.x_grid.resize(n);
  res.h_initial = h0;
  res.u_initial.assign(n, 0.0);
  res.h_evolved.assign(n, 0.0);
  res.u_evolved.assign(n, 0.0);
  res.h_hopf_lax_inviscid.assign(n, 0.0);
  if (n < 4 || nu <= 0.0) return res;

  const double dx = length / static_cast<double>(n);
  for (std::size_t j = 0; j < n; ++j) res.x_grid[j] = static_cast<double>(j) * dx;

  // Shift h0 by its mean to keep exp(h0 / (2*nu)) well-conditioned (adds constant to h, zero effect on u).
  double h_mean = 0.0;
  for (double v : h0) h_mean += v;
  h_mean /= static_cast<double>(n);

  std::vector<double> phi0(n);
  for (std::size_t j = 0; j < n; ++j) {
    phi0[j] = std::exp((h0[j] - h_mean) / (2.0 * nu));
  }

  // Exact real DFT of phi0 and h0 (O(N^2), instant for N <= 256, zero external FFT deps).
  const std::size_t k_max = n / 2;
  std::vector<double> phi_cos(k_max + 1, 0.0), phi_sin(k_max + 1, 0.0);
  std::vector<double> h_cos(k_max + 1, 0.0), h_sin(k_max + 1, 0.0);
  const double inv_n = 1.0 / static_cast<double>(n);

  for (std::size_t k = 0; k <= k_max; ++k) {
    double pc = 0.0, ps = 0.0, hc = 0.0, hs = 0.0;
    const double factor = (k == 0 || (n % 2 == 0 && k == k_max)) ? inv_n : 2.0 * inv_n;
    for (std::size_t j = 0; j < n; ++j) {
      const double ang = 2.0 * kPi * static_cast<double>(k * j) * inv_n;
      const double c = std::cos(ang);
      const double s = std::sin(ang);
      pc += phi0[j] * c;
      ps += phi0[j] * s;
      hc += h0[j] * c;
      hs += h0[j] * s;
    }
    phi_cos[k] = factor * pc;
    phi_sin[k] = factor * ps;
    h_cos[k] = factor * hc;
    h_sin[k] = factor * hs;
  }

  // Reconstruct initial u0 = -h0_x spectrally, and evolved phi, phi_x, phi_xx, phi_xxx, phi_t, phi_xt.
  res.min_phi = std::numeric_limits<double>::infinity();
  const double two_pi_over_L = 2.0 * kPi / length;

  for (std::size_t j = 0; j < n; ++j) {
    const double x = res.x_grid[j];
    double h0_x = 0.0;
    double phi = 0.0, phix = 0.0, phixx = 0.0, phixxx = 0.0, phit = 0.0, phixt = 0.0;

    for (std::size_t k = 0; k <= k_max; ++k) {
      const double om = static_cast<double>(k) * two_pi_over_L;
      const double om2 = om * om;
      const double decay = std::exp(-nu * om2 * t);
      const double ang = om * x;
      const double c = std::cos(ang);
      const double s = std::sin(ang);

      // h0(x) = sum (h_cos*cos + h_sin*sin) => h0_x = sum om*(-h_cos*sin + h_sin*cos)
      if (k > 0 && !(n % 2 == 0 && k == k_max)) {
        h0_x += om * (-h_cos[k] * s + h_sin[k] * c);
      }

      const double ak = phi_cos[k] * decay;
      const double bk = phi_sin[k] * decay;
      const double mode = ak * c + bk * s;
      const double dmode = om * (-ak * s + bk * c);

      phi += mode;
      phix += dmode;
      phixx += -om2 * mode;
      phixxx += -om2 * dmode;
      phit += -nu * om2 * mode;
      phixt += -nu * om2 * dmode;
    }

    res.u_initial[j] = -h0_x;
    res.min_phi = std::min(res.min_phi, phi);
    res.h_evolved[j] = h_mean + 2.0 * nu * std::log(std::max(phi, 1e-300));
    const double u = -2.0 * nu * (phix / phi);
    res.u_evolved[j] = u;

    // Exact derivatives of u = -2*nu*(phix / phi):
    const double q = phix / phi;
    const double qx = (phixx * phi - phix * phix) / (phi * phi);
    const double qxx = (phixxx / phi) - 3.0 * q * (phixx / phi) + 2.0 * q * q * q;
    const double qt = (phixt * phi - phix * phit) / (phi * phi);
    const double ux = -2.0 * nu * qx;
    const double uxx = -2.0 * nu * qxx;
    const double ut = -2.0 * nu * qt;
    const double pde_res = std::abs(ut + u * ux - nu * uxx);
    res.burgers_pde_max_residual = std::max(res.burgers_pde_max_residual, pde_res);
    res.max_shock_gradient = std::max(res.max_shock_gradient, -ux);
  }

  for (std::size_t j = 0; j < n; ++j) {
    res.momentum_initial += res.u_initial[j] * dx;
    res.momentum_evolved += res.u_evolved[j] * dx;
    res.energy_initial += 0.5 * res.u_initial[j] * res.u_initial[j] * dx;
    res.energy_evolved += 0.5 * res.u_evolved[j] * res.u_evolved[j] * dx;
  }
  res.momentum_conservation_err = std::abs(res.momentum_evolved - res.momentum_initial);

  // Tropical / Legendre-Fenchel inviscid Hopf-Lax limit (nu -> 0+):
  //   h_HL(x, t) = max_{y in [0, L), m in {-1,0,1}} [ h0(y) - (x - (y + m*L))^2 / (2*t) ]
  double l2_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double best = -std::numeric_limits<double>::infinity();
    if (t <= 1e-12) {
      best = h0[i];
    } else {
      for (std::size_t j = 0; j < n; ++j) {
        double d = res.x_grid[i] - res.x_grid[j];
        if (d > 0.5 * length) d -= length;
        if (d < -0.5 * length) d += length;
        best = std::max(best, h0[j] - (d * d) / (2.0 * t));
      }
    }
    res.h_hopf_lax_inviscid[i] = best;
    const double diff = res.h_evolved[i] - best;
    l2_sum += diff * diff * dx;
  }
  res.inviscid_hopf_lax_l2_gap = std::sqrt(l2_sum / length);
  return res;
}

}  // namespace klimax::cole_hopf_kpz
