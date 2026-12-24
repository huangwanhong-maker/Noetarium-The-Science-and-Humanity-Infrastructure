# ADR 0262: Field-Theoretic Multi-Scale Factor Decomposition and Controllable Perturbative Probing Spine (`klimax::probing` and `Noetarium.Probing`)

- **Status:** Accepted
- **Date:** 2026-12-23
- **Author:** Wanhong HUANG (`huangwanhong@serendip.ngo`)
- **Related ADRs:** ADR 0188 (`foundations/phainein`), ADR 0191 (`foundations/ploke`), ADR 0193 (`foundations/klimax`), ADR 0222 (`DeformationModuli`), ADR 0234 (`ConstraintStress`), ADR 0261 (`Noetarium.MusicCloth`)

## 1. Context

Across socio-ecological, institutional, and physical multi-scale systems, passive single-scale factor analysis confounds direct bare couplings with effective couplings mediated through eliminated latent fast modes, while passive time-series early-warning indicators suffer from the Triple Bind near criticality (simultaneous degradation of detection reliability, safe intervention margin, and near-unit-root downward persistence bias). Existing modules across *The Science* provide forward perturbative Dyson expansions (`paper-perturbative-resilient-epistemology-gis-2complex`), passive fast-slow GSPT (`paper-fast-slow-flow-topology-methods`), Laplacian renormalization (`klimax::rg`), and deformation cohomology (`ploke::lean_field`), yet lack a unified inverse controllable-and-simulated perturbative probing engine coupling field-theoretic multi-scale factor decimation, Probe-Conditioned Fisher Information, non-normal Kreiss amplification, the Active-Probe Collapse Limit, Two-Tier Twin-Discrepancy Certificates, and active-probe non-identifiability diagnostics.

Following Standing Operational Rule #6 of the Knowledge Dissimulation Space governance standard, this reusable mathematical and verification spine is implemented natively inside `foundations/klimax/probing/` and `formal/lean/Noetarium/Probing/`.

## 2. Decision

1. **Pure Header-Only C++20 Foundation Module (`foundations/klimax/probing/`):**
   Add `klimax::probing` (`include/klimax/probing.hpp`, registered via `klimax_module(probing LIBRARIES calx::linalg)` in `foundations/klimax/CMakeLists.txt`, zero file/network/stdout I/O, zero upstream refactors) implementing six deterministic subsystems verified by `tests/check_probing.cpp` (40/40 passing checks under `-std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror`):
   - Multi-field frequency-domain Schur-complement decimation, high-frequency bare-versus-mediated separation, and time-domain Mori-Zwanzig memory kernel evaluation;
   - Recursive 1st--3rd-order Dyson response expansion, Pad\'e `[1/1]`/`[2/1]` continuation, Probe-Conditioned Fisher Information analysis, and Five-Axiom Ethical Perturbation Cone gating (`EP1`--`EP5`);
   - Fast-slow spectral separation, non-normal Henrici/Kreiss transient amplification analysis, exact Active-Probe Collapse Limit scaling, and moving-basin rate-induced tipping (`R`-tipping) ramp probing;
   - Two-Tier Live-plus-Simulated Probing Twin-Discrepancy Certificate auditing (`CertifiedInCone`, `CertifiedSimulatedExtrapolation`, `StopActRegardingRestraint`);
   - Cellular two-complex discrete Hodge decomposition (`d0`, `d1`, exact/coexact/harmonic orthogonality) and gauge holonomy invariance;
   - Port-equivalent hidden-sector non-identifiability verification (`O1`--`O5`).

2. **Pure Zero-Dependency Lean 4.36.0 Formal Spine (`formal/lean/Noetarium/Probing/`):**
   Maintain five pure zero-dependency Lean 4.36.0 modules imported by `formal/lean/Noetarium.lean` (49 kernel-verified theorems, zero `sorryAx`, zero `Lean.ofReduceBool`, standard core axioms only):
   - `Noetarium.Probing.SchurDecimation` (12 theorems): exact block Schur elimination and lifting, bare-zero mediated-nonzero confounding, frequency-domain strict decay and inverse-square envelope, AM-GM peak-lag characterization, persistent Mori-Zwanzig memory versus adiabatic Markov limit, and sequential operator non-commutativity.
   - `Noetarium.Probing.FisherIdentifiability` (10 theorems): positive semidefiniteness, Loewner monotonicity, additivity, exact kernel characterization, passive gradient-versus-curl rank deficiency, active phase-sensitive and two-tone cubic full-rank restoration, and ON-versus-OFF Fading-Test ranking reversal.
   - `Noetarium.Probing.ActiveCollapseLimit` (9 theorems): exact algebraic Active-Probe Collapse identity `(eps_max * chi)^2 = 4 * eta^2 * lam_min / (27 * lam_eff)`, strict monotonicity, universal existence of a pre-fold blindness threshold `lam_star > 0` for every positive noise and SNR floor, scaling ratios, second-order Dyson curvature uniqueness, and Two-Tier Twin-Discrepancy triangle and dignity-floor preservation certificates.
   - `Noetarium.Probing.NonIdentifiabilityObstructions` (9 theorems): exact closed-loop gauge invariance (`O1`), all-frequency port-level hidden-sector substitution equivalence with Pythagorean witness (`O2`), smooth-cone topological sector blindness (`O3`), five-axiom Ethical Cone identifiability gap (`O4`), and controller support collapse versus active audit restoration (`O5`).
   - `Noetarium.Probing.FastSlowCriticality` (9 theorems): fast-slow spectral gap and adiabatic slaving monotonicity, exact Henrici departure and unbounded non-normal Kreiss surge under strictly negative eigenvalues, homogeneous polynomial cubic normal-form identity and exact rational `R`-tipping non-existence of tracking equilibria for `27 * r^2 > 4 * w^2`, and three-way criticality regime separation.

3. **Dual-Engine Computational Verification (`01-inquiries/2026-12-field-theoretic-multiscale-perturbation-probing/`):**
   Execute deterministic C++20 verification suites `FP1` through `FP8` (`src/paper1_probing_engine.cpp`, 2x bit-identical SHA-256 JSON ledger) cross-checked by an independent Python/NumPy/SciPy/SymPy parity verifier (`scripts/verify_paper1_parity.py`).

## 3. Verification and Consequences

- All 40 `klimax::probing` unit checks and all 49 Lean 4.36.0 theorems compile cleanly with zero warnings, zero `sorryAx`, and zero `ofReduceBool`.
- The standalone foundational LIMF LuaLaTeX monograph (`knowlege-dissimulation-space/02-proposals-and-reports/paper-field-theoretic-multiscale-perturbation-probing/manuscript.pdf`) is sealed at `42` dense A4 pages (`23,431` words, `828,340` bytes, `10` vector figures, `18` tables, `71/71` BibTeX parity, literal `0/0/0/0/0/0` build log, `0` audit failures, 150-DPI Gate 7 visual QA 100% PASS, 3-pass byte-identical PDF SHA-256 `3d009ba615b13fa03baaad3b90b2c492f8e1ca42ddb18da4b0df36fff1916b93`).
- Downstream applied inquiries (beginning with the companion multi-factor agro-ecological and policy dynamics probing monograph, `ADR 0263`) directly import `klimax::probing` and `Noetarium.Probing.*` without duplicating core field-theoretic or perturbative operators.
