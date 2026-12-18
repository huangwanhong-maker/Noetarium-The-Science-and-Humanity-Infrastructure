// Compare known Gaussian covariance laws on a common error-contrast
// space. See fluctuations/indicators.md for normalization and interpretation.
#pragma once

#include "stationary.hpp"
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>

namespace klimax::fluctuations {

namespace detail {
using calx::linalg::Rectangular;
inline Rectangular contrasts(std::size_t n, const std::vector<Vector>& columns) {
  const auto p = columns.size();
  if (p >= n) throw std::invalid_argument("fluctuations: no residual dimension");
  Rectangular design(n, p);
  for (std::size_t j = 0; j < p; ++j) {
    check(columns[j], n);
    double scale = 0;
    for (double x : columns[j])
      scale = std::max(scale, std::abs(x));
    if (!scale) throw std::invalid_argument("fluctuations: null mean template");
    for (std::size_t i = 0; i < n; ++i)
      design(i, j) = columns[j][i] / scale;
  }
  const auto f = calx::linalg::qr(std::move(design), true, 128 * n * std::numeric_limits<double>::epsilon());
  if (f.rank != p) throw std::invalid_argument("fluctuations: dependent mean templates");
  Rectangular z(n, n - p);
  Vector e(n);
  for (std::size_t j = p; j < n; ++j) {
    e[j] = 1;
    const auto q = calx::linalg::apply_q(f, e);
    for (std::size_t i = 0; i < n; ++i)
      z(i, j - p) = q[i];
    e[j] = 0;
  }
  return z;
}

// Apply a left solve L^-1 X with lower triangular L.
inline Matrix forward(const Matrix& l, Matrix x) {
  for (std::size_t i = 0; i < l.n; ++i)
    for (std::size_t j = 0; j < l.n; ++j) {
      for (std::size_t k = 0; k < i; ++k)
        x(i, j) -= l(i, k) * x(k, j);
      x(i, j) = finite(x(i, j) / l(i, i));
    }
  return x;
}
inline Matrix restriction(const Rectangular& z, const Matrix& a) {
  return symmetric(calx::linalg::to_square(z.transpose() * Rectangular::from_square(a) * z));
}
inline Matrix resolved_cholesky(const Matrix& a, const Matrix& original) {
  auto factor = calx::linalg::cholesky(a);
  if (!factor.positive_definite) throw std::domain_error("fluctuations: singular residual covariance");
  const double tol = std::sqrt(128 * original.n * std::numeric_limits<double>::epsilon() * calx::linalg::norm1(original));
  for (std::size_t k = 0; k < a.n; ++k)
    if (!(factor.l(k, k) > tol)) throw std::domain_error("fluctuations: unresolved residual pivot");
  return std::move(factor.l);
}
// d - log(1+d), also when d is close to zero.
inline double entropy(double ratio) {
  const double d = ratio - 1;
  if (std::abs(d) < 1.e-4) return .5 * d * d * (.5 - d * (1. / 3. - d * (.25 - d * .2)));
  return .5 * (d - std::log(ratio));
}
} // namespace detail

struct Contrast {
  Vector weights;
  double ratio; // alternative variance, with unit variance under the reference
};

struct Separation {
  double divergence = 0;  // E_true [log p_true / p_other], in nats
  double variance = 0;    // variance of the same log likelihood ratio
  double other_scale = 0; // multiplier for the competing covariance minimizing KL
  double minimum = 0;     // divergence after this rescaling
};

struct Evidence {
  Vector projections;
  double reference_sum = 0, alternative_sum = 0; // squared Mahalanobis radii
  double log_ratio = 0;                          // log p_alternative - log p_reference
};

// One unknown positive scaling of the ENTIRE covariance for each hypothesis.
// Includes any reporting noise. A vanishing residual has no variance MLE.
struct ScaledEvidence {
  double reference_scale = 0, alternative_scale = 0, log_ratio = 0;
};

class Comparison {
  std::size_t n_;
  std::vector<Contrast> contrasts_;
  double log_determinant_ratio_ = 0;

  Separation separation(bool alternative) const {
    const auto ratio = [&](const Contrast& c) { return alternative ? c.ratio : 1 / c.ratio; };
    Separation s;
    for (const auto& c : contrasts_) {
      const double r = ratio(c);
      s.divergence += detail::entropy(r);
      s.variance += .5 * (r - 1) * (r - 1);
      s.other_scale += r / contrasts_.size();
    }
    for (const auto& c : contrasts_)
      s.minimum += detail::entropy(ratio(c) / s.other_scale);
    for (double x : {s.divergence, s.variance, s.other_scale, s.minimum})
      detail::finite(x);
    return s;
  }

public:
  // Columns span possible mean vectors in measurement coordinates.
  // Source covariances may be singular along the removed directions.
  Comparison(const Matrix& reference, const Matrix& alternative, const std::vector<Vector>& columns = {})
      : n_(reference.n) {
    detail::covariance_matrix(reference, n_);
    detail::covariance_matrix(alternative, n_);
    auto z = detail::contrasts(n_, columns);
    auto l = detail::resolved_cholesky(detail::restriction(z, reference), reference);
    const Matrix a = detail::restriction(z, alternative);
    detail::resolved_cholesky(a, alternative);
    Matrix h = detail::symmetric(detail::forward(l, detail::transpose(detail::forward(l, a))));
    const double scale = detail::finite(calx::linalg::norm1(h));
    if (!(scale > 0)) throw std::domain_error("fluctuations: absent relative power");
    for (auto& x : h.a)
      x /= scale;
    auto [e, u] = calx::linalg::symmetric_eigen(h);
    const auto upper = detail::transpose(l);
    for (std::size_t j = 0; j < e.size(); ++j) {
      if (!(e[j] > 128 * n_ * std::numeric_limits<double>::epsilon()))
        throw std::domain_error("fluctuations: unresolved generalized eigenvalue");
      Vector v(e.size());
      for (std::size_t i = 0; i < e.size(); ++i)
        v[i] = u(i, j);
      auto w = calx::linalg::multiply(z, calx::linalg::solve_upper(upper, v));
      const double r = detail::finite(e[j] * scale);
      if (!(r > 0)) throw std::domain_error("fluctuations: relative variance underflow");
      detail::check(w, n_);
      contrasts_.push_back({std::move(w), r});
      log_determinant_ratio_ += std::log(r);
    }
    detail::finite(log_determinant_ratio_);
  }
  const std::vector<Contrast>& contrasts() const { return contrasts_; }
  Separation under_reference() const { return separation(false); }
  Separation under_alternative() const { return separation(true); }

  Evidence evaluate(std::span<const double> record) const {
    detail::check(record, n_);
    Evidence result;
    result.log_ratio = -.5 * log_determinant_ratio_;
    for (const auto& c : contrasts_) {
      const double x = detail::finite(std::inner_product(c.weights.begin(), c.weights.end(), record.begin(), 0.));
      result.projections.push_back(x);
      result.reference_sum = detail::finite(result.reference_sum + x * x);
      result.alternative_sum = detail::finite(result.alternative_sum + x * x / c.ratio);
      result.log_ratio = detail::finite(result.log_ratio + .5 * ((c.ratio - 1) / c.ratio) * x * x);
    }
    return result;
  }

  ScaledEvidence profile(std::span<const double> record) const {
    const Evidence result = evaluate(record);
    const auto m = contrasts_.size();
    // Reject apparent residuals at the roundoff scale of the projection.
    double absmax = 0;
    for (const auto& c : contrasts_) {
      double mag = 0;
      for (std::size_t i = 0; i < n_; ++i)
        mag += std::abs(record[i] * c.weights[i]);
      absmax = std::max(absmax, mag);
    }
    const double ref = result.reference_sum / m, alt = result.alternative_sum / m;
    if (!(alt > 0 && std::sqrt(ref) > 128 * n_ * std::numeric_limits<double>::epsilon() * absmax))
      throw std::domain_error("fluctuations: unresolved residual scale");
    return {ref, alt, detail::finite(.5 * (m * (std::log(ref) - std::log(alt)) - log_determinant_ratio_))};
  }
};

} // namespace klimax::fluctuations
