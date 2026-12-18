# Targeting a program under limited capacity

Suppose a training program can offer 71 places to 178 applicants. Does a rule based on past earnings and education improve on an equal lottery? In the [historical experiment](#national-supported-work), the estimated gain is about 600 per applicant in capped earnings. Its standard error is about 351. The data leave open the possibility that the lottery performs better.

`economics::targeting` learns a **binary offer policy**, evaluates it on different assignment clusters, and distinguishes uncertainty from random assignment, choice of rule and population composition. Link `economics::targeting` and use C++20. One row represents one member of the target population. Repeated observations of a person belong in that person's pre-offer features and outcome. Cluster identifiers are global across all blocks and sample splits.

| Step | Header and functions |
| --- | --- |
| Fit and score | [`scores.hpp`](include/economics/targeting/scores.hpp) provides `OutcomeModel`, `cross_fit`, `augmented` and `require_disjoint` |
| Choose an allocation | [`learning.hpp`](include/economics/targeting/learning.hpp) searches shallow trees subject to capacity and access limits |
| Estimate and compare | [`evaluation.hpp`](include/economics/targeting/evaluation.hpp) provides `value`, `gain`, `reweight` and `evaluate` |
| Test a constant-effect hypothesis | [`randomization.hpp`](include/economics/targeting/randomization.hpp) implements `sharp_test` with exact enumeration or simulated assignments |
| Allocate seats and stress the results | [`allocation.hpp`](include/economics/targeting/allocation.hpp) provides `draw` and `composition` |

## A small design with known effects

A synthetic trial has equal numbers of two types. Offers change outcomes by −1 and +3 respectively. The development sample and the evaluation sample are disjoint. Only baseline information from the latter enters the optimizer. The example keeps 50% capacity and compares the learned rule with a 50% lottery.

```cpp
#include <economics/targeting/learning.hpp>
#include <economics/targeting/allocation.hpp>
#include <economics/targeting/randomization.hpp>
#include <iostream>

int main() {
  using namespace economics::targeting;
  Sample development, test;
  Labels folds;
  for (Index i = 0; i < 24; ++i) {
    double x = (i / 2) % 2;
    bool z = i % 2;
    Observation row{{i, {x}}, 0, z, 2. + x + z * (4. * x - 1.)};
    (i < 16 ? development : test).push_back(row);
    if (i < 16) folds.push_back(i / 8);
  }
  require_disjoint(development, test);
  auto trial = roster(test);
  auto cf = cross_fit(development, folds);
  Constraints seats{trial, Vector(8, 1.), .5};
  Search trees{{{0, .5}}, 1, 4};
  auto fit = learn(roster(development), {{cf.scores.gains}}, seats, trees);
  auto policy = fit.rule.allocate(trial);
  auto predictions = OutcomeModel(development).predict(trial);
  auto contrast = gain(policy, Vector(8, .5));
  auto held = evaluate(test, predictions, {contrast}, FiniteSample{{0., 6.}});
  auto fisher = sharp_test(test, predictions, {contrast});
  std::cout << fit.cost << ' ' << held.estimates[0] << ' '
            << held.standard_errors[0] << ' ' << fisher.assignments << '\n';
}
```

The fitted rule offers places to the second type, using 0.5 seats per person. Its gain is 1, the standard error is numerically zero for this balanced construction, and the test visits all $\binom{8}{4}=70$ assignments. The deterministic outcomes in this toy example make the residual totals constant in each arm. The earnings application has considerable residual variation.

## Estimand and sample split

Write $Y_i(0),Y_i(1)$ for the outcomes under no offer and offer. The offer may affect outcomes through take-up or other channels. Estimating the effect of actually completing a program would require additional assumptions. For weights $w_i>0$, total $W$, known welfare cost $c_i$ and offer probabilities $\pi_i$,

$$
V(\pi)=W^{-1}\sum_i w_i[(1-\pi_i)Y_i(0)+\pi_i(Y_i(1)-c_i)].
$$

`value` builds this estimand and `gain` builds $V(\pi)-V(\rho)$ for a comparator $\rho$. Both accept an optional cost in the **same units as the outcome**. Resource costs in `Constraints` have separate units. To learn a net-benefit rule, subtract the welfare cost from the development gains too. `reweight` multiplies weights by fixed nonnegative factors and renormalizes across both arms together.

The preferred workflow has three separations.

1. Reserve evaluation clusters. Split independently of potential outcomes, or by a known random procedure stratified by assigned arm and block. `require_disjoint` checks identifiers. It cannot detect post-offer features, outcome-guided selection of a split or leaked preprocessing.
2. Within development data, use `cross_fit` to estimate arm means without the cluster being scored. Pool the scores to learn a rule. This optimization is allowed to exploit signal and noise. Its objective is an in-sample estimate.
3. Fit the final nuisance model on development rows only. Freeze the rule, predictions, comparison family and outcome support before inspecting evaluation outcomes. Baseline covariates of the evaluation roster may set a capacity limit. Under conditional randomization they are fixed. Inspecting results and trying new cuts on the same people forfeits this interpretation.

### Doubly robust scoring

For observed outcome $Y_i$, assignment $Z_g$ of cluster $g$, offer probability $e_g$ and predicted arm means $m_{ai}$, the scores are

$$
\Gamma_{ai}=m_{ai}+
\frac{\mathbf 1\{Z_g=a\}}{P(Z_g=a)}(Y_i-m_{ai}),\qquad
\widehat\Delta_i=\Gamma_{1i}-\Gamma_{0i}.
$$

In a complete randomized block, `assignment_probabilities` uses offered **clusters** divided by all clusters. In `cross_fit` the denominator and numerator are conditional on the observed counts by fold and block. Every represented block in a held-out fold needs both arms. If the actual assignment law differs, `augmented` accepts external predictions and propensities with explicit overlap checks. For observational scoring one additionally needs conditional exchangeability, consistent exposure definitions, overlap and suitable estimation conditions. Under these assumptions the augmented mean tolerates an error in either the arm regression or the propensity when the other is correct. The built-in design-based evaluation and tests require random assignment.

`OutcomeModel` fits each arm separately by weighted ridge with pivoted QR. Features are centered and standardized using that arm's training weights. Constant columns carry zero effect. The loss is the weighted sum of squared errors divided by the sum of arm weights, plus the declared positive penalty times the sum of squared standardized slopes. The intercept is unpenalized. Include required block predictors explicitly. There is no automatic clipping of propensities or predictions. [Peira weighting](../../../foundations/peira/weighting/) provides related average-effect and propensity estimators.

## Rule class and constrained search

[Kitagawa and Tetenov (2018)](https://doi.org/10.3982/ECTA13288) formulate empirical welfare maximization over admissible treatment rules. [Athey and Wager (2021)](https://doi.org/10.3982/ECTA15732) study policy learning with doubly robust scores. [Zhou, Athey and Wager](https://doi.org/10.1287/opre.2022.2271) develop tree search for offline policy learning. This implementation specializes to two actions. Each leaf has its own offer probability.

* `Search` declares candidate tests $x_j\le c$, depth 0, 1 or 2, and a minimum number of distinct development clusters per leaf. The constant rule and asymmetric trees are included. `deterministic=true` restricts each leaf rate to 0 or 1.
* `Constraints` refers to the intended deployment roster, which may differ from the development roster. Cost is mean resource use per population member. Each `Access` supplies membership weights in $[0,1]$ and lower and upper limits on mean offer probability within that weighted group. Groups may overlap. A group containing everyone can enforce a fixed expected number of seats. These are access conditions on the supplied roster. They do not establish equity of outcomes or feasibility in an unseen population.
* Every `Scenario` supplies per-person gains on the development rows. A nonnegative `tilt` multiplies their weights before normalization. A positive `mass` supplies relative probability under the average criterion. Stress tilts and gains should be fixed on substantive grounds.

For a given partition, aggregate all coefficients within leaves. Let $p$ be its vector of probabilities and $g_s^T p$ the mean development gain under scenario $s$. The average criterion maximizes the probability-weighted mean. Maximin maximizes $\min_s g_s^T p$. Minimax regret solves

$$
\min_{\pi\in\Pi}\max_s\{B_s-G_s(\pi)\},\qquad
B_s=\max_{\pi\in\Pi}G_s(\pi).
$$

Each benchmark optimizes over the **same** constrained class $\Pi$, including the deterministic setting. The solver visits every supported partition and uses Calx two-phase simplex with a common objective scale for the leaf probabilities. Deterministic search enumerates at most 16 action patterns per partition. For fractional rules one auxiliary variable represents the lower envelope of gains or negative regrets. `Learned::objective` reports positive regret when minimizing. Numerical ties prefer fewer leaves, then input order. The reported counts include different tree descriptions inducing identical assignments.

[Carranza and Athey (2025)](https://proceedings.mlr.press/v258/carranza25a.html) study minimax regret over heterogeneous source mixtures. Here the ambiguity set is the convex hull of supplied scenarios with a common feasible set. Regret at a mixture is bounded above by the same mixture of scenario regrets, so checking its vertices suffices. The implementation places no statistical guarantee on the supplied scenarios. [Sun (2026)](https://doi.org/10.1016/j.jeconom.2025.106169) analyzes how estimating constraints complicates feasibility. [Cerulli (2026 preprint)](https://arxiv.org/abs/2605.12235) examines jointly binding budgets and coverage requirements. A known baseline roster and known costs avoid some of those estimation problems here.

### Drawing a finite allocation

`draw(rates, disjoint_group_ids, stream)` uses dependent rounding, related to [Gandhi et al.](https://www.cs.umd.edu/~srin/PDF/2005/depround-dec05.pdf). It moves pairs of fractional entries in opposite directions to a random endpoint of their feasible segment. The probabilities of the two moves preserve both marginal expectations. Pairing within groups first leaves at most one fractional entry per group. Pairing those remainders preserves the rounded group counts and the total. Each count is its original sum rounded to one of the adjacent integers, up to floating-point resolution.

This gives exact seat counts for integral sums with equal seat costs and unweighted groups. General overlapping access requirements, survey-weighted quotas and heterogeneous resource costs hold **in expectation** under a marginally correct draw. A guarantee on every realization requires a separate feasibility calculation. In a program assigned to entire clusters, define a common rule on cluster profiles and draw once per cluster. General individual rules require no interference between members and the ability to vary individual offers.


## Paired inference after selection

[Li and Imai (2024)](https://arxiv.org/abs/2404.17019) discuss experimental evaluation of individualized rules. [Su and Ding (2021)](https://arxiv.org/abs/2104.04647) explain the distinction between cluster means and cluster totals under unequal sizes. Here the estimand is a finite-population mean conditional on the evaluation roster and development results.

### Complete assignment within blocks

`evaluate` assumes independent blocks. In each block $b$, exactly $n_{1b}$ of $G_b$ clusters are chosen uniformly for offers and the remaining $n_{0b}$ receive control. Every arm of every evaluation block needs at least **two clusters** for variance estimation. The policy, model predictions, weights and estimands must be invariant to this randomization. Require consistent treatment and measurement, no interference, and observed outcomes. Nonresponse, nonrandom attrition, and spillovers require separate identification arguments.

`Quantity` is a triple of vectors giving coefficients of $Y(0)$, $Y(1)$ and a known offset. For a policy gain the coefficients are $-d_i$, $d_i$, $-d_ic_i$, with $d_i=\pi_i-\rho_i$. Let $a_{zi}$ stack the coefficients of $Y_i(z)$ across all requested comparisons. Define the cluster residual totals

$$
R_{zg}=W^{-1}\sum_{i\in g}w_i a_{zi}(Y_i(z)-m_{zi}).
$$

The estimate adds $\sum_b G_b(\overline R_{1,b}+\overline R_{0,b})$ to the predicted population means including offsets. Each bar is the mean over the clusters observed in that arm. With frozen predictions this is design-unbiased even when the predictions are poor. The covariance estimator is

$$
\widehat\Sigma=\sum_b G_b^2\left(\frac{s^2_{1,b}}{n_{1b}}+\frac{s^2_{0,b}}{n_{0b}}\right),
$$

with sample covariance matrices of the observed residual totals. Its expectation exceeds the design covariance by $\sum_b G_b S_b^2(R_1+R_0)$ in positive semidefinite order. [The enumeration check](tests/check_evaluation.cpp) verifies this identity for every covariance entry over all 60 assignments of two unequal blocks. Pairing is important. Comparing two independent standard errors would ignore their shared assignments and outcomes. The estimator describes uncertainty in expected policy performance conditional on the fitted rule. It excludes the variation from retraining, drawing a particular allocation or sampling a new population.

### Three different uncertainty statements

1. If the user supplies `FiniteSample{{L,U},alpha}`, both potential outcomes of every person must lie in the predeclared range. `identification` takes each missing arm to the endpoint selected by its coefficient sign. These are sharp marginal bounds under support alone. The observed sample maximum is generally insufficient to assert a common upper bound.
2. `simultaneous` uses the same support and the actual randomization. For one comparison put $D_g=R_{1g}/e_b-R_{0g}/(1-e_b)$. Its estimation error is a centered sample sum of $D_g$ over offered clusters. Bound the range $r_b$ across all clusters by substituting the outcome endpoints for both arms, irrespective of observed assignment. Either arm can represent the centered sum with opposite signs. The [Hoeffding comparison for sampling without replacement](https://arxiv.org/abs/1309.4029), independence across blocks and a union bound give radius

$$
\sqrt{\frac{\log(2k/\alpha)}{2}
  \sum_b \min(n_{0b},n_{1b})\,r_b^2}
$$

for $k$ simultaneous comparisons. Intervals can be very wide. `composition` propagates these simultaneous intervals over a box of proportions intersected with the probability simplex. It fills remaining mass in sorted order and also returns the exact least and greatest estimated values with their attaining shares. This sensitivity calculation assumes within-group gains persist under the target mixture. Recheck resources separately whenever the implementation roster changes.

3. `sharp_test` tests the sharp hypothesis $Y_i(1)-Y_i(0)=\tau$ **for every person**. Both potential outcomes follow from the observations under this hypothesis. The test centers the paired estimates at the implied target values and divides by the exact null standard deviation. Each block contributes $n_{0b}n_{1b}S_b^2(D)/G_b$ to the null variance. Zero-variance statistics receive a two-sided tail probability of one. Small designs enumerate the product of complete assignments using [Peira](../../../foundations/peira/design/). Larger designs draw complete assignments with replacement and use the [plus-one correction](https://arxiv.org/abs/1603.05766). `maximum_p` uses the maximum absolute standardized statistic across the fixed family in each draw. Its multiplicity interpretation is for the common sharp null. Zero average benefit allows heterogeneous effects and is a different hypothesis.

[Policy Learning with Confidence (Chernozhukov et al., revised 2026)](https://arxiv.org/abs/2502.10653) considers selection with explicit estimation risk. Here the rule search uses development scores. Independent evaluation gives access to design-based comparisons without optimizing on evaluation estimates. The finite-sample intervals cover the declared family, with no automatic correction for further searches or adaptive reporting.

## National Supported Work

[Dehejia's experimental files](https://users.nber.org/~rdehejia/nswdata.html) provide the RE74 subset of the National Supported Work demonstration. The data contain 185 treated men and 260 experimental controls, earnings for 1974, 1975 and 1978, and baseline characteristics. [The script](examples/jobs.py) checks the two raw SHA-256 digests before use. It downloads no external comparison groups. [Dehejia and Wahba (1999), Table 2, panel C, column 1](https://users.nber.org/~rdehejia/papers/dehejia_wahba_jasa.pdf#page=5) report the unadjusted experimental difference in 1978 earnings in 1982 dollars. The script reproduces **1,794** with pooled standard error **633**. Allowing different arm variances gives 671.

The following exercise changes the estimand and design of the analysis. It is an exploratory computation, with hypothetical capacity and access requirements. The compact public extract lacks original assignment-site identifiers and randomization records. We use individual complete randomization within one block conditional on the arm counts and split. This is a working assumption for uncertainty calculations. Restrictions from site-specific assignment, selection into the extract or differential missing outcomes could change the results. Nothing in this analysis establishes an appropriate allocation for a contemporary program.

* Within each original arm, sort zero-based row numbers by the SHA-256 of `nsw-policy-1/arm/index`, substituting `treated` or `control` and the decimal index. Assign the first 60% to development in five cyclic folds. This reproducible pseudorandom split leaves 74 treated and 104 control records for evaluation. The assignment interpretation treats the split within arms as independent of potential outcomes.
* Use outcome $\min(20000,Y_{1978})$, assuming nonnegative earnings, and separate ridge regressions on years of education, earnings in 1974 and 1975 and no-degree status with penalty 0.1. The cap sets an explicit welfare scale and bounds the outcome. No program expenditure is deducted.
* [The C++ experiment](examples/jobs.cpp) considers depth at most two with at least 20 development individuals per leaf. Candidate cuts are 8, 9, 10 or 11 years of education and 0, 1,000 or 3,000 dollars of earnings in either prior year. Costs are one seat. The baseline evaluation roster sets exactly 71 expected seats and at least 47 for 133 people without a diploma, corresponding to rounding 35% up to whole seats. Baseline calibration helps enforce the stated access requirement on this specific roster.
* The nominal criterion uses the development distribution. For regret, two additional scenarios triple the relative weight on people with positive earnings in either prior year or on the complementary group. The three best gains over no offer on development scores are 1,363.24, 1,798.41 and 1,233.31. These maxima refer to different hypothetical scenarios. The selected robust rule has maximum shortfall 268.17.

Both objectives choose the same offer probabilities here. For zero 1975 earnings, the fitted rate is zero through nine years of education and $9/13$ above that. For positive 1975 earnings the fitted rate is one if 1974 earnings were zero and zero otherwise. The fitted allocation uses 48 expected seats in the no-degree group. These describe the historical model output. Fitting a different split, capacity, rule class or welfare objective can change them.

| Held-out target in capped 1982 dollars per person | Estimate | Design SE |
| --- | ---: | ---: |
| Equal lottery with probability $71/178$ | 5,278.94 | 439.25 |
| Nominal rule | 5,878.85 | 598.14 |
| Minimax regret rule | 5,878.85 | 598.14 |
| Regret rule minus equal lottery | 599.91 | 350.77 |
| Regret rule minus nominal rule | 0.00 | 0.00 |

A rough normal interval for the gain over the lottery extends from about −88 to 1,287. The 95% simultaneous concentration interval over the six reported estimands in the executable runs from −4,643 to 5,843 for this gain. Support alone bounds it between −3,361 and 4,079. The sharp zero-effect test uses 49,999 random draws with seed 918, yielding $p=0.07714$. An independent 100,000-draw NumPy test gives about 0.076. The point estimates do not establish a reliable improvement. In a separate two-group sensitivity exercise, varying the share with prior earnings from 20% through 70% changes the estimated gain from 517 to 787. That calculation holds the rule and lottery rates fixed. The uncertainty intervals still include zero.

## Reproduction and numerical limits

From the infrastructure root with a single-configuration generator, run

```sh
out=build/economics-targeting
cmake -S domains/economics -B "$out" -DCMAKE_BUILD_TYPE=Release -DECONOMICS_CHECKS=ON
cmake --build "$out" --target example_economics_targeting \
    check_economics_targeting_scores check_economics_targeting_learning \
    check_economics_targeting_evaluation check_economics_targeting_allocation \
    check_economics_targeting_randomization
ctest --test-dir "$out" -R '^check_economics_targeting_' --output-on-failure
python domains/economics/targeting/examples/jobs.py --cache "$out/nsw" \
    --example "$out/targeting/example_economics_targeting"
```

The [C++ tests](tests/) run offline. Only the public example uses Python and requires a network connection for the first download. Its oracle was checked with NumPy 2.1.3 and SciPy 1.15.3. It solves separate normal equations for the nuisance fits, searches all 259 supported and feasible tree descriptions with HiGHS, checks each selected objective and resource constraint, recomputes paired estimates and covariances, and compares the randomization distribution with an independent stream. Multiple optimal descriptions can induce the same rates.

Search accepts at most 32 distinct cuts, 64 scenarios and 64 access groups. For $m$ cuts at depth two, there are $1+m(1+m)^2$ descriptions before checking support. Minimax regret first computes each scenario optimum, so searches with many scenarios can be expensive. The solver scales objectives jointly and costs by mean full-coverage cost. A normalized LP tolerance of $10^{-11}$ and post-solve residual checks are used. Avoid tiny quota differences, large cost ratios and outcome scales with poorly resolved contrasts. The built-in ridge model allows up to 512 features and declines numerically deficient solves. The evaluation family has at most 256 quantities. Enumerations and simulations each have a ceiling of ten million assignments. Check cluster sizes, effective support and overlap independently of these numerical limits.
