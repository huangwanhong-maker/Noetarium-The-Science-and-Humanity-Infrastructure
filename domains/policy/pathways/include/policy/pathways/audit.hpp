// Replay a chosen rule against every reachable observation history,
// exposing nominal and two adversarial measures on the same leaves.
#pragma once

#include "planner.hpp"
#include <policy/robustness/weights.hpp>

namespace policy::pathways {
using History = std::vector<std::size_t>;
struct Visit {
  History signals; // observations made before this decision
  Values posterior;
  std::size_t mode, action;
  Units available;
  double probability;
};
struct Outcome {
  History signals; // includes any signal after the last action
  std::size_t scenario;
  double loss;
  bool failed;
  Units spent;
  double probability, risk_weight, failure_weight;
};
struct Audit {
  Score score;
  std::vector<Visit> visits;
  std::vector<Outcome> leaves;
};

namespace detail {
class Replay {
  const Model& model;
  Audit out;
  std::size_t cap;
  History history;

  Score visit(const State& s, const Rule& rule, double reach) {
    if (s.stage == model.stages.size()) {
      require(!rule, "decision beyond the horizon");
      auto terminal = settle(s, model.settlement);
      for (std::size_t i = 0; i < s.posterior.size(); ++i)
        if (s.posterior[i] > 0) {
          if (out.leaves.size() >= cap) throw std::length_error("pathway replay leaf budget exhausted");
          const double mass = reach * s.posterior[i];
          if (mass == 0) throw std::overflow_error("joint outcome probability underflow");
          out.leaves.push_back(
              {history, i, s.loss[i], s.failed[i], s.spent, mass, terminal.risk_weights[i], terminal.failure_weights[i]});
        }
      return terminal.score;
    }
    const auto& stage = model.stages[s.stage];
    require(rule && rule->action < stage.actions.size(), "missing or invalid action at reachable history");
    const auto& a = stage.actions[rule->action];
    require(feasible(model, s, a), "incompatible mode or path budget exceeded");
    const bool final = s.stage + 1 == model.stages.size();
    require(rule->after.size() == (final ? 0 : arity(a.observation)), "wrong number of contingent actions");
    if (out.visits.size() >= cap) throw std::length_error("pathway replay visit budget exhausted");
    out.visits.push_back({history, s.posterior, s.mode, rule->action, model.budget - s.spent, reach});
    const auto branches = readings(s.posterior, a.observation);
    Values probs;
    std::vector<Score> scores;
    std::vector<std::size_t> offset{out.leaves.size()};
    for (const auto& b : branches) {
      probs.push_back(b.probability);
      history.push_back(b.signal);
      scores.push_back(visit(apply(s, a, b), final ? Rule{} : rule->after[b.signal], reach * b.probability));
      history.pop_back();
      offset.push_back(out.leaves.size());
    }
    auto split = aggregate(probs, scores, stage.risk);
    for (std::size_t j = 0; j < branches.size(); ++j)
      for (std::size_t i = offset[j]; i < offset[j + 1]; ++i) {
        out.leaves[i].risk_weight *= split.risk_weights[j];
        out.leaves[i].failure_weight *= split.failure_weights[j];
      }
    return split.score;
  }

public:
  Replay(const Model& m, std::size_t limit) : model(m), cap(limit) {}
  Audit run(const Rule& rule) {
    out.score = visit(opening(model), rule, 1);
    return std::move(out);
  }
};
} // namespace detail

inline Audit audit(const Model& model, const Rule& rule, std::size_t cap = 1000000) {
  detail::validate(model);
  return detail::Replay(model, cap).run(rule);
}

// A single upper tail over realized total losses, pooling all observations
// and hidden scenarios. Compare this with the nested measure in audit.score.
inline Conditional pooled(const Audit& a, Risk r) {
  Values p, loss;
  for (const auto& x : a.leaves) {
    p.push_back(x.probability);
    loss.push_back(x.loss);
  }
  return conditional(p, loss, r);
}

struct PriorStress {
  Values conditional_loss, conditional_failure;
  robustness::Range mean_loss, failure;
};

// Alternative ambiguity model. Vary the initial scenario probabilities once,
// keeping the rule and all observation likelihoods fixed. This is an appraisal
// of a complete policy, independent of how the policy was selected.
inline PriorStress stress_prior(const Audit& a, const robustness::Weights& laws) {
  PriorStress out;
  const auto n = laws.dimension;
  Values mass(n);
  out.conditional_loss.resize(n);
  out.conditional_failure.resize(n);
  for (const auto& x : a.leaves) {
    detail::require(x.scenario < n && std::isfinite(x.loss), "incompatible audit and prior dimensions");
    detail::unit(x.probability);
    mass[x.scenario] += x.probability;
    out.conditional_loss[x.scenario] += x.probability * x.loss;
    if (x.failed) out.conditional_failure[x.scenario] += x.probability;
  }
  for (std::size_t i = 0; i < n; ++i) {
    detail::require(mass[i] > 0, "prior stress requires all scenarios in the audit");
    out.conditional_loss[i] /= mass[i];
    out.conditional_failure[i] /= mass[i];
  }
  out.mean_loss = robustness::attainable(laws, out.conditional_loss);
  out.failure = robustness::attainable(laws, out.conditional_failure);
  return out;
}
} // namespace policy::pathways
