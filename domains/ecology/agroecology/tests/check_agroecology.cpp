#include <calx/verification/check.hpp>
#include <ecology/agroecology/probing.hpp>

#include <cmath>
#include <iostream>

int main() {
  using namespace ecology::agroecology;
  calx::verification::Suite s;

  // 1. All 4 Grade A regionally calibrated archetypes & Schur decimation + RothC SOC
  const AgroBiomeArchetype biomes[4] = {
      AgroBiomeArchetype::SubSaharanLowInput,
      AgroBiomeArchetype::MENAAridAquifer,
      AgroBiomeArchetype::SouthAsiaIntensiveInput,
      AgroBiomeArchetype::TropicalForestFrontier,
  };
  for (auto b : biomes) {
    auto bp = default_biome_params(b);
    auto schur = analyze_agro_schur_confounding(bp);
    s.require("rothc_soc_positive_" + bp.label, schur.rothc_total_soc_tC_ha > 5.0);
    s.require("rothc_transit_exceeds_eval_window_" + bp.label, schur.rothc_mean_transit_yr > 4.5);
    s.require("bare_short_run_positive_" + bp.label, schur.bare_H_from_P > 0.4);
    s.require("mediated_eco_drag_negative_" + bp.label, schur.ecological_mediated_drag < -0.10);
    s.require("peak_eco_lag_positive_" + bp.label, schur.peak_eco_lag_omega > 0.005);
    s.require("credal_soc_spread_positive_" + bp.label, schur.credal_soc_spread_tC_ha > 0.5);
    // Exact Mori-Zwanzig sum rule: integral K_MZ(0,1) dtau == -Delta M(0,1) == ecological_mediated_drag
    s.check("mz_sum_rule_" + bp.label,
            std::fabs(schur.mz_integral_H_P - schur.ecological_mediated_drag), 1e-3);
  }

  // 2. Subsidy Fading Test ON-vs-OFF ranking reversal across all 4 biomes
  for (auto b : biomes) {
    auto bp = default_biome_params(b);
    auto fade = evaluate_subsidy_fading(bp, 4.0, 12.0, 0.05);
    s.require("fading_on_crutch_leads_" + bp.label, fade.on_phase_crutch_leads);
    s.require("fading_off_catalytic_leads_" + bp.label, fade.off_phase_catalytic_leads);
    s.require("fading_reversal_" + bp.label, fade.ranking_reversal_confirmed);
    s.require("fading_soil_higher_catalytic_" + bp.label,
              fade.catalytic_off_end.soil > fade.crutch_off_end.soil);
    s.require("fading_biodiv_higher_catalytic_" + bp.label,
              fade.catalytic_off_end.biodiversity > fade.crutch_off_end.biodiversity);
  }

  // 3. Non-commutative policy bundling & sequencing (South Asia + Sub-Saharan)
  {
    auto bp_ssa = default_biome_params(AgroBiomeArchetype::SubSaharanLowInput);
    auto seq = evaluate_policy_bundling_and_sequencing(bp_ssa, 0.30);
    s.require("bundles_16_complete", seq.all_16_bundles.size() == 16);
    s.require("sip_alone_fails_liquidity_floor_ssa", !seq.all_16_bundles[1].smallholder_viable);
    s.require("sip_pes_credit_viable_ssa", seq.all_16_bundles[7].smallholder_viable);
    s.require("full_bundle_viable_ssa", seq.all_16_bundles[15].smallholder_viable);
    s.require("pair_synergy_sip_credit_pos", seq.pair_synergy_sip_credit > 0.05);
    s.require("pair_synergy_sip_pes_pos", seq.pair_synergy_sip_pes > 0.05);
    s.require("triple_synergy_pos", seq.triple_synergy_sip_pes_credit > 0.03);
    s.require("noncommutative_commutator_pos", seq.commutator_frobenius_norm > 0.05);
    s.require("safe_sequence_preserves_floor", seq.safe_preserves_dignity_floor);
    s.require("shock_sequence_breaches_floor", seq.shock_triggers_distress_breach);
    s.require("safe_beats_shock_forest", seq.safe_sequence_end.forest > seq.shock_sequence_end.forest);
  }

  // 4. Watershed 2-complex Hodge leakage, causal-reach non-fungibility & habitat bottleneck
  {
    auto ws = evaluate_watershed_spillovers_and_criticality();
    s.require("watershed_euler_minus1", ws.euler_characteristic == -1);
    s.require("watershed_betti1_2", ws.betti_1 == 2);
    s.check("watershed_nilpotency_zero", ws.nilpotency_err, 1e-12);
    s.check("watershed_hodge_orthogonal", ws.orthogonality_err, 1e-12);
    s.require("watershed_leakage_reduction_gt95pct", ws.leakage_reduction_pct > 95.0);
    s.require("causal_reach_in_cone_gt07", ws.in_cone_local_service_gain > 0.70);
    s.check("causal_reach_off_cone_zero", ws.off_cone_distant_service_gain, 1e-12);
    // 20-25% habitat vs <10% bottleneck collapse
    s.require("bottleneck_low_at_24pct", ws.habitat_sweep[6].bottleneck_risk_score < 0.15);
    s.require("bottleneck_severe_at_08pct", ws.habitat_sweep[1].bottleneck_risk_score > 0.85);
  }

  // 5. Phase-matched seasonal resonance, soil-debt surge, R-tipping & aquifer collapse
  {
    auto crit = evaluate_seasonal_resonance_and_criticality();
    s.require("seasonal_sweep_12_months", crit.seasonal_sweep.size() == 12);
    s.require("seasonal_resonance_gt2x", crit.resonance_gain_ratio > 2.0);
    s.require("soil_debt_nonnormal_surge_gt3", crit.shear_max_gain > 3.0);
    s.require("soil_debt_kreiss_gt2", crit.shear_kreiss_lb > 2.0);
    s.check("soil_debt_henrici_exact", std::fabs(crit.shear_henrici - 7.20), 1e-10);
    s.require("rtipping_sub_tracks", !crit.rtipping_sub_tipped);
    s.require("rtipping_super_escapes", crit.rtipping_super_tipped);
    s.require("aquifer_healthy_above_floor", crit.aquifer_safe_snr_healthy > 2.0);
    s.require("aquifer_stressed_below_floor", crit.aquifer_triggers_precautionary_handoff);
  }

  // 6. Ethical agro-ecological field probing gate & soil-credal Twin certificate
  {
    klimax::probing::EthicalConeSpec spec;
    spec.t_now = 10.0;
    spec.survival_floor = 0.30;
    spec.eta_safe = 0.25;
    spec.r_pert_safe = 0.40;
    spec.max_horizon_duration = 5.0;
    spec.min_audit_floor = 0.05;

    AgroFieldProbeProposal good;
    good.base = {10.5, 0.48, 0.08, 3.0, true, 0.10};
    good.withholds_survival_support_for_control = false;
    good.customary_tenure_respected = true;
    good.plural_standing_reported = true;
    s.require("ethical_agro_valid_admitted", check_ethical_agro_probe(spec, good).admitted);

    AgroFieldProbeProposal bad_withhold = good;
    bad_withhold.withholds_survival_support_for_control = true;
    s.require("ethical_agro_blocks_withholding_rct",
              !check_ethical_agro_probe(spec, bad_withhold).admitted);

    AgroFieldProbeProposal bad_tenure = good;
    bad_tenure.customary_tenure_respected = false;
    s.require("ethical_agro_blocks_tenure_violation",
              !check_ethical_agro_probe(spec, bad_tenure).admitted);

    AgroFieldProbeProposal bad_scalar = good;
    bad_scalar.plural_standing_reported = false;
    s.require("ethical_agro_blocks_scalar_collapse",
              !check_ethical_agro_probe(spec, bad_scalar).admitted);

    auto bp_sa = default_biome_params(AgroBiomeArchetype::SouthAsiaIntensiveInput);
    auto cert_ok = certify_agro_twin(bp_sa, 0.40, 0.008, 0.005, 0.040, false);
    s.require("agro_twin_certified_extrap",
              cert_ok.bound_valid &&
              cert_ok.status == klimax::probing::TwinCertificateStatus::CertifiedSimulatedExtrapolation);
    auto cert_stop = certify_agro_twin(bp_sa, 1.50, 0.015, 0.040, 0.040, false);
    s.require("agro_twin_triggers_restraint",
              cert_stop.status == klimax::probing::TwinCertificateStatus::StopActRegardingRestraint);
  }

  return s.done();
}
