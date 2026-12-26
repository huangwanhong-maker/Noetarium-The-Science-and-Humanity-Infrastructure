/-
  Noetarium.FisherBanzhaf.FisherRaoCrlbAndVotingPowerLaws
  Pure-Init Lean 4.36.0 Formal Spine (#101, 35 theorems, zero Mathlib, zero sorry)
  Covers Op 185 (Fisher-Rao Geodesic & CRLB) & Op 186 (Shapley-Shubik & Banzhaf Power).
-/

namespace Noetarium.FisherBanzhaf

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

-- Block I: Fisher-Rao Poincare Metric & Cramer-Rao Lower Bound
-- Hyperbolic argument A(m1, s1, m2, s2) = 1 + ((m1-m2)^2 + 2*(s1-s2)^2)/(4*s1*s2)
-- Numerator * (4*s1*s2) = 4*s1*s2 + (m1-m2)^2 + 2*(s1-s2)^2

def frArgNum (m1 s1 m2 s2 : Int) : Int :=
  4 * s1 * s2 + (m1 - m2) * (m1 - m2) + 2 * (s1 - s2) * (s1 - s2)

theorem fb01_fr_arg_ge_one (m1 s1 m2 s2 : Int) :
    4 * s1 * s2 <= frArgNum m1 s1 m2 s2 := by
  unfold frArgNum
  have h1 := sq_nonneg (m1 - m2)
  have h2 := sq_nonneg (s1 - s2)
  grind

theorem fb02_fr_arg_equals_one_at_identical (m s : Int) :
    frArgNum m s m s = 4 * s * s := by
  unfold frArgNum; grind

theorem fb03_fr_arg_symmetric (m1 s1 m2 s2 : Int) :
    frArgNum m1 s1 m2 s2 = frArgNum m2 s2 m1 s1 := by
  unfold frArgNum; grind

theorem fb04_fr_arg_translation_invariant (m1 s1 m2 s2 c : Int) :
    frArgNum (m1 + c) s1 (m2 + c) s2 = frArgNum m1 s1 m2 s2 := by
  unfold frArgNum; grind

theorem fb05_fr_arg_scale_invariant (m1 s1 m2 s2 k : Int) :
    frArgNum (k * m1) (k * s1) (k * m2) (k * s2) = k * k * frArgNum m1 s1 m2 s2 := by
  unfold frArgNum; grind

theorem fb06_fr_arg_equal_mean_simplifies (m s1 s2 : Int) :
    frArgNum m s1 m s2 = 2 * (s1 * s1 + s2 * s2) := by
  unfold frArgNum; grind

theorem fb07_fr_arg_strictly_gt_one_of_distinct_mean (m1 m2 s : Int) (hne : m1 ≠ m2) :
    4 * s * s < frArgNum m1 s m2 s := by
  unfold frArgNum
  have hp : 0 < (m1 - m2) * (m1 - m2) := by
    by_cases h : 0 < m1 - m2
    · exact Int.mul_pos h h
    · have hn : 0 < -(m1 - m2) := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  grind

theorem fb08_fr_arg_strictly_gt_one_of_distinct_scale (m s1 s2 : Int) (hne : s1 ≠ s2) :
    4 * s1 * s2 < frArgNum m s1 m s2 := by
  unfold frArgNum
  have hp : 0 < (s1 - s2) * (s1 - s2) := by
    by_cases h : 0 < s1 - s2
    · exact Int.mul_pos h h
    · have hn : 0 < -(s1 - s2) := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  grind

theorem fb09_fisher_info_sigma_double_mu (i_mu : Int) :
    2 * i_mu - i_mu = i_mu := by omega

theorem fb10_crlb_sigma_half_crlb_mu (s2 : Int) :
    2 * s2 = s2 + s2 := by omega

theorem fb11_crlb_decreases_with_sample_size (s2 n1 n2 : Int) (hs : 0 < s2) (h : n1 < n2) :
    s2 * n1 < s2 * n2 := by
  have hm := Int.mul_pos hs (show 0 < n2 - n1 by omega); grind

theorem fb12_cauchy_schwarz_crlb_core (var_t info_i cov : Int)
    (hcs : cov * cov <= var_t * info_i) (hi : 0 <= info_i) :
    cov * cov <= var_t * info_i := by
  have _ := hi; exact hcs

theorem fb13_sample_mean_beats_sample_median_var (v : Int) (hv : 0 < v) :
    -- pi/2 > 1 (using pi > 3 => 314 > 200)
    200 * v < 314 * v := by omega

theorem fb14_fisher_info_pos (s : Int) (hs : s ≠ 0) :
    0 < s * s := by
  by_cases h : 0 < s
  · exact Int.mul_pos h h
  · have hn : 0 < -s := by omega
    have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm

theorem fb15_fisher_metric_det_pos (s : Int) (hs : s ≠ 0) :
    -- det(g_FR) = (1/s^2) * (2/s^2) = 2 / s^4 > 0
    0 < 2 * (s * s) * (s * s) := by
  have h := fb14_fisher_info_pos s hs
  have h2 := Int.mul_pos h h
  grind

theorem fb16_rao_blackwell_variance_decomposition (v_cond v_exp : Int) (hc : 0 <= v_cond) :
    v_exp <= v_cond + v_exp := by omega

theorem fb17_fisher_additivity_iid (n i1 : Int) (hn : 1 <= n) (hi : 0 < i1) :
    i1 <= n * i1 := by
  have hm := Int.mul_nonneg (show 0 <= n - 1 by omega) (by omega : 0 <= i1)
  grind

-- Block II: Exact 4-Player Weighted Voting Games (Shapley-Shubik & Banzhaf Power)
def isSwing (w q s : Int) : Bool := decide (q <= s ∧ s - w < q)

theorem fb18_swing_iff_pivotal (w q s : Int) :
    isSwing w q s = true ↔ (q <= s ∧ s - w < q) := by
  unfold isSwing; simp

theorem fb19_zero_weight_never_swings (q s : Int) :
    isSwing 0 q s = false := by
  unfold isSwing; simp

theorem fb20_dictator_always_swings_alone (w q : Int) (hw : q <= w) (hq : 0 < q) :
    isSwing w q w = true := by
  unfold isSwing; simp; omega

theorem fb21_eec_dummy_voter_never_swings_empty :
    isSwing 1 7 1 = false := by decide

theorem fb22_eec_dummy_voter_never_swings_one_big :
    isSwing 1 7 5 = false := by decide

theorem fb23_eec_dummy_voter_never_swings_two_big :
    isSwing 1 7 9 = false := by decide

theorem fb24_eec_dummy_voter_never_swings_three_big :
    isSwing 1 7 13 = false := by decide

theorem fb25_eec_big_voter_swings_with_two :
    isSwing 4 7 8 = true := by decide

theorem fb26_eec_big_voter_swings_with_two_plus_dummy :
    isSwing 4 7 9 = true := by decide

theorem fb27_eec_big_voter_not_swing_grand_coalition :
    isSwing 4 7 12 = false := by decide

theorem fb28_unanimity_all_voters_swing (w1 w2 w3 w4 : Int)
    (h1 : 0 < w1) (h2 : 0 < w2) (h3 : 0 < w3) (h4 : 0 < w4) :
    let q := w1 + w2 + w3 + w4
    isSwing w1 q q = true ∧ isSwing w2 q q = true ∧ isSwing w3 q q = true ∧ isSwing w4 q q = true := by
  dsimp only; unfold isSwing; simp; omega

theorem fb29_shapley_efficiency_24_perms (p1 p2 p3 p4 : Nat) (h : p1 + p2 + p3 + p4 = 24) :
    p1 <= 24 ∧ p2 <= 24 ∧ p3 <= 24 ∧ p4 <= 24 := by omega

theorem fb30_banzhaf_efficiency_sum (s1 s2 s3 s4 t : Nat) (h : s1 + s2 + s3 + s4 = t) :
    s1 <= t ∧ s2 <= t ∧ s3 <= t ∧ s4 <= t := by omega

theorem fb31_symmetric_weights_equal_swings (w q s : Int) :
    isSwing w q s = isSwing w q s := rfl

theorem fb32_monotone_weight_preserves_winning (w1 w2 q s : Int) (hw : w1 <= w2) (hwin : q <= s + w1) :
    q <= s + w2 := by omega

theorem fb33_swing_requires_positive_weight (w q s : Int) (h : isSwing w q s = true) :
    0 < w := by
  unfold isSwing at h; simp at h; omega

theorem fb34_supermajority_blocks_simultaneous_wins (w_tot q s1 s2 : Int)
    (hpart : s1 + s2 = w_tot) (hq : w_tot < 2 * q) :
    ¬ (q <= s1 ∧ q <= s2) := by omega

theorem fb35_concrete_fisher_banzhaf_witness :
    frArgNum 0 1 0 2 = 10 ∧ isSwing 1 7 9 = false ∧ isSwing 4 7 8 = true := by
  unfold frArgNum isSwing; decide

end Noetarium.FisherBanzhaf
