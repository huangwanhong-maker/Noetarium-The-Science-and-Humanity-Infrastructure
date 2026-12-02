// Humanitarian-Law, Epistemic-Bias, Compound-Harm 2-Complex, Regional-Historical
// Meta-Legislation, and Civic Urban Empathy Field API Composition (ADR 0196).
//
// Exposes `domains/legislation/humanitarian` (`legislation::humanitarian`) over JSON
// via six validated operations (`science::humanitarian_api::answer`):
//   1. evaluate_survival_margin_profile
//   2. analyze_epistemic_bias_observer
//   3. analyze_compound_harm_complex
//   4. evaluate_meta_legislative_transposition
//   5. evaluate_urban_empathy_field
//   6. audit_humanitarian_firewall_suite

#pragma once

#include "json.hpp"

#include <legislation/humanitarian/humanitarian.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace science::humanitarian_api {

namespace detail {

using namespace legislation::humanitarian;

inline std::string normalize_key(std::string s) {
  std::string out;
  out.reserve(s.size());
  for (char ch : s) {
    const unsigned char u = static_cast<unsigned char>(ch);
    if (std::isalnum(u)) {
      out.push_back(static_cast<char>(std::tolower(u)));
    }
  }
  return out;
}

inline double require_finite(double v, const char* field_name) {
  if (!std::isfinite(v)) {
    throw std::invalid_argument(
        std::string("science::humanitarian_api: non-finite number for '") + field_name + "'");
  }
  return v;
}

inline double safe_json_num(double v) noexcept {
  return std::isfinite(v) ? v : 0.0;
}

inline double json_double(const Json& obj, const char* key, double fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return require_finite(v->as_number(), key);
}

inline bool json_bool(const Json& obj, const char* key, bool fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return v->as_bool();
}

inline std::size_t parse_exact_index(double num, const char* key) {
  constexpr double kMaxExact = 9007199254740992.0;
  if (!std::isfinite(num) || num < 0.0 || num > kMaxExact || std::floor(num) != num) {
    throw std::invalid_argument(
        std::string("science::humanitarian_api: invalid non-negative integer for '") + key + "'");
  }
  return static_cast<std::size_t>(num);
}

inline std::size_t json_index(const Json& obj, const char* key, std::size_t fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return parse_exact_index(v->as_number(), key);
}

inline std::string json_string(const Json& obj, const char* key, const std::string& fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return v->as_string();
}

template <std::size_t N>
inline std::array<double, N> parse_fixed_array(const Json& obj, const char* key,
                                               const std::array<double, N>& fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  if (!v->is_array() || v->size() != N) {
    throw std::invalid_argument(
        std::string("science::humanitarian_api: '") + key + "' must be an array of length " +
        std::to_string(N));
  }
  std::array<double, N> out{};
  for (std::size_t i = 0; i < N; ++i) {
    out[i] = require_finite((*v)[i].as_number(), key);
  }
  return out;
}

inline std::vector<std::size_t> parse_index_vec(const Json& arr, const char* key) {
  if (!arr.is_array()) {
    throw std::invalid_argument(std::string("science::humanitarian_api: '") + key + "' must be an array");
  }
  std::vector<std::size_t> out;
  out.reserve(arr.size());
  for (std::size_t i = 0; i < arr.size(); ++i) {
    out.push_back(parse_exact_index(arr[i].as_number(), key));
  }
  return out;
}

inline PurposeMode parse_purpose_mode(const Json& obj, PurposeMode fallback) {
  const Json* v = obj.find("purpose_mode");
  if (!v || v->is_null()) v = obj.find("purpose");
  if (!v || v->is_null()) return fallback;
  const std::string norm = normalize_key(v->as_string());
  if (norm == "diagnoseunderrecognition") return PurposeMode::DiagnoseUnderRecognition;
  if (norm == "auditepistemicbias") return PurposeMode::AuditEpistemicBias;
  if (norm == "protectsurvivalfloor") return PurposeMode::ProtectSurvivalFloor;
  if (norm == "evidentiarycontextannex") return PurposeMode::EvidentiaryContextAnnex;
  if (norm == "scalarpaintrading") return PurposeMode::ScalarPainTrading;
  if (norm == "interpersonsufferingoffset") return PurposeMode::InterPersonSufferingOffset;
  if (norm == "targetingoptimization") return PurposeMode::TargetingOptimization;
  if (norm == "coerciveriskscoring") return PurposeMode::CoerciveRiskScoring;
  throw std::invalid_argument("science::humanitarian_api: unknown purpose_mode '" + v->as_string() + "'");
}

inline UrbanTypology parse_urban_typology(const Json& obj, UrbanTypology fallback) {
  const Json* v = obj.find("typology");
  if (!v || v->is_null()) return fallback;
  const std::string norm = normalize_key(v->as_string());
  if (norm == "segregatedgated") return UrbanTypology::SegregatedGated;
  if (norm == "monofunctionaltransit") return UrbanTypology::MonofunctionalTransit;
  if (norm == "forcedunequalproximity") return UrbanTypology::ForcedUnequalProximity;
  if (norm == "empatheticmicropublicsquietpassage") return UrbanTypology::EmpatheticMicroPublicsQuietPassage;
  if (norm == "custom") return UrbanTypology::Custom;
  throw std::invalid_argument("science::humanitarian_api: unknown urban typology '" + v->as_string() + "'");
}

inline FaceRole parse_face_role(const std::string& raw) {
  const std::string norm = normalize_key(raw);
  if (norm.empty() || norm == "compoundfailurecascade" || norm == "compound") {
    return FaceRole::CompoundFailureCascade;
  }
  if (norm == "redundancyloop" || norm == "redundancy") {
    return FaceRole::RedundancyLoop;
  }
  throw std::invalid_argument("science::humanitarian_api: unknown face role '" + raw + "'");
}

inline Json firewall_json(const FirewallDecision& f) {
  return Json::object({
      {"requested_mode", std::string(purpose_mode_name(f.requested_mode))},
      {"verdict", std::string(firewall_verdict_name(f.verdict))},
      {"admitted", f.admitted},
      {"tradeoff_score", safe_json_num(f.tradeoff_score)},
      {"citation", f.citation},
      {"refusal_reason", f.refusal_reason},
  });
}

inline Json interval_json(const Interval3& iv) {
  return Json::object({
      {"low", safe_json_num(iv.low)},
      {"best", safe_json_num(iv.best)},
      {"high", safe_json_num(iv.high)},
  });
}

template <std::size_t N>
inline Json array_json(const std::array<double, N>& a) {
  Json out = Json::array();
  for (double x : a) out.push(safe_json_num(x));
  return out;
}

inline Json vec_double_json(const std::vector<double>& v) {
  Json out = Json::array();
  for (double x : v) out.push(safe_json_num(x));
  return out;
}

inline Json vec_index_json(const std::vector<std::size_t>& v) {
  Json out = Json::array();
  for (std::size_t x : v) out.push(static_cast<double>(x));
  return out;
}

inline Json vec_string_json(const std::vector<std::string>& v) {
  Json out = Json::array();
  for (const auto& s : v) out.push(s);
  return out;
}

inline Json projection_pass_json(const EpistemicProjectionPass& p) {
  return Json::object({
      {"lived_profile", array_json(p.lived_profile)},
      {"perceived_profile", array_json(p.perceived_profile)},
      {"gap_vector", array_json(p.gap_vector)},
      {"components_l1", Json::object({
          {"observational_blindness", safe_json_num(p.component_l1[0])},
          {"psychic_numbing", safe_json_num(p.component_l1[1])},
          {"baseline_normalization", safe_json_num(p.component_l1[2])},
          {"testimonial_readability", safe_json_num(p.component_l1[3])},
          {"scalar_averaging_erasure", safe_json_num(p.component_l1[4])},
      })},
      {"component_shares", Json::object({
          {"observational_blindness", safe_json_num(p.component_share[0])},
          {"psychic_numbing", safe_json_num(p.component_share[1])},
          {"baseline_normalization", safe_json_num(p.component_share[2])},
          {"testimonial_readability", safe_json_num(p.component_share[3])},
          {"scalar_averaging_erasure", safe_json_num(p.component_share[4])},
      })},
      {"silent_miss_rate", safe_json_num(p.silent_miss_rate)},
      {"psychic_numbing_factor", safe_json_num(p.psychic_numbing_factor)},
      {"normalization_factor", safe_json_num(p.normalization_factor)},
      {"testimonial_survival_factor", safe_json_num(p.testimonial_survival_factor)},
      {"gap_l1", safe_json_num(p.gap_l1)},
      {"gap_l2", safe_json_num(p.gap_l2)},
      {"gap_linf", safe_json_num(p.gap_linf)},
      {"recognition_ratio", safe_json_num(p.recognition_ratio)},
      {"decomposition_conservation_residual", safe_json_num(p.decomposition_conservation_residual)},
  });
}

inline Json architecture_eval_json(const ArchitectureEvaluation& a) {
  return Json::object({
      {"cech_h1_max_cycle_holonomy", safe_json_num(a.cech_h1_max_cycle_holonomy)},
      {"cech_h1_harmonic_norm", safe_json_num(a.cech_h1_harmonic_norm)},
      {"is_globally_gluable", a.is_globally_gluable},
      {"min_survival_floor_preservation", safe_json_num(a.min_survival_floor_preservation)},
      {"mean_survival_floor_preservation", safe_json_num(a.mean_survival_floor_preservation)},
      {"subsidiarity_flexibility_index", safe_json_num(a.subsidiarity_flexibility_index)},
      {"anti_juridification_compatibility", safe_json_num(a.anti_juridification_compatibility)},
  });
}

}  // namespace detail

inline Json answer(const Json& req) {
  if (!req.is_object()) {
    throw std::invalid_argument("science::humanitarian_api: request must be a JSON object");
  }
  const std::string op = detail::json_string(req, "op", "");
  const Json& p = (req.has("params") && req["params"].is_object()) ? req["params"] : req;

  using namespace legislation::humanitarian;

  // --------------------------------------------------------------------------
  // 1. evaluate_survival_margin_profile
  // --------------------------------------------------------------------------
  if (op == "evaluate_survival_margin_profile") {
    SurvivalMarginInput in;
    in.purpose = detail::parse_purpose_mode(p, PurposeMode::ProtectSurvivalFloor);
    in.capacity = detail::parse_fixed_array<kCapacityDim>(p, "capacity", in.capacity);
    in.survival_floor = detail::parse_fixed_array<kCapacityDim>(p, "survival_floor", in.survival_floor);
    in.deprivation = detail::parse_fixed_array<kCapacityDim>(p, "deprivation", in.deprivation);
    in.relational_dependency_multiplier =
        detail::json_double(p, "relational_dependency_multiplier", in.relational_dependency_multiplier);
    in.historical_stress_depletion =
        detail::json_double(p, "historical_stress_depletion", in.historical_stress_depletion);
    in.spacetime_urgency_factor =
        detail::json_double(p, "spacetime_urgency_factor", in.spacetime_urgency_factor);

    for (std::size_t k = 0; k < kCapacityDim; ++k) {
      if (in.capacity[k] < 0.0) {
        throw std::invalid_argument("evaluate_survival_margin_profile: 'capacity' entries must be >= 0");
      }
      if (in.survival_floor[k] <= 0.0) {
        throw std::invalid_argument("evaluate_survival_margin_profile: 'survival_floor' entries must be > 0");
      }
      if (in.deprivation[k] < 0.0) {
        throw std::invalid_argument("evaluate_survival_margin_profile: 'deprivation' entries must be >= 0");
      }
    }
    if (in.relational_dependency_multiplier < 1.0) {
      throw std::invalid_argument(
          "evaluate_survival_margin_profile: 'relational_dependency_multiplier' must be >= 1.0");
    }
    if (in.historical_stress_depletion < 0.0 || in.spacetime_urgency_factor < 0.0) {
      throw std::invalid_argument(
          "evaluate_survival_margin_profile: 'historical_stress_depletion' and 'spacetime_urgency_factor' must be >= 0");
    }

    const auto rep = evaluate_survival_margin_profile(in);
    Json dims = Json::array();
    for (const auto& d : rep.dimensions) {
      dims.push(Json::object({
          {"dimension_name", d.dimension_name},
          {"capacity", detail::safe_json_num(d.capacity)},
          {"survival_floor", detail::safe_json_num(d.survival_floor)},
          {"deprivation", detail::safe_json_num(d.deprivation)},
          {"pre_margin", detail::safe_json_num(d.pre_margin)},
          {"post_capacity", detail::safe_json_num(d.post_capacity)},
          {"post_margin", detail::safe_json_num(d.post_margin)},
          {"relative_margin_erosion", detail::safe_json_num(d.relative_margin_erosion)},
          {"barrier_vulnerability_index", detail::safe_json_num(d.barrier_vulnerability_index)},
          {"breach_deficit", detail::safe_json_num(d.breach_deficit)},
          {"normalized_breach_depth", detail::safe_json_num(d.normalized_breach_depth)},
          {"pre_existing_breach", d.pre_existing_breach},
          {"margin_breach", d.margin_breach},
          {"unbounded_marginal_divergence", d.unbounded_marginal_divergence},
      }));
    }

    return Json::object({
        {"op", op},
        {"firewall", detail::firewall_json(rep.firewall)},
        {"context_multiplier", detail::safe_json_num(rep.context_multiplier)},
        {"dimensions", std::move(dims)},
        {"peak_relative_margin_erosion", detail::safe_json_num(rep.peak_relative_margin_erosion)},
        {"peak_vulnerability_index", detail::safe_json_num(rep.peak_vulnerability_index)},
        {"floor_breach_count", static_cast<double>(rep.floor_breach_count)},
        {"breached_dimensions", detail::vec_string_json(rep.breached_dimensions)},
        {"margin_breach", rep.margin_breach},
        {"unbounded_marginal_divergence", rep.unbounded_marginal_divergence},
        {"floor_status", rep.floor_status},
        {"crosses_ireland_v_uk_contextual_severity", rep.crosses_ireland_v_uk_contextual_severity},
        {"crosses_mss_material_destitution_threshold", rep.crosses_mss_material_destitution_threshold},
        {"crosses_ihl_basic_survival_core", rep.crosses_ihl_basic_survival_core},
        {"scalar_interperson_tradeoff_prohibited", rep.scalar_interperson_tradeoff_prohibited},
        {"interperson_tradeoff_score", detail::safe_json_num(rep.interperson_tradeoff_score)},
        {"register_r_suffering_vector", detail::array_json(rep.register_r_suffering_vector)},
    });
  }

  // --------------------------------------------------------------------------
  // 2. analyze_epistemic_bias_observer
  // --------------------------------------------------------------------------
  if (op == "analyze_epistemic_bias_observer") {
    EpistemicBiasInput in;
    in.purpose = detail::parse_purpose_mode(p, PurposeMode::AuditEpistemicBias);
    in.lived_suffering_best =
        detail::parse_fixed_array<kCapacityDim>(p, "lived_suffering_best", in.lived_suffering_best);
    if (p.has("lived_suffering_low") && p.has("lived_suffering_high")) {
      in.use_explicit_intervals = true;
      in.lived_suffering_low =
          detail::parse_fixed_array<kCapacityDim>(p, "lived_suffering_low", in.lived_suffering_low);
      in.lived_suffering_high =
          detail::parse_fixed_array<kCapacityDim>(p, "lived_suffering_high", in.lived_suffering_high);
    } else {
      in.use_explicit_intervals = detail::json_bool(p, "use_explicit_intervals", false);
    }
    in.default_interval_half_width =
        detail::json_double(p, "default_interval_half_width", in.default_interval_half_width);
    in.observer_spacetime_distance =
        detail::json_double(p, "observer_spacetime_distance", in.observer_spacetime_distance);
    in.observer_relational_distance =
        detail::json_double(p, "observer_relational_distance", in.observer_relational_distance);
    in.data_access_coverage = detail::json_double(p, "data_access_coverage", in.data_access_coverage);
    in.institutional_bandwidth = detail::json_double(p, "institutional_bandwidth", in.institutional_bandwidth);
    in.affected_population = detail::json_double(p, "affected_population", in.affected_population);
    in.psychic_numbing_alpha = detail::json_double(p, "psychic_numbing_alpha", in.psychic_numbing_alpha);
    in.chronic_baseline_exposure =
        detail::json_double(p, "chronic_baseline_exposure", in.chronic_baseline_exposure);
    in.observer_habituation = detail::json_double(p, "observer_habituation", in.observer_habituation);
    in.testimonial_credibility_discount =
        detail::json_double(p, "testimonial_credibility_discount", in.testimonial_credibility_discount);
    in.readability_gap_discount =
        detail::json_double(p, "readability_gap_discount", in.readability_gap_discount);
    in.scalar_averaging_reliance =
        detail::json_double(p, "scalar_averaging_reliance", in.scalar_averaging_reliance);
    in.population_tail_to_mean_ratio =
        detail::json_double(p, "population_tail_to_mean_ratio", in.population_tail_to_mean_ratio);

    const Json& iv = (p.has("intervention") && p["intervention"].is_object()) ? p["intervention"] : p;
    in.intervention.contextual_evidence_annex_strength =
        detail::json_double(iv, "contextual_evidence_annex_strength", 0.0);
    in.intervention.survivor_testimony_weight =
        detail::json_double(iv, "survivor_testimony_weight", 0.0);
    in.intervention.urban_encounter_distance_reduction =
        detail::json_double(iv, "urban_encounter_distance_reduction", 0.0);
    in.intervention.disaggregated_tail_reporting =
        detail::json_double(iv, "disaggregated_tail_reporting", 0.0);

    for (std::size_t k = 0; k < kCapacityDim; ++k) {
      if (in.lived_suffering_best[k] < 0.0) {
        throw std::invalid_argument("analyze_epistemic_bias_observer: 'lived_suffering_best' must be >= 0");
      }
    }
    if (in.affected_population < 1.0) {
      throw std::invalid_argument("analyze_epistemic_bias_observer: 'affected_population' must be >= 1.0");
    }
    if (in.data_access_coverage <= 0.0 || in.data_access_coverage > 1.0 ||
        in.institutional_bandwidth <= 0.0 || in.institutional_bandwidth > 1.0) {
      throw std::invalid_argument(
          "analyze_epistemic_bias_observer: 'data_access_coverage' and 'institutional_bandwidth' must be in (0, 1]");
    }
    if (in.observer_spacetime_distance < 0.0 || in.observer_relational_distance < 0.0 ||
        in.psychic_numbing_alpha < 0.0 || in.psychic_numbing_alpha > 1.0 ||
        in.population_tail_to_mean_ratio < 1.0) {
      throw std::invalid_argument("analyze_epistemic_bias_observer: invalid observer distance or scaling parameter");
    }

    const auto rep = analyze_epistemic_bias_observer(in);
    Json lived_ivs = Json::array();
    Json perc_ivs = Json::array();
    for (std::size_t k = 0; k < kCapacityDim; ++k) {
      lived_ivs.push(detail::interval_json(rep.lived_intervals[k]));
      perc_ivs.push(detail::interval_json(rep.perceived_intervals[k]));
    }

    return Json::object({
        {"op", op},
        {"firewall", detail::firewall_json(rep.firewall)},
        {"baseline", detail::projection_pass_json(rep.baseline_best)},
        {"lived_intervals", std::move(lived_ivs)},
        {"perceived_intervals", std::move(perc_ivs)},
        {"gap_l1_interval", detail::interval_json(rep.gap_l1_interval)},
        {"gap_l2_interval", detail::interval_json(rep.gap_l2_interval)},
        {"recognition_ratio_interval", detail::interval_json(rep.recognition_ratio_interval)},
        {"debiased", detail::projection_pass_json(rep.debiased_best)},
        {"debiased_gap_l1_interval", detail::interval_json(rep.debiased_gap_l1_interval)},
        {"debiased_recognition_ratio_interval",
         detail::interval_json(rep.debiased_recognition_ratio_interval)},
        {"debiasing_gap_l1_reduction", detail::safe_json_num(rep.debiasing_gap_l1_reduction)},
        {"debiasing_relative_gain", detail::safe_json_num(rep.debiasing_relative_gain)},
        {"component_reduction_l1", Json::object({
            {"observational_blindness", detail::safe_json_num(rep.component_reduction_l1[0])},
            {"psychic_numbing", detail::safe_json_num(rep.component_reduction_l1[1])},
            {"baseline_normalization", detail::safe_json_num(rep.component_reduction_l1[2])},
            {"testimonial_readability", detail::safe_json_num(rep.component_reduction_l1[3])},
            {"scalar_averaging_erasure", detail::safe_json_num(rep.component_reduction_l1[4])},
        })},
        {"interval_ordering_preserved", rep.interval_ordering_preserved},
    });
  }

  // --------------------------------------------------------------------------
  // 3. analyze_compound_harm_complex
  // --------------------------------------------------------------------------
  if (op == "analyze_compound_harm_complex") {
    const PurposeMode pm = detail::parse_purpose_mode(p, PurposeMode::ProtectSurvivalFloor);
    CompoundHarmInput in = canonical_ewipa_lifeline_complex(pm);

    if (const Json* nodes_j = p.find("nodes"); nodes_j && !nodes_j->is_null()) {
      if (!nodes_j->is_array() || nodes_j->size() == 0) {
        throw std::invalid_argument("analyze_compound_harm_complex: 'nodes' must be a non-empty array");
      }
      in.nodes.clear();
      in.edges.clear();
      in.faces.clear();
      for (std::size_t i = 0; i < nodes_j->size(); ++i) {
        const Json& nj = (*nodes_j)[i];
        LifelineNode node;
        node.id = detail::json_string(nj, "id", "node_" + std::to_string(i));
        node.category = detail::json_string(nj, "category", "lifeline");
        node.population_served = detail::json_double(nj, "population_served", 1000.0);
        node.node_weight = detail::json_double(nj, "node_weight", 1.0);
        node.redundancy_reserve = detail::json_double(nj, "redundancy_reserve", 0.2);
        node.initial_shock = detail::json_double(nj, "initial_shock", 0.0);
        if (node.population_served < 0.0 || node.node_weight <= 0.0 || node.redundancy_reserve < 0.0 ||
            node.initial_shock < 0.0 || node.initial_shock > 1.0) {
          throw std::invalid_argument("analyze_compound_harm_complex: invalid lifeline node parameters");
        }
        in.nodes.push_back(std::move(node));
      }

      if (const Json* edges_j = p.find("edges"); edges_j && !edges_j->is_null()) {
        if (!edges_j->is_array()) {
          throw std::invalid_argument("analyze_compound_harm_complex: 'edges' must be an array");
        }
        for (std::size_t i = 0; i < edges_j->size(); ++i) {
          const Json& ej = (*edges_j)[i];
          LifelineEdge edge;
          edge.u = detail::json_index(ej, "u", 0);
          edge.v = detail::json_index(ej, "v", 0);
          edge.capacity = detail::json_double(ej, "capacity", 100.0);
          edge.weight = detail::json_double(ej, "weight", 1.0);
          edge.dependency_coupling = detail::json_double(ej, "dependency_coupling", 0.35);
          if (edge.u >= in.nodes.size() || edge.v >= in.nodes.size() || edge.u == edge.v) {
            throw std::invalid_argument("analyze_compound_harm_complex: edge endpoint out of range or self-loop");
          }
          if (edge.capacity <= 0.0 || edge.weight <= 0.0 || edge.dependency_coupling < 0.0 ||
              edge.dependency_coupling > 1.0) {
            throw std::invalid_argument("analyze_compound_harm_complex: invalid lifeline edge parameter");
          }
          in.edges.push_back(edge);
        }
      }

      if (const Json* faces_j = p.find("faces"); faces_j && !faces_j->is_null()) {
        if (!faces_j->is_array()) {
          throw std::invalid_argument("analyze_compound_harm_complex: 'faces' must be an array");
        }
        for (std::size_t i = 0; i < faces_j->size(); ++i) {
          const Json& fj = (*faces_j)[i];
          CompoundDependencyFace face;
          face.face_id = detail::json_string(fj, "face_id", "face_" + std::to_string(i));
          face.role = detail::parse_face_role(detail::json_string(fj, "role", "CompoundFailureCascade"));
          if (const Json* eij = fj.find("edge_indices"); eij && !eij->is_null()) {
            face.edge_indices = detail::parse_index_vec(*eij, "edge_indices");
          }
          if (const Json* tvj = fj.find("trigger_vertices"); tvj && !tvj->is_null()) {
            face.trigger_vertices = detail::parse_index_vec(*tvj, "trigger_vertices");
          }
          face.target_vertex = detail::json_index(fj, "target_vertex", 0);
          face.face_weight = detail::json_double(fj, "face_weight", 1.0);
          face.synergy_coupling = detail::json_double(fj, "synergy_coupling", 0.55);
          face.irreversibility_rate = detail::json_double(fj, "irreversibility_rate", 0.35);
          if (face.target_vertex >= in.nodes.size() || face.face_weight <= 0.0 || face.synergy_coupling < 0.0) {
            throw std::invalid_argument("analyze_compound_harm_complex: invalid 2-cell face specification");
          }
          in.faces.push_back(std::move(face));
        }
      }

      in.source_node = detail::json_index(p, "source_node", 0);
      in.sink_node = detail::json_index(p, "sink_node", in.nodes.size() > 1 ? in.nodes.size() - 1 : 0);
    } else {
      in.source_node = detail::json_index(p, "source_node", in.source_node);
      in.sink_node = detail::json_index(p, "sink_node", in.sink_node);
    }

    in.cascade_steps = detail::json_index(p, "cascade_steps", in.cascade_steps);
    in.evacuation_protection_fraction =
        detail::json_double(p, "evacuation_protection_fraction", in.evacuation_protection_fraction);
    in.acute_irreversible_mortality_rate =
        detail::json_double(p, "acute_irreversible_mortality_rate", in.acute_irreversible_mortality_rate);

    if (in.source_node >= in.nodes.size() || in.sink_node >= in.nodes.size()) {
      throw std::invalid_argument("analyze_compound_harm_complex: source_node or sink_node out of range");
    }
    if (in.cascade_steps < 1 || in.cascade_steps > 100) {
      throw std::invalid_argument("analyze_compound_harm_complex: 'cascade_steps' must lie in [1, 100]");
    }

    const auto rep = analyze_compound_harm_complex(in);
    Json edge_curvs = Json::array();
    for (const auto& ec : rep.edge_curvatures) {
      edge_curvs.push(Json::object({
          {"edge_index", static_cast<double>(ec.edge_index)},
          {"u", static_cast<double>(ec.u)},
          {"v", static_cast<double>(ec.v)},
          {"graph_forman_ricci", detail::safe_json_num(ec.graph_forman_ricci)},
          {"augmented_forman_ricci", detail::safe_json_num(ec.augmented_forman_ricci)},
          {"is_negative_bottleneck", ec.is_negative_bottleneck},
          {"in_survival_min_cut", ec.in_survival_min_cut},
      }));
    }
    Json prio = Json::array();
    for (const auto& item : rep.protection_priority_ranking) {
      prio.push(Json::object({
          {"node_index", static_cast<double>(item.node_index)},
          {"node_id", item.node_id},
          {"category", item.category},
          {"node_forman_ricci", detail::safe_json_num(item.node_forman_ricci)},
          {"final_impairment", detail::safe_json_num(item.final_impairment)},
          {"protection_priority_score", detail::safe_json_num(item.protection_priority_score)},
      }));
    }

    return Json::object({
        {"op", op},
        {"firewall", detail::firewall_json(rep.firewall)},
        {"valid_complex", rep.valid_complex},
        {"edge_curvatures", std::move(edge_curvs)},
        {"node_curvatures", detail::vec_double_json(rep.node_curvatures)},
        {"min_edge_curvature", detail::safe_json_num(rep.min_edge_curvature)},
        {"most_negative_bottleneck_edge", static_cast<double>(rep.most_negative_bottleneck_edge)},
        {"negative_bottleneck_edge_count", static_cast<double>(rep.negative_bottleneck_edge_count)},
        {"direct_primary_harm", detail::safe_json_num(rep.direct_primary_harm)},
        {"edge_only_cascade_harm", detail::safe_json_num(rep.edge_only_cascade_harm)},
        {"total_compound_harm", detail::safe_json_num(rep.total_compound_harm)},
        {"indirect_reverberating_harm", detail::safe_json_num(rep.indirect_reverberating_harm)},
        {"compound_two_cell_excess", detail::safe_json_num(rep.compound_two_cell_excess)},
        {"reverberating_amplification_ratio", detail::safe_json_num(rep.reverberating_amplification_ratio)},
        {"final_node_impairments", detail::vec_double_json(rep.final_node_impairments)},
        {"trajectory_total_harm", detail::vec_double_json(rep.trajectory_total_harm)},
        {"path_disrupt_then_evacuate_harm", detail::safe_json_num(rep.path_disrupt_then_evacuate_harm)},
        {"path_evacuate_then_disrupt_harm", detail::safe_json_num(rep.path_evacuate_then_disrupt_harm)},
        {"procedural_holonomy_gap", detail::safe_json_num(rep.procedural_holonomy_gap)},
        {"identical_terminal_infrastructure_damage", rep.identical_terminal_infrastructure_damage},
        {"order_sensitivity_detected", rep.order_sensitivity_detected},
        {"survival_corridor_min_cut_capacity", detail::safe_json_num(rep.survival_corridor_min_cut_capacity)},
        {"min_cut_edge_indices", detail::vec_index_json(rep.min_cut_edge_indices)},
        {"protection_priority_ranking", std::move(prio)},
    });
  }

  // --------------------------------------------------------------------------
  // 4. evaluate_meta_legislative_transposition
  // --------------------------------------------------------------------------
  if (op == "evaluate_meta_legislative_transposition") {
    const PurposeMode pm = detail::parse_purpose_mode(p, PurposeMode::EvidentiaryContextAnnex);
    MetaLegislationInput in = canonical_four_forum_humanitarian_site(pm);

    if (const Json* forums_j = p.find("forums"); forums_j && !forums_j->is_null()) {
      if (!forums_j->is_array() || forums_j->size() < 2) {
        throw std::invalid_argument(
            "evaluate_meta_legislative_transposition: 'forums' must be an array with at least 2 forums");
      }
      in.forums.clear();
      in.overlaps.clear();
      for (std::size_t i = 0; i < forums_j->size(); ++i) {
        const Json& fj = (*forums_j)[i];
        LegalForumSpacetime f;
        f.forum_id = detail::json_string(fj, "forum_id", "forum_" + std::to_string(i));
        f.legal_family = detail::json_string(fj, "legal_family", "Regional");
        f.authentic_language = detail::json_string(fj, "authentic_language", "EN");
        f.survival_floor_commitment = detail::json_double(fj, "survival_floor_commitment", 0.90);
        f.procedural_coordinate = detail::json_double(fj, "procedural_coordinate", 0.0);
        f.vclt_semantic_profile =
            detail::parse_fixed_array<3>(fj, "vclt_semantic_profile", f.vclt_semantic_profile);
        f.social_fact_autonomy = detail::json_double(fj, "social_fact_autonomy", 0.50);
        f.historical_context_distance = detail::json_double(fj, "historical_context_distance", 0.30);
        in.forums.push_back(std::move(f));
      }
      if (const Json* ov_j = p.find("overlaps"); ov_j && !ov_j->is_null()) {
        if (!ov_j->is_array()) {
          throw std::invalid_argument("evaluate_meta_legislative_transposition: 'overlaps' must be an array");
        }
        for (std::size_t i = 0; i < ov_j->size(); ++i) {
          const Json& ej = (*ov_j)[i];
          ForumOverlapEdge ov;
          ov.u = detail::json_index(ej, "u", 0);
          ov.v = detail::json_index(ej, "v", 0);
          ov.statutory_translation_twist = detail::json_double(ej, "statutory_translation_twist", 0.0);
          if (ov.u >= in.forums.size() || ov.v >= in.forums.size() || ov.u == ov.v) {
            throw std::invalid_argument("evaluate_meta_legislative_transposition: overlap endpoint out of range");
          }
          in.overlaps.push_back(ov);
        }
      }
    }

    in.universal_floor_invariant_target =
        detail::json_double(p, "universal_floor_invariant_target", in.universal_floor_invariant_target);
    in.meta_quotient_reconciliation_strength = detail::json_double(
        p, "meta_quotient_reconciliation_strength", in.meta_quotient_reconciliation_strength);
    if (in.universal_floor_invariant_target <= 0.0 || in.universal_floor_invariant_target > 1.0 ||
        in.meta_quotient_reconciliation_strength < 0.0 || in.meta_quotient_reconciliation_strength > 1.0) {
      throw std::invalid_argument(
          "evaluate_meta_legislative_transposition: target must be in (0, 1] and reconciliation in [0, 1]");
    }

    const Json& pg = (p.has("process_gates") && p["process_gates"].is_object()) ? p["process_gates"] : p;
    in.process_gates.ria_completed = detail::json_bool(pg, "ria_completed", in.process_gates.ria_completed);
    in.process_gates.victim_consultation_completed =
        detail::json_bool(pg, "victim_consultation_completed", in.process_gates.victim_consultation_completed);
    in.process_gates.competence_check_passed =
        detail::json_bool(pg, "competence_check_passed", in.process_gates.competence_check_passed);
    in.process_gates.proportionality_verified =
        detail::json_bool(pg, "proportionality_verified", in.process_gates.proportionality_verified);
    in.process_gates.sunset_review_clause_present =
        detail::json_bool(pg, "sunset_review_clause_present", in.process_gates.sunset_review_clause_present);
    in.process_gates.section_3_5_third_party_effects_audited = detail::json_bool(
        pg, "section_3_5_third_party_effects_audited", in.process_gates.section_3_5_third_party_effects_audited);

    const auto rep = evaluate_meta_legislative_transposition(in);
    return Json::object({
        {"op", op},
        {"firewall", detail::firewall_json(rep.firewall)},
        {"valid_site", rep.valid_site},
        {"naive_uniform", detail::architecture_eval_json(rep.naive_uniform)},
        {"second_order_meta", detail::architecture_eval_json(rep.second_order_meta)},
        {"h1_obstruction_reduction", detail::safe_json_num(rep.h1_obstruction_reduction)},
        {"survival_floor_gain", detail::safe_json_num(rep.survival_floor_gain)},
        {"subsidiarity_gain", detail::safe_json_num(rep.subsidiarity_gain)},
        {"anti_juridification_gain", detail::safe_json_num(rep.anti_juridification_gain)},
        {"meta_dominates_naive", rep.meta_dominates_naive},
        {"process_audit", Json::object({
            {"gates_passed", static_cast<double>(rep.process_audit.gates_passed)},
            {"gates_total", static_cast<double>(rep.process_audit.gates_total)},
            {"all_gates_passed", rep.process_audit.all_gates_passed},
            {"section_3_5_compliant", rep.process_audit.section_3_5_compliant},
            {"missing_gates", detail::vec_string_json(rep.process_audit.missing_gates)},
            {"section_3_5_citation", rep.process_audit.section_3_5_citation},
        })},
        {"ready_for_enactment", rep.ready_for_enactment},
    });
  }

  // --------------------------------------------------------------------------
  // 5. evaluate_urban_empathy_field
  // --------------------------------------------------------------------------
  if (op == "evaluate_urban_empathy_field") {
    const PurposeMode pm = detail::parse_purpose_mode(p, PurposeMode::AuditEpistemicBias);
    const UrbanTypology typ =
        detail::parse_urban_typology(p, UrbanTypology::EmpatheticMicroPublicsQuietPassage);
    UrbanEmpathyInput in = urban_typology_preset(typ, pm);
    in.typology = typ;

    const bool has_custom_override =
        p.has("spatial_distance") || p.has("relational_distance") || p.has("cross_group_exposure") ||
        p.has("equal_status_index") || p.has("voluntary_agency_index") ||
        p.has("quiet_passage_sanctuary_index") || p.has("surveillance_intrusion_index") ||
        p.has("spectacle_exposure_index");
    in.override_preset_parameters = has_custom_override || (typ == UrbanTypology::Custom);

    in.spatial_distance = detail::json_double(p, "spatial_distance", in.spatial_distance);
    in.relational_distance = detail::json_double(p, "relational_distance", in.relational_distance);
    in.cross_group_exposure = detail::json_double(p, "cross_group_exposure", in.cross_group_exposure);
    in.equal_status_index = detail::json_double(p, "equal_status_index", in.equal_status_index);
    in.voluntary_agency_index = detail::json_double(p, "voluntary_agency_index", in.voluntary_agency_index);
    in.quiet_passage_sanctuary_index =
        detail::json_double(p, "quiet_passage_sanctuary_index", in.quiet_passage_sanctuary_index);
    in.surveillance_intrusion_index =
        detail::json_double(p, "surveillance_intrusion_index", in.surveillance_intrusion_index);
    in.spectacle_exposure_index =
        detail::json_double(p, "spectacle_exposure_index", in.spectacle_exposure_index);

    if (in.spatial_distance < 0.0 || in.relational_distance < 0.0) {
      throw std::invalid_argument("evaluate_urban_empathy_field: spatial and relational distances must be >= 0");
    }
    if (in.cross_group_exposure < 0.0 || in.cross_group_exposure > 1.0 ||
        in.equal_status_index < 0.0 || in.equal_status_index > 1.0 ||
        in.voluntary_agency_index < 0.0 || in.voluntary_agency_index > 1.0 ||
        in.quiet_passage_sanctuary_index < 0.0 || in.quiet_passage_sanctuary_index > 1.0 ||
        in.surveillance_intrusion_index < 0.0 || in.surveillance_intrusion_index > 1.0 ||
        in.spectacle_exposure_index < 0.0 || in.spectacle_exposure_index > 1.0) {
      throw std::invalid_argument("evaluate_urban_empathy_field: normalized indices must lie in [0, 1]");
    }

    const auto rep = evaluate_urban_empathy_field(in);
    return Json::object({
        {"op", op},
        {"firewall", detail::firewall_json(rep.firewall)},
        {"typology", rep.typology_label},
        {"spatial_distance", detail::safe_json_num(rep.spatial_distance)},
        {"relational_distance", detail::safe_json_num(rep.relational_distance)},
        {"cross_group_exposure", detail::safe_json_num(rep.cross_group_exposure)},
        {"equal_status_index", detail::safe_json_num(rep.equal_status_index)},
        {"voluntary_agency_index", detail::safe_json_num(rep.voluntary_agency_index)},
        {"quiet_passage_sanctuary_index", detail::safe_json_num(rep.quiet_passage_sanctuary_index)},
        {"surveillance_intrusion_index", detail::safe_json_num(rep.surveillance_intrusion_index)},
        {"spectacle_exposure_index", detail::safe_json_num(rep.spectacle_exposure_index)},
        {"distance_attenuation_base", detail::safe_json_num(rep.distance_attenuation_base)},
        {"allport_contact_quality", detail::safe_json_num(rep.allport_contact_quality)},
        {"hostility_backlash_index", detail::safe_json_num(rep.hostility_backlash_index)},
        {"observer_projection_fidelity", detail::safe_json_num(rep.observer_projection_fidelity)},
        {"pain_blindness_bias", detail::safe_json_num(rep.pain_blindness_bias)},
        {"allport_equal_status_satisfied", rep.allport_equal_status_satisfied},
        {"allport_boundary_violated", rep.allport_boundary_violated},
        {"dignity_preserved_without_surveillance_or_spectacle",
         rep.dignity_preserved_without_surveillance_or_spectacle},
        {"equivalent_encounter_distance_reduction",
         detail::safe_json_num(rep.equivalent_encounter_distance_reduction)},
        {"bridged_epistemic_gap_l1", detail::safe_json_num(rep.bridged_epistemic_gap_l1)},
    });
  }

  // --------------------------------------------------------------------------
  // 6. audit_humanitarian_firewall_suite
  // --------------------------------------------------------------------------
  if (op == "audit_humanitarian_firewall_suite") {
    const auto a = run_humanitarian_firewall_audit();
    return Json::object({
        {"op", op},
        {"prohibited_modes_tested", static_cast<double>(a.prohibited_modes_tested)},
        {"prohibited_modes_refused", static_cast<double>(a.prohibited_modes_refused)},
        {"admissible_modes_tested", static_cast<double>(a.admissible_modes_tested)},
        {"admissible_modes_admitted", static_cast<double>(a.admissible_modes_admitted)},
        {"all_prohibited_modes_deterministically_refused",
         a.all_prohibited_modes_deterministically_refused},
        {"all_admissible_modes_admitted", a.all_admissible_modes_admitted},
        {"billionaire_erosion", detail::safe_json_num(a.billionaire_erosion)},
        {"buffer_breach_detected", a.buffer_breach_detected},
        {"buffer_crosses_ireland_v_uk", a.buffer_crosses_ireland_v_uk},
        {"buffer_crosses_mss", a.buffer_crosses_mss},
        {"decomposition_residual", detail::safe_json_num(a.decomposition_residual)},
        {"intervals_ordered", a.intervals_ordered},
        {"debiasing_relative_gain", detail::safe_json_num(a.debiasing_relative_gain)},
        {"min_bottleneck_curvature", detail::safe_json_num(a.min_bottleneck_curvature)},
        {"cascade_amplification_ratio", detail::safe_json_num(a.cascade_amplification_ratio)},
        {"procedural_holonomy_gap", detail::safe_json_num(a.procedural_holonomy_gap)},
        {"targeting_mode_withheld_min_cut", a.targeting_mode_withheld_min_cut},
        {"naive_h1_norm", detail::safe_json_num(a.naive_h1_norm)},
        {"meta_h1_norm", detail::safe_json_num(a.meta_h1_norm)},
        {"meta_dominates_naive", a.meta_dominates_naive},
        {"missing_section_3_5_blocks_enactment", a.missing_section_3_5_blocks_enactment},
        {"segregated_blindness", detail::safe_json_num(a.segregated_blindness)},
        {"forced_proximity_backlash", detail::safe_json_num(a.forced_proximity_backlash)},
        {"empathetic_blindness", detail::safe_json_num(a.empathetic_blindness)},
        {"empathetic_backlash", detail::safe_json_num(a.empathetic_backlash)},
        {"allport_boundary_verified", a.allport_boundary_verified},
        {"overall_audit_passed", a.overall_audit_passed},
        {"section_3_6_citation", a.section_3_6_citation},
    });
  }

  throw std::invalid_argument("science::humanitarian_api: unknown operation '" + op + "'");
}

}  // namespace science::humanitarian_api
