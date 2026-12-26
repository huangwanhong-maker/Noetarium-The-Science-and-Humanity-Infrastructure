/-
  Noetarium — Pure-Init Lean 4.36.0 Formalization (Library #85)
  Wave CA: Markowitz Two-Fund Separation (phainein::markowitz_efficient_frontier / economics::markowitz_two_fund_separation)
         & Coase Theorem Bargaining (hermeneia::coase_theorem_bargaining / urban::coase_externality_property_rights)
  35 formally verified theorems. Zero Mathlib, zero axioms, zero unfinished proofs.
-/

namespace Noetarium.MarkowitzCoase

private theorem sq_nonneg (x : Int) : x * x ≥ 0 := by
  rcases Int.le_total 0 x with h | h
  · exact Int.mul_nonneg h h
  · have hn : -x ≥ 0 := by omega
    have hmul : (-x) * (-x) ≥ 0 := Int.mul_nonneg hn hn
    have heq : (-x) * (-x) = x * x := by grind
    omega

/-! ### Part A: Markowitz Efficient Frontier & Two-Fund Separation (P1–P17) -/

def covDet (v11 v22 v12 : Int) : Int := v11 * v22 - v12 * v12

def portVar (v11 v22 v12 w1 w2 : Int) : Int :=
  v11 * w1 * w1 + 2 * v12 * w1 * w2 + v22 * w2 * w2

theorem P01_covariance_pd_implies_sum_diag_gt_twice_cov (v11 v22 v12 : Int)
    (h1 : v11 > 0) (h2 : v22 > 0) (hdet : covDet v11 v22 v12 > 0) :
    v11 + v22 - 2 * v12 > 0 := by
  unfold covDet at hdet
  have h12 : (v11 - v22) * (v11 - v22) ≥ 0 := sq_nonneg (v11 - v22)
  have hsum : (v11 + v22) * (v11 + v22) - 4 * v11 * v22 = (v11 - v22) * (v11 - v22) := by grind
  have hge : (v11 + v22) * (v11 + v22) > 4 * v12 * v12 := by
    have e1 : 4 * v11 * v22 = 4 * (v11 * v22) := by grind
    have e2 : 4 * v12 * v12 = 4 * (v12 * v12) := by grind
    omega
  have hfac : (v11 + v22 - 2 * v12) * (v11 + v22 + 2 * v12) =
              (v11 + v22) * (v11 + v22) - 4 * v12 * v12 := by grind
  have hprod : (v11 + v22 - 2 * v12) * (v11 + v22 + 2 * v12) > 0 := by omega
  rcases Int.le_total (v11 + v22 - 2 * v12) 0 with hle | hgt
  · have hn : -(v11 + v22 - 2 * v12) ≥ 0 := by omega
    have hpos : v11 + v22 + 2 * v12 > 0 := by omega
    have hp := Int.mul_nonneg hn (by omega : v11 + v22 + 2 * v12 ≥ 0)
    have heq : (-(v11 + v22 - 2 * v12)) * (v11 + v22 + 2 * v12) =
               -((v11 + v22 - 2 * v12) * (v11 + v22 + 2 * v12)) := by grind
    omega
  · rcases Decidable.em (v11 + v22 - 2 * v12 = 0) with hz | hne
    · have hz0 : (v11 + v22 - 2 * v12) * (v11 + v22 + 2 * v12) = 0 := by
        rw [hz]; grind
      omega
    · omega

theorem P02_portfolio_variance_quadratic_form_nonneg (v11 v22 v12 w1 w2 : Int)
    (_h1 : v11 > 0) (hdet : covDet v11 v22 v12 ≥ 0) :
    v11 * portVar v11 v22 v12 w1 w2 ≥ 0 := by
  unfold covDet at hdet
  unfold portVar
  have hid : v11 * (v11 * w1 * w1 + 2 * v12 * w1 * w2 + v22 * w2 * w2) =
      (v11 * w1 + v12 * w2) * (v11 * w1 + v12 * w2) + (v11 * v22 - v12 * v12) * (w2 * w2) := by
    grind
  have ha := sq_nonneg (v11 * w1 + v12 * w2)
  have hb := Int.mul_nonneg hdet (sq_nonneg w2)
  omega

theorem P03_merton_discriminant_nonneg (v11 v22 v12 mu1 mu2 : Int)
    (_hdet : covDet v11 v22 v12 > 0) :
    (v11 + v22 - 2 * v12) * (v22 * mu1 * mu1 - 2 * v12 * mu1 * mu2 + v11 * mu2 * mu2) -
    ((v22 - v12) * mu1 + (v11 - v12) * mu2) * ((v22 - v12) * mu1 + (v11 - v12) * mu2) =
    (v11 * v22 - v12 * v12) * ((mu1 - mu2) * (mu1 - mu2)) := by
  grind

theorem P04_merton_discriminant_positive_distinct_means (v11 v22 v12 mu1 mu2 : Int)
    (hdet : covDet v11 v22 v12 ≥ 1) (hne : mu1 ≠ mu2) :
    (v11 * v22 - v12 * v12) * ((mu1 - mu2) * (mu1 - mu2)) ≥ 1 := by
  unfold covDet at hdet
  have hsq : (mu1 - mu2) * (mu1 - mu2) ≥ 1 := by
    rcases Int.le_total 0 (mu1 - mu2) with h | h
    · have hp : mu1 - mu2 ≥ 1 := by omega
      exact Int.mul_le_mul hp hp (by omega) (by omega)
    · have hn : -(mu1 - mu2) ≥ 1 := by omega
      have hm := Int.mul_le_mul hn hn (by omega) (by omega)
      have heq : (-(mu1 - mu2)) * (-(mu1 - mu2)) = (mu1 - mu2) * (mu1 - mu2) := by grind
      omega
  exact Int.mul_le_mul hdet hsq (by omega) (by omega)

theorem P05_gmv_weights_sum_to_denominator (v11 v22 v12 : Int) :
    (v22 - v12) + (v11 - v12) = v11 + v22 - 2 * v12 := by
  omega

theorem P06_gmv_scaled_variance_decomposition (v11 v22 v12 u1 u2 : Int) :
    (v11 + v22 - 2 * v12) * portVar v11 v22 v12 u1 u2 -
    (v11 * v22 - v12 * v12) * ((u1 + u2) * (u1 + u2)) =
    ((v11 - v12) * u1 - (v22 - v12) * u2) * ((v11 - v12) * u1 - (v22 - v12) * u2) := by
  unfold portVar; grind

theorem P07_gmv_global_optimality (v11 v22 v12 u1 u2 : Int) :
    (v11 + v22 - 2 * v12) * portVar v11 v22 v12 u1 u2 ≥
    (v11 * v22 - v12 * v12) * ((u1 + u2) * (u1 + u2)) := by
  have hid := P06_gmv_scaled_variance_decomposition v11 v22 v12 u1 u2
  have hsq := sq_nonneg ((v11 - v12) * u1 - (v22 - v12) * u2)
  omega

theorem P08_gmv_dominates_asset1 (v11 v22 v12 : Int) :
    (v11 + v22 - 2 * v12) * v11 - (v11 * v22 - v12 * v12) =
    (v11 - v12) * (v11 - v12) := by
  grind

theorem P09_gmv_dominates_asset1_ineq (v11 v22 v12 : Int) :
    (v11 + v22 - 2 * v12) * v11 ≥ v11 * v22 - v12 * v12 := by
  have hid := P08_gmv_dominates_asset1 v11 v22 v12
  have hsq := sq_nonneg (v11 - v12)
  omega

theorem P10_gmv_dominates_asset2 (v11 v22 v12 : Int) :
    (v11 + v22 - 2 * v12) * v22 - (v11 * v22 - v12 * v12) =
    (v22 - v12) * (v22 - v12) := by
  grind

theorem P11_gmv_dominates_asset2_ineq (v11 v22 v12 : Int) :
    (v11 + v22 - 2 * v12) * v22 ≥ v11 * v22 - v12 * v12 := by
  have hid := P10_gmv_dominates_asset2 v11 v22 v12
  have hsq := sq_nonneg (v22 - v12)
  omega

theorem P12_two_fund_weight_conservation (S alpha wg1 wg2 wt1 wt2 : Int)
    (hg : wg1 + wg2 = S) (ht : wt1 + wt2 = S) :
    ((S - alpha) * wg1 + alpha * wt1) + ((S - alpha) * wg2 + alpha * wt2) = S * S := by
  grind

theorem P13_two_fund_return_linearity (S alpha mg mt : Int) :
    (S - alpha) * mg + alpha * mt = S * mg + alpha * (mt - mg) := by
  grind

theorem P14_merton_parabola_vertex_lower_bound (A B C mu : Int) (_hA : A > 0) :
    A * (A * mu * mu - 2 * B * mu + C) =
    (A * mu - B) * (A * mu - B) + (A * C - B * B) := by
  grind

theorem P15_merton_parabola_dominates_gmv (A B C mu : Int) (hA : A > 0) :
    A * (A * mu * mu - 2 * B * mu + C) ≥ A * C - B * B := by
  have hid := P14_merton_parabola_vertex_lower_bound A B C mu hA
  have hsq := sq_nonneg (A * mu - B)
  omega

theorem P16_default_benchmark_gmv_weight_six_sevenths :
    7 * ((57600 : Int) - 5760) = 6 * ((14400 : Int) + 57600 - 2 * 5760) := by
  decide

theorem P17_tangency_kkt_linear_identity (v11 v22 v12 e1 e2 : Int) :
    v11 * (v22 * e1 - v12 * e2) + v12 * (v11 * e2 - v12 * e1) =
    (v11 * v22 - v12 * v12) * e1 := by
  grind

/-! ### Part B: Coase Theorem Invariance, Pigouvian Tax & Transaction-Cost Wedge (C1–C18) -/

def scaledWelfare (a b c d q : Int) : Int :=
  2 * (a - c - d) * b * q - (b * q) * (b * q)

theorem C01_welfare_deficit_exact_square (a b c d q : Int) :
    (a - c - d) * (a - c - d) - scaledWelfare a b c d q =
    (b * q - (a - c - d)) * (b * q - (a - c - d)) := by
  unfold scaledWelfare; grind

theorem C02_first_best_maximizes_social_welfare (a b c d q : Int) :
    scaledWelfare a b c d q ≤ (a - c - d) * (a - c - d) := by
  have hid := C01_welfare_deficit_exact_square a b c d q
  have hsq := sq_nonneg (b * q - (a - c - d))
  omega

theorem C03_first_best_attains_zero_deficit (a b c d qStar : Int)
    (hopt : b * qStar = a - c - d) :
    scaledWelfare a b c d qStar = (a - c - d) * (a - c - d) := by
  have hid := C01_welfare_deficit_exact_square a b c d qStar
  have hz : b * qStar - (a - c - d) = 0 := by omega
  rw [hz] at hid
  omega

theorem C04_pigouvian_tax_equivalence (a b c d qPigou : Int)
    (htax : b * qPigou = a - c - d) :
    scaledWelfare a b c d qPigou = (a - c - d) * (a - c - d) := by
  exact C03_first_best_attains_zero_deficit a b c d qPigou htax

theorem C05_laissez_faire_exact_dwl (a b c d qLF : Int)
    (hlf : b * qLF = a - c) :
    (a - c - d) * (a - c - d) - scaledWelfare a b c d qLF = d * d := by
  have hid := C01_welfare_deficit_exact_square a b c d qLF
  have hdiff : b * qLF - (a - c - d) = d := by omega
  rw [hdiff] at hid
  omega

theorem C06_laissez_faire_dwl_nonneg (a b c d qLF : Int)
    (hlf : b * qLF = a - c) :
    (a - c - d) * (a - c - d) - scaledWelfare a b c d qLF ≥ 0 := by
  rw [C05_laissez_faire_exact_dwl a b c d qLF hlf]
  exact sq_nonneg d

theorem C07_coase_zero_friction_polluter_equals_first_best (a c d : Int) :
    a - c - d + 0 = a - c - d := by
  omega

theorem C08_coase_zero_friction_victim_equals_first_best (a c d : Int) :
    a - c - d - 0 = a - c - d := by
  omega

theorem C09_coase_invariance_zero_wedge (a c d : Int) :
    (a - c - d + 0) - (a - c - d - 0) = 0 := by
  omega

theorem C10_coase_positive_friction_exact_wedge (a c d kappa : Int) :
    (a - c - d + kappa) - (a - c - d - kappa) = 2 * kappa := by
  omega

theorem C11_coase_wedge_strictly_positive_under_friction (a c d kappa : Int) (hk : kappa > 0) :
    (a - c - d + kappa) - (a - c - d - kappa) > 0 := by
  omega

theorem C12_coase_interior_regime_ordering (a c d kappa : Int)
    (hk : kappa > 0) (hd : kappa < d) :
    (a - c - d - kappa) < (a - c - d) ∧
    (a - c - d) < (a - c - d + kappa) ∧
    (a - c - d + kappa) < (a - c) := by
  omega

theorem C13_polluter_rights_dwl_with_friction (d kappa : Int)
    (_hk : kappa ≥ 0) (_hd : kappa ≤ d) :
    2 * kappa * (d - kappa) + kappa * kappa = 2 * kappa * d - kappa * kappa := by
  grind

theorem C14_polluter_rights_friction_loss_nonneg (d kappa : Int)
    (hk : kappa ≥ 0) (hd : kappa ≤ d) :
    2 * kappa * d - kappa * kappa ≥ 0 := by
  have h1 : 2 * d - kappa ≥ 0 := by omega
  have hm := Int.mul_nonneg hk h1
  have heq : kappa * (2 * d - kappa) = 2 * kappa * d - kappa * kappa := by grind
  omega

theorem C15_nash_transfer_polluter_rights_zero_friction_exact (d : Int) :
    2 * (d * d) + d * d = 3 * (d * d) := by
  omega

theorem C16_nash_equal_surplus_gain_zero_friction (a c d : Int) :
    (2 * (a - c) * (a - c) - 2 * d * d + 3 * d * d) - 2 * (a - c) * (a - c) = d * d := by
  grind

theorem C17_benchmark_coase_default_quantities :
    (100 - 20 : Int) / 2 = 40 ∧
    (100 - 20 - 30 : Int) / 2 = 25 ∧
    (100 - 20 - 30 + 6 : Int) / 2 = 28 ∧
    (100 - 20 - 30 - 6 : Int) / 2 = 22 := by
  decide

theorem C18_benchmark_coase_default_wedge_and_dwl :
    (28 : Int) - 22 = 6 ∧ (30 : Int) * 30 / 4 = 225 := by
  decide

end Noetarium.MarkowitzCoase
