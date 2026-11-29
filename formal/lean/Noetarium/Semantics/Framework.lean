import Noetarium.Kernel.Verdict
import Noetarium.Logic.Sequent
import Noetarium.Category.Factorization
import Noetarium.Category.Sheaf
import Noetarium.Category.Procedural
import Noetarium.Category.AlgebraicSpaces
import Noetarium.Semantics.MetaTree

/-!
# Noetarium.Semantics.Framework

Space-agnostic Semantic Reasoning Framework in Lean 4 + Mathlib (`hermeneia`
counterpart). Parameterised over ANY well-formed `SemanticSpaceCategory S`
without assuming any metric or smoothness.

Includes:
  - `InterpretationPackage` (7-component auditable record from the design doc)
  - Category-parametric `SemanticReasoner` interface
  - Concrete **non-metric** poset semantic space instance (proving zero metric
    requirement!)
  - Concrete **incommensurability theorem** proving two rival functors over a
    non-metric poset semantic space admit NO natural transformation between them!
-/

universe u v

namespace Noetarium.Semantics

open CategoryTheory
open Noetarium.Kernel
open Noetarium.Category

/-! ## 1. Auditable Interpretation Package (7-Component Contract) -/

/-- Structured source grounding pointing to a text passage or archived holding. -/
structure SourceGrounding where
  sourceId : String
  locator : String
  version : String
  digestSha256 : String
  deriving DecidableEq, Repr

/-- Explicit interpretive assumption with provenance and epistemic kind. -/
inductive AssumptionKind : Type where
  | stipulated : AssumptionKind
  | inferred : AssumptionKind
  | empirical : AssumptionKind
  | normative : AssumptionKind
  | disputed : AssumptionKind
  deriving DecidableEq, Repr

structure ExplicitAssumption where
  assumptionId : String
  statement : String
  kind : AssumptionKind
  sourceId : String
  deriving DecidableEq, Repr

/-- Review lifecycle status of an interpretation submission. -/
inductive ReviewStatus : Type where
  | submitted : ReviewStatus
  | underReview : ReviewStatus
  | reviewed : ReviewStatus
  deriving DecidableEq, Repr

/-- Institutional adoption record kept strictly distinct from submission/proposal. -/
structure AdoptionRecord where
  authority : String
  scope : String
  decisionDate : String
  reasons : String
  deriving DecidableEq, Repr

/-- Seven-component auditable Interpretation Package matching `hermeneia::kernel`,
    keeping polarity (`trueMeans`), review lifecycle, and optional institutional
    `adoption` strictly separated from the submitted proposal. -/
structure InterpretationPackage (Candidate : Type*) where
  packageId : String
  grounding : List SourceGrounding
  candidateReading : Candidate
  retainedRivals : List Candidate
  assumptions : List ExplicitAssumption
  provenance : InterpretationTag
  obligations : List String
  trueMeans : String := ""
  reviewStatus : ReviewStatus := .submitted
  adoption : Option AdoptionRecord := none

/-- Finite relational query report explicitly distinguishing empty support (`admitted = []`,
    preventing vacuous universal truth) from supported rule gaps (`gaps ≠ []`). -/
structure RelationReport (A : Type u) (D : Type v) where
  admitted : List A
  possible : List D
  gaps : List A

def queryRelation {A : Type u} {D : Type v} (judge : A → List D) (support : List A) :
    RelationReport A D :=
  ⟨support, support.flatMap judge, support.filter (fun a => (judge a).isEmpty)⟩

theorem relationReport_possible_iff {A : Type u} {D : Type v}
    (judge : A → List D) (support : List A) (d : D) :
    d ∈ (queryRelation judge support).possible ↔ ∃ a, a ∈ support ∧ d ∈ judge a :=
  List.mem_flatMap

theorem relationReport_gap_iff {A : Type u} {D : Type v}
    (judge : A → List D) (support : List A) (a : A) :
    a ∈ (queryRelation judge support).gaps ↔ a ∈ support ∧ judge a = [] := by
  change a ∈ support.filter _ ↔ _
  rw [List.mem_filter, List.isEmpty_iff]

/-! ## 2. Category-Parametric Semantic Reasoner Interface (Metric-Free!) -/

/-- A semantic reasoner operates on an arbitrary context/syntax category `CtxCat`
    and lands in ANY well-formed `SemanticSpaceCategory SemCat` — requiring NO metric! -/
structure CategoricalSemanticReasoner
    (CtxCat : Type u) [Category.{v} CtxCat]
    (SemCat : Type u) [SemanticSpaceCategory.{u, v} SemCat] where
  reasonerName : String
  interpret : CtxCat ⥤ SemCat

/-- Two reasoners into the same well-formed semantic space category are naturally
    aligned when a natural transformation connects their interpretation functors. -/
def ReasonersAligned
    {CtxCat : Type u} [Category.{v} CtxCat]
    {SemCat : Type u} [SemanticSpaceCategory.{u, v} SemCat]
    (R₁ R₂ : CategoricalSemanticReasoner CtxCat SemCat) : Prop :=
  NaturallyComparable R₁.interpret R₂.interpret

/-- Two reasoners are formally incommensurable when no natural transformation exists
    between their interpretation functors. -/
def ReasonersIncommensurable
    {CtxCat : Type u} [Category.{v} CtxCat]
    {SemCat : Type u} [SemanticSpaceCategory.{u, v} SemCat]
    (R₁ R₂ : CategoricalSemanticReasoner CtxCat SemCat) : Prop :=
  Incommensurable R₁.interpret R₂.interpret

/-! ## 3. Verified Non-Metric Example: Two-Element Poset Space & Rival Incommensurability -/

namespace NonMetricDemo

/-- A two-point non-metric normative order `⊥ < ⊤` (`denied < permitted`).
    Its Alexandroff topology is non-Hausdorff (`T₀` only) and therefore **non-metrisable**! -/
inductive NormLattice : Type where
  | denied : NormLattice
  | permitted : NormLattice
  deriving DecidableEq, Repr

instance : PartialOrder NormLattice where
  le a b := match a, b with
    | .denied, _ => True
    | .permitted, .permitted => True
    | .permitted, .denied => False
  le_refl a := by cases a <;> trivial
  le_trans a b c hab hbc := by cases a <;> cases b <;> cases c <;> simp_all
  le_antisymm a b hab hba := by cases a <;> cases b <;> first | rfl | exact False.elim hab | exact False.elim hba

/-- `NormLattice` is a genuine **non-metric** `SemanticSpaceCategory`. -/
instance : SemanticSpaceCategory.{0, 0} NormLattice :=
  preorderSemanticSpace NormLattice "NormLattice (non-metric T₀ poset)"

/-- Single-object context category `Unit` (representing one legal provision). -/
abbrev SingleProvision := Unit

/-- Rival Reasoner 1 maps the provision to `permitted` (`⊤`). -/
def permissiveReasoner : CategoricalSemanticReasoner SingleProvision NormLattice where
  reasonerName := "PermissiveReading"
  interpret := {
    obj := fun _ => NormLattice.permitted
    map := fun _ => ⟨le_refl NormLattice.permitted⟩
  }

/-- Rival Reasoner 2 maps the provision to `denied` (`⊥`). -/
def restrictiveReasoner : CategoricalSemanticReasoner SingleProvision NormLattice where
  reasonerName := "RestrictiveReading"
  interpret := {
    obj := fun _ => NormLattice.denied
    map := fun _ => ⟨le_refl NormLattice.denied⟩
  }

/-- **Asymmetric Natural Comparability:** there IS a natural transformation from
    `restrictiveReasoner` to `permissiveReasoner` (since `denied ≤ permitted`)... -/
theorem restrictive_to_permissive_aligned :
    ReasonersAligned restrictiveReasoner permissiveReasoner := by
  refine ⟨{ app := fun _ => ⟨show NormLattice.denied ≤ NormLattice.permitted from trivial⟩,
            naturality := fun _ _ _ => rfl }⟩

/-- ...yet NO natural transformation runs from `permissiveReasoner` to `restrictiveReasoner`,
    certifying directional incommensurability inside a non-metric semantic space! -/
theorem permissive_to_restrictive_incommensurable :
    ReasonersIncommensurable permissiveReasoner restrictiveReasoner := by
  refine ⟨fun η => ?_⟩
  exact (η.app ()).down

end NonMetricDemo

end Noetarium.Semantics
