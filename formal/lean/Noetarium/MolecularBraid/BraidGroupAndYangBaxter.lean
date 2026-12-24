/-
  Noetarium.MolecularBraid.BraidGroupAndYangBaxter
  Monograph VIII — Module 1 (12 zero-sorryAx theorems)
  Pure-core Lean 4.36.0 algebra of signed Artin braid words, writhe homomorphism,
  word inversion, mirror chirality, Artin Yang-Baxter relation, far-commutativity,
  and Markov I conjugacy invariance.
-/

namespace Noetarium.MolecularBraid

/-- Signed Artin braid generator: positive crossing σ_k or negative crossing σ_k^{-1}. -/
inductive BraidGen where
  | pos : Nat → BraidGen
  | neg : Nat → BraidGen
  deriving DecidableEq, Repr

/-- A braid word is a finite list of signed Artin generators. -/
abbrev BraidWord := List BraidGen

/-- Signed writhe exponent of a single generator (+1 for over-right, -1 for under-right). -/
def genSign : BraidGen → Int
  | BraidGen.pos _ => 1
  | BraidGen.neg _ => -1

/-- Exact algebraic writhe (exponent sum) of a braid word. -/
def braidWrithe : BraidWord → Int
  | [] => 0
  | g :: gs => genSign g + braidWrithe gs

/-- Inverse of a single braid generator. -/
def invGen : BraidGen → BraidGen
  | BraidGen.pos k => BraidGen.neg k
  | BraidGen.neg k => BraidGen.pos k

/-- Group inverse of a braid word (reverses order and flips every crossing sign). -/
def braidInv : BraidWord → BraidWord
  | [] => []
  | g :: gs => braidInv gs ++ [invGen g]

/-- Enantiomeric mirror reflection of a molecular braid (flips every crossing sign, keeps order). -/
def braidMirror : BraidWord → BraidWord
  | [] => []
  | g :: gs => invGen g :: braidMirror gs

/-- Canonical Yang-Baxter left word σ_i σ_{i+1} σ_i. -/
def ybLeft (i : Nat) : BraidWord :=
  [BraidGen.pos i, BraidGen.pos (i + 1), BraidGen.pos i]

/-- Canonical Yang-Baxter right word σ_{i+1} σ_i σ_{i+1}. -/
def ybRight (i : Nat) : BraidWord :=
  [BraidGen.pos (i + 1), BraidGen.pos i, BraidGen.pos (i + 1)]

/-- 2-strand torus link braid word σ_1^m. -/
def torusBraid2 : Nat → BraidWord
  | 0 => []
  | m + 1 => BraidGen.pos 1 :: torusBraid2 m

/-- 1. Generator inversion is an involution. -/
theorem invGen_involutive (g : BraidGen) : invGen (invGen g) = g := by
  cases g <;> rfl

/-- 2. Generator inversion negates crossing sign. -/
theorem genSign_invGen (g : BraidGen) : genSign (invGen g) = -genSign g := by
  cases g <;> rfl

/-- 3. Braid writhe is a monoid homomorphism from concatenation to integer addition. -/
theorem braidWrithe_append (w1 w2 : BraidWord) :
    braidWrithe (w1 ++ w2) = braidWrithe w1 + braidWrithe w2 := by
  induction w1 with
  | nil => simp [braidWrithe]
  | cons g gs ih =>
    simp [braidWrithe, ih]
    omega

/-- 4. Braid inversion is an anti-homomorphism: (w1 ++ w2)⁻¹ = w2⁻¹ ++ w1⁻¹. -/
theorem braidInv_append (w1 w2 : BraidWord) :
    braidInv (w1 ++ w2) = braidInv w2 ++ braidInv w1 := by
  induction w1 with
  | nil => simp [braidInv]
  | cons g gs ih =>
    simp [braidInv, ih, List.append_assoc]

/-- 5. Braid inversion is an exact involution: (w⁻¹)⁻¹ = w. -/
theorem braidInv_involutive (w : BraidWord) : braidInv (braidInv w) = w := by
  induction w with
  | nil => rfl
  | cons g gs ih =>
    simp [braidInv, braidInv_append, invGen_involutive, ih]

/-- 6. Braid inversion negates total writhe. -/
theorem braidWrithe_inv (w : BraidWord) : braidWrithe (braidInv w) = -braidWrithe w := by
  induction w with
  | nil => rfl
  | cons g gs ih =>
    simp [braidInv, braidWrithe_append, braidWrithe, genSign_invGen, ih]
    omega

/-- 7. Enantiomeric mirror reflection is an involution on molecular braids. -/
theorem braidMirror_involutive (w : BraidWord) : braidMirror (braidMirror w) = w := by
  induction w with
  | nil => rfl
  | cons g gs ih =>
    simp [braidMirror, invGen_involutive, ih]

/-- 8. Enantiomeric mirror reflection negates total writhe (chiral sign flip). -/
theorem braidWrithe_mirror (w : BraidWord) : braidWrithe (braidMirror w) = -braidWrithe w := by
  induction w with
  | nil => rfl
  | cons g gs ih =>
    simp [braidMirror, braidWrithe, genSign_invGen, ih]
    omega

/-- 9. Artin Yang-Baxter relation (σ_i σ_{i+1} σ_i ↔ σ_{i+1} σ_i σ_{i+1}) preserves writhe identically. -/
theorem yang_baxter_preserves_writhe (i : Nat) :
    braidWrithe (ybLeft i) = braidWrithe (ybRight i) := by
  rfl

/-- 10. Far-commutativity (σ_i σ_j ↔ σ_j σ_i) preserves writhe identically for any generators. -/
theorem far_commutativity_preserves_writhe (g1 g2 : BraidGen) :
    braidWrithe [g1, g2] = braidWrithe [g2, g1] := by
  simp [braidWrithe]
  omega

/-- 11. Markov I conjugacy invariance: conjugating a braid word preserves total writhe. -/
theorem markov_conjugacy_preserves_writhe (u w : BraidWord) :
    braidWrithe (u ++ w ++ braidInv u) = braidWrithe w := by
  rw [braidWrithe_append, braidWrithe_append, braidWrithe_inv]
  omega

/-- 12. The 2-strand torus braid σ_1^m has exact writhe +m (certifying 7-foil, 8-foil, 9-foil writhes). -/
theorem torusBraid2_writhe (m : Nat) : braidWrithe (torusBraid2 m) = (m : Int) := by
  induction m with
  | zero => rfl
  | succ k ih =>
    simp [torusBraid2, braidWrithe, genSign, ih]
    omega

end Noetarium.MolecularBraid
