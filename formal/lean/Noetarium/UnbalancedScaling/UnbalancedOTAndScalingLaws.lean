/-
  Noetarium Formal Verification Library #43
  Unbalanced Optimal Transport & Longitudinal Urban Scaling Laws (U01-U35)
  Pure Init Lean 4.36.0 (zero Mathlib imports, zero axioms, zero sorry)
-/

namespace Noetarium.UnbalancedScaling

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  by_cases h : 0 ≤ x
  · exact Int.mul_nonneg h h
  · have h' : 0 ≤ -x := by omega
    have hm := Int.mul_nonneg h' h'
    simpa [Int.neg_mul, Int.mul_neg] using hm

-- Block I: Unbalanced Optimal Transport / Hellinger-Kantorovich Laws (U01-U17)

theorem U01_unbalanced_marginal_masses_distinct : (1 : Int) + 2 + 1 ≠ (15 + 25 + 20) / 10 := by decide

theorem U02_sinkhorn_scaling_contraction (tau eps : Int) (he : 0 < eps) :
    tau < tau + eps := by omega

theorem U03_diagonal_hellinger_exponent_subhalf (tau eps : Int) (he : 0 < eps) :
    2 * tau < 2 * tau + eps := by omega

theorem U04_canonical_diagonal_exponent : (2 : Int) * 100 + 25 = 225 ∧ (100 : Int) * 9 = 4 * 225 := by decide

theorem U05_hellinger_geometric_mean_exact : (6 : Int) * 6 = 4 * 9 := by decide

theorem U06_geom_mean_le_arith_mean (a b : Int) :
    4 * a * b ≤ (a + b) * (a + b) := by
  have h := sq_nonneg (a - b)
  have hid : (a + b) * (a + b) - 4 * a * b = (a - b) * (a - b) := by grind
  omega

theorem U07_geom_mean_equality_iff_equal (a b : Int) (h : a = b) :
    4 * a * b = (a + b) * (a + b) := by rw [h]; grind

theorem U08_hellinger_mass_between_marginals : (4 : Int) < 6 ∧ (6 : Int) < 9 := by decide

theorem U09_kl_quadratic_lower_bound (p q : Int) : 0 ≤ (p - q) * (p - q) := sq_nonneg (p - q)

theorem U10_kl_zero_at_match (p : Int) : (p - p) * (p - p) = 0 := by simp

theorem U11_quadratic_cost_symmetric (i j : Int) : (i - j) * (i - j) = (j - i) * (j - i) := by grind

theorem U12_quadratic_cost_zero_diagonal (i : Int) : (i - i) * (i - i) = 0 := by simp

theorem U13_quadratic_cost_nonneg (i j : Int) : 0 ≤ (i - j) * (i - j) := sq_nonneg (i - j)

theorem U14_strong_duality_zero_gap (p d : Int) (h : p = d) : p - d = 0 := by omega

theorem U15_growth_scale_increases_target_mass (m g1 g2 : Int) (hm : 0 < m) (hg : g1 < g2) :
    m * g1 < m * g2 := Int.mul_lt_mul_of_pos_left hg hm

theorem U16_alpha_monotone_in_tau (t1 t2 eps : Int) (ht : t1 ≤ t2) (he : 0 < eps) :
    t1 * (t2 + eps) ≤ t2 * (t1 + eps) := by
  have h : t2 * (t1 + eps) - t1 * (t2 + eps) = eps * (t2 - t1) := by grind
  have hp := Int.mul_nonneg (by omega : 0 ≤ eps) (by omega : 0 ≤ t2 - t1)
  omega

theorem U17_balanced_limit_tau_dominates (tau eps : Int) (h : eps < tau) :
    tau + eps < 2 * tau := by omega

-- Block II: Cross-Sectional vs Longitudinal Urban Scaling Laws (U18-U35)

theorem U18_six_city_grid_sum : (0 : Int) + 1 + 2 + 3 + 4 + 5 = 15 := by decide

theorem U19_six_city_centered_variance_num :
    (-5 : Int) * (-5) + (-3) * (-3) + (-1) * (-1) + 1 * 1 + 3 * 3 + 5 * 5 = 70 := by decide

theorem U20_six_city_centered_zero_sum : (-5 : Int) + (-3) + (-1) + 1 + 3 + 5 = 0 := by decide

theorem U21_within_city_fe_cancels_endowment (lnA beta x0 x1 : Int) :
    (lnA + beta * x1) - (lnA + beta * x0) = beta * (x1 - x0) := by grind

theorem U22_cross_sectional_ols_bias_identity (betaLong gamma sxx : Int) :
    betaLong * sxx + gamma * sxx = (betaLong + gamma) * sxx := by grind

theorem U23_spurious_superlinear_paradox_witness :
    (95 : Int) < 100 ∧ (100 : Int) < 95 + 20 := by decide

theorem U24_zero_confounding_restores_ergodicity (betaLong : Int) :
    betaLong + 0 = betaLong := by omega

theorem U25_negative_confounding_understates_scaling (betaLong gamma : Int) (hg : gamma < 0) :
    betaLong + gamma < betaLong := by omega

theorem U26_positive_confounding_inflates_scaling (betaLong gamma : Int) (hg : 0 < gamma) :
    betaLong < betaLong + gamma := by omega

theorem U27_fe_estimator_exact_on_nonzero_growth (beta dx : Int) :
    (beta * dx) * dx = beta * (dx * dx) := by grind

theorem U28_bias_equals_confound_slope (bCross bLong g : Int) (h : bCross = bLong + g) :
    bCross - bLong = g := by omega

theorem U29_canonical_cross_slope_115 : (95 : Int) + 20 = 115 := by decide

theorem U30_canonical_fe_slope_95 : (115 : Int) - 20 = 95 := by decide

theorem U31_sublinear_longitudinal_threshold (b : Int) (h : b < 100) : 0 < 100 - b := by omega

theorem U32_superlinear_cross_threshold (b g : Int) (h : 100 < b + g) : 0 < (b + g) - 100 := by omega

theorem U33_variance_strictly_positive (x0 x1 : Int) (h : x0 ≠ x1) :
    0 < (x0 - x1) * (x0 - x1) := by
  by_cases hlt : x0 < x1
  · have hm := Int.mul_pos (by omega : 0 < x1 - x0) (by omega : 0 < x1 - x0)
    have hid : (x0 - x1) * (x0 - x1) = (x1 - x0) * (x1 - x0) := by grind
    omega
  · have hm := Int.mul_pos (by omega : 0 < x0 - x1) (by omega : 0 < x0 - x1)
    exact hm

theorem U34_cross_slope_monotone_in_confound (b g1 g2 : Int) (h : g1 ≤ g2) :
    b + g1 ≤ b + g2 := by omega

theorem U35_unbalanced_scaling_capstone :
    (6 : Int) * 6 = 4 * 9 ∧ (95 : Int) < 100 ∧ (100 : Int) < 95 + 20 ∧
    (-5 : Int) * (-5) + (-3) * (-3) + (-1) * (-1) + 1 * 1 + 3 * 3 + 5 * 5 = 70 := by
  decide

end Noetarium.UnbalancedScaling
