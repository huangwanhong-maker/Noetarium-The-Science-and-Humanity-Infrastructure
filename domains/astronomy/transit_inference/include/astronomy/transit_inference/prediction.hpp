// Score fresh observations under a local Gaussian approximation to a
// fitted planet. This includes the covariance between period and epoch.
#pragma once
#include "fit.hpp"
#include <calx/linalg/cholesky.hpp>

namespace astronomy::transit_inference {

struct Predictive {
  std::size_t dimensions;
  double conditional_chi2, chi2, log_det_ratio;
  Vector shift; // diagnostic linear update in the fitted parameter order
};

// For projected whitened residual r and derivative J, integrate
// r + J*delta with delta ~ N(0,C). A QR of [J L; I] for C=L L'
// yields both the quadratic form with covariance I+J C J' and its
// log determinant. No dense observation covariance is constructed.
inline Predictive predictive(const Likelihood& test, const Fit& fitted, std::size_t order = 8, double fraction = .02) {
  const auto k = fitted.bounds.size(), m = test.residual_count();
  if (!(fraction > 0 && fraction <= 1) || !fitted.covariance || fitted.covariance->n != k ||
      fitted.covariance->a.size() != k * k || !fitted.converged || fitted.near_boundary || fitted.rank != k)
    throw std::invalid_argument("transit inference: require an interior identified solution with covariance");
  auto residual = [&](const Planet& p) { return test.project(test.signal(p, order)); };
  auto r = residual(fitted.planet);
  const double score = std::inner_product(r.begin(), r.end(), r.begin(), 0.);
  if (!k) return {m, score, score, 0, {}};
  const auto factor = calx::linalg::cholesky(*fitted.covariance);
  if (!factor.positive_definite) throw std::domain_error("transit inference: non-positive parameter covariance");
  Rectangular augmented(m + k, k);
  for (std::size_t i = 0; i < k; ++i) {
    const auto& b = fitted.bounds[i];
    if (!b.field) throw std::invalid_argument("transit inference: unknown field");
    auto p = fitted.planet;
    const double center = p.*(b.field);
    const double gap = std::min(center - b.lower, b.upper - center);
    const double step = std::min(fraction * std::sqrt((*fitted.covariance)(i, i)), .5 * gap);
    if (!(step > 0 && center + step > center && center - step < center))
      throw std::domain_error("transit inference: predictive step unresolved");
    p.*(b.field) = center + step;
    auto plus = residual(p);
    p.*(b.field) = center - step;
    auto minus = residual(p);
    for (std::size_t j = 0; j < m; ++j) {
      const double derivative = (plus[j] - minus[j]) / ((center + step) - (center - step));
      for (std::size_t l = 0; l <= i; ++l)
        augmented(j, l) += derivative * factor.l(i, l);
    }
    augmented(m + i, i) = 1;
  }
  auto qr = calx::linalg::qr(std::move(augmented), true);
  if (qr.rank != k) throw std::domain_error("transit inference: ill-conditioned predictive covariance");
  double logdet = 0;
  for (std::size_t i = 0; i < k; ++i)
    logdet += 2 * std::log(std::abs(qr.factors(i, i)));
  for (auto& v : r)
    v = -v;
  r.resize(m + k);
  const auto qt = calx::linalg::apply_qt(qr, r);
  double chi2 = 0;
  for (std::size_t i = k; i < m + k; ++i)
    chi2 += qt[i] * qt[i];
  auto delta = calx::linalg::multiply(factor.l, calx::linalg::least_squares(qr, r));
  return {m, score, chi2, logdet, std::move(delta)};
}
} // namespace astronomy::transit_inference
