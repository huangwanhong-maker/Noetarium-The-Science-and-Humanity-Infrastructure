// Exact enumeration of deterministic, nonanticipative policies with
// Pareto pruning in nested loss and worst probability of ever failing.
#pragma once

#include "model.hpp"
#include <optional>

namespace policy::pathways {
struct Candidate {
  Score score;
  Rule rule;
};
using Frontier = std::vector<Candidate>;
struct Limits {
  std::size_t nodes = 200000, combinations = 1000000, frontier = 10000;
};
struct Search {
  Frontier plans; // increasing worst failure, strictly decreasing loss
  std::size_t nodes = 0, combinations = 0, largest_frontier = 0;

  // A mathematically binding chance constraint can drift a few ulps as
  // posterior probabilities are recombined. Zero caps remain exact.
  std::optional<Candidate> best(double failure_limit = 1,
                                double relative_tolerance = 32 * std::numeric_limits<double>::epsilon()) const {
    detail::unit(failure_limit);
    detail::unit(relative_tolerance);
    const double bound = failure_limit * (1 + relative_tolerance);
    auto it = std::upper_bound(plans.begin(), plans.end(), bound,
                               [](double f, const auto& c) { return f < c.score.worst_failure; });
    if (it == plans.begin()) return std::nullopt;
    return *--it;
  }
};

namespace detail {
class Planner {
  const Model& model;
  Limits limits;
  Search stats;

  // The frontier stays sorted by service risk. Its predecessor, if
  // present, has the smallest loss of any strictly safer plan.
  void insert(Frontier& plans, const Score& s, std::size_t action, const std::vector<Rule>& after) {
    auto it = std::lower_bound(plans.begin(), plans.end(), s.worst_failure,
                               [](const auto& c, double f) { return c.score.worst_failure < f; });
    if (it != plans.begin() && (it - 1)->score.risk <= s.risk) return;
    if (it != plans.end() && it->score.worst_failure == s.worst_failure && it->score.risk <= s.risk) return;
    auto end = it;
    while (end != plans.end() && end->score.risk >= s.risk)
      ++end;
    it = plans.erase(it, end);
    if (plans.size() >= limits.frontier) throw std::length_error("pathway frontier budget exhausted");
    plans.insert(it, Candidate{s, choose(action, after)});
    stats.largest_frontier = std::max(stats.largest_frontier, plans.size());
  }

  Frontier search(const State& state) {
    if (stats.nodes >= limits.nodes) throw std::length_error("pathway node budget exhausted");
    ++stats.nodes;
    if (state.stage == model.stages.size()) return {{settle(state, model.settlement).score, {}}};
    const auto& stage = model.stages[state.stage];
    Frontier plans;
    for (std::size_t a = 0; a < stage.actions.size(); ++a) {
      const auto& action = stage.actions[a];
      if (!feasible(model, state, action)) continue;
      const auto branches = readings(state.posterior, action.observation);
      Values probabilities;
      std::vector<Frontier> options;
      for (const auto& branch : branches) {
        probabilities.push_back(branch.probability);
        options.push_back(search(apply(state, action, branch)));
        if (options.back().empty()) break;
      }
      if (options.back().empty()) continue; // at least one reachable branch cannot finish
      const auto m = branches.size();
      std::vector<std::size_t> choices(m);
      std::vector<Score> scores(m);
      std::vector<Rule> after;
      if (state.stage + 1 < model.stages.size()) after.resize(arity(action.observation));
      // A chance constraint on the root couples these choices. Locally
      // picking the cheapest child satisfying the root cap can be wrong.
      for (;;) {
        if (stats.combinations >= limits.combinations) throw std::length_error("pathway combination budget exhausted");
        ++stats.combinations;
        for (std::size_t j = 0; j < m; ++j) {
          const auto& child = options[j][choices[j]];
          scores[j] = child.score;
          if (!after.empty()) after[branches[j].signal] = child.rule;
        }
        insert(plans, aggregate(probabilities, scores, stage.risk).score, a, after);
        std::size_t j = 0;
        while (j < m && ++choices[j] == options[j].size())
          choices[j++] = 0;
        if (j == m) break;
      }
    }
    return plans;
  }

public:
  Planner(const Model& m, Limits caps) : model(m), limits(caps) {}
  Search solve() {
    stats.plans = search(opening(model));
    return std::move(stats);
  }
};
} // namespace detail

inline Search solve(const Model& model, Limits limits = {}) {
  detail::validate(model);
  detail::require(limits.nodes && limits.combinations && limits.frontier, "positive search budgets required");
  return detail::Planner(model, limits).solve();
}

// Information benchmarks for expected loss without a service constraint.
// Keep the same actions, costs, modes and pathwise budget in all designs.
struct Information {
  Candidate blind, adaptive;
  double perfect_loss = 0, value = 0, perfect_value = 0;
};

inline Model blind(const Model& model) {
  detail::validate(model);
  Model m = model;
  for (auto& stage : m.stages)
    for (auto& action : stage.actions)
      action.observation = {};
  return m;
}
inline Information information(const Model& model, Limits limits = {}) {
  detail::validate(model);
  const auto mean = [](Risk r) { return r.radius == 0 && (r.mix == 0 || r.fraction == 1); };
  detail::require(mean(model.settlement), "information benchmark requires nominal expectations");
  for (const auto& s : model.stages)
    detail::require(mean(s.risk), "information benchmark requires nominal expectations");
  auto optimal = [&](const Model& m) {
    const auto x = solve(m, limits).best();
    detail::require(x.has_value(), "information benchmark requires a feasible complete plan");
    return *x;
  };
  Information out;
  auto fixed = blind(model);
  out.blind = optimal(fixed);
  out.adaptive = optimal(model);
  const auto p = detail::probabilities(model.prior);
  long double loss = 0;
  fixed.prior.assign(p.size(), 0);
  for (std::size_t i = 0; i < p.size(); ++i)
    if (p[i] > 0) {
      fixed.prior[i] = 1;
      loss += static_cast<long double>(p[i]) * optimal(fixed).score.mean;
      fixed.prior[i] = 0;
    }
  out.perfect_loss = detail::number(loss);
  out.value = detail::number(out.blind.score.mean - out.adaptive.score.mean);
  out.perfect_value = detail::number(out.blind.score.mean - out.perfect_loss);
  return out;
}
} // namespace policy::pathways
