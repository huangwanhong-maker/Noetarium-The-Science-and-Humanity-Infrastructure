# From hazards to adaptation pathways

A project can protect the asset and still leave a neighbourhood without service. Keep the financial ledger, affected populations and time without service separately visible. Start with a common price year, vertical datum, time unit, population definition and counterfactual.

## Losses and service

[Exposure](include/climate_risk/exposure.hpp) supports two different inputs.

**Period loss tables.** Each `Loss{period, event, amount}` is a nonnegative contribution to one event in one zero-based year. Give `catalogue` the full number of equiprobable years, including years without a row. Group all parts of the same occurrence before applying the deductible and occurrence limit. Sum payments subject to the annual limit. A zero limit pays nothing. Retained loss is annual total minus payment. No premium, reinstatement or time value is included.

For annual totals $A_t$ and annual largest occurrences $M_t$, average annual loss is $\sum_t A_t/N$. Using $M_t$ instead omits smaller events in the same year. `annual_curve` and `occurrence_curve` rank the two series independently. Rank $k$ has return period $N/k$, with linear interpolation in log return period between ranks, using [Tyche](../../foundations/tyche/descriptive/include/tyche/descriptive/exceedance.hpp). `expected_shortfall(v, .01)` averages exactly the worst 1% by probability mass, splitting an observation at the boundary if necessary.

### Freetown example

The [World Bank and JBA Freetown assessment](https://datacatalog.worldbank.org/search/dataset/0066934/freetown-sierra-leone-flood-risk-assessment) supplies simulated losses over 10,000 catalogue years. The [input adapter](include/climate_risk/freetown.hpp) reads the published period loss CSVs and converts their one-based years. S1 partitions losses by occupancy and S2 by area. Use **one** partition at a time. Combining them counts the same damage twice.

| Quantity from S2 | Recomputed result |
|---|---:|
| Occurrences / years with positive loss | 1,775 / 1,715 |
| Average annual loss | $808,904.91 |
| Mean of the largest annual occurrences | $807,853.04 |
| 100-year annual aggregate | $13,576,143 |
| 100-year annual largest occurrence | $13,457,715 |
| Mean annual loss within the worst 1% of years | $41,203,367 |

The [checks](tests/check_exposure.cpp) compare the two partitions up to rounding, the published annual average, and ten integer ranks on each published exceedance curve. Fractional ranks depend on the interpolation rule. These figures describe this catalogue, with its own hazard, asset and vulnerability assumptions. They do not measure actual losses or project future losses. Derived from the Freetown Flood Risk Assessment by the World Bank and JBA Risk Management with Freetown City Council, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See the [registry](../../data/registry/freetown-flood-risk.json) for files and hashes.

**Annual maximum model.** When only a [peak distribution](hazards.md) is available, define a bounded response $L$ by strictly ordered level knots. It is linear within segments and constant beyond the endpoints. For positive protection shift $s$ the expected response is

$$
E[L(H-s)]=L(-\infty)+\int L'(x)\,\Pr(H>x+s)\,dx .
$$

This integrates the survival probability segment by segment with adaptive Gauss–Kronrod quadrature. Flat segments cost no evaluations. A response can decrease as well as increase. A peak model omits cumulative damage from repeated events. Where the service model depends on duration or restoration, compute year-specific service outcomes outside this approximation.

`Group` pairs replacement value and people with an elevation offset, a damage fraction in $[0,1]$ and interruption in $[0,366]$ days. For each group, shift by the sum of the elevation offset and intervention. Multiply the first expectation by assets and the second by people. Expected totals add without a spatial independence assumption. Correlations are needed for portfolio quantiles. Establish disjoint units or allocate shared assets and users first. For empirical damage functions see the [JRC depth–damage study](https://publications.jrc.ec.europa.eu/repository/handle/JRC105688). Check local building use, construction, basement, flow velocity, prices and damage surveys before transferring any curve.

## Decisions and lead times

The [pathways engine](include/climate_risk/pathways.hpp) consumes scenarios. For each year give the signal available at its **start**, then impact vectors with the same ordering in every year and future. Entry zero maintains existing provision. Each alternative must cover the same population in that year. Group ordering, composition and consistent valuation across scenarios remain the caller's responsibility.

`Action{alternative, trigger, consecutive, lead, investment, annual_cost}` describes the next stage.

1. Complete construction due at the start of the year. Apply the new operating cost in place of the old one.
2. When free to commit, test whether the signal reaches or exceeds the trigger. A miss resets the confirmation count. The next stage can begin counting from the previous stage's delivery. At most one commitment is made per year.
3. Charge the incremental investment immediately. A zero lead delivers within the current year. A lead of two leaves this year and the next under the old arrangement. Costs paid for projects still under construction at the horizon remain in the ledger. There is no terminal value.
4. Charge operating cost and residual loss at year-end, in real prices discounted at the supplied annual rate. Sum person-days without discounting. A miss is a year when any group's expected days strictly exceed the target.

`compare` uses the same decision rules for every future. It records dominance if another plan is weakly better on total discounted cost, cumulative person-days and number of misses in every future, with some strict improvement. It computes regret against the cheapest submitted plan in each future, even when this comparator would fail the service test. Among plans meeting the permitted number of misses in **every** future, it returns the first minimizing worst regret, or an empty optional if none qualifies. Inspect ties and the dominance flag separately. No probabilities or monetary value of service days are implied.

```cpp
#include <climate_risk/pathways.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace climate_risk;
  using namespace pathways;
  const exposure::Response damage({{0, 0}, {1, .5}, {2, 1}});
  const exposure::Response days({{0, 0}, {1, 5}, {2, 20}});
  const std::array people{exposure::Group{1e6, 100, .1, damage, days},
                          exposure::Group{2e6, 500, .5, damage, days}};
  const hazards::Trend local{{.25, .18, .1}, 0, .2, .08};
  const auto future = [&](double forcing) {
    return forcing_step({}, forcing, local, people, std::array{0., .4}, 30, .01, .02);
  };
  const std::array scenarios{future(0), future(3.7)};
  const std::array plans{Pathway{}, Pathway{{1, 0, 1, 0, 3e5, 1e4}},
                          Pathway{{1, .5, 2, 3, 3e5, 1e4}}};
  const auto result = compare(scenarios, plans, .03, 2, 3);
  for (const auto& plan : result.alternatives)
    std::cout << plan.max_regret << ' ' << plan.max_years_above_target << '\n';
  if (result.minimax_regret) std::cout << "Plan " << *result.minimax_regret << '\n';
}
```

Here `forcing_step` uses the [two-layer thermal model](../climate/two_layer/) under a step in W/m². Observed warming starts at exactly zero. Midyear warming shifts local GEV location and log scale. Asset and population growth compound separately after each year. All coefficients, growth rates, protection shifts and thresholds above are illustrative. Global warming alone cannot supply a local flood projection.

The [timing and decision checks](tests/check_pathways.cpp) include truncated histories, delayed delivery, a binding service constraint and infeasibility. The exercise draws on [dynamic adaptive policy pathways](https://doi.org/10.1016/j.gloenvcha.2012.12.006) and [World Bank water resource stress testing](https://ppp.worldbank.org/sites/default/files/2022-03/DecisionTreeFramework.pdf). It covers the evaluation of prespecified plans. Generating plans, participatory review, cost escalation, observation delays, distributional effects and independent [resilience rating](https://www.worldbank.org/en/brief/2024/04/25/resilience-rating-system-rrs) require additional work.
