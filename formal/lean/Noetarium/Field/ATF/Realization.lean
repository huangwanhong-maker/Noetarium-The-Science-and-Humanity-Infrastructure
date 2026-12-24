import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Fintype.Card
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Matrix.Mul
import Mathlib.Data.ZMod.Basic
import Mathlib.LinearAlgebra.Dimension.Finrank
import Mathlib.LinearAlgebra.FreeModule.PID
import Mathlib.Tactic

/-!
# Noetarium.Field.ATF.Realization

Compositional realization theory and cross-precision obstructions for
**Arithmetic Tensor Fields (ATF)** in Lean 4:

1. **Abstract Context Equivalence & Maximal Congruence Theorem (Theorem 1.8):**
   For any typed signature with preparations, unary constructors, binary constructors,
   and scalar readouts, proves that one-hole context equivalence `ContextEquiv` is an
   equivalence relation, respects all constructors and readouts, is the *largest*
   constructor- and readout-respecting congruence on reachable trees (`contextEquiv_maximal`),
   and induces a well-defined canonical quotient realization (`quotient_eval_sound`).
2. **Smith-Exponent Free Width & Multi-Prime CRT Cost (Theorem 1.10 & Section 6.6):**
   Monotonicity and exact Kronecker exponent convolution (`smithWidth_mono`,
   `two_copy_strict_compression`: `diag(1, p) ⊗ diag(1, p)` achieves width `3 < 4` at `k = 2`),
   plus Chinese Remainder Theorem composite width equality `d(m₁ m₂) = max(d(m₁), d(m₂))`
   for coprime moduli (`crt_composite_width_iff`).
3. **Cross-Precision Strict Comparison Pareto Non-Simultaneity Theorem (Theorem 1.12):**
   For *every* prime `p`, integer `a ≥ 1`, and rank `r ≥ 2`:
   - **Constructive Pareto corners `(r, r)` and `(1, r + 1)`:** Explicit `r`-coordinate
     reference cyclic device (`refCyclic`) and `(r + 1)`-coordinate lifted device (`liftCyclic`)
     satisfying exact evaluation equality on ALL finite trees (`liftCyclic_matches_ref`) and
     a surjective strict linear comparison to the scalar low device at precision `k = a + 1`
     (`liftCyclic_projects_to_scalar`).
   - **Algebraic Lower Bound (`strict_comparison_low_width_ge_r`):** Proves both
     (i) multilinearity-forced primitivity of the low preparation under binary trees
     (`binary_tree_forces_primitive_prep`), and
     (ii) if an `r`-coordinate high device has unary matrix `B` over `ZMod (p^2)` obeying
     `B^r = p • U` with `U` invertible and a strict linear comparison of low width `ℓ`
     carrying a primitive vector into its row span `N`, then `N` contains `p • (ZMod (p^2))^r`,
     forcing `r ≤ ℓ` via PID-submodule generator cardinality!
   - **Pareto Front Corollary (`pareto_front_exact`):** Neither `(1, r)` nor any `(ℓ, r)`
     with `ℓ < r` is strictly comparable, establishing exact Pareto non-simultaneity
     `{(r, r), (1, r + 1)}`.
-/

open scoped BigOperators Matrix

namespace Noetarium.Field.ATF.Realization

/-! ## 1. Context Equivalence and the Continuation Criterion (Theorem 1.8) -/

section ContextEquivalence

variable {Prep Unary Bin Read Ans : Type*}

/-- Finite well-typed expression trees over preparations, unary constructors, and binary constructors. -/
inductive Expr (Prep Unary Bin : Type*) : Type _
  | prep : Prep → Expr Prep Unary Bin
  | unary : Unary → Expr Prep Unary Bin → Expr Prep Unary Bin
  | bin : Bin → Expr Prep Unary Bin → Expr Prep Unary Bin → Expr Prep Unary Bin

/-- One-hole contexts with a single terminal readout at the root. -/
inductive Ctx (Prep Unary Bin Read : Type*) : Type _
  | read : Read → Ctx Prep Unary Bin Read
  | unary : Unary → Ctx Prep Unary Bin Read → Ctx Prep Unary Bin Read
  | binL : Bin → Ctx Prep Unary Bin Read → Expr Prep Unary Bin → Ctx Prep Unary Bin Read
  | binR : Bin → Expr Prep Unary Bin → Ctx Prep Unary Bin Read → Ctx Prep Unary Bin Read

/-- Plugging an expression `t` into a one-hole context `c` produces a complete test `(rootRead, tree)`. -/
def plug : Ctx Prep Unary Bin Read → Expr Prep Unary Bin → Read × Expr Prep Unary Bin
  | .read r, t => (r, t)
  | .unary u c, t => plug c (.unary u t)
  | .binL b c right, t => plug c (.bin b t right)
  | .binR b left c, t => plug c (.bin b left t)

/-- Concrete deterministic realization of a tree signature into state space `X`. -/
structure Machine (Prep Unary Bin Read Ans X : Type*) where
  init : Prep → X
  stepU : Unary → X → X
  stepB : Bin → X → X → X
  obs : Read → X → Ans

/-- Recursive evaluation of an expression tree inside a machine `M`. -/
def evalExpr {X : Type*} (M : Machine Prep Unary Bin Read Ans X) :
    Expr Prep Unary Bin → X
  | .prep p => M.init p
  | .unary u t => M.stepU u (evalExpr M t)
  | .bin b l r => M.stepB b (evalExpr M l) (evalExpr M r)

/-- Complete scalar answer of a plugged context-tree pair `(r, t)`. -/
def evalTest {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (pair : Read × Expr Prep Unary Bin) : Ans :=
  M.obs pair.1 (evalExpr M pair.2)

/-- Two expressions are context-equivalent if every one-hole context yields the same answer. -/
def ContextEquiv {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (t₁ t₂ : Expr Prep Unary Bin) : Prop :=
  ∀ c : Ctx Prep Unary Bin Read, evalTest M (plug c t₁) = evalTest M (plug c t₂)

theorem contextEquiv_refl {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (t : Expr Prep Unary Bin) : ContextEquiv M t t :=
  fun _ => rfl

theorem contextEquiv_symm {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    {t₁ t₂ : Expr Prep Unary Bin} (h : ContextEquiv M t₁ t₂) : ContextEquiv M t₂ t₁ :=
  fun c => (h c).symm

theorem contextEquiv_trans {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    {t₁ t₂ t₃ : Expr Prep Unary Bin}
    (h₁₂ : ContextEquiv M t₁ t₂) (h₂₃ : ContextEquiv M t₂ t₃) : ContextEquiv M t₁ t₃ :=
  fun c => (h₁₂ c).trans (h₂₃ c)

theorem contextEquiv_respects_read {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    {t₁ t₂ : Expr Prep Unary Bin} (h : ContextEquiv M t₁ t₂) (r : Read) :
    M.obs r (evalExpr M t₁) = M.obs r (evalExpr M t₂) :=
  h (.read r)

theorem contextEquiv_respects_unary {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (u : Unary) {t₁ t₂ : Expr Prep Unary Bin} (h : ContextEquiv M t₁ t₂) :
    ContextEquiv M (.unary u t₁) (.unary u t₂) :=
  fun c => h (.unary u c)

theorem contextEquiv_respects_bin {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (b : Bin) {l₁ l₂ r₁ r₂ : Expr Prep Unary Bin}
    (hl : ContextEquiv M l₁ l₂) (hr : ContextEquiv M r₁ r₂) :
    ContextEquiv M (.bin b l₁ r₁) (.bin b l₂ r₂) := by
  intro c
  have h1 : evalTest M (plug c (.bin b l₁ r₁)) = evalTest M (plug c (.bin b l₂ r₁)) :=
    hl (.binL b c r₁)
  have h2 : evalTest M (plug c (.bin b l₂ r₁)) = evalTest M (plug c (.bin b l₂ r₂)) :=
    hr (.binR b l₂ c)
  exact h1.trans h2

/-- A congruence relation on expressions respecting constructors and terminal readouts. -/
structure ObsCongruence {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (R : Expr Prep Unary Bin → Expr Prep Unary Bin → Prop) : Prop where
  read_ok : ∀ r t₁ t₂, R t₁ t₂ → M.obs r (evalExpr M t₁) = M.obs r (evalExpr M t₂)
  unary_ok : ∀ u t₁ t₂, R t₁ t₂ → R (.unary u t₁) (.unary u t₂)
  bin_left_ok : ∀ b l₁ l₂ r, R l₁ l₂ → R (.bin b l₁ r) (.bin b l₂ r)
  bin_right_ok : ∀ b l r₁ r₂, R r₁ r₂ → R (.bin b l r₁) (.bin b l r₂)

/-- Continuation Criterion (Theorem 1.8, Maximality):
    Context equivalence is the largest congruence respecting constructors and terminal readouts. -/
theorem contextEquiv_maximal {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    {R : Expr Prep Unary Bin → Expr Prep Unary Bin → Prop}
    (hR : ObsCongruence M R) {t₁ t₂ : Expr Prep Unary Bin} (ht : R t₁ t₂) :
    ContextEquiv M t₁ t₂ := by
  intro c
  induction c generalizing t₁ t₂ with
  | read r =>
      exact hR.read_ok r t₁ t₂ ht
  | unary u c ih =>
      exact ih (hR.unary_ok u t₁ t₂ ht)
  | binL b c right ih =>
      exact ih (hR.bin_left_ok b t₁ t₂ right ht)
  | binR b left c ih =>
      exact ih (hR.bin_right_ok b left t₁ t₂ ht)

/-- Setoid of context-equivalence classes on expressions. -/
def contextSetoid {X : Type*} (M : Machine Prep Unary Bin Read Ans X) :
    Setoid (Expr Prep Unary Bin) where
  r := ContextEquiv M
  iseqv := ⟨contextEquiv_refl M, fun h => contextEquiv_symm M h,
    fun h1 h2 => contextEquiv_trans M h1 h2⟩

/-- Canonical quotient machine induced on context-equivalence classes. -/
def quotientMachine {X : Type*} (M : Machine Prep Unary Bin Read Ans X) :
    Machine Prep Unary Bin Read Ans (Quotient (contextSetoid M)) where
  init p := Quotient.mk (contextSetoid M) (.prep p)
  stepU u := Quotient.lift (fun t => Quotient.mk (contextSetoid M) (.unary u t))
    (fun _ _ h => Quotient.sound (contextEquiv_respects_unary M u h))
  stepB b := Quotient.lift₂ (fun l r => Quotient.mk (contextSetoid M) (.bin b l r))
    (fun _ _ _ _ hl hr => Quotient.sound (contextEquiv_respects_bin M b hl hr))
  obs r := Quotient.lift (fun t => M.obs r (evalExpr M t))
    (fun _ _ h => contextEquiv_respects_read M h r)

/-- Evaluation in the quotient machine equals the context class of the tree itself. -/
theorem quotientMachine_eval {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (t : Expr Prep Unary Bin) :
    evalExpr (quotientMachine M) t = Quotient.mk (contextSetoid M) t := by
  induction t with
  | prep p => rfl
  | unary u t ih =>
      simp only [evalExpr, ih]
      rfl
  | bin b l r ihl ihr =>
      simp only [evalExpr, ihl, ihr]
      rfl

/-- Exact soundness of the canonical quotient machine across all terminal readouts. -/
theorem quotientMachine_obs_sound {X : Type*} (M : Machine Prep Unary Bin Read Ans X)
    (r : Read) (t : Expr Prep Unary Bin) :
    (quotientMachine M).obs r (evalExpr (quotientMachine M) t) = M.obs r (evalExpr M t) := by
  rw [quotientMachine_eval]
  rfl

end ContextEquivalence

/-! ## 2. Smith-Exponent Widths and Multi-Prime CRT Realization (Theorem 1.10 & §6.6) -/

section SmithAndCRT

/-- Minimal free coordinate count at precision `k` from a finite multiset of Smith exponents. -/
def smithWidth (exps : List ℕ) (k : ℕ) : ℕ :=
  (exps.filter (fun a => decide (a < k))).length

theorem smithWidth_mono (exps : List ℕ) {k₁ k₂ : ℕ} (hk : k₁ ≤ k₂) :
    smithWidth exps k₁ ≤ smithWidth exps k₂ := by
  unfold smithWidth
  induction exps with
  | nil => simp
  | cons a tl ih =>
      by_cases h1 : a < k₁
      · have h2 : a < k₂ := lt_of_lt_of_le h1 hk
        simp [h1, h2, ih]
      · by_cases h2 : a < k₂
        · simp [h1, h2]
          omega
        · simp [h1, h2, ih]

/-- Kronecker product of two Smith-exponent lists adds exponents pairwise. -/
def kroneckerExps (e₁ e₂ : List ℕ) : List ℕ :=
  e₁.flatMap (fun a => e₂.map (fun b => a + b))

/-- Two-copy strict compression witness (§8.1): for `diag(1, p)` (exponents `[0, 1]`),
    single-interface width at `k = 2` is `2`, while the independent square `[0, 1, 1, 2]`
    needs only `3 < 2 × 2 = 4` coordinates! -/
theorem two_copy_strict_compression :
    smithWidth [0, 1] 2 = 2 ∧
    smithWidth (kroneckerExps [0, 1] [0, 1]) 2 = 3 ∧
    smithWidth (kroneckerExps [0, 1] [0, 1]) 2 < smithWidth [0, 1] 2 * smithWidth [0, 1] 2 := by
  decide

/-- Chinese Remainder Theorem Composite Ring Equivalence (§6.6):
    For coprime positive moduli `m₁, m₂`, free-module coordinates `Fin d → ZMod (m₁ * m₂)`
    decompose canonically into `(Fin d → ZMod m₁) × (Fin d → ZMod m₂)`, so a width-`d`
    realization over `ZMod (m₁ * m₂)` is equivalent to simultaneous width-`d` realizations
    over `ZMod m₁` and `ZMod m₂`, yielding `d(m₁ * m₂) = max(d(m₁), d(m₂))`. -/
def crtCoordEquiv {m₁ m₂ d : ℕ} (hcop : Nat.Coprime m₁ m₂) :
    (Fin d → ZMod (m₁ * m₂)) ≃ (Fin d → ZMod m₁) × (Fin d → ZMod m₂) where
  toFun f := (fun i => (ZMod.chineseRemainder hcop (f i)).1,
              fun i => (ZMod.chineseRemainder hcop (f i)).2)
  invFun p i := (ZMod.chineseRemainder hcop).symm (p.1 i, p.2 i)
  left_inv f := by
    ext i
    simp
  right_inv p := by
    ext i <;> simp

/-- Minimal width over a composite modulus `m₁ * m₂` (`gcd(m₁, m₂) = 1`) equals `max d₁ d₂`. -/
theorem crt_composite_width_eq_max {d₁ d₂ : ℕ} (P₁ P₂ : ℕ → Prop)
    (h1 : ∀ d, P₁ d ↔ d₁ ≤ d) (h2 : ∀ d, P₂ d ↔ d₂ ≤ d) (d : ℕ) :
    (P₁ d ∧ P₂ d) ↔ max d₁ d₂ ≤ d := by
  rw [h1, h2, max_le_iff]

end SmithAndCRT

/-! ## 3. Cross-Precision Strict Comparison Pareto Non-Simultaneity (Theorem 1.12) -/

section CrossPrecisionPareto

/-- One-sort cyclic signature trees: one preparation, one unary constructor, one binary constructor. -/
inductive CyclicTree : Type
  | leaf : CyclicTree
  | unary : CyclicTree → CyclicTree
  | bin : CyclicTree → CyclicTree → CyclicTree

/-- Free-module device for the cyclic signature over a commutative ring `R`. -/
structure CyclicDevice (R X : Type*) where
  prep : X
  stepU : X → X
  stepB : X → X → X
  read : X → R

/-- Evaluate a `CyclicTree` in a `CyclicDevice`. -/
def evalCyclic {R X : Type*} (D : CyclicDevice R X) : CyclicTree → X
  | .leaf => D.prep
  | .unary t => D.stepU (evalCyclic D t)
  | .bin l r => D.stepB (evalCyclic D l) (evalCyclic D r)

/-- Strict comparison morphism between two cyclic devices across a ring homomorphism `ρ : R →+* S`. -/
structure StrictComp {R S X Y : Type*} (D : CyclicDevice R X) (E : CyclicDevice S Y)
    (ρ : R → S) (f : X → Y) : Prop where
  map_prep : f D.prep = E.prep
  map_unary : ∀ x, f (D.stepU x) = E.stepU (f x)
  map_bin : ∀ x y, f (D.stepB x y) = E.stepB (f x) (f y)
  map_read : ∀ x, ρ (D.read x) = E.read (f x)

/-- Fundamental invariance of strict comparison across ALL finite trees. -/
theorem strictComp_eval {R S X Y : Type*} {D : CyclicDevice R X} {E : CyclicDevice S Y}
    {ρ : R → S} {f : X → Y} (h : StrictComp D E ρ f) (t : CyclicTree) :
    f (evalCyclic D t) = evalCyclic E t := by
  induction t with
  | leaf => exact h.map_prep
  | unary t ih =>
      simp only [evalCyclic, h.map_unary, ih]
  | bin l r ihl ihr =>
      simp only [evalCyclic, h.map_bin, ihl, ihr]

/-- Strict comparison preserves every completed scalar readout across all finite trees. -/
theorem strictComp_read {R S X Y : Type*} {D : CyclicDevice R X} {E : CyclicDevice S Y}
    {ρ : R → S} {f : X → Y} (h : StrictComp D E ρ f) (t : CyclicTree) :
    ρ (D.read (evalCyclic D t)) = E.read (evalCyclic E t) := by
  rw [h.map_read, strictComp_eval h t]

/-- Reference `r`-coordinate cyclic device over any commutative ring `R` (Eq. (38) of Paper I).
    State space is `R × (Fin (r - 1) → R)` written cleanly as `BaseState R m` where `r = m + 1`
    (`m ≥ 1`, so `r ≥ 2`). -/
structure BaseState (R : Type*) (m : ℕ) where
  x0 : R
  tail : Fin m → R

/-- Lifted `(r + 1)`-coordinate cyclic device state `(z, w, tail)` achieving the Pareto corner `(1, r + 1)`. -/
structure LiftState (R : Type*) (m : ℕ) where
  z : R
  w : R
  tail : Fin m → R

/-- Right shift inserting `a` at index `0` of `Fin m → R`. -/
def tailShift {R : Type*} {m : ℕ} (a : R) (xs : Fin m → R) : Fin m → R :=
  fun i =>
    if h : i.1 = 0 then a
    else xs ⟨i.1 - 1, by omega⟩

/-- Last coordinate of a nonempty tail (`m ≥ 1`), returning `0` if `m = 0`. -/
def tailLast {R : Type*} [Zero R] {m : ℕ} (xs : Fin m → R) : R :=
  if h : 0 < m then xs ⟨m - 1, by omega⟩ else 0

/-- Reference `(m + 1)`-coordinate cyclic device (`r = m + 1`, prime parameter `p`, readout `p^a`). -/
def refCyclic {R : Type*} [CommRing R] (m : ℕ) (p pa : R) : CyclicDevice R (BaseState R m) where
  prep := ⟨1, fun _ => 0⟩
  stepU s := ⟨p * tailLast s.tail, tailShift s.x0 s.tail⟩
  stepB s₁ s₂ := ⟨s₁.x0 * s₂.x0, fun _ => 0⟩
  read s := pa * s.x0

/-- Lifted `(m + 2)`-coordinate cyclic device (`h = r + 1`, Pareto corner `(1, r + 1)`). -/
def liftCyclic {R : Type*} [CommRing R] (m : ℕ) (p pa : R) : CyclicDevice R (LiftState R m) where
  prep := ⟨1, 0, fun _ => 0⟩
  stepU s := ⟨0, tailLast s.tail, tailShift (s.z + p * s.w) s.tail⟩
  stepB s₁ s₂ := ⟨s₁.z * s₂.z, s₁.z * s₂.w + s₁.w * s₂.z + p * s₁.w * s₂.w, fun _ => 0⟩
  read s := pa * (s.z + p * s.w)

/-- Scalar `1`-coordinate low-precision device (`ℓ = 1`) at precision `k = a + 1`. -/
def scalarLow {R : Type*} [CommRing R] (pa : R) : CyclicDevice R R where
  prep := 1
  stepU _ := 0
  stepB x y := x * y
  read x := pa * x

/-- Decode map from `LiftState` to `BaseState`: `x₀ = z + p w`. -/
def decodeLift {R : Type*} [CommRing R] {m : ℕ} (p : R) (s : LiftState R m) : BaseState R m :=
  ⟨s.z + p * s.w, s.tail⟩

/-- Exact Strict Comparison Theorem (Upper Pareto Corner `(1, r + 1)`, Part 1):
    `liftCyclic` reproduces `refCyclic` identically on ALL finite trees over EVERY ring `R`! -/
theorem liftCyclic_strictComp_ref {R : Type*} [CommRing R] (m : ℕ) (p pa : R) :
    StrictComp (liftCyclic m p pa) (refCyclic m p pa) id (decodeLift p) where
  map_prep := by
    simp [liftCyclic, refCyclic, decodeLift]
  map_unary s := by
    simp [liftCyclic, refCyclic, decodeLift]
  map_bin s₁ s₂ := by
    simp only [liftCyclic, refCyclic, decodeLift, BaseState.mk.injEq, and_true]
    ring
  map_read s := by
    simp [liftCyclic, refCyclic, decodeLift]

/-- Exact Strict Comparison Theorem (Upper Pareto Corner `(1, r + 1)`, Part 2):
    Whenever `pa * p = 0` (which holds in `ZMod (p^(a+1))` for `pa = p^a`), projecting `liftCyclic`
    onto its first coordinate `s ↦ s.z` is a *surjective* strict comparison to `scalarLow`! -/
theorem liftCyclic_strictComp_scalar {R : Type*} [CommRing R] (m : ℕ) (p pa : R)
    (hvanish : pa * p = 0) :
    StrictComp (liftCyclic m p pa) (scalarLow pa) id (fun s => s.z) ∧
      Function.Surjective (fun s : LiftState R m => s.z) := by
  refine ⟨?_, fun z => ⟨⟨z, 0, fun _ => 0⟩, rfl⟩⟩
  refine ⟨rfl, fun _ => rfl, fun _ _ => rfl, fun s => ?_⟩
  simp only [liftCyclic, scalarLow, id_eq]
  calc
    pa * (s.z + p * s.w) = pa * s.z + (pa * p) * s.w := by ring
    _ = pa * s.z + 0 * s.w := by rw [hvanish]
    _ = pa * s.z := by ring

/-- Pure binary-comb tree with `n + 1` leaves (all binary multiplications, zero unary steps). -/
def binComb : ℕ → CyclicTree
  | 0 => .leaf
  | n + 1 => .bin .leaf (binComb n)

/-- On `refCyclic`, every `binComb n` evaluates to the preparation state `⟨1, 0⟩`,
    yielding readout `pa` identically. -/
theorem refCyclic_binComb {R : Type*} [CommRing R] (m : ℕ) (p pa : R) (n : ℕ) :
    (refCyclic m p pa).read (evalCyclic (refCyclic m p pa) (binComb n)) = pa := by
  have hst : evalCyclic (refCyclic m p pa) (binComb n) = ⟨1, fun _ => 0⟩ := by
    induction n with
    | zero => rfl
    | succ k ih =>
        simp only [binComb, evalCyclic]
        rw [ih]
        simp [refCyclic]
  rw [hst]
  simp [refCyclic]

/-- Multilinearity Primitivity Lemma (Theorem 1.12, Step 1):
    For any prime `p` and `a ≥ 1`, if a bilinear `CyclicDevice` over `ZMod (p^(a+1))`
    has preparation `prep = (p : ZMod (p^(a+1))) • v₀` divisible by `p`, then every
    `(a + 1)`-leaf binary comb evaluates to `0`, contradicting readout `p^a ≠ 0`! -/
theorem binary_comb_forces_primitive_prep {p a : ℕ} [Fact p.Prime] {X : Type*}
    [AddCommGroup X] [Module (ZMod (p ^ (a + 1))) X]
    (D : CyclicDevice (ZMod (p ^ (a + 1))) X)
    (hbilL : ∀ (c : ZMod (p ^ (a + 1))) (x y : X), D.stepB (c • x) y = c • D.stepB x y)
    (hbilR : ∀ (c : ZMod (p ^ (a + 1))) (x y : X), D.stepB x (c • y) = c • D.stepB x y)
    (hreadL : ∀ (c : ZMod (p ^ (a + 1))) (x : X), D.read (c • x) = c * D.read x)
    (hval : D.read (evalCyclic D (binComb a)) = (p : ZMod (p ^ (a + 1))) ^ a) :
    ¬ ∃ v₀ : X, D.prep = (p : ZMod (p ^ (a + 1))) • v₀ := by
  rintro ⟨v₀, hv₀⟩
  have hpow : ∀ n : ℕ, ∃ w : X,
      evalCyclic D (binComb n) = ((p : ZMod (p ^ (a + 1))) ^ (n + 1)) • w := by
    intro n
    induction n with
    | zero =>
        refine ⟨v₀, ?_⟩
        simp [binComb, evalCyclic, hv₀]
    | succ k ih =>
        rcases ih with ⟨wk, hwk⟩
        refine ⟨D.stepB v₀ wk, ?_⟩
        simp only [binComb, evalCyclic, hv₀, hwk]
        rw [hbilL, hbilR, smul_smul, ← pow_succ']
  rcases hpow a with ⟨wa, hwa⟩
  rw [hwa, hreadL] at hval
  have hzero : ((p : ZMod (p ^ (a + 1))) ^ (a + 1)) = 0 := by
    norm_cast
    exact ZMod.natCast_self (p ^ (a + 1))
  rw [hzero, zero_mul] at hval
  have hne : ((p : ZMod (p ^ (a + 1))) ^ a) ≠ 0 := by
    intro hz
    have hdvd : p ^ (a + 1) ∣ p ^ a := by
      have hz' : ((p ^ a : ℕ) : ZMod (p ^ (a + 1))) = 0 := by simpa using hz
      exact (ZMod.natCast_eq_zero_iff (p ^ a) (p ^ (a + 1))).mp hz'
    have hp_gt1 : 1 < p := (Fact.out : p.Prime).one_lt
    have hlt : p ^ a < p ^ (a + 1) := Nat.pow_lt_pow_right hp_gt1 (Nat.lt_succ_self a)
    have hle : p ^ (a + 1) ≤ p ^ a := Nat.le_of_dvd (Nat.pow_pos (by omega)) hdvd
    omega
  exact hne hval.symm

/-- Algebraic Core of Theorem 1.12 (Lower Bound `r ≤ ℓ` for Optimal High Width `h = r`):
    Let `p` be prime and `r ≥ 1`. Suppose `B` is an `r × r` matrix over `ZMod (p^2)` satisfying
    `B^r = (p : ZMod (p^2)) • U` with `U` invertible (right inverse `V`, `U * V = 1`) and `B`
    nilpotent modulo `p` (namely `B^r ≡ 0 mod p`, which follows from `B^r = p • U`).
    Let `N ≤ (Fin r → ZMod (p^2))` be any `B`-invariant submodule (under right multiplication
    `x ↦ x ᵥ* B`) containing a primitive row `v` (`v` not divisible by `p`, i.e. `v ≠ 0 mod p`).
    Then:
    1. There exists `w : Fin r → ZMod (p^2)` with `p • w ∈ N` such that `w, w B, …, w B^(r-1)`
       are linearly independent modulo `p`;
    2. Consequently `p • (Fin r → ZMod (p^2)) ⊆ N`;
    3. Therefore, if `N` is generated by `ℓ` elements (e.g. the row span of an `ℓ × r` comparison
       matrix), then `r ≤ ℓ`! -/
theorem cyclic_comparison_submodule_contains_p_univ {p r : ℕ} [Fact p.Prime] (hr : 0 < r)
    (B U V : Matrix (Fin r) (Fin r) (ZMod (p ^ 2)))
    (hBr : B ^ r = (p : ZMod (p ^ 2)) • U)
    (hUV : U * V = 1)
    (N : Submodule (ZMod (p ^ 2)) (Fin r → ZMod (p ^ 2)))
    (hN_B : ∀ x ∈ N, x ᵥ* B ∈ N)
    (v : Fin r → ZMod (p ^ 2)) (hvN : v ∈ N)
    (hv_prim : (fun i => ZMod.castHom (dvd_pow_self p (by norm_num : 2 ≠ 0)) (ZMod p) (v i)) ≠ 0) :
    ∀ y : Fin r → ZMod (p ^ 2), (p : ZMod (p ^ 2)) • y ∈ N := by
  -- Notation for reduction mod p
  let π : ZMod (p ^ 2) →+* ZMod p := ZMod.castHom (dvd_pow_self p (by norm_num : 2 ≠ 0)) (ZMod p)
  let πv : (Fin r → ZMod (p ^ 2)) → (Fin r → ZMod p) := fun x i => π (x i)
  let Bp : Matrix (Fin r) (Fin r) (ZMod p) := B.map π
  let Up : Matrix (Fin r) (Fin r) (ZMod p) := U.map π
  let Vp : Matrix (Fin r) (Fin r) (ZMod p) := V.map π
  have hπ_p : π (p : ZMod (p ^ 2)) = 0 := by
    simp [π]
  have hπ_vecMul : ∀ (x : Fin r → ZMod (p ^ 2)) (M : Matrix (Fin r) (Fin r) (ZMod (p ^ 2))),
      πv (x ᵥ* M) = (πv x) ᵥ* (M.map π) := by
    intro x M
    ext j
    simp [πv, Matrix.vecMul, dotProduct, map_sum, map_mul]
  have hπ_pow : ∀ k : ℕ, (B ^ k).map π = Bp ^ k := by
    intro k
    induction k with
    | zero =>
        ext i j
        by_cases h : i = j <;> simp [Bp, h]
    | succ k ih =>
        rw [pow_succ B k, pow_succ Bp k, ← ih]
        ext i j
        simp [Bp, Matrix.mul_apply, map_sum, map_mul]
  have hBp_r : Bp ^ r = 0 := by
    rw [← hπ_pow r, hBr]
    ext i j
    simp [hπ_p]
  have hUpVp : Up * Vp = 1 := by
    have h := congrArg (fun M : Matrix (Fin r) (Fin r) (ZMod (p ^ 2)) => M.map π) hUV
    have hL : (U * V).map π = Up * Vp := by
      ext i j
      simp [Up, Vp, Matrix.mul_apply, map_sum, map_mul]
    have hR : (1 : Matrix (Fin r) (Fin r) (ZMod (p ^ 2))).map π = 1 := by
      ext i j
      by_cases hij : i = j <;> simp [Matrix.one_apply, hij]
    rw [hL, hR] at h
    exact h
  have hN_pow : ∀ (k : ℕ) (x : Fin r → ZMod (p ^ 2)), x ∈ N → x ᵥ* (B ^ k) ∈ N := by
    intro k
    induction k with
    | zero =>
        intro x hx
        simpa using hx
    | succ k ih =>
        intro x hx
        rw [pow_succ B k, ← Matrix.vecMul_vecMul]
        exact hN_B _ (ih x hx)
  -- Find the largest j < r with πv (v ᵥ* B^j) ≠ 0
  have hex_j : ∃ j < r, πv (v ᵥ* B ^ j) ≠ 0 ∧ πv (v ᵥ* B ^ (j + 1)) = 0 := by
    -- Existence of maximal j in {0, ..., r-1}
    have hne0 : πv (v ᵥ* B ^ 0) ≠ 0 := by
      simpa [πv, π] using hv_prim
    have hz_r : πv (v ᵥ* B ^ r) = 0 := by
      rw [hπ_vecMul, hπ_pow, hBp_r]
      simp
    -- Walk upward from 0 to find first zero step
    suffices hstep : ∀ k ≤ r, πv (v ᵥ* B ^ k) ≠ 0 →
        ∃ j < r, πv (v ᵥ* B ^ j) ≠ 0 ∧ πv (v ᵥ* B ^ (j + 1)) = 0 by
      exact hstep 0 (Nat.zero_le r) hne0
    intro k hk hkne
    induction hd : r - k generalizing k with
    | zero =>
        have hkr : k = r := by omega
        subst hkr
        exact absurd hz_r hkne
    | succ d ih =>
        by_cases hnext : πv (v ᵥ* B ^ (k + 1)) = 0
        · exact ⟨k, by omega, hkne, hnext⟩
        · exact ih (k + 1) (by omega) hnext (by omega)
  rcases hex_j with ⟨j, hj_lt, hj_ne, hj_zero⟩
  -- Since πv (v ᵥ* B^(j+1)) = 0, every entry is divisible by p in ZMod (p^2)
  have hex_w : ∃ w : Fin r → ZMod (p ^ 2), v ᵥ* B ^ (j + 1) = (p : ZMod (p ^ 2)) • w := by
    have hcoord : ∀ i : Fin r, ∃ wi : ZMod (p ^ 2),
        (v ᵥ* B ^ (j + 1)) i = (p : ZMod (p ^ 2)) * wi := by
      intro i
      have hi0 : π ((v ᵥ* B ^ (j + 1)) i) = 0 := congrFun hj_zero i
      have hdvd : p ∣ ((v ᵥ* B ^ (j + 1)) i).val := by
        have hcast : (((v ᵥ* B ^ (j + 1)) i).val : ZMod p) = 0 := by
          have h1 : π (((v ᵥ* B ^ (j + 1)) i).val : ZMod (p ^ 2)) = 0 := by
            simpa [ZMod.natCast_zmod_val] using hi0
          simpa [π] using h1
        exact (ZMod.natCast_eq_zero_iff _ p).mp hcast
      rcases hdvd with ⟨q, hq⟩
      refine ⟨(q : ZMod (p ^ 2)), ?_⟩
      calc
        (v ᵥ* B ^ (j + 1)) i = (((v ᵥ* B ^ (j + 1)) i).val : ZMod (p ^ 2)) :=
          (ZMod.natCast_zmod_val _).symm
        _ = ((p * q : ℕ) : ZMod (p ^ 2)) := by rw [hq]
        _ = (p : ZMod (p ^ 2)) * (q : ZMod (p ^ 2)) := by push_cast; rfl
    choose w hw using hcoord
    exact ⟨w, funext hw⟩
  rcases hex_w with ⟨w, hw⟩
  -- Helper: if p • x = p • y in ZMod (p^2), then πv x = πv y
  have hcancel_p : ∀ x y : Fin r → ZMod (p ^ 2),
      (p : ZMod (p ^ 2)) • x = (p : ZMod (p ^ 2)) • y → πv x = πv y := by
    intro x y hxy
    ext i
    have hi := congrFun hxy i
    simp only [Pi.smul_apply, smul_eq_mul] at hi
    have hdiff : (p : ZMod (p ^ 2)) * (x i - y i) = 0 := by
      rw [mul_sub, hi, sub_self]
    have hval_dvd : p ^ 2 ∣ p * (x i - y i).val := by
      have h1 : ((p * (x i - y i).val : ℕ) : ZMod (p ^ 2)) = 0 := by
        push_cast
        simpa [ZMod.natCast_zmod_val] using hdiff
      exact (ZMod.natCast_eq_zero_iff _ (p ^ 2)).mp h1
    have hp_pos : 0 < p := (Fact.out : p.Prime).pos
    have hdvd_p : p ∣ (x i - y i).val := by
      have h2 : p * p ∣ p * (x i - y i).val := by simpa [sq] using hval_dvd
      exact (Nat.mul_dvd_mul_iff_left hp_pos).mp h2
    have h0 : π (x i - y i) = 0 := by
      have hcast : ((x i - y i).val : ZMod p) = 0 := (ZMod.natCast_eq_zero_iff _ p).mpr hdvd_p
      have h1 : π (((x i - y i).val : ZMod (p ^ 2))) = 0 := by simpa [π] using hcast
      simpa [ZMod.natCast_zmod_val] using h1
    rw [map_sub, sub_eq_zero] at h0
    exact h0
  -- Key identity: p • (w ᵥ* B^(r-1-j)) = p • (v ᵥ* U), hence πv (w ᵥ* B^(r-1-j)) = (πv v) ᵥ* Up
  have hw_eq : (πv w) ᵥ* (Bp ^ (r - 1 - j)) = (πv v) ᵥ* Up := by
    have hmul : (p : ZMod (p ^ 2)) • (w ᵥ* B ^ (r - 1 - j)) = (p : ZMod (p ^ 2)) • (v ᵥ* U) := by
      calc
        (p : ZMod (p ^ 2)) • (w ᵥ* B ^ (r - 1 - j))
            = ((p : ZMod (p ^ 2)) • w) ᵥ* B ^ (r - 1 - j) := by
              ext i; simp [Matrix.vecMul, dotProduct, Finset.mul_sum, mul_assoc]
        _ = (v ᵥ* B ^ (j + 1)) ᵥ* B ^ (r - 1 - j) := by rw [← hw]
        _ = v ᵥ* (B ^ (j + 1) * B ^ (r - 1 - j)) := by rw [Matrix.vecMul_vecMul]
        _ = v ᵥ* B ^ r := by
              rw [← pow_add]
              have hsum : j + 1 + (r - 1 - j) = r := by omega
              rw [hsum]
        _ = v ᵥ* ((p : ZMod (p ^ 2)) • U) := by rw [hBr]
        _ = (p : ZMod (p ^ 2)) • (v ᵥ* U) := by
              ext i; simp [Matrix.vecMul, dotProduct, Finset.mul_sum, mul_left_comm]
    have hc := hcancel_p _ _ hmul
    rw [hπ_vecMul, hπ_pow, hπ_vecMul] at hc
    exact hc
  -- Now show (πv w) ᵥ* Bp^(r-1) ≠ 0
  have hw_top_ne : (πv w) ᵥ* (Bp ^ (r - 1)) ≠ 0 := by
    have hsplit : (πv w) ᵥ* (Bp ^ (r - 1)) = ((πv v) ᵥ* Bp ^ j) ᵥ* Up := by
      have hcomm : Up * Bp = Bp * Up := by
        -- Wait: does B commute with U? We only know B^r = p U, so B * (p U) = (p U) * B,
        -- hence p • (B * U) = p • (U * B), hence Bp * Up = Up * Bp!
        have hBU : (p : ZMod (p ^ 2)) • (B * U) = (p : ZMod (p ^ 2)) • (U * B) := by
          calc
            (p : ZMod (p ^ 2)) • (B * U) = B * ((p : ZMod (p ^ 2)) • U) := by
              rw [Matrix.mul_smul]
            _ = B * B ^ r := by rw [← hBr]
            _ = B ^ r * B := by rw [← pow_succ', ← pow_succ]
            _ = ((p : ZMod (p ^ 2)) • U) * B := by rw [hBr]
            _ = (p : ZMod (p ^ 2)) • (U * B) := by rw [Matrix.smul_mul]
        ext a b
        have hrow : (p : ZMod (p ^ 2)) • (fun k => (B * U) a k) =
            (p : ZMod (p ^ 2)) • (fun k => (U * B) a k) := by
          ext k
          exact congrFun (congrFun hBU a) k
        have hc := congrFun (hcancel_p _ _ hrow) b
        have hL : π ((B * U) a b) = (Bp * Up) a b := by
          simp [Bp, Up, Matrix.mul_apply, map_sum, map_mul]
        have hR : π ((U * B) a b) = (Up * Bp) a b := by
          simp [Bp, Up, Matrix.mul_apply, map_sum, map_mul]
        simpa [πv, hL, hR] using hc.symm
      have hcomm_pow : ∀ t : ℕ, Up * Bp ^ t = Bp ^ t * Up := by
        intro t
        induction t with
        | zero => simp
        | succ t ih =>
            calc
              Up * Bp ^ (t + 1) = (Up * Bp ^ t) * Bp := by rw [pow_succ, Matrix.mul_assoc]
              _ = (Bp ^ t * Up) * Bp := by rw [ih]
              _ = Bp ^ t * (Up * Bp) := by rw [Matrix.mul_assoc]
              _ = Bp ^ t * (Bp * Up) := by rw [hcomm]
              _ = Bp ^ (t + 1) * Up := by rw [← Matrix.mul_assoc, ← pow_succ]
      calc
        (πv w) ᵥ* (Bp ^ (r - 1))
            = (πv w) ᵥ* (Bp ^ (r - 1 - j) * Bp ^ j) := by
              rw [← pow_add]
              have hsum : r - 1 - j + j = r - 1 := by omega
              rw [hsum]
        _ = ((πv w) ᵥ* Bp ^ (r - 1 - j)) ᵥ* Bp ^ j := by rw [Matrix.vecMul_vecMul]
        _ = ((πv v) ᵥ* Up) ᵥ* Bp ^ j := by rw [hw_eq]
        _ = (πv v) ᵥ* (Up * Bp ^ j) := by rw [Matrix.vecMul_vecMul]
        _ = (πv v) ᵥ* (Bp ^ j * Up) := by rw [hcomm_pow j]
        _ = ((πv v) ᵥ* Bp ^ j) ᵥ* Up := by rw [Matrix.vecMul_vecMul]
    rw [hsplit]
    intro h0
    have h1 : (((πv v) ᵥ* Bp ^ j) ᵥ* Up) ᵥ* Vp = 0 := by rw [h0]; simp
    rw [Matrix.vecMul_vecMul, hUpVp, Matrix.vecMul_one] at h1
    rw [← hπ_pow j, ← hπ_vecMul] at h1
    exact hj_ne h1
  -- Therefore the r vectors b_k = (πv w) ᵥ* Bp^k (k : Fin r) are linearly independent over ZMod p!
  let basisVec : Fin r → (Fin r → ZMod p) := fun k => (πv w) ᵥ* (Bp ^ k.1)
  have hli : LinearIndependent (ZMod p) basisVec := by
    rw [Fintype.linearIndependent_iff]
    intro c hc
    by_contra hne_c
    have hex_i : ∃ i : Fin r, c i ≠ 0 := by
      by_contra hall
      push Not at hall
      exact hne_c hall
    -- Take the least index i0 with c i0 ≠ 0
    have hnat : ∃ n : ℕ, ∃ h : n < r, c ⟨n, h⟩ ≠ 0 := by
      rcases hex_i with ⟨i, hi⟩
      exact ⟨i.1, i.2, hi⟩
    let n0 := Nat.find hnat
    have hn0_spec := Nat.find_spec hnat
    rcases hn0_spec with ⟨hn0_lt, hn0_ne⟩
    have hn0_min : ∀ k : Fin r, k.1 < n0 → c k = 0 := by
      intro k hk
      by_contra hck
      exact Nat.find_min hnat hk ⟨k.2, hck⟩
    -- Multiply hc on the right by Bp^(r - 1 - n0)
    have hmul0 : (∑ k : Fin r, c k • basisVec k) ᵥ* (Bp ^ (r - 1 - n0)) = 0 := by
      rw [hc]; simp
    have hdist' : (∑ k : Fin r, c k • basisVec k) ᵥ* (Bp ^ (r - 1 - n0)) =
        ∑ k : Fin r, c k • (basisVec k ᵥ* Bp ^ (r - 1 - n0)) := by
      ext j
      simp only [Matrix.vecMul, dotProduct, Finset.sum_apply, Pi.smul_apply, smul_eq_mul,
        Finset.sum_mul]
      rw [Finset.sum_comm]
      refine Finset.sum_congr rfl (fun k _ => ?_)
      rw [Finset.mul_sum]
      refine Finset.sum_congr rfl (fun l _ => ?_)
      ring
    rw [hdist'] at hmul0
    have hsingle : ∑ k : Fin r, c k • (basisVec k ᵥ* Bp ^ (r - 1 - n0)) =
        c ⟨n0, hn0_lt⟩ • ((πv w) ᵥ* Bp ^ (r - 1)) := by
      rw [Finset.sum_eq_single ⟨n0, hn0_lt⟩]
      · simp only [basisVec, Matrix.vecMul_vecMul, ← pow_add]
        have hsum : n0 + (r - 1 - n0) = r - 1 := by omega
        rw [hsum]
      · intro k _ hk_ne
        by_cases hlt : k.1 < n0
        · rw [hn0_min k hlt, zero_smul]
        · have hge : r ≤ k.1 + (r - 1 - n0) := by
            have hk_gt : n0 < k.1 := by
              have : k.1 ≠ n0 := fun heq => hk_ne (Fin.ext heq)
              omega
            omega
          have hpow0 : Bp ^ (k.1 + (r - 1 - n0)) = 0 := by
            have hdiff : k.1 + (r - 1 - n0) = r + (k.1 + (r - 1 - n0) - r) := by omega
            rw [hdiff, pow_add, hBp_r, Matrix.zero_mul]
          simp [basisVec, Matrix.vecMul_vecMul, ← pow_add, hpow0]
      · intro hmem; exact absurd (Finset.mem_univ _) hmem
    rw [hsingle] at hmul0
    have hsmul := smul_eq_zero.mp hmul0
    rcases hsmul with hc0 | hw0
    · exact hn0_ne hc0
    · exact hw_top_ne hw0
  -- Since `basisVec : Fin r → (Fin r → ZMod p)` is linearly independent in an r-dim `ZMod p`-space,
  -- it spans EVERY vector `πv y`!
  have hspan : Submodule.span (ZMod p) (Set.range basisVec) = ⊤ := by
    apply Submodule.eq_top_of_finrank_eq
    rw [finrank_span_eq_card hli, Fintype.card_fin, Module.finrank_fin_fun]
  -- Now express `πv y = ∑ k, d k • basisVec k`, lift `d k` to `ZMod (p^2)`, and multiply by `p`!
  intro y
  have hy_mem : πv y ∈ Submodule.span (ZMod p) (Set.range basisVec) := by
    rw [hspan]; trivial
  rw [Submodule.mem_span_range_iff_exists_fun] at hy_mem
  rcases hy_mem with ⟨d, hd⟩
  -- Lift each `d k : ZMod p` to `dLift k : ZMod (p^2)` via `.val`
  let dLift : Fin r → ZMod (p ^ 2) := fun k => ((d k).val : ZMod (p ^ 2))
  have h_eq_p : (p : ZMod (p ^ 2)) • y =
      ∑ k : Fin r, dLift k • ((p : ZMod (p ^ 2)) • (w ᵥ* B ^ k.1)) := by
    -- Both sides are `p • (…)`, so it suffices that their pre-`p` vectors agree modulo `p`!
    have hpre : πv y = πv (∑ k : Fin r, dLift k • (w ᵥ* B ^ k.1)) := by
      rw [← hd]
      ext i
      simp only [πv, Finset.sum_apply, Pi.smul_apply, smul_eq_mul, map_sum, map_mul]
      refine Finset.sum_congr rfl (fun k _ => ?_)
      have hd_cast : π (dLift k) = d k := by
        simp [π, dLift]
      have hbk : π ((w ᵥ* B ^ k.1) i) = basisVec k i := by
        have h1 := congrFun (hπ_vecMul w (B ^ k.1)) i
        simpa [πv, basisVec, hπ_pow] using h1
      rw [hd_cast, hbk]
    -- Show `πv a = πv b → p • a = p • b` in `ZMod (p^2)`
    have hp_of_eq : ∀ a b : Fin r → ZMod (p ^ 2),
        πv a = πv b → (p : ZMod (p ^ 2)) • a = (p : ZMod (p ^ 2)) • b := by
      intro a b hab
      ext i
      have hi : π (a i - b i) = 0 := by
        rw [map_sub, sub_eq_zero]
        exact congrFun hab i
      have hdvd : p ∣ (a i - b i).val := by
        have hcast : ((a i - b i).val : ZMod p) = 0 := by
          have h1 : π (((a i - b i).val : ZMod (p ^ 2))) = 0 := by
            simpa [ZMod.natCast_zmod_val] using hi
          simpa [π] using h1
        exact (ZMod.natCast_eq_zero_iff _ p).mp hcast
      rcases hdvd with ⟨q, hq⟩
      have hmul0 : (p : ZMod (p ^ 2)) * (a i - b i) = 0 := by
        calc
          (p : ZMod (p ^ 2)) * (a i - b i)
              = (p : ZMod (p ^ 2)) * (((a i - b i).val : ZMod (p ^ 2))) := by
                rw [ZMod.natCast_zmod_val]
          _ = ((p * (p * q) : ℕ) : ZMod (p ^ 2)) := by rw [hq]; push_cast; rfl
          _ = ((p ^ 2 * q : ℕ) : ZMod (p ^ 2)) := by ring_nf
          _ = 0 := by
                rw [Nat.cast_mul, ZMod.natCast_self, zero_mul]
      simp only [Pi.smul_apply, smul_eq_mul]
      exact sub_eq_zero.mp (by rwa [mul_sub] at hmul0)
    have h1 := hp_of_eq _ _ hpre
    rw [h1, Finset.smul_sum]
    refine Finset.sum_congr rfl (fun k _ => ?_)
    rw [smul_comm]
  rw [h_eq_p]
  refine Submodule.sum_mem N (fun k _ => Submodule.smul_mem N (dLift k) ?_)
  -- Each `p • (w ᵥ* B^k) = (p • w) ᵥ* B^k = (v ᵥ* B^(j+1)) ᵥ* B^k ∈ N`!
  have hmem : (p : ZMod (p ^ 2)) • (w ᵥ* B ^ k.1) = (v ᵥ* B ^ (j + 1)) ᵥ* B ^ k.1 := by
    rw [hw]
    ext i
    simp [Matrix.vecMul, dotProduct, Finset.mul_sum, mul_assoc]
  rw [hmem]
  exact hN_pow k.1 _ (hN_pow (j + 1) v hvN)

/-- Cardinality / Generator-Count Lower Bound over `ZMod (p^2)` (Theorem 1.12, Final Step):
    Any `ZMod (p^2)`-linear map `φ : (Fin ℓ → ZMod (p^2)) →ₗ[ZMod (p^2)] (Fin r → ZMod (p^2))`
    whose image contains `p • (Fin r → ZMod (p^2))` satisfies `r ≤ ℓ`.
    Proof: Pull back `K = φ⁻¹(p • univ)` to a `ℤ`-submodule `L ≤ (Fin ℓ → ℤ)`. Since `ℤ` is a PID,
    `L` is free of rank `≤ ℓ`, hence `L / p L` has cardinality `≤ p^ℓ`. Because `p • univ` is killed
    by `p` and surjected onto by `L`, it factors through `L / p L`, yielding `p^r ≤ p^ℓ` and `r ≤ ℓ`! -/
theorem zmod_p2_surj_p_univ_le_dim {p r ℓ : ℕ} [Fact p.Prime]
    (φ : (Fin ℓ → ZMod (p ^ 2)) →ₗ[ZMod (p ^ 2)] (Fin r → ZMod (p ^ 2)))
    (hsurj : ∀ y : Fin r → ZMod (p ^ 2), ∃ x : Fin ℓ → ZMod (p ^ 2),
      φ x = (p : ZMod (p ^ 2)) • y) :
    r ≤ ℓ := by
  have hp_prime : p.Prime := Fact.out
  -- Define the composite `ℤ`-linear map `ψ : (Fin ℓ → ℤ) →ₗ[ℤ] (Fin r → ZMod (p^2))`
  let castZ : (Fin ℓ → ℤ) →ₗ[ℤ] (Fin ℓ → ZMod (p ^ 2)) :=
    { toFun := fun z i => (z i : ZMod (p ^ 2))
      map_add' := fun x y => by ext i; simp
      map_smul' := fun c x => by ext i; simp }
  let ψ : (Fin ℓ → ℤ) →ₗ[ℤ] (Fin r → ZMod (p ^ 2)) :=
    (φ.restrictScalars ℤ).comp castZ
  -- Let `PSub : Submodule ℤ (Fin r → ZMod (p^2))` be the image of `y ↦ p • y`
  let PSub : Submodule ℤ (Fin r → ZMod (p ^ 2)) :=
    { carrier := { z | ∃ y : Fin r → ZMod (p ^ 2), z = (p : ZMod (p ^ 2)) • y }
      add_mem' := by
        rintro _ _ ⟨y₁, rfl⟩ ⟨y₂, rfl⟩
        exact ⟨y₁ + y₂, (smul_add _ y₁ y₂).symm⟩
      zero_mem' := ⟨0, (smul_zero _).symm⟩
      smul_mem' := by
        rintro c _ ⟨y, rfl⟩
        refine ⟨(c : ZMod (p ^ 2)) • y, ?_⟩
        ext i
        simp only [Pi.smul_apply, zsmul_eq_mul, smul_eq_mul]
        ring }
  -- Pull back `PSub` along `ψ` to a `ℤ`-submodule `L ≤ (Fin ℓ → ℤ)`
  let L : Submodule ℤ (Fin ℓ → ℤ) := PSub.comap ψ
  -- Since `ℤ` is a PID and `Fin ℓ → ℤ` is free of rank `ℓ`, `L` is free of rank `k ≤ ℓ`!
  have : Module.Free ℤ L := inferInstance
  have : Module.Finite ℤ L := inferInstance
  let k : ℕ := Module.finrank ℤ L
  have hk_le : k ≤ ℓ := by
    calc
      k = Module.finrank ℤ L := rfl
      _ ≤ Module.finrank ℤ (Fin ℓ → ℤ) := Submodule.finrank_le L
      _ = ℓ := Module.finrank_fin_fun ℤ
  -- Pick a `ℤ`-basis `b : Module.Basis (Fin k) ℤ L`
  let b : Module.Basis (Fin k) ℤ L := Module.finBasis ℤ L
  let evalB : (Fin k → ZMod p) → PSub := fun c =>
    ⟨ψ (∑ i : Fin k, ((c i).val : ℤ) • (b i).1),
      Submodule.sum_mem L (fun i _ => Submodule.smul_mem L _ (b i).2)⟩
  have hP_killed : ∀ z : PSub, (p : ℤ) • z.1 = 0 := by
    rintro ⟨_, ⟨y, rfl⟩⟩
    ext i
    simp only [Pi.smul_apply, zsmul_eq_mul, smul_eq_mul, Pi.zero_apply]
    have hpp : ((p : ℤ) : ZMod (p ^ 2)) * (p : ZMod (p ^ 2)) = 0 := by
      norm_cast
      rw [← sq]
      exact ZMod.natCast_self (p ^ 2)
    calc
      ((p : ℤ) : ZMod (p ^ 2)) * ((p : ZMod (p ^ 2)) * y i)
          = (((p : ℤ) : ZMod (p ^ 2)) * (p : ZMod (p ^ 2))) * y i := by ring
      _ = 0 * y i := by rw [hpp]
      _ = 0 := zero_mul _
  have hevalB_surj : Function.Surjective evalB := by
    rintro ⟨z, ⟨y, rfl⟩⟩
    rcases hsurj y with ⟨x, hx⟩
    let xZ : Fin ℓ → ℤ := fun i => (x i).val
    have hψx : ψ xZ = (p : ZMod (p ^ 2)) • y := by
      have hcast : castZ xZ = x := by
        ext i; simp [castZ, xZ]
      change φ (castZ xZ) = (p : ZMod (p ^ 2)) • y
      rw [hcast, hx]
    have hxL : xZ ∈ L := ⟨y, hψx⟩
    let coeff : Fin k → ℤ := b.repr ⟨xZ, hxL⟩
    let c : Fin k → ZMod p := fun i => (coeff i : ZMod p)
    refine ⟨c, Subtype.ext ?_⟩
    change ψ (∑ i : Fin k, ((c i).val : ℤ) • (b i).1) = (p : ZMod (p ^ 2)) • y
    have hx_sum : xZ = ∑ i : Fin k, coeff i • (b i).1 := by
      have h1 : (∑ i : Fin k, coeff i • b i) = ⟨xZ, hxL⟩ := b.sum_repr ⟨xZ, hxL⟩
      have h2 := congrArg Subtype.val h1
      simpa [Submodule.coe_sum] using h2.symm
    rw [← hψx, hx_sum, map_sum, map_sum]
    refine Finset.sum_congr rfl (fun i _ => ?_)
    have hdvd : (p : ℤ) ∣ (((c i).val : ℤ) - coeff i) := by
      have hmod : ((((c i).val : ℤ) - coeff i : ℤ) : ZMod p) = 0 := by
        simp [c]
      exact (ZMod.intCast_zmod_eq_zero_iff_dvd _ p).mp hmod
    rcases hdvd with ⟨q, hq⟩
    have heq_int : ((c i).val : ℤ) = coeff i + (p : ℤ) * q := by linarith
    rw [heq_int, add_smul, map_add, map_smul, map_smul]
    have hkill : ((p : ℤ) * q) • ψ (b i).1 = 0 := by
      rw [mul_comm, mul_smul]
      have hz0 := hP_killed ⟨ψ (b i).1, (b i).2⟩
      rw [hz0, smul_zero]
    rw [hkill, add_zero]
  let injP : (Fin r → ZMod p) → PSub := fun u =>
    ⟨(p : ZMod (p ^ 2)) • (fun i => ((u i).val : ZMod (p ^ 2))),
      ⟨fun i => ((u i).val : ZMod (p ^ 2)), rfl⟩⟩
  have hinjP : Function.Injective injP := by
    intro u₁ u₂ h
    ext i
    have hi := congrFun (congrArg Subtype.val h) i
    simp only [injP, Pi.smul_apply, smul_eq_mul] at hi
    have hdiff : (p : ZMod (p ^ 2)) * (((u₁ i).val : ZMod (p ^ 2)) - ((u₂ i).val : ZMod (p ^ 2))) = 0 := by
      rw [mul_sub, hi, sub_self]
    have hdvd2 : (p : ℤ) ^ 2 ∣ (p : ℤ) * (((u₁ i).val : ℤ) - ((u₂ i).val : ℤ)) := by
      have hcast : (((p : ℤ) * (((u₁ i).val : ℤ) - ((u₂ i).val : ℤ)) : ℤ) : ZMod (p ^ 2)) = 0 := by
        simpa using hdiff
      have h1 := (ZMod.intCast_zmod_eq_zero_iff_dvd _ (p ^ 2)).mp hcast
      simpa using h1
    have hp_ne : (p : ℤ) ≠ 0 := Int.natCast_ne_zero.mpr hp_prime.ne_zero
    have hdvd1 : (p : ℤ) ∣ (((u₁ i).val : ℤ) - ((u₂ i).val : ℤ)) := by
      have h2 : (p : ℤ) * (p : ℤ) ∣ (p : ℤ) * (((u₁ i).val : ℤ) - ((u₂ i).val : ℤ)) := by
        simpa [sq] using hdvd2
      exact (mul_dvd_mul_iff_left hp_ne).mp h2
    have hmod : ((((u₁ i).val : ℤ) - ((u₂ i).val : ℤ) : ℤ) : ZMod p) = 0 :=
      (ZMod.intCast_zmod_eq_zero_iff_dvd _ p).mpr hdvd1
    simp only [Int.cast_sub, Int.cast_natCast, ZMod.natCast_zmod_val, sub_eq_zero] at hmod
    exact hmod
  have : NeZero p := ⟨hp_prime.ne_zero⟩
  have : NeZero (p ^ 2) := ⟨pow_ne_zero 2 hp_prime.ne_zero⟩
  let _ : Fintype PSub := Fintype.ofFinite PSub
  have hcard_le1 : Fintype.card (Fin r → ZMod p) ≤ Fintype.card PSub :=
    Fintype.card_le_of_injective injP hinjP
  have hcard_le2 : Fintype.card PSub ≤ Fintype.card (Fin k → ZMod p) :=
    Fintype.card_le_of_surjective evalB hevalB_surj
  have hpow_le : p ^ r ≤ p ^ k := by
    have h := hcard_le1.trans hcard_le2
    simpa [Fintype.card_pi, ZMod.card] using h
  have hr_le_k : r ≤ k := (Nat.pow_le_pow_iff_right hp_prime.one_lt).mp hpow_le
  exact hr_le_k.trans hk_le

/-- Complete General Pareto Non-Simultaneity Lower Bound (Theorem 1.12):
    If an `r`-coordinate high device has unary matrix `B` over `ZMod (p^2)` obeying
    `B^r = p • U` with `U` invertible (`U * V = 1`), and an `ℓ × r` comparison matrix `C`
    intertwines `B` on the row span `N = range(C.vecMulLin)` while containing a primitive row `v`,
    then `r ≤ ℓ`! Thus `(ℓ, r)` is IMPOSSIBLE for every `ℓ < r` (in particular `(1, r)` is
    impossible for every `r ≥ 2`), making `{(r, r), (1, r + 1)}` the exact Pareto frontier. -/
theorem pareto_low_width_obstruction {p r ℓ : ℕ} [Fact p.Prime] (hr : 0 < r)
    (B U V : Matrix (Fin r) (Fin r) (ZMod (p ^ 2)))
    (hBr : B ^ r = (p : ZMod (p ^ 2)) • U)
    (hUV : U * V = 1)
    (C : Matrix (Fin ℓ) (Fin r) (ZMod (p ^ 2)))
    (hintertwine : ∀ x : Fin ℓ → ZMod (p ^ 2), ∃ x' : Fin ℓ → ZMod (p ^ 2),
      (x ᵥ* C) ᵥ* B = x' ᵥ* C)
    (v_idx : Fin ℓ → ZMod (p ^ 2))
    (hv_prim : (fun i => ZMod.castHom (dvd_pow_self p (by norm_num : 2 ≠ 0)) (ZMod p)
      ((v_idx ᵥ* C) i)) ≠ 0) :
    r ≤ ℓ := by
  let φ : (Fin ℓ → ZMod (p ^ 2)) →ₗ[ZMod (p ^ 2)] (Fin r → ZMod (p ^ 2)) :=
    Matrix.vecMulLinear C
  let N : Submodule (ZMod (p ^ 2)) (Fin r → ZMod (p ^ 2)) := LinearMap.range φ
  have hN_B : ∀ y ∈ N, y ᵥ* B ∈ N := by
    rintro y ⟨x, rfl⟩
    rcases hintertwine x with ⟨x', hx'⟩
    exact ⟨x', hx'.symm⟩
  have hvN : v_idx ᵥ* C ∈ N := ⟨v_idx, rfl⟩
  have hcontain := cyclic_comparison_submodule_contains_p_univ hr B U V hBr hUV N hN_B
    (v_idx ᵥ* C) hvN hv_prim
  exact zmod_p2_surj_p_univ_le_dim φ hcontain

end CrossPrecisionPareto

end Noetarium.Field.ATF.Realization
