# What did the rings record at Crazy Jug Canyon?

In 2002, a year with an unusually dry summer, twelve sampled ponderosa pines averaged **18.2% of their own mean annual growth over 1999–2001**. Within five post-event years, eleven of the twelve reached their baseline at least once. Only two reached it for two consecutive years. The site also experienced insect disturbances. These observations alone cannot establish which process limited growth.

This [tree-ring analysis](README.md) asks how well earlier relationships with moisture explain a later period. It uses dated widths measured at one site in Arizona and a coarse drought index constructed independently of the tree rings.

## Reproduce the comparison

Run from the repository root with CMake, a C++20 compiler, Python 3.9+, NumPy, h5py and curl. The first run retrieves about 18 MiB. The script pins all three files by SHA-256 in its [source manifest](examples/check_arizona.py), checks cached files on every run and stops on a digest mismatch. Further runs use that cache. The ordinary CTest suite is offline.

```sh
work=build/earth-next/ecological-resilience
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/ecology -B "$work/guide" -DECOLOGY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/guide" --target example_ecology_arizona check_ecology_tree_rings --parallel 2
ctest --test-dir "$work/guide" --output-on-failure -R '^check_ecology_tree_rings$'
python3 domains/ecology/tree_rings/examples/check_arizona.py \
  --binary "$work/guide/example_ecology_arizona" --cache "$work/data"
```

Expected final line is `Independent checks passed for 401 output rows`. The [C++ driver](examples/arizona.cpp) accepts an aligned panel on standard input. Python decodes the public files, invokes the driver and checks all reported rows. No datasets or precomputed model fits are distributed.

## Data and scope

- **Widths.** Leo O'Neill and Peter Fulé, [Crazy Jug, PIPO, ITRDB AZ618](https://www.ncei.noaa.gov/access/paleo-search/study/38240), NOAA/WDS Paleoclimatology, accessed 18 December 2026 UTC. [NOAA template](https://www.ncei.noaa.gov/pub/data/paleo/treering/measurements/northamerica/usa/az618-rwl-noaa.txt) and [Tucson decadal archive](https://www.ncei.noaa.gov/pub/data/paleo/treering/measurements/northamerica/usa/az618.rwl). The template lists no separate dataset DOI. At 36.462° N, 112.406° W and 2,125 m elevation, the [original study by O'Neill, Fulé and Hofstetter (2023)](https://doi.org/10.3390/f14030444) sampled old ponderosa pines, one core per tree, for a reconstruction of pandora moth outbreaks. Their Table 1 reports 16 of 20 for this site. The raw download has 17 IDs with 4,323 observed widths over 1646–2018, including 47 zeros. We retain all 17 initially. We make no assumption about which series entered the published analysis.
- **Moisture.** Aiguo Dai's [monthly self-calibrated Palmer Drought Severity Index](https://psl.noaa.gov/rest/data.pdsi.html), provided by the [NOAA Physical Sciences Laboratory](https://psl.noaa.gov/), Boulder, Colorado, USA, accessed 18 December 2026 UTC. The [archived field](https://psl.noaa.gov/thredds/dodsC/Datasets/dai_pdsi/pdsi.mon.mean.selfcalibrated.nc.html) covers 1850–2014 on a 2.5° grid, uses Penman–Monteith potential evaporation and has a 1950–1979 calibration period. See [Dai (2011)](https://doi.org/10.1029/2010JD015541). This persistent, dimensionless climate index is only a regional proxy for site moisture.
- **Interpretation.** The field campaign targeted older trees. Surviving sample trees and cores with long measurable histories may differ from trees that died or were never sampled. See [Brienen et al. on sampling biases](https://doi.org/10.1029/2011GB004143). A series ending early establishes only that later widths are unavailable in this file. There are no sampling weights for landscape inference. We have no direct insect damage, competition, stem radii or mortality covariates in these data.

The two ring files are independent encodings of the same field measurements. The script compares every year and ID after converting the Tucson hundredths of a millimeter to millimeters using the 999 terminators. It verifies the climate calendar, units, grid coordinates and data range. The climate file ends in December 2014, so the joint analysis stops that year even though some cores continue to 2018.

## Build a chronology without future normalization

1. Use 1901–1979 for calibration. Require at least 70 observed years and a positive mean for each tree. Sixteen trees qualify. All sixteen cover every calibration year. Divide each tree by its own calibration mean and freeze those denominators. This preserves slow changes including biological aging. A two-sided smoother over 1901–2014 would let later measurements affect calibration.
2. Compute a site mean over available eligible trees with a minimum of ten. Retain zero-width rings and report a robust biweight chronology alongside the mean. The observed depth falls to twelve by 2001. Tree turnover can change site averages. The training mean correlation is 0.530087 and the conventional expressed population signal is 0.947503. At each of the sixteen trees, the strongest first-difference correlation against the other trees in the training record occurs at zero lag over shifts −2 to +2. No dates are altered.
3. Average June, July and August scPDSI at the nearest center, 36.25° N and 111.25° W. As a spatial sensitivity check, also use bilinear interpolation from the four centers enclosing the site. Neither resolves local topography, rooting depth, snowpack or storms.
4. Fit annual growth on an intercept, observed previous growth and summer scPDSI, either concurrent only or through lag two. Use a three-year Bartlett bandwidth for coefficient covariance. All predictors come from the calibration period, leaving 78 and 77 response years respectively. Retain the same fits for 1980–2014.

## Later-year performance

All 35 evaluation years have common support. Each model conditions on realized summer climate and observed previous growth. Errors are in units of the annual site index. Positive bias means overprediction.

| Climate input | Lags in years | RMSE | MAE | Bias |
|---|---|---:|---:|---:|
| Previous growth carried forward | — | 0.266415 | — | — |
| Nearest cell | 0 | 0.210669 | 0.172914 | +0.080221 |
| Nearest cell | 0–2 | 0.209235 | 0.171294 | +0.084485 |
| Bilinear | 0 | 0.211636 | 0.172609 | +0.086378 |
| Bilinear | 0–2 | 0.209237 | 0.170513 | +0.088776 |

Including the current moisture index reduces error relative to carrying last year's growth forward. Two additional lags reduce the nearest-cell RMSE by just 0.001434. This small difference is weak evidence for preferring the larger model. The short holdout includes dependent observations, and all four regressions tend to overpredict. This is a historical timing split. The current archive reflects retrospective field sampling and climate reprocessing. A real-time forecast would need climate inputs available at the issue date.

The nearest-cell two-lag model gives a persistence coefficient of 0.5897. The climate coefficients are 0.06121, −0.00036 and 0.01617 with calendar-time standard errors 0.00918, 0.01461 and 0.00929. The model's response one year after a one-unit index increase is **0.03574**, even with the direct one-year coefficient near zero. The prior growth term carries much of the initial response forward. A delayed association can emerge from persistence alone.

## Observed dry summers

Define dry spells by a June–August mean at or below −2 in the nearest cell. This illustrative threshold yields four isolated one-year events in the later period. For each tree require all three preceding years, a positive prior mean and the event observation. A recovery requires two consecutive post years at or above that prior mean. Stop observation before the next qualifying event or at the end of the joint record. Treat further growth as unknown for this calculation.

| Year | Summer scPDSI | Eligible | Complete through available horizon | Event / prior mean on complete trees | Recovered by year 5 among eligible trees |
|---:|---:|---:|---:|---:|---:|
| 1989 | −3.089 | 14 | 13 | 0.8101 | 3–4 of 14 |
| 1996 | −3.553 | 13 | 12 | 0.5505 | 0 of 13 |
| 2002 | −5.075 | 12 | 12 | 0.1817 | 2 of 12 |
| 2012 | −2.878 | 12 | 12 | 0.9045 | 1–12 of 12 |

Only two years of joint follow-up exist for 2012. One tree already meets the target. All eleven others could still meet it by year five. Counting them as failures would give a misleading rate. For 1996 the missing late observation cannot complete a run because of the preceding observed value.

For the 2002 event, the mean of the twelve tree-specific growth ratios from event year through post year five is **0.182, 0.778, 0.452, 1.240, 0.730, 0.495**. The site average exceeded one in 2005, yet few trees sustained a return. A whole-tree bootstrap with 20,000 draws, seed 9876 and a 95% maximum-deviation band gives a common half-width of 0.226 across the six coordinates. This conditional calculation measures sensitivity to resampling these trees. Shared exposure and purposive selection preclude interpreting the band as uncertainty for all trees on the plateau.

Changing one recovery criterion at a time for 2002 gives the following results. All twelve trees have complete follow-up.

| Pre-event baseline | Required fraction | Consecutive years | Trees meeting the target by 2007 |
|---|---:|---:|---:|
| 1999–2001 | 100% | 2 | 2 |
| 1999–2001 | 100% | 1 | 11 |
| 1999–2001 | 90% | 2 | 3 |
| 1997–2001 | 100% | 2 | 1 |

The large change from eleven to two when requiring a second year shows why a single good growing season is weak evidence of a sustained recovery.

## Recursive climate comparison

For the nearest-cell two-lag fit, start from measured 2001 growth. Project from 2002 through 2007 once with observed climate and once with **only** the 2002 driver replaced by zero. Later growth observations never enter the recursion. Values here use the frozen calibration normalization, which differs from the local three-year denominator above.

| 2002–2007 quantity | 2002 | 2003 | 2004 | 2005 | 2006 | 2007 |
|---|---:|---:|---:|---:|---:|---:|
| Observed growth index | 0.091 | 0.444 | 0.273 | 0.738 | 0.448 | 0.319 |
| Projection with observed driver | 0.454 | 0.553 | 0.578 | 1.006 | 0.952 | 1.002 |
| Projection with neutral 2002 driver | 0.765 | 0.734 | 0.767 | 1.117 | 1.018 | 1.040 |

The cumulative modeled difference, observed-driver minus neutral-driver, is −0.897 growth-index years with a shared-parameter standard error of 0.185. Both paths substantially overpredict several years. Setting one value of a persistent drought index to zero while keeping subsequent values unchanged is a statistical perturbation. It does not describe a physically simulated hydrological history. The large residuals, omitted disturbances and uncertain lag response rule out interpreting the model difference as a causal loss estimate.

## Independent numerical controls

The Python calculation uses a dense SVD least-squares fit and the full pairwise Bartlett kernel on observed dates. It differentiates explicit impulse polynomials by complex steps, solves both six-year projection systems as dense triangular equations, recomputes all holdout predictions and enumerates binary completions of missing recovery years. It also recomputes the robust chronology and crossdating correlations with NumPy. Deterministic outputs must agree within $2\times10^{-10}$ absolute and relative tolerance. The independent 50,000-draw bootstrap uses a different generator and must match each band radius within 0.03. The [offline tests](tests/check_tree_rings.cpp) add synthetic missing calendars, growth and climate scaling, rank failures, lag signs and exact recovery bounds.
