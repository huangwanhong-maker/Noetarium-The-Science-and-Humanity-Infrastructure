#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace hydrology::inflow {

// Forecasts are discrete distributions for a volume over one period.
// "next" labels the information state used for the following decision.
struct Branch {
  double inflow_m3, probability;
  std::size_t next;
};
using Forecast = std::vector<Branch>;

namespace detail {
inline bool valid(double x) { return std::isfinite(x) && x >= 0; }
inline double number(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("inflow: numerical range exceeded");
  return static_cast<double>(x);
}
inline long double mass(std::span<const Branch> members) {
  long double p = 0;
  for (auto a : members) {
    if (!valid(a.inflow_m3) || !valid(a.probability) || a.probability > 1)
      throw std::invalid_argument("inflow: invalid branch");
    p += a.probability;
  }
  if (std::abs(p - 1) > 1e-12) throw std::invalid_argument("inflow: probabilities must sum to one");
  return p;
}
} // namespace detail

struct Score {
  double mean_m3, crps_m3;
};

// Integrate the squared difference of the forecast CDF and the step
// at the observation. Repeated or zero-probability outcomes are valid.
inline Score score(std::span<const Branch> forecast, double observation_m3) {
  if (!detail::valid(observation_m3)) throw std::invalid_argument("inflow: invalid verifying observation");
  const auto total = detail::mass(forecast);
  Forecast sorted(forecast.begin(), forecast.end());
  std::sort(sorted.begin(), sorted.end(), [](auto a, auto b) { return a.inflow_m3 < b.inflow_m3; });
  long double cdf = 0, mean = 0, area = 0;
  double previous = 0;
  for (const auto& [x, p, next] : sorted) {
    if (p == 0) continue;
    const double left = std::min(observation_m3, x) - std::min(observation_m3, previous);
    const double right = std::max(observation_m3, x) - std::max(observation_m3, previous);
    area += cdf * cdf * left + (1 - cdf) * (1 - cdf) * right;
    mean += x * (p / total);
    cdf += p / total;
    previous = x;
  }
  area += std::max(0., observation_m3 - previous);
  return {detail::number(mean), detail::number(area)};
}

struct Interval {
  double lower_m3, upper_m3;
  double forecast_mass; // inclusive mass, can exceed nominal for discrete forecasts
  bool covered;
  double score_m3;
};

// Central interval from discrete inverse CDFs. Locate the lower
// quantile from the left and upper from the right (strict inequality).
// Integrate atoms, with a relative tolerance at a cumulative mass tie.
inline Interval interval(std::span<const Branch> forecast, double observation_m3, double nominal) {
  if (!detail::valid(observation_m3) || !(nominal > 0 && nominal < 1))
    throw std::invalid_argument("inflow: require an observation and nominal coverage in (0,1)");
  const auto total = detail::mass(forecast);
  Forecast sorted;
  for (auto a : forecast)
    if (a.probability > 0) sorted.push_back(a);
  std::sort(sorted.begin(), sorted.end(), [](auto a, auto b) { return a.inflow_m3 < b.inflow_m3; });
  const long double tail = (1.L - nominal) / 2;
  const long double eps = 32 * std::numeric_limits<double>::epsilon();
  std::size_t lo = 0, hi = sorted.size() - 1;
  long double left = 0, right = 0;
  while (lo < hi && left + sorted[lo].probability < tail * total * (1 - eps))
    left += sorted[lo++].probability;
  while (hi > lo && right + sorted[hi].probability <= tail * total * (1 + eps))
    right += sorted[hi--].probability;
  const double a = sorted[lo].inflow_m3, b = sorted[hi].inflow_m3;
  const auto error = std::max({0., a - observation_m3, observation_m3 - b});
  return {a, b, static_cast<double>((total - left - right) / total), error == 0, detail::number((b - a) + error / tail)};
}

class Seasonal {
  // cuts_[t] classify the observed volume in period t. rows_[t] is
  // indexed by the regime of the previous period, including at the seam.
  std::vector<std::vector<double>> cuts_;
  std::vector<std::vector<Forecast>> rows_;

public:
  Seasonal(std::vector<std::vector<double>> cuts, std::vector<std::vector<Forecast>> rows)
      : cuts_(std::move(cuts)), rows_(std::move(rows)) {
    if (rows_.empty() || rows_.size() != cuts_.size()) throw std::invalid_argument("inflow: inconsistent seasons");
    for (std::size_t t = 0; t < periods(); t++) {
      auto& cut = cuts_[t];
      if (cut.size() + 1 != states() || !std::is_sorted(cut.begin(), cut.end()) ||
          !std::all_of(cut.begin(), cut.end(), detail::valid) || rows_[t].size() != states())
        throw std::invalid_argument("inflow: inconsistent regime partition");
    }
    for (std::size_t t = 0; t < periods(); t++)
      for (const auto& f : rows_[t]) {
        detail::mass(f);
        for (auto b : f)
          if (regime(t, b.inflow_m3) != b.next)
            throw std::invalid_argument("inflow: branch disagrees with the observed transition");
      }
  }
  std::size_t periods() const { return rows_.size(); }
  std::size_t states() const { return cuts_.front().size() + 1; }
  std::span<const double> thresholds(std::size_t t) const { return cuts_.at(t); }
  std::size_t regime(std::size_t t, double volume_m3) const {
    if (!detail::valid(volume_m3)) throw std::invalid_argument("inflow: invalid previous volume");
    const auto& cut = cuts_.at(t);
    return static_cast<std::size_t>(std::lower_bound(cut.begin(), cut.end(), volume_m3) - cut.begin());
  }
  std::size_t previous(std::size_t t, double previous_m3) const {
    if (t >= periods()) throw std::out_of_range("inflow: unknown phase");
    return regime(t == 0 ? periods() - 1 : t - 1, previous_m3);
  }
  const Forecast& row(std::size_t t, std::size_t state) const { return rows_.at(t).at(state); }
  const Forecast& forecast(std::size_t t, double previous_m3) const { return row(t, previous(t, previous_m3)); }
};

// Train on complete consecutive years only. The first observation has no
// predecessor, so even the climatology uses only n-1 training transitions.
// prior controls shrinkage toward the unconditional same-season law.
inline Seasonal fit(std::span<const double> training, std::size_t periods, std::size_t classes, double prior) {
  if (periods == 0 || training.size() % periods || training.size() / periods < 2 || classes == 0 ||
      classes > training.size() / periods || !detail::valid(prior) ||
      !std::all_of(training.begin(), training.end(), detail::valid))
    throw std::invalid_argument("inflow: need complete cycles, valid volumes, regimes and prior");
  const std::size_t years = training.size() / periods;
  std::vector<std::vector<double>> cuts(periods);
  std::vector<std::vector<Forecast>> rows(periods, std::vector<Forecast>(classes));
  for (std::size_t t = 0; t < periods; t++) {
    std::vector<double> samples;
    for (std::size_t i = t; i < training.size(); i += periods)
      samples.push_back(training[i]);
    std::sort(samples.begin(), samples.end());
    // Empirical inverse CDF. Ties may empty a class. Advance one
    // quantile at a time to avoid multiplying years by the cut index.
    std::size_t rank = 0, extra = classes - 1;
    for (std::size_t k = 1; k < classes; k++) {
      rank += years / classes;
      extra += years % classes;
      if (extra >= classes) {
        extra -= classes;
        ++rank;
      }
      cuts[t].push_back(samples[rank - 1]);
    }
  }
  auto state = [&](std::size_t i) {
    const auto& cut = cuts[i % periods];
    return static_cast<std::size_t>(std::lower_bound(cut.begin(), cut.end(), training[i]) - cut.begin());
  };
  for (std::size_t t = 0; t < periods; t++) {
    const auto begin = t ? t : periods;
    const std::size_t total = years - (t == 0);
    std::vector<std::size_t> counts(classes);
    for (std::size_t i = begin; i < training.size(); i += periods)
      ++counts[state(i - 1)];
    for (std::size_t k = 0; k < classes; k++) {
      // Empty classes revert to the empirical marginal, even at zero prior.
      const double weight = counts[k] ? counts[k] / (counts[k] + prior) : 0.;
      for (std::size_t i = begin; i < training.size(); i += periods) {
        double mass = (1 - weight) / total;
        if (state(i - 1) == k) mass += weight / counts[k];
        if (mass > 0) rows[t][k].push_back({training[i], mass, state(i)});
      }
    }
  }
  return Seasonal(std::move(cuts), std::move(rows));
}

} // namespace hydrology::inflow
