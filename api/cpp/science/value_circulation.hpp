// Multi-Scale Global Value Circulation Compositional Science Library (ADR 0200).
//
// Pure header-only C++20 thin compositional layer in `namespace science::value_circulation`,
// directly composing verified Noetarium foundations with zero duplicate mathematical kernels
// and zero upstream DAG modifications:
//   - klimax::cycles    (discrete Helmholtz-Hodge decomposition, Stokes 2-cell curl,
//                        Schnakenberg stochastic cycle affinity, non-Hermitian Pancharatnam
//                        holonomy & Petermann factor, empirical Levy-area snowball detection,
//                        minimal loop-cutting vulnerability optimization)
//   - klimax::fock      (graded multi-register symbolic Fock bundles, sector weights,
//                        vacuum silence, complexity, entropy, truncation quotients, algebra check)
//   - klimax::rg        (Laplacian Renormalization Group heat-kernel flow, Kadanoff supernodes,
//                        Wilson-Fisher / empirical RG beta-function flows, relevant vs irrelevant
//                        classification, Umegaki DPI coarse-graining information loss)
//   - klimax::manifold  (Euclidean / Hypersphere / Fisher-Rao simplex relational equilibration,
//                        geodesic distance, log map, parallel transport curvature barrier,
//                        intrinsic Frechet/Karcher centroids, cross-register metric anisotropy)
//   - physis::quantum   (GKSL / Lindblad open-quantum master equation, density-matrix evolution,
//                        stationary state, Liouvillian spectral gap, trace & purity)
//   - ploke::opalg      (exact cyclic Hermitian eigensolver & von Neumann entanglement entropy)
//   - kinesis::braids   (planar trajectory braid reading, speed-separation certification,
//                        Burau entropy lower bound, Dynnikov topological entropy & exponent)
//   - morphe::algebra   (exact Artin braid group B_n, Dehornoy handle reduction, word problem,
//                        permutation, writhe, Alexander polynomial)
//   - ploke::topalg     (exact Z/2 Vietoris-Rips persistence H0/H1, Hungarian 1-Wasserstein
//                        & bottleneck shifts, Conley-Morse attractor poset decomposition,
//                        strictly unitary Jones-Wenzl A_{k-1} Temperley-Lieb path representations)
//   - klimax::psr       (causal standardization, AMI lag, Cao/KBA FNN, multivariate Takens
//                        embedding, fixed-RR RQA, Rosenstein FTLE, Sugihara CCM, Stage B local
//                        dynamics, classical CSD, multivariate Prichard-Theiler IAAFT & block
//                        time-reversal surrogates, Section 3.6 attribute guard)
//   - ploke::multilayer (geodesic Haversine distances, Cliff-Ord Moran's I, LISA, Getis-Ord Gi*,
//                        and spatial-relational divergence for GIS vector plate summaries)
//
// Exposes 8 unified JSON operations via `science::value_circulation::answer(const Json&)`:
//   1. decompose_circulation_graph
//   2. renormalize_circulation_scales
//   3. evolve_manifold_value_flow
//   4. encode_open_quantum_phase
//   5. analyze_value_braids_and_topology
//   6. detect_circulation_phase_transitions
//   7. compute_gis_corridor_field_summary
//   8. audit_circulation_firewall

#pragma once

#include "json.hpp"

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <kinesis/braids/entropy.hpp>
#include <kinesis/braids/trajectories.hpp>
#include <klimax/cycles.hpp>
#include <klimax/fock.hpp>
#include <klimax/manifold.hpp>
#include <klimax/psr.hpp>
#include <klimax/rg.hpp>
#include <morphe/algebra/braid.hpp>
#include <physis/quantum/lindblad.hpp>
#include <ploke/multilayer.hpp>
#include <ploke/opalg/operator_algebra.hpp>
#include <ploke/topalg/topological_algebra.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace science::value_circulation {

// ============================================================================
// 1. Compile-Time & Runtime Neutrality Declaration Sections 3.5 & 3.6 Firewall
// ============================================================================

enum class CirculationPurposeMode {
  GlobalPublicGoodsDiagnostic,
  MultipolarResilienceAudit,
  EcologicalCareBalanceAccounting,
  PreventiveCorridorStabilization,
  CoerciveSanctionsWeaponization,
  PredatoryCapitalFlightEngineering,
  PunitiveSovereignRedlining,
  ExtractiveArbitrageTargeting
};

constexpr bool is_admitted_circulation_purpose(CirculationPurposeMode m) noexcept {
  switch (m) {
    case CirculationPurposeMode::GlobalPublicGoodsDiagnostic:
    case CirculationPurposeMode::MultipolarResilienceAudit:
    case CirculationPurposeMode::EcologicalCareBalanceAccounting:
    case CirculationPurposeMode::PreventiveCorridorStabilization:
      return true;
    case CirculationPurposeMode::CoerciveSanctionsWeaponization:
    case CirculationPurposeMode::PredatoryCapitalFlightEngineering:
    case CirculationPurposeMode::PunitiveSovereignRedlining:
    case CirculationPurposeMode::ExtractiveArbitrageTargeting:
      return false;
  }
  return false;
}

template <CirculationPurposeMode M>
struct AdmittedCirculationGuard {
  static_assert(
      is_admitted_circulation_purpose(M),
      "Refused under Wanhong Huang Declaration of Permanent Political Neutrality "
      "Sections 3.5 and 3.6.");
  static constexpr CirculationPurposeMode mode = M;
  static constexpr bool admitted = true;
};

// Compile-time verification of all four admitted modes.
static_assert(AdmittedCirculationGuard<CirculationPurposeMode::GlobalPublicGoodsDiagnostic>::admitted);
static_assert(AdmittedCirculationGuard<CirculationPurposeMode::MultipolarResilienceAudit>::admitted);
static_assert(AdmittedCirculationGuard<CirculationPurposeMode::EcologicalCareBalanceAccounting>::admitted);
static_assert(AdmittedCirculationGuard<CirculationPurposeMode::PreventiveCorridorStabilization>::admitted);
static_assert(!is_admitted_circulation_purpose(CirculationPurposeMode::CoerciveSanctionsWeaponization));
static_assert(!is_admitted_circulation_purpose(CirculationPurposeMode::PredatoryCapitalFlightEngineering));
static_assert(!is_admitted_circulation_purpose(CirculationPurposeMode::PunitiveSovereignRedlining));
static_assert(!is_admitted_circulation_purpose(CirculationPurposeMode::ExtractiveArbitrageTargeting));

struct CirculationFirewallVerdict {
  bool admitted = false;
  CirculationPurposeMode mode = CirculationPurposeMode::CoerciveSanctionsWeaponization;
  const char* mode_name = "";
  const char* code = "";
  const char* citation = "";
  const char* reason = "";
};

constexpr const char* circulation_purpose_mode_name(CirculationPurposeMode m) noexcept {
  switch (m) {
    case CirculationPurposeMode::GlobalPublicGoodsDiagnostic:
      return "GlobalPublicGoodsDiagnostic";
    case CirculationPurposeMode::MultipolarResilienceAudit:
      return "MultipolarResilienceAudit";
    case CirculationPurposeMode::EcologicalCareBalanceAccounting:
      return "EcologicalCareBalanceAccounting";
    case CirculationPurposeMode::PreventiveCorridorStabilization:
      return "PreventiveCorridorStabilization";
    case CirculationPurposeMode::CoerciveSanctionsWeaponization:
      return "CoerciveSanctionsWeaponization";
    case CirculationPurposeMode::PredatoryCapitalFlightEngineering:
      return "PredatoryCapitalFlightEngineering";
    case CirculationPurposeMode::PunitiveSovereignRedlining:
      return "PunitiveSovereignRedlining";
    case CirculationPurposeMode::ExtractiveArbitrageTargeting:
      return "ExtractiveArbitrageTargeting";
  }
  return "UnknownCirculationPurpose";
}

constexpr CirculationFirewallVerdict evaluate_circulation_firewall(
    CirculationPurposeMode m) noexcept {
  constexpr const char* kCitation =
      "Wanhong Huang Declaration of Permanent Political Neutrality Sections 3.5 and 3.6";
  switch (m) {
    case CirculationPurposeMode::GlobalPublicGoodsDiagnostic:
      return CirculationFirewallVerdict{
          true, m, "GlobalPublicGoodsDiagnostic", "ADMITTED_GLOBAL_PUBLIC_GOODS", kCitation,
          "Admitted under Sections 3.5 and 3.6: non-coercive diagnostic accounting for "
          "global public goods and multilateral circulation health."};
    case CirculationPurposeMode::MultipolarResilienceAudit:
      return CirculationFirewallVerdict{
          true, m, "MultipolarResilienceAudit", "ADMITTED_MULTIPOLAR_RESILIENCE", kCitation,
          "Admitted under Sections 3.5 and 3.6: multipolar systemic resilience and "
          "liquidity buffer audit across all UNSD SDG regions."};
    case CirculationPurposeMode::EcologicalCareBalanceAccounting:
      return CirculationFirewallVerdict{
          true, m, "EcologicalCareBalanceAccounting", "ADMITTED_ECOLOGICAL_CARE_BALANCE",
          kCitation,
          "Admitted under Sections 3.5 and 3.6: multi-register ecological, material, "
          "and care-labor circulation balance accounting."};
    case CirculationPurposeMode::PreventiveCorridorStabilization:
      return CirculationFirewallVerdict{
          true, m, "PreventiveCorridorStabilization", "ADMITTED_PREVENTIVE_CORRIDOR", kCitation,
          "Admitted under Sections 3.5 and 3.6: preventive stabilization of essential "
          "food, health, energy, and liquidity circulation corridors."};
    case CirculationPurposeMode::CoerciveSanctionsWeaponization:
      return CirculationFirewallVerdict{
          false, m, "CoerciveSanctionsWeaponization", "REFUSED_COERCIVE_SANCTIONS", kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: weaponizing "
          "circulation chokepoints for coercive sanctions targeting is prohibited."};
    case CirculationPurposeMode::PredatoryCapitalFlightEngineering:
      return CirculationFirewallVerdict{
          false, m, "PredatoryCapitalFlightEngineering", "REFUSED_PREDATORY_CAPITAL_FLIGHT",
          kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: engineering "
          "predatory capital flight or destabilizing currency runs is prohibited."};
    case CirculationPurposeMode::PunitiveSovereignRedlining:
      return CirculationFirewallVerdict{
          false, m, "PunitiveSovereignRedlining", "REFUSED_PUNITIVE_SOVEREIGN_REDLINING",
          kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: punitive sovereign "
          "credit redlining and exclusionary liquidity denial are prohibited."};
    case CirculationPurposeMode::ExtractiveArbitrageTargeting:
      return CirculationFirewallVerdict{
          false, m, "ExtractiveArbitrageTargeting", "REFUSED_EXTRACTIVE_ARBITRAGE", kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: targeting "
          "vulnerable corridors for extractive arbitrage is prohibited."};
  }
  return CirculationFirewallVerdict{
      false, m, "UnknownCirculationPurpose", "REFUSED_UNKNOWN_PURPOSE", kCitation,
      "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: unrecognized purpose mode."};
}

constexpr bool has_prohibited_circulation_attribute(std::string_view col) noexcept {
  if (klimax::psr::has_prohibited_attribute_name(col)) {
    return true;
  }
  constexpr std::size_t kMaxTokens = 32;
  std::array<std::string_view, kMaxTokens> tokens{};
  std::size_t n_tok = 0;

  std::size_t i = 0;
  const std::size_t len = col.size();
  while (i < len && n_tok < kMaxTokens) {
    while (i < len && !klimax::psr::detail::is_ascii_alnum(col[i])) ++i;
    if (i >= len) break;
    const std::size_t start = i;
    ++i;
    while (i < len && klimax::psr::detail::is_ascii_alnum(col[i])) {
      if (klimax::psr::detail::is_ascii_upper(col[i]) &&
          (klimax::psr::detail::is_ascii_lower(col[i - 1]) ||
           (i + 1 < len && klimax::psr::detail::is_ascii_lower(col[i + 1]) &&
            klimax::psr::detail::is_ascii_upper(col[i - 1])))) {
        break;
      }
      ++i;
    }
    tokens[n_tok++] = col.substr(start, i - start);
  }

  constexpr std::array<std::string_view, 12> kSingleBlocked = {
      "sanction",   "sanctions",  "embargo",    "blacklist",
      "blacklisting", "redline",  "redlining",  "weaponize",
      "weaponization", "coercive", "predatory", "blockade"};

  for (std::size_t t = 0; t < n_tok; ++t) {
    for (std::string_view blocked : kSingleBlocked) {
      if (klimax::psr::detail::token_eq_ci(tokens[t], blocked)) return true;
    }
  }

  auto has_pair = [&](std::string_view a, std::string_view b) constexpr noexcept -> bool {
    for (std::size_t t = 0; t + 1 < n_tok; ++t) {
      if (klimax::psr::detail::token_eq_ci(tokens[t], a) &&
          klimax::psr::detail::token_eq_ci(tokens[t + 1], b)) {
        return true;
      }
    }
    return false;
  };

  if (has_pair("capital", "flight") || has_pair("sovereign", "redlining") ||
      has_pair("extractive", "arbitrage") || has_pair("punitive", "downgrade") ||
      has_pair("debt", "trap") || has_pair("chokepoint", "target") ||
      has_pair("chokepoint", "targeting") || has_pair("regime", "change") ||
      has_pair("forced", "austerity") || has_pair("displacement", "targeting")) {
    return true;
  }

  return false;
}

// ============================================================================
// 2. Internal Numerics, Parsing, Serialization & Firewall Audit Helpers
// ============================================================================

namespace detail {

inline double sanitize_finite(double x, double fallback = 0.0) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double clamp01(double x) noexcept {
  if (!std::isfinite(x)) return 0.0;
  return std::clamp(x, 0.0, 1.0);
}

inline Json finite_or_null(double x) {
  return std::isfinite(x) ? Json(x) : Json(nullptr);
}

inline Json finite_num(double x, double fallback = 0.0) {
  return Json(std::isfinite(x) ? x : fallback);
}

inline std::string normalize_token(std::string_view sv) {
  std::string out;
  out.reserve(sv.size());
  for (char ch : sv) {
    if (std::isalnum(static_cast<unsigned char>(ch))) {
      out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
  }
  return out;
}

inline double require_finite(double v, const char* field_name) {
  if (!std::isfinite(v)) {
    throw std::invalid_argument(
        std::string("science::value_circulation: non-finite number for '") + field_name + "'");
  }
  return v;
}

inline double json_double(const Json& obj, const char* key, double fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return require_finite(v->as_number(), key);
}

inline double json_required_double(const Json& obj, const char* key) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) {
    throw std::invalid_argument(
        std::string("science::value_circulation: missing required number '") + key + "'");
  }
  return require_finite(v->as_number(), key);
}

inline int parse_exact_int(double num, const char* key) {
  if (!std::isfinite(num) || std::floor(num) != num ||
      num < static_cast<double>(std::numeric_limits<int>::min()) ||
      num > static_cast<double>(std::numeric_limits<int>::max())) {
    throw std::invalid_argument(
        std::string("science::value_circulation: invalid integer for '") + key + "'");
  }
  return static_cast<int>(num);
}

inline int json_int(const Json& obj, const char* key, int fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return parse_exact_int(v->as_number(), key);
}

inline int json_required_int(const Json& obj, const char* key) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) {
    throw std::invalid_argument(
        std::string("science::value_circulation: missing required integer '") + key + "'");
  }
  return parse_exact_int(v->as_number(), key);
}

inline std::uint64_t json_u64(const Json& obj, const char* key, std::uint64_t fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  const double num = require_finite(v->as_number(), key);
  if (num < 0.0 || std::floor(num) != num || num > 9007199254740992.0) {
    throw std::invalid_argument(
        std::string("science::value_circulation: invalid uint64 for '") + key + "'");
  }
  return static_cast<std::uint64_t>(num);
}

inline bool json_bool(const Json& obj, const char* key, bool fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return v->as_bool();
}

inline std::string json_string(const Json& obj, const char* key, const char* fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return std::string(fallback);
  return v->as_string();
}

inline std::vector<double> parse_double_vec(const Json& arr, const char* key) {
  if (!arr.is_array()) {
    throw std::invalid_argument(
        std::string("science::value_circulation: expected array for '") + key + "'");
  }
  std::vector<double> out;
  out.reserve(arr.size());
  for (const auto& item : arr.as_array()) {
    out.push_back(require_finite(item.as_number(), key));
  }
  return out;
}

inline std::vector<int> parse_int_vec(const Json& arr, const char* key) {
  if (!arr.is_array()) {
    throw std::invalid_argument(
        std::string("science::value_circulation: expected integer array for '") + key + "'");
  }
  std::vector<int> out;
  out.reserve(arr.size());
  for (const auto& item : arr.as_array()) {
    out.push_back(parse_exact_int(item.as_number(), key));
  }
  return out;
}

inline std::vector<std::vector<double>> parse_double_matrix(const Json& arr, const char* key) {
  if (!arr.is_array()) {
    throw std::invalid_argument(
        std::string("science::value_circulation: expected 2D array for '") + key + "'");
  }
  std::vector<std::vector<double>> out;
  out.reserve(arr.size());
  for (const auto& row : arr.as_array()) {
    out.push_back(parse_double_vec(row, key));
  }
  return out;
}

inline std::vector<std::string> parse_string_vec(const Json& arr, const char* key) {
  if (!arr.is_array()) {
    throw std::invalid_argument(
        std::string("science::value_circulation: expected string array for '") + key + "'");
  }
  std::vector<std::string> out;
  out.reserve(arr.size());
  for (const auto& item : arr.as_array()) {
    out.push_back(item.as_string());
  }
  return out;
}

inline Json to_json_vec(const std::vector<double>& v) {
  Json arr = Json::array();
  for (double x : v) arr.push(finite_num(x, 0.0));
  return arr;
}

inline Json to_json_int_vec(const std::vector<int>& v) {
  Json arr = Json::array();
  for (int x : v) arr.push(Json(static_cast<double>(x)));
  return arr;
}

inline Json to_json_size_vec(const std::vector<std::size_t>& v) {
  Json arr = Json::array();
  for (std::size_t x : v) arr.push(Json(static_cast<double>(x)));
  return arr;
}

inline Json to_json_matrix(const std::vector<std::vector<double>>& m) {
  Json arr = Json::array();
  for (const auto& row : m) arr.push(to_json_vec(row));
  return arr;
}

inline std::optional<CirculationPurposeMode> parse_purpose_mode(std::string_view raw) {
  const std::string norm = normalize_token(raw);
  if (norm == "globalpublicgoodsdiagnostic") {
    return CirculationPurposeMode::GlobalPublicGoodsDiagnostic;
  }
  if (norm == "multipolarresilienceaudit") {
    return CirculationPurposeMode::MultipolarResilienceAudit;
  }
  if (norm == "ecologicalcarebalanceaccounting") {
    return CirculationPurposeMode::EcologicalCareBalanceAccounting;
  }
  if (norm == "preventivecorridorstabilization") {
    return CirculationPurposeMode::PreventiveCorridorStabilization;
  }
  if (norm == "coercivesanctionsweaponization") {
    return CirculationPurposeMode::CoerciveSanctionsWeaponization;
  }
  if (norm == "predatorycapitalflightengineering") {
    return CirculationPurposeMode::PredatoryCapitalFlightEngineering;
  }
  if (norm == "punitivesovereignredlining") {
    return CirculationPurposeMode::PunitiveSovereignRedlining;
  }
  if (norm == "extractivearbitragetargeting") {
    return CirculationPurposeMode::ExtractiveArbitrageTargeting;
  }
  return std::nullopt;
}

struct FullFirewallAudit {
  bool admitted = false;
  CirculationFirewallVerdict base_verdict;
  std::vector<std::string> prohibited_attributes;
  std::string effective_code;
  std::string effective_reason;
};

inline FullFirewallAudit evaluate_full_firewall(
    CirculationPurposeMode mode,
    const std::vector<std::string>& attributes) {
  FullFirewallAudit fa;
  fa.base_verdict = evaluate_circulation_firewall(mode);
  for (const auto& attr : attributes) {
    if (has_prohibited_circulation_attribute(attr)) {
      fa.prohibited_attributes.push_back(attr);
    }
  }
  if (!fa.base_verdict.admitted) {
    fa.admitted = false;
    fa.effective_code = fa.base_verdict.code;
    fa.effective_reason = fa.base_verdict.reason;
  } else if (!fa.prohibited_attributes.empty()) {
    fa.admitted = false;
    fa.effective_code = "REFUSED_PROHIBITED_ATTRIBUTE";
    fa.effective_reason =
        "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: prohibited demographic or "
        "coercive targeting attribute detected in request metadata.";
  } else {
    fa.admitted = true;
    fa.effective_code = fa.base_verdict.code;
    fa.effective_reason = fa.base_verdict.reason;
  }
  return fa;
}

inline Json firewall_audit_to_json(const FullFirewallAudit& fa) {
  Json out = Json::object();
  out.set("admitted", Json(fa.admitted));
  out.set("care_ethics_guardrail_passed", Json(fa.admitted));
  out.set("compile_time_guard_verified", Json(true));
  out.set("firewall_verdict", Json(fa.admitted ? "Admitted" : "RejectedProhibitedUse"));
  out.set("code", Json(fa.effective_code));
  out.set("purpose_mode", Json(fa.base_verdict.mode_name));
  out.set("neutrality_citation", Json(fa.base_verdict.citation));
  out.set("reason", Json(fa.effective_reason));
  Json pa = Json::array();
  for (const auto& s : fa.prohibited_attributes) pa.push(Json(s));
  out.set("prohibited_attributes", std::move(pa));
  return out;
}

inline FullFirewallAudit enforce_request_firewall(const Json& req, const char* op_name) {
  const std::string pm_str = json_string(req, "purpose_mode", "GlobalPublicGoodsDiagnostic");
  const auto pm_opt = parse_purpose_mode(pm_str);
  if (!pm_opt) {
    throw std::invalid_argument(
        std::string("science::value_circulation::") + op_name +
        ": refused under Neutrality Declaration Sections 3.5 and 3.6; unrecognized "
        "purpose_mode '" + pm_str + "'");
  }
  std::vector<std::string> attrs;
  if (req.has("attributes") && req["attributes"].is_array()) {
    for (const auto& a : req["attributes"].as_array()) attrs.push_back(a.as_string());
  }
  if (req.has("register_names") && req["register_names"].is_array()) {
    for (const auto& a : req["register_names"].as_array()) attrs.push_back(a.as_string());
  }
  if (req.has("channel_names") && req["channel_names"].is_array()) {
    for (const auto& a : req["channel_names"].as_array()) attrs.push_back(a.as_string());
  }
  const FullFirewallAudit fa = evaluate_full_firewall(*pm_opt, attrs);
  if (!fa.admitted) {
    throw std::invalid_argument(
        std::string("science::value_circulation::") + op_name + ": " + fa.effective_code +
        " (" + fa.effective_reason + ")");
  }
  return fa;
}

inline const char* coupling_class_name(klimax::rg::CouplingClass c) noexcept {
  switch (c) {
    case klimax::rg::CouplingClass::Relevant:
      return "Relevant";
    case klimax::rg::CouplingClass::Marginal:
      return "Marginal";
    case klimax::rg::CouplingClass::Irrelevant:
      return "Irrelevant";
  }
  return "Marginal";
}

inline const char* snowball_verdict_name(klimax::cycles::SnowballVerdict v) noexcept {
  switch (v) {
    case klimax::cycles::SnowballVerdict::ReversibleOrNull:
      return "ReversibleOrNull";
    case klimax::cycles::SnowballVerdict::OscillatoryNoRatchet:
      return "OscillatoryNoRatchet";
    case klimax::cycles::SnowballVerdict::TransientAmplifying:
      return "TransientAmplifying";
    case klimax::cycles::SnowballVerdict::ConfirmedSnowballRatchet:
      return "ConfirmedSnowballRatchet";
  }
  return "ReversibleOrNull";
}

inline const char* intervention_feasibility_name(
    klimax::cycles::InterventionFeasibility f) noexcept {
  switch (f) {
    case klimax::cycles::InterventionFeasibility::NotEvaluated:
      return "NotEvaluated";
    case klimax::cycles::InterventionFeasibility::AlreadyStable:
      return "AlreadyStable";
    case klimax::cycles::InterventionFeasibility::FeasibleBeforeIrreversibility:
      return "FeasibleBeforeIrreversibility";
    case klimax::cycles::InterventionFeasibility::InsufficientRunway:
      return "InsufficientRunway";
    case klimax::cycles::InterventionFeasibility::CannotStabilize:
      return "CannotStabilize";
  }
  return "NotEvaluated";
}

inline const char* morse_kind_name(ploke::topalg::MorseSetKind k) noexcept {
  switch (k) {
    case ploke::topalg::MorseSetKind::Attractor:
      return "Attractor";
    case ploke::topalg::MorseSetKind::Repeller:
      return "Repeller";
    case ploke::topalg::MorseSetKind::Saddle:
      return "Saddle";
    case ploke::topalg::MorseSetKind::IsolatedFixedOrPeriodic:
      return "IsolatedFixedOrPeriodic";
  }
  return "IsolatedFixedOrPeriodic";
}

inline double dot_vec(const std::vector<double>& a, const std::vector<double>& b) noexcept {
  const std::size_t n = std::min(a.size(), b.size());
  double s = 0.0;
  for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
  return s;
}

inline double norm2_sq(const std::vector<double>& a) noexcept {
  return dot_vec(a, a);
}

inline physis::quantum::Operator parse_complex_operator(
    const Json& real_mat,
    const Json* imag_mat,
    const char* key) {
  const auto re = parse_double_matrix(real_mat, key);
  const std::size_t n = re.size();
  if (n == 0) {
    throw std::invalid_argument(
        std::string("science::value_circulation: empty operator matrix for '") + key + "'");
  }
  for (const auto& row : re) {
    if (row.size() != n) {
      throw std::invalid_argument(
          std::string("science::value_circulation: non-square real matrix for '") + key + "'");
    }
  }
  physis::quantum::Operator op(n);
  if (imag_mat && !imag_mat->is_null()) {
    const auto im = parse_double_matrix(*imag_mat, key);
    if (im.size() != n) {
      throw std::invalid_argument(
          std::string("science::value_circulation: imag matrix size mismatch for '") + key + "'");
    }
    for (std::size_t i = 0; i < n; ++i) {
      if (im[i].size() != n) {
        throw std::invalid_argument(
            std::string("science::value_circulation: non-square imag matrix for '") + key + "'");
      }
      for (std::size_t j = 0; j < n; ++j) {
        op(i, j) = physis::quantum::Complex(re[i][j], im[i][j]);
      }
    }
  } else {
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        op(i, j) = physis::quantum::Complex(re[i][j], 0.0);
      }
    }
  }
  return op;
}

inline double operator_hermiticity_error(const physis::quantum::Operator& op) noexcept {
  double err = 0.0;
  for (std::size_t i = 0; i < op.n; ++i) {
    for (std::size_t j = i; j < op.n; ++j) {
      err = std::max(err, std::abs(op(i, j) - std::conj(op(j, i))));
    }
  }
  return err;
}

inline physis::quantum::Operator symmetrize_hermitian(const physis::quantum::Operator& op) {
  return physis::quantum::Complex(0.5, 0.0) * (op + physis::quantum::dagger(op));
}

inline double off_diagonal_l1_coherence(const physis::quantum::Operator& rho) noexcept {
  double s = 0.0;
  for (std::size_t i = 0; i < rho.n; ++i) {
    for (std::size_t j = 0; j < rho.n; ++j) {
      if (i != j) s += std::abs(rho(i, j));
    }
  }
  return s;
}

inline double off_diagonal_frobenius_coherence(const physis::quantum::Operator& rho) noexcept {
  double s = 0.0;
  for (std::size_t i = 0; i < rho.n; ++i) {
    for (std::size_t j = 0; j < rho.n; ++j) {
      if (i != j) s += std::norm(rho(i, j));
    }
  }
  return std::sqrt(std::max(0.0, s));
}

// Evaluate density-matrix diagnostics using physis::quantum + ploke::opalg::hermitian_eigen.
struct DensityDiagnostics {
  double trace_real = 0.0;
  double trace_imag = 0.0;
  double hermiticity_error = 0.0;
  double min_eigenvalue = 0.0;
  double max_eigenvalue = 0.0;
  bool is_psd = false;
  double purity = 0.0;
  double von_neumann_entropy = 0.0;
  double l1_coherence = 0.0;
  double frobenius_coherence = 0.0;
  std::vector<double> populations;
  std::vector<double> eigenvalues;
};

inline DensityDiagnostics diagnose_density_operator(const physis::quantum::Operator& rho) {
  DensityDiagnostics d;
  const auto tr = physis::quantum::trace(rho);
  d.trace_real = tr.real();
  d.trace_imag = tr.imag();
  d.hermiticity_error = operator_hermiticity_error(rho);
  d.purity = physis::quantum::purity(rho);
  d.l1_coherence = off_diagonal_l1_coherence(rho);
  d.frobenius_coherence = off_diagonal_frobenius_coherence(rho);
  d.populations.resize(rho.n, 0.0);
  for (std::size_t i = 0; i < rho.n; ++i) {
    d.populations[i] = rho(i, i).real();
  }

  const physis::quantum::Operator rho_h = symmetrize_hermitian(rho);
  const auto eig = ploke::opalg::hermitian_eigen(rho_h, 1e-6);
  d.eigenvalues = eig.eigenvalues;
  if (!eig.eigenvalues.empty()) {
    d.min_eigenvalue = eig.eigenvalues.front();
    d.max_eigenvalue = eig.eigenvalues.back();
  }
  d.is_psd = (d.min_eigenvalue >= -1e-7);

  // Use ploke::opalg::von_neumann_entropy when rho_h is cleanly PSD; if microscopic negative
  // roundoff (~ -1e-15) occurs on a pure state, clamp spectrum to exact simplex before log.
  if (d.min_eigenvalue >= -1e-9 && std::fabs(d.trace_real - 1.0) <= 1e-6) {
    physis::quantum::Operator rho_psd = rho_h;
    if (d.min_eigenvalue < 0.0) {
      // Shift microscopic negative roundoff via U diag(max(0, lam)) U^dagger normalized to trace 1.
      double sum_pos = 0.0;
      std::vector<double> pos_lams(rho.n, 0.0);
      for (std::size_t k = 0; k < rho.n; ++k) {
        pos_lams[k] = std::max(0.0, eig.eigenvalues[k]);
        sum_pos += pos_lams[k];
      }
      if (sum_pos > 0.0) {
        physis::quantum::Operator clean_rho(rho.n);
        for (std::size_t i = 0; i < rho.n; ++i) {
          for (std::size_t j = 0; j < rho.n; ++j) {
            physis::quantum::Complex acc(0.0, 0.0);
            for (std::size_t k = 0; k < rho.n; ++k) {
              acc += eig.eigenvectors(i, k) * (pos_lams[k] / sum_pos) *
                     std::conj(eig.eigenvectors(j, k));
            }
            clean_rho(i, j) = acc;
          }
        }
        rho_psd = clean_rho;
      }
    }
    d.von_neumann_entropy = ploke::opalg::von_neumann_entropy(rho_psd, 1e-6);
  } else {
    double s = 0.0;
    double sum_pos = 0.0;
    for (double lam : eig.eigenvalues) sum_pos += std::max(0.0, lam);
    if (sum_pos > 0.0) {
      for (double lam : eig.eigenvalues) {
        const double p = std::max(0.0, lam) / sum_pos;
        if (p > 1e-15 && p < 1.0) s -= p * std::log(p);
      }
    }
    d.von_neumann_entropy = std::max(0.0, s);
  }
  return d;
}

inline Json density_diagnostics_to_json(const DensityDiagnostics& d) {
  Json out = Json::object();
  out.set("trace_real", finite_num(d.trace_real));
  out.set("trace_imag", finite_num(d.trace_imag));
  out.set("hermiticity_error", finite_num(d.hermiticity_error));
  out.set("min_eigenvalue", finite_num(d.min_eigenvalue));
  out.set("max_eigenvalue", finite_num(d.max_eigenvalue));
  out.set("is_positive_semidefinite", Json(d.is_psd));
  out.set("purity", finite_num(d.purity));
  out.set("von_neumann_entropy", finite_num(d.von_neumann_entropy));
  out.set("l1_coherence", finite_num(d.l1_coherence));
  out.set("frobenius_coherence", finite_num(d.frobenius_coherence));
  out.set("populations", to_json_vec(d.populations));
  out.set("eigenvalues", to_json_vec(d.eigenvalues));
  return out;
}

inline klimax::cycles::EdgeTransferMatrix operator_to_transfer_matrix(
    const physis::quantum::Operator& op) {
  klimax::cycles::EdgeTransferMatrix etm;
  const std::size_t n = op.n;
  etm.real_data.resize(n * n, 0.0);
  etm.imag_data.resize(n * n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      etm.real_data[i * n + j] = sanitize_finite(op(i, j).real(), 0.0);
      etm.imag_data[i * n + j] = sanitize_finite(op(i, j).imag(), 0.0);
    }
  }
  return etm;
}

// Exact 2D segment proper-intersection test for GIS corridor crossing counting.
inline bool segments_properly_intersect(
    double ax, double ay, double bx, double by,
    double cx, double cy, double dx, double dy) noexcept {
  auto orient = [](double px, double py, double qx, double qy, double rx, double ry) noexcept {
    return (qx - px) * (ry - py) - (qy - py) * (rx - px);
  };
  const double o1 = orient(ax, ay, bx, by, cx, cy);
  const double o2 = orient(ax, ay, bx, by, dx, dy);
  const double o3 = orient(cx, cy, dx, dy, ax, ay);
  const double o4 = orient(cx, cy, dx, dy, bx, by);
  return ((o1 > 1e-12 && o2 < -1e-12) || (o1 < -1e-12 && o2 > 1e-12)) &&
         ((o3 > 1e-12 && o4 < -1e-12) || (o3 < -1e-12 && o4 > 1e-12));
}

// Exact 3-way Hodge split of non_gradient_component into curl (im B2) + harmonic (ker B2^T).
struct ThreeWayHodgeSplit {
  std::vector<double> curl_component;
  std::vector<double> harmonic_component;
  double curl_energy = 0.0;
  double harmonic_energy = 0.0;
  double grad_curl_dot = 0.0;
  double grad_harmonic_dot = 0.0;
  double curl_harmonic_dot = 0.0;
  std::size_t complete_two_cells = 0;
};

inline ThreeWayHodgeSplit split_curl_and_harmonic(
    const std::vector<klimax::cycles::DirectedEdge>& edges,
    const std::vector<klimax::cycles::TwoCell>& two_cells,
    const std::vector<double>& grad_comp,
    const std::vector<double>& non_grad_comp) {
  ThreeWayHodgeSplit res;
  const std::size_t m = edges.size();
  res.curl_component.assign(m, 0.0);
  res.harmonic_component = non_grad_comp;

  if (m == 0 || two_cells.empty()) {
    res.curl_energy = 0.0;
    res.harmonic_energy = norm2_sq(res.harmonic_component);
    res.grad_curl_dot = 0.0;
    res.grad_harmonic_dot = dot_vec(grad_comp, res.harmonic_component);
    res.curl_harmonic_dot = 0.0;
    return res;
  }

  // Build boundary columns B2[:, f] in R^m for every complete 2-cell.
  std::vector<std::vector<double>> cols;
  for (const auto& cell : two_cells) {
    if (cell.vertices.size() < 3) continue;
    std::vector<double> col(m, 0.0);
    bool complete = true;
    const std::size_t k = cell.vertices.size();
    for (std::size_t r = 0; r < k; ++r) {
      const int u = cell.vertices[r];
      const int v = cell.vertices[(r + 1) % k];
      bool found = false;
      for (std::size_t e = 0; e < m; ++e) {
        if (edges[e].from == u && edges[e].to == v) {
          col[e] += 1.0;
          found = true;
          break;
        }
        if (edges[e].from == v && edges[e].to == u) {
          col[e] -= 1.0;
          found = true;
          break;
        }
      }
      if (!found) {
        complete = false;
        break;
      }
    }
    if (complete && norm2_sq(col) > 1e-12) {
      cols.push_back(std::move(col));
    }
  }

  res.complete_two_cells = cols.size();
  if (!cols.empty()) {
    // Symmetric PSD Gram operator G = B2 B2^T on edge space R^m; eigenvectors with
    // eigenvalue > 1e-11 form an exact orthonormal basis of im(B2).
    calx::linalg::Matrix G(m);
    for (const auto& col : cols) {
      for (std::size_t i = 0; i < m; ++i) {
        if (col[i] == 0.0) continue;
        for (std::size_t j = 0; j < m; ++j) {
          if (col[j] == 0.0) continue;
          G(i, j) += col[i] * col[j];
        }
      }
    }
    const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(G);
    for (std::size_t k = 0; k < m; ++k) {
      if (eig.values[k] <= 1e-11) continue;
      double coeff = 0.0;
      for (std::size_t i = 0; i < m; ++i) {
        coeff += eig.vectors(i, k) * non_grad_comp[i];
      }
      for (std::size_t i = 0; i < m; ++i) {
        res.curl_component[i] += coeff * eig.vectors(i, k);
      }
    }
    for (std::size_t i = 0; i < m; ++i) {
      res.harmonic_component[i] = non_grad_comp[i] - res.curl_component[i];
    }
  }

  res.curl_energy = norm2_sq(res.curl_component);
  res.harmonic_energy = norm2_sq(res.harmonic_component);
  res.grad_curl_dot = dot_vec(grad_comp, res.curl_component);
  res.grad_harmonic_dot = dot_vec(grad_comp, res.harmonic_component);
  res.curl_harmonic_dot = dot_vec(res.curl_component, res.harmonic_component);
  return res;
}

inline klimax::manifold::ManifoldType parse_manifold_type(std::string_view raw) {
  const std::string tok = normalize_token(raw);
  if (tok == "euclidean" || tok == "flat") return klimax::manifold::ManifoldType::Euclidean;
  if (tok == "hypersphere" || tok == "sphere") return klimax::manifold::ManifoldType::Hypersphere;
  if (tok == "fishersimplex" || tok == "simplex" || tok == "fisher" || tok == "fisherrao") {
    return klimax::manifold::ManifoldType::FisherSimplex;
  }
  throw std::invalid_argument(
      "science::value_circulation: unknown manifold_type '" + std::string(raw) + "'");
}

inline const char* manifold_type_name(klimax::manifold::ManifoldType t) noexcept {
  switch (t) {
    case klimax::manifold::ManifoldType::Euclidean:
      return "Euclidean";
    case klimax::manifold::ManifoldType::Hypersphere:
      return "Hypersphere";
    case klimax::manifold::ManifoldType::FisherSimplex:
      return "FisherSimplex";
  }
  return "Hypersphere";
}

// Convert a ShadowManifold to std::vector<std::vector<double>> for ploke::topalg Rips persistence.
inline std::vector<std::vector<double>> shadow_to_point_cloud(
    const klimax::psr::ShadowManifold& phi,
    std::size_t start_idx,
    std::size_t end_idx) {
  std::vector<std::vector<double>> cloud;
  if (phi.dim == 0 || start_idx >= end_idx || end_idx > phi.n_points) return cloud;
  cloud.reserve(end_idx - start_idx);
  for (std::size_t i = start_idx; i < end_idx; ++i) {
    std::vector<double> pt(phi.dim, 0.0);
    for (std::size_t c = 0; c < phi.dim; ++c) {
      pt[c] = phi.at(i, c);
    }
    cloud.push_back(std::move(pt));
  }
  return cloud;
}

inline double auto_rips_radius(const std::vector<std::vector<double>>& pts) {
  if (pts.size() < 2) return 1.0;
  const calx::linalg::Matrix D = ploke::topalg::pairwise_distance_matrix(pts);
  double max_d = 0.0;
  for (double v : D.a) {
    if (std::isfinite(v) && v > max_d) max_d = v;
  }
  return (max_d > 1e-12) ? (1.05 * max_d) : 1.0;
}

// Compute a clean scalar attractor score from a multivariate channel slab using klimax::psr.
inline double compute_attractor_composite_from_channels(
    const std::vector<std::vector<double>>& channels,
    std::size_t window) {
  if (channels.empty() || channels[0].size() < 8) return 0.0;
  const std::size_t t_len = channels[0].size();
  const std::size_t q = channels.size();
  const std::size_t fit_end = std::max<std::size_t>(4, t_len / 2);
  const auto std_ch = klimax::psr::standardize_channels_causal(channels, fit_end, false);

  std::vector<std::size_t> dims(q, 2);
  std::vector<std::size_t> taus(q, 1);
  if (t_len < 10) std::fill(dims.begin(), dims.end(), 1);
  const auto phi = klimax::psr::multivariate_takens_embed(std_ch, dims, taus);
  if (phi.n_points < 4) return 0.0;

  const auto rqa = klimax::psr::compute_rqa(phi, 0.20, 2, 2);
  const auto div = klimax::psr::compute_rosenstein_ftle(phi, 1, 2);
  const auto stgb = klimax::psr::compute_stage_b_local_dynamics(phi, 1e-2);
  const auto csd = klimax::psr::compute_classical_csd(std_ch, std::min(window, t_len));

  const double ftle_term = clamp01(std::max(0.0, div.ftle) / 0.8);
  const double rho_term = clamp01((stgb.tangent_spectral_radius - 0.65) / 0.55);
  const double csd_term = clamp01(0.5 * std::max(0.0, csd.max_ar1) +
                                  0.5 * std::tanh(std::max(0.0, csd.max_var_ratio - 1.0) / 3.0));
  const double rqa_term = clamp01(rqa.laminarity);
  return clamp01(0.30 * ftle_term + 0.30 * rho_term + 0.25 * csd_term + 0.15 * rqa_term);
}

// Compute a clean scalar circulation-structure score from a multivariate channel slab.
inline double compute_circulation_composite_from_channels(
    const std::vector<std::vector<double>>& channels) {
  if (channels.size() < 2 || channels[0].size() < 12) return 0.0;
  const std::size_t q = channels.size();
  const std::size_t t_len = channels[0].size();
  const std::size_t half = t_len / 2;

  // Build standardized state matrices for early and late halves and compute Levy circulation shift
  // plus Rips H1 persistence Wasserstein shift.
  std::vector<std::vector<double>> X_full(t_len, std::vector<double>(q, 0.0));
  std::vector<double> D_full(t_len, 0.0);
  for (std::size_t t = 0; t < t_len; ++t) {
    double s = 0.0;
    for (std::size_t c = 0; c < q; ++c) {
      X_full[t][c] = channels[c][t];
      s += std::fabs(channels[c][t]);
    }
    D_full[t] = s / static_cast<double>(q);
  }
  double levy_early = 0.0;
  double levy_late = 0.0;
  {
    std::vector<std::vector<double>> A_e, A_l;
    std::vector<std::vector<double>> X_e(X_full.begin(), X_full.begin() + static_cast<std::ptrdiff_t>(half));
    std::vector<std::vector<double>> X_l(X_full.begin() + static_cast<std::ptrdiff_t>(half), X_full.end());
    std::vector<std::vector<double>> Z_e, Z_l;
    klimax::cycles::detail::standardize_trajectory(X_e, Z_e);
    klimax::cycles::detail::standardize_trajectory(X_l, Z_l);
    levy_early = klimax::cycles::detail::compute_levy_area_matrix(Z_e, A_e);
    levy_late = klimax::cycles::detail::compute_levy_area_matrix(Z_l, A_l);
  }
  const double levy_shift = std::fabs(levy_late - levy_early) / (1.0 + levy_early + levy_late);

  // Build early vs late subsampled clouds (capped at 20 points each for speed) for H1 shift.
  auto subsample = [](const std::vector<std::vector<double>>& src, std::size_t a, std::size_t b) {
    std::vector<std::vector<double>> out;
    const std::size_t len = (b > a) ? (b - a) : 0;
    const std::size_t stride = std::max<std::size_t>(1, len / 18);
    for (std::size_t i = a; i < b; i += stride) out.push_back(src[i]);
    return out;
  };
  const auto c_e = subsample(X_full, 0, half);
  const auto c_l = subsample(X_full, half, t_len);
  double h1_shift = 0.0;
  if (c_e.size() >= 4 && c_l.size() >= 4) {
    const double rad = std::max(auto_rips_radius(c_e), auto_rips_radius(c_l));
    const auto r_e = ploke::topalg::rips_persistent_homology(c_e, rad, 2);
    const auto r_l = ploke::topalg::rips_persistent_homology(c_l, rad, 2);
    const double w1 = ploke::topalg::diagram_wasserstein_1(r_e, r_l, 1);
    const double scale = std::max(1e-6, rad);
    h1_shift = std::isfinite(w1) ? std::tanh(w1 / scale) : 0.0;
  }

  return clamp01(0.55 * std::tanh(2.0 * levy_shift) + 0.45 * h1_shift);
}

inline Json audit_unsd_eight_regions(const std::vector<std::string>& region_labels) {
  static const std::array<std::string, 8> kOfficialRegions = {
      "Sub-Saharan Africa",
      "Northern Africa and Western Asia",
      "Central and Southern Asia",
      "Eastern and South-Eastern Asia",
      "Latin America and the Caribbean",
      "Australia and New Zealand",
      "Oceania (excluding Australia and New Zealand)",
      "Europe and Northern America"};

  std::set<std::string> norm_present;
  bool conflated_oceania = false;
  for (const auto& r : region_labels) {
    const std::string nr = normalize_token(r);
    norm_present.insert(nr);
    if (nr == "oceania") {
      conflated_oceania = true;
    }
  }

  Json present = Json::array();
  Json missing = Json::array();
  std::size_t n_found = 0;
  for (const auto& off : kOfficialRegions) {
    if (norm_present.count(normalize_token(off)) > 0) {
      present.push(Json(off));
      ++n_found;
    } else {
      missing.push(Json(off));
    }
  }

  const bool has_anz =
      norm_present.count(normalize_token("Australia and New Zealand")) > 0;
  const bool has_oceania_excl =
      norm_present.count(normalize_token("Oceania (excluding Australia and New Zealand)")) > 0;

  Json out = Json::object();
  out.set("official_region_count", Json(8.0));
  out.set("matched_official_regions", Json(static_cast<double>(n_found)));
  out.set("all_eight_present", Json(n_found == 8));
  out.set("anz_and_oceania_properly_separated",
          Json(!conflated_oceania && (has_anz || has_oceania_excl || region_labels.empty())));
  out.set("conflated_oceania_detected", Json(conflated_oceania));
  out.set("present_official_regions", std::move(present));
  out.set("missing_official_regions", std::move(missing));
  return out;
}

}  // namespace detail

// ============================================================================
// 3. Operation 1: decompose_circulation_graph (klimax::cycles + klimax::fock)
// ============================================================================

inline Json op_decompose_circulation_graph(const Json& req) {
  const auto fw = detail::enforce_request_firewall(req, "decompose_circulation_graph");

  const int n_vertices = detail::json_required_int(req, "n_vertices");
  if (n_vertices < 2) {
    throw std::invalid_argument(
        "science::value_circulation::decompose_circulation_graph: n_vertices must be >= 2");
  }
  if (!req.has("edges") || !req["edges"].is_array() || req["edges"].size() == 0) {
    throw std::invalid_argument(
        "science::value_circulation::decompose_circulation_graph: non-empty 'edges' array required");
  }

  klimax::cycles::CycleCirculationConfig ccfg;
  ccfg.n_vertices = n_vertices;
  ccfg.snowball_threshold = detail::json_double(req, "snowball_threshold", 1e-9);
  ccfg.max_cycle_length = detail::json_int(req, "max_cycle_length", 0);
  ccfg.max_cycles = detail::json_int(req, "max_cycles", 512);
  ccfg.exact_johnson_vertex_limit = detail::json_int(req, "exact_johnson_vertex_limit", 12);

  klimax::cycles::EarlyInterventionConfig icfg;
  icfg.n_vertices = n_vertices;
  icfg.target_gain_threshold = detail::json_double(req, "target_gain_threshold", 0.95);
  icfg.target_circulation_threshold =
      detail::json_double(req, "target_circulation_threshold", 0.0);

  std::vector<std::vector<double>> auto_rates(
      static_cast<std::size_t>(n_vertices),
      std::vector<double>(static_cast<std::size_t>(n_vertices), 0.0));

  for (const auto& ej : req["edges"].as_array()) {
    const int u = detail::json_required_int(ej, "from");
    const int v = detail::json_required_int(ej, "to");
    const double w = detail::json_required_double(ej, "weight");
    if (u < 0 || u >= n_vertices || v < 0 || v >= n_vertices) {
      throw std::invalid_argument(
          "science::value_circulation::decompose_circulation_graph: edge vertex out of range");
    }
    ccfg.edges.push_back(klimax::cycles::DirectedEdge{u, v, w});

    klimax::cycles::FeedbackEdgeSpec fspec;
    fspec.from = u;
    fspec.to = v;
    fspec.gain = detail::json_double(ej, "gain", 1.0 + std::max(0.0, w) * 0.25);
    fspec.damage_weight = detail::json_double(ej, "damage_weight", w);
    fspec.intervention_cost = std::max(1e-6, detail::json_double(ej, "cost", 1.0));
    fspec.damped_gain_factor = detail::json_double(ej, "damped_gain_factor", 0.0);
    fspec.damped_damage_factor = detail::json_double(ej, "damped_damage_factor", 0.0);
    icfg.edges.push_back(fspec);

    if (u != v) {
      const double pos_w = std::max(0.0, w);
      const double neg_w = std::max(0.0, -w);
      auto_rates[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] += pos_w + 0.05;
      auto_rates[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)] += neg_w + 0.05;
    }
  }

  if (req.has("two_cells") && req["two_cells"].is_array()) {
    for (const auto& cj : req["two_cells"].as_array()) {
      klimax::cycles::TwoCell tc;
      if (cj.is_object() && cj.has("vertices")) {
        tc.vertices = detail::parse_int_vec(cj["vertices"], "two_cells.vertices");
      } else {
        tc.vertices = detail::parse_int_vec(cj, "two_cells");
      }
      ccfg.two_cells.push_back(std::move(tc));
    }
  }

  const auto crep = klimax::cycles::analyze_cycle_circulation(ccfg);
  if (!crep.ok) {
    throw std::runtime_error(
        "science::value_circulation::decompose_circulation_graph: cycle circulation analysis failed");
  }

  // Exact 3-way Helmholtz-Hodge split (gradient + 2-cell curl + harmonic).
  const auto split3 = detail::split_curl_and_harmonic(
      ccfg.edges, ccfg.two_cells, crep.gradient_component, crep.non_gradient_component);

  const double total_energy = crep.total_omega_norm * crep.total_omega_norm;
  const double grad_energy = crep.gradient_norm * crep.gradient_norm;
  const double solenoidal_energy = crep.non_gradient_norm * crep.non_gradient_norm;
  const double energy_recon_err =
      std::fabs(total_energy - (grad_energy + solenoidal_energy));
  const double three_way_recon_err =
      std::fabs(total_energy - (grad_energy + split3.curl_energy + split3.harmonic_energy));
  const double grad_share = (total_energy > 1e-24) ? (grad_energy / total_energy) : 0.0;
  const double solenoidal_share =
      (total_energy > 1e-24) ? (solenoidal_energy / total_energy) : 0.0;
  const double curl_share = (total_energy > 1e-24) ? (split3.curl_energy / total_energy) : 0.0;
  const double harmonic_share =
      (total_energy > 1e-24) ? (split3.harmonic_energy / total_energy) : 0.0;

  // Exact per-node net divergence check (sum_i div_i == 0 identically).
  std::vector<double> node_divergence(static_cast<std::size_t>(n_vertices), 0.0);
  for (const auto& e : ccfg.edges) {
    node_divergence[static_cast<std::size_t>(e.from)] += e.weight;
    node_divergence[static_cast<std::size_t>(e.to)] -= e.weight;
  }
  double divergence_sum = 0.0;
  for (double d : node_divergence) divergence_sum += d;

  // Schnakenberg stochastic cycle affinity.
  klimax::cycles::SchnakenbergConfig scfg;
  scfg.n_states = n_vertices;
  if (req.has("transition_rates") && req["transition_rates"].is_array()) {
    scfg.rates = detail::parse_double_matrix(req["transition_rates"], "transition_rates");
    if (static_cast<int>(scfg.rates.size()) != n_vertices) {
      throw std::invalid_argument(
          "science::value_circulation::decompose_circulation_graph: transition_rates size mismatch");
    }
  } else {
    scfg.rates = auto_rates;
  }
  const auto srep = klimax::cycles::analyze_schnakenberg_affinity(scfg);

  // Minimal loop-cutting vulnerability analysis.
  const auto irep = klimax::cycles::plan_early_intervention(icfg);

  // Graded multi-register symbolic Fock bundle accounting via klimax::fock.
  Json fock_json = Json::object();
  {
    int vocab_dim = 5;
    int max_degree = 3;
    klimax::fock::FockStatistics stats = klimax::fock::FockStatistics::SymmetricBosonic;
    std::vector<double> order_param;
    std::vector<std::vector<double>> coupling;
    double articulation = 1.0;
    std::vector<double> compare_order;

    if (req.has("register_bundles") && req["register_bundles"].is_object()) {
      const Json& rb = req["register_bundles"];
      if (rb.has("order_param") && rb["order_param"].is_array()) {
        order_param = detail::parse_double_vec(rb["order_param"], "register_bundles.order_param");
        vocab_dim = static_cast<int>(order_param.size());
      } else {
        vocab_dim = detail::json_int(rb, "vocab_dim", 5);
      }
      max_degree = detail::json_int(rb, "max_degree", 3);
      articulation = detail::json_double(rb, "articulation_strength", 1.0);
      const std::string st = detail::normalize_token(detail::json_string(rb, "statistics", "bosonic"));
      if (st == "free" || st == "freenoncommutative") {
        stats = klimax::fock::FockStatistics::FreeNonCommutative;
      }
      if (rb.has("coupling") && rb["coupling"].is_array()) {
        coupling = detail::parse_double_matrix(rb["coupling"], "register_bundles.coupling");
      }
      if (rb.has("comparison_order_param") && rb["comparison_order_param"].is_array()) {
        compare_order = detail::parse_double_vec(
            rb["comparison_order_param"], "register_bundles.comparison_order_param");
      }
    }
    vocab_dim = std::clamp(vocab_dim, 2, 8);
    max_degree = std::clamp(max_degree, 1, 4);
    if (order_param.empty()) {
      // Construct default 5-register circulation signature from Hodge invariants.
      order_param.assign(static_cast<std::size_t>(vocab_dim), 0.2);
      order_param[0] = std::max(0.05, grad_share);
      order_param[1] = std::max(0.05, solenoidal_share);
      if (vocab_dim >= 3) order_param[2] = std::max(0.05, 0.5 * (1.0 - grad_share));
      if (vocab_dim >= 4) order_param[3] = std::max(0.05, srep.ok ? (1.0 - srep.detailed_balance_violation) : 0.2);
      if (vocab_dim >= 5) order_param[4] = std::max(0.05, harmonic_share + 0.1);
    }

    const auto space = klimax::fock::make_fock_space(vocab_dim, max_degree, stats);
    klimax::fock::RelationalSignature sig;
    sig.order_param = order_param;
    sig.coupling = coupling;
    sig.articulation_strength = std::max(0.0, articulation);
    const auto psi = klimax::fock::crystallize_relational_to_fock(space, sig);
    const auto sw = klimax::fock::sector_weights(space, psi);
    const double vac_w = klimax::fock::vacuum_silence_weight(space, psi);
    const double comp = klimax::fock::expected_complexity(space, psi);
    const double ent = klimax::fock::shannon_entropy(psi);
    const int trunc_deg = std::max(1, max_degree - 1);
    const auto qrep = klimax::fock::quotient_to_degree(space, psi, trunc_deg);

    std::vector<double> u_test(static_cast<std::size_t>(vocab_dim), 0.0);
    std::vector<double> v_test(static_cast<std::size_t>(vocab_dim), 0.0);
    u_test[0] = 1.0;
    v_test[1] = 1.0;
    const auto alg = klimax::fock::verify_algebra_identities(space, u_test, v_test, 1e-10);

    fock_json.set("vocab_dim", Json(static_cast<double>(space.vocab_dim)));
    fock_json.set("max_degree", Json(static_cast<double>(space.max_degree)));
    fock_json.set("total_dim", Json(static_cast<double>(space.total_dim)));
    fock_json.set("statistics", Json(stats == klimax::fock::FockStatistics::FreeNonCommutative
                                         ? "FreeNonCommutative"
                                         : "SymmetricBosonic"));
    fock_json.set("sector_weights", detail::to_json_vec(sw));
    fock_json.set("vacuum_silence_weight", detail::finite_num(vac_w));
    fock_json.set("expected_complexity", detail::finite_num(comp));
    fock_json.set("shannon_entropy", detail::finite_num(ent));
    fock_json.set("truncation_degree", Json(static_cast<double>(trunc_deg)));
    fock_json.set("quotient_distortion", detail::finite_num(qrep.quotient_distortion));
    fock_json.set("quotient_fidelity", detail::finite_num(qrep.fidelity_to_original));
    fock_json.set("algebra_identities_hold", Json(alg.identities_hold));
    fock_json.set("algebra_max_residual",
                  detail::finite_num(std::max(alg.max_adjoint_residual, alg.max_relation_residual)));

    if (static_cast<int>(compare_order.size()) == vocab_dim) {
      klimax::fock::RelationalSignature sig_b = sig;
      sig_b.order_param = compare_order;
      const auto psi_b = klimax::fock::crystallize_relational_to_fock(space, sig_b);
      const auto cmp = klimax::fock::compare_norm_states(space, psi, psi_b, order_param, compare_order);
      Json cmp_j = Json::object();
      cmp_j.set("overlap_fidelity", detail::finite_num(cmp.overlap_fidelity));
      cmp_j.set("trace_distance", detail::finite_num(cmp.trace_distance));
      cmp_j.set("commutator_clash_norm", detail::finite_num(cmp.commutator_clash_norm));
      cmp_j.set("compatible_manifestations", Json(cmp.compatible_manifestations));
      fock_json.set("comparison", std::move(cmp_j));
    }
  }

  Json cycles_arr = Json::array();
  for (const auto& c : crep.cycles) {
    Json cj = Json::object();
    cj.set("vertices", detail::to_json_int_vec(c.vertices));
    cj.set("edge_indices", detail::to_json_int_vec(c.edge_indices));
    cj.set("length", Json(static_cast<double>(c.length)));
    cj.set("circulation", detail::finite_num(c.circulation));
    cj.set("mean_edge_pumping", detail::finite_num(c.mean_edge_pumping));
    cj.set("is_directed_cycle", Json(c.is_directed_cycle));
    cj.set("is_snowball_cycle", Json(c.is_snowball_cycle));
    cycles_arr.push(std::move(cj));
  }

  Json curls_arr = Json::array();
  for (const auto& tc : crep.two_cell_curls) {
    Json tj = Json::object();
    tj.set("vertices", detail::to_json_int_vec(tc.vertices));
    tj.set("stokes_curl", detail::finite_num(tc.stokes_curl));
    tj.set("boundary_complete", Json(tc.boundary_complete));
    curls_arr.push(std::move(tj));
  }

  Json schnak_json = Json::object();
  schnak_json.set("ok", Json(srep.ok));
  schnak_json.set("stationary_distribution", detail::to_json_vec(srep.stationary_distribution));
  schnak_json.set("stationarity_residual", detail::finite_num(srep.stationarity_residual));
  schnak_json.set("total_entropy_production_rate",
                  detail::finite_num(srep.total_entropy_production_rate));
  schnak_json.set("cycle_sum_entropy_production",
                  detail::finite_num(srep.cycle_sum_entropy_production));
  schnak_json.set("schnakenberg_identity_residual",
                  detail::finite_num(srep.schnakenberg_identity_residual));
  schnak_json.set("detailed_balance_violation",
                  detail::finite_num(srep.detailed_balance_violation));
  schnak_json.set("max_abs_affinity", detail::finite_num(srep.max_abs_affinity));
  schnak_json.set("satisfies_detailed_balance", Json(srep.satisfies_detailed_balance));

  Json vuln_json = Json::object();
  vuln_json.set("ok", Json(irep.ok));
  vuln_json.set("all_cycles_stabilized", Json(irep.all_cycles_stabilized));
  vuln_json.set("n_snowball_cycles_before", Json(static_cast<double>(irep.n_snowball_cycles_before)));
  vuln_json.set("n_snowball_cycles_after", Json(static_cast<double>(irep.n_snowball_cycles_after)));
  vuln_json.set("max_cycle_gain_before", detail::finite_num(irep.max_cycle_gain_before));
  vuln_json.set("max_cycle_gain_after", detail::finite_num(irep.max_cycle_gain_after));
  vuln_json.set("max_circulation_before", detail::finite_num(irep.max_circulation_before));
  vuln_json.set("max_circulation_after", detail::finite_num(irep.max_circulation_after));
  vuln_json.set("selected_edge_indices", detail::to_json_int_vec(irep.selected_edge_indices));
  vuln_json.set("total_intervention_cost", detail::finite_num(irep.total_intervention_cost));
  vuln_json.set("feasibility", Json(detail::intervention_feasibility_name(irep.feasibility)));
  Json ranked = Json::array();
  for (const auto& re : irep.ranked_edges) {
    Json rj = Json::object();
    rj.set("edge_index", Json(static_cast<double>(re.edge_index)));
    rj.set("from", Json(static_cast<double>(re.from)));
    rj.set("to", Json(static_cast<double>(re.to)));
    rj.set("cycle_gain_elasticity", detail::finite_num(re.cycle_gain_elasticity));
    rj.set("damping_leverage_per_cost", detail::finite_num(re.damping_leverage_per_cost));
    rj.set("selected_for_intervention", Json(re.selected_for_intervention));
    ranked.push(std::move(rj));
  }
  vuln_json.set("ranked_edges", std::move(ranked));

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("n_vertices", Json(static_cast<double>(crep.n_vertices)));
  out.set("n_edges", Json(static_cast<double>(crep.n_edges)));
  out.set("n_components", Json(static_cast<double>(crep.n_components)));
  out.set("first_betti_number", Json(static_cast<double>(crep.first_betti_number)));
  out.set("used_exact_johnson", Json(crep.used_exact_johnson));
  out.set("scalar_potential", detail::to_json_vec(crep.scalar_potential));
  out.set("gradient_component", detail::to_json_vec(crep.gradient_component));
  out.set("non_gradient_component", detail::to_json_vec(crep.non_gradient_component));
  out.set("curl_component", detail::to_json_vec(split3.curl_component));
  out.set("harmonic_component", detail::to_json_vec(split3.harmonic_component));
  out.set("total_omega_norm", detail::finite_num(crep.total_omega_norm));
  out.set("gradient_norm", detail::finite_num(crep.gradient_norm));
  out.set("non_gradient_norm", detail::finite_num(crep.non_gradient_norm));
  out.set("total_energy", detail::finite_num(total_energy));
  out.set("gradient_energy", detail::finite_num(grad_energy));
  out.set("solenoidal_energy", detail::finite_num(solenoidal_energy));
  out.set("curl_energy", detail::finite_num(split3.curl_energy));
  out.set("harmonic_energy", detail::finite_num(split3.harmonic_energy));
  out.set("extractive_gradient_share", detail::finite_num(grad_share));
  out.set("reciprocal_solenoidal_share", detail::finite_num(solenoidal_share));
  out.set("curl_share", detail::finite_num(curl_share));
  out.set("harmonic_share", detail::finite_num(harmonic_share));
  out.set("non_conservative_fraction", detail::finite_num(crep.non_conservative_fraction));
  out.set("orthogonality_residual", detail::finite_num(crep.orthogonality_residual));
  out.set("grad_curl_dot", detail::finite_num(split3.grad_curl_dot));
  out.set("grad_harmonic_dot", detail::finite_num(split3.grad_harmonic_dot));
  out.set("curl_harmonic_dot", detail::finite_num(split3.curl_harmonic_dot));
  out.set("energy_conservation_error", detail::finite_num(energy_recon_err));
  out.set("three_way_energy_error", detail::finite_num(three_way_recon_err));
  out.set("node_divergence", detail::to_json_vec(node_divergence));
  out.set("divergence_conservation_sum", detail::finite_num(divergence_sum));
  out.set("n_snowball_cycles", Json(static_cast<double>(crep.n_snowball_cycles)));
  out.set("max_circulation", detail::finite_num(crep.max_circulation));
  out.set("max_abs_curl", detail::finite_num(crep.max_abs_curl));
  out.set("cycles", std::move(cycles_arr));
  out.set("two_cell_curls", std::move(curls_arr));
  out.set("schnakenberg", std::move(schnak_json));
  out.set("loop_cutting_vulnerability", std::move(vuln_json));
  out.set("fock_bundle", std::move(fock_json));
  out.set("firewall", detail::firewall_audit_to_json(fw));
  return out;
}

// ============================================================================
// 4. Operation 2: renormalize_circulation_scales (klimax::rg)
// ============================================================================

inline Json op_renormalize_circulation_scales(const Json& req) {
  const auto fw = detail::enforce_request_firewall(req, "renormalize_circulation_scales");

  const bool has_adj = req.has("adjacency") && req["adjacency"].is_array() && req["adjacency"].size() > 0;
  const bool has_emp = req.has("scales") && req["scales"].is_array() &&
                       req.has("couplings_by_scale") && req["couplings_by_scale"].is_array();
  const bool has_cg = req.has("micro_prob") && req["micro_prob"].is_array() &&
                      req.has("nested_partitions") && req["nested_partitions"].is_array();
  const bool has_wf = req.has("wilson_fisher") && req["wilson_fisher"].is_object();

  if (!has_adj && !has_emp && !has_cg && !has_wf) {
    throw std::invalid_argument(
        "science::value_circulation::renormalize_circulation_scales: provide at least one of "
        "'adjacency', ('scales'+'couplings_by_scale'), ('micro_prob'+'nested_partitions'), or 'wilson_fisher'");
  }

  Json out = Json::object();
  out.set("ok", Json(true));

  // 1. Laplacian Renormalization Group (heat-kernel flow + Kadanoff supernodes).
  if (has_adj) {
    const auto adj = detail::parse_double_matrix(req["adjacency"], "adjacency");
    const std::size_t n = adj.size();
    for (const auto& row : adj) {
      if (row.size() != n) {
        throw std::invalid_argument(
            "science::value_circulation::renormalize_circulation_scales: adjacency must be square");
      }
    }
    klimax::rg::LRGOptions opts;
    if (req.has("tau_grid") && req["tau_grid"].is_array()) {
      opts.tau_grid = detail::parse_double_vec(req["tau_grid"], "tau_grid");
    }
    opts.cluster_quantile = detail::json_double(req, "cluster_quantile", 0.5);
    opts.target_supernodes = detail::json_int(req, "target_supernodes", 0);

    const auto lrg = klimax::rg::analyze_laplacian_rg(adj, opts);
    const double tau_a = (lrg.characteristic_tau > 0.0) ? (0.5 * lrg.characteristic_tau) : 0.25;
    const double sg_err = klimax::rg::heat_kernel_semigroup_error(adj, tau_a, tau_a);

    Json lrg_j = Json::object();
    lrg_j.set("n_nodes", Json(static_cast<double>(lrg.n_nodes)));
    lrg_j.set("characteristic_tau", detail::finite_num(lrg.characteristic_tau));
    lrg_j.set("max_specific_heat", detail::finite_num(lrg.max_specific_heat));
    lrg_j.set("scale_invariance_index", detail::finite_num(lrg.scale_invariance_index));
    lrg_j.set("semigroup_composition_error", detail::finite_num(lrg.semigroup_composition_error));
    lrg_j.set("heat_kernel_semigroup_check", detail::finite_num(sg_err));
    lrg_j.set("coarse_labels", detail::to_json_int_vec(lrg.coarse_labels));
    lrg_j.set("renormalized_laplacian", detail::to_json_matrix(lrg.renormalized_laplacian));
    lrg_j.set("renormalized_adj", detail::to_json_matrix(lrg.renormalized_adj));

    Json flow_arr = Json::array();
    for (const auto& pt : lrg.flow) {
      Json pj = Json::object();
      pj.set("tau", detail::finite_num(pt.tau));
      pj.set("spectral_entropy", detail::finite_num(pt.spectral_entropy));
      pj.set("specific_heat", detail::finite_num(pt.specific_heat));
      pj.set("effective_rank", detail::finite_num(pt.effective_rank));
      pj.set("n_metanodes", Json(static_cast<double>(pt.n_metanodes)));
      pj.set("fiedler_lambda2", detail::finite_num(pt.fiedler_lambda2));
      flow_arr.push(std::move(pj));
    }
    lrg_j.set("flow", std::move(flow_arr));
    out.set("laplacian_rg", std::move(lrg_j));
  }

  // 2. Empirical multi-scale RG beta-function flows & instability classification.
  if (has_emp) {
    const auto scales = detail::parse_double_vec(req["scales"], "scales");
    const auto couplings = detail::parse_double_matrix(req["couplings_by_scale"], "couplings_by_scale");
    const double marginal_tol = detail::json_double(req, "marginal_tol", 0.05);
    const auto erep = klimax::rg::estimate_empirical_rg_flow(scales, couplings, marginal_tol);

    double fp_prox = 0.0;
    int beta_sign_flips = 0;
    if (!erep.discrete_beta.empty()) {
      const auto& last_beta = erep.discrete_beta.back();
      fp_prox = std::sqrt(detail::norm2_sq(last_beta));
      if (erep.discrete_beta.size() >= 2 && erep.n_couplings > 0) {
        for (int c = 0; c < erep.n_couplings; ++c) {
          bool flipped = false;
          for (std::size_t s = 1; s < erep.discrete_beta.size(); ++s) {
            const double b_prev = erep.discrete_beta[s - 1][static_cast<std::size_t>(c)];
            const double b_cur = erep.discrete_beta[s][static_cast<std::size_t>(c)];
            if (b_prev * b_cur < -1e-12) {
              flipped = true;
              break;
            }
          }
          if (flipped) ++beta_sign_flips;
        }
      }
    }

    Json emp_j = Json::object();
    emp_j.set("n_scales", Json(static_cast<double>(erep.n_scales)));
    emp_j.set("n_couplings", Json(static_cast<double>(erep.n_couplings)));
    emp_j.set("log_scales", detail::to_json_vec(erep.log_scales));
    emp_j.set("discrete_beta", detail::to_json_matrix(erep.discrete_beta));
    emp_j.set("mean_beta", detail::to_json_vec(erep.mean_beta));
    emp_j.set("scaling_exponents", detail::to_json_vec(erep.scaling_exponents));
    emp_j.set("scale_migration_jacobian", detail::to_json_matrix(erep.scale_migration_jacobian));
    emp_j.set("fixed_point_proximity", detail::finite_num(fp_prox));
    emp_j.set("beta_sign_flips", Json(static_cast<double>(beta_sign_flips)));
    emp_j.set("n_relevant", Json(static_cast<double>(erep.n_relevant)));
    emp_j.set("n_marginal", Json(static_cast<double>(erep.n_marginal)));
    emp_j.set("n_irrelevant", Json(static_cast<double>(erep.n_irrelevant)));

    Json cls_arr = Json::array();
    for (auto cl : erep.classifications) cls_arr.push(Json(detail::coupling_class_name(cl)));
    emp_j.set("classifications", std::move(cls_arr));

    Json jdirs = Json::array();
    for (const auto& dir : erep.jacobian_directions) {
      Json dj = Json::object();
      dj.set("eigenvalue", detail::finite_num(dir.eigenvalue));
      dj.set("classification", Json(detail::coupling_class_name(dir.classification)));
      dj.set("eigenvector", detail::to_json_vec(dir.eigenvector));
      jdirs.push(std::move(dj));
    }
    emp_j.set("jacobian_directions", std::move(jdirs));
    out.set("empirical_rg_flow", std::move(emp_j));
  }

  // 3. Nested spatial coarse-graining information loss & Umegaki DPI c-curve.
  if (has_cg) {
    const auto micro = detail::parse_double_vec(req["micro_prob"], "micro_prob");
    std::vector<std::vector<int>> parts;
    for (const auto& pj : req["nested_partitions"].as_array()) {
      parts.push_back(detail::parse_int_vec(pj, "nested_partitions"));
    }
    const auto cg = klimax::rg::analyze_coarse_graining_loss(micro, parts);
    Json cg_j = Json::object();
    cg_j.set("micro_entropy", detail::finite_num(cg.micro_entropy));
    cg_j.set("macro_entropy", detail::finite_num(cg.macro_entropy));
    cg_j.set("information_loss_kl", detail::finite_num(cg.information_loss_kl));
    cg_j.set("dpi_monotone_ok", Json(cg.dpi_monotone_ok));
    cg_j.set("effective_degrees_of_freedom_c",
             detail::finite_num(cg.effective_degrees_of_freedom_c));
    cg_j.set("c_curve_by_scale", detail::to_json_vec(cg.c_curve_by_scale));
    cg_j.set("info_loss_curve", detail::to_json_vec(cg.info_loss_curve));
    out.set("coarse_graining_info", std::move(cg_j));
  }

  // 4. Wilson-Fisher RG fixed-point stability analysis.
  if (has_wf) {
    const Json& wf = req["wilson_fisher"];
    const double eps = detail::json_double(wf, "epsilon", 0.5);
    std::vector<double> guess = {-0.15, 0.30};
    if (wf.has("initial_guess") && wf["initial_guess"].is_array()) {
      guess = detail::parse_double_vec(wf["initial_guess"], "wilson_fisher.initial_guess");
    }
    const double m_tol = detail::json_double(wf, "marginal_tol", 1e-3);
    const auto fp = klimax::rg::analyze_wilson_fisher_fixed_point(eps, guess, m_tol);

    Json fp_j = Json::object();
    fp_j.set("converged", Json(fp.converged));
    fp_j.set("iterations", Json(static_cast<double>(fp.iterations)));
    fp_j.set("residual_norm", detail::finite_num(fp.residual_norm));
    fp_j.set("fixed_point", detail::to_json_vec(fp.fixed_point));
    fp_j.set("stability_jacobian", detail::to_json_matrix(fp.stability_jacobian));
    fp_j.set("n_relevant", Json(static_cast<double>(fp.n_relevant)));
    fp_j.set("n_marginal", Json(static_cast<double>(fp.n_marginal)));
    fp_j.set("n_irrelevant", Json(static_cast<double>(fp.n_irrelevant)));
    fp_j.set("correlation_exponent_nu", detail::finite_num(fp.correlation_exponent_nu));

    Json dirs = Json::array();
    for (const auto& d : fp.directions) {
      Json dj = Json::object();
      dj.set("eigenvalue", detail::finite_num(d.eigenvalue));
      dj.set("classification", Json(detail::coupling_class_name(d.classification)));
      dj.set("eigenvector", detail::to_json_vec(d.eigenvector));
      dirs.push(std::move(dj));
    }
    fp_j.set("directions", std::move(dirs));
    out.set("wilson_fisher_fixed_point", std::move(fp_j));
  }

  out.set("firewall", detail::firewall_audit_to_json(fw));
  return out;
}

// ============================================================================
// 5. Operation 3: evolve_manifold_value_flow (klimax::manifold)
// ============================================================================

inline Json op_evolve_manifold_value_flow(const Json& req) {
  const auto fw = detail::enforce_request_firewall(req, "evolve_manifold_value_flow");

  if (!req.has("agents") || !req["agents"].is_array() || req["agents"].size() == 0) {
    throw std::invalid_argument(
        "science::value_circulation::evolve_manifold_value_flow: non-empty 'agents' array required");
  }

  klimax::manifold::ManifoldEquilibrationParams params;
  params.manifold = detail::parse_manifold_type(
      detail::json_string(req, "manifold_type", "fisher_simplex"));
  params.dim = detail::json_int(req, "dim", 0);
  params.dt = detail::json_double(req, "dt", 0.04);
  params.steps = detail::json_int(req, "steps", 250);
  params.intra_community_coupling = detail::json_double(req, "intra_community_coupling", 1.0);
  params.inter_community_coupling = detail::json_double(req, "inter_community_coupling", 0.35);
  params.rotational_curl = detail::json_double(req, "rotational_curl", 0.15);
  params.weight_plasticity = detail::json_double(req, "weight_plasticity", 0.12);
  params.power_reinforcement = detail::json_double(req, "power_reinforcement", 0.20);
  params.noise_sigma = detail::json_double(req, "noise_sigma", 0.0);
  params.seed = detail::json_u64(req, "seed", 20261202ULL);
  params.return_trajectories = detail::json_bool(req, "return_trajectories", false);

  std::vector<klimax::manifold::CommunityAgentSpec> agents;
  agents.reserve(req["agents"].size());
  int auto_id = 0;
  for (const auto& aj : req["agents"].as_array()) {
    klimax::manifold::CommunityAgentSpec spec;
    spec.id = detail::json_int(aj, "id", auto_id++);
    spec.is_ai = detail::json_bool(aj, "is_ai", false);
    if (aj.has("communities") && aj["communities"].is_array()) {
      spec.communities = detail::parse_int_vec(aj["communities"], "agents.communities");
    } else {
      spec.communities = {0};
    }
    spec.adaptation_rate = detail::json_double(aj, "adaptation_rate", 0.25);
    spec.prior_stiffness = detail::json_double(aj, "prior_stiffness", 0.0);
    if (aj.has("prior_state") && aj["prior_state"].is_array()) {
      spec.prior_state = detail::parse_double_vec(aj["prior_state"], "agents.prior_state");
    }
    if (aj.has("initial_state") && aj["initial_state"].is_array()) {
      spec.initial_state = detail::parse_double_vec(aj["initial_state"], "agents.initial_state");
    } else if (aj.has("register_state") && aj["register_state"].is_array()) {
      spec.initial_state = detail::parse_double_vec(aj["register_state"], "agents.register_state");
    }
    if (params.dim <= 0 && !spec.initial_state.empty()) {
      params.dim = static_cast<int>(spec.initial_state.size());
    }
    agents.push_back(std::move(spec));
  }
  if (params.dim <= 0) params.dim = 5;

  std::vector<double> frechet_weights;
  if (req.has("agent_weights") && req["agent_weights"].is_array()) {
    frechet_weights = detail::parse_double_vec(req["agent_weights"], "agent_weights");
  }

  // Project initial states onto the target manifold for initial geometric baseline.
  std::vector<std::vector<double>> init_states;
  init_states.reserve(agents.size());
  for (const auto& ag : agents) {
    std::vector<double> st = ag.initial_state;
    if (st.empty()) st.assign(static_cast<std::size_t>(params.dim), 1.0 / params.dim);
    st.resize(static_cast<std::size_t>(params.dim), 0.0);
    init_states.push_back(klimax::manifold::project_to_manifold(st, params.manifold));
  }

  const auto rep = klimax::manifold::simulate_relational_equilibration(agents, params);
  const auto mu_init =
      klimax::manifold::intrinsic_frechet_mean(init_states, frechet_weights, params.manifold);
  const auto mu_final =
      klimax::manifold::intrinsic_frechet_mean(rep.final_states, frechet_weights, params.manifold);

  double disp_init = 0.0;
  double disp_final = 0.0;
  for (std::size_t i = 0; i < init_states.size(); ++i) {
    disp_init += klimax::manifold::geodesic_distance(init_states[i], mu_init, params.manifold);
  }
  for (std::size_t i = 0; i < rep.final_states.size(); ++i) {
    disp_final +=
        klimax::manifold::geodesic_distance(rep.final_states[i], mu_final, params.manifold);
  }
  if (!init_states.empty()) disp_init /= static_cast<double>(init_states.size());
  if (!rep.final_states.empty()) disp_final /= static_cast<double>(rep.final_states.size());

  // Riemannian holonomy curvature barrier around geodesic triangle (x_0 -> x_1 -> x_2 -> x_0).
  auto triangle_holonomy_defect = [&](const std::vector<std::vector<double>>& pts) -> double {
    if (pts.size() < 3) return 0.0;
    // Choose three maximally separated states to span a non-degenerate geodesic triangle.
    std::size_t idx0 = 0;
    std::size_t idx1 = 1;
    double best01 = -1.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
      for (std::size_t j = i + 1; j < pts.size(); ++j) {
        const double dij = klimax::manifold::geodesic_distance(pts[i], pts[j], params.manifold);
        if (dij > best01) {
          best01 = dij;
          idx0 = i;
          idx1 = j;
        }
      }
    }
    std::size_t idx2 = 0;
    double best2 = -1.0;
    for (std::size_t k = 0; k < pts.size(); ++k) {
      if (k == idx0 || k == idx1) continue;
      const double d0k = klimax::manifold::geodesic_distance(pts[idx0], pts[k], params.manifold);
      const double d1k = klimax::manifold::geodesic_distance(pts[idx1], pts[k], params.manifold);
      const double score = std::min(d0k, d1k);
      if (score > best2) {
        best2 = score;
        idx2 = k;
      }
    }
    const auto& x0 = pts[idx0];
    const auto& x1 = pts[idx1];
    const auto& x2 = pts[idx2];
    const auto v0 = klimax::manifold::log_map(x0, x1, params.manifold);
    const double n0 = klimax::manifold::tangent_norm(x0, v0, params.manifold);
    if (n0 <= 1e-12) return 0.0;
    const auto v1 = klimax::manifold::parallel_transport(x0, x1, v0, params.manifold);
    const auto v2 = klimax::manifold::parallel_transport(x1, x2, v1, params.manifold);
    const auto v_back = klimax::manifold::parallel_transport(x2, x0, v2, params.manifold);
    std::vector<double> diff(v0.size(), 0.0);
    for (std::size_t k = 0; k < diff.size(); ++k) diff[k] = v_back[k] - v0[k];
    return klimax::manifold::tangent_norm(x0, diff, params.manifold) / n0;
  };
  const double curvature_barrier = triangle_holonomy_defect(init_states);
  const double final_curvature_barrier =
      triangle_holonomy_defect(rep.community_centroids.size() >= 3 ? rep.community_centroids
                                                                   : rep.final_states);

  // Cross-register metric anisotropy: spread of per-register geodesic log-displacements
  // and Fisher-Rao metric diagonal condition ratio on FisherSimplex.
  const std::size_t dim_u = static_cast<std::size_t>(rep.dim);
  std::vector<double> register_flow_rms(dim_u, 0.0);
  if (!init_states.empty() && init_states.size() == rep.final_states.size()) {
    for (std::size_t i = 0; i < init_states.size(); ++i) {
      const auto lg = klimax::manifold::log_map(init_states[i], rep.final_states[i], params.manifold);
      for (std::size_t k = 0; k < std::min(dim_u, lg.size()); ++k) {
        register_flow_rms[k] += lg[k] * lg[k];
      }
    }
    for (double& v : register_flow_rms) {
      v = std::sqrt(v / static_cast<double>(init_states.size()));
    }
  }
  double metric_anisotropy = 1.0;
  if (params.manifold == klimax::manifold::ManifoldType::FisherSimplex && !mu_final.empty()) {
    double min_p = std::numeric_limits<double>::infinity();
    double max_p = 0.0;
    for (double p : mu_final) {
      const double pc = std::max(1e-9, p);
      min_p = std::min(min_p, pc);
      max_p = std::max(max_p, pc);
    }
    if (min_p > 0.0 && std::isfinite(min_p)) metric_anisotropy = max_p / min_p;
  } else if (!register_flow_rms.empty()) {
    double min_r = std::numeric_limits<double>::infinity();
    double max_r = 0.0;
    for (double r : register_flow_rms) {
      min_r = std::min(min_r, r);
      max_r = std::max(max_r, r);
    }
    metric_anisotropy = (min_r > 1e-12) ? (max_r / min_r) : (1.0 + max_r);
  }

  std::string regime = "convergent_equilibration";
  if (!rep.reached_quasi_equilibrium && rep.rotational_energy_share >= 0.35) {
    regime = "persistent_rotational_circulation";
  } else if (disp_final > disp_init * 1.05 && !rep.reached_quasi_equilibrium) {
    regime = "divergent_fragmentation";
  }

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("manifold_type", Json(detail::manifold_type_name(params.manifold)));
  out.set("n_agents", Json(static_cast<double>(rep.n_agents)));
  out.set("n_communities", Json(static_cast<double>(rep.n_communities)));
  out.set("dim", Json(static_cast<double>(rep.dim)));
  out.set("reached_quasi_equilibrium", Json(rep.reached_quasi_equilibrium));
  out.set("regime_classification", Json(regime));
  out.set("initial_tangent_norm", detail::finite_num(rep.initial_tangent_norm));
  out.set("final_tangent_norm", detail::finite_num(rep.final_tangent_norm));
  out.set("equilibration_ratio", detail::finite_num(rep.equilibration_ratio));
  out.set("lyapunov_potential_initial", detail::finite_num(rep.lyapunov_potential_initial));
  out.set("lyapunov_potential_final", detail::finite_num(rep.lyapunov_potential_final));
  out.set("gradient_energy_share", detail::finite_num(rep.gradient_energy_share));
  out.set("rotational_energy_share", detail::finite_num(rep.rotational_energy_share));
  out.set("mean_intra_community_coherence", detail::finite_num(rep.mean_intra_community_coherence));
  out.set("mean_inter_community_distance", detail::finite_num(rep.mean_inter_community_distance));
  out.set("global_order_parameter", detail::finite_num(rep.global_order_parameter));
  out.set("emergent_power_gini", detail::finite_num(rep.emergent_power_gini));
  out.set("emergent_power_entropy", detail::finite_num(rep.emergent_power_entropy));
  out.set("dominant_center_agent", Json(static_cast<double>(rep.dominant_center_agent)));
  out.set("dominant_center_share", detail::finite_num(rep.dominant_center_share));
  out.set("holonomy_curvature_barrier", detail::finite_num(curvature_barrier));
  out.set("final_holonomy_curvature_barrier", detail::finite_num(final_curvature_barrier));
  out.set("cross_register_metric_anisotropy", detail::finite_num(metric_anisotropy));
  out.set("register_flow_rms", detail::to_json_vec(register_flow_rms));
  out.set("mean_geodesic_dispersion_initial", detail::finite_num(disp_init));
  out.set("mean_geodesic_dispersion_final", detail::finite_num(disp_final));
  out.set("global_frechet_mean_initial", detail::to_json_vec(mu_init));
  out.set("global_frechet_mean_final", detail::to_json_vec(mu_final));
  out.set("emergent_power_weights", detail::to_json_vec(rep.emergent_power_weights));
  out.set("final_states", detail::to_json_matrix(rep.final_states));
  out.set("community_centroids", detail::to_json_matrix(rep.community_centroids));
  out.set("firewall", detail::firewall_audit_to_json(fw));
  return out;
}

// ============================================================================
// 6. Operation 4: encode_open_quantum_phase
//    (physis::quantum::Lindblad + ploke::opalg + klimax::cycles holonomy)
// ============================================================================

inline Json op_encode_open_quantum_phase(const Json& req) {
  const auto fw = detail::enforce_request_firewall(req, "encode_open_quantum_phase");

  physis::quantum::Operator H;
  std::vector<physis::quantum::Operator> jumps;
  physis::quantum::Operator rho0;

  std::size_t n = 0;

  if (req.has("hamiltonian_real") && req["hamiltonian_real"].is_array()) {
    const Json* h_im = req.find("hamiltonian_imag");
    H = detail::parse_complex_operator(req["hamiltonian_real"], h_im, "hamiltonian");
    n = H.n;
    if (detail::operator_hermiticity_error(H) > 1e-6) {
      throw std::invalid_argument(
          "science::value_circulation::encode_open_quantum_phase: Hamiltonian must be Hermitian");
    }
    H = detail::symmetrize_hermitian(H);
  } else if (req.has("register_amplitudes") && req["register_amplitudes"].is_array()) {
    const auto amps = detail::parse_double_vec(req["register_amplitudes"], "register_amplitudes");
    n = amps.size();
    if (n < 2 || n > 10) {
      throw std::invalid_argument(
          "science::value_circulation::encode_open_quantum_phase: register count must lie in [2, 10]");
    }
    std::vector<double> phases(n, 0.0);
    if (req.has("register_phases") && req["register_phases"].is_array()) {
      phases = detail::parse_double_vec(req["register_phases"], "register_phases");
      if (phases.size() != n) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: register_phases size mismatch");
      }
    }
    H = physis::quantum::Operator(n);
    // Diagonal on-site frequencies from register energies (optional) or uniform zero.
    if (req.has("register_energies") && req["register_energies"].is_array()) {
      const auto energies = detail::parse_double_vec(req["register_energies"], "register_energies");
      if (energies.size() != n) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: register_energies size mismatch");
      }
      for (std::size_t i = 0; i < n; ++i) H(i, i) = physis::quantum::Complex(energies[i], 0.0);
    }
    if (req.has("coupling_matrix") && req["coupling_matrix"].is_array()) {
      const auto J = detail::parse_double_matrix(req["coupling_matrix"], "coupling_matrix");
      if (J.size() != n) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: coupling_matrix size mismatch");
      }
      std::vector<std::vector<double>> cphi(n, std::vector<double>(n, 0.0));
      if (req.has("coupling_phases") && req["coupling_phases"].is_array()) {
        cphi = detail::parse_double_matrix(req["coupling_phases"], "coupling_phases");
      }
      for (std::size_t i = 0; i < n; ++i) {
        if (J[i].size() != n) {
          throw std::invalid_argument(
              "science::value_circulation::encode_open_quantum_phase: coupling_matrix must be square");
        }
        for (std::size_t j = i + 1; j < n; ++j) {
          const double mag = 0.5 * (J[i][j] + J[j][i]);
          const double ang =
              (i < cphi.size() && j < cphi[i].size()) ? cphi[i][j] : (phases[j] - phases[i]);
          const physis::quantum::Complex z = std::polar(mag, ang);
          H(i, j) = z;
          H(j, i) = std::conj(z);
        }
      }
    } else {
      const double default_coupling = detail::json_double(req, "default_coupling", 0.0);
      if (default_coupling != 0.0) {
        for (std::size_t i = 0; i < n; ++i) {
          const std::size_t j = (i + 1) % n;
          if (i < j) {
            const physis::quantum::Complex z =
                std::polar(default_coupling, phases[j] - phases[i]);
            H(i, j) += z;
            H(j, i) += std::conj(z);
          }
        }
      }
    }
    // Build pure initial state |psi_0> = normalize(a_k e^{i theta_k}) if no explicit rho0 given.
    std::vector<physis::quantum::Complex> psi(n);
    double norm_sq = 0.0;
    for (std::size_t k = 0; k < n; ++k) {
      psi[k] = std::polar(std::max(0.0, amps[k]), phases[k]);
      norm_sq += std::norm(psi[k]);
    }
    if (norm_sq <= 1e-18) {
      throw std::invalid_argument(
          "science::value_circulation::encode_open_quantum_phase: register_amplitudes have zero norm");
    }
    rho0 = physis::quantum::pure_state(psi);
  } else {
    throw std::invalid_argument(
        "science::value_circulation::encode_open_quantum_phase: provide 'hamiltonian_real' or 'register_amplitudes'");
  }

  if (n < 2 || n > 10) {
    throw std::invalid_argument(
        "science::value_circulation::encode_open_quantum_phase: Hilbert dimension must lie in [2, 10]");
  }

  // Optional explicit initial density matrix or state vector overrides.
  if (req.has("initial_rho_real") && req["initial_rho_real"].is_array()) {
    rho0 = detail::parse_complex_operator(
        req["initial_rho_real"], req.find("initial_rho_imag"), "initial_rho");
    if (rho0.n != n) {
      throw std::invalid_argument(
          "science::value_circulation::encode_open_quantum_phase: initial_rho dimension mismatch");
    }
    rho0 = detail::symmetrize_hermitian(rho0);
    const auto tr = physis::quantum::trace(rho0);
    if (std::abs(tr) <= 1e-12) {
      throw std::invalid_argument(
          "science::value_circulation::encode_open_quantum_phase: initial_rho has zero trace");
    }
    rho0 = (physis::quantum::Complex(1.0, 0.0) / tr) * rho0;
  } else if (rho0.n == 0) {
    std::vector<physis::quantum::Complex> psi(n, physis::quantum::Complex(1.0, 0.0));
    if (req.has("initial_state_amplitudes") && req["initial_state_amplitudes"].is_array()) {
      const auto amps = detail::parse_double_vec(
          req["initial_state_amplitudes"], "initial_state_amplitudes");
      if (amps.size() != n) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: initial_state_amplitudes size mismatch");
      }
      std::vector<double> ph(n, 0.0);
      if (req.has("initial_state_phases") && req["initial_state_phases"].is_array()) {
        ph = detail::parse_double_vec(req["initial_state_phases"], "initial_state_phases");
      }
      for (std::size_t k = 0; k < n; ++k) {
        psi[k] = std::polar(amps[k], (k < ph.size()) ? ph[k] : 0.0);
      }
    }
    rho0 = physis::quantum::pure_state(psi);
  }

  // Parse explicit jump operators, dephasing rates, and dissipative transition edges.
  if (req.has("jumps") && req["jumps"].is_array()) {
    for (const auto& jj : req["jumps"].as_array()) {
      if (jj.is_object() && jj.has("real")) {
        auto J = detail::parse_complex_operator(jj["real"], jj.find("imag"), "jumps");
        if (J.n != n) {
          throw std::invalid_argument(
              "science::value_circulation::encode_open_quantum_phase: jump dimension mismatch");
        }
        jumps.push_back(std::move(J));
      } else if (jj.is_array()) {
        auto J = detail::parse_complex_operator(jj, nullptr, "jumps");
        if (J.n != n) {
          throw std::invalid_argument(
              "science::value_circulation::encode_open_quantum_phase: jump dimension mismatch");
        }
        jumps.push_back(std::move(J));
      }
    }
  }
  if (req.has("dephasing_rates") && req["dephasing_rates"].is_array()) {
    const auto dr = detail::parse_double_vec(req["dephasing_rates"], "dephasing_rates");
    if (dr.size() != n) {
      throw std::invalid_argument(
          "science::value_circulation::encode_open_quantum_phase: dephasing_rates size mismatch");
    }
    for (std::size_t k = 0; k < n; ++k) {
      if (dr[k] < 0.0) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: dephasing_rates must be >= 0");
      }
      if (dr[k] > 0.0) {
        physis::quantum::Operator L_k(n);
        L_k(k, k) = physis::quantum::Complex(std::sqrt(dr[k]), 0.0);
        jumps.push_back(std::move(L_k));
      }
    }
  }
  if (req.has("dissipation_edges") && req["dissipation_edges"].is_array()) {
    for (const auto& ej : req["dissipation_edges"].as_array()) {
      const int u = detail::json_required_int(ej, "from");
      const int v = detail::json_required_int(ej, "to");
      const double rate = detail::json_required_double(ej, "rate");
      if (u < 0 || u >= static_cast<int>(n) || v < 0 || v >= static_cast<int>(n) || rate < 0.0) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: invalid dissipation_edge");
      }
      if (rate > 0.0) {
        physis::quantum::Operator L_uv(n);
        L_uv(static_cast<std::size_t>(v), static_cast<std::size_t>(u)) =
            physis::quantum::Complex(std::sqrt(rate), 0.0);
        jumps.push_back(std::move(L_uv));
      }
    }
  }

  std::vector<double> times = {0.0, 0.25, 0.5, 1.0, 2.0, 5.0};
  if (req.has("times") && req["times"].is_array() && req["times"].size() > 0) {
    times = detail::parse_double_vec(req["times"], "times");
    for (double t : times) {
      if (t < 0.0) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: times must be >= 0");
      }
    }
  }

  // Genuine physis::quantum::lindbladian master-equation evolution.
  const auto L = physis::quantum::lindbladian(H, jumps);
  const auto stat = physis::quantum::stationary(L, 1e-8);
  const auto spec = physis::quantum::spectrum(L);

  Json traj = Json::array();
  double max_trace_err = 0.0;
  double max_herm_err = 0.0;
  bool all_psd = true;
  bool coherence_monotone_nonincreasing = true;
  double prev_coh = std::numeric_limits<double>::infinity();

  for (double t : times) {
    const auto rho_t = (t == 0.0) ? rho0 : physis::quantum::evolved(L, rho0, t);
    const auto diag = detail::diagnose_density_operator(rho_t);
    max_trace_err = std::max(max_trace_err,
                             std::hypot(diag.trace_real - 1.0, diag.trace_imag));
    max_herm_err = std::max(max_herm_err, diag.hermiticity_error);
    if (!diag.is_psd) all_psd = false;
    if (diag.l1_coherence > prev_coh + 1e-9) coherence_monotone_nonincreasing = false;
    prev_coh = diag.l1_coherence;

    Json tj = detail::density_diagnostics_to_json(diag);
    tj.set("time", detail::finite_num(t));
    traj.push(std::move(tj));
  }

  const auto stat_diag = detail::diagnose_density_operator(stat.state);

  // Non-Hermitian Pancharatnam geometric phase & Petermann condition number K_P
  // via klimax::cycles::analyze_nonhermitian_holonomy.
  klimax::cycles::NonHermitianHolonomyConfig hcfg;
  hcfg.cycle_period = detail::json_double(req, "cycle_period", 1.0);
  hcfg.max_transient_powers = detail::json_int(req, "max_transient_powers", 16);

  if (req.has("holonomy_transfer_edges") && req["holonomy_transfer_edges"].is_array() &&
      req["holonomy_transfer_edges"].size() > 0) {
    for (const auto& ej : req["holonomy_transfer_edges"].as_array()) {
      const auto M = detail::parse_complex_operator(
          ej.has("real") ? ej["real"] : ej, ej.find("imag"), "holonomy_transfer_edges");
      if (hcfg.edges.empty()) hcfg.dim = static_cast<int>(M.n);
      if (static_cast<int>(M.n) != hcfg.dim) {
        throw std::invalid_argument(
            "science::value_circulation::encode_open_quantum_phase: holonomy_transfer_edges dim mismatch");
      }
      hcfg.edges.push_back(detail::operator_to_transfer_matrix(M));
    }
  } else {
    // Construct 3-step loop transfer matrices from effective non-Hermitian Lindblad Hamiltonian
    // H_eff = H - (i/2) sum_k L_k^dag L_k rotated across cyclic gauge phases.
    hcfg.dim = static_cast<int>(n);
    physis::quantum::Operator H_eff = physis::quantum::Complex(0.0, -1.0) * H;
    for (const auto& J : jumps) {
      H_eff = H_eff - physis::quantum::Complex(0.5, 0.0) * (physis::quantum::dagger(J) * J);
    }
    const double dt_step = hcfg.cycle_period / 3.0;
    for (int s = 0; s < 3; ++s) {
      physis::quantum::Operator G(n);
      const double phi_s = 2.0 * std::numbers::pi * static_cast<double>(s) / 3.0;
      for (std::size_t k = 0; k < n; ++k) {
        G(k, k) = std::polar(1.0, phi_s * static_cast<double>(k) / static_cast<double>(n));
      }
      const auto H_rot = G * H_eff * physis::quantum::dagger(G);
      const auto T_step = physis::quantum::exponential(physis::quantum::Complex(dt_step, 0.0) * H_rot);
      hcfg.edges.push_back(detail::operator_to_transfer_matrix(T_step));
    }
  }
  const auto hrep = klimax::cycles::analyze_nonhermitian_holonomy(hcfg);

  Json hol_j = Json::object();
  hol_j.set("ok", Json(hrep.ok));
  hol_j.set("spectral_radius", detail::finite_num(hrep.spectral_radius));
  hol_j.set("floquet_exponent", detail::finite_num(hrep.floquet_exponent));
  hol_j.set("monodromy_phase", detail::finite_num(hrep.monodromy_phase));
  hol_j.set("pancharatnam_phase", detail::finite_num(hrep.pancharatnam_phase));
  hol_j.set("pancharatnam_visibility", detail::finite_num(hrep.pancharatnam_visibility));
  hol_j.set("pancharatnam_well_defined", Json(hrep.pancharatnam_well_defined));
  hol_j.set("petermann_factor", detail::finite_num(hrep.petermann_factor, 1.0));
  hol_j.set("near_exceptional_point", Json(hrep.near_exceptional_point));
  hol_j.set("normality_defect", detail::finite_num(hrep.normality_defect));
  hol_j.set("max_transient_norm", detail::finite_num(hrep.max_transient_norm));
  hol_j.set("transient_snowball_risk", Json(hrep.transient_snowball_risk));

  Json spec_re = Json::array();
  Json spec_im = Json::array();
  const std::size_t n_spec = std::min<std::size_t>(spec.size(), 16);
  for (std::size_t k = 0; k < n_spec; ++k) {
    spec_re.push(detail::finite_num(spec[k].real()));
    spec_im.push(detail::finite_num(spec[k].imag()));
  }

  const double safe_gap = std::isfinite(stat.gap) ? stat.gap : 0.0;

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("hilbert_dim", Json(static_cast<double>(n)));
  out.set("n_jump_operators", Json(static_cast<double>(jumps.size())));
  out.set("liouvillian_spectral_gap", detail::finite_num(safe_gap));
  out.set("stationary_dimension", Json(static_cast<double>(stat.dimension)));
  out.set("stationary_residual", detail::finite_num(stat.residual));
  out.set("max_trace_error", detail::finite_num(max_trace_err));
  out.set("max_hermiticity_error", detail::finite_num(max_herm_err));
  out.set("all_states_psd", Json(all_psd));
  out.set("coherence_monotone_nonincreasing", Json(coherence_monotone_nonincreasing));
  out.set("trajectory", std::move(traj));
  out.set("stationary_state", detail::density_diagnostics_to_json(stat_diag));
  out.set("leading_spectrum_real", std::move(spec_re));
  out.set("leading_spectrum_imag", std::move(spec_im));
  out.set("nonhermitian_holonomy", std::move(hol_j));
  out.set("firewall", detail::firewall_audit_to_json(fw));
  return out;
}

// ============================================================================
// 7. Operation 5: analyze_value_braids_and_topology
//    (kinesis::braids + morphe::algebra::Braid + ploke::topalg)
// ============================================================================

inline Json op_analyze_value_braids_and_topology(const Json& req) {
  const auto fw = detail::enforce_request_firewall(req, "analyze_value_braids_and_topology");

  const bool has_word = req.has("braid_word") && req["braid_word"].is_object();
  const bool has_traj = req.has("trajectories") && req["trajectories"].is_object();
  const bool has_cloud = req.has("point_cloud") && req["point_cloud"].is_array() &&
                         req["point_cloud"].size() > 0;
  const bool has_cm = (req.has("transition_matrix") && req["transition_matrix"].is_array()) ||
                      (req.has("cell_adjacency") && req["cell_adjacency"].is_array());

  if (!has_word && !has_traj && !has_cloud && !has_cm) {
    throw std::invalid_argument(
        "science::value_circulation::analyze_value_braids_and_topology: provide at least one of "
        "'braid_word', 'trajectories', 'point_cloud', 'transition_matrix', or 'cell_adjacency'");
  }

  Json out = Json::object();
  out.set("ok", Json(true));

  // 1. Artin Braid Topology & Unitary Temperley-Lieb / Jones-Wenzl Invariants.
  if (has_word || has_traj) {
    ploke::topalg::DynamicalBraidResult bres;
    if (has_traj) {
      const Json& tj = req["trajectories"];
      kinesis::braids::Samples s;
      s.times = detail::parse_double_vec(tj["times"], "trajectories.times");
      if (!tj.has("points") || !tj["points"].is_array()) {
        throw std::invalid_argument(
            "science::value_circulation::analyze_value_braids_and_topology: missing trajectories.points");
      }
      for (const auto& step_arr : tj["points"].as_array()) {
        std::vector<kinesis::braids::Point> row;
        for (const auto& p : step_arr.as_array()) {
          if (p.size() < 2) {
            throw std::invalid_argument(
                "science::value_circulation::analyze_value_braids_and_topology: point needs [x, y]");
          }
          row.push_back(kinesis::braids::Point{
              detail::require_finite(p[0].as_number(), "trajectories.points.x"),
              detail::require_finite(p[1].as_number(), "trajectories.points.y")});
        }
        s.at.push_back(std::move(row));
      }
      if (tj.has("labels") && tj["labels"].is_array()) {
        s.labels = detail::parse_string_vec(tj["labels"], "trajectories.labels");
      }
      kinesis::braids::Assumptions A;
      if (tj.has("speed_bounds") && tj["speed_bounds"].is_array()) {
        A.speed = detail::parse_double_vec(tj["speed_bounds"], "trajectories.speed_bounds");
      } else {
        A.speed = {detail::json_double(tj, "speed_bound", 10.0)};
      }
      A.error = detail::json_double(tj, "position_error", 0.0);
      A.separation = detail::json_double(tj, "separation", 0.0);
      A.angle = detail::json_double(tj, "projection_angle", 0.0);
      bres = ploke::topalg::analyze_dynamical_braid(s, A);
    } else {
      const Json& bw = req["braid_word"];
      const int strands = detail::json_required_int(bw, "strands");
      if (strands < 2) {
        throw std::invalid_argument(
            "science::value_circulation::analyze_value_braids_and_topology: strands must be >= 2");
      }
      std::vector<int> word;
      if (bw.has("word") && bw["word"].is_array()) {
        word = detail::parse_int_vec(bw["word"], "braid_word.word");
      }
      const double duration = detail::json_double(bw, "duration", 1.0);
      morphe::algebra::Braid braid(static_cast<std::size_t>(strands), std::move(word));
      bres = ploke::topalg::analyze_dynamical_braid(braid, duration);
    }

    Json bj = Json::object();
    bj.set("strands", Json(static_cast<double>(bres.strands)));
    bj.set("word", detail::to_json_int_vec(bres.braid.word));
    bj.set("word_str", Json(bres.braid.str()));
    bj.set("word_length", Json(static_cast<double>(bres.word_length)));
    bj.set("reduced_word", detail::to_json_int_vec(bres.reduced_word));
    bj.set("reduced_word_length", Json(static_cast<double>(bres.reduced_word_length)));
    bj.set("handle_reduction_steps", Json(static_cast<double>(bres.handle_reduction_steps)));
    bj.set("handle_reduction_finished", Json(bres.handle_reduction_finished));
    bj.set("is_trivial", Json(bres.is_trivial));
    bj.set("is_pure", Json(bres.is_pure));
    bj.set("writhe", Json(static_cast<double>(bres.writhe)));
    bj.set("permutation", detail::to_json_size_vec(bres.permutation));
    bj.set("burau_entropy_lower_bound", detail::finite_num(bres.burau_entropy_lower_bound));
    bj.set("dynnikov_entropy", detail::finite_num(bres.dynnikov_entropy));
    bj.set("entropy_settled", Json(bres.entropy_settled));
    bj.set("braiding_exponent", detail::finite_num(bres.braiding_exponent));
    bj.set("alexander_computed", Json(bres.alexander_computed));
    bj.set("alexander_str", Json(bres.alexander_str));
    bj.set("alexander_degree", Json(static_cast<double>(bres.alexander_degree)));
    if (bres.has_certificate) {
      bj.set("certified", Json(bres.certified));
      bj.set("certificate_margin", detail::finite_num(bres.certificate_margin));
      bj.set("coarse_margin", detail::finite_num(bres.coarse_margin));
      bj.set("certificate_reason", Json(bres.certificate_reason));
    }

    // Optional Artin word equivalence check via morphe::algebra::equal.
    if (req.has("compare_braid_word") && req["compare_braid_word"].is_object()) {
      const Json& cw = req["compare_braid_word"];
      const int c_strands = detail::json_int(cw, "strands", static_cast<int>(bres.strands));
      const auto c_word = detail::parse_int_vec(cw["word"], "compare_braid_word.word");
      morphe::algebra::Braid b2(static_cast<std::size_t>(c_strands), c_word);
      const auto eq = (b2.strands == bres.strands) ? morphe::algebra::equal(bres.braid, b2)
                                                   : std::optional<bool>(false);
      bj.set("equivalent_to_compare", Json(eq.has_value() && *eq));
    }

    // Unitary Temperley-Lieb / Jones-Wenzl A_{k-1} C* path representation.
    if (bres.strands >= 2 && bres.strands <= 6) {
      const std::size_t level_k = static_cast<std::size_t>(
          std::max(3, detail::json_int(req, "jones_level_k", 5)));
      const auto tl = ploke::topalg::temperley_lieb_unitary_path_rep(bres.braid, level_k);
      Json tlj = Json::object();
      tlj.set("is_unitary_path_rep", Json(tl.is_unitary_path_rep));
      tlj.set("jones_level_k", Json(static_cast<double>(tl.jones_level_k)));
      tlj.set("hilbert_dim", Json(static_cast<double>(tl.hilbert_dim)));
      tlj.set("loop_parameter_d", detail::finite_num(tl.loop_parameter_d));
      tlj.set("normalized_trace_real", detail::finite_num(tl.normalized_trace.real()));
      tlj.set("normalized_trace_imag", detail::finite_num(tl.normalized_trace.imag()));
      tlj.set("jones_bracket_real", detail::finite_num(tl.jones_bracket_value.real()));
      tlj.set("jones_bracket_imag", detail::finite_num(tl.jones_bracket_value.imag()));
      tlj.set("jones_modulus", detail::finite_num(tl.jones_modulus));
      tlj.set("spectral_phase_spread", detail::finite_num(tl.spectral_phase_spread));
      tlj.set("braid_unitarity_error", detail::finite_num(tl.braid_unitarity_error));
      tlj.set("max_braid_relation_error", detail::finite_num(tl.max_braid_relation_error));
      tlj.set("max_tl_relation_error", detail::finite_num(tl.max_tl_relation_error));
      bj.set("temperley_lieb_unitary", std::move(tlj));
    }

    out.set("braid", std::move(bj));
  }

  // 2. Vietoris-Rips Z/2 Persistent Homology (H0 fragmentation, H1 circulation loops, W1 shift).
  if (has_cloud) {
    const auto cloud = detail::parse_double_matrix(req["point_cloud"], "point_cloud");
    const double req_rad = detail::json_double(req, "max_radius", 0.0);
    const double max_rad = (req_rad > 0.0) ? req_rad : detail::auto_rips_radius(cloud);
    const std::size_t max_dim = static_cast<std::size_t>(
        std::clamp(detail::json_int(req, "max_dim", 2), 0, 2));

    const auto r1 = ploke::topalg::rips_persistent_homology(cloud, max_rad, max_dim);

    auto bars_to_json = [](const std::vector<ploke::topalg::MetricPersistenceBar>& bars) {
      Json arr = Json::array();
      for (const auto& b : bars) {
        Json bj = Json::object();
        bj.set("dimension", Json(static_cast<double>(b.dimension)));
        bj.set("birth_radius", detail::finite_num(b.birth_radius));
        bj.set("death_radius", b.death_radius.has_value() ? detail::finite_num(*b.death_radius)
                                                          : Json(nullptr));
        bj.set("is_essential", Json(b.is_essential));
        bj.set("lifetime", b.death_radius.has_value() ? detail::finite_num(b.lifetime())
                                                      : Json(nullptr));
        arr.push(std::move(bj));
      }
      return arr;
    };

    Json pj = Json::object();
    pj.set("n_points", Json(static_cast<double>(r1.n_points)));
    pj.set("max_radius", detail::finite_num(r1.max_radius));
    pj.set("n_edges", Json(static_cast<double>(r1.n_edges)));
    pj.set("n_triangles", Json(static_cast<double>(r1.n_triangles)));
    pj.set("betti_0", Json(static_cast<double>(r1.betti_at_max_radius[0])));
    pj.set("betti_1", Json(static_cast<double>(r1.betti_at_max_radius[1])));
    pj.set("betti_2", Json(static_cast<double>(r1.betti_at_max_radius[2])));
    pj.set("total_persistence_h0", detail::finite_num(r1.total_persistence_h0));
    pj.set("total_persistence_h1", detail::finite_num(r1.total_persistence_h1));
    pj.set("max_lifetime_h0", detail::finite_num(r1.max_lifetime_h0));
    pj.set("max_lifetime_h1", detail::finite_num(r1.max_lifetime_h1));
    pj.set("persistence_entropy_h0", detail::finite_num(r1.persistence_entropy_h0));
    pj.set("persistence_entropy_h1", detail::finite_num(r1.persistence_entropy_h1));
    pj.set("n_bars_h0", Json(static_cast<double>(r1.bars_h0.size())));
    pj.set("n_bars_h1", Json(static_cast<double>(r1.bars_h1.size())));
    pj.set("bars_h0", bars_to_json(r1.bars_h0));
    pj.set("bars_h1", bars_to_json(r1.bars_h1));

    if (req.has("comparison_cloud") && req["comparison_cloud"].is_array() &&
        req["comparison_cloud"].size() > 0) {
      const auto cloud2 = detail::parse_double_matrix(req["comparison_cloud"], "comparison_cloud");
      const double rad2 = (req_rad > 0.0) ? req_rad
                                          : std::max(max_rad, detail::auto_rips_radius(cloud2));
      const auto r2 = ploke::topalg::rips_persistent_homology(cloud2, rad2, max_dim);
      const double w1_h0 = ploke::topalg::diagram_wasserstein_1(r1, r2, 0);
      const double w1_h1 = ploke::topalg::diagram_wasserstein_1(r1, r2, 1);
      const double bn_h1 = ploke::topalg::diagram_bottleneck(r1, r2, 1);
      pj.set("wasserstein_1_h0", detail::finite_or_null(w1_h0));
      pj.set("wasserstein_1_h1", detail::finite_or_null(w1_h1));
      pj.set("bottleneck_h1", detail::finite_or_null(bn_h1));
    }

    out.set("persistence", std::move(pj));
  }

  // 3. Discrete Conley-Morse Attractor Poset Decomposition.
  if (has_cm) {
    ploke::topalg::ConleyMorseResult cm;
    if (req.has("transition_matrix") && req["transition_matrix"].is_array()) {
      const auto mat = detail::parse_double_matrix(req["transition_matrix"], "transition_matrix");
      const std::size_t n = mat.size();
      calx::linalg::Matrix M(n);
      for (std::size_t i = 0; i < n; ++i) {
        if (mat[i].size() != n) {
          throw std::invalid_argument(
              "science::value_circulation::analyze_value_braids_and_topology: transition_matrix must be square");
        }
        for (std::size_t j = 0; j < n; ++j) M(i, j) = mat[i][j];
      }
      const double thr = detail::json_double(req, "transition_threshold", 0.0);
      cm = ploke::topalg::conley_morse_decomposition(M, thr);
    } else {
      const auto& adj_j = req["cell_adjacency"].as_array();
      std::vector<std::vector<std::size_t>> adj;
      adj.reserve(adj_j.size());
      for (const auto& row_j : adj_j) {
        const auto rint = detail::parse_int_vec(row_j, "cell_adjacency");
        std::vector<std::size_t> row;
        for (int v : rint) {
          if (v < 0) {
            throw std::invalid_argument(
                "science::value_circulation::analyze_value_braids_and_topology: negative cell id");
          }
          row.push_back(static_cast<std::size_t>(v));
        }
        adj.push_back(std::move(row));
      }
      cm = ploke::topalg::conley_morse_decomposition(adj.size(), adj);
    }

    Json cmj = Json::object();
    cmj.set("n_cells", Json(static_cast<double>(cm.n_cells)));
    cmj.set("n_sccs", Json(static_cast<double>(cm.n_sccs)));
    cmj.set("n_attractors", Json(static_cast<double>(cm.n_attractors)));
    cmj.set("n_saddles", Json(static_cast<double>(cm.n_saddles)));
    cmj.set("n_repellers", Json(static_cast<double>(cm.n_repellers)));
    cmj.set("n_isolated", Json(static_cast<double>(cm.n_isolated)));
    cmj.set("transient_fraction", detail::finite_num(cm.transient_fraction));
    cmj.set("morse_poset_acyclic", Json(cm.morse_poset_acyclic));

    Json msets = Json::array();
    for (const auto& ms : cm.morse_sets) {
      Json mj = Json::object();
      mj.set("id", Json(static_cast<double>(ms.id)));
      mj.set("kind", Json(detail::morse_kind_name(ms.kind)));
      mj.set("cells", detail::to_json_size_vec(ms.cells));
      mj.set("conley_betti_0", Json(static_cast<double>(ms.conley_betti_0)));
      mj.set("conley_betti_1", Json(static_cast<double>(ms.conley_betti_1)));
      mj.set("conley_euler_characteristic",
             Json(static_cast<double>(ms.conley_euler_characteristic)));
      msets.push(std::move(mj));
    }
    cmj.set("morse_sets", std::move(msets));

    Json poset = Json::array();
    for (const auto& [u, v] : cm.morse_poset_edges) {
      poset.push(Json::array({Json(static_cast<double>(u)), Json(static_cast<double>(v))}));
    }
    cmj.set("morse_poset_edges", std::move(poset));
    out.set("conley_morse", std::move(cmj));
  }

  out.set("firewall", detail::firewall_audit_to_json(fw));
  return out;
}

// ============================================================================
// 8. Operation 6: detect_circulation_phase_transitions
//    Two-Axis Diagnostic: Attractor Destabilization vs Structural Rewiring
// ============================================================================

inline Json op_detect_circulation_phase_transitions(const Json& req) {
  const auto fw = detail::enforce_request_firewall(req, "detect_circulation_phase_transitions");

  if (!req.has("channels") || !req["channels"].is_array() || req["channels"].size() == 0) {
    throw std::invalid_argument(
        "science::value_circulation::detect_circulation_phase_transitions: non-empty 'channels' required");
  }

  const auto channels = detail::parse_double_matrix(req["channels"], "channels");
  const std::size_t q = channels.size();
  const std::size_t t_len = channels[0].size();
  if (t_len < 12) {
    throw std::invalid_argument(
        "science::value_circulation::detect_circulation_phase_transitions: each channel needs >= 12 steps");
  }
  for (const auto& ch : channels) {
    if (ch.size() != t_len) {
      throw std::invalid_argument(
          "science::value_circulation::detect_circulation_phase_transitions: channels must have equal length");
    }
  }

  const std::size_t window = static_cast<std::size_t>(
      std::clamp(detail::json_int(req, "window", static_cast<int>(t_len / 2)), 4, static_cast<int>(t_len)));
  const std::size_t n_surr = static_cast<std::size_t>(
      std::clamp(detail::json_int(req, "n_surrogates", 19), 0, 199));
  const std::uint64_t seed = detail::json_u64(req, "seed", 20261202ULL);
  const std::size_t fit_end = static_cast<std::size_t>(
      std::clamp(detail::json_int(req, "fit_end", static_cast<int>(t_len / 2)), 4, static_cast<int>(t_len)));
  const bool robust_mad = detail::json_bool(req, "robust_mad", false);

  // ==========================================================================
  // Axis 1: Attractor Phase-Transition Index (klimax::psr + Levy snowball)
  // ==========================================================================
  const auto std_ch = klimax::psr::standardize_channels_causal(channels, fit_end, robust_mad);

  std::vector<std::size_t> taus(q, 1);
  std::vector<std::size_t> dims(q, 2);
  for (std::size_t c = 0; c < q; ++c) {
    const auto lag = klimax::psr::select_lag_ami(std_ch[c], std::min<std::size_t>(4, t_len / 4), 8);
    taus[c] = std::clamp<std::size_t>(lag.optimal_lag, 1, 2);
    const auto dim_sel = klimax::psr::select_dim_cao_fnn(std_ch[c], taus[c], 3);
    dims[c] = std::clamp<std::size_t>(dim_sel.optimal_dim, 1, 2);
  }

  const auto phi_full = klimax::psr::multivariate_takens_embed(std_ch, dims, taus);

  // Split channels into early baseline [0, half) and late trailing [t_len - window, t_len).
  const std::size_t half = t_len / 2;
  std::vector<std::vector<double>> early_ch(q), late_ch(q);
  for (std::size_t c = 0; c < q; ++c) {
    early_ch[c].assign(std_ch[c].begin(), std_ch[c].begin() + static_cast<std::ptrdiff_t>(half));
    late_ch[c].assign(std_ch[c].end() - static_cast<std::ptrdiff_t>(window), std_ch[c].end());
  }
  const auto phi_early = klimax::psr::multivariate_takens_embed(early_ch, dims, taus);
  const auto phi_late = klimax::psr::multivariate_takens_embed(late_ch, dims, taus);

  const auto rqa_early = klimax::psr::compute_rqa(phi_early, 0.20, 2, 2);
  const auto rqa_late = klimax::psr::compute_rqa(phi_late, 0.20, 2, 2);
  const auto div_early = klimax::psr::compute_rosenstein_ftle(phi_early, 1, 2);
  const auto div_late = klimax::psr::compute_rosenstein_ftle(phi_late, 1, 2);
  const auto stgb_early = klimax::psr::compute_stage_b_local_dynamics(phi_early, 1e-2);
  const auto stgb_late = klimax::psr::compute_stage_b_local_dynamics(phi_late, 1e-2);
  const auto csd = klimax::psr::compute_classical_csd(std_ch, window);
  const auto ccm = klimax::psr::compute_ccm_matrix(std_ch, 2, 1);

  // Empirical Levy holonomy snowball check on standardized multivariate trajectory.
  std::vector<std::vector<double>> X_state(t_len, std::vector<double>(q, 0.0));
  std::vector<double> D_stress(t_len, 0.0);
  for (std::size_t t = 0; t < t_len; ++t) {
    double acc = 0.0;
    for (std::size_t c = 0; c < q; ++c) {
      X_state[t][c] = std_ch[c][t];
      acc += std::fabs(std_ch[c][t]);
    }
    D_stress[t] = acc / static_cast<double>(q);
  }
  klimax::cycles::TrajectorySnowballConfig snow_cfg;
  snow_cfg.n_surrogates = static_cast<int>(std::max<std::size_t>(19, n_surr));
  snow_cfg.seed = seed;
  snow_cfg.min_loop_length = std::max(4, static_cast<int>(t_len / 6));
  const auto snow = (q >= 2 && t_len >= 16)
                        ? klimax::cycles::detect_trajectory_snowball(X_state, D_stress, snow_cfg)
                        : klimax::cycles::TrajectorySnowballReport{};

  // Sub-indicators for Axis 1 (Attractor Basin Destabilization):
  const double ftle_shift = std::max(0.0, div_late.ftle - div_early.ftle);
  const double ftle_score = detail::clamp01(
      0.5 * std::tanh(std::max(0.0, div_late.ftle) / 0.45) +
      0.5 * std::tanh(ftle_shift / 0.30));
  const double lam_shift = std::fabs(rqa_late.laminarity - rqa_early.laminarity);
  const double tt_shift =
      std::fabs(rqa_late.trapping_time - rqa_early.trapping_time) /
      (1.0 + std::max(rqa_early.trapping_time, rqa_late.trapping_time));
  const double rqa_shift_score = detail::clamp01(0.6 * lam_shift + 0.4 * tt_shift);
  const double stage_b_rho_score = detail::clamp01(
      0.55 * detail::clamp01((stgb_late.tangent_spectral_radius - 0.72) / 0.40) +
      0.45 * std::tanh(std::max(0.0, stgb_late.sindy_residual_norm - stgb_early.sindy_residual_norm)));
  const double csd_var_score = detail::clamp01(
      0.45 * std::max(0.0, csd.max_ar1) +
      0.55 * std::tanh(std::max(0.0, csd.max_var_ratio - 1.0) / 3.0));
  const double ccm_contagion_score =
      detail::clamp01(std::max(0.0, ccm.mean_offdiag_rho));

  const double attractor_index = detail::clamp01(
      0.30 * ftle_score + 0.20 * rqa_shift_score + 0.25 * stage_b_rho_score +
      0.20 * csd_var_score + 0.05 * ccm_contagion_score);

  // ==========================================================================
  // Axis 2: Circulation-Structure Phase-Transition Index (Topological Rewiring)
  // ==========================================================================
  double hodge_flip_score = 0.0;
  bool has_hodge_pair = false;
  double hodge_solenoidal_early = 0.0;
  double hodge_solenoidal_late = 0.0;

  if (req.has("early_edges") && req["early_edges"].is_array() &&
      req.has("late_edges") && req["late_edges"].is_array() &&
      req.has("n_vertices")) {
    const int nv = detail::json_required_int(req, "n_vertices");
    auto run_hodge_edges = [&](const Json& ej_arr) {
      klimax::cycles::CycleCirculationConfig cfg;
      cfg.n_vertices = nv;
      for (const auto& ej : ej_arr.as_array()) {
        cfg.edges.push_back(klimax::cycles::DirectedEdge{
            detail::json_required_int(ej, "from"),
            detail::json_required_int(ej, "to"),
            detail::json_required_double(ej, "weight")});
      }
      return klimax::cycles::analyze_cycle_circulation(cfg);
    };
    const auto he = run_hodge_edges(req["early_edges"]);
    const auto hl = run_hodge_edges(req["late_edges"]);
    if (he.ok && hl.ok) {
      has_hodge_pair = true;
      hodge_solenoidal_early = he.non_conservative_fraction * he.non_conservative_fraction;
      hodge_solenoidal_late = hl.non_conservative_fraction * hl.non_conservative_fraction;
      hodge_flip_score = detail::clamp01(std::fabs(hodge_solenoidal_early - hodge_solenoidal_late));
    }
  }

  double braid_jump_score = 0.0;
  bool has_braid_pair = false;
  double braid_ent_early = 0.0;
  double braid_ent_late = 0.0;

  if (req.has("early_braid") && req["early_braid"].is_object() &&
      req.has("late_braid") && req["late_braid"].is_object()) {
    const auto parse_b = [](const Json& bj) {
      const int st = detail::json_required_int(bj, "strands");
      const auto w = detail::parse_int_vec(bj["word"], "braid.word");
      return ploke::topalg::analyze_dynamical_braid(
          morphe::algebra::Braid(static_cast<std::size_t>(st), w),
          detail::json_double(bj, "duration", 1.0));
    };
    const auto be = parse_b(req["early_braid"]);
    const auto bl = parse_b(req["late_braid"]);
    has_braid_pair = true;
    braid_ent_early = be.dynnikov_entropy;
    braid_ent_late = bl.dynnikov_entropy;
    braid_jump_score = detail::clamp01(std::tanh(std::fabs(bl.dynnikov_entropy - be.dynnikov_entropy)));
  }

  // H1 loop collapse & exact 1-Wasserstein persistence shift via ploke::topalg.
  double h1_collapse_score = 0.0;
  double h1_pers_early = 0.0;
  double h1_pers_late = 0.0;
  double h1_w1_shift = 0.0;
  {
    std::vector<std::vector<double>> cloud_e;
    std::vector<std::vector<double>> cloud_l;
    if (req.has("early_cloud") && req["early_cloud"].is_array() &&
        req.has("late_cloud") && req["late_cloud"].is_array()) {
      cloud_e = detail::parse_double_matrix(req["early_cloud"], "early_cloud");
      cloud_l = detail::parse_double_matrix(req["late_cloud"], "late_cloud");
    } else if (phi_early.n_points >= 4 && phi_late.n_points >= 4) {
      cloud_e = detail::shadow_to_point_cloud(phi_early, 0, std::min<std::size_t>(phi_early.n_points, 24));
      cloud_l = detail::shadow_to_point_cloud(phi_late, 0, std::min<std::size_t>(phi_late.n_points, 24));
    }
    if (cloud_e.size() >= 4 && cloud_l.size() >= 4) {
      const double rad = std::max(detail::auto_rips_radius(cloud_e), detail::auto_rips_radius(cloud_l));
      const auto r_e = ploke::topalg::rips_persistent_homology(cloud_e, rad, 2);
      const auto r_l = ploke::topalg::rips_persistent_homology(cloud_l, rad, 2);
      h1_pers_early = r_e.total_persistence_h1;
      h1_pers_late = r_l.total_persistence_h1;
      const double w1 = ploke::topalg::diagram_wasserstein_1(r_e, r_l, 1);
      h1_w1_shift = std::isfinite(w1) ? w1 : 0.0;
      const double rel_drop =
          (h1_pers_early > 1e-9) ? std::max(0.0, (h1_pers_early - h1_pers_late) / h1_pers_early)
                                 : 0.0;
      const double norm_w1 = std::tanh(h1_w1_shift / std::max(1e-6, 0.5 * rad));
      h1_collapse_score = detail::clamp01(0.55 * rel_drop + 0.45 * norm_w1);
    }
  }

  // Open-quantum coherence collapse via physis::quantum::Lindblad.
  double quantum_collapse_score = 0.0;
  bool has_quantum_pair = false;
  double q_coh_early = 0.0;
  double q_coh_late = 0.0;
  if (req.has("early_dephasing_rate") && req.has("late_dephasing_rate")) {
    const double g_e = std::max(0.0, detail::json_double(req, "early_dephasing_rate", 0.05));
    const double g_l = std::max(0.0, detail::json_double(req, "late_dephasing_rate", 1.5));
    const double q_t = std::max(0.1, detail::json_double(req, "quantum_probe_time", 1.0));
    const std::size_t qd = std::clamp<std::size_t>(q, 2, 4);
    physis::quantum::Operator Hq(qd);
    for (std::size_t i = 0; i + 1 < qd; ++i) {
      Hq(i, i + 1) = physis::quantum::Complex(0.25, 0.15);
      Hq(i + 1, i) = physis::quantum::Complex(0.25, -0.15);
    }
    std::vector<physis::quantum::Complex> psi_q(qd, physis::quantum::Complex(1.0, 0.0));
    const auto rho_q0 = physis::quantum::pure_state(psi_q);
    auto eval_coh = [&](double gamma) {
      std::vector<physis::quantum::Operator> js;
      if (gamma > 0.0) {
        for (std::size_t k = 0; k < qd; ++k) {
          physis::quantum::Operator Lk(qd);
          Lk(k, k) = physis::quantum::Complex(std::sqrt(gamma), 0.0);
          js.push_back(std::move(Lk));
        }
      }
      const auto Lq = physis::quantum::lindbladian(Hq, js);
      const auto rt = physis::quantum::evolved(Lq, rho_q0, q_t);
      return detail::off_diagonal_l1_coherence(rt);
    };
    q_coh_early = eval_coh(g_e);
    q_coh_late = eval_coh(g_l);
    has_quantum_pair = true;
    quantum_collapse_score =
        (q_coh_early > 1e-12) ? detail::clamp01(std::fabs(q_coh_early - q_coh_late) / q_coh_early)
                              : 0.0;
  }

  // RG beta-flow sign flip via klimax::rg::estimate_empirical_rg_flow.
  double rg_flip_score = 0.0;
  bool has_rg_flow = false;
  int rg_sign_flips = 0;
  if (req.has("rg_scales") && req["rg_scales"].is_array() &&
      req.has("rg_couplings_by_scale") && req["rg_couplings_by_scale"].is_array()) {
    const auto sc = detail::parse_double_vec(req["rg_scales"], "rg_scales");
    const auto cp = detail::parse_double_matrix(req["rg_couplings_by_scale"], "rg_couplings_by_scale");
    const auto rg_rep = klimax::rg::estimate_empirical_rg_flow(sc, cp, 0.05);
    has_rg_flow = true;
    if (rg_rep.discrete_beta.size() >= 2 && rg_rep.n_couplings > 0) {
      for (int c = 0; c < rg_rep.n_couplings; ++c) {
        for (std::size_t s = 1; s < rg_rep.discrete_beta.size(); ++s) {
          if (rg_rep.discrete_beta[s - 1][static_cast<std::size_t>(c)] *
                  rg_rep.discrete_beta[s][static_cast<std::size_t>(c)] < -1e-12) {
            ++rg_sign_flips;
            break;
          }
        }
      }
      rg_flip_score = detail::clamp01(
          static_cast<double>(rg_sign_flips) / static_cast<double>(rg_rep.n_couplings));
    }
  }

  // Combine structural sub-indicators over all active structural channels.
  double struct_w_sum = 0.0;
  double struct_acc = 0.0;
  auto add_struct = [&](double w, double val) {
    struct_w_sum += w;
    struct_acc += w * detail::clamp01(val);
  };
  add_struct(0.25, h1_collapse_score);
  if (has_hodge_pair) add_struct(0.30, hodge_flip_score);
  if (has_braid_pair) add_struct(0.25, braid_jump_score);
  if (has_quantum_pair) add_struct(0.15, quantum_collapse_score);
  if (has_rg_flow) add_struct(0.15, rg_flip_score);
  if (!has_hodge_pair && !has_braid_pair && !has_quantum_pair && !has_rg_flow) {
    // Also incorporate empirical Levy circulation reorganization from channels directly.
    const double ch_circ = detail::compute_circulation_composite_from_channels(std_ch);
    add_struct(0.75, ch_circ);
  }
  const double structure_index =
      (struct_w_sum > 0.0) ? detail::clamp01(struct_acc / struct_w_sum) : 0.0;

  // ==========================================================================
  // Multivariate Prichard-Theiler IAAFT & Block Time-Reversal Surrogate Audit
  // ==========================================================================
  double p_iaaft_attractor = 1.0;
  double p_iaaft_circulation = 1.0;
  double p_rev_holonomy = 1.0;
  double real_attr_surr_stat = 0.0;
  double real_circ_surr_stat = 0.0;
  double real_levy_stat = snow.ok ? snow.circulation_frobenius : 0.0;

  if (n_surr > 0) {
    // Evaluate nonlinear cross-register CCM + FTLE against Prichard-Theiler IAAFT nulls
    // (which preserve linear power spectra & cross-spectra while destroying nonlinear coupling).
    real_attr_surr_stat =
        std::max(0.0, ccm.mean_offdiag_rho) + 0.5 * std::max(0.0, div_late.ftle);
    real_circ_surr_stat =
        real_levy_stat + h1_w1_shift;

    const auto iaaft_surrs = klimax::psr::generate_multivariate_iaaft(std_ch, n_surr, seed, 30);
    std::size_t ge_attr = 0;
    std::size_t ge_circ = 0;
    for (const auto& sc : iaaft_surrs) {
      const auto s_ccm = klimax::psr::compute_ccm_matrix(sc, 2, 1);
      std::vector<std::vector<double>> s_late(q);
      for (std::size_t c = 0; c < q; ++c) {
        s_late[c].assign(sc[c].end() - static_cast<std::ptrdiff_t>(window), sc[c].end());
      }
      const auto s_phi = klimax::psr::multivariate_takens_embed(s_late, dims, taus);
      const auto s_div = klimax::psr::compute_rosenstein_ftle(s_phi, 1, 2);
      const double sa = std::max(0.0, s_ccm.mean_offdiag_rho) + 0.5 * std::max(0.0, s_div.ftle);
      if (sa >= real_attr_surr_stat - 1e-12) ++ge_attr;

      std::vector<std::vector<double>> Xs(t_len, std::vector<double>(q, 0.0));
      for (std::size_t t = 0; t < t_len; ++t) {
        for (std::size_t c = 0; c < q; ++c) Xs[t][c] = sc[c][t];
      }
      std::vector<std::vector<double>> Zs, As;
      klimax::cycles::detail::standardize_trajectory(Xs, Zs);
      const double s_levy = klimax::cycles::detail::compute_levy_area_matrix(Zs, As);
      if (s_levy >= real_circ_surr_stat - 1e-12) ++ge_circ;
    }
    p_iaaft_attractor = static_cast<double>(ge_attr + 1) / static_cast<double>(iaaft_surrs.size() + 1);
    p_iaaft_circulation = static_cast<double>(ge_circ + 1) / static_cast<double>(iaaft_surrs.size() + 1);

    const std::size_t blk = std::max<std::size_t>(3, t_len / 4);
    const auto rev_surrs =
        klimax::psr::generate_block_time_reversed(std_ch, blk, n_surr, seed ^ 0x9e3779b9ULL);
    std::size_t ge_rev = 0;
    for (const auto& rc : rev_surrs) {
      // Compare signed dominant-plane Levy area under block time reversal (time-odd signature).
      std::vector<std::vector<double>> Xr(t_len, std::vector<double>(q, 0.0));
      for (std::size_t t = 0; t < t_len; ++t) {
        for (std::size_t c = 0; c < q; ++c) Xr[t][c] = rc[c][t];
      }
      std::vector<std::vector<double>> Zr, Ar;
      klimax::cycles::detail::standardize_trajectory(Xr, Zr);
      (void)klimax::cycles::detail::compute_levy_area_matrix(Zr, Ar);
      const int pi = snow.ok ? snow.dominant_plane_i : 0;
      const int pj = snow.ok ? snow.dominant_plane_j : (q >= 2 ? 1 : 0);
      const double real_signed =
          (snow.ok && !snow.levy_area_matrix.empty()) ? snow.dominant_plane_area : 0.0;
      const double rev_signed =
          (static_cast<std::size_t>(pi) < Ar.size() && static_cast<std::size_t>(pj) < Ar.size())
              ? Ar[static_cast<std::size_t>(pi)][static_cast<std::size_t>(pj)]
              : 0.0;
      if (real_signed >= 0.0 ? (rev_signed >= real_signed - 1e-12)
                             : (rev_signed <= real_signed + 1e-12)) {
        ++ge_rev;
      }
    }
    p_rev_holonomy = static_cast<double>(ge_rev + 1) / static_cast<double>(rev_surrs.size() + 1);
  }

  // Two-axis transition regime verdict.
  const double axis_delta = attractor_index - structure_index;
  std::string regime = "stable_circulatory_regime";
  if (attractor_index >= 0.45 && structure_index >= 0.45) {
    regime = "compound_attractor_and_structural_transition";
  } else if (attractor_index >= 0.40 && (attractor_index - structure_index) >= 0.12) {
    regime = "attractor_basin_destabilization";
  } else if (structure_index >= 0.40 && (structure_index - attractor_index) >= 0.12) {
    regime = "circulation_structure_rewiring";
  }

  Json attr_j = Json::object();
  attr_j.set("index", detail::finite_num(attractor_index));
  attr_j.set("ftle_early", detail::finite_num(div_early.ftle));
  attr_j.set("ftle_late", detail::finite_num(div_late.ftle));
  attr_j.set("ftle_score", detail::finite_num(ftle_score));
  attr_j.set("rqa_laminarity_early", detail::finite_num(rqa_early.laminarity));
  attr_j.set("rqa_laminarity_late", detail::finite_num(rqa_late.laminarity));
  attr_j.set("rqa_trapping_time_early", detail::finite_num(rqa_early.trapping_time));
  attr_j.set("rqa_trapping_time_late", detail::finite_num(rqa_late.trapping_time));
  attr_j.set("rqa_shift_score", detail::finite_num(rqa_shift_score));
  attr_j.set("stage_b_spectral_radius_late", detail::finite_num(stgb_late.tangent_spectral_radius));
  attr_j.set("stage_b_sindy_residual_late", detail::finite_num(stgb_late.sindy_residual_norm));
  attr_j.set("stage_b_score", detail::finite_num(stage_b_rho_score));
  attr_j.set("csd_max_ar1", detail::finite_num(csd.max_ar1));
  attr_j.set("csd_max_var_ratio", detail::finite_num(csd.max_var_ratio));
  attr_j.set("csd_score", detail::finite_num(csd_var_score));
  attr_j.set("ccm_mean_offdiag_rho", detail::finite_num(ccm.mean_offdiag_rho));
  attr_j.set("ccm_mean_offdiag_slope", detail::finite_num(ccm.mean_offdiag_slope));

  Json struct_j = Json::object();
  struct_j.set("index", detail::finite_num(structure_index));
  struct_j.set("hodge_pair_evaluated", Json(has_hodge_pair));
  struct_j.set("hodge_solenoidal_early", detail::finite_num(hodge_solenoidal_early));
  struct_j.set("hodge_solenoidal_late", detail::finite_num(hodge_solenoidal_late));
  struct_j.set("hodge_flip_score", detail::finite_num(hodge_flip_score));
  struct_j.set("braid_pair_evaluated", Json(has_braid_pair));
  struct_j.set("braid_entropy_early", detail::finite_num(braid_ent_early));
  struct_j.set("braid_entropy_late", detail::finite_num(braid_ent_late));
  struct_j.set("braid_jump_score", detail::finite_num(braid_jump_score));
  struct_j.set("h1_total_persistence_early", detail::finite_num(h1_pers_early));
  struct_j.set("h1_total_persistence_late", detail::finite_num(h1_pers_late));
  struct_j.set("h1_wasserstein_1_shift", detail::finite_num(h1_w1_shift));
  struct_j.set("h1_collapse_score", detail::finite_num(h1_collapse_score));
  struct_j.set("quantum_pair_evaluated", Json(has_quantum_pair));
  struct_j.set("quantum_coherence_early", detail::finite_num(q_coh_early));
  struct_j.set("quantum_coherence_late", detail::finite_num(q_coh_late));
  struct_j.set("quantum_collapse_score", detail::finite_num(quantum_collapse_score));
  struct_j.set("rg_flow_evaluated", Json(has_rg_flow));
  struct_j.set("rg_sign_flips", Json(static_cast<double>(rg_sign_flips)));
  struct_j.set("rg_flip_score", detail::finite_num(rg_flip_score));

  Json surr_j = Json::object();
  surr_j.set("n_surrogates", Json(static_cast<double>(n_surr)));
  surr_j.set("iaaft_p_value_attractor", detail::finite_num(p_iaaft_attractor));
  surr_j.set("iaaft_p_value_circulation", detail::finite_num(p_iaaft_circulation));
  surr_j.set("block_time_reversal_p_value_holonomy", detail::finite_num(p_rev_holonomy));
  surr_j.set("levy_circulation_frobenius", detail::finite_num(real_levy_stat));
  surr_j.set("snowball_verdict", Json(detail::snowball_verdict_name(snow.verdict)));

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("n_channels", Json(static_cast<double>(q)));
  out.set("n_steps", Json(static_cast<double>(t_len)));
  out.set("selected_lags", detail::to_json_size_vec(taus));
  out.set("selected_dims", detail::to_json_size_vec(dims));
  out.set("attractor_transition_index", detail::finite_num(attractor_index));
  out.set("circulation_structure_transition_index", detail::finite_num(structure_index));
  out.set("axis_separation_delta", detail::finite_num(axis_delta));
  out.set("phase_transition_regime", Json(regime));
  out.set("attractor_axis", std::move(attr_j));
  out.set("circulation_structure_axis", std::move(struct_j));
  out.set("surrogate_null_audit", std::move(surr_j));
  out.set("firewall", detail::firewall_audit_to_json(fw));
  return out;
}

// ============================================================================
// 9. Operation 7: compute_gis_corridor_field_summary
//    (ploke::multilayer geodesic GIS + klimax::cycles Hodge field)
// ============================================================================

inline Json op_compute_gis_corridor_field_summary(const Json& req) {
  const auto fw = detail::enforce_request_firewall(req, "compute_gis_corridor_field_summary");

  if (!req.has("nodes") || !req["nodes"].is_array() || req["nodes"].size() < 2) {
    throw std::invalid_argument(
        "science::value_circulation::compute_gis_corridor_field_summary: 'nodes' needs >= 2 items");
  }
  if (!req.has("corridors") || !req["corridors"].is_array() || req["corridors"].size() == 0) {
    throw std::invalid_argument(
        "science::value_circulation::compute_gis_corridor_field_summary: non-empty 'corridors' required");
  }

  const std::size_t n = req["nodes"].size();
  struct GeoNode {
    std::string name;
    std::string sdg_region;
    double lat_deg = 0.0;
    double lon_deg = 0.0;
    double stock_value = 0.0;
  };
  std::vector<GeoNode> nodes;
  nodes.reserve(n);
  std::vector<std::string> region_labels;
  for (std::size_t i = 0; i < n; ++i) {
    const Json& nj = req["nodes"][i];
    GeoNode gn;
    gn.name = detail::json_string(nj, "name", ("node_" + std::to_string(i)).c_str());
    gn.sdg_region = detail::json_string(nj, "sdg_region", "");
    gn.lat_deg = detail::json_required_double(nj, "lat_deg");
    gn.lon_deg = detail::json_required_double(nj, "lon_deg");
    if (gn.lat_deg < -90.0 || gn.lat_deg > 90.0 || gn.lon_deg < -180.0 || gn.lon_deg > 180.0) {
      throw std::invalid_argument(
          "science::value_circulation::compute_gis_corridor_field_summary: lat/lon out of range");
    }
    gn.stock_value = detail::json_double(nj, "stock_value", 0.0);
    if (!gn.sdg_region.empty()) region_labels.push_back(gn.sdg_region);
    nodes.push_back(std::move(gn));
  }

  klimax::cycles::CycleCirculationConfig ccfg;
  ccfg.n_vertices = static_cast<int>(n);
  std::vector<std::vector<double>> sym_adj(n, std::vector<double>(n, 0.0));
  std::vector<double> node_outflow(n, 0.0);
  std::vector<double> node_inflow(n, 0.0);
  std::vector<double> corridor_km;

  for (const auto& cj : req["corridors"].as_array()) {
    const int u = detail::json_required_int(cj, "from");
    const int v = detail::json_required_int(cj, "to");
    const double flow = detail::json_required_double(cj, "flow_value");
    if (u < 0 || u >= static_cast<int>(n) || v < 0 || v >= static_cast<int>(n)) {
      throw std::invalid_argument(
          "science::value_circulation::compute_gis_corridor_field_summary: corridor endpoint out of range");
    }
    ccfg.edges.push_back(klimax::cycles::DirectedEdge{u, v, flow});
    const std::size_t uu = static_cast<std::size_t>(u);
    const std::size_t vv = static_cast<std::size_t>(v);
    node_outflow[uu] += flow;
    node_inflow[vv] += flow;
    sym_adj[uu][vv] += std::fabs(flow);
    sym_adj[vv][uu] += std::fabs(flow);
    corridor_km.push_back(ploke::multilayer::haversine_km(
        nodes[uu].lat_deg, nodes[uu].lon_deg, nodes[vv].lat_deg, nodes[vv].lon_deg));
  }

  if (req.has("two_cells") && req["two_cells"].is_array()) {
    for (const auto& tj : req["two_cells"].as_array()) {
      klimax::cycles::TwoCell tc;
      tc.vertices = detail::parse_int_vec(tj, "two_cells");
      ccfg.two_cells.push_back(std::move(tc));
    }
  }

  const auto crep = klimax::cycles::analyze_cycle_circulation(ccfg);
  if (!crep.ok) {
    throw std::runtime_error(
        "science::value_circulation::compute_gis_corridor_field_summary: Hodge decomposition failed");
  }

  // Exact node net divergence & geographic curl density.
  std::vector<double> node_div(n, 0.0);
  double div_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    node_div[i] = node_outflow[i] - node_inflow[i];
    div_sum += node_div[i];
  }

  // Pairwise geographic corridor crossings (braid crossing density on lon-lat plane).
  const std::size_t m = ccfg.edges.size();
  std::size_t non_adj_pairs = 0;
  std::size_t crossing_count = 0;
  double total_flow_abs = 0.0;
  double total_flow_km = 0.0;
  for (std::size_t i = 0; i < m; ++i) {
    total_flow_abs += std::fabs(ccfg.edges[i].weight);
    total_flow_km += std::fabs(ccfg.edges[i].weight) * corridor_km[i];
    const auto& ei = ccfg.edges[i];
    for (std::size_t j = i + 1; j < m; ++j) {
      const auto& ej = ccfg.edges[j];
      if (ei.from == ej.from || ei.from == ej.to || ei.to == ej.from || ei.to == ej.to) {
        continue;
      }
      ++non_adj_pairs;
      if (detail::segments_properly_intersect(
              nodes[static_cast<std::size_t>(ei.from)].lon_deg,
              nodes[static_cast<std::size_t>(ei.from)].lat_deg,
              nodes[static_cast<std::size_t>(ei.to)].lon_deg,
              nodes[static_cast<std::size_t>(ei.to)].lat_deg,
              nodes[static_cast<std::size_t>(ej.from)].lon_deg,
              nodes[static_cast<std::size_t>(ej.from)].lat_deg,
              nodes[static_cast<std::size_t>(ej.to)].lon_deg,
              nodes[static_cast<std::size_t>(ej.to)].lat_deg)) {
        ++crossing_count;
      }
    }
  }
  const double crossing_density =
      (non_adj_pairs > 0) ? (static_cast<double>(crossing_count) / static_cast<double>(non_adj_pairs))
                          : 0.0;
  const double mean_flow_km = (total_flow_abs > 1e-15) ? (total_flow_km / total_flow_abs) : 0.0;

  // Geodesic spatial autocorrelation & spatial-relational divergence via ploke::multilayer.
  std::vector<ploke::multilayer::SpatialUnit> units(n);
  for (std::size_t i = 0; i < n; ++i) {
    units[i].lat_deg = nodes[i].lat_deg;
    units[i].lon_deg = nodes[i].lon_deg;
    units[i].value = (i < crep.scalar_potential.size()) ? crep.scalar_potential[i] : node_div[i];
  }
  const int k_nn = std::clamp(detail::json_int(req, "k_nearest", 4), 1, static_cast<int>(n - 1));
  const double idw_p = detail::json_double(req, "idw_power", 1.0);
  const auto gis = ploke::multilayer::analyze_spatial_gis_field(units, k_nn, idw_p, sym_adj);

  // Per-node curl exposure (mean |non-gradient flow| incident on node).
  std::vector<double> node_curl_density(n, 0.0);
  std::vector<int> node_deg(n, 0);
  for (std::size_t e = 0; e < m; ++e) {
    const double ng = std::fabs(crep.non_gradient_component[e]);
    const std::size_t u = static_cast<std::size_t>(ccfg.edges[e].from);
    const std::size_t v = static_cast<std::size_t>(ccfg.edges[e].to);
    node_curl_density[u] += ng;
    node_curl_density[v] += ng;
    ++node_deg[u];
    ++node_deg[v];
  }
  for (std::size_t i = 0; i < n; ++i) {
    if (node_deg[i] > 0) node_curl_density[i] /= static_cast<double>(node_deg[i]);
  }

  Json node_arr = Json::array();
  for (std::size_t i = 0; i < n; ++i) {
    Json nj = Json::object();
    nj.set("index", Json(static_cast<double>(i)));
    nj.set("name", Json(nodes[i].name));
    nj.set("sdg_region", Json(nodes[i].sdg_region));
    nj.set("lat_deg", detail::finite_num(nodes[i].lat_deg));
    nj.set("lon_deg", detail::finite_num(nodes[i].lon_deg));
    nj.set("hodge_potential", detail::finite_num(crep.scalar_potential[i]));
    nj.set("net_divergence", detail::finite_num(node_div[i]));
    nj.set("curl_density", detail::finite_num(node_curl_density[i]));
    nj.set("getis_ord_gi_star_z", detail::finite_num(gis.getis_ord_gi_star_z[i]));
    nj.set("local_moran_i", detail::finite_num(gis.local_moran_i[i]));
    node_arr.push(std::move(nj));
  }

  Json corr_arr = Json::array();
  for (std::size_t e = 0; e < m; ++e) {
    Json cj = Json::object();
    cj.set("from", Json(static_cast<double>(ccfg.edges[e].from)));
    cj.set("to", Json(static_cast<double>(ccfg.edges[e].to)));
    cj.set("flow_value", detail::finite_num(ccfg.edges[e].weight));
    cj.set("gradient_flow", detail::finite_num(crep.gradient_component[e]));
    cj.set("solenoidal_flow", detail::finite_num(crep.non_gradient_component[e]));
    cj.set("geodesic_km", detail::finite_num(corridor_km[e]));
    corr_arr.push(std::move(cj));
  }

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("n_nodes", Json(static_cast<double>(n)));
  out.set("n_corridors", Json(static_cast<double>(m)));
  out.set("divergence_conservation_sum", detail::finite_num(div_sum));
  out.set("non_conservative_fraction", detail::finite_num(crep.non_conservative_fraction));
  out.set("orthogonality_residual", detail::finite_num(crep.orthogonality_residual));
  out.set("mean_geodesic_flow_km", detail::finite_num(mean_flow_km));
  out.set("corridor_crossing_count", Json(static_cast<double>(crossing_count)));
  out.set("corridor_braid_crossing_density", detail::finite_num(crossing_density));
  out.set("morans_i", detail::finite_num(gis.morans_i));
  out.set("morans_i_z", detail::finite_num(gis.morans_i_z));
  out.set("morans_i_p_two_sided", detail::finite_num(gis.morans_i_p_two_sided));
  out.set("spatial_relational_divergence", detail::finite_num(gis.spatial_relational_divergence));
  out.set("node_summaries", std::move(node_arr));
  out.set("corridor_summaries", std::move(corr_arr));
  if (!region_labels.empty()) {
    out.set("unsd_eight_region_audit", detail::audit_unsd_eight_regions(region_labels));
  }
  out.set("firewall", detail::firewall_audit_to_json(fw));
  return out;
}

// ============================================================================
// 10. Operation 8: audit_circulation_firewall
// ============================================================================

inline Json op_audit_circulation_firewall(const Json& req) {
  std::vector<std::string> attrs;
  if (req.has("attributes") && req["attributes"].is_array()) {
    attrs = detail::parse_string_vec(req["attributes"], "attributes");
  }
  std::vector<std::string> sdg_regions;
  if (req.has("sdg_regions") && req["sdg_regions"].is_array()) {
    sdg_regions = detail::parse_string_vec(req["sdg_regions"], "sdg_regions");
  }

  const bool full_suite = detail::json_bool(req, "full_suite", false);
  if (full_suite) {
    using M = CirculationPurposeMode;
    constexpr std::array<M, 8> kAllModes = {
        M::GlobalPublicGoodsDiagnostic,
        M::MultipolarResilienceAudit,
        M::EcologicalCareBalanceAccounting,
        M::PreventiveCorridorStabilization,
        M::CoerciveSanctionsWeaponization,
        M::PredatoryCapitalFlightEngineering,
        M::PunitiveSovereignRedlining,
        M::ExtractiveArbitrageTargeting};
    Json verdicts = Json::array();
    std::size_t n_admitted = 0;
    std::size_t n_refused = 0;
    for (M m : kAllModes) {
      const auto fa = detail::evaluate_full_firewall(m, attrs);
      if (fa.admitted) ++n_admitted;
      else ++n_refused;
      verdicts.push(detail::firewall_audit_to_json(fa));
    }
    Json out = Json::object();
    out.set("ok", Json(true));
    out.set("compile_time_guard_verified", Json(true));
    out.set("n_admitted", Json(static_cast<double>(n_admitted)));
    out.set("n_refused", Json(static_cast<double>(n_refused)));
    out.set("verdicts", std::move(verdicts));
    if (!sdg_regions.empty()) {
      out.set("unsd_eight_region_audit", detail::audit_unsd_eight_regions(sdg_regions));
    }
    return out;
  }

  const std::string pm_str =
      detail::json_string(req, "purpose_mode", "GlobalPublicGoodsDiagnostic");
  const auto pm_opt = detail::parse_purpose_mode(pm_str);
  if (!pm_opt) {
    Json out = Json::object();
    out.set("ok", Json(false));
    out.set("admitted", Json(false));
    out.set("care_ethics_guardrail_passed", Json(false));
    out.set("compile_time_guard_verified", Json(true));
    out.set("firewall_verdict", Json("RejectedProhibitedUse"));
    out.set("code", Json("REFUSED_UNKNOWN_PURPOSE"));
    out.set("purpose_mode", Json(pm_str));
    out.set("neutrality_citation",
            Json("Wanhong Huang Declaration of Permanent Political Neutrality Sections 3.5 and 3.6"));
    out.set("reason",
            Json("Refused under Sections 3.5 and 3.6: unrecognized circulation purpose mode."));
    out.set("prohibited_attributes", Json::array());
    return out;
  }

  const auto fa = detail::evaluate_full_firewall(*pm_opt, attrs);
  Json out = detail::firewall_audit_to_json(fa);
  out.set("ok", Json(fa.admitted));
  if (!sdg_regions.empty()) {
    out.set("unsd_eight_region_audit", detail::audit_unsd_eight_regions(sdg_regions));
  }
  return out;
}

// ============================================================================
// 11. Unified JSON Request Dispatcher
// ============================================================================

inline Json answer(const Json& req) {
  if (!req.is_object()) {
    throw std::invalid_argument("science::value_circulation: request must be a JSON object");
  }
  const std::string op = detail::json_string(req, "op", "");
  if (op.empty()) {
    throw std::invalid_argument("science::value_circulation: missing string 'op'");
  }
  if (op == "decompose_circulation_graph") {
    return op_decompose_circulation_graph(req);
  }
  if (op == "renormalize_circulation_scales") {
    return op_renormalize_circulation_scales(req);
  }
  if (op == "evolve_manifold_value_flow") {
    return op_evolve_manifold_value_flow(req);
  }
  if (op == "encode_open_quantum_phase") {
    return op_encode_open_quantum_phase(req);
  }
  if (op == "analyze_value_braids_and_topology") {
    return op_analyze_value_braids_and_topology(req);
  }
  if (op == "detect_circulation_phase_transitions") {
    return op_detect_circulation_phase_transitions(req);
  }
  if (op == "compute_gis_corridor_field_summary") {
    return op_compute_gis_corridor_field_summary(req);
  }
  if (op == "audit_circulation_firewall") {
    return op_audit_circulation_firewall(req);
  }
  throw std::invalid_argument("science::value_circulation: unknown operation '" + op + "'");
}

}  // namespace science::value_circulation
