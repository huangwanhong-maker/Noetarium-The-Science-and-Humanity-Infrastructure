# Inflow forecasts and decisions before water arrives

Suppose a reservoir operator has to authorize a delivery fraction before seeing next month's inflow. A wet month could support the full request. A dry month could make that same commitment costly later in the season. How does using the last observed flow change that decision? And who receives less water?

This module separates three questions.

1. How well does a **probability distribution** predict the next volume?
2. Which **commitment** minimizes a stated loss when that volume is still unknown?
3. What **service** do users and downstream flows actually receive in a chronological replay?

The [Merced River example](merced.md) evaluates all three using a fixed training period and 15 later years. An improvement in forecast score can accompany more months with some rationing. Use [water security](../water_security.md) for cyclic design, full requests and fixed storage-trigger rules.

Link `hydrology::inflow` with C++20. The library reuses the [reservoir and service definitions](../include/hydrology/water_security.hpp). The example driver is optional.

## Seasonal forecasts

[forecast.hpp](include/hydrology/inflow/forecast.hpp) models a regular sequence of **volumes**. Convert rates using the actual duration of each period before fitting. Lay out the sequence in consecutive complete cycles, starting at phase zero.

```cpp
#include <hydrology/inflow/forecast.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace hydrology::inflow;
  // Four cycles. The first phase tends to have much less flow.
  const std::array<double, 8> training{1,100, 2,80, 3,90, 4,60};
  auto model = fit(training, 2, 2, 1.);
  const auto& branches = model.forecast(0, training.back());
  // Only after issuing the forecast do we observe the next 2.5 m³.
  auto result = score(branches, 2.5);
  auto band = interval(branches, 2.5, .8);
  std::cout << result.mean_m3 << " m³, CRPS " << result.crps_m3 << " m³\n";
  std::cout << band.lower_m3 << " to " << band.upper_m3 << " m³\n";
}
```

There are two phases, two previous-flow regimes and a shrinkage weight equivalent to one prior observation. The last volume, 60, belongs to the lower regime of phase 1. Of the three observed seam transitions, only the one from 80 to 3 also has a lower-regime predecessor. The resulting weights on 2, 3 and 4 are 1/6, 2/3 and 1/6. They give a mean of 3 m³.

### Learning the transition law

`fit(training, periods, classes, prior)` computes empirical inverse-CDF cuts for each phase independently. For $K$ regimes and $n$ cycles, the $j$th cut uses sorted rank $\lceil jn/K\rceil$ from one. A tie stays in the lower interval. In phase $t$ the state is the class of the **previous** period's flow under that period's cuts. A branch stores the inflow, its probability and the next state obtained by classifying the inflow under the current phase's cuts.

The first observation lacks a predecessor and contributes only to the phase thresholds. The last cycle never wraps back to the first. Thus there are $n-1$ transitions into phase zero and $n$ into every other phase. Within a given phase let $N$ count all available transitions and $n_k$ those from state $k$. For prior size $a$, transition $i$ receives mass

$$
p_i = \frac{1\{\text{origin}_i=k\} + a/N}{n_k+a}.
$$

An empty regime uses the phase marginal even when $a=0$. One regime yields the seasonal climatology on the same eligible records. The model represents a first-order Markov process whose outcomes are empirical volumes. It samples individual transitions. A member index does not specify a historical trajectory through the remainder of the season.

A custom `Seasonal(cuts, rows)` accepts separately fitted branch laws. `cuts[t]` is sorted. `rows[t][k]` must be a distribution for phase `t` given previous state `k`. Every branch's `next` must match the class of its own volume. The constructor validates these invariants. Use `regime(t, volume)` to classify a phase-`t` observation and `previous(t, volume)` to classify the observation immediately before phase `t`.

### Verification before optimization

- `score(forecast, observed)` returns the forecast mean and continuous ranked probability score (CRPS). Integrate the squared gap between the forecast CDF and the step at the observed inflow. The result has units of volume, lower is better, and a single point forecast gives absolute error.
- `interval(forecast, observed, nominal)` takes the central interval from weighted inverse CDFs. For nominal coverage $1-\alpha$, record endpoints $l,u$, actual inclusive model mass, the coverage indicator and interval score $(u-l)+(2/\alpha)\max(l-y,y-u,0)$. Discrete atoms can make model mass exceed nominal coverage. A small relative tolerance resolves floating-point ties at cumulative probabilities. Check coverage on held-out data separately.
- Both scoring rules are described by [Gneiting and Raftery](https://sites.stat.washington.edu/raftery/Research/PDF/Gneiting2007jasa.pdf). The public replay verifies CRPS by the separate energy identity $E|X-y|-E|X-X'|/2$ with independent draws from the same discrete forecast.

## An action before inflow, a delivery after inflow

[operation.hpp](include/hydrology/inflow/operation.hpp) uses the following timing.

1. Observe storage, phase and the preceding volume. Use `Policy::choose` to authorize a fraction of delivered demand.
2. Observe the actual inflow. `allocate` adds it to storage, evaporates up to the prescribed loss and gives the downstream target first claim on the remainder.
3. Protect the supply reserve. Cap gross withdrawals at the outlet limit. Apply leakage on the supply route. Actual delivery cannot exceed the authorized fraction times demand. The reserve can still be used for evaporation and environmental release.
4. Spill the balance above active capacity and carry forward physical storage. A full request with no rationing recovers the standard [reservoir simulation](../water_security.md#simulating-operations).

```cpp
#include <hydrology/inflow/operation.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace hydrology::inflow;
  // Two phases. The first inflow is 0 or 2 m³, the next is always zero.
  Seasonal model({{}, {}}, {{Forecast{{0,.5,0}, {2,.5,0}}},
                            {Forecast{{0,1.,0}}}});
  Reservoir plant{3, 1};
  std::vector<Needs> needs{{1}, {1}};
  std::vector<double> actions{0, 1./6, 1./3, .5, 2./3, 5./6, 1};
  Policy expected(plant, model, needs, actions, 18);
  Policy upper(plant, model, needs, actions, 18, {}, {1., .5});
  for (const auto* policy : {&expected, &upper}) {
    auto choice = policy->choose(0, 1, 0);
    auto run = replay(*policy, 0, std::array{0., 0.});
    std::cout << choice.fraction << " authorized, loss " << choice.value
              << ", preview " << choice.preview << ", realized " << run.loss << '\n';
  }
}
```

For first commitment $a$ the dry outcome costs $(1-a)^2+a^2$. The wet outcome costs $(1-a)^2$. Expected loss is minimized at $a=2/3$, with value $1/3$. If the operator knew this month's inflow before authorizing the fraction, different actions on the two branches would give expected loss $1/4$. Under the mean of the worst half of the outcomes, the optimal common fraction is $1/2$.

### Objective and risk

`Needs` specifies user demand, downstream target and potential evaporation for each phase in m³. For a nonnegative target $d$ and credited amount $u$, define $h(d,u)=(\max(d-u,0)/d)^2$ for $d>0$ and zero otherwise. Each period charges

$$
L = h(d,u)+w_e h(e,r),
$$

where $e$ is the downstream target and $r$ its release. `Criteria{downstream_weight, terminal_target_m3, terminal_weight}` sets $w_e$, an end-of-cycle storage target $s_*$ and weight $w_s$. The terminal charge is $w_s h(s_*,s_{end})$. It is a soft penalty. Weights express preferences about fractional deficits. They have no built-in monetary or ecological interpretation.

`Risk{mix, tail_mass}` combines mean loss and the mean over the worst probability mass $b$. A value of `tail_mass=.15` uses the worst 15% of probability. With $\lambda$ equal to `mix`,

$$
\rho(X)=(1-\lambda)E[X]+\lambda\min_z\left\{z+\frac{E[(X-z)_+]}{b}\right\}.
$$

`risk_value` sorts losses from largest down and includes only the required part of a boundary atom. This matters when a single dry branch carries more than the entire tail mass. The [general-distribution formulation of conditional value at risk](https://www.sciencedirect.com/science/article/abs/pii/S0378426602002716) gives the equivalent minimization used in the independent tests.

### Bellman recursion and the cost of acting early

For phase $t$, storage $s$, previous regime $k$, authorized fraction $a$ and possible inflow $q_i$, compute the physical successor $s'_i$ and observed regime $k'_i$. Let $X_i(a)=L_i(a)+V_{t+1}(s'_i,k'_i)$. The recursion is

$$
V_t(s,k)=\min_a\rho_{t,k}\big(X_i(a)\big).
$$

The same fraction must apply to every yet-unknown branch. `Decision::preview` moves the minimum inside the risk operator, $\rho_{t,k}(\min_a X_i(a))$. The gap `value - preview` measures the conditional benefit of seeing just this inflow early, using the same continuation values. Summing those gaps across dates does not give the value of a complete forecast system. Conditional risk is **nested at each decision**. Applying a single tail operator to all end-of-year realized losses describes a different preference.

- The policy evaluates a finite set of actions at uniformly spaced storage nodes. Exact ties favor the larger permitted fraction. Only the next value surface is linearly interpolated. Terminal loss is evaluated analytically. At replay time the controller reoptimizes at the actual storage and never rounds the physical ledger to a node.
- With $T$ phases, $K$ regimes, $G$ nodes, $A$ actions and at most $N$ branches per state, the expected-loss backward pass is $O(T K G A N)$. Tail sorting can add a $\log N$ factor. The value table occupies $O(T K G)$ numbers. Check sensitivity to both action resolution and storage spacing.
- `replay(policy, previous_m3, observed)` starts at phase zero. The boundary charge repeats after every complete cycle. Water carries over. The one-cycle policy is reused without retraining, an approximation to a longer-horizon problem. `Trial::loss` sums realized stage and boundary penalties. Inspect `supply` and `environment` separately for shortage episodes and reliability.
- Require finite nonnegative volumes, complete cycles, strictly positive capacity and a nonempty action set in [0,1]. Missing predictors need explicit preprocessing. The API has no timestamps and cannot detect a calendar shift. The model does not resolve within-period flooding, travel times, lake area feedbacks, water quality or legal priorities.

## Further methods and verification

[Classical reservoir dynamic programming](https://doi.org/10.1029/WR020i011p01499) uses hydrological information states to revisit decisions after each observation. [Risk-averse multistage water allocation](https://doi.org/10.1287/ijoc.2015.0684) and [recent stochastic dual dynamic programming methods](https://doi.org/10.1137/23M1575093) address larger coupled systems. Their decomposition assumptions merit particular scrutiny with discrete commitments or nonconvex physics.

[Multi-timescale forecast policies](https://doi.org/10.1029/2023WR036724), [concurrent input selection and policy optimization](https://doi.org/10.1029/2025WR042670) and [2026 research on operational sensitivity](https://doi.org/10.1029/2025WR041515) motivate comparing information sets, operating objectives and horizon assumptions separately. A basin with observed snow, soil moisture, storage or ensemble weather forecasts could condition on richer states. Retrospective tests would then need the values and revisions available at each issue time.

The [offline tests](tests/check_inflow.cpp) include the analytic decision above, tail bounds from minimization, ties, forecast calibration quantities, a full-request ledger comparison and future-inflow perturbations. The [field replay](merced.md) checks each held-out action against a separate NumPy dynamic program.
