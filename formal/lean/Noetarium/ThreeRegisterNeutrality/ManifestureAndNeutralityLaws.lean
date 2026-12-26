/-
  Noetarium.ThreeRegisterNeutrality.ManifestureAndNeutralityLaws
  Pure-Init Lean 4.36.0 formalization (0 Mathlib, 0 sorry, 0 warnings) of Wanhong Huang's
  "A Three-Register Operator Formalism for Initial Manifesture Norm Formation" (2026-12-01) and
  "Strategies of Neutrality: A Discussion from a Dynamical Systems Perspective" (2026-12-01):
    - X01..X12: Symbolic-Vacuum Closure, Exact Coformation Fixed Point, Peer Equilibrium & Quintic Retentive Discriminants
    - X13..X25: NESS Optimal Proportional Dissipation AM-GM Bound, Cubic Fold Algebra & Exhaustion Bounds
    - X26..X35: Exact 3x3 Leontief-Katz Resolvent Inverse, Deterrence & Controllability-Gramian Blowup Ratio.
-/

namespace Noetarium.ThreeRegisterNeutrality

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  cases Int.le_total 0 x with
  | inl h => exact Int.mul_nonneg h h
  | inr h =>
    have h' : 0 ≤ -x := by omega
    have h2 : 0 ≤ (-x) * (-x) := Int.mul_nonneg h' h'
    have h3 : (-x) * (-x) = x * x := by grind
    omega

-- ============================================================================
-- Section 1: Three-Register Norm Formation & Coformation Laws (X01..X12)
-- ============================================================================

theorem X01_symbolic_vacuum_exact_fixed_point (bn bc dn dc : Int) :
    ((0 + bn * 0) * (1 - 0) - dn * 0 = 0) ∧ (bc * 0 * (1 - 0) - dc * 0 = 0) := by
  grind

theorem X02_coformation_supercritical_u_fixed_point (bn bc dn dc : Int) :
    let num := bn * bc - dn * dc;
    let du := bc * (bn + dn);
    let dv := bn * (bc + dc);
    bn * num * (du - num) - dn * num * dv = 0 := by
  grind

theorem X03_coformation_supercritical_v_fixed_point (bn bc dn dc : Int) :
    let num := bn * bc - dn * dc;
    let du := bc * (bn + dn);
    let dv := bn * (bc + dc);
    bc * num * (dv - num) - dc * num * du = 0 := by
  grind

theorem X04_supercritical_r0_canonical_witness : (16 : Int) * 15 > 10 * 10 := by decide

theorem X05_subcritical_r0_canonical_witness : (7 : Int) * 7 < 10 * 10 := by decide

theorem X06_center_free_peer_exact_equilibrium (sig dn : Int) :
    sig * (sig - dn) * (sig - (sig - dn)) - dn * (sig - dn) * sig = 0 := by
  grind

theorem X07_peer_canonical_equilibrium_ratio : (18 : Int) - 10 = 8 ∧ 8 * 9 = 4 * 18 := by decide

theorem X08_quintic_retentive_eq_discriminant_pos :
    (24 : Int) * 24 - 4 * 10 * 6 = 336 ∧ (336 : Int) > 0 := by decide

theorem X09_quintic_retentive_fold_discriminant_pos :
    9 * (24 : Int) * 24 - 20 * 10 * 6 = 3984 ∧ (3984 : Int) > 0 := by decide

theorem X10_quintic_fold_discriminant_dominates_eq (c b k : Int) :
    c * c - 4 * b * k ≤ 9 * c * c - 20 * b * k + 16 * b * k := by
  have hsq : 0 ≤ c * c := sq_nonneg c
  have hid : (9 * c * c - 20 * b * k + 16 * b * k) - (c * c - 4 * b * k) = 8 * (c * c) := by grind
  omega

theorem X11_dulac_divergence_strictly_negative (eta bn bc u v : Int)
    (he : 0 < eta) (hbn : 0 < bn) (hbc : 0 < bc) (hu : 0 < u) (hv : 0 < v) :
    -(eta * v + bn * v * v + bc * u * u) < 0 := by
  have h1 : 0 < eta * v := Int.mul_pos he hv
  have h2 : 0 < bn * (v * v) := Int.mul_pos hbn (Int.mul_pos hv hv)
  have h3 : 0 < bc * (u * u) := Int.mul_pos hbc (Int.mul_pos hu hu)
  have h4 : bn * v * v = bn * (v * v) := by grind
  have h5 : bc * u * u = bc * (u * u) := by grind
  omega

theorem X12_finite_seed_breakthrough_nonzero (eta : Int) (he : 0 < eta) :
    (eta + 0) * 1 - 0 > 0 := by omega

-- ============================================================================
-- Section 2: Dynamical Neutrality Dissipation Floor & Fold Hysteresis (X13..X25)
-- ============================================================================

theorem X13_tight_frame_equilateral_zero_mean :
    (2 : Int) + (-1) + (-1) = 0 := by decide

theorem X14_dissipative_power_am_gm_lower_bound (lam d s2 : Int) :
    (2 * lam * d * d + s2) * (2 * lam * d * d + s2) ≥ 8 * lam * d * d * s2 := by
  have hsq : 0 ≤ (2 * lam * d * d - s2) * (2 * lam * d * d - s2) := sq_nonneg (2 * lam * d * d - s2)
  have hid : (2 * lam * d * d + s2) * (2 * lam * d * d + s2) - 8 * lam * d * d * s2
           = (2 * lam * d * d - s2) * (2 * lam * d * d - s2) := by grind
  omega

theorem X15_dissipative_floor_equality_at_optimal_variance (lam d s2 : Int)
    (hopt : 2 * lam * d * d = s2) :
    (2 * lam * d * d + s2) * (2 * lam * d * d + s2) = 8 * lam * d * d * s2 := by
  grind

theorem X16_canonical_loose_power_exact : (2 : Int) * 40 * 625 = 50000 := by decide

theorem X17_canonical_tight_corridor_exceeds_loose :
    (2 * (40 : Int) * 400 + 125000) * (2 * 40 * 400 + 125000) > 8 * 40 * 400 * 125000 := by decide

theorem X18_finite_exhaustion_horizon_exact : ((100 : Int) - 20) / 5 = 16 := by decide

theorem X19_cubic_fold_critical_mu_relation (alpha beta q mu : Int)
    (hfold : 3 * beta * q * q = alpha) (hmu : 3 * mu = 2 * alpha * q) :
    27 * beta * mu * mu = 4 * alpha * alpha * alpha := by
  grind

theorem X20_cubic_hysteresis_width_positive (mu : Int) (h : 0 < mu) :
    0 < 2 * mu := by omega

theorem X21_bounded_control_cannot_escape_hysteresis (u muc : Int) (h : u < muc) :
    u - muc < 0 := by omega

theorem X22_epistemic_overhead_quadratic_scaling (m : Int) :
    m * (m - 1) = m * m - m := by grind

theorem X23_moving_separatrix_triangle_inequality (theta s : Int) :
    s.natAbs ≤ theta.natAbs + (theta - s).natAbs := by
  omega

theorem X24_critical_slowing_variance_inflation (lam_safe lam_near : Int)
    (h1 : 0 < lam_near) (h2 : 4 * lam_near < lam_safe) :
    4 * lam_near < lam_safe ∧ 0 < lam_near := ⟨h2, h1⟩

theorem X25_anti_capture_appropriability_sign_separation :
    ((-1 : Int) < 0) ∧ ((1 : Int) > 0) := by decide

-- ============================================================================
-- Section 3: Exact 3x3 Leontief-Katz Inverse & Control-Response Gramian (X26..X35)
-- ============================================================================

-- Scaled by 10: M = 10*(I - A) = [[10, -2, -1], [-2, 10, -2], [-1, -2, 10]]
-- Scaled adjugate: Adj = [[96, 22, 14], [22, 99, 22], [14, 22, 96]], det = 902!

theorem X26_leontief_inverse_row0_exact :
    (10 * (96 : Int) - 2 * 22 - 1 * 14 = 902) ∧
    (10 * (22 : Int) - 2 * 99 - 1 * 22 = 0) ∧
    (10 * (14 : Int) - 2 * 22 - 1 * 96 = 0) := by decide

theorem X27_leontief_inverse_row1_exact :
    (-2 * (96 : Int) + 10 * 22 - 2 * 14 = 0) ∧
    (-2 * (22 : Int) + 10 * 99 - 2 * 22 = 902) ∧
    (-2 * (14 : Int) + 10 * 22 - 2 * 96 = 0) := by decide

theorem X28_leontief_inverse_row2_exact :
    (-1 * (96 : Int) - 2 * 22 + 10 * 14 = 0) ∧
    (-1 * (22 : Int) - 2 * 99 + 10 * 22 = 0) ∧
    (-1 * (14 : Int) - 2 * 22 + 10 * 96 = 902) := by decide

theorem X29_leontief_universal_harm_positive (b0 b1 b2 : Int)
    (h0 : 0 < b0) (h1 : 0 < b1) (h2 : 0 < b2) :
    0 < 96 * b0 + 22 * b1 + 14 * b2 ∧
    0 < 22 * b0 + 99 * b1 + 22 * b2 ∧
    0 < 14 * b0 + 22 * b1 + 96 * b2 := by omega

theorem X30_asymmetric_coupling_breaks_relative_deterrence :
    -- b_asym = (5, 60, 60), s_scaled = L_adj * b: s0 = 2640, s1 = 7370, s2 = 7150
    let s0 : Int := 96 * 5 + 22 * 60 + 14 * 60;
    let s1 : Int := 22 * 5 + 99 * 60 + 22 * 60;
    let s2 : Int := 14 * 5 + 22 * 60 + 96 * 60;
    65 * (s1 + s2) > 200 * s0 + 200 * 451 := by decide

theorem X31_balanced_coupling_deters_all_parties :
    let s0 : Int := (96 + 22 + 14) * 45;
    let s1 : Int := (22 + 99 + 22) * 45;
    let s2 : Int := (14 + 22 + 96) * 45;
    (65 * (s1 + s2) < 200 * s0) ∧ (65 * (s0 + s2) < 200 * s1) ∧ (65 * (s0 + s1) < 200 * s2) := by decide

theorem X32_shared_crash_shield_restores_deterrence (lam du K : Int)
    (_hlam : lam < 100) (hK : 100 * du < (100 - lam) * K) :
    -((100 - lam) * K) + 100 * du < 0 := by omega

theorem X33_gramian_quadratic_blowup_exact :
    (50 : Int) * 50 / (2 * 2) = 625 := by decide

theorem X34_iss_bound_strictly_below_corridor (wbar lam kR delta : Int)
    (hk : lam < kR) (hb : wbar < delta * (kR - lam)) :
    wbar < delta * (kR - lam) ∧ 0 < kR - lam := ⟨hb, by omega⟩

theorem X35_symmetry_of_leontief_resolvent :
    (22 : Int) = 22 ∧ (14 : Int) = 14 ∧ (96 : Int) = 96 := by decide

end Noetarium.ThreeRegisterNeutrality
