# phainein: GR Manifestational IR, Representation Theory, Compilation, Markers, Generativity, and Urban Field Theory

*Status: draft (2026-11-29).* `phainein` (*φαίνειν*, to make manifest) is Noetarium's pure header-only C++20 foundation for Generalized Relational Theory (GRT) manifestation: a typed 2-dimensional CW intermediate representation with Bulk–Boundary Duality, a pluggable Representation Theory (*表现论*) layer with explicit `LossManifest` accounting, zero-refactor compilation adapters from existing foundations, dynamical markers, generativity engines, and coupled scalar–gauge urban field theory with plural attractor-metric humanist evaluation.

## 1. Architecture & Core Principles

1. **Pure Header-Only & Zero Upstream Refactor.** Every header under `foundations/phainein/` is pure C++20 with zero file, network, or stdout I/O. Existing foundations (`morphe`, `physis`, `syntaxis`, `archeion`, `tyche`, `apodeixis`, `calx`) are consumed read-only through optional adapters.
2. **Three Pure GRT Primitive Face Kinds (`ir`).** Every relational 2-cell in a `ManifestComplex` is typed as one of `Coupling`, `Stabilization`, or `BoundaryExclusion` (`SilentGap`, `DefeatedRival`, `DeonticFence`, `PartialIdBound`), supporting local evolutionary foam moves (`split_face`, `flip_face_annotation`, `glue`), exact topological invariants via `morphe::topology`, SHA-256 fixity via `archeion::fixity`, and a stable Bulk–Boundary operational readout (`ManifestBoundary`).
3. **Explicit Representation Theory (`rep`).** Rather than locking analysis to a single scalar or metric view, every representation functor satisfies the `Representation` concept and returns a `LossManifest` naming exactly what structure is preserved and what is coarsened or discarded (`GaugeFieldRep`, `EpistemicLatticeRep`, `SpectralHodgeRep`, `ChartProjectionRep`, and `RepresentationRegistry`).
4. **Constitutional Deontic Hygiene & Non-Scalar Epistemics.** `EpistemicLatticeRep` propagates grades monotonically along the meet-semilattice $C < B < A$, exposes double-counted origins via union-find clustering, separates admissible conflict (`Arguable`) from Care-Ethics Deontic Scope Firewall violations (`IntimateIdentity` or coercive sanction on `UnconditionalFloor` $\to$ `Untenable`), and preserves `SilentGap` exclusions.
5. **Optional Adapters, Downstream Analysis & Field Theory (`compile`, `markers`, `generativity`, `field`).** `compile` lowers structured evidence snowflakes, live `syntaxis::foams::Foam` complexes, and non-commutative perturbation loops into `ManifestComplex`, and translates between epistemic, gauge, and coordinate-chart targets for `markers` and `generativity`. `field` couples Ginzburg–Landau value/cultural matter fields to $\mathrm{SO}(2)/\mathbb{Z}_2$ gauge connections on `ManifestComplex` 2-complexes with exact Noether relational-wealth Hodge decomposition and implements non-scalar §§3.4–3.6 plural attractor-metric humanist policy evaluation.

## 2. Modules

| Module | Holds |
|---|---|
| [ir](ir/README.md) | `ManifestComplex`, `Occasion`, `WorldlineEdge`, `RelationalFace` (`Coupling` / `Stabilization` / `BoundaryExclusion`), `ManifestBoundary`, `StructuralDiagnostics`, `split_face`, `flip_face_annotation`, `glue`, lossless `to_cw()`, SHA-256 fixity |
| [rep](rep/README.md) | `Representation` concept, `LossManifest`, `GaugeFieldRep` (`Z2`/`ZN`/`U1` via `physis::gauge` + gauge invariance self-check), `EpistemicLatticeRep` (meet propagation, origin clustering, Care-Ethics Deontic Firewall), `SpectralHodgeRep` ($\partial_1\partial_2 = 0$, $L_0, L_1, L_2$, orthogonal Hodge decomposition), `ChartProjectionRep` (`Euclidean`, `SimplexILR`, `StandingVector`), `RepresentationRegistry` |
| [compile](compile/README.md) | `CompilationOutput`, `compile_evidence_snowflake`, `compile_foam` (live `syntaxis::foams::Foam` CW isomorphism), `compile_perturbation_loop` (commutator $\to \mathrm{U}(1)$ holonomy), `translate_epistemic_to_gauge`, `translate_complex_to_chart` |
| [markers](markers/README.md) | Dynamical, geometric, and statistical regime/bifurcation markers over projected charts |
| [generativity](generativity/README.md) | Generative evolution, partial-identification equivalence classes ($\mathcal{G}_{\mathrm{cons}}$), and active perturbation oracle tomography |
| [field](field/README.md) | Coupled Ginzburg–Landau scalar–gauge value/cultural field theory on manifestational 2-complexes (`compute_field_energy`, `compute_field_gradients`, `evolve_urban_field`, `apply_gauge_transform`, exact Noether relational-wealth Hodge decomposition) and §§3.4–3.6 plural attractor-metric humanist evaluator (`evaluate_attractor_metrics`) |

See [docs/theory.md](docs/theory.md) for the mathematical foundations.

## 3. Checks

`node development/tools/run-cpp.mjs foundations/phainein foundations/phainein` configures, builds, and runs all 6 CTest check programs across `ir`, `rep`, `compile`, `markers`, `generativity`, and `field` (163/163 pure C++20 checks).

## 4. Dependencies

`calx`, `morphe`, `physis`, `tyche`, `syntaxis`, `apodeixis`, `archeion`.
