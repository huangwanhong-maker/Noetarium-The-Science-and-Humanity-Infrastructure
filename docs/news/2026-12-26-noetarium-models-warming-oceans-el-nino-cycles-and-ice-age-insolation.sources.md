# Editorial Source Record

Prepared for *Noetarium Models Warming Oceans, El Niño Cycles and Ice-Age Insolation*, 26 December 2026, Asia/Tokyo.

## Scope

Founding of `air-sea` and expansion of `meteorology`, `climate`, `oceanography`, `geophysics`, `developmental-biology` and `ecology` on [main at 19a4ade1cb](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/19a4ade1cba2bbd7854a1241d06b6c237ee086c0), following [41176e7d6f](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/41176e7d6f15446d5ab8bc279e24071d1937c124). All reported values are drawn verbatim from [`experiment_summary.json`](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/experiment_summary.json).

## Calculations and checks

### Air–sea interface and ocean-leaf carbon (`domains/air-sea`, `domains/physiology/plants`)

At 10 m/s wind speed, COARE 3.5 yields surface stress 0.2744 N/m², evaporation 6.269 mm/day and JONSWAP significant wave height 2.964 m. At 420 ppm atmospheric CO₂, Farquhar–Ball–Berry C₃ leaf assimilation is 16.985 µmol CO₂ m⁻² s⁻¹, whereas baseline ocean uptake (Weiss 1974 solubility K₀ = 0.03322 mol L⁻¹ atm⁻¹ at 20 °C) is 0.1015 µmol m⁻² s⁻¹. Warming the sea surface by 4 °C flips net ocean uptake to −0.0106 µmol m⁻² s⁻¹.

### Climate and meteorology (`domains/climate`, `domains/meteorology`)

In the 200-year coupled three-box carbon–energy integration (`climate::coupled` standing on `air_sea::fluxes`), atmospheric CO₂ reaches 507.69 ppm and global temperature rises by 2.355 K, with total carbon mass-conservation residual `5.82e-11` PgC. The supercritical Jin (1997) ENSO recharge–discharge oscillator oscillates with period 3.917 years and warm-water volume leading SST by 15 months. Berger orbital geometry gives 65°N solstice insolation of 477.93 W/m² (present), 525.65 W/m² (Mid-Holocene), 470.51 W/m² (LGM) and 542.53 W/m² (Eemian). The moist sounding yields CAPE 2,229.2 J/kg and Ekman boundary layer depth 978.3 m.

### Emergence, oceanography, geophysics and ecology

Across the DIC sweep at constant alkalinity, seawater pH falls from 8.347 to 7.985 while the derived Revelle factor rises from 9.925 to 14.098. The Gierer–Meinhardt 1D reaction–diffusion domain forms 9 spatial peaks and the Lewis delayed-autoinhibition segmentation clock oscillates with period 46.5 minutes. Airy–Heiskanen isostasy places a 28,000 m crustal root beneath a 5,000 m mountain range (exact SymPy error `0.00e+00`).

## Verification

Every C++20 module passes root CTest (`-Wall -Wextra -Wpedantic -Werror`), independent SymPy parity (`api/tests/check_multiscale_life_earth.py`, `check_wave8_symbolic.py`) and pure-`Init` Lean 4.36.0 proofs (`ClimateAndAtmosphereLaws.lean`, `PatternIsostasyAndEcologyLaws.lean`, `PricesItrfCryoChemLaws.lean`).

## Illustrations

| Plate | Archive copy relative to docs/news | Public original |
| --- | --- | --- |
| Fig 4 | `assets/2026-12-26-air-sea-and-coupled-planetary-carbon.png` | [fig4_air_sea_and_coupled_planetary_carbon.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig4_air_sea_and_coupled_planetary_carbon.png) |
| Fig 6 | `assets/2026-12-26-planetary-climate-enso-milankovitch-cape.png` | [fig6_planetary_climate_enso_milankovitch_cape.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig6_planetary_climate_enso_milankovitch_cape.png) |
| Fig 7 | `assets/2026-12-26-emergence-turing-acidification-isostasy-ecology.png` | [fig7_emergence_turing_acidification_isostasy_ecology.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig7_emergence_turing_acidification_isostasy_ecology.png) |

All three public PNGs returned HTTP 200 (`image/png`) on 26 December 2026 and match the archived copies byte for byte. The offline edition at `assets/2026-12-26-noetarium-models-warming-oceans-el-nino-cycles-and-ice-age-insolation.html` embeds the same images.

## Relevant commit

| Commit | Change |
| --- | --- |
| [19a4ade1cb](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/commit/19a4ade1cba2bbd7854a1241d06b6c237ee086c0) | Expand Noetarium across 25 domains: 60 pure C++20 modules, 280 Lean 4.36.0 theorems, 100 SymPy checks, 2 zero-CDN workbenches & 16-page Gate-7 synthesis paper (ADRs 0283–0293) |
