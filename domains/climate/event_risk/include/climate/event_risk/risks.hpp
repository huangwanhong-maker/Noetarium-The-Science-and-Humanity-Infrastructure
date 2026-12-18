// Marginal event probabilities, identified bounds and independent-ensemble inference.
#pragma once

#include <calx/special_functions/gamma.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>

namespace climate::event_risk {

struct Interval {
  double lower, upper;
};
struct RiskPair {
  double baseline, comparison;
  double weight = 1;
};

struct Contrast {
  double baseline, comparison, difference;
  std::optional<double> ratio;    // comparison / baseline
  std::optional<double> fraction; // (comparison - baseline) / comparison, signed
  Interval induced, prevented;    // Identification regions under a potential-outcome interpretation.
  std::optional<Interval> necessary, sufficient;
  bool compatible_with_no_prevention;
};

namespace detail {
inline std::optional<double> divide(double a, double b) {
  if (b == 0) return std::nullopt;
  const auto q = a / b;
  if (!std::isfinite(q)) throw std::overflow_error("event risk: ratio overflow");
  return q;
}
inline std::optional<Interval> conditional(Interval bounds, double denominator) {
  if (!denominator) return std::nullopt;
  return Interval{std::clamp(bounds.lower / denominator, 0., 1.), std::clamp(bounds.upper / denominator, 0., 1.)};
}
} // namespace detail

// Scenarios share the same pre-exposure strata and target weights. Average
// the marginal risks first. Bound unobserved joint outcomes within strata.
inline Contrast standardize(std::span<const RiskPair> pairs) {
  long double total = 0, p0 = 0, p1 = 0, new_low = 0, new_high = 0, prevent_low = 0, prevent_high = 0, q0 = 0;
  bool monotone = true;
  for (const auto& [a, b, w] : pairs) {
    if (!(a >= 0 && a <= 1 && b >= 0 && b <= 1 && w > 0 && std::isfinite(w)))
      throw std::invalid_argument("event risk: invalid stratum");
    const long double weight = w;
    total += weight;
    p0 += weight * a;
    p1 += weight * b;
    q0 += weight * (1 - a);
    new_low += weight * std::max(0., b - a);
    new_high += weight * std::min(b, 1 - a);
    prevent_low += weight * std::max(0., a - b);
    prevent_high += weight * std::min(a, 1 - b);
    monotone &= b >= a;
  }
  if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("event risk: invalid target weights");
  const double a = double(p0 / total), b = double(p1 / total), d = double((p1 - p0) / total);
  const Interval introduced{double(new_low / total), double(new_high / total)};
  const Interval prevented{double(prevent_low / total), double(prevent_high / total)};
  return {a,
          b,
          d,
          detail::divide(b, a),
          detail::divide(d, b),
          introduced,
          prevented,
          detail::conditional(introduced, b),
          detail::conditional(introduced, double(q0 / total)),
          monotone};
}

struct Counts {
  std::uint32_t events, trials;
};
struct EnsembleComparison {
  Contrast observed;
  Interval baseline, comparison, difference, ratio, fraction;
};

namespace detail {
inline double beta_lower(double p, double a, double b) {
  double lo = 0, hi = 1;
  for (int i = 0; i < 120; ++i) {
    const auto mid = std::midpoint(lo, hi);
    const auto q = calx::special_functions::beta_i(a, b, mid);
    if (!(q >= 0 && q <= 1)) throw std::runtime_error("event risk: unresolved binomial interval");
    if (q < p)
      lo = mid;
    else
      hi = mid;
  }
  return std::midpoint(lo, hi);
}
inline Interval clopper(Counts c, double tail) {
  const double y = c.events, f = double(c.trials) - y;
  if (!c.trials || c.events > c.trials) throw std::invalid_argument("event risk: invalid ensemble");
  return {y ? beta_lower(tail, y, f + 1) : 0., f ? 1 - beta_lower(tail, f, y + 1) : 1.};
}
} // namespace detail

// Conservative joint coverage from a Bonferroni rectangle of exact
// Clopper-Pearson intervals. No artificial events are added to empty cells.
inline EnsembleComparison compare_ensembles(Counts baseline, Counts comparison, double confidence = .95) {
  if (!(confidence > 0 && confidence < 1)) throw std::invalid_argument("event risk: invalid confidence");
  const double tail = (1 - confidence) / 4;
  const auto a = detail::clopper(baseline, tail), b = detail::clopper(comparison, tail);
  constexpr double inf = std::numeric_limits<double>::infinity();
  const auto observed = standardize(
      std::array{RiskPair{double(baseline.events) / baseline.trials, double(comparison.events) / comparison.trials}});
  return {observed,
          a,
          b,
          {b.lower - a.upper, b.upper - a.lower},
          {b.lower / a.upper, a.lower ? b.upper / a.lower : inf},
          {b.lower ? 1 - a.upper / b.lower : -inf, 1 - a.lower / b.upper}};
}

} // namespace climate::event_risk
