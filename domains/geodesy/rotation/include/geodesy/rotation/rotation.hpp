// Earth rotation dynamics: Euler free precession, elastic Chandler wobble lengthening,
// exact angular-momentum Length-of-Day (LOD) coupling, and lunisolar axial precession.
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact rigid-body & rotational-mechanics identities): Euler free-nutation period
//     T_Euler = A / (C - A) sidereal days, elastic Chandler lengthening T_C = T_Euler / (1 - k2/ks)
//     strictly exceeding T_Euler for 0 < k2 < ks, exact axial angular-momentum conservation
//     Delta LOD / LOD_0 = Delta C / C + Delta H_atm / (C * Omega_0), and lunisolar precession rate.
//   - Grade B (IERS / geophysical Earth reference parameters): dynamical ellipticity
//     H = (C - A) / C = 1 / 305.45, Love number k2 ~ 0.30, secular Love number ks ~ 0.942.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace geodesy::rotation {

inline constexpr double kPi                = 3.14159265358979323846;
inline constexpr double kG                 = 6.67430e-11;          // m^3 kg^-1 s^-2
inline constexpr double kEarthOmegaRadS    = 7.2921150e-5;         // rad/s (IERS)
inline constexpr double kSiderealDayS      = 86164.0905;           // s
inline constexpr double kSolarDayS         = 86400.0;              // s
inline constexpr double kEarthPolarC       = 8.0365e37;            // kg m^2 (polar moment of inertia C)
inline constexpr double kDynEllipticityH   = 1.0 / 305.45;         // (C - A) / C
inline constexpr double kEarthLoveK2       = 0.301;                // tidal Love number k2 (mantle + ocean)
inline constexpr double kEarthSecularKs    = 0.942;                // secular fluid Love number k_s

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("geodesy::rotation: ") + what);
}
}  // namespace detail

// Exact rigid-Earth Euler free-precession period in sidereal days: T_Euler = A / (C - A) = (1 - H) / H.
inline double euler_period_sidereal_days(double polar_C, double equatorial_A) {
  detail::require(equatorial_A > 0.0 && polar_C > equatorial_A, "oblate body requires C > A > 0");
  return equatorial_A / (polar_C - equatorial_A);
}

inline double euler_period_from_H_days(double H = kDynEllipticityH) {
  detail::require(H > 0.0 && H < 1.0, "dynamical ellipticity H must lie in (0, 1)");
  return (1.0 - H) / H;
}

// Elastic mantle + ocean Chandler wobble period [sidereal days]:
//   T_Chandler = T_Euler / (1 - k2 / ks)  (> T_Euler strictly for 0 < k2 < ks).
inline double chandler_wobble_period_days(double H = kDynEllipticityH,
                                          double love_k2 = kEarthLoveK2,
                                          double secular_ks = kEarthSecularKs) {
  detail::require(love_k2 >= 0.0 && secular_ks > love_k2, "requires 0 <= k2 < k_s");
  return euler_period_from_H_days(H) / (1.0 - love_k2 / secular_ks);
}

// ============================================================================================
// Exact Axial Angular Momentum Conservation & Length-of-Day (LOD) Perturbations
// ============================================================================================

struct LodChangeResult {
  double fractional_delta_lod = 0.0;  // Delta LOD / LOD_0 = Delta C / C + Delta H_ext / (C * Omega_0)
  double delta_lod_ms         = 0.0;  // change in Length of Day [milliseconds]
  double new_omega_rad_s      = 0.0;  // exact updated spin rate from L_total = C*Omega + H = const
};

// Computes exact LOD change from a change in solid-Earth polar moment of inertia delta_C [kg m^2]
// (e.g., ice-sheet melting / post-glacial rebound) and a change in atmospheric/oceanic axial angular
// momentum delta_H_fluid [kg m^2 s^-1]. Total L = C * Omega + H_fluid is conserved identically.
inline LodChangeResult angular_momentum_lod_change(double delta_C_kg_m2,
                                                   double delta_H_fluid_kg_m2_s,
                                                   double C0_kg_m2 = kEarthPolarC,
                                                   double omega0_rad_s = kEarthOmegaRadS) {
  detail::require(C0_kg_m2 > 0.0 && omega0_rad_s > 0.0 && (C0_kg_m2 + delta_C_kg_m2) > 0.0,
                  "positive moments of inertia and spin rate required");
  // Exact conservation: (C0 + dC) * Omega1 + dH = C0 * Omega0
  const double omega1 = (C0_kg_m2 * omega0_rad_s - delta_H_fluid_kg_m2_s) / (C0_kg_m2 + delta_C_kg_m2);
  detail::require(omega1 > 0.0, "perturbed angular velocity must remain positive");
  const double frac_exact = (omega0_rad_s / omega1) - 1.0;
  return {frac_exact, frac_exact * kSolarDayS * 1000.0, omega1};
}

// ============================================================================================
// Lunisolar Axial Precession Rate (General Precession in Longitude)
// ============================================================================================

struct PrecessionSummary {
  double solar_arcsec_yr     = 0.0;
  double lunar_arcsec_yr     = 0.0;
  double total_arcsec_yr     = 0.0;
  double precession_period_yr = 0.0;
};

// First-order torque-averaged lunisolar precession rate [rad/s]:
//   psi_dot = (3/2) * (G M_body / (Omega * a^3 * (1 - e^2)^(3/2))) * H * cos(obliquity).
inline double body_precession_rate_rad_s(double body_GM_m3_s2, double semi_major_axis_m,
                                         double eccentricity, double obliquity_rad,
                                         double H = kDynEllipticityH,
                                         double omega_rad_s = kEarthOmegaRadS) {
  detail::require(body_GM_m3_s2 > 0.0 && semi_major_axis_m > 0.0 &&
                  eccentricity >= 0.0 && eccentricity < 1.0 && H > 0.0 && omega_rad_s > 0.0,
                  "valid orbital and rotational parameters required");
  const double fac = std::pow(1.0 - eccentricity * eccentricity, 1.5);
  return 1.5 * (body_GM_m3_s2 / (omega_rad_s * std::pow(semi_major_axis_m, 3) * fac)) *
         H * std::cos(obliquity_rad);
}

inline PrecessionSummary earth_lunisolar_precession(double obliquity_deg = 23.4392911) {
  const double eps = obliquity_deg * kPi / 180.0;
  const double sec_per_yr = 365.25 * 86400.0;
  const double rad_to_arcsec = (180.0 / kPi) * 3600.0;
  // IAU 2015 Sun & Moon GM and mean orbital semi-major axes / eccentricities
  const double psi_sun = body_precession_rate_rad_s(1.3271244e20, 1.495978707e11, 0.0167086, eps);
  // Lunar orbital inclination (~5.145 deg) reduces effective ecliptic torque by (1 - 1.5 sin^2 i)
  const double inc_lun = 5.145 * kPi / 180.0;
  const double inc_corr = 1.0 - 1.5 * std::sin(inc_lun) * std::sin(inc_lun);
  const double psi_moon = body_precession_rate_rad_s(4.902800066e12, 3.84400e8, 0.0549, eps) * inc_corr;
  const double sun_as = psi_sun * sec_per_yr * rad_to_arcsec;
  const double moon_as = psi_moon * sec_per_yr * rad_to_arcsec;
  const double tot_as = sun_as + moon_as;
  return {sun_as, moon_as, tot_as, (360.0 * 3600.0) / tot_as};
}

}  // namespace geodesy::rotation
