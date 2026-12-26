# ADR 0371: Wave BX — Semi-Discrete Laguerre Power Diagrams & Brusselator-Kaldor Supercritical Hopf Cycles

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — 320-Module / 160-Room / 2,900-Theorem Expansion (`Ops 153–154`, Modules `305–308`)

## Context

In semi-discrete optimal transport, matching spatial populations to fixed-capacity urban service facilities requires Laguerre power diagrams whose dual Kantorovich weights shift radical-axis boundaries until every capacity constraint holds identically, paying a strictly nonnegative transport excess above the unweighted Voronoi minimum. In macrodynamics, Prigogine-Lefever Brusselator kinetics provide an exact analytic normal form for Kaldor endogenous business cycles, undergoing a supercritical Hopf bifurcation at $b_c = 1 + a^2$ where $\operatorname{tr}(J) = b - 1 - a^2$ crosses zero while $\det(J) = a^2 > 0$.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules:

1. `ploke::voronoi_power_laguerre` — Exact 1D three-hub semi-discrete optimal transport solver on $[0, 12]$ computing Kantorovich dual weights $w_0^* = 8(q_0 - 4)$, $w_2^* = 8(q_2 - 4)$, zero radical-axis error, exact quota matching, and quadratic commute cost excess over the unweighted Voronoi minimum $16$.
2. `urban::laguerre_service_catchment` — Urban capacity-constrained facility catchment realization reporting central-hub rebalancing quotas and total commute costs.
3. `klimax::brusselator_hopf_bifurcation` — Exact Jacobian eigen-analysis ($\operatorname{tr}(J) = b - 1 - a^2$, $\det(J) = a^2$, $\omega_0 = a$) coupled with live RK4 time integration certifying damped convergence for $b < b_c$ and self-sustaining limit-cycle oscillation for $b > b_c$.
4. `economics::kaldor_hopf_business_cycle` — Endogenous macroeconomic business-cycle realization tracking critical accelerator thresholds and cycle amplitudes.

## Verification

- **Lean 4.36.0 (`#82`):** `formal/lean/Noetarium/LaguerreHopf/LaguerrePowerAndBrusselatorHopfLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O, exact SymPy parity & Rooms `153–154`.
