# ADR 0299: Wave-E Algebraic Economics Modules (Spatial Optimal Transport, Compositional Supply-Chain Open Games, Financial Curvature, and Keldysh Market FDT)

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `domains/economics/{optimal_transport_spatial,financial_curvature}`, `domains/economics/{CMakeLists.txt,module.json}`

## Context

Spatial land-rent formation, vertical supply-chain double marginalization, interbank crash fragility, spatial arbitrage vortices, and speculative departure from market fluctuation-dissipation equilibrium share a common algebraic-physics geometry grounded in optimal transport, compositional game lenses, discrete Ricci curvature, and Keldysh non-equilibrium field theory.

## Decision

Wire `hermeneia` into `domains/economics` and implement two pure header-only C++20 economics modules:
1. **`economics::optimal_transport_spatial`**: Composes `klimax::optimal_transport` and `hermeneia::open_games` to solve entropic spatial commuting equilibria with Kantorovich dual residential land rents and workplace wages, evaluate rapid-transit commuting welfare gains, and solve sequentially composed upstream-downstream supply-chain Open Games quantifying exact double marginalization efficiency losses and $2\delta$ regulatory perturbation stability.
2. **`economics::financial_curvature`**: Composes `ploke::discrete_ricci` and `phainein::keldysh_gft` to diagnose systemic interbank exposure networks through Ollivier-Ricci bottlenecks, 2-complex Forman-Ricci clearing-triangle lifts, and discrete Ricci flow separation, detect soft-matter topological value-vortex dipoles obeying discrete Poincare-Hopf conservation, and quantify non-equilibrium speculative market FDT violation alongside Uhlmann-Bures regime distances.

## Verification

- Both domain modules compile strictly under `-std=c++20 -O2 -Wall -Wextra -Werror` and pass `check_economics_optimal_transport_spatial` and `check_economics_financial_curvature` inside CTest.
- Verified end-to-end through `api/cpp/science/foundational_econ_urban.hpp` (Rooms 9 and 10) and independent SymPy symbolic parity checks.
