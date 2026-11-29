# hermeneia::reasoner

Independent pluggable semantic reasoning registry and concrete space-agnostic reasoner adapters:

- `SemanticReasoner` interface declaring `required_capabilities()` and `reason(const AdmittedSpace&, const InterpretationPackage&)`,
- `ReasonerRegistry` enforcing categorical admission (`AdmittedSpace::admitted`) and capability gating prior to execution,
- Built-in reference adapters (`framework.hpp`):
  - `DeductiveInterpretationAdapter` (metric-free; delegates to `apodeixis::interpretation` and returns clear/arguable/untenable standings + counterexample feedback),
  - `LipschitzEnclosureAdapter` (opt-in `metric_lipschitz` capability; certifies numerical enclosure `[a - L*eps, b + L*eps]` or refuses cleanly on non-metric spaces),
  - `compare_interpreters` (exhaustive functoriality and natural-transformation check classifying rival interpreters as `mutually_comparable`, `directionally_aligned`, or `incommensurable`).
- Concrete multi-space non-metric reasoner adapters (`adapters.hpp`), each automatically recording SHA-256-sealed `MetaEvaluationTrace::ReasoningTrajectory` objects for epistemic procedural justice analysis:
  - `QualitativeSheafReasoner` (`site_sheaf`, metric-free): FinSet presheaf local-to-global gluing and exact abelian Čech $\check{H}^1$ holonomy obstruction analysis with patch consultation trajectories;
  - `RelationalProceduralReasoner` (`relational`, metric-free): typed procedural path noncommutativity, update commutation vs minimal `Rel` lifting, spurious trajectory detection, automatic coarsest stable refinement ($H/{\sim}$), and joint realisable archives;
  - `DynamicalAttractorReasoner` (`open_dynamical`, metric-free): exact relational reachability over `OpenSystemSpec` $(\Delta, \Omega, A)$, absorbing attractor detection, arrival-order semantic bifurcation, and channel-filtering voice-silencing audits.
