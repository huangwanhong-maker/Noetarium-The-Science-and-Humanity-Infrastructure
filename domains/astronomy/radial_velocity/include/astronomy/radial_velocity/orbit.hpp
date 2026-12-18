// Doppler orbit conventions. Midpoints, epochs, periods and exposure
// durations in days. Angles in radians, receding velocities in m/s.
#pragma once

#include <physis/mechanics/two_body.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace astronomy::radial_velocity {

using Vector = std::vector<double>;
using Index = std::size_t;
inline constexpr double tau = 2 * std::numbers::pi;
inline constexpr double day = 86400;

struct Shape {
  double period, eccentricity, mean; // mean anomaly at the reference epoch
};

struct Orbit {
  Shape shape;
  double amplitude, omega; // K, argument of periastron in the velocity convention
};

struct Basis {
  double cosine, sine; // cos(nu)+e and sin(nu), exposure-averaged
};

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(what);
}
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("radial velocity: numerical range exceeded");
  return x;
}

inline void validate(Shape p) {
  require(p.period > 0 && std::isfinite(p.period) && p.eccentricity >= 0 && p.eccentricity <= .9999 &&
              std::isfinite(p.mean),
          "radial velocity: invalid period, eccentricity or mean anomaly");
}

inline double sinc(double x) {
  if (std::abs(x) < 1.e-4) return 1 - x * x * (1 - x * x / 20) / 6;
  return std::sin(x) / x;
}
} // namespace detail

inline Basis basis(Shape p, double elapsed, double exposure = 0) {
  detail::validate(p);
  auto width = exposure / p.period;
  detail::require(exposure >= 0 && width < 1.e12 && std::abs(elapsed / p.period) < 1.e12,
                  "radial velocity: invalid or unresolved time or exposure");
  const double e = p.eccentricity;
  double mean = std::remainder(p.mean, tau) + tau * (std::remainder(elapsed, p.period) / p.period);
  // Full revolutions integrate to zero. Center the remainder correctly
  // when an odd number of cycles has been removed from one end.
  double turns;
  auto fraction = std::modf(width, &turns);
  if (width > 0 && fraction == 0) return {0, 0};
  if (std::fmod(turns, 2.) != 0) mean += std::numbers::pi;
  mean = std::remainder(mean, tau);
  auto beta = std::sqrt((1 - e) * (1 + e));
  if (e == 0) {
    auto w = detail::sinc(std::numbers::pi * fraction) * (width == 0 ? 1 : fraction / width);
    return {w * std::cos(mean), w * std::sin(mean)};
  }

  // Analytical antiderivatives in E. Delta M = Delta E *
  // (1 - e cos(E_mid) sinc(Delta E/2)) avoids division by tiny durations.
  auto angle = [&](double m) { return physis::mechanics::eccentric_anomaly(m, e); };
  double middle, weight;
  if (width == 0) {
    middle = angle(mean);
    weight = 1;
  } else {
    auto h = std::numbers::pi * fraction;
    auto left = angle(mean - h), right = angle(mean + h);
    middle = std::midpoint(left, right);
    weight = detail::sinc((right - left) / 2);
  }
  auto c = std::cos(middle);
  auto scale = beta * weight / (1 - e * weight * c) * (width == 0 ? 1 : fraction / width);
  return {detail::finite(beta * c * scale), detail::finite(std::sin(middle) * scale)};
}

inline double velocity(Orbit p, double elapsed, double exposure = 0) {
  detail::require(std::isfinite(p.omega) && p.amplitude >= 0 && std::isfinite(p.amplitude),
                  "radial velocity: invalid amplitude or periastron");
  auto b = basis(p.shape, elapsed, exposure);
  return detail::finite(p.amplitude * (b.cosine * std::cos(p.omega) - b.sine * std::sin(p.omega)));
}

// Binary mass function, retaining the companion contribution to GM.
// At sin_i=1 the ratio is its edge-on minimum.
struct Mass {
  double function_gm, ratio, companion_gm, relative_axis_m, projected_star_axis_m;
};

inline Mass mass(Orbit p, double stellar_gm, double sin_i = 1) {
  detail::validate(p.shape);
  detail::require(std::isfinite(p.amplitude) && p.amplitude >= 0 && stellar_gm > 0 && std::isfinite(stellar_gm) &&
                      sin_i > 0 && sin_i <= 1,
                  "radial velocity: invalid stellar GM, amplitude or inclination");
  auto seconds = detail::finite(day * p.shape.period);
  auto e = p.shape.eccentricity;
  auto speed = p.amplitude * std::sqrt((1 - e) * (1 + e));
  auto f = detail::finite(speed * speed * speed * (seconds / tau));
  auto target = detail::finite(std::cbrt(f / stellar_gm) / sin_i);
  if (p.amplitude > 0 && !(target > 0)) throw std::underflow_error("radial velocity: unresolved mass function");
  // q/(1+q)^(2/3) increases monotonically. For q>=1 a bound is
  // q <= 4 target^3, for q<1 use q <= 2 target.
  auto lo = 0., hi = detail::finite(std::max(2 * target, 4 * target * target * target));
  for (int i = 0; i < 100; ++i) {
    auto mid = std::midpoint(lo, hi);
    if (mid == lo || mid == hi) break;
    auto w = std::cbrt(1 + mid);
    if (mid / (w * w) < target)
      lo = mid;
    else
      hi = mid;
  }
  auto q = std::midpoint(lo, hi);
  auto gm = detail::finite(stellar_gm * q);
  auto scale = std::cbrt(seconds / tau);
  return {f, q, gm, detail::finite(std::cbrt(stellar_gm + gm) * scale * scale), detail::finite(speed * (seconds / tau))};
}
} // namespace astronomy::radial_velocity
