// Dual Centering + Event-Distributed Proposal Control for Discrete-Event Scheduling.
//
// Mirroring `CostStrategy` + `Event::define_cost`:
//   - Centered default proposal generators live in `StaticContextBase::proposal_strategies[proposal_key]`.
//   - Any specific `Event` instance can attach a local `ProposalStrategy` via `.define_proposal(key, strategy)`
//     in either `replace` mode (full local control, optionally wrapping `ctx.env().propose_default(...)`)
//     or `augment` mode (appending event-local candidate transitions into the search queue alongside centered defaults).
//   - An `OpenProposalInjector` allows external / dynamic proposers to inject newly discovered candidate
//     `TransitionBundle`s into the search queue on the fly (variable-size, dynamically growing search spaces).

#pragma once

#include <optimization/event_scheduling/context.hpp>

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

template <typename StaticCtx, typename State>
struct TransitionBundle;

enum class ProposalMergeMode {
  replace,  // Event-local proposer replaces centered default (may call propose_default internally)
  augment,  // Event-local proposer appends additional candidates after centered default
};

template <typename StaticCtx, typename State>
class ProposalStrategy {
 public:
  using EventType = Event<StaticCtx, State>;
  using ExecCtx = ExecutionContext<StaticCtx, State>;
  using Bundle = TransitionBundle<StaticCtx, State>;

  explicit ProposalStrategy(std::string description = "",
                            ProposalMergeMode mode = ProposalMergeMode::augment)
      : description_(std::move(description)), mode_(mode) {}

  virtual ~ProposalStrategy() = default;

  const std::string& description() const noexcept { return description_; }
  ProposalMergeMode merge_mode() const noexcept { return mode_; }

  virtual std::vector<Bundle> operator()(const EventType& anchor_event, const ExecCtx& ctx) const = 0;

 private:
  std::string description_;
  ProposalMergeMode mode_;
};

template <typename StaticCtx, typename State>
class FunctionalProposalStrategy final : public ProposalStrategy<StaticCtx, State> {
 public:
  using EventType = Event<StaticCtx, State>;
  using ExecCtx = ExecutionContext<StaticCtx, State>;
  using Bundle = TransitionBundle<StaticCtx, State>;
  using ProposeFn = std::function<std::vector<Bundle>(const EventType&, const ExecCtx&)>;

  FunctionalProposalStrategy(ProposeFn fn,
                             std::string description = "custom_proposal",
                             ProposalMergeMode mode = ProposalMergeMode::augment)
      : ProposalStrategy<StaticCtx, State>(std::move(description), mode), fn_(std::move(fn)) {}

  std::vector<Bundle> operator()(const EventType& anchor_event, const ExecCtx& ctx) const override {
    return fn_(anchor_event, ctx);
  }

 private:
  ProposeFn fn_;
};

template <typename StaticCtx, typename State>
std::shared_ptr<const ProposalStrategy<StaticCtx, State>> make_proposal_strategy(
    typename FunctionalProposalStrategy<StaticCtx, State>::ProposeFn fn,
    std::string description = "custom_proposal",
    ProposalMergeMode mode = ProposalMergeMode::augment) {
  return std::make_shared<FunctionalProposalStrategy<StaticCtx, State>>(
      std::move(fn), std::move(description), mode);
}

// State-level open proposal injector: dynamically adds newly discovered TransitionBundles to the queue at `ctx`.
template <typename StaticCtx, typename State>
using OpenProposalInjector = std::function<std::vector<TransitionBundle<StaticCtx, State>>(
    const ExecutionContext<StaticCtx, State>&)>;

}  // namespace optimization::event_scheduling
