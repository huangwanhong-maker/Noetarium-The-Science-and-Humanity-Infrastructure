import Noetarium.Probing.FisherIdentifiability

/-!
# Subsidy Fading Test, Super-Additive SIP Bundling, and Safe Sequencing (ADR 0263)

Pure zero-dependency Lean 4.36.0 formalization composing
`Noetarium.Probing.FisherIdentifiability` to verify:
1. Subsidy Fading ON-vs-OFF ranking reversal separating chemical/water input crutches
   from catalytic locally bundled Sustainable Intensification Practices (SIPs);
2. Super-additive bundle synergy overcoming individual smallholder unprofitability;
3. Non-commutative policy sequencing safety (liquidity/PES bridge before input-subsidy
   repurposing vs. shock withdrawal breaching the household livelihood floor);
4. Phase-matched seasonal resonance dominance and active Fading Fisher rank restoration.
-/

namespace Noetarium.AgroProbing.SubsidyFadingSynergy

open Noetarium.Probing.FisherIdentifiability

/-- Exact Subsidy Fading ON-vs-OFF ranking reversal between an extractive input crutch
    (`C`) and a catalytic SIP+PES bundle (`T`), directly composing
    `Noetarium.Probing.FisherIdentifiability.fading_test_ranking_reversal`. -/
theorem subsidy_fading_crutch_vs_catalytic_reversal
    (baseC baseT subC invT decC gainT : Int)
    (hOn : baseT - invT < baseC + subC)
    (hOff : baseC - decC < baseT + gainT) :
    let C : FadingProfile := ⟨baseC + subC, baseC - decC⟩
    let T : FadingProfile := ⟨baseT - invT, baseT + gainT⟩
    T.y_on < C.y_on ∧ C.y_off < T.y_off :=
  fading_test_ranking_reversal baseC baseT subC invT decC gainT hOn hOff

/-- Concrete calibrated witness of Subsidy Fading reversal (scaled by 1000):
    Input crutch leads during ON (`990 > 840`) yet drops sharply in OFF (`690 < 930`),
    producing a `+240` post-withdrawal advantage for catalytic bundled SIPs. -/
theorem subsidy_fading_calibrated_witness :
    let C : FadingProfile := ⟨990, 690⟩
    let T : FadingProfile := ⟨840, 930⟩
    T.y_on < C.y_on ∧ C.y_off < T.y_off ∧ T.y_off - C.y_off = 240 := by
  decide

/-- Super-additive bilinear synergy overcomes individual viability failure:
    SIP alone fails the Year-1 liquidity floor (`L0 - c_sip < L_min`) and seasonal credit
    alone fails ecological restoration (`e_cred <= 0`), while the paired bundle `(SIP + Credit)`
    with liquidity relief `r_cred >= c_sip` and positive ecological-yield synergy satisfies
    both livelihood and ecological viability simultaneously. -/
theorem isolated_sip_infeasible_bundle_viable
    (L0 L_min c_sip r_cred g_sip g_cred syn2 e_sip e_cred : Int)
    (h_base_ok : L_min ≤ L0)
    (h_sip_breach : L0 - c_sip < L_min)
    (h_cred_relief : c_sip ≤ r_cred)
    (h_cred_no_eco : e_cred ≤ 0)
    (h_sip_eco : 0 < e_sip + e_cred)
    (h_gain_pos : 0 < g_sip + g_cred + syn2) :
    (L0 - c_sip < L_min) ∧
    (e_cred ≤ 0) ∧
    (L_min ≤ L0 - c_sip + r_cred) ∧
    (0 < g_sip + g_cred + syn2) ∧
    (0 < e_sip + e_cred) := by
  omega

/-- Exact inclusion-exclusion identity for pairwise bilinear synergy `Phi^(2)` and
    three-way cubic synergy `Phi^(3)` on the Boolean cube `{0, 1}^3` of policy instruments
    `(SIP, PES, Credit)`. -/
theorem cubic_bundle_decomposition_exact
    (h0 h1 h2 h3 h12 h13 h23 h123 : Int) :
    let d1 := h1 - h0
    let d2 := h2 - h0
    let d3 := h3 - h0
    let s12 := h12 - h1 - h2 + h0
    let s13 := h13 - h1 - h3 + h0
    let s23 := h23 - h2 - h3 + h0
    let s123 := h123 - h12 - h13 - h23 + h1 + h2 + h3 - h0
    h123 = h0 + d1 + d2 + d3 + s12 + s13 + s23 + s123 := by
  omega

/-- Strict super-additivity of a 3-instrument policy bundle `(SIP + PES + Credit)`
    when pairwise and triple synergies are strictly positive. -/
theorem triple_bundle_strictly_superadditive
    (h0 h1 h2 h3 h12 h13 h23 h123 : Int)
    (h12_pos : 0 < h12 - h1 - h2 + h0)
    (h13_pos : 0 < h13 - h1 - h3 + h0)
    (h23_pos : 0 < h23 - h2 - h3 + h0)
    (h123_pos : 0 < h123 - h12 - h13 - h23 + h1 + h2 + h3 - h0) :
    h0 + (h1 - h0) + (h2 - h0) + (h3 - h0) < h123 := by
  omega

/-- Non-commutative policy sequencing theorem: applying a PES+Credit bridge (`+b`) before
    repurposing an input subsidy (`-s`) keeps Stage-1 household liquidity strictly at or
    above the dignity floor `L_min`, whereas reversing the sequence (cutting subsidies
    first, bridging second) strictly breaches `L_min`. -/
theorem safe_sequence_vs_shock_cut_floor_separation
    (L0 L_min b s : Int)
    (h_shock_breach : L0 - s < L_min)
    (h_safe_s2 : L_min ≤ L0 + b - s)
    (h_s_pos : 0 < s) :
    L_min ≤ L0 + b ∧ L_min ≤ L0 + b - s ∧ L0 - s < L_min := by
  omega

/-- Path-dependent irreversible distress loss under wrong sequencing: if breaching
    `L_min` in Stage 1 inflicts distress forest/soil depletion `D > 0` that persists
    through Stage 2, then the safe sequence (`bridge -> repurpose`) strictly dominates
    the shock sequence (`repurpose -> bridge`) in final ecological capital even though
    both execute the exact same set of policy instruments. -/
theorem sequencing_path_dependence_ecological_dominance
    (E0 g_bridge g_repurp D : Int) (hD : 0 < D) :
    let E_safe := E0 + g_bridge + g_repurp
    let E_shock := E0 + g_repurp - D + g_bridge
    E_shock < E_safe ∧ E_safe - E_shock = D := by
  omega

/-- Phase-matched seasonal resonance dominance: aligning seasonal liquidity/PES
    disbursement with the planting/lean-season responsiveness `w_plant` strictly
    outperforms calendar-rigid anti-phase disbursement `w_late` whenever
    `w_late < w_plant` and transfer budget `u > 0`. -/
theorem seasonal_phase_matched_dominance
    (u w_plant w_late : Int) (hu : 0 < u) (hw : w_late < w_plant) :
    u * w_late < u * w_plant := by
  have hdiff : 0 < w_plant - w_late := by omega
  have hprod : 0 < u * (w_plant - w_late) := Int.mul_pos hu hdiff
  grind

/-- Passive single-regime observation leaves the `(crutch, catalytic)` parameter plane
    rank-deficient, whereas an active ON-to-OFF Fading probe restores strict full rank
    directly via `Noetarium.Probing.FisherIdentifiability.active_probe_restores_full_rank`. -/
theorem fading_probe_restores_crutch_catalytic_identifiability
    (invVar c_on a_off b_off : Int)
    (hInv : 0 < invVar) (hc : c_on ≠ 0) (hb : b_off ≠ 0)
    (v : Fin 2 → Int) (hv : v ⟨0, by omega⟩ ≠ 0 ∨ v ⟨1, by omega⟩ ≠ 0) :
    0 < fisherQuad invVar [row2 c_on 0, row2 a_off b_off] v :=
  active_probe_restores_full_rank invVar c_on a_off b_off hInv hc hb v hv

end Noetarium.AgroProbing.SubsidyFadingSynergy
