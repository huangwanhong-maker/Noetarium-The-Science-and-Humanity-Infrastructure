# ADR 0365: Wave BR — Cellular-Automata Traffic Conservation & Jarzynski–Crooks Thermodynamic Length

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 141–142`, Modules `281–284`)

## Context

Discrete microscopic road traffic modeled by the deterministic Nagel–Schreckenberg / Wolfram Rule-184 cellular automaton conserves vehicle count and exclusion strictly while generating an exact macroscopic triangular fundamental diagram $J(\rho) = \min(v_{\max}\rho, 1 - \rho)$ with sharp free-flow to jammed transition at $\rho_c = 1/(v_{\max} + 1)$. Simultaneously, finite-time economic or physical transitions obey Jarzynski's equality, Crooks' fluctuation theorem, and the Sivak–Crooks thermodynamic length bound $W_{\mathrm{diss}} \ge \mathcal{L}^2/\tau$, showing strict cost savings of geodesic control over naive linear policy ramps.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains:

1. `ploke::cellular_automata_conservation` (`foundations/ploke/cellular_automata_conservation/include/ploke/cellular_automata_conservation.hpp`) — Exact periodic-ring discrete cellular automaton simulator certifying microscopic vehicle conservation, zero-collision exclusion, exact convergence to $J(\rho) = \min(v_{\max}\rho, 1-\rho)$, backward jam shockwave speed $-1$, and Rule-184 particle-hole symmetry.
2. `urban::nagel_schreckenberg_fundamental_diagram` (`domains/urban-science/nagel_schreckenberg_fundamental_diagram/include/urban/nagel_schreckenberg_fundamental_diagram.hpp`) — Urban arterial corridor realization exposing capacity utilization, congestion speed degradation, and phase classification.
3. `klimax::jarzynski_crooks_work_bounds` (`foundations/klimax/jarzynski_crooks_work_bounds/include/klimax/jarzynski_crooks_work_bounds.hpp`) — Exact Gaussian work Jarzynski–Crooks engine paired with analytical overdamped stiffness friction metric $g(\lambda) = \lambda^{-3}$, certifying exact thermodynamic length $\mathcal{L} = 2(\lambda_0^{-1/2} - \lambda_1^{-1/2})$, optimal geodesic work vs linear-ramp work ($45/32$ ratio / $13/45$ savings at $\lambda: 1 \to 4$), and transient Second-Law violation probabilities.
4. `economics::irreversible_transition_cost_bounds` (`domains/economics/irreversible_transition_cost_bounds/include/economics/irreversible_transition_cost_bounds.hpp`) — Policy-transition adjustment-cost realization quantifying optimal pacing savings against linear tax/regulation ramps.

## Verification

- **Lean 4.36.0 (`#75`):** `formal/lean/Noetarium/CellularJarzynski/TrafficAutomataAndThermodynamicLengthLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `141–142` in `applications/meta-foundations-lab`.
