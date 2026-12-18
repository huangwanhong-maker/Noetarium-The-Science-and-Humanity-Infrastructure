// Gaussian cross-correlation convolved with causal first-order modes.
// Delay, time zero, sigma and lifetimes all use the same units.
#pragma once
#include <calx/special_functions/erf.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

namespace chemistry::transients {
namespace detail {
inline void require(bool ok, const char* text) {
  if (!ok) throw std::invalid_argument(text);
}
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("transient: non-finite result");
  return x;
}
inline double normalize(double delay, double zero, double sigma) {
  require(std::isfinite(delay) && std::isfinite(zero) && positive(sigma), "transient: invalid clock");
  return finite((delay - zero) / sigma);
}
inline double pdf(double u) { return std::abs(u) > 40 ? 0 : std::exp(-.5 * u * u) / std::sqrt(2 * std::numbers::pi); }
} // namespace detail

struct Response {
  double value, d_log_tau, d_log_sigma, d_zero;
};

// Unit amplitude at excitation before convolution. The derivatives are
// with respect to natural logs of tau and sigma, and absolute time zero.
inline Response decay(double delay, double zero, double sigma, double tau) {
  const auto u = detail::normalize(delay, zero, sigma);
  detail::require(detail::positive(tau), "transient: need positive finite lifetime");
  const auto q = detail::finite(sigma / tau), x = q - u;
  detail::require(q > 0, "transient: lifetime scale separation too large");
  if (u < -40 || (u > 50 && x >= -12)) return {};
  const auto phi = detail::pdf(u);
  double h;
  if (x >= 0)
    h = std::sqrt(std::numbers::pi / 2) * phi * calx::special_functions::erfcx(x / std::numbers::sqrt2);
  else
    h = .5 * std::exp(q * (.5 * q - u)) * std::erfc(x / std::numbers::sqrt2);
  if (h == 0 && phi == 0) return {};
  double dl, ds, dc;
  if (x >= 12) {
    // S = phi - x h. Compute x^2 S / phi directly when cancellation
    // would destroy the log-lifetime derivative for unresolved modes.
    const double v = 1 / x;
    double sum = 1, term = 1;
    for (int k = 1; k <= 50; ++k) {
      term *= -double(2 * k + 1) * v * v;
      sum += term;
      if (std::abs(term) < 1e-17) break;
    }
    const auto scaled = phi * sum * v;
    dl = (q * v) * scaled;
    ds = u * u * h - ((q * v) + (u * v)) * scaled;
    dc = (u * h - scaled * v) / sigma;
  } else {
    dl = q * (phi - x * h);
    ds = q * (q * h) - (q + u) * phi;
    dc = (q * h - phi) / sigma;
  }
  return {detail::finite(h), detail::finite(dl), detail::finite(ds), detail::finite(dc)};
}

// Infinite lifetime, and a separate unit-peak prompt Gaussian nuisance.
inline Response step(double delay, double zero, double sigma) {
  const auto u = detail::normalize(delay, zero, sigma), p = detail::pdf(u);
  return {.5 * std::erfc(-u / std::numbers::sqrt2), 0, -u * p, detail::finite(-p / sigma)};
}
inline Response prompt(double delay, double zero, double sigma) {
  const auto u = detail::normalize(delay, zero, sigma);
  if (std::abs(u) > 40) return {};
  const auto h = std::exp(-.5 * u * u);
  return {h, 0, u * u * h, detail::finite(u * h / sigma)};
}

struct Pair {
  double first, second;
};
// A -> B -> sink, unit yield and initial A=1. At repeated rates the
// second population is the log-tau derivative of the first response.
inline Pair sequential(double delay, double zero, double sigma, double first, double second) {
  const auto a = decay(delay, zero, sigma, first);
  detail::require(detail::positive(second), "transient: invalid second lifetime");
  if (first == second) return {a.value, a.d_log_tau};
  if (std::abs(second - first) < 1e-5 * first) {
    const double gap = std::log1p((second - first) / first);
    auto mid = decay(delay, zero, sigma, first * std::exp(.5 * gap));
    return {a.value, mid.d_log_tau * gap / (-std::expm1(-gap))};
  }
  auto b = decay(delay, zero, sigma, second);
  return {a.value, (b.value - a.value) * (second / (second - first))};
}

// For DISTINCT lifetimes a change of linear spectral coordinates. Matching
// decay-associated amplitudes does not identify the sequential mechanism.
inline Pair species(Pair amplitudes, double first, double second) {
  detail::require(detail::positive(first) && detail::positive(second) && first != second &&
                      std::isfinite(amplitudes.first) && std::isfinite(amplitudes.second),
                  "transient: invalid spectral conversion");
  return {detail::finite(amplitudes.first + amplitudes.second),
          detail::finite(amplitudes.second * ((second - first) / second))};
}

struct Model {
  std::vector<double> lifetimes;
  double sigma;
  std::vector<double> zero{0}; // ascending polynomial coefficients in the trace coordinate
  bool persistent = false, scatter = false, baseline = true;
  std::size_t columns() const { return lifetimes.size() + persistent + scatter + baseline; }
  std::size_t parameters() const { return lifetimes.size() + 1 + zero.size(); }
};
struct Point {
  double time, signal, sd = 1;
};
struct Trace {
  double coordinate;
  std::vector<Point> points;
};
namespace detail {
inline void validate(const Model& m) {
  require(!m.lifetimes.empty() && positive(m.sigma) && !m.zero.empty(), "transient: invalid response model");
  for (auto tau : m.lifetimes)
    require(positive(tau), "transient: invalid lifetime");
  for (auto c : m.zero)
    require(std::isfinite(c), "transient: invalid time-zero polynomial");
}
inline double center(const Model& m, double x) {
  require(std::isfinite(x), "transient: invalid spectral coordinate");
  double t = 0;
  for (auto it = m.zero.rbegin(); it != m.zero.rend(); ++it)
    t = std::fma(t, x, *it);
  return finite(t);
}
inline void basis(std::span<Response> row, const Model& m, double t, double zero) {
  std::size_t j = 0;
  for (auto tau : m.lifetimes)
    row[j++] = decay(t, zero, m.sigma, tau);
  if (m.persistent) row[j++] = step(t, zero, m.sigma);
  if (m.scatter) row[j++] = prompt(t, zero, m.sigma);
  if (m.baseline) row[j++] = {1, 0, 0, 0};
}
} // namespace detail

inline double evaluate(const Model& m, double coordinate, double delay, std::span<const double> coefficients) {
  detail::validate(m);
  detail::require(m.columns() == coefficients.size(), "transient: amplitude count");
  std::vector<Response> row(m.columns());
  detail::basis(row, m, delay, detail::center(m, coordinate));
  double y = 0;
  for (std::size_t j = 0; j < row.size(); ++j)
    y += row[j].value * coefficients[j];
  return detail::finite(y);
}
} // namespace chemistry::transients
