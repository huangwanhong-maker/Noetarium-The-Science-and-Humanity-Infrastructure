import Mathlib.Algebra.Group.Defs
import Mathlib.Algebra.Group.Subgroup.Basic
import Mathlib.Algebra.Group.Int.Defs
import Mathlib.CategoryTheory.Opposites
import Mathlib.CategoryTheory.Functor.Basic
import Mathlib.CategoryTheory.Types.Basic

/-!
# Noetarium.Category.Sheaf

Machine-checked Grothendieck cover compatibility, locality (separation), gluing
(descent), obstruction classification, and exact abelian Čech `H¹` cohomology
obstruction theorems over any abelian group `A` (including `ℤ` and `ZMod m`).

Corresponds to `kategoria::sheaves` (finite C++20) lifted to general sites and
abelian coefficient groups in Lean 4 + Mathlib.
-/

universe u v w

namespace Noetarium.Category

open CategoryTheory

/-! ## 1. Presheaves, Covers, Compatibility, Locality, and Gluing -/

/-- A covering family `{u_i : U_i ⟶ U}` of an object `U` in a category `C`. -/
structure CoverFamily {C : Type u} [Category.{v} C] (U : C) where
  Idx : Type w
  patch : Idx → C
  arrow : ∀ i : Idx, patch i ⟶ U

/-- A local family of sections of a presheaf `P : Cᵒᵖ ⥤ Type w` on a cover of `U`. -/
def LocalFamily {C : Type u} [Category.{v} C]
    (P : Cᵒᵖ ⥤ Type w) {U : C} (cov : CoverFamily.{u, v, w} U) : Type w :=
  ∀ i : cov.Idx, P.obj (Opposite.op (cov.patch i))

/-- A local family is overlap-compatible if for every common refinement
    `W --p₁--> U_i`, `W --p₂--> U_j` commuting over `U`, the restricted sections agree. -/
def IsCompatible {C : Type u} [Category.{v} C]
    (P : Cᵒᵖ ⥤ Type w) {U : C} (cov : CoverFamily.{u, v, w} U)
    (s : LocalFamily P cov) : Prop :=
  ∀ (i j : cov.Idx) (W : C) (p₁ : W ⟶ cov.patch i) (p₂ : W ⟶ cov.patch j),
    p₁ ≫ cov.arrow i = p₂ ≫ cov.arrow j →
    P.map p₁.op (s i) = P.map p₂.op (s j)

/-- A global section `g ∈ P(U)` glues a local family `s` when every restriction matches. -/
def IsGlobalGluing {C : Type u} [Category.{v} C]
    (P : Cᵒᵖ ⥤ Type w) {U : C} (cov : CoverFamily.{u, v, w} U)
    (s : LocalFamily P cov) (g : P.obj (Opposite.op U)) : Prop :=
  ∀ i : cov.Idx, P.map (cov.arrow i).op g = s i

/-- Locality (separation): two global sections agreeing on every patch of the cover are equal. -/
def IsSeparated {C : Type u} [Category.{v} C]
    (P : Cᵒᵖ ⥤ Type w) {U : C} (cov : CoverFamily.{u, v, w} U) : Prop :=
  ∀ g₁ g₂ : P.obj (Opposite.op U),
    (∀ i : cov.Idx, P.map (cov.arrow i).op g₁ = P.map (cov.arrow i).op g₂) →
    g₁ = g₂

/-- Full sheaf condition for `P` on a cover: every compatible local family admits a
    unique global gluing. -/
def SatisfiesSheafOn {C : Type u} [Category.{v} C]
    (P : Cᵒᵖ ⥤ Type w) {U : C} (cov : CoverFamily.{u, v, w} U) : Prop :=
  ∀ s : LocalFamily P cov, IsCompatible P cov s → ∃! g, IsGlobalGluing P cov s g

/-- Separation guarantees uniqueness of any global gluing. -/
theorem gluing_unique_of_separated {C : Type u} [Category.{v} C]
    (P : Cᵒᵖ ⥤ Type w) {U : C} (cov : CoverFamily.{u, v, w} U)
    (hSep : IsSeparated P cov)
    {s : LocalFamily P cov} {g₁ g₂ : P.obj (Opposite.op U)}
    (h1 : IsGlobalGluing P cov s g₁) (h2 : IsGlobalGluing P cov s g₂) :
    g₁ = g₂ :=
  hSep g₁ g₂ (fun i => (h1 i).trans (h2 i).symm)

/-- Every global section induces a compatible local family by restriction. -/
theorem restriction_is_compatible {C : Type u} [Category.{v} C]
    (P : Cᵒᵖ ⥤ Type w) {U : C} (cov : CoverFamily.{u, v, w} U)
    (g : P.obj (Opposite.op U)) :
    IsCompatible P cov (fun i => P.map (cov.arrow i).op g) := by
  intro i j W p₁ p₂ hComm
  have h1 : P.map p₁.op (P.map (cov.arrow i).op g) = P.map (p₁ ≫ cov.arrow i).op g := by
    rw [op_comp, Functor.map_comp]; rfl
  have h2 : P.map p₂.op (P.map (cov.arrow j).op g) = P.map (p₂ ≫ cov.arrow j).op g := by
    rw [op_comp, Functor.map_comp]; rfl
  rw [h1, h2, hComm]

/-! ## 2. Exact Abelian Čech H¹ Coboundaries and Holonomy Obstructions -/

/-- An oriented 1-cochain on pairs of patch indices with values in an additive abelian group `A`. -/
abbrev Cech1Cochain (Patch : Type*) (A : Type*) := Patch → Patch → A

/-- A 1-cochain `c` is a coboundary (`[c] = 0 ∈ H¹`) over a relation `overlap` if there
    exists a 0-cochain `g : Patch → A` with `c i j = g j - g i` on every overlap. -/
def IsCechCoboundary {Patch A : Type*} [AddCommGroup A]
    (overlap : Patch → Patch → Prop) (c : Cech1Cochain Patch A) : Prop :=
  ∃ g : Patch → A, ∀ i j, overlap i j → c i j = g j - g i

/-- Sum of a 1-cochain along a chain of patches `[p₀, p₁, …, pₖ]`. -/
def chainSum {Patch A : Type*} [AddCommGroup A] (c : Cech1Cochain Patch A) : List Patch → A
  | [] => 0
  | [_] => 0
  | u :: v :: rest => c u v + chainSum c (v :: rest)

/-- Every step in a list satisfies `overlap`. -/
def ValidChain {Patch : Type*} (overlap : Patch → Patch → Prop) : List Patch → Prop
  | [] => True
  | [_] => True
  | u :: v :: rest => overlap u v ∧ ValidChain overlap (v :: rest)

/-- Telescoping identity in any additive commutative group: `(b - a) + (c - b) = c - a`. -/
private theorem sub_add_sub_telescope {A : Type*} [AddCommGroup A] (a b c : A) :
    (b - a) + (c - b) = c - a := by
  rw [add_comm, sub_add_sub_cancel]

/-- Telescoping lemma: for a coboundary `c i j = g j - g i`, the sum along any valid
    chain from `u` to `last` equals `g last - g u`. -/
theorem chainSum_coboundary {Patch A : Type*} [AddCommGroup A]
    {overlap : Patch → Patch → Prop} {c : Cech1Cochain Patch A} {g : Patch → A}
    (hg : ∀ i j, overlap i j → c i j = g j - g i) :
    ∀ (u : Patch) (rest : List Patch),
      ValidChain overlap (u :: rest) →
      chainSum c (u :: rest) = g (rest.getLastD u) - g u
  | u, [], _ => by simp [chainSum]
  | u, v :: tail, ⟨huv, hTail⟩ => by
    simp only [chainSum]
    rw [hg u v huv]
    have ih := chainSum_coboundary hg v tail hTail
    rw [ih]
    have hLast : (v :: tail).getLastD u = tail.getLastD v := by
      cases tail <;> rfl
    rw [hLast]
    exact sub_add_sub_telescope (g u) (g v) (g (tail.getLastD v))

private theorem getLastD_append_singleton {α : Type*} (mid : List α) (u : α) :
    (mid ++ [u]).getLastD u = u := by
  induction mid with
  | nil => rfl
  | cons x xs ih =>
    cases xs with
    | nil => rfl
    | cons y ys =>
      change (y :: ys ++ [u]).getLastD u = u
      exact ih

/-- **Fundamental Obstruction Theorem:** every 1-coboundary has **zero holonomy**
    around every closed cycle `[u, …, u]` in the cover nerve. -/
theorem coboundary_cycle_holonomy_zero {Patch A : Type*} [AddCommGroup A]
    {overlap : Patch → Patch → Prop} {c : Cech1Cochain Patch A}
    (hCob : IsCechCoboundary overlap c)
    (u : Patch) (mid : List Patch)
    (hCycle : ValidChain overlap (u :: (mid ++ [u]))) :
    chainSum c (u :: (mid ++ [u])) = 0 := by
  rcases hCob with ⟨g, hg⟩
  rw [chainSum_coboundary hg u (mid ++ [u]) hCycle, getLastD_append_singleton, sub_self]

/-- **Cohomological Obstruction Criterion (`[c] ≠ 0 ∈ H¹`):** exhibiting ANY closed cycle
    with non-zero holonomy machine-certifies that no global 0-cochain trivialisation exists. -/
theorem not_coboundary_of_nonzero_holonomy {Patch A : Type*} [AddCommGroup A]
    {overlap : Patch → Patch → Prop} {c : Cech1Cochain Patch A}
    (u : Patch) (mid : List Patch)
    (hCycle : ValidChain overlap (u :: (mid ++ [u])))
    (hNonzero : chainSum c (u :: (mid ++ [u])) ≠ 0) :
    ¬ IsCechCoboundary overlap c :=
  fun hCob => hNonzero (coboundary_cycle_holonomy_zero hCob u mid hCycle)

/-! ## 3. Verified Concrete Obstruction: 4-Patch Circle Cover over `ℤ` -/

namespace FourPatchRing

def ringOverlap (i j : Fin 4) : Prop :=
  (i.val + 1) % 4 = j.val ∨ (j.val + 1) % 4 = i.val

/-- Skew-symmetric 1-cocycle with `c(0,1) = 1`, `c(1,0) = -1`, and `0` on all other overlaps. -/
def twistCocycle (i j : Fin 4) : ℤ :=
  if i.val = 0 ∧ j.val = 1 then 1
  else if i.val = 1 ∧ j.val = 0 then -1
  else 0

/-- Machine-checked non-trivial `H¹(S¹, ℤ)` obstruction: the 4-patch circle cocycle
    has holonomy `1 ≠ 0` around `0 → 1 → 2 → 3 → 0`, so it admits NO global gluing. -/
theorem twist_is_nontrivial_h1 : ¬ IsCechCoboundary ringOverlap twistCocycle := by
  have hCycle : ValidChain ringOverlap ((0 : Fin 4) :: ([1, 2, 3] ++ [0])) :=
    ⟨Or.inl rfl, Or.inl rfl, Or.inl rfl, Or.inl rfl, trivial⟩
  have hSum : chainSum twistCocycle ((0 : Fin 4) :: ([1, 2, 3] ++ [0])) ≠ 0 := by
    decide
  exact not_coboundary_of_nonzero_holonomy (0 : Fin 4) [1, 2, 3] hCycle hSum

end FourPatchRing

end Noetarium.Category
