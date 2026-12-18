// Oracle opportunity cost. The comparator receives perfect information
// at the start and faces the physical path budget, without root guards.
#pragma once

#include "problem.hpp"

#include <map>

namespace policy::commitment {

struct Regret {
  Values benchmark; // smallest path loss given each scenario separately
  Problem problem;  // original controls and guardrails, with losses net of this benchmark
};

inline Regret regret(const Problem& input, std::size_t max_states = 100000) {
  detail::validate(input);
  const auto& m = input.model;
  const auto n = m.prior.size();
  using State = std::pair<std::size_t, pathways::Units>; // installed mode and remaining resources
  std::map<State, Values> current;
  current.emplace(State{m.initial_mode, m.budget}, Values(n));
  std::size_t records = 1;
  // Given a scenario, later reports convey no further information.
  // Keep only the smallest cumulative loss per scenario and state.
  // The witnesses for different scenarios may use different actions.
  for (const auto& stage : m.stages) {
    std::map<State, Values> next;
    for (const auto& [state, line] : current)
      for (const auto& a : stage.actions) {
        if (state.first != a.from || a.spend > state.second) continue;
        const State destination{a.to, state.second - a.spend};
        auto [it, added] = next.try_emplace(destination, n, robustness::infinity);
        if (added && ++records > max_states) throw std::length_error("commitment: regret state budget exhausted");
        for (std::size_t s = 0; s < n; ++s) {
          auto& best = it->second[s];
          best = std::min(best, detail::number(static_cast<long double>(line[s]) + a.loss[s]));
        }
      }
    detail::require(!next.empty(), "commitment: no complete path for regret benchmark");
    current = std::move(next);
  }
  Regret out{Values(n, robustness::infinity), input};
  for (const auto& [state, line] : current)
    for (std::size_t s = 0; s < n; ++s)
      out.benchmark[s] = std::min(out.benchmark[s], line[s]);
  for (auto& action : out.problem.model.stages.front().actions)
    for (std::size_t s = 0; s < n; ++s)
      action.loss[s] = detail::number(static_cast<long double>(action.loss[s]) - out.benchmark[s]);
  return out;
}
} // namespace policy::commitment
