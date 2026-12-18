// A staged infrastructure or conservation response to a stress trajectory.
// At most one irreversible upgrade is possible per period. The authority
// can also buy a noisy binary report on the current pressure for next time.
#pragma once

#include "model.hpp"
#include <optional>

namespace policy::pathways {
struct Level {
  double allowance;
  Units spend; // resource charge to enter from the previous level
  double cost; // loss units to enter from the previous level
};
struct Monitor {
  double threshold, sensitivity, specificity;
  Units spend;
  double cost;
};
struct Period {
  Values pressure;
  double loss_per_excess, failure_margin;
  double discount = 1;  // multiplier for all loss increments in this period
  bool delayed = false; // upgrades effective next period
  std::optional<Monitor> monitor;
  Risk risk;
};
struct Infrastructure {
  Values prior;
  std::vector<Level> levels; // initial level zero is already installed
  std::vector<Period> periods;
  Units budget;
  Risk settlement;
};

namespace detail {
inline void nonnegative(double x) { require(std::isfinite(x) && x >= 0, "expected a nonnegative finite cost or margin"); }
} // namespace detail

inline Model capacity_model(const Infrastructure& project) {
  Model m{project.prior, {}, project.settlement, 0, project.budget};
  const auto& levels = project.levels;
  detail::require(!levels.empty() && levels.front().cost == 0 && levels.front().spend == 0,
                  "require a sunk initial level");
  for (std::size_t i = 0; i < levels.size(); ++i) {
    detail::require(std::isfinite(levels[i].allowance) && (i == 0 || levels[i].allowance > levels[i - 1].allowance),
                    "allowances must strictly increase");
    detail::nonnegative(levels[i].cost);
  }
  for (std::size_t t = 0; t < project.periods.size(); ++t) {
    const auto& p = project.periods[t];
    detail::nonnegative(p.loss_per_excess);
    detail::nonnegative(p.failure_margin);
    detail::nonnegative(p.discount);
    detail::require(p.pressure.size() == m.prior.size(), "one pressure per scenario");
    for (double x : p.pressure)
      detail::require(std::isfinite(x), "invalid pressure");
    Test test;
    if (p.monitor) {
      detail::require(t + 1 < project.periods.size(), "a monitoring decision needs a later response period");
      const auto& instrument = *p.monitor;
      detail::nonnegative(instrument.cost);
      detail::unit(instrument.sensitivity);
      detail::unit(instrument.specificity);
      detail::require(std::isfinite(instrument.threshold), "invalid instrument threshold");
      test.signals = {"low", "high"};
      for (double v : p.pressure) {
        const double high = v > instrument.threshold ? instrument.sensitivity : 1 - instrument.specificity;
        test.likelihood.push_back({1 - high, high});
      }
    }
    Stage s{{}, p.risk};
    for (std::size_t i = 0; i < levels.size(); ++i) {
      for (std::size_t j = i; j < levels.size() && j <= i + 1; ++j) {
        const bool upgrade = i != j;
        const double allowance = levels[p.delayed ? i : j].allowance;
        auto add = [&](bool observe) {
          Action a;
          a.from = i;
          a.to = j;
          a.name = upgrade ? "upgrade" : "hold";
          a.spend = upgrade ? levels[j].spend : 0;
          double cost = upgrade ? levels[j].cost : 0;
          if (observe) {
            if (p.monitor->spend > std::numeric_limits<Units>::max() - a.spend)
              throw std::overflow_error("resource cost overflow");
            a.spend += p.monitor->spend;
            cost += p.monitor->cost;
            a.name += " and monitor";
            a.observation = test;
          }
          for (double v : p.pressure) {
            const double excess = detail::number(static_cast<long double>(v) - allowance);
            a.loss.push_back(detail::number(p.discount * (cost + p.loss_per_excess * std::max(0., excess))));
            a.breach.push_back(excess > p.failure_margin);
          }
          s.actions.push_back(std::move(a));
        };
        add(false);
        if (p.monitor) add(true);
      }
    }
    m.stages.push_back(std::move(s));
  }
  detail::validate(m);
  return m;
}
} // namespace policy::pathways
