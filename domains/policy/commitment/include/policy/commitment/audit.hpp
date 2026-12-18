// Replay complete rules independently of the optimization variables.
// Average over observations and the agreed lottery within each scenario
// before maximizing against any admissible prior.
#pragma once

#include "problem.hpp"

namespace policy::commitment {

struct Evaluation {
  Values by_scenario;
  double nominal = 0.;
  robustness::Witness adverse;
};
struct Audit {
  Evaluation loss;
  std::vector<Evaluation> guards; // problem order
  Evaluation spend;               // path charges integrated over reports and randomization
  pathways::Units peak_spend = 0;
  std::size_t visits = 0;

  // Strict by default. An explicit absolute margin applies in the
  // units of every guard. Inspect the individual values for mixed units.
  bool satisfies(std::span<const Guard> bounds, double margin = 0.) const {
    detail::require(guards.size() == bounds.size() && margin >= 0 && std::isfinite(margin),
                    "commitment: inconsistent audit bounds");
    for (std::size_t j = 0; j < guards.size(); ++j)
      if (guards[j].adverse.value > bounds[j].cap + margin) return false;
    return true;
  }
};

namespace detail {
inline Evaluation evaluate(const Problem& p, Values line) {
  const double mean = pathways::detail::dot(p.model.prior, line);
  auto witness = robustness::attainable(p.laws, line).upper;
  return {std::move(line), mean, std::move(witness)};
}

// This traversal works one scenario at a time, using only the recorded
// signals to index the rule. Costs propagate as totals, events as OR.
class Replay {
  const Problem& p;
  const std::size_t limit;
  Audit out;
  std::vector<long double> sums;
  long double total = 0;
  void visit(std::size_t s, std::size_t stage, std::size_t mode, pathways::Units spent, const pathways::Rule& rule,
             double mass, Values current) {
    if (out.visits++ >= limit) throw std::length_error("commitment: replay visit budget exhausted");
    const auto& actions = p.model.stages[stage].actions;
    require(rule && rule->action < actions.size(), "commitment: no valid action after possible signal");
    const auto& a = actions[rule->action];
    require(a.from == mode && a.spend <= p.model.budget - spent, "commitment: incompatible mode or pathwise overspend");
    const bool final = stage + 1 == p.model.stages.size();
    require(rule->after.size() == (final ? 0 : pathways::detail::arity(a.observation)), "commitment: wrong report arity");
    spent += a.spend;
    current[0] = number(static_cast<long double>(current[0]) + a.loss[s]);
    for (std::size_t j = 0; j < p.guards.size(); ++j) {
      const auto& g = p.guards[j];
      current[j + 1] = advance(current[j + 1], g.values[stage][rule->action][s], g.aggregation);
    }
    if (final) {
      for (std::size_t k = 0; k < current.size(); ++k)
        sums[k] += static_cast<long double>(mass) * current[k];
      sums.back() += static_cast<long double>(mass) * spent;
      out.peak_spend = std::max(out.peak_spend, spent);
      total += mass;
      return;
    }
    for (std::size_t y = 0; y < rule->after.size(); ++y) {
      const auto q = product(mass, likelihood(a, s, y));
      if (q > 0) visit(s, stage + 1, a.to, spent, rule->after[y], q, current);
    }
  }

public:
  Replay(const Problem& input, std::size_t max_visits) : p(input), limit(max_visits) {}
  Audit run(const Lottery& lottery) {
    Values raw;
    for (const auto& [mass, rule] : lottery) {
      require(mass > 0 && rule, "commitment: invalid lottery component");
      raw.push_back(mass);
    }
    const auto weights = pathways::detail::probabilities(raw);
    const auto metrics = p.guards.size() + 1;
    Rows lines(metrics + 1);
    for (std::size_t s = 0; s < p.model.prior.size(); ++s) {
      sums.assign(metrics + 1, 0);
      total = 0;
      for (std::size_t i = 0; i < lottery.size(); ++i)
        visit(s, 0, p.model.initial_mode, 0, lottery[i].second, weights[i], Values(metrics));
      if (std::abs(total - 1) > 1.e-10L) throw std::runtime_error("commitment: replay probability residual");
      for (std::size_t k = 0; k < sums.size(); ++k)
        lines[k].push_back(number(sums[k]));
    }
    out.loss = evaluate(p, std::move(lines.front()));
    for (std::size_t j = 0; j < p.guards.size(); ++j)
      out.guards.push_back(evaluate(p, std::move(lines[j + 1])));
    out.spend = evaluate(p, std::move(lines.back()));
    return std::move(out);
  }
};
} // namespace detail

inline Audit replay(const Problem& input, const Lottery& lottery, std::size_t max_visits = 5000000) {
  const auto p = detail::prepare(input);
  return detail::Replay(p, max_visits).run(lottery);
}
inline Audit replay(const Problem& input, const pathways::Rule& rule, std::size_t max_visits = 5000000) {
  return replay(input, Lottery{{1., rule}}, max_visits);
}
} // namespace policy::commitment
