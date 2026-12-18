// Predictive likelihood divided by a prefix-wise null supremum. The
// denominator may refit, but the numerator must always predict first.
#pragma once
#include <klimax/warnings/online.hpp>

namespace klimax::warnings {
namespace detail {
inline Real log_sum(std::span<const Real> values) {
  const Real peak = *std::max_element(values.begin(), values.end());
  Real sum = 0;
  for (auto v : values)
    sum += std::exp(v - peak);
  return checked(peak + std::log(sum));
}
} // namespace detail

struct Reading {
  size_t count;
  Real predictive;         // log conditional density of this step
  Real cumulative;         // log of the joint predictive density
  Real log_e;              // evidence against the specified constant-slope band
  Real unrestricted_log_e; // lack of fit even with a free constant slope
  Real peak;
  Interval current, sequence;
  std::optional<Real> slope;
  // Keep the log if this rounds to zero on a long record.
  Real anytime_p() const { return std::exp(-std::max(0.L, peak)); }
};

class Evidence {
  Regression fit_;
  Interval band_;
  Real log_alpha_, joint_ = 0, peak_ = 0;
  Interval sequence_;

public:
  Evidence(size_t predictors, Real sigma_floor, Real alpha, Interval band = {})
      : fit_(predictors, sigma_floor), band_(band) {
    detail::require(alpha > 0 && alpha < 1, "warnings: level in (0,1)");
    log_alpha_ = std::log(alpha);
    (void)fit_.maximum(band);
  }
  const Regression& null() const { return fit_; }
  Real threshold() const { return -log_alpha_; }

  // For externally computed predictions supply the log of a proper
  // density conditional only on information available BEFORE seeing y.
  Reading record(std::span<const Real> x, Real y, Real log_forecast) {
    detail::require(std::isfinite(log_forecast), "warnings: invalid predictive density");
    auto next = fit_;
    next.append(x, y);
    const Real joint = detail::checked(joint_ + log_forecast);
    const Real value = detail::checked(joint - next.maximum(band_));
    const Real unrestricted = detail::checked(joint - next.maximum());
    const auto current = next.compatible(joint + log_alpha_);
    peak_ = std::max(peak_, value);
    sequence_ = sequence_.intersect(current);
    fit_ = std::move(next);
    joint_ = joint;
    return {fit_.count(), log_forecast, joint, value, unrestricted, peak_, current, sequence_, fit_.estimate()};
  }
};

// Sequential mixture of discounted regression predictors. An optional
// share of next-step probability mass is reassigned uniformly to experts.
class Monitor {
  Evidence test_;
  std::vector<Predictor> models_;
  Row log_weights_;
  Real share_;

public:
  Monitor(Real sigma_floor, Real alpha, std::vector<Prior> models, Interval band = {}, Real share = 0)
      : test_(models.empty() ? 0 : models.front().center.size(), sigma_floor, alpha, band), share_(share) {
    detail::require(share >= 0 && share <= 1, "warnings: share in [0,1]");
    for (auto& model : models) {
      detail::require(model.center.size() == test_.null().predictors(), "warnings: inconsistent predictors");
      models_.emplace_back(std::move(model));
    }
    log_weights_.assign(models_.size(), -std::log(Real(models_.size())));
  }
  const Evidence& evidence() const { return test_; }
  const Row& log_weights() const { return log_weights_; }
  Reading observe(std::span<const Real> x, Real y) {
    Row terms;
    auto updated = models_;
    for (size_t i = 0; i < models_.size(); ++i) {
      terms.push_back(detail::checked(log_weights_[i] + models_[i].forecast(x).log_density(y)));
      updated[i].append(x, y);
    }
    const Real prediction = detail::log_sum(terms);
    for (auto& v : terms) {
      v = detail::checked(v - prediction);
      if (share_ > 0) v = detail::checked(std::log((1 - share_) * std::exp(v) + share_ / terms.size()));
    }
    const auto normalizer = detail::log_sum(terms);
    for (auto& v : terms)
      v -= normalizer;
    const auto reading = test_.record(x, y, prediction);
    models_ = std::move(updated);
    log_weights_ = std::move(terms);
    return reading;
  }
};
} // namespace klimax::warnings
