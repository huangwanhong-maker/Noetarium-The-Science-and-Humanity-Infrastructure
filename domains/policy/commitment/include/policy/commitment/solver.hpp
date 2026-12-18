// Distributionally robust commitment. The adversary holds one prior
// over complete scenario trajectories, across every observation history.
// See commitment/README.md for the formulation and numerical conventions.
#pragma once

#include "audit.hpp"
#include "sequences.hpp"

namespace policy::commitment {

enum class Choice { deterministic, lottery };
struct Plan {
  Lottery rules; // a single, unit-mass rule for deterministic optimization
  Audit audit;
};
struct Search {
  std::optional<Plan> best;
  std::optional<Plan> relaxation;            // ex ante lottery, also when no deterministic solution exists
  double lower_bound = robustness::infinity; // full problem, in original loss units
  std::size_t histories = 0, sequences = 0, masters = 0, cuts = 0, branches = 0;
};

namespace detail {
using calx::linalg::Rectangular;
using calx::optimisation::LinearProgram;
using calx::optimisation::LpStatus;
inline constexpr double feasibility = 1.e-9;
inline constexpr double gap = 1.e-8;
struct Relaxed {
  Values x;
  double bound;
  double value;
};

// All cut right sides are zero, all realization variables lie in [0,1]
// and an optimal epigraph value lies in [-1,1]. Correct the dual bound
// for small reduced-cost residuals on this box before branching.
inline double dual_bound(const LinearProgram& lp, const calx::optimisation::LpResult& answer) {
  std::vector<long double> slack(lp.c.begin(), lp.c.end());
  long double lower = 0;
  for (std::size_t i = 0; i < lp.b_eq.size(); ++i) {
    const double y = answer.duals_eq.at(i);
    lower += y * lp.b_eq[i];
    for (std::size_t j = 0; j < slack.size(); ++j)
      slack[j] -= static_cast<long double>(y) * lp.a_eq(i, j);
  }
  for (std::size_t i = 0; i < lp.b_ub.size(); ++i) {
    const double y = std::min(answer.duals_ub.at(i), 0.);
    for (std::size_t j = 0; j < slack.size(); ++j)
      slack[j] -= static_cast<long double>(y) * lp.a_ub(i, j);
  }
  lower -= std::abs(slack.back());
  slack.pop_back();
  for (auto z : slack)
    lower += std::min(z, 0.L);
  if (std::abs(lower - answer.value) > gap) throw std::runtime_error("commitment: master duality gap");
  return number(lower);
}

class Planner {
  const Problem& p;
  Limits limits;
  Form form;
  Search stats;
  Rows cuts;
  robustness::detail::Program oracle;
  double incumbent = robustness::infinity;
  double lower = robustness::infinity;

  // An integrality branch fixes a conditional action, leaving zero
  // parent flow possible. Drop disabled sequences and all of their descendants.
  std::optional<Relaxed> master(const Ids& fixed) {
    if (stats.masters >= limits.masters) throw std::length_error("commitment: master problem budget exhausted");
    ++stats.masters;
    Ids position(form.sequences.size(), none);
    Ids columns;
    for (std::size_t i = 0; i < form.nodes.size(); ++i) {
      const auto& node = form.nodes[i];
      if (node.parent != none && position[node.parent] == none) continue;
      for (auto id : node.choices)
        if (fixed[i] == none || fixed[i] == id) {
          position[id] = columns.size();
          columns.push_back(id);
        }
    }
    const auto n = columns.size();
    const auto rows = form.nodes.size() + cuts.size();
    if (rows > limits.tableau / (n + cuts.size() + rows + 3))
      throw std::length_error("commitment: tableau budget exhausted");
    LinearProgram lp;
    lp.c.assign(n + 1, 0.);
    lp.c.back() = 1.;
    lp.lower.assign(n + 1, 0.);
    // The normalized loss is bounded below by -1. This also avoids
    // representing the epigraph by two opposing unbounded columns.
    lp.lower.back() = -1.;
    Rows reduced;
    for (const auto& cut : cuts) {
      auto& row = reduced.emplace_back();
      for (auto id : columns)
        row.push_back(cut[id]);
      row.push_back(cut.back());
    }
    lp.a_ub = Rectangular::from_rows(reduced);
    lp.b_ub.assign(cuts.size(), 0.);
    Rows equations;
    for (const auto& node : form.nodes) {
      const bool root = node.parent == none;
      if (!root && position[node.parent] == none) continue;
      auto& row = equations.emplace_back(n + 1, 0.);
      if (!root) row[position[node.parent]] = -1.;
      for (auto id : node.choices)
        if (position[id] != none) row[position[id]] = 1.;
      lp.b_eq.push_back(root ? 1. : 0.);
    }
    lp.a_eq = Rectangular::from_rows(equations);
    auto result = calx::optimisation::simplex(lp, {1.e-11, 0});
    if (result.status == LpStatus::infeasible) return {};
    if (result.status != LpStatus::optimal) throw std::runtime_error("commitment: unresolved master problem");
    const double bound = dual_bound(lp, result);
    auto& x = result.x;
    for (std::size_t j = 0; j < n; ++j) {
      if (!(x[j] >= -feasibility && x[j] <= 1. + feasibility))
        throw std::runtime_error("commitment: invalid sequence realization");
      x[j] = std::clamp(x[j], 0., 1.);
    }
    for (std::size_t i = 0; i < equations.size(); ++i)
      if (std::abs(pathways::detail::dot(equations[i], x) - lp.b_eq[i]) > feasibility)
        throw std::runtime_error("commitment: sequence conservation failed");
    for (const auto& row : reduced)
      if (pathways::detail::dot(row, x) > feasibility) throw std::runtime_error("commitment: binding cut residual");
    const double value = x.back();
    Values full(position.size());
    for (std::size_t j = 0; j < n; ++j)
      full[columns[j]] = x[j];
    return Relaxed{std::move(full), bound, value};
  }

  std::optional<Relaxed> relax(const Ids& fixed) {
    for (;;) {
      auto candidate = master(fixed);
      if (!candidate) return {};
      const auto before = cuts.size();
      for (std::size_t k = 0; k < form.scales.size(); ++k) {
        const auto line = form.line(k, candidate->x);
        const auto witness = robustness::detail::extremum(oracle, line, true);
        if (witness.value > (k ? 0. : candidate->value) + feasibility) cuts.push_back(form.cut(k, witness.weights));
      }
      if (cuts.size() == before) return candidate;
    }
  }

  // A positive but extremely rare event must still rule out an action
  // under a zero-probability cap. Test support without its likelihood.
  // Additional nonnegative sequence flows can only make the event likelier.
  void forbid_events() {
    Values block(form.sequences.size() + 1);
    for (std::size_t k = 1; k < form.scales.size(); ++k) {
      const auto& g = p.guards[k - 1];
      if (g.cap != 0 || g.aggregation != Accumulation::any) continue;
      for (const auto& leaf : form.leaves) {
        Values event(form.scenarios);
        bool any = false;
        for (std::size_t s = 0; s < form.scenarios; ++s)
          if (leaf.measures[k][s] > 0) {
            event[s] = 1.;
            any = true;
          }
        if (any && robustness::detail::extremum(oracle, event, true).value > 0) block[leaf.column] = 1.;
      }
    }
    if (std::find(block.begin(), block.end(), 1.) != block.end()) cuts.push_back(std::move(block));
  }

  Plan extract(const Relaxed& solution) const {
    Plan result{form.decompose(solution.x), {}};
    result.audit = Replay(p, limits.visits).run(result.rules);
    const auto score = form.scales.front().normalize(result.audit.loss.adverse.value);
    // A large common base can make a difference much smaller than the
    // reporting precision. In that case compare centered scenario lines.
    const auto centered = form.line(0, solution.x);
    const auto worst = robustness::detail::extremum(oracle, centered, true).value;
    if (std::abs(worst - solution.value) > gap) throw std::runtime_error("commitment: inaccurate worst-case objective");
    const auto reported = result.audit.loss.adverse.value;
    const auto ref = form.scales.front().restore(worst);
    const auto ulp = std::numeric_limits<double>::epsilon() * std::max(std::abs(ref), std::abs(reported));
    if (std::abs(score - worst) > gap && std::abs(ref - reported) > 16 * ulp)
      throw std::runtime_error("commitment: replay cost differs from optimized rule");
    for (std::size_t k = 1; k < form.scales.size(); ++k) {
      const auto v = result.audit.guards[k - 1].adverse.value;
      const auto& g = p.guards[k - 1];
      if (form.scales[k].normalize(v) > 2 * feasibility || (g.cap == 0 && g.aggregation == Accumulation::any && v > 0))
        throw std::runtime_error("commitment: replay guard residual");
    }
    return result;
  }

public:
  Planner(const Problem& input, Limits cap) : p(input), limits(cap), form(p, cap), oracle(input.laws) {
    stats.histories = form.nodes.size();
    stats.sequences = form.sequences.size();
    // The nominal prior need not be admissible. Seed every robust
    // constraint with a law obtained from the feasibility problem.
    const auto seed = robustness::detail::extremum(oracle, Values(form.scenarios), true);
    for (std::size_t k = 0; k < form.scales.size(); ++k)
      cuts.push_back(form.cut(k, seed.weights));
    forbid_events();
  }
  Search solve(Choice mode) {
    std::vector<Ids> pending{Ids(form.nodes.size(), none)};
    while (!pending.empty()) {
      auto fixed = std::move(pending.back());
      pending.pop_back();
      ++stats.branches;
      const auto r = relax(fixed);
      if (!r) continue;
      if (stats.branches == 1) stats.relaxation = extract(*r);
      if (mode == Choice::lottery) {
        stats.best = stats.relaxation;
        lower = r->bound;
        break;
      }
      if (r->bound >= incumbent - feasibility) {
        lower = std::min(lower, r->bound);
        continue;
      }
      // Pick the first reached history with more than one positive
      // choice. Every deterministic rule belongs to at least one child.
      std::size_t split = none;
      for (std::size_t i = 0; i < form.nodes.size(); ++i)
        if (fixed[i] == none) {
          const auto& actions = form.nodes[i].choices;
          if (std::count_if(actions.begin(), actions.end(), [&](auto id) { return r->x[id] > 1.e-11; }) > 1) {
            split = i;
            break;
          }
        }
      if (split == none) {
        auto plan = stats.branches == 1 ? *stats.relaxation : extract(*r);
        if (plan.rules.size() != 1) throw std::runtime_error("commitment: unresolved integrality residual");
        lower = std::min(lower, r->bound);
        if (r->value < incumbent) {
          incumbent = r->value;
          stats.best = std::move(plan);
        }
        continue;
      }
      auto order = form.nodes[split].choices;
      std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) { return r->x[a] < r->x[b]; });
      for (auto id : order) {
        fixed[split] = id;
        pending.push_back(fixed);
      }
    }
    stats.cuts = cuts.size();
    if (stats.best) stats.lower_bound = form.scales.front().restore(lower);
    return std::move(stats);
  }
};
} // namespace detail

inline Search solve(const Problem& input, Choice mode = Choice::deterministic, Limits limits = {}) {
  detail::require(mode == Choice::deterministic || mode == Choice::lottery, "commitment: unknown choice class");
  detail::require(limits.sequences && limits.entries && limits.tableau && limits.masters && limits.visits,
                  "commitment: positive computational limits required");
  const auto p = detail::prepare(input);
  return detail::Planner(p, limits).solve(mode);
}
} // namespace policy::commitment
