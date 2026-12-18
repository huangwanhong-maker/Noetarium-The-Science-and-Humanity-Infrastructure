// Fixed-frequency harmonic analysis of sea levels and currents.
// Times are hours on one uniform clock. The supplied epoch is the
// zero of every phase, including the constrained satellite terms.
#pragma once

#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace tides {
using Complex = std::complex<double>;
using Vector = std::vector<double>;
using calx::linalg::Matrix;

struct Satellite {
  double speed;  // absolute speed in degrees per hour
  Complex ratio; // coefficient in the complex phase function, relative to the parent
};
struct Line {
  double speed;
  std::vector<Satellite> satellites{};
};
struct Model {
  double epoch;
  std::vector<Line> lines;
  std::size_t backgrounds = 0; // arbitrary columns in addition to the intercept
  std::size_t size() const {
    constexpr auto max = std::numeric_limits<std::size_t>::max();
    if (backgrounds == max || lines.size() > (max - 1 - backgrounds) / 2)
      throw std::invalid_argument("tides model dimensions");
    return 1 + backgrounds + 2 * lines.size();
  }
};
struct Window {
  double hour;
  double duration = 0;               // centered averaging interval, zero for a point
  Vector background{};               // window means, may include a trend
  std::vector<Complex> modulation{}; // one factor per line, constant over this window
};
struct Reading {
  Window when;
  double value;
  double weight = 1;
};

namespace detail {
constexpr double radians = std::numbers::pi / 180;
inline void finite(double x) {
  if (!std::isfinite(x)) throw std::invalid_argument("tides requires finite values");
}
inline void positive(double x) {
  if (!(x > 0 && std::isfinite(x))) throw std::invalid_argument("tides requires positive finite values");
}
inline void checked(std::span<const double> v) {
  for (double x : v)
    finite(x);
}
inline Complex factor(double speed, double delta, double duration) {
  positive(speed);
  const double degrees = std::remainder(speed * delta, 360.);
  const double half = speed * duration / 2;
  finite(degrees);
  finite(half);
  const double gain = half < 1e-6 ? 1. : std::sin(std::remainder(half, 360.) * radians) / (half * radians);
  if (half >= 180 && std::remainder(half, 180.) == 0) return {};
  if (degrees == 0) return {gain, 0};
  if (std::abs(degrees) == 180) return {-gain, 0};
  if (std::abs(degrees) == 90) return {0, degrees > 0 ? gain : -gain};
  return gain * std::polar(1., degrees * radians);
}
inline double dot(std::span<const double> a, std::span<const double> b) {
  if (a.size() != b.size()) throw std::invalid_argument("tides coefficient count");
  const double v = std::inner_product(a.begin(), a.end(), b.begin(), 0.);
  finite(v);
  return v;
}
} // namespace detail

inline Vector design(const Model& m, const Window& w) {
  if (w.duration < 0 || m.backgrounds != w.background.size() ||
      (!w.modulation.empty() && w.modulation.size() != m.lines.size()))
    throw std::invalid_argument("tides window dimensions or duration");
  detail::finite(w.duration);
  const double dt = w.hour - m.epoch;
  detail::finite(dt);
  Vector row(m.size());
  row[0] = 1;
  std::copy(w.background.begin(), w.background.end(), row.begin() + 1);
  for (std::size_t j = 0; j < m.lines.size(); j++) {
    const auto& line = m.lines[j];
    auto z = detail::factor(line.speed, dt, w.duration);
    for (const auto& aux : line.satellites)
      z += aux.ratio * detail::factor(aux.speed, dt, w.duration);
    if (!w.modulation.empty()) z *= w.modulation[j];
    row[1 + m.backgrounds + 2 * j] = z.real();
    row[2 + m.backgrounds + 2 * j] = z.imag();
  }
  detail::checked(row);
  return row;
}

inline double predict(const Model& m, std::span<const double> coefficients, const Window& w) {
  return detail::dot(design(m, w), coefficients);
}

struct Separation {
  std::size_t first, second;
  double rayleigh;
  double coherence; // modulus of normalized cross product of sampled complex carriers
};
inline std::vector<Separation> separation(const Model& m, std::span<const Reading> readings) {
  if (readings.size() < 2) throw std::invalid_argument("short tides record");
  const auto n = m.lines.size();
  if (n && n > std::numeric_limits<std::size_t>::max() / n) throw std::length_error("tides lines");
  Vector power(n);
  std::vector<Complex> products(n * n);
  std::vector<Complex> f(n);
  for (std::size_t i = 0; i < readings.size(); ++i) {
    const auto& r = readings[i];
    if (i && r.when.hour <= readings[i - 1].when.hour) throw std::invalid_argument("time order");
    detail::positive(r.weight);
    const auto x = design(m, r.when);
    for (std::size_t j = 0; j < n; ++j) {
      auto k = 1 + m.backgrounds + 2 * j;
      f[j] = std::sqrt(r.weight) * Complex{x[k], x[k + 1]};
      power[j] += std::norm(f[j]);
      for (std::size_t l = 0; l < j; ++l)
        products[l * n + j] += std::conj(f[l]) * f[j];
    }
  }
  std::vector<Separation> out;
  const auto span = readings.back().when.hour - readings.front().when.hour;
  detail::positive(span);
  for (std::size_t i = 0; i < n; ++i) {
    detail::positive(power[i]);
    for (std::size_t j = i + 1; j < n; ++j) {
      const double c = std::abs(products[i * n + j]) / std::sqrt(power[i]) / std::sqrt(power[j]);
      const auto r = std::abs(m.lines[i].speed - m.lines[j].speed) * span / 360;
      detail::finite(c);
      detail::finite(r);
      out.push_back({i, j, r, std::min(c, 1.)});
    }
  }
  return out;
}

struct Options {
  double bandwidth = 0;         // triangular score kernel in hours. Zero keeps only diagonal terms.
  std::optional<double> clip{}; // fixed Huber cutoff in response units
  double tolerance = 1e-10;
  std::size_t iterations = 100;
  double rank_tolerance = 1e-11;
};
struct Fit {
  Model model;
  Vector coefficients;
  Matrix covariance;
  Vector residual;
  std::size_t solves, clipped;
  double predict(const Window& w) const { return tides::predict(model, coefficients, w); }
};

namespace detail {
using calx::linalg::Rectangular;
struct System {
  calx::linalg::Qr qr;
  Vector scale;
  Matrix inverse() const {
    auto result = calx::linalg::normal_inverse(qr);
    for (std::size_t j = 0; j < result.n; ++j)
      for (std::size_t k = 0; k < result.n; ++k)
        result(j, k) = result(j, k) / scale[j] / scale[k];
    checked(result.a);
    return result;
  }
};
inline System system(const Rectangular& x, std::span<const double> weights, double rank_tolerance) {
  Rectangular a = x;
  Vector scale(x.cols);
  for (std::size_t i = 0; i < x.rows; ++i) {
    double root = std::sqrt(weights[i]);
    for (std::size_t j = 0; j < x.cols; ++j) {
      a(i, j) *= root;
      scale[j] = std::hypot(scale[j], a(i, j));
    }
  }
  for (std::size_t j = 0; j < x.cols; ++j) {
    positive(scale[j]);
    for (std::size_t i = 0; i < x.rows; ++i)
      a(i, j) /= scale[j];
  }
  auto factor = calx::linalg::qr(std::move(a), true, rank_tolerance);
  if (factor.rank != x.cols) throw std::invalid_argument("unresolved tide model columns");
  return {std::move(factor), std::move(scale)};
}

// Integrate the outer product of the running score on [t_i,t_i+h).
// The overlap of any two such intervals gives their Bartlett weight.
// Keep the previous event as (hour, is_end) to avoid adding h to a large epoch.
inline Matrix score_covariance(const Rectangular& x, std::span<const Reading> r, std::span<const double> score, double h) {
  Matrix result(x.cols);
  Vector total(x.cols);
  auto add = [&](double t) {
    if (t == 0) return;
    for (std::size_t j = 0; j < x.cols; ++j)
      for (std::size_t k = 0; k <= j; ++k)
        result(j, k) += t * total[j] * total[k];
  };
  if (h == 0) {
    for (std::size_t i = 0; i < x.rows; ++i) {
      for (std::size_t j = 0; j < x.cols; ++j)
        total[j] = x(i, j) * score[i];
      add(1);
    }
  } else {
    std::size_t first = 0;
    double previous = r.front().when.hour;
    bool was_end = false;
    auto advance = [&](double hour, bool end) {
      add(std::clamp((hour - previous) / h + double(end) - double(was_end), 0., 1.));
      previous = hour;
      was_end = end;
    };
    for (std::size_t i = 0; i < x.rows; ++i) {
      const double now = r[i].when.hour;
      while (first < i && now - r[first].when.hour >= h) {
        advance(r[first].when.hour, true);
        const auto old = first++;
        for (std::size_t j = 0; j < x.cols; ++j)
          total[j] -= x(old, j) * score[old];
        if (first == i) std::fill(total.begin(), total.end(), 0.);
      }
      advance(now, false);
      for (std::size_t j = 0; j < x.cols; ++j)
        total[j] += x(i, j) * score[i];
    }
    for (; first < x.rows; ++first) {
      advance(r[first].when.hour, true);
      for (std::size_t j = 0; j < x.cols; ++j)
        total[j] -= x(first, j) * score[first];
    }
  }
  for (std::size_t j = 0; j < x.cols; ++j)
    for (std::size_t k = 0; k < j; ++k)
      result(k, j) = result(j, k);
  checked(result.a);
  return result;
}
} // namespace detail

inline Fit fit(const Model& model, std::span<const Reading> r, Options opt = {}) {
  const auto n = r.size(), p = model.size();
  if (n <= p || n > std::numeric_limits<std::size_t>::max() / p || opt.bandwidth < 0 || !opt.iterations)
    throw std::invalid_argument("tides fit dimensions or options");
  detail::finite(opt.bandwidth);
  detail::positive(opt.tolerance);
  detail::positive(opt.rank_tolerance);
  if (opt.clip) detail::positive(*opt.clip);
  const double limit = opt.clip.value_or(std::numeric_limits<double>::infinity());
  detail::Rectangular x(n, p);
  Vector b(p), residual(n), weights(n), rhs(n);
  for (std::size_t i = 0; i < n; ++i) {
    const auto& row = r[i];
    if (i && row.when.hour <= r[i - 1].when.hour) throw std::invalid_argument("time order");
    detail::finite(row.value);
    detail::positive(row.weight);
    weights[i] = row.weight;
    const auto a = design(model, row.when);
    for (std::size_t j = 0; j < p; ++j)
      x(i, j) = a[j];
  }
  detail::positive(r.back().when.hour - r.front().when.hour);
  for (std::size_t iter = 0; iter < opt.iterations; ++iter) {
    auto sys = detail::system(x, weights, opt.rank_tolerance);
    for (std::size_t i = 0; i < n; ++i)
      rhs[i] = r[i].value * std::sqrt(weights[i]);
    detail::checked(rhs);
    auto next = calx::linalg::least_squares(sys.qr, rhs);
    for (std::size_t j = 0; j < p; ++j)
      next[j] /= sys.scale[j];
    detail::checked(next);
    std::size_t clipped = 0;
    double change = 0;
    for (std::size_t i = 0; i < n; ++i) {
      double e = r[i].value;
      for (std::size_t j = 0; j < p; ++j)
        e -= x(i, j) * next[j];
      detail::finite(e);
      change = std::max(change, std::abs(e - residual[i]));
      residual[i] = e;
      const double v = std::abs(e);
      weights[i] = r[i].weight;
      if (v >= limit) {
        ++clipped;
        weights[i] *= limit / v;
        detail::positive(weights[i]);
      }
    }
    b = std::move(next);
    // First solve is ordinary weighted least squares. A later inlier-only
    // iterate can still differ from that optimum and must be refitted.
    if (!opt.clip || (iter == 0 && !clipped) || (iter > 0 && change <= opt.tolerance * limit)) {
      Vector score(n);
      for (std::size_t i = 0; i < n; ++i) {
        score[i] = r[i].weight * std::clamp(residual[i], -limit, limit);
        weights[i] = std::abs(residual[i]) < limit ? r[i].weight : 0.;
      }
      auto bread = opt.clip && iter > 0 ? detail::system(x, weights, opt.rank_tolerance).inverse() : sys.inverse();
      const auto meat = detail::score_covariance(x, r, score, opt.bandwidth);
      auto covariance = bread * meat * bread;
      detail::checked(covariance.a);
      for (std::size_t i = 0; i < p; ++i)
        for (std::size_t j = 0; j < i; ++j)
          covariance(i, j) = covariance(j, i) = std::midpoint(covariance(i, j), covariance(j, i));
      return {model, std::move(b), std::move(covariance), std::move(residual), iter + 1, clipped};
    }
  }
  throw std::runtime_error("tides robust fit did not converge");
}

struct Estimate {
  double value;
  double standard_error;
};
// Applies also to differences of predictions and to contrasts of coefficients.
inline Estimate contrast(const Fit& result, std::span<const double> row) {
  const auto p = result.model.size();
  if (row.size() != p || p > std::numeric_limits<std::size_t>::max() / p || result.covariance.n != p ||
      result.covariance.a.size() != p * p)
    throw std::invalid_argument("tides contrast dimensions");
  double v = 0, mag = 0;
  for (std::size_t i = 0; i < p; ++i)
    for (std::size_t j = 0; j < p; ++j) {
      const double term = row[i] * row[j] * result.covariance(i, j);
      v += term;
      mag += std::abs(term);
    }
  detail::finite(v);
  detail::finite(mag);
  if (v < -1e-10 * mag) throw std::runtime_error("tides unstable contrast variance");
  return {detail::dot(row, result.coefficients), std::sqrt(std::max(v, 0.))};
}
inline Estimate mean(const Fit& result, const Window& w) { return contrast(result, design(result.model, w)); }

struct Harmonic {
  double amplitude;
  double lag; // radians, cosine maximum at this phase
  double amplitude_se, lag_se;
};
inline std::optional<Harmonic> harmonic(const Fit& result, std::size_t line) {
  const auto n = result.model.size();
  if (line >= result.model.lines.size() || result.coefficients.size() != n)
    throw std::invalid_argument("tides line number");
  const auto k = 1 + result.model.backgrounds + 2 * line;
  const double a = result.coefficients[k], b = result.coefficients[k + 1];
  const double radius = std::hypot(a, b);
  detail::finite(radius);
  if (!radius) return std::nullopt;
  Vector dr(n), dt(n);
  dr[k] = a / radius;
  dr[k + 1] = b / radius;
  dt[k] = -dr[k + 1] / radius;
  dt[k + 1] = dr[k] / radius;
  return Harmonic{radius, std::atan2(b, a), contrast(result, dr).standard_error, contrast(result, dt).standard_error};
}

// East + i North = positive exp(i phase) + negative exp(-i phase).
// A positive minor axis indicates counterclockwise motion. Inclination
// and lag are indeterminate on circles. Keep the two rotary amplitudes.
struct Ellipse {
  Complex positive, negative;
  double major, minor;
  std::optional<double> inclination, lag;
  Complex at(double phase) const {
    detail::finite(phase);
    const auto z = std::polar(1., phase);
    return positive * z + negative * std::conj(z);
  }
};
inline Ellipse ellipse(Complex cosine, Complex sine) {
  const Complex i(0, 1);
  const auto a = .5 * cosine - .5 * i * sine, b = .5 * cosine + .5 * i * sine;
  const double major = std::abs(a) + std::abs(b), minor = std::abs(a) - std::abs(b);
  detail::finite(major);
  Ellipse result{a, b, major, minor, {}, {}};
  if (std::abs(a) > 0 && std::abs(b) > 0) {
    const double theta = (std::arg(a) + std::arg(b)) * .5;
    result.inclination = theta;
    result.lag = (std::arg(b) - std::arg(a)) * .5;
  }
  return result;
}
} // namespace tides
