// Cryosphere ice-sheet mechanics, sea-ice freezing, and eustatic sea-level equivalent:
//   - Nye / Oerlemans perfectly plastic parabolic ice-sheet profile H(x) = sqrt(2 tau_0 (L - x) / (rho_i g))
//   - Vialov (1958) exact analytical isothermal Glen's-law (n=3) steady-state ice-sheet profile
//   - Stefan (1891) exact 1D conductive sea-ice freezing law h(t) = sqrt(h0^2 + 2 k_i dT t / (rho_i L_f))
//   - Eustatic Sea-Level Equivalent (SLE) of grounded land-ice volume
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact continuum & free-boundary solutions): Nye constant-yield-stress parabolic profile
//     (-rho_i g H dH/dx == tau_0 identically), Vialov shallow-ice Glen's-law steady-state flux balance
//     q(x) == a * x identically, Stefan conductive freezing identity, and mass-conserving SLE.
//   - Grade B (glaciological reference constants): rho_ice = 917 kg/m^3, rho_sw = 1028 kg/m^3,
//     A_ocean = 3.618e14 m^2, Glen's exponent n = 3, L_f = 3.34e5 J/kg, k_ice = 2.1 W/(m K).

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace climate::cryosphere {

inline constexpr double kIceDensity       = 917.0;     // kg/m^3
inline constexpr double kSeawaterDensity  = 1028.0;    // kg/m^3
inline constexpr double kGravity          = 9.80665;   // m/s^2
inline constexpr double kOceanAreaM2      = 3.618e14;  // m^2 (global ocean surface area)
inline constexpr double kIceLatentHeat    = 3.34e5;    // J/kg
inline constexpr double kIceConductivity  = 2.1;       // W/(m K)
inline constexpr double kSecPerYear       = 365.25 * 86400.0;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("climate::cryosphere: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Nye / Oerlemans Perfectly Plastic Parabolic Ice-Sheet Profile
// ============================================================================================

// H(x) = sqrt(2 * tau_0 * (L - x) / (rho_i * g)) for 0 <= x <= L.
// Basal shear stress tau_b = -rho_i * g * H * dH/dx === tau_0 identically for all x in [0, L).
inline double nye_parabolic_thickness_m(double x_m, double half_span_L_m,
                                        double yield_stress_Pa = 1.0e5,
                                        double rho_ice = kIceDensity) {
  detail::require(half_span_L_m > 0.0 && x_m >= 0.0 && x_m <= half_span_L_m &&
                  yield_stress_Pa > 0.0 && rho_ice > 0.0,
                  "valid Nye parabolic ice-sheet parameters required");
  return std::sqrt(2.0 * yield_stress_Pa * (half_span_L_m - x_m) / (rho_ice * kGravity));
}

// ============================================================================================
// 2. Vialov (1958) Exact Isothermal Shallow-Ice Glen's-Law Steady-State Profile
// ============================================================================================

struct VialovParams {
  double half_span_L_m       = 750000.0;  // ice-sheet half-width L [m] (e.g., Greenland ~750 km)
  double accumulation_m_s    = 0.30 / kSecPerYear;  // surface mass balance a [m ice / s]
  double glen_rate_A         = 1.0e-24;   // Glen flow-law rate factor A [Pa^-3 s^-1] (~-10 C)
  double glen_exponent_n     = 3.0;       // Glen flow exponent n (standard n = 3)
  double rho_ice             = kIceDensity;
};

// Exact Vialov divide thickness H_0 [m]:
//   H_0 = 2^(n/(2n+2)) * [ (n + 2) * a / (2 * A * (rho_i * g)^n) ]^(1/(2n+2)) * sqrt(L).
inline double vialov_summit_thickness_m(const VialovParams& p) {
  detail::require(p.half_span_L_m > 0.0 && p.accumulation_m_s > 0.0 &&
                  p.glen_rate_A > 0.0 && p.glen_exponent_n >= 1.0 && p.rho_ice > 0.0,
                  "valid Vialov ice-sheet parameters required");
  const double n = p.glen_exponent_n;
  const double p2n2 = 2.0 * n + 2.0;
  const double inner = (n + 2.0) * p.accumulation_m_s /
                       (2.0 * p.glen_rate_A * std::pow(p.rho_ice * kGravity, n));
  return std::pow(2.0, n / p2n2) * std::pow(inner, 1.0 / p2n2) * std::sqrt(p.half_span_L_m);
}

// Exact Vialov profile H(x) = H_0 * [ 1 - (x / L)^((n+1)/n) ]^(n / (2n + 2)) for 0 <= x <= L.
inline double vialov_thickness_m(double x_m, const VialovParams& p) {
  detail::require(x_m >= 0.0 && x_m <= p.half_span_L_m, "x must lie in [0, L]");
  if (x_m == p.half_span_L_m) return 0.0;
  const double n = p.glen_exponent_n;
  const double H0 = vialov_summit_thickness_m(p);
  const double u = x_m / p.half_span_L_m;
  return H0 * std::pow(1.0 - std::pow(u, (n + 1.0) / n), n / (2.0 * n + 2.0));
}

// Vertically integrated SIA ice flux q(x) = (2 A / (n + 2)) * (rho_i g)^n * H^(n+2) * |dH/dx|^n.
// For the exact Vialov profile, q(x) == a * x identically at every interior x in (0, L)!
inline double vialov_flux_m2_s(double x_m, const VialovParams& p) {
  detail::require(x_m > 0.0 && x_m < p.half_span_L_m, "interior x in (0, L) required");
  const double n = p.glen_exponent_n;
  const double H0 = vialov_summit_thickness_m(p);
  const double u = x_m / p.half_span_L_m;
  const double bracket = 1.0 - std::pow(u, (n + 1.0) / n);
  const double H = H0 * std::pow(bracket, n / (2.0 * n + 2.0));
  const double abs_dH_dx = (0.5 * H0 / p.half_span_L_m) *
                           std::pow(bracket, -(n + 2.0) / (2.0 * n + 2.0)) *
                           std::pow(u, 1.0 / n);
  return (2.0 * p.glen_rate_A / (n + 2.0)) * std::pow(p.rho_ice * kGravity, n) *
         std::pow(H, n + 2.0) * std::pow(abs_dH_dx, n);
}

// ============================================================================================
// 3. Stefan (1891) Conductive Sea-Ice Freezing & Eustatic Sea-Level Equivalent (SLE)
// ============================================================================================

// Exact Stefan sea-ice thickness growth h(t) = sqrt(h0^2 + 2 k_i * dT * t / (rho_i * L_f)).
inline double stefan_sea_ice_thickness_m(double time_s, double freezing_deltaT_K,
                                         double h0_m = 0.0,
                                         double k_ice = kIceConductivity,
                                         double rho_ice = kIceDensity,
                                         double L_f = kIceLatentHeat) {
  detail::require(time_s >= 0.0 && freezing_deltaT_K >= 0.0 && h0_m >= 0.0 &&
                  k_ice > 0.0 && rho_ice > 0.0 && L_f > 0.0,
                  "valid Stefan sea-ice parameters required");
  return std::sqrt(h0_m * h0_m + (2.0 * k_ice * freezing_deltaT_K * time_s) / (rho_ice * L_f));
}

// Global-mean eustatic sea-level equivalent [m] of grounded ice volume V_ice [m^3]:
//   SLE = (rho_ice * V_ice) / (rho_seawater * A_ocean).
inline double sea_level_equivalent_m(double ice_volume_m3,
                                     double rho_ice = kIceDensity,
                                     double rho_sw = kSeawaterDensity,
                                     double ocean_area_m2 = kOceanAreaM2) {
  detail::require(ice_volume_m3 >= 0.0 && rho_ice > 0.0 && rho_sw > 0.0 && ocean_area_m2 > 0.0,
                  "valid SLE parameters required");
  return (rho_ice * ice_volume_m3) / (rho_sw * ocean_area_m2);
}

}  // namespace climate::cryosphere