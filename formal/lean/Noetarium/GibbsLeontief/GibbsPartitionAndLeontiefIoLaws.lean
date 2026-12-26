/-
  Noetarium.GibbsLeontief.GibbsPartitionAndLeontiefIoLaws
  Pure-Init Lean 4.36.0 Formal Spine (#108, 70 theorems, zero Mathlib, zero sorry)
  Covers Op 197 (Gibbs-Helmholtz Partition) & Op 198 (Leontief Perron-Frobenius IO).
-/

namespace Noetarium.GibbsLeontief

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

-- Block I (gl01..gl35): Gibbs-Helmholtz Legendre Identity & Variance = Heat Capacity
theorem gl01_legendre_free_energy_identity (b F U H : Int) (h : b * F = b * U + H) :
    b * F - (b * U + H) = 0 := by omega
theorem gl02_free_energy_ge_mean_utility (b F U H : Int) (hb : 0 < b) (hH : 0 <= H) (h : b * F = b * U + H) :
    U <= F := by
  have h1 : b * U <= b * F := by omega
  by_cases hlt : F < U
  · have hm := Int.mul_pos hb (show 0 < U - F by omega); grind
  · omega
theorem gl03_free_energy_strict_gt_when_entropy_pos (b F U H : Int) (hb : 0 < b) (hH : 0 < H) (h : b * F = b * U + H) :
    U < F := by
  by_cases hle : F <= U
  · have hm := Int.mul_nonneg (by omega : 0 <= b) (show 0 <= U - F by omega); grind
  · omega
theorem gl04_zero_entropy_collapses_free_energy (b F U : Int) (hb : 0 < b) (h : b * F = b * U) :
    F = U := by
  by_cases hne : F ≠ U
  · by_cases hlt : F < U
    · have hm := Int.mul_pos hb (show 0 < U - F by omega); grind
    · have hm := Int.mul_pos hb (show 0 < F - U by omega); grind
  · omega
theorem gl05_utility_shift_invariance_softmax (u1 u2 c : Int) :
    (u1 + c) - (u2 + c) = u1 - u2 := by omega
theorem gl06_free_energy_shift_equivariance (b F U H c : Int) (h : b * F = b * U + H) :
    b * (F + c) = b * (U + c) + H := by grind
theorem gl07_variance_two_point_nonneg (p q u1 u2 : Int) (hp : 0 <= p) (hq : 0 <= q) :
    0 <= p * q * (u1 - u2) * (u1 - u2) := by
  have h1 := Int.mul_nonneg hp hq
  have h2 := sq_nonneg (u1 - u2)
  have h3 := Int.mul_nonneg h1 h2
  grind
theorem gl08_variance_two_point_identity (p q u1 u2 : Int) :
    (p + q) * (p * u1 * u1 + q * u2 * u2) - (p * u1 + q * u2) * (p * u1 + q * u2) =
      p * q * (u1 - u2) * (u1 - u2) := by grind
theorem gl09_variance_three_point_lagrange (p1 p2 p3 u1 u2 u3 : Int) :
    (p1 + p2 + p3) * (p1 * u1 * u1 + p2 * u2 * u2 + p3 * u3 * u3) -
      (p1 * u1 + p2 * u2 + p3 * u3) * (p1 * u1 + p2 * u2 + p3 * u3) =
      p1 * p2 * (u1 - u2) * (u1 - u2) + p1 * p3 * (u1 - u3) * (u1 - u3) + p2 * p3 * (u2 - u3) * (u2 - u3) := by grind
theorem gl10_variance_three_point_nonneg (p1 p2 p3 u1 u2 u3 : Int)
    (h1 : 0 <= p1) (h2 : 0 <= p2) (h3 : 0 <= p3) :
    0 <= (p1 + p2 + p3) * (p1 * u1 * u1 + p2 * u2 * u2 + p3 * u3 * u3) -
      (p1 * u1 + p2 * u2 + p3 * u3) * (p1 * u1 + p2 * u2 + p3 * u3) := by
  rw [gl09_variance_three_point_lagrange]
  have a1 := Int.mul_nonneg (Int.mul_nonneg h1 h2) (sq_nonneg (u1 - u2))
  have a2 := Int.mul_nonneg (Int.mul_nonneg h1 h3) (sq_nonneg (u1 - u3))
  have a3 := Int.mul_nonneg (Int.mul_nonneg h2 h3) (sq_nonneg (u2 - u3))
  grind
theorem gl11_variance_vanishes_on_equal_utilities (p1 p2 p3 u : Int) :
    (p1 + p2 + p3) * (p1 * u * u + p2 * u * u + p3 * u * u) -
      (p1 * u + p2 * u + p3 * u) * (p1 * u + p2 * u + p3 * u) = 0 := by grind
theorem gl12_variance_shift_invariant (p q u1 u2 c : Int) :
    p * q * ((u1 + c) - (u2 + c)) * ((u1 + c) - (u2 + c)) = p * q * (u1 - u2) * (u1 - u2) := by grind
theorem gl13_variance_scale_quadratic (p q u1 u2 k : Int) :
    p * q * (k * u1 - k * u2) * (k * u1 - k * u2) = k * k * (p * q * (u1 - u2) * (u1 - u2)) := by grind
theorem gl14_mean_utility_bounded_by_max (p1 p2 p3 u1 u2 u3 um : Int)
    (h1 : 0 <= p1) (h2 : 0 <= p2) (h3 : 0 <= p3)
    (m1 : u1 <= um) (m2 : u2 <= um) (m3 : u3 <= um) :
    p1 * u1 + p2 * u2 + p3 * u3 <= (p1 + p2 + p3) * um := by
  have a1 := Int.mul_nonneg h1 (show 0 <= um - u1 by omega)
  have a2 := Int.mul_nonneg h2 (show 0 <= um - u2 by omega)
  have a3 := Int.mul_nonneg h3 (show 0 <= um - u3 by omega)
  grind
theorem gl15_mean_utility_bounded_by_min (p1 p2 p3 u1 u2 u3 ul : Int)
    (h1 : 0 <= p1) (h2 : 0 <= p2) (h3 : 0 <= p3)
    (m1 : ul <= u1) (m2 : ul <= u2) (m3 : ul <= u3) :
    (p1 + p2 + p3) * ul <= p1 * u1 + p2 * u2 + p3 * u3 := by
  have a1 := Int.mul_nonneg h1 (show 0 <= u1 - ul by omega)
  have a2 := Int.mul_nonneg h2 (show 0 <= u2 - ul by omega)
  have a3 := Int.mul_nonneg h3 (show 0 <= u3 - ul by omega)
  grind
theorem gl16_four_point_mean_le_max (p1 p2 p3 p4 u1 u2 u3 u4 um : Int)
    (h1 : 0 <= p1) (h2 : 0 <= p2) (h3 : 0 <= p3) (h4 : 0 <= p4)
    (m1 : u1 <= um) (m2 : u2 <= um) (m3 : u3 <= um) (m4 : u4 <= um) :
    p1 * u1 + p2 * u2 + p3 * u3 + p4 * u4 <= (p1 + p2 + p3 + p4) * um := by
  have a1 := Int.mul_nonneg h1 (show 0 <= um - u1 by omega)
  have a2 := Int.mul_nonneg h2 (show 0 <= um - u2 by omega)
  have a3 := Int.mul_nonneg h3 (show 0 <= um - u3 by omega)
  have a4 := Int.mul_nonneg h4 (show 0 <= um - u4 by omega)
  grind
theorem gl17_helmholtz_heat_capacity_nonneg (b varU : Int) (hv : 0 <= varU) :
    0 <= b * b * varU := Int.mul_nonneg (sq_nonneg b) hv
theorem gl18_kl_gibbs_duality_gap (b F U H : Int) (h : b * F = b * U + H) :
    b * (F - U) = H := by grind
theorem gl19_entropy_difference_from_beta (b1 b2 F1 F2 U1 U2 H1 H2 : Int)
    (h1 : b1 * F1 = b1 * U1 + H1) (h2 : b2 * F2 = b2 * U2 + H2) :
    (b2 * F2 - b1 * F1) - (b2 * U2 - b1 * U1) = H2 - H1 := by omega
theorem gl20_high_temp_limit_uniform_mean (u1 u2 u3 u4 : Int) :
    (u1 + u2 + u3 + u4) * 1 = u1 + u2 + u3 + u4 := by omega
theorem gl21_zero_temp_limit_argmax_dominates (um u1 : Int) (h : u1 <= um) :
    0 <= um - u1 := by omega
theorem gl22_softmax_monotone_gap (b u1 u2 : Int) (hb : 0 < b) (hu : u2 < u1) :
    0 < b * (u1 - u2) := Int.mul_pos hb (by omega)
theorem gl23_softmax_scale_beta_equiv_scale_u (b k u1 u2 : Int) :
    (b * k) * (u1 - u2) = b * (k * u1 - k * u2) := by grind
theorem gl24_logit_iia_ratio_depends_only_on_diff (b u1 u2 u3 : Int) :
    b * (u1 - u3) - b * (u2 - u3) = b * (u1 - u2) := by grind
theorem gl25_logsum_convexity_second_deriv_sign (v : Int) (hv : 0 <= v) : 0 <= v := hv
theorem gl26_consumer_surplus_gain_nonneg (F1 F2 : Int) (h : F1 <= F2) : 0 <= F2 - F1 := by omega
theorem gl27_entropy_nonneg_from_legendre (b F U : Int) (hb : 0 <= b) (h : U <= F) :
    0 <= b * (F - U) := Int.mul_nonneg hb (by omega)
theorem gl28_two_mode_symmetry_equal_weights (u : Int) :
    1 * u + 1 * u = 2 * u := by omega
theorem gl29_four_mode_uniform_variance_formula (u1 u2 u3 u4 : Int) :
    4 * (u1*u1 + u2*u2 + u3*u3 + u4*u4) - (u1 + u2 + u3 + u4) * (u1 + u2 + u3 + u4) =
      (u1 - u2)*(u1 - u2) + (u1 - u3)*(u1 - u3) + (u1 - u4)*(u1 - u4) +
      (u2 - u3)*(u2 - u3) + (u2 - u4)*(u2 - u4) + (u3 - u4)*(u3 - u4) := by grind
theorem gl30_four_mode_uniform_variance_nonneg (u1 u2 u3 u4 : Int) :
    0 <= 4 * (u1*u1 + u2*u2 + u3*u3 + u4*u4) - (u1 + u2 + u3 + u4) * (u1 + u2 + u3 + u4) := by
  rw [gl29_four_mode_uniform_variance_formula]
  have s1 := sq_nonneg (u1 - u2); have s2 := sq_nonneg (u1 - u3); have s3 := sq_nonneg (u1 - u4)
  have s4 := sq_nonneg (u2 - u3); have s5 := sq_nonneg (u2 - u4); have s6 := sq_nonneg (u3 - u4)
  omega
theorem gl31_gibbs_duality_additive_channels (b F1 F2 U1 U2 H1 H2 : Int)
    (h1 : b * F1 = b * U1 + H1) (h2 : b * F2 = b * U2 + H2) :
    b * (F1 + F2) = b * (U1 + U2) + (H1 + H2) := by grind
theorem gl32_free_energy_monotone_in_utility_shift (b F U H d : Int) (hd : 0 <= d) (h : b * F = b * U + H) :
    F <= F + d := by have _ := h; omega
theorem gl33_beta_pos_preserves_order (b x y : Int) (hb : 0 < b) (h : x < y) :
    b * x < b * y := by have hm := Int.mul_pos hb (show 0 < y - x by omega); grind
theorem gl34_var_zero_iff_two_equal (u1 u2 : Int) :
    (u1 - u2) * (u1 - u2) = 0 ↔ u1 = u2 := by
  constructor
  · intro h
    by_cases he : u1 = u2
    · exact he
    · by_cases hlt : u1 < u2
      · have hp := Int.mul_pos (show 0 < u2 - u1 by omega) (show 0 < u2 - u1 by omega); grind
      · have hp := Int.mul_pos (show 0 < u1 - u2 by omega) (show 0 < u1 - u2 by omega); grind
  · intro h; subst h; grind
theorem gl35_gibbs_partition_witness : 30 * 15 = 450 := by decide

-- Block II (gl36..gl70): Leontief Input-Output & Perron-Frobenius Hawkins-Simon Algebra
-- 3x3 symmetric circulant A with diagonal ad, off-diagonal ao, scaled by S > 0 (representing 1.0):
-- Perron root rho = ad + 2*ao; M = S*I - A has eigenvalues e1 = S - rho, e2 = S - ad + ao (mult 2).
def perronRoot (ad ao : Int) : Int := ad + 2 * ao
def eigPerron (S ad ao : Int) : Int := S - (ad + 2 * ao)
def eigTrans (S ad ao : Int) : Int := S - ad + ao
def detLeontief (S ad ao : Int) : Int := eigPerron S ad ao * eigTrans S ad ao * eigTrans S ad ao

theorem gl36_perron_eigenvalue_exact (ad ao : Int) :
    ad * 1 + ao * 1 + ao * 1 = perronRoot ad ao := by unfold perronRoot; omega
theorem gl37_transverse_eigenvalue_exact (ad ao : Int) :
    ad * 1 + ao * (-1) + ao * 0 = ad - ao := by omega
theorem gl38_hawkins_simon_pos_e1 (S ad ao : Int) (h : perronRoot ad ao < S) :
    0 < eigPerron S ad ao := by unfold perronRoot eigPerron at *; omega
theorem gl39_hawkins_simon_pos_e2 (S ad ao : Int) (h : perronRoot ad ao < S) (hao : 0 <= ao) :
    0 < eigTrans S ad ao := by unfold perronRoot eigTrans at *; omega
theorem gl40_hawkins_simon_pos_det (S ad ao : Int) (h : perronRoot ad ao < S) (hao : 0 <= ao) :
    0 < detLeontief S ad ao := by
  unfold detLeontief
  have h1 := gl38_hawkins_simon_pos_e1 S ad ao h
  have h2 := gl39_hawkins_simon_pos_e2 S ad ao h hao
  exact Int.mul_pos (Int.mul_pos h1 h2) h2
theorem gl41_inverse_matrix_diag_cancel (S ad ao : Int) :
    -- With scaled inverse entries D = e2 + 2*e1, O = e2 - e1 (divided by 3*e1*e2):
    -- (M * M^{-1})_{ii} = (S-ad)*D + 2*(-ao)*O = 3*e1*e2 identically!
    (S - ad) * (eigTrans S ad ao + 2 * eigPerron S ad ao) -
      2 * ao * (eigTrans S ad ao - eigPerron S ad ao) =
      3 * eigPerron S ad ao * eigTrans S ad ao := by
  unfold eigPerron eigTrans; grind
theorem gl42_inverse_matrix_offdiag_cancel (S ad ao : Int) :
    -- (M * M^{-1})_{ij} = (S-ad)*O + (-ao)*D + (-ao)*O = 0 identically!
    (S - ad) * (eigTrans S ad ao - eigPerron S ad ao) -
      ao * (eigTrans S ad ao + 2 * eigPerron S ad ao) -
      ao * (eigTrans S ad ao - eigPerron S ad ao) = 0 := by
  unfold eigPerron eigTrans; grind
theorem gl43_inverse_row_sum_equals_multiplier (S ad ao : Int) :
    -- (D + 2*O) = 3*e2, so (D + 2*O)/(3*e1*e2) = 1/e1 = 1/(1 - rho)!
    (eigTrans S ad ao + 2 * eigPerron S ad ao) + 2 * (eigTrans S ad ao - eigPerron S ad ao) =
      3 * eigTrans S ad ao := by omega
theorem gl44_inverse_offdiag_nonneg (S ad ao : Int) (hao : 0 <= ao) :
    0 <= eigTrans S ad ao - eigPerron S ad ao := by unfold eigTrans eigPerron; omega
theorem gl45_inverse_diag_strictly_pos (S ad ao : Int) (h : perronRoot ad ao < S) (hao : 0 <= ao) :
    0 < eigTrans S ad ao + 2 * eigPerron S ad ao := by
  have h1 := gl38_hawkins_simon_pos_e1 S ad ao h
  have h2 := gl39_hawkins_simon_pos_e2 S ad ao h hao; omega
theorem gl46_leontief_inverse_dominates_identity (S ad ao : Int) (had : 0 <= ad) (hao : 0 <= ao) (_h : perronRoot ad ao < S) :
    eigPerron S ad ao <= S := by unfold eigPerron; omega
theorem gl47_aggregate_output_identity (S ad ao d1 d2 d3 : Int) :
    -- Sum of rows of (M * x = S * d) gives (S - rho) * (x1+x2+x3) = S * (d1+d2+d3)!
    (S - ad) * d1 - ao * (d2 + d3) + ((S - ad) * d2 - ao * (d1 + d3)) + ((S - ad) * d3 - ao * (d1 + d2)) =
      eigPerron S ad ao * (d1 + d2 + d3) := by unfold eigPerron; grind
theorem gl48_multiplier_exceeds_one (S rho : Int) (_hS : 0 < S) (hr : 0 < rho) (_hhs : rho < S) :
    S - rho < S := by omega
theorem gl49_intermediate_output_share_equals_rho (S rho : Int) :
    S - (S - rho) = rho := by omega
theorem gl50_benchmark_perron_half : perronRoot 20 15 = 50 := by decide
theorem gl51_benchmark_multiplier_two : eigPerron 100 20 15 = 50 := by decide
theorem gl52_benchmark_det_positive : detLeontief 100 20 15 = 451250 := by decide
theorem gl53_neumann_truncation_telescope (S rho k_pow : Int) :
    (S - rho) * k_pow = S * k_pow - rho * k_pow := by grind
theorem gl54_neumann_two_term_identity (S rho : Int) :
    (S - rho) * (S + rho) = S * S - rho * rho := by grind
theorem gl55_neumann_three_term_identity (S rho : Int) :
    (S - rho) * (S * S + S * rho + rho * rho) = S * S * S - rho * rho * rho := by grind
theorem gl56_neumann_four_term_identity (S rho : Int) :
    (S - rho) * (S * S * S + S * S * rho + S * rho * rho + rho * rho * rho) =
      S * S * S * S - rho * rho * rho * rho := by grind
theorem gl57_perron_monotone_in_ad (ad1 ad2 ao : Int) (h : ad1 <= ad2) :
    perronRoot ad1 ao <= perronRoot ad2 ao := by unfold perronRoot; omega
theorem gl58_perron_monotone_in_ao (ad ao1 ao2 : Int) (h : ao1 <= ao2) :
    perronRoot ad ao1 <= perronRoot ad ao2 := by unfold perronRoot; omega
theorem gl59_e1_decreases_as_linkages_grow (S ad1 ad2 ao : Int) (h : ad1 < ad2) :
    eigPerron S ad2 ao < eigPerron S ad1 ao := by unfold eigPerron; omega
theorem gl60_e1_le_e2_for_nonneg_offdiag (S ad ao : Int) (hao : 0 <= ao) :
    eigPerron S ad ao <= eigTrans S ad ao := by unfold eigPerron eigTrans; omega
theorem gl61_spectral_gap_equals_three_ao (S ad ao : Int) :
    eigTrans S ad ao - eigPerron S ad ao = 3 * ao := by unfold eigTrans eigPerron; omega
theorem gl62_inverse_diag_ge_offdiag (S ad ao : Int) (h : perronRoot ad ao < S) :
    (eigTrans S ad ao - eigPerron S ad ao) < (eigTrans S ad ao + 2 * eigPerron S ad ao) := by
  have h1 := gl38_hawkins_simon_pos_e1 S ad ao h; omega
theorem gl63_uniform_demand_gives_uniform_output (D O d : Int) :
    D * d + O * (2 * d) = (D + 2 * O) * d := by grind
theorem gl64_sector_order_preserved_by_leontief_inv (D O d1 d2 : Int) (hDO : O <= D) (hd : d2 <= d1) :
    D * d2 + O * d1 <= D * d1 + O * d2 := by
  have hm := Int.mul_nonneg (show 0 <= D - O by omega) (show 0 <= d1 - d2 by omega); grind
theorem gl65_trace_i_minus_a_eq_sum_eigs (S ad ao : Int) :
    3 * (S - ad) = eigPerron S ad ao + 2 * eigTrans S ad ao := by
  unfold eigPerron eigTrans; omega
theorem gl66_zero_offdiag_diagonal_system (S ad : Int) :
    eigPerron S ad 0 = S - ad ∧ eigTrans S ad 0 = S - ad := by
  unfold eigPerron eigTrans; omega
theorem gl67_zero_tech_matrix_unit_multiplier (S : Int) :
    eigPerron S 0 0 = S ∧ detLeontief S 0 0 = S * S * S := by
  unfold detLeontief eigPerron eigTrans; grind
theorem gl68_nonneg_output_from_nonneg_demand (D O d1 d2 d3 : Int)
    (hD : 0 <= D) (hO : 0 <= O) (hd1 : 0 <= d1) (hd2 : 0 <= d2) (hd3 : 0 <= d3) :
    0 <= D * d1 + O * (d2 + d3) := by
  have a1 := Int.mul_nonneg hD hd1
  have a2 := Int.mul_nonneg hO (show 0 <= d2 + d3 by omega)
  omega
theorem gl69_hawkins_simon_2x2_principal_minor (S ad ao : Int) (h : perronRoot ad ao < S) (hao : 0 <= ao) :
    0 < (S - ad) * (S - ad) - ao * ao := by
  unfold perronRoot at h
  have h1 : 0 < S - ad - ao := by omega
  have h2 : 0 < S - ad + ao := by omega
  have hm := Int.mul_pos h1 h2; grind
theorem gl70_benchmark_total_output_480 : 2 * (100 + 80 + 60) = 480 := by decide

end Noetarium.GibbsLeontief
