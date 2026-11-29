import Mathlib.Combinatorics.Quiver.Path
import Mathlib.CategoryTheory.Functor.Basic
import Mathlib.CategoryTheory.Functor.Category
import Mathlib.CategoryTheory.NatTrans
import Mathlib.Data.Nat.Basic

/-!
# Noetarium.Category.Procedural

Machine-checked typed procedural path categories (`Quiver.Path` in Mathlib),
functorial transition semantics (deterministic and relational), exact
compositionality over arbitrary event sequences, verified procedural
noncommutativity (`C(D(100)) = 80 ≠ 70 = D(C(100))`), and rival-interpreter
comparison via natural transformations and incommensurability.
-/

universe u₁ v₁ u₂ v₂

namespace Noetarium.Category

/-! ## 1. Deterministic and Relational Transition Semantics on `Quiver.Path` -/

/-- A deterministic transition semantics assigns a carrier type to each procedural
    configuration `s : State` and a state transition function to each event arrow. -/
structure DeterministicProceduralSemantics (State : Type u₁) [Quiver.{v₁} State] where
  carrier : State → Type u₂
  step : ∀ {a b : State}, (a ⟶ b) → carrier a → carrier b

/-- Evaluate any procedural history (a `Quiver.Path`) by composing transitions in
    chronological order. -/
def DeterministicProceduralSemantics.evalPath
    {State : Type u₁} [Quiver.{v₁} State]
    (I : DeterministicProceduralSemantics.{u₁, v₁, u₂} State) :
    ∀ {a b : State}, Quiver.Path a b → I.carrier a → I.carrier b
  | _, _, Quiver.Path.nil, x => x
  | _, _, Quiver.Path.cons p e, x => I.step e (I.evalPath p x)

/-- **Compositionality Theorem (Equation 11 of `discussion.md`):**
    evaluating a concatenated procedural history `p.comp q` equals composing the
    transitions `evalPath q ∘ evalPath p`. -/
theorem DeterministicProceduralSemantics.evalPath_comp
    {State : Type u₁} [Quiver.{v₁} State]
    (I : DeterministicProceduralSemantics.{u₁, v₁, u₂} State)
    {a b c : State} (p : Quiver.Path a b) (q : Quiver.Path b c) (x : I.carrier a) :
    I.evalPath (p.comp q) x = I.evalPath q (I.evalPath p x) := by
  induction q with
  | nil => simp [Quiver.Path.comp_nil, evalPath]
  | cons q' e ih =>
    simp only [Quiver.Path.comp_cons, evalPath]
    rw [ih]

/-- A relational transition semantics (`Path(Q) → Rel`) accommodating non-determinism
    and multiple admissible procedural reconstructions. -/
structure RelationalProceduralSemantics (State : Type u₁) [Quiver.{v₁} State] where
  carrier : State → Type u₂
  stepRel : ∀ {a b : State}, (a ⟶ b) → carrier a → carrier b → Prop

/-- Relational evaluation of a procedural path. -/
def RelationalProceduralSemantics.evalRel
    {State : Type u₁} [Quiver.{v₁} State]
    (I : RelationalProceduralSemantics.{u₁, v₁, u₂} State) :
    ∀ {a b : State}, Quiver.Path a b → I.carrier a → I.carrier b → Prop
  | _, _, Quiver.Path.nil, x, y => x = y
  | _, _, Quiver.Path.cons p e, x, z => ∃ y, I.evalRel p x y ∧ I.stepRel e y z

/-- **Relational Compositionality Theorem:** relational path semantics distributes
    over path concatenation in `Rel`. -/
theorem RelationalProceduralSemantics.evalRel_comp
    {State : Type u₁} [Quiver.{v₁} State]
    (I : RelationalProceduralSemantics.{u₁, v₁, u₂} State)
    {a b c : State} (p : Quiver.Path a b) (q : Quiver.Path b c)
    (x : I.carrier a) (z : I.carrier c) :
    I.evalRel (p.comp q) x z ↔ ∃ y, I.evalRel p x y ∧ I.evalRel q y z := by
  induction q with
  | nil =>
    simp only [Quiver.Path.comp_nil, evalRel]
    constructor
    · intro h; exact ⟨z, h, rfl⟩
    · rintro ⟨y, hy, rfl⟩; exact hy
  | cons q' e ih =>
    simp only [Quiver.Path.comp_cons, evalRel]
    constructor
    · rintro ⟨w, hw, he⟩
      rcases (ih w).mp hw with ⟨y, hpy, hq'w⟩
      exact ⟨y, hpy, ⟨w, hq'w, he⟩⟩
    · rintro ⟨y, hpy, ⟨w, hq'w, he⟩⟩
      exact ⟨w, (ih w).mpr ⟨y, hpy, hq'w⟩, he⟩

/-! ## 2. Verified Noncommutativity: Procedural Order Changes Substantive Outcomes -/

/-- Deduct 20 with floor at 0 (`D(x) = max(0, x - 20)` in `ℕ` truncated subtraction). -/
def deduct20 (x : ℕ) : ℕ := x - 20

/-- Cap at 90 (`C(x) = min(x, 90)`). -/
def cap90 (x : ℕ) : ℕ := min x 90

/-- **Verified Noncommutativity Theorem (Equations 2–3 of `discussion.md`):**
    applying deduction before capping yields `80`, whereas capping before deduction
    yields `70` on initial amount `100`, demonstrating `C ∘ D ≠ D ∘ C`. -/
theorem deduct_cap_noncommutative :
    cap90 (deduct20 100) = 80 ∧
    deduct20 (cap90 100) = 70 ∧
    cap90 (deduct20 100) ≠ deduct20 (cap90 100) := by
  decide

/-! ## 3. Rival Interpreters as Functors and Incommensurability -/

open CategoryTheory in
/-- Two rival interpreter functors `I₁, I₂ : P ⥤ S` are *naturally comparable*
    when a natural transformation `η : I₁ ⟶ I₂` exists, and *incommensurable*
    when no such natural transformation exists. -/
def NaturallyComparable {P : Type u₁} {S : Type u₂}
    [Category.{v₁, u₁} P] [Category.{v₂, u₂} S] (I₁ I₂ : P ⥤ S) : Prop :=
  Nonempty (I₁ ⟶ I₂)

open CategoryTheory in
def Incommensurable {P : Type u₁} {S : Type u₂}
    [Category.{v₁, u₁} P] [Category.{v₂, u₂} S] (I₁ I₂ : P ⥤ S) : Prop :=
  IsEmpty (I₁ ⟶ I₂)

open CategoryTheory in
theorem incommensurable_iff_not_comparable {P : Type u₁} {S : Type u₂}
    [Category.{v₁, u₁} P] [Category.{v₂, u₂} S] (I₁ I₂ : P ⥤ S) :
    Incommensurable I₁ I₂ ↔ ¬ NaturallyComparable I₁ I₂ := by
  constructor
  · intro hEmpty ⟨η⟩; exact hEmpty.false η
  · intro hNot; exact ⟨fun η => hNot ⟨η⟩⟩

end Noetarium.Category
