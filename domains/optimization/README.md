# optimization

*Status: draft ([ADR 0270](../../development/decisions/0270-optimization-event-scheduling-and-travel-route.md)).* Field at height 2 (core `problem` and `event-scheduling` stand on the foundations `calx`, `heuresis` alone; spatial `travel-route` associates with [`geodesy`](../geodesy/README.md) and ADR 0079 GIS SpaceTime records). The domain of structured optimization problem formulations, exact state-dominance solvers, and specialized scheduling and routing problem families.

General continuous, linear, conic, assignment, knapsack, partitioning, and quadratic-assignment algorithms live in [`calx::optimisation`](../../foundations/calx/numerics/optimisation/README.md); general metaheuristics, Pareto sorting, and black-box search live in [`heuresis`](../../foundations/heuresis/README.md). This domain holds structured optimization problem abstractions—state spaces, context separation, objective registries, decentralized cost overrides, and exact dominance-pruned solvers—organized as a hierarchy of domain, subdomains, and sub-subdomains.

## 1. Hierarchy

```
domains/optimization/                        [Domain]         Optimization Problems
├── problem/                                 [Core Module]    Objective specs, Pareto dominance, utopia/knee frontier
└── event-scheduling/                        [Subdomain]      Discrete-Event Multi-Objective Scheduling
    └── travel-route/                        [Sub-subdomain]  Multi-Modal Travel Route Scheduling (MOTSP)
```

## 2. Modules and Subdomains

| Path | CMake Target | Scope | Status |
|---|---|---|---|
| [`problem/`](problem/) | `optimization::problem` | `ObjectiveSense`, `ObjectiveSpec`, `ObjectiveRegistry`, tolerance-aware Pareto dominance (delegating exact checks to `heuresis::multiobjective`), antichain verification, normalized utopia distances, balanced knee and per-dimension extreme selectors, `ParetoFront<Decision>`, `MultiObjectiveProblem` | draft |
| [`event-scheduling/`](event-scheduling/) | `optimization::event_scheduling` | Domain-agnostic discrete-event scheduling: `StaticContext` × `RuntimeState` → `ExecutionContext`, canonical typed `TagMap`, extensible immutable event metadata (`.with_info`), dual centered + event-distributed triad for **Cost** (`.define_cost`), **Proposal** (`.define_proposal`), and **Pruning** (`PruningStrategy`, `.define_pruning`, `CostUpperBoundPruning`, `AdmissibleLowerBoundPruning`, `PredicatePruning`, `ExactTagProtectedDominancePruning`, `EpsilonDominancePruning`, `BeamWidthBucketPruning`), structured `EventSchedule` / `ScheduledEvent` output with expected `(start_time, end_time)`, `EventSchedulingProblem`, `ExactParetoDPSolver`, `ExhaustiveTreeSolver`, and `OpenEvolutionaryScheduler` (NSGA-II on `heuresis` + `calx::random`) | draft |
| [`event-scheduling/travel-route/`](event-scheduling/travel-route/) | `optimization::event_scheduling_travel_route` | Spatial-temporal multi-modal travel route scheduling (MOTSP): pure ISO civil calendar, `GeoPoint` (WGS 84 `lat, lon, elev_m` interoperating with `geodesy::figure` & `geodesy::geodesic`), `GeoLocation` (with `.with_info`), `TransportStrategy`, 7-attribute sufficient Pareto interface $\Phi(S)$, `RouteSearchOperator` with 24h horizon-profile scanning, `GatewayConnectorSpec` catchment staging $\mathcal{G}(A)$ & `DirectCorridorSpec`, `CachedHorizonRouteOperator`, spatial `TravelEvent` hierarchy exposing geo-positions on every `ScheduledEvent`, ADR 0079 GIS SpaceTime (`events`/`tracks`/`flows`) & RFC 7946 GeoJSON exporters (`gis.hpp`/`gis.py`), centered cost dimensions, and `TravelRouteProblem` (`TSPProblem`) | draft |
| [`bindings/python/`](bindings/python/) | — | Pure Python mirror of all three levels (`optimization`, `optimization.event_scheduling`, `optimization.event_scheduling.travel_route`) with zero network/UI side effects | draft |

## 3. Purity and Edge Separation

The domain core (both C++20 and Python) is strictly pure: no network access, no UI rendering, no hidden global state. External routing APIs (such as OSRM), file persistence, and interactive visualizers (Folium/Leaflet, Plotly, Colab Drive bootstrap) live at the edges (for example, [`notebooks/japan-winter-travel-route-scheduling.ipynb`](../../notebooks/japan-winter-travel-route-scheduling.ipynb), [`notebooks/japan-17-sites-winter-real-problem.ipynb`](../../notebooks/japan-17-sites-winter-real-problem.ipynb), and [`notebooks/japan-18-sites-winter-real-problem.ipynb`](../../notebooks/japan-18-sites-winter-real-problem.ipynb)) and inject pure resolvers or `RouteSearchOperator`s into the domain.

## 4. Theory and Verification

- Formal exposition and proofs: [theory/event-scheduling-and-travel-routing.md](theory/event-scheduling-and-travel-routing.md).
- C++20 checks: `check_optimization_problem`, `check_optimization_event_scheduling`, `check_optimization_travel_route` (built via CMake and registered with CTest; run via `node domains/optimization/tests/run-tests.mjs`).
- Python parity suite: `python3 domains/optimization/tests/check_python_parity.py`.

## 5. Dependencies

- Foundations: `calx` (`calx::verification`, `calx::random`), `heuresis` (`heuresis::multiobjective`), plus `morphe`, `physis`, and `tyche` transitively required by `heuresis`.
- Domains: `geodesy` (`geodesy::figure`, `geodesy::geodesic`, used by `travel-route` only).
