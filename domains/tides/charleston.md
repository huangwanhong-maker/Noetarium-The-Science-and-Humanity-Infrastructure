# Coastal high waters at Charleston, South Carolina

How well does one year of observations predict the next two? How much does a count of high waters depend on how often the gauge is read, or on which surges coincide with high tides?

In this example **7 of 704** usable 2024 tidal cycles have an hourly observation strictly above 0.570 m relative to mean higher high water (MHHW). The independent combination of 2024 predicted highs with the two previous years' measured skew surges estimates **14.55** such cycles. Seasonal grouping and denser observations narrow only part of the difference. The calculations are retrospective comparisons on one gauge.

## Reproduce

From the repository root with the pinned Calx module, CMake, C++20, Python 3.10+, SciPy, NumPy and curl, run

```sh
work=build/charleston
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/tides -B "$work" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work" --target example_tides_charleston --parallel 2
python3 domains/tides/examples/charleston.py "$work/example_tides_charleston" \
  "$work/data" --fetch --fine
```

Remove `--fetch` for cached replay. Omit `--fine` to skip the twelve additional six-minute files. The [reader and reference](examples/charleston.py) verifies every file by SHA-256. The [C++ driver](examples/charleston.cpp) outputs coefficients, covariance matrices, all later predictions, cycles including exclusion flags via missing peak fields, and threshold comparisons. No external data are needed by the ordinary [module checks](README.md).

### Data decisions

* [NOAA Center for Operational Oceanographic Products and Services, station 8665530](https://tidesandcurrents.noaa.gov/stationhome.html?id=8665530), Charleston, SC. [CO-OPS Data API](https://api.tidesandcurrents.noaa.gov/api/prod/), retrieved 18 December 2026 UTC. Use `hourly_height` and hourly `predictions` for 2022, 2023 and 2024, all in meters relative to MHHW, GMT, with year boundaries at 00:00. Check every scheduled time, including 29 February 2024. Follow the [response flags](https://api.tidesandcurrents.noaa.gov/api/prod/responseHelp.html). Reject inferred and limit-flagged levels, leaving 8,747, 8,751 and 8,782 hours respectively. Use unweighted hourly fits.
* Read speeds only from the [harmonic metadata](https://api.tidesandcurrents.noaa.gov/mdapi/prod/webapi/stations/8665530/harcon.json?units=metric). No station amplitude or phase enters the fitted models. The NOAA series is an externally supplied prediction for comparison and for defining tidal cycles. Its astronomical convention and site calibration differ from the fitted series.
* The [station inundation history](https://tidesandcurrents.noaa.gov/inundationdb/inundation.html?id=8665530) gives the National Ocean Service minor threshold as 0.570 m over MHHW. Fix that number for this study. Applying a +0.10 or +0.20 m vertical shift to all peaks is equivalent to testing 0.470 or 0.370 m. These illustrative scenarios preserve the oscillations and the surge distribution. They have no assigned year or scenario probability.

## Predicting water levels

Use an intercept and eight lines M2, S2, N2, K2, K1, O1, P1 and Q1. The extended model adds M4, M6, MK3, S4, MN4, NU2, MU2, 2N2, SA, SSA and L2. The robust version fits all 19 lines with a fixed 0.18 m Huber cutoff. Time zero is 1 January 2022 at 00:00 GMT. Treat hourly samples as point values. No dynamic nodal correction or external meteorology is used. The annual and semiannual terms may absorb seasonal weather. The span includes just one annual cycle.

Estimate each model once on 2022. A second baseline adds the 2022 mean gauge-minus-prediction residual of **0.18566 m** to every later NOAA prediction. This accounts for a persistent mismatch in mean level without identifying its cause. Use the same usable hours within a year for all errors.

| Predictor | 2023 gauge RMSE (m) | 2024 gauge RMSE (m) | 2023 RMS difference from NOAA (m) | 2024 RMS difference from NOAA (m) |
|---|---:|---:|---:|---:|
| Eight lines | 0.17285 | 0.18203 | 0.21501 | 0.21439 |
| Extended | 0.14701 | 0.16662 | 0.19528 | 0.19614 |
| Robust extended | 0.14867 | 0.16571 | 0.19289 | 0.19383 |
| NOAA prediction | 0.25552 | 0.23415 | 0 | 0 |
| NOAA plus frozen offset | 0.14413 | 0.15095 | 0.18566 | 0.18566 |

The offset adjustment is the strongest of these gauge comparisons. Meteorological and oceanographic departures from a harmonic tide can dominate the difference between methods. The robust fit clips 1,633 training residuals, giving an M2 amplitude of 0.75423 m versus 0.75159 m for ordinary extended regression. The reference uses SVD least squares, SciPy Huber optimization, an active-set refit and direct lagged products at a bandwidth of 24 hours. It checks every fitted coefficient, covariance entry and **52,599** usable predictions across the three models as well as predictions for the excluded hours.

## Pairing peaks

Use [consecutive predicted lows](analysis.md#peaks-surges-and-missed-cycles) within each calendar year. Retain only complete observed cycles with neither measured boundary tying the maximum. Record the month of the predicted high in GMT. Excluding unusable cycles can bias the comparison if missingness is associated with storms.

| Year | Bracketed | Missing observations | Maximum at a boundary | Used | Peak hours differ |
|---|---:|---:|---:|---:|---:|
| 2022 | 704 | 11 | 1 | 692 | 115 |
| 2023 | 705 | 8 | 0 | 697 | 134 |
| 2024 | 706 | 2 | 0 | 704 | 123 |

Freeze the 2024 hourly brackets for a sampling comparison. Retrieve 87,840 `water_level` values at six-minute spacing. Require verified records with all flags zero, excluding 13. Every coincident hourly value and its usability agree. In the 694 complete pairs the finer grid raises the median peak by 0.009 m, with a maximum increase of 0.063 m. The number above 0.570 m rises from 7 to 8, above 0.470 m from 19 to 20 and above 0.370 m from 50 to 53. This changes the sampling of measured peaks only.

## Dependence and high water

Combine the 704 predicted highs from usable 2024 cycles with the **1,389** measured skew surges from 2022–23. Preserve the millimeter precision of the source and test strict exceedance. Compare one pooled distribution with twelve separate month-specific comparisons. Within each group use the group's empirical marginal distributions and either independent pairing or the two [extreme pairings](analysis.md#from-peak-observations-to-risk). Sum the expected counts across months. The reference enumerates the Cartesian product for independence and computes the largest matching deficit over nested threshold neighborhoods for each bound.

| Shift (m) | Hourly count | Pooled min / independent / max | Monthly min / independent / max |
|---:|---:|---:|---:|
| 0 | 7 | 0.51 / 14.55 / 89.01 | 0.52 / 13.01 / 69.44 |
| +0.10 | 20 | 0.51 / 33.84 / 141.22 | 0.52 / 30.31 / 118.11 |
| +0.20 | 51 | 0.51 / 70.25 / 234.12 | 4.02 / 64.88 / 191.81 |

The fractional bounds are attainable **expected** counts conditional on the fixed marginals. They are not confidence intervals on future annual counts. Surge distributions can change between years, dependence can persist within a month, and the 2024 coverage filter uses observed availability. A single storm may affect several cycles. Operational [NOAA monthly outlooks](https://www.co-ops.nos.noaa.gov/high-tide-flooding/monthly-outlook.html) address different targets. For land exposure, connect a water-level distribution to topography and defenses on a compatible datum, with hydraulic connectivity and uncertainty. A station threshold alone cannot measure impacts on residents.
