# Burn scars and spectral recovery

A satellite image can show a drop in near-infrared reflectance relative to shortwave infrared. A cloud-masked image cannot say whether that drop persisted. Keeping the missing dates changes both when an event could be confirmed and how soon recovery can be claimed.

`geography::burn_scar` is a header-only C++20 library. Apply it per cell on a common grid, then evaluate the resulting scores across a mapped area. The [two-fire example](fires.md) compares MODIS with Landsat-based severity maps and shows how much apparent agreement comes from map background. The methods identify spectral change. Interpreting a loss as fire damage requires external evidence.

| Starting point | Use |
|---|---|
| [`season.hpp`](include/geography/burn_scar/season.hpp) | Screen Terra MODIS composites, convert previously calibrated pixels, calculate severity contrasts and estimate interannual variability at matched seasons. |
| [`episode.hpp`](include/geography/burn_scar/episode.hpp) | Find sustained anomalies, all possible first confirmation windows, seasonal deficit bounds and evidence of return. |
| [`agreement.hpp`](include/geography/burn_scar/agreement.hpp) | Select a threshold on a calibration site. Bound sensitivity, specificity and ranking agreement on separate data. |

For an irregular time series with unknown break count, use [trajectories](../trajectories/). For an alert from an estimated harmonic trend, use [remote sensing](../remote_sensing/). Here a complete sequence of **scheduled** observation periods, including periods without usable data, defines persistence.

## A masked composite

```cpp
#include <geography/burn_scar/episode.hpp>
#include <iostream>
int main() {
  using namespace geography::burn_scar;
  std::vector<Frame> history;
  for (int y = 2015; y <= 2019; ++y)
    history.push_back({y, 1, 8, Reading{4, {.60, .70}}});
  Baseline baseline(history, 40, 4);
  std::vector<Frame> current{
    {2020, 1, 8, Reading{4, {.60, .70}}},
    {2020, 9, 16, {}},
    {2020, 17, 24, Reading{19, {.30, .41}}},
    {2020, 25, 32, Reading{28, {.30, .45}}},
    {2020, 33, 40, Reading{37, {.30, .44}}}
  };
  auto series = compare(baseline, current);
  auto alarm = monitor(series, Rule{4, 3, 3.0}, .06);
  for (auto i : alarm.timing.first_ends)
    std::cout << current[i].last << ' '; // 32 40
  std::cout << current[alarm.predecessor.value()].clear->day << ' '
            << current[alarm.crossing.value()].clear->day << '\n'; // 4 19
}
```

Three of four slots must clear a threshold of three. The second slot is masked. A confirmation by day 32 is possible, and a confirmation by day 40 is certain under every completion. The observed transition is bracketed by the selected **acquisition days** 4 and 19. Neither confirmation date identifies the date of a physical event.

## Measurement and seasonal reference

`Frame{year, first, last, clear}` covers inclusive one-based days of one calendar year, with an optional `Reading{day, Signal{nbr, ndvi}}`. Keep all acquisitions ordered and register all bands to the same support. The history can have gaps. Monitored frames must touch without overlapping, so missing slots have to be explicit.

For reflectances $N$ in the near infrared, $S$ in SWIR-2 and $R$ in red,

$$\mathrm{NBR}=\frac{N-S}{N+S},\qquad \mathrm{NDVI}=\frac{N-R}{N+R}.$$

- `optical(pixel)` accepts the [remote-sensing pixel](../remote_sensing/include/geography/remote_sensing/optical.hpp) after its Landsat, Sentinel-2 or HLS calibration and mask. Water hints, flagged observations and undefined ratios are excluded. Retain the acquisition day separately.
- `mod09a1(year, first, data)` takes `Terra{day, red, nir, swir2, qc, state}` from MOD09A1 Collection 6.1 at an eight-day start (1, 9, …, 361). Supply `std::nullopt` for a wholly absent composite. The final slot stops at year end. The common scale factor cancels. Reject any selected day outside the scheduled slot, including ambiguous year rollover.
- Require ideal MODLAND status, highest quality for bands 1, 2 and 7 and atmospheric correction. Require land, clear cloud state and no shadow, high aerosol, cirrus, internal cloud or fire flag, snow or cloud adjacency. Restrict reflectance to $[0,1]$ and require positive denominators. This intentionally conservative choice can mask the fire itself. The [NASA MOD09 guide](https://landweb.modaps.eosdis.nasa.gov/data/userguide/MOD09_User_Guide_V61.pdf) and [bit tables](https://developers.google.com/earth-engine/datasets/catalog/MODIS_061_MOD09A1) document the source fields.

`severity(before, after, offset, floor)` takes NBRs in index units. It returns the corrected difference $d=b-a-o$, the relative difference $d/\sqrt{|b|}$ when $|b|$ exceeds the floor, and the relativized burn ratio $d/(b+1.001)$. Estimate the additive offset $o$ from defensible unaffected comparison areas when available. Skip the offset with zero. Multiply the contrasts by 1,000 when comparing to a convention using scaled numerators and unscaled reference denominators. Thresholds depend on ecology, date, sensor, processing and scaling. See [Parks et al.](https://www.fs.usda.gov/rm/pubs_other/rmrs_2014_parks_s002.pdf) and the [USGS glossary](https://burnseverity.cr.usgs.gov/glossary).

`Baseline(history, radius, minimum_years, level)` freezes the reference before the first evaluation year. Each `at(year, day)` matches historical acquisitions within a circular radius in days. Calendar phase follows a 365-day cycle with February 29 at 59.5, preserving the phase of March 1. Each historical calendar year contributes one median of its matched observations per channel. This limits the influence of densely sampled years. A year with no usable match drops out. Fewer than `minimum_years` leaves the target unsupported.

For $n$ supported years use the median of annual medians and its median absolute deviation (MAD). For ordered annual values $X_{(1)},\ldots,X_{(n)}$, take the narrowest central rank interval $[X_{(k)},X_{(n+1-k)}]$ whose binomial content

$$1-2\Pr\{\mathrm{Bin}(n,1/2)<k\}$$

meets `level`. Fall back to $[-1,1]$ when the record is too short. This is a confidence calculation for the population median given independent annual draws from the same continuous law. Quantization, temporal trends, regional drought and observation selection weaken that interpretation. Use it as sensitivity to baseline estimation when those assumptions are doubtful.

## Persistence without filling clouds

`compare` pairs each usable observation with the historical seasonal reference at that observation's acquisition phase. A positive deficit is reference minus observed. `score` divides the NBR deficit by $\max(f,1.4826\,\mathrm{MAD})$ for a positive scale floor $f$ in index units. This is a robust standardized contrast. No Gaussian test or false-alarm rate follows from its numerical value.

By default a supported slot has its observed score. Unsupported slots have the outer bounds $[-2/f,2/f]$. `include_reference=true` substitutes the reference rank endpoints around each matched NBR, keeping the scale fixed. This sensitivity calculation lets the endpoints vary independently. Shared historical observations can make some combinations unattainable. It gives no simultaneous confidence level.

`scan(ranges, Rule{width, hits, threshold})` requires at least `hits` scores greater than or equal to the threshold in a **complete** rolling window of `width` slots. Windows overlap. The largest window score is the maximum, over windows, of their `hits`-th largest score. Its low and high endpoints follow by taking all slot lows and all slot highs, since the statistic is monotone.

- `certain_by` is the first window end meeting the rule even at the lower bounds. Its absence means confirmation can fail entirely.
- `first_ends` lists all possible first confirmation indices, zero-based. The set can be disconnected. An empty set rules out confirmation in the observed horizon.
- To test a candidate end, keep all optional hits outside that window off. Add the fewest hits needed inside the window, choosing the latest available slots. Every earlier window intersects this window in a prefix, so this choice simultaneously minimizes all earlier hit counts. If an earlier window still triggers, no completion can first trigger here. This gives an exact feasibility test for independent interval scores in expected $O(nw)$ time and $O(n+w)$ storage for $n$ periods and width $w$.
- `monitor` additionally gives `crossing`, the first supported high in the first guaranteed window, and `predecessor`, the nearest earlier supported low. The transition bracket is open at the earlier acquisition and closed at the later one. A missing predecessor means left censoring. The bracket is specific to the score and rule. A later spectral response can put an ignition outside it.

## Spectral return

```cpp
#include <geography/burn_scar/agreement.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace geography::burn_scar;
  std::vector<Frame> history;
  for (int y = 2011; y <= 2017; ++y)
    history.push_back({y, 185, 192, Reading{189, {.50, .65}}});
  Baseline baseline(history);
  std::vector<Season> summers;
  for (int year = 2020; year <= 2023; ++year) {
    Frame f{year, 185, 192, {}};
    if (year != 2021) f.clear = Reading{188, {year == 2020 ? .24 : .46, .64}};
    summers.push_back(summarize(compare(baseline, std::array{f})));
  }
  auto returned = recovery(summers, Channel::nbr, 2, .06);
  for (auto i : returned.first_ends)
    std::cout << summers[i].year << ' '; // 2022 2023
  std::cout << summers[returned.certain_by.value()].year << '\n'; // 2023
}
```

`summarize` returns annual medians by channel. The available median uses supported frames only. The full range takes medians across all scheduled frames with unsupported deficits in $[-2,2]$. This gives bounds by monotonicity. Pass `true` to include the seasonal reference interval as well. Windows have equal slot weights. Match the grid, season and observation schedule across years.

`recovery` applies the same persistence test to tolerance minus deficit in consecutive annual windows. Above-baseline values count as a return. Report the first possible and guaranteed **confirmation years** separately and retain years with no data. If neither exists the record ends without an observed return. The result does not establish tree survival, species composition, fuel reduction, hydrological function or carbon recovery. Grass and shrubs can restore greenness while the pre-fire canopy remains absent.

## Comparison and current methods

`agreement(cells, threshold)` takes `Footprint{score, positive, area}` with a fixed binary reference class. It bounds area-weighted sensitivity, specificity and ROC area under independent score intervals. Pairwise ROC comparisons award half credit for ties. The least favorable assignment puts positives at their lows and negatives at their highs. The opposite assignment gives the upper bound. Sorting negatives and summing their weights makes this $O(n\log n)$. `select` maximizes observed balanced accuracy on a supplied threshold grid using a policy that flags only lower-bound evidence. Larger thresholds win ties. Use disjoint geography or future dates to evaluate the selected rule. For probability sampling and uncertainty in reference labels see [map audit](../map_audit/).

[MOSEV](https://essd.copernicus.org/articles/13/1925/2021/) illustrates global, time-resolved MODIS severity contrasts. A [2025 paired dNBR and dNDVI analysis](https://www.mdpi.com/1424-8220/25/10/3097) uses Sentinel-2 time series to distinguish damage and regrowth. [Recent matched-control research](https://www.mdpi.com/1999-4907/17/11/1400) adds contemporaneous comparison areas to historical deficits, important under drought. [A 2026 analysis of doubly censored persistence](https://doi.org/10.5194/ascmo-12-111-2026) fits a duration distribution. Here the evidence is finite-calendar support for fixed thresholds. There is no fitted survival distribution or attribution model.

The [offline checks](tests/check_burn_scar.cpp) enumerate 61,236 persistence designs and their interval completions, test every bit of both Terra QA words and check binomial ranks and weighted ROC bounds independently. The [case guide](fires.md) includes the build commands and an independent array calculation.
