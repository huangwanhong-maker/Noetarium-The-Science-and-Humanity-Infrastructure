import Mathlib.CategoryTheory.Functor.Basic
import Mathlib.CategoryTheory.NatTrans
import Mathlib.CategoryTheory.Types.Basic
import Mathlib.CategoryTheory.EpiMono
import Mathlib.Data.Fin.Basic

/-!
# Noetarium.Category.Factorization

Machine-checked general theorems for categorical factorisation, quotient
recoverability, judgment sufficiency, general epimorphism natural-transformation
assembly (over ANY target category `E`), coarsest behaviour-preserving stable
refinement (`FutureEq` / coalgebraic finality), finite depth-bounded refinement,
universal-algebra operation and equation descent, filtered relational survival
with detailed run witnesses, universal joint realisable archives, update
commutation, multi-step judgment preservation, relational soundness, and
trajectory non-realisability.

Corresponds to `kategoria::factorization` (finite C++20) lifted to arbitrary
(potentially infinite) spaces and categories in Lean 4 + Mathlib.
-/

universe u v w u₁ v₁ u₂ v₂ y z r

namespace Noetarium.Category

/-! ## 1. Feature Recoverability and Judgment Sufficiency (Theorems 2.1 & 2.2) -/

/-- Exact factorisation through a surjection (coequalizer of its kernel pair in `Type`).
    For surjective `e : H → S`, there exists a unique `d : S → R` with `d ∘ e = q`
    if and only if `e` identifies no pair of histories separated by `q`. -/
theorem existsUnique_factor_of_surjective {H S R : Type*}
    (e : H → S) (q : H → R) (hSurj : Function.Surjective e) :
    (∃! d : S → R, ∀ h : H, d (e h) = q h) ↔
      (∀ h₁ h₂ : H, e h₁ = e h₂ → q h₁ = q h₂) := by
  constructor
  · rintro ⟨d, hd, _⟩ h₁ h₂ heq
    rw [← hd h₁, ← hd h₂, heq]
  · intro hKer
    let d : S → R := fun s => q (Classical.choose (hSurj s))
    refine ⟨d, ?_, ?_⟩
    · intro h
      have hSpec : e (Classical.choose (hSurj (e h))) = e h :=
        Classical.choose_spec (hSurj (e h))
      exact hKer _ h hSpec
    · intro d' hd'
      funext s
      rcases hSurj s with ⟨h, rfl⟩
      rw [hd' h]
      have hSpec : e (Classical.choose (hSurj (e h))) = e h :=
        Classical.choose_spec (hSurj (e h))
      exact (hKer _ h hSpec).symm

/-- End-to-end factorisation: feature recoverability (`d ∘ e = q`) and judgment
    sufficiency (`π ∘ q = j`) compose to `π ∘ d ∘ e = j`. -/
theorem end_to_end_factorization {H S R A : Type*}
    {e : H → S} {q : H → R} {j : H → A} {d : S → R} {π : R → A}
    (hRec : ∀ h, d (e h) = q h)
    (hSuf : ∀ h, π (q h) = j h) :
    ∀ h : H, π (d (e h)) = j h := by
  intro h
  rw [hRec h, hSuf h]

/-! ## 2. Contextual Naturality of Factorization (General Target Category & `Type`) -/

open CategoryTheory in
/-- **General Target-Category Epimorphism Assembly:** for functors `X, O, D : C ⥤ E`
    into ANY category `E` (posets, sheaves, `Rel`, manifolds, `Type`, …), if `q : X ⟶ O`
    and `j : X ⟶ D` are natural transformations, every component `q.app c` is an epimorphism,
    and `d c : O.obj c ⟶ D.obj c` factors `j.app c` through `q.app c`, then the `d c`
    assemble into a **natural transformation** `O ⟶ D` (using ZERO custom or choice axioms). -/
def assemble_epi
    {C : Type u₁} [Category.{v₁} C] {E : Type u₂} [Category.{v₂} E]
    {X O D : C ⥤ E}
    (q : X ⟶ O) (j : X ⟶ D) [∀ c, Epi (q.app c)]
    (d : ∀ c, O.obj c ⟶ D.obj c)
    (hFac : ∀ c, q.app c ≫ d c = j.app c) :
    O ⟶ D where
  app := d
  naturality := by
    intro c c' f
    apply (cancel_epi (q.app c)).mp
    calc
      q.app c ≫ (O.map f ≫ d c') = (q.app c ≫ O.map f) ≫ d c' :=
        (Category.assoc _ _ _).symm
      _ = (X.map f ≫ q.app c') ≫ d c' := by rw [q.naturality f]
      _ = X.map f ≫ j.app c' := by rw [Category.assoc, hFac c']
      _ = j.app c ≫ D.map f := j.naturality f
      _ = q.app c ≫ (d c ≫ D.map f) := by rw [← Category.assoc, hFac c]

open CategoryTheory in
/-- **Uniqueness of Natural Factor through Pointwise Epimorphisms** in ANY category `E`. -/
theorem factor_unique_epi
    {C : Type u₁} [Category.{v₁} C] {E : Type u₂} [Category.{v₂} E]
    {X O D : C ⥤ E}
    (q : X ⟶ O) (j : X ⟶ D) [∀ c, Epi (q.app c)]
    (k l : O ⟶ D) (hk : q ≫ k = j) (hl : q ≫ l = j) :
    k = l := by
  ext c
  apply (cancel_epi (q.app c)).mp
  have hkc : q.app c ≫ k.app c = j.app c := congrArg (fun η : X ⟶ D => η.app c) hk
  have hlc : q.app c ≫ l.app c = j.app c := congrArg (fun η : X ⟶ D => η.app c) hl
  exact hkc.trans hlc.symm

open CategoryTheory in
/-- For functors `H, R, A : C ⥤ Type w` and natural transformations `q : H ⟶ R`
    (componentwise surjective) and `j : H ⟶ A`, fiber constancy at every context `c : C`
    is **equivalent** to the existence of a unique natural transformation `π : R ⟶ A`
    with `q ≫ π = j`. -/
theorem natural_factor_iff
    {C : Type u} [Category.{v} C]
    {H R A : C ⥤ Type w}
    (q : H ⟶ R) (j : H ⟶ A)
    (hSurj : ∀ c : C, Function.Surjective (fun h : H.obj c => q.app c h)) :
    (∀ (c : C) (h₁ h₂ : H.obj c), q.app c h₁ = q.app c h₂ → j.app c h₁ = j.app c h₂) ↔
      ∃! π : R ⟶ A, q ≫ π = j := by
  constructor
  · intro hKer
    haveI : ∀ c, Epi (q.app c) := fun c => (CategoryTheory.epi_iff_surjective (q.app c)).2 (hSurj c)
    let d : ∀ c, R.obj c ⟶ A.obj c := fun c =>
      TypeCat.ofHom (fun r => j.app c (Classical.choose (hSurj c r)))
    have hFac : ∀ c, q.app c ≫ d c = j.app c := by
      intro c
      ext h
      exact hKer c _ h (Classical.choose_spec (hSurj c (q.app c h)))
    let π := assemble_epi q j d hFac
    refine ⟨π, ?_, ?_⟩
    · ext c h
      exact congrArg (fun f : H.obj c ⟶ A.obj c => f h) (hFac c)
    · intro π' hπ'
      apply factor_unique_epi q j π' π hπ'
      ext c h
      exact congrArg (fun f : H.obj c ⟶ A.obj c => f h) (hFac c)
  · rintro ⟨π, hπ, _⟩ c h₁ h₂ heq
    have h1 : π.app c (q.app c h₁) = j.app c h₁ := congrArg (fun η : H ⟶ A => η.app c h₁) hπ
    have h2 : π.app c (q.app c h₂) = j.app c h₂ := congrArg (fun η : H ⟶ A => η.app c h₂) hπ
    rw [← h1, ← h2, heq]

open CategoryTheory in
/-- Convenience implication form of `natural_factor_iff` (preserved for compatibility). -/
theorem contextual_natural_factorization
    {C : Type u} [Category.{v} C]
    {H R A : C ⥤ Type w}
    (q : H ⟶ R) (j : H ⟶ A)
    (hSurj : ∀ c : C, Function.Surjective (fun h : H.obj c => q.app c h))
    (hKer : ∀ (c : C) (h₁ h₂ : H.obj c), q.app c h₁ = q.app c h₂ → j.app c h₁ = j.app c h₂) :
    ∃! π : R ⟶ A, q ≫ π = j :=
  (natural_factor_iff q j hSurj).mp hKer

/-! ## 3. Update Commutation and Multi-Step Judgment Preservation (Theorem 2.4 / Eq. 6) -/

/-- Exact condition for a state update `T : H → H` to descend deterministically
    through a surjective feature map `q : H → R` as `q ∘ T = T̄ ∘ q`. -/
theorem existsUnique_update_factor {H R : Type*}
    (q : H → R) (T : H → H) (hSurj : Function.Surjective q) :
    (∃! Tbar : R → R, ∀ h : H, q (T h) = Tbar (q h)) ↔
      (∀ h₁ h₂ : H, q h₁ = q h₂ → q (T h₁) = q (T h₂)) := by
  have h := existsUnique_factor_of_surjective q (fun x => q (T x)) hSurj
  constructor
  · intro ⟨Tbar, hComm, hUniq⟩
    exact h.mp ⟨Tbar, fun x => (hComm x).symm, fun Tbar' h' => hUniq Tbar' (fun x => (h' x).symm)⟩
  · intro hKer
    rcases h.mpr hKer with ⟨Tbar, hComm, hUniq⟩
    exact ⟨Tbar, fun x => (hComm x).symm, fun Tbar' h' => hUniq Tbar' (fun x => (h' x).symm)⟩

/-- Apply a list of updates in chronological order `[T₁, T₂, …, Tₙ]`. -/
def applyUpdates {α : Type*} : List (α → α) → α → α
  | [], x => x
  | T :: rest, x => applyUpdates rest (T x)

/-- Inductive multi-step commutation: if each step commutes (`q (T h) = T̄ (q h)`),
    then applying any finite sequence of updates commutes with `q`. -/
theorem update_sequence_commutes {H R : Type*}
    (q : H → R) :
    ∀ (steps : List ((H → H) × (R → R))),
      (∀ p ∈ steps, ∀ h : H, q (p.1 h) = p.2 (q h)) →
      ∀ h : H, q (applyUpdates (steps.map Prod.fst) h) =
               applyUpdates (steps.map Prod.snd) (q h)
  | [], _, _ => rfl
  | (T, Tbar) :: rest, hAll, h => by
    simp only [List.map_cons, applyUpdates]
    have hHead : q (T h) = Tbar (q h) := hAll (T, Tbar) (List.mem_cons_self ..) h
    have hTail : ∀ p ∈ rest, ∀ x : H, q (p.1 x) = p.2 (q x) :=
      fun p hp => hAll p (List.mem_cons_of_mem _ hp)
    rw [← hHead]
    exact update_sequence_commutes q rest hTail (T h)

/-- Multi-step judgment preservation (Equation 6 of the design record):
    if `J = π ∘ q` and every update commutes with `q`, then judgment after any
    sequence of updates agrees with running the represented updates on `R`. -/
theorem update_sequence_judgment_preservation {H R A : Type*}
    (q : H → R) (J : H → A) (π : R → A)
    (hSuf : ∀ h : H, J h = π (q h))
    (steps : List ((H → H) × (R → R)))
    (hComm : ∀ p ∈ steps, ∀ h : H, q (p.1 h) = p.2 (q h)) :
    ∀ h : H, J (applyUpdates (steps.map Prod.fst) h) =
             π (applyUpdates (steps.map Prod.snd) (q h)) := by
  intro h
  rw [hSuf, update_sequence_commutes q steps hComm h]

/-! ## 4. Relational Soundness and Verified Three-State Counterexample (Theorem 2.5) -/

/-- Minimal sound abstract transition relation on `R` induced by `q : H → R` and `T : H → H`. -/
def minimalRelationalUpdate {H R : Type*} (q : H → R) (T : H → H) (r₁ r₂ : R) : Prop :=
  ∃ h : H, q h = r₁ ∧ q (T h) = r₂

/-- Relational soundness: `q ∘ T ⊆ T̄_min ∘ q` holds unconditionally for all `q, T`. -/
theorem minimalRelationalUpdate_sound {H R : Type*} (q : H → R) (T : H → H) :
    ∀ h : H, minimalRelationalUpdate q T (q h) (q (T h)) :=
  fun h => ⟨h, rfl, rfl⟩

/-- An abstract trajectory `r₀ → r₁ → r₂` of length 2 is concretely realisable if
    some initial history `h₀` projects to `(r₀, r₁, r₂)` under `(id, T, T²)`. -/
def RealizablePath2 {H R : Type*} (q : H → R) (T : H → H) (r₀ r₁ r₂ : R) : Prop :=
  ∃ h₀ : H, q h₀ = r₀ ∧ q (T h₀) = r₁ ∧ q (T (T h₀)) = r₂

namespace ThreeStateCounterexample

/-- Concrete three-state projection `q : Fin 3 → Fin 2` (`a, b ↦ 0; c ↦ 1`). -/
def qEx : Fin 3 → Fin 2
  | ⟨0, _⟩ => 0
  | ⟨1, _⟩ => 0
  | ⟨2, _⟩ => 1

/-- Concrete update `T : Fin 3 → Fin 3` (`a ↦ a; b ↦ c; c ↦ c`). -/
def tEx : Fin 3 → Fin 3
  | ⟨0, _⟩ => 0
  | ⟨1, _⟩ => 2
  | ⟨2, _⟩ => 2

/-- Formally verified counterexample: NO deterministic `T̄ : Fin 2 → Fin 2` makes
    the update square `qEx ∘ tEx = T̄ ∘ qEx` commute. -/
theorem no_deterministic_update :
    ¬ ∃ Tbar : Fin 2 → Fin 2, ∀ h : Fin 3, qEx (tEx h) = Tbar (qEx h) := by
  rintro ⟨Tbar, hComm⟩
  have h0 : qEx (tEx 0) = Tbar (qEx 0) := hComm 0
  have h1 : qEx (tEx 1) = Tbar (qEx 1) := hComm 1
  have hq : qEx 0 = qEx 1 := rfl
  rw [hq] at h0
  have heq : qEx (tEx 0) = qEx (tEx 1) := h0.trans h1.symm
  exact absurd heq (by decide)

/-- The abstract trajectory `0 → 0 → 1` IS permitted step-by-step by `minimalRelationalUpdate`... -/
theorem path_0_0_1_permitted_stepwise :
    minimalRelationalUpdate qEx tEx 0 0 ∧
    minimalRelationalUpdate qEx tEx 0 1 :=
  ⟨⟨0, rfl, rfl⟩, ⟨1, rfl, rfl⟩⟩

/-- ...yet `0 → 0 → 1` is SPURIOUS: no concrete trajectory in `Fin 3` realises it! -/
theorem path_0_0_1_spurious :
    ¬ RealizablePath2 qEx tEx 0 0 1 := by
  rintro ⟨⟨k, hk⟩, h0, h1, h2⟩
  match k, hk with
  | 0, _ => simp [qEx, tEx] at h2
  | 1, _ => simp [qEx, tEx] at h1
  | 2, _ => simp [qEx, tEx] at h0

end ThreeStateCounterexample

/-! ## 5. Coarsest Stable Refinement Quotient & Depth-Bounded Partition Refinement -/

/-- Chronologically ordered typed procedural path over a directed graph `(C, E)`. -/
inductive TypedPath {C : Type u} (E : C → C → Type v) : C → C → Type (max u v) where
  | nil (c : C) : TypedPath E c c
  | cons {c d e : C} : E c d → TypedPath E d e → TypedPath E c e

namespace TypedPath

def append {C : Type u} {E : C → C → Type v} :
    {c d e : C} → TypedPath E c d → TypedPath E d e → TypedPath E c e
  | _, _, _, .nil _, q => q
  | _, _, _, .cons a p, q => .cons a (append p q)

def length {C : Type u} {E : C → C → Type v} : {c d : C} → TypedPath E c d → Nat
  | _, _, .nil _ => 0
  | _, _, .cons _ p => (length p).succ

def eval {C : Type u} {E : C → C → Type v} {X : C → Type w}
    (step : ∀ i j : C, E i j → X i → X j) :
    {c d : C} → TypedPath E c d → X c → X d
  | _, _, .nil _, x => x
  | _, _, .cons a p, x => eval step p (step _ _ a x)

theorem eval_append {C : Type u} {E : C → C → Type v} {X : C → Type w}
    (step : ∀ i j : C, E i j → X i → X j)
    {c d e : C} (p : TypedPath E c d) (q : TypedPath E d e) (x : X c) :
    eval step (append p q) x = eval step q (eval step p x) := by
  induction p with
  | nil => rfl
  | cons a p ih => exact ih q (step _ _ a x)

theorem eval_natural {C : Type u} {E : C → C → Type v} {X : C → Type w} {O : C → Type y}
    (step : ∀ i j : C, E i j → X i → X j)
    (low : ∀ i j : C, E i j → O i → O j) (q : ∀ i, X i → O i)
    (h : ∀ {i j} (a : E i j) x, q j (step _ _ a x) = low _ _ a (q i x))
    {c d : C} (p : TypedPath E c d) (x : X c) :
    q d (eval step p x) = eval low p (q c x) := by
  induction p with
  | nil => rfl
  | cons a p ih => exact (ih (step _ _ a x)).trans (congrArg (eval low p) (h a x))

end TypedPath

section StableRefinement

variable {C : Type u} {E : C → C → Type v} {X : C → Type w} {D : C → Type z}
variable (step : ∀ i j : C, E i j → X i → X j) (read : ∀ i, X i → D i)

/-- Behavioural equivalence under ALL finite typed continuations (coalgebraic finality). -/
def FutureEq {c : C} (x y : X c) : Prop :=
  ∀ {d : C} (p : TypedPath E c d),
    read d (TypedPath.eval step p x) = read d (TypedPath.eval step p y)

theorem future_equivalence (c : C) :
    Equivalence (fun x y : X c => FutureEq step read x y) :=
  ⟨fun _ _ _ => rfl,
   fun h _ p => (h p).symm,
   fun h k _ p => (h p).trans (k p)⟩

theorem future_read {c : C} {x y : X c} (h : FutureEq step read x y) :
    read c x = read c y := h (.nil c)

theorem future_step {c d : C} (a : E c d) {x y : X c}
    (h : FutureEq step read x y) :
    FutureEq step read (step _ _ a x) (step _ _ a y) :=
  fun p => h (.cons a p)

/-- Every transition-stable relation respecting present readouts is contained in `FutureEq`. -/
theorem greatest_stable (R : ∀ c, X c → X c → Prop)
    (hread : ∀ {c} {x y : X c}, R c x y → read c x = read c y)
    (hstep : ∀ {c d} (a : E c d) {x y : X c}, R c x y → R d (step _ _ a x) (step _ _ a y))
    {c : C} {x y : X c} (h : R c x y) : FutureEq step read x y := by
  intro d p
  induction p with
  | nil => exact hread h
  | cons a p ih => exact ih (hstep a h)

def futureSetoid (c : C) : Setoid (X c) where
  r := FutureEq step read
  iseqv := future_equivalence step read c

def futureQuot (c : C) := Quotient (futureSetoid step read c)

def futureClass {c : C} (x : X c) : futureQuot step read c :=
  Quotient.mk (futureSetoid step read c) x

def quotientRead (c : C) : futureQuot step read c → D c :=
  Quotient.lift (read c) (fun _ _ h => future_read step read h)

def quotientStep {c d : C} (a : E c d) :
    futureQuot step read c → futureQuot step read d :=
  Quotient.lift (fun x => futureClass step read (step _ _ a x))
    (fun _ _ h => Quotient.sound (future_step step read a h))

theorem futureClass_surj (c : C) : Function.Surjective (futureClass step read (c := c)) := by
  intro z
  induction z using Quotient.inductionOn with
  | _ x => exact ⟨x, rfl⟩

/-- **Universal Coarsest Stable Refinement Theorem:** every surjective, transition-stable,
    readout-preserving summary `(r, lower, value)` maps uniquely and surjectively onto
    `futureQuot`, commuting with both steps and readouts. -/
theorem stable_summary {T : C → Type y} (r : ∀ c, X c → T c)
    (rSurj : ∀ c, Function.Surjective (r c))
    (lower : ∀ c d, E c d → T c → T d) (value : ∀ c, T c → D c)
    (hstep : ∀ c d (a : E c d) x, lower c d a (r c x) = r d (step c d a x))
    (hvalue : ∀ c (x : X c), value c (r c x) = read c x) :
    ∃ h : ∀ c, T c → futureQuot step read c,
      (∀ c x, h c (r c x) = futureClass step read x) ∧
      (∀ c, Function.Surjective (h c)) ∧
      (∀ c d (a : E c d) t, h d (lower c d a t) = quotientStep step read a (h c t)) ∧
      (∀ c t, quotientRead step read c (h c t) = value c t) ∧
      (∀ h' : ∀ c, T c → futureQuot step read c,
        (∀ c x, h' c (r c x) = futureClass step read x) → h' = h) := by
  have canDescend (c : C) : ∀ x y : X c, r c x = r c y → futureClass step read x = futureClass step read y := by
    intro x y hxy
    apply Quotient.sound
    refine greatest_stable step read (fun i a b => r i a = r i b) ?_ ?_ hxy
    · intro i a b hab
      exact (hvalue i a).symm.trans ((congrArg (value i) hab).trans (hvalue i b))
    · intro i j a x y hab
      exact (hstep i j a x).symm.trans ((congrArg (lower i j a) hab).trans (hstep i j a y))
  let h : ∀ c, T c → futureQuot step read c := fun c t =>
    futureClass step read (Classical.choose (rSurj c t))
  have hFac : ∀ c x, h c (r c x) = futureClass step read x := fun c x =>
    canDescend c _ x (Classical.choose_spec (rSurj c (r c x)))
  refine ⟨h, hFac, ?_, ?_, ?_, ?_⟩
  · intro c z
    rcases futureClass_surj step read c z with ⟨x, rfl⟩
    exact ⟨r c x, hFac c x⟩
  · intro c d a t
    rcases rSurj c t with ⟨x, rfl⟩
    rw [hstep, hFac, hFac]
    rfl
  · intro c t
    rcases rSurj c t with ⟨x, rfl⟩
    rw [hFac, hvalue]
    rfl
  · intro h' hf
    funext c t
    rcases rSurj c t with ⟨x, rfl⟩
    exact (hf c x).trans (hFac c x).symm

/-- Depth-`n` partition refinement relation underlying finite coarsest-refinement computation. -/
def atDepth : Nat → (c : C) → X c → X c → Prop
  | 0, c, x, y => read c x = read c y
  | n + 1, c, x, y => read c x = read c y ∧
      ∀ d (a : E c d), atDepth n d (step c d a x) (step c d a y)

def boundedAgreement (n : Nat) (c : C) (x y : X c) : Prop :=
  ∀ {d : C} (p : TypedPath E c d), TypedPath.length p ≤ n →
    read d (TypedPath.eval step p x) = read d (TypedPath.eval step p y)

theorem atDepth_iff (n : Nat) (c : C) (x y : X c) :
    atDepth step read n c x y ↔ boundedAgreement step read n c x y := by
  induction n generalizing c with
  | zero =>
    constructor
    · intro h d p hp
      cases p with
      | nil => exact h
      | cons _ _ => exact False.elim (Nat.not_succ_le_zero _ hp)
    · intro h
      exact h (.nil c) (Nat.le_refl _)
  | succ n ih =>
    constructor
    · rintro ⟨now, later⟩ d p hp
      cases p with
      | nil => exact now
      | cons a tail => exact (ih _ _ _).mp (later _ a) tail (Nat.le_of_succ_le_succ hp)
    · intro h
      refine ⟨h (.nil c) (Nat.zero_le _), ?_⟩
      intro d a
      apply (ih _ _ _).mpr
      intro e tail hlen
      exact h (.cons a tail) (Nat.succ_le_succ hlen)

theorem all_depths_iff (c : C) (x y : X c) :
    (∀ n, atDepth step read n c x y) ↔ FutureEq step read x y := by
  constructor
  · intro h d p
    exact (atDepth_iff step read (TypedPath.length p) c x y).mp (h _) p (Nat.le_refl _)
  · intro h n
    exact (atDepth_iff step read n c x y).mpr (fun p _ => h p)

end StableRefinement

/-! ## 6. Universal-Algebra Operation & Equation Descent -/

/-- Exact congruence criterion for an arbitrary `I`-ary operation `op : (I → S) → S`
    to descend uniquely along a surjective readout `r : S → K`. -/
theorem operation_descent_iff {I : Type y} {S : Type u} {K : Type v}
    (r : S → K) (hr : Function.Surjective r) (op : (I → S) → S) :
    (∀ xs ys : I → S, (∀ i, r (xs i) = r (ys i)) → r (op xs) = r (op ys)) ↔
      ∃! low : (I → K) → K, ∀ xs : I → S, low (fun i => r (xs i)) = r (op xs) := by
  let mapTuple : (I → S) → (I → K) := fun xs i => r (xs i)
  have hSurjTuple : Function.Surjective mapTuple := by
    intro ks
    exact ⟨fun i => Classical.choose (hr (ks i)),
      funext (fun i => Classical.choose_spec (hr (ks i)))⟩
  have lift := existsUnique_factor_of_surjective mapTuple (fun xs => r (op xs)) hSurjTuple
  constructor
  · intro h
    exact lift.mpr (fun xs ys heq => h xs ys (fun i => congrFun heq i))
  · intro hEx xs ys heq
    exact lift.mp hEx xs ys (funext heq)

/-- Finite algebraic terms over an arbitrary finitary signature `(Sym, arity)`. -/
inductive AlgTerm (Sym : Type u) (arity : Sym → Nat) (V : Type v) where
  | var (v : V)
  | node (f : Sym) (args : Fin (arity f) → AlgTerm Sym arity V)

def AlgTerm.eval {Sym : Type u} {arity : Sym → Nat} {V : Type v} {S : Type w}
    (op : (f : Sym) → (Fin (arity f) → S) → S) (val : V → S) :
    AlgTerm Sym arity V → S
  | .var v => val v
  | .node f args => op f (fun k => eval op val (args k))

/-- If every primitive operation descends along `r : S → K`, then EVERY finite term
    commutes with `r`. -/
theorem algTerm_preserved {Sym : Type u} {arity : Sym → Nat} {V : Type v} {S : Type w} {K : Type z}
    (r : S → K) (op : (f : Sym) → (Fin (arity f) → S) → S)
    (low : (f : Sym) → (Fin (arity f) → K) → K)
    (h : ∀ f xs, low f (fun k => r (xs k)) = r (op f xs))
    (val : V → S) (t : AlgTerm Sym arity V) :
    AlgTerm.eval low (fun v => r (val v)) t = r (AlgTerm.eval op val t) := by
  induction t with
  | var => rfl
  | node f args ih =>
    exact (congrArg (low f) (funext ih)).trans (h f _)

/-- Every equational law valid on `S` transfers automatically to the quotient image `K`. -/
theorem equation_transferred {Sym : Type u} {arity : Sym → Nat} {V : Type v} {S : Type w} {K : Type z}
    (r : S → K) (hr : Function.Surjective r)
    (op : (f : Sym) → (Fin (arity f) → S) → S)
    (low : (f : Sym) → (Fin (arity f) → K) → K)
    (h : ∀ f xs, low f (fun k => r (xs k)) = r (op f xs))
    (t₁ t₂ : AlgTerm Sym arity V)
    (hEqn : ∀ val : V → S, AlgTerm.eval op val t₁ = AlgTerm.eval op val t₂)
    (w : V → K) :
    AlgTerm.eval low w t₁ = AlgTerm.eval low w t₂ := by
  let val : V → S := fun v => Classical.choose (hr (w v))
  have hLift : (fun v => r (val v)) = w := funext (fun v => Classical.choose_spec (hr (w v)))
  rw [← hLift]
  exact (algTerm_preserved r op low h val t₁).trans
    ((congrArg r (hEqn val)).trans (algTerm_preserved r op low h val t₂).symm)

/-! ## 7. Filtered Relational Survival & Universal Joint Realisable Archive -/

/-- A finite typed procedural schedule carrying an arbitrary evidentiary filter at each stage. -/
inductive FilteredSchedule {C : Type u} (E : C → C → Type v) (X : C → Type w) (i : C) :
    C → Type (max u v w) where
  | start (filter : X i → Prop) : FilteredSchedule E X i i
  | snoc {c d : C} (prior : FilteredSchedule E X i c) (event : E c d)
      (filter : X d → Prop) : FilteredSchedule E X i d

/-- Inductive set of surviving states at the endpoint of a filtered relational schedule. -/
def survives {C : Type u} {E : C → C → Type v} {X : C → Type w} {i : C}
    (rel : ∀ c d, E c d → X c → X d → Prop) (initial : X i → Prop) :
    {c : C} → FilteredSchedule E X i c → X c → Prop
  | _, .start filter, x => initial x ∧ filter x
  | _, .snoc prior event filter, y =>
      filter y ∧ ∃ x, survives rel initial prior x ∧ rel _ _ event x y

/-- An explicit concrete run witnessing every predecessor, transition, and stage filter. -/
inductive DetailedRun {C : Type u} {E : C → C → Type v} {X : C → Type w} {i : C}
    (rel : ∀ c d, E c d → X c → X d → Prop) (initial : X i → Prop) :
    {c : C} → FilteredSchedule E X i c → X c → Type (max u v w) where
  | start {h : X i → Prop} (x : X i) : initial x → h x → DetailedRun rel initial (.start h) x
  | snoc {c d : C} {prior : FilteredSchedule E X i c} {event : E c d} {filter : X d → Prop}
      {x : X c} {y : X d} : DetailedRun rel initial prior x → rel c d event x y → filter y →
        DetailedRun rel initial (.snoc prior event filter) y

/-- **Filtered Relational Survival Theorem:** an endpoint state survives if and only if
    there exists a full concrete `DetailedRun` respecting every earlier stage filter. -/
theorem survives_iff {C : Type u} {E : C → C → Type v} {X : C → Type w} {i c : C}
    (rel : ∀ a b, E a b → X a → X b → Prop) (initial : X i → Prop)
    (p : FilteredSchedule E X i c) (y : X c) :
    survives rel initial p y ↔ Nonempty (DetailedRun rel initial p y) := by
  induction p with
  | start h =>
    constructor
    · rintro ⟨hi, hh⟩; exact ⟨.start y hi hh⟩
    · rintro ⟨w⟩; cases w with | start _ hi hh => exact ⟨hi, hh⟩
  | snoc prior a filter ih =>
    constructor
    · rintro ⟨hy, x, hx, hxy⟩
      obtain ⟨w⟩ := (ih x).mp hx
      exact ⟨.snoc w hxy hy⟩
    · rintro ⟨w⟩
      cases w with
      | snoc witness hxy hy => exact ⟨hy, _, (ih _).mpr ⟨witness⟩, hxy⟩

/-- **Joint Realisable Archive:** pairs `(a x, b x)` witnessed by a single common history `x`
    (eliminating spurious cross-combinations of independent projections). -/
def JointArchive {S : Type u} {A : Type v} {B : Type w} (a : S → A) (b : S → B) :=
  { v : A × B // ∃ x, a x = v.1 ∧ b x = v.2 }

theorem joint_universal {S : Type u} {A : Type v} {B : Type w} {T : Type z}
    (a : S → A) (b : S → B) (r : S → T) (hSurj : Function.Surjective r)
    (left : T → A) (right : T → B)
    (ha : ∀ x, left (r x) = a x) (hb : ∀ x, right (r x) = b x) :
    ∃! h : T → JointArchive a b, ∀ t, (h t).val = (left t, right t) := by
  have valid (t : T) : ∃ x, a x = left t ∧ b x = right t := by
    rcases hSurj t with ⟨x, rfl⟩
    exact ⟨x, (ha x).symm, (hb x).symm⟩
  refine ⟨fun t => ⟨(left t, right t), valid t⟩, fun _ => rfl, ?_⟩
  intro g hg
  funext t
  exact Subtype.ext (hg t)

end Noetarium.Category
