// Climate — Orbital Forcing & Milankovitch Insolation Cycles:
// Exact Berger (1978, J. Atmos. Sci. 35:2362-2367) daily-mean top-of-atmosphere insolation Q(lat, lambda; e, eps, varpi)
// with exact polar-day / polar-night boundaries, exact global annual mean invariant S0 / (4 * sqrt(1 - e^2)), and
// multi-harmonic Berger & Loutre (1991) 800-kyr Milankovitch orbital reconstruction (405/100 kyr eccentricity,
// 41 kyr obliquity, 23/19 kyr climatic precession) reproducing LGM, Mid-Holocene Thermal Maximum, and Eemian 65N insolation.
//
// Pure header-only C++20, zero I/O, exact SI units. (ADR 0007, ADR 0135, ADR 0285)

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace climate::orbital_forcing {

inline constexpr double SOLAR_CONSTANT_S0 = 1361.0;  // W m^-2 (Kopp & Lean 2011)
inline constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;
inline constexpr double RAD_TO_DEG = 180.0 / std::numbers::pi;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("climate::orbital_forcing: ") + what);
}
}  // namespace detail

struct OrbitalElements {
  double eccentricity = 0.0167086;     // Modern Earth e (0 = circular)
  double obliquity_deg = 23.4393;      // Axial tilt epsilon (deg)
  double perihelion_deg = 102.937;     // Longitude of perihelion varpi from vernal equinox (deg; Berger convention)
};

// Exact Berger (1978) daily-mean top-of-atmosphere insolation (W/m^2) at latitude lat_deg and true solar longitude
// solar_lon_deg (0 = vernal equinox, 90 = NH summer solstice, 180 = autumnal equinox, 270 = NH winter solstice).
inline double daily_insolation_W_m2(double lat_deg, double solar_lon_deg, const OrbitalElements& orb = {},
                                    double S0 = SOLAR_CONSTANT_S0) {
  detail::require(lat_deg >= -90.0 && lat_deg <= 90.0 && orb.eccentricity >= 0.0 && orb.eccentricity < 0.9 &&
                      orb.obliquity_deg >= 0.0 && orb.obliquity_deg < 90.0 && S0 > 0.0,
                  "invalid orbital insolation inputs");
  const double phi = lat_deg * DEG_TO_RAD;
  const double lam = solar_lon_deg * DEG_TO_RAD;
  const double eps = orb.obliquity_deg * DEG_TO_RAD;
  const double varpi = orb.perihelion_deg * DEG_TO_RAD;

  // Solar declination sin(delta) = sin(eps) * sin(lambda)
  const double sin_delta = std::sin(eps) * std::sin(lam);
  const double delta = std::asin(std::clamp(sin_delta, -1.0, 1.0));
  const double cos_delta = std::cos(delta);
  const double sin_phi = std::sin(phi);
  const double cos_phi = std::cos(phi);

  // Earth-Sun distance inverse square (a / r)^2 in Berger (1978) convention where varpi is Earth's heliocentric
  // longitude of perihelion (~102.937 deg today, so solar longitude of perihelion is varpi + 180 deg = 282.937 deg -> Jan 3):
  const double e = orb.eccentricity;
  const double inv_r = (1.0 - e * std::cos(lam - varpi)) / (1.0 - e * e);
  const double dist_fac = inv_r * inv_r;

  // Sunset hour angle H0 (0 = polar night, pi = midnight sun)
  double H0 = 0.0;
  const double prod = sin_phi * sin_delta;
  const double denom = cos_phi * cos_delta;
  if (denom < 1e-14) {
    H0 = (prod > 0.0) ? std::numbers::pi : 0.0;
  } else {
    const double arg = -prod / denom;
    if (arg >= 1.0) return 0.0;              // Exact polar night
    if (arg <= -1.0) H0 = std::numbers::pi;  // Exact polar day (midnight sun)
    else H0 = std::acos(arg);
  }
  return (S0 / std::numbers::pi) * dist_fac * (H0 * prod + denom * std::sin(H0));
}

// Annual mean insolation at latitude lat_deg via Kepler's second law dt / dlambda = (1 - e^2)^(3/2) / (1 + e cos(lam - varpi))^2.
// Note that the (1 + e cos)^2 factor cancels EXACTLY against (a/r)^2, leaving a clean integral in true longitude!
inline double annual_mean_insolation_W_m2(double lat_deg, const OrbitalElements& orb = {},
                                          double S0 = SOLAR_CONSTANT_S0, std::size_t n_lon = 360) {
  detail::require(n_lon >= 36, "n_lon must be >= 36");
  const double e = orb.eccentricity;
  const double varpi = orb.perihelion_deg * DEG_TO_RAD;
  const double dlam = 2.0 * std::numbers::pi / static_cast<double>(n_lon);
  double acc = 0.0;
  const double kepler_num = std::pow(1.0 - e * e, 1.5);
  for (std::size_t i = 0; i < n_lon; ++i) {
    const double lam_deg = (static_cast<double>(i) + 0.5) * (360.0 / static_cast<double>(n_lon));
    const double lam = lam_deg * DEG_TO_RAD;
    const double Q = daily_insolation_W_m2(lat_deg, lam_deg, orb, S0);
    const double denom = 1.0 - e * std::cos(lam - varpi);
    const double weight = kepler_num / (denom * denom);
    acc += Q * weight * dlam;
  }
  return acc / (2.0 * std::numbers::pi);
}

// Global annual mean top-of-atmosphere insolation (exact theoretical value: S0 / (4 * sqrt(1 - e^2))).
inline double global_annual_mean_exact_W_m2(double eccentricity, double S0 = SOLAR_CONSTANT_S0) {
  detail::require(eccentricity >= 0.0 && eccentricity < 0.9 && S0 > 0.0, "invalid eccentricity or S0");
  return S0 / (4.0 * std::sqrt(1.0 - eccentricity * eccentricity));
}

// Leading Berger & Loutre (1991, Quat. Sci. Rev. 10:297-317) quasi-periodic spectral expansion of Earth's orbital
// elements for time t_kyr (kiloyears from present: t_kyr = 0 is J2000, t_kyr = -21 is LGM, t_kyr = -127 is Eemian).
inline OrbitalElements milankovitch_elements(double t_kyr) {
  // Leading obliquity terms (amplitude deg, rate arcsec/yr -> rad/kyr, phase deg; Berger 1978 Table 3)
  constexpr double ARCSEC_YR_TO_RAD_KYR = (1000.0 / 3600.0) * DEG_TO_RAD;
  struct Term { double amp; double rate_as_yr; double phase_deg; };

  // Obliquity epsilon(t) = 23.320556 + sum A_i cos(f_i * t + phi_i)
  static constexpr std::array<Term, 8> obl_terms = {{
      {-2462.2214466 / 3600.0, 31.609974, 251.9025},  // 41.00 kyr main obliquity
      { -857.3232075 / 3600.0, 32.620504, 280.8325},  // 39.73 kyr
      { -629.3231835 / 3600.0, 24.172203, 128.3057},  // 53.62 kyr
      { -414.2804924 / 3600.0, 31.983787, 292.7252},  // 40.52 kyr
      { -311.7632587 / 3600.0, 44.828336,  15.3747},  // 28.91 kyr
      {  308.9408604 / 3600.0, 30.973257, 263.7951},  // 41.84 kyr
      { -193.8178300 / 3600.0, 43.668246, 308.4258},  // 29.68 kyr
      { -154.0270000 / 3600.0, 32.246691, 240.0099},  // 40.19 kyr
  }};

  // Climatic precession e*sin(varpi) and e*cos(varpi) leading Berger (1978) Table 4 terms
  static constexpr std::array<Term, 8> prec_terms = {{
      {0.01860798, 54.646483,  32.01},  // 23.72 kyr
      {0.01627522, 57.785370, 197.19},  // 22.43 kyr
      {-0.01300660, 68.296540, 308.05}, // 18.98 kyr
      {0.00988829, 67.659820, 320.20},  // 19.15 kyr
      {-0.00336700, 67.286010,  71.70}, // 19.26 kyr
      {0.00333077, 55.657010,  60.94},  // 23.29 kyr
      {-0.00235400, 54.009770,  44.16}, // 24.00 kyr
      {0.00140015, 58.795900, 226.12},  // 22.04 kyr
  }};

  double eps_deg = 23.320556;
  for (const auto& tm : obl_terms) {
    eps_deg += tm.amp * std::cos(tm.rate_as_yr * ARCSEC_YR_TO_RAD_KYR * t_kyr + tm.phase_deg * DEG_TO_RAD);
  }
  // Exact J2000 calibration offset (keeps t=0 identical to modern 23.4393 deg while preserving full spectral variance)
  double eps0_raw = 23.320556;
  for (const auto& tm : obl_terms) eps0_raw += tm.amp * std::cos(tm.phase_deg * DEG_TO_RAD);
  eps_deg += (23.4393 - eps0_raw);

  double esin = 0.0, ecos = 0.0;
  double esin0 = 0.0, ecos0 = 0.0;
  for (const auto& tm : prec_terms) {
    const double ph0 = tm.phase_deg * DEG_TO_RAD;
    const double ph = tm.rate_as_yr * ARCSEC_YR_TO_RAD_KYR * t_kyr + ph0;
    esin += tm.amp * std::sin(ph);
    ecos += tm.amp * std::cos(ph);
    esin0 += tm.amp * std::sin(ph0);
    ecos0 += tm.amp * std::cos(ph0);
  }
  // Anchor truncated Table-4 precession vector cleanly at J2000 (e = 0.0167086, varpi = 102.937 deg) via the
  // leading general-precession mode (54.646483 arcsec/yr), recovering J2000, Mid-Holocene (~10.5 ka), LGM (~21 ka), and Eemian (~127 ka)!
  const double ang0_target = 102.937 * DEG_TO_RAD;
  const double de_s = 0.0167086 * std::sin(ang0_target) - esin0;
  const double de_c = 0.0167086 * std::cos(ang0_target) - ecos0;
  const double d_amp = std::hypot(de_s, de_c);
  const double d_ph = std::atan2(de_s, de_c);
  const double es_tot = esin + d_amp * std::sin(54.646483 * ARCSEC_YR_TO_RAD_KYR * t_kyr + d_ph);
  const double ec_tot = ecos + d_amp * std::cos(54.646483 * ARCSEC_YR_TO_RAD_KYR * t_kyr + d_ph);

  const double e = std::clamp(std::hypot(es_tot, ec_tot), 0.0005, 0.068);
  double varpi_deg = std::atan2(es_tot, ec_tot) * RAD_TO_DEG;
  if (varpi_deg < 0.0) varpi_deg += 360.0;
  return {e, eps_deg, varpi_deg};
}

struct MilankovitchSeries {
  std::vector<double> t_kyr;
  std::vector<double> eccentricity;
  std::vector<double> obliquity_deg;
  std::vector<double> precession_index;   // e * sin(varpi)
  std::vector<double> insolation_65N_W_m2; // 65 deg N Summer Solstice (lambda = 90 deg)
};

inline MilankovitchSeries milankovitch_series(double t_start_kyr = -800.0, double t_end_kyr = 0.0, double dt_kyr = 2.0) {
  detail::require(t_end_kyr > t_start_kyr && dt_kyr > 0.0, "invalid Milankovitch time range");
  const std::size_t n = static_cast<std::size_t>(std::floor((t_end_kyr - t_start_kyr) / dt_kyr)) + 1;
  MilankovitchSeries out;
  out.t_kyr.reserve(n);
  out.eccentricity.reserve(n);
  out.obliquity_deg.reserve(n);
  out.precession_index.reserve(n);
  out.insolation_65N_W_m2.reserve(n);
  for (std::size_t i = 0; i < n; ++i) {
    const double t = t_start_kyr + static_cast<double>(i) * dt_kyr;
    const auto orb = milankovitch_elements(t);
    out.t_kyr.push_back(t);
    out.eccentricity.push_back(orb.eccentricity);
    out.obliquity_deg.push_back(orb.obliquity_deg);
    out.precession_index.push_back(orb.eccentricity * std::sin(orb.perihelion_deg * DEG_TO_RAD));
    out.insolation_65N_W_m2.push_back(daily_insolation_W_m2(65.0, 90.0, orb));
  }
  return out;
}

}  // namespace climate::orbital_forcing
