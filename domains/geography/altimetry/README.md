# Inland water altimetry

A satellite pass may measure a lake's water level accurately even when its shoreline is only partly visible. A gauge may accurately record stage on a local datum yet disagree with a satellite height by hundreds of meters. Treat observation quality, vertical reference, storage geometry and time coverage as separate questions.

| Task | Header | Result |
|---|---|---|
| Audit paired measurements and calibrate repeat passes | [`observations.hpp`](include/geography/altimetry/observations.hpp) | Rejection reasons, robust offsets, shared uncertainty and later-year performance |
| Infer signed storage change | [`storage.hpp`](include/geography/altimetry/storage.hpp) | Endpoint geometry, monotone area–height curve, inverse storage, interpolation bounds and error propagation |
| Account for gaps between overflights | [`coverage.hpp`](include/geography/altimetry/coverage.hpp) | Feasibility, continuous level envelopes, mean stage and duration below a threshold |

The [SWOT field comparison](swot.md) checks 1,069 later observations on 97 US lakes and evaluates 19 storage changes at Calamus Reservoir against US Bureau of Reclamation records. It also shows how assuming a stage range at each overflight affects estimates of time below a level.

Link the header-only C++20 target `geography::altimetry`. Only the offline tests use Calx. From the repository root run

```sh
cmake -S domains/geography/altimetry -B build/geography-altimetry -DCMAKE_BUILD_TYPE=Release
cmake --build build/geography-altimetry --target check_geography_altimetry
ctest --test-dir build/geography-altimetry --output-on-failure
```

## From a swath to local stage

The first example calibrates two repeat tracks. Each overflight measures a height and area with associated uncertainty. The local gauge is read a minute later. The example reserves a subsequent pass for prediction.

```cpp
#include <geography/altimetry/observations.hpp>
#include <iostream>

int main() {
  using namespace geography::altimetry;
  std::vector<Match> matched;
  for (int i=0; i<8; ++i) {
    auto time = 1700000000LL + 86400LL*10*i;
    double stage = 2 + .12*i;
    Observation water{time, i%2, stage+103.5+.08*(i%2), .04, 12+.1*i, .2};
    matched.push_back({{water, time+60, stage}, {0,0,0,0}});
  }
  auto audit = screen(matched);
  auto model = calibrate(audit.selected, {.10,.05,1.5,.04});
  Observation later{1708000000LL, 0, 106.5, .04, 13.1, .2};
  auto level = predict(model, later);
  std::cout << level.stage << " m local stage, working SD " << level.sd << " m\n";
  return audit.selected.size() == 8 ? 0 : 1;
}
```

**Prepare one lake and gauge at a time.** Verify the polygon, gauge placement, observation footprint and hydrological connection. A point near an outlet may differ from the lake-wide spatial average during wind setup, seiches or rapid flow. A lake ID can cover multiple waterbodies or change over product releases. Resolve splits and merges before constructing series. Use [overlay](../overlay/) or [conservative remapping](../remap/) when deriving compatible water areas from imagery. Use a stable common vertical reference for absolute comparisons. Match geoid, reference frame, epoch and permanent-tide convention. A local offset fit does not perform these transformations.

**Product fields.** The example adapter reads [SWOT Level 2 LakeSP Version D](https://doi.org/10.5067/SWOT-LAKESP-D) values already paired to gauges. It starts after geolocation, radar processing and water classification. The [USGS metadata](https://www.sciencebase.gov/catalog/item/688ce6bdd4be02086276c296) documents its fields.

| C++ member in declaration order | Input and units |
|---|---|
| `Observation{time, track, height, height_sd, area, area_sd}` | Nonnegative UTC seconds since 1970, repeat track ID, `wse` and `wse_u` in m, `area_total` and `area_tot_u` in km² |
| `Pair{lake, gauge_time, stage}` | Observation, paired UTC seconds and gauge height in m, which may be local |
| `Flags{quality, crossover, ice, partial}` | `quality_f`, `xovr_cal_q`, `ice_clim_f` and `partial_f` |
| `Policy{maximum_gap, accept_suspect, accept_partial}` | Maximum absolute time difference in seconds, permission for summary flag 1, permission for partial coverage flag 1 |

`screen` expects one consistently processed product version. Give repeat tracks distinct IDs across missions and geometries. Never stack revised versions as independent measurements. Replace metadata fill values before calling. Heights can be negative. Require positive height uncertainty and area, finite nonnegative area uncertainty and a finite gauge reading. Zero reported height uncertainty can reflect rounding. The strict policy excludes it. The default accepts at most one hour of mismatch and requires all four flags to be zero. Unknown ice status fails that rule. A climatological ice flag cannot prove open water.

The first applicable status wins, in order of duplicate, invalid, time gap, summary quality, crossover quality, ice and partial swath. Every member of a repeated `(time, track)` key is excluded, even when the gauge readings differ. Check the per-row status vector before using the sorted `selected` pairs. Larger pairing windows, suspect observations and partial passes require a sensitivity analysis. A partially observed area needs a separate missing-area model.

### Separate shared offsets from pass effects

For match $i$ define $d_i=h_i-g_i$, satellite minus gauge. `Noise{floor, track_sd, huber, timing_rate}` supplies additional independent scatter $f$ in m, a repeat-track scale $\tau$ in m, a standardized clipping threshold $k$ and a scale $q$ in m per day for temporal mismatch. The fit minimizes

$$
\sum_i \rho_k\!\left(\frac{d_i-a-b_{p(i)}}{s_i}\right)
+\frac{\sum_p b_p^2}{2\tau^2},
\qquad
s_i^2=u_i^2+f^2+(q\,|\Delta t_i|/86400)^2.
$$

Here $u_i$ is the reported height uncertainty and $\Delta t_i$ is in seconds. The [Huber loss](https://doi.org/10.1214/aoms/1177703732) has derivative clipped to $[-k,k]$. It limits the influence of large departures. Use $k=+\infty$ for quadratic loss and $\tau=0$ for one common offset with no track adjustments. These are modeling choices. Check residuals by track, date, stage, lake size and processing version. Select scales from independent information or earlier calibration data.

`calibrate` solves each track score conditional on $a$, then finds a root of the profiled intercept score by monotone bracketing. A clipped plateau without a strictly quadratic residual is rejected. With residuals $z_i=(d_i-a-b_{p(i)})/s_i$, freeze weights $w_i=\min(1,k/|z_i|)/s_i^2$ with the unclipped limit at zero. For each track $W_p=\sum_{i\in p}w_i$ and $r_p=1/(1+\tau^2W_p)$. Eliminating the track effects gives

$$
V_a=\left(\sum_p W_pr_p\right)^{-1},
\qquad
\operatorname{Cov}(a+b_p,a+b_q)=r_pr_q V_a+\mathbf 1_{p=q}\tau^2 r_p.
$$

An unseen track has mean shift zero and $r_p=1$. The covariance describes a Gaussian working model with a flat common offset prior and independent Gaussian track effects. Under clipping it is a local approximation. Persistent gauge drift, correlated processing errors and selection can invalidate the nominal intervals. If a product uncertainty already includes common error components, separate them before adding a track prior or floor to avoid double counting.

`predict` subtracts the fitted offset from a later observation, returning stage and a working standard deviation. It requires a time after the latest training gauge or overflight. `difference_sd` propagates the shared correction when differencing two distinct later observations. A common offset cancels completely for a repeated track, even a track unseen in calibration. The remaining independent scatter adds in quadrature.

`evaluate` reserves both timestamps of every evaluation pair and measures signed prediction-minus-gauge bias, RMSE, MAE and coverage of a specified multiple of the working standard deviation. `compare` takes one `LakeScores{count, baseline_rmse, candidate_rmse}` per independent lake on identical held-out observations. It computes the difference in root mean squared errors using either observation weights or equal lake weights **before** taking roots. Deleting a lake removes all its dates from both predictions. If $D_{-j}$ is the resulting difference without lake $j$, the paired jackknife standard error is $\sqrt{(J-1)\sum_j(D_{-j}-\bar D)^2/J}$. Shared regional weather or satellite tracks can correlate lakes. This diagnostic does not cover dependence across such groups.

## Volume change and hypsometry

Use full, comparable footprints. A common additive height datum cancels in a two-date difference. A datum jump, newly exposed islands, changing reservoir boundaries or sedimentation can break that simplification.

```cpp
#include <geography/altimetry/storage.hpp>
#include <geography/altimetry/coverage.hpp>
#include <iostream>

int main() {
  using namespace geography::altimetry;
  std::vector<Survey> prior{{100,8,.3},{101,11,.2},{102,10,.2},{103,14,.3}};
  Hypsometry rating(prior);
  auto change = rating.change(102.5,100.5);
  auto direct = two_point(102.5,100.5,12,9);
  std::array<double,4> random{.1,.1,.2,.2};
  std::vector<std::vector<double>> common{{.5,.5,0,0}};
  std::cout << change.estimate.volume << " hm3 from curve, "
            << direct.estimate.volume << " hm3 from endpoints, endpoint SD "
            << direct.estimate.standard_error(random, common) << " hm3\n";
  std::vector<Reading> passes{{0,102.3,102.7},{10,101.3,101.7},{22,100.3,100.7}};
  Envelope e(passes,.2);
  auto days = e.summarize(101).days_at_or_below;
  std::cout << days.low << " to " << days.high << " days at or below 101 m\n";
  return change.estimate.volume < 0 && days.low <= days.high ? 0 : 1;
}
```

**Two observations.** If area changes linearly with elevation, the signed volume change is $\Delta h(A_0+A_1)/2$. If an effective radius changes linearly, the frustum estimate is $\Delta h(A_0+\sqrt{A_0A_1}+A_1)/3$. Select `Shape::linear_area` or `Shape::linear_radius`. A height in m times an area in km² gives one million m³ per unit, or hm³. `ordered` flags whether the two endpoints can lie on a single nondecreasing area–elevation function. An inconsistent observation is still returned for diagnosis. See [Tortini et al. (2020)](https://essd.copernicus.org/articles/12/1141/2020/) on pairing satellite levels and water extents globally.

**Learn a curve from surveys.** `Survey{height, area, area_sd}` supplies a level, area and strictly positive area scale. `Hypsometry` groups equal levels and uses weighted [pool-adjacent-violators regression](https://www.jstatsoft.org/article/view/v032i05) to minimize $\sum_i (A_i-F(h_i))^2/u_{A,i}^2$ over nondecreasing $F$. This treats measured knot heights as fixed during fitting. Large height errors require a separate errors-in-variables analysis. `area` linearly interpolates between sorted knots. `change` integrates only the intersected portions of each segment. A rising interval of length $d$ inside one segment contributes between $d F_{\rm left}$ and $d F_{\rm right}$ under monotonicity alone. Summing these limits and reversing them on drawdown gives sharp interpolation limits, conditional on fitted areas. They omit measurement error. `height` inverts the integrated piecewise quadratic using volume above the lowest surveyed elevation. Extrapolation is rejected. Absolute water storage needs external information below the observed range.

**Propagate errors.** `Change::gradient` uses the following coordinate conventions.

- For `two_point` use $h_0,h_1,A_0,A_1$.
- For `Hypsometry::change` use $h_0,h_1$, then every measured area in **input order**, then one coordinate per unique knot height in **sorted order**. Equal-height replicates move together.

Endpoint derivatives are the negative starting area and positive ending area for the integrated curve. Within a segment, integrating a linear basis function gives the corresponding area derivative. Multiplying by the negative segment slope gives the derivative with respect to knot translation. Each pooled area derivative is divided among contributing surveys in proportion to their precision. This linearization fixes level order and active pools. When noise can change those sets, perturb the surveys jointly and refit. At a support boundary an outward perturbation is outside the model.

For a gradient $g$, independent standard deviations $s_i$ and additive common error modes $m_j$, `standard_error` returns $\sqrt{\sum_i(g_i s_i)^2+\sum_j(g^\top m_j)^2}$. Each mode represents one independent unit-variance random factor with signed loadings in the coordinate units. Include shared vertical reference, shoreline or coincident area–height errors explicitly. When all target and knot heights move together, the common datum contribution vanishes. Storage differences that reuse a reference date are mutually correlated.

## Between overpasses

`Reading{day, low, high}` gives strictly increasing times in elapsed days and a simultaneous admissible interval at each time. These must come from a declared scenario or jointly justified uncertainty model. Independent pointwise intervals generally lack simultaneous coverage.

For a declared rate limit $R$ in m/day, a continuous $R$-Lipschitz path exists exactly when all pairs satisfy

$$
R\ge\max_{i<j}\frac{\max(0,L_j-U_i,L_i-U_j)}{t_j-t_i}.
$$

`minimum_rate` checks all pairs in quadratic time and returns a witness. Wide intermediate intervals can hide a violation between nonadjacent times. Treat this as a consistency diagnostic. Hydrological evidence must justify a physical rate limit.

The extremal paths are the [McShane-type Lipschitz extensions](https://mathworld.wolfram.com/LipschitzExtensionProblem.html)

$$
\ell(t)=\max_i(L_i-R|t-t_i|),\qquad u(t)=\min_i(U_i+R|t-t_i|).
$$

The pair condition ensures $\ell\le u$, and each extremal path itself satisfies every observation interval and the rate constraint. `Envelope` tightens intervals forward and backward in linear time and rejects infeasibility. Between successive tightened intervals, each extremum has at most two linear pieces. `at` uses binary search within the observed time span. `summarize` integrates those pieces exactly, including crossings of a threshold. Mean stage ranges from the mean of $\ell$ to the mean of $u$. Time at or below a threshold ranges from the duration on $u$ to the duration on $\ell$. These bounds apply only between the first and last readings and can be wide even at accurately measured lakes.

## Research directions and checks

[DAHITI](https://hess.copernicus.org/articles/19/4345/2015/) combines multi-mission altimetry, outlier detection and Kalman filtering. The [2025 NASA inland water level algorithm document](https://ntrs.nasa.gov/citations/20250005550) covers satellite processing and the challenges of generating level records. [Harlan et al. (2026)](https://doi.org/10.1029/2025WR041915) investigate the tradeoff between quality and measurement availability against North American gauges. A [2026 reservoir monitoring study](https://doi.org/10.1029/2025WR041223) couples SWOT observations with an operations model. Operational reconstruction calls for additional inflows, releases, evaporation and operating constraints. See [reservoir operations](../../hydrology/water_security.md) for a complementary water-balance calculation.

The [offline checks](tests/check_altimetry.cpp) cover robust and Gaussian calibration, duplicate pairs, extrapolation, dependence, station holdouts, all weighted isotonic patterns on a small grid, derivatives, stage inversion and direct all-cone comparisons. [Independent field checks](examples/check_swot.py) use separate numerical methods and pinned downloads.
