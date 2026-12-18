// Follow up one established period. Fixed covariance, bounded nonlinear
// least squares and exact elimination of segment baseline coefficients.
#pragma once

#include "likelihood.hpp"
#include <calx/solvers/systems.hpp>

namespace astronomy::transit_inference {

using Field = double Planet::*;
struct Bound {
  Field field;
  double lower, upper;
};
struct Options {
  std::size_t order = 8;
  int iterations = 80;
  double derivative_step = 1e-4; // centered step on the unconstrained scale
  double rank_tolerance = 1e-8;
};

struct Fit {
  Planet planet;
  Evaluation evaluation;
  std::vector<Bound> bounds;
  std::size_t rank = 0;
  int iterations = 0;
  bool converged = false, near_boundary = false;
  std::optional<Matrix> covariance; // natural units, in bounds order

  // Conditional on fixed parameters. A fixed ephemeris has zero reported
  // variance under this calculation. The event index refers to conjunction.
  double timing_variance(double cycle) const {
    if (!covariance || !std::isfinite(cycle)) throw std::domain_error("transit inference: no local timing uncertainty");
    Vector gradient;
    for (const auto& b : bounds)
      gradient.push_back(b.field == &Planet::period ? cycle : (b.field == &Planet::epoch ? 1 : 0));
    auto projected = calx::linalg::multiply(*covariance, gradient);
    return std::inner_product(gradient.begin(), gradient.end(), projected.begin(), 0.);
  }
};

namespace detail {
inline double logistic(double x) {
  const double u = std::exp(-std::abs(x));
  return x < 0 ? u / (1 + u) : 1 / (1 + u);
}

inline Planet decode(Planet base, std::span<const Bound> bounds, const Vector& x) {
  for (std::size_t i = 0; i < x.size(); ++i) {
    const auto& b = bounds[i];
    base.*(b.field) = std::lerp(b.lower, b.upper, logistic(x[i]));
  }
  return base;
}

inline Vector encode(const Likelihood& observation, Planet start, std::span<const Bound> bounds, const Options& settings) {
  check(start);
  if (bounds.size() >= observation.residual_count() || !settings.order || settings.order > 128 ||
      settings.iterations < 1 ||
      !(settings.derivative_step > 0 && settings.derivative_step <= .1 && settings.rank_tolerance > 0 &&
        settings.rank_tolerance < 1))
    throw std::invalid_argument("transit inference: insufficient observations or invalid solver options");
  Planet low = start, high = start;
  Vector x;
  for (const auto& b : bounds) {
    const auto field = b.field;
    if (field == nullptr || low.*field != high.*field ||
        !(std::isfinite(b.upper - b.lower) && b.lower < start.*field && start.*field < b.upper))
      throw std::invalid_argument("transit inference: unique fields and a strictly interior start required");
    low.*field = b.lower;
    high.*field = b.upper;
    x.push_back(std::log(start.*field - b.lower) - std::log(b.upper - start.*field));
  }
  // A rectangular search region must remain entirely physical, including
  // the largest b with smallest k and smallest a with largest e and k.
  check(low);
  check(high);
  if (!(high.impact < 1 + low.ratio && low.axis * (1 - high.eccentricity) > 1 + high.ratio))
    throw std::invalid_argument("transit inference: parameter box includes a miss or intersecting orbit");
  for (const auto& s : observation.samples())
    if (s.width > low.period) throw std::invalid_argument("transit inference: exposure longer than shortest period");
  return x;
}
} // namespace detail

inline Fit fit(const Likelihood& observation, Planet start, std::span<const Bound> bounds, const Options& settings = {}) {
  auto x0 = detail::encode(observation, start, bounds, settings);
  Fit result;
  result.bounds.assign(bounds.begin(), bounds.end());
  if (bounds.empty()) {
    result.planet = start;
    result.evaluation = observation.assess(observation.signal(start, settings.order));
    result.converged = true;
    result.covariance = Matrix{};
    return result;
  }
  auto residual = [&](const Vector& x) {
    auto mean = observation.signal(detail::decode(start, bounds, x), settings.order);
    return observation.project(mean);
  };
  auto derivative = [&](const Vector& x) {
    Rectangular j(observation.residual_count(), x.size());
    for (std::size_t col = 0; col < x.size(); ++col) {
      Vector temp = x;
      const double h = settings.derivative_step;
      temp[col] = x[col] + h;
      auto plus = residual(temp);
      temp[col] = x[col] - h;
      auto minus = residual(temp);
      for (std::size_t i = 0; i < plus.size(); ++i)
        j(i, col) = (plus[i] - minus[i]) / (2 * h);
    }
    return j;
  };
  calx::solvers::LeastSquaresOptions solver;
  solver.gradient = 1e-8;
  solver.step = 1e-8;
  solver.reduction = 1e-12;
  solver.maximum_iterations = settings.iterations;
  auto optimum = calx::solvers::levenberg_marquardt(residual, derivative, std::move(x0), solver);
  result.planet = detail::decode(start, bounds, optimum.x);
  result.evaluation = observation.assess(observation.signal(result.planet, settings.order));
  result.iterations = optimum.iterations;
  result.converged = optimum.converged;
  Vector scale;
  for (std::size_t i = 0; i < bounds.size(); ++i) {
    const double v = detail::logistic(optimum.x[i]);
    if (std::min(v, 1 - v) < 1e-5) result.near_boundary = true;
    scale.push_back((bounds[i].upper - bounds[i].lower) * v * (1 - v));
  }
  const auto qr = calx::linalg::qr(std::move(optimum.jacobian), true, settings.rank_tolerance);
  result.rank = qr.rank;
  if (result.rank == bounds.size() && !result.near_boundary && result.converged) {
    auto c = calx::linalg::normal_inverse(qr);
    for (std::size_t i = 0; i < c.n; ++i)
      for (std::size_t j = 0; j < c.n; ++j) {
        c(i, j) *= scale[i] * scale[j];
        if (!std::isfinite(c(i, j))) throw std::overflow_error("transit inference: covariance overflow");
      }
    result.covariance = std::move(c);
  }
  return result;
}

struct Slice {
  double value, chi2;
  Planet optimum;
  bool converged, near_boundary;
};

// Fix a parameter to each grid point and reoptimize the others. Use the
// same likelihood and quadrature as for the full fit when differencing.
inline std::vector<Slice> profile(const Likelihood& observation, Planet start, std::span<const Bound> bounds, Field field,
                                  std::span<const double> grid, const Options& settings = {}) {
  detail::encode(observation, start, bounds, settings);
  const auto it = std::find_if(bounds.begin(), bounds.end(), [&](const auto& b) { return b.field == field; });
  if (it == bounds.end() || grid.empty())
    throw std::invalid_argument("transit inference: require a free field and nonempty profile");
  std::vector<Bound> remaining;
  for (const auto& b : bounds)
    if (b.field != field) remaining.push_back(b);
  std::vector<Slice> scores;
  for (double value : grid) {
    if (!(value >= it->lower && value <= it->upper))
      throw std::invalid_argument("transit inference: profile outside bounds");
    auto seed = start;
    seed.*field = value;
    auto result = fit(observation, seed, remaining, settings);
    scores.push_back({value, result.evaluation.chi2, result.planet, result.converged, result.near_boundary});
  }
  return scores;
}

} // namespace astronomy::transit_inference
