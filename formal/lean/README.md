# Noetarium Formal Verification Library (Lean 4 + Mathlib)

*Status: draft (2026-11-29; [ADR 0185](../../development/decisions/0185-lean-categorical-verification-and-hermeneia.md)).* Machine-checked algebraic, categorical, and space-agnostic semantic verification library built on Lean 4 (`v4.36.0`) and Mathlib4 (`v4.36.0`).

## 1. Modules

| Module | Scope | Key Machine-Checked Results |
|---|---|---|
| `Noetarium.Kernel.Verdict` | Provenance grades (`A`/`B`/`C`), three-valued `Status`, `InterpretationTag`, `UnderInterpretation` | Explicit tracking of interpretive hypotheses ($\Gamma_I \vdash P$) |
| `Noetarium.Logic.Sequent` | Interpretation-indexed derivability ($\Gamma \vdash_\iota \varphi$), `IsClear`, `IsArguable`, `IsUntenable` | `clear_implies_arguable_of_nonempty`, `untenable_iff_not_arguable`, monotonicity under admissibility & premises |
| `Noetarium.Category.Factorization` | Quotient recoverability ($q = d \circ e$), judgment sufficiency ($j = \pi \circ q$), contextual naturality, update commutation, relational soundness, trajectory realisability | `existsUnique_factor_of_surjective`, `contextual_natural_factorization` (over Mathlib `NatTrans`), `update_sequence_judgment_preservation`, `ThreeStateCounterexample.no_deterministic_update`, `path_0_0_1_spurious` |
| `Noetarium.Category.Sheaf` | Presheaves on `Cᵒᵖ`, covers, compatibility, locality, gluing, exact abelian Čech $\check{H}^1$ coboundaries & holonomy | `gluing_unique_of_separated`, `restriction_is_compatible`, `coboundary_cycle_holonomy_zero`, `not_coboundary_of_nonzero_holonomy`, `FourPatchRing.twist_is_nontrivial_h1` |
| `Noetarium.Category.Procedural` | Typed path categories (`Quiver.Path`), deterministic & relational transition semantics, noncommutativity, rival functor comparison | `evalPath_comp`, `evalRel_comp`, `deduct_cap_noncommutative`, `incommensurable_iff_not_comparable` |
| `Noetarium.Category.AlgebraicSpaces` | Metric-free `SemanticSpaceCategory`, opt-in `OrderEnrichedSpace`, `RelationalSpace`, `OpenDynamicalInterpreter`, numerical-to-formal Lipschitz enclosure | `preorderSemanticSpace`, `lipschitz_enclosure_certificate`, `lipschitz_threshold_certificate` |
| `Noetarium.Semantics.MetaTree` | Contextual syntax-tree semantic meta-framework (inherited context $\downarrow$, synthesised semantics $\uparrow$, merge-triggered check hooks, actions, reports) | `evalTree_natural` (context homomorphism naturality), `evalTreeWithChecks_fst_eq_evalTree`, `failure_localizes_to_event`, `sound_hook_implies_trace_clean` |
| `Noetarium.Semantics.Framework` | Seven-component `InterpretationPackage`, category-parametric `CategoricalSemanticReasoner`, non-metric poset instance & directional incommensurability | `NonMetricDemo.restrictive_to_permissive_aligned`, `NonMetricDemo.permissive_to_restrictive_incommensurable` |

## 2. Building and Auditing

Every module is compiled with `autoImplicit = false`, `relaxedAutoImplicit = false`, and zero `sorry`. On Windows with WSL, run through `api/python/science/lean.py` so Mathlib's `.olean` cache stays on WSL ext4 (`~/.cache/noetarium-lean/`):

```bash
python -c "import sys; sys.path.insert(0, 'api/python'); import science.lean as L; print(L.build_library())"
```
