# ploke: Topological Algebra, Operator-Algebraic Dynamics, and Dynamical Triangulation

*Status: draft (2026-11-29; ADR 0191, extended by ADR 0192).* `ploke` (*πλοκή* — weaving, braiding, intertwining) is Noetarium's pure header-only C++20 foundation uniting six complementary pillars of classical, quantum, statistical-critical, and multilayer relational dynamics: **operator algebras** (`opalg`), **topological algebra** (`topalg`), **topologization of dynamical systems** (`topologize`), **dynamical triangulation** (`triangulate`), **statistical criticality & reconfiguration diagnostics** (`criticality`), and **multilayer urban criticality, relational diversity/inclusion & geodesic GIS topology** (`multilayer`).

## 1. Architecture & Core Principles

1. **Pure Header-Only & Zero Upstream Refactor.** Every header under `foundations/ploke/` is pure C++20 with zero file, network, or stdout I/O. Existing foundations (`calx`, `morphe`, `physis`, `tyche`, `kinesis`, `phainein`) are consumed read-only.
2. **Direct Reuse of Canonical Primitives.** Operator-algebraic routines act directly on `physis::quantum::Operator`, open-system semigroups invoke `physis::quantum::lindblad`, linear-algebraic decompositions use `calx::linalg`, topological complexes reuse `morphe::topology`, and structural reductions emit explicit `phainein::rep::LossManifest` records naming what invariants are preserved and what distinctions are discarded.
3. **Classical–Quantum Continuity.** Classical Markov processes, Abelian centers $Z(M)$, and phase-space attractors sit explicitly inside non-commutative $W^*$-algebras, braided topological algebras, persistent filtrations, and evolving simplicial complexes as exact boundary regimes ($\gamma = 0$, $\dim Z(M) = \dim M''$, zero KMS breaking), with quantitative order parameters measuring the departure into non-commutativity, entanglement, and topological complexity.
4. **Modular Auto-Registration.** `foundations/ploke/CMakeLists.txt` conditionally registers each `ploke::<module>` target when `<module>/include` is present, enabling independent verification and seamless composition across all four modules.

## 2. Modules

| Module | Scope & Mathematical Core |
|---|---|
| `opalg` | Finite-dimensional $C^*$- and $W^*$-algebras on `physis::quantum::Operator` ($1 \le n \le 24$): direct complex Hermitian Jacobi eigensolver, $C^*$-norm & $C^*$-identity, functional calculus & spectral projections ($K_0$-rank), exact GNS left-ideal quotient $\mathcal{H}_\omega = M_n(\mathbb{C}) / \mathcal{N}_\omega$, von Neumann commutant $M'$, bicommutant $M''$, and center $Z(M) = M'' \cap M'$, Tomita–Takesaki modular flow & $(\beta, H)$-KMS diagnostics, open-system Lindblad $W^*$-diagnostics, and classical-to-quantum Koopman–Perron–Frobenius CPTP channel lifts (`lift_markov_to_wstar`) |
| `topalg` | Topological algebra & braided structures: Artin braid representations, Temperley–Lieb / Hecke / Yang–Baxter $R$-matrix relations, Kauffman bracket and Jones-type polynomial invariants, cellular/cohomological algebraic invariants, and intertwiners linking braided topology to operator algebras |
| `topologize` | Topologizing classical and quantum dynamical systems: delay-coordinate and metric reconstructions, Vietoris–Rips / filtered simplicial complexes, persistent homology and stability metrics, and topological order parameters on trajectories, attractors, and quantum state manifolds |
| `triangulate` | Dynamical triangulation & discrete geometry: 2D/3D simplicial complexes, ergodic Pachner moves, discrete Regge / deficit-angle curvature, causal/Euclidean triangulation actions, and topological evolution coupling discrete spacetime geometry to matter and operator observables |
| `criticality` | Statistical criticality & reconfiguration diagnostics (ADR 0192): Clauset–Shalizi–Newman (2009) continuous tail-scaling MLE + semiparametric KS bootstrap + exponential / left-truncated lognormal / truncated power-law competitors + exact Vuong (1989) normalized likelihood-ratio tests & nested Wilks deviance test with calibrated 4-tier verdict; Wilting–Priesemann (2018) multistep-regression (MR) branching ratio + Kendall/Marriott–Pope finite-sample bias & Huang's Near-Unit-Root Triple Bind safety-overstatement diagnostic; coupled asymmetric counter-perturbation network SDE model |
| `multilayer` | Multilayer urban criticality, relational diversity/inclusion & geodesic GIS topology (ADR 0192): Radicchi–Arenas supra-Laplacian spectral transition & diffusion susceptibility; Buldyrev–Baxter fixed-point GMCC multilayer percolation & barrier-removal bridge ranking; Hill numbers, Rao's quadratic entropy, Lieberson–Massey exposure/isolation, and weighted Augmented Forman–Ricci exclusion curvature; Cliff–Ord Moran's I, LISA, Ord–Getis Gi* geodesic GIS hotspots, and spatial-relational divergence |

See [docs/theory.md](docs/theory.md) for the mathematical specification of all four modules.

## 3. Checks

`node development/tools/run-cpp.mjs foundations/ploke foundations/ploke` configures, builds, and runs all registered `check_ploke_<module>` CTest verification suites.

## 4. Dependencies

`calx`, `morphe`, `physis`, `tyche`, `kinesis`, `phainein`.
