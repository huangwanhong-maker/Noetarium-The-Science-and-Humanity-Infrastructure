# Staggered policy adoption

A flood protection program starts in different years across districts. Comparing districts three years after rollout to districts at rollout risks changing both the treated population and the comparison group. A useful analysis should identify who contributes to each estimate, carry shared policy shocks through the uncertainty calculation and show what departures from parallel trends would change the conclusion.

This C++20 module works with complete, equally spaced panels and one absorbing adoption date per unit. Link `economics::adoption` and use namespace `economics::adoption`. [Peira's staggered estimator](../../../foundations/peira/quasi/README.md) covers unconditional comparisons on long panels, including incomplete histories. [Peira's interference tools](../../../foundations/peira/interference/README.md) construct exposure histories. [Synthetic comparisons](../synthetic/) address a common adoption date. The [public example](#county-employment-and-state-minimum-wages) below evaluates state policy timing with county outcomes.

| Question | Interface |
|---|---|
| Who is a credible comparison for an adoption cohort in a given period? | [`group_time`](include/economics/adoption/group_time.hpp) |
| How does an effect evolve for a fixed mix of cohorts? What changes when cohorts enter or leave? | [`event_study`, `contrast`, `rollout_change`](include/economics/adoption/events.hpp) |
| How uncertain is an entire curve when units in the same region share shocks? | [`simultaneous`, `contrast_interval`, `omit_clusters`](include/economics/adoption/inference.hpp) |
| How far could the effect move under specified trend departures? | [`trend_bounds`, `point_projection`, `band_projection`](include/economics/adoption/trends.hpp) |

## Worked example with synthetic flood disruptions

Suppose two districts in each of 24 watersheds share a policy schedule. Six watersheds adopt in period 3, six in period 4 and twelve never adopt. A baseline risk index affects the trend in annual disruption hours. The imposed effect reduces disruption immediately and deepens with exposure. The deterministic shocks make this an illustration of the calculations. The confidence procedure assumes independent clusters in repeated samples.

```cpp
#include <economics/adoption/trends.hpp>
#include <cmath>
#include <iostream>

int main() {
  using namespace economics::adoption;
  Panel panel;
  for (int i = 0; i < 48; ++i) {
    Unit u;
    u.cluster = i / 2;
    if (i < 24) u.first = i < 12 ? 3 : 4;
    double x = (7*i % 13) / 12.;
    u.covariates = {x};
    for (int t = 0; t < 6; ++t) {
      double change = 0;
      if (u.first && t >= *u.first)
        change = -1 - .2*x - .25*(t-*u.first);
      double shock = .3*std::sin(i/2 + 1.4*t);
      u.outcome.push_back(20 + .1*i + (.05 + .1*x)*t + shock + change);
    }
    panel.push_back(u);
  }

  auto study = event_study(panel, {-3, 1});
  auto bands = simultaneous(study);
  // Event order is -3, -2, 0, 1. The reference date -1 has no entry.
  auto post = contrast_interval(bands, Series{0, 0, .5, .5});
  auto robust = band_projection(bands, Departures{.1, {}});
  std::cout << post.estimate << ' ' << post.se << '\n';
  if (robust)
    std::cout << robust->effect.lower << ' ' << robust->effect.upper << '\n';
}
```

This prints a mean over exposure years 0 and 1 of approximately $-1.22677$ hours and a cluster standard error of $0.11148$. With an assumed absolute bound of $0.1$ hours per year squared on changes of the untreated trend difference, projecting the joint band gives $[-2.03266,-0.43663]$ hours. These synthetic values carry no evidence about any actual flood program.

## Design decisions

Each `Unit` is a distinct sampling unit. Supply a cluster label, optional nominal adoption index `first`, a vector of outcomes, fixed covariates without an intercept, a positive time-invariant population weight and optionally a `donor_stop` date. Dates start at zero. Use `std::nullopt` for never treated. All units must cover the same consecutive dates with finite observations. The population weights define the estimand. These functions do not implement complex survey design variance estimators.

* For nominal adoption $g$ and anticipated response up to $a$ periods before adoption, event zero is $g-a$. The reference period $b=g-a-1$ must exist. The normalized event $-1$ is omitted. Post estimates include the anticipation window when $a>0$. All comparisons use this same base, including pre-policy contrasts. [Callaway discusses different base period conventions](https://bcallaway11.github.io/posts/event-study-universal-v-varying-base-period).
* `Controls::never` uses never-treated units. `Controls::not_yet` also allows other cohorts with first potential exposure strictly after the comparison horizon. A single cell needs a donor through the later of $b$ and $t$. An optional `donor_stop` removes a unit from donor eligibility from that date, even if it never adopts. Use this for suspected exposure to another jurisdiction's program. The cutoff does not remove that unit from its own cohort or isolate a direct effect when treated areas have already experienced spillovers.
* By default `event_study` requires the same cohorts and the same within-cohort donors through the full window. `Window::groups` can request a subset of target cohorts. Other units remain potential donors under the comparison rule. With `fixed=false` the cohort mix and donor eligibility can change by date. Inspect `omitted` for missing periods or absent controls. An event without any admissible comparison is an error. Fitting failures are never treated as support exclusions.

The estimand for each post date is an average effect on the specified adopters, relative to a counterfactual of remaining untreated through that date. [Lundberg and Xu (2026 preprint)](https://arxiv.org/abs/2610.31537) distinguish sustained nonadoption from briefly delaying a policy. An interpretation as a causal effect requires the chosen comparison to represent untreated changes for the target population after conditioning, adequate overlap, no unmodeled anticipation, stable measurement and no relevant untreated spillovers. Prioritize covariates known before possible exposure. When treatment affects a control variable, simply deleting or adjusting for it may both be problematic. [Caetano, Callaway, Payne and Sant'Anna (2026 preprint)](https://arxiv.org/abs/2608.03881) study alternative identification strategies in that setting. They are outside this implementation.

## Group and period comparisons

The design follows [Callaway and Sant'Anna (2021)](https://doi.org/10.1016/j.jeconom.2020.12.001) with a normalized two-period estimator based on [Sant'Anna and Zhao (2020)](https://arxiv.org/abs/1812.01723). In the eligible sample for one pair of dates, let $D_i$ indicate cohort membership, $w_i$ denote the supplied weight, $X_i$ include an intercept, and $y_i=Y_{it}-Y_{ib}$. Write

$$
a_i=\frac{D_i w_i}{\sum_j D_j w_j},\qquad
b_i=\frac{(1-D_i)w_i o_i}{\sum_j(1-D_j)w_j o_j},\qquad
\hat\theta_{gt}=\sum_i(a_i-b_i)r_i,\qquad r_i=y_i-m_i .
$$

| `Method` | $m_i$ | $o_i$ |
|---|---|---|
| `unadjusted` | zero | one |
| `regression` | fitted change among controls | one |
| `odds` | zero | fitted treatment odds |
| `doubly_robust` (default) | fitted change among controls | fitted treatment odds |

The outcome model uses weighted least squares on controls. The logit model for cohort membership uses both arms with prior weights $w_i$. Its fitted propensity $p_i$ gives $o_i=p_i/(1-p_i)$. Each cell centers and scales covariates before fitting with [Tyche](../../../foundations/tyche/regression/). The doubly robust point estimator is consistent under the design assumptions when either the conditional mean change or the propensity model is correctly specified. Both can be wrong. With an intercept alone all four formulas coincide. Estimated propensity fits require convergence and probabilities strictly inside the stated overlap floor and its complement. Rank failures, nonfinite observations and inadequate support stop estimation.

Inspect `support` for raw cluster counts, largest cluster shares, effective sizes $1/\sum_i w_{\rm normalized,i}^2$, propensity range and covariate imbalance before and after odds weighting. Differences are in units of the unweighted standard deviation in the active sample. If no propensity was fitted, its reported range collapses to the weighted treated fraction. `outcome_loading` gives the full signed linear weights on observed changes, including regression adjustments. A positive comparison-unit loading contributes to `negative_control_mass` and signals extrapolation. A small balance discrepancy alone cannot rule out selection on unmeasured trends.

### Comparing dates

Event estimates are population-weighted means of eligible cohort estimates. `rollout_change(p, from, to)` decomposes a change between available-cohort estimates. The path first drops departing cohorts from the early estimate, then refits its comparisons using the later donor eligibility. Next it changes the observation date for the common cohorts with these donors fixed. Last it adds entering cohorts. The resulting `exit`, `controls`, `continuing` and `entry` terms add to `change` for estimates and scores. This is an accounting identity in that specific order. A change in composition is not a causal mechanism. Without a common cohort the decomposition fails.

### Weight derivatives and joint inference

Each `Estimate::score[i]` is the analytic derivative of the full estimate with respect to $\log w_i$. The normalization is part of this derivative. For the cell let $A=\sum a_i r_i$, $B=\sum b_i r_i$, $c=\sum (b_i-a_i)X_i$ and $d=-\sum b_i(r_i-B)X_i$. Let $Q$ and $J$ be the inverse weighted control Gram matrix and inverse logit information matrix. The row score is

$$
s_i=a_i(r_i-A)-b_i(r_i-B)
 +(1-D_i)w_i r_i X_i^T Qc
 +w_i(D_i-p_i)X_i^TJd .
$$

The last two terms appear only for their respective fitted models. With cohort share $\pi_g$ and event mean $\hat\theta_e$, the aggregate derivative sums $\pi_g[s_{ig}+a_{ig}(\hat\theta_{gt}-\hat\theta_e)]$ over eligible cohorts. This accounts for changing population shares under resampling. `contrast` applies fixed coefficients in event order to both estimates and derivatives.

Sum the event score vectors within each independent cluster to get $S_c$. For the union of $G$ active clusters, `simultaneous` uses

$$
\widehat V=\frac{G}{G-1}\sum_c S_c S_c^T .
$$

Draw one mean-zero, unit-variance multiplier per cluster, shared across dates. Use Gaussian draws by default or `Multiplier::rademacher`. For each draw, multiply the score sum by $\sqrt{G/(G-1)}$, divide each coordinate by its standard error and take the largest absolute value. The critical value is order statistic $\lceil(B+1)\,\mathrm{level}\rceil$ for $B$ draws. `pre_pvalue` uses a maximum over pre dates only and a one-draw correction. `pre_upper_bound` is the largest absolute pre value in the simultaneous rectangle. Failure to reject zero pretrends does not establish parallel trends. `contrast_interval` is a pointwise normal approximation for a prespecified contrast.

These procedures need many independent clusters and no dominant cluster. A hard floor of two clusters in each contributing arm prevents an especially stark failure. Increase `min_per_arm` as appropriate. `effective_clusters` reports the inverse concentration of squared cluster scores at each event. A small value signals high leverage. `omit_clusters` drops each active cluster and refits both models. If a deletion changes cohort support or a refit fails, the reason is reported and no jackknife standard error is returned. See [MacKinnon and Webb on few treated clusters](https://doi.org/10.1111/ectj.12107). Neither the multiplier choice nor the degrees-of-freedom factor repairs weak cluster support.

## Departures from parallel trends

Let $\beta_e$ denote the underlying event contrast and $\delta_e$ the difference in untreated changes, normalized by $\delta_{-1}=0$. Before exposure $\beta_e=\delta_e$. After exposure $\beta_e=\tau_e+\delta_e$. The sensitivity question is which values of a fixed post contrast $\sum h_e\tau_e$ are compatible with the pre path. The default coefficients average post periods equally.

Following the restrictions studied by [Rambachan and Roth (2023)](https://www.jonathandroth.com/assets/files/HonestParallelTrends_Main.pdf), `Departures` accepts either or both of two nonnegative bounds.

* **Curvature** limits $|\delta_t-2\delta_{t-1}+\delta_{t-2}|$ to $M$ on every consecutive triple, including the pre period. $M=0$ extrapolates a straight line. Its units are outcome units per squared time step.
* **Relative magnitude** limits every post $|\delta_t-\delta_{t-1}|$ to $\bar M\max_{s<0}|\delta_s-\delta_{s-1}|$. The pre maximum includes the final step into the normalized base. $\bar M=0$ sets all post deviations to zero. $\bar M$ is dimensionless.

`point_projection` treats the estimated path as exact. `band_projection` allows each coordinate to vary inside its simultaneous interval, including the pre-policy coordinates. Both require fixed composition, consecutive event times and at least one pre contrast before $-1$. `trend_bounds` accepts a supplied rectangle, with the pre intervals ending at $-2$ and post intervals starting at 0. The baseline is inserted automatically.

For each post coefficient choose the appropriate interval endpoint to minimize or maximize the observed contrast. Optimize the untreated contrast in the other direction. The latter problem uses Calx's [simplex method](../../../foundations/calx/numerics/optimisation/include/calx/optimisation/linear_programming.hpp). The relative restriction is a union of linear systems. Enumerate each pre change and sign as a possible right-hand side. Bounding post changes by any signed pre change implies the maximum-based bound, and some signed pre change attains the maximum. This gives exact extrema for the specified rectangle up to numerical tolerance, including when the restrictions are combined. The default dense budget is 80 periods before inserting the base.

Returned `lower_gap` and `upper_gap` are untreated paths attaining the two endpoints. The reported interval is the outer span of a possibly disconnected set. `std::nullopt` means the restrictions conflict with the given rectangle. Numerical failures throw separately. Coverage of this conservative projection depends on coverage of the original simultaneous rectangle and validity of the stated restrictions. It does not implement the sharper conditional or fixed-length intervals in the [HonestDiD software](https://cran.r-project.org/web/packages/HonestDiD/refman/HonestDiD.html). The restrictions apply to the aggregate gap. They may conceal opposing cohort-level violations.

## County employment and state minimum wages

The [`did::mpdta` sample](https://bcallaway11.github.io/did/reference/mpdta.html) contains log teen employment over 2003–2007 for 500 US counties. The example uses equal county weights and the first year the state raised its minimum wage. The source's `treat` is an ever-adopter flag, so using it as a time-varying treatment indicator would be incorrect. The [Census geographic identifier convention](https://www.census.gov/programs-surveys/geography/guidance/geo-identifiers.html) interprets each county identifier as a state code followed by three county digits. All 500 identifiers matched the [2010 national county list](https://www.census.gov/library/reference/code-lists/ansi.2010.html) and adoption was constant within each resulting state.

For the adjusted comparison, use the supplied `lpop` as a fixed county characteristic. It is constant within each county in this file. A causal interpretation would still need evidence that its measurement was unaffected by rollout. The model assumes no anticipation and uses counties in never-adopting states as controls. This public benchmark illustrates estimator behavior and limitations. It is a subset of a published study, with no adjustment here for policy selection, cross-border labor markets, simultaneous policies or differential macroeconomic shocks.

| Cohort | Counties | States | Unadjusted at adoption | Adjusted at adoption |
|---|---:|---:|---:|---:|
| Never | 309 | 16 | — | — |
| 2004 | 20 | 1 | −0.01050 | −0.01453 |
| 2006 | 40 | 3 | −0.00459 | +0.00096 |
| 2007 | 131 | 9 | −0.02605 | −0.02878 |

All seven unadjusted post-adoption estimates agree with the [published package example](https://bcallaway11.github.io/did/) to its four displayed decimal places. Pre comparisons here use a common base within each cohort, whereas that example uses adjacent pre periods. The standard errors below use states as independent clusters.

### What changes across event dates

The adjusted estimate for all available cohorts falls by 0.07986 log points from event $-3$ to $+1$. Only 2006 contributes at both dates. Dropping 2007 shifts the earlier estimate by $-0.02019$, changing comparison eligibility contributes zero, the continuing cohort contributes $-0.04797$ and adding 2004 shifts the later estimate by $-0.01171$. Thus much of the observed movement comes from which cohorts appear at each date.

For a common target population choose events $-3,-2,0$ with $-1$ as the base. The 2004 cohort lacks the early outcomes. Its single adopting state would also block inference. The remaining comparison has 12 adopting states and 16 never-adopting states.

| Event | Adjusted log difference | State SE | Deletion SE | Joint 95% band |
|---|---:|---:|---:|---:|
| −3 | +0.02686 | 0.02919 | 0.03156 | [−0.04032, +0.09404] |
| −2 | +0.02324 | 0.02254 | 0.02425 | [−0.02863, +0.07512] |
| 0 | −0.02182 | 0.01273 | 0.01340 | [−0.05113, +0.00748] |

With 9,999 Gaussian draws and seed 7919 the joint critical value is 2.30167, and the pretest gives $p=0.4021$. Pre contrasts as large as 0.09404 in absolute value remain in the joint rectangle. The 2006 cohort has only three adopting states and the concentration measure for event zero is equivalent to about 5.46 equal cluster scores. Treat these intervals as illustrations. Reliable nominal coverage is doubtful.

| Assumed limits | Point projection for event 0 | Joint-band projection |
|---|---:|---:|
| Relative 1 | [−0.04507, +0.00142] | [−0.17380, +0.13015] |
| Curvature 0.01 | Infeasible | [−0.08629, +0.06950] |
| Curvature 0.02 and relative 0.5 | [−0.01858, −0.01020] | [−0.06621, +0.03599] |

For example, the estimated pre second difference has magnitude about 0.01963. A limit of 0.01 contradicts those point values, yet remains compatible with paths inside their joint intervals. All three joint projections include zero. These choices of trend limits are illustrative. They are not calibrated to local wage-setting institutions.

### Reproduce and check

Run from the repository root. The optional Python checks use NumPy and SciPy. Reading the original R file also requires `rdata`. The example reads county summaries from standard input supplied by [the verification script](tests/reference.py). The library reads no files. The script pins the R file by its SHA-256 digest and checks balance, covariate stability, state-level assignment and optional Census codes.

```sh
scratch="$PWD/build/earth-next/policy-adoption"
mkdir -p "$scratch/tmp" "$scratch/cache"
export TMPDIR="$scratch/tmp" XDG_CACHE_HOME="$scratch/cache"
export PYTHONPYCACHEPREFIX="$scratch/pycache" OPENBLAS_NUM_THREADS=1
cmake -S domains/economics -B "$scratch/release" -DCMAKE_BUILD_TYPE=Release
cmake --build "$scratch/release" --target example_economics_counties \
  check_economics_adoption_group_time check_economics_adoption_events \
  check_economics_adoption_inference check_economics_adoption_trends
ctest --test-dir "$scratch/release" -R '^check_economics_adoption_' --output-on-failure
python3 domains/economics/adoption/tests/reference.py
curl --fail --location https://raw.githubusercontent.com/bcallaway11/did/master/data/mpdta.rda \
  --output "$scratch/mpdta.rda"
curl --fail --location https://www2.census.gov/geo/docs/reference/codes/files/national_county.txt \
  --output "$scratch/county_2010.txt"
python3 domains/economics/adoption/tests/reference.py \
  --public "$scratch/mpdta.rda" --county-codes "$scratch/county_2010.txt" \
  --executable "$scratch/release/example_economics_counties"
```

The C++ checks cover controlled examples where only one nuisance model is correct, all log-weight and outcome derivatives, support and anticipation, agreement with Peira in the unadjusted limit, event composition, cluster deletion, multiplier calibration and extremal trend paths. The independent script solves logit scores in raw coordinates, uses least squares via SVD, perturbs cluster weights and refits, and solves the sensitivity programs in slope coordinates with HiGHS. For the county panel, 200,000 direct multivariate Gaussian draws from the independent covariance give a critical value of 2.30305 and a pretest probability of 0.39272. The simulation difference is consistent with Monte Carlo variability.

## Further reading

[Baker, Callaway, Cunningham, Goodman-Bacon and Sant'Anna (2025)](https://arxiv.org/abs/2503.13323) survey design, covariates and weighting choices. [Chen, Sant'Anna and Xie (2025 preprint)](https://arxiv.org/abs/2506.17729) study efficiency under heterogeneous timing in short panels. This module uses low-dimensional parametric nuisance fits and explicit support diagnostics. Flexible nuisance estimation, treatment reversals, staggered dose changes, randomized rollout inference and inference robust to arbitrary dependence between clusters require other designs.
