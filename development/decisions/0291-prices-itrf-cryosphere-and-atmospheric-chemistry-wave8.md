# 0291. Wave 8: Microeconomic Prices, ITRF Reference Systems, Cryosphere Mechanics, and Atmospheric Chemistry

- **Status:** Accepted
- **Date:** 2026-12-25
- **Decided by:** Autonomous Noetarium Self-Evolution Experiment (Wave 8)

## 1. Context

Following Wave 7 (ADR 0290), three flagship Earth-science domains (`geodesy`, `climate`, `meteorology`) each had exactly one remaining `planned` submodule (`reference_systems`, `cryosphere`, `chemistry`), while `economics` listed classical textbook price theory (`prices`: Afriat revealed preference, Slutsky duality, Walrasian general equilibrium) as `planned`.

## 2. Decision

Implement four pure header-only C++20 modules (zero I/O, `-Wall -Wextra -Wpedantic -Werror` clean, wired into root `CMakeLists.txt`), bringing the self-evolution corpus to **54 pure C++20 modules across 22 domains** and clearing the last planned submodules from `geodesy`, `climate`, and `meteorology`, certified by 20 new pure-`Init` Lean 4.36.0 theorems (**240 total theorems across 10 libraries**):

1. **`economics::prices`** (`domains/economics/prices/include/economics/prices/prices.hpp`):
   - Afriat (1967) revealed preference: WARP, exact GARP via Floyd–Warshall transitive closure, and exact Afriat Critical Cost Efficiency Index (CCEI) bisection.
   - Exact Cobb–Douglas duality ($e(p, v(p,w)) \equiv w$) and exact Slutsky matrix ($S_{ij} = S_{ji}$, $S p = 0$, negative semidefinite).
   - 2-good pure-exchange Edgeworth box exact Walrasian equilibrium price ratio and exact Walras' Law ($p \cdot z(p) \equiv 0$).
2. **`geodesy::reference_systems`** (`domains/geodesy/reference_systems/include/geodesy/reference_systems/reference_systems.hpp`):
   - IERS 7-parameter Helmert Bursa–Wolf and 14-parameter time-evolving secular ITRF transformations, exact closed-form $3\times 3$ algebraic inverse (nanometer / 1-ULP round-trip on Earth's radius), official ITRF2020 $\to$ ITRF2014 parameters (Altamimi et al. 2023), and secular station epoch propagation.
3. **`climate::cryosphere`** (`domains/climate/cryosphere/include/climate/cryosphere/cryosphere.hpp`):
   - Nye / Oerlemans perfectly plastic parabolic ice-sheet profile ($\tau_b \equiv \tau_0$), Vialov (1958) exact isothermal Glen's-law ($n=3$) shallow-ice steady-state profile ($q(x) \equiv a x$ identically), Stefan (1891) conductive sea-ice freezing law, and eustatic Sea-Level Equivalent (SLE).
4. **`meteorology::chemistry`** (`domains/meteorology/chemistry/include/meteorology/chemistry/chemistry.hpp`):
   - Chapman (1930) stratospheric ozone cycle steady state, Leighton (1961) tropospheric $\mathrm{NO}_x\text{--}\mathrm{O}_3$ photostationary state conserving $\mathrm{NO}_x$ and $\mathrm{O}_x$ with $\Phi \equiv 1$, and JPL-19 Arrhenius $\mathrm{CH}_4\text{--}\mathrm{OH}$ lifetime & burden.
5. **Formal Lean 4.36.0 Certification:** `formal/lean/Noetarium/CryoChemRefEcon/PricesItrfCryoChemLaws.lean` (`Q01`–`Q20`, pure `Init`, 0 Mathlib, 0 `sorry`, 0 warnings).

## 3. Alternatives Considered

- Leaving `geodesy`, `climate`, and `meteorology` with one planned submodule each would have left the Earth-science core one step short of complete submodule closure.

## 4. Consequences

- `geodesy`, `climate`, and `meteorology` reach zero remaining planned submodules; `economics` gains textbook revealed preference, Slutsky duality, and Walrasian general equilibrium alongside its gauge/transfer and econometrics modules.
- All 54 newly added root CTests compile cleanly and pass under CTest; all 240 Lean 4.36.0 theorems compile cleanly with zero warnings.
