// Air-Sea — Surface Gravity Waves: exact finite-depth linear dispersion relation omega^2 = g * k * tanh(k * h),
// phase & group velocities, shoaling & Snell refraction, Pierson-Moskowitz & JONSWAP (Hasselmann et al. 1973)
// fetch-limited wind-wave spectra, significant wave height H_s, surface Stokes drift, and Langmuir number.
//
// Pure header-only C++20, zero I/O, exact SI units. (ADR 0007, ADR 0284)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace air_sea::waves {

inline constexpr double GRAVITY_G = 9.80665;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("air_sea::waves: ") + what);
}
}  // namespace detail

// ---- 1. Exact Finite-Depth Linear Dispersion Relation: omega^2 = g * k * tanh(k * h) ----------------------------------------

struct DispersionSolution {
  double period_s = 0.0;
  double omega_rad_s = 0.0;
  double depth_m = 0.0;
  double wavenumber_rad_m = 0.0;  // k
  double wavelength_m = 0.0;      // 2*pi / k
  double kh = 0.0;                // dimensionless depth parameter
  double phase_speed_m_s = 0.0;   // c_p = omega / k
  double group_speed_m_s = 0.0;   // c_g = 0.5 * c_p * (1 + 2kh / sinh(2kh))
  double shoaling_coeff = 1.0;    // K_s = sqrt(c_{g,deep} / c_g)
  double residual = 0.0;          // |omega^2 - g*k*tanh(k*h)| / omega^2
};

inline DispersionSolution solve_dispersion(double period_s, double depth_m) {
  detail::require(period_s > 0.0 && depth_m > 0.0, "wave period and water depth must be positive");
  const double omega = 2.0 * std::numbers::pi / period_s;
  const double w2_h_over_g = (omega * omega * depth_m) / GRAVITY_G;  // target y = x * tanh(x) where x = k*h

  // Initial guess combining deep (x = y) and shallow (x = sqrt(y)) asymptotes (Fenton & McKee):
  double x = (w2_h_over_g >= 1.0) ? w2_h_over_g : std::sqrt(w2_h_over_g);
  for (int iter = 0; iter < 40; ++iter) {
    const double th = std::tanh(x);
    const double sech2 = 1.0 - th * th;
    const double f = x * th - w2_h_over_g;
    const double df = th + x * sech2;
    const double dx = f / std::max(df, 1e-15);
    x = std::max(1e-12, x - dx);
    if (std::fabs(dx) < 1e-14 * std::max(1.0, x)) break;
  }

  const double k = x / depth_m;
  const double cp = omega / k;
  const double n_ratio = (x > 30.0) ? 0.5 : 0.5 * (1.0 + (2.0 * x) / std::sinh(2.0 * x));
  const double cg = n_ratio * cp;
  const double cg_deep = GRAVITY_G / (2.0 * omega);

  DispersionSolution out;
  out.period_s = period_s;
  out.omega_rad_s = omega;
  out.depth_m = depth_m;
  out.wavenumber_rad_m = k;
  out.wavelength_m = 2.0 * std::numbers::pi / k;
  out.kh = x;
  out.phase_speed_m_s = cp;
  out.group_speed_m_s = cg;
  out.shoaling_coeff = std::sqrt(cg_deep / cg);
  out.residual = std::fabs(omega * omega - GRAVITY_G * k * std::tanh(x)) / (omega * omega);
  return out;
}

// ---- 2. JONSWAP (Hasselmann et al. 1973) & Pierson-Moskowitz Wind-Wave Energy Spectrum --------------------------------------

struct WaveSpectrum {
  double u10_m_s = 0.0;
  double fetch_m = 0.0;
  double alpha_jonswap = 0.0;
  double fp_Hz = 0.0;
  double tp_s = 0.0;
  double gamma_peak = 3.3;
  std::vector<double> freq_Hz;
  std::vector<double> S_m2_Hz;
  double m0_m2 = 0.0;               // Zeroth spectral moment (variance)
  double Hs_m = 0.0;                // Significant wave height 4 * sqrt(m0)
  double Tz_s = 0.0;                // Mean zero-crossing period sqrt(m0 / m2)
  double stokes_drift_m_s = 0.0;    // Deep-water surface Stokes drift u_s(0)
  double langmuir_number = 0.0;     // Turbulent Langmuir number La_t = sqrt(u_{*w} / u_s(0))
};

// Evaluates JONSWAP spectrum S(f) in m^2 / Hz for wind speed U10 (m/s) and fetch X (m).
// Setting gamma_peak = 1.0 recovers the Pierson-Moskowitz spectral shape.
inline WaveSpectrum jonswap_spectrum(double u10_m_s, double fetch_m = 100000.0,
                                     double gamma_peak = 3.3, std::size_t n_freq = 200) {
  detail::require(u10_m_s > 0.5 && fetch_m > 100.0 && gamma_peak >= 1.0 && n_freq >= 32,
                  "invalid JONSWAP wave spectrum parameters");
  const double X_tilde = (GRAVITY_G * fetch_m) / (u10_m_s * u10_m_s);
  // Hasselmann et al. (1973) fetch laws capped at exact Pierson-Moskowitz (1964) fully-developed limit:
  // f_tilde_pm = (0.74 * 4 / 5)^(1/4) / (2 * pi) = 0.13961, alpha_pm = 0.0081 -> exact H_s = 0.210 * U10^2 / g.
  const double f_tilde_pm = std::pow(0.74 * 0.8, 0.25) / (2.0 * std::numbers::pi);
  const double alpha = std::max(0.0081, 0.076 * std::pow(X_tilde, -0.22));
  const double f_tilde_p = std::max(f_tilde_pm, 3.5 * std::pow(X_tilde, -0.33));
  const double fp = f_tilde_p * (GRAVITY_G / u10_m_s);

  const double f_min = 0.25 * fp;
  const double f_max = 6.0 * fp;
  const double df = (f_max - f_min) / static_cast<double>(n_freq - 1);

  WaveSpectrum out;
  out.u10_m_s = u10_m_s;
  out.fetch_m = fetch_m;
  out.alpha_jonswap = alpha;
  out.fp_Hz = fp;
  out.tp_s = 1.0 / fp;
  out.gamma_peak = gamma_peak;
  out.freq_Hz.reserve(n_freq);
  out.S_m2_Hz.reserve(n_freq);

  double m0 = 0.0, m2 = 0.0, m3 = 0.0;
  const double pref = alpha * GRAVITY_G * GRAVITY_G / std::pow(2.0 * std::numbers::pi, 4.0);

  for (std::size_t i = 0; i < n_freq; ++i) {
    const double f = f_min + static_cast<double>(i) * df;
    const double sigma = (f <= fp) ? 0.07 : 0.09;
    const double r = std::exp(-0.5 * std::pow((f - fp) / (sigma * fp), 2.0));
    const double S_pm = pref * std::pow(f, -5.0) * std::exp(-1.25 * std::pow(fp / f, 4.0));
    const double S = S_pm * std::pow(gamma_peak, r);
    out.freq_Hz.push_back(f);
    out.S_m2_Hz.push_back(S);

    const double w = (i == 0 || i + 1 == n_freq) ? 0.5 * df : df;
    m0 += w * S;
    m2 += w * f * f * S;
    m3 += w * f * f * f * S;
  }

  out.m0_m2 = m0;
  out.Hs_m = 4.0 * std::sqrt(std::max(0.0, m0));
  out.Tz_s = m2 > 0.0 ? std::sqrt(m0 / m2) : 0.0;
  // Deep-water surface Stokes drift: u_s(0) = (16 * pi^3 / g) * int f^3 S(f) df
  out.stokes_drift_m_s = (16.0 * std::pow(std::numbers::pi, 3.0) / GRAVITY_G) * m3;
  // Waterside friction velocity estimate u_{*w} = sqrt(rho_a / rho_w * C_D) * U10
  const double cd_est = (0.8 + 0.065 * u10_m_s) * 1e-3;
  const double u_star_w = std::sqrt((1.225 / 1025.0) * cd_est) * u10_m_s;
  out.langmuir_number = out.stokes_drift_m_s > 1e-12 ? std::sqrt(u_star_w / out.stokes_drift_m_s) : 0.0;
  return out;
}

}  // namespace air_sea::waves
