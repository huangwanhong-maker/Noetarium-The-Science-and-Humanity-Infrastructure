// Finite candidate policies for a tank upstream of a treatment transfer.
// The measured signal can be delayed, absent or biased. Concentrations
// used to account for actual load never enter the control decision.
#pragma once

#include "balance.hpp"

namespace civil_engineering::overflow {

struct Rule {
  double threshold_mg_l = 0;
  double reserve_fraction = 0;
  double until_seconds = 0;   // relative to the event start
  std::size_t lag_blocks = 1; // most recent available block is i-lag
};

namespace detail {
inline void validate(Rule rule) {
  positive(rule.threshold_mg_l);
  fraction(rule.reserve_fraction);
  positive(rule.until_seconds);
  if (!rule.lag_blocks) throw std::invalid_argument("overflow: lag must be at least one completed block");
}
} // namespace detail

// Retain pump throughput even if the tank already exceeds the current
// target. A missing reading falls back to passive admission.
inline Run control(Facility f, const Event& event, Rule rule) {
  detail::validate(rule);
  return detail::run(f, event, [&](std::size_t i, auto volume, auto time, const auto& p) {
    detail::Real target = f.capacity_m3;
    if (time < rule.until_seconds && i >= rule.lag_blocks) {
      const auto& signal = event[i - rule.lag_blocks].reading_mg_l;
      if (signal && *signal < rule.threshold_mg_l) target *= 1.L - rule.reserve_fraction;
    }
    return std::min(p.limit, p.pump + std::max(0.L, target - volume));
  });
}

struct Case {
  Facility facility;
  Event event;
  double weight = 1;
};
struct Fit {
  Rule rule;
  std::size_t index, feasible;
  double mean_captured_kg, mean_volume_m3, minimum_volume_ratio;
  double minimum_mean_advantage_kg;
};

// Optimize worst-case weighted mean advantage over passive operation,
// subject to a volume guarantee in every case. Allow independent relative
// errors in each accounting concentration while fixing sensor signals.
// At zero radius this maximizes weighted mean capture.
inline Fit train(const std::vector<Case>& cases, const std::vector<Rule>& rules, double minimum_volume_ratio = 0,
                 double relative_radius = 0) {
  detail::fraction(relative_radius);
  detail::fraction(minimum_volume_ratio);
  if (cases.empty() || rules.empty()) throw std::invalid_argument("overflow: training requires cases and rules");
  using detail::Real;
  Real weight = 0;
  std::vector<Run> baseline;
  for (const auto& c : cases) {
    if (!(c.weight > 0 && std::isfinite(c.weight)))
      throw std::invalid_argument("overflow: expected positive scenario weight");
    baseline.push_back(passive(c.facility, c.event));
    weight += c.weight;
  }
  if (!std::isfinite(weight)) throw std::overflow_error("overflow: rescale scenario weights");
  std::size_t count = 0, index = 0;
  Real best_mass = 0, best_volume = 0, best_ratio = 0, best_gain = 0;
  for (std::size_t j = 0; j < rules.size(); ++j) {
    Real mass = 0, volume = 0, ratio = 1, gain = 0;
    for (std::size_t i = 0; i < cases.size(); ++i) {
      const auto& c = cases[i];
      const auto run = control(c.facility, c.event, rules[j]);
      const auto v = baseline[i].admitted.m3;
      if (v) ratio = std::min(ratio, Real(run.admitted.m3) / v);
      Real advantage = 0;
      for (std::size_t k = 0; k < c.event.size(); ++k) {
        const Real difference = Real(run.steps[k].admitted.m3) - baseline[i].steps[k].admitted.m3;
        const Real change = difference * (Real(c.event[k].concentration_mg_l) / 1000);
        advantage += change - relative_radius * std::abs(change);
      }
      gain += advantage * (c.weight / weight);
      mass += run.admitted.kg * (c.weight / weight);
      volume += run.admitted.m3 * (c.weight / weight);
    }
    if (ratio + 8.L * std::numeric_limits<double>::epsilon() < minimum_volume_ratio) continue;
    if (!count || gain > best_gain || (gain == best_gain && volume > best_volume)) {
      best_gain = gain;
      index = j;
      best_mass = mass;
      best_volume = volume;
      best_ratio = ratio;
    }
    ++count;
  }
  if (!count) throw std::domain_error("overflow: no rule satisfies all training volume floors");
  return {rules[index],
          index,
          count,
          detail::number(best_mass),
          detail::number(best_volume),
          detail::number(best_ratio),
          detail::number(best_gain)};
}

} // namespace civil_engineering::overflow
