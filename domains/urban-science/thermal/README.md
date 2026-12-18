# Urban thermal environments

`urban::thermal` is a C++20 environmental analysis module. It combines measured site contrasts, exact time integrals above a chosen baseline, and radiative comparisons at a street section. It preserves the distinction between air, land surface and receiver-specific radiant temperatures. It uses [urban street sections](../theory/a-streets-section.md), [architecture's Sun convention](../../architecture/environment/include/architecture/environment/sun.hpp) and [physis's Stefan–Boltzmann constant](../../../foundations/physis/radiation/include/physis/radiation/black_body.hpp).

The [World Bank Urban Heat Management Handbook](https://documents1.worldbank.org/curated/en/099090225111530574/pdf/P170027-8734c3d2-9b13-4cd7-9ea9-7cea8dab1706.pdf#page=47) describes different spatial scales and measurements of urban heat. The [WMO overview and canopy-layer guidance](https://community.wmo.int/site/knowledge-hub/programmes-and-initiatives/urban/urban-heat-island) and [Stewart and Oke's Local Climate Zones](https://doi.org/10.1175/BAMS-D-11-00019.1) are starting points for defining suitable comparison sites. This module computes physical quantities under stated assumptions. It supplies no health thresholds, safety verdicts or causal attribution.

## 1. Choose the quantity and support

| `Field` | Meaning | Suitable input |
|---|---|---|
| `air` | Ambient air temperature | Contemporaneous, comparably shielded and sited thermometers |
| `surface` | Radiometric surface or skin temperature | Thermal imagery with emissivity correction, quality flags and time of acquisition |
| `radiant_sphere` | Equivalent radiant temperature of a spherical receiver | The street-section calculation below |
| `radiant_standing` | Equivalent radiant temperature from projected directional fluxes | Six-direction radiometry |

All readings are in °C. NaN represents missing data. Invalid physical temperatures and mixed fields are rejected. Surface thermal imagery samples roofs, pavement and vegetation at an overpass. Its value cannot substitute for a continuous ambient record. A [2026 observational study of urban trees](https://www.nature.com/articles/s41598-026-75519-8) highlights differences between air and surface cooling and sensitivity to canopy resolution and built form.

`contrast(samples, max_skew)` estimates a weighted urban mean minus a weighted reference mean within **one** observation window. Each side requires positive requested support. Give weights for the intended population, area or sampling design, including support with missing observations. The result exposes requested and valid weight, count, coverage and mean for each side. If a side has no valid readings, its mean and the difference are missing. Times must coincide by default. A nonzero `max_skew` permits a declared spread across timestamps.

The optional instrument standard deviations propagate as `√Σ(wᵢ σᵢ)² / Σwᵢ` per group, then combine in quadrature for the difference. With any contributing SD unknown, that error estimate is unavailable. These calculations assume independent measurement errors. Shared sensor bias, retrieval error, spatial correlation, differing elevations, local weather and sampling variability require separate treatment. No urban heat island magnitude is identifiable without a defensible reference.

```cpp
#include <urban/thermal/thermal.hpp>
#include <array>
#include <iostream>

int main() {
  namespace ut = urban::thermal;
  const ut::Instant t{};
  std::array sites{
      ut::Sample{t, ut::Zone::urban, 3., {ut::Field::air, 32.}, .4},
      ut::Sample{t, ut::Zone::urban, 1., {ut::Field::air, 36.}, .2},
      ut::Sample{t, ut::Zone::urban, 6., {ut::Field::air}},
      ut::Sample{t, ut::Zone::reference, 2., {ut::Field::air, 29.}, .3}};
  auto c = ut::contrast(sites);
  std::cout << c.urban_minus_reference << " K difference at "
            << c.urban.coverage() << " urban coverage\n";

  // Landsat 8/9 Collection 2 Level-2 ST_B10, ST_QA, ST_CDIST, QA_PIXEL.
  auto st = ut::landsat_temperature(44947, 200, 100, 64, {2., 1.});
  std::cout << st.temperature.celsius << " C surface temperature\n";
}
```

The synthetic contrast is +4 K with 40% of urban weight observed. The [USGS thermal example](https://www.usgs.gov/faqs/how-do-i-use-a-scale-factor-landsat-level-2-science-products) gives approximately 302.6 K for DN 44947. The function uses `0.00341802 DN + 149 − 273.15` °C. [Collection 2 thermal bands](https://developers.google.com/earth-engine/datasets/catalog/LANDSAT_LC08_C02_T1_L2) encode uncertainty in 0.01 K and cloud distance in 0.01 km. Supply maximum accepted uncertainty and minimum cloud distance explicitly. Water is excluded unless requested. The screen excludes invalid DN or auxiliary values, fill, dilation, cloud, cirrus, shadow, snow and medium, reserved or high confidence codes. See [USGS QA definitions](https://www.usgs.gov/landsat-missions/landsat-collection-2-quality-assessment-bands) and [surface temperature caveats](https://www.usgs.gov/landsat-missions/landsat-collection-2-surface-temperature). A masked result retains available QA metadata. `ST_QA` is a quality indicator and is never automatically treated as an independent instrument SD.

## 2. Compare time, places and occupants

`integrate` takes a contiguous partition per place in UTC seconds. Different places may be interleaved. Split at day/night boundaries, occupancy changes and abrupt changes of shading. Assign an expected occupant count for each interval. This lets a daytime destination and a nighttime residence carry different weights, an important feature of [hourly population and temperature analyses](https://www.sciencedirect.com/science/article/pii/S0048969718343742). Keep occupancy consistent between designs for the paired comparison. A count of zero leaves place-hours intact.

```cpp
#include <urban/thermal/thermal.hpp>
#include <array>
#include <chrono>
#include <iostream>

int main() {
  namespace ut = urban::thermal;
  using namespace std::chrono;
  const auto start = ut::Instant{sys_days{year{2025}/January/20}};
  const auto stop = start + minutes{90};
  std::array intervals{ut::Interval{
      10, start, stop, ut::Period::day, 17,
      {ut::Field::air, 24., 39.}, ut::Segment{ut::Field::air, 36., 26.}}};
  auto ledger = ut::integrate(intervals, {ut::Field::air, 30.});
  const auto& service = ledger.by_place.at(10).day.people.paired;
  std::cout << service.avoided_degree_hours << " avoided and "
            << service.added_degree_hours << " added person-degree-hours\n";
}
```

On each segment, temperature varies linearly. Integrate the positive part of `T − base` and time **strictly above** the base. A crossing produces a triangle whose exact area is half the peak excess times the positive duration. The ledger reports city and place totals, split into day, night and all. Each has two weightings, `place` in place-hours and `people` in person-hours. The base is an analyst-specified physical reference. The example's 30 °C is illustrative.

For paired segments let `A(t)` and `B(t)` be baseline and design excesses clipped at zero. The integral of `max(A−B,0)` is avoided excess and that of `max(B−A,0)` is added excess. Integrate their common lower envelope on either side of the crossing to keep both terms exact. The example gives 65.79 avoided and 42.84 added person-degree-hours. Reporting only the net would conceal the initial warming. The separate cooling and warming totals include changes below the base as well.

Each arm can contribute on its own valid support. The `paired` fields use their intersection. Include missing intervals explicitly with NaN endpoints. Durations above `max_interval` (default 3 h) remain in requested support and contribute no interpolated observations. Check the **original** sample gap before splitting a window, so splitting cannot silently repair a long gap. The ledger tracks the number of rejected long intervals. Zero supported hours mean there is no estimate. For time comparisons use the same observation windows and inspect coverage alongside totals.

## 3. Diagnose shade and longwave exchange

`standing` accepts six measured or modeled pairs `Flux{shortwave, longwave}` in W/m², from above, below, north, east, south and west. The angular weights are 0.06 above and below, 0.22 on each side. Include the solar beam in the directional measurements. The defaults for shortwave absorptance α and longwave emissivity ε are 0.70 and 0.97, following the [six-direction formulation](https://doi.org/10.1007/s00484-017-1332-2). The [SOLWEIG manual](https://umep-docs.readthedocs.io/en/latest/OtherManuals/SOLWEIG.html) describes a richer urban radiation model.

For either receiver use the incident shortwave and longwave fluxes `K` and `L` to compute absorbed energy `Q = αK + εL`. The equivalent mean radiant temperature is `(Q / (εσ))^(1/4) − 273.15` °C, with Stefan–Boltzmann constant `σ`. `longwave_exitance(effective_c)` provides blackbody-equivalent W/m². Use effective radiating temperatures that include reflection or provide measured exitances directly.

`street_radiation` solves a specific geometric scenario. The left and right faces of an `urban::section::Station` extend indefinitely parallel to the street over level terrain. A receiver sits at signed lateral offset (left positive) and height in metres, no higher than either finite wall. A horizontal, infinitely long shade strip may lie above the receiver within the canyon. Solar angles use radians, altitude above the horizon, azimuth clockwise from north. The result is instantaneous and ignores the Sun record's integration weight.

```cpp
#include <urban/thermal/thermal.hpp>
#include <iostream>
#include <numbers>

int main() {
  namespace ut = urban::thermal;
  const auto section = urban::section::read({{0,0}, {60,0}}, {
      {{{0,10}, {60,10}, {60,30}, {0,30}}, 20},
      {{{0,-22}, {60,-22}, {60,-8}, {0,-8}}, 8}});
  const auto& station = section.stations.at(5);
  const ut::Receiver receiver{4., 1.5};
  const auto pi = std::numbers::pi;
  architecture::environment::Sun sun{pi/3, pi};
  // DNI, sky, ground, left wall, right wall. Each pair is SW/LW in W/m².
  ut::Environment env{850, {125,360}, {110,540}, {65,475}, {50,445}};
  ut::Awning strip{1., 6., 4., .10, {20,470}};
  auto before = ut::street_radiation(station, receiver, sun, env);
  auto after = ut::street_radiation(station, receiver, sun, env, strip);
  std::cout << before.sphere.temperature.celsius << " to "
            << after.sphere.temperature.celsius << " equivalent radiant C\n";
}
```

For a sphere, each angular sector in the vertical cross-section occupies its angle divided by 2π of the full field of view. The ground, both walls, sky and awning fractions sum to one. The horizontal sky-view factor stored by `urban::section` uses a different projection. For the direct beam project the solar ray into the cross-section, test for wall and awning interception and multiply direct normal irradiance by the transmitted fraction and the sphere's projected-to-total area ratio 1/4. Diffuse radiances are isotropic over each sector. An awning can obscure both sky and upper walls. It transmits a specified fraction of their shortwave flux and replaces their longwave flux with its own underside emission.

In the synthetic example the spherical radiant temperature changes from 59.99 to 43.03 °C. With all shortwave terms zero at night and the same longwave fields, the calculation reverses from 29.43 to 32.65 °C. This is the modeled effect of substituting a warmer underside for much of the cold sky. Surface radiances, solar input and canopy properties are **prescribed**. The calculation omits feedback from changing material temperatures, multiple reflections, convection, transpiration, humidity, wind, finite street ends and time-dependent heat storage. It predicts the receiver's radiative environment only. Do not infer an equal change in air temperature. [Research on retro-reflective surfaces](https://www.nature.com/articles/s44284-024-00047-3) illustrates the importance of resolving radiation direction when testing reflective materials.

## 4. Verification and observed air temperatures

Run from the repository root. The C++ checks use no external data. The optional Python references require NumPy and SciPy.

```sh
src=domains/urban-science
out=build/earth-next/thermal
cmake -S "$src" -B "$out/gcc" -DURBAN_SCIENCE_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_urban_thermal
ctest --test-dir "$out/gcc" --output-on-failure -R '^check_urban_thermal$'
python3 "$src/thermal/tests/reference.py"
```

`reference.py` traces rays to the closest visible surface, locates changes by bisection, integrates the sphere's beam projection and uses independent SciPy quadrature of the temperature and excess curves. The C++ tests compare these values, the USGS thermal example, common support, continuity, phase totals, flux closure, transparent and obstructed beams, and nighttime reversal.

An optional comparison downloads [City of Melbourne microclimate measurements](https://data.melbourne.vic.gov.au/explore/dataset/microclimate-sensors-data/) on first use. The script uses curl when available and otherwise Python's URL reader.

```sh
python3 "$src/thermal/tests/validate_melbourne.py" "$out/gcc/check_urban_thermal" \
  --cache "$out" --output "$out/melbourne-air.csv"
```

The window covers 20–21 January 2025 in Melbourne (AEDT, UTC+11). A reproducibility run read 1,151 reports across four sensors in a three-day UTC buffer. It used the reported receipt timestamp, masked conflicting duplicates and gaps over 30 minutes, clipped to the 48-hour window, and split at 07:00 and 19:00 local time. These are illustrative clock windows. Both contain 24 requested hours per site over the two days. SciPy integrated all 783 resulting intervals independently. No occupancy or intervention effects were inferred.

| Device suffix and site | Valid 07–19 h | Mean °C | Degree-hours over 30 °C | Valid 19–07 h | Mean °C | Degree-hours over 30 °C |
|---|---:|---:|---:|---:|---:|---:|
| 01 Birrarung Marr Park | 24.00 | 28.26 | 24.78 | 24.00 | 22.47 | 2.10 |
| 02 101 Collins St rooftop | 21.49 | 27.94 | 20.51 | 20.99 | 24.57 | 2.88 |
| 04 Batman Park | 24.00 | 26.67 | 10.82 | 23.25 | 23.33 | 2.13 |
| 08 Swanston St tram stop | 21.89 | 27.90 | 19.05 | 22.83 | 23.75 | 2.53 |

The table checks agreement on measured values. Different siting, sensor heights, receipt latency and incomplete coverage limit comparisons. These four urban sites alone cannot establish an urban–rural contrast. Data may be revised upstream. Retain all caches and optional interval tables in the ignored build directory.

Modified from City of Melbourne, [Microclimate sensors data](https://data.melbourne.vic.gov.au/explore/dataset/microclimate-sensors-data/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Changes consist of subsetting, quality screening, interpolation and time aggregation.
