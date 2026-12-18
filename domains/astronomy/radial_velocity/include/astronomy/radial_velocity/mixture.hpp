// Posterior averaging over a user-specified discrete set of orbital
// hypotheses under the same observational covariance.
#pragma once
#include <astronomy/radial_velocity/profile.hpp>

namespace astronomy::radial_velocity {
struct Hypothesis {
  std::vector<Shape> shapes;
  NormalPrior prior;
  double log_weight = 0; // prior log mass, normalized across the supplied set
};
struct Forecast {
  Vector mean;
  la::Matrix covariance; // includes the between-hypothesis contribution
  double log_score;      // density of the mixture, not a Gaussian moment match
};
struct Mixture {
  double log_evidence;
  Vector probabilities;
  std::optional<Forecast> forecast;
};

namespace detail {
inline double log_sum(const Vector& v) {
  auto top = *std::max_element(v.begin(), v.end());
  double s = 0;
  for (auto z : v)
    s += std::exp(z - top);
  return finite(top + std::log(s));
}
} // namespace detail

inline Mixture average(const Series& series, std::span<const Hypothesis> hypotheses, std::span<const Datum> targets = {}) {
  detail::require(!hypotheses.empty(), "radial velocity: no hypotheses");
  Vector prior, joint, predictive;
  std::vector<Prediction> forecasts;
  for (const auto& h : hypotheses) {
    detail::require(std::isfinite(h.log_weight), "radial velocity: invalid hypothesis weight");
    prior.push_back(h.log_weight);
  }
  // Shift before summing so a common large log weight cancels.
  auto shift = *std::max_element(prior.begin(), prior.end());
  for (auto& z : prior)
    z = detail::finite(z - shift);
  for (Index i = 0; i < hypotheses.size(); ++i) {
    const auto& h = hypotheses[i];
    auto result = series.marginal(h.shapes, h.prior, targets);
    joint.push_back(result.log_evidence);
    if (result.forecast) {
      forecasts.push_back(std::move(*result.forecast));
    }
  }
  // Center the evidence before adding the prior. A very poor common
  // fit can be many orders of magnitude larger than the log odds.
  auto maximum = *std::max_element(joint.begin(), joint.end());
  for (Index i = 0; i < joint.size(); ++i)
    joint[i] = detail::finite((joint[i] - maximum) + prior[i]);
  auto center = *std::max_element(joint.begin(), joint.end());
  for (auto& z : joint)
    z = detail::finite(z - center);
  auto norm = detail::log_sum(joint);
  Mixture out{detail::finite(maximum + center + norm - detail::log_sum(prior)), {}, {}};
  for (auto z : joint)
    out.probabilities.push_back(std::exp(z - norm));
  if (!targets.empty()) {
    Index m = targets.size();
    for (Index i = 0; i < forecasts.size(); ++i)
      predictive.push_back(detail::finite(joint[i] + forecasts[i].log_score));
    Forecast y{Vector(m), la::Matrix(m), detail::finite(detail::log_sum(predictive) - norm)};
    for (Index i = 0; i < forecasts.size(); ++i)
      for (Index j = 0; j < m; ++j)
        y.mean[j] = detail::finite(y.mean[j] + out.probabilities[i] * forecasts[i].mean[j]);
    for (Index i = 0; i < forecasts.size(); ++i) {
      const auto& a = forecasts[i];
      if (out.probabilities[i] == 0) continue;
      for (Index j = 0; j < m; ++j)
        for (Index k = 0; k < m; ++k)
          y.covariance(j, k) = detail::finite(
              y.covariance(j, k) +
              out.probabilities[i] * (a.covariance(j, k) + (a.mean[j] - y.mean[j]) * (a.mean[k] - y.mean[k])));
    }
    out.forecast = std::move(y);
  }
  return out;
}
} // namespace astronomy::radial_velocity
