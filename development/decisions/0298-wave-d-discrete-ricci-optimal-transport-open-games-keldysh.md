# ADR 0298: Wave-D Meta-Foundations for Discrete Ricci Curvature, Optimal Transport Mean-Field Games, Compositional Open Games, and Keldysh Contour Field Theory

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `foundations/ploke/discrete_ricci`, `foundations/klimax/optimal_transport`, `foundations/hermeneia/open_games`, `foundations/phainein/keldysh_gft`

## Context

Recent 2024--2026 advances across applied category theory, geometric network analysis, optimal transport, and non-equilibrium statistical physics converge directly with Noetarium's original algebraic-physics research trajectory on soft-matter value defects, bitemporal event-complexes, Uhlmann-Hodge spiking fields, and coupled plural attracting basins. Implementing these four reusable meta-foundations at the root foundation layer provides domain-neutral algebraic primitives for economics, urban science, markets, policy, and institutional governance.

## Decision

Add four strictly pure, zero-I/O header-only C++20 foundation modules wired into root CMake:
1. **`ploke::discrete_ricci`**: Exact Forman-Ricci curvature on weighted graphs and 2-complexes, exact bipartite $W_1$ Earth Mover's solver with Kantorovich dual certification for Ollivier-Ricci curvature, discrete Ollivier-Ricci flow community surgery, and periodic 2D polar/nematic topological defect winding diagnostics obeying discrete Poincare-Hopf charge conservation ($\sum q = 0$).
2. **`klimax::optimal_transport`**: Log-domain stabilized Sinkhorn-Knopp entropic optimal transport with Kantorovich dual potentials and debiased Sinkhorn divergence, Maas (2011) discrete Wasserstein-2 free-energy gradient flow with exact mass conservation and Lyapunov monotonicity, and a contraction-damped finite-state Potential Mean-Field Game solver coupling backward Hamilton-Jacobi-Bellman best responses with forward Fokker-Planck-Kolmogorov pushforwards.
3. **`hermeneia::open_games`**: Finite-strategy compositional Open Games (`play`, `coplay`, `utility`) closed under sequential (`;`) and parallel monoidal (`(x)`) composition, metric $\epsilon$-approximate Nash equilibrium verification with $2\delta$ Lipschitz stability, Open Petri Nets with horizontal interface gluing and exact $P$-semiflow invariance ($c^\top M_t = c^\top M_0$), and Bitemporal Event-Complexes supporting valid-time/transaction-time slicing, retroactive revision deltas, and causal monotonicity audits.
4. **`phainein::keldysh_gft`**: Two-bath Keldysh contour retarded, advanced, and Keldysh Green's functions ($G^R, G^A, G^K$) with exact equilibrium Fluctuation-Dissipation Theorem cancellation and Landauer-Keldysh non-equilibrium entropy production, exact closed-form $2\times 2$ Uhlmann-Jozsa quantum fidelity and Bures metric, and coupled plural attracting-basin escape dynamics.

## Verification

- All four foundation modules compile cleanly with `-std=c++20 -O2 -Wall -Wextra -Werror` and pass their standalone CTests (`check_ploke_discrete_ricci`, `check_klimax_optimal_transport`, `check_hermeneia_open_games`, `check_phainein_keldysh_gft`) alongside full `hermeneia` (7/7) and `phainein` (8/8) regression suites.
- Core conservation, duality, curvature, metric-game, and fidelity laws are machine-checked in 70 pure-`Init` Lean 4.36.0 theorems across `Noetarium.RicciOptimalTransport` (`R01`--`R35`) and `Noetarium.SpatialMFGBitemporal` (`S01`--`S35`) with zero Mathlib dependencies, zero `sorry`, and zero warnings.
