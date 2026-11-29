import Mathlib.CategoryTheory.Category.Basic
import Mathlib.CategoryTheory.Category.Preorder
import Mathlib.Topology.MetricSpace.Lipschitz
import Mathlib.Basic.Real.Basic

/-!
# Noetarium.Category.AlgebraicSpaces

Algebraic contracts for **Semantic Space Categories** in Lean 4 + Mathlib,
explicitly supporting **non-metric** spaces as first-class citizens alongside
opt-in metric/Lipschitz and open-dynamical enrichments.
-/

universe u v u₂ v₂

namespace Noetarium.Category

open CategoryTheory

/-! ## 1. Base Semantic Space Category Contract (Metric-Free!) -/

/-- Base algebraic contract for a semantic space: a well-formed category `S`
    together with a human-readable space name. Requires **no metric**. -/
class SemanticSpaceCategory (S : Type u) extends Category.{v} S where
  spaceName : String

/-- Opt-in non-metric enrichment: each hom-set carries a preorder respected by
    composition (models refinement, partial authority, Heyting entailment). -/
class OrderEnrichedSpace (S : Type u) [SemanticSpaceCategory.{u, v} S] where
  homLe : ∀ {a b : S}, (a ⟶ b) → (a ⟶ b) → Prop
  homLe_refl : ∀ {a b : S} (f : a ⟶ b), homLe f f
  homLe_trans : ∀ {a b : S} {f g h : a ⟶ b}, homLe f g → homLe g h → homLe f h
  comp_mono : ∀ {a b c : S} {f f' : a ⟶ b} {g g' : b ⟶ c},
    homLe f f' → homLe g g' → homLe (f ≫ g) (f' ≫ g')

/-- Opt-in non-metric enrichment: relational / dagger involution (`Rel`-like spaces). -/
class RelationalSpace (S : Type u) [SemanticSpaceCategory.{u, v} S] where
  dagger : ∀ {a b : S}, (a ⟶ b) → (b ⟶ a)
  dagger_involutive : ∀ {a b : S} (f : a ⟶ b), dagger (dagger f) = f
  dagger_comp : ∀ {a b c : S} (f : a ⟶ b) (g : b ⟶ c),
    dagger (f ≫ g) = dagger g ≫ dagger f

/-- Every `Preorder` type forms a genuine, **non-metric** `SemanticSpaceCategory`
    (proving non-Hausdorff / non-metric order domains are natively admitted). -/
@[instance_reducible]
def preorderSemanticSpace (α : Type u) [Preorder α] (name : String) :
    SemanticSpaceCategory.{u, 0} α where
  Hom a b := PLift (a ≤ b)
  id a := ⟨le_refl a⟩
  comp f g := ⟨le_trans f.down g.down⟩
  spaceName := name

/-- Structure-preserving alignment between two semantic space categories. -/
structure SemanticAlignment (S₁ : Type u) (S₂ : Type u₂)
    [SemanticSpaceCategory.{u, v} S₁] [SemanticSpaceCategory.{u₂, v₂} S₂] where
  map : S₁ ⥤ S₂
  preservesDistinctions : Prop := ∀ {a b : S₁} (f g : a ⟶ b), map.map f = map.map g → f = g

/-! ## 1b. Readout-Preserving Relational Comparisons Across Heterogeneous Spaces -/

/-- Relational composition `R ∘ T` on heterogeneous semantic spaces. -/
def RelComp {A : Type u} {B : Type v} {C : Type u₂}
    (R : A → B → Prop) (T : B → C → Prop) (x : A) (z : C) : Prop :=
  ∃ y, R x y ∧ T y z

/-- A relation `R ⊆ A × B` preserves a declared shared distinction `K` when related
    candidates always carry equal readouts `r x = s y`. -/
def PreservesReadout {A : Type u} {B : Type v} {K : Type u₂}
    (r : A → K) (s : B → K) (R : A → B → Prop) : Prop :=
  ∀ x y, R x y → r x = s y

theorem preservesReadout_id {A : Type u} {K : Type u₂} (r : A → K) :
    PreservesReadout r r Eq :=
  fun _ _ h => congrArg r h

theorem preservesReadout_comp {A : Type u} {B : Type v} {C : Type u₂} {K : Type v₂}
    {r : A → K} {s : B → K} {t : C → K} {R : A → B → Prop} {T : B → C → Prop}
    (hR : PreservesReadout r s R) (hT : PreservesReadout s t T) :
    PreservesReadout r t (RelComp R T) := by
  rintro x z ⟨y, hxy, hyz⟩
  exact (hR x y hxy).trans (hT y z hyz)

/-- Direct relational image `R[P]`. -/
def RelImage {A : Type u} {B : Type v} (R : A → B → Prop) (P : A → Prop) (b : B) : Prop :=
  ∃ a, P a ∧ R a b

theorem image_preserved {A : Type u} {B : Type v} {K : Type u₂}
    {r : A → K} {s : B → K} {R : A → B → Prop} (hr : PreservesReadout r s R)
    (P : A → Prop) (k : K) :
    RelImage (fun y d => s y = d) (RelImage R P) k → RelImage (fun x d => r x = d) P k := by
  rintro ⟨y, ⟨x, hx, hxy⟩, hy⟩
  exact ⟨x, hx, (hr x y hxy).trans hy⟩

/-- Preservation plus candidate coverage yields exact readout-image equality. -/
theorem image_covered {A : Type u} {B : Type v} {K : Type u₂}
    {r : A → K} {s : B → K} {R : A → B → Prop} (hr : PreservesReadout r s R)
    (P : A → Prop) (cov : ∀ x, P x → ∃ y, R x y) (k : K) :
    RelImage (fun y d => s y = d) (RelImage R P) k ↔ RelImage (fun x d => r x = d) P k := by
  constructor
  · exact image_preserved hr P k
  · rintro ⟨x, hx, hk⟩
    obtain ⟨y, hxy⟩ := cov x hx
    exact ⟨y, ⟨x, hx, hxy⟩, (hr x y hxy).symm.trans hk⟩

/-! ## 1c. Support Envelopes & 4-Valued Partial-Identification Lattice -/

/-- Possible outcomes `M(B)`: admitted by some supported branch. -/
def PossibleOutcome {B : Type u} {D : Type v} (allowed : B → Prop)
    (judge : B → D → Prop) (d : D) : Prop :=
  ∃ b, allowed b ∧ judge b d

/-- Common outcomes `G(B)`: permitted by every supported branch. -/
def CommonOutcome {B : Type u} {D : Type v} (allowed : B → Prop)
    (judge : B → D → Prop) (d : D) : Prop :=
  ∀ b, allowed b → judge b d

/-- **Sound Overapproximation Envelope Theorem:** enlarging support enlarges `PossibleOutcome`
    and shrinks `CommonOutcome`. -/
theorem envelope_mono {B : Type u} {D : Type v} {small large : B → Prop}
    (judge : B → D → Prop) (covers : ∀ b, small b → large b) (d : D) :
    (PossibleOutcome small judge d → PossibleOutcome large judge d) ∧
    (CommonOutcome large judge d → CommonOutcome small judge d) :=
  ⟨fun ⟨b, hb, hd⟩ => ⟨b, covers b hb, hd⟩,
   fun hall b hb => hall b (covers b hb)⟩

/-- If every small branch is inhabited and the larger envelope admits at most one value `d`,
    then every small branch admits `d` uniquely. -/
theorem singleton_transfer {B : Type u} {D : Type v} {small large : B → Prop}
    (judge : B → D → Prop) (covers : ∀ x, small x → large x)
    (inh : ∀ x, small x → ∃ d, judge x d) (d : D)
    (single : ∀ e, PossibleOutcome large judge e → e = d) :
    ∀ x, small x → ∀ e, judge x e ↔ e = d := by
  intro x hx e
  constructor
  · intro he
    exact single e ⟨x, covers x hx, he⟩
  · intro he
    obtain ⟨f, hf⟩ := inh x hx
    exact ((single f ⟨x, covers x hx, hf⟩).trans he.symm) ▸ hf

/-- Exact 4-valued partial-identification status lattice distinguishing empty support
    (`noSupport`, preventing vacuous universal truth) from definite and ambiguous support. -/
inductive SupportStatus : Type where
  | noSupport : SupportStatus
  | onlyFalse : SupportStatus
  | onlyTrue : SupportStatus
  | both : SupportStatus
  deriving DecidableEq, Repr

namespace SupportStatus

def allows : SupportStatus → Bool → Prop
  | .noSupport, _ => False
  | .onlyFalse, b => b = false
  | .onlyTrue, b => b = true
  | .both, _ => True

def join : SupportStatus → SupportStatus → SupportStatus
  | .noSupport, t => t
  | s, .noSupport => s
  | .onlyFalse, .onlyFalse => .onlyFalse
  | .onlyTrue, .onlyTrue => .onlyTrue
  | _, _ => .both

def included (s t : SupportStatus) : Prop := ∀ b, s.allows b → t.allows b

theorem join_lub (s t v : SupportStatus) :
    included (join s t) v ↔ included s v ∧ included t v := by
  cases s <;> cases t <;> cases v <;> constructor <;> intro h
  all_goals first
    | exact ⟨fun b hb => h b (by cases b <;> simp_all [join, allows]),
             fun b hb => h b (by cases b <;> simp_all [join, allows])⟩
    | exact fun b hb => by cases b <;> simp_all [join, allows, included]

end SupportStatus

/-! ## 2. Open Dynamical Interpreter Interface (Equations 2–3 of `discussion.md`) -/

/-- General heterogeneous interpreter interface separating:
    - internal state space `Z` (neural activations, belief state, dynamical state),
    - input space `U` (expressions, evidence, contextual signals),
    - observation space `O` (generated text, signals, explicit judgments),
    - semantic domain `S` (typed meaningful distinctions in a context). -/
structure OpenDynamicalInterpreter (Z U O S : Type*) where
  transition : Z → U → Z → Prop       -- Δ ⊆ Z × U × Z
  observe : Z → O → Prop              -- Ω ⊆ Z × O
  adapter : O → Set S                 -- A : O → 𝒫(S)

/-- A semantic interpretation `s : S` is reachable from state `z : Z` if some
    observation compatible with `z` proposes `s` through the adapter. -/
def OpenDynamicalInterpreter.proposes {Z U O S : Type*}
    (I : OpenDynamicalInterpreter Z U O S) (z : Z) (s : S) : Prop :=
  ∃ o : O, I.observe z o ∧ s ∈ I.adapter o

/-! ## 3. Optional Metric / Lipschitz Numerical-to-Formal Certificate (Equation 4) -/

/-- **Numerical-to-Formal Lipschitz Enclosure Theorem (Equation 4 of `discussion.md`):**
    Given a pseudometric space `Z`, an `L`-Lipschitz diagnostic `f : Z → ℝ`,
    a modeled state `z` within `ε` of measured approximation `zHat`, and a checked
    numerical enclosure `f zHat ∈ [a, b]`, the true value `f z` is machine-certified
    to lie in `[a - L * ε, b + L * ε]`. -/
theorem lipschitz_enclosure_certificate {Z : Type*} [PseudoMetricSpace Z]
    {L : NNReal} {f : Z → ℝ} (hLip : LipschitzWith L f)
    {z zHat : Z} {ε a b : ℝ}
    (hDist : dist z zHat ≤ ε)
    (hLow : a ≤ f zHat) (hHigh : f zHat ≤ b) :
    a - (L : ℝ) * ε ≤ f z ∧ f z ≤ b + (L : ℝ) * ε := by
  have hBound : dist (f z) (f zHat) ≤ (L : ℝ) * dist z zHat := hLip.dist_le_mul z zHat
  have hAbs : |f z - f zHat| ≤ (L : ℝ) * ε := by
    rw [← Real.dist_eq]
    exact hBound.trans (mul_le_mul_of_nonneg_left hDist L.coe_nonneg)
  have hPair := abs_sub_le_iff.mp hAbs
  constructor <;> linarith

/-- **Certified Formal Threshold Predicate:** if the lower enclosure bound strictly
    exceeds threshold `θ`, then the true semantic diagnostic `f z > θ` holds formally. -/
theorem lipschitz_threshold_certificate {Z : Type*} [PseudoMetricSpace Z]
    {L : NNReal} {f : Z → ℝ} (hLip : LipschitzWith L f)
    {z zHat : Z} {ε a b θ : ℝ}
    (hDist : dist z zHat ≤ ε)
    (hLow : a ≤ f zHat) (hHigh : f zHat ≤ b)
    (hThresh : θ < a - (L : ℝ) * ε) :
    θ < f z := by
  have ⟨hL, _⟩ := lipschitz_enclosure_certificate hLip hDist hLow hHigh
  linarith

end Noetarium.Category
