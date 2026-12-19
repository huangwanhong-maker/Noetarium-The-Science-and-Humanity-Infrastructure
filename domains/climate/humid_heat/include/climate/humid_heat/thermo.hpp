#pragma once

#include <algorithm>
#include <cmath>
#include <numeric>
#include <span>
#include <stdexcept>

namespace climate::humid_heat {

// SI psychrometrics, liquid-water branch. Temperatures in Celsius,
// pressures in Pa, RH in percent. Pressure is local station pressure.
struct Air {
  double dry, rh, pressure;
};

namespace detail {
inline void validate(const Air& a) {
  if (!(a.dry >= 0 && a.dry <= 60 && a.rh >= 0 && a.rh <= 100 && a.pressure >= 50000 && a.pressure <= 115000))
    throw std::invalid_argument(
        "need dry temperature [0,60] C, relative humidity [0,100] %, station pressure [50000,115000] Pa");
}
inline double saturation(double t) {
  const double k = t + 273.15;
  return std::exp(-5800.2206 / k + 1.3914993 + k * (-.048640239 + k * (.000041764768 - .000000014452093 * k)) +
                  6.5459673 * std::log(k));
}
inline double log_slope(double t) {
  const double k = t + 273.15;
  return 5800.2206 / (k * k) - .048640239 + k * (2 * .000041764768 - 3 * .000000014452093 * k) + 6.5459673 / k;
}
inline double ratio(double e, double p) { return .621945 * e / (p - e); }
inline double de(double e, double p) { return .621945 * p / ((p - e) * (p - e)); }
inline double dp(double e, double p) { return -.621945 * e / ((p - e) * (p - e)); }
inline double latent(double w) { return 2501 - 2.326 * w; }
inline double vapour(double t, double w) { return 2501 + 1.86 * t - 4.186 * w; }
inline double residual(double t, double p, double r, double w) {
  // ASHRAE Fundamentals 2017, ch. 1 eq 33, multiplied through.
  return latent(w) * ratio(saturation(w), p) - 1.006 * (t - w) - vapour(t, w) * r;
}
inline double solve(double t, double p, double r) {
  const double at_zero = residual(t, p, r, 0);
  if (at_zero > 0) throw std::domain_error("wet bulb below liquid-water branch");
  if (at_zero == 0) return 0;
  double lo = 0, hi = t;
  for (int k = 0; k < 60; k++) {
    const double mid = std::midpoint(lo, hi);
    if (mid == lo || mid == hi) break;
    if (residual(t, p, r, mid) > 0)
      hi = mid;
    else
      lo = mid;
  }
  return std::midpoint(lo, hi);
}
} // namespace detail

struct Gradient {
  double dry, rh, pressure; // K/K, K per percentage point, K/Pa
};
struct State {
  double wet; // thermodynamic wet-bulb, C
  double vapour_pressure;
  double ratio;    // kg water vapour per kg dry air
  double enthalpy; // kJ per kg dry air
  Gradient slope;
};

inline State evaluate(Air a) {
  detail::validate(a);
  const auto [t, h, p] = a;
  const double s = detail::saturation(t), e = s * (h / 100), r = detail::ratio(e, p);
  const double w = h == 100 ? t : detail::solve(t, p, r);
  const double star = detail::saturation(w), rs = detail::ratio(star, p);
  const double l = detail::latent(w), d = detail::vapour(t, w);
  const double dw = 1.006 + 4.186 * r - 2.326 * rs + l * detail::de(star, p) * star * detail::log_slope(w);
  const double dr = d * detail::de(e, p);
  return {w,
          e,
          r,
          1.006 * t + (2501 + 1.86 * t) * r,
          {h == 100 ? 1. : (1.006 + 1.86 * r + dr * e * detail::log_slope(t)) / dw, dr * s / 100 / dw,
           h == 100 ? 0. : (d * detail::dp(e, p) - l * detail::dp(star, p)) / dw}};
}

// Repeat a temperature measurement at the same vapour and total pressures.
// Requires that the humidity reading refers to the *original* dry bulb.
inline Air at_fixed_vapour(Air a, double dry) {
  detail::validate(a);
  detail::validate({dry, a.rh, a.pressure});
  if (a.dry == dry) return a;
  const double e = detail::saturation(a.dry) * (a.rh / 100), s = detail::saturation(dry);
  if (e > s) throw std::domain_error("replacement temperature implies supersaturation");
  return {dry, 100 * (e / s), a.pressure};
}

// Each column gives signed input changes per standard deviation of
// one independent noise source. A common source can move several inputs.
struct ErrorMode {
  double dry, rh, pressure;
};
inline double linearized_sd(Gradient slope, std::span<const ErrorMode> modes) {
  auto finite = [](auto x) { return std::isfinite(x.dry) && std::isfinite(x.rh) && std::isfinite(x.pressure); };
  if (!finite(slope)) throw std::invalid_argument("nonfinite gradient");
  double sd = 0;
  for (auto b : modes) {
    if (!finite(b)) throw std::invalid_argument("nonfinite error component");
    sd = std::hypot(sd, b.dry * slope.dry + b.rh * slope.rh + b.pressure * slope.pressure);
    if (!std::isfinite(sd)) throw std::overflow_error("unrepresentable propagated standard deviation");
  }
  return sd;
}

// Input-error half widths, distinct from standard deviations.
struct Tolerance {
  double dry, rh, pressure;
};
struct Bounds {
  double lower, upper;
};
inline Bounds envelope(Air a, Tolerance u) {
  detail::validate(a);
  if (!(u.dry >= 0 && u.rh >= 0 && std::isfinite(u.rh) && u.pressure >= 0))
    throw std::invalid_argument("nonnegative finite tolerances required");
  // The wet bulb increases in all three variables on this branch.
  // Intersect the humidity interval with physical limits.
  return {evaluate({a.dry - u.dry, std::max(0., a.rh - u.rh), a.pressure - u.pressure}).wet,
          evaluate({a.dry + u.dry, std::min(100., a.rh + u.rh), a.pressure + u.pressure}).wet};
}

struct Contrast {
  double difference;                          // second minus first
  double temperature, humidity;               // symmetric path averages, holding RH fixed for temperature steps
  double temperature_at_fixed_vapour, vapour; // same total, different decomposition
};

inline Contrast contrast(Air a, Air b) {
  // With a common pressure, vapour pressure also fixes mixing ratio.
  if (a.pressure != b.pressure) throw std::invalid_argument("contrast requires a common pressure");
  const State x = evaluate(a), y = evaluate(b);
  const double total = y.wet - x.wet;
  const double dt = (total + evaluate({b.dry, a.rh, a.pressure}).wet - evaluate({a.dry, b.rh, a.pressure}).wet) / 2;
  auto cross = [](double t, double p, State source) {
    const double sat = detail::saturation(t);
    if (source.vapour_pressure > sat) throw std::domain_error("supersaturated cross state");
    if (source.vapour_pressure == sat) return t;
    return detail::solve(t, p, source.ratio);
  };
  const double dt_e = (total + cross(b.dry, b.pressure, x) - cross(a.dry, a.pressure, y)) / 2;
  return {total, dt, total - dt, dt_e, total - dt_e};
}

} // namespace climate::humid_heat
