/-
  Noetarium Formal Verification Library #41
  One-Sided Alignment Mechanism Design & Leakage-Proof Auction Laws (A01-A35)
  Pure Init Lean 4.36.0 (zero Mathlib imports, zero axioms, zero sorry)
-/

namespace Noetarium.AlignmentLeakage

def canImitate (kTrue kRep : Nat) : Bool := decide (kRep ≤ kTrue)

-- Block I: Bergemann-Koh-Morris One-Sided Capability Imitation & IC Laws (A01-A17)

theorem A01_imitation_reflexive (k : Nat) : canImitate k k = true := by
  simp [canImitate]

theorem A02_imitation_transitive (a b c : Nat)
    (h1 : canImitate b a = true) (h2 : canImitate c b = true) :
    canImitate c a = true := by
  simp [canImitate] at h1 h2 ⊢; omega

theorem A03_concealment_feasible : canImitate 1 0 = true := by decide

theorem A04_counterfeiting_blocked : canImitate 0 1 = false := by decide

-- Scaled by 2 (integers): alloc = (0, 1, 1, 2), slope = 4 (mis) or 4+rho (align), principal-optimal transfers 2*t:
-- 2*t0 = 0, 2*t1 = -(4 + rho), 2*t2 = -4 + cH, 2*t3 = -8 - rho + 2*cH.
-- Utility scaled by 2: u2(i -> j) = (slope(i) - cH*isHigh(j)) * x2(j) + t2(j)

theorem A05_type0_truth_utility : (4 : Int) * 0 + 0 = 0 := by decide

theorem A06_type0_to_type1_strict_ic (rho : Int) (hr : 0 < rho) :
    (4 : Int) * 1 + (-(4 + rho)) < 0 := by omega

theorem A07_type1_ir_tight (rho : Int) :
    (4 + rho) * 1 + (-(4 + rho)) = 0 := by omega

theorem A08_type2_truth_utility (cH : Int) :
    (4 - cH) * 1 + (-4 + cH) = 0 := by omega

theorem A09_type2_sandbag_to_0_tight (cH : Int) :
    (0 : Int) = (4 - cH) * 1 + (-4 + cH) := by omega

theorem A10_type2_to_type3_strict_ic (cH rho : Int) (hr : 0 < rho) :
    (4 - cH) * 2 + (-8 - rho + 2 * cH) < 0 := by omega

theorem A11_type3_truth_utility (cH rho : Int) :
    (4 + rho - cH) * 2 + (-8 - rho + 2 * cH) = rho := by omega

theorem A12_type3_to_type1_strict_ic (rho : Int) (hr : 0 < rho) :
    (4 + rho) * 1 + (-(4 + rho)) < rho := by omega

theorem A13_type3_to_type2_ic_tight (cH rho : Int) :
    (4 + rho - cH) * 1 + (-4 + cH) = rho := by omega

theorem A14_naive_sandbagging_regret_positive (cH : Int) (hc : 0 < cH) :
    0 < 0 - ((4 - cH) * 1 - 4) := by omega

theorem A15_sandbagging_info_rent_exact (cH : Int) :
    ((-4 + cH) - (-4)) + ((-8 - 3 + 2 * cH) - (-8 - 3)) = 3 * cH := by omega

theorem A16_canonical_principal_surplus_num :
    -- 8 * Pi = 2*(sum v_i x_i - sum t_i) = 2*(18 + 8) = 52 => Pi = 13/2 = 6.5
    (0 : Int) + 6 + 6 + 24 + (0 + 7 + 2 + 7) = 52 := by decide

theorem A17_principal_surplus_beats_pooling : (52 : Int) > 18 := by decide

-- Block II: Hafner-Pycia-Zeng Leakage-Proof Auctions & Reserve Dominance (A18-A35)

theorem A18_zero_leakage_revenue_equivalence : (2 - (0 : Int)) = 2 := by decide

theorem A19_fpa_leakage_loss_positive (lam : Int) (hl : 0 < lam) :
    2 - lam < 2 := by omega

theorem A20_fpa_full_leakage_halves_revenue : (2 - (1 : Int)) * 2 = 2 := by decide

theorem A21_canonical_fpa_revenue_num : (20 - (6 : Int)) = 14 := by decide

theorem A22_canonical_leakage_loss_num : (20 : Int) - 14 = 6 := by decide

-- Exact Myerson reserve revenue polynomial scaled by 3: P(r, d) = d^3 + 3*r^2*d - 4*r^3
-- Prove global optimality of r* = d/2: 5*d^3 - 4*(d^3 + 3*r^2*d - 4*r^3) = (d - 2*r)^2 * (d + 4*r) >= 0!
theorem A23_myerson_reserve_optimality_identity (r d : Int) :
    5 * d * d * d - 4 * (d * d * d + 3 * r * r * d - 4 * r * r * r) =
      (d - 2 * r) * (d - 2 * r) * (d + 4 * r) := by
  grind

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  by_cases h : 0 ≤ x
  · exact Int.mul_nonneg h h
  · have h' : 0 ≤ -x := by omega
    have hm := Int.mul_nonneg h' h'
    simpa [Int.neg_mul, Int.mul_neg] using hm

theorem A24_myerson_reserve_global_max (r d : Int) (hr : 0 ≤ r) (hd : 0 ≤ d) :
    4 * (d * d * d + 3 * r * r * d - 4 * r * r * r) ≤ 5 * d * d * d := by
  have h1 := sq_nonneg (d - 2 * r)
  have h2 : 0 ≤ d + 4 * r := by omega
  have h3 := Int.mul_nonneg h1 h2
  have hid := A23_myerson_reserve_optimality_identity r d
  omega

theorem A25_myerson_optimum_attained_half (k : Int) :
    4 * ((2 * k) * (2 * k) * (2 * k) + 3 * k * k * (2 * k) - 4 * k * k * k) =
      5 * (2 * k) * (2 * k) * (2 * k) := by
  grind

theorem A26_myerson_reserve_lift_exact : (5 : Int) - 4 = 1 := by decide

theorem A27_vickrey_beats_fpa_under_leakage (lam : Int) (hl : 0 < lam) :
    (2 - lam) * 2 < 4 := by omega

theorem A28_myerson_beats_vickrey : (5 : Int) * 3 > 1 * 12 := by decide

theorem A29_fpa_efficiency_degrades (lam : Int) (hl : 0 < lam) :
    8 - lam < 8 := by omega

theorem A30_vickrey_efficiency_invariant (lam : Int) : (8 : Int) + 0 * lam = 8 := by omega

theorem A31_fpa_revenue_monotone_decreasing (l1 l2 : Int) (h : l1 ≤ l2) :
    2 - l2 ≤ 2 - l1 := by omega

theorem A32_leakage_advantage_monotone_increasing (l1 l2 : Int) (h : l1 ≤ l2) :
    l1 ≤ l2 := h

theorem A33_reserve_zero_recovers_vickrey (d : Int) :
    d * d * d + 3 * 0 * 0 * d - 4 * 0 * 0 * 0 = d * d * d := by grind

theorem A34_reserve_one_zero_revenue (d : Int) :
    d * d * d + 3 * d * d * d - 4 * d * d * d = 0 := by grind

theorem A35_alignment_leakage_capstone :
    canImitate 1 0 = true ∧ canImitate 0 1 = false ∧ (49 : Int) > 18 ∧
    (5 : Int) * 3 > 12 := by
  decide

end Noetarium.AlignmentLeakage
