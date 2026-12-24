/-
  Noetarium.EEGMusic.ERPSpinfoam
  Pure-core Lean 4.36.0 formalization (zero Mathlib, zero sorryAx) of
  ERP temporal partitioning, discrete Hilbert analytic complex geometry,
  SU(2) neural spinfoam spin admissibility, Mayer-Vietoris slab gluing,
  local gauge invariance of cortical Wilson-loop holonomies, and the
  discrete 3-cell Bianchi identity.
-/
namespace Noetarium.EEGMusic.ERPSpinfoam

/-- Canonical neurophysiological ERP latency windows in milliseconds (start, stop). -/
def erpWindows : List (Nat × Nat) :=
  [(80, 140), (140, 220), (200, 280), (280, 500), (300, 550), (550, 900)]

/-- Theorem 1: Every canonical ERP latency window (N100, P200, N200, P300, N400, LPP)
    is strictly causal (onset >= 80 ms) with strictly positive duration >= 60 ms. -/
theorem erp_windows_causal_and_positive :
    erpWindows.all (fun w => 80 ≤ w.1 ∧ w.1 + 60 ≤ w.2) = true := by
  decide

/-- Squared amplitude norm of a discrete Hilbert analytic signal z = x + i y. -/
def analyticNormSq (x y : Int) : Int := x * x + y * y

private theorem int_sq_nonneg (a : Int) : 0 ≤ a * a := by
  rcases Int.le_total 0 a with h | h
  · exact Int.mul_nonneg h h
  · exact Int.mul_nonneg_of_nonpos_of_nonpos h h

/-- Theorem 2: Discrete analytic signal squared amplitude is always non-negative. -/
theorem analyticNormSq_nonneg (x y : Int) : 0 ≤ analyticNormSq x y := by
  unfold analyticNormSq
  have hx : 0 ≤ x * x := int_sq_nonneg x
  have hy : 0 ≤ y * y := int_sq_nonneg y
  omega

/-- Theorem 3: Exact Brahmagupta-Fibonacci multiplicative norm identity under complex
    phase multiplication (analytic phase rotation preserves instantaneous amplitude product). -/
theorem analytic_complex_mul_norm (x1 y1 x2 y2 : Int) :
    analyticNormSq (x1 * x2 - y1 * y2) (x1 * y2 + y1 * x2) =
    analyticNormSq x1 y1 * analyticNormSq x2 y2 := by
  unfold analyticNormSq
  grind

/-- SU(2) 3-valent intertwiner admissibility in doubled spins (a, b, c) = (2j1, 2j2, 2j3). -/
def su2Admissible (a b c : Nat) : Prop :=
  a ≤ b + c ∧ b ≤ a + c ∧ c ≤ a + b ∧ (a + b + c) % 2 = 0

/-- Theorem 4: SU(2) spin admissibility is invariant under cyclic permutation of edges. -/
theorem su2Admissible_cyclic (a b c : Nat) (h : su2Admissible a b c) :
    su2Admissible b c a := by
  rcases h with ⟨h1, h2, h3, h4⟩
  refine ⟨by omega, by omega, by omega, by omega⟩

/-- Theorem 5: Three identical half-integer spins (k odd) never admit a nonzero SU(2) intertwiner. -/
theorem su2Admissible_triple_odd_false (k : Nat) (hodd : k % 2 = 1) :
    ¬ su2Admissible k k k := by
  intro ⟨_, _, _, heven⟩
  omega

/-- Doubled SU(2) Casimir eigenvalue 4 j(j+1) = k(k+2) for k = 2j. -/
def casimir4 (k : Nat) : Nat := k * (k + 2)

/-- Theorem 6: The SU(2) spinfoam Casimir area spectrum is strictly monotone in edge spin. -/
theorem casimir4_strict_mono (k1 k2 : Nat) (hlt : k1 < k2) :
    casimir4 k1 < casimir4 k2 := by
  unfold casimir4
  have h1 : k1 * (k1 + 2) < k2 * (k1 + 2) := Nat.mul_lt_mul_of_pos_right hlt (by omega)
  have h2 : k2 * (k1 + 2) < k2 * (k2 + 2) := Nat.mul_lt_mul_of_pos_left (by omega) (by omega)
  omega

/-- Combinatorial Euler characteristic of a neural 2-complex (V, E, F). -/
def eulerChar (V E F : Int) : Int := V - E + F

/-- Theorem 7: Adding a cortical feedback loop (1 edge + 1 closing plaquette face)
    preserves the Euler characteristic of the neural 2-complex identically. -/
theorem eulerChar_add_edge_and_face (V E F : Int) :
    eulerChar V (E + 1) (F + 1) = eulerChar V E F := by
  unfold eulerChar
  omega

/-- Theorem 8: Mayer-Vietoris gluing of two temporal EEG spinfoam slabs along a shared
    spatial cortical 1-skeleton (Vs vertices, Es edges) satisfies exact Euler additivity. -/
theorem spinfoam_slab_gluing_euler (V1 E1 F1 V2 E2 F2 Vs Es : Int) :
    eulerChar (V1 + V2 - Vs) (E1 + E2 - Es) (F1 + F2) =
    eulerChar V1 E1 F1 + eulerChar V2 E2 F2 - (Vs - Es) := by
  unfold eulerChar
  omega

/-- Discrete cortical Wilson-loop holonomy flux around a 4-vertex plaquette (a, b, c, d). -/
def plaquetteFlux (Aab Abc Acd Ada : Int) : Int := Aab + Abc + Acd + Ada

/-- Theorem 9: Exact local U(1) vertex gauge invariance of cortical plaquette holonomy:
    shifting every link A_uv -> A_uv + theta_v - theta_u leaves Wilson-loop flux invariant. -/
theorem wilson_loop_local_gauge_invariant
    (Aab Abc Acd Ada ta tb tc td : Int) :
    plaquetteFlux (Aab + tb - ta) (Abc + tc - tb) (Acd + td - tc) (Ada + ta - td) =
    plaquetteFlux Aab Abc Acd Ada := by
  unfold plaquetteFlux
  omega

/-- Theorem 10: Discrete 3-cell Bianchi identity over a 6-face cortical-temporal cube:
    oriented boundary fluxes cancel identically on every shared edge, summing to zero. -/
theorem discrete_bianchi_cube_zero
    (e01 e12 e23 e30 e45 e56 e67 e74 e04 e15 e26 e37 : Int) :
    plaquetteFlux e01 e12 e23 e30 +
    plaquetteFlux (-e45) (-e74) (-e67) (-e56) +
    plaquetteFlux (-e01) e04 e45 (-e15) +
    plaquetteFlux (-e12) e15 e56 (-e26) +
    plaquetteFlux (-e23) e26 e67 (-e37) +
    plaquetteFlux (-e30) e37 e74 (-e04) = 0 := by
  unfold plaquetteFlux
  omega

/-- Quadratic lattice neural field action (curvature squared + temporal kinetic squared). -/
def neuralLatticeAction (flux dphi : Int) : Int := flux * flux + dphi * dphi

/-- Theorem 11: The neural lattice field action is non-negative and vanishes iff flat and static. -/
theorem neuralLatticeAction_nonneg_and_ground (flux dphi : Int) :
    0 ≤ neuralLatticeAction flux dphi ∧
    (neuralLatticeAction flux dphi = 0 ↔ flux = 0 ∧ dphi = 0) := by
  unfold neuralLatticeAction
  have h1 : 0 ≤ flux * flux := int_sq_nonneg flux
  have h2 : 0 ≤ dphi * dphi := int_sq_nonneg dphi
  constructor
  · omega
  · constructor
    · intro h0
      have hf : flux * flux = 0 := by omega
      have hd : dphi * dphi = 0 := by omega
      exact ⟨Int.mul_eq_zero.mp hf |>.elim id id, Int.mul_eq_zero.mp hd |>.elim id id⟩
    · rintro ⟨rfl, rfl⟩
      rfl

end Noetarium.EEGMusic.ERPSpinfoam
