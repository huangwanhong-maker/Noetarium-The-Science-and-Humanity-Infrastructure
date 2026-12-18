// Bounds on Y(offer)-Y(control) among those selected under both.
// Sharp for a specified finite population law, conservative outer
// bounds for confidence regions. Outcomes can be negative or discrete.
#pragma once

#include "allocation.hpp"

namespace economics::principal {
namespace detail {
inline Curve means(const Cell& g, bool maximum) {
  const auto& treatment = maximum ? g.offer.top : g.offer.bottom;
  const auto& control = maximum ? g.control.bottom : g.control.top;
  Curve terms;
  std::size_t a = 0, b = 0;
  Real x = 0, y = 0;
  while (a < treatment.size() && b < control.size()) {
    if (!x) x = treatment[a].mass;
    if (!y) y = control[b].mass;
    const auto amount = std::min(x, y);
    const auto slope = static_cast<Real>(treatment[a].value) - control[b].value;
    terms.push_back({amount, slope});
    x -= amount;
    y -= amount;
    if (!x) ++a;
    if (!y) ++b;
  }
  return terms;
}

// Maximum partial matching for a threshold event. For a gain, process
// controls from low to high. A treated outcome failing the threshold
// cannot help any later control. Match the smallest qualifying outcome.
// Reverse the order for the complement, including ties in just one event.
inline Real matching(const Cell& g, double threshold, bool inclusive, bool gain) {
  // To maximize gains use the lowest controls and highest offers.
  // For the complement, the ordered marginal envelopes swap roles.
  const auto& control = gain ? g.control.bottom : g.control.top;
  const auto& treatment = gain ? g.offer.top : g.offer.bottom;
  std::size_t a = 0, b = treatment.size();
  Real selected = 0, x = 0, y = 0;
  while (a < control.size() && b > 0) {
    const auto& entry = treatment[b - 1];
    const auto diff = entry.value - control[a].value;
    const bool qualifies = inclusive ? diff >= threshold : diff > threshold;
    if (qualifies != gain) {
      --b;
      y = 0;
      continue;
    }
    if (!x) x = control[a].mass;
    if (!y) y = entry.mass;
    const auto amount = std::min(x, y);
    selected += amount;
    x -= amount;
    y -= amount;
    if (!x) ++a;
    if (!y) --b;
  }
  return std::min(g.high, selected);
}

inline Curve gains(const Cell& g, bool maximum, double threshold, bool inclusive) {
  const Real bound = matching(g, threshold, inclusive, maximum);
  // Any partial matching can be completed to mass p<=min(r0,r1)
  // by coupling the unused submeasures arbitrarily.
  return maximum ? Curve{{bound, 1}, {g.high - bound, 0}} : Curve{{bound, 0}, {g.high - bound, 1}};
}
} // namespace detail

inline Bounds mean(const Study& study) { return detail::optimize(study, detail::means); }

// Probability of a strict gain above threshold by default. If inclusive,
// count gains equal to the threshold as well.
inline Bounds benefit(const Study& study, double threshold = 0, bool inclusive = false) {
  if (!std::isfinite(threshold)) throw std::invalid_argument("principal: finite threshold required");
  return detail::optimize(
      study, [&](const auto& cell, bool maximum) { return detail::gains(cell, maximum, threshold, inclusive); });
}

// Pointwise bounds on the left quantile inf{d : P(gain<=d)>=q}.
// Enumerate distinct-support pairs only on small discrete outcomes.
// For larger samples report CDF/gain probabilities at policy thresholds.
inline Bounds quantile(const Study& study, double q, std::size_t pair_budget = 1000000) {
  if (!(0 < q && q <= 1)) throw std::invalid_argument("principal: quantile in (0,1] required");
  std::vector<double> points;
  for (const auto& g : study.cells()) {
    if (!g.high) continue;
    for (bool reverse : {false, true}) {
      if (reverse && !study.is_confidence_region()) continue;
      const auto& control = reverse ? g.control.top : g.control.bottom;
      const auto& treatment = reverse ? g.offer.bottom : g.offer.top;
      if (!control.empty() && treatment.size() > (pair_budget - points.size()) / control.size())
        throw std::length_error("principal: quantile pair budget exceeded");
      for (const auto& x : control)
        for (const auto& y : treatment)
          points.push_back(detail::finite(static_cast<detail::Real>(y.value) - x.value));
    }
  }
  if (points.empty()) throw std::domain_error("principal: no positive common population");
  std::sort(points.begin(), points.end());
  points.erase(std::unique(points.begin(), points.end()), points.end());
  const auto invert = [&](bool upper) {
    std::size_t a = 0, b = points.size() - 1;
    const auto survival = [&](double d) {
      const auto result = benefit(study, d);
      return upper ? result.upper : result.lower;
    };
    while (a < b) {
      const auto mid = a + (b - a) / 2;
      // Fixed overlap constraints and empirical rates can represent
      // the same mass a few ulps apart, including at the top quantile.
      constexpr auto resolution = 8.L * std::numeric_limits<double>::epsilon();
      if (survival(points[mid]).value <= (1.L - q) + resolution)
        b = mid;
      else
        a = mid + 1;
    }
    // For the upper quantile use the allocation attaining maximum
    // survival just below the breakpoint. At the breakpoint itself all
    // admissible laws reach q. For the lower use the first attainable CDF.
    auto witness = survival(points[a - (upper && a > 0 ? 1 : 0)]);
    witness.value = points[a];
    return witness;
  };
  return {invert(false), invert(true)};
}

} // namespace economics::principal
