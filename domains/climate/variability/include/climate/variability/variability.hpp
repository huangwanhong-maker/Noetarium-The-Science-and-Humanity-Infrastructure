// Climate — Climate Variability: Jin (1997, J. Atmos. Sci. 54:811-829) Equatorial Pacific ENSO Recharge-Discharge
// Oscillator: exact Bjerknes Hopf bifurcation threshold, linear period & growth-rate eigensystem, nonlinear limit-cycle
// El Nino / La Nina integration, and Wyrtki warm-water volume (h_W) leading eastern Pacific SST (T_E) in quadrature (~90 deg).
//
// Pure header-only C++20, zero I/O. (ADR 0007, ADR 0135, ADR 0285)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace climate::variability {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("climate::variability: ") + what);
}
}  // namespace detail

// Jin (1997) Recharge-Discharge Oscillator (time in months):
//   dT_E / dt = R(mu_B) * T_E + gamma_h * h_W - e_nl * T_E^3
//   dh_W / dt = -r_damp * h_W - alpha_b * T_E
// where R(mu_B) = b_bjerknes * mu_B - eps_thermal.
struct EnsoRechargeParams {
  double mu_bjerknes = 0.72;     // Dimensionless ocean-atmosphere Bjerknes coupling (critical mu_c ~ 0.65)
  double b_bjerknes = 0.32;      // SST growth sensitivity to Bjerknes coupling (month^-1)
  double eps_thermal = 0.14;     // Surface heat-flux thermal damping (month^-1)
  double gamma_h = 0.015;        // Thermocline-to-SST feedback (K / (m * month))
  double r_damp = 0.068;         // Collective ocean-basin adjustment damping of h_W (month^-1)
  double alpha_b = 1.50;         // Sverdrup recharge-discharge transport sensitivity (m / (K * month))
  double e_nonlinear = 0.012;    // Cubic nonlinear saturation limiting El Nino amplitude (K^-2 month^-1)
};

struct EnsoStability {
  double growth_R_per_mo = 0.0;
  double critical_mu_c = 0.0;      // Exact Hopf threshold where trace(J) = R(mu_c) - r_damp == 0
  double trace_per_mo = 0.0;       // R - r_damp (> 0 supercritical limit cycle, < 0 damped)
  double det_per_mo2 = 0.0;        // gamma_h * alpha_b - R * r_damp
  double real_part_per_mo = 0.0;   // 0.5 * trace
  double omega_rad_per_mo = 0.0;   // sqrt(det - (trace/2)^2)
  double linear_period_yr = 0.0;   // 2*pi / (12 * omega)
  bool supercritical = false;
};

inline EnsoStability analyze_enso_stability(const EnsoRechargeParams& p = {}) {
  detail::require(p.b_bjerknes > 0.0 && p.gamma_h > 0.0 && p.alpha_b > 0.0 && p.r_damp > 0.0 && p.e_nonlinear > 0.0,
                  "invalid ENSO recharge-discharge parameters");
  EnsoStability out;
  out.growth_R_per_mo = p.b_bjerknes * p.mu_bjerknes - p.eps_thermal;
  out.critical_mu_c = (p.r_damp + p.eps_thermal) / p.b_bjerknes;
  out.trace_per_mo = out.growth_R_per_mo - p.r_damp;
  out.det_per_mo2 = p.gamma_h * p.alpha_b - out.growth_R_per_mo * p.r_damp;
  out.real_part_per_mo = 0.5 * out.trace_per_mo;
  const double disc = out.det_per_mo2 - out.real_part_per_mo * out.real_part_per_mo;
  out.omega_rad_per_mo = disc > 0.0 ? std::sqrt(disc) : 0.0;
  out.linear_period_yr = out.omega_rad_per_mo > 1e-9 ? (2.0 * std::numbers::pi) / (12.0 * out.omega_rad_per_mo) : 0.0;
  out.supercritical = out.trace_per_mo > 0.0 && disc > 0.0;
  return out;
}

struct EnsoTrajectory {
  std::vector<double> t_yr;
  std::vector<double> T_E_K;      // Eastern Pacific (Nino-3) SST anomaly (K)
  std::vector<double> h_W_m;      // Equatorial thermocline depth / warm-water volume anomaly (m)
  double peak_el_nino_K = 0.0;    // Max T_E in final half of run
  double min_la_nina_K = 0.0;     // Min T_E in final half of run
  double estimated_period_yr = 0.0;
  double hw_lead_months = 0.0;    // Lag maximizing cross-correlation corr(h_W(t), T_E(t + lag)): positive => h_W leads T_E!
  double quadrature_corr = 0.0;
};

inline EnsoTrajectory simulate_enso(const EnsoRechargeParams& p = {}, double T0 = 0.5, double h0 = 0.0,
                                    double n_years = 40.0, double dt_mo = 0.1) {
  detail::require(n_years > 2.0 && dt_mo > 0.0, "invalid ENSO simulation horizon");
  const double R = p.b_bjerknes * p.mu_bjerknes - p.eps_thermal;
  const double total_mo = 12.0 * n_years;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(total_mo / dt_mo));

  std::vector<double> mo_t, mo_T, mo_h;
  const std::size_t sample_every = std::max<std::size_t>(1, static_cast<std::size_t>(std::round(1.0 / dt_mo)));

  double T = T0, h = h0;
  auto rhs = [&](double tv, double hv, double& dT, double& dh) {
    dT = R * tv + p.gamma_h * hv - p.e_nonlinear * tv * tv * tv;
    dh = -p.r_damp * hv - p.alpha_b * tv;
  };

  for (std::size_t k = 0; k <= steps; ++k) {
    if (k % sample_every == 0) {
      mo_t.push_back(static_cast<double>(k) * dt_mo / 12.0);
      mo_T.push_back(T);
      mo_h.push_back(h);
    }
    if (k == steps) break;
    double k1t, k1h, k2t, k2h, k3t, k3h, k4t, k4h;
    rhs(T, h, k1t, k1h);
    rhs(T + 0.5 * dt_mo * k1t, h + 0.5 * dt_mo * k1h, k2t, k2h);
    rhs(T + 0.5 * dt_mo * k2t, h + 0.5 * dt_mo * k2h, k3t, k3h);
    rhs(T + dt_mo * k3t, h + dt_mo * k3h, k4t, k4h);
    T += (dt_mo / 6.0) * (k1t + 2.0 * k2t + 2.0 * k3t + k4t);
    h += (dt_mo / 6.0) * (k1h + 2.0 * k2h + 2.0 * k3h + k4h);
  }

  EnsoTrajectory out;
  out.t_yr = mo_t;
  out.T_E_K = mo_T;
  out.h_W_m = mo_h;

  // Analyze second half (settled limit cycle or damped tail)
  const std::size_t half = mo_T.size() / 2;
  double hi = -1e9, lo = 1e9;
  std::vector<double> peaks;
  for (std::size_t i = half + 1; i + 1 < mo_T.size(); ++i) {
    hi = std::max(hi, mo_T[i]);
    lo = std::min(lo, mo_T[i]);
    if (mo_T[i] > 0.2 && mo_T[i] > mo_T[i - 1] && mo_T[i] >= mo_T[i + 1]) {
      peaks.push_back(mo_t[i]);
    }
  }
  out.peak_el_nino_K = hi;
  out.min_la_nina_K = lo;
  if (peaks.size() >= 2) {
    out.estimated_period_yr = (peaks.back() - peaks.front()) / static_cast<double>(peaks.size() - 1);
  }

  // Lagged cross-correlation corr(h_W(t), T_E(t + lag)) for lag = 0..24 months
  double best_corr = -2.0;
  int best_lag = 0;
  for (int lag = 0; lag <= 24; ++lag) {
    double s_h = 0.0, s_t = 0.0, s_ht = 0.0, s_hh = 0.0, s_tt = 0.0;
    std::size_t cnt = 0;
    for (std::size_t i = half; i + static_cast<std::size_t>(lag) < mo_T.size(); ++i) {
      const double hv = mo_h[i];
      const double tv = mo_T[i + static_cast<std::size_t>(lag)];
      s_h += hv; s_t += tv; s_ht += hv * tv; s_hh += hv * hv; s_tt += tv * tv;
      ++cnt;
    }
    if (cnt < 10) continue;
    const double n = static_cast<double>(cnt);
    const double cov = s_ht - (s_h * s_t) / n;
    const double den = std::sqrt(std::max(1e-18, (s_hh - s_h * s_h / n) * (s_tt - s_t * s_t / n)));
    const double r = cov / den;
    if (r > best_corr) {
      best_corr = r;
      best_lag = lag;
    }
  }
  out.hw_lead_months = static_cast<double>(best_lag);
  out.quadrature_corr = best_corr;
  return out;
}

}  // namespace climate::variability
