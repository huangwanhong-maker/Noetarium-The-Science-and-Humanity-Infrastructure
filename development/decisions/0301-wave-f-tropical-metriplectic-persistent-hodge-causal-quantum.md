# ADR 0301: Wave-F Meta-Foundations for Tropical Geometry, GENERIC/Port-Hamiltonian Dynamics, Persistent Hodge Laplacians, and Causal Quantum Games

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `foundations/ploke/{tropical_geometry,persistent_hodge}`, `foundations/klimax/metriplectic_phs`, `foundations/hermeneia/causal_quantum_games`

## Context

Four cross-disciplinary frontiers in contemporary 2024--2026 mathematical physics and applied algebra directly extend Noetarium's meta-foundational layer for economics and urban science: max-plus tropical geometry for multi-item auctions and discrete-event transit synchronization, GENERIC/metriplectic and port-Hamiltonian bracket mechanics for thermodynamically consistent open networks, persistent combinatorial Hodge Laplacians for multiscale topological resilience, and entangled quantum games paired with Pearl interventional causal algebra for strategic and policy identifiability.

## Decision

Implement four strictly pure, zero-I/O header-only C++20 foundation modules wired into root CMake:
1. **`ploke::tropical_geometry`**: Max-plus semiring algebra, Karp's exact $O(n^3)$ maximum cycle mean tropical eigenvalue and critical eigenvector construction, Kleene star linear solver, and Baldwin-Klemperer tropical demand hypersurface / 2D unimodularity / convex Lyapunov Walrasian clearing.
2. **`klimax::metriplectic_phs`**: GENERIC reversible-irreversible bracket degeneracy auditor ($L \nabla S = 0, M \nabla E = 0$), energy-conserving Gonzalez midpoint discrete-gradient thermo-oscillator integrator, and implicit-midpoint open Port-Hamiltonian power-balance and passivity solver.
3. **`ploke::persistent_hodge`**: Exact $\mathbb{F}_2$ Vietoris-Rips boundary-reduction persistent homology ($H_0, H_1$ barcodes, total persistence, persistence entropy) and exact Persistent 1-Hodge Laplacian $\Delta_1^{s, t}$ matching $\dim\ker \Delta_1^{s,t} = \beta_1^{s,t}$ alongside persistent non-harmonic Fiedler eigenvalues.
4. **`hermeneia::causal_quantum_games`**: Exact $SU(2)$ Eisert-Wilkens-Lewenstein (EWL) entangled quantum game engine proving Pareto-optimal Quantum Nash resolution of social dilemmas at $\gamma = \pi/2$, exact discrete Pearl $\operatorname{do}(X=x)$ backdoor adjustment and Simpson's Paradox detector, and Schreiber directed transfer entropy.

## Verification

- All four foundation modules pass `-std=c++20 -O2 -Wall -Wextra -Werror` standalone checks (`check_ploke_tropical_geometry`, `check_klimax_metriplectic_phs`, `check_ploke_persistent_hodge`, `check_hermeneia_causal_quantum_games`).
- 70 new pure-`Init` Lean 4.36.0 theorems in `Noetarium.TropicalMetriplectic` (`T01`--`T35`) and `Noetarium.PersistentCausalQuantum` (`P01`--`P35`) compile with zero Mathlib dependencies, zero `sorry`, and zero warnings (bringing total overnight certified theorems to 280 across 8 proof libraries).
