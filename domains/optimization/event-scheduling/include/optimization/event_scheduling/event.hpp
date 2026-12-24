// Event hierarchy with immutable per-instance `.define_cost` AND `.define_proposal` overrides,
// plus atomic TransitionBundle macros.

#pragma once

#include <optimization/event_scheduling/context.hpp>
#include <optimization/event_scheduling/cost.hpp>
#include <optimization/event_scheduling/proposal.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

enum class PruningMergeMode {
  augment,  // Prune if EITHER centered rule OR local event rule triggers
  replace,  // Replace centered rule for this key with local event rule
};

template <typename StaticCtx, typename State>
struct EventPruneRule {
  using Fn = std::function<bool(const Event<StaticCtx, State>&, const ExecutionContext<StaticCtx, State>&,
                                const State&, const std::vector<double>&)>;
  Fn fn;
  std::string description = "event_prune_rule";
  PruningMergeMode mode = PruningMergeMode::augment;

  bool operator()(const Event<StaticCtx, State>& ev, const ExecutionContext<StaticCtx, State>& ctx_before,
                  const State& state_after, const std::vector<double>& internal_costs) const {
    return fn ? fn(ev, ctx_before, state_after, internal_costs) : false;
  }
};

template <typename StaticCtx, typename State>
std::shared_ptr<const EventPruneRule<StaticCtx, State>> make_event_prune_rule(
    typename EventPruneRule<StaticCtx, State>::Fn fn,
    std::string description = "event_prune_rule",
    PruningMergeMode mode = PruningMergeMode::augment) {
  return std::make_shared<const EventPruneRule<StaticCtx, State>>(
      EventPruneRule<StaticCtx, State>{std::move(fn), std::move(description), mode});
}

template <typename StaticCtx, typename State>
struct ScheduledEvent {
  std::shared_ptr<const Event<StaticCtx, State>> event;
  ScheduleTime start_time;
  ScheduleTime end_time;
  std::vector<double> incremental_costs;
  std::string description;
  TagMap annotations;

  std::string kind() const { return event ? event->kind() : ""; }

  TagValue annotation(const std::string& key, const TagValue& default_value = std::monostate{}) const {
    auto it = annotations.find(key);
    return it == annotations.end() ? default_value : it->second;
  }
};

template <typename StaticCtx, typename State>
struct EventSchedule {
  std::vector<ScheduledEvent<StaticCtx, State>> entries;

  std::size_t size() const noexcept { return entries.size(); }
  bool empty() const noexcept { return entries.empty(); }
};

template <typename StaticCtx, typename State>
struct ScheduleLabel {
  ExecutionContext<StaticCtx, State> ctx;
  std::vector<double> internal_costs;
  std::vector<std::string> logs;
};

// Atomic macro-transition consisting of an ordered sequence of events.
template <typename StaticCtx, typename State>
struct TransitionBundle {
  using EventPtr = std::shared_ptr<const Event<StaticCtx, State>>;

  std::string label;
  std::vector<EventPtr> events;
  std::string target_key;  // Optional logical target identifier for target-guided open search decoders
};

template <typename StaticCtx, typename State>
class Event {
 public:
  using ExecCtx = ExecutionContext<StaticCtx, State>;
  using StrategyPtr = std::shared_ptr<const CostStrategy<StaticCtx, State>>;
  using ProposalPtr = std::shared_ptr<const ProposalStrategy<StaticCtx, State>>;
  using PruneRulePtr = std::shared_ptr<const EventPruneRule<StaticCtx, State>>;
  using EventPtr = std::shared_ptr<const Event<StaticCtx, State>>;
  using EvalFn = typename FunctionalCostStrategy<StaticCtx, State>::EvalFn;
  using ProposeFn = typename FunctionalProposalStrategy<StaticCtx, State>::ProposeFn;
  using PruneFn = typename EventPruneRule<StaticCtx, State>::Fn;

  virtual ~Event() = default;

  virtual std::string kind() const = 0;

  // Pure state transition; returns std::nullopt when preconditions, windows, or constraints fail.
  virtual std::optional<State> apply(const ExecCtx& ctx) const = 0;

  // Human-readable trace entry for a valid transition ctx_before -> state_after.
  virtual std::string describe(const ExecCtx& ctx_before, const State& state_after) const = 0;

  // Expected scheduled start/end times and extensible per-execution annotations (e.g. geo-position in travel_route).
  virtual ScheduleTime scheduled_start_time(const ExecCtx& ctx_before, const State& /*state_after*/) const {
    return ScheduleTime{ctx_before.state.period, ctx_before.state.clock};
  }

  virtual ScheduleTime scheduled_end_time(const ExecCtx& /*ctx_before*/, const State& state_after) const {
    return ScheduleTime{state_after.period, state_after.clock};
  }

  virtual TagMap schedule_annotations(const ExecCtx& /*ctx_before*/, const State& /*state_after*/) const {
    return {};
  }

  // Deep-copy hook enabling immutable fluent `.define_cost(...)` / `.define_proposal(...)` chains.
  virtual std::shared_ptr<Event<StaticCtx, State>> clone_event() const = 0;

  // ---- Distributed per-event Cost Overrides ----
  EventPtr define_cost(const std::string& cost_key, StrategyPtr strategy) const {
    auto copy = clone_event();
    copy->cost_overrides_[cost_key] = std::move(strategy);
    return copy;
  }

  EventPtr define_cost(const std::string& cost_key, EvalFn fn,
                       std::string description = "instance_override",
                       std::set<std::string> non_monotone_tags = {}) const {
    return define_cost(cost_key, make_cost_strategy<StaticCtx, State>(
                                     std::move(fn), std::move(description), std::move(non_monotone_tags)));
  }

  EventPtr define_constant_cost(const std::string& cost_key, double value,
                                std::string description = "instance_override",
                                std::set<std::string> non_monotone_tags = {}) const {
    return define_cost(cost_key, make_constant_cost<StaticCtx, State>(
                                     value, std::move(description), std::move(non_monotone_tags)));
  }

  StrategyPtr get_cost_strategy(const std::string& cost_key) const {
    auto it = cost_overrides_.find(cost_key);
    return it == cost_overrides_.end() ? nullptr : it->second;
  }

  const std::map<std::string, StrategyPtr>& cost_overrides() const noexcept { return cost_overrides_; }

  // ---- Distributed per-event Search / Proposal Overrides ----
  EventPtr define_proposal(const std::string& proposal_key, ProposalPtr strategy) const {
    auto copy = clone_event();
    copy->proposal_overrides_[proposal_key] = std::move(strategy);
    return copy;
  }

  EventPtr define_proposal(const std::string& proposal_key, ProposeFn fn,
                           ProposalMergeMode mode = ProposalMergeMode::augment,
                           std::string description = "event_proposal_override") const {
    return define_proposal(proposal_key, make_proposal_strategy<StaticCtx, State>(
                                             std::move(fn), std::move(description), mode));
  }

  ProposalPtr get_proposal_strategy(const std::string& proposal_key) const {
    auto it = proposal_overrides_.find(proposal_key);
    return it == proposal_overrides_.end() ? nullptr : it->second;
  }

  const std::map<std::string, ProposalPtr>& proposal_overrides() const noexcept {
    return proposal_overrides_;
  }

  // ---- Distributed per-event Pruning Overrides ----
  EventPtr define_pruning(const std::string& pruning_key, PruneRulePtr rule) const {
    auto copy = clone_event();
    copy->pruning_overrides_[pruning_key] = std::move(rule);
    return copy;
  }

  EventPtr define_pruning(const std::string& pruning_key, PruneFn fn,
                          PruningMergeMode mode = PruningMergeMode::augment,
                          std::string description = "event_pruning_override") const {
    return define_pruning(pruning_key, make_event_prune_rule<StaticCtx, State>(
                                           std::move(fn), std::move(description), mode));
  }

  EventPtr define_pruning(PruneFn fn, std::string description = "event_pruning_override") const {
    const std::string key = "__local_" + std::to_string(pruning_overrides_.size()) + "_" + description;
    return define_pruning(key, std::move(fn), PruningMergeMode::augment, std::move(description));
  }

  PruneRulePtr get_pruning_rule(const std::string& pruning_key) const {
    auto it = pruning_overrides_.find(pruning_key);
    return it == pruning_overrides_.end() ? nullptr : it->second;
  }

  const std::map<std::string, PruneRulePtr>& pruning_overrides() const noexcept {
    return pruning_overrides_;
  }

  // ---- Extensible Node/Event Metadata ----
  EventPtr with_info(std::string key, TagValue value) const {
    auto copy = clone_event();
    copy->metadata_[std::move(key)] = std::move(value);
    return copy;
  }

  EventPtr with_metadata(TagMap info_map) const {
    auto copy = clone_event();
    for (auto& [k, v] : info_map) copy->metadata_[k] = std::move(v);
    return copy;
  }

  TagValue info(const std::string& key, const TagValue& default_value = std::monostate{}) const {
    auto it = metadata_.find(key);
    return it == metadata_.end() ? default_value : it->second;
  }

  const TagMap& metadata() const noexcept { return metadata_; }

 protected:
  std::map<std::string, StrategyPtr> cost_overrides_;
  std::map<std::string, ProposalPtr> proposal_overrides_;
  std::map<std::string, PruneRulePtr> pruning_overrides_;
  TagMap metadata_;
};

// Out-of-line definition of StaticContextBase::resolve_proposals now that Event and ProposalStrategy are complete.
template <typename DerivedStaticCtx, typename State>
std::vector<TransitionBundle<DerivedStaticCtx, State>>
StaticContextBase<DerivedStaticCtx, State>::resolve_proposals(
    const std::string& proposal_key, const EventType& anchor_event, const ExecCtx& ctx) const {
  auto local = anchor_event.get_proposal_strategy(proposal_key);
  if (!local) {
    return propose_default(proposal_key, anchor_event, ctx);
  }
  if (local->merge_mode() == ProposalMergeMode::replace) {
    return (*local)(anchor_event, ctx);
  }
  std::vector<Bundle> out = propose_default(proposal_key, anchor_event, ctx);
  std::vector<Bundle> extra = (*local)(anchor_event, ctx);
  out.insert(out.end(), std::make_move_iterator(extra.begin()), std::make_move_iterator(extra.end()));
  return out;
}

template <typename DerivedStaticCtx, typename State>
bool StaticContextBase<DerivedStaticCtx, State>::eval_default_pruning(
    const std::string& pruning_key, const EventType& event,
    const ExecCtx& ctx_before, const State& state_after,
    const std::vector<double>& internal_costs) const {
  auto it = pruning_strategies_.find(pruning_key);
  if (it == pruning_strategies_.end() || !it->second) return false;
  return (*it->second)(event, ctx_before, state_after, internal_costs);
}

template <typename DerivedStaticCtx, typename State>
bool StaticContextBase<DerivedStaticCtx, State>::resolve_event_pruning(
    const EventType& event, const ExecCtx& ctx_before,
    const State& state_after, const std::vector<double>& internal_costs) const {
  auto local_map = event.pruning_overrides();
  for (const auto& [key, centered_rule] : pruning_strategies_) {
    auto lit = local_map.find(key);
    if (lit == local_map.end() || !lit->second) {
      if (centered_rule && (*centered_rule)(event, ctx_before, state_after, internal_costs)) return true;
    } else if (lit->second->mode == PruningMergeMode::replace) {
      if ((*lit->second)(event, ctx_before, state_after, internal_costs)) return true;
      local_map.erase(lit);
    } else {
      if ((centered_rule && (*centered_rule)(event, ctx_before, state_after, internal_costs)) ||
          (*lit->second)(event, ctx_before, state_after, internal_costs)) {
        return true;
      }
      local_map.erase(lit);
    }
  }
  for (const auto& [_, local_rule] : local_map) {
    if (local_rule && (*local_rule)(event, ctx_before, state_after, internal_costs)) return true;
  }
  return false;
}

// Helpers preserving the concrete derived event type when attaching cost or proposal overrides.
template <typename DerivedEvent, typename StaticCtx, typename State>
std::shared_ptr<const DerivedEvent> with_cost_override(
    const DerivedEvent& event,
    const std::string& cost_key,
    std::shared_ptr<const CostStrategy<StaticCtx, State>> strategy) {
  auto base = event.define_cost(cost_key, std::move(strategy));
  return std::static_pointer_cast<const DerivedEvent>(base);
}

template <typename DerivedEvent, typename StaticCtx, typename State>
std::shared_ptr<const DerivedEvent> with_cost_override(
    const DerivedEvent& event,
    const std::string& cost_key,
    typename FunctionalCostStrategy<StaticCtx, State>::EvalFn fn,
    std::string description = "instance_override",
    std::set<std::string> non_monotone_tags = {}) {
  auto base = event.define_cost(cost_key, std::move(fn), std::move(description), std::move(non_monotone_tags));
  return std::static_pointer_cast<const DerivedEvent>(base);
}

template <typename DerivedEvent, typename StaticCtx, typename State>
std::shared_ptr<const DerivedEvent> with_proposal_override(
    const DerivedEvent& event,
    const std::string& proposal_key,
    std::shared_ptr<const ProposalStrategy<StaticCtx, State>> strategy) {
  auto base = event.define_proposal(proposal_key, std::move(strategy));
  return std::static_pointer_cast<const DerivedEvent>(base);
}

template <typename DerivedEvent, typename StaticCtx, typename State>
std::shared_ptr<const DerivedEvent> with_proposal_override(
    const DerivedEvent& event,
    const std::string& proposal_key,
    typename FunctionalProposalStrategy<StaticCtx, State>::ProposeFn fn,
    ProposalMergeMode mode = ProposalMergeMode::augment,
    std::string description = "event_proposal_override") {
  auto base = event.define_proposal(proposal_key, std::move(fn), mode, std::move(description));
  return std::static_pointer_cast<const DerivedEvent>(base);
}

template <typename DerivedEvent, typename StaticCtx, typename State>
std::shared_ptr<const DerivedEvent> with_pruning_override(
    const DerivedEvent& event,
    const std::string& pruning_key,
    typename EventPruneRule<StaticCtx, State>::Fn fn,
    PruningMergeMode mode = PruningMergeMode::augment,
    std::string description = "event_pruning_override") {
  auto base = event.define_pruning(pruning_key, std::move(fn), mode, std::move(description));
  return std::static_pointer_cast<const DerivedEvent>(base);
}

template <typename DerivedEvent, typename StaticCtx, typename State>
std::shared_ptr<const DerivedEvent> with_event_metadata(
    const DerivedEvent& event,
    TagMap info_map) {
  auto base = event.with_metadata(std::move(info_map));
  return std::static_pointer_cast<const DerivedEvent>(base);
}

}  // namespace optimization::event_scheduling
