# climate

*Status: draft. Bridge, height 4.* The climate system: the coupled ocean and atmosphere, its energy balance, its zones, its variability, and its astronomical forcing; since ADR 0135, its first models with folds in nature, on which kinesis's detectors of critical transitions are held.

## 1. Scope

| Module | Scope | Status |
|---|---|---|
| `zones` | Climatic zones and their classification: Köppen–Geiger after Peel et al. (2007) and Beck et al. (2018), with dry months after Gaussen | draft (JavaScript: `climate.js`) |
| `energy_balance` | The planet's energy balance in one temperature with the ice–albedo feedback (Budyko, Sellers; North, Cahalan and Coakley 1981): a ramp albedo, whose folds are non-smooth and give no slowing before them, and a smooth one, whose folds do; equilibria, their restoring rates, the folds in closed form or by extremum (ADR 0135) | draft (C++) |
| `overturning` | The overturning of a basin in two boxes, Stommel's with Cessi's exchange law, in Berglund and Gentz's dimensionless form: the slow–fast pair and its reduction, the folds y± = 2/3 ± √(η² − 3)/(3η), the bistable interval of freshwater forcing, equilibria as a cubic's roots (ADR 0135) | draft (C++) |
| `two_layer` | Exact Geoffroy et al. (2013) Parts I & II two-layer ocean-atmosphere energy balance model with analytical modal decomposition ($\tau_f = 3.88$ yr, $\tau_s = 241.6$ yr, $\mathrm{ECS} = 3.27$ K, $\mathrm{TCR} = 2.014$ K), Gregory regression efficacy-bias audit, and declared naive baselines (ADR 0213) | draft (C++) |
| `landscape` | Potential/thermodynamic climate landscape & bifurcation continuation (ADR 0195; speculative construction pending observational calibration) | draft (C++, speculative) |
| `geochem_sphere` | Spherical geochemical PDE & Turing patterns (ADR 0195; speculative construction; general spherical operator scheduled for migration to `physis`) | draft (C++, speculative) |
| `memory_lag` | Multiscale climate memory & criticality masking on `klimax::memory` (ADR 0195) | draft (C++) |
| `renormalization` | Spatial/spectral/network climate renormalization on `klimax::rg` (ADR 0195; speculative) | draft (C++, speculative) |
| `predictability` | Weather/climate ensemble predictability & subgrid closure on `calx::linalg` / `calx::transforms` (ADR 0195) | draft (C++) |
| `cascades` | Coupled tipping cascades & snowball loops on `klimax::cycles` (ADR 0197) | draft (C++) |
| `rtipping` | Rate-induced tipping (R-tipping) thresholds (ADR 0197) | draft (C++) |
| `attribution` | Regularized optimal fingerprinting & AR(1) Time of Emergence attribution (ADR 0197) | draft (C++) |
| `adaptation` | Coupled socio-ecological adaptation-lag dynamics with Neutrality Declaration §3.6 guardrail (ADR 0197) | draft (C++) |
| [`extremes`](extremes/) | Daily heat, rainfall, spell and compound indices, calendar-day thresholds, in-base bootstrap and robust trends | draft (C++) |
| [`adjustment`](adjustment/) | Seasonal empirical quantile mapping, additive temperature changes and separate precipitation occurrence and intensity adjustment | draft (C++) |
| [`drought`](drought/) | FAO-56 grass reference evapotranspiration, monthly climatic water balance, seasonal gamma SPI and censored drought episodes | draft (C++) |
| [`event_risk`](event_risk/) | Fixed-threshold climate events, bias-reduced regression, circulation-conditioned and standardized risks, extrapolation diagnostics and bounds on causal interpretations | draft (C++) |
| [`reconstruction`](reconstruction/) | Seasonal trajectory ensembles, correlated observation errors, budgeted sensor placement and outage testing on [held-out Pacific temperatures](reconstruction/pacific.md) | draft (C++) |
| [`footprints`](footprints/) | Regional hot and dry events, spatial patches and their evolution, dependence in simultaneous extent, analogue outlooks and verification on later years | draft (C++) |
| [`moisture`](moisture/) | Atmospheric water vapor and its transport from vertical profiles, convergence across spherical boundaries and moving surveys, prediction checks on [two Arctic research flights](moisture/arctic.md) | draft (C++) |
| [`humid_heat`](humid_heat/) | Pressure-dependent wet bulb, instrument uncertainty and joint frequency under alternative temperature–moisture dependence, with [paired observations in Ghent](humid_heat/ghent.md) | draft (C++) |
| `coupled` | Coupled 3-box ocean–atmosphere carbon & 2-layer energy model standing directly on `air_sea::fluxes`, Revelle carbonate buffer, Takahashi thermal feedback, exact carbon conservation (`< 1e-10 PgC`) | draft (C++: `climate::coupled`, [ADR 0285](../../development/decisions/0285-meteorology-moist-ekman-and-climate-coupled-enso-milankovitch.md)) |
| `variability` | Jin (1997) ENSO recharge–discharge oscillator: exact Bjerknes Hopf bifurcation threshold $\mu_c$, 3.5–4.5 yr limit cycle, and Wyrtki warm-water volume quadrature lead | draft (C++: `climate::variability`, [ADR 0285](../../development/decisions/0285-meteorology-moist-ekman-and-climate-coupled-enso-milankovitch.md)) |
| `orbital_forcing` | Exact Berger (1978) daily insolation & global mean invariant $S_0/(4\sqrt{1-e^2})$, plus 800-kyr Berger–Loutre (1991) Milankovitch 65°N reconstruction (Mid-Holocene, LGM, Eemian) | draft (C++: `climate::orbital_forcing`, [ADR 0285](../../development/decisions/0285-meteorology-moist-ekman-and-climate-coupled-enso-milankovitch.md)) |
| `cryosphere` | Ice-sheet & sea-ice mechanics: Nye parabolic profile ($\tau_b \equiv \tau_0$), Vialov (1958) exact isothermal Glen's-law ($n=3$) shallow-ice steady-state profile ($q(x) \equiv a x$), Stefan (1891) conductive sea-ice freezing law, and eustatic Sea-Level Equivalent | draft (C++: `climate::cryosphere`, [ADR 0291](../../development/decisions/0291-prices-itrf-cryosphere-and-atmospheric-chemistry-wave8.md)) |

## 2. Dependencies

| Domain | Used for |
|---|---|
| meteorology | The atmosphere |
| oceanography | The ocean |
| geography | The land surface |
| astronomy | Orbital elements, insolation |
| air-sea | Coupling between ocean and atmosphere |

Foundations: physis; calx; kinesis (with morphe and tyche beneath it), whose detectors of critical transitions read the models' records in the checks.

## 3. Code

`js/index.js` exports `climate.js`. The C++ is header-only, a target `climate::<module>` for each module (`CMakeLists.txt`). The checks are run by the command below:

- **the classification** (JavaScript): fifteen constructed climates, each meeting one rule; invariance of the class under the group (S₆ × S₆) ≀ Z/2 acting on the months; every class reachable;
- **the energy balance** (18): the ramp's folds and equilibria at their closed forms; its constant restoring rate B/C on a branch; the smooth form's folds where the rate vanishes; the smooth balance driven towards its fold read as slowing by kinesis, and the ramp's not;
- **the overturning** (13): the folds, the interval [0.964, 1.480] at η² = 7.5 and Ginzburg and Landau's condition; the cubic's equilibria; the slow–fast pair following its reduction; the forcing rising towards the fold read as slowing.

```
node domains/climate/tests/run-tests.mjs
```

The comparison of our classification with the published maps of Beck et al. reads the data library's products, and is the Earth Atlas's.

### 3.1 Daily climate and water demand

For a station or grid cell, start with the [daily records and coverage checks](extremes/). The optional [Open-Meteo example](extremes/tests/hourly.py) aggregates registered reanalysis data with distinct hour boundaries for instantaneous temperatures and preceding-hour rain. [Quantile adjustment](adjustment/) compares observed and simulated distributions by season. Evaluate it on held-out years before using adjusted values in a scenario.

The [drought guide](drought/) compares precipitation deficits and reference evapotranspiration. It reports precipitation-only SPI and the signed climatic water balance. Use [hydrology](../hydrology/) for storage, runoff and routing.

The [event risk guide](event_risk/) compares two climate states at a common mix of weather conditions. Its optional public example examines 147 Central England winters and shows why a warming association can change sign after adding calendar year. It also treats small ensemble counts and zero events.

The [footprint guide](footprints/) tracks where heat follows low rainfall and tests how spatial dependence affects the chance of widespread exposure. The optional NOAA example covers 344 US climate divisions and compares historical scenarios with outlooks using the preceding three months of precipitation.

The [moisture guide](moisture/) follows water vapor through the atmosphere. Its [dropsonde study](moisture/arctic.md) compares transport across a survey boundary with convergence estimated from local wind and humidity gradients, then tests sensitivity to missing flight segments.

The [humid heat guide](humid_heat/) estimates thermodynamic wet bulb and separates temperature and moisture contributions. The [Ghent example](humid_heat/ghent.md) checks nearby instruments, compares canopy and pavement sites and shows how keeping a day's humidity readings together changes threshold counts.

```sh
cmake -S domains/climate -B build/climate -DCMAKE_BUILD_TYPE=Release
cmake --build build/climate --target check_climate_extremes check_climate_adjustment check_climate_drought check_climate_event_risk check_climate_footprints check_climate_reconstruction check_climate_network check_climate_moisture check_climate_humid_heat
ctest --test-dir build/climate -R '^check_climate_(extremes|adjustment|drought|event_risk|footprints|reconstruction|network|moisture|humid_heat)$' --output-on-failure
```

All nine test programs run offline. Each module guide links to its independent reference calculation.

## 4. Notes

- [The Köppen–Geiger classification of climates, and the climate diagram](theory/koppen-geiger-classification.md)
- [Coupled carbon–climate dynamics, ENSO recharge–discharge & Milankovitch orbital forcing](theory/coupled-carbon-enso-and-milankovitch.md)
- [Cryosphere ice-sheet mechanics, Stefan sea-ice growth, and eustatic sea-level equivalent](theory/cryosphere-ice-sheets-and-sea-ice.md)

## 5. Used By

The Earth Atlas.
