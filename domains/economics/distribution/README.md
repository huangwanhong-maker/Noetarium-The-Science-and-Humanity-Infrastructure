# Who gains, who lacks access and who faces poverty risk?

This C++20 module follows people represented by a household survey. It supports income, consumption or net wealth profiles, comparisons across dates, a fixed population under alternative outcomes, access to a service and vulnerability to poverty under joint shocks.

Link `economics::distribution` and use namespace `economics::distribution`. The [Nomos measurement library](../../../foundations/nomos/measurement/include/nomos/measurement/) supplies the underlying inequality and poverty indices. [Peira](../../../foundations/peira/surveys/include/peira/surveys/surveys.hpp) supplies the stratified cluster design and inference.

| Question | Header | Entry points |
| --- | --- | --- |
| What resources do households have, and how many people fall below a line? | [welfare.hpp](include/economics/distribution/welfare.hpp) | `Survey`, `profile`, `poverty`, `poverty_groups`, `welfare_estimates`, `prosperity_gap` |
| How did the bottom 40% fare? Which households cross the line? | [change.hpp](include/economics/distribution/change.hpp) | `growth_incidence`, `poverty_change`, `revalue`, `paired_change` |
| How unevenly do eligible people receive a service? | [opportunity.hpp](include/economics/distribution/opportunity.hpp) | `human_opportunity`, `opportunity_estimates` |
| How exposed are households to shocks? | [vulnerability.hpp](include/economics/distribution/vulnerability.hpp) | `vulnerability` |

## Worked example

[Eight synthetic households](examples/survey.hpp) represent 26 people in two strata. Each stratum has two primary sampling units (PSUs), each with two households. Prices, expansion weights, household sizes and one equivalence scale vary. The units, line of 6 and scenario probabilities below are illustrative. No policy threshold or currency is built into the module.

The following example assumes this directory is on the include path and the application links `economics::distribution`.

```cpp
#include "examples/survey.hpp"
#include <array>
#include <iostream>

int main() {
  using namespace economics::distribution;
  namespace example = distribution_example;
  const auto survey = example::sample();
  const auto policy = example::alternative();
  const auto alternative = revalue(survey, policy);
  auto baseline = welfare_estimates(survey, 6);
  auto incidence = growth_incidence(survey, alternative, 2, std::array{.1, .4, .9, 1.});
  auto gap = poverty_change(survey, alternative, 6, 1);
  auto paired = paired_change(survey, policy, 6);
  auto water = human_opportunity(survey, example::service(), true);
  auto risk = vulnerability(survey, example::scenarios(), 6, .5);
  std::cout << baseline.headcount.value << ' ' << baseline.headcount.se << '\n'
            << incidence.bottom40.first << ' ' << incidence.bottom40.last << '\n'
            << gap.growth << ' ' << gap.redistribution << '\n'
            << paired.entry.value << ' ' << paired.exit.value << '\n'
            << water.coverage << ' ' << water.hoi << '\n'
            << risk.expected_headcount.value << ' ' << risk.expected_headcount.se
            << ' ' << risk.headcount_scenario_sd << '\n';
}
```

| Output | Interpretation |
| --- | --- |
| 0.26923, 0.06066 | Seven people are initially poor. The estimated sampling standard error is about 6.1 percentage points. |
| 4.55769, 4.59615 | The bottom 40% mean rises slightly, allowing different members on each date. |
| −0.01720, +0.02361 | The change in mean welfare lowers the poverty gap, while the redistribution component raises it by more. |
| 0.15385, 0.07692 | In the paired alternative, four of the 26 represented people enter poverty and two exit. |
| 0.63158, 0.51524 | Of 19 eligible people, 12 have access. Discounting unequal coverage across circumstance groups gives a Human Opportunity Index of 0.51524. |
| 0.30769, 0.06134, 0.03846 | The expected headcount is 30.77%. The conditional sampling standard error is 6.13 percentage points. The headcount varies by 3.85 percentage points in standard deviation across the declared states. |

## Survey contract

* Each `Household` has a stable ID, a positive count of members, a nominal **household total**, a positive price index and optional equivalent units. Divide by the price index, then by the equivalent units or member count. Supply harmonized reference periods and purchasing power. If an existing source already reports per capita amounts, convert back to totals before calling. The [social provision scales](../../social-provision/households/include/social_provision/households/households.hpp) can supply equivalent units. The World Bank's [poverty measurement handbook](https://documents1.worldbank.org/curated/en/488081468157174849/pdf/483380PUB0Pove101OFFICIAL0USE0ONLY1.pdf#page=96) discusses the choices involved in aggregating consumption and defining a poverty line.
* `Design::weight` expands households. The person weight of a row equals that weight times its member count, even if its equivalence scale differs. Assigning a common resource level to each member assumes equal sharing within the household. Person-weighted net wealth here describes the distribution across members. To describe wealth across households directly, apply [Nomos](../../../foundations/nomos/measurement/include/nomos/measurement/inequality.hpp) to household holdings and household weights.
* `stratum` and `psu` follow row order. PSU labels may repeat across strata. Omitted arrays imply one stratum and a distinct PSU per row. `fraction` is the first-stage sampling fraction replicated within each stratum. Omission selects the with-replacement approximation. See [World Bank LSMS sampling and estimation](https://www.worldbank.org/en/programs/lsms/sampling).
* A binary `domain` selects a reporting population, for instance a floodplain. Supply the entire survey including unselected records. Those records contribute zero to both numerator and denominator. Keeping all PSUs preserves the sampling design. Each stratum needs at least two PSUs for inference. Point profiles can also be calculated without that replication.
* Inputs are complete records. Construct nonresponse adjustments and imputations upstream. The uncertainty calculations condition on the line, purchasing-power conversion, scenario values and weights. They use Peira's ultimate-cluster linearization, finite-population corrections and Student intervals with degrees of freedom equal to PSUs minus strata. Intervals are unbounded and approximate. Small samples like the one above illustrate arithmetic only. Complex replicate weights or additional sampling stages may need survey-specific variance calculations.

## Poverty, wealth and survey uncertainty

`profile` reports the person-weighted mean and lower weighted median. With a positive mean it adds Gini, the bottom 40% share and top decile share. Lorenz interpolation splits a heavy observation across the boundary. Negative holdings are retained. They can produce a negative bottom share, a top share above one or Gini above one. Theil T permits zero holdings. Mean log deviation requires positive holdings. Undefined profile indices are NaN.

`poverty` uses a strict comparison x < z. [Foster–Greer–Thorbecke indices](https://thedocs.worldbank.org/en/doc/775821593194314687-0050022020/original/lecture14final.pdf#page=12) average a poverty indicator, a normalized shortfall max(0,1−x/z) and its square across everyone. The latter two are the gap and severity. Signed inputs can generate shortfalls above one. Decide explicitly whether signed income is meaningful for the chosen line. `poverty_groups` reports the population share, group index and contribution for any fixed partition and nonnegative FGT exponent. Contributions sum to the overall index.

For an explicitly chosen prosperity standard K, `prosperity_gap` estimates the person-weighted average K/x, including the factors below one for those above the standard. See [the World Bank's prosperity gap derivation](https://documents1.worldbank.org/curated/en/099101424092027337/pdf/P500855154ddde0b31827a1e9377c43d15e.pdf#page=172). Supply positive welfare in matching units and document any floor or trimming externally.

For a positive mean μ, the Gini coefficient is G = E|X−X′|/(2μ), drawing independently from the same weighted distribution. Reweighting one observation gives the recentered influence value

```text
R(x) = [E|x−X| − G x] / μ.
```

Its weighted mean is G. Sorted prefix sums compute every absolute-distance term in O(n log n) overall. Peira estimates the variance from the ratio of weighted household totals of these values to weighted people. [Langel and Tillé discuss linearization of Gini](https://www.dss.uniroma1.it/RePec/mtn/articoli/2011-1-3.pdf#page=14). The [independent reference](tests/reference.py) directly differentiates the pairwise formula by perturbing each PSU's weights together.

## Growth incidence, redistribution and transitions

`growth_incidence` takes two comparable cross sections and an elapsed duration. For each requested rank p in (0,1] it gives the left inverse of the empirical cumulative distribution, the mean in the band since the preceding rank and the compound annual growth of each. A zero base yields NaN and growth to zero from above yields −1. The bottom 40% premium subtracts growth of the population mean from growth of the bottom 40% mean. Compare the [World Bank growth incidence curve](https://www.worldbank.org/en/topic/poverty/lac-equity-lab1/economic-growth/growth-incidence-curve) and [shared prosperity technical note](https://openknowledge.worldbank.org/bitstreams/46225479-967d-54b0-b159-a5df019426f3/download#page=14). Rank comparisons permit complete turnover of households between dates.

For `poverty_change` write P(i,j) for poverty at the mean of date i and the relative welfare distribution of date j. Rescale amounts from j by the ratio of means, retaining the original person weights of j. Both means must be positive and all amounts nonnegative. At a fixed real line the [symmetric Shapley decomposition](https://documents1.worldbank.org/curated/en/099913509172439457/pdf/IDU-33288078-f0f4-4705-b5f8-765fe1a1bd77.pdf#page=12) gives

```text
growth         = [P(1,0) − P(0,0) + P(1,1) − P(0,1)] / 2
redistribution = [P(0,1) − P(0,0) + P(1,1) − P(1,0)] / 2.
```

These terms sum to the observed change. They are descriptive accounting terms. No causal assignment is inferred. The rank and decomposition outputs are point comparisons.

For `paired_change`, provide a second nominal total for every baseline ID, retaining prices, composition and sample design. The table of staying poor, entering, exiting and staying above the line reports joint shares of the whole domain. Entry minus exit equals the change in headcount. Changes in means, FGT measures and Gini are linearized **within** household first. This preserves the covariance across paired estimates. It also makes uncertainty vanish for identical scenarios.

## Access and inequality of opportunity

Define one opportunity such as reliable water service for eligible children, a common eligibility rule, and categorical circumstances shared by eligible members of each household. Supply counts eligible and served, with explicit zeros for ineligible households. The [World Bank Human Opportunity Index](https://www.worldbank.org/en/topic/poverty/lac-equity-lab1/equality-of-opportunities/hoi-d-index) discounts overall coverage C by inequality in coverage across groups. With eligible population shares v and empirical group rates c, the implemented [cell-based formulation](https://documents1.worldbank.org/curated/en/756681491375207702/pdf/114036-WP-The-foundation-for-shared-prosperity-PUBLIC.pdf#page=137) uses

```text
penalty = ½ Σ v_g |c_g − C|
HOI     = C − penalty
D       = penalty / C    when C > 0.
```

Zero coverage gives zero HOI and undefined D. This saturated categorical approach can overstate differences in sparse cells. It makes no fitted propensity model or smoothing assumption. Declare group definitions before comparing results. With attribution enabled, [Nomos Shapley values](../../../foundations/nomos/games/include/nomos/games/claims.hpp) partition the penalty across circumstances, including interactions. Divide by positive C for contributions to D. Computation grows exponentially in the number of columns, with Nomos supporting up to 24. Contributions depend on the selected circumstances.

For HOI uncertainty let s_g be the sign of c_g−C and s̄ its eligible-weighted mean. The recentered value for access indicator y is y−½(s_g−s̄)(y−C). Aggregating that expression within households preserves the cluster design. A group at overall coverage makes the absolute-value derivative ambiguous, so `opportunity_estimates` omits the HOI interval there. In the single-group case HOI equals coverage identically.

## Vulnerability and adaptation scenarios

The [World Bank vulnerability tool](https://documents1.worldbank.org/curated/en/955871612975719665/pdf/World-Bank-Equity-Policy-Lab-EPL-Vulnerability-Tool-to-Measure-Poverty-Risk.pdf#page=1) motivates measuring the chance of poverty under shocks. This implementation takes an explicit finite set of mutually exclusive joint outcomes for one common horizon. Supply a nominal household total for every ID under every state, with positive probabilities summing to one. Include the reference state when it has positive probability.

A household's risk is the probability mass of states where it falls below the fixed line. Average indicators and shortfalls across states **before** survey aggregation. A household may have expected welfare well above the line and still face appreciable risk. The at-risk share counts probabilities at or above a declared cutoff. The method also reports expected entries, exits and changes relative to the baseline, and the standard deviation of the estimated headcount across states. State dispersion and conditional sampling standard errors answer different questions.

To evaluate adaptation, define comparable exposure states and price-consistent household outcomes with and without a measure. Use `paired_change` for a fixed state and `vulnerability` for each mixture. Expected outcomes depend on the specified probabilities and how costs, losses and benefits reach households. The code estimates neither those mechanisms nor the probabilities. A comparison of two marginal standard errors alone does not quantify their paired difference.

## Reproduction

From the repository root, run the C++ checks with CMake and Ninja. The optional NumPy reference independently computes the weighted pairwise Gini, empirical order statistics, two-order decomposition, Shapley terms and survey standard errors by finite differences over clusters.

```sh
cmake -S domains/economics -B build/distribution -G Ninja -DECONOMICS_CHECKS=ON
cmake --build build/distribution --target check_economics_distribution_welfare check_economics_distribution_change check_economics_distribution_opportunity check_economics_distribution_vulnerability
ctest --test-dir build/distribution -R '^check_economics_distribution_' --output-on-failure
python3 domains/economics/distribution/tests/reference.py
```
