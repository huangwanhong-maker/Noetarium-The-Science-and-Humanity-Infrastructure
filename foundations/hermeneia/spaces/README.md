# hermeneia::spaces

Space-agnostic semantic space admission and capability checks:

- `SpaceKind` (`discrete_set`, `relational_rel`, `poset_lattice`, `grothendieck_site`, `credal_measurable`, `metric_lipschitz`, `open_dynamical`),
- `Capabilities` (opt-in enrichment flags — zero metric flags required by default),
- `AdmittedSpace` and `admit_space(...)` (verifies categorical well-formedness via `kategoria::spaces::verify_semantic_space` before any reasoner can operate on the space),
- `check_capabilities(...)` (exact refusal verdict when a metric-dependent adapter is invoked on a non-metric space),
- `check_alignment(...)` (delegates to `kategoria::spaces::check_alignment` to certify structure-preserving cross-space functors or return explicit counterexamples).
