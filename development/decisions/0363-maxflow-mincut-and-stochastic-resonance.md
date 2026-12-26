# ADR 0363: Wave BP — Edmonds–Karp Max-Flow/Min-Cut Duality & Benzi–McNamara–Wiesenfeld Stochastic Resonance

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 137–138`, Modules `273–276`)

## Context

Emergency urban evacuation corridors obey Ford–Fulkerson strong duality between maximum throughput and minimum cut capacity, exhibiting sharp shadow-price transitions when capacity expansions shift the binding bottleneck cut. Simultaneously, weak periodic signals in bistable economic regimes exhibit Benzi–McNamara–Wiesenfeld stochastic resonance, where signal-to-noise ratio vanishes in both zero-noise and high-noise limits and peaks strictly at the exact intermediate noise intensity $D^* = \Delta V / 2$.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains:

1. `ploke::graph_cut_maxflow_mincut` (`foundations/ploke/graph_cut_maxflow_mincut/include/ploke/graph_cut_maxflow_mincut.hpp`) — Genuine Edmonds–Karp shortest-augmenting-path solver on a 6-node directed evacuation corridor certifying exact Max-Flow = Min-Cut strong duality, Kirchhoff flow conservation, complementary slackness across the residual cut $(S, T)$, and bottleneck shadow-price saturation at $c_b^* = s_1 - 2$.
2. `urban::urban_evacuation_maxflow_mincut` (`domains/urban-science/urban_evacuation_maxflow_mincut/include/urban/urban_evacuation_maxflow_mincut.hpp`) — Urban emergency evacuation realization mapping arterial and bridge capacities to maximum evacuation throughput and binding cut alerts.
3. `klimax::stochastic_resonance_kramers` (`foundations/klimax/stochastic_resonance_kramers/include/klimax/stochastic_resonance_kramers.hpp`) — Exact bistable Kramers escape rate and adiabatic two-state SNR engine certifying unique optimal noise $D^* = \Delta V / 2$, zero log-SNR stationarity residual, strict log-concavity $-2/(D^*)^2$, universal amplification ratios $e^6/16$ and $16 e^{-3/2}$, and Lorentzian spectral gain.
4. `economics::stochastic_resonance_policy_signal` (`domains/economics/stochastic_resonance_policy_signal/include/economics/stochastic_resonance_policy_signal.hpp`) — Macroeconomic regime-switching realization quantifying optimal ambient noise and SNR efficiency for weak policy signals.

## Verification

- **Lean 4.36.0 (`#73`):** `formal/lean/Noetarium/MaxFlowResonance/MaxFlowMinCutAndStochasticResonanceLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `137–138` in `applications/meta-foundations-lab`.
