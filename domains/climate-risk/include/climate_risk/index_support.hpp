// Index-triggered support. All quantities are fractions of one
// declared limit per exposed unit. Seasons are joint spatial observations.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace climate_risk::index_support {
using Vector = std::vector<double>;
struct Bounds {
  double lower = 0, upper = 0;
};
struct District {
  double exposure;
  Bounds need;
  Vector signals;
};
struct Season {
  double weight;
  std::vector<District> districts;
};
using Panel = std::vector<Season>;

namespace detail {
inline void fraction(double x) {
  if (!(x >= 0 && x <= 1)) throw std::invalid_argument("expected fraction");
}
inline void positive(double x) {
  if (!(x > 0 && std::isfinite(x))) throw std::invalid_argument("invalid exposure or weight");
}
inline double dot(std::span<const double> a, std::span<const double> b) {
  return std::inner_product(a.begin(), a.end(), b.begin(), 0.);
}
inline double validate(const Season& year, std::size_t k) {
  positive(year.weight);
  double sum = 0;
  for (const auto& site : year.districts) {
    positive(site.exposure);
    fraction(site.need.lower);
    fraction(site.need.upper);
    if (site.need.lower > site.need.upper || !k || site.signals.size() != k)
      throw std::invalid_argument("inconsistent district");
    for (double x : site.signals)
      fraction(x);
    sum += site.exposure;
  }
  positive(sum);
  return sum;
}
inline double weight(std::span<const Season> data) {
  double sum = 0;
  for (const auto& year : data) {
    positive(year.weight);
    sum += year.weight;
  }
  positive(sum);
  return sum;
}
} // namespace detail

// Saturated linear response, increasing or decreasing according to the
// order of the two thresholds.
inline double ramp(double x, double start, double full) {
  if (!std::isfinite(x) || !std::isfinite(full - start) || start == full)
    throw std::invalid_argument("invalid index trigger");
  return std::clamp((x - start) / (full - start), 0., 1.);
}
inline double percentile(std::span<const double> reference, double x) {
  if (reference.empty() || !std::isfinite(x)) throw std::invalid_argument("invalid index comparison");
  double rank = 0;
  for (double y : reference) {
    if (!std::isfinite(y)) throw std::invalid_argument("missing value in reference");
    rank += y < x ? 1. : y == x ? .5 : 0.;
  }
  return rank / static_cast<double>(reference.size());
}

// Score a tail of weighted whole seasons. A fractional boundary season
// is allowed. Equal losses can have several maximizing weight vectors.
inline Vector tail_weights(std::span<const double> loss, std::span<const double> weights, double mass) {
  if (!(mass > 0 && mass <= 1) || weights.size() != loss.size()) throw std::invalid_argument("invalid tail");
  std::vector<std::size_t> order(loss.size());
  std::iota(order.begin(), order.end(), 0);
  long double sum = 0;
  for (auto i : order) {
    detail::positive(weights[i]);
    if (!std::isfinite(loss[i])) throw std::invalid_argument("invalid seasonal score");
    sum += weights[i];
  }
  if (!(sum > 0 && std::isfinite(sum))) throw std::invalid_argument("no season mass");
  std::stable_sort(order.begin(), order.end(), [&](auto i, auto j) { return loss[i] > loss[j]; });
  Vector result(loss.size());
  long double remaining = 1;
  for (auto i : order) {
    auto use = std::min(remaining, (weights[i] / sum) / mass);
    result[i] = static_cast<double>(use);
    remaining -= use;
    if (remaining <= 0) break;
  }
  return result;
}

struct Audit {
  double promised = 0, delivered = 0, frequency_capped = 0;
  Bounds need, shortfall, excess, tail_shortfall;
  // Conditional on severe need, how often is delivered support below
  // the specified minimum? Empty if no severe outcome is possible.
  std::optional<Bounds> missed;
  Vector seasonal_promises, seasonal_payments;
};

inline Audit audit(std::span<const Season> panel, std::span<const double> rule, double annual_limit, double severe,
                   double minimum, double tail_mass) {
  using namespace detail;
  for (double w : rule)
    fraction(w);
  if (std::accumulate(rule.begin(), rule.end(), 0.) > 1. + 1e-12) throw std::invalid_argument("support exceeds limit");
  fraction(annual_limit);
  fraction(severe);
  fraction(minimum);
  auto total = weight(panel);
  Audit out;
  Vector years, low, high;
  double known = 0, miss = 0, possible_miss = 0, possible_hit = 0;
  for (const auto& year : panel) {
    const double mass = validate(year, rule.size());
    const double share = year.weight / total;
    double promised = 0;
    for (const auto& d : year.districts)
      promised += (d.exposure / mass) * dot(rule, d.signals);
    const double scale = promised > annual_limit ? annual_limit / promised : 1.;
    out.promised += share * promised;
    out.delivered += share * promised * scale;
    out.frequency_capped += share * (promised > annual_limit + 1e-12);
    out.seasonal_promises.push_back(promised);
    out.seasonal_payments.push_back(promised * scale);
    double min_gap = 0, max_gap = 0;
    for (const auto& d : year.districts) {
      double u = d.exposure / mass, v = u * share;
      auto [l, h] = d.need;
      double pay = scale * dot(rule, d.signals);
      out.need.lower += v * l;
      out.need.upper += v * h;
      min_gap += u * std::max(0., l - pay);
      max_gap += u * std::max(0., h - pay);
      out.excess.lower += v * std::max(0., pay - h);
      out.excess.upper += v * std::max(0., pay - l);
      if (l >= severe) {
        known += v;
        if (pay < minimum) miss += v;
      } else if (h >= severe) {
        (pay < minimum ? possible_miss : possible_hit) += v;
      }
    }
    out.shortfall.lower += share * min_gap;
    out.shortfall.upper += share * max_gap;
    years.push_back(year.weight);
    low.push_back(min_gap);
    high.push_back(max_gap);
  }
  if (known + possible_miss + possible_hit > 0) {
    out.missed = Bounds{known + possible_hit > 0 ? miss / (known + possible_hit) : 1.,
                        known + possible_miss > 0 ? (miss + possible_miss) / (known + possible_miss) : 0.};
  }
  out.tail_shortfall = {dot(tail_weights(low, years, tail_mass), low), dot(tail_weights(high, years, tail_mass), high)};
  return out;
}
struct PairedGain {
  Bounds mean;
  std::vector<Bounds> seasons;
};

// Reduction in unmet need against equal sharing of exactly the same
// seasonal expenditure. The outcome for a district must be identical
// under both rules, even if only an interval is available.
inline PairedGain spatial_gain(std::span<const Season> panel, std::span<const double> rule, double annual_limit) {
  const auto score = audit(panel, rule, annual_limit, 1., 0., 1.);
  const double total = detail::weight(panel);
  PairedGain result;
  for (std::size_t t = 0; t < panel.size(); ++t) {
    const auto& year = panel[t];
    const auto equal = score.seasonal_payments[t];
    const auto promised = score.seasonal_promises[t];
    const auto scale = promised > annual_limit ? annual_limit / promised : 1.;
    double exposure = detail::validate(year, rule.size());
    Bounds gain;
    for (const auto& site : year.districts) {
      double p = scale * detail::dot(site.signals, rule);
      auto reduction = [&](double need) { return std::min(p, need) - std::min(equal, need); };
      auto a = reduction(site.need.lower), b = reduction(site.need.upper);
      gain.lower += (site.exposure / exposure) * std::min(a, b);
      gain.upper += (site.exposure / exposure) * std::max(a, b);
    }
    result.seasons.push_back(gain);
    result.mean.lower += (year.weight / total) * gain.lower;
    result.mean.upper += (year.weight / total) * gain.upper;
  }
  return result;
}
} // namespace climate_risk::index_support
