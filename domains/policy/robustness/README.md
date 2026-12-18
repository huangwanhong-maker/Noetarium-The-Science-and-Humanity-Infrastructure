# Comparing plans with incomplete information

Two questions require separate assumptions.

* **How much should each outcome matter?** Compare alternatives over the whole set of monotone value functions consistent with an elicitation.
* **How likely are the futures?** For losses already in a common unit, find plausible probability vectors that give the most adverse mean, expected shortfall, regret or probability of service failure.

[`policy::robustness`](include/policy/robustness/robustness.hpp) uses finite linear programs. It does not infer preferences or probabilities from observations. When neither a probability range nor a loss scale has an evidential basis, start with the individual outcomes, explicit requirements and a [scenario search](../discovery/).

## What would change a ranking?

[Scales](include/policy/robustness/preferences.hpp) takes anchors ordered from **worst to best**. Each interval contributes an unknown nonnegative increment to utility. The encoded contribution is zero before its interval, one after it, and the linearly interpolated fraction within it. The sum of all increments over all criteria is one. The worst profile has value zero and the best has value one. A criterion's total increment is the weight of its entire swing from worst to best. Additional knots allow diminishing or increasing marginal value without requiring either.

Specify anchors independently of the current shortlist. This avoids changing the tradeoffs whenever a plan is added. Inputs outside the anchors are rejected. State the evaluation period, distribution of benefits, service population, treatment of ongoing costs and any hard requirements first. Avoid counting one benefit under several names.

```cpp
#include <policy/robustness/robustness.hpp>
#include <iostream>

int main() {
  using namespace policy::robustness;
  // Lower cost, more reliable service and larger restored area are desirable.
  const Scales scales({{10,5,0}, {0,1,3}, {0,1}});
  Weights judgements(scales.dimensions());
  judgements.constraints = {
    scales.swing(0,.25,.6), scales.swing(1,.25,.6), scales.swing(2,.1,.25),
    scales.prefer(Values{5,1,0}, Values{10,3,0}, .05)};
  auto values = scales.encode(Alternatives{
    {1,.3,.2}, {8,2.6,.9}, {5,1.6,.6}, {8,1,.4}, {4,1.2,.55}});
  auto result = compare(judgements, values);
  for (const auto& a : result.options)
    std::cout << a.value.lower.value << ' ' << a.value.upper.value << ' '
              << a.max_regret << ' ' << bool(a.best_weights) << '\n';
}
```

The numbers are synthetic. The last judgement values the saving from cost 10 to 5 at least 0.05 utility units more than the service gain from 1 to 3. All plans are assessed with the same increments in any one comparison.

| Plan | Attainable utility | Greatest regret | Can rank first, including a tie |
|---|---|---:|---|
| A | 0.390–0.710 | 0.4800 | Yes |
| B | 0.405–0.835 | 0.3300 | Yes |
| C | 0.390–0.960 | 0.2050 | Yes |
| D | 0.180–0.760 | 0.4700 | No |
| E | 0.4675–0.955 | 0.1025 | Yes |

For profiles $u_i$, the interval `margins[i][j]` is the range of $w^\top(u_i-u_j)$ over admissible increments $w$. A nonnegative lower bound establishes a necessary weak preference, while a nonnegative upper bound establishes a possible weak preference. Subtracting independently optimized utility ranges can be too pessimistic. `best_weights` supplies one feasible vector that supports the plan against **all** alternatives simultaneously, subject to the declared tie tolerance. `necessarily_best` requires the plan to match or beat every competitor under every vector.

The largest regret of plan $i$ is $\max_j\max_w w^\top(u_j-u_i)$. `competitor` and `regret_weights` give a witness. `minimax_regret` keeps all tied plans minimizing this quantity. For example with two unrestricted weights and profiles $(1,0)$, $(0.4,0.4)$ and $(0,1)$, the middle option can beat either other option separately. It can never beat both together. Yet its maximum regret of 0.6 is smaller than either competitor's 1. This application uses the necessary and possible preference distinction of [robust ordinal regression](https://doi.org/10.1016/j.ejor.2007.08.013). Interactions among criteria require a different value model.

## What if the scenario probabilities change?

[Uncertainty](include/policy/robustness/uncertainty.hpp) takes **losses**, so smaller is preferred. Match future indices across plans. `Weights` here denotes scenario probabilities. It can impose bounds on a single probability, an event spanning several futures, an expected quantity or a deviation from a reference distribution. All restrictions apply together.

```cpp
#include <policy/robustness/robustness.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace policy::robustness;
  Weights laws(4);
  laws.variation = Variation{{.5,.25,.15,.1}, .2};
  laws.constraints = {{{0,0,1,1}, .15, .32}, {{0,1,2,3}, 0, 1.2}};
  const std::array plans{
    Plan{{1,3,12,29}, {false,false,true,true}},
    Plan{{4,6,8,10}, {false,false,false,false}},
    Plan{{3,4,6,15}, {false,false,false,true}}};
  auto test = stress_test(laws, plans, .40, .30);
  for (const auto& p : test.plans)
    std::cout << p.expected_loss.upper.value << ' ' << p.tail.mean << ' '
              << p.worst_failure.value << ' ' << p.regret.value << '\n';
}
```

The first restriction permits the probability of the two most severe futures together to range from 15% to 32%. The second bounds the expected **numeric** severity score assuming meaningful spacings of 0, 1, 2 and 3. Remove it if only the ordering is defensible. The total variation distance from the proposed reference is at most 0.2. This bound limits how much probability can move between futures. It leaves the set of modeled futures unchanged.

| Plan | Worst mean | Mean in the worst 40% | Highest failure probability | Worst expected regret |
|---|---:|---:|---:|---:|
| A | 10.12 | 22.95 | 0.32 | 5.82 |
| B | 6.38 | 9.10 | 0.00 | 2.85 |
| C | 6.91 | 12.35 | 0.30 | 2.70 |

A failure in the example means missing a declared service requirement. Plan A fails the upper limit of 0.30. Of the two remaining choices, B has the smaller worst mean and tail, C the smaller worst expected regret. The regret comparator uses the smallest loss among **all** submitted plans in each state with perfect information, even if a plan fails the overall screen. The maximum of each column for a given plan may occur under a different probability vector. The calculations keep those witnesses. If every option breaches the guardrail, all three choice sets are empty.

For upper-tail probability mass $a$, the program maximizes $q^\top L$ over admissible laws $p$ and normalized tail weights $q\ge0$ subject to $a q_i\le p_i$. This counts just the required mass of a cutoff atom. The input is the tail fraction, so use 0.05 for the worst 5%. At $a=1$ the result is the worst mean. See [risk-averse stochastic optimization](https://doi.org/10.1287/educ.2018.0183), [total variation models](https://optimization-online.org/2016/03/5351/) and [sensitivity to ambiguity sets](https://www.sciencedirect.com/science/article/pii/S0305054826002571).

## Checks and scope

[The independent reference](tests/reference.py) uses SciPy HiGHS. It replaces the positive-deviation formulation of total variation by every subset event and computes tail means by optimizing over possible loss thresholds. [C++ checks](tests/check_robustness.cpp) also compare 80 probability boxes with exhaustive vertices from [Tyche](../../../foundations/tyche/decision/include/tyche/decision/choice.hpp). Nomos provides [point-weight MCDA and rank acceptability](../../../foundations/nomos/appraisal/include/nomos/appraisal/mcda.hpp) for related questions. Sampling a distribution over weights answers a different question from determining whether a ranking is possible.

[The linear programs](include/policy/robustness/weights.hpp) use Calx's dense simplex with scaled rows, an objective shift, and feasibility checks on the returned weights. These are numerical witnesses. Near ties and feasibility near a constraint boundary should be checked against rescaled inputs and measurement precision. The program rejects conflicting restrictions, reports unresolved numerical solves as errors and checks tail mass after dividing by its fraction. Pairwise ranking takes quadratically many linear programs in the number of plans. Prefer a smaller screened shortlist for a large study. Do not multiply an unknown vector of preferences by an unknown probability vector and treat the resulting problem as linear.
