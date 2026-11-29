import Noetarium.Category.Factorization

/-!
# Noetarium.Category.Diagram

Proof-carrying categorical diagram interface in Lean 4.

A diagram exported from Lean carries a dependent `ProofStatus obligation` whose
constructors require a machine-checked proof of `obligation` (`established`) or
`¬ obligation` (`refuted`), or mark the claim explicitly `pending`. Thus a diagram
cannot claim `"holds"` without a kernel-checked proof term, nor `"fails"` without
a kernel-checked refutation.

Emits JSON directly consumable by `visualization/js/categories/proofs.js`
(`svgFactorizationSquare` / `htmlFactorizationSquare`).
-/

namespace Noetarium.Category.Diagram

/-- A well-typed commutative-square candidate holding four maps. -/
structure CommutativeSquare (A B C D : Type) where
  top : A → B
  left : A → C
  right : B → D
  bottom : C → D

/-- Exact commutativity obligation for a square: `right ∘ top = bottom ∘ left`. -/
def Commutes {A B C D : Type} (sq : CommutativeSquare A B C D) : Prop :=
  ∀ x, sq.right (sq.top x) = sq.bottom (sq.left x)

/-- Proof-carrying diagram status: `"holds"` requires a proof of `obligation`,
    `"fails"` requires a proof of `¬ obligation`, and `"undecided"` marks an open claim. -/
inductive ProofStatus (obligation : Prop) : Type where
  | established (proof : obligation) : ProofStatus obligation
  | refuted (proof : ¬ obligation) : ProofStatus obligation
  | pending : ProofStatus obligation

def ProofStatus.statusWord {P : Prop} : ProofStatus P → String
  | .established _ => "holds"
  | .refuted _ => "fails"
  | .pending => "undecided"

/-- Proof-carrying collision witness refuting a deterministic factor/update square. -/
structure CollisionWitness {H R A : Type} (q : H → R) (target : H → A) where
  first : H
  second : H
  sameObservation : q first = q second
  differentTarget : target first ≠ target second

/-- Any `CollisionWitness` immediately produces a kernel-checked refutation of
    factorisation `∃ u, ∀ h, u (q h) = target h`. -/
theorem CollisionWitness.refutes_factor {H R A : Type} {q : H → R} {target : H → A}
    (w : CollisionWitness q target) :
    ¬ ∃ u : R → A, ∀ h, u (q h) = target h := by
  rintro ⟨u, hu⟩
  have h1 := hu w.first
  have h2 := hu w.second
  rw [w.sameObservation] at h1
  exact w.differentTarget (h1.symm.trans h2)

/-- Escape minimal JSON string characters. -/
private def escJson (s : String) : String :=
  s.replace "\\" "\\\\" |>.replace "\"" "\\\""

/-- Emit a `visualization/js/categories/proofs.js`-compatible JSON view for a
    proof-carrying square status and optional collision witness. -/
def squareToProofsJson
    {P : Prop}
    (title topLeft topRight bottomLeft bottomRight : String)
    (topArrow leftArrow rightArrow bottomArrow reason : String)
    (st : ProofStatus P)
    (counterexampleJson : Option String := none) : String :=
  let base :=
    "{\"type\":\"update_square\"" ++
    ",\"title\":\"" ++ escJson title ++ "\"" ++
    ",\"status\":\"" ++ st.statusWord ++ "\"" ++
    ",\"topLeft\":\"" ++ escJson topLeft ++ "\"" ++
    ",\"topRight\":\"" ++ escJson topRight ++ "\"" ++
    ",\"bottomLeft\":\"" ++ escJson bottomLeft ++ "\"" ++
    ",\"bottomRight\":\"" ++ escJson bottomRight ++ "\"" ++
    ",\"topArrow\":\"" ++ escJson topArrow ++ "\"" ++
    ",\"leftArrow\":\"" ++ escJson leftArrow ++ "\"" ++
    ",\"rightArrow\":\"" ++ escJson rightArrow ++ "\"" ++
    ",\"bottomArrow\":\"" ++ escJson bottomArrow ++ "\"" ++
    ",\"reason\":\"" ++ escJson reason ++ "\""
  match counterexampleJson with
  | none => base ++ "}"
  | some cx => base ++ ",\"counterexample\":" ++ cx ++ "}"

/-- Certified three-state counterexample witness linked directly to
    `ThreeStateCounterexample.no_deterministic_update`. -/
def threeStateCollision :
    CollisionWitness ThreeStateCounterexample.qEx
      (fun h => ThreeStateCounterexample.qEx (ThreeStateCounterexample.tEx h)) where
  first := 0
  second := 1
  sameObservation := rfl
  differentTarget := by decide

/-- Kernel-checked refuted status built directly from `threeStateCollision`. -/
def threeStateRefutedStatus :
    ProofStatus (∃ Tbar : Fin 2 → Fin 2,
      ∀ h : Fin 3, Tbar (ThreeStateCounterexample.qEx h) =
        ThreeStateCounterexample.qEx (ThreeStateCounterexample.tEx h)) :=
  .refuted threeStateCollision.refutes_factor

/-- Exported proof-carrying JSON for the three-state counterexample, ready for `svgFactorizationSquare`. -/
def threeStateProofJson : String :=
  squareToProofsJson
    "Three-State Non-Factoring Update (Lean Kernel Refuted)"
    "H" "H" "R" "R" "T" "q" "q" "T̄"
    "Lean 4 kernel refuted deterministic update existence via collision witness (0, 1)"
    threeStateRefutedStatus
    (some "{\"h1\":\"a\",\"h2\":\"b\",\"mergedAt\":\"0\",\"left\":\"0\",\"right\":\"1\"}")

end Noetarium.Category.Diagram
