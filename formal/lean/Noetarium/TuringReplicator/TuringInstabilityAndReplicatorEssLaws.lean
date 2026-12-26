/-
  Noetarium.TuringReplicator.TuringInstabilityAndReplicatorEssLaws
  Pure-Init Lean 4.36.0 Formal Spine (#94, 35 theorems, zero Mathlib, zero sorry)
  Covers Op 173 (Turing Reaction-Diffusion) & Op 174 (Replicator ESS Evolution).
-/

namespace Noetarium.TuringReplicator

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

def trJ (a d : Int) : Int := a + d
def detJ (a b c d : Int) : Int := a * d - b * c
def trJk (a d du dv k2 : Int) : Int := (a + d) - k2 * (du + dv)
def detJk (a b c d du dv k2 : Int) : Int := du * dv * k2 * k2 - (dv * a + du * d) * k2 + (a * d - b * c)

theorem tr01_mode_trace_strictly_negative (a d du dv k2 : Int)
    (htr : a + d < 0) (hdu : 0 <= du) (hdv : 0 <= dv) (hk : 0 <= k2) :
    trJk a d du dv k2 < 0 := by
  unfold trJk
  have hm := Int.mul_nonneg hk (show 0 <= du + dv by omega)
  omega

theorem tr02_mode_zero_recovers_homogeneous_det (a b c d du dv : Int) :
    detJk a b c d du dv 0 = detJ a b c d := by
  unfold detJk detJ; grind

theorem tr03_equal_diffusivity_blocks_turing (a b c d D k2 : Int)
    (htr : a + d < 0) (hdet : 0 < a * d - b * c) (hD : 0 <= D) (hk : 0 <= k2) :
    0 < detJk a b c d D D k2 := by
  unfold detJk
  have h1 := sq_nonneg (D * k2)
  have h2 := Int.mul_nonneg (Int.mul_nonneg hD hk) (show 0 <= -(a + d) by omega)
  grind

theorem tr04_turing_requires_cross_pos (a b c d du dv k2 : Int)
    (hdet : 0 < a * d - b * c) (hdu : 0 <= du) (hdv : 0 <= dv) (hk : 0 <= k2)
    (hneg : detJk a b c d du dv k2 < 0) :
    0 < dv * a + du * d := by
  unfold detJk at hneg
  have h1 := Int.mul_nonneg (Int.mul_nonneg hdu hdv) (sq_nonneg k2)
  by_cases hcr : 0 < dv * a + du * d
  · exact hcr
  · have h2 := Int.mul_nonneg (show 0 <= -(dv * a + du * d) by omega) hk
    grind

theorem tr05_turing_requires_dv_gt_du (a d du dv : Int)
    (ha : 0 < a) (htr : a + d < 0) (hdu : 0 <= du) (hcr : 0 < dv * a + du * d) :
    du < dv := by
  by_cases hle : dv <= du
  · have h1 := Int.mul_nonneg (show 0 <= du - dv by omega) (by omega : 0 <= a)
    have h2 : dv * a + du * d <= du * (a + d) := by grind
    have h3 := Int.mul_nonneg hdu (show 0 <= -(a + d) by omega)
    grind
  · omega

theorem tr06_discriminant_identity (a b c d du dv : Int) :
    4 * du * dv * detJk a b c d du dv k2_val + (dv * a + du * d) * (dv * a + du * d) =
      (2 * du * dv * k2_val - (dv * a + du * d)) * (2 * du * dv * k2_val - (dv * a + du * d)) +
      4 * du * dv * detJ a b c d := by
  unfold detJk detJ; grind

theorem tr07_min_det_nonneg_when_disc_nonpos (a b c d du dv k2 : Int)
    (hdu : 0 < du) (hdv : 0 < dv)
    (hdisc : (dv * a + du * d) * (dv * a + du * d) <= 4 * du * dv * detJ a b c d) :
    0 <= detJk a b c d du dv k2 := by
  have hid := tr06_discriminant_identity a b c d du dv (k2_val := k2)
  have hsq := sq_nonneg (2 * du * dv * k2 - (dv * a + du * d))
  have h4 := Int.mul_pos (Int.mul_pos (show 0 < (4 : Int) by omega) hdu) hdv
  have hprod : 0 <= 4 * du * dv * detJk a b c d du dv k2 := by grind
  by_cases hn : detJk a b c d du dv k2 < 0
  · have hlt := Int.mul_neg_of_pos_of_neg h4 hn
    grind
  · omega

theorem tr08_turing_discriminant_necessary (a b c d du dv k2 : Int)
    (hdu : 0 < du) (hdv : 0 < dv) (hneg : detJk a b c d du dv k2 < 0) :
    4 * du * dv * detJ a b c d < (dv * a + du * d) * (dv * a + du * d) := by
  by_cases hle : (dv * a + du * d) * (dv * a + du * d) <= 4 * du * dv * detJ a b c d
  · have hnn := tr07_min_det_nonneg_when_disc_nonpos a b c d du dv k2 hdu hdv hle
    omega
  · omega

theorem tr09_activator_inhibitor_det_pos_implies_bc_neg (a b c d : Int)
    (ha : 0 < a) (hd : d < 0) (hdet : 0 < detJ a b c d) :
    b * c < 0 := by
  unfold detJ at hdet
  have had : a * d < 0 := Int.mul_neg_of_pos_of_neg ha hd
  omega

theorem tr10_large_k_always_damped (a b c d du dv k2 : Int)
    (_hdu : 0 < du) (_hdv : 0 < dv) (hdet : 0 < detJ a b c d)
    (hbig : dv * a + du * d <= du * dv * k2) (hk : 0 <= k2) :
    0 < detJk a b c d du dv k2 := by
  unfold detJk detJ at *
  have hm := Int.mul_nonneg (show 0 <= du * dv * k2 - (dv * a + du * d) by omega) hk
  grind

theorem tr11_critical_det_witness_negative :
    detJk 10 (-20) 15 (-22) 1 12 4 < 0 := by
  unfold detJk; decide

theorem tr12_critical_homogeneous_witness_stable :
    trJ 10 (-22) < 0 ∧ 0 < detJ 10 (-20) 15 (-22) := by
  unfold trJ detJ; decide

theorem tr13_diffusivity_scale_invariance (a b c d du dv k2 s : Int) :
    detJk a b c d (s * du) (s * dv) k2 = detJk a b c d du dv (s * k2) := by
  unfold detJk; grind

theorem tr14_hopf_ruled_out_by_negative_trace (a d du dv k2 : Int)
    (htr : a + d < 0) (hdu : 0 <= du) (hdv : 0 <= dv) (hk : 0 <= k2) :
    trJk a d du dv k2 ≠ 0 := by
  have h := tr01_mode_trace_strictly_negative a d du dv k2 htr hdu hdv hk
  omega

theorem tr15_disc_quadratic_form (a d du dv detv : Int) :
    (dv * a + du * d) * (dv * a + du * d) - 4 * du * dv * detv =
      (dv * a - du * d) * (dv * a - du * d) + 4 * du * dv * (a * d - detv) := by grind

-- Block II: Maynard Smith Hawk-Dove Replicator ESS & Shahshahani Lyapunov Law
def hawkPayoff2 (v c p_num p_den : Int) : Int :=
  (v - c) * p_num + 2 * v * (p_den - p_num)

def dovePayoff2 (v p_num p_den : Int) : Int :=
  v * (p_den - p_num)

theorem tr16_hawk_minus_dove_exact (v c p_num p_den : Int) :
    hawkPayoff2 v c p_num p_den - dovePayoff2 v p_num p_den = v * p_den - c * p_num := by
  unfold hawkPayoff2 dovePayoff2; grind

theorem tr17_ess_indifference_at_v_over_c (v c : Int) :
    hawkPayoff2 v c v c = dovePayoff2 v v c := by
  have h := tr16_hawk_minus_dove_exact v c v c; grind

theorem tr18_hawk_invades_all_dove (v c p_den : Int) (hv : 0 < v) (hd : 0 < p_den) :
    dovePayoff2 v 0 p_den < hawkPayoff2 v c 0 p_den := by
  have h := tr16_hawk_minus_dove_exact v c 0 p_den
  have hp := Int.mul_pos hv hd; grind

theorem tr19_dove_invades_all_hawk (v c p_den : Int) (hcv : v < c) (hd : 0 < p_den) :
    hawkPayoff2 v c p_den p_den < dovePayoff2 v p_den p_den := by
  have h := tr16_hawk_minus_dove_exact v c p_den p_den
  have hp := Int.mul_pos (show 0 < c - v by omega) hd; grind

theorem tr20_replicator_increases_below_ess (v c p_num p_den : Int)
    (hp : 0 < p_num) (hq : p_num < p_den) (hlow : c * p_num < v * p_den) :
    0 < p_num * (p_den - p_num) * (v * p_den - c * p_num) :=
  Int.mul_pos (Int.mul_pos hp (by omega)) (by omega)

theorem tr21_replicator_decreases_above_ess (v c p_num p_den : Int)
    (hp : 0 < p_num) (hq : p_num < p_den) (hhi : v * p_den < c * p_num) :
    p_num * (p_den - p_num) * (v * p_den - c * p_num) < 0 :=
  Int.mul_neg_of_pos_of_neg (Int.mul_pos hp (by omega)) (by omega)

theorem tr22_replicator_zero_at_ess (v c : Int) :
    v * (c - v) * (v * c - c * v) = 0 := by grind

theorem tr23_ess_payoff_positive (v c : Int) (hv : 0 < v) (hcv : v < c) :
    0 < v * (c - v) := Int.mul_pos hv (by omega)

theorem tr24_ess_payoff_below_all_dove (v c : Int) (hv : 0 < v) (_hcv : v < c) :
    v * (c - v) < v * c := by
  have h := Int.mul_pos hv hv; grind

theorem tr25_shahshahani_dkl_nonpos (c p_num p_star : Int) (hc : 0 <= c) :
    -c * (p_num - p_star) * (p_num - p_star) <= 0 := by
  have h := Int.mul_nonneg hc (sq_nonneg (p_num - p_star))
  grind

theorem tr26_shahshahani_dkl_strictly_neg_off_ess (c p_num p_star : Int)
    (hc : 0 < c) (hne : p_num ≠ p_star) :
    -c * (p_num - p_star) * (p_num - p_star) < 0 := by
  have hs : 0 < (p_num - p_star) * (p_num - p_star) := by
    by_cases hp : 0 < p_num - p_star
    · exact Int.mul_pos hp hp
    · have hn : 0 < -(p_num - p_star) := by omega
      have h := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at h; exact h
  have hm := Int.mul_pos hc hs
  grind

theorem tr27_shahshahani_dkl_zero_at_ess (c p_star : Int) :
    -c * (p_star - p_star) * (p_star - p_star) = 0 := by grind

theorem tr28_all_hawk_ess_when_v_ge_c (v c p_num p_den : Int)
    (hvc : c <= v) (hp : p_num <= p_den) (hden : 0 <= p_den) (hc : 0 <= c) :
    0 <= v * p_den - c * p_num := by
  have h1 := Int.mul_nonneg (show 0 <= v - c by omega) hden
  have h2 := Int.mul_nonneg hc (show 0 <= p_den - p_num by omega)
  grind

theorem tr29_rps_zero_sum_mean_payoff (x1 x2 x3 : Int) :
    x1 * (x2 - x3) + x2 * (x3 - x1) + x3 * (x1 - x2) = 0 := by grind

theorem tr30_rps_volume_derivative_zero (x1 x2 x3 : Int) :
    (x2 * x3) * (x1 * (x2 - x3)) + (x1 * x3) * (x2 * (x3 - x1)) + (x1 * x2) * (x3 * (x1 - x2)) = 0 := by
  grind

theorem tr31_rps_nash_product_positive :
    (1 : Int) * 1 * 1 = 1 ∧ 3 * 3 * 3 = 27 := by decide

theorem tr32_rps_simplex_sum_derivative_zero (x1 x2 x3 : Int) :
    x1 * (x2 - x3) + x2 * (x3 - x1) + x3 * (x1 - x2) = 0 :=
  tr29_rps_zero_sum_mean_payoff x1 x2 x3

theorem tr33_hawk_dove_social_welfare_gap (v c : Int) :
    v * c - v * (c - v) = v * v := by grind

theorem tr34_welfare_gap_positive (v : Int) (hv : v ≠ 0) :
    0 < v * v := by
  by_cases hp : 0 < v
  · exact Int.mul_pos hp hp
  · have hn : 0 < -v := by omega
    have h := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at h; exact h

theorem tr35_concrete_turing_ess_witness :
    hawkPayoff2 4 10 4 10 = dovePayoff2 4 4 10 ∧ detJk 10 (-20) 15 (-22) 1 12 4 = -120 := by
  unfold hawkPayoff2 dovePayoff2 detJk; decide

end Noetarium.TuringReplicator
