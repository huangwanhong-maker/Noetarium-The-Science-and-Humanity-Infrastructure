// Separable weighted least squares. Profile out a separate signed spectrum
// at each probe coordinate, retaining the shared kinetic and IRF parameters.
#pragma once
#include <chemistry/transients/response.hpp>
#include <calx/linalg/qr.hpp>

namespace chemistry::transients {
using calx::linalg::Matrix;
using calx::linalg::Rectangular;

struct Band {
  double coordinate;
  std::vector<double> amplitudes;
  Matrix conditional;   // conditional coefficient covariance at unit noise scale
  Rectangular coupling; // design pseudoinverse times fixed-amplitude sensitivity
  double triangular_condition;
};
struct Projection {
  Model model;
  std::vector<Band> bands;
  std::vector<double> residual; // (predicted - measured) / sd, trace by trace
  Rectangular jacobian;         // exact residual derivative, including refit of linear amplitudes
  Rectangular sensitivity;      // fixed-amplitude derivative projected off linear nuisance space
  double sum_squares = 0;
  std::vector<double> direct_norms; // before projecting out linear amplitudes
};
namespace detail {
inline double condition(const Matrix& r) {
  auto norm = [](const Matrix& m) {
    double best = 0;
    for (std::size_t i = 0; i < m.n; ++i) {
      double sum = 0;
      for (std::size_t j = i; j < m.n; ++j)
        sum += std::abs(m(i, j));
      best = std::max(sum, best);
    }
    return best;
  };
  return norm(r) * norm(calx::linalg::upper_inverse(r));
}
template <class F> inline void derivatives(const Model& model, double x, std::span<const Response> basis, F add) {
  auto n = model.lifetimes.size();
  for (std::size_t j = 0; j < basis.size(); ++j) {
    if (j < n) add(j, j, basis[j].d_log_tau);
    add(j, n, basis[j].d_log_sigma);
    double power = 1;
    for (std::size_t k = 0; k < model.zero.size(); ++k) {
      add(j, n + 1 + k, finite(power * basis[j].d_zero));
      power *= x;
    }
  }
}
inline void append(Projection& out, const Trace& trace, double tolerance) {
  const auto& model = out.model;
  const auto m = model.columns(), n = trace.points.size(), p = model.parameters();
  const auto start = out.residual.size();
  const auto zero = center(model, trace.coordinate);
  Rectangular design(n, m);
  std::vector<double> y(n);
  std::vector<Response> values(n * m);
  auto row = [&](std::size_t i) { return std::span<Response>(values).subspan(m * i, m); };
  for (std::size_t i = 0; i < n; ++i) {
    auto [time, signal, sd] = trace.points[i];
    require(std::isfinite(signal) && positive(sd), "transient: invalid reading or deviation");
    basis(row(i), model, time, zero);
    for (std::size_t j = 0; j < m; ++j)
      design(i, j) = finite(row(i)[j].value / sd);
    y[i] = finite(signal / sd);
  }
  auto factor = calx::linalg::qr(design, true, tolerance);
  if (factor.rank != m) throw std::domain_error("transient: linearly dependent response columns");
  auto r = calx::linalg::r_factor(factor);
  auto c = calx::linalg::least_squares(factor, y);
  auto estimate = calx::linalg::multiply(design, c);
  Rectangular direct(n, p), adjoint(m, p), coupling(m, p);
  for (std::size_t i = 0; i < n; ++i) {
    const auto residual = finite(estimate[i] - y[i]);
    out.residual.push_back(residual);
    out.sum_squares = finite(out.sum_squares + residual * residual);
    derivatives(model, trace.coordinate, row(i), [&](auto j, auto k, double d) {
      d /= trace.points[i].sd;
      direct(i, k) += d * c[j];
      adjoint(j, k) += d * residual;
    });
  }
  // AP=QR with thin Q. For each parameter, u=(dA)c and v=(dA)^T r.
  // dr=(I-QQ^T)u - Q R^{-T} P^T v. Only the first term belongs in
  // the Schur complement of the full joint Gauss-Newton information.
  for (std::size_t k = 0; k < p; ++k) {
    auto b = calx::linalg::apply_qt(factor, direct.column(k));
    for (double z : b)
      out.direct_norms[k] = finite(std::hypot(out.direct_norms[k], z));
    auto a = calx::linalg::solve_upper(r, std::span<const double>(b).first(m));
    std::vector<double> v(m);
    for (std::size_t j = 0; j < m; ++j) {
      coupling(factor.permutation[j], k) = finite(a[j]);
      v[j] = adjoint(factor.permutation[j], k);
      b[j] = 0;
    }
    auto projected = calx::linalg::apply_q(factor, b);
    auto correction = calx::linalg::solve_upper_transpose(r, v);
    for (std::size_t j = 0; j < m; ++j)
      b[j] = -correction[j];
    auto exact = calx::linalg::apply_q(factor, b);
    for (std::size_t i = 0; i < n; ++i) {
      out.sensitivity(start + i, k) = finite(projected[i]);
      out.jacobian(start + i, k) = finite(exact[i]);
    }
  }
  auto conditional = calx::linalg::normal_inverse(factor);
  for (double value : conditional.a)
    finite(value);
  out.bands.push_back({trace.coordinate, std::move(c), std::move(conditional), std::move(coupling), finite(condition(r))});
}
} // namespace detail

// Nonlinear columns: log lifetimes in input order, log response width,
// then absolute time-zero polynomial coefficients in ascending order.
inline Projection project(std::span<const Trace> traces, const Model& model, double tolerance = 1e-11) {
  detail::validate(model);
  detail::require(!traces.empty() && tolerance > 0 && tolerance < 1, "transient: bad projection design");
  std::size_t rows = 0;
  for (auto& x : traces) {
    detail::require(x.points.size() >= model.columns(), "transient: too few points in a trace");
    rows += x.points.size();
  }
  Projection out{model,
                 {},
                 {},
                 Rectangular(rows, model.parameters()),
                 Rectangular(rows, model.parameters()),
                 0,
                 std::vector<double>(model.parameters())};
  out.residual.reserve(rows);
  for (auto& x : traces)
    detail::append(out, x, tolerance);
  return out;
}
} // namespace chemistry::transients
