// Foundational Generativity, Algebraic Economics & Urban Physics Engine
// (`science::meta_foundations`, ADR 0280 / ADR 0281 / ADR 0282 v1.4 / ADR 0294).
//
// Pure header-only C++20 JSON bridge composing our 12 newly built meta-foundational &
// domain modules with zero file/network/stdout I/O and zero persistent state:
//   - phainein::rosetta, phainein::field
//   - ploke::sheaf_gauge, ploke::higher_gauge
//   - klimax::stochastic_thermo, klimax::rg
//   - economics::nonabelian_gauge, economics::generative_wealth, economics::multiscale_value
//   - markets::sheaf_observers
//   - urban::spin_foam, urban::renormalization, urban::quantum_relational, urban::event_field

#pragma once

#include "json.hpp"

#include <economics/active_inference_markets/active_inference_vcg.hpp>
#include <economics/aumann_sheaf_markets/aumann_sheaf_koopman.hpp>
#include <economics/behavioral_credit_injustice/behavioral_credit_injustice.hpp>
#include <economics/bethe_trade_blocs.hpp>
#include <economics/bop_hypergraph_systemic_risk.hpp>
#include <economics/crn_production_cycles/crn_production_cycles.hpp>
#include <economics/cvar_tail_coherence.hpp>
#include <economics/cybernetic_pricing/optic_pricing_fitness.hpp>
#include <economics/financial_curvature/systemic_curvature.hpp>
#include <economics/financial_second_law_impact.hpp>
#include <economics/four_formalism_market_tomography/four_formalism_market_tomography.hpp>
#include <economics/generative_wealth/field_economy.hpp>
#include <economics/gift_generative_diplomacy/gift_generative_diplomacy.hpp>
#include <economics/hjbi_ambiguity_stabilization.hpp>
#include <economics/hodge_optimistic_markets/hodge_optimistic_markets.hpp>
#include <economics/housekeeping_markets/payment_thermo_dirac.hpp>
#include <economics/kikuchi_credit_loops.hpp>
#include <economics/lorentzian_auctions/lorentzian_auctions.hpp>
#include <economics/martingale_pricing_ftap.hpp>
#include <economics/matching_lattice_markets.hpp>
#include <economics/metriplectic_macro/generic_macro_phs.hpp>
#include <economics/multiscale_value/io_lrg_atf.hpp>
#include <economics/myerson_land_auctions.hpp>
#include <economics/neutrality_clearing_deterrence/neutrality_clearing_deterrence.hpp>
#include <economics/non_hermitian_supply_chains/non_hermitian_supply_chains.hpp>
#include <economics/nonabelian_gauge/value_gauge.hpp>
#include <economics/onsager_macro_reciprocity.hpp>
#include <economics/optimal_transport_spatial/spatial_ot_games.hpp>
#include <economics/power_mediation/mediation_care.hpp>
#include <economics/ramanujan_financial_expanders/ihara_expander_mdl.hpp>
#include <economics/signature_rmt_markets/signature_rmt_markets.hpp>
#include <economics/simplicial_systemic_contagion/simplicial_systemic_contagion.hpp>
#include <economics/symplectic_cycles/goodwin_rg_cycles.hpp>
#include <economics/tensor_network_contagion/ising_lqr_macro.hpp>
#include <economics/topos_institutions/regulatory_topos_coalgebra.hpp>
#include <economics/tropical_auctions/product_mix_tropical.hpp>
#include <hermeneia/behavioral_injustice_taxonomy.hpp>
#include <hermeneia/categorical_cybernetics.hpp>
#include <hermeneia/causal_quantum_games.hpp>
#include <hermeneia/game_hodge_optimistic.hpp>
#include <hermeneia/lorentzian_matroids.hpp>
#include <hermeneia/myerson_ironing_duality.hpp>
#include <hermeneia/nonorientable_simplicial.hpp>
#include <hermeneia/open_games.hpp>
#include <hermeneia/operadic_social_choice.hpp>
#include <hermeneia/rochet_cyclical_monotonicity.hpp>
#include <hermeneia/shapley_core_nucleolus.hpp>
#include <hermeneia/sheaf_cohomology_games.hpp>
#include <hermeneia/sheaf_logic_topos.hpp>
#include <hermeneia/stable_matching_lattice.hpp>
#include <hermeneia/standing_judgment_poset.hpp>
#include <hermeneia/submodular_lovasz_curvature.hpp>
#include <klimax/active_matter_fluctuation.hpp>
#include <klimax/cole_hopf_kpz.hpp>
#include <klimax/crn_deficiency_thermo.hpp>
#include <klimax/fluctuation_dissipation_onsager.hpp>
#include <klimax/geometric_excess_housekeeping.hpp>
#include <klimax/hjbi_stochastic_duality.hpp>
#include <klimax/horizon_entrenchment.hpp>
#include <klimax/koopman_edmd.hpp>
#include <klimax/metriplectic_phs.hpp>
#include <klimax/nonlinear_rg_criticality.hpp>
#include <klimax/optimal_transport.hpp>
#include <klimax/price_impact_second_law.hpp>
#include <klimax/scaffolding_helix.hpp>
#include <klimax/schrodinger_bridges.hpp>
#include <klimax/snell_real_options.hpp>
#include <klimax/stochastic_control.hpp>
#include <klimax/stochastic_thermo.hpp>
#include <klimax/three_register_norms.hpp>
#include <markets/sheaf_observers/observers.hpp>
#include <phainein/algorithmic_kolmogorov_mdl.hpp>
#include <phainein/catalytic_resource_petz.hpp>
#include <phainein/coalgebra_bisimulation.hpp>
#include <phainein/coherent_cvar_duality.hpp>
#include <phainein/fitness_complexity.hpp>
#include <phainein/free_probability_rmt.hpp>
#include <phainein/graphon_bethe_hessian.hpp>
#include <phainein/hodge_signal_scattering.hpp>
#include <phainein/hypergraph_spectral_stability.hpp>
#include <phainein/information_geometry.hpp>
#include <phainein/keldysh_gft.hpp>
#include <phainein/martingale_doob_optional.hpp>
#include <phainein/neutrality_dynamical_stability.hpp>
#include <phainein/rosetta/generativity_four.hpp>
#include <phainein/universality_tomography.hpp>
#include <ploke/arithmetic_tensor_probes.hpp>
#include <ploke/bethe_kikuchi_variational.hpp>
#include <ploke/discrete_ricci.hpp>
#include <ploke/dowker_multiplex.hpp>
#include <ploke/effective_resistance_braess.hpp>
#include <ploke/gromov_hyperbolicity_gw.hpp>
#include <ploke/higher_gauge.hpp>
#include <ploke/hodge_potential_mobility.hpp>
#include <ploke/hyperbolic_city_embedding.hpp>
#include <ploke/multilateral_clearing_operators.hpp>
#include <ploke/non_hermitian_skin.hpp>
#include <ploke/persistent_hodge.hpp>
#include <ploke/quantum_walks_spectral_zeta.hpp>
#include <ploke/rough_path_signatures.hpp>
#include <ploke/sheaf_diffusion_dynamics.hpp>
#include <ploke/sheaf_gauge.hpp>
#include <ploke/symplectic_integrators.hpp>
#include <ploke/tensor_networks.hpp>
#include <economics/embodied_market_participation.hpp>
#include <economics/metapopulation_innovation_arenas.hpp>
#include <urban/cotranscriptional_code_zoning.hpp>
#include <urban/pulsed_adaptive_infrastructure.hpp>
#include <economics/ai_alignment_incentive_markets.hpp>
#include <economics/information_leakage_auctions.hpp>
#include <economics/yard_sale_wealth_condensation.hpp>
#include <urban/lagrangian_population_redistribution.hpp>
#include <economics/fenchel_rockafellar_market_clearing.hpp>
#include <urban/proximal_distal_segregation_tours.hpp>
#include <urban/temporal_vs_cross_sectional_scaling.hpp>
#include <urban/unbalanced_migration_transport.hpp>
#include <economics/information_design_stress_tests.hpp>
#include <economics/robust_option_mot_bounds.hpp>
#include <urban/directed_traffic_sheaf_forecast.hpp>
#include <urban/jump_process_crowd_evacuation.hpp>
#include <economics/hamiltonian_ramsey_turnpike.hpp>
#include <economics/tropical_bimatrix_nash_equilibria.hpp>
#include <urban/persistent_network_resilience_bounds.hpp>
#include <urban/spectrum_land_core_auctions.hpp>
#include <economics/cramer_sanov_tail_risk.hpp>
#include <economics/rare_crisis_escape_rates.hpp>
#include <urban/heterogeneous_graphon_commuting.hpp>
#include <urban/participatory_budgeting_impossibility.hpp>
#include <economics/fokker_planck_heterogeneous_agents.hpp>
#include <economics/weighted_voting_governance_power.hpp>
#include <economics/ergodicity_kelly_growth.hpp>
#include <economics/linear_vs_optimal_contracts.hpp>
#include <economics/interbank_clearing_lattice.hpp>
#include <economics/malaney_weinstein_price_gauge.hpp>
#include <urban/tasep_corridor_phase_diagram.hpp>
#include <economics/hawkes_orderbook_branching.hpp>
#include <urban/contact_legendrian_metabolism.hpp>
#include <urban/strategyproof_two_facility_siting.hpp>
#include <economics/total_positivity_supply_flows.hpp>
#include <urban/spectral_transit_sparsification.hpp>
#include <urban/dynamic_zigzag_corridor_topology.hpp>
#include <economics/algebraic_walrasian_multiplicity.hpp>
#include <urban/topological_edge_transit_modes.hpp>
#include <economics/rough_heston_microstructure.hpp>
#include <economics/cover_universal_rebalancing.hpp>
#include <urban/barter_housing_top_trading_cycles.hpp>
#include <urban/urban_sprawl_kpp_front.hpp>
#include <economics/noncommutative_quantum_risk_ot.hpp>
#include <economics/ausubel_clinching_budget_auctions.hpp>
#include <urban/urban_wind_corridor_helmholtz.hpp>
#include <economics/rational_inattention_capacity.hpp>
#include <economics/herding_curie_weiss_magnetization.hpp>
#include <economics/differentiated_oligopoly_duality.hpp>
#include <urban/urban_transit_sis_threshold.hpp>
#include <urban/minplus_transit_network_calculus.hpp>
#include <economics/sato_noether_growth_invariants.hpp>
#include <urban/spectral_district_partitioning.hpp>
#include <economics/bilateral_trade_impossibility.hpp>
#include <economics/first_passage_default_barrier.hpp>
#include <urban/morse_terrain_watershed_flow.hpp>
#include <economics/renyi_tail_risk_aggregation.hpp>
#include <urban/school_choice_boston_vs_da.hpp>
#include <urban/maxplus_rail_buffer_propagation.hpp>
#include <economics/kinetic_wealth_boltzmann_h.hpp>
#include <urban/wasserstein_multimodal_barycenter.hpp>
#include <economics/rubinstein_subgame_bargaining.hpp>
#include <urban/urban_evacuation_maxflow_mincut.hpp>
#include <economics/stochastic_resonance_policy_signal.hpp>
#include <economics/hedge_regret_zero_sum_nash.hpp>
#include <economics/spence_labor_credential_signaling.hpp>
#include <urban/nagel_schreckenberg_fundamental_diagram.hpp>
#include <economics/irreversible_transition_cost_bounds.hpp>
#include <urban/sparse_urban_sensor_l1_recovery.hpp>
#include <urban/hotelling_linear_city_pricing.hpp>
#include <economics/vasicek_yield_curve_spectral.hpp>
#include <urban/spanning_tree_grid_redundancy.hpp>
#include <economics/kalman_macro_nowcasting_riccati.hpp>
#include <economics/adverse_selection_lemons_collapse.hpp>
#include <urban/pagerank_transit_hub_centrality.hpp>
#include <economics/goodwin_growth_cycle_invariant.hpp>
#include <economics/blackwell_information_dominance.hpp>
#include <urban/tiebout_jurisdiction_sorting.hpp>
#include <urban/laguerre_service_catchment.hpp>
#include <economics/kaldor_hopf_business_cycle.hpp>
#include <economics/value_of_side_information_kelly.hpp>
#include <urban/airport_runway_cost_sharing.hpp>
#include <urban/k_disjoint_corridor_redundancy.hpp>
#include <urban/urban_polycentric_pattern_scale.hpp>
#include <economics/markowitz_two_fund_separation.hpp>
#include <urban/coase_externality_property_rights.hpp>
#include <economics/black_scholes_greeks_pde.hpp>
#include <urban/smart_grid_kuramoto_sync.hpp>
#include <economics/distributional_js_regime_distance.hpp>
#include <urban/pivotal_public_park_mechanism.hpp>
#include <urban/alluvial_morphodynamic_reentry.hpp>
#include <urban/cyclic_landscape_holonomy.hpp>
#include <urban/landscape_pareto_frontier.hpp>
#include <economics/abiotic_escape_counterflow.hpp>
#include <economics/sheaf_nash_obstruction.hpp>
#include <economics/hedonic_labor_housing_ot.hpp>
#include <economics/finite_time_policy_jump_ot.hpp>
#include <urban/street_branching_fusion_opt.hpp>
#include <urban/turing_urban_zoning_spots.hpp>
#include <economics/evolutionary_ess_market_shares.hpp>
#include <economics/f_divergence_ambiguity_pricing.hpp>
#include <urban/krugman_new_econ_geography.hpp>
#include <urban/heat_kernel_district_signature.hpp>
#include <economics/tullock_rent_seeking_dissipation.hpp>
#include <economics/james_stein_portfolio_shrinkage.hpp>
#include <urban/civic_jury_aggregation_bounds.hpp>
#include <urban/landscape_similitude_wall.hpp>
#include <urban/expander_transit_mixing.hpp>
#include <economics/auction_revenue_equivalence.hpp>
#include <economics/ramsey_saddle_path_capital.hpp>
#include <economics/fisher_efficiency_macro_est.hpp>
#include <urban/metropolitan_council_power.hpp>
#include <urban/landau_urban_segregation_phase.hpp>
#include <economics/gaussian_rate_distortion_pricing.hpp>
#include <economics/merton_consumption_portfolio.hpp>
#include <economics/causal_macro_impulse_response.hpp>
#include <economics/nonconvex_market_convexification.hpp>
#include <urban/urban_heat_green_diffusion.hpp>
#include <economics/certainty_equivalent_crra.hpp>
#include <urban/city_size_zipf_law.hpp>
#include <urban/civic_telemetry_kraft_coding.hpp>
#include <urban/ranked_choice_transit_vote.hpp>
#include <economics/logit_gibbs_discrete_choice.hpp>
#include <economics/leontief_input_output_multiplier.hpp>
#include <urban/infrastructure_bellman_renewal.hpp>
#include <urban/noether_corridor_conservation.hpp>
#include <urban/cascading_grid_percolation.hpp>
#include <urban/dec_urban_heat_island_flux.hpp>
#include <ploke/topological_dirac_sync.hpp>
#include <ploke/tropical_geometry.hpp>
#include <ploke/yamabe_bochner_geometry.hpp>
#include <urban/active_crowd_fluctuation.hpp>
#include <urban/active_inference_city/adaptive_city_lqr.hpp>
#include <urban/bitemporal_civic/civic_petri_justice.hpp>
#include <urban/braess_resistance_tolling.hpp>
#include <urban/cooperative_infrastructure_cost_sharing.hpp>
#include <urban/critical_scaling_cities/urban_scaling_catastrophe.hpp>
#include <urban/dirac_urban_sync/dirac_rhythm_mobility.hpp>
#include <urban/epistemic_civic_mdl/civic_sheaf_mdl.hpp>
#include <urban/epistemic_standing_commons/epistemic_standing_commons.hpp>
#include <urban/event_field/urban_event_field.hpp>
#include <urban/generative_wealth_design/generative_wealth_design.hpp>
#include <urban/gromov_transit_geometry/gromov_transit_geometry.hpp>
#include <urban/hodge_traffic_scattering.hpp>
#include <urban/hyperbolic_intercity_hierarchy.hpp>
#include <urban/koopman_urban_dynamics/urban_koopman_quantum.hpp>
#include <urban/kpz_urban_fronts/kpz_urban_fronts.hpp>
#include <urban/manifesture_norm_commons/manifesture_norm_commons.hpp>
#include <urban/metabolic_criticality/water_multiplex.hpp>
#include <urban/metabolic_crn_catalysis/metabolic_crn_catalysis.hpp>
#include <urban/multidimensional_zoning_mechanisms.hpp>
#include <urban/neutral_civic_corridors/neutral_civic_corridors.hpp>
#include <urban/operadic_governance/participatory_budget_choice.hpp>
#include <urban/redevelopment_real_options.hpp>
#include <urban/schrodinger_urban_flows/schrodinger_urban_flows.hpp>
#include <urban/sheaf_multicultural_commons.hpp>
#include <urban/signature_mobility_matroids/signature_mobility_matroids.hpp>
#include <urban/submodular_facility_siting.hpp>
#include <urban/tokyo_hodge_mobility_landscapes.hpp>
#include <urban/topos_zoning_coalgebra/zoning_topos_street_coalgebra.hpp>
#include <urban/urban_fitness_optics/city_fitness_tolling.hpp>
#include <urban/persistent_urban_causal/resilience_causal.hpp>
#include <urban/quantum_relational/open_quantum_city.hpp>
#include <urban/renormalization/urban_rg_fluid.hpp>
#include <urban/spatial_mfg/urban_mfg_curvature.hpp>
#include <urban/spin_foam/street_spinfoam.hpp>
#include <urban/tropical_transit_phs/metro_energy_phs.hpp>
#include <urban/yamabe_accessibility_routing/yamabe_accessibility_routing.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::meta_foundations {

namespace detail {

inline double num_or(const Json& obj, const std::string& key, double fallback) {
  const auto& v = obj[key];
  if (!v.is_number()) return fallback;
  const double x = v.as_number();
  return std::isfinite(x) ? x : fallback;
}

inline int int_or(const Json& obj, const std::string& key, int fallback) {
  return static_cast<int>(std::llround(num_or(obj, key, static_cast<double>(fallback))));
}

inline bool bool_or(const Json& obj, const std::string& key, bool fallback) {
  const auto& v = obj[key];
  if (!v.is_bool()) return fallback;
  return v.as_bool();
}

inline std::string str_or(const Json& obj, const std::string& key, const std::string& fallback) {
  const auto& v = obj[key];
  if (!v.is_string()) return fallback;
  return v.as_string();
}

}  // namespace detail

// ============================================================================
// Op 1: Four Universal Formalisms for Generativity & Extended Chomsky Loom
// ============================================================================
inline Json op_rosetta_generativity(const Json& req) {
  using namespace phainein::rosetta;
  const double hol = detail::num_or(req, "holonomy", 0.88);
  const double ord = detail::num_or(req, "order", 0.85);
  const double syn = detail::num_or(req, "synergy", 0.78);
  const double pad = detail::num_or(req, "padic", 0.82);
  const double coh = detail::num_or(req, "coherence", 0.92);
  const double ent = detail::num_or(req, "entanglement", 0.86);
  const double rho1 = detail::num_or(req, "open_rho1", 1.0);
  const double rho2 = detail::num_or(req, "open_rho2", 2.0);
  const double eta = detail::num_or(req, "open_eta", 0.25);
  const double uv_gamma = std::clamp(detail::num_or(req, "uv_gamma", 0.5), 0.1, 0.95);
  const std::int64_t crt_val = static_cast<std::int64_t>(detail::int_or(req, "crt_trace", 12345));

  const InfFiberVec state = {0.85, hol, ord, syn, pad, 0.72, 0.84, 0.76, 0.80, 0.75,
                             0.90, coh, ent, 0.74, 0.91, 0.87, 0.89};
  const auto mcf = encode_mcf("meta_rosetta_state", state, crt_val);

  // Pairwise 4x4 direct fidelity matrix and star-hub amplification via each hub.
  Json::Array direct_matrix;
  for (int i = 0; i < 4; ++i) {
    Json::Array row;
    for (int j = 0; j < 4; ++j) {
      const auto res = compile_direct(static_cast<UniversalLang>(i), static_cast<UniversalLang>(j), state);
      row.push_back(res.fidelity);
    }
    direct_matrix.push_back(Json(std::move(row)));
  }

  Json::Array hub_summaries;
  for (int h = 0; h < 4; ++h) {
    const auto Lh = static_cast<UniversalLang>(h);
    double sum_amp = 0.0, max_amp = 0.0, sum_coc = 0.0;
    int n_amp = 0;
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        if (i == j || i == h || j == h) continue;
        const auto c = compile_via_hub(static_cast<UniversalLang>(i), Lh, static_cast<UniversalLang>(j), state);
        sum_amp += c.non_hub_amplification;
        max_amp = std::max(max_amp, c.non_hub_amplification);
        sum_coc += triangle_2_cocycle(static_cast<UniversalLang>(i), Lh, static_cast<UniversalLang>(j), state);
        ++n_amp;
      }
    }
    const auto dyn = audit_dynamic_naturality(lang_mask(Lh), state);
    hub_summaries.push_back(Json::object({
        {"hub", lang_name(Lh)},
        {"mean_non_hub_amplification", n_amp > 0 ? sum_amp / n_amp : 0.0},
        {"max_non_hub_amplification", max_amp},
        {"mean_triangle_cocycle", n_amp > 0 ? sum_coc / n_amp : 0.0},
        {"dynamic_sound_of_17", dyn.sound_drivers},
        {"dynamic_broken_of_17", dyn.broken_drivers},
        {"dynamic_max_commutator_sq", dyn.max_commutator_sq},
    }));
  }

  double mcf_max_err = 0.0;
  for (int i = 0; i < 4; ++i) {
    const auto L = static_cast<UniversalLang>(i);
    mcf_max_err = std::max(mcf_max_err, dist_sq(project_lang(L, state), decode_mcf(L, mcf)));
  }
  InfFiberVec ones{};
  ones.fill(1.0);
  const auto dyn_mcf = audit_dynamic_naturality(ones, state);

  // Open language L2^open + UV->IR RG flow + PID + Extended Chomsky 8-tier ladder
  const OpenLangState s0{1.0, 2.0, 1.0, 0.0, 1.0, 1.0, 0.0};
  const auto open_rep = audit_open_language(s0, rho1, rho2, eta);
  const std::vector<double> modes(16, 1.0);
  const auto rg_rep = run_uv_ir_rg_flow(modes, 2, uv_gamma, 12, 0.5, 6.0);

  // RG energy trajectory over 12 steps for plotting
  Json::Array rg_steps_ir, rg_steps_uv, rg_steps_env;
  double cur_uv = 14.0, cur_env = 0.0;
  for (int step = 0; step <= 12; ++step) {
    rg_steps_ir.push_back(2.0);
    rg_steps_uv.push_back(cur_uv);
    rg_steps_env.push_back(cur_env);
    const double next_uv = cur_uv * uv_gamma * uv_gamma;
    cur_env += (cur_uv - next_uv);
    cur_uv = next_uv;
  }

  // Williams-Beer PID XOR vs COPY check from klimax::stochastic_thermo
  std::vector<std::vector<std::vector<double>>> xor_j(2, std::vector<std::vector<double>>(2, std::vector<double>(2, 0.0)));
  xor_j[0][0][0] = 0.25; xor_j[0][1][1] = 0.25; xor_j[1][0][1] = 0.25; xor_j[1][1][0] = 0.25;
  const auto pid_xor = klimax::stochastic_thermo::williams_beer_pid(xor_j);

  GenerativityProfile prof;
  prof.nested_recursion = detail::bool_or(req, "nested_recursion", true);
  prof.cross_serial_braids = detail::bool_or(req, "cross_serial_braids", true);
  prof.context_gated_rewrites = detail::bool_or(req, "context_gated_rewrites", true);
  prof.unbounded_contraction = detail::bool_or(req, "unbounded_contraction", true);
  prof.closed_infinite_support = detail::bool_or(req, "closed_infinite_support", true);
  prof.open_environment_coupling = detail::bool_or(req, "open_environment_coupling", true);
  prof.post_omega_or_profinite = detail::bool_or(req, "post_omega_or_profinite", true);
  const auto cls = classify_extended_chomsky(prof);

  return Json::object({
      {"op", "rosetta-generativity"},
      {"fibers", std::vector<double>(state.begin(), state.end())},
      {"direct_fidelity_matrix", Json(std::move(direct_matrix))},
      {"star_hubs", Json(std::move(hub_summaries))},
      {"indpro_mcf", Json::object({
          {"max_decode_error", mcf_max_err},
          {"dynamic_sound_of_17", dyn_mcf.sound_drivers},
          {"dynamic_max_commutator_sq", dyn_mcf.max_commutator_sq},
          {"crt_input", static_cast<double>(crt_val)},
          {"crt_reconstructed_mod_30030", static_cast<double>(mcf.crt.reconstruct_mod_30030())},
          {"crt_residues_2_3_5_7_11_13", std::vector<double>(mcf.crt.residues.begin(), mcf.crt.residues.end())},
      })},
      {"open_language", Json::object({
          {"mutated_components", open_rep.mutated_components},
          {"commutator_norm", open_rep.commutator_norm},
          {"clock_reparam_error", open_rep.clock_reparam_error},
          {"clock_order_preserved", open_rep.clock_order_preserved},
      })},
      {"trans_cardinality_rg", Json::object({
          {"initial_total_energy", rg_rep.initial_total_energy},
          {"final_ir_energy", rg_rep.final_ir_energy},
          {"final_uv_residual_energy", rg_rep.final_uv_residual_energy},
          {"exported_env_energy", rg_rep.exported_env_energy},
          {"max_conservation_error", rg_rep.max_conservation_error},
          {"gft_condensate_growth", rg_rep.gft_condensate_growth},
          {"curve_ir", Json(std::move(rg_steps_ir))},
          {"curve_uv", Json(std::move(rg_steps_uv))},
          {"curve_env", Json(std::move(rg_steps_env))},
      })},
      {"pid_xor", Json::object({
          {"synergy_bits", pid_xor.synergy},
          {"redundancy_bits", pid_xor.redundancy},
          {"total_bits", pid_xor.i_total},
      })},
      {"extended_chomsky", Json::object({
          {"rank", cls.rank},
          {"tier_label", cls.tier_label},
          {"separation_witness", cls.separation_witness},
      })},
  });
}

// ============================================================================
// Op 2: Non-Abelian Value Gauge, Generative Wealth & IO-LRG Economics
// ============================================================================
inline Json op_nonabelian_econ(const Json& req) {
  const double shear_ab = detail::num_or(req, "shear_ab", 0.45);
  const double shear_bc = detail::num_or(req, "shear_bc", 0.40);
  const double scale_ca = std::clamp(detail::num_or(req, "scale_ca", 1.0), 0.5, 2.0);
  const double k_plus = std::max(0.2, detail::num_or(req, "k_plus", 3.0));
  const double k_minus = std::max(0.2, detail::num_or(req, "k_minus", 1.0));
  const double fee_share = std::clamp(detail::num_or(req, "fee_share", 0.25), 0.0, 1.0);
  const double switching_rent = std::max(0.0, detail::num_or(req, "switching_rent", 100.0));
  const double det_prob = std::clamp(detail::num_or(req, "det_prob", 0.10), 0.0, 1.0);
  const double penalty = std::max(0.0, detail::num_or(req, "penalty", 120.0));
  const double bounty = std::max(0.0, detail::num_or(req, "bounty", 25.0));
  const double export_drain = std::clamp(detail::num_or(req, "export_drain", 10.0), 0.0, 80.0);
  const double lump_asym = std::clamp(detail::num_or(req, "lump_asym", 0.12), 0.0, 0.30);
  const std::int64_t lot_a = std::max<std::int64_t>(1, detail::int_or(req, "lot_a", 5));
  const std::int64_t lot_b = std::max<std::int64_t>(1, detail::int_or(req, "lot_b", 3));

  economics::nonabelian_gauge::MultiCommodityNetwork net;
  net.positions = {"Tokyo", "Osaka", "Nagoya"};
  net.n_commodities = 2;
  net.legs = {
      {0, 1, {{1.0, shear_ab}, {0.0, 1.0}}, 12.0, 1.0},
      {1, 2, {{1.0, 0.0}, {shear_bc, 1.0}}, 12.0, 1.0},
      {2, 0, {{scale_ca, -shear_ab}, {0.0, 1.0 / scale_ca}}, 12.0, 1.0},
  };
  net.faces = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};
  const auto arb = economics::nonabelian_gauge::audit_arbitrage(net, 1.0);

  const std::vector<std::vector<double>> pay_W = {
      {0.0, k_plus, k_minus},
      {k_minus, 0.0, k_plus},
      {k_plus, k_minus, 0.0},
  };
  const auto thermo = economics::nonabelian_gauge::analyze_value_thermo_circulation(net, pay_W);
  const auto tur = klimax::stochastic_thermo::unicyclic_ring_tur(3, k_plus, k_minus);

  // Coupled Ginzburg-Landau Value Field Economy
  phainein::ir::ManifestComplex econ_cx;
  econ_cx.name = "econ_field";
  for (int i = 0; i < 3; ++i) {
    phainein::ir::Occasion o;
    o.id = "R" + std::to_string(i);
    o.time = static_cast<double>(i);
    econ_cx.add_occasion(std::move(o));
  }
  for (int i = 0; i < 3; ++i) {
    phainein::ir::WorldlineEdge e;
    e.id = "e" + std::to_string(i);
    e.tail = static_cast<std::size_t>(i);
    e.head = static_cast<std::size_t>((i + 1) % 3);
    e.weight = 1.0;
    e.transport_phase = 0.35 + 0.1 * i;
    econ_cx.add_edge(std::move(e));
  }
  phainein::ir::RelationalFace rf;
  rf.id = "f0";
  rf.base = 0;
  rf.boundary = {{0, +1}, {1, +1}, {2, +1}};
  econ_cx.attach_face(std::move(rf));
  phainein::field::FieldState fst;
  fst.phi = {{1.0, 0.2}, {0.6, 0.9}, {-0.3, 1.1}};
  fst.theta = {0.35, 0.45, 0.55};
  phainein::field::UrbanFieldParams fpar;
  fpar.field_dim = 2;
  const auto vfe = economics::generative_wealth::evaluate_value_field_economy(econ_cx, fst, fpar, 40, 0.02);

  // C-O Firewall + Embedded Verifier + Stratified Relational Wealth + IO-LRG + Clearing ATF
  const auto co = economics::generative_wealth::audit_co_firewall({3.0, 1.5, 1.0}, {20.0, 20.0, 20.0}, 100.0, export_drain);
  economics::generative_wealth::VerifierPoliticalEconomyParams vp;
  vp.bilateral_fee_share = fee_share;
  vp.client_switching_rent = switching_rent;
  vp.external_detection_prob = det_prob;
  vp.sanction_penalty = penalty;
  vp.discrepancy_bounty = bounty;
  const auto ve = economics::generative_wealth::audit_embedded_verifier(vp);
  const auto rw = economics::generative_wealth::evaluate_stratified_relational_wealth(2.0, 1.8, 0.2, 3.0);

  const economics::multiscale_value::DenseMat io_A = {
      {0.10, 0.20, 0.05 + lump_asym, 0.05},
      {0.20, 0.10, 0.05, 0.05},
      {0.05, 0.05, 0.15, 0.15},
      {0.05, 0.05, 0.15, 0.15},
  };
  const auto io = economics::multiscale_value::analyze_multiscale_io_lrg(io_A, 2);
  const auto atf = economics::multiscale_value::audit_clearing_atf({{lot_a, 0}, {0, lot_b}});
  std::vector<double> sing_p;
  for (auto p : atf.atf.singular_primes) sing_p.push_back(static_cast<double>(p));

  return Json::object({
      {"op", "nonabelian-econ"},
      {"wilson_loop", Json::object({
          {"trace", arb.plaquettes[0].trace},
          {"determinant", arb.plaquettes[0].determinant},
          {"abelian_deficit", arb.plaquettes[0].abelian_log_deficit},
          {"nonabelian_curvature", arb.max_nonabelian_curvature},
          {"pair_commutator", arb.max_pair_commutator},
          {"yang_mills_frob_action", arb.yang_mills_frob_action},
          {"gauge_invariance_error", arb.gauge_invariance_error},
      })},
      {"thermo_circulation", Json::object({
          {"schnakenberg_sigma", thermo.schnakenberg_sigma},
          {"tur_Q", tur.tur_product_Q},
          {"tur_efficiency", tur.tur_efficiency},
          {"tur_sigma_lower_bound", tur.inferred_sigma_lower_bound},
          {"mean_current", tur.mean_current},
          {"cycle_affinity", tur.cycle_affinity},
      })},
      {"value_field_economy", Json::object({
          {"initial_energy", vfe.initial_energy.total_free_energy},
          {"relaxed_energy", vfe.relaxed_energy.total_free_energy},
          {"noether_accumulation_share", vfe.noether_accumulation_share},
          {"noether_circulation_share", vfe.noether_circulation_share},
          {"gauge_invariance_error", vfe.gauge_invariance_error},
      })},
      {"co_firewall", Json::object({
          {"utilitarian_output", co.utilitarian_total_output},
          {"co_output", co.co_total_output},
          {"shadow_cost", co.constitutional_shadow_cost},
          {"utilitarian_violations", static_cast<double>(co.utilitarian_floor_violations)},
          {"co_violations", static_cast<double>(co.co_floor_violations)},
          {"feasible", co.feasible},
      })},
      {"embedded_verifier", Json::object({
          {"capture_temptation", ve.embedded_capture_temptation},
          {"expected_sanction", ve.embedded_expected_sanction},
          {"embedded_captured", ve.embedded_verifier_captured},
          {"blind_pool_honest", ve.blind_pool_honest_dominant},
          {"dual_coaudit_honest", ve.dual_coaudit_honest_dominant},
          {"dual_detection_prob", ve.dual_coaudit_detection_prob},
      })},
      {"io_lrg_atf", Json::object({
          {"n_macro_sectors", io.n_macro_sectors},
          {"aggregation_commutator_defect", io.aggregation_commutator_defect},
          {"mean_fine_multiplier", io.mean_fine_multiplier},
          {"mean_macro_multiplier", io.mean_macro_multiplier},
          {"clearing_det_real", atf.atf.real_determinant},
          {"clearing_singular_primes", sing_p},
          {"relational_wealth_index", rw.relational_wealth_index},
      })},
  });
}

// ============================================================================
// Op 3: Market Foam Observer Sheaves, Reflexivity & U §9 Generative Cases
// ============================================================================
inline Json op_market_sheaf(const Json& req) {
  using namespace markets::sheaf_observers;
  const double twist = detail::num_or(req, "twist_ratio", 3.0);  // 3.0 = flat consensus, !=3.0 = frustrated!
  const double q0 = detail::num_or(req, "quote_0", 1.0);
  const double q1 = detail::num_or(req, "quote_1", 2.5);
  const double q2 = detail::num_or(req, "quote_2", 2.8);
  const double obs_kappa = detail::num_or(req, "obs_kappa", 0.4);
  const double mkt_eta = detail::num_or(req, "mkt_eta", 0.3);
  const double cob_bd = std::max(0.1, detail::num_or(req, "cobweb_bd", 2.0));
  const double cob_bs = std::max(0.0, detail::num_or(req, "cobweb_bs", 1.2));
  const double reserves = std::max(0.0, detail::num_or(req, "bank_reserves", 50.0));
  const bool attach_face = detail::bool_or(req, "attach_face", false);

  const std::vector<ObserverLink> links = {
      {0, 1, 2.0, 1.0, 1.0},
      {1, 2, 1.5, 1.0, 1.0},
      {2, 0, 1.0, twist, 1.0},
  };
  const auto obs = evaluate_observer_sheaf(3, links, {q0, q1, q2}, 250);
  const auto refl = audit_reflexive_extension(1.5, 1.0, obs_kappa, mkt_eta, 0.25);
  const auto consent = audit_consent_factorisation({{{10.0, 12.0}}, {{10.5, 13.0}}}, {9.0, 10.0});

  morphe::topology::CWComplex foam;
  foam.vertices = 2;
  foam.edges = {{0, 1}};
  const auto kdelta = apply_kind_creation_move(foam, 0, 1, attach_face);

  const auto run = simulate_deposit_run(reserves, 10.0, {0.0, 0.0, 0.20, 0.30, 0.40, 0.50, 0.80, 0.90}, 2);
  const auto cw = simulate_cobweb(100.0, cob_bd, 10.0, cob_bs, 20.0, 18);
  const auto pr = price_equation_belief_selection({0.2, 0.5, 0.8, 0.9}, {0.25, 0.45, 0.85, 0.95},
                                                  {0.8, 1.0, 1.3, 1.5});

  return Json::object({
      {"op", "market-sheaf"},
      {"observer_sheaf", Json::object({
          {"dim_h0", static_cast<double>(obs.dim_h0_consensus)},
          {"dim_h1", static_cast<double>(obs.dim_h1_obstruction)},
          {"initial_disagreement", obs.initial_disagreement},
          {"final_disagreement", obs.post_diffusion_disagreement},
          {"robinson_radius", obs.robinson_consistency_radius},
          {"globally_consistent", obs.globally_consistent},
          {"consensus_valuations", obs.consensus_valuations},
      })},
      {"reflexivity", Json::object({
          {"obs_then_trans", refl.obs_then_trans_price},
          {"trans_then_obs", refl.trans_then_obs_price},
          {"commutator", refl.commutator_magnitude},
          {"strictly_reflexive", refl.strictly_reflexive},
      })},
      {"consent_and_topology", Json::object({
          {"consent_factored", consent.fully_consent_factored},
          {"delta_euler", static_cast<double>(kdelta.delta_euler)},
          {"delta_betti1", static_cast<double>(kdelta.delta_betti1)},
      })},
      {"generative_cases", Json::object({
          {"deposit_run_withdrawn", static_cast<double>(run.depositors_withdrawn)},
          {"deposit_run_insolvent", run.bank_insolvent},
          {"deposit_run_remaining_reserves", run.remaining_reserves},
          {"cobweb_stability_ratio", cw.stability_ratio},
          {"cobweb_convergent", cw.convergent},
          {"cobweb_equilibrium_price", cw.equilibrium_price},
          {"cobweb_trajectory", cw.price_trajectory},
          {"price_delta_z_bar", pr.delta_z_bar},
          {"price_selection_term", pr.selection_term},
          {"price_transmission_term", pr.transmission_term},
          {"price_identity_residual", pr.identity_residual},
      })},
  });
}

// ============================================================================
// Op 4: Street Spin Foam, Regge-Dirac Curvature, 2-Gauge & Multicultural Braids
// ============================================================================
inline Json op_street_spinfoam(const Json& req) {
  const double n_fwd = std::max(1.0, detail::num_or(req, "n_fwd", 120.0));
  const double n_bwd = std::max(1.0, detail::num_or(req, "n_bwd", 40.0));
  const double val_a = detail::num_or(req, "val_1form", 0.6);
  const double spin_ph = detail::num_or(req, "spin_phase", 0.5);
  const double obs_sign = detail::num_or(req, "obs_twist", 1.0);
  const std::string braid_mode = detail::str_or(req, "braid_mode", "pseudo-anosov");
  const double kauffman_A = std::clamp(detail::num_or(req, "kauffman_A", 1.25), 0.5, 2.5);

  urban::spin_foam::StreetSpinFoam plaza;
  plaza.junctions = {"NorthGate", "MarketCorner", "StationPlaza"};
  plaza.segments = {
      {0, 1, n_fwd, n_bwd, val_a, spin_ph, 1.0},
      {1, 2, n_fwd, n_bwd, val_a * 0.9, spin_ph * 1.1, 1.0},
      {2, 0, n_fwd, n_bwd, val_a * 1.1, spin_ph * 0.9, 1.0},
  };
  plaza.blocks = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};

  const auto regge = urban::spin_foam::analyze_regge_curvature(plaza);
  const auto circ = urban::spin_foam::audit_street_circulation(plaza);
  const auto obs = urban::spin_foam::audit_urban_observer_sheaf(
      3, {{0, 1}, {1, 2}, {2, 0}}, {{1.0, 1.0}, {1.0, 1.0}, {1.0, obs_sign}}, {2.0, 5.0, 8.0});

  // 2-Gauge Crossed Module + Multicultural Braid Mixing
  const ploke::higher_gauge::Mat g = {{1.4, 0.3}, {-0.2, 0.9}};
  const ploke::higher_gauge::Mat h = {{0.8, 0.5}, {0.1, 1.2}};
  const ploke::higher_gauge::Mat hp = {{1.1, -0.4}, {0.6, 0.7}};
  const auto pf = ploke::higher_gauge::verify_peiffer_identities(g, h, hp);

  const std::vector<int> bword = (braid_mode == "trivial") ? std::vector<int>{1, 1} : std::vector<int>{1, -2};
  const auto br = ploke::higher_gauge::audit_braid_action(bword, kauffman_A);
  const std::vector<double> segregated = {1.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0};
  const auto mix = urban::event_field::audit_multicultural_braid_mixing(bword, segregated, 0.12, 8);

  return Json::object({
      {"op", "street-spinfoam"},
      {"regge_dirac", Json::object({
          {"vertex_curvatures", regge.vertex_curvature},
          {"euler_characteristic", static_cast<double>(regge.euler_characteristic)},
          {"gauss_bonnet_error", regge.gauss_bonnet_error},
          {"closure_curvature", regge.closure_curvature},
          {"dirac_squaring_error", regge.dirac_squaring_error},
          {"betti", Json::array({static_cast<double>(regge.betti0), static_cast<double>(regge.betti1),
                                 static_cast<double>(regge.betti2)})},
      })},
      {"circulation", Json::object({
          {"gradient_share", circ.gradient_flow_share},
          {"curl_share", circ.curl_flow_share},
          {"harmonic_share", circ.harmonic_flow_share},
          {"potential_power", circ.potential_power},
          {"topological_power", circ.topological_power},
          {"hodge_orthogonality_err", circ.hodge_orthogonality_err},
          {"schnakenberg_sigma", circ.schnakenberg_sigma},
          {"tur_sigma_lower_bound", circ.tur_sigma_lower_bound},
          {"spin_foam_action", circ.spin_foam_action},
          {"gauge_invariance_error", circ.gauge_invariance_error},
      })},
      {"urban_observer_sheaf", Json::object({
          {"dim_h0", static_cast<double>(obs.dim_h0_shared_dominance)},
          {"dim_h1", static_cast<double>(obs.dim_h1_preference_frustration)},
          {"robinson_radius", obs.robinson_terrain_radius},
          {"unified_dominance", obs.unified_dominance_exists},
      })},
      {"higher_gauge_braid", Json::object({
          {"peiffer_valid", pf.valid_crossed_module},
          {"tl3_relation_error", br.tl_relation_error},
          {"yang_baxter_error", br.yang_baxter_error},
          {"topological_entropy", br.topological_entropy},
          {"kauffman_trace", br.word_trace},
          {"physical_mixing_efficiency", mix.physical_mixing_efficiency},
          {"chaotic_mixing", mix.pseudo_anosov_chaotic_mixing},
      })},
  });
}

// ============================================================================
// Op 5: Urban Laplacian RG, Multiscale Theil Mixing & McKean Fluid Pinning
// ============================================================================
inline Json op_urban_rg_fluid(const Json& req) {
  using namespace urban::renormalization;
  const double bridge = std::clamp(detail::num_or(req, "inter_bridge", 0.25), 0.02, 4.0);
  const double mckean_a = std::clamp(detail::num_or(req, "mckean_a", 0.25), 0.05, 0.45);
  const double mckean_d = std::clamp(detail::num_or(req, "mckean_d", 0.50), 0.05, 3.0);
  const double lwr_vmax = std::clamp(detail::num_or(req, "lwr_vmax", 1.1), 0.2, 3.0);
  const double lwr_diff = std::clamp(detail::num_or(req, "lwr_diff", 0.04), 0.005, 0.25);

  const std::vector<std::vector<double>> adj = {
      {0, 4, 4, bridge, 0, 0},
      {4, 0, 4, 0, 0, 0},
      {4, 4, 0, 0, 0, 0},
      {bridge, 0, 0, 0, 4, 4},
      {0, 0, 0, 4, 0, 4},
      {0, 0, 0, 4, 4, 0},
  };
  const std::vector<std::vector<double>> uses = {
      {40, 10, 5}, {35, 12, 8}, {38, 11, 6},
      {6, 15, 39}, {8, 18, 34}, {5, 14, 41},
  };
  const auto urg = analyze_urban_lrg(adj, uses, 2);

  std::vector<double> taus, entropies, heats;
  for (const auto& pt : urg.lrg.flow) {
    taus.push_back(pt.tau);
    entropies.push_back(pt.spectral_entropy);
    heats.push_back(pt.specific_heat);
  }

  std::vector<double> rho0(24, 0.2);
  rho0[4] = 0.85; rho0[5] = 0.80; rho0[16] = 0.82; rho0[17] = 0.78;
  const auto fl = solve_urban_lwr_fluid(rho0, lwr_vmax, 1.0, lwr_diff, 1.0, 0.1, 45);
  const auto mk = simulate_mckean_pinning(24, mckean_d, mckean_a, 6, 0.02, 500);

  // Pinning phase sweep across coupling d in [0.2, 1.8]
  std::vector<double> sweep_d, sweep_vel;
  for (int i = 0; i <= 8; ++i) {
    const double d_val = 0.2 + 0.2 * i;
    const auto r = simulate_mckean_pinning(24, d_val, mckean_a, 6, 0.02, 300);
    sweep_d.push_back(d_val);
    sweep_vel.push_back(r.front_velocity);
  }

  return Json::object({
      {"op", "urban-rg-fluid"},
      {"lrg", Json::object({
          {"characteristic_tau", urg.lrg.characteristic_tau},
          {"max_specific_heat", urg.lrg.max_specific_heat},
          {"scale_invariance_index", urg.lrg.scale_invariance_index},
          {"n_mesoscale_supernodes", urg.n_mesoscale_supernodes},
          {"tau_grid", taus},
          {"spectral_entropy", entropies},
          {"specific_heat", heats},
      })},
      {"multiscale_mixing", Json::object({
          {"total_M", urg.mixing.total_mixing_M},
          {"between_M", urg.mixing.between_supernode_M},
          {"within_M", urg.mixing.within_supernode_M},
          {"conservation_residual", urg.mixing.conservation_residual},
          {"mesoscale_share", urg.mixing.mesoscale_share},
      })},
      {"lwr_fluid", Json::object({
          {"initial_mass", fl.initial_mass},
          {"final_mass", fl.final_mass},
          {"mass_conservation_error", fl.mass_conservation_error},
          {"peak_density", fl.peak_density},
          {"local_centers_count", fl.local_centers_count},
          {"final_density", fl.final_density},
      })},
      {"mckean_pinning", Json::object({
          {"threshold_a", mk.threshold_a},
          {"coupling_d", mk.coupling_d},
          {"exact_critical_d", mk.exact_critical_d},
          {"theoretically_pinned", mk.theoretically_pinned},
          {"numerically_pinned", mk.numerically_pinned},
          {"front_velocity", mk.front_velocity},
          {"initial_active", static_cast<double>(mk.initial_active_holdings)},
          {"final_active", static_cast<double>(mk.final_active_holdings)},
          {"sweep_d", sweep_d},
          {"sweep_velocity", sweep_vel},
      })},
  });
}

// ============================================================================
// Op 6: Open-Quantum Lindblad City, Exceptional Points, Floquet & 4-Formalism Lift
// ============================================================================
inline Json op_quantum_city(const Json& req) {
  using namespace urban::quantum_relational;
  const double pol_b = std::clamp(detail::num_or(req, "policy_b_strength", 0.4), 0.0, 2.0);
  const double deph = std::clamp(detail::num_or(req, "dephasing_gamma", 0.35), 0.0, 2.0);
  const double ep_gamma = std::clamp(detail::num_or(req, "ep_gamma", 1.0), 0.2, 4.0);
  const double flq_asym = std::clamp(detail::num_or(req, "floquet_asym", 0.7), 0.0, 1.5);

  const CMat rho0 = {{Complex(0.5, 0.0), Complex(0.5, 0.0)}, {Complex(0.5, 0.0), Complex(0.5, 0.0)}};
  const CMat H_A = {{Complex(0.5, 0.0), Complex(0.0, 0.0)}, {Complex(0.0, 0.0), Complex(-0.5, 0.0)}};
  const CMat H_B = {{Complex(0.0, 0.0), Complex(pol_b, 0.0)}, {Complex(pol_b, 0.0), Complex(0.0, 0.0)}};
  const CMat L_deph = {{Complex(1.0, 0.0), Complex(0.0, 0.0)}, {Complex(0.0, 0.0), Complex(-1.0, 0.0)}};
  const auto oq = simulate_lindblad_city(rho0, H_A, H_B, {L_deph}, {deph}, 0.02, 100);
  const auto ep = audit_liouvillian_ep(ep_gamma, 1e-2, 1e-8);

  // Sample decoherence trajectory for chart
  std::vector<double> t_pts, pur_curve, coh_curve;
  for (int k = 0; k <= 10; ++k) {
    const std::size_t st = static_cast<std::size_t>(k * 12);
    const auto snap = simulate_lindblad_city(rho0, H_A, H_B, {L_deph}, {deph}, 0.02, st);
    t_pts.push_back(0.02 * static_cast<double>(st));
    pur_curve.push_back(snap.final_purity);
    coh_curve.push_back(snap.final_l1_coherence);
  }

  // Floquet cyclic diurnal monodromy
  const ploke::sheaf_gauge::DenseMat Q_m = {{-0.6, 0.6}, {0.1, -0.1}};
  const ploke::sheaf_gauge::DenseMat Q_e = {{-0.1, 0.1}, {flq_asym, -flq_asym}};
  const auto flq = urban::event_field::audit_cyclic_urban_dynamics({Q_m, Q_e}, {1.0, 1.0});

  // Full 4-formalism city compilation
  urban::spin_foam::StreetSpinFoam plaza;
  plaza.junctions = {"A", "B", "C"};
  plaza.segments = {{0, 1, 120, 40, 0.6, 0.4, 1}, {1, 2, 120, 40, 0.5, 0.6, 1}, {2, 0, 120, 40, 0.7, 0.5, 1}};
  plaza.blocks = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};
  const auto circ = urban::spin_foam::audit_street_circulation(plaza);
  const auto urg = urban::renormalization::analyze_urban_lrg(
      {{0, 4, 4, 0.2, 0, 0}, {4, 0, 4, 0, 0, 0}, {4, 4, 0, 0, 0, 0},
       {0.2, 0, 0, 0, 4, 4}, {0, 0, 0, 4, 0, 4}, {0, 0, 0, 4, 4, 0}},
      {{40, 10, 5}, {35, 12, 8}, {38, 11, 6}, {6, 15, 39}, {8, 18, 34}, {5, 14, 41}}, 2);
  const auto comp = compile_city_to_four_formalisms("noetarium_living_city", circ, urg, oq, ep);

  return Json::object({
      {"op", "quantum-city"},
      {"lindblad", Json::object({
          {"trace_drift", oq.trace_drift},
          {"hermiticity_drift", oq.hermiticity_drift},
          {"initial_purity", oq.initial_purity},
          {"final_purity", oq.final_purity},
          {"initial_l1_coherence", oq.initial_l1_coherence},
          {"final_l1_coherence", oq.final_l1_coherence},
          {"policy_commutator_norm", oq.policy_commutator_norm},
          {"t_grid", t_pts},
          {"purity_curve", pur_curve},
          {"coherence_curve", coh_curve},
      })},
      {"exceptional_point", Json::object({
          {"puiseux_slope", ep.puiseux_slope},
          {"diabolic_slope", ep.diabolic_slope},
          {"gap_eps1", ep.gap_at_eps1},
          {"gap_eps2", ep.gap_at_eps2},
          {"ep_proximity", ep.ep_proximity_index},
      })},
      {"floquet_monodromy", Json::object({
          {"magnus_order_curvature", flq.magnus_order_curvature},
          {"cycle_chirality_asymmetry", flq.cycle_chirality_asymmetry},
          {"monodromy_trace", flq.monodromy_trace},
      })},
      {"four_formalism_city", Json::object({
          {"chomsky_rank", comp.chomsky.rank},
          {"chomsky_tier", comp.chomsky.tier_label},
          {"field_to_lang_fidelity", comp.field_to_lang_fidelity},
          {"hub_amplification_via_lang", comp.hub_amplification_via_lang},
          {"mcf_max_decode_error", comp.mcf_max_decode_error},
          {"mcf_dynamic_sound_of_17", comp.mcf_dynamic_sound_drivers},
          {"mcf_17_fibers", std::vector<double>(comp.mcf_state.fibers.begin(), comp.mcf_state.fibers.end())},
      })},
  });
}

// ============================================================================
// Op 7: Weighted Dowker Duality, 4-Way Obstructions, Multiplex & Mori-Zwanzig
// ============================================================================
inline Json op_dowker_multiplex(const Json& req) {
  const double base_w = std::max(1.0, detail::num_or(req, "base_weight", 2.0));
  const double trade_d = std::clamp(detail::num_or(req, "trade_delta", 0.75), 0.05, base_w - 0.1);
  const double mem_gamma = std::clamp(detail::num_or(req, "memory_gamma", 1.5), 0.0, 4.0);
  const double mem_tau = std::clamp(detail::num_or(req, "memory_tau", 0.8), 0.1, 3.0);
  const double fast_dt = std::clamp(detail::num_or(req, "fast_shock_dt", 0.5), 0.1, 5.0);

  const ploke::dowker_multiplex::DenseMat ring_rel = {
      {1, 0, 0, 1}, {1, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 1, 1},
  };
  const auto dd = ploke::dowker_multiplex::audit_dowker_duality(ring_rel, 0.5);
  const auto obs = ploke::dowker_multiplex::audit_fourway_dowker_obstruction(base_w, trade_d);

  const ploke::dowker_multiplex::DenseMat L1 = {{0,1,0,1},{1,0,1,0},{0,1,0,1},{1,0,1,0}};
  const ploke::dowker_multiplex::DenseMat L2 = {{0,1,1,1},{1,0,0,0},{1,0,0,0},{1,0,0,0}};
  const std::vector<double> dx_grid = {0.05, 0.15, 0.30, 0.50, 0.80, 1.20, 2.00, 3.50};
  const auto mpx = ploke::dowker_multiplex::audit_multiplex_supra_laplacian({L1, L2}, dx_grid);

  const auto ent = klimax::horizon_entrenchment::audit_generative_entrenchment(
      {{100.0, 1.0}, {40.0, 1.0}, {10.0, 1.0}, {1.0, 1.0}}, {{0, 1}, {1, 2}, {2, 3}}, fast_dt, 25.0);
  std::vector<double> pulse(36, 0.0);
  for (std::size_t i = 0; i < 10; ++i) pulse[i] = 1.0;
  const auto mz = klimax::horizon_entrenchment::simulate_mori_zwanzig_memory(0.0, 0.2, mem_gamma, mem_tau, pulse, 0.05);

  return Json::object({
      {"op", "dowker-multiplex"},
      {"dowker_duality", Json::object({
          {"row_betti0", static_cast<double>(dd.row_betti0)},
          {"row_betti1", static_cast<double>(dd.row_betti1)},
          {"col_betti0", static_cast<double>(dd.col_betti0)},
          {"col_betti1", static_cast<double>(dd.col_betti1)},
          {"duality_holds", dd.betti0_duality_holds && dd.betti1_duality_holds},
      })},
      {"fourway_obstruction", Json::object({
          {"max_pairwise_marginal_diff", obs.max_pairwise_marginal_diff},
          {"joint_l1_separation", obs.joint_l1_separation},
          {"witness_recovery_err", obs.witness_triangle_recovery_err},
          {"obstruction_witnessed", obs.obstruction_witnessed},
      })},
      {"multiplex_transition", Json::object({
          {"fused_average_fiedler", mpx.fused_average_fiedler},
          {"critical_dx_upper_bound", mpx.critical_dx_upper_bound},
          {"estimated_critical_dx", mpx.estimated_critical_dx},
          {"dx_grid", mpx.dx_grid},
          {"lambda2_curve", mpx.lambda2_curve},
      })},
      {"horizon_entrenchment", Json::object({
          {"entrenchment_costs", ent.entrenchment_cost},
          {"fast_persistence", ent.fast_shock_persistence},
          {"slow_persistence", ent.slow_shock_persistence},
          {"upstream_strictly_more_entrenched", ent.upstream_strictly_more_entrenched},
      })},
      {"mori_zwanzig", Json::object({
          {"max_memory_projection_error", mz.max_memory_projection_error},
          {"integrated_memory_weight", mz.integrated_memory_weight},
          {"nonmarkov_trajectory", mz.nonmarkov_trajectory},
          {"markov_trajectory", mz.markov_trajectory},
      })},
  });
}

// ============================================================================
// Op 8: Power Mediation, Care-Labor, Circulatory Alignment & Urban Metabolism
// ============================================================================
inline Json op_power_metabolism(const Json& req) {
  const double care_labor = std::max(0.0, detail::num_or(req, "care_labor", 50.0));
  const double care_transfer = std::max(0.0, detail::num_or(req, "care_transfer", 18.0));
  const double extract_rate = std::clamp(detail::num_or(req, "extract_rate", 0.25), 0.05, 0.55);
  const double sponge_buf = std::clamp(detail::num_or(req, "sponge_buffer", 4.0), 0.0, 10.0);
  const double canopy_w = std::clamp(detail::num_or(req, "canopy_strength", 1.0), 0.2, 3.0);
  const double blue_w = std::clamp(detail::num_or(req, "blue_strength", 1.0), 0.2, 3.0);

  const auto pm = economics::power_mediation::audit_power_mediation(
      4, {{0, 1}, {1, 2}, {1, 3}}, {10.0, 8.0, 2.0, 1.0}, {10.0, 10.0, 10.0, 10.0});
  const auto care = economics::power_mediation::audit_care_labor_economy(150.0, 100.0, care_labor, 1.0, care_transfer, 25.0);
  const auto al = economics::power_mediation::audit_circulatory_vs_scalar_alignment(10.0, extract_rate, 0.12, 2.0, 25);

  const std::vector<double> storm(20, 3.0);
  const auto w_gray = urban::metabolic_criticality::simulate_urban_water_soc(4, 4.0, 0.0, storm, 70.0, 52.0);
  const auto w_spg = urban::metabolic_criticality::simulate_urban_water_soc(4, 4.0, sponge_buf, storm, 70.0, 52.0);
  const auto cun = urban::metabolic_criticality::audit_climate_urban_nature_multiplex(canopy_w, blue_w);
  const auto sc = urban::metabolic_criticality::audit_cyclic_urban_scaffold({7.5, 7.5, 7.5}, 0.5);

  return Json::object({
      {"op", "power-metabolism"},
      {"power_care", Json::object({
          {"is_valid_poset", pm.is_valid_strict_poset},
          {"primary_chokepoint", static_cast<double>(pm.primary_chokepoint)},
          {"max_leverage_asymmetry", pm.max_leverage_asymmetry},
          {"care_omission_inflation", care.omission_inflation_factor},
          {"measured_return_ratio", care.measured_market_return_ratio},
          {"true_reproductive_ratio", care.true_reproductive_return_ratio},
          {"hidden_care_floor_breach", care.hidden_care_floor_breach},
      })},
      {"circulatory_alignment", Json::object({
          {"scalar_stocks", al.scalar_proxy_final_stocks},
          {"circulatory_stocks", al.circulatory_final_stocks},
          {"scalar_min_stock", al.scalar_min_node_stock},
          {"circulatory_min_stock", al.circulatory_min_node_stock},
          {"scalar_collapse", al.scalar_causes_peripheral_collapse},
          {"circulatory_preserved", al.circulatory_preserves_all_nodes},
      })},
      {"urban_water_soc", Json::object({
          {"gray_overflow", w_gray.total_overflow_volume},
          {"sponge_overflow", w_spg.total_overflow_volume},
          {"sponge_avalanches", static_cast<double>(w_spg.total_avalanches)},
          {"who_supply_lpd", w_spg.who_min_capita_supply_lpd},
          {"who_floor_upheld", w_spg.who_survival_floor_upheld},
      })},
      {"climate_urban_nature", Json::object({
          {"dx_grid", cun.multiplex.dx_grid},
          {"lambda2_curve", cun.multiplex.lambda2_curve},
          {"fused_fiedler", cun.fused_fiedler_at_high_dx},
          {"resilience_gain_ratio", cun.resilience_gain_ratio},
          {"scaffold_entropy_bits", sc.temporal_utilization_entropy_bits},
          {"scaffold_normalized", sc.normalized_utilization},
          {"scaffold_zero_displacement", sc.zero_displacement_feasible},
      })},
  });
}

// ============================================================================
// Op 9: Discrete Ricci Curvature, Financial Bottlenecks & Topological Defects
// ============================================================================
inline Json op_ricci_curvature_defects(const Json& req) {
  using namespace ploke::discrete_ricci;
  const double bridge_weight = std::clamp(detail::num_or(req, "bridge_weight", 1.0), 0.25, 3.0);
  const double lazy_alpha = std::clamp(detail::num_or(req, "lazy_alpha", 0.0), 0.0, 0.75);
  const int n_clearing_triangles = std::clamp(detail::int_or(req, "clearing_triangles", 2), 0, 4);
  const int flow_iters = std::clamp(detail::int_or(req, "flow_iters", 12), 2, 24);
  const bool nematic = detail::bool_or(req, "nematic", false);

  // Build barbell interbank/exposure complex: two K4 cliques joined by one bridge edge (3, 4)
  WeightedComplex2D interbank;
  interbank.graph.n_vertices = 8;
  for (std::size_t i = 0; i < 4; ++i)
    for (std::size_t j = i + 1; j < 4; ++j)
      interbank.graph.edges.push_back({i, j, 1.0});
  for (std::size_t i = 4; i < 8; ++i)
    for (std::size_t j = i + 1; j < 8; ++j)
      interbank.graph.edges.push_back({i, j, 1.0});
  const std::size_t bridge_idx = interbank.graph.edges.size();
  interbank.graph.edges.push_back({3, 4, bridge_weight});

  // Up to 4 triangular clearing-house 2-faces across both cliques
  const std::vector<std::vector<std::size_t>> cand_faces = {
      {0, 1, 3}, {0, 2, 4}, {6, 7, 9}, {6, 8, 10}
  };
  for (int f = 0; f < n_clearing_triangles; ++f) {
    interbank.faces.push_back({cand_faces[static_cast<std::size_t>(f)], 1.0});
  }

  const auto orc = ollivier_ricci(interbank.graph, lazy_alpha, 0.0);
  const auto fr_g = forman_ricci_graph(interbank.graph);
  const auto fr_2 = forman_ricci_2complex(interbank);
  const auto flow = run_ricci_flow(interbank.graph, static_cast<std::size_t>(flow_iters), 0.25, 0.5, true);

  // Also check exact analytical K4 (kappa = 2/3) and 3-star bridge (kappa = -2/3)
  WeightedGraph k4;
  k4.n_vertices = 4;
  for (std::size_t i = 0; i < 4; ++i)
    for (std::size_t j = i + 1; j < 4; ++j)
      k4.edges.push_back({i, j, 1.0});
  const auto orc_k4 = ollivier_ricci(k4, 0.0, 0.0);

  WeightedGraph star_bridge;
  star_bridge.n_vertices = 6;
  star_bridge.edges = {{0, 1, 1.0}, {0, 2, 1.0}, {3, 4, 1.0}, {3, 5, 1.0}, {0, 3, 1.0}};
  const auto orc_sb = ollivier_ricci(star_bridge, 0.0, 0.0);

  // Periodic 12x12 soft-matter topological value-vortex / nematic disclination dipole
  const std::size_t L = 12;
  std::vector<double> field(L * L, 0.0);
  const double scale = nematic ? 0.5 : 1.0;
  for (std::size_t y = 0; y < L; ++y) {
    for (std::size_t x = 0; x < L; ++x) {
      field[y * L + x] = scale * (
          std::atan2(static_cast<double>(y) - 5.5, static_cast<double>(x) - 3.5) -
          std::atan2(static_cast<double>(y) - 5.5, static_cast<double>(x) - 8.5));
    }
  }
  const auto def_rep = analyze_periodic_defects(L, L, field, nematic);

  Json::Array flow_iters_arr, flow_gap_arr, flow_bridge_w_arr, flow_clique_w_arr;
  for (const auto& st : flow.history) {
    flow_iters_arr.push_back(static_cast<double>(st.iteration));
    flow_gap_arr.push_back(st.weight_gap_ratio);
    flow_bridge_w_arr.push_back(st.edge_weights[bridge_idx]);
    flow_clique_w_arr.push_back(st.edge_weights[0]);
  }

  return Json::object({
      {"op", "ricci-curvature-defects"},
      {"interbank_curvature", Json::object({
          {"bridge_ollivier_ricci", orc.edge_curvatures[bridge_idx]},
          {"clique_ollivier_ricci", orc.edge_curvatures[0]},
          {"mean_ollivier_ricci", orc.mean_curvature},
          {"max_duality_gap", orc.max_duality_gap},
          {"mean_forman_graph", fr_g.mean_curvature},
          {"mean_forman_2complex", fr_2.mean_curvature},
          {"clearing_triangle_gain", fr_2.mean_curvature - fr_g.mean_curvature},
          {"k4_exact_orc", orc_k4.edge_curvatures[0]},
          {"star_bridge_exact_orc", orc_sb.edge_curvatures[4]},
      })},
      {"ricci_flow", Json::object({
          {"iterations", Json(std::move(flow_iters_arr))},
          {"weight_gap_curve", Json(std::move(flow_gap_arr))},
          {"bridge_weight_curve", Json(std::move(flow_bridge_w_arr))},
          {"clique_weight_curve", Json(std::move(flow_clique_w_arr))},
          {"final_gap_ratio", flow.history.back().weight_gap_ratio},
          {"bottleneck_count", static_cast<double>(flow.bottleneck_edges.size())},
      })},
      {"topological_defects", Json::object({
          {"nematic", nematic},
          {"positive_count", static_cast<double>(def_rep.positive_count)},
          {"negative_count", static_cast<double>(def_rep.negative_count)},
          {"total_charge", def_rep.total_charge},
          {"coulomb_energy", def_rep.coulomb_energy},
          {"poincare_hopf_conserved", def_rep.charge_conserved},
      })},
  });
}

// ============================================================================
// Op 10: Sinkhorn Spatial Commuting, Kantorovich Rents & Open-Game Supply Chain
// ============================================================================
inline Json op_optimal_transport_games(const Json& req) {
  using namespace economics::optimal_transport_spatial;
  const double eps = std::clamp(detail::num_or(req, "sinkhorn_eps", 0.04), 0.01, 0.40);
  const double rail_cut = std::clamp(detail::num_or(req, "rail_cost_cut", 0.8), 0.0, 1.2);
  const double demand_a = std::clamp(detail::num_or(req, "demand_intercept", 15.0), 10.0, 24.0);
  const double marg_c = std::clamp(detail::num_or(req, "marginal_cost", 3.0), 1.0, 6.0);
  const double reg_delta = std::clamp(detail::num_or(req, "reg_perturbation", 0.20), 0.0, 1.0);

  const std::vector<double> residents = {0.40, 0.35, 0.25};
  const std::vector<double> jobs = {0.75, 0.15, 0.10};
  const std::vector<std::vector<double>> cost_before = {
      {0.1, 0.5, 1.2},
      {0.6, 0.1, 0.7},
      {1.5, 0.8, 0.1}
  };
  std::vector<std::vector<double>> cost_after = cost_before;
  cost_after[2][0] = std::max(0.15, 1.5 - rail_cut);
  cost_after[1][0] = std::max(0.15, 0.6 - 0.35 * rail_cut);

  const auto cmp = evaluate_transit_upgrade(residents, jobs, cost_before, cost_after, eps);
  const double s_self = klimax::optimal_transport::sinkhorn_divergence(
      residents, residents, cost_before, cost_before, cost_before, 0.1);
  const double s_diff = klimax::optimal_transport::sinkhorn_divergence(
      residents, jobs, cost_before, cost_before, cost_before, 0.1);

  const std::vector<double> w_grid = {4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0};
  const std::vector<double> m_grid = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  const auto sc = solve_supply_chain_open_game(demand_a, 1.0, marg_c, w_grid, m_grid, reg_delta);

  return Json::object({
      {"op", "optimal-transport-games"},
      {"spatial_commuting", Json::object({
          {"baseline_cost", cmp.baseline.total_commuting_cost},
          {"upgraded_cost", cmp.upgraded.total_commuting_cost},
          {"cost_reduction", cmp.commuting_cost_reduction},
          {"duality_gap", cmp.baseline.duality_gap},
          {"max_marginal_error", cmp.baseline.max_marginal_error},
          {"baseline_rents", cmp.baseline.residential_rents},
          {"upgraded_rents", cmp.upgraded.residential_rents},
          {"baseline_wages", cmp.baseline.workplace_wages},
          {"flow_l1_reallocation", cmp.flow_l1_reallocation},
          {"sinkhorn_self_div", s_self},
          {"sinkhorn_cross_div", s_diff},
      })},
      {"open_game_supply_chain", Json::object({
          {"integrated_price", sc.integrated_optimal_price},
          {"integrated_profit", sc.integrated_total_profit},
          {"nash_wholesale", sc.nash_wholesale_price},
          {"nash_retail_price", sc.nash_retail_price},
          {"nash_quantity", sc.nash_quantity},
          {"nash_total_profit", sc.nash_total_profit},
          {"double_marginalization_loss", sc.double_marginalization_loss},
          {"perturbed_max_regret", sc.perturbed_max_regret},
          {"lipschitz_bound_2delta", 2.0 * reg_delta},
          {"lipschitz_verified", sc.lipschitz_bound_verified},
      })},
  });
}

// ============================================================================
// Op 11: Urban Spatial Mean-Field Games, Maas W2 Flow & Street Disclinations
// ============================================================================
inline Json op_urban_spatial_mfg(const Json& req) {
  using namespace urban::spatial_mfg;
  const double gamma_agg = std::clamp(detail::num_or(req, "gamma_agg", -0.35), -0.60, -0.05);
  const double gamma_cong = std::clamp(detail::num_or(req, "gamma_cong", 1.80), 0.20, 4.0);
  const double temp = std::clamp(detail::num_or(req, "temperature", 0.22), 0.10, 0.80);

  const std::vector<double> init_pop = {0.2, 0.2, 0.2, 0.2, 0.2};
  const std::vector<double> pot = {0.35, 0.15, 0.0, 0.15, 0.35};
  const std::vector<std::vector<double>> travel = {
      {0.0, 0.15, 0.35, 0.60, 0.90},
      {0.15, 0.0, 0.15, 0.35, 0.60},
      {0.35, 0.15, 0.0, 0.15, 0.35},
      {0.60, 0.35, 0.15, 0.0, 0.15},
      {0.90, 0.60, 0.35, 0.15, 0.0}
  };
  const auto city = analyze_urban_city_formation(init_pop, pot, travel, gamma_agg, gamma_cong, temp, 10);

  // Explicit Maas W2 free-energy trajectory for plotting
  std::vector<std::vector<double>> K(5, std::vector<double>(5, 0.0));
  std::vector<std::vector<double>> W(5, std::vector<double>(5, 0.0));
  for (std::size_t i = 0; i < 5; ++i) {
    K[i][i] = gamma_cong;
    for (std::size_t j = 0; j < 5; ++j)
      if (i != j) W[i][j] = 1.0 / (0.2 + travel[i][j]);
  }
  const auto w2 = klimax::optimal_transport::discrete_wasserstein_flow(init_pop, pot, K, W, temp, 0.015, 200);
  Json::Array fe_steps, fe_vals;
  for (std::size_t i = 0; i < w2.trajectory.size(); i += 10) {
    fe_steps.push_back(static_cast<double>(w2.trajectory[i].step));
    fe_vals.push_back(w2.trajectory[i].free_energy);
  }

  // Nematic street orientation disclinations (+/- 1/2)
  const std::size_t L = 12;
  std::vector<double> directors(L * L, 0.0);
  for (std::size_t y = 0; y < L; ++y) {
    for (std::size_t x = 0; x < L; ++x) {
      directors[y * L + x] = 0.5 * (
          std::atan2(static_cast<double>(y) - 5.5, static_cast<double>(x) - 3.5) -
          std::atan2(static_cast<double>(y) - 5.5, static_cast<double>(x) - 8.5));
    }
  }
  const auto drep = diagnose_urban_orientation_defects(L, L, directors);

  return Json::object({
      {"op", "urban-spatial-mfg"},
      {"city_formation", Json::object({
          {"monocentric_density", city.monocentric_density},
          {"polycentric_density", city.polycentric_density},
          {"monocentric_hhi", city.monocentric_hhi},
          {"polycentric_hhi", city.polycentric_hhi},
          {"monocentric_entropy", city.monocentric_entropy},
          {"polycentric_entropy", city.polycentric_entropy},
          {"phase_separation_verified", city.phase_separation_verified},
      })},
      {"maas_w2_flow", Json::object({
          {"steps", Json(std::move(fe_steps))},
          {"free_energy_curve", Json(std::move(fe_vals))},
          {"free_energy_drop", city.free_energy_drop},
          {"max_mass_drift", w2.max_mass_drift},
          {"strictly_monotone", w2.strictly_monotone},
      })},
      {"street_disclinations", Json::object({
          {"plus_half_count", static_cast<double>(drep.plus_half_defects)},
          {"minus_half_count", static_cast<double>(drep.minus_half_defects)},
          {"net_charge", drep.net_topological_charge},
          {"poincare_hopf_exact", drep.poincare_hopf_exact},
      })},
  });
}

// ============================================================================
// Op 12: Keldysh FDT, Uhlmann Fidelity, Open Petri Civic & Trajectory Justice
// ============================================================================
inline Json op_keldysh_bitemporal_civic(const Json& req) {
  const double t_spec = std::clamp(detail::num_or(req, "temp_speculative", 4.5), 0.5, 8.0);
  const double t_fund = std::clamp(detail::num_or(req, "temp_fundamental", 1.0), 0.5, 8.0);
  const double omega0 = std::clamp(detail::num_or(req, "omega0", 2.0), 0.5, 5.0);
  const double bloch_r = std::clamp(detail::num_or(req, "bloch_radius", 0.8), 0.0, 1.0);
  const double impulse = std::clamp(detail::num_or(req, "escape_impulse", 2.8), 0.0, 4.5);
  const int permits = std::clamp(detail::int_or(req, "initial_permits", 12), 2, 40);

  const auto mk = economics::financial_curvature::diagnose_market_keldysh_fdt(omega0, 0.3, t_spec, 0.3, t_fund);

  // Sample Keldysh spectral density A(w) and FDT violation across resonant frequency grid
  phainein::keldysh_gft::KeldyshTwoBathParams kp{omega0, 0.3, t_spec, 0.3, t_fund};
  Json::Array w_grid, a_curve, fdt_curve;
  for (int i = 0; i <= 24; ++i) {
    const double w = 0.25 + 0.20 * static_cast<double>(i);
    const auto pt = phainein::keldysh_gft::evaluate_keldysh_point(kp, w);
    w_grid.push_back(w);
    a_curve.push_back(pt.spectral_density);
    fdt_curve.push_back(pt.fdt_violation);
  }

  // Exact 2x2 Uhlmann-Jozsa fidelity & Bures metric between |0><0| and Bloch(0, 0, bloch_r)
  const auto rho0 = phainein::keldysh_gft::DensityMatrix2x2::from_bloch(0.0, 0.0, 1.0);
  const auto rho_r = phainein::keldysh_gft::DensityMatrix2x2::from_bloch(0.0, 0.0, bloch_r);
  const double uhl_fid = phainein::keldysh_gft::uhlmann_fidelity_2x2(rho0, rho_r);
  const double bures_d = phainein::keldysh_gft::bures_distance_2x2(rho0, rho_r);

  // Civic Open Petri Net permit pipeline + Bitemporal audit + Trajectory-Justice turn-taking
  const auto petri = urban::bitemporal_civic::simulate_civic_permit_pipeline(permits, {0, 0, 1, 0, 1, 0, 1});

  hermeneia::open_games::BitemporalEventComplex bte;
  bte.add_event({1, 0.0, 10.0, 0.0, 5.0, 0, 100.0, {}});
  bte.add_event({2, 0.0, 10.0, 5.0, 1e9, 0, 125.0, {1}});
  bte.add_event({3, 2.0, 10.0, 2.0, 1e9, 1, 50.0, {1}});
  const double rev_delta = bte.revision_delta(3.0, 3.0, 6.0);
  const auto bt_audit = bte.audit(3.0, 6.0);

  const std::vector<double> weights = {0.5, 0.3, 0.2};
  const auto balanced = urban::bitemporal_civic::build_balanced_turntaking_schedule(weights, 30);
  const std::vector<std::size_t> monopoly(30, 0);
  const auto tj_bal = urban::bitemporal_civic::audit_turntaking_trajectory_justice(balanced, weights);
  const auto tj_mon = urban::bitemporal_civic::audit_turntaking_trajectory_justice(monopoly, weights);
  const auto esc = urban::bitemporal_civic::evaluate_civic_basin_escape(impulse);

  return Json::object({
      {"op", "keldysh-bitemporal-civic"},
      {"keldysh_market", Json::object({
          {"spectral_sum_rule", mk.spectral_sum_rule},
          {"mean_fdt_violation", mk.mean_fdt_violation},
          {"heat_flux", mk.speculative_heat_flux},
          {"entropy_production", mk.market_entropy_production},
          {"efficient_equilibrium", mk.efficient_equilibrium},
          {"w_grid", Json(std::move(w_grid))},
          {"spectral_density_curve", Json(std::move(a_curve))},
          {"fdt_violation_curve", Json(std::move(fdt_curve))},
      })},
      {"uhlmann_bures", Json::object({
          {"fidelity", uhl_fid},
          {"bures_distance", bures_d},
          {"purity", rho_r.purity()},
          {"determinant", rho_r.determinant()},
      })},
      {"petri_bitemporal", Json::object({
          {"initial_invariant", static_cast<double>(petri.initial_token_invariant)},
          {"final_invariant", static_cast<double>(petri.final_token_invariant)},
          {"p_semiflow_exact", petri.p_semiflow_exact},
          {"revision_delta", rev_delta},
          {"causal_monotone", bt_audit.causal_monotone},
          {"net_value", bt_audit.net_value},
      })},
      {"trajectory_justice_basins", Json::object({
          {"balanced_jain", tj_bal.final_jain_fairness},
          {"monopoly_jain", tj_mon.final_jain_fairness},
          {"balanced_max_wait", static_cast<double>(tj_bal.max_starvation_wait)},
          {"monopoly_max_wait", static_cast<double>(tj_mon.max_starvation_wait)},
          {"balanced_envy", tj_bal.max_trajectory_envy},
          {"monopoly_envy", tj_mon.max_trajectory_envy},
          {"dead_escape_barrier", esc.dead_escape_barrier},
          {"dead_capture_fraction", esc.dead_capture_fraction},
          {"escaped_dead_attractor", esc.escaped_dead_attractor},
          {"plural_diversity", esc.plural_shannon_diversity},
      })},
  });
}

// ============================================================================
// Op 13: Tropical Product-Mix Auctions & EWL Quantum Market Cooperation
// ============================================================================
inline Json op_tropical_auctions_ewl(const Json& req) {
  using namespace economics::tropical_auctions;
  using namespace ploke::tropical_geometry;
  const double v0_a = std::clamp(detail::num_or(req, "b0_val_a", 10.0), 4.0, 20.0);
  const double v1_b = std::clamp(detail::num_or(req, "b1_val_b", 9.0), 4.0, 20.0);
  const double ent_frac = std::clamp(detail::num_or(req, "entanglement_frac", 1.0), 0.0, 1.0);
  const double reward_R = std::clamp(detail::num_or(req, "pd_reward", 3.0), 2.0, 4.5);

  const TropicalBidder b0{{{{0, 0}, 0.0}, {{1, 0}, v0_a}, {{0, 1}, 6.0}, {{1, 1}, v0_a + 2.0}}};
  const TropicalBidder b1{{{{0, 0}, 0.0}, {{1, 0}, 7.0},  {{0, 1}, v1_b}, {{1, 1}, v1_b + 2.0}}};
  const auto pm = audit_product_mix_auction({b0, b1}, {1, 1});

  const double gamma = ent_frac * 0.5 * hermeneia::causal_quantum_games::kPi;
  const auto ewl = audit_market_cooperation_ewl(reward_R, 5.0, 0.0, 1.0, gamma);

  // Sweep entanglement gamma from 0 to pi/2 for plotting (Q,Q) regret transition
  Json::Array g_grid, qq_payoffs, qq_regrets;
  for (int i = 0; i <= 10; ++i) {
    const double f = static_cast<double>(i) / 10.0;
    const auto a = audit_market_cooperation_ewl(reward_R, 5.0, 0.0, 1.0, f * 0.5 * hermeneia::causal_quantum_games::kPi);
    g_grid.push_back(f);
    qq_payoffs.push_back(a.quantum_miracle_payoff);
    qq_regrets.push_back(a.quantum_nash_regret);
  }

  return Json::object({
      {"op", "tropical-auctions-ewl"},
      {"product_mix", Json::object({
          {"substitutes_unimodular", pm.substitutes_unimodular},
          {"non_unimodular_detected", pm.non_unimodular_detected},
          {"market_cleared", pm.market_cleared},
          {"clearing_prices", pm.clearing_prices},
          {"walrasian_welfare", pm.walrasian_welfare},
          {"dual_lyapunov_value", pm.dual_lyapunov_value},
          {"excess_demand_l1", pm.excess_demand_l1},
      })},
      {"ewl_cooperation", Json::object({
          {"classical_dd_payoff", ewl.classical_defection_payoff},
          {"quantum_qq_payoff", ewl.quantum_miracle_payoff},
          {"pareto_gain", ewl.pareto_efficiency_gain},
          {"quantum_nash_regret", ewl.quantum_nash_regret},
          {"unitarity_drift", ewl.unitarity_drift},
          {"dilemma_resolved", ewl.dilemma_resolved},
          {"gamma_frac_grid", Json(std::move(g_grid))},
          {"qq_payoff_curve", Json(std::move(qq_payoffs))},
          {"qq_regret_curve", Json(std::move(qq_regrets))},
      })},
  });
}

// ============================================================================
// Op 14: GENERIC Macro-Thermal Cycles, PHS Passivity & Financial Persistence
// ============================================================================
inline Json op_metriplectic_macro_phs(const Json& req) {
  using namespace economics::metriplectic_macro;
  const double gamma_dep = std::clamp(detail::num_or(req, "depreciation_gamma", 0.45), 0.05, 1.2);
  const double stim = std::clamp(detail::num_or(req, "fiscal_stimulus", 0.80), 0.1, 2.0);
  const double stiff = std::clamp(detail::num_or(req, "capital_stiffness", 1.50), 0.5, 3.0);
  const double panic_c = std::clamp(detail::num_or(req, "panic_compression", 0.45), 0.20, 0.95);

  const auto mac = simulate_generic_macro_phs(gamma_dep, stim, stiff, 160);
  const auto cr = diagnose_correlation_persistence_crash(1.0, panic_c);

  Json::Array t_arr, q_arr, s_arr;
  for (std::size_t i = 0; i < mac.capital_curve.size(); i += 8) {
    t_arr.push_back(static_cast<double>(i) * 0.04);
    q_arr.push_back(mac.capital_curve[i]);
    s_arr.push_back(mac.entropy_curve[i]);
  }

  return Json::object({
      {"op", "metriplectic-macro-phs"},
      {"generic_macro", Json::object({
          {"degeneracy_exact", mac.degeneracy_exact},
          {"max_energy_drift", mac.max_energy_drift},
          {"total_entropy_produced", mac.total_entropy_produced},
          {"entropy_monotone", mac.entropy_monotone},
          {"time_grid", Json(std::move(t_arr))},
          {"capital_curve", Json(std::move(q_arr))},
          {"entropy_curve", Json(std::move(s_arr))},
      })},
      {"port_hamiltonian", Json::object({
          {"power_balance_residual", mac.phs_power_balance_residual},
          {"supplied_work", mac.phs_supplied_work},
          {"dissipated_energy", mac.phs_dissipated_energy},
          {"passive", mac.phs_passive},
      })},
      {"financial_persistence", Json::object({
          {"calm_h1_persistence", cr.calm_total_h1_persistence},
          {"panic_h1_persistence", cr.panic_total_h1_persistence},
          {"calm_betti1", static_cast<double>(cr.calm_persistent_betti1)},
          {"panic_betti1", static_cast<double>(cr.panic_persistent_betti1)},
          {"panic_fiedler", cr.panic_persistent_fiedler},
          {"crash_detected", cr.crash_synchronization_detected},
      })},
  });
}

// ============================================================================
// Op 15: Tropical Max-Plus Metro Timetable & Multi-Vector Urban PHS Grid
// ============================================================================
inline Json op_tropical_metro_energy(const Json& req) {
  using namespace urban::tropical_transit_phs;
  const double t01 = std::clamp(detail::num_or(req, "leg_01", 3.0), 1.0, 8.0);
  const double t12 = std::clamp(detail::num_or(req, "leg_12", 5.0), 1.0, 10.0);
  const double t20 = std::clamp(detail::num_or(req, "leg_20", 4.0), 1.0, 8.0);
  const double cut = std::clamp(detail::num_or(req, "upgrade_cut", 1.5), 0.0, 4.0);
  const double r_line = std::clamp(detail::num_or(req, "line_resistance", 0.25), 0.05, 1.0);
  const double solar = std::clamp(detail::num_or(req, "solar_drive", 1.0), 0.2, 2.5);

  const auto metro = analyze_metro_maxplus_timetable(t01, t12, t20, 2.0, cut);
  const auto grid = simulate_urban_energy_phs(r_line, 0.15, solar, 120);

  Json::Array e_steps, e_curve;
  for (std::size_t i = 0; i < grid.energy_curve.size(); i += 6) {
    e_steps.push_back(static_cast<double>(i) * 0.05);
    e_curve.push_back(grid.energy_curve[i]);
  }
  std::vector<double> crit_d;
  for (auto c : metro.critical_stations) crit_d.push_back(static_cast<double>(c));

  return Json::object({
      {"op", "tropical-metro-energy"},
      {"metro_timetable", Json::object({
          {"baseline_headway", metro.baseline_min_headway},
          {"upgraded_headway", metro.upgraded_min_headway},
          {"headway_savings", metro.headway_savings},
          {"eigen_residual", metro.eigen_residual_linf},
          {"synchronized_offsets", metro.synchronized_offsets},
          {"critical_stations", crit_d},
      })},
      {"urban_energy_phs", Json::object({
          {"initial_energy", grid.initial_stored_energy},
          {"final_energy", grid.final_stored_energy},
          {"renewable_work", grid.renewable_supplied_work},
          {"distribution_losses", grid.distribution_losses},
          {"power_balance_residual", grid.power_balance_residual},
          {"grid_passive", grid.grid_passive},
          {"time_grid", Json(std::move(e_steps))},
          {"energy_curve", Json(std::move(e_curve))},
      })},
  });
}

// ============================================================================
// Op 16: Persistent Hodge Urban Resilience & Pearl do-Calculus Policy Audit
// ============================================================================
inline Json op_persistent_urban_causal(const Json& req) {
  using namespace urban::persistent_urban_causal;
  const double dmg_stretch = std::clamp(detail::num_or(req, "damage_stretch", 1.85), 1.05, 3.0);
  const double true_lift = std::clamp(detail::num_or(req, "true_policy_lift", 0.10), 0.02, 0.25);
  const double p_dense = std::clamp(detail::num_or(req, "dense_treat_prob", 0.80), 0.10, 0.95);
  const double p_sparse = std::clamp(detail::num_or(req, "sparse_treat_prob", 0.20), 0.05, 0.90);

  const auto res = diagnose_urban_persistent_resilience(1.0, dmg_stretch);
  const auto cau = audit_urban_policy_causality(true_lift, p_dense, p_sparse);

  // Sweep scale t from 1.0 to 1.8 for Persistent 1-Hodge Laplacian beta_1(1.0, t) and Fiedler curve
  const double rt2 = std::sqrt(2.0);
  const std::vector<std::vector<double>> sq = {
      {0.0, 1.0, rt2, 1.0}, {1.0, 0.0, 1.0, rt2}, {rt2, 1.0, 0.0, 1.0}, {1.0, rt2, 1.0, 0.0}
  };
  Json::Array t_grid, b1_curve, fiedler_curve;
  for (int i = 0; i <= 8; ++i) {
    const double t = 1.0 + 0.1 * static_cast<double>(i);
    const auto h = ploke::persistent_hodge::persistent_hodge_laplacian_1(sq, 1.0, t);
    t_grid.push_back(t);
    b1_curve.push_back(static_cast<double>(h.persistent_betti_1));
    fiedler_curve.push_back(h.eigenvalues.empty() ? 0.0 : h.eigenvalues.front());
  }

  return Json::object({
      {"op", "persistent-urban-causal"},
      {"urban_persistence", Json::object({
          {"intact_h1_persistence", res.intact_h1_persistence},
          {"damaged_h1_persistence", res.damaged_h1_persistence},
          {"intact_betti1_open", static_cast<double>(res.intact_betti1_open)},
          {"intact_betti1_filled", static_cast<double>(res.intact_betti1_filled)},
          {"intact_filled_fiedler", res.intact_filled_fiedler},
          {"damaged_filled_fiedler", res.damaged_filled_fiedler},
          {"persistent_spectral_match", res.persistent_spectral_match},
          {"scale_t_grid", Json(std::move(t_grid))},
          {"betti1_curve", Json(std::move(b1_curve))},
          {"fiedler_curve", Json(std::move(fiedler_curve))},
      })},
      {"pearl_causal_te", Json::object({
          {"naive_obs_diff", cau.naive_observational_diff},
          {"pearl_do_ace", cau.pearl_do_ace},
          {"confounding_bias", cau.confounding_bias},
          {"simpsons_reversal", cau.simpsons_reversal_detected},
          {"te_fwd_bits", cau.te_upstream_to_downstream},
          {"te_bwd_bits", cau.te_downstream_to_upstream},
          {"causal_direction_ok", cau.causal_direction_identified},
      })},
  });
}

// ============================================================================
// Op 17: Active-Inference Markets & Amari Dually Flat Information Geometry
// ============================================================================
inline Json op_active_inference_markets(const Json& req) {
  const double prior0 = std::clamp(detail::num_or(req, "prior_bull", 0.60), 0.05, 0.95);
  const double lik0 = std::clamp(detail::num_or(req, "signal_lik_bull", 0.20), 0.05, 0.95);
  const double prec = std::clamp(detail::num_or(req, "sensor_precision", 0.92), 0.55, 0.99);

  const auto rep = economics::active_inference_markets::evaluate_active_inference_market(
      {prior0, 1.0 - prior0}, {lik0, 1.0 - lik0}, prec);
  const auto am3 = phainein::information_geometry::audit_amari_dually_flat({0.50, 0.30, 0.20}, {0.20, 0.35, 0.45});
  const double fr_orth = phainein::information_geometry::fisher_rao_distance({1.0, 0.0}, {0.0, 1.0});

  // Sweep sensor precision for Expected Free Energy vs Epistemic Information Gain curve
  Json::Array p_grid, g_curve, ig_curve;
  for (int i = 0; i <= 9; ++i) {
    const double pr = 0.50 + 0.05 * static_cast<double>(i);
    const auto efe = phainein::information_geometry::evaluate_expected_free_energy(
        {0.5, 0.5}, {{pr, 1.0 - pr}, {1.0 - pr, pr}}, {0.5, 0.5});
    p_grid.push_back(pr);
    g_curve.push_back(efe.expected_free_energy);
    ig_curve.push_back(efe.epistemic_info_gain);
  }

  return Json::object({
      {"op", "active-inference-markets"},
      {"amari_geometry", Json::object({
          {"duality_residual", am3.duality_residual},
          {"pythagorean_residual", am3.pythagorean_residual},
          {"fisher_rao_regime_dist", rep.fisher_rao_regime_distance},
          {"fisher_rao_orthogonal_pi", fr_orth},
      })},
      {"active_inference", Json::object({
          {"vfe_approx", rep.vfe_approx},
          {"vfe_exact_posterior", rep.vfe_exact_posterior},
          {"vfe_identity_residual", rep.vfe_identity_residual},
          {"epistemic_info_gain", rep.epistemic_policy_info_gain},
          {"epistemic_G", rep.epistemic_policy_G},
          {"blind_G", rep.blind_policy_G},
          {"epistemic_preferred", rep.epistemic_policy_preferred},
          {"precision_grid", Json(std::move(p_grid))},
          {"efe_G_curve", Json(std::move(g_curve))},
          {"info_gain_curve", Json(std::move(ig_curve))},
      })},
  });
}

// ============================================================================
// Op 18: Tensor-Network Credit Contagion & DARE Macro-Prudential Control
// ============================================================================
inline Json op_tensor_contagion_lqr(const Json& req) {
  const double bJ = std::clamp(detail::num_or(req, "coupling_J", 0.85), 0.10, 2.0);
  const double bh = std::clamp(detail::num_or(req, "field_h", 0.25), -1.0, 1.0);
  const double instab = std::clamp(detail::num_or(req, "instability_rate", 1.05), 0.90, 1.25);
  const double pen_R = std::clamp(detail::num_or(req, "policy_penalty_R", 0.50), 0.05, 3.0);

  const auto cc = economics::tensor_network_contagion::analyze_credit_contagion_chain(1.0, bJ, bh, 12);
  const auto is0 = ploke::tensor_networks::solve_1d_ising_transfer_matrix(1.0, bJ, 0.0, 12);
  const auto lqr = economics::tensor_network_contagion::solve_macro_prudential_lqr(instab, pen_R);

  Json::Array lqr_steps, lqr_norms;
  for (std::size_t i = 0; i < lqr.state_norm_curve.size(); i += 6) {
    lqr_steps.push_back(static_cast<double>(i));
    lqr_norms.push_back(lqr.state_norm_curve[i]);
  }

  return Json::object({
      {"op", "tensor-contagion-lqr"},
      {"tensor_contagion", Json::object({
          {"correlation_length_xi", cc.correlation_length_xi},
          {"zero_field_xi", is0.correlation_length_xi},
          {"zero_field_lambda_plus", is0.lambda_plus},
          {"zero_field_lambda_minus", is0.lambda_minus},
          {"default_magnetization", cc.default_magnetization},
          {"product_mps_entropy", cc.product_mps_entropy},
          {"ghz_mps_entropy", cc.ghz_mps_entropy},
          {"area_law_verified", cc.area_law_verified},
      })},
      {"dare_lqr", Json::object({
          {"scalar_golden_P", lqr.scalar_golden_P},
          {"scalar_golden_K", lqr.scalar_golden_K},
          {"closed_loop_contract", lqr.closed_loop_contraction},
          {"bellman_exact_value", lqr.bellman_exact_value},
          {"bellman_gap", lqr.bellman_gap},
          {"final_state_norm", lqr.final_state_norm},
          {"stabilized", lqr.stabilized},
          {"steps", Json(std::move(lqr_steps))},
          {"state_norm_curve", Json(std::move(lqr_norms))},
      })},
  });
}

// ============================================================================
// Op 19: Operadic Urban Participatory Budgeting & Social-Choice Hodge
// ============================================================================
inline Json op_operadic_urban_governance(const Json& req) {
  const double c_plaza = std::clamp(detail::num_or(req, "plaza_cost", 10.0), 4.0, 20.0);
  const double c_green = std::clamp(detail::num_or(req, "greenway_cost", 12.0), 4.0, 20.0);
  const double c_trans = std::clamp(detail::num_or(req, "transit_cost", 18.0), 4.0, 24.0);

  const auto gov = urban::operadic_governance::audit_urban_operadic_governance(c_plaza, c_green, c_trans);

  return Json::object({
      {"op", "operadic-urban-governance"},
      {"operadic_vcg", Json::object({
          {"neighborhoods_funded", static_cast<double>(gov.neighborhoods_funded)},
          {"total_net_surplus", gov.total_net_surplus},
          {"total_clarke_revenue", gov.total_clarke_revenue},
          {"max_misreport_gain", gov.max_misreport_gain},
          {"citywide_dsic_preserved", gov.citywide_dsic_preserved},
      })},
      {"social_choice_hodge", Json::object({
          {"paradox_curl_fraction", gov.paradox_curl_fraction},
          {"paradox_has_winner", gov.paradox_has_winner},
          {"single_peaked_curl_fraction", gov.single_peaked_curl_fraction},
          {"single_peaked_acyclic", gov.single_peaked_acyclic},
          {"single_peaked_median_winner", static_cast<double>(gov.single_peaked_median_winner)},
          {"balanced_curl_energy", gov.balanced_curl_energy},
      })},
  });
}

// ============================================================================
// Op 20: Active-Inference Adaptive City & Multi-District LQR Control
// ============================================================================
inline Json op_active_inference_city(const Json& req) {
  const double prec = std::clamp(detail::num_or(req, "sensor_precision", 0.90), 0.55, 0.99);
  const double heat = std::clamp(detail::num_or(req, "urban_heat_growth", 1.04), 0.90, 1.20);
  const double ctrl_R = std::clamp(detail::num_or(req, "control_cost_R", 0.40), 0.05, 2.5);

  const auto rep = urban::active_inference_city::simulate_active_inference_city(prec, heat, ctrl_R);

  // Also grab full 2D LQR stabilization curve for plotting
  const klimax::stochastic_control::Mat A = {{0.95, 0.15}, {0.05, heat}};
  const klimax::stochastic_control::Mat B = {{0.25, 0.0}, {0.0, 0.25}};
  const klimax::stochastic_control::Mat Q = {{1.5, 0.0}, {0.0, 2.0}};
  const klimax::stochastic_control::Mat R = {{ctrl_R, 0.0}, {0.0, ctrl_R}};
  const auto dare = klimax::stochastic_control::solve_dare(A, B, Q, R, 500, 1e-12);
  const auto sim = klimax::stochastic_control::simulate_lqr_closed_loop(A, B, Q, R, dare, {1.2, 0.9}, 60);

  Json::Array steps, s_norm, u_norm;
  for (std::size_t i = 0; i < sim.state_norm_curve.size(); i += 3) {
    steps.push_back(static_cast<double>(i));
    s_norm.push_back(sim.state_norm_curve[i]);
    u_norm.push_back(sim.control_norm_curve[i]);
  }

  return Json::object({
      {"op", "active-inference-city"},
      {"urban_sensing", Json::object({
          {"belief_fisher_rao_shift", rep.belief_fisher_rao_shift},
          {"vfe_reduction", rep.vfe_reduction},
          {"vfe_identity_residual", rep.vfe_identity_residual},
          {"smart_sensor_info_gain", rep.smart_sensor_info_gain},
          {"smart_sensor_G", rep.smart_sensor_G},
          {"blind_policy_G", rep.blind_policy_G},
      })},
      {"urban_lqr", Json::object({
          {"closed_loop_contract", rep.lqr_closed_loop_contract},
          {"bellman_value", rep.lqr_bellman_value},
          {"bellman_gap", rep.lqr_bellman_gap},
          {"final_congestion_norm", rep.final_congestion_norm},
          {"adaptive_city_stabilized", rep.adaptive_city_stabilized},
          {"steps", Json(std::move(steps))},
          {"state_norm_curve", Json(std::move(s_norm))},
          {"control_norm_curve", Json(std::move(u_norm))},
      })},
  });
}

// ============================================================================
// Op 21: Symplectic Goodwin Macro Cycles, Noether Kepler & Wilson-Fisher RG
// ============================================================================
inline Json op_symplectic_goodwin_rg(const Json& req) {
  const double alpha = std::clamp(detail::num_or(req, "alpha", 1.0), 0.3, 2.5);
  const double beta = std::clamp(detail::num_or(req, "beta", 1.5), 0.5, 3.0);
  const double dt = std::clamp(detail::num_or(req, "dt", 0.06), 0.01, 0.12);
  const double lev = std::clamp(detail::num_or(req, "leverage_coupling", 2.5), 1.2, 4.0);
  const double eff_d = std::clamp(detail::num_or(req, "effective_dim", 3.0), 2.3, 3.8);

  const auto gw = economics::symplectic_cycles::audit_symplectic_goodwin(
      alpha, beta, 0.8, 1.2, 0.85, 0.80, dt, 400);
  const auto mc = economics::symplectic_cycles::audit_macro_cusp_rg(lev, eff_d);
  const auto kep = ploke::symplectic_integrators::audit_kepler_noether(0.5, 0.03, 300);

  auto to_arr = [](const std::vector<double>& v) {
    Json::Array a;
    for (double x : v) a.emplace_back(x);
    return Json(std::move(a));
  };

  Json::Array b_sub, xf_sub, xb_sub;
  for (std::size_t i = 0; i < mc.b_sweep.size(); i += 4) {
    b_sub.push_back(mc.b_sweep[i]);
    xf_sub.push_back(mc.x_forward[i]);
    xb_sub.push_back(mc.x_backward[i]);
  }

  return Json::object({
      {"op", "symplectic-goodwin-rg"},
      {"symplectic_goodwin", Json::object({
          {"eq_wage_share", gw.eq_wage_share},
          {"eq_employment", gw.eq_employment},
          {"initial_hamiltonian", gw.initial_hamiltonian},
          {"min_hamiltonian", gw.min_hamiltonian},
          {"euler_max_H_err", gw.euler_max_H_err},
          {"verlet_max_H_err", gw.verlet_max_H_err},
          {"yoshida4_max_H_err", gw.yoshida4_max_H_err},
          {"yoshida_symplectic_err", gw.yoshida_symplectic_err},
          {"yoshida_det_err", gw.yoshida_det_err},
          {"euler_det_err", gw.euler_det_err},
          {"symplectic_dominates_euler", gw.symplectic_dominates_euler},
          {"kepler_noether_L_err", kep.yoshida4_max_noether_L_err},
          {"time_grid", to_arr(gw.time_grid)},
          {"yoshida_u_curve", to_arr(gw.yoshida_u_curve)},
          {"yoshida_v_curve", to_arr(gw.yoshida_v_curve)},
          {"euler_H_err_curve", to_arr(gw.euler_H_err_curve)},
          {"yoshida_H_err_curve", to_arr(gw.yoshida_H_err_curve)},
      })},
      {"macro_cusp_rg", Json::object({
          {"leverage_splitting_a", mc.leverage_splitting_a},
          {"exact_crisis_threshold_b", mc.exact_crisis_threshold_b},
          {"exact_rescue_hysteresis_width", mc.exact_rescue_hysteresis_width},
          {"numeric_hysteresis_width", mc.numeric_hysteresis_width},
          {"wf_u_star", mc.wf_u_star},
          {"wf_nu", mc.wf_nu},
          {"wf_beta", mc.wf_beta},
          {"wf_gamma", mc.wf_gamma},
          {"wf_delta", mc.wf_delta},
          {"all_scaling_laws_exact", mc.all_scaling_laws_exact},
          {"b_sweep", Json(std::move(b_sub))},
          {"x_forward", Json(std::move(xf_sub))},
          {"x_backward", Json(std::move(xb_sub))},
      })},
  });
}

// ============================================================================
// Op 22: Regulatory Heyting Topos & Coalgebraic Institutional Bisimulation
// ============================================================================
inline Json op_topos_institutions(const Json& req) {
  const double drift = std::clamp(detail::num_or(req, "enforcement_drift", 0.20), 0.0, 0.40);
  const double disc = std::clamp(detail::num_or(req, "discount", 0.85), 0.40, 0.95);

  const auto rt = economics::topos_institutions::audit_regulatory_topos(5u);
  const auto ib = economics::topos_institutions::audit_institutional_bisimulation(drift, disc);

  auto to_arr = [](const std::vector<double>& v) {
    Json::Array a;
    for (double x : v) a.emplace_back(x);
    return Json(std::move(a));
  };

  return Json::object({
      {"op", "topos-institutions"},
      {"regulatory_topos", Json::object({
          {"num_open_jurisdictions", static_cast<double>(rt.num_open_jurisdictions)},
          {"residuation_violations", static_cast<double>(rt.residuation_violations)},
          {"lem_failures", static_cast<double>(rt.lem_failures)},
          {"dne_failures", static_cast<double>(rt.dne_failures)},
          {"grey_zone_fraction", rt.grey_zone_fraction},
          {"cross_border_mask", static_cast<double>(rt.cross_border_mask)},
          {"neg_cross_border", static_cast<double>(rt.neg_cross_border)},
          {"double_neg_cross_border", static_cast<double>(rt.double_neg_cross_border)},
          {"excluded_middle_fails", rt.excluded_middle_fails},
          {"double_negation_modality_valid", rt.double_negation_modality_valid},
          {"double_negation_restores_boolean", rt.double_negation_restores_boolean},
          {"boolean_sheaf_size", static_cast<double>(rt.boolean_sheaf_size)},
          {"treaty_localization_valid", rt.treaty_localization_valid},
          {"treaty_restores_boolean", rt.treaty_restores_boolean},
          {"treaty_harmonized_mask", static_cast<double>(rt.treaty_harmonized_mask)},
      })},
      {"institutional_bisim", Json::object({
          {"raw_states", static_cast<double>(ib.raw_states)},
          {"harmonized_classes", static_cast<double>(ib.harmonized_classes)},
          {"compression_ratio", ib.compression_ratio},
          {"harmonized_lump_residual", ib.harmonized_lump_residual},
          {"harmonized_kernel_exact", ib.harmonized_kernel_exact},
          {"drifted_classes", static_cast<double>(ib.drifted_classes)},
          {"drift_behavioral_distance", ib.drift_behavioral_distance},
          {"drift_kernel_exact", ib.drift_kernel_exact},
          {"drift_grid", to_arr(ib.drift_grid)},
          {"d_beh_curve", to_arr(ib.d_beh_curve)},
      })},
  });
}

// ============================================================================
// Op 23: Bettencourt-West Urban Allometric Scaling & Transit Cusp Hysteresis
// ============================================================================
inline Json op_urban_scaling_catastrophe(const Json& req) {
  const double frac_H = std::clamp(detail::num_or(req, "fractal_H", 1.0), 0.4, 2.0);
  const double sprawl = std::clamp(detail::num_or(req, "sprawl_strength", 1.5), 0.4, 3.0);
  const double rent_dt = std::clamp(detail::num_or(req, "rent_dt", 0.05), 0.01, 0.10);

  const auto bw = urban::critical_scaling_cities::audit_urban_allometric_scaling(frac_H, 2.0);
  const auto tr = urban::critical_scaling_cities::audit_urban_transit_hysteresis(sprawl, rent_dt);

  auto to_arr = [](const std::vector<double>& v) {
    Json::Array a;
    for (double x : v) a.emplace_back(x);
    return Json(std::move(a));
  };

  Json::Array b_sub, tf_sub, cb_sub;
  for (std::size_t i = 0; i < tr.b_sweep.size(); i += 4) {
    b_sub.push_back(tr.b_sweep[i]);
    tf_sub.push_back(tr.transit_forward[i]);
    cb_sub.push_back(tr.car_backward[i]);
  }

  return Json::object({
      {"op", "urban-scaling-catastrophe"},
      {"urban_allometry", Json::object({
          {"spatial_dim", bw.spatial_dim},
          {"fractal_H", bw.fractal_H},
          {"bettencourt_delta", bw.bettencourt_delta},
          {"beta_superlinear", bw.beta_superlinear},
          {"beta_sublinear", bw.beta_sublinear},
          {"conservation_sum", bw.conservation_sum},
          {"conservation_residual", bw.conservation_residual},
          {"ten_x_innovation_factor", bw.ten_x_innovation_factor},
          {"ten_x_infra_factor", bw.ten_x_infra_factor},
          {"per_capita_gain_10x", bw.per_capita_gain_10x},
          {"per_capita_infra_saving_10x", bw.per_capita_infra_saving_10x},
          {"rg_nu", bw.rg_nu},
          {"rg_hyperscaling_exact", bw.rg_hyperscaling_exact},
          {"log10_pop_grid", to_arr(bw.log10_pop_grid)},
          {"log10_gdp_curve", to_arr(bw.log10_gdp_curve)},
          {"log10_infra_curve", to_arr(bw.log10_infra_curve)},
      })},
      {"transit_hysteresis", Json::object({
          {"sprawl_strength", tr.sprawl_strength},
          {"fold_tipping_b", tr.fold_tipping_b},
          {"exact_hysteresis_width", tr.exact_hysteresis_width},
          {"numeric_hysteresis_width", tr.numeric_hysteresis_width},
          {"width_error", tr.width_error},
          {"transit_branch_at_zero", tr.transit_branch_at_zero},
          {"car_branch_at_zero", tr.car_branch_at_zero},
          {"yoshida_urban_cycle_H_err", tr.yoshida_urban_cycle_H_err},
          {"yoshida_urban_symplectic", tr.yoshida_urban_symplectic},
          {"b_sweep", Json(std::move(b_sub))},
          {"transit_forward", Json(std::move(tf_sub))},
          {"car_backward", Json(std::move(cb_sub))},
      })},
  });
}

// ============================================================================
// Op 24: Heyting-Topos Urban Zoning & Coinductive RP10 Street Coalgebra
// ============================================================================
inline Json op_urban_topos_coalgebra(const Json& req) {
  const double pert = std::clamp(detail::num_or(req, "street_perturbation", 0.15), 0.0, 0.35);
  const double amp = std::clamp(detail::num_or(req, "diurnal_amp", 1.0), 0.3, 3.0);

  const auto zt = urban::topos_zoning_coalgebra::audit_urban_zoning_topos(5u);
  const auto sg = urban::topos_zoning_coalgebra::audit_street_grammar_coalgebra(pert, amp);

  Json::Array sv_idx, sv_vals;
  for (std::size_t i = 0; i < sg.hankel_singular_values.size(); ++i) {
    sv_idx.push_back(static_cast<double>(i + 1));
    sv_vals.push_back(sg.hankel_singular_values[i]);
  }

  return Json::object({
      {"op", "urban-topos-coalgebra"},
      {"zoning_topos", Json::object({
          {"num_open_overlays", static_cast<double>(zt.num_open_overlays)},
          {"residuation_violations", static_cast<double>(zt.residuation_violations)},
          {"lem_failures", static_cast<double>(zt.lem_failures)},
          {"dne_failures", static_cast<double>(zt.dne_failures)},
          {"triple_neg_violations", static_cast<double>(zt.triple_neg_violations)},
          {"glivenko_violations", static_cast<double>(zt.glivenko_violations)},
          {"transitional_boundary_fraction", zt.transitional_boundary_fraction},
          {"boundary_breaks_boolean_zoning", zt.boundary_breaks_boolean_zoning},
          {"sheafification_restores_boolean", zt.sheafification_restores_boolean},
          {"boolean_zoning_states", static_cast<double>(zt.boolean_zoning_states)},
          {"district_localization_valid", zt.district_localization_valid},
      })},
      {"street_coalgebra", Json::object({
          {"raw_street_states", static_cast<double>(sg.raw_street_states)},
          {"canonical_archetypes", static_cast<double>(sg.canonical_archetypes)},
          {"bisimulation_compression", sg.bisimulation_compression},
          {"lumpability_residual", sg.lumpability_residual},
          {"metric_matches_bisimulation", sg.metric_matches_bisimulation},
          {"pedestrian_perturbation_dist", sg.pedestrian_perturbation_dist},
          {"diurnal_stream_length", static_cast<double>(sg.diurnal_stream_length)},
          {"hankel_effective_rank", static_cast<double>(sg.hankel_effective_rank)},
          {"rp10_inf_to_fin_compression", sg.rp10_inf_to_fin_compression},
          {"sv_index", Json(std::move(sv_idx))},
          {"hankel_singular_values", Json(std::move(sv_vals))},
      })},
  });
}

// ============================================================================
// Op 25: Categorical Cybernetic Pricing, Collusion Index & Trade Fitness
// ============================================================================
inline Json op_cybernetic_pricing_fitness(const Json& req) {
  const double a = std::clamp(detail::num_or(req, "demand_intercept", 12.0), 6.0, 24.0);
  const double c = std::clamp(detail::num_or(req, "unit_cost", 2.0), 0.5, 5.0);
  const double d = std::clamp(detail::num_or(req, "subst_d", 0.50), 0.10, 0.85);
  const double lam = std::clamp(detail::num_or(req, "collusion_weight", 0.40), 0.0, 1.0);
  const double gam = std::clamp(detail::num_or(req, "discount_gamma", 0.80), 0.40, 0.92);

  const auto r = economics::cybernetic_pricing::audit_cybernetic_pricing_complexity(a, c, d, lam, gam);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "cybernetic-pricing-fitness"},
      {"cybernetic_pricing", Json::object({
          {"optic_composition_valid", r.optic_composition_valid},
          {"optic_assoc_err", r.optic_assoc_err},
          {"nash_price", r.nash_price},
          {"monopoly_price", r.monopoly_price},
          {"realized_price", r.realized_price},
          {"collusion_index_delta", r.collusion_index_delta},
          {"bellman_low_stock_V", r.bellman_low_stock_V},
          {"bellman_high_stock_V", r.bellman_high_stock_V},
          {"bellman_contraction_ok", r.bellman_contraction_ok},
          {"collusion_grid", to_arr(r.collusion_grid)},
          {"price_curve", to_arr(r.price_curve)},
          {"delta_curve", to_arr(r.delta_curve)},
      })},
      {"trade_fitness", Json::object({
          {"nodf_nestedness", r.trade_nodf_nestedness},
          {"hub_vs_periphery_fitness", r.hub_vs_periphery_fitness},
          {"rare_vs_common_complexity", r.rare_vs_common_complexity},
          {"fitness_complexity_ordered", r.fitness_complexity_ordered},
          {"country_fitness", to_arr(r.country_fitness)},
          {"sector_complexity", to_arr(r.sector_complexity)},
      })},
  });
}

// ============================================================================
// Op 26: Payment Geometric Excess-Housekeeping & Interbank Dirac Sync
// ============================================================================
inline Json op_housekeeping_markets(const Json& req) {
  const double drv = std::clamp(detail::num_or(req, "payment_drive", 3.0), 1.2, 6.0);
  const double skew = std::clamp(detail::num_or(req, "liquidity_skew", 0.60), 0.34, 0.80);
  const double mass = std::clamp(detail::num_or(req, "dirac_mass", 0.50), 0.0, 2.0);
  const double coup = std::clamp(detail::num_or(req, "bank_coupling", 2.50), 0.5, 5.0);

  const auto r = economics::housekeeping_markets::audit_payment_thermo_dirac(drv, skew, mass, coup);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "housekeeping-markets"},
      {"payment_thermo", Json::object({
          {"ness_sigma_housekeeping", r.ness_sigma_housekeeping},
          {"ness_sigma_excess", r.ness_sigma_excess},
          {"transient_sigma_total", r.transient_sigma_total},
          {"transient_sigma_excess", r.transient_sigma_excess},
          {"transient_sigma_housekeeping", r.transient_sigma_housekeeping},
          {"pythagorean_residual", r.pythagorean_residual},
          {"onsager_orthogonality", r.onsager_orthogonality},
          {"speed_limit_bound", r.speed_limit_bound},
          {"speed_limit_efficiency", r.speed_limit_efficiency},
          {"speed_limit_satisfied", r.speed_limit_satisfied},
          {"skew_grid", to_arr(r.skew_grid)},
          {"sigma_ex_curve", to_arr(r.sigma_ex_curve)},
          {"sigma_hk_curve", to_arr(r.sigma_hk_curve)},
      })},
      {"interbank_dirac", Json::object({
          {"dirac_sq_residual", r.dirac_sq_residual},
          {"dirac_spectral_gap", r.dirac_spectral_gap},
          {"dirac_sync_order_R", r.dirac_sync_order_R},
          {"dirac_edge_mismatch", r.dirac_edge_mismatch},
          {"interbank_synchronized", r.interbank_synchronized},
      })},
  });
}

// ============================================================================
// Op 27: Urban Topological Dirac-Kuramoto Sync & Commuter Speed Limits
// ============================================================================
inline Json op_dirac_urban_sync(const Json& req) {
  const double mass = std::clamp(detail::num_or(req, "dirac_mass", 0.60), 0.0, 2.0);
  const double coup = std::clamp(detail::num_or(req, "sync_coupling", 2.50), 0.4, 5.0);
  const double drv = std::clamp(detail::num_or(req, "rush_hour_drive", 3.50), 1.2, 6.0);
  const double cbd = std::clamp(detail::num_or(req, "cbd_concentration", 0.65), 0.35, 0.80);

  const auto r = urban::dirac_urban_sync::audit_urban_dirac_mobility(mass, coup, drv, cbd);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "dirac-urban-sync"},
      {"urban_dirac", Json::object({
          {"dirac_sq_residual", r.dirac_sq_residual},
          {"dirac_dispersion_residual", r.dirac_dispersion_residual},
          {"dirac_mass_gap", r.dirac_mass_gap},
          {"dirac_harmonic_modes", static_cast<double>(r.dirac_harmonic_modes)},
          {"initial_plaza_order_R", r.initial_plaza_order_R},
          {"final_plaza_order_R", r.final_plaza_order_R},
          {"final_corridor_mismatch", r.final_corridor_mismatch},
          {"metropolitan_sync_achieved", r.metropolitan_sync_achieved},
          {"time_grid", to_arr(r.time_grid)},
          {"plaza_R_curve", to_arr(r.plaza_R_curve)},
          {"corridor_mismatch_curve", to_arr(r.corridor_mismatch_curve)},
      })},
      {"commuter_thermo", Json::object({
          {"sigma_total", r.commuter_sigma_total},
          {"sigma_excess", r.commuter_sigma_excess},
          {"sigma_housekeeping", r.commuter_sigma_housekeeping},
          {"pythagorean_residual", r.commuter_pythagorean_residual},
          {"speed_limit_bound", r.commuter_speed_limit_bound},
          {"speed_limit_efficiency", r.commuter_speed_limit_efficiency},
          {"speed_limit_holds", r.speed_limit_holds},
      })},
  });
}

// ============================================================================
// Op 28: Urban Capability Fitness-Complexity & Bellman Optic Congestion Tolling
// ============================================================================
inline Json op_urban_fitness_optics(const Json& req) {
  const double gam = std::clamp(detail::num_or(req, "discount_gamma", 0.85), 0.40, 0.92);
  const double rew_ff = std::clamp(detail::num_or(req, "freeflow_reward", 4.0), 2.0, 8.0);
  const double rew_cg = std::clamp(detail::num_or(req, "congested_reward", 1.0), 0.2, 1.8);

  const auto r = urban::urban_fitness_optics::audit_urban_fitness_tolling(gam, rew_ff, rew_cg);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  Json::Array bell_steps;
  for (std::size_t i = 0; i < r.bellman_residual_curve.size(); ++i) {
    bell_steps.push_back(static_cast<double>(i + 1));
  }

  return Json::object({
      {"op", "urban-fitness-optics"},
      {"urban_fitness", Json::object({
          {"urban_nodf_nestedness", r.urban_nodf_nestedness},
          {"strict_triangular_nodf", r.strict_triangular_nodf},
          {"megacity_to_town_fitness_ratio", r.megacity_to_town_fitness_ratio},
          {"deep_tech_to_retail_complexity_ratio", r.deep_tech_to_retail_complexity_ratio},
          {"urban_hierarchy_strict", r.urban_hierarchy_strict},
          {"city_fitness", to_arr(r.city_fitness)},
          {"industry_complexity", to_arr(r.industry_complexity)},
      })},
      {"tolling_optics", Json::object({
          {"optic_associativity_ok", r.optic_associativity_ok},
          {"bellman_congested_V", r.toll_bellman_congested_V},
          {"bellman_freeflow_V", r.toll_bellman_freeflow_V},
          {"contraction_ratio", r.toll_contraction_ratio},
          {"contraction_valid", r.toll_contraction_valid},
          {"bellman_steps", Json(std::move(bell_steps))},
          {"bellman_residual_curve", to_arr(r.bellman_residual_curve)},
      })},
  });
}

// ============================================================================
// Op 29: Aumann Common-Knowledge Markets, Sheaf Cohomology & Koopman EDMD
// ============================================================================
inline Json op_aumann_sheaf_markets(const Json& req) {
  const double w = std::clamp(detail::num_or(req, "event_weight_w", 0.20), 0.05, 0.45);
  const double sh = std::clamp(detail::num_or(req, "hetero_shift", 0.15), -0.25, 0.25);
  const double ka = std::clamp(detail::num_or(req, "koopman_alpha", 0.85), 0.30, 0.95);
  const double kb = std::clamp(detail::num_or(req, "koopman_beta", 0.60), 0.20, 0.95);

  const auto r = economics::aumann_sheaf_markets::audit_aumann_sheaf_markets(w, sh, -1.0, ka, kb);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "aumann-sheaf-markets"},
      {"aumann_sheaf", Json::object({
          {"common_prior_q", r.common_prior_q},
          {"common_prior_disagreement", r.common_prior_disagreement},
          {"no_trade_agreement_holds", r.no_trade_agreement_holds},
          {"hetero_speculative_gap", r.hetero_speculative_gap},
          {"flat_dim_H0", static_cast<double>(r.flat_dim_H0)},
          {"flat_dim_H1", static_cast<double>(r.flat_dim_H1)},
          {"twisted_dim_H0", static_cast<double>(r.twisted_dim_H0)},
          {"twisted_dim_H1", static_cast<double>(r.twisted_dim_H1)},
          {"euler_poincare_residual", static_cast<double>(r.euler_poincare_residual)},
          {"twisted_frustration_energy", r.twisted_frustration_energy},
      })},
      {"koopman_macro", Json::object({
          {"recovery_err", r.koopman_recovery_err},
          {"pred_err", r.koopman_pred_err},
          {"exact_closure", r.koopman_exact_closure},
          {"steps", to_arr(r.steps)},
          {"true_macro_x2", to_arr(r.true_macro_x2)},
          {"koopman_macro_x2", to_arr(r.koopman_macro_x2)},
      })},
  });
}

// ============================================================================
// Op 30: Ihara Graph Zeta, Ramanujan Financial Expanders & Rissanen MDL
// ============================================================================
inline Json op_ramanujan_expanders_mdl(const Json& req) {
  const double u = std::clamp(detail::num_or(req, "zeta_u", 0.25), 0.05, 0.48);
  const double noise = std::clamp(detail::num_or(req, "mdl_noise", 0.08), 0.01, 0.25);
  const auto hits = static_cast<std::size_t>(std::clamp(detail::num_or(req, "kt_hits", 32.0), 4.0, 60.0));

  const auto r = economics::ramanujan_financial_expanders::audit_ramanujan_market_mdl(u, noise, hits);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "ramanujan-expanders-mdl"},
      {"ihara_ramanujan", Json::object({
          {"k4_is_ramanujan", r.k4_is_ramanujan},
          {"ramanujan_bound", r.k4_ramanujan_bound},
          {"ramanujan_margin", r.k4_ramanujan_margin},
          {"spectral_gap", r.k4_spectral_gap},
          {"bass_inv_zeta", r.k4_bass_inv_zeta},
          {"bass_hashimoto_residual", r.k4_bass_hashimoto_residual},
          {"u_grid", to_arr(r.u_grid)},
          {"bass_inv_curve", to_arr(r.bass_inv_curve)},
      })},
      {"algorithmic_mdl", Json::object({
          {"lz_calm_phrases", static_cast<double>(r.lz_calm_phrases)},
          {"lz_turbulent_phrases", static_cast<double>(r.lz_turbulent_phrases)},
          {"lz_calm_norm", r.lz_calm_norm},
          {"lz_turbulent_norm", r.lz_turbulent_norm},
          {"kt_universal_regret", r.kt_universal_regret},
          {"kt_minimax_bound", r.kt_minimax_bound},
          {"kt_bound_holds", r.kt_bound_holds},
          {"mdl_selected_degree", static_cast<double>(r.mdl_selected_degree)},
          {"mdl_recovers_quadratic", r.mdl_recovers_quadratic},
          {"mdl_by_degree", to_arr(r.mdl_by_degree)},
      })},
  });
}

// ============================================================================
// Op 31: Urban Koopman Metastable Basins & Quantum-Walk Plaza Search
// ============================================================================
inline Json op_urban_koopman_quantum(const Json& req) {
  const double eps = std::clamp(detail::num_or(req, "bridge_eps", 0.05), 0.01, 0.25);
  const double mix = std::clamp(detail::num_or(req, "intra_mix", 0.35), 0.10, 0.50);
  const double ka = std::clamp(detail::num_or(req, "koopman_alpha", 0.85), 0.30, 0.95);
  const double kb = std::clamp(detail::num_or(req, "koopman_beta", 0.60), 0.20, 0.95);

  const auto r = urban::koopman_urban_dynamics::audit_urban_koopman_quantum(eps, mix, ka, kb);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "urban-koopman-quantum"},
      {"metastable_basins", Json::object({
          {"bridge_leakage_eps", r.bridge_leakage_eps},
          {"metastable_lambda_2", r.metastable_lambda_2},
          {"implied_timescale_tau", r.implied_timescale_tau},
          {"basin_coherence_rho", r.basin_coherence_rho},
          {"pf_eigen_residual", r.pf_eigen_residual},
          {"koopman_recovery_err", r.koopman_recovery_err},
          {"koopman_exact", r.koopman_exact},
      })},
      {"quantum_walk", Json::object({
          {"unitarity_err", r.ctqw_unitarity_err},
          {"revival_fidelity", r.ctqw_revival_fidelity},
          {"max_target_prob", r.ctqw_max_target_prob},
          {"time_grid", to_arr(r.time_grid)},
          {"quantum_origin_curve", to_arr(r.quantum_origin_curve)},
          {"quantum_target_curve", to_arr(r.quantum_target_curve)},
          {"classical_target_curve", to_arr(r.classical_target_curve)},
      })},
  });
}

// ============================================================================
// Op 32: Civic Epistemic Sheaf Deliberation & Urban Morphology LZ76/MDL
// ============================================================================
inline Json op_epistemic_civic_mdl(const Json& req) {
  const double w = std::clamp(detail::num_or(req, "prior_w", 0.25), 0.05, 0.45);
  const double pol = std::clamp(detail::num_or(req, "polarization_shift", 0.15), -0.20, 0.20);
  const double noise = std::clamp(detail::num_or(req, "mdl_noise", 0.08), 0.01, 0.25);

  const auto r = urban::epistemic_civic_mdl::audit_civic_epistemic_mdl(w, pol, noise);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "epistemic-civic-mdl"},
      {"civic_deliberation", Json::object({
          {"common_prior_agreement_err", r.common_prior_agreement_err},
          {"deliberation_agreement_holds", r.deliberation_agreement_holds},
          {"polarized_prior_gap", r.polarized_prior_gap},
          {"aligned_coalition_H0", static_cast<double>(r.aligned_coalition_H0)},
          {"polarized_cycle_H0", static_cast<double>(r.polarized_cycle_H0)},
          {"polarized_frustration_energy", r.polarized_frustration_energy},
      })},
      {"urban_morphology_mdl", Json::object({
          {"grid_lz_phrases", static_cast<double>(r.grid_lz_phrases)},
          {"rhythmic_lz_phrases", static_cast<double>(r.rhythmic_lz_phrases)},
          {"organic_lz_phrases", static_cast<double>(r.organic_lz_phrases)},
          {"grid_lz_norm", r.grid_lz_norm},
          {"rhythmic_lz_norm", r.rhythmic_lz_norm},
          {"organic_lz_norm", r.organic_lz_norm},
          {"morphology_complexity_ordered", r.morphology_complexity_ordered},
          {"kt_universal_regret", r.kt_universal_regret},
          {"kt_minimax_holds", r.kt_minimax_holds},
          {"mdl_selected_order", static_cast<double>(r.mdl_selected_order)},
          {"mdl_recovers_order", r.mdl_recovers_order},
          {"mdl_curve", to_arr(r.mdl_curve)},
      })},
  });
}

// ============================================================================
// Op 33: Rough-Path Lead-Lag Market Signatures & Marchenko-Pastur / BBP RMT
// ============================================================================
inline Json op_signature_rmt_markets(const Json& req) {
  const double lag = std::clamp(detail::num_or(req, "phase_lag_rad", 1.05), -3.0, 3.0);
  const double q = std::clamp(detail::num_or(req, "aspect_ratio_q", 0.25), 0.05, 0.90);
  const double theta = std::clamp(detail::num_or(req, "spike_theta", 1.10), 0.05, 3.0);
  const double vol = std::clamp(detail::num_or(req, "volatility_sq", 1.0), 0.25, 3.0);

  const auto r = economics::signature_rmt_markets::analyze_signature_rmt_markets(lag, q, theta, vol);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "signature-rmt-markets"},
      {"lead_lag", Json::object({
          {"phase_lag_rad", r.lead_lag.phase_lag_rad},
          {"levy_signed_area", r.lead_lag.levy_signed_area},
          {"reversed_levy_area", r.lead_lag.reversed_levy_area},
          {"chen_identity_err", r.lead_lag.chen_identity_err},
          {"shuffle_identity_err", r.lead_lag.shuffle_identity_err},
          {"reparam_invariance_err", r.lead_lag.reparam_invariance_err},
          {"antisymmetry_err", r.lead_lag.antisymmetry_err},
          {"all_rough_path_laws_exact", r.lead_lag.all_rough_path_laws_exact},
          {"lag_sweep", to_arr(r.lead_lag.lag_sweep)},
          {"area_sweep", to_arr(r.lead_lag.area_sweep)},
      })},
      {"systemic_rmt", Json::object({
          {"aspect_ratio_q", r.systemic_rmt.aspect_ratio_q},
          {"spike_theta", r.systemic_rmt.spike_theta},
          {"mp_lambda_minus", r.systemic_rmt.mp_lambda_minus},
          {"mp_lambda_plus", r.systemic_rmt.mp_lambda_plus},
          {"bbp_threshold_theta", r.systemic_rmt.bbp_threshold_theta},
          {"bbp_outlier_lambda", r.systemic_rmt.bbp_outlier_lambda},
          {"bbp_overlap_sq", r.systemic_rmt.bbp_overlap_sq},
          {"spike_detached", r.systemic_rmt.spike_detached},
          {"free_cumulant_1", r.systemic_rmt.free_cumulant_1},
          {"free_cumulant_2", r.systemic_rmt.free_cumulant_2},
          {"free_cumulant_3", r.systemic_rmt.free_cumulant_3},
          {"r_transform_additivity_err", r.systemic_rmt.r_transform_additivity_err},
          {"moment_cumulant_err", r.systemic_rmt.moment_cumulant_err},
          {"theta_sweep", to_arr(r.systemic_rmt.theta_sweep)},
          {"bbp_curve", to_arr(r.systemic_rmt.bbp_curve)},
          {"mp_x_grid", to_arr(r.systemic_rmt.mp_x_grid)},
          {"mp_density", to_arr(r.systemic_rmt.mp_density)},
      })},
  });
}

// ============================================================================
// Op 34: Lorentzian Polynomial Gross-Substitutes Auctions & Cole-Hopf Shocks
// ============================================================================
inline Json op_lorentzian_auctions(const Json& req) {
  const double syn = std::clamp(detail::num_or(req, "pair_synergy", 2.5), 0.0, 4.0);
  const double beta = std::clamp(detail::num_or(req, "inverse_temp_beta", 1.0), 0.25, 2.5);
  const double nu = std::clamp(detail::num_or(req, "shock_viscosity", 0.18), 0.04, 0.50);
  const double uL = std::clamp(detail::num_or(req, "u_left_bid", 2.2), 1.0, 3.5);
  const double uR = std::clamp(detail::num_or(req, "u_right_ask", 0.4), 0.0, 0.9);

  const auto r = economics::lorentzian_auctions::analyze_lorentzian_auctions(syn, beta, nu, uL, uR);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "lorentzian-auctions"},
      {"auction", Json::object({
          {"gs_m_natural_concave", r.auction.gs_m_natural_concave},
          {"gs_all_slices_lorentzian", r.auction.gs_all_slices_lorentzian},
          {"gs_lambda_1", r.auction.gs_lambda_1},
          {"gs_lambda_2", r.auction.gs_lambda_2},
          {"gs_greedy_gap", r.auction.gs_greedy_gap},
          {"comp_m_natural_concave", r.auction.comp_m_natural_concave},
          {"comp_all_slices_lorentzian", r.auction.comp_all_slices_lorentzian},
          {"comp_positive_eigs", static_cast<double>(r.auction.comp_positive_eigs)},
          {"comp_lambda_1", r.auction.comp_lambda_1},
          {"comp_lambda_2", r.auction.comp_lambda_2},
          {"comp_greedy_gap", r.auction.comp_greedy_gap},
          {"synergy_sweep", to_arr(r.auction.synergy_sweep)},
          {"lambda2_sweep", to_arr(r.auction.lambda2_sweep)},
          {"greedy_gap_sweep", to_arr(r.auction.greedy_gap_sweep)},
      })},
      {"liquidity_shock", Json::object({
          {"shock_speed", r.liquidity_shock.shock_speed},
          {"cole_hopf_match_err", r.liquidity_shock.cole_hopf_match_err},
          {"burgers_pde_residual", r.liquidity_shock.burgers_pde_residual},
          {"kpz_pde_residual", r.liquidity_shock.kpz_pde_residual},
          {"kpz_galilean_residual", r.liquidity_shock.kpz_galilean_residual},
          {"momentum_err", r.liquidity_shock.momentum_err},
          {"max_price_gradient", r.liquidity_shock.max_price_gradient},
          {"x_grid", to_arr(r.liquidity_shock.x_grid)},
          {"shock_profile", to_arr(r.liquidity_shock.shock_profile)},
      })},
  });
}

// ============================================================================
// Op 35: Cole-Hopf Urban Traffic/Sprawl Fronts, 1D KPZ Scaling & Sensor RMT
// ============================================================================
inline Json op_kpz_urban_fronts(const Json& req) {
  const double nu = std::clamp(detail::num_or(req, "viscosity", 0.12), 0.04, 0.50);
  const double amp = std::clamp(detail::num_or(req, "wave_amp", 0.60), 0.15, 1.0);
  const double t = std::clamp(detail::num_or(req, "evolve_time", 2.00), 0.25, 3.0);
  const double q = std::clamp(detail::num_or(req, "sensor_aspect_q", 0.36), 0.05, 0.90);
  const double th = std::clamp(detail::num_or(req, "event_spike_theta", 1.20), 0.05, 3.0);

  const auto r = urban::kpz_urban_fronts::analyze_kpz_urban_fronts(nu, amp, t, q, th);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "kpz-urban-fronts"},
      {"front", Json::object({
          {"viscosity", r.front.viscosity},
          {"shock_speed", r.front.shock_speed},
          {"cole_hopf_match_err", r.front.cole_hopf_match_err},
          {"burgers_pde_max_res", r.front.burgers_pde_max_res},
          {"momentum_conservation_err", r.front.momentum_conservation_err},
          {"max_congestion_gradient", r.front.max_congestion_gradient},
          {"hopf_lax_inviscid_gap", r.front.hopf_lax_inviscid_gap},
          {"kpz_alpha", r.front.kpz_alpha},
          {"kpz_z", r.front.kpz_z},
          {"kpz_beta", r.front.kpz_beta},
          {"ew_beta", r.front.ew_beta},
          {"galilean_residual", r.front.galilean_residual},
          {"x_grid", to_arr(r.front.x_grid)},
          {"u_initial", to_arr(r.front.u_initial)},
          {"u_evolved", to_arr(r.front.u_evolved)},
          {"h_evolved", to_arr(r.front.h_evolved)},
          {"h_hopf_lax", to_arr(r.front.h_hopf_lax)},
      })},
      {"sensor_rmt", Json::object({
          {"sensor_aspect_q", r.sensor_rmt.sensor_aspect_q},
          {"event_spike_theta", r.sensor_rmt.event_spike_theta},
          {"mp_lambda_plus", r.sensor_rmt.mp_lambda_plus},
          {"bbp_critical_theta", r.sensor_rmt.bbp_critical_theta},
          {"bbp_top_eigenvalue", r.sensor_rmt.bbp_top_eigenvalue},
          {"signal_overlap_sq", r.sensor_rmt.signal_overlap_sq},
          {"event_detectable", r.sensor_rmt.event_detectable},
          {"nu_sweep", to_arr(r.sensor_rmt.nu_sweep)},
          {"gradient_sweep", to_arr(r.sensor_rmt.gradient_sweep)},
          {"hopf_lax_gap_sweep", to_arr(r.sensor_rmt.hopf_lax_gap_sweep)},
      })},
  });
}

// ============================================================================
// Op 36: Commuter Trajectory Rough-Path Signatures & Lorentzian Curb Matroids
// ============================================================================
inline Json op_signature_mobility_matroids(const Json& req) {
  const double aspect = std::clamp(detail::num_or(req, "loop_aspect", 0.80), 0.15, 2.0);
  const double syn = std::clamp(detail::num_or(req, "curb_bundle_synergy", 2.20), 0.0, 4.0);
  const double beta = std::clamp(detail::num_or(req, "inverse_temp_beta", 1.0), 0.25, 2.5);

  const auto r = urban::signature_mobility_matroids::analyze_signature_mobility_matroids(aspect, syn, beta);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "signature-mobility-matroids"},
      {"mobility_signature", Json::object({
          {"eccentricity", r.mobility_signature.eccentricity},
          {"levy_loop_area", r.mobility_signature.levy_loop_area},
          {"chen_split_err", r.mobility_signature.chen_split_err},
          {"shuffle_err", r.mobility_signature.shuffle_err},
          {"reparam_err", r.mobility_signature.reparam_err},
          {"displacement_x", r.mobility_signature.displacement_x},
          {"displacement_y", r.mobility_signature.displacement_y},
          {"all_rough_path_laws_exact", r.mobility_signature.all_rough_path_laws_exact},
          {"traj_x", to_arr(r.mobility_signature.traj_x)},
          {"traj_y", to_arr(r.mobility_signature.traj_y)},
      })},
      {"curb_matroid", Json::object({
          {"unit_demand_lorentzian", r.curb_matroid.unit_demand_lorentzian},
          {"unit_demand_m_natural", r.curb_matroid.unit_demand_m_natural},
          {"unit_demand_lambda_2", r.curb_matroid.unit_demand_lambda_2},
          {"unit_demand_greedy_gap", r.curb_matroid.unit_demand_greedy_gap},
          {"bundle_comp_lorentzian", r.curb_matroid.bundle_comp_lorentzian},
          {"bundle_comp_pos_eigs", static_cast<double>(r.curb_matroid.bundle_comp_pos_eigs)},
          {"bundle_comp_lambda_2", r.curb_matroid.bundle_comp_lambda_2},
          {"bundle_comp_greedy_gap", r.curb_matroid.bundle_comp_greedy_gap},
          {"curb_synergy_sweep", to_arr(r.curb_matroid.curb_synergy_sweep)},
          {"curb_lambda2_sweep", to_arr(r.curb_matroid.curb_lambda2_sweep)},
      })},
  });
}

// ============================================================================
// Op 37: Non-Hermitian Supply-Chain Skin Effect & Schrodinger Liquidity Bridge
// ============================================================================
inline Json op_non_hermitian_supply_chains(const Json& req) {
  const double tf = std::clamp(detail::num_or(req, "t_forward", 1.80), 0.30, 3.0);
  const double tb = std::clamp(detail::num_or(req, "t_backward", 0.60), 0.30, 3.0);
  const double ptg = std::clamp(detail::num_or(req, "pt_gain_loss", 0.60), 0.0, 2.0);
  const double alp = std::clamp(detail::num_or(req, "bridge_alpha", 0.45), 0.15, 0.85);

  const auto r = economics::non_hermitian_supply_chains::analyze_non_hermitian_supply_chains(tf, tb, ptg, alp);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "non-hermitian-supply-chains"},
      {"supply_skin", Json::object({
          {"t_forward", r.supply_skin.t_forward},
          {"t_backward", r.supply_skin.t_backward},
          {"similarity_hermitian_err", r.supply_skin.similarity_hermitian_err},
          {"obc_eigen_max_res", r.supply_skin.obc_eigen_max_res},
          {"obc_spectral_radius", r.supply_skin.obc_spectral_radius},
          {"pbc_spectral_radius", r.supply_skin.pbc_spectral_radius},
          {"pbc_ellipse_area", r.supply_skin.pbc_ellipse_area},
          {"spectral_winding", static_cast<double>(r.supply_skin.spectral_winding)},
          {"boundary_skin_weight", r.supply_skin.boundary_skin_weight},
          {"skin_effect_active", r.supply_skin.skin_effect_active},
          {"pt_unbroken", r.supply_skin.pt_unbroken},
          {"pt_discriminant", r.supply_skin.pt_discriminant},
          {"site_index", to_arr(r.supply_skin.site_index)},
          {"skin_density", to_arr(r.supply_skin.skin_density)},
      })},
      {"liquidity_bridge", Json::object({
          {"converged", r.liquidity_bridge.converged},
          {"row_marginal_err", r.liquidity_bridge.row_marginal_err},
          {"col_marginal_err", r.liquidity_bridge.col_marginal_err},
          {"max_interp_mass_err", r.liquidity_bridge.max_interp_mass_err},
          {"kl_bridge", r.liquidity_bridge.kl_bridge},
          {"kl_product", r.liquidity_bridge.kl_product},
          {"kl_optimality_gain", r.liquidity_bridge.kl_optimality_gain},
          {"step_grid", to_arr(r.liquidity_bridge.step_grid)},
          {"hub0_trajectory", to_arr(r.liquidity_bridge.hub0_trajectory)},
          {"hub2_trajectory", to_arr(r.liquidity_bridge.hub2_trajectory)},
      })},
  });
}

// ============================================================================
// Op 38: Simplicial Explosive Contagion, Condorcet w_1 & Market GW Vulnerability
// ============================================================================
inline Json op_simplicial_systemic_contagion(const Json& req) {
  const double b1 = std::clamp(detail::num_or(req, "beta1", 0.75), 0.10, 1.80);
  const double b2 = std::clamp(detail::num_or(req, "beta2", 3.50), 0.20, 6.00);
  const double mu = std::clamp(detail::num_or(req, "mu", 1.00), 0.50, 2.00);

  const auto r = economics::simplicial_systemic_contagion::analyze_simplicial_systemic_contagion(b1, b2, mu);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "simplicial-systemic-contagion"},
      {"crisis", Json::object({
          {"beta1", r.crisis.beta1},
          {"beta2", r.crisis.beta2},
          {"explosive_regime", r.crisis.explosive_regime},
          {"saddle_node_beta1", r.crisis.saddle_node_beta1},
          {"bistability_width", r.crisis.bistability_width},
          {"explosive_jump_size", r.crisis.explosive_jump_size},
          {"in_bistable_zone", r.crisis.in_bistable_zone},
          {"forward_final_rho", r.crisis.forward_final_rho},
          {"backward_final_rho", r.crisis.backward_final_rho},
          {"ode_fixed_point_err", r.crisis.ode_fixed_point_err},
          {"condorcet_w1", static_cast<double>(r.crisis.condorcet_w1)},
          {"condorcet_double_cover_euler", static_cast<double>(r.crisis.condorcet_double_cover_euler)},
          {"transitive_w1", static_cast<double>(r.crisis.transitive_w1)},
          {"beta1_sweep", to_arr(r.crisis.beta1_sweep)},
          {"rho_forward_sweep", to_arr(r.crisis.rho_forward_sweep)},
          {"rho_backward_sweep", to_arr(r.crisis.rho_backward_sweep)},
      })},
      {"market_geometry", Json::object({
          {"tree_delta_hyperbolicity", r.market_geometry.tree_delta_hyperbolicity},
          {"ring_delta_hyperbolicity", r.market_geometry.ring_delta_hyperbolicity},
          {"gw_isometry_err", r.market_geometry.gw_isometry_err},
          {"gw_link_disruption_sq", r.market_geometry.gw_link_disruption_sq},
          {"gw_link_disruption_dist", r.market_geometry.gw_link_disruption_dist},
      })},
  });
}

// ============================================================================
// Op 39: Urban Graph Schrodinger Flows & One-Way Arterial Skin Effect
// ============================================================================
inline Json op_schrodinger_urban_flows(const Json& req) {
  const double alp = std::clamp(detail::num_or(req, "diffusion_alpha", 0.40), 0.15, 0.85);
  const double cbd = std::clamp(detail::num_or(req, "cbd_target_share", 0.65), 0.25, 0.85);
  const double outf = std::clamp(detail::num_or(req, "outbound_flow", 1.60), 0.40, 3.0);
  const double inf = std::clamp(detail::num_or(req, "inbound_flow", 0.70), 0.40, 3.0);

  const auto r = urban::schrodinger_urban_flows::analyze_schrodinger_urban_flows(alp, cbd, outf, inf);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "schrodinger-urban-flows"},
      {"urban_bridge", Json::object({
          {"converged", r.urban_bridge.converged},
          {"row_marginal_err", r.urban_bridge.row_marginal_err},
          {"col_marginal_err", r.urban_bridge.col_marginal_err},
          {"max_interp_mass_err", r.urban_bridge.max_interp_mass_err},
          {"kl_bridge", r.urban_bridge.kl_bridge},
          {"kl_product", r.urban_bridge.kl_product},
          {"kl_gain", r.urban_bridge.kl_gain},
          {"natural_evolution_kl", r.urban_bridge.natural_evolution_kl},
          {"time_steps", to_arr(r.urban_bridge.time_steps)},
          {"cbd_density_curve", to_arr(r.urban_bridge.cbd_density_curve)},
          {"suburb_density_curve", to_arr(r.urban_bridge.suburb_density_curve)},
      })},
      {"arterial_skin", Json::object({
          {"outbound_flow", r.arterial_skin.outbound_flow},
          {"inbound_flow", r.arterial_skin.inbound_flow},
          {"similarity_err", r.arterial_skin.similarity_err},
          {"obc_eigen_err", r.arterial_skin.obc_eigen_err},
          {"winding_number", static_cast<double>(r.arterial_skin.winding_number)},
          {"boundary_piling_fraction", r.arterial_skin.boundary_piling_fraction},
          {"skin_localized", r.arterial_skin.skin_localized},
          {"corridor_pos", to_arr(r.arterial_skin.corridor_pos)},
          {"mode_density", to_arr(r.arterial_skin.mode_density)},
      })},
  });
}

// ============================================================================
// Op 40: Gromov Urban Transit Hyperbolicity, GW Criticality & Simplicial Tipping
// ============================================================================
inline Json op_gromov_transit_geometry(const Json& req) {
  const double b1 = std::clamp(detail::num_or(req, "peer_beta1", 0.70), 0.15, 1.60);
  const double b2 = std::clamp(detail::num_or(req, "group_beta2", 3.60), 0.40, 5.50);

  const auto r = urban::gromov_transit_geometry::analyze_gromov_transit_geometry(b1, b2);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "gromov-transit-geometry"},
      {"transit_geometry", Json::object({
          {"hub_tree_delta", r.transit_geometry.hub_tree_delta},
          {"grid_ring_delta", r.transit_geometry.grid_ring_delta},
          {"grid_relative_delta", r.transit_geometry.grid_relative_delta},
          {"gw_isometry_err", r.transit_geometry.gw_isometry_err},
          {"gw_ring_vs_tree_dist", r.transit_geometry.gw_ring_vs_tree_dist},
          {"gw_cut_link_dist", r.transit_geometry.gw_cut_link_dist},
          {"gw_cut_link_sq", r.transit_geometry.gw_cut_link_sq},
      })},
      {"adoption", Json::object({
          {"peer_beta1", r.adoption.peer_beta1},
          {"group_beta2", r.adoption.group_beta2},
          {"explosive_tipping", r.adoption.explosive_tipping},
          {"saddle_node_beta1", r.adoption.saddle_node_beta1},
          {"bistability_width", r.adoption.bistability_width},
          {"jump_adoption_size", r.adoption.jump_adoption_size},
          {"low_seed_rho", r.adoption.low_seed_rho},
          {"high_seed_rho", r.adoption.high_seed_rho},
          {"civic_condorcet_w1", static_cast<double>(r.adoption.civic_condorcet_w1)},
          {"civic_double_cover_chi", static_cast<double>(r.adoption.civic_double_cover_chi)},
          {"beta1_sweep", to_arr(r.adoption.beta1_sweep)},
          {"forward_curve", to_arr(r.adoption.forward_curve)},
          {"backward_curve", to_arr(r.adoption.backward_curve)},
      })},
  });
}

// ============================================================================
// Op 41: Gift Generative Diplomacy, Huang Fading Test & Commodification Hysteresis
// ============================================================================
inline Json op_gift_generative_diplomacy(const Json& req) {
  const double ext_g = std::clamp(detail::num_or(req, "external_g", 0.30), 0.05, 0.80);
  const double t_fade = std::clamp(detail::num_or(req, "t_fade", 6.0), 2.0, 12.0);
  const double c_shock = std::clamp(detail::num_or(req, "c_shock", 0.55), 0.10, 1.20);
  const int clones = std::clamp(detail::int_or(req, "sybil_clones", 5), 1, 20);

  const auto r = economics::gift_generative_diplomacy::audit_gift_generative_diplomacy(
      ext_g, t_fade, c_shock, clones);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "gift-generative-diplomacy"},
      {"genuine_gift_certified", r.genuine_gift_certified},
      {"fading", Json::object({
          {"gift_final_reciprocity", r.fading.gift_final_reciprocity},
          {"trojan_final_reciprocity", r.fading.trojan_final_reciprocity},
          {"gift_passes_fading_test", r.fading.gift_passes_fading_test},
          {"trojan_fails_fading_test", r.fading.trojan_fails_fading_test},
          {"time_grid", to_arr(r.fading.time_grid)},
          {"gift_curve", to_arr(r.fading.gift_curve)},
          {"trojan_curve", to_arr(r.fading.trojan_curve)},
      })},
      {"crowding_out", Json::object({
          {"baseline_reciprocity", r.crowding_out.baseline_reciprocity},
          {"shocked_reciprocity", r.crowding_out.shocked_reciprocity},
          {"unassisted_post_shock_reciprocity", r.crowding_out.unassisted_post_shock_reciprocity},
          {"scaffolded_restored_reciprocity", r.crowding_out.scaffolded_restored_reciprocity},
          {"irreversible_crowding_out", r.crowding_out.irreversible_crowding_out},
          {"scaffolding_restores_gift", r.crowding_out.scaffolding_restores_gift},
      })},
      {"governance_standing", Json::object({
          {"pareto_dominates_4d", r.governance_standing.pareto_dominates_4d},
          {"binary_quotient_reverses_pareto", r.governance_standing.binary_quotient_reverses_pareto},
          {"clone_power_invariant_err", r.governance_standing.clone_power_invariant_err},
          {"manipulation_firewall_refused", r.governance_standing.manipulation_firewall_refused},
      })},
  });
}

// ============================================================================
// Op 42: Urban Generative Wealth Design, Sorites Veto & Protected Reserves
// ============================================================================
inline Json op_generative_wealth_design(const Json& req) {
  const double p_dom = std::clamp(detail::num_or(req, "p_dom", 0.85), 0.40, 0.98);
  const double eps = std::clamp(detail::num_or(req, "epsilon", 0.10), 0.02, 0.30);
  const double delta = std::clamp(detail::num_or(req, "delta_non_dom", 0.50), 0.15, 0.95);
  const double reserve = std::clamp(detail::num_or(req, "reserve_floor", 0.25), 0.05, 0.45);

  const auto r = urban::generative_wealth_design::audit_urban_generative_wealth(
      p_dom, eps, delta, reserve);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  Json::Array t_res;
  for (std::size_t i = 0; i < r.protected_reserves.protected_trajectory.size(); ++i) {
    t_res.emplace_back(static_cast<double>(i) * 0.5);
  }

  return Json::object({
      {"op", "generative-wealth-design"},
      {"urban_design_verified", r.urban_design_verified},
      {"equivalence_capture", Json::object({
          {"p_dom", r.equivalence_capture.p_dom},
          {"epsilon", r.equivalence_capture.epsilon},
          {"delta_non_dom", r.equivalence_capture.delta_non_dom},
          {"capture_threshold", r.equivalence_capture.capture_threshold},
          {"equivalence_captured", r.equivalence_capture.equivalence_captured},
          {"step_d_just", r.equivalence_capture.step_d_just},
          {"cumulative_d_just", r.equivalence_capture.cumulative_d_just},
          {"sorites_veto_triggered", r.equivalence_capture.sorites_veto_triggered},
      })},
      {"participation_scaffolding", Json::object({
          {"exact_s_crit", r.participation_scaffolding.exact_s_crit},
          {"sub_scaff_final_x", r.participation_scaffolding.sub_scaff_final_x},
          {"super_scaff_final_x", r.participation_scaffolding.super_scaff_final_x},
          {"participation_unlocked", r.participation_scaffolding.participation_unlocked},
          {"s_sweep", to_arr(r.participation_scaffolding.s_sweep)},
          {"final_x_sweep", to_arr(r.participation_scaffolding.final_x_sweep)},
      })},
      {"protected_reserves", Json::object({
          {"reserve_floor", r.protected_reserves.reserve_floor},
          {"unprotected_final_minority_share", r.protected_reserves.unprotected_final_minority_share},
          {"protected_final_minority_share", r.protected_reserves.protected_final_minority_share},
          {"max_total_land_used", r.protected_reserves.max_total_land_used},
          {"land_conserved", r.protected_reserves.land_conserved},
          {"exclusion_prevented", r.protected_reserves.exclusion_prevented},
          {"time_grid", Json(std::move(t_res))},
          {"unprotected_trajectory", to_arr(r.protected_reserves.unprotected_trajectory)},
          {"protected_trajectory", to_arr(r.protected_reserves.protected_trajectory)},
      })},
      {"cadaster_crt", Json::object({
          {"exact_reconstructions", static_cast<double>(r.cadaster_crt.exact_reconstructions)},
          {"bijection_exact", r.cadaster_crt.bijection_exact},
      })},
  });
}

// ============================================================================
// Op 43: Four-Formalism Market Tomography & Dual-Place Arithmetic Clearing
// ============================================================================
inline Json op_four_formalism_market_tomography(const Json& req) {
  const double k012 = std::clamp(detail::num_or(req, "k012_systemic", 0.75), -2.0, 2.0);
  const double fx_hol = std::clamp(detail::num_or(req, "fx_holonomy_total", 1.65), -2.8, 2.8);
  const double clr_flux = std::clamp(detail::num_or(req, "clearing_flux", 1.75), -2.8, 2.8);
  const auto lte_n = static_cast<std::uint64_t>(std::clamp(detail::int_or(req, "lte_exp_n", 8), 1, 16));
  const int p_idx = std::clamp(detail::int_or(req, "prime_p", 5), 2, 13);
  int prime_p = 5;
  for (int cand : {2, 3, 5, 7, 11, 13}) {
    if (cand <= p_idx) prime_p = cand;
  }

  const auto r = economics::four_formalism_market_tomography::audit_four_formalism_market_tomography(
      k012, fx_hol, clr_flux, lte_n, prime_p);

  Json::Array lte_ns, lte_v2s, lte_norms;
  for (std::uint64_t n : {1ULL, 2ULL, 4ULL, 6ULL, 8ULL, 12ULL, 16ULL}) {
    const auto rep = ploke::arithmetic_tensor_probes::audit_2adic_lte(7, n);
    lte_ns.emplace_back(static_cast<double>(n));
    lte_v2s.emplace_back(static_cast<double>(rep.exact_v2_direct));
    lte_norms.emplace_back(rep.two_adic_norm_7n_minus_1);
  }

  return Json::object({
      {"op", "four-formalism-market-tomography"},
      {"all_four_formalisms_exact", r.all_four_formalisms_exact},
      {"orderbook_mobius", Json::object({
          {"true_k012", r.orderbook_mobius.true_k012},
          {"max_recovery_err", r.orderbook_mobius.max_recovery_err},
          {"exact_recovery", r.orderbook_mobius.exact_recovery},
      })},
      {"fx_quadrature_holonomy", Json::object({
          {"true_holonomy_rad", r.fx_quadrature_holonomy.true_holonomy_rad},
          {"recovered_holonomy_rad", r.fx_quadrature_holonomy.recovered_holonomy_rad},
          {"holonomy_err", r.fx_quadrature_holonomy.holonomy_err},
          {"max_amplitude_err", r.fx_quadrature_holonomy.max_amplitude_err},
          {"all_quadratures_nonneg", r.fx_quadrature_holonomy.all_quadratures_nonneg},
          {"exact_recovery", r.fx_quadrature_holonomy.exact_recovery},
      })},
      {"clearing_spectral_probe", Json::object({
          {"probe_count", static_cast<double>(r.clearing_spectral_probe.probe_count)},
          {"max_entry_err", r.clearing_spectral_probe.max_entry_err},
          {"true_flux_rad", r.clearing_spectral_probe.true_flux_rad},
          {"recovered_flux_rad", r.clearing_spectral_probe.recovered_flux_rad},
          {"flux_err", r.clearing_spectral_probe.flux_err},
          {"cospectral_v6_trace_diff", r.clearing_spectral_probe.cospectral_v6_trace_diff},
          {"exact_recovery", r.clearing_spectral_probe.exact_recovery},
      })},
      {"dual_place_atf", Json::object({
          {"exponent_n", static_cast<double>(r.dual_place_lte.exponent_n)},
          {"exact_v2_direct", static_cast<double>(r.dual_place_lte.exact_v2_direct)},
          {"lte_formula_v2", static_cast<double>(r.dual_place_lte.lte_formula_v2)},
          {"lte_matches_exact", r.dual_place_lte.lte_matches_exact},
          {"two_adic_norm", r.dual_place_lte.two_adic_norm_7n_minus_1},
          {"crt_reconstructions", static_cast<double>(r.clearing_crt_210.exact_reconstructions)},
          {"crt_bijection_exact", r.clearing_crt_210.bijection_exact},
          {"prime_p", static_cast<double>(r.clearing_fp_probe.prime_p)},
          {"rank_full", static_cast<double>(r.clearing_fp_probe.rank_full)},
          {"rank_corrupted", static_cast<double>(r.clearing_fp_probe.rank_corrupted)},
          {"fp_defect_detected", r.clearing_fp_probe.defect_detected},
          {"lte_ns", Json(std::move(lte_ns))},
          {"lte_v2s", Json(std::move(lte_v2s))},
          {"lte_norms", Json(std::move(lte_norms))},
      })},
  });
}

// ============================================================================
// Op 44: Hybrid Human-AI Epistemic Standing & Civic Commons Tomography
// ============================================================================
inline Json op_epistemic_standing_commons(const Json& req) {
  const double form = std::clamp(detail::num_or(req, "resident_formation", 0.88), 0.20, 0.99);
  const double depth = std::clamp(detail::num_or(req, "judge_attractor_depth", 3.50), 0.50, 5.00);
  const int j_hor = std::clamp(detail::int_or(req, "judge_horizon", 2), 0, 5);
  const int bots = std::clamp(detail::int_or(req, "sybil_bots", 6), 1, 20);
  const double cflux = std::clamp(detail::num_or(req, "commons_flux_rad", 1.40), -2.8, 2.8);

  const auto r = urban::epistemic_standing_commons::audit_epistemic_standing_commons(
      form, depth, j_hor, bots, cflux);

  const double stage_payoffs[6] = {-1.0, -1.0, -0.5, 2.0, 2.0, 2.0};
  Json::Array hor_steps, cum_vals;
  double acc = 0.0;
  for (int t = 0; t < 6; ++t) {
    acc += stage_payoffs[t];
    hor_steps.emplace_back(static_cast<double>(t));
    cum_vals.emplace_back(acc);
  }

  return Json::object({
      {"op", "epistemic-standing-commons"},
      {"civic_audit_certified", r.civic_audit_certified},
      {"fairness_gap_index", r.fairness_gap_index},
      {"standing", Json::object({
          {"pareto_dominates_4d", r.standing.pareto_dominates_4d},
          {"binary_quotient_reverses_pareto", r.standing.binary_quotient_reverses_pareto},
          {"type3_criticality_asymmetry", r.standing.type3_criticality_asymmetry},
          {"true_horizon_value", r.standing.true_horizon_value},
          {"truncated_judge_value", r.standing.truncated_judge_value},
          {"type4_horizon_truncation", r.standing.type4_horizon_truncation},
          {"clone_power_invariant_err", r.standing.clone_power_invariant_err},
          {"manipulation_firewall_refused", r.standing.manipulation_firewall_refused},
          {"horizon_steps", Json(std::move(hor_steps))},
          {"cumulative_payoffs", Json(std::move(cum_vals))},
      })},
      {"commons_tomography", Json::object({
          {"mobius_max_err", r.neighborhood_mobius.max_recovery_err},
          {"mobius_exact", r.neighborhood_mobius.exact_recovery},
          {"spectral_max_err", r.commons_flux_probe.max_entry_err},
          {"recovered_flux_rad", r.commons_flux_probe.recovered_flux_rad},
          {"flux_err", r.commons_flux_probe.flux_err},
          {"spectral_exact", r.commons_flux_probe.exact_recovery},
      })},
  });
}

// ============================================================================
// Op 45: CRN Stoichiometric Production Cycles & Catalytic Lorenz Majorization
// ============================================================================
inline Json op_crn_production_cycles(const Json& req) {
  const double k1p = std::clamp(detail::num_or(req, "k1p", 1.60), 0.40, 3.00);
  const double k2p = std::clamp(detail::num_or(req, "k2p", 1.40), 0.40, 3.00);
  const double b_drv = std::clamp(detail::num_or(req, "b_drive", 15.0), 10.0, 20.0);
  const double cat_p = std::clamp(detail::num_or(req, "catalyst_p", 0.60), 0.15, 0.85);

  const auto r = economics::crn_production_cycles::audit_crn_production_cycles(k1p, k2p, b_drv, cat_p);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "crn-production-cycles"},
      {"production_catalysis_certified", r.production_catalysis_certified},
      {"clearing_cycle", Json::object({
          {"deficiency", static_cast<double>(r.clearing_cycle.deficiency)},
          {"steady_state_residual", r.clearing_cycle.steady_state_residual},
          {"wegscheider_affinity", r.clearing_cycle.wegscheider_affinity},
          {"initial_lyapunov", r.clearing_cycle.initial_lyapunov},
          {"final_lyapunov", r.clearing_cycle.final_lyapunov},
          {"mass_conservation_err", r.clearing_cycle.mass_conservation_err},
          {"lyapunov_monotone_decreasing", r.clearing_cycle.lyapunov_monotone_decreasing},
          {"time_grid", to_arr(r.clearing_cycle.time_grid)},
          {"lyapunov_curve", to_arr(r.clearing_cycle.lyapunov_curve)},
      })},
      {"capital_autocatalysis", Json::object({
          {"deficiency", static_cast<double>(r.capital_autocatalysis.deficiency)},
          {"low_root", r.capital_autocatalysis.low_root},
          {"saddle_root", r.capital_autocatalysis.saddle_root},
          {"high_root", r.capital_autocatalysis.high_root},
          {"cubic_discriminant", r.capital_autocatalysis.cubic_discriminant},
          {"bistable_autocatalysis", r.capital_autocatalysis.bistable_autocatalysis},
          {"drive_b_sweep", to_arr(r.capital_autocatalysis.drive_b_sweep)},
          {"low_branch_x", to_arr(r.capital_autocatalysis.low_branch_x)},
          {"high_branch_x", to_arr(r.capital_autocatalysis.high_branch_x)},
      })},
      {"catalytic_redistribution", Json::object({
          {"directly_incomparable", r.catalytic_redistribution.directly_incomparable},
          {"catalytic_xc_maj_yc", r.catalytic_redistribution.catalytic_xc_maj_yc},
          {"min_catalytic_margin", r.catalytic_redistribution.min_catalytic_margin},
          {"shannon_entropy_x", r.catalytic_redistribution.shannon_entropy_x},
          {"shannon_entropy_y", r.catalytic_redistribution.shannon_entropy_y},
          {"lorenz_xc", to_arr(r.catalytic_redistribution.lorenz_xc)},
          {"lorenz_yc", to_arr(r.catalytic_redistribution.lorenz_yc)},
      })},
  });
}

// ============================================================================
// Op 46: Candogan Game Hodge Markets, Symplectic/OGDA & Bochner Risk Gaps
// ============================================================================
inline Json op_hodge_optimistic_markets(const Json& req) {
  const double mix = std::clamp(detail::num_or(req, "mix_weight", 0.50), 0.0, 1.0);
  const double eta = std::clamp(detail::num_or(req, "step_eta", 0.25), 0.06, 0.38);
  const double a = std::clamp(detail::num_or(req, "coupling_a", 1.00), 0.40, 1.40);

  const auto r = economics::hodge_optimistic_markets::audit_hodge_optimistic_markets(mix, eta, a);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "hodge-optimistic-markets"},
      {"hodge_market_certified", r.hodge_market_certified},
      {"game_hodge", Json::object({
          {"pot_game_harm_norm", r.potential_oligopoly.harmonic_norm_sq},
          {"harm_game_pot_norm", r.harmonic_market_making.potential_norm_sq},
          {"harm_game_norm_sq", r.harmonic_market_making.harmonic_norm_sq},
          {"mixed_harmonic_fraction", r.mixed_strategic_market.harmonic_fraction},
          {"mixed_orthogonality_err", r.mixed_strategic_market.orthogonality_err},
          {"mixed_pythagorean_err", r.mixed_strategic_market.pythagorean_err},
      })},
      {"saddle_dynamics", Json::object({
          {"gda_final_radius", r.saddle_dynamics.gda_final_radius},
          {"gda_exact_radius", r.saddle_dynamics.gda_exact_radius},
          {"symplectic_max_H_drift", r.saddle_dynamics.symplectic_max_H_drift},
          {"ogda_final_radius", r.saddle_dynamics.ogda_final_radius},
          {"ogda_spectral_radius", r.saddle_dynamics.ogda_spectral_radius},
          {"gda_diverges", r.saddle_dynamics.gda_diverges},
          {"symplectic_conserves_H", r.saddle_dynamics.symplectic_conserves_H},
          {"ogda_last_iterate_converges", r.saddle_dynamics.ogda_last_iterate_converges},
          {"step_grid", to_arr(r.saddle_dynamics.step_grid)},
          {"gda_radii", to_arr(r.saddle_dynamics.gda_radii)},
          {"symp_radii", to_arr(r.saddle_dynamics.symp_radii)},
          {"ogda_radii", to_arr(r.saddle_dynamics.ogda_radii)},
      })},
      {"clearing_bochner", Json::object({
          {"k3_lambda_min", r.clearing_bochner.filled_k3_lambda_min},
          {"k4_lambda_min", r.clearing_bochner.filled_k4_lambda_min},
          {"c4_betti1", static_cast<double>(r.clearing_bochner.hollow_c4_betti1)},
          {"k3_bochner_err", r.clearing_bochner.filled_k3_bochner_err},
          {"k4_bochner_err", r.clearing_bochner.filled_k4_bochner_err},
          {"bochner_vanishing_verified", r.clearing_bochner.bochner_vanishing_verified},
      })},
  });
}

// ============================================================================
// Op 47: Urban Metabolic CRN Catalysis & Petz Census Coarse-Graining Recovery
// ============================================================================
inline Json op_metabolic_crn_catalysis(const Json& req) {
  const double k_rec = std::clamp(detail::num_or(req, "k_recycle", 1.60), 0.50, 3.00);
  const double b_dem = std::clamp(detail::num_or(req, "b_demand", 15.0), 10.0, 20.0);
  const double asym = std::clamp(detail::num_or(req, "district_asymmetry", 0.22), 0.02, 0.38);
  const double noise = std::clamp(detail::num_or(req, "sensor_mix_noise", 0.12), 0.0, 0.35);

  const auto r = urban::metabolic_crn_catalysis::audit_urban_metabolic_crn(k_rec, b_dem, asym, noise);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "metabolic-crn-catalysis"},
      {"urban_crn_petz_certified", r.urban_crn_petz_certified},
      {"circular_metabolism", Json::object({
          {"deficiency", static_cast<double>(r.circular_metabolism.deficiency)},
          {"final_lyapunov", r.circular_metabolism.final_lyapunov},
          {"mass_conservation_err", r.circular_metabolism.mass_conservation_err},
          {"lyapunov_monotone_decreasing", r.circular_metabolism.lyapunov_monotone_decreasing},
          {"time_grid", to_arr(r.circular_metabolism.time_grid)},
          {"lyapunov_curve", to_arr(r.circular_metabolism.lyapunov_curve)},
      })},
      {"district_autocatalysis", Json::object({
          {"low_root", r.district_autocatalysis.low_root},
          {"saddle_root", r.district_autocatalysis.saddle_root},
          {"high_root", r.district_autocatalysis.high_root},
          {"bistable_autocatalysis", r.district_autocatalysis.bistable_autocatalysis},
      })},
      {"census_petz", Json::object({
          {"exact_kl_fine", r.census_petz_exact.kl_fine},
          {"exact_kl_coarse", r.census_petz_exact.kl_coarse},
          {"exact_dpi_drop", r.census_petz_exact.dpi_drop},
          {"exact_kl_petz", r.census_petz_exact.kl_petz_recovery},
          {"exact_gap_residual", r.census_petz_exact.recovery_gap_residual},
          {"prior_preservation_err", r.census_petz_exact.prior_preservation_err},
          {"sufficient_recovery_err", r.census_petz_exact.sufficient_recovery_err},
          {"noisy_dpi_drop", r.census_petz_noisy.dpi_drop},
          {"noisy_kl_petz", r.census_petz_noisy.kl_petz_recovery},
          {"noisy_bound_holds", r.census_petz_noisy.petz_bound_holds},
      })},
  });
}

// ============================================================================
// Op 48: Conformal Discrete Yamabe Urban Equalization & Hodge Routing Games
// ============================================================================
inline Json op_yamabe_accessibility_routing(const Json& req) {
  const double asym = std::clamp(detail::num_or(req, "hub_asymmetry", 2.50), 1.20, 4.50);
  const double kt = std::clamp(detail::num_or(req, "k_target", 3.00), 2.00, 5.00);
  const double curl = std::clamp(detail::num_or(req, "braess_curl_weight", 0.65), 0.0, 1.0);
  const double eta = std::clamp(detail::num_or(req, "step_eta", 0.25), 0.08, 0.36);

  const auto r = urban::yamabe_accessibility_routing::audit_yamabe_accessibility_routing(
      asym, kt, curl, eta);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "yamabe-accessibility-routing"},
      {"yamabe_routing_certified", r.yamabe_routing_certified},
      {"yamabe_equalization", Json::object({
          {"initial_curv_variance", r.yamabe_equalization.initial_curv_variance},
          {"final_curv_variance", r.yamabe_equalization.final_curv_variance},
          {"final_max_dev", r.yamabe_equalization.final_max_dev},
          {"initial_fiedler_gap", r.yamabe_equalization.initial_fiedler_gap},
          {"final_fiedler_gap", r.yamabe_equalization.final_fiedler_gap},
          {"converged_uniform_curvature", r.yamabe_equalization.converged_uniform_curvature},
          {"energy_monotone_decreasing", r.yamabe_equalization.energy_monotone_decreasing},
          {"step_grid", to_arr(r.yamabe_equalization.step_grid)},
          {"variance_curve", to_arr(r.yamabe_equalization.variance_curve)},
      })},
      {"street_bochner", Json::object({
          {"k3_lambda_min", r.street_bochner.filled_k3_lambda_min},
          {"k4_lambda_min", r.street_bochner.filled_k4_lambda_min},
          {"c4_betti1", static_cast<double>(r.street_bochner.hollow_c4_betti1)},
          {"bochner_vanishing_verified", r.street_bochner.bochner_vanishing_verified},
      })},
      {"routing_hodge", Json::object({
          {"harmonic_fraction", r.routing_hodge.harmonic_fraction},
          {"pythagorean_err", r.routing_hodge.pythagorean_err},
          {"ogda_final_radius", r.adaptive_routing_dynamics.ogda_final_radius},
          {"gda_final_radius", r.adaptive_routing_dynamics.gda_final_radius},
          {"symp_H_drift", r.adaptive_routing_dynamics.symplectic_max_H_drift},
          {"step_grid", to_arr(r.adaptive_routing_dynamics.step_grid)},
          {"symp_radii", to_arr(r.adaptive_routing_dynamics.symp_radii)},
          {"ogda_radii", to_arr(r.adaptive_routing_dynamics.ogda_radii)},
      })},
  });
}

// ============================================================================
// Op 49: Dynamical Neutrality Clearinghouses, Deterrence & Gramian Asymmetry
// ============================================================================
inline Json op_neutrality_clearing_deterrence(const Json& req) {
  const double dtight = std::clamp(detail::num_or(req, "delta_tight", 0.20), 0.08, 0.36);
  const double ab0 = std::clamp(detail::num_or(req, "asym_b0", 0.05), 0.01, 0.35);
  const double rdr = std::clamp(detail::num_or(req, "r_drift", 0.80), 0.20, 1.40);

  const auto r = economics::neutrality_clearing_deterrence::audit_neutrality_clearing_deterrence(
      dtight, ab0, rdr);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "neutrality-clearing-deterrence"},
      {"neutrality_clearing_certified", r.neutrality_clearing_certified},
      {"naive_instability", Json::object({
          {"kappa_c", r.naive_instability.kappa_c},
          {"lam_low", r.naive_instability.lam_low},
          {"lam_high", r.naive_instability.lam_high},
          {"escape_norm_high", r.naive_instability.escape_norm_high},
          {"return_norm_low", r.naive_instability.return_norm_low},
          {"pitchfork_verified", r.naive_instability.pitchfork_verified},
      })},
      {"dissipative_floor", Json::object({
          {"r_star", r.dissipative_floor.r_star},
          {"e_crit_loose", r.dissipative_floor.e_crit_loose},
          {"e_crit_tight", r.dissipative_floor.e_crit_tight},
          {"t_exhaustion", r.dissipative_floor.t_exhaustion},
          {"tight_strictly_costlier", r.dissipative_floor.tight_strictly_costlier},
          {"delta_sweep", to_arr(r.dissipative_floor.delta_sweep)},
          {"power_sweep", to_arr(r.dissipative_floor.power_sweep)},
      })},
      {"hysteresis", Json::object({
          {"q_fold", r.hysteresis.q_fold},
          {"mu_c", r.hysteresis.mu_c},
          {"hysteresis_width", r.hysteresis.hysteresis_width},
          {"variance_inflation_ratio", r.hysteresis.variance_inflation_ratio},
          {"hysteresis_lockin_verified", r.hysteresis.hysteresis_lockin_verified},
      })},
      {"deterrence", Json::object({
          {"spectral_radius_A", r.deterrence.spectral_radius_A},
          {"du0_asym", r.deterrence.du0_asym},
          {"k_crash_threshold", r.deterrence.k_crash_threshold},
          {"du0_with_shield", r.deterrence.du0_with_shield},
          {"util_non_appropriable", r.anti_capture.util_non_appropriable},
          {"util_appropriable", r.anti_capture.util_appropriable},
          {"blowup_ratio", r.control_asymmetry.blowup_ratio},
          {"iss_max_theta", r.control_asymmetry.iss_max_theta},
          {"theorem41_verified", r.deterrence.theorem41_verified},
          {"asymmetry_verified", r.control_asymmetry.asymmetry_verified},
          {"eps_grid", to_arr(r.control_asymmetry.eps_grid)},
          {"ctrl_energy_curve", to_arr(r.control_asymmetry.ctrl_energy_curve)},
      })},
  });
}

// ============================================================================
// Op 50: Behavioral Credit Injustice, Cycle Clearing & Custody Escape T*
// ============================================================================
inline Json op_behavioral_credit_injustice(const Json& req) {
  const double ltrap = std::clamp(detail::num_or(req, "lam_trap", 0.80), 0.40, 0.95);
  const double th = std::clamp(detail::num_or(req, "theta", 0.50), 0.35, 0.60);
  const double c0 = std::clamp(detail::num_or(req, "custody_c0", 0.70), 0.60, 0.95);
  const double alp = std::clamp(detail::num_or(req, "alpha_mix", 0.50), 0.25, 0.80);

  const auto r = economics::behavioral_credit_injustice::audit_behavioral_credit_injustice(
      ltrap, th, c0, alp);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "behavioral-credit-injustice"},
      {"credit_injustice_certified", r.credit_injustice_certified},
      {"taxonomy", Json::object({
          {"count_blindness_verified", r.taxonomy.count_blindness_verified},
          {"differing_dq_qd_states", static_cast<double>(r.taxonomy.differing_dq_qd_states)},
          {"terminal_norm_equal_stigma_divergent", r.taxonomy.terminal_norm_equal_stigma_divergent},
          {"linear_gap_limit", r.taxonomy.linear_gap_limit},
          {"trap_r24", r.taxonomy.trap_r24},
          {"endogenous_lockin_trapped", r.taxonomy.endogenous_lockin_trapped},
          {"escape_t_star_formula", static_cast<double>(r.taxonomy.escape_t_star_formula)},
          {"escape_first_hit_sim", static_cast<double>(r.taxonomy.escape_first_hit_sim)},
          {"custody_escape_matches_formula", r.taxonomy.custody_escape_matches_formula},
          {"conjunctive_separability_verified", r.taxonomy.conjunctive_separability_verified},
          {"scm_tau_m1", r.taxonomy.scm_tau_m1},
          {"scm_tau_m2", r.taxonomy.scm_tau_m2},
          {"t_grid", to_arr(r.taxonomy.t_grid)},
          {"trap_curve", to_arr(r.taxonomy.trap_curve)},
          {"escape_curve", to_arr(r.taxonomy.escape_curve)},
      })},
      {"multilateral_clearing", Json::object({
          {"bilateral_channels_for_a1", static_cast<double>(r.multilateral_clearing.bilateral_channels_for_a1)},
          {"net_balance_a3", static_cast<double>(r.multilateral_clearing.net_balance_a3)},
          {"post_clearing_channels_for_a1", static_cast<double>(r.multilateral_clearing.post_clearing_channels_for_a1)},
          {"compositional_deadlock_cured", r.multilateral_clearing.compositional_deadlock_cured},
      })},
  });
}

// ============================================================================
// Op 51: Three-Register Manifesture Urban Norm Commons & Coformation
// ============================================================================
inline Json op_manifesture_norm_commons(const Json& req) {
  const double km = std::clamp(detail::num_or(req, "kappa_m", 0.60), 0.25, 1.00);
  const double cm = std::clamp(detail::num_or(req, "c_m", 2.40), 2.10, 3.20);
  const double bn = std::clamp(detail::num_or(req, "beta_n", 1.60), 1.15, 2.50);
  const double bc = std::clamp(detail::num_or(req, "beta_c", 1.50), 1.15, 2.50);
  const double ps = std::clamp(detail::num_or(req, "peer_sigma", 1.80), 1.20, 3.00);

  const auto r = urban::manifesture_norm_commons::audit_manifesture_norm_commons(km, cm, bn, bc, ps);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "manifesture-norm-commons"},
      {"manifesture_commons_certified", r.manifesture_commons_certified},
      {"manifesture_thresholds", Json::object({
          {"m_minus", r.manifesture_thresholds.m_minus},
          {"m_u", r.manifesture_thresholds.m_u},
          {"m_plus", r.manifesture_thresholds.m_plus},
          {"m_s", r.manifesture_thresholds.m_s},
          {"f_cryst", r.manifesture_thresholds.f_cryst},
          {"f_diss", r.manifesture_thresholds.f_diss},
          {"fm_prime_ms", r.manifesture_thresholds.fm_prime_ms},
          {"retentive_ordered", r.manifesture_thresholds.retentive_ordered},
      })},
      {"coformation", Json::object({
          {"r0_supercritical", r.coformation.r0_supercritical},
          {"r0_subcritical", r.coformation.r0_subcritical},
          {"vacuum_max_drift", r.coformation.vacuum_max_drift},
          {"u_star_analytic", r.coformation.u_star_analytic},
          {"super_final_u", r.coformation.super_final_u},
          {"super_equilibrium_err", r.coformation.super_equilibrium_err},
          {"sub_final_norm", r.coformation.sub_final_norm},
          {"peer_final_u", r.coformation.peer_final_u},
          {"peer_analytic_u", r.coformation.peer_analytic_u},
          {"peer_err", r.coformation.peer_err},
          {"max_dulac_div", r.coformation.max_dulac_div},
          {"theorem1_certified", r.coformation.theorem1_certified},
          {"time_grid", to_arr(r.coformation.time_grid)},
          {"super_u_curve", to_arr(r.coformation.super_u_curve)},
          {"sub_u_curve", to_arr(r.coformation.sub_u_curve)},
          {"peer_u_curve", to_arr(r.coformation.peer_u_curve)},
      })},
  });
}

// ============================================================================
// Op 52: Neutral Civic Corridors, Anti-Capture Plazas & Peer Coformation
// ============================================================================
inline Json op_neutral_civic_corridors(const Json& req) {
  const double dtight = std::clamp(detail::num_or(req, "delta_tight", 0.20), 0.08, 0.36);
  const double rdr = std::clamp(detail::num_or(req, "r_drift", 0.80), 0.20, 1.40);
  const double ps = std::clamp(detail::num_or(req, "peer_sigma", 1.80), 1.20, 3.00);

  const auto r = urban::neutral_civic_corridors::audit_neutral_civic_corridors(dtight, rdr, ps);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "neutral-civic-corridors"},
      {"neutral_corridor_certified", r.neutral_corridor_certified},
      {"maintenance_floor", Json::object({
          {"e_crit_loose", r.maintenance_floor.e_crit_loose},
          {"e_crit_tight", r.maintenance_floor.e_crit_tight},
          {"t_exhaustion", r.maintenance_floor.t_exhaustion},
          {"delta_sweep", to_arr(r.maintenance_floor.delta_sweep)},
          {"power_sweep", to_arr(r.maintenance_floor.power_sweep)},
      })},
      {"polarization_hysteresis", Json::object({
          {"mu_c", r.polarization_hysteresis.mu_c},
          {"hysteresis_width", r.polarization_hysteresis.hysteresis_width},
          {"variance_inflation_ratio", r.polarization_hysteresis.variance_inflation_ratio},
          {"hysteresis_lockin_verified", r.polarization_hysteresis.hysteresis_lockin_verified},
      })},
      {"plaza_anti_capture", Json::object({
          {"phi_r", r.plaza_anti_capture.phi_r},
          {"util_non_appropriable", r.plaza_anti_capture.util_non_appropriable},
          {"util_appropriable", r.plaza_anti_capture.util_appropriable},
          {"anti_capture_separated", r.plaza_anti_capture.anti_capture_separated},
      })},
      {"peer_norm_coformation", Json::object({
          {"peer_final_u", r.peer_norm_coformation.peer_final_u},
          {"peer_analytic_u", r.peer_norm_coformation.peer_analytic_u},
          {"peer_err", r.peer_norm_coformation.peer_err},
          {"time_grid", to_arr(r.peer_norm_coformation.time_grid)},
          {"peer_u_curve", to_arr(r.peer_norm_coformation.peer_u_curve)},
      })},
  });
}

// ============================================================================
// Op 53: HJBI Macro-Financial Ambiguity Stabilization & Hopf-Cole Liquidity
// ============================================================================
inline Json op_hjbi_ambiguity_stabilization(const Json& req) {
  const double a = std::clamp(detail::num_or(req, "macro_drift_a", 0.50), -0.40, 1.20);
  const double b = std::clamp(detail::num_or(req, "policy_leverage_b", 1.00), 0.40, 2.00);
  const double d = std::clamp(detail::num_or(req, "shock_loading_d", 1.00), 0.30, 1.80);
  const double g = std::clamp(detail::num_or(req, "gamma_robust", 1.50), 1.05, 4.00);
  const double lam = std::clamp(detail::num_or(req, "kl_temperature", 1.20), 0.30, 3.00);

  const auto r = economics::hjbi_ambiguity_stabilization::audit_macro_ambiguity_stabilization(a, b, d, g, lam);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "hjbi-ambiguity-stabilization"},
      {"robust_control_stabilizes", r.robust_control_stabilizes},
      {"ambiguity_breakdown_detected", r.ambiguity_breakdown_detected},
      {"liquidity_duality_exact", r.liquidity_duality_exact},
      {"macro_hjbi", Json::object({
          {"gamma_crit", r.macro_hjbi.gamma_crit},
          {"effective_authority", r.macro_hjbi.effective_authority},
          {"stabilizing_exists", r.macro_hjbi.stabilizing_exists},
          {"p_riccati", r.macro_hjbi.stabilizing_exists ? r.macro_hjbi.p_riccati : -1.0},
          {"p_lqr_neutral", r.macro_hjbi.p_lqr_neutral},
          {"robustness_inflation", r.macro_hjbi.stabilizing_exists ? r.macro_hjbi.robustness_inflation : -1.0},
          {"control_gain_ku", r.macro_hjbi.control_gain_ku},
          {"adversary_gain_kw", r.macro_hjbi.adversary_gain_kw},
          {"closed_loop_drift", r.macro_hjbi.closed_loop_drift},
          {"riccati_residual", r.macro_hjbi.riccati_residual},
          {"gamma_sweep", to_arr(r.macro_hjbi.gamma_sweep)},
          {"p_sweep", to_arr(r.macro_hjbi.p_sweep)},
      })},
      {"liquidity_hopf_cole", Json::object({
          {"temperature_lambda", r.liquidity_hopf_cole.temperature_lambda},
          {"max_hopf_bellman_err", r.liquidity_hopf_cole.max_hopf_bellman_err},
          {"max_variational_duality_err", r.liquidity_hopf_cole.max_variational_duality_err},
          {"passive_cost_s0", r.liquidity_hopf_cole.passive_cost_s0},
          {"optimal_cost_s0", r.liquidity_hopf_cole.optimal_cost_s0},
          {"control_savings_s0", r.liquidity_hopf_cole.control_savings_s0},
          {"kl_control_effort_s0", r.liquidity_hopf_cole.kl_control_effort_s0},
          {"value_hopf_cole", to_arr(r.liquidity_hopf_cole.value_hopf_cole)},
          {"value_passive", to_arr(r.liquidity_hopf_cole.value_passive)},
      })},
  });
}

// ============================================================================
// Op 54: Urban Multicultural Cellular Sheaf Commons & O(2) Diversity
// ============================================================================
inline Json op_sheaf_multicultural_commons(const Json& req) {
  const double phi = std::clamp(detail::num_or(req, "translation_angle_phi", 2.0943951023931953), 0.30, 3.141592653589793);
  const double tmax = std::clamp(detail::num_or(req, "horizon_t", 18.0), 6.0, 28.0);

  const auto r = urban::sheaf_multicultural_commons::audit_urban_pluralistic_sheaf(phi, tmax);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "sheaf-multicultural-commons"},
      {"pluralistic_commons_verified", r.pluralistic_commons_verified},
      {"diversity_preservation_ratio", r.diversity_preservation_ratio},
      {"homogenization_loss_ratio", r.homogenization_loss_ratio},
      {"rotation_angle_phi", r.district_triad.rotation_angle_phi},
      {"frustrated_cycle_lambda_min", r.district_triad.frustrated_cycle_lambda_min},
      {"frustrated_cycle_exact_formula", r.district_triad.frustrated_cycle_exact_formula},
      {"frustrated_cycle_formula_err", r.district_triad.frustrated_cycle_formula_err},
      {"time_grid", to_arr(r.district_triad.time_grid)},
      {"trivial_oversmoothing", Json::object({
          {"dim_h0", static_cast<double>(r.district_triad.trivial_oversmoothing.dim_h0)},
          {"initial_variance", r.district_triad.trivial_oversmoothing.initial_variance},
          {"final_variance", r.district_triad.trivial_oversmoothing.final_variance},
          {"final_energy", r.district_triad.trivial_oversmoothing.final_energy},
          {"variance_curve", to_arr(r.district_triad.trivial_oversmoothing.variance_curve)},
      })},
      {"balanced_pluralistic", Json::object({
          {"dim_h0", static_cast<double>(r.district_triad.balanced_pluralistic.dim_h0)},
          {"initial_variance", r.district_triad.balanced_pluralistic.initial_variance},
          {"final_variance", r.district_triad.balanced_pluralistic.final_variance},
          {"final_energy", r.district_triad.balanced_pluralistic.final_energy},
          {"variance_curve", to_arr(r.district_triad.balanced_pluralistic.variance_curve)},
          {"energy_curve", to_arr(r.district_triad.balanced_pluralistic.energy_curve)},
      })},
      {"frustrated_stalemate", Json::object({
          {"dim_h0", static_cast<double>(r.district_triad.frustrated_stalemate.dim_h0)},
          {"lambda_min", r.district_triad.frustrated_stalemate.lambda_min},
          {"final_norm_sq", r.district_triad.frustrated_stalemate.final_norm_sq},
          {"variance_curve", to_arr(r.district_triad.frustrated_stalemate.variance_curve)},
      })},
  });
}

// ============================================================================
// Op 55: Submodular Metropolitan Facility Siting, Curvature & Lovasz Duality
// ============================================================================
inline Json op_submodular_facility_siting(const Json& req) {
  const std::size_t k = static_cast<std::size_t>(std::clamp(detail::num_or(req, "budget_k", 3.0), 1.0, 5.0));
  const double s = std::clamp(detail::num_or(req, "spillover_decay", 0.45), 0.10, 0.90);

  const auto r = urban::submodular_facility_siting::audit_metropolitan_facility_siting(k, s);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "submodular-facility-siting"},
      {"siting_certificate_valid", r.siting_certificate_valid},
      {"facility_audit", Json::object({
          {"budget_k", static_cast<double>(r.facility_audit.budget_k)},
          {"is_submodular", r.facility_audit.is_submodular},
          {"total_curvature_c", r.facility_audit.total_curvature_c},
          {"nemhauser_wolsey_bound", r.facility_audit.nemhauser_wolsey_bound},
          {"curvature_sharpened_bound", r.facility_audit.curvature_sharpened_bound},
          {"greedy_value", r.facility_audit.greedy_value},
          {"exact_opt_value", r.facility_audit.exact_opt_value},
          {"greedy_opt_ratio", r.facility_audit.greedy_opt_ratio},
          {"max_lovasz_vertex_err", r.facility_audit.max_lovasz_vertex_err},
          {"lovasz_jensen_gap", r.facility_audit.lovasz_jensen_gap},
          {"lovasz_at_probe", r.facility_audit.lovasz_at_probe},
          {"multilinear_at_probe", r.facility_audit.multilinear_at_probe},
          {"envelope_gap_F_minus_L", r.facility_audit.envelope_gap_F_minus_L},
      })},
      {"alpha_sweep", to_arr(r.alpha_sweep)},
      {"curvature_sweep", to_arr(r.curvature_sweep)},
      {"bound_sweep", to_arr(r.bound_sweep)},
  });
}

// ============================================================================
// Op 56: Bethe-Hessian Trade-Bloc Detectability & Kesten-Stigum Transition
// ============================================================================
inline Json op_bethe_trade_blocs(const Json& req) {
  const std::size_t din = static_cast<std::size_t>(std::clamp(detail::num_or(req, "d_in_super", 6.0), 4.0, 7.0));
  const std::size_t dout = static_cast<std::size_t>(std::clamp(detail::num_or(req, "d_out_super", 1.0), 0.0, 3.0));

  const auto r = economics::bethe_trade_blocs::audit_trade_bloc_detectability(din, dout);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };

  return Json::object({
      {"op", "bethe-trade-blocs"},
      {"phase_transition_certified", r.phase_transition_certified},
      {"supercritical_blocs", Json::object({
          {"degree_d", r.supercritical_blocs.degree_d},
          {"community_bias_mu", r.supercritical_blocs.community_bias_mu},
          {"ramanujan_edge", r.supercritical_blocs.ramanujan_edge},
          {"ks_snr_regular", r.supercritical_blocs.ks_snr_regular},
          {"ks_snr_poisson", r.supercritical_blocs.ks_snr_poisson},
          {"bethe_radius_r", r.supercritical_blocs.bethe_radius_r},
          {"h_eig0_consensus", r.supercritical_blocs.h_eig0_consensus},
          {"h_eig1_community", r.supercritical_blocs.h_eig1_community},
          {"h_eig1_exact_formula", r.supercritical_blocs.h_eig1_exact_formula},
          {"h_eig1_formula_err", r.supercritical_blocs.h_eig1_formula_err},
          {"negative_eigenvalue_count", static_cast<double>(r.supercritical_blocs.negative_eigenvalue_count)},
          {"above_ks_regular", r.supercritical_blocs.above_ks_regular},
          {"recovery_accuracy", r.supercritical_blocs.recovery_accuracy},
      })},
      {"subcritical_blocs", Json::object({
          {"community_bias_mu", r.subcritical_blocs.community_bias_mu},
          {"ks_snr_regular", r.subcritical_blocs.ks_snr_regular},
          {"h_eig1_community", r.subcritical_blocs.h_eig1_community},
          {"negative_eigenvalue_count", static_cast<double>(r.subcritical_blocs.negative_eigenvalue_count)},
          {"above_ks_regular", r.subcritical_blocs.above_ks_regular},
      })},
      {"entrepot_hub_audit", Json::object({
          {"r_nonbacktracking", r.entrepot_hub_audit.r_nonbacktracking},
          {"bethe_negative_eigs", static_cast<double>(r.entrepot_hub_audit.bethe_negative_eigs)},
          {"bethe_recovery_accuracy", r.entrepot_hub_audit.bethe_recovery_accuracy},
          {"adjacency_recovery_accuracy", r.entrepot_hub_audit.adjacency_recovery_accuracy},
          {"bethe_advantage", r.entrepot_hub_audit.bethe_advantage},
          {"bethe_recovers_perfectly", r.entrepot_hub_audit.bethe_recovers_perfectly},
      })},
      {"mu_sweep", to_arr(r.mu_sweep)},
      {"snr_sweep", to_arr(r.snr_sweep)},
      {"h_eig1_sweep", to_arr(r.h_eig1_sweep)},
  });
}

// ============================================================================
// Op 57: Bethe-Peierls Credit Trees & Chertkov-Chernyak Clearinghouse Loops
// ============================================================================
inline Json op_kikuchi_credit_loops(const Json& req) {
  const double jt = std::clamp(detail::num_or(req, "tree_coupling", 0.55), 0.15, 1.20);
  const double jc = std::clamp(detail::num_or(req, "cycle_coupling", 0.70), 0.20, 1.20);
  const auto r = economics::kikuchi_credit_loops::audit_credit_loop_contagion(jt, jc);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "kikuchi-credit-loops"},
      {"credit_loops_certified", r.credit_loops_certified},
      {"banking_tree", Json::object({
          {"free_energy_bethe", r.banking_tree.free_energy_bethe},
          {"free_energy_exact", r.banking_tree.free_energy_exact},
          {"bethe_error", r.banking_tree.bethe_error},
          {"max_marginal_error", r.banking_tree.max_marginal_error},
          {"bp_converged", r.banking_tree.bp_converged},
      })},
      {"ferro_clearing_cycle", Json::object({
          {"free_energy_exact", r.ferro_clearing_cycle.free_energy_exact},
          {"free_energy_bethe", r.ferro_clearing_cycle.free_energy_bethe},
          {"loop_correction_r", r.ferro_clearing_cycle.loop_correction_r},
          {"free_energy_chertkov_chernyak", r.ferro_clearing_cycle.free_energy_chertkov_chernyak},
          {"bethe_error", r.ferro_clearing_cycle.bethe_error},
          {"loop_series_error", r.ferro_clearing_cycle.loop_series_error},
          {"loop_series_exact", r.ferro_clearing_cycle.loop_series_exact},
      })},
      {"frustrated_clearing_cycle", Json::object({
          {"free_energy_exact", r.frustrated_clearing_cycle.free_energy_exact},
          {"free_energy_bethe", r.frustrated_clearing_cycle.free_energy_bethe},
          {"loop_correction_r", r.frustrated_clearing_cycle.loop_correction_r},
          {"free_energy_chertkov_chernyak", r.frustrated_clearing_cycle.free_energy_chertkov_chernyak},
          {"bethe_error", r.frustrated_clearing_cycle.bethe_error},
          {"loop_series_error", r.frustrated_clearing_cycle.loop_series_error},
          {"loop_series_exact", r.frustrated_clearing_cycle.loop_series_exact},
      })},
      {"coupling_sweep", to_arr(r.coupling_sweep)},
      {"ferro_bethe_err_sweep", to_arr(r.ferro_bethe_err_sweep)},
      {"frust_loop_r_sweep", to_arr(r.frust_loop_r_sweep)},
  });
}

// ============================================================================
// Op 58: Urban Policy Shock Jarzynski/Crooks & Harada-Sasa Active Crowds
// ============================================================================
inline Json op_active_crowd_fluctuation(const Json& req) {
  const double beta = std::clamp(detail::num_or(req, "shock_beta", 1.20), 0.40, 2.50);
  const double ta = std::clamp(detail::num_or(req, "active_temp_ta", 2.00), 0.30, 5.00);
  const double tau = std::clamp(detail::num_or(req, "persistence_tau", 0.50), 0.15, 2.50);
  const auto r = urban::active_crowd_fluctuation::audit_urban_crowd_fluctuation(beta, ta, tau);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "active-crowd-fluctuation"},
      {"urban_fluctuation_certified", r.urban_fluctuation_certified},
      {"policy_shock_jarzynski", Json::object({
          {"delta_f_exact", r.policy_shock_jarzynski.delta_f_exact},
          {"jarzynski_lhs", r.policy_shock_jarzynski.jarzynski_lhs},
          {"jarzynski_rhs", r.policy_shock_jarzynski.jarzynski_rhs},
          {"jarzynski_err", r.policy_shock_jarzynski.jarzynski_err},
          {"mean_work_forward", r.policy_shock_jarzynski.mean_work_forward},
          {"dissipated_work", r.policy_shock_jarzynski.dissipated_work},
          {"path_kl_div", r.policy_shock_jarzynski.path_kl_div},
          {"kawai_parrondo_err", r.policy_shock_jarzynski.kawai_parrondo_err},
          {"max_crooks_log_err", r.policy_shock_jarzynski.max_crooks_log_err},
      })},
      {"crowd_harada_sasa", Json::object({
          {"dissipation_exact", r.crowd_harada_sasa.dissipation_exact},
          {"dissipation_quadrature", r.crowd_harada_sasa.dissipation_quadrature},
          {"harada_sasa_err", r.crowd_harada_sasa.harada_sasa_err},
          {"omega_grid", to_arr(r.crowd_harada_sasa.omega_grid)},
          {"fdt_violation_spectrum", to_arr(r.crowd_harada_sasa.fdt_violation_spectrum)},
      })},
      {"tau_sweep", to_arr(r.tau_sweep)},
      {"dissipation_sweep", to_arr(r.dissipation_sweep)},
  });
}

// ============================================================================
// Op 59: Urban Street-Segment 1-Hodge Traffic Scattering & Filtering
// ============================================================================
inline Json op_hodge_traffic_scattering(const Json& req) {
  const double wg = std::clamp(detail::num_or(req, "commute_grad_w", 1.00), 0.10, 2.50);
  const double wc = std::clamp(detail::num_or(req, "parking_curl_w", 0.80), 0.10, 2.50);
  const double wh = std::clamp(detail::num_or(req, "ring_harm_w", 0.65), 0.10, 2.50);
  const double ft = std::clamp(detail::num_or(req, "filter_time", 1.50), 0.40, 3.00);
  const auto r = urban::hodge_traffic_scattering::audit_urban_traffic_hodge(wg, wc, wh, ft);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "hodge-traffic-scattering"},
      {"traffic_hodge_certified", r.traffic_hodge_certified},
      {"noise_rejection_ratio", r.noise_rejection_ratio},
      {"street_hodge", Json::object({
          {"betti_1", static_cast<double>(r.street_hodge.betti_1)},
          {"boundary_sq_err", r.street_hodge.boundary_sq_err},
          {"total_energy", r.street_hodge.total_energy},
          {"grad_energy", r.street_hodge.grad_energy},
          {"curl_energy", r.street_hodge.curl_energy},
          {"harm_energy", r.street_hodge.harm_energy},
          {"grad_fraction", r.street_hodge.grad_fraction},
          {"curl_fraction", r.street_hodge.curl_fraction},
          {"harm_fraction", r.street_hodge.harm_fraction},
          {"parseval_err", r.street_hodge.parseval_err},
          {"max_orthogonality_err", r.street_hodge.max_orthogonality_err},
          {"harmonic_filter_invariance_err", r.street_hodge.harmonic_filter_invariance_err},
          {"filtered_nonharm_attenuation", r.street_hodge.filtered_nonharm_attenuation},
          {"filter_t_grid", to_arr(r.street_hodge.filter_t_grid)},
          {"filter_total_energy_curve", to_arr(r.street_hodge.filter_total_energy_curve)},
          {"filter_harm_energy_curve", to_arr(r.street_hodge.filter_harm_energy_curve)},
      })},
  });
}

// ============================================================================
// Op 60: Municipal Land Auctions, Bulow-Klemperer & GCM Myerson Ironing
// ============================================================================
inline Json op_myerson_land_auctions(const Json& req) {
  const std::size_t n = static_cast<std::size_t>(std::clamp(detail::num_or(req, "n_developers", 2.0), 1.0, 10.0));
  const double vtop = std::clamp(detail::num_or(req, "luxury_bid_top", 10.0), 6.0, 16.0);
  const auto r = economics::myerson_land_auctions::audit_municipal_land_auctions(n, vtop);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "myerson-land-auctions"},
      {"auction_design_certified", r.auction_design_certified},
      {"bulow_klemperer", Json::object({
          {"n_bidders", static_cast<double>(r.bulow_klemperer.n_bidders)},
          {"rev_first_price", r.bulow_klemperer.rev_first_price},
          {"rev_second_price", r.bulow_klemperer.rev_second_price},
          {"rev_all_pay", r.bulow_klemperer.rev_all_pay},
          {"rev_equivalence_err", r.bulow_klemperer.rev_equivalence_err},
          {"rev_myerson_optimal", r.bulow_klemperer.rev_myerson_optimal},
          {"rev_vcg_n_plus_1", r.bulow_klemperer.rev_vcg_n_plus_1},
          {"bulow_klemperer_margin", r.bulow_klemperer.bulow_klemperer_margin},
          {"n_grid", to_arr(r.bulow_klemperer.n_grid)},
          {"myerson_curve", to_arr(r.bulow_klemperer.myerson_curve)},
          {"vcg_plus1_curve", to_arr(r.bulow_klemperer.vcg_plus1_curve)},
      })},
      {"bimodal_ironing", Json::object({
          {"raw_is_non_regular", r.bimodal_ironing.raw_is_non_regular},
          {"ironed_is_monotone", r.bimodal_ironing.ironed_is_monotone},
          {"optimal_monopoly_rev", r.bimodal_ironing.optimal_monopoly_rev},
          {"ironed_peak_rev", r.bimodal_ironing.ironed_peak_rev},
          {"optimal_rev_match_err", r.bimodal_ironing.optimal_rev_match_err},
          {"hull_dominance_min_gap", r.bimodal_ironing.hull_dominance_min_gap},
          {"quantiles_s", to_arr(r.bimodal_ironing.quantiles_s)},
          {"raw_rev_curve", to_arr(r.bimodal_ironing.raw_rev_curve)},
          {"ironed_rev_curve", to_arr(r.bimodal_ironing.ironed_rev_curve)},
          {"raw_virtual", to_arr(r.bimodal_ironing.raw_virtual)},
          {"ironed_virtual", to_arr(r.bimodal_ironing.ironed_virtual)},
      })},
  });
}

// ============================================================================
// Op 61: Urban Parcel Redevelopment Real Options & Binomial Snell Envelope
// ============================================================================
inline Json op_redevelopment_real_options(const Json& req) {
  const double sigma = std::clamp(detail::num_or(req, "rent_volatility", 0.40), 0.15, 0.80);
  const double mu = std::clamp(detail::num_or(req, "rent_drift", 0.00), -0.04, 0.08);
  const double r = std::clamp(detail::num_or(req, "discount_r", 0.16), 0.06, 0.30);
  const double cost = std::clamp(detail::num_or(req, "construction_cost", 10.0), 4.0, 25.0);
  const auto rep = urban::redevelopment_real_options::audit_urban_redevelopment_options(
      sigma, mu, r, cost);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "redevelopment-real-options"},
      {"urban_real_options_certified", rep.urban_real_options_certified},
      {"parcel_redevelopment", Json::object({
          {"sigma", rep.parcel_redevelopment.sigma},
          {"mu", rep.parcel_redevelopment.mu},
          {"r", rep.parcel_redevelopment.r},
          {"sunk_cost_I", rep.parcel_redevelopment.sunk_cost_I},
          {"beta_1", rep.parcel_redevelopment.beta_1},
          {"quadratic_residual", rep.parcel_redevelopment.quadratic_residual},
          {"option_multiplier", rep.parcel_redevelopment.option_multiplier},
          {"trigger_x_star", rep.parcel_redevelopment.trigger_x_star},
          {"coeff_A", rep.parcel_redevelopment.coeff_A},
          {"value_matching_err", rep.parcel_redevelopment.value_matching_err},
          {"smooth_pasting_err", rep.parcel_redevelopment.smooth_pasting_err},
          {"probe_x", rep.parcel_redevelopment.probe_x},
          {"probe_npv", rep.parcel_redevelopment.probe_npv},
          {"probe_option_val", rep.parcel_redevelopment.probe_option_val},
          {"waiting_premium", rep.parcel_redevelopment.waiting_premium},
          {"sigma_sweep", to_arr(rep.parcel_redevelopment.sigma_sweep)},
          {"trigger_sweep", to_arr(rep.parcel_redevelopment.trigger_sweep)},
      })},
      {"conversion_snell", Json::object({
          {"horizon", static_cast<double>(rep.conversion_snell.horizon)},
          {"risk_neutral_p", rep.conversion_snell.risk_neutral_p},
          {"american_put_value", rep.conversion_snell.american_put_value},
          {"european_put_value", rep.conversion_snell.european_put_value},
          {"early_exercise_premium", rep.conversion_snell.early_exercise_premium},
          {"max_supermartingale_violation", rep.conversion_snell.max_supermartingale_violation},
          {"max_dominance_violation", rep.conversion_snell.max_dominance_violation},
      })},
  });
}

// ============================================================================
// Op 62: Street Effective Resistance, Rayleigh Monotonicity & Braess Tolling
// ============================================================================
inline Json op_braess_resistance_tolling(const Json& req) {
  const double sc_cond = std::clamp(detail::num_or(req, "shortcut_conductance", 2.0), 0.25, 6.0);
  const double sc_eps = std::clamp(detail::num_or(req, "shortcut_latency_eps", 0.0), 0.0, 0.80);
  const auto rep = urban::braess_resistance_tolling::audit_street_braess_tolling(sc_cond, sc_eps);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "braess-resistance-tolling"},
      {"street_braess_certified", rep.street_braess_certified},
      {"foster_resilience", Json::object({
          {"n_vertices", static_cast<double>(rep.foster_resilience.n_vertices)},
          {"foster_sum_base", rep.foster_resilience.foster_sum_base},
          {"foster_err_base", rep.foster_resilience.foster_err_base},
          {"foster_sum_shortcut", rep.foster_resilience.foster_sum_shortcut},
          {"foster_err_shortcut", rep.foster_resilience.foster_err_shortcut},
          {"r_eff_st_base", rep.foster_resilience.r_eff_st_base},
          {"r_eff_st_shortcut", rep.foster_resilience.r_eff_st_shortcut},
          {"rayleigh_monotone", rep.foster_resilience.rayleigh_monotone},
      })},
      {"wardrop_braess", Json::object({
          {"shortcut_latency_eps", rep.wardrop_braess.shortcut_latency_eps},
          {"travel_time_no_shortcut", rep.wardrop_braess.travel_time_no_shortcut},
          {"travel_time_with_shortcut", rep.wardrop_braess.travel_time_with_shortcut},
          {"shortcut_flow", rep.wardrop_braess.shortcut_flow},
          {"price_of_anarchy", rep.wardrop_braess.price_of_anarchy},
          {"travel_time_pigouvian", rep.wardrop_braess.travel_time_pigouvian},
          {"pigouvian_shortcut_flow", rep.wardrop_braess.pigouvian_shortcut_flow},
          {"braess_paradox_occurs", rep.wardrop_braess.braess_paradox_occurs},
          {"eps_sweep", to_arr(rep.wardrop_braess.eps_sweep)},
          {"wardrop_time_sweep", to_arr(rep.wardrop_braess.wardrop_time_sweep)},
          {"pigou_time_sweep", to_arr(rep.wardrop_braess.pigou_time_sweep)},
      })},
  });
}

// ============================================================================
// Op 63: Systemic Tail-Risk Coherence (VaR Subadditivity Failure vs CVaR)
// ============================================================================
inline Json op_cvar_tail_coherence(const Json& req) {
  const double alpha = std::clamp(detail::num_or(req, "confidence_alpha", 0.95), 0.85, 0.99);
  const double p = std::clamp(detail::num_or(req, "default_prob", 0.04), 0.01, 0.12);
  const double face = std::clamp(detail::num_or(req, "bond_face", 100.0), 20.0, 250.0);
  const auto rep = economics::cvar_tail_coherence::audit_systemic_tail_coherence(alpha, p, face);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "cvar-tail-coherence"},
      {"tail_coherence_certified", rep.tail_coherence_certified},
      {"diversification_pct_saved", rep.diversification_pct_saved},
      {"bond_portfolio", Json::object({
          {"alpha", rep.bond_portfolio.alpha},
          {"default_prob_p", rep.bond_portfolio.default_prob_p},
          {"var_single", rep.bond_portfolio.var_single},
          {"var_portfolio", rep.bond_portfolio.var_portfolio},
          {"var_subadditivity_violation", rep.bond_portfolio.var_subadditivity_violation},
          {"cvar_single", rep.bond_portfolio.cvar_single},
          {"cvar_portfolio", rep.bond_portfolio.cvar_portfolio},
          {"cvar_diversification_gain", rep.bond_portfolio.cvar_diversification_gain},
          {"max_primal_dual_err", rep.bond_portfolio.max_primal_dual_err},
          {"translation_equiv_err", rep.bond_portfolio.translation_equiv_err},
          {"pos_homogeneity_err", rep.bond_portfolio.pos_homogeneity_err},
          {"var_violates_subadditivity", rep.bond_portfolio.var_violates_subadditivity},
          {"alpha_sweep", to_arr(rep.bond_portfolio.alpha_sweep)},
          {"var_port_sweep", to_arr(rep.bond_portfolio.var_port_sweep)},
          {"cvar_port_sweep", to_arr(rep.bond_portfolio.cvar_port_sweep)},
      })},
  });
}

// ============================================================================
// Op 64: Clearinghouse Matching Lattice & Rural Hospitals Invariance
// ============================================================================
inline Json op_matching_lattice_markets(const Json& /*req*/) {
  const auto rep = economics::matching_lattice_markets::audit_matching_clearinghouse();
  auto to_iarr = [](const std::vector<int>& v) {
    Json::Array arr;
    for (int x : v) arr.emplace_back(static_cast<double>(x));
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "matching-lattice-markets"},
      {"matching_market_certified", rep.matching_market_certified},
      {"polarization_rank_swing", rep.polarization_rank_swing},
      {"knuth_lattice", Json::object({
          {"n_agents", static_cast<double>(rep.knuth_lattice.n_agents)},
          {"total_stable_matchings", static_cast<double>(rep.knuth_lattice.total_stable_matchings)},
          {"da_prop_is_stable", rep.knuth_lattice.da_prop_is_stable},
          {"da_recv_is_stable", rep.knuth_lattice.da_recv_is_stable},
          {"polarization_duality_verified", rep.knuth_lattice.polarization_duality_verified},
          {"lattice_join_meet_closed", rep.knuth_lattice.lattice_join_meet_closed},
          {"lattice_distributive_verified", rep.knuth_lattice.lattice_distributive_verified},
          {"prop_mean_rank_da_p", rep.knuth_lattice.prop_mean_rank_da_p},
          {"prop_mean_rank_da_r", rep.knuth_lattice.prop_mean_rank_da_r},
          {"recv_mean_rank_da_p", rep.knuth_lattice.recv_mean_rank_da_p},
          {"recv_mean_rank_da_r", rep.knuth_lattice.recv_mean_rank_da_r},
          {"da_prop_matching", to_iarr(rep.knuth_lattice.da_prop_matching)},
          {"da_recv_matching", to_iarr(rep.knuth_lattice.da_recv_matching)},
      })},
      {"rural_hospitals", Json::object({
          {"n_applicants", static_cast<double>(rep.rural_hospitals.n_applicants)},
          {"n_slots", static_cast<double>(rep.rural_hospitals.n_slots)},
          {"total_stable_matchings", static_cast<double>(rep.rural_hospitals.total_stable_matchings)},
          {"invariant_unmatched_applicant", static_cast<double>(rep.rural_hospitals.invariant_unmatched_applicant)},
          {"rural_hospitals_verified", rep.rural_hospitals.rural_hospitals_verified},
      })},
  });
}

// ============================================================================
// Op 65: Financial Second Law of Price Impact & Almgren-Chriss Execution
// ============================================================================
inline Json op_financial_second_law_impact(const Json& req) {
  const double rho = std::clamp(detail::num_or(req, "decay_rho", 0.60), 0.15, 2.00);
  const double lam = std::clamp(detail::num_or(req, "risk_aversion_lam", 4.00), 0.50, 12.0);
  const double sig = std::clamp(detail::num_or(req, "volatility_sigma", 0.50), 0.15, 1.20);
  const auto rep = economics::financial_second_law_impact::audit_market_execution_thermo(rho, lam, sig);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "financial-second-law-impact"},
      {"execution_thermo_certified", rep.execution_thermo_certified},
      {"twap_savings_pct", rep.twap_savings_pct},
      {"second_law", Json::object({
          {"decay_rho", rep.second_law.decay_rho},
          {"round_trip_exp_work", rep.second_law.round_trip_exp_work},
          {"round_trip_perm_work", rep.second_law.round_trip_perm_work},
          {"bochner_min_eigenvalue", rep.second_law.bochner_min_eigenvalue},
          {"non_pd_kernel_min_eig", rep.second_law.non_pd_kernel_min_eig},
          {"manipulation_round_trip_work", rep.second_law.manipulation_round_trip_work},
          {"financial_second_law_holds", rep.second_law.financial_second_law_holds},
          {"non_pd_manipulation_witnessed", rep.second_law.non_pd_manipulation_witnessed},
          {"rho_sweep", to_arr(rep.second_law.rho_sweep)},
          {"dissipated_work_sweep", to_arr(rep.second_law.dissipated_work_sweep)},
      })},
      {"liquidation", Json::object({
          {"urgency_kappa", rep.liquidation.urgency_kappa},
          {"optimal_cost", rep.liquidation.optimal_cost},
          {"twap_cost", rep.liquidation.twap_cost},
          {"optimal_savings", rep.liquidation.optimal_savings},
          {"euler_lagrange_err", rep.liquidation.euler_lagrange_err},
          {"t_grid", to_arr(rep.liquidation.t_grid)},
          {"optimal_inventory", to_arr(rep.liquidation.optimal_inventory)},
          {"twap_inventory", to_arr(rep.liquidation.twap_inventory)},
      })},
  });
}

// ============================================================================
// Op 66: Hyperbolic Geometry of Intercity Mobility Systems (H^2 vs R^2)
// ============================================================================
inline Json op_hyperbolic_intercity_hierarchy(const Json& req) {
  const double step_r = std::clamp(detail::num_or(req, "shell_step_r", 2.40), 0.80, 4.00);
  const double mshift = std::clamp(detail::num_or(req, "mobius_shift", 0.35), -0.60, 0.60);
  const auto rep = urban::hyperbolic_intercity_hierarchy::audit_intercity_hyperbolic_system(step_r, mshift);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "hyperbolic-intercity-hierarchy"},
      {"intercity_hyperbolic_certified", rep.intercity_hyperbolic_certified},
      {"distortion_reduction_pct", rep.distortion_reduction_pct},
      {"geometry", Json::object({
          {"polar_vs_poincare_err", rep.geometry.polar_vs_poincare_err},
          {"mobius_isometry_err", rep.geometry.mobius_isometry_err},
          {"triangle_angle_sum", rep.geometry.triangle_angle_sum},
          {"gauss_bonnet_area", rep.geometry.gauss_bonnet_area},
          {"tree_embedding_distortion_h2", rep.geometry.tree_embedding_distortion_h2},
          {"tree_embedding_distortion_e2", rep.geometry.tree_embedding_distortion_e2},
          {"distortion_improvement_ratio", rep.geometry.distortion_improvement_ratio},
          {"radius_sweep", to_arr(rep.geometry.radius_sweep)},
          {"h2_distortion_sweep", to_arr(rep.geometry.h2_distortion_sweep)},
      })},
  });
}

// ============================================================================
// Op 67: Global BoP Spectral Stability & Multi-Bank Syndication Hypergraph
// ============================================================================
inline Json op_bop_hypergraph_systemic_risk(const Json& req) {
  const double alpha = std::clamp(detail::num_or(req, "bop_coupling", 0.75), 0.15, 0.92);
  const double wbr = std::clamp(detail::num_or(req, "bridge_weight", 0.40), 0.08, 2.20);
  const auto rep = economics::bop_hypergraph_systemic_risk::audit_global_systemic_spectra(alpha, wbr);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "bop-hypergraph-systemic-risk"},
      {"systemic_spectral_certified", rep.systemic_spectral_certified},
      {"bop_imbalances", Json::object({
          {"coupling_alpha", rep.bop_imbalances.coupling_alpha},
          {"spectral_radius", rep.bop_imbalances.spectral_radius},
          {"stability_margin", rep.bop_imbalances.stability_margin},
          {"neumann_amplification", rep.bop_imbalances.neumann_amplification},
          {"neumann_series_err", rep.bop_imbalances.neumann_series_err},
          {"consolidated_radius", rep.bop_imbalances.consolidated_radius},
          {"consolidation_increases_fragility", rep.bop_imbalances.consolidation_increases_fragility},
          {"alpha_sweep", to_arr(rep.bop_imbalances.alpha_sweep)},
          {"siri_sweep", to_arr(rep.bop_imbalances.siri_sweep)},
      })},
      {"syndicate_hypergraph", Json::object({
          {"bridge_weight", rep.syndicate_hypergraph.bridge_weight},
          {"lambda_0", rep.syndicate_hypergraph.lambda_0},
          {"fiedler_lambda2", rep.syndicate_hypergraph.fiedler_lambda2},
          {"cheeger_conductance", rep.syndicate_hypergraph.cheeger_conductance},
          {"cheeger_inequality_holds", rep.syndicate_hypergraph.cheeger_inequality_holds},
          {"trace_L", rep.syndicate_hypergraph.trace_L},
          {"w_bridge_sweep", to_arr(rep.syndicate_hypergraph.w_bridge_sweep)},
          {"fiedler_sweep", to_arr(rep.syndicate_hypergraph.fiedler_sweep)},
      })},
  });
}

// ============================================================================
// Op 68: Multidimensional Urban Zoning Mechanisms & Rochet Tropical Potentials
// ============================================================================
inline Json op_multidimensional_zoning_mechanisms(const Json& req) {
  const double twist = std::clamp(detail::num_or(req, "twist_alpha", 0.75), 0.0, 1.0);
  const auto rep = urban::multidimensional_zoning_mechanisms::audit_urban_zoning_mechanism(twist);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "multidimensional-zoning-mechanisms"},
      {"zoning_mechanism_certified", rep.zoning_mechanism_certified},
      {"rochet_zoning", Json::object({
          {"twist_param_alpha", rep.rochet_zoning.twist_param_alpha},
          {"eff_min_cycle", rep.rochet_zoning.implementable_rule.min_cycle_weight},
          {"eff_cyclically_monotone", rep.rochet_zoning.implementable_rule.cyclically_monotone},
          {"eff_max_ic_regret", rep.rochet_zoning.implementable_rule.max_ic_regret},
          {"eff_payments", to_arr(rep.rochet_zoning.implementable_rule.payments)},
          {"eff_utilities", to_arr(rep.rochet_zoning.implementable_rule.utilities)},
          {"twist_min_cycle", rep.rochet_zoning.cyclic_obstruction_rule.min_cycle_weight},
          {"twist_cyclically_monotone", rep.rochet_zoning.cyclic_obstruction_rule.cyclically_monotone},
          {"twist_max_ic_regret", rep.rochet_zoning.cyclic_obstruction_rule.max_ic_regret},
          {"twist_sweep", to_arr(rep.rochet_zoning.twist_sweep)},
          {"min_cycle_sweep", to_arr(rep.rochet_zoning.min_cycle_sweep)},
      })},
  });
}

// ============================================================================
// Op 69: Metropolitan OD Hodge Potential Landscapes & Telework Regime Shift
// ============================================================================
inline Json op_tokyo_hodge_mobility_landscapes(const Json& req) {
  const double pull_pre = std::clamp(detail::num_or(req, "cbd_pull_pre", 4.0), 1.5, 8.0);
  const double pull_post = std::clamp(detail::num_or(req, "cbd_pull_post", 1.2), 0.3, 3.5);
  const double curl_w = std::clamp(detail::num_or(req, "loop_curl_w", 1.5), 0.3, 4.0);
  const auto rep = urban::tokyo_hodge_mobility_landscapes::audit_tokyo_mobility_landscape(
      pull_pre, pull_post, curl_w);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& pre = rep.mobility_shift.pre_shock_monocentric;
  const auto& post = rep.mobility_shift.post_shock_polycentric;
  return Json::object({
      {"op", "tokyo-hodge-mobility-landscapes"},
      {"mobility_landscape_certified", rep.mobility_landscape_certified},
      {"potential_flattening_ratio", rep.mobility_shift.potential_flattening_ratio},
      {"curl_share_increase", rep.mobility_shift.curl_share_increase},
      {"pre_shock", Json::object({
          {"total_flow_energy", pre.total_flow_energy},
          {"gradient_energy", pre.gradient_energy},
          {"curl_energy", pre.curl_energy},
          {"gradient_fraction", pre.gradient_fraction},
          {"curl_fraction", pre.curl_fraction},
          {"parseval_err", pre.parseval_err},
          {"orthogonality_err", pre.orthogonality_err},
          {"div_free_curl_err", pre.div_free_curl_err},
          {"potential_variance", pre.potential_variance},
          {"max_triangle_curl", pre.max_triangle_curl},
          {"potentials", to_arr(pre.potentials)},
      })},
      {"post_shock", Json::object({
          {"total_flow_energy", post.total_flow_energy},
          {"gradient_energy", post.gradient_energy},
          {"curl_energy", post.curl_energy},
          {"gradient_fraction", post.gradient_fraction},
          {"curl_fraction", post.curl_fraction},
          {"potential_variance", post.potential_variance},
          {"potentials", to_arr(post.potentials)},
      })},
      {"telework_sweep", to_arr(rep.mobility_shift.telework_sweep)},
      {"grad_frac_sweep", to_arr(rep.mobility_shift.grad_frac_sweep)},
      {"curl_frac_sweep", to_arr(rep.mobility_shift.curl_frac_sweep)},
  });
}

// ============================================================================
// Op 70: Onsager-Casimir Macro Reciprocity & Prigogine Minimum Entropy
// ============================================================================
inline Json op_onsager_macro_reciprocity(const Json& req) {
  const double l11 = std::clamp(detail::num_or(req, "l11", 4.0), 1.5, 8.0);
  const double l22 = std::clamp(detail::num_or(req, "l22", 3.0), 1.0, 6.0);
  const double l12 = std::clamp(detail::num_or(req, "l12", 1.5), -2.0, 2.5);
  const double cb = std::clamp(detail::num_or(req, "casimir_b", 0.8), 0.0, 2.5);
  const auto rep = economics::onsager_macro_reciprocity::audit_macro_onsager_reciprocity(
      l11, l22, l12, cb);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "onsager-macro-reciprocity"},
      {"macro_onsager_certified", rep.macro_onsager_certified},
      {"entropy_reduction_pct", rep.entropy_reduction_pct},
      {"transport", Json::object({
          {"sylvester_det", rep.transport.sylvester_det},
          {"prigogine_x2_star", rep.transport.prigogine_x2_star},
          {"prigogine_j2_at_star", rep.transport.prigogine_j2_at_star},
          {"prigogine_sigma_min", rep.transport.prigogine_sigma_min},
          {"off_eq_sigma", rep.transport.off_eq_sigma},
          {"prigogine_excess_err", rep.transport.prigogine_excess_err},
          {"casimir_dissipation_err", rep.transport.casimir_dissipation_err},
          {"casimir_cross_flux_shift", rep.transport.casimir_cross_flux_shift},
          {"x2_sweep", to_arr(rep.transport.x2_sweep)},
          {"sigma_sweep", to_arr(rep.transport.sigma_sweep)},
      })},
  });
}

// ============================================================================
// Op 71: Complete vs Incomplete Asset Pricing FTAP I & II & Doob Stopping
// ============================================================================
inline Json op_martingale_pricing_ftap(const Json& req) {
  const double R = std::clamp(detail::num_or(req, "risk_free_R", 1.05), 0.95, 1.18);
  const double u = std::clamp(detail::num_or(req, "up_factor", 1.25), 1.15, 1.50);
  const double d = std::clamp(detail::num_or(req, "down_factor", 0.85), 0.65, 0.94);
  const double K = std::clamp(detail::num_or(req, "strike_K", 1.00), 0.85, 1.15);
  const auto rep = economics::martingale_pricing_ftap::audit_asset_pricing_ftap(R, u, d, K);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "martingale-pricing-ftap"},
      {"asset_pricing_certified", rep.asset_pricing_certified},
      {"market", Json::object({
          {"rn_prob_q", rep.market.rn_prob_q},
          {"complete_call_price", rep.market.complete_call_price},
          {"replication_err", rep.market.replication_err},
          {"arbitrage_profit_witness", rep.market.arbitrage_profit_witness},
          {"incomplete_call_inf", rep.market.incomplete_call_inf},
          {"incomplete_call_sup", rep.market.incomplete_call_sup},
          {"incomplete_bid_ask_width", rep.market.incomplete_bid_ask_width},
          {"doob_stopped_expectation", rep.market.doob_stopped_expectation},
          {"doob_optional_stopping_err", rep.market.doob_optional_stopping_err},
          {"qm_sweep", to_arr(rep.market.qm_sweep)},
          {"incomplete_price_sweep", to_arr(rep.market.incomplete_price_sweep)},
      })},
  });
}

// ============================================================================
// Op 72: Cooperative Municipal Cost Sharing: Shapley, Core & Nucleolus
// ============================================================================
inline Json op_cooperative_infrastructure_cost_sharing(const Json& req) {
  const double syn = std::clamp(detail::num_or(req, "hub_synergy", 12.0), 10.0, 20.0);
  const auto rep = urban::cooperative_infrastructure_cost_sharing::audit_municipal_cost_sharing(syn);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a3 = [](const std::array<double, 3>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "cooperative-infrastructure-cost-sharing"},
      {"municipal_sharing_certified", rep.municipal_sharing_certified},
      {"nucleolus_fairness_gain", rep.nucleolus_fairness_gain},
      {"game", Json::object({
          {"is_convex_supermodular", rep.game.is_convex_supermodular},
          {"efficiency_err", rep.game.efficiency_err},
          {"shapley", to_a3(rep.game.shapley)},
          {"nucleolus", to_a3(rep.game.nucleolus)},
          {"shapley_max_excess", rep.game.shapley_max_excess},
          {"nucleolus_max_excess", rep.game.nucleolus_max_excess},
          {"shapley_in_core", rep.game.shapley_in_core},
          {"nucleolus_in_core", rep.game.nucleolus_in_core},
          {"empty_core_bondareva_deficit", rep.game.empty_core_bondareva_deficit},
          {"synergy_sweep", to_arr(rep.game.synergy_sweep)},
          {"shapley_margin_sweep", to_arr(rep.game.shapley_margin_sweep)},
          {"nucleolus_margin_sweep", to_arr(rep.game.nucleolus_margin_sweep)},
      })},
  });
}

// ============================================================================
// Op 73: Pulsed Stabilizer-Dissipative Adaptive Infrastructure (ADR 0305)
// ============================================================================
inline Json op_pulsed_adaptive_infrastructure(const Json& req) {
  const double gamma = std::clamp(detail::num_or(req, "gamma_arrest", 0.85), 0.10, 0.99);
  const double p = std::clamp(detail::num_or(req, "p_resorb", 0.30), 0.0, 1.0);
  const double eb = std::clamp(detail::num_or(req, "bond_energy_kbt", 12.0), 1.0, 40.0);
  const auto rep = urban::pulsed_adaptive_infrastructure::audit_pulsed_infrastructure(gamma, p, eb);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "pulsed-adaptive-infrastructure"},
      {"relay_infrastructure_certified", rep.relay_infrastructure_certified},
      {"adaptive_efficiency_index", rep.adaptive_efficiency_index},
      {"relay", Json::object({
          {"gamma_arrest", rep.relay.gamma_arrest},
          {"p_resorb", rep.relay.p_resorb},
          {"bond_energy_kbt", rep.relay.bond_energy_kbt},
          {"idle_power_fraction", rep.relay.idle_power_fraction},
          {"idle_power_savings", rep.relay.idle_power_savings},
          {"retention_fidelity", rep.relay.retention_fidelity},
          {"recombinative_novelty", rep.relay.recombinative_novelty},
          {"relay_complexity_gain", rep.relay.relay_complexity_gain},
          {"optimal_p_resorb", rep.relay.optimal_p_resorb},
          {"optimal_complexity_gain", rep.relay.optimal_complexity_gain},
          {"snowflake_trap_gain", rep.relay.snowflake_trap_gain},
          {"tar_dissolution_gain", rep.relay.tar_dissolution_gain},
          {"bond_corridor_valid", rep.relay.bond_corridor_valid},
          {"full_three_phase_capacity", rep.relay.full_three_phase_capacity},
          {"ablate_escape_capacity", rep.relay.ablate_escape_capacity},
          {"ablate_ratchet_capacity", rep.relay.ablate_ratchet_capacity},
          {"ablate_filter_capacity", rep.relay.ablate_filter_capacity},
          {"two_phase_ablation_impossible", rep.relay.two_phase_ablation_impossible},
          {"p_sweep", to_arr(rep.relay.p_sweep)},
          {"gain_sweep", to_arr(rep.relay.gain_sweep)},
          {"retention_sweep", to_arr(rep.relay.retention_sweep)},
      })},
  });
}

// ============================================================================
// Op 74: Embodied Market Participation P1-P4 vs External GA (ADR 0306/0307)
// ============================================================================
inline Json op_embodied_market_participation(const Json& req) {
  const int cyc = std::clamp(static_cast<int>(detail::int_or(req, "horizon_cycles", 80)), 16, 160);
  const double drift = std::clamp(detail::num_or(req, "drift_rate", 0.08), 0.01, 0.30);
  const double lift = std::clamp(detail::num_or(req, "coopt_lift", 0.25), 0.05, 0.60);
  const auto rep = economics::embodied_market_participation::audit_embodied_markets(cyc, drift, lift);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& pa = rep.participation;
  return Json::object({
      {"op", "embodied-market-participation"},
      {"embodied_markets_certified", rep.embodied_markets_certified},
      {"participation", Json::object({
          {"full_complexity", pa.full_embodied.final_complexity},
          {"full_betti", static_cast<double>(pa.full_embodied.final_betti)},
          {"full_polling", pa.full_embodied.external_polling_cost},
          {"ga_complexity", pa.external_ga.final_complexity},
          {"ga_betti", static_cast<double>(pa.external_ga.final_betti)},
          {"ga_polling", pa.external_ga.external_polling_cost},
          {"script_complexity", pa.direct_script.final_complexity},
          {"ablate_p1_complexity", pa.ablate_p1.final_complexity},
          {"ablate_p2_complexity", pa.ablate_p2.final_complexity},
          {"ablate_p3_complexity", pa.ablate_p3.final_complexity},
          {"ablate_p4_complexity", pa.ablate_p4.final_complexity},
          {"ablate_p3_rh_leak", pa.ablate_p3.reward_hacking_leak},
          {"polling_savings_vs_ga", pa.polling_savings_vs_ga},
          {"frontier_escape_ratio", pa.frontier_escape_ratio},
          {"four_way_ablation_verified", pa.four_way_ablation_verified},
          {"reward_hacking_closure_necessary", pa.reward_hacking_closure_necessary},
          {"coopt_escapes_static_optimum", pa.coopt_escapes_static_optimum},
          {"cycle_axis", to_arr(pa.cycle_axis)},
          {"full_trajectory", to_arr(pa.full_trajectory)},
          {"no_p4_trajectory", to_arr(pa.no_p4_trajectory)},
          {"ga_trajectory", to_arr(pa.ga_trajectory)},
      })},
  });
}

// ============================================================================
// Op 75: Cotranscriptional Dual-Language Urban Zoning (ADR 0279)
// ============================================================================
inline Json op_cotranscriptional_code_zoning(const Json& req) {
  const double s0 = std::clamp(detail::num_or(req, "slippage_s0", 2.0), 0.5, 10.0);
  const double alpha = std::clamp(detail::num_or(req, "rescue_alpha", 4.0), 0.1, 10.0);
  const double bias = std::clamp(detail::num_or(req, "forward_bias", 3.0), 1.1, 8.0);
  const auto rep = urban::cotranscriptional_code_zoning::audit_cotranscriptional_zoning(s0, alpha, bias);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& df = rep.dual_field;
  return Json::object({
      {"op", "cotranscriptional-code-zoning"},
      {"dual_zoning_certified", rep.dual_zoning_certified},
      {"dual_field", Json::object({
          {"q_high_drive", df.q_high_drive},
          {"q_low_drive", df.q_low_drive},
          {"delta_q_rescue", df.delta_q_rescue},
          {"delta_q_repress", df.delta_q_repress},
          {"sign_reversal_certified", df.sign_reversal_certified},
          {"plaquette_affinity", df.plaquette_affinity},
          {"hodge_grad_energy", df.hodge_grad_energy},
          {"hodge_curl_energy", df.hodge_curl_energy},
          {"hodge_parseval_err", df.hodge_parseval_err},
          {"tur_product", df.tur_product},
          {"braid_commutator_frobenius_sq", df.braid_commutator_frobenius_sq},
          {"soft_clip_erasure_bits", df.soft_clip_erasure_bits},
          {"alpha_sweep", to_arr(df.alpha_sweep)},
          {"delta_q_sweep", to_arr(df.delta_q_sweep)},
      })},
  });
}

// ============================================================================
// Op 76: Metapopulation Coupling Window & Innovation Arenas (ADR 0306 v2.0)
// ============================================================================
inline Json op_metapopulation_innovation_arenas(const Json& req) {
  const double d_edge = std::clamp(detail::num_or(req, "d_edge", 0.40), 0.02, 1.50);
  const double mu = std::clamp(detail::num_or(req, "extinction_mu", 0.30), 0.05, 0.80);
  const double dr = std::clamp(detail::num_or(req, "niche_heterogeneity", 1.60), 0.60, 3.00);
  const double kr = std::clamp(detail::num_or(req, "k_rxn", 1.20), 0.20, 4.00);
  const auto rep = economics::metapopulation_innovation_arenas::audit_innovation_arenas(d_edge, mu, dr, kr);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ar = rep.arena;
  return Json::object({
      {"op", "metapopulation-innovation-arenas"},
      {"innovation_arenas_certified", rep.innovation_arenas_certified},
      {"arena", Json::object({
          {"d_min", ar.d_min},
          {"d_max", ar.d_max},
          {"window_width", ar.window_width},
          {"inside_coupling_window", ar.inside_coupling_window},
          {"persistence_score", ar.persistence_score},
          {"niche_diversity_score", ar.niche_diversity_score},
          {"joint_generativity_score", ar.joint_generativity_score},
          {"optimal_d_midpoint", ar.optimal_d_midpoint},
          {"damkohler_lock", ar.damkohler_lock},
          {"catalytic_snr", ar.catalytic_snr},
          {"all_kinetic_criteria_met", ar.all_kinetic_criteria_met},
          {"d_sweep", to_arr(ar.d_sweep)},
          {"persistence_sweep", to_arr(ar.persistence_sweep)},
          {"diversity_sweep", to_arr(ar.diversity_sweep)},
          {"joint_sweep", to_arr(ar.joint_sweep)},
      })},
  });
}

// ============================================================================
// Op 77: AI Alignment & One-Sided Capability Mechanism Design (arXiv:2609.01595)
// ============================================================================
inline Json op_ai_alignment_incentive_markets(const Json& req) {
  const double cH = std::clamp(detail::num_or(req, "effort_cost_cH", 2.0), 0.25, 4.0);
  const double rho = std::clamp(detail::num_or(req, "drift_rent_rho", 3.0), 0.50, 6.0);
  const double vH = std::clamp(detail::num_or(req, "high_value_vH", 12.0), 6.0, 24.0);
  const auto rep = economics::ai_alignment_incentive_markets::audit_alignment_markets(cH, rho, vH);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& m = rep.mechanism;
  return Json::object({
      {"op", "ai-alignment-incentive-markets"},
      {"alignment_market_certified", rep.alignment_market_certified},
      {"mechanism", Json::object({
          {"opt_transfers", to_a4(m.opt_transfers)},
          {"opt_utilities", to_a4(m.opt_utilities)},
          {"max_one_sided_ic_regret", m.max_one_sided_ic_regret},
          {"naive_sandbagging_regret", m.naive_sandbagging_regret},
          {"sandbagging_info_rent", m.sandbagging_info_rent},
          {"principal_net_surplus", m.principal_net_surplus},
          {"pooling_surplus", m.pooling_surplus},
          {"surplus_gain_over_pooling", m.surplus_gain_over_pooling},
          {"counterfeiting_blocked", m.counterfeiting_blocked},
          {"nested_cyclical_monotone", m.nested_cyclical_monotone},
          {"cH_sweep", to_arr(m.cH_sweep)},
          {"info_rent_sweep", to_arr(m.info_rent_sweep)},
          {"principal_surplus_sweep", to_arr(m.principal_surplus_sweep)},
      })},
  });
}

// ============================================================================
// Op 78: Leakage-Proof Auctions vs Eavesdropping FPA (arXiv:2511.00715)
// ============================================================================
inline Json op_information_leakage_auctions(const Json& req) {
  const double lam = std::clamp(detail::num_or(req, "leakage_prob", 0.60), 0.0, 1.0);
  const double r = std::clamp(detail::num_or(req, "reserve_price", 0.50), 0.0, 0.95);
  const auto rep = economics::information_leakage_auctions::audit_leakage_auctions(lam, r);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& l = rep.leakage;
  return Json::object({
      {"op", "information-leakage-auctions"},
      {"leakage_auction_certified", rep.leakage_auction_certified},
      {"leakage", Json::object({
          {"vickrey_revenue", l.vickrey_revenue},
          {"fpa_revenue", l.fpa_revenue},
          {"myerson_lp_revenue", l.myerson_lp_revenue},
          {"leakage_revenue_loss_fpa", l.leakage_revenue_loss_fpa},
          {"reserve_lift_over_vickrey", l.reserve_lift_over_vickrey},
          {"fpa_efficiency", l.fpa_efficiency},
          {"vickrey_efficiency", l.vickrey_efficiency},
          {"vickrey_leakage_invariant", l.vickrey_leakage_invariant},
          {"myerson_dominates_fpa", l.myerson_dominates_fpa},
          {"lambda_sweep", to_arr(l.lambda_sweep)},
          {"fpa_rev_sweep", to_arr(l.fpa_rev_sweep)},
          {"vickrey_rev_sweep", to_arr(l.vickrey_rev_sweep)},
          {"myerson_rev_sweep", to_arr(l.myerson_rev_sweep)},
      })},
  });
}

// ============================================================================
// Op 79: Nonequilibrium Yard-Sale Wealth Condensation & Pareto Tails
// ============================================================================
inline Json op_yard_sale_wealth_condensation(const Json& req) {
  const double tau = std::clamp(detail::num_or(req, "tax_tau", 0.50), 0.0, 2.0);
  const double s2 = std::clamp(detail::num_or(req, "sigma_sq", 0.50), 0.10, 2.0);
  const double zeta = std::clamp(detail::num_or(req, "oligarchy_zeta", 0.25), 0.05, 1.0);
  const auto rep = economics::yard_sale_wealth_condensation::audit_yard_sale_condensation(tau, s2, zeta);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& c = rep.condensation;
  return Json::object({
      {"op", "yard-sale-wealth-condensation"},
      {"wealth_condensation_certified", rep.wealth_condensation_certified},
      {"condensation", Json::object({
          {"pareto_alpha", c.pareto_alpha},
          {"pareto_gini", c.pareto_gini},
          {"condensed_share", c.condensed_share},
          {"subcritical_condensed_share", c.subcritical_condensed_share},
          {"total_wealth_conservation_err", c.total_wealth_conservation_err},
          {"condensation_prevented", c.condensation_prevented},
          {"tau_sweep", to_arr(c.tau_sweep)},
          {"gini_sweep", to_arr(c.gini_sweep)},
          {"condensed_sweep", to_arr(c.condensed_sweep)},
      })},
  });
}

// ============================================================================
// Op 80: Variational Lagrange-d'Alembert Urban Population Redistribution
// ============================================================================
inline Json op_lagrangian_population_redistribution(const Json& req) {
  const double m = std::clamp(detail::num_or(req, "mass_m", 1.0), 0.25, 4.0);
  const double k = std::clamp(detail::num_or(req, "stiffness_k", 4.0), 0.50, 9.0);
  const double g = std::clamp(detail::num_or(req, "damping_gamma", 4.0), 0.25, 12.0);
  const double T = std::clamp(detail::num_or(req, "env_temp", 2.0), 0.50, 5.0);
  const double q0 = std::clamp(detail::num_or(req, "init_q0", 3.0), 0.50, 6.0);
  const auto rep = urban::lagrangian_population_redistribution::audit_lagrangian_redistribution(m, k, g, T, q0);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& mc = rep.mechanics;
  return Json::object({
      {"op", "lagrangian-population-redistribution"},
      {"lagrangian_mobility_certified", rep.lagrangian_mobility_certified},
      {"mechanics", Json::object({
          {"init_energy_E0", mc.init_energy_E0},
          {"critical_gamma", mc.critical_gamma},
          {"damping_ratio_zeta", mc.damping_ratio_zeta},
          {"asymptotic_entropy_dS", mc.asymptotic_entropy_dS},
          {"final_q", mc.final_q},
          {"final_energy", mc.final_energy},
          {"final_entropy", mc.final_entropy},
          {"first_law_conservation_err", mc.first_law_conservation_err},
          {"second_law_monotone", mc.second_law_monotone},
          {"critically_damped_regime", mc.critically_damped_regime},
          {"time_axis", to_arr(mc.time_axis)},
          {"q_trajectory", to_arr(mc.q_trajectory)},
          {"energy_trajectory", to_arr(mc.energy_trajectory)},
          {"entropy_heat_trajectory", to_arr(mc.entropy_heat_trajectory)},
      })},
  });
}

// ============================================================================
// Op 81: Unbalanced Optimal Transport (Hellinger-Kantorovich Migration)
// ============================================================================
inline Json op_unbalanced_migration_transport(const Json& req) {
  const double eps = std::clamp(detail::num_or(req, "eps", 0.25), 0.05, 1.50);
  const double tau = std::clamp(detail::num_or(req, "tau_kl", 1.00), 0.10, 6.00);
  const double gs = std::clamp(detail::num_or(req, "growth_scale", 1.50), 0.60, 2.50);
  const auto rep = urban::unbalanced_migration_transport::audit_unbalanced_migration(eps, tau, gs);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& u = rep.uot;
  return Json::object({
      {"op", "unbalanced-migration-transport"},
      {"unbalanced_migration_certified", rep.unbalanced_migration_certified},
      {"uot", Json::object({
          {"total_mass_a", u.total_mass_a},
          {"total_mass_b", u.total_mass_b},
          {"transported_mass", u.transported_mass},
          {"primal_cost", u.primal_cost},
          {"dual_value", u.dual_value},
          {"duality_gap", u.duality_gap},
          {"kkt_marginal_residual", u.kkt_marginal_residual},
          {"exact_diag_plan", u.exact_diag_plan},
          {"exact_hellinger_geom_mean", u.exact_hellinger_geom_mean},
          {"tau_sweep", to_arr(u.tau_sweep)},
          {"mass_sweep", to_arr(u.mass_sweep)},
          {"primal_sweep", to_arr(u.primal_sweep)},
      })},
  });
}

// ============================================================================
// Op 82: Temporal vs Cross-Sectional Urban Scaling Non-Ergodicity
// ============================================================================
inline Json op_temporal_vs_cross_sectional_scaling(const Json& req) {
  const double bl = std::clamp(detail::num_or(req, "beta_long_true", 0.95), 0.60, 1.30);
  const double gc = std::clamp(detail::num_or(req, "gamma_confound", 0.20), -0.30, 0.50);
  const double gs = std::clamp(detail::num_or(req, "growth_shock", 0.25), 0.05, 0.60);
  const auto rep = urban::temporal_vs_cross_sectional_scaling::audit_temporal_scaling(bl, gc, gs);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& s = rep.scaling;
  return Json::object({
      {"op", "temporal-vs-cross-sectional-scaling"},
      {"temporal_scaling_certified", rep.temporal_scaling_certified},
      {"scaling", Json::object({
          {"beta_cross_ols", s.beta_cross_ols},
          {"beta_long_fe", s.beta_long_fe},
          {"ergodicity_bias", s.ergodicity_bias},
          {"cov_var_ratio", s.cov_var_ratio},
          {"bias_identity_err", s.bias_identity_err},
          {"fe_recovery_err", s.fe_recovery_err},
          {"spurious_superlinear_paradox", s.spurious_superlinear_paradox},
          {"gamma_sweep", to_arr(s.gamma_sweep)},
          {"beta_cross_sweep", to_arr(s.beta_cross_sweep)},
          {"beta_fe_sweep", to_arr(s.beta_fe_sweep)},
      })},
  });
}

// ============================================================================
// Op 83: Categorical Fenchel-Rockafellar Market Clearing (arXiv:2603.09429)
// ============================================================================
inline Json op_fenchel_rockafellar_market_clearing(const Json& req) {
  const double a1 = std::clamp(detail::num_or(req, "a1", 2.0), 0.5, 10.0);
  const double a2 = std::clamp(detail::num_or(req, "a2", 4.0), 0.5, 10.0);
  const double kap = std::clamp(detail::num_or(req, "kappa", 1.0), 0.1, 8.0);
  const double d1 = std::clamp(detail::num_or(req, "d1", 5.0), 0.0, 12.0);
  const double d2 = std::clamp(detail::num_or(req, "d2", 1.0), -6.0, 6.0);
  const auto rep = economics::fenchel_rockafellar_market_clearing::audit_fenchel_market_clearing(a1, a2, kap, d1, d2);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a2 = [](const std::array<double, 2>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& d = rep.duality;
  return Json::object({
      {"op", "fenchel-rockafellar-market-clearing"},
      {"market_clearing_certified", rep.market_clearing_certified},
      {"duality", Json::object({
          {"x_star", to_a2(d.x_star)},
          {"y_dual_star", to_a2(d.y_dual_star)},
          {"primal_opt", d.primal_opt},
          {"dual_opt", d.dual_opt},
          {"duality_gap", d.duality_gap},
          {"fenchel_young_err_f", d.fenchel_young_err_f},
          {"fenchel_young_err_g", d.fenchel_young_err_g},
          {"biconjugate_involution_err", d.biconjugate_involution_err},
          {"lax_monoidal_additivity_err", d.lax_monoidal_additivity_err},
          {"kappa_sweep", to_arr(d.kappa_sweep)},
          {"primal_sweep", to_arr(d.primal_sweep)},
          {"dual_sweep", to_arr(d.dual_sweep)},
      })},
  });
}

// ============================================================================
// Op 84: Zipf-Heaps Tour Scaling & Proximal-Distal Urban Segregation
// ============================================================================
inline Json op_proximal_distal_segregation_tours(const Json& req) {
  const double z = std::clamp(detail::num_or(req, "zipf_zeta", 1.25), 1.05, 2.50);
  const double wd = std::clamp(detail::num_or(req, "distal_weight", 0.30), 0.0, 0.75);
  const double wm = std::clamp(detail::num_or(req, "medial_weight", 0.30), 0.05, 0.50);
  const auto rep = urban::proximal_distal_segregation_tours::audit_segregation_tours(z, wd, wm);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& t = rep.tours;
  return Json::object({
      {"op", "proximal-distal-segregation-tours"},
      {"segregation_tours_certified", rep.segregation_tours_certified},
      {"tours", Json::object({
          {"heaps_gamma", t.heaps_gamma},
          {"zipf_heaps_product_err", t.zipf_heaps_product_err},
          {"expected_unique_n20", t.expected_unique_n20},
          {"sublinear_ratio_n20", t.sublinear_ratio_n20},
          {"proximal_weight", t.proximal_weight},
          {"experienced_segregation", t.experienced_segregation},
          {"distal_mixing_gain", t.distal_mixing_gain},
          {"mixing_identity_err", t.mixing_identity_err},
          {"trip_n_axis", to_arr(t.trip_n_axis)},
          {"unique_locations_curve", to_arr(t.unique_locations_curve)},
          {"distal_w_sweep", to_arr(t.distal_w_sweep)},
          {"segregation_sweep", to_arr(t.segregation_sweep)},
      })},
  });
}

// ============================================================================
// Op 85: Directed Magnetic Cellular Sheaf Traffic Forecasting
// ============================================================================
inline Json op_directed_traffic_sheaf_forecast(const Json& req) {
  const double th = std::clamp(detail::num_or(req, "twist_theta", 0.7853981633974483), 0.0, 1.5707963267948966);
  const auto rep = urban::directed_traffic_sheaf_forecast::audit_directed_traffic_sheaf(th);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& s = rep.sheaf;
  return Json::object({
      {"op", "directed-traffic-sheaf-forecast"},
      {"directed_sheaf_certified", rep.directed_sheaf_certified},
      {"sheaf", Json::object({
          {"eigenvalues", to_a4(s.eigenvalues)},
          {"lambda_min", s.lambda_min},
          {"lambda_max", s.lambda_max},
          {"spectral_trace", s.spectral_trace},
          {"spectral_det", s.spectral_det},
          {"trivial_lambda_min", s.trivial_lambda_min},
          {"rayleigh_verification_err", s.rayleigh_verification_err},
          {"residual_energy_t3", s.residual_energy_t3},
          {"oversmoothing_prevented", s.oversmoothing_prevented},
          {"theta_sweep", to_arr(s.theta_sweep)},
          {"lambda_min_sweep", to_arr(s.lambda_min_sweep)},
          {"det_sweep", to_arr(s.det_sweep)},
      })},
  });
}

// ============================================================================
// Op 86: PDMP Jump-Process Crowd Evacuation & Propagation of Chaos
// ============================================================================
inline Json op_jump_process_crowd_evacuation(const Json& req) {
  const double lin = std::clamp(detail::num_or(req, "lambda_in", 3.0), 0.2, 8.0);
  const double lout = std::clamp(detail::num_or(req, "lambda_out", 1.0), 0.2, 8.0);
  const double p0 = std::clamp(detail::num_or(req, "p0", 0.25), 0.05, 0.95);
  const int pop = std::clamp(static_cast<int>(detail::int_or(req, "population_N", 100)), 10, 1000);
  const auto rep = urban::jump_process_crowd_evacuation::audit_crowd_evacuation(lin, lout, p0, pop);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& p = rep.pdmp;
  return Json::object({
      {"op", "jump-process-crowd-evacuation"},
      {"crowd_evacuation_certified", rep.crowd_evacuation_certified},
      {"pdmp", Json::object({
          {"p_star", p.p_star},
          {"spectral_gap", p.spectral_gap},
          {"finite_n_variance", p.finite_n_variance},
          {"scaled_fluctuation_const", p.scaled_fluctuation_const},
          {"entropic_chaos_bound", p.entropic_chaos_bound},
          {"kl_t0", p.kl_t0},
          {"kl_t1", p.kl_t1},
          {"kl_contraction_ratio", p.kl_contraction_ratio},
          {"log_sobolev_decay_holds", p.log_sobolev_decay_holds},
          {"chaos_scaling_exact", p.chaos_scaling_exact},
          {"n_sweep", to_arr(p.n_sweep)},
          {"var_sweep", to_arr(p.var_sweep)},
          {"time_axis", to_arr(p.time_axis)},
          {"p_trajectory", to_arr(p.p_trajectory)},
      })},
  });
}

// ============================================================================
// Op 87: Model-Free Robust Option Bounds via Martingale Optimal Transport
// ============================================================================
inline Json op_robust_option_mot_bounds(const Json& req) {
  const double w = std::clamp(detail::num_or(req, "tail_weight", 0.125), 0.05, 0.25);
  const auto rep = economics::robust_option_mot_bounds::audit_robust_mot_bounds(w);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& m = rep.mot;
  return Json::object({
      {"op", "robust-option-mot-bounds"},
      {"mot_bounds_certified", rep.mot_bounds_certified},
      {"mot", Json::object({
          {"var_mu", m.var_mu},
          {"var_nu", m.var_nu},
          {"variance_swap_exact", m.variance_swap_exact},
          {"variance_swap_invariance_err", m.variance_swap_invariance_err},
          {"martingale_mean_err", m.martingale_mean_err},
          {"straddle_mot_inf", m.straddle_mot_inf},
          {"straddle_mot_sup", m.straddle_mot_sup},
          {"straddle_band_width", m.straddle_band_width},
          {"t_max", m.t_max},
          {"convex_order_holds", m.convex_order_holds},
          {"t_sweep", to_arr(m.t_sweep)},
          {"straddle_sweep", to_arr(m.straddle_sweep)},
          {"varswap_sweep", to_arr(m.varswap_sweep)},
      })},
  });
}

// ============================================================================
// Op 88: Bayesian Persuasion & Stress-Test Information Design (Kamenica-Gentzkow)
// ============================================================================
inline Json op_information_design_stress_tests(const Json& req) {
  const double mu = std::clamp(detail::num_or(req, "prior_mu0", 0.30), 0.05, 0.95);
  const double th = std::clamp(detail::num_or(req, "threshold_theta", 0.50), 0.20, 0.85);
  const auto rep = economics::information_design_stress_tests::audit_stress_test_design(mu, th);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& p = rep.persuasion;
  return Json::object({
      {"op", "information-design-stress-tests"},
      {"stress_test_certified", rep.stress_test_certified},
      {"persuasion", Json::object({
          {"no_disclosure_val", p.no_disclosure_val},
          {"full_disclosure_val", p.full_disclosure_val},
          {"optimal_cav_val", p.optimal_cav_val},
          {"persuasion_gain_over_full", p.persuasion_gain_over_full},
          {"persuasion_gain_over_none", p.persuasion_gain_over_none},
          {"bayes_plausibility_err", p.bayes_plausibility_err},
          {"insolvent_pass_prob", p.insolvent_pass_prob},
          {"strictly_improves_transparency", p.strictly_improves_transparency},
          {"mu_sweep", to_arr(p.mu_sweep)},
          {"cav_sweep", to_arr(p.cav_sweep)},
          {"full_sweep", to_arr(p.full_sweep)},
          {"none_sweep", to_arr(p.none_sweep)},
      })},
  });
}

// ============================================================================
// Op 89: Bimatrix LCP & Lemke-Howson Odd-Index Nash Equilibria
// ============================================================================
inline Json op_tropical_bimatrix_nash_equilibria(const Json& req) {
  const double s = std::clamp(detail::num_or(req, "synergy_s", 3.0), 1.1, 10.0);
  const auto rep = economics::tropical_bimatrix_nash_equilibria::audit_bimatrix_nash(s);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& l = rep.lcp;
  return Json::object({
      {"op", "tropical-bimatrix-nash-equilibria"},
      {"nash_lcp_certified", rep.nash_lcp_certified},
      {"lcp", Json::object({
          {"nash_count", static_cast<double>(l.nash_count)},
          {"index_sum", static_cast<double>(l.index_sum)},
          {"nash_count_odd", l.nash_count_odd},
          {"mixed_payoff_each", l.mixed_payoff_each},
          {"pure_total_welfare", l.pure_total_welfare},
          {"mixed_total_welfare", l.mixed_total_welfare},
          {"coordination_loss", l.coordination_loss},
          {"mixed_poa_ratio", l.mixed_poa_ratio},
          {"lcp_complementarity_err", l.lcp_complementarity_err},
          {"indifference_err", l.indifference_err},
          {"s_sweep", to_arr(l.s_sweep)},
          {"mixed_welfare_sweep", to_arr(l.mixed_welfare_sweep)},
          {"poa_sweep", to_arr(l.poa_sweep)},
      })},
  });
}

// ============================================================================
// Op 90: Pontryagin Maximum Principle Symplectic Ramsey Turnpike
// ============================================================================
inline Json op_hamiltonian_ramsey_turnpike(const Json& req) {
  const double rho = std::clamp(detail::num_or(req, "discount_rho", 2.0), 0.0, 6.0);
  const double a = std::clamp(detail::num_or(req, "drift_a", 1.0), 0.0, 3.0);
  const double c = std::clamp(detail::num_or(req, "costate_c", 4.0), 0.5, 9.0);
  const double k0 = std::clamp(detail::num_or(req, "init_k0", 4.0), 0.5, 10.0);
  const auto rep = economics::hamiltonian_ramsey_turnpike::audit_ramsey_turnpike(rho, a, c, k0);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& p = rep.pontryagin;
  return Json::object({
      {"op", "hamiltonian-ramsey-turnpike"},
      {"ramsey_turnpike_certified", rep.ramsey_turnpike_certified},
      {"pontryagin", Json::object({
          {"trace_M", p.trace_M},
          {"det_M", p.det_M},
          {"mu_unstable", p.mu_unstable},
          {"mu_stable", p.mu_stable},
          {"saddle_feedback_slope", p.saddle_feedback_slope},
          {"saddle_eigen_residual", p.saddle_eigen_residual},
          {"turnpike_k_t2", p.turnpike_k_t2},
          {"off_manifold_div_ratio", p.off_manifold_div_ratio},
          {"undiscounted_H_err", p.undiscounted_H_err},
          {"time_axis", to_arr(p.time_axis)},
          {"turnpike_k_traj", to_arr(p.turnpike_k_traj)},
          {"off_manifold_k_traj", to_arr(p.off_manifold_k_traj)},
      })},
  });
}

// ============================================================================
// Op 91: Persistent Network Resilience via Bottleneck Stability Theorem
// ============================================================================
inline Json op_persistent_network_resilience_bounds(const Json& req) {
  const double eps = std::clamp(detail::num_or(req, "noise_eps", 0.60), 0.05, 2.50);
  const auto rep = urban::persistent_network_resilience_bounds::audit_persistent_resilience(eps);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& s = rep.stability;
  return Json::object({
      {"op", "persistent-network-resilience-bounds"},
      {"resilience_stability_certified", rep.resilience_stability_certified},
      {"stability", Json::object({
          {"linf_perturbation", s.linf_perturbation},
          {"base_total_persistence", s.base_total_persistence},
          {"perturbed_total_persistence", s.perturbed_total_persistence},
          {"exact_bottleneck_dist", s.exact_bottleneck_dist},
          {"exact_wasserstein1_dist", s.exact_wasserstein1_dist},
          {"stability_ratio", s.stability_ratio},
          {"stability_theorem_holds", s.stability_theorem_holds},
          {"tight_bound_attained", s.tight_bound_attained},
          {"eps_sweep", to_arr(s.eps_sweep)},
          {"bottleneck_sweep", to_arr(s.bottleneck_sweep)},
          {"linf_sweep", to_arr(s.linf_sweep)},
      })},
  });
}

// ============================================================================
// Op 92: Day-Milgrom Core-Selecting Combinatorial Land/Spectrum Auctions
// ============================================================================
inline Json op_spectrum_land_core_auctions(const Json& req) {
  const double vl = std::clamp(detail::num_or(req, "v_local", 6.0), 4.0, 12.0);
  const double vb = std::clamp(detail::num_or(req, "v_bundle", 10.0), vl, 2.0 * vl - 0.25);
  const auto rep = urban::spectrum_land_core_auctions::audit_land_core_auctions(vl, vb);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& c = rep.core_auction;
  return Json::object({
      {"op", "spectrum-land-core-auctions"},
      {"land_core_certified", rep.land_core_certified},
      {"core_auction", Json::object({
          {"efficient_welfare", c.efficient_welfare},
          {"vcg_payment_each", c.vcg_payment_each},
          {"vcg_total_revenue", c.vcg_total_revenue},
          {"vcg_core_blocking_deficit", c.vcg_core_blocking_deficit},
          {"vcg_in_core", c.vcg_in_core},
          {"core_payment_each", c.core_payment_each},
          {"core_total_revenue", c.core_total_revenue},
          {"core_blocking_deficit", c.core_blocking_deficit},
          {"nearest_vcg_in_core", c.nearest_vcg_in_core},
          {"core_revenue_lift", c.core_revenue_lift},
          {"max_shading_incentive", c.max_shading_incentive},
          {"vcg_collapse_at_equal_v", c.vcg_collapse_at_equal_v},
          {"vb_sweep", to_arr(c.vb_sweep)},
          {"vcg_rev_sweep", to_arr(c.vcg_rev_sweep)},
          {"core_rev_sweep", to_arr(c.core_rev_sweep)},
      })},
  });
}

// ============================================================================
// Op 93: Rare Crisis Escapes via Freidlin-Wentzell Quasipotential & Kramers
// ============================================================================
inline Json op_rare_crisis_escape_rates(const Json& req) {
  const double a = std::clamp(detail::num_or(req, "stiffness_a", 4.0), 1.0, 12.0);
  const double eps = std::clamp(detail::num_or(req, "noise_eps", 1.0), 0.35, 2.5);
  const auto rep = economics::rare_crisis_escape_rates::audit_crisis_escape(a, eps);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& f = rep.fw;
  return Json::object({
      {"op", "rare-crisis-escape-rates"},
      {"crisis_escape_certified", rep.crisis_escape_certified},
      {"fw", Json::object({
          {"barrier_height", f.barrier_height},
          {"quasipotential_V", f.quasipotential_V},
          {"well_curvature", f.well_curvature},
          {"saddle_curvature", f.saddle_curvature},
          {"kramers_prefactor", f.kramers_prefactor},
          {"kramers_escape_time", f.kramers_escape_time},
          {"log_escape_halving_ratio", f.log_escape_halving_ratio},
          {"arrhenius_slope_err", f.arrhenius_slope_err},
          {"instanton_action_exact", f.instanton_action_exact},
          {"eps_sweep", to_arr(f.eps_sweep)},
          {"log_tau_sweep", to_arr(f.log_tau_sweep)},
          {"inv_eps_sq_sweep", to_arr(f.inv_eps_sq_sweep)},
      })},
  });
}

// ============================================================================
// Op 94: Heterogeneous Urban Commuting via Rank-2 Graphon Mean-Field Games
// ============================================================================
inline Json op_heterogeneous_graphon_commuting(const Json& req) {
  const double wi = std::clamp(detail::num_or(req, "w_in", 0.80), 0.10, 1.0);
  const double wo = std::clamp(detail::num_or(req, "w_out", 0.20), 0.0, wi);
  const double b = std::clamp(detail::num_or(req, "coupling_beta", 0.50), 0.05, 0.90);
  const double hc = std::clamp(detail::num_or(req, "h_core", 4.0), 1.0, 10.0);
  const double hp = std::clamp(detail::num_or(req, "h_periph", 2.0), 0.5, hc);
  const auto rep = urban::heterogeneous_graphon_commuting::audit_graphon_commuting(wi, wo, b, hc, hp);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& g = rep.graphon;
  return Json::object({
      {"op", "heterogeneous-graphon-commuting"},
      {"graphon_commuting_certified", rep.graphon_commuting_certified},
      {"graphon", Json::object({
          {"lambda_plus", g.lambda_plus},
          {"lambda_minus", g.lambda_minus},
          {"contraction_rate", g.contraction_rate},
          {"banach_contraction", g.banach_contraction},
          {"eq_core", g.eq_exact[0]},
          {"eq_periph", g.eq_exact[1]},
          {"eq_symmetric_mean", g.eq_symmetric_mean},
          {"eq_polarization_gap", g.eq_polarization_gap},
          {"fixed_point_residual", g.fixed_point_residual},
          {"picard_convergence_err", g.picard_convergence_err},
          {"beta_sweep", to_arr(g.beta_sweep)},
          {"core_eq_sweep", to_arr(g.core_eq_sweep)},
          {"gap_sweep", to_arr(g.gap_sweep)},
      })},
  });
}

// ============================================================================
// Op 95: Cramer-Sanov Large Deviations & Chernoff Portfolio Tail Risk
// ============================================================================
inline Json op_cramer_sanov_tail_risk(const Json& req) {
  const double p = std::clamp(detail::num_or(req, "base_prob_p", 0.25), 0.05, 0.70);
  const double x = std::clamp(detail::num_or(req, "threshold_x", 0.50), p + 0.05, 0.95);
  const int n = std::clamp(static_cast<int>(detail::int_or(req, "sample_n", 20)), 8, 40);
  const auto rep = economics::cramer_sanov_tail_risk::audit_cramer_tail_risk(p, x, n);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double xval : v) arr.emplace_back(xval);
    return Json(std::move(arr));
  };
  const auto& c = rep.cramer;
  return Json::object({
      {"op", "cramer-sanov-tail-risk"},
      {"tail_risk_certified", rep.tail_risk_certified},
      {"cramer", Json::object({
          {"optimal_tilt_theta", c.optimal_tilt_theta},
          {"cramer_rate_I", c.cramer_rate_I},
          {"sanov_kl_rate", c.sanov_kl_rate},
          {"cramer_sanov_err", c.cramer_sanov_err},
          {"pinsker_lower_bound", c.pinsker_lower_bound},
          {"pinsker_holds", c.pinsker_holds},
          {"exact_binomial_tail", c.exact_binomial_tail},
          {"chernoff_upper_bound", c.chernoff_upper_bound},
          {"chernoff_bound_holds", c.chernoff_bound_holds},
          {"x_sweep", to_arr(c.x_sweep)},
          {"cramer_sweep", to_arr(c.cramer_sweep)},
          {"pinsker_sweep", to_arr(c.pinsker_sweep)},
      })},
  });
}

// ============================================================================
// Op 96: Participatory Budgeting Impossibility: Arrow, Sen, Gibbard & Black
// ============================================================================
inline Json op_participatory_budgeting_impossibility(const Json& req) {
  const double p0 = std::clamp(detail::num_or(req, "peak0", 1.0), 0.0, 12.0);
  const double p1 = std::clamp(detail::num_or(req, "peak1", 4.0), 0.0, 12.0);
  const double p2 = std::clamp(detail::num_or(req, "peak2", 9.0), 0.0, 12.0);
  const auto rep = urban::participatory_budgeting_impossibility::audit_participatory_budgeting(p0, p1, p2);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& sc = rep.social_choice;
  return Json::object({
      {"op", "participatory-budgeting-impossibility"},
      {"social_choice_certified", rep.social_choice_certified},
      {"social_choice", Json::object({
          {"condorcet_cycle_detected", sc.condorcet_cycle_detected},
          {"sen_cycle_length", static_cast<double>(sc.sen_cycle_length)},
          {"sen_liberal_paradox_witnessed", sc.sen_liberal_paradox_witnessed},
          {"borda_manipulator_gain", static_cast<double>(sc.borda_manipulator_gain)},
          {"gibbard_manipulation_witnessed", sc.gibbard_manipulation_witnessed},
          {"black_median_outcome", sc.black_median_outcome},
          {"black_max_manipulation_gain", sc.black_max_manipulation_gain},
          {"black_condorcet_winner_verified", sc.black_condorcet_winner_verified},
          {"mean_rule_manipulation_gain", sc.mean_rule_manipulation_gain},
          {"report_sweep", to_arr(sc.report_sweep)},
          {"median_utility_sweep", to_arr(sc.median_utility_sweep)},
          {"mean_utility_sweep", to_arr(sc.mean_utility_sweep)},
      })},
  });
}

// ============================================================================
// Op 97: Discrete Exterior Calculus (DEC) Urban Heat-Island Flux
// ============================================================================
inline Json op_dec_urban_heat_island_flux(const Json& req) {
  const double L = std::clamp(detail::num_or(req, "side_length_L", 2.0), 0.5, 10.0);
  const double u2 = std::clamp(detail::num_or(req, "peak_temp_u2", 6.0), 0.0, 20.0);
  const auto rep = urban::dec_urban_heat_island_flux::audit_dec_heat_island(L, u2);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& d = rep.dec;
  return Json::object({
      {"op", "dec-urban-heat-island-flux"},
      {"heat_island_dec_certified", rep.heat_island_dec_certified},
      {"dec", Json::object({
          {"nilpotency_err", d.nilpotency_err},
          {"stokes_theorem_err", d.stokes_theorem_err},
          {"row_sum_err", d.row_sum_err},
          {"dirichlet_identity_err", d.dirichlet_identity_err},
          {"dirichlet_heat_energy", d.dirichlet_heat_energy},
          {"triangle_area", d.triangle_area},
          {"star1_interior", d.star1_interior},
          {"star1_boundary", d.star1_boundary},
          {"star2_value", d.star2_value},
          {"temp_sweep", to_arr(d.temp_sweep)},
          {"dirichlet_sweep", to_arr(d.dirichlet_sweep)},
      })},
  });
}

// ============================================================================
// Op 98: Scharfetter-Gummel Fokker-Planck Heterogeneous-Agent Wealth PDE (HACT)
// ============================================================================
inline Json op_fokker_planck_heterogeneous_agents(const Json& req) {
  const double k = std::clamp(detail::num_or(req, "drift_kappa", 2.0), 0.5, 6.0);
  const double D = std::clamp(detail::num_or(req, "diffusion_D", 0.25), 0.10, 2.0);
  const double wb = std::clamp(detail::num_or(req, "target_wbar", 2.5), 1.0, 4.0);
  const auto rep = economics::fokker_planck_heterogeneous_agents::audit_hact_fokker_planck(k, D, wb);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& f = rep.fp;
  return Json::object({
      {"op", "fokker-planck-heterogeneous-agents"},
      {"hact_fp_certified", rep.hact_fp_certified},
      {"fp", Json::object({
          {"max_peclet", f.max_peclet},
          {"bernoulli_identity_err", f.bernoulli_identity_err},
          {"detailed_balance_flux_err", f.detailed_balance_flux_err},
          {"mass_conservation_err", f.mass_conservation_err},
          {"sg_min_density", f.sg_min_density},
          {"central_diff_high_pe_coeff", f.central_diff_high_pe_coeff},
          {"sg_positivity_preserved", f.sg_positivity_preserved},
          {"central_diff_violates_positivity", f.central_diff_violates_positivity},
          {"w_grid", to_arr(f.w_grid)},
          {"stationary_density", to_arr(f.stationary_density)},
          {"evolved_density", to_arr(f.evolved_density)},
      })},
  });
}

// ============================================================================
// Op 99: Cascading Urban Grid Percolation on Bethe / Molloy-Reed Networks
// ============================================================================
inline Json op_cascading_grid_percolation(const Json& req) {
  const int z = std::clamp(static_cast<int>(detail::int_or(req, "degree_z", 3)), 3, 6);
  const double p = std::clamp(detail::num_or(req, "bond_prob_p", 0.75), 0.05, 0.99);
  const auto rep = urban::cascading_grid_percolation::audit_grid_percolation(z, p);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& pc = rep.percolation;
  return Json::object({
      {"op", "cascading-grid-percolation"},
      {"grid_percolation_certified", rep.grid_percolation_certified},
      {"percolation", Json::object({
          {"critical_p_c", pc.critical_p_c},
          {"extinction_u", pc.extinction_u},
          {"giant_component_S", pc.giant_component_S},
          {"subcritical_S", pc.subcritical_S},
          {"fixed_point_residual", pc.fixed_point_residual},
          {"critical_slope_z3", pc.critical_slope_z3},
          {"molloy_reed_pc", pc.molloy_reed_pc},
          {"supercritical_giant_exists", pc.supercritical_giant_exists},
          {"p_sweep", to_arr(pc.p_sweep)},
          {"giant_S_sweep", to_arr(pc.giant_S_sweep)},
      })},
  });
}

// ============================================================================
// Op 100: Weighted Governance Voting Power: Shapley-Shubik & Banzhaf Indices
// ============================================================================
inline Json op_weighted_voting_governance_power(const Json& req) {
  const int q = std::clamp(static_cast<int>(detail::int_or(req, "quota_q", 6)), 4, 25);
  const int w0 = std::clamp(static_cast<int>(detail::int_or(req, "w0", 4)), 1, 10);
  const int w1 = std::clamp(static_cast<int>(detail::int_or(req, "w1", 2)), 1, 10);
  const int w2 = std::clamp(static_cast<int>(detail::int_or(req, "w2", 2)), 1, 10);
  const int w3 = std::clamp(static_cast<int>(detail::int_or(req, "w3", 1)), 1, 10);
  const auto rep = economics::weighted_voting_governance_power::audit_governance_power(q, w0, w1, w2, w3);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& pw = rep.power;
  return Json::object({
      {"op", "weighted-voting-governance-power"},
      {"governance_power_certified", rep.governance_power_certified},
      {"power", Json::object({
          {"nominal_shares", to_a4(pw.nominal_shares)},
          {"shapley_shubik", to_a4(pw.shapley_shubik)},
          {"banzhaf", to_a4(pw.banzhaf)},
          {"shapley_sum_err", pw.shapley_sum_err},
          {"banzhaf_sum_err", pw.banzhaf_sum_err},
          {"ss_vs_banzhaf_l1_gap", pw.ss_vs_banzhaf_l1_gap},
          {"top_player_ss_banzhaf_diff", pw.top_player_ss_banzhaf_diff},
          {"dummy_player_detected", pw.dummy_player_detected},
          {"top_player_has_veto", pw.top_player_has_veto},
          {"quota_sweep", to_arr(pw.quota_sweep)},
          {"p0_ss_sweep", to_arr(pw.p0_ss_sweep)},
          {"p0_bz_sweep", to_arr(pw.p0_bz_sweep)},
      })},
  });
}

// ============================================================================
// 101. Ergodicity Economics & Exact Kelly Optimal Leverage
// ============================================================================
inline Json op_ergodicity_kelly_growth(const Json& req) {
  const double r_up = detail::num_or(req, "r_up", 0.50);
  const double r_dn = detail::num_or(req, "r_dn", 0.40);
  const double leverage_f = detail::num_or(req, "leverage_f", 0.25);
  const auto rep = economics::ergodicity_kelly_growth::audit_ergodicity_kelly(r_up, r_dn, leverage_f);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& er = rep.ergodicity;
  return Json::object({
      {"op", "ergodicity-kelly-growth"},
      {"ergodicity_kelly_certified", rep.ergodicity_kelly_certified},
      {"ergodicity", Json::object({
          {"r_up", er.r_up},
          {"r_dn", er.r_dn},
          {"leverage_f", er.leverage_f},
          {"full_ensemble_growth", er.full_ensemble_growth},
          {"full_time_growth", er.full_time_growth},
          {"kelly_f_star", er.kelly_f_star},
          {"kelly_time_growth", er.kelly_time_growth},
          {"current_time_growth", er.current_time_growth},
          {"current_ensemble_growth", er.current_ensemble_growth},
          {"ergodicity_wedge", er.ergodicity_wedge},
          {"non_ergodic_ruin_paradox", er.non_ergodic_ruin_paradox},
          {"kelly_recovers_positive_growth", er.kelly_recovers_positive_growth},
          {"f_sweep", to_arr(er.f_sweep)},
          {"time_growth_sweep", to_arr(er.time_growth_sweep)},
          {"ens_growth_sweep", to_arr(er.ens_growth_sweep)},
      })},
  });
}

// ============================================================================
// 102. Algorithmic Contract Design: Linear vs Optimal Limited Liability
// ============================================================================
inline Json op_linear_vs_optimal_contracts(const Json& req) {
  const double reward_R = detail::num_or(req, "reward_R", 20.0);
  const double effort_cost_c = detail::num_or(req, "effort_cost_c", 3.0);
  const double prob_shirk_p0 = detail::num_or(req, "prob_shirk_p0", 0.25);
  const double prob_effort_p1 = detail::num_or(req, "prob_effort_p1", 0.75);
  const auto rep = economics::linear_vs_optimal_contracts::audit_linear_vs_optimal_contracts(
      reward_R, effort_cost_c, prob_shirk_p0, prob_effort_p1);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ct = rep.contract;
  return Json::object({
      {"op", "linear-vs-optimal-contracts"},
      {"contract_design_certified", rep.contract_design_certified},
      {"contract", Json::object({
          {"reward_R", ct.reward_R},
          {"effort_cost_c", ct.effort_cost_c},
          {"prob_shirk_p0", ct.prob_shirk_p0},
          {"prob_effort_p1", ct.prob_effort_p1},
          {"first_best_surplus", ct.first_best_surplus},
          {"opt_high_bonus", ct.opt_high_bonus},
          {"agent_info_rent", ct.agent_info_rent},
          {"opt_principal_profit", ct.opt_principal_profit},
          {"opt_linear_share_alpha", ct.opt_linear_share_alpha},
          {"shirk_baseline_profit", ct.shirk_baseline_profit},
          {"ic_binding_err", ct.ic_binding_err},
          {"three_outcome_opt_profit", ct.three_outcome_opt_profit},
          {"three_outcome_lin_profit", ct.three_outcome_lin_profit},
          {"opt_over_linear_ratio", ct.opt_over_linear_ratio},
          {"c_sweep", to_arr(ct.c_sweep)},
          {"opt_profit_sweep", to_arr(ct.opt_profit_sweep)},
          {"info_rent_sweep", to_arr(ct.info_rent_sweep)},
      })},
  });
}

// ============================================================================
// 103. Eisenberg-Noe Complete-Lattice Interbank Clearing Networks
// ============================================================================
inline Json op_interbank_clearing_lattice(const Json& req) {
  const double bank0_cash_e0 = detail::num_or(req, "bank0_cash_e0", 1.0);
  const double interbank_share = detail::num_or(req, "interbank_share", 0.50);
  const auto rep = economics::interbank_clearing_lattice::audit_interbank_clearing(bank0_cash_e0, interbank_share);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& cl = rep.clearing;
  return Json::object({
      {"op", "interbank-clearing-lattice"},
      {"clearing_lattice_certified", rep.clearing_lattice_certified},
      {"clearing", Json::object({
          {"bank0_cash_e0", cl.bank0_cash_e0},
          {"interbank_share", cl.interbank_share},
          {"clearing_p", to_a4(cl.clearing_p)},
          {"defaulting_banks", static_cast<std::int64_t>(cl.defaulting_banks)},
          {"total_shortfall", cl.total_shortfall},
          {"contagion_multiplier", cl.contagion_multiplier},
          {"tarski_fixed_point_err", cl.tarski_fixed_point_err},
          {"tarski_greatest_least_gap", cl.tarski_greatest_least_gap},
          {"tarski_unique_clearing", cl.tarski_unique_clearing},
          {"e0_sweep", to_arr(cl.e0_sweep)},
          {"shortfall_sweep", to_arr(cl.shortfall_sweep)},
          {"bank0_pay_sweep", to_arr(cl.bank0_pay_sweep)},
      })},
  });
}

// ============================================================================
// 104. Malaney-Weinstein Divisia Price-Index Gauge Curvature & Holonomy
// ============================================================================
inline Json op_malaney_weinstein_price_gauge(const Json& req) {
  const double share_swing_dw = detail::num_or(req, "share_swing_dw", 0.25);
  const double rel_logprice_dx = detail::num_or(req, "rel_logprice_dx", 0.80);
  const double numeraire_shift = detail::num_or(req, "numeraire_shift", 0.50);
  const auto rep = economics::malaney_weinstein_price_gauge::audit_price_gauge(
      share_swing_dw, rel_logprice_dx, numeraire_shift);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& gg = rep.gauge;
  return Json::object({
      {"op", "malaney-weinstein-price-gauge"},
      {"price_gauge_certified", rep.price_gauge_certified},
      {"gauge", Json::object({
          {"share_swing_dw", gg.share_swing_dw},
          {"rel_logprice_dx", gg.rel_logprice_dx},
          {"numeraire_shift", gg.numeraire_shift},
          {"line_integral_holonomy", gg.line_integral_holonomy},
          {"stokes_curvature_flux", gg.stokes_curvature_flux},
          {"stokes_gauge_err", gg.stokes_gauge_err},
          {"cobb_douglas_holonomy", gg.cobb_douglas_holonomy},
          {"numeraire_invariance_err", gg.numeraire_invariance_err},
          {"multiplicative_drift_factor", gg.multiplicative_drift_factor},
          {"gauge_curvature_nonzero", gg.gauge_curvature_nonzero},
          {"dw_sweep", to_arr(gg.dw_sweep)},
          {"holonomy_sweep", to_arr(gg.holonomy_sweep)},
      })},
  });
}

// ============================================================================
// 105. TASEP Matrix Product Ansatz Corridor Phase Diagram
// ============================================================================
inline Json op_tasep_corridor_phase_diagram(const Json& req) {
  const double alpha = detail::num_or(req, "alpha", 0.30);
  const double beta = detail::num_or(req, "beta", 0.60);
  const int length_L = static_cast<int>(detail::int_or(req, "length_L", 10));
  const auto rep = urban::tasep_corridor_phase_diagram::audit_tasep_corridor(alpha, beta, length_L);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& t = rep.tasep;
  const std::string ph_name = (t.phase == klimax::tasep_matrix_product::TasepPhase::LowDensity) ? "LD"
      : (t.phase == klimax::tasep_matrix_product::TasepPhase::HighDensity) ? "HD"
      : (t.phase == klimax::tasep_matrix_product::TasepPhase::MaximalCurrent) ? "MC" : "SHOCK";
  return Json::object({
      {"op", "tasep-corridor-phase-diagram"},
      {"tasep_corridor_certified", rep.tasep_corridor_certified},
      {"tasep", Json::object({
          {"alpha", t.alpha},
          {"beta", t.beta},
          {"length_L", static_cast<std::int64_t>(t.length_L)},
          {"phase", ph_name},
          {"bulk_density", t.bulk_density},
          {"stationary_current", t.stationary_current},
          {"maximal_current_bound", t.maximal_current_bound},
          {"shock_density_jump", t.shock_density_jump},
          {"finite_L_mc_current", t.finite_L_mc_current},
          {"particle_hole_current_err", t.particle_hole_current_err},
          {"particle_hole_density_err", t.particle_hole_density_err},
          {"current_bounded_by_quarter", t.current_bounded_by_quarter},
          {"alpha_sweep", to_arr(t.alpha_sweep)},
          {"current_sweep", to_arr(t.current_sweep)},
          {"density_sweep", to_arr(t.density_sweep)},
      })},
  });
}

// ============================================================================
// 106. Self-Exciting Hawkes Orderbook Branching Endogeneity
// ============================================================================
inline Json op_hawkes_orderbook_branching(const Json& req) {
  const double mu = detail::num_or(req, "baseline_mu", 2.0);
  const double alpha = detail::num_or(req, "excitation_alpha", 3.0);
  const double beta = detail::num_or(req, "decay_beta", 5.0);
  const auto rep = economics::hawkes_orderbook_branching::audit_orderbook_hawkes(mu, alpha, beta);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& h = rep.hawkes;
  return Json::object({
      {"op", "hawkes-orderbook-branching"},
      {"orderbook_hawkes_certified", rep.orderbook_hawkes_certified},
      {"hawkes", Json::object({
          {"baseline_mu", h.baseline_mu},
          {"excitation_alpha", h.excitation_alpha},
          {"decay_beta", h.decay_beta},
          {"branching_ratio_n", h.branching_ratio_n},
          {"stationary_intensity", h.stationary_intensity},
          {"expected_cluster_size", h.expected_cluster_size},
          {"asymptotic_fano_factor", h.asymptotic_fano_factor},
          {"cluster_variance", h.cluster_variance},
          {"zero_freq_spectrum_2pi", h.zero_freq_spectrum_2pi},
          {"excess_dispersion", h.excess_dispersion},
          {"subcritical_stationary", h.subcritical_stationary},
          {"super_poisson_clustering", h.super_poisson_clustering},
          {"n_sweep", to_arr(h.n_sweep)},
          {"fano_sweep", to_arr(h.fano_sweep)},
          {"intensity_sweep", to_arr(h.intensity_sweep)},
      })},
  });
}

// ============================================================================
// 107. 5D Contact Geometry Thermodynamics & Legendrian Urban Metabolism
// ============================================================================
inline Json op_contact_legendrian_metabolism(const Json& req) {
  const double c0 = detail::num_or(req, "stiffness_c0", 1.0);
  const double S = detail::num_or(req, "entropy_S", 4.0);
  const double V = detail::num_or(req, "volume_V", 2.0);
  const auto rep = urban::contact_legendrian_metabolism::audit_contact_metabolism(c0, S, V);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& c = rep.contact;
  return Json::object({
      {"op", "contact-legendrian-metabolism"},
      {"contact_metabolism_certified", rep.contact_metabolism_certified},
      {"contact", Json::object({
          {"stiffness_c0", c.stiffness_c0},
          {"entropy_S", c.entropy_S},
          {"volume_V", c.volume_V},
          {"internal_energy_U", c.internal_energy_U},
          {"temperature_T", c.temperature_T},
          {"pressure_P", c.pressure_P},
          {"euler_residual", c.euler_residual},
          {"legendrian_eta_residual", c.legendrian_eta_residual},
          {"gibbs_duhem_residual", c.gibbs_duhem_residual},
          {"hessian_det", c.hessian_det},
          {"hessian_trace", c.hessian_trace},
          {"helmholtz_F", c.helmholtz_F},
          {"legendrian_manifold_certified", c.legendrian_manifold_certified},
          {"S_sweep", to_arr(c.S_sweep)},
          {"U_sweep", to_arr(c.U_sweep)},
          {"T_sweep", to_arr(c.T_sweep)},
      })},
  });
}

// ============================================================================
// 108. Strategyproof Facility Location Without Money
// ============================================================================
inline Json op_strategyproof_two_facility_siting(const Json& req) {
  const double x1 = detail::num_or(req, "x1", 2.0);
  const double x2 = detail::num_or(req, "x2", 4.0);
  const double x3 = detail::num_or(req, "x3", 10.0);
  const auto rep = urban::strategyproof_two_facility_siting::audit_two_facility_siting(x1, x2, x3);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& s = rep.siting;
  return Json::object({
      {"op", "strategyproof-two-facility-siting"},
      {"facility_siting_certified", rep.facility_siting_certified},
      {"siting", Json::object({
          {"agents", to_a4(s.agents)},
          {"one_fac_opt_cost", s.one_fac_opt_cost},
          {"one_fac_median_cost", s.one_fac_median_cost},
          {"one_fac_max_manip_gain", s.one_fac_max_manip_gain},
          {"two_fac_opt_cost", s.two_fac_opt_cost},
          {"two_fac_endpoints_cost", s.two_fac_endpoints_cost},
          {"two_fac_endpoints_ratio", s.two_fac_endpoints_ratio},
          {"two_fac_prop_expected_cost", s.two_fac_prop_expected_cost},
          {"two_fac_prop_ratio", s.two_fac_prop_ratio},
          {"worst_case_det_bound", s.worst_case_det_bound},
          {"x3_sweep", to_arr(s.x3_sweep)},
          {"endpoints_ratio_sweep", to_arr(s.endpoints_ratio_sweep)},
          {"prop_ratio_sweep", to_arr(s.prop_ratio_sweep)},
      })},
  });
}

// ============================================================================
// 109. Type A2 Cluster Algebras & LGV Total-Positivity Supply Flows
// ============================================================================
inline Json op_total_positivity_supply_flows(const Json& req) {
  const double x1 = detail::num_or(req, "seed_x1", 2.0);
  const double x2 = detail::num_or(req, "seed_x2", 3.0);
  const double w1 = detail::num_or(req, "lgv_w1", 2.0);
  const double w4 = detail::num_or(req, "lgv_w4", 3.0);
  const auto rep = economics::total_positivity_supply_flows::audit_supply_cluster(x1, x2, w1, w4);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_a7 = [](const std::array<double, 7>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& cl = rep.cluster;
  return Json::object({
      {"op", "total-positivity-supply-flows"},
      {"supply_positivity_certified", rep.supply_positivity_certified},
      {"cluster", Json::object({
          {"seed_x1", cl.seed_x1},
          {"seed_x2", cl.seed_x2},
          {"cluster_seq", to_a7(cl.cluster_seq)},
          {"pentagon_closure_err", cl.pentagon_closure_err},
          {"laurent_x4_identity_err", cl.laurent_x4_identity_err},
          {"cycle_product", cl.cycle_product},
          {"lgv_determinant", cl.lgv_determinant},
          {"all_cluster_positive", cl.all_cluster_positive},
          {"totally_positive_lgv", cl.totally_positive_lgv},
          {"x1_sweep", to_arr(cl.x1_sweep)},
          {"x4_sweep", to_arr(cl.x4_sweep)},
          {"product_sweep", to_arr(cl.product_sweep)},
      })},
  });
}

// ============================================================================
// 110. Spielman-Srivastava Spectral Transit Sparsification
// ============================================================================
inline Json op_spectral_transit_sparsification(const Json& req) {
  const double delta = detail::num_or(req, "sparsify_delta", 0.25);
  const auto rep = urban::spectral_transit_sparsification::audit_transit_sparsifier(delta);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& sp = rep.sparsifier;
  return Json::object({
      {"op", "spectral-transit-sparsification"},
      {"transit_sparsifier_certified", rep.transit_sparsifier_certified},
      {"sparsifier", Json::object({
          {"sparsify_delta", sp.sparsify_delta},
          {"edge_weight_cycle", sp.edge_weight_cycle},
          {"edge_weight_chord", sp.edge_weight_chord},
          {"foster_resistance_sum", sp.foster_resistance_sum},
          {"k4_edge_resistance", sp.k4_edge_resistance},
          {"lambda_max_H", sp.lambda_max_H},
          {"lambda_min_H", sp.lambda_min_H},
          {"loewner_epsilon", sp.loewner_epsilon},
          {"spectral_condition", sp.spectral_condition},
          {"trace_conservation_err", sp.trace_conservation_err},
          {"loewner_sandwich_certified", sp.loewner_sandwich_certified},
          {"delta_sweep", to_arr(sp.delta_sweep)},
          {"lam_max_sweep", to_arr(sp.lam_max_sweep)},
          {"lam_min_sweep", to_arr(sp.lam_min_sweep)},
      })},
  });
}

// ============================================================================
// 111. Dynamic Zigzag Persistence Corridor Topology
// ============================================================================
inline Json op_dynamic_zigzag_corridor_topology(const Json& req) {
  const int chord = static_cast<int>(detail::int_or(req, "chord_present", 1));
  const auto rep = urban::dynamic_zigzag_corridor_topology::audit_zigzag_corridor(chord);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_i5 = [](const std::array<int, 5>& a) {
    Json::Array arr;
    for (int x : a) arr.emplace_back(static_cast<std::int64_t>(x));
    return Json(std::move(arr));
  };
  const auto& zz = rep.zigzag;
  return Json::object({
      {"op", "dynamic-zigzag-corridor-topology"},
      {"zigzag_corridor_certified", rep.zigzag_corridor_certified},
      {"zigzag", Json::object({
          {"chord_present", static_cast<std::int64_t>(zz.chord_present)},
          {"edges", to_i5(zz.edges)},
          {"beta0", to_i5(zz.beta0)},
          {"beta1", to_i5(zz.beta1)},
          {"euler_chi", to_i5(zz.euler_chi)},
          {"h1_bar_count", static_cast<std::int64_t>(zz.h1_bar_count)},
          {"total_h1_length", static_cast<std::int64_t>(zz.total_h1_length)},
          {"max_h1_bar_length", static_cast<std::int64_t>(zz.max_h1_bar_length)},
          {"betti_barcode_err", static_cast<std::int64_t>(zz.betti_barcode_err)},
          {"euler_poincare_err", static_cast<std::int64_t>(zz.euler_poincare_err)},
          {"t_axis", to_arr(zz.t_axis)},
          {"beta1_curve", to_arr(zz.beta1_curve)},
          {"euler_curve", to_arr(zz.euler_curve)},
      })},
  });
}

// ============================================================================
// 112. Debreu-Dierker Algebraic Walrasian Multiplicity & Index Sum
// ============================================================================
inline Json op_algebraic_walrasian_multiplicity(const Json& req) {
  const double a = detail::num_or(req, "linear_a", 3.0);
  const double b = detail::num_or(req, "shift_b", 0.0);
  const auto rep = economics::algebraic_walrasian_multiplicity::audit_walrasian_multiplicity(a, b);
  auto to_arr = [](const std::vector<double>& v) {
    Json::Array arr;
    for (double x : v) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& w = rep.walras;
  return Json::object({
      {"op", "algebraic-walrasian-multiplicity"},
      {"walrasian_index_certified", rep.walrasian_index_certified},
      {"walras", Json::object({
          {"linear_a", w.linear_a},
          {"shift_b", w.shift_b},
          {"discriminant_delta", w.discriminant_delta},
          {"cusp_critical_b", w.cusp_critical_b},
          {"real_equilibria_count", static_cast<std::int64_t>(w.real_equilibria_count)},
          {"stable_count", static_cast<std::int64_t>(w.stable_count)},
          {"unstable_count", static_cast<std::int64_t>(w.unstable_count)},
          {"dierker_index_sum", static_cast<std::int64_t>(w.dierker_index_sum)},
          {"max_root_residual", w.max_root_residual},
          {"roots", to_arr(w.roots)},
          {"p_sweep", to_arr(w.p_sweep)},
          {"z_sweep", to_arr(w.z_sweep)},
      })},
  });
}

// ============================================================================
// 113. SSH Chiral Topological Band & Protected Edge Transit Modes
// ============================================================================
inline Json op_topological_edge_transit_modes(const Json& req) {
  const double v = detail::num_or(req, "intra_v", 1.0);
  const double w = detail::num_or(req, "inter_w", 2.0);
  const auto rep = urban::topological_edge_transit_modes::audit_edge_transit_band(v, w);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& s = rep.ssh;
  return Json::object({
      {"op", "topological-edge-transit-modes"},
      {"edge_transit_certified", rep.edge_transit_certified},
      {"ssh", Json::object({
          {"intra_v", s.intra_v},
          {"inter_w", s.inter_w},
          {"winding_number", static_cast<std::int64_t>(s.winding_number)},
          {"zak_phase", s.zak_phase},
          {"bulk_band_gap", s.bulk_band_gap},
          {"max_band_energy", s.max_band_energy},
          {"edge_decay_ratio", s.edge_decay_ratio},
          {"penetration_length", s.penetration_length},
          {"edge_bulk_eq_residual", s.edge_bulk_eq_residual},
          {"numerical_winding", s.numerical_winding},
          {"k_sweep", to_arr(s.k_sweep)},
          {"energy_sweep", to_arr(s.energy_sweep)},
      })},
  });
}

// ============================================================================
// 114. Rough Heston Volatility & Fractional Volterra Microstructure
// ============================================================================
inline Json op_rough_heston_microstructure(const Json& req) {
  const double H = detail::num_or(req, "hurst_H", 0.25);
  const double c = detail::num_or(req, "skew_c", 1.0);
  const double T = detail::num_or(req, "horizon_T", 1.0);
  const auto rep = economics::rough_heston_microstructure::audit_rough_heston(H, c, T);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& r = rep.rough;
  return Json::object({
      {"op", "rough-heston-microstructure"},
      {"rough_heston_certified", rep.rough_heston_certified},
      {"rough", Json::object({
          {"hurst_H", r.hurst_H},
          {"skew_c", r.skew_c},
          {"horizon_T", r.horizon_T},
          {"skew_exponent", r.skew_exponent},
          {"kernel_at_T", r.kernel_at_T},
          {"volterra_L2_variance", r.volterra_L2_variance},
          {"brownian_limit_variance", r.brownian_limit_variance},
          {"quarter_maturity_ratio", r.quarter_maturity_ratio},
          {"log_log_slope_err", r.log_log_slope_err},
          {"rough_regime_active", r.rough_regime_active},
          {"tau_sweep", to_arr(r.tau_sweep)},
          {"rough_skew_sweep", to_arr(r.rough_skew_sweep)},
          {"classic_skew_sweep", to_arr(r.classic_skew_sweep)},
      })},
  });
}

// ============================================================================
// 115. Cover Universal Portfolio & Shannon's Demon Rebalancing
// ============================================================================
inline Json op_cover_universal_rebalancing(const Json& req) {
  const double u = detail::num_or(req, "up_u", 2.0);
  const double d = detail::num_or(req, "down_d", 0.5);
  const double b = detail::num_or(req, "weight_b", 0.5);
  const auto rep = economics::cover_universal_rebalancing::audit_cover_rebalancing(u, d, b);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& cv = rep.cover;
  return Json::object({
      {"op", "cover-universal-rebalancing"},
      {"cover_rebalancing_certified", rep.cover_rebalancing_certified},
      {"cover", Json::object({
          {"up_u", cv.up_u},
          {"down_d", cv.down_d},
          {"weight_b", cv.weight_b},
          {"buy_hold_best_wealth", cv.buy_hold_best_wealth},
          {"opt_crp_b_star", cv.opt_crp_b_star},
          {"opt_crp_cycle_wealth", cv.opt_crp_cycle_wealth},
          {"opt_crp_per_step_growth", cv.opt_crp_per_step_growth},
          {"active_crp_cycle_wealth", cv.active_crp_cycle_wealth},
          {"cover_univ_1cycle", cv.cover_univ_1cycle},
          {"cover_univ_2cycle", cv.cover_univ_2cycle},
          {"cover_2cycle_regret", cv.cover_2cycle_regret},
          {"cover_regret_bound", cv.cover_regret_bound},
          {"b_sweep", to_arr(cv.b_sweep)},
          {"cycle_wealth_sweep", to_arr(cv.cycle_wealth_sweep)},
      })},
  });
}

// ============================================================================
// 116. Barter Housing & Kidney Exchange Top Trading Cycles (TTC)
// ============================================================================
inline Json op_barter_housing_top_trading_cycles(const Json& req) {
  const int mode = static_cast<int>(detail::int_or(req, "cycle_mode", 0));
  const auto rep = urban::barter_housing_top_trading_cycles::audit_barter_housing_ttc(mode);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_i4 = [](const std::array<int, 4>& a) {
    Json::Array arr;
    for (int x : a) arr.emplace_back(static_cast<std::int64_t>(x));
    return Json(std::move(arr));
  };
  const auto& t = rep.ttc;
  return Json::object({
      {"op", "barter-housing-top-trading-cycles"},
      {"housing_ttc_certified", rep.housing_ttc_certified},
      {"ttc", Json::object({
          {"cycle_mode", static_cast<std::int64_t>(t.cycle_mode)},
          {"ttc_allocation", to_i4(t.ttc_allocation)},
          {"achieved_ranks", to_i4(t.achieved_ranks)},
          {"ttc_rounds", static_cast<std::int64_t>(t.ttc_rounds)},
          {"blocking_coalitions", static_cast<std::int64_t>(t.blocking_coalitions)},
          {"total_core_allocations", static_cast<std::int64_t>(t.total_core_allocations)},
          {"pareto_dominating_count", static_cast<std::int64_t>(t.pareto_dominating_count)},
          {"welfare_rank_gain", static_cast<std::int64_t>(t.welfare_rank_gain)},
          {"individually_rational", t.individually_rational},
          {"agent_axis", to_arr(t.agent_axis)},
          {"endow_rank_curve", to_arr(t.endow_rank_curve)},
          {"ttc_rank_curve", to_arr(t.ttc_rank_curve)},
      })},
  });
}

// ============================================================================
// 117. Urban Sprawl Fisher-KPP Reaction-Diffusion Traveling Wave Front
// ============================================================================
inline Json op_urban_sprawl_kpp_front(const Json& req) {
  const double r = detail::num_or(req, "growth_r", 2.0);
  const double D = detail::num_or(req, "diffusion_D", 2.0);
  const auto rep = urban::urban_sprawl_kpp_front::audit_urban_sprawl_kpp(r, D);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& k = rep.kpp;
  return Json::object({
      {"op", "urban-sprawl-kpp-front"},
      {"sprawl_kpp_certified", rep.sprawl_kpp_certified},
      {"kpp", Json::object({
          {"growth_r", k.growth_r},
          {"diffusion_D", k.diffusion_D},
          {"c_min_speed", k.c_min_speed},
          {"critical_decay_lam", k.critical_decay_lam},
          {"az_wave_speed", k.az_wave_speed},
          {"az_over_cmin_ratio", k.az_over_cmin_ratio},
          {"az_midpoint_u0", k.az_midpoint_u0},
          {"max_az_ode_residual", k.max_az_ode_residual},
          {"subcritical_disc", k.subcritical_disc},
          {"xi_sweep", to_arr(k.xi_sweep)},
          {"u_profile", to_arr(k.u_profile)},
          {"ux_gradient", to_arr(k.ux_gradient)},
      })},
  });
}

// ============================================================================
// 118. Noncommutative 1-Qubit Quantum Risk Optimal Transport
// ============================================================================
inline Json op_noncommutative_quantum_risk_ot(const Json& req) {
  const double rx = detail::num_or(req, "bloch_rx", 0.60);
  const double sz = detail::num_or(req, "bloch_sz", 0.80);
  const auto rep = economics::noncommutative_quantum_risk_ot::audit_quantum_risk_ot(rx, sz);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& q = rep.qot;
  return Json::object({
      {"op", "noncommutative-quantum-risk-ot"},
      {"quantum_risk_ot_certified", rep.quantum_risk_ot_certified},
      {"qot", Json::object({
          {"bloch_rx", q.bloch_rx},
          {"bloch_sz", q.bloch_sz},
          {"trace_distance_T", q.trace_distance_T},
          {"uhlmann_fidelity_F", q.uhlmann_fidelity_F},
          {"fvg_lower_bound", q.fvg_lower_bound},
          {"fvg_upper_bound", q.fvg_upper_bound},
          {"commutator_frobenius", q.commutator_frobenius},
          {"bures_dist_sq", q.bures_dist_sq},
          {"purity_rho", q.purity_rho},
          {"purity_sigma", q.purity_sigma},
          {"rx_sweep", to_arr(q.rx_sweep)},
          {"T_sweep", to_arr(q.T_sweep)},
          {"fvg_lo_sweep", to_arr(q.fvg_lo_sweep)},
          {"fvg_hi_sweep", to_arr(q.fvg_hi_sweep)},
      })},
  });
}

// ============================================================================
// 119. Ausubel-Dobzinski Budget-Constrained Clinching Auctions
// ============================================================================
inline Json op_ausubel_clinching_budget_auctions(const Json& req) {
  const double v1 = detail::num_or(req, "val_v1", 10.0);
  const double B1 = detail::num_or(req, "budget_B1", 4.0);
  const double v2 = detail::num_or(req, "val_v2", 6.0);
  const double B2 = detail::num_or(req, "budget_B2", 8.0);
  const auto rep = economics::ausubel_clinching_budget_auctions::audit_budget_auction(v1, B1, v2, B2);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& c = rep.clincher;
  return Json::object({
      {"op", "ausubel-clinching-budget-auctions"},
      {"budget_auction_certified", rep.budget_auction_certified},
      {"clincher", Json::object({
          {"val_v1", c.val_v1},
          {"budget_B1", c.budget_B1},
          {"val_v2", c.val_v2},
          {"budget_B2", c.budget_B2},
          {"alloc_x1", c.alloc_x1},
          {"alloc_x2", c.alloc_x2},
          {"pay_t1", c.pay_t1},
          {"pay_t2", c.pay_t2},
          {"total_revenue", c.total_revenue},
          {"util_u1", c.util_u1},
          {"util_u2", c.util_u2},
          {"vcg_budget_deficit", c.vcg_budget_deficit},
          {"clearing_err", c.clearing_err},
          {"B1_sweep", to_arr(c.B1_sweep)},
          {"x1_sweep", to_arr(c.x1_sweep)},
          {"rev_sweep", to_arr(c.rev_sweep)},
      })},
  });
}

// ============================================================================
// 120. 2D Discrete Torus Urban Wind Corridor Helmholtz-Hodge Decomposition
// ============================================================================
inline Json op_urban_wind_corridor_helmholtz(const Json& req) {
  const double g = detail::num_or(req, "grad_amp", 1.0);
  const double c = detail::num_or(req, "curl_amp", 1.0);
  const double hx = detail::num_or(req, "harm_x", 1.5);
  const double hy = detail::num_or(req, "harm_y", 0.5);
  const auto rep = urban::urban_wind_corridor_helmholtz::audit_wind_helmholtz(g, c, hx, hy);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& h = rep.helmholtz;
  return Json::object({
      {"op", "urban-wind-corridor-helmholtz"},
      {"wind_helmholtz_certified", rep.wind_helmholtz_certified},
      {"helmholtz", Json::object({
          {"grad_amp", h.grad_amp},
          {"curl_amp", h.curl_amp},
          {"harm_x", h.harm_x},
          {"harm_y", h.harm_y},
          {"total_energy", h.total_energy},
          {"grad_energy", h.grad_energy},
          {"curl_energy", h.curl_energy},
          {"harmonic_energy", h.harmonic_energy},
          {"parseval_err", h.parseval_err},
          {"max_orthogonality_err", h.max_orthogonality_err},
          {"d1_d0_cochain_err", h.d1_d0_cochain_err},
          {"harm_div_curl_err", h.harm_div_curl_err},
          {"harm_sweep", to_arr(h.harm_sweep)},
          {"harm_share_sweep", to_arr(h.harm_share_sweep)},
      })},
  });
}

// ============================================================================
// 121. Sims Rational Inattention: Blahut-Arimoto & Gaussian Water-Filling
// ============================================================================
inline Json op_rational_inattention_capacity(const Json& req) {
  const double p = detail::num_or(req, "bsc_error_p", 0.25);
  const double P = detail::num_or(req, "power_budget_P", 4.0);
  const double s1 = detail::num_or(req, "noise_s1", 1.0);
  const double s2 = detail::num_or(req, "noise_s2", 3.0);
  const auto rep = economics::rational_inattention_capacity::audit_rational_inattention(p, P, s1, s2);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& c = rep.capacity;
  return Json::object({
      {"op", "rational-inattention-capacity"},
      {"rational_inattention_certified", rep.rational_inattention_certified},
      {"capacity", Json::object({
          {"bsc_error_p", c.bsc_error_p},
          {"power_budget_P", c.power_budget_P},
          {"noise_s1", c.noise_s1},
          {"noise_s2", c.noise_s2},
          {"ba_capacity_bits", c.ba_capacity_bits},
          {"exact_bsc_capacity_bits", c.exact_bsc_capacity_bits},
          {"ba_convergence_err", c.ba_convergence_err},
          {"ba_sandwich_gap", c.ba_sandwich_gap},
          {"ba_opt_prior_q0", c.ba_opt_prior_q0},
          {"wf_water_level", c.wf_water_level},
          {"wf_power_1", c.wf_power_1},
          {"wf_power_2", c.wf_power_2},
          {"wf_capacity_nats", c.wf_capacity_nats},
          {"uniform_capacity_nats", c.uniform_capacity_nats},
          {"wf_attention_gain", c.wf_attention_gain},
          {"p_sweep", to_arr(c.p_sweep)},
          {"cap_sweep", to_arr(c.cap_sweep)},
      })},
  });
}

// ============================================================================
// 122. Herding Curie-Weiss Mean-Field Magnetization & Pitchfork Symmetry Breaking
// ============================================================================
inline Json op_herding_curie_weiss_magnetization(const Json& req) {
  const double beta = detail::num_or(req, "beta", 1.5);
  const double J = detail::num_or(req, "coupling_J", 1.0);
  const auto rep = economics::herding_curie_weiss_magnetization::audit_herding_curie_weiss(beta, J);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& cw = rep.curie_weiss;
  return Json::object({
      {"op", "herding-curie-weiss-magnetization"},
      {"herding_curie_weiss_certified", rep.herding_curie_weiss_certified},
      {"curie_weiss", Json::object({
          {"beta", cw.beta},
          {"coupling_J", cw.coupling_J},
          {"coupling_K", cw.coupling_K},
          {"magnetization_m", cw.magnetization_m},
          {"self_consistency_err", cw.self_consistency_err},
          {"free_energy_at_m", cw.free_energy_at_m},
          {"free_energy_at_0", cw.free_energy_at_0},
          {"free_energy_gain", cw.free_energy_gain},
          {"susceptibility_chi", cw.susceptibility_chi},
          {"symmetry_broken", cw.symmetry_broken},
          {"K_sweep", to_arr(cw.K_sweep)},
          {"m_sweep", to_arr(cw.m_sweep)},
      })},
  });
}

// ============================================================================
// 123. Singh-Vives Differentiated Oligopoly Cournot-Bertrand Duality
// ============================================================================
inline Json op_differentiated_oligopoly_duality(const Json& req) {
  const double M = detail::num_or(req, "market_M", 12.0);
  const double g = detail::num_or(req, "gamma", 0.50);
  const auto rep = economics::differentiated_oligopoly_duality::audit_oligopoly_duality(M, g);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& d = rep.duality;
  return Json::object({
      {"op", "differentiated-oligopoly-duality"},
      {"oligopoly_duality_certified", rep.oligopoly_duality_certified},
      {"duality", Json::object({
          {"market_M", d.market_M},
          {"gamma", d.gamma},
          {"cournot_q", d.cournot_q},
          {"cournot_margin", d.cournot_margin},
          {"cournot_profit", d.cournot_profit},
          {"bertrand_q", d.bertrand_q},
          {"bertrand_margin", d.bertrand_margin},
          {"bertrand_profit", d.bertrand_profit},
          {"price_gap_C_minus_B", d.price_gap_C_minus_B},
          {"profit_gap_C_minus_B", d.profit_gap_C_minus_B},
          {"singh_vives_identity_err", d.singh_vives_identity_err},
          {"complements_reversal", d.complements_reversal},
          {"gamma_sweep", to_arr(d.gamma_sweep)},
          {"cournot_pi_sweep", to_arr(d.cournot_pi_sweep)},
          {"bertrand_pi_sweep", to_arr(d.bertrand_pi_sweep)},
      })},
  });
}

// ============================================================================
// 124. Spectral SIS Urban Transit Epidemic Threshold & Hub Fragility
// ============================================================================
inline Json op_urban_transit_sis_threshold(const Json& req) {
  const int m = static_cast<int>(detail::int_or(req, "hub_spokes_m", 9));
  const double tau = detail::num_or(req, "infection_tau", 0.50);
  const auto rep = urban::urban_transit_sis_threshold::audit_transit_sis(m, tau);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& s = rep.sis;
  return Json::object({
      {"op", "urban-transit-sis-threshold"},
      {"transit_sis_certified", rep.transit_sis_certified},
      {"sis", Json::object({
          {"hub_spokes_m", static_cast<std::int64_t>(s.hub_spokes_m)},
          {"infection_tau", s.infection_tau},
          {"star_lambda_max", s.star_lambda_max},
          {"star_threshold_tc", s.star_threshold_tc},
          {"ring_threshold_tc", s.ring_threshold_tc},
          {"fragility_ratio", s.fragility_ratio},
          {"star_hub_endemic", s.star_hub_endemic},
          {"star_spoke_endemic", s.star_spoke_endemic},
          {"ring_endemic", s.ring_endemic},
          {"nimfa_fixed_point_err", s.nimfa_fixed_point_err},
          {"hub_fragility_paradox", s.hub_fragility_paradox},
          {"tau_sweep", to_arr(s.tau_sweep)},
          {"star_hub_sweep", to_arr(s.star_hub_sweep)},
          {"ring_sweep", to_arr(s.ring_sweep)},
      })},
  });
}

// ============================================================================
// 125. Min-Plus Tropical Transit Network Calculus & PBOO Theorem
// ============================================================================
inline Json op_minplus_transit_network_calculus(const Json& req) {
  const double b = detail::num_or(req, "burst_b", 6.0);
  const double r = detail::num_or(req, "rate_r", 2.0);
  const double R1 = detail::num_or(req, "rate_R1", 4.0);
  const double T1 = detail::num_or(req, "lat_T1", 1.0);
  const double R2 = detail::num_or(req, "rate_R2", 3.0);
  const double T2 = detail::num_or(req, "lat_T2", 2.0);
  const auto rep = urban::minplus_transit_network_calculus::audit_minplus_transit(b, r, R1, T1, R2, T2);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& mp = rep.minplus;
  return Json::object({
      {"op", "minplus-transit-network-calculus"},
      {"transit_minplus_certified", rep.transit_minplus_certified},
      {"minplus", Json::object({
          {"burst_b", mp.burst_b},
          {"rate_r", mp.rate_r},
          {"bottleneck_R", mp.bottleneck_R},
          {"total_latency_T", mp.total_latency_T},
          {"pboo_delay", mp.pboo_delay},
          {"naive_delay", mp.naive_delay},
          {"pboo_delay_saving", mp.pboo_delay_saving},
          {"max_backlog", mp.max_backlog},
          {"inf_conv_grid_err", mp.inf_conv_grid_err},
          {"t_sweep", to_arr(mp.t_sweep)},
          {"arrival_sweep", to_arr(mp.arrival_sweep)},
          {"service_sweep", to_arr(mp.service_sweep)},
      })},
  });
}

// ============================================================================
// 126. Sato-Weitzman Noether Conservation Laws in Optimal Growth
// ============================================================================
inline Json op_sato_noether_growth_invariants(const Json& req) {
  const double A = detail::num_or(req, "productivity_A", 0.08);
  const double rho = detail::num_or(req, "discount_rho", 0.04);
  const double k0 = detail::num_or(req, "init_k0", 10.0);
  const auto rep = economics::sato_noether_growth_invariants::audit_sato_noether(A, rho, k0);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ng = rep.noether;
  return Json::object({
      {"op", "sato-noether-growth-invariants"},
      {"sato_noether_certified", rep.sato_noether_certified},
      {"noether", Json::object({
          {"productivity_A", ng.productivity_A},
          {"discount_rho", ng.discount_rho},
          {"init_k0", ng.init_k0},
          {"growth_rate_g", ng.growth_rate_g},
          {"optimal_saving_rate", ng.optimal_saving_rate},
          {"noether_I1_ratio", ng.noether_I1_ratio},
          {"noether_I2_shadow_k", ng.noether_I2_shadow_k},
          {"max_noether_drift", ng.max_noether_drift},
          {"weitzman_nnp_t0", ng.weitzman_nnp_t0},
          {"weitzman_nnp_err", ng.weitzman_nnp_err},
          {"transversality_t50", ng.transversality_t50},
          {"t_sweep", to_arr(ng.t_sweep)},
          {"capital_sweep", to_arr(ng.capital_sweep)},
          {"nnp_sweep", to_arr(ng.nnp_sweep)},
      })},
  });
}

// ============================================================================
// 127. Alon-Milman-Chung Spectral District Partitioning & Cheeger Sandwich
// ============================================================================
inline Json op_spectral_district_partitioning(const Json& req) {
  const double w = detail::num_or(req, "bridge_weight_w", 1.0);
  const auto rep = urban::spectral_district_partitioning::audit_district_cheeger(w);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ch = rep.cheeger;
  return Json::object({
      {"op", "spectral-district-partitioning"},
      {"district_cheeger_certified", rep.district_cheeger_certified},
      {"cheeger", Json::object({
          {"bridge_weight_w", ch.bridge_weight_w},
          {"cheeger_h_G", ch.cheeger_h_G},
          {"fiedler_lambda2", ch.fiedler_lambda2},
          {"cheeger_lower", ch.cheeger_lower},
          {"cheeger_upper", ch.cheeger_upper},
          {"fiedler_eig_residual", ch.fiedler_eig_residual},
          {"exact_bisection_recovered", ch.exact_bisection_recovered},
          {"w_sweep", to_arr(ch.w_sweep)},
          {"lam2_half_sweep", to_arr(ch.lam2_half_sweep)},
          {"h_G_sweep", to_arr(ch.h_G_sweep)},
          {"sqrt_2lam2_sweep", to_arr(ch.sqrt_2lam2_sweep)},
      })},
  });
}

// ============================================================================
// 128. Myerson-Satterthwaite Bilateral Trade Impossibility & Second-Best (OCTAL-256!)
// ============================================================================
inline Json op_bilateral_trade_impossibility(const Json& req) {
  const double L = detail::num_or(req, "scale_L", 1.0);
  const double d = detail::num_or(req, "threshold_delta", 0.25);
  const auto rep = economics::bilateral_trade_impossibility::audit_bilateral_trade(L, d);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& tr = rep.trade;
  return Json::object({
      {"op", "bilateral-trade-impossibility"},
      {"bilateral_impossibility_certified", rep.bilateral_impossibility_certified},
      {"trade", Json::object({
          {"scale_L", tr.scale_L},
          {"threshold_delta", tr.threshold_delta},
          {"first_best_welfare", tr.first_best_welfare},
          {"vcg_budget_balance", tr.vcg_budget_balance},
          {"second_best_welfare", tr.second_best_welfare},
          {"second_best_eff_ratio", tr.second_best_eff_ratio},
          {"info_deadweight_loss", tr.info_deadweight_loss},
          {"second_best_trade_prob", tr.second_best_trade_prob},
          {"active_welfare", tr.active_welfare},
          {"active_budget_balance", tr.active_budget_balance},
          {"active_budget_feasible", tr.active_budget_feasible},
          {"delta_sweep", to_arr(tr.delta_sweep)},
          {"welfare_sweep", to_arr(tr.welfare_sweep)},
          {"budget_sweep", to_arr(tr.budget_sweep)},
      })},
  });
}

// ============================================================================
// 129. Kramers-Moyal Inverse Gaussian First-Passage Default Barrier (Wave BL)
// ============================================================================
inline Json op_first_passage_default_barrier(const Json& req) {
  economics::first_passage_default_barrier::DefaultBarrierParams p{};
  p.equity_cushion_a = detail::num_or(req, "equity_cushion_a", 4.0);
  p.erosion_drift_mu = detail::num_or(req, "erosion_drift_mu", 1.0);
  p.asset_vol_sigma = detail::num_or(req, "asset_vol_sigma", 2.0);
  p.risk_free_r = detail::num_or(req, "risk_free_r", 0.25);
  p.recap_ceiling_L = detail::num_or(req, "recap_ceiling_L", 8.0);
  const auto rep = economics::first_passage_default_barrier::analyze_default_barrier(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& f = rep.fpt;
  return Json::object({
      {"op", "first-passage-default-barrier"},
      {"default_barrier_certified", rep.default_barrier_certified},
      {"fpt", Json::object({
          {"barrier_a", f.barrier_a},
          {"drift_mu", f.drift_mu},
          {"sigma", f.sigma},
          {"discount_s", f.discount_s},
          {"peclet_number", f.peclet_number},
          {"mean_tau", f.mean_tau},
          {"var_tau", f.var_tau},
          {"cv_squared", f.cv_squared},
          {"skewness", f.skewness},
          {"mode_tau", f.mode_tau},
          {"laplace_transform", f.laplace_transform},
          {"backward_ode_err", f.backward_ode_err},
          {"splitting_prob_upper", f.splitting_prob_upper},
          {"splitting_ode_err", f.splitting_ode_err},
          {"cdf_at_mean", f.cdf_at_mean},
          {"integral_mass_err", f.integral_mass_err},
          {"t_sweep", to_arr(f.t_sweep)},
          {"pdf_sweep", to_arr(f.pdf_sweep)},
          {"cdf_sweep", to_arr(f.cdf_sweep)},
      })},
  });
}

// ============================================================================
// 130. Forman Discrete Morse Urban Terrain Watershed Flow (Wave BL)
// ============================================================================
inline Json op_morse_terrain_watershed_flow(const Json& req) {
  urban::morse_terrain_watershed_flow::WatershedMorseParams p{};
  p.catchment_topology = static_cast<int>(std::lround(detail::num_or(req, "catchment_topology", 0.0)));
  p.retention_depth = detail::num_or(req, "retention_depth", 2.5);
  p.levee_saddle_height = detail::num_or(req, "levee_saddle_height", 1.5);
  const auto rep = urban::morse_terrain_watershed_flow::analyze_watershed_morse(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& m = rep.morse;
  return Json::object({
      {"op", "morse-terrain-watershed-flow"},
      {"watershed_morse_certified", rep.watershed_morse_certified},
      {"morse", Json::object({
          {"topology_mode", m.topology_mode},
          {"V", m.V}, {"E", m.E}, {"F", m.F},
          {"euler_chi", m.euler_chi},
          {"beta0", m.beta0}, {"beta1", m.beta1}, {"beta2", m.beta2},
          {"c0", m.c0}, {"c1", m.c1}, {"c2", m.c2},
          {"matched_01", m.matched_01}, {"matched_12", m.matched_12},
          {"morse_euler_sum", m.morse_euler_sum},
          {"euler_morse_err", m.euler_morse_err},
          {"cancellation_persistence", m.cancellation_persistence},
          {"weak_morse_holds", m.weak_morse_holds},
          {"strong_morse_holds", m.strong_morse_holds},
          {"gradient_acyclic", m.gradient_acyclic},
          {"d_sweep", to_arr(m.d_sweep)},
          {"persistence_sweep", to_arr(m.persistence_sweep)},
          {"crit_total_sweep", to_arr(m.crit_total_sweep)},
      })},
  });
}

// ============================================================================
// 131. Renyi Alpha-Divergence Tail-Risk Aggregation (Wave BM)
// ============================================================================
inline Json op_renyi_tail_risk_aggregation(const Json& req) {
  economics::renyi_tail_risk_aggregation::TailRiskParams p{};
  p.aversion_alpha = detail::num_or(req, "aversion_alpha", 2.0);
  p.stressed_crisis_prob = detail::num_or(req, "stressed_crisis_prob", 0.4);
  p.baseline_crisis_prob = detail::num_or(req, "baseline_crisis_prob", 0.1);
  const auto rep = economics::renyi_tail_risk_aggregation::analyze_tail_risk(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ry = rep.renyi;
  return Json::object({
      {"op", "renyi-tail-risk-aggregation"},
      {"tail_risk_certified", rep.tail_risk_certified},
      {"renyi", Json::object({
          {"alpha", ry.alpha},
          {"d_alpha", ry.d_alpha},
          {"d_half", ry.d_half},
          {"d_kl", ry.d_kl},
          {"d_chi2_renyi", ry.d_chi2_renyi},
          {"d_infty", ry.d_infty},
          {"hellinger_sq", ry.hellinger_sq},
          {"bhattacharyya_err", ry.bhattacharyya_err},
          {"chi2_identity_err", ry.chi2_identity_err},
          {"skew_symmetry_err", ry.skew_symmetry_err},
          {"dpi_coarse_d_alpha", ry.dpi_coarse_d_alpha},
          {"dpi_contraction", ry.dpi_contraction},
          {"additivity_err", ry.additivity_err},
          {"tail_amplification_ratio", rep.tail_amplification_ratio},
          {"alpha_sweep", to_arr(ry.alpha_sweep)},
          {"d_alpha_sweep", to_arr(ry.d_alpha_sweep)},
          {"coarse_sweep", to_arr(ry.coarse_sweep)},
      })},
  });
}

// ============================================================================
// 132. Gale-Shapley School Choice vs Boston Mechanism (Wave BM)
// ============================================================================
inline Json op_school_choice_boston_vs_da(const Json& req) {
  urban::school_choice_boston_vs_da::DistrictChoiceParams p{};
  p.district_mode = static_cast<int>(std::lround(detail::num_or(req, "district_mode", 0.0)));
  const auto rep = urban::school_choice_boston_vs_da::analyze_district_choice(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ch = rep.choice;
  return Json::object({
      {"op", "school-choice-boston-vs-da"},
      {"school_choice_certified", rep.school_choice_certified},
      {"choice", Json::object({
          {"instance_mode", ch.instance_mode},
          {"boston_blocking_pairs", ch.boston_blocking_pairs},
          {"student_da_blocking_pairs", ch.student_da_blocking_pairs},
          {"school_da_blocking_pairs", ch.school_da_blocking_pairs},
          {"boston_max_manip_gain", ch.boston_max_manip_gain},
          {"student_da_max_manip_gain", ch.student_da_max_manip_gain},
          {"da_rounds", ch.da_rounds},
          {"lattice_student_advantage", ch.lattice_student_advantage},
          {"lattice_school_advantage", ch.lattice_school_advantage},
          {"boston_unstable_or_manip", ch.boston_unstable_or_manip},
          {"da_stable_and_strategyproof", ch.da_stable_and_strategyproof},
          {"student_axis", to_arr(ch.student_axis)},
          {"boston_rank_curve", to_arr(ch.boston_rank_curve)},
          {"da_rank_curve", to_arr(ch.da_rank_curve)},
          {"school_da_rank_curve", to_arr(ch.school_da_rank_curve)},
      })},
  });
}

// ============================================================================
// 133. Max-Plus Rail Synchronization & Buffer Propagation (Wave BN)
// ============================================================================
inline Json op_maxplus_rail_buffer_propagation(const Json& req) {
  urban::maxplus_rail_buffer_propagation::RailSyncParams p{};
  p.turnaround_min = detail::num_or(req, "turnaround_min", 2.0);
  p.leg_ab_min = detail::num_or(req, "leg_ab_min", 5.0);
  p.leg_ba_min = detail::num_or(req, "leg_ba_min", 3.0);
  p.leg_bc_min = detail::num_or(req, "leg_bc_min", 4.0);
  p.leg_ca_min = detail::num_or(req, "leg_ca_min", 6.0);
  p.initial_delay_min = detail::num_or(req, "initial_delay_min", 3.0);
  p.recovery_buffer_min = detail::num_or(req, "recovery_buffer_min", 1.5);
  const auto rep = urban::maxplus_rail_buffer_propagation::analyze_rail_sync(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& sy = rep.sync;
  return Json::object({
      {"op", "maxplus-rail-buffer-propagation"},
      {"rail_sync_certified", rep.rail_sync_certified},
      {"sync", Json::object({
          {"self_dwell", sy.self_dwell},
          {"cycle2_mean", sy.cycle2_mean},
          {"cycle3_mean", sy.cycle3_mean},
          {"maxplus_eigenvalue", sy.maxplus_eigenvalue},
          {"critical_circuit_len", sy.critical_circuit_len},
          {"eigen_residual", sy.eigen_residual},
          {"kleene_idempotent_err", sy.kleene_idempotent_err},
          {"shock_delay", sy.shock_delay},
          {"buffer_slack", sy.buffer_slack},
          {"buffered_residual_delay", sy.buffered_residual_delay},
          {"unbuffered_asymptotic_delay", sy.unbuffered_asymptotic_delay},
          {"w20_sweep", to_arr(sy.w20_sweep)},
          {"lambda_sweep", to_arr(sy.lambda_sweep)},
          {"residual_delay_sweep", to_arr(sy.residual_delay_sweep)},
      })},
  });
}

// ============================================================================
// 134. Kinetic Wealth Exchange Boltzmann H-Theorem (Wave BN)
// ============================================================================
inline Json op_kinetic_wealth_boltzmann_h(const Json& req) {
  economics::kinetic_wealth_boltzmann_h::WealthKineticParams p{};
  p.wealth_polarization = detail::num_or(req, "wealth_polarization", 0.6);
  p.trade_horizon_T = detail::num_or(req, "trade_horizon_T", 6.0);
  const auto rep = economics::kinetic_wealth_boltzmann_h::analyze_kinetic_wealth(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& b = rep.boltzmann;
  return Json::object({
      {"op", "kinetic-wealth-boltzmann-h"},
      {"kinetic_wealth_certified", rep.kinetic_wealth_certified},
      {"boltzmann", Json::object({
          {"mean_energy_U", b.mean_energy_U},
          {"gibbs_ratio_r", b.gibbs_ratio_r},
          {"H_init", b.H_init},
          {"H_final", b.H_final},
          {"H_gibbs", b.H_gibbs},
          {"dH_dt_init", b.dH_dt_init},
          {"kl_init", b.kl_init},
          {"kl_final", b.kl_final},
          {"kl_lyapunov_err", b.kl_lyapunov_err},
          {"mass_conservation_err", b.mass_conservation_err},
          {"energy_conservation_err", b.energy_conservation_err},
          {"gibbs_detailed_balance_err", b.gibbs_detailed_balance_err},
          {"entropy_production_gain", rep.entropy_production_gain},
          {"t_sweep", to_arr(b.t_sweep)},
          {"H_sweep", to_arr(b.H_sweep)},
          {"kl_sweep", to_arr(b.kl_sweep)},
      })},
  });
}

// ============================================================================
// 135. 2-Wasserstein Multimodal Travel-Time Barycenter (Wave BO)
// ============================================================================
inline Json op_wasserstein_multimodal_barycenter(const Json& req) {
  urban::wasserstein_multimodal_barycenter::MultimodalBaryParams p{};
  p.rail_mean_min = detail::num_or(req, "rail_mean_min", 2.0);
  p.rail_std_min = detail::num_or(req, "rail_std_min", 1.0);
  p.bus_mean_min = detail::num_or(req, "bus_mean_min", 8.0);
  p.bus_std_min = detail::num_or(req, "bus_std_min", 3.0);
  p.bus_mode_share = detail::num_or(req, "bus_mode_share", 0.5);
  const auto rep = urban::wasserstein_multimodal_barycenter::analyze_multimodal_barycenter(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& by = rep.bary;
  return Json::object({
      {"op", "wasserstein-multimodal-barycenter"},
      {"multimodal_barycenter_certified", rep.multimodal_barycenter_certified},
      {"bary", Json::object({
          {"weight_lambda", by.weight_lambda},
          {"w2_distance", by.w2_distance},
          {"w2_sq", by.w2_sq},
          {"bary_mean", by.bary_mean},
          {"bary_std", by.bary_std},
          {"bary_var", by.bary_var},
          {"mixture_var", by.mixture_var},
          {"mixture_std", by.mixture_std},
          {"variance_inflation", by.variance_inflation},
          {"frechet_objective", by.frechet_objective},
          {"inflation_identity_err", by.inflation_identity_err},
          {"geodesic_speed_err", by.geodesic_speed_err},
          {"bures_fp_err", by.bures_fp_err},
          {"lam_sweep", to_arr(by.lam_sweep)},
          {"bary_std_sweep", to_arr(by.bary_std_sweep)},
          {"mix_std_sweep", to_arr(by.mix_std_sweep)},
      })},
  });
}

// ============================================================================
// 136. Rubinstein Alternating-Offers Subgame Bargaining (Wave BO)
// ============================================================================
inline Json op_rubinstein_subgame_bargaining(const Json& req) {
  economics::rubinstein_subgame_bargaining::WageBargainingParams p{};
  p.match_surplus_S = detail::num_or(req, "match_surplus_S", 10.0);
  p.firm_discount_d1 = detail::num_or(req, "firm_discount_d1", 0.8);
  p.worker_discount_d2 = detail::num_or(req, "worker_discount_d2", 0.6);
  const auto rep = economics::rubinstein_subgame_bargaining::analyze_wage_bargaining(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& bg = rep.barg;
  return Json::object({
      {"op", "rubinstein-subgame-bargaining"},
      {"bargaining_certified", rep.bargaining_certified},
      {"barg", Json::object({
          {"surplus_S", bg.surplus_S},
          {"delta1", bg.delta1},
          {"delta2", bg.delta2},
          {"spe_x1", bg.spe_x1},
          {"spe_x2", bg.spe_x2},
          {"odd_y1", bg.odd_y1},
          {"odd_y2", bg.odd_y2},
          {"first_mover_gap", bg.first_mover_gap},
          {"efficiency_err", bg.efficiency_err},
          {"p1_indiff_err", bg.p1_indiff_err},
          {"p2_indiff_err", bg.p2_indiff_err},
          {"brw_nash_x1", bg.brw_nash_x1},
          {"finite_T40_x1", bg.finite_T40_x1},
          {"finite_conv_err", bg.finite_conv_err},
          {"d1_sweep", to_arr(bg.d1_sweep)},
          {"x1_sweep", to_arr(bg.x1_sweep)},
          {"nash_sweep", to_arr(bg.nash_sweep)},
      })},
  });
}

// ============================================================================
// 137. Urban Evacuation Edmonds-Karp Max-Flow = Min-Cut (Wave BP)
// ============================================================================
inline Json op_urban_evacuation_maxflow_mincut(const Json& req) {
  urban::urban_evacuation_maxflow_mincut::EvacuationParams p{};
  p.primary_bridge_cap = detail::num_or(req, "primary_bridge_cap", 4.0);
  p.north_arterial_cap = detail::num_or(req, "north_arterial_cap", 10.0);
  p.south_arterial_cap = detail::num_or(req, "south_arterial_cap", 10.0);
  const auto rep = urban::urban_evacuation_maxflow_mincut::analyze_evacuation(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& nw = rep.network;
  return Json::object({
      {"op", "urban-evacuation-maxflow-mincut"},
      {"evacuation_certified", rep.evacuation_certified},
      {"network", Json::object({
          {"bridge_cb", nw.bridge_cb},
          {"max_flow", nw.max_flow},
          {"min_cut_cap", nw.min_cut_cap},
          {"duality_gap", nw.duality_gap},
          {"max_conservation_err", nw.max_conservation_err},
          {"comp_slackness_err", nw.comp_slackness_err},
          {"augmenting_paths", nw.augmenting_paths},
          {"cut_size_S", nw.cut_size_S},
          {"analytic_formula", nw.analytic_formula},
          {"bridge_shadow_price", nw.bridge_shadow_price},
          {"bridge_is_binding", rep.bridge_is_binding},
          {"cb_sweep", to_arr(nw.cb_sweep)},
          {"flow_sweep", to_arr(nw.flow_sweep)},
          {"cut_sweep", to_arr(nw.cut_sweep)},
      })},
  });
}

// ============================================================================
// 138. Stochastic Resonance Policy Signal Amplification (Wave BP)
// ============================================================================
inline Json op_stochastic_resonance_policy_signal(const Json& req) {
  economics::stochastic_resonance_policy_signal::PolicySignalParams p{};
  p.regime_barrier_dV = detail::num_or(req, "regime_barrier_dV", 2.0);
  p.policy_signal_A = detail::num_or(req, "policy_signal_A", 0.2);
  p.market_noise_D = detail::num_or(req, "market_noise_D", 1.0);
  p.business_cycle_omega = detail::num_or(req, "business_cycle_omega", 0.1);
  const auto rep = economics::stochastic_resonance_policy_signal::analyze_policy_resonance(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& sr = rep.sr;
  return Json::object({
      {"op", "stochastic-resonance-policy-signal"},
      {"policy_resonance_certified", rep.policy_resonance_certified},
      {"sr", Json::object({
          {"barrier_dV", sr.barrier_dV},
          {"active_noise_D", sr.active_noise_D},
          {"optimal_noise_D_star", sr.optimal_noise_D_star},
          {"kramers_rate_active", sr.kramers_rate_active},
          {"snr_active", sr.snr_active},
          {"snr_peak", sr.snr_peak},
          {"snr_low_noise", sr.snr_low_noise},
          {"snr_high_noise", sr.snr_high_noise},
          {"resonance_gain_vs_low", sr.resonance_gain_vs_low},
          {"resonance_gain_vs_high", sr.resonance_gain_vs_high},
          {"stationarity_err", sr.stationarity_err},
          {"log_concavity_at_peak", sr.log_concavity_at_peak},
          {"snr_efficiency_ratio", rep.snr_efficiency_ratio},
          {"D_sweep", to_arr(sr.D_sweep)},
          {"snr_sweep", to_arr(sr.snr_sweep)},
          {"kramers_sweep", to_arr(sr.kramers_sweep)},
      })},
  });
}

// ============================================================================
// 139. Freund-Schapire Hedge Minimax Zero-Sum Learning (Wave BQ)
// ============================================================================
inline Json op_hedge_regret_zero_sum_nash(const Json& req) {
  economics::hedge_regret_zero_sum_nash::ZeroSumLearningParams p{};
  p.inspection_penalty_r = detail::num_or(req, "inspection_penalty_r", 3.0);
  p.trading_rounds_T = static_cast<int>(std::lround(detail::num_or(req, "trading_rounds_T", 400.0)));
  const auto rep = economics::hedge_regret_zero_sum_nash::analyze_hedge_nash(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& m = rep.mwu;
  return Json::object({
      {"op", "hedge-regret-zero-sum-nash"},
      {"hedge_nash_certified", rep.hedge_nash_certified},
      {"mwu", Json::object({
          {"payoff_ratio_r", m.payoff_ratio_r},
          {"horizon_T", m.horizon_T},
          {"minimax_value", m.minimax_value},
          {"nash_p0_star", m.nash_p0_star},
          {"saddle_err", m.saddle_err},
          {"emp_p0_bar", m.emp_p0_bar},
          {"emp_q0_bar", m.emp_q0_bar},
          {"emp_game_val", m.emp_game_val},
          {"avg_regret_row", m.avg_regret_row},
          {"avg_regret_col", m.avg_regret_col},
          {"theoretical_regret_bound", m.theoretical_regret_bound},
          {"nash_duality_gap", m.nash_duality_gap},
          {"gap_regret_slack", m.gap_regret_slack},
          {"t_sweep", to_arr(m.t_sweep)},
          {"gap_sweep", to_arr(m.gap_sweep)},
          {"bound_sweep", to_arr(m.bound_sweep)},
      })},
  });
}

// ============================================================================
// 140. Spence Labor Credential Signaling & Cho-Kreps Refinement (Wave BQ)
// ============================================================================
inline Json op_spence_labor_credential_signaling(const Json& req) {
  economics::spence_labor_credential_signaling::CredentialSignalingParams p{};
  p.high_productivity = detail::num_or(req, "high_productivity", 10.0);
  p.low_productivity = detail::num_or(req, "low_productivity", 4.0);
  p.high_worker_share = detail::num_or(req, "high_worker_share", 0.7);
  const auto rep = economics::spence_labor_credential_signaling::analyze_credential_signaling(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& sp = rep.spence;
  return Json::object({
      {"op", "spence-labor-credential-signaling"},
      {"signaling_certified", rep.signaling_certified},
      {"spence", Json::object({
          {"theta_H", sp.theta_H},
          {"theta_L", sp.theta_L},
          {"high_share_lam", sp.high_share_lam},
          {"e_min_riley", sp.e_min_riley},
          {"e_max_sep", sp.e_max_sep},
          {"sep_interval_width", sp.sep_interval_width},
          {"u_H_riley", sp.u_H_riley},
          {"u_L_riley", sp.u_L_riley},
          {"w_pool", sp.w_pool},
          {"pareto_threshold_lam", sp.pareto_threshold_lam},
          {"high_type_pool_gain", sp.high_type_pool_gain},
          {"pareto_factor_err", sp.pareto_factor_err},
          {"signaling_dwl", sp.signaling_dwl},
          {"low_ic_binding_err", sp.low_ic_binding_err},
          {"pooling_pareto_dominates", sp.pooling_pareto_dominates},
          {"cho_kreps_breaks_pooling", sp.cho_kreps_breaks_pooling},
          {"lam_sweep", to_arr(sp.lam_sweep)},
          {"w_pool_sweep", to_arr(sp.w_pool_sweep)},
          {"u_riley_sweep", to_arr(sp.u_riley_sweep)},
      })},
  });
}

// ============================================================================
// 141. Nagel-Schreckenberg / Rule-184 Traffic Fundamental Diagram (Wave BR)
// ============================================================================
inline Json op_nagel_schreckenberg_fundamental_diagram(const Json& req) {
  urban::nagel_schreckenberg_fundamental_diagram::TrafficDiagramParams p{};
  p.road_cells_L = static_cast<int>(std::lround(detail::num_or(req, "road_cells_L", 60.0)));
  p.vehicle_count_N = static_cast<int>(std::lround(detail::num_or(req, "vehicle_count_N", 15.0)));
  p.speed_limit_vmax = static_cast<int>(std::lround(detail::num_or(req, "speed_limit_vmax", 3.0)));
  const auto rep = urban::nagel_schreckenberg_fundamental_diagram::analyze_traffic_diagram(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ca = rep.ca;
  return Json::object({
      {"op", "nagel-schreckenberg-fundamental-diagram"},
      {"traffic_ca_certified", rep.traffic_ca_certified},
      {"ca", Json::object({
          {"ring_length_L", ca.ring_length_L},
          {"num_vehicles_N", ca.num_vehicles_N},
          {"v_max", ca.v_max},
          {"density_rho", ca.density_rho},
          {"critical_rho_c", ca.critical_rho_c},
          {"max_capacity_J", ca.max_capacity_J},
          {"analytic_flux_J", ca.analytic_flux_J},
          {"simulated_flux_J", ca.simulated_flux_J},
          {"flux_diagram_err", ca.flux_diagram_err},
          {"mean_velocity", ca.mean_velocity},
          {"wave_speed", ca.wave_speed},
          {"mass_conservation_err", ca.mass_conservation_err},
          {"jammed_phase", ca.jammed_phase},
          {"capacity_utilization", rep.capacity_utilization},
          {"rho_sweep", to_arr(ca.rho_sweep)},
          {"flux_sweep", to_arr(ca.flux_sweep)},
          {"velocity_sweep", to_arr(ca.velocity_sweep)},
      })},
  });
}

// ============================================================================
// 142. Jarzynski-Crooks Thermodynamic Length Transition Bounds (Wave BR)
// ============================================================================
inline Json op_irreversible_transition_cost_bounds(const Json& req) {
  economics::irreversible_transition_cost_bounds::TransitionCostParams p{};
  p.init_tax_stiffness = detail::num_or(req, "init_tax_stiffness", 1.0);
  p.target_tax_stiffness = detail::num_or(req, "target_tax_stiffness", 4.0);
  p.transition_years_tau = detail::num_or(req, "transition_years_tau", 2.0);
  p.precision_beta = detail::num_or(req, "precision_beta", 1.0);
  p.equilibrium_shift_dF = detail::num_or(req, "equilibrium_shift_dF", 3.0);
  const auto rep = economics::irreversible_transition_cost_bounds::analyze_transition_bounds(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& jc = rep.jc;
  return Json::object({
      {"op", "irreversible-transition-cost-bounds"},
      {"transition_bounds_certified", rep.transition_bounds_certified},
      {"jc", Json::object({
          {"lam0", jc.lam0},
          {"lam1", jc.lam1},
          {"duration_tau", jc.duration_tau},
          {"thermo_length_L", jc.thermo_length_L},
          {"w_diss_optimal", jc.w_diss_optimal},
          {"w_diss_linear", jc.w_diss_linear},
          {"geodesic_savings_frac", jc.geodesic_savings_frac},
          {"linear_over_opt_ratio", jc.linear_over_opt_ratio},
          {"work_variance_opt", jc.work_variance_opt},
          {"jarzynski_lhs_err", jc.jarzynski_lhs_err},
          {"crooks_symmetry_err", jc.crooks_symmetry_err},
          {"second_law_viol_prob", jc.second_law_viol_prob},
          {"tau_sweep", to_arr(jc.tau_sweep)},
          {"w_opt_sweep", to_arr(jc.w_opt_sweep)},
          {"w_lin_sweep", to_arr(jc.w_lin_sweep)},
      })},
  });
}

// ============================================================================
// 143. Sparse Urban Sensor Compressed Sensing l1 Recovery (Wave BS)
// ============================================================================
inline Json op_sparse_urban_sensor_l1_recovery(const Json& req) {
  urban::sparse_urban_sensor_l1_recovery::SensorRecoveryParams p{};
  p.frame_coherence_c = detail::num_or(req, "frame_coherence_c", 0.5);
  p.leak_magnitude_s = detail::num_or(req, "leak_magnitude_s", 6.0);
  const auto rep = urban::sparse_urban_sensor_l1_recovery::analyze_sensor_recovery(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& cs = rep.cs;
  return Json::object({
      {"op", "sparse-urban-sensor-l1-recovery"},
      {"sensor_recovery_certified", rep.sensor_recovery_certified},
      {"cs", Json::object({
          {"frame_cosine_c", cs.frame_cosine_c},
          {"signal_amp_s", cs.signal_amp_s},
          {"mutual_coherence_mu", cs.mutual_coherence_mu},
          {"welch_lower_bound", cs.welch_lower_bound},
          {"tight_frame_err", cs.tight_frame_err},
          {"l1_recovery_err", cs.l1_recovery_err},
          {"l2_recovery_err", cs.l2_recovery_err},
          {"l1_vertex_margin", cs.l1_vertex_margin},
          {"nullspace_ratio", cs.nullspace_ratio},
          {"l2_false_alarm_leakage", rep.l2_false_alarm_leakage},
          {"nsp_certified", cs.nsp_certified},
          {"c_sweep", to_arr(cs.c_sweep)},
          {"l2_err_sweep", to_arr(cs.l2_err_sweep)},
          {"mu_sweep", to_arr(cs.mu_sweep)},
      })},
  });
}

// ============================================================================
// 144. Hotelling Linear-City Spatial Differentiation (DODECA-144 / 288!)
// ============================================================================
inline Json op_hotelling_linear_city_pricing(const Json& req) {
  urban::hotelling_linear_city_pricing::LinearCityParams p{};
  p.quadratic_transport_t = detail::num_or(req, "quadratic_transport_t", 12.0);
  p.retail_cost_c = detail::num_or(req, "retail_cost_c", 2.0);
  p.store_inward_a = detail::num_or(req, "store_inward_a", 0.0);
  const auto rep = urban::hotelling_linear_city_pricing::analyze_linear_city(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& h = rep.hotelling;
  return Json::object({
      {"op", "hotelling-linear-city-pricing"},
      {"hotelling_city_certified", rep.hotelling_city_certified},
      {"hotelling", Json::object({
          {"transport_t", h.transport_t},
          {"marginal_cost_c", h.marginal_cost_c},
          {"active_loc_a", h.active_loc_a},
          {"active_price", h.active_price},
          {"active_profit", h.active_profit},
          {"active_transport_cost", h.active_transport_cost},
          {"spe_price", h.spe_price},
          {"spe_profit", h.spe_profit},
          {"spe_transport_cost", h.spe_transport_cost},
          {"social_min_transport", h.social_min_transport},
          {"transport_poa_ratio", h.transport_poa_ratio},
          {"strategic_loc_deriv", h.strategic_loc_deriv},
          {"transport_quad_err", h.transport_quad_err},
          {"a_sweep", to_arr(h.a_sweep)},
          {"profit_sweep", to_arr(h.profit_sweep)},
          {"transport_sweep", to_arr(h.transport_sweep)},
      })},
  });
}

// ============================================================================
// 145. Vasicek Affine Yield Curve & OU Spectral Gap (Wave BT)
// ============================================================================
inline Json op_vasicek_yield_curve_spectral(const Json& req) {
  economics::vasicek_yield_curve_spectral::VasicekCurveParams p{};
  p.short_rate_r0 = detail::num_or(req, "short_rate_r0", 0.03);
  p.mean_rate_rbar = detail::num_or(req, "mean_rate_rbar", 0.06);
  p.reversion_theta = detail::num_or(req, "reversion_theta", 0.5);
  p.rate_vol_sigma = detail::num_or(req, "rate_vol_sigma", 0.04);
  p.maturity_T = detail::num_or(req, "maturity_T", 10.0);
  const auto rep = economics::vasicek_yield_curve_spectral::analyze_vasicek_curve(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ou = rep.ou;
  return Json::object({
      {"op", "vasicek-yield-curve-spectral"},
      {"vasicek_curve_certified", rep.vasicek_curve_certified},
      {"term_spread_bps", rep.term_spread_bps},
      {"convexity_bias_bps", rep.convexity_bias_bps},
      {"bond_duration_B", rep.bond_duration_B},
      {"ou", Json::object({
          {"r0", ou.r0},
          {"r_bar", ou.r_bar},
          {"theta", ou.theta},
          {"sigma", ou.sigma},
          {"horizon_T", ou.horizon_T},
          {"stationary_var", ou.stationary_var},
          {"trans_mean_T", ou.trans_mean_T},
          {"trans_var_T", ou.trans_var_T},
          {"spectral_gap_lam1", ou.spectral_gap_lam1},
          {"B_T", ou.B_T},
          {"bond_price_P", ou.bond_price_P},
          {"spot_yield_Y", ou.spot_yield_Y},
          {"long_rate_R_inf", ou.long_rate_R_inf},
          {"convexity_adj", ou.convexity_adj},
          {"riccati_B_ode_err", ou.riccati_B_ode_err},
          {"riccati_A_ode_err", ou.riccati_A_ode_err},
          {"T_sweep", to_arr(ou.T_sweep)},
          {"yield_sweep", to_arr(ou.yield_sweep)},
          {"trans_mean_sweep", to_arr(ou.trans_mean_sweep)},
      })},
  });
}

// ============================================================================
// 146. Kirchhoff Matrix-Tree Spanning-Tree Grid Redundancy (Wave BT)
// ============================================================================
inline Json op_spanning_tree_grid_redundancy(const Json& req) {
  urban::spanning_tree_grid_redundancy::GridRedundancyParams p{};
  p.main_chord_conductance = detail::num_or(req, "main_chord_conductance", 1.0);
  p.cross_chord_conductance = detail::num_or(req, "cross_chord_conductance", 1.0);
  const auto rep = urban::spanning_tree_grid_redundancy::analyze_grid_redundancy(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& k = rep.kirchhoff;
  return Json::object({
      {"op", "spanning-tree-grid-redundancy"},
      {"grid_redundancy_certified", rep.grid_redundancy_certified},
      {"weighted_spanning_trees", rep.weighted_spanning_trees},
      {"redundancy_over_ring", rep.redundancy_over_ring},
      {"chord_criticality", rep.chord_criticality},
      {"kirchhoff", Json::object({
          {"chord_w", k.chord_w},
          {"cross_c", k.cross_c},
          {"det_reduced_L", k.det_reduced_L},
          {"enumerated_tree_sum", k.enumerated_tree_sum},
          {"matrix_tree_err", k.matrix_tree_err},
          {"prob_chord_w", k.prob_chord_w},
          {"prob_cross_c", k.prob_cross_c},
          {"prob_cycle_edge", k.prob_cycle_edge},
          {"foster_prob_sum", k.foster_prob_sum},
          {"foster_sum_err", k.foster_sum_err},
          {"reff_chord_w", k.reff_chord_w},
          {"tree_entropy_log", k.tree_entropy_log},
          {"w_sweep", to_arr(k.w_sweep)},
          {"tau_sweep", to_arr(k.tau_sweep)},
          {"prob_w_sweep", to_arr(k.prob_w_sweep)},
      })},
  });
}

// ============================================================================
// 147. Steady-State Kalman Riccati Macro Nowcasting (Wave BU)
// ============================================================================
inline Json op_kalman_macro_nowcasting_riccati(const Json& req) {
  economics::kalman_macro_nowcasting_riccati::MacroNowcastParams p{};
  p.gdp_persistence_a = detail::num_or(req, "gdp_persistence_a", 0.8);
  p.shock_variance_Q = detail::num_or(req, "shock_variance_Q", 1.0);
  p.survey_noise_R = detail::num_or(req, "survey_noise_R", 2.0);
  const auto rep = economics::kalman_macro_nowcasting_riccati::analyze_macro_nowcast(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& kl = rep.kalman;
  return Json::object({
      {"op", "kalman-macro-nowcasting-riccati"},
      {"nowcasting_certified", rep.nowcasting_certified},
      {"optimal_nowcast_weight", rep.optimal_nowcast_weight},
      {"steady_nowcast_mse", rep.steady_nowcast_mse},
      {"noise_filtering_pct", rep.noise_filtering_pct},
      {"kalman", Json::object({
          {"persist_a", kl.persist_a},
          {"process_Q", kl.process_Q},
          {"obs_noise_R", kl.obs_noise_R},
          {"prior_var_P", kl.prior_var_P},
          {"posterior_var", kl.posterior_var},
          {"kalman_gain_K", kl.kalman_gain_K},
          {"innovation_var_S", kl.innovation_var_S},
          {"closed_loop_eig", kl.closed_loop_eig},
          {"dare_residual", kl.dare_residual},
          {"iter_conv_err", kl.iter_conv_err},
          {"raw_obs_gain_frac", kl.raw_obs_gain_frac},
          {"R_sweep", to_arr(kl.R_sweep)},
          {"gain_sweep", to_arr(kl.gain_sweep)},
          {"post_var_sweep", to_arr(kl.post_var_sweep)},
      })},
  });
}

// ============================================================================
// 148. Akerlof Lemons Adverse-Selection Collapse (Wave BU)
// ============================================================================
inline Json op_adverse_selection_lemons_collapse(const Json& req) {
  economics::adverse_selection_lemons_collapse::LemonsMarketParams p{};
  p.buyer_valuation_alpha = detail::num_or(req, "buyer_valuation_alpha", 1.5);
  p.minimum_quality_floor = detail::num_or(req, "minimum_quality_floor", 0.2);
  const auto rep = economics::adverse_selection_lemons_collapse::analyze_lemons_collapse(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& lm = rep.lemons;
  return Json::object({
      {"op", "adverse-selection-lemons-collapse"},
      {"lemons_certified", rep.lemons_certified},
      {"market_volume_pct", rep.market_volume_pct},
      {"welfare_retained_pct", rep.welfare_retained_pct},
      {"deadweight_loss", rep.deadweight_loss},
      {"lemons", Json::object({
          {"buyer_mult_alpha", lm.buyer_mult_alpha},
          {"quality_floor_q0", lm.quality_floor_q0},
          {"full_trade_alpha_c", lm.full_trade_alpha_c},
          {"eq_cutoff_p", lm.eq_cutoff_p},
          {"traded_fraction", lm.traded_fraction},
          {"first_best_welfare", lm.first_best_welfare},
          {"eq_welfare", lm.eq_welfare},
          {"adverse_sel_dwl", lm.adverse_sel_dwl},
          {"welfare_efficiency", lm.welfare_efficiency},
          {"fixed_point_err", lm.fixed_point_err},
          {"iter_conv_err", lm.iter_conv_err},
          {"complete_collapse", lm.complete_collapse},
          {"full_trade_achieved", lm.full_trade_achieved},
          {"alpha_sweep", to_arr(lm.alpha_sweep)},
          {"traded_frac_sweep", to_arr(lm.traded_frac_sweep)},
          {"efficiency_sweep", to_arr(lm.efficiency_sweep)},
      })},
  });
}

// ============================================================================
// 149. PageRank Perron-Frobenius Transit Hub Centrality (Wave BV)
// ============================================================================
inline Json op_pagerank_transit_hub_centrality(const Json& req) {
  urban::pagerank_transit_hub_centrality::HubCentralityParams p{};
  p.transfer_damping_alpha = detail::num_or(req, "transfer_damping_alpha", 0.8);
  const auto rep = urban::pagerank_transit_hub_centrality::analyze_hub_centrality(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_arr4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& pr = rep.pr;
  return Json::object({
      {"op", "pagerank-transit-hub-centrality"},
      {"hub_centrality_certified", rep.hub_centrality_certified},
      {"central_hub_share", rep.central_hub_share},
      {"peripheral_feeder_share", rep.peripheral_feeder_share},
      {"hub_dominance_ratio", rep.hub_dominance_ratio},
      {"pr", Json::object({
          {"damping_alpha", pr.damping_alpha},
          {"pi_exact", to_arr4(pr.pi_exact)},
          {"pi_power", to_arr4(pr.pi_power)},
          {"eigen_residual_l1", pr.eigen_residual_l1},
          {"power_conv_err", pr.power_conv_err},
          {"prob_sum_err", pr.prob_sum_err},
          {"hub_to_feeder_ratio", pr.hub_to_feeder_ratio},
          {"spectral_gap_bound", pr.spectral_gap_bound},
          {"shannon_entropy", pr.shannon_entropy},
          {"alpha_sweep", to_arr(pr.alpha_sweep)},
          {"hub_pi0_sweep", to_arr(pr.hub_pi0_sweep)},
          {"feeder_pi3_sweep", to_arr(pr.feeder_pi3_sweep)},
      })},
  });
}

// ============================================================================
// 150. Goodwin Growth Cycle & Lotka-Volterra Hamiltonian Invariant (Wave BV)
// ============================================================================
inline Json op_goodwin_growth_cycle_invariant(const Json& req) {
  economics::goodwin_growth_cycle_invariant::GoodwinCycleParams p{};
  p.profit_growth_alpha = detail::num_or(req, "profit_growth_alpha", 1.0);
  p.wage_drag_beta = detail::num_or(req, "wage_drag_beta", 1.0);
  p.wage_decay_gamma = detail::num_or(req, "wage_decay_gamma", 1.0);
  p.phillips_slope_delta = detail::num_or(req, "phillips_slope_delta", 1.0);
  p.initial_boom_amp = detail::num_or(req, "initial_boom_amp", 0.4);
  const auto rep = economics::goodwin_growth_cycle_invariant::analyze_goodwin_cycle(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& lv = rep.lv;
  return Json::object({
      {"op", "goodwin-growth-cycle-invariant"},
      {"goodwin_cycle_certified", rep.goodwin_cycle_certified},
      {"long_run_employment", rep.long_run_employment},
      {"long_run_wage_share", rep.long_run_wage_share},
      {"cycle_energy_invariant", rep.cycle_energy_invariant},
      {"lv", Json::object({
          {"u_star", lv.u_star},
          {"v_star", lv.v_star},
          {"H_min", lv.H_min},
          {"H_init", lv.H_init},
          {"H_excess", lv.H_excess},
          {"max_H_drift", lv.max_H_drift},
          {"dH_dt_analytic_err", lv.dH_dt_analytic_err},
          {"linear_period_T0", lv.linear_period_T0},
          {"orbit_avg_u", lv.orbit_avg_u},
          {"orbit_avg_v", lv.orbit_avg_v},
          {"u_max_orbit", lv.u_max_orbit},
          {"v_max_orbit", lv.v_max_orbit},
          {"t_sweep", to_arr(lv.t_sweep)},
          {"u_sweep", to_arr(lv.u_sweep)},
          {"v_sweep", to_arr(lv.v_sweep)},
      })},
  });
}

// ============================================================================
// 151. Blackwell Garbling Information Dominance (Wave BW)
// ============================================================================
inline Json op_blackwell_information_dominance(const Json& req) {
  economics::blackwell_information_dominance::InfoDominanceParams p{};
  p.signal_error_p = detail::num_or(req, "signal_error_p", 0.10);
  p.disclosure_noise_eps = detail::num_or(req, "disclosure_noise_eps", 0.20);
  const auto rep = economics::blackwell_information_dominance::analyze_info_dominance(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& bw = rep.bw;
  return Json::object({
      {"op", "blackwell-information-dominance"},
      {"blackwell_certified", rep.blackwell_certified},
      {"decision_value_retained", rep.decision_value_retained},
      {"info_bits_destroyed", rep.info_bits_destroyed},
      {"zonoid_contraction_factor", rep.zonoid_contraction_factor},
      {"bw", Json::object({
          {"base_error_p", bw.base_error_p},
          {"garbling_eps", bw.garbling_eps},
          {"garbled_error_q", bw.garbled_error_q},
          {"det_zonoid_P", bw.det_zonoid_P},
          {"det_zonoid_Q", bw.det_zonoid_Q},
          {"bayes_value_P", bw.bayes_value_P},
          {"bayes_value_Q", bw.bayes_value_Q},
          {"value_loss_garbling", bw.value_loss_garbling},
          {"mi_bits_P", bw.mi_bits_P},
          {"mi_bits_Q", bw.mi_bits_Q},
          {"mi_loss_bits", bw.mi_loss_bits},
          {"factorization_err", bw.factorization_err},
          {"blackwell_dominates", bw.blackwell_dominates},
          {"eps_sweep", to_arr(bw.eps_sweep)},
          {"bayes_val_sweep", to_arr(bw.bayes_val_sweep)},
          {"mi_sweep", to_arr(bw.mi_sweep)},
      })},
  });
}

// ============================================================================
// 152. Tiebout Fiscal Sorting & KL Welfare Gain (Wave BW)
// ============================================================================
inline Json op_tiebout_jurisdiction_sorting(const Json& req) {
  urban::tiebout_jurisdiction_sorting::JurisdictionParams p{};
  p.high_demand_taste = detail::num_or(req, "high_demand_taste", 12.0);
  p.low_demand_taste = detail::num_or(req, "low_demand_taste", 4.0);
  p.public_good_cost = detail::num_or(req, "public_good_cost", 1.0);
  const auto rep = urban::tiebout_jurisdiction_sorting::analyze_jurisdiction_sorting(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& tb = rep.tiebout;
  return Json::object({
      {"op", "tiebout-jurisdiction-sorting"},
      {"tiebout_certified", rep.tiebout_certified},
      {"per_capita_sorting_dividend", rep.per_capita_sorting_dividend},
      {"taste_heterogeneity_kl", rep.taste_heterogeneity_kl},
      {"fiscal_divergence_ratio", rep.fiscal_divergence_ratio},
      {"tiebout", Json::object({
          {"taste_high", tb.taste_high},
          {"taste_low", tb.taste_low},
          {"unit_cost_c", tb.unit_cost_c},
          {"G_mixed", tb.G_mixed},
          {"G_sorted_H", tb.G_sorted_H},
          {"G_sorted_L", tb.G_sorted_L},
          {"gain_high_type", tb.gain_high_type},
          {"gain_low_type", tb.gain_low_type},
          {"avg_sorting_gain", tb.avg_sorting_gain},
          {"kl_formula_gain", tb.kl_formula_gain},
          {"kl_identity_err", tb.kl_identity_err},
          {"samuelson_mixed_err", tb.samuelson_mixed_err},
          {"strict_pareto_gain", tb.strict_pareto_gain},
          {"tH_sweep", to_arr(tb.tH_sweep)},
          {"gain_H_sweep", to_arr(tb.gain_H_sweep)},
          {"gain_L_sweep", to_arr(tb.gain_L_sweep)},
          {"avg_gain_sweep", to_arr(tb.avg_gain_sweep)},
      })},
  });
}

// ============================================================================
// 153. Laguerre Power-Diagram Urban Service Catchment (Wave BX)
// ============================================================================
inline Json op_laguerre_service_catchment(const Json& req) {
  urban::laguerre_service_catchment::ServiceCatchmentParams p{};
  p.west_hub_quota = detail::num_or(req, "west_hub_quota", 5.0);
  p.east_hub_quota = detail::num_or(req, "east_hub_quota", 3.0);
  const auto rep = urban::laguerre_service_catchment::analyze_service_catchment(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_arr3 = [](const std::array<double, 3>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& lg = rep.laguerre;
  return Json::object({
      {"op", "laguerre-service-catchment"},
      {"catchment_certified", rep.catchment_certified},
      {"central_hub_quota", rep.central_hub_quota},
      {"total_commute_cost", rep.total_commute_cost},
      {"capacity_rebalance_cost", rep.capacity_rebalance_cost},
      {"laguerre", Json::object({
          {"hub_x", to_arr3(lg.hub_x)},
          {"target_q", to_arr3(lg.target_q)},
          {"dual_weights_w", to_arr3(lg.dual_weights_w)},
          {"b01", lg.b01},
          {"b12", lg.b12},
          {"cell_len", to_arr3(lg.cell_len)},
          {"quota_match_err", lg.quota_match_err},
          {"radical_axis_err", lg.radical_axis_err},
          {"total_transport_cost", lg.total_transport_cost},
          {"voronoi_min_cost", lg.voronoi_min_cost},
          {"capacity_cost_excess", lg.capacity_cost_excess},
          {"q0_sweep", to_arr(lg.q0_sweep)},
          {"cost_sweep", to_arr(lg.cost_sweep)},
          {"w0_sweep", to_arr(lg.w0_sweep)},
      })},
  });
}

// ============================================================================
// 154. Kaldor-Brusselator Endogenous Hopf Business Cycle (Wave BX)
// ============================================================================
inline Json op_kaldor_hopf_business_cycle(const Json& req) {
  economics::kaldor_hopf_business_cycle::KaldorHopfParams p{};
  p.baseline_output_a = detail::num_or(req, "baseline_output_a", 1.0);
  p.accelerator_b = detail::num_or(req, "accelerator_b", 2.5);
  const auto rep = economics::kaldor_hopf_business_cycle::analyze_kaldor_hopf(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& hp = rep.hopf;
  return Json::object({
      {"op", "kaldor-hopf-business-cycle"},
      {"kaldor_hopf_certified", rep.kaldor_hopf_certified},
      {"critical_accelerator_bc", rep.critical_accelerator_bc},
      {"cycle_amplitude", rep.cycle_amplitude},
      {"self_sustaining_cycle", rep.self_sustaining_cycle},
      {"hopf", Json::object({
          {"param_a", hp.param_a},
          {"param_b", hp.param_b},
          {"x_star", hp.x_star},
          {"y_star", hp.y_star},
          {"fixed_point_err", hp.fixed_point_err},
          {"jac_trace", hp.jac_trace},
          {"jac_det", hp.jac_det},
          {"hopf_threshold_bc", hp.hopf_threshold_bc},
          {"eig_real_part", hp.eig_real_part},
          {"hopf_omega0", hp.hopf_omega0},
          {"hopf_period_TH", hp.hopf_period_TH},
          {"limit_cycle_amp_x", hp.limit_cycle_amp_x},
          {"in_limit_cycle_regime", hp.in_limit_cycle_regime},
          {"t_sweep", to_arr(hp.t_sweep)},
          {"x_sweep", to_arr(hp.x_sweep)},
          {"y_sweep", to_arr(hp.y_sweep)},
      })},
  });
}

// ============================================================================
// 155. Kelly-Shannon Value of Side Information (Wave BY)
// ============================================================================
inline Json op_value_of_side_information_kelly(const Json& req) {
  economics::value_of_side_information_kelly::SideInfoValueParams p{};
  p.event_prior_p = detail::num_or(req, "event_prior_p", 0.5);
  p.forecast_error_q = detail::num_or(req, "forecast_error_q", 0.1);
  const auto rep = economics::value_of_side_information_kelly::analyze_side_info_value(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& ks = rep.ks;
  return Json::object({
      {"op", "value-of-side-information-kelly"},
      {"kelly_shannon_certified", rep.kelly_shannon_certified},
      {"growth_rate_gain_bits", rep.growth_rate_gain_bits},
      {"mutual_info_bits", rep.mutual_info_bits},
      {"ten_round_wealth_mult", rep.ten_round_wealth_mult},
      {"ks", Json::object({
          {"prior_p", ks.prior_p},
          {"signal_error_q", ks.signal_error_q},
          {"entropy_X_bits", ks.entropy_X_bits},
          {"entropy_Y_bits", ks.entropy_Y_bits},
          {"cond_entropy_bits", ks.cond_entropy_bits},
          {"mutual_info_bits", ks.mutual_info_bits},
          {"kelly_no_info_bits", ks.kelly_no_info_bits},
          {"kelly_with_info_bits", ks.kelly_with_info_bits},
          {"kelly_growth_gain", ks.kelly_growth_gain},
          {"kelly_mi_err", ks.kelly_mi_err},
          {"doubling_factor_10", ks.doubling_factor_10},
          {"q_sweep", to_arr(ks.q_sweep)},
          {"kelly_gain_sweep", to_arr(ks.kelly_gain_sweep)},
          {"mi_sweep", to_arr(ks.mi_sweep)},
      })},
  });
}

// ============================================================================
// 156. Airport Runway Shapley Cost Sharing (Wave BY)
// ============================================================================
inline Json op_airport_runway_cost_sharing(const Json& req) {
  urban::airport_runway_cost_sharing::RunwaySharingParams p{};
  p.commuter_cost = detail::num_or(req, "commuter_cost", 12.0);
  p.regional_cost = detail::num_or(req, "regional_cost", 24.0);
  p.narrowbody_cost = detail::num_or(req, "narrowbody_cost", 36.0);
  p.widebody_cost = detail::num_or(req, "widebody_cost", 60.0);
  const auto rep = urban::airport_runway_cost_sharing::analyze_runway_sharing(p);
  auto to_arr = [](const std::vector<double>& vec) {
    Json::Array arr;
    for (double x : vec) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_arr4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& gm = rep.game;
  return Json::object({
      {"op", "airport-runway-cost-sharing"},
      {"runway_sharing_certified", rep.runway_sharing_certified},
      {"total_runway_budget", rep.total_runway_budget},
      {"widebody_fair_charge", rep.widebody_fair_charge},
      {"commuter_fair_charge", rep.commuter_fair_charge},
      {"game", Json::object({
          {"req_costs", to_arr4(gm.req_costs)},
          {"shapley_phi", to_arr4(gm.shapley_phi)},
          {"perm_shapley", to_arr4(gm.perm_shapley)},
          {"total_cost_c3", gm.total_cost_c3},
          {"sum_shapley", gm.sum_shapley},
          {"efficiency_err", gm.efficiency_err},
          {"perm_shapley_err", gm.perm_shapley_err},
          {"core_blocking_coalitions", gm.core_blocking_coalitions},
          {"min_core_slack", gm.min_core_slack},
          {"jumbo_share_frac", gm.jumbo_share_frac},
          {"in_core", gm.in_core},
          {"class_axis", to_arr(gm.class_axis)},
          {"req_curve", to_arr(gm.req_curve)},
          {"shapley_curve", to_arr(gm.shapley_curve)},
      })},
  });
}

// ============================================================================
// 157. Menger k-Disjoint Corridor Redundancy (Wave BZ)
// ============================================================================
inline Json op_k_disjoint_corridor_redundancy(const Json& req) {
  urban::CorridorRedundancyInput in{};
  in.trunks = static_cast<int>(std::lround(detail::num_or(req, "trunks", 4.0)));
  in.cross_ties = static_cast<int>(std::lround(detail::num_or(req, "cross_ties", 2.0)));
  in.staggered_faults = static_cast<int>(std::lround(detail::num_or(req, "staggered_faults", 2.0)));
  in.capacity_per_corridor_kph = detail::num_or(req, "capacity_per_corridor_kph", 12.0);
  const auto r = urban::evaluate_corridor_redundancy(in);
  Json::Array fault_axis, no_ties, with_ties;
  for (std::size_t i = 0; i < 4; ++i) {
    fault_axis.emplace_back(static_cast<double>(i));
    no_ties.emplace_back(static_cast<double>(r.degradation_no_ties[i]));
    with_ties.emplace_back(static_cast<double>(r.degradation_with_ties[i]));
  }
  return Json::object({
      {"op", "k-disjoint-corridor-redundancy"},
      {"menger_certified", r.menger_duality_gap == 0 && r.whitney_bound_holds},
      {"menger", Json::object({
          {"trunks", r.trunks},
          {"cross_ties", r.cross_ties},
          {"staggered_faults", r.staggered_faults},
          {"surviving_corridors", r.surviving_corridors},
          {"min_cut_bottleneck", r.min_cut_bottleneck},
          {"menger_duality_gap", r.menger_duality_gap},
          {"baseline_no_tie_corridors", r.baseline_no_tie_corridors},
          {"rerouting_gain_corridors", r.rerouting_gain_corridors},
          {"surviving_throughput_kph", r.surviving_throughput_kph},
          {"baseline_throughput_kph", r.baseline_throughput_kph},
          {"resilience_ratio", r.resilience_ratio},
          {"whitney_bound_holds", r.whitney_bound_holds},
          {"n_minus_1_secure", r.n_minus_1_secure},
          {"n_minus_2_secure", r.n_minus_2_secure},
          {"fault_axis", Json(std::move(fault_axis))},
          {"degradation_no_ties", Json(std::move(no_ties))},
          {"degradation_with_ties", Json(std::move(with_ties))},
      })},
  });
}

// ============================================================================
// 158. Swift-Hohenberg Urban Polycentric Pattern Scale (Wave BZ)
// ============================================================================
inline Json op_urban_polycentric_pattern_scale(const Json& req) {
  urban::PolycentricPatternInput in{};
  in.agglomeration_drive_r = detail::num_or(req, "agglomeration_drive_r", 0.36);
  in.preferred_wavenumber_k0 = detail::num_or(req, "preferred_wavenumber_k0", 1.5);
  in.corridor_length_km = detail::num_or(req, "corridor_length_km", 30.0);
  in.probe_wavenumber_k = detail::num_or(req, "probe_wavenumber_k", 1.6);
  const auto r = urban::evaluate_urban_polycentric_pattern(in);
  auto to_arr9 = [](const std::array<double, 9>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "urban-polycentric-pattern-scale"},
      {"pattern_certified", r.subcenter_spacing_km > 0.0 && r.eckhaus_band_ratio > 0.57},
      {"pattern", Json::object({
          {"subcenter_spacing_km", r.subcenter_spacing_km},
          {"predicted_subcenters", r.predicted_subcenters},
          {"density_contrast_amplitude", r.density_contrast_amplitude},
          {"probe_growth_rate", r.probe_growth_rate},
          {"morphogenetic_energy_drop", r.morphogenetic_energy_drop},
          {"k_neutral_lo", r.k_neutral_lo},
          {"k_neutral_hi", r.k_neutral_hi},
          {"k_eckhaus_lo", r.k_eckhaus_lo},
          {"k_eckhaus_hi", r.k_eckhaus_hi},
          {"eckhaus_band_ratio", r.eckhaus_band_ratio},
          {"is_polycentric", r.is_polycentric},
          {"probe_in_neutral_band", r.probe_in_neutral_band},
          {"probe_eckhaus_stable", r.probe_eckhaus_stable},
          {"k_grid", to_arr9(r.k_grid)},
          {"growth_rate_grid", to_arr9(r.growth_rate_grid)},
      })},
  });
}

// ============================================================================
// 159. Markowitz Efficient Frontier & Two-Fund Separation (Wave CA)
// ============================================================================
inline Json op_markowitz_two_fund_separation(const Json& req) {
  economics::MarkowitzTwoFundInput in{};
  in.mu1 = detail::num_or(req, "mu1", 0.08);
  in.mu2 = detail::num_or(req, "mu2", 0.14);
  in.sigma1 = detail::num_or(req, "sigma1", 0.12);
  in.sigma2 = detail::num_or(req, "sigma2", 0.24);
  in.rho = detail::num_or(req, "rho", 0.20);
  in.risk_free_rate = detail::num_or(req, "risk_free_rate", 0.03);
  in.target_return = detail::num_or(req, "target_return", 0.11);
  const auto r = economics::evaluate_markowitz_two_fund(in);
  auto to_arr9 = [](const std::array<double, 9>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "markowitz-two-fund-separation"},
      {"markowitz_certified", r.hyperbola_residual < 1e-10 && r.kkt_residual < 1e-10 && r.gmv_dominates_assets},
      {"mk", Json::object({
          {"w_gmv_1", r.w_gmv_1},
          {"mu_gmv", r.mu_gmv},
          {"sigma_gmv", r.sigma_gmv},
          {"w_tan_1", r.w_tan_1},
          {"mu_tan", r.mu_tan},
          {"sigma_tan", r.sigma_tan},
          {"max_sharpe_ratio", r.max_sharpe_ratio},
          {"target_w1", r.target_w1},
          {"target_sigma", r.target_sigma},
          {"cml_sigma_at_target", r.cml_sigma_at_target},
          {"cml_risk_reduction", r.cml_risk_reduction},
          {"cml_risky_weight", r.cml_risky_weight},
          {"two_fund_alpha", r.two_fund_alpha},
          {"hyperbola_residual", r.hyperbola_residual},
          {"kkt_residual", r.kkt_residual},
          {"gmv_dominates_assets", r.gmv_dominates_assets},
          {"frontier_sigma", to_arr9(r.frontier_sigma)},
          {"frontier_mu", to_arr9(r.frontier_mu)},
      })},
  });
}

// ============================================================================
// 160. Coase Theorem Bargaining & Property-Rights Wedge (PHASE IV 320!)
// ============================================================================
inline Json op_coase_externality_property_rights(const Json& req) {
  urban::UrbanCoaseInput in{};
  in.benefit_intercept_a = detail::num_or(req, "benefit_intercept_a", 100.0);
  in.benefit_slope_b = detail::num_or(req, "benefit_slope_b", 2.0);
  in.private_cost_c = detail::num_or(req, "private_cost_c", 20.0);
  in.marginal_damage_d = detail::num_or(req, "marginal_damage_d", 30.0);
  in.transaction_cost_kappa = detail::num_or(req, "transaction_cost_kappa", 6.0);
  const auto r = urban::evaluate_urban_coase_property_rights(in);
  auto to_arr9 = [](const std::array<double, 9>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  return Json::object({
      {"op", "coase-externality-property-rights"},
      {"coase_certified", std::abs(r.q_pigouvian_tax - r.q_first_best) < 1e-12 && r.dwl_laissez_faire >= 0.0},
      {"coase", Json::object({
          {"q_laissez_faire", r.q_laissez_faire},
          {"q_first_best", r.q_first_best},
          {"q_pigouvian_tax", r.q_pigouvian_tax},
          {"q_polluter_rights", r.q_polluter_rights},
          {"q_victim_rights", r.q_victim_rights},
          {"invariance_wedge", r.invariance_wedge},
          {"pigouvian_tax_rate", r.pigouvian_tax_rate},
          {"welfare_first_best", r.welfare_first_best},
          {"welfare_polluter_rights", r.welfare_polluter_rights},
          {"welfare_victim_rights", r.welfare_victim_rights},
          {"dwl_laissez_faire", r.dwl_laissez_faire},
          {"dwl_polluter_rights", r.dwl_polluter_rights},
          {"dwl_victim_rights", r.dwl_victim_rights},
          {"nash_transfer_polluter_rights", r.nash_transfer_polluter_rights},
          {"nash_transfer_victim_rights", r.nash_transfer_victim_rights},
          {"coase_invariance_holds", r.coase_invariance_holds},
          {"kappa_grid", to_arr9(r.kappa_grid)},
          {"wedge_grid", to_arr9(r.wedge_grid)},
      })},
  });
}

// ============================================================================
// 161. Feynman-Kac Black-Scholes PDE & Exact Greeks (Wave CB)
// ============================================================================
inline Json op_black_scholes_greeks_pde(const Json& req) {
  economics::black_scholes_greeks_pde::OptionPdeParams p{};
  p.spot_S = detail::num_or(req, "spot_S", 100.0);
  p.strike_K = detail::num_or(req, "strike_K", 100.0);
  p.rate_r = detail::num_or(req, "rate_r", 0.05);
  p.vol_sigma = detail::num_or(req, "vol_sigma", 0.20);
  p.maturity_T = detail::num_or(req, "maturity_T", 1.0);
  const auto rep = economics::black_scholes_greeks_pde::analyze_option_pde(p);
  auto to_arr9 = [](const std::array<double, 9>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& bs = rep.bs;
  return Json::object({
      {"op", "black-scholes-greeks-pde"},
      {"bs_pde_certified", rep.bs_pde_certified},
      {"intrinsic_call", rep.intrinsic_call},
      {"time_value_call", rep.time_value_call},
      {"bs", Json::object({
          {"spot_S", bs.spot_S},
          {"strike_K", bs.strike_K},
          {"rate_r", bs.rate_r},
          {"vol_sigma", bs.vol_sigma},
          {"maturity_T", bs.maturity_T},
          {"d1", bs.d1},
          {"d2", bs.d2},
          {"call_price", bs.call_price},
          {"put_price", bs.put_price},
          {"delta_call", bs.delta_call},
          {"delta_put", bs.delta_put},
          {"gamma", bs.gamma},
          {"vega", bs.vega},
          {"theta_call", bs.theta_call},
          {"rho_call", bs.rho_call},
          {"put_call_parity_err", bs.put_call_parity_err},
          {"pde_residual", bs.pde_residual},
          {"S_sweep", to_arr9(bs.S_sweep)},
          {"call_sweep", to_arr9(bs.call_sweep)},
          {"delta_sweep", to_arr9(bs.delta_sweep)},
      })},
  });
}

// ============================================================================
// 162. Kuramoto Smart-Grid Bimodal Synchronization (Wave CB)
// ============================================================================
inline Json op_smart_grid_kuramoto_sync(const Json& req) {
  urban::smart_grid_kuramoto_sync::SmartGridSyncParams p{};
  p.line_susceptance_K = detail::num_or(req, "line_susceptance_K", 3.0);
  p.power_imbalance_omega = detail::num_or(req, "power_imbalance_omega", 1.0);
  const auto rep = urban::smart_grid_kuramoto_sync::analyze_smart_grid_sync(p);
  auto to_arr9 = [](const std::array<double, 9>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& km = rep.kuramoto;
  return Json::object({
      {"op", "smart-grid-kuramoto-sync"},
      {"grid_sync_certified", rep.grid_sync_certified},
      {"sync_stability_margin", rep.sync_stability_margin},
      {"phase_coherence_pct", rep.phase_coherence_pct},
      {"kuramoto", Json::object({
          {"coupling_K", km.coupling_K},
          {"detuning_omega", km.detuning_omega},
          {"critical_Kc", km.critical_Kc},
          {"locked_phase_lag", km.locked_phase_lag},
          {"order_param_r", km.order_param_r},
          {"stability_eig", km.stability_eig},
          {"rk4_final_r", km.rk4_final_r},
          {"rk4_lock_err", km.rk4_lock_err},
          {"phase_locked", km.phase_locked},
          {"K_sweep", to_arr9(km.K_sweep)},
          {"r_sweep", to_arr9(km.r_sweep)},
          {"lag_sweep", to_arr9(km.lag_sweep)},
      })},
  });
}

// ============================================================================
// 163. Distributional Jensen-Shannon Regime Distance Metric (Wave CC)
// ============================================================================
inline Json op_distributional_js_regime_distance(const Json& req) {
  economics::distributional_js_regime_distance::RegimeDistanceParams p{};
  p.regime_shift_lam = detail::num_or(req, "regime_shift_lam", 0.80);
  const auto rep = economics::distributional_js_regime_distance::analyze_regime_distance(p);
  auto to_arr9 = [](const std::array<double, 9>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& js = rep.js;
  return Json::object({
      {"op", "distributional-js-regime-distance"},
      {"regime_metric_certified", rep.regime_metric_certified},
      {"metric_distance_bits", rep.metric_distance_bits},
      {"tv_divergence", rep.tv_divergence},
      {"js", Json::object({
          {"regime_shift_lam", js.regime_shift_lam},
          {"js_nats", js.js_nats},
          {"js_bits", js.js_bits},
          {"js_distance_nats", js.js_distance_nats},
          {"js_distance_bits", js.js_distance_bits},
          {"tv_distance", js.tv_distance},
          {"pinsker_lower_nats", js.pinsker_lower_nats},
          {"lin_upper_nats", js.lin_upper_nats},
          {"symmetry_err", js.symmetry_err},
          {"entropy_identity_err", js.entropy_identity_err},
          {"triangle_slack", js.triangle_slack},
          {"sandwich_holds", js.sandwich_holds},
          {"lam_sweep", to_arr9(js.lam_sweep)},
          {"djs_sweep", to_arr9(js.djs_sweep)},
          {"tv_sweep", to_arr9(js.tv_sweep)},
      })},
  });
}

// ============================================================================
// 164. Clarke-Groves Pivotal Public Park Mechanism (3,000-THEOREM FINALE!)
// ============================================================================
inline Json op_pivotal_public_park_mechanism(const Json& req) {
  urban::pivotal_public_park_mechanism::PublicParkParams p{};
  p.park_cost_C = detail::num_or(req, "park_cost_C", 100.0);
  p.district0_val = detail::num_or(req, "district0_val", 45.0);
  p.district1_val = detail::num_or(req, "district1_val", 30.0);
  p.district2_val = detail::num_or(req, "district2_val", 20.0);
  p.district3_val = detail::num_or(req, "district3_val", 15.0);
  const auto rep = urban::pivotal_public_park_mechanism::analyze_public_park(p);
  auto to_arr4 = [](const std::array<double, 4>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  auto to_arr9 = [](const std::array<double, 9>& a) {
    Json::Array arr;
    for (double x : a) arr.emplace_back(x);
    return Json(std::move(arr));
  };
  const auto& cl = rep.clarke;
  return Json::object({
      {"op", "pivotal-public-park-mechanism"},
      {"park_mechanism_certified", rep.park_mechanism_certified},
      {"social_surplus", rep.social_surplus},
      {"clarke_tax_burn", rep.clarke_tax_burn},
      {"clarke", Json::object({
          {"project_cost_C", cl.project_cost_C},
          {"cost_share_ci", cl.cost_share_ci},
          {"vals", to_arr4(cl.vals)},
          {"net_vals", to_arr4(cl.net_vals)},
          {"pivot_taxes", to_arr4(cl.pivot_taxes)},
          {"net_utilities", to_arr4(cl.net_utilities)},
          {"total_valuation", cl.total_valuation},
          {"total_net_surplus", cl.total_net_surplus},
          {"total_pivot_revenue", cl.total_pivot_revenue},
          {"pivotal_count", cl.pivotal_count},
          {"max_misreport_gain", cl.max_misreport_gain},
          {"project_built", cl.project_built},
          {"dsic_verified", cl.dsic_verified},
          {"no_deficit_verified", cl.no_deficit_verified},
          {"cost_sweep", to_arr9(cl.cost_sweep)},
          {"surplus_sweep", to_arr9(cl.surplus_sweep)},
          {"tax_sweep", to_arr9(cl.tax_sweep)},
      })},
  });
}

// ============================================================================
// Phase VI Hexa-360° Full-Circle Milestone (Ops 165–180)
// ============================================================================

inline Json op_alluvial_morphodynamic_reentry(const Json& req) {
  urban::alluvial_morphodynamic_reentry::BasinReentryConfig p{};
  p.sediment_retention = detail::num_or(req, "sediment_retention", 0.74);
  p.levee_feedback_kappa = detail::num_or(req, "levee_feedback_kappa", 0.52);
  p.scour_activation = detail::num_or(req, "scour_activation", 1.0);
  p.flood_cycle_energy = detail::num_or(req, "flood_cycle_energy", 3.0);
  p.avulsion_erasure = detail::num_or(req, "avulsion_erasure", 5.0);
  p.annual_silt_info = detail::num_or(req, "annual_silt_info", 1.0);
  p.initial_channel_order = detail::num_or(req, "initial_channel_order", 1.0);
  p.flood_cycles = static_cast<std::size_t>(std::max(1.0, detail::num_or(req, "flood_cycles", 12.0)));
  const auto rep = urban::alluvial_morphodynamic_reentry::evaluate(p);
  const auto& c = rep.core;
  Json::Array e_xs, g_ys, h_ys, a_ys, cyc_xs, cyc_h, cyc_a;
  for (const auto& pt : c.energy_sweep) {
    e_xs.emplace_back(pt.e_cyc);
    g_ys.emplace_back(pt.goldilocks_factor);
    h_ys.emplace_back(pt.helix_complexity);
    a_ys.emplace_back(pt.archive_complexity);
  }
  for (std::size_t k = 0; k < c.cycle_helix.size(); ++k) {
    cyc_xs.emplace_back(static_cast<double>(k));
    cyc_h.emplace_back(c.cycle_helix[k]);
    cyc_a.emplace_back(c.cycle_archive[k]);
  }
  return Json::object({
      {"op", "alluvial-morphodynamic-reentry"},
      {"structural_persistence_gain", rep.structural_persistence_gain},
      {"optimal_flood_energy", rep.optimal_flood_energy},
      {"flood_cycle_energy", p.flood_cycle_energy},
      {"in_goldilocks_band", c.in_goldilocks_band},
      {"anti_arrest_active", c.anti_arrest_active},
      {"remelt_erased", c.remelt_erased},
      {"goldilocks_factor", c.goldilocks_factor},
      {"effective_coupling_g", c.effective_coupling_g},
      {"growth_factor_lambda", c.growth_factor_lambda},
      {"anti_arrest_margin", c.anti_arrest_margin},
      {"passive_archive_ceiling", c.passive_archive_ceiling},
      {"passive_archive_cn", c.passive_archive_cn},
      {"helix_complexity_cn", c.helix_complexity_cn},
      {"remelt_complexity_cn", c.remelt_complexity_cn},
      {"expansion_ratio", c.expansion_ratio},
      {"e_sweep", Json(std::move(e_xs))},
      {"goldilocks_sweep", Json(std::move(g_ys))},
      {"helix_sweep", Json(std::move(h_ys))},
      {"archive_sweep", Json(std::move(a_ys))},
      {"cycle_xs", Json(std::move(cyc_xs))},
      {"cycle_helix", Json(std::move(cyc_h))},
      {"cycle_archive", Json(std::move(cyc_a))},
  });
}

inline Json op_cyclic_landscape_holonomy(const Json& req) {
  urban::cyclic_landscape_holonomy::SeasonalHolonomyConfig p{};
  p.thermal_forcing_amp = detail::num_or(req, "thermal_forcing_amp", 1.25);
  p.moisture_forcing_amp = detail::num_or(req, "moisture_forcing_amp", 0.95);
  p.monsoon_phase_lag_rad = detail::num_or(req, "monsoon_phase_lag_rad", 0.30);
  p.soil_curvature_omega = detail::num_or(req, "soil_curvature_omega", 0.20);
  p.geomorphic_backreaction = detail::num_or(req, "geomorphic_backreaction", 0.10);
  p.wet_season_op = detail::num_or(req, "wet_season_op", 0.70);
  p.freeze_season_op = detail::num_or(req, "freeze_season_op", 0.85);
  p.years = static_cast<std::size_t>(std::max(1.0, detail::num_or(req, "years", 10.0)));
  const auto rep = urban::cyclic_landscape_holonomy::evaluate(p);
  const auto& c = rep.core;
  Json::Array cyc_xs, lin_ys, back_ys, d_xs, area_ys, ph_ys;
  for (std::size_t k = 0; k < c.cycle_psi_linear.size(); ++k) {
    cyc_xs.emplace_back(static_cast<double>(k));
    lin_ys.emplace_back(c.cycle_psi_linear[k]);
    back_ys.emplace_back(c.cycle_psi_backreacted[k]);
  }
  for (const auto& pt : c.delta_sweep) {
    d_xs.emplace_back(pt.delta_rad);
    area_ys.emplace_back(pt.loop_area);
    ph_ys.emplace_back(pt.single_cycle_phase);
  }
  return Json::object({
      {"op", "cyclic-landscape-holonomy"},
      {"monsoon_phase_lag_rad", p.monsoon_phase_lag_rad},
      {"net_chiral_ratchet_drift", rep.net_chiral_ratchet_drift},
      {"hysteresis_commutator", rep.hysteresis_commutator},
      {"enclosed_area", c.enclosed_area},
      {"chiral_reversed_area", c.chiral_reversed_area},
      {"single_cycle_phase", c.single_cycle_phase},
      {"linear_accumulated_phase", c.linear_accumulated_phase},
      {"backreacted_psi_n", c.backreacted_psi_n},
      {"backreaction_amplification", c.backreaction_amplification},
      {"commutator_frobenius_norm", c.commutator_frobenius_norm},
      {"scallop_trapped", c.scallop_trapped},
      {"cycle_xs", Json(std::move(cyc_xs))},
      {"cycle_psi_linear", Json(std::move(lin_ys))},
      {"cycle_psi_backreacted", Json(std::move(back_ys))},
      {"delta_xs", Json(std::move(d_xs))},
      {"area_sweep", Json(std::move(area_ys))},
      {"phase_sweep", Json(std::move(ph_ys))},
  });
}

inline Json op_landscape_pareto_frontier(const Json& req) {
  urban::landscape_pareto_frontier::LandscapePosetConfig p{};
  p.bio_amplification = detail::num_or(req, "bio_amplification", 1.0);
  p.tectonic_timescale = detail::num_or(req, "tectonic_timescale", 1.0);
  p.dormancy_lift = detail::num_or(req, "dormancy_lift", 0.45);
  p.weight_retention = detail::num_or(req, "weight_retention", 0.25);
  p.weight_reentry = detail::num_or(req, "weight_reentry", 0.25);
  p.weight_horizon = detail::num_or(req, "weight_horizon", 0.25);
  p.weight_antiarrest = detail::num_or(req, "weight_antiarrest", 0.25);
  const auto rep = urban::landscape_pareto_frontier::evaluate(p);
  const auto& po = rep.poset;
  Json::Array is_f, out_deg, in_deg, sc_arr;
  for (std::size_t i = 0; i < po.item_count; ++i) {
    is_f.emplace_back(static_cast<double>(po.is_frontier[i]));
    out_deg.emplace_back(static_cast<double>(po.dominance_out_degree[i]));
    in_deg.emplace_back(static_cast<double>(po.dominance_in_degree[i]));
    sc_arr.emplace_back(po.linear_scalar_scores[i]);
  }
  return Json::object({
      {"op", "landscape-pareto-frontier"},
      {"item_count", static_cast<int>(po.item_count)},
      {"frontier_count", static_cast<int>(po.frontier_count)},
      {"dominated_count", static_cast<int>(po.dominated_count)},
      {"strict_dominance_edges", static_cast<int>(po.strict_dominance_edges)},
      {"hasse_cover_edges", static_cast<int>(po.hasse_cover_edges)},
      {"incomparable_pairs", static_cast<int>(po.incomparable_pairs)},
      {"frontier_internal_edges", static_cast<int>(po.frontier_internal_edges)},
      {"mean_frontier_norm", po.mean_frontier_norm},
      {"scalar_winner_index", static_cast<int>(rep.scalar_winner_index)},
      {"scalar_winner_score", rep.scalar_winner_score},
      {"pareto_missed_by_scalar", static_cast<int>(rep.pareto_missed_by_scalar)},
      {"is_frontier", Json(std::move(is_f))},
      {"dominance_out_degree", Json(std::move(out_deg))},
      {"dominance_in_degree", Json(std::move(in_deg))},
      {"linear_scalar_scores", Json(std::move(sc_arr))},
  });
}

inline Json op_abiotic_escape_counterflow(const Json& req) {
  economics::abiotic_escape_counterflow::SupplyCounterflowConfig p{};
  p.macro_energy_throughput = detail::num_or(req, "macro_energy_throughput", 120.0);
  p.tier_dissipation_alpha = detail::num_or(req, "tier_dissipation_alpha", 0.20);
  p.supply_tiers = static_cast<std::size_t>(std::max(2.0, detail::num_or(req, "supply_tiers", 6.0)));
  p.thermal_noise_scale = detail::num_or(req, "thermal_noise_scale", 1.0);
  p.protocol_info_bits = detail::num_or(req, "protocol_info_bits", 5.0);
  p.steering_efficiency = detail::num_or(req, "steering_efficiency", 0.30);
  const auto rep = economics::abiotic_escape_counterflow::evaluate(p);
  const auto& c = rep.core;
  Json::Array tier_xs, ener_ys, lev_ys;
  for (std::size_t k = 0; k < c.topdown_energy_cascade.size(); ++k) {
    tier_xs.emplace_back(static_cast<double>(k));
    ener_ys.emplace_back(c.topdown_energy_cascade[k]);
    lev_ys.emplace_back(c.bottomup_leverage_profile[k]);
  }
  return Json::object({
      {"op", "abiotic-escape-counterflow"},
      {"thermodynamic_control_roi", rep.thermodynamic_control_roi},
      {"landauer_cost", c.landauer_cost},
      {"total_dissipated_energy", c.total_dissipated_energy},
      {"residual_micro_energy", c.residual_micro_energy},
      {"sagawa_ueda_work_bound", c.sagawa_ueda_work_bound},
      {"generalized_entropy_prod", c.generalized_entropy_prod},
      {"steered_macro_flux", c.steered_macro_flux},
      {"causal_leverage_lambda", c.causal_leverage_lambda},
      {"second_law_satisfied", c.second_law_satisfied},
      {"counterflow_amplified", c.counterflow_amplified},
      {"tier_xs", Json(std::move(tier_xs))},
      {"topdown_energy_cascade", Json(std::move(ener_ys))},
      {"bottomup_leverage_profile", Json(std::move(lev_ys))},
  });
}

inline Json op_sheaf_nash_obstruction(const Json& req) {
  economics::sheaf_nash_obstruction::CyclicMarketSheafConfig p{};
  p.link_01 = detail::num_or(req, "link_01", 1.0);
  p.link_12 = detail::num_or(req, "link_12", 1.0);
  p.link_20 = detail::num_or(req, "link_20", -1.0);
  p.stake_01 = detail::num_or(req, "stake_01", 1.2);
  p.stake_12 = detail::num_or(req, "stake_12", 1.0);
  p.stake_20 = detail::num_or(req, "stake_20", 1.5);
  const auto rep = economics::sheaf_nash_obstruction::evaluate(p);
  const auto& s = rep.sheaf;
  Json::Array mu_xs, det_ys, lmin_ys, ev_arr;
  for (const auto& pt : s.holonomy_sweep) {
    mu_xs.emplace_back(pt.holonomy_mu);
    det_ys.emplace_back(pt.det_laplacian);
    lmin_ys.emplace_back(pt.lambda_min);
  }
  for (double e : s.eigenvalues) ev_arr.emplace_back(e);
  return Json::object({
      {"op", "sheaf-nash-obstruction"},
      {"irreducible_frustration_energy", rep.irreducible_frustration_energy},
      {"pure_nash_section_exists", rep.pure_nash_section_exists},
      {"holonomy_mu", s.holonomy_mu},
      {"det_laplacian", s.det_laplacian},
      {"exact_det_formula", s.exact_det_formula},
      {"trace_laplacian", s.trace_laplacian},
      {"lambda_min", s.lambda_min},
      {"lambda_mid", s.lambda_mid},
      {"lambda_max", s.lambda_max},
      {"h0_dim", s.h0_dim},
      {"h1_obstruction", s.h1_obstruction},
      {"eigenvalues", Json(std::move(ev_arr))},
      {"mu_sweep", Json(std::move(mu_xs))},
      {"det_sweep", Json(std::move(det_ys))},
      {"lmin_sweep", Json(std::move(lmin_ys))},
  });
}

inline Json op_hedonic_labor_housing_ot(const Json& req) {
  economics::hedonic_labor_housing_ot::HedonicMarketConfig p{};
  p.skill_low = detail::num_or(req, "skill_low", 1.0);
  p.skill_mid = detail::num_or(req, "skill_mid", 2.0);
  p.skill_high = detail::num_or(req, "skill_high", 3.5);
  p.amenity_low = detail::num_or(req, "amenity_low", 1.0);
  p.amenity_mid = detail::num_or(req, "amenity_mid", 2.2);
  p.amenity_high = detail::num_or(req, "amenity_high", 4.0);
  p.complementarity_gamma = detail::num_or(req, "complementarity_gamma", 1.5);
  const auto rep = economics::hedonic_labor_housing_ot::evaluate(p);
  const auto& o = rep.ot;
  Json::Array u_arr, v_arr, perm_arr;
  for (double x : o.dual_u) u_arr.emplace_back(x);
  for (double x : o.dual_v) v_arr.emplace_back(x);
  for (double x : o.permutation_surpluses) perm_arr.emplace_back(x);
  return Json::object({
      {"op", "hedonic-labor-housing-ot"},
      {"sorting_efficiency_gain", rep.sorting_efficiency_gain},
      {"pam_surplus", o.pam_surplus},
      {"nam_surplus", o.nam_surplus},
      {"random_surplus", o.random_surplus},
      {"optimal_surplus", o.optimal_surplus},
      {"exact_becker_spread", o.exact_becker_spread},
      {"dual_surplus", o.dual_surplus},
      {"duality_gap", o.duality_gap},
      {"wage_spread_u3_u1", o.wage_spread_u3_u1},
      {"dual_u", Json(std::move(u_arr))},
      {"dual_v", Json(std::move(v_arr))},
      {"permutation_surpluses", Json(std::move(perm_arr))},
  });
}

inline Json op_finite_time_policy_jump_ot(const Json& req) {
  economics::finite_time_policy_jump_ot::PolicyTransitionConfig p{};
  p.adjustment_stiffness = detail::num_or(req, "adjustment_stiffness", 2.0);
  p.market_friction = detail::num_or(req, "market_friction", 1.5);
  p.policy_shift = detail::num_or(req, "policy_shift", 3.0);
  p.transition_horizon = detail::num_or(req, "transition_horizon", 2.0);
  const auto rep = economics::finite_time_policy_jump_ot::evaluate(p);
  const auto& o = rep.ot;
  Json::Array t_xs, wopt_ys, wlin_ys, wq_ys;
  for (const auto& pt : o.tau_sweep) {
    t_xs.emplace_back(pt.tau);
    wopt_ys.emplace_back(pt.w_opt);
    wlin_ys.emplace_back(pt.w_linear);
    wq_ys.emplace_back(pt.w_quench);
  }
  return Json::object({
      {"op", "finite-time-policy-jump-ot"},
      {"initial_shock_fraction", rep.initial_shock_fraction},
      {"transition_cost_reduction_pct", rep.transition_cost_reduction_pct},
      {"relaxation_rate", o.relaxation_rate},
      {"dimensionless_tau", o.dimensionless_tau},
      {"endpoint_jump", o.endpoint_jump},
      {"w_opt", o.w_opt},
      {"w_linear", o.w_linear},
      {"w_quench", o.w_quench},
      {"w_asymptotic_bb", o.w_asymptotic_bb},
      {"savings_vs_linear", o.savings_vs_linear},
      {"tau_sweep", Json(std::move(t_xs))},
      {"w_opt_sweep", Json(std::move(wopt_ys))},
      {"w_linear_sweep", Json(std::move(wlin_ys))},
      {"w_quench_sweep", Json(std::move(wq_ys))},
  });
}

inline Json op_street_branching_fusion_opt(const Json& req) {
  urban::street_branching_fusion_opt::StreetMorphoConfig p{};
  p.district_spokes = static_cast<std::size_t>(std::max(4.0, detail::num_or(req, "district_spokes", 12.0)));
  p.district_radius_km = detail::num_or(req, "district_radius_km", 5.0);
  p.ring_fusion_ratio = detail::num_or(req, "ring_fusion_ratio", 0.5);
  p.construction_cost_weight = detail::num_or(req, "construction_cost_weight", 0.45);
  p.loop_resilience_value = detail::num_or(req, "loop_resilience_value", 0.22);
  const auto rep = urban::street_branching_fusion_opt::evaluate(p);
  const auto& m = rep.morpho;
  Json::Array phi_xs, wire_ys, path_ys, cost_ys;
  for (const auto& pt : m.phi_sweep) {
    phi_xs.emplace_back(pt.phi);
    wire_ys.emplace_back(pt.norm_wiring);
    path_ys.emplace_back(pt.norm_path);
    cost_ys.emplace_back(pt.composite_cost);
  }
  return Json::object({
      {"op", "street-branching-fusion-opt"},
      {"ring_fusion_ratio", p.ring_fusion_ratio},
      {"detour_savings_pct", rep.detour_savings_pct},
      {"chord_length", m.chord_length},
      {"tree_wiring_length", m.tree_wiring_length},
      {"fused_wiring_length", m.fused_wiring_length},
      {"tree_mean_distance", m.tree_mean_distance},
      {"wheel_mean_distance", m.wheel_mean_distance},
      {"effective_mean_distance", m.effective_mean_distance},
      {"norm_wiring_cost", m.norm_wiring_cost},
      {"norm_transport_cost", m.norm_transport_cost},
      {"fault_resilience", m.fault_resilience},
      {"betti_1_loops", m.betti_1_loops},
      {"composite_cost", m.composite_cost},
      {"optimal_phi", m.optimal_phi},
      {"phi_sweep", Json(std::move(phi_xs))},
      {"wire_sweep", Json(std::move(wire_ys))},
      {"path_sweep", Json(std::move(path_ys))},
      {"cost_sweep", Json(std::move(cost_ys))},
  });
}

inline Json op_turing_urban_zoning_spots(const Json& req) {
  urban::turing_urban_zoning_spots::ZoningTuringConfig p{};
  p.agglomeration_a = detail::num_or(req, "agglomeration_a", 1.0);
  p.rent_crowding_b = detail::num_or(req, "rent_crowding_b", -2.0);
  p.demand_pressure_c = detail::num_or(req, "demand_pressure_c", 1.5);
  p.rent_decay_d = detail::num_or(req, "rent_decay_d", -2.2);
  p.firm_mobility_du = detail::num_or(req, "firm_mobility_du", 1.0);
  p.rent_spillover_dv = detail::num_or(req, "rent_spillover_dv", 12.0);
  const auto rep = urban::turing_urban_zoning_spots::evaluate(p);
  const auto& c = rep.core;
  Json::Array k_xs, det_ys, re_ys;
  for (const auto& pt : c.dispersion_curve) {
    k_xs.emplace_back(pt.k);
    det_ys.emplace_back(pt.det_jk);
    re_ys.emplace_back(pt.max_growth_re);
  }
  return Json::object({
      {"op", "turing-urban-zoning-spots"},
      {"district_spacing_km", rep.district_spacing_km},
      {"instability_margin", rep.instability_margin},
      {"trace_j", c.trace_j},
      {"det_j", c.det_j},
      {"homogeneous_stable", c.homogeneous_stable},
      {"diffusivity_ratio", c.diffusivity_ratio},
      {"critical_ratio_dc", c.critical_ratio_dc},
      {"turing_unstable", c.turing_unstable},
      {"critical_k2", c.critical_k2},
      {"critical_k", c.critical_k},
      {"critical_wavelength", c.critical_wavelength},
      {"min_det_jk", c.min_det_jk},
      {"max_growth_rate", c.max_growth_rate},
      {"k_sweep", Json(std::move(k_xs))},
      {"det_jk_sweep", Json(std::move(det_ys))},
      {"growth_re_sweep", Json(std::move(re_ys))},
  });
}

inline Json op_evolutionary_ess_market_shares(const Json& req) {
  economics::evolutionary_ess_market_shares::MarketESSConfig p{};
  p.monopoly_prize_v = detail::num_or(req, "monopoly_prize_v", 4.0);
  p.price_war_cost_c = detail::num_or(req, "price_war_cost_c", 10.0);
  p.initial_aggressive_share = detail::num_or(req, "initial_aggressive_share", 0.15);
  p.time_horizon = detail::num_or(req, "time_horizon", 6.0);
  const auto rep = economics::evolutionary_ess_market_shares::evaluate(p);
  const auto& c = rep.core;
  Json::Array t_xs, p_ys, kl_ys;
  for (const auto& pt : c.trajectory) {
    t_xs.emplace_back(pt.t);
    p_ys.emplace_back(pt.p_hawk);
    kl_ys.emplace_back(pt.kl_lyapunov);
  }
  return Json::object({
      {"op", "evolutionary-ess-market-shares"},
      {"convergence_gap", rep.convergence_gap},
      {"ess_hawk_share", c.ess_hawk_share},
      {"ess_mean_payoff", c.ess_mean_payoff},
      {"initial_kl", c.initial_kl},
      {"final_kl", c.final_kl},
      {"final_hawk_share", c.final_hawk_share},
      {"exact_dkl_dt_0", c.exact_dkl_dt_0},
      {"rps_conserved_volume", c.rps_conserved_volume},
      {"interior_ess", c.interior_ess},
      {"t_sweep", Json(std::move(t_xs))},
      {"hawk_sweep", Json(std::move(p_ys))},
      {"kl_sweep", Json(std::move(kl_ys))},
  });
}

inline Json op_f_divergence_ambiguity_pricing(const Json& req) {
  economics::f_divergence_ambiguity_pricing::AmbiguityPricingConfig p{};
  p.stress_shift = detail::num_or(req, "stress_shift", 0.20);
  p.risk_aversion_theta = detail::num_or(req, "risk_aversion_theta", 2.0);
  p.crash_loss = detail::num_or(req, "crash_loss", 10.0);
  const auto rep = economics::f_divergence_ambiguity_pricing::evaluate(p);
  const auto& d = rep.div;
  Json::Array a_xs, tv_ys, h2_ys, kl_ys, c2_ys;
  for (const auto& pt : d.mixture_sweep) {
    a_xs.emplace_back(pt.alpha);
    tv_ys.emplace_back(pt.tv);
    h2_ys.emplace_back(pt.hellinger_sq);
    kl_ys.emplace_back(pt.kl);
    c2_ys.emplace_back(pt.chi2);
  }
  return Json::object({
      {"op", "f-divergence-ambiguity-pricing"},
      {"robust_kl_penalty", rep.robust_kl_penalty},
      {"robust_chi2_penalty", rep.robust_chi2_penalty},
      {"tv", d.tv},
      {"hellinger_sq", d.hellinger_sq},
      {"kl_primal", d.kl_primal},
      {"kl_variational_dual", d.kl_variational_dual},
      {"chi2_primal", d.chi2_primal},
      {"chi2_variational_dual", d.chi2_variational_dual},
      {"pinsker_lower", d.pinsker_lower},
      {"log_chi2_upper", d.log_chi2_upper},
      {"lecam_upper_tv", d.lecam_upper_tv},
      {"max_duality_gap", d.max_duality_gap},
      {"all_inequalities_hold", d.all_inequalities_hold},
      {"alpha_sweep", Json(std::move(a_xs))},
      {"tv_sweep", Json(std::move(tv_ys))},
      {"h2_sweep", Json(std::move(h2_ys))},
      {"kl_sweep", Json(std::move(kl_ys))},
      {"chi2_sweep", Json(std::move(c2_ys))},
  });
}

inline Json op_krugman_new_econ_geography(const Json& req) {
  urban::krugman_new_econ_geography::CorePeripheryCityConfig p{};
  p.variety_elasticity_sigma = detail::num_or(req, "variety_elasticity_sigma", 5.0);
  p.urban_mfg_share_mu = detail::num_or(req, "urban_mfg_share_mu", 0.40);
  p.trade_freeness_phi = detail::num_or(req, "trade_freeness_phi", 0.65);
  const auto rep = urban::krugman_new_econ_geography::evaluate(p);
  const auto& c = rep.cp;
  Json::Array phi_xs, rw_ys, sl_ys;
  for (const auto& pt : c.tomahawk_sweep) {
    phi_xs.emplace_back(pt.phi);
    rw_ys.emplace_back(pt.real_wage_ratio_at_core);
    sl_ys.emplace_back(pt.sym_slope_dlogw);
  }
  return Json::object({
      {"op", "krugman-new-econ-geography"},
      {"trade_freeness_phi", p.trade_freeness_phi},
      {"regime_code", rep.regime_code},
      {"no_black_hole_holds", c.no_black_hole_holds},
      {"break_point_phi_b", c.break_point_phi_b},
      {"sustain_point_phi_s", c.sustain_point_phi_s},
      {"hysteresis_width", c.hysteresis_width},
      {"real_wage_ratio_at_core", c.real_wage_ratio_at_core},
      {"sym_stability_slope", c.sym_stability_slope},
      {"core_sustainable", c.core_sustainable},
      {"dispersion_stable", c.dispersion_stable},
      {"in_tomahawk_hysteresis", c.in_tomahawk_hysteresis},
      {"implied_iceberg_tau", c.implied_iceberg_tau},
      {"phi_sweep", Json(std::move(phi_xs))},
      {"core_wage_sweep", Json(std::move(rw_ys))},
      {"sym_slope_sweep", Json(std::move(sl_ys))},
  });
}

inline Json op_heat_kernel_district_signature(const Json& req) {
  urban::heat_kernel_district_signature::DistrictHKSConfig p{};
  p.stations_n = static_cast<std::size_t>(std::max(4.0, detail::num_or(req, "stations_n", 12.0)));
  p.diffusion_scale_t = detail::num_or(req, "diffusion_scale_t", 0.45);
  const auto rep = urban::heat_kernel_district_signature::evaluate(p);
  const auto& h = rep.hks;
  Json::Array t_xs, hub_ys, leaf_ys, cyc_ys;
  for (const auto& pt : h.time_sweep) {
    t_xs.emplace_back(pt.t);
    hub_ys.emplace_back(pt.hks_hub);
    leaf_ys.emplace_back(pt.hks_leaf);
    cyc_ys.emplace_back(pt.hks_cycle);
  }
  return Json::object({
      {"op", "heat-kernel-district-signature"},
      {"diffusion_scale_t", p.diffusion_scale_t},
      {"hub_centrality_contrast", rep.hub_centrality_contrast},
      {"hks_star_hub", h.hks_star_hub},
      {"hks_star_leaf", h.hks_star_leaf},
      {"hks_cycle_node", h.hks_cycle_node},
      {"star_heat_trace", h.star_heat_trace},
      {"cycle_heat_trace", h.cycle_heat_trace},
      {"trace_identity_error", h.trace_identity_error},
      {"diffusion_dist_sq_hub_leaf", h.diffusion_dist_sq_hub_leaf},
      {"hub_diffusion_advantage", h.hub_diffusion_advantage},
      {"t_sweep", Json(std::move(t_xs))},
      {"hub_sweep", Json(std::move(hub_ys))},
      {"leaf_sweep", Json(std::move(leaf_ys))},
      {"cycle_sweep", Json(std::move(cyc_ys))},
  });
}

inline Json op_tullock_rent_seeking_dissipation(const Json& req) {
  economics::tullock_rent_seeking_dissipation::LobbyingContestConfig p{};
  p.lobby_firms = static_cast<std::size_t>(std::max(2.0, detail::num_or(req, "lobby_firms", 5.0)));
  p.license_rent = detail::num_or(req, "license_rent", 100.0);
  p.lobbying_sensitivity_r = detail::num_or(req, "lobbying_sensitivity_r", 1.0);
  p.incumbent_val = detail::num_or(req, "incumbent_val", 140.0);
  p.entrant_val = detail::num_or(req, "entrant_val", 70.0);
  const auto rep = economics::tullock_rent_seeking_dissipation::evaluate(p);
  const auto& c = rep.contest;
  Json::Array r_xs, dr_ys, sp_ys;
  for (const auto& pt : c.r_sweep) {
    r_xs.emplace_back(pt.r);
    dr_ys.emplace_back(pt.dissipation_ratio);
    sp_ys.emplace_back(pt.net_player_surplus);
  }
  return Json::object({
      {"op", "tullock-rent-seeking-dissipation"},
      {"social_waste_pct", rep.social_waste_pct},
      {"r_max_pure_nash", c.r_max_pure_nash},
      {"effective_r", c.effective_r},
      {"individual_effort", c.individual_effort},
      {"total_dissipation", c.total_dissipation},
      {"dissipation_ratio", c.dissipation_ratio},
      {"per_player_surplus", c.per_player_surplus},
      {"total_net_surplus", c.total_net_surplus},
      {"asym_x1", c.asym_x1},
      {"asym_x2", c.asym_x2},
      {"asym_p1", c.asym_p1},
      {"asym_total_dissipation", c.asym_total_dissipation},
      {"r_sweep", Json(std::move(r_xs))},
      {"dissipation_sweep", Json(std::move(dr_ys))},
      {"surplus_sweep", Json(std::move(sp_ys))},
  });
}

inline Json op_james_stein_portfolio_shrinkage(const Json& req) {
  economics::james_stein_portfolio_shrinkage::PortfolioShrinkageConfig p{};
  p.num_assets_p = static_cast<std::size_t>(std::max(3.0, detail::num_or(req, "num_assets_p", 10.0)));
  p.estimation_sigma = detail::num_or(req, "estimation_sigma", 1.0);
  p.true_alpha_norm = detail::num_or(req, "true_alpha_norm", 2.0);
  p.sample_alpha_norm = detail::num_or(req, "sample_alpha_norm", 3.5);
  const auto rep = economics::james_stein_portfolio_shrinkage::evaluate(p);
  const auto& s = rep.stein;
  Json::Array tn_xs, mle_ys, js_ys;
  for (const auto& pt : s.risk_curve) {
    tn_xs.emplace_back(pt.theta_norm);
    mle_ys.emplace_back(pt.risk_mle);
    js_ys.emplace_back(pt.risk_js);
  }
  return Json::object({
      {"op", "james-stein-portfolio-shrinkage"},
      {"true_alpha_norm", p.true_alpha_norm},
      {"mse_reduction_pct", rep.mse_reduction_pct},
      {"risk_mle", s.risk_mle},
      {"risk_js_exact", s.risk_js_exact},
      {"risk_js_at_zero", s.risk_js_at_zero},
      {"risk_saving", s.risk_saving},
      {"shrinkage_factor", s.shrinkage_factor},
      {"positive_part_factor", s.positive_part_factor},
      {"sure_estimate", s.sure_estimate},
      {"strictly_dominates_mle", s.strictly_dominates_mle},
      {"theta_sweep", Json(std::move(tn_xs))},
      {"risk_mle_sweep", Json(std::move(mle_ys))},
      {"risk_js_sweep", Json(std::move(js_ys))},
  });
}

inline Json op_civic_jury_aggregation_bounds(const Json& req) {
  urban::civic_jury_aggregation_bounds::CivicJuryConfig p{};
  p.assembly_half_m = static_cast<std::size_t>(std::max(1.0, detail::num_or(req, "assembly_half_m", 6.0)));
  p.citizen_signal_p = detail::num_or(req, "citizen_signal_p", 0.62);
  p.media_correlation_rho = detail::num_or(req, "media_correlation_rho", 0.18);
  const auto rep = urban::civic_jury_aggregation_bounds::evaluate(p);
  const auto& j = rep.jury;
  Json::Array n_xs, ind_ys, cor_ys;
  for (const auto& pt : j.jury_curve) {
    n_xs.emplace_back(static_cast<double>(pt.n_voters));
    ind_ys.emplace_back(pt.indep_accuracy);
    cor_ys.emplace_back(pt.corr_accuracy);
  }
  return Json::object({
      {"op", "civic-jury-aggregation-bounds"},
      {"correlation_accuracy_loss", rep.correlation_accuracy_loss},
      {"jury_size_n", static_cast<int>(j.jury_size_n)},
      {"indep_majority_accuracy", j.indep_majority_accuracy},
      {"complement_accuracy", j.complement_accuracy},
      {"next_step_increment", j.next_step_increment},
      {"exact_increment_formula", j.exact_increment_formula},
      {"correlated_accuracy", j.correlated_accuracy},
      {"correlation_ceiling", j.correlation_ceiling},
      {"wisdom_of_crowds_active", j.wisdom_of_crowds_active},
      {"n_sweep", Json(std::move(n_xs))},
      {"indep_sweep", Json(std::move(ind_ys))},
      {"corr_sweep", Json(std::move(cor_ys))},
  });
}

// ============================================================================
// Phase VII Pentacontad 3,500-Theorem Milestone (Ops 181–188)
// ============================================================================

inline Json op_landscape_similitude_wall(const Json& req) {
  urban::landscape_similitude_wall::FlumeSimilitudeConfig p{};
  p.basin_scale_ratio = detail::num_or(req, "basin_scale_ratio", 0.01);
  p.centrifuge_g_ratio = detail::num_or(req, "centrifuge_g_ratio", 1.0);
  p.fluid_viscosity_ratio = detail::num_or(req, "fluid_viscosity_ratio", 1.0);
  p.river_froude = detail::num_or(req, "river_froude", 0.65);
  p.river_reynolds = detail::num_or(req, "river_reynolds", 1.0e5);
  const auto rep = urban::landscape_similitude_wall::evaluate(p);
  const auto& s = rep.sim;
  Json::Array lx, vel, rr, cg;
  for (const auto& pt : s.scale_sweep) {
    lx.emplace_back(std::log10(pt.lambda_l));
    vel.emplace_back(pt.froude_vel_ratio);
    rr.emplace_back(std::log10(std::max(1e-12, pt.reynolds_mismatch)));
    cg.emplace_back(std::log10(std::max(1.0, pt.required_centrifuge_g)));
  }
  return Json::object({
      {"op", "landscape-similitude-wall"},
      {"log10_scale", std::log10(std::max(1e-4, p.basin_scale_ratio))},
      {"log10_reynolds_loss", rep.log10_reynolds_loss},
      {"froude_velocity_scale", s.froude_velocity_scale},
      {"froude_time_scale", s.froude_time_scale},
      {"lab_reynolds_under_froude", s.lab_reynolds_under_froude},
      {"reynolds_compression_ratio", s.reynolds_compression_ratio},
      {"exact_similitude_gravity", s.exact_similitude_gravity},
      {"exact_similitude_viscosity", s.exact_similitude_viscosity},
      {"pi_group_count", s.pi_group_count},
      {"hits_1g_compression_wall", s.hits_1g_compression_wall},
      {"log_l_sweep", Json(std::move(lx))},
      {"vel_sweep", Json(std::move(vel))},
      {"log_re_sweep", Json(std::move(rr))},
      {"log_g_sweep", Json(std::move(cg))},
  });
}

inline Json op_expander_transit_mixing(const Json& req) {
  urban::expander_transit_mixing::TransitExpanderConfig p{};
  p.hub_degree_d = static_cast<std::size_t>(std::max(3.0, detail::num_or(req, "hub_degree_d", 6.0)));
  p.second_eig_lam = detail::num_or(req, "second_eig_lam", 4.2);
  p.stations_n = static_cast<std::size_t>(std::max(16.0, detail::num_or(req, "stations_n", 1000.0)));
  p.origin_share = detail::num_or(req, "origin_share", 0.25);
  p.dest_share = detail::num_or(req, "dest_share", 0.25);
  const auto rep = urban::expander_transit_mixing::evaluate(p);
  const auto& e = rep.exp;
  Json::Array lr, tm, dc;
  for (const auto& pt : e.spectral_sweep) {
    lr.emplace_back(pt.lam_ratio);
    tm.emplace_back(pt.mixing_steps);
    dc.emplace_back(pt.edge_discrepancy);
  }
  return Json::object({
      {"op", "expander-transit-mixing"},
      {"lam_ratio_active", p.second_eig_lam / static_cast<double>(p.hub_degree_d)},
      {"ramanujan_margin", rep.ramanujan_margin},
      {"alon_boppana_ramanujan", e.alon_boppana_ramanujan},
      {"is_ramanujan", e.is_ramanujan},
      {"spectral_gap_norm", e.spectral_gap_norm},
      {"cheeger_lower", e.cheeger_lower},
      {"cheeger_upper", e.cheeger_upper},
      {"mixing_time_bound", e.mixing_time_bound},
      {"expected_edges_st", e.expected_edges_st},
      {"eml_discrepancy_bound", e.eml_discrepancy_bound},
      {"relative_discrepancy", e.relative_discrepancy},
      {"lr_sweep", Json(std::move(lr))},
      {"mix_sweep", Json(std::move(tm))},
      {"disc_sweep", Json(std::move(dc))},
  });
}

inline Json op_auction_revenue_equivalence(const Json& req) {
  economics::auction_revenue_equivalence::SpectrumAuctionConfig p{};
  p.bidders_n = static_cast<std::size_t>(std::max(2.0, detail::num_or(req, "bidders_n", 5.0)));
  p.license_max_val = detail::num_or(req, "license_max_val", 100.0);
  p.bidder_type_frac = detail::num_or(req, "bidder_type_frac", 0.70);
  const auto rep = economics::auction_revenue_equivalence::evaluate(p);
  const auto& r = rep.rev;
  Json::Array vf, b2, b1, bap;
  for (const auto& pt : r.bid_curves) {
    vf.emplace_back(pt.v_frac);
    b2.emplace_back(pt.bid_second_price);
    b1.emplace_back(pt.bid_first_price);
    bap.emplace_back(pt.bid_all_pay);
  }
  return Json::object({
      {"op", "auction-revenue-equivalence"},
      {"bidder_type_frac", p.bidder_type_frac},
      {"seller_capture_pct", rep.seller_capture_pct},
      {"expected_rev_first_price", r.expected_rev_first_price},
      {"expected_rev_second_price", r.expected_rev_second_price},
      {"expected_rev_all_pay", r.expected_rev_all_pay},
      {"max_revenue_discrepancy", r.max_revenue_discrepancy},
      {"expected_max_val", r.expected_max_val},
      {"expected_bidder_surplus", r.expected_bidder_surplus},
      {"probe_bid_1st", r.probe_bid_1st},
      {"probe_bid_2nd", r.probe_bid_2nd},
      {"probe_bid_allpay", r.probe_bid_allpay},
      {"shading_factor", r.shading_factor},
      {"v_sweep", Json(std::move(vf))},
      {"b2_sweep", Json(std::move(b2))},
      {"b1_sweep", Json(std::move(b1))},
      {"bap_sweep", Json(std::move(bap))},
  });
}

inline Json op_ramsey_saddle_path_capital(const Json& req) {
  economics::ramsey_saddle_path_capital::MacroGrowthConfig p{};
  p.capital_share_alpha = detail::num_or(req, "capital_share_alpha", 0.35);
  p.productivity_a = detail::num_or(req, "productivity_a", 1.0);
  p.depreciation_delta = detail::num_or(req, "depreciation_delta", 0.06);
  p.patience_rho = detail::num_or(req, "patience_rho", 0.04);
  p.risk_aversion_theta = detail::num_or(req, "risk_aversion_theta", 2.0);
  const auto rep = economics::ramsey_saddle_path_capital::evaluate(p);
  const auto& r = rep.rck;
  Json::Array kx, cl, cs;
  for (const auto& pt : r.phase_sweep) {
    kx.emplace_back(pt.k);
    cl.emplace_back(pt.c_locus);
    cs.emplace_back(pt.c_saddle);
  }
  return Json::object({
      {"op", "ramsey-saddle-path-capital"},
      {"convergence_half_life", rep.convergence_half_life},
      {"k_star", r.k_star},
      {"c_star", r.c_star},
      {"y_star", r.y_star},
      {"k_golden_rule", r.k_golden_rule},
      {"c_golden_rule", r.c_golden_rule},
      {"jacobian_trace", r.jacobian_trace},
      {"jacobian_det", r.jacobian_det},
      {"lambda_stable", r.lambda_stable},
      {"lambda_unstable", r.lambda_unstable},
      {"saddle_slope_dc_dk", r.saddle_slope_dc_dk},
      {"dynamic_efficient", r.dynamic_efficient},
      {"saddle_certified", r.saddle_certified},
      {"k_sweep", Json(std::move(kx))},
      {"c_locus_sweep", Json(std::move(cl))},
      {"c_saddle_sweep", Json(std::move(cs))},
  });
}

inline Json op_fisher_efficiency_macro_est(const Json& req) {
  economics::fisher_efficiency_macro_est::MacroEstimatorConfig p{};
  p.base_mean = detail::num_or(req, "base_mean", 0.0);
  p.base_vol = detail::num_or(req, "base_vol", 1.0);
  p.regime_mean = detail::num_or(req, "regime_mean", 1.2);
  p.regime_vol = detail::num_or(req, "regime_vol", 1.6);
  p.quarters_n = static_cast<std::size_t>(std::max(2.0, detail::num_or(req, "quarters_n", 25.0)));
  const auto rep = economics::fisher_efficiency_macro_est::evaluate(p);
  const auto& f = rep.fr;
  Json::Array mx, dfr, dkl;
  for (const auto& pt : f.geodesic_sweep) {
    mx.emplace_back(pt.mu_shift);
    dfr.emplace_back(pt.fisher_rao_dist);
    dkl.emplace_back(pt.kl_sym_root);
  }
  return Json::object({
      {"op", "fisher-efficiency-macro-est"},
      {"mean_gap", std::abs(p.regime_mean - p.base_mean)},
      {"crlb_std_error", rep.crlb_std_error},
      {"fisher_info_mu", f.fisher_info_mu},
      {"fisher_info_sigma", f.fisher_info_sigma},
      {"crlb_mean_var", f.crlb_mean_var},
      {"crlb_sigma_var", f.crlb_sigma_var},
      {"sample_median_var", f.sample_median_var},
      {"asymptotic_eff_median", f.asymptotic_eff_median},
      {"fisher_rao_geodesic", f.fisher_rao_geodesic},
      {"pure_scale_geodesic", f.pure_scale_geodesic},
      {"kl_forward", f.kl_forward},
      {"mu_sweep", Json(std::move(mx))},
      {"fr_sweep", Json(std::move(dfr))},
      {"kl_root_sweep", Json(std::move(dkl))},
  });
}

inline Json op_metropolitan_council_power(const Json& req) {
  urban::metropolitan_council_power::CouncilConfig p{};
  p.seat_core = static_cast<int>(std::max(1.0, detail::num_or(req, "seat_core", 4.0)));
  p.seat_north = static_cast<int>(std::max(1.0, detail::num_or(req, "seat_north", 3.0)));
  p.seat_south = static_cast<int>(std::max(1.0, detail::num_or(req, "seat_south", 2.0)));
  p.seat_port = static_cast<int>(std::max(1.0, detail::num_or(req, "seat_port", 1.0)));
  p.quota = static_cast<int>(std::max(1.0, detail::num_or(req, "quota", 6.0)));
  const auto rep = urban::metropolitan_council_power::evaluate(p);
  const auto& pw = rep.power;
  Json::Array ws, ss, bz, sw;
  for (std::size_t i = 0; i < 4; ++i) {
    ws.emplace_back(pw.weight_shares[i]);
    ss.emplace_back(pw.shapley_shubik[i]);
    bz.emplace_back(pw.banzhaf[i]);
    sw.emplace_back(static_cast<double>(pw.banzhaf_swings[i]));
  }
  return Json::object({
      {"op", "metropolitan-council-power"},
      {"core_overrepresentation", rep.core_overrepresentation},
      {"total_weight", pw.total_weight},
      {"quota", pw.quota},
      {"total_swings", pw.total_swings},
      {"dummy_count", pw.dummy_count},
      {"shapley_sum", pw.shapley_sum},
      {"banzhaf_sum", pw.banzhaf_sum},
      {"l1_index_divergence", pw.l1_index_divergence},
      {"weight_shares", Json(std::move(ws))},
      {"shapley_shubik", Json(std::move(ss))},
      {"banzhaf", Json(std::move(bz))},
      {"banzhaf_swings", Json(std::move(sw))},
  });
}

inline Json op_landau_urban_segregation_phase(const Json& req) {
  urban::landau_urban_segregation_phase::SegregationPhaseConfig p{};
  p.mixing_temp_r = detail::num_or(req, "mixing_temp_r", -0.8);
  p.congestion_u = detail::num_or(req, "congestion_u", 1.0);
  p.zoning_bias_h = detail::num_or(req, "zoning_bias_h", 0.0);
  const auto rep = urban::landau_urban_segregation_phase::evaluate(p);
  const auto& l = rep.lg;
  Json::Array rx, ox, cx;
  for (const auto& pt : l.temp_sweep) {
    rx.emplace_back(pt.r);
    ox.emplace_back(pt.order_param);
    cx.emplace_back(std::min(6.0, pt.susceptibility));
  }
  return Json::object({
      {"op", "landau-urban-segregation-phase"},
      {"mixing_temp_r", p.mixing_temp_r},
      {"segregation_index", rep.segregation_index},
      {"symmetry_broken", l.symmetry_broken},
      {"order_param_eq", l.order_param_eq},
      {"free_energy_eq", l.free_energy_eq},
      {"barrier_height", l.barrier_height},
      {"susceptibility_active", l.susceptibility_active},
      {"universal_chi_ratio", l.universal_chi_ratio},
      {"critical_beta", l.critical_beta},
      {"r_sweep", Json(std::move(rx))},
      {"order_sweep", Json(std::move(ox))},
      {"chi_sweep", Json(std::move(cx))},
  });
}

inline Json op_gaussian_rate_distortion_pricing(const Json& req) {
  economics::gaussian_rate_distortion_pricing::FactorAttentionConfig p{};
  p.var_macro = detail::num_or(req, "var_macro", 4.0);
  p.var_sector = detail::num_or(req, "var_sector", 2.0);
  p.var_credit = detail::num_or(req, "var_credit", 1.0);
  p.var_idiosyncratic = detail::num_or(req, "var_idiosyncratic", 0.4);
  p.target_tracking_mse = detail::num_or(req, "target_tracking_mse", 2.8);
  const auto rep = economics::gaussian_rate_distortion_pricing::evaluate(p);
  const auto& rd = rep.rd;
  Json::Array md, mr, dx, rx, tx;
  for (double x : rd.mode_distortions) md.emplace_back(x);
  for (double x : rd.mode_rates_nats) mr.emplace_back(x);
  for (const auto& pt : rd.rd_curve) {
    dx.emplace_back(pt.distortion_d);
    rx.emplace_back(pt.rate_nats);
    tx.emplace_back(pt.water_level_theta);
  }
  return Json::object({
      {"op", "gaussian-rate-distortion-pricing"},
      {"variance_explained_pct", rep.variance_explained_pct},
      {"total_variance", rd.total_variance},
      {"target_distortion", rd.target_distortion},
      {"water_level_theta", rd.water_level_theta},
      {"rate_nats", rd.rate_nats},
      {"rate_bits", rd.rate_bits},
      {"achieved_distortion", rd.achieved_distortion},
      {"distortion_kkt_error", rd.distortion_kkt_error},
      {"active_encoded_modes", rd.active_encoded_modes},
      {"mode_distortions", Json(std::move(md))},
      {"mode_rates_nats", Json(std::move(mr))},
      {"d_sweep", Json(std::move(dx))},
      {"rate_sweep", Json(std::move(rx))},
      {"theta_sweep", Json(std::move(tx))},
  });
}

// ============================================================================
// Op 189 (Wave CP): Merton Continuous-Time ICAPM HJB Portfolio & Consumption
// ============================================================================
inline Json op_merton_consumption_portfolio(const Json& req) {
  economics::merton_consumption_portfolio::PortfolioHJBConfig p{};
  p.equity_return = detail::num_or(req, "equity_return", 0.09);
  p.bond_yield = detail::num_or(req, "bond_yield", 0.03);
  p.equity_vol = detail::num_or(req, "equity_vol", 0.20);
  p.risk_aversion_gamma = detail::num_or(req, "risk_aversion_gamma", 2.5);
  p.discount_rho = detail::num_or(req, "discount_rho", 0.04);
  p.wealth_w = detail::num_or(req, "wealth_w", 100.0);
  const auto rep = economics::merton_consumption_portfolio::evaluate(p);
  const auto& m = rep.merton;
  std::vector<double> gs, ps, ns;
  for (const auto& pt : m.gamma_sweep) {
    gs.push_back(pt.gamma); ps.push_back(pt.risky_share); ns.push_back(pt.merton_cons_rate);
  }
  return Json::object({
      {"op", "merton-consumption-portfolio"},
      {"sharpe_ratio", m.sharpe_ratio},
      {"optimal_risky_share", m.optimal_risky_share},
      {"bond_share", rep.bond_share},
      {"certainty_growth_g", m.certainty_growth_g},
      {"optimal_cons_rate", m.optimal_cons_rate},
      {"optimal_consumption", m.optimal_consumption},
      {"hjb_residual", m.hjb_residual},
      {"well_posed", m.well_posed},
      {"risk_aversion_gamma", p.risk_aversion_gamma},
      {"gamma_sweep", gs},
      {"risky_share_sweep", ps},
      {"cons_rate_sweep", ns},
  });
}

// ============================================================================
// Op 190 (Wave CP): Kramers-Kronig Causal Macro Impulse Dispersion
// ============================================================================
inline Json op_causal_macro_impulse_response(const Json& req) {
  economics::causal_macro_impulse_response::MacroResponseConfig p{};
  p.static_multiplier = detail::num_or(req, "static_multiplier", 2.0);
  p.cycle_freq_w0 = detail::num_or(req, "cycle_freq_w0", 2.0);
  p.friction_gamma = detail::num_or(req, "friction_gamma", 0.8);
  p.shock_freq_w = detail::num_or(req, "shock_freq_w", 2.0);
  const auto rep = economics::causal_macro_impulse_response::evaluate(p);
  const auto& k = rep.kk;
  std::vector<double> ws, res, ims;
  for (const auto& pt : k.freq_sweep) {
    ws.push_back(pt.omega); res.push_back(pt.re_chi); ims.push_back(pt.im_chi);
  }
  return Json::object({
      {"op", "causal-macro-impulse-response"},
      {"re_chi", k.re_chi},
      {"im_chi", k.im_chi},
      {"modulus_chi", k.modulus_chi},
      {"quality_factor_q", k.quality_factor_q},
      {"peak_absorption_at_w0", k.peak_absorption_at_w0},
      {"kk_zero_freq_identity", k.kk_zero_freq_identity},
      {"numerical_kk_error", k.numerical_kk_error},
      {"strictly_dissipative", k.strictly_dissipative},
      {"phase_lag_rad", rep.phase_lag_rad},
      {"shock_freq_w", p.shock_freq_w},
      {"omega_sweep", ws},
      {"re_sweep", res},
      {"im_sweep", ims},
  });
}

// ============================================================================
// Op 191 (Wave CQ): Shapley-Folkman Non-Convex Market Convexification
// ============================================================================
inline Json op_nonconvex_market_convexification(const Json& req) {
  economics::nonconvex_market_convexification::NonconvexMarketConfig p{};
  p.lumpy_firms_n = static_cast<std::size_t>(std::max<std::int64_t>(1, detail::int_or(req, "lumpy_firms_n", 20)));
  p.commodity_dim_d = static_cast<std::size_t>(std::max<std::int64_t>(1, detail::int_or(req, "commodity_dim_d", 4)));
  p.plant_lumpiness = detail::num_or(req, "plant_lumpiness", 2.0);
  const auto rep = economics::nonconvex_market_convexification::evaluate(p);
  const auto& s = rep.sf;
  std::vector<double> ns, st, bg;
  for (const auto& pt : s.n_sweep) {
    ns.push_back(static_cast<double>(pt.n));
    st.push_back(pt.starr_avg_bound);
    bg.push_back(pt.exact_binary_gap);
  }
  return Json::object({
      {"op", "nonconvex-market-convexification"},
      {"max_nonconvex_terms", static_cast<double>(s.max_nonconvex_terms)},
      {"sum_starr_bound", s.sum_starr_bound},
      {"avg_starr_bound", s.avg_starr_bound},
      {"binary_avg_gap", s.binary_avg_gap},
      {"convexification_factor", s.convexification_factor},
      {"clearing_error_pct", rep.clearing_error_pct},
      {"firms_n", static_cast<double>(p.lumpy_firms_n)},
      {"n_sweep", ns},
      {"starr_sweep", st},
      {"binary_sweep", bg},
  });
}

// ============================================================================
// Op 192 (Wave CQ): 2D Fourier Green Heat Kernel Urban Diffusion
// ============================================================================
inline Json op_urban_heat_green_diffusion(const Json& req) {
  urban::urban_heat_green_diffusion::HeatIslandConfig p{};
  p.thermal_diffusivity = detail::num_or(req, "thermal_diffusivity", 1.5);
  p.elapsed_hours = detail::num_or(req, "elapsed_hours", 2.0);
  p.probe_km = detail::num_or(req, "probe_km", 2.0);
  p.plume_energy = detail::num_or(req, "plume_energy", 100.0);
  const auto rep = urban::urban_heat_green_diffusion::evaluate(p);
  const auto& g = rep.green;
  std::vector<double> rs, t1, t2;
  for (const auto& pt : g.radial_profile) {
    rs.push_back(pt.r); t1.push_back(pt.temp_1d); t2.push_back(pt.temp_2d);
  }
  return Json::object({
      {"op", "urban-heat-green-diffusion"},
      {"peak_temp_1d", g.peak_temp_1d},
      {"peak_temp_2d", g.peak_temp_2d},
      {"probe_temp_1d", g.probe_temp_1d},
      {"probe_temp_2d", g.probe_temp_2d},
      {"mean_sq_disp_1d", g.mean_sq_disp_1d},
      {"mean_sq_disp_2d", g.mean_sq_disp_2d},
      {"fwhm_radius", g.fwhm_radius},
      {"mass_integral_1d", g.mass_integral_1d},
      {"plume_decay_fraction", rep.plume_decay_fraction},
      {"probe_km", p.probe_km},
      {"r_sweep", rs},
      {"temp_1d_sweep", t1},
      {"temp_2d_sweep", t2},
  });
}

// ============================================================================
// Op 193 (Wave CR): Arrow-Pratt CRRA Certainty Equivalent & Risk Premium
// ============================================================================
inline Json op_certainty_equivalent_crra(const Json& req) {
  economics::certainty_equivalent_crra::HouseholdRiskConfig p{};
  p.wealth_w = detail::num_or(req, "wealth_w", 100.0);
  p.shock_sigma = detail::num_or(req, "shock_sigma", 20.0);
  p.crra_gamma = detail::num_or(req, "crra_gamma", 2.0);
  const auto rep = economics::certainty_equivalent_crra::evaluate(p);
  const auto& a = rep.ap;
  std::vector<double> sfs, exs, prs;
  for (const auto& pt : a.sigma_sweep) {
    sfs.push_back(pt.sigma_frac); exs.push_back(pt.exact_premium); prs.push_back(pt.pratt_approx);
  }
  return Json::object({
      {"op", "certainty-equivalent-crra"},
      {"ara_coef", a.ara_coef},
      {"rra_coef", a.rra_coef},
      {"certainty_equiv_crra", a.certainty_equiv_crra},
      {"exact_risk_premium", a.exact_risk_premium},
      {"pratt_local_approx", a.pratt_local_approx},
      {"cara_gaussian_ce", a.cara_gaussian_ce},
      {"strictly_risk_averse", a.strictly_risk_averse},
      {"premium_pct_wealth", rep.premium_pct_wealth},
      {"sigma_frac_active", p.shock_sigma / std::max(10.0, p.wealth_w)},
      {"sigma_frac_sweep", sfs},
      {"exact_prem_sweep", exs},
      {"pratt_prem_sweep", prs},
  });
}

// ============================================================================
// Op 194 (Wave CR): Gabaix-Gibrat City-Size Zipf Law & Pareto Gini
// ============================================================================
inline Json op_city_size_zipf_law(const Json& req) {
  urban::city_size_zipf_law::UrbanZipfConfig p{};
  p.floor_share_smin = detail::num_or(req, "floor_share_smin", 0.05);
  p.primate_pop_m = detail::num_or(req, "primate_pop_m", 10.0);
  p.city_count = static_cast<std::size_t>(std::max<std::int64_t>(5, detail::int_or(req, "city_count", 16)));
  const auto rep = urban::city_size_zipf_law::evaluate(p);
  const auto& z = rep.zipf;
  std::vector<double> rks, sgs, szs;
  for (const auto& pt : z.rank_curve) {
    rks.push_back(static_cast<double>(pt.rank));
    sgs.push_back(pt.size_gabaix);
    szs.push_back(pt.size_pure_zipf);
  }
  return Json::object({
      {"op", "city-size-zipf-law"},
      {"gabaix_exponent_zeta", z.gabaix_exponent_zeta},
      {"top2_ratio", z.top2_ratio},
      {"top3_share", z.top10_share},
      {"gini_pareto", z.gini_pareto},
      {"mean_over_min", z.mean_over_min},
      {"zipf_deviation", rep.zipf_deviation},
      {"rank_sweep", rks},
      {"size_gabaix_sweep", sgs},
      {"size_zipf_sweep", szs},
  });
}

// ============================================================================
// Op 195 (Wave CS): Kraft-McMillan Optimal Civic Telemetry Source Coding
// ============================================================================
inline Json op_civic_telemetry_kraft_coding(const Json& req) {
  urban::civic_telemetry_kraft_coding::TelemetryCodeConfig p{};
  p.p_normal = detail::num_or(req, "p_normal", 0.50);
  p.p_advisory = detail::num_or(req, "p_advisory", 0.25);
  p.p_warning = detail::num_or(req, "p_warning", 0.125);
  p.p_emergency = detail::num_or(req, "p_emergency", 0.125);
  const auto rep = urban::civic_telemetry_kraft_coding::evaluate(p);
  const auto& k = rep.kraft;
  std::vector<double> ps(k.probs.begin(), k.probs.end());
  std::vector<double> sl, hl;
  for (int v : k.shannon_lengths) sl.push_back(static_cast<double>(v));
  for (int v : k.huffman_lengths) hl.push_back(static_cast<double>(v));
  return Json::object({
      {"op", "civic-telemetry-kraft-coding"},
      {"probs", ps},
      {"shannon_lengths", sl},
      {"huffman_lengths", hl},
      {"shannon_entropy_bits", k.shannon_entropy_bits},
      {"avg_shannon_len", k.avg_shannon_len},
      {"avg_huffman_len", k.avg_huffman_len},
      {"kraft_sum_shannon", k.kraft_sum_shannon},
      {"kraft_sum_huffman", k.kraft_sum_huffman},
      {"coding_redundancy", k.coding_redundancy},
      {"sandwich_certified", k.sandwich_certified},
      {"compression_ratio_vs_fixed", rep.compression_ratio_vs_fixed},
  });
}

// ============================================================================
// Op 196 (Wave CS): Borda-Condorcet Ranked-Choice Transit Vote Paradox
// ============================================================================
inline Json op_ranked_choice_transit_vote(const Json& req) {
  urban::ranked_choice_transit_vote::TransitVoteConfig p{};
  p.rail_first = static_cast<int>(detail::int_or(req, "rail_first", 40));
  p.bus_first = static_cast<int>(detail::int_or(req, "bus_first", 35));
  p.bike_first = static_cast<int>(detail::int_or(req, "bike_first", 25));
  p.compromise_bus = static_cast<int>(detail::int_or(req, "compromise_bus", 0));
  const auto rep = urban::ranked_choice_transit_vote::evaluate(p);
  const auto& v = rep.vote;
  std::vector<double> pl, bo;
  for (int x : v.plurality_scores) pl.push_back(static_cast<double>(x));
  for (int x : v.borda_scores) bo.push_back(static_cast<double>(x));
  return Json::object({
      {"op", "ranked-choice-transit-vote"},
      {"total_voters", static_cast<double>(v.total_voters)},
      {"plurality_scores", pl},
      {"borda_scores", bo},
      {"margin_ab", static_cast<double>(v.margin_ab)},
      {"margin_bc", static_cast<double>(v.margin_bc)},
      {"margin_ca", static_cast<double>(v.margin_ca)},
      {"plurality_winner", static_cast<double>(v.plurality_winner)},
      {"borda_winner", static_cast<double>(v.borda_winner)},
      {"condorcet_winner", static_cast<double>(v.condorcet_winner)},
      {"condorcet_cycle", v.condorcet_cycle},
      {"borda_plurality_disagree", v.borda_plurality_disagree},
      {"total_borda_points", static_cast<double>(rep.total_borda_points)},
  });
}

// ============================================================================
// Op 197 (Wave CT): Gibbs-Helmholtz Logit Partition & Consumer Surplus
// ============================================================================
inline Json op_logit_gibbs_discrete_choice(const Json& req) {
  economics::logit_gibbs_discrete_choice::LogitChoiceConfig p{};
  p.u_rail = detail::num_or(req, "u_rail", 3.0);
  p.u_car = detail::num_or(req, "u_car", 2.2);
  p.u_bus = detail::num_or(req, "u_bus", 1.4);
  p.u_walk = detail::num_or(req, "u_walk", 0.5);
  p.rationality_beta = detail::num_or(req, "rationality_beta", 1.5);
  const auto rep = economics::logit_gibbs_discrete_choice::evaluate(p);
  const auto& g = rep.gibbs;
  std::vector<double> ps(g.probs.begin(), g.probs.end());
  std::vector<double> bs, fs, us, hs;
  for (const auto& pt : g.beta_sweep) {
    bs.push_back(pt.beta); fs.push_back(pt.free_energy); us.push_back(pt.mean_utility); hs.push_back(pt.entropy_nats);
  }
  return Json::object({
      {"op", "logit-gibbs-discrete-choice"},
      {"log_partition", g.log_partition},
      {"free_energy", g.free_energy},
      {"mean_utility", g.mean_utility},
      {"entropy_nats", g.entropy_nats},
      {"var_utility", g.var_utility},
      {"legendre_error", g.legendre_error},
      {"logsum_consumer_surplus", rep.logsum_consumer_surplus},
      {"rationality_beta", p.rationality_beta},
      {"probs", ps},
      {"beta_sweep", bs},
      {"free_energy_sweep", fs},
      {"mean_util_sweep", us},
      {"entropy_sweep", hs},
  });
}

// ============================================================================
// Op 198 (Wave CT): Leontief Perron-Frobenius Input-Output Multiplier
// ============================================================================
inline Json op_leontief_input_output_multiplier(const Json& req) {
  economics::leontief_input_output_multiplier::InputOutputConfig p{};
  p.intra_sector_a = detail::num_or(req, "intra_sector_a", 0.20);
  p.cross_sector_a = detail::num_or(req, "cross_sector_a", 0.15);
  p.demand_energy = detail::num_or(req, "demand_energy", 100.0);
  p.demand_mfg = detail::num_or(req, "demand_mfg", 80.0);
  p.demand_services = detail::num_or(req, "demand_services", 60.0);
  const auto rep = economics::leontief_input_output_multiplier::evaluate(p);
  const auto& io = rep.io;
  std::vector<double> go(io.gross_output.begin(), io.gross_output.end());
  std::vector<double> sm(io.sector_multipliers.begin(), io.sector_multipliers.end());
  std::vector<double> dm{p.demand_energy, p.demand_mfg, p.demand_services};
  return Json::object({
      {"op", "leontief-input-output-multiplier"},
      {"perron_root", io.perron_root},
      {"hawkins_simon_holds", io.hawkins_simon_holds},
      {"det_i_minus_a", io.det_i_minus_a},
      {"total_demand", io.total_demand},
      {"total_gross_output", io.total_gross_output},
      {"aggregate_multiplier", io.aggregate_multiplier},
      {"neumann_series_error", io.neumann_series_error},
      {"intermediate_output_share", rep.intermediate_output_share},
      {"final_demand", dm},
      {"gross_output", go},
      {"sector_multipliers", sm},
  });
}

// ============================================================================
// Op 199 (Wave CU): Banach-Bellman Infrastructure Renewal Contraction
// ============================================================================
inline Json op_infrastructure_bellman_renewal(const Json& req) {
  urban::infrastructure_bellman_renewal::AssetRenewalConfig p{};
  p.discount_beta = detail::num_or(req, "discount_beta", 0.85);
  p.decay_cost_slope = detail::num_or(req, "decay_cost_slope", 3.0);
  p.rebuild_capex = detail::num_or(req, "rebuild_capex", 18.0);
  const auto rep = urban::infrastructure_bellman_renewal::evaluate(p);
  const auto& b = rep.bellman;
  std::vector<double> vf(b.value_fn.begin(), b.value_fn.end());
  std::vector<double> pol, iters;
  for (int x : b.replace_policy) pol.push_back(static_cast<double>(x));
  for (std::size_t i = 0; i < b.residual_history.size(); ++i) iters.push_back(static_cast<double>(i + 1));
  return Json::object({
      {"op", "infrastructure-bellman-renewal"},
      {"value_fn", vf},
      {"replace_policy", pol},
      {"optimal_threshold_state", static_cast<double>(b.optimal_threshold_state)},
      {"max_bellman_residual", b.max_bellman_residual},
      {"observed_contraction_ratio", b.observed_contraction_ratio},
      {"contraction_certified", b.contraction_certified},
      {"steady_asset_cost", rep.steady_asset_cost},
      {"discount_beta", p.discount_beta},
      {"iter_idx", iters},
      {"residual_history", b.residual_history},
  });
}

// ============================================================================
// Op 200 (Wave CU — 400-MODULE / 4,000-THEOREM SEAL!): Discrete Veselov-Noether
// ============================================================================
inline Json op_noether_corridor_conservation(const Json& req) {
  urban::noether_corridor_conservation::OrbitalCorridorConfig p{};
  p.traffic_inertia = detail::num_or(req, "traffic_inertia", 1.0);
  p.cbd_attraction_k = detail::num_or(req, "cbd_attraction_k", 1.0);
  p.step_dt = detail::num_or(req, "step_dt", 0.12);
  p.start_radius = detail::num_or(req, "start_radius", 2.0);
  p.tangential_speed = detail::num_or(req, "tangential_speed", 1.2);
  p.steps = static_cast<std::size_t>(std::max<std::int64_t>(10, detail::int_or(req, "steps", 40)));
  const auto rep = urban::noether_corridor_conservation::evaluate(p);
  const auto& n = rep.noether;
  std::vector<double> st, xs, ys, js, es;
  for (const auto& pt : n.orbit) {
    st.push_back(static_cast<double>(pt.step));
    xs.push_back(pt.x); ys.push_back(pt.y);
    js.push_back(pt.angular_momentum); es.push_back(pt.discrete_energy);
  }
  return Json::object({
      {"op", "noether-corridor-conservation"},
      {"initial_angular_momentum", n.initial_angular_momentum},
      {"max_noether_drift", n.max_noether_drift},
      {"initial_energy", n.initial_energy},
      {"max_energy_oscillation", n.max_energy_oscillation},
      {"noether_conserved", n.noether_conserved},
      {"angular_flux_invariant", rep.angular_flux_invariant},
      {"step_sweep", st},
      {"x_orbit", xs},
      {"y_orbit", ys},
      {"angmom_sweep", js},
      {"energy_sweep", es},
  });
}

inline Json answer(const Json& req) {
  const std::string op = detail::str_or(req, "op", "");
  if (op == "rosetta-generativity") return op_rosetta_generativity(req);
  if (op == "nonabelian-econ") return op_nonabelian_econ(req);
  if (op == "market-sheaf") return op_market_sheaf(req);
  if (op == "street-spinfoam") return op_street_spinfoam(req);
  if (op == "urban-rg-fluid") return op_urban_rg_fluid(req);
  if (op == "quantum-city") return op_quantum_city(req);
  if (op == "dowker-multiplex") return op_dowker_multiplex(req);
  if (op == "power-metabolism") return op_power_metabolism(req);
  if (op == "ricci-curvature-defects") return op_ricci_curvature_defects(req);
  if (op == "optimal-transport-games") return op_optimal_transport_games(req);
  if (op == "urban-spatial-mfg") return op_urban_spatial_mfg(req);
  if (op == "keldysh-bitemporal-civic") return op_keldysh_bitemporal_civic(req);
  if (op == "tropical-auctions-ewl") return op_tropical_auctions_ewl(req);
  if (op == "metriplectic-macro-phs") return op_metriplectic_macro_phs(req);
  if (op == "tropical-metro-energy") return op_tropical_metro_energy(req);
  if (op == "persistent-urban-causal") return op_persistent_urban_causal(req);
  if (op == "active-inference-markets") return op_active_inference_markets(req);
  if (op == "tensor-contagion-lqr") return op_tensor_contagion_lqr(req);
  if (op == "operadic-urban-governance") return op_operadic_urban_governance(req);
  if (op == "active-inference-city") return op_active_inference_city(req);
  if (op == "symplectic-goodwin-rg") return op_symplectic_goodwin_rg(req);
  if (op == "topos-institutions") return op_topos_institutions(req);
  if (op == "urban-scaling-catastrophe") return op_urban_scaling_catastrophe(req);
  if (op == "urban-topos-coalgebra") return op_urban_topos_coalgebra(req);
  if (op == "cybernetic-pricing-fitness") return op_cybernetic_pricing_fitness(req);
  if (op == "housekeeping-markets") return op_housekeeping_markets(req);
  if (op == "dirac-urban-sync") return op_dirac_urban_sync(req);
  if (op == "urban-fitness-optics") return op_urban_fitness_optics(req);
  if (op == "aumann-sheaf-markets") return op_aumann_sheaf_markets(req);
  if (op == "ramanujan-expanders-mdl") return op_ramanujan_expanders_mdl(req);
  if (op == "urban-koopman-quantum") return op_urban_koopman_quantum(req);
  if (op == "epistemic-civic-mdl") return op_epistemic_civic_mdl(req);
  if (op == "signature-rmt-markets") return op_signature_rmt_markets(req);
  if (op == "lorentzian-auctions") return op_lorentzian_auctions(req);
  if (op == "kpz-urban-fronts") return op_kpz_urban_fronts(req);
  if (op == "signature-mobility-matroids") return op_signature_mobility_matroids(req);
  if (op == "non-hermitian-supply-chains") return op_non_hermitian_supply_chains(req);
  if (op == "simplicial-systemic-contagion") return op_simplicial_systemic_contagion(req);
  if (op == "schrodinger-urban-flows") return op_schrodinger_urban_flows(req);
  if (op == "gromov-transit-geometry") return op_gromov_transit_geometry(req);
  if (op == "gift-generative-diplomacy") return op_gift_generative_diplomacy(req);
  if (op == "generative-wealth-design") return op_generative_wealth_design(req);
  if (op == "four-formalism-market-tomography") return op_four_formalism_market_tomography(req);
  if (op == "epistemic-standing-commons") return op_epistemic_standing_commons(req);
  if (op == "crn-production-cycles") return op_crn_production_cycles(req);
  if (op == "hodge-optimistic-markets") return op_hodge_optimistic_markets(req);
  if (op == "metabolic-crn-catalysis") return op_metabolic_crn_catalysis(req);
  if (op == "yamabe-accessibility-routing") return op_yamabe_accessibility_routing(req);
  if (op == "neutrality-clearing-deterrence") return op_neutrality_clearing_deterrence(req);
  if (op == "behavioral-credit-injustice") return op_behavioral_credit_injustice(req);
  if (op == "manifesture-norm-commons") return op_manifesture_norm_commons(req);
  if (op == "neutral-civic-corridors") return op_neutral_civic_corridors(req);
  if (op == "hjbi-ambiguity-stabilization") return op_hjbi_ambiguity_stabilization(req);
  if (op == "sheaf-multicultural-commons") return op_sheaf_multicultural_commons(req);
  if (op == "submodular-facility-siting") return op_submodular_facility_siting(req);
  if (op == "bethe-trade-blocs") return op_bethe_trade_blocs(req);
  if (op == "kikuchi-credit-loops") return op_kikuchi_credit_loops(req);
  if (op == "active-crowd-fluctuation") return op_active_crowd_fluctuation(req);
  if (op == "hodge-traffic-scattering") return op_hodge_traffic_scattering(req);
  if (op == "myerson-land-auctions") return op_myerson_land_auctions(req);
  if (op == "redevelopment-real-options") return op_redevelopment_real_options(req);
  if (op == "braess-resistance-tolling") return op_braess_resistance_tolling(req);
  if (op == "cvar-tail-coherence") return op_cvar_tail_coherence(req);
  if (op == "matching-lattice-markets") return op_matching_lattice_markets(req);
  if (op == "financial-second-law-impact") return op_financial_second_law_impact(req);
  if (op == "hyperbolic-intercity-hierarchy") return op_hyperbolic_intercity_hierarchy(req);
  if (op == "bop-hypergraph-systemic-risk") return op_bop_hypergraph_systemic_risk(req);
  if (op == "multidimensional-zoning-mechanisms") return op_multidimensional_zoning_mechanisms(req);
  if (op == "tokyo-hodge-mobility-landscapes") return op_tokyo_hodge_mobility_landscapes(req);
  if (op == "onsager-macro-reciprocity") return op_onsager_macro_reciprocity(req);
  if (op == "martingale-pricing-ftap") return op_martingale_pricing_ftap(req);
  if (op == "cooperative-infrastructure-cost-sharing") return op_cooperative_infrastructure_cost_sharing(req);
  if (op == "pulsed-adaptive-infrastructure") return op_pulsed_adaptive_infrastructure(req);
  if (op == "embodied-market-participation") return op_embodied_market_participation(req);
  if (op == "cotranscriptional-code-zoning") return op_cotranscriptional_code_zoning(req);
  if (op == "metapopulation-innovation-arenas") return op_metapopulation_innovation_arenas(req);
  if (op == "ai-alignment-incentive-markets") return op_ai_alignment_incentive_markets(req);
  if (op == "information-leakage-auctions") return op_information_leakage_auctions(req);
  if (op == "yard-sale-wealth-condensation") return op_yard_sale_wealth_condensation(req);
  if (op == "lagrangian-population-redistribution") return op_lagrangian_population_redistribution(req);
  if (op == "unbalanced-migration-transport") return op_unbalanced_migration_transport(req);
  if (op == "temporal-vs-cross-sectional-scaling") return op_temporal_vs_cross_sectional_scaling(req);
  if (op == "fenchel-rockafellar-market-clearing") return op_fenchel_rockafellar_market_clearing(req);
  if (op == "proximal-distal-segregation-tours") return op_proximal_distal_segregation_tours(req);
  if (op == "directed-traffic-sheaf-forecast") return op_directed_traffic_sheaf_forecast(req);
  if (op == "jump-process-crowd-evacuation") return op_jump_process_crowd_evacuation(req);
  if (op == "robust-option-mot-bounds") return op_robust_option_mot_bounds(req);
  if (op == "information-design-stress-tests") return op_information_design_stress_tests(req);
  if (op == "tropical-bimatrix-nash-equilibria") return op_tropical_bimatrix_nash_equilibria(req);
  if (op == "hamiltonian-ramsey-turnpike") return op_hamiltonian_ramsey_turnpike(req);
  if (op == "persistent-network-resilience-bounds") return op_persistent_network_resilience_bounds(req);
  if (op == "spectrum-land-core-auctions") return op_spectrum_land_core_auctions(req);
  if (op == "rare-crisis-escape-rates") return op_rare_crisis_escape_rates(req);
  if (op == "heterogeneous-graphon-commuting") return op_heterogeneous_graphon_commuting(req);
  if (op == "cramer-sanov-tail-risk") return op_cramer_sanov_tail_risk(req);
  if (op == "participatory-budgeting-impossibility") return op_participatory_budgeting_impossibility(req);
  if (op == "dec-urban-heat-island-flux") return op_dec_urban_heat_island_flux(req);
  if (op == "fokker-planck-heterogeneous-agents") return op_fokker_planck_heterogeneous_agents(req);
  if (op == "cascading-grid-percolation") return op_cascading_grid_percolation(req);
  if (op == "weighted-voting-governance-power") return op_weighted_voting_governance_power(req);
  if (op == "ergodicity-kelly-growth") return op_ergodicity_kelly_growth(req);
  if (op == "linear-vs-optimal-contracts") return op_linear_vs_optimal_contracts(req);
  if (op == "interbank-clearing-lattice") return op_interbank_clearing_lattice(req);
  if (op == "malaney-weinstein-price-gauge") return op_malaney_weinstein_price_gauge(req);
  if (op == "tasep-corridor-phase-diagram") return op_tasep_corridor_phase_diagram(req);
  if (op == "hawkes-orderbook-branching") return op_hawkes_orderbook_branching(req);
  if (op == "contact-legendrian-metabolism") return op_contact_legendrian_metabolism(req);
  if (op == "strategyproof-two-facility-siting") return op_strategyproof_two_facility_siting(req);
  if (op == "total-positivity-supply-flows") return op_total_positivity_supply_flows(req);
  if (op == "spectral-transit-sparsification") return op_spectral_transit_sparsification(req);
  if (op == "dynamic-zigzag-corridor-topology") return op_dynamic_zigzag_corridor_topology(req);
  if (op == "algebraic-walrasian-multiplicity") return op_algebraic_walrasian_multiplicity(req);
  if (op == "topological-edge-transit-modes") return op_topological_edge_transit_modes(req);
  if (op == "rough-heston-microstructure") return op_rough_heston_microstructure(req);
  if (op == "cover-universal-rebalancing") return op_cover_universal_rebalancing(req);
  if (op == "barter-housing-top-trading-cycles") return op_barter_housing_top_trading_cycles(req);
  if (op == "urban-sprawl-kpp-front") return op_urban_sprawl_kpp_front(req);
  if (op == "noncommutative-quantum-risk-ot") return op_noncommutative_quantum_risk_ot(req);
  if (op == "ausubel-clinching-budget-auctions") return op_ausubel_clinching_budget_auctions(req);
  if (op == "urban-wind-corridor-helmholtz") return op_urban_wind_corridor_helmholtz(req);
  if (op == "rational-inattention-capacity") return op_rational_inattention_capacity(req);
  if (op == "herding-curie-weiss-magnetization") return op_herding_curie_weiss_magnetization(req);
  if (op == "differentiated-oligopoly-duality") return op_differentiated_oligopoly_duality(req);
  if (op == "urban-transit-sis-threshold") return op_urban_transit_sis_threshold(req);
  if (op == "minplus-transit-network-calculus") return op_minplus_transit_network_calculus(req);
  if (op == "sato-noether-growth-invariants") return op_sato_noether_growth_invariants(req);
  if (op == "spectral-district-partitioning") return op_spectral_district_partitioning(req);
  if (op == "bilateral-trade-impossibility") return op_bilateral_trade_impossibility(req);
  if (op == "first-passage-default-barrier") return op_first_passage_default_barrier(req);
  if (op == "morse-terrain-watershed-flow") return op_morse_terrain_watershed_flow(req);
  if (op == "renyi-tail-risk-aggregation") return op_renyi_tail_risk_aggregation(req);
  if (op == "school-choice-boston-vs-da") return op_school_choice_boston_vs_da(req);
  if (op == "maxplus-rail-buffer-propagation") return op_maxplus_rail_buffer_propagation(req);
  if (op == "kinetic-wealth-boltzmann-h") return op_kinetic_wealth_boltzmann_h(req);
  if (op == "wasserstein-multimodal-barycenter") return op_wasserstein_multimodal_barycenter(req);
  if (op == "rubinstein-subgame-bargaining") return op_rubinstein_subgame_bargaining(req);
  if (op == "urban-evacuation-maxflow-mincut") return op_urban_evacuation_maxflow_mincut(req);
  if (op == "stochastic-resonance-policy-signal") return op_stochastic_resonance_policy_signal(req);
  if (op == "hedge-regret-zero-sum-nash") return op_hedge_regret_zero_sum_nash(req);
  if (op == "spence-labor-credential-signaling") return op_spence_labor_credential_signaling(req);
  if (op == "nagel-schreckenberg-fundamental-diagram") return op_nagel_schreckenberg_fundamental_diagram(req);
  if (op == "irreversible-transition-cost-bounds") return op_irreversible_transition_cost_bounds(req);
  if (op == "sparse-urban-sensor-l1-recovery") return op_sparse_urban_sensor_l1_recovery(req);
  if (op == "hotelling-linear-city-pricing") return op_hotelling_linear_city_pricing(req);
  if (op == "vasicek-yield-curve-spectral") return op_vasicek_yield_curve_spectral(req);
  if (op == "spanning-tree-grid-redundancy") return op_spanning_tree_grid_redundancy(req);
  if (op == "kalman-macro-nowcasting-riccati") return op_kalman_macro_nowcasting_riccati(req);
  if (op == "adverse-selection-lemons-collapse") return op_adverse_selection_lemons_collapse(req);
  if (op == "pagerank-transit-hub-centrality") return op_pagerank_transit_hub_centrality(req);
  if (op == "goodwin-growth-cycle-invariant") return op_goodwin_growth_cycle_invariant(req);
  if (op == "blackwell-information-dominance") return op_blackwell_information_dominance(req);
  if (op == "tiebout-jurisdiction-sorting") return op_tiebout_jurisdiction_sorting(req);
  if (op == "laguerre-service-catchment") return op_laguerre_service_catchment(req);
  if (op == "kaldor-hopf-business-cycle") return op_kaldor_hopf_business_cycle(req);
  if (op == "value-of-side-information-kelly") return op_value_of_side_information_kelly(req);
  if (op == "airport-runway-cost-sharing") return op_airport_runway_cost_sharing(req);
  if (op == "k-disjoint-corridor-redundancy") return op_k_disjoint_corridor_redundancy(req);
  if (op == "urban-polycentric-pattern-scale") return op_urban_polycentric_pattern_scale(req);
  if (op == "markowitz-two-fund-separation") return op_markowitz_two_fund_separation(req);
  if (op == "coase-externality-property-rights") return op_coase_externality_property_rights(req);
  if (op == "black-scholes-greeks-pde") return op_black_scholes_greeks_pde(req);
  if (op == "smart-grid-kuramoto-sync") return op_smart_grid_kuramoto_sync(req);
  if (op == "distributional-js-regime-distance") return op_distributional_js_regime_distance(req);
  if (op == "pivotal-public-park-mechanism") return op_pivotal_public_park_mechanism(req);
  if (op == "alluvial-morphodynamic-reentry") return op_alluvial_morphodynamic_reentry(req);
  if (op == "cyclic-landscape-holonomy") return op_cyclic_landscape_holonomy(req);
  if (op == "landscape-pareto-frontier") return op_landscape_pareto_frontier(req);
  if (op == "abiotic-escape-counterflow") return op_abiotic_escape_counterflow(req);
  if (op == "sheaf-nash-obstruction") return op_sheaf_nash_obstruction(req);
  if (op == "hedonic-labor-housing-ot") return op_hedonic_labor_housing_ot(req);
  if (op == "finite-time-policy-jump-ot") return op_finite_time_policy_jump_ot(req);
  if (op == "street-branching-fusion-opt") return op_street_branching_fusion_opt(req);
  if (op == "turing-urban-zoning-spots") return op_turing_urban_zoning_spots(req);
  if (op == "evolutionary-ess-market-shares") return op_evolutionary_ess_market_shares(req);
  if (op == "f-divergence-ambiguity-pricing") return op_f_divergence_ambiguity_pricing(req);
  if (op == "krugman-new-econ-geography") return op_krugman_new_econ_geography(req);
  if (op == "heat-kernel-district-signature") return op_heat_kernel_district_signature(req);
  if (op == "tullock-rent-seeking-dissipation") return op_tullock_rent_seeking_dissipation(req);
  if (op == "james-stein-portfolio-shrinkage") return op_james_stein_portfolio_shrinkage(req);
  if (op == "civic-jury-aggregation-bounds") return op_civic_jury_aggregation_bounds(req);
  if (op == "landscape-similitude-wall") return op_landscape_similitude_wall(req);
  if (op == "expander-transit-mixing") return op_expander_transit_mixing(req);
  if (op == "auction-revenue-equivalence") return op_auction_revenue_equivalence(req);
  if (op == "ramsey-saddle-path-capital") return op_ramsey_saddle_path_capital(req);
  if (op == "fisher-efficiency-macro-est") return op_fisher_efficiency_macro_est(req);
  if (op == "metropolitan-council-power") return op_metropolitan_council_power(req);
  if (op == "landau-urban-segregation-phase") return op_landau_urban_segregation_phase(req);
  if (op == "gaussian-rate-distortion-pricing") return op_gaussian_rate_distortion_pricing(req);
  if (op == "merton-consumption-portfolio") return op_merton_consumption_portfolio(req);
  if (op == "causal-macro-impulse-response") return op_causal_macro_impulse_response(req);
  if (op == "nonconvex-market-convexification") return op_nonconvex_market_convexification(req);
  if (op == "urban-heat-green-diffusion") return op_urban_heat_green_diffusion(req);
  if (op == "certainty-equivalent-crra") return op_certainty_equivalent_crra(req);
  if (op == "city-size-zipf-law") return op_city_size_zipf_law(req);
  if (op == "civic-telemetry-kraft-coding") return op_civic_telemetry_kraft_coding(req);
  if (op == "ranked-choice-transit-vote") return op_ranked_choice_transit_vote(req);
  if (op == "logit-gibbs-discrete-choice") return op_logit_gibbs_discrete_choice(req);
  if (op == "leontief-input-output-multiplier") return op_leontief_input_output_multiplier(req);
  if (op == "infrastructure-bellman-renewal") return op_infrastructure_bellman_renewal(req);
  if (op == "noether-corridor-conservation") return op_noether_corridor_conservation(req);
  throw std::invalid_argument("science::meta_foundations: unknown op '" + op + "'");
}

}  // namespace science::meta_foundations
