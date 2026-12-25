// Versioned IAU 2012/2015 nominal astronomical constants and WGS84 / GRS80 reference ellipsoids.
// Pure header-only C++20; zero I/O.
//
// Standards implemented verbatim:
//   - IAU 2012 Resolution B2: astronomical unit AU = 149,597,870,700 m (exact)
//   - IAU 2015 Resolution B3: nominal solar, terrestrial, and Jovian conversion constants (exact)
//   - NGA WGS 84 (G1762/G2139): a = 6,378,137.0 m, 1/f = 298.257223563
//   - IUGG GRS 80:              a = 6,378,137.0 m, 1/f = 298.257222101
//
// Epistemic provenance:
//   - Grade A (exact defining standards & closed-form ellipsoid differential geometry): defining
//     IAU/WGS84/GRS80 constants, semi-minor axis b = a(1 - f), exact eccentricity identities
//     a^2(1 - e^2) = b^2 and e'^2 b^2 = e^2 a^2, principal radii of curvature M(phi), N(phi),
//     and exact closed-form oblate spheroid surface area.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace metrology::astronomical_constants {

inline constexpr double kPi = 3.14159265358979323846;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("metrology::astronomical_constants: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. IAU 2012 B2 & IAU 2015 B3 Exact Defining Nominal Astronomical Constants (SI)
// ============================================================================================

struct IAUNominalConstants {
  static constexpr double speed_of_light_m_s          = 299792458.0;        // SI exact
  static constexpr double astronomical_unit_m         = 149597870700.0;     // IAU 2012 Res. B2 exact
  static constexpr double julian_day_s                = 86400.0;            // exact
  static constexpr double julian_year_s               = 365.25 * 86400.0;   // 31,557,600 s exact
  static constexpr double light_year_m                = speed_of_light_m_s * julian_year_s;
  static constexpr double parsec_m                    = (648000.0 / kPi) * astronomical_unit_m;

  // IAU 2015 Resolution B3 nominal solar, Earth, and Jupiter conversion constants (exact)
  static constexpr double nominal_solar_radius_m      = 6.957e8;
  static constexpr double nominal_solar_irradiance    = 1361.0;             // W m^-2 at 1 AU
  static constexpr double nominal_solar_luminosity_W  = 3.828e26;
  static constexpr double nominal_solar_Teff_K        = 5772.0;
  static constexpr double nominal_solar_GM_m3_s2      = 1.3271244e20;
  static constexpr double nominal_earth_eq_radius_m   = 6.3781e6;
  static constexpr double nominal_earth_pol_radius_m  = 6.3568e6;
  static constexpr double nominal_earth_GM_m3_s2      = 3.986004e14;
  static constexpr double nominal_jupiter_eq_radius_m = 7.1492e7;
  static constexpr double nominal_jupiter_GM_m3_s2    = 1.26686534e17;
};

// ============================================================================================
// 2. Reference Geodetic Ellipsoids (WGS 84, GRS 80) & Differential Geometry
// ============================================================================================

struct ReferenceEllipsoid {
  const char* name          = "WGS84";
  double      a_m           = 6378137.0;        // semi-major axis a [m]
  double      inv_flattening = 298.257223563;   // reciprocal flattening 1/f
  double      GM_m3_s2      = 3.986004418e14;   // geocentric gravitational constant
  double      omega_rad_s   = 7.292115e-5;      // angular rotation rate [rad/s]

  constexpr double flattening() const { return 1.0 / inv_flattening; }
  constexpr double semi_minor_m() const { return a_m * (1.0 - flattening()); }
  constexpr double eccentricity_sq() const {
    const double f = flattening();
    return f * (2.0 - f);
  }
  constexpr double second_eccentricity_sq() const {
    const double e2 = eccentricity_sq();
    return e2 / (1.0 - e2);
  }
};

inline constexpr ReferenceEllipsoid kWGS84{"WGS84", 6378137.0, 298.257223563, 3.986004418e14, 7.2921150e-5};
inline constexpr ReferenceEllipsoid kGRS80{"GRS80", 6378137.0, 298.257222101, 3.986005000e14, 7.2921150e-5};

struct EllipsoidCurvature {
  double prime_vertical_N_m = 0.0;  // N(phi) = a / sqrt(1 - e^2 sin^2 phi)
  double meridional_M_m     = 0.0;  // M(phi) = a (1 - e^2) / (1 - e^2 sin^2 phi)^(3/2)
  double gauss_mean_R_m     = 0.0;  // R_G(phi) = sqrt(M * N)
};

inline EllipsoidCurvature principal_curvatures(double lat_rad, const ReferenceEllipsoid& ell = kWGS84) {
  detail::require(std::fabs(lat_rad) <= 0.5 * kPi + 1e-12, "latitude must lie in [-pi/2, pi/2]");
  const double e2 = ell.eccentricity_sq();
  const double s = std::sin(lat_rad);
  const double w2 = 1.0 - e2 * s * s;
  const double w = std::sqrt(w2);
  const double N = ell.a_m / w;
  const double M = ell.a_m * (1.0 - e2) / (w2 * w);
  return {N, M, std::sqrt(M * N)};
}

// Exact closed-form oblate spheroid surface area:
//   S = 2 pi a^2 + pi (b^2 / e) ln((1 + e) / (1 - e))   (reduces to 4 pi a^2 as e -> 0).
inline double ellipsoid_surface_area_m2(const ReferenceEllipsoid& ell = kWGS84) {
  const double a = ell.a_m;
  const double b = ell.semi_minor_m();
  const double e2 = ell.eccentricity_sq();
  if (e2 < 1e-16) return 4.0 * kPi * a * a;
  const double e = std::sqrt(e2);
  return 2.0 * kPi * a * a + kPi * (b * b / e) * std::log((1.0 + e) / (1.0 - e));
}

// Exact authalic sphere radius R_A = sqrt(S / (4 pi)) and mean volume radius (a^2 b)^(1/3).
inline double authalic_radius_m(const ReferenceEllipsoid& ell = kWGS84) {
  return std::sqrt(ellipsoid_surface_area_m2(ell) / (4.0 * kPi));
}

inline double equal_volume_radius_m(const ReferenceEllipsoid& ell = kWGS84) {
  return std::cbrt(ell.a_m * ell.a_m * ell.semi_minor_m());
}

}  // namespace metrology::astronomical_constants
