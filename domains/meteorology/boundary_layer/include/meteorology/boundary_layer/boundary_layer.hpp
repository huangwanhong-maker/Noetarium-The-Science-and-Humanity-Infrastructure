// Meteorology — Atmospheric Boundary Layer Dynamics:
// Exact Ekman (1905) planetary boundary layer spiral (u(z), v(z), exact 45-deg cross-isobaric surface turning,
// integrated Ekman transport perpendicular to geostrophic wind, Ekman pumping velocity), Monin-Obukhov surface-layer
// wind profile, and bulk Richardson number with Miles-Howard critical turbulence threshold Ri_c = 0.25.
//
// Pure header-only C++20, zero I/O, exact SI units. (ADR 0007, ADR 0285)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace meteorology::boundary_layer {

inline constexpr double EARTH_OMEGA = 7.292115e-5;  // rad s^-1
inline constexpr double VON_KARMAN = 0.40;
inline constexpr double GRAVITY_G = 9.80665;
inline constexpr double MILES_HOWARD_RIC = 0.25;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("meteorology::boundary_layer: ") + what);
}
}  // namespace detail

// Coriolis parameter f = 2 * Omega * sin(lat) (s^-1).
inline double coriolis_f(double latitude_deg) {
  detail::require(latitude_deg >= -90.0 && latitude_deg <= 90.0, "latitude out of [-90, 90]");
  return 2.0 * EARTH_OMEGA * std::sin(latitude_deg * std::numbers::pi / 180.0);
}

struct EkmanParams {
  double geostrophic_U_m_s = 12.0;  // Geostrophic wind aligned with +x (m/s)
  double eddy_viscosity_Km = 5.0;   // Constant vertical eddy viscosity K_m (m^2/s)
  double latitude_deg = 45.0;       // Latitude (deg; non-zero so f != 0)
  double air_density = 1.225;       // kg m^-3
};

struct EkmanPoint {
  double z_m = 0.0;
  double u_m_s = 0.0;
  double v_m_s = 0.0;
  double speed_m_s = 0.0;
  double turning_deg = 0.0;  // Angle relative to geostrophic wind (+x): +45 deg at z->0+ in NH
};

struct EkmanProfile {
  double coriolis_f_s = 0.0;
  double scale_height_m = 0.0;         // delta_E = sqrt(2 K_m / |f|)
  double ekman_depth_m = 0.0;          // D_E = pi * delta_E
  double surface_turning_deg = 0.0;    // Exact +/- 45 deg limit
  double cross_isobar_transport_kg_ms = 0.0; // M_y = sgn(f) * rho * U_g * delta_E / 2
  std::vector<EkmanPoint> levels;
};

// Evaluates exact analytical Ekman spiral from z = 0 to z_max_m.
inline EkmanProfile solve_ekman_spiral(const EkmanParams& p = {}, double z_max_m = 2000.0, std::size_t n_levels = 81) {
  const double f = coriolis_f(p.latitude_deg);
  detail::require(std::fabs(f) > 1e-7 && p.eddy_viscosity_Km > 0.0 && p.geostrophic_U_m_s > 0.0 &&
                      z_max_m > 0.0 && n_levels >= 5,
                  "invalid Ekman spiral parameters (non-equatorial latitude and positive K_m, U_g required)");
  const double sgn = (f >= 0.0) ? 1.0 : -1.0;
  const double delta = std::sqrt(2.0 * p.eddy_viscosity_Km / std::fabs(f));

  EkmanProfile out;
  out.coriolis_f_s = f;
  out.scale_height_m = delta;
  out.ekman_depth_m = std::numbers::pi * delta;
  out.surface_turning_deg = sgn * 45.0;
  out.cross_isobar_transport_kg_ms = sgn * p.air_density * p.geostrophic_U_m_s * (0.5 * delta);
  out.levels.reserve(n_levels);

  for (std::size_t i = 0; i < n_levels; ++i) {
    const double z = z_max_m * (static_cast<double>(i) / static_cast<double>(n_levels - 1));
    const double xi = z / delta;
    const double ex = std::exp(-xi);
    const double u = p.geostrophic_U_m_s * (1.0 - ex * std::cos(xi));
    const double v = sgn * p.geostrophic_U_m_s * ex * std::sin(xi);
    const double spd = std::hypot(u, v);
    const double ang = (i == 0) ? (sgn * 45.0) : (std::atan2(v, u) * 180.0 / std::numbers::pi);
    out.levels.push_back({z, u, v, spd, ang});
  }
  return out;
}

// Exact Ekman pumping vertical velocity at the top of the boundary layer: w_E = (delta_E / 2) * zeta_g * sgn(f).
// Cyclonic geostrophic vorticity (zeta_g > 0 in NH) drives upward Ekman pumping (w_E > 0)!
inline double ekman_pumping_m_s(double geostrophic_vorticity_s, double eddy_viscosity_Km, double latitude_deg) {
  const double f = coriolis_f(latitude_deg);
  detail::require(std::fabs(f) > 1e-7 && eddy_viscosity_Km > 0.0, "invalid Ekman pumping inputs");
  const double sgn = (f >= 0.0) ? 1.0 : -1.0;
  const double delta = std::sqrt(2.0 * eddy_viscosity_Km / std::fabs(f));
  return sgn * 0.5 * delta * geostrophic_vorticity_s;
}

// Bulk Richardson number Ri_b = (g / theta_mean) * (delta_theta * delta_z) / (delta_u^2 + delta_v^2).
// Dynamic shear instability / active turbulence occurs when Ri_b < Ri_c = 0.25 (Miles-Howard criterion).
inline double bulk_richardson_number(double theta_v_bottom_K, double theta_v_top_K, double dz_m,
                                     double du_m_s, double dv_m_s = 0.0) {
  detail::require(theta_v_bottom_K > 150.0 && theta_v_top_K > 150.0 && dz_m > 0.0, "invalid Richardson inputs");
  const double shear_sq = std::max(1e-12, du_m_s * du_m_s + dv_m_s * dv_m_s);
  const double theta_mean = 0.5 * (theta_v_bottom_K + theta_v_top_K);
  return (GRAVITY_G / theta_mean) * ((theta_v_top_K - theta_v_bottom_K) * dz_m) / shear_sq;
}

// Neutral logarithmic surface-layer wind speed u(z) = (u_* / kappa) * ln(z / z0).
inline double log_wind_profile_m_s(double u_star_m_s, double z_m, double z0_m) {
  detail::require(u_star_m_s >= 0.0 && z_m > z0_m && z0_m > 0.0, "invalid log wind profile inputs");
  return (u_star_m_s / VON_KARMAN) * std::log(z_m / z0_m);
}

}  // namespace meteorology::boundary_layer
