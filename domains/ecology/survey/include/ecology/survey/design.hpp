// Choose stratum quotas and repeat effort before the observation
// scenario is known. Selected plots still form a uniform random sample.
#pragma once

#include "accumulation.hpp"
#include <optional>

namespace ecology::survey {
struct Option {
  Effort effort;
  std::size_t cost; // total for this stratum, in integer budget units
};
using Menu = std::vector<std::vector<Option>>;
struct Allocation {
  Plan plan;
  std::size_t cost;
  std::vector<double> scenario_mean;
  double worst, average;
};
struct Search {
  std::optional<Allocation> optimum;
  std::size_t within_budget = 0, feasible = 0;
};

// Every declared probability floor holds marginally in every scenario.
// Ties prefer the larger equal-scenario mean, then lower cost, then
// lexicographically earlier menu indices.
inline Search allocate(const std::vector<Frame>& scenarios, const std::vector<Feature>& features, const Menu& menu,
                       std::size_t budget, const std::vector<double>& minimum = {}, std::size_t node_limit = 1000000) {
  if (scenarios.empty() || menu.empty()) throw std::invalid_argument("survey: empty scenarios or menu");
  if (!minimum.empty() && minimum.size() != features.size()) throw std::invalid_argument("survey: one floor per feature");
  for (double p : minimum)
    detail::probability(p);
  for (const auto& choices : menu)
    if (choices.empty()) throw std::invalid_argument("survey: every stratum requires options");
  using detail::Real;
  using Table = std::vector<std::vector<detail::Vector>>; // stratum, option, feature
  std::vector<Table> tables;
  std::size_t width = 0;
  for (const auto& frame : scenarios) {
    if (frame.size() != menu.size()) throw std::invalid_argument("survey: strata do not match menu");
    const auto n = detail::validate(frame, features);
    if (width && width != n) throw std::invalid_argument("survey: scenarios need aligned taxon columns");
    width = n;
    Table cache(menu.size());
    for (std::size_t h = 0; h < frame.size(); ++h) {
      const auto& group = frame[h];
      if (group.size() != scenarios[0][h].size()) throw std::invalid_argument("survey: scenario plot counts differ");
      for (const auto& option : menu[h]) {
        detail::validate(group, option.effort);
        cache[h].push_back(detail::marginal(group, features, option.effort));
      }
    }
    tables.push_back(std::move(cache));
  }
  Search out;
  std::vector<std::size_t> index(menu.size()), cost(menu.size() + 1);
  constexpr auto tol = 64.L * std::numeric_limits<double>::epsilon();
  const auto order = [](Real a, Real b) {
    const auto eps = 64.L * std::numeric_limits<double>::epsilon() * std::max(a, b);
    return a > b + eps ? 1 : (b > a + eps ? -1 : 0);
  };
  const auto score = [&]() {
    ++out.within_budget;
    std::vector<double> values;
    Real worst = std::numeric_limits<Real>::infinity(), mean = 0;
    for (const auto& table : tables) {
      Real value = 0;
      for (std::size_t k = 0; k < features.size(); ++k) {
        Real p = 0;
        for (std::size_t h = 0; h < menu.size(); ++h)
          p = detail::either(p, table[h][index[h]][k]);
        if (!minimum.empty() && p + tol * minimum[k] < minimum[k]) return;
        value += p * features[k].weight;
      }
      worst = std::min(worst, value);
      mean += value / tables.size();
      values.push_back(detail::finite(value));
    }
    ++out.feasible;
    if (out.optimum) {
      const auto a = order(worst, out.optimum->worst), b = order(mean, out.optimum->average);
      if (a < 0 || (!a && (b < 0 || (!b && cost.back() >= out.optimum->cost)))) return;
    }
    Plan plan;
    for (std::size_t h = 0; h < menu.size(); ++h)
      plan.push_back(menu[h][index[h]].effort);
    out.optimum = Allocation{std::move(plan), cost.back(), std::move(values), detail::finite(worst), detail::finite(mean)};
  };
  // Iterative depth-first traversal with prefix budget pruning. A node
  // limit throws instead of reporting an unverified incumbent as optimal.
  std::size_t depth = 0, nodes = 0;
  while (true) {
    if (index[depth] == menu[depth].size()) {
      index[depth] = 0;
      if (!depth) break;
      ++index[--depth];
      continue;
    }
    if (nodes == node_limit) throw std::length_error("survey: allocation search limit exceeded");
    ++nodes;
    const auto extra = menu[depth][index[depth]].cost;
    if (extra > budget - cost[depth]) {
      ++index[depth];
      continue;
    }
    cost[depth + 1] = cost[depth] + extra;
    if (depth + 1 == menu.size()) {
      score();
      ++index[depth];
    } else
      ++depth;
  }
  return out;
}

} // namespace ecology::survey
