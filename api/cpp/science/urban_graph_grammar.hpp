// Typed Heterogeneous Urban Graph Grammar, Multi-Resolution Induction,
// Cascade-Cycle Holonomy, Cross-City Prequential Transfer, Partial-Order
// Dominance Learning, Exact Coalition Shapley Attribution, and Constructive
// Procedural Urban Design Library for the Noetarium API (ADR 0202, Tiers 2 & 3).
//
// Directly composes pure C++20 foundations with zero upstream refactors:
//   - syntaxis::typed_hrg (TypedGraph, TypeLattice, induce_typed_hrg,
//                          replay_derivation, prequential_codelength,
//                          extract_derivation_features, sample_resilient_city,
//                          ablate_grammar_bridges, run_causal_rule_ablation,
//                          Neutrality Declaration Section 3.6 Care-Ethics Firewall)
//   - klimax::cycles      (detect_trajectory_snowball signed Levy area & winding
//                          on 3D derivation-step resilience trajectories,
//                          analyze_cycle_circulation exact Johnson + discrete
//                          Helmholtz-Hodge decomposition on 6-family urban layer
//                          coupling graphs)
//
// Strictly deterministic across single-threaded and OpenMP multi-threaded execution
// (bit-identical JSON output under OMP_NUM_THREADS=1 and OMP_NUM_THREADS=N).
// Pure 7-bit ASCII, zero em dashes, zero warnings under GCC 11.5 -Wall -Wextra.

#pragma once

#include "json.hpp"

#include <calx/random/stream.hpp>
#include <klimax/cycles.hpp>
#include <syntaxis/typed_hrg/typed_hrg.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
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

namespace science::urban_graph_grammar {

namespace hrg = syntaxis::typed_hrg;
namespace cyc = klimax::cycles;

// ============================================================================
// 1. Utilities, Finite-Safe JSON Helpers, and File I/O Helpers
// ============================================================================

inline constexpr std::size_t kStaticBaselineCount = 5;
inline constexpr std::size_t kDerivationFeatureCount = 32;
inline constexpr std::size_t kHolonomyFeatureCount = 2;
inline constexpr std::size_t kTotalCityFeatureCount =
    kStaticBaselineCount + kDerivationFeatureCount + kHolonomyFeatureCount;
inline constexpr std::size_t kNumGrammarFamilies = 5;

inline constexpr std::array<const char*, kNumGrammarFamilies> kGrammarFamilyNames = {
    "Family1_GrammaticalInfoTheory",
    "Family2_SyntaxTreeGeometry",
    "Family3_RuleSpectrumMotifs",
    "Family4_CrossLevelOntology",
    "Family5_ResilienceTrajectories"
};

namespace detail {

inline Json finite_or_null(double x) {
  return std::isfinite(x) ? Json(x) : Json(nullptr);
}

inline double sanitize_finite(double x, double fallback = 0.0) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline std::string to_lower_ascii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  return out;
}

inline std::uint16_t fnv1a_u16(std::string_view s) noexcept {
  std::uint32_t h = 2166136261u;
  for (unsigned char c : s) {
    h ^= static_cast<std::uint32_t>(c);
    h *= 16777619u;
  }
  const std::uint16_t folded = static_cast<std::uint16_t>((h ^ (h >> 16)) & 0xFFFFu);
  return folded == 0u ? 1u : folded;
}

inline bool read_file_all(const std::string& path, std::string& out) {
  std::ifstream ifs(path, std::ios::binary);
  if (!ifs) return false;
  std::ostringstream oss;
  oss << ifs.rdbuf();
  out = oss.str();
  return true;
}

inline bool write_file_atomic(const std::string& path, const std::string& content) {
  const std::string tmp = path + ".tmp";
  {
    std::ofstream ofs(tmp, std::ios::binary | std::ios::trunc);
    if (!ofs) return false;
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!ofs.good()) return false;
  }
  std::remove(path.c_str());
  if (std::rename(tmp.c_str(), path.c_str()) != 0) {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) return false;
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    std::remove(tmp.c_str());
    return ofs.good();
  }
  return true;
}

inline double require_finite_number(const Json& j, const char* ctx) {
  if (!j.is_number()) {
    throw std::invalid_argument(std::string("Expected finite number for ") + ctx);
  }
  const double v = j.as_number();
  if (!std::isfinite(v)) {
    throw std::invalid_argument(std::string("Non-finite number for ") + ctx);
  }
  return v;
}

inline double opt_finite_number(const Json& obj, const char* key, double fallback) {
  const Json* p = obj.find(key);
  if (!p || p->is_null()) return fallback;
  return require_finite_number(*p, key);
}

inline std::size_t opt_size_t(const Json& obj, const char* key, std::size_t fallback) {
  const Json* p = obj.find(key);
  if (!p || p->is_null()) return fallback;
  const double v = require_finite_number(*p, key);
  if (v < 0.0) {
    throw std::invalid_argument(std::string("Expected non-negative integer for ") + key);
  }
  return static_cast<std::size_t>(std::llround(v));
}

inline std::uint64_t opt_u64(const Json& obj, const char* key, std::uint64_t fallback) {
  const Json* p = obj.find(key);
  if (!p || p->is_null()) return fallback;
  const double v = require_finite_number(*p, key);
  if (v < 0.0) {
    throw std::invalid_argument(std::string("Expected non-negative seed for ") + key);
  }
  return static_cast<std::uint64_t>(std::llround(v));
}

inline bool opt_bool(const Json& obj, const char* key, bool fallback) {
  const Json* p = obj.find(key);
  if (!p || p->is_null()) return fallback;
  if (!p->is_bool()) {
    throw std::invalid_argument(std::string("Expected boolean for ") + key);
  }
  return p->as_bool();
}

inline std::pair<double, double> mean_and_sd(const std::vector<double>& xs) noexcept {
  if (xs.empty()) return {0.0, 0.0};
  double m = 0.0;
  for (double v : xs) m += v;
  m /= static_cast<double>(xs.size());
  if (xs.size() < 2) return {m, 0.0};
  double ss = 0.0;
  for (double v : xs) {
    const double d = v - m;
    ss += d * d;
  }
  return {m, std::sqrt(std::max(0.0, ss / static_cast<double>(xs.size() - 1)))};
}

// Gaussian elimination with partial pivoting for small dense systems A x = b.
inline bool solve_linear_system(std::vector<std::vector<double>> A,
                                std::vector<double> b,
                                std::vector<double>& x) {
  const std::size_t n = A.size();
  if (n == 0 || b.size() != n) return false;
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t piv = col;
    double best = std::fabs(A[col][col]);
    for (std::size_t row = col + 1; row < n; ++row) {
      const double v = std::fabs(A[row][col]);
      if (v > best) {
        best = v;
        piv = row;
      }
    }
    if (!std::isfinite(best) || best < 1e-15) return false;
    if (piv != col) {
      std::swap(A[col], A[piv]);
      std::swap(b[col], b[piv]);
    }
    const double diag = A[col][col];
    for (std::size_t row = col + 1; row < n; ++row) {
      const double fac = A[row][col] / diag;
      if (fac == 0.0) continue;
      A[row][col] = 0.0;
      for (std::size_t j = col + 1; j < n; ++j) {
        A[row][j] -= fac * A[col][j];
      }
      b[row] -= fac * b[col];
    }
  }
  x.assign(n, 0.0);
  for (std::size_t i = n; i-- > 0;) {
    double s = b[i];
    for (std::size_t j = i + 1; j < n; ++j) s -= A[i][j] * x[j];
    x[i] = s / A[i][i];
    if (!std::isfinite(x[i])) return false;
  }
  return true;
}

inline double normal_cdf(double z) noexcept {
  return 0.5 * std::erfc(-z * 0.70710678118654752440);
}

// Exact paired Wilcoxon signed-rank two-sided p-value (exact enumeration for n <= 16,
// continuity-corrected normal approximation with exact tie correction for n > 16).
inline double wilcoxon_signed_rank_p(const std::vector<double>& a,
                                     const std::vector<double>& b) {
  const std::size_t m = std::min(a.size(), b.size());
  std::vector<double> diffs;
  diffs.reserve(m);
  for (std::size_t i = 0; i < m; ++i) {
    const double d = a[i] - b[i];
    if (std::isfinite(d) && std::fabs(d) > 1e-12) diffs.push_back(d);
  }
  const std::size_t n = diffs.size();
  if (n == 0) return 1.0;

  std::vector<std::pair<double, int>> mag;
  mag.reserve(n);
  for (double d : diffs) mag.push_back({std::fabs(d), d > 0.0 ? 1 : -1});
  std::sort(mag.begin(), mag.end(),
            [](const auto& x, const auto& y) { return x.first < y.first; });

  std::vector<double> ranks(n, 0.0);
  double tie_corr = 0.0;
  std::size_t i = 0;
  while (i < n) {
    std::size_t j = i + 1;
    while (j < n && std::fabs(mag[j].first - mag[i].first) <= 1e-12) ++j;
    const double avg_r = 0.5 * static_cast<double>(i + 1 + j);
    for (std::size_t k = i; k < j; ++k) ranks[k] = avg_r;
    const std::size_t t = j - i;
    if (t > 1) {
      const double td = static_cast<double>(t);
      tie_corr += td * (td * td - 1.0);
    }
    i = j;
  }

  double w_pos = 0.0;
  double w_tot = 0.0;
  for (std::size_t k = 0; k < n; ++k) {
    w_tot += ranks[k];
    if (mag[k].second > 0) w_pos += ranks[k];
  }
  const double w_obs = std::min(w_pos, w_tot - w_pos);

  if (n <= 16) {
    const std::uint64_t total_masks = static_cast<std::uint64_t>(1) << n;
    std::uint64_t extreme = 0;
    for (std::uint64_t mask = 0; mask < total_masks; ++mask) {
      double wp = 0.0;
      for (std::size_t k = 0; k < n; ++k) {
        if ((mask >> k) & 1ULL) wp += ranks[k];
      }
      const double w = std::min(wp, w_tot - wp);
      if (w <= w_obs + 1e-12) ++extreme;
    }
    return std::clamp(static_cast<double>(extreme) / static_cast<double>(total_masks), 0.0, 1.0);
  }

  const double nd = static_cast<double>(n);
  const double mean_w = nd * (nd + 1.0) / 4.0;
  const double var_w = std::max(1e-12, (nd * (nd + 1.0) * (2.0 * nd + 1.0) - 0.5 * tie_corr) / 24.0);
  const double z = std::max(0.0, std::fabs(w_pos - mean_w) - 0.5) / std::sqrt(var_w);
  return std::clamp(2.0 * (1.0 - normal_cdf(z)), 0.0, 1.0);
}

// Deterministic paired sign-flip permutation p-value (two-sided).
inline double paired_sign_flip_p(const std::vector<double>& a,
                                 const std::vector<double>& b,
                                 std::uint64_t seed,
                                 std::size_t n_perm = 2000) {
  const std::size_t n = std::min(a.size(), b.size());
  if (n == 0 || n_perm == 0) return 1.0;
  std::vector<double> d(n, 0.0);
  double obs = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    d[i] = a[i] - b[i];
    obs += d[i];
  }
  const double abs_obs = std::fabs(obs);
  if (abs_obs <= 1e-15) return 1.0;

  calx::random::Stream rng(seed, 0x5164F11Eu, static_cast<std::uint32_t>(n), 0);
  std::size_t ge = 0;
  for (std::size_t p = 0; p < n_perm; ++p) {
    double s = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      s += rng.bernoulli(0.5) ? d[i] : -d[i];
    }
    if (std::fabs(s) >= abs_obs - 1e-12) ++ge;
  }
  return static_cast<double>(ge + 1) / static_cast<double>(n_perm + 1);
}

}  // namespace detail

// ============================================================================
// 2. Neutrality Declaration Section 3.6 Care-Ethics Firewall Wrapper
// ============================================================================

inline constexpr std::array<hrg::PurposeMode, 8> kAllPurposeModes = {
    hrg::PurposeMode::PreventiveUrbanDesign,
    hrg::PurposeMode::LifelineRedundancyPlanning,
    hrg::PurposeMode::EquitableCommonsAllocation,
    hrg::PurposeMode::DiagnosticResilienceAudit,
    hrg::PurposeMode::ExclusionaryZoning,
    hrg::PurposeMode::SpeculativeDisplacement,
    hrg::PurposeMode::InsuranceRedlining,
    hrg::PurposeMode::CoerciveClearance
};

inline const char* purpose_mode_name(hrg::PurposeMode m) noexcept {
  switch (m) {
    case hrg::PurposeMode::PreventiveUrbanDesign:
      return "PreventiveUrbanDesign";
    case hrg::PurposeMode::LifelineRedundancyPlanning:
      return "LifelineRedundancyPlanning";
    case hrg::PurposeMode::EquitableCommonsAllocation:
      return "EquitableCommonsAllocation";
    case hrg::PurposeMode::DiagnosticResilienceAudit:
      return "DiagnosticResilienceAudit";
    case hrg::PurposeMode::ExclusionaryZoning:
      return "ExclusionaryZoning";
    case hrg::PurposeMode::SpeculativeDisplacement:
      return "SpeculativeDisplacement";
    case hrg::PurposeMode::InsuranceRedlining:
      return "InsuranceRedlining";
    case hrg::PurposeMode::CoerciveClearance:
      return "CoerciveClearance";
  }
  return "Unknown";
}

inline std::optional<hrg::PurposeMode> parse_purpose_mode(std::string_view raw) {
  std::string norm;
  norm.reserve(raw.size());
  for (char c : raw) {
    if (c == '_' || c == '-' || c == ' ') continue;
    norm.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  if (norm == "preventiveurbandesign") return hrg::PurposeMode::PreventiveUrbanDesign;
  if (norm == "lifelineredundancyplanning") return hrg::PurposeMode::LifelineRedundancyPlanning;
  if (norm == "equitablecommonsallocation") return hrg::PurposeMode::EquitableCommonsAllocation;
  if (norm == "diagnosticresilienceaudit") return hrg::PurposeMode::DiagnosticResilienceAudit;
  if (norm == "exclusionaryzoning") return hrg::PurposeMode::ExclusionaryZoning;
  if (norm == "speculativedisplacement") return hrg::PurposeMode::SpeculativeDisplacement;
  if (norm == "insuranceredlining") return hrg::PurposeMode::InsuranceRedlining;
  if (norm == "coerciveclearance") return hrg::PurposeMode::CoerciveClearance;
  return std::nullopt;
}

struct FullFirewallReport {
  bool admitted = false;
  bool purpose_admitted = false;
  bool attributes_passed = true;
  bool known_purpose = false;
  hrg::PurposeMode mode = hrg::PurposeMode::ExclusionaryZoning;
  std::string purpose_name = "Unknown";
  std::string code = "REFUSED_UNKNOWN_PURPOSE";
  std::string neutrality_citation =
      "Wanhong Huang Declaration of Permanent Political Neutrality Section 3.6";
  std::string reason =
      "Refused under Section 3.6 Care-Ethics Guardrail: unrecognized purpose mode.";
  std::vector<std::string> prohibited_attributes;
};

inline FullFirewallReport evaluate_full_firewall(
    std::string_view purpose_str,
    const std::vector<std::string>& attribute_names = {}) {
  FullFirewallReport rep{};
  for (const auto& attr : attribute_names) {
    if (hrg::has_prohibited_attribute_name(attr)) {
      rep.prohibited_attributes.push_back(attr);
    }
  }
  rep.attributes_passed = rep.prohibited_attributes.empty();

  const auto parsed = parse_purpose_mode(purpose_str);
  if (!parsed) {
    rep.known_purpose = false;
    rep.purpose_admitted = false;
    rep.admitted = false;
    rep.purpose_name = std::string(purpose_str);
    rep.code = "REFUSED_UNKNOWN_PURPOSE";
    rep.reason =
        "Refused under Section 3.6 Care-Ethics Guardrail: unrecognized purpose mode.";
    return rep;
  }

  rep.known_purpose = true;
  rep.mode = *parsed;
  rep.purpose_name = purpose_mode_name(*parsed);
  const hrg::FirewallVerdict v = hrg::evaluate_urban_grammar_firewall(*parsed);
  rep.purpose_admitted = v.admitted;
  rep.code = v.code;
  rep.neutrality_citation = v.citation;
  rep.reason = v.reason;

  if (!rep.purpose_admitted) {
    rep.admitted = false;
    return rep;
  }
  if (!rep.attributes_passed) {
    rep.admitted = false;
    rep.code = "REFUSED_PROHIBITED_ATTRIBUTE";
    rep.reason =
        "Refused under Section 3.6 Care-Ethics Guardrail: prohibited demographic or "
        "coercive targeting attribute detected in schema.";
    return rep;
  }
  rep.admitted = true;
  return rep;
}

inline FullFirewallReport evaluate_full_firewall(
    hrg::PurposeMode mode,
    const std::vector<std::string>& attribute_names = {}) {
  return evaluate_full_firewall(purpose_mode_name(mode), attribute_names);
}

inline Json firewall_report_to_json(const FullFirewallReport& fw) {
  Json j = Json::object();
  j.set("admitted", Json(fw.admitted));
  j.set("care_ethics_guardrail_passed", Json(fw.admitted));
  j.set("purpose_admitted", Json(fw.purpose_admitted));
  j.set("attributes_passed", Json(fw.attributes_passed));
  j.set("firewall_verdict", Json(fw.admitted ? "Admitted" : "RejectedProhibitedUse"));
  j.set("purpose_mode", Json(fw.purpose_name));
  j.set("code", Json(fw.code));
  j.set("neutrality_citation", Json(fw.neutrality_citation));
  j.set("reason", Json(fw.reason));
  j.set("prohibited_attributes", Json(fw.prohibited_attributes));
  return j;
}

// ============================================================================
// 3. TypedGraph JSON Parsing, Serialization, and Static Graph Baselines
// ============================================================================

inline std::uint8_t parse_l1_family(const Json& node_obj) {
  if (const Json* t = node_obj.find("type"); t && t->is_object()) {
    if (const Json* l1 = t->find("l1"); l1 && l1->is_number()) {
      const int v = static_cast<int>(std::llround(detail::require_finite_number(*l1, "type.l1")));
      if (v >= 0 && v < static_cast<int>(hrg::TypeLattice::kLevel1Count)) {
        return static_cast<std::uint8_t>(v);
      }
      throw std::invalid_argument("type.l1 out of range [0, 5]");
    }
    if (const Json* l1 = t->find("l1"); l1 && l1->is_string()) {
      const std::string low = detail::to_lower_ascii(l1->as_string());
      if (low.find("shelter") != std::string::npos || low.find("built") != std::string::npos) return 0;
      if (low.find("mobil") != std::string::npos) return 1;
      if (low.find("lifeline") != std::string::npos || low.find("metabol") != std::string::npos) return 2;
      if (low.find("ecolog") != std::string::npos || low.find("blue") != std::string::npos) return 3;
      if (low.find("social") != std::string::npos || low.find("civic") != std::string::npos) return 4;
      if (low.find("bound") != std::string::npos || low.find("parcel") != std::string::npos) return 5;
    }
  }
  if (const Json* lf = node_obj.find("l1_family"); lf && lf->is_string()) {
    const std::string low = detail::to_lower_ascii(lf->as_string());
    if (low.find("shelter") != std::string::npos || low.find("built") != std::string::npos) return 0;
    if (low.find("mobil") != std::string::npos) return 1;
    if (low.find("lifeline") != std::string::npos || low.find("metabol") != std::string::npos) return 2;
    if (low.find("ecolog") != std::string::npos || low.find("blue") != std::string::npos) return 3;
    if (low.find("social") != std::string::npos || low.find("civic") != std::string::npos) return 4;
    if (low.find("bound") != std::string::npos || low.find("parcel") != std::string::npos) return 5;
  }
  if (const Json* l1 = node_obj.find("l1"); l1 && l1->is_number()) {
    const int v = static_cast<int>(std::llround(detail::require_finite_number(*l1, "l1")));
    if (v >= 0 && v < static_cast<int>(hrg::TypeLattice::kLevel1Count)) {
      return static_cast<std::uint8_t>(v);
    }
    throw std::invalid_argument("l1 out of range [0, 5]");
  }
  if (const Json* l1i = node_obj.find("l1_id"); l1i && l1i->is_number()) {
    const int v = static_cast<int>(std::llround(detail::require_finite_number(*l1i, "l1_id")));
    if (v >= 1 && v <= static_cast<int>(hrg::TypeLattice::kLevel1Count)) {
      return static_cast<std::uint8_t>(v - 1);
    }
    if (v >= 0 && v < static_cast<int>(hrg::TypeLattice::kLevel1Count)) {
      return static_cast<std::uint8_t>(v);
    }
  }
  return 0u;
}

inline std::uint16_t parse_u16_code(const Json* p) {
  if (!p || p->is_null()) return 0u;
  if (p->is_number()) {
    const double d = detail::require_finite_number(*p, "type_code");
    if (d < 0.0) return 0u;
    return static_cast<std::uint16_t>(static_cast<std::uint64_t>(std::llround(d)) & 0xFFFFu);
  }
  if (p->is_string()) {
    return detail::fnv1a_u16(p->as_string());
  }
  return 0u;
}

inline hrg::EdgeKind parse_edge_kind(const Json& edge_obj) {
  const Json* kp = edge_obj.find("kind");
  if (!kp) kp = edge_obj.find("edge_kind");
  if (!kp || kp->is_null()) return hrg::EdgeKind::StreetConnectivity;
  if (kp->is_number()) {
    const int v = static_cast<int>(std::llround(detail::require_finite_number(*kp, "edge.kind")));
    if (v >= 0 && v < static_cast<int>(hrg::TypeLattice::kEdgeKindCount)) {
      return static_cast<hrg::EdgeKind>(v);
    }
    if (v == static_cast<int>(hrg::TypeLattice::kEdgeKindCount)) {
      return hrg::EdgeKind::BlueGreenBuffer;
    }
    throw std::invalid_argument("edge.kind out of range [0, 5]");
  }
  if (kp->is_string()) {
    const std::string low = detail::to_lower_ascii(kp->as_string());
    if (low.find("street") != std::string::npos && low.find("building") == std::string::npos) {
      return hrg::EdgeKind::StreetConnectivity;
    }
    if (low.find("transit") != std::string::npos) return hrg::EdgeKind::TransitLink;
    if (low.find("lifeline") != std::string::npos) return hrg::EdgeKind::LifelineService;
    if (low.find("civic") != std::string::npos || low.find("building_street") != std::string::npos) {
      return hrg::EdgeKind::CivicInterface;
    }
    if (low.find("blue") != std::string::npos || low.find("green") != std::string::npos) {
      return hrg::EdgeKind::BlueGreenBuffer;
    }
    if (low.find("spatial") != std::string::npos || low.find("barrier") != std::string::npos ||
        low.find("block") != std::string::npos) {
      return hrg::EdgeKind::SpatialAdjacency;
    }
  }
  return hrg::EdgeKind::StreetConnectivity;
}

struct ParsedCityGraph {
  std::string city_id;
  hrg::TypedGraph graph{};
  double effective_radius_m = 600.0;
  std::vector<std::string> schema_attributes;
};

inline ParsedCityGraph parse_typed_graph_from_json(const Json& gj) {
  if (!gj.is_object()) {
    throw std::invalid_argument("graph must be a JSON object");
  }
  const Json* nodes_p = gj.find("nodes");
  if (!nodes_p || !nodes_p->is_array()) {
    throw std::invalid_argument("graph.nodes must be an array");
  }

  ParsedCityGraph out{};
  if (const Json* cid = gj.find("city_id"); cid && cid->is_string()) {
    out.city_id = cid->as_string();
  }
  if (const Json* attrs = gj.find("attributes"); attrs && attrs->is_array()) {
    for (const auto& a : attrs->as_array()) {
      if (a.is_string()) out.schema_attributes.push_back(a.as_string());
    }
  }

  const auto& nodes_arr = nodes_p->as_array();
  std::unordered_map<std::string, std::size_t> str_id_map;
  std::unordered_map<std::int64_t, std::size_t> int_id_map;
  str_id_map.reserve(nodes_arr.size() * 2 + 1);
  int_id_map.reserve(nodes_arr.size() * 2 + 1);

  double xmin = std::numeric_limits<double>::infinity();
  double xmax = -std::numeric_limits<double>::infinity();
  double ymin = std::numeric_limits<double>::infinity();
  double ymax = -std::numeric_limits<double>::infinity();

  for (std::size_t i = 0; i < nodes_arr.size(); ++i) {
    const Json& nj = nodes_arr[i];
    if (!nj.is_object()) {
      throw std::invalid_argument("Each graph node must be a JSON object");
    }
    // Collect any extra attribute keys on first node for Section 3.6 schema audit
    if (i == 0) {
      for (const auto& kv : nj.as_object()) {
        out.schema_attributes.push_back(kv.first);
      }
      if (const Json* ap = nj.find("attr"); ap && ap->is_object()) {
        for (const auto& kv : ap->as_object()) {
          out.schema_attributes.push_back(kv.first);
        }
      }
    }

    double x = 0.0;
    double y = 0.0;
    if (nj.has("x")) x = detail::require_finite_number(nj["x"], "node.x");
    else if (nj.has("utm_x")) x = detail::require_finite_number(nj["utm_x"], "node.utm_x");
    else if (nj.has("lon")) x = detail::require_finite_number(nj["lon"], "node.lon");

    if (nj.has("y")) y = detail::require_finite_number(nj["y"], "node.y");
    else if (nj.has("utm_y")) y = detail::require_finite_number(nj["utm_y"], "node.utm_y");
    else if (nj.has("lat")) y = detail::require_finite_number(nj["lat"], "node.lat");

    hrg::NodeType nt{};
    nt.l1 = parse_l1_family(nj);
    if (const Json* tj = nj.find("type"); tj && tj->is_object()) {
      nt.l2 = parse_u16_code(tj->find("l2"));
      nt.l3 = parse_u16_code(tj->find("l3"));
    } else {
      if (const Json* p2 = nj.find("l2")) nt.l2 = parse_u16_code(p2);
      else if (const Json* p2c = nj.find("l2_code")) nt.l2 = parse_u16_code(p2c);
      else if (const Json* p2n = nj.find("l2_class")) nt.l2 = parse_u16_code(p2n);

      if (const Json* p3 = nj.find("l3")) nt.l3 = parse_u16_code(p3);
      else if (const Json* p3t = nj.find("l3_tag")) nt.l3 = parse_u16_code(p3t);
      else if (const Json* p3s = nj.find("l3_subtype")) nt.l3 = parse_u16_code(p3s);
    }

    hrg::NodeAttributes na{};
    const Json& attr_src = (nj.has("attr") && nj["attr"].is_object()) ? nj["attr"] : nj;
    double lc = detail::opt_finite_number(attr_src, "lifeline_criticality", 0.0);
    if (lc > 1.0) lc = lc / 3.0;
    double po = detail::opt_finite_number(attr_src, "public_access_openness", 0.5);
    if (po > 1.0) po = po / 2.0;
    const std::size_t cap = detail::opt_size_t(attr_src, "capacity_tier", 1);
    na.lifeline_criticality = std::clamp(lc, 0.0, 1.0);
    na.public_access_openness = std::clamp(po, 0.0, 1.0);
    na.capacity_tier = static_cast<std::uint8_t>(std::min<std::size_t>(cap, 255));

    const std::size_t idx = out.graph.add_node(x, y, nt, na);
    if (const Json* idp = nj.find("id"); idp && !idp->is_null()) {
      if (idp->is_string()) str_id_map[idp->as_string()] = idx;
      else if (idp->is_number()) {
        int_id_map[static_cast<std::int64_t>(std::llround(idp->as_number()))] = idx;
      }
    }
    xmin = std::min(xmin, x);
    xmax = std::max(xmax, x);
    ymin = std::min(ymin, y);
    ymax = std::max(ymax, y);
  }

  auto resolve_endpoint = [&](const Json& ep, const char* ctx) -> std::size_t {
    if (ep.is_number()) {
      const double d = detail::require_finite_number(ep, ctx);
      const auto raw_i = static_cast<std::int64_t>(std::llround(d));
      const auto it = int_id_map.find(raw_i);
      if (it != int_id_map.end()) return it->second;
      if (raw_i >= 0 && static_cast<std::size_t>(raw_i) < out.graph.node_count()) {
        return static_cast<std::size_t>(raw_i);
      }
      throw std::invalid_argument(std::string("Edge endpoint out of range: ") + ctx);
    }
    if (ep.is_string()) {
      const auto it = str_id_map.find(ep.as_string());
      if (it != str_id_map.end()) return it->second;
      throw std::invalid_argument(std::string("Unknown string edge endpoint: ") + ep.as_string());
    }
    throw std::invalid_argument(std::string("Invalid edge endpoint type for ") + ctx);
  };

  if (const Json* edges_p = gj.find("edges"); edges_p && !edges_p->is_null()) {
    if (!edges_p->is_array()) {
      throw std::invalid_argument("graph.edges must be an array");
    }
    for (const auto& ej : edges_p->as_array()) {
      if (!ej.is_object()) {
        throw std::invalid_argument("Each graph edge must be a JSON object");
      }
      const Json* up = ej.find("u");
      if (!up) up = ej.find("source");
      const Json* vp = ej.find("v");
      if (!vp) vp = ej.find("target");
      if (!up || !vp) {
        throw std::invalid_argument("Edge missing u/v (or source/target) endpoints");
      }
      const std::size_t u = resolve_endpoint(*up, "edge.u");
      const std::size_t v = resolve_endpoint(*vp, "edge.v");
      const hrg::EdgeKind kind = parse_edge_kind(ej);
      double w = 1.0;
      if (const Json* wp = ej.find("weight")) {
        w = detail::require_finite_number(*wp, "edge.weight");
        if (w <= 0.0) throw std::invalid_argument("edge.weight must be positive");
      } else if (const Json* lp = ej.find("length_m")) {
        w = detail::require_finite_number(*lp, "edge.length_m");
        if (w <= 0.0) throw std::invalid_argument("edge.length_m must be positive");
      }
      out.graph.add_edge(u, v, kind, w);
    }
  }

  if (gj.has("effective_radius_m") && !gj["effective_radius_m"].is_null()) {
    out.effective_radius_m = detail::require_finite_number(gj["effective_radius_m"], "effective_radius_m");
  } else if (out.graph.node_count() >= 2 && std::isfinite(xmin)) {
    const double r = 0.5 * std::hypot(xmax - xmin, ymax - ymin);
    out.effective_radius_m = (r > 1e-6) ? r : 600.0;
  } else {
    out.effective_radius_m = 600.0;
  }

  return out;
}

inline Json serialize_typed_graph(const hrg::TypedGraph& g) {
  Json out = Json::object();
  Json nodes = Json::array();
  for (std::size_t i = 0; i < g.node_count(); ++i) {
    const auto& nd = g.nodes[i];
    Json nj = Json::object();
    nj.set("id", Json(static_cast<double>(i)));
    nj.set("x", detail::finite_or_null(nd.x));
    nj.set("y", detail::finite_or_null(nd.y));
    Json tj = Json::object();
    tj.set("l1", Json(static_cast<double>(nd.type.l1)));
    tj.set("l2", Json(static_cast<double>(nd.type.l2)));
    tj.set("l3", Json(static_cast<double>(nd.type.l3)));
    nj.set("type", std::move(tj));
    Json aj = Json::object();
    aj.set("lifeline_criticality", detail::finite_or_null(nd.attr.lifeline_criticality));
    aj.set("public_access_openness", detail::finite_or_null(nd.attr.public_access_openness));
    aj.set("capacity_tier", Json(static_cast<double>(nd.attr.capacity_tier)));
    nj.set("attr", std::move(aj));
    nodes.push(std::move(nj));
  }
  Json edges = Json::array();
  for (const auto& e : g.edges) {
    Json ej = Json::object();
    ej.set("u", Json(static_cast<double>(e.u)));
    ej.set("v", Json(static_cast<double>(e.v)));
    ej.set("kind", Json(static_cast<double>(static_cast<std::uint8_t>(e.kind))));
    ej.set("weight", detail::finite_or_null(e.weight));
    edges.push(std::move(ej));
  }
  out.set("nodes", std::move(nodes));
  out.set("edges", std::move(edges));
  return out;
}

struct StaticGraphBaseline {
  std::size_t node_count = 0;
  std::size_t edge_count = 0;
  double mean_degree = 0.0;
  double clustering_coeff = 0.0;
  double density = 0.0;
  double lcc_fraction = 0.0;
  double log_nodes = 0.0;
  double log_edges = 0.0;
  double effective_radius_m = 600.0;
  std::array<double, hrg::TypeLattice::kLevel1Count> l1_fractions{};
};

inline StaticGraphBaseline compute_static_baselines(const hrg::TypedGraph& g,
                                                    double effective_radius_m = 600.0) {
  StaticGraphBaseline b{};
  const std::size_t n = g.node_count();
  const std::size_t m = g.edge_count();
  b.node_count = n;
  b.edge_count = m;
  b.effective_radius_m =
      (std::isfinite(effective_radius_m) && effective_radius_m > 0.0) ? effective_radius_m : 600.0;
  b.log_nodes = std::log(static_cast<double>(std::max<std::size_t>(1, n)));
  b.log_edges = std::log(static_cast<double>(std::max<std::size_t>(1, m)));
  if (n == 0) return b;

  b.mean_degree = (2.0 * static_cast<double>(m)) / static_cast<double>(n);
  b.density = (n >= 2) ? (2.0 * static_cast<double>(m)) /
                             (static_cast<double>(n) * static_cast<double>(n - 1))
                       : 0.0;
  b.lcc_fraction = static_cast<double>(g.largest_component_size()) / static_cast<double>(n);

  // Exact mean local Watts-Strogatz clustering coefficient.
  double c_sum = 0.0;
  for (std::size_t u = 0; u < n; ++u) {
    const auto& au = g.adj[u];
    const std::size_t d = au.size();
    if (d < 2) continue;
    std::size_t closed = 0;
    for (std::size_t i = 0; i < d; ++i) {
      const std::size_t v = au[i].first;
      for (std::size_t j = i + 1; j < d; ++j) {
        if (g.has_edge(v, au[j].first)) ++closed;
      }
    }
    c_sum += (2.0 * static_cast<double>(closed)) / static_cast<double>(d * (d - 1));
  }
  b.clustering_coeff = c_sum / static_cast<double>(n);

  const auto hist = g.l1_histogram();
  for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
    b.l1_fractions[f] = static_cast<double>(hist[f]) / static_cast<double>(n);
  }
  return b;
}

inline Json static_baselines_to_json(const StaticGraphBaseline& b) {
  Json j = Json::object();
  j.set("node_count", Json(static_cast<double>(b.node_count)));
  j.set("edge_count", Json(static_cast<double>(b.edge_count)));
  j.set("mean_degree", detail::finite_or_null(b.mean_degree));
  j.set("clustering_coeff", detail::finite_or_null(b.clustering_coeff));
  j.set("density", detail::finite_or_null(b.density));
  j.set("lcc_fraction", detail::finite_or_null(b.lcc_fraction));
  j.set("log_nodes", detail::finite_or_null(b.log_nodes));
  j.set("log_edges", detail::finite_or_null(b.log_edges));
  j.set("effective_radius_m", detail::finite_or_null(b.effective_radius_m));
  Json l1 = Json::object();
  for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
    l1.set(hrg::TypeLattice::family_name(static_cast<hrg::Level1Family>(f)),
           detail::finite_or_null(b.l1_fractions[f]));
  }
  j.set("l1_fractions", std::move(l1));
  return j;
}

// ============================================================================
// 4. Derivation-Trajectory Cascade Holonomy (Bridging syntaxis + klimax::cycles)
// ============================================================================

struct CascadeHolonomyMetrics {
  double derivation_levy_frob = 0.0;
  double derivation_dominant_area = 0.0;
  double derivation_winding_angle = 0.0;
  double derivation_p_circulation = 1.0;
  int derivation_n_loops = 0;
  std::string derivation_verdict = "ReversibleOrNull";
  double layer_hodge_non_conservative_fraction = 0.0;
  double layer_hodge_max_circulation = 0.0;
  double layer_hodge_orthogonality_residual = 0.0;
  int layer_hodge_n_cycles = 0;
  std::vector<std::array<double, 3>> trajectory_3d;
};

inline const char* snowball_verdict_name(cyc::SnowballVerdict v) noexcept {
  switch (v) {
    case cyc::SnowballVerdict::ReversibleOrNull:
      return "ReversibleOrNull";
    case cyc::SnowballVerdict::OscillatoryNoRatchet:
      return "OscillatoryNoRatchet";
    case cyc::SnowballVerdict::TransientAmplifying:
      return "TransientAmplifying";
    case cyc::SnowballVerdict::ConfirmedSnowballRatchet:
      return "ConfirmedSnowballRatchet";
  }
  return "ReversibleOrNull";
}

// Computes two complementary klimax::cycles holonomy signatures on a city's TP-HRG:
// (1) Signed Levy area & oriented winding via detect_trajectory_snowball on the 3D
//     derivation-step resilience trajectory (percolation_pc(t), gmcc_survival(t),
//     algebraic_connectivity_l2(t)) over 16 progressive derivation checkpoints.
// (2) Exact Johnson elementary cycle enumeration & discrete Helmholtz-Hodge
//     decomposition via analyze_cycle_circulation on the 6-family urban layer
//     coupling graph weighted by Ricci-curvature stress asymmetry.
inline CascadeHolonomyMetrics compute_urban_cascade_holonomy(
    const hrg::TypedGraph& g,
    const hrg::TypedHRGResult& induced,
    std::uint64_t seed = 20261202ULL,
    std::size_t mc_trials = 6) {
  CascadeHolonomyMetrics out{};
  const std::size_t n = g.node_count();
  const std::size_t t_steps = induced.derivation.steps.size();
  if (n < 3 || t_steps == 0) return out;

  // (1) Build BFS derivation-order checkpoints for 3D resilience trajectory.
  std::vector<std::size_t> bfs_steps;
  bfs_steps.reserve(t_steps);
  std::vector<std::uint8_t> seen_step(t_steps, 0);
  bfs_steps.push_back(induced.derivation.root_step);
  seen_step[induced.derivation.root_step] = 1;
  for (std::size_t head = 0; head < bfs_steps.size(); ++head) {
    const auto& st = induced.derivation.steps[bfs_steps[head]];
    for (std::size_t cid : st.child_steps) {
      if (cid < t_steps && !seen_step[cid]) {
        seen_step[cid] = 1;
        bfs_steps.push_back(cid);
      }
    }
  }
  for (std::size_t s = 0; s < t_steps; ++s) {
    if (!seen_step[s]) bfs_steps.push_back(s);
  }

  constexpr std::size_t kTrajLen = 16;
  const std::size_t n_eval = std::min<std::size_t>(kTrajLen, bfs_steps.size());
  std::vector<std::array<double, 3>> raw_pts;
  raw_pts.reserve(n_eval);

  const std::size_t trials = std::max<std::size_t>(4, mc_trials);
  std::vector<std::size_t> g2s(n, std::numeric_limits<std::size_t>::max());

  for (std::size_t k = 0; k < n_eval; ++k) {
    const std::size_t end_step =
        (n_eval == 1) ? bfs_steps.size()
                      : std::max<std::size_t>(
                            1, ((k + 1) * bfs_steps.size() + n_eval - 1) / n_eval);
    std::fill(g2s.begin(), g2s.end(), std::numeric_limits<std::size_t>::max());
    hrg::TypedGraph gs{};
    for (std::size_t si = 0; si < end_step && si < bfs_steps.size(); ++si) {
      for (std::size_t u : induced.derivation.steps[bfs_steps[si]].orig_internal_ids) {
        if (u < n && g2s[u] == std::numeric_limits<std::size_t>::max()) {
          g2s[u] = gs.add_node(g.nodes[u].x, g.nodes[u].y, g.nodes[u].type, g.nodes[u].attr);
        }
      }
    }
    for (const auto& e : g.edges) {
      if (g2s[e.u] != std::numeric_limits<std::size_t>::max() &&
          g2s[e.v] != std::numeric_limits<std::size_t>::max()) {
        gs.add_edge(g2s[e.u], g2s[e.v], e.kind, e.weight);
      }
    }
    const double pc = hrg::percolation_thresholds(gs, seed ^ (0x3100ULL + k), trials).bond_pc;
    const double gm_r = hrg::gmcc_survival(gs, 0.20, false, seed ^ (0x3200ULL + k), trials);
    const double gm_t = hrg::gmcc_survival(gs, 0.20, true, seed ^ (0x3300ULL + k), 1);
    const double gm = 0.5 * (gm_r + gm_t);
    const double l2 = hrg::algebraic_connectivity_l2(gs);
    raw_pts.push_back({detail::sanitize_finite(pc, 1.0),
                       detail::sanitize_finite(gm, 0.0),
                       detail::sanitize_finite(l2, 0.0)});
  }

  // Resample linearly onto exact kTrajLen = 16 points if fewer derivation steps existed.
  std::vector<std::vector<double>> X(kTrajLen, std::vector<double>(3, 0.0));
  std::vector<double> D(kTrajLen, 0.0);
  out.trajectory_3d.resize(kTrajLen);
  for (std::size_t t = 0; t < kTrajLen; ++t) {
    if (raw_pts.size() == 1) {
      for (std::size_t j = 0; j < 3; ++j) X[t][j] = raw_pts[0][j];
    } else {
      const double pos = (static_cast<double>(t) * static_cast<double>(raw_pts.size() - 1)) /
                         static_cast<double>(kTrajLen - 1);
      const std::size_t lo = std::min<std::size_t>(
          raw_pts.size() - 1, static_cast<std::size_t>(std::floor(pos)));
      const std::size_t hi = std::min<std::size_t>(raw_pts.size() - 1, lo + 1);
      const double frac = pos - static_cast<double>(lo);
      for (std::size_t j = 0; j < 3; ++j) {
        X[t][j] = (1.0 - frac) * raw_pts[lo][j] + frac * raw_pts[hi][j];
      }
    }
    out.trajectory_3d[t] = {X[t][0], X[t][1], X[t][2]};
    // Composite cumulative fragility proxy D(t) = pc(t) + (1 - gmcc(t)) - 0.5 * l2(t)
    D[t] = X[t][0] + (1.0 - X[t][1]) - 0.5 * X[t][2];
  }

  cyc::TrajectorySnowballConfig scfg{};
  scfg.dt = 1.0;
  scfg.min_loop_length = 4;
  scfg.n_surrogates = 99;
  scfg.seed = seed ^ 0x4C455659ULL;
  const cyc::TrajectorySnowballReport srep = cyc::detect_trajectory_snowball(X, D, scfg);
  if (srep.ok) {
    out.derivation_levy_frob = detail::sanitize_finite(srep.circulation_frobenius, 0.0);
    out.derivation_dominant_area = detail::sanitize_finite(srep.dominant_plane_area, 0.0);
    out.derivation_winding_angle = detail::sanitize_finite(srep.dominant_winding_angle, 0.0);
    out.derivation_p_circulation = detail::sanitize_finite(srep.p_value_circulation, 1.0);
    out.derivation_n_loops = srep.n_loops;
    out.derivation_verdict = snowball_verdict_name(srep.verdict);
  }

  // (2) 6-family urban layer coupling graph -> exact discrete Helmholtz-Hodge circulation.
  constexpr std::size_t kF = hrg::TypeLattice::kLevel1Count;
  std::array<std::array<double, kF>, kF> w_sum{};
  std::array<std::array<std::size_t, kF>, kF> cnt{};
  const auto ricci = hrg::all_forman_ricci(g);

  for (std::size_t ei = 0; ei < g.edge_count(); ++ei) {
    const auto& e = g.edges[ei];
    const std::size_t fu = g.nodes[e.u].type.l1;
    const std::size_t fv = g.nodes[e.v].type.l1;
    if (fu == fv || fu >= kF || fv >= kF) continue;
    // Orient coupling flow from lower-degree/lower-criticality node to higher-degree/criticality node.
    const double su =
        static_cast<double>(g.degree(e.u)) + 2.0 * g.nodes[e.u].attr.lifeline_criticality;
    const double sv =
        static_cast<double>(g.degree(e.v)) + 2.0 * g.nodes[e.v].attr.lifeline_criticality;
    const double stress = std::max(0.05, 1.0 - 0.1 * ricci[ei]);
    if (su <= sv) {
      w_sum[fu][fv] += stress;
      cnt[fu][fv] += 1;
    } else {
      w_sum[fv][fu] += stress;
      cnt[fv][fu] += 1;
    }
  }

  cyc::CycleCirculationConfig ccfg{};
  ccfg.n_vertices = static_cast<int>(kF);
  ccfg.exact_johnson_vertex_limit = 12;
  ccfg.max_cycles = 256;
  for (std::size_t a = 0; a < kF; ++a) {
    for (std::size_t b = a + 1; b < kF; ++b) {
      const double forward = cnt[a][b] > 0 ? (w_sum[a][b] / static_cast<double>(cnt[a][b])) : 0.0;
      const double backward = cnt[b][a] > 0 ? (w_sum[b][a] / static_cast<double>(cnt[b][a])) : 0.0;
      if (cnt[a][b] + cnt[b][a] == 0) continue;
      const double net = forward - backward;
      if (net >= 0.0) {
        ccfg.edges.push_back(cyc::DirectedEdge{static_cast<int>(a), static_cast<int>(b),
                                               std::max(1e-6, forward)});
      } else {
        ccfg.edges.push_back(cyc::DirectedEdge{static_cast<int>(b), static_cast<int>(a),
                                               std::max(1e-6, backward)});
      }
    }
  }

  if (!ccfg.edges.empty()) {
    const cyc::CycleCirculationReport crep = cyc::analyze_cycle_circulation(ccfg);
    if (crep.ok) {
      out.layer_hodge_non_conservative_fraction =
          detail::sanitize_finite(crep.non_conservative_fraction, 0.0);
      out.layer_hodge_max_circulation = detail::sanitize_finite(crep.max_circulation, 0.0);
      out.layer_hodge_orthogonality_residual =
          detail::sanitize_finite(crep.orthogonality_residual, 0.0);
      out.layer_hodge_n_cycles = static_cast<int>(crep.cycles.size());
    }
  }

  return out;
}

inline Json holonomy_to_json(const CascadeHolonomyMetrics& h) {
  Json j = Json::object();
  j.set("derivation_levy_frob", detail::finite_or_null(h.derivation_levy_frob));
  j.set("derivation_dominant_area", detail::finite_or_null(h.derivation_dominant_area));
  j.set("derivation_winding_angle", detail::finite_or_null(h.derivation_winding_angle));
  j.set("derivation_p_circulation", detail::finite_or_null(h.derivation_p_circulation));
  j.set("derivation_n_loops", Json(static_cast<double>(h.derivation_n_loops)));
  j.set("derivation_verdict", Json(h.derivation_verdict));
  j.set("layer_hodge_non_conservative_fraction",
        detail::finite_or_null(h.layer_hodge_non_conservative_fraction));
  j.set("layer_hodge_max_circulation", detail::finite_or_null(h.layer_hodge_max_circulation));
  j.set("layer_hodge_orthogonality_residual",
        detail::finite_or_null(h.layer_hodge_orthogonality_residual));
  j.set("layer_hodge_n_cycles", Json(static_cast<double>(h.layer_hodge_n_cycles)));
  return j;
}

// ============================================================================
// 5. Multi-Resolution Urban Grammar Induction (Levels 1, 2, 3)
// ============================================================================

struct MultiResolutionOptions {
  std::size_t max_leaf_size = 5;
  std::uint64_t seed = 20261202ULL;
  std::size_t mc_trials = 12;
  std::size_t max_trajectory_stages = 8;
  bool compute_null_kl = true;
  bool verify_replay = true;
  double effective_radius_m = 600.0;
};

struct CityMultiResolutionAnalysis {
  std::string city_id;
  std::array<hrg::TypedHRGResult, 3> levels{};
  std::array<hrg::DerivationFeatureVector, 3> features{};
  std::array<bool, 3> lossless_replay_ok{false, false, false};
  CascadeHolonomyMetrics holonomy{};
  StaticGraphBaseline baselines{};
};

inline CityMultiResolutionAnalysis analyze_city_multiresolution(
    const hrg::TypedGraph& g,
    const std::string& city_id = "",
    const MultiResolutionOptions& opt = {}) {
  CityMultiResolutionAnalysis out{};
  out.city_id = city_id;
  out.baselines = compute_static_baselines(g, opt.effective_radius_m);

  for (int lvl = 1; lvl <= 3; ++lvl) {
    const std::size_t idx = static_cast<std::size_t>(lvl - 1);
    hrg::InductionOptions iopt{};
    iopt.level = lvl;
    iopt.max_leaf_size = opt.max_leaf_size;
    out.levels[idx] = hrg::induce_typed_hrg(g, iopt);

    if (opt.verify_replay) {
      const hrg::TypedGraph rep = hrg::replay_derivation(out.levels[idx]);
      out.lossless_replay_ok[idx] = rep.equals_typed(g, lvl);
    }

    hrg::FeatureOptions fopt{};
    fopt.seed = opt.seed ^ (0x1010101ULL * static_cast<std::uint64_t>(lvl));
    fopt.mc_trials = opt.mc_trials;
    fopt.max_trajectory_stages = opt.max_trajectory_stages;
    fopt.compute_null_kl = opt.compute_null_kl;
    out.features[idx] = hrg::extract_derivation_features(g, out.levels[idx], fopt);
  }

  out.holonomy = compute_urban_cascade_holonomy(
      g, out.levels[0], opt.seed ^ 0x55AA55AAULL, std::max<std::size_t>(4, opt.mc_trials / 2));
  return out;
}

inline Json derivation_features_to_json(const hrg::DerivationFeatureVector& fv) {
  Json j = Json::object();
  for (const auto& [name, val] : fv.named_features()) {
    j.set(name, detail::finite_or_null(val));
  }
  return j;
}

inline Json hrg_summary_to_json(const hrg::TypedHRGResult& res,
                                bool replay_verified,
                                bool include_rules = false) {
  Json j = Json::object();
  j.set("level", Json(static_cast<double>(res.grammar.level)));
  j.set("axiom_nonterminal", Json(static_cast<double>(res.grammar.axiom_nonterminal)));
  j.set("source_node_count", Json(static_cast<double>(res.grammar.source_node_count)));
  j.set("source_edge_count", Json(static_cast<double>(res.grammar.source_edge_count)));
  j.set("type_vocab_size", Json(static_cast<double>(res.grammar.type_vocab_size)));
  j.set("num_nonterminals", Json(static_cast<double>(res.grammar.nonterminals.size())));
  j.set("num_rules", Json(static_cast<double>(res.grammar.rules.size())));
  j.set("num_derivation_steps", Json(static_cast<double>(res.derivation.steps.size())));
  j.set("inter_cluster_edges", Json(static_cast<double>(res.inter_cluster_edges)));
  j.set("positive_ricci_inter_cluster_edges",
        Json(static_cast<double>(res.positive_ricci_inter_cluster_edges)));
  j.set("lossless_replay_verified", Json(replay_verified));

  if (include_rules) {
    Json rarr = Json::array();
    for (const auto& r : res.grammar.rules) {
      Json rj = Json::object();
      rj.set("id", Json(static_cast<double>(r.id)));
      rj.set("lhs_nonterminal", Json(static_cast<double>(r.lhs_nonterminal)));
      rj.set("boundary_rank", Json(static_cast<double>(r.boundary_rank)));
      rj.set("internal_node_count", Json(static_cast<double>(r.internal_nodes.size())));
      rj.set("terminal_edge_count", Json(static_cast<double>(r.terminal_edges.size())));
      rj.set("child_hyperedge_count", Json(static_cast<double>(r.child_hyperedges.size())));
      rj.set("count", Json(static_cast<double>(r.count)));
      rj.set("probability", detail::finite_or_null(r.probability));
      rj.set("rule_mdl_bits", detail::finite_or_null(r.rule_mdl_bits));
      rj.set("has_cross_type_triad", Json(r.has_cross_type_triad));
      rj.set("has_positive_ricci_bridge", Json(r.has_positive_ricci_bridge));
      rj.set("is_dendritic_cut_rule", Json(r.is_dendritic_cut_rule));
      rj.set("has_lifeline_redundancy", Json(r.has_lifeline_redundancy));
      rarr.push(std::move(rj));
    }
    j.set("rules", std::move(rarr));
  }
  return j;
}

// Canonical 39-feature vector layout combining Static Baselines (family 0),
// 32 TP-HRG Derivation Features (families 1..5), and 2 Cascade Holonomy features (family 5).
inline std::vector<std::string> canonical_city_feature_names() {
  std::vector<std::string> names = {
      "static_node_count",
      "static_edge_count",
      "static_mean_degree",
      "static_clustering_coeff",
      "static_density"
  };
  hrg::DerivationFeatureVector dummy{};
  for (const auto& [nm, val] : dummy.named_features()) {
    (void)val;
    names.emplace_back(nm);
  }
  names.emplace_back("holonomy_derivation_levy_frob");
  names.emplace_back("holonomy_layer_hodge_noncons");
  return names;
}

inline std::vector<int> canonical_city_feature_families() {
  // 0 = Static Baselines, 1..5 = Five Grammar Families.
  std::vector<int> fam;
  fam.reserve(kTotalCityFeatureCount);
  for (std::size_t i = 0; i < 5; ++i) fam.push_back(0);  // Static baselines
  for (std::size_t i = 0; i < 7; ++i) fam.push_back(1);  // Family 1 (0..6)
  for (std::size_t i = 0; i < 6; ++i) fam.push_back(2);  // Family 2 (7..12)
  for (std::size_t i = 0; i < 6; ++i) fam.push_back(3);  // Family 3 (13..18)
  for (std::size_t i = 0; i < 4; ++i) fam.push_back(4);  // Family 4 (19..22)
  for (std::size_t i = 0; i < 9; ++i) fam.push_back(5);  // Family 5 (23..31)
  fam.push_back(5);                                      // Holonomy Levy Frob
  fam.push_back(5);                                      // Holonomy Layer Hodge
  return fam;
}

inline std::vector<double> extract_canonical_feature_row(const CityMultiResolutionAnalysis& a,
                                                         int grammar_level = 1) {
  const std::size_t lidx = static_cast<std::size_t>(std::clamp(grammar_level, 1, 3) - 1);
  std::vector<double> row;
  row.reserve(kTotalCityFeatureCount);
  row.push_back(static_cast<double>(a.baselines.node_count));
  row.push_back(static_cast<double>(a.baselines.edge_count));
  row.push_back(a.baselines.mean_degree);
  row.push_back(a.baselines.clustering_coeff);
  row.push_back(a.baselines.density);
  for (const auto& [nm, val] : a.features[lidx].named_features()) {
    (void)nm;
    row.push_back(detail::sanitize_finite(val, 0.0));
  }
  row.push_back(detail::sanitize_finite(a.holonomy.derivation_levy_frob, 0.0));
  row.push_back(detail::sanitize_finite(a.holonomy.layer_hodge_non_conservative_fraction, 0.0));
  return row;
}

// ============================================================================
// 6. Cross-City Prequential Transfer Matrix (Bit-Exact Parallel)
// ============================================================================

struct PrequentialMatrixReport {
  std::vector<std::string> city_ids;
  // matrix[i][j] = bits/node to parse city j using city i's grammar.
  std::vector<std::vector<double>> matrix;
  std::vector<double> self_codelength;
  std::vector<double> mean_off_diag_codelength;
  std::vector<double> mean_from_high_res;
  std::vector<double> mean_from_fragile;
  // Leave-one-city-out differential: L(Fragile \ {j} -> j) - L(HighRes \ {j} -> j).
  std::vector<double> delta_l_preq_loco;
};

// Strictly leak-free fold helper: computes delta_l_preq[j] using ONLY source cities i
// marked in_train[i] == true (and i != j).
inline std::vector<double> compute_fold_prequential_differential(
    const std::vector<std::vector<double>>& matrix,
    const std::vector<int>& tier_labels,
    const std::vector<std::uint8_t>& in_train) {
  const std::size_t M = matrix.size();
  std::vector<double> diff(M, 0.0);
  if (M == 0 || tier_labels.size() != M || in_train.size() != M) return diff;

  for (std::size_t j = 0; j < M; ++j) {
    double sum_hr = 0.0;
    std::size_t cnt_hr = 0;
    double sum_fr = 0.0;
    std::size_t cnt_fr = 0;
    for (std::size_t i = 0; i < M; ++i) {
      if (i == j || !in_train[i]) continue;
      if (j >= matrix[i].size()) continue;
      if (tier_labels[i] == 2) {
        sum_hr += matrix[i][j];
        ++cnt_hr;
      } else if (tier_labels[i] == 0) {
        sum_fr += matrix[i][j];
        ++cnt_fr;
      }
    }
    if (cnt_hr > 0 && cnt_fr > 0) {
      diff[j] = (sum_fr / static_cast<double>(cnt_fr)) - (sum_hr / static_cast<double>(cnt_hr));
    }
  }
  return diff;
}

inline PrequentialMatrixReport compute_cohort_prequential_matrix(
    const std::vector<hrg::TypedHRGResult>& cities,
    const std::vector<std::string>& city_ids,
    const std::vector<int>& tier_labels,
    double laplace_alpha = 0.5) {
  const std::size_t M = cities.size();
  PrequentialMatrixReport rep{};
  rep.city_ids = city_ids;
  rep.matrix.assign(M, std::vector<double>(M, 0.0));
  rep.self_codelength.assign(M, 0.0);
  rep.mean_off_diag_codelength.assign(M, 0.0);
  rep.mean_from_high_res.assign(M, 0.0);
  rep.mean_from_fragile.assign(M, 0.0);
  rep.delta_l_preq_loco.assign(M, 0.0);
  if (M == 0) return rep;

  // Deterministic slot-indexed flat buffer guarantees 100% bit-identical OpenMP output.
  std::vector<double> flat(M * M, 0.0);
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (std::ptrdiff_t idx = 0; idx < static_cast<std::ptrdiff_t>(M * M); ++idx) {
    const std::size_t i = static_cast<std::size_t>(idx) / M;
    const std::size_t j = static_cast<std::size_t>(idx) % M;
    flat[static_cast<std::size_t>(idx)] =
        hrg::prequential_codelength(cities[i].grammar, cities[j], laplace_alpha);
  }

  for (std::size_t i = 0; i < M; ++i) {
    for (std::size_t j = 0; j < M; ++j) {
      rep.matrix[i][j] = flat[i * M + j];
    }
    rep.self_codelength[i] = rep.matrix[i][i];
  }

  for (std::size_t j = 0; j < M; ++j) {
    double sum_off = 0.0;
    std::size_t cnt_off = 0;
    double sum_hr = 0.0;
    std::size_t cnt_hr = 0;
    double sum_fr = 0.0;
    std::size_t cnt_fr = 0;
    for (std::size_t i = 0; i < M; ++i) {
      if (i == j) continue;
      sum_off += rep.matrix[i][j];
      ++cnt_off;
      if (i < tier_labels.size()) {
        if (tier_labels[i] == 2) {
          sum_hr += rep.matrix[i][j];
          ++cnt_hr;
        } else if (tier_labels[i] == 0) {
          sum_fr += rep.matrix[i][j];
          ++cnt_fr;
        }
      }
    }
    rep.mean_off_diag_codelength[j] =
        cnt_off > 0 ? sum_off / static_cast<double>(cnt_off) : rep.self_codelength[j];
    rep.mean_from_high_res[j] = cnt_hr > 0 ? sum_hr / static_cast<double>(cnt_hr) : 0.0;
    rep.mean_from_fragile[j] = cnt_fr > 0 ? sum_fr / static_cast<double>(cnt_fr) : 0.0;
    rep.delta_l_preq_loco[j] =
        (cnt_hr > 0 && cnt_fr > 0) ? (rep.mean_from_fragile[j] - rep.mean_from_high_res[j]) : 0.0;
  }

  return rep;
}

inline Json prequential_report_to_json(const PrequentialMatrixReport& r) {
  Json j = Json::object();
  j.set("city_ids", Json(r.city_ids));
  Json mat = Json::array();
  for (const auto& row : r.matrix) {
    Json rj = Json::array();
    for (double v : row) rj.push(detail::finite_or_null(v));
    mat.push(std::move(rj));
  }
  j.set("matrix_bits_per_node", std::move(mat));
  j.set("self_codelength", Json(r.self_codelength));
  j.set("mean_off_diag_codelength", Json(r.mean_off_diag_codelength));
  j.set("mean_from_high_res", Json(r.mean_from_high_res));
  j.set("mean_from_fragile", Json(r.mean_from_fragile));
  j.set("delta_l_preq_loco", Json(r.delta_l_preq_loco));
  return j;
}

// ============================================================================
// 7. Partial-Order Dominance Prediction, Feature Informativeness,
//    Exact 5-Family Coalition Shapley Attribution & 3-Tier Classification
// ============================================================================

struct PairwiseScoreMetrics {
  double c_index_signed = 0.5;
  double c_index_abs = 0.5;
  int direction = 1;
  double kendall_tau = 0.0;
  std::size_t n_pairs = 0;
  std::size_t n_concordant = 0;
  std::size_t n_discordant = 0;
  std::size_t n_tied = 0;
};

namespace stats {

inline PairwiseScoreMetrics evaluate_pairwise_scores(
    const std::vector<double>& scores,
    const std::vector<std::pair<std::size_t, std::size_t>>& pairs) noexcept {
  PairwiseScoreMetrics m{};
  m.n_pairs = pairs.size();
  if (pairs.empty()) return m;
  for (const auto& [a, b] : pairs) {
    if (a >= scores.size() || b >= scores.size()) continue;
    const double d = scores[a] - scores[b];
    if (d > 1e-12) ++m.n_concordant;
    else if (d < -1e-12) ++m.n_discordant;
    else ++m.n_tied;
  }
  const std::size_t valid = m.n_concordant + m.n_discordant + m.n_tied;
  m.n_pairs = valid;
  if (valid == 0) return m;
  m.c_index_signed =
      (static_cast<double>(m.n_concordant) + 0.5 * static_cast<double>(m.n_tied)) /
      static_cast<double>(valid);
  m.kendall_tau =
      (static_cast<double>(m.n_concordant) - static_cast<double>(m.n_discordant)) /
      static_cast<double>(valid);
  if (m.c_index_signed >= 0.5) {
    m.c_index_abs = m.c_index_signed;
    m.direction = 1;
  } else {
    m.c_index_abs = 1.0 - m.c_index_signed;
    m.direction = -1;
  }
  return m;
}

inline PairwiseScoreMetrics evaluate_pair_margins(const std::vector<double>& margins) noexcept {
  PairwiseScoreMetrics m{};
  m.n_pairs = margins.size();
  if (margins.empty()) return m;
  for (double d : margins) {
    if (d > 1e-12) ++m.n_concordant;
    else if (d < -1e-12) ++m.n_discordant;
    else ++m.n_tied;
  }
  m.c_index_signed =
      (static_cast<double>(m.n_concordant) + 0.5 * static_cast<double>(m.n_tied)) /
      static_cast<double>(m.n_pairs);
  m.kendall_tau =
      (static_cast<double>(m.n_concordant) - static_cast<double>(m.n_discordant)) /
      static_cast<double>(m.n_pairs);
  if (m.c_index_signed >= 0.5) {
    m.c_index_abs = m.c_index_signed;
    m.direction = 1;
  } else {
    m.c_index_abs = 1.0 - m.c_index_signed;
    m.direction = -1;
  }
  return m;
}

// Benjamini-Hochberg (1995) step-up FDR q-values.
inline std::vector<double> benjamini_hochberg_fdr(const std::vector<double>& pvals) {
  const std::size_t m = pvals.size();
  std::vector<double> q(m, 1.0);
  if (m == 0) return q;
  std::vector<std::size_t> order(m);
  std::iota(order.begin(), order.end(), static_cast<std::size_t>(0));
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    if (pvals[a] != pvals[b]) return pvals[a] < pvals[b];
    return a < b;
  });
  double running_min = 1.0;
  for (std::size_t rev = m; rev > 0; --rev) {
    const std::size_t rank = rev;
    const std::size_t idx = order[rank - 1];
    const double raw_q =
        std::min(1.0, pvals[idx] * static_cast<double>(m) / static_cast<double>(rank));
    running_min = std::min(running_min, raw_q);
    q[idx] = std::clamp(running_min, 0.0, 1.0);
  }
  return q;
}

// Quantile-binned discrete vector over oriented pair differences of length 2*|P|.
inline std::vector<std::size_t> quantile_bin_vector(const std::vector<double>& vals,
                                                    std::size_t n_bins,
                                                    std::size_t& actual_bins) {
  const std::size_t n = vals.size();
  std::vector<std::size_t> bins(n, 0);
  actual_bins = 1;
  if (n == 0 || n_bins <= 1) return bins;

  std::vector<double> sorted = vals;
  std::sort(sorted.begin(), sorted.end());
  if (sorted.back() - sorted.front() <= 1e-15) {
    actual_bins = 1;
    return bins;
  }

  std::vector<double> cuts;
  cuts.reserve(n_bins - 1);
  for (std::size_t b = 1; b < n_bins; ++b) {
    const std::size_t pos = std::min<std::size_t>(n - 1, (b * n) / n_bins);
    const double v = sorted[pos];
    if (cuts.empty() || v > cuts.back() + 1e-15) cuts.push_back(v);
  }
  if (cuts.empty()) {
    actual_bins = 1;
    return bins;
  }
  actual_bins = cuts.size() + 1;
  for (std::size_t i = 0; i < n; ++i) {
    const auto it = std::upper_bound(cuts.begin(), cuts.end(), vals[i]);
    bins[i] = static_cast<std::size_t>(it - cuts.begin());
  }
  return bins;
}

// Discrete Mutual Information (bits) with Miller-Madow finite-sample bias correction.
inline double miller_madow_mi_bits(const std::vector<std::size_t>& bx,
                                   std::size_t nx,
                                   const std::vector<std::size_t>& by,
                                   std::size_t ny) noexcept {
  const std::size_t n = std::min(bx.size(), by.size());
  if (n == 0 || nx <= 1 || ny <= 1) return 0.0;
  std::vector<std::size_t> cx(nx, 0);
  std::vector<std::size_t> cy(ny, 0);
  std::vector<std::size_t> cxy(nx * ny, 0);
  for (std::size_t i = 0; i < n; ++i) {
    const std::size_t x = bx[i] < nx ? bx[i] : 0;
    const std::size_t y = by[i] < ny ? by[i] : 0;
    ++cx[x];
    ++cy[y];
    ++cxy[x * ny + y];
  }
  const double dn = static_cast<double>(n);
  double mi = 0.0;
  std::size_t non_empty_x = 0;
  std::size_t non_empty_y = 0;
  for (std::size_t x = 0; x < nx; ++x) {
    if (cx[x] > 0) ++non_empty_x;
  }
  for (std::size_t y = 0; y < ny; ++y) {
    if (cy[y] > 0) ++non_empty_y;
  }
  if (non_empty_x <= 1 || non_empty_y <= 1) return 0.0;
  for (std::size_t x = 0; x < nx; ++x) {
    if (cx[x] == 0) continue;
    const double px = static_cast<double>(cx[x]) / dn;
    for (std::size_t y = 0; y < ny; ++y) {
      const std::size_t c = cxy[x * ny + y];
      if (c == 0) continue;
      const double py = static_cast<double>(cy[y]) / dn;
      const double pxy = static_cast<double>(c) / dn;
      mi += pxy * std::log2(pxy / (px * py));
    }
  }
  // Miller-Madow (1955) bias correction: (|X+|-1)(|Y+|-1) / (2 * N * ln 2).
  const double bias =
      static_cast<double>((non_empty_x - 1) * (non_empty_y - 1)) /
      (2.0 * dn * 0.69314718055994530942);
  return std::max(0.0, mi - bias);
}

// Residualize target vector y linearly on design matrix Z (with intercept column + small ridge).
inline std::vector<double> residualize_on_confounds(
    const std::vector<double>& y,
    const std::vector<std::array<double, 3>>& confounds) {
  const std::size_t n = y.size();
  if (n < 3 || confounds.size() != n) return y;

  // Build standardized design matrix [1, z0, z1, z2] keeping only non-constant confound columns.
  std::vector<std::vector<double>> cols;
  cols.push_back(std::vector<double>(n, 1.0));
  for (std::size_t c = 0; c < 3; ++c) {
    std::vector<double> col(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) col[i] = confounds[i][c];
    const auto [mu, sd] = detail::mean_and_sd(col);
    if (sd > 1e-12) {
      for (double& v : col) v = (v - mu) / sd;
      cols.push_back(std::move(col));
    }
  }
  const std::size_t p = cols.size();
  std::vector<std::vector<double>> ztz(p, std::vector<double>(p, 0.0));
  std::vector<double> zty(p, 0.0);
  for (std::size_t a = 0; a < p; ++a) {
    double sy = 0.0;
    for (std::size_t i = 0; i < n; ++i) sy += cols[a][i] * y[i];
    zty[a] = sy;
    for (std::size_t b = a; b < p; ++b) {
      double s = 0.0;
      for (std::size_t i = 0; i < n; ++i) s += cols[a][i] * cols[b][i];
      ztz[a][b] = ztz[b][a] = s;
    }
  }

  std::vector<double> beta;
  if (!detail::solve_linear_system(ztz, zty, beta)) {
    for (std::size_t a = 1; a < p; ++a) ztz[a][a] += 1e-10;
    if (!detail::solve_linear_system(ztz, zty, beta)) return y;
  }

  double y_scale = 0.0;
  for (double v : y) y_scale = std::max(y_scale, std::fabs(v));
  const double zero_tol = 1e-10 * std::max(1.0, y_scale);

  std::vector<double> resid(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    double pred = 0.0;
    for (std::size_t a = 0; a < p; ++a) pred += beta[a] * cols[a][i];
    const double r = y[i] - pred;
    resid[i] = (std::fabs(r) <= zero_tol) ? 0.0 : r;
  }
  return resid;
}

inline double pearson_corr(const std::vector<double>& a, const std::vector<double>& b) noexcept {
  const std::size_t n = std::min(a.size(), b.size());
  if (n < 2) return 0.0;
  double ma = 0.0, mb = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    ma += a[i];
    mb += b[i];
  }
  ma /= static_cast<double>(n);
  mb /= static_cast<double>(n);
  double sxx = 0.0, syy = 0.0, sxy = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double dx = a[i] - ma;
    const double dy = b[i] - mb;
    sxx += dx * dx;
    syy += dy * dy;
    sxy += dx * dy;
  }
  if (sxx <= 1e-18 || syy <= 1e-18) return 0.0;
  return std::clamp(sxy / std::sqrt(sxx * syy), -1.0, 1.0);
}

inline double sigmoid_safe(double z) noexcept {
  if (z >= 0.0) {
    const double ez = std::exp(-std::min(z, 60.0));
    return 1.0 / (1.0 + ez);
  }
  const double ez = std::exp(std::max(z, -60.0));
  return ez / (1.0 + ez);
}

inline double softplus_neg(double z) noexcept {
  // log(1 + exp(-z)) stably
  if (z >= 35.0) return std::exp(-z);
  if (z <= -35.0) return -z;
  return std::log1p(std::exp(-z));
}

// Exact convex L2-Regularized Pairwise Bradley-Terry / RankNet logistic ranker
// solved via damped Newton-Raphson with Armijo line search.
inline std::vector<double> fit_pairwise_ranker(
    const std::vector<std::vector<double>>& X_std,
    const std::vector<std::pair<std::size_t, std::size_t>>& train_pairs,
    double l2_lambda = 1.0) {
  if (X_std.empty() || X_std[0].empty() || train_pairs.empty()) return {};
  const std::size_t d = X_std[0].size();
  const double lam = std::max(1e-4, detail::sanitize_finite(l2_lambda, 1.0));
  const double inv_p = 1.0 / static_cast<double>(train_pairs.size());

  std::vector<double> w(d, 0.0);

  auto eval_loss = [&](const std::vector<double>& wt) -> double {
    double loss = 0.0;
    for (const auto& [a, b] : train_pairs) {
      double z = 0.0;
      for (std::size_t j = 0; j < d; ++j) z += wt[j] * (X_std[a][j] - X_std[b][j]);
      loss += softplus_neg(z);
    }
    loss *= inv_p;
    double pen = 0.0;
    for (double v : wt) pen += v * v;
    return loss + 0.5 * lam * pen;
  };

  std::vector<double> g(d, 0.0);
  std::vector<std::vector<double>> H(d, std::vector<double>(d, 0.0));
  std::vector<double> diff(d, 0.0);

  for (int iter = 0; iter < 30; ++iter) {
    std::fill(g.begin(), g.end(), 0.0);
    for (std::size_t i = 0; i < d; ++i) {
      std::fill(H[i].begin(), H[i].end(), 0.0);
      H[i][i] = lam;
      g[i] = lam * w[i];
    }

    for (const auto& [a, b] : train_pairs) {
      double z = 0.0;
      for (std::size_t j = 0; j < d; ++j) {
        diff[j] = X_std[a][j] - X_std[b][j];
        z += w[j] * diff[j];
      }
      const double p = sigmoid_safe(z);
      const double err = (p - 1.0) * inv_p;
      const double wt = std::max(1e-9, p * (1.0 - p)) * inv_p;
      for (std::size_t i = 0; i < d; ++i) {
        g[i] += err * diff[i];
        const double wi = wt * diff[i];
        for (std::size_t j = i; j < d; ++j) {
          H[i][j] += wi * diff[j];
        }
      }
    }
    for (std::size_t i = 0; i < d; ++i) {
      for (std::size_t j = i + 1; j < d; ++j) H[j][i] = H[i][j];
    }

    double gmax = 0.0;
    for (double gi : g) gmax = std::max(gmax, std::fabs(gi));
    if (gmax < 1e-10) break;

    std::vector<double> neg_g(d, 0.0);
    for (std::size_t i = 0; i < d; ++i) neg_g[i] = -g[i];
    std::vector<double> step;
    if (!detail::solve_linear_system(H, neg_g, step)) break;

    double dir_deriv = 0.0;
    for (std::size_t i = 0; i < d; ++i) dir_deriv += g[i] * step[i];
    if (dir_deriv >= 0.0) break;

    const double f0 = eval_loss(w);
    double alpha = 1.0;
    std::vector<double> w_new(d, 0.0);
    for (int ls = 0; ls < 12; ++ls) {
      for (std::size_t i = 0; i < d; ++i) w_new[i] = w[i] + alpha * step[i];
      if (eval_loss(w_new) <= f0 + 1e-4 * alpha * dir_deriv) {
        w = std::move(w_new);
        break;
      }
      alpha *= 0.5;
    }
    if (alpha * gmax < 1e-11) break;
  }

  return w;
}

// Regularized 3-class Multinomial Logistic (Softmax) Classifier via damped Newton.
// Classes are {0, 1, 2}; class 0 is fixed as reference logit = 0, so parameters are
// theta in R^{2*(d+1)}: [b1, w1_0..w1_{d-1}, b2, w2_0..w2_{d-1}].
struct Softmax3Model {
  std::size_t d = 0;
  std::array<double, 3> bias{0.0, 0.0, 0.0};
  std::array<std::vector<double>, 3> weights;
  std::array<double, 3> prior{1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0};

  std::array<double, 3> predict_proba(const std::vector<double>& x) const noexcept {
    std::array<double, 3> logits = bias;
    for (std::size_t c = 0; c < 3; ++c) {
      for (std::size_t j = 0; j < std::min(d, weights[c].size()); ++j) {
        logits[c] += weights[c][j] * x[j];
      }
    }
    const double mx = std::max({logits[0], logits[1], logits[2]});
    std::array<double, 3> ex{};
    double s = 0.0;
    for (std::size_t c = 0; c < 3; ++c) {
      ex[c] = std::exp(std::clamp(logits[c] - mx, -60.0, 0.0));
      s += ex[c];
    }
    if (s <= 0.0) return prior;
    for (std::size_t c = 0; c < 3; ++c) ex[c] /= s;
    return ex;
  }
};

inline Softmax3Model fit_softmax3(const std::vector<std::vector<double>>& X_std,
                                  const std::vector<int>& y,
                                  const std::vector<std::size_t>& train_idx,
                                  double l2_lambda = 1.0) {
  Softmax3Model model{};
  if (train_idx.empty() || X_std.empty()) return model;
  const std::size_t d = X_std[0].size();
  model.d = d;
  for (std::size_t c = 0; c < 3; ++c) model.weights[c].assign(d, 0.0);

  std::array<std::size_t, 3> cnt{0, 0, 0};
  for (std::size_t idx : train_idx) {
    if (idx < y.size() && y[idx] >= 0 && y[idx] < 3) ++cnt[static_cast<std::size_t>(y[idx])];
  }
  const std::size_t n = cnt[0] + cnt[1] + cnt[2];
  if (n == 0) return model;
  for (std::size_t c = 0; c < 3; ++c) {
    model.prior[c] = (static_cast<double>(cnt[c]) + 1e-3) / (static_cast<double>(n) + 3e-3);
  }
  if (d == 0) {
    for (std::size_t c = 0; c < 3; ++c) model.bias[c] = std::log(model.prior[c]);
    return model;
  }

  const std::size_t p_per = d + 1;
  const std::size_t P = 3 * p_per;
  // Symmetric L2 ridge penalty scaled by 1/N (consistent with sum_i loss_i + 0.5*lam*||W||_F^2).
  const double inv_n = 1.0 / static_cast<double>(n);
  const double lam = std::max(1e-4, detail::sanitize_finite(l2_lambda, 1.0)) * inv_n;
  const double bias_reg = 1e-4 * inv_n;

  std::vector<double> theta(P, 0.0);

  auto eval_probs = [&](const std::vector<double>& th, const std::vector<double>& x) {
    std::array<double, 3> lg{th[0], th[p_per], th[2 * p_per]};
    for (std::size_t c = 0; c < 3; ++c) {
      const std::size_t off = c * p_per + 1;
      for (std::size_t j = 0; j < d; ++j) lg[c] += th[off + j] * x[j];
    }
    const double mx = std::max({lg[0], lg[1], lg[2]});
    std::array<double, 3> ex{};
    double s = 0.0;
    for (std::size_t c = 0; c < 3; ++c) {
      ex[c] = std::exp(std::clamp(lg[c] - mx, -60.0, 0.0));
      s += ex[c];
    }
    return std::array<double, 3>{ex[0] / s, ex[1] / s, ex[2] / s};
  };

  auto eval_loss = [&](const std::vector<double>& th) -> double {
    double loss = 0.0;
    for (std::size_t idx : train_idx) {
      if (idx >= y.size() || y[idx] < 0 || y[idx] >= 3) continue;
      const auto pr = eval_probs(th, X_std[idx]);
      loss -= std::log(std::max(1e-15, pr[static_cast<std::size_t>(y[idx])]));
    }
    loss *= inv_n;
    double pen = 0.0;
    for (std::size_t c = 0; c < 3; ++c) {
      const double b = th[c * p_per];
      pen += bias_reg * b * b;
      for (std::size_t j = 0; j < d; ++j) {
        const double v = th[c * p_per + 1 + j];
        pen += lam * v * v;
      }
    }
    return loss + 0.5 * pen;
  };

  std::vector<double> feat(p_per, 1.0);
  std::vector<double> g(P, 0.0);
  std::vector<std::vector<double>> H(P, std::vector<double>(P, 0.0));

  for (int iter = 0; iter < 30; ++iter) {
    std::fill(g.begin(), g.end(), 0.0);
    for (std::size_t i = 0; i < P; ++i) std::fill(H[i].begin(), H[i].end(), 0.0);
    for (std::size_t c = 0; c < 3; ++c) {
      H[c * p_per][c * p_per] = bias_reg;
      g[c * p_per] = bias_reg * theta[c * p_per];
      for (std::size_t j = 0; j < d; ++j) {
        const std::size_t k = c * p_per + 1 + j;
        H[k][k] = lam;
        g[k] = lam * theta[k];
      }
    }

    for (std::size_t idx : train_idx) {
      if (idx >= y.size() || y[idx] < 0 || y[idx] >= 3) continue;
      feat[0] = 1.0;
      for (std::size_t j = 0; j < d; ++j) feat[1 + j] = X_std[idx][j];
      const auto pr = eval_probs(theta, X_std[idx]);

      for (std::size_t c = 0; c < 3; ++c) {
        const double yc = (y[idx] == static_cast<int>(c)) ? 1.0 : 0.0;
        const double rc = (pr[c] - yc) * inv_n;
        const std::size_t off_c = c * p_per;
        for (std::size_t a = 0; a < p_per; ++a) g[off_c + a] += rc * feat[a];
        for (std::size_t c2 = c; c2 < 3; ++c2) {
          const double wcc =
              ((c == c2) ? std::max(1e-9, pr[c] * (1.0 - pr[c])) : (-pr[c] * pr[c2])) * inv_n;
          const std::size_t off_c2 = c2 * p_per;
          if (c == c2) {
            for (std::size_t a = 0; a < p_per; ++a) {
              for (std::size_t b = a; b < p_per; ++b) {
                H[off_c + a][off_c + b] += wcc * feat[a] * feat[b];
              }
            }
          } else {
            for (std::size_t a = 0; a < p_per; ++a) {
              for (std::size_t b = 0; b < p_per; ++b) {
                H[off_c + a][off_c2 + b] += wcc * feat[a] * feat[b];
              }
            }
          }
        }
      }
    }
    for (std::size_t i = 0; i < P; ++i) {
      for (std::size_t j = i + 1; j < P; ++j) H[j][i] = H[i][j];
    }

    double gmax = 0.0;
    for (double gi : g) gmax = std::max(gmax, std::fabs(gi));
    if (gmax < 1e-8) break;

    std::vector<double> neg_g(P, 0.0);
    for (std::size_t i = 0; i < P; ++i) neg_g[i] = -g[i];
    std::vector<double> step;
    if (!detail::solve_linear_system(H, neg_g, step)) break;

    double dd = 0.0;
    for (std::size_t i = 0; i < P; ++i) dd += g[i] * step[i];
    if (dd >= 0.0) break;

    const double f0 = eval_loss(theta);
    double alpha = 1.0;
    std::vector<double> th_new(P, 0.0);
    for (int ls = 0; ls < 12; ++ls) {
      for (std::size_t i = 0; i < P; ++i) th_new[i] = theta[i] + alpha * step[i];
      if (eval_loss(th_new) <= f0 + 1e-4 * alpha * dd) {
        theta = std::move(th_new);
        break;
      }
      alpha *= 0.5;
    }
  }

  for (std::size_t c = 0; c < 3; ++c) {
    model.bias[c] = theta[c * p_per];
    for (std::size_t j = 0; j < d; ++j) {
      model.weights[c][j] = theta[c * p_per + 1 + j];
    }
  }
  return model;
}

}  // namespace stats

// == Data Structures for Partial-Order Evaluation ==

struct SingleFeatureDiagnostic {
  std::size_t index = 0;
  std::string name;
  int family = 0;
  PairwiseScoreMetrics strict{};
  double strict_perm_p = 1.0;
  double strict_fdr_q = 1.0;
  PairwiseScoreMetrics majority{};
  double majority_perm_p = 1.0;
  double majority_fdr_q = 1.0;
  double pairwise_mi_bits = 0.0;
  PairwiseScoreMetrics partial_strict{};
  double partial_strict_perm_p = 1.0;
  double partial_strict_fdr_q = 1.0;
  double partial_corr_net_dominance = 0.0;
};

struct MrmrStep {
  std::size_t step = 0;
  std::size_t feature_index = 0;
  std::string feature_name;
  int family = 0;
  double relevance_mi_bits = 0.0;
  double mean_redundancy_bits = 0.0;
  double mrmr_score = 0.0;
};

struct LocoCvResult {
  PairwiseScoreMetrics pooled{};
  double mean_city_c_index = 0.5;
  std::size_t n_evaluated_cities = 0;
  // Held-out per-city score s_c^{(-c)} = (w^{(-c)})^T x_tilde_c (strictly zero-leakage!).
  std::vector<double> held_out_city_scores;
};

struct StratifiedKFoldCvResult {
  std::size_t n_folds = 5;
  PairwiseScoreMetrics both_held_out{};
  PairwiseScoreMetrics any_held_out{};
};

struct RegionBreakdown {
  std::string region;
  std::size_t n_cities = 0;
  PairwiseScoreMetrics within_region{};
  PairwiseScoreMetrics cross_region{};
  PairwiseScoreMetrics all_test{};
};

struct LosroCvResult {
  PairwiseScoreMetrics within_region{};
  PairwiseScoreMetrics cross_region{};
  PairwiseScoreMetrics all_test{};
  std::vector<RegionBreakdown> per_region;
};

struct FamilyModelBenchmark {
  std::string model_name;
  std::vector<std::size_t> feature_indices;
  bool fold_internal_mrmr = false;
  bool includes_fold_preq = false;
  LocoCvResult loco_strict{};
  LocoCvResult loco_majority{};
  StratifiedKFoldCvResult kfold_strict{};
  StratifiedKFoldCvResult kfold_majority{};
  LosroCvResult losro_strict{};
  LosroCvResult losro_majority{};
};

struct ShapleyAttributionResult {
  std::array<std::string, kNumGrammarFamilies> family_names;
  std::array<double, kNumGrammarFamilies> shapley_values{};
  std::array<double, 32> coalition_values{};
  double v_empty = 0.5;
  double v_full = 0.5;
  double shapley_sum = 0.0;
  double efficiency_residual = 0.0;
};

struct TierClassificationMetrics {
  std::size_t n_samples = 0;
  double accuracy = 0.0;
  double macro_f1 = 0.0;
  double brier_score = 0.0;
  double brier_per_class = 0.0;
  std::array<std::array<std::size_t, 3>, 3> confusion_matrix{};
};

struct PartialOrderEvalInput {
  std::vector<std::string> city_ids;
  std::vector<std::string> regions;
  std::vector<int> tier_labels;  // 0 = Fragile, 1 = Transitional, 2 = High Resilience
  std::vector<std::string> feature_names;
  std::vector<int> feature_families;  // 0 = Static Baseline, 1..5 = Grammar Families
  std::vector<std::vector<double>> X; // M x P
  std::vector<std::array<double, 3>> confounds;  // M x [log_nodes, log_edges, effective_radius_m]
  std::vector<std::pair<std::size_t, std::size_t>> strict_pairs;
  std::vector<std::pair<std::size_t, std::size_t>> majority_pairs;
  // Optional M x M prequential matrix (when non-empty, fold-internal delta_l_preq is added leak-free).
  std::vector<std::vector<double>> preq_matrix;
};

struct PartialOrderEvalConfig {
  std::uint64_t seed = 20261202ULL;
  std::size_t n_permutations = 1000;
  double l2_lambda = 1.0;
  std::size_t mrmr_max_k = 8;
  std::size_t n_cv_folds = 5;
};

struct PartialOrderEvalReport {
  std::size_t n_cities = 0;
  std::size_t n_features = 0;
  std::size_t n_strict_pairs = 0;
  std::size_t n_majority_pairs = 0;
  std::vector<SingleFeatureDiagnostic> single_features;
  std::vector<MrmrStep> mrmr_selection;
  std::vector<FamilyModelBenchmark> family_benchmarks;
  ShapleyAttributionResult shapley{};
  TierClassificationMetrics tier_loco{};
  TierClassificationMetrics tier_kfold{};
};

namespace detail {

// Standardize selected columns strictly on `in_train` cities, optionally appending
// leak-free fold-internal delta_l_preq computed strictly from `in_train` cities.
inline std::vector<std::vector<double>> build_fold_standardized_matrix(
    const PartialOrderEvalInput& in,
    const std::vector<std::size_t>& cols,
    const std::vector<std::uint8_t>& in_train,
    bool append_fold_preq) {
  const std::size_t M = in.X.size();
  const bool use_preq = append_fold_preq && in.preq_matrix.size() == M && in.tier_labels.size() == M;
  const std::size_t d = cols.size() + (use_preq ? 1 : 0);
  std::vector<std::vector<double>> Z(M, std::vector<double>(d, 0.0));
  if (M == 0 || d == 0) return Z;

  std::vector<double> fold_preq;
  if (use_preq) {
    fold_preq = compute_fold_prequential_differential(in.preq_matrix, in.tier_labels, in_train);
  }

  for (std::size_t j = 0; j < d; ++j) {
    double sum = 0.0;
    std::size_t cnt = 0;
    for (std::size_t i = 0; i < M; ++i) {
      if (!in_train[i]) continue;
      const double v = (j < cols.size()) ? in.X[i][cols[j]] : fold_preq[i];
      sum += v;
      ++cnt;
    }
    const double mu = cnt > 0 ? sum / static_cast<double>(cnt) : 0.0;
    double ss = 0.0;
    for (std::size_t i = 0; i < M; ++i) {
      if (!in_train[i]) continue;
      const double v = (j < cols.size()) ? in.X[i][cols[j]] : fold_preq[i];
      const double dv = v - mu;
      ss += dv * dv;
    }
    const double sd = (cnt >= 2) ? std::sqrt(ss / static_cast<double>(cnt - 1)) : 0.0;
    const double inv_sd = (sd > 1e-12) ? (1.0 / sd) : 0.0;
    for (std::size_t i = 0; i < M; ++i) {
      const double v = (j < cols.size()) ? in.X[i][cols[j]] : fold_preq[i];
      Z[i][j] = (inv_sd > 0.0) ? ((v - mu) * inv_sd) : 0.0;
    }
  }
  return Z;
}

// Greedy mRMR selection strictly on a subset of training pairs and candidate feature indices.
inline std::vector<MrmrStep> run_mrmr_on_pairs(
    const std::vector<std::vector<double>>& X,
    const std::vector<std::string>& feature_names,
    const std::vector<int>& feature_families,
    const std::vector<std::size_t>& cand_indices,
    const std::vector<std::pair<std::size_t, std::size_t>>& pairs,
    std::size_t max_k) {
  std::vector<MrmrStep> path;
  if (cand_indices.empty() || pairs.empty() || max_k == 0) return path;

  const std::size_t np = pairs.size();
  const std::size_t n2 = 2 * np;
  const std::size_t n_bins =
      std::clamp<std::size_t>(static_cast<std::size_t>(std::sqrt(static_cast<double>(np) / 4.0)),
                              2, 6);

  // Symmetric target labels: first np are +1 (a > b), next np are 0 (b < a).
  std::vector<std::size_t> y_bin(n2, 0);
  for (std::size_t r = 0; r < np; ++r) y_bin[r] = 1;

  const std::size_t C = cand_indices.size();
  std::vector<std::vector<std::size_t>> feat_bins(C);
  std::vector<std::size_t> feat_nbins(C, 1);
  std::vector<double> rel(C, 0.0);

  std::vector<double> diffs(n2, 0.0);
  for (std::size_t ci = 0; ci < C; ++ci) {
    const std::size_t f = cand_indices[ci];
    for (std::size_t r = 0; r < np; ++r) {
      const double d = X[pairs[r].first][f] - X[pairs[r].second][f];
      diffs[r] = d;
      diffs[np + r] = -d;
    }
    feat_bins[ci] = stats::quantile_bin_vector(diffs, n_bins, feat_nbins[ci]);
    rel[ci] = stats::miller_madow_mi_bits(feat_bins[ci], feat_nbins[ci], y_bin, 2);
  }

  const std::size_t K = std::min<std::size_t>(max_k, C);
  std::vector<std::uint8_t> chosen(C, 0);
  std::vector<std::size_t> chosen_local;
  chosen_local.reserve(K);
  // Cached pairwise MI between candidate ci and chosen features.
  std::vector<double> sum_red(C, 0.0);

  for (std::size_t step = 0; step < K; ++step) {
    std::size_t best_ci = 0;
    double best_score = -1e30;
    double best_red = 0.0;
    bool found = false;
    for (std::size_t ci = 0; ci < C; ++ci) {
      if (chosen[ci]) continue;
      const double mean_red =
          chosen_local.empty() ? 0.0 : (sum_red[ci] / static_cast<double>(chosen_local.size()));
      const double sc = rel[ci] - mean_red;
      if (!found || sc > best_score + 1e-12 ||
          (std::fabs(sc - best_score) <= 1e-12 && cand_indices[ci] < cand_indices[best_ci])) {
        found = true;
        best_score = sc;
        best_ci = ci;
        best_red = mean_red;
      }
    }
    if (!found) break;
    chosen[best_ci] = 1;
    chosen_local.push_back(best_ci);

    const std::size_t fidx = cand_indices[best_ci];
    MrmrStep ms{};
    ms.step = step + 1;
    ms.feature_index = fidx;
    ms.feature_name = fidx < feature_names.size() ? feature_names[fidx] : "";
    ms.family = fidx < feature_families.size() ? feature_families[fidx] : 0;
    ms.relevance_mi_bits = rel[best_ci];
    ms.mean_redundancy_bits = best_red;
    ms.mrmr_score = best_score;
    path.push_back(std::move(ms));

    // Update redundancy sums for remaining candidates against newly selected feature.
    for (std::size_t ci = 0; ci < C; ++ci) {
      if (chosen[ci]) continue;
      sum_red[ci] += stats::miller_madow_mi_bits(
          feat_bins[ci], feat_nbins[ci], feat_bins[best_ci], feat_nbins[best_ci]);
    }
  }
  return path;
}

inline std::vector<std::size_t> make_stratified_fold_assignment(
    const std::vector<int>& tier_labels,
    std::size_t M,
    std::size_t n_folds) {
  const std::size_t K = std::max<std::size_t>(2, std::min<std::size_t>(n_folds, M));
  std::vector<std::size_t> fold_of(M, 0);
  // Deterministic stratified round-robin assignment across tiers 2, 1, 0.
  std::size_t cursor = 0;
  for (int tier : {2, 1, 0}) {
    for (std::size_t i = 0; i < M; ++i) {
      const int t = i < tier_labels.size() ? tier_labels[i] : 1;
      if (t == tier) {
        fold_of[i] = cursor % K;
        ++cursor;
      }
    }
  }
  // Catch any non-standard tier values.
  for (std::size_t i = 0; i < M; ++i) {
    const int t = i < tier_labels.size() ? tier_labels[i] : 1;
    if (t != 0 && t != 1 && t != 2) {
      fold_of[i] = cursor % K;
      ++cursor;
    }
  }
  return fold_of;
}

// Protocol A: Strictly leak-free Leave-One-City-Out (LOCO) CV.
inline LocoCvResult evaluate_loco_cv(
    const PartialOrderEvalInput& in,
    const std::vector<std::size_t>& cols,
    const std::vector<std::pair<std::size_t, std::size_t>>& pairs,
    double l2_lambda,
    bool append_fold_preq,
    bool fold_internal_mrmr = false,
    std::size_t mrmr_k = 6) {
  LocoCvResult out{};
  const std::size_t M = in.X.size();
  out.held_out_city_scores.assign(M, 0.0);
  if (M < 2 || pairs.empty()) return out;

  if (cols.empty() && !append_fold_preq) {
    // Empty feature coalition: exact constant ranker -> C = 0.5, tau = 0.0.
    std::vector<double> zero_margins(2 * pairs.size(), 0.0);
    out.pooled = stats::evaluate_pair_margins(zero_margins);
    out.mean_city_c_index = 0.5;
    out.n_evaluated_cities = M;
    return out;
  }

  std::vector<double> all_margins;
  all_margins.reserve(2 * pairs.size());
  double city_c_sum = 0.0;
  std::size_t city_c_cnt = 0;

  for (std::size_t held = 0; held < M; ++held) {
    std::vector<std::uint8_t> in_train(M, 1);
    in_train[held] = 0;

    std::vector<std::pair<std::size_t, std::size_t>> tr_pairs;
    std::vector<std::pair<std::size_t, std::size_t>> te_pairs;
    tr_pairs.reserve(pairs.size());
    for (const auto& pr : pairs) {
      if (pr.first == held || pr.second == held) te_pairs.push_back(pr);
      else tr_pairs.push_back(pr);
    }
    if (te_pairs.empty()) continue;

    std::vector<std::size_t> active_cols = cols;
    if (fold_internal_mrmr && !tr_pairs.empty() && cols.size() > mrmr_k) {
      const auto path = run_mrmr_on_pairs(
          in.X, in.feature_names, in.feature_families, cols, tr_pairs, mrmr_k);
      active_cols.clear();
      for (const auto& ms : path) active_cols.push_back(ms.feature_index);
    }

    const auto Z = build_fold_standardized_matrix(in, active_cols, in_train, append_fold_preq);
    const auto w = stats::fit_pairwise_ranker(Z, tr_pairs, l2_lambda);

    std::vector<double> sc(M, 0.0);
    for (std::size_t i = 0; i < M; ++i) {
      double s = 0.0;
      for (std::size_t j = 0; j < w.size(); ++j) s += w[j] * Z[i][j];
      sc[i] = s;
    }
    out.held_out_city_scores[held] = sc[held];

    std::vector<double> fold_margins;
    fold_margins.reserve(te_pairs.size());
    for (const auto& [a, b] : te_pairs) {
      const double m = sc[a] - sc[b];
      fold_margins.push_back(m);
      all_margins.push_back(m);
    }
    const auto fm = stats::evaluate_pair_margins(fold_margins);
    city_c_sum += fm.c_index_signed;
    ++city_c_cnt;
  }

  out.pooled = stats::evaluate_pair_margins(all_margins);
  out.n_evaluated_cities = city_c_cnt;
  out.mean_city_c_index = city_c_cnt > 0 ? (city_c_sum / static_cast<double>(city_c_cnt)) : 0.5;
  return out;
}

// Protocol B: 5-Fold Stratified City-Block CV.
inline StratifiedKFoldCvResult evaluate_kfold_cv(
    const PartialOrderEvalInput& in,
    const std::vector<std::size_t>& cols,
    const std::vector<std::pair<std::size_t, std::size_t>>& pairs,
    double l2_lambda,
    std::size_t n_folds,
    bool append_fold_preq,
    bool fold_internal_mrmr = false,
    std::size_t mrmr_k = 6) {
  StratifiedKFoldCvResult out{};
  const std::size_t M = in.X.size();
  if (M < 2 || pairs.empty()) return out;
  const std::size_t K = std::max<std::size_t>(2, std::min<std::size_t>(n_folds, M));
  out.n_folds = K;
  const auto fold_of = make_stratified_fold_assignment(in.tier_labels, M, K);

  std::vector<double> both_margins;
  std::vector<double> any_margins;

  for (std::size_t f = 0; f < K; ++f) {
    std::vector<std::uint8_t> in_train(M, 0);
    for (std::size_t i = 0; i < M; ++i) in_train[i] = (fold_of[i] != f) ? 1 : 0;

    std::vector<std::pair<std::size_t, std::size_t>> tr_pairs;
    std::vector<std::pair<std::size_t, std::size_t>> both_te;
    std::vector<std::pair<std::size_t, std::size_t>> any_te;
    for (const auto& pr : pairs) {
      const bool a_te = (fold_of[pr.first] == f);
      const bool b_te = (fold_of[pr.second] == f);
      if (!a_te && !b_te) tr_pairs.push_back(pr);
      else {
        any_te.push_back(pr);
        if (a_te && b_te) both_te.push_back(pr);
      }
    }

    std::vector<double> sc(M, 0.0);
    if ((!cols.empty() || append_fold_preq) && !tr_pairs.empty()) {
      std::vector<std::size_t> active_cols = cols;
      if (fold_internal_mrmr && cols.size() > mrmr_k) {
        const auto path = run_mrmr_on_pairs(
            in.X, in.feature_names, in.feature_families, cols, tr_pairs, mrmr_k);
        active_cols.clear();
        for (const auto& ms : path) active_cols.push_back(ms.feature_index);
      }
      const auto Z = build_fold_standardized_matrix(in, active_cols, in_train, append_fold_preq);
      const auto w = stats::fit_pairwise_ranker(Z, tr_pairs, l2_lambda);
      for (std::size_t i = 0; i < M; ++i) {
        double s = 0.0;
        for (std::size_t j = 0; j < w.size(); ++j) s += w[j] * Z[i][j];
        sc[i] = s;
      }
    }

    for (const auto& [a, b] : both_te) both_margins.push_back(sc[a] - sc[b]);
    for (const auto& [a, b] : any_te) any_margins.push_back(sc[a] - sc[b]);
  }

  out.both_held_out = stats::evaluate_pair_margins(both_margins);
  out.any_held_out = stats::evaluate_pair_margins(any_margins);
  return out;
}

// Protocol C: Leave-One-UNSD-SDG-Region-Out (LOSRO) Spatial Transfer CV.
inline LosroCvResult evaluate_losro_cv(
    const PartialOrderEvalInput& in,
    const std::vector<std::size_t>& cols,
    const std::vector<std::pair<std::size_t, std::size_t>>& pairs,
    double l2_lambda,
    bool append_fold_preq,
    bool fold_internal_mrmr = false,
    std::size_t mrmr_k = 6) {
  LosroCvResult out{};
  const std::size_t M = in.X.size();
  if (M < 2 || pairs.empty() || in.regions.size() != M) return out;

  std::set<std::string> uniq_regions(in.regions.begin(), in.regions.end());
  if (uniq_regions.size() < 2) return out;

  std::vector<double> pooled_within;
  std::vector<double> pooled_cross;
  std::vector<double> pooled_all;

  for (const auto& reg : uniq_regions) {
    std::vector<std::uint8_t> in_train(M, 0);
    std::size_t reg_count = 0;
    for (std::size_t i = 0; i < M; ++i) {
      if (in.regions[i] == reg) {
        in_train[i] = 0;
        ++reg_count;
      } else {
        in_train[i] = 1;
      }
    }

    std::vector<std::pair<std::size_t, std::size_t>> tr_pairs;
    std::vector<std::pair<std::size_t, std::size_t>> w_pairs;
    std::vector<std::pair<std::size_t, std::size_t>> c_pairs;
    std::vector<std::pair<std::size_t, std::size_t>> a_pairs;
    for (const auto& pr : pairs) {
      const bool a_in = (in.regions[pr.first] == reg);
      const bool b_in = (in.regions[pr.second] == reg);
      if (!a_in && !b_in) tr_pairs.push_back(pr);
      else {
        a_pairs.push_back(pr);
        if (a_in && b_in) w_pairs.push_back(pr);
        else c_pairs.push_back(pr);
      }
    }

    std::vector<double> sc(M, 0.0);
    if ((!cols.empty() || append_fold_preq) && !tr_pairs.empty()) {
      std::vector<std::size_t> active_cols = cols;
      if (fold_internal_mrmr && cols.size() > mrmr_k) {
        const auto path = run_mrmr_on_pairs(
            in.X, in.feature_names, in.feature_families, cols, tr_pairs, mrmr_k);
        active_cols.clear();
        for (const auto& ms : path) active_cols.push_back(ms.feature_index);
      }
      const auto Z = build_fold_standardized_matrix(in, active_cols, in_train, append_fold_preq);
      const auto w = stats::fit_pairwise_ranker(Z, tr_pairs, l2_lambda);
      for (std::size_t i = 0; i < M; ++i) {
        double s = 0.0;
        for (std::size_t j = 0; j < w.size(); ++j) s += w[j] * Z[i][j];
        sc[i] = s;
      }
    }

    std::vector<double> rm_w, rm_c, rm_a;
    for (const auto& [a, b] : w_pairs) {
      const double m = sc[a] - sc[b];
      rm_w.push_back(m);
      pooled_within.push_back(m);
    }
    for (const auto& [a, b] : c_pairs) {
      const double m = sc[a] - sc[b];
      rm_c.push_back(m);
      pooled_cross.push_back(m);
    }
    for (const auto& [a, b] : a_pairs) {
      const double m = sc[a] - sc[b];
      rm_a.push_back(m);
      pooled_all.push_back(m);
    }

    RegionBreakdown rb{};
    rb.region = reg;
    rb.n_cities = reg_count;
    rb.within_region = stats::evaluate_pair_margins(rm_w);
    rb.cross_region = stats::evaluate_pair_margins(rm_c);
    rb.all_test = stats::evaluate_pair_margins(rm_a);
    out.per_region.push_back(std::move(rb));
  }

  out.within_region = stats::evaluate_pair_margins(pooled_within);
  out.cross_region = stats::evaluate_pair_margins(pooled_cross);
  out.all_test = stats::evaluate_pair_margins(pooled_all);
  return out;
}

inline TierClassificationMetrics summarize_tier_predictions(
    const std::vector<int>& y_true,
    const std::vector<std::array<double, 3>>& probs) {
  TierClassificationMetrics m{};
  const std::size_t n = std::min(y_true.size(), probs.size());
  if (n == 0) return m;

  std::size_t valid = 0;
  std::size_t correct = 0;
  double brier_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const int yt = y_true[i];
    if (yt < 0 || yt >= 3) continue;
    ++valid;
    int pred = 0;
    if (probs[i][1] > probs[i][pred]) pred = 1;
    if (probs[i][2] > probs[i][pred]) pred = 2;
    if (pred == yt) ++correct;
    ++m.confusion_matrix[static_cast<std::size_t>(yt)][static_cast<std::size_t>(pred)];
    for (int c = 0; c < 3; ++c) {
      const double ind = (yt == c) ? 1.0 : 0.0;
      const double diff = probs[i][static_cast<std::size_t>(c)] - ind;
      brier_sum += diff * diff;
    }
  }
  m.n_samples = valid;
  if (valid == 0) return m;
  m.accuracy = static_cast<double>(correct) / static_cast<double>(valid);
  m.brier_score = brier_sum / static_cast<double>(valid);
  m.brier_per_class = m.brier_score / 3.0;

  double f1_sum = 0.0;
  std::size_t active_classes = 0;
  for (std::size_t c = 0; c < 3; ++c) {
    std::size_t tp = m.confusion_matrix[c][c];
    std::size_t row_sum = m.confusion_matrix[c][0] + m.confusion_matrix[c][1] + m.confusion_matrix[c][2];
    std::size_t col_sum = m.confusion_matrix[0][c] + m.confusion_matrix[1][c] + m.confusion_matrix[2][c];
    if (row_sum == 0 && col_sum == 0) continue;
    ++active_classes;
    const double denom = static_cast<double>(row_sum + col_sum);
    f1_sum += (denom > 0.0) ? (2.0 * static_cast<double>(tp) / denom) : 0.0;
  }
  m.macro_f1 = active_classes > 0 ? (f1_sum / static_cast<double>(active_classes)) : 0.0;
  return m;
}

inline TierClassificationMetrics evaluate_tier_classification_cv(
    const PartialOrderEvalInput& in,
    const std::vector<std::size_t>& cols,
    double l2_lambda,
    bool loco,
    std::size_t n_folds,
    bool append_fold_preq) {
  const std::size_t M = in.X.size();
  if (M < 3 || in.tier_labels.size() != M) return {};
  const std::size_t K = loco ? M : std::max<std::size_t>(2, std::min<std::size_t>(n_folds, M));
  std::vector<std::size_t> fold_of(M, 0);
  if (loco) {
    std::iota(fold_of.begin(), fold_of.end(), static_cast<std::size_t>(0));
  } else {
    fold_of = make_stratified_fold_assignment(in.tier_labels, M, K);
  }

  std::vector<std::array<double, 3>> oof_probs(M, {1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0});
  for (std::size_t f = 0; f < K; ++f) {
    std::vector<std::uint8_t> in_train(M, 0);
    std::vector<std::size_t> tr_idx;
    std::vector<std::size_t> te_idx;
    for (std::size_t i = 0; i < M; ++i) {
      if (fold_of[i] == f) {
        te_idx.push_back(i);
      } else {
        in_train[i] = 1;
        tr_idx.push_back(i);
      }
    }
    const auto Z = build_fold_standardized_matrix(in, cols, in_train, append_fold_preq);
    const auto mdl = stats::fit_softmax3(Z, in.tier_labels, tr_idx, l2_lambda);
    for (std::size_t i : te_idx) {
      oof_probs[i] = mdl.predict_proba(Z[i]);
    }
  }
  return summarize_tier_predictions(in.tier_labels, oof_probs);
}

}  // namespace detail

inline PartialOrderEvalReport evaluate_partial_order_features(
    const PartialOrderEvalInput& in,
    const PartialOrderEvalConfig& cfg = {}) {
  PartialOrderEvalReport rep{};
  const std::size_t M = in.X.size();
  const std::size_t P = M > 0 ? in.X[0].size() : 0;
  rep.n_cities = M;
  rep.n_features = P;
  rep.n_strict_pairs = in.strict_pairs.size();
  rep.n_majority_pairs = in.majority_pairs.size();
  if (M < 2 || P == 0) return rep;

  // Net dominance index per city from strict_pairs (strictly external!).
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
      (in.confounds.size() == M) ? stats::residualize_on_confounds(net_dom, in.confounds) : net_dom;

  // Pre-generate deterministic city-label permutations so OpenMP over features is bit-exact!
  const std::size_t B = cfg.n_permutations;
  std::vector<std::vector<std::size_t>> perms(B, std::vector<std::size_t>(M));
  for (std::size_t b = 0; b < B; ++b) {
    std::iota(perms[b].begin(), perms[b].end(), static_cast<std::size_t>(0));
    calx::random::Stream rng(cfg.seed, 0x9E210001u, static_cast<std::uint32_t>(b),
                             static_cast<std::uint32_t>(M));
    for (std::size_t i = M - 1; i > 0; --i) {
      const std::size_t j = static_cast<std::size_t>(rng.below(i + 1));
      std::swap(perms[b][i], perms[b][j]);
    }
  }

  // Oriented pair targets for exact pairwise MI on strict_pairs.
  const std::size_t np_s = in.strict_pairs.size();
  const std::size_t n2_s = 2 * np_s;
  const std::size_t mi_bins =
      np_s > 0 ? std::clamp<std::size_t>(
                     static_cast<std::size_t>(std::sqrt(static_cast<double>(np_s) / 4.0)), 2, 6)
               : 2;
  std::vector<std::size_t> y_bin(n2_s, 0);
  for (std::size_t r = 0; r < np_s; ++r) y_bin[r] = 1;

  // (1) Single-feature diagnostics in parallel across P features (deterministic slot-indexed).
  rep.single_features.resize(P);
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (std::ptrdiff_t ki = 0; ki < static_cast<std::ptrdiff_t>(P); ++ki) {
    const std::size_t k = static_cast<std::size_t>(ki);
    SingleFeatureDiagnostic sfd{};
    sfd.index = k;
    sfd.name = k < in.feature_names.size() ? in.feature_names[k] : ("f_" + std::to_string(k));
    sfd.family = k < in.feature_families.size() ? in.feature_families[k] : 0;

    std::vector<double> col(M, 0.0);
    for (std::size_t i = 0; i < M; ++i) col[i] = in.X[i][k];
    const std::vector<double> rcol =
        (in.confounds.size() == M) ? stats::residualize_on_confounds(col, in.confounds) : col;

    sfd.strict = stats::evaluate_pairwise_scores(col, in.strict_pairs);
    sfd.majority = stats::evaluate_pairwise_scores(col, in.majority_pairs);
    sfd.partial_strict = stats::evaluate_pairwise_scores(rcol, in.strict_pairs);
    sfd.partial_corr_net_dominance = stats::pearson_corr(rcol, resid_net_dom);

    // Quantile-binned Miller-Madow Mutual Information I(Delta F_k; >_strict).
    if (np_s > 0) {
      std::vector<double> diffs(n2_s, 0.0);
      for (std::size_t r = 0; r < np_s; ++r) {
        const double d = col[in.strict_pairs[r].first] - col[in.strict_pairs[r].second];
        diffs[r] = d;
        diffs[np_s + r] = -d;
      }
      std::size_t actual_bins = 1;
      const auto bx = stats::quantile_bin_vector(diffs, mi_bins, actual_bins);
      sfd.pairwise_mi_bits = stats::miller_madow_mi_bits(bx, actual_bins, y_bin, 2);
    }

    // Exact city-label permutation tests for strict, majority, and confound-controlled partial.
    if (B > 0) {
      std::vector<double> pcol(M, 0.0);
      std::vector<double> prcol(M, 0.0);
      const double obs_s = std::fabs(sfd.strict.kendall_tau);
      const double obs_m = std::fabs(sfd.majority.kendall_tau);
      const double obs_p = std::fabs(sfd.partial_strict.kendall_tau);
      std::size_t ge_s = 0, ge_m = 0, ge_p = 0;
      for (std::size_t b = 0; b < B; ++b) {
        const auto& perm = perms[b];
        for (std::size_t i = 0; i < M; ++i) {
          pcol[i] = col[perm[i]];
          prcol[i] = rcol[perm[i]];
        }
        if (!in.strict_pairs.empty()) {
          if (std::fabs(stats::evaluate_pairwise_scores(pcol, in.strict_pairs).kendall_tau) >=
              obs_s - 1e-12) {
            ++ge_s;
          }
          if (std::fabs(stats::evaluate_pairwise_scores(prcol, in.strict_pairs).kendall_tau) >=
              obs_p - 1e-12) {
            ++ge_p;
          }
        }
        if (!in.majority_pairs.empty()) {
          if (std::fabs(stats::evaluate_pairwise_scores(pcol, in.majority_pairs).kendall_tau) >=
              obs_m - 1e-12) {
            ++ge_m;
          }
        }
      }
      const double denom = static_cast<double>(B + 1);
      sfd.strict_perm_p = !in.strict_pairs.empty() ? (static_cast<double>(ge_s + 1) / denom) : 1.0;
      sfd.majority_perm_p =
          !in.majority_pairs.empty() ? (static_cast<double>(ge_m + 1) / denom) : 1.0;
      sfd.partial_strict_perm_p =
          !in.strict_pairs.empty() ? (static_cast<double>(ge_p + 1) / denom) : 1.0;
    }

    rep.single_features[k] = std::move(sfd);
  }

  // Benjamini-Hochberg FDR q-values across all P features.
  {
    std::vector<double> ps(P, 1.0), pm(P, 1.0), pp(P, 1.0);
    for (std::size_t k = 0; k < P; ++k) {
      ps[k] = rep.single_features[k].strict_perm_p;
      pm[k] = rep.single_features[k].majority_perm_p;
      pp[k] = rep.single_features[k].partial_strict_perm_p;
    }
    const auto qs = stats::benjamini_hochberg_fdr(ps);
    const auto qm = stats::benjamini_hochberg_fdr(pm);
    const auto qp = stats::benjamini_hochberg_fdr(pp);
    for (std::size_t k = 0; k < P; ++k) {
      rep.single_features[k].strict_fdr_q = qs[k];
      rep.single_features[k].majority_fdr_q = qm[k];
      rep.single_features[k].partial_strict_fdr_q = qp[k];
    }
  }

  // Partition feature indices by family: 0 = Static Baselines, 1..5 = Five Grammar Families.
  std::array<std::vector<std::size_t>, 6> by_fam;
  std::vector<std::size_t> all_grammar_cols;
  for (std::size_t k = 0; k < P; ++k) {
    const int f = k < in.feature_families.size() ? in.feature_families[k] : 1;
    if (f >= 0 && f <= 5) by_fam[static_cast<std::size_t>(f)].push_back(k);
    if (f >= 1 && f <= 5) all_grammar_cols.push_back(k);
  }
  // If user passed features with no family >= 1, treat all columns as grammar features.
  const std::vector<std::size_t>& mrmr_pool =
      all_grammar_cols.empty() ? by_fam[0] : all_grammar_cols;

  // (2) Descriptive mRMR selection path on strict_pairs.
  rep.mrmr_selection = detail::run_mrmr_on_pairs(
      in.X, in.feature_names, in.feature_families, mrmr_pool, in.strict_pairs, cfg.mrmr_max_k);

  // (3) Head-to-head 7-model benchmark across Protocols A (LOCO), B (5-Fold), and C (LOSRO).
  const bool has_preq = (in.preq_matrix.size() == M && in.tier_labels.size() == M);
  std::vector<std::size_t> f34_cols = by_fam[3];
  f34_cols.insert(f34_cols.end(), by_fam[4].begin(), by_fam[4].end());

  struct ModelSpec {
    std::string name;
    std::vector<std::size_t> cols;
    bool use_preq;
    bool use_fold_mrmr;
  };
  const std::vector<ModelSpec> specs = {
      {"static_baselines_only", by_fam[0], false, false},
      {"family1_grammar_info_theory", by_fam[1], has_preq, false},
      {"family2_syntax_tree_fractal", by_fam[2], false, false},
      {"family3_4_motifs_and_ontology", f34_cols, false, false},
      {"family5_resilience_trajectories", by_fam[5], false, false},
      {"combined_grammar_full", all_grammar_cols, has_preq, false},
      {"combined_grammar_mrmr_top_k", all_grammar_cols, has_preq, true}
  };

  rep.family_benchmarks.resize(specs.size());
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (std::ptrdiff_t si = 0; si < static_cast<std::ptrdiff_t>(specs.size()); ++si) {
    const auto& sp = specs[static_cast<std::size_t>(si)];
    FamilyModelBenchmark bm{};
    bm.model_name = sp.name;
    bm.feature_indices = sp.cols;
    bm.includes_fold_preq = sp.use_preq;
    bm.fold_internal_mrmr = sp.use_fold_mrmr;
    const std::size_t k_mrmr = std::min<std::size_t>(cfg.mrmr_max_k, 6);

    bm.loco_strict = detail::evaluate_loco_cv(
        in, sp.cols, in.strict_pairs, cfg.l2_lambda, sp.use_preq, sp.use_fold_mrmr, k_mrmr);
    bm.loco_majority = detail::evaluate_loco_cv(
        in, sp.cols, in.majority_pairs, cfg.l2_lambda, sp.use_preq, sp.use_fold_mrmr, k_mrmr);
    bm.kfold_strict = detail::evaluate_kfold_cv(
        in, sp.cols, in.strict_pairs, cfg.l2_lambda, cfg.n_cv_folds, sp.use_preq, sp.use_fold_mrmr,
        k_mrmr);
    bm.kfold_majority = detail::evaluate_kfold_cv(
        in, sp.cols, in.majority_pairs, cfg.l2_lambda, cfg.n_cv_folds, sp.use_preq,
        sp.use_fold_mrmr, k_mrmr);
    bm.losro_strict = detail::evaluate_losro_cv(
        in, sp.cols, in.strict_pairs, cfg.l2_lambda, sp.use_preq, sp.use_fold_mrmr, k_mrmr);
    bm.losro_majority = detail::evaluate_losro_cv(
        in, sp.cols, in.majority_pairs, cfg.l2_lambda, sp.use_preq, sp.use_fold_mrmr, k_mrmr);

    rep.family_benchmarks[static_cast<std::size_t>(si)] = std::move(bm);
  }

  // (4) Exact 5-Family Coalition Shapley Value Attribution (2^5 = 32 exact subsets!).
  for (std::size_t f = 0; f < kNumGrammarFamilies; ++f) {
    rep.shapley.family_names[f] = kGrammarFamilyNames[f];
  }
  std::array<double, 32> coal_vals{};
  coal_vals[0] = 0.5;  // Exact empty coalition value v(emptyset) = 0.5.

#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (int mask = 1; mask < 32; ++mask) {
    std::vector<std::size_t> cols;
    bool inc_preq = false;
    for (std::size_t f = 0; f < kNumGrammarFamilies; ++f) {
      if ((mask >> f) & 1) {
        const auto& fc = by_fam[f + 1];
        cols.insert(cols.end(), fc.begin(), fc.end());
        if (f == 0 && has_preq) inc_preq = true;
      }
    }
    const auto res = detail::evaluate_loco_cv(in, cols, in.strict_pairs, cfg.l2_lambda, inc_preq);
    coal_vals[static_cast<std::size_t>(mask)] = res.pooled.c_index_signed;
  }

  rep.shapley.coalition_values = coal_vals;
  rep.shapley.v_empty = coal_vals[0];
  rep.shapley.v_full = coal_vals[31];

  // Exact Shapley weights: |S|! * (5 - |S| - 1)! / 5!
  constexpr std::array<double, 6> kFact = {1.0, 1.0, 2.0, 6.0, 24.0, 120.0};
  double phi_sum = 0.0;
  for (std::size_t i = 0; i < kNumGrammarFamilies; ++i) {
    double phi = 0.0;
    const int bit_i = 1 << i;
    for (int mask = 0; mask < 32; ++mask) {
      if (mask & bit_i) continue;
      std::size_t sz = 0;
      for (std::size_t b = 0; b < kNumGrammarFamilies; ++b) {
        if ((mask >> b) & 1) ++sz;
      }
      const double w = (kFact[sz] * kFact[kNumGrammarFamilies - sz - 1]) / kFact[kNumGrammarFamilies];
      phi += w * (coal_vals[static_cast<std::size_t>(mask | bit_i)] -
                  coal_vals[static_cast<std::size_t>(mask)]);
    }
    rep.shapley.shapley_values[i] = phi;
    phi_sum += phi;
  }
  rep.shapley.shapley_sum = phi_sum;
  rep.shapley.efficiency_residual = std::fabs(phi_sum - (rep.shapley.v_full - rep.shapley.v_empty));

  // (5) Secondary 3-Tier Classification via LOCO & 5-Fold Stratified CV.
  const std::vector<std::size_t>& cls_cols =
      all_grammar_cols.empty() ? by_fam[0] : all_grammar_cols;
  rep.tier_loco = detail::evaluate_tier_classification_cv(
      in, cls_cols, cfg.l2_lambda, true, cfg.n_cv_folds, has_preq);
  rep.tier_kfold = detail::evaluate_tier_classification_cv(
      in, cls_cols, cfg.l2_lambda, false, cfg.n_cv_folds, has_preq);

  return rep;
}

inline Json pairwise_metrics_to_json(const PairwiseScoreMetrics& m) {
  Json j = Json::object();
  j.set("c_index_signed", detail::finite_or_null(m.c_index_signed));
  j.set("c_index_abs", detail::finite_or_null(m.c_index_abs));
  j.set("direction", Json(static_cast<double>(m.direction)));
  j.set("kendall_tau", detail::finite_or_null(m.kendall_tau));
  j.set("n_pairs", Json(static_cast<double>(m.n_pairs)));
  j.set("n_concordant", Json(static_cast<double>(m.n_concordant)));
  j.set("n_discordant", Json(static_cast<double>(m.n_discordant)));
  j.set("n_tied", Json(static_cast<double>(m.n_tied)));
  return j;
}

inline Json tier_metrics_to_json(const TierClassificationMetrics& t) {
  Json j = Json::object();
  j.set("n_samples", Json(static_cast<double>(t.n_samples)));
  j.set("accuracy", detail::finite_or_null(t.accuracy));
  j.set("macro_f1", detail::finite_or_null(t.macro_f1));
  j.set("brier_score", detail::finite_or_null(t.brier_score));
  j.set("brier_per_class", detail::finite_or_null(t.brier_per_class));
  Json cm = Json::array();
  for (std::size_t r = 0; r < 3; ++r) {
    Json row = Json::array();
    for (std::size_t c = 0; c < 3; ++c) row.push(Json(static_cast<double>(t.confusion_matrix[r][c])));
    cm.push(std::move(row));
  }
  j.set("confusion_matrix", std::move(cm));
  return j;
}

inline Json partial_order_report_to_json(const PartialOrderEvalReport& rep) {
  Json out = Json::object();
  out.set("n_cities", Json(static_cast<double>(rep.n_cities)));
  out.set("n_features", Json(static_cast<double>(rep.n_features)));
  out.set("n_strict_pairs", Json(static_cast<double>(rep.n_strict_pairs)));
  out.set("n_majority_pairs", Json(static_cast<double>(rep.n_majority_pairs)));

  Json sarr = Json::array();
  for (const auto& s : rep.single_features) {
    Json sj = Json::object();
    sj.set("index", Json(static_cast<double>(s.index)));
    sj.set("name", Json(s.name));
    sj.set("family", Json(static_cast<double>(s.family)));
    sj.set("strict_c_index_signed", detail::finite_or_null(s.strict.c_index_signed));
    sj.set("strict_c_index_abs", detail::finite_or_null(s.strict.c_index_abs));
    sj.set("strict_direction", Json(static_cast<double>(s.strict.direction)));
    sj.set("strict_kendall_tau", detail::finite_or_null(s.strict.kendall_tau));
    sj.set("strict_perm_p", detail::finite_or_null(s.strict_perm_p));
    sj.set("strict_fdr_q", detail::finite_or_null(s.strict_fdr_q));
    sj.set("majority_c_index_signed", detail::finite_or_null(s.majority.c_index_signed));
    sj.set("majority_c_index_abs", detail::finite_or_null(s.majority.c_index_abs));
    sj.set("majority_kendall_tau", detail::finite_or_null(s.majority.kendall_tau));
    sj.set("majority_perm_p", detail::finite_or_null(s.majority_perm_p));
    sj.set("majority_fdr_q", detail::finite_or_null(s.majority_fdr_q));
    sj.set("pairwise_mi_bits", detail::finite_or_null(s.pairwise_mi_bits));
    sj.set("partial_strict_c_index_signed", detail::finite_or_null(s.partial_strict.c_index_signed));
    sj.set("partial_strict_c_index_abs", detail::finite_or_null(s.partial_strict.c_index_abs));
    sj.set("partial_strict_kendall_tau", detail::finite_or_null(s.partial_strict.kendall_tau));
    sj.set("partial_strict_perm_p", detail::finite_or_null(s.partial_strict_perm_p));
    sj.set("partial_strict_fdr_q", detail::finite_or_null(s.partial_strict_fdr_q));
    sj.set("partial_corr_net_dominance", detail::finite_or_null(s.partial_corr_net_dominance));
    sarr.push(std::move(sj));
  }
  out.set("single_feature_diagnostics", std::move(sarr));

  Json marr = Json::array();
  for (const auto& ms : rep.mrmr_selection) {
    Json mj = Json::object();
    mj.set("step", Json(static_cast<double>(ms.step)));
    mj.set("feature_index", Json(static_cast<double>(ms.feature_index)));
    mj.set("feature_name", Json(ms.feature_name));
    mj.set("family", Json(static_cast<double>(ms.family)));
    mj.set("relevance_mi_bits", detail::finite_or_null(ms.relevance_mi_bits));
    mj.set("mean_redundancy_bits", detail::finite_or_null(ms.mean_redundancy_bits));
    mj.set("mrmr_score", detail::finite_or_null(ms.mrmr_score));
    marr.push(std::move(mj));
  }
  out.set("mrmr_selection", std::move(marr));

  auto loco_to_json = [](const LocoCvResult& lc) {
    Json j = Json::object();
    j.set("pooled", pairwise_metrics_to_json(lc.pooled));
    j.set("mean_city_c_index", detail::finite_or_null(lc.mean_city_c_index));
    j.set("n_evaluated_cities", Json(static_cast<double>(lc.n_evaluated_cities)));
    Json sc = Json::array();
    for (double v : lc.held_out_city_scores) sc.push(detail::finite_or_null(v));
    j.set("held_out_city_scores", std::move(sc));
    return j;
  };
  auto kfold_to_json = [](const StratifiedKFoldCvResult& kf) {
    Json j = Json::object();
    j.set("n_folds", Json(static_cast<double>(kf.n_folds)));
    j.set("both_held_out", pairwise_metrics_to_json(kf.both_held_out));
    j.set("any_held_out", pairwise_metrics_to_json(kf.any_held_out));
    return j;
  };
  auto losro_to_json = [](const LosroCvResult& lr) {
    Json j = Json::object();
    j.set("within_region", pairwise_metrics_to_json(lr.within_region));
    j.set("cross_region", pairwise_metrics_to_json(lr.cross_region));
    j.set("all_test", pairwise_metrics_to_json(lr.all_test));
    Json pr = Json::array();
    for (const auto& r : lr.per_region) {
      Json rj = Json::object();
      rj.set("region", Json(r.region));
      rj.set("n_cities", Json(static_cast<double>(r.n_cities)));
      rj.set("within_region", pairwise_metrics_to_json(r.within_region));
      rj.set("cross_region", pairwise_metrics_to_json(r.cross_region));
      rj.set("all_test", pairwise_metrics_to_json(r.all_test));
      pr.push(std::move(rj));
    }
    j.set("per_region", std::move(pr));
    return j;
  };

  Json barr = Json::array();
  for (const auto& bm : rep.family_benchmarks) {
    Json bj = Json::object();
    bj.set("model_name", Json(bm.model_name));
    bj.set("n_features", Json(static_cast<double>(bm.feature_indices.size())));
    bj.set("fold_internal_mrmr", Json(bm.fold_internal_mrmr));
    bj.set("includes_fold_preq", Json(bm.includes_fold_preq));
    bj.set("loco_strict", loco_to_json(bm.loco_strict));
    bj.set("loco_majority", loco_to_json(bm.loco_majority));
    bj.set("kfold_strict", kfold_to_json(bm.kfold_strict));
    bj.set("kfold_majority", kfold_to_json(bm.kfold_majority));
    bj.set("losro_strict", losro_to_json(bm.losro_strict));
    bj.set("losro_majority", losro_to_json(bm.losro_majority));
    barr.push(std::move(bj));
  }
  out.set("family_benchmarks", std::move(barr));

  Json sh = Json::object();
  Json fnames = Json::array();
  Json svals = Json::array();
  for (std::size_t f = 0; f < kNumGrammarFamilies; ++f) {
    fnames.push(Json(rep.shapley.family_names[f]));
    svals.push(detail::finite_or_null(rep.shapley.shapley_values[f]));
  }
  Json cvals = Json::array();
  for (std::size_t m = 0; m < 32; ++m) cvals.push(detail::finite_or_null(rep.shapley.coalition_values[m]));
  sh.set("family_names", std::move(fnames));
  sh.set("shapley_values", std::move(svals));
  sh.set("v_empty", detail::finite_or_null(rep.shapley.v_empty));
  sh.set("v_full", detail::finite_or_null(rep.shapley.v_full));
  sh.set("shapley_sum", detail::finite_or_null(rep.shapley.shapley_sum));
  sh.set("efficiency_residual", detail::finite_or_null(rep.shapley.efficiency_residual));
  sh.set("coalition_values_32", std::move(cvals));
  out.set("shapley_attribution", std::move(sh));

  Json tc = Json::object();
  tc.set("loco_cv", tier_metrics_to_json(rep.tier_loco));
  tc.set("kfold_cv", tier_metrics_to_json(rep.tier_kfold));
  out.set("tier_classification", std::move(tc));

  return out;
}

// ============================================================================
// 8. Constructive Procedural Urban Design & Causal Rule Ablation Suite
// ============================================================================

inline hrg::EdgeKind infer_edge_kind_for_l1(std::uint8_t a, std::uint8_t b) noexcept {
  const auto lf = static_cast<std::uint8_t>(hrg::Level1Family::LifelineAndMetabolicInfrastructure);
  const auto mb = static_cast<std::uint8_t>(hrg::Level1Family::MobilityAndInterface);
  const auto ec = static_cast<std::uint8_t>(hrg::Level1Family::EcologicalAndBlueGreenCommons);
  const auto cv = static_cast<std::uint8_t>(hrg::Level1Family::SocialAndCivicCommons);
  if (a == lf || b == lf) return hrg::EdgeKind::LifelineService;
  if (a == ec || b == ec) return hrg::EdgeKind::BlueGreenBuffer;
  if (a == mb && b == mb) return hrg::EdgeKind::StreetConnectivity;
  if (a == cv || b == cv || a == mb || b == mb) return hrg::EdgeKind::CivicInterface;
  return hrg::EdgeKind::SpatialAdjacency;
}

// Constructively augments an empirical TP-HRG with paired positive-Ricci bridge &
// lifeline-redundancy rule variants that preserve EVERY rule's exact internal node
// types (preserving authentic L1 building/civic/ecological proportions) while adding
// sparse cycle-closing / multi-port redundant edges.
inline hrg::TypedHRG augment_grammar_with_constructive_rules(const hrg::TypedHRG& grammar) {
  hrg::TypedHRG out = grammar;
  const std::size_t orig_rules = grammar.rules.size();

  for (std::size_t ri = 0; ri < orig_rules; ++ri) {
    const hrg::HRGRule& r = grammar.rules[ri];
    const std::size_t k = r.boundary_rank;
    const std::size_t m = r.internal_nodes.size();
    const std::size_t total = k + m;
    if (total < 2 || m == 0) continue;

    std::set<std::pair<std::size_t, std::size_t>> existing;
    std::vector<std::size_t> local_deg(total, 0);
    for (const auto& e : r.terminal_edges) {
      const std::size_t a = std::min(e.u, e.v);
      const std::size_t b = std::max(e.u, e.v);
      if (a < total && b < total && a != b) {
        existing.insert({a, b});
        ++local_deg[a];
        ++local_deg[b];
      }
    }

    auto l1_of = [&](std::size_t local_idx) -> std::uint8_t {
      if (local_idx < k) {
        if (r.lhs_nonterminal < grammar.nonterminals.size() &&
            local_idx < grammar.nonterminals[r.lhs_nonterminal].port_node_types.size()) {
          return grammar.nonterminals[r.lhs_nonterminal].port_node_types[local_idx].l1;
        }
        return static_cast<std::uint8_t>(hrg::Level1Family::MobilityAndInterface);
      }
      return r.internal_nodes[local_idx - k].type.l1;
    };

    // For recursive separator rules with total == 2 (e.g. rank-1 tree growth rules),
    // also create a balanced constructive variant so growth and leaf rules receive
    // symmetric exponential tilt and never terminate prematurely.
    const bool is_sparse_or_dendritic = (existing.size() < total) || r.is_dendritic_cut_rule;
    const std::size_t max_add =
        (total == 2) ? 1u : (is_sparse_or_dendritic ? std::min<std::size_t>(3, std::max<std::size_t>(2, m)) : 1u);

    // Schneider onion-like degree-balanced constructive cycle closure:
    // prioritize internal-internal cycle closures (touches_port == 0) over port-internal
    // (touches_port == 1) so separator ports never become high-degree targeted-attack hubs.
    std::vector<hrg::HRGEdge> added;
    for (std::size_t step = 0; step < max_add; ++step) {
      std::size_t best_u = total;
      std::size_t best_v = total;
      std::tuple<std::size_t, std::size_t, std::size_t, std::size_t> best_key{
          std::numeric_limits<std::size_t>::max(),
          std::numeric_limits<std::size_t>::max(),
          std::numeric_limits<std::size_t>::max(),
          std::numeric_limits<std::size_t>::max()};

      for (std::size_t u = 0; u < total; ++u) {
        for (std::size_t v = u + 1; v < total; ++v) {
          if (existing.count({u, v})) continue;
          const std::size_t touches_port = (u < k ? 1u : 0u) + (v < k ? 1u : 0u);
          if (!is_sparse_or_dendritic && touches_port > 0) continue;
          const std::size_t deg_max = std::max(local_deg[u], local_deg[v]);
          const std::size_t deg_sum = local_deg[u] + local_deg[v];
          const auto key = std::make_tuple(touches_port, deg_max, deg_sum, u * total + v);
          if (key < best_key) {
            best_key = key;
            best_u = u;
            best_v = v;
          }
        }
      }
      if (best_u >= total) break;
      existing.insert({best_u, best_v});
      ++local_deg[best_u];
      ++local_deg[best_v];
      added.push_back(
          hrg::HRGEdge{best_u, best_v, infer_edge_kind_for_l1(l1_of(best_u), l1_of(best_v)), 1.0});
    }

    if (added.empty() && r.child_hyperedges.empty()) continue;

    // Ensure strict tag contrast on this nonterminal (preventing rank-dropping backoff
    // in sample_resilient_city while preserving every boundary port of rank k).
    out.rules[ri].has_lifeline_redundancy = false;

    hrg::HRGRule rc = r;
    rc.id = static_cast<std::uint32_t>(out.rules.size());
    for (const auto& e : added) rc.terminal_edges.push_back(e);
    std::sort(rc.terminal_edges.begin(), rc.terminal_edges.end(),
              [](const hrg::HRGEdge& a, const hrg::HRGEdge& b) {
                if (a.u != b.u) return a.u < b.u;
                if (a.v != b.v) return a.v < b.v;
                return static_cast<std::uint8_t>(a.kind) < static_cast<std::uint8_t>(b.kind);
              });
    rc.has_positive_ricci_bridge = true;
    rc.has_cross_type_triad = true;
    rc.is_dendritic_cut_rule = false;
    rc.has_lifeline_redundancy = true;
    rc.canonical_key += "|CONSTRUCTIVE_BRIDGE";

    out.rules.push_back(std::move(rc));
    if (r.lhs_nonterminal < out.rules_by_nt.size()) {
      out.rules_by_nt[r.lhs_nonterminal].push_back(out.rules.back().id);
    }
  }

  // Renormalize Chi-Geman probabilities per nonterminal.
  for (std::size_t nid = 0; nid < out.rules_by_nt.size(); ++nid) {
    const auto& rids = out.rules_by_nt[nid];
    double sum_c = 0.0;
    for (std::uint32_t rid : rids) sum_c += static_cast<double>(std::max<std::size_t>(1, out.rules[rid].count));
    if (sum_c > 0.0) {
      for (std::uint32_t rid : rids) {
        out.rules[rid].probability =
            static_cast<double>(std::max<std::size_t>(1, out.rules[rid].count)) / sum_c;
      }
    }
  }
  return out;
}

struct PairedMetricTest {
  double delta_mean = 0.0;
  double wilcoxon_p = 1.0;
  double sign_flip_perm_p = 1.0;
};

struct ExtendedCohortSummary {
  hrg::CohortSummary summary{};
  std::array<double, hrg::TypeLattice::kLevel1Count> mean_l1_proportions{};
  std::vector<double> samples_r_targeted;
  std::vector<double> samples_r_random;
  std::vector<double> samples_pc;
  std::vector<double> samples_gmcc;
  std::vector<double> samples_lifeline;
};

struct ExtendedCausalAblationReport {
  std::string city_id;
  std::string tier_name;
  FullFirewallReport firewall{};
  std::size_t n_samples = 0;
  std::size_t target_nodes = 0;
  bool constructive_injection_used = false;
  ExtendedCohortSummary baseline{};
  ExtendedCohortSummary constructive_boost{};
  ExtendedCohortSummary bridge_ablated{};

  // Paired statistical comparisons:
  // (1) Constructive minus Baseline, (2) Baseline minus Bridge-Ablated,
  // (3) Constructive minus Bridge-Ablated.
  PairedMetricTest const_vs_base_r_targ{};
  PairedMetricTest const_vs_base_pc{};
  PairedMetricTest const_vs_base_gmcc{};
  PairedMetricTest const_vs_base_lifeline{};

  PairedMetricTest base_vs_abl_r_targ{};
  PairedMetricTest base_vs_abl_pc{};
  PairedMetricTest base_vs_abl_gmcc{};
  PairedMetricTest base_vs_abl_lifeline{};

  PairedMetricTest const_vs_abl_r_targ{};
  PairedMetricTest const_vs_abl_pc{};
  PairedMetricTest const_vs_abl_gmcc{};
  PairedMetricTest const_vs_abl_lifeline{};

  // Total variation distance between constructive and baseline L1 urban-type histograms.
  double l1_type_tv_distance = 0.0;
};

inline ExtendedCausalAblationReport run_extended_causal_rule_ablation(
    const hrg::TypedHRG& grammar,
    const std::string& city_id = "",
    const std::string& tier_name = "",
    std::uint64_t seed = 101,
    std::size_t n_samples = 12,
    std::size_t target_nodes = 0,
    bool inject_constructive_rules = true,
    hrg::PurposeMode purpose = hrg::PurposeMode::PreventiveUrbanDesign,
    const std::vector<std::string>& schema_attributes = {}) {
  ExtendedCausalAblationReport rep{};
  rep.city_id = city_id;
  rep.tier_name = tier_name;
  rep.firewall = evaluate_full_firewall(purpose, schema_attributes);
  if (!rep.firewall.admitted || n_samples == 0 || grammar.rules.empty()) return rep;

  const std::size_t tnodes =
      target_nodes > 0 ? target_nodes : std::max<std::size_t>(24, grammar.source_node_count);
  rep.n_samples = n_samples;
  rep.target_nodes = tnodes;
  rep.constructive_injection_used = inject_constructive_rules;

  const hrg::TypedHRG constructive_grammar =
      inject_constructive_rules ? augment_grammar_with_constructive_rules(grammar) : grammar;

  auto eval_cond = [&](const hrg::TypedHRG& gr_use,
                       double bridge_boost,
                       double dend_penalty,
                       double life_boost,
                       bool ablate) -> ExtendedCohortSummary {
    ExtendedCohortSummary out{};
    out.samples_r_targeted.assign(n_samples, 0.0);
    out.samples_r_random.assign(n_samples, 0.0);
    out.samples_pc.assign(n_samples, 0.0);
    out.samples_gmcc.assign(n_samples, 0.0);
    out.samples_lifeline.assign(n_samples, 0.0);
    std::vector<double> slot_nodes(n_samples, 0.0);
    std::vector<double> slot_edges(n_samples, 0.0);
    std::vector<std::array<double, hrg::TypeLattice::kLevel1Count>> slot_l1(n_samples);

#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
    for (std::ptrdiff_t si = 0; si < static_cast<std::ptrdiff_t>(n_samples); ++si) {
      const std::size_t s = static_cast<std::size_t>(si);
      hrg::ProceduralOptions po{};
      po.seed = seed + static_cast<std::uint64_t>(s) * 1009ULL;
      po.target_nodes = tnodes;
      po.bridge_boost = bridge_boost;
      po.dendritic_penalty = dend_penalty;
      po.lifeline_boost = life_boost;
      po.purpose = purpose;
      po.ablate_positive_ricci_bridges = ablate;

      const hrg::ProceduralResult pr = hrg::sample_resilient_city(gr_use, po);
      const hrg::TypedGraph& cg = pr.graph;
      slot_nodes[s] = static_cast<double>(cg.node_count());
      slot_edges[s] = static_cast<double>(cg.edge_count());

      const auto hist = cg.l1_histogram();
      const double denom = static_cast<double>(std::max<std::size_t>(1, cg.node_count()));
      for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
        slot_l1[s][f] = static_cast<double>(hist[f]) / denom;
      }

      const std::uint64_t eval_seed = seed + static_cast<std::uint64_t>(s) * 7919ULL + 17ULL;
      out.samples_r_targeted[s] = hrg::schneider_r_targeted(cg);
      out.samples_r_random[s] = hrg::schneider_r_random(cg, eval_seed ^ 0x101ULL, 10);
      out.samples_pc[s] = hrg::percolation_thresholds(cg, eval_seed ^ 0x202ULL, 12).bond_pc;
      const double gm_r = hrg::gmcc_survival(cg, 0.20, false, eval_seed ^ 0x303ULL, 10);
      const double gm_t = hrg::gmcc_survival(cg, 0.20, true, eval_seed ^ 0x404ULL, 1);
      out.samples_gmcc[s] = 0.5 * (gm_r + gm_t);
      out.samples_lifeline[s] =
          hrg::lifeline_reachability_under_shock(cg, 0.15, eval_seed ^ 0x505ULL, 10);
    }

    // Sequential deterministic reduction over sample slots.
    double sum_n = 0.0, sum_e = 0.0;
    for (std::size_t s = 0; s < n_samples; ++s) {
      sum_n += slot_nodes[s];
      sum_e += slot_edges[s];
      for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
        out.mean_l1_proportions[f] += slot_l1[s][f];
      }
    }
    const double inv_n = 1.0 / static_cast<double>(n_samples);
    out.summary.mean_nodes = sum_n * inv_n;
    out.summary.mean_edges = sum_e * inv_n;
    for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
      out.mean_l1_proportions[f] *= inv_n;
    }

    std::tie(out.summary.schneider_r_targeted_mean, out.summary.schneider_r_targeted_std) =
        detail::mean_and_sd(out.samples_r_targeted);
    std::tie(out.summary.schneider_r_random_mean, out.summary.schneider_r_random_std) =
        detail::mean_and_sd(out.samples_r_random);
    std::tie(out.summary.percolation_pc_mean, out.summary.percolation_pc_std) =
        detail::mean_and_sd(out.samples_pc);
    std::tie(out.summary.gmcc_survival_mean, out.summary.gmcc_survival_std) =
        detail::mean_and_sd(out.samples_gmcc);
    std::tie(out.summary.lifeline_reach_mean, out.summary.lifeline_reach_std) =
        detail::mean_and_sd(out.samples_lifeline);
    return out;
  };

  rep.baseline = eval_cond(grammar, 0.0, 0.0, 0.0, false);
  rep.constructive_boost = eval_cond(constructive_grammar, 2.5, 2.5, 2.0, false);
  rep.bridge_ablated = eval_cond(grammar, -2.5, -2.5, -2.0, true);

  auto paired_test = [&](const std::vector<double>& a,
                         const std::vector<double>& b,
                         std::uint64_t salt) -> PairedMetricTest {
    PairedMetricTest pt{};
    const auto [ma, sda] = detail::mean_and_sd(a);
    const auto [mb, sdb] = detail::mean_and_sd(b);
    (void)sda;
    (void)sdb;
    pt.delta_mean = ma - mb;
    pt.wilcoxon_p = detail::wilcoxon_signed_rank_p(a, b);
    pt.sign_flip_perm_p = detail::paired_sign_flip_p(a, b, seed ^ salt, 2000);
    return pt;
  };

  rep.const_vs_base_r_targ = paired_test(
      rep.constructive_boost.samples_r_targeted, rep.baseline.samples_r_targeted, 0xA101ULL);
  rep.const_vs_base_pc = paired_test(
      rep.constructive_boost.samples_pc, rep.baseline.samples_pc, 0xA102ULL);
  rep.const_vs_base_gmcc = paired_test(
      rep.constructive_boost.samples_gmcc, rep.baseline.samples_gmcc, 0xA103ULL);
  rep.const_vs_base_lifeline = paired_test(
      rep.constructive_boost.samples_lifeline, rep.baseline.samples_lifeline, 0xA104ULL);

  rep.base_vs_abl_r_targ = paired_test(
      rep.baseline.samples_r_targeted, rep.bridge_ablated.samples_r_targeted, 0xB101ULL);
  rep.base_vs_abl_pc = paired_test(
      rep.baseline.samples_pc, rep.bridge_ablated.samples_pc, 0xB102ULL);
  rep.base_vs_abl_gmcc = paired_test(
      rep.baseline.samples_gmcc, rep.bridge_ablated.samples_gmcc, 0xB103ULL);
  rep.base_vs_abl_lifeline = paired_test(
      rep.baseline.samples_lifeline, rep.bridge_ablated.samples_lifeline, 0xB104ULL);

  rep.const_vs_abl_r_targ = paired_test(
      rep.constructive_boost.samples_r_targeted, rep.bridge_ablated.samples_r_targeted, 0xC101ULL);
  rep.const_vs_abl_pc = paired_test(
      rep.constructive_boost.samples_pc, rep.bridge_ablated.samples_pc, 0xC102ULL);
  rep.const_vs_abl_gmcc = paired_test(
      rep.constructive_boost.samples_gmcc, rep.bridge_ablated.samples_gmcc, 0xC103ULL);
  rep.const_vs_abl_lifeline = paired_test(
      rep.constructive_boost.samples_lifeline, rep.bridge_ablated.samples_lifeline, 0xC104ULL);

  double tv = 0.0;
  for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
    tv += std::fabs(rep.constructive_boost.mean_l1_proportions[f] -
                    rep.baseline.mean_l1_proportions[f]);
  }
  rep.l1_type_tv_distance = 0.5 * tv;

  return rep;
}

inline Json extended_ablation_to_json(const ExtendedCausalAblationReport& rep) {
  auto cohort_to_json = [](const ExtendedCohortSummary& c) {
    Json j = Json::object();
    j.set("schneider_r_targeted_mean", detail::finite_or_null(c.summary.schneider_r_targeted_mean));
    j.set("schneider_r_targeted_std", detail::finite_or_null(c.summary.schneider_r_targeted_std));
    j.set("schneider_r_random_mean", detail::finite_or_null(c.summary.schneider_r_random_mean));
    j.set("schneider_r_random_std", detail::finite_or_null(c.summary.schneider_r_random_std));
    j.set("percolation_pc_mean", detail::finite_or_null(c.summary.percolation_pc_mean));
    j.set("percolation_pc_std", detail::finite_or_null(c.summary.percolation_pc_std));
    j.set("gmcc_survival_mean", detail::finite_or_null(c.summary.gmcc_survival_mean));
    j.set("gmcc_survival_std", detail::finite_or_null(c.summary.gmcc_survival_std));
    j.set("lifeline_reach_mean", detail::finite_or_null(c.summary.lifeline_reach_mean));
    j.set("lifeline_reach_std", detail::finite_or_null(c.summary.lifeline_reach_std));
    j.set("mean_nodes", detail::finite_or_null(c.summary.mean_nodes));
    j.set("mean_edges", detail::finite_or_null(c.summary.mean_edges));
    Json l1 = Json::object();
    for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
      l1.set(hrg::TypeLattice::family_name(static_cast<hrg::Level1Family>(f)),
             detail::finite_or_null(c.mean_l1_proportions[f]));
    }
    j.set("l1_proportions", std::move(l1));
    return j;
  };
  auto test_to_json = [](const PairedMetricTest& t) {
    Json j = Json::object();
    j.set("delta_mean", detail::finite_or_null(t.delta_mean));
    j.set("wilcoxon_p", detail::finite_or_null(t.wilcoxon_p));
    j.set("sign_flip_perm_p", detail::finite_or_null(t.sign_flip_perm_p));
    return j;
  };

  Json out = Json::object();
  if (!rep.city_id.empty()) out.set("city_id", Json(rep.city_id));
  if (!rep.tier_name.empty()) out.set("tier_name", Json(rep.tier_name));
  out.set("ok", Json(rep.firewall.admitted));
  out.set("admitted", Json(rep.firewall.admitted));
  out.set("firewall", firewall_report_to_json(rep.firewall));
  if (!rep.firewall.admitted) return out;

  out.set("n_samples", Json(static_cast<double>(rep.n_samples)));
  out.set("target_nodes", Json(static_cast<double>(rep.target_nodes)));
  out.set("constructive_injection_used", Json(rep.constructive_injection_used));
  out.set("baseline", cohort_to_json(rep.baseline));
  out.set("constructive_boost", cohort_to_json(rep.constructive_boost));
  out.set("bridge_ablated", cohort_to_json(rep.bridge_ablated));

  Json c_vs_b = Json::object();
  c_vs_b.set("schneider_r_targeted", test_to_json(rep.const_vs_base_r_targ));
  c_vs_b.set("percolation_pc", test_to_json(rep.const_vs_base_pc));
  c_vs_b.set("gmcc_survival", test_to_json(rep.const_vs_base_gmcc));
  c_vs_b.set("lifeline_reach", test_to_json(rep.const_vs_base_lifeline));
  out.set("constructive_vs_baseline", std::move(c_vs_b));

  Json b_vs_a = Json::object();
  b_vs_a.set("schneider_r_targeted", test_to_json(rep.base_vs_abl_r_targ));
  b_vs_a.set("percolation_pc", test_to_json(rep.base_vs_abl_pc));
  b_vs_a.set("gmcc_survival", test_to_json(rep.base_vs_abl_gmcc));
  b_vs_a.set("lifeline_reach", test_to_json(rep.base_vs_abl_lifeline));
  out.set("baseline_vs_ablated", std::move(b_vs_a));

  Json c_vs_a = Json::object();
  c_vs_a.set("schneider_r_targeted", test_to_json(rep.const_vs_abl_r_targ));
  c_vs_a.set("percolation_pc", test_to_json(rep.const_vs_abl_pc));
  c_vs_a.set("gmcc_survival", test_to_json(rep.const_vs_abl_gmcc));
  c_vs_a.set("lifeline_reach", test_to_json(rep.const_vs_abl_lifeline));
  out.set("constructive_vs_ablated", std::move(c_vs_a));

  out.set("l1_type_tv_distance_constructive_vs_baseline",
          detail::finite_or_null(rep.l1_type_tv_distance));
  return out;
}

struct CohortAblationReport {
  FullFirewallReport firewall{};
  std::vector<ExtendedCausalAblationReport> city_reports;
};

// Runs matched-seed causal rule ablation & constructive procedural synthesis across
// representative High-Resilience (tier 2), Transitional (tier 1), and Structurally
// Fragile (tier 0) city grammars (up to `max_per_tier` representative cities per tier).
inline CohortAblationReport run_cohort_causal_ablation_and_design(
    const std::vector<CityMultiResolutionAnalysis>& analyses,
    const std::vector<int>& tier_labels,
    std::uint64_t seed = 20261202ULL,
    std::size_t n_samples = 20,
    std::size_t target_nodes = 0,
    std::size_t max_per_tier = 2,
    hrg::PurposeMode purpose = hrg::PurposeMode::PreventiveUrbanDesign,
    const std::vector<std::string>& schema_attributes = {}) {
  CohortAblationReport rep{};
  rep.firewall = evaluate_full_firewall(purpose, schema_attributes);
  if (!rep.firewall.admitted || analyses.empty()) return rep;

  auto tier_label_str = [](int t) -> std::string {
    if (t == 2) return "High Resilience";
    if (t == 0) return "Structurally Fragile";
    return "Transitional";
  };

  // Deterministically select up to `max_per_tier` cities per tier (2, 1, 0).
  std::vector<std::size_t> selected;
  for (int t : {2, 1, 0}) {
    std::size_t picked = 0;
    for (std::size_t i = 0; i < analyses.size() && picked < max_per_tier; ++i) {
      const int ti = i < tier_labels.size() ? tier_labels[i] : 1;
      if (ti == t) {
        selected.push_back(i);
        ++picked;
      }
    }
  }
  if (selected.empty()) {
    for (std::size_t i = 0; i < std::min<std::size_t>(analyses.size(), max_per_tier * 3); ++i) {
      selected.push_back(i);
    }
  }

  rep.city_reports.resize(selected.size());
  for (std::size_t k = 0; k < selected.size(); ++k) {
    const std::size_t idx = selected[k];
    const int ti = idx < tier_labels.size() ? tier_labels[idx] : 1;
    const std::size_t tgt = target_nodes > 0
                                ? target_nodes
                                : std::clamp<std::size_t>(analyses[idx].baselines.node_count, 32, 128);
    rep.city_reports[k] = run_extended_causal_rule_ablation(
        analyses[idx].levels[0].grammar,
        analyses[idx].city_id,
        tier_label_str(ti),
        seed ^ (0x51A70000ULL + static_cast<std::uint64_t>(k) * 4099ULL),
        n_samples,
        tgt,
        true,
        purpose,
        schema_attributes);
  }
  return rep;
}

// ============================================================================
// 9. External City Resilience Partial-Order Ledger Parser
// ============================================================================

struct LedgerCityRecord {
  std::string city_id;
  std::string city_name;
  std::string region;
  int tier = 1;  // 0 = Structurally Fragile, 1 = Transitional, 2 = High Resilience
  std::string tier_name = "Transitional";
};

struct CityResilienceLedger {
  std::vector<LedgerCityRecord> cities;
  std::unordered_map<std::string, std::size_t> id_to_index;
  std::vector<std::pair<std::size_t, std::size_t>> strict_pairs;
  std::vector<std::pair<std::size_t, std::size_t>> majority_pairs;
};

inline int parse_tier_label(const Json& v) {
  if (v.is_number()) {
    const int ti = static_cast<int>(std::llround(v.as_number()));
    return std::clamp(ti, 0, 2);
  }
  if (v.is_string()) {
    const std::string low = detail::to_lower_ascii(v.as_string());
    if (low.find("high") != std::string::npos) return 2;
    if (low.find("fragil") != std::string::npos || low.find("low") != std::string::npos) return 0;
  }
  return 1;
}

inline CityResilienceLedger parse_city_resilience_ledger(const Json& lj) {
  if (!lj.is_object()) throw std::invalid_argument("ledger must be a JSON object");
  CityResilienceLedger out{};

  if (const Json* cities_p = lj.find("cities"); cities_p && cities_p->is_array()) {
    for (const auto& cj : cities_p->as_array()) {
      if (!cj.is_object()) continue;
      LedgerCityRecord rec{};
      rec.city_id = cj["city_id"].text();
      if (rec.city_id.empty()) continue;
      rec.city_name = cj.has("city_name") ? cj["city_name"].text(rec.city_id) : rec.city_id;
      if (cj.has("unsd_sdg_region_8")) rec.region = cj["unsd_sdg_region_8"].text("Unknown");
      else if (cj.has("region")) rec.region = cj["region"].text("Unknown");
      else rec.region = "Unknown";

      if (cj.has("poset_profile") && cj["poset_profile"].is_object() &&
          cj["poset_profile"].has("resilience_tier_3class")) {
        rec.tier = parse_tier_label(cj["poset_profile"]["resilience_tier_3class"]);
        rec.tier_name = cj["poset_profile"]["resilience_tier_3class"].text("Transitional");
      } else if (cj.has("tier")) {
        rec.tier = parse_tier_label(cj["tier"]);
        rec.tier_name = (rec.tier == 2) ? "High Resilience"
                                        : (rec.tier == 0 ? "Structurally Fragile" : "Transitional");
      }
      out.id_to_index[rec.city_id] = out.cities.size();
      out.cities.push_back(std::move(rec));
    }
  }

  if (const Json* pr_p = lj.find("pairwise_relations_all_780"); pr_p && pr_p->is_array()) {
    for (const auto& pj : pr_p->as_array()) {
      if (!pj.is_object()) continue;
      const std::string ca = pj["city_a"].text();
      const std::string cb = pj["city_b"].text();
      const auto ia = out.id_to_index.find(ca);
      const auto ib = out.id_to_index.find(cb);
      if (ia == out.id_to_index.end() || ib == out.id_to_index.end()) continue;

      if (const Json* sw = pj.find("strict_winner"); sw && sw->is_string() && !sw->as_string().empty()) {
        const std::string w = sw->as_string();
        if (w == ca) out.strict_pairs.push_back({ia->second, ib->second});
        else if (w == cb) out.strict_pairs.push_back({ib->second, ia->second});
      }
      if (const Json* mw = pj.find("majority_winner"); mw && mw->is_string() && !mw->as_string().empty()) {
        const std::string w = mw->as_string();
        if (w == ca) out.majority_pairs.push_back({ia->second, ib->second});
        else if (w == cb) out.majority_pairs.push_back({ib->second, ia->second});
      }
    }
  }
  return out;
}

// ============================================================================
// 10. JSON Engine Request Dispatcher (6 Operations for api/urban-graph-grammar)
// ============================================================================

inline std::vector<std::string> extract_request_attributes(const Json& req) {
  std::vector<std::string> attrs;
  if (const Json* ap = req.find("attributes"); ap && ap->is_array()) {
    for (const auto& a : ap->as_array()) {
      if (a.is_string()) attrs.push_back(a.as_string());
    }
  }
  return attrs;
}

inline Json op_audit_urban_firewall(const Json& req) {
  const std::string pm = req.has("purpose_mode") ? req["purpose_mode"].text("PreventiveUrbanDesign")
                                                 : "PreventiveUrbanDesign";
  const auto attrs = extract_request_attributes(req);
  const bool full_suite = detail::opt_bool(req, "full_suite", false);

  const FullFirewallReport fw = evaluate_full_firewall(pm, attrs);
  Json out = firewall_report_to_json(fw);
  out.set("ok", Json(true));

  if (full_suite) {
    Json verdicts = Json::array();
    std::size_t n_adm = 0, n_ref = 0;
    for (hrg::PurposeMode mode : kAllPurposeModes) {
      const auto fv = evaluate_full_firewall(mode, attrs);
      if (fv.admitted) ++n_adm;
      else ++n_ref;
      verdicts.push(firewall_report_to_json(fv));
    }
    out.set("n_admitted", Json(static_cast<double>(n_adm)));
    out.set("n_refused", Json(static_cast<double>(n_ref)));
    out.set("verdicts", std::move(verdicts));
  }
  return out;
}

inline Json op_induce_city_hrg(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("DiagnosticResilienceAudit")
                              : "DiagnosticResilienceAudit";
  auto attrs = extract_request_attributes(req);
  const Json* gp = req.find("graph");
  if (!gp) throw std::invalid_argument("induce_city_hrg requires 'graph'");
  const ParsedCityGraph parsed = parse_typed_graph_from_json(*gp);
  attrs.insert(attrs.end(), parsed.schema_attributes.begin(), parsed.schema_attributes.end());

  const FullFirewallReport fw = evaluate_full_firewall(pm, attrs);
  if (!fw.admitted) {
    Json ref = firewall_report_to_json(fw);
    ref.set("ok", Json(false));
    ref.set("firewall", firewall_report_to_json(fw));
    return ref;
  }

  const bool multires = detail::opt_bool(req, "multiresolution", false);
  const std::size_t max_leaf = std::max<std::size_t>(1, detail::opt_size_t(req, "max_leaf_size", 5));
  const bool verify_replay = detail::opt_bool(req, "verify_replay", true);
  const bool include_rules = detail::opt_bool(req, "include_rules", false);

  if (multires) {
    MultiResolutionOptions mopt{};
    mopt.max_leaf_size = max_leaf;
    mopt.seed = detail::opt_u64(req, "seed", 20261202ULL);
    mopt.mc_trials = std::max<std::size_t>(4, detail::opt_size_t(req, "mc_trials", 8));
    mopt.verify_replay = verify_replay;
    mopt.compute_null_kl = detail::opt_bool(req, "compute_null_kl", false);
    mopt.effective_radius_m = parsed.effective_radius_m;

    const auto mr = analyze_city_multiresolution(parsed.graph, parsed.city_id, mopt);
    Json out = Json::object();
    out.set("ok", Json(true));
    out.set("admitted", Json(true));
    out.set("city_id", Json(parsed.city_id));
    out.set("firewall", firewall_report_to_json(fw));
    out.set("baselines", static_baselines_to_json(mr.baselines));
    out.set("holonomy", holonomy_to_json(mr.holonomy));
    Json lvls = Json::object();
    lvls.set("L1", hrg_summary_to_json(mr.levels[0], mr.lossless_replay_ok[0], include_rules));
    lvls.set("L2", hrg_summary_to_json(mr.levels[1], mr.lossless_replay_ok[1], include_rules));
    lvls.set("L3", hrg_summary_to_json(mr.levels[2], mr.lossless_replay_ok[2], include_rules));
    out.set("levels", std::move(lvls));
    out.set("all_levels_lossless",
            Json(mr.lossless_replay_ok[0] && mr.lossless_replay_ok[1] && mr.lossless_replay_ok[2]));
    return out;
  }

  const int level = std::clamp<int>(static_cast<int>(detail::opt_size_t(req, "level", 1)), 1, 3);
  hrg::InductionOptions iopt{};
  iopt.level = level;
  iopt.max_leaf_size = max_leaf;
  const hrg::TypedHRGResult induced = hrg::induce_typed_hrg(parsed.graph, iopt);
  bool replay_ok = false;
  if (verify_replay) {
    replay_ok = hrg::replay_derivation(induced).equals_typed(parsed.graph, level);
  }
  Json out = hrg_summary_to_json(induced, replay_ok, include_rules);
  out.set("ok", Json(true));
  out.set("admitted", Json(true));
  out.set("city_id", Json(parsed.city_id));
  out.set("firewall", firewall_report_to_json(fw));
  return out;
}

inline Json op_extract_derivation_features(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("DiagnosticResilienceAudit")
                              : "DiagnosticResilienceAudit";
  auto attrs = extract_request_attributes(req);
  const Json* gp = req.find("graph");
  if (!gp) throw std::invalid_argument("extract_derivation_features requires 'graph'");
  const ParsedCityGraph parsed = parse_typed_graph_from_json(*gp);
  attrs.insert(attrs.end(), parsed.schema_attributes.begin(), parsed.schema_attributes.end());

  const FullFirewallReport fw = evaluate_full_firewall(pm, attrs);
  if (!fw.admitted) {
    Json ref = firewall_report_to_json(fw);
    ref.set("ok", Json(false));
    ref.set("firewall", firewall_report_to_json(fw));
    return ref;
  }

  const bool multires = detail::opt_bool(req, "multiresolution", true);
  const int level = std::clamp<int>(static_cast<int>(detail::opt_size_t(req, "level", 1)), 1, 3);
  MultiResolutionOptions mopt{};
  mopt.max_leaf_size = std::max<std::size_t>(1, detail::opt_size_t(req, "max_leaf_size", 5));
  mopt.seed = detail::opt_u64(req, "seed", 20261202ULL);
  mopt.mc_trials = std::max<std::size_t>(4, detail::opt_size_t(req, "mc_trials", 12));
  mopt.max_trajectory_stages =
      std::max<std::size_t>(2, detail::opt_size_t(req, "max_trajectory_stages", 8));
  mopt.compute_null_kl = detail::opt_bool(req, "compute_null_kl", true);
  mopt.verify_replay = detail::opt_bool(req, "verify_replay", true);
  mopt.effective_radius_m = detail::opt_finite_number(req, "effective_radius_m", parsed.effective_radius_m);

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("admitted", Json(true));
  out.set("city_id", Json(parsed.city_id));
  out.set("firewall", firewall_report_to_json(fw));

  if (multires) {
    const auto mr = analyze_city_multiresolution(parsed.graph, parsed.city_id, mopt);
    const std::size_t lidx = static_cast<std::size_t>(level - 1);
    out.set("level", Json(static_cast<double>(level)));
    out.set("lossless_replay_verified", Json(mr.lossless_replay_ok[lidx]));
    out.set("all_levels_lossless",
            Json(mr.lossless_replay_ok[0] && mr.lossless_replay_ok[1] && mr.lossless_replay_ok[2]));
    out.set("features", derivation_features_to_json(mr.features[lidx]));
    out.set("feature_names", Json(canonical_city_feature_names()));
    out.set("feature_families", Json(canonical_city_feature_families()));
    out.set("canonical_feature_vector", Json(extract_canonical_feature_row(mr, level)));
    out.set("baselines", static_baselines_to_json(mr.baselines));
    out.set("holonomy", holonomy_to_json(mr.holonomy));
    Json lvls = Json::object();
    for (int l = 1; l <= 3; ++l) {
      const std::size_t i = static_cast<std::size_t>(l - 1);
      Json lj = hrg_summary_to_json(mr.levels[i], mr.lossless_replay_ok[i], false);
      lj.set("features", derivation_features_to_json(mr.features[i]));
      lvls.set("L" + std::to_string(l), std::move(lj));
    }
    out.set("levels", std::move(lvls));
    return out;
  }

  hrg::InductionOptions iopt{};
  iopt.level = level;
  iopt.max_leaf_size = mopt.max_leaf_size;
  const hrg::TypedHRGResult induced = hrg::induce_typed_hrg(parsed.graph, iopt);
  const bool rep_ok =
      mopt.verify_replay ? hrg::replay_derivation(induced).equals_typed(parsed.graph, level) : false;
  hrg::FeatureOptions fopt{};
  fopt.seed = mopt.seed;
  fopt.mc_trials = mopt.mc_trials;
  fopt.max_trajectory_stages = mopt.max_trajectory_stages;
  fopt.compute_null_kl = mopt.compute_null_kl;
  const auto fv = hrg::extract_derivation_features(parsed.graph, induced, fopt);
  const auto hol = compute_urban_cascade_holonomy(
      parsed.graph, induced, mopt.seed ^ 0x55AA55AAULL, std::max<std::size_t>(4, mopt.mc_trials / 2));
  const auto base = compute_static_baselines(parsed.graph, mopt.effective_radius_m);

  out.set("level", Json(static_cast<double>(level)));
  out.set("lossless_replay_verified", Json(rep_ok));
  out.set("features", derivation_features_to_json(fv));
  out.set("baselines", static_baselines_to_json(base));
  out.set("holonomy", holonomy_to_json(hol));
  return out;
}

inline Json op_score_partial_order_features(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("DiagnosticResilienceAudit")
                              : "DiagnosticResilienceAudit";
  auto attrs = extract_request_attributes(req);

  PartialOrderEvalInput in{};
  if (const Json* fnp = req.find("feature_names"); fnp && fnp->is_array()) {
    for (const auto& s : fnp->as_array()) {
      in.feature_names.push_back(s.text());
      attrs.push_back(s.text());
    }
  }
  if (const Json* ffp = req.find("feature_families"); ffp && ffp->is_array()) {
    for (const auto& f : ffp->as_array()) {
      in.feature_families.push_back(
          static_cast<int>(std::llround(detail::require_finite_number(f, "feature_families"))));
    }
  }

  const FullFirewallReport fw = evaluate_full_firewall(pm, attrs);
  if (!fw.admitted) {
    Json ref = firewall_report_to_json(fw);
    ref.set("ok", Json(false));
    ref.set("firewall", firewall_report_to_json(fw));
    return ref;
  }

  std::unordered_map<std::string, std::size_t> id_to_idx;

  if (const Json* cities_p = req.find("cities"); cities_p && cities_p->is_array()) {
    const auto& carr = cities_p->as_array();
    // If feature_names empty and cities[0].features is an object, derive feature names from keys.
    if (in.feature_names.empty() && !carr.empty() && carr[0].is_object() &&
        carr[0].has("features") && carr[0]["features"].is_object()) {
      for (const auto& kv : carr[0]["features"].as_object()) {
        in.feature_names.push_back(kv.first);
        if (hrg::has_prohibited_attribute_name(kv.first)) {
          auto fw2 = evaluate_full_firewall(pm, {kv.first});
          Json ref = firewall_report_to_json(fw2);
          ref.set("ok", Json(false));
          ref.set("firewall", firewall_report_to_json(fw2));
          return ref;
        }
      }
    }
    for (std::size_t i = 0; i < carr.size(); ++i) {
      const Json& cj = carr[i];
      if (!cj.is_object()) throw std::invalid_argument("cities entries must be objects");
      const std::string cid = cj.has("city_id") ? cj["city_id"].text("city_" + std::to_string(i))
                                                : ("city_" + std::to_string(i));
      id_to_idx[cid] = i;
      in.city_ids.push_back(cid);
      const std::string reg = cj.has("unsd_sdg_region_8")
                                  ? cj["unsd_sdg_region_8"].text("Unknown")
                                  : (cj.has("region") ? cj["region"].text("Unknown") : "Unknown");
      in.regions.push_back(reg);
      in.tier_labels.push_back(cj.has("tier") ? parse_tier_label(cj["tier"]) : 1);

      std::vector<double> row;
      if (const Json* fp = cj.find("features"); fp && fp->is_array()) {
        for (const auto& v : fp->as_array()) {
          row.push_back(detail::require_finite_number(v, "city.features"));
        }
      } else if (fp && fp->is_object()) {
        for (const auto& fn : in.feature_names) {
          row.push_back(detail::opt_finite_number(*fp, fn.c_str(), 0.0));
        }
      } else {
        throw std::invalid_argument("Each city requires 'features' array or object");
      }
      in.X.push_back(std::move(row));

      std::array<double, 3> cf{0.0, 0.0, 600.0};
      if (const Json* cp = cj.find("confounds"); cp && cp->is_object()) {
        cf[0] = detail::opt_finite_number(*cp, "log_nodes", 0.0);
        cf[1] = detail::opt_finite_number(*cp, "log_edges", 0.0);
        cf[2] = detail::opt_finite_number(*cp, "effective_radius_m", 600.0);
      } else if (cp && cp->is_array() && cp->size() >= 3) {
        cf[0] = detail::require_finite_number((*cp)[0], "confounds[0]");
        cf[1] = detail::require_finite_number((*cp)[1], "confounds[1]");
        cf[2] = detail::require_finite_number((*cp)[2], "confounds[2]");
      } else {
        cf[0] = detail::opt_finite_number(cj, "log_nodes", 0.0);
        cf[1] = detail::opt_finite_number(cj, "log_edges", 0.0);
        cf[2] = detail::opt_finite_number(cj, "effective_radius_m", 600.0);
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
        r.push_back(detail::require_finite_number(v, "feature_matrix"));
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
                           ? parse_tier_label(req["tiers"][i])
                           : 1;
      in.tier_labels.push_back(tier);
      if (req.has("confounds") && req["confounds"].is_array() && i < req["confounds"].size() &&
          req["confounds"][i].is_array() && req["confounds"][i].size() >= 3) {
        in.confounds.push_back({
            detail::require_finite_number(req["confounds"][i][0], "confounds[0]"),
            detail::require_finite_number(req["confounds"][i][1], "confounds[1]"),
            detail::require_finite_number(req["confounds"][i][2], "confounds[2]")});
      } else {
        in.confounds.push_back({0.0, 0.0, 600.0});
      }
    }
  } else {
    throw std::invalid_argument("score_partial_order_features requires 'cities' or 'feature_matrix'");
  }

  const std::size_t M = in.X.size();
  const std::size_t P = M > 0 ? in.X[0].size() : 0;
  for (const auto& r : in.X) {
    if (r.size() != P) throw std::invalid_argument("All city feature rows must have equal length");
  }
  while (in.feature_names.size() < P) {
    in.feature_names.push_back("f_" + std::to_string(in.feature_names.size()));
  }
  while (in.feature_families.size() < P) {
    in.feature_families.push_back(1);
  }

  auto resolve_city = [&](const Json& v) -> std::size_t {
    if (v.is_number()) {
      const auto idx = static_cast<std::size_t>(std::llround(detail::require_finite_number(v, "pair_idx")));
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

  if (const Json* lp = req.find("ledger"); lp && lp->is_object()) {
    const auto led = parse_city_resilience_ledger(*lp);
    if (in.strict_pairs.empty()) {
      for (const auto& [wa, lb] : led.strict_pairs) {
        const auto ia = id_to_idx.find(led.cities[wa].city_id);
        const auto ib = id_to_idx.find(led.cities[lb].city_id);
        if (ia != id_to_idx.end() && ib != id_to_idx.end()) {
          in.strict_pairs.push_back({ia->second, ib->second});
        }
      }
    }
    if (in.majority_pairs.empty()) {
      for (const auto& [wa, lb] : led.majority_pairs) {
        const auto ia = id_to_idx.find(led.cities[wa].city_id);
        const auto ib = id_to_idx.find(led.cities[lb].city_id);
        if (ia != id_to_idx.end() && ib != id_to_idx.end()) {
          in.majority_pairs.push_back({ia->second, ib->second});
        }
      }
    }
  }

  if (const Json* pmp = req.find("preq_matrix"); pmp && pmp->is_array() && pmp->size() == M) {
    in.preq_matrix.assign(M, std::vector<double>(M, 0.0));
    for (std::size_t i = 0; i < M; ++i) {
      if (!(*pmp)[i].is_array() || (*pmp)[i].size() != M) {
        throw std::invalid_argument("preq_matrix must be M x M");
      }
      for (std::size_t j = 0; j < M; ++j) {
        in.preq_matrix[i][j] = detail::require_finite_number((*pmp)[i][j], "preq_matrix");
      }
    }
  }

  PartialOrderEvalConfig cfg{};
  cfg.seed = detail::opt_u64(req, "seed", 20261202ULL);
  cfg.n_permutations = detail::opt_size_t(req, "n_permutations", 500);
  cfg.l2_lambda = detail::opt_finite_number(req, "l2_lambda", 1.0);
  cfg.mrmr_max_k = std::max<std::size_t>(1, detail::opt_size_t(req, "mrmr_max_k", 8));
  cfg.n_cv_folds = std::max<std::size_t>(2, detail::opt_size_t(req, "n_cv_folds", 5));

  const auto rep = evaluate_partial_order_features(in, cfg);
  Json out = partial_order_report_to_json(rep);
  out.set("ok", Json(true));
  out.set("admitted", Json(true));
  out.set("firewall", firewall_report_to_json(fw));
  return out;
}

inline Json op_run_causal_rule_ablation(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("PreventiveUrbanDesign")
                              : "PreventiveUrbanDesign";
  auto attrs = extract_request_attributes(req);
  const Json* gp = req.find("graph");
  if (!gp) throw std::invalid_argument("run_causal_rule_ablation requires 'graph'");
  const ParsedCityGraph parsed = parse_typed_graph_from_json(*gp);
  attrs.insert(attrs.end(), parsed.schema_attributes.begin(), parsed.schema_attributes.end());

  const FullFirewallReport fw = evaluate_full_firewall(pm, attrs);
  if (!fw.admitted) {
    Json ref = firewall_report_to_json(fw);
    ref.set("ok", Json(false));
    ref.set("firewall", firewall_report_to_json(fw));
    return ref;
  }

  hrg::InductionOptions iopt{};
  iopt.level = std::clamp<int>(static_cast<int>(detail::opt_size_t(req, "level", 1)), 1, 3);
  iopt.max_leaf_size = std::max<std::size_t>(1, detail::opt_size_t(req, "max_leaf_size", 5));
  const hrg::TypedHRGResult induced = hrg::induce_typed_hrg(parsed.graph, iopt);

  const std::uint64_t seed = detail::opt_u64(req, "seed", 101ULL);
  const std::size_t n_samples = std::max<std::size_t>(1, detail::opt_size_t(req, "n_samples", 12));
  const std::size_t target_nodes = detail::opt_size_t(req, "target_nodes", 0);
  const bool inject_const = detail::opt_bool(req, "inject_constructive_rules", true);

  const auto rep = run_extended_causal_rule_ablation(
      induced.grammar, parsed.city_id, "", seed, n_samples, target_nodes, inject_const, fw.mode,
      attrs);
  return extended_ablation_to_json(rep);
}

inline Json op_sample_resilient_city(const Json& req) {
  const std::string pm =
      req.has("purpose_mode") ? req["purpose_mode"].text("PreventiveUrbanDesign")
                              : "PreventiveUrbanDesign";
  auto attrs = extract_request_attributes(req);
  const Json* gp = req.find("graph");
  if (!gp) throw std::invalid_argument("sample_resilient_city requires 'graph'");
  const ParsedCityGraph parsed = parse_typed_graph_from_json(*gp);
  attrs.insert(attrs.end(), parsed.schema_attributes.begin(), parsed.schema_attributes.end());

  const FullFirewallReport fw = evaluate_full_firewall(pm, attrs);
  if (!fw.admitted) {
    Json ref = firewall_report_to_json(fw);
    ref.set("ok", Json(false));
    ref.set("firewall", firewall_report_to_json(fw));
    return ref;
  }

  hrg::InductionOptions iopt{};
  iopt.level = std::clamp<int>(static_cast<int>(detail::opt_size_t(req, "level", 1)), 1, 3);
  iopt.max_leaf_size = std::max<std::size_t>(1, detail::opt_size_t(req, "max_leaf_size", 5));
  const hrg::TypedHRGResult induced = hrg::induce_typed_hrg(parsed.graph, iopt);

  const bool inject_const = detail::opt_bool(req, "inject_constructive_rules", false);
  const hrg::TypedHRG gr_use =
      inject_const ? augment_grammar_with_constructive_rules(induced.grammar) : induced.grammar;

  hrg::ProceduralOptions po{};
  po.seed = detail::opt_u64(req, "seed", 42ULL);
  po.target_nodes = std::max<std::size_t>(
      4, detail::opt_size_t(req, "target_nodes", std::max<std::size_t>(32, parsed.graph.node_count())));
  po.bridge_boost = detail::opt_finite_number(req, "bridge_boost", 0.0);
  po.dendritic_penalty = detail::opt_finite_number(req, "dendritic_penalty", 0.0);
  po.lifeline_boost = detail::opt_finite_number(req, "lifeline_boost", 0.0);
  po.max_depth = std::max<std::size_t>(2, detail::opt_size_t(req, "max_depth", 16));
  po.ablate_positive_ricci_bridges = detail::opt_bool(req, "ablate_positive_ricci_bridges", false);
  po.purpose = fw.mode;

  const hrg::ProceduralResult pr = hrg::sample_resilient_city(gr_use, po);
  const hrg::TypedGraph& cg = pr.graph;

  Json metrics = Json::object();
  metrics.set("node_count", Json(static_cast<double>(cg.node_count())));
  metrics.set("edge_count", Json(static_cast<double>(cg.edge_count())));
  metrics.set("schneider_r_targeted", detail::finite_or_null(hrg::schneider_r_targeted(cg)));
  metrics.set("schneider_r_random",
              detail::finite_or_null(hrg::schneider_r_random(cg, po.seed ^ 0x101ULL, 10)));
  metrics.set("percolation_pc",
              detail::finite_or_null(hrg::percolation_thresholds(cg, po.seed ^ 0x202ULL, 12).bond_pc));
  const double gm_r = hrg::gmcc_survival(cg, 0.20, false, po.seed ^ 0x303ULL, 10);
  const double gm_t = hrg::gmcc_survival(cg, 0.20, true, po.seed ^ 0x404ULL, 1);
  metrics.set("gmcc_survival", detail::finite_or_null(0.5 * (gm_r + gm_t)));
  metrics.set("lifeline_reach",
              detail::finite_or_null(
                  hrg::lifeline_reachability_under_shock(cg, 0.15, po.seed ^ 0x505ULL, 10)));
  metrics.set("mean_forman_ricci", detail::finite_or_null(hrg::mean_forman_ricci(cg)));
  const auto hist = cg.l1_histogram();
  const double denom = static_cast<double>(std::max<std::size_t>(1, cg.node_count()));
  Json l1 = Json::object();
  for (std::size_t f = 0; f < hrg::TypeLattice::kLevel1Count; ++f) {
    l1.set(hrg::TypeLattice::family_name(static_cast<hrg::Level1Family>(f)),
           detail::finite_or_null(static_cast<double>(hist[f]) / denom));
  }
  metrics.set("l1_proportions", std::move(l1));

  Json out = Json::object();
  out.set("ok", Json(true));
  out.set("admitted", Json(true));
  out.set("firewall", firewall_report_to_json(fw));
  out.set("rewrites", Json(static_cast<double>(pr.rewrites)));
  out.set("bridge_rules_applied", Json(static_cast<double>(pr.bridge_rules_applied)));
  out.set("dendritic_rules_applied", Json(static_cast<double>(pr.dendritic_rules_applied)));
  out.set("lifeline_rules_applied", Json(static_cast<double>(pr.lifeline_rules_applied)));
  out.set("truncated", Json(pr.truncated));
  out.set("metrics", std::move(metrics));
  if (detail::opt_bool(req, "include_graph", true)) {
    out.set("graph", serialize_typed_graph(cg));
  }
  return out;
}

inline Json answer(const Json& req) {
  if (!req.is_object()) throw std::invalid_argument("Request must be a JSON object");
  const std::string op = req["op"].text();
  if (op.empty()) throw std::invalid_argument("Missing non-empty 'op' field");

  if (op == "induce_city_hrg") return op_induce_city_hrg(req);
  if (op == "extract_derivation_features") return op_extract_derivation_features(req);
  if (op == "score_partial_order_features") return op_score_partial_order_features(req);
  if (op == "run_causal_rule_ablation") return op_run_causal_rule_ablation(req);
  if (op == "sample_resilient_city") return op_sample_resilient_city(req);
  if (op == "audit_urban_firewall") return op_audit_urban_firewall(req);

  throw std::invalid_argument("Unknown operation: " + op);
}

}  // namespace science::urban_graph_grammar
