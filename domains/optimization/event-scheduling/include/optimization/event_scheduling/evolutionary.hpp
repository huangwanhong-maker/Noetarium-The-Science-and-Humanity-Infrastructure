// Open-System Multi-Objective Evolutionary / Genetic Scheduler (`OpenEvolutionaryScheduler`).
//
// Designed for large, variable-cardinality, dynamically expanding event-scheduling search spaces where
// exact Pareto DP hits the combinatorial explosion barrier (e.g. N >= 8-20 targets with open-ended waiting
// horizons, nearby-station staging, multi-modal transit alternatives, and event-distributed `.define_proposal`
// injections).
//
// Architecture:
//   - Open-Cardinality Genotype (`OpenScheduleGenome`): encodes a target priority permutation, continuous
//     branch choice keys u_t in [0, 1) (extending automatically with step depth), and heritable open-vocabulary
//     proposal tokens discovered live from `TransitionBundle::label`s. Never breaks when |Q(ctx)| grows mid-run!
//   - NSGA-II Selection & Survival built directly on `heuresis::multiobjective::non_dominated_sort` and
//     exact Deb crowding distance, using deterministic keyed draws from `calx::random::Stream`.
//   - Structure-Preserving Variation: Order Crossover (OX) on target permutations, uniform/blend crossover on
//     branch keys, swap / 2-opt segment inversion / insertion mutations, and live open-token adoption.
//   - Monotonic Unbounded External Pareto Archive + Open-System `on_generation` hook so external proposers
//     or environment expansions can inject new candidate solutions mid-evolution without restarting.

#pragma once

#include <optimization/event_scheduling/problem.hpp>
#include <optimization/event_scheduling/solver.hpp>
#include <optimization/problem/pareto.hpp>

#include <calx/random/stream.hpp>
#include <heuresis/multiobjective/dominance.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace optimization::event_scheduling {

struct OpenScheduleGenome {
  std::vector<std::string> priority_order;  // Target-event visit priority permutation
  std::vector<double> branch_keys;          // Continuous branch selection keys in [0, 1) per decision step
  std::vector<std::string> regime_tokens;   // Open-vocabulary preferred proposal tokens discovered from queue labels
  double token_bias = 0.45;                 // Probability of matching a preferred token before falling back to branch_key
  std::size_t context_index = 0;            // Index into multi-start StaticContext list
};

template <typename StaticCtx>
struct EvolutionaryOptions {
  std::size_t population_size = 64;
  std::size_t generations = 60;
  double crossover_rate = 0.85;
  double mutation_rate = 0.35;
  std::uint64_t seed = 42;
  std::size_t max_steps = 64;
  double eps = 1e-9;
  // Open-system hook invoked after each generation: allows external proposers or dynamic environment
  // expansions (e.g. widening time probes or unlocking new nearby stations) to grow the search space live.
  std::function<void(std::size_t /*gen*/, std::size_t /*archive_size*/, std::vector<StaticCtx>&)> on_generation;
};

template <typename StaticCtx, typename State>
struct EvolutionarySolveReport {
  SolveReport<StaticCtx, State> report;
  std::size_t generations_run = 0;
  std::size_t evaluations = 0;
  std::size_t feasible_evaluations = 0;
  std::set<std::string> discovered_tokens;
};

class OpenEvolutionaryScheduler {
 public:
  template <typename StaticCtx, typename State, typename BucketKey>
  EvolutionarySolveReport<StaticCtx, State> solve(
      const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
      std::vector<StaticCtx>& static_contexts,
      const EvolutionaryOptions<StaticCtx>& opts = {}) const {
    const auto t0 = std::chrono::steady_clock::now();
    if (static_contexts.empty()) {
      return {};
    }
    for (auto& st : static_contexts) {
      problem.bind_context(st);
    }

    const std::size_t pop_n = std::max<std::size_t>(4, opts.population_size);
    const std::vector<std::string> base_targets = problem.target_keys();
    const auto seeded_orders = problem.seed_priority_orders(static_contexts.front());
    calx::random::Stream rng(opts.seed, 0xE710u, static_cast<std::uint32_t>(pop_n),
                             static_cast<std::uint32_t>(opts.generations));

    struct Individual {
      OpenScheduleGenome genome;
      bool feasible = false;
      std::size_t completed_steps = 0;
      optimization::problem::CostVector costs;
      std::optional<ScheduleLabel<StaticCtx, State>> terminal;
      std::size_t rank = 0;
      double crowding = 0.0;
    };

    std::set<std::string> vocab = {"", "Night", "NightBus", "Shinkansen", "DayHighwayBus", "LocalRail", "Taxi", "Stage[", "StayOrigin", "skip_"};
    std::vector<ScheduleLabel<StaticCtx, State>> archive;
    std::set<std::pair<optimization::problem::CostVector, std::string>> archive_sigs;
    std::size_t total_evals = 0;
    std::size_t feasible_evals = 0;

    auto extract_tokens = [&](const std::string& label) {
      for (const char* marker : {"NightBus", "Night", "Shinkansen", "DayHighwayBus", "RegionalExp",
                                 "LocalRail", "Taxi", "Stage[", "StayOrigin"}) {
        if (label.find(marker) != std::string::npos) vocab.insert(marker);
      }
      // Also capture custom event-injected labels (after "_via_" or full short labels) into open vocabulary.
      const auto via = label.find("_via_");
      if (via != std::string::npos && via + 5 < label.size()) {
        const std::string tok = label.substr(via + 5);
        if (tok.size() <= 40) vocab.insert(tok);
      }
    };

    auto decode = [&](Individual& ind) {
      ++total_evals;
      ind.feasible = false;
      ind.terminal.reset();
      ind.completed_steps = 0;

      const std::size_t ctx_i = ind.genome.context_index % static_contexts.size();
      const StaticCtx& st = static_contexts[ctx_i];
      const State init_s = problem.initial_state(st);
      ExecutionContext<StaticCtx, State> cur_ctx{&st, init_s, {}};
      optimization::problem::CostVector cur_costs = problem.initial_internal_costs(st, init_s);
      std::vector<std::string> logs;

      for (std::size_t step = 0; step < opts.max_steps; ++step) {
        if (problem.is_terminal(cur_ctx)) {
          if (!problem.should_prune_terminal(cur_ctx, cur_costs)) {
            ind.feasible = true;
            ind.costs = cur_costs;
            ind.terminal = ScheduleLabel<StaticCtx, State>{std::move(cur_ctx), cur_costs, std::move(logs)};
            ++feasible_evals;
          }
          return;
        }

        // Fast lazy target-scoped expansion when supported by the problem (O(1) target instead of O(N) per step!).
        std::vector<TransitionBundle<StaticCtx, State>> queue;
        std::vector<std::size_t> candidates;
        std::string lazy_target;
        for (const auto& t : ind.genome.priority_order) {
          if (!cur_ctx.state.completed_events.contains(t)) {
            lazy_target = t;
            break;
          }
        }
        auto lazy_q = problem.expand_transitions_for_target(cur_ctx, lazy_target);
        if (lazy_q.has_value() && !lazy_q->empty()) {
          queue = std::move(*lazy_q);
          for (const auto& b : queue) extract_tokens(b.label);
          candidates.resize(queue.size());
          for (std::size_t i = 0; i < queue.size(); ++i) candidates[i] = i;
        } else {
          queue = problem.expand_all_transitions(cur_ctx);
          if (queue.empty()) return;
          for (const auto& b : queue) extract_tokens(b.label);
          std::map<std::string, std::vector<std::size_t>> by_target;
          for (std::size_t i = 0; i < queue.size(); ++i) {
            by_target[problem.bundle_target_key(queue[i])].push_back(i);
          }
          std::string chosen_target;
          for (const auto& t : ind.genome.priority_order) {
            if (by_target.contains(t)) {
              chosen_target = t;
              break;
            }
          }
          if (chosen_target.empty()) chosen_target = by_target.begin()->first;
          candidates = by_target.at(chosen_target);
        }

        // Auto-extend open-cardinality branch keys and regime tokens on demand.
        while (ind.genome.branch_keys.size() <= step) {
          ind.genome.branch_keys.push_back(rng.uniform());
        }
        while (ind.genome.regime_tokens.size() <= step) {
          ind.genome.regime_tokens.push_back("");
        }

        const double u = std::clamp(ind.genome.branch_keys[step], 0.0, 1.0 - 1e-12);
        const std::string& pref = ind.genome.regime_tokens[step];

        // Open-cardinality choice selection: honor heritable regime token if present in dynamic queue, else u * k.
        std::vector<std::size_t> pool = candidates;
        if (!pref.empty() && u < ind.genome.token_bias) {
          std::vector<std::size_t> matched;
          for (std::size_t idx : candidates) {
            if (queue[idx].label.find(pref) != std::string::npos) matched.push_back(idx);
          }
          if (!matched.empty()) pool = std::move(matched);
        }

        // Try the selected bundle first; if infeasible, fall back cleanly through pool and then remaining candidates.
        const std::size_t start_pick =
            static_cast<std::size_t>(std::floor(u * static_cast<double>(pool.size()))) % pool.size();
        bool stepped = false;
        std::set<std::size_t> tried;
        for (std::size_t off = 0; off < pool.size(); ++off) {
          const std::size_t c_idx = pool[(start_pick + off) % pool.size()];
          tried.insert(c_idx);
          const auto& bundle = queue[c_idx];
          auto res = problem.execute_bundle(cur_ctx, bundle, cur_costs);
          if (res.has_value()) {
            cur_ctx = std::move(res->context);
            cur_costs = std::move(res->internal_costs);
            logs.insert(logs.end(), res->logs.begin(), res->logs.end());
            ++ind.completed_steps;
            stepped = true;
            break;
          }
        }
        if (!stepped && pool.size() < candidates.size()) {
          for (std::size_t c_idx : candidates) {
            if (tried.contains(c_idx)) continue;
            const auto& bundle = queue[c_idx];
            auto res = problem.execute_bundle(cur_ctx, bundle, cur_costs);
            if (res.has_value()) {
              cur_ctx = std::move(res->context);
              cur_costs = std::move(res->internal_costs);
              logs.insert(logs.end(), res->logs.begin(), res->logs.end());
              ++ind.completed_steps;
              stepped = true;
              break;
            }
          }
        }
        if (!stepped) return;
      }

      if (problem.is_terminal(cur_ctx) && !problem.should_prune_terminal(cur_ctx, cur_costs)) {
        ind.feasible = true;
        ind.costs = cur_costs;
        ind.terminal = ScheduleLabel<StaticCtx, State>{std::move(cur_ctx), cur_costs, std::move(logs)};
        ++feasible_evals;
      }
    };

    auto update_archive = [&](const std::vector<Individual>& pop) {
      bool added = false;
      for (const auto& ind : pop) {
        if (!ind.feasible || !ind.terminal.has_value()) continue;
        const std::string extra_sig = problem.terminal_signature(ind.terminal->ctx, ind.terminal->internal_costs);
        const auto sig = std::make_pair(ind.terminal->internal_costs, extra_sig);
        if (archive_sigs.contains(sig)) continue;

        bool dominated = false;
        for (const auto& a : archive) {
          if (optimization::problem::dominates(a.internal_costs, ind.terminal->internal_costs, opts.eps)) {
            dominated = true;
            break;
          }
        }
        if (dominated) continue;
        archive_sigs.insert(sig);
        archive.push_back(*ind.terminal);
        added = true;
      }
      if (!added) return;

      std::vector<optimization::problem::CostVector> vecs;
      vecs.reserve(archive.size());
      for (const auto& a : archive) vecs.push_back(a.internal_costs);
      const auto kept_idx = optimization::problem::non_dominated_indices(vecs, opts.eps);

      std::vector<ScheduleLabel<StaticCtx, State>> next_arch;
      std::set<std::pair<optimization::problem::CostVector, std::string>> next_sigs;
      next_arch.reserve(kept_idx.size());
      for (std::size_t idx : kept_idx) {
        const std::string extra_sig = problem.terminal_signature(archive[idx].ctx, archive[idx].internal_costs);
        next_sigs.insert(std::make_pair(archive[idx].internal_costs, extra_sig));
        next_arch.push_back(std::move(archive[idx]));
      }
      archive = std::move(next_arch);
      archive_sigs = std::move(next_sigs);
    };

    auto random_vocab_token = [&]() -> std::string {
      if (vocab.empty()) return "";
      const std::size_t idx = static_cast<std::size_t>(rng.below(vocab.size()));
      auto it = vocab.begin();
      std::advance(it, static_cast<std::ptrdiff_t>(idx));
      return *it;
    };

    auto make_random_genome = [&](std::size_t init_idx) {
      OpenScheduleGenome g;
      if (!seeded_orders.empty() && init_idx < std::min<std::size_t>(pop_n / 2, seeded_orders.size() * 3)) {
        g.priority_order = seeded_orders[init_idx % seeded_orders.size()];
      } else {
        g.priority_order = base_targets;
        if (init_idx > 0 && g.priority_order.size() > 1) {
          for (std::size_t i = g.priority_order.size() - 1; i > 0; --i) {
            const std::size_t j = rng.below(i + 1);
            std::swap(g.priority_order[i], g.priority_order[j]);
          }
        }
      }
      const std::size_t steps = std::max<std::size_t>(base_targets.size() + 2, 4);
      g.branch_keys.resize(steps);
      g.regime_tokens.resize(steps);
      // Seed diverse initial regimes across the first few individuals (fastest, night-bus, day-bus, random).
      const char* seed_tok = "";
      if (init_idx % 5 == 1) seed_tok = "Shinkansen";
      else if (init_idx % 5 == 2) seed_tok = "Night";
      else if (init_idx % 5 == 3) seed_tok = "DayHighwayBus";
      else if (init_idx % 5 == 4) seed_tok = "Taxi";

      for (std::size_t i = 0; i < steps; ++i) {
        g.branch_keys[i] = rng.uniform();
        g.regime_tokens[i] = (init_idx % 5 != 0) ? seed_tok : random_vocab_token();
      }
      g.token_bias = (init_idx % 5 != 0) ? 0.85 : rng.uniform();
      g.context_index = rng.below(static_contexts.size());
      return g;
    };

    // Assign NSGA-II non-dominated rank (via heuresis::multiobjective::non_dominated_sort) and crowding distance.
    auto assign_rank_and_crowding = [&](std::vector<Individual>& pop) {
      const std::size_t n = pop.size();
      const auto prec = [&](std::size_t i, std::size_t j) {
        const auto& a = pop[i];
        const auto& b = pop[j];
        if (a.feasible != b.feasible) return a.feasible;
        if (!a.feasible && !b.feasible) return a.completed_steps > b.completed_steps;
        return optimization::problem::dominates(a.costs, b.costs, opts.eps);
      };
      const auto fronts = heuresis::multiobjective::non_dominated_sort(n, prec);
      for (std::size_t i = 0; i < n; ++i) {
        pop[i].rank = fronts.rank[i];
        pop[i].crowding = 0.0;
      }

      const std::size_t m = problem.objectives().size();
      for (const auto& front : fronts.fronts) {
        if (front.size() <= 2) {
          for (std::size_t idx : front) pop[idx].crowding = std::numeric_limits<double>::infinity();
          continue;
        }
        std::vector<std::size_t> f = front;
        for (std::size_t d = 0; d < m; ++d) {
          std::sort(f.begin(), f.end(), [&](std::size_t a, std::size_t b) {
            const double va = pop[a].feasible ? pop[a].costs[d] : std::numeric_limits<double>::infinity();
            const double vb = pop[b].feasible ? pop[b].costs[d] : std::numeric_limits<double>::infinity();
            return va < vb;
          });
          pop[f.front()].crowding = std::numeric_limits<double>::infinity();
          pop[f.back()].crowding = std::numeric_limits<double>::infinity();
          if (!pop[f.front()].feasible || !pop[f.back()].feasible) continue;
          const double span = pop[f.back()].costs[d] - pop[f.front()].costs[d];
          if (span <= 1e-12) continue;
          for (std::size_t k = 1; k + 1 < f.size(); ++k) {
            if (std::isfinite(pop[f[k]].crowding) && pop[f[k - 1]].feasible && pop[f[k + 1]].feasible) {
              pop[f[k]].crowding += (pop[f[k + 1]].costs[d] - pop[f[k - 1]].costs[d]) / span;
            }
          }
        }
      }
    };

    auto better_crowded = [](const Individual& a, const Individual& b) {
      if (a.rank != b.rank) return a.rank < b.rank;
      return a.crowding > b.crowding;
    };

    auto tournament = [&](const std::vector<Individual>& pop) -> const OpenScheduleGenome& {
      const std::size_t i = rng.below(pop.size());
      const std::size_t j = rng.below(pop.size());
      return better_crowded(pop[i], pop[j]) ? pop[i].genome : pop[j].genome;
    };

    // Order Crossover (OX) on target permutation + blend/uniform crossover on open branch keys and tokens.
    auto crossover = [&](const OpenScheduleGenome& p1, const OpenScheduleGenome& p2) -> OpenScheduleGenome {
      if (rng.uniform() > opts.crossover_rate) return p1;
      OpenScheduleGenome child = p1;

      const std::size_t n = p1.priority_order.size();
      if (n >= 2 && p2.priority_order.size() == n) {
        std::size_t a = rng.below(n);
        std::size_t b = rng.below(n);
        if (a > b) std::swap(a, b);
        std::vector<std::string> ord(n);
        std::set<std::string> taken;
        for (std::size_t i = a; i <= b; ++i) {
          ord[i] = p1.priority_order[i];
          taken.insert(ord[i]);
        }
        std::size_t write = (b + 1) % n;
        for (std::size_t step = 0; step < n; ++step) {
          const auto& gene = p2.priority_order[(b + 1 + step) % n];
          if (!taken.contains(gene)) {
            ord[write] = gene;
            taken.insert(gene);
            write = (write + 1) % n;
          }
        }
        child.priority_order = std::move(ord);
      }

      const std::size_t klen = std::max(p1.branch_keys.size(), p2.branch_keys.size());
      child.branch_keys.resize(klen);
      child.regime_tokens.resize(klen);
      for (std::size_t i = 0; i < klen; ++i) {
        const double k1 = i < p1.branch_keys.size() ? p1.branch_keys[i] : rng.uniform();
        const double k2 = i < p2.branch_keys.size() ? p2.branch_keys[i] : rng.uniform();
        child.branch_keys[i] = rng.uniform() < 0.5 ? k1 : (0.5 * (k1 + k2));
        const std::string t1 = i < p1.regime_tokens.size() ? p1.regime_tokens[i] : "";
        const std::string t2 = i < p2.regime_tokens.size() ? p2.regime_tokens[i] : "";
        child.regime_tokens[i] = rng.uniform() < 0.5 ? t1 : t2;
      }
      child.token_bias = rng.uniform() < 0.5 ? p1.token_bias : p2.token_bias;
      child.context_index = rng.uniform() < 0.5 ? p1.context_index : p2.context_index;
      return child;
    };

    auto mutate = [&](OpenScheduleGenome& g) {
      const std::size_t n = g.priority_order.size();
      if (n >= 2 && rng.uniform() < opts.mutation_rate) {
        const std::size_t op = rng.below(4);
        std::size_t a = rng.below(n);
        std::size_t b = rng.below(n);
        if (a > b) std::swap(a, b);
        if (op == 0) {
          std::swap(g.priority_order[a], g.priority_order[b]);
        } else if (op == 1 && a < b) {
          // 2-opt segment inversion (critical for spatial routing / TSP!)
          std::reverse(g.priority_order.begin() + static_cast<std::ptrdiff_t>(a),
                       g.priority_order.begin() + static_cast<std::ptrdiff_t>(b + 1));
        } else if (op == 2 && a < b) {
          // Single-node insertion shift
          std::string moved = g.priority_order[b];
          g.priority_order.erase(g.priority_order.begin() + static_cast<std::ptrdiff_t>(b));
          g.priority_order.insert(g.priority_order.begin() + static_cast<std::ptrdiff_t>(a), std::move(moved));
        } else if (n >= 4) {
          // Or-opt contiguous block shift (moves a 2-3 node regional cluster together!)
          const std::size_t blen = std::min<std::size_t>(2 + rng.below(2), n - 1);
          const std::size_t start = rng.below(n - blen + 1);
          std::vector<std::string> block(g.priority_order.begin() + static_cast<std::ptrdiff_t>(start),
                                         g.priority_order.begin() + static_cast<std::ptrdiff_t>(start + blen));
          g.priority_order.erase(g.priority_order.begin() + static_cast<std::ptrdiff_t>(start),
                                 g.priority_order.begin() + static_cast<std::ptrdiff_t>(start + blen));
          const std::size_t ins = rng.below(g.priority_order.size() + 1);
          g.priority_order.insert(g.priority_order.begin() + static_cast<std::ptrdiff_t>(ins),
                                  block.begin(), block.end());
        }
      }

      for (std::size_t i = 0; i < g.branch_keys.size(); ++i) {
        if (rng.uniform() < opts.mutation_rate * 0.6) {
          g.branch_keys[i] = rng.uniform();
        }
        if (i < g.regime_tokens.size() && rng.uniform() < opts.mutation_rate * 0.5) {
          g.regime_tokens[i] = rng.uniform() < 0.35 ? "" : random_vocab_token();
        }
      }
      if (rng.uniform() < opts.mutation_rate * 0.4) {
        g.token_bias = rng.uniform();
      }
      if (static_contexts.size() > 1 && rng.uniform() < opts.mutation_rate * 0.3) {
        g.context_index = rng.below(static_contexts.size());
      }
    };

    // Initial population evaluation.
    std::vector<Individual> pop(pop_n);
    for (std::size_t i = 0; i < pop_n; ++i) {
      pop[i].genome = make_random_genome(i);
      decode(pop[i]);
    }
    update_archive(pop);
    assign_rank_and_crowding(pop);

    // Evolutionary generations.
    for (std::size_t gen = 0; gen < opts.generations; ++gen) {
      if (opts.on_generation) {
        opts.on_generation(gen, archive.size(), static_contexts);
      }
      std::vector<Individual> offspring(pop_n);
      for (std::size_t i = 0; i < pop_n; ++i) {
        if (i == 0 && gen % 5 == 0) {
          // Periodic open-system immigrant injecting freshly discovered tokens into the gene pool.
          offspring[i].genome = make_random_genome(gen + i + 1);
        } else {
          const auto& p1 = tournament(pop);
          const auto& p2 = tournament(pop);
          offspring[i].genome = crossover(p1, p2);
          mutate(offspring[i].genome);
        }
        decode(offspring[i]);
      }
      update_archive(offspring);

      std::vector<Individual> combined;
      combined.reserve(pop.size() + offspring.size());
      for (auto& x : pop) combined.push_back(std::move(x));
      for (auto& x : offspring) combined.push_back(std::move(x));
      assign_rank_and_crowding(combined);
      std::sort(combined.begin(), combined.end(), better_crowded);
      combined.resize(pop_n);
      pop = std::move(combined);
    }

    EvolutionarySolveReport<StaticCtx, State> out;
    out.report = ExactParetoDPSolver::build_pareto_report(problem, std::move(archive), opts.eps);
    out.report.states_expanded = total_evals;
    out.report.elapsed_seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    out.generations_run = opts.generations;
    out.evaluations = total_evals;
    out.feasible_evaluations = feasible_evals;
    out.discovered_tokens = std::move(vocab);
    return out;
  }

  template <typename StaticCtx, typename State, typename BucketKey>
  EvolutionarySolveReport<StaticCtx, State> solve(
      const EventSchedulingProblem<StaticCtx, State, BucketKey>& problem,
      StaticCtx& single_context,
      const EvolutionaryOptions<StaticCtx>& opts = {}) const {
    std::vector<StaticCtx> contexts;
    contexts.push_back(single_context);
    return solve(problem, contexts, opts);
  }
};

}  // namespace optimization::event_scheduling
