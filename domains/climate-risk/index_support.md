# Does an index deliver support where losses occur?

`climate_risk::index_support` fits mixtures of public trigger curves under spending limits. It evaluates shortfalls, payments above need, the fraction of severe cases receiving little support and the loss reduction attributable to **where** the money went. The [Burkina Faso example](harvest.md) compares rainfall, heat, soil and vegetation signals on maize harvests withheld by year.

The module models an allocation rule. It has no premium, entitlement determination or estimate of household welfare. A program can have low aggregate shortfall and still fail individual places. For occurrence layers and fitted parametric cover see [financing](../risk-management/financing/). For timing relative to bills see [liquidity](../policy/liquidity/).

## A small decision

A rainfall indicator can trigger up to one unit of support. The associated need lies between 0.2 and 0.8. Each unit of excess costs half as much in the objective as a unit of unmet need. The unconstrained robust decision equalizes the losses at both ends, so $0.8-p=0.5(p-0.2)$ and $p=0.6$.

```cpp
#include <climate_risk/support_design.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace climate_risk::index_support;
  District district{1., {.2, .8}, {ramp(20, 50, 25)}};
  Panel past{{1., {district}}};
  auto design = fit(std::array{past}, Terms{1., 1., .5});
  auto replay = audit(past, design.weights, .4, .5, .1, 1.);
  std::cout << design.weights[0] << " " << replay.delivered << "\n";
  return !design.converged || std::abs(replay.delivered-.4) > 1e-10;
}
```

The replay has a tighter annual cap. Everyone receives the same fraction of the promised payment when funding falls short. For a legally guaranteed award, measure the financing gap instead of modeling such a reduction.

## Observation and accounting

[`index_support.hpp`](include/climate_risk/index_support.hpp) uses fractions of a fixed support limit per exposed unit. Supply the following on that common scale.

* `District` has positive exposure, a need interval $[l_i,h_i]\subseteq[0,1]$ and a vector $x_i$ of signal responses in $[0,1]$. Use $l=h$ for an observed target. An unknown target can use $[0,1]$. Exclude ineligible locations by defining the roster before seeing losses. Model an absent index explicitly, for example with a declared fallback scenario.
* `Season` holds all locations exposed together and a positive season weight. Exposure is normalized **within each season** and weights across seasons. Each annual cap applies to the mean payment per exposed unit. To model a fixed currency budget on a varying roster, first account for the different denominators or use fixed rosters of equal value.
* `ramp(x,start,full)` changes linearly between those endpoints and saturates. Their order determines whether a high or low index triggers support. `percentile(reference,x)` counts ties at half weight. Fix reference periods, reporting lags and processing vintages before replay.
* A rule is $p_i=x_i^\top w$ with nonnegative weights and $\sum w_j\le1$. A constant signal permits a base payment. With annual mean promise $P$ and annual limit $L$, deliver $a_i=p_i\min(1,L/P)$ when $P>0$ and zero otherwise. `audit` reports average promise, delivery, frequency of binding reductions, annual series and interval estimates. Changes below $10^{-12}$ are ignored only when counting cap events.

Mean shortfall uses $(n_i-a_i)_+$, excess uses $(a_i-n_i)_+$. Bound each by its monotone endpoints. The upper tail first aggregates shortfall by season and then averages the worst specified probability mass, splitting the boundary season if needed. This preserves simultaneous losses. Across all intervals the low and high endpoints are jointly feasible by assumption.

For `missed`, condition on $n_i\ge s$ and ask whether $a_i<m$. Let $D$ be the weight definitely severe, $M$ its missed weight, and $U_0,U_1$ the possibly severe but uncertain weights below and at or above the payment cutoff. The bounds are

$$
\left[\frac{M}{D+U_1},\ \frac{M+U_0}{D+U_0}\right].
$$

If only possible misses can be severe the fraction is one whenever defined. If only possible hits can be severe it is zero. No possible severe case gives an empty optional. This metric depends on both thresholds. Equal transfers above $m$ give zero recorded misses even if many severe cases still face large shortfalls.

`spatial_gain` compares the rule against equal sharing of its **actual annual spending** $\bar a$. The reduction in shortfall is $\min(n_i,a_i)-\min(n_i,\bar a)$. It is monotone in the common unknown need, in a direction that depends on the sign of $a_i-\bar a$. Bound this difference directly. Subtracting two unpaired interval endpoints would allow the same district to have different harvests. All bounds here measure uncertainty in reported needs only. They do not quantify sampling error or coverage for future seasons.

## Design objective and numerical bounds

[`support_design.hpp`](include/climate_risk/support_design.hpp) enforces the mean budget and every annual limit within **each** training scenario. Rationing therefore enters only when evaluating a rule outside that feasible set. For an excess cost $c\in[0,1]$, the largest loss compatible with a district's interval is

$$
\ell_i(w)=\max\{h_i-p_i,\ c(p_i-l_i)\}.
$$

The first endpoint measures unmet need and the second wasted support under the stated objective. For each season average these losses over exposure, obtaining $d_t(w)$. Mix the weighted mean with the average of the worst fraction $q$ of seasonal losses, using `tail_weight` between zero and one. Minimize the largest resulting score across supplied scenarios. This protects against a finite list of alternatives. It provides no guarantee against a different process.

This is a convex, piecewise linear problem. The [Rockafellar–Uryasev representation](https://sites.math.washington.edu/~rtr/papers/rtr179-CVaR1.pdf) for the upper tail is $\min_z\{z+\sum_t \pi_t(d_t-z)_+/q\}$ for normalized season weights $\pi$. The independent example uses that full linear program. The C++ calculation avoids a variable per district by the following procedure.

1. Start at zero weights. For each scenario, select the active affine branch at every district and sort realized season losses. `support_plane` combines the selected branches using mean weights and normalized worst-tail weights. This affine function agrees at the current point and lower-bounds the scenario risk everywhere. At ties any maximizing choice suffices.
2. Retain these inequalities in a smaller linear program with one variable per curve and an upper bound on the supporting planes as objective. Solve with [Calx simplex](../../foundations/calx/numerics/optimisation/include/calx/optimisation/linear_programming.hpp), project tiny negative weights to zero and rescale if necessary to respect all budgets. Recompute the original risk of each feasible candidate.
3. The rows have form $A_i w-b_i-\delta_i t\le0$, where $\delta_i=1$ for a risk plane and zero for a resource limit. Choose nonnegative multipliers $\lambda$ from the solver and rescale so $\sum_i\lambda_i\delta_i\le1$. Minimizing the Lagrangian over $t\ge0$ and the unit simplex with slack gives a lower bound $-\lambda^\top b+\min(0,\min_j(A^\top\lambda)_j)$. The final term allows for imperfect dual feasibility. This is a floating-point check, subject to roundoff.
4. Return the best objective `risk`, `lower_bound`, weights, LP solves, active master size in cuts and `converged`. An exhausted iteration budget can leave an open gap. Reject unresolved simplex solves. Cost per pass outside simplex is linear in district records times channel count plus a sort by season per scenario. The dense master is intended for modest dictionaries and scenario sets.

## Research directions

The [World Bank note on agricultural data](https://documents1.worldbank.org/curated/en/823271468321541794/pdf/Agricultural0data0and0insurance.pdf) and an [earlier Burkina Faso assessment](https://journals.ametsoc.org/view/journals/wcas/1/1/2009wcas1008_1.xml) motivate checking correspondence between an observable index and local losses. The [2025 systematic review of satellite-based indices](https://nhess.copernicus.org/articles/25/913/2025/) covers alternatives to station observations. Recent work studies [optimization of temperature thresholds](https://www.tandfonline.com/doi/full/10.1080/10920277.2026.2626903). Here curve shapes are fixed and only their mixture is learned. Tune additional curves on inner time and location splits. Test delayed reports, missing data, changes in the sensor record, denominator revisions and distributional effects on independent households before interpreting regional scores as evidence of resilience.
