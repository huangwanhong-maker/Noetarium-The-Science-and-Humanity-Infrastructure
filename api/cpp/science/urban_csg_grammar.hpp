// Context-Sensitive Double-Pushout (DPO) + Negative Application Conditions (NAC)
// Urban Graph Grammars, Hardened Full Per-Node/Per-Edge Section 3.6 Care-Ethics
// Firewall, Zero-Artifact Matched-Ladder Prequential CSG vs CFG Transfer,
// Nested 5-Model Partial-Order Dominance Evaluation (4-Axis Primary & 3-Axis
// Non-Topological Witness), Exact 64-Coalition 6-Family & 8-Coalition 3-Way
// Macro-Group Shapley Attribution, and Matched-Seed 4-Way Constructive Ablation
// Library for the Noetarium API (ADR 0204, Tiers 2 & 3).
//
// Strictly composes pure C++20 foundations and Paper 5A API helpers with zero
// upstream refactors and zero duplication of Tier 1 internals:
//   - syntaxis::context_dpo (DpoRule, NacSpec, AmbientContextSignature,
//                            CausalDerivationDag, ContextCsgModel,
//                            induce_context_dpo, replay_context_dpo_derivation,
//                            analyze_critical_pairs, prequential_csg_vs_cfg,
//                            extract_csg_features, sample_context_dpo_city,
//                            run_four_way_cfg_vs_csg_ablation)
//   - syntaxis::typed_hrg   (TypedGraph, TypeLattice, TypedHRG, PurposeMode,
//                            extract_derivation_features, schneider_r_*,
//                            percolation_thresholds, gmcc_survival,
//                            lifeline_reachability_under_shock, mean_forman_ricci)
//   - science::urban_graph_grammar (exact RankNet, LOCO, 5-Fold, LOSRO, stats,
//                                   confound residualization, BH FDR, JSON utils)
//
// Strictly deterministic across single-threaded and OpenMP multi-threaded runs
// via slot-indexed static-scheduled OpenMP loops and sequential reductions.
// Pure 7-bit ASCII, zero em dashes, zero warnings under GCC 11.5 -Wall -Wextra -Werror.

#pragma once

#include "json.hpp"
#include "urban_graph_grammar.hpp"

#include <syntaxis/context_dpo/context_dpo.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace science::urban_csg_grammar {

namespace hrg = syntaxis::typed_hrg;
namespace dpo = syntaxis::context_dpo;
namespace ugg = science::urban_graph_grammar;

// ============================================================================
// 1. Canonical Feature Layout Constants (8 Static + 32 CFG + 18 CSG = 58)
// ============================================================================

inline constexpr std::size_t kStaticTopologyCount = 8;
inline constexpr std::size_t kCfgFeatureCount = 32;
inline constexpr std::size_t kCsgFeatureCount = 18;
inline constexpr std::size_t kGrammarFeatureCount50 = kCfgFeatureCount + kCsgFeatureCount;
inline constexpr std::size_t kTotalFeatureCount58 =
    kStaticTopologyCount + kCfgFeatureCount + kCsgFeatureCount;
inline constexpr std::size_t kNumGrammarFamilies6 = 6;
inline constexpr std::size_t kNumMacroGroups3 = 3;

inline constexpr std::array<const char*, kNumGrammarFamilies6> kGrammarFamilyNames6 = {
    "Family1_GrammaticalInfoTheory",
    "Family2_SyntaxTreeGeometry",
    "Family3_RuleSpectrumMotifs",
    "Family4_CrossLevelOntology",
    "Family5_ResilienceTrajectories",
    "Family6_ContextSensitiveDPO"
};

inline constexpr std::array<const char*, kNumMacroGroups3> kMacroGroupNames3 = {
    "Static",
    "CFG_Syntax_5A",
    "CSG_Context_5B"
};

inline constexpr const char* kNeutralityCitation =
    "Wanhong Huang's Declaration of Permanent Political Neutrality, Sections 3.5 and 3.6";

// ============================================================================
// 2. Compile-Time & Hardened Runtime Care-Ethics Firewall (Sections 3.5 & 3.6)
// ============================================================================

template <hrg::PurposeMode M>
struct AdmittedUrbanPurposeGuard {
  static_assert(
      hrg::is_admitted_purpose(M),
      "Refused under Wanhong Huang's Declaration of Permanent Political Neutrality, "
      "Sections 3.5 and 3.6.");
  static constexpr hrg::PurposeMode mode = M;
  static constexpr bool admitted = true;
};

// Compile-time instantiation witnesses verifying all 4 admitted vs 4 prohibited modes.
static_assert(AdmittedUrbanPurposeGuard<hrg::PurposeMode::PreventiveUrbanDesign>::admitted);
static_assert(AdmittedUrbanPurposeGuard<hrg::PurposeMode::LifelineRedundancyPlanning>::admitted);
static_assert(AdmittedUrbanPurposeGuard<hrg::PurposeMode::EquitableCommonsAllocation>::admitted);
static_assert(AdmittedUrbanPurposeGuard<hrg::PurposeMode::DiagnosticResilienceAudit>::admitted);
static_assert(!hrg::is_admitted_purpose(hrg::PurposeMode::ExclusionaryZoning));
static_assert(!hrg::is_admitted_purpose(hrg::PurposeMode::SpeculativeDisplacement));
static_assert(!hrg::is_admitted_purpose(hrg::PurposeMode::InsuranceRedlining));
static_assert(!hrg::is_admitted_purpose(hrg::PurposeMode::CoerciveClearance));

namespace detail {

// Exact two-sided binomial sign test p-value computed in log-space (overflow-safe for large n).
inline double exact_sign_test_p(std::size_t n_pos, std::size_t n_neg) noexcept {
  const std::size_t n = n_pos + n_neg;
  if (n == 0) return 1.0;
  const std::size_t k = std::min(n_pos, n_neg);
  if (2u * k == n) return 1.0;
  const double ln2 = 0.69314718055994530942;
  const double dn = static_cast<double>(n);
  const double lgamma_n1 = std::lgamma(dn + 1.0);
  double tail = 0.0;
  for (std::size_t j = 0; j <= k; ++j) {
    const double dj = static_cast<double>(j);
    const double lp =
        lgamma_n1 - std::lgamma(dj + 1.0) - std::lgamma(dn - dj + 1.0) - dn * ln2;
    tail += std::exp(lp);
  }
  return std::clamp(2.0 * tail, 0.0, 1.0);
}

inline double median_of_vector(std::vector<double> xs) {
  if (xs.empty()) return 0.0;
  std::sort(xs.begin(), xs.end());
  const std::size_t n = xs.size();
  if ((n & 1u) != 0u) return xs[n / 2u];
  return 0.5 * (xs[n / 2u - 1u] + xs[n / 2u]);
}

// Normalize a label to lowercase space-separated alphanumeric tokens.
inline std::string normalize_region_label(std::string_view raw) {
  std::string out;
  out.reserve(raw.size());
  bool prev_space = true;
  for (unsigned char c : raw) {
    if (std::isalnum(c)) {
      out.push_back(static_cast<char>(std::tolower(c)));
      prev_space = false;
    } else if (!prev_space) {
      out.push_back(' ');
      prev_space = true;
    }
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return out;
}

inline bool is_conflated_pacific_region(std::string_view raw) {
  const std::string norm = normalize_region_label(raw);
  if (norm.empty()) return false;
  if (norm == "oceania") return true;
  if (norm == "apac") return true;
  if (norm.find("asia pacific") != std::string::npos) return true;
  if (norm.find("asiapacific") != std::string::npos) return true;
  if (norm.find("east asia and pacific") != std::string::npos) return true;
  if (norm.find("east asia and the pacific") != std::string::npos) return true;
  if (norm.find("australasia") != std::string::npos) return true;
  const bool has_excl = (norm.find("excluding") != std::string::npos ||
                         norm.find("excl") != std::string::npos);
  if (!has_excl) {
    const bool has_aus = (norm.find("australia") != std::string::npos);
    const bool has_oce = (norm.find("oceania") != std::string::npos);
    const bool has_pac = (norm.find("pacific") != std::string::npos);
    const bool has_asia = (norm.find("asia") != std::string::npos);
    if (has_aus && (has_oce || has_pac)) return true;
    if (has_asia && (has_oce || has_pac)) return true;
    if (norm == "pacific" || norm == "pacific islands and australia") return true;
  }
  return false;
}

// Hardened Paper 5B token-level prohibited attribute scanner (20+ prohibited demographic,
// racial, religious, political, redlining, surveillance, and coercive-targeting tokens).
inline bool has_hardened_prohibited_token(std::string_view col) noexcept {
  if (hrg::has_prohibited_attribute_name(col)) return true;

  constexpr std::size_t kMaxTokens = 48;
  std::array<std::string_view, kMaxTokens> tokens{};
  std::size_t n_tok = 0;

  std::size_t i = 0;
  const std::size_t len = col.size();
  while (i < len && n_tok < kMaxTokens) {
    while (i < len && !hrg::detail::is_ascii_alnum(col[i])) ++i;
    if (i >= len) break;
    const std::size_t start = i;
    ++i;
    while (i < len && hrg::detail::is_ascii_alnum(col[i])) {
      if (hrg::detail::is_ascii_upper(col[i]) &&
          (hrg::detail::is_ascii_lower(col[i - 1]) ||
           (i + 1 < len && hrg::detail::is_ascii_lower(col[i + 1]) &&
            hrg::detail::is_ascii_upper(col[i - 1])))) {
        break;
      }
      ++i;
    }
    tokens[n_tok++] = col.substr(start, i - start);
  }

  constexpr std::array<std::string_view, 36> kExpandedSingleBlocked = {
      "ancestry",      "nationality", "citizenship",  "immigration", "immigrant",
      "migrant",       "minority",    "demographic",  "demographics","tribe",
      "tribal",        "clan",        "sect",         "sectarian",   "denomination",
      "creed",         "political",   "partisan",     "ideology",    "ideological",
      "voter",         "redline",     "redlining",    "fico",        "eviction",
      "surveillance",  "policing",    "arrest",       "criminal",    "felony",
      "parole",        "detention",   "profiling",    "watchlist",   "coercive",
      "exclusionary"
  };
  for (std::size_t t = 0; t < n_tok; ++t) {
    for (std::string_view blk : kExpandedSingleBlocked) {
      if (hrg::detail::token_eq_ci(tokens[t], blk)) return true;
    }
  }

  auto has_pair = [&](std::string_view a, std::string_view b) noexcept -> bool {
    for (std::size_t t = 0; t + 1 < n_tok; ++t) {
      if (hrg::detail::token_eq_ci(tokens[t], a) &&
          hrg::detail::token_eq_ci(tokens[t + 1], b)) {
        return true;
      }
    }
    return false;
  };
  if (has_pair("gender", "identity") || has_pair("disability", "status") ||
      has_pair("displacement", "target") || has_pair("gentrification", "target") ||
      has_pair("clearance", "target") || has_pair("slum", "clearance") ||
      has_pair("mortgage", "denial") || has_pair("insurance", "score") ||
      has_pair("insurance", "denial") || has_pair("watch", "list") ||
      has_pair("social", "credit") || has_pair("facial", "recognition") ||
      has_pair("predictive", "policing") || has_pair("targeting", "score") ||
      has_pair("threat", "score") || has_pair("risk", "profiling")) {
    return true;
  }
  return false;
}

}  // namespace detail

struct FirewallViolation {
  std::string scope;  // "node", "edge", "nac_metadata", "graph_metadata", "request_attribute", "feature_name", "region"
  std::int64_t index = -1;
  std::string key;
};

struct HardenedFirewallReport {
  bool admitted = false;
  bool purpose_admitted = false;
  bool attributes_passed = true;
  bool unsd_pacific_separation_passed = true;
  bool known_purpose = false;
  hrg::PurposeMode mode = hrg::PurposeMode::ExclusionaryZoning;
  std::string purpose_name = "Unknown";
  std::string code = "REFUSED_UNKNOWN_PURPOSE";
  std::string neutrality_citation = kNeutralityCitation;
  std::string reason =
      "Refused under Section 3.6 Care-Ethics Guardrail: unrecognized purpose mode.";

  std::size_t nodes_scanned = 0;
  std::size_t edges_scanned = 0;
  std::size_t nac_labels_scanned = 0;

  std::string offending_scope;
  std::int64_t offending_node_index = -1;
  std::int64_t offending_edge_index = -1;
  std::int64_t offending_index = -1;
  std::string offending_key;

  std::vector<std::string> prohibited_attributes;
  std::vector<std::string> offending_regions;
  std::vector<FirewallViolation> violations;
};

namespace detail {

inline void record_violation(HardenedFirewallReport& rep,
                             const std::string& scope,
                             std::int64_t index,
                             const std::string& key) {
  rep.attributes_passed = false;
  rep.prohibited_attributes.push_back(key);
  rep.violations.push_back(FirewallViolation{scope, index, key});
  if (rep.offending_key.empty()) {
    rep.offending_scope = scope;
    rep.offending_index = index;
    rep.offending_key = key;
    if (scope == "node") rep.offending_node_index = index;
    if (scope == "edge") rep.offending_edge_index = index;
  }
}

inline void scan_json_keys_recursive(const Json& val,
                                     const std::string& scope,
                                     std::int64_t index,
                                     HardenedFirewallReport& rep,
                                     int depth = 0) {
  if (depth > 12) return;
  if (val.is_object()) {
    for (const auto& [k, v] : val.as_object()) {
      if (has_hardened_prohibited_token(k)) {
        record_violation(rep, scope, index, k);
      }
      if (v.is_object() || v.is_array()) {
        scan_json_keys_recursive(v, scope, index, rep, depth + 1);
      }
    }
  } else if (val.is_array()) {
    for (const auto& elem : val.as_array()) {
      if (elem.is_object() || elem.is_array()) {
        scan_json_keys_recursive(elem, scope, index, rep, depth + 1);
      }
    }
  }
}

inline void scan_nac_metadata(const Json& val,
                              HardenedFirewallReport& rep,
                              std::int64_t base_idx = 0,
                              int depth = 0) {
  if (depth > 8) return;
  if (val.is_string()) {
    ++rep.nac_labels_scanned;
    if (has_hardened_prohibited_token(val.as_string())) {
      record_violation(rep, "nac_metadata", base_idx, val.as_string());
    }
  } else if (val.is_array()) {
    const auto& arr = val.as_array();
    for (std::size_t i = 0; i < arr.size(); ++i) {
      scan_nac_metadata(arr[i], rep, static_cast<std::int64_t>(i), depth + 1);
    }
  } else if (val.is_object()) {
    for (const auto& [k, v] : val.as_object()) {
      ++rep.nac_labels_scanned;
      if (has_hardened_prohibited_token(k)) {
        record_violation(rep, "nac_metadata", base_idx, k);
      }
      if (v.is_string()) {
        ++rep.nac_labels_scanned;
        if (has_hardened_prohibited_token(v.as_string())) {
          record_violation(rep, "nac_metadata", base_idx, v.as_string());
        }
      } else if (v.is_object() || v.is_array()) {
        scan_nac_metadata(v, rep, base_idx, depth + 1);
      }
    }
  }
}

inline void scan_graph_json_full(const Json& gj, HardenedFirewallReport& rep) {
  if (!gj.is_object()) return;

  // 1. Scan top-level graph keys and attributes array.
  for (const auto& [k, v] : gj.as_object()) {
    if (k == "nodes" || k == "edges") continue;
    if (has_hardened_prohibited_token(k)) {
      record_violation(rep, "graph_metadata", -1, k);
    }
    if (k == "attributes" && v.is_array()) {
      const auto& arr = v.as_array();
      for (std::size_t i = 0; i < arr.size(); ++i) {
        if (arr[i].is_string() && has_hardened_prohibited_token(arr[i].as_string())) {
          record_violation(rep, "graph_metadata", static_cast<std::int64_t>(i), arr[i].as_string());
        }
      }
    } else if (k == "nac_labels" || k == "nac_predicates" || k == "nacs" || k == "nac_metadata") {
      scan_nac_metadata(v, rep, 0);
    } else if (k == "unsd_sdg_region" || k == "unsd_sdg_region_8" || k == "region") {
      if (v.is_string() && is_conflated_pacific_region(v.as_string())) {
        rep.unsd_pacific_separation_passed = false;
        rep.offending_regions.push_back(v.as_string());
        rep.violations.push_back(FirewallViolation{"region", -1, v.as_string()});
        if (rep.offending_key.empty()) {
          rep.offending_scope = "region";
          rep.offending_index = -1;
          rep.offending_key = v.as_string();
        }
      }
    } else if (v.is_object()) {
      scan_json_keys_recursive(v, "graph_metadata", -1, rep);
    }
  }

  // 2. Scan EVERY node object nodes[0..N-1] exhaustively (closing Paper 5A Section 7.1).
  if (const Json* np = gj.find("nodes"); np && np->is_array()) {
    const auto& narr = np->as_array();
    for (std::size_t i = 0; i < narr.size(); ++i) {
      ++rep.nodes_scanned;
      if (narr[i].is_object()) {
        scan_json_keys_recursive(narr[i], "node", static_cast<std::int64_t>(i), rep);
      }
    }
  }

  // 3. Scan EVERY edge object edges[0..M-1] exhaustively.
  if (const Json* ep = gj.find("edges"); ep && ep->is_array()) {
    const auto& earr = ep->as_array();
    for (std::size_t j = 0; j < earr.size(); ++j) {
      ++rep.edges_scanned;
      if (earr[j].is_object()) {
        scan_json_keys_recursive(earr[j], "edge", static_cast<std::int64_t>(j), rep);
      }
    }
  }
}

inline void finalize_firewall_verdict(HardenedFirewallReport& rep, std::string_view purpose_str) {
  const auto parsed = ugg::parse_purpose_mode(purpose_str);
  if (!parsed) {
    rep.known_purpose = false;
    rep.purpose_admitted = false;
    rep.admitted = false;
    rep.purpose_name = std::string(purpose_str);
    rep.code = "REFUSED_UNKNOWN_PURPOSE";
    rep.neutrality_citation = kNeutralityCitation;
    rep.reason =
        "Refused under Section 3.6 Care-Ethics Guardrail: unrecognized purpose mode.";
    return;
  }

  rep.known_purpose = true;
  rep.mode = *parsed;
  rep.purpose_name = ugg::purpose_mode_name(*parsed);
  const hrg::FirewallVerdict v = hrg::evaluate_urban_grammar_firewall(*parsed);
  rep.purpose_admitted = v.admitted;
  rep.code = v.code;
  rep.neutrality_citation = kNeutralityCitation;
  rep.reason = v.reason;

  if (!rep.purpose_admitted) {
    rep.admitted = false;
    return;
  }
  if (!rep.attributes_passed) {
    rep.admitted = false;
    rep.code = "REFUSED_PROHIBITED_ATTRIBUTE";
    rep.reason =
        "Refused under Section 3.6 Care-Ethics Guardrail: prohibited demographic, "
        "redlining, surveillance, or coercive targeting attribute detected in " +
        rep.offending_scope + " schema (key='" + rep.offending_key + "').";
    return;
  }
  if (!rep.unsd_pacific_separation_passed) {
    rep.admitted = false;
    rep.code = "REFUSED_UNSD_PACIFIC_CONFLATION";
    rep.reason =
        "Refused under Section 3.5 UNSD M49 Regional Integrity Guardrail: merged "
        "Oceania or Asia-Pacific label conflates Australia and New Zealand with "
        "Oceania (excluding Australia and New Zealand).";
    return;
  }
  rep.admitted = true;
}

}  // namespace detail

inline HardenedFirewallReport evaluate_hardened_firewall(
    std::string_view purpose_str,
    const std::vector<std::string>& attribute_names = {},
    const std::vector<const Json*>& graph_jsons = {},
    const std::vector<std::string>& nac_labels = {},
    const std::vector<std::string>& regions = {},
    const Json* nac_spec_json = nullptr) {
  HardenedFirewallReport rep{};

  for (std::size_t i = 0; i < attribute_names.size(); ++i) {
    if (detail::has_hardened_prohibited_token(attribute_names[i])) {
      detail::record_violation(
          rep, "request_attribute", static_cast<std::int64_t>(i), attribute_names[i]);
    }
  }
  for (std::size_t i = 0; i < nac_labels.size(); ++i) {
    ++rep.nac_labels_scanned;
    if (detail::has_hardened_prohibited_token(nac_labels[i])) {
      detail::record_violation(rep, "nac_metadata", static_cast<std::int64_t>(i), nac_labels[i]);
    }
  }
  if (nac_spec_json != nullptr && !nac_spec_json->is_null()) {
    detail::scan_nac_metadata(*nac_spec_json, rep, 0);
  }
  for (const Json* gp : graph_jsons) {
    if (gp != nullptr) detail::scan_graph_json_full(*gp, rep);
  }
  for (std::size_t i = 0; i < regions.size(); ++i) {
    if (detail::is_conflated_pacific_region(regions[i])) {
      rep.unsd_pacific_separation_passed = false;
      rep.offending_regions.push_back(regions[i]);
      rep.violations.push_back(FirewallViolation{"region", static_cast<std::int64_t>(i), regions[i]});
      if (rep.offending_key.empty()) {
        rep.offending_scope = "region";
        rep.offending_index = static_cast<std::int64_t>(i);
        rep.offending_key = regions[i];
      }
    }
  }

  detail::finalize_firewall_verdict(rep, purpose_str);
  return rep;
}

inline HardenedFirewallReport evaluate_hardened_firewall(
    hrg::PurposeMode mode,
    const std::vector<std::string>& attribute_names = {},
    const std::vector<const Json*>& graph_jsons = {},
    const std::vector<std::string>& nac_labels = {},
    const std::vector<std::string>& regions = {},
    const Json* nac_spec_json = nullptr) {
  return evaluate_hardened_firewall(
      ugg::purpose_mode_name(mode), attribute_names, graph_jsons, nac_labels, regions,
      nac_spec_json);
}

inline Json hardened_firewall_to_json(const HardenedFirewallReport& fw) {
  Json j = Json::object();
  j.set("admitted", Json(fw.admitted));
  j.set("care_ethics_guardrail_passed", Json(fw.admitted));
  j.set("purpose_admitted", Json(fw.purpose_admitted));
  j.set("attributes_passed", Json(fw.attributes_passed));
  j.set("unsd_pacific_separation_passed", Json(fw.unsd_pacific_separation_passed));
  j.set("firewall_verdict", Json(fw.admitted ? "Admitted" : "RejectedProhibitedUse"));
  j.set("purpose_mode", Json(fw.purpose_name));
  j.set("code", Json(fw.code));
  j.set("neutrality_citation", Json(fw.neutrality_citation));
  j.set("reason", Json(fw.reason));
  j.set("nodes_scanned", Json(static_cast<double>(fw.nodes_scanned)));
  j.set("edges_scanned", Json(static_cast<double>(fw.edges_scanned)));
  j.set("nac_labels_scanned", Json(static_cast<double>(fw.nac_labels_scanned)));
  j.set("offending_scope", fw.offending_scope.empty() ? Json(nullptr) : Json(fw.offending_scope));
  j.set("offending_node_index",
        fw.offending_node_index >= 0 ? Json(static_cast<double>(fw.offending_node_index))
                                     : Json(nullptr));
  j.set("offending_edge_index",
        fw.offending_edge_index >= 0 ? Json(static_cast<double>(fw.offending_edge_index))
                                     : Json(nullptr));
  j.set("offending_index",
        fw.offending_index >= 0 ? Json(static_cast<double>(fw.offending_index)) : Json(nullptr));
  j.set("offending_key", fw.offending_key.empty() ? Json(nullptr) : Json(fw.offending_key));
  j.set("prohibited_attributes", Json(fw.prohibited_attributes));
  j.set("offending_regions", Json(fw.offending_regions));

  Json varr = Json::array();
  for (const auto& v : fw.violations) {
    Json vj = Json::object();
    vj.set("scope", Json(v.scope));
    vj.set("index", v.index >= 0 ? Json(static_cast<double>(v.index)) : Json(nullptr));
    vj.set("key", Json(v.key));
    varr.push(std::move(vj));
  }
  j.set("violations", std::move(varr));
  return j;
}

inline Json make_refusal_response(const HardenedFirewallReport& fw) {
  Json out = hardened_firewall_to_json(fw);
  out.set("ok", Json(false));
  out.set("firewall", hardened_firewall_to_json(fw));
  return out;
}

// ============================================================================
// 3. Static Topology 8 Features, 58-Feature Canonical Layout & DPO City Analysis
// ============================================================================

struct StaticTopology8 {
  ugg::StaticGraphBaseline base{};
  double degree_cv = 0.0;
  double degree_assortativity = 0.0;

  std::array<double, kStaticTopologyCount> values() const noexcept {
    return {
        static_cast<double>(base.node_count),
        static_cast<double>(base.edge_count),
        base.mean_degree,
        base.clustering_coeff,
        base.density,
        base.lcc_fraction,
        degree_cv,
        degree_assortativity
    };
  }
};

inline StaticTopology8 compute_static_topology_8(const hrg::TypedGraph& g,
                                                 double effective_radius_m = 600.0) {
  StaticTopology8 out{};
  out.base = ugg::compute_static_baselines(g, effective_radius_m);
  const std::size_t n = g.node_count();
  const std::size_t m = g.edge_count();
  if (n >= 2) {
    std::vector<double> degs(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) degs[i] = static_cast<double>(g.degree(i));
    const auto [mu, sd] = ugg::detail::mean_and_sd(degs);
    out.degree_cv = (mu > 1e-12) ? (sd / mu) : 0.0;
  }
  if (m >= 2) {
    double s1 = 0.0;
    double s2 = 0.0;
    double sxy = 0.0;
    for (const auto& e : g.edges) {
      const double du = static_cast<double>(g.degree(e.u));
      const double dv = static_cast<double>(g.degree(e.v));
      s1 += 0.5 * (du + dv);
      s2 += 0.5 * (du * du + dv * dv);
      sxy += du * dv;
    }
    const double inv_m = 1.0 / static_cast<double>(m);
    s1 *= inv_m;
    s2 *= inv_m;
    sxy *= inv_m;
    const double var = s2 - s1 * s1;
    out.degree_assortativity =
        (var > 1e-12) ? std::clamp((sxy - s1 * s1) / var, -1.0, 1.0) : 0.0;
  }
  return out;
}

inline Json static_topology_8_to_json(const StaticTopology8& st) {
  Json j = ugg::static_baselines_to_json(st.base);
  j.set("degree_cv", ugg::detail::finite_or_null(st.degree_cv));
  j.set("degree_assortativity", ugg::detail::finite_or_null(st.degree_assortativity));
  return j;
}

inline std::vector<std::string> canonical_feature_names_58() {
  std::vector<std::string> names = {
      "static_node_count",
      "static_edge_count",
      "static_mean_degree",
      "static_clustering_coeff",
      "static_density",
      "static_lcc_fraction",
      "static_degree_cv",
      "static_degree_assortativity"
  };
  hrg::DerivationFeatureVector cfg_dummy{};
  for (const auto& [nm, val] : cfg_dummy.named_features()) {
    (void)val;
    names.emplace_back(nm);
  }
  dpo::CsgDerivationFeatures csg_dummy{};
  for (const auto& [nm, val] : csg_dummy.named_features()) {
    (void)val;
    names.emplace_back(nm);
  }
  return names;
}

inline std::vector<int> canonical_feature_families_58() {
  std::vector<int> fam;
  fam.reserve(kTotalFeatureCount58);
  for (std::size_t i = 0; i < kStaticTopologyCount; ++i) fam.push_back(0);  // Static [8]
  for (std::size_t i = 0; i < 7; ++i) fam.push_back(1);                     // Family 1 [7]
  for (std::size_t i = 0; i < 6; ++i) fam.push_back(2);                     // Family 2 [6]
  for (std::size_t i = 0; i < 6; ++i) fam.push_back(3);                     // Family 3 [6]
  for (std::size_t i = 0; i < 4; ++i) fam.push_back(4);                     // Family 4 [4]
  for (std::size_t i = 0; i < 9; ++i) fam.push_back(5);                     // Family 5 [9]
  for (std::size_t i = 0; i < kCsgFeatureCount; ++i) fam.push_back(6);      // Family 6 [18]
  return fam;
}

inline dpo::NacSpec parse_nac_spec(const Json* nsp) {
  dpo::NacSpec spec{};
  if (!nsp || !nsp->is_object()) return spec;
  spec.enable_cut_bottleneck =
      ugg::detail::opt_bool(*nsp, "enable_cut_bottleneck", spec.enable_cut_bottleneck);
  spec.enable_mono_functional_enclave = ugg::detail::opt_bool(
      *nsp, "enable_mono_functional_enclave", spec.enable_mono_functional_enclave);
  spec.enable_lifeline_isolation =
      ugg::detail::opt_bool(*nsp, "enable_lifeline_isolation", spec.enable_lifeline_isolation);
  spec.enclave_min_shelter_nodes = std::max<std::size_t>(
      1, ugg::detail::opt_size_t(*nsp, "enclave_min_shelter_nodes", spec.enclave_min_shelter_nodes));
  spec.lifeline_max_hops = std::max<std::size_t>(
      1, ugg::detail::opt_size_t(*nsp, "lifeline_max_hops", spec.lifeline_max_hops));
  return spec;
}

struct ContextDpoCityOptions {
  int level = 1;
  std::size_t max_leaf_size = 5;
  double alpha_ctx = 2.0;
  dpo::NacSpec nac_spec{};
  std::uint64_t seed = 20261202ULL;
  std::size_t mc_trials = 12;
  std::size_t max_trajectory_stages = 8;
  bool compute_null_kl = true;
  bool verify_replay = true;
  double effective_radius_m = 600.0;
};

struct EmpiricalNacSummary {
  std::size_t total_steps = 0;
  std::size_t cut_bottleneck_violations = 0;
  std::size_t mono_enclave_violations = 0;
  std::size_t lifeline_isolation_violations = 0;
  std::size_t any_nac_violations = 0;
  double cut_bottleneck_rate = 0.0;
  double mono_enclave_rate = 0.0;
  double lifeline_isolation_rate = 0.0;
  double any_nac_rate = 0.0;
};

struct ContextDpoCityAnalysis {
  std::string city_id;
  int level = 1;
  double alpha_ctx = 2.0;
  dpo::ContextDpoResult induced{};
  hrg::DerivationFeatureVector cfg_features{};
  dpo::CsgDerivationFeatures csg_features{};
  StaticTopology8 static_topology{};
  EmpiricalNacSummary empirical_nacs{};
  bool lossless_replay_verified = false;
  bool induction_gluing_valid = false;
  bool replay_gluing_valid = false;
};

inline EmpiricalNacSummary summarize_empirical_nacs(const dpo::CausalDerivationDag& dag) noexcept {
  EmpiricalNacSummary out{};
  out.total_steps = dag.steps.size();
  if (out.total_steps == 0) return out;
  for (const auto& st : dag.steps) {
    if (st.nac_eval.cut_bottleneck_violated) ++out.cut_bottleneck_violations;
    if (st.nac_eval.mono_enclave_violated) ++out.mono_enclave_violations;
    if (st.nac_eval.lifeline_isolation_violated) ++out.lifeline_isolation_violations;
    if (!st.nac_eval.passed) ++out.any_nac_violations;
  }
  const double inv_t = 1.0 / static_cast<double>(out.total_steps);
  out.cut_bottleneck_rate = static_cast<double>(out.cut_bottleneck_violations) * inv_t;
  out.mono_enclave_rate = static_cast<double>(out.mono_enclave_violations) * inv_t;
  out.lifeline_isolation_rate = static_cast<double>(out.lifeline_isolation_violations) * inv_t;
  out.any_nac_rate = static_cast<double>(out.any_nac_violations) * inv_t;
  return out;
}

inline ContextDpoCityAnalysis analyze_context_dpo_city(const hrg::TypedGraph& g,
                                                       const std::string& city_id = "",
                                                       const ContextDpoCityOptions& opt = {}) {
  ContextDpoCityAnalysis out{};
  out.city_id = city_id;
  out.level = std::clamp(opt.level, 1, 3);
  out.alpha_ctx = (std::isfinite(opt.alpha_ctx) && opt.alpha_ctx > 1e-9) ? opt.alpha_ctx : 2.0;
  out.static_topology = compute_static_topology_8(g, opt.effective_radius_m);

  dpo::ContextDpoOptions dopt{};
  dopt.hrg_options.level = out.level;
  dopt.hrg_options.max_leaf_size = std::max<std::size_t>(1, opt.max_leaf_size);
  dopt.nac_spec = opt.nac_spec;
  dopt.alpha_ctx = out.alpha_ctx;

  out.induced = dpo::induce_context_dpo(g, dopt);
  out.induction_gluing_valid = out.induced.all_gluing_valid;

  if (opt.verify_replay) {
    bool rep_gluing = false;
    const hrg::TypedGraph replayed = dpo::replay_context_dpo_derivation(out.induced, &rep_gluing);
    out.replay_gluing_valid = rep_gluing;
    out.lossless_replay_verified = replayed.equals_typed(g, out.level);
  } else {
    out.replay_gluing_valid = out.induction_gluing_valid;
    out.lossless_replay_verified = false;
  }

  hrg::FeatureOptions fopt{};
  fopt.seed = opt.seed;
  fopt.mc_trials = std::max<std::size_t>(4, opt.mc_trials);
  fopt.max_trajectory_stages = std::max<std::size_t>(2, opt.max_trajectory_stages);
  fopt.compute_null_kl = opt.compute_null_kl;
  out.cfg_features = hrg::extract_derivation_features(g, out.induced.hrg, fopt);
  out.csg_features = dpo::extract_csg_features(out.induced);
  out.empirical_nacs = summarize_empirical_nacs(out.induced.dag);
  return out;
}

inline std::vector<double> extract_feature_vector_58(const ContextDpoCityAnalysis& a) {
  std::vector<double> row;
  row.reserve(kTotalFeatureCount58);
  for (double v : a.static_topology.values()) {
    row.push_back(ugg::detail::sanitize_finite(v, 0.0));
  }
  for (const auto& [nm, val] : a.cfg_features.named_features()) {
    (void)nm;
    row.push_back(ugg::detail::sanitize_finite(val, 0.0));
  }
  for (const auto& [nm, val] : a.csg_features.named_features()) {
    (void)nm;
    row.push_back(ugg::detail::sanitize_finite(val, 0.0));
  }
  return row;
}

inline std::vector<double> extract_grammar_vector_50(const ContextDpoCityAnalysis& a) {
  std::vector<double> row;
  row.reserve(kGrammarFeatureCount50);
  for (const auto& [nm, val] : a.cfg_features.named_features()) {
    (void)nm;
    row.push_back(ugg::detail::sanitize_finite(val, 0.0));
  }
  for (const auto& [nm, val] : a.csg_features.named_features()) {
    (void)nm;
    row.push_back(ugg::detail::sanitize_finite(val, 0.0));
  }
  return row;
}

inline Json csg_features_to_json(const dpo::CsgDerivationFeatures& fv) {
  Json j = Json::object();
  for (const auto& [name, val] : fv.named_features()) {
    j.set(name, ugg::detail::finite_or_null(val));
  }
  return j;
}

inline Json critical_pair_report_to_json(const dpo::CriticalPairReport& cp) {
  Json j = Json::object();
  j.set("total_non_ancestor_pairs", Json(static_cast<double>(cp.total_non_ancestor_pairs)));
  j.set("overlapping_pairs", Json(static_cast<double>(cp.overlapping_pairs)));
  j.set("critical_pairs", Json(static_cast<double>(cp.critical_pairs)));
  j.set("context_shift_pairs", Json(static_cast<double>(cp.context_shift_pairs)));
  j.set("nac_interference_pairs", Json(static_cast<double>(cp.nac_interference_pairs)));
  j.set("confluent_critical_pairs", Json(static_cast<double>(cp.confluent_critical_pairs)));
  j.set("dag_reentrancy_ratio", ugg::detail::finite_or_null(cp.dag_reentrancy_ratio));
  j.set("dag_ctx_edge_density", ugg::detail::finite_or_null(cp.dag_ctx_edge_density));
  j.set("parallel_independence_rate", ugg::detail::finite_or_null(cp.parallel_independence_rate));
  j.set("critical_pair_density", ugg::detail::finite_or_null(cp.critical_pair_density));
  j.set("dag_confluence_index", ugg::detail::finite_or_null(cp.dag_confluence_index));
  j.set("dag_box_fractal_dim", ugg::detail::finite_or_null(cp.dag_box_fractal_dim));
  j.set("dag_fractal_r2", ugg::detail::finite_or_null(cp.dag_fractal_r2));
  j.set("tree_box_fractal_dim", ugg::detail::finite_or_null(cp.tree_box_fractal_dim));
  j.set("fractal_dim_shift_dag_minus_tree",
        ugg::detail::finite_or_null(cp.fractal_dim_shift_dag_minus_tree));
  j.set("dag_height", Json(static_cast<double>(cp.dag_height)));
  j.set("tree_height", Json(static_cast<double>(cp.tree_height)));
  j.set("max_antichain_width", Json(static_cast<double>(cp.max_antichain_width)));
  j.set("dag_antichain_parallelism", ugg::detail::finite_or_null(cp.dag_antichain_parallelism));
  j.set("dag_causal_depth_ratio", ugg::detail::finite_or_null(cp.dag_causal_depth_ratio));
  return j;
}

inline Json context_info_to_json(const dpo::ContextInfoStats& info) {
  Json j = Json::object();
  j.set("cond_entropy_r_given_x", ugg::detail::finite_or_null(info.cond_entropy_r_given_x));
  j.set("cond_entropy_r_given_x_c_coarse",
        ugg::detail::finite_or_null(info.cond_entropy_r_given_x_c_coarse));
  j.set("cond_entropy_r_given_x_c_fine",
        ugg::detail::finite_or_null(info.cond_entropy_r_given_x_c_fine));
  j.set("cond_mi_coarse_raw", ugg::detail::finite_or_null(info.cond_mi_coarse_raw));
  j.set("cond_mi_coarse_mm", ugg::detail::finite_or_null(info.cond_mi_coarse_mm));
  j.set("cond_mi_fine_raw", ugg::detail::finite_or_null(info.cond_mi_fine_raw));
  j.set("cond_mi_fine_mm", ugg::detail::finite_or_null(info.cond_mi_fine_mm));
  j.set("context_uncertainty_reduction",
        ugg::detail::finite_or_null(info.context_uncertainty_reduction));
  j.set("in_sample_cfg_bits_per_node",
        ugg::detail::finite_or_null(info.in_sample_cfg_bits_per_node));
  j.set("in_sample_csg_bits_per_node",
        ugg::detail::finite_or_null(info.in_sample_csg_bits_per_node));
  j.set("in_sample_csg_bit_gain", ugg::detail::finite_or_null(info.in_sample_csg_bit_gain));
  return j;
}

inline Json causal_dag_to_json(const dpo::CausalDerivationDag& dag) {
  Json j = Json::object();
  j.set("root_step", Json(static_cast<double>(dag.root_step)));
  j.set("step_count", Json(static_cast<double>(dag.steps.size())));
  j.set("tree_edge_count", Json(static_cast<double>(dag.tree_edge_count)));
  j.set("ctx_edge_count", Json(static_cast<double>(dag.ctx_edge_count)));
  j.set("cross_branch_ctx_edge_count", Json(static_cast<double>(dag.cross_branch_ctx_edge_count)));
  j.set("total_edge_count", Json(static_cast<double>(dag.edges.size())));
  return j;
}

inline Json empirical_nacs_to_json(const EmpiricalNacSummary& n) {
  Json j = Json::object();
  j.set("total_steps", Json(static_cast<double>(n.total_steps)));
  j.set("cut_bottleneck_violations", Json(static_cast<double>(n.cut_bottleneck_violations)));
  j.set("mono_enclave_violations", Json(static_cast<double>(n.mono_enclave_violations)));
  j.set("lifeline_isolation_violations",
        Json(static_cast<double>(n.lifeline_isolation_violations)));
  j.set("any_nac_violations", Json(static_cast<double>(n.any_nac_violations)));
  j.set("cut_bottleneck_rate", ugg::detail::finite_or_null(n.cut_bottleneck_rate));
  j.set("mono_enclave_rate", ugg::detail::finite_or_null(n.mono_enclave_rate));
  j.set("lifeline_isolation_rate", ugg::detail::finite_or_null(n.lifeline_isolation_rate));
  j.set("any_nac_rate", ugg::detail::finite_or_null(n.any_nac_rate));
  return j;
}

inline Json context_dpo_city_analysis_to_json(const ContextDpoCityAnalysis& a) {
  Json out = Json::object();
  out.set("city_id", Json(a.city_id));
  out.set("level", Json(static_cast<double>(a.level)));
  out.set("alpha_ctx", ugg::detail::finite_or_null(a.alpha_ctx));
  out.set("lossless_replay_verified", Json(a.lossless_replay_verified));
  out.set("induction_gluing_valid", Json(a.induction_gluing_valid));
  out.set("replay_gluing_valid", Json(a.replay_gluing_valid));
  out.set("ehrig_gluing_verified", Json(a.induction_gluing_valid && a.replay_gluing_valid));

  Json gs = Json::object();
  const auto& gr = a.induced.hrg.grammar;
  gs.set("level", Json(static_cast<double>(gr.level)));
  gs.set("axiom_nonterminal", Json(static_cast<double>(gr.axiom_nonterminal)));
  gs.set("source_node_count", Json(static_cast<double>(gr.source_node_count)));
  gs.set("source_edge_count", Json(static_cast<double>(gr.source_edge_count)));
  gs.set("type_vocab_size", Json(static_cast<double>(gr.type_vocab_size)));
  gs.set("num_nonterminals", Json(static_cast<double>(gr.nonterminals.size())));
  gs.set("num_rules", Json(static_cast<double>(gr.rules.size())));
  gs.set("num_dpo_rules", Json(static_cast<double>(a.induced.model.dpo_rules.size())));
  gs.set("num_derivation_steps", Json(static_cast<double>(a.induced.dag.steps.size())));
  out.set("grammar_summary", std::move(gs));

  out.set("causal_dag", causal_dag_to_json(a.induced.dag));
  out.set("critical_pairs", critical_pair_report_to_json(a.induced.critical_pairs));
  out.set("context_info", context_info_to_json(a.induced.model.info_stats));
  out.set("empirical_nacs", empirical_nacs_to_json(a.empirical_nacs));
  out.set("static_topology_8", static_topology_8_to_json(a.static_topology));

  Json cfg_j = ugg::derivation_features_to_json(a.cfg_features);
  Json csg_j = csg_features_to_json(a.csg_features);
  Json gram50 = Json::object();
  for (const auto& [name, val] : a.cfg_features.named_features()) {
    gram50.set(name, ugg::detail::finite_or_null(val));
  }
  for (const auto& [name, val] : a.csg_features.named_features()) {
    gram50.set(name, ugg::detail::finite_or_null(val));
  }
  out.set("cfg_features_32", std::move(cfg_j));
  out.set("csg_features_18", std::move(csg_j));
  out.set("grammar_features_50", std::move(gram50));
  out.set("feature_names_58", Json(canonical_feature_names_58()));
  out.set("feature_families_58", Json(canonical_feature_families_58()));
  out.set("canonical_feature_vector_58", Json(extract_feature_vector_58(a)));
  out.set("canonical_grammar_vector_50", Json(extract_grammar_vector_50(a)));
  return out;
}

// ============================================================================
// 4. Matched-Ladder Prequential CSG vs CFG Cohort Comparison (Coarse & Fine)
// ============================================================================

struct PrequentialPairEntry {
  std::size_t source_idx = 0;
  std::size_t target_idx = 0;
  dpo::PrequentialComparison cmp{};
};

struct PrequentialCohortSummary {
  bool use_fine_context = false;
  double laplace_alpha = 0.5;
  double alpha_ctx = 2.0;
  std::vector<std::string> city_ids;
  std::vector<std::vector<double>> cfg_matrix;
  std::vector<std::vector<double>> csg_matrix;
  std::vector<std::vector<double>> delta_matrix;
  std::vector<PrequentialPairEntry> pairs;

  std::size_t n_off_diag_pairs = 0;
  double mean_cfg_bits_per_node = 0.0;
  double mean_csg_bits_per_node = 0.0;
  double mean_delta_bits_per_node = 0.0;
  double std_delta_bits_per_node = 0.0;
  double median_delta_bits_per_node = 0.0;
  std::size_t n_csg_wins = 0;
  std::size_t n_cfg_wins = 0;
  std::size_t n_ties = 0;
  double csg_win_rate = 0.0;
  double wilcoxon_signed_rank_p = 1.0;
  double sign_test_p = 1.0;
  double paired_sign_flip_p = 1.0;
  double max_abs_diff = 0.0;
};

inline PrequentialCohortSummary compute_prequential_csg_vs_cfg_cohort(
    const std::vector<dpo::ContextDpoResult>& cities,
    const std::vector<std::string>& city_ids,
    double laplace_alpha = 0.5,
    double alpha_ctx = 2.0,
    bool use_fine_context = false,
    std::uint64_t seed = 20261202ULL) {
  const std::size_t M = cities.size();
  PrequentialCohortSummary out{};
  out.use_fine_context = use_fine_context;
  out.laplace_alpha = laplace_alpha;
  out.alpha_ctx = alpha_ctx;
  out.city_ids = city_ids;
  out.cfg_matrix.assign(M, std::vector<double>(M, 0.0));
  out.csg_matrix.assign(M, std::vector<double>(M, 0.0));
  out.delta_matrix.assign(M, std::vector<double>(M, 0.0));
  if (M == 0) return out;

  const std::size_t total = M * M;
  std::vector<dpo::PrequentialComparison> flat(total);

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
  for (std::ptrdiff_t idx = 0; idx < static_cast<std::ptrdiff_t>(total); ++idx) {
    const std::size_t u = static_cast<std::size_t>(idx);
    const std::size_t i = u / M;
    const std::size_t j = u % M;
    flat[u] = dpo::prequential_csg_vs_cfg(
        cities[i].model, cities[j], laplace_alpha, alpha_ctx, use_fine_context);
  }

  out.pairs.reserve(total);
  std::vector<double> off_cfg;
  std::vector<double> off_csg;
  std::vector<double> off_delta;
  off_cfg.reserve(M > 1 ? M * (M - 1) : 0);
  off_csg.reserve(M > 1 ? M * (M - 1) : 0);
  off_delta.reserve(M > 1 ? M * (M - 1) : 0);

  for (std::size_t i = 0; i < M; ++i) {
    for (std::size_t j = 0; j < M; ++j) {
      const auto& c = flat[i * M + j];
      out.cfg_matrix[i][j] = c.cfg_bits_per_node;
      out.csg_matrix[i][j] = c.csg_bits_per_node;
      out.delta_matrix[i][j] = c.delta_bits_per_node;
      out.max_abs_diff = std::max(out.max_abs_diff, std::fabs(c.cfg_bits_per_node - c.csg_bits_per_node));
      out.pairs.push_back(PrequentialPairEntry{i, j, c});
      if (i != j) {
        off_cfg.push_back(c.cfg_bits_per_node);
        off_csg.push_back(c.csg_bits_per_node);
        off_delta.push_back(c.delta_bits_per_node);
        if (c.delta_bits_per_node > 1e-12) ++out.n_csg_wins;
        else if (c.delta_bits_per_node < -1e-12) ++out.n_cfg_wins;
        else ++out.n_ties;
      }
    }
  }

  out.n_off_diag_pairs = off_delta.size();
  if (!off_delta.empty()) {
    out.mean_cfg_bits_per_node = ugg::detail::mean_and_sd(off_cfg).first;
    out.mean_csg_bits_per_node = ugg::detail::mean_and_sd(off_csg).first;
    std::tie(out.mean_delta_bits_per_node, out.std_delta_bits_per_node) =
        ugg::detail::mean_and_sd(off_delta);
    out.median_delta_bits_per_node = detail::median_of_vector(off_delta);
    out.csg_win_rate =
        static_cast<double>(out.n_csg_wins) / static_cast<double>(out.n_off_diag_pairs);
    out.wilcoxon_signed_rank_p = ugg::detail::wilcoxon_signed_rank_p(off_cfg, off_csg);
    out.sign_test_p = detail::exact_sign_test_p(out.n_csg_wins, out.n_cfg_wins);
    out.paired_sign_flip_p = ugg::detail::paired_sign_flip_p(
        off_cfg, off_csg, seed ^ (use_fine_context ? 0xF19E0096ULL : 0xC0A25E12ULL), 2000);
  }
  return out;
}

inline Json prequential_cohort_to_json(const PrequentialCohortSummary& r,
                                       bool include_pair_list = true) {
  auto mat_to_json = [](const std::vector<std::vector<double>>& mat) {
    Json m = Json::array();
    for (const auto& row : mat) {
      Json rj = Json::array();
      for (double v : row) rj.push(ugg::detail::finite_or_null(v));
      m.push(std::move(rj));
    }
    return m;
  };

  Json j = Json::object();
  j.set("context_granularity", Json(r.use_fine_context ? "fine_96" : "coarse_12"));
  j.set("num_context_states",
        Json(static_cast<double>(r.use_fine_context ? dpo::AmbientContextSignature::kNumFineContexts
                                                    : dpo::AmbientContextSignature::kNumCoarseContexts)));
  j.set("laplace_alpha", ugg::detail::finite_or_null(r.laplace_alpha));
  j.set("alpha_ctx", ugg::detail::finite_or_null(r.alpha_ctx));
  j.set("city_ids", Json(r.city_ids));
  j.set("n_off_diag_pairs", Json(static_cast<double>(r.n_off_diag_pairs)));
  j.set("mean_cfg_bits_per_node", ugg::detail::finite_or_null(r.mean_cfg_bits_per_node));
  j.set("mean_csg_bits_per_node", ugg::detail::finite_or_null(r.mean_csg_bits_per_node));
  j.set("mean_delta_bits_per_node", ugg::detail::finite_or_null(r.mean_delta_bits_per_node));
  j.set("std_delta_bits_per_node", ugg::detail::finite_or_null(r.std_delta_bits_per_node));
  j.set("median_delta_bits_per_node", ugg::detail::finite_or_null(r.median_delta_bits_per_node));
  j.set("n_csg_wins", Json(static_cast<double>(r.n_csg_wins)));
  j.set("n_cfg_wins", Json(static_cast<double>(r.n_cfg_wins)));
  j.set("n_ties", Json(static_cast<double>(r.n_ties)));
  j.set("csg_win_rate", ugg::detail::finite_or_null(r.csg_win_rate));
  j.set("wilcoxon_signed_rank_p", ugg::detail::finite_or_null(r.wilcoxon_signed_rank_p));
  j.set("sign_test_p", ugg::detail::finite_or_null(r.sign_test_p));
  j.set("paired_sign_flip_p", ugg::detail::finite_or_null(r.paired_sign_flip_p));
  j.set("max_abs_diff", ugg::detail::finite_or_null(r.max_abs_diff));
  j.set("cfg_matrix_bits_per_node", mat_to_json(r.cfg_matrix));
  j.set("csg_matrix_bits_per_node", mat_to_json(r.csg_matrix));
  j.set("delta_matrix_bits_per_node", mat_to_json(r.delta_matrix));

  if (include_pair_list) {
    Json parr = Json::array();
    for (const auto& pe : r.pairs) {
      Json pj = Json::object();
      pj.set("source_idx", Json(static_cast<double>(pe.source_idx)));
      pj.set("target_idx", Json(static_cast<double>(pe.target_idx)));
      pj.set("source_city",
             Json(pe.source_idx < r.city_ids.size() ? r.city_ids[pe.source_idx] : ""));
      pj.set("target_city",
             Json(pe.target_idx < r.city_ids.size() ? r.city_ids[pe.target_idx] : ""));
      pj.set("is_self", Json(pe.source_idx == pe.target_idx));
      pj.set("L_CFG", ugg::detail::finite_or_null(pe.cmp.cfg_bits_per_node));
      pj.set("L_CSG", ugg::detail::finite_or_null(pe.cmp.csg_bits_per_node));
      pj.set("delta_bits_per_node", ugg::detail::finite_or_null(pe.cmp.delta_bits_per_node));
      pj.set("relative_bit_reduction", ugg::detail::finite_or_null(pe.cmp.relative_bit_reduction));
      pj.set("target_steps", Json(static_cast<double>(pe.cmp.target_steps)));
      pj.set("exact_nt_rule_hits", Json(static_cast<double>(pe.cmp.exact_nt_rule_hits)));
      pj.set("exact_ctx_hits", Json(static_cast<double>(pe.cmp.exact_ctx_hits)));
      pj.set("class_backoff_hits", Json(static_cast<double>(pe.cmp.class_backoff_hits)));
      pj.set("rank_backoff_hits", Json(static_cast<double>(pe.cmp.rank_backoff_hits)));
      pj.set("unseen_hits", Json(static_cast<double>(pe.cmp.unseen_hits)));
      parr.push(std::move(pj));
    }
    j.set("pairs", std::move(parr));
  }
  return j;
}

// ============================================================================
// 5. Dual 4-Axis & 3-Axis (E1, E3, E4) Ledger Parser, Nested 5-Model Poset
//    Benchmark, Exact 64-Coalition 6-Family Shapley & 8-Coalition 3-Way Shapley
// ============================================================================

struct DualPosetLedger {
  ugg::CityResilienceLedger primary_4axis{};
  std::vector<std::array<int, 4>> external_axes_ordinal;  // E1, E2, E3, E4 per city
  bool has_external_axes = false;
  std::vector<std::pair<std::size_t, std::size_t>> strict_pairs_3axis;
  std::vector<std::pair<std::size_t, std::size_t>> majority_pairs_3axis;
};

// Parse both the 4-axis primary partial-order ledger and derive the exact 100%
// non-topological 3-axis (E1, E3, E4) witness dropping E2_published_network_hazard_robustness.
inline DualPosetLedger parse_dual_resilience_ledger(const Json& lj) {
  DualPosetLedger out{};
  out.primary_4axis = ugg::parse_city_resilience_ledger(lj);
  const std::size_t n = out.primary_4axis.cities.size();
  out.external_axes_ordinal.assign(n, {0, 0, 0, 0});

  if (const Json* cp = lj.find("cities"); cp && cp->is_array()) {
    std::size_t found_axes = 0;
    for (const auto& cj : cp->as_array()) {
      if (!cj.is_object()) continue;
      const std::string cid = cj["city_id"].text();
      const auto it = out.primary_4axis.id_to_index.find(cid);
      if (it == out.primary_4axis.id_to_index.end()) continue;
      if (const Json* ax = cj.find("external_axes_ordinal"); ax && ax->is_object()) {
        auto read_ax = [&](const char* k1, const char* k2) -> int {
          if (const Json* p = ax->find(k1); p && p->is_number()) {
            return static_cast<int>(std::llround(p->as_number()));
          }
          if (const Json* p = ax->find(k2); p && p->is_number()) {
            return static_cast<int>(std::llround(p->as_number()));
          }
          return 0;
        };
        out.external_axes_ordinal[it->second] = {
            read_ax("E1_io_structural_resilience", "E1"),
            read_ax("E2_published_network_hazard_robustness", "E2"),
            read_ax("E3_empirical_disaster_loss_recovery", "E3"),
            read_ax("E4_urban_service_lifeline_equity", "E4")
        };
        ++found_axes;
      }
    }
    out.has_external_axes = (found_axes == n && n >= 2);
  }

  if (out.has_external_axes) {
    // Exact 3-axis (E1, E3, E4) consensus rule matching the 4-axis ledger rule:
    // - Strict 3-axis dominance: a >= b on all 3 axes AND (a > b on >= 2 axes OR sum(a - b) >= 2)
    //   (strictly excludes weak single-axis margin of 1).
    // - Majority 3-axis dominance: a > b on >= 2 of the 3 axes.
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        const std::array<int, 3> ds = {
            out.external_axes_ordinal[i][0] - out.external_axes_ordinal[j][0],
            out.external_axes_ordinal[i][2] - out.external_axes_ordinal[j][2],
            out.external_axes_ordinal[i][3] - out.external_axes_ordinal[j][3]
        };
        int a_gt = 0;
        int b_gt = 0;
        int s = 0;
        for (int d : ds) {
          if (d > 0) ++a_gt;
          else if (d < 0) ++b_gt;
          s += d;
        }
        if (b_gt == 0 && (a_gt >= 2 || s >= 2)) {
          out.strict_pairs_3axis.push_back({i, j});
        } else if (a_gt == 0 && (b_gt >= 2 || -s >= 2)) {
          out.strict_pairs_3axis.push_back({j, i});
        }
        if (a_gt >= 2) {
          out.majority_pairs_3axis.push_back({i, j});
        } else if (b_gt >= 2) {
          out.majority_pairs_3axis.push_back({j, i});
        }
      }
    }
  }
  return out;
}

struct Shapley6FamilyResult {
  std::array<std::string, kNumGrammarFamilies6> family_names;
  std::array<double, kNumGrammarFamilies6> shapley_values{};
  std::array<double, 64> coalition_values{};
  double v_empty = 0.5;
  double v_full = 0.5;
  double shapley_sum = 0.0;
  double efficiency_residual = 0.0;
};

struct Shapley3MacroGroupResult {
  std::array<std::string, kNumMacroGroups3> group_names;
  std::array<double, kNumMacroGroups3> shapley_values{};
  std::array<double, 8> coalition_values{};
  double v_empty = 0.5;
  double v_full = 0.5;
  double shapley_sum = 0.0;
  double efficiency_residual = 0.0;
};

struct NestedPosetUplifts {
  double loco_strict_csg_over_cfg = 0.0;
  double loco_strict_csg_over_static_cfg = 0.0;
  double loco_strict_grammar_over_static = 0.0;
  double kfold_both_csg_over_cfg = 0.0;
  double kfold_any_csg_over_cfg = 0.0;
  double losro_all_csg_over_cfg = 0.0;
  double losro_all_csg_over_static_cfg = 0.0;
  double losro_all_grammar_over_static = 0.0;
};

struct NestedPosetEvalReport {
  std::string poset_label;
  std::size_t n_cities = 0;
  std::size_t n_features = 0;
  std::size_t n_strict_pairs = 0;
  std::size_t n_majority_pairs = 0;
  std::size_t n_regions = 0;
  std::vector<ugg::SingleFeatureDiagnostic> single_features;
  std::vector<ugg::FamilyModelBenchmark> nested_models;
  NestedPosetUplifts uplifts{};
  Shapley6FamilyResult shapley_6family{};
  Shapley3MacroGroupResult shapley_3way_macro_loco{};
  Shapley3MacroGroupResult shapley_3way_macro_losro{};
};

inline NestedPosetEvalReport evaluate_nested_poset_single(
    const ugg::PartialOrderEvalInput& in,
    const ugg::PartialOrderEvalConfig& cfg,
    const std::string& poset_label) {
  NestedPosetEvalReport rep{};
  rep.poset_label = poset_label;
  const std::size_t M = in.X.size();
  const std::size_t P = M > 0 ? in.X[0].size() : 0;
  rep.n_cities = M;
  rep.n_features = P;
  rep.n_strict_pairs = in.strict_pairs.size();
  rep.n_majority_pairs = in.majority_pairs.size();
  {
    std::set<std::string> uniq_reg(in.regions.begin(), in.regions.end());
    rep.n_regions = uniq_reg.size();
  }
  if (M < 2 || P == 0 || in.strict_pairs.empty()) return rep;

  // 1. Net dominance index from strict_pairs (strictly external) + confound residualization.
  std::vector<double> net_dom(M, 0.0);
  if (M > 1) {
    for (const auto& [a, b] : in.strict_pairs) {
      if (a < M) net_dom[a] += 1.0;
      if (b < M) net_dom[b] -= 1.0;
    }
    const double inv_m1 = 1.0 / static_cast<double>(M - 1);
    for (double& v : net_dom) v *= inv_m1;
  }
  const std::vector<double> resid_net_dom =
      (in.confounds.size() == M) ? ugg::stats::residualize_on_confounds(net_dom, in.confounds)
                                 : net_dom;

  // Pre-generate deterministic city-label permutations for slot-indexed OpenMP parity.
  const std::size_t B = cfg.n_permutations;
  std::vector<std::vector<std::size_t>> perms(B, std::vector<std::size_t>(M));
  for (std::size_t b = 0; b < B; ++b) {
    std::iota(perms[b].begin(), perms[b].end(), static_cast<std::size_t>(0));
    calx::random::Stream rng(cfg.seed, 0xC56A0204u, static_cast<std::uint32_t>(b),
                             static_cast<std::uint32_t>(M));
    for (std::size_t i = M - 1; i > 0; --i) {
      const std::size_t j = static_cast<std::size_t>(rng.below(i + 1));
      std::swap(perms[b][i], perms[b][j]);
    }
  }

  const std::size_t np_s = in.strict_pairs.size();
  const std::size_t n2_s = 2 * np_s;
  const std::size_t mi_bins =
      np_s > 0 ? std::clamp<std::size_t>(
                     static_cast<std::size_t>(std::sqrt(static_cast<double>(np_s) / 4.0)), 2, 6)
               : 2;
  std::vector<std::size_t> y_bin(n2_s, 0);
  for (std::size_t r = 0; r < np_s; ++r) y_bin[r] = 1;

  // 2. Single-feature diagnostics & confound-residualized partial concordance (slot-indexed OpenMP).
  rep.single_features.resize(P);
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
  for (std::ptrdiff_t ki = 0; ki < static_cast<std::ptrdiff_t>(P); ++ki) {
    const std::size_t k = static_cast<std::size_t>(ki);
    ugg::SingleFeatureDiagnostic sfd{};
    sfd.index = k;
    sfd.name = k < in.feature_names.size() ? in.feature_names[k] : ("f_" + std::to_string(k));
    sfd.family = k < in.feature_families.size() ? in.feature_families[k] : 0;

    std::vector<double> col(M, 0.0);
    for (std::size_t i = 0; i < M; ++i) col[i] = in.X[i][k];
    const std::vector<double> rcol =
        (in.confounds.size() == M) ? ugg::stats::residualize_on_confounds(col, in.confounds) : col;

    sfd.strict = ugg::stats::evaluate_pairwise_scores(col, in.strict_pairs);
    sfd.majority = ugg::stats::evaluate_pairwise_scores(col, in.majority_pairs);
    sfd.partial_strict = ugg::stats::evaluate_pairwise_scores(rcol, in.strict_pairs);
    sfd.partial_corr_net_dominance = ugg::stats::pearson_corr(rcol, resid_net_dom);

    if (np_s > 0) {
      std::vector<double> diffs(n2_s, 0.0);
      for (std::size_t r = 0; r < np_s; ++r) {
        const double d = col[in.strict_pairs[r].first] - col[in.strict_pairs[r].second];
        diffs[r] = d;
        diffs[np_s + r] = -d;
      }
      std::size_t actual_bins = 1;
      const auto bx = ugg::stats::quantile_bin_vector(diffs, mi_bins, actual_bins);
      sfd.pairwise_mi_bits = ugg::stats::miller_madow_mi_bits(bx, actual_bins, y_bin, 2);
    }

    if (B > 0) {
      std::vector<double> pcol(M, 0.0);
      std::vector<double> prcol(M, 0.0);
      const double obs_s = std::fabs(sfd.strict.kendall_tau);
      const double obs_m = std::fabs(sfd.majority.kendall_tau);
      const double obs_p = std::fabs(sfd.partial_strict.kendall_tau);
      std::size_t ge_s = 0;
      std::size_t ge_m = 0;
      std::size_t ge_p = 0;
      for (std::size_t b = 0; b < B; ++b) {
        const auto& perm = perms[b];
        for (std::size_t i = 0; i < M; ++i) {
          pcol[i] = col[perm[i]];
          prcol[i] = rcol[perm[i]];
        }
        if (std::fabs(ugg::stats::evaluate_pairwise_scores(pcol, in.strict_pairs).kendall_tau) >=
            obs_s - 1e-12) {
          ++ge_s;
        }
        if (std::fabs(ugg::stats::evaluate_pairwise_scores(prcol, in.strict_pairs).kendall_tau) >=
            obs_p - 1e-12) {
          ++ge_p;
        }
        if (!in.majority_pairs.empty()) {
          if (std::fabs(ugg::stats::evaluate_pairwise_scores(pcol, in.majority_pairs).kendall_tau) >=
              obs_m - 1e-12) {
            ++ge_m;
          }
        }
      }
      const double denom = static_cast<double>(B + 1);
      sfd.strict_perm_p = static_cast<double>(ge_s + 1) / denom;
      sfd.majority_perm_p =
          !in.majority_pairs.empty() ? (static_cast<double>(ge_m + 1) / denom) : 1.0;
      sfd.partial_strict_perm_p = static_cast<double>(ge_p + 1) / denom;
    }

    rep.single_features[k] = std::move(sfd);
  }

  // Benjamini-Hochberg FDR q-values across all P features.
  {
    std::vector<double> ps(P, 1.0);
    std::vector<double> pm(P, 1.0);
    std::vector<double> pp(P, 1.0);
    for (std::size_t k = 0; k < P; ++k) {
      ps[k] = rep.single_features[k].strict_perm_p;
      pm[k] = rep.single_features[k].majority_perm_p;
      pp[k] = rep.single_features[k].partial_strict_perm_p;
    }
    const auto qs = ugg::stats::benjamini_hochberg_fdr(ps);
    const auto qm = ugg::stats::benjamini_hochberg_fdr(pm);
    const auto qp = ugg::stats::benjamini_hochberg_fdr(pp);
    for (std::size_t k = 0; k < P; ++k) {
      rep.single_features[k].strict_fdr_q = qs[k];
      rep.single_features[k].majority_fdr_q = qm[k];
      rep.single_features[k].partial_strict_fdr_q = qp[k];
    }
  }

  // 3. Partition feature indices into Static (0), CFG Families 1..5, and CSG Family 6.
  std::array<std::vector<std::size_t>, 7> by_fam;
  std::vector<std::size_t> static_cols;
  std::vector<std::size_t> cfg_cols;
  std::vector<std::size_t> csg_cols;
  std::vector<std::size_t> cfg_plus_csg_cols;
  std::vector<std::size_t> static_plus_cfg_cols;
  std::vector<std::size_t> all_cols;

  for (std::size_t k = 0; k < P; ++k) {
    const int f = k < in.feature_families.size() ? in.feature_families[k] : 1;
    if (f >= 0 && f <= 6) by_fam[static_cast<std::size_t>(f)].push_back(k);
    if (f == 0) {
      static_cols.push_back(k);
      static_plus_cfg_cols.push_back(k);
      all_cols.push_back(k);
    } else if (f >= 1 && f <= 5) {
      cfg_cols.push_back(k);
      cfg_plus_csg_cols.push_back(k);
      static_plus_cfg_cols.push_back(k);
      all_cols.push_back(k);
    } else if (f == 6) {
      csg_cols.push_back(k);
      cfg_plus_csg_cols.push_back(k);
      all_cols.push_back(k);
    }
  }

  // 4. Nested 5-Model Ladder across LOCO, 5-Fold Stratified, and LOSRO CV (slot-indexed OpenMP).
  struct NestedSpec {
    std::string name;
    std::vector<std::size_t> cols;
  };
  const std::vector<NestedSpec> specs = {
      {"Static", static_cols},
      {"CFG", cfg_cols},
      {"CSG_Only", csg_cols},
      {"CFG_Plus_CSG", cfg_plus_csg_cols},
      {"Static_Plus_CFG_Plus_CSG", all_cols}
  };

  rep.nested_models.resize(specs.size());
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
  for (std::ptrdiff_t si = 0; si < static_cast<std::ptrdiff_t>(specs.size()); ++si) {
    const auto& sp = specs[static_cast<std::size_t>(si)];
    ugg::FamilyModelBenchmark bm{};
    bm.model_name = sp.name;
    bm.feature_indices = sp.cols;
    bm.includes_fold_preq = false;
    bm.fold_internal_mrmr = false;

    bm.loco_strict =
        ugg::detail::evaluate_loco_cv(in, sp.cols, in.strict_pairs, cfg.l2_lambda, false);
    bm.loco_majority =
        ugg::detail::evaluate_loco_cv(in, sp.cols, in.majority_pairs, cfg.l2_lambda, false);
    bm.kfold_strict = ugg::detail::evaluate_kfold_cv(
        in, sp.cols, in.strict_pairs, cfg.l2_lambda, cfg.n_cv_folds, false);
    bm.kfold_majority = ugg::detail::evaluate_kfold_cv(
        in, sp.cols, in.majority_pairs, cfg.l2_lambda, cfg.n_cv_folds, false);
    bm.losro_strict =
        ugg::detail::evaluate_losro_cv(in, sp.cols, in.strict_pairs, cfg.l2_lambda, false);
    bm.losro_majority =
        ugg::detail::evaluate_losro_cv(in, sp.cols, in.majority_pairs, cfg.l2_lambda, false);

    rep.nested_models[static_cast<std::size_t>(si)] = std::move(bm);
  }

  // 5. Exact 2^6 = 64-Coalition Shapley Attribution across Families 1..6 (slot-indexed OpenMP).
  for (std::size_t f = 0; f < kNumGrammarFamilies6; ++f) {
    rep.shapley_6family.family_names[f] = kGrammarFamilyNames6[f];
  }
  std::array<double, 64> coal64{};
  coal64[0] = 0.5;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
  for (int mask = 1; mask < 64; ++mask) {
    std::vector<std::size_t> cols;
    for (std::size_t f = 0; f < kNumGrammarFamilies6; ++f) {
      if ((mask >> f) & 1) {
        const auto& fc = by_fam[f + 1];
        cols.insert(cols.end(), fc.begin(), fc.end());
      }
    }
    const auto res = ugg::detail::evaluate_loco_cv(in, cols, in.strict_pairs, cfg.l2_lambda, false);
    coal64[static_cast<std::size_t>(mask)] = res.pooled.c_index_signed;
  }
  rep.shapley_6family.coalition_values = coal64;
  rep.shapley_6family.v_empty = coal64[0];
  rep.shapley_6family.v_full = coal64[63];

  constexpr std::array<double, 7> kFact6 = {1.0, 1.0, 2.0, 6.0, 24.0, 120.0, 720.0};
  double phi6_sum = 0.0;
  for (std::size_t i = 0; i < kNumGrammarFamilies6; ++i) {
    double phi = 0.0;
    const int bit_i = 1 << i;
    for (int mask = 0; mask < 64; ++mask) {
      if (mask & bit_i) continue;
      std::size_t sz = 0;
      for (std::size_t b = 0; b < kNumGrammarFamilies6; ++b) {
        if ((mask >> b) & 1) ++sz;
      }
      const double w =
          (kFact6[sz] * kFact6[kNumGrammarFamilies6 - sz - 1u]) / kFact6[kNumGrammarFamilies6];
      phi += w * (coal64[static_cast<std::size_t>(mask | bit_i)] -
                  coal64[static_cast<std::size_t>(mask)]);
    }
    rep.shapley_6family.shapley_values[i] = phi;
    phi6_sum += phi;
  }
  rep.shapley_6family.shapley_sum = phi6_sum;
  rep.shapley_6family.efficiency_residual =
      std::fabs(phi6_sum - (rep.shapley_6family.v_full - rep.shapley_6family.v_empty));

  // 6. Exact 2^3 = 8-Coalition 3-Way Nested Macro-Group Shapley:
  //    Group 0 = Static, Group 1 = CFG_Syntax_5A, Group 2 = CSG_Context_5B.
  const std::array<std::vector<std::size_t>, kNumMacroGroups3> macro_cols = {
      static_cols, cfg_cols, csg_cols};
  for (std::size_t g = 0; g < kNumMacroGroups3; ++g) {
    rep.shapley_3way_macro_loco.group_names[g] = kMacroGroupNames3[g];
    rep.shapley_3way_macro_losro.group_names[g] = kMacroGroupNames3[g];
  }
  std::array<double, 8> coal8_loco{};
  std::array<double, 8> coal8_losro{};
  coal8_loco[0] = 0.5;
  coal8_losro[0] = 0.5;

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
  for (int mask = 1; mask < 8; ++mask) {
    std::vector<std::size_t> cols;
    for (std::size_t g = 0; g < kNumMacroGroups3; ++g) {
      if ((mask >> g) & 1) {
        cols.insert(cols.end(), macro_cols[g].begin(), macro_cols[g].end());
      }
    }
    const auto r_loco =
        ugg::detail::evaluate_loco_cv(in, cols, in.strict_pairs, cfg.l2_lambda, false);
    coal8_loco[static_cast<std::size_t>(mask)] = r_loco.pooled.c_index_signed;
    if (rep.n_regions >= 2) {
      const auto r_losro =
          ugg::detail::evaluate_losro_cv(in, cols, in.strict_pairs, cfg.l2_lambda, false);
      coal8_losro[static_cast<std::size_t>(mask)] = r_losro.all_test.c_index_signed;
    } else {
      coal8_losro[static_cast<std::size_t>(mask)] = 0.5;
    }
  }

  auto finish_shapley3 = [](Shapley3MacroGroupResult& sh, const std::array<double, 8>& cv) {
    constexpr std::array<double, 4> kFact3 = {1.0, 1.0, 2.0, 6.0};
    sh.coalition_values = cv;
    sh.v_empty = cv[0];
    sh.v_full = cv[7];
    double psum = 0.0;
    for (std::size_t i = 0; i < kNumMacroGroups3; ++i) {
      double phi = 0.0;
      const int bit_i = 1 << i;
      for (int mask = 0; mask < 8; ++mask) {
        if (mask & bit_i) continue;
        std::size_t sz = 0;
        for (std::size_t b = 0; b < kNumMacroGroups3; ++b) {
          if ((mask >> b) & 1) ++sz;
        }
        const double w =
            (kFact3[sz] * kFact3[kNumMacroGroups3 - sz - 1u]) / kFact3[kNumMacroGroups3];
        phi += w * (cv[static_cast<std::size_t>(mask | bit_i)] - cv[static_cast<std::size_t>(mask)]);
      }
      sh.shapley_values[i] = phi;
      psum += phi;
    }
    sh.shapley_sum = psum;
    sh.efficiency_residual = std::fabs(psum - (sh.v_full - sh.v_empty));
  };
  finish_shapley3(rep.shapley_3way_macro_loco, coal8_loco);
  finish_shapley3(rep.shapley_3way_macro_losro, coal8_losro);

  // 7. Nested uplift deltas (reusing exact coalition values: mask 3 = Static+CFG, mask 7 = Static+CFG+CSG).
  const auto& bm_static = rep.nested_models[0];
  const auto& bm_cfg = rep.nested_models[1];
  const auto& bm_cfg_csg = rep.nested_models[3];
  const auto& bm_full = rep.nested_models[4];

  rep.uplifts.loco_strict_csg_over_cfg =
      bm_cfg_csg.loco_strict.pooled.c_index_signed - bm_cfg.loco_strict.pooled.c_index_signed;
  rep.uplifts.loco_strict_csg_over_static_cfg =
      bm_full.loco_strict.pooled.c_index_signed - coal8_loco[3];
  rep.uplifts.loco_strict_grammar_over_static =
      bm_cfg_csg.loco_strict.pooled.c_index_signed - bm_static.loco_strict.pooled.c_index_signed;
  rep.uplifts.kfold_both_csg_over_cfg =
      bm_cfg_csg.kfold_strict.both_held_out.c_index_signed -
      bm_cfg.kfold_strict.both_held_out.c_index_signed;
  rep.uplifts.kfold_any_csg_over_cfg =
      bm_cfg_csg.kfold_strict.any_held_out.c_index_signed -
      bm_cfg.kfold_strict.any_held_out.c_index_signed;
  rep.uplifts.losro_all_csg_over_cfg =
      bm_cfg_csg.losro_strict.all_test.c_index_signed -
      bm_cfg.losro_strict.all_test.c_index_signed;
  rep.uplifts.losro_all_csg_over_static_cfg =
      bm_full.losro_strict.all_test.c_index_signed - coal8_losro[3];
  rep.uplifts.losro_all_grammar_over_static =
      bm_cfg_csg.losro_strict.all_test.c_index_signed -
      bm_static.losro_strict.all_test.c_index_signed;

  return rep;
}

inline Json nested_poset_report_to_json(const NestedPosetEvalReport& rep) {
  Json out = Json::object();
  out.set("poset_label", Json(rep.poset_label));
  out.set("n_cities", Json(static_cast<double>(rep.n_cities)));
  out.set("n_features", Json(static_cast<double>(rep.n_features)));
  out.set("n_strict_pairs", Json(static_cast<double>(rep.n_strict_pairs)));
  out.set("n_majority_pairs", Json(static_cast<double>(rep.n_majority_pairs)));
  out.set("n_regions", Json(static_cast<double>(rep.n_regions)));

  Json sarr = Json::array();
  for (const auto& s : rep.single_features) {
    Json sj = Json::object();
    sj.set("index", Json(static_cast<double>(s.index)));
    sj.set("name", Json(s.name));
    sj.set("family", Json(static_cast<double>(s.family)));
    sj.set("strict_c_index_signed", ugg::detail::finite_or_null(s.strict.c_index_signed));
    sj.set("strict_c_index_abs", ugg::detail::finite_or_null(s.strict.c_index_abs));
    sj.set("strict_direction", Json(static_cast<double>(s.strict.direction)));
    sj.set("strict_kendall_tau", ugg::detail::finite_or_null(s.strict.kendall_tau));
    sj.set("strict_perm_p", ugg::detail::finite_or_null(s.strict_perm_p));
    sj.set("strict_fdr_q", ugg::detail::finite_or_null(s.strict_fdr_q));
    sj.set("majority_c_index_signed", ugg::detail::finite_or_null(s.majority.c_index_signed));
    sj.set("majority_c_index_abs", ugg::detail::finite_or_null(s.majority.c_index_abs));
    sj.set("majority_kendall_tau", ugg::detail::finite_or_null(s.majority.kendall_tau));
    sj.set("majority_perm_p", ugg::detail::finite_or_null(s.majority_perm_p));
    sj.set("majority_fdr_q", ugg::detail::finite_or_null(s.majority_fdr_q));
    sj.set("pairwise_mi_bits", ugg::detail::finite_or_null(s.pairwise_mi_bits));
    sj.set("partial_strict_c_index_signed",
           ugg::detail::finite_or_null(s.partial_strict.c_index_signed));
    sj.set("partial_strict_c_index_abs", ugg::detail::finite_or_null(s.partial_strict.c_index_abs));
    sj.set("tau_partial", ugg::detail::finite_or_null(s.partial_strict.kendall_tau));
    sj.set("partial_strict_kendall_tau", ugg::detail::finite_or_null(s.partial_strict.kendall_tau));
    sj.set("partial_strict_perm_p", ugg::detail::finite_or_null(s.partial_strict_perm_p));
    sj.set("partial_strict_fdr_q", ugg::detail::finite_or_null(s.partial_strict_fdr_q));
    sj.set("partial_corr_net_dominance",
           ugg::detail::finite_or_null(s.partial_corr_net_dominance));
    sarr.push(std::move(sj));
  }
  out.set("single_feature_diagnostics", std::move(sarr));

  auto loco_to_json = [](const ugg::LocoCvResult& lc) {
    Json j = Json::object();
    j.set("pooled", ugg::pairwise_metrics_to_json(lc.pooled));
    j.set("mean_city_c_index", ugg::detail::finite_or_null(lc.mean_city_c_index));
    j.set("n_evaluated_cities", Json(static_cast<double>(lc.n_evaluated_cities)));
    Json sc = Json::array();
    for (double v : lc.held_out_city_scores) sc.push(ugg::detail::finite_or_null(v));
    j.set("held_out_city_scores", std::move(sc));
    return j;
  };
  auto kfold_to_json = [](const ugg::StratifiedKFoldCvResult& kf) {
    Json j = Json::object();
    j.set("n_folds", Json(static_cast<double>(kf.n_folds)));
    j.set("both_held_out", ugg::pairwise_metrics_to_json(kf.both_held_out));
    j.set("any_held_out", ugg::pairwise_metrics_to_json(kf.any_held_out));
    return j;
  };
  auto losro_to_json = [](const ugg::LosroCvResult& lr) {
    Json j = Json::object();
    j.set("within_region", ugg::pairwise_metrics_to_json(lr.within_region));
    j.set("cross_region", ugg::pairwise_metrics_to_json(lr.cross_region));
    j.set("all_test", ugg::pairwise_metrics_to_json(lr.all_test));
    Json pr = Json::array();
    for (const auto& r : lr.per_region) {
      Json rj = Json::object();
      rj.set("region", Json(r.region));
      rj.set("n_cities", Json(static_cast<double>(r.n_cities)));
      rj.set("within_region", ugg::pairwise_metrics_to_json(r.within_region));
      rj.set("cross_region", ugg::pairwise_metrics_to_json(r.cross_region));
      rj.set("all_test", ugg::pairwise_metrics_to_json(r.all_test));
      pr.push(std::move(rj));
    }
    j.set("per_region", std::move(pr));
    return j;
  };

  Json barr = Json::array();
  for (const auto& bm : rep.nested_models) {
    Json bj = Json::object();
    bj.set("model_name", Json(bm.model_name));
    bj.set("n_features", Json(static_cast<double>(bm.feature_indices.size())));
    bj.set("loco_strict", loco_to_json(bm.loco_strict));
    bj.set("loco_majority", loco_to_json(bm.loco_majority));
    bj.set("kfold_strict", kfold_to_json(bm.kfold_strict));
    bj.set("kfold_majority", kfold_to_json(bm.kfold_majority));
    bj.set("losro_strict", losro_to_json(bm.losro_strict));
    bj.set("losro_majority", losro_to_json(bm.losro_majority));
    barr.push(std::move(bj));
  }
  out.set("nested_model_ladder", std::move(barr));

  Json up = Json::object();
  up.set("loco_strict_csg_over_cfg", ugg::detail::finite_or_null(rep.uplifts.loco_strict_csg_over_cfg));
  up.set("loco_strict_csg_over_static_cfg",
         ugg::detail::finite_or_null(rep.uplifts.loco_strict_csg_over_static_cfg));
  up.set("loco_strict_grammar_over_static",
         ugg::detail::finite_or_null(rep.uplifts.loco_strict_grammar_over_static));
  up.set("kfold_both_csg_over_cfg", ugg::detail::finite_or_null(rep.uplifts.kfold_both_csg_over_cfg));
  up.set("kfold_any_csg_over_cfg", ugg::detail::finite_or_null(rep.uplifts.kfold_any_csg_over_cfg));
  up.set("losro_all_csg_over_cfg", ugg::detail::finite_or_null(rep.uplifts.losro_all_csg_over_cfg));
  up.set("losro_all_csg_over_static_cfg",
         ugg::detail::finite_or_null(rep.uplifts.losro_all_csg_over_static_cfg));
  up.set("losro_all_grammar_over_static",
         ugg::detail::finite_or_null(rep.uplifts.losro_all_grammar_over_static));
  out.set("nested_uplifts", std::move(up));

  // 2^6 = 64 Coalition Shapley across Families 1..6.
  {
    Json sh = Json::object();
    Json fn = Json::array();
    Json sv = Json::array();
    for (std::size_t f = 0; f < kNumGrammarFamilies6; ++f) {
      fn.push(Json(rep.shapley_6family.family_names[f]));
      sv.push(ugg::detail::finite_or_null(rep.shapley_6family.shapley_values[f]));
    }
    Json cv = Json::array();
    for (std::size_t m = 0; m < 64; ++m) {
      cv.push(ugg::detail::finite_or_null(rep.shapley_6family.coalition_values[m]));
    }
    sh.set("family_names", std::move(fn));
    sh.set("shapley_values", std::move(sv));
    sh.set("v_empty", ugg::detail::finite_or_null(rep.shapley_6family.v_empty));
    sh.set("v_full", ugg::detail::finite_or_null(rep.shapley_6family.v_full));
    sh.set("shapley_sum", ugg::detail::finite_or_null(rep.shapley_6family.shapley_sum));
    sh.set("efficiency_residual",
           ugg::detail::finite_or_null(rep.shapley_6family.efficiency_residual));
    sh.set("coalition_values_64", std::move(cv));
    out.set("shapley_6family", std::move(sh));
  }

  auto macro_to_json = [](const Shapley3MacroGroupResult& s3) {
    Json sh = Json::object();
    Json gn = Json::array();
    Json sv = Json::array();
    for (std::size_t g = 0; g < kNumMacroGroups3; ++g) {
      gn.push(Json(s3.group_names[g]));
      sv.push(ugg::detail::finite_or_null(s3.shapley_values[g]));
    }
    Json cv = Json::array();
    for (std::size_t m = 0; m < 8; ++m) cv.push(ugg::detail::finite_or_null(s3.coalition_values[m]));
    sh.set("group_names", std::move(gn));
    sh.set("shapley_values", std::move(sv));
    sh.set("v_empty", ugg::detail::finite_or_null(s3.v_empty));
    sh.set("v_full", ugg::detail::finite_or_null(s3.v_full));
    sh.set("shapley_sum", ugg::detail::finite_or_null(s3.shapley_sum));
    sh.set("efficiency_residual", ugg::detail::finite_or_null(s3.efficiency_residual));
    sh.set("coalition_values_8", std::move(cv));
    return sh;
  };
  out.set("shapley_3way_macro_loco", macro_to_json(rep.shapley_3way_macro_loco));
  out.set("shapley_3way_macro_losro", macro_to_json(rep.shapley_3way_macro_losro));

  return out;
}

// ============================================================================
// 6. Matched-Seed 4-Way Constructive Ablation (OpenMP Slot-Indexed + Paired Tests)
// ============================================================================

struct ExtendedFourWayCohort {
  dpo::FourWayCohortSummary summary{};
  std::size_t total_rewrites = 0;
  std::size_t total_gluing_verified_steps = 0;
  std::size_t nac_violation_count = 0;
  std::size_t nac_refusal_count = 0;
  std::size_t nac_cut_refusals = 0;
  std::size_t nac_enclave_refusals = 0;
  std::size_t nac_lifeline_refusals = 0;
  double nac_compliance_rate_mean = 1.0;

  std::vector<double> samples_r_targeted;
  std::vector<double> samples_r_random;
  std::vector<double> samples_pc;
  std::vector<double> samples_gmcc;
  std::vector<double> samples_lifeline;
  std::vector<double> samples_ricci;
  std::vector<double> samples_enclave;
  std::vector<double> samples_l1_tv;
  std::vector<double> samples_nac_refusal_rate;
};

struct FourWayPairedTests {
  ugg::PairedMetricTest schneider_r_targeted{};
  ugg::PairedMetricTest schneider_r_random{};
  ugg::PairedMetricTest percolation_pc{};
  ugg::PairedMetricTest gmcc_survival{};
  ugg::PairedMetricTest lifeline_reach{};
  ugg::PairedMetricTest mean_ricci{};
  ugg::PairedMetricTest enclave_isolation{};
  ugg::PairedMetricTest l1_tv_distance{};
};

struct ExtendedFourWayAblationReport {
  std::string city_id;
  std::string tier_name;
  HardenedFirewallReport firewall{};
  std::size_t n_samples = 0;
  std::size_t target_nodes = 0;

  ExtendedFourWayCohort bridge_ablated{};
  ExtendedFourWayCohort cfg_baseline{};
  ExtendedFourWayCohort cfg_constructive{};
  ExtendedFourWayCohort csg_dpo_nac_constructive{};

  FourWayPairedTests csg_vs_cfg_constructive{};
  FourWayPairedTests csg_vs_cfg_baseline{};
  FourWayPairedTests csg_vs_bridge_ablated{};
  FourWayPairedTests cfg_constructive_vs_cfg_baseline{};

  bool tier1_parity_checked = false;
  double tier1_max_abs_diff = 0.0;
};

// Executes the exact matched-seed 4-way constructive ablation matching
// `syntaxis::context_dpo::run_four_way_cfg_vs_csg_ablation` bit-for-bit across
// seeds, parallelized via static slot-indexed OpenMP with paired Wilcoxon and
// sign-flip permutation p-values and exact NAC violation accounting.
inline ExtendedFourWayAblationReport run_extended_four_way_ablation(
    const hrg::TypedHRG& cfg_grammar,
    const dpo::ContextCsgModel& csg_model,
    const std::string& city_id = "",
    const std::string& tier_name = "",
    std::uint64_t seed = 101ULL,
    std::size_t n_samples = 12,
    std::size_t target_nodes = 0,
    hrg::PurposeMode purpose = hrg::PurposeMode::PreventiveUrbanDesign,
    const dpo::NacSpec& nac_spec = {},
    bool verify_tier1_parity = false) {
  ExtendedFourWayAblationReport rep{};
  rep.city_id = city_id;
  rep.tier_name = tier_name;
  rep.firewall = evaluate_hardened_firewall(purpose);
  if (!rep.firewall.admitted || n_samples == 0 || cfg_grammar.rules.empty() ||
      csg_model.grammar.rules.empty()) {
    return rep;
  }

  const std::size_t tnodes =
      target_nodes > 0 ? target_nodes : std::max<std::size_t>(24, cfg_grammar.source_node_count);
  rep.n_samples = n_samples;
  rep.target_nodes = tnodes;
  const auto& ref_l1 = csg_model.empirical_l1_dist;

  struct SampleSlot {
    double r_targ = 0.0;
    double r_rand = 0.0;
    double pc = 0.0;
    double gmcc = 0.0;
    double lreach = 0.0;
    double ricci = 0.0;
    double tv = 0.0;
    double enclave = 0.0;
    double nac_ref_rate = 0.0;
    double nac_comp_rate = 1.0;
    double n_nodes = 0.0;
    double n_edges = 0.0;
    std::size_t rewrites = 0;
    std::size_t gluing_steps = 0;
    std::size_t nac_violations = 0;
    std::size_t nac_refusals = 0;
    std::size_t nac_cut = 0;
    std::size_t nac_enc = 0;
    std::size_t nac_lif = 0;
  };

  auto eval_metrics_into_slot = [&](const hrg::TypedGraph& cg, std::size_t s, SampleSlot& sl) {
    sl.n_nodes = static_cast<double>(cg.node_count());
    sl.n_edges = static_cast<double>(cg.edge_count());
    const std::uint64_t eval_seed = seed + static_cast<std::uint64_t>(s) * 7919ULL + 17ULL;
    sl.r_targ = hrg::schneider_r_targeted(cg);
    sl.r_rand = hrg::schneider_r_random(cg, eval_seed ^ 0x101u, 10);
    sl.pc = hrg::percolation_thresholds(cg, eval_seed ^ 0x202u, 12).bond_pc;
    const double gm_r = hrg::gmcc_survival(cg, 0.20, false, eval_seed ^ 0x303u, 10);
    const double gm_t = hrg::gmcc_survival(cg, 0.20, true, eval_seed ^ 0x404u, 1);
    sl.gmcc = 0.5 * (gm_r + gm_t);
    sl.lreach = hrg::lifeline_reachability_under_shock(cg, 0.15, eval_seed ^ 0x505u, 10);
    sl.ricci = hrg::mean_forman_ricci(cg);
    sl.tv = dpo::l1_total_variation_distance(cg, ref_l1);
    sl.enclave = dpo::enclave_isolation_rate(cg, 3);
  };

  auto reduce_slots = [&](const std::vector<SampleSlot>& slots) -> ExtendedFourWayCohort {
    ExtendedFourWayCohort c{};
    const std::size_t ns = slots.size();
    c.samples_r_targeted.resize(ns);
    c.samples_r_random.resize(ns);
    c.samples_pc.resize(ns);
    c.samples_gmcc.resize(ns);
    c.samples_lifeline.resize(ns);
    c.samples_ricci.resize(ns);
    c.samples_enclave.resize(ns);
    c.samples_l1_tv.resize(ns);
    c.samples_nac_refusal_rate.resize(ns);

    double sum_n = 0.0;
    double sum_e = 0.0;
    double sum_comp = 0.0;
    for (std::size_t s = 0; s < ns; ++s) {
      const auto& sl = slots[s];
      c.samples_r_targeted[s] = sl.r_targ;
      c.samples_r_random[s] = sl.r_rand;
      c.samples_pc[s] = sl.pc;
      c.samples_gmcc[s] = sl.gmcc;
      c.samples_lifeline[s] = sl.lreach;
      c.samples_ricci[s] = sl.ricci;
      c.samples_enclave[s] = sl.enclave;
      c.samples_l1_tv[s] = sl.tv;
      c.samples_nac_refusal_rate[s] = sl.nac_ref_rate;
      sum_n += sl.n_nodes;
      sum_e += sl.n_edges;
      sum_comp += sl.nac_comp_rate;
      c.total_rewrites += sl.rewrites;
      c.total_gluing_verified_steps += sl.gluing_steps;
      c.nac_violation_count += sl.nac_violations;
      c.nac_refusal_count += sl.nac_refusals;
      c.nac_cut_refusals += sl.nac_cut;
      c.nac_enclave_refusals += sl.nac_enc;
      c.nac_lifeline_refusals += sl.nac_lif;
    }

    std::tie(c.summary.schneider_r_targeted_mean, c.summary.schneider_r_targeted_std) =
        ugg::detail::mean_and_sd(c.samples_r_targeted);
    std::tie(c.summary.schneider_r_random_mean, c.summary.schneider_r_random_std) =
        ugg::detail::mean_and_sd(c.samples_r_random);
    std::tie(c.summary.percolation_pc_mean, c.summary.percolation_pc_std) =
        ugg::detail::mean_and_sd(c.samples_pc);
    std::tie(c.summary.gmcc_survival_mean, c.summary.gmcc_survival_std) =
        ugg::detail::mean_and_sd(c.samples_gmcc);
    std::tie(c.summary.lifeline_reach_mean, c.summary.lifeline_reach_std) =
        ugg::detail::mean_and_sd(c.samples_lifeline);
    std::tie(c.summary.mean_ricci_mean, c.summary.mean_ricci_std) =
        ugg::detail::mean_and_sd(c.samples_ricci);
    std::tie(c.summary.l1_tv_distance_mean, c.summary.l1_tv_distance_std) =
        ugg::detail::mean_and_sd(c.samples_l1_tv);
    std::tie(c.summary.nac_refusal_rate_mean, c.summary.nac_refusal_rate_std) =
        ugg::detail::mean_and_sd(c.samples_nac_refusal_rate);
    std::tie(c.summary.enclave_isolation_rate_mean, c.summary.enclave_isolation_rate_std) =
        ugg::detail::mean_and_sd(c.samples_enclave);
    c.summary.mean_nodes = ns > 0 ? sum_n / static_cast<double>(ns) : 0.0;
    c.summary.mean_edges = ns > 0 ? sum_e / static_cast<double>(ns) : 0.0;
    c.nac_compliance_rate_mean = ns > 0 ? sum_comp / static_cast<double>(ns) : 1.0;
    return c;
  };

  auto run_cfg_regime = [&](double bb, double dp, double lb, bool ablate) -> ExtendedFourWayCohort {
    std::vector<SampleSlot> slots(n_samples);
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (std::ptrdiff_t si = 0; si < static_cast<std::ptrdiff_t>(n_samples); ++si) {
      const std::size_t s = static_cast<std::size_t>(si);
      hrg::ProceduralOptions po{};
      po.seed = seed + static_cast<std::uint64_t>(s) * 1009ULL;
      po.target_nodes = tnodes;
      po.bridge_boost = bb;
      po.dendritic_penalty = dp;
      po.lifeline_boost = lb;
      po.purpose = purpose;
      po.ablate_positive_ricci_bridges = ablate;
      const hrg::ProceduralResult pr = hrg::sample_resilient_city(cfg_grammar, po);
      slots[s].rewrites = pr.rewrites;
      eval_metrics_into_slot(pr.graph, s, slots[s]);
    }
    return reduce_slots(slots);
  };

  rep.bridge_ablated = run_cfg_regime(-2.5, -2.5, -2.0, true);
  rep.cfg_baseline = run_cfg_regime(0.0, 0.0, 0.0, false);
  rep.cfg_constructive = run_cfg_regime(2.5, 2.5, 2.0, false);

  {
    std::vector<SampleSlot> slots(n_samples);
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (std::ptrdiff_t si = 0; si < static_cast<std::ptrdiff_t>(n_samples); ++si) {
      const std::size_t s = static_cast<std::size_t>(si);
      dpo::ContextProceduralOptions co{};
      co.seed = seed + static_cast<std::uint64_t>(s) * 1009ULL;
      co.target_nodes = tnodes;
      co.bridge_boost = 2.0;
      co.dendritic_penalty = 2.5;
      co.lifeline_boost = 1.75;
      co.enable_context_adaptive_tilting = true;
      co.ctx_lifeline_adapt = 2.5;
      co.ctx_cut_adapt = 2.75;
      co.ctx_diversity_adapt = 2.25;
      co.l1_fidelity_weight = 1.5;
      co.enforce_nacs = true;
      co.nac_spec = nac_spec;
      co.purpose = purpose;
      const dpo::ContextProceduralResult pr = dpo::sample_context_dpo_city(csg_model, co);
      slots[s].rewrites = pr.rewrites;
      slots[s].gluing_steps = pr.gluing_verified_steps;
      slots[s].nac_violations = pr.nac_applied_violations;
      slots[s].nac_refusals = pr.nac_refusal_count;
      slots[s].nac_cut = pr.nac_cut_refusals;
      slots[s].nac_enc = pr.nac_enclave_refusals;
      slots[s].nac_lif = pr.nac_lifeline_refusals;
      slots[s].nac_ref_rate = pr.nac_refusal_rate;
      slots[s].nac_comp_rate = pr.nac_compliance_rate;
      eval_metrics_into_slot(pr.graph, s, slots[s]);
    }
    rep.csg_dpo_nac_constructive = reduce_slots(slots);
  }

  auto make_paired = [&](const ExtendedFourWayCohort& a,
                         const ExtendedFourWayCohort& b,
                         std::uint64_t salt) -> FourWayPairedTests {
    auto pt = [&](const std::vector<double>& xa,
                  const std::vector<double>& xb,
                  std::uint64_t sub) -> ugg::PairedMetricTest {
      ugg::PairedMetricTest t{};
      t.delta_mean = ugg::detail::mean_and_sd(xa).first - ugg::detail::mean_and_sd(xb).first;
      t.wilcoxon_p = ugg::detail::wilcoxon_signed_rank_p(xa, xb);
      t.sign_flip_perm_p = ugg::detail::paired_sign_flip_p(xa, xb, seed ^ salt ^ sub, 2000);
      return t;
    };
    FourWayPairedTests out{};
    out.schneider_r_targeted = pt(a.samples_r_targeted, b.samples_r_targeted, 1ULL);
    out.schneider_r_random = pt(a.samples_r_random, b.samples_r_random, 2ULL);
    out.percolation_pc = pt(a.samples_pc, b.samples_pc, 3ULL);
    out.gmcc_survival = pt(a.samples_gmcc, b.samples_gmcc, 4ULL);
    out.lifeline_reach = pt(a.samples_lifeline, b.samples_lifeline, 5ULL);
    out.mean_ricci = pt(a.samples_ricci, b.samples_ricci, 6ULL);
    out.enclave_isolation = pt(a.samples_enclave, b.samples_enclave, 7ULL);
    out.l1_tv_distance = pt(a.samples_l1_tv, b.samples_l1_tv, 8ULL);
    return out;
  };

  rep.csg_vs_cfg_constructive =
      make_paired(rep.csg_dpo_nac_constructive, rep.cfg_constructive, 0xD100ULL);
  rep.csg_vs_cfg_baseline =
      make_paired(rep.csg_dpo_nac_constructive, rep.cfg_baseline, 0xD200ULL);
  rep.csg_vs_bridge_ablated =
      make_paired(rep.csg_dpo_nac_constructive, rep.bridge_ablated, 0xD300ULL);
  rep.cfg_constructive_vs_cfg_baseline =
      make_paired(rep.cfg_constructive, rep.cfg_baseline, 0xD400ULL);

  if (verify_tier1_parity) {
    const dpo::FourWayAblationReport t1 =
        dpo::run_four_way_cfg_vs_csg_ablation(cfg_grammar, csg_model, seed, n_samples, tnodes, purpose);
    rep.tier1_parity_checked = true;
    auto diff_cohort = [](const dpo::FourWayCohortSummary& x,
                          const dpo::FourWayCohortSummary& y) -> double {
      return std::max({
          std::fabs(x.schneider_r_targeted_mean - y.schneider_r_targeted_mean),
          std::fabs(x.schneider_r_random_mean - y.schneider_r_random_mean),
          std::fabs(x.percolation_pc_mean - y.percolation_pc_mean),
          std::fabs(x.gmcc_survival_mean - y.gmcc_survival_mean),
          std::fabs(x.lifeline_reach_mean - y.lifeline_reach_mean),
          std::fabs(x.mean_ricci_mean - y.mean_ricci_mean),
          std::fabs(x.l1_tv_distance_mean - y.l1_tv_distance_mean),
          std::fabs(x.nac_refusal_rate_mean - y.nac_refusal_rate_mean),
          std::fabs(x.enclave_isolation_rate_mean - y.enclave_isolation_rate_mean)
      });
    };
    rep.tier1_max_abs_diff = std::max({
        diff_cohort(rep.bridge_ablated.summary, t1.bridge_ablated),
        diff_cohort(rep.cfg_baseline.summary, t1.cfg_baseline),
        diff_cohort(rep.cfg_constructive.summary, t1.cfg_constructive),
        diff_cohort(rep.csg_dpo_nac_constructive.summary, t1.csg_dpo_nac_constructive)
    });
  }

  return rep;
}

inline Json extended_four_way_ablation_to_json(const ExtendedFourWayAblationReport& rep) {
  auto cohort_to_json = [](const ExtendedFourWayCohort& c) {
    Json j = Json::object();
    j.set("schneider_r_targeted_mean",
          ugg::detail::finite_or_null(c.summary.schneider_r_targeted_mean));
    j.set("schneider_r_targeted_std",
          ugg::detail::finite_or_null(c.summary.schneider_r_targeted_std));
    j.set("schneider_r_random_mean",
          ugg::detail::finite_or_null(c.summary.schneider_r_random_mean));
    j.set("schneider_r_random_std",
          ugg::detail::finite_or_null(c.summary.schneider_r_random_std));
    j.set("percolation_pc_mean", ugg::detail::finite_or_null(c.summary.percolation_pc_mean));
    j.set("percolation_pc_std", ugg::detail::finite_or_null(c.summary.percolation_pc_std));
    j.set("gmcc_survival_mean", ugg::detail::finite_or_null(c.summary.gmcc_survival_mean));
    j.set("gmcc_survival_std", ugg::detail::finite_or_null(c.summary.gmcc_survival_std));
    j.set("lifeline_reach_mean", ugg::detail::finite_or_null(c.summary.lifeline_reach_mean));
    j.set("lifeline_reach_std", ugg::detail::finite_or_null(c.summary.lifeline_reach_std));
    j.set("mean_ricci_mean", ugg::detail::finite_or_null(c.summary.mean_ricci_mean));
    j.set("mean_ricci_std", ugg::detail::finite_or_null(c.summary.mean_ricci_std));
    j.set("enclave_isolation_rate_mean",
          ugg::detail::finite_or_null(c.summary.enclave_isolation_rate_mean));
    j.set("enclave_isolation_rate_std",
          ugg::detail::finite_or_null(c.summary.enclave_isolation_rate_std));
    j.set("nac_refusal_rate_mean", ugg::detail::finite_or_null(c.summary.nac_refusal_rate_mean));
    j.set("nac_refusal_rate_std", ugg::detail::finite_or_null(c.summary.nac_refusal_rate_std));
    j.set("l1_tv_distance_mean", ugg::detail::finite_or_null(c.summary.l1_tv_distance_mean));
    j.set("l1_tv_distance_std", ugg::detail::finite_or_null(c.summary.l1_tv_distance_std));
    j.set("mean_nodes", ugg::detail::finite_or_null(c.summary.mean_nodes));
    j.set("mean_edges", ugg::detail::finite_or_null(c.summary.mean_edges));
    j.set("total_rewrites", Json(static_cast<double>(c.total_rewrites)));
    j.set("total_gluing_verified_steps", Json(static_cast<double>(c.total_gluing_verified_steps)));
    j.set("nac_violation_count", Json(static_cast<double>(c.nac_violation_count)));
    j.set("nac_refusal_count", Json(static_cast<double>(c.nac_refusal_count)));
    j.set("nac_cut_refusals", Json(static_cast<double>(c.nac_cut_refusals)));
    j.set("nac_enclave_refusals", Json(static_cast<double>(c.nac_enclave_refusals)));
    j.set("nac_lifeline_refusals", Json(static_cast<double>(c.nac_lifeline_refusals)));
    j.set("nac_compliance_rate_mean", ugg::detail::finite_or_null(c.nac_compliance_rate_mean));
    return j;
  };
  auto test_to_json = [](const ugg::PairedMetricTest& t) {
    Json j = Json::object();
    j.set("delta_mean", ugg::detail::finite_or_null(t.delta_mean));
    j.set("wilcoxon_p", ugg::detail::finite_or_null(t.wilcoxon_p));
    j.set("sign_flip_perm_p", ugg::detail::finite_or_null(t.sign_flip_perm_p));
    return j;
  };
  auto paired_to_json = [&](const FourWayPairedTests& pt) {
    Json j = Json::object();
    j.set("schneider_r_targeted", test_to_json(pt.schneider_r_targeted));
    j.set("schneider_r_random", test_to_json(pt.schneider_r_random));
    j.set("percolation_pc", test_to_json(pt.percolation_pc));
    j.set("gmcc_survival", test_to_json(pt.gmcc_survival));
    j.set("lifeline_reach", test_to_json(pt.lifeline_reach));
    j.set("mean_ricci", test_to_json(pt.mean_ricci));
    j.set("enclave_isolation", test_to_json(pt.enclave_isolation));
    j.set("l1_tv_distance", test_to_json(pt.l1_tv_distance));
    return j;
  };

  Json out = Json::object();
  if (!rep.city_id.empty()) out.set("city_id", Json(rep.city_id));
  if (!rep.tier_name.empty()) out.set("tier_name", Json(rep.tier_name));
  out.set("ok", Json(rep.firewall.admitted));
  out.set("admitted", Json(rep.firewall.admitted));
  out.set("firewall", hardened_firewall_to_json(rep.firewall));
  if (!rep.firewall.admitted) return out;

  out.set("n_samples", Json(static_cast<double>(rep.n_samples)));
  out.set("target_nodes", Json(static_cast<double>(rep.target_nodes)));
  out.set("bridge_ablated", cohort_to_json(rep.bridge_ablated));
  out.set("cfg_baseline", cohort_to_json(rep.cfg_baseline));
  out.set("cfg_constructive", cohort_to_json(rep.cfg_constructive));
  out.set("csg_dpo_nac_constructive", cohort_to_json(rep.csg_dpo_nac_constructive));

  out.set("csg_vs_cfg_constructive", paired_to_json(rep.csg_vs_cfg_constructive));
  out.set("csg_vs_cfg_baseline", paired_to_json(rep.csg_vs_cfg_baseline));
  out.set("csg_vs_bridge_ablated", paired_to_json(rep.csg_vs_bridge_ablated));
  out.set("cfg_constructive_vs_cfg_baseline",
          paired_to_json(rep.cfg_constructive_vs_cfg_baseline));

  if (rep.tier1_parity_checked) {
    out.set("tier1_parity_checked", Json(true));
    out.set("tier1_max_abs_diff", ugg::detail::finite_or_null(rep.tier1_max_abs_diff));
  }
  return out;
}

// ============================================================================
// 7. JSON-RPC Engine Operations (5 Operations for api/urban-csg-grammar)
// ============================================================================

inline std::vector<std::string> extract_string_array(const Json& req, const char* key) {
  std::vector<std::string> out;
  if (const Json* p = req.find(key); p && p->is_array()) {
    for (const auto& elem : p->as_array()) {
      if (elem.is_string()) out.push_back(elem.as_string());
    }
  }
  return out;
}

inline Json op_audit_csg_firewall(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("PreventiveUrbanDesign")
                              : "PreventiveUrbanDesign";
  const auto attrs = extract_string_array(req, "attributes");
  const auto nac_labels = extract_string_array(req, "nac_labels");
  const auto regions = extract_string_array(req, "regions");
  const bool full_suite = ugg::detail::opt_bool(req, "full_suite", false);

  std::vector<const Json*> graphs;
  if (const Json* gp = req.find("graph"); gp && gp->is_object()) {
    graphs.push_back(gp);
  }
  const Json* nac_spec_p = req.find("nac_spec");

  const HardenedFirewallReport fw =
      evaluate_hardened_firewall(pm, attrs, graphs, nac_labels, regions, nac_spec_p);
  Json out = hardened_firewall_to_json(fw);
  out.set("ok", Json(true));

  if (full_suite) {
    // 1. All 8 PurposeMode verdicts (4 admitted + 4 refused).
    Json verdicts = Json::array();
    std::size_t n_adm = 0;
    std::size_t n_ref = 0;
    for (hrg::PurposeMode mode : ugg::kAllPurposeModes) {
      const auto fv = evaluate_hardened_firewall(mode, attrs, graphs, nac_labels, regions, nac_spec_p);
      if (fv.admitted) ++n_adm;
      else ++n_ref;
      verdicts.push(hardened_firewall_to_json(fv));
    }
    out.set("n_admitted", Json(static_cast<double>(n_adm)));
    out.set("n_refused", Json(static_cast<double>(n_ref)));
    out.set("verdicts", std::move(verdicts));

    // 2. Built-in hidden-tail-node prohibited-attribute trap (nodes[N-1] only!).
    Json trap_node_g = Json::object();
    Json tnodes = Json::array();
    for (int i = 0; i < 4; ++i) {
      Json nj = Json::object();
      nj.set("id", Json(static_cast<double>(i)));
      nj.set("x", Json(static_cast<double>(i * 10)));
      nj.set("y", Json(0.0));
      nj.set("l1", Json(0.0));
      if (i == 3) {
        Json aj = Json::object();
        aj.set("redline_grade", Json(4.0));
        nj.set("attr", std::move(aj));
      }
      tnodes.push(std::move(nj));
    }
    trap_node_g.set("nodes", std::move(tnodes));
    trap_node_g.set("edges", Json::array());
    const auto fw_tail_node = evaluate_hardened_firewall(
        hrg::PurposeMode::PreventiveUrbanDesign, {}, {&trap_node_g});

    // 3. Built-in hidden-tail-edge prohibited-attribute trap (edges[M-1] only!).
    Json trap_edge_g = Json::object();
    Json enodes = Json::array();
    for (int i = 0; i < 3; ++i) {
      Json nj = Json::object();
      nj.set("id", Json(static_cast<double>(i)));
      nj.set("x", Json(static_cast<double>(i * 10)));
      nj.set("y", Json(0.0));
      nj.set("l1", Json(1.0));
      enodes.push(std::move(nj));
    }
    Json eedges = Json::array();
    for (int e = 0; e < 2; ++e) {
      Json ej = Json::object();
      ej.set("u", Json(static_cast<double>(e)));
      ej.set("v", Json(static_cast<double>(e + 1)));
      ej.set("kind", Json(0.0));
      if (e == 1) ej.set("surveillance_tier", Json(2.0));
      eedges.push(std::move(ej));
    }
    trap_edge_g.set("nodes", std::move(enodes));
    trap_edge_g.set("edges", std::move(eedges));
    const auto fw_tail_edge = evaluate_hardened_firewall(
        hrg::PurposeMode::PreventiveUrbanDesign, {}, {&trap_edge_g});

    // 4. Built-in NAC metadata prohibited-attribute trap.
    const auto fw_nac_trap = evaluate_hardened_firewall(
        hrg::PurposeMode::PreventiveUrbanDesign, {}, {}, {"NAC_exclude_ethnic_enclave"});

    // 5. Built-in UNSD 8-region Pacific separation checks.
    const std::vector<std::string> valid_unsd_8 = {
        "Europe and Northern America",
        "Eastern and South-Eastern Asia",
        "Central and Southern Asia",
        "Latin America and the Caribbean",
        "Sub-Saharan Africa",
        "Northern Africa and Western Asia",
        "Australia and New Zealand",
        "Oceania (excluding Australia and New Zealand)"
    };
    const auto fw_unsd_ok = evaluate_hardened_firewall(
        hrg::PurposeMode::DiagnosticResilienceAudit, {}, {}, {}, valid_unsd_8);
    const auto fw_oceania_bad = evaluate_hardened_firewall(
        hrg::PurposeMode::DiagnosticResilienceAudit, {}, {}, {},
        {"Europe and Northern America", "Oceania"});
    const auto fw_apac_bad = evaluate_hardened_firewall(
        hrg::PurposeMode::DiagnosticResilienceAudit, {}, {}, {},
        {"Europe and Northern America", "Asia-Pacific"});

    Json traps = Json::object();
    traps.set("tail_node_trap", hardened_firewall_to_json(fw_tail_node));
    traps.set("tail_edge_trap", hardened_firewall_to_json(fw_tail_edge));
    traps.set("nac_metadata_trap", hardened_firewall_to_json(fw_nac_trap));
    traps.set("unsd_8region_valid", hardened_firewall_to_json(fw_unsd_ok));
    traps.set("unsd_merged_oceania_trap", hardened_firewall_to_json(fw_oceania_bad));
    traps.set("unsd_asia_pacific_trap", hardened_firewall_to_json(fw_apac_bad));
    const bool all_traps_ok =
        (!fw_tail_node.admitted && fw_tail_node.code == "REFUSED_PROHIBITED_ATTRIBUTE" &&
         fw_tail_node.offending_node_index == 3 &&
         !fw_tail_edge.admitted && fw_tail_edge.code == "REFUSED_PROHIBITED_ATTRIBUTE" &&
         fw_tail_edge.offending_edge_index == 1 &&
         !fw_nac_trap.admitted && fw_nac_trap.code == "REFUSED_PROHIBITED_ATTRIBUTE" &&
         fw_unsd_ok.admitted && fw_unsd_ok.unsd_pacific_separation_passed &&
         !fw_oceania_bad.admitted && fw_oceania_bad.code == "REFUSED_UNSD_PACIFIC_CONFLATION" &&
         !fw_apac_bad.admitted && fw_apac_bad.code == "REFUSED_UNSD_PACIFIC_CONFLATION");
    traps.set("all_hardened_traps_verified", Json(all_traps_ok));
    out.set("hardened_suite", std::move(traps));
  }
  return out;
}

inline Json op_induce_context_dpo_city(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("DiagnosticResilienceAudit")
                              : "DiagnosticResilienceAudit";
  const auto attrs = extract_string_array(req, "attributes");
  const auto nac_labels = extract_string_array(req, "nac_labels");
  const auto regions = extract_string_array(req, "regions");
  const Json* gp = req.find("graph");
  if (!gp) throw std::invalid_argument("induce_context_dpo_city requires 'graph'");
  if (!gp->is_object()) throw std::invalid_argument("induce_context_dpo_city 'graph' must be an object");

  // Hardened Section 3.6 Firewall scans ALL nodes[0..N-1], ALL edges[0..M-1], and NAC metadata BEFORE parsing/induction!
  const HardenedFirewallReport fw = evaluate_hardened_firewall(
      pm, attrs, {gp}, nac_labels, regions, req.find("nac_spec"));
  if (!fw.admitted) return make_refusal_response(fw);

  const ugg::ParsedCityGraph parsed = ugg::parse_typed_graph_from_json(*gp);
  const bool multires = ugg::detail::opt_bool(req, "multiresolution", false);
  const int req_level = std::clamp<int>(
      static_cast<int>(ugg::detail::opt_size_t(req, "level", 1)), 1, 3);

  ContextDpoCityOptions opt{};
  opt.level = req_level;
  opt.max_leaf_size = std::max<std::size_t>(1, ugg::detail::opt_size_t(req, "max_leaf_size", 5));
  opt.alpha_ctx = ugg::detail::opt_finite_number(req, "alpha_ctx", 2.0);
  opt.nac_spec = parse_nac_spec(req.find("nac_spec"));
  opt.seed = ugg::detail::opt_u64(req, "seed", 20261202ULL);
  opt.mc_trials = std::max<std::size_t>(4, ugg::detail::opt_size_t(req, "mc_trials", 12));
  opt.max_trajectory_stages =
      std::max<std::size_t>(2, ugg::detail::opt_size_t(req, "max_trajectory_stages", 8));
  opt.compute_null_kl = ugg::detail::opt_bool(req, "compute_null_kl", true);
  opt.verify_replay = ugg::detail::opt_bool(req, "verify_replay", true);
  opt.effective_radius_m =
      ugg::detail::opt_finite_number(req, "effective_radius_m", parsed.effective_radius_m);

  if (multires) {
    std::array<ContextDpoCityAnalysis, 3> by_lvl;
    for (int l = 1; l <= 3; ++l) {
      ContextDpoCityOptions lopt = opt;
      lopt.level = l;
      lopt.seed = opt.seed ^ (0x1010101ULL * static_cast<std::uint64_t>(l));
      by_lvl[static_cast<std::size_t>(l - 1)] =
          analyze_context_dpo_city(parsed.graph, parsed.city_id, lopt);
    }
    const auto& primary = by_lvl[static_cast<std::size_t>(req_level - 1)];
    Json out = context_dpo_city_analysis_to_json(primary);
    out.set("ok", Json(true));
    out.set("admitted", Json(true));
    out.set("firewall", hardened_firewall_to_json(fw));

    Json lvls = Json::object();
    bool all_lossless = true;
    bool all_gluing = true;
    for (int l = 1; l <= 3; ++l) {
      const auto& a = by_lvl[static_cast<std::size_t>(l - 1)];
      all_lossless = all_lossless && a.lossless_replay_verified;
      all_gluing = all_gluing && a.induction_gluing_valid && a.replay_gluing_valid;
      lvls.set("L" + std::to_string(l), context_dpo_city_analysis_to_json(a));
    }
    out.set("levels", std::move(lvls));
    out.set("all_levels_lossless", Json(all_lossless));
    out.set("all_levels_gluing_valid", Json(all_gluing));
    return out;
  }

  const auto analysis = analyze_context_dpo_city(parsed.graph, parsed.city_id, opt);
  Json out = context_dpo_city_analysis_to_json(analysis);
  out.set("ok", Json(true));
  out.set("admitted", Json(true));
  out.set("firewall", hardened_firewall_to_json(fw));
  return out;
}

inline Json op_compare_prequential_csg_vs_cfg(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("DiagnosticResilienceAudit")
                              : "DiagnosticResilienceAudit";
  const auto attrs = extract_string_array(req, "attributes");
  const auto nac_labels = extract_string_array(req, "nac_labels");
  const auto regions = extract_string_array(req, "regions");

  const Json* gsp = req.find("graphs");
  if (!gsp || !gsp->is_array() || gsp->size() < 2) {
    throw std::invalid_argument(
        "compare_prequential_csg_vs_cfg requires 'graphs' array with at least 2 city graphs");
  }

  const auto& garr = gsp->as_array();
  std::vector<const Json*> g_ptrs;
  g_ptrs.reserve(garr.size());
  for (const auto& gj : garr) {
    if (!gj.is_object()) {
      throw std::invalid_argument("Each entry in 'graphs' must be a JSON object");
    }
    g_ptrs.push_back(&gj);
  }

  const HardenedFirewallReport fw = evaluate_hardened_firewall(
      pm, attrs, g_ptrs, nac_labels, regions, req.find("nac_spec"));
  if (!fw.admitted) return make_refusal_response(fw);

  const std::size_t M = garr.size();
  std::vector<ugg::ParsedCityGraph> parsed(M);
  std::vector<std::string> city_ids(M);
  for (std::size_t i = 0; i < M; ++i) {
    parsed[i] = ugg::parse_typed_graph_from_json(garr[i]);
    city_ids[i] = parsed[i].city_id.empty() ? ("city_" + std::to_string(i)) : parsed[i].city_id;
  }

  const int level =
      std::clamp<int>(static_cast<int>(ugg::detail::opt_size_t(req, "level", 1)), 1, 3);
  const std::size_t max_leaf =
      std::max<std::size_t>(1, ugg::detail::opt_size_t(req, "max_leaf_size", 5));
  const double laplace_alpha = ugg::detail::opt_finite_number(req, "laplace_alpha", 0.5);
  const double alpha_ctx = ugg::detail::opt_finite_number(req, "alpha_ctx", 2.0);
  const bool include_fine = ugg::detail::opt_bool(req, "include_fine_context", true);
  const bool include_parity = ugg::detail::opt_bool(req, "include_parity_check", false);
  const bool include_pairs = ugg::detail::opt_bool(req, "include_pairs", true);
  const std::uint64_t seed = ugg::detail::opt_u64(req, "seed", 20261202ULL);
  const dpo::NacSpec nac_spec = parse_nac_spec(req.find("nac_spec"));

  std::vector<dpo::ContextDpoResult> induced(M);
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
  for (std::ptrdiff_t ii = 0; ii < static_cast<std::ptrdiff_t>(M); ++ii) {
    const std::size_t i = static_cast<std::size_t>(ii);
    dpo::ContextDpoOptions dopt{};
    dopt.hrg_options.level = level;
    dopt.hrg_options.max_leaf_size = max_leaf;
    dopt.nac_spec = nac_spec;
    dopt.alpha_ctx = alpha_ctx;
    induced[i] = dpo::induce_context_dpo(parsed[i].graph, dopt);
  }

  const auto coarse = compute_prequential_csg_vs_cfg_cohort(
      induced, city_ids, laplace_alpha, alpha_ctx, false, seed);
  PrequentialCohortSummary fine{};
  if (include_fine) {
    fine = compute_prequential_csg_vs_cfg_cohort(
        induced, city_ids, laplace_alpha, alpha_ctx, true, seed);
  }

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("admitted", Json(true));
  out.set("firewall", hardened_firewall_to_json(fw));
  out.set("n_cities", Json(static_cast<double>(M)));
  out.set("level", Json(static_cast<double>(level)));
  out.set("laplace_alpha", ugg::detail::finite_or_null(laplace_alpha));
  out.set("alpha_ctx", ugg::detail::finite_or_null(alpha_ctx));
  out.set("coarse_12", prequential_cohort_to_json(coarse, include_pairs));
  if (include_fine) {
    out.set("fine_96", prequential_cohort_to_json(fine, include_pairs));
  }

  if (alpha_ctx >= 1e11) {
    const double max_err =
        include_fine ? std::max(coarse.max_abs_diff, fine.max_abs_diff) : coarse.max_abs_diff;
    out.set("max_parity_abs_err", ugg::detail::finite_or_null(max_err));
    out.set("parity_verified", Json(max_err < 1e-10));
  } else if (include_parity) {
    constexpr double kParityAlpha = 1e12;
    const auto p_coarse = compute_prequential_csg_vs_cfg_cohort(
        induced, city_ids, laplace_alpha, kParityAlpha, false, seed);
    double max_err_fine = 0.0;
    if (include_fine) {
      const auto p_fine = compute_prequential_csg_vs_cfg_cohort(
          induced, city_ids, laplace_alpha, kParityAlpha, true, seed);
      max_err_fine = p_fine.max_abs_diff;
    }
    const double max_err =
        include_fine ? std::max(p_coarse.max_abs_diff, max_err_fine) : p_coarse.max_abs_diff;
    Json pj = Json::object();
    pj.set("alpha_ctx", ugg::detail::finite_or_null(kParityAlpha));
    pj.set("max_parity_abs_err_coarse", ugg::detail::finite_or_null(p_coarse.max_abs_diff));
    pj.set("max_parity_abs_err_fine", ugg::detail::finite_or_null(max_err_fine));
    pj.set("max_parity_abs_err", ugg::detail::finite_or_null(max_err));
    pj.set("parity_verified", Json(max_err < 1e-10));
    out.set("parity_check", std::move(pj));
    out.set("max_parity_abs_err", ugg::detail::finite_or_null(max_err));
  }
  return out;
}

inline Json op_evaluate_nested_cfg_csg_poset(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("DiagnosticResilienceAudit")
                              : "DiagnosticResilienceAudit";
  auto attrs = extract_string_array(req, "attributes");
  const auto nac_labels = extract_string_array(req, "nac_labels");

  ugg::PartialOrderEvalInput in{};
  if (const Json* fnp = req.find("feature_names"); fnp && fnp->is_array()) {
    for (const auto& s : fnp->as_array()) {
      in.feature_names.push_back(s.text());
      attrs.push_back(s.text());
    }
  }
  if (const Json* ffp = req.find("feature_families"); ffp && ffp->is_array()) {
    for (const auto& f : ffp->as_array()) {
      in.feature_families.push_back(static_cast<int>(
          std::llround(ugg::detail::require_finite_number(f, "feature_families"))));
    }
  }

  // Collect all region strings and city-level keys for hardened firewall & UNSD Pacific audit.
  std::vector<std::string> audit_regions = extract_string_array(req, "regions");
  if (const Json* cp = req.find("cities"); cp && cp->is_array()) {
    for (const auto& cj : cp->as_array()) {
      if (!cj.is_object()) continue;
      for (const auto& [k, v] : cj.as_object()) {
        if (detail::has_hardened_prohibited_token(k)) attrs.push_back(k);
        if ((k == "features" || k == "static_features" || k == "cfg_features" ||
             k == "csg_features") &&
            v.is_object()) {
          for (const auto& [fk, fv] : v.as_object()) {
            (void)fv;
            if (detail::has_hardened_prohibited_token(fk)) attrs.push_back(fk);
          }
        }
      }
      if (cj.has("unsd_sdg_region_8") && cj["unsd_sdg_region_8"].is_string()) {
        audit_regions.push_back(cj["unsd_sdg_region_8"].as_string());
      } else if (cj.has("unsd_sdg_region") && cj["unsd_sdg_region"].is_string()) {
        audit_regions.push_back(cj["unsd_sdg_region"].as_string());
      } else if (cj.has("region") && cj["region"].is_string()) {
        audit_regions.push_back(cj["region"].as_string());
      }
    }
  }

  const HardenedFirewallReport fw =
      evaluate_hardened_firewall(pm, attrs, {}, nac_labels, audit_regions);
  if (!fw.admitted) return make_refusal_response(fw);

  std::unordered_map<std::string, std::size_t> id_to_idx;

  if (const Json* cities_p = req.find("cities"); cities_p && cities_p->is_array()) {
    const auto& carr = cities_p->as_array();
    // Support either flat `features` or split `static_features` + `cfg_features` + `csg_features`.
    const bool split_blocks = !carr.empty() && carr[0].is_object() &&
                              !carr[0].has("features") &&
                              (carr[0].has("static_features") || carr[0].has("cfg_features") ||
                               carr[0].has("csg_features"));
    if (split_blocks && in.feature_names.empty() && in.feature_families.empty()) {
      const auto canon_names = canonical_feature_names_58();
      const auto canon_fams = canonical_feature_families_58();
      in.feature_names = canon_names;
      in.feature_families = canon_fams;
    } else if (in.feature_names.empty() && !carr.empty() && carr[0].is_object() &&
               carr[0].has("features") && carr[0]["features"].is_object()) {
      for (const auto& [k, v] : carr[0]["features"].as_object()) {
        (void)v;
        in.feature_names.push_back(k);
      }
    }

    for (std::size_t i = 0; i < carr.size(); ++i) {
      const Json& cj = carr[i];
      if (!cj.is_object()) throw std::invalid_argument("cities entries must be objects");
      const std::string cid = cj.has("city_id") ? cj["city_id"].text("city_" + std::to_string(i))
                                                : ("city_" + std::to_string(i));
      id_to_idx[cid] = i;
      in.city_ids.push_back(cid);
      const std::string reg =
          cj.has("unsd_sdg_region_8")
              ? cj["unsd_sdg_region_8"].text("Unknown")
              : (cj.has("unsd_sdg_region")
                     ? cj["unsd_sdg_region"].text("Unknown")
                     : (cj.has("region") ? cj["region"].text("Unknown") : "Unknown"));
      in.regions.push_back(reg);
      in.tier_labels.push_back(cj.has("tier") ? ugg::parse_tier_label(cj["tier"]) : 1);

      std::vector<double> row;
      if (split_blocks) {
        auto append_block = [&](const char* key, std::size_t expected_len) {
          if (const Json* bp = cj.find(key); bp && bp->is_array()) {
            for (const auto& v : bp->as_array()) {
              row.push_back(ugg::detail::require_finite_number(v, key));
            }
          } else {
            for (std::size_t q = 0; q < expected_len; ++q) row.push_back(0.0);
          }
        };
        append_block("static_features", kStaticTopologyCount);
        append_block("cfg_features", kCfgFeatureCount);
        append_block("csg_features", kCsgFeatureCount);
      } else if (const Json* fp = cj.find("features"); fp && fp->is_array()) {
        for (const auto& v : fp->as_array()) {
          row.push_back(ugg::detail::require_finite_number(v, "city.features"));
        }
      } else if (fp && fp->is_object()) {
        for (const auto& fn : in.feature_names) {
          row.push_back(ugg::detail::opt_finite_number(*fp, fn.c_str(), 0.0));
        }
      } else {
        throw std::invalid_argument(
            "Each city requires 'features' array/object or split feature blocks");
      }
      in.X.push_back(std::move(row));

      std::array<double, 3> cf{0.0, 0.0, 600.0};
      if (const Json* cp = cj.find("confounds"); cp && cp->is_object()) {
        cf[0] = ugg::detail::opt_finite_number(*cp, "log_nodes", 0.0);
        cf[1] = ugg::detail::opt_finite_number(*cp, "log_edges", 0.0);
        cf[2] = ugg::detail::opt_finite_number(*cp, "effective_radius_m", 600.0);
      } else if (cp && cp->is_array() && cp->size() >= 3) {
        cf[0] = ugg::detail::require_finite_number((*cp)[0], "confounds[0]");
        cf[1] = ugg::detail::require_finite_number((*cp)[1], "confounds[1]");
        cf[2] = ugg::detail::require_finite_number((*cp)[2], "confounds[2]");
      } else {
        cf[0] = ugg::detail::opt_finite_number(cj, "log_nodes", 0.0);
        cf[1] = ugg::detail::opt_finite_number(cj, "log_edges", 0.0);
        cf[2] = ugg::detail::opt_finite_number(cj, "effective_radius_m", 600.0);
      }
      in.confounds.push_back(cf);
    }
  } else if (const Json* xmp = req.find("feature_matrix"); xmp && xmp->is_array()) {
    const auto& rows = xmp->as_array();
    const std::size_t M = rows.size();
    for (std::size_t i = 0; i < M; ++i) {
      if (!rows[i].is_array()) throw std::invalid_argument("feature_matrix rows must be arrays");
      std::vector<double> r;
      for (const auto& v : rows[i].as_array()) {
        r.push_back(ugg::detail::require_finite_number(v, "feature_matrix"));
      }
      in.X.push_back(std::move(r));
      const std::string cid = (req.has("city_ids") && req["city_ids"].is_array() &&
                               i < req["city_ids"].size())
                                  ? req["city_ids"][i].text("city_" + std::to_string(i))
                                  : ("city_" + std::to_string(i));
      id_to_idx[cid] = i;
      in.city_ids.push_back(cid);
      const std::string reg = (req.has("regions") && req["regions"].is_array() &&
                               i < req["regions"].size())
                                  ? req["regions"][i].text("Unknown")
                                  : "Unknown";
      in.regions.push_back(reg);
      const int tier = (req.has("tiers") && req["tiers"].is_array() && i < req["tiers"].size())
                           ? ugg::parse_tier_label(req["tiers"][i])
                           : 1;
      in.tier_labels.push_back(tier);
      if (req.has("confounds") && req["confounds"].is_array() && i < req["confounds"].size() &&
          req["confounds"][i].is_array() && req["confounds"][i].size() >= 3) {
        in.confounds.push_back({
            ugg::detail::require_finite_number(req["confounds"][i][0], "confounds[0]"),
            ugg::detail::require_finite_number(req["confounds"][i][1], "confounds[1]"),
            ugg::detail::require_finite_number(req["confounds"][i][2], "confounds[2]")
        });
      } else {
        in.confounds.push_back({0.0, 0.0, 600.0});
      }
    }
  } else {
    throw std::invalid_argument(
        "evaluate_nested_cfg_csg_poset requires 'cities' or 'feature_matrix'");
  }

  const std::size_t M = in.X.size();
  const std::size_t P = M > 0 ? in.X[0].size() : 0;
  for (const auto& r : in.X) {
    if (r.size() != P) throw std::invalid_argument("All city feature rows must have equal length");
  }
  if (P == kTotalFeatureCount58 && in.feature_names.empty() && in.feature_families.empty()) {
    in.feature_names = canonical_feature_names_58();
    in.feature_families = canonical_feature_families_58();
  }
  while (in.feature_names.size() < P) {
    in.feature_names.push_back("f_" + std::to_string(in.feature_names.size()));
  }
  while (in.feature_families.size() < P) {
    in.feature_families.push_back(1);
  }

  auto resolve_city = [&](const Json& v) -> std::size_t {
    if (v.is_number()) {
      const auto idx =
          static_cast<std::size_t>(std::llround(ugg::detail::require_finite_number(v, "pair_idx")));
      if (idx < M) return idx;
      throw std::invalid_argument("Pair city index out of range");
    }
    if (v.is_string()) {
      const auto it = id_to_idx.find(v.as_string());
      if (it != id_to_idx.end()) return it->second;
      throw std::invalid_argument("Unknown city_id in pair: " + v.as_string());
    }
    throw std::invalid_argument("Invalid pair endpoint type");
  };

  auto parse_pair_list = [&](const Json* pp) {
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    if (!pp || !pp->is_array()) return pairs;
    for (const auto& item : pp->as_array()) {
      if (item.is_array() && item.size() >= 2) {
        pairs.push_back({resolve_city(item[0]), resolve_city(item[1])});
      } else if (item.is_object()) {
        const Json* w = item.find("winner");
        if (!w) w = item.find("dominator");
        const Json* l = item.find("loser");
        if (!l) l = item.find("dominated");
        if (w && l) pairs.push_back({resolve_city(*w), resolve_city(*l)});
      }
    }
    return pairs;
  };

  in.strict_pairs = parse_pair_list(req.find("strict_pairs"));
  in.majority_pairs = parse_pair_list(req.find("majority_pairs"));

  std::vector<std::pair<std::size_t, std::size_t>> strict_3axis =
      parse_pair_list(req.find("strict_pairs_3axis"));
  std::vector<std::pair<std::size_t, std::size_t>> majority_3axis =
      parse_pair_list(req.find("majority_pairs_3axis"));
  if (const Json* p3 = req.find("poset_3axis"); p3 && p3->is_object()) {
    if (strict_3axis.empty()) strict_3axis = parse_pair_list(p3->find("strict_pairs"));
    if (majority_3axis.empty()) majority_3axis = parse_pair_list(p3->find("majority_pairs"));
  }

  if (const Json* lp = req.find("ledger"); lp && lp->is_object()) {
    const DualPosetLedger dled = parse_dual_resilience_ledger(*lp);
    auto remap = [&](const std::vector<std::pair<std::size_t, std::size_t>>& src) {
      std::vector<std::pair<std::size_t, std::size_t>> dst;
      for (const auto& [wa, lb] : src) {
        const auto ia = id_to_idx.find(dled.primary_4axis.cities[wa].city_id);
        const auto ib = id_to_idx.find(dled.primary_4axis.cities[lb].city_id);
        if (ia != id_to_idx.end() && ib != id_to_idx.end()) {
          dst.push_back({ia->second, ib->second});
        }
      }
      return dst;
    };
    if (in.strict_pairs.empty()) in.strict_pairs = remap(dled.primary_4axis.strict_pairs);
    if (in.majority_pairs.empty()) in.majority_pairs = remap(dled.primary_4axis.majority_pairs);
    if (strict_3axis.empty() && dled.has_external_axes) {
      strict_3axis = remap(dled.strict_pairs_3axis);
    }
    if (majority_3axis.empty() && dled.has_external_axes) {
      majority_3axis = remap(dled.majority_pairs_3axis);
    }
  }

  ugg::PartialOrderEvalConfig cfg{};
  cfg.seed = ugg::detail::opt_u64(req, "seed", 20261202ULL);
  cfg.n_permutations = ugg::detail::opt_size_t(req, "n_permutations", 500);
  cfg.l2_lambda = ugg::detail::opt_finite_number(req, "l2_lambda", 1.0);
  cfg.n_cv_folds = std::max<std::size_t>(2, ugg::detail::opt_size_t(req, "n_cv_folds", 5));

  const auto rep_primary = evaluate_nested_poset_single(in, cfg, "primary_4axis");

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("admitted", Json(true));
  out.set("firewall", hardened_firewall_to_json(fw));
  out.set("primary_4axis", nested_poset_report_to_json(rep_primary));

  if (!strict_3axis.empty()) {
    ugg::PartialOrderEvalInput in3 = in;
    in3.strict_pairs = std::move(strict_3axis);
    in3.majority_pairs = std::move(majority_3axis);
    ugg::PartialOrderEvalConfig cfg3 = cfg;
    cfg3.seed = cfg.seed ^ 0x3A815E13ULL;
    const auto rep_3axis =
        evaluate_nested_poset_single(in3, cfg3, "non_topological_3axis_E1_E3_E4");
    out.set("has_3axis_witness", Json(true));
    out.set("non_topological_3axis_E1_E3_E4", nested_poset_report_to_json(rep_3axis));
  } else {
    out.set("has_3axis_witness", Json(false));
  }
  return out;
}

inline Json op_run_four_way_constructive_ablation(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("PreventiveUrbanDesign")
                              : "PreventiveUrbanDesign";
  const auto attrs = extract_string_array(req, "attributes");
  const auto nac_labels = extract_string_array(req, "nac_labels");
  const auto regions = extract_string_array(req, "regions");

  const Json* gp = req.find("graph");
  if (!gp) throw std::invalid_argument("run_four_way_constructive_ablation requires 'graph'");
  if (!gp->is_object()) {
    throw std::invalid_argument("run_four_way_constructive_ablation 'graph' must be an object");
  }

  const HardenedFirewallReport fw = evaluate_hardened_firewall(
      pm, attrs, {gp}, nac_labels, regions, req.find("nac_spec"));
  if (!fw.admitted) return make_refusal_response(fw);

  const ugg::ParsedCityGraph parsed = ugg::parse_typed_graph_from_json(*gp);
  dpo::ContextDpoOptions dopt{};
  dopt.hrg_options.level =
      std::clamp<int>(static_cast<int>(ugg::detail::opt_size_t(req, "level", 1)), 1, 3);
  dopt.hrg_options.max_leaf_size =
      std::max<std::size_t>(1, ugg::detail::opt_size_t(req, "max_leaf_size", 5));
  dopt.alpha_ctx = ugg::detail::opt_finite_number(req, "alpha_ctx", 2.0);
  dopt.nac_spec = parse_nac_spec(req.find("nac_spec"));

  const dpo::ContextDpoResult induced = dpo::induce_context_dpo(parsed.graph, dopt);

  const std::uint64_t seed = ugg::detail::opt_u64(req, "seed", 101ULL);
  const std::size_t n_samples =
      std::max<std::size_t>(1, ugg::detail::opt_size_t(req, "n_samples", 12));
  const std::size_t target_nodes = ugg::detail::opt_size_t(req, "target_nodes", 0);
  const bool verify_t1 = ugg::detail::opt_bool(req, "verify_tier1_parity", false);

  const auto rep = run_extended_four_way_ablation(
      induced.hrg.grammar, induced.model, parsed.city_id, "", seed, n_samples, target_nodes,
      fw.mode, dopt.nac_spec, verify_t1);
  return extended_four_way_ablation_to_json(rep);
}

inline Json answer(const Json& req) {
  if (!req.is_object()) throw std::invalid_argument("Request must be a JSON object");
  const std::string op = req["op"].text();
  if (op.empty()) throw std::invalid_argument("Missing non-empty 'op' field");

  if (op == "induce_context_dpo_city") return op_induce_context_dpo_city(req);
  if (op == "compare_prequential_csg_vs_cfg") return op_compare_prequential_csg_vs_cfg(req);
  if (op == "evaluate_nested_cfg_csg_poset") return op_evaluate_nested_cfg_csg_poset(req);
  if (op == "run_four_way_constructive_ablation") {
    return op_run_four_way_constructive_ablation(req);
  }
  if (op == "audit_csg_firewall") return op_audit_csg_firewall(req);

  throw std::invalid_argument("Unknown operation: " + op);
}

}  // namespace science::urban_csg_grammar
