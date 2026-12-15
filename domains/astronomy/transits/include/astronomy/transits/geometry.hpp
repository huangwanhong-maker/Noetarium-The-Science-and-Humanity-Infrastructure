// A planet crossing the disc of its star: the star, the orbit, and how long the crossing lasts.
//
// A planet of radius k R★ on an orbit of semi-major axis a = α R★ passes before its star when its path, seen
// from here, comes within (1 + k) stellar radii of the disc's centre. On a circular orbit of period P the
// distance of the centres on the sky, in stellar radii, is
//   z(φ) = √((α sin φ)² + (b cos φ)²),   φ = 2π (t − t₀)/P,   b = α cos i,
// in front of the star where cos φ > 0 (Winn 2010, Exoplanet transits and occultations, in Seager (ed.),
// Exoplanets, arXiv:1001.2010, eqs. 1–7). The time from first to last contact, and that between second and
// third, the planet's disc wholly within the star's, are (his eqs. 14 and 15 with e = 0)
//   T₁₄ = (P/π) asin( √((1 + k)² − b²) / (α sin i) ),   T₂₃ = (P/π) asin( √((1 − k)² − b²) / (α sin i) ).
//
// The star's mean density fixes α at each period, by Kepler's third law with the planet's mass neglected:
//   α³ = G M★ P² / (4π² R★³) = G ρ★ P² / (3π)
// (Seager and Mallén-Ornelas 2003, ApJ 585, 1038, eq. 9). So the star says how long a transit at a given period
// may last, and a transit that lasts otherwise says the star, or the event, is not what it was taken for.
//
// Orbits are circular. With an eccentricity e and an argument of periastron ω the durations are multiplied by
// about √(1 − e²)/(1 + e sin ω) (Winn's eq. 16), a factor between 0.58 and 1.73 for e ≤ 0.5.
//
// Periods and durations here are in days, as light curves are timed; lengths and GM are in SI.

#pragma once

#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace astronomy::transits {

// Nominal values (IAU 2015 Resolution B3): conversion constants, exact by definition.
inline constexpr double SUN_GM = 1.3271244e20;         // m³ s⁻²
inline constexpr double SUN_RADIUS = 6.957e8;          // m
inline constexpr double EARTH_RADIUS = 6.3781e6;       // m, equatorial
inline constexpr double JUPITER_RADIUS = 7.1492e7;     // m, equatorial
inline constexpr double G = 6.67430e-11;               // m³ kg⁻¹ s⁻² (CODATA 2018), only to state a density
inline constexpr double DAY = 86400.0;                 // s

struct Star {
  double gm = SUN_GM;            // m³ s⁻²
  double radius = SUN_RADIUS;    // m
  bool presumed = true;          // the Sun's values, for want of the star's own

  static Star from_solar(double mass, double radius_solar) { return checked({mass * SUN_GM, radius_solar * SUN_RADIUS, false}); }
  // From log g (cgs) and the radius, as catalogues of stars' atmospheres give them: GM = g R².
  static Star from_gravity(double logg, double radius_solar) {
    const double r = radius_solar * SUN_RADIUS;
    return checked({std::pow(10.0, logg - 2) * r * r, r, false});
  }
  double density() const { return gm / G * 3 / (4 * std::numbers::pi * radius * radius * radius); }     // kg m⁻³

 private:
  static Star checked(Star s) {
    if (!(s.gm > 0) || !(s.radius > 0) || !std::isfinite(s.gm) || !std::isfinite(s.radius)) throw std::invalid_argument("astronomy::transits::Star: a positive mass and radius");
    return s;
  }
};

// a/R★ of a circular orbit of so many days about the star.
inline double axis_ratio(const Star& s, double period_d) {
  if (!(period_d > 0)) throw std::invalid_argument("astronomy::transits::axis_ratio: a positive period");
  const double n = 2 * std::numbers::pi / (period_d * DAY);
  return std::cbrt(s.gm / (n * n)) / s.radius;
}

// The mean density (kg m⁻³) of a star whose planet of this period is at a/R★ = axis.
inline double density_from(double period_d, double axis) {
  const double P = period_d * DAY;
  return 3 * std::numbers::pi * axis * axis * axis / (G * P * P);
}

struct Transit {
  double period = 1;       // days
  double epoch = 0;        // the middle of a transit, days
  double ratio = 0.1;      // k = R_p/R★
  double impact = 0;       // b, stellar radii
  double axis = 10;        // α = a/R★
};

inline void require(const Transit& p) {
  if (!(p.period > 0) || !(p.ratio > 0) || !(p.ratio < 1) || !(p.impact >= 0) || !(p.axis > 1 + p.ratio) || !(p.impact < p.axis))
    throw std::invalid_argument("astronomy::transits: a transit needs period > 0, 0 < k < 1, a/R★ > 1 + k and 0 ≤ b < a/R★");
}

// The distance of the centres on the sky in stellar radii, and +∞ on the far half of the orbit.
inline double separation(const Transit& p, double t) {
  const double x = (t - p.epoch) / p.period, f = 2 * std::numbers::pi * (x - std::nearbyint(x));
  const double c = std::cos(f);
  if (!(c > 0)) return std::numeric_limits<double>::infinity();
  return std::hypot(p.axis * std::sin(f), p.impact * c);
}

namespace detail {
inline double chord_time(const Transit& p, double reach) {
  const double h = reach * reach - p.impact * p.impact;
  if (!(h > 0)) return 0;
  const double sini = std::sqrt(1 - (p.impact / p.axis) * (p.impact / p.axis));
  return p.period / std::numbers::pi * std::asin(std::min(1.0, std::sqrt(h) / (p.axis * sini)));
}
}  // namespace detail

// T₁₄ and T₂₃ in days; 0 where the discs do not touch, or the planet's is never wholly within.
inline double duration(const Transit& p) { require(p); return detail::chord_time(p, 1 + p.ratio); }
inline double flat_duration(const Transit& p) { require(p); return p.impact < 1 - p.ratio ? detail::chord_time(p, 1 - p.ratio) : 0; }

// The duration (days) of a point's passage across the middle of the star's disc: the longest a small planet's
// transit lasts on a circular orbit of this period, and the scale of every search. It grows as P^{1/3}.
inline double central_duration(const Star& s, double period_d) {
  const double a = axis_ratio(s, period_d);
  return period_d / std::numbers::pi * std::asin(std::min(1.0, 1 / a));
}

// The chance that an orbit of random orientation is seen to transit, (R★ + R_p)/a, whole or grazing (Winn 2010, eq. 9).
inline double transit_probability(double axis, double ratio = 0) { return std::min(1.0, (1 + ratio) / axis); }

}  // namespace astronomy::transits
