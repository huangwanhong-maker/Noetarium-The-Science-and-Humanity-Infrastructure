import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Group.Defs
import Mathlib.Data.Fin.VecNotation
import Mathlib.Data.Finset.Basic
import Mathlib.Data.Rat.Defs
import Mathlib.Data.Set.Basic
import Mathlib.LinearAlgebra.Dimension.Finrank
import Mathlib.LinearAlgebra.Quotient.Basic
import Mathlib.Tactic
import Noetarium.Social.SocialFact

/-!
# Noetarium.Social.LegalInterpretationFibers

Faithful (`F2`) formalization of Plural Interpretation Fibers in Legal Reasoning:
Evidence-Chain Underdetermination, Relative Sheaf Obstructions, and Non-Sovereign
Open Languages (Wave 5 Paper P18; ADR 0243; aligned with
`Noetarium.Social.SocialFact` Three-Register `O / R / M`, `SituatedJudgeGate`,
and UNCLOS Article 121(3) maritime-feature adjudication):

1. **Plural Interpretation Fiber `I(E)` Over Fixed Manifestational Evidence `E`:**
   Formalizes evidence records in Register `M`, doctrinal reading spaces `R`,
   consistency relation `Admissible E r`, fiber monotonicity under constraint
   tightening, bright-line singleton unanimity, strict underdetermination
   (`plural_fiber_nonunique`), and exact UNCLOS Article 121(3) doctrinal triad
   separation between unanimous features (`barrenReef`, `inhabitedIsland`) and
   plural-fiber features (`artisanalIslet`, `reclaimedOutpost`).

2. **Relative Cellular Sheaf Cohomology `H¹(G, P; F)` on a Tree `A - B - C`
   and 3-Cycle Distinction:**
   Formalizes 3-vertex tree sections over any additive commutative group `A`
   with edge restrictions `xB - xA = ω₁` and `xC - xB = ω₂`. Proves that
   unpinned `H¹(T)` vanishes identically (`unpinned_tree_always_consistent`),
   that pinning boundary nodes `P = {A, C}` induces the exact relative
   obstruction `[b] = (c - a) - (ω₁ + ω₂)` (`tree_pinned_relative_h1_obstruction`)
   catching legal boundary conflicts on acyclic statutory trees
   (`tree_pinned_conflict_witness`), and separates nonzero ambient `H¹` space
   from a zero obstructing class on a 3-cycle (`cycle3_h1_obstruction_iff`,
   `nonzero_h1_space_can_have_zero_class`).

3. **Row-Space Factual Identifiability (`l ∈ span(D_P, Q)`) vs. Nullspace
   Underdetermination:**
   Formalizes affine interpretation fibers over `Fin n → ℚ` cut out by pinned
   statutory equations `D_P x = b` and answered factual queries `Q x = y`.
   Proves exact linear identifiability (`factual_query_identifies_functional`),
   row-space/kernel orthogonality (`kernel_orthogonality_of_row_space`),
   converse nullspace refutation (`nullspace_witness_refutes_identifiability`),
   and ambiguity collapse via a decisive factual query
   (`decisive_query_resolves_nullspace_direction`).

4. **Excluded-Evidence Isolation (`Use_p(E)`):**
   Formalizes admissibility filtering `admissibleFilter admissible E` and proves
   exact invariance under excluded-item replacement, excluded-item injection,
   and arbitrary mutations preserving the admissible projection
   (`admissibleFilter_invariant_under_excluded_replacement`,
   `admissibleFilter_invariant_under_excluded_insertion`,
   `excluded_evidence_invariance`), together with a separation witness showing
   that unisolated procedures leak excluded evidence
   (`unisolated_procedure_leaks_excluded_evidence`).

5. **Non-Sovereignty, Phantom-Consensus Refutation, and Situated Human Judge:**
   Proves that strictly interior Bayesian/convex prior averaging of two extreme
   admissible doctrinal readings falls strictly outside non-convex multi-branch
   fibers (`prior_averaging_phantom_consensus`,
   `nonconvex_fiber_excludes_all_strict_interpolants`), and proves via
   `Noetarium.Social.SituatedJudgeGate` and `ThreeRegisterFirewall` that binding
   resolution of a plural fiber requires an authorized human judge in Register
   `O` (`plural_fiber_requires_human_judge`, `open_language_non_sovereignty`).

6. **General Finite Statutory Trees & Exact Relative Cohomology Dimension Scaling:**
   Extends unpinned vanishing and relative obstructions to arbitrary finite rooted
   statutory trees `T` on `n + 1` vertices (`general_tree_unpinned_h1_vanishes`,
   `general_tree_pinned_section_iff_path_obstruction`,
   `general_tree_inconsistent_pins_force_obstruction`) and proves the exact
   constant-rank dimension formula `dim_ℚ H¹(T, P; ℚ^d) = (|P| - 1) · d`
   (`general_tree_relative_h1_dimension_formula`).

7. **Disjunctive Multi-Branch Phantom Consensus & Monotone Factual Narrowing:**
   Generalizes phantom-consensus impossibility to arbitrary separated multi-branch
   fibers `I₁ ∪ I₂` (`disjunctive_nonconvex_fiber_excludes_convex_bridge`) and
   proves monotone validity-preserving narrowing under factual query sequences
   (`monotone_factual_narrowing_preserves_fiber_validity`).

8. **Multi-Hop Transitive Evidentiary Taint Isolation & Normative Residual Persistence:**
   Formalizes arbitrary-depth fruit-of-the-poisonous-tree derivation chains
   (`transitive_taint_closed_under_derivation`), proves exact counterfactual
   non-interference invariance under transitive taint filtering
   (`transitive_taint_filter_invariance`), constructs a 2-hop separation witness
   where shallow 1-hop filtering leaks (`shallow_filter_leaks_transitive_fruit`),
   and proves that even 100% factual query completeness preserves irreducible
   normative underdetermination requiring a Register-`O` human judge
   (`complete_factual_narrowing_preserves_normative_residual`).
-/

universe u v w

namespace Noetarium.Social.LegalInterpretationFibers

open Noetarium.Kernel
open Noetarium.Social
open scoped BigOperators

/-! ## 1. Plural Interpretation Fiber `I(E)` Over Fixed Manifestational Evidence `E` -/

section PluralFibers

/-- Fixed manifestational evidence chain tagged with its epistemic register
    (formalized evidence chains live in Register `M`, encoding archived traces
    from Register `R`). -/
structure EvidenceRecord (Ev : Type u) where
  items : List Ev
  register : EpistemicRegister
  deriving DecidableEq, Repr

/-- An interpretive legal system specifying which doctrinal readings `r : R`
    are consistent with a fixed evidence chain `E`, and the legal disposition
    each reading assigns to `E`. -/
structure InterpretationSystem (Ev : Type u) (R : Type v) (Disp : Type w) where
  admissible : EvidenceRecord Ev → R → Prop
  disposition : R → EvidenceRecord Ev → Disp

/-- The plural interpretation fiber `I(E)` over a fixed evidence chain `E`:
    the set of all admissible doctrinal readings consistent with `E`. -/
def InterpretationFiber {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev) : Set R :=
  { r : R | S.admissible E r }

/-- An evidence chain `E` is strictly underdetermined under `S` when two
    distinct admissible readings in `I(E)` reach opposite/distinct legal
    dispositions. -/
def Underdetermined {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev) : Prop :=
  ∃ r₁ r₂ : R,
    r₁ ∈ InterpretationFiber S E ∧
    r₂ ∈ InterpretationFiber S E ∧
    r₁ ≠ r₂ ∧
    S.disposition r₁ E ≠ S.disposition r₂ E

/-- A bright-line unambiguous case where `I(E)` is a singleton `{r₀}`. -/
def SingletonFiber {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev) : Prop :=
  ∃ r₀ : R, InterpretationFiber S E = {r₀}

/-- **Theorem 1 (Fiber Monotonicity Under Constraint Tightening):** adding any
    extra statutory or evidentiary constraint `P` shrinks the interpretation
    fiber monotonically (`I'(E) ⊆ I(E)`), preserving any disposition unanimity
    already achieved on `I(E)`. -/
theorem fiber_antitone_under_constraint_tightening
    {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev) (P : R → Prop) :
    let S' : InterpretationSystem Ev R Disp :=
      { admissible := fun e r => S.admissible e r ∧ P r
        disposition := S.disposition }
    InterpretationFiber S' E ⊆ InterpretationFiber S E ∧
    ((∀ r₁ r₂, r₁ ∈ InterpretationFiber S E → r₂ ∈ InterpretationFiber S E →
        S.disposition r₁ E = S.disposition r₂ E) →
      ∀ r₁ r₂, r₁ ∈ InterpretationFiber S' E → r₂ ∈ InterpretationFiber S' E →
        S'.disposition r₁ E = S'.disposition r₂ E) := by
  intro S'
  refine ⟨fun r hr => hr.1, ?_⟩
  intro hUnan r₁ r₂ h1 h2
  exact hUnan r₁ r₂ h1.1 h2.1

/-- **Theorem 2 (Bright-Line Singleton Unanimity):** whenever an evidence chain
    admits a singleton interpretation fiber (`|I(E)| = 1`), all admissible
    readings coincide and yield identical legal dispositions, ruling out
    strict underdetermination. -/
theorem singleton_fiber_unanimous_disposition
    {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev)
    (hSing : SingletonFiber S E) :
    (∀ r₁ r₂, r₁ ∈ InterpretationFiber S E → r₂ ∈ InterpretationFiber S E →
      r₁ = r₂ ∧ S.disposition r₁ E = S.disposition r₂ E) ∧
    ¬ Underdetermined S E := by
  rcases hSing with ⟨r₀, hEq⟩
  have hAll : ∀ r₁ r₂, r₁ ∈ InterpretationFiber S E → r₂ ∈ InterpretationFiber S E →
      r₁ = r₂ ∧ S.disposition r₁ E = S.disposition r₂ E := by
    intro r₁ r₂ h1 h2
    rw [hEq] at h1 h2
    have hr1 : r₁ = r₀ := Set.mem_singleton_iff.mp h1
    have hr2 : r₂ = r₀ := Set.mem_singleton_iff.mp h2
    subst hr1
    subst hr2
    exact ⟨rfl, rfl⟩
  refine ⟨hAll, ?_⟩
  rintro ⟨r₁, r₂, h1, h2, hNe, _⟩
  exact hNe (hAll r₁ r₂ h1 h2).1

/-- Maritime feature profiles mirroring `CaseStudies.UNCLOS121` for UNCLOS
    Article 121(3) ("Regime of islands"). -/
inductive UNCLOSFeature : Type where
  | barrenReef
  | artisanalIslet
  | reclaimedOutpost
  | inhabitedIsland
  deriving DecidableEq, Repr

/-- Rival VCLT Articles 31-33 doctrinal readings of UNCLOS Article 121(3). -/
inductive UNCLOSReading : Type where
  | tribunal2016
  | disjunctiveTextual
  | subsequentPractice
  deriving DecidableEq, Repr

/-- EEZ/continental-shelf entitlement disposition (`true` = full island status,
    `false` = rock under Art. 121(3)) evaluated by each doctrinal reading. -/
def unclosDisposition (r : UNCLOSReading) (f : UNCLOSFeature) : Bool :=
  match r, f with
  | .tribunal2016, .inhabitedIsland => true
  | .tribunal2016, _ => false
  | .disjunctiveTextual, .artisanalIslet => true
  | .disjunctiveTextual, .inhabitedIsland => true
  | .disjunctiveTextual, _ => false
  | .subsequentPractice, .barrenReef => false
  | .subsequentPractice, _ => true

/-- Evidence record in Register `M` recording a surveyed maritime feature. -/
def unclosEvidence (f : UNCLOSFeature) : EvidenceRecord UNCLOSFeature :=
  { items := [f], register := EpistemicRegister.M }

/-- UNCLOS Art. 121(3) interpretation system where all three VCLT doctrinal
    readings remain admissible over any fixed Register-`M` maritime evidence
    record `[f]`. -/
def unclosSystem : InterpretationSystem UNCLOSFeature UNCLOSReading Bool where
  admissible := fun E _ => E.register = EpistemicRegister.M ∧ E.items ≠ []
  disposition := fun r E =>
    match E.items with
    | f :: _ => unclosDisposition r f
    | [] => false

/-- **Theorem 3 (Strict Plural Fiber Non-Uniqueness):** over a fixed
    manifestational evidence chain `E` in Register `M` (instantiated by an
    UNCLOS Art. 121(3) artisanal islet), distinct admissible doctrinal readings
    `r₁ ≠ r₂` both inhabit `I(E)` while reaching opposite legal dispositions. -/
theorem plural_fiber_nonunique :
    let E := unclosEvidence .artisanalIslet
    E.register = EpistemicRegister.M ∧
    Underdetermined unclosSystem E ∧
    ∃ r₁ r₂ : UNCLOSReading,
      r₁ ∈ InterpretationFiber unclosSystem E ∧
      r₂ ∈ InterpretationFiber unclosSystem E ∧
      r₁ ≠ r₂ ∧
      unclosSystem.disposition r₁ E = false ∧
      unclosSystem.disposition r₂ E = true := by
  refine ⟨rfl, ?_, .tribunal2016, .disjunctiveTextual, ?_, ?_, by decide, rfl, rfl⟩
  · refine ⟨.tribunal2016, .disjunctiveTextual, ?_, ?_, by decide, by decide⟩
    · exact ⟨rfl, by decide⟩
    · exact ⟨rfl, by decide⟩
  · exact ⟨rfl, by decide⟩
  · exact ⟨rfl, by decide⟩

/-- **Theorem 4 (UNCLOS Art. 121(3) Fiber Dichotomy):** `barrenReef` and
    `inhabitedIsland` exhibit unanimous legal dispositions across the entire
    admissible doctrinal fiber `I(E)`, whereas `artisanalIslet` and
    `reclaimedOutpost` remain strictly underdetermined. -/
theorem unclos121_fiber_dichotomy :
    (¬ Underdetermined unclosSystem (unclosEvidence .barrenReef)) ∧
    (¬ Underdetermined unclosSystem (unclosEvidence .inhabitedIsland)) ∧
    Underdetermined unclosSystem (unclosEvidence .artisanalIslet) ∧
    Underdetermined unclosSystem (unclosEvidence .reclaimedOutpost) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · rintro ⟨r₁, r₂, _, _, _, hDisp⟩
    cases r₁ <;> cases r₂ <;> exact hDisp rfl
  · rintro ⟨r₁, r₂, _, _, _, hDisp⟩
    cases r₁ <;> cases r₂ <;> exact hDisp rfl
  · exact ⟨.tribunal2016, .disjunctiveTextual, ⟨rfl, by decide⟩, ⟨rfl, by decide⟩,
      by decide, by decide⟩
  · exact ⟨.tribunal2016, .subsequentPractice, ⟨rfl, by decide⟩, ⟨rfl, by decide⟩,
      by decide, by decide⟩

end PluralFibers

/-! ## 2. Relative Cellular Sheaf Cohomology `H¹(G, P; F)` on a Tree `A - B - C` -/

section RelativeSheafCohomology

/-- A 0-cochain (stalk assignment) on the 3-vertex path tree `A - B - C`
    taking values in an additive commutative group `A` (such as `ℤ` or `ℚ`). -/
structure TreeSection (A : Type u) where
  xA : A
  xB : A
  xC : A
  deriving DecidableEq, Repr

/-- Unpinned global section condition on the 3-vertex tree `A - B - C` with
    edge coboundary constraints `xB - xA = ω₁` and `xC - xB = ω₂`. -/
def TreeGlobalSection {A : Type u} [AddCommGroup A]
    (ω₁ ω₂ : A) (x : TreeSection A) : Prop :=
  x.xB - x.xA = ω₁ ∧ x.xC - x.xB = ω₂

/-- Boundary-pinned section condition on `A - B - C` with pinned boundary
    subcomplex `P = {A, C}` fixing `xA = a` and `xC = c`. -/
def TreePinnedSection {A : Type u} [AddCommGroup A]
    (a c ω₁ ω₂ : A) (x : TreeSection A) : Prop :=
  TreeGlobalSection ω₁ ω₂ x ∧ x.xA = a ∧ x.xC = c

/-- Exact relative cohomology class `[b] ∈ H¹(T, P; F)` induced by pinning
    boundary nodes `P = {A, C}` to `(a, c)` against edge restrictions `(ω₁, ω₂)`. -/
def treeRelativeObstruction {A : Type u} [AddCommGroup A] (a c ω₁ ω₂ : A) : A :=
  (c - a) - (ω₁ + ω₂)

/-- **Theorem 5 (Vanishing of Unpinned Tree Cohomology `H¹(T) = 0`):** on the
    3-vertex tree `A - B - C`, EVERY pair of edge restrictions `(ω₁, ω₂)`
    admits an unpinned global section (starting from any chosen stalk value
    `x₀` at `A`). -/
theorem unpinned_tree_always_consistent {A : Type u} [AddCommGroup A]
    (ω₁ ω₂ : A) (x₀ : A) :
    ∃ x : TreeSection A, TreeGlobalSection ω₁ ω₂ x ∧ x.xA = x₀ := by
  refine ⟨⟨x₀, x₀ + ω₁, x₀ + ω₁ + ω₂⟩, ⟨?_, ?_⟩, rfl⟩
  · simp [add_sub_cancel_left]
  · simp [add_sub_cancel_left]

/-- **Theorem 6 (Exact Relative `H¹(T, P; F)` Obstruction on Pinned Tree):**
    pinning boundary nodes `P = {A, C}` (`xA = a, xC = c`) yields a pinned
    section IF AND ONLY IF `ω₁ + ω₂ = c - a` (equivalently, the relative
    obstruction class `(c - a) - (ω₁ + ω₂)` vanishes). When consistent, the
    interior stalk `xB` is uniquely determined as `a + ω₁`. -/
theorem tree_pinned_relative_h1_obstruction {A : Type u} [AddCommGroup A]
    (a c ω₁ ω₂ : A) :
    (∃ x : TreeSection A, TreePinnedSection a c ω₁ ω₂ x) ↔
      ω₁ + ω₂ = c - a := by
  constructor
  · rintro ⟨x, ⟨h1, h2⟩, hA, hC⟩
    have hTel : (x.xB - x.xA) + (x.xC - x.xB) = x.xC - x.xA := by
      rw [add_comm, sub_add_sub_cancel]
    rw [h1, h2, hA, hC] at hTel
    exact hTel
  · intro hSum
    refine ⟨⟨a, a + ω₁, c⟩, ⟨⟨?_, ?_⟩, rfl, rfl⟩⟩
    · simp [add_sub_cancel_left]
    · have hC : c = a + (ω₁ + ω₂) := by
        calc
          c = a + (c - a) := (add_sub_cancel a c).symm
          _ = a + (ω₁ + ω₂) := by rw [← hSum]
      rw [hC, ← add_assoc, add_sub_cancel_left]

/-- **Theorem 7 (Vanishing Obstruction Class Equivalent to Compatibility and
    Uniqueness of Pinned Section):** `treeRelativeObstruction a c ω₁ ω₂ = 0`
    iff a pinned section exists, and any two pinned sections on `A - B - C`
    are identically equal. -/
theorem tree_relative_obstruction_zero_iff_and_unique {A : Type u} [AddCommGroup A]
    (a c ω₁ ω₂ : A) :
    (treeRelativeObstruction a c ω₁ ω₂ = 0 ↔
      ∃ x : TreeSection A, TreePinnedSection a c ω₁ ω₂ x) ∧
    (∀ x y : TreeSection A,
      TreePinnedSection a c ω₁ ω₂ x → TreePinnedSection a c ω₁ ω₂ y → x = y) := by
  constructor
  · rw [tree_pinned_relative_h1_obstruction]
    unfold treeRelativeObstruction
    constructor
    · intro h0
      exact (sub_eq_zero.mp h0).symm
    · intro hEq
      exact sub_eq_zero.mpr hEq.symm
  · intro x y hx hy
    have hxA : x.xA = a := hx.2.1
    have hyA : y.xA = a := hy.2.1
    have hxC : x.xC = c := hx.2.2
    have hyC : y.xC = c := hy.2.2
    have hxB : x.xB = a + ω₁ := by
      have h1 : x.xB - a = ω₁ := by rw [← hxA]; exact hx.1.1
      calc
        x.xB = (x.xB - a) + a := (sub_add_cancel x.xB a).symm
        _ = ω₁ + a := by rw [h1]
        _ = a + ω₁ := add_comm _ _
    have hyB : y.xB = a + ω₁ := by
      have h1 : y.xB - a = ω₁ := by rw [← hyA]; exact hy.1.1
      calc
        y.xB = (y.xB - a) + a := (sub_add_cancel y.xB a).symm
        _ = ω₁ + a := by rw [h1]
        _ = a + ω₁ := add_comm _ _
    cases x
    cases y
    simp only [TreeSection.mk.injEq] at *
    exact ⟨hxA.trans hyA.symm, hxB.trans hyB.symm, hxC.trans hyC.symm⟩

/-- **Theorem 8 (Acyclic Statutory Conflict Caught Only by Relative Sheaf):**
    on an acyclic tree `A - B - C` over `ℤ`, boundary pins `xA = 0, xC = 1`
    with zero-shift clauses `ω₁ = 0, ω₂ = 0` admit an unpinned global section
    (unpinned `H¹(T) = 0` reports no conflict), yet have nonzero relative
    obstruction `[b] = 1` and admit NO pinned section. -/
theorem tree_pinned_conflict_witness :
    (∃ x : TreeSection ℤ, TreeGlobalSection (0 : ℤ) 0 x) ∧
    treeRelativeObstruction (0 : ℤ) 1 0 0 = 1 ∧
    ¬ ∃ x : TreeSection ℤ, TreePinnedSection (0 : ℤ) 1 0 0 x := by
  refine ⟨?_, by decide, ?_⟩
  · rcases unpinned_tree_always_consistent (0 : ℤ) 0 0 with ⟨x, hx, _⟩
    exact ⟨x, hx⟩
  · rw [tree_pinned_relative_h1_obstruction]
    decide

/-- Global section condition on a 3-cycle `A - B - C - A` with oriented edge
    restrictions `xB - xA = ω₁`, `xC - xB = ω₂`, `xA - xC = ω₃`. -/
def Cycle3GlobalSection {A : Type u} [AddCommGroup A]
    (ω₁ ω₂ ω₃ : A) (x : TreeSection A) : Prop :=
  x.xB - x.xA = ω₁ ∧ x.xC - x.xB = ω₂ ∧ x.xA - x.xC = ω₃

/-- **Theorem 9 (Exact 3-Cycle Holonomy Characterization):** a global section
    on the 3-cycle `C₃` exists if and only if the oriented cocycle sum vanishes
    (`ω₁ + ω₂ + ω₃ = 0`). -/
theorem cycle3_h1_obstruction_iff {A : Type u} [AddCommGroup A]
    (ω₁ ω₂ ω₃ : A) :
    (∃ x : TreeSection A, Cycle3GlobalSection ω₁ ω₂ ω₃ x) ↔
      ω₁ + ω₂ + ω₃ = 0 := by
  constructor
  · rintro ⟨x, h1, h2, h3⟩
    rw [← h1, ← h2, ← h3]
    abel
  · intro hSum
    refine ⟨⟨0, ω₁, ω₁ + ω₂⟩, ?_, ?_, ?_⟩
    · simp
    · simp [add_sub_cancel_left]
    · have hNeg : -(ω₁ + ω₂) = ω₃ := by
        calc
          -(ω₁ + ω₂) = -(ω₁ + ω₂) + (ω₁ + ω₂ + ω₃) := by rw [hSum, add_zero]
          _ = ω₃ := by abel
      simpa [zero_sub] using hNeg

/-- **Theorem 10 (Nonzero Ambient `H¹` Space vs. Zero Obstructing Class):**
    on the 3-cycle `C₃` over `ℤ`, the ambient cohomology space `H¹(C₃; ℤ)` is
    nonzero (witnessed by `(1, 0, 0)` having no global section), YET a nonzero
    balanced cocycle `(1, -1, 0)` represents the zero cohomology class and
    DOES admit a global section. -/
theorem nonzero_h1_space_can_have_zero_class :
    (¬ ∃ x : TreeSection ℤ, Cycle3GlobalSection (1 : ℤ) 0 0 x) ∧
    (∃ x : TreeSection ℤ, Cycle3GlobalSection (1 : ℤ) (-1) 0 x) := by
  constructor
  · rw [cycle3_h1_obstruction_iff]
    decide
  · rw [cycle3_h1_obstruction_iff]
    decide

end RelativeSheafCohomology

/-! ## 3. Row-Space Factual Identifiability (`l ∈ span(D_P, Q)`) -/

section LinearIdentifiability

/-- Standard Euclidean dot product on `Fin n → ℚ`. -/
def qDot {n : Nat} (u v : Fin n → ℚ) : ℚ :=
  ∑ i : Fin n, u i * v i

/-- Affine interpretation fiber cut out by `m` pinned statutory equations
    `D_P x = b` and `k` answered factual queries `Q x = y`. -/
def AffineFiber {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (b : Fin m → ℚ)
    (Q : Fin k → (Fin n → ℚ)) (y : Fin k → ℚ) : Set (Fin n → ℚ) :=
  { x | (∀ i : Fin m, qDot (D_P i) x = b i) ∧ (∀ j : Fin k, qDot (Q j) x = y j) }

/-- Functional `l` lies in the joint row space `span(D_P, Q)` over `ℚ`. -/
def InRowSpace {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (Q : Fin k → (Fin n → ℚ))
    (l : Fin n → ℚ) : Prop :=
  ∃ (α : Fin m → ℚ) (β : Fin k → ℚ),
    ∀ t : Fin n, l t = (∑ i : Fin m, α i * D_P i t) + (∑ j : Fin k, β j * Q j t)

/-- Direction `v` lies in the joint kernel `ker(D_P) ∩ ker(Q)`. -/
def InJointKernel {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (Q : Fin k → (Fin n → ℚ))
    (v : Fin n → ℚ) : Prop :=
  (∀ i : Fin m, qDot (D_P i) v = 0) ∧ (∀ j : Fin k, qDot (Q j) v = 0)

private theorem qDot_add_right {n : Nat} (u x v : Fin n → ℚ) :
    qDot u (fun t => x t + v t) = qDot u x + qDot u v := by
  unfold qDot
  rw [← Finset.sum_add_distrib]
  apply Finset.sum_congr rfl
  intro t _
  ring

private theorem qDot_row_combo {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (Q : Fin k → (Fin n → ℚ))
    (α : Fin m → ℚ) (β : Fin k → ℚ) (l x : Fin n → ℚ)
    (hl : ∀ t : Fin n, l t = (∑ i : Fin m, α i * D_P i t) + (∑ j : Fin k, β j * Q j t)) :
    qDot l x = (∑ i : Fin m, α i * qDot (D_P i) x) + (∑ j : Fin k, β j * qDot (Q j) x) := by
  unfold qDot
  have hSplit :
      (∑ t : Fin n, l t * x t) =
        (∑ t : Fin n, (∑ i : Fin m, α i * D_P i t) * x t) +
        (∑ t : Fin n, (∑ j : Fin k, β j * Q j t) * x t) := by
    rw [← Finset.sum_add_distrib]
    apply Finset.sum_congr rfl
    intro t _
    rw [hl t, add_mul]
  rw [hSplit]
  have h1 :
      (∑ t : Fin n, (∑ i : Fin m, α i * D_P i t) * x t) =
        ∑ i : Fin m, α i * (∑ t : Fin n, D_P i t * x t) := by
    calc
      (∑ t : Fin n, (∑ i : Fin m, α i * D_P i t) * x t)
          = ∑ t : Fin n, ∑ i : Fin m, (α i * D_P i t) * x t := by
            apply Finset.sum_congr rfl
            intro t _
            rw [Finset.sum_mul]
      _ = ∑ i : Fin m, ∑ t : Fin n, (α i * D_P i t) * x t := Finset.sum_comm
      _ = ∑ i : Fin m, α i * (∑ t : Fin n, D_P i t * x t) := by
            apply Finset.sum_congr rfl
            intro i _
            rw [Finset.mul_sum]
            apply Finset.sum_congr rfl
            intro t _
            ring
  have h2 :
      (∑ t : Fin n, (∑ j : Fin k, β j * Q j t) * x t) =
        ∑ j : Fin k, β j * (∑ t : Fin n, Q j t * x t) := by
    calc
      (∑ t : Fin n, (∑ j : Fin k, β j * Q j t) * x t)
          = ∑ t : Fin n, ∑ j : Fin k, (β j * Q j t) * x t := by
            apply Finset.sum_congr rfl
            intro t _
            rw [Finset.sum_mul]
      _ = ∑ j : Fin k, ∑ t : Fin n, (β j * Q j t) * x t := Finset.sum_comm
      _ = ∑ j : Fin k, β j * (∑ t : Fin n, Q j t * x t) := by
            apply Finset.sum_congr rfl
            intro j _
            rw [Finset.mul_sum]
            apply Finset.sum_congr rfl
            intro t _
            ring
  rw [h1, h2]

/-- **Theorem 11 (Exact Row-Space Factual Identifiability):** if legal
    functional `l` lies in `span(D_P, Q)`, then `l` evaluates to the EXACT same
    value on every admissible interpretation `x₁, x₂ ∈ AffineFiber D_P b Q y`. -/
theorem factual_query_identifies_functional {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (b : Fin m → ℚ)
    (Q : Fin k → (Fin n → ℚ)) (y : Fin k → ℚ)
    (l : Fin n → ℚ) (hSpan : InRowSpace D_P Q l) :
    ∀ x₁ x₂ : Fin n → ℚ,
      x₁ ∈ AffineFiber D_P b Q y →
      x₂ ∈ AffineFiber D_P b Q y →
      qDot l x₁ = qDot l x₂ := by
  rcases hSpan with ⟨α, β, hl⟩
  intro x₁ x₂ hx₁ hx₂
  have hv1 : qDot l x₁ = (∑ i : Fin m, α i * b i) + (∑ j : Fin k, β j * y j) := by
    rw [qDot_row_combo D_P Q α β l x₁ hl]
    congr 1
    · apply Finset.sum_congr rfl
      intro i _
      rw [hx₁.1 i]
    · apply Finset.sum_congr rfl
      intro j _
      rw [hx₁.2 j]
  have hv2 : qDot l x₂ = (∑ i : Fin m, α i * b i) + (∑ j : Fin k, β j * y j) := by
    rw [qDot_row_combo D_P Q α β l x₂ hl]
    congr 1
    · apply Finset.sum_congr rfl
      intro i _
      rw [hx₂.1 i]
    · apply Finset.sum_congr rfl
      intro j _
      rw [hx₂.2 j]
  rw [hv1, hv2]

/-- **Theorem 12 (Row-Space and Joint-Kernel Orthogonality):** every functional
    in `span(D_P, Q)` vanishes identically on `ker(D_P) ∩ ker(Q)`. -/
theorem kernel_orthogonality_of_row_space {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (Q : Fin k → (Fin n → ℚ))
    (l v : Fin n → ℚ)
    (hSpan : InRowSpace D_P Q l) (hKer : InJointKernel D_P Q v) :
    qDot l v = 0 := by
  rcases hSpan with ⟨α, β, hl⟩
  rw [qDot_row_combo D_P Q α β l v hl]
  have h1 : (∑ i : Fin m, α i * qDot (D_P i) v) = 0 := by
    apply Finset.sum_eq_zero
    intro i _
    rw [hKer.1 i, mul_zero]
  have h2 : (∑ j : Fin k, β j * qDot (Q j) v) = 0 := by
    apply Finset.sum_eq_zero
    intro j _
    rw [hKer.2 j, mul_zero]
  rw [h1, h2, add_zero]

/-- **Theorem 13 (Converse Nullspace Refutation of Identifiability):** if the
    affine fiber contains a base reading `x₀` and there exists a joint kernel
    direction `v ∈ ker(D_P) ∩ ker(Q)` with `l(v) ≠ 0`, then `x₀ + v` is also
    admissible in `I(E)`, yields a strictly different value of `l`, and `l`
    cannot belong to `span(D_P, Q)`. -/
theorem nullspace_witness_refutes_identifiability {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (b : Fin m → ℚ)
    (Q : Fin k → (Fin n → ℚ)) (y : Fin k → ℚ)
    (l x₀ v : Fin n → ℚ)
    (hx₀ : x₀ ∈ AffineFiber D_P b Q y)
    (hKer : InJointKernel D_P Q v)
    (hNonZero : qDot l v ≠ 0) :
    (fun t => x₀ t + v t) ∈ AffineFiber D_P b Q y ∧
    qDot l (fun t => x₀ t + v t) ≠ qDot l x₀ ∧
    ¬ InRowSpace D_P Q l := by
  refine ⟨⟨?_, ?_⟩, ?_, ?_⟩
  · intro i
    rw [qDot_add_right, hx₀.1 i, hKer.1 i, add_zero]
  · intro j
    rw [qDot_add_right, hx₀.2 j, hKer.2 j, add_zero]
  · rw [qDot_add_right]
    intro hEq
    have hZero : qDot l v = 0 := by
      have := congrArg (fun z => z - qDot l x₀) hEq
      simpa using this
    exact hNonZero hZero
  · intro hSpan
    exact hNonZero (kernel_orthogonality_of_row_space D_P Q l v hSpan hKer)

/-- **Theorem 14 (Decisive Factual Query Collapses Underdetermination):**
    appending a decisive factual query `q_new = l` places `l` inside the
    augmented row space `span(D_P, Fin.cases l Q)`, guaranteeing unanimous
    identification of `l` across the refined interpretation fiber without
    modifying the pinned statutory constraints `D_P`. -/
theorem decisive_query_resolves_nullspace_direction {n m k : Nat}
    (D_P : Fin m → (Fin n → ℚ)) (b : Fin m → ℚ)
    (Q : Fin k → (Fin n → ℚ)) (y : Fin k → ℚ)
    (l : Fin n → ℚ) (yNew : ℚ) :
    InRowSpace D_P (Fin.cases l Q) l ∧
    ∀ x₁ x₂ : Fin n → ℚ,
      x₁ ∈ AffineFiber D_P b (Fin.cases l Q) (Fin.cases yNew y) →
      x₂ ∈ AffineFiber D_P b (Fin.cases l Q) (Fin.cases yNew y) →
      qDot l x₁ = qDot l x₂ := by
  have hSpan : InRowSpace D_P (Fin.cases l Q) l := by
    refine ⟨fun _ => 0, Fin.cases (1 : ℚ) (fun _ => 0), ?_⟩
    intro t
    have hD : (∑ i : Fin m, (0 : ℚ) * D_P i t) = 0 := by
      apply Finset.sum_eq_zero
      intro i _
      simp
    have hQ : (∑ j : Fin (k + 1), Fin.cases (1 : ℚ) (fun _ => 0) j * Fin.cases l Q j t) = l t := by
      rw [Fin.sum_univ_succ]
      simp
    rw [hD, hQ, zero_add]
  exact ⟨hSpan, factual_query_identifies_functional D_P b (Fin.cases l Q) (Fin.cases yNew y) l hSpan⟩

end LinearIdentifiability

/-! ## 4. Excluded-Evidence Isolation (`Use_p(E)`) -/

section ExcludedEvidenceIsolation

/-- Projection retaining exclusively admissible evidence items (`admissible e = true`). -/
def admissibleFilter {Ev : Type u} (admissible : Ev → Bool) (E : List Ev) : List Ev :=
  E.filter admissible

/-- Predicate stating that a legal decision procedure `decideProc` factors
    strictly through the admissible evidence projection `admissibleFilter`. -/
def FactorsThroughAdmissible {Ev : Type u} {Disp : Type w}
    (admissible : Ev → Bool) (decideProc : List Ev → Disp) : Prop :=
  ∃ f : List Ev → Disp, ∀ E : List Ev, decideProc E = f (admissibleFilter admissible E)

/-- Two evidence chains agree on their admissible projection. -/
def AgreeOnAdmissible {Ev : Type u} (admissible : Ev → Bool) (E₁ E₂ : List Ev) : Prop :=
  admissibleFilter admissible E₁ = admissibleFilter admissible E₂

/-- **Theorem 15 (Admissible Projection Invariance Under Excluded-Item Mutation):**
    applying any item-wise mutation `g : Ev → Ev` that fixes every admissible
    item and maps excluded items to excluded items leaves `admissibleFilter`
    identically unchanged. -/
theorem admissibleFilter_invariant_under_excluded_replacement {Ev : Type u}
    (admissible : Ev → Bool) (g : Ev → Ev)
    (hFixAdm : ∀ e : Ev, admissible e = true → g e = e)
    (hKeepExcl : ∀ e : Ev, admissible e = false → admissible (g e) = false)
    (E : List Ev) :
    admissibleFilter admissible (E.map g) = admissibleFilter admissible E := by
  induction E with
  | nil => rfl
  | cons e rest ih =>
    unfold admissibleFilter at *
    simp only [List.map_cons, List.filter_cons]
    cases hA : admissible e with
    | true =>
      have hg : g e = e := hFixAdm e hA
      rw [hg, hA]
      simp [ih]
    | false =>
      have hAg : admissible (g e) = false := hKeepExcl e hA
      rw [hAg]
      exact ih

/-- **Theorem 16 (Admissible Projection Invariance Under Excluded-Item Injection):**
    splicing any batch `X` of excluded/suppressed items anywhere into an
    evidence chain `E₁ ++ E₂` leaves `admissibleFilter` identically unchanged. -/
theorem admissibleFilter_invariant_under_excluded_insertion {Ev : Type u}
    (admissible : Ev → Bool) (E₁ X E₂ : List Ev)
    (hExcl : ∀ e : Ev, e ∈ X → admissible e = false) :
    admissibleFilter admissible (E₁ ++ X ++ E₂) =
      admissibleFilter admissible (E₁ ++ E₂) := by
  have hX : X.filter admissible = [] := by
    induction X with
    | nil => rfl
    | cons x rest ih =>
      simp only [List.filter_cons]
      have hx : admissible x = false := hExcl x (List.Mem.head _)
      rw [hx]
      exact ih (fun e he => hExcl e (List.Mem.tail _ he))
  unfold admissibleFilter
  rw [List.filter_append, List.filter_append, List.filter_append, hX, List.append_nil]

/-- **Theorem 17 (Excluded-Evidence Isolation Invariance):** any decision
    procedure factoring strictly through `admissibleFilter` is identically
    invariant under arbitrary mutations of excluded/suppressed evidence
    (agreement on admissible projection, item-wise excluded replacement, and
    excluded batch injection). -/
theorem excluded_evidence_invariance {Ev : Type u} {Disp : Type w}
    (admissible : Ev → Bool) (decideProc : List Ev → Disp)
    (hFactor : FactorsThroughAdmissible admissible decideProc) :
    (∀ E₁ E₂ : List Ev, AgreeOnAdmissible admissible E₁ E₂ →
      decideProc E₁ = decideProc E₂) ∧
    (∀ (g : Ev → Ev) (E : List Ev),
      (∀ e, admissible e = true → g e = e) →
      (∀ e, admissible e = false → admissible (g e) = false) →
      decideProc (E.map g) = decideProc E) ∧
    (∀ E₁ X E₂ : List Ev,
      (∀ e, e ∈ X → admissible e = false) →
      decideProc (E₁ ++ X ++ E₂) = decideProc (E₁ ++ E₂)) := by
  rcases hFactor with ⟨f, hf⟩
  refine ⟨?_, ?_, ?_⟩
  · intro E₁ E₂ hAgree
    rw [hf E₁, hf E₂, hAgree]
  · intro g E hFix hKeep
    rw [hf (E.map g), hf E,
      admissibleFilter_invariant_under_excluded_replacement admissible g hFix hKeep E]
  · intro E₁ X E₂ hExcl
    rw [hf (E₁ ++ X ++ E₂), hf (E₁ ++ E₂),
      admissibleFilter_invariant_under_excluded_insertion admissible E₁ X E₂ hExcl]

/-- Helper unisolated decision procedure summing signed weights over the raw
    unfiltered evidence chain (reading excluded items alongside admissible ones). -/
def rawEvidenceScore (E : List (Bool × Int)) : Bool :=
  decide ((E.foldl (fun acc item => acc + item.2) 0) > 0)

/-- **Theorem 18 (Unisolated Procedure Leaks Excluded Evidence):** a raw
    evidence procedure that fails `FactorsThroughAdmissible` can flip its
    verdict strictly due to mutating an excluded item while all admissible
    evidence stays identical. -/
theorem unisolated_procedure_leaks_excluded_evidence :
    let admissible : Bool × Int → Bool := fun item => item.1
    let E₁ : List (Bool × Int) := [(true, 1), (false, 0)]
    let E₂ : List (Bool × Int) := [(true, 1), (false, -5)]
    AgreeOnAdmissible admissible E₁ E₂ ∧
    rawEvidenceScore E₁ ≠ rawEvidenceScore E₂ ∧
    ¬ FactorsThroughAdmissible admissible rawEvidenceScore := by
  refine ⟨rfl, by decide, ?_⟩
  intro hFactor
  have hInv :=
    (excluded_evidence_invariance (fun item : Bool × Int => item.1)
      rawEvidenceScore hFactor).1
      [(true, 1), (false, 0)] [(true, 1), (false, -5)] rfl
  have hDiff : rawEvidenceScore [(true, 1), (false, 0)] ≠
      rawEvidenceScore [(true, 1), (false, -5)] := by decide
  exact hDiff hInv

end ExcludedEvidenceIsolation

/-! ## 5. Non-Sovereignty, Phantom-Consensus Refutation, and Situated Human Judge -/

section NonSovereignty

/-- Canonical non-convex two-branch legal fiber `{0, 1} ⊆ ℚ`, representing two
    mutually incompatible admissible doctrinal readings with no doctrinally
    valid intermediate compromise. -/
def TwoBranchFiber : Set ℚ :=
  { x : ℚ | x = 0 ∨ x = 1 }

/-- **Theorem 19 (Phantom-Consensus Refutation of Prior Averaging):** for ANY
    strictly interior Bayesian/convex prior weight `w ∈ (0, 1)`, averaging the
    two admissible extreme doctrinal readings `0, 1 ∈ TwoBranchFiber` yields a
    phantom consensus `w * 1 + (1 - w) * 0` strictly OUTSIDE `TwoBranchFiber`;
    in particular, uniform averaging yields `1 / 2 ∉ TwoBranchFiber`. -/
theorem prior_averaging_phantom_consensus :
    ((0 : ℚ) ∈ TwoBranchFiber ∧ (1 : ℚ) ∈ TwoBranchFiber) ∧
    (∀ w : ℚ, 0 < w → w < 1 →
      (w * 1 + (1 - w) * 0) ∉ TwoBranchFiber) ∧
    ((1 / 2 : ℚ) ∉ TwoBranchFiber) := by
  refine ⟨⟨Or.inl rfl, Or.inr rfl⟩, ?_, ?_⟩
  · intro w hPos hLt hMem
    have hVal : w * 1 + (1 - w) * 0 = w := by ring
    rw [hVal] at hMem
    rcases hMem with h0 | h1
    · linarith
    · linarith
  · intro hMem
    rcases hMem with h0 | h1
    · norm_num at h0
    · norm_num at h1

/-- **Theorem 20 (General Non-Convex Interpolation Exclusion):** for any two
    distinct extreme doctrinal positions `a < b` in `ℚ`, every strict convex
    interpolant `(1 - w) * a + w * b` (`0 < w < 1`) lies strictly outside the
    discrete branch fiber `{a, b}`. -/
theorem nonconvex_fiber_excludes_all_strict_interpolants (a b w : ℚ)
    (hLt : a < b) (hPos : 0 < w) (hOne : w < 1) :
    ((1 - w) * a + w * b) ∉ ({ x : ℚ | x = a ∨ x = b } : Set ℚ) := by
  intro hMem
  have hDiff : 0 < b - a := sub_pos.mpr hLt
  have hGtA : a < (1 - w) * a + w * b := by
    have hProd : 0 < w * (b - a) := mul_pos hPos hDiff
    linarith
  have hLtB : (1 - w) * a + w * b < b := by
    have hProd : 0 < (1 - w) * (b - a) := mul_pos (sub_pos.mpr hOne) hDiff
    linarith
  rcases hMem with hA | hB
  · linarith
  · linarith

/-- **Theorem 21 (Plural Fiber Binding Resolution Requires Authorized Human
    Judge in Register `O`):** whenever an `AdjudicationProposal` clears
    `SituatedJudgeGate` as a binding resolution (`IsBindingVerdict p`) of a
    strictly underdetermined plural interpretation fiber over Register-`M`
    evidence, the fiber is provably non-singleton (`¬ SingletonFiber S E`),
    the formal evidence remains distinct from Register `O`, the proposal MUST
    carry non-`C` provenance and authorized `humanSituatedJudge` standing (never
    `aiProposalEngine`), and any Register-`O` closure claim governed by
    `ThreeRegisterFirewall` must preserve `kernelClosed = false`. -/
theorem plural_fiber_requires_human_judge
    {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev)
    (hRegM : E.register = EpistemicRegister.M)
    (hPlural : Underdetermined S E)
    (p : AdjudicationProposal)
    (hBind : IsBindingVerdict p)
    (claims : List KernelClosureClaim)
    (hFw : ThreeRegisterFirewall claims)
    (c : KernelClosureClaim) (hcMem : c ∈ claims)
    (hcRegO : c.register = EpistemicRegister.O) :
    ¬ SingletonFiber S E ∧
    E.register ≠ c.register ∧
    p.provenance.grade ≠ Grade.C ∧
    p.standing.role = StandingRole.humanSituatedJudge ∧
    p.standing.hasBindingAuthority = true ∧
    p.standing.role ≠ StandingRole.aiProposalEngine ∧
    c.kernelClosed = false := by
  have hNotSing : ¬ SingletonFiber S E := fun hSing =>
    (singleton_fiber_unanimous_disposition S E hSing).2 hPlural
  have hRegDiff : E.register ≠ c.register := by
    rw [hRegM, hcRegO]
    decide
  have hCore := binding_verdict_requires_human_judge p hBind
  refine ⟨hNotSing, hRegDiff, hCore.1, hCore.2.1, hCore.2.2, ?_, hFw c hcMem hcRegO⟩
  intro hAI
  rw [hCore.2.1] at hAI
  exact StandingRole.noConfusion hAI

/-- Bundled proposal issued by an automated engine that selects an admissible
    doctrinal reading inside the formal interpretation fiber `I(E)`. -/
structure AutomatedFiberProposal {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev) where
  reading : R
  admissible_witness : reading ∈ InterpretationFiber S E
  proposal : AdjudicationProposal
  is_ai_engine : proposal.standing.role = StandingRole.aiProposalEngine

/-- **Theorem 22 (Open-Language Non-Sovereignty of Automated Fiber Proposals):**
    even when an automated AI proposal engine selects a genuinely admissible
    doctrinal reading `r ∈ I(E)` over Register-`M` evidence, `SituatedJudgeGate`
    strictly clamps its proposal to `DispositionAuthority.advisoryOnly`
    (`¬ IsBindingVerdict`), preserving Register-`O` judicial sovereignty. -/
theorem open_language_non_sovereignty
    {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev)
    (ap : AutomatedFiberProposal S E) :
    ap.reading ∈ InterpretationFiber S E ∧
    SituatedJudgeGate ap.proposal = DispositionAuthority.advisoryOnly ∧
    ¬ IsBindingVerdict ap.proposal := by
  have hNotBind : ¬ IsBindingVerdict ap.proposal :=
    ai_engine_never_binding ap.proposal ap.is_ai_engine
  refine ⟨ap.admissible_witness, ?_, hNotBind⟩
  cases hGate : SituatedJudgeGate ap.proposal with
  | advisoryOnly => rfl
  | bindingVerdict => exact False.elim (hNotBind hGate)

end NonSovereignty

/-! ## 6. General Finite Statutory Trees and Exact Relative Cohomology Dimension Scaling -/

section GeneralPinnedTrees

/-- A finite rooted statutory tree on `n + 1` vertices indexed by `Fin (n + 1)`
    with root `0` and `n` oriented edges `(parent i.succ → i.succ)` satisfying
    the topological order condition `(parent i.succ).val < i.succ.val`. -/
structure RootedTree (n : Nat) where
  parent : Fin (n + 1) → Fin (n + 1)
  parent_lt : ∀ i : Fin n, (parent i.succ).val < i.succ.val

/-- Unpinned global section condition on a general finite rooted tree `T`
    taking values in an arbitrary additive commutative group `A`. -/
def GeneralTreeGlobalSection {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (ω : Fin n → A) (x : Fin (n + 1) → A) : Prop :=
  ∀ i : Fin n, x i.succ - x (T.parent i.succ) = ω i

/-- Boundary-pinned section condition on a general finite rooted tree `T`
    fixing `x p = pin p` for every pinned vertex `p ∈ P`. -/
def GeneralTreePinnedSection {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (P : Finset (Fin (n + 1))) (pin : Fin (n + 1) → A)
    (ω : Fin n → A) (x : Fin (n + 1) → A) : Prop :=
  GeneralTreeGlobalSection T ω x ∧ ∀ p ∈ P, x p = pin p

private def pathOffsetAux {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (ω : Fin n → A) : (k : Nat) → (hk : k < n + 1) → A
  | 0, _ => 0
  | k + 1, hk =>
    have hlt : k < n := Nat.lt_of_succ_lt_succ hk
    let p := T.parent ⟨k + 1, hk⟩
    have hp : p.val < k + 1 := T.parent_lt ⟨k, hlt⟩
    pathOffsetAux T ω p.val (Nat.lt_trans hp hk) + ω ⟨k, hlt⟩
termination_by k => k

/-- Cumulative oriented edge-offset integral from the root `0` to vertex `v`
    along the unique tree path in `T`. -/
def pathOffset {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (ω : Fin n → A) (v : Fin (n + 1)) : A :=
  pathOffsetAux T ω v.val v.isLt

private theorem pathOffset_zero {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (ω : Fin n → A) :
    pathOffset T ω 0 = 0 := by
  unfold pathOffset
  simp [pathOffsetAux]

private theorem pathOffset_succ {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (ω : Fin n → A) (i : Fin n) :
    pathOffset T ω i.succ = pathOffset T ω (T.parent i.succ) + ω i := by
  unfold pathOffset
  have hEq : i.succ = ⟨i.val + 1, Nat.succ_lt_succ i.isLt⟩ := by
    ext
    simp
  rw [hEq]
  simp [pathOffsetAux]

private theorem section_eq_root_add_pathOffset {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (ω : Fin n → A) (x : Fin (n + 1) → A)
    (hx : GeneralTreeGlobalSection T ω x) :
    ∀ v : Fin (n + 1), x v = x 0 + pathOffset T ω v := by
  intro v
  rcases v with ⟨k, hk⟩
  induction k using Nat.strong_induction_on with
  | _ k ih =>
    cases k with
    | zero =>
      have h0 : (⟨0, hk⟩ : Fin (n + 1)) = 0 := rfl
      rw [h0, pathOffset_zero, add_zero]
    | succ m =>
      have hm : m < n := Nat.lt_of_succ_lt_succ hk
      let i : Fin n := ⟨m, hm⟩
      have hi : (⟨m + 1, hk⟩ : Fin (n + 1)) = i.succ := by
        ext
        simp [i]
      rw [hi]
      have hpLt : (T.parent i.succ).val < m + 1 := T.parent_lt i
      have hPar := ih (T.parent i.succ).val hpLt (T.parent i.succ).isLt
      have hEdge : x i.succ - x (T.parent i.succ) = ω i := hx i
      have hStep : x i.succ = x (T.parent i.succ) + ω i := by
        calc
          x i.succ = (x i.succ - x (T.parent i.succ)) + x (T.parent i.succ) :=
            (sub_add_cancel _ _).symm
          _ = ω i + x (T.parent i.succ) := by rw [hEdge]
          _ = x (T.parent i.succ) + ω i := add_comm _ _
      rw [hStep, hPar, pathOffset_succ, add_assoc]

/-- Exact relative obstruction class at pinned vertex `p` relative to the pinned root `0`. -/
def generalTreeRelativeObstruction {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (pin : Fin (n + 1) → A) (ω : Fin n → A) (p : Fin (n + 1)) : A :=
  (pin p - pin 0) - pathOffset T ω p

/-- **Theorem 23 (Universal Vanishing of Unpinned Tree Cohomology `H¹(T; A) = 0`):**
    on ANY finite rooted statutory tree `T` of arbitrary size `n + 1` and over ANY
    additive commutative group `A`, every edge 1-cochain `ω` admits a UNIQUE
    unpinned global section `x` with prescribed root value `x 0 = x₀`. -/
theorem general_tree_unpinned_h1_vanishes {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (ω : Fin n → A) (x₀ : A) :
    (∃ x : Fin (n + 1) → A, GeneralTreeGlobalSection T ω x ∧ x 0 = x₀) ∧
    (∀ x y : Fin (n + 1) → A,
      GeneralTreeGlobalSection T ω x → x 0 = x₀ →
      GeneralTreeGlobalSection T ω y → y 0 = x₀ → x = y) := by
  constructor
  · refine ⟨fun v => x₀ + pathOffset T ω v, ?_, ?_⟩
    · intro i
      dsimp only
      rw [pathOffset_succ, ← add_assoc, add_sub_cancel_left]
    · dsimp only
      rw [pathOffset_zero, add_zero]
  · intro x y hx hx0 hy hy0
    funext v
    rw [section_eq_root_add_pathOffset T ω x hx v,
      section_eq_root_add_pathOffset T ω y hy v, hx0, hy0]

/-- **Theorem 24 (Exact Relative Obstruction Criterion on General Finite Pinned Trees):**
    for any finite rooted tree `T` and any pinned boundary set `P` containing the
    root `0 ∈ P`, a pinned global section exists IF AND ONLY IF every relative
    obstruction class `(pin p - pin 0) - pathOffset T ω p` vanishes on `P`. -/
theorem general_tree_pinned_section_iff_path_obstruction {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (P : Finset (Fin (n + 1))) (h0 : (0 : Fin (n + 1)) ∈ P)
    (pin : Fin (n + 1) → A) (ω : Fin n → A) :
    (∃ x : Fin (n + 1) → A, GeneralTreePinnedSection T P pin ω x) ↔
      ∀ p ∈ P, generalTreeRelativeObstruction T pin ω p = 0 := by
  constructor
  · rintro ⟨x, hxGlob, hxPin⟩ p hp
    have hx0 : x 0 = pin 0 := hxPin 0 h0
    have hxp : x p = pin p := hxPin p hp
    have hEq := section_eq_root_add_pathOffset T ω x hxGlob p
    rw [hx0, hxp] at hEq
    unfold generalTreeRelativeObstruction
    have hDiff : pin p - pin 0 = pathOffset T ω p := by
      rw [hEq, add_sub_cancel_left]
    exact sub_eq_zero.mpr hDiff
  · intro hObs
    refine ⟨fun v => pin 0 + pathOffset T ω v, ?_, ?_⟩
    · intro i
      dsimp only
      rw [pathOffset_succ, ← add_assoc, add_sub_cancel_left]
    · intro p hp
      dsimp only
      have hZero : (pin p - pin 0) - pathOffset T ω p = 0 := hObs p hp
      have hPath : pathOffset T ω p = pin p - pin 0 := (sub_eq_zero.mp hZero).symm
      rw [hPath, add_sub_cancel]

/-- **Theorem 25 (Inconsistent Boundary Pins Force Nonzero Relative Obstruction):**
    whenever a pinned boundary set `P` on a finite statutory tree `T` contains at
    least two boundary nodes `p₁, p₂ ∈ P` whose pinned difference disagrees with
    the cumulative tree-path offset difference, an unpinned global section STILL
    exists (`H¹(T) = 0`), YET no pinned global section exists and at least one
    relative obstruction class in `H¹(T, P; A)` is strictly nonzero. -/
theorem general_tree_inconsistent_pins_force_obstruction {n : Nat} {A : Type u} [AddCommGroup A]
    (T : RootedTree n) (P : Finset (Fin (n + 1))) (h0 : (0 : Fin (n + 1)) ∈ P)
    (pin : Fin (n + 1) → A) (ω : Fin n → A)
    (p₁ p₂ : Fin (n + 1)) (hp₁ : p₁ ∈ P) (hp₂ : p₂ ∈ P)
    (hConflict : pin p₂ - pin p₁ ≠ pathOffset T ω p₂ - pathOffset T ω p₁) :
    (∃ x : Fin (n + 1) → A, GeneralTreeGlobalSection T ω x) ∧
    (¬ ∃ x : Fin (n + 1) → A, GeneralTreePinnedSection T P pin ω x) ∧
    (∃ p ∈ P, generalTreeRelativeObstruction T pin ω p ≠ 0) := by
  have hUnpinned : ∃ x : Fin (n + 1) → A, GeneralTreeGlobalSection T ω x := by
    rcases (general_tree_unpinned_h1_vanishes T ω (pin 0)).1 with ⟨x, hx, _⟩
    exact ⟨x, hx⟩
  have hNoPinned : ¬ ∃ x : Fin (n + 1) → A, GeneralTreePinnedSection T P pin ω x := by
    intro hEx
    have hAllZero := (general_tree_pinned_section_iff_path_obstruction T P h0 pin ω).mp hEx
    have h1 : pin p₁ - pin 0 = pathOffset T ω p₁ := sub_eq_zero.mp (hAllZero p₁ hp₁)
    have h2 : pin p₂ - pin 0 = pathOffset T ω p₂ := sub_eq_zero.mp (hAllZero p₂ hp₂)
    apply hConflict
    calc
      pin p₂ - pin p₁ = (pin p₂ - pin 0) - (pin p₁ - pin 0) := by abel
      _ = pathOffset T ω p₂ - pathOffset T ω p₁ := by rw [h1, h2]
  have hWitness : ∃ p ∈ P, generalTreeRelativeObstruction T pin ω p ≠ 0 := by
    by_contra hNone
    push Not at hNone
    exact hNoPinned ((general_tree_pinned_section_iff_path_obstruction T P h0 pin ω).mpr hNone)
  exact ⟨hUnpinned, hNoPinned, hWitness⟩

private theorem pathOffset_add {n d : Nat}
    (T : RootedTree n) (ω₁ ω₂ : Fin n → (Fin d → ℚ)) (v : Fin (n + 1)) :
    pathOffset T (ω₁ + ω₂) v = pathOffset T ω₁ v + pathOffset T ω₂ v := by
  rcases v with ⟨k, hk⟩
  induction k using Nat.strong_induction_on with
  | _ k ih =>
    cases k with
    | zero =>
      have h0 : (⟨0, hk⟩ : Fin (n + 1)) = 0 := rfl
      rw [h0, pathOffset_zero, pathOffset_zero, pathOffset_zero, add_zero]
    | succ m =>
      have hm : m < n := Nat.lt_of_succ_lt_succ hk
      let i : Fin n := ⟨m, hm⟩
      have hi : (⟨m + 1, hk⟩ : Fin (n + 1)) = i.succ := by ext; simp [i]
      rw [hi, pathOffset_succ, pathOffset_succ, pathOffset_succ]
      have hPar := ih (T.parent i.succ).val (T.parent_lt i) (T.parent i.succ).isLt
      change pathOffset T (ω₁ + ω₂) (T.parent i.succ) + (ω₁ i + ω₂ i) =
        (pathOffset T ω₁ (T.parent i.succ) + ω₁ i) +
        (pathOffset T ω₂ (T.parent i.succ) + ω₂ i)
      rw [hPar]
      abel

private theorem pathOffset_smul {n d : Nat}
    (T : RootedTree n) (c : ℚ) (ω : Fin n → (Fin d → ℚ)) (v : Fin (n + 1)) :
    pathOffset T (c • ω) v = c • pathOffset T ω v := by
  rcases v with ⟨k, hk⟩
  induction k using Nat.strong_induction_on with
  | _ k ih =>
    cases k with
    | zero =>
      have h0 : (⟨0, hk⟩ : Fin (n + 1)) = 0 := rfl
      rw [h0, pathOffset_zero, pathOffset_zero, smul_zero]
    | succ m =>
      have hm : m < n := Nat.lt_of_succ_lt_succ hk
      let i : Fin n := ⟨m, hm⟩
      have hi : (⟨m + 1, hk⟩ : Fin (n + 1)) = i.succ := by ext; simp [i]
      rw [hi, pathOffset_succ, pathOffset_succ]
      have hPar := ih (T.parent i.succ).val (T.parent_lt i) (T.parent i.succ).isLt
      change pathOffset T (c • ω) (T.parent i.succ) + c • ω i =
        c • (pathOffset T ω (T.parent i.succ) + ω i)
      rw [hPar, smul_add]

/-- Zero-extension of a free-vertex 0-cochain (supported on `V \ P`) to all vertices `V`. -/
def extendFreeCochain {n d : Nat} (P : Finset (Fin (n + 1)))
    (x : { v : Fin (n + 1) // v ∉ P } → (Fin d → ℚ)) (v : Fin (n + 1)) : Fin d → ℚ :=
  if h : v ∈ P then 0 else x ⟨v, h⟩

/-- Relative cellular coboundary operator `δ_rel : C⁰(T, P; ℚ^d) →ₗ[ℚ] C¹(T; ℚ^d)`. -/
def relativeTreeCoboundary {n d : Nat} (T : RootedTree n) (P : Finset (Fin (n + 1))) :
    ({ v : Fin (n + 1) // v ∉ P } → (Fin d → ℚ)) →ₗ[ℚ] (Fin n → (Fin d → ℚ)) where
  toFun x i := extendFreeCochain P x i.succ - extendFreeCochain P x (T.parent i.succ)
  map_add' x y := by
    funext i j
    simp only [Pi.add_apply, Pi.sub_apply, extendFreeCochain]
    split_ifs <;> simp only [Pi.add_apply, Pi.zero_apply] <;> ring
  map_smul' c x := by
    funext i j
    simp only [Pi.smul_apply, Pi.sub_apply, RingHom.id_apply, smul_eq_mul, extendFreeCochain]
    split_ifs <;> simp only [Pi.smul_apply, Pi.zero_apply, smul_eq_mul] <;> ring

/-- Relative first cellular sheaf cohomology vector space
    `H¹(T, P; ℚ^d) = C¹(T; ℚ^d) / im(δ_rel)` with constant rank-`d` stalks `ℚ^d`. -/
abbrev RelativeTreeH1 {n : Nat} (T : RootedTree n) (P : Finset (Fin (n + 1))) (d : Nat) :=
  (Fin n → (Fin d → ℚ)) ⧸ LinearMap.range (relativeTreeCoboundary (d := d) T P)

/-- Relative obstruction evaluation map sending a 1-cochain `ω` to its path integrals
    at all non-root pinned boundary vertices `P \ {0}`. -/
def relativeTreeObstructionMap {n d : Nat} (T : RootedTree n) (P : Finset (Fin (n + 1))) :
    (Fin n → (Fin d → ℚ)) →ₗ[ℚ] ({ p : Fin (n + 1) // p ∈ P.erase 0 } → (Fin d → ℚ)) where
  toFun ω p := pathOffset T ω p.1
  map_add' ω₁ ω₂ := by
    funext p
    exact pathOffset_add T ω₁ ω₂ p.1
  map_smul' c ω := by
    funext p
    exact pathOffset_smul T c ω p.1

/-- **Theorem 26 (Exact Relative Sheaf Cohomology Dimension Formula on General Finite Trees):**
    for ANY finite rooted statutory tree `T` on `n + 1` vertices, ANY constant stalk
    rank `d`, and ANY pinned boundary subset `P` containing the root (`0 ∈ P`,
    hence `|P| ≥ 1`), the relative first cellular sheaf cohomology space satisfies
    `dim_ℚ H¹(T, P; ℚ^d) = (|P| - 1) · d`. -/
theorem general_tree_relative_h1_dimension_formula {n d : Nat}
    (T : RootedTree n) (P : Finset (Fin (n + 1))) (h0 : (0 : Fin (n + 1)) ∈ P) :
    Module.finrank ℚ (RelativeTreeH1 T P d) = (P.card - 1) * d := by
  let Φ := relativeTreeObstructionMap (d := d) T P
  have hKerEq : LinearMap.range (relativeTreeCoboundary (d := d) T P) = LinearMap.ker Φ := by
    ext ω
    simp only [LinearMap.mem_range, LinearMap.mem_ker]
    constructor
    · rintro ⟨x, rfl⟩
      funext ⟨p, hp⟩
      have hpP : p ∈ P := Finset.mem_of_mem_erase hp
      have hGlob : GeneralTreeGlobalSection T (relativeTreeCoboundary T P x)
          (extendFreeCochain P x) := fun i => rfl
      have hEq := section_eq_root_add_pathOffset T (relativeTreeCoboundary T P x)
        (extendFreeCochain P x) hGlob p
      have hRoot0 : extendFreeCochain P x 0 = 0 := by
        simp [extendFreeCochain, h0]
      have hPin0 : extendFreeCochain P x p = 0 := by
        simp [extendFreeCochain, hpP]
      rw [hRoot0, zero_add, hPin0] at hEq
      exact hEq.symm
    · intro hPhiZero
      let x : { v : Fin (n + 1) // v ∉ P } → (Fin d → ℚ) := fun v => pathOffset T ω v.1
      refine ⟨x, ?_⟩
      have hExt : ∀ v : Fin (n + 1), extendFreeCochain P x v = pathOffset T ω v := by
        intro v
        by_cases hv : v ∈ P
        · simp only [extendFreeCochain, hv, ↓reduceDIte]
          by_cases hv0 : v = 0
          · subst hv0
            exact (pathOffset_zero T ω).symm
          · have hvErase : v ∈ P.erase 0 := Finset.mem_erase.mpr ⟨hv0, hv⟩
            have hAt := congrArg (fun f => f ⟨v, hvErase⟩) hPhiZero
            exact hAt.symm
        · simp only [extendFreeCochain, hv, ↓reduceDIte, x]
      funext i
      change extendFreeCochain P x i.succ - extendFreeCochain P x (T.parent i.succ) = ω i
      rw [hExt i.succ, hExt (T.parent i.succ), pathOffset_succ, add_sub_cancel_left]
  have hSurj : Function.Surjective Φ := by
    intro g
    let y : Fin (n + 1) → (Fin d → ℚ) :=
      fun v => if h : v ∈ P.erase 0 then g ⟨v, h⟩ else 0
    let ω : Fin n → (Fin d → ℚ) := fun i => y i.succ - y (T.parent i.succ)
    refine ⟨ω, ?_⟩
    have hGlob : GeneralTreeGlobalSection T ω y := fun i => rfl
    have hy0 : y 0 = 0 := by
      simp [y]
    funext ⟨p, hp⟩
    have hEq := section_eq_root_add_pathOffset T ω y hGlob p
    rw [hy0, zero_add] at hEq
    change pathOffset T ω p = g ⟨p, hp⟩
    rw [← hEq]
    dsimp only [y]
    simp only [hp, ↓reduceDIte]
  let e1 : RelativeTreeH1 T P d ≃ₗ[ℚ] ((Fin n → (Fin d → ℚ)) ⧸ LinearMap.ker Φ) :=
    Submodule.quotEquivOfEq _ _ hKerEq
  let e2 : ((Fin n → (Fin d → ℚ)) ⧸ LinearMap.ker Φ) ≃ₗ[ℚ]
      ({ p : Fin (n + 1) // p ∈ P.erase 0 } → (Fin d → ℚ)) :=
    LinearMap.quotKerEquivOfSurjective Φ hSurj
  have hRank := (e1.trans e2).finrank_eq
  rw [hRank, Module.finrank_pi_fintype]
  simp only [Finset.sum_const, Finset.card_univ, Fintype.card_coe, smul_eq_mul]
  rw [Finset.card_erase_of_mem h0, Module.finrank_pi, Fintype.card_fin]

end GeneralPinnedTrees

/-! ## 7. Multi-Branch Non-Convex Phantom-Consensus Impossibility and Monotone Factual Narrowing -/

section NonConvexFibersAndNarrowing

/-- **Theorem 27 (Disjunctive Non-Convex Fiber Excludes Every Convex Bridge in the Gap):**
    let `I₁, I₂ ⊆ ℚ` be two separated doctrinal branches bounded by `u₁ < l₂`
    (`∀ x ∈ I₁, x ≤ u₁` and `∀ y ∈ I₂, l₂ ≤ y`). Then:
    (1) ANY finite Bayesian posterior mean `μ = ∑ wᵢ rᵢ` falling inside the open gap
    `(u₁, l₂)` lands strictly OUTSIDE `I₁ ∪ I₂` (phantom consensus unsupported by any
    doctrinal branch); and
    (2) for EVERY pair of cross-branch admissible readings `x ∈ I₁` and `y ∈ I₂`,
    there exists a strictly interior convex weight `w ∈ (0, 1)` placing the weighted
    average `(1 - w) * x + w * y` strictly inside `(u₁, l₂)` and hence outside `I₁ ∪ I₂`. -/
theorem disjunctive_nonconvex_fiber_excludes_convex_bridge
    (I₁ I₂ : Set ℚ) (u₁ l₂ : ℚ) (hGap : u₁ < l₂)
    (hB₁ : ∀ x ∈ I₁, x ≤ u₁) (hB₂ : ∀ y ∈ I₂, l₂ ≤ y) :
    (∀ {k : Nat} (w r : Fin k → ℚ),
      u₁ < (∑ i : Fin k, w i * r i) → (∑ i : Fin k, w i * r i) < l₂ →
      (∑ i : Fin k, w i * r i) ∉ (I₁ ∪ I₂)) ∧
    (∀ x ∈ I₁, ∀ y ∈ I₂,
      ∃ w : ℚ, 0 < w ∧ w < 1 ∧
        ((1 - w) * x + w * y) ∉ (I₁ ∪ I₂)) := by
  constructor
  · intro k w r hGt hLt hMem
    rcases hMem with h1 | h2
    · have := hB₁ _ h1
      linarith
    · have := hB₂ _ h2
      linarith
  · intro x hx y hy
    have hxu : x ≤ u₁ := hB₁ x hx
    have hly : l₂ ≤ y := hB₂ y hy
    have hxy : 0 < y - x := by linarith
    let m : ℚ := (u₁ + l₂) / 2
    let w : ℚ := (m - x) / (y - x)
    have hmu : u₁ < m := by
      dsimp [m]
      linarith
    have hml : m < l₂ := by
      dsimp [m]
      linarith
    have hwPos : 0 < w := by
      dsimp [w]
      exact div_pos (by linarith) hxy
    have hwLt1 : w < 1 := by
      dsimp [w]
      rw [div_lt_one hxy]
      linarith
    have hVal : (1 - w) * x + w * y = m := by
      have hNe : y - x ≠ 0 := ne_of_gt hxy
      dsimp [w]
      field_simp [hNe]
      ring
    refine ⟨w, hwPos, hwLt1, ?_⟩
    rw [hVal]
    intro hMem
    rcases hMem with h1 | h2
    · have := hB₁ m h1
      linarith
    · have := hB₂ m h2
      linarith

/-- Iteratively narrowed interpretation fiber after imposing a finite list of
    admissible factual query predicates `qs`. -/
def narrowedFiber {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev)
    (qs : List (R → Prop)) : Set R :=
  { r : R | r ∈ InterpretationFiber S E ∧ ∀ q ∈ qs, q r }

/-- **Theorem 28 (Monotone Factual Narrowing Preserves 100% Legal Validity):**
    sequentially enforcing admissible factual query predicates shrinks the
    interpretation fiber monotonically (`narrowedFiber (q :: qs) ⊆ narrowedFiber qs ⊆ I(E)`),
    preserves 100% legal validity relative to `I(E)`, preserves non-emptiness whenever
    a ground-truth reading `r* ∈ I(E)` satisfies all queries, and preserves unanimity. -/
theorem monotone_factual_narrowing_preserves_fiber_validity
    {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev)
    (q : R → Prop) (qs : List (R → Prop)) :
    narrowedFiber S E (q :: qs) ⊆ narrowedFiber S E qs ∧
    narrowedFiber S E qs ⊆ InterpretationFiber S E ∧
    (∀ rStar : R, rStar ∈ InterpretationFiber S E → (∀ p ∈ qs, p rStar) →
      rStar ∈ narrowedFiber S E qs) ∧
    ((∀ r₁ r₂, r₁ ∈ narrowedFiber S E qs → r₂ ∈ narrowedFiber S E qs →
        S.disposition r₁ E = S.disposition r₂ E) →
      ∀ r₁ r₂, r₁ ∈ narrowedFiber S E (q :: qs) → r₂ ∈ narrowedFiber S E (q :: qs) →
        S.disposition r₁ E = S.disposition r₂ E) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro r hr
    exact ⟨hr.1, fun p hp => hr.2 p (List.Mem.tail q hp)⟩
  · intro r hr
    exact hr.1
  · intro rStar hAdm hAll
    exact ⟨hAdm, hAll⟩
  · intro hUnan r₁ r₂ h1 h2
    exact hUnan r₁ r₂
      ⟨h1.1, fun p hp => h1.2 p (List.Mem.tail q hp)⟩
      ⟨h2.1, fun p hp => h2.2 p (List.Mem.tail q hp)⟩

end NonConvexFibersAndNarrowing

/-! ## 8. Multi-Hop Transitive Evidentiary Taint Isolation and Normative Residual Persistence -/

section TransitiveTaintAndNormativeResidual

/-- Arbitrary-depth evidentiary derivation relation `DerivedFrom deps a b` holding
    whenever evidence node `b` derives (in zero or more directed dependency hops)
    from upstream evidence node `a`. -/
inductive DerivedFrom {V : Type u} (deps : V → List V) : V → V → Prop where
  | refl (v : V) : DerivedFrom deps v v
  | step {a b c : V} : b ∈ deps c → DerivedFrom deps a b → DerivedFrom deps a c

/-- Fruit-of-the-poisonous-tree transitive taint predicate: a node `v` is tainted
    iff it is directly excluded or derives from a tainted parent dependency. -/
inductive TransitiveTaint {V : Type u} (deps : V → List V) (excluded : V → Prop) : V → Prop where
  | direct {v : V} : excluded v → TransitiveTaint deps excluded v
  | derived {u v : V} : u ∈ deps v → TransitiveTaint deps excluded u →
      TransitiveTaint deps excluded v

/-- **Theorem 29 (Exact Transitive Taint Closure Under Arbitrary Derivation Chains):**
    an evidence node `v` is transitively tainted IF AND ONLY IF there exists a
    directly excluded ancestor `a` with an arbitrary-depth derivation chain
    `DerivedFrom deps a v` reaching `v`. -/
theorem transitive_taint_closed_under_derivation {V : Type u}
    (deps : V → List V) (excluded : V → Prop) (v : V) :
    TransitiveTaint deps excluded v ↔
      ∃ a : V, excluded a ∧ DerivedFrom deps a v := by
  constructor
  · intro hTaint
    induction hTaint with
    | direct hExcl =>
      exact ⟨_, hExcl, DerivedFrom.refl _⟩
    | derived hMem _ ih =>
      rcases ih with ⟨a, hExcl, hDer⟩
      exact ⟨a, hExcl, DerivedFrom.step hMem hDer⟩
  · rintro ⟨a, hExcl, hDer⟩
    induction hDer with
    | refl =>
      exact TransitiveTaint.direct hExcl
    | step hMem _ ih =>
      exact TransitiveTaint.derived hMem ih

/-- Clean untainted payload projection retaining solely nodes marked untainted
    (`tainted v = false`). -/
def cleanEvidentiaryRecords {V : Type u} {Val : Type v}
    (tainted : V → Bool) (nodes : List V) (val : V → Val) : List (V × Val) :=
  (nodes.filter (fun v => !tainted v)).map (fun v => (v, val v))

/-- Predicate stating that a decision procedure over node payloads factors strictly
    through `cleanEvidentiaryRecords`. -/
def FactorsThroughCleanRecords {V : Type u} {Val : Type v} {Disp : Type w}
    (tainted : V → Bool) (nodes : List V) (decideProc : (V → Val) → Disp) : Prop :=
  ∃ f : List (V × Val) → Disp, ∀ val : V → Val,
    decideProc val = f (cleanEvidentiaryRecords tainted nodes val)

/-- **Theorem 30 (Exact Multi-Hop Transitive Taint Non-Interference Invariance):**
    for ANY sound transitive taint oracle (`TransitiveTaint deps excluded v → tainted v = true`),
    any two payload assignments `val₁, val₂` agreeing on untainted nodes produce the
    EXACT same clean projection and the EXACT same output under every
    `FactorsThroughCleanRecords` decision procedure, guaranteeing ZERO counterfactual
    leakage across arbitrary-depth fruit-of-the-poisonous-tree derivation chains. -/
theorem transitive_taint_filter_invariance {V : Type u} {Val : Type v} {Disp : Type w}
    (deps : V → List V) (excluded : V → Prop) (tainted : V → Bool)
    (hSound : ∀ v : V, TransitiveTaint deps excluded v → tainted v = true)
    (nodes : List V) (decideProc : (V → Val) → Disp)
    (hFactor : FactorsThroughCleanRecords tainted nodes decideProc)
    (val₁ val₂ : V → Val)
    (hAgreeClean : ∀ v : V, tainted v = false → val₁ v = val₂ v) :
    (∀ a b : V, excluded a → DerivedFrom deps a b → tainted b = true) ∧
    cleanEvidentiaryRecords tainted nodes val₁ = cleanEvidentiaryRecords tainted nodes val₂ ∧
    decideProc val₁ = decideProc val₂ := by
  have hStrip : ∀ a b : V, excluded a → DerivedFrom deps a b → tainted b = true := by
    intro a b hExcl hDer
    exact hSound b ((transitive_taint_closed_under_derivation deps excluded b).mpr ⟨a, hExcl, hDer⟩)
  have hCleanEq : cleanEvidentiaryRecords tainted nodes val₁ =
      cleanEvidentiaryRecords tainted nodes val₂ := by
    unfold cleanEvidentiaryRecords
    apply List.map_congr_left
    intro v hv
    have hvFilt : (!tainted v) = true := (List.mem_filter.mp hv).2
    have hvFalse : tainted v = false := by
      cases h : tainted v <;> simp [h] at hvFilt ⊢
    rw [hAgreeClean v hvFalse]
  rcases hFactor with ⟨f, hf⟩
  refine ⟨hStrip, hCleanEq, ?_⟩
  rw [hf val₁, hf val₂, hCleanEq]

private def threeHopDeps : Fin 3 → List (Fin 3)
  | 0 => []
  | 1 => [0]
  | 2 => [1]

private def threeHopExcluded : Fin 3 → Prop := fun v => v = 0

private def threeHopShallowFlag : Fin 3 → Bool
  | 0 => true
  | 1 => false
  | 2 => false

private def threeHopTransitiveFlag : Fin 3 → Bool
  | 0 => true
  | 1 => true
  | 2 => true

private def sumCleanRecords (recs : List (Fin 3 × Int)) : Bool :=
  decide ((recs.foldl (fun acc item => acc + item.2) 0) > 0)

/-- **Theorem 31 (Shallow One-Hop Exclusion Leaks Transitive Fruit Whereas Transitive
    Taint Filtering Blocks Leakage Completely):** on a 2-hop evidentiary chain
    `0 → 1 → 2` where node `0` is excluded, nodes `1` and `2` are provably transitively
    tainted; mutating the 2-hop derived premise at node `2` flips the verdict of a
    shallow 1-hop exclusion filter while leaving the transitive taint filter
    identically invariant. -/
theorem shallow_filter_leaks_transitive_fruit :
    let nodes : List (Fin 3) := [0, 1, 2]
    let val₁ : Fin 3 → Int := ![0, 1, 0]
    let val₂ : Fin 3 → Int := ![0, 1, -5]
    TransitiveTaint threeHopDeps threeHopExcluded 2 ∧
    sumCleanRecords (cleanEvidentiaryRecords threeHopShallowFlag nodes val₁) ≠
      sumCleanRecords (cleanEvidentiaryRecords threeHopShallowFlag nodes val₂) ∧
    sumCleanRecords (cleanEvidentiaryRecords threeHopTransitiveFlag nodes val₁) =
      sumCleanRecords (cleanEvidentiaryRecords threeHopTransitiveFlag nodes val₂) := by
  have hT0 : TransitiveTaint threeHopDeps threeHopExcluded 0 :=
    TransitiveTaint.direct rfl
  have hT1 : TransitiveTaint threeHopDeps threeHopExcluded 1 :=
    TransitiveTaint.derived (by decide : (0 : Fin 3) ∈ threeHopDeps 1) hT0
  have hT2 : TransitiveTaint threeHopDeps threeHopExcluded 2 :=
    TransitiveTaint.derived (by decide : (1 : Fin 3) ∈ threeHopDeps 2) hT1
  exact ⟨hT2, by decide, by decide⟩

/-- **Theorem 32 (Complete Factual Narrowing Preserves Irreducible Normative Residual):**
    if two distinct admissible doctrinal readings `r₁, r₂ ∈ I(E)` reach opposite legal
    dispositions while agreeing on EVERY permissible factual query in `Q_adm`, then even
    at 100% factual completeness (enforcing all of `Q_adm` simultaneously to form
    `S_full`), both readings survive inside `I_{S_full}(E)`, strict underdetermination
    persists (`Underdetermined S_full E`), and any binding resolution clearing
    `SituatedJudgeGate` MUST be issued by an authorized `humanSituatedJudge` in
    Register `O` (never `aiProposalEngine`). -/
theorem complete_factual_narrowing_preserves_normative_residual
    {Ev : Type u} {R : Type v} {Disp : Type w}
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev)
    (hRegM : E.register = EpistemicRegister.M)
    (Q_adm : List (R → Prop))
    (r₁ r₂ : R)
    (hr₁ : r₁ ∈ InterpretationFiber S E)
    (hr₂ : r₂ ∈ InterpretationFiber S E)
    (hNe : r₁ ≠ r₂)
    (hDispNe : S.disposition r₁ E ≠ S.disposition r₂ E)
    (hAllQ : ∀ q ∈ Q_adm, q r₁ ∧ q r₂)
    (p : AdjudicationProposal) (hBind : IsBindingVerdict p)
    (claims : List KernelClosureClaim) (hFw : ThreeRegisterFirewall claims)
    (c : KernelClosureClaim) (hcMem : c ∈ claims) (hcRegO : c.register = EpistemicRegister.O) :
    let S_full : InterpretationSystem Ev R Disp :=
      { admissible := fun e r => S.admissible e r ∧ ∀ q ∈ Q_adm, q r
        disposition := S.disposition }
    r₁ ∈ InterpretationFiber S_full E ∧
    r₂ ∈ InterpretationFiber S_full E ∧
    Underdetermined S_full E ∧
    ¬ SingletonFiber S_full E ∧
    p.standing.role = StandingRole.humanSituatedJudge ∧
    p.standing.role ≠ StandingRole.aiProposalEngine ∧
    c.kernelClosed = false := by
  intro S_full
  have h1Full : r₁ ∈ InterpretationFiber S_full E :=
    ⟨hr₁, fun q hq => (hAllQ q hq).1⟩
  have h2Full : r₂ ∈ InterpretationFiber S_full E :=
    ⟨hr₂, fun q hq => (hAllQ q hq).2⟩
  have hUnder : Underdetermined S_full E :=
    ⟨r₁, r₂, h1Full, h2Full, hNe, hDispNe⟩
  have hJudge :=
    plural_fiber_requires_human_judge S_full E hRegM hUnder p hBind claims hFw c hcMem hcRegO
  exact ⟨h1Full, h2Full, hUnder, hJudge.1, hJudge.2.2.2.1, hJudge.2.2.2.2.2.1, hJudge.2.2.2.2.2.2⟩

end TransitiveTaintAndNormativeResidual

end Noetarium.Social.LegalInterpretationFibers
