// Joint predictions, evidence checks, experiment design and implicit
// thermodynamic response. See the thermonet guide for assumptions.
#pragma once

#include "reconcile.hpp"
#include <calx/linalg/cholesky.hpp>

#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace chemistry::thermonet {

struct Forecast {
  Vector mean;       // includes the conditional mean of shared source offsets
  Matrix covariance; // includes fresh independent measurement noise
};

struct Audit {
  Forecast predicted;
  Vector residual, standardized; // observed minus predicted, marginal z scores
  double chi_square = 0, negative_log_likelihood = 0;
};

struct Design {
  double current_sd = 0, posterior_sd = 0;
  Vector update; // target change per unit innovation in each future reading
};

namespace detail {
struct Batch {
  std::vector<Estimate> estimates;
  Forecast forecast;
};

inline Batch batch(const Fit& fit, std::span<const Instrument> meters) {
  const auto k = meters.size();
  if (!k) throw std::invalid_argument("thermonet: no future readings");
  workspace(k, k, fit.entry_budget());
  workspace(k, fit.measurements() + fit.sources(), fit.entry_budget());
  Batch b;
  b.forecast.covariance = Matrix(k, k);
  for (std::size_t i = 0; i < k; i++) {
    const auto& m = meters[i];
    check(m, fit.parameters(), fit.sources());
    b.estimates.push_back(fit.estimate(m.row, m.shared));
    b.forecast.mean.push_back(b.estimates[i].value);
    for (std::size_t j = 0; j <= i; j++) {
      const double c = covariance(b.estimates[i], b.estimates[j]);
      const double v = finite(c + (i == j ? m.sigma * m.sigma : 0));
      if (i == j && !(v > 0)) throw std::domain_error("thermonet: predictive variance underflow");
      b.forecast.covariance(i, j) = b.forecast.covariance(j, i) = v;
    }
  }
  return b;
}

struct PredictiveFactor {
  Vector scale;
  la::Cholesky factor;
  double log_determinant = 0;

  explicit PredictiveFactor(const Matrix& c) {
    la::Matrix correlation(c.rows);
    for (std::size_t i = 0; i < c.rows; ++i) {
      scale.push_back(std::sqrt(c(i, i)));
      for (std::size_t j = 0; j <= i; ++j)
        correlation(i, j) = correlation(j, i) = i == j ? 1 : finite(c(i, j) / scale[i] / scale[j]);
    }
    factor = la::cholesky(correlation);
    if (!factor.positive_definite) throw std::domain_error("thermonet: singular predictive correlation");
    for (std::size_t i = 0; i < c.rows; ++i)
      log_determinant += 2 * (std::log(scale[i]) + std::log(factor.l(i, i)));
  }

  Vector solve(const Vector& rhs) const {
    auto b = rhs;
    for (std::size_t i = 0; i < b.size(); ++i)
      b[i] = finite(b[i] / scale[i]);
    auto x = la::cholesky_solve(factor, b);
    for (std::size_t i = 0; i < x.size(); ++i)
      x[i] = finite(x[i] / scale[i]);
    return x;
  }
};
} // namespace detail

inline Forecast forecast(const Fit& fit, std::span<const Instrument> meters) {
  return detail::batch(fit, meters).forecast;
}

// Entire held-out groups may share calibration terms with training rows.
// The score is a joint Gaussian density in the supplied measurement units.
inline Audit audit(const Fit& fit, std::span<const Observation> held_out) {
  std::vector<Instrument> meters;
  for (const auto& obs : held_out) {
    if (!std::isfinite(obs.value)) throw std::invalid_argument("thermonet: invalid held-out value");
    meters.push_back(obs.instrument);
  }
  Audit result;
  result.predicted = forecast(fit, meters);
  const detail::PredictiveFactor f(result.predicted.covariance);
  for (std::size_t i = 0; i < meters.size(); ++i) {
    result.residual.push_back(detail::finite(held_out[i].value - result.predicted.mean[i]));
    result.standardized.push_back(detail::finite(result.residual[i] / f.scale[i]));
  }
  Vector whitened = result.standardized;
  for (std::size_t i = 0; i < meters.size(); ++i) {
    for (std::size_t j = 0; j < i; ++j)
      whitened[i] -= f.factor.l(i, j) * whitened[j];
    whitened[i] /= f.factor.l(i, i);
  }
  result.chi_square = detail::dot(whitened, whitened);
  result.negative_log_likelihood = detail::finite(
      0.5 * (result.chi_square + f.log_determinant + static_cast<double>(meters.size()) * std::log(2 * std::numbers::pi)));
  return result;
}

// Expected uncertainty after adding all proposed measurements together.
// Only already identifiable functionals are supported. The response is
// exact for linear Gaussian observations with fixed covariance.
inline Design design(const Fit& fit, std::span<const double> target, std::span<const Instrument> meters) {
  auto contrast = fit.estimate(target);
  const auto b = detail::batch(fit, meters);
  const detail::PredictiveFactor f(b.forecast.covariance);
  Vector cross;
  for (const auto& estimate : b.estimates)
    cross.push_back(covariance(contrast, estimate));
  Design result;
  result.current_sd = contrast.standard_error;
  result.update = f.solve(cross);
  // Norm of remaining noise coefficients avoids subtracting nearly equal
  // prior and information-gain variances for a very precise measurement.
  Vector fresh;
  for (std::size_t i = 0; i < meters.size(); ++i) {
    const double w = result.update[i];
    fresh.push_back(detail::finite(w * meters[i].sigma));
    for (std::size_t j = 0; j < contrast.independent.size(); ++j)
      contrast.independent[j] -= w * b.estimates[i].independent[j];
    for (std::size_t j = 0; j < contrast.shared.size(); ++j)
      contrast.shared[j] -= w * b.estimates[i].shared[j];
  }
  result.posterior_sd =
      detail::finite(std::hypot(detail::norm(contrast.independent), detail::norm(contrast.shared), detail::norm(fresh)));
  return result;
}

struct Crossing {
  Estimate temperature, enthalpy;
  double derivative;           // d(Delta G + R T ln K_target)/dT at the root
  Vector temperature_gradient; // linearized temperature response in thermal coordinates
  double covariance_T_H;
};

// Find one bracketed equilibrium crossing. The temperature and enthalpy
// errors are first-order, including movement of the evaluation point.
inline Crossing crossing(const ThermalModel& model, const Fit& fit, std::span<const double> nu, double low, double high,
                         double log_target = 0) {
  if (!(low < high && std::isfinite(log_target))) throw std::invalid_argument("thermonet: invalid bracket or ln K target");
  auto row = [&](Property p, double t) { return model.reaction(nu, p, t); };
  auto f = [&](double t) { return detail::finite(fit.estimate(row(Property::gibbs, t)).value + R * t * log_target); };
  const double fl = f(low), fh = f(high);
  if (fl == 0 && fh == 0) throw std::domain_error("thermonet: ambiguous equilibrium bracket");
  if (fl == 0)
    high = low;
  else if (fh == 0)
    low = high;
  else if (std::signbit(fl) == std::signbit(fh))
    throw std::domain_error("thermonet: equilibrium crossing not bracketed");
  for (unsigned iteration = 0; low < high; ++iteration) {
    const double mid = std::midpoint(low, high);
    if (mid == low || mid == high) break;
    if (iteration >= 128) throw std::domain_error("thermonet: equilibrium bisection did not converge");
    const double value = f(mid);
    if (!value) {
      low = high = mid;
      break;
    }
    if (std::signbit(value) == std::signbit(fl))
      low = mid;
    else
      high = mid;
  }
  const double t = std::midpoint(low, high);
  const auto h = row(Property::enthalpy, t);
  const double entropy = fit.estimate(row(Property::entropy, t)).value;
  const double cp = fit.estimate(row(Property::heat_capacity, t)).value;
  const double derivative = detail::finite(R * log_target - entropy);
  if (std::abs(derivative) <= 64 * std::numeric_limits<double>::epsilon() * std::max(R, std::abs(entropy)))
    throw std::domain_error("thermonet: equilibrium root has unresolved slope");
  auto dt = row(Property::gibbs, t), dh = h;
  for (std::size_t j = 0; j < dt.size(); ++j) {
    dt[j] = detail::finite(-dt[j] / derivative);
    dh[j] = detail::finite(dh[j] + cp * dt[j]);
  }
  auto temperature = fit.estimate(dt), enthalpy = fit.estimate(dh);
  temperature.value = t;
  enthalpy.value = fit.estimate(h).value;
  const auto cov = covariance(temperature, enthalpy);
  return {std::move(temperature), std::move(enthalpy), derivative, std::move(dt), cov};
}

} // namespace chemistry::thermonet
