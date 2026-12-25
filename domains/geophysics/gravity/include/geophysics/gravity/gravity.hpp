// Geophysics — Gravity Anomalies & Crustal Isostasy:
// Exact WGS84 Somigliana normal gravity formula g_0(latitude), Free-Air & Bouguer slab gravity anomalies,
// Airy-Heiskanen mountain root & oceanic anti-root isostatic compensation, and Pratt-Hayford variable-density isostasy.
//
// Pure header-only C++20, zero I/O, exact SI / mGal conventions (1 mGal = 1e-5 m s^-2). (ADR 0286)

#pragma once

#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

namespace geophysics::gravity {

inline constexpr double GRAV_G = 6.67430e-11;             // m^3 kg^-1 s^-2 (CODATA 2018)
inline constexpr double WGS84_GE = 9.7803253359;          // Equatorial normal gravity (m s^-2)
inline constexpr double WGS84_SOMIGLIANA_K = 0.00193185265241;
inline constexpr double WGS84_E2 = 0.00669437999014;      // First eccentricity squared
inline constexpr double FREE_AIR_GRAD_MGAL_M = 0.3086;    // Standard free-air gradient (mGal / m)

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("geophysics::gravity: ") + what);
}
}  // namespace detail

// Exact WGS84 Somigliana normal gravity on the reference ellipsoid g_0(latitude_deg) (m s^-2).
inline double somigliana_normal_gravity_m_s2(double latitude_deg) {
  detail::require(latitude_deg >= -90.0 && latitude_deg <= 90.0, "latitude out of [-90, 90]");
  const double s = std::sin(latitude_deg * std::numbers::pi / 180.0);
  const double s2 = s * s;
  return WGS84_GE * (1.0 + WGS84_SOMIGLIANA_K * s2) / std::sqrt(1.0 - WGS84_E2 * s2);
}

// Free-Air gravity anomaly (mGal) from observed gravity g_obs (m/s^2), latitude (deg), and elevation h (m).
inline double free_air_anomaly_mGal(double g_obs_m_s2, double latitude_deg, double elevation_m) {
  const double g0 = somigliana_normal_gravity_m_s2(latitude_deg);
  return (g_obs_m_s2 - g0) * 1e5 + FREE_AIR_GRAD_MGAL_M * elevation_m;
}

// Simple Bouguer slab gravity anomaly (mGal): removes attraction of infinite rock slab 2*pi*G*rho*h.
inline double bouguer_anomaly_mGal(double g_obs_m_s2, double latitude_deg, double elevation_m,
                                   double rock_density_kg_m3 = 2670.0) {
  detail::require(rock_density_kg_m3 > 0.0, "rock density must be positive");
  const double faa = free_air_anomaly_mGal(g_obs_m_s2, latitude_deg, elevation_m);
  const double bouguer_corr = (2.0 * std::numbers::pi * GRAV_G * rock_density_kg_m3 * elevation_m) * 1e5;  // mGal
  return faa - bouguer_corr;
}

struct AiryIsostasyResult {
  double root_depth_m = 0.0;        // Mountain root below normal crust (> 0) or oceanic anti-root (< 0)
  double total_crust_thickness_m = 0.0;
  double base_pressure_Pa = 0.0;    // Exact hydrostatic pressure at compensation depth
  double compensation_residual_Pa = 0.0;
};

// Exact Airy-Heiskanen (1855) hydrostatic isostasy for continental mountain elevation h >= 0:
//   rho_c * (h + T0 + r) == rho_c * T0 + rho_m * r  =>  r = h * rho_c / (rho_m - rho_c).
inline AiryIsostasyResult airy_mountain_root(double elevation_m, double normal_crust_m = 35000.0,
                                             double rho_crust = 2800.0, double rho_mantle = 3300.0,
                                             double g = 9.80665) {
  detail::require(elevation_m >= 0.0 && normal_crust_m > 0.0 && rho_mantle > rho_crust && rho_crust > 0.0,
                  "invalid Airy mountain parameters");
  const double r = elevation_m * (rho_crust / (rho_mantle - rho_crust));
  const double p_mtn = g * rho_crust * (elevation_m + normal_crust_m + r);
  const double p_ref = g * (rho_crust * normal_crust_m + rho_mantle * r);
  return {r, elevation_m + normal_crust_m + r, p_mtn, std::fabs(p_mtn - p_ref)};
}

// Exact Airy-Heiskanen isostasy for ocean basin of water depth d_w >= 0 (thinned oceanic crust with mantle anti-root):
//   rho_w * d_w + rho_c * (T0 - d_w - a) + rho_m * a == rho_c * T0  =>  a = d_w * (rho_c - rho_w) / (rho_m - rho_c).
inline AiryIsostasyResult airy_ocean_antiroot(double water_depth_m, double normal_crust_m = 35000.0,
                                              double rho_water = 1030.0, double rho_crust = 2800.0,
                                              double rho_mantle = 3300.0, double g = 9.80665) {
  detail::require(water_depth_m >= 0.0 && normal_crust_m > water_depth_m &&
                      rho_mantle > rho_crust && rho_crust > rho_water,
                  "invalid Airy oceanic parameters");
  const double a = water_depth_m * ((rho_crust - rho_water) / (rho_mantle - rho_crust));
  const double crust_thick = normal_crust_m - water_depth_m - a;
  detail::require(crust_thick > 0.0, "water depth exceeds Airy crust compensation thickness");
  const double p_ocean = g * (rho_water * water_depth_m + rho_crust * crust_thick + rho_mantle * a);
  const double p_ref = g * rho_crust * normal_crust_m;
  return {-a, crust_thick, p_ocean, std::fabs(p_ocean - p_ref)};
}

// Exact Pratt-Hayford (1855) variable-density isostasy above compensation depth D:
//   rho_block * (D + h) == rho_0 * D  =>  rho_block = rho_0 * D / (D + h).
inline double pratt_crustal_density(double elevation_m, double comp_depth_m = 100000.0, double rho_0 = 2800.0) {
  detail::require(comp_depth_m > 0.0 && (comp_depth_m + elevation_m) > 0.0 && rho_0 > 0.0,
                  "invalid Pratt isostasy parameters");
  return rho_0 * comp_depth_m / (comp_depth_m + elevation_m);
}

}  // namespace geophysics::gravity
