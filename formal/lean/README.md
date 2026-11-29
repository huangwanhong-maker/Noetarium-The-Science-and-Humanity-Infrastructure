# Noetarium Formal Verification Library (Lean 4 + Mathlib)

*Status: draft (2026-11-29; [ADR 0185](../../development/decisions/0185-lean-categorical-verification-and-hermeneia.md), [ADR 0187](../../development/decisions/0187-multi-space-reasoners-and-legislation-activation.md)).* Machine-checked algebraic, categorical, and space-agnostic semantic verification library built on Lean 4 (`v4.36.0`) and Mathlib4 (`v4.36.0`).

## 1. Domain-Independent Core (`Noetarium.*`, 52 Audited Theorems)

| Module | Scope | Key Machine-Checked Results |
|---|---|---|
| `Noetarium.Kernel.Verdict` | Provenance grades (`A`/`B`/`C`), three-valued `Status`, `InterpretationTag`, `UnderInterpretation` | Explicit tracking of interpretive hypotheses ($\Gamma_I \vdash P$) |
| `Noetarium.Logic.Sequent` | Interpretation-indexed derivability ($\Gamma \vdash_\iota \varphi$), `IsClear`, `IsArguable`, `IsUntenable` | `clear_implies_arguable_of_nonempty`, `untenable_iff_not_arguable`, monotonicity under admissibility & premises |
| `Noetarium.Category.Factorization` | Surjective factorisation, general target-category epimorphism assembly, coarsest stable refinement (`FutureEq`), universal-algebra descent, filtered relational survival, universal joint archive, update commutation, trajectory realisability | `existsUnique_factor_of_surjective`, `assemble_epi`, `natural_factor_iff`, `stable_summary`, `atDepth_iff`, `operation_descent_iff`, `equation_transferred`, `survives_iff`, `joint_universal`, `ThreeStateCounterexample.no_deterministic_update`, `path_0_0_1_spurious` |
| `Noetarium.Category.Sheaf` | Presheaves on `Cᵒᵖ`, covers, compatibility, locality, gluing, exact abelian Čech $\check{H}^1$ coboundaries & holonomy | `gluing_unique_of_separated`, `restriction_is_compatible`, `coboundary_cycle_holonomy_zero`, `not_coboundary_of_nonzero_holonomy`, `FourPatchRing.twist_is_nontrivial_h1` |
| `Noetarium.Category.Procedural` | Typed path categories (`Quiver.Path`), deterministic & relational transition semantics, noncommutativity, rival functor comparison | `evalPath_comp`, `evalRel_comp`, `deduct_cap_noncommutative`, `incommensurable_iff_not_comparable` |
| `Noetarium.Category.AlgebraicSpaces` | Metric-free `SemanticSpaceCategory`, `OrderEnrichedSpace`, `RelationalSpace`, readout-preserving relations, support envelopes, 4-valued `SupportStatus`, `OpenDynamicalInterpreter`, Mathlib `LipschitzWith` enclosures | `preorderSemanticSpace`, `preservesReadout_comp`, `image_covered`, `envelope_mono`, `singleton_transfer`, `SupportStatus.join_lub`, `lipschitz_enclosure_certificate`, `lipschitz_threshold_certificate` |
| `Noetarium.Category.Diagram` | Proof-carrying `CommutativeSquare`, `ProofStatus`, `CollisionWitness`, JSON diagram export for `visualization/js/categories/proofs.js` | `CollisionWitness.refutes_factor`, `threeStateWitness` |
| `Noetarium.Semantics.MetaTree` | Many-sorted contextual syntax-tree meta-framework, two-law transport, typed-occurrence substitution, Mathlib functorial tree evaluation, merge check hooks, `AuthorizedGate`, and `Trajectory` (epistemic procedural separation) | `evalTree_natural`, `evalTreeWithChecks_fst_eq_evalTree`, `Sorted.eval_unique`, `Sorted.eval_transport`, `Sorted.eval_substitute`, `AuthorizedGate.replay_stale`, `Trajectory.same_value_distinct_trajectory_possible` |
| `Noetarium.Semantics.Framework` | Seven-component `InterpretationPackage` (with separate `AdoptionRecord`, `ReviewStatus`, `trueMeans`), `RelationReport`, `CategoricalSemanticReasoner`, non-metric poset demo | `relationReport_possible_iff`, `relationReport_gap_iff`, `NonMetricDemo.restrictive_to_permissive_aligned`, `NonMetricDemo.permissive_to_restrictive_incommensurable` |

## 2. Domain Case Studies (`CaseStudies.*`, Separate Library)

Domain-specific formalisations live outside `Noetarium/` so the core library stays strictly domain-independent:

- **`CaseStudies.UNCLOS121`** ([`CaseStudies/UNCLOS121.lean`](CaseStudies/UNCLOS121.lean), 12 audited theorems): UNCLOS Article 121(3) rival doctrinal readings, 4-valued `SupportStatus` partial identification, survey-vs-reclamation procedural noncommutativity, coarse-registry update-commutation obstruction, 3-class coarsest stable refinement certification, exact 3-of-4 joint realisable archive, and legislative drafting protocol verification (`P1`, `P2`, `P3`, including proof that enacting `P1` breaks legacy coarse-registry sufficiency).

## 3. Building and Auditing

Every module compiles with `autoImplicit = false`, `relaxedAutoImplicit = false`, and zero `sorry`. On Windows with WSL, run through `api/python/science/lean.py` so Mathlib's `.olean` cache stays on WSL ext4 (`~/.cache/noetarium-lean/`):

```bash
python -c "import sys; sys.path.insert(0, 'api/python'); import science.lean as L; print(L.build_library(('Noetarium', 'CaseStudies')))"
```
