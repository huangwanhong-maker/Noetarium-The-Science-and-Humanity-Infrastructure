# Satellite trajectories with uncertain breaks

Which changes survive a seasonal model? How much can the last clear observation and the next one tell us about a disturbance date? Can the final trend predict what follows?

At [Wallaby Creek in Victoria](#wallaby-creek-victoria), Terra MODIS vegetation indices provide strong evidence for a change between **31 January and 9 February 2009**. There is much less agreement on how to partition the next few years. The most probable complete NDVI partition carries just 7.18% of posterior mass. The distinction matters when reporting recovery rates or predicting later values.

`geography::trajectories` is a C++20 retrospective analysis for one irregular series at a time. It integrates over multiple changes in level, slope, seasonal pattern and residual variance. It also forecasts under persistence of the final regime. For prospective alerts against a frozen robust baseline, use the [remote sensing monitor](../remote_sensing/#3-learn-seasonality-and-test-later-observations).

## Example

The code below uses an invented seasonal series with a masked interval. It keeps the last 20 records for evaluation. The prior level and observation scale are in the same units as the index.

```cpp
#include <geography/trajectories/trajectories.hpp>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numbers>
#include <span>
#include <vector>

int main() {
  namespace tr = geography::trajectories;
  using namespace std::chrono;
  const sys_days first = year{2014}/January/1;
  std::vector<tr::Observation> rows;
  for (int i = 0; i < 160; ++i) {
    const auto day = first + days{16*i};
    const double phase = 2*std::numbers::pi*16*i/tr::year_days;
    if (i >= 65 && i <= 72) rows.push_back({day});  // Explicit mask
    else rows.push_back({day, (i < 70 ? .78 : .42) + .06*std::sin(phase)});
  }
  const auto all = std::span<const tr::Observation>(rows);
  const auto model = tr::fit(all.first(140), {.level=.6, .noise_rms=.03},
                             {.max_breaks=3, .harmonics=1});
  const auto bracket = tr::credible(model, 1, 1);
  const auto history = tr::smooth(model);
  const auto forecast = tr::predict(model, rows[140].date);
  const auto score = tr::score(model, all.last(20));
  std::cout << model.posterior_count.at(1) << " "
            << (bracket.right-bracket.left).count() << " "
            << history.size() << " " << score.covered << "\n";
  std::cout << forecast.quantile(.05) << " " << forecast.quantile(.95) << "\n";
}
```

The 132 clear training dates support a change across a 144-day observation gap. A model can be nearly certain that the gap contains a change without identifying the day it occurred.

### Inputs and results

Use a stable cell footprint, reference system, instrument calibration and quality policy across the record. Aggregate or reconcile multiple measurements on the same date before fitting. `Observation` is shared with `geography::remote_sensing`. Input dates must increase strictly. NaNs mark screened observations. Missing dates may also be omitted. Each retained observation receives equal weight. A long interval with no clear data contributes no pseudo-observations.

| Result | Interpretation |
|---|---|
| `model.clear`, `masked`, `start`, `through` | Retained observations, supplied mask count and full supplied date range. Training includes any leading and trailing masks. |
| `prior_count[k]` and `posterior_count[k]` | Probability of exactly $k$ breaks before and after observing index values, conditional on the legal partitions of the retained dates |
| `gaps[i]` | Posterior probability of a boundary in $(t_i,t_{i+1}]$, marginalized across counts. Includes the number of explicit masks between those clear dates. |
| `map`, `map_probability` | One jointly most probable partition, its conditional segment fits and its probability. Segment indices are half-open in `clear`. |
| `timing(model,k,r)` | Full probability distribution over the gaps for ordered break $r$ (one-based) **given** $k$ breaks |
| `credible(model,k,r,level)` | Equal-tail bracket retaining complete gaps, with included posterior mass. It can exceed the requested level because dates are discrete. |
| `smooth(model)` | Model-averaged latent signal, its SD, the linear component, annual slope and slope SD at retained dates |
| `predict(model,day)` | A future predictive mixture. Methods expose its mean, SD, CDF, quantiles and log density. Pass `false` as the third argument for the latent mean distribution. |
| `score(model,later,level)` | Frozen predictions on a strictly later series. Returns clear and masked counts, number covered, RMSE, MAE and mean log predictive density. Default coverage is 90%. |

Summing the gap probabilities gives the expected break count. It may exceed one. A particular count can be likely even if individual partitions with that count each have little mass. Inspect `prior_count`, sensitivity to allowable segment lengths and the posterior at the maximum count. If the upper limit is active, repeat with a larger cap. The returned count vectors end at the smaller of the declared maximum and the sample-count limit. Impossible counts inside that range receive zero mass.

## Model and numerical method

### Changes on an irregular calendar

For adjacent clear dates separated by $\Delta$ years, the prior probability of at least one change in a homogeneous Poisson process of rate $h$ is $1-e^{-h\Delta}$. Collapse this event to one possible split in the gap. Its odds are $w=\exp(h\Delta)-1$. An unsplit gap has weight one. Multiplying odds over all selected gaps gives the prior weight of a partition up to a common factor. Long cloud gaps have more prior opportunity for change than short ones. The data cannot resolve multiple events within a single gap.

The prior is conditioned on the cap and on eligibility of **every** segment. Defaults allow five breaks, require 18 retained observations spanning at least 365 days and require eight distinct months of the year with at least one observation. Coverage by month pools years within a segment. It cannot ensure even sampling. Zero hazard or a zero cap yields an unbroken regression. Explicit masks do not create additional possible change points. The model conditions on the observation pattern and makes no correction for clouds, smoke or missingness that depends on the signal itself.

### Segment likelihood

Use a Gaussian linear regression with intercept at the first clear date in the segment, slope per 365.2425-day year and zero, one or two annual cosine–sine pairs. Phase uses elapsed days since 1 January 1970 on this same year length. Date gaps enter both the regression and the prior. An intercept describes the linear component at the segment origin. `Segment::at(day)` includes the seasonal component, while `Segment::trend()` concerns only the slope.

Let $X$ be the design, $v$ the variance, and $m$ the prior coefficient vector with a specified level and all other means zero. Independently in each segment use

$$
v\sim\mathrm{InvGamma}(a,b),\qquad \beta\mid v\sim N(m,v\Lambda^{-1}).
$$

The density of $v$ is proportional to $v^{-a-1}e^{-b/v}$. Use $a>1$ and $b=(a-1)\,\text{noise_rms}^2$. Thus `noise_rms` sets the square root of the prior mean variance. The diagonal of $\Lambda$ contains reciprocal squared scale factors for level, trend and harmonic coefficients. Conditional on $v$, each prior coefficient SD is its factor times $\sqrt v$. These priors remain proper on sparse segments. An extremely diffuse prior can change the inferred number of segments through the model evidence.

For $n$ observations and $z=y-Xm$, write $V=\Lambda+X^\top X$, $d=V^{-1}X^\top z$, $a_n=a+n/2$ and

$$
b_n=b+\tfrac12\{\|z-Xd\|^2+d^\top\Lambda d\}.
$$

The regression posterior has center $m+d$. Integration over coefficients and variance gives the segment likelihood

$$
L=(2\pi)^{-n/2}
\sqrt{\det\Lambda/\det V}\,
\frac{\Gamma(a_n)b^a}{\Gamma(a)b_n^{a_n}}.
$$

[Square-root updates](include/geography/trajectories/regression.hpp) rotate each new row into an upper triangular factor of the augmented design. They accumulate residual squares and log diagonals directly. This avoids subtracting nearly equal sums when the fit is close. For a row $x$, a new observation follows a Student law with $2a_n$ degrees of freedom, location $x^\top(m+d)$ and squared scale $(b_n/a_n)(1+x^\top V^{-1}x)$. Drop the 1 for latent means. Scale and standard deviation differ.

### Exact averaging

The [partition recursion](include/geography/trajectories/partition.hpp) follows the segment-independence principle in [Fearnhead (2006)](https://people.csail.mit.edu/siracusa/papers/fearnhead06.pdf). With zero-based half-open intervals define $F(k,j)$ as the weight of all partitions of the first $j$ observations into $k$ segments. For $w_0=1$,

$$
F(k,j)=\sum_{i<j} F(k-1,i)\,w_i L(i,j),\qquad F(0,0)=1.
$$

Ineligible intervals have zero likelihood. Repeat with unit likelihood on legal intervals to normalize the prior. `log_evidence` is the log ratio of the two summed partition weights. A maximum recursion records the best joint path. Reverse messages allow prefix and suffix paths to be combined for gap probabilities, ordered timing and posterior segment inclusion. All these recursions operate in log space.

The [smoother](include/geography/trajectories/trajectories.hpp) expresses coefficients at a common time origin. Each candidate interval adds weighted first and second moments to a range of dates. Prefix sums combine parameter variance and partition uncertainty. Smoothing uses future observations relative to each historical date. It returns no imputed values within masked intervals. For $n$ clear observations, $p\le6$ coefficients and $K$ allowable segments, fitting costs $O(n^2(p^2+K))$ time and $O(n^2+nK)$ storage. Smoothing also computes small inverse factors in $O(n^2p^3)$ worst-case time. This implementation targets site or cell records with hundreds of dates.

Prediction averages Student laws over all possible starts of the final segment under the assumption that this last regime persists. It allows no new future break. Assess temporal transfer on held-out observations. Long extrapolation can be poor, and Gaussian response models can put mass outside physical index bounds. Scores use marginal predictive densities at each date, without treating them as an independent joint trajectory likelihood.

## Relation to other methods

| Approach | Useful distinction |
|---|---|
| [LandTrendr](https://www.sciencedirect.com/science/article/pii/S0034425710002245) | Annual Landsat trajectories describe disturbance and recovery through connected linear segments. Here adjacent trends can jump and the raw within-year phase enters the model. |
| [BFAST](https://www.sciencedirect.com/science/article/pii/S003442570900265X) | Decomposes seasonal and trend changes. Our common boundary permits all coefficients and variance to change together. There is no separate posterior date for a seasonal change alone. |
| [Continuous Change Detection and Classification](https://www.sciencedirect.com/science/article/abs/pii/S0034425714000248) | Uses successive multispectral residuals to detect departures from expected behavior. For a simpler streaming comparison, apply the [existing frozen baseline](../remote_sensing/#3-learn-seasonality-and-test-later-observations). |
| [BEAST](https://www.sciencedirect.com/science/article/pii/S0034425719301853) and [recent restoration applications](https://onlinelibrary.wiley.com/doi/full/10.1111/rec.70184) | Bayesian model averaging can represent uncertainty in both temporal structure and change points. The implemented finite partition family allows exact summation, with fixed harmonic order, independent segment priors and a bounded break count. |
| [Temporal networks for European forest disturbance detection (2026)](https://www.sciencedirect.com/science/article/pii/S0034425726004402) | Learned sequence models can use labeled examples across landscapes. A segmented signal can help select sites for independent labeling. A change in greenness alone does not establish land cover, its cause or the recovery of ecosystem functions. |

For penalized segmentation of univariate mean, variance and count signals, see [Tyche's change-point methods](../../../foundations/tyche/time_series/). The present posterior probabilities condition on the chosen model, including Gaussian errors independent within each segment. Positive residual correlation, sensor changes, cloud contamination and unmodeled phenology can inflate evidence for a break. Pixelwise posterior probabilities provide no map-wide false discovery control.

## Wallaby Creek, Victoria

### Public record and quality control

The [reproduction script](tests/validate_wallaby.py) reads Terra MODIS vegetation indices from the [Wallaby Creek FLUXNET fixed subset](https://modis.ornl.gov/cgi-bin/sites/site/?id=au_victoria_wallaby_creek_2&product=MOD13Q1) using [ORNL's TESViS interface](https://modis.ornl.gov/data/modis_webservice.html). The archive identifies the site as `au_victoria_wallaby_creek_2`, near 37.4259° S, 145.1878° E. Select the central cell of its 33 by 33 grid on tile `h29v12`. The nominal 250 m product has a projected grid step of about 231.66 m. This is a satellite footprint near the site, distinct from a tower measurement or a mapped fire perimeter.

* For 2001–2025 the requested schedule contains **575** 16-day composites. Require the same dates, tile and grid on five bands. Read NDVI and EVI jointly in their valid integer range from −2000 to 10000 and multiply by 0.0001.
* Require pixel reliability 0, MODLAND quality bits 0–1 equal to 0, land/water bits 11–13 equal to 1 and aerosol bits 6–7 below 3. Exclude adjacent cloud, mixed cloud, snow or ice and possible shadow (bits 8, 10, 14 and 15). See the [MOD13 user guide](https://lpdaac.usgs.gov/documents/621/MOD13_User_Guide_V61.pdf). These checks screen 83 composites. They cannot remove every atmospheric artifact.
* Use the **selected pixel's day of year** within each composite. A December start can select an observation from early January. Four overlaps contain the same clear date, both indices and quality word. Keep those dates once and reject contradictory duplicates. The resulting 488 dates have a longest gap of 89 days.
* Train on 392 retained dates through 2020 and keep 96 from 2021–2025 for evaluation. Use two harmonic pairs, at most six breaks, hazard 0.15 per year and minima of 20 clear dates, 365 elapsed days and eight distinct months per segment. Set the prior level to 0.80 for NDVI and 0.35 for EVI, noise RMS 0.04, level, slope and harmonic factors 5, 2 and 1, and inverse gamma shape 3. These choices illustrate sensitivity. They have no local calibration to tower data.

The data sources are [ORNL DAAC fixed-site subsets](https://doi.org/10.3334/ORNLDAAC/1567), [ORNL DAAC TESViS REST service (2018)](https://doi.org/10.3334/ORNLDAAC/1600) and [Didan (2021), MOD13Q1 V061, NASA EOSDIS Land Processes DAAC](https://doi.org/10.5067/MODIS/MOD13Q1.061). The SHA-256 printed for the retained date, NDVI, EVI and QA tuples is `9de3056c8ab75b6ff45a48e0aa7654c44be36ba230254936cd729afd0db02f45`. Historical source records can be revised.

### Results and interpretation

The most probable NDVI partition has three breaks. Posterior probabilities of three and four breaks are 0.6194 and 0.3728. Timing intervals below condition on **three** breaks. The probability column instead integrates over **all** allowed counts for the particular gap selected by the most probable partition.

| Ordered break | Selected gap, left open | Posterior for that gap | 95% bracket conditional on three breaks |
|---|---|---:|---|
| First | 31 Jan – 9 Feb 2009 | 0.9990 | 31 Jan – 9 Feb 2009 |
| Second | 26 Feb – 16 Mar 2010 | 0.3969 | 26 Feb – 29 Dec 2010 |
| Third | 28 Aug – 2 Oct 2012 | 0.3015 | 21 Aug 2012 – 19 Jun 2013 |

Observed NDVI falls from 0.7988 on 31 January 2009 to 0.5331 on 9 February and 0.2826 on 27 February. [OzFlux reports destruction of the Wallaby Creek tower by fire in February 2009](https://www.ozflux.org.au/monitoringsites/wallabycreek/index.html). The first gap spans the [Black Saturday fires of 7 February](https://www.nma.gov.au/defining-moments/resources/black-saturday-bushfires). This external history is consistent with the inferred timing. Neither the fire date nor a fire label enters the regression. This site was selected for its documented disturbance, so it cannot estimate detection performance across a region.

The selected partition's annual NDVI slopes are −0.0012, +0.2687, +0.0338 and +0.0032. The rapid rise follows a marked drop. Greenness can reflect understorey growth, moisture or canopy change. Returning to a previous index value alone cannot establish recovery of forest structure or carbon stocks.

### Held-out performance and sensitivity

All predictions use the original training fit with no updating. Higher mean log density is better. Coverage counts refer to equal-tail 90% observation intervals.

| Index and specification | RMSE | MAE | Mean log density | Covered of 96 |
|---|---:|---:|---:|---:|
| NDVI, main model | 0.03876 | 0.02952 | 1.678 | 77 |
| NDVI, no breaks | 0.03199 | 0.02452 | 1.401 | 96 |
| NDVI, no harmonics | 0.03828 | 0.02813 | 1.821 | 84 |
| NDVI, hazard reduced to 0.03 | 0.03917 | 0.02986 | 1.656 | 77 |
| EVI, main specification | 0.02927 | 0.02217 | 2.122 | 85 |

The unbroken NDVI trend has lower squared error on this interval. Its broad uncertainty covers every observation and its mean log predictive density is lower. The main model covers only 80.2%, so the nominal 90% intervals warrant caution. Removing harmonic columns favors four breaks. Reducing the hazard raises the probability of three breaks to 0.8923. Both changes preserve strong support for the early 2009 gap. EVI also puts over 0.999 probability on this gap, with five breaks in its most probable partition. NDVI and EVI share acquisitions and screening. This is a comparison of two indices, with no independent instrument replication.

## Reproduce and verify

Build the offline tests from the repository root. The optional Python step uses Python 3.10 or later with NumPy and SciPy. It downloads the five public JSON responses only on cache misses using `curl` when available and Python's `urllib` otherwise. The optional CSV labels smoothed training rows and predictive held-out rows separately. The first set of SDs describes latent signal uncertainty and the second includes observational noise. Leave all generated files in the ignored build tree.

```sh
out=build/earth-next/land-timeseries
mkdir -p "$out/tmp"
export TMPDIR="$PWD/$out/tmp" XDG_CACHE_HOME="$PWD/$out/cache" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/geography -B "$out/gcc" -DGEOGRAPHY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_geography_trajectories
ctest --test-dir "$out/gcc" -R '^check_geography_trajectories$' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/geography/trajectories/tests/validate_wallaby.py \
  "$out/gcc/trajectories/check_geography_trajectories" --cache "$out" --output "$out/series.csv"
```

The [offline tests](tests/check_trajectories.cpp) exhaust every cut set of an irregular ten-date example with closed-form two-coefficient integrals. They also check known seasonal breaks under masking, interval and posterior identities, changes of units, predictive densities and calendar errors. The [public reference](tests/validate_wallaby.py) independently computes batch normal equations, matrix inverses and determinants in NumPy. Ordinary powers of a rescaled transition matrix yield posterior probabilities. Direct averaging at every clear date checks the smoother. SciPy Student distributions verify predictive mixtures and all held-out scores for both indices.
