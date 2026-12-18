// Conditional and standardized event contrasts, support and temporal sensitivity.
#pragma once

#include "logit.hpp"
#include <calx/optimisation/linear_programming.hpp>
#include <calx/random/stream.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace climate::event_risk {

struct Scenario {
  Vector baseline, comparison;
  double weight = 1;
};

inline Contrast compare(const Model& model, std::span<const Scenario> target) {
  std::vector<RiskPair> estimated;
  estimated.reserve(target.size());
  for (const auto& [a, b, weight] : target)
    estimated.push_back({model.probability(a), model.probability(b), weight});
  return standardize(estimated);
}

struct Support {
  double nearest;       // Euclidean distance to the closest standardized observation.
  double hull_distance; // Infinity-norm distance to the convex hull in scaled coordinates.
  bool inside(double tolerance = 1e-7) const {
    if (!(tolerance >= 0 && std::isfinite(tolerance)))
      throw std::invalid_argument("event risk: invalid support tolerance");
    return hull_distance <= tolerance;
  }
};

// Find the minimum common coordinate slack needed to represent the query
// as a convex combination of observed rows. The intercept is omitted.
inline Support support(const Model& model, View predictors) {
  using namespace calx::optimisation;
  const auto z = model.coordinates(predictors);
  const auto d = z.size(), n = model.design.rows;
  if (!n || model.design.cols != d + 1 || n > Vector().max_size() / (d + 1) || model.design.a.size() != n * (d + 1))
    throw std::invalid_argument("event risk: invalid design");
  if (!d) return {0, 0};
  if (n + 1 > Vector().max_size() / (2 * d)) throw std::length_error("event risk: support matrix too large");
  LinearProgram lp;
  lp.c.assign(n + 1, 0);
  lp.c[n] = 1;
  lp.a_eq = calx::linalg::Rectangular(1, n + 1);
  lp.b_eq = {1};
  lp.a_ub = calx::linalg::Rectangular(2 * d, n + 1);
  lp.b_ub.resize(2 * d);
  double nearest = std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < n; ++i) {
    lp.a_eq(0, i) = 1;
    double distance = 0;
    for (std::size_t j = 0; j < d; ++j) {
      const auto x = model.design(i, j + 1);
      distance = std::hypot(distance, x - z[j]);
      lp.a_ub(2 * j, i) = x;
      lp.a_ub(2 * j + 1, i) = -x;
    }
    nearest = std::min(nearest, distance);
  }
  if (!nearest) return {0, 0};
  for (std::size_t j = 0; j < d; ++j) {
    lp.a_ub(2 * j, n) = lp.a_ub(2 * j + 1, n) = -1;
    lp.b_ub[2 * j] = z[j];
    lp.b_ub[2 * j + 1] = -z[j];
  }
  const auto result = simplex(lp);
  if (result.status != LpStatus::optimal || !std::isfinite(result.value))
    throw std::runtime_error("event risk: unresolved convex support");
  return {nearest, std::max(0., result.value)};
}

struct Overlap {
  std::size_t outside_baseline, outside_comparison, outside_either;
  double retained_weight;                    // Jointly supported share of total target weight.
  std::optional<Contrast> restricted;        // Renormalized on jointly supported pairs.
  Interval baseline, comparison, difference; // Original target with extrapolations replaced by [0, 1].
};

// Two different sensitivity questions. Restriction changes the target.
// The intervals keep the original target, fixing only in-hull predictions.
inline Overlap assess_support(const Model& model, std::span<const Scenario> target, double tolerance = 1e-7) {
  Overlap result{};
  std::vector<RiskPair> retained;
  long double weight = 0, overlap = 0, p0 = 0, p1 = 0, outside0 = 0, outside1 = 0;
  for (const auto& [x0, x1, w] : target) {
    if (!(w > 0 && std::isfinite(w))) throw std::invalid_argument("event risk: invalid target weight");
    const auto a = support(model, x0).inside(tolerance), b = support(model, x1).inside(tolerance);
    const double u = a ? model.probability(x0) : 0., v = b ? model.probability(x1) : 0.;
    weight += w;
    p0 += static_cast<long double>(w) * u;
    p1 += static_cast<long double>(w) * v;
    if (!a) {
      outside0 += w;
      ++result.outside_baseline;
    }
    if (!b) {
      outside1 += w;
      ++result.outside_comparison;
    }
    if (a && b) {
      retained.push_back({u, v, w});
      overlap += w;
    } else
      ++result.outside_either;
  }
  if (!(weight > 0 && std::isfinite(weight))) throw std::invalid_argument("event risk: invalid target weights");
  if (!retained.empty()) result.restricted = standardize(retained);
  result.retained_weight = double(overlap / weight);
  result.baseline = {double(p0 / weight), double((p0 + outside0) / weight)};
  result.comparison = {double(p1 / weight), double((p1 + outside1) / weight)};
  result.difference = {double((p1 - p0 - outside0) / weight), double((p1 - p0 + outside1) / weight)};
  return result;
}

struct Resamples {
  std::size_t blocks;
  std::vector<Vector> coefficients;
  std::vector<Contrast> contrasts;
};

// A single independent exponential weight per adjacent block of years.
// Positive weights keep both tails of a time trend represented in every fit.
// Normalize the sum of case weights to the original row count because the
// amount of information matters to the Jeffreys penalty.
inline Resamples block_bootstrap(std::span<const Record> records, std::span<const Scenario> target, std::size_t length,
                                 std::size_t replicates, std::uint64_t seed, Options options = {}) {
  const auto n = records.size();
  if (!n || !length || length >= n || !replicates || replicates > std::numeric_limits<std::uint32_t>::max())
    throw std::invalid_argument("event risk: invalid bootstrap size");
  for (std::size_t i = 1; i < n; ++i)
    if (std::int64_t(records[i].year) - records[i - 1].year != 1)
      throw std::invalid_argument("event risk: need one record per consecutive year for block resampling");
  compare(fit(records, options), target); // Validate the unweighted model and contrast first.
  Resamples out{1 + (n - 1) / length, {}, {}};
  out.coefficients.reserve(replicates);
  out.contrasts.reserve(replicates);
  Vector weights(n);
  for (std::size_t draw = 0; draw < replicates; ++draw) {
    calx::random::Stream stream(seed, 0, 0, static_cast<std::uint32_t>(draw));
    double weight = 0;
    for (std::size_t i = 0; i < n; ++i) {
      if (i % length == 0) {
        do {
          weight = stream.exponential();
        } while (!(weight > 0));
      }
      weights[i] = weight;
    }
    const double average = std::accumulate(weights.begin(), weights.end(), 0.) / n;
    for (double& w : weights)
      w /= average;
    auto model = fit(records, options, weights);
    out.contrasts.push_back(compare(model, target));
    out.coefficients.push_back(std::move(model.coefficients));
  }
  return out;
}

// Equal-tail percentile interval. Linear interpolation between order statistics.
inline Interval percentile(Vector draws, double confidence = .95) {
  if (draws.size() < 2 || !(confidence > 0 && confidence < 1)) throw std::invalid_argument("event risk: invalid interval");
  detail::norm_inf(draws);
  std::sort(draws.begin(), draws.end());
  auto quantile = [&](double p) {
    const double k = (draws.size() - 1) * p;
    const auto i = static_cast<std::size_t>(k);
    return std::lerp(draws[i], draws[std::min(i + 1, draws.size() - 1)], k - i);
  };
  const double tail = (1 - confidence) / 2;
  return {quantile(tail), quantile(1 - tail)};
}

} // namespace climate::event_risk
