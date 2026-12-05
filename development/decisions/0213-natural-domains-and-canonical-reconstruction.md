# 0213. Natural Dynamics Bridges (Hydrology, Air Quality, Ecology Soils/Communities), Canonical Phase-Space Reconstruction in kinesis, and Dialectical Wiring with Substructure Influence

- **Status:** Accepted and implemented
- **Date:** 2026-12-04
- **Amends:** [ADR 0198](0198-phase-space-reconstruction.md), [ADR 0212](0212-substructures-and-influence.md)
- **Decided by:** the user on 2026-12-04, following the parallel 117,000-word survey *Models of the Dynamics of Nature* (`research/literature/reports/Models of the dynamics of nature.md`) and critical audit (`knowlege-dissimulation-space/01-inquiries/2026-12-spacetime-causal-event-flows-urban-networks/01-critical-audit-and-targeted-literature-survey.md`), adopting the dialectical sequence `2 -> 1 while dialectically 3`.

## 1. Context

The survey *Models of the Dynamics of Nature* identified three structural decisions for the infrastructure:

1. Whether to found proposed bridges for `hydrology` and `air-quality`, and where `soils` should live;
2. Which foundation should own canonical phase-space reconstruction (PSR), since `klimax::psr` and `ploke::topalg` both wrote delay embeddings;
3. Whether `kinesis::substructure` keeps its name and serves as the empirical coupling discovery layer for climate, ecology, and urban works.

In addition, critical review of the survey highlighted six design requirements: (i) structural model uncertainty must be exposed as **credal ranges** (ADR 0149 pattern); (ii) every dynamical model must ship with an explicit **naive baseline** (§1.4); (iii) continuous-flux physical interfaces must couple dialectically with discrete **spacetime causal event flows**; (iv) urban physical boxes (street canyons, runoff) must connect to human mobility and value/harm circulation under Neutrality Declaration Sections 3.5 and 3.6; (v) `kinesis::substructure`'s power-conditioned three-valued verdicts (`influence` / `not detected` / `undecidable`) must complement continuous EDM/CCM and Hawkes reconstruction; and (vi) zero-CN/JP, zero-PII, and zero-ranking invariants (`TRJ-0088`) govern all empirical benchmarks.

## 2. Decisions

1. **Canonical PSR Ownership in `kinesis::reconstruction`:**
   - Delay embedding (flat and row-oriented), exact $O(n)$-memory `KdTree` with Theiler exclusion, AMI / Cao-FNN / held-out simplex `(E, tau)` selection, RQA, Rosenstein Lyapunov, Grassberger-Procaccia dimension, seasonal/slot/IAAFT surrogates, surrogate-tested & BH-FDR CCM, Ye (2015) lag-resolved CCM, conditional common-driver CCM, observed-coordinate S-map Jacobian fields with explicit out-of-support refusal, and Hsieh (2008) replicate-site pooling now reside in `foundations/kinesis/reconstruction/` (`kinesis::reconstruction`), depending strictly on `kinesis::kernel`, `calx::linalg`, `calx::transforms`, and `calx::random`.
   - `foundations/klimax/psr/include/klimax/psr.hpp` delegates directly to `kinesis::reconstruction` as a backward-compatible facade (`klimax` declares `kinesis` in `check-dependencies.mjs`).
   - `foundations/ploke/topalg/include/ploke/topalg/topological_algebra.hpp` delegates both `takens_embed` overloads directly to `kinesis::reconstruction::takens_embed_rows` and `multivariate_takens_embed_rows`.

2. **New Bridge Domains (`hydrology`, `air-quality`) and Ecology Modules (`soils`, `communities`):**
   - **`domains/hydrology`** (`bridge`, height 3; depends on `geography`, `meteorology`; foundations `calx`, `morphe`, `physis`, `tyche`, `kinesis`): catchment water balance, kinematic-wave channel routing, Carpenter's lake phosphorus bifurcation folds, and NSE/KGE skill against declared seasonal/mean naive baselines.
   - **`domains/air-quality`** (`bridge`, height 3; depends on `meteorology`, `urban-science`, `demography`, `industrial-ecology`; foundations `calx`, `physis`, `tyche`): Chapman ozone / photostationary $\mathrm{NO}_x$--$\mathrm{O}_3$ box, urban street-canyon chemistry-ventilation box (Damköhler number $\mathrm{Da} \approx 2$--$4$ coupled directly to street aspect ratio), and a **credal library of concentration-response health-burden models** against a persistence baseline.
   - **`domains/ecology/soils` and `domains/ecology/communities`**: soil carbon kept inside `ecology` (RothC/Yasso linear compartment exact steady states and phase-type transit/age closed forms + nonlinear microbial steady state $mK/(\varepsilon V - m)$) alongside `communities` (Levins $p^* = 1 - e/c$, metapopulation capacity Perron root, generalized Lotka-Volterra, May/Allesina-Tang stability bounds, random-walk baseline).
   - **`domains/climate/two_layer`**: Geoffroy et al. (2013) exact two-layer energy balance model with closed-form $\tau_f = 3.88$ yr, $\tau_s = 241.6$ yr, $\mathrm{ECS} = 3.27$ K, $\mathrm{TCR} = 2.014$ K, efficacy $1.28$ Gregory regression bias check, and naive pattern-scaling/persistence baselines.

3. **`kinesis::substructure` Retained & Dialectically Coupled:**
   - The name `substructure` (ADR 0212) is retained. Climate, ecology, and urban works use `kinesis::substructure` + `kinesis::reconstruction` as their **empirical record-based coupling diagnostic layer**, kept explicitly distinct from mechanistic flux couplings (`kinesis::coupling`) so process models test detectors and empirical chart invariants test models.

## 3. Consequences

- Eliminates all duplicate delay-embedding, FFT, linear-solver, and PRNG implementations across `kinesis`, `klimax`, and `ploke`.
- Preserves strict acyclicity of the domain partial order (`hydrology` and `air-quality` sit cleanly at height 3; `ecology` remains at height 5).
- Unlocks dialectical execution of Research Item 3 (spacetime causal event flows on urban connected networks) directly driven by verified Stage-1 climate, hydrology, ecology, and air-quality process models.
