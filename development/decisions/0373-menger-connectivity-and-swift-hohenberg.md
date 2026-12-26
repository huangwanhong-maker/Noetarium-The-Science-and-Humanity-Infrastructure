# ADR 0373: Wave BZ — Menger k-Disjoint Corridor Connectivity & Swift-Hohenberg Polycentric Pattern Morphogenesis

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — 320-Module / 160-Room / 2,900-Theorem Expansion (`Ops 157–158`, Modules `313–316`)

## Context

Menger's Theorem establishes exact min-max duality between the maximum number of edge-disjoint $s$–$t$ paths and the minimum $s$–$t$ edge cut separating source from sink; in urban corridor networks, lateral cross-ties unlock edge-disjoint detours across staggered opposite-side faults that would otherwise sever isolated parallel trunks. In continuum spatial morphogenesis, the 1D Swift-Hohenberg equation $\partial_t u = r u - (\partial_x^2 + k_0^2)^2 u - u^3$ selects a finite characteristic wavelength $\lambda^* = 2\pi / k_0$ above $r_c = 0$ with universal secondary Eckhaus stability ratio $1/\sqrt{3}$ inside the neutral band and exact Lyapunov free-energy drop $-r^2/6$.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules:

1. `ploke::menger_connectivity_paths` — Exact 6-node integer Edmonds-Karp edge-disjoint path and residual BFS min-cut duality solver certifying zero Menger gap, Whitney endpoint-degree upper bounds, and cross-tie rerouting gain across staggered faults.
2. `urban::k_disjoint_corridor_redundancy` — Metropolitan corridor fault-resilience realization computing surviving throughput, $N-1$/$N-2$ security, and degradation curves with and without lateral cross-ties.
3. `klimax::swift_hohenberg_pattern` — Exact Swift-Hohenberg dispersion $\sigma(k) = r - (k^2 - k_0^2)^2$, neutral vs Eckhaus stability bands, Galerkin roll amplitude $\sqrt{4r/3}$, and Lyapunov free energy $-r^2/6$.
4. `urban::urban_polycentric_pattern_scale` — Polycentric metropolitan corridor realization predicting subcenter spacing $\lambda^*$, subcenter counts, and secondary Eckhaus stability of candidate urban wavelengths.

## Verification

- **Lean 4.36.0 (`#84`):** `formal/lean/Noetarium/MengerSwiftHohenberg/MengerConnectivityAndSwiftHohenbergLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O, exact SymPy parity & Rooms `157–158`.
