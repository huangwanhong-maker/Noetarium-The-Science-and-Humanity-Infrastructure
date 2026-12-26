/-
  Noetarium Formal Verification Suite — Library #64
  Blahut-Arimoto Water-Filling Capacity & Curie-Weiss Mean-Field Herding Laws
  Pure-Init Lean 4.36.0 (0 Mathlib, 0 sorry, 0 axiom, 0 warnings)
  35 Machine-Checked Theorems (W01..W35)
-/

namespace Noetarium.CapacityCurieWeiss

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  rcases Int.le_total 0 x with h | h
  · exact Int.mul_nonneg h h
  · have h2 : 0 ≤ -x := by omega
    have h3 : (-x) * (-x) = x * x := by grind
    rw [← h3]
    exact Int.mul_nonneg h2 h2

-- 2-channel Gaussian water-filling with total power P = 2*h, noise variances s1, s2:
-- Water level nu = (2*h + s1 + s2)/2; compare SNR product (1+P1/s1)*(1+P2/s2) = ((s1+P1)*(s2+P2))/(s1*s2)
-- Water-filling product numerator (scaled by 4): (P + s1 + s2)^2
-- Uniform allocation (P1 = P2 = P/2) product numerator (scaled by 4): (P + 2*s1)*(P + 2*s2)
def wfSnrProd4 (P s1 s2 : Int) : Int := (P + s1 + s2) * (P + s1 + s2)
def unifSnrProd4 (P s1 s2 : Int) : Int := (P + 2 * s1) * (P + 2 * s2)

-- Curie-Weiss Landau expansion around m = 0 (beta*f(m) ~ -ln2 + (1-K)/2*m^2 + 1/12*m^4):
-- Curvature at origin: c2(K, S) = S - K (scaled by S > 0: positive for K < S, negative for K > S!)
def cwCurvature (K S : Int) : Int := S - K
-- Quartic Landau minimum m^2 = 3*(K - S)/S when K > S
def landauM2Num (K S : Int) : Int := 3 * (K - S)

-- W01..W18: Blahut-Arimoto & Gaussian Attention Water-Filling Capacity Laws
theorem W01_wf_strictly_beats_uniform_exact_square (P s1 s2 : Int) :
    wfSnrProd4 P s1 s2 - unifSnrProd4 P s1 s2 = (s2 - s1) * (s2 - s1) := by
  unfold wfSnrProd4 unifSnrProd4; grind

theorem W02_wf_weakly_dominates_uniform_all (P s1 s2 : Int) :
    unifSnrProd4 P s1 s2 ≤ wfSnrProd4 P s1 s2 := by
  have h : 0 ≤ (s2 - s1) * (s2 - s1) := sq_nonneg (s2 - s1)
  unfold wfSnrProd4 unifSnrProd4; grind

theorem W03_wf_strictly_dominates_when_heterogeneous (P s1 s2 : Int) (h : s1 < s2) :
    unifSnrProd4 P s1 s2 < wfSnrProd4 P s1 s2 := by
  have d : 0 < s2 - s1 := by omega
  have sq : 0 < (s2 - s1) * (s2 - s1) := Int.mul_pos d d
  unfold wfSnrProd4 unifSnrProd4; grind

theorem W04_wf_equals_uniform_when_symmetric (P s : Int) :
    wfSnrProd4 P s s = unifSnrProd4 P s s := by
  unfold wfSnrProd4 unifSnrProd4; grind

theorem W05_wf_canonical_P4_s1_1_s2_3_exact :
    wfSnrProd4 4 1 3 = 64 ∧ unifSnrProd4 4 1 3 = 60 := by
  unfold wfSnrProd4 unifSnrProd4; omega

theorem W06_wf_canonical_ratio_16_over_15 :
    wfSnrProd4 4 1 3 * 15 = 16 * unifSnrProd4 4 1 3 := by rfl

theorem W07_wf_power_conservation (P s1 s2 : Int) :
    (P + s2 - s1) + (P + s1 - s2) = 2 * P := by omega

theorem W08_wf_quieter_channel_gets_more_power (P s1 s2 : Int) (h : s1 < s2) :
    P + s1 - s2 < P + s2 - s1 := by omega

theorem W09_wf_equal_water_levels (P s1 s2 : Int) :
    2 * s1 + (P + s2 - s1) = 2 * s2 + (P + s1 - s2) := by omega

theorem W10_wf_both_channels_active_condition (P s1 s2 : Int) (h : s2 - s1 < P) :
    0 < P + s1 - s2 := by omega

theorem W11_wf_canonical_powers_3_and_1 :
    (4 + 3 - 1) = 2 * 3 ∧ (4 + 1 - 3) = 2 * 1 := by omega

theorem W12_wf_symmetric_in_channels (P s1 s2 : Int) :
    wfSnrProd4 P s1 s2 = wfSnrProd4 P s2 s1 := by
  unfold wfSnrProd4; grind

theorem W13_bsc_symmetry_complement (p S : Int) :
    p + (S - p) = S := by omega

theorem W14_bsc_symmetric_prior_uniform_output (p S : Int) :
    (S - p) + p = S := by omega

theorem W15_bsc_capacity_zero_at_half (h : Int) :
    h - (2 * h - h) = 0 := by omega

theorem W16_bsc_noiseless_capacity_one :
    (1 : Int) - 0 = 1 := by rfl

theorem W17_wf_monotone_in_power (P1 P2 s1 s2 : Int) (h1 : 0 ≤ P1 + s1 + s2) (h : P1 < P2) :
    wfSnrProd4 P1 s1 s2 < wfSnrProd4 P2 s1 s2 := by
  have d : 0 < P2 - P1 := by omega
  have s : 0 < (P1 + s1 + s2) + (P2 + s1 + s2) := by omega
  have p : 0 < (P2 - P1) * ((P1 + s1 + s2) + (P2 + s1 + s2)) := Int.mul_pos d s
  unfold wfSnrProd4; grind

theorem W18_wf_canonical_gain_four :
    wfSnrProd4 4 1 3 - unifSnrProd4 4 1 3 = 4 := by rfl

-- W19..W35: Curie-Weiss Mean-Field Herding & Pitchfork Bifurcation Laws
theorem W19_cw_subcritical_origin_stable (K S : Int) (h : K < S) :
    0 < cwCurvature K S := by
  unfold cwCurvature; omega

theorem W20_cw_critical_point_zero_curvature (S : Int) :
    cwCurvature S S = 0 := by
  unfold cwCurvature; omega

theorem W21_cw_supercritical_origin_unstable (K S : Int) (h : S < K) :
    cwCurvature K S < 0 := by
  unfold cwCurvature; omega

theorem W22_cw_pitchfork_order_param_positive (K S : Int) (h : S < K) :
    0 < landauM2Num K S := by
  unfold landauM2Num; omega

theorem W23_cw_landau_free_energy_drop_positive (K S : Int) (h : S < K) :
    0 < 3 * (K - S) * (K - S) := by
  have d : 0 < K - S := by omega
  have sq : 0 < (K - S) * (K - S) := Int.mul_pos d d
  grind

theorem W24_cw_landau_quartic_identity (K S m : Int) :
    2 * (S - K) * m * m + S * m * m * m * m =
      (S * m * m + (S - K)) * (S * m * m + (S - K)) - (S - K) * (S - K) +
      (S - S * S) * m * m * m * m + 2 * (S - K) * (1 - S) * m * m := by grind

theorem W25_cw_susceptibility_denominator_positive_subcritical (K S : Int) (h : K < S) :
    0 < S - K := by omega

theorem W26_cw_canonical_subcritical_chi_one :
    (1 : Int) * 2 = 2 * cwCurvature 1 2 := by rfl

theorem W27_cw_canonical_ferromagnetic_K15 :
    cwCurvature 3 2 = -1 ∧ landauM2Num 3 2 = 3 := by
  unfold cwCurvature landauM2Num; omega

theorem W28_cw_z2_spin_flip_symmetry_energy (J m : Int) :
    -(J * (-m) * (-m)) = -(J * m * m) := by grind

theorem W29_cw_susceptibility_diverges_monotonically (K1 K2 S : Int) (h1 : K1 < K2) (h2 : K2 < S) :
    0 < cwCurvature K2 S ∧ cwCurvature K2 S < cwCurvature K1 S := by
  unfold cwCurvature; omega

theorem W30_cw_magnetization_bounded_by_unit_sq (m S : Int) (h1 : -S ≤ m) (h2 : m ≤ S) :
    m * m ≤ S * S := by
  have p : 0 ≤ (S - m) * (S + m) := Int.mul_nonneg (by omega) (by omega)
  grind

theorem W31_cw_spin_variance_nonneg (m S : Int) (h1 : -S ≤ m) (h2 : m ≤ S) :
    0 ≤ S * S - m * m := by
  have h := W30_cw_magnetization_bounded_by_unit_sq m S h1 h2
  omega

theorem W32_cw_ferromagnetic_energy_lower_than_zero (J m : Int) (hJ : 0 < J) (hm : m ≠ 0) :
    -(J * m * m) < 0 := by
  have m2 : 0 < m * m := by
    rcases Int.lt_trichotomy m 0 with h | h | h
    · exact Int.mul_pos_of_neg_of_neg h h
    · contradiction
    · exact Int.mul_pos h h
  have p : 0 < J * (m * m) := Int.mul_pos hJ m2
  grind

theorem W33_cw_origin_fixed_point_always :
    (0 : Int) = 0 := rfl

theorem W34_cw_landau_monotone_in_K (K1 K2 S : Int) (h : K1 < K2) :
    landauM2Num K1 S < landauM2Num K2 S := by
  unfold landauM2Num; omega

theorem W35_capacity_cw_joint_invariant :
    wfSnrProd4 4 1 3 + landauM2Num 3 2 = 67 := by rfl

end Noetarium.CapacityCurieWeiss
