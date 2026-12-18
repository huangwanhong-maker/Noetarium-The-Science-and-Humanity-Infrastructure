// Finite linear exposures under a stationary graph diffusion. Split
// overlaps into time-ordered rectangles and coincident triangles.
#pragma once

#include "stationary.hpp"
#include <calx/linalg/cholesky.hpp>

#include <map>
#include <numbers>

namespace klimax::fluctuations {

struct Exposure {
  Vector loading;            // [site][coordinate]
  double start = 0, end = 0; // equal endpoints denote an instantaneous reading
  double error_variance = 0; // independent recording error
};

namespace detail {
struct Span {
  double start, end;
  double length() const { return end - start; }
};

inline std::vector<Span> split(const Exposure& x, const Exposure& y) {
  std::vector<Span> out;
  double t = x.start;
  for (double cut : {y.start, y.end})
    if (t < cut && cut < x.end) {
      out.push_back({t, cut});
      t = cut;
    }
  out.push_back({t, x.end});
  return out;
}

struct Average {
  Matrix first, second;
};

// phi_1(Z) = integral exp(s Z) ds, phi_2(Z) = integral (1-s) exp(s Z) ds
// on [0,1]. A block exponential avoids subtracting nearly equal numbers.
inline Average average(const Matrix& a, double t) {
  const auto p = a.n;
  if (!t) return {Matrix::identity(p), .5 * Matrix::identity(p)};
  Matrix z(3 * p);
  for (std::size_t i = 0; i < p; ++i) {
    for (std::size_t j = 0; j < p; ++j)
      z(i, j) = t * a(i, j);
    z(i, p + i) = z(p + i, 2 * p + i) = 1;
  }
  auto e = exponential(z);
  Average out{Matrix(p), Matrix(p)};
  for (std::size_t i = 0; i < p; ++i)
    for (std::size_t j = 0; j < p; ++j) {
      out.first(i, j) = e(i, p + j);
      out.second(i, j) = e(i, 2 * p + j);
    }
  return out;
}

// Cache one mode at a time. A time-ordered pair has propagation
// phi_1(A t_late) exp(A gap) phi_1(A t_early) to the left of C.
class Integrals {
  const Matrix& a_;
  std::size_t mode_;
  std::map<double, Average> averages_;
  std::map<double, Matrix> exponentials_;

  const Average& get(double length) {
    auto it = averages_.find(length);
    if (it == averages_.end()) it = averages_.emplace(length, average(a_, length)).first;
    return it->second;
  }

  const Matrix& propagation(double delay) {
    auto it = exponentials_.find(delay);
    if (it == exponentials_.end())
      it = exponentials_.emplace(delay, delay ? exponential(delay * a_) : Matrix::identity(a_.n)).first;
    return it->second;
  }

  double piece(Span x, const Projection& h, Span y, const Projection& g) {
    if (x.start == y.start && x.end == y.end) {
      const auto& phi = get(x.length()).second;
      return bilinear(phi, h, g, mode_) + bilinear(phi, g, h, mode_);
    }
    if (x.end <= y.start) return piece(y, g, x, h);
    if (y.end > x.start) throw std::logic_error("fluctuations: unpartitioned exposure");
    const auto& step = propagation(finite(x.start - y.end));
    if (!x.length() && !y.length()) return bilinear(step, h, g, mode_);
    return bilinear(get(x.length()).first * step * get(y.length()).first, h, g, mode_);
  }

public:
  Integrals(const Matrix& a, std::size_t mode) : a_(a), mode_(mode) {}

  double covariance(const Exposure& x, const Projection& h, const Exposure& y, const Projection& g) {
    const auto a = split(x, y), b = split(y, x);
    const double tx = x.end - x.start, ty = y.end - y.start;
    double total = 0;
    for (auto s : a)
      for (auto t : b) {
        double wx = tx > 0 ? s.length() / tx : 1.;
        double wy = ty > 0 ? t.length() / ty : 1.;
        total += wx * wy * piece(s, h, t, g);
      }
    return finite(total);
  }
};

inline Matrix kernel(const Stationary& process, std::span<const Exposure> exposures) {
  const auto size = exposures.size();
  product(size, size);
  std::vector<Projection> sensors;
  Matrix out(size);
  for (std::size_t i = 0; i < size; ++i) {
    const auto& x = exposures[i];
    if (!(x.end >= x.start) || !std::isfinite(x.end - x.start) || !(x.error_variance >= 0) ||
        !std::isfinite(x.error_variance))
      throw std::invalid_argument("fluctuations: invalid interval or error variance");
    sensors.push_back(process.project(x.loading));
    out(i, i) = x.error_variance;
  }
  const auto& modes = process.dynamics().modes();
  for (std::size_t k = 0; k < modes.size(); ++k) {
    Integrals integral(modes[k].drift, k);
    for (std::size_t i = 0; i < size; ++i)
      for (std::size_t j = 0; j <= i; ++j)
        out(i, j) = finite(out(i, j) + integral.covariance(exposures[i], sensors[i], exposures[j], sensors[j]));
  }
  for (std::size_t i = 0; i < size; ++i)
    for (std::size_t j = 0; j < i; ++j)
      out(j, i) = out(i, j);
  return out;
}
} // namespace detail

// Both rectangular averages and instantaneous observations are allowed.
// Shared process noise can correlate two nonoverlapping sensor records.
inline Matrix exposure_covariance(const Stationary& process, std::span<const Exposure> exposures) {
  return detail::kernel(process, exposures);
}

struct Prediction {
  Vector innovations; // whitened residuals, in input order
  double log_likelihood = 0;
  Vector mean;
  Matrix covariance;
};

// Condition on the first n measured values. Remaining rows are queries
// for latent projections (zero error) or independent future readings.
// Supply deviations from a known mean. No jitter is added.
inline Prediction condition(const Matrix& joint, std::span<const double> values) {
  const std::size_t n = values.size(), m = joint.n;
  if (n > m) throw std::invalid_argument("fluctuations: too many observations");
  detail::check(values, n);
  detail::covariance_matrix(joint, m);
  const auto q = m - n;
  Prediction out{Vector(n), 0, Vector(q), Matrix(q)};
  Matrix obs(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      obs(i, j) = joint(i, j);
  const auto factor = calx::linalg::cholesky(obs);
  if (!factor.positive_definite && n > 0) throw std::domain_error("fluctuations: singular observed covariance");
  const auto& l = factor.l;
  // Forward substitution on the data and every observation-to-query block.
  std::vector<Vector> cross(q, Vector(n));
  for (std::size_t i = 0; i < n; ++i) {
    if (!(l(i, i) > std::sqrt(64 * std::numeric_limits<double>::epsilon() * obs(i, i))))
      throw std::domain_error("fluctuations: unresolved observation variance");
    double value = values[i];
    for (std::size_t j = 0; j < i; ++j)
      value -= l(i, j) * out.innovations[j];
    out.innovations[i] = detail::finite(value / l(i, i));
    out.log_likelihood -=
        .5 * (std::log(2 * std::numbers::pi) + out.innovations[i] * out.innovations[i]) + std::log(l(i, i));
    for (std::size_t k = 0; k < q; ++k) {
      double v = joint(n + k, i);
      for (std::size_t j = 0; j < i; ++j)
        v -= l(i, j) * cross[k][j];
      cross[k][i] = detail::finite(v / l(i, i));
      out.mean[k] += cross[k][i] * out.innovations[i];
    }
  }
  detail::finite(out.log_likelihood);
  for (std::size_t i = 0; i < q; ++i) {
    detail::finite(out.mean[i]);
    for (std::size_t j = 0; j <= i; ++j) {
      const double dot = std::inner_product(cross[i].begin(), cross[i].end(), cross[j].begin(), 0.);
      double value = detail::finite(joint(n + i, n + j) - dot);
      if (i == j && value < 0) {
        if (value < -1.e-10 * std::abs(joint(n + i, n + i)))
          throw std::runtime_error("fluctuations: negative conditional variance");
        value = 0;
      }
      out.covariance(i, j) = out.covariance(j, i) = value;
    }
  }
  return out;
}

} // namespace klimax::fluctuations
