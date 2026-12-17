// Critical arguments of prograde mean-motion and secular resonances, and their behaviour over a finite interval.
// Angles are radians. A near-rational ratio of periods alone says nothing about libration.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <numbers>
#include <span>
#include <stdexcept>

#include <physis/mechanics/two_body.hpp>

namespace astronomy::celestial_dynamics {

struct Harmonic {
  physis::mechanics::Elements orbit;
  int longitude, periapsis = 0, node = 0;  // multipliers of λ, ϖ, Ω
};

// D'Alembert's rules: the angle is unchanged by rotating the reference direction, and the total
// nodal multiplier is even. A periapsis or node used explicitly must have been defined.
inline double critical_angle(std::initializer_list<Harmonic> terms) {
  using physis::mechanics::OrbitKind;
  long long sum = 0, nodes = 0;
  bool nonzero = false;
  double angle = 0;
  for (const auto& [o, l, p, n] : terms) {
    if (!(o.e >= 0 && o.e < 1 && o.i >= 0 && o.i < std::numbers::pi / 2))
      throw std::invalid_argument("critical_angle requires prograde elliptic orbits");
    const bool circular = o.kind == OrbitKind::circular_equatorial || o.kind == OrbitKind::circular_inclined;
    const bool equatorial = o.kind == OrbitKind::circular_equatorial || o.kind == OrbitKind::elliptical_equatorial;
    if ((p && (circular || !o.e)) || (n && (equatorial || !o.i))) throw std::invalid_argument("undefined periapsis or node in critical angle");
    // In physis's singular element conventions, ν already absorbs the undefined angles.
    const double node = equatorial ? 0 : o.raan, peri = node + (circular ? 0 : o.argp);
    const double E = physis::mechanics::eccentric_from_true(o.nu, o.e);
    const double mean = circular ? o.nu : E - o.e * std::sin(E);
    angle += l * (mean + peri) + p * peri + n * node;
    sum += static_cast<long long>(l) + p + n;
    nodes += n;
    nonzero |= l || p || n;
  }
  if (!nonzero || sum || nodes % 2 || !std::isfinite(angle))
    throw std::invalid_argument("invalid critical angle or harmonic coefficients");
  return std::remainder(angle, 2 * std::numbers::pi);
}

enum class AngleMotion { unresolved, undersampled, stationary, circulating, librating };

struct AngleSummary {
  AngleMotion motion = AngleMotion::unresolved;
  double centre = 0, half_range = 0;  // midpoint (wrapped) and half-span of the unwrapped extrema
  double net_turns = 0, max_step = 0;
  std::size_t traversals = 0;          // alternating passages between the outer quarters of the range
};

// Samples must resolve the angle itself. A complete turn missed between two samples cannot be detected.
// Require repeated excursions to both sides of the midpoint so a short slow drift stays unresolved.
inline AngleSummary analyse_angle(std::span<const double> samples, double stationary_tolerance = 1e-10) {
  constexpr double pi = std::numbers::pi;
  if (samples.size() < 2 || !(stationary_tolerance >= 0 && std::isfinite(stationary_tolerance)))
    throw std::invalid_argument("analyse_angle requires two or more samples and a finite nonnegative tolerance");
  AngleSummary result;
  const double first = std::remainder(samples.front(), 2 * pi);
  auto visit = [&](auto observe) {
    double x = first, previous = first;
    for (double y : samples) {
      if (!std::isfinite(y)) throw std::invalid_argument("nonfinite resonant angle");
      const double current = std::remainder(y, 2 * pi), step = std::remainder(current - previous, 2 * pi);
      x += step;
      observe(x, step);
      previous = current;
    }
    return x;
  };
  double lo = first, hi = first;
  const double last = visit([&](double x, double step) {
    lo = std::min(lo, x);
    hi = std::max(hi, x);
    result.max_step = std::max(result.max_step, std::abs(step));
  });
  const double mid = (lo + hi) / 2;
  result.centre = std::remainder(mid, 2 * pi);
  result.half_range = (hi - lo) / 2;
  result.net_turns = (last - first) / (2 * pi);
  int side = 0;
  visit([&](double x, double) {
    const int next = x > mid + result.half_range / 2 ? 1 : x < mid - result.half_range / 2 ? -1 : 0;
    if (next && side == -next) ++result.traversals;
    if (next) side = next;
  });
  if (result.max_step >= pi / 2) result.motion = AngleMotion::undersampled;
  else if (hi - lo <= stationary_tolerance) result.motion = AngleMotion::stationary;
  else if (std::abs(result.net_turns) >= 2 && result.traversals == 1) result.motion = AngleMotion::circulating;
  else if (result.half_range < pi && result.traversals >= 3) result.motion = AngleMotion::librating;
  return result;
}

}  // namespace astronomy::celestial_dynamics
