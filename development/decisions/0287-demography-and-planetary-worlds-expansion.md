# ADR 0287: Demography Laws and Comparative Planetary Worlds Expansion

*Date: 2026-12-25. Status: accepted.*

## Context

Following the founding of the four remaining planned domains (`cell-biology`, `microbiology`, `physiology`, `air-sea`) and the expansion of `meteorology`, `climate`, `developmental-biology`, `oceanography`, `geophysics`, and `ecology` (ADRs 0283–0286), two existing pure-C++20 domains still carried canonical `planned` modules in their specifications:

1. **`domains/demography`** listed `mortality`, `decomposition`, and `migration` as planned alongside `lifetable`, `fertility`, `projection`, and `health`.
2. **`domains/planetary-science`** listed `interiors` and `atmospheres` as planned alongside `magnetism` and `surfaces`.

Both domains govern foundational quantitative laws of populations and planetary worlds whose exact algebraic identities can be simultaneously compiled in pure zero-I/O C++20 and formally verified in pure-`Init` Lean 4.36.0.

## Decision

Implement five pure header-only C++20 modules across `domains/demography` and `domains/planetary-science`, verify all eleven CTest suites across both domains, and certify 24 core demographic and planetary-worlds theorems in Lean 4.36.0:

1. **`demography::mortality`** (`domains/demography/mortality/include/demography/mortality/mortality.hpp`):
   - Gompertz–Makeham hazard, cumulative hazard, survival, death density, exact pure-Gompertz modal age $x_{\text{mode}} = \gamma^{-1}\ln(\gamma/\beta)$, mortality doubling time $\ln(2)/\gamma$, Simpson life expectancy $e_0$, and profiled parameter fitting.
   - Lee–Carter (1992) bilinear log-mortality decomposition via exact symmetric Jacobi SVD satisfying canonical identifiability $\sum_x b_x = 1$, $\sum_t k_t = 0$, and random-walk-with-drift mortality forecasting.
2. **`demography::decomposition`** (`domains/demography/decomposition/include/demography/decomposition/decomposition.hpp`):
   - Kitagawa (1955) exact two-factor crude-rate decomposition into Rate Effect + Composition Effect with per-age attribution and Simpson's-paradox detection.
   - Keyfitz (1977) life-table entropy $H$ and Vaupel–Canudas-Romo (2003) lifespan disparity $e^\dagger$ directly over `demography::lifetable::LifeTable` and continuous survival functions ($H = 1$ constant hazard, $H = 1/2$ uniform survival, perturbation elasticity $\Delta e_0 / e_0 \approx H \delta$).
3. **`demography::migration`** (`domains/demography/migration/include/demography/migration/migration.hpp`):
   - Rogers–Castro (1981) 7- and 9-parameter multi-exponential migration age schedules with exact labor-peak mode, Gross Migraproduction Rate, exact demographic balancing equation, and open-population cohort-component projection step.
4. **`planetary_science::interiors`** (`domains/planetary-science/interiors/include/planetary_science/interiors/interiors.hpp`):
   - Exact two-layer differentiated planetary mass, bulk density, Moment-of-Inertia factor $\mathrm{MoIF} < 2/5$, exact closed-form MoIF-to-core inversion $(f, \rho_c)$, analytical and numerical spherical hydrostatic central pressure, Kelvin–Love solid-body $k_2$, and Peale–Cassen–Reynolds eccentricity tidal heating (reproducing Io's $>2\ \mathrm{W/m^2}$ volcanic flux).
5. **`planetary_science::atmospheres`** (`domains/planetary-science/atmospheres/include/planetary_science/atmospheres/atmospheres.hpp`):
   - Stellar irradiance and fast-rotator radiative equilibrium $T_{\text{eq}}$, Eddington two-stream gray greenhouse surface and skin temperatures (Earth, Mars, Venus, Titan), hydrostatic scale height, dry adiabatic lapse rate, and Jeans (1925) thermal atmospheric escape.
6. **Formal Verification (`formal/lean/Noetarium/Worlds/DemographyAndPlanetaryLaws.lean`)**:
   - 24 machine-checked pure-`Init` Lean 4.36.0 theorems (`W01`–`W24`, zero Mathlib, zero `sorry`, zero warnings), raising the session's verified pure-`Init` Lean proof corpus to **160 theorems** across 6 formal modules.

## Consequences

- `domains/demography` grows to 7 verified C++20 modules (7/7 CTests pass, 0 regressions).
- `domains/planetary-science` grows to 4 verified C++20 modules (4/4 CTests pass, 0 regressions).
- All 5 new headers pass strict `-std=c++20 -Wall -Wextra -Wpedantic -Werror` with zero I/O headers and zero DAG cycle introductions.
- Companion scholarly theory notes live at `domains/demography/theory/mortality-decomposition-migration.md` and `domains/planetary-science/theory/interiors-and-atmospheres.md`.
