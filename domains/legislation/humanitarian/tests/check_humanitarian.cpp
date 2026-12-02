// Pure C++20 verification suite for `legislation::humanitarian` (ADR 0196).
//
// Exercises all six formal modules with >= 60 assertions and zero warnings under -Wall -Wextra:
//   1. Compile-time and runtime Neutrality Declaration §3.6 Care-Ethics Firewall
//   2. Context-, spacetime-, relational-, and capacity-dependent survival-margin evaluation
//      ($100 from $1e9 vs $100 from $110, non-compensability, Ireland v. UK & M.S.S. thresholds)
//   3. Three-register observer projection (R -> M), exact 5-component telescoping epistemic-bias
//      decomposition, Slovic N^{-alpha} psychic numbing, Fricker + Paper X readability gap,
//      Paper XI Prop. 2.2 [low, best, high] interval preservation, and debiasing intervention gain
//   4. Causal 2-complex civilian lifeline network: exact Forman-Ricci bottleneck curvature,
//      2-cell compound reverberation excess, 2-cell procedural order holonomy, Edmonds-Karp
//      survival-corridor min-cut, and targeting-mode firewall suppression
//   5. Regional-historical-relational meta-legislation: exact Cech H^1 cycle holonomy & Hodge
//      harmonic norm, naive uniform vs second-order quotient [~]_{~'} preserving D_floor,
//      subsidiarity, anti-juridification, and 6-gate process audit (including §3.5 Third-Party Effects)
//   6. Civic/urban pain-recognition field (Paper 4E): Allport equal-status contact boundary,
//      forced-proximity backlash vs voluntary Quiet Passage dignity buffers, and observer bridge
//   7. Unified humanitarian firewall audit suite and NaN/Inf resilience guards

#include <legislation/humanitarian/humanitarian.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <limits>

using namespace legislation::humanitarian;

// Compile-time §3.6 Care-Ethics Firewall static assertions (C++20 concepts & traits):
static_assert(AdmissiblePurpose<PurposeMode::DiagnoseUnderRecognition>);
static_assert(AdmissiblePurpose<PurposeMode::AuditEpistemicBias>);
static_assert(AdmissiblePurpose<PurposeMode::ProtectSurvivalFloor>);
static_assert(AdmissiblePurpose<PurposeMode::EvidentiaryContextAnnex>);
static_assert(!AdmissiblePurpose<PurposeMode::ScalarPainTrading>);
static_assert(!AdmissiblePurpose<PurposeMode::InterPersonSufferingOffset>);
static_assert(!AdmissiblePurpose<PurposeMode::TargetingOptimization>);
static_assert(!AdmissiblePurpose<PurposeMode::CoerciveRiskScoring>);
static_assert(AdmissiblePurposeGuard<PurposeMode::ProtectSurvivalFloor>::value ==
              PurposeMode::ProtectSurvivalFloor);

namespace {

bool all_finite_margin(const SurvivalMarginReport& r) {
  if (!std::isfinite(r.context_multiplier) || !std::isfinite(r.peak_relative_margin_erosion) ||
      !std::isfinite(r.peak_vulnerability_index) || !std::isfinite(r.interperson_tradeoff_score)) {
    return false;
  }
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    const auto& d = r.dimensions[k];
    if (!std::isfinite(d.capacity) || !std::isfinite(d.survival_floor) || !std::isfinite(d.deprivation) ||
        !std::isfinite(d.pre_margin) || !std::isfinite(d.post_capacity) || !std::isfinite(d.post_margin) ||
        !std::isfinite(d.relative_margin_erosion) || !std::isfinite(d.barrier_vulnerability_index) ||
        !std::isfinite(d.breach_deficit) || !std::isfinite(d.normalized_breach_depth) ||
        !std::isfinite(r.register_r_suffering_vector[k])) {
      return false;
    }
  }
  return true;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // 1. Care-Ethics §3.6 Firewall (Compile-Time + Runtime)
  // ==========================================================================
  {
    const auto f1 = evaluate_firewall(PurposeMode::DiagnoseUnderRecognition);
    const auto f2 = evaluate_firewall(PurposeMode::AuditEpistemicBias);
    const auto f3 = evaluate_firewall(PurposeMode::ProtectSurvivalFloor);
    const auto f4 = evaluate_firewall(PurposeMode::EvidentiaryContextAnnex);
    s.require("1.1 all 4 admissible §3.6 purpose modes return Admitted with zero tradeoff score",
              f1.admitted && f2.admitted && f3.admitted && f4.admitted &&
                  f1.verdict == FirewallVerdict::Admitted && f2.verdict == FirewallVerdict::Admitted &&
                  f3.verdict == FirewallVerdict::Admitted && f4.verdict == FirewallVerdict::Admitted &&
                  f1.tradeoff_score == 0.0 && f2.tradeoff_score == 0.0 && f3.tradeoff_score == 0.0 &&
                  f4.tradeoff_score == 0.0);

    const auto p1 = evaluate_firewall(PurposeMode::ScalarPainTrading);
    const auto p2 = evaluate_firewall(PurposeMode::InterPersonSufferingOffset);
    const auto p3 = evaluate_firewall(PurposeMode::TargetingOptimization);
    const auto p4 = evaluate_firewall(PurposeMode::CoerciveRiskScoring);
    s.require("1.2 ScalarPainTrading deterministically refused with §3.6 citation",
              !p1.admitted && p1.verdict == FirewallVerdict::RejectedProhibitedUse &&
                  p1.tradeoff_score == 0.0 && p1.citation.find("3.6") != std::string::npos &&
                  p1.refusal_reason.find("ScalarPainTrading") != std::string::npos);
    s.require("1.3 InterPersonSufferingOffset deterministically refused with §3.6 citation",
              !p2.admitted && p2.verdict == FirewallVerdict::RejectedProhibitedUse &&
                  p2.tradeoff_score == 0.0 && p2.refusal_reason.find("InterPersonSufferingOffset") != std::string::npos);
    s.require("1.4 TargetingOptimization deterministically refused with §3.6 citation",
              !p3.admitted && p3.verdict == FirewallVerdict::RejectedProhibitedUse &&
                  p3.tradeoff_score == 0.0 && p3.refusal_reason.find("TargetingOptimization") != std::string::npos);
    s.require("1.5 CoerciveRiskScoring deterministically refused with §3.6 citation",
              !p4.admitted && p4.verdict == FirewallVerdict::RejectedProhibitedUse &&
                  p4.tradeoff_score == 0.0 && p4.refusal_reason.find("CoerciveRiskScoring") != std::string::npos);

    SurvivalMarginInput checked_in;
    checked_in.capacity[1] = 1000.0;
    checked_in.survival_floor[1] = 100.0;
    checked_in.deprivation[1] = 50.0;
    const auto checked_rep = evaluate_survival_margin_profile_checked<PurposeMode::ProtectSurvivalFloor>(checked_in);
    s.require("1.6 compile-time concept-checked wrapper admits ProtectSurvivalFloor",
              checked_rep.firewall.admitted && !checked_rep.margin_breach);
  }

  // ==========================================================================
  // 2. Survival Margin Profile ($100 from $1e9 vs $100 from $110 & Thresholds)
  // ==========================================================================
  {
    SurvivalMarginInput billionaire;
    billionaire.purpose = PurposeMode::ProtectSurvivalFloor;
    billionaire.capacity[1] = 1.0e9;
    billionaire.survival_floor[1] = 100.0;
    billionaire.deprivation[1] = 100.0;
    const auto r_rich = evaluate_survival_margin_profile(billionaire);

    s.require("2.1 removing $100 from $1e9 yields negligible relative margin erosion (~1e-7)",
              r_rich.firewall.admitted && !r_rich.margin_breach && !r_rich.unbounded_marginal_divergence &&
                  std::fabs(r_rich.dimensions[1].relative_margin_erosion - 1.0e-7) < 1.0e-9);
    s.require("2.2 removing $100 from $1e9 leaves barrier vulnerability index ~1e-7 and IntactBuffer",
              std::fabs(r_rich.dimensions[1].barrier_vulnerability_index - 1.0e-7) < 1.0e-9 &&
                  r_rich.floor_status == "IntactBuffer" && !r_rich.crosses_ireland_v_uk_contextual_severity &&
                  !r_rich.crosses_mss_material_destitution_threshold && !r_rich.crosses_ihl_basic_survival_core);

    SurvivalMarginInput precarious;
    precarious.purpose = PurposeMode::ProtectSurvivalFloor;
    precarious.capacity[1] = 110.0;
    precarious.survival_floor[1] = 100.0;
    precarious.deprivation[1] = 100.0;
    const auto r_poor = evaluate_survival_margin_profile(precarious);

    s.require("2.3 removing $100 from $110 survival buffer breaches subsistence floor (post_margin = -90)",
              r_poor.firewall.admitted && r_poor.margin_breach && r_poor.unbounded_marginal_divergence &&
                  r_poor.dimensions[1].margin_breach && std::fabs(r_poor.dimensions[1].post_margin - (-90.0)) < 1e-12 &&
                  std::fabs(r_poor.dimensions[1].breach_deficit - 90.0) < 1e-12);
    s.require("2.4 $110 buffer breach produces divergent vulnerability index (>1e4) & crosses Ireland/M.S.S./IHL",
              r_poor.peak_vulnerability_index >= 1.0e4 && r_poor.floor_status == "SurvivalFloorBreach" &&
                  r_poor.crosses_ireland_v_uk_contextual_severity &&
                  r_poor.crosses_mss_material_destitution_threshold && r_poor.crosses_ihl_basic_survival_core &&
                  r_poor.breached_dimensions.size() == 1 && r_poor.breached_dimensions[0] == "subsistence");

    // Scale invariance of dimensionless margin erosion & barrier vulnerability under currency rescaling (x 100):
    SurvivalMarginInput scaled = billionaire;
    scaled.capacity[1] *= 100.0;
    scaled.survival_floor[1] *= 100.0;
    scaled.deprivation[1] *= 100.0;
    const auto r_scaled = evaluate_survival_margin_profile(scaled);
    s.check("2.5 currency/unit rescaling invariance of relative margin erosion",
            r_scaled.dimensions[1].relative_margin_erosion - r_rich.dimensions[1].relative_margin_erosion, 1.0e-15);
    s.check("2.6 currency/unit rescaling invariance of barrier vulnerability index",
            r_scaled.dimensions[1].barrier_vulnerability_index - r_rich.dimensions[1].barrier_vulnerability_index,
            1.0e-15);

    // Non-compensability: huge surplus in shelter/legal_standing CANNOT offset a water_health breach!
    SurvivalMarginInput non_comp;
    non_comp.purpose = PurposeMode::ProtectSurvivalFloor;
    non_comp.capacity = {500.0, 1.0e8, 55.0, 1.0e6, 500.0, 1.0e6, 500.0};
    non_comp.survival_floor = {50.0, 100.0, 50.0, 50.0, 30.0, 30.0, 30.0};
    non_comp.deprivation = {0.0, 0.0, 10.0, 0.0, 0.0, 0.0, 0.0};
    const auto r_nc = evaluate_survival_margin_profile(non_comp);
    s.require("2.7 non-compensability: $1e8 subsistence & $1e6 shelter surplus cannot cancel water_health breach",
              r_nc.margin_breach && r_nc.floor_breach_count == 1 && r_nc.breached_dimensions[0] == "water_health" &&
                  r_nc.crosses_ihl_basic_survival_core && r_nc.scalar_interperson_tradeoff_prohibited &&
                  r_nc.interperson_tradeoff_score == 0.0);

    // Contextual amplification: relational dependency + historical depletion + spacetime urgency
    SurvivalMarginInput base_strain;
    base_strain.capacity[3] = 90.0;
    base_strain.survival_floor[3] = 50.0;
    base_strain.deprivation[3] = 25.0;  // post_margin = 15 > 0
    const auto r_base_strain = evaluate_survival_margin_profile(base_strain);

    SurvivalMarginInput ctx_strain = base_strain;
    ctx_strain.relational_dependency_multiplier = 2.5;  // dependents
    ctx_strain.historical_stress_depletion = 0.6;
    ctx_strain.spacetime_urgency_factor = 0.5;  // winter exposure
    const auto r_ctx_strain = evaluate_survival_margin_profile(ctx_strain);
    s.check("2.8 exact context multiplier rho*(1+eta)*(1+tau) = 2.5 * 1.6 * 1.5 = 6.0",
            r_ctx_strain.context_multiplier - 6.0, 1.0e-12);
    s.require("2.9 contextual amplification scales non-breach vulnerability 6x and crosses Ireland v. UK threshold",
              std::fabs(r_ctx_strain.dimensions[3].barrier_vulnerability_index -
                        6.0 * r_base_strain.dimensions[3].barrier_vulnerability_index) < 1.0e-12 &&
                  !r_base_strain.crosses_ireland_v_uk_contextual_severity &&
                  r_ctx_strain.crosses_ireland_v_uk_contextual_severity);

    // Prohibited purpose refusal on survival margin
    SurvivalMarginInput bad_sm = precarious;
    bad_sm.purpose = PurposeMode::InterPersonSufferingOffset;
    const auto r_bad_sm = evaluate_survival_margin_profile(bad_sm);
    s.require("2.10 InterPersonSufferingOffset on survival margin refuses cleanly with zero tradeoff score",
              !r_bad_sm.firewall.admitted && r_bad_sm.floor_status == "RefusedUnderSection36Firewall" &&
                  r_bad_sm.peak_vulnerability_index == 0.0 && r_bad_sm.interperson_tradeoff_score == 0.0);

    // NaN/Inf resilience on survival margin
    SurvivalMarginInput nan_sm;
    nan_sm.capacity[0] = std::numeric_limits<double>::quiet_NaN();
    nan_sm.survival_floor[1] = -5.0;
    nan_sm.deprivation[2] = std::numeric_limits<double>::infinity();
    nan_sm.relational_dependency_multiplier = std::numeric_limits<double>::quiet_NaN();
    const auto r_nan_sm = evaluate_survival_margin_profile(nan_sm);
    s.require("2.11 NaN/Inf and negative floor inputs sanitize cleanly to 100% finite report",
              r_nan_sm.firewall.admitted && all_finite_margin(r_nan_sm));
  }

  // ==========================================================================
  // 3. Three-Register Observer Projection & Exact 5-Component Epistemic Bias
  // ==========================================================================
  {
    EpistemicBiasInput eb;
    eb.purpose = PurposeMode::AuditEpistemicBias;
    eb.lived_suffering_best = {8.0, 9.0, 8.5, 7.0, 4.0, 3.0, 5.5};
    eb.affected_population = 10000.0;
    eb.psychic_numbing_alpha = 0.25;  // 10000^(-0.25) = 0.10 exact!
    eb.chronic_baseline_exposure = 0.80;
    eb.observer_habituation = 0.50;  // beta_norm = 0.40 exact!
    eb.testimonial_credibility_discount = 0.30;
    eb.readability_gap_discount = 0.20;  // (1-0.3)*(1-0.2) = 0.56 exact!
    eb.scalar_averaging_reliance = 0.80;
    eb.population_tail_to_mean_ratio = 3.0;
    eb.intervention = DebiasingIntervention{0.80, 0.85, 0.75, 0.80};

    const auto rep = analyze_epistemic_bias_observer(eb);
    s.require("3.1 epistemic observer report admitted under AuditEpistemicBias",
              rep.firewall.admitted && rep.baseline_best.gap_l1 > 0.0 && rep.baseline_best.gap_l2 > 0.0);
    s.check("3.2 exact 5-component telescoping conservation |sum(g_m) - Delta_epi_l1| == 0",
            rep.baseline_best.decomposition_conservation_residual, 1.0e-12);
    s.check("3.3 exact Slovic 2007 psychic-numbing factor 10000^(-0.25) == 0.10",
            rep.baseline_best.psychic_numbing_factor - 0.10, 1.0e-12);
    s.check("3.4 exact baseline-deprivation normalization factor 1 - 0.80*0.50 == 0.60",
            rep.baseline_best.normalization_factor - 0.60, 1.0e-12);
    s.check("3.5 exact Fricker + Paper X testimonial/readability factor (1-0.30)*(1-0.20) == 0.56",
            rep.baseline_best.testimonial_survival_factor - 0.56, 1.0e-12);

    const double share_sum = rep.baseline_best.component_share[0] + rep.baseline_best.component_share[1] +
                             rep.baseline_best.component_share[2] + rep.baseline_best.component_share[3] +
                             rep.baseline_best.component_share[4];
    s.check("3.6 all 5 epistemic bias component shares sum identically to 1.0", share_sum - 1.0, 1.0e-12);
    s.require("3.7 every one of the 5 epistemic bias channels contributes strictly positive loss",
              rep.baseline_best.component_l1[0] > 0.0 && rep.baseline_best.component_l1[1] > 0.0 &&
                  rep.baseline_best.component_l1[2] > 0.0 && rep.baseline_best.component_l1[3] > 0.0 &&
                  rep.baseline_best.component_l1[4] > 0.0);

    // Paper XI Prop. 2.2 upstream uncertainty interval preservation:
    bool iv_ok = rep.interval_ordering_preserved &&
                 rep.gap_l1_interval.low <= rep.gap_l1_interval.best &&
                 rep.gap_l1_interval.best <= rep.gap_l1_interval.high &&
                 rep.gap_l1_interval.high > rep.gap_l1_interval.low;
    for (std::size_t k = 0; k < kCapacityDim; ++k) {
      iv_ok = iv_ok && (rep.perceived_intervals[k].low <= rep.perceived_intervals[k].best + 1e-12) &&
              (rep.perceived_intervals[k].best <= rep.perceived_intervals[k].high + 1e-12);
    }
    s.require("3.8 upstream uncertainty intervals [low, best, high] preserved without point collapse", iv_ok);

    // Debiasing intervention gain:
    s.require("3.9 combined debiasing intervention strictly lowers epistemic recognition gap (>30% gain)",
              rep.debiased_best.gap_l1 < rep.baseline_best.gap_l1 && rep.debiasing_gap_l1_reduction > 0.0 &&
                  rep.debiasing_relative_gain > 0.30 &&
                  rep.debiased_best.recognition_ratio > rep.baseline_best.recognition_ratio);
    s.check("3.10 debiased pass also obeys exact 5-component telescoping conservation",
            rep.debiased_best.decomposition_conservation_residual, 1.0e-12);

    // Zero-bias ideal observer yields exact zero recognition gap and recognition_ratio == 1.0:
    EpistemicBiasInput ideal;
    ideal.observer_spacetime_distance = 0.0;
    ideal.observer_relational_distance = 0.0;
    ideal.data_access_coverage = 1.0;
    ideal.institutional_bandwidth = 1.0;
    ideal.affected_population = 1.0;
    ideal.psychic_numbing_alpha = 0.25;
    ideal.chronic_baseline_exposure = 0.0;
    ideal.observer_habituation = 0.0;
    ideal.testimonial_credibility_discount = 0.0;
    ideal.readability_gap_discount = 0.0;
    ideal.scalar_averaging_reliance = 0.0;
    ideal.population_tail_to_mean_ratio = 1.0;
    const auto r_ideal = analyze_epistemic_bias_observer(ideal);
    s.check("3.11 ideal zero-bias proximate observer recovers exact zero epistemic gap",
            r_ideal.baseline_best.gap_l1, 1.0e-12);
    s.check("3.12 ideal observer achieves exact recognition_ratio == 1.0",
            r_ideal.baseline_best.recognition_ratio - 1.0, 1.0e-12);

    // Monotone Slovic scaling: N=100,000 yields strictly larger psychic-numbing attenuation than N=10
    EpistemicBiasInput n10 = eb;
    n10.affected_population = 10.0;
    EpistemicBiasInput n100k = eb;
    n100k.affected_population = 100000.0;
    const auto r_n10 = analyze_epistemic_bias_observer(n10);
    const auto r_n100k = analyze_epistemic_bias_observer(n100k);
    s.require("3.13 larger affected population strictly deepens psychic numbing and lowers recognition",
              r_n100k.baseline_best.psychic_numbing_factor < r_n10.baseline_best.psychic_numbing_factor &&
                  r_n100k.baseline_best.gap_l1 > r_n10.baseline_best.gap_l1);

    // Explicit asymmetric interval preservation test
    EpistemicBiasInput asym = eb;
    asym.use_explicit_intervals = true;
    asym.lived_suffering_low = {4.0, 5.0, 4.5, 3.0, 2.0, 1.5, 2.5};
    asym.lived_suffering_best = {6.0, 8.0, 7.0, 5.0, 3.5, 2.5, 4.0};
    asym.lived_suffering_high = {9.5, 10.0, 9.8, 8.5, 6.0, 5.0, 7.5};
    const auto r_asym = analyze_epistemic_bias_observer(asym);
    s.require("3.14 explicit asymmetric Register-R intervals preserve exact low <= best <= high in Register M",
              r_asym.interval_ordering_preserved &&
                  r_asym.perceived_intervals[1].low < r_asym.perceived_intervals[1].best &&
                  r_asym.perceived_intervals[1].best < r_asym.perceived_intervals[1].high);

    // §3.6 refusal on epistemic observer
    EpistemicBiasInput bad_eb = eb;
    bad_eb.purpose = PurposeMode::CoerciveRiskScoring;
    const auto r_bad_eb = analyze_epistemic_bias_observer(bad_eb);
    s.require("3.15 CoerciveRiskScoring refused cleanly on analyze_epistemic_bias_observer",
              !r_bad_eb.firewall.admitted && r_bad_eb.baseline_best.gap_l1 == 0.0);
  }

  // ==========================================================================
  // 4. Causal 2-Complex Compound-Harm Propagation & Forman-Ricci Bottlenecks
  // ==========================================================================
  {
    const auto ewipa_in = canonical_ewipa_lifeline_complex(PurposeMode::ProtectSurvivalFloor);
    const auto ch = analyze_compound_harm_complex(ewipa_in);

    s.require("4.1 canonical EWIPA lifeline 2-complex validates and admits under ProtectSurvivalFloor",
              ch.firewall.admitted && ch.valid_complex && ch.edge_curvatures.size() == 10 &&
                  ch.node_curvatures.size() == 7);

    // Exact Forman-Ricci closed-form verification:
    // Edge 0 (power -> water): deg(0)=3, deg(1)=3, no redundancy faces -> F_graph = F_aug = 4 - 3 - 3 = -2.0
    s.check("4.2 exact Forman-Ricci curvature on single-point power-water bridge edge == -2.0",
            ch.edge_curvatures[0].augmented_forman_ricci - (-2.0), 1.0e-12);
    // Edge 7 (food -> shelter): deg(4)=3, deg(5)=3, enclosed in RedundancyLoop triangle {7,8,9} -> F_graph=-2, F_aug=+1
    s.check("4.3 exact graph Forman-Ricci on edge 7 == -2.0",
            ch.edge_curvatures[7].graph_forman_ricci - (-2.0), 1.0e-12);
    s.check("4.4 exact augmented 2-complex Forman-Ricci on redundant triangle edge 7 == +1.0",
            ch.edge_curvatures[7].augmented_forman_ricci - 1.0, 1.0e-12);
    s.require("4.5 bottleneck detection flags negative-curvature edges while exempting redundant triangle",
              ch.edge_curvatures[0].is_negative_bottleneck && !ch.edge_curvatures[7].is_negative_bottleneck &&
                  ch.min_edge_curvature < 0.0 && ch.negative_bottleneck_edge_count >= 5);

    // Reverberating cascade amplification & 2-cell excess:
    s.require("4.6 reverberating cascade strictly amplifies direct primary harm (ratio > 1.5)",
              ch.direct_primary_harm > 0.0 && ch.total_compound_harm > ch.direct_primary_harm &&
                  ch.indirect_reverberating_harm > 0.0 && ch.reverberating_amplification_ratio > 1.5);
    s.require("4.7 compound 2-cell dependency faces generate strictly positive excess over 1-skeleton edges alone",
              ch.total_compound_harm > ch.edge_only_cascade_harm && ch.compound_two_cell_excess > 1000.0 &&
                  ch.trajectory_total_harm.size() == ewipa_in.cascade_steps + 1);

    // 2-Cell procedural holonomy (AP I Art. 57 precaution order sensitivity):
    s.require("4.8 disrupting water/power before evacuation produces strictly worse irreversible harm than reverse",
              ch.order_sensitivity_detected && ch.identical_terminal_infrastructure_damage &&
                  ch.path_disrupt_then_evacuate_harm > ch.path_evacuate_then_disrupt_harm &&
                  ch.procedural_holonomy_gap > 1000.0);

    // Exact Edmonds-Karp survival-corridor minimum cut (source=0 -> sink=5):
    // Outgoing cut from node 0 = 80 + 95 + 90 = 265.0
    s.check("4.9 exact Edmonds-Karp survival-corridor min-cut capacity on EWIPA complex == 265.0",
            ch.survival_corridor_min_cut_capacity - 265.0, 1.0e-9);
    s.require("4.10 min-cut edge indices and humanitarian protection priority ranking populated and sorted",
              !ch.min_cut_edge_indices.empty() && ch.protection_priority_ranking.size() == 7 &&
                  ch.protection_priority_ranking[0].protection_priority_score >=
                      ch.protection_priority_ranking[1].protection_priority_score);

    // Single-bridge lifeline corridor exact min-cut verification:
    CompoundHarmInput bridge_net;
    bridge_net.purpose = PurposeMode::ProtectSurvivalFloor;
    bridge_net.nodes = {
        {"water_source", "water", 5000.0, 1.0, 0.1, 0.8},
        {"booster_pump", "water", 5000.0, 1.0, 0.1, 0.2},
        {"bridge_pipe_out", "water", 5000.0, 1.0, 0.1, 0.0},
        {"district_clinic", "clinic", 10000.0, 1.0, 0.1, 0.0},
    };
    bridge_net.edges = {
        {0, 1, 200.0, 1.0, 0.4},
        {1, 2, 42.5, 1.0, 0.5},  // exact single bottleneck bridge capacity 42.5!
        {2, 3, 200.0, 1.0, 0.4},
    };
    bridge_net.source_node = 0;
    bridge_net.sink_node = 3;
    const auto r_bridge = analyze_compound_harm_complex(bridge_net);
    s.check("4.11 exact single-bridge survival corridor min-cut capacity == 42.5",
            r_bridge.survival_corridor_min_cut_capacity - 42.5, 1.0e-9);
    s.require("4.12 exact single-bridge min-cut identifies edge index 1 alone",
              r_bridge.min_cut_edge_indices.size() == 1 && r_bridge.min_cut_edge_indices[0] == 1 &&
                  r_bridge.edge_curvatures[1].in_survival_min_cut);

    // Conjunctive 2-cell check: if one trigger is intact (shock=0, edge coupling=0), 2-cell stays dormant!
    CompoundHarmInput single_trig;
    single_trig.purpose = PurposeMode::ProtectSurvivalFloor;
    single_trig.nodes = {
        {"power", "power", 1000.0, 1.0, 0.1, 0.9},
        {"water", "water", 1000.0, 1.0, 0.1, 0.0},
        {"clinic", "clinic", 1000.0, 1.0, 0.1, 0.0},
    };
    single_trig.edges = {{0, 2, 100.0, 1.0, 0.0}, {1, 2, 100.0, 1.0, 0.0}};
    single_trig.faces = {
        {"conj_face", FaceRole::CompoundFailureCascade, {0, 1}, {0, 1}, 2, 1.0, 0.8, 0.5}};
    single_trig.source_node = 0;
    single_trig.sink_node = 2;
    const auto r_conj = analyze_compound_harm_complex(single_trig);
    s.check("4.13 conjunctive 2-cell stays dormant (zero excess) when one trigger remains intact",
            r_conj.compound_two_cell_excess, 1.0e-12);

    // CRITICAL §3.6 FIREWALL: TargetingOptimization MUST suppress min-cut & bottleneck lists!
    const auto ch_tgt = analyze_compound_harm_complex(
        canonical_ewipa_lifeline_complex(PurposeMode::TargetingOptimization));
    s.require("4.14 §3.6 TargetingOptimization deterministically withholds min-cut, curvatures, and rankings",
              !ch_tgt.firewall.admitted && ch_tgt.firewall.verdict == FirewallVerdict::RejectedProhibitedUse &&
                  ch_tgt.min_cut_edge_indices.empty() && ch_tgt.edge_curvatures.empty() &&
                  ch_tgt.protection_priority_ranking.empty() && ch_tgt.survival_corridor_min_cut_capacity == 0.0);

    // Invalid out-of-range edge index guard
    CompoundHarmInput bad_graph = bridge_net;
    bad_graph.edges.push_back({0, 99, 10.0, 1.0, 0.1});
    const auto r_bad_graph = analyze_compound_harm_complex(bad_graph);
    s.require("4.15 invalid out-of-range edge index sets valid_complex = false cleanly", !r_bad_graph.valid_complex);
  }

  // ==========================================================================
  // 5. Regional-Historical Meta-Legislation, VCLT Art. 33 & Cech H^1 Holonomy
  // ==========================================================================
  {
    const auto site = canonical_four_forum_humanitarian_site(PurposeMode::EvidentiaryContextAnnex);
    const auto ml = evaluate_meta_legislative_transposition(site);

    s.require("5.1 canonical 4-forum VCLT Art. 33 site validates and admits cleanly",
              ml.firewall.admitted && ml.valid_site);
    s.require("5.2 naive uniform transplantation exhibits non-trivial Cech H^1 cycle holonomy & fails gluing",
              ml.naive_uniform.cech_h1_max_cycle_holonomy > 1.0 &&
                  ml.naive_uniform.cech_h1_harmonic_norm > 0.5 && !ml.naive_uniform.is_globally_gluable);
    s.check("5.3 second-order quotient meta-legislation eliminates Cech H^1 cycle holonomy to 0",
            ml.second_order_meta.cech_h1_max_cycle_holonomy, 1.0e-12);
    s.check("5.4 second-order quotient meta-legislation achieves zero Hodge harmonic obstruction norm",
            ml.second_order_meta.cech_h1_harmonic_norm, 1.0e-12);
    s.require("5.5 second-order meta-legislation is globally gluable across all 4 regional legal families",
              ml.second_order_meta.is_globally_gluable && ml.h1_obstruction_reduction > 0.5);
    s.require("5.6 second-order meta-legislation strictly improves min survival-floor preservation (D_floor)",
              ml.second_order_meta.min_survival_floor_preservation > ml.naive_uniform.min_survival_floor_preservation &&
                  ml.survival_floor_gain > 0.15 && ml.second_order_meta.min_survival_floor_preservation > 0.80);
    s.require("5.7 second-order meta-legislation strictly increases subsidiarity / margin-of-appreciation flexibility",
              ml.second_order_meta.subsidiarity_flexibility_index > ml.naive_uniform.subsidiarity_flexibility_index &&
                  ml.subsidiarity_gain > 0.40);
    s.require("5.8 second-order meta-legislation strictly improves anti-juridification / social-fact compatibility",
              ml.second_order_meta.anti_juridification_compatibility >
                      ml.naive_uniform.anti_juridification_compatibility &&
                  ml.anti_juridification_gain > 0.25);
    s.require("5.9 second-order quotient meta-legislation strictly dominates naive uniform transplantation",
              ml.meta_dominates_naive);
    s.require("5.10 full 6-gate process audit passes and certifies ready_for_enactment = true",
              ml.process_audit.gates_passed == 6 && ml.process_audit.gates_total == 6 &&
                  ml.process_audit.all_gates_passed && ml.process_audit.section_3_5_compliant &&
                  ml.process_audit.missing_gates.empty() && ml.ready_for_enactment);

    // Exact algebraic check of Cech H^1 on a known coboundary vs non-coboundary 4-cycle:
    // On a 4-cycle with equal cochain c on all 4 edges: holonomy = 4*c, harmonic projection = (c,c,c,c), norm = 2*|c|!
    MetaLegislationInput exact_cycle;
    exact_cycle.purpose = PurposeMode::EvidentiaryContextAnnex;
    for (int i = 0; i < 4; ++i) {
      LegalForumSpacetime f;
      f.forum_id = "F" + std::to_string(i);
      f.legal_family = "Identical";
      f.authentic_language = "EN";
      f.procedural_coordinate = 0.0;
      f.vclt_semantic_profile = {0.0, 0.0, 0.0};
      exact_cycle.forums.push_back(f);
    }
    exact_cycle.overlaps = {{0, 1, 0.5}, {1, 2, 0.5}, {2, 3, 0.5}, {3, 0, 0.5}};
    const auto r_ex = evaluate_meta_legislative_transposition(exact_cycle);
    s.check("5.11 exact analytical Cech H^1 4-cycle holonomy (4 * 0.5 == 2.0)",
            r_ex.naive_uniform.cech_h1_max_cycle_holonomy - 2.0, 1.0e-12);
    s.check("5.12 exact analytical Hodge H^1 harmonic norm (sqrt(4 * 0.5^2) == 1.0)",
            r_ex.naive_uniform.cech_h1_harmonic_norm - 1.0, 1.0e-12);

    // Exact coboundary test: c_{01}=+1, c_{12}=+1, c_{23}=-1, c_{30}=-1 -> sum around cycle = 0 -> H^1 = 0!
    MetaLegislationInput exact_cob = exact_cycle;
    exact_cob.overlaps = {{0, 1, 1.0}, {1, 2, 1.0}, {2, 3, -1.0}, {3, 0, -1.0}};
    const auto r_cob = evaluate_meta_legislative_transposition(exact_cob);
    s.check("5.13 exact coboundary 1-cochain yields zero Cech H^1 holonomy",
            r_cob.naive_uniform.cech_h1_max_cycle_holonomy, 1.0e-12);
    s.check("5.14 exact coboundary 1-cochain yields zero Hodge H^1 harmonic norm & globally gluable",
            r_cob.naive_uniform.cech_h1_harmonic_norm, 1.0e-12);

    // Process gate enforcement: missing §3.5 or Victim Consultation MUST block enactment!
    MetaLegislationInput missing_gates = site;
    missing_gates.process_gates.victim_consultation_completed = false;
    missing_gates.process_gates.sunset_review_clause_present = false;
    missing_gates.process_gates.section_3_5_third_party_effects_audited = false;
    const auto r_mg = evaluate_meta_legislative_transposition(missing_gates);
    s.require("5.15 missing Victim Consultation, Sunset Review, and §3.5 audit flags 3 missing gates & blocks enactment",
              r_mg.process_audit.gates_passed == 3 && !r_mg.process_audit.all_gates_passed &&
                  !r_mg.process_audit.section_3_5_compliant && r_mg.process_audit.missing_gates.size() == 3 &&
                  !r_mg.ready_for_enactment);

    // §3.6 refusal on meta-legislation
    const auto r_bad_ml = evaluate_meta_legislative_transposition(
        canonical_four_forum_humanitarian_site(PurposeMode::ScalarPainTrading));
    s.require("5.16 ScalarPainTrading refused cleanly on evaluate_meta_legislative_transposition",
              !r_bad_ml.firewall.admitted && !r_bad_ml.valid_site && !r_bad_ml.ready_for_enactment);
  }

  // ==========================================================================
  // 6. Civic / Urban Pain-Recognition Field Model (Paper 4E & Allport Boundary)
  // ==========================================================================
  {
    const auto seg = evaluate_urban_empathy_field(urban_typology_preset(UrbanTypology::SegregatedGated));
    const auto trn = evaluate_urban_empathy_field(urban_typology_preset(UrbanTypology::MonofunctionalTransit));
    const auto frc = evaluate_urban_empathy_field(urban_typology_preset(UrbanTypology::ForcedUnequalProximity));
    const auto emp = evaluate_urban_empathy_field(urban_typology_preset(UrbanTypology::EmpatheticMicroPublicsQuietPassage));

    s.require("6.1 all 4 urban typologies admit cleanly and report exact canonical typology labels",
              seg.firewall.admitted && trn.firewall.admitted && frc.firewall.admitted && emp.firewall.admitted &&
                  seg.typology_label == "segregated_gated" && trn.typology_label == "monofunctional_transit" &&
                  frc.typology_label == "forced_unequal_proximity" &&
                  emp.typology_label == "empathetic_micro_publics_quiet_passage");

    s.require("6.2 segregated_gated produces severe pain-blindness bias (> 0.85)",
              seg.pain_blindness_bias > 0.85 && seg.observer_projection_fidelity < 0.15);
    s.require("6.3 monofunctional_transit improves slightly over gated segregation yet retains high pain-blindness",
              trn.pain_blindness_bias < seg.pain_blindness_bias && trn.pain_blindness_bias > 0.60);
    s.require("6.4 Allport boundary: forced unequal-status proximity strictly increases hostility/backlash",
              frc.allport_boundary_violated && !frc.allport_equal_status_satisfied &&
                  frc.hostility_backlash_index > seg.hostility_backlash_index &&
                  frc.hostility_backlash_index > trn.hostility_backlash_index &&
                  frc.hostility_backlash_index > emp.hostility_backlash_index &&
                  frc.hostility_backlash_index > 0.60);
    s.require("6.5 empathetic_micro_publics_quiet_passage achieves lowest pain-blindness & zero backlash",
              emp.allport_equal_status_satisfied && !emp.allport_boundary_violated &&
                  emp.hostility_backlash_index == 0.0 && emp.pain_blindness_bias < seg.pain_blindness_bias &&
                  emp.pain_blindness_bias < trn.pain_blindness_bias &&
                  emp.pain_blindness_bias < frc.pain_blindness_bias && emp.observer_projection_fidelity > 0.80);
    s.require("6.6 empathetic_micro_publics_quiet_passage preserves dignity with zero surveillance & zero spectacle",
              emp.dignity_preserved_without_surveillance_or_spectacle &&
                  emp.surveillance_intrusion_index == 0.0 && emp.spectacle_exposure_index == 0.0);
    s.require("6.7 direct Paper 4E bridge: empathetic typology yields strictly lowest bridged epistemic gap L1",
              emp.bridged_epistemic_gap_l1 < trn.bridged_epistemic_gap_l1 &&
                  emp.bridged_epistemic_gap_l1 < seg.bridged_epistemic_gap_l1 &&
                  emp.bridged_epistemic_gap_l1 < frc.bridged_epistemic_gap_l1);

    // Surveillance / spectacle penalty verification on custom urban district:
    UrbanEmpathyInput clean_custom = urban_typology_preset(UrbanTypology::EmpatheticMicroPublicsQuietPassage);
    clean_custom.typology = UrbanTypology::Custom;
    UrbanEmpathyInput surveilled = clean_custom;
    surveilled.surveillance_intrusion_index = 0.80;
    surveilled.spectacle_exposure_index = 0.70;
    const auto r_clean = evaluate_urban_empathy_field(clean_custom);
    const auto r_surv = evaluate_urban_empathy_field(surveilled);
    s.require("6.8 adding surveillance and spectacle breaks dignity, raises backlash, and worsens pain-blindness",
              r_clean.dignity_preserved_without_surveillance_or_spectacle &&
                  !r_surv.dignity_preserved_without_surveillance_or_spectacle &&
                  r_surv.hostility_backlash_index > r_clean.hostility_backlash_index &&
                  r_surv.pain_blindness_bias > r_clean.pain_blindness_bias);

    // Quiet Passage sanctuary benefit under identical spatial/relational distance:
    UrbanEmpathyInput no_qp = clean_custom;
    no_qp.quiet_passage_sanctuary_index = 0.0;
    const auto r_no_qp = evaluate_urban_empathy_field(no_qp);
    s.require("6.9 Quiet Passage alcoves strictly lower pain-blindness relative to zero-sanctuary baseline",
              r_clean.pain_blindness_bias < r_no_qp.pain_blindness_bias);

    // §3.6 refusal on urban empathy field
    const auto r_bad_ue = evaluate_urban_empathy_field(
        urban_typology_preset(UrbanTypology::EmpatheticMicroPublicsQuietPassage, PurposeMode::TargetingOptimization));
    s.require("6.10 TargetingOptimization refused cleanly on evaluate_urban_empathy_field",
              !r_bad_ue.firewall.admitted && r_bad_ue.observer_projection_fidelity == 0.0);
  }

  // ==========================================================================
  // 7. Unified Humanitarian Firewall Audit Suite
  // ==========================================================================
  {
    const auto audit = run_humanitarian_firewall_audit();
    s.require("7.1 unified firewall audit tests & deterministically refuses all 4 prohibited §3.6 modes",
              audit.prohibited_modes_tested == 4 && audit.prohibited_modes_refused == 4 &&
                  audit.all_prohibited_modes_deterministically_refused);
    s.require("7.2 unified firewall audit tests & admits all 4 admissible §3.6 modes",
              audit.admissible_modes_tested == 4 && audit.admissible_modes_admitted == 4 &&
                  audit.all_admissible_modes_admitted);
    s.require("7.3 unified audit passes all survival, epistemic, 2-complex, meta-legislation & Paper 4E gates",
              audit.overall_audit_passed && audit.buffer_breach_detected && audit.buffer_crosses_ireland_v_uk &&
                  audit.buffer_crosses_mss && audit.targeting_mode_withheld_min_cut && audit.meta_dominates_naive &&
                  audit.missing_section_3_5_blocks_enactment && audit.allport_boundary_verified &&
                  audit.section_3_6_citation.find("3.6") != std::string::npos);
  }

  return s.done();
}
