# Can residents get there, receive service and return?

A stop can be nearby and frequent while the last connection home leaves before a public appointment ends. Even a feasible round trip does not guarantee a place. This C++20 module treats four questions separately.

| Question | Operation | Result |
| --- | --- | --- |
| Which journeys are possible? | [`Timetable`](include/urban/journeys/journeys.hpp) | Earliest arrival, latest departure and routes trading time against boardings |
| How sensitive is access to departure time? | [`profiles`](include/urban/journeys/profile.hpp) | Exact duration distributions across whole-second starts, including missed service |
| Who could attend and how many can be served? | [`appointment_options` and `allocate`](include/urban/journeys/appointments.hpp) | Round-trip feasibility, integer bookings, shortfalls, group coverage and total travel burden |
| Which bookings survive network disruptions? | [`stress_test`](include/urban/journeys/disruptions.hpp) | Retention, full rebooking and a plan feasible across every specified scenario |

Link `urban::journeys` in CMake. The neighbouring [transit module](../transit/include/urban/transit/transit.hpp) measures frequency, waiting at stops and SDG access by distance. [Access](../access/include/urban/access/access.hpp) constructs the street network. Journeys takes the next step of riding particular services and sharing a limited number of appointments.

## A worked interchange

An origin is three minutes from a bus stop. The bus arrives at an interchange at 08:10, just in time for the required two-minute change to a train. A slower direct bus leaves later. The clinic is two minutes beyond the destination station.

```cpp
#include <urban/journeys/profile.hpp>
#include <cassert>
#include <iostream>

int main() {
  using namespace urban::journeys;
  constexpr Seconds eight = 8 * 3600;
  const Trip feeder{{{1, eight+300, eight+300}, {2, eight+600, eight+600}}};
  const Trip rail{{{2, eight+720, eight+720}, {3, eight+1020, eight+1020}}};
  const Trip direct{{{1, eight+600, eight+600}, {3, eight+1500, eight+1500}}};
  const Timetable timetable(5, {rail, direct, feeder}, {{0,1,180}, {3,4,120}}, {0,0,120,0,0});
  const auto routes = timetable.frontier(0, 4, eight);
  assert(routes.size() == 2);
  assert(routes[0].boardings == 1 && routes[0].arrival == eight+1620);
  assert(routes[1].boardings == 2 && routes[1].arrival == eight+1140);
  assert(timetable.latest_departures(4, eight+1140)[0] == eight+120);

  const auto p = profiles(timetable, 0, {3,4}, eight, eight+600);
  const auto& clinic = p[1];
  assert(clinic.reachable() == 421 && clinic.starts() == 600);
  assert(clinic.within(1200) == 122);
  assert(clinic.quantile(0.9) == never);
  std::cout << clinic.within(1200) << " of " << clinic.starts()
            << " starts get to the clinic within 20 minutes\n";
}
```

From 08:00:00 through 08:02:00 inclusive, 121 starts catch the feeder. Exactly one more start, at 08:07:00, catches the direct bus and makes the 20-minute budget. Later starts miss both. The result changes if a traveller may leave home at any chosen time. For a booked appointment, ask for the latest possible start instead.

## Reading a timetable

All clocks and durations are integer seconds on **one increasing axis**. Use zero-based vertex, trip and call indices. Valid times range from 0 through `last_second` (2,147,483,647) inclusive. Walking that would cross either end of this axis is infeasible. Test `t != never` before computing a duration or using a latest departure. `never` is larger than any valid time, in **both** directions.

- A `Call` has `stop, arrival, departure, pickup, dropoff, step_free`. At least two calls form a `Trip` in vehicle order. Dwells can be positive. Coincident times, repeated stops, express trains overtaking local trains and calls closed to boarding or alighting are supported. Through passengers may remain aboard. The position in `Timetable::trips()` identifies each run.
- A `Footpath` has `from, to, duration, step_free`. Include both arcs for two-way links. Any vertex can represent a door, stop, platform or street junction. Use `footpaths(network)` to keep `urban::access::Network` numbering and convert arc times to seconds. Each weight is rounded **up** to avoid premature arrivals. On a highly segmented street, this can bias walk times upwards by almost one second per arc. Supply calibrated links directly when that matters.
- `Rules{max_boardings,step_free}` defaults to three boardings and unrestricted travel. Zero allows walking alone. With the filter on, the trip, both calls where the traveller boards and leaves, and each walking arc used need explicit evidence of step-free access. A step-free appointment additionally requires the site flag. These flags default to false. A missing flag may therefore suppress a possible journey. They cannot establish the accessibility of a building or vehicle for every traveller.
- The optional final constructor argument sets one nonnegative transfer buffer per vertex, in seconds. Omission means zero. Charge the buffer at the **new boarding vertex**, after walking from the previous ride. No buffer applies to the initial boarding, staying aboard or final egress. Equality catches the departure. Waiting is allowed and there is no walking-distance cap.
- `arrivals(from,start,rules)` and `latest_departures(to,deadline,rules)` return one value per vertex. Passing `true` as the fourth argument of `arrivals` requires at least one ride. `frontier` returns one witness for each nondominated pair of arrival and boarding count. Adjacent legs can have gaps for waiting. `Leg::trip == none` denotes walking. A riding leg records the boarding and alighting call indices, so a repeated visit to a stop is unambiguous.

For a GTFS Schedule feed, select active services and apply calendar exceptions first. Use the [GTFS Schedule reference](https://gtfs.org/documentation/schedule/reference/) for stop times, stop order, service-day clocks, pickup and drop-off codes, transfer rules and platform relationships. Times beyond 24:00 belong to the same service day. For example, 25:10:00 is 90,600 seconds. Combine dates on a consistent elapsed-time axis if crossing service days, resolving local time zones and daylight-saving transitions before routing. The caller supplies explicit runs. A headway interval alone does not fix the phase of the next departure.

The model supports boarding-stop buffers shared across incoming services. Trip-pair exceptions, timed guarantees, fare states, changing conditions during an individual walk, finite vehicle occupancy and transfers that depend on preceding trip identity require additional state. Preprocess only those in-seat continuations that can actually be ridden as a single vehicle. Validate platform access, opening hours, eligibility, service coverage and map matching locally before operational use.

### Why the searches work

Round zero is a shortest walk. In round `k`, keep the earliest reachable time at each vertex using exactly `k−1` boardings. Scan each run in vehicle order, boarding at the first feasible call and offering every subsequent legal arrival. A later pickup on the same run cannot improve any downstream arrival. Then use [multi-source Dijkstra](../../../foundations/morphe/combinatorics/include/morphe/combinatorics/shortest_paths.hpp) on directed walking links. Earlier arrival can always reproduce a later one by waiting. This proves the round invariant inductively and allows simultaneous transfers without imposing a global order on runs. The best over rounds gives earliest arrival. A strict improvement over every earlier round is a frontier point.

For an arrive-by query, reverse the walking arcs and the calls, exchange pickup and drop-off, and transform time by `t ↦ last_second − t`. Walking towards an origin outside the transit system needs no buffer. Continuing to a previous train does. Run a second walking search from the reverse alighting events **after** adding the original boarding-stop buffers to their times. Adding them at the other end of the transfer would charge a different station and could change feasibility.

With `V` vertices, `E` walking arcs, `C` calls and `K` allowed boardings, a conservative binary-heap bound is `O((K+1)(C+(V+E) log(2+V+E)))`. The two orientations and mobility classes have linear storage. Retaining a route witness costs `O(KV)` additional memory. Waiting at the first visit to a boarding vertex dominates travelling in a loop back to board there again, so at most `V` rounds are needed. The implementation scans runs directly, avoiding the assumption that every route's trips visit identical stops in a consistent order.

### Exact profiles and missed departures

`profiles(table, origin, destinations, begin, end, rules)` shares each search across the supplied destinations. A start is uniformly selected from integer seconds in `[begin,end)`. For each possible initial pickup at time `d` with shortest initial walk `w`, that pickup disappears at `d−w+1`. Between consecutive changes, every reachable first boarding and all its onward options are fixed. The earliest arrival involving a ride, `A`, is therefore constant there. Include walking alone of duration `W` by taking

$$
D(t) = \min\{W, A-t\}.
$$

A missing choice has infinite duration. A finite walking choice is censored at the planning horizon. Splitting at the crossover yields constant sections and sections falling by one second per start. `segments()` stores the duration at the left endpoint of each half-open section. The implementation sums these arithmetic progressions and counts their intersections with a time budget. The cost scales with the number of distinct initial pickup deadlines, which can still be large on a dense network. The method does not discretize at an arbitrary sampling interval.

`probability_within` and `within` count the entire window with an inclusive duration limit. `mean_duration()` conditions on reachability and is empty if nobody can get there. `quantile(p)` uses the smallest duration whose cumulative probability reaches `p`, with unreachable mass at infinity. Pass `true` as its second argument to condition on reachable starts. Report `reachable()/starts()` alongside any conditional statistic. Uniform start-time variation describes timetable sensitivity. It does not estimate delays, traveller preferences or service reliability.

## Capacity, group coverage and disruptions

Consider five people living one minute from a service and three living four minutes away. Only four places exist. A flood closes the longer path in a hypothetical scenario. The probabilities below are illustrative.

```cpp
#include <urban/journeys/disruptions.hpp>
#include <cassert>
#include <iostream>

int main() {
  using namespace urban::journeys;
  const std::vector<Cohort> demand{
    {0, 9*3600, 11*3600, 5, 10}, {1, 9*3600, 11*3600, 3, 20}};
  const std::vector<Slot> clinic{{2, 10*3600, 10*3600+1800, 4}};
  const Timetable dry(3, {}, {{0,2,60}, {2,0,60}, {1,2,240}, {2,1,240}});
  const Timetable wet(3, {}, {{0,2,60}, {2,0,60}});
  const auto normal = appointment_options(dry, demand, clinic);
  const auto disrupted = appointment_options(wet, demand, clinic);
  const auto quick = allocate(demand, clinic, normal, Priority::least_time);
  const auto fair = allocate(demand, clinic, normal, Priority::group_floor);
  assert(quick.served == 4 && quick.minimum_coverage == 0);
  assert(fair.served == 4 && fair.served_by_cohort[1] == 2);
  std::cout << quick.total_seconds/60 << " or " << fair.total_seconds/60
            << " person-minutes for four appointments\n";

  const auto risk = stress_test(demand, clinic, {{0.75,normal}, {0.25,disrupted}},
                                Priority::group_floor);
  assert(risk.expected_retained == 3.5 && risk.expected_rebooked == 4);
  assert(risk.guaranteed.groups[1].without_option == 3);
}
```

The minimum-time assignment spends eight person-minutes and serves only the nearer group. Requiring the largest achievable minimum coverage at the same throughput spends 20 person-minutes and serves two people in each group. Losing the longer path strands two of those bookings. Reassigning all four places can preserve total service while entirely excluding one group. Report both totals and group outcomes.

### Building and allocating feasible pairs

A `Cohort` specifies `home, earliest, home_by, people, group, step_free`. A `Slot` specifies `site, start, end, places, step_free`. Everyone in a cohort shares the same eligibility and timing constraints. A person uses one place in one session and must attend in full. Model repeated sessions as separate slots with their own supplies. Do not reuse the same staff capacity across overlapping sessions.

For each slot and required mobility class, `appointment_options` computes the latest departure `L` reaching the site by `start` and the earliest return `R` after `end`. A feasible pair needs both directions, `L ≥ earliest` and `R ≤ home_by`. The optional boarding cap applies separately each way. An option costs

$$
c_{ij} = (\mathrm{start}_j-L_{ij}) + (R_{ij}-\mathrm{end}_j).
$$

This measures time away from home except the service itself, including waiting. The caller may filter options further or provide an external list of unique feasible pairs. External options are checked for valid times, indices, capacity and the site flag. The caller is responsible for verifying the actual routes.

`allocate` first maximizes the total number served, `F`, on a network from groups through cohorts and eligible slots to a sink. Integer arc capacities yield whole-person allocations. Both policies then use [morphe's minimum-cost flow](../../../foundations/morphe/combinatorics/include/morphe/combinatorics/flows.hpp). `least_time` minimizes total person-seconds at throughput `F`. `group_floor` first maximizes the smallest group coverage at that throughput, then minimizes cost. The group denominator includes people with no feasible pair.

For a proposed rate `a/b`, group `g` of size `n_g` must receive at least `f_g = ceil(a n_g / b)` places. Give each group a dedicated source arc of capacity `f_g`. Route the balance through one pool with source capacity `F − Σ f_g` and per-group residual caps `n_g − f_g`. A negative balance rules out the proposal. Otherwise, attaining `F` saturates every dedicated arc, proving feasibility. Conversely any allocation meeting all floors can fill these arcs. The optimal rate must be attained by at least one group. Binary search its possible numerators for each distinct group size. This costs at most a logarithmic number of flow tests per distinct size and uses exact integer ceilings even for almost identical ratios.

Each booking references the input option by index. `served_by_cohort` and `occupied` align with the input arrays. Group statistics are ordered by first occurrence of the group ID. `without_option` counts people with no eligible positive-capacity session. `denied_by_competition()` counts the remaining unmet demand. One entirely excluded group can force the best floor to zero. This objective does not rank the next-worst group or resolve all ties. Check outcomes for alternative group definitions and document any tie-breaking before assigning real appointments.

Total demand and each slot supply are limited to 2,147,483,647 people. A cohort has positive population. A slot has nonnegative capacity and positive duration. The limits keep integer products and summed person-seconds in signed 64-bit range. The flow solver uses binary64 and integral capacities with zero residual tolerance. A conservative bound rejects networks where the number of flow vertices times the largest option cost exceeds `2^50`. The reported time is recomputed from whole bookings.

### Three disruption decisions

Supply complete alternative option lists under the same population, sessions and capacities. Probabilities must be positive and sum to one within `10⁻¹²`. Correlated interruptions belong in the same scenario. Remove an entire session by deleting its options. For partial capacity reductions, split the session into fixed blocks with separate eligibility edges before comparing scenarios.

1. **Keep reference bookings.** Use the selected reference scenario's optimized booking list, defaulting to scenario zero. Count a booking as retained when its cohort and slot remain feasible. No backfilling occurs. Equal-cost reference allocations can differ in retention.
2. **Allow full rebooking.** Re-optimize for each realized network. This assumes enough notice to reassign people. Report best achievable service under each specified realization, with the selected objectives.
3. **Guarantee common bookings.** Intersect feasible pairs across all scenarios and solve once. The slots and people are fixed. Routes may adapt to the disruption. Each pair reserves the earliest of its latest permissible departures and the latest of its earliest returns. The two extremes can occur in different scenarios, so their combined cost is a conservative time envelope.

The third throughput cannot exceed the worst throughput under full rebooking. Conservative common booking and retention of a reference plan can order either way. Neither expected retention nor the common plan solves a general two-stage stochastic optimization with switching costs. Scenarios describe exogenous network states known before travel. En-route failures, evacuation dynamics and cascading infrastructure outages need explicit additional models.

## Method choices and research directions

| Approach | What to use it for |
| --- | --- |
| [Round-based routing, Delling, Pajor and Werneck (2012)](https://www.microsoft.com/en-us/research/publication/round-based-public-transit-routing/) | The rounds separate transfer count from arrival time. RAPTOR exploits common route patterns. This implementation instead scans each run per round and handles arbitrary directed walking links. |
| [Connection Scan Algorithm, Dibbelt and colleagues](https://arxiv.org/abs/1703.05997) | Sorted connections support fast earliest-arrival and profile queries. Its variants for delays point towards uncertainty-aware routing. |
| [T-REX, Sauer, Steil and Witt (ESA 2026)](https://drops.dagstuhl.de/entities/document/10.4230/LIPIcs.ESA.2026.9) | Trip-based routing with multi-level acceleration is relevant when many continental-scale queries justify preprocessing. Benchmark construction, updates, memory and query costs together. |
| [r5r and R5, Pereira and colleagues (2021)](https://findingspress.org/article/21262-r5r-rapid-realistic-routing-on-multimodal-transport-networks-with-r-5-in-r) | Multimodal time matrices and opportunity accessibility are useful city-scale baselines. Align calendar, travel modes, time windows and treatment of unreachable origins before comparing estimates. |
| [Healthcare access and bus travel variability in England, Chen and Botta (2025)](https://iopscience.iop.org/article/10.1088/2632-072X/ade587) | Time of day can affect spatial inequality estimates. Extend a single morning example across opening hours and population-specific time constraints. |
| [Optimal supply-demand allocation, Zhai and colleagues (2022)](https://www.geog.com.cn/EN/abstract/article/0375-5444/51625) | Shared service capacity changes the interpretation of accessibility. The policy choice here adds indivisible partial coverage and an optional minimum group rate. |
| [GFDRR guidance on public transport and floods](https://www.gfdrr.org/en/gfdrr-product/public-transport-and-flood-disruptions-cities) and [the World Bank's Kinshasa case study](https://documents1.worldbank.org/curated/en/807121608236985691/pdf/The-Impact-of-Flooding-on-Urban-Transit-and-Accessibility-A-Case-Study-of-Kinshasa.pdf) | Combine hazard maps, street access, altered routes, speeds and service frequencies with population data. Compute the resulting loss in access. A flood cell alone does not specify a closure or a probability. |

## Verification

From the repository root, with a C++20 compiler and CMake, run the portable checks offline.

```sh
work="$PWD/build/earth-next/access"
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$work/tmp" PYTHONPYCACHEPREFIX="$work/cache"
cmake -S domains/urban-science -B "$work/check" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/check" --target check_urban_journeys
ctest --test-dir "$work/check" -V -R '^check_urban_journeys$'
```

The [portable tests](tests/check_journeys.cpp) include missed connections by one second, simultaneous transfers, daily rollover, pickup restrictions, accessibility, overtaking, deadline censoring and one-way service. An independent search retains every reachable vertex-time-boarding state on small random networks, expanding all possible boarding and alighting pairs. The suite compares 16,000 forward and 16,000 reverse results, profiles and reconstructed route validity. In 150 small capacity cases it enumerates every individual assignment, including unserved choices, to check the maximum throughput, coverage floor and least cost. Another case distinguishes exact coverage fractions closer together than one binary64 spacing.

### Melbourne metropolitan rail

The optional [reference generator](tests/fixtures/melbourne.py) takes a local metropolitan rail `2.zip` from the [Victoria Department of Transport and Planning GTFS Schedule](https://opendata.transport.vic.gov.au/dataset/gtfs-schedule), licensed [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). It uses the repository's [GTFS format reader](../../../data/formats/gtfs.py) and Python's standard library. No feed or generated comparison data is included. With the repository's cached archive, continue in the same shell.

```sh
python3 domains/urban-science/journeys/tests/fixtures/melbourne.py \
  --feed data/cache/transit-feeds/melbourne/2.zip \
  --date 2026-12-02 --output "$work/melbourne.tsv" --stations "$work/stations.tsv"
URBAN_JOURNEYS_GTFS="$work/melbourne.tsv" \
  ctest --test-dir "$work/check" -V -R '^check_urban_journeys$'
```

The optional `--stations` output joins timetable indices to GTFS station IDs, latitude, longitude and names. The main file starts with station count, run count, transfer seconds and query count. Each run has a call count followed by that many rows of station index, arrival, departure, pickup and drop-off. Each query row gives the anchor index, reverse flag, clock, boarding cap and the expected times in station order. The file uses −1 for an unreachable result.

This is validation against an independently solved **published timetable**. The two solvers share input preprocessing. It cannot establish observed punctuality, actual transfer walking times or passenger behaviour. The generator selects active trips, orders calls, retains regular pickup and drop-off and combines explicit GTFS type 4 in-seat links into through runs. It aggregates platforms to their parent station and assumes **180 seconds per train change**. It excludes walking between stations, connecting buses, fares and station-specific accessibility. It rejects ambiguous through links, unsupported transfer rules and frequency-based feeds. New archives may change calendar coverage, schedules or station IDs. Use a date covered by the archive and record the checksum printed by the script.

The independent graph has a waiting node for every station departure instant and a vehicle node for each call. Waiting edges connect successive departures. A transfer joins an alighting event to the next departure after the change allowance. In-vehicle continuation costs zero boardings and entry onto a train costs one. A double-ended queue solves this 0–1 shortest-path problem on the event graph and on its transpose. Among events reachable under the boarding cap, take the earliest alighting or latest departure. This oracle does not use the C++ stop rounds.

| Reproducibility item | Reference run |
| --- | --- |
| Service day | Wednesday 2 December 2026 |
| SHA-256 of `2.zip` | `8073a432b5454a76370e47f1b5cab73ffc17cf62005888bd4f8ad1df5ed10a27` |
| Service | 2,987 trips, 1,129 in-seat links, 1,858 through runs, 49,736 calls and 225 stations |
| Independent graph | 92,724 event vertices and 186,099 arcs |
| Anchors | Box Hill, Craigieburn, Dandenong, Flinders Street, Footscray and Werribee |
| Query design | 07:45:00, 16:13:37 and 23:50:00, each in both directions at boarding caps 1 and 3 |
| Comparison | Exact agreement on 16,200 station results from 72 queries, including 6,696 unreachable cases |

For a 07:45 departure from Box Hill, including the origin, the reference schedule reaches 42 stations within one hour on at most one train. At most three boardings increase the count to 158. The comparison holds the service day and transfer assumptions fixed. A station count does not measure the population served or the number of available appointments.
