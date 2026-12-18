# Daily extremes and trends

Use [extremes.hpp](include/climate/extremes/extremes.hpp) through `climate::extremes` to turn a station series or a single climate grid cell into yearly indicators. The choices below follow the [Climdex index definitions](https://www.climdex.org/learn/indices/) and specify how this implementation treats gaps, calendar boundaries and base periods.

## First calculation

```cpp
#include <climate/extremes/extremes.hpp>
#include <chrono>
#include <iostream>
#include <vector>

int main() {
  namespace ex = climate::extremes;
  using namespace std::chrono;
  std::vector<ex::Day> series;
  for (auto t = sys_days{1991y/January/1}; t < sys_days{2022y/January/1}; t += days{1}) {
    const bool event = t >= sys_days{2021y/June/26} && t <= sys_days{2021y/July/2};
    series.push_back({year_month_day{t}, event ? 35. : 25., 16., event ? 0. : 2.});
  }
  auto ref = ex::reference(series, 1991, 2020);
  auto y = ex::annual(series, ref).back();
  std::cout << y.year << "  " << y.wsdi << " warm-spell days, "
            << y.hot_dry_days << " jointly hot and dry days\n";
}
```

The constructed seven-day event crosses a month boundary and counts once for each affected day. The fixed threshold is 25 °C. Values exactly on it contribute zero exceedances.

`Day` holds Gregorian date, daily maximum and minimum in °C, and total precipitation in mm. Convert timestamps to the chosen observation day before aggregation and use that definition consistently. The code rejects invalid or non-increasing dates, infinite values, reversed temperatures and negative precipitation. Use NaN or `extremes::missing` for a missing field. An absent date counts as missing for every variable. A full-year output grid includes missing intervening years. Inputs using a 360-day model calendar need an explicit calendar conversion before this analysis.

## Annual outputs

| Fields | Meaning |
|---|---|
| `txx`, `tnn`, `dtr` | Highest daily maximum, lowest daily minimum, mean daily range over paired observations, °C |
| `frost_days`, `summer_days`, `tropical_nights` | Counts with minimum below 0 °C, maximum above 25 °C and minimum above 20 °C, respectively |
| `tx90p`, `tn90p`, `tn10p` | Percent of valid days above the high maximum, above the high minimum or below the low minimum threshold |
| `wsdi`, `csdi` | Days belonging to runs of at least six consecutive high maxima or low minima |
| `hot_dry_days` | A compound diagnostic counting days with a high maximum and less than 1 mm of precipitation |
| `rx1day`, `rx5day` | Largest one-day or consecutive five-day precipitation sum, mm, including trace amounts |
| `r10mm`, `r20mm` | Days reaching at least 10 or 20 mm |
| `prcptot`, `sdii` | Sum over wet days, mm, and its mean per wet day. A wet day has at least 1 mm |
| `r95p`, `r99p` | Total rainfall on wet days strictly above the reference wet-day 95th or 99th percentile, mm |
| `cdd`, `cwd` | Longest within-year run of dry or wet days |
| `tx_days`, `tn_days`, `pr_days`, `paired_days`, `tx_pr_days` | Counts of usable raw observations before the completeness mask |

`annual(series)` supplies fixed-threshold results only. Add a `Reference` to populate percentile-based fields. Each metric family has its own availability check. With default `Coverage{3,15}` at most three missing days in any month and fifteen in the year are accepted, following [RClimDex's manual](https://github.com/ECCC-CDAS/RClimDex/blob/master/inst/doc/manual.Rnw). Use `Coverage{0,0}` for strict completeness. A missing threshold counts against the corresponding percentile metric. Missing days terminate runs. Only complete five-day windows and spells inside a single calendar year are evaluated. These conventions can change results relative to packages carrying events across December. No correction inflates a sum to compensate for missing records. Unavailable values, including the intensity in a year without wet days, are NaN.

## Calibration and inference

`reference(series, first, last, minimum_fraction)` pools each date's centred five-day calendar window across the inclusive reference years. December and January wrap on a 365-day grid. February 29 is excluded from temperature calibration. Its threshold is the mean of those for February 28 and March 1. All observed leap days contribute to the annual indices and rainfall calibration. The default minimum reference availability is 80% for each temperature window and for the whole precipitation period. Percentiles use Hyndman–Fan type 8. Inspect `wet_days` before interpreting a high rainfall percentile in a dry climate. Even excellent observation coverage can leave few wet days.

For the reference years themselves, estimating and applying thresholds to the same values can introduce an artificial step. `bootstrap_annual(series, first, last)` implements the [Zhang et al. replacement procedure](https://doi.org/10.1175/JCLI3366.1) for temperature-derived exceedances. For each reference year remove its temperatures and duplicate each other year in turn. Compute the index for the removed year at every replacement, then average those indices. A missing replicate makes the corresponding result unavailable. Rainfall percentiles stay fixed. With $m$ base years this needs $m(m-1)$ recalibrations. Use fixed thresholds for held-out evaluation.

`trend(time, values)` returns the median pairwise slope, the median residual intercept and a Mann–Kendall score with tie-corrected variance and continuity-corrected two-sided normal approximation. Times may be irregular but must strictly increase. Missing values drop out with their times. A constant series gives zero slope and a p-value of one. The slope's unit is the observation unit per time unit. Pairwise storage grows quadratically, so use annual or seasonal summaries. The p-value assumes independent observations. For serial persistence compare [modified Mann–Kendall testing](https://doi.org/10.1016/S0022-1694(97)00125-X) or resampling suitable temporal blocks. An estimated trend alone cannot establish attribution.

## Reproduction and hourly data

The offline check uses analytic sequences, a constructed 12-year calendar and values independently calculated with NumPy and [SciPy's joint-intercept Theil–Sen estimator](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.theilslopes.html). An optional comparison uses [Open-Meteo's registered Melbourne reanalysis](../../../data/registry/open-meteo-hourly.json), credited to Open-Meteo.com under CC BY 4.0, from Copernicus ERA5. These grid estimates have different sampling and resolution from station observations.

```sh
cmake -S domains/climate -B build/climate -DCMAKE_BUILD_TYPE=Release
cmake --build build/climate --target check_climate_extremes
ctest --test-dir build/climate -R '^check_climate_extremes$' --output-on-failure
python data/acquisition/fetch.py open-meteo-hourly
python domains/climate/extremes/tests/reference.py --binary build/climate/check_climate_extremes
python domains/climate/extremes/tests/hourly.py --output build/climate/melbourne.txt
```

[The aggregation helper](tests/hourly.py) uses instantaneous hourly temperatures on each UTC day. Precipitation covers the preceding hour, so the daily sum uses 01:00 through 00:00 the next day, as specified by the [historical API](https://open-meteo.com/en/docs/historical-weather-api). It checks the units and time grid and requires complete years. [The comparison](tests/reference.py) checks 17 metrics for each of 17 years from 2009 through 2025 against independent sliding-window, convolution and grouped-run calculations. The ten reference years through 2018 demonstrate the mechanics of fixed thresholds. They are too short to represent a standard 30-year normal.

With the cached 30 October 2026 retrieval, 6,209 daily rows gave a 2025 highest sampled hourly temperature of 40.7 °C, a wettest UTC day of 28.5 mm and a wettest five-day span of 51.2 mm. The check recomputes the comparison from the supplied input so a revised archive may yield different results.
