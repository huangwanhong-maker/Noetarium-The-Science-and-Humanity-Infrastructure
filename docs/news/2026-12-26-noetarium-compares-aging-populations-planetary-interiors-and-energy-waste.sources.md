# Editorial Source Record

Prepared for *Noetarium Compares Ageing Populations, Planetary Interiors and Energy Waste*, 26 December 2026, Asia/Tokyo.

## Scope

Demography (`mortality`, `decomposition`, `migration`, `households`), planetary science (`interiors`, `atmospheres`), cellular biomechanics (`cell-biology::mechanics`), industrial ecology (`energy`, `circularity`), disaster warning (`disaster-risk::warning`), structural statics (`civil-engineering::structures`), radiative transfer (`meteorology::radiation_budget`), navigation charts (`navigation::charts`) and metrology constants (`metrology::astronomical_constants`) on [main at 19a4ade1cb](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/19a4ade1cba2bbd7854a1241d06b6c237ee086c0), following [41176e7d6f](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/41176e7d6f15446d5ab8bc279e24071d1937c124). Numerical benchmarks are recorded in [`experiment_summary.json`](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/experiment_summary.json).

## Calculations and checks

### Demography (`domains/demography`)

Under the reference Gompertz–Makeham parameters, life expectancy at birth is 77.79 years, pure Gompertz modal age at death is 85.76 years (`0.00e+00` error against exact ln(γ/β)/γ) and Keyfitz entropy H is 0.1572. Kitagawa decomposition on the three-age test pair detects exact Simpson's paradox (`kitagawa_simpsons_paradox = true`, residual `0.00e+00`). The Rogers–Castro schedule attains its analytical labour peak at age 23.47 years.

### Planetary worlds (`domains/planetary-science`)

The two-layer differentiated Earth-scale model gives MoIF 0.3465 (vs 0.400 for a uniform sphere), with closed-form core-fraction inversion accurate to `5.55e-16`. Io tidal heating gives 2.238 W/m². At Earth's infrared optical depth (τ = 0.85), Eddington two-stream grey equilibrium yields surface temperature 287.98 K. Jeans thermal escape parameters at the exobase are 14.07 for H₂ and 195.46 for N₂ (exact mass ratio parity `0.00e+00`).

### Biomechanics, exergy, warning, trusses and precision

Kinesin-1 Brownian-ratchet stall force is 4.930 pN (`8.88e-16` SymPy error). At 0 °C outdoor temperature and 22 °C room temperature, Second-Law exergy efficiency is 6.81% for a 95% gas furnace vs 29.82% for a COP 4.0 heat pump. Infinite geometric recycling at retention r = 0.80 yields service multiplier `5.000`. Fukuzono inverse-velocity OLS recovers exact failure time `100.0` (`1.42e-14` error). The 2D pin-jointed truss Direct Stiffness solver closes Clapeyron energy balance to `1.11e-16` J. Myhre 2×CO₂ forcing is 3.708 W/m². Great-circle navigation from Tokyo to San Francisco saves 455.39 km relative to a constant-bearing rhumb line.

## Verification

All C++20 checks pass under root CTest, SymPy parity passes in `api/tests/check_multiscale_life_earth.py`, and 64 pure-`Init` Lean 4.36.0 theorems certify the underlying laws across `DemographyAndPlanetaryLaws.lean`, `MotorsExergyTrussAndWarningLaws.lean` and `RadiationEllipsoidAndCircularityLaws.lean`.

## Illustrations

| Plate | Archive copy relative to docs/news | Public original |
| --- | --- | --- |
| Fig 8 | `assets/2026-12-26-demography-and-planetary-worlds.png` | [fig8_demography_and_planetary_worlds.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig8_demography_and_planetary_worlds.png) |
| Fig 9 | `assets/2026-12-26-mechanics-exergy-trusses-and-precision.png` | [fig9_mechanics_exergy_trusses_and_precision.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig9_mechanics_exergy_trusses_and_precision.png) |

Both public PNGs returned HTTP 200 (`image/png`) on 26 December 2026 and match the archived copies byte for byte. The offline edition at `assets/2026-12-26-noetarium-compares-aging-populations-planetary-interiors-and-energy-waste.html` embeds the same images.

## Relevant commit

| Commit | Change |
| --- | --- |
| [19a4ade1cb](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/commit/19a4ade1cba2bbd7854a1241d06b6c237ee086c0) | Expand Noetarium across 25 domains: 60 pure C++20 modules, 280 Lean 4.36.0 theorems, 100 SymPy checks, 2 zero-CDN workbenches & 16-page Gate-7 synthesis paper (ADRs 0283–0293) |
