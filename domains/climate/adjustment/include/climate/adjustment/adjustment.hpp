// Empirical quantile mapping and quantile delta mapping of daily series.
// Each call fits one homogeneous period, season or calendar-month group.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace climate::adjustment {
namespace detail {
struct Sample {
  std::vector<double> values;
  std::size_t valid = 0;

  // A positive cutoff selects the conditional wet-day distribution.
  Sample(std::span<const double> input, double cutoff = 0.) {
    for (double x : input) {
      if (std::isnan(x)) continue;
      if (!std::isfinite(x) || (cutoff > 0 && x < 0)) throw std::invalid_argument("adjustment: invalid input");
      ++valid;
      if (cutoff == 0 || x >= cutoff) values.push_back(x);
    }
    if (valid == 0) throw std::invalid_argument("adjustment: period has no usable observations");
    std::sort(values.begin(), values.end());
  }

  // Type-7 empirical quantile with linear interpolation and endpoint clamping.
  double q(double p) const {
    const double u = std::clamp(p, 0., 1.) * (values.size() - 1);
    const std::size_t i = std::size_t(u);
    return std::lerp(values[i], values[std::min(i + 1, values.size() - 1)], u - i);
  }

  double rank(double x) const {
    if (x < values.front()) return 0;
    if (x > values.back()) return 1;
    if (values.size() == 1) return .5;
    const auto [lo, hi] = std::equal_range(values.begin(), values.end(), x);
    const double index = lo - values.begin();
    if (lo != hi) return (index + .5 * (hi - lo - 1)) / (values.size() - 1);
    return (index - 1 + (x - *(lo - 1)) / (*lo - *(lo - 1))) / (values.size() - 1);
  }
};

inline double finite(long double value) {
  if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<double>::max())
    throw std::overflow_error("adjustment: transfer outside finite range");
  return double(value);
}

inline std::vector<double> temperature(std::span<const double> observations, std::span<const double> historical,
                                       std::span<const double> projected, bool delta) {
  const Sample obs(observations), hist(historical), future(projected);
  std::vector<double> result(projected.begin(), projected.end());
  for (double& x : result) {
    if (std::isnan(x)) continue;
    const double p = (delta ? future : hist).rank(x);
    x = delta ? finite(static_cast<long double>(obs.q(p)) + (static_cast<long double>(x) - hist.q(p))) : obs.q(p);
  }
  return result;
}
} // namespace detail

// Conventional empirical QM maps beyond-training extremes to an observed endpoint.
inline std::vector<double> temperature_qm(std::span<const double> observations, std::span<const double> historical,
                                          std::span<const double> projected) {
  return detail::temperature(observations, historical, projected, false);
}

// Preserve additive change at each empirical rank. Nonparallel distributions
// may give rank crossings. This function retains the raw transfer.
inline std::vector<double> temperature_qdm(std::span<const double> observations, std::span<const double> historical,
                                           std::span<const double> projected) {
  return detail::temperature(observations, historical, projected, true);
}

struct Precipitation {
  std::vector<double> values;
  double target_frequency;
  std::size_t valid, projected_wet, adjusted_wet;
  std::size_t floor_hits = 0, rank_crossings = 0;
  bool frequency_clipped = false, boundary_tie = false;
};

// A two-part adjustment. Transfer the absolute change in wet-day frequency
// and the relative change in the quantiles conditional on a wet day. Dry days
// become zero. Ties are resolved by increasing key (input order as fallback).
inline Precipitation precipitation_qdm(std::span<const double> observations, std::span<const double> historical,
                                       std::span<const double> projected, double wet_mm = 1.,
                                       std::span<const double> tie_key = {}) {
  if (!(wet_mm > 0 && std::isfinite(wet_mm)) || (!tie_key.empty() && tie_key.size() != projected.size()))
    throw std::invalid_argument("precipitation: bad threshold or tie key length");
  const detail::Sample obs(observations, wet_mm), hist(historical, wet_mm), future(projected, wet_mm);
  // Form day counts before dividing, so an exact half day rounds up even
  // when separate binary frequencies would place it just below the tie.
  const long double base = static_cast<long double>(obs.valid) * hist.valid;
  const long double bias =
      static_cast<long double>(obs.values.size()) * hist.valid - static_cast<long double>(hist.values.size()) * obs.valid;
  const long double raw = future.values.size() * base + bias * future.valid;
  const long double bounded = std::clamp(raw, 0.L, base * future.valid);
  const double target = double(bounded / (base * future.valid));
  const auto count = std::size_t(std::round(bounded / base));
  Precipitation out{{}, target, future.valid, future.values.size(), count};
  out.frequency_clipped = (raw != bounded);
  out.values.assign(projected.size(), 0.);
  std::vector<std::size_t> order;
  order.reserve(future.valid);
  for (std::size_t i = 0; i < projected.size(); ++i) {
    if (std::isnan(projected[i]))
      out.values[i] = projected[i];
    else {
      if (!tie_key.empty() && !std::isfinite(tie_key[i])) throw std::invalid_argument("precipitation: invalid tie key");
      order.push_back(i);
    }
  }
  if (!count) return out;
  if (obs.values.empty() || hist.values.empty() || future.values.empty())
    throw std::domain_error("precipitation: wet distribution unavailable for a nonzero target");
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    if (projected[a] != projected[b]) return projected[a] < projected[b];
    return !tie_key.empty() && tie_key[a] < tie_key[b];
  });
  const auto offset = order.size() - count;
  out.boundary_tie = offset > 0 && projected[order[offset - 1]] == projected[order[offset]];
  double previous = 0;
  for (std::size_t j = 0; j < count; ++j) {
    const double p = count == 1 ? .5 : double(j) / (count - 1);
    const double adjusted = detail::finite(static_cast<long double>(obs.q(p)) * future.q(p) / hist.q(p));
    const double rain = std::max(wet_mm, adjusted);
    out.floor_hits += adjusted < wet_mm;
    out.rank_crossings += rain < previous;
    out.values[order[offset + j]] = rain;
    previous = rain;
  }
  return out;
}

// Fit independently by group (e.g. month) and restore the original order.
// Empty reference groups are rejected when they are needed by a valid target.
struct Grouped {
  std::span<const double> values;
  std::span<const unsigned> group;
};

template <class Adjust>
std::vector<double> by_month(Grouped observations, Grouped historical, Grouped projected, Adjust adjust) {
  for (const auto& data : {observations, historical, projected}) {
    if (data.values.size() != data.group.size()) throw std::invalid_argument("adjustment: unmatched month labels");
    for (auto month : data.group)
      if (month < 1 || month > 12) throw std::invalid_argument("adjustment: month outside 1 to 12");
  }
  std::vector<double> out(projected.values.size(), std::numeric_limits<double>::quiet_NaN());
  for (unsigned month = 1; month <= 12; ++month) {
    auto select = [&](Grouped data) {
      std::vector<double> v;
      for (std::size_t i = 0; i < data.group.size(); ++i)
        if (data.group[i] == month && !std::isnan(data.values[i])) v.push_back(data.values[i]);
      return v;
    };
    const auto target = select(projected);
    if (target.empty()) continue;
    const auto o = select(observations), h = select(historical);
    if (o.empty() || h.empty()) throw std::invalid_argument("adjustment: missing reference month");
    const auto result = adjust(o, h, target);
    if (result.size() != target.size()) throw std::invalid_argument("adjustment: missing monthly outputs");
    std::size_t j = 0;
    for (std::size_t i = 0; i < out.size(); ++i)
      if (projected.group[i] == month && !std::isnan(projected.values[i])) out[i] = result[j++];
  }
  return out;
}
} // namespace climate::adjustment
