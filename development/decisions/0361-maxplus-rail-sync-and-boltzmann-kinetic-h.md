# ADR 0361: Wave BN — Max-Plus Tropical Eigen-Synchronization & Discrete Boltzmann Kinetic H-Theorem

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 133–134`, Modules `265–268`)

## Context

Synchronized public-transit timetables evolve in the max-plus semiring $(\mathbb{R} \cup \{-\infty\}, \max, +)$, where minimum achievable headway is pinned by Karp's critical circuit mean $\lambda$ and delay propagation follows the idempotent Kleene star $B^*$. In parallel, pairwise elastic wealth exchange in kinetic econophysics obeys a discrete Boltzmann collision operator that strictly conserves mass and mean wealth while monotonically dissipating the $H$-functional toward a unique geometric Maxwell–Boltzmann–Gibbs equilibrium.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains:

1. `ploke::tropical_eigen_maxplus_sync` (`foundations/ploke/tropical_eigen_maxplus_sync/include/ploke/tropical_eigen_maxplus_sync.hpp`) — Exact 3-station coupled rail-loop max-plus engine computing Karp's critical circuit mean $\lambda$, normalized Kleene star $B^* = \bigoplus_{k=0}^2 (A - \lambda)^{\otimes k}$, idempotency residual $(B^*)^2 = B^*$, exact eigenvector $A \otimes v = \lambda \otimes v$, and shock delay propagation with recovery buffers.
2. `urban::maxplus_rail_buffer_propagation` (`domains/urban-science/maxplus_rail_buffer_propagation/include/urban/maxplus_rail_buffer_propagation.hpp`) — Synchronized rail timetable realization mapping critical cycle lengths to minimum headways, buffer absorption, and persistent knock-on delays.
3. `klimax::boltzmann_kinetic_h_theorem` (`foundations/klimax/boltzmann_kinetic_h_theorem/include/klimax/boltzmann_kinetic_h_theorem.hpp`) — Discrete 4-level mass- and energy-conserving Boltzmann collision system certifying exact detailed balance at geometric Gibbs equilibrium $f^{\mathrm{eq}}_k \propto r^k$, analytical $dH/dt \le 0$, exact KL-Lyapunov identity $H(f) - H(f^{\mathrm{eq}}) = D_{\mathrm{KL}}(f \| f^{\mathrm{eq}})$, and RK4 monotone $H$-decrease.
4. `economics::kinetic_wealth_boltzmann_h` (`domains/economics/kinetic_wealth_boltzmann_h/include/economics/kinetic_wealth_boltzmann_h.hpp`) — Kinetic wealth-exchange realization measuring thermodynamic entropy production gain, inverse Gibbs wealth temperature $\beta = -\ln r$, and convergence to the stationary geometric wealth distribution.

## Verification

- **Lean 4.36.0 (`#71`):** `formal/lean/Noetarium/MaxPlusBoltzmann/MaxPlusSyncAndBoltzmannHLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `133–134` in `applications/meta-foundations-lab`.
