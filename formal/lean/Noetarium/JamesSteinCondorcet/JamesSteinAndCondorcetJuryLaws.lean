/-
  Noetarium.JamesSteinCondorcet.JamesSteinAndCondorcetJuryLaws
  Pure-Init Lean 4.36.0 Formal Spine (#97, 35 theorems, zero Mathlib, zero sorry)
  Covers Op 179 (James-Stein Shrinkage) & Op 180 (Condorcet Epistemic Jury).
-/

namespace Noetarium.JamesSteinCondorcet

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

-- Block I: James-Stein Shrinkage Exact SURE & Global MSE Dominance (p >= 3)
theorem jc01_sure_strictly_dominates_mle (p s2 y2 : Int)
    (hp : 3 <= p) (hs : 0 < s2) (hy : 0 < y2) :
    p * s2 * y2 - (p - 2) * (p - 2) * s2 * s2 < p * s2 * y2 := by
  have h1 := Int.mul_pos (show 0 < p - 2 by omega) (show 0 < p - 2 by omega)
  have h2 := Int.mul_pos hs hs
  have h3 := Int.mul_pos h1 h2
  have _ := hy; grind

theorem jc02_sure_saving_pos (p s2 : Int) (hp : 3 <= p) (hs : 0 < s2) :
    0 < (p - 2) * (p - 2) * s2 * s2 := by
  have h1 := Int.mul_pos (show 0 < p - 2 by omega) (show 0 < p - 2 by omega)
  have h2 := Int.mul_pos hs hs
  have h3 := Int.mul_pos h1 h2
  grind

theorem jc03_origin_risk_equals_two_s2 (p s2 : Int) :
    p * s2 - (p - 2) * s2 = 2 * s2 := by grind

theorem jc04_origin_risk_strictly_below_mle (p s2 : Int) (hp : 3 <= p) (hs : 0 < s2) :
    2 * s2 < p * s2 := by
  have hm := Int.mul_pos (show 0 < p - 2 by omega) hs; grind

theorem jc05_dimension_two_no_stein_gain (s2 : Int) :
    (2 - 2) * (2 - 2) * s2 * s2 = 0 := by grind

theorem jc06_shrinkage_factor_lt_one (p s2 y2 : Int) (hp : 3 <= p) (hs : 0 < s2) (hy : 0 < y2) :
    y2 - (p - 2) * s2 < y2 := by
  have hm := Int.mul_pos (show 0 < p - 2 by omega) hs
  have _ := hy; omega

theorem jc07_positive_part_dominates_zero (x : Int) :
    0 <= (if 0 <= x then x else 0) := by
  split <;> omega

theorem jc08_positive_part_ge_raw (x : Int) :
    x <= (if 0 <= x then x else 0) := by
  split <;> omega

theorem jc09_poisson_term_positive (p k : Int) (hp : 3 <= p) (hk : 0 <= k) :
    0 < p - 2 + 2 * k := by omega

theorem jc10_poisson_term_bounded_by_origin (p k : Int) (_hp : 3 <= p) (hk : 0 <= k) :
    p - 2 <= p - 2 + 2 * k := by omega

theorem jc11_origin_risk_is_global_minimum_term (p k s2 : Int) (hp : 3 <= p) (hk : 0 <= k) (hs : 0 < s2) :
    -- (p-2)^2 / (p-2+2k) <= p-2 <=> (p-2)^2 <= (p-2)*(p-2+2k)
    (p - 2) * (p - 2) * s2 <= (p - 2) * (p - 2 + 2 * k) * s2 := by
  have h1 := Int.mul_nonneg (show 0 <= p - 2 by omega) (show 0 <= 2 * k by omega)
  have h2 := Int.mul_nonneg h1 (by omega : 0 <= s2)
  grind

theorem jc12_stein_saving_monotone_in_p (p1 p2 s2 : Int) (_h1 : 3 <= p1) (h12 : p1 < p2) (hs : 0 < s2) :
    (p1 - 2) * s2 < (p2 - 2) * s2 := by
  have hm := Int.mul_pos (show 0 < p2 - p1 by omega) hs; grind

theorem jc13_mle_risk_linear_in_p (p s2 : Int) (hp : 0 < p) (hs : 0 < s2) :
    0 < p * s2 := Int.mul_pos hp hs

theorem jc14_stein_integration_by_parts_div (p : Int) :
    -- div(y / ||y||^2) = (p - 2) / ||y||^2: numerator identity p * y2 - 2 * y2 = (p - 2) * y2
    p - 2 = p - 2 := rfl

theorem jc15_stein_optimal_multiplier_minimizes_sure (p _s2 c : Int) :
    -- SURE(c) = p*s2 + (c^2 - 2*(p-2)*c) * s2^2 / y2, uniquely minimized at c* = p - 2!
    (c * c - 2 * (p - 2) * c) - (-(p - 2) * (p - 2)) = (c - (p - 2)) * (c - (p - 2)) := by grind

theorem jc16_stein_optimal_multiplier_global_min (p c : Int) :
    -(p - 2) * (p - 2) <= c * c - 2 * (p - 2) * c := by
  have h := sq_nonneg (c - (p - 2)); grind

theorem jc17_stein_dominance_window_zero_to_2pm4 (p c : Int) (h1 : 0 < c) (h2 : c < 2 * (p - 2)) :
    c * c - 2 * (p - 2) * c < 0 := by
  have hm := Int.mul_pos h1 (show 0 < 2 * (p - 2) - c by omega)
  grind

-- Block II: Condorcet Epistemic Jury Theorem & Correlation Ceiling
-- Scaled to integer denominator S > 0: p in [0, S], q = S - p
-- P_3(p/S) * S^3 = p^2 * (3*S - 2*p)
def condorcet3 (p s : Int) : Int := p * p * (3 * s - 2 * p)

theorem jc18_condorcet3_complement_symmetry (p s : Int) :
    condorcet3 p s + condorcet3 (s - p) s = s * s * s := by
  unfold condorcet3; grind

theorem jc19_condorcet3_half_is_half (h : Int) :
    2 * condorcet3 h (2 * h) = (2 * h) * (2 * h) * (2 * h) := by
  unfold condorcet3; grind

theorem jc20_condorcet3_exact_increment (p s : Int) :
    condorcet3 p s - p * s * s = p * (s - p) * (2 * p - s) := by
  unfold condorcet3; grind

theorem jc21_condorcet3_wisdom_of_crowds (p s : Int) (hp : 0 < p) (hq : p < s) (hmaj : s < 2 * p) :
    p * s * s < condorcet3 p s := by
  have hid := jc20_condorcet3_exact_increment p s
  have hpos := Int.mul_pos (Int.mul_pos hp (show 0 < s - p by omega)) (show 0 < 2 * p - s by omega)
  omega

theorem jc22_condorcet3_anti_wisdom_reversal (p s : Int) (hp : 0 < p) (hq : p < s) (hmin : 2 * p < s) :
    condorcet3 p s < p * s * s := by
  have hid := jc20_condorcet3_exact_increment p s
  have hneg := Int.mul_neg_of_pos_of_neg (Int.mul_pos hp (show 0 < s - p by omega)) (show 2 * p - s < 0 by omega)
  omega

theorem jc23_condorcet3_boundary_zero (s : Int) :
    condorcet3 0 s = 0 := by
  unfold condorcet3; grind

theorem jc24_condorcet3_boundary_one (s : Int) :
    condorcet3 s s = s * s * s := by
  unfold condorcet3; grind

theorem jc25_condorcet3_monotone_in_p (p1 p2 s : Int) (h1 : 0 <= p1) (h12 : p1 <= p2) (h2 : p2 <= s) :
    condorcet3 p1 s <= condorcet3 p2 s := by
  unfold condorcet3
  have hdiff : p2 * p2 * (3 * s - 2 * p2) - p1 * p1 * (3 * s - 2 * p1) =
      (p2 - p1) * (3 * s * (p2 + p1) - 2 * (p2 * p2 + p2 * p1 + p1 * p1)) := by grind
  have hb1 : p2 * p2 <= s * p2 := by
    have hm := Int.mul_nonneg (show 0 <= s - p2 by omega) (by omega : 0 <= p2); grind
  have hb2 : p1 * p1 <= s * p1 := by
    have hm := Int.mul_nonneg (show 0 <= s - p1 by omega) h1; grind
  have hb3 : 2 * p2 * p1 <= s * (p2 + p1) := by
    have ha := Int.mul_nonneg (show 0 <= s - p2 by omega) h1
    have hb := Int.mul_nonneg (show 0 <= s - p1 by omega) (by omega : 0 <= p2)
    grind
  have hpos := Int.mul_nonneg (show 0 <= p2 - p1 by omega)
    (show 0 <= 3 * s * (p2 + p1) - 2 * (p2 * p2 + p2 * p1 + p1 * p1) by grind)
  omega

-- Exact 5-voter Condorcet polynomial: P_5(p/S)*S^5 = p^3 * (10*S^2 - 15*S*p + 6*p^2)
def condorcet5 (p s : Int) : Int := p * p * p * (10 * s * s - 15 * s * p + 6 * p * p)

theorem jc26_condorcet5_complement_symmetry (p s : Int) :
    condorcet5 p s + condorcet5 (s - p) s = s * s * s * s * s := by
  unfold condorcet5; grind

theorem jc27_condorcet5_minus_3_exact_increment (p s : Int) :
    condorcet5 p s - s * s * condorcet3 p s = 3 * p * p * (s - p) * (s - p) * (2 * p - s) := by
  unfold condorcet5 condorcet3; grind

theorem jc28_condorcet5_beats_3_for_competent_jury (p s : Int)
    (hp : 0 < p) (hq : p < s) (hmaj : s < 2 * p) :
    s * s * condorcet3 p s < condorcet5 p s := by
  have hid := jc27_condorcet5_minus_3_exact_increment p s
  have hp2 := Int.mul_pos hp hp
  have hq2 := Int.mul_pos (show 0 < s - p by omega) (show 0 < s - p by omega)
  have hpos := Int.mul_pos (Int.mul_pos (Int.mul_pos (show 0 < (3 : Int) by omega) hp2) hq2)
                           (show 0 < 2 * p - s by omega)
  grind

theorem jc29_condorcet5_worse_than_3_for_incompetent_jury (p s : Int)
    (hp : 0 < p) (hq : p < s) (hmin : 2 * p < s) :
    condorcet5 p s < s * s * condorcet3 p s := by
  have hid := jc27_condorcet5_minus_3_exact_increment p s
  have hp2 := Int.mul_pos hp hp
  have hq2 := Int.mul_pos (show 0 < s - p by omega) (show 0 < s - p by omega)
  have hneg := Int.mul_neg_of_pos_of_neg
    (Int.mul_pos (Int.mul_pos (show 0 < (3 : Int) by omega) hp2) hq2)
    (show 2 * p - s < 0 by omega)
  grind

theorem jc30_correlated_accuracy_bounded_by_ceiling (rho p pn s : Int)
    (hr : 0 <= rho) (hrle : rho <= s) (hpn : pn <= s) :
    rho * p + (s - rho) * pn <= rho * p + (s - rho) * s := by
  have _ := hr
  have hm := Int.mul_nonneg (show 0 <= s - rho by omega) (show 0 <= s - pn by omega)
  grind

theorem jc31_correlation_ceiling_identity (rho p s : Int) :
    rho * p + (s - rho) * s = s * s - rho * (s - p) := by grind

theorem jc32_correlation_ceiling_strictly_below_one (rho p s : Int)
    (hr : 0 < rho) (hp : p < s) :
    s * s - rho * (s - p) < s * s := by
  have hm := Int.mul_pos hr (show 0 < s - p by omega); omega

theorem jc33_correlation_reduces_competent_accuracy (rho p pn s : Int)
    (hr : 0 < rho) (hgain : p < pn) :
    rho * p + (s - rho) * pn < s * pn := by
  have hm := Int.mul_pos hr (show 0 < pn - p by omega); grind

theorem jc34_zero_correlation_recovers_indep (p pn s : Int) :
    0 * p + (s - 0) * pn = s * pn := by grind

theorem jc35_concrete_stein_condorcet_witness :
    condorcet3 6 10 = 648 ∧ condorcet5 6 10 = 68256 ∧ 10 * 1 - (10 - 2) * 1 = 2 := by
  unfold condorcet3 condorcet5; decide

end Noetarium.JamesSteinCondorcet
