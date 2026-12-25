// Developmental Biology — Morphogen Patterning & Turing Reaction-Diffusion Instability:
// Synthesis-diffusion-decay morphogen gradient (decay length lambda = sqrt(D/k)), Wolpert (1969) French Flag
// positional information & Gregor (2007) positional error, and exact Turing (1952) / Gierer-Meinhardt (1972)
// activator-inhibitor dispersion & 1D periodic finite-difference PDE pattern emergence.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0286)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace developmental_biology::patterning {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("developmental_biology::patterning: ") + what);
}
}  // namespace detail

// ---- 1. Synthesis-Diffusion-Decay (SDD) Morphogen Gradient & Wolpert French Flag -------------------------------------------

struct MorphogenParams {
  double flux_j0 = 1.0;        // Morphogen boundary influx at x = 0
  double diffusion_D = 10.0;   // Effective diffusion coefficient (um^2 / s)
  double decay_k = 0.001;      // First-order degradation rate (s^-1) -> lambda = sqrt(D/k) = 100 um
};

inline double morphogen_decay_length(const MorphogenParams& p) {
  detail::require(p.diffusion_D > 0.0 && p.decay_k > 0.0, "diffusion and decay must be positive");
  return std::sqrt(p.diffusion_D / p.decay_k);
}

// Exact steady-state solution of D * c''(x) - k * c(x) = 0 with -D * c'(0) = j0, c(inf) = 0.
inline double morphogen_concentration(double x, const MorphogenParams& p) {
  detail::require(x >= 0.0 && p.flux_j0 > 0.0, "invalid morphogen position or flux");
  const double lam = morphogen_decay_length(p);
  const double c0 = p.flux_j0 / std::sqrt(p.diffusion_D * p.decay_k);
  return c0 * std::exp(-x / lam);
}

// Wolpert (1969) French Flag boundary position x_th where c(x_th) = threshold: x_th = lambda * ln(c0 / threshold).
inline double french_flag_boundary(double threshold, const MorphogenParams& p) {
  const double c0 = morphogen_concentration(0.0, p);
  detail::require(threshold > 0.0 && threshold < c0, "threshold must lie strictly in (0, c0)");
  return morphogen_decay_length(p) * std::log(c0 / threshold);
}

// Gregor et al. (2007) positional reading error sigma_x = sigma_c / |dc/dx| = lambda * (sigma_c / c(x)).
inline double positional_error(double x, double relative_conc_noise, const MorphogenParams& p) {
  detail::require(x >= 0.0 && relative_conc_noise >= 0.0, "position and noise must be non-negative");
  return morphogen_decay_length(p) * relative_conc_noise;
}

// ---- 2. Turing (1952) / Gierer-Meinhardt (1972) Activator-Inhibitor Reaction-Diffusion -------------------------------------
// Nondimensional Gierer-Meinhardt kinetics:
//   du/dt = rho * (u^2 / v + b_base) - mu_u * u + D_u * u_xx
//   dv/dt = rho * u^2                - mu_v * v + D_v * v_xx

struct GiererMeinhardtParams {
  double rho = 1.0;
  double b_base = 0.05;     // Basal activator production
  double mu_u = 1.0;        // Activator decay
  double mu_v = 2.0;        // Inhibitor decay (> mu_u for homogeneous stability!)
  double D_u = 0.01;        // Short-range activator diffusivity
  double D_v = 0.50;        // Long-range inhibitor diffusivity (D_v >> D_u drives Turing stripes!)
};

struct TuringAnalysis {
  double u_star = 0.0;
  double v_star = 0.0;
  double J_uu = 0.0, J_uv = 0.0, J_vu = 0.0, J_vv = 0.0;
  double trace_homog = 0.0;      // Must be < 0 for homogeneous stability
  double det_homog = 0.0;        // Must be > 0 for homogeneous stability
  double turing_margin = 0.0;    // (D_v * J_uu + D_u * J_vv) - 2 * sqrt(D_u * D_v * det_homog) > 0 => Turing unstable!
  double critical_k = 0.0;       // Dominant unstable wavenumber k_c
  double wavelength_L = 0.0;     // Dominant Turing pattern wavelength 2*pi / k_c
  double max_growth_rate = 0.0;  // Max real eigenvalue Re(lambda(k)) across k > 0
  bool turing_unstable = false;
};

inline TuringAnalysis analyze_turing_instability(const GiererMeinhardtParams& p = {}) {
  detail::require(p.rho > 0.0 && p.b_base >= 0.0 && p.mu_u > 0.0 && p.mu_v > 0.0 && p.D_u > 0.0 && p.D_v > 0.0,
                  "invalid Gierer-Meinhardt parameters");
  // Homogeneous equilibrium: v* = (rho / mu_v) * u*^2  =>  mu_v / u* + rho * b_base = mu_u * u*
  // Wait: u*^2 / v* = mu_v / rho, so rho*(mu_v/rho + b_base) = mu_u * u*  =>  u* = (mu_v + rho*b_base) / mu_u!
  const double u_s = (p.mu_v + p.rho * p.b_base) / p.mu_u;
  const double v_s = (p.rho / p.mu_v) * u_s * u_s;

  // Exact analytical Jacobian at (u*, v*):
  const double f_u = 2.0 * p.rho * u_s / v_s - p.mu_u;            // = 2*mu_v / u* - mu_u
  const double f_v = -p.rho * (u_s * u_s) / (v_s * v_s);          // = -mu_v^2 / (rho * u*^2)
  const double g_u = 2.0 * p.rho * u_s;
  const double g_v = -p.mu_v;

  TuringAnalysis out;
  out.u_star = u_s;
  out.v_star = v_s;
  out.J_uu = f_u; out.J_uv = f_v; out.J_vu = g_u; out.J_vv = g_v;
  out.trace_homog = f_u + g_v;
  out.det_homog = f_u * g_v - f_v * g_u;

  const double cross = p.D_v * f_u + p.D_u * g_v;
  const double thresh = 2.0 * std::sqrt(std::max(0.0, p.D_u * p.D_v * out.det_homog));
  out.turing_margin = cross - thresh;
  out.turing_unstable = (out.trace_homog < 0.0) && (out.det_homog > 0.0) && (out.turing_margin > 0.0);

  if (out.turing_unstable) {
    // Find exact maximum dispersion growth rate over k^2 > 0
    const double k2_min = std::max(1e-6, (cross - std::sqrt(std::max(0.0, cross * cross - 4.0 * p.D_u * p.D_v * out.det_homog))) / (2.0 * p.D_u * p.D_v));
    const double k2_max = (cross + std::sqrt(std::max(0.0, cross * cross - 4.0 * p.D_u * p.D_v * out.det_homog))) / (2.0 * p.D_u * p.D_v);
    double best_lam = -1e9, best_k = std::sqrt(0.5 * (k2_min + k2_max));
    for (int i = 0; i <= 200; ++i) {
      const double k2 = k2_min + (k2_max - k2_min) * (static_cast<double>(i) / 200.0);
      const double tr_k = out.trace_homog - (p.D_u + p.D_v) * k2;
      const double det_k = out.det_homog - cross * k2 + p.D_u * p.D_v * k2 * k2;
      const double disc = tr_k * tr_k - 4.0 * det_k;
      const double lam = (disc >= 0.0) ? 0.5 * (tr_k + std::sqrt(disc)) : 0.5 * tr_k;
      if (lam > best_lam) { best_lam = lam; best_k = std::sqrt(k2); }
    }
    out.critical_k = best_k;
    out.wavelength_L = (2.0 * std::numbers::pi) / best_k;
    out.max_growth_rate = best_lam;
  }
  return out;
}

struct TuringPattern1D {
  std::vector<double> x;
  std::vector<double> u;
  std::vector<double> v;
  double spatial_amplitude_u = 0.0;  // max(u) - min(u)
  std::size_t peak_count = 0;
};

// 1D periodic finite-difference Gierer-Meinhardt PDE simulator from deterministic small perturbation around (u*, v*).
inline TuringPattern1D simulate_turing_1d(const GiererMeinhardtParams& p = {}, std::size_t nx = 64,
                                          double domain_L = 12.0, double t_end = 25.0, double dt = 0.002) {
  detail::require(nx >= 16 && domain_L > 0.0 && t_end > 0.0 && dt > 0.0, "invalid 1D Turing simulation parameters");
  const auto ana = analyze_turing_instability(p);
  const double dx = domain_L / static_cast<double>(nx);
  // Enforce CFL stability safety on explicit diffusion step:
  const double dt_safe = std::min(dt, 0.22 * dx * dx / std::max(p.D_u, p.D_v));
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt_safe));

  std::vector<double> u(nx), v(nx), un(nx), vn(nx);
  std::uint64_t rng = 0x517cc1b727220a95ULL;
  for (std::size_t i = 0; i < nx; ++i) {
    rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
    const double noise = (static_cast<double>((rng >> 33) & 0x7fffffffULL) / 2147483647.0 - 0.5) * 0.04;
    u[i] = std::max(0.05, ana.u_star * (1.0 + noise));
    v[i] = ana.v_star;
  }

  const double inv_dx2 = 1.0 / (dx * dx);
  for (std::size_t step = 0; step < steps; ++step) {
    for (std::size_t i = 0; i < nx; ++i) {
      const std::size_t im = (i + nx - 1) % nx;
      const std::size_t ip = (i + 1) % nx;
      const double lap_u = (u[im] - 2.0 * u[i] + u[ip]) * inv_dx2;
      const double lap_v = (v[im] - 2.0 * v[i] + v[ip]) * inv_dx2;
      const double du = p.rho * (u[i] * u[i] / std::max(v[i], 1e-6) + p.b_base) - p.mu_u * u[i] + p.D_u * lap_u;
      const double dv = p.rho * (u[i] * u[i]) - p.mu_v * v[i] + p.D_v * lap_v;
      un[i] = std::max(1e-4, u[i] + dt_safe * du);
      vn[i] = std::max(1e-4, v[i] + dt_safe * dv);
    }
    u.swap(un);
    v.swap(vn);
  }

  TuringPattern1D out;
  out.x.resize(nx);
  for (std::size_t i = 0; i < nx; ++i) out.x[i] = static_cast<double>(i) * dx;
  out.u = u;
  out.v = v;
  const auto [mn, mx] = std::minmax_element(u.begin(), u.end());
  out.spatial_amplitude_u = *mx - *mn;
  if (out.spatial_amplitude_u > 0.2) {
    const double mid = 0.5 * (*mn + *mx);
    for (std::size_t i = 0; i < nx; ++i) {
      const std::size_t im = (i + nx - 1) % nx;
      const std::size_t ip = (i + 1) % nx;
      if (u[i] > mid && u[i] >= u[im] && u[i] > u[ip]) ++out.peak_count;
    }
  }
  return out;
}

}  // namespace developmental_biology::patterning
