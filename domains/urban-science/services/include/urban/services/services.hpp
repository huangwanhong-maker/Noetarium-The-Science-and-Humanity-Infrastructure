// Capacity additions selected before the scenario is known. Choice adapts to the scenario.
#pragma once

#include "access.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::services {

struct Scenario {
  Market market;
  double weight = 1;
};

struct Project {
  std::size_t provider;
  double places;
  std::uint64_t cost;
};

enum class Criterion { served_share, minimum_group_share, squared_shortfall };

struct Portfolio {
  std::vector<std::size_t> projects; // Indices into input list.
  std::uint64_t cost = 0;
  Vector score;                    // Larger is better, one value per scenario.
  double expected = 0, regret = 0; // Maximum shortfall from the scenario-wise best.
};

struct Frontier {
  std::vector<Portfolio> feasible; // Includes the empty portfolio at index zero.
  std::vector<std::size_t> best_per_scenario;
  std::size_t best_expected = 0, minimax_regret = 0;
};

// Exact enumeration for small project lists. Fail if the caller's search
// limit would be exceeded. Do not rank a partially explored portfolio set.
inline Frontier plan(std::span<const Scenario> scenarios, std::span<const Project> projects, std::uint64_t budget,
                     Criterion criterion, Controls controls = {}, std::size_t limit = 10000) {
  if (scenarios.empty()) throw std::invalid_argument("services: at least one scenario required");
  const auto providers = scenarios.front().market.providers.size();
  double total = 0;
  for (const auto& s : scenarios) {
    if (!detail::positive(s.weight) || s.market.providers.size() != providers)
      throw std::invalid_argument("services: invalid scenario weight or inconsistent providers");
    total = detail::checked(total + s.weight);
  }
  for (const auto& p : projects)
    if (!p.cost || !detail::positive(p.places) || p.provider >= providers)
      throw std::invalid_argument("services: invalid expansion");
  Frontier out;
  std::vector<std::size_t> selected;
  // Enumerate affordable subsets in depth-first order without recursion.
  std::size_t next = 0;
  std::uint64_t cost = 0;
  while (true) {
    if (out.feasible.size() >= limit) throw std::length_error("services: too many feasible portfolios");
    Portfolio point;
    point.projects = selected;
    point.cost = cost;
    for (const auto& s : scenarios) {
      auto m = s.market;
      for (const auto k : selected)
        m.providers[projects[k].provider].capacity += projects[k].places;
      const auto result = detail::summarize(m, choose(m, controls));
      double score;
      switch (criterion) {
      case Criterion::served_share:
        score = result.rate;
        break;
      case Criterion::minimum_group_share:
        score = result.group_floor;
        break;
      case Criterion::squared_shortfall:
        score = 1 - result.mean_squared_shortfall;
        break;
      default:
        throw std::invalid_argument("services: unknown criterion");
      }
      point.score.push_back(score);
      point.expected += score * (s.weight / total);
    }
    out.feasible.push_back(std::move(point));
    while (true) {
      while (next < projects.size() && projects[next].cost > budget - cost)
        ++next;
      if (next < projects.size()) {
        cost += projects[next].cost;
        selected.push_back(next++);
        break;
      }
      if (selected.empty()) break;
      const auto last = selected.back();
      selected.pop_back();
      cost -= projects[last].cost;
      next = last + 1;
    }
    if (selected.empty()) break;
  }
  auto& all = out.feasible;
  const auto better = [&](std::size_t candidate, std::size_t incumbent, double x, double y) {
    if (x != y) return x > y;
    if (all[candidate].cost != all[incumbent].cost) return all[candidate].cost < all[incumbent].cost;
    return all[candidate].projects < all[incumbent].projects;
  };
  out.best_per_scenario.resize(scenarios.size());
  for (std::size_t k = 0; k < all.size(); ++k) {
    for (std::size_t s = 0; s < scenarios.size(); ++s) {
      auto& b = out.best_per_scenario[s];
      if (better(k, b, all[k].score[s], all[b].score[s])) b = k;
    }
    auto& b = out.best_expected;
    if (better(k, b, all[k].expected, all[b].expected)) b = k;
  }
  for (std::size_t k = 0; k < all.size(); ++k) {
    for (std::size_t s = 0; s < scenarios.size(); ++s) {
      const auto b = out.best_per_scenario[s];
      all[k].regret = std::max(all[k].regret, all[b].score[s] - all[k].score[s]);
    }
    auto& b = out.minimax_regret;
    if (better(k, b, -all[k].regret, -all[b].regret)) b = k;
  }
  return out;
}

} // namespace urban::services
