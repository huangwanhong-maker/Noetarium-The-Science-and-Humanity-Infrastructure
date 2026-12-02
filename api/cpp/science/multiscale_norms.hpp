// Multi-Scale Renormalization, Smooth-Manifold Relational Equilibration, Graded Symbolic
// Fock Spaces, Coupled Dual-Layer & Reflexive Norm Flows, and Empirical Norm Induction
// for the Noetarium API (ADR 0193).
//
// Composes all five pure header-only C++20 modules of `foundations/klimax` (`rg`,
// `manifold`, `fock`, `normflow`, `induce`) behind one JSON request/response interface
// (`science::multiscale_norms::answer`), driven from Python by
// `api/python/science/multiscale_norms.py`:
//
//   1. analyze_laplacian_rg              (klimax::rg)       LRG heat-kernel flow, specific heat,
//                                                           semigroup error & Kadanoff supernodes
//   2. analyze_wilson_fisher             (klimax::rg)       Gaussian & Wilson-Fisher phi^4 fixed points,
//                                                           stability eigenvalues & correlation exponent nu
//   3. estimate_empirical_rg_flow        (klimax::rg)       Empirical multi-scale beta functions,
//                                                           scaling exponents & migration Jacobian
//   4. analyze_coarse_graining_loss      (klimax::rg)       Umegaki DPI c-curve & conditional-expectation KL loss
//   5. simulate_relational_equilibration (klimax::manifold) Riemannian RK2 multi-community equilibration,
//                                                           Karcher centroids, power Gini & Helmholtz-Hodge split
//   6. analyze_fock_crystallization      (klimax::fock)     Graded Fock crystallization (Free / Bosonic),
//                                                           vacuum silence, <N>, entropy, clash & algebra residuals
//   7. analyze_fock_quotient             (klimax::fock)     Degree-K truncation & optional subspace quotient
//                                                           distortion/fidelity across truncation degrees
//   8. simulate_dual_layer_norm_formation (klimax::normflow) Dual-layer human-AI norm formation, compliance vs.
//                                                           legitimacy schism, colonization, Gini & minority floor
//   9. simulate_urban_norm_migration     (klimax::normflow) 5-scale urban norm migration matrix, RG scaling
//                                                           exponents/classes & cross-scale frustration index
//  10. simulate_reflexive_meta_norm      (klimax::normflow) Non-dualist unified-tape reflexive meta-structure,
//                                                           timescale ratio, meta-rank, rewrite & ossification
//  11. induce_dynamical_meta_norm        (klimax::induce)   Koopman/EDMD slow/fast modes, restoring force &
//                                                           Wald-gated Fourth-Channel rule-drift detector
//  12. induce_generative_norm_class      (klimax::induce)   Inverse MaxEnt weights, Fisher spectrum, condition
//                                                           number, sloppy fraction & ambiguity radius
//  13. adjudicate_empirical_norm         (klimax::induce)   Unified 3-engine induction + 5-way cross-formalism
//                                                           epistemic norm-taxonomy adjudicator

#pragma once

#include "json.hpp"

#include <klimax/cycles.hpp>
#include <klimax/fock.hpp>
#include <klimax/induce.hpp>
#include <klimax/manifold.hpp>
#include <klimax/normflow.hpp>
#include <klimax/registers.hpp>
#include <klimax/rg.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace science::multiscale_norms {

namespace detail {

inline std::string lower_copy(std::string s) {
  for (char& ch : s) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return s;
}

inline double require_finite(double v, const char* field_name) {
  if (!std::isfinite(v)) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: non-finite number for '") + field_name + "'");
  }
  return v;
}

inline double json_double(const Json& obj, const char* key, double fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return require_finite(v->as_number(), key);
}

inline double json_required_double(const Json& obj, const char* key) {
  const Json* v = obj.find(key);
  if (!v) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: missing required number '") + key + "'");
  }
  return require_finite(v->as_number(), key);
}

inline int parse_exact_int(double num, const char* key) {
  if (!std::isfinite(num) || std::floor(num) != num ||
      num < static_cast<double>(std::numeric_limits<int>::min()) ||
      num > static_cast<double>(std::numeric_limits<int>::max())) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: invalid integer for '") + key + "'");
  }
  return static_cast<int>(num);
}

inline int json_int(const Json& obj, const char* key, int fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_int(v->as_number(), key);
}

inline int json_required_int(const Json& obj, const char* key) {
  const Json* v = obj.find(key);
  if (!v) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: missing required integer '") + key + "'");
  }
  return parse_exact_int(v->as_number(), key);
}

inline std::uint64_t parse_exact_u64(double num, const char* key) {
  constexpr double kMaxExactInt = 9007199254740992.0;  // 2^53
  if (!std::isfinite(num) || num < 0.0 || num > kMaxExactInt || std::floor(num) != num) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: invalid non-negative uint64 for '") + key + "'");
  }
  return static_cast<std::uint64_t>(num);
}

inline std::uint64_t json_u64(const Json& obj, const char* key, std::uint64_t fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_u64(v->as_number(), key);
}

inline bool json_bool(const Json& obj, const char* key, bool fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return v->as_bool();
}

inline std::string json_string(const Json& obj, const char* key, const char* fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return std::string(fallback);
  if (!v->is_string()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: expected string for '") + key + "'");
  }
  return v->as_string();
}

inline std::vector<double> parse_double_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: expected array for '") + field_name + "'");
  }
  std::vector<double> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(require_finite(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<int> parse_int_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: expected integer array for '") + field_name + "'");
  }
  std::vector<int> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(parse_exact_int(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<std::vector<double>> parse_double_matrix(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: expected 2D array for '") + field_name + "'");
  }
  std::vector<std::vector<double>> out;
  out.reserve(j.size());
  for (const auto& row : j.as_array()) {
    out.push_back(parse_double_vec(row, field_name));
  }
  return out;
}

inline std::vector<std::vector<int>> parse_int_matrix(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: expected 2D integer array for '") + field_name + "'");
  }
  std::vector<std::vector<int>> out;
  out.reserve(j.size());
  for (const auto& row : j.as_array()) {
    out.push_back(parse_int_vec(row, field_name));
  }
  return out;
}

inline Json matrix_json(const std::vector<std::vector<double>>& mat) {
  Json arr = Json::array();
  for (const auto& row : mat) {
    arr.push(Json(row));
  }
  return arr;
}

inline Json tensor3_json(const std::vector<std::vector<std::vector<double>>>& t) {
  Json arr = Json::array();
  for (const auto& mat : t) {
    arr.push(matrix_json(mat));
  }
  return arr;
}

// ============================================================================
// Enum Parsers & Formatters
// ============================================================================

inline std::string coupling_class_str(klimax::rg::CouplingClass c) {
  switch (c) {
    case klimax::rg::CouplingClass::Relevant: return "Relevant";
    case klimax::rg::CouplingClass::Marginal: return "Marginal";
    case klimax::rg::CouplingClass::Irrelevant: return "Irrelevant";
  }
  return "Marginal";
}

inline klimax::manifold::ManifoldType parse_manifold_type(const std::string& raw) {
  const std::string s = lower_copy(raw);
  if (s == "euclidean" || s == "r" || s == "rn" || s == "flat") {
    return klimax::manifold::ManifoldType::Euclidean;
  }
  if (s == "hypersphere" || s == "sphere" || s == "sn") {
    return klimax::manifold::ManifoldType::Hypersphere;
  }
  if (s == "fisher_simplex" || s == "fishersimplex" || s == "simplex" || s == "fisher-simplex") {
    return klimax::manifold::ManifoldType::FisherSimplex;
  }
  throw std::invalid_argument(
      "science::multiscale_norms: unknown manifold type '" + raw +
      "' (expected 'euclidean', 'hypersphere', or 'fisher_simplex')");
}

inline std::string manifold_type_str(klimax::manifold::ManifoldType t) {
  switch (t) {
    case klimax::manifold::ManifoldType::Euclidean: return "Euclidean";
    case klimax::manifold::ManifoldType::Hypersphere: return "Hypersphere";
    case klimax::manifold::ManifoldType::FisherSimplex: return "FisherSimplex";
  }
  return "Hypersphere";
}

inline klimax::fock::FockStatistics parse_fock_stats(const std::string& raw) {
  const std::string s = lower_copy(raw);
  if (s == "free" || s == "freenoncommutative" || s == "free_noncommutative" ||
      s == "free-noncommutative" || s == "noncommutative") {
    return klimax::fock::FockStatistics::FreeNonCommutative;
  }
  if (s == "bosonic" || s == "symmetricbosonic" || s == "symmetric_bosonic" ||
      s == "symmetric-bosonic" || s == "symmetric") {
    return klimax::fock::FockStatistics::SymmetricBosonic;
  }
  throw std::invalid_argument(
      "science::multiscale_norms: unknown Fock statistics '" + raw +
      "' (expected 'free' or 'bosonic')");
}

inline std::string fock_stats_str(klimax::fock::FockStatistics st) {
  return (st == klimax::fock::FockStatistics::FreeNonCommutative)
             ? "FreeNonCommutative"
             : "SymmetricBosonic";
}

inline klimax::normflow::CenterMode parse_center_mode(const std::string& raw) {
  const std::string s = lower_copy(raw);
  if (s == "pure_distributed" || s == "puredistributed" || s == "pure-distributed" || s == "distributed") {
    return klimax::normflow::CenterMode::PureDistributed;
  }
  if (s == "custodial_crystallization" || s == "custodialcrystallization" ||
      s == "custodial-crystallization" || s == "custodial") {
    return klimax::normflow::CenterMode::CustodialCrystallization;
  }
  if (s == "colonizing_imposition" || s == "colonizingimposition" ||
      s == "colonizing-imposition" || s == "colonizing") {
    return klimax::normflow::CenterMode::ColonizingImposition;
  }
  if (s == "polycentric_rotating" || s == "polycentricrotating" ||
      s == "polycentric-rotating" || s == "polycentric") {
    return klimax::normflow::CenterMode::PolycentricRotating;
  }
  throw std::invalid_argument(
      "science::multiscale_norms: unknown center_mode '" + raw +
      "' (expected 'pure_distributed', 'custodial_crystallization', "
      "'colonizing_imposition', or 'polycentric_rotating')");
}

// ============================================================================
// JSON Serializers for KLIMAX Reports
// ============================================================================

inline Json rg_direction_json(const klimax::rg::RGDirection& d) {
  return Json::object({
      {"eigenvalue", d.eigenvalue},
      {"classification", coupling_class_str(d.classification)},
      {"eigenvector", Json(d.eigenvector)},
  });
}

inline Json fixed_point_report_json(const klimax::rg::FixedPointReport& r) {
  Json dirs = Json::array();
  for (const auto& d : r.directions) dirs.push(rg_direction_json(d));
  return Json::object({
      {"converged", r.converged},
      {"iterations", r.iterations},
      {"residual_norm", r.residual_norm},
      {"fixed_point", Json(r.fixed_point)},
      {"stability_jacobian", matrix_json(r.stability_jacobian)},
      {"directions", std::move(dirs)},
      {"n_relevant", r.n_relevant},
      {"n_marginal", r.n_marginal},
      {"n_irrelevant", r.n_irrelevant},
      {"correlation_exponent_nu", r.correlation_exponent_nu},
  });
}

inline Json lrg_report_json(const klimax::rg::LRGReport& r) {
  Json flow = Json::array();
  for (const auto& pt : r.flow) {
    flow.push(Json::object({
        {"tau", pt.tau},
        {"spectral_entropy", pt.spectral_entropy},
        {"specific_heat", pt.specific_heat},
        {"effective_rank", pt.effective_rank},
        {"n_metanodes", pt.n_metanodes},
        {"fiedler_lambda2", pt.fiedler_lambda2},
    }));
  }
  return Json::object({
      {"n_nodes", r.n_nodes},
      {"characteristic_tau", r.characteristic_tau},
      {"max_specific_heat", r.max_specific_heat},
      {"scale_invariance_index", r.scale_invariance_index},
      {"semigroup_composition_error", r.semigroup_composition_error},
      {"flow", std::move(flow)},
      {"coarse_labels", Json(r.coarse_labels)},
      {"renormalized_laplacian", matrix_json(r.renormalized_laplacian)},
      {"renormalized_adj", matrix_json(r.renormalized_adj)},
  });
}

inline Json empirical_rg_report_json(const klimax::rg::EmpiricalRGFlowReport& r) {
  std::vector<std::string> cls_strs;
  cls_strs.reserve(r.classifications.size());
  for (auto c : r.classifications) cls_strs.push_back(coupling_class_str(c));

  Json jdirs = Json::array();
  for (const auto& d : r.jacobian_directions) jdirs.push(rg_direction_json(d));

  return Json::object({
      {"n_scales", r.n_scales},
      {"n_couplings", r.n_couplings},
      {"log_scales", Json(r.log_scales)},
      {"discrete_beta", matrix_json(r.discrete_beta)},
      {"mean_beta", Json(r.mean_beta)},
      {"scaling_exponents", Json(r.scaling_exponents)},
      {"scale_migration_jacobian", matrix_json(r.scale_migration_jacobian)},
      {"classifications", Json(cls_strs)},
      {"jacobian_directions", std::move(jdirs)},
      {"n_relevant", r.n_relevant},
      {"n_marginal", r.n_marginal},
      {"n_irrelevant", r.n_irrelevant},
  });
}

inline Json coarse_graining_report_json(const klimax::rg::CoarseGrainingInfoReport& r) {
  return Json::object({
      {"micro_entropy", r.micro_entropy},
      {"macro_entropy", r.macro_entropy},
      {"information_loss_kl", r.information_loss_kl},
      {"dpi_monotone_ok", r.dpi_monotone_ok},
      {"effective_degrees_of_freedom_c", r.effective_degrees_of_freedom_c},
      {"c_curve_by_scale", Json(r.c_curve_by_scale)},
      {"info_loss_curve", Json(r.info_loss_curve)},
  });
}

inline Json relational_equilibrium_json(const klimax::manifold::RelationalEquilibriumReport& r,
                                        klimax::manifold::ManifoldType mtype,
                                        bool return_trajectories) {
  return Json::object({
      {"manifold", manifold_type_str(mtype)},
      {"n_agents", r.n_agents},
      {"n_communities", r.n_communities},
      {"dim", r.dim},
      {"reached_quasi_equilibrium", r.reached_quasi_equilibrium},
      {"final_tangent_norm", r.final_tangent_norm},
      {"initial_tangent_norm", r.initial_tangent_norm},
      {"equilibration_ratio", r.equilibration_ratio},
      {"lyapunov_potential_initial", r.lyapunov_potential_initial},
      {"lyapunov_potential_final", r.lyapunov_potential_final},
      {"gradient_energy_share", r.gradient_energy_share},
      {"rotational_energy_share", r.rotational_energy_share},
      {"mean_intra_community_coherence", r.mean_intra_community_coherence},
      {"mean_inter_community_distance", r.mean_inter_community_distance},
      {"global_order_parameter", r.global_order_parameter},
      {"emergent_power_gini", r.emergent_power_gini},
      {"emergent_power_entropy", r.emergent_power_entropy},
      {"dominant_center_agent", r.dominant_center_agent},
      {"dominant_center_share", r.dominant_center_share},
      {"emergent_power_weights", Json(r.emergent_power_weights)},
      {"final_states", matrix_json(r.final_states)},
      {"community_centroids", matrix_json(r.community_centroids)},
      {"final_weights", matrix_json(r.final_weights)},
      {"tangent_norm_history", Json(r.tangent_norm_history)},
      {"power_gini_history", Json(r.power_gini_history)},
      {"lyapunov_history", Json(r.lyapunov_history)},
      {"state_trajectories", return_trajectories ? tensor3_json(r.state_trajectories) : Json::array()},
  });
}

inline Json algebra_identity_json(const klimax::fock::AlgebraIdentityReport& r) {
  return Json::object({
      {"max_adjoint_residual", r.max_adjoint_residual},
      {"max_relation_residual", r.max_relation_residual},
      {"creation_commutator_norm", r.creation_commutator_norm},
      {"vacuum_annihilation_norm", r.vacuum_annihilation_norm},
      {"identities_hold", r.identities_hold},
  });
}

inline Json norm_comparison_json(const klimax::fock::NormComparisonReport& r) {
  return Json::object({
      {"overlap_fidelity", r.overlap_fidelity},
      {"trace_distance", r.trace_distance},
      {"commutator_clash_norm", r.commutator_clash_norm},
      {"vacuum_silence_a", r.vacuum_silence_a},
      {"vacuum_silence_b", r.vacuum_silence_b},
      {"complexity_a", r.complexity_a},
      {"complexity_b", r.complexity_b},
      {"compatible_manifestations", r.compatible_manifestations},
  });
}

inline Json quotient_summary_json(const klimax::fock::QuotientReport& r) {
  return Json::object({
      {"retained_norm_sq", r.retained_norm_sq},
      {"quotient_distortion", r.quotient_distortion},
      {"complexity_before", r.complexity_before},
      {"complexity_after", r.complexity_after},
      {"entropy_before", r.entropy_before},
      {"entropy_after", r.entropy_after},
      {"fidelity_to_original", r.fidelity_to_original},
  });
}

inline Json dual_layer_norm_json(const klimax::normflow::DualLayerNormReport& r,
                                 bool return_series) {
  return Json::object({
      {"regime_classification", r.regime_classification},
      {"norm_manifested", r.norm_manifested},
      {"crystallization_step", r.crystallization_step},
      {"relational_coherence", r.relational_coherence},
      {"relational_manifestational_fidelity", r.relational_manifestational_fidelity},
      {"surface_compliance", r.surface_compliance},
      {"living_legitimacy", r.living_legitimacy},
      {"schism_gap", r.schism_gap},
      {"generative_colonization_index", r.generative_colonization_index},
      {"emergent_power_gini", r.emergent_power_gini},
      {"fock_vacuum_silence", r.fock_vacuum_silence},
      {"fock_symbolic_complexity", r.fock_symbolic_complexity},
      {"quotient_info_loss", r.quotient_info_loss},
      {"human_ai_alignment_overlap", r.human_ai_alignment_overlap},
      {"minority_preservation_floor", r.minority_preservation_floor},
      {"fidelity_series", return_series ? Json(r.fidelity_series) : Json::array()},
      {"coherence_series", return_series ? Json(r.coherence_series) : Json::array()},
      {"schism_series", return_series ? Json(r.schism_series) : Json::array()},
  });
}

inline Json urban_migration_json(const klimax::normflow::UrbanScaleMigrationReport& r) {
  return Json::object({
      {"source_scale", r.source_scale},
      {"scale_names", Json(r.scale_names)},
      {"steady_norm_amplitude", Json(r.steady_norm_amplitude)},
      {"migration_efficiency", Json(r.migration_efficiency)},
      {"rg_effective_scaling_exponent", Json(r.rg_effective_scaling_exponent)},
      {"scale_rg_class", Json(r.scale_rg_class)},
      {"cross_scale_frustration_index", r.cross_scale_frustration_index},
      {"overall_norm_coherence", r.overall_norm_coherence},
      {"upward_vs_downward_asymmetry", r.upward_vs_downward_asymmetry},
      {"scale_to_scale_migration_matrix", matrix_json(r.scale_to_scale_migration_matrix)},
  });
}

inline Json reflexive_meta_norm_json(const klimax::normflow::ReflexiveMetaNormReport& r) {
  return Json::object({
      {"instruction_data_timescale_ratio", r.instruction_data_timescale_ratio},
      {"effective_meta_rank", r.effective_meta_rank},
      {"rule_rewrite_activity", r.rule_rewrite_activity},
      {"ossification_lock_index", r.ossification_lock_index},
      {"unified_coherence", r.unified_coherence},
      {"meta_structure_emerged", r.meta_structure_emerged},
      {"reflexive_regime", r.reflexive_regime},
  });
}

inline Json dynamical_induction_json(const klimax::induce::DynamicalNormInductionReport& r) {
  return Json::object({
      {"n_steps", r.n_steps},
      {"dim", r.dim},
      {"one_step_r2", r.one_step_r2},
      {"slow_mode_eigenvalue", r.slow_mode_eigenvalue},
      {"fast_mode_eigenvalue", r.fast_mode_eigenvalue},
      {"timescale_separation_ratio", r.timescale_separation_ratio},
      {"restoring_force_strength", r.restoring_force_strength},
      {"restoring_asymmetry_score", r.restoring_asymmetry_score},
      {"fourth_channel_drift_max", r.fourth_channel_drift_max},
      {"fourth_channel_drift_mean", r.fourth_channel_drift_mean},
      {"detected_rule_shift_epochs", Json(r.detected_rule_shift_epochs)},
      {"candidate_meta_structure_basis", Json(r.candidate_meta_structure_basis)},
      {"epoch_drift_series", Json(r.epoch_drift_series)},
      {"induced_classification", r.induced_classification},
  });
}

inline Json generative_induction_json(const klimax::induce::GenerativeNormInductionReport& r) {
  return Json::object({
      {"converged", r.converged},
      {"iterations", r.iterations},
      {"log_likelihood", r.log_likelihood},
      {"kl_from_baseline", r.kl_from_baseline},
      {"feature_match_error", r.feature_match_error},
      {"identifiable_rank", r.identifiable_rank},
      {"fisher_condition_number", r.fisher_condition_number},
      {"ambiguity_radius", r.ambiguity_radius},
      {"sloppy_direction_fraction", r.sloppy_direction_fraction},
      {"requires_perturbation_or_sanction_evidence", r.requires_perturbation_or_sanction_evidence},
      {"maxent_weights", Json(r.maxent_weights)},
      {"induced_distribution", Json(r.induced_distribution)},
      {"fisher_eigenvalues", Json(r.fisher_eigenvalues)},
      {"sloppy_eigenvector", Json(r.sloppy_eigenvector)},
      {"epistemic_status", r.epistemic_status},
  });
}

inline Json enforcement_report_json(const klimax::induce::EnforcementDiscriminationReport& r) {
  return Json::object({
      {"deviation_peer_corr", r.deviation_peer_corr},
      {"deviation_restoration_corr", r.deviation_restoration_corr},
      {"exit_openness_rate", r.exit_openness_rate},
      {"sanction_asymmetry", r.sanction_asymmetry},
      {"enforcement_signature", r.enforcement_signature},
  });
}

// ============================================================================
// Shared Fock Space & Signature Parsing Helper (Ops 6 & 7)
// ============================================================================

struct ParsedFockInput {
  klimax::fock::FockSpace space;
  klimax::fock::RelationalSignature sig;
};

inline ParsedFockInput parse_fock_input(const Json& req, const char* op_name) {
  const int vocab_dim = json_required_int(req, "vocab_dim");
  const int max_degree = json_required_int(req, "max_degree");
  const auto stats = parse_fock_stats(json_string(req, "stats", "free"));

  const Json* op_j = req.find("order_param");
  if (!op_j || op_j->is_null()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name + ": missing required 'order_param'");
  }
  const auto order_param = parse_double_vec(*op_j, "order_param");
  if (static_cast<int>(order_param.size()) != vocab_dim) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name +
        ": 'order_param' length must equal 'vocab_dim'");
  }

  std::vector<std::vector<double>> coupling;
  const Json* coup_j = req.find("coupling_matrix");
  if (!coup_j) coup_j = req.find("coupling");
  if (coup_j && !coup_j->is_null()) {
    coupling = parse_double_matrix(*coup_j, "coupling_matrix");
    if (!coupling.empty()) {
      if (static_cast<int>(coupling.size()) != vocab_dim) {
        throw std::invalid_argument(
            std::string("science::multiscale_norms::") + op_name +
            ": 'coupling_matrix' row count must equal 'vocab_dim'");
      }
      for (const auto& row : coupling) {
        if (static_cast<int>(row.size()) != vocab_dim) {
          throw std::invalid_argument(
              std::string("science::multiscale_norms::") + op_name +
              ": 'coupling_matrix' must be square matching 'vocab_dim'");
        }
      }
    }
  }

  double alpha_art = 1.0;
  if (const Json* a_j = req.find("alpha_art")) {
    alpha_art = require_finite(a_j->as_number(), "alpha_art");
  } else if (const Json* a2_j = req.find("articulation_strength")) {
    alpha_art = require_finite(a2_j->as_number(), "articulation_strength");
  }
  if (alpha_art < 0.0) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name + ": 'alpha_art' must be >= 0");
  }

  std::vector<double> center_bias;
  if (const Json* cb_j = req.find("center_bias"); cb_j && !cb_j->is_null()) {
    center_bias = parse_double_vec(*cb_j, "center_bias");
    if (!center_bias.empty() && static_cast<int>(center_bias.size()) != vocab_dim) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms::") + op_name +
          ": 'center_bias' length must equal 'vocab_dim'");
    }
  }

  ParsedFockInput out;
  out.space = klimax::fock::make_fock_space(vocab_dim, max_degree, stats);
  out.sig.order_param = order_param;
  out.sig.coupling = std::move(coupling);
  out.sig.articulation_strength = alpha_art;
  out.sig.center_bias = std::move(center_bias);
  return out;
}

inline std::vector<klimax::induce::EnforcementEpisode> parse_enforcement_episodes(
    const Json& arr, const char* op_name) {
  if (!arr.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name + ": 'episodes' must be an array");
  }
  std::vector<klimax::induce::EnforcementEpisode> eps;
  eps.reserve(arr.size());
  for (const auto& el : arr.as_array()) {
    if (!el.is_object()) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms::") + op_name +
          ": each entry in 'episodes' must be an object");
    }
    klimax::induce::EnforcementEpisode ep;
    ep.deviation_magnitude = json_required_double(el, "deviation_magnitude");
    ep.peer_response_intensity = json_required_double(el, "peer_response_intensity");
    ep.self_correction_next_step = json_required_double(el, "self_correction_next_step");
    ep.exit_attempted = json_double(el, "exit_attempted", 0.0);
    if (ep.deviation_magnitude < 0.0 || ep.peer_response_intensity < 0.0) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms::") + op_name +
          ": deviation_magnitude and peer_response_intensity must be >= 0");
    }
    if (ep.exit_attempted < 0.0 || ep.exit_attempted > 1.0) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms::") + op_name +
          ": exit_attempted must lie in [0, 1]");
    }
    eps.push_back(ep);
  }
  return eps;
}

inline std::vector<std::vector<double>> parse_rectangular_matrix(
    const Json& req, const char* key, const char* op_name, std::size_t min_rows,
    std::size_t min_cols) {
  const Json* j = req.find(key);
  if (!j || j->is_null()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name + ": missing required '" + key + "'");
  }
  auto mat = parse_double_matrix(*j, key);
  if (mat.size() < min_rows) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name + ": '" + key +
        "' requires at least " + std::to_string(min_rows) + " row(s)");
  }
  const std::size_t cols = mat[0].size();
  if (cols < min_cols) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name + ": '" + key +
        "' requires at least " + std::to_string(min_cols) + " column(s)");
  }
  for (const auto& row : mat) {
    if (row.size() != cols) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms::") + op_name + ": '" + key +
          "' must be rectangular (uniform row length)");
    }
  }
  return mat;
}

inline klimax::registers::EndogenousOperatorMode parse_endogenous_operator_mode(
    const std::string& raw) {
  const std::string s = lower_copy(raw);
  if (s == "horizon_shift" || s == "horizonshift" || s == "horizon-shift" || s == "horizon") {
    return klimax::registers::EndogenousOperatorMode::HorizonShift;
  }
  if (s == "interpretive_capture" || s == "interpretivecapture" ||
      s == "interpretive-capture" || s == "capture") {
    return klimax::registers::EndogenousOperatorMode::InterpretiveCapture;
  }
  if (s == "full_coupled_4d" || s == "fullcoupled4d" || s == "full-coupled-4d" ||
      s == "coupled_4d" || s == "4d") {
    return klimax::registers::EndogenousOperatorMode::FullCoupled4D;
  }
  throw std::invalid_argument(
      "science::multiscale_norms: unknown endogenous operator mode '" + raw +
      "' (expected 'horizon_shift', 'interpretive_capture', or 'full_coupled_4d')");
}

inline std::vector<std::string> parse_string_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: expected string array for '") + field_name + "'");
  }
  std::vector<std::string> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    if (!el.is_string()) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms: expected string element in '") + field_name + "'");
    }
    out.push_back(el.as_string());
  }
  return out;
}

inline std::vector<std::pair<int, int>> parse_int_edge_list(const Json& j,
                                                            const char* field_name,
                                                            int n_nodes,
                                                            const char* op_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms::") + op_name + ": '" + field_name + "' must be an array");
  }
  std::vector<std::pair<int, int>> edges;
  edges.reserve(j.size());
  for (const auto& el : j.as_array()) {
    const auto pair = parse_int_vec(el, field_name);
    if (pair.size() != 2) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms::") + op_name + ": each edge in '" +
          field_name + "' must have length 2");
    }
    if (pair[0] < 0 || pair[0] >= n_nodes || pair[1] < 0 || pair[1] >= n_nodes) {
      throw std::invalid_argument(
          std::string("science::multiscale_norms::") + op_name + ": edge endpoint out of range [0, " +
          std::to_string(n_nodes) + ")");
    }
    edges.emplace_back(pair[0], pair[1]);
  }
  return edges;
}

inline Json manifesture_thresholds_json(const klimax::registers::ManifestureThresholds& th) {
  return Json::object({
      {"is_retentive", th.is_retentive},
      {"m_minus", th.m_minus},
      {"m_u", th.m_u},
      {"m_plus", th.m_plus},
      {"m_s", th.m_s},
      {"F_cryst", th.F_cryst},
      {"F_diss", th.F_diss},
      {"FM_prime_ms", th.FM_prime_ms},
  });
}

inline Json situated_initiality_json(const klimax::registers::SituatedInitialityReport& r) {
  return Json::object({
      {"n_occasions", r.n_occasions},
      {"is_dag", r.is_dag},
      {"certified_set", Json(r.certified_set)},
      {"minimal_antichain", Json(r.minimal_antichain)},
      {"has_concurrent_onsets", r.has_concurrent_onsets},
      {"covering_holds", r.covering_holds},
      {"is_antichain", r.is_antichain},
      {"n_certified", r.n_certified},
      {"n_minimal", r.n_minimal},
      {"n_incomparable_minimal_pairs", r.n_incomparable_minimal_pairs},
      {"topological_order", Json(r.topological_order)},
  });
}

inline Json procedural_holonomy_json(const klimax::registers::ProceduralHolonomyReport& r) {
  return Json::object({
      {"initial_state", Json(r.initial_state)},
      {"path1_terminal", Json(r.path1_terminal)},
      {"path2_terminal", Json(r.path2_terminal)},
      {"holonomy", Json(r.holonomy)},
      {"holonomy_norm", r.holonomy_norm},
      {"manifesture_diff_norm", r.manifesture_diff_norm},
      {"identical_terminal_manifesture", r.identical_terminal_manifesture},
      {"has_nonzero_holonomy", r.has_nonzero_holonomy},
  });
}

inline Json sheaf_frustration_json(const klimax::registers::SheafFrustrationReport& r) {
  return Json::object({
      {"n_nodes", r.n_nodes},
      {"n_edges", r.n_edges},
      {"stalk_dim", r.stalk_dim},
      {"frustration_energy", r.frustration_energy},
      {"laplacian_quadratic_energy", r.laplacian_quadratic_energy},
      {"coboundary_residual_norm", r.coboundary_residual_norm},
      {"is_global_section", r.is_global_section},
      {"coboundary_vector", Json(r.coboundary_vector)},
      {"edge_disagreement_norms", Json(r.edge_disagreement_norms)},
      {"sheaf_laplacian", matrix_json(r.sheaf_laplacian)},
  });
}

inline Json interpreter_commutator_json(const klimax::registers::InterpreterCommutatorReport& r) {
  return Json::object({
      {"state_ab", Json(std::vector<double>(r.state_ab.begin(), r.state_ab.end()))},
      {"state_ba", Json(std::vector<double>(r.state_ba.begin(), r.state_ba.end()))},
      {"commutator_vec", Json(std::vector<double>(r.commutator_vec.begin(), r.commutator_vec.end()))},
      {"analytical_commutator_vec",
       Json(std::vector<double>(r.analytical_commutator_vec.begin(), r.analytical_commutator_vec.end()))},
      {"commutator_norm", r.commutator_norm},
      {"analytical_residual_norm", r.analytical_residual_norm},
      {"noncommuting", r.noncommuting},
  });
}

inline Json principal_recognition_json(const klimax::registers::PrincipalRecognitionReport& r) {
  return Json::object({
      {"n_instances", r.n_instances},
      {"n_principals", r.n_principals},
      {"raw_instance_share", r.raw_instance_share},
      {"principal_weighted_score", r.principal_weighted_score},
      {"sybil_inflation_gap", r.sybil_inflation_gap},
      {"abs_sybil_gap", r.abs_sybil_gap},
      {"max_clones_per_principal", r.max_clones_per_principal},
      {"principal_ids_sorted", Json(r.principal_ids_sorted)},
      {"principal_instance_counts", Json(r.principal_instance_counts)},
      {"principal_endorsement_rates", Json(r.principal_endorsement_rates)},
      {"normalized_principal_weights", Json(r.normalized_principal_weights)},
  });
}

inline Json coformation_report_json(const klimax::registers::CoformationReport& r,
                                    bool return_series) {
  return Json::object({
      {"r0", r.r0},
      {"unseeded_equilibrium",
       Json(std::vector<double>{r.unseeded_equilibrium[0], r.unseeded_equilibrium[1]})},
      {"seeded_equilibrium",
       Json(std::vector<double>{r.seeded_equilibrium[0], r.seeded_equilibrium[1]})},
      {"peer_equilibrium_u", r.peer_equilibrium_u},
      {"dulac_max_divergence", r.dulac_max_divergence},
      {"terminal_state", Json(std::vector<double>{r.terminal_state[0], r.terminal_state[1]})},
      {"terminal_error_to_active_eq", r.terminal_error_to_active_eq},
      {"max_state_norm", r.max_state_norm},
      {"regime_classification", r.regime_classification},
      {"t_series", return_series ? Json(r.t_series) : Json::array()},
      {"u_series", return_series ? Json(r.u_series) : Json::array()},
      {"v_series", return_series ? Json(r.v_series) : Json::array()},
  });
}

inline Json separated_rm_report_json(const klimax::registers::SeparatedRMReport& r,
                                     bool return_series) {
  return Json::object({
      {"thresholds", manifesture_thresholds_json(r.thresholds)},
      {"g_crit", r.g_crit},
      {"r_tacit", r.r_tacit},
      {"terminal_r", r.terminal_r},
      {"terminal_m", r.terminal_m},
      {"upward_forcing_terminal", r.upward_forcing_terminal},
      {"downward_forcing_terminal", r.downward_forcing_terminal},
      {"rhs_residual_norm", r.rhs_residual_norm},
      {"zombie_distance_from_ms", r.zombie_distance_from_ms},
      {"regime_classification", r.regime_classification},
      {"t_series", return_series ? Json(r.t_series) : Json::array()},
      {"r_series", return_series ? Json(r.r_series) : Json::array()},
      {"m_series", return_series ? Json(r.m_series) : Json::array()},
  });
}

inline Json hopf_contestation_report_json(const klimax::registers::HopfContestationReport& r,
                                          bool return_series) {
  return Json::object({
      {"mu_H", r.mu_H},
      {"hopf_condition_holds", r.hopf_condition_holds},
      {"omega0", r.omega0},
      {"transversality", r.transversality},
      {"first_lyapunov_ell1", r.first_lyapunov_ell1},
      {"unique_eq_rhs", r.unique_eq_rhs},
      {"global_unique_equilibrium_holds", r.global_unique_equilibrium_holds},
      {"terminal_r", r.terminal_r},
      {"terminal_m", r.terminal_m},
      {"terminal_norm", r.terminal_norm},
      {"asymptotic_r_amplitude", r.asymptotic_r_amplitude},
      {"asymptotic_m_amplitude", r.asymptotic_m_amplitude},
      {"estimated_period", r.estimated_period},
      {"n_oscillation_cycles", r.n_oscillation_cycles},
      {"regime_classification", r.regime_classification},
      {"t_series", return_series ? Json(r.t_series) : Json::array()},
      {"r_series", return_series ? Json(r.r_series) : Json::array()},
      {"m_series", return_series ? Json(r.m_series) : Json::array()},
  });
}

inline Json endogenous_operator_report_json(const klimax::registers::EndogenousOperatorReport& r,
                                            bool return_series) {
  return Json::object({
      {"mode", r.mode_name},
      {"thresholds", manifesture_thresholds_json(r.thresholds)},
      {"theta_cryst", r.theta_cryst},
      {"t_hor_exact", r.t_hor_exact},
      {"theta_formula_max_error", r.theta_formula_max_error},
      {"m_eq", r.m_eq},
      {"chi_cap", r.chi_cap},
      {"chi_eq", r.chi_eq},
      {"echo_eigenvalue_1", r.echo_eigenvalue_1},
      {"echo_eigenvalue_2", r.echo_eigenvalue_2},
      {"invariant_rectangle_holds", r.invariant_rectangle_holds},
      {"terminal_r1", r.terminal_r1},
      {"terminal_r2", r.terminal_r2},
      {"terminal_m", r.terminal_m},
      {"terminal_theta", r.terminal_theta},
      {"terminal_projection", r.terminal_projection},
      {"kernel_blindness_terminal", r.kernel_blindness_terminal},
      {"regime_classification", r.regime_classification},
      {"t_series", return_series ? Json(r.t_series) : Json::array()},
      {"r1_series", return_series ? Json(r.r1_series) : Json::array()},
      {"r2_series", return_series ? Json(r.r2_series) : Json::array()},
      {"m_series", return_series ? Json(r.m_series) : Json::array()},
      {"theta_series", return_series ? Json(r.theta_series) : Json::array()},
  });
}

inline Json recognition_gate_report_json(const klimax::registers::RecognitionGateReport& r,
                                         bool return_series) {
  return Json::object({
      {"max_public_m_difference", r.max_public_m_difference},
      {"max_filter_y_difference", r.max_filter_y_difference},
      {"max_hidden_r2_difference", r.max_hidden_r2_difference},
      {"observational_equivalence_holds", r.observational_equivalence_holds},
      {"has_direct_crossing", r.has_direct_crossing},
      {"t_direct", r.has_direct_crossing ? Json(r.t_direct) : Json(nullptr)},
      {"has_raw_quorum", r.has_raw_quorum},
      {"t_raw_quorum", r.has_raw_quorum ? Json(r.t_raw_quorum) : Json(nullptr)},
      {"certified", r.certified},
      {"t_certified", r.certified ? Json(r.t_certified) : Json(nullptr)},
      {"dwell_lag", r.dwell_lag},
      {"terminal_r1", r.terminal_r1},
      {"terminal_m", r.terminal_m},
      {"terminal_r2_a", r.terminal_r2_a},
      {"terminal_r2_b", r.terminal_r2_b},
      {"terminal_filter_y", Json(r.terminal_filter_y)},
      {"transient_audit_run", r.transient_audit_run},
      {"transient_false_certified", r.transient_false_certified},
      {"transient_certified_time",
       r.transient_false_certified ? Json(r.transient_certified_time) : Json(nullptr)},
      {"transient_terminal_m", r.transient_terminal_m},
      {"t_series", return_series ? Json(r.t_series) : Json::array()},
      {"m_series", return_series ? Json(r.m_series) : Json::array()},
      {"r2_a_series", return_series ? Json(r.r2_a_series) : Json::array()},
      {"r2_b_series", return_series ? Json(r.r2_b_series) : Json::array()},
      {"y_series", return_series ? matrix_json(r.y_series) : Json::array()},
  });
}

// ============================================================================
// Snowball-Cycle Holonomy & Empirical Trajectory Parsers/Serializers
// (klimax::cycles, ADR 0197)
// ============================================================================

inline Json finite_or_null(double x) {
  return std::isfinite(x) ? Json(x) : Json(nullptr);
}

inline double finite_or_zero(double x) {
  return std::isfinite(x) ? x : 0.0;
}

inline Json vec_json(const std::vector<double>& v) {
  Json arr = Json::array();
  for (double x : v) arr.push(finite_or_zero(x));
  return arr;
}

inline Json int_vec_json(const std::vector<int>& v) {
  Json arr = Json::array();
  for (int x : v) arr.push(Json(x));
  return arr;
}

inline Json safe_matrix_json(const std::vector<std::vector<double>>& mat) {
  Json arr = Json::array();
  for (const auto& row : mat) arr.push(vec_json(row));
  return arr;
}

inline std::string snowball_verdict_str(klimax::cycles::SnowballVerdict v) {
  switch (v) {
    case klimax::cycles::SnowballVerdict::ReversibleOrNull: return "ReversibleOrNull";
    case klimax::cycles::SnowballVerdict::OscillatoryNoRatchet: return "OscillatoryNoRatchet";
    case klimax::cycles::SnowballVerdict::TransientAmplifying: return "TransientAmplifying";
    case klimax::cycles::SnowballVerdict::ConfirmedSnowballRatchet:
      return "ConfirmedSnowballRatchet";
  }
  return "ReversibleOrNull";
}

inline std::string intervention_feasibility_str(klimax::cycles::InterventionFeasibility f) {
  switch (f) {
    case klimax::cycles::InterventionFeasibility::NotEvaluated: return "NotEvaluated";
    case klimax::cycles::InterventionFeasibility::AlreadyStable: return "AlreadyStable";
    case klimax::cycles::InterventionFeasibility::FeasibleBeforeIrreversibility:
      return "FeasibleBeforeIrreversibility";
    case klimax::cycles::InterventionFeasibility::InsufficientRunway: return "InsufficientRunway";
    case klimax::cycles::InterventionFeasibility::CannotStabilize: return "CannotStabilize";
  }
  return "NotEvaluated";
}

inline std::vector<double> parse_flat_matrix_or_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::multiscale_norms: expected array for '") + field_name + "'");
  }
  std::vector<double> out;
  if (j.size() > 0 && j.as_array()[0].is_array()) {
    const auto mat = parse_double_matrix(j, field_name);
    const std::size_t rows = mat.size();
    for (const auto& r : mat) {
      if (r.size() != rows) {
        throw std::invalid_argument(
            std::string("science::multiscale_norms: matrix '") + field_name + "' must be square");
      }
      out.insert(out.end(), r.begin(), r.end());
    }
    return out;
  }
  return parse_double_vec(j, field_name);
}

inline Json cycle_circulation_json(const klimax::cycles::CycleCirculationReport& rep) {
  Json cyc_arr = Json::array();
  for (const auto& c : rep.cycles) {
    cyc_arr.push(Json::object({
        {"vertices", int_vec_json(c.vertices)},
        {"edge_indices", int_vec_json(c.edge_indices)},
        {"edge_signs", int_vec_json(c.edge_signs)},
        {"length", Json(c.length)},
        {"circulation", Json(finite_or_zero(c.circulation))},
        {"mean_edge_pumping", Json(finite_or_zero(c.mean_edge_pumping))},
        {"is_directed_cycle", Json(c.is_directed_cycle)},
        {"is_snowball_cycle", Json(c.is_snowball_cycle)},
    }));
  }
  Json curl_arr = Json::array();
  for (const auto& tc : rep.two_cell_curls) {
    curl_arr.push(Json::object({
        {"vertices", int_vec_json(tc.vertices)},
        {"stokes_curl", Json(finite_or_zero(tc.stokes_curl))},
        {"boundary_complete", Json(tc.boundary_complete)},
    }));
  }
  return Json::object({
      {"ok", Json(rep.ok)},
      {"mode", Json("circulation")},
      {"used_exact_johnson", Json(rep.used_exact_johnson)},
      {"truncated", Json(rep.truncated)},
      {"n_vertices", Json(rep.n_vertices)},
      {"n_edges", Json(rep.n_edges)},
      {"n_components", Json(rep.n_components)},
      {"first_betti_number", Json(rep.first_betti_number)},
      {"scalar_potential", vec_json(rep.scalar_potential)},
      {"gradient_component", vec_json(rep.gradient_component)},
      {"non_gradient_component", vec_json(rep.non_gradient_component)},
      {"total_omega_norm", Json(finite_or_zero(rep.total_omega_norm))},
      {"gradient_norm", Json(finite_or_zero(rep.gradient_norm))},
      {"non_gradient_norm", Json(finite_or_zero(rep.non_gradient_norm))},
      {"non_conservative_fraction", Json(finite_or_zero(rep.non_conservative_fraction))},
      {"orthogonality_residual", Json(finite_or_zero(rep.orthogonality_residual))},
      {"n_snowball_cycles", Json(rep.n_snowball_cycles)},
      {"max_circulation", Json(finite_or_zero(rep.max_circulation))},
      {"max_abs_curl", Json(finite_or_zero(rep.max_abs_curl))},
      {"dominant_cycle_index", Json(rep.dominant_cycle_index)},
      {"cycles", std::move(cyc_arr)},
      {"two_cell_curls", std::move(curl_arr)},
  });
}

inline Json complex_json(const std::complex<double>& z) {
  return Json::object({
      {"real", Json(finite_or_zero(z.real()))},
      {"imag", Json(finite_or_zero(z.imag()))},
      {"abs", Json(finite_or_zero(std::abs(z)))},
      {"arg", Json(finite_or_zero(std::arg(z)))},
  });
}

inline Json nonhermitian_holonomy_json(const klimax::cycles::NonHermitianHolonomyReport& rep) {
  std::vector<double> m_real, m_imag;
  m_real.reserve(rep.monodromy_matrix.size());
  m_imag.reserve(rep.monodromy_matrix.size());
  for (const auto& z : rep.monodromy_matrix) {
    m_real.push_back(finite_or_zero(z.real()));
    m_imag.push_back(finite_or_zero(z.imag()));
  }
  Json eigs = Json::array();
  for (const auto& z : rep.eigenvalues) eigs.push(complex_json(z));
  return Json::object({
      {"ok", Json(rep.ok)},
      {"mode", Json("holonomy")},
      {"dim", Json(rep.dim)},
      {"cycle_length", Json(rep.cycle_length)},
      {"monodromy_real", vec_json(m_real)},
      {"monodromy_imag", vec_json(m_imag)},
      {"eigenvalues", std::move(eigs)},
      {"leading_eigenvalue", complex_json(rep.leading_eigenvalue)},
      {"spectral_radius", Json(finite_or_zero(rep.spectral_radius))},
      {"floquet_exponent", finite_or_null(rep.floquet_exponent)},
      {"is_exponential_snowball", Json(rep.is_exponential_snowball)},
      {"monodromy_phase", Json(finite_or_zero(rep.monodromy_phase))},
      {"pancharatnam_phase", Json(finite_or_zero(rep.pancharatnam_phase))},
      {"pancharatnam_visibility", Json(finite_or_zero(rep.pancharatnam_visibility))},
      {"pancharatnam_well_defined", Json(rep.pancharatnam_well_defined)},
      {"petermann_factor", finite_or_null(rep.petermann_factor)},
      {"near_exceptional_point", Json(rep.near_exceptional_point)},
      {"normality_defect", Json(finite_or_zero(rep.normality_defect))},
      {"transient_power_norms", vec_json(rep.transient_power_norms)},
      {"max_transient_norm", Json(finite_or_zero(rep.max_transient_norm))},
      {"peak_transient_power", Json(rep.peak_transient_power)},
      {"transient_snowball_risk", Json(rep.transient_snowball_risk)},
  });
}

inline Json schnakenberg_json(const klimax::cycles::SchnakenbergReport& rep) {
  Json cyc_arr = Json::array();
  for (const auto& c : rep.cycles) {
    cyc_arr.push(Json::object({
        {"vertices", int_vec_json(c.vertices)},
        {"affinity", Json(finite_or_zero(c.affinity))},
        {"net_current", Json(finite_or_zero(c.net_current))},
        {"entropy_production_rate", Json(finite_or_zero(c.entropy_production_rate))},
        {"is_driven_ratchet", Json(c.is_driven_ratchet)},
    }));
  }
  return Json::object({
      {"ok", Json(rep.ok)},
      {"mode", Json("schnakenberg")},
      {"n_states", Json(rep.n_states)},
      {"n_bidirectional_edges", Json(rep.n_bidirectional_edges)},
      {"stationary_distribution", vec_json(rep.stationary_distribution)},
      {"stationarity_residual", Json(finite_or_zero(rep.stationarity_residual))},
      {"total_entropy_production_rate", Json(finite_or_zero(rep.total_entropy_production_rate))},
      {"cycle_sum_entropy_production", Json(finite_or_zero(rep.cycle_sum_entropy_production))},
      {"schnakenberg_identity_residual", Json(finite_or_zero(rep.schnakenberg_identity_residual))},
      {"detailed_balance_violation", Json(finite_or_zero(rep.detailed_balance_violation))},
      {"max_abs_affinity", Json(finite_or_zero(rep.max_abs_affinity))},
      {"satisfies_detailed_balance", Json(rep.satisfies_detailed_balance)},
      {"cycles", std::move(cyc_arr)},
  });
}

inline Json early_intervention_json(const klimax::cycles::EarlyInterventionReport& rep) {
  Json edges = Json::array();
  for (const auto& e : rep.ranked_edges) {
    edges.push(Json::object({
        {"edge_index", Json(e.edge_index)},
        {"from", Json(e.from)},
        {"to", Json(e.to)},
        {"intervention_cost", Json(finite_or_zero(e.intervention_cost))},
        {"total_cycle_participation", Json(e.total_cycle_participation)},
        {"snowball_cycle_participation", Json(e.snowball_cycle_participation)},
        {"cycle_gain_elasticity", Json(finite_or_zero(e.cycle_gain_elasticity))},
        {"total_excess_reduction", Json(finite_or_zero(e.total_excess_reduction))},
        {"damping_leverage_per_cost", Json(finite_or_zero(e.damping_leverage_per_cost))},
        {"selected_for_intervention", Json(e.selected_for_intervention)},
    }));
  }
  return Json::object({
      {"ok", Json(rep.ok)},
      {"mode", Json("intervention")},
      {"used_exact_subset_search", Json(rep.used_exact_subset_search)},
      {"all_cycles_stabilized", Json(rep.all_cycles_stabilized)},
      {"n_cycles_total", Json(rep.n_cycles_total)},
      {"n_snowball_cycles_before", Json(rep.n_snowball_cycles_before)},
      {"n_snowball_cycles_after", Json(rep.n_snowball_cycles_after)},
      {"max_cycle_gain_before", Json(finite_or_zero(rep.max_cycle_gain_before))},
      {"max_cycle_gain_after", Json(finite_or_zero(rep.max_cycle_gain_after))},
      {"max_circulation_before", Json(finite_or_zero(rep.max_circulation_before))},
      {"max_circulation_after", Json(finite_or_zero(rep.max_circulation_after))},
      {"ranked_edges", std::move(edges)},
      {"selected_edge_indices", int_vec_json(rep.selected_edge_indices)},
      {"total_intervention_cost", Json(finite_or_zero(rep.total_intervention_cost))},
      {"runway_margin", Json(finite_or_zero(rep.runway_margin))},
      {"feasibility", Json(intervention_feasibility_str(rep.feasibility))},
  });
}

inline Json trajectory_snowball_json(const klimax::cycles::TrajectorySnowballReport& rep) {
  Json loops = Json::array();
  for (const auto& lp : rep.loops) {
    loops.push(Json::object({
        {"start_index", Json(lp.start_index)},
        {"end_index", Json(lp.end_index)},
        {"length", Json(lp.length)},
        {"duration", Json(finite_or_zero(lp.duration))},
        {"closure_distance", Json(finite_or_zero(lp.closure_distance))},
        {"secular_damage_delta", Json(finite_or_zero(lp.secular_damage_delta))},
        {"loop_levy_frobenius", Json(finite_or_zero(lp.loop_levy_frobenius))},
        {"dominant_plane_area", Json(finite_or_zero(lp.dominant_plane_area))},
        {"amplification_ratio", Json(finite_or_zero(lp.amplification_ratio))},
    }));
  }
  return Json::object({
      {"ok", Json(rep.ok)},
      {"n_samples", Json(rep.n_samples)},
      {"dim", Json(rep.dim)},
      {"levy_area_matrix", safe_matrix_json(rep.levy_area_matrix)},
      {"circulation_frobenius", Json(finite_or_zero(rep.circulation_frobenius))},
      {"dominant_plane_i", Json(rep.dominant_plane_i)},
      {"dominant_plane_j", Json(rep.dominant_plane_j)},
      {"dominant_plane_area", Json(finite_or_zero(rep.dominant_plane_area))},
      {"dominant_winding_angle", Json(finite_or_zero(rep.dominant_winding_angle))},
      {"recurrence_radius_used", Json(finite_or_zero(rep.recurrence_radius_used))},
      {"n_loops", Json(rep.n_loops)},
      {"loops", std::move(loops)},
      {"mean_loop_duration", Json(finite_or_zero(rep.mean_loop_duration))},
      {"mean_loop_damage_delta", Json(finite_or_zero(rep.mean_loop_damage_delta))},
      {"mean_loop_amplification", Json(finite_or_zero(rep.mean_loop_amplification))},
      {"max_loop_amplification", Json(finite_or_zero(rep.max_loop_amplification))},
      {"damage_rate_per_time", Json(finite_or_zero(rep.damage_rate_per_time))},
      {"p_value_circulation", Json(finite_or_zero(rep.p_value_circulation))},
      {"p_value_secular_drift", Json(finite_or_zero(rep.p_value_secular_drift))},
      {"verdict", Json(snowball_verdict_str(rep.verdict))},
      {"already_irreversible", Json(rep.already_irreversible)},
      {"has_finite_lead_time", Json(rep.has_finite_lead_time)},
      {"remaining_cycles_to_crit",
       rep.remaining_cycles_to_crit.has_value() ? finite_or_null(*rep.remaining_cycles_to_crit)
                                                : Json(nullptr)},
      {"time_to_irreversibility",
       rep.time_to_irreversibility.has_value() ? finite_or_null(*rep.time_to_irreversibility)
                                               : Json(nullptr)},
  });
}

inline klimax::cycles::CycleCirculationConfig parse_cycle_circulation_config(const Json& co) {
  klimax::cycles::CycleCirculationConfig cfg;
  cfg.n_vertices = json_required_int(co, "n_vertices");
  cfg.snowball_threshold = json_double(co, "snowball_threshold", cfg.snowball_threshold);
  cfg.max_cycle_length = json_int(co, "max_cycle_length", cfg.max_cycle_length);
  cfg.max_cycles = json_int(co, "max_cycles", cfg.max_cycles);
  cfg.exact_johnson_vertex_limit =
      json_int(co, "exact_johnson_vertex_limit", cfg.exact_johnson_vertex_limit);
  if (cfg.n_vertices <= 0 || cfg.max_cycle_length < 0 || cfg.max_cycles <= 0 ||
      cfg.exact_johnson_vertex_limit <= 0) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: invalid circulation graph bounds");
  }

  const Json* ej = co.find("edges");
  if (!ej || !ej->is_array()) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: circulation requires array 'edges'");
  }
  cfg.edges.reserve(ej->size());
  for (const auto& item : ej->as_array()) {
    klimax::cycles::DirectedEdge e;
    if (item.is_object()) {
      e.from = json_required_int(item, "from");
      e.to = json_required_int(item, "to");
      e.weight = json_double(item, "weight", 0.0);
    } else if (item.is_array() && item.size() >= 2 && item.size() <= 3) {
      e.from = parse_exact_int(item.as_array()[0].as_number(), "edges[i][0]");
      e.to = parse_exact_int(item.as_array()[1].as_number(), "edges[i][1]");
      e.weight = (item.size() == 3)
                     ? require_finite(item.as_array()[2].as_number(), "edges[i][2]")
                     : 1.0;
    } else {
      throw std::invalid_argument(
          "science::multiscale_norms::detect_snowball_cycles: each edge must be {from, to, weight} or [from, to, weight]");
    }
    cfg.edges.push_back(e);
  }

  if (const Json* tcj = co.find("two_cells"); tcj && !tcj->is_null()) {
    if (!tcj->is_array()) {
      throw std::invalid_argument(
          "science::multiscale_norms::detect_snowball_cycles: 'two_cells' must be an array");
    }
    for (const auto& cell : tcj->as_array()) {
      klimax::cycles::TwoCell tc;
      if (cell.is_object()) {
        const Json* vj = cell.find("vertices");
        if (!vj) {
          throw std::invalid_argument(
              "science::multiscale_norms::detect_snowball_cycles: two_cell object requires 'vertices'");
        }
        tc.vertices = parse_int_vec(*vj, "two_cells.vertices");
      } else {
        tc.vertices = parse_int_vec(cell, "two_cells");
      }
      cfg.two_cells.push_back(std::move(tc));
    }
  }
  return cfg;
}

inline klimax::cycles::NonHermitianHolonomyConfig parse_holonomy_config(const Json& ho) {
  klimax::cycles::NonHermitianHolonomyConfig cfg;
  const Json* ej = ho.find("edges");
  if (!ej) ej = ho.find("transfer_matrices");
  if (!ej) ej = ho.find("edge_matrices");
  if (!ej || !ej->is_array() || ej->size() == 0) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: holonomy requires non-empty array 'edges'");
  }

  cfg.cycle_period = json_double(ho, "cycle_period", cfg.cycle_period);
  cfg.max_transient_powers = json_int(ho, "max_transient_powers", cfg.max_transient_powers);
  cfg.transient_surge_threshold =
      json_double(ho, "transient_surge_threshold", cfg.transient_surge_threshold);
  if (cfg.cycle_period <= 0.0 || cfg.max_transient_powers <= 0 ||
      cfg.transient_surge_threshold < 0.0) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: invalid holonomy parameters");
  }

  cfg.edges.reserve(ej->size());
  for (const auto& item : ej->as_array()) {
    klimax::cycles::EdgeTransferMatrix mat;
    if (item.is_object()) {
      const Json* rj = item.find("real_data");
      if (!rj) rj = item.find("real");
      if (!rj) {
        throw std::invalid_argument(
            "science::multiscale_norms::detect_snowball_cycles: holonomy edge object requires 'real_data'");
      }
      mat.real_data = parse_flat_matrix_or_vec(*rj, "real_data");
      const Json* ij = item.find("imag_data");
      if (!ij) ij = item.find("imag");
      if (ij && !ij->is_null()) {
        mat.imag_data = parse_flat_matrix_or_vec(*ij, "imag_data");
      }
    } else if (item.is_array()) {
      mat.real_data = parse_flat_matrix_or_vec(item, "edges[i]");
    } else {
      throw std::invalid_argument(
          "science::multiscale_norms::detect_snowball_cycles: invalid holonomy edge specification");
    }
    cfg.edges.push_back(std::move(mat));
  }

  if (const Json* dj = ho.find("dim"); dj) {
    cfg.dim = parse_exact_int(dj->as_number(), "dim");
  } else {
    const std::size_t dd = cfg.edges.front().real_data.size();
    const int d_est = static_cast<int>(std::llround(std::sqrt(static_cast<double>(dd))));
    if (d_est <= 0 || static_cast<std::size_t>(d_est * d_est) != dd) {
      throw std::invalid_argument(
          "science::multiscale_norms::detect_snowball_cycles: could not infer square matrix 'dim'");
    }
    cfg.dim = d_est;
  }
  return cfg;
}

inline klimax::cycles::SchnakenbergConfig parse_schnakenberg_config(const Json& so) {
  klimax::cycles::SchnakenbergConfig cfg;
  const Json* rj = so.find("rates");
  if (!rj || rj->is_null()) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: schnakenberg requires matrix 'rates'");
  }
  cfg.rates = parse_double_matrix(*rj, "rates");
  const int inferred_n = static_cast<int>(cfg.rates.size());
  cfg.n_states = json_int(so, "n_states", inferred_n);
  if (cfg.n_states <= 0 || cfg.n_states != inferred_n) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: 'n_states' must match 'rates' rows");
  }
  if (const Json* pj = so.find("stationary_distribution"); pj && !pj->is_null()) {
    cfg.stationary_distribution = parse_double_vec(*pj, "stationary_distribution");
  }
  cfg.rate_epsilon = json_double(so, "rate_epsilon", cfg.rate_epsilon);
  cfg.max_cycles = json_int(so, "max_cycles", cfg.max_cycles);
  if (cfg.rate_epsilon < 0.0 || cfg.max_cycles <= 0) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: invalid schnakenberg config");
  }
  return cfg;
}

inline klimax::cycles::EarlyInterventionConfig parse_early_intervention_config(const Json& io) {
  klimax::cycles::EarlyInterventionConfig cfg;
  cfg.n_vertices = json_required_int(io, "n_vertices");
  cfg.target_gain_threshold = json_double(io, "target_gain_threshold", cfg.target_gain_threshold);
  cfg.target_circulation_threshold =
      json_double(io, "target_circulation_threshold", cfg.target_circulation_threshold);
  cfg.intervention_time = json_double(io, "intervention_time", cfg.intervention_time);
  cfg.time_to_irreversibility =
      json_double(io, "time_to_irreversibility", cfg.time_to_irreversibility);
  cfg.exact_subset_edge_limit =
      json_int(io, "exact_subset_edge_limit", cfg.exact_subset_edge_limit);
  cfg.exact_johnson_vertex_limit =
      json_int(io, "exact_johnson_vertex_limit", cfg.exact_johnson_vertex_limit);
  cfg.max_cycles = json_int(io, "max_cycles", cfg.max_cycles);
  if (cfg.n_vertices <= 0 || cfg.target_gain_threshold <= 0.0 || cfg.max_cycles <= 0) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: invalid early_intervention bounds");
  }

  const Json* ej = io.find("edges");
  if (!ej || !ej->is_array()) {
    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: intervention requires array 'edges'");
  }
  cfg.edges.reserve(ej->size());
  for (const auto& item : ej->as_array()) {
    if (!item.is_object()) {
      throw std::invalid_argument(
          "science::multiscale_norms::detect_snowball_cycles: each intervention edge must be an object");
    }
    klimax::cycles::FeedbackEdgeSpec e;
    e.from = json_required_int(item, "from");
    e.to = json_required_int(item, "to");
    e.gain = json_double(item, "gain", e.gain);
    e.damage_weight = json_double(item, "damage_weight", e.damage_weight);
    e.intervention_cost = json_double(item, "intervention_cost", e.intervention_cost);
    e.damped_gain_factor = json_double(item, "damped_gain_factor", e.damped_gain_factor);
    e.damped_damage_factor = json_double(item, "damped_damage_factor", e.damped_damage_factor);
    cfg.edges.push_back(e);
  }
  return cfg;
}

}  // namespace detail

// ============================================================================
// Unified JSON Request Dispatcher (13 Compiled Operations)
// ============================================================================

inline Json answer(const Json& req) {
  if (!req.is_object()) {
    throw std::invalid_argument("science::multiscale_norms: request must be a JSON object");
  }
  const Json* op_j = req.find("op");
  if (!op_j || !op_j->is_string() || op_j->as_string().empty()) {
    throw std::invalid_argument("science::multiscale_norms: missing string field 'op'");
  }
  const std::string& op = op_j->as_string();

  // --------------------------------------------------------------------------
  // 1. analyze_laplacian_rg (klimax::rg)
  // --------------------------------------------------------------------------
  if (op == "analyze_laplacian_rg") {
    const Json* adj_j = req.find("adj");
    if (!adj_j) adj_j = req.find("adjacency");
    if (!adj_j || adj_j->is_null()) {
      throw std::invalid_argument("science::multiscale_norms::analyze_laplacian_rg: missing 'adj'");
    }
    const auto adj = detail::parse_double_matrix(*adj_j, "adj");
    if (adj.empty()) {
      throw std::invalid_argument("science::multiscale_norms::analyze_laplacian_rg: 'adj' must be non-empty");
    }
    const std::size_t n = adj.size();
    for (const auto& row : adj) {
      if (row.size() != n) {
        throw std::invalid_argument("science::multiscale_norms::analyze_laplacian_rg: 'adj' must be square");
      }
      for (double w : row) {
        if (w < 0.0) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_laplacian_rg: 'adj' entries must be >= 0");
        }
      }
    }

    klimax::rg::LRGOptions opts;
    if (const Json* tg = req.find("tau_grid"); tg && !tg->is_null()) {
      opts.tau_grid = detail::parse_double_vec(*tg, "tau_grid");
      for (double t : opts.tau_grid) {
        if (t <= 0.0) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_laplacian_rg: 'tau_grid' entries must be > 0");
        }
      }
    }
    opts.cluster_quantile = detail::json_double(req, "cluster_quantile", 0.5);
    if (opts.cluster_quantile <= 0.0 || opts.cluster_quantile >= 1.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_laplacian_rg: 'cluster_quantile' must lie in (0, 1)");
    }
    opts.target_supernodes = detail::json_int(req, "target_supernodes", 0);
    if (opts.target_supernodes < 0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_laplacian_rg: 'target_supernodes' must be >= 0");
    }

    return detail::lrg_report_json(klimax::rg::analyze_laplacian_rg(adj, opts));
  }

  // --------------------------------------------------------------------------
  // 2. analyze_wilson_fisher (klimax::rg)
  // --------------------------------------------------------------------------
  if (op == "analyze_wilson_fisher") {
    const double eps = detail::json_double(req, "epsilon", 0.5);
    const double marginal_tol = detail::json_double(req, "marginal_tol", 1e-3);
    if (marginal_tol < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_wilson_fisher: 'marginal_tol' must be >= 0");
    }

    std::vector<double> guess;
    if (const Json* g_j = req.find("initial_guess"); g_j && !g_j->is_null()) {
      guess = detail::parse_double_vec(*g_j, "initial_guess");
      if (guess.size() != 2) {
        throw std::invalid_argument(
            "science::multiscale_norms::analyze_wilson_fisher: 'initial_guess' must have length 2");
      }
    } else if (eps > 0.0) {
      guess = {-0.3 * eps, 0.8 * eps};
    } else {
      guess = {0.0, 0.0};
    }

    const auto requested = klimax::rg::analyze_wilson_fisher_fixed_point(eps, guess, marginal_tol);
    const auto gaussian =
        klimax::rg::analyze_wilson_fisher_fixed_point(eps, {0.0, 0.0}, marginal_tol);
    const std::vector<double> wf_seed =
        (eps > 0.0) ? std::vector<double>{-0.3 * eps, 0.8 * eps} : std::vector<double>{0.0, 0.0};
    const auto wilson_fisher =
        klimax::rg::analyze_wilson_fisher_fixed_point(eps, wf_seed, marginal_tol);

    Json out = detail::fixed_point_report_json(requested);
    out.set("epsilon", eps);
    out.set("gaussian_fixed_point", detail::fixed_point_report_json(gaussian));
    out.set("wilson_fisher_fixed_point", detail::fixed_point_report_json(wilson_fisher));
    return out;
  }

  // --------------------------------------------------------------------------
  // 3. estimate_empirical_rg_flow (klimax::rg)
  // --------------------------------------------------------------------------
  if (op == "estimate_empirical_rg_flow") {
    const Json* sc_j = req.find("scales");
    if (!sc_j || sc_j->is_null()) {
      throw std::invalid_argument(
          "science::multiscale_norms::estimate_empirical_rg_flow: missing 'scales'");
    }
    const auto scales = detail::parse_double_vec(*sc_j, "scales");
    if (scales.size() < 2) {
      throw std::invalid_argument(
          "science::multiscale_norms::estimate_empirical_rg_flow: 'scales' requires at least 2 points");
    }
    for (double s : scales) {
      if (s <= 0.0) {
        throw std::invalid_argument(
            "science::multiscale_norms::estimate_empirical_rg_flow: 'scales' entries must be > 0");
      }
    }

    const auto couplings = detail::parse_rectangular_matrix(
        req, "couplings_by_scale", "estimate_empirical_rg_flow", 2, 1);
    if (couplings.size() != scales.size()) {
      throw std::invalid_argument(
          "science::multiscale_norms::estimate_empirical_rg_flow: 'couplings_by_scale' row count must match 'scales'");
    }
    const double marginal_tol = detail::json_double(req, "marginal_tol", 0.05);
    if (marginal_tol < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::estimate_empirical_rg_flow: 'marginal_tol' must be >= 0");
    }

    return detail::empirical_rg_report_json(
        klimax::rg::estimate_empirical_rg_flow(scales, couplings, marginal_tol));
  }

  // --------------------------------------------------------------------------
  // 4. analyze_coarse_graining_loss (klimax::rg)
  // --------------------------------------------------------------------------
  if (op == "analyze_coarse_graining_loss") {
    const Json* mp_j = req.find("micro_prob");
    if (!mp_j || mp_j->is_null()) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_coarse_graining_loss: missing 'micro_prob'");
    }
    const auto micro_prob = detail::parse_double_vec(*mp_j, "micro_prob");
    if (micro_prob.empty()) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_coarse_graining_loss: 'micro_prob' must be non-empty");
    }
    double p_sum = 0.0;
    for (double p : micro_prob) {
      if (p < 0.0) {
        throw std::invalid_argument(
            "science::multiscale_norms::analyze_coarse_graining_loss: 'micro_prob' entries must be >= 0");
      }
      p_sum += p;
    }
    if (p_sum <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_coarse_graining_loss: 'micro_prob' sum must be > 0");
    }

    const Json* np_j = req.find("nested_partitions");
    if (!np_j || np_j->is_null()) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_coarse_graining_loss: missing 'nested_partitions'");
    }
    const auto partitions = detail::parse_int_matrix(*np_j, "nested_partitions");
    if (partitions.empty()) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_coarse_graining_loss: 'nested_partitions' must be non-empty");
    }
    for (const auto& part : partitions) {
      if (part.size() != micro_prob.size()) {
        throw std::invalid_argument(
            "science::multiscale_norms::analyze_coarse_graining_loss: each partition length must match 'micro_prob'");
      }
    }

    return detail::coarse_graining_report_json(
        klimax::rg::analyze_coarse_graining_loss(micro_prob, partitions));
  }

  // --------------------------------------------------------------------------
  // 5. simulate_relational_equilibration (klimax::manifold)
  // --------------------------------------------------------------------------
  if (op == "simulate_relational_equilibration") {
    const Json* ag_j = req.find("agents");
    if (!ag_j || !ag_j->is_array() || ag_j->size() == 0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relational_equilibration: missing non-empty array 'agents'");
    }

    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::manifold::ManifoldEquilibrationParams params;
    params.manifold = detail::parse_manifold_type(detail::json_string(p_obj, "manifold", "hypersphere"));
    params.dim = detail::json_int(p_obj, "dim", 4);
    params.dt = detail::json_double(p_obj, "dt", 0.04);
    params.steps = detail::json_int(p_obj, "steps", 400);
    params.intra_community_coupling = detail::json_double(p_obj, "intra_community_coupling", 1.0);
    params.inter_community_coupling = detail::json_double(p_obj, "inter_community_coupling", 0.35);
    params.rotational_curl = detail::json_double(p_obj, "rotational_curl", 0.15);
    params.weight_plasticity = detail::json_double(p_obj, "weight_plasticity", 0.12);
    params.power_reinforcement = detail::json_double(p_obj, "power_reinforcement", 0.20);
    params.noise_sigma = detail::json_double(p_obj, "noise_sigma", 0.02);
    params.seed = detail::json_u64(p_obj, "seed", 20261130ULL);
    params.return_trajectories = detail::json_bool(p_obj, "return_trajectories", false);

    if (params.dim < 1) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relational_equilibration: 'dim' must be >= 1");
    }
    if (params.dt <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relational_equilibration: 'dt' must be > 0");
    }
    if (params.steps < 0 || params.steps > 100000) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relational_equilibration: 'steps' must lie in [0, 100000]");
    }
    if (params.intra_community_coupling < 0.0 || params.inter_community_coupling < 0.0 ||
        params.rotational_curl < 0.0 || params.weight_plasticity < 0.0 ||
        params.power_reinforcement < 0.0 || params.noise_sigma < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relational_equilibration: couplings, curl, plasticity, reinforcement, and noise_sigma must be >= 0");
    }

    std::vector<klimax::manifold::CommunityAgentSpec> agents;
    agents.reserve(ag_j->size());
    int idx = 0;
    for (const auto& el : ag_j->as_array()) {
      if (!el.is_object()) {
        throw std::invalid_argument(
            "science::multiscale_norms::simulate_relational_equilibration: each agent must be an object");
      }
      klimax::manifold::CommunityAgentSpec spec;
      spec.id = detail::json_int(el, "id", idx);
      spec.is_ai = detail::json_bool(el, "is_ai", false);
      if (const Json* cm = el.find("communities"); cm && !cm->is_null()) {
        spec.communities = detail::parse_int_vec(*cm, "communities");
        for (int cid : spec.communities) {
          if (cid < 0) {
            throw std::invalid_argument(
                "science::multiscale_norms::simulate_relational_equilibration: community IDs must be >= 0");
          }
        }
      }
      spec.adaptation_rate = detail::json_double(el, "adaptation_rate", 0.25);
      spec.prior_stiffness = detail::json_double(el, "prior_stiffness", 0.0);
      if (spec.adaptation_rate < 0.0 || spec.prior_stiffness < 0.0) {
        throw std::invalid_argument(
            "science::multiscale_norms::simulate_relational_equilibration: adaptation_rate and prior_stiffness must be >= 0");
      }
      if (const Json* ps = el.find("prior_state"); ps && !ps->is_null()) {
        spec.prior_state = detail::parse_double_vec(*ps, "prior_state");
        if (!spec.prior_state.empty() && static_cast<int>(spec.prior_state.size()) != params.dim) {
          throw std::invalid_argument(
              "science::multiscale_norms::simulate_relational_equilibration: 'prior_state' length must match 'dim'");
        }
      }
      if (const Json* is = el.find("initial_state"); is && !is->is_null()) {
        spec.initial_state = detail::parse_double_vec(*is, "initial_state");
        if (!spec.initial_state.empty() && static_cast<int>(spec.initial_state.size()) != params.dim) {
          throw std::invalid_argument(
              "science::multiscale_norms::simulate_relational_equilibration: 'initial_state' length must match 'dim'");
        }
      }
      agents.push_back(std::move(spec));
      ++idx;
    }

    const auto rep = klimax::manifold::simulate_relational_equilibration(agents, params);
    return detail::relational_equilibrium_json(rep, params.manifold, params.return_trajectories);
  }

  // --------------------------------------------------------------------------
  // 6. analyze_fock_crystallization (klimax::fock)
  // --------------------------------------------------------------------------
  if (op == "analyze_fock_crystallization") {
    const auto parsed = detail::parse_fock_input(req, "analyze_fock_crystallization");
    const bool return_amps = detail::json_bool(req, "return_amps", false);
    const double fidelity_threshold = detail::json_double(req, "fidelity_threshold", 0.85);
    const double clash_tolerance = detail::json_double(req, "clash_tolerance", 0.25);

    const auto psi = klimax::fock::crystallize_relational_to_fock(parsed.space, parsed.sig);

    // Compare against unbiased relational crystallization (center_bias = {}).
    klimax::fock::RelationalSignature unbiased_sig = parsed.sig;
    unbiased_sig.center_bias.clear();
    const auto psi_unbiased = klimax::fock::crystallize_relational_to_fock(parsed.space, unbiased_sig);

    std::vector<double> u_eff = parsed.sig.order_param;
    if (!parsed.sig.center_bias.empty()) {
      for (int i = 0; i < parsed.space.vocab_dim; ++i) {
        u_eff[static_cast<std::size_t>(i)] += parsed.sig.center_bias[static_cast<std::size_t>(i)];
      }
    }
    const auto cmp = klimax::fock::compare_norm_states(
        parsed.space, psi_unbiased, psi, parsed.sig.order_param, u_eff,
        fidelity_threshold, clash_tolerance);

    // Verify exact Cuntz-Toeplitz (Free) or Bosonic CCR (Symmetric) algebra identities
    // with non-collinear probes whenever vocab_dim >= 2.
    std::vector<double> probe_u = parsed.sig.order_param;
    double u_n2 = 0.0;
    for (double x : probe_u) u_n2 += x * x;
    if (u_n2 <= 1e-18) probe_u[0] = 1.0;

    std::vector<double> probe_v(static_cast<std::size_t>(parsed.space.vocab_dim), 0.0);
    if (!parsed.sig.center_bias.empty()) {
      double cb_n2 = 0.0;
      for (double x : parsed.sig.center_bias) cb_n2 += x * x;
      if (cb_n2 > 1e-18) {
        probe_v = parsed.sig.center_bias;
      }
    }
    double v_n2 = 0.0;
    for (double x : probe_v) v_n2 += x * x;
    if (v_n2 <= 1e-18) {
      if (parsed.space.vocab_dim >= 2) {
        // Choose standard basis vector least aligned with probe_u.
        std::size_t best_k = 0;
        double min_abs = std::fabs(probe_u[0]);
        for (std::size_t k = 1; k < probe_u.size(); ++k) {
          if (std::fabs(probe_u[k]) < min_abs) {
            min_abs = std::fabs(probe_u[k]);
            best_k = k;
          }
        }
        probe_v[best_k] = 1.0;
      } else {
        probe_v[0] = 1.0;
      }
    }
    const auto alg = klimax::fock::verify_algebra_identities(parsed.space, probe_u, probe_v);

    return Json::object({
        {"vocab_dim", parsed.space.vocab_dim},
        {"max_degree", parsed.space.max_degree},
        {"stats", detail::fock_stats_str(parsed.space.stats)},
        {"total_dim", parsed.space.total_dim},
        {"sector_dims", Json(parsed.space.sector_dims)},
        {"vacuum_silence_weight", klimax::fock::vacuum_silence_weight(parsed.space, psi)},
        {"expected_complexity", klimax::fock::expected_complexity(parsed.space, psi)},
        {"shannon_entropy", klimax::fock::shannon_entropy(psi)},
        {"state_norm", klimax::fock::norm(psi)},
        {"sector_weights", Json(klimax::fock::sector_weights(parsed.space, psi))},
        {"single_particle_component", Json(klimax::fock::single_particle_component(parsed.space, psi))},
        {"fidelity_to_unbiased", cmp.overlap_fidelity},
        {"trace_distance_to_unbiased", cmp.trace_distance},
        {"commutator_clash_norm", cmp.commutator_clash_norm},
        {"compatible_manifestations", cmp.compatible_manifestations},
        {"unbiased_comparison", detail::norm_comparison_json(cmp)},
        {"algebra_identities", detail::algebra_identity_json(alg)},
        {"amplitudes", return_amps ? Json(psi.amps) : Json::array()},
    });
  }

  // --------------------------------------------------------------------------
  // 7. analyze_fock_quotient (klimax::fock)
  // --------------------------------------------------------------------------
  if (op == "analyze_fock_quotient") {
    const auto parsed = detail::parse_fock_input(req, "analyze_fock_quotient");
    const int truncation_k = detail::json_required_int(req, "truncation_k");
    if (truncation_k < 0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_fock_quotient: 'truncation_k' must be >= 0");
    }

    const auto psi = klimax::fock::crystallize_relational_to_fock(parsed.space, parsed.sig);
    const auto q_rep = klimax::fock::quotient_to_degree(parsed.space, psi, truncation_k);

    Json sweep = Json::array();
    for (int k = 0; k <= parsed.space.max_degree; ++k) {
      const auto qk = klimax::fock::quotient_to_degree(parsed.space, psi, k);
      sweep.push(Json::object({
          {"k", k},
          {"retained_norm_sq", qk.retained_norm_sq},
          {"quotient_distortion", qk.quotient_distortion},
          {"complexity_after", qk.complexity_after},
          {"entropy_after", qk.entropy_after},
          {"fidelity_to_original", qk.fidelity_to_original},
      }));
    }

    Json out = Json::object({
        {"vocab_dim", parsed.space.vocab_dim},
        {"max_degree", parsed.space.max_degree},
        {"stats", detail::fock_stats_str(parsed.space.stats)},
        {"total_dim", parsed.space.total_dim},
        {"truncation_k", truncation_k},
        {"retained_norm_sq", q_rep.retained_norm_sq},
        {"quotient_distortion", q_rep.quotient_distortion},
        {"complexity_before", q_rep.complexity_before},
        {"complexity_after", q_rep.complexity_after},
        {"entropy_before", q_rep.entropy_before},
        {"entropy_after", q_rep.entropy_after},
        {"fidelity_to_original", q_rep.fidelity_to_original},
        {"sector_weights_before", Json(klimax::fock::sector_weights(parsed.space, psi))},
        {"sector_weights_after", Json(klimax::fock::sector_weights(parsed.space, q_rep.quotiented_state))},
        {"degree_sweep", std::move(sweep)},
    });

    if (const Json* sb_j = req.find("subspace_basis"); sb_j && !sb_j->is_null()) {
      const auto basis = detail::parse_double_matrix(*sb_j, "subspace_basis");
      const auto sq = klimax::fock::quotient_by_subspace(parsed.space, psi, basis);
      out.set("subspace_quotient", detail::quotient_summary_json(sq));
    }
    return out;
  }

  // --------------------------------------------------------------------------
  // 8. simulate_dual_layer_norm_formation (klimax::normflow)
  // --------------------------------------------------------------------------
  if (op == "simulate_dual_layer_norm_formation") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::normflow::DualLayerNormParams p;
    p.n_human = detail::json_int(p_obj, "n_human", 18);
    p.n_ai = detail::json_int(p_obj, "n_ai", 6);
    p.n_communities = detail::json_int(p_obj, "n_communities", 3);
    p.dim = detail::json_int(p_obj, "dim", 4);
    p.center_mode = detail::parse_center_mode(
        detail::json_string(p_obj, "center_mode", "custodial_crystallization"));
    p.relational_coupling = detail::json_double(p_obj, "relational_coupling", 1.0);
    p.center_broadcast_strength = detail::json_double(p_obj, "center_broadcast_strength", 0.6);
    p.center_capture_bias = detail::json_double(p_obj, "center_capture_bias", 0.0);
    p.ai_prior_stiffness = detail::json_double(p_obj, "ai_prior_stiffness", 0.5);
    p.contestability_feedback = detail::json_double(p_obj, "contestability_feedback", 0.5);
    p.exit_cost = detail::json_double(p_obj, "exit_cost", 0.2);
    p.quotient_compression = detail::json_double(p_obj, "quotient_compression", 0.25);
    p.articulation_threshold = detail::json_double(p_obj, "articulation_threshold", 0.45);
    p.noise_sigma = detail::json_double(p_obj, "noise_sigma", 0.03);
    p.dt = detail::json_double(p_obj, "dt", 0.04);
    p.steps = detail::json_int(p_obj, "steps", 500);
    p.seed = detail::json_u64(p_obj, "seed", 20261130ULL);
    p.return_series = detail::json_bool(p_obj, "return_series", false);

    if (p.n_human < 0 || p.n_ai < 0 || (p.n_human + p.n_ai) < 1) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_dual_layer_norm_formation: n_human >= 0, n_ai >= 0, and n_human + n_ai >= 1 required");
    }
    if (p.n_communities < 1 || p.dim < 1) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_dual_layer_norm_formation: n_communities and dim must be >= 1");
    }
    if (p.dt <= 0.0 || p.steps < 0 || p.steps > 100000) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_dual_layer_norm_formation: dt must be > 0 and steps in [0, 100000]");
    }
    if (p.relational_coupling < 0.0 || p.center_broadcast_strength < 0.0 ||
        p.ai_prior_stiffness < 0.0 || p.noise_sigma < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_dual_layer_norm_formation: couplings, stiffness, and noise_sigma must be >= 0");
    }
    if (p.center_capture_bias < 0.0 || p.center_capture_bias > 1.0 ||
        p.contestability_feedback < 0.0 || p.contestability_feedback > 1.0 ||
        p.exit_cost < 0.0 || p.exit_cost > 1.0 ||
        p.quotient_compression < 0.0 || p.quotient_compression > 1.0 ||
        p.articulation_threshold < 0.0 || p.articulation_threshold > 1.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_dual_layer_norm_formation: bias, contestability, exit_cost, quotient_compression, and articulation_threshold must lie in [0, 1]");
    }

    const auto rep = klimax::normflow::simulate_dual_layer_norm_formation(p);
    return detail::dual_layer_norm_json(rep, p.return_series);
  }

  // --------------------------------------------------------------------------
  // 9. simulate_urban_norm_migration (klimax::normflow)
  // --------------------------------------------------------------------------
  if (op == "simulate_urban_norm_migration") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::normflow::UrbanScaleMigrationParams p;
    if (const Json* v = p_obj.find("scale_couplings"); v && !v->is_null()) {
      p.scale_couplings = detail::parse_double_vec(*v, "scale_couplings");
      if (p.scale_couplings.size() != 5) {
        throw std::invalid_argument(
            "science::multiscale_norms::simulate_urban_norm_migration: 'scale_couplings' must have length 5");
      }
      for (double c : p.scale_couplings) {
        if (c < 0.0 || c > 1.0) {
          throw std::invalid_argument(
              "science::multiscale_norms::simulate_urban_norm_migration: 'scale_couplings' entries must lie in [0, 1]");
        }
      }
    }
    if (const Json* v = p_obj.find("upward_rg_weights"); v && !v->is_null()) {
      p.upward_rg_weights = detail::parse_double_vec(*v, "upward_rg_weights");
      if (p.upward_rg_weights.size() != 4) {
        throw std::invalid_argument(
            "science::multiscale_norms::simulate_urban_norm_migration: 'upward_rg_weights' must have length 4");
      }
      for (double w : p.upward_rg_weights) {
        if (w < 0.0) {
          throw std::invalid_argument(
              "science::multiscale_norms::simulate_urban_norm_migration: 'upward_rg_weights' entries must be >= 0");
        }
      }
    }
    if (const Json* v = p_obj.find("downward_norm_weights"); v && !v->is_null()) {
      p.downward_norm_weights = detail::parse_double_vec(*v, "downward_norm_weights");
      if (p.downward_norm_weights.size() != 4) {
        throw std::invalid_argument(
            "science::multiscale_norms::simulate_urban_norm_migration: 'downward_norm_weights' must have length 4");
      }
      for (double w : p.downward_norm_weights) {
        if (w < 0.0) {
          throw std::invalid_argument(
              "science::multiscale_norms::simulate_urban_norm_migration: 'downward_norm_weights' entries must be >= 0");
        }
      }
    }
    if (const Json* v = p_obj.find("scale_friction"); v && !v->is_null()) {
      p.scale_friction = detail::parse_double_vec(*v, "scale_friction");
      if (p.scale_friction.size() != 5) {
        throw std::invalid_argument(
            "science::multiscale_norms::simulate_urban_norm_migration: 'scale_friction' must have length 5");
      }
      for (double f : p.scale_friction) {
        if (f < 0.0) {
          throw std::invalid_argument(
              "science::multiscale_norms::simulate_urban_norm_migration: 'scale_friction' entries must be >= 0");
        }
      }
    }
    p.impulse_source_scale = detail::json_int(p_obj, "impulse_source_scale", 0);
    p.impulse_amplitude = detail::json_double(p_obj, "impulse_amplitude", 1.0);
    p.steps = detail::json_int(p_obj, "steps", 300);
    p.dt = detail::json_double(p_obj, "dt", 0.05);

    if (p.impulse_source_scale < 0 || p.impulse_source_scale > 4) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_urban_norm_migration: 'impulse_source_scale' must lie in [0, 4]");
    }
    if (p.impulse_amplitude < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_urban_norm_migration: 'impulse_amplitude' must be >= 0");
    }
    if (p.steps < 1 || p.steps > 100000 || p.dt <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_urban_norm_migration: 'steps' must lie in [1, 100000] and 'dt' > 0");
    }

    return detail::urban_migration_json(klimax::normflow::simulate_urban_norm_migration(p));
  }

  // --------------------------------------------------------------------------
  // 10. simulate_reflexive_meta_norm (klimax::normflow)
  // --------------------------------------------------------------------------
  if (op == "simulate_reflexive_meta_norm") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::normflow::ReflexiveMetaNormParams p;
    p.n_nodes = detail::json_int(p_obj, "n_nodes", 16);
    p.dim = detail::json_int(p_obj, "dim", 4);
    p.self_encoding_gain = detail::json_double(p_obj, "self_encoding_gain", 0.8);
    p.rewrite_plasticity = detail::json_double(p_obj, "rewrite_plasticity", 0.25);
    p.read_only_lock = detail::json_double(p_obj, "read_only_lock", 0.0);
    p.noise_sigma = detail::json_double(p_obj, "noise_sigma", 0.02);
    p.dt = detail::json_double(p_obj, "dt", 0.04);
    p.steps = detail::json_int(p_obj, "steps", 400);
    p.seed = detail::json_u64(p_obj, "seed", 20261130ULL);

    if (p.n_nodes < 1 || p.dim < 1) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_reflexive_meta_norm: 'n_nodes' and 'dim' must be >= 1");
    }
    if (p.self_encoding_gain < 0.0 || p.rewrite_plasticity < 0.0 || p.noise_sigma < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_reflexive_meta_norm: gain, plasticity, and noise_sigma must be >= 0");
    }
    if (p.read_only_lock < 0.0 || p.read_only_lock > 1.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_reflexive_meta_norm: 'read_only_lock' must lie in [0, 1]");
    }
    if (p.dt <= 0.0 || p.steps < 1 || p.steps > 100000) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_reflexive_meta_norm: 'dt' must be > 0 and 'steps' in [1, 100000]");
    }

    return detail::reflexive_meta_norm_json(klimax::normflow::simulate_reflexive_meta_norm(p));
  }

  // --------------------------------------------------------------------------
  // 11. induce_dynamical_meta_norm (klimax::induce)
  // --------------------------------------------------------------------------
  if (op == "induce_dynamical_meta_norm") {
    const auto trajectories = detail::parse_rectangular_matrix(
        req, "trajectories", "induce_dynamical_meta_norm", 2, 1);
    double ridge = 1e-4;
    if (const Json* rj = req.find("ridge")) {
      ridge = detail::require_finite(rj->as_number(), "ridge");
    } else if (const Json* rj2 = req.find("ridge_lambda")) {
      ridge = detail::require_finite(rj2->as_number(), "ridge_lambda");
    }
    if (ridge <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::induce_dynamical_meta_norm: 'ridge' must be > 0");
    }
    const int epoch_window = detail::json_int(req, "epoch_window", 0);
    if (epoch_window < 0) {
      throw std::invalid_argument(
          "science::multiscale_norms::induce_dynamical_meta_norm: 'epoch_window' must be >= 0");
    }

    return detail::dynamical_induction_json(
        klimax::induce::induce_dynamical_meta_norm(trajectories, ridge, epoch_window));
  }

  // --------------------------------------------------------------------------
  // 12. induce_generative_norm_class (klimax::induce)
  // --------------------------------------------------------------------------
  if (op == "induce_generative_norm_class") {
    const auto features = detail::parse_rectangular_matrix(
        req, "feature_matrix", "induce_generative_norm_class", 1, 1);
    const std::size_t k_profiles = features.size();
    const std::size_t m_features = features[0].size();

    const Json* emp_j = req.find("empirical_feature_means");
    if (!emp_j) emp_j = req.find("empirical_expectations");
    if (!emp_j || emp_j->is_null()) {
      throw std::invalid_argument(
          "science::multiscale_norms::induce_generative_norm_class: missing 'empirical_feature_means'");
    }
    const auto emp_means = detail::parse_double_vec(*emp_j, "empirical_feature_means");
    if (emp_means.size() != m_features) {
      throw std::invalid_argument(
          "science::multiscale_norms::induce_generative_norm_class: 'empirical_feature_means' length must match feature column count");
    }

    double obs_tol = 1e-2;
    if (const Json* ot = req.find("obs_tol")) {
      obs_tol = detail::require_finite(ot->as_number(), "obs_tol");
    } else if (const Json* ot2 = req.find("obs_tolerance")) {
      obs_tol = detail::require_finite(ot2->as_number(), "obs_tolerance");
    }
    if (obs_tol <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::induce_generative_norm_class: 'obs_tol' must be > 0");
    }
    const double l2_reg = detail::json_double(req, "l2_reg", 1e-9);
    if (l2_reg < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::induce_generative_norm_class: 'l2_reg' must be >= 0");
    }

    std::vector<double> baseline_prior;
    if (const Json* bp = req.find("baseline_prior"); bp && !bp->is_null()) {
      baseline_prior = detail::parse_double_vec(*bp, "baseline_prior");
      if (!baseline_prior.empty()) {
        if (baseline_prior.size() != k_profiles) {
          throw std::invalid_argument(
              "science::multiscale_norms::induce_generative_norm_class: 'baseline_prior' length must match 'feature_matrix' rows");
        }
        for (double q : baseline_prior) {
          if (q < 0.0) {
            throw std::invalid_argument(
                "science::multiscale_norms::induce_generative_norm_class: 'baseline_prior' entries must be >= 0");
          }
        }
      }
    }

    const bool has_evidence = detail::json_bool(req, "has_perturbation_or_sanction_evidence", false);
    const int max_iterations = detail::json_int(req, "max_iterations", 200);
    const double grad_tol = detail::json_double(req, "grad_tol", 1e-10);
    if (max_iterations < 1 || grad_tol <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::induce_generative_norm_class: 'max_iterations' must be >= 1 and 'grad_tol' > 0");
    }

    return detail::generative_induction_json(klimax::induce::induce_generative_norm_class(
        features, emp_means, obs_tol, l2_reg, baseline_prior, has_evidence, max_iterations, grad_tol));
  }

  // --------------------------------------------------------------------------
  // 13. adjudicate_empirical_norm (klimax::induce)
  // --------------------------------------------------------------------------
  if (op == "adjudicate_empirical_norm") {
    const auto trajectories = detail::parse_rectangular_matrix(
        req, "trajectories", "adjudicate_empirical_norm", 2, 1);
    const auto features = detail::parse_rectangular_matrix(
        req, "feature_matrix", "adjudicate_empirical_norm", 1, 1);
    const std::size_t k_profiles = features.size();
    const std::size_t m_features = features[0].size();

    const Json* emp_j = req.find("empirical_feature_means");
    if (!emp_j) emp_j = req.find("empirical_expectations");
    if (!emp_j || emp_j->is_null()) {
      throw std::invalid_argument(
          "science::multiscale_norms::adjudicate_empirical_norm: missing 'empirical_feature_means'");
    }
    const auto emp_means = detail::parse_double_vec(*emp_j, "empirical_feature_means");
    if (emp_means.size() != m_features) {
      throw std::invalid_argument(
          "science::multiscale_norms::adjudicate_empirical_norm: 'empirical_feature_means' length must match feature column count");
    }

    std::vector<klimax::induce::EnforcementEpisode> episodes;
    if (const Json* ep_j = req.find("episodes"); ep_j && !ep_j->is_null()) {
      episodes = detail::parse_enforcement_episodes(*ep_j, "adjudicate_empirical_norm");
    }

    double ridge = 1e-4;
    if (const Json* rj = req.find("ridge")) ridge = detail::require_finite(rj->as_number(), "ridge");
    else if (const Json* rj2 = req.find("ridge_lambda")) ridge = detail::require_finite(rj2->as_number(), "ridge_lambda");
    if (ridge <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::adjudicate_empirical_norm: 'ridge' must be > 0");
    }
    const int epoch_window = detail::json_int(req, "epoch_window", 0);
    if (epoch_window < 0) {
      throw std::invalid_argument(
          "science::multiscale_norms::adjudicate_empirical_norm: 'epoch_window' must be >= 0");
    }

    double obs_tol = 1e-2;
    if (const Json* ot = req.find("obs_tol")) obs_tol = detail::require_finite(ot->as_number(), "obs_tol");
    else if (const Json* ot2 = req.find("obs_tolerance")) obs_tol = detail::require_finite(ot2->as_number(), "obs_tolerance");
    if (obs_tol <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::adjudicate_empirical_norm: 'obs_tol' must be > 0");
    }
    const double l2_reg = detail::json_double(req, "l2_reg", 1e-9);
    if (l2_reg < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::adjudicate_empirical_norm: 'l2_reg' must be >= 0");
    }

    std::vector<double> baseline_prior;
    if (const Json* bp = req.find("baseline_prior"); bp && !bp->is_null()) {
      baseline_prior = detail::parse_double_vec(*bp, "baseline_prior");
      if (!baseline_prior.empty()) {
        if (baseline_prior.size() != k_profiles) {
          throw std::invalid_argument(
              "science::multiscale_norms::adjudicate_empirical_norm: 'baseline_prior' length must match 'feature_matrix' rows");
        }
        for (double q : baseline_prior) {
          if (q < 0.0) {
            throw std::invalid_argument(
                "science::multiscale_norms::adjudicate_empirical_norm: 'baseline_prior' entries must be >= 0");
          }
        }
      }
    }

    const bool default_has_enf = (episodes.size() >= 4);
    const bool has_enf = detail::json_bool(
        req, "has_enforcement_or_perturbation_data", default_has_enf);

    const auto dyn = klimax::induce::induce_dynamical_meta_norm(trajectories, ridge, epoch_window);
    const auto gen = klimax::induce::induce_generative_norm_class(
        features, emp_means, obs_tol, l2_reg, baseline_prior, has_enf);
    const auto enf = klimax::induce::test_relational_enforcement(episodes);
    const auto verdict = klimax::induce::adjudicate_empirical_norm(dyn, gen, enf, has_enf);

    return Json::object({
        {"identifiability_confidence", verdict.identifiability_confidence},
        {"observational_equivalence_risk", verdict.observational_equivalence_risk},
        {"perturbation_evidence_sufficient", verdict.perturbation_evidence_sufficient},
        {"norm_taxonomy_verdict", verdict.norm_taxonomy_verdict},
        {"dynamical", detail::dynamical_induction_json(dyn)},
        {"generative", detail::generative_induction_json(gen)},
        {"enforcement", detail::enforcement_report_json(enf)},
    });
  }

  // --------------------------------------------------------------------------
  // 14. analyze_three_register_complex (klimax::registers, Prop 2, Thm 3, Prop 10)
  // --------------------------------------------------------------------------
  if (op == "analyze_three_register_complex") {
    const Json* si_j = req.find("situated_initiality");
    const Json* ph_j = req.find("procedural_holonomy");
    const Json* sf_j = req.find("sheaf_frustration");
    const Json* ic_j = req.find("interpreter_commutator");
    const Json* pr_j = req.find("principal_recognition");
    if (!pr_j) pr_j = req.find("principal_weighted_recognition");

    const bool any_requested = (si_j && !si_j->is_null()) || (ph_j && !ph_j->is_null()) ||
                               (sf_j && !sf_j->is_null()) || (ic_j && !ic_j->is_null()) ||
                               (pr_j && !pr_j->is_null());

    Json out = Json::object();

    if (!any_requested || (si_j && !si_j->is_null())) {
      if (si_j && !si_j->is_null()) {
        if (!si_j->is_object()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'situated_initiality' must be an object");
        }
        const int n_occ = detail::json_required_int(*si_j, "n_occasions");
        if (n_occ < 1) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'n_occasions' must be >= 1");
        }
        std::vector<std::pair<int, int>> c_edges;
        if (const Json* ej = si_j->find("causal_edges"); ej && !ej->is_null()) {
          c_edges = detail::parse_int_edge_list(
              *ej, "causal_edges", n_occ, "analyze_three_register_complex");
        }
        std::vector<int> cert;
        if (const Json* cj = si_j->find("certified_occasions"); cj && !cj->is_null()) {
          cert = detail::parse_int_vec(*cj, "certified_occasions");
          for (int v : cert) {
            if (v < 0 || v >= n_occ) {
              throw std::invalid_argument(
                  "science::multiscale_norms::analyze_three_register_complex: certified occasion out of range");
            }
          }
        }
        out.set("situated_initiality", detail::situated_initiality_json(
            klimax::registers::compute_situated_initiality(n_occ, c_edges, cert)));
      } else {
        out.set("situated_initiality", detail::situated_initiality_json(
            klimax::registers::compute_situated_initiality(
                5, {{0, 1}, {0, 2}, {1, 3}, {2, 3}, {2, 4}}, {1, 2, 3, 4})));
      }
    }

    if (!any_requested || (ph_j && !ph_j->is_null())) {
      if (ph_j && !ph_j->is_null()) {
        if (!ph_j->is_object()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'procedural_holonomy' must be an object");
        }
        std::vector<double> x0 = {0.0, 0.0};
        if (const Json* xj = ph_j->find("x0"); xj && !xj->is_null()) {
          x0 = detail::parse_double_vec(*xj, "x0");
          if (x0.size() < 2) {
            throw std::invalid_argument(
                "science::multiscale_norms::analyze_three_register_complex: 'x0' must have length >= 2");
          }
        }
        std::vector<std::string> p1 = {"revise", "allocate"};
        std::vector<std::string> p2 = {"allocate", "revise"};
        if (const Json* j1 = ph_j->find("path1_steps"); j1 && !j1->is_null()) {
          p1 = detail::parse_string_vec(*j1, "path1_steps");
        }
        if (const Json* j2 = ph_j->find("path2_steps"); j2 && !j2->is_null()) {
          p2 = detail::parse_string_vec(*j2, "path2_steps");
        }
        auto validate_steps = [](const std::vector<std::string>& steps) {
          for (const auto& st : steps) {
            if (st != "revise" && st != "U_R" && st != "revise_standard" &&
                st != "allocate" && st != "U_A" && st != "allocate_by_standard" &&
                st != "reset_manifesture" && st != "reset_allocation") {
              throw std::invalid_argument(
                  "science::multiscale_norms::analyze_three_register_complex: unknown procedural step '" +
                  st + "'");
            }
          }
        };
        validate_steps(p1);
        validate_steps(p2);
        const int mdim = detail::json_int(*ph_j, "manifesture_dim", 1);
        if (mdim < 0 || mdim > static_cast<int>(x0.size())) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'manifesture_dim' out of range");
        }
        const double rev_val = detail::json_double(*ph_j, "revised_value", 1.0);
        out.set("procedural_holonomy", detail::procedural_holonomy_json(
            klimax::registers::evaluate_procedural_holonomy(x0, p1, p2, mdim, rev_val)));
      } else {
        out.set("procedural_holonomy", detail::procedural_holonomy_json(
            klimax::registers::evaluate_canonical_revision_allocation_holonomy()));
      }
    }

    if (!any_requested || (sf_j && !sf_j->is_null())) {
      if (sf_j && !sf_j->is_null()) {
        if (!sf_j->is_object()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'sheaf_frustration' must be an object");
        }
        const int n_nodes = detail::json_required_int(*sf_j, "n_nodes");
        const int stalk_dim = detail::json_int(*sf_j, "stalk_dim", 1);
        if (n_nodes < 1 || stalk_dim < 1) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'n_nodes' and 'stalk_dim' must be >= 1");
        }
        std::vector<std::pair<int, int>> edges;
        if (const Json* ej = sf_j->find("edges"); ej && !ej->is_null()) {
          edges = detail::parse_int_edge_list(
              *ej, "edges", n_nodes, "analyze_three_register_complex");
        }
        const Json* rj = sf_j->find("section_rho");
        if (!rj || rj->is_null()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: missing 'section_rho'");
        }
        const auto rho = detail::parse_double_vec(*rj, "section_rho");
        if (static_cast<int>(rho.size()) != n_nodes * stalk_dim) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'section_rho' length must equal n_nodes * stalk_dim");
        }
        std::vector<klimax::registers::EdgeRestrictionMaps> rmats;
        if (const Json* rm_j = sf_j->find("restriction_mats"); rm_j && !rm_j->is_null()) {
          if (!rm_j->is_array()) {
            throw std::invalid_argument(
                "science::multiscale_norms::analyze_three_register_complex: 'restriction_mats' must be an array");
          }
          if (!rm_j->as_array().empty() && rm_j->size() != edges.size()) {
            throw std::invalid_argument(
                "science::multiscale_norms::analyze_three_register_complex: 'restriction_mats' length must match 'edges'");
          }
          rmats.reserve(rm_j->size());
          for (const auto& item : rm_j->as_array()) {
            klimax::registers::EdgeRestrictionMaps erm;
            if (!item.is_null()) {
              if (!item.is_object()) {
                throw std::invalid_argument(
                    "science::multiscale_norms::analyze_three_register_complex: each restriction_mats entry must be an object");
              }
              if (const Json* ms = item.find("map_source"); ms && !ms->is_null()) {
                erm.map_source = detail::parse_double_matrix(*ms, "map_source");
              }
              if (const Json* mt = item.find("map_target"); mt && !mt->is_null()) {
                erm.map_target = detail::parse_double_matrix(*mt, "map_target");
              }
              if (erm.map_source.size() != erm.map_target.size()) {
                throw std::invalid_argument(
                    "science::multiscale_norms::analyze_three_register_complex: 'map_source' and 'map_target' row counts must match");
              }
              for (const auto& row : erm.map_source) {
                if (static_cast<int>(row.size()) != stalk_dim) {
                  throw std::invalid_argument(
                      "science::multiscale_norms::analyze_three_register_complex: 'map_source' column count must equal 'stalk_dim'");
                }
              }
              for (const auto& row : erm.map_target) {
                if (static_cast<int>(row.size()) != stalk_dim) {
                  throw std::invalid_argument(
                      "science::multiscale_norms::analyze_three_register_complex: 'map_target' column count must equal 'stalk_dim'");
                }
              }
            }
            rmats.push_back(std::move(erm));
          }
        }
        const double stol = detail::json_double(*sf_j, "section_tol", 1e-12);
        if (stol < 0.0) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'section_tol' must be >= 0");
        }
        out.set("sheaf_frustration", detail::sheaf_frustration_json(
            klimax::registers::evaluate_sheaf_frustration(
                n_nodes, edges, stalk_dim, rmats, rho, stol)));
      } else {
        out.set("sheaf_frustration", detail::sheaf_frustration_json(
            klimax::registers::evaluate_sheaf_frustration(
                3, {{0, 1}, {1, 2}, {0, 2}}, 1, {}, {1.0, 0.2, 0.8})));
      }
    }

    if (!any_requested || (ic_j && !ic_j->is_null())) {
      if (ic_j && !ic_j->is_null()) {
        if (!ic_j->is_object()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'interpreter_commutator' must be an object");
        }
        std::array<double, 2> rho0{1.0, 0.5};
        if (const Json* rj = ic_j->find("rho0"); rj && !rj->is_null()) {
          const auto rv = detail::parse_double_vec(*rj, "rho0");
          if (rv.size() != 2) {
            throw std::invalid_argument(
                "science::multiscale_norms::analyze_three_register_complex: 'rho0' must have length 2");
          }
          rho0 = {rv[0], rv[1]};
        }
        const double m0 = detail::json_double(*ic_j, "m0", 0.4);
        const double ta = detail::json_double(*ic_j, "theta_a", 0.0);
        const double tb = detail::json_double(*ic_j, "theta_b", std::numbers::pi / 3.0);
        const double dt = detail::json_double(*ic_j, "dt", 0.25);
        const double g_rm = detail::json_double(*ic_j, "gamma_rm", 0.8);
        const double g_mr = detail::json_double(*ic_j, "gamma_mr", 0.6);
        out.set("interpreter_commutator", detail::interpreter_commutator_json(
            klimax::registers::evaluate_interpreter_commutator(
                rho0, m0, ta, tb, dt, g_rm, g_mr)));
      } else {
        out.set("interpreter_commutator", detail::interpreter_commutator_json(
            klimax::registers::evaluate_interpreter_commutator(
                {1.0, 0.5}, 0.4, 0.0, std::numbers::pi / 3.0, 0.25, 0.8, 0.6)));
      }
    }

    if (!any_requested || (pr_j && !pr_j->is_null())) {
      if (pr_j && !pr_j->is_null()) {
        if (!pr_j->is_object()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'principal_recognition' must be an object");
        }
        const Json* pid_j = pr_j->find("principal_ids");
        const Json* sig_j = pr_j->find("signals");
        if (!pid_j || pid_j->is_null() || !sig_j || sig_j->is_null()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'principal_ids' and 'signals' are required");
        }
        const auto pids = detail::parse_int_vec(*pid_j, "principal_ids");
        const auto sigs = detail::parse_double_vec(*sig_j, "signals");
        if (pids.empty() || pids.size() != sigs.size()) {
          throw std::invalid_argument(
              "science::multiscale_norms::analyze_three_register_complex: 'principal_ids' and 'signals' must be non-empty and equal length");
        }
        std::vector<double> pweights;
        if (const Json* pw_j = pr_j->find("principal_weights"); pw_j && !pw_j->is_null()) {
          pweights = detail::parse_double_vec(*pw_j, "principal_weights");
          for (double w : pweights) {
            if (w < 0.0) {
              throw std::invalid_argument(
                  "science::multiscale_norms::analyze_three_register_complex: 'principal_weights' entries must be >= 0");
            }
          }
        }
        const double pol = detail::json_double(*pr_j, "polarity", 1.0);
        const double tgate = detail::json_double(*pr_j, "theta_gate", 0.5);
        out.set("principal_recognition", detail::principal_recognition_json(
            klimax::registers::evaluate_principal_weighted_recognition(
                pids, pweights, sigs, pol, tgate)));
      } else {
        out.set("principal_recognition", detail::principal_recognition_json(
            klimax::registers::evaluate_principal_weighted_recognition(
                {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2}, {},
                {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, -1.0, -1.0}, 1.0, 0.5)));
      }
    }

    return out;
  }

  // --------------------------------------------------------------------------
  // 15. simulate_relation_seeded_coformation (klimax::registers, Theorem 1)
  // --------------------------------------------------------------------------
  if (op == "simulate_relation_seeded_coformation") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::registers::CoformationConfig cfg;
    cfg.beta_n = detail::json_double(p_obj, "beta_n", 1.6);
    cfg.beta_c = detail::json_double(p_obj, "beta_c", 1.5);
    cfg.delta_n = detail::json_double(p_obj, "delta_n", 1.0);
    cfg.delta_c = detail::json_double(p_obj, "delta_c", 1.0);
    cfg.sigma = detail::json_double(p_obj, "sigma", 0.0);
    cfg.eta_0 = detail::json_double(p_obj, "eta_0", 0.18);
    cfg.seed_duration = detail::json_double(p_obj, "seed_duration", -1.0);
    cfg.u0 = detail::json_double(p_obj, "u0", 0.0);
    cfg.v0 = detail::json_double(p_obj, "v0", 0.0);
    cfg.t_end = detail::json_double(p_obj, "t_end", 30.0);
    cfg.n_eval = detail::json_int(p_obj, "n_eval", 1501);
    cfg.return_series = detail::json_bool(p_obj, "return_series", false);

    if (cfg.beta_n <= 0.0 || cfg.delta_n <= 0.0 || cfg.delta_c <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relation_seeded_coformation: beta_n, delta_n, delta_c must be > 0");
    }
    if (cfg.beta_c < 0.0 || cfg.sigma < 0.0 || cfg.eta_0 < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relation_seeded_coformation: beta_c, sigma, eta_0 must be >= 0");
    }
    if (cfg.u0 < 0.0 || cfg.u0 > 1.0 || cfg.v0 < 0.0 || cfg.v0 > 1.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relation_seeded_coformation: u0 and v0 must lie in [0, 1]");
    }
    if (cfg.t_end <= 0.0 || cfg.n_eval < 2 || cfg.n_eval > 200000) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_relation_seeded_coformation: t_end must be > 0 and n_eval in [2, 200000]");
    }

    const auto rep = klimax::registers::simulate_relation_seeded_coformation(cfg);
    return detail::coformation_report_json(rep, cfg.return_series);
  }

  // --------------------------------------------------------------------------
  // 16. analyze_separated_rm_regimes (klimax::registers, Theorems 4 & 5)
  // --------------------------------------------------------------------------
  if (op == "analyze_separated_rm_regimes") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::registers::SeparatedRMConfig cfg;
    cfg.mu_r = detail::json_double(p_obj, "mu_r", 1.0);
    cfg.b_r = detail::json_double(p_obj, "b_r", 1.0);
    cfg.kappa_m = detail::json_double(p_obj, "kappa_m", 0.60);
    cfg.c_m = detail::json_double(p_obj, "c_m", 2.20);
    cfg.b_m = detail::json_double(p_obj, "b_m", 1.00);
    cfg.tau_r = detail::json_double(p_obj, "tau_r", 1.5);
    cfg.tau_m = detail::json_double(p_obj, "tau_m", 1.0);
    cfg.gamma_rm = detail::json_double(p_obj, "gamma_rm", 0.35);
    cfg.gamma_mr = detail::json_double(p_obj, "gamma_mr", 0.15);
    cfg.h_m = detail::json_double(p_obj, "h_m", 0.0);
    cfg.r0 = detail::json_double(p_obj, "r0", 1.0);
    cfg.m0 = detail::json_double(p_obj, "m0", 0.0);
    cfg.t_end = detail::json_double(p_obj, "t_end", 40.0);
    cfg.enable_collapse = detail::json_bool(p_obj, "enable_collapse", false);
    cfg.t_collapse = detail::json_double(p_obj, "t_collapse", 10.0);
    cfg.mu_r_post = detail::json_double(p_obj, "mu_r_post", -1.2);
    cfg.n_eval = detail::json_int(p_obj, "n_eval", 2001);
    cfg.return_series = detail::json_bool(p_obj, "return_series", false);

    if (cfg.b_r <= 0.0 || cfg.kappa_m <= 0.0 || cfg.b_m <= 0.0 ||
        cfg.tau_r <= 0.0 || cfg.tau_m <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_separated_rm_regimes: b_r, kappa_m, b_m, tau_r, tau_m must be > 0");
    }
    if (cfg.c_m < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_separated_rm_regimes: c_m must be >= 0");
    }
    if (cfg.t_end <= 0.0 || cfg.n_eval < 2 || cfg.n_eval > 200000) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_separated_rm_regimes: t_end must be > 0 and n_eval in [2, 200000]");
    }
    if (cfg.enable_collapse && cfg.t_collapse <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_separated_rm_regimes: t_collapse must be > 0 when enable_collapse is true");
    }

    const auto rep = klimax::registers::analyze_separated_rm_regimes(cfg);
    return detail::separated_rm_report_json(rep, cfg.return_series);
  }

  // --------------------------------------------------------------------------
  // 17. analyze_hopf_contestation (klimax::registers, Theorem 6)
  // --------------------------------------------------------------------------
  if (op == "analyze_hopf_contestation") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::registers::HopfContestationConfig cfg;
    cfg.mu_r = detail::json_double(p_obj, "mu_r", 1.35);
    cfg.b_r = detail::json_double(p_obj, "b_r", 1.0);
    cfg.kappa_m = detail::json_double(p_obj, "kappa_m", 0.8);
    cfg.c_m = detail::json_double(p_obj, "c_m", 0.0);
    cfg.b_m = detail::json_double(p_obj, "b_m", 0.25);
    cfg.gamma = detail::json_double(p_obj, "gamma", 2.0);
    cfg.beta = detail::json_double(p_obj, "beta", 1.5);
    cfg.tau_r = detail::json_double(p_obj, "tau_r", 1.0);
    cfg.tau_m = detail::json_double(p_obj, "tau_m", 1.0);
    cfg.r0 = detail::json_double(p_obj, "r0", 0.05);
    cfg.m0 = detail::json_double(p_obj, "m0", 0.0);
    cfg.t_end = detail::json_double(p_obj, "t_end", 120.0);
    cfg.n_eval = detail::json_int(p_obj, "n_eval", 6001);
    cfg.tail_fraction = detail::json_double(p_obj, "tail_fraction", 0.25);
    cfg.return_series = detail::json_bool(p_obj, "return_series", false);

    if (cfg.b_r <= 0.0 || cfg.kappa_m <= 0.0 || cfg.b_m <= 0.0 ||
        cfg.gamma <= 0.0 || cfg.beta <= 0.0 || cfg.tau_r <= 0.0 || cfg.tau_m <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_hopf_contestation: b_r, kappa_m, b_m, gamma, beta, tau_r, tau_m must be > 0");
    }
    if (cfg.c_m < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_hopf_contestation: c_m must be >= 0");
    }
    if (cfg.t_end <= 0.0 || cfg.n_eval < 20 || cfg.n_eval > 200000 ||
        cfg.tail_fraction <= 0.0 || cfg.tail_fraction > 1.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_hopf_contestation: t_end > 0, n_eval in [20, 200000], tail_fraction in (0, 1] required");
    }

    const auto rep = klimax::registers::analyze_hopf_contestation(cfg);
    return detail::hopf_contestation_report_json(rep, cfg.return_series);
  }

  // --------------------------------------------------------------------------
  // 18. simulate_endogenous_operator_dynamics (klimax::registers, Thms 7 & 8)
  // --------------------------------------------------------------------------
  if (op == "simulate_endogenous_operator_dynamics") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::registers::EndogenousOperatorConfig cfg;
    cfg.mode = detail::parse_endogenous_operator_mode(
        detail::json_string(p_obj, "mode", "horizon_shift"));
    cfg.mu_r = detail::json_double(p_obj, "mu_r", 1.0);
    cfg.b_r = detail::json_double(p_obj, "b_r", 1.0);
    cfg.lambda_q = detail::json_double(p_obj, "lambda_q", 0.5);
    cfg.kappa_m = detail::json_double(p_obj, "kappa_m", 0.60);
    cfg.c_m = detail::json_double(p_obj, "c_m", 2.20);
    cfg.b_m = detail::json_double(p_obj, "b_m", 1.00);
    cfg.tau_r = detail::json_double(p_obj, "tau_r", 1.5);
    cfg.tau_m = detail::json_double(p_obj, "tau_m", 1.0);
    cfg.tau_alpha = detail::json_double(p_obj, "tau_alpha", 4.0);
    cfg.gamma_rm = detail::json_double(p_obj, "gamma_rm", 0.40);
    cfg.gamma_mr = detail::json_double(p_obj, "gamma_mr", 0.0);
    cfg.h_m = detail::json_double(p_obj, "h_m", 0.0);
    cfg.lambda_r = detail::json_double(p_obj, "lambda_r", 1.0);
    cfg.lambda_m = detail::json_double(p_obj, "lambda_m", 0.0);
    cfg.theta_m = detail::json_double(p_obj, "theta_m", 0.0);
    cfg.r_const = detail::json_double(p_obj, "r_const", 1.0);
    cfg.r1_0 = detail::json_double(p_obj, "r1_0", 1.0);
    cfg.r2_0 = detail::json_double(p_obj, "r2_0", 0.0);
    cfg.m0 = detail::json_double(p_obj, "m0", 0.0);
    cfg.theta0 = detail::json_double(p_obj, "theta0", 0.5 * std::numbers::pi - 0.12);
    cfg.t_end = detail::json_double(p_obj, "t_end", 25.0);
    cfg.n_eval = detail::json_int(p_obj, "n_eval", 1251);
    cfg.return_series = detail::json_bool(p_obj, "return_series", false);

    if (cfg.b_r <= 0.0 || cfg.lambda_q <= 0.0 || cfg.kappa_m <= 0.0 || cfg.b_m <= 0.0 ||
        cfg.tau_r <= 0.0 || cfg.tau_m <= 0.0 || cfg.tau_alpha <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_endogenous_operator_dynamics: b_r, lambda_q, kappa_m, b_m, tau_r, tau_m, tau_alpha must be > 0");
    }
    if (cfg.c_m < 0.0 || cfg.lambda_r < 0.0 || cfg.lambda_m < 0.0 || cfg.r_const < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_endogenous_operator_dynamics: c_m, lambda_r, lambda_m, r_const must be >= 0");
    }
    if (cfg.t_end <= 0.0 || cfg.n_eval < 2 || cfg.n_eval > 200000) {
      throw std::invalid_argument(
          "science::multiscale_norms::simulate_endogenous_operator_dynamics: t_end must be > 0 and n_eval in [2, 200000]");
    }

    const auto rep = klimax::registers::simulate_endogenous_operator_dynamics(cfg);
    return detail::endogenous_operator_report_json(rep, cfg.return_series);
  }

  // --------------------------------------------------------------------------
  // 19. evaluate_recognition_equivalence_gate (klimax::registers, Prop 9)
  // --------------------------------------------------------------------------
  if (op == "evaluate_recognition_equivalence_gate") {
    const Json& p_obj = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    klimax::registers::RecognitionGateConfig cfg;
    cfg.mu_r = detail::json_double(p_obj, "mu_r", 1.0);
    cfg.b_r = detail::json_double(p_obj, "b_r", 1.0);
    cfg.kappa_m = detail::json_double(p_obj, "kappa_m", 0.60);
    cfg.c_m = detail::json_double(p_obj, "c_m", 2.20);
    cfg.b_m = detail::json_double(p_obj, "b_m", 1.00);
    cfg.gamma_rm = detail::json_double(p_obj, "gamma_rm", 0.35);
    cfg.gamma_mr = detail::json_double(p_obj, "gamma_mr", 0.15);
    cfg.tau_r = detail::json_double(p_obj, "tau_r", 1.5);
    cfg.tau_m = detail::json_double(p_obj, "tau_m", 1.0);
    cfg.r1_0 = detail::json_double(p_obj, "r1_0", 1.0);
    cfg.m0 = detail::json_double(p_obj, "m0", 0.0);
    cfg.r2_0_a = detail::json_double(p_obj, "r2_0_a", 0.90);
    cfg.lambda_q_a = detail::json_double(p_obj, "lambda_q_a", 0.25);
    cfg.r2_0_b = detail::json_double(p_obj, "r2_0_b", -0.75);
    cfg.lambda_q_b = detail::json_double(p_obj, "lambda_q_b", 2.40);
    if (const Json* rl_j = p_obj.find("role_lags"); rl_j && !rl_j->is_null()) {
      cfg.role_lags = detail::parse_double_vec(*rl_j, "role_lags");
    }
    if (const Json* y0_j = p_obj.find("y0"); y0_j && !y0_j->is_null()) {
      cfg.y0 = detail::parse_double_vec(*y0_j, "y0");
    }
    cfg.polarity = detail::json_double(p_obj, "polarity", 1.0);
    cfg.theta_gate = detail::json_double(p_obj, "theta_gate", 0.85);
    cfg.quorum = detail::json_int(p_obj, "quorum", 2);
    cfg.dwell = detail::json_double(p_obj, "dwell", 3.0);
    cfg.t_end = detail::json_double(p_obj, "t_end", 28.0);
    cfg.n_eval = detail::json_int(p_obj, "n_eval", 1401);
    cfg.max_step = detail::json_double(p_obj, "max_step", 0.05);
    cfg.run_transient_audit = detail::json_bool(p_obj, "run_transient_audit", true);
    cfg.transient_kappa_m = detail::json_double(p_obj, "transient_kappa_m", 0.16);
    cfg.transient_b_m = detail::json_double(p_obj, "transient_b_m", 0.005);
    cfg.transient_m0 = detail::json_double(p_obj, "transient_m0", 1.85);
    cfg.transient_y0 = detail::json_double(p_obj, "transient_y0", 1.5);
    cfg.return_series = detail::json_bool(p_obj, "return_series", false);

    if (cfg.b_r <= 0.0 || cfg.kappa_m <= 0.0 || cfg.b_m <= 0.0 ||
        cfg.tau_r <= 0.0 || cfg.tau_m <= 0.0 || cfg.lambda_q_a <= 0.0 || cfg.lambda_q_b <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::evaluate_recognition_equivalence_gate: b_r, kappa_m, b_m, tau_r, tau_m, lambda_q_a, lambda_q_b must be > 0");
    }
    if (cfg.c_m < 0.0 || cfg.dwell < 0.0 || cfg.transient_b_m < 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::evaluate_recognition_equivalence_gate: c_m, dwell, transient_b_m must be >= 0");
    }
    if (cfg.theta_gate <= 0.0 || cfg.transient_kappa_m <= 0.0 || cfg.max_step <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::evaluate_recognition_equivalence_gate: theta_gate, transient_kappa_m, max_step must be > 0");
    }
    if (cfg.role_lags.empty()) {
      throw std::invalid_argument(
          "science::multiscale_norms::evaluate_recognition_equivalence_gate: 'role_lags' must be non-empty");
    }
    for (double lg : cfg.role_lags) {
      if (lg <= 0.0) {
        throw std::invalid_argument(
            "science::multiscale_norms::evaluate_recognition_equivalence_gate: all 'role_lags' entries must be > 0");
      }
    }
    if (!cfg.y0.empty() && cfg.y0.size() != cfg.role_lags.size()) {
      throw std::invalid_argument(
          "science::multiscale_norms::evaluate_recognition_equivalence_gate: 'y0' length must match 'role_lags'");
    }
    if (cfg.quorum < 1 || cfg.quorum > static_cast<int>(cfg.role_lags.size())) {
      throw std::invalid_argument(
          "science::multiscale_norms::evaluate_recognition_equivalence_gate: 'quorum' must lie in [1, len(role_lags)]");
    }
    if (cfg.t_end <= 0.0 || cfg.n_eval < 2 || cfg.n_eval > 200000) {
      throw std::invalid_argument(
          "science::multiscale_norms::evaluate_recognition_equivalence_gate: t_end must be > 0 and n_eval in [2, 200000]");
    }

    const auto rep = klimax::registers::evaluate_recognition_equivalence_gate(cfg);
    return detail::recognition_gate_report_json(rep, cfg.return_series);
  }

  // --------------------------------------------------------------------------
  // 20. detect_snowball_cycles (klimax::cycles, ADR 0197)
  // --------------------------------------------------------------------------
  if (op == "detect_snowball_cycles") {
    const Json& p = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    std::string mode = detail::lower_copy(detail::json_string(p, "mode", ""));
    const bool has_circ = p.has("circulation") && p["circulation"].is_object();
    const bool has_hol = p.has("holonomy") && p["holonomy"].is_object();
    const bool has_sch = p.has("schnakenberg") && p["schnakenberg"].is_object();
    const bool has_int = p.has("intervention") && p["intervention"].is_object();

    if (mode.empty()) {
      const int n_sub = static_cast<int>(has_circ) + static_cast<int>(has_hol) +
                        static_cast<int>(has_sch) + static_cast<int>(has_int);
      if (n_sub > 1) mode = "all";
      else if (has_circ) mode = "circulation";
      else if (has_hol) mode = "holonomy";
      else if (has_sch) mode = "schnakenberg";
      else if (has_int) mode = "intervention";
      else if (p.has("rates")) mode = "schnakenberg";
      else if (p.has("transfer_matrices") || p.has("edge_matrices")) mode = "holonomy";
      else mode = "circulation";
    }

    auto run_circulation = [&](const Json& co) -> Json {
      const auto cfg = detail::parse_cycle_circulation_config(co);
      const auto rep = klimax::cycles::analyze_cycle_circulation(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::multiscale_norms::detect_snowball_cycles: analyze_cycle_circulation failed");
      }
      return detail::cycle_circulation_json(rep);
    };

    auto run_holonomy = [&](const Json& ho) -> Json {
      const auto cfg = detail::parse_holonomy_config(ho);
      const auto rep = klimax::cycles::analyze_nonhermitian_holonomy(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::multiscale_norms::detect_snowball_cycles: analyze_nonhermitian_holonomy failed");
      }
      return detail::nonhermitian_holonomy_json(rep);
    };

    auto run_schnakenberg = [&](const Json& so) -> Json {
      const auto cfg = detail::parse_schnakenberg_config(so);
      const auto rep = klimax::cycles::analyze_schnakenberg_affinity(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::multiscale_norms::detect_snowball_cycles: analyze_schnakenberg_affinity failed");
      }
      return detail::schnakenberg_json(rep);
    };

    auto run_intervention = [&](const Json& io) -> Json {
      const auto cfg = detail::parse_early_intervention_config(io);
      const auto rep = klimax::cycles::plan_early_intervention(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::multiscale_norms::detect_snowball_cycles: plan_early_intervention failed");
      }
      return detail::early_intervention_json(rep);
    };

    if (mode == "circulation") return run_circulation(has_circ ? p["circulation"] : p);
    if (mode == "holonomy") return run_holonomy(has_hol ? p["holonomy"] : p);
    if (mode == "schnakenberg") return run_schnakenberg(has_sch ? p["schnakenberg"] : p);
    if (mode == "intervention") return run_intervention(has_int ? p["intervention"] : p);
    if (mode == "all") {
      if (!has_circ && !has_hol && !has_sch && !has_int) {
        throw std::invalid_argument(
            "science::multiscale_norms::detect_snowball_cycles: mode 'all' requires at least one of 'circulation', 'holonomy', 'schnakenberg', or 'intervention'");
      }
      Json out = Json::object({{"ok", Json(true)}, {"mode", Json("all")}});
      if (has_circ) out.set("circulation", run_circulation(p["circulation"]));
      if (has_hol) out.set("holonomy", run_holonomy(p["holonomy"]));
      if (has_sch) out.set("schnakenberg", run_schnakenberg(p["schnakenberg"]));
      if (has_int) out.set("intervention", run_intervention(p["intervention"]));
      return out;
    }

    throw std::invalid_argument(
        "science::multiscale_norms::detect_snowball_cycles: unknown mode '" + mode +
        "' (expected 'circulation', 'holonomy', 'schnakenberg', 'intervention', or 'all')");
  }

  // --------------------------------------------------------------------------
  // 21. analyze_trajectory_snowball (klimax::cycles, ADR 0197)
  // --------------------------------------------------------------------------
  if (op == "analyze_trajectory_snowball") {
    const Json& p = (req.has("params") && req["params"].is_object()) ? req["params"] : req;
    const Json* xj = p.find("X");
    if (!xj) xj = p.find("trajectory");
    const Json* dj = p.find("D");
    if (!dj) dj = p.find("damage_series");
    if (!xj || xj->is_null() || !dj || dj->is_null()) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_trajectory_snowball: requires 'X' (N x d) and 'D' (length N)");
    }
    const auto X = detail::parse_double_matrix(*xj, "X");
    const auto D = detail::parse_double_vec(*dj, "D");

    klimax::cycles::TrajectorySnowballConfig cfg;
    cfg.dt = detail::json_double(p, "dt", cfg.dt);
    cfg.recurrence_radius = detail::json_double(p, "recurrence_radius", cfg.recurrence_radius);
    cfg.recurrence_percentile =
        detail::json_double(p, "recurrence_percentile", cfg.recurrence_percentile);
    cfg.min_loop_length = detail::json_int(p, "min_loop_length", cfg.min_loop_length);
    cfg.max_loop_length = detail::json_int(p, "max_loop_length", cfg.max_loop_length);
    cfg.n_surrogates = detail::json_int(p, "n_surrogates", cfg.n_surrogates);
    if (p.has("seed")) {
      cfg.seed = detail::json_u64(p, "seed", cfg.seed);
    }
    if (const Json* dtj = p.find("damage_threshold"); dtj) {
      cfg.damage_threshold = detail::require_finite(dtj->as_number(), "damage_threshold");
    }
    cfg.significance_alpha = detail::json_double(p, "significance_alpha", cfg.significance_alpha);
    cfg.transient_ratio_threshold =
        detail::json_double(p, "transient_ratio_threshold", cfg.transient_ratio_threshold);

    if (cfg.n_surrogates < 0 || cfg.min_loop_length < 2 || cfg.max_loop_length < 0 ||
        cfg.transient_ratio_threshold <= 0.0) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_trajectory_snowball: invalid configuration parameters");
    }

    const auto rep = klimax::cycles::detect_trajectory_snowball(X, D, cfg);
    if (!rep.ok) {
      throw std::invalid_argument(
          "science::multiscale_norms::analyze_trajectory_snowball: trajectory detection failed (require N >= 16, d >= 2, matching finite X and D, dt > 0, alpha in (0, 1))");
    }
    return detail::trajectory_snowball_json(rep);
  }

  throw std::invalid_argument("science::multiscale_norms: unknown operation '" + op + "'");
}

}  // namespace science::multiscale_norms
