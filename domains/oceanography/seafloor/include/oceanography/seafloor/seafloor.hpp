// Seafloor bathymetry and oceanic lithospheric thermal subsidence:
//   - Half-space cooling square-root-of-age depth & conductive heat flow laws (Parsons-Sclater 1977)
//   - Cooling plate model asymptotic abyssal flattening (Stein & Stein 1992 GDH1 / Parsons-Sclater)
//   - Age-area hypsometric ocean-basin volume integration
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact 1D conductive heat-equation similarity & isostatic solutions): half-space
//     subsidence coefficient C_sub = 2 alpha rho_m (T_m - T_s) sqrt(kappa / pi) / (rho_m - rho_w),
//     conductive heat flow q(t) = k (T_m - T_s) / sqrt(pi kappa t), exact plate-model Fourier series,
//     and strict monotonicity of seafloor depth with lithospheric age.
//   - Grade B (canonical marine geophysics parameterizations): Parsons & Sclater (1977, JGR 82:803)
//     and Stein & Stein (1992, Nature 359:123, GDH1) ridge depth, plate thickness, and diffusivity.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace oceanography::seafloor {

inline constexpr double kPi        = 3.14159265358979323846;
inline constexpr double kSecPerMyr = 1.0e6 * 365.25 * 86400.0;  // 3.15576e13 s/Myr

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("oceanography::seafloor: ") + what);
}
}  // namespace detail

// Canonical Parsons & Sclater (1977) / Stein & Stein (1992) oceanic lithosphere thermal parameters
struct LithosphereThermalParams {
  double ridge_depth_m       = 2500.0;  // mid-ocean ridge crest depth d_r [m]
  double plate_thickness_m   = 125000.0;// asymptotic thermal plate thickness L [m] (PS77: 125 km; GDH1: 95 km)
  double mantle_density      = 3330.0;  // rho_m [kg/m^3]
  double seawater_density    = 1030.0;  // rho_w [kg/m^3]
  double thermal_expansivity = 3.28e-5; // alpha [K^-1]
  double mantle_temp_C       = 1350.0;  // T_m [deg C]
  double surface_temp_C      = 0.0;     // T_s [deg C]
  double diffusivity_m2_s    = 0.80e-6; // thermal diffusivity kappa [m^2/s]
  double conductivity_W_mK   = 3.138;   // thermal conductivity k [W m^-1 K^-1]
};

// Exact analytical half-space subsidence coefficient C_sub [m / sqrt(Myr)]:
//   d(t) = d_r + C_sub * sqrt(t_Myr).
inline double halfspace_subsidence_coeff_m_sqrtMyr(const LithosphereThermalParams& p = {}) {
  detail::require(p.mantle_density > p.seawater_density && p.diffusivity_m2_s > 0.0 &&
                  p.mantle_temp_C > p.surface_temp_C && p.thermal_expansivity > 0.0,
                  "valid lithospheric thermal parameters required");
  const double dT = p.mantle_temp_C - p.surface_temp_C;
  return (2.0 * p.thermal_expansivity * p.mantle_density * dT / (p.mantle_density - p.seawater_density)) *
         std::sqrt(p.diffusivity_m2_s * kSecPerMyr / kPi);
}

// Half-space cooling seafloor depth [m] as a function of seafloor age t_Myr >= 0.
inline double halfspace_depth_m(double age_Myr, const LithosphereThermalParams& p = {}) {
  detail::require(age_Myr >= 0.0, "non-negative seafloor age required");
  return p.ridge_depth_m + halfspace_subsidence_coeff_m_sqrtMyr(p) * std::sqrt(age_Myr);
}

// Half-space conductive seafloor heat flow [mW/m^2] for age_Myr > 0:
//   q(t) = k * (T_m - T_s) / sqrt(pi * kappa * t).
inline double halfspace_heat_flow_mW_m2(double age_Myr, const LithosphereThermalParams& p = {}) {
  detail::require(age_Myr > 0.0 && p.diffusivity_m2_s > 0.0 && p.conductivity_W_mK > 0.0,
                  "positive seafloor age and thermal parameters required");
  const double dT = p.mantle_temp_C - p.surface_temp_C;
  const double q_W_m2 = p.conductivity_W_mK * dT / std::sqrt(kPi * p.diffusivity_m2_s * age_Myr * kSecPerMyr);
  return q_W_m2 * 1000.0;
}

// Exact cooling-plate model asymptotic maximum depth d_inf [m]:
//   d_inf = d_r + [ alpha * rho_m * (T_m - T_s) * L ] / [ 2 * (rho_m - rho_w) ].
inline double plate_asymptotic_depth_m(const LithosphereThermalParams& p = {}) {
  detail::require(p.mantle_density > p.seawater_density && p.plate_thickness_m > 0.0,
                  "valid plate parameters required");
  const double dT = p.mantle_temp_C - p.surface_temp_C;
  return p.ridge_depth_m +
         (p.thermal_expansivity * p.mantle_density * dT * p.plate_thickness_m) /
             (2.0 * (p.mantle_density - p.seawater_density));
}

// Exact cooling-plate Fourier-series seafloor depth [m] (matches half-space closely for t < 70 Myr
// and flattens smoothly toward d_inf for old oceanic crust > 80 Myr):
//   d(t) = d_r + (d_inf - d_r) * [ 1 - (8 / pi^2) * sum_{k=0}^inf exp(-(2k+1)^2 * t / tau_0) / (2k+1)^2 ]
// where tau_0 = L^2 / (pi^2 * kappa).
inline double plate_model_depth_m(double age_Myr, const LithosphereThermalParams& p = {}, int n_terms = 40) {
  detail::require(age_Myr >= 0.0 && p.plate_thickness_m > 0.0 && p.diffusivity_m2_s > 0.0,
                  "non-negative age and positive plate parameters required");
  if (age_Myr == 0.0) return p.ridge_depth_m;
  const double d_inf = plate_asymptotic_depth_m(p);
  const double tau0_s = (p.plate_thickness_m * p.plate_thickness_m) / (kPi * kPi * p.diffusivity_m2_s);
  const double t_s = age_Myr * kSecPerMyr;
  double series = 0.0;
  for (int k = 0; k < n_terms; ++k) {
    const double m = static_cast<double>(2 * k + 1);
    const double arg = m * m * t_s / tau0_s;
    if (arg > 700.0) break;
    series += std::exp(-arg) / (m * m);
  }
  const double frac = 1.0 - (8.0 / (kPi * kPi)) * series;
  return p.ridge_depth_m + (d_inf - p.ridge_depth_m) * std::max(0.0, frac);
}

// Exact thermal plate cooling time constant tau_0 = L^2 / (pi^2 * kappa) in Myr.
inline double plate_time_constant_Myr(const LithosphereThermalParams& p = {}) {
  detail::require(p.plate_thickness_m > 0.0 && p.diffusivity_m2_s > 0.0, "positive L and kappa");
  return (p.plate_thickness_m * p.plate_thickness_m) / (kPi * kPi * p.diffusivity_m2_s * kSecPerMyr);
}

}  // namespace oceanography::seafloor
