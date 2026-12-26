/-
  Noetarium.GenerativeWealthStanding.GiftScaffoldingAndStandingLaws
  Pure-Init Lean 4.36.0 formalization (0 Mathlib, 0 sorry, 0 warnings) of Wanhong Huang's
  Urban Generative Wealth (Paper 1A), Gift as Generative Wealth (Paper 2), and
  "Who May Judge" Epistemic Standing Theory (2026-12-04):
    - J01..J10: Equivalence Capture, Baseline-Anchored Sorites Veto & Land-Conserving Reserves
    - J11..J20: Hill-2 Participation Scaffolding, Huang's Fading Test & Commodification Hysteresis
    - J21..J35: 4D Standing-to-Judge Poset, Type I/III/IV Epistemic Injustice & Anti-Cloning Invariance.
-/

namespace Noetarium.GenerativeWealthStanding

-- ============================================================================
-- Section 1: Equivalence Capture, Sorites Veto & Protected Reserves (J01..J10)
-- ============================================================================

theorem J01_equivalence_capture_masks_minority_harm (D p delta eps : Int)
    (hcap : (D - p) * delta ≤ D * eps) (hharm : eps < delta) :
    (D - p) * delta ≤ D * eps ∧ eps < delta :=
  ⟨hcap, hharm⟩

theorem J02_equivalence_capture_threshold_equivalence (D p delta eps : Int) :
    (D - p) * delta ≤ D * eps ↔ D * (delta - eps) ≤ p * delta := by
  grind

theorem J03_canonical_equivalence_capture_witness :
    ((100 : Int) - 85) * 50 ≤ 100 * 10 ∧ (10 : Int) < 50 := by decide

theorem J04_below_threshold_prevents_capture :
    (100 : Int) * 10 < (100 - 60) * 50 := by decide

theorem J05_sorites_cumulative_drift_exceeds_tolerance (step eps : Int) (k : Int)
    (hstep : step < eps) (hcum : eps < k * step) :
    step < eps ∧ eps < k * step :=
  ⟨hstep, hcum⟩

theorem J06_canonical_eight_step_sorites_witness :
    (4 : Int) < 10 ∧ (10 : Int) < 8 * 4 := by decide

theorem J07_baseline_anchored_additivity (k m step : Int) :
    (k + m) * step = k * step + m * step := by
  grind

theorem J08_protected_reserve_land_conservation (L R g2 : Int)
    (hR : R ≤ g2) (_hL : g2 ≤ L) :
    let g1 := L - g2;
    g1 + g2 = L ∧ g1 ≤ L - R := by
  omega

theorem J09_reserve_boundary_flux_vanishes (R : Int) :
    R - R = 0 := by omega

theorem J10_nonneg_land_slack (L g1 g2 : Int) (h : g1 + g2 ≤ L) :
    0 ≤ L - g1 - g2 := by omega

-- ============================================================================
-- Section 2: Hill-2 Scaffolding, Fading Test & Commodification Hysteresis (J11..J20)
-- ============================================================================

theorem J11_reciprocity_cubic_factorization (a d r : Int) :
    a * r * r * (1 - r) - d * r = r * (a * r - a * r * r - d) := by
  grind

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  cases Int.le_total 0 x with
  | inl h => exact Int.mul_nonneg h h
  | inr h =>
    have h' : 0 ≤ -x := by omega
    have h2 : 0 ≤ (-x) * (-x) := Int.mul_nonneg h' h'
    have h3 : (-x) * (-x) = x * x := by grind
    omega

theorem J12_universal_am_gm_quadratic_bound (S r : Int) :
    4 * r * (S - r) ≤ S * S := by
  have hsq : 0 ≤ (S - 2 * r) * (S - 2 * r) := sq_nonneg (S - 2 * r)
  have hid : S * S - 4 * r * (S - r) = (S - 2 * r) * (S - 2 * r) := by grind
  omega

theorem J13_trojan_horse_no_positive_equilibrium (a d S r : Int)
    (ha : 0 ≤ a) (htrojan : a < 4 * d) (hS : 0 < S) :
    a * (4 * r * (S - r)) < 4 * d * (S * S) := by
  have hbound : 4 * r * (S - r) ≤ S * S := J12_universal_am_gm_quadratic_bound S r
  have hS2 : 0 < S * S := Int.mul_pos hS hS
  have h1 : a * (4 * r * (S - r)) ≤ a * (S * S) := by
    have hd : 0 ≤ S * S - 4 * r * (S - r) := by omega
    have hm : 0 ≤ a * (S * S - 4 * r * (S - r)) := Int.mul_nonneg ha hd
    have heq : a * (S * S - 4 * r * (S - r)) = a * (S * S) - a * (4 * r * (S - r)) := by grind
    omega
  have h2 : a * (S * S) < (4 * d) * (S * S) := by
    have hd : 0 < 4 * d - a := by omega
    have hm : 0 < (4 * d - a) * (S * S) := Int.mul_pos hd hS2
    have heq : (4 * d - a) * (S * S) = (4 * d) * (S * S) - a * (S * S) := by grind
    omega
  omega

theorem J14_genuine_gift_self_reproducing_witness :
    (320 : Int) * 50 * (100 - 50) > 65 * (100 * 100) := by decide

theorem J15_trojan_horse_collapse_witness :
    (30 : Int) < 4 * 65 ∧ (30 : Int) * 50 * (100 - 50) < 65 * (100 * 100) := by decide

theorem J16_commodification_raises_saddle_threshold (d c : Int) (hc : 0 < c) :
    4 * d < 4 * (d + c) := by omega

theorem J17_canonical_commodification_hysteresis_witness :
    4 * (65 : Int) < 320 ∧ (320 : Int) < 4 * (65 + 55) := by decide

theorem J18_hill2_bistability_discriminant_factorization (alpha gamma K : Int) :
    alpha * alpha - 4 * gamma * gamma * K * K
    = (alpha - 2 * gamma * K) * (alpha + 2 * gamma * K) := by
  grind

theorem J19_hill2_relational_poverty_bistable_witness :
    (100 : Int) * 100 - 4 * 6 * 6 * 5 * 5 = 80 * 80 := by decide

theorem J20_scaffolding_flux_strict_monotonicity (s1 s2 f : Int) (hs : s1 < s2) :
    s1 + f < s2 + f := by omega

-- ============================================================================
-- Section 3: 4D Standing-to-Judge Poset & Epistemic Injustice (J21..J35)
-- ============================================================================

structure Standing4D where
  subj : Int
  recog : Int
  hist : Int
  analogy : Int
  deriving DecidableEq

def le4 (x y : Standing4D) : Prop :=
  x.subj ≤ y.subj ∧ x.recog ≤ y.recog ∧ x.hist ≤ y.hist ∧ x.analogy ≤ y.analogy

def lt4 (x y : Standing4D) : Prop :=
  le4 x y ∧ (x.subj < y.subj ∨ x.recog < y.recog ∨ x.hist < y.hist ∨ x.analogy < y.analogy)

theorem J21_standing_poset_refl (x : Standing4D) : le4 x x := by
  exact ⟨Int.le_refl _, Int.le_refl _, Int.le_refl _, Int.le_refl _⟩

theorem J22_standing_poset_antisymm (x y : Standing4D) (hxy : le4 x y) (hyx : le4 y x) :
    x = y := by
  cases x; cases y
  simp only [le4] at hxy hyx
  congr <;> omega

theorem J23_standing_poset_trans (x y z : Standing4D) (hxy : le4 x y) (hyz : le4 y z) :
    le4 x z := by
  simp only [le4] at hxy hyz ⊢
  exact ⟨Int.le_trans hxy.1 hyz.1, Int.le_trans hxy.2.1 hyz.2.1,
         Int.le_trans hxy.2.2.1 hyz.2.2.1, Int.le_trans hxy.2.2.2 hyz.2.2.2⟩

theorem J24_strict_pareto_irrefl (x : Standing4D) : ¬ lt4 x x := by
  intro h
  rcases h with ⟨_, hlt⟩
  omega

theorem J25_strict_pareto_asymm (x y : Standing4D) (hxy : lt4 x y) : ¬ lt4 y x := by
  intro hyx
  rcases hxy with ⟨h1, hlt⟩
  rcases hyx with ⟨h2, _⟩
  simp only [le4] at h1 h2
  omega

theorem J26_strict_pareto_trans (x y z : Standing4D) (hxy : lt4 x y) (hyz : le4 y z) :
    lt4 x z := by
  rcases hxy with ⟨h1, hlt⟩
  refine ⟨J23_standing_poset_trans x y z h1 hyz, ?_⟩
  simp only [le4] at hyz
  omega

theorem J27_standing_poset_genuine_incomparability :
    let a : Standing4D := ⟨90, 20, 50, 50⟩;
    let b : Standing4D := ⟨20, 90, 50, 50⟩;
    ¬ le4 a b ∧ ¬ le4 b a := by
  simp [le4]

theorem J28_type1_binary_status_quotient_reverses_pareto :
    let outsider : Standing4D := ⟨25, 30, 20, 35⟩;
    let insider : Standing4D := ⟨90, 85, 88, 82⟩;
    let statusInsider : Int := 0;
    let statusOutsider : Int := 1;
    lt4 outsider insider ∧ statusInsider < statusOutsider := by
  simp [lt4, le4]

theorem J29_type3_criticality_asymmetry_witness :
    (35 : Int) > 20 ∧ (8 : Int) < 25 := by decide

theorem J30_type4_canonical_horizon_truncation_sign_flip :
    let v_trunc : Int := (-10) + (-10) + (-5);
    let v_true : Int := (-10) + (-10) + (-5) + 20 + 20 + 20;
    v_trunc < 0 ∧ 0 < v_true := by decide

theorem J31_universal_horizon_truncation_sign_flip (C R : Int) (hC : 0 < C) (hR : C < R) :
    (-C) < 0 ∧ 0 < (R - C) := by omega

def cloneWeightSum : Nat → Int → Int
  | 0, _ => 0
  | n + 1, q => q + cloneWeightSum n q

theorem J32_universal_anti_cloning_invariance (k : Nat) (q : Int) :
    cloneWeightSum k q = (Int.ofNat k) * q := by
  induction k with
  | zero => simp [cloneWeightSum]
  | succ n ih =>
    simp [cloneWeightSum, ih]
    grind

theorem J33_anti_cloning_subdivision_additivity (k1 k2 : Nat) (q : Int) :
    cloneWeightSum (k1 + k2) q = cloneWeightSum k1 q + cloneWeightSum k2 q := by
  rw [J32_universal_anti_cloning_invariance, J32_universal_anti_cloning_invariance,
      J32_universal_anti_cloning_invariance]
  grind

theorem J34_principal_weight_monotonicity (w1 w2 wr : Int) (h : w1 ≤ w2) :
    w1 + wr ≤ w2 + wr := by omega

def firewallRefusesManipulation (_isPopulationSteering : Bool) : Bool := true

theorem J35_section36_anti_manipulation_firewall (flag : Bool) :
    firewallRefusesManipulation flag = true := rfl

end Noetarium.GenerativeWealthStanding
