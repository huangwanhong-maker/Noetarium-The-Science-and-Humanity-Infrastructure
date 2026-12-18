# Reliability at an interchange

Which scheduled connections survived a disruption? How many riders could actually board? Would holding a departure help after accounting for those already aboard? These are three different questions. The [Utrecht example](utrecht.md) uses Dutch train records to answer the first and explicit passenger scenarios for the other two. A one-minute hold looks beneficial at one boarding capacity and costly at another.

Link the header-only C++20 target `urban::reliability`. All times are finite, nonnegative seconds from the same origin. Use a monotone service clock, retaining next-day calls beyond 86,400 and converting civil times to elapsed seconds across clock changes. Choose one stop and one set of mutually substitutable onward services per analysis. Use [journeys](../journeys/README.md) for route eligibility and itinerary planning.

## Waiting with limited capacity

```cpp
#include <urban/reliability/queue.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace urban::reliability;
  // Sixty passengers arriving continuously over one minute.
  const std::array arrivals{Demand{0, 0, 60, 60}};
  const std::array trains{Vehicle{1, 45, 30}, Vehicle{2, 90, 20}};
  const Queue q = board(arrivals, trains, 120);
  auto d = summarize(q, 65, .9);
  std::cout << d.boarded << ' ' << d.mean << ' ' << d.quantile << ' '
            << d.expected_shortfall << '\n'; // 50 42.5 64 67
  std::cout << d.above_lower << ' ' << d.above_upper << '\n';
  // 5/60 to 10/60 will ultimately wait more than 65 seconds.
}
```

[`queue.hpp`](include/urban/reliability/queue.hpp) sweeps the clock at every change in arrival rate, instantaneous group arrival and boarding opportunity. Each `Demand{group, first, last, people}` contributes a uniform density on its interval, or a point mass when the endpoints coincide. Split a measured arrival curve into windows. Overlapping streams add. `Vehicle{run, time, seats}` gives available places at this stop, including standing room if appropriate. Use positive infinity for unlimited boarding. Fractional masses and capacities have a fluid interpretation.

- All passengers ready at the departure instant may board. Earlier readiness takes priority. Simultaneous demand shares capacity proportionally. Simultaneous departures use increasing run ID. Every run must have a unique nonnegative ID.
- Between consecutive event times every active group has a constant rate. A departure that can clear fraction $f$ of the oldest remaining interval serves its earliest fraction $f$. The emitted `Wait` measures retain group, run, interval of wait and passenger mass. Each `Load` records the queue before boarding, those served and those left. Summing `left` across departures counts repeated denials.
- Supply the full arrival window through `end`. Later departures are ignored. An empty `Wait::run` marks a passenger still waiting after all departures through `end`. Arrivals outside the horizon are rejected. Include any initial queue explicitly.
- `summarize(q, threshold, probability, group)` accepts an optional group. It inverts the mixed waiting-time CDF, including atoms. If $q_p$ is the left quantile, the mean of the longest fraction $1-p$ is $q_p + E[(W-q_p)_+]/(1-p)$. This includes just the required share of a tied mass, following [Rockafellar and Uryasev](https://sites.math.washington.edu/~rtr/papers/rtr187-CVaR2.pdf). A group with no arrivals has zero totals and undefined averages, quantiles and fractions (NaN).

The mean, person-seconds and tail statistics describe elapsed waiting through the cutoff. Report the number still waiting alongside them. For eventual delay strictly above a threshold, the lower bound includes all served passengers above it, plus anyone still waiting who has already reached it. The upper bound adds all other unserved passengers. The bounds assume continued waiting beyond the last instant and leave subsequent service unrestricted. Abandonment, diversion, in-vehicle delay and costs of missing the last service require separate assumptions.

With uniform arrivals and unlimited capacity this reproduces the headway integral used by `urban::transit` whenever every passenger can board within the horizon. The [TCRP guide on archived location and passenger data](https://www.trb.org/publications/tcrp/tcrp_rpt_113.pdf) describes service measurement. [Research on denied boarding](https://www.sciencedirect.com/science/article/pii/S0965856421000355) gives reason to report repeated exposure to crowding separately from mean wait.

## Clock uncertainty and missed connections

[`connections.hpp`](include/urban/reliability/connections.hpp) separates timing from seating. `opportunity(ready, service, end)` takes a closed readiness interval $[a,b]$ and a sequence of `Window{{L,U}, required}`. Each departure may occur anywhere in its interval. An optional one may also be cancelled. Times vary independently within the given bounds. Board at equality. The first reachable departure ends the wait. Otherwise the horizon $H$ ends observation.

- A service is possible if some $U\ge a$ and $L\le H$ for the same departure. It is certain if a compulsory departure has $L\ge b$ and $U\le H$.
- For the smallest elapsed wait, minimize $H-b$ and $\max(0,L-b)$ over feasible departures.
- For the largest wait at fixed readiness $r$, every departure with $L<r$ can leave before the passenger arrives. A departure with $U>H$ can leave after the horizon. Of the remaining compulsory departures take the smallest $U$ or use $H$ if none remain. Subtract $r$. The result decreases between lower endpoints, then can jump just after one. A descending sweep considers the right limit at each distinct $L$ in $[a,b)$ and the value at $a$. The bound can be a supremum. For readiness between 0 and 4 with service at 1 and 8 the worst wait approaches 7 just after 1.

This takes $O(m\log m)$ for $m$ departures. Correlated clock errors, enforced ordering or shared disruptions can narrow the admissible set. Individual worst cases need not occur together. A timestamp interval is a sensitivity assumption without an assigned probability.

An `Interchange` receives operated `Feeder{scheduled, observed, walk, people, group}` arrivals and `Outbound{run, scheduled, observed, seats}` departures. Set the observed departure to `std::nullopt` for a known cancellation. Resolve unknown records before analysis. `diagnose(radius)` returns one optional intent per feeder in input order. The target is the first scheduled train by the cutoff reachable with the declared walk, including cancelled trips and breaking ties by run ID. A missing intent means no planned connection in the supplied timetable. The `met` flag uses represented clocks and ignores capacity. The two `Opportunity` records apply independent symmetric errors of the given radius to the intended train and to the set of alternatives. Readiness is conditioned on arrival at or after the origin and completion of the walk by the cutoff.

## Holding and regret

```cpp
#include <urban/reliability/policy.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace urban::reliability;
  const std::array feeds{Feeder{20, 29, 10, 10, 1}};
  const std::array trains{Outbound{1, 35, 35, 30}, Outbound{2, 120, 120, 30}};
  const std::array local{Demand{0, 10, 10, 2}};
  Interchange stop(feeds, trains, 150);
  auto intent = stop.diagnose(2).front().value();
  std::cout << intent.met << ' ' << intent.target_range.possible << '\n'; // 0 1

  std::vector<Burden> costs;
  for (double cap : {0., 5.}) {
    const Replay r = stop.replay(local, Policy{cap, 20});
    costs.push_back({summarize(r.queue, 60).person_seconds, r.vehicle_seconds});
  }
  const std::array scenarios{costs};
  auto choice = minimax(scenarios, {50, 250});
  std::cout << choice.policy << ' ' << choice.regrets[1].worst << ' '
            << choice.regrets[1].optimal[0].value().high << '\n'; // 1 198 200.5
}
```

The ten connecting riders are ready at 39. A four-second hold saves them 810 person-seconds. Two local passengers each lose four seconds. The hold breaks even at $802/4=200.5$ equivalents of through passengers. For the stated uncertainty range, the worst extra cost of holding against the best choice at each load is 198 person-seconds.

`Policy{cap, spacing}` runs a fixed, single-decision rule. Write $t_i$ for recorded departures in clock order. Propagation from a previous hold first sets the earliest release

$$r_i=\max(t_i, d_{i-1}+\min(\mathrm{spacing},t_i-t_{i-1})),\qquad r_1=t_1.$$

At $r_i$, consider intended groups already at the interchange, still walking and ready no later than $t_i+\mathrm{cap}$. Delay until the last such group is ready, or leave at $r_i$. An arrival during this extra hold cannot extend it. By induction the preceding hold cannot propagate more than the cap. The spacing rule preserves short observed gaps and absorbs delay in longer ones. Boarding is evaluated separately under FIFO. The hold reserves no seats. A group may board a different eligible train.

The rule conditions on a fixed operated service list, known arrival reports at decision time and deterministic walks. It omits announcement lags, upstream changes under dispatch, crew, signalling, track and downstream connections. Charge added vehicle delay for **all** supplied departures including spillover beyond the cutoff. Compare scenarios on a common horizon and report terminal queues so delaying service beyond observation cannot hide a consequent loss.

[`policy.hpp`](include/urban/reliability/policy.hpp) compares a rectangular array of `Burden{passenger_seconds, vehicle_seconds}`. Rows are scenarios and columns are the same policies. Each entry must use a common scale such as totals over the same dates. Under a through-load weight $w$, cost is $C_p=A_p+wB_p$. The excess cost against the best policy in that scenario is $\max_j(C_p-C_j)$. Each difference is affine in $w$, so the worst regret across a closed interval occurs at an endpoint. `minimax` computes that value and a witnessing scenario, weight and competitor for every policy. It also intersects the linear inequalities $C_p\le C_j$ to give every interval of optimality, empty when the policy is never optimal. Ties for the smallest worst regret go to the first column. The comparison covers only the supplied alternatives and scenario set. See [minmax regret under uncertainty](https://www.sciencedirect.com/science/article/pii/S0167637700000250).

Use `paired(candidate, comparator, block, repetitions, seed, level)` on consecutive daily costs **after** policy selection. Negative means favor the candidate. The function resamples paired differences in independent circular blocks, truncating the last block to length $r=n\bmod b$. If $V_k$ is the population variance of the $n$ overlapping circular sums of length $k$, the conditional variance of the resampled mean is

$$\frac{\lfloor n/b\rfloor V_b+V_r}{n^2}.$$

The reported standard error uses this exact identity. The equal-tailed percentile limits use simulated ordered means. The [circular block bootstrap description in Appendix B.3 of Romano and Wolf](https://www.ssc.wisc.edu/~bhansen/718/RomanoWolf2005.pdf) motivates retaining dependence. The series must have no missing periods and be plausibly stationary over the chosen window. Wraparound, short windows and rare shocks can dominate. Compare several block lengths and inspect individual days.

## Evidence and extensions

[Daganzo and Anderson](https://its.berkeley.edu/publications/coordinating-transit-transfers-real-time) study dynamic transfer coordination. A [review of real-time synchronisation](https://www.tandfonline.com/doi/full/10.1080/01441647.2022.2035014) discusses holding and other control measures. A [2025 data-driven study](https://www.sciencedirect.com/science/article/pii/S2352146524003892) combines holding with speed changes and skipped stops. Recent work explores [network control with overtaking and transfers](https://www.sciencedirect.com/science/article/pii/S0191261526000147) and [bilevel timetabling at origins and interchanges](https://www.sciencedirect.com/science/article/pii/S0968090X26001889). Those approaches address interactions outside this fixed-order interchange. Applying a proposal would require independently measured walking times, vehicle loads, feasible dwell changes and network effects.

[Offline tests](tests/check_reliability.cpp) compare timetable integrals, 500 integer queues, 9,000 interval configurations, regret profiles and a fully enumerated circular bootstrap. The [public record exercise](utrecht.md) adds an independent Python oracle, later-calendar evaluation and sensitivity to time rounding.
