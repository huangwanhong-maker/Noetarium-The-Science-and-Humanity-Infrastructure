import Noetarium.Probing.ActiveCollapseLimit

/-!
# Ethically Bounded Agro-Ecological Field Probing, Aquifer Collapse Handoff,
  and Plural Standing Non-Scalarization (ADR 0263)

Pure zero-dependency Lean 4.36.0 formalization composing
`Noetarium.Probing.ActiveCollapseLimit` to verify:
1. Hard inadmissibility of randomized field trials that withhold survival food,
   water, or baseline livelihood support for control arms (`EP2` livelihood dignity floor);
2. Mandatory customary land-tenure recognition and plural-standing reporting gates;
3. Active-Probe Collapse precautionary handoff near aquifer/salinization folds;
4. Impossibility of scalar linear index collapse under six-factor Pareto incomparability;
5. Soil-credal Two-Tier Twin-Discrepancy safety floor preservation.
-/

namespace Noetarium.AgroProbing.EthicalAgroProbing

open Noetarium.Probing.ActiveCollapseLimit

/-- Full agro-ecological field-probe admissibility predicate combining Paper 1's
    Five-Axiom Ethical Perturbation Cone (`EP1`-`EP5`) with three domain safeguards:
    non-withholding of baseline survival support, customary land-tenure consent,
    and uncollapsed plural standing reporting. -/
structure AgroProbeGuard where
  t_apply : Int
  t_now : Int
  pred_min_livelihood : Int
  livelihood_floor : Int
  withholds_survival_control : Bool
  customary_tenure_consent : Bool
  plural_standing_reported : Bool
  audit_floor_bps : Int
  min_audit_bps : Int

def agroProbeAdmissible (g : AgroProbeGuard) : Prop :=
  g.t_now ≤ g.t_apply ∧
  g.livelihood_floor ≤ g.pred_min_livelihood ∧
  g.withholds_survival_control = false ∧
  g.customary_tenure_consent = true ∧
  g.plural_standing_reported = true ∧
  g.min_audit_bps ≤ g.audit_floor_bps

/-- Hard ethical prohibition theorem: any agro-ecological field design or RCT that
    withholds baseline food, irrigation water, or survival livelihood support to construct
    an untreated control arm is strictly inadmissible inside the agro-ecological ethical cone. -/
theorem withholding_control_arm_inadmissible
    (g : AgroProbeGuard) (hw : g.withholds_survival_control = true) :
    ¬agroProbeAdmissible g := by
  intro h
  have hfalse : g.withholds_survival_control = false := h.2.2.1
  rw [hw] at hfalse
  cases hfalse

/-- Customary land-tenure safeguard theorem (responding directly to FAO SOFA 2025's
    non-recognition of customary tenure): any intervention lacking customary-tenure
    informed consent is strictly inadmissible. -/
theorem missing_customary_tenure_consent_inadmissible
    (g : AgroProbeGuard) (ht : g.customary_tenure_consent = false) :
    ¬agroProbeAdmissible g := by
  intro h
  have htrue : g.customary_tenure_consent = true := h.2.2.2.1
  rw [ht] at htrue
  cases htrue

/-- Plural-standing anti-collapse gate: any evaluation protocol that collapses the
    six-factor agro-ecological profile into a single scalar score without reporting
    uncollapsed standing dimensions is strictly inadmissible. -/
theorem scalar_collapse_reporting_inadmissible
    (g : AgroProbeGuard) (hp : g.plural_standing_reported = false) :
    ¬agroProbeAdmissible g := by
  intro h
  have htrue : g.plural_standing_reported = true := h.2.2.2.2.1
  rw [hp] at htrue
  cases htrue

/-- Survival-floor breach exclusion (`EP2`): any probe whose worst-case predicted
    livelihood state falls below `livelihood_floor` is strictly excluded from live trials. -/
theorem livelihood_floor_breach_inadmissible
    (g : AgroProbeGuard) (hb : g.pred_min_livelihood < g.livelihood_floor) :
    ¬agroProbeAdmissible g := by
  intro h
  have hok : g.livelihood_floor ≤ g.pred_min_livelihood := h.2.1
  omega

/-- Direct composition with `Noetarium.Probing.ActiveCollapseLimit.active_probe_blind_before_fold`:
    for every positive aquifer noise level `sigma`, detection floor `snrMin`, safety fraction
    `eta`, and fold curvature `lamEff`, there exists a strictly positive rational groundwater
    stability gap `p / q` (`p > 0, q > 0`) at which every safe live manipulation falls strictly
    below detectability, mandating precautionary handoff to simulated twins and buffers. -/
theorem aquifer_collapse_forces_precautionary_handoff
    (eta lamEff sigma snrMin : Int)
    (he : 0 < eta) (hl : 0 < lamEff) (hs : 0 < sigma) (ht : 0 < snrMin) :
    ∃ p q : Int, 0 < p ∧ 0 < q ∧
      4 * (eta * eta) * p < 27 * lamEff * (sigma * sigma) * (snrMin * snrMin) * q :=
  active_probe_blind_before_fold eta lamEff sigma snrMin he hl hs ht

/-- Exact soil-credal Two-Tier Twin-Discrepancy livelihood floor preservation theorem,
    directly composing `Noetarium.Probing.ActiveCollapseLimit.twin_certified_floor_preservation`. -/
theorem agro_twin_preserves_livelihood_floor
    (y_twin y_true y_floor e_cal e_mz e_credal e_nl : Int)
    (h_err : iabs (y_twin - y_true) ≤ totalBound ⟨e_cal, e_mz + e_credal, e_nl⟩)
    (h_safe : y_floor + totalBound ⟨e_cal, e_mz + e_credal, e_nl⟩ ≤ y_twin) :
    y_floor ≤ y_true :=
  twin_certified_floor_preservation y_twin y_true y_floor ⟨e_cal, e_mz + e_credal, e_nl⟩
    h_err h_safe

/-- Soil-credal restraint trigger soundness, directly composing
    `Noetarium.Probing.ActiveCollapseLimit.twin_restraint_trigger_soundness`. -/
theorem agro_twin_restraint_trigger_sound
    (e_cal e_mz e_credal e_nl delta_tol : Int)
    (h_cal : 0 ≤ e_cal) (h_mz : 0 ≤ e_mz) (h_cred : 0 ≤ e_credal) (h_nl : 0 ≤ e_nl)
    (h_breach : delta_tol < e_cal ∨ delta_tol < e_mz + e_credal ∨ delta_tol < e_nl) :
    delta_tol < totalBound ⟨e_cal, e_mz + e_credal, e_nl⟩ :=
  twin_restraint_trigger_soundness ⟨e_cal, e_mz + e_credal, e_nl⟩ delta_tol
    h_cal (by dsimp; omega) h_nl h_breach

/-- Non-scalarization / Pareto-incomparability weight-reversal theorem:
    given two agro-ecological profiles `A` and `B` where `A` strictly dominates on
    Harvest (`H_A > H_B`) while `B` strictly dominates on Soil/Water/Forest (`S_B > S_A`),
    there exist strictly positive linear weight vectors `w1` and `w2` assigning opposite
    strict scalar rankings (`score(w1, A) > score(w1, B)` yet `score(w2, B) > score(w2, A)`).
    This formally grounds why scalar country indices are arbitrary when 92.57% of observed
    six-factor pairs are Pareto-incomparable. -/
theorem pareto_incomparable_profiles_admit_opposite_scalar_rankings
    (H_A H_B S_A S_B : Int)
    (hH : H_B < H_A) (hS : S_A < S_B) :
    ∃ (wH1 wS1 wH2 wS2 : Int),
      0 < wH1 ∧ 0 < wS1 ∧ 0 < wH2 ∧ 0 < wS2 ∧
      wH1 * H_B + wS1 * S_B < wH1 * H_A + wS1 * S_A ∧
      wH2 * H_A + wS2 * S_A < wH2 * H_B + wS2 * S_B := by
  refine ⟨(S_B - S_A) + 1, 1, 1, (H_A - H_B) + 1, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · omega
  · omega
  · omega
  · omega
  · have hmul : (S_B - S_A) + 1 ≤ ((S_B - S_A) + 1) * (H_A - H_B) := by
      have : 0 ≤ ((S_B - S_A) + 1) * ((H_A - H_B) - 1) :=
        Int.mul_nonneg (by omega) (by omega)
      grind
    grind
  · have hmul : (H_A - H_B) + 1 ≤ ((H_A - H_B) + 1) * (S_B - S_A) := by
      have : 0 ≤ ((H_A - H_B) + 1) * ((S_B - S_A) - 1) :=
        Int.mul_nonneg (by omega) (by omega)
      grind
    grind

/-- Unanimous Pareto-dominance preservation: conversely, when profile `B` weakly dominates
    `A` across all six factors and strictly improves at least one factor, EVERY strictly
    positive linear functional agrees that `B` strictly improves upon `A`. -/
theorem pareto_dominance_preserved_by_all_positive_weights
    (w1 w2 w3 w4 w5 w6 a1 a2 a3 a4 a5 a6 b1 b2 b3 b4 b5 b6 : Int)
    (hw1 : 0 < w1) (hw2 : 0 < w2) (hw3 : 0 < w3)
    (hw4 : 0 < w4) (hw5 : 0 < w5) (hw6 : 0 < w6)
    (h1 : a1 < b1) (h2 : a2 ≤ b2) (h3 : a3 ≤ b3)
    (h4 : a4 ≤ b4) (h5 : a5 ≤ b5) (h6 : a6 ≤ b6) :
    w1 * a1 + w2 * a2 + w3 * a3 + w4 * a4 + w5 * a5 + w6 * a6 <
    w1 * b1 + w2 * b2 + w3 * b3 + w4 * b4 + w5 * b5 + w6 * b6 := by
  have d1 : 0 < w1 * (b1 - a1) := Int.mul_pos hw1 (by omega)
  have d2 : 0 ≤ w2 * (b2 - a2) := Int.mul_nonneg (by omega) (by omega)
  have d3 : 0 ≤ w3 * (b3 - a3) := Int.mul_nonneg (by omega) (by omega)
  have d4 : 0 ≤ w4 * (b4 - a4) := Int.mul_nonneg (by omega) (by omega)
  have d5 : 0 ≤ w5 * (b5 - a5) := Int.mul_nonneg (by omega) (by omega)
  have d6 : 0 ≤ w6 * (b6 - a6) := Int.mul_nonneg (by omega) (by omega)
  grind

end Noetarium.AgroProbing.EthicalAgroProbing
