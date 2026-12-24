// Context separation for discrete-event scheduling: StaticContext x RuntimeState -> ExecutionContext.
//
// - ScheduleTime represents a lexicographically ordered discrete-continuous scheduling clock (period, clock).
// - StaticContextBase holds BOTH centered default dictionaries:
//     1. `cost_strategies`: centered default CostStrategy proposals keyed by cost dimension key.
//     2. `proposal_strategies`: centered default ProposalStrategy generators keyed by proposal hook key.
// - ScheduleState is a ready-to-use domain-agnostic persistent state (period, clock, completed event IDs, tags).
// - ExecutionContext pairs a non-owning pointer to immutable StaticContext with the current RuntimeState
//   and the immutable trajectory of applied events.

#pragma once

#include <optimization/event_scheduling/tags.hpp>

#include <cmath>
#include <cstdint>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

template <typename StaticCtx, typename State>
class Event;

template <typename StaticCtx, typename State>
class CostStrategy;

template <typename StaticCtx, typename State>
class ProposalStrategy;

template <typename StaticCtx, typename State>
struct EventPruneRule;

template <typename StaticCtx, typename State>
struct TransitionBundle;

template <typename StaticCtx, typename State>
struct ExecutionContext;

// Discrete-continuous scheduling timestamp (e.g. day & hour, shift & minute, cycle & offset).
struct ScheduleTime {
  int period = 0;
  double clock = 0.0;

  double elapsed_periods(double period_length, double origin_clock = 0.0) const noexcept {
    return static_cast<double>(period) + (clock - origin_clock) / period_length;
  }

  bool operator==(const ScheduleTime& o) const noexcept {
    return period == o.period && std::abs(clock - o.clock) <= 1e-9;
  }
};

// Base static context mixin holding centered default CostStrategy and ProposalStrategy registries.
// Domain-specific static contexts inherit from this class and add environment data (machines, locations, calendars, etc.).
template <typename DerivedStaticCtx, typename State>
class StaticContextBase {
 public:
  using StrategyPtr = std::shared_ptr<const CostStrategy<DerivedStaticCtx, State>>;
  using ProposalPtr = std::shared_ptr<const ProposalStrategy<DerivedStaticCtx, State>>;
  using PruneRulePtr = std::shared_ptr<const EventPruneRule<DerivedStaticCtx, State>>;
  using EventType = Event<DerivedStaticCtx, State>;
  using ExecCtx = ExecutionContext<DerivedStaticCtx, State>;
  using Bundle = TransitionBundle<DerivedStaticCtx, State>;

  DerivedStaticCtx& register_cost_strategy(const std::string& cost_key, StrategyPtr strategy, bool overwrite = false) {
    if (!strategy) {
      throw std::invalid_argument("optimization::event_scheduling: cannot register null CostStrategy for '" + cost_key + "'");
    }
    if (overwrite || !cost_strategies_.contains(cost_key)) {
      cost_strategies_[cost_key] = std::move(strategy);
    }
    return static_cast<DerivedStaticCtx&>(*this);
  }

  StrategyPtr find_cost_strategy(const std::string& cost_key) const {
    auto it = cost_strategies_.find(cost_key);
    return it == cost_strategies_.end() ? nullptr : it->second;
  }

  const std::unordered_map<std::string, StrategyPtr>& cost_strategies() const noexcept {
    return cost_strategies_;
  }

  // Evaluate the centered default cost strategy registered for `cost_key`, allowing per-event overrides to wrap defaults.
  double eval_default_cost(const std::string& cost_key, const EventType& event,
                           const ExecCtx& ctx_before, const State& state_after) const {
    auto it = cost_strategies_.find(cost_key);
    if (it == cost_strategies_.end() || !it->second) {
      throw std::out_of_range("optimization::event_scheduling: no default CostStrategy registered for '" + cost_key + "'");
    }
    return (*it->second)(event, ctx_before, state_after);
  }

  // Register a centered default proposal generator under `proposal_key` (e.g. "target_access", "post_event_egress").
  DerivedStaticCtx& register_proposal_strategy(const std::string& proposal_key, ProposalPtr strategy,
                                               bool overwrite = false) {
    if (!strategy) {
      throw std::invalid_argument("optimization::event_scheduling: cannot register null ProposalStrategy for '" + proposal_key + "'");
    }
    if (overwrite || !proposal_strategies_.contains(proposal_key)) {
      proposal_strategies_[proposal_key] = std::move(strategy);
    }
    return static_cast<DerivedStaticCtx&>(*this);
  }

  ProposalPtr find_proposal_strategy(const std::string& proposal_key) const {
    auto it = proposal_strategies_.find(proposal_key);
    return it == proposal_strategies_.end() ? nullptr : it->second;
  }

  const std::unordered_map<std::string, ProposalPtr>& proposal_strategies() const noexcept {
    return proposal_strategies_;
  }

  // Invoke the centered default proposal strategy for `proposal_key` (returns empty if none registered).
  std::vector<Bundle> propose_default(const std::string& proposal_key, const EventType& anchor_event,
                                      const ExecCtx& ctx) const {
    auto it = proposal_strategies_.find(proposal_key);
    if (it == proposal_strategies_.end() || !it->second) return {};
    return (*it->second)(anchor_event, ctx);
  }

  // Dual centered + event-distributed proposal resolution:
  //   - If `anchor_event` defines a local ProposalStrategy for `proposal_key`:
  //       * `replace`: returns local proposals (which may wrap `propose_default` internally).
  //       * `augment`: runs `propose_default` and appends local proposals into the search queue.
  //   - Otherwise runs `propose_default`.
  std::vector<Bundle> resolve_proposals(const std::string& proposal_key, const EventType& anchor_event,
                                        const ExecCtx& ctx) const;

  // Register a centered event-level pruning rule under `pruning_key` (e.g. "winter_dusk_gate").
  DerivedStaticCtx& register_pruning_strategy(const std::string& pruning_key, PruneRulePtr rule,
                                              bool overwrite = false) {
    if (!rule) {
      throw std::invalid_argument("optimization::event_scheduling: cannot register null EventPruneRule for '" +
                                  pruning_key + "'");
    }
    if (overwrite || !pruning_strategies_.contains(pruning_key)) {
      pruning_strategies_[pruning_key] = std::move(rule);
    }
    return static_cast<DerivedStaticCtx&>(*this);
  }

  PruneRulePtr find_pruning_strategy(const std::string& pruning_key) const {
    auto it = pruning_strategies_.find(pruning_key);
    return it == pruning_strategies_.end() ? nullptr : it->second;
  }

  const std::unordered_map<std::string, PruneRulePtr>& pruning_strategies() const noexcept {
    return pruning_strategies_;
  }

  bool eval_default_pruning(const std::string& pruning_key, const EventType& event,
                            const ExecCtx& ctx_before, const State& state_after,
                            const std::vector<double>& internal_costs) const;

  // Dual centered + event-distributed pruning check for an applied event.
  bool resolve_event_pruning(const EventType& event, const ExecCtx& ctx_before,
                             const State& state_after, const std::vector<double>& internal_costs) const;

 private:
  std::unordered_map<std::string, StrategyPtr> cost_strategies_;
  std::unordered_map<std::string, ProposalPtr> proposal_strategies_;
  std::unordered_map<std::string, PruneRulePtr> pruning_strategies_;
};

// Domain-agnostic persistent runtime state for general discrete-event scheduling problems.
struct ScheduleState {
  int period = 0;
  double clock = 0.0;
  std::set<std::string> completed_events;
  TagMap tags;

  TagValue get_tag(const std::string& key, const TagValue& default_value = std::monostate{}) const {
    auto it = tags.find(key);
    return it == tags.end() ? default_value : it->second;
  }

  bool has_tag(const std::string& key) const { return tags.contains(key); }

  ScheduleState with_tag(const std::string& key, TagValue value) const {
    ScheduleState next = *this;
    next.tags[key] = std::move(value);
    return next;
  }

  ScheduleState with_clock_rounded(double c, double scale = 1e4) const {
    ScheduleState next = *this;
    next.clock = scale > 0.0 ? std::nearbyint(c * scale) / scale : c;
    return next;
  }
};

// Immutable execution snapshot pairing StaticContext x RuntimeState and the event history.
template <typename StaticCtx, typename State>
struct ExecutionContext {
  using EventPtr = std::shared_ptr<const Event<StaticCtx, State>>;

  const StaticCtx* static_ctx = nullptr;
  State state;
  std::vector<EventPtr> trajectory;

  const StaticCtx& env() const {
    if (!static_ctx) {
      throw std::logic_error("optimization::event_scheduling::ExecutionContext: null static_ctx");
    }
    return *static_ctx;
  }

  ExecutionContext advance(State next_state, EventPtr applied_event) const {
    ExecutionContext next;
    next.static_ctx = static_ctx;
    next.state = std::move(next_state);
    next.trajectory = trajectory;
    next.trajectory.push_back(std::move(applied_event));
    return next;
  }
};

}  // namespace optimization::event_scheduling
