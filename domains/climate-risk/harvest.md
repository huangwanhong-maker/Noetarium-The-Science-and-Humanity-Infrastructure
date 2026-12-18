# Can a seasonal trigger reach maize-growing regions with large losses?

The [support design](index_support.md) trained on weather and vegetation observations delivered 10.98% of a unit limit per region on five later harvests. Its calibration budget had been 8%. Even with that larger expenditure, the location rule left **0.19 to 0.25 percentage points more need unmet** than spreading the same realized amount evenly each year. Calendar timing, changing index frequencies and allocation across places all matter.

This example uses real crop and environmental records for Burkina Faso. The need proxy, budgets, thresholds, equal regional weights, timing assumptions and outage scenarios are illustrative. There are no observed transfers, insurance contracts, household claims or estimates of welfare effects.

## Reproduce

From the repository root with CMake, C++20, curl, Python, NumPy, pandas and SciPy, run

```sh
work=build/harvest
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/climate-risk -B "$work" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work" --target check_climate_risk_index_support check_climate_risk_support_design example_climate_risk_harvest
ctest --test-dir "$work" -R '^check_climate_risk_(index_support|support_design)$' --output-on-failure
python domains/climate-risk/examples/harvest.py "$work/example_climate_risk_harvest" "$work/bf.range" --fetch
```

The [reader and independent solver](examples/harvest.py) request only bytes 1025418059 through 1039137373 inclusive of [CY-Bench version 1.10](https://zenodo.org/records/17279151), a 13,719,315 byte segment of the 6.23 GB ZIP. The request requires a range-capable server. It verifies SHA-256 `14d1456f874a4b36342660d514181b52492823d70016601c389a7c32c451ff26` before decoding named members in memory. Omit `--fetch` after caching. See the archive metadata for terms and attribution.

Credit goes to Kallenberg and coauthors for the [CY-Bench dataset and methods](https://essd.copernicus.org/articles/18/3997/2026/), the [African yield data contributors and FEWS NET](https://github.com/WUR-AI/AgML-CY-Bench/blob/main/data_preparation/crop_statistics_FEWSNET/README.md), and providers of AgERA5 weather, GLDAS soil moisture, MODIS vegetation and JRC absorbed-radiation products described there. Use the specified revision for replication. The [C++ example](examples/harvest.cpp) consumes regional seasonal aggregates on standard input.

## Time and location

1. Use all 45 BF-A2 administrative identifiers on an equal footing. In 2001–2014 there are 623 yield observations for 630 possible location-years. The later archive has very limited yield coverage for these identifiers. Each annual budget is expressed per location with unit exposure. This avoids letting a region's realized harvested area determine eligibility or payment.
2. For each location compare yield to the median of **at least three** available values from the prior five seasons since 2001. Need is zero at or above 90% of that baseline, one at or below 50% and linear in between. A missing yield or insufficient history leaves need anywhere in $[0,1]$. A later reported yield can enter the following year's reference, never that same year's baseline. No yield enters a test-year trigger.
3. Aggregate July and August readings at each location, inside the supplied typical growing calendar. Weather variables are total precipitation, total climatic water balance and days with maximum temperature above 35 °C. Include mean root-zone moisture with the weather group. Optical variables are mean normalized difference vegetation index and mean fraction of absorbed photosynthetically active radiation. Use the recorded composite dates. Windows have 62 daily readings, six radiation composites and four to eight vegetation-index composites. Varying coverage can itself be informative.
4. Rank each index against 2001–2009 at the same location, starting in 2003 for soil moisture. Use the empirical midrank with the heat count sign reversed. Each signal pays zero at or above the median and one at or below the tenth percentile, with a straight line between. The small samples limit resolution. All calibration years are used to define these historical curves. The test years play no role in choosing the reference.
5. Fit on 2004–2009, with five unresolved targets among 270 records. Hold out **2010–2014 together**, with two unresolved among 225. The target reaches 0.5 in 18 observed cases, nine of them in 2011. The archive contains retrospective, sometimes smoothed or gap-filled products. Availability on an actual issue date must be checked against release vintages. This calculation does not establish operational lead time.

## What to compare

Set the mean spending budget to 4%, 8%, 12% or 16% of the unit limit and the annual ceiling to 1.8 times the mean budget. In training enforce both. At evaluation scale all payments proportionally if an annual ceiling binds. Future mean spending can depart from the design budget.

Penalize excess support at 0.35 per unit against one for unmet need. The first four fitted rules minimize worst-endpoint average loss. The tail rule adds emphasis to severe seasons by mixing 40% mean with 60% of the worst 30% seasonal risk. The last rule minimizes the larger of this score and a second score with the two optical channels unavailable throughout. Under this stress scenario those channels generate zero support. No missing readings are imputed as evidence of crop failure.

The table uses the 8% training budget and normal test observations. Entries are percentages of the unit limit except for missed cases, which are percentages of severe cases. A miss means need at least 0.50 and payment below 0.05. Spatial gain is the reduction in shortfall from allocating by index instead of evenly within each year, at identical spending. The intervals use the same underlying harvest for both allocations.

| Rule | Promised | Paid | Unmet need | Severe cases missed | Spatial gain |
|---|---:|---:|---:|---:|---:|
| No support | 0 | 0 | 9.70–10.59 | 100 | 0 |
| Fixed equal support | 8.00 | 8.00 | 8.26–9.08 | 0 | 0 |
| Rain only | 6.18 | 6.18 | 8.37–9.26 | 50–55 | 0.015 to 0.080 |
| Weather and soil | 12.17 | 10.00 | 7.35–8.14 | 42–47 | 0.117 to 0.145 |
| Vegetation | 10.92 | 10.92 | 7.91–8.71 | 16–21 | −0.248 to −0.197 |
| All six | 10.98 | 10.98 | 7.89–8.69 | 16–21 | −0.245 to −0.193 |
| Tail | 10.25 | 9.83 | 8.01–8.80 | 26–32 | −0.132 to −0.091 |
| Tail with outage scenario | 6.18 | 6.18 | 8.23–9.09 | 42–47 | 0.074 to 0.098 |

The weather and soil rule hits its annual cap in three of five years. Its spatial gain ranges from −0.20 to +0.66 percentage points when deleting one evaluation year at a time. For all six signals the corresponding range remains negative, −0.36 to −0.13 points. The all-signal fit places nearly all its allocation weight on the optical channels. With those channels unavailable, unmet need rises to 9.66–10.55%. The outage-trained rule uses none of those signals at this budget. Its lower spending and higher severe miss rate on normal records are costs of that choice.

The fixed equal payment clears the chosen minimum everywhere, so its miss rate is zero by construction. That result illustrates why a binary miss criterion needs a magnitude comparison. Equal administrative weights and annual changes in regional aggregate yield say little about household-level exposure or who can use a transfer. Five seasons are especially weak evidence about rare years. No long-run probability, optimal program or causality is inferred here.

## Checks

The independent calculation builds a full SciPy HiGHS program with one mismatch variable per location and season plus explicit tail thresholds and excesses. It checks objective bounds and primal feasibility for 24 fits, recomputes all 56 evaluation records including the two alternative baselines at four budgets, and enumerates the missing evaluation outcomes. It changes held-out yields and then held-out indices to check that calibration is unaffected. Deleting years changes the evaluation average only. The offline C++ tests check two-dimensional optima on a grid and compare sharp bounds with all 256 endpoint combinations in each of 42 generated panels.
