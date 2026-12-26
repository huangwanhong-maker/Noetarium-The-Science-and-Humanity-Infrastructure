# ADR 0318: Wave W — Economics & Urban Science Realizations of CRN Catalysis, Hodge-OGDA Markets, Petz Urban Recovery & Yamabe Accessibility

- **Status:** Accepted & Verified (`-std=c++20 -O2 -Wall -Wextra -Werror`, 465 SymPy Parity Checks, 48-Room Workbench)
- **Date:** 2026-12-26
- **Context:** Composes the four Wave V meta-foundations (ADR 0317) into two Economics and two Urban Science domain libraries, bringing the overnight extension to **96 pure header-only C++20 modules**, **840 pure-`Init` Lean 4.36.0 theorems (24 libraries)**, **465 SymPy exact parity checks**, and **48 zero-CDN live workbench rooms**.

## Decision

Add four strictly pure domain realizations wired into CMake/CTest, `meta_engine`, Python bindings, SymPy parity suite, and Rooms 45–48 of the Meta-Foundations Workbench:

1. **`economics::crn_production_cycles`** (`domains/economics/crn_production_cycles/`): Stoichiometric production clearing cycles ($\delta=0$ unique complex-balanced stability), Schlögl autocatalytic capital accumulation ($\delta=1$ bistability), and catalytic Lorenz majorization redistribution.
2. **`economics::hodge_optimistic_markets`** (`domains/economics/hodge_optimistic_markets/`): Candogan Potential–Harmonic decomposition of oligopoly vs. zero-sum market-making games, Symplectic vs. Optimistic GDA last-iterate market convergence, and Bochner–Weitzenböck simplicial clearing risk gaps.
3. **`urban::metabolic_crn_catalysis`** (`domains/urban-science/metabolic_crn_catalysis/`): Circular water–energy–waste CRN global stability, autocatalytic commercial district emergence, and exact/noisy Petz transpose recovery across urban census coarse-graining scales.
4. **`urban::yamabe_accessibility_routing`** (`domains/urban-science/yamabe_accessibility_routing/`): Conformal discrete Yamabe equalization of core-periphery urban accessibility (`+56%` Fiedler connectivity boost), street Bochner vanishing, and Braess-curl Hodge routing with Optimistic adaptive traffic stabilization.

## Verification
- All 4 domain unit tests pass with `-Werror`.
- Unified 96-module `meta_engine` compiles cleanly under `-Werror`.
- `api/tests/check_foundational_econ_urban.py` passes **465/465** SymPy parity checks.
- `applications/meta-foundations-lab/tests/test_workbench.py` passes **48/48** live zero-CDN endpoints + SHA-256 seal.

