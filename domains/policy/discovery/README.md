# When does a plan fail?

An ensemble of model runs may expose circumstances in which an otherwise promising plan misses a service target. [Scenario discovery](https://www.sciencedirect.com/science/article/pii/S004016250900105X) describes those circumstances in terms of the **inputs** to each run. The [C++20 implementation](include/policy/discovery/discovery.hpp) fits a single rectangular rule using a weighted variant of the Patient Rule Induction Method (PRIM). Link `policy::discovery`.

## A checkable design

In the synthetic example the first factor measures demand pressure and the second measures stored water, both on artificial scales. The training outcome is constructed so the correct rule is known. Five separately supplied records have imperfect agreement with that rule.

```cpp
#include <policy/discovery/discovery.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace policy::discovery;
  std::vector<Scenario> training;
  for (int x=0; x<10; ++x)
    for (int y=0; y<10; ++y)
      training.push_back({{double(x), double(y)}, x>=6 && y<=3});
  const auto fit = discover(training);
  const auto& rule = fit.best();
  std::cout << rule.box.axes[0].lower << ' ' << rule.box.axes[1].upper << '\n';
  const std::array held{
    Scenario{{5,2},true,2}, Scenario{{6,3},true,2}, Scenario{{7,1},false,1},
    Scenario{{7,3},true,2}, Scenario{{9,5},false,3}};
  const auto test = evaluate(rule.box, held);
  if (test.coverage && test.density)
    std::cout << *test.coverage << ' ' << *test.density << '\n';
}
```

The selected rule is demand at least 6 and storage at most 3. It matches 16 of 100 training runs and captures all 16 failures. It matches three of the five additional records, two of them failures. Because the records have unequal weights, the corresponding weighted results are as follows.

| Measure | Question | Held-out value |
|---|---|---:|
| Mass | How much of the design lies in the box? | 5 / 10 |
| Coverage | What share of all failures lie inside? | 4 / 6 |
| Density | What share of the selected records fail? | 4 / 5 |
| F₁ | What is the harmonic mean of coverage and density? | 8 / 11 |

The returned `matched` and `hits` are unweighted row counts. A held-out design with no failures gives undefined coverage and F-score. An empty selection gives undefined density and, if failures exist elsewhere, zero coverage and zero F-score. `std::optional` represents an undefined denominator. Training requires at least one failure and strictly positive finite design weights.

## What the rule search does

1. Start with unbounded intervals. Consider peeling from either side of each factor. Remove a group of extreme records with mass as close as possible to `peel` times the current box's mass. Keep equal values together, enforce `minimum_mass` relative to the **entire** design and never remove all failures. The new boundary includes the nearest retained value.
2. Choose the cut with the largest gain in density per unit of mass removed. Preserve the trajectory, even when a step lowers density. A temporary decline can lead to a better region later. Ties prefer a larger remaining mass, then earlier factors and their lower sides. `max_dimensions` limits the number of factors that may be restricted. Zero allows all.
3. From the path choose the earliest highest training $F_\beta=(1+\beta^2)TP/(\beta^2 A+P)$, with $TP$ the weight of selected failures, $A$ the weight of all failures and $P$ the selected weight. Higher $\beta$ puts more emphasis on coverage. The first box can win.
4. Try pasting observations back on each previously cut side. A group must pass every other bound. Select a tied group or groups near the same fractional mass target. Take the highest strictly improved training F-score and repeat. `max_steps` limits each phase independently. Retain `path`, `chosen_peel` and `pastes` for inspection.

The algorithm sorts observations repeatedly and suits moderate tabular ensembles. It handles finite numeric factors and inclusive axis-aligned limits. Arbitrary encodings of unordered categories can produce meaningless thresholds. Open sides allow values beyond the training range. Flag extrapolation separately. A single rule may miss disconnected, curved or interacting failure regions. Greedy search has no global optimality guarantee.

## How to validate a policy stress test

- Decide which service losses constitute a failure, which futures are plausible and which input dimensions can be observed early enough to act. Keep the outcome and all its deterministic consequences out of the input factors.
- Retain a test ensemble before choosing thresholds or tuning the search. Hold out whole scenario families when runs share weather realizations, socioeconomic trajectories or model code. A split of near-duplicate parameter rows can exaggerate transfer.
- Compare the selected box with the unrestricted rule, individual thresholds, a classification tree and alternatives at similar complexity. Report coverage, density, mass, absolute failure count and stability across resamples. Tune on training or validation designs, then evaluate the locked rule once on test runs.
- Design weights describe how a stress experiment covers the space. A fraction of scenarios is a probability only under a justified sampling law. A box describes associations within the model. Investigate the physical mechanism and compare service records before adopting a trigger.

See the [World Bank water planning framework](https://ppp.worldbank.org/sites/default/files/2022-03/DecisionTreeFramework.pdf), [RAND's comparison of PRIM and CART](https://www.rand.org/content/dam/rand/pubs/working_papers/2008/RAND_WR557.pdf) and a [2026 evaluation of rule induction for scenario discovery](https://doi.org/10.1016/j.envsoft.2026.107006). For explicit probability bounds and competing priorities see [robust appraisal](../robustness/).

[Independent enumeration](tests/reference.py) checks the optimum over all rectangles on two tiny examples and calculates weighted scores on the additional records. [C++ checks](tests/check_discovery.cpp) reproduce these results and exercise repeated values, replication weights, rejected inputs, restriction counts and a case where pasting restores a missed boundary.
