# event-scheduling (Subdomain of `optimization`)

*Status: draft.* Domain-agnostic multi-objective discrete-event scheduling under separated contexts, decentralized per-event cost overrides, and exact tag-protected Pareto dynamic programming.

## 1. Core Concepts

1. **Context Separation (`StaticContext` × `RuntimeState` → `ExecutionContext`):** Immutable environment parameters and the centered default registries (`cost_strategies`, `proposal_strategies`, and `pruning_strategies`) live in `StaticContextBase`, separated from persistent runtime state (`ScheduleState`) and trajectory history (`ExecutionContext`).
2. **Extensible Event Metadata (`Event::with_info` / `Event::info`):** Any `Event` instance carries an immutable `TagMap` / metadata tuple readable inside cost, proposal, and pruning callbacks without subclass proliferation.
3. **Decentralized Cost Resolution (`Event::define_cost`):** Every `CostDimension` binds a centered default `CostStrategy` into `StaticContext`. Any concrete `Event` instance can immutably override one or more cost keys via `.define_cost(key, strategy, non_monotone_tags)` (and optionally wrap `ctx.env().eval_default_cost(key, ...)`), falling back to the centered default on all other dimensions.
4. **Dual Event-Distributed Proposal Control (`Event::define_proposal`):** Centered default transition generators live in `StaticContext::proposal_strategies`, while any specific `Event` instance can attach a local `ProposalStrategy` via `.define_proposal(key, strategy, mode=augment|replace)` to inject or reshape how candidate `TransitionBundle`s involving that event enter the search queue; state-level `OpenProposalInjector` hooks allow dynamic external proposers.
5. **Independent `PruningStrategy` Triad (Centering + Event-Distributed Double Control, `pruning.hpp`/`pruning.py`):**
   - **Centered + Event-Distributed Event Pruning:** `StaticContextBase::register_pruning_strategy(key, rule)` + per-event `Event::define_pruning(key, rule, mode=augment|replace)` (or keyless shorthand) immediately disposes of invalid partial developments (e.g., arriving/finishing a mountain event past `15:00`).
   - **Problem-Level Branch-and-Bound & Feasibility:** `EventSchedulingProblem::add_pruning(...)` composes `CostUpperBoundPruning`, `AdmissibleLowerBoundPruning` (branch-and-bound with admissible remaining-cost lower bounds), `PredicatePruning` (transition & terminal feasibility quotas), and `CompositePruningStrategy`.
   - **Solver-Level Bucket Pruning:** Pluggable `ExactTagProtectedDominancePruning` (exact default), `EpsilonDominancePruning`, and `BeamWidthBucketPruning` passed into `ExactParetoDPSolver`.
6. **Structured `EventSchedule` Output (`event.hpp`/`event.py`):** Every finalized `ScheduleSolution` materializes an `EventSchedule` of `ScheduledEvent` entries carrying expected `(start_time, end_time)` (`ScheduleTime`), per-event incremental costs, description, and extensible per-event annotations (such as WGS 84 geo-positions in `travel-route`).
7. **Non-Monotone Tag Protection:** When a cost override breaks monotonicity on a runtime state tag (for example, a waste-heat recovery bonus or post-climb onsen recovery that rewards a previously penalized tag), declaring `non_monotone_tags` forces `ExactParetoDPSolver` to require projected tag equality (`CostDimension::project_tag_for_equality`) before pruning, guaranteeing zero false pruning.
8. **Solver Trinity (`ExhaustiveTreeSolver`, `ExactParetoDPSolver`, `OpenEvolutionaryScheduler`):**
   - `ExhaustiveTreeSolver`: unpruned full-tree verification oracle certifying `ExactParetoDPSolver === ExhaustiveTreeSolver` on small instances.
   - `ExactParetoDPSolver`: exact tag-protected multi-objective dynamic programming for small-to-medium instances.
   - `OpenEvolutionaryScheduler`: open-system NSGA-II genetic scheduler (built on `heuresis::multiobjective::non_dominated_sort` and `calx::random::Stream`) with open-cardinality target-priority + continuous branch-key + live-discovered token genomes, an unbounded Pareto archive, and mid-run `on_generation` expansion hooks for large, variable-size, dynamically growing search spaces.

## 2. Sub-subdomains

| Sub-subdomain | Scope |
|---|---|
| [`travel-route/`](travel-route/) | Spatial-temporal multi-modal travel route scheduling (MOTSP) with catchment gateways $\mathcal{G}(A)$, 24h regime horizon scanning, and the 7-attribute sufficient Pareto transport interface $\Phi(S)$ |

Future sub-subdomains (planned): machine/job-shop scheduling, laboratory/observatory scheduling, and infrastructure repair/maintenance scheduling.

## 3. Headers (`optimization::event_scheduling`)

- `tags.hpp` — `TagValue`, `TagMap`, typed accessors
- `context.hpp` — `ScheduleTime`, `StaticContextBase` (with `cost_strategies`, `proposal_strategies`, & `pruning_strategies`), `ScheduleState`, `ExecutionContext`
- `cost.hpp` — `CostStrategy`, `FunctionalCostStrategy`, `CostDimension`
- `proposal.hpp` — `ProposalMergeMode`, `ProposalStrategy`, `FunctionalProposalStrategy`, `OpenProposalInjector`
- `pruning.hpp` — `PruningStrategy`, `ExactTagProtectedDominancePruning`, `EpsilonDominancePruning`, `BeamWidthBucketPruning`, `CostUpperBoundPruning`, `AdmissibleLowerBoundPruning`, `PredicatePruning`, `CompositePruningStrategy`
- `event.hpp` — `Event` (with `.define_cost`, `.define_proposal`, `.define_pruning`, `.with_info`), `ScheduledEvent`, `EventSchedule`, `TransitionBundle`
- `problem.hpp` — `EventSchedulingProblem`, `BundleExecution`
- `solver.hpp` — `ScheduleLabel`, `ExactParetoDPSolver`, `ExhaustiveTreeSolver`, `SolveReport`
- `evolutionary.hpp` — `OpenScheduleGenome`, `EvolutionaryOptions`, `EvolutionarySolveReport`, `OpenEvolutionaryScheduler`
- `event_scheduling.hpp` — umbrella header
