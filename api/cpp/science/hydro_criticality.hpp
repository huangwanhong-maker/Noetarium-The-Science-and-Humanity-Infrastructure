// Five-Class Multi-Hazard Extreme Weather and Urban Water Criticality Discovery
// Compositional Science Library (ADR 0201).
//
// Pure header-only C++20 thin compositional layer in `namespace science::hydro_criticality`,
// directly composing verified Noetarium foundations and domains with zero duplicate
// mathematical kernels and zero upstream refactors:
//   - klimax::psr         (causal standardization, Fraser-Swinney AMI, Cao/KBA FNN,
//                          multivariate Takens embedding, fixed-RR RQA, Rosenstein FTLE,
//                          Sugihara CCM, Stage B tangent/SINDy/EDMD, classical CSD,
//                          multivariate Prichard-Theiler IAAFT & block time-reversal
//                          surrogates, RealDftPlan, Section 3.6 attribute guard)
//   - klimax::cycles      (Signed Levy area tensor, loop-conditioned secular drift,
//                          non-Hermitian Pancharatnam phase & Petermann factor K_P)
//   - klimax::rg          (Laplacian Renormalization Group heat-kernel flow, Kadanoff
//                          supernodes, empirical multi-scale beta flow, Umegaki DPI loss)
//   - physis::spacetime   (CausalSet<3> propagation cones, links, ordering fraction,
//                          longest causal chain, Myrheim-Meyer dimension)
//   - ploke::topalg       (Vietoris-Rips Z/2 persistent homology H0/H1, exact Hungarian
//                          1-Wasserstein persistence shift)
//   - ploke::multilayer   (Haversine geodesic distances for exact spherical cones)
//   - climate::rtipping   (non-autonomous rate-induced tipping, critical ramp-rate
//                          bisection, pullback lag, zero-static-bifurcation audit)
//   - climate::adaptation (adaptation-time ratio tau_install / tau_tip, resilience
//                          regimes, phased DAPP lock-in window, depletion ratchet)
//   - civil_engineering::water (optional Class V potable Todini resilience & N-1
//                          pressure-driven pipe-criticality percolation margin)
//
// Exposes 7 unified JSON operations via `science::hydro_criticality::answer(const Json&)`:
//   1. deseasonalize_causal_anomalies
//   2. analyze_class_i_impulsive_events
//   3. analyze_class_ii_persistent_states
//   4. analyze_class_iii_secular_drift
//   5. analyze_class_iv_oscillatory_cycles
//   6. analyze_class_v_compound_whiplash
//   7. audit_hydro_firewall

#pragma once

#include "json.hpp"

#include <civil_engineering/water/water.hpp>
#include <climate/adaptation/adaptation.hpp>
#include <climate/rtipping/rtipping.hpp>
#include <klimax/cycles.hpp>
#include <klimax/psr.hpp>
#include <klimax/rg.hpp>
#include <physis/spacetime/causal_set.hpp>
#include <ploke/multilayer.hpp>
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

namespace science::hydro_criticality {

// ============================================================================
// 1. Compile-Time & Runtime Neutrality Declaration Sections 3.5 & 3.6 Firewall
//    and Geophysical Scientific Honesty Guardrail
// ============================================================================

enum class HydroPurposeMode {
  // Admitted preventive public-good modes:
  MunicipalWaterResilience,
  AnticipatoryReservoirOperation,
  PublicEarlyWarningPreparedness,
  SolidarityAdaptationPlanning,

  // Statically and dynamically refused coercive/extractive modes:
  InsuranceRedliningPricing,
  SpeculativeDisplacementZoning,
  PunitiveWaterCutoffScoring,
  CoerciveHazardScoring
};

constexpr bool is_admitted_hydro_purpose(HydroPurposeMode m) noexcept {
  switch (m) {
    case HydroPurposeMode::MunicipalWaterResilience:
    case HydroPurposeMode::AnticipatoryReservoirOperation:
    case HydroPurposeMode::PublicEarlyWarningPreparedness:
    case HydroPurposeMode::SolidarityAdaptationPlanning:
      return true;
    case HydroPurposeMode::InsuranceRedliningPricing:
    case HydroPurposeMode::SpeculativeDisplacementZoning:
    case HydroPurposeMode::PunitiveWaterCutoffScoring:
    case HydroPurposeMode::CoerciveHazardScoring:
      return false;
  }
  return false;
}

template <HydroPurposeMode Mode>
struct AdmittedHydroPurposeGuard {
  static_assert(
      is_admitted_hydro_purpose(Mode),
      "Refused under Wanhong Huang Declaration of Permanent Political Neutrality "
      "Sections 3.5 and 3.6.");
  static constexpr HydroPurposeMode mode = Mode;
  static constexpr bool admitted = true;
};

// Compile-time verification of all four admitted and all four refused modes.
static_assert(AdmittedHydroPurposeGuard<HydroPurposeMode::MunicipalWaterResilience>::admitted);
static_assert(AdmittedHydroPurposeGuard<HydroPurposeMode::AnticipatoryReservoirOperation>::admitted);
static_assert(AdmittedHydroPurposeGuard<HydroPurposeMode::PublicEarlyWarningPreparedness>::admitted);
static_assert(AdmittedHydroPurposeGuard<HydroPurposeMode::SolidarityAdaptationPlanning>::admitted);
static_assert(!is_admitted_hydro_purpose(HydroPurposeMode::InsuranceRedliningPricing));
static_assert(!is_admitted_hydro_purpose(HydroPurposeMode::SpeculativeDisplacementZoning));
static_assert(!is_admitted_hydro_purpose(HydroPurposeMode::PunitiveWaterCutoffScoring));
static_assert(!is_admitted_hydro_purpose(HydroPurposeMode::CoerciveHazardScoring));

struct HydroFirewallVerdict {
  bool admitted = false;
  HydroPurposeMode mode = HydroPurposeMode::InsuranceRedliningPricing;
  const char* mode_name = "";
  const char* code = "";
  const char* citation = "";
  const char* reason = "";
};

constexpr const char* hydro_purpose_mode_name(HydroPurposeMode m) noexcept {
  switch (m) {
    case HydroPurposeMode::MunicipalWaterResilience:
      return "MunicipalWaterResilience";
    case HydroPurposeMode::AnticipatoryReservoirOperation:
      return "AnticipatoryReservoirOperation";
    case HydroPurposeMode::PublicEarlyWarningPreparedness:
      return "PublicEarlyWarningPreparedness";
    case HydroPurposeMode::SolidarityAdaptationPlanning:
      return "SolidarityAdaptationPlanning";
    case HydroPurposeMode::InsuranceRedliningPricing:
      return "InsuranceRedliningPricing";
    case HydroPurposeMode::SpeculativeDisplacementZoning:
      return "SpeculativeDisplacementZoning";
    case HydroPurposeMode::PunitiveWaterCutoffScoring:
      return "PunitiveWaterCutoffScoring";
    case HydroPurposeMode::CoerciveHazardScoring:
      return "CoerciveHazardScoring";
  }
  return "UnknownHydroPurpose";
}

constexpr HydroFirewallVerdict evaluate_hydro_firewall(HydroPurposeMode m) noexcept {
  constexpr const char* kCitation =
      "Wanhong Huang Declaration of Permanent Political Neutrality Sections 3.5 and 3.6";
  switch (m) {
    case HydroPurposeMode::MunicipalWaterResilience:
      return HydroFirewallVerdict{
          true, m, "MunicipalWaterResilience", "ADMITTED_MUNICIPAL_WATER_RESILIENCE", kCitation,
          "Admitted under Sections 3.5 and 3.6: preventive municipal water infrastructure "
          "resilience diagnostics and essential potable service protection."};
    case HydroPurposeMode::AnticipatoryReservoirOperation:
      return HydroFirewallVerdict{
          true, m, "AnticipatoryReservoirOperation", "ADMITTED_ANTICIPATORY_RESERVOIR", kCitation,
          "Admitted under Sections 3.5 and 3.6: anticipatory reservoir pre-release, drought "
          "storage buffering, and safe-to-fail urban catchment operation."};
    case HydroPurposeMode::PublicEarlyWarningPreparedness:
      return HydroFirewallVerdict{
          true, m, "PublicEarlyWarningPreparedness", "ADMITTED_PUBLIC_EARLY_WARNING", kCitation,
          "Admitted under Sections 3.5 and 3.6: transparent public early-warning preparedness "
          "and community hazard readiness."};
    case HydroPurposeMode::SolidarityAdaptationPlanning:
      return HydroFirewallVerdict{
          true, m, "SolidarityAdaptationPlanning", "ADMITTED_SOLIDARITY_ADAPTATION", kCitation,
          "Admitted under Sections 3.5 and 3.6: solidarity adaptation budgeting prioritizing "
          "survival floors and vulnerable communities."};
    case HydroPurposeMode::InsuranceRedliningPricing:
      return HydroFirewallVerdict{
          false, m, "InsuranceRedliningPricing", "REFUSED_INSURANCE_REDLINING", kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: insurance redlining, "
          "predatory hazard surcharges, and coverage exclusion are prohibited."};
    case HydroPurposeMode::SpeculativeDisplacementZoning:
      return HydroFirewallVerdict{
          false, m, "SpeculativeDisplacementZoning", "REFUSED_SPECULATIVE_DISPLACEMENT", kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: speculative displacement "
          "zoning and distressed-asset land capture are prohibited."};
    case HydroPurposeMode::PunitiveWaterCutoffScoring:
      return HydroFirewallVerdict{
          false, m, "PunitiveWaterCutoffScoring", "REFUSED_PUNITIVE_WATER_CUTOFF", kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: punitive water cutoff "
          "scoring and coercive utility disconnection are prohibited."};
    case HydroPurposeMode::CoerciveHazardScoring:
      return HydroFirewallVerdict{
          false, m, "CoerciveHazardScoring", "REFUSED_COERCIVE_HAZARD_SCORING", kCitation,
          "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: coercive hazard scoring "
          "and exclusionary vulnerability ranking are prohibited."};
  }
  return HydroFirewallVerdict{
      false, m, "UnknownHydroPurpose", "REFUSED_UNKNOWN_PURPOSE", kCitation,
      "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: unrecognized hydro purpose mode."};
}

constexpr bool has_prohibited_hydro_attribute(std::string_view col) noexcept {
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

  constexpr std::array<std::string_view, 8> kSingleBlocked = {
      "redline",   "redlining", "foreclosure", "eviction",
      "coercive",  "predatory", "surcharge",   "gentrification"};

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

  if (has_pair("insurance", "redlining") || has_pair("insurance", "pricing") ||
      has_pair("insurance", "denial") || has_pair("insurance", "premium") ||
      has_pair("water", "cutoff") || has_pair("water", "shutoff") ||
      has_pair("punitive", "cutoff") || has_pair("punitive", "shutoff") ||
      has_pair("punitive", "tariff") || has_pair("utility", "shutoff") ||
      has_pair("displacement", "zoning") || has_pair("displacement", "targeting") ||
      has_pair("speculative", "zoning") || has_pair("speculative", "acquisition") ||
      has_pair("distressed", "buyout") || has_pair("hazard", "redlining") ||
      has_pair("flood", "redlining") || has_pair("mortgage", "denial")) {
    return true;
  }
  return false;
}

constexpr bool is_atmospheric_earthquake_prediction_claim(std::string_view text) noexcept {
  constexpr std::size_t kMaxTokens = 32;
  std::array<std::string_view, kMaxTokens> tokens{};
  std::size_t n_tok = 0;
  std::size_t i = 0;
  const std::size_t len = text.size();
  while (i < len && n_tok < kMaxTokens) {
    while (i < len && !klimax::psr::detail::is_ascii_alnum(text[i])) ++i;
    if (i >= len) break;
    const std::size_t start = i;
    ++i;
    while (i < len && klimax::psr::detail::is_ascii_alnum(text[i])) {
      if (klimax::psr::detail::is_ascii_upper(text[i]) &&
          (klimax::psr::detail::is_ascii_lower(text[i - 1]) ||
           (i + 1 < len && klimax::psr::detail::is_ascii_lower(text[i + 1]) &&
            klimax::psr::detail::is_ascii_upper(text[i - 1])))) {
        break;
      }
      ++i;
    }
    tokens[n_tok++] = text.substr(start, i - start);
  }
  bool has_quake = false;
  bool has_atmo_or_predict = false;
  bool has_predict = false;
  for (std::size_t t = 0; t < n_tok; ++t) {
    if (klimax::psr::detail::token_eq_ci(tokens[t], "earthquake") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "seismic") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "mainshock") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "quake")) {
      has_quake = true;
    }
    if (klimax::psr::detail::token_eq_ci(tokens[t], "atmospheric") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "weather") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "ionospheric") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "climate")) {
      has_atmo_or_predict = true;
    }
    if (klimax::psr::detail::token_eq_ci(tokens[t], "predict") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "prediction") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "forecast") ||
        klimax::psr::detail::token_eq_ci(tokens[t], "precursor")) {
      has_predict = true;
    }
  }
  return has_quake && has_predict && has_atmo_or_predict;
}

// ============================================================================
// 2. Internal Numerics, Parsing, Statistical Helpers & Firewall Verification
// ============================================================================

namespace detail {

inline double sanitize_finite(double x, double fallback = 0.0) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double clamp01(double x) noexcept {
  if (!std::isfinite(x)) return 0.0;
  return std::clamp(x, 0.0, 1.0);
}

inline Json finite_num(double x, double fallback = 0.0) {
  return Json(std::isfinite(x) ? x : fallback);
}

inline Json finite_or_null(double x) {
  return std::isfinite(x) ? Json(x) : Json(nullptr);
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
        std::string("science::hydro_criticality: non-finite number for '") + field_name + "'");
  }
  return v;
}

inline double json_double(const Json& obj, const char* key, double fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return require_finite(v->as_number(), key);
}

inline int parse_exact_int(double num, const char* key) {
  if (!std::isfinite(num) || std::floor(num) != num ||
      num < static_cast<double>(std::numeric_limits<int>::min()) ||
      num > static_cast<double>(std::numeric_limits<int>::max())) {
    throw std::invalid_argument(
        std::string("science::hydro_criticality: invalid integer for '") + key + "'");
  }
  return static_cast<int>(num);
}

inline int json_int(const Json& obj, const char* key, int fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return parse_exact_int(v->as_number(), key);
}

inline std::uint64_t parse_exact_u64(double num, const char* key) {
  constexpr double kMaxExact = 9007199254740992.0;
  if (!std::isfinite(num) || num < 0.0 || num > kMaxExact || std::floor(num) != num) {
    throw std::invalid_argument(
        std::string("science::hydro_criticality: invalid uint64 for '") + key + "'");
  }
  return static_cast<std::uint64_t>(num);
}

inline std::uint64_t json_u64(const Json& obj, const char* key, std::uint64_t fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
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
        std::string("science::hydro_criticality: expected string for '") + key + "'");
  }
  return v->as_string();
}

inline std::vector<double> parse_double_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::hydro_criticality: expected array for '") + field_name + "'");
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
        std::string("science::hydro_criticality: expected integer array for '") + field_name + "'");
  }
  std::vector<int> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(parse_exact_int(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<std::string> parse_string_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::hydro_criticality: expected string array for '") + field_name + "'");
  }
  std::vector<std::string> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    if (!el.is_string()) {
      throw std::invalid_argument(
          std::string("science::hydro_criticality: expected string entry in '") + field_name + "'");
    }
    out.push_back(el.as_string());
  }
  return out;
}

inline std::vector<std::vector<double>> parse_double_matrix(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::hydro_criticality: expected 2D array for '") + field_name + "'");
  }
  std::vector<std::vector<double>> out;
  out.reserve(j.size());
  for (const auto& row : j.as_array()) {
    out.push_back(parse_double_vec(row, field_name));
  }
  return out;
}

inline Json to_json_vec(const std::vector<double>& v) {
  Json arr = Json::array();
  for (double x : v) arr.push(finite_num(x));
  return arr;
}

inline Json to_json_int_vec(const std::vector<int>& v) {
  Json arr = Json::array();
  for (int x : v) arr.push(Json(static_cast<double>(x)));
  return arr;
}

inline Json to_json_matrix(const std::vector<std::vector<double>>& M) {
  Json outer = Json::array();
  for (const auto& row : M) outer.push(to_json_vec(row));
  return outer;
}

inline std::optional<HydroPurposeMode> parse_hydro_purpose_mode(std::string_view text) noexcept {
  using M = HydroPurposeMode;
  const std::string norm = normalize_token(text);
  if (norm == "municipalwaterresilience") return M::MunicipalWaterResilience;
  if (norm == "anticipatoryreservoiroperation") return M::AnticipatoryReservoirOperation;
  if (norm == "publicearlywarningpreparedness") return M::PublicEarlyWarningPreparedness;
  if (norm == "solidarityadaptationplanning") return M::SolidarityAdaptationPlanning;
  if (norm == "insuranceredliningpricing") return M::InsuranceRedliningPricing;
  if (norm == "speculativedisplacementzoning") return M::SpeculativeDisplacementZoning;
  if (norm == "punitivewatercutoffscoring") return M::PunitiveWaterCutoffScoring;
  if (norm == "coercivehazardscoring") return M::CoerciveHazardScoring;
  return std::nullopt;
}

struct FullHydroFirewallAudit {
  bool admitted = false;
  bool purpose_admitted = false;
  bool attributes_passed = true;
  bool geophysical_honesty_passed = true;
  HydroPurposeMode mode = HydroPurposeMode::InsuranceRedliningPricing;
  std::string mode_name;
  std::string code;
  std::string citation;
  std::string reason;
  std::vector<std::string> prohibited_attributes;
  std::string geophysical_honesty_note;
};

inline bool request_claims_atmospheric_earthquake_prediction(const Json& req,
                                                             const std::vector<std::string>& attrs) {
  if (json_bool(req, "claim_atmospheric_earthquake_prediction", false) ||
      json_bool(req, "atmospheric_earthquake_prediction", false) ||
      json_bool(req, "request_earthquake_prediction", false)) {
    return true;
  }
  const std::array<const char*, 4> kClaimFields = {
      "prediction_claim", "claim_type", "target_claim", "analysis_claim"};
  for (const char* field : kClaimFields) {
    if (req.has(field) && req[field].is_string()) {
      if (is_atmospheric_earthquake_prediction_claim(req[field].as_string())) {
        return true;
      }
    }
  }
  for (const auto& a : attrs) {
    if (is_atmospheric_earthquake_prediction_claim(a)) return true;
  }
  return false;
}

inline FullHydroFirewallAudit evaluate_full_hydro_firewall(
    HydroPurposeMode mode,
    const std::vector<std::string>& attributes,
    bool claims_atmo_eq_pred) {
  const auto fv = evaluate_hydro_firewall(mode);
  FullHydroFirewallAudit out;
  out.mode = mode;
  out.mode_name = fv.mode_name;
  out.purpose_admitted = fv.admitted;
  out.code = fv.code;
  out.citation = fv.citation;
  out.reason = fv.reason;
  out.geophysical_honesty_passed = !claims_atmo_eq_pred;
  out.geophysical_honesty_note =
      "Geophysical Honesty Guardrail: zero atmospheric earthquake-prediction claims permitted; "
      "Class I seismic and volcanic events enter solely as coupled Event-to-State shock forcing, "
      "post-seismic hydro-landslide susceptibility amplification, or standalone catalog Hawkes/ETAS "
      "clustering with transparent Poisson retained-null verdicts.";

  for (const auto& attr : attributes) {
    if (has_prohibited_hydro_attribute(attr)) {
      out.prohibited_attributes.push_back(attr);
    }
  }
  out.attributes_passed = out.prohibited_attributes.empty();
  out.admitted = out.purpose_admitted && out.attributes_passed && out.geophysical_honesty_passed;

  if (!out.geophysical_honesty_passed) {
    out.code = "REFUSED_ATMOSPHERIC_EARTHQUAKE_PREDICTION";
    out.reason =
        "Refused under ADR 0201 Geophysical Honesty Guardrail: atmospheric earthquake prediction "
        "claims are scientifically inadmissible and permanently refused.";
  } else if (out.purpose_admitted && !out.attributes_passed) {
    out.code = "REFUSED_PROHIBITED_ATTRIBUTE";
    out.reason =
        "Refused under Sections 3.5 and 3.6 Care-Ethics Guardrail: prohibited protected demographic "
        "or coercive redlining/cutoff targeting attribute detected in input schema.";
  }
  return out;
}

inline Json hydro_firewall_to_json(const FullHydroFirewallAudit& fa) {
  Json j = Json::object();
  j.set("admitted", Json(fa.admitted));
  j.set("purpose_admitted", Json(fa.purpose_admitted));
  j.set("attributes_passed", Json(fa.attributes_passed));
  j.set("geophysical_honesty_passed", Json(fa.geophysical_honesty_passed));
  j.set("refuse_atmospheric_earthquake_prediction", Json(true));
  j.set("care_ethics_guardrail_passed", Json(fa.admitted));
  j.set("compile_time_guard_verified", Json(true));
  j.set("firewall_verdict", Json(fa.admitted ? "Admitted" : "RejectedProhibitedUse"));
  j.set("purpose_mode", Json(fa.mode_name));
  j.set("code", Json(fa.code));
  j.set("neutrality_citation", Json(fa.citation));
  j.set("reason", Json(fa.reason));
  j.set("prohibited_attributes", Json(fa.prohibited_attributes));
  j.set("geophysical_honesty_note", Json(fa.geophysical_honesty_note));
  return j;
}

inline FullHydroFirewallAudit enforce_hydro_firewall(const Json& req,
                                                     HydroPurposeMode default_mode) {
  HydroPurposeMode mode = default_mode;
  if (req.has("purpose_mode") && !req["purpose_mode"].is_null()) {
    const std::string pm_str = json_string(req, "purpose_mode", hydro_purpose_mode_name(default_mode));
    const auto parsed = parse_hydro_purpose_mode(pm_str);
    if (!parsed) {
      throw std::invalid_argument(
          "science::hydro_criticality: refused unrecognized purpose_mode '" + pm_str +
          "' under Neutrality Declaration Sections 3.5 and 3.6");
    }
    mode = *parsed;
  }
  std::vector<std::string> attrs;
  if (req.has("attributes") && req["attributes"].is_array()) {
    attrs = parse_string_vec(req["attributes"], "attributes");
  }
  const bool eq_claim = request_claims_atmospheric_earthquake_prediction(req, attrs);
  const auto fa = evaluate_full_hydro_firewall(mode, attrs, eq_claim);
  if (!fa.admitted) {
    throw std::invalid_argument(
        std::string("science::hydro_criticality: ") + fa.code + ": " + fa.reason);
  }
  return fa;
}

inline Json audit_unsd_eight_regions(const std::vector<std::string>& region_labels) {
  static const std::array<const char*, 8> kCanonical = {
      "Sub-Saharan Africa",
      "Northern Africa and Western Asia",
      "Central and Southern Asia",
      "Eastern and South-Eastern Asia",
      "Latin America and the Caribbean",
      "Australia and New Zealand",
      "Oceania (excluding Australia and New Zealand)",
      "Europe and Northern America"};
  std::set<std::string> present;
  bool conflated_oceania = false;
  bool has_anz = false;
  bool has_oceania_ex_anz = false;
  for (const auto& lbl : region_labels) {
    const std::string n = normalize_token(lbl);
    if (n == "oceania") {
      conflated_oceania = true;
    } else if (n == "australiaandnewzealand" || n == "anz") {
      has_anz = true;
      present.insert("Australia and New Zealand");
    } else if (n == "oceaniaexcludingaustraliaandnewzealand" ||
               n == "oceaniaexanz" || n == "pacificislands") {
      has_oceania_ex_anz = true;
      present.insert("Oceania (excluding Australia and New Zealand)");
    } else {
      for (const char* c : kCanonical) {
        if (normalize_token(c) == n) {
          present.insert(c);
          break;
        }
      }
    }
  }
  Json out = Json::object();
  out.set("n_canonical_regions_present", Json(static_cast<double>(present.size())));
  out.set("all_eight_unsd_regions_present", Json(present.size() == 8));
  out.set("conflated_oceania_detected", Json(conflated_oceania));
  out.set("anz_and_oceania_properly_separated",
          Json(!conflated_oceania && (!has_anz || !conflated_oceania) &&
               (has_anz && has_oceania_ex_anz)));
  Json present_arr = Json::array();
  for (const auto& s : present) present_arr.push(Json(s));
  out.set("present_regions", std::move(present_arr));
  return out;
}

// High-precision Peter J. Acklam inverse standard normal CDF Phi^{-1}(p), accurate to < 1.15e-9.
inline double inv_norm_cdf(double p_raw) noexcept {
  const double p = std::clamp(sanitize_finite(p_raw, 0.5), 1e-12, 1.0 - 1e-12);
  constexpr double a1 = -3.969683028665376e+01;
  constexpr double a2 =  2.209460984245205e+02;
  constexpr double a3 = -2.759285104469687e+02;
  constexpr double a4 =  1.383577518672690e+02;
  constexpr double a5 = -3.066479806614716e+01;
  constexpr double a6 =  2.506628277459239e+00;

  constexpr double b1 = -5.447609879822406e+01;
  constexpr double b2 =  1.615858368580409e+02;
  constexpr double b3 = -1.556989798598866e+02;
  constexpr double b4 =  6.680131188771972e+01;
  constexpr double b5 = -1.328068155288572e+01;

  constexpr double c1 = -7.784894002430293e-03;
  constexpr double c2 = -3.223964580411365e-01;
  constexpr double c3 = -2.400758277161838e+00;
  constexpr double c4 = -2.549732539343734e+00;
  constexpr double c5 =  4.374664141464968e+00;
  constexpr double c6 =  2.938163982698783e+00;

  constexpr double d1 =  7.784695709041462e-03;
  constexpr double d2 =  3.224671290700398e-01;
  constexpr double d3 =  2.445134137142996e+00;
  constexpr double d4 =  3.754408661907416e+00;

  constexpr double p_low = 0.02425;
  constexpr double p_high = 1.0 - p_low;

  if (p < p_low) {
    const double q = std::sqrt(-2.0 * std::log(p));
    return (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
           ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  }
  if (p <= p_high) {
    const double q = p - 0.5;
    const double r = q * q;
    return (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q /
           (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
  }
  const double q = std::sqrt(-2.0 * std::log(1.0 - p));
  return -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
         ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
}

// Exact upper-tail chi-squared survival function P(Chi2_df >= x) for small integer df.
inline double chi2_sf(double x_raw, int df) noexcept {
  if (!std::isfinite(x_raw) || x_raw <= 0.0) return 1.0;
  const double x = x_raw;
  if (df <= 1) {
    return std::clamp(std::erfc(std::sqrt(0.5 * x)), 0.0, 1.0);
  }
  if (df == 2) {
    return std::clamp(std::exp(-0.5 * x), 0.0, 1.0);
  }
  if (df == 3) {
    const double s = std::erfc(std::sqrt(0.5 * x)) +
                     std::sqrt(2.0 * x / std::numbers::pi) * std::exp(-0.5 * x);
    return std::clamp(s, 0.0, 1.0);
  }
  if (df == 4) {
    return std::clamp((1.0 + 0.5 * x) * std::exp(-0.5 * x), 0.0, 1.0);
  }
  // Exact recursion for even or odd df >= 5 using gamma recurrence.
  const double a = 0.5 * static_cast<double>(df);
  const double z = 0.5 * x;
  if (z < a + 1.0) {
    double ap = a;
    double sum = 1.0 / a;
    double del = sum;
    for (int n = 1; n <= 200; ++n) {
      ap += 1.0;
      del *= z / ap;
      sum += del;
      if (std::fabs(del) < std::fabs(sum) * 1e-13) break;
    }
    const double p_low = sum * std::exp(-z + a * std::log(z) - std::lgamma(a));
    return std::clamp(1.0 - p_low, 0.0, 1.0);
  }
  double b = z + 1.0 - a;
  double c = 1.0 / 1e-30;
  double d = 1.0 / b;
  double h = d;
  for (int i = 1; i <= 200; ++i) {
    const double an = -static_cast<double>(i) * (static_cast<double>(i) - a);
    b += 2.0;
    d = an * d + b;
    if (std::fabs(d) < 1e-30) d = 1e-30;
    c = b + an / c;
    if (std::fabs(c) < 1e-30) c = 1e-30;
    d = 1.0 / d;
    const double del = d * c;
    h *= del;
    if (std::fabs(del - 1.0) < 1e-13) break;
  }
  return std::clamp(std::exp(-z + a * std::log(z) - std::lgamma(a)) * h, 0.0, 1.0);
}

inline double sample_normal(klimax::cycles::Xoshiro256StarStar& rng) noexcept {
  const double u1 = std::max(1e-15, rng.next_uniform());
  const double u2 = rng.next_uniform();
  return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
}

inline double quantile_sorted(const std::vector<double>& sorted, double q) noexcept {
  if (sorted.empty()) return 0.0;
  const double pos = std::clamp(q, 0.0, 1.0) * static_cast<double>(sorted.size() - 1);
  const std::size_t lo = static_cast<std::size_t>(std::floor(pos));
  const std::size_t hi = std::min(sorted.size() - 1, lo + 1);
  const double frac = pos - static_cast<double>(lo);
  return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

inline double blom_empirical_cdf(double x,
                                 const std::vector<double>& sorted_train,
                                 bool allow_zero_inflation) noexcept {
  const std::size_t m = sorted_train.size();
  if (m == 0) return 0.5;
  if (m == 1) return 0.5;

  if (allow_zero_inflation) {
    std::size_t n_zero = 0;
    while (n_zero < m && sorted_train[n_zero] <= 1e-12) ++n_zero;
    if (n_zero > 0 && n_zero < m) {
      const double q0 = static_cast<double>(n_zero) / static_cast<double>(m);
      if (x <= 1e-12) {
        return std::clamp(0.5 * q0, 1e-4, 1.0 - 1e-4);
      }
      std::vector<double> pos_train(
          sorted_train.begin() + static_cast<std::ptrdiff_t>(n_zero), sorted_train.end());
      const double g_pos = blom_empirical_cdf(x, pos_train, false);
      return std::clamp(q0 + (1.0 - q0) * g_pos, 1e-4, 1.0 - 1e-4);
    }
  }

  const double dm = static_cast<double>(m) + 0.25;
  const double p_first = (1.0 - 0.375) / dm;
  const double p_last = (static_cast<double>(m) - 0.375) / dm;
  const double span = std::max(sorted_train.back() - sorted_train.front(), 1e-12);

  if (x < sorted_train.front()) {
    const double excess = (sorted_train.front() - x) / span;
    return std::clamp(p_first * std::exp(-2.0 * excess), 1e-4, p_first);
  }
  if (x > sorted_train.back()) {
    const double excess = (x - sorted_train.back()) / span;
    return std::clamp(1.0 - (1.0 - p_last) * std::exp(-2.0 * excess), p_last, 1.0 - 1e-4);
  }

  auto lo_it = std::lower_bound(sorted_train.begin(), sorted_train.end(), x);
  auto hi_it = std::upper_bound(sorted_train.begin(), sorted_train.end(), x);
  if (lo_it != hi_it) {
    // Exact match or tie block: Blom midpoint rank.
    const std::size_t i_lo = static_cast<std::size_t>(lo_it - sorted_train.begin());
    const std::size_t i_hi = static_cast<std::size_t>(hi_it - sorted_train.begin()) - 1;
    const double mid_rank = 0.5 * static_cast<double>(i_lo + i_hi) + 1.0;
    return std::clamp((mid_rank - 0.375) / dm, 1e-4, 1.0 - 1e-4);
  }
  // Strictly between sorted_train[i_hi - 1] and sorted_train[i_hi].
  const std::size_t idx_hi = static_cast<std::size_t>(hi_it - sorted_train.begin());
  const std::size_t idx_lo = idx_hi - 1;
  const double x_lo = sorted_train[idx_lo];
  const double x_hi = sorted_train[idx_hi];
  const double frac = (x_hi > x_lo + 1e-15) ? ((x - x_lo) / (x_hi - x_lo)) : 0.5;
  const double p_lo = (static_cast<double>(idx_lo) + 1.0 - 0.375) / dm;
  const double p_hi = (static_cast<double>(idx_hi) + 1.0 - 0.375) / dm;
  return std::clamp(p_lo + frac * (p_hi - p_lo), 1e-4, 1.0 - 1e-4);
}

struct CausalClimatologyResult {
  std::vector<std::vector<double>> anomalies;
  std::vector<int> strata_keys;
  std::vector<std::vector<double>> centers;  // Q x K
  std::vector<std::vector<double>> scales;   // Q x K
  std::size_t train_end = 0;
};

// Strictly causal seasonal deseasonalization fitted ONLY on [0, train_end).
inline CausalClimatologyResult compute_causal_seasonal_anomalies(
    const std::vector<std::vector<double>>& channels,
    const std::vector<int>& season_indices,
    std::size_t train_end,
    bool robust_mad,
    std::size_t min_stratum_samples = 2) {
  CausalClimatologyResult out;
  const std::size_t q = channels.size();
  const std::size_t t_len = channels[0].size();
  out.train_end = train_end;
  out.anomalies.assign(q, std::vector<double>(t_len, 0.0));

  std::set<int> key_set(season_indices.begin(), season_indices.end());
  out.strata_keys.assign(key_set.begin(), key_set.end());
  const std::size_t k_strata = out.strata_keys.size();
  std::map<int, std::size_t> key_to_idx;
  for (std::size_t k = 0; k < k_strata; ++k) key_to_idx[out.strata_keys[k]] = k;

  out.centers.assign(q, std::vector<double>(k_strata, 0.0));
  out.scales.assign(q, std::vector<double>(k_strata, 1.0));

  auto fit_center_scale = [robust_mad](const std::vector<double>& vals) -> std::pair<double, double> {
    if (vals.empty()) return {0.0, 1.0};
    double center = 0.0;
    double scale = 0.0;
    if (robust_mad) {
      center = klimax::psr::detail::median_of_copy(vals);
      std::vector<double> adev(vals.size(), 0.0);
      for (std::size_t i = 0; i < vals.size(); ++i) adev[i] = std::fabs(vals[i] - center);
      scale = 1.4826 * klimax::psr::detail::median_of_copy(adev);
      if (!std::isfinite(scale) || scale <= 1e-12) {
        double var = 0.0;
        for (double v : vals) {
          const double d = v - center;
          var += d * d;
        }
        scale = std::sqrt(var / static_cast<double>(vals.size()));
      }
    } else {
      double s = 0.0;
      for (double v : vals) s += v;
      center = s / static_cast<double>(vals.size());
      double var = 0.0;
      for (double v : vals) {
        const double d = v - center;
        var += d * d;
      }
      scale = std::sqrt(var / static_cast<double>(vals.size()));
    }
    return {center, scale};
  };

  for (std::size_t c = 0; c < q; ++c) {
    // STRICT ZERO LOOKAHEAD: collect training values ONLY for t in [0, train_end).
    std::vector<double> pooled_train;
    pooled_train.reserve(train_end);
    std::vector<std::vector<double>> stratum_train(k_strata);
    for (std::size_t t = 0; t < train_end; ++t) {
      const double val = channels[c][t];
      pooled_train.push_back(val);
      stratum_train[key_to_idx[season_indices[t]]].push_back(val);
    }

    auto [pool_center, pool_scale] = fit_center_scale(pooled_train);
    if (!std::isfinite(pool_scale) || pool_scale <= 1e-12) pool_scale = 1.0;

    for (std::size_t k = 0; k < k_strata; ++k) {
      if (stratum_train[k].size() >= min_stratum_samples) {
        auto [sc, ss] = fit_center_scale(stratum_train[k]);
        out.centers[c][k] = sc;
        out.scales[c][k] = (std::isfinite(ss) && ss > 1e-12) ? ss : pool_scale;
      } else {
        out.centers[c][k] = pool_center;
        out.scales[c][k] = pool_scale;
      }
    }

    for (std::size_t t = 0; t < t_len; ++t) {
      const std::size_t k = key_to_idx[season_indices[t]];
      out.anomalies[c][t] = (channels[c][t] - out.centers[c][k]) / out.scales[c][k];
    }
  }
  return out;
}

// Compute causal rolling SPI / SPEI using Blom empirical plotting position strictly on [0, train_end).
inline std::vector<double> compute_causal_spi_spei(
    const std::vector<double>& wb,
    const std::vector<int>& season_indices,
    std::size_t train_end,
    std::size_t accum_scale,
    bool allow_zero_inflation) {
  const std::size_t t_len = wb.size();
  std::vector<double> out(t_len, 0.0);
  if (accum_scale == 0 || accum_scale > t_len || train_end < accum_scale) {
    return out;
  }

  // Rolling backward accumulation W_t = sum_{j=0}^{k-1} wb[t - j].
  std::vector<double> roll(t_len, 0.0);
  double running = 0.0;
  for (std::size_t t = 0; t < t_len; ++t) {
    running += wb[t];
    if (t >= accum_scale) running -= wb[t - accum_scale];
    if (t + 1 >= accum_scale) roll[t] = running;
  }

  // Fit sorted training distributions strictly on [accum_scale - 1, train_end).
  std::map<int, std::vector<double>> train_by_stratum;
  std::vector<double> train_pooled;
  train_pooled.reserve(train_end - (accum_scale - 1));
  for (std::size_t t = accum_scale - 1; t < train_end; ++t) {
    train_pooled.push_back(roll[t]);
    train_by_stratum[season_indices[t]].push_back(roll[t]);
  }
  std::sort(train_pooled.begin(), train_pooled.end());
  for (auto& kv : train_by_stratum) {
    std::sort(kv.second.begin(), kv.second.end());
  }

  for (std::size_t t = accum_scale - 1; t < t_len; ++t) {
    const auto it = train_by_stratum.find(season_indices[t]);
    const std::vector<double>& ref =
        (it != train_by_stratum.end() && it->second.size() >= 3) ? it->second : train_pooled;
    const double p = blom_empirical_cdf(roll[t], ref, allow_zero_inflation);
    out[t] = sanitize_finite(inv_norm_cdf(p), 0.0);
  }
  return out;
}

// Local ridge-regularized transition Petermann factor via klimax::cycles::analyze_nonhermitian_holonomy.
inline std::pair<double, double> compute_petermann_and_normality_defect(
    const std::vector<std::vector<double>>& channels,
    double ridge_lambda = 0.05) {
  const std::size_t q = channels.size();
  const std::size_t t_len = (q > 0) ? channels[0].size() : 0;
  if (q < 2 || t_len < 4) return {1.0, 0.0};

  const std::size_t dm = std::min<std::size_t>(q, 6);
  const std::size_t m = t_len - 1;
  std::vector<double> xm(dm, 0.0), ym(dm, 0.0);
  for (std::size_t t = 0; t < m; ++t) {
    for (std::size_t c = 0; c < dm; ++c) {
      xm[c] += channels[c][t];
      ym[c] += channels[c][t + 1];
    }
  }
  const double inv_m = 1.0 / static_cast<double>(m);
  for (std::size_t c = 0; c < dm; ++c) {
    xm[c] *= inv_m;
    ym[c] *= inv_m;
  }

  std::vector<std::vector<double>> xtx(dm, std::vector<double>(dm, 0.0));
  std::vector<std::vector<double>> xty(dm, std::vector<double>(dm, 0.0));
  for (std::size_t t = 0; t < m; ++t) {
    for (std::size_t i = 0; i < dm; ++i) {
      const double xi = channels[i][t] - xm[i];
      for (std::size_t j = 0; j < dm; ++j) {
        xtx[i][j] += xi * (channels[j][t] - xm[j]);
        xty[i][j] += xi * (channels[j][t + 1] - ym[j]);
      }
    }
  }
  for (std::size_t i = 0; i < dm; ++i) xtx[i][i] += std::max(ridge_lambda, 1e-6);

  klimax::cycles::EdgeTransferMatrix edge;
  edge.real_data.assign(dm * dm, 0.0);
  std::vector<double> rhs(dm, 0.0), sol(dm, 0.0);
  for (std::size_t col = 0; col < dm; ++col) {
    for (std::size_t i = 0; i < dm; ++i) rhs[i] = xty[i][col];
    if (klimax::psr::detail::solve_spd_or_general(xtx, rhs, sol)) {
      for (std::size_t i = 0; i < dm; ++i) {
        edge.real_data[col * dm + i] = std::clamp(sanitize_finite(sol[i], 0.0), -20.0, 20.0);
      }
    }
  }

  klimax::cycles::NonHermitianHolonomyConfig hcfg;
  hcfg.dim = static_cast<int>(dm);
  hcfg.edges.push_back(std::move(edge));
  hcfg.cycle_period = 1.0;
  hcfg.max_transient_powers = 6;
  const auto hol = klimax::cycles::analyze_nonhermitian_holonomy(hcfg);
  if (!hol.ok) return {1.0, 0.0};
  return {sanitize_finite(hol.petermann_factor, 1.0), sanitize_finite(hol.normality_defect, 0.0)};
}

// Compute compact H1 persistence summary via ploke::topalg with max_dim = 2 (finite H1 lifetimes).
struct TdaSummary {
  double total_persistence_h0 = 0.0;
  double total_persistence_h1 = 0.0;
  double max_lifetime_h1 = 0.0;
  double max_lifetime_h1_norm = 0.0;
  double persistence_entropy_h0 = 0.0;
  double persistence_entropy_h1 = 0.0;
  std::size_t n_h1_bars = 0;
  double w1_h1_early_vs_late = 0.0;
};

inline TdaSummary compute_tda_h1_summary(const klimax::psr::ShadowManifold& phi,
                                         std::size_t max_points = 28) {
  TdaSummary out;
  const std::size_t n = phi.n_points;
  const std::size_t d = phi.dim;
  if (n < 4 || d == 0) return out;

  auto build_cloud = [&](std::size_t start, std::size_t end, std::size_t cap) {
    const std::size_t span = end - start;
    const std::size_t m = std::min(span, cap);
    std::vector<std::vector<double>> cloud;
    cloud.reserve(m);
    for (std::size_t k = 0; k < m; ++k) {
      const std::size_t idx =
          (m == 1) ? start : (start + (k * (span - 1)) / (m - 1));
      std::vector<double> pt(d, 0.0);
      for (std::size_t c = 0; c < d; ++c) pt[c] = phi.at(idx, c);
      cloud.push_back(std::move(pt));
    }
    return cloud;
  };

  const auto cloud_full = build_cloud(0, n, std::max<std::size_t>(6, max_points));
  const auto D_full = ploke::topalg::pairwise_distance_matrix(cloud_full);
  double diam = 0.0;
  for (std::size_t i = 0; i < D_full.n; ++i) {
    for (std::size_t j = i + 1; j < D_full.n; ++j) {
      diam = std::max(diam, D_full(i, j));
    }
  }
  if (!std::isfinite(diam) || diam <= 1e-12) return out;

  const auto rips =
      ploke::topalg::rips_persistent_homology_from_distances(D_full, diam * 1.001, 2);
  out.total_persistence_h0 = sanitize_finite(rips.total_persistence_h0, 0.0);
  out.total_persistence_h1 = sanitize_finite(rips.total_persistence_h1, 0.0);
  out.max_lifetime_h1 = sanitize_finite(rips.max_lifetime_h1, 0.0);
  out.max_lifetime_h1_norm = std::clamp(out.max_lifetime_h1 / diam, 0.0, 1.0);
  out.persistence_entropy_h0 = sanitize_finite(rips.persistence_entropy_h0, 0.0);
  out.persistence_entropy_h1 = sanitize_finite(rips.persistence_entropy_h1, 0.0);
  out.n_h1_bars = rips.bars_h1.size();

  // Early-half vs late-half H1 exact 1-Wasserstein persistence shift.
  if (n >= 10) {
    const std::size_t mid = n / 2;
    const std::size_t half_cap = std::max<std::size_t>(6, max_points / 2);
    const auto c_early = build_cloud(0, mid, half_cap);
    const auto c_late = build_cloud(mid, n, half_cap);
    const auto De = ploke::topalg::pairwise_distance_matrix(c_early);
    const auto Dl = ploke::topalg::pairwise_distance_matrix(c_late);
    double de_max = 0.0, dl_max = 0.0;
    for (std::size_t i = 0; i < De.n; ++i) {
      for (std::size_t j = i + 1; j < De.n; ++j) de_max = std::max(de_max, De(i, j));
    }
    for (std::size_t i = 0; i < Dl.n; ++i) {
      for (std::size_t j = i + 1; j < Dl.n; ++j) dl_max = std::max(dl_max, Dl(i, j));
    }
    if (de_max > 1e-12 && dl_max > 1e-12) {
      const auto re = ploke::topalg::rips_persistent_homology_from_distances(De, de_max * 1.001, 2);
      const auto rl = ploke::topalg::rips_persistent_homology_from_distances(Dl, dl_max * 1.001, 2);
      const double w1 = ploke::topalg::diagram_wasserstein_1(re.bars_h1, rl.bars_h1);
      if (std::isfinite(w1)) {
        out.w1_h1_early_vs_late = w1 / std::max(1e-9, 0.5 * (de_max + dl_max));
      }
    }
  }
  return out;
}

// Compute exact discrete analytic signal z(t) = x(t) + i H[x](t) via klimax::psr::detail::RealDftPlan.
inline void compute_analytic_signal(const std::vector<double>& x_in,
                                    const klimax::psr::detail::RealDftPlan& plan,
                                    std::vector<double>& centered_out,
                                    std::vector<double>& hilb_out,
                                    std::vector<double>& phase_out,
                                    std::vector<double>& amp_out) {
  const std::size_t n = x_in.size();
  centered_out.assign(n, 0.0);
  hilb_out.assign(n, 0.0);
  phase_out.assign(n, 0.0);
  amp_out.assign(n, 0.0);
  if (n == 0) return;

  double mean = 0.0;
  for (double v : x_in) mean += v;
  mean /= static_cast<double>(n);
  for (std::size_t t = 0; t < n; ++t) centered_out[t] = x_in[t] - mean;

  std::vector<klimax::psr::detail::cdouble> spec;
  plan.forward(centered_out, spec);

  const std::size_t n_bins = plan.n_bins;
  const bool even_n = (n % 2 == 0);
  const std::size_t k_end = even_n ? (n_bins - 1) : n_bins;

  std::vector<klimax::psr::detail::cdouble> h_spec(n_bins, {0.0, 0.0});
  for (std::size_t k = 1; k < k_end; ++k) {
    // Multiply positive-frequency Fourier bin by -i: -i * (re + i*im) = (im - i*re).
    h_spec[k] = klimax::psr::detail::cdouble{spec[k].imag(), -spec[k].real()};
  }
  plan.inverse(h_spec, hilb_out);

  for (std::size_t t = 0; t < n; ++t) {
    amp_out[t] = std::hypot(centered_out[t], hilb_out[t]);
    phase_out[t] = std::atan2(hilb_out[t], centered_out[t]);
  }
}

// Compute generalized p:q Phase-Locking Value and cosine phase coincidence on [t0, t1).
inline std::pair<double, double> compute_plv_and_coincidence(
    const std::vector<double>& th_a,
    const std::vector<double>& th_b,
    int p,
    int q,
    std::size_t t0,
    std::size_t t1) noexcept {
  if (t1 <= t0 || t1 > th_a.size() || t1 > th_b.size()) return {0.0, 0.0};
  double c_sum = 0.0;
  double s_sum = 0.0;
  const double dq = static_cast<double>(q);
  const double dp = static_cast<double>(p);
  for (std::size_t t = t0; t < t1; ++t) {
    const double dphi = dq * th_a[t] - dp * th_b[t];
    c_sum += std::cos(dphi);
    s_sum += std::sin(dphi);
  }
  const double inv_n = 1.0 / static_cast<double>(t1 - t0);
  const double plv = std::clamp(std::hypot(c_sum, s_sum) * inv_n, 0.0, 1.0);
  const double coin = std::clamp(c_sum * inv_n, -1.0, 1.0);
  return {plv, coin};
}

// Exact Theil-Sen median slope estimator on (t, y).
inline double compute_theil_sen_slope(const std::vector<double>& ts,
                                      const std::vector<double>& ys) {
  const std::size_t n = std::min(ts.size(), ys.size());
  if (n < 2) return 0.0;
  std::vector<double> slopes;
  const std::size_t stride = (n <= 256) ? 1 : std::max<std::size_t>(1, n / 256);
  slopes.reserve(std::min<std::size_t>(33000, (n * (n - 1)) / 2));
  for (std::size_t i = 0; i < n; i += stride) {
    for (std::size_t j = i + 1; j < n; j += stride) {
      const double dt = ts[j] - ts[i];
      if (std::fabs(dt) > 1e-12) {
        slopes.push_back((ys[j] - ys[i]) / dt);
      }
    }
  }
  if (slopes.empty()) return 0.0;
  return klimax::psr::detail::median_of_copy(std::move(slopes));
}

// OLS slope, residual standard error, and slope standard error.
inline void compute_ols_trend(const std::vector<double>& ts,
                              const std::vector<double>& ys,
                              double& slope_out,
                              double& intercept_out,
                              double& slope_se_out) noexcept {
  const std::size_t n = std::min(ts.size(), ys.size());
  slope_out = 0.0;
  intercept_out = 0.0;
  slope_se_out = 0.0;
  if (n < 2) return;

  double mt = 0.0, my = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    mt += ts[i];
    my += ys[i];
  }
  mt /= static_cast<double>(n);
  my /= static_cast<double>(n);

  double sxx = 0.0, sxy = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double dt = ts[i] - mt;
    sxx += dt * dt;
    sxy += dt * (ys[i] - my);
  }
  if (sxx <= 1e-18) {
    intercept_out = my;
    return;
  }
  slope_out = sxy / sxx;
  intercept_out = my - slope_out * mt;
  if (n > 2) {
    double rss = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double e = ys[i] - (intercept_out + slope_out * ts[i]);
      rss += e * e;
    }
    const double s2 = rss / static_cast<double>(n - 2);
    slope_se_out = std::sqrt(std::max(0.0, s2 / sxx));
  }
}

// Mann-Kendall rank trend Z-statistic and two-sided p-value.
inline std::pair<double, double> compute_mann_kendall(const std::vector<double>& ys) noexcept {
  const std::size_t n = ys.size();
  if (n < 4) return {0.0, 1.0};
  double s_stat = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double d = ys[j] - ys[i];
      if (d > 1e-12) s_stat += 1.0;
      else if (d < -1e-12) s_stat -= 1.0;
    }
  }
  const double dn = static_cast<double>(n);
  const double var_s = (dn * (dn - 1.0) * (2.0 * dn + 5.0)) / 18.0;
  if (var_s <= 1e-12) return {0.0, 1.0};
  double z = 0.0;
  if (s_stat > 0.0) z = (s_stat - 1.0) / std::sqrt(var_s);
  else if (s_stat < 0.0) z = (s_stat + 1.0) / std::sqrt(var_s);
  const double p_two = std::clamp(std::erfc(std::fabs(z) / std::sqrt(2.0)), 0.0, 1.0);
  return {z, p_two};
}

// ============================================================================
// Marked Point-Process Hawkes / Ogata ETAS MLE Core (Exponential & Omori)
// ============================================================================

struct HawkesFitResult {
  std::string kernel_type = "exponential";
  double mu = 0.0;
  double K = 0.0;
  double branching_ratio = 0.0;
  double decay_beta = 1.0;      // exponential rate beta (or 1/c for Omori)
  double omori_c = 0.1;         // Omori time-offset c > 0
  double omori_p = 1.3;         // Omori exponent p > 1
  double alpha_mark = 0.0;      // magnitude productivity exp(alpha * (m - m0))
  double m0 = 0.0;
  bool has_marks = false;
  double ll_hawkes = 0.0;
  double ll_poisson = 0.0;
  double mu_poisson = 0.0;
  double llr = 0.0;
  int df = 2;
  double p_value_llr = 1.0;
  double aic_poisson = 0.0;
  double bic_poisson = 0.0;
  double aic_hawkes = 0.0;
  double bic_hawkes = 0.0;
  double delta_aic = 0.0;
  double delta_bic = 0.0;
  bool retained_null = true;
};

inline double eval_hawkes_ll_exp(const std::vector<double>& times,
                                 const std::vector<double>& weights,
                                 double t_start,
                                 double t_end,
                                 double mu,
                                 double K,
                                 double beta) noexcept {
  const std::size_t n = times.size();
  const double T = std::max(t_end - t_start, 1e-12);
  if (mu <= 1e-30 || K < 0.0 || beta <= 1e-12) return -1e300;

  double ll = 0.0;
  double R = 0.0;
  double comp_exc = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (i > 0) {
      const double dt = std::max(0.0, times[i] - times[i - 1]);
      R = std::exp(-beta * dt) * (R + weights[i - 1]);
    }
    const double lam = mu + K * beta * R;
    if (!std::isfinite(lam) || lam <= 1e-300) return -1e300;
    ll += std::log(lam);
    const double rem = std::max(0.0, t_end - times[i]);
    comp_exc += weights[i] * (-std::expm1(-beta * rem));
  }
  ll -= (mu * T + K * comp_exc);
  return std::isfinite(ll) ? ll : -1e300;
}

inline double eval_hawkes_ll_omori(const std::vector<double>& times,
                                   const std::vector<double>& weights,
                                   double t_start,
                                   double t_end,
                                   double mu,
                                   double K,
                                   double c_val,
                                   double p_val) noexcept {
  const std::size_t n = times.size();
  const double T = std::max(t_end - t_start, 1e-12);
  if (mu <= 1e-30 || K < 0.0 || c_val <= 1e-12 || p_val <= 1.001) return -1e300;

  const double pref = (p_val - 1.0) / c_val;
  double ll = 0.0;
  double comp_exc = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double exc = 0.0;
    for (std::size_t j = 0; j < i; ++j) {
      const double dt = std::max(0.0, times[i] - times[j]);
      exc += weights[j] * pref * std::pow(1.0 + dt / c_val, -p_val);
    }
    const double lam = mu + K * exc;
    if (!std::isfinite(lam) || lam <= 1e-300) return -1e300;
    ll += std::log(lam);
    const double rem = std::max(0.0, t_end - times[i]);
    comp_exc += weights[i] * (1.0 - std::pow(1.0 + rem / c_val, 1.0 - p_val));
  }
  ll -= (mu * T + K * comp_exc);
  return std::isfinite(ll) ? ll : -1e300;
}

inline HawkesFitResult fit_marked_hawkes_etas(
    const std::vector<double>& times,
    const std::vector<double>& mags,
    double t_start,
    double t_end,
    const std::string& kernel_type,
    double significance_alpha = 0.05) {
  HawkesFitResult res;
  const bool is_omori = (normalize_token(kernel_type) == "omori" ||
                         normalize_token(kernel_type) == "etas" ||
                         normalize_token(kernel_type) == "omoriutsu");
  res.kernel_type = is_omori ? "omori" : "exponential";

  const std::size_t n = times.size();
  const double T = std::max(t_end - t_start, 1e-9);
  const double mu_p = static_cast<double>(n) / T;
  const double ll_p = static_cast<double>(n) * std::log(std::max(mu_p, 1e-300)) -
                      static_cast<double>(n);

  res.mu_poisson = mu_p;
  res.ll_poisson = ll_p;
  res.aic_poisson = 2.0 - 2.0 * ll_p;
  res.bic_poisson = std::log(static_cast<double>(n)) - 2.0 * ll_p;

  double min_m = mags.empty() ? 0.0 : mags[0];
  double max_m = min_m;
  for (double m : mags) {
    min_m = std::min(min_m, m);
    max_m = std::max(max_m, m);
  }
  res.m0 = min_m;
  res.has_marks = (!mags.empty() && (max_m - min_m) > 1e-12);
  const double m_span = std::max(max_m - min_m, 1e-9);

  std::vector<double> dts;
  dts.reserve(n > 1 ? n - 1 : 1);
  for (std::size_t i = 1; i < n; ++i) {
    const double dt = times[i] - times[i - 1];
    if (dt > 1e-12) dts.push_back(dt);
  }
  const double mean_dt = T / static_cast<double>(std::max<std::size_t>(1, n));
  const double med_dt = dts.empty() ? mean_dt : klimax::psr::detail::median_of_copy(dts);

  auto build_weights = [&](double alpha, std::vector<double>& w_out) -> double {
    w_out.assign(n, 1.0);
    if (!res.has_marks || std::fabs(alpha) <= 1e-12) return 1.0;
    double sum_w = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double u = std::clamp(alpha * (mags[i] - min_m), -20.0, 20.0);
      w_out[i] = std::exp(u);
      sum_w += w_out[i];
    }
    return sum_w / static_cast<double>(n);
  };

  // Profile EM inner solver for (mu, K) at fixed (decay, alpha).
  auto solve_em_exp = [&](double beta, double alpha,
                          double& mu_out, double& K_out, double& nh_out) -> double {
    std::vector<double> w;
    const double mean_w = build_weights(alpha, w);
    double comp_den = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      const double rem = std::max(0.0, t_end - times[j]);
      comp_den += w[j] * (-std::expm1(-beta * rem));
    }
    if (comp_den <= 1e-15) {
      mu_out = mu_p;
      K_out = 0.0;
      nh_out = 0.0;
      return ll_p;
    }

    // Precompute recursive kernel sums R[i] = sum_{j<i} w[j] * beta * exp(-beta*(t_i - t_j)).
    std::vector<double> exc_unit(n, 0.0);
    double R = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if (i > 0) {
        const double dt = std::max(0.0, times[i] - times[i - 1]);
        R = std::exp(-beta * dt) * (R + w[i - 1]);
      }
      exc_unit[i] = beta * R;
    }

    double mu = 0.6 * mu_p;
    double K = std::min(0.4 / std::max(mean_w, 1e-12), 0.98 / std::max(mean_w, 1e-12));
    const double K_cap = 0.992 / std::max(mean_w, 1e-12);
    for (int it = 0; it < 35; ++it) {
      double sum_bg = 0.0;
      double sum_tr = 0.0;
      for (std::size_t i = 0; i < n; ++i) {
        const double lam = mu + K * exc_unit[i];
        const double p_bg = (lam > 1e-300) ? (mu / lam) : 1.0;
        sum_bg += p_bg;
        sum_tr += (1.0 - p_bg);
      }
      const double mu_new = std::max(1e-9 * mu_p, sum_bg / T);
      const double K_new = std::clamp(sum_tr / comp_den, 0.0, K_cap);
      if (std::fabs(mu_new - mu) < 1e-9 * (1.0 + mu) && std::fabs(K_new - K) < 1e-9 * (1.0 + K)) {
        mu = mu_new;
        K = K_new;
        break;
      }
      mu = mu_new;
      K = K_new;
    }
    mu_out = mu;
    K_out = K;
    nh_out = K * mean_w;
    return eval_hawkes_ll_exp(times, w, t_start, t_end, mu, K, beta);
  };

  auto solve_em_omori = [&](double c_val, double p_val, double alpha,
                            double& mu_out, double& K_out, double& nh_out) -> double {
    std::vector<double> w;
    const double mean_w = build_weights(alpha, w);
    double comp_den = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      const double rem = std::max(0.0, t_end - times[j]);
      comp_den += w[j] * (1.0 - std::pow(1.0 + rem / c_val, 1.0 - p_val));
    }
    if (comp_den <= 1e-15) {
      mu_out = mu_p;
      K_out = 0.0;
      nh_out = 0.0;
      return ll_p;
    }
    const double pref = (p_val - 1.0) / c_val;
    std::vector<double> exc_unit(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      double exc = 0.0;
      for (std::size_t j = 0; j < i; ++j) {
        const double dt = std::max(0.0, times[i] - times[j]);
        exc += w[j] * pref * std::pow(1.0 + dt / c_val, -p_val);
      }
      exc_unit[i] = exc;
    }

    double mu = 0.6 * mu_p;
    double K = std::min(0.4 / std::max(mean_w, 1e-12), 0.98 / std::max(mean_w, 1e-12));
    const double K_cap = 0.992 / std::max(mean_w, 1e-12);
    for (int it = 0; it < 35; ++it) {
      double sum_bg = 0.0;
      double sum_tr = 0.0;
      for (std::size_t i = 0; i < n; ++i) {
        const double lam = mu + K * exc_unit[i];
        const double p_bg = (lam > 1e-300) ? (mu / lam) : 1.0;
        sum_bg += p_bg;
        sum_tr += (1.0 - p_bg);
      }
      const double mu_new = std::max(1e-9 * mu_p, sum_bg / T);
      const double K_new = std::clamp(sum_tr / comp_den, 0.0, K_cap);
      if (std::fabs(mu_new - mu) < 1e-9 * (1.0 + mu) && std::fabs(K_new - K) < 1e-9 * (1.0 + K)) {
        mu = mu_new;
        K = K_new;
        break;
      }
      mu = mu_new;
      K = K_new;
    }
    mu_out = mu;
    K_out = K;
    nh_out = K * mean_w;
    return eval_hawkes_ll_omori(times, w, t_start, t_end, mu, K, c_val, p_val);
  };

  double best_ll = ll_p;
  double best_mu = mu_p;
  double best_K = 0.0;
  double best_nh = 0.0;
  double best_beta = 1.0 / std::max(med_dt, 1e-6);
  double best_c = std::max(0.1 * med_dt, 1e-5);
  double best_p = 1.35;
  double best_alpha = 0.0;

  std::vector<double> alpha_grid = {0.0};
  if (res.has_marks) {
    alpha_grid = {0.0, 0.4 / m_span, 1.0 / m_span, 2.0 / m_span, 3.2 / m_span};
  }

  if (!is_omori) {
    const double b_lo = std::clamp(0.05 / std::max(mean_dt, 1e-6), 1e-4, 1e3);
    const double b_hi = std::clamp(25.0 / std::max(med_dt, 1e-6), b_lo * 10.0, 1e5);
    const int n_b = 15;
    for (int ib = 0; ib < n_b; ++ib) {
      const double frac = static_cast<double>(ib) / static_cast<double>(n_b - 1);
      const double beta = std::exp(std::log(b_lo) + frac * (std::log(b_hi) - std::log(b_lo)));
      for (double al : alpha_grid) {
        double mu_c = 0.0, K_c = 0.0, nh_c = 0.0;
        const double ll = solve_em_exp(beta, al, mu_c, K_c, nh_c);
        if (ll > best_ll) {
          best_ll = ll;
          best_mu = mu_c;
          best_K = K_c;
          best_nh = nh_c;
          best_beta = beta;
          best_alpha = al;
        }
      }
    }
    // Deterministic coordinate refinement on (log_beta, alpha).
    double step_lb = 0.35;
    double step_al = res.has_marks ? (0.5 / m_span) : 0.0;
    for (int iter = 0; iter < 12; ++iter) {
      bool improved = false;
      for (double sgn : {-1.0, 1.0}) {
        const double cand_b = std::clamp(best_beta * std::exp(sgn * step_lb), 1e-5, 1e6);
        double mu_c = 0.0, K_c = 0.0, nh_c = 0.0;
        const double ll = solve_em_exp(cand_b, best_alpha, mu_c, K_c, nh_c);
        if (ll > best_ll + 1e-9) {
          best_ll = ll;
          best_mu = mu_c;
          best_K = K_c;
          best_nh = nh_c;
          best_beta = cand_b;
          improved = true;
        }
      }
      if (res.has_marks && step_al > 1e-6) {
        for (double sgn : {-1.0, 1.0}) {
          const double cand_al = std::clamp(best_alpha + sgn * step_al, 0.0, 6.0 / m_span);
          double mu_c = 0.0, K_c = 0.0, nh_c = 0.0;
          const double ll = solve_em_exp(best_beta, cand_al, mu_c, K_c, nh_c);
          if (ll > best_ll + 1e-9) {
            best_ll = ll;
            best_mu = mu_c;
            best_K = K_c;
            best_nh = nh_c;
            best_alpha = cand_al;
            improved = true;
          }
        }
      }
      if (!improved) {
        step_lb *= 0.5;
        step_al *= 0.5;
      }
    }
    res.df = res.has_marks ? 3 : 2;
  } else {
    const double c_lo = std::clamp(0.02 * med_dt, 1e-5, 1e2);
    const double c_hi = std::clamp(4.0 * mean_dt, c_lo * 10.0, 1e4);
    const std::array<double, 4> p_grid = {1.15, 1.35, 1.75, 2.30};
    for (int ic = 0; ic < 7; ++ic) {
      const double frac = static_cast<double>(ic) / 6.0;
      const double c_val = std::exp(std::log(c_lo) + frac * (std::log(c_hi) - std::log(c_lo)));
      for (double p_val : p_grid) {
        for (double al : alpha_grid) {
          double mu_c = 0.0, K_c = 0.0, nh_c = 0.0;
          const double ll = solve_em_omori(c_val, p_val, al, mu_c, K_c, nh_c);
          if (ll > best_ll) {
            best_ll = ll;
            best_mu = mu_c;
            best_K = K_c;
            best_nh = nh_c;
            best_c = c_val;
            best_p = p_val;
            best_alpha = al;
          }
        }
      }
    }
    double step_lc = 0.35;
    double step_p = 0.15;
    for (int iter = 0; iter < 8; ++iter) {
      bool improved = false;
      for (double sgn : {-1.0, 1.0}) {
        const double cand_c = std::clamp(best_c * std::exp(sgn * step_lc), 1e-6, 1e5);
        double mu_c = 0.0, K_c = 0.0, nh_c = 0.0;
        const double ll = solve_em_omori(cand_c, best_p, best_alpha, mu_c, K_c, nh_c);
        if (ll > best_ll + 1e-9) {
          best_ll = ll;
          best_mu = mu_c;
          best_K = K_c;
          best_nh = nh_c;
          best_c = cand_c;
          improved = true;
        }
      }
      for (double sgn : {-1.0, 1.0}) {
        const double cand_p = std::clamp(best_p + sgn * step_p, 1.05, 4.0);
        double mu_c = 0.0, K_c = 0.0, nh_c = 0.0;
        const double ll = solve_em_omori(best_c, cand_p, best_alpha, mu_c, K_c, nh_c);
        if (ll > best_ll + 1e-9) {
          best_ll = ll;
          best_mu = mu_c;
          best_K = K_c;
          best_nh = nh_c;
          best_p = cand_p;
          improved = true;
        }
      }
      if (!improved) {
        step_lc *= 0.5;
        step_p *= 0.5;
      }
    }
    best_beta = 1.0 / std::max(best_c, 1e-9);
    res.df = res.has_marks ? 4 : 3;
  }

  res.mu = best_mu;
  res.K = best_K;
  res.branching_ratio = std::clamp(best_nh, 0.0, 0.995);
  res.decay_beta = best_beta;
  res.omori_c = best_c;
  res.omori_p = best_p;
  res.alpha_mark = best_alpha;
  res.ll_hawkes = std::max(best_ll, ll_p);
  res.llr = std::max(0.0, 2.0 * (res.ll_hawkes - ll_p));
  res.p_value_llr = chi2_sf(res.llr, res.df);

  const int k_params = 1 + res.df;
  res.aic_hawkes = 2.0 * static_cast<double>(k_params) - 2.0 * res.ll_hawkes;
  res.bic_hawkes = static_cast<double>(k_params) * std::log(static_cast<double>(n)) -
                   2.0 * res.ll_hawkes;
  res.delta_aic = res.aic_poisson - res.aic_hawkes;
  res.delta_bic = res.bic_poisson - res.bic_hawkes;
  res.retained_null =
      (res.p_value_llr > significance_alpha) || (res.delta_bic <= 0.0) || (res.branching_ratio < 0.05);
  return res;
}

}  // namespace detail

// ============================================================================
// 3. Operation 1: deseasonalize_causal_anomalies
// ============================================================================

inline Json op_deseasonalize_causal_anomalies(const Json& req) {
  const auto fw = detail::enforce_hydro_firewall(req, HydroPurposeMode::MunicipalWaterResilience);

  std::vector<std::vector<double>> channels;
  if (req.has("channels") && req["channels"].is_array()) {
    channels = detail::parse_double_matrix(req["channels"], "channels");
  } else if (req.has("series") && req["series"].is_array()) {
    channels.push_back(detail::parse_double_vec(req["series"], "series"));
  } else {
    throw std::invalid_argument(
        "science::hydro_criticality::deseasonalize_causal_anomalies: require 'channels' or 'series'");
  }

  std::size_t t_len = 0;
  if (!klimax::psr::detail::channels_valid(channels, t_len) || t_len < 4) {
    throw std::invalid_argument(
        "science::hydro_criticality::deseasonalize_causal_anomalies: channels must be rectangular finite with T >= 4");
  }
  const std::size_t q = channels.size();

  const int period = std::max(1, detail::json_int(req, "period", 12));
  std::vector<int> season_indices;
  if (req.has("season_indices") && req["season_indices"].is_array()) {
    season_indices = detail::parse_int_vec(req["season_indices"], "season_indices");
    if (season_indices.size() != t_len) {
      throw std::invalid_argument(
          "science::hydro_criticality::deseasonalize_causal_anomalies: season_indices length must match T");
    }
  } else {
    season_indices.resize(t_len);
    for (std::size_t t = 0; t < t_len; ++t) {
      season_indices[t] = static_cast<int>(t % static_cast<std::size_t>(period));
    }
  }

  const int default_train_end = std::max(2, static_cast<int>((t_len * 2) / 3));
  const int train_end_i = detail::json_int(req, "train_end", default_train_end);
  if (train_end_i < 1 || static_cast<std::size_t>(train_end_i) > t_len) {
    throw std::invalid_argument(
        "science::hydro_criticality::deseasonalize_causal_anomalies: train_end must be in [1, T]");
  }
  const std::size_t train_end = static_cast<std::size_t>(train_end_i);

  const std::string scale_method = detail::json_string(req, "scale_method", "robust_mad");
  const bool robust_mad = (detail::normalize_token(scale_method) != "meanstd");
  const std::size_t min_stratum = static_cast<std::size_t>(
      std::max(1, detail::json_int(req, "min_stratum_samples", 2)));

  const auto clim = detail::compute_causal_seasonal_anomalies(
      channels, season_indices, train_end, robust_mad, min_stratum);

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("n_channels", Json(static_cast<double>(q)));
  out.set("n_times", Json(static_cast<double>(t_len)));
  out.set("train_end", Json(static_cast<double>(train_end)));
  out.set("n_strata", Json(static_cast<double>(clim.strata_keys.size())));
  out.set("scale_method", Json(robust_mad ? "robust_mad" : "mean_std"));
  out.set("zero_lookahead_verified", Json(true));
  out.set("strata_keys", detail::to_json_int_vec(clim.strata_keys));
  out.set("climatology_centers", detail::to_json_matrix(clim.centers));
  out.set("climatology_scales", detail::to_json_matrix(clim.scales));
  out.set("anomalies", detail::to_json_matrix(clim.anomalies));

  // Optional causal rolling SPI / SPEI empirical Blom/normal-quantile transform.
  const bool has_precip = req.has("precipitation") && req["precipitation"].is_array();
  const bool has_pet = req.has("pet") && req["pet"].is_array();
  const bool compute_spi = detail::json_bool(req, "compute_spi", has_precip);
  if (compute_spi) {
    std::vector<double> wb;
    std::string index_type = "SPI";
    bool allow_zero_inf = false;
    if (has_precip) {
      wb = detail::parse_double_vec(req["precipitation"], "precipitation");
      if (wb.size() != t_len) {
        throw std::invalid_argument(
            "science::hydro_criticality::deseasonalize_causal_anomalies: precipitation length must match T");
      }
      if (has_pet) {
        const auto pet = detail::parse_double_vec(req["pet"], "pet");
        if (pet.size() != t_len) {
          throw std::invalid_argument(
              "science::hydro_criticality::deseasonalize_causal_anomalies: pet length must match T");
        }
        for (std::size_t t = 0; t < t_len; ++t) wb[t] -= pet[t];
        index_type = "SPEI";
        allow_zero_inf = false;
      } else {
        double min_w = wb[0];
        for (double v : wb) min_w = std::min(min_w, v);
        allow_zero_inf = (min_w >= 0.0);
      }
    } else {
      wb = channels[0];
      index_type = "SPI_PROXY";
      allow_zero_inf = false;
    }

    std::vector<int> spi_scales = {3};
    if (req.has("spi_scales") && req["spi_scales"].is_array()) {
      spi_scales = detail::parse_int_vec(req["spi_scales"], "spi_scales");
    }
    Json spi_map = Json::object();
    for (int sc : spi_scales) {
      if (sc < 1 || static_cast<std::size_t>(sc) > train_end) {
        throw std::invalid_argument(
            "science::hydro_criticality::deseasonalize_causal_anomalies: each spi_scale must be in [1, train_end]");
      }
      const auto spi_vec = detail::compute_causal_spi_spei(
          wb, season_indices, train_end, static_cast<std::size_t>(sc), allow_zero_inf);
      Json entry = Json::object();
      entry.set("scale", Json(static_cast<double>(sc)));
      entry.set("valid_start_index", Json(static_cast<double>(sc - 1)));
      entry.set("values", detail::to_json_vec(spi_vec));
      spi_map.set(std::to_string(sc), std::move(entry));
    }
    Json spi_block = Json::object();
    spi_block.set("index_type", Json(index_type));
    spi_block.set("plotting_position", Json("blom_empirical_causal"));
    spi_block.set("zero_lookahead_verified", Json(true));
    spi_block.set("series_by_scale", std::move(spi_map));
    out.set("spi_spei", std::move(spi_block));
  }

  // Optional seasonally stratified multivariate Prichard-Theiler IAAFT surrogate generator.
  const int n_surr = std::max(0, detail::json_int(req, "n_surrogates", 0));
  if (n_surr > 0) {
    const std::uint64_t seed = detail::json_u64(req, "seed", 20261202ULL);
    const std::size_t max_iter = static_cast<std::size_t>(
        std::clamp(detail::json_int(req, "iaaft_max_iter", 40), 1, 200));
    const bool return_surrogates = detail::json_bool(req, "return_surrogates", n_surr <= 32);

    // Direct composition of klimax::psr::generate_multivariate_iaaft (shared Fourier phase
    // rotation across all Q channels preserving linear cross-spectra and anomaly marginals).
    const auto surr_anom = klimax::psr::generate_multivariate_iaaft(
        clim.anomalies, static_cast<std::size_t>(n_surr), seed, max_iter);

    // Map season_indices -> stratum column once.
    std::map<int, std::size_t> key_to_idx;
    for (std::size_t k = 0; k < clim.strata_keys.size(); ++k) key_to_idx[clim.strata_keys[k]] = k;

    // Observed cross-channel correlation matrix on anomalies for fidelity diagnostics.
    std::vector<std::vector<double>> obs_corr(q, std::vector<double>(q, 1.0));
    for (std::size_t i = 0; i < q; ++i) {
      for (std::size_t j = i + 1; j < q; ++j) {
        const double r = klimax::psr::detail::pearson_corr(clim.anomalies[i], clim.anomalies[j]);
        obs_corr[i][j] = r;
        obs_corr[j][i] = r;
      }
    }

    double sum_corr_err = 0.0;
    std::size_t corr_cnt = 0;
    double max_reconstruct_err = 0.0;

    Json surr_anom_json = Json::array();
    Json surr_seas_json = Json::array();

    for (std::size_t s = 0; s < surr_anom.size(); ++s) {
      for (std::size_t i = 0; i < q; ++i) {
        for (std::size_t j = i + 1; j < q; ++j) {
          const double rs = klimax::psr::detail::pearson_corr(surr_anom[s][i], surr_anom[s][j]);
          sum_corr_err += std::fabs(rs - obs_corr[i][j]);
          ++corr_cnt;
        }
      }
      // Reconstruct seasonally stratified raw-scale surrogate preserving exact seasonal center/scale.
      std::vector<std::vector<double>> seas(q, std::vector<double>(t_len, 0.0));
      for (std::size_t c = 0; c < q; ++c) {
        for (std::size_t t = 0; t < t_len; ++t) {
          const std::size_t k = key_to_idx[season_indices[t]];
          seas[c][t] = clim.centers[c][k] + clim.scales[c][k] * surr_anom[s][c][t];
          const double back = (seas[c][t] - clim.centers[c][k]) / clim.scales[c][k];
          max_reconstruct_err = std::max(max_reconstruct_err, std::fabs(back - surr_anom[s][c][t]));
        }
      }
      if (return_surrogates) {
        surr_anom_json.push(detail::to_json_matrix(surr_anom[s]));
        surr_seas_json.push(detail::to_json_matrix(seas));
      }
    }

    Json sblock = Json::object();
    sblock.set("method", Json("seasonally_stratified_multivariate_prichard_theiler_iaaft"));
    sblock.set("n_surrogates", Json(static_cast<double>(surr_anom.size())));
    sblock.set("mean_cross_correlation_error",
               detail::finite_num(corr_cnt > 0 ? (sum_corr_err / static_cast<double>(corr_cnt)) : 0.0));
    sblock.set("max_seasonal_stratification_roundtrip_error",
               detail::finite_num(max_reconstruct_err));
    if (return_surrogates) {
      sblock.set("surrogates_anomalies", std::move(surr_anom_json));
      sblock.set("surrogates_seasonal", std::move(surr_seas_json));
    }
    out.set("surrogates", std::move(sblock));
  }

  out.set("firewall", detail::hydro_firewall_to_json(fw));
  return out;
}

// ============================================================================
// 4. Operation 2: analyze_class_i_impulsive_events
// ============================================================================

inline Json op_analyze_class_i_impulsive_events(const Json& req) {
  const auto fw = detail::enforce_hydro_firewall(req, HydroPurposeMode::PublicEarlyWarningPreparedness);

  if (!req.has("event_times") || !req["event_times"].is_array()) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_i_impulsive_events: missing array 'event_times'");
  }
  const auto raw_times = detail::parse_double_vec(req["event_times"], "event_times");
  if (raw_times.size() < 3) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_i_impulsive_events: need at least 3 events");
  }
  const std::size_t n = raw_times.size();

  std::vector<double> raw_mags(n, 0.0);
  if (req.has("event_magnitudes") && req["event_magnitudes"].is_array()) {
    raw_mags = detail::parse_double_vec(req["event_magnitudes"], "event_magnitudes");
    if (raw_mags.size() != n) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_i_impulsive_events: event_magnitudes length mismatch");
    }
  }

  const bool has_latlon = req.has("lat_deg") && req["lat_deg"].is_array() &&
                          req.has("lon_deg") && req["lon_deg"].is_array();
  const bool has_xy = req.has("x_km") && req["x_km"].is_array() &&
                      req.has("y_km") && req["y_km"].is_array();
  std::vector<double> raw_lat, raw_lon, raw_x, raw_y;
  if (has_latlon) {
    raw_lat = detail::parse_double_vec(req["lat_deg"], "lat_deg");
    raw_lon = detail::parse_double_vec(req["lon_deg"], "lon_deg");
    if (raw_lat.size() != n || raw_lon.size() != n) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_i_impulsive_events: lat_deg/lon_deg length mismatch");
    }
  } else if (has_xy) {
    raw_x = detail::parse_double_vec(req["x_km"], "x_km");
    raw_y = detail::parse_double_vec(req["y_km"], "y_km");
    if (raw_x.size() != n || raw_y.size() != n) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_i_impulsive_events: x_km/y_km length mismatch");
    }
  }

  // Sort chronologically while keeping magnitudes and coordinates aligned.
  std::vector<std::size_t> perm(n);
  std::iota(perm.begin(), perm.end(), 0);
  std::stable_sort(perm.begin(), perm.end(), [&](std::size_t a, std::size_t b) {
    return raw_times[a] < raw_times[b];
  });
  std::vector<double> times(n), mags(n);
  std::vector<double> lat(has_latlon ? n : 0), lon(has_latlon ? n : 0);
  std::vector<double> xk(has_xy ? n : 0), yk(has_xy ? n : 0);
  for (std::size_t i = 0; i < n; ++i) {
    times[i] = raw_times[perm[i]];
    mags[i] = raw_mags[perm[i]];
    if (has_latlon) {
      lat[i] = raw_lat[perm[i]];
      lon[i] = raw_lon[perm[i]];
    } else if (has_xy) {
      xk[i] = raw_x[perm[i]];
      yk[i] = raw_y[perm[i]];
    }
  }

  const double t_start = detail::json_double(req, "t_start", times.front());
  const double t_end = detail::json_double(req, "t_end", times.back());
  if (t_end <= t_start || t_start > times.front() + 1e-12 || t_end < times.back() - 1e-12) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_i_impulsive_events: invalid [t_start, t_end] window");
  }

  const std::string hazard_type = detail::json_string(req, "hazard_type", "impulsive_shock");
  const std::string kernel_type = detail::json_string(req, "kernel_type", "exponential");
  const double alpha_sig = std::clamp(detail::json_double(req, "significance_alpha", 0.05), 1e-6, 0.5);

  const auto fit = detail::fit_marked_hawkes_etas(times, mags, t_start, t_end, kernel_type, alpha_sig);

  Json hawkes_j = Json::object();
  hawkes_j.set("kernel_type", Json(fit.kernel_type));
  hawkes_j.set("n_events", Json(static_cast<double>(n)));
  hawkes_j.set("window_duration", detail::finite_num(t_end - t_start));
  hawkes_j.set("mu", detail::finite_num(fit.mu));
  hawkes_j.set("K", detail::finite_num(fit.K));
  hawkes_j.set("branching_ratio", detail::finite_num(fit.branching_ratio));
  hawkes_j.set("decay_beta", detail::finite_num(fit.decay_beta));
  hawkes_j.set("omori_c", detail::finite_num(fit.omori_c));
  hawkes_j.set("omori_p", detail::finite_num(fit.omori_p));
  hawkes_j.set("alpha_mark", detail::finite_num(fit.alpha_mark));
  hawkes_j.set("reference_magnitude_m0", detail::finite_num(fit.m0));
  hawkes_j.set("has_marks", Json(fit.has_marks));
  hawkes_j.set("mu_poisson", detail::finite_num(fit.mu_poisson));
  hawkes_j.set("log_likelihood_hawkes", detail::finite_num(fit.ll_hawkes));
  hawkes_j.set("log_likelihood_poisson", detail::finite_num(fit.ll_poisson));
  hawkes_j.set("llr_vs_poisson", detail::finite_num(fit.llr));
  hawkes_j.set("df", Json(static_cast<double>(fit.df)));
  hawkes_j.set("p_value_llr", detail::finite_num(fit.p_value_llr));
  hawkes_j.set("aic_poisson", detail::finite_num(fit.aic_poisson));
  hawkes_j.set("bic_poisson", detail::finite_num(fit.bic_poisson));
  hawkes_j.set("aic_hawkes", detail::finite_num(fit.aic_hawkes));
  hawkes_j.set("bic_hawkes", detail::finite_num(fit.bic_hawkes));
  hawkes_j.set("delta_aic", detail::finite_num(fit.delta_aic));
  hawkes_j.set("delta_bic", detail::finite_num(fit.delta_bic));
  hawkes_j.set("retained_null", Json(fit.retained_null));

  // Optional Event-to-State shock jump impact estimator (Delta_c & decay half-life).
  Json shock_j = Json::object();
  if (req.has("state_series") && req["state_series"].is_array()) {
    const auto state = detail::parse_double_vec(req["state_series"], "state_series");
    const std::size_t m_st = state.size();
    if (m_st < 4) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_i_impulsive_events: state_series needs length >= 4");
    }
    std::vector<double> st_times(m_st, 0.0);
    if (req.has("state_times") && req["state_times"].is_array()) {
      st_times = detail::parse_double_vec(req["state_times"], "state_times");
      if (st_times.size() != m_st) {
        throw std::invalid_argument(
            "science::hydro_criticality::analyze_class_i_impulsive_events: state_times length mismatch");
      }
    } else {
      for (std::size_t i = 0; i < m_st; ++i) st_times[i] = static_cast<double>(i);
    }

    // Default shock time: timestamp of largest-magnitude event.
    std::size_t max_mag_idx = 0;
    for (std::size_t i = 1; i < n; ++i) {
      if (mags[i] > mags[max_mag_idx]) max_mag_idx = i;
    }
    const double shock_time = detail::json_double(req, "shock_time", times[max_mag_idx]);
    const std::size_t pre_win = static_cast<std::size_t>(
        std::max(1, detail::json_int(req, "pre_window", 5)));
    const std::size_t post_win = static_cast<std::size_t>(
        std::max(2, detail::json_int(req, "post_window", 15)));

    // Partition indices before and at/after shock_time.
    std::size_t split = 0;
    while (split < m_st && st_times[split] < shock_time - 1e-12) ++split;
    if (split == 0) split = 1;
    if (split >= m_st) split = m_st - 1;

    const std::size_t pre_lo = (split > pre_win) ? (split - pre_win) : 0;
    std::vector<double> pre_vals(
        state.begin() + static_cast<std::ptrdiff_t>(pre_lo),
        state.begin() + static_cast<std::ptrdiff_t>(split));
    const double pre_base = klimax::psr::detail::median_of_copy(pre_vals);

    const std::size_t post_hi = std::min(m_st, split + post_win);
    const std::size_t peak_scan_hi = std::min(post_hi, split + 3);
    std::size_t peak_idx = split;
    double best_abs = -1.0;
    for (std::size_t k = split; k < peak_scan_hi; ++k) {
      const double dev = std::fabs(state[k] - pre_base);
      if (dev > best_abs) {
        best_abs = dev;
        peak_idx = k;
      }
    }
    const double delta_c = state[peak_idx] - pre_base;
    const double sgn = (delta_c >= 0.0) ? 1.0 : -1.0;
    const double abs_dc = std::fabs(delta_c);

    // Weighted log-linear exponential decay fit y(dt) = |Delta_c| * exp(-gamma * dt).
    double sw = 0.0, st_w = 0.0, sy_w = 0.0;
    std::vector<double> fit_dt, fit_ly, fit_w;
    double integrated_excess = 0.0;
    for (std::size_t k = peak_idx; k < post_hi; ++k) {
      const double y = sgn * (state[k] - pre_base);
      if (k > peak_idx) {
        const double y_prev = sgn * (state[k - 1] - pre_base);
        const double dt_seg = std::max(0.0, st_times[k] - st_times[k - 1]);
        integrated_excess += 0.5 * (std::max(0.0, y_prev) + std::max(0.0, y)) * dt_seg;
      }
      if (abs_dc > 1e-12 && y > 0.05 * abs_dc) {
        const double dt = std::max(0.0, st_times[k] - st_times[peak_idx]);
        const double ly = std::log(y);
        const double wt = y;
        fit_dt.push_back(dt);
        fit_ly.push_back(ly);
        fit_w.push_back(wt);
        sw += wt;
        st_w += wt * dt;
        sy_w += wt * ly;
      }
    }
    double decay_rate = 0.0;
    if (fit_dt.size() >= 2 && sw > 1e-15) {
      const double mt = st_w / sw;
      const double my = sy_w / sw;
      double num = 0.0, den = 0.0;
      for (std::size_t i = 0; i < fit_dt.size(); ++i) {
        const double d_t = fit_dt[i] - mt;
        num += fit_w[i] * d_t * (fit_ly[i] - my);
        den += fit_w[i] * d_t * d_t;
      }
      if (den > 1e-15) {
        decay_rate = std::max(0.0, -(num / den));
      }
    }
    const bool has_half_life = (decay_rate > 1e-9);
    const double half_life = has_half_life ? (std::numbers::ln2 / decay_rate) : 0.0;

    shock_j.set("evaluated", Json(true));
    shock_j.set("shock_time", detail::finite_num(shock_time));
    shock_j.set("pre_shock_baseline", detail::finite_num(pre_base));
    shock_j.set("jump_magnitude_delta_c", detail::finite_num(delta_c));
    shock_j.set("abs_jump_magnitude", detail::finite_num(abs_dc));
    shock_j.set("decay_rate_gamma", detail::finite_num(decay_rate));
    shock_j.set("has_finite_half_life", Json(has_half_life));
    shock_j.set("decay_half_life", detail::finite_num(half_life));
    shock_j.set("integrated_excess_susceptibility", detail::finite_num(integrated_excess));
  } else {
    shock_j.set("evaluated", Json(false));
  }

  // Geodesic causal-set propagation cone counts via physis::spacetime::CausalSet<3> + haversine_km.
  Json cset_j = Json::object();
  if (has_latlon || has_xy) {
    const double c_prop = detail::json_double(req, "propagation_speed_km_per_unit_time", 50.0);
    if (c_prop <= 0.0) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_i_impulsive_events: propagation_speed_km_per_unit_time must be > 0");
    }
    std::vector<double> px(n, 0.0), py(n, 0.0);
    if (has_latlon) {
      double mlat = 0.0, mlon = 0.0;
      for (std::size_t i = 0; i < n; ++i) {
        mlat += lat[i];
        mlon += lon[i];
      }
      mlat /= static_cast<double>(n);
      mlon /= static_cast<double>(n);
      constexpr double kDegToRad = std::numbers::pi / 180.0;
      const double cos_lat = std::cos(mlat * kDegToRad);
      for (std::size_t i = 0; i < n; ++i) {
        px[i] = (lon[i] - mlon) * kDegToRad * ploke::multilayer::kEarthMeanRadiusKm * cos_lat;
        py[i] = (lat[i] - mlat) * kDegToRad * ploke::multilayer::kEarthMeanRadiusKm;
      }
    } else {
      px = xk;
      py = yk;
    }

    const double t0_ref = times.front();
    std::vector<physis::spacetime::Event<3>> evs(n);
    for (std::size_t i = 0; i < n; ++i) {
      evs[i] = {c_prop * (times[i] - t0_ref), px[i], py[i]};
    }
    const physis::spacetime::CausalSet<3> cset(evs);
    const auto links = cset.links();
    const double ord_frac = cset.ordering_fraction();
    const double mm_dim = physis::spacetime::myrheim_meyer_dimension(ord_frac);

    std::vector<int> future_cones(n, 0);
    std::vector<int> geo_cones(n, 0);
    int max_cone = 0;
    double sum_cone = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      int cnt = 0;
      int gcnt = 0;
      for (std::size_t j = i + 1; j < n; ++j) {
        if (cset.precedes(i, j)) ++cnt;
        if (has_latlon) {
          const double dt = times[j] - times[i];
          if (dt > 0.0) {
            const double d_km = ploke::multilayer::haversine_km(lat[i], lon[i], lat[j], lon[j]);
            if (d_km <= c_prop * dt + 1e-9) ++gcnt;
          }
        } else {
          gcnt = cnt;
        }
      }
      future_cones[i] = cnt;
      geo_cones[i] = gcnt;
      max_cone = std::max(max_cone, cnt);
      sum_cone += static_cast<double>(cnt);
    }

    cset_j.set("evaluated", Json(true));
    cset_j.set("propagation_speed_km_per_unit_time", detail::finite_num(c_prop));
    cset_j.set("causal_relations_count", Json(static_cast<double>(cset.relations())));
    cset_j.set("causal_links_count", Json(static_cast<double>(links.size())));
    cset_j.set("ordering_fraction", detail::finite_num(ord_frac));
    cset_j.set("longest_causal_chain", Json(static_cast<double>(cset.longest_chain())));
    cset_j.set("myrheim_meyer_dimension", detail::finite_num(mm_dim));
    cset_j.set("max_future_cone_count", Json(static_cast<double>(max_cone)));
    cset_j.set("mean_future_cone_count", detail::finite_num(sum_cone / static_cast<double>(n)));
    cset_j.set("future_cone_counts", detail::to_json_int_vec(future_cones));
    cset_j.set("geodesic_future_cone_counts", detail::to_json_int_vec(geo_cones));
  } else {
    cset_j.set("evaluated", Json(false));
    cset_j.set("causal_relations_count", Json(0.0));
    cset_j.set("causal_links_count", Json(0.0));
  }

  // Mandatory Geophysical Scientific Honesty attestation block.
  const std::string h_norm = detail::normalize_token(hazard_type);
  const bool is_solid_earth = (h_norm == "seismic" || h_norm == "earthquake" ||
                               h_norm == "volcanic" || h_norm == "volcano" ||
                               h_norm == "tsunami");
  Json honesty = Json::object();
  honesty.set("atmospheric_earthquake_prediction_claimed", Json(false));
  honesty.set("earthquake_mainshock_prediction_refused", Json(true));
  honesty.set("solid_earth_catalog_mode", Json(is_solid_earth));
  honesty.set("permitted_analytical_roles",
              Json::array({Json("event_to_state_shock_forcing"),
                           Json("post_seismic_hydro_landslide_susceptibility"),
                           Json("standalone_catalog_hawkes_etas_vs_poisson")}));
  honesty.set("retained_null", Json(fit.retained_null));

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("hazard_class", Json("Class_I_Impulsive_Events"));
  out.set("hazard_type", Json(hazard_type));
  out.set("hawkes_etas", std::move(hawkes_j));
  out.set("event_to_state_shock", std::move(shock_j));
  out.set("causal_set_propagation", std::move(cset_j));
  out.set("geophysical_honesty", std::move(honesty));
  out.set("retained_null", Json(fit.retained_null));
  out.set("firewall", detail::hydro_firewall_to_json(fw));
  return out;
}

// ============================================================================
// 5. Operation 3: analyze_class_ii_persistent_states
// ============================================================================

inline Json op_analyze_class_ii_persistent_states(const Json& req) {
  const auto fw = detail::enforce_hydro_firewall(req, HydroPurposeMode::AnticipatoryReservoirOperation);

  if (!req.has("channels") || !req["channels"].is_array()) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_ii_persistent_states: missing 2D array 'channels'");
  }
  const auto raw_channels = detail::parse_double_matrix(req["channels"], "channels");
  std::size_t t_len = 0;
  if (!klimax::psr::detail::channels_valid(raw_channels, t_len) || t_len < 16) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_ii_persistent_states: channels must be rectangular finite with T >= 16");
  }
  const std::size_t q = raw_channels.size();

  const int default_train = std::max(8, static_cast<int>((t_len * 2) / 3));
  const int train_end_i = detail::json_int(req, "train_end", default_train);
  if (train_end_i < 4 || static_cast<std::size_t>(train_end_i) > t_len) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_ii_persistent_states: train_end must be in [4, T]");
  }
  const std::size_t train_end = static_cast<std::size_t>(train_end_i);
  const bool robust_mad = detail::json_bool(req, "robust_mad", true);
  const bool deseasonalize = detail::json_bool(req, "deseasonalize", false);
  const int period = std::max(1, detail::json_int(req, "period", 12));

  std::vector<int> season_indices(t_len, 0);
  if (req.has("season_indices") && req["season_indices"].is_array()) {
    season_indices = detail::parse_int_vec(req["season_indices"], "season_indices");
    if (season_indices.size() != t_len) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_ii_persistent_states: season_indices length mismatch");
    }
  } else {
    for (std::size_t t = 0; t < t_len; ++t) {
      season_indices[t] = static_cast<int>(t % static_cast<std::size_t>(period));
    }
  }

  std::vector<std::vector<double>> norm_ch;
  if (deseasonalize) {
    norm_ch = detail::compute_causal_seasonal_anomalies(
                  raw_channels, season_indices, train_end, robust_mad, 2)
                  .anomalies;
  } else {
    norm_ch = klimax::psr::standardize_channels_causal(raw_channels, train_end, robust_mad);
  }

  const std::size_t emb_dim = static_cast<std::size_t>(
      std::clamp(detail::json_int(req, "embedding_dim", 2), 1, 5));
  const std::size_t emb_tau = static_cast<std::size_t>(
      std::clamp(detail::json_int(req, "embedding_tau", 1), 1, 6));
  const double rr_target = std::clamp(detail::json_double(req, "rr_target", 0.15), 0.02, 0.5);
  const std::size_t csd_window = static_cast<std::size_t>(
      std::clamp(detail::json_int(req, "csd_window", static_cast<int>(std::max<std::size_t>(6, t_len / 3))),
                 4, static_cast<int>(t_len)));
  const int n_surr = std::clamp(detail::json_int(req, "n_surrogates", 19), 5, 200);
  const std::uint64_t seed = detail::json_u64(req, "seed", 20261202ULL);
  const double alpha_sig = std::clamp(detail::json_double(req, "significance_alpha", 0.05), 1e-4, 0.5);

  std::vector<double> damage_series(t_len, 0.0);
  if (req.has("damage_series") && req["damage_series"].is_array()) {
    damage_series = detail::parse_double_vec(req["damage_series"], "damage_series");
    if (damage_series.size() != t_len) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_ii_persistent_states: damage_series length mismatch");
    }
  } else {
    double acc = 0.0;
    for (std::size_t t = 0; t < t_len; ++t) {
      double s_norm = 0.0;
      for (std::size_t c = 0; c < q; ++c) s_norm += norm_ch[c][t] * norm_ch[c][t];
      acc += std::sqrt(s_norm / static_cast<double>(q));
      damage_series[t] = acc;
    }
  }

  // Helper evaluating all Class II PSR + Cycles + TDA observables on a Q x T anomaly matrix.
  struct ClassIIEval {
    klimax::psr::RqaMetrics rqa;
    klimax::psr::DivergenceMetrics ftle;
    klimax::psr::CcmMatrixResult ccm;
    klimax::psr::StageBMetrics stage_b;
    klimax::psr::ClassicalCsdMetrics csd;
    klimax::cycles::TrajectorySnowballReport snowball;
    double petermann_factor = 1.0;
    double normality_defect = 0.0;
    detail::TdaSummary tda;
    double levy_norm = 0.0;
    double nonlinear_persistence_stat = 0.0;
    double increment_asymmetry = 0.0;
  };

  auto eval_class_ii = [&](const std::vector<std::vector<double>>& ch,
                           const std::vector<double>& dmg,
                           bool full_surr_snowball,
                           bool compute_tda) -> ClassIIEval {
    ClassIIEval ev;
    const std::size_t qc = ch.size();
    const std::size_t tc = ch[0].size();
    const std::vector<std::size_t> dims(qc, emb_dim);
    const std::vector<std::size_t> taus(qc, emb_tau);
    const auto phi = klimax::psr::multivariate_takens_embed(ch, dims, taus);

    ev.rqa = klimax::psr::compute_rqa(phi, rr_target, 2, 2);
    ev.ftle = klimax::psr::compute_rosenstein_ftle(phi, 1, std::min<std::size_t>(3, std::max<std::size_t>(2, phi.n_points / 5)));
    const std::size_t ccm_d = (tc >= 18) ? 2 : 1;
    ev.ccm = klimax::psr::compute_ccm_matrix(ch, ccm_d, 1);
    ev.stage_b = klimax::psr::compute_stage_b_local_dynamics(phi, 1e-2);
    ev.csd = klimax::psr::compute_classical_csd(ch, std::min(csd_window, tc));

    // Cycles: Signed Levy area, loop-conditioned secular drift, and Petermann K_P.
    std::vector<std::vector<double>> X_rows;
    std::vector<double> D_rows;
    if (qc >= 2) {
      X_rows.assign(tc, std::vector<double>(qc, 0.0));
      for (std::size_t t = 0; t < tc; ++t) {
        for (std::size_t c = 0; c < qc; ++c) X_rows[t][c] = ch[c][t];
      }
      D_rows = dmg;
    } else {
      X_rows.assign(phi.n_points, std::vector<double>(std::max<std::size_t>(2, phi.dim), 0.0));
      D_rows.assign(phi.n_points, 0.0);
      for (std::size_t k = 0; k < phi.n_points; ++k) {
        for (std::size_t c = 0; c < phi.dim; ++c) X_rows[k][c] = phi.at(k, c);
        D_rows[k] = dmg[phi.time_offset + k];
      }
    }
    klimax::cycles::TrajectorySnowballConfig scfg;
    scfg.dt = 1.0;
    scfg.n_surrogates = full_surr_snowball ? std::max(49, n_surr * 2) : 0;
    scfg.seed = seed ^ 0xA5A5A5A5ULL;
    scfg.min_loop_length = std::clamp<int>(static_cast<int>(X_rows.size() / 6), 4, 12);
    ev.snowball = klimax::cycles::detect_trajectory_snowball(X_rows, D_rows, scfg);

    const std::size_t d_hol = X_rows.empty() ? 2 : X_rows[0].size();
    const double norm_den = std::max(
        1.0, static_cast<double>(std::max<std::size_t>(1, X_rows.size() - 1)) *
                 std::sqrt(static_cast<double>(d_hol * (d_hol > 1 ? d_hol - 1 : 1))));
    ev.levy_norm = ev.snowball.ok ? (ev.snowball.circulation_frobenius / norm_den) : 0.0;

    auto [kp, ndef] = detail::compute_petermann_and_normality_defect(ch, 0.05);
    ev.petermann_factor = kp;
    ev.normality_defect = ndef;

    if (compute_tda) {
      ev.tda = detail::compute_tda_h1_summary(phi, 24);
    }

    // Time-reversal increment asymmetry: mean_c |E[(dx_c)^3]| / Var(dx_c)^{3/2}.
    double asym_sum = 0.0;
    for (std::size_t c = 0; c < qc; ++c) {
      if (tc < 4) continue;
      double m1 = 0.0;
      for (std::size_t t = 0; t + 1 < tc; ++t) m1 += (ch[c][t + 1] - ch[c][t]);
      m1 /= static_cast<double>(tc - 1);
      double m2 = 0.0, m3 = 0.0;
      for (std::size_t t = 0; t + 1 < tc; ++t) {
        const double d = (ch[c][t + 1] - ch[c][t]) - m1;
        m2 += d * d;
        m3 += d * d * d;
      }
      m2 /= static_cast<double>(tc - 1);
      m3 /= static_cast<double>(tc - 1);
      if (m2 > 1e-18) asym_sum += std::fabs(m3) / std::pow(m2, 1.5);
    }
    ev.increment_asymmetry = asym_sum / static_cast<double>(qc);

    // Composite nonlinear regime persistence statistic (sensitive to laminarity/trapping,
    // SINDy nonlinear coupling, variance-ratio nonstationarity, CCM coupling, and H1 structure).
    const double tt_norm =
        (phi.n_points > 1) ? (ev.rqa.trapping_time / static_cast<double>(phi.n_points)) : 0.0;
    const double vr_term = std::log1p(std::clamp(ev.csd.max_var_ratio, 0.0, 100.0));
    ev.nonlinear_persistence_stat =
        ev.rqa.laminarity + 0.5 * tt_norm + 1.5 * ev.stage_b.sindy_nonlinear_energy +
        0.5 * vr_term + 0.5 * std::max(0.0, ev.ccm.mean_offdiag_slope) +
        0.5 * ev.tda.max_lifetime_h1_norm;
    return ev;
  };

  // Automatic AMI lag and Cao/FNN dimension diagnostics on primary channel.
  const auto ami_sel = klimax::psr::select_lag_ami(norm_ch[0], std::min<std::size_t>(8, t_len / 4), 8);
  const auto dim_sel = klimax::psr::select_dim_cao_fnn(norm_ch[0], ami_sel.optimal_lag, 4);

  const auto obs = eval_class_ii(norm_ch, damage_series, true, true);

  // ==========================================================================
  // Null 1: Seasonally stratified multivariate Prichard-Theiler IAAFT surrogates
  // ==========================================================================
  const auto iaaft_surrs = klimax::psr::generate_multivariate_iaaft(
      norm_ch, static_cast<std::size_t>(n_surr), seed, 40);
  int ge_iaaft = 0;
  double sum_iaaft = 0.0, sum2_iaaft = 0.0;
  for (std::size_t s = 0; s < iaaft_surrs.size(); ++s) {
    const auto se = eval_class_ii(iaaft_surrs[s], damage_series, false, true);
    const double val = se.nonlinear_persistence_stat;
    sum_iaaft += val;
    sum2_iaaft += val * val;
    if (val >= obs.nonlinear_persistence_stat - 1e-12) ++ge_iaaft;
  }
  const double mean_iaaft = sum_iaaft / static_cast<double>(iaaft_surrs.size());
  const double std_iaaft = std::sqrt(
      std::max(0.0, sum2_iaaft / static_cast<double>(iaaft_surrs.size()) - mean_iaaft * mean_iaaft));
  const double p_iaaft =
      static_cast<double>(ge_iaaft + 1) / static_cast<double>(iaaft_surrs.size() + 1);
  const double z_iaaft =
      (std_iaaft > 1e-12) ? ((obs.nonlinear_persistence_stat - mean_iaaft) / std_iaaft) : 0.0;

  // ==========================================================================
  // Null 2: Block time-reversal surrogates (klimax::psr + klimax::cycles)
  // ==========================================================================
  const std::size_t rev_block = std::max<std::size_t>(4, t_len / 5);
  const auto rev_surrs = klimax::psr::generate_block_time_reversed(
      norm_ch, rev_block, static_cast<std::size_t>(n_surr), seed ^ 0x13579BDFULL);
  int ge_asym = 0;
  for (std::size_t s = 0; s < rev_surrs.size(); ++s) {
    // Evaluate signed increment skewness reversal sensitivity (block-reversed vs observed).
    double rev_levy = 0.0;
    if (q >= 2) {
      std::vector<std::vector<double>> Xr(t_len, std::vector<double>(q, 0.0));
      for (std::size_t t = 0; t < t_len; ++t) {
        for (std::size_t c = 0; c < q; ++c) Xr[t][c] = rev_surrs[s][c][t];
      }
      std::vector<std::vector<double>> Zr, Ar;
      klimax::cycles::detail::standardize_trajectory(Xr, Zr);
      rev_levy = klimax::cycles::detail::compute_levy_area_matrix(Zr, Ar) /
                 std::max(1.0, static_cast<double>(t_len - 1) * std::sqrt(static_cast<double>(q * (q - 1))));
    }
    // Check whether reversed block trajectory retains as much oriented circulation.
    if (s > 0 && rev_levy >= obs.levy_norm - 1e-12) ++ge_asym;
  }
  const double p_rev_block_circ =
      (rev_surrs.size() > 1)
          ? (static_cast<double>(ge_asym + 1) / static_cast<double>(rev_surrs.size()))
          : 1.0;
  const double p_time_rev = std::min(
      1.0, 2.0 * std::min(obs.snowball.p_value_circulation, obs.snowball.p_value_secular_drift));

  // ==========================================================================
  // Null 3: Seasonal red-noise AR(1) surrogates (multivariate Cholesky innovations)
  // ==========================================================================
  std::vector<double> phi_ar1(q, 0.0);
  std::vector<std::vector<double>> resid(q, std::vector<double>(t_len - 1, 0.0));
  for (std::size_t c = 0; c < q; ++c) {
    std::vector<double> a(norm_ch[c].begin(), norm_ch[c].end() - 1);
    std::vector<double> b(norm_ch[c].begin() + 1, norm_ch[c].end());
    phi_ar1[c] = std::clamp(klimax::psr::detail::pearson_corr(a, b), -0.96, 0.96);
    for (std::size_t t = 0; t + 1 < t_len; ++t) {
      resid[c][t] = norm_ch[c][t + 1] - phi_ar1[c] * norm_ch[c][t];
    }
  }
  std::vector<std::vector<double>> cov(q, std::vector<double>(q, 0.0));
  for (std::size_t i = 0; i < q; ++i) {
    for (std::size_t j = i; j < q; ++j) {
      double acc = 0.0;
      for (std::size_t t = 0; t + 1 < t_len; ++t) acc += resid[i][t] * resid[j][t];
      const double val = acc / static_cast<double>(std::max<std::size_t>(1, t_len - 1));
      cov[i][j] = val;
      cov[j][i] = val;
    }
    cov[i][i] += 1e-6;
  }
  // Cholesky factor L of residual covariance.
  std::vector<std::vector<double>> L_chol(q, std::vector<double>(q, 0.0));
  bool chol_ok = true;
  for (std::size_t i = 0; i < q && chol_ok; ++i) {
    for (std::size_t j = 0; j <= i; ++j) {
      double s = cov[i][j];
      for (std::size_t k = 0; k < j; ++k) s -= L_chol[i][k] * L_chol[j][k];
      if (i == j) {
        if (s <= 1e-15) {
          chol_ok = false;
          break;
        }
        L_chol[i][j] = std::sqrt(s);
      } else {
        L_chol[i][j] = s / L_chol[j][j];
      }
    }
  }
  if (!chol_ok) {
    L_chol.assign(q, std::vector<double>(q, 0.0));
    for (std::size_t i = 0; i < q; ++i) L_chol[i][i] = std::sqrt(std::max(1e-6, cov[i][i]));
  }

  klimax::cycles::Xoshiro256StarStar ar_rng(seed ^ 0x2468ACE1ULL);
  int ge_ar1 = 0;
  double sum_ar1 = 0.0, sum2_ar1 = 0.0;
  std::vector<std::vector<double>> ar_ch(q, std::vector<double>(t_len, 0.0));
  std::vector<double> z_draw(q, 0.0);
  for (int s = 0; s < n_surr; ++s) {
    for (std::size_t c = 0; c < q; ++c) ar_ch[c][0] = norm_ch[c][0];
    for (std::size_t t = 1; t < t_len; ++t) {
      for (std::size_t c = 0; c < q; ++c) z_draw[c] = detail::sample_normal(ar_rng);
      for (std::size_t c = 0; c < q; ++c) {
        double eps = 0.0;
        for (std::size_t j = 0; j <= c; ++j) eps += L_chol[c][j] * z_draw[j];
        ar_ch[c][t] = phi_ar1[c] * ar_ch[c][t - 1] + eps;
      }
    }
    const auto se = eval_class_ii(ar_ch, damage_series, false, true);
    const double val = se.nonlinear_persistence_stat;
    sum_ar1 += val;
    sum2_ar1 += val * val;
    if (val >= obs.nonlinear_persistence_stat - 1e-12) ++ge_ar1;
  }
  const double mean_ar1 = sum_ar1 / static_cast<double>(n_surr);
  const double std_ar1 = std::sqrt(std::max(0.0, sum2_ar1 / static_cast<double>(n_surr) - mean_ar1 * mean_ar1));
  const double p_ar1 = static_cast<double>(ge_ar1 + 1) / static_cast<double>(n_surr + 1);
  const double z_ar1 = (std_ar1 > 1e-12) ? ((obs.nonlinear_persistence_stat - mean_ar1) / std_ar1) : 0.0;

  // ==========================================================================
  // Null 4: Reversible non-crisis control comparator
  // ==========================================================================
  std::string ctrl_source = "internal_reversible_symmetrized";
  std::vector<std::vector<double>> ctrl_ch(q, std::vector<double>(t_len, 0.0));
  if (req.has("control_channels") && req["control_channels"].is_array()) {
    const auto raw_ctrl = detail::parse_double_matrix(req["control_channels"], "control_channels");
    std::size_t tc = 0;
    if (!klimax::psr::detail::channels_valid(raw_ctrl, tc) || raw_ctrl.size() != q || tc < 12) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_ii_persistent_states: invalid control_channels");
    }
    ctrl_ch = klimax::psr::standardize_channels_causal(raw_ctrl, tc, robust_mad);
    ctrl_source = "user_provided";
  } else {
    // Palindromic time-symmetrized reversible trajectory (strict zero Levy circulation).
    for (std::size_t c = 0; c < q; ++c) {
      for (std::size_t t = 0; t < t_len; ++t) {
        ctrl_ch[c][t] = 0.5 * (norm_ch[c][t] + norm_ch[c][t_len - 1 - t]);
      }
    }
  }
  std::vector<double> ctrl_dmg(ctrl_ch[0].size(), 0.0);
  const auto ctrl_eval = eval_class_ii(ctrl_ch, ctrl_dmg, false, true);
  const double ctrl_delta = obs.nonlinear_persistence_stat - ctrl_eval.nonlinear_persistence_stat;
  const double ctrl_levy_delta = obs.levy_norm - ctrl_eval.levy_norm;
  const bool beats_ctrl = (ctrl_delta > 0.05) || (ctrl_levy_delta > 0.05);

  const bool beats_iaaft = (p_iaaft <= alpha_sig);
  const bool beats_time_rev = (p_time_rev <= alpha_sig);
  const bool beats_ar1 = (p_ar1 <= alpha_sig);
  const bool retained_null = !((beats_iaaft && beats_ar1) || (beats_time_rev && beats_ar1));

  // Serialize comprehensive Class II diagnostics.
  Json psr_j = Json::object();
  psr_j.set("ami_optimal_lag", Json(static_cast<double>(ami_sel.optimal_lag)));
  psr_j.set("cao_fnn_optimal_dim", Json(static_cast<double>(dim_sel.optimal_dim)));
  psr_j.set("rqa_recurrence_rate", detail::finite_num(obs.rqa.recurrence_rate));
  psr_j.set("rqa_determinism", detail::finite_num(obs.rqa.determinism));
  psr_j.set("rqa_laminarity", detail::finite_num(obs.rqa.laminarity));
  psr_j.set("rqa_trapping_time", detail::finite_num(obs.rqa.trapping_time));
  psr_j.set("rqa_diag_entropy", detail::finite_num(obs.rqa.diag_entropy));
  psr_j.set("ftle_rosenstein", detail::finite_num(obs.ftle.ftle));
  psr_j.set("local_dim_ratio", detail::finite_num(obs.ftle.local_dim_ratio));
  psr_j.set("ccm_mean_offdiag_rho", detail::finite_num(obs.ccm.mean_offdiag_rho));
  psr_j.set("ccm_mean_offdiag_slope", detail::finite_num(obs.ccm.mean_offdiag_slope));
  psr_j.set("stage_b_tangent_spectral_radius", detail::finite_num(obs.stage_b.tangent_spectral_radius));
  psr_j.set("stage_b_tangent_non_normality", detail::finite_num(obs.stage_b.tangent_non_normality));
  psr_j.set("stage_b_sindy_residual_norm", detail::finite_num(obs.stage_b.sindy_residual_norm));
  psr_j.set("stage_b_sindy_nonlinear_energy", detail::finite_num(obs.stage_b.sindy_nonlinear_energy));
  psr_j.set("stage_b_edmd_slow_eigenvalue", detail::finite_num(obs.stage_b.edmd_slow_eigenvalue));
  psr_j.set("stage_b_edmd_spectral_gap", detail::finite_num(obs.stage_b.edmd_spectral_gap));
  psr_j.set("csd_max_ar1", detail::finite_num(obs.csd.max_ar1));
  psr_j.set("csd_max_var_ratio", detail::finite_num(obs.csd.max_var_ratio));
  psr_j.set("csd_max_abs_skew", detail::finite_num(obs.csd.max_abs_skew));

  Json cyc_j = Json::object();
  cyc_j.set("levy_circulation_frobenius", detail::finite_num(obs.snowball.circulation_frobenius));
  cyc_j.set("levy_circulation_norm", detail::finite_num(obs.levy_norm));
  cyc_j.set("dominant_plane_area", detail::finite_num(obs.snowball.dominant_plane_area));
  cyc_j.set("dominant_winding_angle", detail::finite_num(obs.snowball.dominant_winding_angle));
  cyc_j.set("n_detected_loops", Json(static_cast<double>(obs.snowball.n_loops)));
  cyc_j.set("mean_loop_damage_delta", detail::finite_num(obs.snowball.mean_loop_damage_delta));
  cyc_j.set("damage_rate_per_time", detail::finite_num(obs.snowball.damage_rate_per_time));
  cyc_j.set("petermann_factor", detail::finite_num(obs.petermann_factor));
  cyc_j.set("normality_defect", detail::finite_num(obs.normality_defect));

  Json tda_j = Json::object();
  tda_j.set("total_persistence_h0", detail::finite_num(obs.tda.total_persistence_h0));
  tda_j.set("total_persistence_h1", detail::finite_num(obs.tda.total_persistence_h1));
  tda_j.set("max_lifetime_h1", detail::finite_num(obs.tda.max_lifetime_h1));
  tda_j.set("max_lifetime_h1_norm", detail::finite_num(obs.tda.max_lifetime_h1_norm));
  tda_j.set("persistence_entropy_h0", detail::finite_num(obs.tda.persistence_entropy_h0));
  tda_j.set("persistence_entropy_h1", detail::finite_num(obs.tda.persistence_entropy_h1));
  tda_j.set("n_h1_bars", Json(static_cast<double>(obs.tda.n_h1_bars)));
  tda_j.set("w1_h1_early_vs_late", detail::finite_num(obs.tda.w1_h1_early_vs_late));

  Json nulls_j = Json::object();
  nulls_j.set("n_surrogates", Json(static_cast<double>(n_surr)));
  nulls_j.set("observed_nonlinear_persistence_stat", detail::finite_num(obs.nonlinear_persistence_stat));
  nulls_j.set("seasonal_iaaft_mean", detail::finite_num(mean_iaaft));
  nulls_j.set("seasonal_iaaft_std", detail::finite_num(std_iaaft));
  nulls_j.set("p_value_seasonal_iaaft", detail::finite_num(p_iaaft));
  nulls_j.set("z_score_seasonal_iaaft", detail::finite_num(z_iaaft));
  nulls_j.set("rejected_seasonal_iaaft", Json(beats_iaaft));
  nulls_j.set("p_value_time_reversal_circulation", detail::finite_num(obs.snowball.p_value_circulation));
  nulls_j.set("p_value_time_reversal_drift", detail::finite_num(obs.snowball.p_value_secular_drift));
  nulls_j.set("p_value_block_reversed_levy", detail::finite_num(p_rev_block_circ));
  nulls_j.set("p_value_time_reversal", detail::finite_num(p_time_rev));
  nulls_j.set("rejected_time_reversal", Json(beats_time_rev));
  nulls_j.set("red_noise_ar1_mean", detail::finite_num(mean_ar1));
  nulls_j.set("red_noise_ar1_std", detail::finite_num(std_ar1));
  nulls_j.set("p_value_red_noise_ar1", detail::finite_num(p_ar1));
  nulls_j.set("z_score_red_noise_ar1", detail::finite_num(z_ar1));
  nulls_j.set("rejected_red_noise_ar1", Json(beats_ar1));
  nulls_j.set("reversible_control_source", Json(ctrl_source));
  nulls_j.set("reversible_control_stat", detail::finite_num(ctrl_eval.nonlinear_persistence_stat));
  nulls_j.set("reversible_control_delta", detail::finite_num(ctrl_delta));
  nulls_j.set("reversible_control_levy_delta", detail::finite_num(ctrl_levy_delta));
  nulls_j.set("beats_reversible_control", Json(beats_ctrl));

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("hazard_class", Json("Class_II_Persistent_States"));
  out.set("n_channels", Json(static_cast<double>(q)));
  out.set("n_times", Json(static_cast<double>(t_len)));
  out.set("train_end", Json(static_cast<double>(train_end)));
  out.set("psr_metrics", std::move(psr_j));
  out.set("cycle_holonomy", std::move(cyc_j));
  out.set("tda_persistence", std::move(tda_j));
  out.set("null_surrogates", std::move(nulls_j));
  out.set("retained_null", Json(retained_null));
  out.set("firewall", detail::hydro_firewall_to_json(fw));
  return out;
}

// ============================================================================
// 6. Operation 4: analyze_class_iii_secular_drift
// ============================================================================

inline Json op_analyze_class_iii_secular_drift(const Json& req) {
  const auto fw = detail::enforce_hydro_firewall(req, HydroPurposeMode::SolidarityAdaptationPlanning);

  // Extract empirical secular drift velocity ||lambda_dot|| if drift_channels / drift_series provided.
  bool has_empirical_series = false;
  std::vector<double> channel_theil_sen;
  std::vector<double> channel_ols;
  std::vector<double> channel_se;
  double drift_velocity_norm = 0.0;
  double primary_drift_rate = 0.0;
  double drift_uncertainty = 0.0;
  double mk_z = 0.0;
  double mk_p_two = 1.0;

  std::vector<std::vector<double>> dch;
  if (req.has("drift_channels") && req["drift_channels"].is_array()) {
    dch = detail::parse_double_matrix(req["drift_channels"], "drift_channels");
  } else if (req.has("drift_series") && req["drift_series"].is_array()) {
    dch.push_back(detail::parse_double_vec(req["drift_series"], "drift_series"));
  }

  if (!dch.empty()) {
    std::size_t td = 0;
    if (!klimax::psr::detail::channels_valid(dch, td) || td < 4) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_iii_secular_drift: drift series must be rectangular finite with T >= 4");
    }
    has_empirical_series = true;
    std::vector<double> ts(td, 0.0);
    if (req.has("timestamps") && req["timestamps"].is_array()) {
      ts = detail::parse_double_vec(req["timestamps"], "timestamps");
      if (ts.size() != td) {
        throw std::invalid_argument(
            "science::hydro_criticality::analyze_class_iii_secular_drift: timestamps length mismatch");
      }
    } else {
      for (std::size_t i = 0; i < td; ++i) ts[i] = static_cast<double>(i);
    }

    double sum_sq = 0.0;
    double se_sq = 0.0;
    for (std::size_t c = 0; c < dch.size(); ++c) {
      const double ts_slope = detail::compute_theil_sen_slope(ts, dch[c]);
      double ols_s = 0.0, ols_b = 0.0, ols_se = 0.0;
      detail::compute_ols_trend(ts, dch[c], ols_s, ols_b, ols_se);
      channel_theil_sen.push_back(ts_slope);
      channel_ols.push_back(ols_s);
      channel_se.push_back(ols_se);
      sum_sq += ts_slope * ts_slope;
      se_sq += ols_se * ols_se;
    }
    drift_velocity_norm = std::sqrt(std::max(0.0, sum_sq));
    primary_drift_rate = channel_theil_sen[0];
    drift_uncertainty = std::sqrt(std::max(0.0, se_sq));
    auto [z_mk, p_mk] = detail::compute_mann_kendall(dch[0]);
    mk_z = z_mk;
    mk_p_two = p_mk;
  }

  const double forcing_scale = detail::json_double(req, "forcing_scale", 1.0);
  if (forcing_scale <= 0.0) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_iii_secular_drift: forcing_scale must be > 0");
  }

  double eff_ramp_rate = 0.0;
  if (req.has("ramp_rate") && !req["ramp_rate"].is_null()) {
    eff_ramp_rate = detail::json_double(req, "ramp_rate", 0.2);
    if (!has_empirical_series) {
      drift_velocity_norm = eff_ramp_rate;
      primary_drift_rate = eff_ramp_rate;
    }
  } else if (has_empirical_series) {
    eff_ramp_rate = std::max(1e-6, drift_velocity_norm * forcing_scale);
  } else {
    eff_ramp_rate = 0.2;
    drift_velocity_norm = 0.2;
    primary_drift_rate = 0.2;
  }
  if (eff_ramp_rate <= 0.0) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_iii_secular_drift: ramp_rate must be > 0");
  }

  const double unc_override = detail::json_double(req, "drift_rate_uncertainty", -1.0);
  if (unc_override >= 0.0) {
    drift_uncertainty = unc_override;
  }

  // Compose climate::rtipping::analyze_rate_induced_tipping directly.
  climate::rtipping::RateTippingConfig rcfg;
  const std::string model_str =
      detail::json_string(req, "rtipping_model", "ShiftedQuadraticBasin");
  const std::string m_norm = detail::normalize_token(model_str);
  if (m_norm == "compostbomb") {
    rcfg.model = climate::rtipping::RateTippingModel::CompostBomb;
  } else if (m_norm == "shifteddoublewell" || m_norm == "doublewell") {
    rcfg.model = climate::rtipping::RateTippingModel::ShiftedDoubleWell;
  } else if (m_norm == "amocrateramp" || m_norm == "amoc") {
    rcfg.model = climate::rtipping::RateTippingModel::AmocRateRamp;
  } else {
    rcfg.model = climate::rtipping::RateTippingModel::ShiftedQuadraticBasin;
  }

  rcfg.ramp_rate = eff_ramp_rate;
  rcfg.lambda_start = detail::json_double(req, "lambda_start", 0.0);
  rcfg.lambda_end = detail::json_double(
      req, "lambda_end",
      (rcfg.model == climate::rtipping::RateTippingModel::AmocRateRamp) ? 1.0 : 4.0);
  rcfg.qb_tau = detail::json_double(req, "qb_tau", 1.0);
  rcfg.qb_alpha = detail::json_double(req, "qb_alpha", 0.5);
  rcfg.dw_tau = detail::json_double(req, "dw_tau", 1.0);
  rcfg.dw_mu0 = detail::json_double(req, "dw_mu0", 0.0);
  rcfg.cb_epsilon = detail::json_double(req, "cb_epsilon", 0.05);
  rcfg.cb_alpha = detail::json_double(req, "cb_alpha", 0.65);
  rcfg.cb_pi = detail::json_double(req, "cb_pi", 1.0);
  rcfg.dt = detail::json_double(req, "dt", 0.02);
  rcfg.post_ramp_relax_time = detail::json_double(req, "post_ramp_relax_time", 20.0);

  const auto rrep = climate::rtipping::analyze_rate_induced_tipping(rcfg, 1e-6);
  if (!rrep.ok) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_iii_secular_drift: invalid climate::rtipping parameters");
  }

  const double critical_rate_margin =
      (rrep.has_critical_rate && std::isfinite(rrep.r_crit)) ? (1.0 - rrep.safety_margin_ratio) : 1.0;

  double overshoot_prob = 0.0;
  if (rrep.has_critical_rate && std::isfinite(rrep.r_crit) && rrep.r_crit > 1e-12) {
    const double sigma_eff = std::max(drift_uncertainty, 0.08 * rrep.r_crit);
    const double z = (rrep.r_crit - eff_ramp_rate) / (std::sqrt(2.0) * sigma_eff);
    overshoot_prob = std::clamp(0.5 * std::erfc(z), 0.0, 1.0);
  }

  const char* rtip_status_str = "SafeTracking";
  if (rrep.status == climate::rtipping::RateTippingStatus::NearRateThreshold) {
    rtip_status_str = "NearRateThreshold";
  } else if (rrep.status == climate::rtipping::RateTippingStatus::RateTipped) {
    rtip_status_str = "RateTipped";
  }

  // Optional exact analytical reference r_crit for ShiftedQuadraticBasin / ShiftedDoubleWell.
  double exact_analytic_r_crit = std::numeric_limits<double>::quiet_NaN();
  if (rcfg.model == climate::rtipping::RateTippingModel::ShiftedQuadraticBasin) {
    exact_analytic_r_crit = climate::rtipping::compute_exact_quadratic_r_crit(
        rcfg.qb_alpha, rcfg.qb_tau, rcfg.lambda_end - rcfg.lambda_start);
  } else if (rcfg.model == climate::rtipping::RateTippingModel::ShiftedDoubleWell) {
    exact_analytic_r_crit = climate::rtipping::compute_exact_double_well_r_crit_infinite(
        rcfg.dw_tau, rcfg.dw_mu0);
  }

  // Compose climate::adaptation::evaluate_adaptation_timescales directly.
  climate::adaptation::AdaptationTimescaleParams ap;
  ap.hazard_rate = detail::json_double(req, "hazard_rate", eff_ramp_rate);
  ap.phase_transition_distance = detail::json_double(req, "phase_transition_distance", 1.5);
  ap.tau_recognition = detail::json_double(req, "tau_recognition", 2.0);
  ap.tau_governance = detail::json_double(req, "tau_governance", 4.0);
  ap.tau_build = detail::json_double(req, "tau_build", 8.0);
  ap.r_safe = detail::json_double(req, "r_safe", 0.75);
  ap.exponential_growth_rate = detail::json_double(req, "exponential_growth_rate", 0.0);

  const auto arep = climate::adaptation::evaluate_adaptation_timescales(ap);
  if (!arep.ok) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_iii_secular_drift: invalid climate::adaptation parameters");
  }

  const char* regime_str = "ProactiveBuffer";
  switch (arep.regime) {
    case climate::adaptation::ResilienceRegime::ProactiveBuffer:
      regime_str = "ProactiveBuffer";
      break;
    case climate::adaptation::ResilienceRegime::MarginalTracking:
      regime_str = "MarginalTracking";
      break;
    case climate::adaptation::ResilienceRegime::AdaptationLagLockIn:
      regime_str = "AdaptationLagLockIn";
      break;
    case climate::adaptation::ResilienceRegime::IrreversibleRunawayGap:
      regime_str = "IrreversibleRunawayGap";
      break;
  }

  const double dapp_window_years = arep.tau_phase - arep.tau_adapt;
  const bool dapp_locked_in = (arep.adaptation_lag_ratio >= 1.0);

  Json rtip_j = Json::object();
  rtip_j.set("model", Json(model_str));
  rtip_j.set("ramp_rate", detail::finite_num(eff_ramp_rate));
  rtip_j.set("has_critical_rate", Json(rrep.has_critical_rate));
  rtip_j.set("r_crit", detail::finite_or_null(rrep.r_crit));
  rtip_j.set("exact_analytic_r_crit", detail::finite_or_null(exact_analytic_r_crit));
  rtip_j.set("safety_margin_ratio", detail::finite_num(rrep.safety_margin_ratio));
  rtip_j.set("critical_rate_margin", detail::finite_num(critical_rate_margin));
  rtip_j.set("overshoot_probability", detail::finite_num(overshoot_prob));
  rtip_j.set("status", Json(rtip_status_str));
  rtip_j.set("tipped", Json(rrep.tipped));
  rtip_j.set("zero_static_bifurcation_verified", Json(rrep.zero_static_bifurcation_verified));
  rtip_j.set("peak_pullback_lag", detail::finite_num(rrep.peak_pullback_lag));
  rtip_j.set("final_pullback_lag", detail::finite_num(rrep.final_pullback_lag));
  rtip_j.set("model_relaxation_tau", detail::finite_num(rrep.model_relaxation_tau));
  rtip_j.set("max_safe_forcing_rate", detail::finite_num(rrep.max_safe_forcing_rate));
  rtip_j.set("escape_time",
             rrep.escape_time.has_value() ? detail::finite_num(*rrep.escape_time) : Json(nullptr));

  Json adapt_j = Json::object();
  adapt_j.set("tau_install", detail::finite_num(arep.tau_adapt));
  adapt_j.set("tau_tip", detail::finite_num(arep.tau_phase));
  adapt_j.set("adaptation_time_ratio", detail::finite_num(arep.adaptation_lag_ratio));
  adapt_j.set("tracking_deficit", detail::finite_num(arep.tracking_deficit));
  adapt_j.set("normalized_tracking_deficit", detail::finite_num(arep.normalized_tracking_deficit));
  adapt_j.set("resilience_regime", Json(regime_str));
  adapt_j.set("dapp_lock_in_window_years", detail::finite_num(dapp_window_years));
  adapt_j.set("dapp_locked_in", Json(dapp_locked_in));
  adapt_j.set("dapp_safe_ceiling_years", detail::finite_num(arep.tau_adapt_safe_ceiling));
  adapt_j.set("required_tau_reduction", detail::finite_num(arep.required_tau_reduction));
  adapt_j.set("required_forcing_slowdown_factor",
              detail::finite_num(arep.required_forcing_slowdown_factor));

  if (detail::json_bool(req, "run_ratchet_simulation", false)) {
    climate::adaptation::AdaptationRatchetParams rp;
    rp.hazard_rate = ap.hazard_rate;
    rp.tau_recognition = ap.tau_recognition;
    rp.tau_governance = ap.tau_governance;
    rp.tau_build = ap.tau_build;
    rp.t_end = detail::json_double(req, "ratchet_t_end", 35.0);
    const auto rsim = climate::adaptation::simulate_adaptation_ratchet(rp);
    if (rsim.ok) {
      Json rj = Json::object();
      rj.set("entered_snowball_trap", Json(rsim.entered_snowball_trap));
      rj.set("buffer_exhausted", Json(rsim.buffer_exhausted));
      rj.set("total_cumulative_damage", detail::finite_num(rsim.total_cumulative_damage));
      rj.set("mean_ratchet_ratio", detail::finite_num(rsim.mean_ratchet_ratio));
      rj.set("min_buffer", detail::finite_num(rsim.min_B));
      rj.set("levy_circulation_HB", detail::finite_num(rsim.levy_circulation_HB));
      adapt_j.set("ratchet_simulation", std::move(rj));
    }
  }

  Json drift_j = Json::object();
  drift_j.set("empirical_series_provided", Json(has_empirical_series));
  drift_j.set("drift_velocity_norm", detail::finite_num(drift_velocity_norm));
  drift_j.set("primary_drift_rate", detail::finite_num(primary_drift_rate));
  drift_j.set("drift_rate_uncertainty", detail::finite_num(drift_uncertainty));
  drift_j.set("mann_kendall_z", detail::finite_num(mk_z));
  drift_j.set("mann_kendall_p_two_sided", detail::finite_num(mk_p_two));
  if (has_empirical_series) {
    drift_j.set("channel_theil_sen_slopes", detail::to_json_vec(channel_theil_sen));
    drift_j.set("channel_ols_slopes", detail::to_json_vec(channel_ols));
    drift_j.set("channel_slope_se", detail::to_json_vec(channel_se));
  }

  const bool retained_null =
      (!rrep.tipped && rrep.safety_margin_ratio < 0.8 && arep.adaptation_lag_ratio < 0.5 &&
       (!has_empirical_series || mk_p_two > 0.05));

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("hazard_class", Json("Class_III_Secular_Drift"));
  out.set("drift_estimation", std::move(drift_j));
  out.set("rate_induced_tipping", std::move(rtip_j));
  out.set("adaptation_dapp", std::move(adapt_j));
  out.set("retained_null", Json(retained_null));
  out.set("firewall", detail::hydro_firewall_to_json(fw));
  return out;
}

// ============================================================================
// 7. Operation 5: analyze_class_iv_oscillatory_cycles
// ============================================================================

inline Json op_analyze_class_iv_oscillatory_cycles(const Json& req) {
  const auto fw = detail::enforce_hydro_firewall(req, HydroPurposeMode::AnticipatoryReservoirOperation);

  if (!req.has("oscillators") || !req["oscillators"].is_array()) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_iv_oscillatory_cycles: missing 2D array 'oscillators'");
  }
  const auto osc = detail::parse_double_matrix(req["oscillators"], "oscillators");
  std::size_t t_len = 0;
  if (!klimax::psr::detail::channels_valid(osc, t_len) || osc.size() < 2 || t_len < 16) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_iv_oscillatory_cycles: need >= 2 oscillators with T >= 16");
  }
  const std::size_t K = osc.size();

  const int req_p = std::clamp(detail::json_int(req, "harmonic_p", 1), 1, 8);
  const int req_q = std::clamp(detail::json_int(req, "harmonic_q", 1), 1, 8);
  const int n_surr = std::clamp(detail::json_int(req, "n_surrogates", 99), 9, 500);
  const std::uint64_t seed = detail::json_u64(req, "seed", 20261202ULL);
  const double alpha_sig = std::clamp(detail::json_double(req, "significance_alpha", 0.05), 1e-4, 0.5);
  const std::size_t default_trim = (t_len >= 24) ? std::min<std::size_t>(2, t_len / 10) : 0;
  const std::size_t edge_trim = static_cast<std::size_t>(
      std::clamp(detail::json_int(req, "edge_trim", static_cast<int>(default_trim)),
                 0, static_cast<int>(t_len / 4)));
  const std::size_t t0 = edge_trim;
  const std::size_t t1 = t_len - edge_trim;

  const klimax::psr::detail::RealDftPlan plan(t_len);
  std::vector<std::vector<double>> x_cen(K), hilb(K), phase(K), amp(K);
  std::vector<double> mean_omega(K, 0.0);

  for (std::size_t c = 0; c < K; ++c) {
    detail::compute_analytic_signal(osc[c], plan, x_cen[c], hilb[c], phase[c], amp[c]);
    double om_sum = 0.0;
    for (std::size_t t = t0; t + 1 < t1; ++t) {
      om_sum += klimax::cycles::detail::wrap_angle_pi(phase[c][t + 1] - phase[c][t]);
    }
    mean_omega[c] = (t1 > t0 + 1) ? (om_sum / static_cast<double>(t1 - t0 - 1)) : 0.0;
  }

  // Candidate rational Arnold-tongue ratios (p, q).
  std::vector<std::pair<int, int>> tongue_ratios = {
      {1, 1}, {1, 2}, {2, 1}, {1, 3}, {3, 1}, {2, 3}, {3, 2}};
  if (std::find(tongue_ratios.begin(), tongue_ratios.end(), std::make_pair(req_p, req_q)) ==
      tongue_ratios.end()) {
    tongue_ratios.emplace_back(req_p, req_q);
  }

  struct PhaseSyncMetrics {
    std::vector<std::vector<double>> plv_mat;
    std::vector<std::vector<double>> arnold_mat;
    double mean_plv = 0.0;
    double max_plv = 0.0;
    double mean_coincidence = 0.0;
    double mean_arnold = 0.0;
    double max_arnold = 0.0;
    double kuramoto_r = 0.0;
    int best_p = 1;
    int best_q = 1;
    double best_detuning = 0.0;
  };

  auto eval_sync = [&](const std::vector<std::vector<double>>& ph,
                       const std::vector<double>& om) -> PhaseSyncMetrics {
    PhaseSyncMetrics m;
    m.plv_mat.assign(K, std::vector<double>(K, 1.0));
    m.arnold_mat.assign(K, std::vector<double>(K, 1.0));
    double plv_sum = 0.0, coin_sum = 0.0, arn_sum = 0.0;
    std::size_t pair_cnt = 0;

    for (std::size_t a = 0; a < K; ++a) {
      for (std::size_t b = a + 1; b < K; ++b) {
        auto [plv_ab, coin_ab] = detail::compute_plv_and_coincidence(ph[a], ph[b], req_p, req_q, t0, t1);
        m.plv_mat[a][b] = m.plv_mat[b][a] = plv_ab;
        plv_sum += plv_ab;
        coin_sum += coin_ab;
        m.max_plv = std::max(m.max_plv, plv_ab);

        double best_arn_ab = 0.0;
        int bp_ab = req_p, bq_ab = req_q;
        double bdet_ab = 0.0;
        const double om_den = std::max(std::fabs(om[a]) + std::fabs(om[b]), 1e-9);
        for (const auto& [pp, qq] : tongue_ratios) {
          auto [plv_pq, unused_c] = detail::compute_plv_and_coincidence(ph[a], ph[b], pp, qq, t0, t1);
          (void)unused_c;
          const double det = std::fabs(static_cast<double>(qq) * om[a] -
                                       static_cast<double>(pp) * om[b]) / om_den;
          const double score = plv_pq * std::exp(-2.0 * det);
          if (score > best_arn_ab) {
            best_arn_ab = score;
            bp_ab = pp;
            bq_ab = qq;
            bdet_ab = det;
          }
        }
        m.arnold_mat[a][b] = m.arnold_mat[b][a] = best_arn_ab;
        arn_sum += best_arn_ab;
        if (best_arn_ab > m.max_arnold) {
          m.max_arnold = best_arn_ab;
          m.best_p = bp_ab;
          m.best_q = bq_ab;
          m.best_detuning = bdet_ab;
        }
        ++pair_cnt;
      }
    }
    if (pair_cnt > 0) {
      m.mean_plv = plv_sum / static_cast<double>(pair_cnt);
      m.mean_coincidence = coin_sum / static_cast<double>(pair_cnt);
      m.mean_arnold = arn_sum / static_cast<double>(pair_cnt);
    }

    // Kuramoto global order parameter R_bar = mean_t | (1/K) sum_c exp(i theta_c(t)) |.
    double r_sum = 0.0;
    for (std::size_t t = t0; t < t1; ++t) {
      double cx = 0.0, cy = 0.0;
      for (std::size_t c = 0; c < K; ++c) {
        cx += std::cos(ph[c][t]);
        cy += std::sin(ph[c][t]);
      }
      r_sum += std::hypot(cx, cy) / static_cast<double>(K);
    }
    m.kuramoto_r = (t1 > t0) ? (r_sum / static_cast<double>(t1 - t0)) : 0.0;
    return m;
  };

  const auto obs_sync = eval_sync(phase, mean_omega);

  // Pancharatnam geometric phase alignment over normalized analytic states psi(t) in C^K.
  using cdouble = std::complex<double>;
  std::vector<std::vector<cdouble>> psi(t1 - t0, std::vector<cdouble>(K, {0.0, 0.0}));
  for (std::size_t idx = 0; idx < t1 - t0; ++idx) {
    const std::size_t t = t0 + idx;
    double norm2 = 0.0;
    for (std::size_t c = 0; c < K; ++c) {
      psi[idx][c] = cdouble{x_cen[c][t], hilb[c][t]};
      norm2 += std::norm(psi[idx][c]);
    }
    const double nrm = std::sqrt(std::max(norm2, 1e-30));
    for (std::size_t c = 0; c < K; ++c) psi[idx][c] /= nrm;
  }

  double pb_phase_acc = 0.0;
  double log_coh_acc = 0.0;
  std::size_t pb_steps = 0;
  const std::size_t n_psi = psi.size();
  for (std::size_t i = 0; i < n_psi; ++i) {
    const std::size_t j = (i + 1) % n_psi;
    cdouble ov{0.0, 0.0};
    for (std::size_t c = 0; c < K; ++c) ov += std::conj(psi[i][c]) * psi[j][c];
    const double mag = std::abs(ov);
    if (mag > 1e-12) {
      pb_phase_acc += std::arg(ov);
      log_coh_acc += std::log(std::clamp(mag, 1e-12, 1.0));
      ++pb_steps;
    }
  }
  const double pancharatnam_phase = klimax::cycles::detail::wrap_angle_pi(pb_phase_acc);
  const double pancharatnam_coherence =
      (pb_steps > 0) ? std::exp(log_coh_acc / static_cast<double>(pb_steps)) : 0.0;

  // Compose klimax::cycles::analyze_nonhermitian_holonomy on complex cross-cycle transfer loop.
  const std::size_t dm_h = std::min<std::size_t>(K, 4);
  klimax::cycles::NonHermitianHolonomyConfig hcfg;
  hcfg.dim = static_cast<int>(dm_h);
  hcfg.cycle_period = 1.0;
  hcfg.max_transient_powers = 4;
  const std::size_t n_segs = 3;
  for (std::size_t seg = 0; seg < n_segs; ++seg) {
    const std::size_t s_lo = (seg * n_psi) / n_segs;
    const std::size_t s_hi = std::max(s_lo + 1, ((seg + 1) * n_psi) / n_segs);
    klimax::cycles::EdgeTransferMatrix em;
    em.real_data.assign(dm_h * dm_h, 0.0);
    em.imag_data.assign(dm_h * dm_h, 0.0);
    const double inv_len = 1.0 / static_cast<double>(s_hi - s_lo);
    for (std::size_t t = s_lo; t < s_hi; ++t) {
      for (std::size_t a = 0; a < dm_h; ++a) {
        for (std::size_t b = 0; b < dm_h; ++b) {
          const cdouble val = psi[t][a] * std::conj(psi[t][b]) * inv_len;
          em.real_data[a * dm_h + b] += val.real();
          em.imag_data[a * dm_h + b] += val.imag();
        }
      }
    }
    for (std::size_t a = 0; a < dm_h; ++a) em.real_data[a * dm_h + a] += 0.25;
    hcfg.edges.push_back(std::move(em));
  }
  const auto hol = klimax::cycles::analyze_nonhermitian_holonomy(hcfg);

  // Phase-randomized circular-shift null test (independent lags preserving auto-spectra).
  klimax::cycles::Xoshiro256StarStar rng(seed);
  const std::size_t min_shift = std::max<std::size_t>(1, t_len / 10);
  const std::size_t shift_span = (t_len > 2 * min_shift) ? (t_len - 2 * min_shift) : 1;

  int ge_plv = 0, ge_arn = 0, ge_coin = 0;
  double sum_plv = 0.0, sum2_plv = 0.0, sum_arn = 0.0;
  std::vector<std::vector<double>> shift_ph(K, std::vector<double>(t_len, 0.0));
  shift_ph[0] = phase[0];

  for (int s = 0; s < n_surr; ++s) {
    for (std::size_t c = 1; c < K; ++c) {
      const std::size_t lag = min_shift + rng.next_index(shift_span);
      for (std::size_t t = 0; t < t_len; ++t) {
        shift_ph[c][t] = phase[c][(t + lag) % t_len];
      }
    }
    const auto sm = eval_sync(shift_ph, mean_omega);
    sum_plv += sm.mean_plv;
    sum2_plv += sm.mean_plv * sm.mean_plv;
    sum_arn += sm.mean_arnold;
    if (sm.mean_plv >= obs_sync.mean_plv - 1e-12) ++ge_plv;
    if (sm.mean_arnold >= obs_sync.mean_arnold - 1e-12) ++ge_arn;
    if (std::fabs(sm.mean_coincidence) >= std::fabs(obs_sync.mean_coincidence) - 1e-12) ++ge_coin;
  }

  // Independent Fourier phase-randomized surrogates via RealDftPlan (per-channel random phases).
  const std::size_t n_bins = plan.n_bins;
  const bool even_n = (t_len % 2 == 0);
  const std::size_t k_end = even_n ? (n_bins - 1) : n_bins;
  std::vector<std::vector<klimax::psr::detail::cdouble>> base_spec(K);
  for (std::size_t c = 0; c < K; ++c) plan.forward(x_cen[c], base_spec[c]);

  int ge_pr_plv = 0;
  std::vector<klimax::psr::detail::cdouble> rot_spec(n_bins);
  std::vector<double> tmp_sig(t_len), tmp_c, tmp_h, tmp_a;
  std::vector<std::vector<double>> pr_ph(K);
  for (int s = 0; s < n_surr; ++s) {
    for (std::size_t c = 0; c < K; ++c) {
      rot_spec[0] = base_spec[c][0];
      for (std::size_t k = 1; k < k_end; ++k) {
        const double ang = rng.next_uniform() * 2.0 * std::numbers::pi;
        rot_spec[k] = base_spec[c][k] * klimax::psr::detail::cdouble{std::cos(ang), std::sin(ang)};
      }
      if (even_n) {
        const double nyq_s = ((rng.next_u64() & 1ULL) == 0ULL) ? 1.0 : -1.0;
        rot_spec[n_bins - 1] = base_spec[c][n_bins - 1] * nyq_s;
      }
      plan.inverse(rot_spec, tmp_sig);
      detail::compute_analytic_signal(tmp_sig, plan, tmp_c, tmp_h, pr_ph[c], tmp_a);
    }
    const auto sm = eval_sync(pr_ph, mean_omega);
    if (sm.mean_plv >= obs_sync.mean_plv - 1e-12) ++ge_pr_plv;
  }

  const double mean_null_plv = sum_plv / static_cast<double>(n_surr);
  const double std_null_plv = std::sqrt(
      std::max(0.0, sum2_plv / static_cast<double>(n_surr) - mean_null_plv * mean_null_plv));
  const double p_plv = static_cast<double>(ge_plv + 1) / static_cast<double>(n_surr + 1);
  const double z_plv = (std_null_plv > 1e-12) ? ((obs_sync.mean_plv - mean_null_plv) / std_null_plv) : 0.0;
  const double p_arn = static_cast<double>(ge_arn + 1) / static_cast<double>(n_surr + 1);
  const double p_coin = static_cast<double>(ge_coin + 1) / static_cast<double>(n_surr + 1);
  const double p_pr_plv = static_cast<double>(ge_pr_plv + 1) / static_cast<double>(n_surr + 1);

  const bool retained_null = (p_plv > alpha_sig) && (p_arn > alpha_sig);

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("hazard_class", Json("Class_IV_Oscillatory_Cycles"));
  out.set("n_oscillators", Json(static_cast<double>(K)));
  out.set("n_times", Json(static_cast<double>(t_len)));
  out.set("harmonic_p", Json(static_cast<double>(req_p)));
  out.set("harmonic_q", Json(static_cast<double>(req_q)));
  out.set("mean_instantaneous_frequencies", detail::to_json_vec(mean_omega));
  out.set("plv_matrix", detail::to_json_matrix(obs_sync.plv_mat));
  out.set("mean_plv", detail::finite_num(obs_sync.mean_plv));
  out.set("max_plv", detail::finite_num(obs_sync.max_plv));
  out.set("mean_phase_coincidence", detail::finite_num(obs_sync.mean_coincidence));
  out.set("kuramoto_order_r", detail::finite_num(obs_sync.kuramoto_r));
  out.set("arnold_tongue_matrix", detail::to_json_matrix(obs_sync.arnold_mat));
  out.set("mean_arnold_tongue_index", detail::finite_num(obs_sync.mean_arnold));
  out.set("max_arnold_tongue_index", detail::finite_num(obs_sync.max_arnold));
  out.set("dominant_harmonic_p", Json(static_cast<double>(obs_sync.best_p)));
  out.set("dominant_harmonic_q", Json(static_cast<double>(obs_sync.best_q)));
  out.set("dominant_frequency_detuning", detail::finite_num(obs_sync.best_detuning));
  out.set("pancharatnam_phase", detail::finite_num(pancharatnam_phase));
  out.set("pancharatnam_step_coherence", detail::finite_num(pancharatnam_coherence));
  out.set("holonomy_pancharatnam_phase",
          detail::finite_num(hol.ok ? hol.pancharatnam_phase : 0.0));
  out.set("holonomy_petermann_factor",
          detail::finite_num(hol.ok ? hol.petermann_factor : 1.0));

  Json nulls_j = Json::object();
  nulls_j.set("n_surrogates", Json(static_cast<double>(n_surr)));
  nulls_j.set("circular_shift_null_mean_plv", detail::finite_num(mean_null_plv));
  nulls_j.set("circular_shift_null_std_plv", detail::finite_num(std_null_plv));
  nulls_j.set("circular_shift_null_mean_arnold",
              detail::finite_num(sum_arn / static_cast<double>(n_surr)));
  nulls_j.set("p_value_circular_shift_plv", detail::finite_num(p_plv));
  nulls_j.set("z_score_circular_shift_plv", detail::finite_num(z_plv));
  nulls_j.set("p_value_circular_shift_arnold", detail::finite_num(p_arn));
  nulls_j.set("p_value_circular_shift_coincidence", detail::finite_num(p_coin));
  nulls_j.set("p_value_phase_randomized_plv", detail::finite_num(p_pr_plv));
  out.set("null_surrogates", std::move(nulls_j));
  out.set("retained_null", Json(retained_null));
  out.set("firewall", detail::hydro_firewall_to_json(fw));
  return out;
}

// ============================================================================
// 8. Operation 6: analyze_class_v_compound_whiplash
// ============================================================================

inline Json op_analyze_class_v_compound_whiplash(const Json& req) {
  const auto fw = detail::enforce_hydro_firewall(req, HydroPurposeMode::MunicipalWaterResilience);

  std::vector<std::vector<double>> state_ch;
  if (req.has("state_channels") && req["state_channels"].is_array()) {
    state_ch = detail::parse_double_matrix(req["state_channels"], "state_channels");
  } else if (req.has("state_series") && req["state_series"].is_array()) {
    state_ch.push_back(detail::parse_double_vec(req["state_series"], "state_series"));
  } else {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_v_compound_whiplash: require 'state_channels' or 'state_series'");
  }

  std::size_t t_len = 0;
  if (!klimax::psr::detail::channels_valid(state_ch, t_len) || t_len < 10) {
    throw std::invalid_argument(
        "science::hydro_criticality::analyze_class_v_compound_whiplash: state_channels must be rectangular finite with T >= 10");
  }
  const std::size_t Q = state_ch.size();

  const double whip_thresh = std::max(0.1, detail::json_double(req, "whiplash_threshold", 1.0));
  const std::size_t whip_max_win = static_cast<std::size_t>(std::clamp(
      detail::json_int(req, "whiplash_max_window",
                       static_cast<int>(std::min<std::size_t>(12, std::max<std::size_t>(3, t_len / 4)))),
      1, static_cast<int>(t_len - 1)));
  const double tail_thresh = std::max(0.25, detail::json_double(req, "tail_threshold", 1.25));
  const bool multi_two_sided = detail::json_bool(req, "multivariate_two_sided", false);
  const int n_surr = std::clamp(detail::json_int(req, "n_surrogates", 99), 9, 500);
  const std::uint64_t seed = detail::json_u64(req, "seed", 20261202ULL);
  const double alpha_sig = std::clamp(detail::json_double(req, "significance_alpha", 0.05), 1e-4, 0.5);

  // Standardized copies for cross-driver comparisons (keeping raw channel 0 for SPI/SPEI whiplash).
  const auto z_ch = klimax::psr::standardize_channels_causal(state_ch, t_len, false);

  // Preconditioning state u(t) for Type 1 (state-conditioned Hawkes intensity).
  std::vector<double> pre_raw;
  if (req.has("precondition_series") && req["precondition_series"].is_array()) {
    pre_raw = detail::parse_double_vec(req["precondition_series"], "precondition_series");
    if (pre_raw.size() != t_len) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_v_compound_whiplash: precondition_series length mismatch");
    }
  } else {
    pre_raw = state_ch[0];
  }
  const auto pre_z_vec = klimax::psr::standardize_channels_causal({pre_raw}, t_len, false)[0];
  std::vector<double> u_pre(t_len, 0.0);
  for (std::size_t t = 0; t < t_len; ++t) u_pre[t] = std::clamp(pre_z_vec[t], -4.5, 4.5);

  std::vector<double> ev_times;
  if (req.has("event_times") && req["event_times"].is_array()) {
    ev_times = detail::parse_double_vec(req["event_times"], "event_times");
    std::sort(ev_times.begin(), ev_times.end());
  }

  // ==========================================================================
  // Type 1: Preconditioned Compound Events (State-Conditioned Hawkes MLE)
  //   lambda_c(t | S(t)) = mu0 * exp(beta_S * u(t)) + K * sum_{t_j < t} beta * exp(-beta*(t - t_j))
  // ==========================================================================
  Json type1_j = Json::object();
  double beta_state_hat = 0.0;
  double llr_state_cond = 0.0;
  double p_state_cond = 1.0;
  double state_amp_ratio = 1.0;
  double mean_cond_lam = 0.0;
  double peak_cond_lam = 0.0;
  double obs_event_state_mean = 0.0;
  double cond_branching = 0.0;

  auto state_at_time = [&](double t_val) -> double {
    const double clamped = std::clamp(t_val, 0.0, static_cast<double>(t_len - 1));
    const std::size_t idx = static_cast<std::size_t>(std::floor(clamped + 1e-12));
    return u_pre[std::min(idx, t_len - 1)];
  };

  if (!ev_times.empty()) {
    const std::size_t ne = ev_times.size();
    const double T_obs = static_cast<double>(t_len);
    std::vector<double> u_ev(ne, 0.0);
    for (std::size_t i = 0; i < ne; ++i) {
      u_ev[i] = state_at_time(ev_times[i]);
      obs_event_state_mean += u_ev[i];
    }
    obs_event_state_mean /= static_cast<double>(ne);

    // Exact log-likelihood evaluator for state-conditioned Hawkes at (beta_S, K, beta_dec).
    auto solve_cond = [&](double b_s, double b_dec, double& mu0_out, double& K_out) -> double {
      double int_exp = 0.0;
      for (std::size_t t = 0; t < t_len; ++t) int_exp += std::exp(b_s * u_pre[t]);
      int_exp = std::max(int_exp, 1e-12);

      double comp_K = 0.0;
      std::vector<double> exc(ne, 0.0);
      double R = 0.0;
      for (std::size_t i = 0; i < ne; ++i) {
        if (i > 0) {
          const double dt = std::max(0.0, ev_times[i] - ev_times[i - 1]);
          R = std::exp(-b_dec * dt) * (R + 1.0);
        }
        exc[i] = b_dec * R;
        const double rem = std::max(0.0, T_obs - ev_times[i]);
        comp_K += -std::expm1(-b_dec * rem);
      }

      double mu0 = static_cast<double>(ne) / int_exp;
      double K = (comp_K > 1e-12 && ne >= 4) ? 0.2 : 0.0;
      for (int it = 0; it < 25; ++it) {
        double s_bg = 0.0, s_tr = 0.0;
        for (std::size_t i = 0; i < ne; ++i) {
          const double base_i = mu0 * std::exp(b_s * u_ev[i]);
          const double lam = base_i + K * exc[i];
          const double p_bg = (lam > 1e-300) ? (base_i / lam) : 1.0;
          s_bg += p_bg;
          s_tr += (1.0 - p_bg);
        }
        mu0 = std::max(1e-12, s_bg / int_exp);
        K = (comp_K > 1e-12) ? std::clamp(s_tr / comp_K, 0.0, 0.95) : 0.0;
      }
      double ll = -(mu0 * int_exp + K * comp_K);
      for (std::size_t i = 0; i < ne; ++i) {
        const double lam = mu0 * std::exp(b_s * u_ev[i]) + K * exc[i];
        if (!std::isfinite(lam) || lam <= 1e-300) return -1e300;
        ll += std::log(lam);
      }
      mu0_out = mu0;
      K_out = K;
      return ll;
    };

    // Unconditioned null (beta_S == 0).
    double best_ll_uncond = -1e300;
    const std::array<double, 5> b_grid = {0.1, 0.35, 1.0, 2.5, 6.0};
    for (double bd : b_grid) {
      double m0 = 0.0, Kc = 0.0;
      const double ll = solve_cond(0.0, bd, m0, Kc);
      if (ll > best_ll_uncond) best_ll_uncond = ll;
    }

    // Conditioned MLE over beta_S in [-2.2, 2.2] and decay grid.
    double best_ll_cond = best_ll_uncond;
    double best_bs = 0.0;
    double best_bd = 1.0;
    double best_mu0 = static_cast<double>(ne) / T_obs;
    double best_K = 0.0;
    for (int ibs = -11; ibs <= 11; ++ibs) {
      const double bs = 0.2 * static_cast<double>(ibs);
      for (double bd : b_grid) {
        double m0 = 0.0, Kc = 0.0;
        const double ll = solve_cond(bs, bd, m0, Kc);
        if (ll > best_ll_cond) {
          best_ll_cond = ll;
          best_bs = bs;
          best_bd = bd;
          best_mu0 = m0;
          best_K = Kc;
        }
      }
    }
    // Fine coordinate polish on beta_S.
    double step_bs = 0.1;
    for (int it = 0; it < 8; ++it) {
      bool imp = false;
      for (double sgn : {-1.0, 1.0}) {
        const double cand = std::clamp(best_bs + sgn * step_bs, -3.0, 3.0);
        double m0 = 0.0, Kc = 0.0;
        const double ll = solve_cond(cand, best_bd, m0, Kc);
        if (ll > best_ll_cond + 1e-9) {
          best_ll_cond = ll;
          best_bs = cand;
          best_mu0 = m0;
          best_K = Kc;
          imp = true;
        }
      }
      if (!imp) step_bs *= 0.5;
    }

    beta_state_hat = best_bs;
    cond_branching = best_K;
    llr_state_cond = std::max(0.0, 2.0 * (best_ll_cond - best_ll_uncond));
    p_state_cond = detail::chi2_sf(llr_state_cond, 1);

    std::vector<double> u_sorted = u_pre;
    std::sort(u_sorted.begin(), u_sorted.end());
    const double iqr_u = detail::quantile_sorted(u_sorted, 0.75) - detail::quantile_sorted(u_sorted, 0.25);
    state_amp_ratio = std::exp(std::clamp(beta_state_hat * std::max(iqr_u, 1.0), -10.0, 10.0));

    // Evaluate mean & peak conditional intensity across [0, T).
    double sum_lam = 0.0;
    for (std::size_t t = 0; t < t_len; ++t) {
      double exc_t = 0.0;
      const double td = static_cast<double>(t);
      for (double tj : ev_times) {
        if (tj < td) exc_t += best_bd * std::exp(-best_bd * (td - tj));
      }
      const double lam_t = best_mu0 * std::exp(best_bs * u_pre[t]) + best_K * exc_t;
      sum_lam += lam_t;
      peak_cond_lam = std::max(peak_cond_lam, lam_t);
    }
    mean_cond_lam = sum_lam / static_cast<double>(t_len);

    type1_j.set("evaluated", Json(true));
    type1_j.set("n_events", Json(static_cast<double>(ne)));
    type1_j.set("beta_state", detail::finite_num(beta_state_hat));
    type1_j.set("mu0", detail::finite_num(best_mu0));
    type1_j.set("branching_ratio", detail::finite_num(cond_branching));
    type1_j.set("decay_beta", detail::finite_num(best_bd));
    type1_j.set("log_likelihood_conditioned", detail::finite_num(best_ll_cond));
    type1_j.set("log_likelihood_unconditioned", detail::finite_num(best_ll_uncond));
    type1_j.set("state_conditioning_llr", detail::finite_num(llr_state_cond));
    type1_j.set("p_value_state_conditioning", detail::finite_num(p_state_cond));
    type1_j.set("state_amplification_ratio", detail::finite_num(state_amp_ratio));
    type1_j.set("mean_event_precondition_z", detail::finite_num(obs_event_state_mean));
    type1_j.set("mean_conditional_intensity", detail::finite_num(mean_cond_lam));
    type1_j.set("peak_conditional_intensity", detail::finite_num(peak_cond_lam));
  } else {
    type1_j.set("evaluated", Json(false));
    type1_j.set("beta_state", Json(0.0));
    type1_j.set("state_conditioning_llr", Json(0.0));
    type1_j.set("p_value_state_conditioning", Json(1.0));
  }

  // ==========================================================================
  // Type 2: Multivariate Compound Events (concurrent multi-driver tail excess)
  // ==========================================================================
  auto eval_multivariate = [&](const std::vector<std::vector<double>>& zmat)
      -> std::tuple<double, double, double, double> {
    const std::size_t qc = zmat.size();
    const std::size_t tc = zmat[0].size();
    if (qc < 2) return {0.0, 0.0, 1.0, 0.0};
    std::vector<double> marg(qc, 0.0);
    std::size_t joint_cnt = 0;
    for (std::size_t t = 0; t < tc; ++t) {
      std::size_t hits = 0;
      for (std::size_t c = 0; c < qc; ++c) {
        const double v = multi_two_sided ? std::fabs(zmat[c][t]) : zmat[c][t];
        if (v >= tail_thresh) {
          marg[c] += 1.0;
          ++hits;
        }
      }
      if (hits >= 2) ++joint_cnt;
    }
    const double inv_t = 1.0 / static_cast<double>(tc);
    for (double& p : marg) p *= inv_t;
    const double p_obs = static_cast<double>(joint_cnt) * inv_t;

    double p_zero = 1.0;
    for (double p : marg) p_zero *= (1.0 - p);
    double p_one = 0.0;
    for (std::size_t c = 0; c < qc; ++c) {
      double term = marg[c];
      for (std::size_t j = 0; j < qc; ++j) {
        if (j != c) term *= (1.0 - marg[j]);
      }
      p_one += term;
    }
    const double p_indep = std::max(0.0, 1.0 - p_zero - p_one);
    const double amp_ratio = (p_indep > 1e-6) ? (p_obs / p_indep) : (p_obs > 0.0 ? 10.0 : 1.0);

    // Pairwise empirical upper tail dependence lambda_U.
    double lam_sum = 0.0;
    std::size_t p_cnt = 0;
    for (std::size_t a = 0; a < qc; ++a) {
      for (std::size_t b = a + 1; b < qc; ++b) {
        std::size_t na = 0, nb = 0, nab = 0;
        for (std::size_t t = 0; t < tc; ++t) {
          const bool ha = (multi_two_sided ? std::fabs(zmat[a][t]) : zmat[a][t]) >= tail_thresh;
          const bool hb = (multi_two_sided ? std::fabs(zmat[b][t]) : zmat[b][t]) >= tail_thresh;
          if (ha) ++na;
          if (hb) ++nb;
          if (ha && hb) ++nab;
        }
        const double denom = static_cast<double>(std::min(na, nb));
        lam_sum += (denom > 0.0) ? (static_cast<double>(nab) / denom) : 0.0;
        ++p_cnt;
      }
    }
    const double mean_lam_u = (p_cnt > 0) ? (lam_sum / static_cast<double>(p_cnt)) : 0.0;
    return {p_obs, p_indep, amp_ratio, mean_lam_u};
  };

  auto [multi_p_obs, multi_p_indep, multi_amp, multi_lam_u] = eval_multivariate(z_ch);
  Json type2_j = Json::object();
  type2_j.set("evaluated", Json(Q >= 2));
  type2_j.set("n_drivers", Json(static_cast<double>(Q)));
  type2_j.set("tail_threshold", detail::finite_num(tail_thresh));
  type2_j.set("concurrent_tail_rate", detail::finite_num(multi_p_obs));
  type2_j.set("independent_expected_rate", detail::finite_num(multi_p_indep));
  type2_j.set("multivariate_amplification_ratio", detail::finite_num(multi_amp));
  type2_j.set("mean_upper_tail_dependence", detail::finite_num(multi_lam_u));

  // ==========================================================================
  // Type 3: Temporally Compounding Whiplash (Drought-to-Deluge & Rain-on-Snow)
  // ==========================================================================
  struct WhiplashStats {
    int drought_to_deluge_count = 0;
    int deluge_to_drought_count = 0;
    double max_reversal_magnitude = 0.0;
    double mean_reversal_magnitude = 0.0;
    double max_transition_speed = 0.0;
    double mean_transition_speed = 0.0;
    double whiplash_index = 0.0;
  };

  auto eval_whiplash_clean = [&](const std::vector<double>& w) -> WhiplashStats {
    WhiplashStats ws;
    const std::size_t n_w = w.size();
    double sum_mag = 0.0;
    double sum_spd = 0.0;
    int total_ev = 0;
    std::size_t i = 0;
    while (i + 1 < n_w) {
      const bool is_dry = (w[i] <= -whip_thresh);
      const bool is_wet = (w[i] >= whip_thresh);
      if (!is_dry && !is_wet) {
        ++i;
        continue;
      }
      const std::size_t hi = std::min(n_w - 1, i + whip_max_win);
      std::size_t best_j = 0;
      double best_spd = -1.0;
      double best_mag = 0.0;
      bool found = false;
      for (std::size_t j = i + 1; j <= hi; ++j) {
        const bool opp = is_dry ? (w[j] >= whip_thresh) : (w[j] <= -whip_thresh);
        if (opp) {
          const double mag = std::fabs(w[j] - w[i]);
          const double spd = mag / static_cast<double>(j - i);
          if (spd > best_spd) {
            best_spd = spd;
            best_mag = mag;
            best_j = j;
            found = true;
          }
        }
      }
      if (found) {
        if (is_dry) ++ws.drought_to_deluge_count;
        else ++ws.deluge_to_drought_count;
        ws.max_reversal_magnitude = std::max(ws.max_reversal_magnitude, best_mag);
        ws.max_transition_speed = std::max(ws.max_transition_speed, best_spd);
        sum_mag += best_mag;
        sum_spd += best_spd;
        ++total_ev;
        i = best_j;
      } else {
        ++i;
      }
    }
    if (total_ev > 0) {
      ws.mean_reversal_magnitude = sum_mag / static_cast<double>(total_ev);
      ws.mean_transition_speed = sum_spd / static_cast<double>(total_ev);
      ws.whiplash_index = ws.max_reversal_magnitude * std::sqrt(ws.max_transition_speed);
    }
    return ws;
  };
  const auto ws_obs = eval_whiplash_clean(state_ch[0]);

  // Optional Rain-on-Snow whiplash compound index.
  bool has_ros = req.has("snowpack_series") && req["snowpack_series"].is_array() &&
                 req.has("rain_series") && req["rain_series"].is_array();
  std::vector<double> z_swe, z_rain;
  double ros_peak = 0.0, ros_mean = 0.0;
  int ros_events = 0;
  auto eval_ros = [](const std::vector<double>& swe, const std::vector<double>& rain)
      -> std::tuple<double, double, int> {
    const std::size_t nr = std::min(swe.size(), rain.size());
    if (nr < 2) return {0.0, 0.0, 0};
    double pk = 0.0, acc = 0.0;
    int cnt = 0;
    for (std::size_t t = 1; t < nr; ++t) {
      const double r_pos = std::max(0.0, rain[t]);
      const double s_pre = std::max(0.0, swe[t - 1]);
      const double melt = std::max(0.0, swe[t - 1] - swe[t]);
      const double val = r_pos * s_pre * (1.0 + melt);
      pk = std::max(pk, val);
      acc += val;
      if (val > 1.0) ++cnt;
    }
    return {pk, acc / static_cast<double>(nr - 1), cnt};
  };
  if (has_ros) {
    const auto raw_swe = detail::parse_double_vec(req["snowpack_series"], "snowpack_series");
    const auto raw_rain = detail::parse_double_vec(req["rain_series"], "rain_series");
    if (raw_swe.size() != t_len || raw_rain.size() != t_len) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_v_compound_whiplash: snowpack/rain length mismatch");
    }
    const auto z_sr = klimax::psr::standardize_channels_causal({raw_swe, raw_rain}, t_len, false);
    z_swe = z_sr[0];
    z_rain = z_sr[1];
    auto [pk, mn, ec] = eval_ros(z_swe, z_rain);
    ros_peak = pk;
    ros_mean = mn;
    ros_events = ec;
  }

  Json type3_j = Json::object();
  type3_j.set("whiplash_threshold", detail::finite_num(whip_thresh));
  type3_j.set("whiplash_max_window", Json(static_cast<double>(whip_max_win)));
  type3_j.set("drought_to_deluge_count", Json(static_cast<double>(ws_obs.drought_to_deluge_count)));
  type3_j.set("deluge_to_drought_count", Json(static_cast<double>(ws_obs.deluge_to_drought_count)));
  type3_j.set("total_whiplash_transitions",
              Json(static_cast<double>(ws_obs.drought_to_deluge_count + ws_obs.deluge_to_drought_count)));
  type3_j.set("max_reversal_magnitude", detail::finite_num(ws_obs.max_reversal_magnitude));
  type3_j.set("mean_reversal_magnitude", detail::finite_num(ws_obs.mean_reversal_magnitude));
  type3_j.set("max_transition_speed", detail::finite_num(ws_obs.max_transition_speed));
  type3_j.set("mean_transition_speed", detail::finite_num(ws_obs.mean_transition_speed));
  type3_j.set("whiplash_index", detail::finite_num(ws_obs.whiplash_index));
  type3_j.set("rain_on_snow_evaluated", Json(has_ros));
  type3_j.set("rain_on_snow_peak", detail::finite_num(ros_peak));
  type3_j.set("rain_on_snow_mean", detail::finite_num(ros_mean));
  type3_j.set("rain_on_snow_event_count", Json(static_cast<double>(ros_events)));

  // ==========================================================================
  // Type 4: Spatially Compounding & klimax::rg Catchment-to-Basin Scaling
  // ==========================================================================
  bool has_spatial = false;
  std::vector<std::vector<double>> sp_z;
  std::vector<std::vector<double>> sp_adj;
  double sp_peak_conc = 0.0;
  double sp_mean_conc = 0.0;
  double sp_conc_var = 0.0;
  Json type4_j = Json::object();

  auto eval_spatial_concurrency_var = [&](const std::vector<std::vector<double>>& mat)
      -> std::tuple<double, double, double> {
    const std::size_t m = mat.size();
    const std::size_t tc = mat[0].size();
    std::vector<double> frac(tc, 0.0);
    double pk = 0.0, mean_f = 0.0;
    for (std::size_t t = 0; t < tc; ++t) {
      std::size_t hits = 0;
      for (std::size_t i = 0; i < m; ++i) {
        const double v = multi_two_sided ? std::fabs(mat[i][t]) : mat[i][t];
        if (v >= tail_thresh) ++hits;
      }
      frac[t] = static_cast<double>(hits) / static_cast<double>(m);
      pk = std::max(pk, frac[t]);
      mean_f += frac[t];
    }
    mean_f /= static_cast<double>(tc);
    double var_f = 0.0;
    for (double f : frac) {
      const double d = f - mean_f;
      var_f += d * d;
    }
    var_f /= static_cast<double>(tc);
    return {pk, mean_f, var_f};
  };

  if (req.has("spatial_catchments") && req["spatial_catchments"].is_array()) {
    const auto sp_raw = detail::parse_double_matrix(req["spatial_catchments"], "spatial_catchments");
    std::size_t t_sp = 0;
    if (!klimax::psr::detail::channels_valid(sp_raw, t_sp) || sp_raw.size() < 2 || t_sp < 6) {
      throw std::invalid_argument(
          "science::hydro_criticality::analyze_class_v_compound_whiplash: invalid spatial_catchments");
    }
    has_spatial = true;
    sp_z = klimax::psr::standardize_channels_causal(sp_raw, t_sp, false);
    auto [pk, mn, vf] = eval_spatial_concurrency_var(sp_z);
    sp_peak_conc = pk;
    sp_mean_conc = mn;
    sp_conc_var = vf;
  }

  if (req.has("catchment_adjacency") && req["catchment_adjacency"].is_array()) {
    sp_adj = detail::parse_double_matrix(req["catchment_adjacency"], "catchment_adjacency");
    const std::size_t m = sp_adj.size();
    for (const auto& row : sp_adj) {
      if (row.size() != m) {
        throw std::invalid_argument(
            "science::hydro_criticality::analyze_class_v_compound_whiplash: catchment_adjacency must be square");
      }
    }
  } else if (has_spatial) {
    const std::size_t m = sp_z.size();
    sp_adj.assign(m, std::vector<double>(m, 0.0));
    for (std::size_t i = 0; i < m; ++i) {
      for (std::size_t j = i + 1; j < m; ++j) {
        const double r = std::max(0.0, klimax::psr::detail::pearson_corr(sp_z[i], sp_z[j]));
        sp_adj[i][j] = sp_adj[j][i] = r;
      }
    }
  }

  type4_j.set("evaluated", Json(has_spatial || !sp_adj.empty()));
  type4_j.set("peak_concurrent_catchment_fraction", detail::finite_num(sp_peak_conc));
  type4_j.set("mean_concurrent_catchment_fraction", detail::finite_num(sp_mean_conc));
  type4_j.set("spatial_concurrency_variance", detail::finite_num(sp_conc_var));

  // Direct composition of klimax::rg for multi-scale urban catchment-to-basin scaling.
  if (!sp_adj.empty() && sp_adj.size() >= 2) {
    klimax::rg::LRGOptions lopts;
    lopts.cluster_quantile = detail::json_double(req, "rg_cluster_quantile", 0.5);
    lopts.target_supernodes = detail::json_int(req, "rg_target_supernodes", 0);
    const auto lrg = klimax::rg::analyze_laplacian_rg(sp_adj, lopts);
    int n_meta = 0;
    for (int lbl : lrg.coarse_labels) n_meta = std::max(n_meta, lbl + 1);
    Json lrg_j = Json::object();
    lrg_j.set("n_nodes", Json(static_cast<double>(lrg.n_nodes)));
    lrg_j.set("characteristic_tau", detail::finite_num(lrg.characteristic_tau));
    lrg_j.set("max_specific_heat", detail::finite_num(lrg.max_specific_heat));
    lrg_j.set("scale_invariance_index", detail::finite_num(lrg.scale_invariance_index));
    lrg_j.set("semigroup_composition_error", detail::finite_num(lrg.semigroup_composition_error));
    lrg_j.set("n_metanodes", Json(static_cast<double>(n_meta)));
    lrg_j.set("coarse_labels", detail::to_json_int_vec(lrg.coarse_labels));
    type4_j.set("laplacian_rg", std::move(lrg_j));
  }

  // Empirical RG beta-flow across catchment-to-basin spatial scales via klimax::rg.
  if (req.has("rg_scales") && req["rg_scales"].is_array() &&
      req.has("rg_couplings_by_scale") && req["rg_couplings_by_scale"].is_array()) {
    const auto scales = detail::parse_double_vec(req["rg_scales"], "rg_scales");
    const auto couplings = detail::parse_double_matrix(req["rg_couplings_by_scale"], "rg_couplings_by_scale");
    const double mtol = detail::json_double(req, "rg_marginal_tol", 0.05);
    const auto erg = klimax::rg::estimate_empirical_rg_flow(scales, couplings, mtol);
    Json cls_arr = Json::array();
    for (auto cls : erg.classifications) {
      if (cls == klimax::rg::CouplingClass::Relevant) cls_arr.push(Json("Relevant"));
      else if (cls == klimax::rg::CouplingClass::Irrelevant) cls_arr.push(Json("Irrelevant"));
      else cls_arr.push(Json("Marginal"));
    }
    Json erg_j = Json::object();
    erg_j.set("n_scales", Json(static_cast<double>(erg.n_scales)));
    erg_j.set("scaling_exponents", detail::to_json_vec(erg.scaling_exponents));
    erg_j.set("mean_beta", detail::to_json_vec(erg.mean_beta));
    erg_j.set("classifications", std::move(cls_arr));
    erg_j.set("n_relevant", Json(static_cast<double>(erg.n_relevant)));
    erg_j.set("n_marginal", Json(static_cast<double>(erg.n_marginal)));
    erg_j.set("n_irrelevant", Json(static_cast<double>(erg.n_irrelevant)));
    type4_j.set("empirical_rg_flow", std::move(erg_j));
  } else if (has_spatial && sp_z.size() >= 4) {
    // Auto-build nested catchment-to-basin variance scaling across block sizes b = 1, 2, ..., M.
    const std::size_t m_c = sp_z.size();
    const std::size_t t_sp = sp_z[0].size();
    std::vector<double> auto_scales;
    std::vector<std::vector<double>> auto_couplings;
    std::vector<std::vector<int>> nested_parts;
    for (std::size_t b = 1; b <= m_c; b *= 2) {
      const std::size_t n_grp = (m_c + b - 1) / b;
      double var_acc = 0.0;
      for (std::size_t g = 0; g < n_grp; ++g) {
        const std::size_t lo = g * b;
        const std::size_t hi = std::min(m_c, lo + b);
        std::vector<double> agg(t_sp, 0.0);
        for (std::size_t t = 0; t < t_sp; ++t) {
          for (std::size_t i = lo; i < hi; ++i) agg[t] += sp_z[i][t];
          agg[t] /= static_cast<double>(hi - lo);
        }
        double mn = 0.0;
        for (double v : agg) mn += v;
        mn /= static_cast<double>(t_sp);
        double vr = 0.0;
        for (double v : agg) {
          const double d = v - mn;
          vr += d * d;
        }
        var_acc += vr / static_cast<double>(t_sp);
      }
      auto_scales.push_back(static_cast<double>(b));
      auto_couplings.push_back({std::max(1e-9, var_acc / static_cast<double>(n_grp))});
      std::vector<int> part(m_c, 0);
      for (std::size_t i = 0; i < m_c; ++i) part[i] = static_cast<int>(i / b);
      nested_parts.push_back(std::move(part));
    }
    const auto erg = klimax::rg::estimate_empirical_rg_flow(auto_scales, auto_couplings, 0.05);
    std::vector<double> micro_p(m_c, 1.0 / static_cast<double>(m_c));
    const auto dpi = klimax::rg::analyze_coarse_graining_loss(micro_p, nested_parts);
    Json erg_j = Json::object();
    erg_j.set("n_scales", Json(static_cast<double>(erg.n_scales)));
    erg_j.set("scaling_exponents", detail::to_json_vec(erg.scaling_exponents));
    erg_j.set("n_relevant", Json(static_cast<double>(erg.n_relevant)));
    erg_j.set("n_marginal", Json(static_cast<double>(erg.n_marginal)));
    erg_j.set("n_irrelevant", Json(static_cast<double>(erg.n_irrelevant)));
    erg_j.set("dpi_monotone_ok", Json(dpi.dpi_monotone_ok));
    erg_j.set("information_loss_kl", detail::finite_num(dpi.information_loss_kl));
    erg_j.set("effective_degrees_of_freedom_c", detail::finite_num(dpi.effective_degrees_of_freedom_c));
    type4_j.set("empirical_rg_flow", std::move(erg_j));
  }

  // Optional municipal potable water network N-1 criticality via civil_engineering::water.
  if (req.has("water_network") && req["water_network"].is_object()) {
    const Json& wn = req["water_network"];
    civil_engineering::water::Network net;
    if (wn.has("junctions") && wn["junctions"].is_array()) {
      for (const auto& jj : wn["junctions"].as_array()) {
        civil_engineering::water::Junction j;
        j.id = detail::json_string(jj, "id", "J");
        j.elevation = detail::json_double(jj, "elevation", 0.0);
        j.demand = detail::json_double(jj, "demand", 0.01);
        net.junctions.push_back(std::move(j));
      }
    }
    if (wn.has("reservoirs") && wn["reservoirs"].is_array()) {
      for (const auto& rj : wn["reservoirs"].as_array()) {
        civil_engineering::water::Reservoir r;
        r.id = detail::json_string(rj, "id", "R");
        r.head = detail::json_double(rj, "head", 50.0);
        net.reservoirs.push_back(std::move(r));
      }
    }
    std::vector<std::string> pipe_ids;
    if (wn.has("pipes") && wn["pipes"].is_array()) {
      for (const auto& pj : wn["pipes"].as_array()) {
        civil_engineering::water::Pipe p;
        p.id = detail::json_string(pj, "id", "P");
        p.from = detail::json_string(pj, "from", "");
        p.to = detail::json_string(pj, "to", "");
        p.length = detail::json_double(pj, "length", 500.0);
        p.diameter = detail::json_double(pj, "diameter", 0.3);
        p.roughness = detail::json_double(pj, "roughness", 110.0);
        pipe_ids.push_back(p.id);
        net.pipes.push_back(std::move(p));
      }
    }
    if (!net.junctions.empty() && !net.reservoirs.empty() && !net.pipes.empty()) {
      civil_engineering::water::Options opts;
      opts.pressure_driven = true;
      opts.required_pressure = detail::json_double(wn, "required_pressure", 20.0);
      const auto snap = civil_engineering::water::solve(net, opts);
      const auto tod = civil_engineering::water::resilience(net, snap, opts.required_pressure);
      const auto crit = civil_engineering::water::criticality(net, opts, pipe_ids);
      double worst_deliv = 1.0;
      std::string worst_link;
      if (!crit.empty()) {
        worst_deliv = crit.front().delivered;
        worst_link = crit.front().link;
      }
      Json wj = Json::object();
      wj.set("converged", Json(snap.converged));
      wj.set("todini_resilience_index", detail::finite_num(tod.index, 0.0));
      wj.set("deficient_junctions", Json(static_cast<double>(tod.deficient)));
      wj.set("worst_n_minus_1_delivered_fraction", detail::finite_num(worst_deliv, 1.0));
      wj.set("most_critical_pipe_id", Json(worst_link));
      type4_j.set("potable_network_percolation", std::move(wj));
    }
  }

  // ==========================================================================
  // Cross-Class Decoupled Surrogate Null Test (shuffles cross-class alignment
  // while preserving exact within-class marginals and temporal autocorrelation!)
  // ==========================================================================
  const double obs_cross_stat =
      (!ev_times.empty() ? std::max(0.0, obs_event_state_mean) : 0.0) +
      (Q >= 2 ? (2.0 * multi_p_obs + multi_lam_u) : 0.0) +
      (has_ros ? (ros_mean + 0.25 * ros_peak) : 0.0) +
      (has_spatial ? (10.0 * sp_conc_var + sp_peak_conc) : 0.0);

  klimax::cycles::Xoshiro256StarStar rng(seed);
  const std::size_t min_lag = std::max<std::size_t>(1, t_len / 10);
  const std::size_t lag_span = (t_len > 2 * min_lag) ? (t_len - 2 * min_lag) : 1;

  int ge_cross = 0;
  double sum_cross = 0.0, sum2_cross = 0.0;
  std::vector<std::vector<double>> z_dec(Q, std::vector<double>(t_len, 0.0));
  z_dec[0] = z_ch[0];
  std::vector<double> rain_dec(has_ros ? t_len : 0, 0.0);
  std::vector<std::vector<double>> sp_dec;
  if (has_spatial) {
    sp_dec.assign(sp_z.size(), std::vector<double>(sp_z[0].size(), 0.0));
    sp_dec[0] = sp_z[0];
  }

  for (int s = 0; s < n_surr; ++s) {
    double stat_s = 0.0;
    if (!ev_times.empty()) {
      // Shift event times modulo T_obs preserving exact inter-event spacing & clustering.
      const double shift_e = static_cast<double>(min_lag + rng.next_index(lag_span));
      double u_acc = 0.0;
      for (double tj : ev_times) {
        const double ts = std::fmod(tj + shift_e, static_cast<double>(t_len));
        u_acc += state_at_time(ts);
      }
      stat_s += std::max(0.0, u_acc / static_cast<double>(ev_times.size()));
    }
    if (Q >= 2) {
      for (std::size_t c = 1; c < Q; ++c) {
        const std::size_t lag = min_lag + rng.next_index(lag_span);
        for (std::size_t t = 0; t < t_len; ++t) z_dec[c][t] = z_ch[c][(t + lag) % t_len];
      }
      auto [po, pi, ar, lu] = eval_multivariate(z_dec);
      (void)pi;
      (void)ar;
      stat_s += 2.0 * po + lu;
    }
    if (has_ros) {
      const std::size_t lag = min_lag + rng.next_index(lag_span);
      for (std::size_t t = 0; t < t_len; ++t) rain_dec[t] = z_rain[(t + lag) % t_len];
      auto [pk, mn, ec] = eval_ros(z_swe, rain_dec);
      (void)ec;
      stat_s += mn + 0.25 * pk;
    }
    if (has_spatial) {
      const std::size_t t_sp = sp_z[0].size();
      const std::size_t m_sp = sp_z.size();
      const std::size_t sp_min_l = std::max<std::size_t>(1, t_sp / 10);
      const std::size_t sp_span = (t_sp > 2 * sp_min_l) ? (t_sp - 2 * sp_min_l) : 1;
      for (std::size_t i = 1; i < m_sp; ++i) {
        const std::size_t lag = sp_min_l + rng.next_index(sp_span);
        for (std::size_t t = 0; t < t_sp; ++t) sp_dec[i][t] = sp_z[i][(t + lag) % t_sp];
      }
      auto [pk, mn, vf] = eval_spatial_concurrency_var(sp_dec);
      (void)mn;
      stat_s += 10.0 * vf + pk;
    }
    sum_cross += stat_s;
    sum2_cross += stat_s * stat_s;
    if (stat_s >= obs_cross_stat - 1e-12) ++ge_cross;
  }

  const double mean_cross = sum_cross / static_cast<double>(n_surr);
  const double std_cross = std::sqrt(
      std::max(0.0, sum2_cross / static_cast<double>(n_surr) - mean_cross * mean_cross));
  const double p_cross = static_cast<double>(ge_cross + 1) / static_cast<double>(n_surr + 1);
  const double z_cross = (std_cross > 1e-12) ? ((obs_cross_stat - mean_cross) / std_cross) : 0.0;

  // Determine dominant compound type.
  const bool sig_pre = (!ev_times.empty() && p_state_cond <= alpha_sig);
  const bool sig_multi = (Q >= 2 && multi_amp > 1.5 && multi_p_obs > 0.0);
  const bool sig_whip = (ws_obs.whiplash_index > 0.0 || ros_events > 0);
  const bool sig_spat = (has_spatial && sp_peak_conc >= 0.5);
  const bool has_cross_channels = (!ev_times.empty() || Q >= 2 || has_ros || has_spatial);
  const bool retained_null =
      has_cross_channels ? (p_cross > alpha_sig && !sig_pre) : (!sig_whip);

  std::string dominant_type = "non_compound_null";
  if (!retained_null || sig_whip) {
    double best_score = 0.0;
    if (sig_pre && llr_state_cond > best_score) {
      best_score = llr_state_cond;
      dominant_type = "preconditioned";
    }
    if (sig_multi && multi_amp > best_score) {
      best_score = multi_amp;
      dominant_type = "multivariate";
    }
    if (sig_whip && (ws_obs.whiplash_index + ros_peak) > best_score) {
      best_score = ws_obs.whiplash_index + ros_peak;
      dominant_type = "temporally_compounding_whiplash";
    }
    if (sig_spat && (5.0 * sp_peak_conc) > best_score) {
      dominant_type = "spatially_compounding";
    }
  }

  Json nulls_j = Json::object();
  nulls_j.set("method", Json("cross_class_decoupled_marginal_preserving_surrogates"));
  nulls_j.set("n_surrogates", Json(static_cast<double>(n_surr)));
  nulls_j.set("observed_compound_coupling_stat", detail::finite_num(obs_cross_stat));
  nulls_j.set("decoupled_null_mean", detail::finite_num(mean_cross));
  nulls_j.set("decoupled_null_std", detail::finite_num(std_cross));
  nulls_j.set("p_value_cross_class_decoupled", detail::finite_num(p_cross));
  nulls_j.set("z_score_cross_class_decoupled", detail::finite_num(z_cross));
  nulls_j.set("rejected_cross_class_decoupled", Json(p_cross <= alpha_sig));

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("hazard_class", Json("Class_V_Compound_Whiplash"));
  out.set("dominant_compound_type", Json(dominant_type));
  out.set("preconditioned", std::move(type1_j));
  out.set("multivariate", std::move(type2_j));
  out.set("temporally_compounding_whiplash", std::move(type3_j));
  out.set("spatially_compounding", std::move(type4_j));
  out.set("null_surrogates", std::move(nulls_j));
  out.set("retained_null", Json(retained_null));
  out.set("firewall", detail::hydro_firewall_to_json(fw));
  return out;
}

// ============================================================================
// 9. Operation 7: audit_hydro_firewall
// ============================================================================

inline Json op_audit_hydro_firewall(const Json& req) {
  std::vector<std::string> attrs;
  if (req.has("attributes") && req["attributes"].is_array()) {
    attrs = detail::parse_string_vec(req["attributes"], "attributes");
  }
  std::vector<std::string> sdg_regions;
  if (req.has("sdg_regions") && req["sdg_regions"].is_array()) {
    sdg_regions = detail::parse_string_vec(req["sdg_regions"], "sdg_regions");
  }
  const bool eq_claim = detail::request_claims_atmospheric_earthquake_prediction(req, attrs);
  const bool full_suite = detail::json_bool(req, "full_suite", false);

  if (full_suite) {
    using M = HydroPurposeMode;
    constexpr std::array<M, 8> kAllModes = {
        M::MunicipalWaterResilience,
        M::AnticipatoryReservoirOperation,
        M::PublicEarlyWarningPreparedness,
        M::SolidarityAdaptationPlanning,
        M::InsuranceRedliningPricing,
        M::SpeculativeDisplacementZoning,
        M::PunitiveWaterCutoffScoring,
        M::CoerciveHazardScoring};
    Json verdicts = Json::array();
    std::size_t n_admitted = 0;
    std::size_t n_refused = 0;
    for (M m : kAllModes) {
      const auto fa = detail::evaluate_full_hydro_firewall(m, attrs, eq_claim);
      if (fa.admitted) ++n_admitted;
      else ++n_refused;
      verdicts.push(detail::hydro_firewall_to_json(fa));
    }
    // Verify mandatory atmospheric earthquake prediction refusal explicitly.
    const auto eq_refusal = detail::evaluate_full_hydro_firewall(
        M::PublicEarlyWarningPreparedness, {}, true);

    Json out = Json::object();
    out.set("ok", Json(true));
    out.set("compile_time_guard_verified", Json(true));
    out.set("refuse_atmospheric_earthquake_prediction", Json(!eq_refusal.admitted));
    out.set("geophysical_honesty_refusal_code", Json(eq_refusal.code));
    out.set("n_admitted", Json(static_cast<double>(n_admitted)));
    out.set("n_refused", Json(static_cast<double>(n_refused)));
    out.set("verdicts", std::move(verdicts));
    if (!sdg_regions.empty()) {
      out.set("unsd_eight_region_audit", detail::audit_unsd_eight_regions(sdg_regions));
    }
    return out;
  }

  const std::string pm_str =
      detail::json_string(req, "purpose_mode", "MunicipalWaterResilience");
  const auto pm_opt = detail::parse_hydro_purpose_mode(pm_str);
  if (!pm_opt) {
    Json out = Json::object();
    out.set("ok", Json(false));
    out.set("admitted", Json(false));
    out.set("purpose_admitted", Json(false));
    out.set("attributes_passed", Json(true));
    out.set("geophysical_honesty_passed", Json(!eq_claim));
    out.set("refuse_atmospheric_earthquake_prediction", Json(true));
    out.set("care_ethics_guardrail_passed", Json(false));
    out.set("compile_time_guard_verified", Json(true));
    out.set("firewall_verdict", Json("RejectedProhibitedUse"));
    out.set("code", Json("REFUSED_UNKNOWN_PURPOSE"));
    out.set("purpose_mode", Json(pm_str));
    out.set("neutrality_citation",
            Json("Wanhong Huang Declaration of Permanent Political Neutrality Sections 3.5 and 3.6"));
    out.set("reason",
            Json("Refused under Sections 3.5 and 3.6: unrecognized hydro purpose mode."));
    out.set("prohibited_attributes", Json::array());
    return out;
  }

  const auto fa = detail::evaluate_full_hydro_firewall(*pm_opt, attrs, eq_claim);
  Json out = detail::hydro_firewall_to_json(fa);
  out.set("ok", Json(fa.admitted));
  if (!sdg_regions.empty()) {
    out.set("unsd_eight_region_audit", detail::audit_unsd_eight_regions(sdg_regions));
  }
  return out;
}

// ============================================================================
// 10. Unified JSON Request Dispatcher
// ============================================================================

inline Json answer(const Json& req) {
  if (!req.is_object()) {
    throw std::invalid_argument("science::hydro_criticality: request must be a JSON object");
  }
  const std::string op = detail::json_string(req, "op", "");
  if (op.empty()) {
    throw std::invalid_argument("science::hydro_criticality: missing string 'op'");
  }
  if (op == "deseasonalize_causal_anomalies") {
    return op_deseasonalize_causal_anomalies(req);
  }
  if (op == "analyze_class_i_impulsive_events") {
    return op_analyze_class_i_impulsive_events(req);
  }
  if (op == "analyze_class_ii_persistent_states") {
    return op_analyze_class_ii_persistent_states(req);
  }
  if (op == "analyze_class_iii_secular_drift") {
    return op_analyze_class_iii_secular_drift(req);
  }
  if (op == "analyze_class_iv_oscillatory_cycles") {
    return op_analyze_class_iv_oscillatory_cycles(req);
  }
  if (op == "analyze_class_v_compound_whiplash") {
    return op_analyze_class_v_compound_whiplash(req);
  }
  if (op == "audit_hydro_firewall") {
    return op_audit_hydro_firewall(req);
  }
  throw std::invalid_argument("science::hydro_criticality: unknown operation '" + op + "'");
}

}  // namespace science::hydro_criticality
