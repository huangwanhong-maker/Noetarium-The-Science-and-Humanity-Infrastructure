# ADR 0359: Wave BL — Kramers–Moyal First-Passage Default Barriers & Forman Discrete Morse Watershed Flows

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 129–130`, Modules `257–260`)

## Context

Structural default risk in credit markets and flood-catchment topology in urban hydrology are governed by exact boundary-crossing and critical-cell conservation laws. First-passage hitting times of drifted diffusions follow the exact inverse Gaussian (Wald) law solving the Kolmogorov backward equation, while 2D urban terrain complexes obey Forman discrete Morse inequalities and Euler–Poincaré invariants under watershed splitting.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains:

1. `klimax::kramers_moyal_fpt` (`foundations/klimax/kramers_moyal_fpt/include/klimax/kramers_moyal_fpt.hpp`) — Exact inverse Gaussian first-passage density, moments ($\mathbb{E}[\tau] = a/\mu$, $\mathrm{Var}(\tau) = a\sigma^2/\mu^3$, $\mathrm{CV}^2 = 1/\mathrm{Pe}$), mode, Laplace transform solving $\frac{1}{2}\sigma^2 u'' + \mu u' - su = 0$, two-sided corridor splitting probability, reflection-principle CDF, and log-time Simpson quadrature certification.
2. `economics::first_passage_default_barrier` (`domains/economics/first_passage_default_barrier/include/economics/first_passage_default_barrier.hpp`) — Black–Cox/Merton structural default barrier realization mapping equity cushion, distress drift, and volatility to Arrow–Debreu default prices and early-default risk.
3. `ploke::discrete_morse_forman` (`foundations/ploke/discrete_morse_forman/include/ploke/discrete_morse_forman.hpp`) — Explicit acyclic Forman discrete gradient vector fields on 3×3 urban disk ($\chi = 1$) and periodic torus ($\chi = 0$) complexes across single-basin and twin-basin flood regimes, certifying weak/strong Morse inequalities, cell-matching conservation, and Morse cancellation persistence.
4. `urban::morse_terrain_watershed_flow` (`domains/urban-science/morse_terrain_watershed_flow/include/urban/morse_terrain_watershed_flow.hpp`) — Urban watershed realization tracking active flood retention sinks, critical overflow saddle passes, and levee breach cancellation margins.

## Verification

- **Lean 4.36.0 (`#69`):** `formal/lean/Noetarium/KramersMorse/FirstPassageAndMorseLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `129–130` in `applications/meta-foundations-lab`.
