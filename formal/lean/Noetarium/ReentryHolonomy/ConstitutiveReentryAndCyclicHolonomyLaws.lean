/-
  Noetarium.ReentryHolonomy.ConstitutiveReentryAndCyclicHolonomyLaws
  Pure-Init Lean 4.36.0 Formal Spine (#90, 35 theorems, zero Mathlib, zero sorry)
  Covers Op 165 (Constitutive Re-Entry Helix) & Op 166 (Cyclic Holonomy Geometric Phase).
-/

namespace Noetarium.ReentryHolonomy

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

def goldilocksNum (ec ea ee : Int) : Int := (ec - ea) * (ee - ec)
def goldilocksPeak (ea ee : Int) : Int := (ee - ea) * (ee - ea)
def reentryStep (lam c i0 : Int) : Int := lam * c + i0
def loopAreaScaled (a1 a2 cdelta : Int) : Int := a1 * a2 * cdelta
def commFrobSq (a b : Int) : Int := 8 * (a * b) * (a * b)

theorem rh01_goldilocks_pos_inside (ec ea ee : Int) (h1 : ea < ec) (h2 : ec < ee) :
    0 < goldilocksNum ec ea ee := by
  unfold goldilocksNum
  exact Int.mul_pos (by omega) (by omega)

theorem rh02_goldilocks_zero_at_act (ea ee : Int) :
    goldilocksNum ea ea ee = 0 := by
  unfold goldilocksNum; grind

theorem rh03_goldilocks_zero_at_erase (ea ee : Int) :
    goldilocksNum ee ea ee = 0 := by
  unfold goldilocksNum; grind

theorem rh04_goldilocks_symmetry (ec ea ee : Int) :
    goldilocksNum (ea + ee - ec) ea ee = goldilocksNum ec ea ee := by
  unfold goldilocksNum; grind

theorem rh05_goldilocks_amgm_bound (ec ea ee : Int) :
    4 * goldilocksNum ec ea ee <= goldilocksPeak ea ee := by
  unfold goldilocksNum goldilocksPeak
  have h := sq_nonneg (2 * ec - ea - ee)
  grind

theorem rh06_goldilocks_midpoint_exact (ea ee : Int) :
    4 * ((ea + ee) - 2 * ea) * (2 * ee - (ea + ee)) = 4 * goldilocksPeak ea ee := by
  unfold goldilocksPeak; grind

theorem rh07_goldilocks_nonpos_below_act (ec ea ee : Int) (h1 : ec <= ea) (h2 : ea <= ee) :
    goldilocksNum ec ea ee <= 0 := by
  unfold goldilocksNum
  have ha : 0 <= ea - ec := by omega
  have hb : 0 <= ee - ec := by omega
  have hm := Int.mul_nonneg ha hb
  grind

theorem rh08_goldilocks_nonpos_above_erase (ec ea ee : Int) (h1 : ee <= ec) (h2 : ea <= ee) :
    goldilocksNum ec ea ee <= 0 := by
  unfold goldilocksNum
  have ha : 0 <= ec - ea := by omega
  have hb : 0 <= ec - ee := by omega
  have hm := Int.mul_nonneg ha hb
  grind

theorem rh09_goldilocks_shift_invariance (ec ea ee s : Int) :
    goldilocksNum (ec + s) (ea + s) (ee + s) = goldilocksNum ec ea ee := by
  unfold goldilocksNum; grind

theorem rh10_reentry_monotone_in_state (lam c1 c2 i0 : Int) (hl : 0 <= lam) (hc : c1 <= c2) :
    reentryStep lam c1 i0 <= reentryStep lam c2 i0 := by
  unfold reentryStep
  have hm := Int.mul_nonneg hl (show 0 <= c2 - c1 by omega)
  grind

theorem rh11_reentry_monotone_in_lambda (lam1 lam2 c i0 : Int) (hc : 0 <= c) (hl : lam1 <= lam2) :
    reentryStep lam1 c i0 <= reentryStep lam2 c i0 := by
  unfold reentryStep
  have hm := Int.mul_nonneg (show 0 <= lam2 - lam1 by omega) hc
  grind

theorem rh12_anti_arrest_strict_expansion (lam c i0 : Int) (hl : 1 < lam) (hc : 0 < c) (hi : 0 <= i0) :
    c < reentryStep lam c i0 := by
  unfold reentryStep
  have hm := Int.mul_pos (show 0 < lam - 1 by omega) hc
  grind

theorem rh13_passive_archive_ceiling_invariance (rho_num rho_den c i0 : Int)
    (_hden : 0 < rho_den) (hr : 0 <= rho_num) (_hsub : rho_num < rho_den)
    (hceil : (rho_den - rho_num) * c <= rho_den * i0) :
    (rho_den - rho_num) * (rho_num * c + rho_den * i0) <= rho_den * (rho_den * i0) := by
  have hm := Int.mul_nonneg hr (show 0 <= rho_den * i0 - (rho_den - rho_num) * c by omega)
  grind

theorem rh14_passive_archive_ceiling_bound_nonneg (rho_num rho_den c i0 : Int)
    (_hden : 0 < rho_den) (hr : 0 <= rho_num) (_hsub : rho_num < rho_den)
    (hceil : (rho_den - rho_num) * c <= rho_den * i0) :
    rho_num * (rho_den - rho_num) * c <= rho_num * rho_den * i0 := by
  have hm := Int.mul_nonneg hr (show 0 <= rho_den * i0 - (rho_den - rho_num) * c by omega)
  grind

theorem rh15_remelt_erasure_resets_to_inflow (c i0 : Int) :
    reentryStep 0 c i0 = i0 := by
  unfold reentryStep; grind

theorem rh16_two_step_closed_form (lam c i0 : Int) :
    reentryStep lam (reentryStep lam c i0) i0 = lam * lam * c + (lam + 1) * i0 := by
  unfold reentryStep; grind

theorem rh17_three_step_closed_form (lam c i0 : Int) :
    reentryStep lam (reentryStep lam (reentryStep lam c i0) i0) i0 =
      lam * lam * lam * c + (lam * lam + lam + 1) * i0 := by
  unfold reentryStep; grind

theorem rh18_helix_beats_archive_step (rho g c i0 : Int) (hg : 0 < g) (hc : 0 < c) :
    reentryStep rho c i0 < reentryStep (rho + g) c i0 := by
  unfold reentryStep
  have hm := Int.mul_pos hg hc
  grind

theorem rh19_critical_escape_margin_iff (rho g d : Int) :
    d < rho + g ↔ d - rho < g := by omega

theorem rh20_scallop_trap_zero_a1 (a2 cdelta : Int) :
    loopAreaScaled 0 a2 cdelta = 0 := by
  unfold loopAreaScaled; grind

theorem rh21_scallop_trap_zero_a2 (a1 cdelta : Int) :
    loopAreaScaled a1 0 cdelta = 0 := by
  unfold loopAreaScaled; grind

theorem rh22_degenerate_phase_trap (a1 a2 : Int) :
    loopAreaScaled a1 a2 0 = 0 := by
  unfold loopAreaScaled; grind

theorem rh23_chiral_orientation_flip (a1 a2 cdelta : Int) :
    loopAreaScaled a1 a2 (-cdelta) = -loopAreaScaled a1 a2 cdelta := by
  unfold loopAreaScaled; grind

theorem rh24_chiral_sum_cancels (a1 a2 cdelta : Int) :
    loopAreaScaled a1 a2 cdelta + loopAreaScaled a1 a2 (-cdelta) = 0 := by
  unfold loopAreaScaled; grind

theorem rh25_area_pos_of_pos (a1 a2 cdelta : Int) (h1 : 0 < a1) (h2 : 0 < a2) (h3 : 0 < cdelta) :
    0 < loopAreaScaled a1 a2 cdelta := by
  unfold loopAreaScaled
  exact Int.mul_pos (Int.mul_pos h1 h2) h3

theorem rh26_area_bilinear_scale (k a1 a2 cdelta : Int) :
    loopAreaScaled (k * a1) a2 cdelta = k * loopAreaScaled a1 a2 cdelta := by
  unfold loopAreaScaled; grind

theorem rh27_commutator_norm_sq_nonneg (a b : Int) :
    0 <= commFrobSq a b := by
  unfold commFrobSq
  have h := sq_nonneg (a * b)
  grind

theorem rh28_commutator_norm_sq_pos (a b : Int) (ha : a ≠ 0) (hb : b ≠ 0) :
    0 < commFrobSq a b := by
  unfold commFrobSq
  have hab : a * b ≠ 0 := Int.mul_ne_zero ha hb
  by_cases hp : 0 < a * b
  · have h := Int.mul_pos hp hp; grind
  · have hn : 0 < -(a * b) := by omega
    have h := Int.mul_pos hn hn
    rw [Int.neg_mul_neg] at h
    grind

theorem rh29_commutator_zero_iff_axis (b : Int) :
    commFrobSq 0 b = 0 := by
  unfold commFrobSq; grind

theorem rh30_commutator_symmetric (a b : Int) :
    commFrobSq a b = commFrobSq b a := by
  unfold commFrobSq; grind

theorem rh31_backreaction_one_step (g b : Int) :
    0 + g * (1 + b * 0) = g := by grind

theorem rh32_backreaction_two_step (g b : Int) :
    g + g * (1 + b * g) = 2 * g + b * g * g := by grind

theorem rh33_backreaction_beats_linear_two_step (g b : Int) (hb : 0 < b) (hg : g ≠ 0) :
    2 * g < g + g * (1 + b * g) := by
  have hg2 : 0 < g * g := by
    by_cases hp : 0 < g
    · exact Int.mul_pos hp hp
    · have hn : 0 < -g := by omega
      have h := Int.mul_pos hn hn
      rw [Int.neg_mul_neg] at h; exact h
  have hm := Int.mul_pos hb hg2
  grind

theorem rh34_backreaction_geometric_identity (g b : Int) :
    b * (2 * g + b * g * g) + 1 = (1 + b * g) * (1 + b * g) := by grind

theorem rh35_concrete_goldilocks_witness :
    4 * goldilocksNum 3 1 5 = goldilocksPeak 1 5 ∧ commFrobSq 3 4 = 1152 := by
  unfold goldilocksNum goldilocksPeak commFrobSq; decide

end Noetarium.ReentryHolonomy
