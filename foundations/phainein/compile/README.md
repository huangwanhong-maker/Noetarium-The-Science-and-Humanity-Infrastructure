# phainein::compile

Optional Compilation & Translation layer for `phainein`, providing zero-refactor adapters from external domain specifications and existing Noetarium foundations into `phainein::ir::ManifestComplex`, plus explicit lossy translators between representations.

## Adapters & Translators

1. **`compile_evidence_snowflake(const EvidenceEventSpec&)`** — Compiles structured sightings, expected-channel absences, corroboration/custody stabilizations, and interpretive readings into a valid 3-primitive GRT snowflake `ManifestComplex`, encoding opposing readings and silent gaps as exact $\pi$ transport-phase loops and preserving `DeonticFence` exclusions.
2. **`compile_foam(const syntaxis::foams::Foam&)`** — Lowers any live `syntaxis::foams::Foam` into a `ManifestComplex` with exact CW-complex isomorphism ($\chi_{\text{IR}} = \chi_{\text{foam}}$ and identical Betti numbers).
3. **`compile_perturbation_loop(const PerturbationQuartet&)`** — Lowers a non-commutative perturbation quartet ($x_0 \xrightarrow{A} x_A \xrightarrow{B} x_{AB}$ vs. $x_0 \xrightarrow{B} x_B \xrightarrow{A} x_{BA}$ plus hysteresis gap) into a 2-cell `ManifestComplex` whose $\text{U}(1)$ holonomy angle is $\theta = \pi \cdot \min(1, \|x_{AB} - x_{BA}\| / \text{scale})$, ensuring zero commutator $\iff$ zero holonomy.
4. **`translate_epistemic_to_gauge(const ManifestComplex&, GaugeGroupKind)`** — Translates epistemic grades and conflict polarities into Wilson face couplings and gauge phases while returning an explicit `LossManifest` naming every coarsened epistemic feature.
5. **`translate_complex_to_chart(const ManifestComplex&, ChartKind)`** — Projects any `ManifestComplex` into a `rep::ProjectedChart` ready for `phainein::markers` and `phainein::generativity`.
