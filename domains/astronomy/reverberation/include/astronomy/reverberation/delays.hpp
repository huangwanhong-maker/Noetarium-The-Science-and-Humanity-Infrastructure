#pragma once

#include <astronomy/reverberation/condition.hpp>

namespace astronomy::reverberation {

// Each candidate is a complete model for the same bands in the same units.
// Prior weights may include quadrature cell sizes on an irregular grid.
struct Candidate {
  Driver model;
  double prior = 1.;
};
struct Posterior {
  Vector probability;
  double log_density;
};

namespace detail {
inline double logsum(const Vector& x) {
  double peak = *std::ranges::max_element(x);
  double z = 0;
  for (double v : x)
    z += std::exp(v - peak);
  double result = peak + std::log(z);
  if (!std::isfinite(result)) throw std::overflow_error("unresolved grid probability");
  return result;
}
inline double validate(std::span<const Candidate> grid) {
  if (grid.empty()) throw std::invalid_argument("empty grid");
  Vector prior;
  for (const auto& p : grid) {
    if (p.model.bands.size() != grid.front().model.bands.size() || !(p.prior > 0 && std::isfinite(p.prior)))
      throw std::invalid_argument("inconsistent grid bands or invalid prior");
    prior.push_back(std::log(p.prior));
  }
  return logsum(prior);
}
// Offset likelihoods before adding log priors. Shared large penalties
// must not erase unequal prior odds or a much smaller predictive score.
inline double center(Vector& density, std::span<const Candidate> grid) {
  const double peak = *std::ranges::max_element(density);
  for (std::size_t i = 0; i < grid.size(); ++i)
    density[i] = (density[i] - peak) + std::log(grid[i].prior);
  return peak;
}
inline Posterior normalize(Vector weights, double offset) {
  const double peak = *std::ranges::max_element(weights);
  for (auto& w : weights)
    w -= peak;
  const double z = logsum(weights);
  for (auto& w : weights)
    w = std::exp(w - z);
  double density = (peak + z) + offset;
  if (!std::isfinite(density)) throw std::overflow_error("nonfinite posterior density");
  return {std::move(weights), density};
}
} // namespace detail

inline Posterior infer(std::span<const Candidate> grid, std::span<const Reading> train) {
  const double prior = detail::validate(grid);
  Vector weights;
  for (const auto& p : grid)
    weights.push_back(Conditional(p.model, train).log_density());
  const double peak = detail::center(weights, grid);
  return detail::normalize(std::move(weights), peak - prior);
}

struct Assessment {
  Posterior training;
  Forecast moments;
  double log_score;
  Posterior updated;
};

// Score the complete test vector as a finite Gaussian mixture. Predictions
// and training probabilities never condition on the test fluxes.
inline Assessment assess(std::span<const Candidate> grid, std::span<const Reading> train, std::span<const Reading> test) {
  const double prior = detail::validate(grid);
  detail::size_check(test.size());
  Vector weights, scores, actual;
  std::vector<Epoch> targets;
  for (auto [a, y] : test) {
    targets.push_back(a);
    actual.push_back(y);
    if (!(a.noise > 0)) throw std::invalid_argument("test readings need positive noise");
  }
  std::vector<Forecast> predictions;
  for (const auto& p : grid) {
    Conditional fit(p.model, train);
    predictions.push_back(fit.predict(targets));
    weights.push_back(fit.log_density());
    scores.push_back(log_score(predictions.back(), actual));
  }
  const double peak = detail::center(weights, grid);
  const double test_peak = *std::ranges::max_element(scores);
  for (std::size_t k = 0; k < grid.size(); ++k)
    scores[k] = (scores[k] - test_peak) + weights[k];
  const double score = (detail::logsum(scores) - detail::logsum(weights)) + test_peak;
  auto training = detail::normalize(std::move(weights), peak - prior);
  auto updated = detail::normalize(std::move(scores), (peak - prior) + test_peak);
  if (!std::isfinite(score)) throw std::overflow_error("nonfinite mixture score");
  const auto n = test.size();
  Forecast average{Vector(n), Matrix(n)};
  // Center at a common prediction for each target so changing flux origins
  // cannot generate a spurious between-model variance.
  const auto& origin = predictions.front().mean;
  for (std::size_t k = 0; k < grid.size(); ++k)
    for (std::size_t i = 0; i < n; ++i)
      average.mean[i] += training.probability[k] * (predictions[k].mean[i] - origin[i]);
  for (std::size_t i = 0; i < n; ++i) {
    average.mean[i] += origin[i];
    if (!std::isfinite(average.mean[i])) throw std::overflow_error("nonfinite predictive mean");
    for (std::size_t j = 0; j <= i; ++j) {
      double v = 0;
      for (std::size_t k = 0; k < grid.size(); ++k) {
        const auto& f = predictions[k];
        v +=
            training.probability[k] * (f.covariance(i, j) + (f.mean[i] - average.mean[i]) * (f.mean[j] - average.mean[j]));
      }
      if (!std::isfinite(v)) throw std::overflow_error("nonfinite mixture covariance");
      average.covariance(i, j) = average.covariance(j, i) = v;
    }
  }
  return {std::move(training), std::move(average), score, std::move(updated)};
}
} // namespace astronomy::reverberation
