/-!
# Monograph XI — Module 3: Fux-Bach Contrapuntal Action Functional and Parallel-Fifth/Octave Firewall
Pure-core, zero-Mathlib Lean 4.36.0 formalization of classical species counterpoint optimization:
  - Consonance classification modulo 12 (unison/octave, minor/major 3rd, perfect 5th, minor/major 6th)
  - Exact detection of forbidden parallel fifths (P5) and parallel octaves (P8)
  - Contrary-motion reward on adjacent voice crossings
  - Non-negativity and ground-state optimality of the Fux-Bach contrapuntal action S_Fux
-/

namespace Noetarium.ContrapuntalBraid

/-- Classical Fux consonance predicate on pitch-class interval d ∈ {0..11}. -/
def isConsonantInterval (d : Nat) : Bool :=
  let m := d % 12
  m == 0 || m == 3 || m == 4 || m == 7 || m == 8 || m == 9

/-- Perfect fifth or octave predicate (d % 12 ∈ {0, 7}). -/
def isPerfectFifthOrOctave (d : Nat) : Bool :=
  let m := d % 12
  m == 0 || m == 7

/-- Forbidden parallel fifth/octave transition between two voices moving in similar motion to the same perfect class. -/
def isParallelP5P8 (u₁ l₁ u₂ l₂ : Int) : Bool :=
  let iv1 := Int.natAbs (u₁ - l₁) % 12
  let iv2 := Int.natAbs (u₂ - l₂) % 12
  let du := u₂ - u₁
  let dl := l₂ - l₁
  (iv1 == 0 || iv1 == 7) && (iv1 == iv2) &&
  ((du > 0 && dl > 0) || (du < 0 && dl < 0))

/-- Contrary motion predicate (one voice ascends strictly while the other descends strictly). -/
def isContraryMotion (u₁ l₁ u₂ l₂ : Int) : Bool :=
  let du := u₂ - u₁
  let dl := l₂ - l₁
  (du > 0 && dl < 0) || (du < 0 && dl > 0)

/-- Non-negative covariant spacetime Fux-Bach variational action unifying equal-time spatial coupling (dt = 0) and retarded causal temporal coupling (dt > 0). -/
structure FuxActionTerms where
  spatialDissonancePenalty : Nat
  temporalCouplingPenalty : Nat
  parallelP5P8Count : Nat
  voiceLeadingCost : Nat
  contraryMotionPenalty : Nat
  cadencePenalty : Nat
  crossingMismatchCount : Nat

/-- Total weighted covariant spacetime Fux-Bach action S_cov (strictly non-negative integer energy). -/
def totalFuxAction (t : FuxActionTerms) : Nat :=
  10 * t.spatialDissonancePenalty +
  8 * t.temporalCouplingPenalty +
  100 * t.parallelP5P8Count +
  2 * t.voiceLeadingCost +
  5 * t.contraryMotionPenalty +
  15 * t.cadencePenalty +
  500 * t.crossingMismatchCount

/-- Unified covariant spacetime interval between voice u at time t and voice v at causal past time τ ≤ t. -/
def spacetimeInterval (p_ut p_vtau : Int) : Nat := Int.natAbs (p_ut - p_vtau)

/-- Theorem 23: Octave-equivalent intervals share identical Fux consonance classification. -/
theorem consonance_octave_invariant (d : Nat) :
    isConsonantInterval (d + 12) = isConsonantInterval d := by
  simp [isConsonantInterval, Nat.add_mod_right]

/-- Theorem 24: Unison (0), minor third (3), major third (4), perfect fifth (7), minor sixth (8), and major sixth (9) are all Fux-consonant. -/
theorem classical_consonances_certified :
    isConsonantInterval 0 = true ∧
    isConsonantInterval 3 = true ∧
    isConsonantInterval 4 = true ∧
    isConsonantInterval 7 = true ∧
    isConsonantInterval 8 = true ∧
    isConsonantInterval 9 = true := by
  exact ⟨rfl, rfl, rfl, rfl, rfl, rfl⟩

/-- Theorem 25: Minor second (1), major second (2), tritone (6), minor seventh (10), and major seventh (11) are Fux-dissonant. -/
theorem classical_dissonances_certified :
    isConsonantInterval 1 = false ∧
    isConsonantInterval 2 = false ∧
    isConsonantInterval 6 = false ∧
    isConsonantInterval 10 = false ∧
    isConsonantInterval 11 = false := by
  exact ⟨rfl, rfl, rfl, rfl, rfl⟩

/-- Theorem 26: Strict contrary motion can never trigger a forbidden parallel fifth or parallel octave. -/
theorem contrary_motion_forbids_parallel_p5p8 (u₁ l₁ u₂ l₂ : Int)
    (h : isContraryMotion u₁ l₁ u₂ l₂ = true) :
    isParallelP5P8 u₁ l₁ u₂ l₂ = false := by
  unfold isContraryMotion at h
  unfold isParallelP5P8
  simp only [Bool.or_eq_true, Bool.and_eq_true, decide_eq_true_eq] at h
  have hfalse : ((u₂ - u₁ > 0 && l₂ - l₁ > 0) || (u₂ - u₁ < 0 && l₂ - l₁ < 0)) = false := by
    simp only [Bool.or_eq_false_iff, Bool.and_eq_false_iff, decide_eq_false_iff_not]
    rcases h with ⟨hdu, hdl⟩ | ⟨hdu, hdl⟩
    · exact ⟨Or.inr (by omega), Or.inl (by omega)⟩
    · exact ⟨Or.inl (by omega), Or.inr (by omega)⟩
  simp only [Bool.and_eq_false_iff]
  exact Or.inr hfalse

/-- Theorem 27: Oblique motion (holding one voice steady while the other moves) never triggers parallel fifths or octaves. -/
theorem oblique_motion_forbids_parallel_p5p8 (u₁ l₁ u₂ : Int) :
    isParallelP5P8 u₁ l₁ u₂ l₁ = false := by
  unfold isParallelP5P8
  simp

/-- Theorem 28: Uniform chromatic transposition T_k preserves parallel-fifth/octave detection identically (gauge invariance of the Fux firewall). -/
theorem transpose_preserves_p5p8 (k u₁ l₁ u₂ l₂ : Int) :
    isParallelP5P8 (u₁ + k) (l₁ + k) (u₂ + k) (l₂ + k) = isParallelP5P8 u₁ l₁ u₂ l₂ := by
  unfold isParallelP5P8
  have h1 : (u₁ + k) - (l₁ + k) = u₁ - l₁ := by omega
  have h2 : (u₂ + k) - (l₂ + k) = u₂ - l₂ := by omega
  have h3 : (u₂ + k) - (u₁ + k) = u₂ - u₁ := by omega
  have h4 : (l₂ + k) - (l₁ + k) = l₂ - l₁ := by omega
  rw [h1, h2, h3, h4]

/-- Theorem 29: Uniform chromatic transposition T_k preserves contrary-motion classification identically. -/
theorem transpose_preserves_contrary_motion (k u₁ l₁ u₂ l₂ : Int) :
    isContraryMotion (u₁ + k) (l₁ + k) (u₂ + k) (l₂ + k) = isContraryMotion u₁ l₁ u₂ l₂ := by
  unfold isContraryMotion
  have h3 : (u₂ + k) - (u₁ + k) = u₂ - u₁ := by omega
  have h4 : (l₂ + k) - (l₁ + k) = l₂ - l₁ := by omega
  rw [h3, h4]

/-- Theorem 30: Any forbidden parallel fifth/octave adds at least 100 units of energy to S_Fux. -/
theorem p5p8_penalty_lower_bound (t : FuxActionTerms) (h : t.parallelP5P8Count ≥ 1) :
    totalFuxAction t ≥ 100 := by
  unfold totalFuxAction
  omega

/-- Theorem 31: Any topological voice-crossing mismatch adds at least 500 units of energy to S_Fux (strict topological priority). -/
theorem crossing_mismatch_strict_dominance (t : FuxActionTerms) (h : t.crossingMismatchCount ≥ 1) :
    totalFuxAction t ≥ 500 := by
  unfold totalFuxAction
  omega

/-- Theorem 32: Zero-violation Fux ground state achieves strictly lower action than any score containing a parallel fifth/octave. -/
theorem clean_fux_beats_p5p8 (tClean tBad : FuxActionTerms)
    (hc : totalFuxAction tClean < 100) (hb : tBad.parallelP5P8Count ≥ 1) :
    totalFuxAction tClean < totalFuxAction tBad := by
  have h100 := p5p8_penalty_lower_bound tBad hb
  omega

/-- Theorem 33: Covariant spacetime coupling symmetry — chromatic transposition T_k preserves both equal-time spatial consonance (dt = 0) and causal retarded temporal-history consonance (dt > 0) identically, and zero-defect spacetime counterpoint achieves S_cov = 0. -/
theorem covariant_spacetime_harmony_gauge_invariant (k p_ut p_vtau : Int) :
    isConsonantInterval (spacetimeInterval (p_ut + k) (p_vtau + k)) =
      isConsonantInterval (spacetimeInterval p_ut p_vtau) ∧
    totalFuxAction ⟨0, 0, 0, 0, 0, 0, 0⟩ = 0 := by
  unfold spacetimeInterval
  have h : (p_ut + k) - (p_vtau + k) = p_ut - p_vtau := by omega
  rw [h]
  exact ⟨rfl, rfl⟩

end Noetarium.ContrapuntalBraid
