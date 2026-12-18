# Tree rings, disturbance and growth memory

Annual rings give dated measurements of growth on sampled stems. A low ring width can reflect climate, tree size, competition, defoliation or earlier growth. This module keeps three questions separate.

| Question | C++20 methods | What to inspect |
|---|---|---|
| Do dated cores share a signal? | [`chronology.hpp`](include/ecology/tree_rings/chronology.hpp) | Tree identity, annual depth, overlap, trend sensitivity and alignment |
| Which trees regained growth during follow-up? | [`recovery.hpp`](include/ecology/tree_rings/recovery.hpp) | Paired ratios, gaps, competing events, bounds on sustained recovery |
| How well do moisture and prior growth describe later years? | [`memory.hpp`](include/ecology/tree_rings/memory.hpp) | Temporal holdout, lag uncertainty, recursive climate scenarios and remaining anomalies |

The [Arizona case](arizona.md) combines public ponderosa pine measurements with an independent gridded drought index. It checks a 35-year holdout, four dry summers and the effect of setting just one model input to neutral. For mortality and carbon stocks from repeated censuses, see [forest dynamics](../forest/dynamics/). Ring widths alone do not identify either quantity.

Link `ecology::tree_rings`. The module uses Calx linear algebra and random streams. The [offline checks](tests/check_tree_rings.cpp) need no field data.

```sh
cmake -S domains/ecology -B build/ecology -DECOLOGY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/ecology --target check_ecology_tree_rings
ctest --test-dir build/ecology -R '^check_ecology_tree_rings$' --output-on-failure
```

## Follow an event

In this example a 2003 disturbance was identified independently of the rings. The target is two consecutive post-event years at or above each tree's previous three-year mean.

```cpp
#include <ecology/tree_rings/recovery.hpp>
#include <iostream>

int main() {
  using namespace ecology::tree_rings;
  std::vector<Core> mm{
    {"A", "N", 2000, {2,2,2,1,2,2,2,2,2}},
    {"A", "S", 2000, {2,2,2,1,2,2,2,2,2}},
    {"B", "N", 2000, {2,2,2,0,missing,2,0,1,0}},
    {"C", "N", 2000, {2,2,2,1,0,0,1,1,1.5}}
  };
  auto raw = collect(mm, {2000,2008});
  auto trees = relative(raw, {2000,2002}, 3);
  auto site = chronology(trees, 2);
  auto e = episode(trees, {2003,2003});
  auto r = e.by_lag.back();
  std::cout << site.depth[3] << " trees, " << r.confirmed
            << " to " << r.possible << " recovered by year five\n";
  return r.confirmed == 1 && r.possible == 2 ? 0 : 1;
}
```

The two A cores contribute one vote. A reaches the target at lag 2. B has a recorded zero in 2003 and no usable 2004 width. Its unknown first post year could pair with 2005 to pass the threshold. C never reaches the target. The data therefore support one or two recoveries out of three, without a distribution for B's missing width. The result describes growth on these stems. A missing ring measurement provides no evidence of mortality.

## Measurements and quality control

**Calendar.** `Years{first,last}` includes both endpoints. Every position represents one year, with `missing` (NaN) for unavailable data and zero reserved for observed absence of radial growth. Date the cores, check units and document locally absent rings before analysis. Remove file sentinels such as the Tucson end markers using the [NOAA file conventions](https://www.ncei.noaa.gov/pub/data/paleo/treering/treeinfo.pdf). `collect` averages available cores for each physical tree and year in the requested window, dropping trees without observations there. Core identifiers are unique within a tree. A change in sampled directions can change a tree's mean. A `Stand` can also be supplied directly with one aligned vector per distinct tree.

**Growth scale.** Choose the quantity needed before aggregating.

- `basal_area_increment(mm, outer_radius_mm)` accumulates from the outside inward. Supply the xylem radius after the last year, excluding bark. A ring of width $w$ ending at radius $R$ adds $\pi w(2R-w)$ mm² under circular, concentric growth. The product avoids cancellation for thin rings. With an unknown width, that annulus and all earlier areas stay missing. The known widths must fit in the radius. Correct for bark and pith geometry independently. The [dplR manual](https://cran.r-project.org/web/packages/dplR/refman/dplR.html) covers outside-in and inside-out alternatives.
- `relative(stand, base, min_observations)` divides each tree by its own positive arithmetic mean in `base`. Trees lacking the minimum or a positive mean are excluded. Check their IDs. Only baseline years define eligibility and denominators, so later observations can be evaluated separately. Aging and sample turnover can still affect the resulting chronology.
- `detrend(width, half_amplitude_years)` returns a retrospective Whittaker trend and a width-to-trend index on the annual grid. The trend minimizes
  $$\sum_{t\in O}(w_t-f_t)^2 + \lambda\sum_t(f_{t+2}-2f_{t+1}+f_t)^2,\qquad \lambda=[2\sin(\pi/P)]^{-4}.$$
  Two distinct observed years identify the affine null space. The pentadiagonal solve uses linear time and storage. With a complete infinite grid the trend amplitude at period $P$ is one half of the input. Finite boundaries and gaps change that response. The index keeps missing observations and requires a positive trend at observed dates. The implementation requires $P\ge2$ and $\lambda<10^{11}$ as a conditioning safeguard. Check the fit and vary $P$ especially near gaps. See [Eilers (2003)](https://doi.org/10.1021/ac034173t). This smoother uses later measurements and can remove slow climate signals. Keep it out of a prospective holdout.

**Site diagnostics.** `chronology` gives yearly tree counts, arithmetic means and one-step Tukey biweight locations. The latter start at the median $m$ and use weights $(1-u^2)^2$ for $|u|<1$ with $u=(x-m)/(9\,\mathrm{MAD})$, zero outside and the median for zero MAD. Both summaries are missing below `min_depth`. The robust summary can suppress real responses confined to a minority. Inspect tree trajectories.

`signal(stand, window)` takes complete nonconstant trees in one common interval. With $N$ such trees it reports the mean Pearson correlation over distinct pairs and the conventional expressed population signal

$$\mathrm{EPS}=\frac{N\bar r}{1+(N-1)\bar r}.$$

Fewer than two usable trees leaves both values undefined. Negative $\bar r$ leaves EPS undefined. The common-signal interpretation relies on comparable tree noise and a shared signal. EPS can be high for nonclimatic reasons or simply from adding trees. [Wigley, Briffa and Jones (1984)](https://www.ltrr.arizona.edu/~ellisqm/outgoing/dendroecology2014/readings/Wigley%20et%20al.%201984_EPS.pdf) develop this framework. [A later critique](https://www.sciencedirect.com/science/article/pii/S1125786517300231) cautions against a universal reconstruction cutoff.

`crossdate(stand, tree, window, radius, min_other_trees, min_pairs)` compares the focal tree's annual first differences at $t$ with the average difference of other trees at $t+k$. Each other tree must have both endpoints. Both focal years lie inside the requested window. The reference may extend beyond it within the supplied calendar. Restrict the stand itself when protecting a holdout. All lags from $-r$ to $r$ use the same focal years with valid reference increments at every lag. Result index `k + radius` gives a signed Pearson correlation. Short support or constant increments produce NaN. A best match at $+2$ means the focal changes resemble the reference two years later. Examine overlapping windows, wood anatomy and site history before any redating. This is a screening statistic with multiple dependent comparisons. NOAA describes its own [COFECHA quality procedures](https://www.ncei.noaa.gov/products/paleoclimatology/tree-ring).

## Growth around disturbances

`low_spells(years, driver, threshold)` groups contiguous observed years at or below a driver threshold. Missing years split runs. Boundary flags identify unresolved starts and ends. Choose moisture season, driver, event rule and pre/post lengths independently of the growth response. Overlapping prewindows, flood or insect damage and repeated droughts need explicit treatment. `episode` accepts any supplied contiguous event, including a multi-year event. Set `observe_until` to the last uncontaminated year before a competing shock if appropriate.

For a tree with complete positive **mean** pre-event growth $B$ and complete event growth with mean $D$, `episode` returns resistance $D/B$. With a complete post window of mean $A$ it also gives recovery $A/D$ when $D>0$, resilience $A/B$ and relative resilience $(A-D)/B$. The event mean convention makes duration explicit. Record counts of missing schedules, zero baselines and complete follow-up. Small denominators can dominate ratio averages. [Lloret et al. (2011)](https://doi.org/10.1111/j.1600-0706.2011.19372.x) motivated these quantities. [Schwarz et al. (2020)](https://link.springer.com/article/10.1007/s40725-020-00119-2) discuss selection effects, window length and interpretation.

`Settings{before, after, horizon, sustain, threshold}` defaults to `{3,3,5,2,1}`. The follow-up target is a run of `sustain` years at least `threshold` times $B$. The lag refers to **completion** of the first qualifying run. Only years after the event count. Crossing can be followed by renewed decline. For a gap, record end or explicit cutoff, the algorithm tracks the first possible and first confirmed run. Replacing every unknown by failure or success attains both extremes of this monotone criterion. `by_lag[j]` gives bounds for lag `j+1` among all eligible trees. An empty eligible set gives undefined fractions. These are identification bounds under arbitrary missing growth with a well-defined outcome. Known death requires an explicit competing-outcome model.

`simultaneous(result, post_years, draws, coverage, seed)` uses only trees with complete trajectories through that lag. Coordinate zero is the event mean relative to baseline. Subsequent coordinates are annual ratios. It gives the sample mean, ordinary tree-level standard errors and a common bootstrap half-width. Each draw resamples complete tree vectors and takes the largest absolute deviation of a coordinate mean from the original. The empirical quantile uses the nearest rank rounded upward. The resulting symmetric band approximates simultaneous coverage over the chosen coordinates for exchangeable independent trees, conditional on event timing and completeness. It can cross zero. Nearby trees, shared weather, site selection and informative attrition can invalidate that interpretation. Resample independent stands for landscape inference.

## Growth persistence and climate timing

A delayed response can occur even when climate affects growth only in the current year. Fit the annual model

$$g_t=a+\phi g_{t-1}+\sum_{j=0}^{L}b_j c_{t-j}+e_t.$$

Here $g_t$ is a nonnegative growth series and $c_t$ a signed climate driver. `fit_memory` uses only complete response and predictor dates **inside** the training calendar. Gaps retain their year distances. Max-absolute column scaling and pivoted QR precede the solve. The routine rejects rank loss at relative tolerance $10^{-9}$ and reports the ratio of smallest to largest scaled absolute QR diagonal. This diagnostic alone cannot establish identifiability. Inspect serial dependence, changing depth, age effects, plausible lag lengths and out-of-sample performance.

```cpp
#include <ecology/tree_rings/memory.hpp>
#include <iostream>

int main() {
  using namespace ecology::tree_rings;
  Annual data{{1900,1999}, {}, {}};
  double growth = 1;
  for (int t = 0; t < 100; ++t) {
    double driver = std::sin(.43*t) + std::cos(.13*t);
    growth = .6 + .4*growth + .1*driver + .04*std::sin(1.3*t);
    data.climate.push_back(driver);
    data.growth.push_back(growth);
  }
  auto fit = fit_memory(data, {1900,1979}, 2, 3);
  auto score = evaluate(fit, data, {1980,1999});
  auto response = pulse(fit, 5);
  std::vector<double> reference(data.climate.begin()+80, data.climate.begin()+86);
  reference.front() = 0;
  auto paths = contrast(fit, data, {1980,1985}, reference);
  std::cout << score.rmse << " holdout RMSE, "
            << response[2].total << " unit pulse at lag two, "
            << paths.back().difference.cumulative << " cumulative difference\n";
  return score.years.size() == 20 ? 0 : 1;
}
```

- `evaluate` conditions on observed previous growth and realized climate for each later response. It returns predictions, years, RMSE, MAE, prediction-minus-observation bias and the persistence RMSE on those same years. Compare models on common support. This is a conditional nowcast with a known driver. A forecast requires driver forecasts and their uncertainty.
- `pulse` holds other driver years fixed and propagates a one-unit change. At lag $h$ the response is $\psi_h=b_h+\phi\psi_{h-1}$ with $\psi_{-1}=0$ and $b_h=0$ after $L$. Its two terms separate the lag coefficient from propagation through growth. A climate index may itself encode earlier weather.
- `contrast` starts both paths from the same observed previous growth. It recursively projects growth under the supplied actual driver and a caller's reference path through a later interval. Its model difference is actual minus reference. For a driver difference $z_t$ starting at zero-based time 0, replace $b_h$ in the pulse formula by $\sum_{j=0}^{\min(h,L)} b_j z_{h-j}$. Subsequent observed growth affects only the reported observation-minus-fit residual. Both path operations require $|\phi|<1$. A linear projection may be negative and has no hard growth floor.

For coefficient uncertainty the residual influence vector at a used date is $v_t=X^+_{\cdot t}e_t$, computed from QR and zero for unused dates. [Newey and West's Bartlett covariance](https://www.nber.org/papers/t0055) with calendar bandwidth $H$ can be accumulated as

$$V=\frac{1}{H+1}\sum_{t}\left(\sum_{j=0}^{H}v_{t-j}\right)\left(\sum_{j=0}^{H}v_{t-j}\right)^\top.$$

The sum includes zero padding through $H$ years past training, giving weight $1-|t-s|/(H+1)$ to pairs at separations up to $H$. Bandwidth zero is uncorrected HC0. Analytic derivatives propagate through both the annual and cumulative responses. Their standard errors use the same joint coefficient covariance across the entire contrast. They omit outcome noise, model uncertainty, climate error and chronology construction. HAC is asymptotic. It cannot fix endogenous lagged growth, misdated cores or changes in the data-generating process.

## Interpreting longer legacies

[Klesse et al.](https://doi.org/10.1111/1365-2745.14045) show why apparent post-disturbance deficits require checks against intrinsic growth persistence. A [2026 study of disturbance and ecological memory](https://doi.org/10.1111/1365-2745.70253) uses Bayesian stochastic antecedent models to investigate changing climate sensitivity, timing and memory length. A [2026 analysis of North American monsoon failure](https://doi.org/10.1029/2026JG009745) uses Bayesian and machine-learning approaches to evaluate seasonal legacies. These address questions beyond the fixed annual coefficients here. For a new study, compare seasonal drivers, pooled and tree-specific effects and changes in lag structure using sites and periods reserved before fitting. Separate anomalies in surviving trees from recruitment, mortality and stand-level carbon recovery.

The offline checks include a 100,001-year frequency-response calculation, an independent dense penalized solve, exhaustive run bounds on five-year paths, gapped calendar HAC references and numerical differentiation of joint scenario uncertainty. The [public verification script](examples/check_arizona.py) additionally checks archive decoding, regressions, all later predictions, paired paths and event-level uncertainty.
