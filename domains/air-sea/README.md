# air-sea

*Status: draft (founded 2026-12-25, [ADR 0284](../../development/decisions/0284-cell-biology-microbiology-physiology-air-sea-and-biosphere-earth-workbench.md)). Bridge, height 3.* The exchange of momentum, heat, water and gases at the sea surface, where the atmosphere and the ocean act on each other ([ADR 0007](../../development/decisions/0007-atmosphere-and-ocean-as-coupled-system.md)).

## 1. Scope

| Module | Scope | Status |
|---|---|---|
| `fluxes` | COARE 3.5 Monin–Obukhov iterative bulk momentum/sensible/latent/evaporation fluxes, Charnock wind roughness, Weiss (1974) $\mathrm{CO}_2$ solubility, and Wanninkhof (2014) $\mathrm{CO}_2$ transfer velocity & flux | draft (C++: `air_sea::fluxes`) |
| `waves` | Exact finite-depth linear gravity-wave dispersion ($\omega^2 = gk\tanh kh$), group velocity & shoaling, JONSWAP / Pierson–Moskowitz spectra, surface Stokes drift, and turbulent Langmuir number | draft (C++: `air_sea::waves`) |

## 2. Dependencies

| Source | Used for |
|---|---|
| meteorology | The atmospheric boundary layer |
| oceanography | The ocean mixed layer, seawater properties, the propagation of waves |
| physis / calx | Verification (`calx::verification`) and continuum/thermodynamics conventions |

## 3. Used By

- `domains/climate` (`climate::coupled` directly links `air_sea::fluxes`, [ADR 0285](../../development/decisions/0285-meteorology-moist-ekman-and-climate-coupled-enso-milankovitch.md));
- `api/cpp/science/multiscale_life_earth.hpp` & the Multiscale Earth–Life Workbench (`applications/biosphere-earth-lab/`).

## 4. Notes & Proofs

- Theory note: [`theory/bulk-fluxes-and-surface-waves.md`](theory/bulk-fluxes-and-surface-waves.md)
- Formal Lean 4.36.0 proofs: [`formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean`](../../formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean) (`B28`–`B32`)
