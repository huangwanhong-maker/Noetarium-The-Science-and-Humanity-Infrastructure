/-!
# Noetarium.Kernel.Verdict

Foundational verdict, provenance, and explicit interpretive assumption types for
the Noetarium Lean 4 library. Matches the three-valued evidence discipline of
`apodeixis::kernel::Verdict` and `kategoria::kernel::Verdict`, ensuring every
interpretive commitment remains explicit and inspectable (`Γ_I ⊢ P`).
-/

namespace Noetarium.Kernel

/-- Epistemic provenance grade matching `tekmerion::recognition` and `archeion`.
    - `A`: structured authoritative record or machine-checked artefact
    - `B`: text with verified passage locator
    - `C`: model or human proposal (never silently promoted to established) -/
inductive Grade : Type where
  | A : Grade
  | B : Grade
  | C : Grade
  deriving DecidableEq, Repr

/-- Three-valued verification status matching `apodeixis` and `kategoria`. -/
inductive Status : Type where
  | holds : Status
  | fails : Status
  | undecided : Status
  deriving DecidableEq, Repr

/-- Provenance metadata attached to an explicit interpretive commitment. -/
structure InterpretationTag where
  packageId : String
  interpreterId : String
  sourceLocator : String
  sourceDigest : String
  grade : Grade
  deriving DecidableEq, Repr

/-- A formal proposition paired with the explicit interpretive commitment that
    supplies it. Using `UnderInterpretation` makes the dependence of `P` on
    assumption `Γ_I` visible in the theorem signature itself. -/
structure UnderInterpretation (Γ : Prop) (P : Prop) where
  tag : InterpretationTag
  derivation : Γ → P

/-- Composing a conditional derivation under an interpretation with a further
    pure logical consequence preserves the provenance tag. -/
def UnderInterpretation.map {Γ P Q : Prop}
    (u : UnderInterpretation Γ P) (f : P → Q) : UnderInterpretation Γ Q where
  tag := u.tag
  derivation := fun h => f (u.derivation h)

/-- Conjoining two conclusions proved under the same interpretive premise. -/
def UnderInterpretation.and {Γ P Q : Prop}
    (u : UnderInterpretation Γ P) (v : UnderInterpretation Γ Q) :
    UnderInterpretation Γ (P ∧ Q) where
  tag := u.tag
  derivation := fun h => ⟨u.derivation h, v.derivation h⟩

/-- Strengthening the interpretive premise weakens the obligation monotonically. -/
def UnderInterpretation.strengthen {Γ Γ' P : Prop}
    (u : UnderInterpretation Γ P) (h : Γ' → Γ) : UnderInterpretation Γ' P where
  tag := u.tag
  derivation := fun h' => u.derivation (h h')

theorem underInterpretation_sound {Γ P : Prop}
    (u : UnderInterpretation Γ P) (hΓ : Γ) : P :=
  u.derivation hΓ

end Noetarium.Kernel
