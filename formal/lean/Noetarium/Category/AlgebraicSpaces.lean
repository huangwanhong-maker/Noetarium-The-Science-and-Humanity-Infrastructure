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
