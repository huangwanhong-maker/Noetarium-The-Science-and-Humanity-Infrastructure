# ADR 0311: Wave P Meta-Foundations — Rough-Path Signatures, Voiculescu Free Probability / RMT, Lorentzian Matroids, and Exact Cole-Hopf / KPZ Linearization

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `foundations/ploke/rough_path_signatures`, `foundations/phainein/free_probability_rmt`, `foundations/hermeneia/lorentzian_matroids`, `foundations/klimax/cole_hopf_kpz`, `formal/lean/Noetarium/RoughPathFreeProb/`, `formal/lean/Noetarium/LorentzianColeHopf/`

## Context

Following the Waves A–O meta-foundational expansion (64 pure header-only C++20 modules across algebraic topology, gauge theory, stochastic thermodynamics, categorical cybernetics, spectral zeta, Koopman operators, and algorithmic MDL), four major 2020–2026 mathematical-physics and algebraic-combinatorics frameworks provide foundational unification across multi-agent trajectories, high-dimensional random covariance spectra, combinatorial market equilibria, and nonlinear shock propagation:

1. **Lyons Rough-Path Signature Algebra** (`ploke::rough_path_signatures`): Level-2 truncated path signatures $S^{(2)}(X)$ obeying Chen's multiplicative tensor identity, exact shuffle-product algebra, reparametrization invariance, and antisymmetric Lévy signed lead–lag area.
2. **Voiculescu Free Probability & Spiked Random Matrix Theory** (`phainein::free_probability_rmt`): Marchenko–Pastur bulk bounds $\lambda_\pm = \sigma^2(1 \pm \sqrt{q})^2$, exact non-crossing free cumulants and $R$-transform additive convolution, and the Baik–Ben Arous–Péché (BBP) spiked outlier phase transition $\theta > \sqrt{q}$.
3. **Brändén–Huh / Ardila-Mantilla (2026) Lorentzian Polynomials & $M^\natural$-Concave Valuated Matroids** (`hermeneia::lorentzian_matroids`): Exact equivalence between Gross-Substitutes / $M^\natural$-concavity, Lorentzian Hessian signature $(+, -, \dots, -)$ across all homogenized derivative slices, and Edmonds greedy polymatroid optimality versus supermodular complementarity obstruction ($\ge 2$ positive eigenvalues).
4. **Exact Cole–Hopf Burgers / KPZ Linearization** (`klimax::cole_hopf_kpz`): Mapping the nonlinear viscous Burgers and Kardar–Parisi–Zhang (KPZ) equations onto the exact linear heat equation ($\partial_t \phi = \nu \partial_{xx}\phi$), exact 2-exponential Rankine–Hugoniot traveling shocks, exact spectral periodic evolution converging to the tropical inviscid Hopf–Lax limit as $\nu \to 0^+$, and exact 1D KPZ Galilean exponents $(\alpha, z, \beta) = (1/2, 3/2, 1/3)$.

## Decision

Implement all four meta-foundations as strictly pure, zero-I/O, header-only C++20 libraries (`-std=c++20 -O2 -Wall -Wextra -Werror` clean), register them in their respective foundation `CMakeLists.txt` files, and machine-verify their governing universal algebraic laws in two standalone pure-`Init` Lean 4.36.0 proof libraries:

- `formal/lean/Noetarium/RoughPathFreeProb/SignatureAndFreeProbLaws.lean` (`F01`–`F35`, 35 theorems — including Chen associativity, universal shuffle preservation, collinear reparametrization invariance, Catalan non-crossing cumulants, and the exact BBP detachment identity $\theta(\lambda_{\mathrm{BBP}} - \lambda_+) = (\theta - \sqrt{q})^2$).
- `formal/lean/Noetarium/LorentzianColeHopf/MatroidAndKPZLaws.lean` (`L01`–`L35`, 35 theorems — including the explicit 2-positive-eigenvalue complementarity obstruction, unit-demand $M^\natural$-concavity, exact Rankine–Hugoniot shock speed $2c = u_L + u_R$, universal polynomial proofs of BOTH the nonlinear KPZ PDE and the nonlinear viscous Burgers PDE, and exact 1D KPZ Galilean invariance $\alpha + z = 2$).

## Verification

- All four C++20 unit test suites (`check_rough_path_signatures`, `check_free_probability_rmt`, `check_lorentzian_matroids`, `check_cole_hopf_kpz`) compile and pass cleanly under `-std=c++20 -O2 -Wall -Wextra -Werror`.
- Both Lean 4.36.0 libraries (`70` theorems) verify with `0` Mathlib imports, `0` `sorry`, `0` warnings, and `0` errors (bringing total certified proofs to **630 pure-`Init` theorems across 18 libraries**).
