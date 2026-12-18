# Palau heat records across sensors and dates

Can a satellite time series reproduce the published heat product? Can it also reproduce exposure at the reef? For these observations the first comparison is exact at the supplied precision. The second depends strongly on how reference temperatures, sites and dates are matched.

## Inputs and replay

Use the data archived by [Lippert et al. (2026)](https://doi.org/10.1371/journal.pone.0341926), [Zenodo version 18303567](https://doi.org/10.5281/zenodo.18303567), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The archive includes satellite observations from NOAA Coral Reef Watch and nighttime summaries from underwater loggers. The archive ZIP contains Git LFS pointers for the CSV tables. [The reader](examples/palau.py) fetches the three actual objects at [the archived revision](https://github.com/marillalippert/Lippert-et-al_2026_PLOS-One/tree/144c7e18ae1cd34e136ec7265e8b89921ab88956/Data) and verifies SHA-256 from those pointers. It never executes downloaded code.

```sh
cmake -S domains/oceanography -B build/reef -DCMAKE_BUILD_TYPE=Release
cmake --build build/reef --target check_oceanography_reef_stress \
  check_oceanography_reef_reconcile check_oceanography_reef_transfer \
  example_oceanography_palau
ctest --test-dir build/reef -R reef --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/oceanography/reef_heat/examples/palau.py \
  build/reef/reef_heat/example_oceanography_palau build/reef/cache --fetch
```

Use curl to populate the cache, then leave out `--fetch`. The comparison needs NumPy, pandas and SciPy with `optimize.milp`. The [C++ program](examples/palau.cpp) reads only prepared numeric records. We convert units, select dates, reconstruct missing intervals and compare new temperature calibrations. These are new analyses of the measurements. They use a chronological split and a different heat calculation from the study scripts.

## What can be reconstructed at one pixel?

Pair `Regional_CRW_SST_Full.csv` and `Regional_CRW_DHW_Full.csv` by site, longitude, latitude and daily date. Require 1,552 consecutive dates from 1 January 2017 to 1 April 2021 at all 22 pixels. There are nine northern, nine southern and four western pixels. Temperatures and weekly exposure are supplied on hundredth-unit grids.

For each pixel use **only 2017–2019** to infer an effective constant reference between 28 and 31 °C. The first 83 dates have insufficient preceding data. Require the [84-day rolling index](README.md#a-reference-and-a-threshold) to reproduce every other rounded exposure. All 22,264 complete training values agree. Four pixels admit just 29.20 °C, seven admit 29.21, five admit 29.22 and six admit 29.23. With no further fitting, the 10,054 values on later dates all agree. This checks the arithmetic, the heat gate and the matching of the two satellite products.

### Hide 4–10 September 2020

Replace these seven daily temperatures at every pixel by the interval 27–33 °C. Keep surrounding temperatures and the fitted references. Use every complete exposure report whose window touches the gap, or retain only reports on days of year divisible by seven. Some reports fall after the missing week. This is a retrospective reconstruction.

| Retained reports | Definitely at or above gate | Definitely below | Ambiguous | Median temperature width on hot days | On cooler days |
| --- | ---: | ---: | ---: | ---: | ---: |
| Daily | 75 | 79 | 0 | 0.05 °C | 3.20 °C |
| Every seventh day | 0 | 0 | 154 | 5.45 °C | 4.30 °C |

Classify each hidden temperature by its own reference plus one degree. Every interval contains the actual reading. Below the gate many different temperatures supply exactly zero heat, so classification can be certain even with a wide temperature interval. These envelopes assume known surrounding temperatures and an unchanged processing convention.

## Does a surface calibration transfer?

Use `Merged_Average_Temperatures.csv` for daily paired surface and underwater means. Confirm the surface component against the individual pixels. The archived “All” value uses pixels of regions present on that date. Northern logger coverage ends in December 2019. The 2020 comparison therefore lacks a northern test. For a fixed comparison, keep dates with both southern and western observations and weight **both instruments** by nine southern and four western grid cells. This standardizes region weights. Within-region logger coverage may still change.

Fit before 2020. Hold out the complete paired period from February to 2 December 2020. Compare the raw surface series, an added mean offset and an affine regression. The raw and corrected errors below use the logger as a reference.

| Series | Training days | Later days | Offset, °C | Slope | Raw RMSE | Offset RMSE | Affine RMSE |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Archived All | 646 | 291 | 0.490 | 1.066 | 0.719 | 0.305 | 0.297 |
| Southern | 645 | 290 | 0.538 | 0.963 | 0.701 | 0.270 | 0.275 |
| Western | 645 | 291 | 0.699 | 1.036 | 0.778 | 0.273 | 0.276 |
| Fixed pair | 645 | 290 | 0.587 | 0.990 | 0.722 | 0.258 | 0.259 |

For the fixed pair the mean change in squared error from offset to affine is +0.00036 °C², with a 28-day Bartlett standard error of 0.00049. This small difference gives little reason to prefer the more flexible correction. Errors from selecting the model and estimating the training parameters are outside this conditional comparison.

### Exposure after calibration

Take 29.2309 °C from the archived `MMM_and_DHW_analyses.R` as the illustrative regional surface reference. Add the training offset for the logger and the affine estimate. Adding exactly the same offset to the surface temperature and its reference leaves all anomalies unchanged. Compute unrounded exposure from regional means, retaining only complete 84-day windows entirely in the test period. The table reports maxima in °C-weeks. These regional quantities differ from applying a threshold to each satellite pixel and averaging exposures.

| Series | Surface | Affine | Logger | Logger window ends ≥4 | Logger window ends ≥8 | Uniform shift to touch 8, °C |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Archived All | 4.52 | 5.99 | 8.65 | 139 | 13 | −0.056 |
| Southern | 4.90 | 4.17 | 8.13 | 124 | 2 | −0.015 |
| Western | 3.25 | 3.94 | 6.22 | 73 | 0 | +0.102 |
| Fixed pair | 4.52 | 4.20 | 7.49 | 82 | 0 | +0.036 |

For the fixed pair, varying only the underwater reference by ±1.96 offset standard errors changes the peak to 6.60–8.13 °C-weeks. This stress test omits instrument bias, depth mismatch, seasonal change and spatial representativeness. A threshold on an overlapping time series counts window ends. It cannot count separate bleaching episodes or supply their probabilities.

## Independent checks

NumPy enumerates all 301 reference values on each training record. SciPy HiGHS reconstructs the hidden week with seven temperatures, seven contributions and seven binary inclusion flags. It minimizes and maximizes each hidden temperature for both cadences. This checks 616 integer optima against the compressed prefix graph and branch search. The logger comparison uses least squares, a pseudoinverse, explicit calendar-lag weight matrices and convolution, with bisection for the shift to each exposure threshold. The driver checks 15,034 scalar outputs in all. Both calculations use the same archive parser.
