// Abstract EventSchedulingProblem contract bridging MultiObjectiveProblem with exact DP,
// exhaustive verification, and open-system evolutionary solvers.

#pragma once

#include <optimization/event_scheduling/context.hpp>
#include <optimization/event_scheduling/cost.hpp>
#include <optimization/event_scheduling/event.hpp>
#include <optimization/event_scheduling/proposal.hpp>
#include <optimization/problem/problem.hpp>

#include <cmath>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

template <typename StaticCtx, typename State, typename BucketKey>
class PruningStrategy;

template <typename StaticCtx, typename State>
struct BundleExecution {
  ExecutionContext<StaticCtx, State> context;
  optimization::problem::CostVector internal_costs;
  std::vector<std::string> logs;
};

template <typename StaticCtx, typename State, typename BucketKey = std::set<std::string>>
class EventSchedulingProblem : public optimization::problem::MultiObjectiveProblem {
 public:
  using ExecCtx = ExecutionContext<StaticCtx, State>;
  using EventType = Event<StaticCtx, State>;
  using EventPtr = std::shared_ptr<const EventType>;
  using DimPtr = std::shared_ptr<const CostDimension<StaticCtx, State>>;
  using Bundle = TransitionBundle<StaticCtx, State>;
  using CostVector = optimization::problem::CostVector;
  using OpenInjector = OpenProposalInjector<StaticCtx, State>;
  using PruningPtr = std::shared_ptr<const PruningStrategy<StaticCtx, State, BucketKey>>;

  explicit EventSchedulingProblem(std::string name, double cost_rounding_scale = 0.0)
      : MultiObjectiveProblem(std::move(name)), cost_rounding_scale_(cost_rounding_scale) {}

  ~EventSchedulingProblem() override = default;

  EventSchedulingProblem& add_cost(DimPtr dim) {
    if (!dim) {
      throw std::invalid_argument("optimization::event_scheduling::EventSchedulingProblem: null CostDimension");
    }
    this->register_objective(dim->spec());
    dim_by_key_.emplace(dim->key(), dim);
    cost_dimensions_.push_back(std::move(dim));
    return *this;
  }

  // Register an independent PruningStrategy (cost bounds, admissible lower bounds, category quotas, etc.).
  EventSchedulingProblem& add_pruning(PruningPtr strategy) {
    if (strategy) pruning_strategies_.push_back(std::move(strategy));
    return *this;
  }

  const std::vector<PruningPtr>& pruning_strategies() const noexcept { return pruning_strategies_; }

  // Enforce a hard monotone upper bound (public scale) on a registered minimization CostDimension.
  EventSchedulingProblem& set_cost_upper_bound(std::string key, double max_public_value) {
    cost_upper_bounds_[std::move(key)] = max_public_value;
    return *this;
  }

  bool should_prune_transition(const ExecCtx& ctx_before, const Bundle& bundle,
                               const ExecCtx& ctx_after, const CostVector& internal_costs_after) const;

  bool should_prune_terminal(const ExecCtx& ctx, const CostVector& internal_costs) const;

  // Register a state-level open proposal injector whose returned bundles dynamically enter the search queue.
  EventSchedulingProblem& add_open_proposer(OpenInjector injector) {
    if (injector) open_proposers_.push_back(std::move(injector));
    return *this;
  }

  const std::vector<OpenInjector>& open_proposers() const noexcept { return open_proposers_; }

  const std::vector<DimPtr>& cost_dimensions() const noexcept { return cost_dimensions_; }

  // Binds all centered default CostDimensions AND lets subclasses bind centered default ProposalStrategies.
  virtual StaticCtx& bind_context(StaticCtx& static_ctx) const {
    for (const auto& dim : cost_dimensions_) {
      dim->bind_to_context(static_ctx);
    }
    return static_ctx;
  }

  // Known catalog events inspected before solving to discover instance-level non-monotone tags.
  virtual std::vector<EventPtr> iter_known_events() const { return {}; }

  // Target keys used by open-system evolutionary decoders to construct initial priority permutations.
  virtual std::vector<std::string> target_keys() const { return {}; }

  // Optional domain-informed seed permutations (e.g. geographic nearest-neighbor / sweep tours) for open GA seeding.
  virtual std::vector<std::vector<std::string>> seed_priority_orders(const StaticCtx& /*static_ctx*/) const {
    return {};
  }

  // Extract the logical target key of a TransitionBundle for target-guided open decoding.
  virtual std::string bundle_target_key(const Bundle& bundle) const {
    return bundle.target_key.empty() ? bundle.label : bundle.target_key;
  }

  // Union of all non-monotone tags declared by active context defaults and known event overrides.
  std::set<std::string> collect_non_monotone_tags(const StaticCtx& static_ctx) const {
    std::set<std::string> tags;
    for (const auto& dim : cost_dimensions_) {
      auto strat = static_ctx.find_cost_strategy(dim->key());
      if (!strat) strat = dim->default_strategy();
      if (strat) {
        tags.insert(strat->non_monotone_tags().begin(), strat->non_monotone_tags().end());
      }
    }
    for (const auto& ev : iter_known_events()) {
      if (!ev) continue;
      for (const auto& [dim_k, ov_strat] : ev->cost_overrides()) {
        if (dim_by_key_.contains(dim_k) && ov_strat) {
          tags.insert(ov_strat->non_monotone_tags().begin(), ov_strat->non_monotone_tags().end());
        }
      }
    }
    return tags;
  }

  virtual State initial_state(const StaticCtx& static_ctx) const = 0;

  CostVector initial_internal_costs(const StaticCtx& static_ctx, const State& init_state) const {
    CostVector out;
    out.reserve(cost_dimensions_.size());
    for (const auto& dim : cost_dimensions_) {
      const double raw = dim->initial_value(static_ctx, init_state);
      out.push_back(dim->spec().to_internal(raw));
    }
    return out;
  }

  // Atomically execute every event in `bundle`, updating state, incremental costs, and trace logs.
  // Uses IEEE round-half-even (`std::nearbyint`) for exact numerical parity with Python's `round()`.
  std::optional<BundleExecution<StaticCtx, State>> execute_bundle(
      const ExecCtx& ctx, const Bundle& bundle, const CostVector& acc_internal_costs) const {
    ExecCtx cur = ctx;
    CostVector costs = acc_internal_costs;
    std::vector<std::string> logs;
    logs.reserve(bundle.events.size());

    for (const auto& ev : bundle.events) {
      if (!ev) return std::nullopt;
      auto nxt = ev->apply(cur);
      if (!nxt.has_value()) return std::nullopt;
      for (std::size_t i = 0; i < cost_dimensions_.size(); ++i) {
        const double delta = cost_dimensions_[i]->evaluate(*ev, cur, *nxt);
        costs[i] += cost_dimensions_[i]->spec().to_internal(delta);
        if (auto ubit = cost_upper_bounds_.find(cost_dimensions_[i]->key()); ubit != cost_upper_bounds_.end()) {
          if (cost_dimensions_[i]->spec().to_public(costs[i]) > ubit->second + 1e-9) {
            return std::nullopt;
          }
        }
      }
      if ((!cur.env().pruning_strategies().empty() || !ev->pruning_overrides().empty()) &&
          cur.env().resolve_event_pruning(*ev, cur, *nxt, costs)) {
        return std::nullopt;
      }
      logs.push_back(ev->describe(cur, *nxt));
      cur = cur.advance(std::move(*nxt), ev);
    }

    if (cost_rounding_scale_ > 0.0) {
      for (double& c : costs) {
        c = std::nearbyint(c * cost_rounding_scale_) / cost_rounding_scale_;
      }
    }
    if (!pruning_strategies_.empty() && should_prune_transition(ctx, bundle, cur, costs)) {
      return std::nullopt;
    }
    return BundleExecution<StaticCtx, State>{std::move(cur), std::move(costs), std::move(logs)};
  }

  // Materialize a structured EventSchedule with expected (start_time, end_time), cost deltas, and annotations.
  EventSchedule<StaticCtx, State> build_schedule(const ExecCtx& terminal_ctx) const {
    EventSchedule<StaticCtx, State> sched;
    if (!terminal_ctx.static_ctx) return sched;
    const StaticCtx& st = *terminal_ctx.static_ctx;
    ExecCtx cur{&st, initial_state(st), {}};
    sched.entries.reserve(terminal_ctx.trajectory.size());
    for (const auto& ev : terminal_ctx.trajectory) {
      if (!ev) break;
      auto nxt = ev->apply(cur);
      if (!nxt.has_value()) break;
      std::vector<double> deltas;
      deltas.reserve(cost_dimensions_.size());
      for (const auto& dim : cost_dimensions_) {
        deltas.push_back(dim->evaluate(*ev, cur, *nxt));
      }
      sched.entries.push_back(ScheduledEvent<StaticCtx, State>{
          ev,
          ev->scheduled_start_time(cur, *nxt),
          ev->scheduled_end_time(cur, *nxt),
          std::move(deltas),
          ev->describe(cur, *nxt),
          ev->schedule_annotations(cur, *nxt),
      });
      cur = cur.advance(std::move(*nxt), ev);
    }
    return sched;
  }

  // Full candidate expansion combining problem transitions + any dynamically registered open proposers.
  std::vector<Bundle> expand_all_transitions(const ExecCtx& ctx) const {
    auto out = expand_transitions(ctx);
    for (const auto& inj : open_proposers_) {
      auto extra = inj(ctx);
      out.insert(out.end(), std::make_move_iterator(extra.begin()), std::make_move_iterator(extra.end()));
    }
    return out;
  }

  virtual std::vector<Bundle> expand_transitions(const ExecCtx& ctx) const = 0;

  // Optional lazy target-scoped expansion for target-guided open evolutionary decoders (avoids expanding
  // all O(N) unchosen targets at every step). Return std::nullopt to fall back to expand_all_transitions.
  virtual std::optional<std::vector<Bundle>> expand_transitions_for_target(
      const ExecCtx& /*ctx*/, const std::string& /*target_key*/) const {
    return std::nullopt;
  }

  virtual bool is_terminal(const ExecCtx& ctx) const = 0;

  // DP bucket key grouping states that are candidates for exact dominance pruning.
  virtual BucketKey bucket_key(const State& state) const = 0;

  // Monotone temporal coordinates used for fast sorted dominance pruning within each DP bucket.
  virtual int state_period(const State& state) const { return state.period; }
  virtual double state_clock(const State& state) const { return state.clock; }

  // Base comparability check before dimension dominance and cost dominance.
  virtual bool states_comparable_for_dominance(const State& a, const State& b,
                                               const StaticCtx& /*static_ctx*/, double eps = 1e-9) const {
    return state_period(a) == state_period(b) && state_clock(a) <= state_clock(b) + eps;
  }

  // Strict clock advantage check: true when arriving earlier strictly helps future feasibility/costs.
  virtual bool state_clock_strictly_better(const State& a, const State& b,
                                           const StaticCtx& /*static_ctx*/, double eps = 1e-9) const {
    return state_clock(a) < state_clock(b) - eps;
  }

  // Optional terminal deduplication key beyond internal_costs (subclasses may include trajectory summaries).
  virtual std::string terminal_signature(const ExecCtx& /*ctx*/, const CostVector& /*internal_costs*/) const {
    return "";
  }

 private:
  double cost_rounding_scale_;
  std::vector<DimPtr> cost_dimensions_;
  std::unordered_map<std::string, DimPtr> dim_by_key_;
  std::unordered_map<std::string, double> cost_upper_bounds_;
  std::vector<OpenInjector> open_proposers_;
  std::vector<PruningPtr> pruning_strategies_;
};

}  // namespace optimization::event_scheduling
