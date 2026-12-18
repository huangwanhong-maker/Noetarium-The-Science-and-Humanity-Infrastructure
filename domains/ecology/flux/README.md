# How much carbon did a tower observe?

Eddy covariance gives an estimate of **net** exchange. A carbon budget
usually also contains imputed intervals. Separating respiration from
photosynthesis requires further assumptions even at times with a good
measurement. `ecology::flux` keeps those three questions separate.

The [Harvard Forest case](harvard.md) uses 32 full years of hourly
records. In 2023, only 2,683 of 8,760 hours pass the main observation
screen. One gap lasts over four months. The error on shorter test outages
understates the difficulty of reconstructing a full season.

Link the C++20 target `ecology::flux`. Start with interval means from
a processed tower product.

| Question | Interface |
|---|---|
| Which intervals qualify, and how does exchange vary with weather and season? | [`exchange.hpp`](include/ecology/flux/exchange.hpp) |
| How much of the total comes from missing intervals, and how sensitive is it to their treatment? | [`gaps.hpp`](include/ecology/flux/gaps.hpp) |
| Which respiration and uptake trajectories give the same net exchange? | [`bounds.hpp`](include/ecology/flux/bounds.hpp) |

## Units and observation support

Use `Record{start, exchange, temperature, light, friction, accepted}`.

* `start` is a Gregorian interval start on a uniform local standard
  clock. The API uses `std::chrono::sys_time<std::chrono::minutes>` as
  that clock. Convert local daylight saving times first. Keep every slot
  on a regular grid for reconstruction. Use `std::nullopt` for missing
  readings and an explicit cadence in minutes that divides 1,440.
* Net ecosystem exchange (NEE) is positive for a flux **to the
  atmosphere**. Supply µmol CO₂ m⁻² s⁻¹ including relevant canopy storage
  corrections. The turbulent flux alone may miss changes in CO₂ stored
  between ground and sensor. Never add storage twice.
* Temperature is in °C. Light is nonnegative photosynthetic photon flux
  density (PPFD) in µmol photons m⁻² s⁻¹. Friction velocity $u_*$ is
  in m s⁻¹. Instrument flags, calibration, spike removal and the
  distinction between original and filled fluxes belong upstream.
* Set `accepted=false` to exclude a flux, including any temporarily
  withheld observation. `screen` keeps an available, accepted measurement
  with known $u_*$ at least the chosen threshold. The threshold applies
  both day and night. Weak turbulence can compromise representativeness.
  Use site evidence to define plausible thresholds and repeat the whole
  fit. This interface accepts thresholds and leaves their estimation
  to the investigator. See the [FLUXNET processing description](https://fluxnet.org/data/fluxnet2015-dataset/data-processing/)
  for a broader pipeline including threshold estimation.
* A measurement characterizes a changing upwind source area. A tower
  flux per unit area cannot simply be multiplied by the area of a forest
  inventory. [The 2026 flux footprint review](https://doi.org/10.1111/gcb.70887)
  discusses matching satellite, model and tower support. For changes in
  measured tree stocks see [forest inventories](../forest/analysis/).
  Reconciling these with atmospheric exchange also requires other pools
  and lateral flows, including removals.

## Fit a seasonal response

`fit(records, threshold, options)` requires increasing timestamps but
allows gaps. Only retained NEE with both meteorological drivers enters.
`predict` returns respiration $R$, positive gross uptake $G$ and
`net()` equal to $R-G$. This convention makes a negative NEE a net uptake.

The model uses a periodically varying respiration rate at 10 °C,
$R_{10}(s)$, and a periodically varying light-saturated capacity $A(s)$.
Here $s$ is elapsed fraction of the calendar year, accounting for leap
years. Both amplitudes linearly interpolate nonnegative coefficients
at equally spaced knots, wrapping to January 1.

$$
R=R_{10}(s)\exp\left[E_0\left(\frac{1}{56.02}
              -\frac{1}{T+46.02}\right)\right],\quad
G=A(s)\frac{q}{K+q},\qquad q=\max(0,\mathrm{PPFD}-q_0).
$$

1. For PPFD at most $q_0$, fit the Lloyd–Taylor temperature response
   against observed NEE. Temperatures must exceed −46.02 °C.
2. Extrapolate this respiration model into the light. Fit the saturating
   response to $R-\mathrm{NEE}$ for the remaining observations. Negative
   targets stay in the fit. Only the fitted amplitudes are constrained.
3. For each candidate sensitivity $E_0$ or half-saturation $K$, solve
   nonnegative least squares, penalized by
   $\lambda\sum_j(a_{j+1}-a_j)^2$ including the wraparound edge.
   Keep the first candidate attaining the smallest penalized sum.
   `Profile` reports every objective, the selected index, unpenalized
   residual sum of squares, counts and the sum of the interpolation
   weights assigned to each knot before applying the driver response.

Defaults are 24 knots, $\lambda=10$, $q_0=10$, $E_0$ from 50 to 450 K by
25 K and $K$ from 100 to 900 by 50 in PPFD units. These are declared
illustrative settings. Check profile flatness, boundary optima and local
support. Having at least as many rows as knots in each stage is a basic
screen. A poorly observed season can still be determined mostly by the
penalty, and a single temperature or light level cannot establish the
shape. The penalty is applied to the sum of errors, so its strength
relative to the observations changes with sample size.

The implementation exploits two nonzero interpolation entries per row.
For the penalized quadratic system $X^\top X+\lambda D^\top D=LL^\top$,
solve $Lb=X^\top y$ and pass the compact problem
$\min_{a\ge0}\|L^\top a-b\|^2$ to Tyche's active-set solver. This has the
same minimizer. The small normal system can lose precision in ill-scaled
or poorly supported designs. The [independent check](examples/check_harvard.py)
uses the full augmented matrix in SciPy.

The approach adapts the [nighttime method of Reichstein et al.](https://doi.org/10.1111/j.1365-2486.2005.001002.x)
and the idea of a [daytime light-response curve](https://doi.org/10.1111/j.1365-2486.2009.02041.x).
The fixed sensitivity and periodic amplitudes here pool multiple years.
Short-window fits can separate short-term temperature responses from
seasonal changes. Vapor pressure deficit, soil moisture and interannual
phenology can all matter. This small model omits them. Its fitted
activation parameter is an effective curve shape.

## Reconstruct an interval budget

```cpp
#include <ecology/flux/gaps.hpp>
#include <iostream>

int main() {
  using namespace ecology::flux;
  using namespace std::chrono;
  // An already fitted response, flat over the seasons for this example.
  Partition m{10., {{2.,2.,2.,2.},150.}, {{10.,10.,10.,10.},400.}};
  Time first = sys_days{year{2020}/1/1};
  std::vector<Record> data;
  for (int hour=0; hour<48; ++hour) {
    const bool lit = hour%24 >= 6 && hour%24 < 18;
    data.push_back({first+hours(hour), lit ? -4. : 2., 10.,
                    lit ? 410. : 0., .5});
  }
  data[36].exchange.reset();
  auto series = reconstruct(data, 60, m, .2, Match{2.5,50.,{1},8,2});
  const auto& gap = series.slots[36];
  std::cout << gap.count << ' ' << gap.net.value() << '\n';
  auto total = budget(series);
  std::cout << total.observed << ' ' << total.matched << ' '
            << total.net.value() << ' ' << total.correction.value() << '\n';
}
```

At noon of day two the response predicts −3. Eighteen would-be daylight
slots lie from noon of day one through the end of day two, counting the
missing target. The 17 observed neighbors each differ from the model by
−1, giving a reconstructed value of −4. The 48 hours include 47 measured
slots and one matched slot. Integrated exchange is −2.0755008 g C m⁻².

`reconstruct` first predicts every slot having both drivers, then looks
for **original, screened** observations similar to each gap. A donor
must be in the same dark or light regime, within the PPFD and temperature
tolerances, and within a symmetric time window. The default search uses
±7, ±14 and ±28 days in order. The first window with at least eight donors
from three distinct calendar days wins. Set `Match::windows` empty for a
model-only fallback. The procedure is retrospective. Future observations
can be donors, so this is unsuitable for a real-time forecast.

For a model $f$ and target $t$, `Slot::net` uses

$$
\widehat N_t=f_t+\frac{1}{n}\sum_{i\in D_t}(N_i-f_i).
$$

`Slot::direct` uses the same donors' mean without the model correction.
The two estimates coincide if predicted exchange is constant throughout
the match. If no suitable donor set exists, both fall back to $f_t$.
When drivers are missing, an observed flux survives but an unobserved
flux remains unresolved. This is a weather-matching variant inspired by
marginal distribution sampling. It exposes the effect of transferring
residuals instead of raw rates. Model bias can persist under either rule.
See [evidence of radiation-related bias](https://doi.org/10.1038/s41598-023-28827-2)
for northern sites.

Each rate contributes $12.011\times10^{-6}\,\Delta t$ times its value
in g C m⁻², with $\Delta t$ in seconds. `budget` reports counts,
the longest gap in slots, measured carbon and imputed carbon.
`net` and `direct` are absent if any slot remains unresolved.
With a model prediction everywhere, the explicit discrepancy is

$$
\mathrm{correction}=\mathrm{net}-(R_{\rm total}-G_{\rm total}).
$$

This term includes both observed model errors and transferred residuals.
It prevents misreporting gross fluxes as an exact partition of the
reconstructed net. `shift_per_unit` gives the change in total carbon for
a +1 rate shift applied only to filled intervals.

## Distinguish three sources of uncertainty

**Short-term repeatability.** `paired_days` compares eligible measurements
24 hours apart at the same clock time, with the same regime and default
driver tolerances of 2.5 °C and 50 PPFD units. Pair greedily in time,
using each reading once. Separate results for dark and lit conditions
report pair count, mean later-minus-earlier change, sample standard
deviation of changes divided by $\sqrt{2}$, and the analogous scale after
subtracting the modeled change. A scale needs at least two pairs. This
approach draws on [Hollinger and Richardson](https://research.fs.usda.gov/treesearch/21276).
Interpreting the scale as single-measurement error requires similar true
fluxes and independent equal-variance errors. Biological change, wind,
different footprints and autocorrelation weaken that interpretation.

**Donor uncertainty.** For $m$ distinct days, $n$ donors and donor
residuals $e_i$, the squared `cluster_se` of a matched correction is

$$
\frac{m}{m-1}\sum_{d=1}^m
\left[\frac{1}{n}\sum_{i\in d}(e_i-\bar e)\right]^2.
$$

This is a day-clustered estimate of uncertainty in the correction mean.
It treats days as independent and the fitted response and matching
rule as fixed. It excludes prediction noise at the target. Do not sum
these variances to form an annual uncertainty interval. Different gaps
can share donors.

**Performance on unseen intervals.** Hide complete blocks before donor
selection, keep fitting, calibration and evaluation periods separate and
call `score` on aligned observed and predicted rates. Both totals must
refer to the same supported slots. `calibrate` ranks absolute block mean
errors. For $n$ calibration blocks and desired coverage $p$, the radius is
order statistic $\lceil(n+1)p\rceil$. A rank above $n$ leaves the radius
absent. `carbon_interval` applies that mean error to the predicted sum for
the specified slot count and cadence. This split conformal calculation
requires exchangeable block errors for its marginal coverage guarantee.
Seasonality, changing gaps and shared donors can violate this condition.
Report actual later coverage and missing support. See [Barber et al. on
dependence and distribution shifts](https://par.nsf.gov/servlets/purl/10433171).

## Which gross fluxes are compatible with a fixed net?

A common change to both respiration and uptake leaves NEE unchanged.
[Evidence for daytime inhibition of respiration](https://doi.org/10.1038/s41559-019-0809-2)
motivates testing the nighttime extrapolation.

```cpp
#include <ecology/flux/bounds.hpp>
#include <iostream>

int main() {
  using namespace ecology::flux;
  std::vector<Constraints> seq{
    { 2.,2.,{1.,2.},{0.,0.}},
    {-1.,2.,{0.,2.},{0.,3.}},
    {-1.,2.,{0.,2.},{0.,3.}},
    {-1.,2.,{0.,2.},{0.,3.}},
    { 2.,2.,{1.,2.},{0.,0.}}
  };
  auto range = bounds(seq, 60, .5);
  if (!range) return 1;
  for (auto p : range->lower) std::cout << p.respiration << ' ';
  std::cout << '\n';
}
```

The lowest feasible respiration path is 2, 1.5, 1, 1.5, 2. The highest is
constant at 2. For each slot supply `Constraints{net, baseline, respiration,
uptake}` with nonnegative lower and upper bounds on the gross rates.
Writing $N=R-G$, intersect the allowed $R$ interval with $N$ plus the
allowed $G$ interval. Subtract the baseline respiration to obtain an
interval for the correction $d$. The optional `max_change` constrains
$|d_i-d_{i-1}|$ per slot. It defaults to infinity.

Propagate each interval to its neighbor expanded by the change limit
and intersect, first forward and then backward. On a path this leaves
the exact feasible intervals. Their lower endpoints satisfy both
directions of the change constraint simultaneously, as do their upper
endpoints. Adding back baseline respiration therefore gives two feasible
trajectories attaining all lower and all upper component totals. This
takes linear time. An empty optional indicates incompatible constraints.
The resulting ranges are conditional on the supplied net and assumptions.
There is no probabilistic interpretation.

## Further directions

* [Deep ensembles for gap uncertainty](https://doi.org/10.1016/j.agrformet.2025.110558)
  and [boosted trees with satellite covariates](https://doi.org/10.1016/j.agrformet.2025.110987)
  offer richer predictors. Compare their errors on complete outages
  and integrated budgets as well as individual hours.
* [Physics-informed carbon partitioning](https://doi.org/10.1111/gcb.70886)
  uses additional structural constraints. Independent measurements or
  assumptions are still needed to separate the gross fluxes. Some
  [wavelet and conditional sampling methods](https://doi.org/10.1016/j.agrformet.2025.110684)
  exploit high-frequency data lost in hourly means.
* The [Harvard Forest study](harvard.md) gives a tested workflow,
  independent calculations, and a case with too little evidence to
  calibrate a finite interval for a long outage.
