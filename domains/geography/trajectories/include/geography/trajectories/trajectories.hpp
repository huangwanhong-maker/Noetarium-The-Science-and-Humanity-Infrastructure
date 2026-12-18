// Posterior smoothing, future predictive mixtures and held-out diagnostics.
#pragma once

#include "partition.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace geography::trajectories {

struct Smoothed {
  Day date;
  double signal, signal_sd;      // Conditional mean response, including seasonal cycles.
  double level, slope, slope_sd; // Linear component and annual trend.
};

namespace detail {
// Accumulate posterior first and second moments by range additions.
// Express every segment's intercept at the first retained date. The
// annual harmonic columns already have a common phase origin.
struct Moments {
  using Mean = std::array<long double, extent>;
  Mean mean{};
  std::array<Mean, extent> second{};
  long double mass = 0;
  void accumulate(const Moments& z, int sign, std::size_t p) {
    mass += sign * z.mass;
    for (std::size_t i = 0; i < p; ++i) {
      mean[i] += sign * z.mean[i];
      for (std::size_t j = 0; j < p; ++j)
        second[i][j] += sign * z.second[i][j];
    }
  }
  Moments() = default;
  Moments(const Segment& s, Day start, double weight) : mass(weight) {
    const double delta = (start - s.first).count() / year_days;
    auto v = s.inverse_precision;
    auto beta = s.coefficients;
    beta[0] += delta * beta[1];
    for (std::size_t j = 0; j < s.terms; ++j)
      v[0][j] += delta * v[1][j];
    for (std::size_t i = 0; i < s.terms; ++i)
      v[i][0] += delta * v[i][1];
    const double variance = s.rate / (s.shape - 1);
    for (std::size_t i = 0; i < s.terms; ++i) {
      mean[i] = weight * beta[i];
      for (std::size_t j = 0; j < s.terms; ++j)
        second[i][j] = mass * (static_cast<long double>(beta[i]) * beta[j] + variance * v[i][j]);
    }
  }
  Smoothed at(Day d, Day start, std::size_t p) const {
    if (std::abs(mass - 1) > 1e-7) throw std::runtime_error("trajectories: smoothing weights unresolved");
    const auto x = design(d, start);
    long double value = 0, square = 0;
    for (std::size_t i = 0; i < p; ++i) {
      value += x[i] * mean[i];
      for (std::size_t j = 0; j < p; ++j)
        square += x[i] * x[j] * second[i][j];
    }
    const auto trend = mean[1] / mass, signal = value / mass;
    return {d,
            double(signal),
            std::sqrt(std::max(0., double(square / mass - signal * signal))),
            double((mean[0] + x[1] * mean[1]) / mass),
            double(trend),
            std::sqrt(std::max(0., double(second[1][1] / mass - trend * trend)))};
  }
};
} // namespace detail

// Full record smoothing at retained dates only. This uses observations
// on both sides of the query, so it is unsuitable for prospective scores.
inline std::vector<Smoothed> smooth(const Model& model) {
  if (model.clear.empty()) throw std::invalid_argument("trajectories: no fitted observations");
  const auto n = model.clear.size(), p = std::size_t(2 + 2 * model.options.harmonics);
  const auto& msg = model.messages;
  const auto max_breaks = model.posterior_count.size() - 1;
  const auto start = model.clear.front().date;
  std::vector<detail::Moments> diff(n + 1);
  auto cumulative = msg.backward;
  for (std::size_t q = 1; q <= max_breaks; ++q)
    for (std::size_t j = 0; j <= n; ++j)
      cumulative[q][j] = detail::add(cumulative[q][j], cumulative[q - 1][j]);
  detail::each_segment(model, [&](std::size_t i, std::size_t j, const detail::Regression& reg) {
    double others = detail::impossible;
    for (std::size_t k = 0; k <= max_breaks; ++k)
      others = detail::add(others, msg.forward[k][i] + cumulative[max_breaks - k][j]);
    const double weight = std::exp(others + msg.odds[i] + reg.evidence() + msg.odds[j] - msg.total);
    if (!weight) return;
    const auto segment = reg.summary(i, model.clear[i].date, model.clear[j - 1].date);
    const detail::Moments m(segment, start, weight);
    diff[i].accumulate(m, 1, p);
    diff[j].accumulate(m, -1, p);
  });
  std::vector<Smoothed> result;
  detail::Moments current;
  for (std::size_t i = 0; i < n; ++i) {
    current.accumulate(diff[i], 1, p);
    result.push_back(current.at(model.clear[i].date, start, p));
  }
  return result;
}

struct Forecast {
  struct Component {
    Student distribution;
    double probability;
  };
  std::vector<Component> mixture;
  double mean = 0, sd = 0;
  double cdf(double value) const {
    double sum = 0;
    for (const auto& x : mixture)
      sum += x.probability * x.distribution.cdf(value);
    return std::clamp(sum, 0., 1.);
  }
  double log_density(double value) const {
    if (!std::isfinite(value)) throw std::invalid_argument("trajectories: nonfinite value");
    double sum = detail::impossible;
    for (const auto& x : mixture)
      sum = detail::add(sum, std::log(x.probability) + x.distribution.log_density(value));
    return sum;
  }
  double quantile(double p) const {
    if (!(p > 0 && p < 1) || !detail::positive(sd)) throw std::invalid_argument("trajectories: invalid quantile");
    double low = mean, high = mean;
    for (double step = sd; cdf(low) > p; step *= 2)
      low = detail::check(mean - step);
    for (double step = sd; cdf(high) < p; step *= 2)
      high = detail::check(mean + step);
    for (unsigned k = 0; k < 80; ++k) {
      const auto mid = std::midpoint(low, high);
      if (mid == low || mid == high) break;
      if (cdf(mid) < p)
        low = mid;
      else
        high = mid;
    }
    return std::midpoint(low, high);
  }
};

// Forecast conditional on persistence of the final regime. Integrate both
// parameter uncertainty and uncertainty in the start of this regime.
inline Forecast predict(const Model& fit, Day when, bool include_noise = true) {
  if (when <= fit.through || fit.terminal.empty())
    throw std::invalid_argument("trajectories: expected a date after training");
  Forecast out;
  double mass = 0;
  for (const auto& component : fit.terminal) {
    const auto value = component.segment.at(when, include_noise);
    out.mixture.push_back({value, component.probability});
    mass += component.probability;
    out.mean += component.probability * value.location;
  }
  out.mean /= mass;
  double variance = 0;
  for (auto& x : out.mixture) {
    x.probability /= mass;
    const double delta = x.distribution.location - out.mean;
    variance += x.probability * (x.distribution.variance() + delta * delta);
  }
  out.sd = detail::check(std::sqrt(variance));
  return out;
}

struct Scores {
  std::size_t clear = 0, masked = 0, covered = 0;
  double rmse = 0, mae = 0, mean_log_density = 0;
};

inline Scores score(const Model& model, std::span<const Observation> test, double level = .9) {
  detail::validate(test);
  if (!(level > 0 && level < 1) || test.empty() || test.front().date <= model.through)
    throw std::invalid_argument("trajectories: invalid coverage or test period");
  const double tail = (1 - level) / 2;
  Scores s;
  for (const auto& x : test) {
    if (std::isnan(x.value)) {
      ++s.masked;
      continue;
    }
    const auto y = predict(model, x.date);
    const auto error = x.value - y.mean, prob = y.cdf(x.value);
    ++s.clear;
    s.covered += prob >= tail && prob <= 1 - tail;
    s.rmse = std::hypot(s.rmse, error);
    s.mae += std::abs(error);
    s.mean_log_density += y.log_density(x.value);
  }
  if (!s.clear) throw std::invalid_argument("trajectories: empty held-out series");
  s.rmse /= std::sqrt(double(s.clear));
  s.mae /= s.clear;
  s.mean_log_density /= s.clear;
  return s;
}

} // namespace geography::trajectories
