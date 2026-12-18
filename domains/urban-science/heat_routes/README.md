# Shade, walking routes and access to services

A short walk in direct sun can expose someone to more beam radiation than a longer route through shaded streets. Whether the detour works depends on when the walker reaches each shadow and how much time they can spare. The C++20 target `urban::heat_routes` answers three questions.

* Where along a path can a receiver see the sun, and how much exposure accumulates during a walk?
* Which walks meet a deadline? Which remain attractive under several scenarios, including cases where a different path would be best in each scenario?
* Who can reach a service within both limits? Which subset of shade projects changes that answer after everyone can reroute?

In an experiment on a recorded network in Valencia, Spain, one crossing took **611 s** on the fastest route. The modeled worst of two solar directions gave **202.86 s** of direct sun even after selecting the best tie. Allowing a walk of up to **733 s** gave a **716 s** walk with **70.59 s** in direct sun in the worse direction. These are scenario calculations on street and building geometry. The archive, choices, independent computations and three other crossings are documented below.

## Entry points

Include the headers from `<urban/heat_routes/...>`. All names here belong to `urban::heat_routes` unless qualified.

| Header | Main operations |
| --- | --- |
| [exposure.hpp](include/urban/heat_routes/exposure.hpp) | Integrate a time-varying spatial profile, reverse the direction of travel and keep a consistent physical metric. |
| [shade.hpp](include/urban/heat_routes/shade.hpp) | Project walls and courtyards onto polylines, generate time series of shade, convert an `urban::access` network into exposure scenarios. |
| [routes.hpp](include/urban/heat_routes/routes.hpp) | Reconstruct a complete nondominated set of timely walks, choose by worst case, weighted tail mean or regret. |
| [access.hpp](include/urban/heat_routes/access.hpp) | Compare coverage by cohort and group, distinguish prior commitments from choices informed by the scenario, enumerate affordable interventions. |

From the repository root, build just the checks and the optional example with

```sh
b=build/earth-next/urban-heat/gcc
cmake -S domains/urban-science -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" -j2 --target check_urban_heat_routes \
    check_urban_heat_routes_shade check_urban_heat_routes_access example_urban_valencia
ctest --test-dir "$b" --output-on-failure -R '^check_urban_heat_routes'
```

### 1. Follow a shadow

```cpp
#include <urban/heat_routes/shade.hpp>
#include <iostream>

int main() {
  using namespace urban::heat_routes;
  constexpr auto pi = std::numbers::pi;
  const Line path{{0, 0}, {10, 0}};
  const Block wall{{{2, 1}, {5, 1}, {5, 2}, {2, 2}}, 3.};
  const ShadeMap map({wall}, 1.);
  const std::vector<Frame> frames{{0, 5, {pi / 4, 0}}, {5, 10, {pi / 4, pi}}};
  const auto field = map.sequence(path, frames);
  std::cout << field.integrate(0, 10) << " " << field.reversed().integrate(0, 10) << "\n";
}
```

This deliberately abrupt change of direction makes the timing visible. The first frame blocks the interval 2 to 5 metres along the path. Traversing from the west gives 7 s of direct sun. From the east the walker reaches that interval only after the shadow moves, giving 10 s.

Use flat local coordinates in metres, east then north. A `Block` holds an outer footprint ring, top height in metres and optional holes. Rings can be open or repeat the first point at the end. Winding is immaterial. Supply simple nondegenerate rings with holes strictly inside their outer ring, disjoint and unnested. Adjacent duplicate vertices and self-intersections fail validation. Blocks may overlap. Receiver height defaults to 1.1 m above the common ground plane.

`Sun` follows [architecture's convention](../../architecture/environment/include/architecture/environment/sun.hpp). Give altitude $\alpha$ and azimuth $A$ clockwise from north, **in radians**. Only direction is read. Frame duration comes from the clock. For a prism of height $h$ above a receiver plane at $z<h$ and $\alpha>0$, the horizontal shift at the top is

$$
d=-(h-z)\cot\alpha\,(\sin A,\cos A).
$$

The shadow on that plane is the solid footprint swept along $[0,d]$. Any newly covered point must enter through the swept boundary. Thus the solid footprint together with all wall parallelograms covers the shadow, including the projection of each courtyard wall. The implementation rotates into along-street and transverse coordinates for each straight piece. It intersects the walking line with the footprint by even–odd crossing and each swept wall by convex clipping, then unions intervals in distance along the polyline. Retracing a piece counts the second traversal. Overlapping shadows count once.

* `bands` returns the resulting spatial partition. `snapshot` gives a stationary profile. `sequence` repeats the projection for consecutive `Frame{begin,end,sun,open_rate}` intervals. Use a solar ephemeris and the local grid-north correction when modeling real timestamps. At or below the horizon the direct component vanishes. At zenith only the footprint matters. Objects no higher than the receiver are ignored.
* A point in a solid footprint, on a wall or along a projected edge is treated as blocked. An isolated contact contributes zero duration. A blocked position inside a building is no evidence of pedestrian access. Exclude indoor crossings, separate levels and validate street legality before routing.
* This calculation uses finite-precision intersections, with long-double intermediate local coordinates and double spatial breakpoints. Use local metre scales, clean slivers and inspect near-tangent or nearly collinear paths. Segments are checked against every block's projected bounding box. Tile large maps with a buffer sufficient for the lowest positive altitude and tallest modeled obstacle. A too-small buffer overstates sunlight.
* `snapshots(streets, map, suns)` uses each directed arc in an [access network](../access/include/urban/access/access.hpp) as a straight path with rounded travel seconds (minimum one), one solar direction per scenario. Use `ShadeMap` directly for curved links, varying directions or different open-sky rates.

### Integrating a moving receiver

`Second` is a signed integer in seconds from a common epoch. Use elapsed time on one timeline across clock changes. Absolute timestamps are bounded by $2^{51}$ seconds to keep integer differences representable in double precision. A graph's full planning horizon must fit the intersection of all profile supports. A gap, missing measurement or unknown duration fails validation. Impute or split the study window explicitly.

| Metric | Input at the receiver | Integral |
| --- | --- | --- |
| `Metric::sunlight()` | Transmitted direct fraction from 0 to 1 | Equivalent fully lit seconds |
| `Metric::shortwave()` | Nonnegative incident beam flux in W/m² on a declared receiving surface | J/m² |
| `Metric::excess({field, base_c})` | Raw temperatures in °C for one [thermal field](../thermal/README.md) and one base | K·s above the base, divide by 3600 for K·h |

Use one metric for all links and scenarios. Air, surface, radiant sphere and standing-person radiant temperatures are distinct quantities. A satellite surface-temperature integral describes the underlying environment. It cannot by itself estimate air or body temperature. Direct-beam visibility omits diffuse and reflected shortwave, thermal radiation, wind, humidity, clothing and exertion. Keep the exposure budgets in their physical units and give their policy or study rationale. The code provides no physiological or clinical limits.

`Profile(metric, windows)` partitions contiguous time into half-open windows. In a `Window{begin,end,bands}` each `Band{until,first,last}` covers the next portion of the link through distance fraction `until`. Fractions strictly increase to 1. Within a band, values interpolate linearly **in clock time** from `first` to `last` across the window. Jumps at window boundaries and changing partitions are allowed. `Profile::steady(metric,bands)` requires equal endpoints per band. `Profile::constant(metric,value)` is spatially uniform as well.

For a walk starting at $s$ with travel time $d$, a band covering fractions $[a,b)$ applies during $[s+ad,s+bd)$. Intersect that interval with each time window and sum the integral of the linear rate over the overlap. For temperature integrate $\max(T(t)-T_0,0)$ by splitting at the crossing, using the same positive-part integral as `urban::thermal`. A ten-second ramp from 28 to 36 °C against a 30 °C base therefore gives $7.5 \times 6 / 2 = 22.5$ K·s. Spatial transitions can occur at fractional seconds. `reversed()` reverses space while keeping time forward. Opposite-direction subtraction can collapse bands narrower than floating-point spacing.

This is exact up to rounding **for the supplied piecewise field and constant within-link speed**. Refine frames and speed segments before interpreting a moving shadow. One convergence check uses normalized time $t$, walker position $6t$ m, and a shadow starting at $6-5t$ m. With $n$ midpoint snapshots the boundary error is bounded by $2.5/n$ m. Since relative speed is 11 m per traversal, the lit fraction differs from $6/11$ by at most $2.5/(11n)$. Near-parallel motion or grazing incidence requires its own sensitivity study.

### 2. Select a timely route

```cpp
#include <urban/heat_routes/routes.hpp>
#include <iostream>

int main() {
  using namespace urban::heat_routes;
  const auto sun = [](double x) { return Profile::constant(Metric::sunlight(), x); };
  const Network graph(2, {
    {0, 1, 10, {sun(.2), sun(.9)}},
    {0, 1, 10, {sun(.8), sun(.3)}},
    {0, 1, 11, {sun(6./11), sun(6./11)}}
  });
  const auto f = graph.frontier({0, {1}, 0, 11});
  const auto committed = select(f);
  const auto tail = select(f, {{9., 1.}, .2});
  std::cout << f.walks.at(committed.index).elapsed << " " << committed.score
            << " " << tail.score << "\n";
}
```

There are three alternatives with exposure vectors $(2,9)$, $(8,3)$ and $(6,6)$ s. Choosing once to minimize the worst exposure takes 11 s and limits either outcome to 6 s. If the scenario is known when selecting a path, the separate optima are 2 and 3 s. Under weights 9 to 1, minimizing the worst 20% mean favors the first path with a tail mean of 5.5 s. Its adverse outcome has only 10% probability, so the other 10% of the tail comes from the favorable outcome.

Use `Network(vertex_count, links)` with `Link{from,to,seconds,profiles}`. Each link is directed, takes positive whole seconds, and lists the **same scenarios in the same order**. For each scenario a single field applies throughout the trip. This preserves correlations between streets. Times are fixed across scenarios. Parallel links are allowed. An explicit self-loop can represent a wait with a specified duration and exposure. Each traversal of an arc can be repeated. There is no implicit free waiting or prohibition against cycling.

`frontier({source,destinations,departure,budget})` stops a walk when it first enters any listed destination. The deadline is inclusive. Destinations are treated as interchangeable. Query each separately if services differ. An empty `walks` vector means no timely service. An origin already at a service has a valid zero-length walk. Each `Walk` contains the chosen destination, elapsed seconds, scenario exposures and indices into `Network::links()`. Paths with identical objective vectors are represented once.

**Why elapsed time matters.** Associate each partial walk with a label $(v,t,E_1,\ldots,E_m)$, where $t$ is elapsed time. A reverse multisource Dijkstra search on travel time gives the remaining-time lower bound at every vertex. Positive link durations allow processing labels in increasing $t$. Discard any candidate that cannot finish by the deadline.

* When the whole graph is stationary, any prefix reaching the same vertex no later with no greater exposure in any scenario can take the same suffix with unchanged increments. It dominates the candidate.
* With changing fields, compare intermediate prefixes only at **equal** elapsed time. For example, a junction arrival at 1 s with no exposure can lead to a four-second walk in sun. A later arrival at 5 s with 0.75 s already accumulated may continue entirely in shade. Discarding that second arrival would lose the optimum.
* At destinations compare across all arrival times, since there is no suffix. A completed route no worse than a partial label in every objective also dominates its extensions, since the increments are nonnegative.

These conditions preserve the full time and exposure frontier for the discrete travel-time model, subject to floating-point comparisons. Distinct objectives close to a tie can swap order with rounding. The result is sorted by elapsed time then scenario exposures. A weighted sum search alone can miss a useful detour. Among time–exposure pairs $(5,5),(7,4),(9,0)$, the middle route is best under a 7 s deadline yet minimizes no nonnegative linear combination with a positive exposure weight.

**Choice rule.** For a timely walk $w$, set $C_j(w)=E_j(w)+p\,t(w)$ with nonnegative `time_price` $p$ in metric units per second. `Selection::clairvoyant` holds the separate minima $b_j=\min_w C_j(w)$. Setting `regret=true` replaces costs by $C_j(w)-b_j$. The rule uses positive weights, normalized automatically, or uniform weights when omitted. `tail_mass` is the probability mass of the **upper** tail. Set it to zero for the maximum, one for the mean, or $q$ in between for the discrete conditional value at risk at confidence $1-q$. The implementation sorts losses from largest to smallest and takes exactly the required mass, splitting a probability atom if necessary. All these objectives are monotone in each component, so the frontier suffices. Equal scores favor less time, then the first walk in frontier order. No choice is defined on an empty frontier.

With $m$ scenarios, comparing a label with $k$ live alternatives at the same state takes $O(mk)$ time. The number of labels can grow exponentially. Dynamic searches may have one state per reachable vertex and second before accounting for alternatives. `Frontier::generated` counts stored labels including superseded ones. `Limits::labels` defaults to one million per query. Exhaustion throws `std::length_error`. Avoid long horizons on cyclic dynamic networks and record the cap used for a study.

### 3. Allocate a shade budget

```cpp
#include <urban/heat_routes/access.hpp>
#include <iostream>

int main() {
  using namespace urban::heat_routes;
  const auto clear = Profile::constant(Metric::sunlight(), 1.);
  const auto covered = Profile::constant(Metric::sunlight(), 0.);
  const Network graph(4, {{0, 3, 10, {covered}}, {1, 3, 10, {clear}}, {2, 3, 10, {clear}}});
  const std::vector<Cohort> demand{
    {0, 50.,  {0, {3}, 0, 10}, 1.},
    {0, 100., {1, {3}, 0, 10}, 1.},
    {1, 20.,  {2, {3}, 0, 10}, 1.}
  };
  const std::vector<Project> options{{5, {1}, 0.}, {5, {2}, 0.}};
  for (auto priority : {Priority::total_coverage, Priority::least_served}) {
    const auto plan = invest(graph, demand, options, 5, priority);
    std::cout << plan.chosen.at(0) << " " << plan.access.all.fixed_route
              << " " << plan.access.least_coverage << "\n";
  }
}
```

Project 0 raises total coverage to 150 of 170 people but leaves group 1 at zero. Project 1 covers 70 people and raises the minimum group coverage to one third. The priority is an explicit value judgment. Report both outcomes, the group definitions and the denominator.

`assess(graph,demand)` takes `Cohort{group,people,trip,cap}` rows. Each has a positive population weight, a route request and an inclusive exposure cap in network units. Use disjoint populations for head counts. Repeated departures instead weight trip opportunities. Service capacity, crowding, opening times, mode substitution and individual behavior are outside this model. Keep inaccessible demand in the denominator. Use [journeys](../journeys/README.md) or [services](../services/README.md) for distinct scheduling and scarcity questions.

| Field in `Assessment::all` or `groups` | Population represented |
| --- | --- |
| `people` | All requests, including disconnected origins |
| `in_time` | A timely route exists |
| `fixed_route` | A single timely route meets the cap in every scenario |
| `adaptive` | Every scenario admits some timely route meeting the cap, potentially a different one |

The fixed and adaptive peaks are $\min_w\max_j E_j(w)$ and $\max_j\min_w E_j(w)$ respectively. Adaptive coverage assumes perfect information **before departure**. Online learning and en route adaptation would require a different model. `TripAudit::fastest` minimizes the worst exposure among fastest ties, while `minimax` minimizes it over all timely routes. Both optionals are empty when unreachable. Read the numeric peaks only for reachable trips. Divide person-time and person-exposure sums by `in_time` for conditional means if that denominator is positive. Exposure sums aggregate each cohort's worst case. Different groups can reach their worst cases in different scenarios.

`Project{cost,links,transmission}` uses positive whole budget units and directed link indices. The fraction in $[0,1]$ multiplies the baseline direct component in every scenario. Include both directions when appropriate. Overlap uses the **lowest** remaining fraction. Split links for partial treatment. Transmissions model a screening assumption. They cannot scale Celsius or reproduce all effects of trees or structures. For new shadows cast on neighboring streets, regenerate the geometric profiles and call `assess` on each redesigned graph.

`invest` reoptimizes routes for every affordable subset including the empty set. Two individually ineffective projects can together enable a new walk, so adding the largest individual benefits can fail. The objective is lexicographic. Let $F$ be the minimum group share `fixed_route/people`, $H$ the total `fixed_route` count and $D$ the sum of person-weighted minimax exposures among timely trips. Because projects only attenuate radiation, the timely set is constant.

| Priority | Ordered criteria to maximize |
| --- | --- |
| `least_served` (default) | $(F,H,-D)$ |
| `total_coverage` | $(H,F,-D)$ |
| `exposure` | $(-D,F,H)$ |

Ties prefer lower cost, then the first subset visited in depth-first increasing project-index order. `Plan::evaluated` reports the number of portfolios. Each needs one frontier per demand row. This is an exact reference for small project sets. The default `max_plans` of 10,000 stops larger enumerations by exception, as does any individual route search exceeding its label budget.

## Valencia experiment and independent verification

[Henrik Wolf's CoolWalks data, release 1.0.0](https://zenodo.org/records/11103149) include walking ways © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) under ODbL, and building geometry from Spain's General Directorate for Cadastre as processed for the study. See the [data supplement](https://michael.szell.net/downloads/wolf2025cam_si.pdf) and [authors' software](https://github.com/henrik-wolf/CoolWalks). Credit the providers and consult the source terms when reusing the files.

The repository stores [the C++ driver](examples/valencia.cpp) and [the input preparation and verification script](examples/valencia.py). The archive stays in the local build directory. With the executable built as above and the Python dependencies installed, run from the repository root

```sh
d=build/earth-next/urban-heat
python3 domains/urban-science/heat_routes/examples/valencia.py \
    "$d/CoolWalks_data.zip" "$d/gcc/example_urban_valencia" --fetch
```

The optional `--fetch` uses curl to retrieve the 183.7 MB archive if absent. Allow room for a temporary second copy during verification. Existing files are checked without replacement. Omit `--fetch` for a fully local run. The published MD5 is `2ca4f39fbb59318d536887cec9bce2c3`. The script pins SHA-256 `df7beb1a80719d8648482720783c288928dfe7fc21e84a0d519f274eb47bced8`. Reference runs used NumPy 2.1.3, SciPy 1.15.3, NetworkX 3.4.2, pyproj 3.7.2 and Shapely 2.1.2. Use Shapely 2.1 or later for the coordinate transform.

**Study design.** Read `data/exp_raw/valencia/network_walk.json` (OSM base 2023-11-12) and `buildings.geojson` directly from the archive. Project to ETRS89 / UTM zone 30N, EPSG 25830, with origin at longitude −0.3755°, latitude 39.472°. Require both endpoints inside a 700 m square. Keep the listed highway classes in the script, exclude tagged private or forbidden access and remove non-ground, indoor and area features according to the explicit tag filters. Interpret ways as undirected centerlines. Collapse repeated edges and remove 58 segment occurrences intersecting a building mask eroded by 1 cm to tolerate contact. Keep the largest connected component, leaving out 40 nodes.

Use an assumed 3 m per `maxFloors_part` floor. Retain footprints within possible shadow reach of the square, giving 1,209 building records, 968 graph vertices and 1,171 undirected segments. The receiver is at 1.1 m. Fix solar altitude at 42° and compare azimuths 115° and 245° from grid north. These are sensitivity cases with no accompanying weather observations. Round each segment's time at 1.25 m/s to the nearest whole second, at least one. Snap four pairs of predeclared boundary anchors to the nearest vertices and allow 120% of shortest time rounded down.

**Results.** All values except the OSM identifiers are seconds. The fastest column gives travel time and its least worst-case sunlight among tied fastest walks. The committed column gives the corresponding pair after optimizing the worst-case exposure under the deadline. The last column lists separate minimum sun exposures if each direction is known in advance.

| OSM origin → destination | Fastest, sun | Deadline | Committed, sun | Sun at 115°, 245° |
| --- | ---: | ---: | ---: | ---: |
| 569810136 → 7599027775 | 697, 122.02 | 836 | 825, 55.73 | 52.46, 32.61 |
| 60146935 → 1828089466 | 707, 142.43 | 848 | 738, 55.27 | 38.93, 44.73 |
| 33225026 → 55597070 | 611, 202.86 | 733 | 716, 70.59 | 60.43, 15.54 |
| 7575421292 → 9917578617 | 546, 227.47 | 655 | 640, 197.48 | 72.51, 104.63 |

For the final crossing, a 110 s exposure cap is feasible in each case if the route can differ. It is infeasible for anyone who must choose a single route before learning the direction. The gap depends on network geometry and scenarios. These four queries cannot support a citywide equity conclusion.

**Independent calculations.** Python constructs full shadow polygons with GEOS, unions the polygons and subtracts the result from each line. The maximum difference from the C++ interval method was $3.46\times10^{-13}$ direct seconds over 2,342 segment–scenario comparisons. The assertion allows $10^{-7}$ s for library variation. NetworkX Dijkstra checks the fastest travel times. The script replays every link of each chosen walk and compares accumulated exposure to the independent geometry.

For each crossing SciPy/HiGHS solves four mixed-integer programs with the independently computed costs. Choose binary directed arc indicators $x$ and minimize a nonnegative real $z$ with

$$
Bx=e_{\rm target}-e_{\rm source},\qquad
d^\top x\le D,\qquad
E_j^\top x\le z\quad\text{for each included scenario }j.
$$

Here $B$ is the incidence matrix, $d$ the arc times and $E_j$ the arc exposure column. Unwanted cycles can be removed without increasing any objective or violating the deadline because the experiment uses stationary fields and nonnegative rates. Solve for both directions at shortest time, both at the enlarged deadline, then each separately at that deadline. All 16 optimal values agreed within $5\times10^{-6}$ s. This comparison checks numerical geometry, feasible reconstruction and optimality under shared assumptions. It cannot establish that centerlines coincide with sidewalks, that local access rules are fully represented, or that estimated heights, absent trees, signal delays, crossing choices or human responses are accurate. Validate those inputs in the field before using results in design.

The offline C++ checks also cover conditions outside the public case.

* [Integration and routes](tests/check_heat_routes.cpp) use analytic ramps, explicit waiting, nonconvex fronts, fractional tails and complete enumeration of walks on 60 small directed multigraphs. Half of the random cases have a change of field during the trip.
* [Geometry](tests/check_shade.cpp) tests courtyards, overlap, concavity, path reversal, degenerate inputs, the moving boundary above and 20 sun directions against 10,001 independent pointwise ray tests per direction.
* [Access](tests/check_access.cpp) checks disconnected populations, competing priorities, projects that work only in pairs, and bit-mask enumeration of six investments at 42 budgets. It also verifies failure on incomplete searches.

## Methods in context

* **Network optimization.** [Martins (1984)](https://www.sciencedirect.com/science/article/pii/0377221784900778) develops multicriteria shortest paths. The relevant property here is that dominance must be compatible with every available continuation. Retaining the arrival clock makes that test possible with changing exposure. [Rockafellar and Uryasev (2002)](https://www.sciencedirect.com/science/article/pii/S0378426602002716) address conditional value at risk for general loss distributions, including discrete probabilities. Assign weights from a defensible scenario model or report deterministic sensitivity cases.
* **Shade and detours.** [Wolf, Vierø and Szell (2025)](https://www.nature.com/articles/s41598-025-97200-2) model sun avoidance and the potential for shaded routes across urban forms. The example here reuses their public geometry for a different question about deadlines and uncertainty. [Pedestrian solar routing for planning (2025)](https://doi.org/10.1111/tgis.70110) links individual paths to opportunities for adding shade. [Dynamic pathfinding in Dubai (2025)](https://doi.org/10.1016/j.compenvurbsys.2025.102337) studies access around metro stations. For station access, the relevant deadline can come from a feasible departure in `urban::journeys`.
* **Thermal forecasts and behavior.** [Cool Routes (2026)](https://www.sciencedirect.com/science/article/pii/S0360132326004270) combines high-resolution forecasts of mean radiant temperature with walkable paths. A comparable input here needs time-matched radiant temperatures for a declared receiver and an explicit base. Distance weighting and time weighting answer different questions when speeds vary. [Active route choice in a subtropical city (2025)](https://doi.org/10.1016/j.scs.2025.106697) addresses the behavioral side. A feasible modeled detour does not measure willingness to use it.
* **Distribution and adaptation.** [Global patterns of inequality in pedestrian shade provision (2026)](https://www.nature.com/articles/s41467-026-69190-w) analyzes neighborhood variation in sidewalk shade. The exposure and service calculations here depend additionally on trip origins, destinations, departure times and available routes. The [World Bank's urban heat management handbook](https://www.worldbank.org/en/topic/urbandevelopment/publication/handbook-on-urban-heat-management-in-the-global-south) places these diagnostics within broader assessment, planning and implementation. Identify affected groups with local partners, vary the assumptions and track observed use and conditions after a change.
