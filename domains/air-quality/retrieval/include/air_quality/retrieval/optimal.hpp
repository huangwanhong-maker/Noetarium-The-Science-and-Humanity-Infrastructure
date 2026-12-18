// Gaussian optimal estimation of a vertical profile. Solve in prior
// coordinates by pivoted QR of the stacked, noise-whitened Jacobian
// and identity. Diagnostics use the final local linearization.
#pragma once

#include "columns.hpp"
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>

#include <optional>

namespace air_quality::retrieval {
using calx::linalg::Matrix;
using calx::linalg::Rectangular;

struct Sounding {
  Values prior, measured;
  Matrix prior_covariance, error_covariance;
};
struct Forward {
  Values prediction;
  Rectangular jacobian; // measurement rows, state columns
};
struct Resolution {
  Rectangular gain;
  Matrix kernel, noise, smoothing, posterior;
  double degrees = 0., information_nats = 0.;
};
enum class Stop { converged, iterations, line_search };
struct Options {
  std::size_t iterations = 50, halvings = 24;
  double tolerance = 1.e-9; // relative step in prior-standardized coordinates
};
struct Estimate {
  Values state, prediction;
  double measurement_cost = 0., prior_cost = 0.;
  Values objective; // initial and subsequent accepted sums of squares
  Stop stop = Stop::iterations;
  std::optional<Resolution> resolution;
};

namespace detail {
inline std::size_t size(std::size_t a, std::size_t b) {
  require(a && b && a <= std::numeric_limits<std::size_t>::max() / b, "retrieval: invalid matrix size");
  return a * b;
}
inline void dimensions(const Rectangular& a, std::size_t rows, std::size_t cols) {
  require(a.rows == rows && a.cols == cols, "retrieval: inconsistent Jacobian");
  check(a.a, size(rows, cols));
}
inline Matrix factor(const Matrix& m, std::size_t n) {
  require(m.n == n, "retrieval: wrong covariance order");
  check(m.a, size(n, n));
  for (std::size_t i = 0; i < n; ++i) {
    require(positive(m(i, i)), "retrieval: covariance diagonal must be positive");
    for (std::size_t j = 0; j < i; ++j)
      require(std::abs(m(i, j) - m(j, i)) <= 1.e-12 * std::sqrt(m(i, i)) * std::sqrt(m(j, j)),
              "retrieval: covariance must be symmetric");
  }
  auto result = calx::linalg::cholesky(m);
  require(result.positive_definite, "retrieval: covariance must be positive definite");
  check(result.l.a, m.a.size());
  return std::move(result.l);
}
inline Values whiten(const Matrix& lower, Values x) {
  for (std::size_t i = 0; i < x.size(); ++i) {
    long double v = x[i];
    for (std::size_t j = 0; j < i; ++j)
      v -= static_cast<long double>(lower(i, j)) * x[j];
    x[i] = number(v / lower(i, i));
  }
  return x;
}
struct Point {
  Values coordinate, state, residual;
  Forward forward;
  double measurement = 0., prior = 0.;
  double cost() const { return number(static_cast<long double>(measurement) + prior); }
};

// Form the objective decrease component by component. A large unchanged
// residual can otherwise hide progress in the informative channels.
inline long double decrease(View old, View next) {
  long double sum = 0;
  for (std::size_t i = 0; i < old.size(); ++i) {
    const long double a = old[i], b = next[i];
    sum += (a - b) * (a + b);
  }
  return sum;
}

class Whitening {
  const Sounding& sounding;
  const std::size_t n, m;
  Matrix prior, error;

public:
  explicit Whitening(const Sounding& s)
      : sounding(s), n(s.prior.size()), m(s.measured.size()), prior(factor(s.prior_covariance, n)),
        error(factor(s.error_covariance, m)) {
    check(s.prior, n);
    check(s.measured, m);
    size(n + m, n);
  }

  template <class Model> Point point(Model& model, Values u) const {
    auto x = calx::linalg::multiply(prior, u);
    for (std::size_t i = 0; i < n; ++i)
      x[i] = number(static_cast<long double>(x[i]) + sounding.prior[i]);
    Forward f = model(View(x));
    check(f.prediction, m);
    dimensions(f.jacobian, m, n);
    Values residual(m);
    for (std::size_t i = 0; i < m; ++i)
      residual[i] = sounding.measured[i] - f.prediction[i];
    residual = whiten(error, std::move(residual));
    const auto measurement = dot(residual, residual), penalty = dot(u, u);
    return {std::move(u), std::move(x), std::move(residual), std::move(f), measurement, penalty};
  }
  calx::linalg::Qr linearize(const Point& at) const {
    auto rows = at.forward.jacobian * Rectangular::from_square(prior);
    Rectangular system(m + n, n);
    for (std::size_t j = 0; j < n; ++j) {
      const auto v = whiten(error, rows.column(j));
      for (std::size_t i = 0; i < m; ++i)
        system(i, j) = v[i];
      system(m + j, j) = 1.;
    }
    auto qr = calx::linalg::qr(std::move(system));
    if (qr.rank != n) throw std::runtime_error("retrieval: rescale ill-conditioned state or channels");
    check(qr.factors.a, size(n + m, n));
    return qr;
  }
  Resolution resolution(const Point& at, const calx::linalg::Qr& qr) const {
    // Differentiate the linearized least-squares minimizer with respect
    // to a unit change in each measurement, retaining noise correlations.
    Resolution out;
    out.gain = Rectangular(n, m);
    for (std::size_t j = 0; j < m; ++j) {
      Values unit(m);
      unit[j] = 1.;
      auto rhs = whiten(error, std::move(unit));
      rhs.resize(m + n);
      const auto column = calx::linalg::multiply(prior, calx::linalg::least_squares(qr, rhs));
      for (std::size_t i = 0; i < n; ++i)
        out.gain(i, j) = column[i];
    }
    dimensions(out.gain, n, m);
    out.kernel = calx::linalg::to_square(out.gain * at.forward.jacobian);
    const auto noise = out.gain * Rectangular::from_square(error);
    const auto residual = (Matrix::identity(n) - out.kernel) * prior;
    out.noise = calx::linalg::to_square(noise * noise.transpose());
    out.smoothing = residual * calx::linalg::transpose(residual);
    out.posterior = out.noise + out.smoothing;
    check(out.posterior.a, size(n, n));
    for (std::size_t i = 0; i < n; ++i) {
      out.degrees += out.kernel(i, i);
      out.information_nats += std::log(std::abs(qr.factors(i, i)));
    }
    if (!std::isfinite(out.information_nats) || out.information_nats < -1.e-9 ||
        !(out.degrees >= -1.e-9 && out.degrees <= std::min(m, n) + 1.e-9))
      throw std::runtime_error("retrieval: unresolved information diagnostics");
    return out;
  }
};
} // namespace detail

// The callable takes a state View and returns Forward. A domain_error
// from an out-of-domain trial asks the line search to shorten its step.
// Malformed outputs and an invalid initial point propagate as errors.
template <class Model> Estimate estimate(const Sounding& sounding, Model&& model, Options options = {}) {
  detail::require(options.iterations > 0 && options.halvings <= 60 && detail::positive(options.tolerance) &&
                      options.tolerance < 1,
                  "retrieval: invalid solver controls");
  const detail::Whitening system(sounding);
  auto current = system.point(model, Values(sounding.prior.size()));
  Estimate out;
  out.objective.push_back(current.cost());
  for (std::size_t iteration = 0;; ++iteration) {
    const auto qr = system.linearize(current);
    auto rhs = current.residual;
    for (double u : current.coordinate)
      rhs.push_back(-u);
    const auto step = calx::linalg::least_squares(qr, rhs);
    const auto length = std::sqrt(detail::dot(step, step));
    if (length <= options.tolerance * (1. + std::sqrt(current.prior))) {
      out.stop = Stop::converged;
      out.resolution = system.resolution(current, qr);
      break;
    }
    if (iteration == options.iterations) break;
    // The directional derivative of the sum of squares along the
    // Gauss-Newton step is -2 times the squared fitted right side.
    const auto qt = calx::linalg::apply_qt(qr, rhs);
    const auto fitted = View(qt).first(step.size());
    const auto decrease = detail::dot(fitted, fitted);
    bool accepted = false;
    double alpha = 1.;
    for (std::size_t k = 0; k <= options.halvings; ++k, alpha *= .5) {
      auto next = current.coordinate;
      for (std::size_t i = 0; i < step.size(); ++i)
        next[i] += alpha * step[i];
      try {
        auto trial = system.point(model, std::move(next));
        const auto drop =
            detail::decrease(current.residual, trial.residual) + detail::decrease(current.coordinate, trial.coordinate);
        if (trial.cost() <= current.cost() && drop > 0 && drop >= 2.e-4 * alpha * decrease) {
          current = std::move(trial);
          out.objective.push_back(current.cost());
          accepted = true;
          break;
        }
      } catch (const std::domain_error&) {
        // Retry with a smaller step.
      }
    }
    if (!accepted) {
      out.stop = Stop::line_search;
      break;
    }
  }
  out.measurement_cost = current.measurement;
  out.prior_cost = current.prior;
  out.state = std::move(current.state);
  out.prediction = std::move(current.forward.prediction);
  return out;
}

// K is a linear response matrix in physical state coordinates. If an
// optional intercept is supplied, the model is intercept + K*x.
inline Estimate linear(const Sounding& sounding, const Rectangular& k, View intercept = {}) {
  detail::dimensions(k, sounding.measured.size(), sounding.prior.size());
  if (!intercept.empty()) detail::check(intercept, sounding.measured.size());
  const auto model = [&](View x) {
    auto y = calx::linalg::multiply(k, x);
    for (std::size_t i = 0; i < intercept.size(); ++i)
      y[i] += intercept[i];
    return Forward{std::move(y), k};
  };
  // The constant Jacobian gives the exact linear Gaussian update, even
  // if its norm is below the nonlinear solver's stopping tolerance.
  const detail::Whitening system(sounding);
  auto point = system.point(model, Values(sounding.prior.size()));
  const auto qr = system.linearize(point);
  auto rhs = point.residual;
  rhs.resize(rhs.size() + sounding.prior.size());
  auto step = calx::linalg::least_squares(qr, rhs);
  Estimate out;
  out.objective.push_back(point.cost());
  if (std::any_of(step.begin(), step.end(), [](double x) { return x != 0.; })) {
    point = system.point(model, std::move(step));
    out.objective.push_back(point.cost());
  }
  out.stop = Stop::converged;
  out.resolution = system.resolution(point, qr);
  out.measurement_cost = point.measurement;
  out.prior_cost = point.prior;
  out.state = std::move(point.state);
  out.prediction = std::move(point.forward.prediction);
  return out;
}
} // namespace air_quality::retrieval
