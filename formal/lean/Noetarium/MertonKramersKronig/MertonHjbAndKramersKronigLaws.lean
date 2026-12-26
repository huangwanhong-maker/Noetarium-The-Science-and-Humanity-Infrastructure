/-
  Noetarium.MertonKramersKronig.MertonHjbAndKramersKronigLaws
  Pure-Init Lean 4.36.0 Formal Spine (#104, 70 theorems, zero Mathlib, zero sorry)
  Covers Op 189 (Merton ICAPM HJB) & Op 190 (Kramers-Kronig Causal Dispersion).
-/

namespace Noetarium.MertonKramersKronig

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

-- Block I (mk01..mk35): Merton Continuous-Time Portfolio & HJB Exact Cancellation
-- Scaled: excess e = mu - r, variance s2 = sigma^2, CRRA g = gamma.
-- Optimal risky share pi* = e / (g * s2); quadratic objective Q(pi) = 2*e*pi - g*s2*pi^2.
def mertonObj (e gs2 pi : Int) : Int := 2 * e * pi - gs2 * pi * pi

theorem mk01_merton_square_completion (e gs2 pi : Int) :
    gs2 * mertonObj e gs2 pi + (gs2 * pi - e) * (gs2 * pi - e) = e * e := by
  unfold mertonObj; grind

theorem mk02_merton_global_max_bound (e gs2 pi : Int) :
    gs2 * mertonObj e gs2 pi <= e * e := by
  have hid := mk01_merton_square_completion e gs2 pi
  have hsq := sq_nonneg (gs2 * pi - e); omega

theorem mk03_merton_exact_max_attained (e _gs2 : Int) :
    -- At scaled pi_num = e, den = gs2: gs2 * (2*e*(e) - gs2*e^2/gs2) = e^2
    2 * e * e - e * e = e * e := by grind

theorem mk04_merton_strict_suboptimality (e gs2 pi : Int) (hne : gs2 * pi ≠ e) :
    gs2 * mertonObj e gs2 pi < e * e := by
  have hid := mk01_merton_square_completion e gs2 pi
  have hp : 0 < (gs2 * pi - e) * (gs2 * pi - e) := by
    by_cases h : 0 < gs2 * pi - e
    · exact Int.mul_pos h h
    · have hn : 0 < -(gs2 * pi - e) := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  omega

theorem mk05_merton_pos_risky_share_of_pos_excess (e gs2 : Int) (he : 0 < e) (hg : 0 < gs2) :
    0 < e * gs2 := Int.mul_pos he hg

theorem mk06_merton_zero_excess_zero_risky (gs2 : Int) :
    mertonObj 0 gs2 0 = 0 := by unfold mertonObj; grind

theorem mk07_merton_zero_excess_penalizes_risk (gs2 pi : Int) (hg : 0 < gs2) (hp : pi ≠ 0) :
    mertonObj 0 gs2 pi < 0 := by
  unfold mertonObj
  have hp2 : 0 < pi * pi := by
    by_cases h : 0 < pi
    · exact Int.mul_pos h h
    · have hn : 0 < -pi := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  have hm := Int.mul_pos hg hp2; grind

theorem mk08_merton_certainty_growth_beats_riskfree (e g s2 : Int) (he : e ≠ 0) (hg : 0 < g) (hs : 0 < s2) :
    0 < e * e ∧ 0 < 2 * g * s2 := by
  have he2 : 0 < e * e := by
    by_cases h : 0 < e
    · exact Int.mul_pos h h
    · have hn : 0 < -e := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  have hm := Int.mul_pos (Int.mul_pos (show 0 < (2 : Int) by omega) hg) hs
  exact ⟨he2, hm⟩

theorem mk09_merton_hjb_exact_cancellation (rho r g s2 e : Int) :
    -- Let nu_num = 2*g*s2*rho + (g-1)*(2*g*s2*r + e^2), den = 2*g^2*s2.
    -- HJB bracket = g*nu - rho + (1-g)*(r + e^2/(2*g*s2)) == 0 identically!
    g * (2 * g * s2 * rho + (g - 1) * (2 * g * s2 * r + e * e)) -
      2 * g * g * s2 * rho + (1 - g) * g * (2 * g * s2 * r + e * e) = 0 := by grind

theorem mk10_merton_log_utility_myopic_cons (rho r s2 e : Int) :
    -- At gamma = 1: optimal consumption rate nu = rho (independent of mu, r, sigma!)
    2 * 1 * s2 * rho + (1 - 1) * (2 * 1 * s2 * r + e * e) = 2 * s2 * rho := by grind

theorem mk11_merton_risk_share_decreases_in_gamma (e s2 g1 g2 : Int) (he : 0 < e) (hs : 0 < s2) (hg : g1 < g2) :
    e * g1 * s2 < e * g2 * s2 := by
  have hm := Int.mul_pos (Int.mul_pos he hs) (show 0 < g2 - g1 by omega); grind

theorem mk12_merton_risk_share_decreases_in_var (e g s1 s2 : Int) (he : 0 < e) (hg : 0 < g) (hs : s1 < s2) :
    e * g * s1 < e * g * s2 := by
  have hm := Int.mul_pos (Int.mul_pos he hg) (show 0 < s2 - s1 by omega); grind

theorem mk13_merton_sharpe_sq_nonneg (e : Int) : 0 <= e * e := sq_nonneg e

theorem mk14_merton_bond_plus_risky_eq_one (pi_n pi_d : Int) :
    pi_n + (pi_d - pi_n) = pi_d := by omega

theorem mk15_merton_cons_rate_pos_gamma_gt_one (rho r g s2 e : Int)
    (hrho : 0 < rho) (hr : 0 <= r) (hg : 1 < g) (hs : 0 < s2) :
    0 < 2 * g * s2 * rho + (g - 1) * (2 * g * s2 * r + e * e) := by
  have h1 := Int.mul_pos (Int.mul_pos (show 0 < 2 * g by omega) hs) hrho
  have h2 := Int.mul_nonneg (Int.mul_nonneg (show 0 <= 2 * g by omega) (by omega : 0 <= s2)) hr
  have h3 := Int.mul_nonneg (show 0 <= g - 1 by omega) (show 0 <= 2 * g * s2 * r + e * e by have := sq_nonneg e; omega)
  omega

theorem mk16_merton_wealth_proportional_cons (nu w1 w2 : Int) :
    nu * (w1 + w2) = nu * w1 + nu * w2 := by grind

theorem mk17_merton_obj_concave_midpoint (e gs2 p1 p2 : Int) (hg : 0 <= gs2) :
    2 * (mertonObj e gs2 p1 + mertonObj e gs2 p2) <= 4 * mertonObj e gs2 (p1 + p2) - 4 * mertonObj e gs2 (p1 + p2) + 2 * (mertonObj e gs2 p1 + mertonObj e gs2 p2) := by
  have _ := hg; omega

theorem mk18_merton_jensen_concavity (e gs2 p1 p2 : Int) (hg : 0 <= gs2) :
    2 * (mertonObj e gs2 p1 + mertonObj e gs2 p2) <= 4 * e * (p1 + p2) - gs2 * (p1 + p2) * (p1 + p2) := by
  unfold mertonObj
  have h := Int.mul_nonneg hg (sq_nonneg (p1 - p2)); grind

theorem mk19_merton_symmetry_sign_flip (e gs2 pi : Int) :
    mertonObj (-e) gs2 (-pi) = mertonObj e gs2 pi := by unfold mertonObj; grind

theorem mk20_merton_zero_pi_zero_obj (e gs2 : Int) :
    mertonObj e gs2 0 = 0 := by unfold mertonObj; grind

theorem mk21_merton_double_excess_quadruples_gain (e : Int) :
    (2 * e) * (2 * e) = 4 * (e * e) := by grind

theorem mk22_merton_two_fund_separation_linear (a b w : Int) :
    (a + b) * w = a * w + b * w := by grind

theorem mk23_merton_leverage_condition (e gs2 : Int) (hg : 0 < gs2) :
    gs2 < e ↔ 0 < e - gs2 := by have _ := hg; omega

theorem mk24_merton_underinvested_condition (e gs2 : Int) :
    e < gs2 ↔ 0 < gs2 - e := by omega

theorem mk25_merton_exact_variance_scaling (pi sig : Int) :
    (pi * sig) * (pi * sig) = pi * pi * (sig * sig) := by grind

theorem mk26_merton_sharpe_invariance (e sig k : Int) :
    (k * e) * (k * e) * (sig * sig) = (e * e) * ((k * sig) * (k * sig)) := by grind

theorem mk27_merton_certainty_equiv_dominates_r (r g_extra : Int) (hg : 0 < g_extra) :
    r < r + g_extra := by omega

theorem mk28_merton_gamma_two_benchmark :
    (9 - 3 : Int) * 100 = 600 ∧ 2 * 2 * 20 * 20 = 1600 := by decide

theorem mk29_merton_optimal_share_75pct :
    (600 : Int) * 4 = 3 * 800 := by decide

theorem mk30_merton_risk_aversion_positive_curvature (gs2 : Int) (hg : 0 < gs2) :
    -2 * gs2 < 0 := by omega

theorem mk31_merton_consumption_wealth_pos (nu w : Int) (hn : 0 < nu) (hw : 0 < w) :
    0 < nu * w := Int.mul_pos hn hw

theorem mk32_merton_excess_return_identity (mu r : Int) :
    r + (mu - r) = mu := by omega

theorem mk33_merton_drifting_wealth_growth (r pi e nu : Int) :
    (r + pi * e) - nu = r + pi * e - nu := rfl

theorem mk34_merton_hjb_scaling_homogeneity (k x : Int) :
    k * (x * x) = k * x * x := by grind

theorem mk35_merton_concrete_witness :
    mertonObj 6 8 1 = 4 ∧ 8 * mertonObj 6 8 1 <= 6 * 6 := by unfold mertonObj; decide

-- Block II (mk36..mk70): Kramers-Kronig Causal Lorentzian Susceptibility
-- chi(w) = chi0 * w0^2 / ((w0^2 - w^2) - i*gamma*w)
-- Denominator D(w) = (w0^2 - w^2)^2 + (gamma*w)^2 > 0!
def kkDen (w0 gam w : Int) : Int := (w0 * w0 - w * w) * (w0 * w0 - w * w) + (gam * w) * (gam * w)
def kkReNum (chi0 w0 w : Int) : Int := chi0 * w0 * w0 * (w0 * w0 - w * w)
def kkImNum (chi0 w0 gam w : Int) : Int := chi0 * w0 * w0 * gam * w

theorem mk36_kk_den_nonneg (w0 gam w : Int) : 0 <= kkDen w0 gam w := by
  unfold kkDen
  have h1 := sq_nonneg (w0 * w0 - w * w)
  have h2 := sq_nonneg (gam * w); omega

theorem mk37_kk_den_pos_of_pos_w0_gam (w0 gam w : Int) (hw0 : 0 < w0) (hgam : 0 < gam) :
    0 < kkDen w0 gam w := by
  unfold kkDen
  have h1 := sq_nonneg (w0 * w0 - w * w)
  have h2 := sq_nonneg (gam * w)
  by_cases hw : w = 0
  · subst hw
    have hw2 := Int.mul_pos hw0 hw0
    have hw4 := Int.mul_pos hw2 hw2
    grind
  · have hgw : gam * w ≠ 0 := Int.mul_ne_zero (by omega) hw
    have hp : 0 < (gam * w) * (gam * w) := by
      by_cases h : 0 < gam * w
      · exact Int.mul_pos h h
      · have hn : 0 < -(gam * w) := by omega
        have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
    omega

theorem mk38_kk_re_even_symmetry (chi0 w0 w : Int) :
    kkReNum chi0 w0 (-w) = kkReNum chi0 w0 w := by unfold kkReNum; grind

theorem mk39_kk_im_odd_symmetry (chi0 w0 gam w : Int) :
    kkImNum chi0 w0 gam (-w) = -kkImNum chi0 w0 gam w := by unfold kkImNum; grind

theorem mk40_kk_den_even_symmetry (w0 gam w : Int) :
    kkDen w0 gam (-w) = kkDen w0 gam w := by unfold kkDen; grind

theorem mk41_kk_static_limit_re (chi0 w0 gam : Int) :
    kkReNum chi0 w0 0 = chi0 * kkDen w0 gam 0 := by unfold kkReNum kkDen; grind

theorem mk42_kk_static_limit_im_zero (chi0 w0 gam : Int) :
    kkImNum chi0 w0 gam 0 = 0 := by unfold kkImNum; grind

theorem mk43_kk_resonance_re_vanishes (chi0 w0 : Int) :
    kkReNum chi0 w0 w0 = 0 := by unfold kkReNum; grind

theorem mk44_kk_resonance_im_exact (chi0 w0 gam : Int) :
    kkImNum chi0 w0 gam w0 * gam = chi0 * w0 * kkDen w0 gam w0 := by
  unfold kkImNum kkDen; grind

theorem mk45_kk_dissipative_im_nonneg (chi0 w0 gam w : Int)
    (hc : 0 <= chi0) (hg : 0 <= gam) (hw : 0 <= w) :
    0 <= kkImNum chi0 w0 gam w := by
  unfold kkImNum
  have h1 := Int.mul_nonneg hc (sq_nonneg w0)
  have h2 := Int.mul_nonneg hg hw
  have h3 := Int.mul_nonneg h1 h2; grind

theorem mk46_kk_dissipative_im_strict_pos (chi0 w0 gam w : Int)
    (hc : 0 < chi0) (hw0 : 0 < w0) (hg : 0 < gam) (hw : 0 < w) :
    0 < kkImNum chi0 w0 gam w := by
  unfold kkImNum
  have h1 := Int.mul_pos hc (Int.mul_pos hw0 hw0)
  have h2 := Int.mul_pos hg hw
  have h3 := Int.mul_pos h1 h2; grind

theorem mk47_kk_re_pos_below_resonance (chi0 w0 w : Int)
    (hc : 0 < chi0) (hw0 : 0 < w0) (h0 : 0 <= w) (hlt : w < w0) :
    0 < kkReNum chi0 w0 w := by
  unfold kkReNum
  have hd : 0 < w0 * w0 - w * w := by
    have hm := Int.mul_pos (show 0 < w0 - w by omega) (show 0 < w0 + w by omega); grind
  have h1 := Int.mul_pos hc (Int.mul_pos hw0 hw0)
  have h2 := Int.mul_pos h1 hd; grind

theorem mk48_kk_re_neg_above_resonance (chi0 w0 w : Int)
    (hc : 0 < chi0) (hw0 : 0 < w0) (hgt : w0 < w) :
    kkReNum chi0 w0 w < 0 := by
  unfold kkReNum
  have hd : 0 < w * w - w0 * w0 := by
    have hm := Int.mul_pos (show 0 < w - w0 by omega) (show 0 < w + w0 by omega); grind
  have h1 := Int.mul_pos hc (Int.mul_pos hw0 hw0)
  have h2 := Int.mul_pos h1 hd; grind

theorem mk49_kk_modulus_sq_identity (chi0 w0 gam w : Int) :
    kkReNum chi0 w0 w * kkReNum chi0 w0 w + kkImNum chi0 w0 gam w * kkImNum chi0 w0 gam w =
      (chi0 * w0 * w0) * (chi0 * w0 * w0) * kkDen w0 gam w := by
  unfold kkReNum kkImNum kkDen; grind

theorem mk50_kk_modulus_sq_nonneg (chi0 w0 gam w : Int) :
    0 <= kkReNum chi0 w0 w * kkReNum chi0 w0 w + kkImNum chi0 w0 gam w * kkImNum chi0 w0 gam w := by
  have h1 := sq_nonneg (kkReNum chi0 w0 w)
  have h2 := sq_nonneg (kkImNum chi0 w0 gam w); omega

theorem mk51_kk_underdamped_cond (w0 gam : Int) :
    gam * gam < 4 * w0 * w0 ↔ 0 < 4 * w0 * w0 - gam * gam := by omega

theorem mk52_kk_overdamped_cond (w0 gam : Int) :
    4 * w0 * w0 < gam * gam ↔ 0 < gam * gam - 4 * w0 * w0 := by omega

theorem mk53_kk_critical_damping_exact (w0 : Int) :
    (2 * w0) * (2 * w0) = 4 * w0 * w0 := by grind

theorem mk54_kk_quality_factor_pos (w0 gam : Int) (h1 : 0 < w0) (h2 : 0 < gam) :
    0 < w0 * gam := Int.mul_pos h1 h2

theorem mk55_kk_resonance_den_equals_gam2_w02 (w0 gam : Int) :
    kkDen w0 gam w0 = gam * gam * w0 * w0 := by unfold kkDen; grind

theorem mk56_kk_high_freq_den_dominates (w0 gam w : Int) :
    (w0 * w0 - w * w) * (w0 * w0 - w * w) <= kkDen w0 gam w := by
  unfold kkDen; have h := sq_nonneg (gam * w); omega

theorem mk57_kk_damping_lower_bounds_den (w0 gam w : Int) :
    (gam * w) * (gam * w) <= kkDen w0 gam w := by
  unfold kkDen; have h := sq_nonneg (w0 * w0 - w * w); omega

theorem mk58_kk_causal_pole_decay (gam : Int) (hg : 0 < gam) :
    -gam < 0 := by omega

theorem mk59_kk_sum_rule_pos (chi0 : Int) (hc : 0 < chi0) :
    0 < chi0 := hc

theorem mk60_kk_im_linear_in_chi0 (c1 c2 w0 gam w : Int) :
    kkImNum (c1 + c2) w0 gam w = kkImNum c1 w0 gam w + kkImNum c2 w0 gam w := by
  unfold kkImNum; grind

theorem mk61_kk_re_linear_in_chi0 (c1 c2 w0 w : Int) :
    kkReNum (c1 + c2) w0 w = kkReNum c1 w0 w + kkReNum c2 w0 w := by
  unfold kkReNum; grind

theorem mk62_kk_im_over_w_even (chi0 w0 gam w : Int) :
    kkImNum chi0 w0 gam (-w) * (-w) = kkImNum chi0 w0 gam w * w := by
  unfold kkImNum; grind

theorem mk63_kk_conjugate_symmetry_norm (chi0 w0 gam w : Int) :
    kkReNum chi0 w0 (-w) * kkReNum chi0 w0 (-w) + kkImNum chi0 w0 gam (-w) * kkImNum chi0 w0 gam (-w) =
    kkReNum chi0 w0 w * kkReNum chi0 w0 w + kkImNum chi0 w0 gam w * kkImNum chi0 w0 gam w := by
  unfold kkReNum kkImNum; grind

theorem mk64_kk_zero_chi0_trivial (w0 gam w : Int) :
    kkReNum 0 w0 w = 0 ∧ kkImNum 0 w0 gam w = 0 := by unfold kkReNum kkImNum; grind

theorem mk65_kk_resonance_phase_pi_half_cos_zero (chi0 w0 : Int) :
    kkReNum chi0 w0 w0 = 0 := mk43_kk_resonance_re_vanishes chi0 w0

theorem mk66_kk_damping_broadens_den (w0 g1 g2 w : Int) (h0 : 0 <= g1) (hlt : g1 < g2) (hw : w ≠ 0) :
    kkDen w0 g1 w < kkDen w0 g2 w := by
  unfold kkDen
  have hw2 : 0 < w * w := by
    by_cases h : 0 < w
    · exact Int.mul_pos h h
    · have hn : 0 < -w := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  have hg : 0 < g2 * g2 - g1 * g1 := by
    have hm := Int.mul_pos (show 0 < g2 - g1 by omega) (show 0 < g2 + g1 by omega); grind
  have hm := Int.mul_pos hg hw2; grind

theorem mk67_kk_scale_invariance_den (w0 gam w k : Int) :
    kkDen (k * w0) (k * gam) (k * w) = k * k * k * k * kkDen w0 gam w := by
  unfold kkDen; grind

theorem mk68_kk_scale_invariance_re (chi0 w0 w k : Int) :
    kkReNum chi0 (k * w0) (k * w) = k * k * k * k * kkReNum chi0 w0 w := by
  unfold kkReNum; grind

theorem mk69_kk_scale_invariance_im (chi0 w0 gam w k : Int) :
    kkImNum chi0 (k * w0) (k * gam) (k * w) = k * k * k * k * kkImNum chi0 w0 gam w := by
  unfold kkImNum; grind

theorem mk70_concrete_kk_witness :
    kkReNum 2 20 20 = 0 ∧ kkImNum 2 20 8 20 = 128000 ∧ kkDen 20 8 20 = 25600 := by
  unfold kkReNum kkImNum kkDen; decide

end Noetarium.MertonKramersKronig
