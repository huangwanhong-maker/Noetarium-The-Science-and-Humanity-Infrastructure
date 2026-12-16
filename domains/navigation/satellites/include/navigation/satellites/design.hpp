// The design of orbits about a planet, the Earth first (decision 0254 of the infrastructure).
//
// Sun-synchronous: the node turns with the mean Sun, 2π in a tropical year, so that the orbit meets each latitude at one local time. Repeating: N nodal periods equal D turns of the
// planet under the orbit's own turning node, N·P_Ω = D·2π/(ω − Ω̇). Both by J₂'s secular rates (physis, perturbations), so to some hundred metres in the semi-major axis: the field's other harmonics and drag move
// it, and a flown orbit is kept by manoeuvres.
//
// Walker's constellations (1984, J. Br. Interplanet. Soc. 37, 559), i: T/P/F: T satellites in P planes evenly spaced in node round the equator (delta) or half of it (star), the phase between neighbouring planes
// F·360°/T.
//
// What is seen: from a height h, places within the angle λ = acos(R cos ε/(R + h)) − ε of the point below see the satellite above the elevation ε (a sphere).
//
// Checks: tests/check_satellites.cpp.

#pragma once

#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <vector>

#include <calx/solvers/roots.hpp>
#include <physis/mechanics/perturbations.hpp>

namespace navigation::satellites {

struct Planet {
  double gm, radius, J2, J3;
  double rotation;   // rad/s, against the stars
  double sun_rate;   // the mean Sun's motion along the equator, rad/s
};
// EGM96's constant and zonal harmonics, tide-free; the Earth's rotation of the conventions.
inline constexpr Planet EARTH{3.986004415e14, 6378136.3, 1.08262668355e-3, -2.53265648533e-6, 7.292115e-5, 2 * std::numbers::pi / (365.2421897 * 86400)};

inline std::optional<double> sun_synchronous_inclination(double a, double e = 0, const Planet& p = EARTH) {
  return physis::mechanics::inclination_for_node_rate(a, e, p.sun_rate, p.gm, p.radius, p.J2);
}
// The node's right ascension for a mean local time (hours) of the ascending pass, given the mean Sun's.
inline double node_for_local_time(double hours, double mean_sun_right_ascension) { return physis::mechanics::wrap_2pi(mean_sun_right_ascension + (hours - 12) * std::numbers::pi / 12); }

struct RepeatingOrbit { double a = 0, i = 0, nodal_period = 0; };
// The orbit whose track closes after N revolutions in D nodal days; sun-synchronous if no inclination is given.
inline RepeatingOrbit repeating_orbit(int revolutions, int days, double e = 0, std::optional<double> inclination = std::nullopt, const Planet& p = EARTH) {
  const double guess = std::cbrt(p.gm * std::pow(days / (revolutions * p.rotation), 2));
  auto incline = [&](double a) {
    if (inclination) return *inclination;
    const auto i = sun_synchronous_inclination(a, e, p);
    if (!i) throw std::domain_error("navigation::satellites::repeating_orbit: no sun-synchronous orbit so high");
    return *i;
  };
  auto f = [&](double a) {
    const double i = incline(a);
    return revolutions * physis::mechanics::nodal_period(a, e, i, p.gm, p.radius, p.J2) * (p.rotation - physis::mechanics::j2_rates(a, e, i, p.gm, p.radius, p.J2).node) - 2 * std::numbers::pi * days;
  };
  RepeatingOrbit o;
  o.a = calx::solvers::brent(f, 0.97 * guess, 1.03 * guess, 1e-6).x;
  o.i = incline(o.a);
  o.nodal_period = physis::mechanics::nodal_period(o.a, e, o.i, p.gm, p.radius, p.J2);
  return o;
}
// The distance along the equator between neighbouring tracks once all are laid.
inline double track_spacing(int revolutions, const Planet& p = EARTH) { return 2 * std::numbers::pi * p.radius / revolutions; }

struct FrozenOrbit { double e = 0, argp = std::numbers::pi / 2; };
inline FrozenOrbit frozen_orbit(double a, double i, const Planet& p = EARTH) {
  const double e = physis::mechanics::frozen_eccentricity(a, i, p.radius, p.J2, p.J3);
  return e >= 0 ? FrozenOrbit{e, std::numbers::pi / 2} : FrozenOrbit{-e, -std::numbers::pi / 2};
}

enum class WalkerPattern { delta, star };
inline std::vector<physis::mechanics::Elements> walker(double a, double inclination, int satellites, int planes, int phasing, WalkerPattern pattern = WalkerPattern::delta, double node = 0) {
  if (planes < 1 || satellites % planes != 0 || phasing < 0 || phasing >= planes) throw std::invalid_argument("navigation::satellites::walker: T a multiple of P, 0 ≤ F < P");
  const int each = satellites / planes;
  std::vector<physis::mechanics::Elements> all;
  for (int j = 0; j < planes; j++)
    for (int k = 0; k < each; k++) {
      physis::mechanics::Elements o;
      o.p = a, o.i = inclination, o.kind = physis::mechanics::OrbitKind::circular_inclined;
      o.raan = physis::mechanics::wrap_2pi(node + (pattern == WalkerPattern::delta ? 2 : 1) * std::numbers::pi * j / planes);
      o.nu = physis::mechanics::wrap_2pi(2 * std::numbers::pi * (double(k) / each + double(phasing) * j / satellites));
      all.push_back(o);
    }
  return all;
}

inline double coverage_angle(double height, double elevation, double radius = EARTH.radius) { return std::acos(radius * std::cos(elevation) / (radius + height)) - elevation; }
inline double coverage_fraction(double height, double elevation, double radius = EARTH.radius) { return (1 - std::cos(coverage_angle(height, elevation, radius))) / 2; }  // of the sphere
inline double nadir_angle(double height, double elevation, double radius = EARTH.radius) { return std::asin(radius * std::cos(elevation) / (radius + height)); }
// The part of a revolution in shadow on a circular orbit, the Sun far away at the angle β from the orbit's plane.
inline double eclipse_fraction(double a, double beta, double radius = EARTH.radius) {
  const double c = std::sqrt(1 - radius * radius / (a * a)) / std::cos(beta);
  return c >= 1 ? 0 : std::acos(c) / std::numbers::pi;
}

}  // namespace navigation::satellites
