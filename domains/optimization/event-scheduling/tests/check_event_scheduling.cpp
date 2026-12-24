// Checks of optimization::event_scheduling on a domain-agnostic maintenance/task scheduling problem
// (zero travel-route concepts):
//   1. Context separation, decentralized `.define_cost` overrides, and non-monotone tag protection.
//   2. Exact equivalence `ExactParetoDPSolver === ExhaustiveTreeSolver`.
//   3. Dual event-distributed `.define_proposal` override (augmenting the search queue locally from an event)
//      preserving exact DP === ExhaustiveTree while strictly expanding the Pareto frontier.
//   4. Open-system `OpenEvolutionaryScheduler` (NSGA-II on heuresis) recovering the exact Pareto front.

#include <optimization/event_scheduling/event_scheduling.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace optimization::event_scheduling;
using optimization::problem::ObjectiveSense;

namespace {

struct ShiftStaticContext : public StaticContextBase<ShiftStaticContext, ScheduleState> {
  double shift_length = 8.0;
  double shift_start = 8.0;
  double shift_end = 16.0;
  std::map<std::string, std::set<int>> blackout_periods;
};

using ShiftEvent = Event<ShiftStaticContext, ScheduleState>;
using ShiftExecCtx = ExecutionContext<ShiftStaticContext, ScheduleState>;
using ShiftCostDim = CostDimension<ShiftStaticContext, ScheduleState>;
using ShiftBundle = TransitionBundle<ShiftStaticContext, ScheduleState>;

class NextShiftEvent final : public ShiftEvent {
 public:
  explicit NextShiftEvent(std::string reason = "Advance to next shift") : reason_(std::move(reason)) {}

  std::string kind() const override { return "next_shift"; }

  std::optional<ScheduleState> apply(const ShiftExecCtx& ctx) const override {
    ScheduleState nxt = ctx.state;
    nxt.period += 1;
    nxt.clock = ctx.env().shift_start;
    return nxt;
  }

  std::string describe(const ShiftExecCtx& ctx_before, const ScheduleState& state_after) const override {
    return "P" + std::to_string(ctx_before.state.period) + "->P" + std::to_string(state_after.period) + " " + reason_;
  }

  std::shared_ptr<ShiftEvent> clone_event() const override {
    return std::make_shared<NextShiftEvent>(*this);
  }

 private:
  std::string reason_;
};

class TaskEvent final : public ShiftEvent {
 public:
  TaskEvent(std::string id, double duration, double earliest, double latest, double base_energy,
            bool high_heat = false, bool allow_overtime = false)
      : id_(std::move(id)),
        duration_(duration),
        earliest_(earliest),
        latest_(latest),
        base_energy_(base_energy),
        high_heat_(high_heat),
        allow_overtime_(allow_overtime) {}

  const std::string& id() const noexcept { return id_; }
  double duration() const noexcept { return duration_; }
  double earliest() const noexcept { return earliest_; }
  double latest() const noexcept { return latest_; }
  double base_energy() const noexcept { return base_energy_; }
  bool high_heat() const noexcept { return high_heat_; }

  std::string kind() const override { return high_heat_ ? "high_heat_task" : "task"; }

  std::optional<ScheduleState> apply(const ShiftExecCtx& ctx) const override {
    const auto& s = ctx.state;
    if (s.completed_events.contains(id_)) return std::nullopt;
    if (s.clock > latest_ + 1e-9) return std::nullopt;
    if (auto it = ctx.env().blackout_periods.find(id_);
        it != ctx.env().blackout_periods.end() && it->second.contains(s.period)) {
      return std::nullopt;
    }
    const double start_c = std::max(s.clock, earliest_);
    const double end_c = start_c + duration_;
    const double limit = allow_overtime_ ? (ctx.env().shift_end + 3.0) : ctx.env().shift_end;
    if (end_c > limit + 1e-9) return std::nullopt;

    ScheduleState nxt = s;
    nxt.clock = std::nearbyint(end_c * 1e4) / 1e4;
    nxt.completed_events.insert(id_);
    if (high_heat_) {
      nxt.tags["last_hot_period"] = static_cast<std::int64_t>(s.period);
    }
    return nxt;
  }

  std::string describe(const ShiftExecCtx& ctx_before, const ScheduleState& state_after) const override {
    return "P" + std::to_string(ctx_before.state.period) + " Task[" + id_ + "] -> " + std::to_string(state_after.clock);
  }

  std::shared_ptr<ShiftEvent> clone_event() const override {
    return std::make_shared<TaskEvent>(*this);
  }

 private:
  std::string id_;
  double duration_;
  double earliest_;
  double latest_;
  double base_energy_;
  bool high_heat_;
  bool allow_overtime_;
};

class MakespanCost final : public ShiftCostDim {
 public:
  MakespanCost() : ShiftCostDim("makespan", "Makespan", "shifts", ObjectiveSense::minimize) {}

 protected:
  StrategyPtr build_default_strategy() const override {
    return make_cost_strategy<ShiftStaticContext, ScheduleState>(
        [](const ShiftEvent&, const ShiftExecCtx& ctx, const ScheduleState& nxt) {
          const double len = ctx.env().shift_length;
          const double t0 = ctx.state.period + (ctx.state.clock - ctx.env().shift_start) / len;
          const double t1 = nxt.period + (nxt.clock - ctx.env().shift_start) / len;
          return std::max(0.0, t1 - t0);
        },
        "default_makespan");
  }
};

class EnergyThermalCost final : public ShiftCostDim {
 public:
  explicit EnergyThermalCost(double thermal_penalty = 5.0)
      : ShiftCostDim("energy", "Energy & Thermal Load", "kWh", ObjectiveSense::minimize),
        thermal_penalty_(thermal_penalty) {}

  static int hot_flag(const ScheduleState& s) {
    const auto v = tag_as_int(s.get_tag("last_hot_period"));
    return (v.has_value() && (s.period - static_cast<int>(*v)) <= 1) ? 1 : 0;
  }

  TagValue project_tag_for_equality(const std::string& tag_name, const ScheduleState& state) const override {
    if (tag_name == "last_hot_period") return static_cast<std::int64_t>(hot_flag(state));
    return state.get_tag(tag_name);
  }

  bool state_dominance_le(const ScheduleState& a, const ScheduleState& b, const ShiftStaticContext&) const override {
    return hot_flag(a) <= hot_flag(b);
  }

  bool state_strictly_better(const ScheduleState& a, const ScheduleState& b, const ShiftStaticContext&) const override {
    return hot_flag(a) < hot_flag(b);
  }

 protected:
  StrategyPtr build_default_strategy() const override {
    const double pen = thermal_penalty_;
    return make_cost_strategy<ShiftStaticContext, ScheduleState>(
        [pen](const ShiftEvent& ev, const ShiftExecCtx& ctx, const ScheduleState&) {
          const auto* task = dynamic_cast<const TaskEvent*>(&ev);
          if (!task) return 0.5;
          double val = task->base_energy();
          if (task->high_heat() && hot_flag(ctx.state) == 1) val += pen;
          return val;
        },
        "default_energy_thermal");
  }

 private:
  double thermal_penalty_;
};

class QualityObjective final : public ShiftCostDim {
 public:
  QualityObjective() : ShiftCostDim("quality", "Throughput Quality", "pt", ObjectiveSense::maximize) {}

 protected:
  StrategyPtr build_default_strategy() const override {
    return make_cost_strategy<ShiftStaticContext, ScheduleState>(
        [](const ShiftEvent& ev, const ShiftExecCtx& ctx, const ScheduleState&) {
          const auto* task = dynamic_cast<const TaskEvent*>(&ev);
          if (!task) return 0.0;
          return std::max(1.0, 5.0 - 0.3 * static_cast<double>(ctx.state.period));
        },
        "default_quality");
  }
};

class ShiftSchedulingProblem final : public EventSchedulingProblem<ShiftStaticContext, ScheduleState, std::set<std::string>> {
 public:
  ShiftSchedulingProblem(std::string name, std::vector<std::shared_ptr<const TaskEvent>> tasks)
      : EventSchedulingProblem(std::move(name)), tasks_(std::move(tasks)) {
    for (const auto& t : tasks_) {
      task_ids_.push_back(t->id());
      task_map_.emplace(t->id(), t);
    }
  }

  std::vector<EventPtr> iter_known_events() const override {
    std::vector<EventPtr> out;
    out.reserve(tasks_.size());
    for (const auto& t : tasks_) out.push_back(t);
    return out;
  }

  std::vector<std::string> target_keys() const override { return task_ids_; }

  ShiftStaticContext& bind_context(ShiftStaticContext& static_ctx) const override {
    EventSchedulingProblem::bind_context(static_ctx);
    auto default_sched = make_proposal_strategy<ShiftStaticContext, ScheduleState>(
        [this](const ShiftEvent& anchor, const ShiftExecCtx& ctx) -> std::vector<ShiftBundle> {
          const auto* raw = dynamic_cast<const TaskEvent*>(&anchor);
          if (!raw) return {};
          const auto& t = task_map_.at(raw->id());
          std::vector<ShiftBundle> out;
          if (t->apply(ctx).has_value()) {
            out.push_back(ShiftBundle{"do_" + t->id(), {t}, t->id()});
          }
          auto wait1 = std::make_shared<const NextShiftEvent>("Wait 1 shift");
          if (auto s1 = wait1->apply(ctx); s1.has_value()) {
            ShiftExecCtx ctx1 = ctx.advance(*s1, wait1);
            if (t->apply(ctx1).has_value()) {
              out.push_back(ShiftBundle{"next_shift_" + t->id(), {wait1, t}, t->id()});
            } else {
              auto wait2 = std::make_shared<const NextShiftEvent>("Skip blackout shift");
              if (auto s2 = wait2->apply(ctx1); s2.has_value()) {
                ShiftExecCtx ctx2 = ctx1.advance(*s2, wait2);
                if (t->apply(ctx2).has_value()) {
                  out.push_back(ShiftBundle{"skip_blackout_" + t->id(), {wait1, wait2, t}, t->id()});
                }
              }
            }
          }
          return out;
        },
        "default_shift_proposal",
        ProposalMergeMode::replace);
    static_ctx.register_proposal_strategy("task_schedule", std::move(default_sched), /*overwrite=*/false);
    return static_ctx;
  }

  ScheduleState initial_state(const ShiftStaticContext& static_ctx) const override {
    ScheduleState s;
    s.period = 0;
    s.clock = static_ctx.shift_start;
    return s;
  }

  bool is_terminal(const ExecCtx& ctx) const override {
    return ctx.state.completed_events.size() == tasks_.size();
  }

  std::set<std::string> bucket_key(const ScheduleState& state) const override {
    return state.completed_events;
  }

  std::vector<Bundle> expand_transitions(const ExecCtx& ctx) const override {
    if (is_terminal(ctx)) return {};
    std::vector<Bundle> bundles;
    for (const auto& t : tasks_) {
      if (ctx.state.completed_events.contains(t->id())) continue;
      auto props = ctx.env().resolve_proposals("task_schedule", *t, ctx);
      for (auto& b : props) {
        if (b.target_key.empty()) b.target_key = t->id();
        bundles.push_back(std::move(b));
      }
    }
    return bundles;
  }

 private:
  std::vector<std::shared_ptr<const TaskEvent>> tasks_;
  std::vector<std::string> task_ids_;
  std::map<std::string, std::shared_ptr<const TaskEvent>> task_map_;
};

}  // namespace

int main() {
  calx::verification::Suite s;

  auto anneal_a = std::make_shared<const TaskEvent>("anneal_a", 3.5, 8.0, 12.5, 6.0, /*high_heat=*/true);
  auto anneal_b = std::make_shared<const TaskEvent>("anneal_b", 3.5, 8.0, 12.5, 6.5, /*high_heat=*/true);
  auto inspect = std::make_shared<const TaskEvent>("inspect", 3.0, 8.0, 14.0, 2.0, /*high_heat=*/false);

  TaskEvent preheat_base("preheat_recovery", 2.5, 8.0, 13.5, 4.0, /*high_heat=*/false);
  auto preheat = with_cost_override<TaskEvent, ShiftStaticContext, ScheduleState>(
      preheat_base,
      "energy",
      [](const ShiftEvent& ev, const ShiftExecCtx& ctx, const ScheduleState& nxt) {
        const double base = ctx.env().eval_default_cost("energy", ev, ctx, nxt);
        return EnergyThermalCost::hot_flag(ctx.state) == 1 ? std::max(0.5, base - 3.0) : base;
      },
      "waste_heat_recovery_bonus",
      {"last_hot_period"});

  ShiftStaticContext env;
  env.blackout_periods["anneal_b"] = {0};

  ShiftSchedulingProblem prob("Generic 4-Task Shift Scheduling", {anneal_a, anneal_b, inspect, preheat});
  prob.add_cost(std::make_shared<MakespanCost>())
      .add_cost(std::make_shared<EnergyThermalCost>(5.0))
      .add_cost(std::make_shared<QualityObjective>());

  prob.bind_context(env);
  const auto nm_tags = prob.collect_non_monotone_tags(env);
  s.require("non-monotone tag automatically discovered from per-event override",
            nm_tags.size() == 1 && nm_tags.contains("last_hot_period"));

  ExactParetoDPSolver dp_solver;
  ExhaustiveTreeSolver tree_solver;
  const auto dp_res = dp_solver.solve(prob, env);
  const auto tree_res = tree_solver.solve(prob, env);

  const auto dp_vecs = dp_res.unique_internal_cost_vectors();
  const auto tree_vecs = tree_res.unique_internal_cost_vectors();

  s.require("DP finds a non-empty valid Pareto antichain",
            !dp_res.front.empty() && dp_res.front.is_valid_antichain());
  s.require("ExactParetoDPSolver === ExhaustiveTreeSolver (zero false pruning with non-monotone override)",
            dp_vecs == tree_vecs,
            "DP=" + std::to_string(dp_vecs.size()) + " vs Tree=" + std::to_string(tree_vecs.size()) +
                " over " + std::to_string(tree_res.terminal_count) + " leaves");
  s.require("DP prunes strictly more states than exhaustive enumeration",
            dp_res.states_expanded < tree_res.states_expanded && dp_res.labels_pruned > 0);

  const auto extremes = dp_res.front.extreme_indices();
  const double min_energy = dp_res.front.solutions[extremes[1]].public_costs[1];
  s.require("per-event decentralized cost override reduces minimum energy below default sum",
            min_energy < 18.0, "min_energy=" + std::to_string(min_energy));

  // Dual Event-Distributed Proposal Control test:
  // `inspect` attaches a local `.define_proposal("task_schedule", ..., augment)` that injects a high-power
  // express overtime inspection (1.0h duration, +3.5 kWh) directly into the search queue!
  TaskEvent inspect_express_ev("inspect", 1.0, 8.0, 17.5, 5.5, /*high_heat=*/false, /*allow_overtime=*/true);
  auto inspect_express_ptr = std::make_shared<const TaskEvent>(inspect_express_ev);
  auto inspect_with_prop = with_proposal_override<TaskEvent, ShiftStaticContext, ScheduleState>(
      *inspect,
      "task_schedule",
      [inspect_express_ptr](const ShiftEvent&, const ShiftExecCtx& ctx) -> std::vector<ShiftBundle> {
        if (inspect_express_ptr->apply(ctx).has_value()) {
          return {ShiftBundle{"express_overtime_inspect", {inspect_express_ptr}, "inspect"}};
        }
        return {};
      },
      ProposalMergeMode::augment,
      "express_overtime_proposal");

  ShiftStaticContext env2;
  env2.blackout_periods["anneal_b"] = {0};
  ShiftSchedulingProblem prob2("4-Task Shift + Event-Distributed Proposal",
                               {anneal_a, anneal_b, inspect_with_prop, preheat});
  prob2.add_cost(std::make_shared<MakespanCost>())
      .add_cost(std::make_shared<EnergyThermalCost>(5.0))
      .add_cost(std::make_shared<QualityObjective>());

  const auto dp2 = dp_solver.solve(prob2, env2);
  const auto bf2 = tree_solver.solve(prob2, env2);
  s.require("event-distributed `.define_proposal` expands search space while preserving DP === ExhaustiveTree",
            bf2.terminal_count > tree_res.terminal_count &&
                dp2.unique_internal_cost_vectors() == bf2.unique_internal_cost_vectors(),
            "leaves=" + std::to_string(bf2.terminal_count) + ", pareto=" + std::to_string(dp2.front.size()));

  const double base_min_makespan = dp_res.front.solutions[dp_res.front.extreme_indices()[0]].public_costs[0];
  const double prop_min_makespan = dp2.front.solutions[dp2.front.extreme_indices()[0]].public_costs[0];
  s.require("event-distributed express proposal strictly improves best achievable makespan",
            prop_min_makespan < base_min_makespan - 1e-6,
            "base=" + std::to_string(base_min_makespan) + " -> with_proposal=" + std::to_string(prop_min_makespan));

  // Open-System Evolutionary Solver test on the augmented problem.
  EvolutionaryOptions<ShiftStaticContext> ga_opts;
  ga_opts.population_size = 36;
  ga_opts.generations = 25;
  ga_opts.seed = 7;
  const auto ga_res = OpenEvolutionaryScheduler().solve(prob2, env2, ga_opts);
  s.require("OpenEvolutionaryScheduler recovers the exact Pareto front on the 4-task problem",
            ga_res.report.front.is_valid_antichain() &&
                ga_res.report.unique_internal_cost_vectors() == dp2.unique_internal_cost_vectors(),
            "GA=" + std::to_string(ga_res.report.front.size()) + " vs DP=" + std::to_string(dp2.front.size()));

  // Independent PruningStrategy + Centered/Event-Distributed Double-Control Pruning + Metadata test:
  // Centered gate forbids any task finishing after 15.0h; `anneal_a` overrides via metadata `max_finish=16.5`
  // with `PruningMergeMode::replace`, while `inspect` augments with its own tight local cutoff `<= 14.5h`.
  {
    auto anneal_a_meta = with_event_metadata<TaskEvent, ShiftStaticContext, ScheduleState>(
        *anneal_a, {{"max_finish", 16.5}});
    auto anneal_a_pruned = with_pruning_override<TaskEvent, ShiftStaticContext, ScheduleState>(
        *anneal_a_meta,
        "shift_curfew_gate",
        [](const ShiftEvent& ev, const ShiftExecCtx&, const ScheduleState& nxt, const std::vector<double>&) {
          const auto cap = tag_as_double(ev.info("max_finish"));
          return nxt.clock > (cap.has_value() ? *cap : 15.0) + 1e-9;
        },
        PruningMergeMode::replace,
        "metadata_curfew_replace");
    auto inspect_tight = with_pruning_override<TaskEvent, ShiftStaticContext, ScheduleState>(
        *inspect,
        "shift_curfew_gate",
        [](const ShiftEvent&, const ShiftExecCtx&, const ScheduleState& nxt, const std::vector<double>&) {
          return nxt.clock > 14.5 + 1e-9;
        },
        PruningMergeMode::augment,
        "tight_inspect_cutoff");

    ShiftStaticContext env_p;
    env_p.blackout_periods["anneal_b"] = {0};
    env_p.register_pruning_strategy(
        "shift_curfew_gate",
        make_event_prune_rule<ShiftStaticContext, ScheduleState>(
            [](const ShiftEvent& ev, const ShiftExecCtx&, const ScheduleState& nxt, const std::vector<double>&) {
              return ev.kind() == "task" && nxt.clock > 15.0 + 1e-9;
            },
            "centered_15h_curfew"));

    ShiftSchedulingProblem prob_p("4-Task Shift + Dual PruningStrategy",
                                  {anneal_a_pruned, anneal_b, inspect_tight, preheat});
    prob_p.add_cost(std::make_shared<MakespanCost>())
        .add_cost(std::make_shared<EnergyThermalCost>(5.0))
        .add_cost(std::make_shared<QualityObjective>())
        .add_pruning(std::make_shared<AdmissibleLowerBoundPruning<ShiftStaticContext, ScheduleState>>(
            "energy", 22.0,
            [](const EventSchedulingProblem<ShiftStaticContext, ScheduleState>&, const ShiftExecCtx& ctx) {
              const std::size_t rem = 4 - ctx.state.completed_events.size();
              return 0.5 * static_cast<double>(rem);  // Admissible lower bound (0.5 kWh per remaining task)
            },
            "admissible_energy_lb"));

    const auto dp_p = dp_solver.solve(prob_p, env_p);
    const auto bf_p = tree_solver.solve(prob_p, env_p);
    bool all_obey_prune = !dp_p.front.empty();
    for (const auto& sol : dp_p.front.solutions) {
      if (sol.public_costs[1] > 22.0 + 1e-6) all_obey_prune = false;
    }
    s.require("Dual centered+event PruningStrategy + AdmissibleLowerBoundPruning keeps DP === ExhaustiveTree",
              all_obey_prune && dp_p.unique_internal_cost_vectors() == bf_p.unique_internal_cost_vectors() &&
                  bf_p.terminal_count < tree_res.terminal_count,
              "leaves=" + std::to_string(bf_p.terminal_count) + " (< " + std::to_string(tree_res.terminal_count) +
                  "), pareto=" + std::to_string(dp_p.front.size()));

    auto beam_pruner = std::make_shared<BeamWidthBucketPruning<ShiftStaticContext, ScheduleState>>(2);
    const auto beam_res = dp_solver.solve(prob_p, env_p, beam_pruner);
    s.require("BeamWidthBucketPruning runs cleanly as pluggable DP bucket_pruner",
              !beam_res.front.empty() && beam_res.front.is_valid_antichain(),
              "beam_pareto=" + std::to_string(beam_res.front.size()));

    // Verify structured EventSchedule carries expected (start_time, end_time) on every scheduled event.
    const auto& sched0 = dp_p.front.solutions.front().decision.schedule;
    bool sched_ok = !sched0.empty() && sched0.size() == dp_p.front.solutions.front().decision.ctx.trajectory.size();
    for (const auto& entry : sched0.entries) {
      if (entry.end_time.period < entry.start_time.period ||
          (entry.end_time.period == entry.start_time.period && entry.end_time.clock + 1e-9 < entry.start_time.clock)) {
        sched_ok = false;
      }
      if (entry.incremental_costs.size() != 3 || entry.description.empty()) sched_ok = false;
    }
    s.require("ScheduleSolution::schedule materializes structured EventSchedule with monotonic (start_time, end_time)",
              sched_ok, "entries=" + std::to_string(sched0.size()));
  }

  return s.done();
}
