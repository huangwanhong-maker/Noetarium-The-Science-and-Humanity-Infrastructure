import Mathlib.CategoryTheory.Functor.Basic
import Mathlib.CategoryTheory.NatTrans
import Mathlib.CategoryTheory.Types.Basic
import Mathlib.Data.Fin.Basic

/-!
# Noetarium.Category.Factorization

Machine-checked general theorems for categorical factorisation, quotient
recoverability, judgment sufficiency, contextual naturality (over Mathlib
`CategoryTheory`), update commutation, multi-step judgment preservation,
relational soundness, and trajectory non-realisability.

Corresponds to `kategoria::factorization` (finite C++20) lifted to arbitrary
(potentially infinite) spaces and categories in Lean 4 + Mathlib.
-/

universe u v w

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

/-! ## 2. Contextual Naturality of Factorization (Theorem 2.3 / Equation 8) -/

open CategoryTheory in
/-- For functors `H, R, A : C ⥤ Type w` and natural transformations `q : H ⟶ R`
    (componentwise surjective) and `j : H ⟶ A` that are constant on the fibers of `q`
    at every context `c : C`, there exists a **unique natural transformation**
    `π : R ⟶ A` satisfying `q ≫ π = j`. -/
theorem contextual_natural_factorization
    {C : Type u} [Category.{v} C]
    {H R A : C ⥤ Type w}
    (q : H ⟶ R) (j : H ⟶ A)
    (hSurj : ∀ c : C, Function.Surjective (fun h : H.obj c => q.app c h))
    (hKer : ∀ (c : C) (h₁ h₂ : H.obj c), q.app c h₁ = q.app c h₂ → j.app c h₁ = j.app c h₂) :
    ∃! π : R ⟶ A, q ≫ π = j := by
  have hEx : ∀ c : C, ∃! f : R.obj c → A.obj c, ∀ h : H.obj c, f (q.app c h) = j.app c h :=
    fun c => (existsUnique_factor_of_surjective (fun h => q.app c h) (fun h => j.app c h) (hSurj c)).mpr (hKer c)
  let πApp : ∀ c : C, R.obj c → A.obj c := fun c => Classical.choose (hEx c)
  have hπApp : ∀ (c : C) (h : H.obj c), πApp c (q.app c h) = j.app c h :=
    fun c => (Classical.choose_spec (hEx c)).1
  let π : R ⟶ A := {
    app := fun c => TypeCat.ofHom (πApp c)
    naturality := by
      intro c c' u
      ext r
      rcases hSurj c r with ⟨h, rfl⟩
      change πApp c' (R.map u (q.app c h)) = A.map u (πApp c (q.app c h))
      have hqNat : R.map u (q.app c h) = q.app c' (H.map u h) :=
        (NatTrans.naturality_apply q u h).symm
      have hjNat : A.map u (j.app c h) = j.app c' (H.map u h) :=
        (NatTrans.naturality_apply j u h).symm
      rw [hqNat, hπApp c' (H.map u h), hπApp c h, hjNat]
  }
  refine ⟨π, ?_, ?_⟩
  · ext c h
    exact hπApp c h
  · intro π' hπ'
    ext c r
    rcases hSurj c r with ⟨h, rfl⟩
    have h1 : π'.app c (q.app c h) = j.app c h := by
      have hc := congrArg (fun η : H ⟶ A => η.app c h) hπ'
      exact hc
    exact h1.trans (hπApp c h).symm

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

end Noetarium.Category
