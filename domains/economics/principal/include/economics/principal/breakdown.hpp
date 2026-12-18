// How often would an offer have to remove someone from the selected
// sample to permit an effect at or below the proposed benchmark?
#pragma once

#include "effects.hpp"
#include <optional>

namespace economics::principal {

struct Breakdown {
  double lost;  // P(S0=1,S1=0) in the target population
  double added; // P(S0=0,S1=1)
  Endpoint endpoint;
};

namespace detail {
template <class Build> std::optional<Breakdown> breakdown(const Study& study, double target, Build build) {
  if (study.is_confidence_region() || !std::isfinite(target))
    throw std::invalid_argument("principal: breakdown requires specified margins and a finite target");
  const auto schedule = plan(study, false, build);
  const auto lower = study.minimum_mass(), upper = study.maximum_mass();
  Real control = 0, offer = 0;
  for (const auto& g : study.cells()) {
    control += g.weight * g.control.high;
    offer += g.weight * g.offer.high;
  }
  // At overlap t and sharp lower numerator a(t), the desired event
  // is feasible exactly when a(t)-target*t <= 0. Find the last
  // feasible point along this piecewise linear curve.
  Real t = schedule.base, a = schedule.constant, best_mass = 0, best = 0;
  const auto accept = [&](Real x, Real value) {
    if (x > 0 && x + tolerance >= lower && x >= best_mass && static_cast<double>(value / x) <= target) {
      best_mass = x;
      best = value / x;
    }
  };
  accept(t, a);
  for (const auto& p : schedule.pieces) {
    if (t >= upper) break;
    const auto size = std::min(upper - t, p.width);
    const auto left = a - t * target;
    const auto slope = p.slope - target;
    if (left <= 0 && slope > 0 && left + size * slope > 0) {
      const auto point = t - left / slope;
      if (point > 0 && point + tolerance >= lower && point >= best_mass) {
        best_mass = point;
        best = target;
      }
    }
    t += size;
    a += size * p.slope;
    accept(t, a);
  }
  if (!best_mass) return std::nullopt;
  return Breakdown{finite(std::max(0.L, control - best_mass)), finite(std::max(0.L, offer - best_mass)),
                   witness(study, schedule, best, best_mass)};
}
} // namespace detail

// Retains all caps and overall restrictions supplied to the study.
// Remove any cap whose breaking point is being investigated.
inline std::optional<Breakdown> mean_at_most(const Study& study, double target = 0) {
  return detail::breakdown(study, target, detail::means);
}
inline std::optional<Breakdown> benefit_at_most(const Study& study, double target, double threshold = 0,
                                                bool inclusive = false) {
  detail::probability(target);
  if (!std::isfinite(threshold)) throw std::invalid_argument("principal: finite threshold required");
  return detail::breakdown(
      study, target, [&](const auto& cell, bool maximum) { return detail::gains(cell, maximum, threshold, inclusive); });
}
} // namespace economics::principal
