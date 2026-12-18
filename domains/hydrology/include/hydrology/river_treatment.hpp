// A common source intervention across several hydraulic or climate cases.
// Solve successively tighter LPs, separating them by the continuous sag.
#pragma once
#include "river_oxygen.hpp"
#include <calx/optimisation/linear_programming.hpp>
#include <set>

namespace hydrology::oxygen {
struct Control {
  std::size_t reach, inlet;                  // one local inflow, stable indices across scenarios
  double carbon_fraction, nitrogen_fraction; // maximum fractions removed
  double cost;                               // at full use, linear between zero and full
};
struct Location {
  std::size_t scenario, reach;
  double days;
};
struct Treatment {
  std::vector<double> fractions; // share of each intervention used
  double cost = 0;
  std::vector<Network> outcomes;
  std::vector<Location> cuts;
  double worst_shortfall_mg_l = 0;
};

namespace detail {
inline void controls(const Scenario& s, std::span<const Control> options) {
  std::set<std::pair<std::size_t, std::size_t>> sources;
  for (auto c : options) {
    require(c.reach < s.reaches.size() && c.inlet < s.reaches[c.reach].local.size(), "oxygen: unknown controlled source");
    validate(s.reaches[c.reach].local[c.inlet].water, {});
    require(sources.emplace(c.reach, c.inlet).second, "oxygen: specify each controlled source only once");
    require(c.carbon_fraction >= 0 && c.carbon_fraction <= 1 && c.nitrogen_fraction >= 0 && c.nitrogen_fraction <= 1,
            "oxygen: removal fractions outside [0, 1]");
    positive(c.cost);
  }
}

inline Network replay(Scenario s, std::span<const Control> options, std::span<const double> fractions) {
  for (std::size_t j = 0; j < options.size(); ++j) {
    const auto c = options[j];
    auto& w = s.reaches[c.reach].local[c.inlet].water;
    w.carbon *= 1 - c.carbon_fraction * fractions[j];
    w.nitrogen *= 1 - c.nitrogen_fraction * fractions[j];
  }
  return route(s);
}

// Oxygen improvement and residual demands removed, all in mg/L. Propagating
// a positive response avoids subtracting nearly identical treated profiles.
inline Water response(Water delta, const Rates& r, long double t) {
  const long double o = delta.oxygen, c = delta.carbon, n = delta.nitrogen;
  return {checked(o * std::exp(-r.exchange * t) + c * r.carbon * kernel(r.carbon, r.exchange, t) +
                  n * r.nitrogen * kernel(r.nitrogen, r.exchange, t)),
          checked(c * std::exp(-r.carbon * t)), checked(n * std::exp(-r.nitrogen * t))};
}

inline double gain(const Scenario& s, const Network& baseline, const Control& c, const Location& point) {
  if (c.reach > point.reach) return 0;
  std::vector<Water> changes(point.reach + 1);
  for (std::size_t j = c.reach; j <= point.reach; ++j) {
    const auto& reach = s.reaches[j];
    const auto q = baseline.segments[j].inlet.m3_s;
    Water delta{};
    if (j == c.reach) {
      const auto& f = reach.local[c.inlet];
      delta.carbon = f.water.carbon * c.carbon_fraction * (f.m3_s / q);
      delta.nitrogen = f.water.nitrogen * c.nitrogen_fraction * (f.m3_s / q);
    }
    for (auto u : reach.upstream) {
      const double share = baseline.segments[u].inlet.m3_s / q;
      delta.oxygen += changes[u].oxygen * share;
      delta.carbon += changes[u].carbon * share;
      delta.nitrogen += changes[u].nitrogen * share;
    }
    changes[j] = response(delta, reach.rates, j == point.reach ? point.days : reach.travel_days);
  }
  return changes.back().oxygen;
}
} // namespace detail

inline Network treated(const Scenario& s, std::span<const Control> options, std::span<const double> fractions) {
  detail::controls(s, options);
  detail::require(fractions.size() == options.size(), "oxygen: one fraction per control");
  for (auto x : fractions)
    detail::require(x >= 0 && x <= 1, "oxygen: treatment fraction outside [0, 1]");
  return detail::replay(s, options, fractions);
}

// Empty only for physical infeasibility (full treatment cannot suffice).
// LP or iteration failures throw instead of returning partial designs.
inline std::optional<Treatment> least_cost(std::span<const Scenario> cases, std::span<const Control> options,
                                           double tolerance_mg_l = 1e-8, std::size_t max_cuts = 200) {
  using namespace detail;
  using namespace calx::optimisation;
  positive(tolerance_mg_l);
  require(!cases.empty() && max_cuts > 0, "oxygen: missing cases or cut limit");
  std::vector<Network> baseline;
  for (const auto& s : cases) {
    controls(s, options);
    baseline.push_back(route(s));
  }
  const std::vector<double> full(options.size(), 1.);
  for (const auto& s : cases)
    for (const auto& reach : replay(s, options, full).segments)
      if (s.floor_mg_l - reach.profile.minimum_mg_l > tolerance_mg_l) return std::nullopt;

  Treatment plan;
  plan.fractions.resize(options.size());
  LinearProgram lp;
  lp.upper = full;
  double scale = 0;
  for (auto c : options)
    scale = std::max(scale, c.cost);
  for (auto c : options)
    lp.c.push_back(c.cost / scale);
  std::vector<std::vector<double>> rows;
  for (;;) {
    // At every iteration recompute the minima on the actual treated network.
    Location point{};
    plan.outcomes.clear();
    plan.worst_shortfall_mg_l = 0;
    for (std::size_t i = 0; i < cases.size(); ++i) {
      const auto& s = cases[i];
      plan.outcomes.push_back(replay(s, options, plan.fractions));
      for (std::size_t j = 0; j < s.reaches.size(); ++j) {
        const auto& p = plan.outcomes.back().segments[j].profile;
        const double shortfall = checked(s.floor_mg_l - p.minimum_mg_l);
        if (shortfall > plan.worst_shortfall_mg_l) {
          plan.worst_shortfall_mg_l = shortfall;
          point = {i, j, p.critical_days};
        }
      }
    }
    if (plan.worst_shortfall_mg_l <= tolerance_mg_l) return plan;
    if (plan.cuts.size() >= max_cuts) throw std::length_error("oxygen: treatment cut limit exceeded");
    plan.cuts.push_back(point);
    const auto& s = cases[point.scenario];
    const auto& network = baseline[point.scenario];
    const auto& reach = s.reaches[point.reach];
    const auto inlet = network.segments[point.reach].inlet.water;
    const double deficit = checked(s.floor_mg_l - Profile(inlet, reach.rates).oxygen(point.days));
    std::vector<double> row;
    double total = 0;
    for (auto c : options) {
      const auto change = gain(s, network, c, point);
      row.push_back(-change);
      total = checked(total + change);
    }
    if (total == 0 || deficit <= 0 || deficit - total > tolerance_mg_l)
      throw std::runtime_error("oxygen: treatment sensitivity unresolved");
    for (auto& x : row)
      x /= total;
    rows.push_back(std::move(row));
    lp.a_ub = calx::linalg::Rectangular::from_rows(rows);
    lp.b_ub.push_back(-std::min(1., deficit / total));
    auto solution = simplex(lp, {1e-11, 0});
    if (solution.status != LpStatus::optimal) throw std::runtime_error("oxygen: treatment LP failed");
    plan.cost = 0;
    for (std::size_t j = 0; j < options.size(); ++j) {
      const auto x = solution.x.at(j);
      if (!(x >= -1e-9 && x <= 1 + 1e-9)) throw std::runtime_error("oxygen: treatment outside feasible range");
      plan.fractions[j] = std::clamp(x, 0., 1.);
      plan.cost = checked(plan.cost + options[j].cost * plan.fractions[j]);
    }
  }
}
} // namespace hydrology::oxygen
