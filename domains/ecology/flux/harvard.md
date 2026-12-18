# Forest carbon exchange through a long spring gap

How well can a forest's net carbon uptake be inferred from intermittent
tower measurements? At Harvard Forest in 2023, the main screen retains
only **2,683 hourly observations**. About 69% of the year needs an
estimate. A seasonal response and a local weather correction reconstruct
−386.7 g C m⁻² for the year, including −266.6 from filled hours. The
release's own filled series integrates to −505.7 g C m⁻². Both include
model assumptions.

A crucial caveat is the **2,965-hour gap under this screen**. Hiding
short runs elsewhere in the record gives a misleading impression of
performance during a gap this long. We therefore test both seven-day and
120-day omissions on later years.

## Run the case

Use CMake and a C++20 compiler with the [ecology dependencies](../README.md#3-dependencies)
initialized. The optional comparison uses Python 3 with NumPy, SciPy and
pandas. The first download uses curl. From the repository root run

```sh
b=build/earth-next/eco-flux
mkdir -p "$b/tmp"
export TMPDIR="$PWD/$b/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/ecology -B "$b/gcc" -DCMAKE_BUILD_TYPE=Release -DECOLOGY_CHECKS=ON
cmake --build "$b/gcc" --target check_ecology_flux example_ecology_harvard
ctest --test-dir "$b/gcc" -R '^check_ecology_flux$' --output-on-failure
python3 domains/ecology/flux/examples/check_harvard.py \
  --binary "$b/gcc/example_ecology_harvard" --cache "$b" --fetch
```

Omit `--fetch` to repeat the analysis offline using the cached file.
[The Python reader](examples/check_harvard.py) checks the SHA-256 of
`hf004-02-filled.csv`, cached as `hf004-02.csv`, before processing.
The expected hash is
`bdbe8c3580b3ae8008d767d0890d4883fa31446f863b7821b1333fca1a2c57df`.
The source URL could change when a later release is published. The hash
check intentionally fails if the contents change. The example was
verified with NumPy 2.1.3, SciPy 1.15.3 and pandas 2.2.3.

## Data and attribution

Munger W and Wofsy S (2024), [Canopy-Atmosphere Exchange of Carbon,
Water and Energy at Harvard Forest EMS Tower since 1991](https://doi.org/10.6073/pasta/56c6fe02a07e8a8aaff44a43a9d9a6a5),
Harvard Forest Data Archive HF004 version 36, Environmental Data
Initiative. The [archive notes](https://harvardforest1.fas.harvard.edu/exist/apps/datasets/showData.html?id=hf004)
credit the Harvard Forest Long Term Ecological Research program, describe
site instruments and data flags and release the data under CC0 1.0.

Use the hourly table `hf004-02`. The reader verifies consecutive hourly
timestamps on local standard time (UTC−5), omits the partial year 1991,
and keeps **280,512 intervals** from 1992 through 2023. The full grid
has no missing timestamps. The measurements themselves have many gaps.

| Quantity | Fields and treatment |
|---|---|
| Observed NEE | Use finite `obs.nee`, the flux including storage, with `c.flag1` and `c.flag2` both zero. No model-filled NEE enters training or scoring. |
| Turbulence | Convert `ustar` from cm s⁻¹ to m s⁻¹ and apply the indicated threshold to every observed interval. |
| Air temperature | Use the complete `ta.27m.filled` series in °C. The observed channel is absent at 79,474 timestamps. |
| Light | Use `par.28m.filled` in µmol photons m⁻² s⁻¹. Set 238 negative readings to zero. The observed channel is absent at 44,448 timestamps. |
| Comparison product | Integrate the supplied `nee` series separately. Its estimates share the tower measurements and constitute a comparison between workflows. |

The release supplies 114,479 finite observed NEE entries over the 32
full years. Of these, 17,969 occur where the storage-adjustment flag
is set. The conservative primary selection retains **96,510** before any
additional turbulence screen. This choice can remove useful information.
For example, 2011 contributes no NEE under this screen. The screen does
not imply sensor failure throughout an excluded period.

The observed NEE channel in these years already has no finite values below
0.20 m s⁻¹. Lower thresholds cannot recover observations missing from the
archive. The three screens below illustrate sensitivity to stricter
filtering. None is an estimated site threshold.

## Training and reconstruction

1. Fit the [seasonal model](README.md#fit-a-seasonal-response) on the
   1992–2011 records only. The default uses 24 cyclic knots and a
   temperature response estimated from dark intervals. Refit for each
   turbulence threshold.
2. Keep the fitted model fixed. Use 2012–2017 for calibrating block errors
   and 2018–2023 for evaluating them. Separately reconstruct each full
   year 2012–2023 using all of that year's accepted observations.
3. Use the same temperature and light inputs in all exercises. These
   include archive fills. The experiment asks about **missing carbon
   flux with weather available**. It does not simulate losing every
   tower channel at once. For local matching, observations on either
   side of a gap may be donors within the same calendar year.

| Minimum $u_*$ (m s⁻¹) | Dark fit rows | Lit fit rows | Temperature shape (K) | Half light above threshold | 2018–23 mean reconstructed annual NEE |
|---:|---:|---:|---:|---:|---:|
| 0.20 | 25,874 | 31,604 | 125 | 500 | −345.8 |
| 0.35 | 18,111 | 26,696 | 100 | 500 | −331.7 |
| 0.50 | 11,388 | 19,814 | 75 | 450 | −276.1 |

The last column is in g C m⁻² yr⁻¹. Positive means release to the
atmosphere. The archive's filled series averages −417.1 over these six
years. Available hours change as the threshold changes, including the
balance of dark and lit observations. A lower error on a stricter subset
alone cannot establish a better threshold.

## Test outages, with 0.20 m s⁻¹ as the main screen

**Seven-day outages.** Withhold days 11–17 of every month
simultaneously, then reconstruct without those NEE labels. Evaluate a
month if it contains at least 24 accepted measurements inside the hidden
week. There are 53 calibration blocks and 50 later test blocks. Of 4,372
test hours with reference NEE, 2,457 find enough weather matches. The
others fall back to the seasonal model.

| Predictor | Mean error | Hourly RMSE | Calibrated radius for block means | Later blocks inside |
|---|---:|---:|---:|---:|
| Seasonal model only | +0.060 | 3.152 | 2.614 | 47/50 |
| Local mean when matched | −0.090 | 3.137 | 2.225 | 47/50 |
| Model plus mean donor residual | −0.159 | 3.103 | 2.527 | 48/50 |

All errors are predicted minus observed in µmol CO₂ m⁻² s⁻¹. The first
two numerical columns weight supported hours equally. The last two
give each eligible calendar block one score, its absolute mean error
on the supported slots. The nominal 90% radius is the 49th smallest of
53 calibration scores. The corrected estimate has the lowest hourly RMSE
but the largest absolute bias of the three. A smaller hourly RMSE alone
cannot establish a better annual budget.

**Long spring and summer outages.** As a separate stress test hide
April 15 through August 12 inclusive, 120 days spanning canopy emergence.
This window resembles a major gap in the record. Each year needs at least
240 eligible hourly observations inside it. Only five calibration and five
later years qualify. There are 6,151 held-out later observations but only
517 can use local weather matches. Even the widest donor search extends
only 28 days to either side of the target hour.

| Predictor | Mean error | Hourly RMSE |
|---|---:|---:|
| Seasonal model only | −0.778 | 4.301 |
| Local mean when matched | −0.861 | 4.305 |
| Model plus mean donor residual | −0.830 | 4.304 |

All three give too much net uptake on average over the available
observations. The two exercises cover different dates and observations,
so the gap in errors cannot be attributed to duration alone. A finite
90% rank cutoff would require the sixth of only five calibration values.
The C++ result leaves the radius absent. The example's interchange format
prints −1 for unavailable radius and coverage count.

Neither experiment observes the true NEE during an actual outage.
The 2023 long window has only 13 eligible hours and contributes no long
test score. Missingness can depend on turbulence, water on instruments,
season or other conditions that alter the flux. Blocks can be correlated
and neighboring gaps can share donors. The reported coverage is a
retrospective diagnostic without a guarantee about future years or
annual sums.

## What enters the 2023 budget?

| Minimum $u_*$ | Observed hours | Matched hours | Model only | Observed carbon | Filled carbon | Reconstructed NEE |
|---:|---:|---:|---:|---:|---:|---:|
| 0.20 | 2,683 | 2,716 | 3,361 | −120.0 | −266.6 | −386.7 |
| 0.35 | 2,107 | 2,953 | 3,700 | −120.4 | −255.1 | −375.5 |
| 0.50 | 1,476 | 2,879 | 4,405 | −80.5 | −215.0 | −295.5 |

Carbon totals are in g C m⁻², rounded individually. At 0.20 the longest
gap runs from April 10 at 20:00 through August 12 at 08:00, with times
labeling interval starts. The archive includes 347 finite observed
channel entries within that period that the adjustment flag excludes.
As a sensitivity check, **retain the same fitted model** and re-admit
all 2023 finite `obs.nee` entries with the model-fill flag zero,
regardless of the storage-adjustment flag. The number of eligible hours
rises to 3,213, the longest gap falls to 1,204 hours, and the reconstructed
total becomes −406.7. This is a change in observation selection, with no
substitution of the archive's filled NEE.

Two other checks address distinct uncertainties.

* In the primary reconstruction, a systematic +0.5 µmol CO₂ m⁻² s⁻¹
  shift in the 6,077 filled slots alone would move annual NEE by
  **+131.4 g C m⁻²**. This is a sensitivity scenario.
* The same-clock-time 24-hour comparison yields 266 disjoint dark pairs
  and 119 lit pairs. The raw single-observation repeatability scales are
  2.061 and 2.304 µmol CO₂ m⁻² s⁻¹ respectively. After subtracting
  modeled changes the scales are 2.076 and 2.335. These estimates include
  unmodeled changes in the ecosystem and atmosphere. They cannot detect
  a shared bias across all observations.

## Identical modeled NEE, different gross fluxes

For the main screen, the smooth seasonal model alone predicts respiration
of 1,215.0 and gross uptake of 1,485.6 g C m⁻². The resulting net is
−270.7. Adding the integrated disagreement of −116.0 from measured fluxes
and donor residuals gives the reconstructed −386.7.

For an identifiability exercise, keep the smooth model's NEE fixed at
**every** hour. Allow respiration to range from 75% to 100% of its
prediction and uptake from zero to the predicted value. Limit the
hour-to-hour change in the respiration adjustment to 0.25 µmol CO₂ m⁻² s⁻¹.
The zero gross uptake bound at night forces the two curves back to the
original respiration. The [path constraints](README.md#which-gross-fluxes-are-compatible-with-a-fixed-net)
admit annual respiration anywhere from 1,101.1 to 1,215.0 and gross
uptake from 1,371.7 to 1,485.6. Both decrease together, leaving the same
modeled NEE. These illustrative constraints neither establish the amount
of daytime inhibition nor force a noisy raw observation to fit a
nonnegative gross exchange model.

## Independent verification

[The C++ driver](examples/harvard.cpp) returns the shape profiles,
coefficients, seasonal support, annual accounts, validation blocks and
bounds. The Python calculation checks all three thresholds using

* dense circular interpolation and SciPy nonnegative least squares on
  the augmented observation matrix for each candidate shape,
* a multidimensional range query by weather and hour, followed by exact
  matching and calendar-day aggregation,
* independently integrated annual carbon, repeated-day differences,
  masked block totals, squared errors, interval ranks and test coverage,
* a sparse HiGHS program with one decision variable per hour to maximize
  the common decrement in gross uptake and respiration under the same
  path constraints.

The separate [offline tests](tests/check_flux.cpp) include known seasonal
responses, missing drivers, masked observations, stable endpoints and
exhaustive enumeration of short feasible and infeasible paths.
