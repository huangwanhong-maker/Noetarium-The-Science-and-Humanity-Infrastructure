# Bike-sharing reliability and redistribution

An empty station prevents pickups. A full station prevents returns. Either can look well stocked at the next report. The [Dublin example](dublin.md) shows how to estimate availability between reports, test forecasts on a later week, and compare the redistribution that minimizes total denials with one that improves service at the least reliable station.

Link the header-only C++20 target `urban::bikeshare`. [Journeys](../journeys/README.md) models scheduled transport, and [services](../services/README.md) studies competition for destinations. This module follows a changing inventory at each station. It can analyze stations individually or share a limited relocation budget across them.

| Header | What it computes |
|---|---|
| [`station.hpp`](include/urban/bikeshare/station.hpp) | The transition matrix, terminal stock, expected empty and full time, probability of any denial, joint moments of lost pickups and returns for **every** possible initial stock |
| [`snapshots.hpp`](include/urban/bikeshare/snapshots.hpp) | Posterior weights on candidate pickup and return rates, predictive count distributions, one-step holdout scores and service forecasts under parameter uncertainty |
| [`shortage.hpp`](include/urban/bikeshare/shortage.hpp) | The probability distribution of total denials up to a specified count, with tail probability, overflow mean contribution and expected shortfall |
| [`planning.hpp`](include/urban/bikeshare/planning.hpp) | Exact stock targets under fleet conservation, total transfers, station handling limits, scenario costs and minimum service requirements |

## Service over a changing morning

Times are hours. A pickup removes a bike. A return adds a bike. Capacity is the number of usable docks. Hold it fixed during a forecast. Define rates of attempted requests in each direction, including those that cannot be served.

```cpp
#include <urban/bikeshare/shortage.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace urban::bikeshare;
  std::array day{period(.5,{8,1}), period(1,{3,6},.3,3)};
  auto curve=forecast(8,day);
  auto r=curve.start.at(4);
  std::cout << r.stock << ' ' << r.empty_hours << ' ' << r.full_hours << '\n'
            << r.lost_pickups << ' ' << r.lost_returns << ' '
            << r.any_denial << ' ' << r.variance() << '\n';
  auto loss=shortage(8,4,day,20);
  if (auto tail=loss.expected_shortfall(.95)) std::cout << *tail << '\n';
  auto law=transition(8,day[0])*transition(8,day[1]);
  std::cout << law(4,0) << ' ' << law(4,8) << '\n';
}
```

With four bikes at the start the expected closing stock is 4.351. The probability of at least one denial is 0.606, although the endpoint is empty only about 7.9% of the time. The expected numbers of blocked pickups and returns are 1.325 and 0.475.

Each `period(hours, rates, share, size)` places fraction `share` of **individual** requests in simultaneous groups of `size`. In the second period above, pickup groups of three arrive at rate $3\times0.3/3=0.3$ per hour alongside 2.1 single pickups per hour. The attempt rate stays at three bikes per hour. For custom group-size distributions use `Period{hours, vector<Batch>}`, where each `Batch::per_hour` is the Poisson arrival intensity of groups. Opposite directions have independent streams. Serve as many members as possible immediately, with the remainder counted as individual denials. A group requiring all its bikes together would need a different event rule.

### Transient model and verification

With only singles this is a finite birth–death process. For interior stock $i$ the transitions to $i-1$ and $i+1$ have rates $\lambda_P$ and $\lambda_R$. At the boundaries an attempted pickup or return may leave the state unchanged. Counting such events is essential. Concentrating only on the state generator would discard these losses. [Raviv and Kolka (2013)](https://doi.org/10.1080/0740817X.2013.770186) develop inventory optimization for bike-sharing stations. A [December 2026 preprint by Peri, Chiariotti and Zanella](https://arxiv.org/abs/2612.28605) studies demand bursts. The group-size perturbation here is a declared stress test. Inference from snapshots currently fits singles.

For an independent stream of events with known rates, condition on the number of events in a period. The resulting discrete transition matrix $P$ includes rejected attempts. The continuous-time transition law is

$$
 T(t)=e^{-\Lambda t}\sum_{k=0}^\infty\frac{(\Lambda t)^k}{k!}P^k.
$$

`transition` stores starting stocks in rows. Multiply in chronological order. For the [uniformization method](https://www.sciencedirect.com/science/article/pii/S0166531617301451), the implementation scales intervals to Poisson means no larger than 32, extends the summation to include rare transitions, normalizes rows against rounding and squares back. There is no time-step simulation error. Very small endpoint probabilities can underflow to zero.

`forecast` propagates a different quantity backwards, the expected rewards for every starting stock before each period. It slices long periods, with a null stream at very small rates to stabilize occupation time. Given an event producing losses $a,b$ and next state $j$, the first pickup moment after adding the event is $a+m_P(j)$. The second pickup moment and cross moment become

$$
 M_{PP}(j)+2a\,m_P(j)+a^2,\qquad
 M_{PR}(j)+a\,m_R(j)+b\,m_P(j)+ab.
$$

The return moment follows the same rule. For any denial in the interval, the conditional probability is one if $a+b>0$, otherwise the future probability. The empty-time recursion adds $1/\Lambda$ in state zero per uniformization step. Its Poisson average solves the integrated occupation equation. Full time uses the other endpoint. When there are no events the elapsed time simply accrues in the current state.

Check the expectation of closing stock against opening stock plus served returns minus served pickups. The **variance of total denials** includes twice the pickup–return covariance. `mixture` combines raw first and second moments across histories with a common capacity and duration. Averaging variances alone would lose the contribution from differences between scenario means.

### How severe can a bad morning be?

`shortage(capacity, initial, periods, K)` propagates the joint law of stock and the capped running count $\min(L,K)$ forward. Each partially served group adds the number of unserved individuals to $L$, combining pickups and returns. Entries `mass[0]` through `mass[K-1]` give the individual probabilities and `mass[K]` gives $P(L\ge K)$. A separate accumulator tracks $E[(L-K)_+]$. Thus `mean()` recovers the full expectation even if the cap is small. The alternative `shortage(belief, initial, hours, K, share, group_size)` mixes the count laws under a rate posterior.

At confidence level $\alpha$, `expected_shortfall` reports the mean denial count over the worst $1-\alpha$ fraction of outcomes. It allocates a proportional part of the cutoff count’s mass, important for discrete outcomes. If the entire requested tail lies strictly inside the unresolved top bin, the function returns `std::nullopt`. Increase $K$ to resolve it. The definition follows [Rockafellar and Uryasev (2002)](https://sites.math.washington.edu/~rtr/papers/rtr187-CVaR2.pdf). Working storage grows as $(C+1)(K+1)$, so choose a threshold relevant to the decision.

## Snapshot inference

An unchanged count can hide multiple trips. A station that stays empty may face further unmet demand. Estimating demand by signed stock differences alone misses both effects, related to the [censoring problem in bike sharing](https://www.sciencedirect.com/science/article/pii/S0377221719301419).

```cpp
#include <urban/bikeshare/snapshots.hpp>
#include <iostream>

int main() {
  using namespace urban::bikeshare;
  std::vector<Observation> train{{4,3,.25},{3,2,.25},{2,2,.25},{2,3,.25}};
  std::vector<Hypothesis> prior{{{2,2},2},{{5,1},1},{{1,5},1}};
  auto b=calibrate(6,train,prior,.1);
  auto law=predictive(b,.25);
  std::vector<Observation> later{{3,1,.25},{1,1,.25}};
  auto s=score(law,later);
  auto risk=service(b,2,.4,3).start.at(3);
  std::cout << b.mean.pickups << ' ' << b.mean.returns << '\n'
            << s.ranked << ' ' << s.persistence_ranked << '\n'
            << risk.lost() << ' ' << risk.variance() << '\n';
}
```

The toy posterior averages 2.539 pickups and 1.928 returns per hour. On the two later counts the ranked score is 0.123 versus 0.167 for persistence. The two-row example illustrates the calculation. Use a longer later sample to assess performance.

`Observation` is [Tyche’s panel observation](../../../foundations/tyche/processes/include/tyche/processes/panel_markov.hpp). Give the starting count, ending count, positive duration and optionally a positive frequency weight. This is a conditional likelihood given observed starts, following [Kalbfleisch and Lawless (1985)](https://doi.org/10.1080/01621459.1985.10478195). A constant pair of rates applies across a sample. Split by period or day type if the application requires different rates. Do not duplicate overlapping intervals as independent evidence.

For capacity $C$ and hypothesis $h$, the row likelihood for a reported transition $i\to j$ is

$$
 e^{-\eta t} T_h(t)_{ij} + \frac{1-e^{-\eta t}}{C+1}.
$$

The optional $\eta\ge0$ specifies contamination per hour, default zero. The extra component permits an unexpected terminal stock with uniform probability. This is a reporting-interval mixture. It need not be consistent across different sampling grids and it cannot determine whether a particular change was caused by a truck. `calibrate` multiplies these likelihoods by finite positive prior masses, normalizes in log space and returns the posterior, log evidence and inverse concentration $1/\sum_h p_h^2$. Noninteger weights give a power likelihood. Check for concentration at the rate grid’s edges and repeat under alternative prior choices. A narrow discrete posterior can reflect coarse spacing or model misspecification.

- `predictive` averages endpoint transition laws including the nuisance component. `score` checks one horizon at a time. Supply its matching transition matrix and rows of that duration. It reports mean negative log probability, two boundary Brier scores, and the ranked probability score divided by $C$. The latter averages squared CDF error at integer thresholds $0,\ldots,C-1$. For predicting no stock change it reduces to absolute count error divided by capacity. A zero probability on the observed count gives infinite log loss. See [Gneiting and Raftery (2007)](https://sites.stat.washington.edu/raftery/Research/PDF/Gneiting2007jasa.pdf).
- `service` averages forecasts under posterior masses using one candidate rate pair throughout the horizon. The reporting nuisance is excluded. A nonzero batch share is a perturbation with the same expected attempted demand.
- Snapshot inference requires credible assumptions about recording times, reporting latency and capacity. Follow [GBFS station status semantics](https://github.com/MobilityData/gbfs/blob/master/gbfs.md#station_statusjson). Check availability flags and unusable bikes or docks, retain timestamps and report excluded periods. Correlated bursts, strategic operator moves and state-dependent reports can all distort inferred rates. Validate on a later period using observed endpoint counts. Counting actual denied customers requires additional information.

## Fleet-conserving stock targets

The same target must operate across all supplied demand scenarios. This example compares expected losses with a worst-station service objective. The initial stock totals ten bikes. The first station can change by at most three even though the system may transfer four.

```cpp
#include <urban/bikeshare/planning.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace urban::bikeshare;
  auto site=[](std::size_t initial, Rates rates) {
    return Station{initial,{forecast(8,std::array{period(1,rates)}),
                            forecast(8,std::array{period(1,rates,.5)})}};
  };
  std::array stations{site(8,{1,5}),site(1,{6,1}),site(1,{4,2})};
  stations[0].change_limit=3;
  Series probabilities{.7,.3};
  for (auto goal:{Goal::least_loss,Goal::max_min}) {
    auto result=rebalance(stations,probabilities,{4,goal,.2});
    if (!result.plan) {
      std::cout << "Best feasible fill " << result.attainable_fill << '\n';
      continue;
    }
    auto& p=*result.plan;
    std::cout << p.expected_cost << ' ' << p.minimum_fill << ' ' << p.moved;
    for (auto stock:p.targets) std::cout << ' ' << stock;
    std::cout << '\n';
  }
}
```

The expected-loss solution targets 5, 4 and 1 bikes, with minimum fill 44.6%. The max-min solution targets 5, 3 and 2 bikes, raising the minimum to 54.1% at a cost of about 0.044 more expected denials.

For each station, scenario and direction define **fill** as one minus expected lost requests divided by expected attempted requests. Zero demand imposes no restriction. This is a ratio of two expectations. It differs from the chance that no rider is denied. The minimum covers every station, every scenario, including zero-mass stress cases, and both directions. A service floor protects places with small expected volumes. It does not establish demographic equity. Exposure by group or the availability of nearby alternatives would require further data.

`Goal::least_loss` minimizes expected denials times station priorities after normalizing the supplied nonnegative scenario masses. An optional `Policy::minimum_fill` is a hard constraint. `Goal::max_min` first maximizes the minimum service fraction, then chooses a least-cost solution at that level. An impossible floor returns `plan == std::nullopt` and the achievable floor. Equal costs prefer fewer transfers. `Plan::scenarios` reports unweighted directional losses and the expected number of stations with any denial. Summing station probabilities for this expectation needs no assumption of independent stations.

**Algorithm.** At each station enumerate each target within capacity and its handling limit. The dynamic program indexes the total number added and total removed, each bounded by the movement budget. Accept only final states where additions equal removals. A first pass propagates the largest minimum service fraction to each state. A second pass minimizes cost subject to the chosen floor. The two passes matter because a later bottleneck can erase an earlier advantage in minimum service. With $N$ stations, transfer budget $B$ and at most $K$ allowed targets per station, time after computing the curves is $O(N(B+1)^2 K)$ and backtracking storage is $O(N(B+1)^2)$. Use moderate budgets.

Every station models an open system with exogenous demand. Conservation applies to the initial transfer, and the method permits any donor–receiver pairing. It does not route trucks or constrain labor, road access, subsequent rider diversions or the availability of bikes in transit. A zero `change_limit` models a station the crew cannot visit. [Schuijbroek, Hampshire and van Hoeve (2017)](https://www.sciencedirect.com/science/article/pii/S0377221716306658) couple service levels to routing. [Parada, Côté and Gendreau (2025)](https://www.cirrelt.ca/documentstravail/cirrelt-2025-02.pdf) distinguish target levels and redistribution routes. [Pedroza-Perez and colleagues (2026)](https://link.springer.com/article/10.1007/s10878-026-01460-1) consider route distance and uncertain unmet demand together.

## Verification and limits

[Native tests](tests/check_bikeshare.cpp) compare against a two-state chain, one-way compound Poisson sums, time subdivision, stock conservation, Tyche panel likelihoods and full enumeration of small stock allocations. The [Dublin reproduction](dublin.md) uses separate dense matrix exponentials, later forecasts and exhaustive enumeration of feasible allocations.

Use positive working capacities, finite rates and durations, and complete valid stock pairs. Incompatible curves, invalid scenario mass, unsupported observations and malformed transition rows trigger exceptions. A forecast period above one million expected group arrivals must be split. Exact finite-state calculations are intended for individual stations. Holding demand rates fixed over long horizons or extrapolating traffic under a new network layout needs separate validation.
