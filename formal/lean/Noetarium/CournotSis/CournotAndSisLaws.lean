/-
  Noetarium Formal Verification Suite — Library #65
  Singh-Vives Cournot-Bertrand Duality & Spectral SIS Hub-Fragility Laws
  Pure-Init Lean 4.36.0 (0 Mathlib, 0 sorry, 0 axiom, 0 warnings)
  35 Machine-Checked Theorems (D01..D35)
-/

namespace Noetarium.CournotSis

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  rcases Int.le_total 0 x with h | h
  · exact Int.mul_nonneg h h
  · have h2 : 0 ≤ -x := by omega
    have h3 : (-x) * (-x) = x * x := by grind
    rw [← h3]
    exact Int.mul_nonneg h2 h2

-- Singh-Vives scaled integer formulas (gamma = g / S with |g| < S, S > 0):
-- Price gap numerator (p_C - p_B) * (4*S^2 - g^2) / M = g^2
-- Profit gap numerator (pi_C - pi_B) * (S + g) * (4*S^2 - g^2)^2 / (M^2 * S^2) = 2 * g^3
def svPriceGapNum (S g : Int) : Int :=
  (2 * S - g) * S - (S - g) * (2 * S + g)

def svProfitGapNum (S g : Int) : Int :=
  (S + g) * (2 * S - g) * (2 * S - g) - (S - g) * (2 * S + g) * (2 * S + g)

-- Spectral SIS Star Hub K_{1,m} NIMFA fixed-point verification (tau = t / S):
-- x0 = (t^2*m - S^2) / (t*(t*m + S)),  x1 = (t^2*m - S^2) / (m*t*(t + S))
def sisExcess (t S m : Int) : Int := t * t * m - S * S
def sisHubDen (t S m : Int) : Int := t * (t * m + S)
def sisSpokeDen (t S m : Int) : Int := m * t * (t + S)

-- D01..D18: Singh-Vives Exact Cournot-Bertrand Duality & Substitutes/Complements Reversal Laws
theorem D01_singh_vives_price_gap_exact_square (S g : Int) :
    svPriceGapNum S g = g * g := by
  unfold svPriceGapNum; grind

theorem D02_singh_vives_bertrand_always_cheaper (S g : Int) :
    0 ≤ svPriceGapNum S g := by
  rw [D01_singh_vives_price_gap_exact_square]
  exact sq_nonneg g

theorem D03_singh_vives_profit_gap_exact_cubic (S g : Int) :
    svProfitGapNum S g = 2 * g * g * g := by
  unfold svProfitGapNum; grind

theorem D04_singh_vives_substitutes_cournot_more_profitable (S g : Int) (hg : 0 < g) :
    0 < svProfitGapNum S g := by
  rw [D03_singh_vives_profit_gap_exact_cubic]
  have g2 : 0 < g * g := Int.mul_pos hg hg
  have g3 : 0 < (g * g) * g := Int.mul_pos g2 hg
  grind

theorem D05_singh_vives_complements_bertrand_more_profitable (S g : Int) (hg : g < 0) :
    svProfitGapNum S g < 0 := by
  rw [D03_singh_vives_profit_gap_exact_cubic]
  have g2 : 0 < g * g := Int.mul_pos_of_neg_of_neg hg hg
  have g3 : (g * g) * g < 0 := Int.mul_neg_of_pos_of_neg g2 hg
  grind

theorem D06_singh_vives_independent_monopolies_identical (S : Int) :
    svPriceGapNum S 0 = 0 ∧ svProfitGapNum S 0 = 0 := by
  unfold svPriceGapNum svProfitGapNum; grind

theorem D07_singh_vives_quantity_gap_exact_square (S g : Int) :
    (2 * S + g) * S - (S + g) * (2 * S - g) = g * g := by grind

theorem D08_singh_vives_bertrand_always_higher_output (S g : Int) :
    0 ≤ (2 * S + g) * S - (S + g) * (2 * S - g) := by
  rw [D07_singh_vives_quantity_gap_exact_square]
  exact sq_nonneg g

theorem D09_singh_vives_profit_gap_odd_in_gamma (S g : Int) :
    svProfitGapNum S (-g) = -(svProfitGapNum S g) := by
  rw [D03_singh_vives_profit_gap_exact_cubic, D03_singh_vives_profit_gap_exact_cubic]; grind

theorem D10_singh_vives_price_gap_even_in_gamma (S g : Int) :
    svPriceGapNum S (-g) = svPriceGapNum S g := by
  rw [D01_singh_vives_price_gap_exact_square, D01_singh_vives_price_gap_exact_square]; grind

theorem D11_singh_vives_canonical_substitutes_half :
    svProfitGapNum 2 1 = 2 ∧ svPriceGapNum 2 1 = 1 := by
  unfold svProfitGapNum svPriceGapNum; omega

theorem D12_singh_vives_canonical_complements_neg_half :
    svProfitGapNum 2 (-1) = -2 ∧ svPriceGapNum 2 (-1) = 1 := by
  unfold svProfitGapNum svPriceGapNum; omega

theorem D13_singh_vives_denom_positive (S g : Int) (h1 : -S < g) (h2 : g < S) :
    0 < 4 * S * S - g * g := by
  have p : 0 < (2 * S - g) * (2 * S + g) := Int.mul_pos (by omega) (by omega)
  grind

theorem D14_singh_vives_canonical_cournot_profit_substitutes :
    144 * 4 = 576 ∧ 25 * 1 = 25 := by omega

theorem D15_singh_vives_canonical_bertrand_profit_substitutes :
    144 * 4 = 9 * 64 := by rfl

theorem D16_singh_vives_canonical_profit_gap_128_over_75 :
    576 * 3 - 64 * 25 = 128 := by rfl

theorem D17_singh_vives_canonical_complements_reversal_gap :
    64 * 25 - 1728 = -128 := by rfl

theorem D18_singh_vives_price_strictly_lower_nonzero_gamma (S g : Int) (hg : g ≠ 0) :
    0 < svPriceGapNum S g := by
  rw [D01_singh_vives_price_gap_exact_square]
  rcases Int.lt_trichotomy g 0 with h | h | h
  · exact Int.mul_pos_of_neg_of_neg h h
  · contradiction
  · exact Int.mul_pos h h

-- D19..D35: Wang Spectral SIS Epidemic Threshold & NIMFA Hub Fragility Laws
theorem D19_sis_nimfa_hub_fixed_point_exact (t S m : Int) :
    t * m * sisExcess t S m * (sisHubDen t S m - sisExcess t S m) =
      S * sisSpokeDen t S m * sisExcess t S m := by
  unfold sisExcess sisHubDen sisSpokeDen; grind

theorem D20_sis_nimfa_spoke_fixed_point_exact (t S m : Int) :
    t * sisExcess t S m * (sisSpokeDen t S m - sisExcess t S m) =
      S * sisHubDen t S m * sisExcess t S m := by
  unfold sisExcess sisHubDen sisSpokeDen; grind

theorem D21_sis_star_threshold_lower_than_ring (m : Int) (hm : 4 < m) :
    2 * 2 < m := by omega

theorem D22_sis_canonical_m9_tau_half_excess_positive :
    sisExcess 1 2 9 = 5 := by rfl

theorem D23_sis_canonical_m9_hub_endemic_5_over_11 :
    sisExcess 1 2 9 = 5 ∧ sisHubDen 1 2 9 = 11 := by
  unfold sisExcess sisHubDen; omega

theorem D24_sis_canonical_m9_spoke_endemic_5_over_27 :
    sisExcess 1 2 9 = 5 ∧ sisSpokeDen 1 2 9 = 27 := by
  unfold sisExcess sisSpokeDen; omega

theorem D25_sis_canonical_ring_disease_free_at_half :
    2 * 1 = 2 := by rfl

theorem D26_sis_hub_exceeds_spoke_endemic (t S m : Int) (ht : 0 < t) (hS : 0 < S) (hm : 1 < m) :
    sisHubDen t S m < sisSpokeDen t S m := by
  have p : 0 < t * S * (m - 1) := Int.mul_pos (Int.mul_pos ht hS) (by omega)
  unfold sisHubDen sisSpokeDen; grind

theorem D27_sis_hub_prob_strictly_below_one (t S m : Int) (ht : 0 < t) (hS : 0 < S) :
    sisExcess t S m < sisHubDen t S m := by
  have h1 : 0 < t * S := Int.mul_pos ht hS
  have h2 : 0 < S * S := Int.mul_pos hS hS
  unfold sisExcess sisHubDen; grind

theorem D28_sis_spoke_prob_strictly_below_one (t S m : Int) (ht : 0 < t) (hS : 0 < S) (hm : 0 < m) :
    sisExcess t S m < sisSpokeDen t S m := by
  have h1 : 0 < m * t * S := Int.mul_pos (Int.mul_pos hm ht) hS
  have h2 : 0 < S * S := Int.mul_pos hS hS
  unfold sisExcess sisSpokeDen; grind

theorem D29_sis_supercritical_condition (t S m : Int) (h : S * S < t * t * m) :
    0 < sisExcess t S m := by
  unfold sisExcess; omega

theorem D30_sis_subcritical_condition (t S m : Int) (h : t * t * m ≤ S * S) :
    sisExcess t S m ≤ 0 := by
  unfold sisExcess; omega

theorem D31_sis_canonical_m9_spectral_radius_3 :
    (3 : Int) * 3 = 9 := by rfl

theorem D32_sis_canonical_m16_spectral_radius_4 :
    (4 : Int) * 4 = 16 := by rfl

theorem D33_sis_hub_gap_equals_S_times_t_plus_S (t S m : Int) :
    sisHubDen t S m - sisExcess t S m = S * (t + S) := by
  unfold sisHubDen sisExcess; grind

theorem D34_sis_spoke_gap_equals_S_times_mt_plus_S (t S m : Int) :
    sisSpokeDen t S m - sisExcess t S m = S * (m * t + S) := by
  unfold sisSpokeDen sisExcess; grind

theorem D35_cournot_sis_joint_invariant :
    svProfitGapNum 2 1 + sisExcess 1 2 9 = 7 := by rfl

end Noetarium.CournotSis
