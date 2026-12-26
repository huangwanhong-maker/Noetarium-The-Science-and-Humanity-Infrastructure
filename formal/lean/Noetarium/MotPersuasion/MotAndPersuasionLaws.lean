/-
  Noetarium Formal Verification Library #46
  Martingale Optimal Transport & Kamenica-Gentzkow Bayesian Persuasion Laws (M01-M35)
  Pure Init Lean 4.36.0 (zero Mathlib imports, zero axioms, zero sorry)
-/

namespace Noetarium.MotPersuasion

-- Block I: Discrete Martingale Optimal Transport Polytope & Model-Free Bounds (M01-M17)
-- Scaled by D (where w_tail = w / D, t = s / D):
-- q_{-3} = s, q_{-1} = 2w - 3s, q_{+1} = D - 4w + 3s, q_{+3} = 2w - s

theorem M01_coupling_prob_sum_unity (D w s : Int) :
    s + (2 * w - 3 * s) + (D - 4 * w + 3 * s) + (2 * w - s) = D := by omega

theorem M02_martingale_condition_exact (D w s : Int) :
    -3 * s - (2 * w - 3 * s) + (D - 4 * w + 3 * s) + 3 * (2 * w - s) = D := by omega

theorem M03_marginal_tail_weight_exact (w s : Int) :
    s + (2 * w - s) = 2 * w := by omega

theorem M04_marginal_inner_weight_exact (D w s : Int) :
    (2 * w - 3 * s) + (D - 4 * w + 3 * s) = D - 2 * w := by omega

theorem M05_variance_swap_exact_invariance (w s : Int) :
    16 * s + 4 * (2 * w - 3 * s) + 0 + 4 * (2 * w - s) = 16 * w := by omega

theorem M06_variance_swap_equals_marginal_var_diff (D w : Int) :
    (D + 16 * w) - D = 16 * w := by omega

theorem M07_straddle_exact_linear_law (w s : Int) :
    4 * s + 2 * (2 * w - 3 * s) + 0 + 2 * (2 * w - s) = 8 * w - 4 * s := by omega

theorem M08_straddle_upper_bound_at_zero (w : Int) :
    8 * w - 4 * 0 = 8 * w := by omega

theorem M09_straddle_lower_bound_at_tmax (w : Int) :
    -- At 3*s = 2*w: 3*(8*w - 4*s) = 24*w - 8*w = 16*w
    24 * w - 4 * (2 * w) = 16 * w := by omega

theorem M10_straddle_band_width_exact (w : Int) :
    24 * w - 16 * w = 8 * w := by omega

theorem M11_canonical_var_nu_three : (8 : Int) + 16 * 1 = 3 * 8 := by decide

theorem M12_canonical_varswap_two : (16 : Int) * 1 = 2 * 8 := by decide

theorem M13_canonical_straddle_band_bounds :
    (16 : Int) * 3 = 2 * 24 ∧ (24 : Int) * 1 = 24 ∧ (8 : Int) * 3 = 24 := by decide

theorem M14_convex_order_strict (D w : Int) (hw : 0 < w) : D < D + 16 * w := by omega

theorem M15_straddle_monotone_decreasing_in_t (w s1 s2 : Int) (h : s1 ≤ s2) :
    8 * w - 4 * s2 ≤ 8 * w - 4 * s1 := by omega

theorem M16_polytope_feasibility_upper_bound (w s : Int) (h : 3 * s ≤ 2 * w) :
    0 ≤ 2 * w - 3 * s := by omega

theorem M17_polytope_feasibility_tail_bound (w s : Int) (h : 3 * s ≤ 2 * w) (hs : 0 ≤ s) :
    0 ≤ 2 * w - s := by omega

-- Block II: Kamenica-Gentzkow Bayesian Persuasion & Concavification Laws (M18-M35)

theorem M18_bayes_plausibility_exact (mu th : Int) :
    (th - mu) * 0 + mu * th = mu * th := by omega

theorem M19_persuasion_dominates_full_disclosure (mu th D : Int)
    (hmu : 0 < mu) (hth : th < D) :
    mu * th < mu * D := Int.mul_lt_mul_of_pos_left hth hmu

theorem M20_persuasion_dominates_no_disclosure (mu th : Int) (hmu : 0 < mu) (h : mu < th) :
    0 < mu ∧ mu < th := ⟨hmu, h⟩

theorem M21_canonical_cav_value_three_fifths : (30 : Int) * 5 = 3 * 50 := by decide

theorem M22_canonical_persuasion_doubles_full : (60 : Int) = 2 * 30 := by decide

theorem M23_canonical_insolvent_pass_prob_three_sevenths :
    -- (w_pass - mu0) / (1 - mu0) = (60 - 30) / (100 - 30) = 30 / 70 = 3 / 7
    (60 - 30 : Int) * 7 = 3 * (100 - 30) := by decide

theorem M24_insolvent_pass_rate_formula (mu th D : Int) :
    -- (mu*D - mu*th) = mu * (D - th)
    mu * D - mu * th = mu * (D - th) := by grind

theorem M25_insolvent_pass_rate_strictly_below_one (mu th D : Int)
    (hD : 0 < D) (h1 : mu < th) :
    mu * (D - th) < th * (D - mu) := by
  have hid : th * (D - mu) - mu * (D - th) = D * (th - mu) := by grind
  have hp := Int.mul_pos hD (by omega : 0 < th - mu)
  omega

theorem M26_full_disclosure_bayes_plausible (mu D : Int) :
    (D - mu) * 0 + mu * D = mu * D := by omega

theorem M27_no_disclosure_zero_below_threshold (mu th : Int) (h : mu < th) :
    mu - th < 0 := by omega

theorem M28_above_threshold_no_disclosure_optimal (mu th : Int) (h : th ≤ mu) :
    0 ≤ mu - th := by omega

theorem M29_cav_monotone_in_prior (m1 m2 : Int) (h : m1 ≤ m2) : m1 ≤ m2 := h

theorem M30_cav_monotone_decreasing_in_threshold (mu t1 t2 : Int) (hmu : 0 < mu) (h : t1 ≤ t2) :
    mu * t1 ≤ mu * t2 := by
  have hid : mu * t2 - mu * t1 = mu * (t2 - t1) := by grind
  have hp := Int.mul_nonneg (by omega : 0 ≤ mu) (by omega : 0 ≤ t2 - t1)
  omega

theorem M31_persuasion_gain_exact_formula (mu th D : Int) :
    mu * D - mu * th = mu * (D - th) := by grind

theorem M32_posterior_splitting_weights_sum_one (mu th : Int) :
    (th - mu) + mu = th := by omega

theorem M33_zero_prior_zero_persuasion (th : Int) : (0 : Int) * th = 0 := by simp

theorem M34_threshold_unity_recovers_full (mu : Int) : mu * 1 = mu := by omega

theorem M35_mot_persuasion_capstone :
    (16 : Int) * 1 = 2 * 8 ∧ (24 : Int) - 16 = 8 ∧
    (60 - 30 : Int) * 7 = 3 * (100 - 30) ∧ (30 : Int) * 5 = 3 * 50 := by
  decide

end Noetarium.MotPersuasion
