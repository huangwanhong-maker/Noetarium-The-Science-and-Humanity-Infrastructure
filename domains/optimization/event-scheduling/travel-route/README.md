# travel-route (Sub-subdomain of `optimization/event-scheduling`)

*Status: draft.* Spatial-temporal multi-modal travel route scheduling (Multi-Objective Time-Dependent Traveling Salesman Problem with Activities, MOTSP) built as a specialization of [`optimization/event-scheduling`](../README.md).

## 1. Architectural Mechanisms

1. **7-Attribute Sufficient Pareto Transport Interface $\Phi(S)$ (`transport.hpp`):** Filters candidate transport options between an origin and destination at readiness time $t_{\mathrm{ready}}$ solely by non-dominance over
   $$\Phi(S) = \bigl(t_{\mathrm{arr}},\ \text{fare},\ \Delta t_{\mathrm{travel}},\ \Delta t_{\mathrm{wait}},\ \text{transfers},\ -\mathbf{1}[\text{overnight}],\ \text{fatigue}_{\mathrm{onboard}}\bigr),$$
   ensuring that an overnight night bus departing later (saving one hotel night) is never prematurely discarded in favor of an earlier high-speed train.
2. **24h Horizon-Profile Scanning (`RouteSearchOperator::search_same_day_horizon`):** Resolves point-query route-searcher myopia by probing both immediate readiness $t_{\mathrm{ready}}$ and later-day/late-night regime windows (default `13:00`, `17:00`, `22:30`) before filtering by $\Phi(S)$.
3. **Gateway-Catchment Staging $\mathcal{G}(A)$, Direct Corridors & Hub-Staged Overnights (`operators.hpp`):** `GatewayConnectorSpec` links rural or mountain POIs to regional transit/night-bus hubs, supporting outbound staging before `last_outbound_hour`, discrete inbound bus/cable/ropeway timetables, winter taxi-only access (`inbound_departures` empty + `access_facility_fare`), optional verified `DirectCorridorSpec` intra-cluster hops, `shinkansen_predicate` / `night_bus_predicate` corridor guards, `max_night_bus_wait_hours`, and `stage_overnight_at_hub` (late arrivals stay overnight at the gateway hub and take a real morning last-mile feeder instead of teleporting to a closed trailhead).
4. **Pure Road Resolution & Caching (`GatewayHorizonMultiModalOperator`, `CachedHorizonRouteOperator`):** Defaults to analytic Haversine road-circuity estimates with zero network I/O, accepts an injected `RoadResolverFn` for edge-supplied road tables or routing engines (such as OSRM), and caches queries by weekday/holiday calendar type and time bucket.
5. **Dual Centering + Event-Distributed Proposal Control (`problem.hpp`):** `TravelRouteProblem` binds the centered default `"target_access"` proposal strategy into `TravelStaticContext` while allowing any specific `ActivityEvent` to attach `.define_proposal("target_access", ..., mode=augment|replace)` (e.g., injecting an authoritative winter shuttle, an alpine charter/taxi sprint to make a `10:00` safe ascent cutoff, or nearby-station staging) and supporting `"post_event_egress"` proposals after completing an event. It also supports pre-solve `diagnose_feasibility`, optional/selective itineraries (`optional_activity_ids` + `SkipActivityEvent`), strict `max_trip_days` budgets (enforced through depot return), and 2-opt polished geographic `seed_priority_orders`.
6. **Exact DP + Open-System Evolutionary Scaling:** Runs seamlessly under `ExhaustiveTreeSolver` (formal verification oracle), `ExactParetoDPSolver` (exact global Pareto frontier for small/medium instances), and `OpenEvolutionaryScheduler` (NSGA-II with open-cardinality genomes, $O(1)$-target lazy expansion, and mid-run `on_generation` horizon expansion for 10–20+ destination open-system instances).
7. **Spatial Travel Events, Structured `EventSchedule` & Noetarium GIS Bridge (`events.hpp`, `gis.hpp`, `costs.hpp`):** `SpatialTravelEvent` (`TravelEvent` in Python) attaches WGS 84 `GeoPoint(lat, lon, elev_m)` to every `MoveEvent` (origin & destination endpoints), `OvernightStayEvent`, `ActivityEvent`, `SiteVisitActivity`, `MountainClimbActivity`, `SkipActivityEvent`, and `MarkDepotReturnEvent`. Interoperates directly with `domains/geodesy` (`geodesy::figure::Geodetic`, `Ellipsoid::wgs84()`, `Place`, Karney 2013 `geodesy::geodesic::Geodesic::wgs84()`) and exports finalized `EventSchedule`s directly to Noetarium's ADR 0079 SpaceTime JSON (`events`, `tracks`, `flows` matching `visualization/js/gis/spacetime.js` and `api/python/science/spacetime.py`) and RFC 7946 GeoJSON with WGS 84 geodesic arcs.

## 2. Headers (`optimization::event_scheduling_travel_route`)

- `calendar.hpp` — pure proleptic Gregorian `CivilDate`, `DateTime`, IEEE round-half-even helpers
- `transport.hpp` — `GeoPoint` (WGS 84 + `geodesy::figure` & `geodesy::geodesic`), `GeoLocation` (with `.with_info`), `haversine_km`, `geodesic_km`, `sample_geodesic_polyline`, `RouteQuery`, `TransportStrategy`, `filter_sufficient_pareto_strategies`, `RouteSearchOperator`
- `operators.hpp` — `GatewayConnectorSpec`, `DirectCorridorSpec`, `MultiModalRegimeConfig`, `GatewayHorizonMultiModalOperator`, `CachedHorizonRouteOperator`
- `context.hpp` — `TravelState`, `TravelStaticContext`, `TravelExecutionContext`
- `events.hpp` — `SpatialTravelEvent`, `OvernightStayEvent`, `MoveEvent`, `ActivityEvent`, `SiteVisitActivity`, `MountainClimbActivity`, `SkipActivityEvent`, `MarkDepotReturnEvent`
- `gis.hpp` — pure ADR 0079 SpaceTime (`events`/`tracks`/`flows`) JSON & RFC 7946 GeoJSON exporters + WGS 84 GIS schedule summary
- `costs.hpp` — centered default travel `CostDimension` implementations
- `problem.hpp` — `TravelRouteProblem` (`TSPProblem`)
- `travel_route.hpp` — umbrella header
