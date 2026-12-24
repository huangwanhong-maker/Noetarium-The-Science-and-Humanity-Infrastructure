// Exact Pareto Dynamic Programming Solver and Exhaustive Trajectory Tree Verification Oracle.
//
// Theorem (Soundness of Tag-Protected Exact Pareto DP):
//   Suppose for every CostDimension d, its `state_dominance_le` reflects monotone future continuation costs
//   except possibly on tags listed in `non_monotone_tags`, and `project_tag_for_equality` refines every
//   non-monotone tag onto its sufficient equivalence class. Then pruning label B whenever another label A
//   in the same DP bucket satisfies:
//     (1) base comparability (same period, compatible invariants, clock(A) <= clock(B)),
//     (2) projected equality on every tag in `non_monotone_tags` across every CostDimension,
//     (3) d.state_dominance_le(A, B) for every CostDimension d,
//     (4) internal_costs(A) <= internal_costs(B) componentwise, and
//     (5) at least one strict advantage in clock, state (when monotone), or internal_costs,
//   never discards any prefix of a globally Pareto-optimal trajectory.
//
// `ExhaustiveTreeSolver` enumerates the entire feasible trajectory tree without DP pruning so any concrete
// scheduling model can formally certify `ExactParetoDPSolver === ExhaustiveTreeSolver` on small instances.

#pragma once

#include <optimization/event_scheduling/problem.hpp>
#include <optimization/event_scheduling/pruning.hpp>
#include <optimization/problem/pareto.hpp>
#include <optimization/problem/problem.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

template <typename StaticCtx, typename State>
struct ScheduleSolution {
  ExecutionContext<StaticCtx, State> ctx;
  std::vector<std::string> logs;
  EventSchedule<StaticCtx, State> schedule;
};

template <typename StaticCtx, typename State>
struct SolveReport {
  optimization::problem::ParetoFront<ScheduleSolution<StaticCtx, State>> front;
  std::size_t states_expanded = 0;
  std::size_t labels_pruned = 0;
  std::size_t terminal_count = 0;
  double elapsed_seconds = 0.0;

  // Unique canonical internal cost vectors on the Pareto front (for exact set-equality checks against brute force).
  std::set<optimization::problem::CostVector> unique_internal_cost_vectors() const {
    std::set<optimization::problem::CostVector> s;
    for (const auto& sol : front.solutions) s.insert(sol.internal_costs);
    return s;
  }
};

class ExactParetoDPSolver {
 public:
  explicit ExactParetoDPSolver(double eps = 1e-9) : eps_(eps) {}

  template <typename StaticCtx, typename State, typename BucketKey>
  bool state_dominates(const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
                       const ScheduleLabel<StaticCtx, State>& a,
                       const ScheduleLabel<StaticCtx, State>& b,
                       const std::set<std::string>& non_monotone_tags) const {
    return ExactTagProtectedDominancePruning<StaticCtx, State, BucketKey>().dominates_in_bucket(
        problem, a, b, non_monotone_tags, eps_);
  }

  template <typename StaticCtx, typename State, typename BucketKey>
  SolveReport<StaticCtx, State> solve(
      const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
      std::vector<StaticCtx>& static_contexts,
      std::type_identity_t<std::shared_ptr<const PruningStrategy<StaticCtx, State, BucketKey>>> bucket_pruner = nullptr) const {
    const auto t0 = std::chrono::steady_clock::now();
    using Label = ScheduleLabel<StaticCtx, State>;
    auto pruner = bucket_pruner
                      ? bucket_pruner
                      : std::make_shared<const ExactTagProtectedDominancePruning<StaticCtx, State, BucketKey>>();

    std::vector<Label> terminals;
    std::size_t expanded = 0;
    std::size_t pruned = 0;

    for (StaticCtx& static_ctx : static_contexts) {
      problem.bind_context(static_ctx);
      const auto nm_tags = problem.collect_non_monotone_tags(static_ctx);
      const State init_s = problem.initial_state(static_ctx);
      ExecutionContext<StaticCtx, State> init_ctx{&static_ctx, init_s, {}};
      const auto init_c = problem.initial_internal_costs(static_ctx, init_s);

      std::map<BucketKey, std::vector<Label>> frontier;
      frontier[problem.bucket_key(init_s)].push_back(Label{std::move(init_ctx), init_c, {}});

      while (!frontier.empty()) {
        std::map<BucketKey, std::vector<Label>> next_map;
        for (auto& [_, labels] : frontier) {
          for (auto& lb : labels) {
            if (problem.is_terminal(lb.ctx)) {
              if (!problem.should_prune_terminal(lb.ctx, lb.internal_costs)) {
                terminals.push_back(std::move(lb));
              }
              continue;
            }
            ++expanded;
            const auto bundles = problem.expand_all_transitions(lb.ctx);
            for (const auto& bundle : bundles) {
              auto res = problem.execute_bundle(lb.ctx, bundle, lb.internal_costs);
              if (!res.has_value()) continue;
              auto bkey = problem.bucket_key(res->context.state);
              std::vector<std::string> combined_logs = lb.logs;
              combined_logs.insert(combined_logs.end(), res->logs.begin(), res->logs.end());
              next_map[std::move(bkey)].push_back(
                  Label{std::move(res->context), std::move(res->internal_costs), std::move(combined_logs)});
            }
          }
        }
        frontier.clear();
        for (auto& [k, v] : next_map) {
          const std::size_t before = v.size();
          auto kept = pruner->prune_bucket(problem, std::move(v), nm_tags, eps_);
          pruned += before - kept.size();
          if (!kept.empty()) frontier.emplace(k, std::move(kept));
        }
      }
    }

    SolveReport<StaticCtx, State> report = build_pareto_report(problem, std::move(terminals), eps_);
    report.states_expanded = expanded;
    report.labels_pruned = pruned;
    report.elapsed_seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return report;
  }

  template <typename StaticCtx, typename State, typename BucketKey>
  SolveReport<StaticCtx, State> solve(
      const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
      StaticCtx& single_context,
      std::type_identity_t<std::shared_ptr<const PruningStrategy<StaticCtx, State, BucketKey>>> bucket_pruner = nullptr) const {
    std::vector<StaticCtx> contexts;
    contexts.push_back(single_context);
    return solve(problem, contexts, bucket_pruner);
  }

  template <typename StaticCtx, typename State, typename BucketKey>
  static SolveReport<StaticCtx, State> build_pareto_report(
      const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
      std::vector<ScheduleLabel<StaticCtx, State>> terminals,
      double eps) {
    SolveReport<StaticCtx, State> report;
    report.terminal_count = terminals.size();
    report.front.objectives = problem.objectives().specs();

    std::vector<optimization::problem::CostVector> term_costs;
    term_costs.reserve(terminals.size());
    for (const auto& t : terminals) term_costs.push_back(t.internal_costs);

    const auto nd_indices = optimization::problem::non_dominated_indices(term_costs, eps);
    std::set<std::pair<optimization::problem::CostVector, std::string>> seen;

    for (std::size_t idx : nd_indices) {
      auto& cand = terminals[idx];
      const std::string extra_sig = problem.terminal_signature(cand.ctx, cand.internal_costs);
      const auto sig = std::make_pair(cand.internal_costs, extra_sig);
      if (!seen.insert(sig).second) continue;

      const auto pub = problem.objectives().to_public(cand.internal_costs);
      auto sched = problem.build_schedule(cand.ctx);
      report.front.solutions.push_back(
          optimization::problem::OptimizationSolution<ScheduleSolution<StaticCtx, State>>{
              ScheduleSolution<StaticCtx, State>{std::move(cand.ctx), std::move(cand.logs), std::move(sched)},
              cand.internal_costs,
              pub,
          });
    }

    std::sort(report.front.solutions.begin(), report.front.solutions.end(),
              [](const auto& a, const auto& b) { return a.internal_costs < b.internal_costs; });
    return report;
  }

 private:
  double eps_;
};

// Exhaustive unpruned trajectory tree solver used to formally verify DP exactness on small instances.
class ExhaustiveTreeSolver {
 public:
  explicit ExhaustiveTreeSolver(double eps = 1e-9) : eps_(eps) {}

  template <typename StaticCtx, typename State, typename BucketKey>
  SolveReport<StaticCtx, State> solve(const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
                                      std::vector<StaticCtx>& static_contexts) const {
    const auto t0 = std::chrono::steady_clock::now();
    using Label = ScheduleLabel<StaticCtx, State>;

    std::vector<Label> terminals;
    std::size_t expanded = 0;

    for (StaticCtx& static_ctx : static_contexts) {
      problem.bind_context(static_ctx);
      const State init_s = problem.initial_state(static_ctx);
      ExecutionContext<StaticCtx, State> init_ctx{&static_ctx, init_s, {}};
      const auto init_c = problem.initial_internal_costs(static_ctx, init_s);

      std::vector<Label> stack;
      stack.push_back(Label{std::move(init_ctx), init_c, {}});
      while (!stack.empty()) {
        Label cur = std::move(stack.back());
        stack.pop_back();
        if (problem.is_terminal(cur.ctx)) {
          if (!problem.should_prune_terminal(cur.ctx, cur.internal_costs)) {
            terminals.push_back(std::move(cur));
          }
          continue;
        }
        ++expanded;
        const auto bundles = problem.expand_all_transitions(cur.ctx);
        for (const auto& bundle : bundles) {
          auto res = problem.execute_bundle(cur.ctx, bundle, cur.internal_costs);
          if (!res.has_value()) continue;
          std::vector<std::string> combined_logs = cur.logs;
          combined_logs.insert(combined_logs.end(), res->logs.begin(), res->logs.end());
          stack.push_back(Label{std::move(res->context), std::move(res->internal_costs), std::move(combined_logs)});
        }
      }
    }

    SolveReport<StaticCtx, State> report =
        ExactParetoDPSolver::build_pareto_report(problem, std::move(terminals), eps_);
    report.states_expanded = expanded;
    report.labels_pruned = 0;
    report.elapsed_seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return report;
  }

  template <typename StaticCtx, typename State, typename BucketKey>
  SolveReport<StaticCtx, State> solve(const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
                                      StaticCtx& single_context) const {
    std::vector<StaticCtx> contexts;
    contexts.push_back(single_context);
    return solve(problem, contexts);
  }

 private:
  double eps_;
};

}  // namespace optimization::event_scheduling
