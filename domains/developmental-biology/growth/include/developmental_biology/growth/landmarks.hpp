// Kendall shapes of ordered planar landmarks, including reflection information.
#pragma once
#include <calx/linalg/eigen.hpp>
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace developmental_biology::growth {
using Complex = std::complex<double>;
using Landmarks = std::vector<Complex>;

namespace detail {
inline void add(Landmarks& a, Complex s, const Landmarks& b) {
  if (a.size() != b.size()) throw std::invalid_argument("different landmark counts");
  for (std::size_t i = 0; i < a.size(); ++i)
    a[i] += s * b[i];
}
inline Landmarks scale(Complex s, Landmarks v) {
  for (auto& p : v)
    p *= s;
  return v;
}
inline Complex inner(const Landmarks& x, const Landmarks& y) {
  if (x.size() != y.size()) throw std::invalid_argument("different landmark counts");
  Complex z = 0;
  for (std::size_t i = 0; i < x.size(); ++i)
    z += std::conj(x[i]) * y[i];
  return z;
}
inline double norm(const Landmarks& x) {
  double n = 0;
  for (auto p : x)
    n = std::hypot(n, std::abs(p));
  if (!std::isfinite(n)) throw std::domain_error("nonfinite landmark norm");
  return n;
}
inline Complex center(Landmarks& x) {
  // Accumulate offsets from a local origin to retain small shapes after translation.
  auto ref = x.front();
  Complex mean = 0;
  for (auto& p : x) {
    p -= ref;
    mean += p / double(x.size());
  }
  for (auto& p : x)
    p -= mean;
  return ref + mean;
}
} // namespace detail

class Shape {
  Landmarks unit_;
  Complex centroid_;
  double size_;

public:
  explicit Shape(Landmarks points) : unit_(std::move(points)) {
    if (unit_.size() < 3) throw std::invalid_argument("at least three landmarks required");
    // A midpoint keeps both extremes representable even when the full
    // coordinate range overflows. Normalize local differences before taking
    // the norm, so rounding the physical size never rescales the unit shape.
    double xmin = unit_[0].real(), xmax = xmin, ymin = unit_[0].imag(), ymax = ymin;
    for (auto z : unit_) {
      if (!std::isfinite(z.real()) || !std::isfinite(z.imag())) throw std::domain_error("nonfinite landmark");
      xmin = std::min(xmin, z.real());
      xmax = std::max(xmax, z.real());
      ymin = std::min(ymin, z.imag());
      ymax = std::max(ymax, z.imag());
    }
    const Complex origin{std::midpoint(xmin, xmax), std::midpoint(ymin, ymax)};
    double span = 0;
    for (auto& z : unit_) {
      z -= origin;
      span = std::max({span, std::abs(z.real()), std::abs(z.imag())});
    }
    if (!(span > 0)) throw std::domain_error("coincident landmarks");
    const int exponent = std::ilogb(span);
    auto shift = [](Complex z, int e) { return Complex{std::scalbn(z.real(), e), std::scalbn(z.imag(), e)}; };
    for (auto& z : unit_)
      z = shift(z, -exponent);
    centroid_ = origin + shift(detail::center(unit_), exponent);
    const double length = detail::norm(unit_);
    size_ = std::scalbn(length, exponent);
    if (!(size_ > 0 && std::isfinite(size_) && std::isfinite(centroid_.real()) && std::isfinite(centroid_.imag())))
      throw std::domain_error("unrepresentable centroid or size");
    for (auto& p : unit_)
      p /= length;
  }
  const Landmarks& unit() const { return unit_; }
  double centroid_size() const { return size_; }
  Complex centroid() const { return centroid_; }
  std::size_t count() const { return unit_.size(); }
};

inline Landmarks horizontal(const Shape& base, Landmarks v) {
  if (v.size() != base.count()) throw std::invalid_argument("different landmark counts");
  detail::center(v);
  detail::add(v, -detail::inner(base.unit(), v), base.unit());
  detail::norm(v);
  return v;
}

inline double distance(const Shape& a, const Shape& b) {
  auto z = detail::inner(a.unit(), b.unit());
  auto v = b.unit();
  detail::add(v, -z, a.unit());
  return std::atan2(detail::norm(v), std::abs(z));
}

inline Landmarks align(const Shape& base, const Shape& sample) {
  auto z = detail::inner(base.unit(), sample.unit());
  if (std::abs(z) <= 64 * std::numeric_limits<double>::epsilon())
    throw std::domain_error("orthogonal shapes have no unique shortest alignment");
  return detail::scale(std::conj(z) / std::abs(z), sample.unit());
}

inline Landmarks log_map(const Shape& base, const Shape& sample) {
  auto v = horizontal(base, align(base, sample));
  const auto n = detail::norm(v);
  if (!n) return v;
  const auto c = std::abs(detail::inner(base.unit(), sample.unit()));
  return detail::scale(std::atan2(n, c) / n, v);
}

namespace detail {
inline void tangent(const Shape& base, const Landmarks& v) {
  auto error = horizontal(base, v);
  add(error, -1, v);
  if (norm(error) > 1e-10 * std::max(1., norm(v))) throw std::invalid_argument("expected a horizontal tangent");
}
} // namespace detail

inline Shape exp_map(const Shape& base, const Landmarks& v) {
  detail::tangent(base, v);
  const double n = detail::norm(v);
  auto point = detail::scale(std::cos(n), base.unit());
  if (n) detail::add(point, std::sin(n) / n, v);
  return Shape(std::move(point));
}

inline Shape geodesic(const Shape& a, const Shape& b, double fraction) {
  if (!std::isfinite(fraction)) throw std::invalid_argument("nonfinite geodesic parameter");
  return exp_map(a, detail::scale(fraction, log_map(a, b)));
}

// Parallel transport along the unique shortest geodesic, returned in
// the phase convention of b. The complex orthogonal complement stays fixed.
inline Landmarks transport(const Shape& a, const Shape& b, Landmarks v) {
  detail::tangent(a, v);
  auto u = log_map(a, b);
  double angle = detail::norm(u);
  if (angle > 0) {
    for (auto& p : u)
      p /= angle;
    const auto c = detail::inner(u, v);
    detail::add(v, c * (std::cos(angle) - 1), u);
    detail::add(v, -c * std::sin(angle), a.unit());
  }
  auto z = detail::inner(a.unit(), b.unit());
  return detail::scale(z / std::abs(z), v);
}

struct Mean {
  Shape shape;
  double mean_squared_distance = 0;
  double residual = 0;
  std::size_t iterations = 0;
  bool converged = false;
};

inline Mean intrinsic_mean(const std::vector<Shape>& sample, std::size_t limit = 128, double tolerance = 1e-11) {
  if (sample.empty() || tolerance <= 0 || !std::isfinite(tolerance))
    throw std::invalid_argument("invalid shape mean inputs");
  const double weight = 1. / sample.size();
  auto loss = [&](const Shape& a) {
    double sum = 0;
    for (const auto& b : sample) {
      double d = distance(a, b);
      sum += weight * d * d;
    }
    return sum;
  };
  Mean out{Shape(sample.front().unit())};
  out.mean_squared_distance = loss(out.shape);
  while (true) {
    Landmarks step(out.shape.count());
    for (const auto& b : sample)
      detail::add(step, weight, log_map(out.shape, b));
    out.residual = detail::norm(step);
    if (out.residual <= tolerance || out.iterations >= limit) {
      out.converged = out.residual <= tolerance;
      return out;
    }
    bool accepted = false;
    for (double h = 1.; h >= 1e-10; h *= .5) {
      auto trial = exp_map(out.shape, detail::scale(h, step));
      auto f = loss(trial);
      // Differences in squared distances can round away near a stationary mean.
      double rounding = 32 * std::numeric_limits<double>::epsilon() * std::max(1., f);
      if (f <= out.mean_squared_distance - 1e-4 * h * out.residual * out.residual + rounding) {
        out.shape = std::move(trial);
        out.mean_squared_distance = f;
        ++out.iterations;
        accepted = true;
        break;
      }
    }
    if (!accepted) return out;
  }
}

struct Component {
  double variance;
  Landmarks axis;
};

struct TangentPCA {
  Shape base;
  Landmarks offset;
  std::vector<Component> components;
  std::vector<double> project(const Shape& shape) const {
    auto v = log_map(base, shape);
    detail::add(v, -1, offset);
    std::vector<double> scores;
    for (const auto& c : components)
      scores.push_back(detail::inner(c.axis, v).real());
    return scores;
  }
  Shape reconstruct(const std::vector<double>& scores) const {
    if (scores.size() > components.size()) throw std::invalid_argument("too many shape scores");
    auto v = offset;
    for (std::size_t i = 0; i < scores.size(); ++i)
      detail::add(v, scores[i], components[i].axis);
    return exp_map(base, v);
  }
};

namespace detail {
inline Shape training_mean(const std::vector<Shape>& sample) {
  if (sample.size() < 2) throw std::invalid_argument("two or more training shapes required");
  auto result = intrinsic_mean(sample);
  if (!result.converged) throw std::runtime_error("shape mean did not converge");
  return result.shape;
}
} // namespace detail

inline TangentPCA tangent_pca(const std::vector<Shape>& sample) {
  const auto base = detail::training_mean(sample);
  const auto n = sample.size(), p = base.count();
  Landmarks offset(p);
  std::vector<Landmarks> rows;
  for (const auto& shape : sample) {
    rows.push_back(log_map(base, shape));
    detail::add(offset, 1. / n, rows.back());
  }
  for (auto& row : rows)
    detail::add(row, -1, offset);
  // The Riemannian metric is the real part of the Hermitian product.
  // Diagonalise whichever is smaller, specimen Gram matrix or covariance.
  const auto k = std::min(n, 2 * p);
  if (k > 4096) throw std::length_error("dense tangent PCA limit");
  calx::linalg::Matrix a(k);
  auto entry = [&](std::size_t i, std::size_t j) { return j % 2 ? rows[i][j / 2].imag() : rows[i][j / 2].real(); };
  for (std::size_t i = 0; i < k; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      double sum = 0;
      if (k == n)
        sum = detail::inner(rows[i], rows[j]).real();
      else
        for (std::size_t s = 0; s < n; ++s)
          sum += entry(s, i) * entry(s, j);
      a(i, j) = sum / double(n - 1);
    }
  auto spectral = calx::linalg::symmetric_eigen(a);
  TangentPCA out{base, offset, {}};
  double threshold = std::max(1e-28, 64 * k * std::numeric_limits<double>::epsilon() * spectral.values.back());
  for (std::size_t i = k; i-- > 0;) {
    const auto variance = spectral.values[i];
    if (variance <= threshold) break;
    Landmarks axis(p);
    if (k == n)
      for (std::size_t j = 0; j < n; ++j)
        detail::add(axis, spectral.vectors(j, i), rows[j]);
    else
      for (std::size_t j = 0; j < p; ++j)
        axis[j] = {spectral.vectors(2 * j, i), spectral.vectors(2 * j + 1, i)};
    axis = horizontal(base, axis);
    const double l = detail::norm(axis);
    if (!(l > 0)) throw std::runtime_error("unresolved principal direction");
    out.components.push_back({variance, detail::scale(1 / l, axis)});
  }
  return out;
}

struct Allometry {
  Shape base;
  double mean_log_size;
  Landmarks offset, slope;
  double residual_sum_squares;
  Shape predict(double centroid_size) const {
    if (!(centroid_size > 0) || !std::isfinite(centroid_size)) throw std::invalid_argument("invalid size");
    auto v = offset;
    detail::add(v, std::log(centroid_size) - mean_log_size, slope);
    if (detail::norm(v) >= std::numbers::pi / 2) throw std::domain_error("prediction outside the shortest-geodesic chart");
    return exp_map(base, v);
  }
};

inline Allometry allometry(const std::vector<Shape>& sample) {
  const auto base = detail::training_mean(sample);
  Allometry out{base, 0, Landmarks(base.count()), Landmarks(base.count()), 0};
  std::vector<Landmarks> rows;
  // Sum deviations from a reference log size. Summing a large constant
  // over many individuals can manufacture variation in a constant sample.
  const long double reference = std::log(static_cast<long double>(sample.front().centroid_size()));
  long double mean = 0;
  std::vector<long double> sizes;
  for (const auto& shape : sample) {
    rows.push_back(log_map(base, shape));
    detail::add(out.offset, 1. / sample.size(), rows.back());
    sizes.push_back(std::log(static_cast<long double>(shape.centroid_size())) - reference);
    mean += sizes.back();
  }
  mean /= sample.size();
  out.mean_log_size = double(reference + mean);
  double ss = 0;
  for (std::size_t j = 0; j < sample.size(); ++j) {
    const double x = double(sizes[j] - mean);
    ss += x * x;
    detail::add(rows[j], -1, out.offset);
    detail::add(out.slope, x, rows[j]);
  }
  if (ss <= 1e-26 * sample.size()) throw std::domain_error("unresolved log size variation");
  for (auto& p : out.slope)
    p /= ss;
  for (std::size_t j = 0; j < sample.size(); ++j) {
    const double x = double(sizes[j] - mean);
    detail::add(rows[j], -x, out.slope);
    out.residual_sum_squares += detail::inner(rows[j], rows[j]).real();
  }
  return out;
}
} // namespace developmental_biology::growth
