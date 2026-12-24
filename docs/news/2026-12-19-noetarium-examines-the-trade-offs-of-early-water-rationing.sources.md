# Editorial Source Record

Prepared for *Noetarium Examines the Trade-Offs of Early Water Rationing*, 19 December 2026, Asia/Tokyo.

## Review boundary

The preceding news item on competing orbits ends at `288c8105d97d29702639ad2fef37070c04523a42`. The public `chemistry-waves` branch reached `156d4b406d25e30c74c3157b1283669cc0b6f520`. The four additional commits span 00:33 to 00:40 JST. The 19 December release notes and the domain guides describe the software changes.

| Commit | Change |
| --- | --- |
| `2a650dea29ad23133a5a3c84be5b853d44b1f1a5` | Connect daily climate records to drought and urban water analysis |
| `3bd30bf8a77f21020408933e04c6ded3b410bdbf` | Measure occupancy, ecosystem accounts and conservation tradeoffs |
| `b3244f9497b9df3df7168f8d2e7097d9d39f5b62` | Track changing extremes and stress test adaptation pathways |
| `156d4b406d25e30c74c3157b1283669cc0b6f520` | Map air quality from noisy stations and evaluate new sites |

## Observations and calculations

### Reservoir operation and drainage

`domains/hydrology/water_security.md` and `tests/check_water_security.cpp` describe the synthetic reservoir. It starts with 52,000 m³ in 80,000 m³ of capacity. The operating calculation protects 10,000 m³ from supply withdrawals, limits gross withdrawals to 28,000 m³ per month and includes 15% leakage. The target for downstream releases is 5,000 m³ per month under both policies. The rationing rule reduces requests when accessible water falls below 60,000 m³.

The first shortfalls occur in October and August respectively. In `reservoir.csv`, the largest monthly deficits occur in November at 13,200 and 8,898.56 m³. Annual shortfalls total 25,250 and 31,840.33 m³, including voluntary reductions. The worst monthly shortfall falls by 32.6% and the annual shortfall rises by 26.1%. Both shortage episodes continue in December, with 10,000 and 17,753.33 m³ still in storage. The cyclic reservoir sizing calculation in the same guide uses different assumptions.

`domains/hydrology/stormwater.md` and `tests/check_stormwater.cpp` compare two one-hectare layouts under 632.5 m³ of rainfall. The 500 m² basin receives 80% of paved runoff. The peak step-mean rate drops from 156.99 to 135.93 L/s. The integral of flow above 75 L/s drops from 126.58 to 61.22 m³. The 130.39 m³ of emergency spill returns to the common route upstream of the outlet. Adding it to the excess would double-count water. The tracer calculation accounts separately for export, transfer to soil, treatment and final storage.

### Weather, climate and the duration of risk

`domains/climate-risk/hazards.md` gives the constant-probability example. For independent annual maxima, 1 − 0.99³⁰ = 0.2603. `domains/climate-risk/pathways.md` describes the changing hazard, construction lead time, discounted costs, person-days of interruption and service targets. The tests use the World Bank and JBA Freetown catalogue for separate loss comparisons. The rainfall example in the article is illustrative.

`domains/climate/extremes/tests/hourly.py` aggregates the Melbourne file described in `data/registry/open-meteo-hourly.json`. Weather data by [Open-Meteo.com](https://open-meteo.com/en/docs/historical-weather-api) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), from Copernicus ERA5. The source file was retrieved on 30 October 2026. SHA-256 is `019abe4d9f96262b33798705999d99c9f2910ba0360f6bc1ec57c07ca51e4662`. The archive supplies gridded hourly estimates near Melbourne. Rainfall observations cover the preceding hour, so UTC daily totals run from the reading at 01:00 through the following midnight. The article uses 6,209 complete days from 2009 through 2025.

The wettest UTC day of 2025 was 12 March at 28.5 mm. The wettest five-day period was 31 October through 4 November at 51.2 mm. The 17-year maxima were 60.6 mm in one day in 2022 and 93.7 mm in five days in 2011. The 56 days above the 90th percentile in 2025 use a five-day seasonal window and the short 2009–2018 reference period. The independent Python comparison verified annual output for both the Melbourne input and 4,383 constructed days.

The warming experiment in `weather.cpp` uses synthetic daily weather at 37° north. It uses `domains/climate/adjustment` to preserve the 4 °C temperature change and `domains/climate/drought` for the three-month precipitation index and [FAO-56 reference evapotranspiration](https://www.fao.org/4/X0490e/x0490e08.htm). With 1,110 mm of rain in both cases, annual precipitation minus reference evapotranspiration is −181.65 and −340.23 mm. This is an atmospheric demand comparison over reference grass. The Melbourne record, reservoir inflows and storm hyetograph are separate inputs.

### Monitoring and conservation

`domains/air-quality/monitoring.md` uses six synthetic stations and three grid cells with 100, 200 and 300 residents. The estimated population-weighted mean is 11.8082. The sum of the population in each cell times its modelled probability of exceeding 13 gives 174.294 expected residents. The concentration units and threshold are illustrative.

`domains/ecology/occupancy/README.md` describes the repeated-visit model. In `nature.cpp`, the 320 simulated sites receive five visits in season one and one visit in season seven. The species is detected at 149 and 62 sites respectively. The known occupied counts are 181 and 190. The simulation uses a 32% per-visit detection probability. The fitted model estimates 33.66%. The uncertainty bands condition on fitted parameters.

`domains/ecology/accounts/README.md` compares four one-hectare cells. One hectare of the first habitat type persists, one is converted and another is mapped for the first time. `domains/ecology/conservation/README.md` and `conservation/tests/planning_reference.py` describe the scoring and enumeration checks. With budget eight and scenario weights of 0.60, 0.25 and 0.15, the plan optimising the weighted mean achieves 62.33% on average and 29.33% in its worst case. Maximising the minimum achieves 59.55% and 54.67% respectively. Both scores concern attainment of weighted targets.

## Verification and image delivery

The selected C++ test programs ran under CTest. The code used in the tests was compared with the public revision. The ten Python reference scripts for the five domains also ran successfully.

| Area | Programs | Checks passed |
| --- | ---: | ---: |
| Climate | 3 | 224 |
| Hydrology | 2 | 145 |
| Ecology | 3 | 216 |
| Climate risk | 4 | 178 |
| Air quality | 1 | 40 |
| Total | 13 | 803 |

The six figures use the [public gallery revision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/commit/9ef63ecd73082f3bffcbb79f2c05bba733208ba8) from 00:47 JST. The article and cover use HTTPS links pinned to that revision. All six files returned HTTP 200 with content type `image/png` without authentication. The downloads match the local copies and the figures regenerated from the weather, water security and nature experiments byte for byte. The standalone HTML embeds the PNGs for offline reading. The publishing JSON records each URL, revision, hash, caption, dimensions and local path.

| Offline copy | Committed gallery file |
| --- | --- |
| `assets/2026-12-19-matter-water-security.png` | `assets/gallery/matter-water-security.png` |
| `assets/2026-12-19-matter-stormwater.png` | `assets/gallery/matter-stormwater.png` |
| `assets/2026-12-19-matter-weather.png` | `assets/gallery/matter-weather.png` |
| `assets/2026-12-19-matter-drought.png` | `assets/gallery/matter-drought.png` |
| `assets/2026-12-19-matter-occupancy.png` | `assets/gallery/matter-occupancy.png` |
| `assets/2026-12-19-matter-conservation.png` | `assets/gallery/matter-conservation.png` |

The cover compares the two reservoir rules. The article and its offline edition remain prepared for editorial review.
