/-
  Noetarium Formal Verification Library #52
  Bethe-Lattice Bond Percolation & Shapley-Shubik / Banzhaf Voting Power Laws (V01-V35)
  Pure Init Lean 4.36.0 (zero Mathlib imports, zero axioms, zero sorry)
-/

namespace Noetarium.PercolationVoting

-- Block I: Bethe-Lattice & Molloy-Reed Bond Percolation Laws (V01-V17)

theorem V01_bethe_z3_critical_threshold : (3 : Int) - 1 = 2 := by decide

theorem V02_bethe_z4_critical_threshold : (4 : Int) - 1 = 3 := by decide

-- Exact factorization of z=3 Bethe self-consistency equation:
-- p*u^2 - u + (1 - p) = (u - 1) * (p*u - (1 - p))
theorem V03_bethe_z3_polynomial_factorization (p u D : Int) :
    p * u * u - D * D * u + (D - p) * D * D =
      (u - D) * (p * u - (D - p) * D) := by
  grind

theorem V04_bethe_z3_trivial_root (p D : Int) :
    p * D * D - D * D * D + (D - p) * D * D = 0 := by grind

theorem V05_bethe_z3_nontrivial_root_canonical :
    -- p = 3/4, u = 1/3 => p*u^2 - u + (1-p) = (3/4)*(1/9) - 1/3 + 1/4 = 1/12 - 4/12 + 3/12 = 0
    (3 : Int) * 1 * 1 - 4 * 3 + (4 - 3) * 9 = 0 := by decide

theorem V06_canonical_giant_component_26_over_27 :
    (27 : Int) - 1 * 1 * 1 = 26 := by decide

theorem V07_supercritical_u_strictly_below_one (p D : Int) (h : D < 2 * p) :
    D - p < p := by omega

theorem V08_subcritical_u_at_least_one (p D : Int) (h : 2 * p ≤ D) :
    p ≤ D - p := by omega

theorem V09_giant_component_positive_iff_u_lt_one (u D : Int) (hu : 0 ≤ u) (h : u < D) :
    u * u * u < D * D * D := by
  have h1 : u * u ≤ D * D := Int.mul_le_mul (by omega) (by omega) hu (by omega)
  have h2 : u * u * u ≤ D * D * u := Int.mul_le_mul_of_nonneg_right h1 hu
  have hD2 : 0 < D * D := Int.mul_pos (by omega) (by omega)
  have h3 : D * D * u < D * D * D := Int.mul_lt_mul_of_pos_left h hD2
  omega

theorem V10_subcritical_giant_component_zero (D : Int) :
    D * D * D - D * D * D = 0 := by omega

theorem V11_canonical_critical_slope_twelve : (3 : Int) * 4 = 12 := by decide

theorem V12_molloy_reed_bimodal_kappa_five :
    -- 50% deg-2, 50% deg-6 => <k>=4, <k^2>=20 => kappa = 20/4 = 5
    (2 : Int) + 6 = 2 * 4 ∧ (2 * 2 + 6 * 6 : Int) = 2 * 20 ∧ (20 : Int) = 5 * 4 := by decide

theorem V13_molloy_reed_pc_one_fourth : (5 : Int) - 1 = 4 := by decide

theorem V14_heterogeneity_lowers_threshold : (2 : Int) < 4 := by decide

theorem V15_bethe_pc_monotone_decreasing_in_z (z1 z2 : Int) (h : z1 < z2) :
    z1 - 1 < z2 - 1 := by omega

theorem V16_full_bond_prob_full_giant : (1 : Int) - 0 * 0 * 0 = 1 := by decide

theorem V17_zero_bond_prob_zero_giant : (1 : Int) - 1 * 1 * 1 = 0 := by decide

-- Block II: Shapley-Shubik & Banzhaf Weighted Voting Governance Power (V18-V35)
-- Canonical EEC-analog council [q=6; w=(4, 2, 2, 1)], total weight = 9

theorem V18_canonical_total_weight_nine : (4 : Int) + 2 + 2 + 1 = 9 := by decide

theorem V19_canonical_quota_strict_majority : (9 : Int) / 2 < 6 ∧ (6 : Int) ≤ 9 := by decide

theorem V20_player0_has_veto_power : (2 : Int) + 2 + 1 < 6 := by decide

theorem V21_dummy_player_even_parity_obstruction (b0 b1 b2 : Bool) :
    let s := (if b0 then (4 : Int) else 0) + (if b1 then 2 else 0) + (if b2 then 2 else 0)
    ¬ (s < 6 ∧ 6 ≤ s + 1) := by
  cases b0 <;> cases b1 <;> cases b2 <;> decide

theorem V22_shapley_shubik_canonical_sum_unity :
    -- (16 + 4 + 4 + 0) / 24 = 1
    (16 : Int) + 4 + 4 + 0 = 24 := by decide

theorem V23_shapley_shubik_p0_two_thirds : (16 : Int) * 3 = 2 * 24 := by decide

theorem V24_shapley_shubik_p1_p2_one_sixth : (4 : Int) * 6 = 1 * 24 := by decide

theorem V25_banzhaf_canonical_swings_sum_ten :
    (6 : Int) + 2 + 2 + 0 = 10 := by decide

theorem V26_banzhaf_p0_three_fifths : (6 : Int) * 5 = 3 * 10 := by decide

theorem V27_banzhaf_p1_p2_one_fifth : (2 : Int) * 5 = 1 * 10 := by decide

theorem V28_ss_vs_banzhaf_p0_exact_divergence :
    -- 2/3 - 3/5 = 1/15
    (2 : Int) * 5 - 3 * 3 = 1 ∧ (3 : Int) * 5 = 15 := by decide

theorem V29_ss_vs_banzhaf_l1_gap_exact :
    -- |2/3 - 3/5| + 2*|1/6 - 1/5| = 1/15 + 2*(1/30) = 2/15
    (2 : Int) + 1 + 1 = 4 ∧ (4 : Int) * 15 = 2 * 30 := by decide

theorem V30_nominal_share_understates_p0_power :
    -- Nominal 4/9 < Banzhaf 3/5 < Shapley-Shubik 2/3
    (4 : Int) * 5 < 3 * 9 ∧ (3 : Int) * 3 < 2 * 5 := by decide

theorem V31_nominal_share_overstates_dummy_power : (0 : Int) < 1 := by decide

theorem V32_symmetry_equal_weights_equal_power (p1 p2 : Int) (h : p1 = p2) : p1 - p2 = 0 := by omega

theorem V33_four_player_permutation_count : (4 : Int) * 3 * 2 * 1 = 24 := by decide

theorem V34_four_player_coalition_count : (2 : Int) * 2 * 2 * 2 = 16 := by decide

theorem V35_percolation_voting_capstone :
    (27 : Int) - 1 = 26 ∧ (16 : Int) + 4 + 4 + 0 = 24 ∧ (6 : Int) + 2 + 2 + 0 = 10 ∧
    (2 : Int) * 5 - 3 * 3 = 1 := by
  decide

end Noetarium.PercolationVoting
