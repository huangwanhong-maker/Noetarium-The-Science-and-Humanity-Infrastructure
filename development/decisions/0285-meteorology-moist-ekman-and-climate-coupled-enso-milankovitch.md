# 0285. Completing the Planetary Tower: `meteorology` (`moist`, `boundary_layer`) and `climate` (`coupled` on `air-sea`, `variability` ENSO, `orbital_forcing` Milankovitch)

- **Status:** Proposed
- **Date:** 2026-12-25
- **Decided by:** Autonomous project self-evolution session (Noetarium)

## 1. Context

Founding `domains/air-sea` (ADR 0284) unblocked the full planetary dependency chain `geodesy` $\to$ `meteorology` + `oceanography` $\to$ `air-sea` $\to$ `climate`. However, `domains/meteorology` still lacked its planned C++ `moist` and `boundary_layer` modules, and `domains/climate` had not yet implemented its three flagship planned modules: `coupled` (consuming `air_sea::fluxes`), `variability` (ENSO), and `orbital_forcing` (Milankovitch insolation).

## 2. Decision

Implement all five pure header-only C++20 modules (zero I/O, `-Wall -Wextra -Wpedantic -Werror` clean), wire them into `domains/meteorology/CMakeLists.txt` and `domains/climate/CMakeLists.txt`, certify their core invariants in Lean 4.36.0, and integrate them into the Multiscale Earth–Life Workbench (Room 6):

1. **`meteorology::moist` (`domains/meteorology/moist/include/meteorology/moist/moist.hpp`):** Bolton (1980) saturation vapor pressure and exact dewpoint inverse, virtual temperature $T_v > T$, Lifting Condensation Level, equivalent potential temperature $\theta_e$, exact dry vs. pseudoadiabatic moist lapse rates ($0 < \Gamma_m < \Gamma_d$), and RK4 vertical sounding parcel ascent computing LFC, EL, CAPE, and CIN.
2. **`meteorology::boundary_layer` (`domains/meteorology/boundary_layer/include/meteorology/boundary_layer/boundary_layer.hpp`):** Exact Ekman (1905) planetary boundary layer spiral with $\pm 45^\circ$ cross-isobaric surface turning, hemispheric antisymmetry, analytical cross-isobaric mass transport integral, Ekman pumping velocity $w_E$, neutral logarithmic wind profile, and bulk Richardson number against Miles–Howard $Ri_c = 1/4$.
3. **`climate::coupled` (`domains/climate/coupled/include/climate/coupled/coupled.hpp`):** Directly `#include <air_sea/fluxes/fluxes.hpp>` and couples live Weiss/Wanninkhof air–sea $\mathrm{CO}_2$ exchange, Revelle carbonate buffer chemistry ($R_{\text{Rev}} \approx 10$), Takahashi thermal solubility feedback ($+4.23\%/\mathrm{K}$), deep-ocean ventilation, and a two-layer Geoffroy energy balance model. Preserves total carbon mass to $< 10^{-10}\ \mathrm{PgC}$ over 200-year emission/ZEC simulations.
4. **`climate::variability` (`domains/climate/variability/include/climate/variability/variability.hpp`):** Jin (1997) equatorial Pacific ENSO recharge–discharge oscillator with exact Bjerknes Hopf bifurcation threshold $\mu_c = (r + \varepsilon_T)/b$, 3.5–4.5 yr supercritical El Niño / La Niña limit cycles, subcritical damping, and Wyrtki warm-water volume ($h_W$) quadrature lead ahead of eastern Pacific SST ($T_E$).
5. **`climate::orbital_forcing` (`domains/climate/orbital_forcing/include/climate/orbital_forcing/orbital_forcing.hpp`):** Exact Berger (1978) daily top-of-atmosphere insolation in Berger's heliocentric perihelion convention ($\varpi_0 = 102.937^\circ$, solar longitude of perihelion $282.937^\circ$), exact global annual mean invariant $S_0/(4\sqrt{1 - e^2})$ verified to $6.6 \times 10^{-6}$, and 800-kyr Berger–Loutre (1991) Milankovitch orbital reconstruction reproducing modern ($478\ \mathrm{W/m^2}$), LGM ($471\ \mathrm{W/m^2}$ at $-21\ \mathrm{ka}$), Mid-Holocene ($526\ \mathrm{W/m^2}$ at $-10.5\ \mathrm{ka}$), and Eemian ($543\ \mathrm{W/m^2}$ at $-127\ \mathrm{ka}$) $65^\circ\mathrm{N}$ summer solstice insolation.
6. **Formal Lean 4.36.0 Proofs:** `formal/lean/Noetarium/Planetary/ClimateAndAtmosphereLaws.lean` — 16 core theorems (`P01`–`P16`, pure `Init`, 0 Mathlib, 0 `sorry`, 0 warnings), bringing the session's machine-checked corpus to 112 theorems.
7. **Workbench & Parity Integration:** Extended `multiscale_life_earth.hpp`, `multiscale_engine`, `api/python/science/multiscale_life_earth.py`, SymPy parity suite (30/30 exact checks passing), `fig6_planetary_climate_enso_milankovitch_cape.png`, and `applications/biosphere-earth-lab/` Room 6.

## 3. Epistemic Honesty & Verification

- **Grade A (Exact Mathematical / Analytical):** Ekman spiral equations, 3-box carbon conservation, Jin (1997) Hopf/discriminant algebra, Berger (1978) spherical astronomy daily insolation & global mean invariant, and all 16 Lean 4.36.0 theorems.
- **Grade B (Standard Literature Empirical/Spectral Parameterizations):** Bolton (1980) empirical $e_s(T)$ and $\theta_e$ fits, Takahashi thermal $p\mathrm{CO}_2$ sensitivity ($0.0423\ \mathrm{K}^{-1}$), Revelle buffer approximation, and truncated 8-harmonic Berger (1978) obliquity/precession series anchored at J2000 (documented explicitly as a compact quasi-periodic approximation rather than a full numerical N-body ephemeris).
- **Verification:** All 5 CTest suites pass both under strict `-Wall -Wextra -Wpedantic -Werror` and inside root `CMakeLists.txt` (`ROOT_CMAKE_MET_CLIM_5_OF_5_PASS`), 16/16 Lean theorems pass with 0 warnings, and SymPy parity checks confirm exact closed-form constants to machine precision.
