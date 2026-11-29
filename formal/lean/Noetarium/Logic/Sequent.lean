import Noetarium.Kernel.Verdict

/-!
# Noetarium.Logic.Sequent

Formalisation of interpretation-indexed derivability (`Γ ⊢_ι φ`) and the three
normative standings (`Clear`, `Arguable`, `Untenable`) over an admissible family
of interpretations, mirroring `apodeixis::interpretation`.
-/

universe u

namespace Noetarium.Logic

/-- Abstract entailment relation indexed by an interpretation `ι : Interp`
    between a premise `Γ` and a conclusion `φ`. -/
def EntailsUnder {Interp : Type u} (holdsAt : Interp → Prop → Prop)
    (ι : Interp) (Γ φ : Prop) : Prop :=
  holdsAt ι Γ → holdsAt ι φ

/-- A conclusion `φ` is *clear* over admissible interpretations `A` (Hart's core)
    when it follows under every admissible interpretation. -/
def IsClear {Interp : Type u} (entails : Interp → Prop) (admissible : Interp → Prop) : Prop :=
  ∀ ι, admissible ι → entails ι

/-- A conclusion `φ` is *arguable* over admissible interpretations `A` (penumbra)
    when it follows under at least one admissible interpretation. -/
def IsArguable {Interp : Type u} (entails : Interp → Prop) (admissible : Interp → Prop) : Prop :=
  ∃ ι, admissible ι ∧ entails ι

/-- A conclusion `φ` is *untenable* over admissible interpretations `A` when it
    follows under no admissible interpretation. -/
def IsUntenable {Interp : Type u} (entails : Interp → Prop) (admissible : Interp → Prop) : Prop :=
  ∀ ι, admissible ι → ¬ entails ι

/-- When at least one admissible interpretation exists, every clear conclusion is arguable. -/
theorem clear_implies_arguable_of_nonempty {Interp : Type u}
    {entails admissible : Interp → Prop}
    (hNonempty : ∃ ι, admissible ι)
    (hClear : IsClear entails admissible) :
    IsArguable entails admissible := by
  rcases hNonempty with ⟨ι, hι⟩
  exact ⟨ι, hι, hClear ι hι⟩

/-- Untenable is the exact negation of arguable. -/
theorem untenable_iff_not_arguable {Interp : Type u}
    {entails admissible : Interp → Prop} :
    IsUntenable entails admissible ↔ ¬ IsArguable entails admissible := by
  constructor
  · intro hU ⟨ι, hA, hE⟩
    exact hU ι hA hE
  · intro hNotA ι hA hE
    exact hNotA ⟨ι, hA, hE⟩

/-- Narrowing the admissible set (e.g. via a binding interpretive ruling) preserves
    both `IsClear` and `IsUntenable`. -/
theorem clear_mono_admissible {Interp : Type u}
    {entails adm₁ adm₂ : Interp → Prop}
    (hSub : ∀ ι, adm₂ ι → adm₁ ι)
    (hClear : IsClear entails adm₁) :
    IsClear entails adm₂ :=
  fun ι h2 => hClear ι (hSub ι h2)

theorem untenable_mono_admissible {Interp : Type u}
    {entails adm₁ adm₂ : Interp → Prop}
    (hSub : ∀ ι, adm₂ ι → adm₁ ι)
    (hUnt : IsUntenable entails adm₁) :
    IsUntenable entails adm₂ :=
  fun ι h2 => hUnt ι (hSub ι h2)

/-- Widening the admissible set preserves `IsArguable`. -/
theorem arguable_mono_admissible {Interp : Type u}
    {entails adm₁ adm₂ : Interp → Prop}
    (hSub : ∀ ι, adm₁ ι → adm₂ ι)
    (hArg : IsArguable entails adm₁) :
    IsArguable entails adm₂ := by
  rcases hArg with ⟨ι, h1, hE⟩
  exact ⟨ι, hSub ι h1, hE⟩

/-- Adding explicit hypotheses monotonically preserves entailment across all interpretations. -/
theorem entailsUnder_mono_premises {Interp : Type u}
    {holdsAt : Interp → Prop → Prop}
    {Γ Γ' φ : Prop}
    (hWeak : ∀ ι, holdsAt ι Γ' → holdsAt ι Γ)
    {ι : Interp}
    (hEnt : EntailsUnder holdsAt ι Γ φ) :
    EntailsUnder holdsAt ι Γ' φ :=
  fun hΓ' => hEnt (hWeak ι hΓ')

end Noetarium.Logic
