// Linear algebra shared by the time network and the viewing-geometry
// problem. Covariances are absolute, with units squared.
#pragma once

#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::deformation {

using Matrix = calx::linalg::Matrix;
using Design = calx::linalg::Rectangular;
using Vector = std::vector<double>;

struct Estimate {
  double value;
  double sd;
};

namespace detail {
inline void size(std::size_t n) {
  if (!n) throw std::invalid_argument("deformation: empty dimension");
  if (n > Vector().max_size() / n) throw std::length_error("deformation: dense matrix too large");
}
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::invalid_argument("deformation: expected a finite number");
  return x;
}
inline double checked(double x) {
  if (!std::isfinite(x)) throw std::range_error("deformation: unrepresentable result");
  return x;
}
inline void verify(const Matrix& c, std::size_t n) {
  size(n);
  if (c.n != n || c.a.size() != n * n) throw std::invalid_argument("deformation: covariance dimensions");
  for (std::size_t i = 0; i < n; i++) {
    if (finite(c(i, i)) < 0) throw std::invalid_argument("deformation: negative variance");
    for (std::size_t j = 0; j < i; j++) {
      const double scale = std::sqrt(c(i, i)) * std::sqrt(c(j, j));
      if (std::abs(finite(c(i, j)) - finite(c(j, i))) > 1e-12 * scale)
        throw std::invalid_argument("deformation: nonsymmetric covariance");
    }
  }
}

// Shared epoch or station errors can be singular. Test the correlation
// matrix so that large variances cannot mask a bad small-variance block.
inline void semidefinite(const Matrix& c, std::size_t n) {
  verify(c, n);
  Matrix scaled(n);
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = 0; j < n; j++) {
      if (c(i, i) == 0 || c(j, j) == 0) {
        if (c(i, j) != 0) throw std::invalid_argument("deformation: zero variance with covariance");
      } else
        scaled(i, j) = checked(c(i, j) / std::sqrt(c(i, i)) / std::sqrt(c(j, j)));
      if (std::abs(scaled(i, j)) > 1 + 1.e-12) throw std::invalid_argument("deformation: impossible correlation");
    }
  if (calx::linalg::symmetric_eigen(scaled).values.front() < -1e-12)
    throw std::invalid_argument("deformation: indefinite covariance");
}

inline double norm(std::span<const double> x) {
  double v = 0;
  for (double a : x)
    v = std::hypot(v, a);
  return checked(v);
}

inline double square(std::span<const double> x) {
  double sum = 0;
  for (double a : x)
    sum += a * a;
  return checked(sum);
}

// Cholesky whitening followed by rank-revealing QR. Retain the orthogonal
// complement to score new hypotheses without re-solving the inverse problem.
class Adjustment {
  Matrix l_;
  calx::linalg::Qr qr_;
  Vector projected_;
  double threshold_;

public:
  Adjustment(Design a, Vector y, const Matrix& c, double threshold = 1e-11) : threshold_(threshold) {
    const auto m = y.size();
    size(a.cols);
    verify(c, m);
    if (!(threshold > 0 && threshold < 1) || a.rows != m || a.a.size() != a.rows * a.cols)
      throw std::invalid_argument("deformation: invalid design or rank tolerance");
    auto chol = calx::linalg::cholesky(c);
    if (!chol.positive_definite) throw std::invalid_argument("deformation: need positive definite errors");
    l_ = std::move(chol.l);
    for (std::size_t i = 0; i < m; i++) {
      finite(y[i]);
      for (std::size_t k = 0; k < i; k++)
        y[i] -= l_(i, k) * y[k];
      y[i] = checked(y[i] / l_(i, i));
      for (std::size_t j = 0; j < a.cols; j++) {
        finite(a(i, j));
        for (std::size_t k = 0; k < i; k++)
          a(i, j) -= l_(i, k) * a(k, j);
        a(i, j) = checked(a(i, j) / l_(i, i));
      }
    }
    qr_ = calx::linalg::qr(std::move(a), true, threshold);
    projected_ = calx::linalg::apply_qt(qr_, y);
    for (double x : projected_)
      checked(x);
  }
  std::size_t rank() const { return qr_.rank; }
  std::size_t count() const { return projected_.size(); }
  std::size_t parameters() const { return qr_.factors.cols; }
  void require_identified() const {
    if (rank() != parameters()) throw std::domain_error("deformation: unresolved model parameters");
  }
  const Matrix& lower() const { return l_; }
  Vector solution() const {
    require_identified();
    const auto pivoted =
        calx::linalg::solve_upper(calx::linalg::r_factor(qr_), std::span<const double>(projected_).first(rank()));
    Vector b(rank());
    for (std::size_t i = 0; i < rank(); i++)
      b[qr_.permutation[i]] = checked(pivoted[i]);
    return b;
  }
  Matrix covariance() const {
    require_identified();
    auto out = calx::linalg::normal_inverse(qr_);
    for (double x : out.a)
      checked(x);
    return out;
  }
  std::span<const double> residual() const { return std::span<const double>(projected_).subspan(rank()); }
  // D = Q_perp^T L^-1 gives D A = 0 and D C D^T = I.
  Design residual_map() const {
    const auto m = count();
    Design d(m - rank(), m);
    Vector unit(m);
    for (std::size_t k = rank(); k < m; k++) {
      unit[k] = 1;
      auto q = calx::linalg::apply_q(qr_, unit);
      unit[k] = 0;
      for (auto j = m; j--;) {
        for (std::size_t i = j + 1; i < m; i++)
          q[j] -= l_(i, j) * q[i];
        d(k - rank(), j) = q[j] = checked(q[j] / l_(j, j));
      }
    }
    return d;
  }

  // For A_w P=QR solve R^T w=P^T a. A contrast outside the
  // observable row space has no estimate, even with noiseless data.
  std::optional<Estimate> contrast(std::span<const double> a) const {
    if (a.size() != parameters()) throw std::invalid_argument("deformation: invalid contrast length");
    for (auto x : a)
      finite(x);
    Vector v(rank());
    for (std::size_t k = 0; k < rank(); k++)
      v[k] = a[qr_.permutation[k]];
    const auto w = calx::linalg::solve_upper_transpose(calx::linalg::r_factor(qr_), v);
    double residual = 0, value = 0;
    for (std::size_t k = rank(); k < a.size(); ++k) {
      double e = a[qr_.permutation[k]];
      for (std::size_t j = 0; j < rank(); j++)
        e -= qr_.factors(j, k) * w[j];
      residual = std::hypot(residual, e);
    }
    if (checked(residual) > threshold_ * norm(a)) return std::nullopt;
    for (std::size_t j = 0; j < rank(); j++)
      value += projected_[j] * w[j];
    return Estimate{checked(value), norm(w)};
  }
};

} // namespace detail

inline Matrix independent(std::span<const double> standard_deviations) {
  detail::size(standard_deviations.size());
  Matrix c(standard_deviations.size());
  for (std::size_t i = 0; i < c.n; i++) {
    const double x = detail::finite(standard_deviations[i]);
    if (!(x > 0 && x * x > 0)) throw std::invalid_argument("deformation: need positive standard deviations");
    c(i, i) = detail::checked(x * x);
  }
  return c;
}

} // namespace geography::deformation
