// Fixed source profiles. For a single sample, project the nonnegative
// weighted-residual ellipsoid onto any nonnegative concentration target.
#pragma once

#include "observations.hpp"
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>
#include <optional>

namespace air_quality::receptor {
using calx::linalg::Matrix;

struct Estimate {
  Values contributions;
  double q;
  std::size_t rank; // numerical rank of observed, whitened source signatures
};

struct Endpoint {
  double value;
  Values contributions;
};

struct Range {
  Endpoint lower;
  std::optional<Endpoint> upper; // absent if an unobserved source can raise the target without bound
};

class Mixture {
  detail::Design d_;
  Values x_;
  long double minimum_;
  static detail::Design diagonal(const Rectangular& f, const Panel& panel, std::size_t i) {
    detail::profiles(f);
    if (f.cols != panel.species()) throw std::invalid_argument("receptor: profile species mismatch");
    std::size_t n = 0;
    for (std::size_t j = 0; j < f.cols; ++j)
      n += panel.has(i, j);
    Rectangular a(n, f.rows);
    Values y;
    for (std::size_t j = 0; j < f.cols; ++j)
      if (panel.has(i, j)) {
        const auto u = panel.uncertainty()(i, j);
        for (std::size_t k = 0; k < f.rows; ++k)
          a(y.size(), k) = detail::finite(f(k, j) / u);
        y.push_back(detail::finite(panel.concentration()(i, j) / u));
      }
    return {std::move(a), std::move(y)};
  }
  static detail::Design correlated(const Rectangular& f, Values y, const Matrix& c) {
    detail::profiles(f);
    if (f.cols != y.size() || c.n != f.cols || c.n > c.a.max_size() / c.n || c.a.size() != c.n * c.n)
      throw std::invalid_argument("receptor: invalid covariance dimensions");
    for (std::size_t i = 0; i < c.n; ++i) {
      if (!std::isfinite(y[i])) throw std::invalid_argument("receptor: invalid observation");
      for (std::size_t j = 0; j < c.n; ++j)
        if (!std::isfinite(c(i, j)) || c(i, j) != c(j, i))
          throw std::invalid_argument("receptor: covariance must be finite and symmetric");
    }
    const auto decomposition = calx::linalg::cholesky(c);
    if (!decomposition.positive_definite) throw std::invalid_argument("receptor: covariance must be positive definite");
    const auto& l = decomposition.l;
    auto a = f.transpose();
    for (std::size_t i = 0; i < c.n; ++i) {
      for (std::size_t j = 0; j < i; ++j) {
        y[i] -= l(i, j) * y[j];
        for (std::size_t k = 0; k < f.rows; ++k)
          a(i, k) -= l(i, j) * a(j, k);
      }
      y[i] = detail::finite(y[i] / l(i, i));
      for (std::size_t k = 0; k < f.rows; ++k)
        a(i, k) = detail::finite(a(i, k) / l(i, i));
    }
    return {std::move(a), std::move(y)};
  }
  explicit Mixture(detail::Design design) : d_(std::move(design)), x_(d_.solve()), minimum_(d_.squared(x_)) {}

public:
  // f is source by species. A missing tracer is removed before whitening.
  Mixture(const Rectangular& f, const Panel& panel, std::size_t sample) : Mixture(diagonal(f, panel, sample)) {}
  // Supply only observed species and their marginal covariance.
  Mixture(const Rectangular& f, Values sample, const Matrix& covariance)
      : Mixture(correlated(f, std::move(sample), covariance)) {}
  Estimate fit() const {
    return {d_.physical(x_), detail::finite(minimum_ * d_.size * d_.size), calx::linalg::qr(d_.a).rank};
  }

  // Attainable linear targets over all x>=0 with Q(x)<=min Q+extra_q.
  // Enumerate independent supports. A dependent support can move along a
  // null vector to a boundary without worsening a linear objective.
  Range support(View target, double extra_q) const {
    const auto n = d_.a.cols;
    if (n > 12 || target.size() != n || !(extra_q >= 0 && std::isfinite(extra_q)))
      throw std::invalid_argument("receptor: support requires <=12 sources, aligned target and nonnegative Q increment");
    detail::nonnegative(target);
    const auto endpoint = [&](View z) {
      auto x = d_.physical(z);
      long double v = 0;
      for (std::size_t k = 0; k < n; ++k)
        v += static_cast<long double>(x[k]) * target[k];
      return Endpoint{detail::finite(v), std::move(x)};
    };
    Range result{endpoint(x_), endpoint(x_)};
    for (std::size_t k = 0; k < n; ++k)
      if (!d_.scale[k] && target[k]) result.upper.reset();
    const long double budget = minimum_ + static_cast<long double>(extra_q) / d_.size / d_.size;
    const auto consider = [&](Values z) {
      for (double& x : z) {
        if (x < -1e-11) return;
        if (x < 0) x = 0;
      }
      const auto q = d_.squared(z);
      if (q > budget + 5e-11L * (1 + budget)) throw std::runtime_error("receptor: unstable support witness");
      const auto candidate = endpoint(z);
      if (candidate.value < result.lower.value) result.lower = candidate;
      if (result.upper && candidate.value > result.upper->value) result.upper = candidate;
    };
    if (d_.squared(Values(n)) <= budget) consider(Values(n));
    for (std::size_t bits = 1; bits < (std::size_t{1} << n); ++bits) {
      std::vector<std::size_t> idx;
      for (std::size_t k = 0; k < n; ++k)
        if (bits & (std::size_t{1} << k)) idx.push_back(k);
      const auto p = idx.size();
      if (p > d_.a.rows) continue;
      Rectangular sub(d_.a.rows, p);
      for (std::size_t i = 0; i < sub.rows; ++i)
        for (std::size_t j = 0; j < p; ++j)
          sub(i, j) = d_.a(i, idx[j]);
      const auto qr = calx::linalg::qr(std::move(sub));
      if (qr.rank < p) continue;
      const auto center = calx::linalg::least_squares(qr, d_.y);
      Values z(n), c(p);
      for (std::size_t j = 0; j < p; ++j) {
        z[idx[j]] = center[j];
        const auto k = idx[qr.permutation[j]];
        c[j] = detail::finite(target[k] / d_.scale[k]);
      }
      const auto q = d_.squared(z);
      const auto tol = 1e-13L * (std::sqrt(budget) + budget + 1e-13L);
      if (q > budget + tol) continue;
      const auto radius = std::sqrt(std::max(0.L, budget - q));
      const auto r = calx::linalg::r_factor(qr);
      auto direction = calx::linalg::solve_upper_transpose(r, c);
      const double norm = detail::norm(direction);
      // A constant target attains its value at the constrained minimum,
      // whose support is a subface if this center lies outside the orthant.
      if (!norm || !radius) {
        consider(z);
        continue;
      }
      for (double& value : direction)
        value /= norm;
      const auto move = calx::linalg::solve_upper(r, direction);
      for (int sign : {-1, 1}) {
        auto point = z;
        for (std::size_t j = 0; j < p; ++j) {
          const auto k = idx[qr.permutation[j]];
          point[k] = detail::finite(z[k] + sign * radius * move[j]);
        }
        consider(point);
      }
    }
    return result;
  }
};
} // namespace air_quality::receptor
