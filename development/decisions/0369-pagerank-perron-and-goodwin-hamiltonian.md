# ADR 0369: Wave BV — Perron–Frobenius PageRank Hub Centrality & Lotka–Volterra / Goodwin Conservative Growth Cycles

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — 320-Module / 160-Room / 2,900-Theorem Expansion (`Ops 149–150`, Modules `297–300`)

## Context

Directed urban transit networks obey Perron–Frobenius Markov teleportation dynamics whose stationary PageRank distribution depends rationally on the damping factor $\alpha$, concentrating flow on multi-feeder hubs at exact spectral gap $1 - \alpha$. In macroeconomic dynamics, Goodwin's (1967) predator–prey employment/wage-share cycle obeys an exact non-quadratic Hamiltonian first integral $H(u,v) = \delta u - \gamma\ln u + \beta v - \alpha\ln v$ that is conserved strictly along symplectic leapfrog orbits with amplitude-invariant long-run cycle averages.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules:

1. `ploke::pagerank_perron_frobenius` — Closed-form rational 4-station hub PageRank engine certifying exact Perron–Frobenius fixed-point residual, power-iteration convergence, probability conservation, and hub-dominance monotonicity from $\alpha=0$ (`1/4`) to $\alpha=1$ (`4/9`).
2. `urban::pagerank_transit_hub_centrality` — Urban transit hub concentration instrument exposing central-hub share and hub-to-feeder dominance ratio.
3. `klimax::lotka_volterra_hamiltonian` — Separable canonical log-coordinate symplectic Störmer–Verlet integrator certifying exact analytical $dH/dt = 0$, $<10^{-5}$ orbital Hamiltonian drift, and time-average convergence to $(u^*, v^*)$.
4. `economics::goodwin_growth_cycle_invariant` — Class-distribution macroeconomic cycle realization measuring long-run employment/wage-share centers and orbital cycle energy.

## Verification

- **Lean 4.36.0 (`#80`):** `formal/lean/Noetarium/PageRankGoodwin/PageRankAndGoodwinCycleLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O, exact SymPy parity & Rooms `149–150`.
