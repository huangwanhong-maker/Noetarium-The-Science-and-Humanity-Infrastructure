// Forced photometry for a finite stamp with fixed source profiles and known noise.
#pragma once

#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::photometry {

using Image = std::vector<double>;
using View = std::span<const double>;
using Matrix = calx::linalg::Matrix;
inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

struct Pixel {
  std::size_t x, y;
};
struct Shape {
  std::size_t width, height;
  std::size_t size() const {
    if (!width || !height || width > Image().max_size() / height)
      throw std::invalid_argument("photometry: invalid image dimensions");
    return width * height;
  }
  std::size_t index(Pixel p) const {
    size();
    if (p.x >= width || p.y >= height) throw std::out_of_range("photometry: position outside image");
    return p.y * width + p.x;
  }
  Pixel center() const { return {width / 2, height / 2}; }
};

struct Pixels {
  View signal;
  View variance{}; // Zero marks an omitted pixel in fit_scene.
};
enum class Sky { none, constant, plane };

namespace detail {
inline void check(View x, std::size_t n) {
  if (x.size() != n) throw std::invalid_argument("photometry: incompatible grid");
  for (double t : x)
    if (!std::isfinite(t)) throw std::invalid_argument("photometry: nonfinite value");
}
inline double positive(double value) {
  if (!(value > 0 && std::isfinite(value))) throw std::invalid_argument("photometry: positive finite value required");
  return value;
}
inline void allocation(std::size_t m, std::size_t n) {
  if (!m || !n || m > Image().max_size() / n) throw std::length_error("photometry: invalid matrix dimensions");
}
inline double integral(double d, double sigma) {
  const double lo = (std::abs(d) - .5) / sigma / std::numbers::sqrt2;
  const double hi = (std::abs(d) + .5) / sigma / std::numbers::sqrt2;
  return .5 * (std::erfc(lo) - std::erfc(hi));
}
} // namespace detail

// Unit total flux on the infinite plane. A clipped stamp keeps its missing
// flux outside the footprint, including when the centroid is off the stamp.
inline Image gaussian(Shape shape, double x, double y, double sigma_x, double sigma_y) {
  if (!std::isfinite(x) || !std::isfinite(y)) throw std::invalid_argument("photometry: invalid centroid");
  detail::positive(sigma_x);
  detail::positive(sigma_y);
  Image image(shape.size()), column(shape.width);
  for (std::size_t i = 0; i < shape.width; ++i)
    column[i] = detail::integral(double(i) - x, sigma_x);
  for (std::size_t j = 0; j < shape.height; ++j) {
    const double row = detail::integral(double(j) - y, sigma_y);
    for (std::size_t i = 0; i < shape.width; ++i)
      image[j * shape.width + i] = row * column[i];
  }
  return image;
}

struct Estimate {
  double value, error;
  double significance() const { return value / detail::positive(error); }
};

struct Estimates {
  Image values;
  Matrix covariance;
  void check_dimensions() const {
    if (values.empty() || values.size() != covariance.n || covariance.a.size() / values.size() != values.size() ||
        covariance.a.size() % values.size() != 0)
      throw std::invalid_argument("photometry: inconsistent estimate covariance");
  }
  Estimate at(std::size_t k) const {
    check_dimensions();
    const auto x = values.at(k);
    return {x, std::sqrt(detail::positive(covariance(k, k)))};
  }
  Estimate contrast(View weights) const {
    check_dimensions();
    detail::check(weights, values.size());
    long double value = 0, variance = 0;
    for (std::size_t i = 0; i < weights.size(); ++i) {
      value += static_cast<long double>(weights[i]) * values[i];
      for (std::size_t j = 0; j < weights.size(); ++j)
        variance += static_cast<long double>(weights[i]) * covariance(i, j) * weights[j];
    }
    if (!std::isfinite(double(value))) throw std::overflow_error("photometry: nonfinite contrast");
    return {double(value), std::sqrt(detail::positive(double(variance)))};
  }
};

// All estimates are independent absolute flux measurements in common units.
// Subtracting the same reference creates an off-diagonal covariance.
inline Estimates differences(Estimate reference, std::span<const Estimate> measurements) {
  const auto n = measurements.size();
  detail::allocation(n, n);
  Estimates result{Image(n), Matrix(n)};
  if (!std::isfinite(reference.value)) throw std::invalid_argument("photometry: invalid reference");
  const double v = detail::positive(reference.error) * reference.error;
  detail::positive(v);
  std::fill(result.covariance.a.begin(), result.covariance.a.end(), v);
  for (std::size_t i = 0; i < n; ++i) {
    const auto [x, e] = measurements[i];
    result.values[i] = x - reference.value;
    result.covariance(i, i) = detail::positive(v + detail::positive(e) * e);
  }
  detail::check(result.values, n);
  return result;
}

struct Scene {
  Estimates parameters; // Input template amplitudes followed by sky terms.
  Image residual;       // Observed minus model in image units. NaN at masked pixels.
  std::size_t used, dof;
  double chi_squared;
};

// Templates may vary across the scene and include signed nuisance columns.
// Sky gradients are per pixel about the geometric center. An optional full
// correlation matrix is indexed by original row-major pixel labels.
inline Scene fit_scene(Shape shape, Pixels data, std::span<const Image> templates, Sky sky = Sky::plane,
                       const Matrix* correlation = nullptr, double rank_tolerance = 1e-10) {
  const auto n = shape.size();
  if (templates.empty() || !(rank_tolerance > 0 && rank_tolerance < 1) ||
      (sky != Sky::none && sky != Sky::constant && sky != Sky::plane) || data.signal.size() != n ||
      data.variance.size() != n)
    throw std::invalid_argument("photometry: invalid scene, sky or rank tolerance");
  for (const auto& profile : templates)
    detail::check(profile, n);
  const auto base = templates.size(), columns = base + (sky == Sky::none ? 0 : sky == Sky::constant ? 1 : 3);
  std::vector<std::size_t> active;
  for (std::size_t i = 0; i < n; ++i) {
    if (data.variance[i] == 0) continue;
    detail::positive(data.variance[i]);
    if (!std::isfinite(data.signal[i])) throw std::invalid_argument("photometry: invalid unmasked pixel");
    active.push_back(i);
  }
  const auto m = active.size();
  if (m < columns) throw std::domain_error("photometry: insufficient valid pixels");
  detail::allocation(m, columns);
  calx::linalg::Rectangular a(m, columns);
  Image b(m), scale(columns);
  auto sample = [&](std::size_t i, std::size_t k) {
    if (k < base) return templates[k][i];
    if (k == base) return 1.;
    if (k == base + 1) return double(i % shape.width) - .5 * (shape.width - 1);
    return double(i / shape.width) - .5 * (shape.height - 1);
  };
  for (std::size_t j = 0; j < m; ++j) {
    const auto i = active[j];
    const double sigma = std::sqrt(data.variance[i]);
    b[j] = data.signal[i] / sigma;
    for (std::size_t k = 0; k < columns; ++k)
      a(j, k) = sample(i, k) / sigma;
  }
  if (correlation) {
    detail::allocation(n, n);
    if (correlation->n != n || correlation->a.size() != n * n)
      throw std::invalid_argument("photometry: invalid correlation dimensions");
    Matrix c(m);
    for (std::size_t i = 0; i < m; ++i)
      for (std::size_t j = 0; j <= i; ++j) {
        const double r = (*correlation)(active[i], active[j]);
        const double t = (*correlation)(active[j], active[i]);
        if (!(std::abs(r) <= 1 && std::abs(t - r) <= 1e-12 && (i != j || std::abs(r - 1) <= 1e-12)))
          throw std::invalid_argument("photometry: invalid correlation");
        c(i, j) = c(j, i) = r;
      }
    const auto chol = calx::linalg::cholesky(c);
    if (!chol.positive_definite) throw std::domain_error("photometry: nonpositive noise covariance");
    const auto& l = chol.l;
    for (std::size_t i = 0; i < m; ++i) {
      for (std::size_t j = 0; j < i; ++j) {
        b[i] -= l(i, j) * b[j];
        for (std::size_t k = 0; k < columns; ++k)
          a(i, k) -= l(i, j) * a(j, k);
      }
      b[i] /= l(i, i);
      for (std::size_t k = 0; k < columns; ++k)
        a(i, k) /= l(i, i);
    }
  }
  detail::check(b, m);
  for (std::size_t k = 0; k < columns; ++k) {
    for (std::size_t i = 0; i < m; ++i)
      scale[k] = std::hypot(scale[k], a(i, k));
    if (!(scale[k] > 0 && std::isfinite(scale[k]))) throw std::domain_error("photometry: unsupported profile");
    for (std::size_t i = 0; i < m; ++i)
      a(i, k) /= scale[k];
  }
  const auto factor = calx::linalg::qr(std::move(a), true, rank_tolerance);
  if (factor.rank != columns) throw std::domain_error("photometry: indistinguishable scene components");
  auto values = calx::linalg::least_squares(factor, b);
  auto covariance = calx::linalg::normal_inverse(factor);
  for (std::size_t i = 0; i < columns; ++i) {
    values[i] /= scale[i];
    for (std::size_t j = 0; j < columns; ++j)
      covariance(i, j) = covariance(i, j) / scale[i] / scale[j];
    detail::positive(covariance(i, i));
  }
  detail::check(values, columns);
  detail::check(covariance.a, columns * columns);
  const auto projected = calx::linalg::apply_qt(factor, b);
  double chi2 = 0;
  for (std::size_t j = columns; j < m; ++j)
    chi2 += projected[j] * projected[j];
  Image residual(n, missing);
  for (auto i : active) {
    residual[i] = data.signal[i];
    for (std::size_t k = 0; k < columns; ++k)
      residual[i] -= sample(i, k) * values[k];
    if (!std::isfinite(residual[i])) throw std::overflow_error("photometry: invalid residual");
  }
  if (!std::isfinite(chi2)) throw std::overflow_error("photometry: invalid chi squared");
  return {{std::move(values), std::move(covariance)}, std::move(residual), m, m - columns, chi2};
}

} // namespace astronomy::photometry
