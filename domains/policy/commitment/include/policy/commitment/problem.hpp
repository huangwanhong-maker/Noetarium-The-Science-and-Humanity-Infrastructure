// A single unknown law for a whole adaptation plan. Each scenario is
// a complete trajectory. Signals follow the supplied conditional laws.
#pragma once

#include <policy/pathways/planner.hpp>
#include <policy/robustness/weights.hpp>

#include <string>

namespace policy::commitment {

using Values = pathways::Values;
using Rows = std::vector<Values>;
using Lottery = std::vector<std::pair<double, pathways::Rule>>; // draw once, before any signals
using Laws = robustness::Weights;

enum class Accumulation { sum, any };
struct Guard {
  std::string name;
  double cap = 0.;          // upper bound under every admissible law
  std::vector<Rows> values; // stage, then action, then scenario
  Accumulation aggregation = Accumulation::sum;
};
struct Problem {
  pathways::Model model;
  Laws laws;
  std::vector<Guard> guards = {};
};

inline Guard any_breach(const pathways::Model& model, double cap) {
  Guard out{"any breach", cap, {}, Accumulation::any};
  for (const auto& stage : model.stages) {
    auto& rows = out.values.emplace_back();
    for (const auto& action : stage.actions) {
      auto& row = rows.emplace_back(model.prior.size(), 0.);
      if (!action.breach.empty()) {
        if (action.breach.size() != row.size()) throw std::invalid_argument("commitment: breach dimensions");
        std::copy(action.breach.begin(), action.breach.end(), row.begin());
      }
    }
  }
  return out;
}

// A singleton distribution, e.g. the empirical law used in a nominal
// comparison. The model prior alone does not restrict the ambiguity set.
inline Laws fixed(std::span<const double> p) {
  const auto law = pathways::detail::probabilities(p);
  Laws out(law.size());
  for (std::size_t i = 0; i < law.size(); ++i)
    out.limit(i, law[i], law[i]);
  return out;
}

namespace detail {
using pathways::detail::number;
using pathways::detail::require;
inline void validate(const Problem& problem) {
  const auto& m = problem.model;
  pathways::detail::validate(m);
  const auto n = m.prior.size();
  require(n == problem.laws.dimension, "commitment: scenario count differs from prior dimension");
  const auto nominal = [](pathways::Risk risk) { return risk.radius == 0 && (risk.mix == 0 || risk.fraction == 1); };
  require(nominal(m.settlement), "commitment: nested settlement risk requires the pathways solver");
  for (const auto& stage : m.stages)
    require(nominal(stage.risk), "commitment: nested stage risk requires the pathways solver");
  std::set<std::string> names;
  for (const auto& g : problem.guards) {
    require(!g.name.empty() && names.insert(g.name).second, "commitment: missing or duplicate guard name");
    require(g.values.size() == m.stages.size() && std::isfinite(g.cap), "commitment: invalid guard stages or cap");
    require(g.aggregation == Accumulation::sum || g.aggregation == Accumulation::any, "commitment: invalid aggregation");
    const bool event = g.aggregation == Accumulation::any;
    if (event) require(g.cap >= 0 && g.cap <= 1, "commitment: invalid probability cap");
    for (std::size_t t = 0; t < g.values.size(); ++t) {
      require(g.values[t].size() == m.stages[t].actions.size(), "commitment: one guard row per action required");
      for (const auto& row : g.values[t]) {
        require(row.size() == n, "commitment: one guard value per scenario required");
        for (double v : row)
          require(std::isfinite(v) && (!event || v == 0 || v == 1), "commitment: invalid guard value");
      }
    }
  }
}

// Normalize small row-sum roundoff after the pathways probability checks.
inline Problem prepare(const Problem& input) {
  validate(input);
  auto p = input;
  p.model.prior = pathways::detail::probabilities(p.model.prior);
  for (auto& stage : p.model.stages)
    for (auto& action : stage.actions)
      for (auto& row : action.observation.likelihood)
        row = pathways::detail::probabilities(row);
  return p;
}

inline double likelihood(const pathways::Action& a, std::size_t s, std::size_t signal) {
  return a.observation.signals.empty() ? 1. : a.observation.likelihood[s][signal];
}
inline double product(double a, double b) {
  const double result = number(static_cast<long double>(a) * b);
  if (a != 0 && b != 0 && result == 0) throw std::overflow_error("commitment: signal or outcome underflow");
  return result;
}
inline double advance(double accumulated, double value, Accumulation how) {
  if (how == Accumulation::any) return std::max(accumulated, value);
  return number(static_cast<long double>(accumulated) + value);
}

// Include all scenario trajectories in the support of the tree, even
// those with zero nominal probability. The evaluator needs a full rule.
inline Values signal(const pathways::Action& a, std::span<const double> parent, std::size_t y) {
  Values next(parent.size());
  bool possible = false;
  for (std::size_t s = 0; s < next.size(); ++s) {
    next[s] = product(parent[s], likelihood(a, s, y));
    possible |= next[s] > 0;
  }
  if (!possible) next.clear();
  return next;
}
} // namespace detail

// Change only the information structure. A survey's resource charge,
// loss and mode transition still apply after hiding its results.
inline Problem suppress_reports(const Problem& problem) {
  detail::validate(problem);
  return {pathways::blind(problem.model), problem.laws, problem.guards};
}

// Prepend a report available at zero cost before the first decision.
// Keeping all later signals preserves all previous decision rules.
inline Problem announce(const Problem& input, const pathways::Test& test) {
  detail::validate(input);
  auto p = input;
  auto& m = p.model;
  const auto n = m.prior.size();
  const pathways::Action report{"initial report", m.initial_mode, m.initial_mode, 0, Values(n), {}, test};
  m.stages.insert(m.stages.begin(), pathways::Stage{{report}, {}});
  for (auto& g : p.guards)
    g.values.insert(g.values.begin(), Rows{Values(n)});
  detail::validate(p);
  return p;
}
inline Problem reveal_scenario(const Problem& input) {
  const auto n = input.model.prior.size();
  pathways::Test test;
  for (std::size_t s = 0; s < n; ++s) {
    test.signals.push_back(std::to_string(s));
    test.likelihood.emplace_back(n, 0.)[s] = 1.;
  }
  return announce(input, test);
}
} // namespace policy::commitment
