---
title: Event Scheduling and Multi-Modal Travel Route Optimization
status: draft
implemented-by:
  - domains/optimization/problem/include/optimization/problem/pareto.hpp
  - domains/optimization/event-scheduling/include/optimization/event_scheduling/solver.hpp
  - domains/optimization/event-scheduling/travel-route/include/optimization/event_scheduling/travel_route/transport.hpp
  - domains/optimization/event-scheduling/travel-route/include/optimization/event_scheduling/travel_route/problem.hpp
references: []
---

# Event Scheduling and Multi-Modal Travel Route Optimization

This note formalizes the three-tier abstraction of the `optimization` domain:

1. **Optimization Problem Core (`optimization::problem`)**: multi-objective orientation, Pareto dominance, and utopia-knee analysis.
2. **Event Scheduling Subdomain (`optimization::event_scheduling`)**: context-separated discrete-event state transitions, decentralized per-event cost overrides, and exact tag-protected Pareto dynamic programming.
3. **Travel Route Scheduling Sub-subdomain (`optimization::event_scheduling::travel_route`)**: multi-modal spatial-temporal routing with gateway catchments $\mathcal{G}(A)$, 24-hour regime horizon scanning, and the 7-attribute sufficient Pareto transport interface $\Phi(S)$.

## 1. Multi-Objective Problem Core

Let $\mathcal{D} = (d_1, \dots, d_m)$ be an ordered family of objective dimensions, where each $d_k$ carries a key, unit, and sense $s_k \in \{\min, \max\}$. Every public objective vector $y \in \mathbb{R}^m$ maps bijectively to canonical minimization coordinates $c \in \mathbb{R}^m$ by

$$c_k = \begin{cases} y_k, & s_k = \min, \\ -y_k, & s_k = \max. \end{cases} \tag{1}$$

For tolerance $\varepsilon \ge 0$, $a \in \mathbb{R}^m$ *strictly Pareto-dominates* $b \in \mathbb{R}^m$ (written $a \prec_\varepsilon b$) iff

$$(\forall k,\; a_k \le b_k + \varepsilon) \;\land\; (\exists k,\; a_k < b_k - \varepsilon). \tag{2}$$

Given a non-empty Pareto antichain $F = \{c^{(1)}, \dots, c^{(N)}\} \subset \mathbb{R}^m$, let $u_k = \min_i c^{(i)}_k$ be the utopia point and $\sigma_k = \max_i c^{(i)}_k - u_k$ the range on axis $k$ (with fallback denominator $1$ whenever $\sigma_k \le 10^{-9}$). The normalized utopia distance is

$$\delta_{\mathrm{utopia}}\bigl(c^{(i)}\bigr) = \sqrt{\sum_{k=1}^{m} \left(\frac{c^{(i)}_k - u_k}{\max(\sigma_k, \mathbb{I}[\sigma_k \le 10^{-9}])}\right)^2}, \tag{3}$$

and the balanced knee solution minimizes $\delta_{\mathrm{utopia}}$ over $F$.

## 2. Event Scheduling Subdomain

### 2.1 Context Separation and Transitions

An event scheduling instance factors into an immutable static environment $E \in \mathcal{E}$ (`StaticContext`) and a persistent runtime state $x \in \mathcal{X}$ (`RuntimeState`), paired with an event history $\tau \in \Sigma^*$ in an execution snapshot $\kappa = (E, x, \tau)$. Each state carries a discrete period $p(x) \in \mathbb{Z}$, a continuous within-period clock $h(x) \in \mathbb{R}$, a set of completed event identifiers $C(x)$, and a finite canonical map of extensible domain tags $\theta(x) : \mathcal{K} \rightharpoonup \mathcal{V}$.

An event $e \in \Sigma$ defines a partial transition $\mathrm{apply}_e : \mathcal{E} \times \mathcal{X} \times \Sigma^* \rightharpoonup \mathcal{X}$. An atomic macro-transition (a `TransitionBundle`) $B = (e_1, \dots, e_r)$ composes sequentially: $B$ is feasible from $\kappa_0$ iff every $x_j = \mathrm{apply}_{e_j}(\kappa_{j-1})$ is defined, in which case its accumulated internal cost vector updates additively:

$$c^{(j)}_k = c^{(j-1)}_k + \operatorname{sign}(s_k)\,\mathrm{eval}_k(e_j, \kappa_{j-1}, x_j). \tag{4}$$

### 2.2 Decentralized Cost Resolution

Each `CostDimension` $d_k$ provides a centered default strategy $g^{\mathrm{def}}_k$ registered in $E.\text{cost\_strategies}[k]$. Any event instance $e$ may carry a local override $g^{(e)}_k$ attached via `e.define_cost(k, g)`. Evaluation resolves in exact precedence order:

$$\mathrm{eval}_k(e, \kappa, x') = \begin{cases} g^{(e)}_k(e, \kappa, x'), & \text{if } k \in \operatorname{dom}(\text{overrides}(e)), \\ E.\text{cost\_strategies}[k](e, \kappa, x'), & \text{otherwise.} \end{cases} \tag{5}$$

Because $g^{(e)}_k$ receives $\kappa$, it may invoke $E.\text{eval\_default\_cost}(k, e, \kappa, x')$ to wrap and adjust the centered default without modifying global cost dimensions.

### 2.3 Dual Centering and Event-Distributed Proposal Control

In context-sensitive combinatorial scheduling—especially when external oracles return multiple candidate actions and both departure time and departure place are free decision variables—the branching structure of the search queue itself is heterogeneous across events. Mirroring (5), each `EventSchedulingProblem` binds centered default transition generators $P^{\mathrm{def}}_q$ into $E.\text{proposal\_strategies}[q]$ (for example, `"target_access"` or `"post_event_egress"`), while any specific event $e$ may attach a local `ProposalStrategy` $P^{(e)}_q$ via `e.define_proposal(q, strat, mode)` with `mode` $\in \{\text{replace}, \text{augment}\}$:

$$Q_q(e, \kappa) = \begin{cases} P^{(e)}_q(e, \kappa), & \text{if } q \in \operatorname{dom}(\text{proposals}(e)) \text{ and } \text{mode} = \text{replace}, \\ P^{\mathrm{def}}_q(e, \kappa) \;\Vert\; P^{(e)}_q(e, \kappa), & \text{if } q \in \operatorname{dom}(\text{proposals}(e)) \text{ and } \text{mode} = \text{augment}, \\ P^{\mathrm{def}}_q(e, \kappa), & \text{otherwise.} \end{cases} \tag{6}$$

An event can therefore decide locally how new candidate transitions enter the search queue—for example, a mountain climb injecting a verified seasonal trailhead bus, a station-taxi sprint to beat a winter ascent cutoff, or a rural stop injecting staging options to nearby hubs—while state-level `OpenProposalInjector` hooks allow external proposers to inject newly discovered bundles dynamically. Because every proposal emits standard `TransitionBundle` values, `ExactParetoDPSolver`, `ExhaustiveTreeSolver`, and `OpenEvolutionaryScheduler` all execute them uniformly.

### 2.4 Dual Centering and Event-Distributed Pruning Control (`PruningStrategy`)

Completing the centered + event-distributed control triad (Cost, Proposal, Pruning), pruning operates cleanly across three orthogonal layers:

1. **Event-level double control:** Centered rules $R^{\mathrm{def}}_p \in E.\text{pruning\_strategies}$ compose with per-event rules $R^{(e)}_p$ attached via `e.define_pruning(p, fn, mode)` (`augment` prunes on logical OR; `replace` overrides the centered gate for key $p$, e.g., reading `e.info("dusk_cutoff_h")`). Any branch failing at event $e$ is disposed of immediately inside `execute_bundle`.
2. **Problem-level branch-and-bound and terminal feasibility:** `CostUpperBoundPruning`, `AdmissibleLowerBoundPruning` (pruning whenever $c_k(x) + h_k(x) > U_k$ for an admissible lower bound $h_k(x) \le \min_{\omega} \Delta c_k(x, \omega)$, preserving exactness), and `PredicatePruning` (e.g., enforcing minimum mountain quotas on terminal schedules).
3. **Solver-level bucket dominance:** Pluggable `ExactTagProtectedDominancePruning` (exact default), `EpsilonDominancePruning`, and `BeamWidthBucketPruning`.

Every finalized `ScheduleSolution` materializes a chronological `EventSchedule` of `ScheduledEvent` entries carrying expected `(start_time, end_time)` and extensible annotations—in `travel-route`, WGS 84 `GeoPoint(lat, lon, elev_m)` integrated with `geodesy::figure`/`geodesy::geodesic` and exported directly to Noetarium's ADR 0079 SpaceTime JSON (`events`, `tracks`, `flows`) and RFC 7946 GeoJSON.

### 2.5 Soundness of Tag-Protected Exact Pareto Dynamic Programming

Let $\mathcal{T}_{\mathrm{nm}}$ be the union of `non_monotone_tags` declared by every active context strategy and every local override among the problem's known events. Suppose that for every cost dimension $d_k$:

- **Hypothesis H1 (Monotone clock):** For any comparable states $x_a, x_b$ in the same DP bucket with $p(x_a) = p(x_b)$ and $h(x_a) \le h(x_b)$, every continuation feasible from $x_b$ yields a continuation feasible from $x_a$ with no greater future internal cost when all future-relevant tags satisfy H2–H3.
- **Hypothesis H2 (Dimension dominance):** Whenever $d_k.\text{state\_dominance\_le}(x_a, x_b, E)$ holds and no tag in $\mathcal{T}_{\mathrm{nm}}$ distinguishes $x_a$ and $x_b$, every continuation from $x_b$ incurs no greater incremental cost on $d_k$ when started from $x_a$.
- **Hypothesis H3 (Sufficient tag projection):** For every $t \in \mathcal{T}_{\mathrm{nm}}$, the projection $\pi_{k,t}(x) = d_k.\text{project\_tag\_for\_equality}(t, x)$ captures all information in tag $t$ read by any future event's transition or cost evaluation along $d_k$.

**Proposition 1 (No False Pruning).** *Under H1–H3, if labels $L_a = (\kappa_a, c_a)$ and $L_b = (\kappa_b, c_b)$ lie in the same DP bucket and satisfy:*

1. *base comparability (`states_comparable_for_dominance(x_a, x_b, E)`),*
2. *$\pi_{k,t}(x_a) = \pi_{k,t}(x_b)$ for every $t \in \mathcal{T}_{\mathrm{nm}}$ and every $d_k$,*
3. *$d_k.\text{state\_dominance\_le}(x_a, x_b, E)$ for every $d_k$,*
4. *$c_a \le c_b$ componentwise,*
5. *at least one strict improvement in $h(x_a) < h(x_b)$, a strictly better monotone state dimension (when $\mathcal{T}_{\mathrm{nm}} = \emptyset$), or $c_{a,k} < c_{b,k}$ for some $k$,*

*then every terminal continuation of $L_b$ is weakly dominated (and whenever $c_a \prec c_b$, strictly dominated) by a feasible continuation of $L_a$. Pruning $L_b$ therefore preserves the exact global Pareto frontier.*

*Proof sketch.* Conditions (1)–(3) guarantee by H1–H3 that any feasible event sequence $\omega$ from $x_b$ induces a feasible continuation $\omega'$ from $x_a$ with $\Delta c(\omega') \le \Delta c(\omega)$ componentwise. Adding condition (4) yields $c_a + \Delta c(\omega') \le c_b + \Delta c(\omega)$. Strictness (5) ensures the dominance relation on finite buckets is irreflexive and transitive, preventing symmetric tie-deletion cycles. $\square$

### 2.5 Open-System Multi-Objective Evolutionary Scheduling

When the number of events $N$ grows beyond exact DP tractability or when the branching cardinality $|Q(\kappa)|$ is undefined and grows dynamically during search (as wider waiting probes, nearby stations, or event-distributed proposals enter the queue), `OpenEvolutionaryScheduler` pairs an **open-cardinality genotype** with NSGA-II survival (`heuresis::multiobjective::non_dominated_sort` and Deb crowding distance) and a monotonic unbounded external Pareto archive:

- **Genotype:** $\gamma = (\pi, u, \tau, \beta)$, where $\pi$ is a target priority permutation, $u \in [0, 1)^L$ is an auto-extending vector of continuous branch keys, $\tau$ is a vector of heritable regime tokens drawn from an **open vocabulary** discovered dynamically from bundle labels during search, and $\beta \in [0, 1]$ governs token-matching bias.
- **Open-Cardinality Decoding:** At step $s$ with live queue $Q_{\text{target}}(\kappa)$ of arbitrary cardinality $k \ge 1$, the decoder selects via index $\lfloor u_s \cdot |P| \rfloor$ over the token-filtered pool $P \subseteq Q_{\text{target}}(\kappa)$, falling back gracefully across $P$ if an option fails preconditions. Consequently, expanding $|Q(\kappa)|$ mid-run via `on_generation` or `.define_proposal` never invalidates existing genomes.
- **Variation:** Order Crossover (OX) on $\pi$, blend/uniform crossover on $(u, \tau)$, swap / 2-opt segment inversion / insertion mutation on $\pi$, and open-vocabulary token adoption.

## 3. Travel Route Scheduling Sub-subdomain

### 3.1 Resolving Point-Query Route-Searcher Myopia

Point-query routing engines answer queries of the form $(u, v, t_{\mathrm{ready}})$, returning only immediate departures near $t_{\mathrm{ready}}$. In multi-day multi-objective itineraries, this causes two structural blind spots:

1. **Temporal myopia:** At $t_{\mathrm{ready}} = 10{:}00$, an immediate high-speed train arrives at $13{:}44$, whereas waiting until $23{:}00$ to board an overnight night bus arrives the next morning while saving both fare and one hotel night.
2. **Spatial catchment myopia:** A rural or mountain site $u$ may have its last local feeder bus at $17{:}00$, so querying $(u, v, 22{:}30)$ fails even though staging $u \to G(u)$ before $17{:}00$ and boarding a $23{:}00$ night bus from the regional hub $G(u)$ is feasible and Pareto-optimal.

### 3.2 The 7-Attribute Sufficient Pareto Interface $\Phi(S)$

For any transport strategy $S$ departing at $t_{\mathrm{dep}} \ge t_{\mathrm{ready}}$ and arriving at $t_{\mathrm{arr}}$, define the 7-attribute interface

$$\Phi(S) = \bigl(t_{\mathrm{arr}},\; \text{fare}(S),\; \Delta t_{\mathrm{travel}}(S),\; \max(0, t_{\mathrm{dep}} - t_{\mathrm{ready}}),\; \text{transfers}(S),\; -\mathbb{I}_{\mathrm{overnight}}(S),\; \text{fatigue}_{\mathrm{onboard}}(S)\bigr). \tag{6}$$

**Proposition 2 (Sufficiency of $\Phi(S)$).** *Every travel-route cost dimension (`ElapsedDurationCost`, `FullTripMonetaryCost`, `TransitBurdenCost`, `AlpineFatigueAndRiskCost`, and `CalendarPreferenceObjective`) and every `MoveEvent` feasibility constraint is monotone non-decreasing in the components of $\Phi(S)$ (given fixed arrival day). Consequently, pruning strategies strictly dominated under $\Phi(S)$ across the 24-hour probe profile $[t_{\mathrm{ready}}, t_{\mathrm{ready}} + 24\text{h}]$ retains every strategy capable of participating in a globally Pareto-optimal itinerary.*

*Proof sketch.* Earlier arrival $t_{\mathrm{arr}}$ never worsens elapsed duration, activity window feasibility, or pre-activity waits; lower fare reduces monetary cost; shorter $\Delta t_{\mathrm{travel}}$ and fewer transfers reduce transit burden and fatigue; smaller wait time never increases total elapsed span; $\mathbb{I}_{\mathrm{overnight}} = 1$ (smaller $-\mathbb{I}_{\mathrm{overnight}}$) avoids an overnight hotel stay; and lower $\text{fatigue}_{\mathrm{onboard}}$ directly reduces fatigue. Two strategies differing on overnight lodging cannot dominate each other on $\Phi(S)$ when the daytime option arrives earlier and the overnight option has $-\mathbb{I}_{\mathrm{overnight}} = -1 < 0$. $\square$

### 3.3 Empirical Verification

The C++20 and Python test suites check:
- Domain-agnostic 4-task shift scheduling with a non-monotone waste-heat recovery override: `ExactParetoDPSolver === ExhaustiveTreeSolver`.
- 10:00 AM horizon scan (`Tokyo -> Kanazawa`): retains Shinkansen, DayHighwayBus, and 23:00 NightBus simultaneously.
- Rural POI gateway staging (`Eiheiji 14:30 -> Fukui Station Hub -> 23:00 NightBus -> Tokyo`).
- 3-node multi-strategy horizon MOTSP with decentralized `.define_cost` overrides (`shukubo_halfboard`, `senjojiki_windchill_ridge`, non-monotone `post_climb_onsen_recovery`): exact equivalence across all 1,012 full-tree trajectories yielding all 50 true global Pareto optima under exact double-precision accumulation (eliminating 4 phantom `1e-6` rounding duplicates present under intermediate 6-decimal truncation, which is also verified bit-for-bit in compatibility mode).
- Event-distributed `.define_proposal("target_access", ..., augment)` on `kisokomagatake` (injecting an `AlpineCharterTaxi` directly into the candidate queue): expands the trajectory tree (`1,012 -> 1,056`), preserves `ExactParetoDPSolver === ExhaustiveTreeSolver`, and strictly reduces minimum trip duration (`2.372d -> 1.601d`).
- 10-node 5-objective full Japan catalog solved by `OpenEvolutionaryScheduler` with mid-run `on_generation` search-space expansion: produces a valid multi-modal Pareto archive trading off night-bus economy against zero-night-bus low-fatigue itineraries.
- Dual centered + event-distributed `PruningStrategy` triad (`register_pruning_strategy` + `Event::define_pruning` with `augment`/`replace`, `AdmissibleLowerBoundPruning`, `PredicatePruning`, `BeamWidthBucketPruning`, `EpsilonDominancePruning`): preserves `ExactParetoDPSolver === ExhaustiveTreeSolver` under exact admissible pruning while cutting dead partial states immediately.
- Structured `EventSchedule` & WGS 84 GIS bridge: every finalized `ScheduleSolution` materializes chronological `ScheduledEvent` entries carrying expected `(start_time, end_time)` and (in `travel-route`) WGS 84 `GeoPoint(lat, lon, elev_m)` interoperating with `geodesy::figure`/`geodesy::geodesic` (Karney 2013), ADR 0079 SpaceTime JSON (`events`, `tracks`, `flows`), and RFC 7946 GeoJSON.
