// Independent, composable PruningStrategy abstraction for multi-objective event scheduling.
//
// Separates three orthogonal pruning mechanisms cleanly from problem dynamics and solver loops:
//   1. Transition / prefix / branch-and-bound pruning (`should_prune_transition`):
//      hard cost upper bounds, admissible lower bounds (`g(s) + h(s) > U`), category quotas,
//      and domain feasibility filters (shared across Exact DP, Exhaustive Tree, and Open GA).
//   2. Terminal validity gating (`should_prune_terminal`):
//      post-completion acceptance constraints (e.g. minimum visited category quotas).
//   3. State-bucket dominance & compression (`dominates_in_bucket` / `prune_bucket`):
//      exact tag-protected Pareto dominance (default), epsilon-dominance approximation,
//      and Pareto beam-width capping for scalable DP frontier control.

#pragma once

#include <optimization/event_scheduling/problem.hpp>
#include <optimization/problem/pareto.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class PruningStrategy {
 public:
  using ProblemType = EventSchedulingProblem<StaticCtx, State, BucketKey>;
  using ExecCtx = ExecutionContext<StaticCtx, State>;
  using Bundle = TransitionBundle<StaticCtx, State>;
  using Label = ScheduleLabel<StaticCtx, State>;
  using CostVector = optimization::problem::CostVector;

  explicit PruningStrategy(std::string description = "pruning_strategy")
      : description_(std::move(description)) {}

  virtual ~PruningStrategy() = default;

  const std::string& description() const noexcept { return description_; }

  virtual bool should_prune_transition(const ProblemType& /*problem*/, const ExecCtx& /*ctx_before*/,
                                       const Bundle& /*bundle*/, const ExecCtx& /*ctx_after*/,
                                       const CostVector& /*internal_costs_after*/) const {
    return false;
  }

  virtual bool should_prune_terminal(const ProblemType& /*problem*/, const ExecCtx& /*ctx*/,
                                     const CostVector& /*internal_costs*/) const {
    return false;
  }

  virtual bool dominates_in_bucket(const ProblemType& /*problem*/, const Label& /*a*/, const Label& /*b*/,
                                   const std::set<std::string>& /*non_monotone_tags*/,
                                   double /*eps*/ = 1e-9) const {
    return false;
  }

  virtual std::vector<Label> prune_bucket(const ProblemType& /*problem*/, std::vector<Label> labels,
                                          const std::set<std::string>& /*non_monotone_tags*/,
                                          double /*eps*/ = 1e-9) const {
    return labels;
  }

 private:
  std::string description_;
};

// Out-of-line problem pruning delegation now that PruningStrategy is complete.
template <typename StaticCtx, typename State, typename BucketKey>
bool EventSchedulingProblem<StaticCtx, State, BucketKey>::should_prune_transition(
    const ExecCtx& ctx_before, const Bundle& bundle,
    const ExecCtx& ctx_after, const CostVector& internal_costs_after) const {
  for (const auto& p : pruning_strategies_) {
    if (p && p->should_prune_transition(*this, ctx_before, bundle, ctx_after, internal_costs_after)) {
      return true;
    }
  }
  return false;
}

template <typename StaticCtx, typename State, typename BucketKey>
bool EventSchedulingProblem<StaticCtx, State, BucketKey>::should_prune_terminal(
    const ExecCtx& ctx, const CostVector& internal_costs) const {
  for (const auto& p : pruning_strategies_) {
    if (p && p->should_prune_terminal(*this, ctx, internal_costs)) {
      return true;
    }
  }
  return false;
}

// Exact Proposition-1 tag-protected Pareto dominance (zero false pruning).
template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class ExactTagProtectedDominancePruning : public PruningStrategy<StaticCtx, State, BucketKey> {
 public:
  using Base = PruningStrategy<StaticCtx, State, BucketKey>;
  using typename Base::Label;
  using typename Base::ProblemType;

  explicit ExactTagProtectedDominancePruning(std::string description = "exact_tag_protected_dominance")
      : Base(std::move(description)) {}

  bool dominates_in_bucket(const ProblemType& problem, const Label& a, const Label& b,
                           const std::set<std::string>& non_monotone_tags, double eps = 1e-9) const override {
    const State& sa = a.ctx.state;
    const State& sb = b.ctx.state;
    const StaticCtx& st = a.ctx.env();

    if (!problem.states_comparable_for_dominance(sa, sb, st, eps)) return false;

    for (const auto& t_name : non_monotone_tags) {
      for (const auto& dim : problem.cost_dimensions()) {
        if (dim->project_tag_for_equality(t_name, sa) != dim->project_tag_for_equality(t_name, sb)) {
          return false;
        }
      }
    }

    for (const auto& dim : problem.cost_dimensions()) {
      if (!dim->state_dominance_le(sa, sb, st)) return false;
    }

    if (!optimization::problem::weakly_dominates(a.internal_costs, b.internal_costs, eps)) {
      return false;
    }

    if (problem.state_clock_strictly_better(sa, sb, st, eps)) return true;

    if (non_monotone_tags.empty()) {
      for (const auto& dim : problem.cost_dimensions()) {
        if (dim->state_strictly_better(sa, sb, st)) return true;
      }
    }

    for (std::size_t i = 0; i < a.internal_costs.size(); ++i) {
      if (a.internal_costs[i] < b.internal_costs[i] - eps) return true;
    }
    return false;
  }

  std::vector<Label> prune_bucket(const ProblemType& problem, std::vector<Label> labels,
                                  const std::set<std::string>& nm_tags, double eps = 1e-9) const override {
    if (labels.size() <= 1) return labels;
    std::sort(labels.begin(), labels.end(), [&](const Label& a, const Label& b) {
      const int pa = problem.state_period(a.ctx.state);
      const int pb = problem.state_period(b.ctx.state);
      if (pa != pb) return pa < pb;
      const double ca = problem.state_clock(a.ctx.state);
      const double cb = problem.state_clock(b.ctx.state);
      if (ca != cb) return ca < cb;
      return a.internal_costs < b.internal_costs;
    });

    std::vector<Label> kept;
    kept.reserve(labels.size());
    for (auto& cand : labels) {
      const int c_period = problem.state_period(cand.ctx.state);
      bool dom = false;
      for (const auto& p : kept) {
        if (problem.state_period(p.ctx.state) == c_period &&
            dominates_in_bucket(problem, p, cand, nm_tags, eps)) {
          dom = true;
          break;
        }
      }
      if (!dom) kept.push_back(std::move(cand));
    }
    return kept;
  }
};

// Controlled approximate epsilon-dominance pruning for scalable DP frontiers.
template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class EpsilonDominancePruning final : public ExactTagProtectedDominancePruning<StaticCtx, State, BucketKey> {
 public:
  using Base = ExactTagProtectedDominancePruning<StaticCtx, State, BucketKey>;
  using typename Base::Label;
  using typename Base::ProblemType;

  explicit EpsilonDominancePruning(std::vector<double> tolerances)
      : Base("epsilon_dominance"), tolerances_(std::move(tolerances)) {}

  bool dominates_in_bucket(const ProblemType& problem, const Label& a, const Label& b,
                           const std::set<std::string>& non_monotone_tags, double eps = 1e-9) const override {
    const State& sa = a.ctx.state;
    const State& sb = b.ctx.state;
    const StaticCtx& st = a.ctx.env();
    if (!problem.states_comparable_for_dominance(sa, sb, st, eps)) return false;
    for (const auto& t_name : non_monotone_tags) {
      for (const auto& dim : problem.cost_dimensions()) {
        if (dim->project_tag_for_equality(t_name, sa) != dim->project_tag_for_equality(t_name, sb)) {
          return false;
        }
      }
    }
    for (const auto& dim : problem.cost_dimensions()) {
      if (!dim->state_dominance_le(sa, sb, st)) return false;
    }
    for (std::size_t k = 0; k < a.internal_costs.size(); ++k) {
      const double tol = k < tolerances_.size() ? tolerances_[k] : (tolerances_.size() == 1 ? tolerances_[0] : 0.0);
      if (a.internal_costs[k] > b.internal_costs[k] + std::max(eps, tol)) return false;
    }
    return true;
  }

 private:
  std::vector<double> tolerances_;
};

// Pareto beam-width bucket cap retaining per-axis extremes + lowest utopia-distance labels up to `max_width`.
template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class BeamWidthBucketPruning final : public PruningStrategy<StaticCtx, State, BucketKey> {
 public:
  using Base = PruningStrategy<StaticCtx, State, BucketKey>;
  using typename Base::Label;
  using typename Base::ProblemType;
  using BasePtr = std::shared_ptr<const PruningStrategy<StaticCtx, State, BucketKey>>;

  explicit BeamWidthBucketPruning(std::size_t max_width = 16, BasePtr base_dominance = nullptr)
      : Base("beam_width(" + std::to_string(max_width) + ")"),
        max_width_(std::max<std::size_t>(1, max_width)),
        base_dominance_(base_dominance
                            ? std::move(base_dominance)
                            : std::make_shared<ExactTagProtectedDominancePruning<StaticCtx, State, BucketKey>>()) {}

  std::vector<Label> prune_bucket(const ProblemType& problem, std::vector<Label> labels,
                                  const std::set<std::string>& nm_tags, double eps = 1e-9) const override {
    auto kept = base_dominance_->prune_bucket(problem, std::move(labels), nm_tags, eps);
    if (kept.size() <= max_width_) return kept;
    const std::size_t m = kept[0].internal_costs.size();
    if (m == 0) {
      kept.resize(max_width_);
      return kept;
    }

    std::vector<double> mins(m, 1e300), maxs(m, -1e300);
    for (const auto& lb : kept) {
      for (std::size_t k = 0; k < m; ++k) {
        mins[k] = std::min(mins[k], lb.internal_costs[k]);
        maxs[k] = std::max(maxs[k], lb.internal_costs[k]);
      }
    }
    std::vector<double> spans(m, 1.0);
    for (std::size_t k = 0; k < m; ++k) {
      const double sp = maxs[k] - mins[k];
      spans[k] = sp > 1e-9 ? sp : 1.0;
    }

    std::set<std::size_t> chosen;
    for (std::size_t k = 0; k < m && chosen.size() < max_width_; ++k) {
      std::size_t best_i = 0;
      for (std::size_t i = 1; i < kept.size(); ++i) {
        if (kept[i].internal_costs[k] < kept[best_i].internal_costs[k]) best_i = i;
      }
      chosen.insert(best_i);
    }

    std::vector<std::pair<double, std::size_t>> scores;
    scores.reserve(kept.size());
    for (std::size_t i = 0; i < kept.size(); ++i) {
      double d2 = 0.0;
      for (std::size_t k = 0; k < m; ++k) {
        const double z = (kept[i].internal_costs[k] - mins[k]) / spans[k];
        d2 += z * z;
      }
      scores.emplace_back(d2, i);
    }
    std::sort(scores.begin(), scores.end());
    for (const auto& [_, idx] : scores) {
      if (chosen.size() >= max_width_) break;
      chosen.insert(idx);
    }

    std::vector<Label> out;
    out.reserve(chosen.size());
    for (std::size_t idx : chosen) out.push_back(std::move(kept[idx]));
    return out;
  }

 private:
  std::size_t max_width_;
  BasePtr base_dominance_;
};

// Hard monotone upper bound on a minimization objective.
template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class CostUpperBoundPruning final : public PruningStrategy<StaticCtx, State, BucketKey> {
 public:
  using Base = PruningStrategy<StaticCtx, State, BucketKey>;
  using typename Base::Bundle;
  using typename Base::CostVector;
  using typename Base::ExecCtx;
  using typename Base::ProblemType;

  CostUpperBoundPruning(std::string cost_key, double max_public_value)
      : Base("cost_upper_bound(" + cost_key + ")"),
        cost_key_(std::move(cost_key)),
        max_public_value_(max_public_value) {}

  bool should_prune_transition(const ProblemType& problem, const ExecCtx&, const Bundle&, const ExecCtx&,
                               const CostVector& internal_costs_after) const override {
    if (!problem.objectives().contains(cost_key_)) return false;
    const std::size_t idx = problem.objectives().index_of(cost_key_);
    return problem.objectives()[idx].to_public(internal_costs_after[idx]) > max_public_value_ + 1e-9;
  }

 private:
  std::string cost_key_;
  double max_public_value_;
};

// Exact branch-and-bound pruning: prunes whenever `public_cost[cost_key] + lower_bound(ctx_after) > max_public_value`.
template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class AdmissibleLowerBoundPruning final : public PruningStrategy<StaticCtx, State, BucketKey> {
 public:
  using Base = PruningStrategy<StaticCtx, State, BucketKey>;
  using typename Base::Bundle;
  using typename Base::CostVector;
  using typename Base::ExecCtx;
  using typename Base::ProblemType;
  using LowerBoundFn = std::function<double(const ProblemType&, const ExecCtx&)>;

  AdmissibleLowerBoundPruning(std::string cost_key, double max_public_value, LowerBoundFn lb_fn,
                              std::string description = "admissible_lower_bound")
      : Base(std::move(description)),
        cost_key_(std::move(cost_key)),
        max_public_value_(max_public_value),
        lb_fn_(std::move(lb_fn)) {}

  bool should_prune_transition(const ProblemType& problem, const ExecCtx&, const Bundle&, const ExecCtx& ctx_after,
                               const CostVector& internal_costs_after) const override {
    if (!lb_fn_ || !problem.objectives().contains(cost_key_)) return false;
    const std::size_t idx = problem.objectives().index_of(cost_key_);
    const double pub = problem.objectives()[idx].to_public(internal_costs_after[idx]);
    return (pub + lb_fn_(problem, ctx_after)) > max_public_value_ + 1e-9;
  }

 private:
  std::string cost_key_;
  double max_public_value_;
  LowerBoundFn lb_fn_;
};

// User-defined functional transition and/or terminal pruner.
template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class PredicatePruning final : public PruningStrategy<StaticCtx, State, BucketKey> {
 public:
  using Base = PruningStrategy<StaticCtx, State, BucketKey>;
  using typename Base::Bundle;
  using typename Base::CostVector;
  using typename Base::ExecCtx;
  using typename Base::ProblemType;
  using TransitionFn =
      std::function<bool(const ProblemType&, const ExecCtx&, const Bundle&, const ExecCtx&, const CostVector&)>;
  using TerminalFn = std::function<bool(const ProblemType&, const ExecCtx&, const CostVector&)>;

  explicit PredicatePruning(TransitionFn transition_fn = nullptr, TerminalFn terminal_fn = nullptr,
                            std::string description = "predicate_pruning")
      : Base(std::move(description)),
        transition_fn_(std::move(transition_fn)),
        terminal_fn_(std::move(terminal_fn)) {}

  bool should_prune_transition(const ProblemType& problem, const ExecCtx& ctx_before, const Bundle& bundle,
                               const ExecCtx& ctx_after, const CostVector& internal_costs_after) const override {
    return transition_fn_ ? transition_fn_(problem, ctx_before, bundle, ctx_after, internal_costs_after) : false;
  }

  bool should_prune_terminal(const ProblemType& problem, const ExecCtx& ctx,
                             const CostVector& internal_costs) const override {
    return terminal_fn_ ? terminal_fn_(problem, ctx, internal_costs) : false;
  }

 private:
  TransitionFn transition_fn_;
  TerminalFn terminal_fn_;
};

// Composes multiple PruningStrategy layers (OR on transition/terminal prunes; sequential on bucket pruning).
template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class CompositePruningStrategy final : public PruningStrategy<StaticCtx, State, BucketKey> {
 public:
  using Base = PruningStrategy<StaticCtx, State, BucketKey>;
  using typename Base::Bundle;
  using typename Base::CostVector;
  using typename Base::ExecCtx;
  using typename Base::Label;
  using typename Base::ProblemType;
  using StrategyPtr = std::shared_ptr<const PruningStrategy<StaticCtx, State, BucketKey>>;

  explicit CompositePruningStrategy(std::vector<StrategyPtr> strategies,
                                    std::string description = "composite_pruning")
      : Base(std::move(description)), strategies_(std::move(strategies)) {}

  bool should_prune_transition(const ProblemType& problem, const ExecCtx& ctx_before, const Bundle& bundle,
                               const ExecCtx& ctx_after, const CostVector& internal_costs_after) const override {
    for (const auto& s : strategies_) {
      if (s && s->should_prune_transition(problem, ctx_before, bundle, ctx_after, internal_costs_after)) return true;
    }
    return false;
  }

  bool should_prune_terminal(const ProblemType& problem, const ExecCtx& ctx,
                             const CostVector& internal_costs) const override {
    for (const auto& s : strategies_) {
      if (s && s->should_prune_terminal(problem, ctx, internal_costs)) return true;
    }
    return false;
  }

  std::vector<Label> prune_bucket(const ProblemType& problem, std::vector<Label> labels,
                                  const std::set<std::string>& nm_tags, double eps = 1e-9) const override {
    for (const auto& s : strategies_) {
      if (!s) continue;
      labels = s->prune_bucket(problem, std::move(labels), nm_tags, eps);
      if (labels.empty()) break;
    }
    return labels;
  }

 private:
  std::vector<StrategyPtr> strategies_;
};

}  // namespace optimization::event_scheduling
