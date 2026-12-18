// Scenario paths are latent. At a decision point only the sequence of past
// actions and declared signals, the installed mode and the remaining budget
// are observed. Neither the accumulated losses nor the failures reveal state.
#pragma once

#include "risk.hpp"
#include <tyche/decision/value.hpp>

#include <memory>
#include <set>
#include <string>
#include <utility>

namespace policy::pathways {
using Test = tyche::decision::Test;
using Units = std::uint64_t;

struct Action {
  std::string name;
  std::size_t from = 0, to = 0; // installed mode before and after this decision
  Units spend = 0;              // nonnegative units of a pathwise budget
  Values loss;                  // one loss increment per hidden scenario, including any intervention costs
  std::vector<bool> breach;     // empty or one service failure indicator per scenario
  Test observation;             // signal observed after this action and before the next choice
};
struct Stage {
  std::vector<Action> actions;
  Risk risk; // conditional risk over the next observed signal
};
struct Model {
  Values prior;
  std::vector<Stage> stages;
  Risk settlement; // residual uncertainty about total loss after the last signal
  std::size_t initial_mode = 0;
  Units budget = 0;
};

struct Reading {
  std::size_t signal;
  double probability;
  Values posterior;
};

namespace detail {
inline void check_test(const Test& test, std::size_t n) {
  if (test.signals.empty()) {
    require(test.likelihood.empty(), "likelihood without named signals");
    return;
  }
  std::set<std::string> names;
  for (const auto& name : test.signals)
    require(!name.empty() && names.insert(name).second, "empty or duplicate signal");
  require(test.likelihood.size() == n, "one likelihood row per scenario");
  for (const auto& row : test.likelihood) {
    require(row.size() == test.signals.size(), "one likelihood per signal");
    probabilities(row);
  }
}
inline std::size_t arity(const Test& t) { return std::max<std::size_t>(1, t.signals.size()); }
inline void validate(const Model& model) {
  const auto n = model.prior.size();
  probabilities(model.prior);
  check(model.settlement);
  require(!model.stages.empty() && model.stages.size() <= 128, "expected 1 to 128 decision stages");
  for (const auto& stage : model.stages) {
    require(!stage.actions.empty(), "empty stage");
    check(stage.risk);
    for (const auto& a : stage.actions) {
      require(!a.name.empty(), "unnamed action");
      require(a.loss.size() == n && (a.breach.empty() || a.breach.size() == n), "one outcome per scenario");
      for (double x : a.loss)
        require(std::isfinite(x), "invalid loss increment");
      check_test(a.observation, n);
    }
  }
}
} // namespace detail

// Output includes only positive-probability signals, each with its input
// index. No test is one certain signal, index zero, with unchanged beliefs.
inline std::vector<Reading> readings(std::span<const double> prior, const Test& test) {
  const auto p = detail::probabilities(prior);
  detail::check_test(test, p.size());
  if (test.signals.empty()) return {{0, 1, p}};
  auto likelihood = test.likelihood;
  for (auto& row : likelihood)
    row = detail::probabilities(row);
  std::vector<Reading> out;
  for (std::size_t y = 0; y < test.signals.size(); ++y) {
    long double probability = 0;
    for (std::size_t i = 0; i < p.size(); ++i)
      probability += static_cast<long double>(p[i]) * likelihood[i][y];
    if (probability == 0) continue;
    Reading branch{y, std::min(1., static_cast<double>(probability)), Values(p.size())};
    if (branch.probability == 0) throw std::overflow_error("signal mass underflow");
    for (std::size_t i = 0; i < p.size(); ++i) {
      branch.posterior[i] = static_cast<double>(static_cast<long double>(p[i]) * likelihood[i][y] / probability);
      if (p[i] > 0 && likelihood[i][y] > 0 && !branch.posterior[i]) throw std::overflow_error("posterior underflow");
    }
    out.push_back(std::move(branch));
  }
  return out;
}

struct Decision;
using Rule = std::shared_ptr<const Decision>;
struct Decision {
  std::size_t action;
  std::vector<Rule> after; // indexed by signal, empty at the final decision
};
inline Rule choose(std::size_t action, std::vector<Rule> after = {}) {
  return std::make_shared<const Decision>(Decision{action, std::move(after)});
}

struct Score {
  double risk = 0, worst_failure = 0;
  double mean = 0, failure = 0; // nominal expected loss and probability of any breach
  double mean_spend = 0;
  Units peak_spend = 0;
};

namespace detail {
struct State {
  std::size_t stage = 0, mode = 0;
  Units spent = 0;
  Values posterior, loss;
  std::vector<bool> failed;
};
inline State opening(const Model& m) {
  return {0, m.initial_mode, 0, probabilities(m.prior), Values(m.prior.size()), std::vector<bool>(m.prior.size())};
}
inline bool feasible(const Model& m, const State& s, const Action& a) {
  return a.from == s.mode && a.spend <= m.budget - s.spent;
}
inline State apply(const State& s, const Action& a, const Reading& reading) {
  State next{s.stage + 1, a.to, s.spent + a.spend, reading.posterior, s.loss, s.failed};
  for (std::size_t i = 0; i < next.loss.size(); ++i) {
    next.loss[i] = number(next.loss[i] + a.loss[i]);
    if (!a.breach.empty() && a.breach[i]) next.failed[i] = true;
  }
  return next;
}

struct Split {
  Score score;
  Values risk_weights, failure_weights;
};
inline Split aggregate(std::span<const double> p, std::span<const Score> children, Risk r) {
  Values loss, failure, means, events, spend;
  Units peak = 0;
  for (const auto& v : children) {
    loss.push_back(v.risk);
    failure.push_back(v.worst_failure);
    means.push_back(v.mean);
    events.push_back(v.failure);
    spend.push_back(v.mean_spend);
    peak = std::max(peak, v.peak_spend);
  }
  auto cost = conditional(p, loss, r);
  auto service = conditional(p, failure, Risk{r.radius});
  Score score{cost.value,    std::clamp(service.value, 0., 1.),
              dot(p, means), std::clamp(dot(p, events), 0., 1.),
              dot(p, spend), peak};
  // A zero service limit is strict. Refuse any numerical underflow
  // which would make a reachable failure appear impossible.
  if (score.failure == 0)
    for (std::size_t i = 0; i < events.size(); ++i)
      if (p[i] > 0 && events[i] > 0) throw std::overflow_error("failure probability underflow");
  return {score, std::move(cost.weights), std::move(service.weights)};
}
inline Split settle(const State& s, Risk r) {
  std::vector<Score> leaves;
  for (std::size_t i = 0; i < s.loss.size(); ++i) {
    const double failure = s.failed[i] ? 1 : 0;
    leaves.push_back({s.loss[i], failure, s.loss[i], failure, static_cast<double>(s.spent), s.spent});
  }
  return aggregate(s.posterior, leaves, r);
}
} // namespace detail
} // namespace policy::pathways
