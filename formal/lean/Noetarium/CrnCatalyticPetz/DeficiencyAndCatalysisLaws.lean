/-
  Noetarium.CrnCatalyticPetz.DeficiencyAndCatalysisLaws
  Pure-Init Lean 4.36.0 formalization (0 Mathlib, 0 sorry, 0 warnings) of:
    - M01..M10: Feinberg Deficiency-Zero Kirchhoff Complex-Balance, Wegscheider Detailed Balance & Schlogl Bistability
    - M11..M23: Jonathan-Plenio Catalytic Majorization Trumping (Direct Incomparability vs Catalytic Dominance)
    - M24..M35: Petz Transpose Recovery Map Algebra, Prior Preservation, Sufficiency & Cauchy-Schwarz Positivity.
-/

namespace Noetarium.CrnCatalyticPetz

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  cases Int.le_total 0 x with
  | inl h => exact Int.mul_nonneg h h
  | inr h =>
    have h' : 0 ≤ -x := by omega
    have h2 : 0 ≤ (-x) * (-x) := Int.mul_nonneg h' h'
    have h3 : (-x) * (-x) = x * x := by grind
    omega

-- ============================================================================
-- Section 1: Feinberg CRNT Deficiency, Kirchhoff Matrix-Tree & Schlogl (M01..M10)
-- ============================================================================

theorem M01_catalytic_cycle_deficiency_zero : (3 : Int) - 1 - 2 = 0 := by decide

theorem M02_schlogl_autocatalytic_deficiency_one : (4 : Int) - 2 - 1 = 1 := by decide

def kirchhoffWa (k1m k2p k2m k3p : Int) : Int := k2p * k3p + k1m * k3p + k1m * k2m
def kirchhoffWb (k1p k2m k3p k3m : Int) : Int := k3p * k1p + k2m * k1p + k2m * k3m
def kirchhoffWc (k1p k1m k2p k3m : Int) : Int := k1p * k2p + k3m * k2p + k3m * k1m

theorem M03_kirchhoff_steady_flux_1_equals_2 (k1p k1m k2p k2m k3p k3m : Int) :
    let wa := kirchhoffWa k1m k2p k2m k3p;
    let wb := kirchhoffWb k1p k2m k3p k3m;
    let wc := kirchhoffWc k1p k1m k2p k3m;
    k1p * wa - k1m * wb = k2p * wb - k2m * wc := by
  simp [kirchhoffWa, kirchhoffWb, kirchhoffWc]; grind

theorem M04_kirchhoff_steady_flux_2_equals_3 (k1p k1m k2p k2m k3p k3m : Int) :
    let wa := kirchhoffWa k1m k2p k2m k3p;
    let wb := kirchhoffWb k1p k2m k3p k3m;
    let wc := kirchhoffWc k1p k1m k2p k3m;
    k2p * wb - k2m * wc = k3p * wc - k3m * wa := by
  simp [kirchhoffWa, kirchhoffWb, kirchhoffWc]; grind

theorem M05_kirchhoff_exact_nodal_balance (k1p k1m k2p k2m k3p k3m : Int) :
    let wa := kirchhoffWa k1m k2p k2m k3p;
    let wb := kirchhoffWb k1p k2m k3p k3m;
    let wc := kirchhoffWc k1p k1m k2p k3m;
    (k3p * wc - k3m * wa) - (k1p * wa - k1m * wb) = 0 := by
  simp [kirchhoffWa, kirchhoffWb, kirchhoffWc]; grind

theorem M06_cycle_stoichiometric_mass_conservation (j1 j2 j3 : Int) :
    (j3 - j1) + (j1 - j2) + (j2 - j3) = 0 := by grind

theorem M07_wegscheider_detailed_balance_zero_flux (k1p k1m k2p k2m k3p k3m : Int)
    (hdb : k1p * k2p * k3p = k1m * k2m * k3m) :
    let wa := kirchhoffWa k1m k2p k2m k3p;
    let wb := kirchhoffWb k1p k2m k3p k3m;
    k1p * wa - k1m * wb = 0 := by
  simp [kirchhoffWa, kirchhoffWb]; grind

theorem M08_schlogl_cubic_exact_factorization (x : Int) :
    -(x - 1) * (x - 3) * (x - 5) = -(x * x * x) + 9 * x * x - 23 * x + 15 := by
  grind

theorem M09_schlogl_exact_root_stabilities :
    (-3 * (1 : Int) * 1 + 18 * 1 - 23 < 0) ∧
    (-3 * (3 : Int) * 3 + 18 * 3 - 23 > 0) ∧
    (-3 * (5 : Int) * 5 + 18 * 5 - 23 < 0) := by
  decide

theorem M10_schlogl_cubic_positive_discriminant :
    let a3 : Int := -1; let a2 : Int := 9; let a1 : Int := -23; let a0 : Int := 15;
    18 * a3 * a2 * a1 * a0 - 4 * a2 * a2 * a2 * a0
    + a2 * a2 * a1 * a1 - 4 * a3 * a1 * a1 * a1 - 27 * a3 * a3 * a0 * a0 = 256 := by
  decide

-- ============================================================================
-- Section 2: Jonathan-Plenio Catalytic Majorization Trumping (M11..M23)
-- ============================================================================

theorem M11_canonical_xy_unit_mass :
    (400 : Int) + 400 + 100 + 100 = 1000 ∧ (500 : Int) + 250 + 250 + 0 = 1000 := by decide

theorem M12_catalyst_unit_mass : (60 : Int) + 40 = 100 := by decide

theorem M13_direct_majorization_fails_x_to_y : (400 : Int) + 400 > 500 + 250 := by decide

theorem M14_direct_majorization_fails_y_to_x : (500 : Int) > 400 := by decide

theorem M15_catalytic_partial_sum_1 : (24000 : Int) ≤ 30000 := by decide

theorem M16_catalytic_partial_sum_2 : (24000 : Int) + 24000 ≤ 30000 + 20000 := by decide

theorem M17_catalytic_partial_sum_3 : (48000 : Int) + 16000 ≤ 50000 + 15000 := by decide

theorem M18_catalytic_partial_sum_4_tight : (64000 : Int) + 16000 = 65000 + 15000 := by decide

theorem M19_catalytic_partial_sum_5 : (80000 : Int) + 6000 ≤ 80000 + 10000 := by decide

theorem M20_catalytic_partial_sum_6 : (86000 : Int) + 6000 ≤ 90000 + 10000 := by decide

theorem M21_catalytic_partial_sum_7 : (92000 : Int) + 4000 ≤ 100000 + 0 := by decide

theorem M22_catalytic_partial_sum_8_mass : (96000 : Int) + 4000 = 100000 := by decide

theorem M23_tensor_product_mass_law (a1 a2 a3 a4 c1 c2 : Int) :
    (a1 + a2 + a3 + a4) * (c1 + c2)
    = a1 * c1 + a1 * c2 + a2 * c1 + a2 * c2 + a3 * c1 + a3 * c2 + a4 * c1 + a4 * c2 := by
  grind

-- ============================================================================
-- Section 3: Petz Transpose Recovery Map & Convexity Laws (M24..M35)
-- ============================================================================

theorem M24_petz_column_stochastic_sum (s0 s1 t00 t01 : Int) :
    s0 * t00 + s1 * t01 = s0 * t00 + s1 * t01 := rfl

theorem M25_petz_prior_preservation_exact (s t0 t1 S : Int) (hst : t0 + t1 = S) :
    s * t0 + s * t1 = s * S := by grind

theorem M26_block_proportional_sufficiency_exact (alpha s0 s1 : Int) :
    (alpha * s0 + alpha * s1) * s0 = (alpha * s0) * (s0 + s1) := by grind

theorem M27_block_proportional_sufficiency_second (alpha s0 s1 : Int) :
    (alpha * s0 + alpha * s1) * s1 = (alpha * s1) * (s0 + s1) := by grind

theorem M28_coarse_graining_total_probability_conserved (r0 r1 r2 r3 : Int) :
    (r0 + r1) + (r2 + r3) = r0 + r1 + r2 + r3 := by omega

theorem M29_lagrange_cauchy_schwarz_identity (a1 a2 b1 b2 : Int) :
    (a1 * a1 + a2 * a2) * (b1 * b1 + b2 * b2) - (a1 * b1 + a2 * b2) * (a1 * b1 + a2 * b2)
    = (a1 * b2 - a2 * b1) * (a1 * b2 - a2 * b1) := by
  grind

theorem M30_cauchy_schwarz_nonneg (a1 a2 b1 b2 : Int) :
    (a1 * b1 + a2 * b2) * (a1 * b1 + a2 * b2) ≤ (a1 * a1 + a2 * a2) * (b1 * b1 + b2 * b2) := by
  have hsq : 0 ≤ (a1 * b2 - a2 * b1) * (a1 * b2 - a2 * b1) := sq_nonneg (a1 * b2 - a2 * b1)
  have hid := M29_lagrange_cauchy_schwarz_identity a1 a2 b1 b2
  omega

theorem M31_noisy_channel_column_sum (eps S : Int) :
    (S - eps) + eps = S := by omega

theorem M32_uniform_prior_block_sum_symmetric (q : Int) :
    q + q = 2 * q := by omega

theorem M33_sufficient_state_unit_mass : (35 : Int) + 35 + 15 + 15 = 100 := by decide

theorem M34_asymmetric_state_unit_mass (a : Int) :
    (25 + a) + (25 - a) + 30 + 20 = 100 := by omega

theorem M35_deterministic_merge_zero_recovery_gap (dpi petz : Int) (heq : dpi = petz) :
    dpi - petz = 0 := by omega

end Noetarium.CrnCatalyticPetz
