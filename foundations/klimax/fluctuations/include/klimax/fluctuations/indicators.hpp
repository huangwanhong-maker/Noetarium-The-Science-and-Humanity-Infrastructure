// Quadratic indicators on joint records. See fluctuations/indicators.md
// for the Gaussian assumption, centering, units and repeated eigenspaces.
#pragma once

#include "stationary.hpp"

namespace klimax::fluctuations {

namespace detail {
inline void quadratic_shape(const Matrix& a, std::size_t n) {
  check(a, n);
  if (!n) throw std::invalid_argument("fluctuations: empty form");
  const double scale = finite(calx::linalg::norm1(a));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < i; ++j)
      if (std::abs(a(i, j) - a(j, i)) > 128 * n * std::numeric_limits<double>::epsilon() * scale)
        throw std::invalid_argument("fluctuations: indicator must be symmetric");
}
inline double inner(const Vector& x, const Vector& y) {
  return finite(std::inner_product(x.begin(), x.end(), y.begin(), 0.));
}

// Scaled eigenvector square root factor, also for singular laws.
inline Matrix root_factor(const Matrix& covariance) {
  Matrix unit = symmetric(covariance);
  const double scale = finite(calx::linalg::norm1(unit));
  if (scale == 0) return unit;
  for (double& x : unit.a)
    x /= scale;
  auto [e, u] = calx::linalg::symmetric_eigen(unit);
  for (std::size_t j = 0; j < unit.n; ++j) {
    if (!(e[j] >= -128.0 * unit.n * std::numeric_limits<double>::epsilon()))
      throw std::invalid_argument("fluctuations: invalid joint covariance");
    double f = std::sqrt(std::max(0., e[j])) * std::sqrt(scale);
    for (std::size_t i = 0; i < unit.n; ++i)
      u(i, j) = finite(u(i, j) * f);
  }
  return u;
}
} // namespace detail

// Population variance about a weighted snapshot mean. A zero
// weight removes a site. Build by pair differences to retain small weights.
inline Matrix dispersion_form(std::span<const double> weights) {
  const auto n = weights.size();
  detail::check(weights, n);
  double scale = 0;
  for (double x : weights) {
    if (x < 0) throw std::invalid_argument("fluctuations: negative weight");
    scale = std::max(scale, x);
  }
  if (scale == 0) throw std::invalid_argument("fluctuations: no positive weights");
  detail::product(n, n);
  double total = 0;
  for (double x : weights)
    total += x / scale;
  Matrix a(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < i; ++j) {
      double w = (weights[i] / scale / total) * (weights[j] / scale / total);
      a(i, j) = a(j, i) = -w;
      a(i, i) += w;
      a(j, j) += w;
    }
  return a;
}

// Power per site in the modes [begin,end). Include entire eigenspaces.
inline Matrix band_form(const Graph& graph, std::size_t begin, std::size_t end) {
  const auto n = graph.size();
  if (begin >= end || end > n) throw std::invalid_argument("fluctuations: invalid mode band");
  const auto& lambda = graph.eigenvalues();
  const double tol = 64 * n * std::numeric_limits<double>::epsilon() * lambda.back();
  for (auto k : {begin, end})
    if (k && k < n && lambda[k] - lambda[k - 1] <= tol)
      throw std::invalid_argument("fluctuations: unresolved mode boundary");
  Matrix a(n);
  const auto& u = graph.basis();
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      for (std::size_t k = begin; k < end; ++k)
        a(i, j) += u(i, k) * u(j, k);
      a(i, j) = a(j, i) = a(i, j) / n;
    }
  return a;
}

// Arithmetic average of x[t]^T A x[t+lag]. Input record is ordered
// by snapshot first, then site. No circular wrapping or pair imputation.
inline Matrix panel_form(const Matrix& form, std::size_t count, std::size_t lag = 0) {
  detail::quadratic_shape(form, form.n);
  if (lag >= count) throw std::invalid_argument("fluctuations: no snapshot pairs");
  const auto n = form.n, m = detail::product(n, count);
  detail::product(m, m);
  Matrix a(m);
  for (std::size_t t = 0; t < count - lag; ++t)
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) {
        double x = std::midpoint(form(i, j), form(j, i)) / (count - lag);
        const auto p = t * n + i, q = (t + lag) * n + j;
        if (lag) x *= .5;
        a(p, q) = a(q, p) = x;
      }
  return a;
}

inline double quadratic(const Matrix& form, std::span<const double> record) {
  detail::quadratic_shape(form, form.n);
  detail::check(record, form.n);
  const auto v = calx::linalg::multiply(form, record);
  return detail::finite(std::inner_product(record.begin(), record.end(), v.begin(), 0.));
}

struct Contributions {
  double background = 0;        // fixed mean field projected by the indicator
  double process = 0;           // zero-mean fluctuations
  double error = 0;             // expected contribution of reporting errors
  double expectation = 0;       // sum of the above
  double third = 0, fourth = 0; // third and fourth cumulants
};

struct JointIndicators {
  std::vector<Contributions> terms;
  Matrix covariance; // includes the sampling variation due to reporting errors
};

// X = mean + F z, z standard normal. Each centered form is the sum of
// z^T H z - tr(H) and 2 b^T z, where H=F^T A F and b=F^T A mean.
inline JointIndicators indicators(std::span<const Matrix> forms, std::span<const double> mean, const Matrix& process,
                                  const Matrix& error) {
  const auto n = mean.size(), r = forms.size();
  if (!n || !r) throw std::invalid_argument("fluctuations: empty record or list");
  detail::check(mean, n);
  detail::covariance_matrix(process, n);
  detail::covariance_matrix(error, n);
  detail::product(r, r);
  const auto f = detail::root_factor(process + error), ft = detail::transpose(f);
  JointIndicators out{std::vector<Contributions>(r), Matrix(r)};
  std::vector<Matrix> h;
  std::vector<Vector> b;
  for (std::size_t i = 0; i < r; ++i) {
    detail::quadratic_shape(forms[i], n);
    const auto a = detail::symmetric(forms[i]);
    auto& x = out.terms[i];
    x.background = quadratic(a, mean);
    x.process = detail::inner(a.a, process.a);
    x.error = detail::inner(a.a, error.a);
    x.expectation = detail::finite(x.background + x.process + x.error);
    h.push_back(detail::symmetric(ft * a * f));
    b.push_back(calx::linalg::multiply(ft, calx::linalg::multiply(a, mean)));
    const auto h2 = h.back() * h.back();
    const auto hb = calx::linalg::multiply(h.back(), b.back());
    x.third = detail::finite(8 * detail::inner(h.back().a, h2.a) + 24 * detail::inner(b.back(), hb));
    x.fourth = detail::finite(48 * detail::inner(h2.a, h2.a) + 192 * detail::inner(hb, hb));
    for (std::size_t j = 0; j <= i; ++j)
      out.covariance(i, j) = out.covariance(j, i) =
          detail::finite(2 * detail::inner(h[i].a, h[j].a) + 4 * detail::inner(b[i], b[j]));
  }
  return out;
}
} // namespace klimax::fluctuations
