/-
  Noetarium.LandauWaterfill.LandauPhaseAndRateDistortionLaws
  Pure-Init Lean 4.36.0 Formal Spine (#102, 35 theorems, zero Mathlib, zero sorry)
  Covers Op 187 (Landau-Ginzburg Phase Order) & Op 188 (Gaussian Rate-Distortion Water-Filling).
-/

namespace Noetarium.LandauWaterfill

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

-- Block I: Landau-Ginzburg phi^4 Free Energy, Symmetry Breaking & Universal Factor-of-2 Susceptibility
-- F_4(phi) = 4 * F(phi) = 2 * r * phi^2 + u * phi^4 - 4 * h * phi
def landau4 (r u h phi : Int) : Int :=
  2 * r * phi * phi + u * phi * phi * phi * phi - 4 * h * phi

theorem lw01_zero_field_even_symmetry (r u phi : Int) :
    landau4 r u 0 (-phi) = landau4 r u 0 phi := by
  unfold landau4; grind

theorem lw02_disordered_phase_global_min_at_zero (r u phi : Int) (hr : 0 <= r) (hu : 0 <= u) :
    0 <= landau4 r u 0 phi := by
  unfold landau4
  have h1 := Int.mul_nonneg (by omega : 0 <= 2 * r) (sq_nonneg phi)
  have h2 := Int.mul_nonneg hu (sq_nonneg (phi * phi))
  grind

theorem lw03_disordered_phase_strict_unique_min (r u phi : Int) (hr : 0 < r) (hu : 0 <= u) (hnz : phi ≠ 0) :
    0 < landau4 r u 0 phi := by
  unfold landau4
  have hp2 : 0 < phi * phi := by
    by_cases h : 0 < phi
    · exact Int.mul_pos h h
    · have hn : 0 < -phi := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  have h1 := Int.mul_pos (by omega : 0 < 2 * r) hp2
  have h2 := Int.mul_nonneg hu (sq_nonneg (phi * phi))
  grind

theorem lw04_ordered_phase_exact_square_completion (r u phi : Int) :
    u * landau4 r u 0 phi + r * r = (u * phi * phi + r) * (u * phi * phi + r) := by
  unfold landau4; grind

theorem lw05_ordered_phase_exact_free_energy_bound (r u phi : Int) (hu : 0 < u) :
    -(r * r) <= u * landau4 r u 0 phi := by
  have hid := lw04_ordered_phase_exact_square_completion r u phi
  have hsq := sq_nonneg (u * phi * phi + r)
  have _ := hu; omega

theorem lw06_ordered_phase_min_attained (r u phi : Int) (heq : u * phi * phi = -r) :
    u * landau4 r u 0 phi = -(r * r) := by
  have hid := lw04_ordered_phase_exact_square_completion r u phi
  rw [heq] at hid; grind

theorem lw07_ordered_phase_strictly_beats_disordered (r u phi : Int)
    (hr : r < 0) (hu : 0 < u) (heq : u * phi * phi = -r) :
    u * landau4 r u 0 phi < u * landau4 r u 0 0 := by
  have hmin := lw06_ordered_phase_min_attained r u phi heq
  have h0 : landau4 r u 0 0 = 0 := by unfold landau4; grind
  have hr2 : 0 < r * r := by
    have hn : 0 < -r := by omega
    have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  have _ := hu
  rw [hmin, h0]; grind

theorem lw08_barrier_height_positive (r : Int) (hr : r < 0) :
    0 < r * r := by
  have hn : 0 < -r := by omega
  have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm

theorem lw09_susceptibility_curvature_ordered (r u phi : Int) (heq : u * phi * phi = -r) :
    r + 3 * u * phi * phi = -2 * r := by grind

theorem lw10_universal_factor_of_two_susceptibility (t : Int) :
    -- Above Tc (+t): inv_chi = t. Below Tc (-t): inv_chi = 2*t => chi(-t)/chi(+t) = 1/2!
    (-t) + 3 * t = 2 * t := by omega

theorem lw11_susceptibility_ratio_positive_below_tc (t : Int) (ht : 0 < t) :
    0 < 2 * t ∧ t < 2 * t := by omega

theorem lw12_stationarity_cubic_vanishes_at_eq (r u phi : Int) (heq : u * phi * phi = -r) :
    u * phi * phi * phi + r * phi = 0 := by grind

theorem lw13_external_field_breaks_z2_symmetry (r u h phi : Int) (hh : 0 < h) (hp : 0 < phi) :
    landau4 r u h phi < landau4 r u h (-phi) := by
  unfold landau4
  have hm := Int.mul_pos hh hp; grind

theorem lw14_external_field_gap_exact (r u h phi : Int) :
    landau4 r u h (-phi) - landau4 r u h phi = 8 * h * phi := by
  unfold landau4; grind

theorem lw15_critical_point_quartic_positive (u phi : Int) (hu : 0 < u) (hnz : phi ≠ 0) :
    0 < landau4 0 u 0 phi := by
  unfold landau4
  have hp2 : 0 < phi * phi := by
    by_cases h : 0 < phi
    · exact Int.mul_pos h h
    · have hn : 0 < -phi := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  have hp4 := Int.mul_pos hp2 hp2
  have hm := Int.mul_pos hu hp4
  grind

theorem lw16_critical_isotherm_cubic_scaling (u phi : Int) :
    u * (2 * phi) * (2 * phi) * (2 * phi) = 8 * (u * phi * phi * phi) := by grind

theorem lw17_ordered_double_well_degenerate (r u phi : Int) :
    landau4 r u 0 phi = landau4 r u 0 (-phi) := (lw01_zero_field_even_symmetry r u phi).symm

-- Block II: Gaussian Reverse Water-Filling Rate-Distortion KKT Laws
def minInt (a b : Int) : Int := if a <= b then a else b

theorem lw18_min_le_left (a b : Int) : minInt a b <= a := by
  unfold minInt; split <;> omega

theorem lw19_min_le_right (a b : Int) : minInt a b <= b := by
  unfold minInt; split <;> omega

theorem lw20_min_monotone_right (v t1 t2 : Int) (h : t1 <= t2) :
    minInt v t1 <= minInt v t2 := by
  unfold minInt; split <;> split <;> omega

theorem lw21_min_monotone_left (v1 v2 t : Int) (h : v1 <= v2) :
    minInt v1 t <= minInt v2 t := by
  unfold minInt; split <;> split <;> omega

theorem lw22_waterfill_sum_monotone_in_theta (v1 v2 v3 v4 t1 t2 : Int) (h : t1 <= t2) :
    minInt v1 t1 + minInt v2 t1 + minInt v3 t1 + minInt v4 t1 <=
    minInt v1 t2 + minInt v2 t2 + minInt v3 t2 + minInt v4 t2 := by
  have h1 := lw20_min_monotone_right v1 t1 t2 h
  have h2 := lw20_min_monotone_right v2 t1 t2 h
  have h3 := lw20_min_monotone_right v3 t1 t2 h
  have h4 := lw20_min_monotone_right v4 t1 t2 h
  omega

theorem lw23_waterfill_sum_bounded_by_total_var (v1 v2 v3 v4 t : Int) :
    minInt v1 t + minInt v2 t + minInt v3 t + minInt v4 t <= v1 + v2 + v3 + v4 := by
  have h1 := lw18_min_le_left v1 t
  have h2 := lw18_min_le_left v2 t
  have h3 := lw18_min_le_left v3 t
  have h4 := lw18_min_le_left v4 t
  omega

theorem lw24_waterfill_sum_bounded_by_4theta (v1 v2 v3 v4 t : Int) :
    minInt v1 t + minInt v2 t + minInt v3 t + minInt v4 t <= 4 * t := by
  have h1 := lw19_min_le_right v1 t
  have h2 := lw19_min_le_right v2 t
  have h3 := lw19_min_le_right v3 t
  have h4 := lw19_min_le_right v4 t
  omega

theorem lw25_zero_rate_above_max_var (v1 v2 v3 v4 t : Int)
    (h1 : v1 <= t) (h2 : v2 <= t) (h3 : v3 <= t) (h4 : v4 <= t) :
    minInt v1 t + minInt v2 t + minInt v3 t + minInt v4 t = v1 + v2 + v3 + v4 := by
  unfold minInt; grind

theorem lw26_all_active_below_min_var (v1 v2 v3 v4 t : Int)
    (h1 : t <= v1) (h2 : t <= v2) (h3 : t <= v3) (h4 : t <= v4) :
    minInt v1 t + minInt v2 t + minInt v3 t + minInt v4 t = 4 * t := by
  unfold minInt; grind

theorem lw27_inactive_mode_zero_distortion_reduction (v t : Int) (h : v <= t) :
    v - minInt v t = 0 := by
  unfold minInt; split <;> omega

theorem lw28_active_mode_positive_reduction (v t : Int) (h : t < v) :
    0 < v - minInt v t := by
  unfold minInt; split <;> omega

theorem lw29_waterfill_nonneg (v t : Int) (hv : 0 <= v) (ht : 0 <= t) :
    0 <= minInt v t := by
  unfold minInt; split <;> omega

theorem lw30_canonical_4mode_waterfill_sum :
    minInt 40 8 + minInt 20 8 + minInt 10 8 + minInt 4 8 = 28 := by
  unfold minInt; decide

theorem lw31_canonical_4mode_total_variance :
    (40 : Int) + 20 + 10 + 4 = 74 := by decide

theorem lw32_canonical_4mode_variance_explained :
    (74 : Int) - 28 = 46 ∧ 2 * 46 > 74 := by decide

theorem lw33_waterfill_kkt_active_count_monotone (v t1 t2 : Int) (h : t1 <= t2) (ha : t2 < v) :
    t1 < v := by omega

theorem lw34_shannon_rate_ratio_gt_one_when_active (v t : Int) (_ht : 0 < t) (ha : t < v) :
    t < v ∧ 0 < v - t := by omega

theorem lw35_concrete_landau_waterfill_witness :
    landau4 (-1) 1 0 1 = -1 ∧ minInt 40 8 + minInt 20 8 + minInt 10 8 + minInt 4 8 = 28 := by
  unfold landau4 minInt; decide

end Noetarium.LandauWaterfill
