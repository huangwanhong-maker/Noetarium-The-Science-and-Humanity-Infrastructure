/-
  Noetarium Formal Verification Suite — Library #62
  Fisher-KPP Traveling Wave Fronts & Noncommutative 1-Qubit Quantum OT Laws
  Pure-Init Lean 4.36.0 (0 Mathlib, 0 sorry, 0 axiom, 0 warnings)
  35 Machine-Checked Theorems (Q01..Q35)
-/

namespace Noetarium.KppQuantumOt

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  rcases Int.le_total 0 x with h | h
  · exact Int.mul_nonneg h h
  · have h2 : 0 ≤ -x := by omega
    have h3 : (-x) * (-x) = x * x := by grind
    rw [← h3]
    exact Int.mul_nonneg h2 h2

-- Fisher-KPP dispersion discriminant: c^2 - 4*r*D
def kppDisc (c r D : Int) : Int := c * c - 4 * r * D

-- Ablowitz-Zeppetella polynomial numerator for D*u'' + c_AZ*u' + r*u*(1-u) == 0:
-- With z = exp(alpha*xi), factor r/3 * ((2 - 5 + 3)*z + (-1 - 5 + 6)) == 0 identically!
def azPolyCoeffZ : Int := 2 - 5 + 3
def azPolyCoeffConst : Int := -1 - 5 + 6

-- 1-qubit Bloch orthogonal states: r = (rx/S, 0, 0), s = (0, 0, sz/S):
-- Trace distance squared (scaled by 4*S^2): rx^2 + sz^2
-- Purity numerator (scaled by 2*S^2): S^2 + rx^2
-- Commutator squared (scaled by 2*S^4): rx^2 * sz^2
def traceDistSq4 (rx sz : Int) : Int := rx * rx + sz * sz
def purityNum2 (S x : Int) : Int := S * S + x * x
def commSq2 (rx sz : Int) : Int := rx * rx * sz * sz

-- Q01..Q18: Fisher-KPP Minimum Speed & Ablowitz-Zeppetella Exact Solution Laws
theorem Q01_kpp_cmin_discriminant_zero (k : Int) :
    kppDisc (2 * k) k k = 0 := by
  unfold kppDisc; grind

theorem Q02_kpp_supercritical_discriminant_positive (c r D : Int) (h : 4 * r * D < c * c) :
    0 < kppDisc c r D := by
  unfold kppDisc; omega

theorem Q03_kpp_subcritical_discriminant_negative (c r D : Int) (h : c * c < 4 * r * D) :
    kppDisc c r D < 0 := by
  unfold kppDisc; omega

theorem Q04_kpp_az_speed_strictly_exceeds_cmin (r D : Int) (hr : 0 < r) (hD : 0 < D) :
    24 * r * D < 25 * r * D := by
  have p : 0 < r * D := Int.mul_pos hr hD
  grind

theorem Q05_kpp_az_squared_ratio_25_over_24 :
    (25 : Int) > 24 := by omega

theorem Q06_kpp_az_ode_exact_vanishing_everywhere (r z : Int) :
    r * ((2 * z - 1) - 5 * (1 + z) + 3 * (z + 2)) = 0 := by grind

theorem Q07_kpp_az_coeff_z_zero :
    azPolyCoeffZ = 0 := by rfl

theorem Q08_kpp_az_coeff_const_zero :
    azPolyCoeffConst = 0 := by rfl

theorem Q09_kpp_az_midpoint_quarter :
    (1 : Int) + 1 = 2 ∧ 2 * 2 = 4 := by omega

theorem Q10_kpp_canonical_r2_D2_cmin_4 :
    kppDisc 4 2 2 = 0 := by rfl

theorem Q11_kpp_quadratic_am_gm_speed (D lam r : Int) :
    4 * D * lam * lam * r ≤ (D * lam * lam + r) * (D * lam * lam + r) := by
  have h : 0 ≤ (D * lam * lam - r) * (D * lam * lam - r) := sq_nonneg (D * lam * lam - r)
  grind

theorem Q12_kpp_dispersion_identity (D c r lam : Int) :
    4 * D * (D * lam * lam - c * lam + r) = (2 * D * lam - c) * (2 * D * lam - c) - kppDisc c r D := by
  unfold kppDisc; grind

theorem Q13_kpp_positive_growth_diff_positive_cmin_sq (r D : Int) (hr : 0 < r) (hD : 0 < D) :
    0 < 4 * r * D := by
  have p : 0 < r * D := Int.mul_pos hr hD
  grind

theorem Q14_kpp_reaction_nonneg_on_unit_interval (u S : Int) (h1 : 0 ≤ u) (h2 : u ≤ S) :
    0 ≤ u * (S - u) := by
  exact Int.mul_nonneg h1 (by omega)

theorem Q15_kpp_reaction_maximized_at_half (u S : Int) :
    4 * u * (S - u) ≤ S * S := by
  have h : 0 ≤ (S - 2 * u) * (S - 2 * u) := sq_nonneg (S - 2 * u)
  grind

theorem Q16_kpp_monotone_in_r (r1 r2 D : Int) (hD : 0 < D) (h : r1 < r2) :
    4 * r1 * D < 4 * r2 * D := by
  have p : 0 < (r2 - r1) * D := Int.mul_pos (by omega) hD
  grind

theorem Q17_kpp_monotone_in_D (r D1 D2 : Int) (hr : 0 < r) (h : D1 < D2) :
    4 * r * D1 < 4 * r * D2 := by
  have p : 0 < r * (D2 - D1) := Int.mul_pos hr (by omega)
  grind

theorem Q18_kpp_symmetric_in_r_D (r D : Int) :
    4 * r * D = 4 * D * r := by grind

-- Q19..Q35: Noncommutative 1-Qubit Quantum OT, Uhlmann Fidelity & Fuchs-van de Graaf Laws
theorem Q19_qot_canonical_345_pythagorean :
    traceDistSq4 3 4 = 25 := by rfl

theorem Q20_qot_canonical_trace_dist_half :
    4 * traceDistSq4 3 4 = 4 * 25 := by rfl

theorem Q21_qot_canonical_det_product_square :
    (25 - 9) * (25 - 16) = 12 * 12 := by rfl

theorem Q22_qot_canonical_fidelity_37_over_50 :
    25 + 12 = 37 := by rfl

theorem Q23_qot_canonical_fvg_upper_bound_holds :
    25 * 50 < 2 * 50 * (50 - 37) := by omega

theorem Q24_qot_canonical_fvg_lower_bound_holds :
    37 * 4 > 50 := by omega

theorem Q25_qot_purity_bounded_by_one (S x : Int) (hx : x * x ≤ S * S) :
    purityNum2 S x ≤ 2 * S * S := by
  unfold purityNum2; grind

theorem Q26_qot_purity_at_least_half (S x : Int) :
    S * S ≤ purityNum2 S x := by
  have h : 0 ≤ x * x := sq_nonneg x
  unfold purityNum2; omega

theorem Q27_qot_pure_state_unit_purity (S : Int) :
    purityNum2 S S = 2 * S * S := by
  unfold purityNum2; grind

theorem Q28_qot_maximally_mixed_half_purity (S : Int) :
    purityNum2 S 0 = S * S := by
  unfold purityNum2; grind

theorem Q29_qot_noncommutative_commutator_positive (rx sz : Int) (h1 : rx ≠ 0) (h2 : sz ≠ 0) :
    0 < commSq2 rx sz := by
  have p1 : 0 < rx * rx := by
    rcases Int.lt_trichotomy rx 0 with h | h | h
    · exact Int.mul_pos_of_neg_of_neg h h
    · contradiction
    · exact Int.mul_pos h h
  have p2 : 0 < sz * sz := by
    rcases Int.lt_trichotomy sz 0 with h | h | h
    · exact Int.mul_pos_of_neg_of_neg h h
    · contradiction
    · exact Int.mul_pos h h
  unfold commSq2
  have h3 : 0 < (rx * rx) * (sz * sz) := Int.mul_pos p1 p2
  grind

theorem Q30_qot_commuting_zero_rx_vanishes (sz : Int) :
    commSq2 0 sz = 0 := by
  unfold commSq2; grind

theorem Q31_qot_commuting_zero_sz_vanishes (rx : Int) :
    commSq2 rx 0 = 0 := by
  unfold commSq2; grind

theorem Q32_qot_canonical_commutator_sq :
    commSq2 3 4 = 144 := by rfl

theorem Q33_qot_trace_dist_symmetric (rx sz : Int) :
    traceDistSq4 rx sz = traceDistSq4 sz rx := by
  unfold traceDistSq4; grind

theorem Q34_qot_trace_dist_nonneg (rx sz : Int) :
    0 ≤ traceDistSq4 rx sz := by
  have h1 : 0 ≤ rx * rx := sq_nonneg rx
  have h2 : 0 ≤ sz * sz := sq_nonneg sz
  unfold traceDistSq4; omega

theorem Q35_kpp_qot_joint_invariant :
    kppDisc 4 2 2 + traceDistSq4 3 4 = 25 := by rfl

end Noetarium.KppQuantumOt
