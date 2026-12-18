// Adaptive investment pathways under deep uncertainty. See pathways.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <climate_risk/exposure.hpp>
#include <climate/two_layer/two_layer.hpp>

namespace climate_risk::pathways {

// A year in a physical scenario. Only the signal is known at decision time.
// Alternatives are indexed consistently across all years and futures.
// Alternative zero is the maintain-current-service counterfactual.
struct Year {
  double observed;
  std::vector<exposure::Impact> impacts;
};
using Scenario = std::vector<Year>;

struct Action {
  std::size_t alternative;
  double trigger;
  std::size_t consecutive, lead; // years above or at trigger, whole years to delivery
  double investment;             // incremental payment at commitment
  double annual_cost;            // total incremental operating cost after delivery
};
using Pathway = std::vector<Action>;

struct Record {
  std::size_t alternative;
  std::optional<std::size_t> committed; // index into Pathway
  double investment, annual_cost, loss, person_days, worst_group_days;
};

struct Outcome {
  std::vector<Record> history;
  double baseline = 0, residual = 0, capital = 0, operations = 0; // present values
  double person_days = 0, baseline_person_days = 0, peak_group_days = 0;
  std::size_t years_above_target = 0;
  bool under_construction = false;
  double total() const { return residual + capital + operations; }
  double net_benefit() const { return baseline - total(); }
  std::optional<double> benefit_cost() const {
    if (capital + operations == 0) return std::nullopt;
    return (baseline - residual) / (capital + operations);
  }
};

namespace detail {
inline bool amount(double v) { return v >= 0 && std::isfinite(v); }
inline double worst(const exposure::Impact& v) {
  if (!(amount(v.direct_loss) && amount(v.person_days) && amount(v.people) && v.people > 0 && !v.group_days.empty()))
    throw std::invalid_argument("pathway: incomplete impacts");
  for (double d : v.group_days)
    if (!(d >= 0 && d <= 366)) throw std::invalid_argument("pathway: invalid group interruption");
  const double max = *std::max_element(v.group_days.begin(), v.group_days.end());
  const double min = *std::min_element(v.group_days.begin(), v.group_days.end());
  const double average = v.person_days / v.people;
  if (average < min - 1e-10 || average > max + 1e-10) throw std::invalid_argument("pathway: inconsistent person-days");
  return max;
}
} // namespace detail

inline Outcome evaluate(std::span<const Year> years, std::span<const Action> actions, double rate, double group_target) {
  if (years.empty() || !detail::amount(rate) || !detail::amount(group_target) || years.front().impacts.empty())
    throw std::invalid_argument("pathway: missing horizon or invalid rate or target");
  for (const auto& a : actions)
    if (!(a.alternative < years.front().impacts.size() && std::isfinite(a.trigger) && a.consecutive &&
          detail::amount(a.investment) && detail::amount(a.annual_cost)))
      throw std::invalid_argument("pathway: invalid action");
  Outcome out;
  std::size_t current = 0, next = 0, count = 0, remaining = 0;
  double operating = 0, discount = 1;
  for (const auto& year : years) {
    if (!std::isfinite(year.observed) || year.impacts.size() != years.front().impacts.size())
      throw std::invalid_argument("pathway: incomplete scenario");
    const auto& base = year.impacts.front();
    for (const auto& v : year.impacts) {
      detail::worst(v);
      if (v.people != base.people || v.group_days.size() != years.front().impacts.front().group_days.size())
        throw std::invalid_argument("pathway: mismatched service population");
    }
    const auto deliver = [&] {
      current = actions[next].alternative;
      operating = actions[next].annual_cost;
      ++next;
      count = 0;
    };
    if (remaining && --remaining == 0) deliver();
    std::optional<std::size_t> commit;
    double payment = 0;
    if (remaining == 0 && next < actions.size()) {
      const auto& a = actions[next];
      count = year.observed >= a.trigger ? count + 1 : 0;
      if (count >= a.consecutive) {
        commit = next;
        payment = a.investment;
        remaining = a.lead;
        if (remaining == 0) deliver();
      }
    }
    const auto& v = year.impacts[current];
    const auto d = detail::worst(v);
    out.history.push_back({current, commit, payment, operating, v.direct_loss, v.person_days, d});
    out.capital += discount * payment;
    discount /= 1 + rate;
    out.operations += discount * operating;
    out.baseline += discount * base.direct_loss;
    out.residual += discount * v.direct_loss;
    out.person_days += v.person_days;
    out.baseline_person_days += base.person_days;
    out.peak_group_days = std::max(d, out.peak_group_days);
    out.years_above_target += d > group_target;
  }
  out.under_construction = remaining > 0;
  if (!std::isfinite(out.total() + out.baseline + out.person_days + out.baseline_person_days))
    throw std::overflow_error("pathway: nonfinite outcome");
  return out;
}

struct Stress {
  std::vector<Outcome> futures;
  double max_regret = 0, worst_cost = 0, worst_person_days = 0;
  std::size_t regret_scenario = 0, max_years_above_target = 0;
  bool dominated = false;
};
struct Comparison {
  std::vector<Stress> alternatives;
  std::vector<double> best_by_future;
  std::optional<std::size_t> minimax_regret; // among plans satisfying the service guardrail in every future
};

inline Comparison compare(std::span<const Scenario> futures, std::span<const Pathway> plans, double rate,
                          double group_target, std::size_t allowed_misses) {
  if (futures.empty() || plans.empty()) throw std::invalid_argument("pathway: empty stress test");
  Comparison out;
  out.alternatives.resize(plans.size());
  for (const auto& year : futures)
    if (year.size() != futures.front().size()) throw std::invalid_argument("pathway: inconsistent horizon");
  for (std::size_t k = 0; k < futures.size(); ++k) {
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < plans.size(); ++i) {
      auto& a = out.alternatives[i];
      auto result = evaluate(futures[k], plans[i], rate, group_target);
      a.worst_cost = std::max(a.worst_cost, result.total());
      a.worst_person_days = std::max(a.worst_person_days, result.person_days);
      a.max_years_above_target = std::max(a.max_years_above_target, result.years_above_target);
      best = std::min(best, result.total());
      a.futures.push_back(std::move(result));
    }
    out.best_by_future.push_back(best);
  }
  // Regret is relative to the cheapest submitted decision in that future,
  // even if that decision does not pass the service screen across all futures.
  for (std::size_t i = 0; i < plans.size(); ++i) {
    auto& a = out.alternatives[i];
    for (std::size_t k = 0; k < futures.size(); ++k) {
      const double r = a.futures[k].total() - out.best_by_future[k];
      if (r > a.max_regret) {
        a.max_regret = r;
        a.regret_scenario = k;
      }
    }
    if (a.max_years_above_target <= allowed_misses &&
        (!out.minimax_regret || a.max_regret < out.alternatives[*out.minimax_regret].max_regret))
      out.minimax_regret = i;
  }
  for (auto& a : out.alternatives)
    for (const auto& b : out.alternatives) {
      bool at_least = true, strict = false;
      for (std::size_t k = 0; k < futures.size(); ++k) {
        const auto& x = a.futures[k];
        const auto& y = b.futures[k];
        at_least &=
            y.total() <= x.total() && y.person_days <= x.person_days && y.years_above_target <= x.years_above_target;
        strict |= y.total() < x.total() || y.person_days < x.person_days || y.years_above_target < x.years_above_target;
      }
      if (at_least && strict) {
        a.dominated = true;
        break;
      }
    }
  return out;
}

// Illustrative climate linkage. Responses and observed signals can instead be
// supplied directly from local projections, hydraulic models or event catalogues.
inline Scenario forcing_step(const climate::two_layer::TwoLayerParams& thermal, double forcing,
                             const hazards::Trend& local, std::span<const exposure::Group> groups,
                             std::span<const double> reductions, std::size_t duration, double asset_growth = 0,
                             double population_growth = 0) {
  if (!(climate::two_layer::valid_params(thermal) && std::isfinite(forcing) && duration && !reductions.empty() &&
        reductions.front() == 0 && asset_growth > -1 && population_growth > -1 &&
        std::isfinite(asset_growth + population_growth)))
    throw std::invalid_argument("pathway: invalid forcing, duration, baseline or growth");
  Scenario scenario;
  std::vector<exposure::Group> exposed(groups.begin(), groups.end());
  for (std::size_t i = 0; i < duration; ++i) {
    const auto warming = [&](double t) { return climate::two_layer::step_response_exact(thermal, forcing, t).T; };
    // The two thermal modes cancel at t=0. Preserve the exact zero for trigger comparisons.
    Year year{i == 0 ? 0. : warming(double(i)), {}};
    const auto peak = local(warming(i + .5));
    for (const double r : reductions)
      year.impacts.push_back(exposure::impacts(peak, exposed, r));
    scenario.push_back(std::move(year));
    for (auto& g : exposed) {
      g.assets *= 1 + asset_growth;
      g.people *= 1 + population_growth;
    }
  }
  return scenario;
}

} // namespace climate_risk::pathways
