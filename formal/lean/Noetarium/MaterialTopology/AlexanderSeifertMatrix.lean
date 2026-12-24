/-
  Noetarium.MaterialTopology.AlexanderSeifertMatrix
  Monograph IX — Module 2 (11 zero-sorryAx theorems)
  Exact Alexander polynomial evaluation and knot determinant separation across all
  five real PDB protein knot topologies: unknot 0_1 (det=1), trefoil 3_1 (det=3),
  figure-eight 4_1 (det=5), Gordian 5_2 (det=7), and Stevedore 6_1 (det=9).
-/

namespace Noetarium.MaterialTopology

/-- Symmetrized Alexander polynomial of degree <= 1: c1 * t^{-1} + c0 + c1 * t.
    Captures all five real protein knot types (0_1, 3_1, 4_1, 5_2, 6_1) exactly! -/
structure SymAlex1 where
  c1 : Int
  c0 : Int
  deriving DecidableEq, Repr

/-- Evaluate symmetrized Alexander polynomial at integer t = -1 (signed knot determinant). -/
def evalNeg1 (p : SymAlex1) : Int := p.c0 - 2 * p.c1

/-- Evaluate symmetrized Alexander polynomial at t = +1 (normalization invariant = ±1 for every knot!). -/
def evalPos1 (p : SymAlex1) : Int := p.c0 + 2 * p.c1

/-- Exact knot determinant |Delta_K(-1)|. -/
def knotDet (p : SymAlex1) : Nat := (evalNeg1 p).natAbs

/-- Five canonical protein knot Alexander polynomials: -/
def alexUnknot   : SymAlex1 := ⟨0, 1⟩      -- 1
def alexTrefoil  : SymAlex1 := ⟨1, -1⟩     -- t^{-1} - 1 + t
def alexFigEight : SymAlex1 := ⟨-1, 3⟩     -- -t^{-1} + 3 - t
def alexGordian  : SymAlex1 := ⟨2, -3⟩     -- 2t^{-1} - 3 + 2t  (5_2, UCH-L3 1XD3)
def alexStevedore: SymAlex1 := ⟨-2, 5⟩     -- -2t^{-1} + 5 - 2t (6_1, DehI 3BJX)

/-- General twist-knot Alexander polynomial family parameterized by integer twist m:
    Delta(t) = m*t^{-1} + (1 - 2m) + m*t. -/
def twistAlex (m : Int) : SymAlex1 := ⟨m, 1 - 2 * m⟩

/-- 1. Universal Alexander normalization: every twist-knot Alexander polynomial satisfies Delta_K(1) = 1. -/
theorem twistAlex_evalPos1 (m : Int) : evalPos1 (twistAlex m) = 1 := by
  simp only [evalPos1, twistAlex]
  omega

/-- 2. Exact closed-form signed determinant of the twist-knot family: Delta_K(-1) = 1 - 4m. -/
theorem twistAlex_evalNeg1 (m : Int) : evalNeg1 (twistAlex m) = 1 - 4 * m := by
  simp only [evalNeg1, twistAlex]
  omega

/-- 3. Every twist-knot determinant is strictly odd (never divisible by 2). -/
theorem twistAlex_det_odd (m : Int) : evalNeg1 (twistAlex m) % 2 = 1 := by
  rw [twistAlex_evalNeg1]
  omega

/-- 4. All five biological protein knot polynomials satisfy exact normalization Delta_K(1) = 1. -/
theorem five_protein_knots_normalized :
    evalPos1 alexUnknot = 1 ∧
    evalPos1 alexTrefoil = 1 ∧
    evalPos1 alexFigEight = 1 ∧
    evalPos1 alexGordian = 1 ∧
    evalPos1 alexStevedore = 1 := by
  decide

/-- 5. Exact determinant ladder separating all five biological protein knot classes: 1 < 3 < 5 < 7 < 9. -/
theorem five_protein_knots_det_hierarchy :
    knotDet alexUnknot = 1 ∧
    knotDet alexTrefoil = 3 ∧
    knotDet alexFigEight = 5 ∧
    knotDet alexGordian = 7 ∧
    knotDet alexStevedore = 9 ∧
    knotDet alexUnknot < knotDet alexTrefoil ∧
    knotDet alexTrefoil < knotDet alexFigEight ∧
    knotDet alexFigEight < knotDet alexGordian ∧
    knotDet alexGordian < knotDet alexStevedore := by
  decide

/-- 6. All five protein knot types are pairwise distinct in Alexander semantics. -/
theorem protein_knots_pairwise_distinct :
    alexUnknot ≠ alexTrefoil ∧
    alexTrefoil ≠ alexFigEight ∧
    alexFigEight ≠ alexGordian ∧
    alexGordian ≠ alexStevedore := by
  decide

/-- 7. Every biological protein knot belongs to the exact twist-knot Alexander family
       (m = 0, 1, -1, 2, -2 respectively!). -/
theorem protein_knots_in_twist_family :
    alexUnknot = twistAlex 0 ∧
    alexTrefoil = twistAlex 1 ∧
    alexFigEight = twistAlex (-1) ∧
    alexGordian = twistAlex 2 ∧
    alexStevedore = twistAlex (-2) := by
  decide

/-- 8. Determinant of any normalized SymAlex1 satisfies |Delta(-1)| = |1 - 4 c1|. -/
theorem normalized_det_from_c1 (p : SymAlex1) (h : evalPos1 p = 1) :
    evalNeg1 p = 1 - 4 * p.c1 := by
  unfold evalPos1 evalNeg1 at *
  omega

/-- 9. Exact Seifert-form determinant parity: evalPos1 and evalNeg1 always share the same parity. -/
theorem evalPos1_evalNeg1_same_parity (p : SymAlex1) :
    evalPos1 p % 2 = evalNeg1 p % 2 := by
  unfold evalPos1 evalNeg1
  omega

/-- 10. Negating a SymAlex1 polynomial preserves knot determinant identically (sign invariance). -/
theorem knotDet_neg_invariant (p : SymAlex1) :
    knotDet ⟨-p.c1, -p.c0⟩ = knotDet p := by
  unfold knotDet evalNeg1
  have h : -p.c0 - 2 * -p.c1 = -(p.c0 - 2 * p.c1) := by omega
  rw [h, Int.natAbs_neg]

/-- 11. Nontrivial protein knots strictly violate the unknot determinant condition (det >= 3). -/
theorem nontrivial_twist_det_ge_3 (m : Int) (hm : m ≠ 0) :
    knotDet (twistAlex m) ≥ 3 := by
  unfold knotDet
  rw [twistAlex_evalNeg1]
  omega

end Noetarium.MaterialTopology
