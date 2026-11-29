# hermeneia::reasoner

Independent pluggable semantic reasoning registry and reference adapters:

- `SemanticReasoner` interface declaring `required_capabilities()` and `reason(const AdmittedSpace&, const InterpretationPackage&)`,
- `ReasonerRegistry` enforcing categorical admission (`AdmittedSpace::verdict.holds()`) and capability gating prior to execution,
- Built-in reference adapters:
  - `DeductiveInterpretationAdapter` (metric-free; delegates to `apodeixis::interpretation` and returns clear/arguable/untenable standings + counterexample feedback),
  - `LipschitzEnclosureAdapter` (opt-in `metric_lipschitz` capability; certifies numerical enclosure `[a - L*eps, b + L*eps]` or refuses cleanly on non-metric spaces),
  - `ContextualTreeAdapter` (metric-free; runs `hermeneia::meta` over syntax trees with arbitrary merge check hooks and grade-`C` proposal adapters).
