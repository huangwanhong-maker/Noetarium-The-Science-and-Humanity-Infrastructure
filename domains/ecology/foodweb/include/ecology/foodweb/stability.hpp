// Local ecological responses to small additive perturbations, in the
// coordinates of a supplied continuous-time community matrix.
#pragma once

#include <ecology/foodweb/network.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <calx/linalg/expm.hpp>
#include <calx/linalg/riccati.hpp>

#include <complex>
#include <optional>
#include <utility>

namespace ecology::foodweb {

enum class Regime { stable, unresolved, unstable };

struct Stability {
  std::vector<std::complex<double>> spectrum;
  double abscissa = 0, reactivity = 0;
  Vector fastest_direction; // unit pulse with greatest initial log norm derivative
  Regime regime = Regime::unresolved;
  std::optional<double> return_time; // asymptotic e-folding time if stable
};

namespace detail {
inline double scale_of(const Matrix& m) {
  double scale = 0;
  for (double x : m.a)
    scale = std::max(scale, std::abs(x));
  return scale;
}

inline Vector leading(const calx::linalg::SymmetricEigen& e) {
  Vector v(e.values.size());
  for (std::size_t i = 0; i < v.size(); ++i)
    v[i] = checked(e.vectors(i, v.size() - 1));
  return v;
}

inline Matrix symmetric_part(Matrix m) {
  for (std::size_t i = 0; i < m.n; ++i)
    for (std::size_t j = 0; j < i; ++j)
      m(i, j) = m(j, i) = .5 * m(i, j) + .5 * m(j, i);
  return m;
}

inline void require_stable(Regime regime) {
  require(regime == Regime::stable, "foodweb: requires a resolved stable community");
}
} // namespace detail

inline Stability stability(const Matrix& J, double relative_tolerance = 1e-10) {
  using namespace detail;
  validate(J, true);
  require(std::isfinite(relative_tolerance) && relative_tolerance >= 0 && relative_tolerance < 1,
          "foodweb: invalid spectral tolerance");
  const auto scale = scale_of(J);
  auto a = J;
  if (scale > 0)
    for (double& v : a.a)
      v /= scale;
  Stability s;
  s.spectrum = calx::linalg::eigenvalues(a);
  s.abscissa = -std::numeric_limits<double>::infinity();
  for (auto& z : s.spectrum) {
    z *= scale;
    s.abscissa = std::max(s.abscissa, checked(z.real()));
    checked(z.imag());
  }
  const auto h = calx::linalg::symmetric_eigen(symmetric_part(a));
  s.reactivity = checked(h.values.back() * scale);
  s.fastest_direction = leading(h);
  if (s.abscissa < -relative_tolerance * scale) {
    s.regime = Regime::stable;
    s.return_time = checked(-1 / s.abscissa);
  } else if (s.abscissa > relative_tolerance * scale)
    s.regime = Regime::unstable;
  return s;
}

struct Gain {
  Matrix propagator;
  Vector pulse, response;   // a maximizing unit direction and its response
  double amplification = 0; // norm of the largest response at this time
};

inline Gain pulse_gain(const Matrix& J, double time) {
  using namespace detail;
  validate(J, true);
  require(std::isfinite(time) && time >= 0, "foodweb: invalid horizon");
  const auto a = time * J;
  checked(calx::linalg::norm1(a));
  Gain g;
  g.propagator = checked_matrix(calx::linalg::expm(a));
  auto scaled = g.propagator;
  const auto scale = scale_of(scaled);
  if (scale > 0)
    for (auto& v : scaled.a)
      v /= scale;
  const auto eig = calx::linalg::symmetric_eigen(calx::linalg::transpose(scaled) * scaled);
  g.pulse = leading(eig);
  g.response = calx::linalg::multiply(g.propagator, g.pulse);
  g.amplification = checked(scale * std::sqrt(std::max(0., eig.values.back())));
  return g;
}

// Solve dx/dt = Jx + forcing exactly for the linearized system, to
// matrix exponential accuracy. The augmented form permits singular J.
inline Vector response(const Matrix& J, const Vector& initial, const Vector& forcing, double time) {
  using namespace detail;
  validate(J, true);
  const auto n = J.n;
  validate(initial, n, true);
  validate(forcing, n, true);
  require(std::isfinite(time) && time >= 0, "foodweb: invalid response horizon");
  Matrix a(n + 1);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j)
      a(i, j) = time * J(i, j);
    a(i, n) = time * forcing[i];
  }
  checked(calx::linalg::norm1(a));
  auto u = initial;
  u.push_back(1);
  auto out = calx::linalg::multiply(calx::linalg::expm(a), u);
  out.pop_back();
  for (double x : out)
    checked(x);
  return out;
}

// Long-run additive press effect. A per-capita growth intervention must
// first be converted into a biomass flux at the reference state.
inline Matrix press(const Matrix& J) {
  detail::require_stable(stability(J).regime);
  return detail::checked_matrix((-1.) * calx::linalg::inverse(J));
}

struct Variability {
  Matrix covariance;               // stationary covariance under supplied white noise
  double total_variance = 0;       // sum of individual variances, trace(C)
  double aggregate_variance = 0;   // variance of the sum, 1^T C 1
  std::optional<double> synchrony; // aggregate variance / (sum of individual SDs)^2
  double worst_per_unit = 0;       // max trace(C) over PSD forcing with trace 1
  Vector worst_direction;
  double residual = 0; // largest relative Lyapunov residual, including the adjoint
};

namespace detail {
inline Matrix covariance_matrix(Matrix q) {
  const auto scale = scale_of(q);
  for (std::size_t i = 0; i < q.n; ++i)
    for (std::size_t j = 0; j < i; ++j)
      require(std::abs(q(i, j) - q(j, i)) <= 1e-11 * scale, "foodweb: asymmetric noise covariance");
  q = symmetric_part(std::move(q));
  require(calx::linalg::symmetric_eigen(q).values.front() >= -1e-11 * scale,
          "foodweb: noise covariance must be positive semidefinite");
  return q;
}
inline Matrix lyapunov_checked(const Matrix& a, const Matrix& q, double& error) {
  using namespace calx::linalg;
  if (scale_of(q) == 0) return Matrix(q.n);
  auto p = symmetric_part(checked_matrix(lyapunov(a, q)));
  const auto r = transpose(a) * p + p * a + q;
  const auto scale = checked(2 * norm1(a) * norm1(p) + norm1(q));
  error = std::max(error, checked(norm1(r) / scale));
  if (error > 1e-8 || symmetric_eigen(p).values.front() < -1e-9 * scale_of(p))
    throw std::runtime_error("foodweb: unresolved stationary covariance");
  return p;
}
} // namespace detail

// Q is covariance per unit time in the same coordinates as J. The
// covariance solves J C + C J^T + Q = 0. The trace sensitivity P solves
// J^T P + P J + I = 0. Thus tr(C) = tr(P Q).
inline Variability variability(const Matrix& J, const Matrix& Q) {
  using namespace detail;
  validate(Q, true);
  require(J.n == Q.n, "foodweb: noise dimensions");
  require_stable(stability(J).regime);
  const auto q = covariance_matrix(Q);
  Variability v;
  v.covariance = lyapunov_checked(calx::linalg::transpose(J), q, v.residual);
  double sum_sd = 0;
  for (std::size_t i = 0; i < J.n; ++i) {
    const auto variance = std::max(0., v.covariance(i, i));
    v.total_variance += variance;
    sum_sd += std::sqrt(variance);
  }
  checked(v.total_variance);
  v.aggregate_variance = std::max(0., total(v.covariance.a));
  if (sum_sd > 0) v.synchrony = std::clamp(v.aggregate_variance / sum_sd / sum_sd, 0., 1.);
  const auto adjoint = lyapunov_checked(J, Matrix::identity(J.n), v.residual);
  const auto eig = calx::linalg::symmetric_eigen(adjoint);
  v.worst_per_unit = checked(eig.values.back());
  v.worst_direction = leading(eig);
  return v;
}
} // namespace ecology::foodweb
