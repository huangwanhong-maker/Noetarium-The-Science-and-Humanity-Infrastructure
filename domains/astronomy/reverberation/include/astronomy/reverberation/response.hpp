#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace astronomy::reverberation {

// A causal box response to a stationary Ornstein-Uhlenbeck driver. The
// amplitude is the integral of the response. Width zero means a point mass.
struct Box {
  double lag = 0, width = 0, amplitude = 1;
};
using Response = std::vector<Box>;
struct Driver {
  double damping, rms;
  std::vector<Response> bands;
};

namespace detail {
inline void check(const Box& b) {
  if (!(std::isfinite(b.lag) && std::isfinite(b.width) && std::isfinite(b.amplitude) && b.width >= 0 &&
        b.lag >= .5 * b.width))
    throw std::invalid_argument("noncausal or invalid response");
}

inline void check(const Driver& d) {
  if (!(d.damping > 0 && d.rms > 0 && std::isfinite(d.damping) && std::isfinite(d.rms)) || d.bands.empty())
    throw std::invalid_argument("positive damping time, rms and at least one response required");
  for (const auto& band : d.bands) {
    if (band.empty()) throw std::invalid_argument("empty response");
    for (auto b : band)
      check(b);
  }
}

// Mean of exp(-u) for u uniform from 0 to x, and its complement.
inline double decay(double x) { return x == 0 ? 1. : -std::expm1(-x) / x; }
inline double deficit(double x) {
  if (x < .001) return x * (.5 + x * (-1. / 6 + x * (1. / 24 + x * (-1. / 120 + x / 720))));
  return 1 - decay(x);
}
inline double loss(double offset, double length) { return -std::expm1(-offset) + std::exp(-offset) * deficit(length); }

// Double average of exp(-|u-v|) over centered intervals of lengths a,b
// separated by d. Partition the shorter interval at the ends of the longer.
// Integrals over disjoint pieces factor. On the overlap, integrate separately
// towards each endpoint to avoid subtracting almost equal antiderivatives.
inline double average(double d, double a, double b) {
  if (a > b) std::swap(a, b);
  const double left = .5 * (a - b) - d, right = .5 * (a + b) - d;
  if (!(std::isfinite(left) && std::isfinite(right))) throw std::overflow_error("response time scale");
  if (right <= 0 || left >= a) {
    const double gap = right <= 0 ? -right : left - a;
    return std::exp(-gap) * decay(a) * decay(b);
  }
  if (a == 0) return (-std::expm1(left) - std::expm1(-right)) / b;
  double l = std::max(0., left), h = std::min(a, right), span = h - l;
  double result = 0;
  if (l > 0) result += (l / a) * decay(l) * decay(b);
  if (h < a) result += ((a - h) / a) * decay(a - h) * decay(b);
  if (span > 0) result += (span / a) * ((loss(l - left, span) + loss(right - h, span)) / b);
  return result;
}

inline double pair(const Box& a, const Box& b, double delta, double tau) {
  const double center = std::abs(delta - (a.lag - b.lag)) / tau;
  const double x = average(center, a.width / tau, b.width / tau);
  auto v = a.amplitude * b.amplitude * x;
  if (!std::isfinite(v)) throw std::overflow_error("response covariance");
  return v;
}

inline double signal(const Driver& d, std::size_t i, std::size_t j, double delta) {
  double v = 0;
  for (const auto& x : d.bands[i])
    for (const auto& y : d.bands[j])
      v += pair(x, y, delta, d.damping);
  v *= d.rms * d.rms;
  if (!std::isfinite(v)) throw std::overflow_error("nonfinite process covariance");
  return v;
}
} // namespace detail

// delta = first observation time minus second observation time.
inline double covariance(const Driver& d, std::size_t i, std::size_t j, double delta) {
  detail::check(d);
  if (i >= d.bands.size() || j >= d.bands.size() || !std::isfinite(delta)) throw std::invalid_argument("band or time");
  return detail::signal(d, i, j, delta);
}
} // namespace astronomy::reverberation
