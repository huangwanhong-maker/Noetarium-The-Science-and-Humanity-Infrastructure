# ADR 0252: Phase-0 Formal and Computational Verification Spine for Structurally Self-Evolving Spiking Systems and Context-Fibered Observable Systems

- **Status:** Accepted (`2026-12-16`)
- **Author:** Wanhong HUANG (`huangwanhong@serendip.ngo`)
- **Context Inquiry:** `knowlege-dissimulation-space/01-inquiries/2026-12-self-evolving-spiking-systems/` (`00`--`17`, `pilots/PILOT_REPORT.md`)

## Decision

Establish the shared Phase-0 formal verification and C++20/Python experimental spine directly inside *The Science* (`formal/lean/Noetarium/`), supporting both **Track S** (Time-Variant Heterogeneous-Dynamics Spiking Neural Networks, `TVHD-SNN`) and **Track C** (Context-Fibered Self-Evolving Observable Systems, `CF-SEOS`) without duplicating existing foundations (`domains/neuroscience/snn`, `domains/neuromorphic-computing`, `foundations/{archeion,tekmerion,kybernesis,ploke,calx,peira}`).

## New Machine-Checked Lean `4.36.0` Modules Added (`53` Kernel-Audited Theorems, `0` `sorry`, `0` Custom Axioms)

Registered in `formal/lean/Noetarium.lean` under strict `-D autoImplicit=false -D relaxedAutoImplicit=false`:

1. **`Noetarium.SNN.TVHDCore`** (`11` theorems): Live schema-migration pending-queue conservation, scheduler-clock preservation, 1D$\leftrightarrow$2D state embedding/projection retraction, migration composition, strict clock monotonicity, flow-vs.-mutation non-commutativity witness, discrete non-Zeno refractory spike ceilings, rate-free 2-competitive multi-state holding bound, and certificate-cached wake-up dominance.
2. **`Noetarium.SNN.StructuralIndex`** (`11` theorems): Fixed-product simulation equivalence (Proposition 1), realization-invariant behavioral Myhill–Nerode post-reset structural index $K_\rho$ (Proposition 2), nested reset coarsening ladder ($K_{\rho_2} \le K_{\rho_1}$), ontogenetic quotient factorization, and exact description-length floor witnesses.
3. **`Noetarium.CFSEOS.RevisionCarry`** (`8` theorems): Five-Tuple Dynamical Provenance Warrant anti-hindsight monotonicity & future-ingestion isolation, shared `RevisionCarry` soundness/criterion/transitivity (reused across `S05`, `S37`, `S44`, `S53`), empty-fiber vacuity guard, joint-panel coverage failure witness, and Löb-respecting fixed-kernel object certification.
4. **`Noetarium.CFSEOS.DossierFaults`** (`7` theorems): Non-Abelian $(2t+1)$-edge-connected dossier fault detection, cut-induced ambiguous witness-pair construction, strict majority recovery over $2t+1$ edge-disjoint chains for arbitrary groups $G$, bridge silence, and flat-loop path anachronism witness.
5. **`Noetarium.CFSEOS.HigherGauge`** (`8` theorems): Finite crossed-module axioms (`equivariance` + `Peiffer`), explicit $G = H_{\mathrm{2g}} = \mathbb{Z}/4, t(h) = 2h$ separation proving nontrivial Postnikov 3-cocycle obstruction under $\alpha_g(h) = (-1)^g h$ versus vanishing under trivial action, finite BV Classical Master Equation preservation under cocycle deformation, and non-metric revision birth-order irreflexivity/transitivity.
6. **`Noetarium.CFSEOS.BoundaryInverse`** (`8` theorems): Connecting-class $\delta(s)$ vs. nonzero group $H^1$ separation on pinned paths, defective filled triangle ($H^1 = 0$, zero global sections), witness-pair `NonIdentifiabilityCertificate` decoder refutation, silent flat-face open-cylinder torsor (`β₂ = 0`, opposite target values), and external-store lazy context-retrieval query lower bound.

## Pre-Wave-1 Decisive Pilots Verified

- **Track S Non-Additive Hidden-State Pilot (`pilots/track_s_nonadditive/`):** Pre-registered `credit-editor+archive` beat `linear-glm` (`6/6`), `replace-glm` (`6/6`), `param-only-adlif` (`6/6`), and `bank-8` (`5/6`); fresh-seed `gated-arw-4` (`4` hot neurons) beat `static-hetero-6` (`6` hot neurons) `4/6` wins, `2/6` ties, `0/6` losses while exposing the `C = 2` minimum active-buffer cliff; empirical nested resets confirmed $K_\rho(\varepsilon)$ collapse `18 -> 6 -> 6`; `ADR 0216` 2-competitive holding achieved worst-case ratio `1.927 < 2.0` with `+60.4%` bursty certificate-caching savings (`-3.1%` early-demotion memoryless boundary).
- **Track C 4-Layer 400-Dossier Ablation (`pilots/track_c_dossier/`):** Cumulative accuracy rose monotonically `L1: 20.25% -> L2: 45.25% -> L3: 76.50% -> L4: 99.50%` while false certainty fell `70.25% -> 54.75% -> 23.50% -> 0.50%` (`0.0194 ms/dossier`).
