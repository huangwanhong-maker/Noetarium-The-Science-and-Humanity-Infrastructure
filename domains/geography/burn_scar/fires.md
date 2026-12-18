# From Las Conchas to the Creek Fire

Can a persistent NBR deficit flag moderate or high fire severity at a second site? A rule calibrated near Las Conchas in New Mexico identified **36 of 41** positive cells in a held-out California window. It also flagged **21 of the 30** negative cells with substantial coverage by the mapped fire. Across the entire window many easy negatives came from map background. This difference limits the use of a broad disturbance alarm as a severity classifier.

This is a retrospective comparison at two sites selected for known events and coverage by satellite products. Its measurements are optical reflectance, severity classes and burned-area dates. There is no independent field assessment of damage.

## Reproduce from the repository root

Use CMake, a C++20 compiler, Python 3.10+, NumPy, Pillow and curl. The [adapter and independent calculation](examples/check_burns.py) download about 20 MB in 20 responses. Every cache hit and fresh response is checked against its SHA-256 before parsing. Service revisions may change the bytes. The [offline checks](tests/check_burn_scar.cpp) need no data or network.

```sh
work=build/earth-next/geo-observation
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/geography/burn_scar -B "$work/guide" -DGEOGRAPHY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/guide" --target check_geography_burn_scar example_geography_burns --parallel 2
ctest --test-dir "$work/guide" -R '^check_geography_burn_scar$' --output-on-failure
python3 domains/geography/burn_scar/examples/check_burns.py \
  --binary "$work/guide/example_geography_burns" --cache "$work/data"
```

The [C++ example](examples/burns.cpp) consumes prepared grids on standard input, chooses the threshold from the first site before reading the second, and reports the evidence by cell. No acquisition, ignition or reference burn date is used as the onset of a modeled event. The two event years and analysis seasons are supplied in advance.

## Observations

| Use | Site in the ORNL DAAC archive | Event | Optical record | Historical reference | Prior comparison | Follow-up |
|---|---|---|---|---|---|---|
| Calibration | `us_newmexico_nm_los_alamos_13_w` | Las Conchas, 2011 | 2003–2016 | 2003–2009 | 2010 | 2012–2016 |
| Evaluation | `us_california_sierra_soaproot_saddle` | Creek, 2020 | 2012–2025 | 2012–2018 | 2019 | 2021–2025 |

The [US Forest Service Las Conchas report](https://forest.moscowfsl.wsu.edu/BAERTOOLS/baer-db/2500-8/2500-8_Las%20Conchas_Santa%20Fe.pdf) gives June 26, 2011. [CAL FIRE](https://www.fire.ca.gov/incidents/2020/9/4/creek-fire) gives September 4, 2020. Those dates describe incident starts. Individual cells can burn days or weeks later.

- The optical record is [Terra MOD09A1 Collection 6.1](https://doi.org/10.5067/MODIS/MOD09A1.061), distributed as [ORNL DAAC fixed-site subsets](https://doi.org/10.3334/ORNLDAAC/1567) through the [TESViS REST service](https://doi.org/10.3334/ORNLDAAC/1600). The two 17 by 17 windows have nominal 500 m resolution. Image data for each scheduled period comprise red, near-infrared and second shortwave infrared reflectance, selected day of year, quality control and state words. The [method guide](README.md) details the flags.
- The spatial reference is the [US Forest Service and USGS Monitoring Trends in Burn Severity program](https://www.mtbs.gov/product-descriptions). The [CONUS image service](https://imagery.geoplatform.gov/iipp/rest/services/Fire_Aviation/USFS_EDW_MTBS_CONUS/ImageServer) supplies the annual severity mosaics. The [2011](https://apps.fs.usda.gov/arcx/rest/services/EDW/EDW_MTBS_01/MapServer/7) and [2020](https://apps.fs.usda.gov/arcx/rest/services/EDW/EDW_MTBS_01/MapServer/75) fire layers identify `NM3581210654120110626` and `CA3720111927220200905`. Both are extended assessments, using Landsat imagery from the incident year and the following year. Satellite and temporal support differ from the eight-day MODIS analysis.
- [MCD64A1 Collection 6.1](https://doi.org/10.5067/MODIS/MCD64A1.061) supplies a separate timing comparison via TESViS. Its [user guide](https://modis-fire.umd.edu/files/MODIS_C61_BA_User_Guide_1.1.pdf) describes MODIS reflectance and active-fire data used together. Shared observations can correlate errors between the two MODIS analyses.

### Spatial support

The nearest-neighbor GeoTIFF export for each annual mosaic is an 800 by 800 geographic grid with no renderer and raw class codes. The script checks CRS, pixel registration and raster values. It transforms export pixel centers to native MODIS sinusoidal coordinates with $x=R\lambda\cos\phi$, $y=R\phi$, using radians and $R=6{,}371{,}007.181$ m. See the [MODIS grid equations](https://modis-land.gsfc.nasa.gov/pdf/MODIS_C6_BA_User_Guide_1.0.pdf) and [ORNL grid convention](https://modis.ornl.gov/documentation/ascii_grid_format.html). Assign each center by the lower-left corner, grid step of about 463.31 m and north-first row order. Every MODIS footprint receives at least 200 centers.

Using the [MTBS class codes](https://developers.google.com/earth-engine/datasets/catalog/USFS_GTAC_MTBS_annual_burn_severity_mosaics_v1), a MODIS footprint is positive when at least half the sampled centers have moderate or high severity (classes 3 and 4). It is negative when this threshold is unattainable even counting masked class 6 as positive. Otherwise leave it unresolved. Class 0 contributes to the denominator as background. Also evaluate the subset with at least half its centers in non-background classes to expose this choice. Counts of resampled centers approximate proportions and can be sensitive to image registration or mixed pixels.

### Time and masks

There are 644 nominal composite slots per cell over 14 years. Explicitly insert the absent slot starting on day 49 of 2016 at both sites and the one starting on day 289 of 2022 in California. Use only acquisition days within the calendar-year slot and apply the same [radiometric and atmospheric screen](README.md#measurement-and-seasonal-reference) throughout. This retains 104,438 of 186,116 cell-periods in New Mexico and 160,186 of 186,116 in California.

1. Use a frozen seven-year reference. Match each clear acquisition to historical days within a circular 20-day radius and require four supported years. Each year contributes one median per channel. Hold out the last prior year for comparison.
2. Monitor day-of-year 121 through 328, or 26 scheduled slots. Divide the NBR deficit by the larger of 0.06 and 1.4826 times the historical median absolute deviation. Flag a cell if at least three observations in any five-slot window meet the threshold even with all masked slots assigned low scores.
3. Select the threshold among 2.0, 2.5, …, 7.0 by area-weighted balanced agreement against known New Mexico labels, with equal-area MODIS cells. Break ties toward the larger cut. Apply the chosen **4.0** unchanged in California. The choice of sites considered availability of burned-area observations. No held-out California cell labels enter threshold fitting.
4. Repeat with missing slots at the upper score bounds. Then include historical median uncertainty via 80% central binomial intervals, keeping the robust scale fixed. These sensitivity ranges permit adversarial combinations of affected slots without assigning probabilities.

## Agreement and timing

| Result | Las Conchas | Creek |
|---|---:|---:|
| Positive / negative / unresolved MTBS labels | 21 / 254 / 14 | 41 / 248 / 0 |
| Supported event-season observations out of 7,514 | 5,499 | 6,842 |
| Confirmed to possible flags in prior year | 0–284 | 3–4 |
| Confirmed to possible flags in event year | 34–281 | 74–107 |
| Flags including baseline sensitivity | 32–283 | 44–144 |
| Confirmed positives / reference positives | 21 / 21 | 36 / 41 |
| Unflagged negatives / reference negatives | 254 / 254 | 210 / 248 |
| Same negative comparison within mapped subset | 3 / 3 | 9 / 30 |
| Balanced agreement on all resolved cells | 1.000 | 0.862 |
| Bounds on ROC area from masked scores | 0.035–1.000 | 0.806–0.991 |

Thirteen of the 34 New Mexico alarms have unresolved reference classes. The perfect apparent calibration score excludes them. Many New Mexico windows contain enough masked frames to support a hypothetical flag if all missing observations crossed the threshold. Such wide bounds reveal how little a non-detection can establish.

California sensitivity is 87.8%. Specificity falls from 84.7% to **30.0%** on the mapped subset, with the same 41 positive cells retained. Balanced agreement there is 58.9%. A substantial spectral deficit can occur in areas dominated by lower severity classes. This threshold has limited ability to distinguish degrees of damage inside a fire. Spatial correlation, event selection and different ecological settings also prevent extrapolation from the two grids to regional performance.

For a registration stress test, move the origin used to aggregate severity labels one quarter of a MODIS grid step (about 116 m) east, west, north or south. Keep the alarms and cut fixed. Balanced agreement across the full California window varies from 0.842 to 0.866 across these four shifts. In New Mexico it varies from 0.956 to 1.000. These offsets illustrate sensitivity to support assignment. They provide no estimate of actual geolocation error.

For MCD64A1 retain positive dates on valid land without the shortened mapping flag or a special condition code. Check that there is at most one retained date per cell. Among cells with both a confirmed optical alarm and a reference date, compare the latter with the interval from the last clear low score (exclusive) to the first observed high score in the first guaranteed window (inclusive).

| Date comparison | Las Conchas | Creek |
|---|---:|---:|
| Cells with a reference burn date | 31 | 72 |
| Also confirmed and bracketed | 31 | 59 |
| Reference date within optical bracket | 31 | 41 |
| Bracket intersects reference date ± reported uncertainty | 31 | 41 |
| Median bracket width, days | 28 | 25 |
| Median observed crossing day among alarms | 205 | 273 |
| Median confirmation slot end among alarms | 232 | 296 |

The date uncertainty is used as a sensitivity radius. Clouds, smoke and the fire flag itself can suppress usable observations. A confirmed spectral response can follow a burn by weeks. The comparison excludes missed events and cells lacking a reference date.

## Five later summers

For each confirmed cell, compute matched deficits over days 185–264 of each follow-up year. For the descriptive medians below, take the median among available observations in each cell, then across the confirmed cells. For the persistence test include all ten scheduled periods per summer, allowing missing contrasts anywhere in $[-2,2]$. A channel has returned when its full seasonal median deficit is at most 0.06 for **two consecutive summers**. Earlier rows of the table use the same cohort as later ones.

| Quantity | Las Conchas, 34 cells | Creek, 74 cells |
|---|---:|---:|
| NBR deficit in first and fifth summers | 0.510 → 0.193 | 0.384 → 0.070 |
| NDVI deficit in first and fifth summers | 0.250 → 0.097 | 0.200 → 0.080 |
| Possible / guaranteed NBR return by year five | 1 / 0 | 22 / 22 |
| Possible / guaranteed NDVI return by year five | 8 / 2 | 26 / 23 |

The endpoints depend on the chosen tolerance and include above-baseline values. Return in one channel does not guarantee canopy recovery. Weather, non-fire disturbances and changes in cover composition can affect later indices.

## Numerical controls

The NumPy implementation uses the same downloaded imagery and reference labels. It independently decodes QA flags and calendar slots, gathers complete arrays of historical phases, computes binomial content by summing combinations, sorts every rolling window and tries every relevant binary completion for the first-hit calculation. Pairwise ranking comparisons check the C++ ROC bounds. The verifier checks 3,471 rows, including 578 cell records and 2,890 seasonal summaries, to absolute tolerance $10^{-10}$. This validates the arithmetic conditional on the extraction. It cannot validate the source observations, spatial alignment or ecological interpretation.
