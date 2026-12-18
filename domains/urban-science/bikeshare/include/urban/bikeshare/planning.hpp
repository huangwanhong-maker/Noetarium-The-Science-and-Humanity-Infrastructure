// Exact initial inventory targets under a shared bike budget. A move transfers
// one bicycle from some donor station to another station before the forecast.
#pragma once
#include "station.hpp"
#include <optional>

namespace urban::bikeshare {
struct Station {
  std::size_t initial = 0;
  std::vector<Curve> scenarios;
  double priority = 1;                                                // cost per unserved individual request
  std::size_t change_limit = std::numeric_limits<std::size_t>::max(); // total added or removed here
};
enum class Goal { least_loss, max_min };
struct Policy {
  std::size_t moves = 0;
  Goal goal = Goal::least_loss;
  double minimum_fill = 0;
};
struct ScenarioSummary {
  double lost_pickups = 0, lost_returns = 0;
  double affected_stations = 0; // expected number with at least one blocked request
  double minimum_fill = 1;
};
struct Plan {
  std::vector<std::size_t> targets;
  std::size_t moved = 0;
  double expected_cost = 0, minimum_fill = 1;
  std::vector<ScenarioSummary> scenarios;
};
struct Result {
  double attainable_fill = 0; // largest common directional service fraction
  std::optional<Plan> plan;
};

namespace detail {
inline double fill(const Curve& c, const Outcome& y) {
  auto direction = [](double demand, double loss) { return demand > 0 ? probability(1 - Real(loss) / demand) : 1.; };
  return std::min(direction(c.attempted.pickups, y.lost_pickups), direction(c.attempted.returns, y.lost_returns));
}
struct Choice {
  std::size_t target, add, take;
  double floor;
  Real cost;
};
using Options = std::vector<Choice>;

inline std::vector<Options> alternatives(std::span<const Station> stations, std::span<const double> mass, Policy p,
                                         std::size_t& budget) {
  require(!stations.empty() && !mass.empty(), "bikeshare: missing stations or demand scenarios");
  require((p.goal == Goal::least_loss || p.goal == Goal::max_min) && p.minimum_fill >= 0 && p.minimum_fill <= 1,
          "bikeshare: invalid allocation goal or floor");
  Real total = 0;
  for (double v : mass) {
    require(std::isfinite(v) && v >= 0, "bikeshare: invalid scenario mass");
    total += v;
  }
  require(total > 0 && std::isfinite(total), "bikeshare: zero or invalid scenario mass");
  std::size_t bikes = 0, space = 0;
  double horizon = 0;
  for (const auto& s : stations) {
    require(s.priority > 0 && std::isfinite(s.priority) && s.scenarios.size() == mass.size(),
            "bikeshare: inconsistent station");
    auto n = s.scenarios.front().start.size();
    require(n > 1 && s.initial < n, "bikeshare: initial stock exceeds usable capacity");
    for (const auto& c : s.scenarios) {
      validate(c);
      if (!horizon) horizon = c.hours;
      require(c.start.size() == n && same_horizon(c.hours, horizon), "bikeshare: unmatched scenario capacity or horizon");
    }
    bikes += std::min({s.initial, p.moves - bikes, s.change_limit});
    space += std::min({n - 1 - s.initial, p.moves - space, s.change_limit});
  }
  budget = std::min(bikes, space);
  std::vector<Options> menu;
  for (const auto& s : stations) {
    Options choices;
    for (std::size_t x = 0; x < s.scenarios.front().start.size(); ++x) {
      Choice choice{x, x > s.initial ? x - s.initial : 0, x < s.initial ? s.initial - x : 0, 1, 0};
      for (std::size_t j = 0; j < mass.size(); ++j) {
        const auto& c = s.scenarios[j];
        const auto& y = c.start[x];
        choice.floor = std::min(choice.floor, fill(c, y));
        require(y.any_denial >= 0 && y.any_denial <= 1, "bikeshare: invalid denial probability");
        choice.cost += (mass[j] / total) * s.priority * y.lost();
      }
      number(choice.cost);
      if (std::max(choice.add, choice.take) <= std::min(s.change_limit, budget)) choices.push_back(choice);
    }
    menu.push_back(std::move(choices));
  }
  return menu;
}
} // namespace detail

// Stage states count gross stock added and removed. Only a final diagonal
// state conserves the fleet. Maximize the floor first, then minimize cost
// with that threshold (or the user's floor). One lexicographic pass can
// wrongly discard a cheaper prefix when a later station sets the minimum.
inline Result rebalance(std::span<const Station> stations, std::span<const double> mass, Policy policy) {
  using namespace detail;
  std::size_t budget = 0;
  auto menu = alternatives(stations, mass, policy, budget);
  require(budget < std::vector<Real>{}.max_size() && budget + 1 <= std::vector<Real>{}.max_size() / (budget + 1),
          "bikeshare: oversized allocation state");
  auto side = budget + 1, states = side * side;
  auto each = [&](std::size_t i, std::size_t old, auto update) {
    for (const auto& x : menu[i]) {
      if (x.add > budget - old / side || x.take > budget - old % side) continue;
      update(x, old + x.add * side + x.take);
    }
  };
  Series floors(states, -1), next(states);
  floors[0] = 1;
  for (std::size_t i = 0; i < menu.size(); ++i) {
    std::fill(next.begin(), next.end(), -1);
    for (std::size_t k = 0; k < states; ++k)
      if (floors[k] >= 0)
        each(i, k,
             [&](const Choice& x, std::size_t dest) { next[dest] = std::max(next[dest], std::min(floors[k], x.floor)); });
    floors.swap(next);
  }
  Result out;
  for (std::size_t m = 0; m < side; ++m)
    out.attainable_fill = std::max(out.attainable_fill, floors[m * (side + 1)]);
  if (out.attainable_fill < policy.minimum_fill) return out;
  const double threshold = policy.goal == Goal::max_min ? out.attainable_fill : policy.minimum_fill;
  const Real inf = std::numeric_limits<Real>::infinity();
  std::vector<Real> cost(states, inf), trial(states);
  std::vector<std::vector<std::size_t>> traceback(menu.size());
  cost[0] = 0;
  for (std::size_t i = 0; i < menu.size(); ++i) {
    std::fill(trial.begin(), trial.end(), inf);
    traceback[i].resize(states);
    for (std::size_t k = 0; k < states; ++k)
      if (std::isfinite(cost[k]))
        each(i, k, [&](const Choice& x, std::size_t dest) {
          if (x.floor >= threshold && cost[k] + x.cost < trial[dest]) {
            trial[dest] = cost[k] + x.cost;
            traceback[i][dest] = x.target;
          }
        });
    cost.swap(trial);
  }
  std::size_t state = 0;
  for (std::size_t m = 1; m < side; ++m)
    if (cost[m * (side + 1)] < cost[state]) state = m * (side + 1);
  Plan plan;
  plan.expected_cost = number(cost[state]);
  plan.moved = state / side;
  plan.targets.resize(stations.size());
  plan.scenarios.resize(mass.size());
  for (std::size_t i = menu.size(); i-- > 0;) {
    auto& s = stations[i];
    auto x = traceback[i][state];
    plan.targets[i] = x;
    if (x >= s.initial)
      state -= (x - s.initial) * side;
    else
      state -= s.initial - x;
    for (std::size_t j = 0; j < mass.size(); ++j) {
      const auto& c = s.scenarios[j];
      const auto& y = c.start[x];
      auto& row = plan.scenarios[j];
      row.lost_pickups = number(Real(row.lost_pickups) + y.lost_pickups);
      row.lost_returns = number(Real(row.lost_returns) + y.lost_returns);
      row.affected_stations += y.any_denial;
      row.minimum_fill = std::min(row.minimum_fill, fill(c, y));
      plan.minimum_fill = std::min(plan.minimum_fill, row.minimum_fill);
    }
  }
  out.plan = std::move(plan);
  return out;
}
} // namespace urban::bikeshare
