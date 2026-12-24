// Decentralized CostStrategy protocol and CostDimension objectives with DP dominance hooks.
//
// Every CostDimension defines:
//   1. An ObjectiveSpec (key, name, unit, sense: minimize | maximize).
//   2. A centered default CostStrategy registered into StaticContext::cost_strategies[key].
//   3. Exact evaluation resolution: local event override (via Event::define_cost) > context default > dimension default.
//   4. Soundness hooks for exact Pareto dynamic programming:
//      - `non_monotone_tags`: tags on which a cost strategy can invert monotonicity (e.g. recovery or setup bonuses),
//        forcing exact DP to require projected equality on those tags rather than dominance pruning.
//      - `project_tag_for_equality(tag, state)`: maps a tag to its minimal sufficient equivalence class.
//      - `state_dominance_le(a, b, static_ctx)` and `state_strictly_better(a, b, static_ctx)`: future-cost ordering on state.

#pragma once

#include <optimization/event_scheduling/context.hpp>
#include <optimization/event_scheduling/tags.hpp>
#include <optimization/problem/objective.hpp>

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

template <typename StaticCtx, typename State>
class CostStrategy {
 public:
  using EventType = Event<StaticCtx, State>;
  using ExecCtx = ExecutionContext<StaticCtx, State>;

  explicit CostStrategy(std::string description = "", std::set<std::string> non_monotone_tags = {})
      : description_(std::move(description)), non_monotone_tags_(std::move(non_monotone_tags)) {}

  virtual ~CostStrategy() = default;

  const std::string& description() const noexcept { return description_; }
  const std::set<std::string>& non_monotone_tags() const noexcept { return non_monotone_tags_; }

  virtual double operator()(const EventType& event, const ExecCtx& ctx_before, const State& state_after) const = 0;

 private:
  std::string description_;
  std::set<std::string> non_monotone_tags_;
};

template <typename StaticCtx, typename State>
class FunctionalCostStrategy final : public CostStrategy<StaticCtx, State> {
 public:
  using EventType = Event<StaticCtx, State>;
  using ExecCtx = ExecutionContext<StaticCtx, State>;
  using EvalFn = std::function<double(const EventType&, const ExecCtx&, const State&)>;

  FunctionalCostStrategy(EvalFn fn, std::string description = "custom_fn",
                         std::set<std::string> non_monotone_tags = {})
      : CostStrategy<StaticCtx, State>(std::move(description), std::move(non_monotone_tags)),
        fn_(std::move(fn)) {}

  explicit FunctionalCostStrategy(double constant_value, std::string description = "constant",
                                  std::set<std::string> non_monotone_tags = {})
      : CostStrategy<StaticCtx, State>(std::move(description), std::move(non_monotone_tags)),
        fn_([constant_value](const EventType&, const ExecCtx&, const State&) { return constant_value; }) {}

  double operator()(const EventType& event, const ExecCtx& ctx_before, const State& state_after) const override {
    return fn_(event, ctx_before, state_after);
  }

 private:
  EvalFn fn_;
};

template <typename StaticCtx, typename State>
std::shared_ptr<const CostStrategy<StaticCtx, State>> make_cost_strategy(
    typename FunctionalCostStrategy<StaticCtx, State>::EvalFn fn,
    std::string description = "custom_fn",
    std::set<std::string> non_monotone_tags = {}) {
  return std::make_shared<FunctionalCostStrategy<StaticCtx, State>>(
      std::move(fn), std::move(description), std::move(non_monotone_tags));
}

template <typename StaticCtx, typename State>
std::shared_ptr<const CostStrategy<StaticCtx, State>> make_constant_cost(
    double value, std::string description = "constant", std::set<std::string> non_monotone_tags = {}) {
  return std::make_shared<FunctionalCostStrategy<StaticCtx, State>>(
      value, std::move(description), std::move(non_monotone_tags));
}

template <typename StaticCtx, typename State>
class CostDimension {
 public:
  using EventType = Event<StaticCtx, State>;
  using ExecCtx = ExecutionContext<StaticCtx, State>;
  using StrategyPtr = std::shared_ptr<const CostStrategy<StaticCtx, State>>;

  CostDimension(std::string key, std::string name, std::string unit = "",
                optimization::problem::ObjectiveSense sense = optimization::problem::ObjectiveSense::minimize,
                StrategyPtr default_strategy = nullptr)
      : spec_{std::move(key), std::move(name), std::move(unit), sense},
        default_strategy_(std::move(default_strategy)) {}

  virtual ~CostDimension() = default;

  const optimization::problem::ObjectiveSpec& spec() const noexcept { return spec_; }
  const std::string& key() const noexcept { return spec_.key; }
  const std::string& name() const noexcept { return spec_.name; }
  const std::string& unit() const noexcept { return spec_.unit; }
  optimization::problem::ObjectiveSense sense() const noexcept { return spec_.sense; }

  StrategyPtr default_strategy() const {
    if (!default_strategy_) {
      default_strategy_ = build_default_strategy();
    }
    return default_strategy_;
  }

  void bind_to_context(StaticCtx& static_ctx) const {
    static_ctx.register_cost_strategy(spec_.key, default_strategy(), /*overwrite=*/false);
  }

  double evaluate(const EventType& event, const ExecCtx& ctx_before, const State& state_after) const {
    if (auto local = event.get_cost_strategy(spec_.key)) {
      return (*local)(event, ctx_before, state_after);
    }
    if (auto ctx_strat = ctx_before.env().find_cost_strategy(spec_.key)) {
      return (*ctx_strat)(event, ctx_before, state_after);
    }
    return (*default_strategy())(event, ctx_before, state_after);
  }

  virtual double initial_value(const StaticCtx& /*static_ctx*/, const State& /*init_state*/) const {
    return 0.0;
  }

  // Minimal sufficient projection of a non-monotone tag for exact DP equality testing.
  virtual TagValue project_tag_for_equality(const std::string& tag_name, const State& state) const {
    return state.get_tag(tag_name);
  }

  // Future-continuation dominance predicate: true if state_a is no worse than state_b along this dimension.
  virtual bool state_dominance_le(const State& /*state_a*/, const State& /*state_b*/,
                                  const StaticCtx& /*static_ctx*/) const {
    return true;
  }

  // Strict future-continuation improvement predicate along this dimension.
  virtual bool state_strictly_better(const State& /*state_a*/, const State& /*state_b*/,
                                     const StaticCtx& /*static_ctx*/) const {
    return false;
  }

 protected:
  virtual StrategyPtr build_default_strategy() const = 0;

 private:
  optimization::problem::ObjectiveSpec spec_;
  mutable StrategyPtr default_strategy_;
};

}  // namespace optimization::event_scheduling
