# klimax: Multi-Scale Renormalization, Relational Manifolds, Symbolic Fock Spaces & Empirical Norm Induction

*Status: draft (2026-11-30; ADR 0193).* `klimax` (*κλῖμαξ* — ladder, scale, gradation) is Noetarium's pure header-only C++20 foundation for multi-scale renormalization group dynamics, smooth-manifold multi-community relational equilibration, graded Fock-space symbolic norm crystallization, coupled dual-layer and non-dualist reflexive norm flows, and empirical norm induction across dynamical-system and generative formalisms.

## 1. Architecture & Core Principles

1. **Pure Header-Only & Minimal DAG Footprint.** Every header under `foundations/klimax/` is strictly pure C++20 with zero file, network, or stdout I/O, zero raw `new`/`delete`, cross-platform deterministic PRNGs (SplitMix64 + xoshiro256**), and full NaN/Inf safety. Upstream dependencies are limited exclusively to `calx` (`calx::linalg` and `calx::verification`), with zero upstream refactors.
2. **Five Orthogonal Mathematical Pillars.** Each module exposes an independent `klimax::<module>` CMake target and `calx/verification` test suite:
   - `rg`: Laplacian Renormalization Group (LRG), Wilsonian dynamical fixed points & empirical multi-scale flows, and Umegaki/DPI $c$-theorem coarse-graining information loss.
   - `manifold`: Intrinsic smooth-manifold geometry (`Euclidean`, `Hypersphere`, `FisherSimplex`), Riemannian Fréchet/Karcher means, Helmholtz–Hodge gradient/rotational decomposition, and co-evolving relational power dynamics.
   - `fock`: Truncated graded symbolic Fock spaces (`FreeNonCommutative` Cuntz–Toeplitz and `SymmetricBosonic` CCR), articulation operators, symbolic quotient distortion ($Q_{\le K}$ and $\Gamma(P_V)$), and relational-to-manifestational crystallization.
   - `normflow`: Dual-layer human–AI initial norm formation (dissolving the Chicken-and-Egg paradox between distributed relational equilibration and center-node articulation), five-scale urban norm migration, and non-dualist universal-machine reflexive meta-structures.
   - `induce`: Inverse Koopman/EDMD slow meta-structure & Fourth-Channel rule-drift induction, MaxEnt/Fisher equivalence-class non-identifiability diagnostics, relational enforcement discrimination, and 5-way cross-formalism epistemic norm adjudication.
3. **Epistemic Discipline & Identifiability Honesty.** Passive observational statistics alone cannot separate living reflexive norms from habitual regularities, exogenous constraints, or coerced compliance. `klimax::induce` makes Fisher sloppiness, ambiguity radii, and perturbation/sanction evidence requirements explicit in every verdict, while `klimax::normflow` simulations remain strictly **Grade C (`Modeled`)** alongside **Grade A** exact mathematical functionals (ADR 0188).

## 2. Modules

[Transition paths in finite records](passages/) distinguish complete passages, returns and censoring under changing transition probabilities. The [Pacific study](passages/pacific.md) compares monthly observations with coarser schedules.

[Event triggering](triggering/) estimates continuous-time branching feedback against changing background activity. It checks decay-time selection under a conditional Poisson null and scores fixed models on later Ridgecrest events.

[Online warnings](warnings/) compare sequential evidence and the timing of alerts with changing noise, simulated slowing and archival pressure measurements.

[Spatial fluctuations](fluctuations/) examines how a perturbation grows or decays on a graph, which modes a noise source excites, and which a set of overlapping exposures can resolve.

[Finite-size criticality](criticality/) supplements the renormalization calculations with a joint energy and order-parameter analysis. Estimate Binder crossings and their drift, propagate simulation uncertainty through the root solve and compare with an exactly counted periodic lattice.

[Partition zeros](zeros/) follow Lee–Yang field and Fisher temperature zeros from the same histograms. Check contour counts, high cumulant estimates and crossing drift against an independent transfer matrix and a one-dimensional ring with no positive-temperature transition.

| Module | Scope & Mathematical Core |
|---|---|
| `rg` | Laplacian Renormalization Group (Villegas et al. 2023) heat-kernel flow, spectral entropy, specific heat, semigroup error, and Galerkin Kadanoff supernodes; Wilsonian damped Newton–Raphson fixed points + Householder/Francis real Schur stability decomposition (`ising1d`, `wilson_fisher`); empirical multi-scale coupling beta-function & Jacobian flow estimator; Umegaki/Petz conditional-expectation KL loss & DPI $c$-curve monotonicity |
| `manifold` | Intrinsic Riemannian geometry on $\mathbb{R}^d$, $S^{d-1}$, and $\mathrm{int}(\Delta^{d-1})$ (exact Fisher–Rao metric via square-root sphere isometry); Fréchet/Karcher mean; Riemannian RK2 (Heun retraction + Levi-Civita parallel transport) multi-community relational equilibration; orthogonal tangent Helmholtz–Hodge gradient/rotational energy split; homophily-replicator tie plasticity & Katz–Bonacich spectral power centrality |
| `fock` | Graded symbolic Fock spaces $\mathcal{F}(H_1) = \bigoplus_{n=0}^{N_{\max}} H_1^{\otimes n}$ (`FreeNonCommutative`) and $\mathcal{F}_+(H_1) = \bigoplus_{n=0}^{N_{\max}} \mathrm{Sym}^n(H_1)$ (`SymmetricBosonic`); exact creation/annihilation adjointness, Cuntz–Toeplitz & CCR identity verification; degree truncation $Q_{\le K}$ and second-quantized vocabulary coarsening $\Gamma(P_V)$; coherent-squeezed crystallization functor & commutator clash comparison |
| `normflow` | Dual-layer AI–human initial norm formation across `PureDistributed`, `CustodialCrystallization`, `ColonizingImposition`, and `PolycentricRotating` modes separating surface compliance, living legitimacy, schism gap, generative colonization, power Gini, and minority preservation (*qiutong cunyi*); 5-scale urban norm migration (`Person-Person` through `City-City`) with exact $[0,1]$ $5\times 5$ migration matrix & frustration index; non-dualist universal-machine reflexive meta-norm simulator on unified tape $Z \in \mathbb{R}^{N\times d}$ |
| `induce` | Ridge-regularized Koopman/EDMD slow-mode & restoring-force induction with multivariate Gauss–Markov Wald-gated Fourth-Channel rule-drift detection; inverse Maximum-Entropy solver with unregularized Fisher Information spectrum, condition number, sloppy direction fraction, and ambiguity radius; relational enforcement vs. coercive compliance discriminator; cross-formalism 5-way epistemic norm-taxonomy adjudicator |
| `probing` | Multi-field Schur-complement decimation & Mori–Zwanzig memory kernels; recursive 1st–3rd-order Dyson expansion, Padé continuation, Probe-Conditioned Fisher Information & Ethical Perturbation Cone gate (`EP1`–`EP5`); non-normal Kreiss/Henrici transient amplification, Active-Probe Collapse Limit & `R`-tipping ramp probing; Two-Tier Twin-Discrepancy certificates; cellular 2-complex discrete Hodge probing & port-equivalent obstruction verification (ADR 0262) |

## 3. Checks

`node development/tools/run-cpp.mjs foundations/klimax foundations/klimax` configures, builds, and runs the `check_klimax_<module>` CTest programs. The [criticality guide](criticality/) includes a separate comparison with dense row transfer matrices.

## 4. API & Dependencies

- **Compiled C++20 Engine:** `api/cpp/engines/multiscale-norms/main.cpp` wrapping `api/cpp/science/multiscale_norms.hpp` (`api/multiscale-norms`), driven from Python by `api/python/science/multiscale_norms.py` (13 JSON operations) and verified by `api/tests/check_multiscale_norms.py`.
- **Dependencies:** `calx` (`calx::linalg`, `calx::verification`).
