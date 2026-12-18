# SWOT lake levels and reservoir storage in a later year

Can satellite lake heights predict a local gauge reading after a period of calibration? Can measured surface areas and elevations resolve a seasonal drawdown? The answers rely on different controls. The first needs timestamps and a stable vertical relationship. The second needs representative areas, level differences and a defensible way to connect them.

On **1,069 later observations across 97 US lakes**, a single fitted offset per lake gives a stage RMSE of 7.69 cm. Adding offsets by repeat pass gives 7.65 cm and lowers error at only 41 of those lakes. At one Nebraska reservoir the nominal uncertainty from the satellite columns alone covers only **one of 19** later storage changes within 1.96 propagated standard deviations.

## Reproduce

Run from the repository root with CMake, C++20, curl and Python with NumPy, pandas and SciPy. The example was checked with NumPy 2.1.3, pandas 2.2.3 and SciPy 1.15.3. Use NumPy 2 or newer for `trapezoid` and a SciPy release with `isotonic_regression`.

```sh
work=build/earth-next/geo-next
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/geography/altimetry -B "$work/guide" -DCMAKE_BUILD_TYPE=Release -DGEOGRAPHY_CHECKS=ON
cmake --build "$work/guide" --target check_geography_altimetry example_geography_swot --parallel 2
ctest --test-dir "$work/guide" -R '^check_geography_altimetry$' --output-on-failure
python3 domains/geography/altimetry/examples/check_swot.py \
  --binary "$work/guide/example_geography_swot" --cache "$work/data"
```

The expected final line is `Independent checks passed for 1763 output rows`. The [Python adapter](examples/check_swot.py) retrieves three files, about 29 MB, and verifies the SHA-256 of the original bytes before processing. Exact URLs and digests are in `FILES`. Later runs reuse the files. The Reclamation products are provisional. If the agency revises a result or changes the API serialization, the checksum fails. Compare the revised series and metadata against the original release before repeating the analysis. The [C++ driver](examples/swot.cpp) reads normalized observations from standard input. The standard CTest suite uses no external files.

## Observation provenance

- [Harlan, Bjerklie, Eggleston, Riggs and Zwart (2026), USGS paired SWOT and gauge release](https://doi.org/10.5066/P1FE9W9E), accessed 18 December 2026 UTC. The [release description](https://www.usgs.gov/data/paired-water-surface-elevation-data-united-states-and-canada-surface-water-ocean-topography) distinguishes lake, river reach and node comparisons. We use `paired_lake_SWOT_gage.csv`. The USGS pairing includes spatial inspection of lake and gauge locations.
- [SWOT Level 2 Lake Single-Pass Vector Data Product, Version D](https://doi.org/10.5067/SWOT-LAKESP-D), NASA/JPL PO.DAAC, as tabulated in the USGS release. The paired file contains 84,585 rows across two product generations. Retain only the 45,207 Version D rows, all with prior lake database version 202. Pooling versions C and D could count reprocessed observations twice.
- [US Bureau of Reclamation, Calamus Reservoir and Virginia Smith Dam, record 2257](https://data.usbr.gov/catalog/2257), location 287. The comparison uses [daily storage, item 214](https://data.usbr.gov/catalog/2257/item/214) and [daily forebay elevation, item 215](https://data.usbr.gov/catalog/2257/item/215), accessed 18 December 2026 UTC. The RISE query bounds are 31 December 2022 and 2 January 2026. Use exact UTC records and verify item and location. Convert feet by 0.3048 m/ft and acre-feet by 0.00123348183754752 hm³ per acre-foot.

The [published 2026 evaluation](https://doi.org/10.1029/2025WR041915) addresses SWOT performance across the US and Canada. Our exercise uses a restricted lake sample, different quality rules, earlier calibration, local stages and a calendar holdout. Its error statistics answer a narrower question.

## Audit first

The USGS [processing metadata, step 5](https://www.sciencebase.gov/catalog/file/get/688ce6bdd4be02086276c296?f=__disk__66%2F16%2Fe8%2F6616e8338a1eac981c78a81725a764bd369b3c52) describes a one-hour pairing window. In the downloaded Version D lake table **6,882 of 7,508 Reclamation records** have absolute timestamp differences exceeding one hour. Daily time labels and instantaneous satellite overflights need separate handling. Recompute differences from `SWOT_time` and `gage_time_UTC`. A mismatch describes the timestamps in this release and need not imply an error in the original agency readings.

For the main holdout, take the 14,485 USGS-agency rows in Version D. Restrict to one-to-one site and lake ID relationships across this subset. This leaves 12,640 input rows. Use `gage_id` as a string to preserve leading zeros. For each station and lake, exclude every repeated satellite timestamp and pass key. Among duplicated keys, 285 groups contain different reported gauge stages. Keeping an arbitrary first row could change the reference.

| First applicable screen | Rows |
|---|---:|
| Duplicate overflight | 784 |
| Invalid measurement or uncertainty, including nonpositive `wse_u` | 354 |
| Absolute time difference above one hour | 0 |
| Summary quality other than good | 5,638 |
| Crossover quality other than good | 0 |
| Ice flag other than zero, including unknown | 1,031 |
| Partial coverage | 1,489 |
| Retained | 3,344 |

Counts are exclusive and depend on filter order. A zero rejection count at a late step can mean previous screens already removed all such rows. The [method guide](README.md) gives all field and flag conventions. The retained observations disproportionately represent ice-free periods and lakes that fit in the swath. Filtering can remove difficult conditions that matter to an application.

## Local gauge calibration and held-out scores

Use pairs with both times before 1 January 2025 for training and both times on or after that date for evaluation. Require at least eight training pairs and three later pairs. This yields 1,916 calibration and 1,069 later pairs for 97 lakes. Of the later pairs, two use a previously unseen pass ID. All calibration rows have processing code `PGD0`. The evaluation rows have `PGD0` for 19 pairs and `PID0` for 1,050. Processing differences, timing and hydrology can all affect the comparison. Site eligibility depends on observed coverage in both periods. The result is conditional on that support and cannot establish performance at an unobserved lake.

The response is `wse` minus `gage_stage_m` at each site. Stage may use an arbitrary local zero. An earlier fitted offset reconciles the level series if that relationship is stable. It cannot establish absolute vertical accuracy. As a separate diagnostic, 583 later pairs have a USGS-transformed `gage_wse_EGM2008`. For those pairs the raw satellite-minus-transformed-gauge median is −0.023 m and the 68th percentile of the absolute difference is 0.102 m. The release documents geoid, epoch and permanent-tide conversions. Never silently substitute local stage for a missing transformed height.

The two fits use the same times, a 0.10 m independent scatter floor, an additional 0.04 m per day of timestamp mismatch in quadrature, and a standardized Huber threshold of 1.5. The second fit adds a 0.05 m repeat-track scale, using `pass_id` as the track key. These illustrative choices are held fixed across sites. We did not tune them on the validation period. They are not manufacturer uncertainty specifications.

| Gauge-equivalent height | RMSE (m) | MAE (m) | Signed bias (m) | Median lake RMSE (m) | Inside nominal ±1.96 SD |
|---|---:|---:|---:|---:|---:|
| One offset per lake | 0.076856 | 0.055569 | −0.004050 | 0.066217 | 1,047 / 1,069 |
| Shared and repeat-track offsets | 0.076467 | 0.055334 | −0.004420 | 0.067054 | 1,050 / 1,069 |

The pooled change in RMSE is −0.389 mm, with a paired delete-one-lake standard error of 0.281 mm. Equal weighting of lake mean squared errors gives −0.303 mm with a standard error of 0.277 mm. Site-specific RMSE falls for 41 of 97 lakes. The model ranking is weak. Nearby lakes can share weather and pass-specific errors, making the lake jackknife optimistic.

## Calamus Reservoir storage

For the separate Reclamation case choose location 287, SWOT lake ID `7420369693`. Its daily reference requires a distinct pairing policy. Permit at most twelve hours of offset. Retain the strict swath and product quality rules. Of 94 rows, 33 earlier and 20 later matches remain. Each retained gauge timestamp has an exact RISE elevation record agreeing with the paired stage to within 0.501 mm, consistent with millimeter rounding. The RISE elevations provide a source and unit check on the gauge data already used by USGS. Storage is a separate operational series and can itself depend on gauge readings and a reservoir rating curve.

Use the first retained 2025 pass on 29 May as the origin for every later change. Subtract the corresponding starting RISE storage of 149.380 hm³ from the RISE values at the other 19 paired **gauge** timestamps. No storage values enter the fitted offsets or area–height curve. We compare four signed estimates of satellite storage change. The curve uses equal area weights on the 33 earlier raw height–area pairs, since the product uncertainties alone may miss shoreline errors. All 2025 raw heights are inside its support.

| Estimate | RMSE (hm³) | MAE (hm³) | Final change on 12 November (hm³) |
|---|---:|---:|---:|
| Linear area between raw endpoints | 1.859 | 1.463 | −28.187 |
| Linear effective radius between raw endpoints | 1.859 | 1.463 | −28.181 |
| Linear area with earlier track calibration | 1.761 | 1.334 | −28.187 |
| Earlier monotone area–height curve | 2.010 | 1.583 | −29.553 |
| RISE storage change | — | — | −24.212 |

The first and last passes use the same track, so the common calibration term cancels from their height difference. Across the year, other pass combinations allow the fitted offsets to affect changes. All changes share their starting measurement. Treating them as 19 independent experiments would understate uncertainty.

A first-order propagation of raw `wse_u` and `area_tot_u`, treating them as independent standard deviations, puts one of the 19 RISE changes within ±1.96 nominal SD of the linear estimate. The corresponding adjusted calculation, with an independent height floor and shared calibration covariance, contains all 19. The comparison is sensitive to assumed scatter, reference reuse, shoreline error, stage timing and the operations series. Neither count identifies a calibrated uncertainty law.

## Gaps and duration below 682 m

Estimate the range of time at or below **682 m on the local gauge scale**. This threshold is illustrative. The interval between retained passes spans 166.917 days with a maximum gap of 20.865 days. Test two fixed bands around the track-adjusted satellite stages and require the absolute stage-change rate to stay at or below 0.15 m/day. The narrower band misses one interpolated gauge level at an overpass. Its bounds are therefore a sensitivity calculation under an assumption challenged by the reference.

| Stage half-width (m) | Missed overpasses | Minimum feasible rate (m/day) | Average stage range (m) | Days at or below 682 m |
|---|---:|---:|---:|---:|
| 0.25 | 1 / 20 | 0.03247 | 682.041–683.335 | 12.148–93.899 |
| 0.50 | 0 / 20 | 0.02268 | 681.791–683.585 | 0.150–100.514 |

For context, linear interpolation of the independently downloaded RISE elevation timestamps gives mean stage 682.720 m, 60.063 days at or below 682 m and a maximum absolute interpolated slope of 0.07315 m/day. The daily records cannot rule out faster subdaily changes. The assumed stage ranges apply simultaneously and carry no confidence level. Results span only the first to last retained overflight. The unobserved winter cannot be counted as zero low-stage days.

## Verification

The [independent Python calculation](examples/check_swot.py) reconstructs every screening code, fits an augmented dense robust regression in SciPy, solves on its quadratic residual set, inverts the full weighted information matrix and recomputes the prediction variances and paired lake jackknife. It uses SciPy isotonic regression and a linear spline antiderivative for storage. It forms all time cones directly, partitions at pairwise intersections and checks bounds and crossing durations independently of the two-pass C++ algorithm. Numerical comparisons use an absolute tolerance of $2\times10^{-8}$ in the reported units. The offline suite adds exact, stress and failure tests without a network dependency.
