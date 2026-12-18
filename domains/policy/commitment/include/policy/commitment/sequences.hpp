// Sequence form for perfect recall. An action's realization weight is
// copied to every possible next signal. Chance probabilities enter the
// terminal coefficients, never the strategy flow equalities.
#pragma once

#include "problem.hpp"

namespace policy::commitment {

struct Limits {
  std::size_t sequences = 4000;
  std::size_t entries = 2000000; // terminal scenario outcomes, including guards
  std::size_t tableau = 8000000; // entries in one dense master tableau
  std::size_t masters = 10000;   // includes added cuts and integrality branches
  std::size_t visits = 5000000;  // per replay
};

namespace detail {
inline constexpr auto none = std::numeric_limits<std::size_t>::max();
using Ids = std::vector<std::size_t>;
struct History {
  std::size_t parent; // preceding sequence or none at the root
  Ids choices;
};
struct Sequence {
  std::size_t action;
  Ids after; // next histories by signal or none when globally impossible
};
struct Terminal {
  std::size_t column;
  Values chance;
  Rows measures;
};
struct Scale {
  double center, unit;
  double normalize(double x) const { return number((static_cast<long double>(x) - center) / unit); }
  double restore(double v) const { return number(static_cast<long double>(v) * unit + center); }
};

struct Form {
  std::size_t scenarios;
  std::vector<History> nodes;
  std::vector<Sequence> sequences;
  std::vector<Terminal> leaves;
  std::vector<Scale> scales;

  Form(const Problem& p, const Limits& limits) : scenarios(p.model.prior.size()) {
    const auto metrics = p.guards.size() + 1;
    if (scenarios > limits.entries / metrics) throw std::length_error("commitment: outcome budget exhausted");
    const auto cap = limits.entries / (scenarios * metrics);
    const auto expand = [&](auto&& self, std::size_t stage, std::size_t mode, pathways::Units budget, std::size_t parent,
                            const Values& reach, const Rows& cost) -> std::size_t {
      if (nodes.size() >= limits.sequences) throw std::length_error("commitment: history budget exhausted");
      const auto node = nodes.size();
      nodes.push_back({parent, {}});
      const auto& actions = p.model.stages[stage].actions;
      for (std::size_t a = 0; a < actions.size(); ++a) {
        const auto& action = actions[a];
        if (action.from != mode || action.spend > budget) continue;
        if (sequences.size() >= limits.sequences) throw std::length_error("commitment: sequence budget exhausted");
        const auto id = sequences.size();
        nodes[node].choices.push_back(id);
        sequences.push_back({a, {}});
        auto updated = cost;
        for (std::size_t s = 0; s < scenarios; ++s)
          if (reach[s] > 0) {
            updated[0][s] = advance(cost[0][s], action.loss[s], Accumulation::sum);
            for (std::size_t k = 1; k < metrics; ++k) {
              const auto& g = p.guards[k - 1];
              updated[k][s] = advance(cost[k][s], g.values[stage][a][s], g.aggregation);
            }
          }
        if (stage + 1 == p.model.stages.size()) {
          if (leaves.size() >= cap) throw std::length_error("commitment: terminal outcome budget exhausted");
          leaves.push_back({id, reach, std::move(updated)});
        } else {
          const auto count = pathways::detail::arity(action.observation);
          for (std::size_t y = 0; y < count; ++y) {
            const auto next = signal(action, reach, y);
            const auto successor =
                next.empty() ? none : self(self, stage + 1, action.to, budget - action.spend, id, next, updated);
            sequences[id].after.push_back(successor);
          }
        }
      }
      // With no affordable actions the flow equation forces the parent
      // to zero. A decision cannot strand any possible branch.
      return node;
    };
    expand(expand, 0, p.model.initial_mode, p.model.budget, none, Values(scenarios, 1.), Rows(metrics, Values(scenarios)));

    // Center the objective on the range of realized terminal losses,
    // and every guard on its cap. Chance paths have mass one per
    // scenario for every feasible sequence realization.
    for (std::size_t k = 0; k < metrics; ++k) {
      double lo = robustness::infinity, hi = -lo;
      for (const auto& leaf : leaves)
        for (std::size_t s = 0; s < scenarios; ++s)
          if (leaf.chance[s] > 0) {
            lo = std::min(lo, leaf.measures[k][s]);
            hi = std::max(hi, leaf.measures[k][s]);
          }
      if (leaves.empty()) lo = hi = 0;
      const auto center = k ? p.guards[k - 1].cap : std::midpoint(lo, hi);
      const auto length = std::max(std::abs(hi - center), std::abs(lo - center));
      if (!std::isfinite(length)) throw std::overflow_error("commitment: rescale guard outcomes");
      const Scale scale{center, length > 0 ? length : 1.};
      scales.push_back(scale);
      for (auto& leaf : leaves)
        for (std::size_t s = 0; s < scenarios; ++s) {
          auto& v = leaf.measures[k][s];
          v = leaf.chance[s] > 0 ? product(leaf.chance[s], scale.normalize(v)) : 0.;
        }
    }
  }

  // Normalized conditional expectations, before the choice of one law.
  Values line(std::size_t k, std::span<const double> x) const {
    Values out(scenarios);
    for (std::size_t s = 0; s < scenarios; ++s) {
      long double value = 0;
      for (const auto& leaf : leaves)
        value += static_cast<long double>(x[leaf.column]) * leaf.measures[k][s];
      out[s] = number(value);
    }
    return out;
  }
  Values cut(std::size_t k, std::span<const double> law) const {
    Values row(sequences.size() + 1);
    for (const auto& leaf : leaves)
      row[leaf.column] = pathways::detail::dot(law, leaf.measures[k]);
    if (k == 0) row.back() = -1.;
    return row;
  }

  // Split a realization plan into lotteries over complete deterministic
  // rules. Each subtraction removes at least one positive sequence.
  Lottery decompose(Values residual) const {
    Lottery lottery;
    Ids used;
    const auto extract = [&](auto&& self, std::size_t node) -> pathways::Rule {
      if (node == none) return {};
      const auto& choices = nodes[node].choices;
      if (choices.empty()) throw std::runtime_error("commitment: positive flow into a stranded history");
      const auto largest =
          *std::max_element(choices.begin(), choices.end(), [&](auto a, auto b) { return residual[a] < residual[b]; });
      if (!(residual[largest] > 0)) throw std::runtime_error("commitment: empty continuation during decomposition");
      used.push_back(largest);
      const auto& seq = sequences[largest];
      std::vector<pathways::Rule> after;
      for (auto child : seq.after)
        after.push_back(self(self, child));
      return pathways::choose(seq.action, std::move(after));
    };
    long double total = 0;
    while (total < 1. - 1.e-11L) {
      used.clear();
      const auto rule = extract(extract, 0);
      double mass = 1.;
      for (auto id : used)
        mass = std::min(mass, residual[id]);
      for (auto id : used)
        residual[id] -= mass;
      total += mass;
      lottery.emplace_back(mass, rule);
      if (lottery.size() > sequences.size()) throw std::runtime_error("commitment: decomposition stalled");
    }
    if (std::abs(total - 1) > 1.e-9L) throw std::runtime_error("commitment: lottery mass residual");
    for (auto& [mass, rule] : lottery)
      mass = number(mass / total);
    return lottery;
  }
};
} // namespace detail
} // namespace policy::commitment
