# ADR 0368: Wave BU — Steady-State Kalman Riccati Filtering & Akerlof Lemons Adverse-Selection Collapse

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — 320-Module / 160-Room / 2,900-Theorem Expansion (`Ops 147–148`, Modules `293–296`)

## Context

Optimal real-time filtering of noisy macroeconomic indicators is governed by the Discrete Algebraic Riccati Equation (DARE), whose unique positive root minimizes posterior MSE below both prior and measurement variance while guaranteeing closed-loop stability $|a(1-K^*)| < 1$ even for unit-root random walks ($a = 1$, where $Q=R=1$ yields the golden ratio $P^* = \phi$). Conversely, asymmetric quality information in Akerlof's market for lemons produces an exact unraveling phase transition at $\alpha_c = 2/(1 + q_0)$, collapsing markets completely when $q_0 = 0$ and $\alpha < 2$.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules:

1. `phainein::kalman_riccati_steady` — Exact closed-form DARE solver, 50-step Riccati recursion convergence, Joseph-form posterior variance, and steady-state Kalman gain $K^*$.
2. `economics::kalman_macro_nowcasting_riccati` — Macroeconomic GDP nowcasting realization quantifying optimal survey weight and noise-filtering efficiency.
3. `hermeneia::akerlof_lemons_unraveling` — Exact adverse-selection fixed point $p^* = \min(1, \alpha q_0/(2-\alpha))$, iterative unraveling dynamics, and strict welfare-vs-volume adverse-selection gap certification.
4. `economics::adverse_selection_lemons_collapse` — Used-asset market collapse realization measuring retained volume, welfare efficiency, and deadweight loss.

## Verification

- **Lean 4.36.0 (`#79`):** `formal/lean/Noetarium/KalmanLemons/KalmanRiccatiAndAkerlofLemonsLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O, exact SymPy parity & Rooms `147–148`.
