// Multivariate Phase-Space Reconstruction & Strongly-Typed Multi-Objective Evolutionary
// Cascade-Marker Discovery Library for the Noetarium API (ADR 0198, Tiers 2 & 3).
//
// Directly composes pure C++20 foundations with zero upstream refactors:
//   - klimax::psr       (multivariate Takens embedding, RQA, Rosenstein FTLE, CCM,
//                        multivariate Prichard-Theiler IAAFT & block time-reversal
//                        surrogates, Stage B local tangent/SINDy/EDMD, classical CSD,
//                        Neutrality Declaration Section 3.6 Care-Ethics Firewall)
//   - klimax::cycles    (signed Levy area tensor, dominant plane winding rate,
//                        loop-conditioned secular drift, non-Hermitian Petermann factor)
//   - ploke::topalg     (exact Z/2 Vietoris-Rips persistent homology H0/H1, persistence
//                        entropy, exact Hungarian 1-Wasserstein persistence shift)
//   - heuresis::programs       (many-sorted Signature, Tree, ramped half-and-half,
//                               type-safe crossover & mutation operators)
//   - heuresis::multiobjective (Nsga2<Tree>, constrained dominance, rank & crowding)
//   - heuresis::diversity      (MapElites<Tree, Grid>, Archive<Tree, Grid>, QD-score)
//
// Strictly deterministic across single-threaded and OpenMP multi-threaded execution
// (bit-identical histories under OMP_NUM_THREADS=1 and OMP_NUM_THREADS=N) and supports
// atomic JSON checkpointing with bit-exact resume.

#pragma once

#include "json.hpp"

#include <heuresis/diversity/archive.hpp>
#include <heuresis/diversity/map_elites.hpp>
#include <heuresis/multiobjective/dominance.hpp>
#include <heuresis/multiobjective/indicators.hpp>
#include <heuresis/multiobjective/kernels.hpp>
#include <heuresis/multiobjective/nsga2.hpp>
#include <heuresis/programs/generation.hpp>
#include <heuresis/programs/operators.hpp>
#include <heuresis/programs/signature.hpp>
#include <heuresis/programs/trees.hpp>
#include <klimax/cycles.hpp>
#include <klimax/psr.hpp>
#include <ploke/topalg/topological_algebra.hpp>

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
#include <numbers>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace science::psr_discovery {

// ============================================================================
// Constants: 19 Dimensionless PSR Primitives Grouped into 5 Dynamical Families
// ============================================================================

inline constexpr std::size_t kNumPrimitives = 19;
inline constexpr std::size_t kNumFamilies = 5;
inline constexpr std::size_t kMaxTreeSize = 15;
inline constexpr std::size_t kMaxTreeDepth = 4;

inline constexpr std::array<const char*, kNumPrimitives> kPrimitiveNames = {
    "levy_area_norm",      // 0  [Family 0: Holonomy]
    "winding_rate",        // 1  [Family 0: Holonomy]
    "loop_secular_drift",  // 2  [Family 0: Holonomy]
    "petermann_nonnorm",   // 3  [Family 0: Holonomy]
    "rqa_det",             // 4  [Family 1: RQA]
    "rqa_lam",             // 5  [Family 1: RQA]
    "rqa_tt_norm",         // 6  [Family 1: RQA]
    "rqa_entr_norm",       // 7  [Family 1: RQA]
    "rqa_lam_drift",       // 8  [Family 1: RQA]
    "tda_h0_entropy",      // 9  [Family 2: TDA]
    "tda_h1_max_life",     // 10 [Family 2: TDA]
    "tda_h1_total_pers",   // 11 [Family 2: TDA]
    "tda_w1_shift",        // 12 [Family 2: TDA]
    "ftle_rosenstein",     // 13 [Family 3: CCM_FTLE]
    "ccm_conv_slope",      // 14 [Family 3: CCM_FTLE]
    "local_dim_ratio",     // 15 [Family 3: CCM_FTLE]
    "csd_max_ar1",         // 16 [Family 4: Classical_CSD]
    "csd_var_ratio",       // 17 [Family 4: Classical_CSD]
    "csd_max_skew"         // 18 [Family 4: Classical_CSD]
};

inline constexpr std::array<std::size_t, kNumPrimitives> kPrimitiveFamily = {
    0, 0, 0, 0,          // Holonomy
    1, 1, 1, 1, 1,       // RQA
    2, 2, 2, 2,          // TDA
    3, 3, 3,             // CCM_FTLE
    4, 4, 4              // Classical_CSD
};

inline constexpr std::array<const char*, kNumFamilies> kFamilyNames = {
    "Holonomy",
    "RQA",
    "TDA",
    "CCM_FTLE",
    "Classical_CSD"
};

inline constexpr std::array<const char*, 6> kStageBNames = {
    "tangent_spectral_radius",
    "tangent_non_normality",
    "sindy_residual_norm",
    "sindy_nonlinear_energy",
    "edmd_slow_eigenvalue",
    "edmd_spectral_gap"
};

// ============================================================================
// Internal Numerics, JSON Helpers & Section 3.6 Firewall Parsing
// ============================================================================

namespace detail {

inline double clamp_finite(double x, double lo, double hi, double fallback = 0.0) noexcept {
  if (!std::isfinite(x)) return fallback;
  return std::clamp(x, lo, hi);
}

inline Json finite_or_null(double x) {
  return std::isfinite(x) ? Json(x) : Json(nullptr);
}

inline std::string lower_copy(std::string s) {
  for (char& ch : s) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return s;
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
        std::string("science::psr_discovery: non-finite number for '") + field_name + "'");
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
        std::string("science::psr_discovery: invalid integer for '") + key + "'");
  }
  return static_cast<int>(num);
}

inline int json_int(const Json& obj, const char* key, int fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return parse_exact_int(v->as_number(), key);
}

inline std::uint64_t parse_exact_u64(double num, const char* key) {
  constexpr double kMaxExactInt = 9007199254740992.0;  // 2^53
  if (!std::isfinite(num) || num < 0.0 || num > kMaxExactInt || std::floor(num) != num) {
    throw std::invalid_argument(
        std::string("science::psr_discovery: invalid non-negative uint64 for '") + key + "'");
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
        std::string("science::psr_discovery: expected string for '") + key + "'");
  }
  return v->as_string();
}

inline std::vector<double> parse_double_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::psr_discovery: expected array for '") + field_name + "'");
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
        std::string("science::psr_discovery: expected integer array for '") + field_name + "'");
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
        std::string("science::psr_discovery: expected 2D array for '") + field_name + "'");
  }
  std::vector<std::vector<double>> out;
  out.reserve(j.size());
  for (const auto& row : j.as_array()) {
    out.push_back(parse_double_vec(row, field_name));
  }
  return out;
}

inline std::string iso2_to_iso3_europe(const std::string& iso2) {
  static const std::unordered_map<std::string, std::string> kMap = {
      {"AT", "AUT"}, {"BE", "BEL"}, {"BG", "BGR"}, {"CH", "CHE"}, {"CY", "CYP"},
      {"CZ", "CZE"}, {"DE", "DEU"}, {"DK", "DNK"}, {"EE", "EST"}, {"EL", "GRC"},
      {"GR", "GRC"}, {"ES", "ESP"}, {"FI", "FIN"}, {"FR", "FRA"}, {"HR", "HRV"},
      {"HU", "HUN"}, {"IE", "IRL"}, {"IS", "ISL"}, {"IT", "ITA"}, {"LT", "LTU"},
      {"LU", "LUX"}, {"LV", "LVA"}, {"ME", "MNE"}, {"MK", "MKD"}, {"MT", "MLT"},
      {"NL", "NLD"}, {"NO", "NOR"}, {"PL", "POL"}, {"PT", "PRT"}, {"RO", "ROU"},
      {"RS", "SRB"}, {"SE", "SWE"}, {"SI", "SVN"}, {"SK", "SVK"}, {"TR", "TUR"},
      {"UK", "GBR"}, {"GB", "GBR"}, {"AL", "ALB"}, {"BA", "BIH"}, {"UA", "UKR"}
  };
  auto it = kMap.find(iso2);
  return (it != kMap.end()) ? it->second : std::string{};
}

}  // namespace detail

// ============================================================================
// PurposeMode Parsing & Section 3.6 Firewall Structs
// ============================================================================

inline std::optional<klimax::psr::PurposeMode> parse_purpose_mode(std::string_view text) noexcept {
  using PM = klimax::psr::PurposeMode;
  const std::string norm = detail::normalize_token(text);
  if (norm == "preventiveinfrastructuresupport") return PM::PreventiveInfrastructureSupport;
  if (norm == "solidaritybudgetallocation") return PM::SolidarityBudgetAllocation;
  if (norm == "carefloorprotection") return PM::CareFloorProtection;
  if (norm == "diagnosticcascadeaudit") return PM::DiagnosticCascadeAudit;
  if (norm == "neighborhoodredlining") return PM::NeighborhoodRedlining;
  if (norm == "punitivewelfarescreening") return PM::PunitiveWelfareScreening;
  if (norm == "speculativedisplacementtargeting") return PM::SpeculativeDisplacementTargeting;
  if (norm == "coercivecreditorinsurancescoring") return PM::CoerciveCreditOrInsuranceScoring;
  return std::nullopt;
}

inline const char* purpose_mode_name(klimax::psr::PurposeMode m) noexcept {
  using PM = klimax::psr::PurposeMode;
  switch (m) {
    case PM::PreventiveInfrastructureSupport: return "PreventiveInfrastructureSupport";
    case PM::SolidarityBudgetAllocation: return "SolidarityBudgetAllocation";
    case PM::CareFloorProtection: return "CareFloorProtection";
    case PM::DiagnosticCascadeAudit: return "DiagnosticCascadeAudit";
    case PM::NeighborhoodRedlining: return "NeighborhoodRedlining";
    case PM::PunitiveWelfareScreening: return "PunitiveWelfareScreening";
    case PM::SpeculativeDisplacementTargeting: return "SpeculativeDisplacementTargeting";
    case PM::CoerciveCreditOrInsuranceScoring: return "CoerciveCreditOrInsuranceScoring";
  }
  return "Unknown";
}

struct FirewallAuditResult {
  bool admitted = false;
  bool purpose_admitted = false;
  bool attributes_passed = true;
  klimax::psr::PurposeMode mode = klimax::psr::PurposeMode::NeighborhoodRedlining;
  std::string code;
  std::string citation;
  std::string reason;
  std::vector<std::string> prohibited_attributes;
};

inline FirewallAuditResult evaluate_full_firewall(
    klimax::psr::PurposeMode mode,
    const std::vector<std::string>& attribute_names = {}) {
  const auto fv = klimax::psr::evaluate_psr_firewall(mode);
  FirewallAuditResult out;
  out.mode = mode;
  out.purpose_admitted = fv.admitted;
  out.citation = fv.citation;
  out.code = fv.code;
  out.reason = fv.reason;

  for (const auto& attr : attribute_names) {
    if (klimax::psr::has_prohibited_attribute_name(attr)) {
      out.prohibited_attributes.push_back(attr);
    }
  }
  out.attributes_passed = out.prohibited_attributes.empty();
  out.admitted = out.purpose_admitted && out.attributes_passed;
  if (out.purpose_admitted && !out.attributes_passed) {
    out.code = "REFUSED_PROHIBITED_ATTRIBUTE";
    out.reason =
        "Refused under Section 3.6 Care-Ethics Guardrail: prohibited protected demographic "
        "or coercive targeting attribute detected in input schema.";
  }
  return out;
}

inline Json firewall_audit_to_json(const FirewallAuditResult& fa) {
  Json j = Json::object();
  j.set("admitted", Json(fa.admitted));
  j.set("purpose_admitted", Json(fa.purpose_admitted));
  j.set("attributes_passed", Json(fa.attributes_passed));
  j.set("care_ethics_guardrail_passed", Json(fa.admitted));
  j.set("firewall_verdict", Json(fa.admitted ? "Admitted" : "RejectedProhibitedUse"));
  j.set("purpose_mode", Json(purpose_mode_name(fa.mode)));
  j.set("code", Json(fa.code));
  j.set("neutrality_citation", Json(fa.citation));
  j.set("reason", Json(fa.reason));
  j.set("prohibited_attributes", Json(fa.prohibited_attributes));
  return j;
}

// ============================================================================
// 1. Rolling Multivariate PSR Feature Slab Extraction (19 Primitives + Stage B)
// ============================================================================

struct UnitPrimitiveSlab {
  std::size_t n_times = 0;
  std::size_t window = 7;
  std::vector<std::uint8_t> valid;
  std::vector<std::array<double, kNumPrimitives>> prim;
};

struct UnitExtractionResult {
  UnitPrimitiveSlab slab;
  std::vector<klimax::psr::StageBMetrics> stage_b;
};

namespace detail {

// Compute ridge-regularized linear transition A mapping Z[t] -> Z[t+1] and extract
// log1p(Petermann factor - 1) using klimax::cycles::analyze_nonhermitian_holonomy.
inline double compute_petermann_nonnorm_local(const std::vector<std::vector<double>>& Z,
                                              double ridge_lambda = 0.05) {
  const std::size_t n = Z.size();
  if (n < 3) return 0.0;
  const std::size_t d = Z[0].size();
  if (d < 2) return 0.0;

  // Cap effective dimension for local non-normality matrix at 6 for conditioning on short W.
  const std::size_t dm = std::min<std::size_t>(d, 6);
  const std::size_t m = n - 1;

  std::vector<double> xm(dm, 0.0), ym(dm, 0.0);
  for (std::size_t t = 0; t < m; ++t) {
    for (std::size_t c = 0; c < dm; ++c) {
      xm[c] += Z[t][c];
      ym[c] += Z[t + 1][c];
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
      const double xi = Z[t][i] - xm[i];
      for (std::size_t j = 0; j < dm; ++j) {
        xtx[i][j] += xi * (Z[t][j] - xm[j]);
        xty[i][j] += xi * (Z[t + 1][j] - ym[j]);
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
        edge.real_data[col * dm + i] = clamp_finite(sol[i], -20.0, 20.0, 0.0);
      }
    }
  }

  klimax::cycles::NonHermitianHolonomyConfig hcfg;
  hcfg.dim = static_cast<int>(dm);
  hcfg.edges.push_back(std::move(edge));
  hcfg.cycle_period = 1.0;
  hcfg.max_transient_powers = 1;
  const auto hol = klimax::cycles::analyze_nonhermitian_holonomy(hcfg);
  if (!hol.ok) return 0.0;
  const double excess = std::max(0.0, hol.petermann_factor - 1.0) + 0.5 * std::max(0.0, hol.normality_defect);
  return clamp_finite(std::log1p(excess), 0.0, 10.0, 0.0);
}

// Compute rolling CCM mean off-diagonal convergence slope using klimax::psr::compute_ccm_pair.
// For Q <= 4 evaluates all Q*(Q-1) directed pairs identically to compute_ccm_matrix;
// for Q > 4 evaluates bidirectional circular+skip pairs (2*Q pairs touching all channels)
// identically across real and surrogate realizations for fast OpenMP throughput.
inline double compute_ccm_slope_fast(const std::vector<std::vector<double>>& channels,
                                     std::size_t dim,
                                     std::size_t tau) {
  const std::size_t q = channels.size();
  if (q < 2) return 0.0;
  if (q <= 4) {
    const auto cm = klimax::psr::compute_ccm_matrix(channels, dim, tau);
    return clamp_finite(cm.mean_offdiag_slope, -2.0, 2.0, 0.0);
  }
  double slope_sum = 0.0;
  std::size_t count = 0;
  for (std::size_t i = 0; i < q; ++i) {
    const std::size_t j1 = (i + 1) % q;
    const std::size_t j2 = (i + q / 2) % q;
    const auto r1 = klimax::psr::compute_ccm_pair(channels[i], channels[j1], dim, tau);
    slope_sum += r1.convergence_slope;
    ++count;
    if (j2 != i && j2 != j1) {
      const auto r2 = klimax::psr::compute_ccm_pair(channels[i], channels[j2], dim, tau);
      slope_sum += r2.convergence_slope;
      ++count;
    }
  }
  return (count > 0) ? clamp_finite(slope_sum / static_cast<double>(count), -2.0, 2.0, 0.0) : 0.0;
}

}  // namespace detail

// Extract causally rolling 19-dimensional PSR primitive slab (and optional Stage B metrics)
// from a single unit's multivariate trajectory `channels` (Q x T, already causally standardized).
// Strictly causal: entry at time index `t` uses only observations in [0, t].
inline UnitExtractionResult extract_unit_primitive_tensor(
    const std::vector<std::vector<double>>& channels,
    std::size_t window = 7,
    bool compute_stage_b = false) {
  UnitExtractionResult out;
  std::size_t t_len = 0;
  if (!klimax::psr::detail::channels_valid(channels, t_len)) {
    return out;
  }
  const std::size_t q = channels.size();
  const std::size_t eff_w = std::max<std::size_t>(4, window);

  out.slab.n_times = t_len;
  out.slab.window = eff_w;
  out.slab.valid.assign(t_len, 0);
  out.slab.prim.assign(t_len, std::array<double, kNumPrimitives>{});
  if (compute_stage_b) {
    out.stage_b.assign(t_len, klimax::psr::StageBMetrics{});
  }
  if (t_len < eff_w) {
    return out;
  }

  const std::vector<std::size_t> emb_dims(q, 2);
  const std::vector<std::size_t> emb_taus(q, 1);

  bool has_prev_t = false;
  double prev_rqa_lam = 0.0;
  std::vector<ploke::topalg::MetricPersistenceBar> prev_h0_bars;
  std::vector<ploke::topalg::MetricPersistenceBar> prev_h1_bars;
  double prev_diam = 0.0;

  std::vector<std::vector<double>> win_ch(q, std::vector<double>(eff_w, 0.0));
  std::vector<std::vector<double>> pref_ch(q);
  std::vector<std::vector<double>> ccm_ch(q);

  for (std::size_t t = eff_w - 1; t < t_len; ++t) {
    const std::size_t t0 = t + 1 - eff_w;
    for (std::size_t c = 0; c < q; ++c) {
      for (std::size_t k = 0; k < eff_w; ++k) {
        win_ch[c][k] = channels[c][t0 + k];
      }
      pref_ch[c].assign(channels[c].begin(),
                        channels[c].begin() + static_cast<std::ptrdiff_t>(t + 1));
      const std::size_t ccm_start = (t + 1 > 16) ? (t + 1 - 16) : 0;
      ccm_ch[c].assign(channels[c].begin() + static_cast<std::ptrdiff_t>(ccm_start),
                       channels[c].begin() + static_cast<std::ptrdiff_t>(t + 1));
    }

    // Trailing multivariate shadow manifold Phi(u, t): (eff_w - 1) points in R^{2*Q}.
    const auto phi_win = klimax::psr::multivariate_takens_embed(win_ch, emb_dims, emb_taus);
    const auto phi_pref = klimax::psr::multivariate_takens_embed(pref_ch, emb_dims, emb_taus);

    std::array<double, kNumPrimitives> feat{};
    feat.fill(0.0);

    // ************************************************************************
    // Family 0: Holonomy (klimax::cycles)
    // ************************************************************************
    {
      std::vector<std::vector<double>> X_hol;
      std::vector<double> D_hol;
      if (q >= 2) {
        X_hol.assign(eff_w, std::vector<double>(q, 0.0));
        D_hol.assign(eff_w, 0.0);
        for (std::size_t k = 0; k < eff_w; ++k) {
          double d_acc = 0.0;
          for (std::size_t c = 0; c < q; ++c) {
            X_hol[k][c] = win_ch[c][k];
            d_acc += win_ch[c][k];
          }
          D_hol[k] = d_acc / static_cast<double>(q);
        }
      } else if (phi_win.n_points >= 3 && phi_win.dim >= 2) {
        X_hol.assign(phi_win.n_points, std::vector<double>(phi_win.dim, 0.0));
        D_hol.assign(phi_win.n_points, 0.0);
        for (std::size_t k = 0; k < phi_win.n_points; ++k) {
          for (std::size_t c = 0; c < phi_win.dim; ++c) X_hol[k][c] = phi_win.at(k, c);
          D_hol[k] = phi_win.at(k, 0);
        }
      }

      if (X_hol.size() >= 3 && X_hol[0].size() >= 2) {
        const std::size_t nh = X_hol.size();
        const std::size_t dh = X_hol[0].size();
        std::vector<std::vector<double>> Z_hol;
        klimax::cycles::detail::standardize_trajectory(X_hol, Z_hol);

        std::vector<std::vector<double>> A_mat;
        const double frob = klimax::cycles::detail::compute_levy_area_matrix(Z_hol, A_mat);
        const double norm_den =
            std::max(1.0, static_cast<double>(nh - 1) * std::sqrt(static_cast<double>(dh * (dh - 1))));
        feat[0] = detail::clamp_finite(frob / norm_den, 0.0, 10.0, 0.0);

        // Dominant rotating plane angular winding rate.
        std::size_t dom_i = 0, dom_j = 1;
        double best_a = -1.0;
        for (std::size_t i = 0; i < dh; ++i) {
          for (std::size_t j = i + 1; j < dh; ++j) {
            const double val = std::fabs(A_mat[i][j]);
            if (val > best_a) {
              best_a = val;
              dom_i = i;
              dom_j = j;
            }
          }
        }
        double winding = 0.0;
        for (std::size_t k = 0; k + 1 < nh; ++k) {
          const double x0 = Z_hol[k][dom_i];
          const double y0 = Z_hol[k][dom_j];
          const double x1 = Z_hol[k + 1][dom_i];
          const double y1 = Z_hol[k + 1][dom_j];
          if (std::hypot(x0, y0) > 1e-8 && std::hypot(x1, y1) > 1e-8) {
            winding += std::atan2(x0 * y1 - y0 * x1, x0 * x1 + y0 * y1);
          }
        }
        feat[1] = detail::clamp_finite(
            std::fabs(winding) / static_cast<double>(nh - 1), 0.0, std::numbers::pi, 0.0);

        // Loop-conditioned secular drift (use full detect_trajectory_snowball when nh >= 16,
        // else tightest recurrent pair inside window).
        double sec_drift = 0.0;
        if (nh >= 16) {
          klimax::cycles::TrajectorySnowballConfig scfg;
          scfg.n_surrogates = 0;
          scfg.min_loop_length = 4;
          const auto srep = klimax::cycles::detect_trajectory_snowball(X_hol, D_hol, scfg);
          sec_drift = srep.ok ? srep.damage_rate_per_time : 0.0;
        } else {
          double best_dist = std::numeric_limits<double>::infinity();
          std::size_t bs1 = 0, bs2 = nh - 1;
          const double inv_sd = 1.0 / std::sqrt(static_cast<double>(dh));
          for (std::size_t s1 = 0; s1 + 2 < nh; ++s1) {
            for (std::size_t s2 = s1 + 2; s2 < nh; ++s2) {
              const double dist = klimax::cycles::detail::euclidean_dist(Z_hol[s1], Z_hol[s2]) * inv_sd;
              if (dist < best_dist) {
                best_dist = dist;
                bs1 = s1;
                bs2 = s2;
              }
            }
          }
          const double weight = std::isfinite(best_dist) ? std::exp(-0.5 * best_dist) : 0.0;
          sec_drift = weight * (D_hol[bs2] - D_hol[bs1]) / static_cast<double>(bs2 - bs1);
        }
        feat[2] = detail::clamp_finite(sec_drift, -10.0, 10.0, 0.0);

        // Petermann / Henrici non-normality of local transition.
        feat[3] = detail::compute_petermann_nonnorm_local(Z_hol, 0.05);
      }
    }

    // ************************************************************************
    // Family 1: RQA (klimax::psr::compute_rqa)
    // ************************************************************************
    {
      const double rr_target = (phi_win.n_points <= 7) ? 0.25 : 0.15;
      const auto rqa = klimax::psr::compute_rqa(phi_win, rr_target, 2, 2);
      const double n_pts_d = std::max(2.0, static_cast<double>(phi_win.n_points));
      feat[4] = detail::clamp_finite(rqa.determinism, 0.0, 1.0, 0.0);
      feat[5] = detail::clamp_finite(rqa.laminarity, 0.0, 1.0, 0.0);
      feat[6] = detail::clamp_finite(rqa.trapping_time / n_pts_d, 0.0, 1.0, 0.0);
      feat[7] = detail::clamp_finite(rqa.diag_entropy / std::log(n_pts_d), 0.0, 2.0, 0.0);
      feat[8] = has_prev_t ? detail::clamp_finite(feat[5] - prev_rqa_lam, -1.0, 1.0, 0.0) : 0.0;
      prev_rqa_lam = feat[5];
    }

    // ************************************************************************
    // Family 2: TDA (ploke::topalg Vietoris-Rips Z/2 persistence)
    // ************************************************************************
    {
      const std::size_t n_pts = phi_win.n_points;
      const std::size_t dim = phi_win.dim;
      if (n_pts >= 3 && dim >= 1) {
        std::vector<std::vector<double>> cloud(n_pts, std::vector<double>(dim, 0.0));
        for (std::size_t i = 0; i < n_pts; ++i) {
          for (std::size_t c = 0; c < dim; ++c) cloud[i][c] = phi_win.at(i, c);
        }
        const auto D_mat = ploke::topalg::pairwise_distance_matrix(cloud);
        double diam = 0.0;
        for (std::size_t i = 0; i < n_pts; ++i) {
          for (std::size_t j = i + 1; j < n_pts; ++j) {
            diam = std::max(diam, D_mat(i, j));
          }
        }
        if (diam > 1e-12 && std::isfinite(diam)) {
          const auto rips =
              ploke::topalg::rips_persistent_homology_from_distances(D_mat, diam * 1.001, 2);
          const double h0_den = std::log(std::max(2.0, static_cast<double>(n_pts - 1)));
          feat[9] = detail::clamp_finite(rips.persistence_entropy_h0 / h0_den, 0.0, 2.0, 0.0);
          feat[10] = detail::clamp_finite(rips.max_lifetime_h1 / diam, 0.0, 1.0, 0.0);
          feat[11] = detail::clamp_finite(rips.total_persistence_h1 / diam, 0.0, 10.0, 0.0);

          if (has_prev_t && prev_diam > 1e-12) {
            double w1 = 0.0;
            const double w1_h0 = ploke::topalg::diagram_wasserstein_1(prev_h0_bars, rips.bars_h0);
            const double w1_h1 = ploke::topalg::diagram_wasserstein_1(prev_h1_bars, rips.bars_h1);
            if (std::isfinite(w1_h0)) w1 += w1_h0;
            if (std::isfinite(w1_h1)) w1 += w1_h1;
            const double scale_d = std::max(1e-9, 0.5 * (prev_diam + diam));
            feat[12] = detail::clamp_finite(w1 / scale_d, 0.0, 10.0, 0.0);
          } else {
            feat[12] = 0.0;
          }
          prev_h0_bars = rips.bars_h0;
          prev_h1_bars = rips.bars_h1;
          prev_diam = diam;
        } else {
          prev_h0_bars.clear();
          prev_h1_bars.clear();
          prev_diam = 0.0;
        }
      }
    }

    // ************************************************************************
    // Family 3: CCM & Rosenstein FTLE / Local Intrinsic Dim (klimax::psr)
    // ************************************************************************
    {
      const std::size_t fit_steps = (phi_win.n_points <= 7) ? 2 : 3;
      const auto div_win = klimax::psr::compute_rosenstein_ftle(phi_win, 1, fit_steps);
      feat[13] = detail::clamp_finite(div_win.ftle, -5.0, 5.0, 0.0);

      const std::size_t ccm_len = ccm_ch[0].size();
      const std::size_t ccm_dim = (ccm_len >= 9) ? 2 : 1;
      feat[14] = detail::compute_ccm_slope_fast(ccm_ch, ccm_dim, 1);

      if (phi_pref.n_points >= 8) {
        const auto div_pref = klimax::psr::compute_rosenstein_ftle(phi_pref, 1, 2);
        feat[15] = detail::clamp_finite(div_pref.local_dim_ratio, 0.1, 4.0, 1.0);
      } else {
        feat[15] = 1.0;
      }
    }

    // ************************************************************************
    // Family 4: Classical Univariate CSD Baselines (klimax::psr)
    // ************************************************************************
    {
      const auto csd = klimax::psr::compute_classical_csd(pref_ch, eff_w);
      feat[16] = detail::clamp_finite(csd.max_ar1, -1.0, 1.0, 0.0);
      feat[17] = detail::clamp_finite(
          std::log1p(detail::clamp_finite(csd.max_var_ratio, 0.0, 1e6, 1.0)), 0.0, 10.0, 0.0);
      feat[18] = detail::clamp_finite(csd.max_abs_skew, 0.0, 10.0, 0.0);
    }

    out.slab.valid[t] = 1;
    out.slab.prim[t] = feat;
    has_prev_t = true;

    // Optional Stage B local equation-reconstruction observables on exact same unit-year.
    if (compute_stage_b) {
      const auto& phi_b = (phi_win.n_points >= 4) ? phi_win : phi_pref;
      out.stage_b[t] = klimax::psr::compute_stage_b_local_dynamics(phi_b, 1e-2);
    }
  }

  return out;
}

// ============================================================================
// 2. Strongly-Typed Genetic Programming Signature & Variation Operators
// ============================================================================

struct PsrSignatureBundle {
  heuresis::programs::Signature sig;
  heuresis::programs::Sort sort_dimless;
  heuresis::programs::Sort sort_nonneg;

  // Symbol indices for canonical anchor seeding & fast lookup
  std::size_t sym_add = 0;
  std::size_t sym_sub = 0;
  std::size_t sym_mul = 0;
  std::size_t sym_safe_div = 0;
  std::size_t sym_max2 = 0;
  std::size_t sym_min2 = 0;
  std::size_t sym_geom_blend = 0;
  std::size_t sym_tanh = 0;
  std::size_t sym_log1p_abs = 0;
  std::size_t sym_pos_part = 0;
  std::size_t sym_abs = 0;
  std::size_t sym_sq_signed = 0;
  // Strongly-typed NonNegative bridge primitives
  std::size_t sym_mag_nn = 0;
  std::size_t sym_relu_nn = 0;
  std::size_t sym_sqrt_nn = 0;
  std::size_t sym_log1p_nn = 0;
  std::size_t sym_ratio_nn = 0;

  std::array<std::size_t, kNumPrimitives> var_syms{};
  std::size_t sym_const_real = 0;
  std::size_t sym_const_pos = 0;
};

inline PsrSignatureBundle build_psr_signature() {
  using namespace heuresis::programs;
  PsrSignatureBundle b{Signature(2), dimensionless(), Sort{1, Dimension{}}};
  const Sort R = b.sort_dimless;
  const Sort NN = b.sort_nonneg;

  auto safe_out = [](double x) noexcept -> double {
    if (!std::isfinite(x)) return 0.0;
    return std::clamp(x, -1e6, 1e6);
  };

  // Binary operators on Dimensionless (all NaN/Inf-proof, bounded)
  b.sym_add = b.sig.add(Primitive{
      "add", 2, Rule::fixed, {R, R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(a[0] + a[1]); }});
  b.sym_sub = b.sig.add(Primitive{
      "sub", 2, Rule::fixed, {R, R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(a[0] - a[1]); }});
  b.sym_mul = b.sig.add(Primitive{
      "mul", 2, Rule::fixed, {R, R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(a[0] * a[1]); }});
  b.sym_safe_div = b.sig.add(Primitive{
      "safe_div", 2, Rule::fixed, {R, R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(a[0] / (std::fabs(a[1]) + 0.1)); }});
  b.sym_max2 = b.sig.add(Primitive{
      "max2", 2, Rule::fixed, {R, R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::max(a[0], a[1])); }});
  b.sym_min2 = b.sig.add(Primitive{
      "min2", 2, Rule::fixed, {R, R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::min(a[0], a[1])); }});
  b.sym_geom_blend = b.sig.add(Primitive{
      "geom_blend", 2, Rule::fixed, {R, R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::sqrt(std::fabs(a[0] * a[1]))); }});

  // Unary operators on Dimensionless
  b.sym_tanh = b.sig.add(Primitive{
      "tanh", 1, Rule::fixed, {R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::tanh(a[0])); }});
  b.sym_log1p_abs = b.sig.add(Primitive{
      "log1p_abs", 1, Rule::fixed, {R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::log1p(std::fabs(a[0]))); }});
  b.sym_pos_part = b.sig.add(Primitive{
      "pos_part", 1, Rule::fixed, {R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::max(0.0, a[0])); }});
  b.sym_abs = b.sig.add(Primitive{
      "abs", 1, Rule::fixed, {R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::fabs(a[0])); }});
  b.sym_sq_signed = b.sig.add(Primitive{
      "sq_signed", 1, Rule::fixed, {R}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(a[0] * std::fabs(a[0])); }});

  // Strongly-typed NonNegative bridge primitives enforcing static domain safety
  b.sym_mag_nn = b.sig.add(Primitive{
      "mag_nn", 1, Rule::fixed, {R}, NN, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::fabs(a[0])); }});
  b.sym_relu_nn = b.sig.add(Primitive{
      "relu_nn", 1, Rule::fixed, {R}, NN, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::max(0.0, a[0])); }});
  b.sym_sqrt_nn = b.sig.add(Primitive{
      "sqrt_nn", 1, Rule::fixed, {NN}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::sqrt(std::max(0.0, a[0]))); }});
  b.sym_log1p_nn = b.sig.add(Primitive{
      "log1p_nn", 1, Rule::fixed, {NN}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(std::log1p(std::max(0.0, a[0]))); }});
  b.sym_ratio_nn = b.sig.add(Primitive{
      "ratio_nn", 2, Rule::fixed, {R, NN}, R, 1, 1,
      [safe_out](std::span<const double> a) { return safe_out(a[0] / (std::max(0.0, a[1]) + 0.1)); }});

  // 19 named dimensionless PSR primitive terminals
  for (std::size_t i = 0; i < kNumPrimitives; ++i) {
    b.var_syms[i] = b.sig.add(Variable{kPrimitiveNames[i], R});
  }

  // Bounded ephemeral constants (signed [-2, 2] and certified non-negative [0.1, 2.0])
  b.sym_const_real = b.sig.add(Constant{"c", R, 0.0, true, -2.0, 2.0});
  b.sym_const_pos = b.sig.add(Constant{"c_pos", NN, 0.5, true, 0.1, 2.0});

  // Pre-populate reachability cache on main thread so read-only parallel interpret is race-free.
  (void)b.sig.generable(R, kMaxTreeDepth);
  (void)b.sig.generable(NN, kMaxTreeDepth);
  return b;
}

inline heuresis::programs::Tree make_var_tree(const PsrSignatureBundle& b, std::size_t prim_idx) {
  return {heuresis::programs::Node{
      static_cast<std::uint32_t>(b.var_syms[prim_idx]), 0.0, b.sort_dimless}};
}

inline heuresis::programs::Tree make_binary_tree(const PsrSignatureBundle& b,
                                                 std::size_t op_sym,
                                                 std::size_t p1,
                                                 std::size_t p2) {
  return {
      heuresis::programs::Node{static_cast<std::uint32_t>(op_sym), 0.0, b.sort_dimless},
      heuresis::programs::Node{static_cast<std::uint32_t>(b.var_syms[p1]), 0.0, b.sort_dimless},
      heuresis::programs::Node{static_cast<std::uint32_t>(b.var_syms[p2]), 0.0, b.sort_dimless}};
}

inline std::vector<heuresis::programs::Tree> build_canonical_anchor_trees(
    const PsrSignatureBundle& b) {
  std::vector<heuresis::programs::Tree> anchors;
  // Pure single-primitive anchors spanning all 5 dynamical families
  anchors.push_back(make_var_tree(b, 16));  // csd_max_ar1
  anchors.push_back(make_var_tree(b, 17));  // csd_var_ratio
  anchors.push_back(make_var_tree(b, 5));   // rqa_lam
  anchors.push_back(make_var_tree(b, 0));   // levy_area_norm
  anchors.push_back(make_var_tree(b, 10));  // tda_h1_max_life
  anchors.push_back(make_var_tree(b, 14));  // ccm_conv_slope
  anchors.push_back(make_var_tree(b, 2));   // loop_secular_drift
  anchors.push_back(make_var_tree(b, 4));   // rqa_det
  anchors.push_back(make_var_tree(b, 12));  // tda_w1_shift
  anchors.push_back(make_var_tree(b, 13));  // ftle_rosenstein
  anchors.push_back(make_var_tree(b, 3));   // petermann_nonnorm
  anchors.push_back(make_var_tree(b, 15));  // local_dim_ratio
  // Simple 2-primitive cross-family composites
  anchors.push_back(make_binary_tree(b, b.sym_add, 5, 0));         // add(rqa_lam, levy_area_norm)
  anchors.push_back(make_binary_tree(b, b.sym_geom_blend, 5, 10)); // geom_blend(rqa_lam, tda_h1_max_life)
  anchors.push_back(make_binary_tree(b, b.sym_add, 0, 14));        // add(levy_area_norm, ccm_conv_slope)
  anchors.push_back(make_binary_tree(b, b.sym_safe_div, 5, 15));   // safe_div(rqa_lam, local_dim_ratio)
  anchors.push_back(make_binary_tree(b, b.sym_add, 2, 16));        // add(loop_secular_drift, csd_max_ar1)
  anchors.push_back(make_binary_tree(b, b.sym_mul, 10, 3));        // mul(tda_h1_max_life, petermann_nonnorm)
  return anchors;
}

inline std::size_t tree_dominant_family(const heuresis::programs::Signature& sig,
                                        const heuresis::programs::Tree& t) {
  std::array<std::size_t, kNumFamilies> counts{};
  counts.fill(0);
  for (const auto& node : t) {
    if (sig.is_variable(node.symbol)) {
      const std::size_t vi = sig.variable_index(node.symbol);
      if (vi < kNumPrimitives) ++counts[kPrimitiveFamily[vi]];
    }
  }
  std::size_t best_f = kNumFamilies - 1;
  std::size_t best_c = 0;
  for (std::size_t f = 0; f < kNumFamilies; ++f) {
    if (counts[f] > best_c) {
      best_c = counts[f];
      best_f = f;
    }
  }
  return best_f;
}

inline std::size_t tree_complexity_tier(std::size_t n_nodes) noexcept {
  if (n_nodes <= 2) return 0;
  if (n_nodes <= 4) return 1;
  if (n_nodes <= 6) return 2;
  if (n_nodes <= 9) return 3;
  if (n_nodes <= 12) return 4;
  return 5;
}

inline Json tree_to_json(const heuresis::programs::Tree& t) {
  Json arr = Json::array();
  for (const auto& n : t) {
    Json node = Json::object();
    node.set("s", Json(static_cast<double>(n.symbol)));
    node.set("v", detail::finite_or_null(n.value));
    node.set("k", Json(static_cast<double>(n.sort.kind)));
    arr.push(std::move(node));
  }
  return arr;
}

inline heuresis::programs::Tree tree_from_json(const Json& j) {
  heuresis::programs::Tree t;
  if (!j.is_array()) {
    throw std::invalid_argument("science::psr_discovery: tree checkpoint must be an array");
  }
  t.reserve(j.size());
  for (const auto& el : j.as_array()) {
    heuresis::programs::Node n;
    n.symbol = static_cast<std::uint32_t>(detail::parse_exact_int(el["s"].as_number(), "s"));
    n.value = el["v"].is_null() ? 0.0 : detail::require_finite(el["v"].as_number(), "v");
    n.sort.kind = static_cast<std::uint32_t>(detail::parse_exact_int(el["k"].as_number(), "k"));
    t.push_back(n);
  }
  return t;
}

struct OperatorStats {
  std::uint64_t anchor_seeded = 0;
  std::uint64_t ramped_initialized = 0;
  std::uint64_t crossover_attempts = 0;
  std::uint64_t crossover_accepted = 0;
  std::uint64_t crossover_size_rejects = 0;
  std::uint64_t mut_point_attempts = 0;
  std::uint64_t mut_point_accepted = 0;
  std::uint64_t mut_subtree_attempts = 0;
  std::uint64_t mut_subtree_accepted = 0;
  std::uint64_t mut_creep_attempts = 0;
  std::uint64_t mut_creep_accepted = 0;
  std::uint64_t mut_hoist_shrink_attempts = 0;
  std::uint64_t mut_hoist_shrink_accepted = 0;
  std::uint64_t infeasible_rejected = 0;
};

inline Json operator_stats_to_json(const OperatorStats& st) {
  Json j = Json::object();
  j.set("anchor_seeded", Json(static_cast<double>(st.anchor_seeded)));
  j.set("ramped_initialized", Json(static_cast<double>(st.ramped_initialized)));
  j.set("crossover_attempts", Json(static_cast<double>(st.crossover_attempts)));
  j.set("crossover_accepted", Json(static_cast<double>(st.crossover_accepted)));
  j.set("crossover_size_rejects", Json(static_cast<double>(st.crossover_size_rejects)));
  j.set("mut_point_attempts", Json(static_cast<double>(st.mut_point_attempts)));
  j.set("mut_point_accepted", Json(static_cast<double>(st.mut_point_accepted)));
  j.set("mut_subtree_attempts", Json(static_cast<double>(st.mut_subtree_attempts)));
  j.set("mut_subtree_accepted", Json(static_cast<double>(st.mut_subtree_accepted)));
  j.set("mut_creep_attempts", Json(static_cast<double>(st.mut_creep_attempts)));
  j.set("mut_creep_accepted", Json(static_cast<double>(st.mut_creep_accepted)));
  j.set("mut_hoist_shrink_attempts", Json(static_cast<double>(st.mut_hoist_shrink_attempts)));
  j.set("mut_hoist_shrink_accepted", Json(static_cast<double>(st.mut_hoist_shrink_accepted)));
  j.set("infeasible_rejected", Json(static_cast<double>(st.infeasible_rejected)));
  return j;
}

inline OperatorStats operator_stats_from_json(const Json& j) {
  OperatorStats st;
  st.anchor_seeded = detail::json_u64(j, "anchor_seeded", 0);
  st.ramped_initialized = detail::json_u64(j, "ramped_initialized", 0);
  st.crossover_attempts = detail::json_u64(j, "crossover_attempts", 0);
  st.crossover_accepted = detail::json_u64(j, "crossover_accepted", 0);
  st.crossover_size_rejects = detail::json_u64(j, "crossover_size_rejects", 0);
  st.mut_point_attempts = detail::json_u64(j, "mut_point_attempts", 0);
  st.mut_point_accepted = detail::json_u64(j, "mut_point_accepted", 0);
  st.mut_subtree_attempts = detail::json_u64(j, "mut_subtree_attempts", 0);
  st.mut_subtree_accepted = detail::json_u64(j, "mut_subtree_accepted", 0);
  st.mut_creep_attempts = detail::json_u64(j, "mut_creep_attempts", 0);
  st.mut_creep_accepted = detail::json_u64(j, "mut_creep_accepted", 0);
  st.mut_hoist_shrink_attempts = detail::json_u64(j, "mut_hoist_shrink_attempts", 0);
  st.mut_hoist_shrink_accepted = detail::json_u64(j, "mut_hoist_shrink_accepted", 0);
  st.infeasible_rejected = detail::json_u64(j, "infeasible_rejected", 0);
  return st;
}

// Type-safe 4-way mutation mixture with explicit bloat control and constant creep.
inline heuresis::programs::Tree mutate_stgp_tree(
    const heuresis::programs::Signature& sig,
    const heuresis::programs::Tree& parent,
    const heuresis::programs::Limits& limits,
    calx::random::Stream& s,
    OperatorStats& stats,
    double p_mut = 0.35) {
  using namespace heuresis::programs;
  if (parent.empty() || s.uniform() >= p_mut) return parent;

  const double u = s.uniform();
  if (u < 0.35) {
    // 1. Point swap (targeted single-node same-arity, same-sort replacement)
    ++stats.mut_point_attempts;
    const double rate = std::min(1.0, 1.5 / static_cast<double>(std::max<std::size_t>(1, parent.size())));
    Tree cand = point_mutation(sig, parent, rate, s);
    if (cand != parent && well_sorted(sig, cand) && within(sig, cand, limits)) {
      ++stats.mut_point_accepted;
      return cand;
    }
    return parent;
  }
  if (u < 0.60) {
    // 2. Subtree replace
    ++stats.mut_subtree_attempts;
    Tree cand = subtree_mutation(sig, parent, limits, s);
    if (cand != parent && well_sorted(sig, cand) && within(sig, cand, limits)) {
      ++stats.mut_subtree_accepted;
      return cand;
    }
    return parent;
  }
  if (u < 0.85) {
    // 3. Gaussian parameter creep on ephemeral constants (fallback to Point Swap)
    std::vector<std::size_t> const_idx;
    for (std::size_t i = 0; i < parent.size(); ++i) {
      if (sig.is_constant(parent[i].symbol) && sig.constant(parent[i].symbol).ephemeral) {
        const_idx.push_back(i);
      }
    }
    if (!const_idx.empty()) {
      ++stats.mut_creep_attempts;
      Tree cand = parent;
      const std::size_t idx = const_idx[s.below(const_idx.size())];
      const Constant& con = sig.constant(cand[idx].symbol);
      const double step = s.normal(0.0, 0.25);
      cand[idx].value = std::clamp(cand[idx].value + step, con.lower, con.upper);
      if (well_sorted(sig, cand)) {
        ++stats.mut_creep_accepted;
        return cand;
      }
      return parent;
    }
    ++stats.mut_point_attempts;
    const double rate = std::min(1.0, 1.5 / static_cast<double>(std::max<std::size_t>(1, parent.size())));
    Tree cand = point_mutation(sig, parent, rate, s);
    if (cand != parent && well_sorted(sig, cand) && within(sig, cand, limits)) {
      ++stats.mut_point_accepted;
      return cand;
    }
    return parent;
  }
  // 4. Parsimony hoist / shrink
  ++stats.mut_hoist_shrink_attempts;
  Tree cand = (s.uniform() < 0.5) ? hoist_mutation(sig, parent, s)
                                  : shrink_mutation(sig, parent, s);
  if (cand != parent && !cand.empty() && well_sorted(sig, cand) && within(sig, cand, limits)) {
    ++stats.mut_hoist_shrink_accepted;
    return cand;
  }
  return parent;
}

inline std::pair<heuresis::programs::Tree, heuresis::programs::Tree> crossover_stgp_trees(
    const heuresis::programs::Signature& sig,
    const heuresis::programs::Tree& a,
    const heuresis::programs::Tree& b,
    const heuresis::programs::Limits& limits,
    calx::random::Stream& s,
    OperatorStats& stats,
    double p_cx = 0.80) {
  using namespace heuresis::programs;
  if (a.empty() || b.empty() || s.uniform() >= p_cx) return {a, b};
  ++stats.crossover_attempts;
  for (int attempt = 0; attempt < 8; ++attempt) {
    auto [c1, c2] = subtree_crossover(sig, a, b, limits, s);
    const bool changed = (c1 != a || c2 != b);
    const bool ok1 = !c1.empty() && well_sorted(sig, c1) && within(sig, c1, limits);
    const bool ok2 = !c2.empty() && well_sorted(sig, c2) && within(sig, c2, limits);
    if (changed && ok1 && ok2) {
      ++stats.crossover_accepted;
      return {std::move(c1), std::move(c2)};
    }
  }
  ++stats.crossover_size_rejects;
  return {a, b};
}

// ============================================================================
// 3. Panel Dataset Schema, Causal Precomputation & Exact Metric Calculators
// ============================================================================

struct UnitRecord {
  std::string unit_id;
  std::string country_code;
  std::string spatial_block;
  std::size_t block_id = 0;
  std::vector<int> years;
  std::vector<std::vector<double>> channels;  // Q x T standardized causally

  // Split assignment per timestamp: 0 = train, 1 = val, 2 = blind_test
  std::vector<int> split;

  // Primary labels (theta = 1.0)
  std::vector<int> onset_100;       // E_100
  std::vector<int> rev_100;         // R_100
  std::vector<int> y_d3_strict;     // -1 masked, 0 neg, 1 pos
  std::vector<int> y_d3_capped;     // -1 masked, 0 neg, 1 pos
  std::vector<int> y_d2_strict;
  std::vector<int> y_d1_strict;

  // Sensitivity labels (theta = 0.75, 1.25)
  std::vector<int> onset_075;
  std::vector<int> rev_075;
  std::vector<int> y_d3_075_strict;
  std::vector<int> onset_125;
  std::vector<int> rev_125;
  std::vector<int> y_d3_125_strict;

  // Independent multilateral Channel C3 pre-onset indicator (0/1)
  std::vector<int> c3_pre_onset;
  bool has_c3_coverage = false;
};

struct PanelDataset {
  std::string tier = "custom";
  int train_end = 2014;
  int val_start = 2015;
  int val_end = 2018;
  int blind_test_start = 2019;
  std::vector<std::string> channel_names;
  std::vector<std::size_t> c1_indices;
  std::vector<std::size_t> c2_indices;
  std::vector<std::string> block_names;
  std::vector<UnitRecord> units;
};

struct PrecomputedSlabs {
  std::size_t window = 7;
  std::size_t n_iaaft = 0;
  std::size_t n_rev = 0;
  std::vector<UnitPrimitiveSlab> real_slabs;
  std::vector<UnitPrimitiveSlab> c1_slabs;
  std::vector<UnitPrimitiveSlab> c2_slabs;
  std::vector<std::vector<klimax::psr::StageBMetrics>> stage_b;
  std::vector<std::vector<UnitPrimitiveSlab>> iaaft_slabs;  // [b][u]
  std::vector<std::vector<UnitPrimitiveSlab>> rev_slabs;    // [b][u]
};

inline PrecomputedSlabs build_panel_slabs(const PanelDataset& panel,
                                          std::size_t window = 7,
                                          std::size_t n_iaaft = 19,
                                          std::size_t n_rev = 19,
                                          std::uint64_t seed = 20261202ULL,
                                          bool compute_stage_b = true) {
  PrecomputedSlabs out;
  const std::size_t U = panel.units.size();
  out.window = std::max<std::size_t>(4, window);
  out.n_iaaft = n_iaaft;
  out.n_rev = n_rev;
  out.real_slabs.resize(U);
  out.c1_slabs.resize(U);
  out.c2_slabs.resize(U);
  if (compute_stage_b) out.stage_b.resize(U);
  out.iaaft_slabs.assign(n_iaaft, std::vector<UnitPrimitiveSlab>(U));
  out.rev_slabs.assign(n_rev, std::vector<UnitPrimitiveSlab>(U));

  // 1. Real + C1 + C2 + Stage B (independent per unit u -> bit-identical under OpenMP).
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (std::int64_t ui = 0; ui < static_cast<std::int64_t>(U); ++ui) {
    const std::size_t u = static_cast<std::size_t>(ui);
    const auto& unit = panel.units[u];
    auto ext = extract_unit_primitive_tensor(unit.channels, out.window, compute_stage_b);
    out.real_slabs[u] = std::move(ext.slab);
    if (compute_stage_b) out.stage_b[u] = std::move(ext.stage_b);

    // Channel split C1 vs C2
    std::vector<std::vector<double>> ch_c1, ch_c2;
    for (std::size_t idx : panel.c1_indices) {
      if (idx < unit.channels.size()) ch_c1.push_back(unit.channels[idx]);
    }
    for (std::size_t idx : panel.c2_indices) {
      if (idx < unit.channels.size()) ch_c2.push_back(unit.channels[idx]);
    }
    if (ch_c1.empty() && !unit.channels.empty()) {
      const std::size_t mid = std::max<std::size_t>(1, unit.channels.size() / 2);
      for (std::size_t i = 0; i < mid; ++i) ch_c1.push_back(unit.channels[i]);
    }
    if (ch_c2.empty() && unit.channels.size() > 1) {
      const std::size_t mid = std::max<std::size_t>(1, unit.channels.size() / 2);
      for (std::size_t i = mid; i < unit.channels.size(); ++i) ch_c2.push_back(unit.channels[i]);
    } else if (ch_c2.empty() && !unit.channels.empty()) {
      ch_c2.push_back(unit.channels[0]);
    }

    out.c1_slabs[u] = extract_unit_primitive_tensor(ch_c1, out.window, false).slab;
    out.c2_slabs[u] = extract_unit_primitive_tensor(ch_c2, out.window, false).slab;
  }

  // 2. Multivariate Prichard-Theiler IAAFT & Block Time-Reversal Surrogates.
  // Each unit u draws surrogates with deterministic per-unit seed, then every (u, b)
  // writes to its own independent slab slot [b][u] -> 100% bit-identical under OpenMP!
  if (n_iaaft > 0 || n_rev > 0) {
    std::vector<std::vector<std::vector<std::vector<double>>>> iaaft_raw(U);
    std::vector<std::vector<std::vector<std::vector<double>>>> rev_raw(U);

#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
    for (std::int64_t ui = 0; ui < static_cast<std::int64_t>(U); ++ui) {
      const std::size_t u = static_cast<std::size_t>(ui);
      const auto& unit = panel.units[u];
      const std::uint64_t su =
          heuresis::search::mix(seed ^ (static_cast<std::uint64_t>(u) * 0x9E3779B97F4A7C15ULL));
      if (n_iaaft > 0) {
        iaaft_raw[u] = klimax::psr::generate_multivariate_iaaft(
            unit.channels, n_iaaft, su ^ 0xA5A5A5A512345678ULL, 30);
      }
      if (n_rev > 0) {
        const std::size_t blen = std::max<std::size_t>(3, out.window / 2);
        rev_raw[u] = klimax::psr::generate_block_time_reversed(
            unit.channels, blen, n_rev, su ^ 0x5A5A5A5A87654321ULL);
      }
    }

    const std::size_t total_iaaft_jobs = n_iaaft * U;
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
    for (std::int64_t job = 0; job < static_cast<std::int64_t>(total_iaaft_jobs); ++job) {
      const std::size_t b = static_cast<std::size_t>(job) / U;
      const std::size_t u = static_cast<std::size_t>(job) % U;
      if (b < iaaft_raw[u].size()) {
        out.iaaft_slabs[b][u] =
            extract_unit_primitive_tensor(iaaft_raw[u][b], out.window, false).slab;
      }
    }

    const std::size_t total_rev_jobs = n_rev * U;
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
    for (std::int64_t job = 0; job < static_cast<std::int64_t>(total_rev_jobs); ++job) {
      const std::size_t b = static_cast<std::size_t>(job) / U;
      const std::size_t u = static_cast<std::size_t>(job) % U;
      if (b < rev_raw[u].size()) {
        out.rev_slabs[b][u] =
            extract_unit_primitive_tensor(rev_raw[u][b], out.window, false).slab;
      }
    }
  }

  return out;
}

// ============================================================================
// Exact Classification, Calibration, Sarlin Usefulness, Murphy & Rank Metrics
// ============================================================================

struct TrainFitCalibration {
  double sign = 1.0;
  double mean_tr = 0.0;
  double std_tr = 1.0;
  double platt_a = 0.0;
  double platt_b = 0.0;
  double tau_065 = 0.0;
  double tau_075 = 0.0;
  double tau_085 = 0.0;
  double alarm_rate_075 = 0.25;
};

struct SplitMetrics {
  std::size_t n_total = 0;
  std::size_t n_pos = 0;
  double prevalence = 0.0;
  double roc_auc = 0.5;
  double pr_auc = 0.0;
  double pr_auc_norm = 0.0;
  double ur_065 = 0.0;
  double ur_075 = 0.0;
  double ur_085 = 0.0;
  double nsr_075 = 1.0;
  double tpr_075 = 0.0;
  double fpr_075 = 0.0;
  double brier = 0.25;
  double bss = 0.0;
  double murphy_reliability = 0.0;
  double murphy_resolution = 0.0;
  double murphy_uncertainty = 0.0;
  double mean_lead_norm = 0.0;
  double mean_lead_years_detected = 0.0;
  std::size_t peak_lead_bin = 0;  // 0: 1yr, 1: 2yr, 2: 3yr
  double f1_score = 0.0;
};

namespace metrics {

inline double sigmoid(double z) noexcept {
  if (z >= 0.0) {
    const double ez = std::exp(-std::min(z, 60.0));
    return 1.0 / (1.0 + ez);
  }
  const double ez = std::exp(std::max(z, -60.0));
  return ez / (1.0 + ez);
}

// Exact tie-safe ROC-AUC via Mann-Whitney U statistic.
inline double compute_roc_auc(const std::vector<double>& scores, const std::vector<int>& labels) {
  const std::size_t n = scores.size();
  if (n < 2 || labels.size() != n) return 0.5;
  std::size_t n_pos = 0, n_neg = 0;
  for (int y : labels) {
    if (y == 1) ++n_pos;
    else if (y == 0) ++n_neg;
  }
  if (n_pos == 0 || n_neg == 0) return 0.5;

  std::vector<std::size_t> idx(n);
  std::iota(idx.begin(), idx.end(), 0);
  std::sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) {
    if (scores[a] != scores[b]) return scores[a] < scores[b];
    return a < b;
  });

  double rank_sum_pos = 0.0;
  std::size_t i = 0;
  while (i < n) {
    std::size_t j = i + 1;
    while (j < n && scores[idx[j]] == scores[idx[i]]) ++j;
    const double avg_rank = 0.5 * static_cast<double>(i + 1 + j);
    for (std::size_t k = i; k < j; ++k) {
      if (labels[idx[k]] == 1) rank_sum_pos += avg_rank;
    }
    i = j;
  }
  const double u_stat = rank_sum_pos - 0.5 * static_cast<double>(n_pos) * static_cast<double>(n_pos + 1);
  return std::clamp(u_stat / (static_cast<double>(n_pos) * static_cast<double>(n_neg)), 0.0, 1.0);
}

// Exact tie-safe step-wise Average Precision (PR-AUC). Constant scores yield exact prevalence pi.
inline double compute_pr_auc(const std::vector<double>& scores, const std::vector<int>& labels) {
  const std::size_t n = scores.size();
  if (n == 0 || labels.size() != n) return 0.0;
  std::size_t total_pos = 0;
  for (int y : labels) {
    if (y == 1) ++total_pos;
  }
  if (total_pos == 0) return 0.0;

  std::vector<std::size_t> idx(n);
  std::iota(idx.begin(), idx.end(), 0);
  std::sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) {
    if (scores[a] != scores[b]) return scores[a] > scores[b];
    return a < b;
  });

  double ap = 0.0;
  std::size_t tp = 0;
  std::size_t fp = 0;
  std::size_t i = 0;
  while (i < n) {
    std::size_t j = i + 1;
    while (j < n && scores[idx[j]] == scores[idx[i]]) ++j;
    std::size_t g_tp = 0, g_fp = 0;
    for (std::size_t k = i; k < j; ++k) {
      if (labels[idx[k]] == 1) ++g_tp;
      else ++g_fp;
    }
    tp += g_tp;
    fp += g_fp;
    if (g_tp > 0) {
      const double prec = static_cast<double>(tp) / static_cast<double>(tp + fp);
      const double d_rec = static_cast<double>(g_tp) / static_cast<double>(total_pos);
      ap += d_rec * prec;
    }
    i = j;
  }
  return std::clamp(ap, 0.0, 1.0);
}

// Sarlin (2013) asymmetric relative usefulness U_r(mu) at fixed threshold tau.
inline double compute_sarlin_ur(const std::vector<double>& scores,
                                const std::vector<int>& labels,
                                double tau,
                                double mu,
                                double* out_tpr = nullptr,
                                double* out_fpr = nullptr,
                                double* out_nsr = nullptr) {
  const std::size_t n = scores.size();
  std::size_t P = 0, N = 0, tp = 0, fp = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const bool alarm = (scores[i] >= tau);
    if (labels[i] == 1) {
      ++P;
      if (alarm) ++tp;
    } else {
      ++N;
      if (alarm) ++fp;
    }
  }
  if (P == 0 || N == 0) {
    if (out_tpr) *out_tpr = 0.0;
    if (out_fpr) *out_fpr = 0.0;
    if (out_nsr) *out_nsr = 1.0;
    return 0.0;
  }
  const double pi = static_cast<double>(P) / static_cast<double>(P + N);
  const double tpr = static_cast<double>(tp) / static_cast<double>(P);
  const double fpr = static_cast<double>(fp) / static_cast<double>(N);
  const double t1 = 1.0 - tpr;  // FNR
  const double t2 = fpr;        // FPR
  if (out_tpr) *out_tpr = tpr;
  if (out_fpr) *out_fpr = fpr;
  if (out_nsr) *out_nsr = (tpr > 1e-9) ? std::min(100.0, fpr / tpr) : 100.0;

  const double loss = mu * pi * t1 + (1.0 - mu) * (1.0 - pi) * t2;
  const double l_min = std::min(mu * pi, (1.0 - mu) * (1.0 - pi));
  if (l_min <= 1e-12) return 0.0;
  return std::clamp((l_min - loss) / l_min, -10.0, 1.0);
}

// Fit optimal Sarlin threshold strictly on training fold via exact sorted sweep.
inline double fit_sarlin_threshold(const std::vector<double>& scores,
                                   const std::vector<int>& labels,
                                   double mu) {
  const std::size_t n = scores.size();
  std::size_t P = 0, N = 0;
  for (int y : labels) {
    if (y == 1) ++P;
    else ++N;
  }
  if (P == 0 || N == 0) return 0.0;

  std::vector<std::size_t> idx(n);
  std::iota(idx.begin(), idx.end(), 0);
  std::sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) {
    if (scores[a] != scores[b]) return scores[a] > scores[b];
    return a < b;
  });

  const double pi = static_cast<double>(P) / static_cast<double>(P + N);
  const double l_min = std::min(mu * pi, (1.0 - mu) * (1.0 - pi));
  if (l_min <= 1e-12) return scores[idx[0]] + 1.0;

  double best_ur = -std::numeric_limits<double>::infinity();
  double best_tau = scores[idx[0]] + 1e-6;  // never-warn default

  // Check never-warn baseline (ur = 0 when never-warn achieves l_min)
  {
    const double loss_nw = mu * pi;
    best_ur = (l_min - loss_nw) / l_min;
  }

  std::size_t tp = 0, fp = 0;
  std::size_t i = 0;
  while (i < n) {
    std::size_t j = i + 1;
    while (j < n && scores[idx[j]] == scores[idx[i]]) ++j;
    for (std::size_t k = i; k < j; ++k) {
      if (labels[idx[k]] == 1) ++tp;
      else ++fp;
    }
    const double t1 = 1.0 - static_cast<double>(tp) / static_cast<double>(P);
    const double t2 = static_cast<double>(fp) / static_cast<double>(N);
    const double loss = mu * pi * t1 + (1.0 - mu) * (1.0 - pi) * t2;
    const double ur = (l_min - loss) / l_min;
    if (ur > best_ur + 1e-12) {
      best_ur = ur;
      if (j < n) {
        best_tau = 0.5 * (scores[idx[i]] + scores[idx[j]]);
      } else {
        best_tau = scores[idx[i]] - 1e-6;
      }
    }
    i = j;
  }
  return best_tau;
}

// Fit sign orientation, Sarlin thresholds (0.65, 0.75, 0.85), and Platt logistic calibration
// STRICTLY on training fold scores & labels.
inline TrainFitCalibration fit_calibration_on_train(const std::vector<double>& raw_scores,
                                                    const std::vector<int>& labels) {
  TrainFitCalibration cal;
  const std::size_t n = raw_scores.size();
  if (n < 2 || labels.size() != n) return cal;

  const double raw_auc = compute_roc_auc(raw_scores, labels);
  cal.sign = (raw_auc < 0.5 - 1e-12) ? -1.0 : 1.0;

  std::vector<double> s(n);
  double mean = 0.0;
  std::size_t n_pos = 0;
  for (std::size_t i = 0; i < n; ++i) {
    s[i] = cal.sign * raw_scores[i];
    mean += s[i];
    if (labels[i] == 1) ++n_pos;
  }
  mean /= static_cast<double>(n);
  double var = 0.0;
  for (double x : s) {
    const double d = x - mean;
    var += d * d;
  }
  const double sd = std::sqrt(var / static_cast<double>(n));
  cal.mean_tr = mean;
  cal.std_tr = (sd > 1e-12) ? sd : 1.0;

  cal.tau_065 = fit_sarlin_threshold(s, labels, 0.65);
  cal.tau_075 = fit_sarlin_threshold(s, labels, 0.75);
  cal.tau_085 = fit_sarlin_threshold(s, labels, 0.85);

  std::size_t n_alarms = 0;
  for (double x : s) {
    if (x >= cal.tau_075) ++n_alarms;
  }
  cal.alarm_rate_075 = std::clamp(
      static_cast<double>(n_alarms) / static_cast<double>(n), 0.02, 0.98);

  // Platt 1D logistic calibration via damped Newton-Raphson with tiny ridge on slope b.
  const double pi = std::clamp(static_cast<double>(n_pos) / static_cast<double>(n), 1e-4, 1.0 - 1e-4);
  double a = std::log(pi / (1.0 - pi));
  double b = 0.0;
  if (sd > 1e-12 && n_pos > 0 && n_pos < n) {
    constexpr double kRidgeB = 1e-2;
    for (int iter = 0; iter < 25; ++iter) {
      double g0 = 0.0, g1 = kRidgeB * b;
      double h00 = 1e-6, h01 = 0.0, h11 = kRidgeB + 1e-6;
      for (std::size_t i = 0; i < n; ++i) {
        const double z = (s[i] - cal.mean_tr) / cal.std_tr;
        const double p = sigmoid(a + b * z);
        const double diff = p - static_cast<double>(labels[i]);
        const double w = p * (1.0 - p);
        g0 += diff;
        g1 += diff * z;
        h00 += w;
        h01 += w * z;
        h11 += w * z * z;
      }
      const double det = h00 * h11 - h01 * h01;
      if (!std::isfinite(det) || std::fabs(det) < 1e-15) break;
      const double da = std::clamp(-(h11 * g0 - h01 * g1) / det, -4.0, 4.0);
      const double db = std::clamp(-(-h01 * g0 + h00 * g1) / det, -4.0, 4.0);
      a += da;
      b += db;
      if (std::fabs(da) + std::fabs(db) < 1e-8) break;
    }
  }
  cal.platt_a = detail::clamp_finite(a, -20.0, 20.0, 0.0);
  cal.platt_b = detail::clamp_finite(b, -20.0, 20.0, 0.0);
  return cal;
}

// Compute exact Brier Skill Score + Murphy (1973) 3-term decomposition using frozen train calibration.
inline void compute_brier_murphy(const std::vector<double>& oriented_scores,
                                 const std::vector<int>& labels,
                                 const TrainFitCalibration& cal,
                                 double& out_brier,
                                 double& out_bss,
                                 double& out_rel,
                                 double& out_res,
                                 double& out_unc) {
  const std::size_t n = oriented_scores.size();
  if (n == 0) {
    out_brier = 0.25;
    out_bss = 0.0;
    out_rel = 0.0;
    out_res = 0.0;
    out_unc = 0.0;
    return;
  }
  constexpr std::size_t kBins = 10;
  std::array<std::size_t, kBins> b_cnt{};
  std::array<double, kBins> b_psum{};
  std::array<double, kBins> b_ysum{};
  b_cnt.fill(0);
  b_psum.fill(0.0);
  b_ysum.fill(0.0);

  double brier_sum = 0.0;
  double y_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double z = (oriented_scores[i] - cal.mean_tr) / cal.std_tr;
    const double p = sigmoid(cal.platt_a + cal.platt_b * z);
    const double y = static_cast<double>(labels[i]);
    const double err = p - y;
    brier_sum += err * err;
    y_sum += y;
    const std::size_t bin = std::min<std::size_t>(
        kBins - 1, static_cast<std::size_t>(std::floor(p * static_cast<double>(kBins))));
    ++b_cnt[bin];
    b_psum[bin] += p;
    b_ysum[bin] += y;
  }

  const double inv_n = 1.0 / static_cast<double>(n);
  const double y_bar = y_sum * inv_n;
  out_brier = brier_sum * inv_n;
  out_unc = y_bar * (1.0 - y_bar);
  out_bss = (out_unc > 1e-12) ? std::clamp(1.0 - out_brier / out_unc, -10.0, 1.0) : 0.0;

  double rel = 0.0;
  double res = 0.0;
  for (std::size_t k = 0; k < kBins; ++k) {
    if (b_cnt[k] == 0) continue;
    const double nk = static_cast<double>(b_cnt[k]);
    const double pk = b_psum[k] / nk;
    const double yk = b_ysum[k] / nk;
    rel += nk * (pk - yk) * (pk - yk);
    res += nk * (yk - y_bar) * (yk - y_bar);
  }
  out_rel = rel * inv_n;
  out_res = res * inv_n;
}

// Tie-safe Spearman rank correlation between two equal-length score vectors.
inline double compute_spearman(const std::vector<double>& x, const std::vector<double>& y) {
  const std::size_t n = std::min(x.size(), y.size());
  if (n < 3) return 0.0;

  auto to_ranks = [&](const std::vector<double>& v) {
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
      if (v[a] != v[b]) return v[a] < v[b];
      return a < b;
    });
    std::vector<double> r(n, 0.0);
    std::size_t i = 0;
    while (i < n) {
      std::size_t j = i + 1;
      while (j < n && v[order[j]] == v[order[i]]) ++j;
      const double avg = 0.5 * static_cast<double>(i + j - 1);
      for (std::size_t k = i; k < j; ++k) r[order[k]] = avg;
      i = j;
    }
    return r;
  };

  const auto rx = to_ranks(x);
  const auto ry = to_ranks(y);
  return klimax::psr::detail::pearson_corr(rx, ry);
}

inline double quantile_threshold(const std::vector<double>& v, double top_fraction) {
  if (v.empty()) return 0.0;
  std::vector<double> sorted = v;
  std::sort(sorted.begin(), sorted.end());
  const double q = std::clamp(1.0 - top_fraction, 0.0, 1.0);
  const std::size_t idx = std::min(
      sorted.size() - 1,
      static_cast<std::size_t>(std::floor(q * static_cast<double>(sorted.size() - 1))));
  return sorted[idx];
}

inline double compute_dice_alarm(const std::vector<double>& a,
                                 double tau_a,
                                 const std::vector<double>& b,
                                 double tau_b) {
  const std::size_t n = std::min(a.size(), b.size());
  std::size_t ca = 0, cb = 0, inter = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const bool aa = (a[i] >= tau_a);
    const bool bb = (b[i] >= tau_b);
    if (aa) ++ca;
    if (bb) ++cb;
    if (aa && bb) ++inter;
  }
  if (ca + cb == 0) return 0.0;
  return (2.0 * static_cast<double>(inter)) / static_cast<double>(ca + cb);
}

inline double compute_dice_binary(const std::vector<double>& scores,
                                  double tau,
                                  const std::vector<int>& binary_targets) {
  const std::size_t n = std::min(scores.size(), binary_targets.size());
  std::size_t ca = 0, cb = 0, inter = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const bool aa = (scores[i] >= tau);
    const bool bb = (binary_targets[i] != 0);
    if (aa) ++ca;
    if (bb) ++cb;
    if (aa && bb) ++inter;
  }
  if (ca + cb == 0) return 0.0;
  return (2.0 * static_cast<double>(inter)) / static_cast<double>(ca + cb);
}

// Evaluate SplitMetrics from raw scores & labels using a FROZEN training calibration.
inline SplitMetrics evaluate_split_metrics(const std::vector<double>& raw_scores,
                                           const std::vector<int>& labels,
                                           const TrainFitCalibration& cal,
                                           double mean_lead_norm = 0.0,
                                           double mean_lead_detected = 0.0,
                                           std::size_t peak_lead_bin = 0) {
  SplitMetrics m;
  const std::size_t n = raw_scores.size();
  m.n_total = n;
  if (n == 0 || labels.size() != n) return m;

  std::vector<double> oriented(n);
  std::size_t pos = 0;
  for (std::size_t i = 0; i < n; ++i) {
    oriented[i] = cal.sign * raw_scores[i];
    if (labels[i] == 1) ++pos;
  }
  m.n_pos = pos;
  m.prevalence = static_cast<double>(pos) / static_cast<double>(n);
  if (pos == 0 || pos == n) return m;

  m.roc_auc = compute_roc_auc(oriented, labels);
  m.pr_auc = compute_pr_auc(oriented, labels);
  m.pr_auc_norm = (m.prevalence < 1.0 - 1e-12)
                      ? std::clamp((m.pr_auc - m.prevalence) / (1.0 - m.prevalence), -1.0, 1.0)
                      : 0.0;

  m.ur_065 = compute_sarlin_ur(oriented, labels, cal.tau_065, 0.65);
  m.ur_075 = compute_sarlin_ur(oriented, labels, cal.tau_075, 0.75, &m.tpr_075, &m.fpr_075, &m.nsr_075);
  m.ur_085 = compute_sarlin_ur(oriented, labels, cal.tau_085, 0.85);

  compute_brier_murphy(oriented, labels, cal, m.brier, m.bss,
                       m.murphy_reliability, m.murphy_resolution, m.murphy_uncertainty);

  m.mean_lead_norm = std::clamp(mean_lead_norm, 0.0, 1.0);
  m.mean_lead_years_detected = std::max(0.0, mean_lead_detected);
  m.peak_lead_bin = std::min<std::size_t>(2, peak_lead_bin);

  m.f1_score = std::clamp(
      0.40 * std::max(0.0, m.pr_auc_norm) +
          0.30 * std::max(0.0, m.ur_075) +
          0.20 * std::max(0.0, m.bss) +
          0.10 * m.mean_lead_norm,
      0.0, 1.0);
  return m;
}

}  // namespace metrics

inline Json split_metrics_to_json(const SplitMetrics& m) {
  Json j = Json::object();
  j.set("n_total", Json(static_cast<double>(m.n_total)));
  j.set("n_pos", Json(static_cast<double>(m.n_pos)));
  j.set("prevalence", detail::finite_or_null(m.prevalence));
  j.set("roc_auc", detail::finite_or_null(m.roc_auc));
  j.set("pr_auc", detail::finite_or_null(m.pr_auc));
  j.set("pr_auc_norm", detail::finite_or_null(m.pr_auc_norm));
  j.set("ur_065", detail::finite_or_null(m.ur_065));
  j.set("ur_075", detail::finite_or_null(m.ur_075));
  j.set("ur_085", detail::finite_or_null(m.ur_085));
  j.set("nsr_075", detail::finite_or_null(m.nsr_075));
  j.set("tpr_075", detail::finite_or_null(m.tpr_075));
  j.set("fpr_075", detail::finite_or_null(m.fpr_075));
  j.set("brier", detail::finite_or_null(m.brier));
  j.set("bss", detail::finite_or_null(m.bss));
  j.set("murphy_reliability", detail::finite_or_null(m.murphy_reliability));
  j.set("murphy_resolution", detail::finite_or_null(m.murphy_resolution));
  j.set("murphy_uncertainty", detail::finite_or_null(m.murphy_uncertainty));
  j.set("mean_lead_norm", detail::finite_or_null(m.mean_lead_norm));
  j.set("mean_lead_years_detected", detail::finite_or_null(m.mean_lead_years_detected));
  j.set("peak_lead_bin", Json(static_cast<double>(m.peak_lead_bin)));
  j.set("f1_score", detail::finite_or_null(m.f1_score));
  return j;
}

// ============================================================================
// 4. Leak-Free Discovery Cache & Five-Pillar Empirical Fitness Evaluator
// ============================================================================

// Holds ONLY discovery-split rows (train + val, ZERO blind_test rows) in contiguous flat
// arrays so evolutionary search is fast, cache-friendly, and structurally blind to test data.
struct DiscoveryEvalCache {
  std::size_t n_rows = 0;
  std::size_t n_blocks = 0;
  std::size_t n_iaaft = 0;
  std::size_t n_rev = 0;
  std::size_t n_c3_rows = 0;
  std::size_t n_c3_pos = 0;

  std::vector<std::size_t> row_unit;
  std::vector<std::size_t> row_t;
  std::vector<std::size_t> row_block;
  std::vector<int> row_split;   // 0 = train, 1 = val
  std::vector<int> row_label;   // 0 or 1

  std::vector<std::size_t> train_indices;
  std::vector<std::size_t> val_indices;
  std::vector<std::vector<std::size_t>> block_row_indices;

  // Flat contiguous 19-D primitive tables for real, C1, C2, and surrogates
  std::vector<std::array<double, kNumPrimitives>> real_prim;
  std::vector<std::array<double, kNumPrimitives>> c1_prim;
  std::vector<std::array<double, kNumPrimitives>> c2_prim;
  std::vector<std::vector<std::array<double, kNumPrimitives>>> iaaft_prim;
  std::vector<std::vector<std::array<double, kNumPrimitives>>> rev_prim;

  // Reversible cyclical negative control rows in discovery (R_{u,t} == 1)
  std::vector<std::array<double, kNumPrimitives>> rev_ctrl_prim;

  // Channel C3 overlap subset inside discovery
  std::vector<std::size_t> c3_row_indices;
  std::vector<int> c3_targets;

  // Pre-onset lead-time event windows (indexes into real_prim for leads 1, 2, 3)
  struct OnsetWindowRef {
    std::array<std::int64_t, 3> lead_row_idx{-1, -1, -1};  // [0]=lead1 (t*-1), [1]=lead2, [2]=lead3
    int split = 0;
  };
  std::vector<OnsetWindowRef> onset_windows;
};

inline DiscoveryEvalCache build_discovery_eval_cache(const PanelDataset& panel,
                                                     const PrecomputedSlabs& slabs,
                                                     bool use_capped_labels = false) {
  DiscoveryEvalCache cache;
  cache.n_blocks = std::max<std::size_t>(1, panel.block_names.size());
  cache.n_iaaft = slabs.n_iaaft;
  cache.n_rev = slabs.n_rev;
  cache.block_row_indices.resize(cache.n_blocks);

  const std::size_t U = panel.units.size();
  // Map (u, t) -> flat row index for onset lead-time lookups
  std::vector<std::vector<std::int64_t>> ut_to_row(U);
  for (std::size_t u = 0; u < U; ++u) {
    ut_to_row[u].assign(panel.units[u].years.size(), -1);
  }

  for (std::size_t u = 0; u < U; ++u) {
    const auto& unit = panel.units[u];
    const auto& rslab = slabs.real_slabs[u];
    const auto& y_vec = (use_capped_labels && !unit.y_d3_capped.empty())
                            ? unit.y_d3_capped
                            : unit.y_d3_strict;
    const std::size_t T = unit.years.size();
    for (std::size_t t = 0; t < T; ++t) {
      if (t >= rslab.valid.size() || !rslab.valid[t]) continue;
      const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
      if (sp >= 2) continue;  // SEALED BLIND TEST: NEVER LOADED INTO DISCOVERY CACHE!

      // Collect reversible cyclical controls in discovery
      if (t < unit.rev_100.size() && unit.rev_100[t] == 1) {
        cache.rev_ctrl_prim.push_back(rslab.prim[t]);
      }

      if (t >= y_vec.size() || (y_vec[t] != 0 && y_vec[t] != 1)) continue;

      const std::size_t row = cache.n_rows++;
      ut_to_row[u][t] = static_cast<std::int64_t>(row);
      cache.row_unit.push_back(u);
      cache.row_t.push_back(t);
      const std::size_t bid = std::min(unit.block_id, cache.n_blocks - 1);
      cache.row_block.push_back(bid);
      cache.row_split.push_back(sp);
      cache.row_label.push_back(y_vec[t]);
      if (sp == 0) cache.train_indices.push_back(row);
      else cache.val_indices.push_back(row);
      cache.block_row_indices[bid].push_back(row);

      cache.real_prim.push_back(rslab.prim[t]);
      cache.c1_prim.push_back(
          (u < slabs.c1_slabs.size() && t < slabs.c1_slabs[u].prim.size() && slabs.c1_slabs[u].valid[t])
              ? slabs.c1_slabs[u].prim[t]
              : rslab.prim[t]);
      cache.c2_prim.push_back(
          (u < slabs.c2_slabs.size() && t < slabs.c2_slabs[u].prim.size() && slabs.c2_slabs[u].valid[t])
              ? slabs.c2_slabs[u].prim[t]
              : rslab.prim[t]);

      if (unit.has_c3_coverage && t < unit.c3_pre_onset.size()) {
        cache.c3_row_indices.push_back(row);
        cache.c3_targets.push_back(unit.c3_pre_onset[t]);
        ++cache.n_c3_rows;
        if (unit.c3_pre_onset[t] != 0) ++cache.n_c3_pos;
      }
    }
  }

  // Fallback if validation split was empty (e.g., short custom synthetic API panel):
  // deterministically assign last 30% of training indices as temporal validation.
  if (cache.val_indices.empty() && cache.train_indices.size() >= 10) {
    const std::size_t cut = (cache.train_indices.size() * 7) / 10;
    for (std::size_t k = cut; k < cache.train_indices.size(); ++k) {
      const std::size_t r = cache.train_indices[k];
      cache.row_split[r] = 1;
      cache.val_indices.push_back(r);
    }
    cache.train_indices.resize(cut);
  }

  // Populate flat surrogate primitive buffers aligned identically with real_prim
  cache.iaaft_prim.assign(cache.n_iaaft, std::vector<std::array<double, kNumPrimitives>>(cache.n_rows));
  for (std::size_t b = 0; b < cache.n_iaaft; ++b) {
    for (std::size_t r = 0; r < cache.n_rows; ++r) {
      const std::size_t u = cache.row_unit[r];
      const std::size_t t = cache.row_t[r];
      if (b < slabs.iaaft_slabs.size() && u < slabs.iaaft_slabs[b].size() &&
          t < slabs.iaaft_slabs[b][u].prim.size()) {
        cache.iaaft_prim[b][r] = slabs.iaaft_slabs[b][u].prim[t];
      }
    }
  }
  cache.rev_prim.assign(cache.n_rev, std::vector<std::array<double, kNumPrimitives>>(cache.n_rows));
  for (std::size_t b = 0; b < cache.n_rev; ++b) {
    for (std::size_t r = 0; r < cache.n_rows; ++r) {
      const std::size_t u = cache.row_unit[r];
      const std::size_t t = cache.row_t[r];
      if (b < slabs.rev_slabs.size() && u < slabs.rev_slabs[b].size() &&
          t < slabs.rev_slabs[b][u].prim.size()) {
        cache.rev_prim[b][r] = slabs.rev_slabs[b][u].prim[t];
      }
    }
  }

  // Collect discovery onset lead-time windows
  for (std::size_t u = 0; u < U; ++u) {
    const auto& unit = panel.units[u];
    const std::size_t T = unit.years.size();
    for (std::size_t t = 1; t < T; ++t) {
      if (t >= unit.onset_100.size() || unit.onset_100[t] != 1) continue;
      const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
      if (sp >= 2) continue;
      DiscoveryEvalCache::OnsetWindowRef ow;
      ow.split = sp;
      bool any_valid = false;
      for (std::size_t lag = 1; lag <= 3; ++lag) {
        if (t >= lag && ut_to_row[u][t - lag] >= 0) {
          ow.lead_row_idx[lag - 1] = ut_to_row[u][t - lag];
          any_valid = true;
        }
      }
      if (any_valid) cache.onset_windows.push_back(ow);
    }
  }

  return cache;
}

struct MarkerEvalReport {
  bool feasible = false;
  double constraint_violation = 1.0;

  // Five maximized pillars in [0, 1]
  double f1_predictive = 0.0;
  double f2_surrogate_null = 0.0;
  double f3_triangulation = 0.0;
  double f4_transferability = 0.0;
  double f5_parsimony = 0.0;
  double q_composite = 0.0;  // 0.30*F1 + 0.25*F2 + 0.15*F3 + 0.20*F4 + 0.10*F5

  std::size_t tree_size = 0;
  std::size_t tree_depth = 0;
  std::size_t complexity_tier = 0;
  std::size_t dominant_family = 4;
  std::size_t peak_lead_bin = 0;

  // Detailed discovery diagnostics
  TrainFitCalibration calibration;
  SplitMetrics train_metrics;
  SplitMetrics val_metrics;
  double p_iaaft = 1.0;
  double p_rev = 1.0;
  double far_rev = 1.0;
  double c1_c2_spearman = 0.0;
  double c1_c2_dice = 0.0;
  double c3_dice = 0.0;
  bool c3_active = false;
  double spatial_f1_mean = 0.0;
  double spatial_f1_min = 0.0;
  double temporal_stability = 0.0;
};

namespace detail {

inline void compute_lead_stats_from_scores(
    const std::vector<double>& oriented_scores,
    double tau_075,
    const std::vector<DiscoveryEvalCache::OnsetWindowRef>& onsets,
    int split_filter,  // -1 = all discovery, 0 = train, 1 = val
    double& out_lead_norm,
    double& out_lead_detected,
    std::size_t& out_peak_bin) {
  std::size_t n_events = 0;
  std::size_t n_detected = 0;
  double sum_lead_norm = 0.0;
  double sum_lead_det = 0.0;
  std::array<std::size_t, 3> lead_hits{0, 0, 0};
  std::array<std::size_t, 3> lead_avail{0, 0, 0};

  for (const auto& ow : onsets) {
    if (split_filter >= 0 && ow.split != split_filter) continue;
    ++n_events;
    std::size_t best_lead = 0;
    for (std::size_t lag = 1; lag <= 3; ++lag) {
      const std::int64_t r = ow.lead_row_idx[lag - 1];
      if (r < 0) continue;
      ++lead_avail[lag - 1];
      if (oriented_scores[static_cast<std::size_t>(r)] >= tau_075) {
        ++lead_hits[lag - 1];
        if (lag > best_lead) best_lead = lag;
      }
    }
    if (best_lead > 0) {
      ++n_detected;
      sum_lead_det += static_cast<double>(best_lead);
      sum_lead_norm += static_cast<double>(best_lead) / 3.0;
    }
  }

  out_lead_norm = (n_events > 0) ? (sum_lead_norm / static_cast<double>(n_events)) : 0.0;
  out_lead_detected = (n_detected > 0) ? (sum_lead_det / static_cast<double>(n_detected)) : 0.0;
  out_peak_bin = 0;
  double best_rate = -1.0;
  for (std::size_t b = 0; b < 3; ++b) {
    const double rate =
        (lead_avail[b] > 0) ? (static_cast<double>(lead_hits[b]) / static_cast<double>(lead_avail[b])) : 0.0;
    if (rate > best_rate + 1e-12) {
      best_rate = rate;
      out_peak_bin = b;
    }
  }
}

}  // namespace detail

// Evaluate a single STGP tree across all 5 empirical pillars on the leak-free DiscoveryEvalCache.
inline MarkerEvalReport evaluate_marker_five_pillars(
    const heuresis::programs::Signature& sig,
    const heuresis::programs::Tree& tree,
    const DiscoveryEvalCache& cache,
    klimax::psr::PurposeMode purpose_mode,
    const std::vector<std::string>& channel_names,
    std::size_t b_surr_limit = 0) {
  MarkerEvalReport rep;
  rep.tree_size = tree.size();

  // **************************************************************************
  // Pillar F5: Hard Admissibility & Parsimony Firewall (evaluated FIRST!)
  // **************************************************************************
  const auto fw = evaluate_full_firewall(purpose_mode, channel_names);
  if (!fw.admitted || tree.empty() || !heuresis::programs::well_sorted(sig, tree)) {
    rep.feasible = false;
    rep.constraint_violation = 1.0;
    return rep;
  }
  const std::size_t d = heuresis::programs::depth(sig, tree);
  rep.tree_depth = d;
  if (rep.tree_size > kMaxTreeSize || d > kMaxTreeDepth || cache.n_rows < 4) {
    rep.feasible = false;
    rep.constraint_violation = 1.0 +
                               static_cast<double>(rep.tree_size > kMaxTreeSize ? (rep.tree_size - kMaxTreeSize) : 0) +
                               static_cast<double>(d > kMaxTreeDepth ? (d - kMaxTreeDepth) : 0);
    return rep;
  }

  rep.feasible = true;
  rep.constraint_violation = 0.0;
  rep.complexity_tier = tree_complexity_tier(rep.tree_size);
  rep.dominant_family = tree_dominant_family(sig, tree);
  const double size_pen = std::max(0.0, static_cast<double>(rep.tree_size) - 3.0) / 12.0;
  const double depth_pen = std::max(0.0, static_cast<double>(d) - 2.0) / 2.0;
  rep.f5_parsimony = std::clamp(std::exp(-0.70 * size_pen - 0.30 * depth_pen), 0.0, 1.0);

  // Evaluate tree on all discovery real rows
  auto eval_table = [&](const std::vector<std::array<double, kNumPrimitives>>& tbl) {
    std::vector<double> out(tbl.size(), 0.0);
    for (std::size_t i = 0; i < tbl.size(); ++i) {
      const double val = heuresis::programs::interpret(sig, tree, tbl[i]);
      out[i] = detail::clamp_finite(val, -1e6, 1e6, 0.0);
    }
    return out;
  };

  const std::vector<double> all_raw = eval_table(cache.real_prim);

  // Partition train vs val raw scores & labels
  std::vector<double> tr_raw, va_raw;
  std::vector<int> tr_lbl, va_lbl;
  tr_raw.reserve(cache.train_indices.size());
  tr_lbl.reserve(cache.train_indices.size());
  for (std::size_t r : cache.train_indices) {
    tr_raw.push_back(all_raw[r]);
    tr_lbl.push_back(cache.row_label[r]);
  }
  va_raw.reserve(cache.val_indices.size());
  va_lbl.reserve(cache.val_indices.size());
  for (std::size_t r : cache.val_indices) {
    va_raw.push_back(all_raw[r]);
    va_lbl.push_back(cache.row_label[r]);
  }

  // Fit sign, thresholds, Platt calibration STRICTLY on training fold
  rep.calibration = metrics::fit_calibration_on_train(tr_raw, tr_lbl);

  std::vector<double> all_oriented(cache.n_rows, 0.0);
  for (std::size_t r = 0; r < cache.n_rows; ++r) {
    all_oriented[r] = rep.calibration.sign * all_raw[r];
  }

  // Lead-time diagnostics
  double tr_lead_norm = 0.0, tr_lead_det = 0.0;
  std::size_t tr_peak_bin = 0;
  detail::compute_lead_stats_from_scores(
      all_oriented, rep.calibration.tau_075, cache.onset_windows, 0,
      tr_lead_norm, tr_lead_det, tr_peak_bin);

  double va_lead_norm = 0.0, va_lead_det = 0.0;
  std::size_t va_peak_bin = 0;
  detail::compute_lead_stats_from_scores(
      all_oriented, rep.calibration.tau_075, cache.onset_windows, 1,
      va_lead_norm, va_lead_det, va_peak_bin);

  double all_lead_norm = 0.0, all_lead_det = 0.0;
  std::size_t all_peak_bin = 0;
  detail::compute_lead_stats_from_scores(
      all_oriented, rep.calibration.tau_075, cache.onset_windows, -1,
      all_lead_norm, all_lead_det, all_peak_bin);
  rep.peak_lead_bin = all_peak_bin;

  // **************************************************************************
  // Pillar F1: Pre-Onset Predictive Alignment
  // **************************************************************************
  rep.train_metrics = metrics::evaluate_split_metrics(
      tr_raw, tr_lbl, rep.calibration, tr_lead_norm, tr_lead_det, tr_peak_bin);
  rep.val_metrics = metrics::evaluate_split_metrics(
      va_raw, va_lbl, rep.calibration, va_lead_norm, va_lead_det, va_peak_bin);
  if (rep.val_metrics.n_pos > 0 && rep.val_metrics.n_pos < rep.val_metrics.n_total) {
    rep.f1_predictive = std::clamp(
        0.40 * rep.train_metrics.f1_score + 0.60 * rep.val_metrics.f1_score, 0.0, 1.0);
  } else {
    rep.f1_predictive = rep.train_metrics.f1_score;
  }

  // Real discovery PR-AUC for exact surrogate null comparison
  const double pr_auc_real = metrics::compute_pr_auc(all_oriented, cache.row_label);

  // **************************************************************************
  // Pillar F2: Surrogate Null Rejection & Reversible-Cycle False-Alarm Suppression
  // **************************************************************************
  const std::size_t n_iaaft_use =
      (b_surr_limit > 0) ? std::min(b_surr_limit, cache.n_iaaft) : cache.n_iaaft;
  const std::size_t n_rev_use =
      (b_surr_limit > 0) ? std::min(b_surr_limit, cache.n_rev) : cache.n_rev;

  if (n_iaaft_use > 0) {
    std::size_t ge_count = 0;
    std::vector<double> surr_scores(cache.n_rows, 0.0);
    for (std::size_t b = 0; b < n_iaaft_use; ++b) {
      for (std::size_t r = 0; r < cache.n_rows; ++r) {
        const double v = heuresis::programs::interpret(sig, tree, cache.iaaft_prim[b][r]);
        surr_scores[r] = rep.calibration.sign * detail::clamp_finite(v, -1e6, 1e6, 0.0);
      }
      const double pr_b = metrics::compute_pr_auc(surr_scores, cache.row_label);
      if (pr_b >= pr_auc_real - 1e-12) ++ge_count;
    }
    rep.p_iaaft = static_cast<double>(1 + ge_count) / static_cast<double>(n_iaaft_use + 1);
  } else {
    rep.p_iaaft = 1.0;
  }

  if (n_rev_use > 0) {
    std::size_t ge_count = 0;
    std::vector<double> surr_scores(cache.n_rows, 0.0);
    for (std::size_t b = 0; b < n_rev_use; ++b) {
      for (std::size_t r = 0; r < cache.n_rows; ++r) {
        const double v = heuresis::programs::interpret(sig, tree, cache.rev_prim[b][r]);
        surr_scores[r] = rep.calibration.sign * detail::clamp_finite(v, -1e6, 1e6, 0.0);
      }
      const double pr_b = metrics::compute_pr_auc(surr_scores, cache.row_label);
      if (pr_b >= pr_auc_real - 1e-12) ++ge_count;
    }
    rep.p_rev = static_cast<double>(1 + ge_count) / static_cast<double>(n_rev_use + 1);
  } else {
    rep.p_rev = 1.0;
  }

  if (!cache.rev_ctrl_prim.empty()) {
    std::size_t rev_alarms = 0;
    for (const auto& pvec : cache.rev_ctrl_prim) {
      const double v = heuresis::programs::interpret(sig, tree, pvec);
      const double s = rep.calibration.sign * detail::clamp_finite(v, -1e6, 1e6, 0.0);
      if (s >= rep.calibration.tau_075) ++rev_alarms;
    }
    rep.far_rev = static_cast<double>(rev_alarms) / static_cast<double>(cache.rev_ctrl_prim.size());
  } else {
    rep.far_rev = rep.val_metrics.fpr_075;
  }

  rep.f2_surrogate_null = std::clamp(
      0.40 * (1.0 - rep.p_iaaft) + 0.30 * (1.0 - rep.p_rev) + 0.30 * (1.0 - rep.far_rev),
      0.0, 1.0);

  // **************************************************************************
  // Pillar F3: Cross-IO Triangulation Concordance (C1 vs C2 + optional C3)
  // **************************************************************************
  {
    std::vector<double> s_c1(cache.n_rows, 0.0);
    std::vector<double> s_c2(cache.n_rows, 0.0);
    for (std::size_t r = 0; r < cache.n_rows; ++r) {
      const double v1 = heuresis::programs::interpret(sig, tree, cache.c1_prim[r]);
      const double v2 = heuresis::programs::interpret(sig, tree, cache.c2_prim[r]);
      s_c1[r] = rep.calibration.sign * detail::clamp_finite(v1, -1e6, 1e6, 0.0);
      s_c2[r] = rep.calibration.sign * detail::clamp_finite(v2, -1e6, 1e6, 0.0);
    }
    rep.c1_c2_spearman = metrics::compute_spearman(s_c1, s_c2);
    const double tau_c1 = metrics::quantile_threshold(s_c1, rep.calibration.alarm_rate_075);
    const double tau_c2 = metrics::quantile_threshold(s_c2, rep.calibration.alarm_rate_075);
    rep.c1_c2_dice = metrics::compute_dice_alarm(s_c1, tau_c1, s_c2, tau_c2);

    if (cache.n_c3_pos >= 3) {
      rep.c3_active = true;
      std::vector<double> c3_scores;
      c3_scores.reserve(cache.c3_row_indices.size());
      for (std::size_t r : cache.c3_row_indices) c3_scores.push_back(all_oriented[r]);
      rep.c3_dice = metrics::compute_dice_binary(c3_scores, rep.calibration.tau_075, cache.c3_targets);
      rep.f3_triangulation = std::clamp(
          0.40 * std::max(0.0, rep.c1_c2_spearman) +
              0.35 * rep.c1_c2_dice +
              0.25 * rep.c3_dice,
          0.0, 1.0);
    } else {
      rep.c3_active = false;
      rep.c3_dice = 0.0;
      rep.f3_triangulation = std::clamp(
          0.55 * std::max(0.0, rep.c1_c2_spearman) + 0.45 * rep.c1_c2_dice, 0.0, 1.0);
    }
  }

  // **************************************************************************
  // Pillar F4: Strict Blocked Spatiotemporal Transferability
  // **************************************************************************
  {
    std::vector<double> block_f1s;
    for (std::size_t g = 0; g < cache.n_blocks; ++g) {
      const auto& rows_g = cache.block_row_indices[g];
      if (rows_g.size() < 4) continue;
      std::vector<double> g_raw, notg_raw;
      std::vector<int> g_lbl, notg_lbl;
      std::size_t g_pos = 0;
      for (std::size_t r : rows_g) {
        g_raw.push_back(all_raw[r]);
        g_lbl.push_back(cache.row_label[r]);
        if (cache.row_label[r] == 1) ++g_pos;
      }
      if (g_pos < 2 || g_pos + 2 > rows_g.size()) continue;

      for (std::size_t r : cache.train_indices) {
        if (cache.row_block[r] == g) continue;
        notg_raw.push_back(all_raw[r]);
        notg_lbl.push_back(cache.row_label[r]);
      }
      if (notg_raw.size() < 4) continue;
      const auto cal_notg = metrics::fit_calibration_on_train(notg_raw, notg_lbl);
      const auto mg = metrics::evaluate_split_metrics(g_raw, g_lbl, cal_notg);
      block_f1s.push_back(mg.f1_score);
    }

    if (!block_f1s.empty()) {
      double sum_b = 0.0;
      double min_b = 1.0;
      for (double v : block_f1s) {
        sum_b += v;
        if (v < min_b) min_b = v;
      }
      rep.spatial_f1_mean = sum_b / static_cast<double>(block_f1s.size());
      rep.spatial_f1_min = min_b;
    } else {
      rep.spatial_f1_mean = rep.val_metrics.f1_score;
      rep.spatial_f1_min = rep.val_metrics.f1_score;
    }
    const double temp_gap = std::fabs(rep.train_metrics.f1_score - rep.val_metrics.f1_score);
    rep.temporal_stability = std::exp(-temp_gap);
    rep.f4_transferability = std::clamp(
        0.50 * rep.spatial_f1_mean + 0.30 * rep.spatial_f1_min + 0.20 * rep.temporal_stability,
        0.0, 1.0);
  }

  rep.q_composite = std::clamp(
      0.30 * rep.f1_predictive +
          0.25 * rep.f2_surrogate_null +
          0.15 * rep.f3_triangulation +
          0.20 * rep.f4_transferability +
          0.10 * rep.f5_parsimony,
      0.0, 1.0);
  return rep;
}

inline heuresis::search::Evaluation to_nsga2_evaluation(const MarkerEvalReport& rep) {
  heuresis::search::Evaluation e;
  e.objectives = {
      1.0 - rep.f1_predictive,
      1.0 - rep.f2_surrogate_null,
      1.0 - rep.f3_triangulation,
      1.0 - rep.f4_transferability,
      1.0 - rep.f5_parsimony};
  e.constraints = {rep.feasible ? 0.0 : rep.constraint_violation};
  e.descriptors = {
      static_cast<double>(rep.complexity_tier) + 0.5,
      static_cast<double>(rep.dominant_family) + 0.5,
      static_cast<double>(rep.peak_lead_bin) + 0.5};
  return e;
}

inline heuresis::search::Evaluation to_map_elites_evaluation(const MarkerEvalReport& rep) {
  heuresis::search::Evaluation e;
  e.objectives = {1.0 - rep.q_composite};
  e.constraints = {rep.feasible ? 0.0 : rep.constraint_violation};
  e.descriptors = {
      static_cast<double>(rep.complexity_tier) + 0.5,
      static_cast<double>(rep.dominant_family) + 0.5,
      static_cast<double>(rep.peak_lead_bin) + 0.5};
  return e;
}

// ============================================================================
// 5. Deterministic 5D Hypervolume Indicator (Halton Quasi-MC over [0, 1]^5)
// ============================================================================

inline double compute_hypervolume_5d_halton(
    const std::vector<heuresis::multiobjective::Point>& minimized_front,
    std::size_t n_samples = 2048) {
  if (minimized_front.empty()) return 0.0;
  constexpr std::array<std::size_t, 5> kPrimes = {2, 3, 5, 7, 11};

  auto halton = [](std::size_t index, std::size_t base) -> double {
    double f = 1.0;
    double r = 0.0;
    while (index > 0) {
      f /= static_cast<double>(base);
      r += f * static_cast<double>(index % base);
      index /= base;
    }
    return r;
  };

  std::size_t dominated_cnt = 0;
  for (std::size_t s = 1; s <= n_samples; ++s) {
    std::array<double, 5> pt{};
    for (std::size_t d = 0; d < 5; ++d) pt[d] = halton(s, kPrimes[d]);
    bool cov = false;
    for (const auto& f : minimized_front) {
      if (f.size() < 5) continue;
      if (f[0] <= pt[0] && f[1] <= pt[1] && f[2] <= pt[2] && f[3] <= pt[3] && f[4] <= pt[4]) {
        cov = true;
        break;
      }
    }
    if (cov) ++dominated_cnt;
  }
  return static_cast<double>(dominated_cnt) / static_cast<double>(n_samples);
}

// ============================================================================
// 6. Hybrid ST-NSGA-II + MAP-Elites Co-Evolution with Atomic Checkpoint/Resume
// ============================================================================

struct EvolutionConfig {
  std::size_t pop_size = 48;
  std::size_t generations = 40;
  std::size_t b_inner = 19;
  std::size_t b_final = 19;
  std::size_t migrate_interval = 10;
  std::size_t migrate_count = 4;
  std::uint64_t seed = 20261202ULL;
  std::uint32_t island = 0;
  double p_cx = 0.80;
  double p_mut = 0.35;
  klimax::psr::PurposeMode purpose_mode = klimax::psr::PurposeMode::PreventiveInfrastructureSupport;

  // Optional atomic JSON checkpointing for long runs & exact bit-identical --resume
  std::string checkpoint_path;
  std::size_t checkpoint_every = 25;
  bool resume = false;
  std::size_t stop_after_generation = 0;  // 0 => run full `generations`
};

struct GenerationTrace {
  std::size_t generation = 0;
  std::size_t pareto_front_size = 0;
  double hypervolume_5d = 0.0;
  double best_f1 = 0.0;
  double best_f2 = 0.0;
  double best_f3 = 0.0;
  double best_f4 = 0.0;
  double best_f5 = 0.0;
  double best_composite = 0.0;
  double map_elites_coverage = 0.0;
  double map_elites_qd_score = 0.0;
  double mean_ast_size = 0.0;
};

struct ArchiveEntry {
  heuresis::programs::Tree tree;
  std::string formula;
  std::size_t niche_cell = 0;
  MarkerEvalReport report;
};

struct EvolutionResult {
  FirewallAuditResult firewall;
  bool resumed_from_checkpoint = false;
  std::size_t completed_generations = 0;
  std::uint64_t seed = 0;
  OperatorStats op_stats;
  std::vector<GenerationTrace> traces;
  std::vector<ArchiveEntry> pareto_front;
  std::vector<ArchiveEntry> map_elites_archive;
  ArchiveEntry champion;
  double final_hypervolume_5d = 0.0;
  double final_map_elites_coverage = 0.0;
  double final_map_elites_qd_score = 0.0;
};

namespace detail {

inline Json eval_to_json(const heuresis::search::Evaluation& e) {
  Json j = Json::object();
  j.set("obj", Json(e.objectives));
  j.set("con", Json(e.constraints));
  j.set("desc", Json(e.descriptors));
  j.set("cost", Json(e.cost));
  j.set("failed", Json(e.status == heuresis::search::Status::failed));
  return j;
}

inline heuresis::search::Evaluation eval_from_json(const Json& j) {
  heuresis::search::Evaluation e;
  e.objectives = parse_double_vec(j["obj"], "obj");
  e.constraints = parse_double_vec(j["con"], "con");
  e.descriptors = parse_double_vec(j["desc"], "desc");
  e.cost = json_double(j, "cost", 1.0);
  e.status = json_bool(j, "failed", false) ? heuresis::search::Status::failed
                                           : heuresis::search::Status::ok;
  return e;
}

inline Json individual_to_json(const heuresis::search::Individual<heuresis::programs::Tree>& ind) {
  Json j = Json::object();
  j.set("ticket", Json(static_cast<double>(ind.ticket)));
  j.set("tree", tree_to_json(ind.genotype));
  j.set("eval", eval_to_json(ind.evaluation));
  j.set("op", Json(static_cast<double>(ind.origin.operation)));
  Json par = Json::array();
  for (auto p : ind.origin.parents) par.push(Json(static_cast<double>(p)));
  j.set("parents", std::move(par));
  return j;
}

inline heuresis::search::Individual<heuresis::programs::Tree> individual_from_json(const Json& j) {
  heuresis::search::Individual<heuresis::programs::Tree> ind;
  ind.ticket = json_u64(j, "ticket", 0);
  ind.genotype = tree_from_json(j["tree"]);
  ind.evaluation = eval_from_json(j["eval"]);
  ind.origin.operation = static_cast<std::uint32_t>(json_u64(j, "op", 0));
  if (j.has("parents") && j["parents"].is_array()) {
    for (const auto& p : j["parents"].as_array()) {
      ind.origin.parents.push_back(parse_exact_u64(p.as_number(), "parents"));
    }
  }
  return ind;
}

inline Json trace_to_json(const GenerationTrace& tr) {
  Json j = Json::object();
  j.set("generation", Json(static_cast<double>(tr.generation)));
  j.set("pareto_front_size", Json(static_cast<double>(tr.pareto_front_size)));
  j.set("hypervolume_5d", finite_or_null(tr.hypervolume_5d));
  j.set("best_f1", finite_or_null(tr.best_f1));
  j.set("best_f2", finite_or_null(tr.best_f2));
  j.set("best_f3", finite_or_null(tr.best_f3));
  j.set("best_f4", finite_or_null(tr.best_f4));
  j.set("best_f5", finite_or_null(tr.best_f5));
  j.set("best_composite", finite_or_null(tr.best_composite));
  j.set("map_elites_coverage", finite_or_null(tr.map_elites_coverage));
  j.set("map_elites_qd_score", finite_or_null(tr.map_elites_qd_score));
  j.set("mean_ast_size", finite_or_null(tr.mean_ast_size));
  return j;
}

inline GenerationTrace trace_from_json(const Json& j) {
  GenerationTrace tr;
  tr.generation = static_cast<std::size_t>(json_u64(j, "generation", 0));
  tr.pareto_front_size = static_cast<std::size_t>(json_u64(j, "pareto_front_size", 0));
  tr.hypervolume_5d = json_double(j, "hypervolume_5d", 0.0);
  tr.best_f1 = json_double(j, "best_f1", 0.0);
  tr.best_f2 = json_double(j, "best_f2", 0.0);
  tr.best_f3 = json_double(j, "best_f3", 0.0);
  tr.best_f4 = json_double(j, "best_f4", 0.0);
  tr.best_f5 = json_double(j, "best_f5", 0.0);
  tr.best_composite = json_double(j, "best_composite", 0.0);
  tr.map_elites_coverage = json_double(j, "map_elites_coverage", 0.0);
  tr.map_elites_qd_score = json_double(j, "map_elites_qd_score", 0.0);
  tr.mean_ast_size = json_double(j, "mean_ast_size", 0.0);
  return tr;
}

inline bool write_file_atomic(const std::string& path, const std::string& content) {
  const std::string tmp = path + ".tmp";
  {
    std::ofstream ofs(tmp, std::ios::binary | std::ios::trunc);
    if (!ofs) return false;
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    ofs.flush();
    if (!ofs) return false;
  }
  std::remove(path.c_str());
  return std::rename(tmp.c_str(), path.c_str()) == 0;
}

inline bool read_file_all(const std::string& path, std::string& out) {
  std::ifstream ifs(path, std::ios::binary);
  if (!ifs) return false;
  std::ostringstream ss;
  ss << ifs.rdbuf();
  out = ss.str();
  return !out.empty();
}

}  // namespace detail

inline EvolutionResult evolve_stgp_nsga2_map_elites(
    const PanelDataset& panel,
    const PrecomputedSlabs& slabs,
    const EvolutionConfig& cfg,
    bool use_capped_labels = false) {
  using namespace heuresis::programs;
  using Ind = heuresis::search::Individual<Tree>;

  EvolutionResult res;
  res.seed = cfg.seed;
  res.firewall = evaluate_full_firewall(cfg.purpose_mode, panel.channel_names);
  if (!res.firewall.admitted) {
    return res;
  }

  const PsrSignatureBundle bundle = build_psr_signature();
  const auto anchors = build_canonical_anchor_trees(bundle);
  const DiscoveryEvalCache cache = build_discovery_eval_cache(panel, slabs, use_capped_labels);

  const std::size_t pop_size = std::max<std::size_t>(4, cfg.pop_size);
  const std::size_t n_anchors = std::max<std::size_t>(1, pop_size / 10);
  const std::size_t me_breadth = std::max<std::size_t>(2, pop_size / 8);
  const Limits limits{kMaxTreeDepth, kMaxTreeSize, 3};

  // Check for existing checkpoint if --resume is active
  bool has_ckpt = false;
  std::size_t ckpt_gen = 0;
  std::uint64_t ckpt_me_serial = 0;
  std::size_t ckpt_init_counter = 0;
  std::vector<Ind> ckpt_nsga2_pool;
  std::vector<Ind> ckpt_me_elites;
  std::map<std::size_t, heuresis::search::Evaluation> cell_full_evals;

  if (cfg.resume && !cfg.checkpoint_path.empty()) {
    std::string raw;
    if (detail::read_file_all(cfg.checkpoint_path, raw)) {
      const Json ck = Json::parse(raw);
      if (detail::json_u64(ck, "seed", 0) == cfg.seed &&
          static_cast<std::size_t>(detail::json_u64(ck, "pop_size", 0)) == pop_size) {
        has_ckpt = true;
        res.resumed_from_checkpoint = true;
        ckpt_gen = static_cast<std::size_t>(detail::json_u64(ck, "completed_generations", 0));
        ckpt_me_serial = detail::json_u64(ck, "me_serial", 0);
        ckpt_init_counter = static_cast<std::size_t>(detail::json_u64(ck, "init_counter", 0));
        res.op_stats = operator_stats_from_json(ck["op_stats"]);
        for (const auto& tj : ck["traces"].as_array()) {
          res.traces.push_back(detail::trace_from_json(tj));
        }
        for (const auto& ij : ck["nsga2_select_pool"].as_array()) {
          ckpt_nsga2_pool.push_back(detail::individual_from_json(ij));
        }
        for (const auto& ej : ck["me_elites"].as_array()) {
          ckpt_me_elites.push_back(detail::individual_from_json(ej["ind"]));
          const std::size_t cid = static_cast<std::size_t>(detail::json_u64(ej, "cell", 0));
          cell_full_evals[cid] = detail::eval_from_json(ej["full_eval"]);
        }
      }
    }
  }

  // Fast-forward flag allows exact restoration of Nsga2::generation_ and MapElites::serial_
  bool fast_forward = false;
  std::size_t init_counter = 0;
  OperatorStats& stats_ref = res.op_stats;

  auto sample_tree = [&](calx::random::Stream& s) -> Tree {
    if (fast_forward) return Tree{};
    const std::size_t idx = init_counter++;
    if (idx < n_anchors) {
      ++stats_ref.anchor_seeded;
      return anchors[idx % anchors.size()];
    }
    ++stats_ref.ramped_initialized;
    const std::size_t r_idx = idx - n_anchors;
    for (int attempt = 0; attempt < 16; ++attempt) {
      Tree t = ramped(bundle.sig, bundle.sort_dimless, r_idx, 2, kMaxTreeDepth, s);
      if (!t.empty() && well_sorted(bundle.sig, t) && within(bundle.sig, t, limits)) {
        return t;
      }
    }
    return grow(bundle.sig, bundle.sort_dimless, 2, s);
  };

  heuresis::multiobjective::Kernels<Tree> nsga_kernels;
  nsga_kernels.initialise = sample_tree;
  nsga_kernels.crossover = [&](const Tree& a, const Tree& b, calx::random::Stream& s) -> std::pair<Tree, Tree> {
    if (fast_forward) return {Tree{}, Tree{}};
    return crossover_stgp_trees(bundle.sig, a, b, limits, s, stats_ref, cfg.p_cx);
  };
  nsga_kernels.mutate = [&](const Tree& x, calx::random::Stream& s) -> Tree {
    if (fast_forward) return Tree{};
    return mutate_stgp_tree(bundle.sig, x, limits, s, stats_ref, cfg.p_mut);
  };

  heuresis::search::Draws nsga_draws(cfg.seed, cfg.island);
  heuresis::multiobjective::Nsga2<Tree> nsga2(nsga_kernels, pop_size, nsga_draws);

  // MAP-Elites 6 x 5 x 3 = 90 behavioral niches
  heuresis::diversity::Grid grid(
      {0.0, 0.0, 0.0},
      {6.0, static_cast<double>(kNumFamilies), 3.0},
      {6, kNumFamilies, 3});
  heuresis::diversity::Kernels<Tree> me_kernels;
  me_kernels.initialise = [&](calx::random::Stream& s) -> Tree {
    if (fast_forward) return Tree{};
    return grow(bundle.sig, bundle.sort_dimless, 2, s);
  };
  me_kernels.mutate = [&](const Tree& x, calx::random::Stream& s) -> Tree {
    if (fast_forward) return Tree{};
    return mutate_stgp_tree(bundle.sig, x, limits, s, stats_ref, 1.0);
  };
  me_kernels.vary = [&](const Tree& a, const Tree& b, calx::random::Stream& s) -> Tree {
    if (fast_forward) return Tree{};
    return crossover_stgp_trees(bundle.sig, a, b, limits, s, stats_ref, 1.0).first;
  };

  heuresis::diversity::MapElites<Tree, heuresis::diversity::Grid>::Options me_opts;
  me_opts.initial = has_ckpt ? ckpt_me_serial : 0;
  me_opts.variation_probability = 0.50;
  me_opts.breadth = me_breadth;

  heuresis::search::Draws me_draws(cfg.seed ^ 0xD1B54A32D192ED03ULL, cfg.island + 1);
  heuresis::diversity::MapElites<Tree, heuresis::diversity::Grid> map_elites(
      me_kernels, grid, me_opts, me_draws);

  std::uint64_t me_serial = 0;
  std::vector<Ind> last_nsga2_select_pool;

  // Bit-exact fast-forward restoration from checkpoint
  if (has_ckpt && ckpt_gen > 0) {
    fast_forward = true;
    for (std::size_t g = 0; g < ckpt_gen; ++g) {
      auto cands = nsga2.ask(pop_size);
      std::vector<heuresis::search::Told> told;
      told.reserve(cands.size());
      for (const auto& c : cands) {
        told.push_back({c.ticket, heuresis::search::failure("ff")});
      }
      nsga2.tell(told);
    }
    if (ckpt_me_serial > 0) {
      auto me_ff = map_elites.ask(static_cast<std::size_t>(ckpt_me_serial));
      std::vector<heuresis::search::Told> told_me;
      told_me.reserve(me_ff.size());
      for (const auto& c : me_ff) {
        told_me.push_back({c.ticket, heuresis::search::failure("ff")});
      }
      map_elites.tell(told_me);
      me_serial = ckpt_me_serial;
    }
    fast_forward = false;
    init_counter = ckpt_init_counter;
    nsga2.inject(ckpt_nsga2_pool);
    map_elites.inject(ckpt_me_elites);
    last_nsga2_select_pool = std::move(ckpt_nsga2_pool);
  }

  const std::size_t target_gens =
      (cfg.stop_after_generation > 0)
          ? std::min(cfg.generations, cfg.stop_after_generation)
          : cfg.generations;

  auto save_checkpoint = [&](std::size_t g_done) {
    if (cfg.checkpoint_path.empty()) return;
    Json ck = Json::object();
    ck.set("seed", Json(static_cast<double>(cfg.seed)));
    ck.set("pop_size", Json(static_cast<double>(pop_size)));
    ck.set("completed_generations", Json(static_cast<double>(g_done)));
    ck.set("me_serial", Json(static_cast<double>(me_serial)));
    ck.set("init_counter", Json(static_cast<double>(init_counter)));
    ck.set("op_stats", operator_stats_to_json(res.op_stats));
    Json tr_arr = Json::array();
    for (const auto& tr : res.traces) tr_arr.push(detail::trace_to_json(tr));
    ck.set("traces", std::move(tr_arr));
    Json pool_arr = Json::array();
    for (const auto& ind : last_nsga2_select_pool) pool_arr.push(detail::individual_to_json(ind));
    ck.set("nsga2_select_pool", std::move(pool_arr));
    Json me_arr = Json::array();
    for (std::size_t cell : map_elites.archive().filled()) {
      const auto& el = *map_elites.archive().elite(cell);
      Json item = Json::object();
      item.set("cell", Json(static_cast<double>(cell)));
      item.set("ind", detail::individual_to_json(el));
      item.set("full_eval", detail::eval_to_json(cell_full_evals[cell]));
      me_arr.push(std::move(item));
    }
    ck.set("me_elites", std::move(me_arr));
    (void)detail::write_file_atomic(cfg.checkpoint_path, ck.dump());
  };

  for (std::size_t g = ckpt_gen; g < target_gens; ++g) {
    // 1. Deterministic main-thread ask() from NSGA-II and co-evolving MAP-Elites
    auto nsga_cands = nsga2.ask(pop_size);
    std::vector<heuresis::search::Candidate<Tree>> me_cands;
    if (g >= 1 && map_elites.archive().size() > 0) {
      me_cands = map_elites.ask(me_breadth);
      me_serial += me_cands.size();
    }

    const std::size_t n_nsga = nsga_cands.size();
    const std::size_t n_me = me_cands.size();
    const std::size_t n_total = n_nsga + n_me;

    // 2. Parallel OpenMP evaluation writing strictly into deterministic indexed slots
    std::vector<MarkerEvalReport> reports(n_total);
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
    for (std::int64_t ii = 0; ii < static_cast<std::int64_t>(n_total); ++ii) {
      const std::size_t i = static_cast<std::size_t>(ii);
      const Tree& tree = (i < n_nsga) ? nsga_cands[i].genotype : me_cands[i - n_nsga].genotype;
      reports[i] = evaluate_marker_five_pillars(
          bundle.sig, tree, cache, cfg.purpose_mode, panel.channel_names, cfg.b_inner);
    }

    // 3. Deterministic main-thread tell() and archive updates in exact ticket order
    std::vector<heuresis::search::Told> nsga_told;
    nsga_told.reserve(n_nsga);
    std::vector<Ind> to_me_inject;
    to_me_inject.reserve(n_nsga);

    // Track exact pre-select pool so checkpoint/resume reproduces crowding_ bit-identically
    std::vector<Ind> next_pool = nsga2.population();
    next_pool.reserve(next_pool.size() + n_nsga);

    for (std::size_t i = 0; i < n_nsga; ++i) {
      if (!reports[i].feasible) ++res.op_stats.infeasible_rejected;
      const auto ev5 = to_nsga2_evaluation(reports[i]);
      nsga_told.push_back({nsga_cands[i].ticket, ev5});
      next_pool.push_back({nsga_cands[i].ticket, nsga_cands[i].genotype, ev5, nsga_cands[i].origin});

      const auto ev_me = to_map_elites_evaluation(reports[i]);
      Ind me_ind{nsga_cands[i].ticket, nsga_cands[i].genotype, ev_me, nsga_cands[i].origin};
      const std::size_t cid = grid.cell(ev_me.descriptors);
      const auto& cur = map_elites.archive().elite(cid);
      if (!ev_me.failed() && (!cur || heuresis::search::better(ev_me, cur->evaluation))) {
        cell_full_evals[cid] = ev5;
      }
      to_me_inject.push_back(std::move(me_ind));
    }

    nsga2.tell(nsga_told);
    map_elites.inject(to_me_inject);
    last_nsga2_select_pool = std::move(next_pool);

    if (n_me > 0) {
      std::vector<heuresis::search::Told> me_told;
      me_told.reserve(n_me);
      for (std::size_t j = 0; j < n_me; ++j) {
        const std::size_t idx = n_nsga + j;
        if (!reports[idx].feasible) ++res.op_stats.infeasible_rejected;
        const auto ev5 = to_nsga2_evaluation(reports[idx]);
        const auto ev_me = to_map_elites_evaluation(reports[idx]);
        const std::size_t cid = grid.cell(ev_me.descriptors);
        const auto& cur = map_elites.archive().elite(cid);
        if (!ev_me.failed() && (!cur || heuresis::search::better(ev_me, cur->evaluation))) {
          cell_full_evals[cid] = ev5;
        }
        me_told.push_back({me_cands[j].ticket, ev_me});
      }
      map_elites.tell(me_told);
    }

    // 4. Periodic elite migration from MAP-Elites into NSGA-II
    if (cfg.migrate_interval > 0 && cfg.migrate_count > 0 &&
        (g + 1) % cfg.migrate_interval == 0 && map_elites.archive().size() > 0) {
      const auto raw_migs = map_elites.emigrants(cfg.migrate_count);
      std::vector<Ind> migs5;
      migs5.reserve(raw_migs.size());
      for (const auto& m : raw_migs) {
        const std::size_t cid = grid.cell(m.evaluation.descriptors);
        auto it = cell_full_evals.find(cid);
        if (it != cell_full_evals.end()) {
          migs5.push_back({m.ticket, m.genotype, it->second, m.origin});
        }
      }
      if (!migs5.empty()) {
        std::vector<Ind> mig_pool = nsga2.population();
        mig_pool.insert(mig_pool.end(), migs5.begin(), migs5.end());
        nsga2.inject(migs5);
        last_nsga2_select_pool = std::move(mig_pool);
      }
    }

    // 5. Record generation trace
    GenerationTrace tr;
    tr.generation = g + 1;
    const auto front_pts = nsga2.front();
    tr.pareto_front_size = front_pts.size();
    tr.hypervolume_5d = compute_hypervolume_5d_halton(front_pts, 1024);

    double size_sum = 0.0;
    for (const auto& ind : nsga2.population()) {
      size_sum += static_cast<double>(ind.genotype.size());
      if (ind.evaluation.feasible() && ind.evaluation.objectives.size() >= 5) {
        const double f1 = 1.0 - ind.evaluation.objectives[0];
        const double f2 = 1.0 - ind.evaluation.objectives[1];
        const double f3 = 1.0 - ind.evaluation.objectives[2];
        const double f4 = 1.0 - ind.evaluation.objectives[3];
        const double f5 = 1.0 - ind.evaluation.objectives[4];
        const double qc = 0.30 * f1 + 0.25 * f2 + 0.15 * f3 + 0.20 * f4 + 0.10 * f5;
        tr.best_f1 = std::max(tr.best_f1, f1);
        tr.best_f2 = std::max(tr.best_f2, f2);
        tr.best_f3 = std::max(tr.best_f3, f3);
        tr.best_f4 = std::max(tr.best_f4, f4);
        tr.best_f5 = std::max(tr.best_f5, f5);
        tr.best_composite = std::max(tr.best_composite, qc);
      }
    }
    tr.mean_ast_size = nsga2.population().empty()
                           ? 0.0
                           : (size_sum / static_cast<double>(nsga2.population().size()));
    tr.map_elites_coverage = map_elites.archive().coverage();
    tr.map_elites_qd_score = map_elites.archive().qd_score(1.0);
    res.traces.push_back(tr);

    if (!cfg.checkpoint_path.empty() && cfg.checkpoint_every > 0 &&
        ((g + 1) % cfg.checkpoint_every == 0 || (g + 1) == target_gens)) {
      save_checkpoint(g + 1);
    }
  }

  res.completed_generations = target_gens;

  // 6. Final high-precision verification (B_final surrogates) of Pareto front & MAP-Elites archive
  const auto& pop = nsga2.population();
  const auto& ranks = nsga2.ranks();
  std::vector<Tree> front_trees;
  std::set<std::string> seen_front;
  for (std::size_t i = 0; i < pop.size(); ++i) {
    if (i < ranks.size() && ranks[i] == 0 && pop[i].evaluation.feasible()) {
      const std::string form = to_string(bundle.sig, pop[i].genotype);
      if (seen_front.insert(form).second) {
        front_trees.push_back(pop[i].genotype);
      }
    }
  }

  std::vector<std::pair<std::size_t, Tree>> me_trees;
  for (std::size_t cell : map_elites.archive().filled()) {
    const auto& el = *map_elites.archive().elite(cell);
    if (el.evaluation.feasible()) {
      me_trees.emplace_back(cell, el.genotype);
    }
  }

  res.pareto_front.resize(front_trees.size());
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (std::int64_t ii = 0; ii < static_cast<std::int64_t>(front_trees.size()); ++ii) {
    const std::size_t i = static_cast<std::size_t>(ii);
    ArchiveEntry ae;
    ae.tree = front_trees[i];
    ae.formula = to_string(bundle.sig, ae.tree);
    ae.report = evaluate_marker_five_pillars(
        bundle.sig, ae.tree, cache, cfg.purpose_mode, panel.channel_names, cfg.b_final);
    ae.niche_cell = grid.cell(to_nsga2_evaluation(ae.report).descriptors);
    res.pareto_front[i] = std::move(ae);
  }

  res.map_elites_archive.resize(me_trees.size());
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (std::int64_t ii = 0; ii < static_cast<std::int64_t>(me_trees.size()); ++ii) {
    const std::size_t i = static_cast<std::size_t>(ii);
    ArchiveEntry ae;
    ae.niche_cell = me_trees[i].first;
    ae.tree = me_trees[i].second;
    ae.formula = to_string(bundle.sig, ae.tree);
    ae.report = evaluate_marker_five_pillars(
        bundle.sig, ae.tree, cache, cfg.purpose_mode, panel.channel_names, cfg.b_final);
    res.map_elites_archive[i] = std::move(ae);
  }

  // Deterministic ordering by descending composite quality, then formula string
  auto entry_better = [](const ArchiveEntry& a, const ArchiveEntry& b) {
    if (std::fabs(a.report.q_composite - b.report.q_composite) > 1e-12) {
      return a.report.q_composite > b.report.q_composite;
    }
    return a.formula < b.formula;
  };
  std::sort(res.pareto_front.begin(), res.pareto_front.end(), entry_better);
  std::sort(res.map_elites_archive.begin(), res.map_elites_archive.end(), entry_better);

  if (!res.pareto_front.empty()) {
    res.champion = res.pareto_front.front();
  } else if (!res.map_elites_archive.empty()) {
    res.champion = res.map_elites_archive.front();
  }

  std::vector<heuresis::multiobjective::Point> final_pts;
  for (const auto& ae : res.pareto_front) {
    if (ae.report.feasible) final_pts.push_back(to_nsga2_evaluation(ae.report).objectives);
  }
  res.final_hypervolume_5d = compute_hypervolume_5d_halton(final_pts, 2048);
  res.final_map_elites_coverage = map_elites.archive().coverage();
  res.final_map_elites_qd_score = map_elites.archive().qd_score(1.0);
  return res;
}

inline Json archive_entry_to_json(const ArchiveEntry& ae) {
  Json j = Json::object();
  j.set("formula", Json(ae.formula));
  j.set("tree", tree_to_json(ae.tree));
  j.set("niche_cell", Json(static_cast<double>(ae.niche_cell)));
  j.set("tree_size", Json(static_cast<double>(ae.report.tree_size)));
  j.set("tree_depth", Json(static_cast<double>(ae.report.tree_depth)));
  j.set("complexity_tier", Json(static_cast<double>(ae.report.complexity_tier)));
  j.set("dominant_family", Json(kFamilyNames[std::min(ae.report.dominant_family, kNumFamilies - 1)]));
  j.set("peak_lead_bin", Json(static_cast<double>(ae.report.peak_lead_bin)));
  j.set("feasible", Json(ae.report.feasible));
  j.set("f1_predictive", detail::finite_or_null(ae.report.f1_predictive));
  j.set("f2_surrogate_null", detail::finite_or_null(ae.report.f2_surrogate_null));
  j.set("f3_triangulation", detail::finite_or_null(ae.report.f3_triangulation));
  j.set("f4_transferability", detail::finite_or_null(ae.report.f4_transferability));
  j.set("f5_parsimony", detail::finite_or_null(ae.report.f5_parsimony));
  j.set("q_composite", detail::finite_or_null(ae.report.q_composite));
  j.set("p_iaaft", detail::finite_or_null(ae.report.p_iaaft));
  j.set("p_rev", detail::finite_or_null(ae.report.p_rev));
  j.set("far_rev", detail::finite_or_null(ae.report.far_rev));
  j.set("c1_c2_spearman", detail::finite_or_null(ae.report.c1_c2_spearman));
  j.set("c1_c2_dice", detail::finite_or_null(ae.report.c1_c2_dice));
  j.set("c3_dice", detail::finite_or_null(ae.report.c3_dice));
  j.set("c3_active", Json(ae.report.c3_active));
  j.set("spatial_f1_mean", detail::finite_or_null(ae.report.spatial_f1_mean));
  j.set("spatial_f1_min", detail::finite_or_null(ae.report.spatial_f1_min));
  j.set("temporal_stability", detail::finite_or_null(ae.report.temporal_stability));
  j.set("train_metrics", split_metrics_to_json(ae.report.train_metrics));
  j.set("val_metrics", split_metrics_to_json(ae.report.val_metrics));
  return j;
}

// ============================================================================
// 7. Blind Test & Stage A vs Stage B vs CSD vs Linear Baseline Benchmarking
// ============================================================================

struct MethodAuditRow {
  std::string name;
  std::string category;  // "StageA_PSR", "Classical_CSD", "Linear_Statistical", "StageB_LocalEq"
  std::string formula;
  SplitMetrics train_metrics;
  SplitMetrics val_metrics;
  SplitMetrics blind_metrics;
  SplitMetrics blind_capped_metrics;
  SplitMetrics blind_theta_075;
  SplitMetrics blind_theta_125;
  double blind_far_rev = 0.0;
  double blind_p_iaaft = 1.0;
  double blind_p_rev = 1.0;
  double blind_c1_c2_spearman = 0.0;
  double blind_c1_c2_dice = 0.0;
  double blind_c3_dice = 0.0;
};

struct BenchmarkReport {
  FirewallAuditResult firewall;
  std::vector<MethodAuditRow> methods;
};

namespace detail {

// Fit L2-regularized multivariate logistic regression strictly on training matrix X_tr (N x P).
inline std::vector<double> fit_ridge_logistic(const std::vector<std::vector<double>>& X_tr,
                                              const std::vector<int>& y_tr,
                                              double ridge_lambda = 1.0) {
  if (X_tr.empty() || X_tr[0].empty()) return {};
  const std::size_t n = X_tr.size();
  const std::size_t p = X_tr[0].size();
  const std::size_t m = p + 1;  // intercept + p features
  std::vector<double> w(m, 0.0);

  for (int iter = 0; iter < 25; ++iter) {
    std::vector<double> grad(m, 0.0);
    std::vector<std::vector<double>> H(m, std::vector<double>(m, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
      double z = w[0];
      for (std::size_t j = 0; j < p; ++j) z += w[j + 1] * X_tr[i][j];
      const double pr = metrics::sigmoid(z);
      const double err = pr - static_cast<double>(y_tr[i]);
      const double wt = std::max(1e-6, pr * (1.0 - pr));
      grad[0] += err;
      H[0][0] += wt;
      for (std::size_t j = 0; j < p; ++j) {
        const double xij = X_tr[i][j];
        grad[j + 1] += err * xij;
        H[0][j + 1] += wt * xij;
        H[j + 1][0] += wt * xij;
        for (std::size_t k = j; k < p; ++k) {
          const double v = wt * xij * X_tr[i][k];
          H[j + 1][k + 1] += v;
          if (k != j) H[k + 1][j + 1] += v;
        }
      }
    }
    H[0][0] += 1e-4;
    for (std::size_t j = 1; j < m; ++j) {
      grad[j] += ridge_lambda * w[j];
      H[j][j] += ridge_lambda;
    }
    std::vector<double> step;
    if (!klimax::psr::detail::solve_spd_or_general(H, grad, step)) break;
    double norm_step = 0.0;
    for (std::size_t j = 0; j < m; ++j) {
      const double d = std::clamp(step[j], -3.0, 3.0);
      w[j] -= d;
      norm_step += std::fabs(d);
    }
    if (norm_step < 1e-6) break;
  }
  return w;
}

inline double predict_linear_score(const std::vector<double>& w, const std::vector<double>& x) {
  if (w.size() != x.size() + 1) return 0.0;
  double z = w[0];
  for (std::size_t j = 0; j < x.size(); ++j) z += w[j + 1] * x[j];
  return clamp_finite(z, -50.0, 50.0, 0.0);
}

// Evaluate any unit-time score grid scores_ut[u][t] across train, val, sealed blind_test,
// sensitivity thresholds theta in {0.75, 1.25}, reversible controls, and optional C3.
inline MethodAuditRow audit_score_grid_full(
    const PanelDataset& panel,
    const PrecomputedSlabs& slabs,
    const std::string& name,
    const std::string& category,
    const std::string& formula,
    const std::vector<std::vector<double>>& scores_ut,
    const std::vector<std::vector<double>>* c1_scores_ut = nullptr,
    const std::vector<std::vector<double>>* c2_scores_ut = nullptr,
    const std::vector<std::vector<std::vector<double>>>* iaaft_scores_but = nullptr,
    const std::vector<std::vector<std::vector<double>>>* rev_scores_but = nullptr) {
  MethodAuditRow row;
  row.name = name;
  row.category = category;
  row.formula = formula;

  const std::size_t U = panel.units.size();
  auto collect_split = [&](int target_split,
                           int label_mode,  // 0=d3_strict, 1=d3_capped, 2=d3_075, 3=d3_125
                           std::vector<double>& sc_out,
                           std::vector<int>& lb_out) {
    sc_out.clear();
    lb_out.clear();
    for (std::size_t u = 0; u < U; ++u) {
      const auto& unit = panel.units[u];
      const auto& rslab = slabs.real_slabs[u];
      const auto& yv = (label_mode == 1 && !unit.y_d3_capped.empty()) ? unit.y_d3_capped
                       : (label_mode == 2 && !unit.y_d3_075_strict.empty()) ? unit.y_d3_075_strict
                       : (label_mode == 3 && !unit.y_d3_125_strict.empty()) ? unit.y_d3_125_strict
                                                                            : unit.y_d3_strict;
      const std::size_t T = unit.years.size();
      for (std::size_t t = 0; t < T; ++t) {
        if (t >= rslab.valid.size() || !rslab.valid[t]) continue;
        const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
        if (sp != target_split) continue;
        if (t >= yv.size() || (yv[t] != 0 && yv[t] != 1)) continue;
        sc_out.push_back(scores_ut[u][t]);
        lb_out.push_back(yv[t]);
      }
    }
  };

  auto compute_split_lead = [&](int target_split, const TrainFitCalibration& cal,
                                double& out_norm, double& out_det, std::size_t& out_bin) {
    std::size_t n_ev = 0, n_det = 0;
    double sum_ln = 0.0, sum_ld = 0.0;
    std::array<std::size_t, 3> hits{0, 0, 0}, avail{0, 0, 0};
    for (std::size_t u = 0; u < U; ++u) {
      const auto& unit = panel.units[u];
      const auto& rslab = slabs.real_slabs[u];
      const std::size_t T = unit.years.size();
      for (std::size_t t = 1; t < T; ++t) {
        if (t >= unit.onset_100.size() || unit.onset_100[t] != 1) continue;
        const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
        if (sp != target_split) continue;
        bool has_any = false;
        std::size_t best_lag = 0;
        for (std::size_t lag = 1; lag <= 3; ++lag) {
          if (t < lag) continue;
          const std::size_t tp = t - lag;
          if (tp >= rslab.valid.size() || !rslab.valid[tp]) continue;
          if (tp < unit.split.size() && unit.split[tp] != target_split) continue;
          has_any = true;
          ++avail[lag - 1];
          if (cal.sign * scores_ut[u][tp] >= cal.tau_075) {
            ++hits[lag - 1];
            if (lag > best_lag) best_lag = lag;
          }
        }
        if (has_any) {
          ++n_ev;
          if (best_lag > 0) {
            ++n_det;
            sum_ld += static_cast<double>(best_lag);
            sum_ln += static_cast<double>(best_lag) / 3.0;
          }
        }
      }
    }
    out_norm = (n_ev > 0) ? (sum_ln / static_cast<double>(n_ev)) : 0.0;
    out_det = (n_det > 0) ? (sum_ld / static_cast<double>(n_det)) : 0.0;
    out_bin = 0;
    double br = -1.0;
    for (std::size_t b = 0; b < 3; ++b) {
      const double rate = (avail[b] > 0) ? (static_cast<double>(hits[b]) / static_cast<double>(avail[b])) : 0.0;
      if (rate > br + 1e-12) {
        br = rate;
        out_bin = b;
      }
    }
  };

  std::vector<double> tr_s, va_s, bl_s, bl_cap_s, bl_075_s, bl_125_s;
  std::vector<int> tr_y, va_y, bl_y, bl_cap_y, bl_075_y, bl_125_y;
  collect_split(0, 0, tr_s, tr_y);
  collect_split(1, 0, va_s, va_y);
  collect_split(2, 0, bl_s, bl_y);
  collect_split(2, 1, bl_cap_s, bl_cap_y);
  collect_split(2, 2, bl_075_s, bl_075_y);
  collect_split(2, 3, bl_125_s, bl_125_y);

  // Fit calibration strictly on training split
  const auto cal = metrics::fit_calibration_on_train(tr_s, tr_y);

  double ln = 0.0, ld = 0.0;
  std::size_t pb = 0;
  compute_split_lead(0, cal, ln, ld, pb);
  row.train_metrics = metrics::evaluate_split_metrics(tr_s, tr_y, cal, ln, ld, pb);

  compute_split_lead(1, cal, ln, ld, pb);
  row.val_metrics = metrics::evaluate_split_metrics(va_s, va_y, cal, ln, ld, pb);

  compute_split_lead(2, cal, ln, ld, pb);
  row.blind_metrics = metrics::evaluate_split_metrics(bl_s, bl_y, cal, ln, ld, pb);
  row.blind_capped_metrics = metrics::evaluate_split_metrics(bl_cap_s, bl_cap_y, cal, ln, ld, pb);
  row.blind_theta_075 = metrics::evaluate_split_metrics(bl_075_s, bl_075_y, cal, ln, ld, pb);
  row.blind_theta_125 = metrics::evaluate_split_metrics(bl_125_s, bl_125_y, cal, ln, ld, pb);

  // Reversible control FAR on blind split (fallback to all splits if blind has none)
  std::size_t rev_tot = 0, rev_al = 0;
  for (std::size_t u = 0; u < U; ++u) {
    const auto& unit = panel.units[u];
    const auto& rslab = slabs.real_slabs[u];
    for (std::size_t t = 0; t < unit.years.size(); ++t) {
      if (t >= rslab.valid.size() || !rslab.valid[t]) continue;
      if (t < unit.split.size() && unit.split[t] != 2) continue;
      if (t < unit.rev_100.size() && unit.rev_100[t] == 1) {
        ++rev_tot;
        if (cal.sign * scores_ut[u][t] >= cal.tau_075) ++rev_al;
      }
    }
  }
  row.blind_far_rev = (rev_tot > 0) ? (static_cast<double>(rev_al) / static_cast<double>(rev_tot)) : 0.0;

  // Blind C1 vs C2 triangulation and C3 overlap
  const int eval_sp = (!bl_s.empty()) ? 2 : 1;
  if (c1_scores_ut && c2_scores_ut) {
    std::vector<double> c1v, c2v;
    for (std::size_t u = 0; u < U; ++u) {
      const auto& unit = panel.units[u];
      const auto& rslab = slabs.real_slabs[u];
      for (std::size_t t = 0; t < unit.years.size(); ++t) {
        if (t >= rslab.valid.size() || !rslab.valid[t]) continue;
        const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
        if (sp != eval_sp) continue;
        c1v.push_back(cal.sign * (*c1_scores_ut)[u][t]);
        c2v.push_back(cal.sign * (*c2_scores_ut)[u][t]);
      }
    }
    row.blind_c1_c2_spearman = metrics::compute_spearman(c1v, c2v);
    const double t1 = metrics::quantile_threshold(c1v, cal.alarm_rate_075);
    const double t2 = metrics::quantile_threshold(c2v, cal.alarm_rate_075);
    row.blind_c1_c2_dice = metrics::compute_dice_alarm(c1v, t1, c2v, t2);
  }
  {
    std::vector<double> c3_sc;
    std::vector<int> c3_tg;
    for (std::size_t u = 0; u < U; ++u) {
      const auto& unit = panel.units[u];
      if (!unit.has_c3_coverage) continue;
      const auto& rslab = slabs.real_slabs[u];
      for (std::size_t t = 0; t < unit.years.size(); ++t) {
        if (t >= rslab.valid.size() || !rslab.valid[t]) continue;
        const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
        if (sp != eval_sp) continue;
        if (t < unit.c3_pre_onset.size()) {
          c3_sc.push_back(cal.sign * scores_ut[u][t]);
          c3_tg.push_back(unit.c3_pre_onset[t]);
        }
      }
    }
    if (!c3_tg.empty()) {
      row.blind_c3_dice = metrics::compute_dice_binary(c3_sc, cal.tau_075, c3_tg);
    }
  }

  // Blind surrogate null p-values (if surrogate score tensors supplied)
  const auto& target_y = (!bl_y.empty()) ? bl_y : va_y;
  const double target_pr = (!bl_y.empty()) ? row.blind_metrics.pr_auc : row.val_metrics.pr_auc;
  auto compute_surr_p = [&](const std::vector<std::vector<std::vector<double>>>& s_but) -> double {
    if (s_but.empty() || target_y.empty()) return 1.0;
    std::size_t ge = 0;
    std::vector<double> sb;
    sb.reserve(target_y.size());
    for (std::size_t b = 0; b < s_but.size(); ++b) {
      sb.clear();
      for (std::size_t u = 0; u < U; ++u) {
        const auto& unit = panel.units[u];
        const auto& rslab = slabs.real_slabs[u];
        const auto& yv = unit.y_d3_strict;
        for (std::size_t t = 0; t < unit.years.size(); ++t) {
          if (t >= rslab.valid.size() || !rslab.valid[t]) continue;
          const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
          if (sp != eval_sp) continue;
          if (t >= yv.size() || (yv[t] != 0 && yv[t] != 1)) continue;
          sb.push_back(cal.sign * s_but[b][u][t]);
        }
      }
      if (metrics::compute_pr_auc(sb, target_y) >= target_pr - 1e-12) ++ge;
    }
    return static_cast<double>(1 + ge) / static_cast<double>(s_but.size() + 1);
  };
  if (iaaft_scores_but) row.blind_p_iaaft = compute_surr_p(*iaaft_scores_but);
  if (rev_scores_but) row.blind_p_rev = compute_surr_p(*rev_scores_but);

  return row;
}

}  // namespace detail

inline BenchmarkReport run_stage_a_vs_stage_b_benchmark(
    const PanelDataset& panel,
    const PrecomputedSlabs& slabs,
    const std::vector<std::pair<std::string, heuresis::programs::Tree>>& stage_a_markers,
    klimax::psr::PurposeMode purpose_mode) {
  BenchmarkReport rep;
  rep.firewall = evaluate_full_firewall(purpose_mode, panel.channel_names);
  if (!rep.firewall.admitted) return rep;

  const PsrSignatureBundle bundle = build_psr_signature();
  const std::size_t U = panel.units.size();

  auto make_empty_grid = [&]() {
    std::vector<std::vector<double>> g(U);
    for (std::size_t u = 0; u < U; ++u) g[u].assign(panel.units[u].years.size(), 0.0);
    return g;
  };

  auto eval_tree_grid = [&](const heuresis::programs::Tree& tree,
                            const std::vector<UnitPrimitiveSlab>& slab_vec) {
    auto g = make_empty_grid();
    for (std::size_t u = 0; u < U; ++u) {
      const auto& s = slab_vec[u];
      for (std::size_t t = 0; t < g[u].size(); ++t) {
        if (t < s.valid.size() && s.valid[t]) {
          g[u][t] = detail::clamp_finite(
              heuresis::programs::interpret(bundle.sig, tree, s.prim[t]), -1e6, 1e6, 0.0);
        }
      }
    }
    return g;
  };

  // 1. Stage A Model-Free Evolutionary PSR Markers (with full C1/C2 & surrogate null audit)
  for (const auto& [label, tree] : stage_a_markers) {
    if (tree.empty() || !heuresis::programs::well_sorted(bundle.sig, tree)) continue;
    const auto g_real = eval_tree_grid(tree, slabs.real_slabs);
    const auto g_c1 = eval_tree_grid(tree, slabs.c1_slabs);
    const auto g_c2 = eval_tree_grid(tree, slabs.c2_slabs);
    std::vector<std::vector<std::vector<double>>> g_iaaft(slabs.n_iaaft);
    std::vector<std::vector<std::vector<double>>> g_rev(slabs.n_rev);
    for (std::size_t b = 0; b < slabs.n_iaaft; ++b) {
      g_iaaft[b] = eval_tree_grid(tree, slabs.iaaft_slabs[b]);
    }
    for (std::size_t b = 0; b < slabs.n_rev; ++b) {
      g_rev[b] = eval_tree_grid(tree, slabs.rev_slabs[b]);
    }
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, label, "StageA_PSR",
        heuresis::programs::to_string(bundle.sig, tree),
        g_real, &g_c1, &g_c2, &g_iaaft, &g_rev));
  }

  // 2. Classical Univariate CSD Baselines
  {
    const auto t_ar1 = make_var_tree(bundle, 16);
    const auto t_vr = make_var_tree(bundle, 17);
    const auto t_sk = make_var_tree(bundle, 18);
    auto g_ar1 = eval_tree_grid(t_ar1, slabs.real_slabs);
    auto g_vr = eval_tree_grid(t_vr, slabs.real_slabs);
    auto g_sk = eval_tree_grid(t_sk, slabs.real_slabs);
    auto g_csd_comp = make_empty_grid();
    for (std::size_t u = 0; u < U; ++u) {
      for (std::size_t t = 0; t < g_csd_comp[u].size(); ++t) {
        g_csd_comp[u][t] = (g_ar1[u][t] + 0.5 * g_vr[u][t] + 0.25 * g_sk[u][t]) / 1.75;
      }
    }
    auto g_ar1_c1 = eval_tree_grid(t_ar1, slabs.c1_slabs);
    auto g_ar1_c2 = eval_tree_grid(t_ar1, slabs.c2_slabs);
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "csd_max_ar1", "Classical_CSD", "csd_max_ar1", g_ar1, &g_ar1_c1, &g_ar1_c2));
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "csd_var_ratio", "Classical_CSD", "csd_var_ratio", g_vr));
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "csd_composite", "Classical_CSD",
        "(csd_max_ar1 + 0.5*csd_var_ratio + 0.25*csd_max_skew)/1.75", g_csd_comp));
  }

  // 3. Linear Statistical Baselines: Ridge-Logistic on raw levels+deltas & Ridge-VAR(1) Residual
  {
    const std::size_t Q = (U > 0) ? panel.units[0].channels.size() : 0;
    if (Q > 0) {
      // 3a. Ridge-Logistic on [z_t, z_t - z_{t-1}] fit strictly on train
      std::vector<std::vector<double>> X_tr;
      std::vector<int> y_tr;
      for (std::size_t u = 0; u < U; ++u) {
        const auto& unit = panel.units[u];
        const auto& rslab = slabs.real_slabs[u];
        for (std::size_t t = 1; t < unit.years.size(); ++t) {
          if (t >= rslab.valid.size() || !rslab.valid[t]) continue;
          if (t < unit.split.size() && unit.split[t] != 0) continue;
          if (t >= unit.y_d3_strict.size() || (unit.y_d3_strict[t] != 0 && unit.y_d3_strict[t] != 1)) continue;
          std::vector<double> feat(2 * Q, 0.0);
          for (std::size_t c = 0; c < Q; ++c) {
            feat[c] = unit.channels[c][t];
            feat[Q + c] = unit.channels[c][t] - unit.channels[c][t - 1];
          }
          X_tr.push_back(std::move(feat));
          y_tr.push_back(unit.y_d3_strict[t]);
        }
      }
      const auto w_rl = detail::fit_ridge_logistic(X_tr, y_tr, 1.0);
      auto g_rl = make_empty_grid();
      for (std::size_t u = 0; u < U; ++u) {
        const auto& unit = panel.units[u];
        for (std::size_t t = 1; t < unit.years.size(); ++t) {
          std::vector<double> feat(2 * Q, 0.0);
          for (std::size_t c = 0; c < Q; ++c) {
            feat[c] = unit.channels[c][t];
            feat[Q + c] = unit.channels[c][t] - unit.channels[c][t - 1];
          }
          g_rl[u][t] = detail::predict_linear_score(w_rl, feat);
        }
      }
      rep.methods.push_back(detail::audit_score_grid_full(
          panel, slabs, "ridge_logistic_raw", "Linear_Statistical",
          "L2_logistic([z_t, dz_t], lambda=1.0)", g_rl));

      // 3b. Pooled Ridge-VAR(1) fit strictly on train transitions z_{t+1} ~ W z_t + b
      const std::size_t M = Q + 1;
      std::vector<std::vector<double>> xtx(M, std::vector<double>(M, 0.0));
      std::vector<std::vector<double>> xty(M, std::vector<double>(Q, 0.0));
      for (std::size_t u = 0; u < U; ++u) {
        const auto& unit = panel.units[u];
        for (std::size_t t = 0; t + 1 < unit.years.size(); ++t) {
          if (t + 1 < unit.split.size() && unit.split[t + 1] != 0) continue;
          std::vector<double> x(M, 1.0);
          for (std::size_t c = 0; c < Q; ++c) x[c + 1] = unit.channels[c][t];
          for (std::size_t i = 0; i < M; ++i) {
            for (std::size_t j = 0; j < M; ++j) xtx[i][j] += x[i] * x[j];
            for (std::size_t c = 0; c < Q; ++c) xty[i][c] += x[i] * unit.channels[c][t + 1];
          }
        }
      }
      for (std::size_t i = 1; i < M; ++i) xtx[i][i] += 1.0;
      xtx[0][0] += 1e-4;
      std::vector<std::vector<double>> W_var(Q, std::vector<double>(M, 0.0));
      std::vector<double> rhs(M, 0.0), sol(M, 0.0);
      for (std::size_t c = 0; c < Q; ++c) {
        for (std::size_t i = 0; i < M; ++i) rhs[i] = xty[i][c];
        if (klimax::psr::detail::solve_spd_or_general(xtx, rhs, sol)) W_var[c] = sol;
      }

      auto g_var = make_empty_grid();
      for (std::size_t u = 0; u < U; ++u) {
        const auto& unit = panel.units[u];
        const std::size_t T = unit.years.size();
        std::vector<double> step_err(T, 0.0);
        for (std::size_t t = 1; t < T; ++t) {
          double sq = 0.0;
          for (std::size_t c = 0; c < Q; ++c) {
            double pred = W_var[c][0];
            for (std::size_t j = 0; j < Q; ++j) pred += W_var[c][j + 1] * unit.channels[j][t - 1];
            const double diff = unit.channels[c][t] - pred;
            sq += diff * diff;
          }
          step_err[t] = std::sqrt(sq / static_cast<double>(Q));
        }
        for (std::size_t t = 1; t < T; ++t) {
          const std::size_t lo = (t >= 3) ? (t - 2) : 1;
          double acc = 0.0;
          for (std::size_t k = lo; k <= t; ++k) acc += step_err[k];
          g_var[u][t] = acc / static_cast<double>(t - lo + 1);
        }
      }
      rep.methods.push_back(detail::audit_score_grid_full(
          panel, slabs, "ridge_var1_residual", "Linear_Statistical",
          "rolling_3yr_RMS(z_t - VAR1_train(z_{t-1}))", g_var));
    }
  }

  // 4. Stage B Local Equation-Reconstruction Benchmarks (Tangent Jacobian, SINDy, EDMD)
  if (slabs.stage_b.size() == U) {
    auto g_rho = make_empty_grid();
    auto g_nn = make_empty_grid();
    auto g_sr = make_empty_grid();
    auto g_snl = make_empty_grid();
    auto g_el2 = make_empty_grid();
    auto g_egap = make_empty_grid();

    std::vector<std::vector<double>> Xb_tr;
    std::vector<int> yb_tr;

    for (std::size_t u = 0; u < U; ++u) {
      const auto& unit = panel.units[u];
      const auto& rslab = slabs.real_slabs[u];
      for (std::size_t t = 0; t < unit.years.size(); ++t) {
        if (t >= slabs.stage_b[u].size()) continue;
        const auto& sb = slabs.stage_b[u][t];
        g_rho[u][t] = detail::clamp_finite(sb.tangent_spectral_radius, 0.0, 20.0, 0.0);
        g_nn[u][t] = detail::clamp_finite(sb.tangent_non_normality, 0.0, 20.0, 0.0);
        g_sr[u][t] = detail::clamp_finite(sb.sindy_residual_norm, 0.0, 20.0, 0.0);
        g_snl[u][t] = detail::clamp_finite(sb.sindy_nonlinear_energy, 0.0, 1.0, 0.0);
        g_el2[u][t] = detail::clamp_finite(sb.edmd_slow_eigenvalue, 0.0, 20.0, 0.0);
        g_egap[u][t] = detail::clamp_finite(sb.edmd_spectral_gap, -20.0, 20.0, 1.0);

        if (t < rslab.valid.size() && rslab.valid[t] &&
            (t >= unit.split.size() || unit.split[t] == 0) &&
            t < unit.y_d3_strict.size() &&
            (unit.y_d3_strict[t] == 0 || unit.y_d3_strict[t] == 1)) {
          Xb_tr.push_back({g_rho[u][t], g_nn[u][t], g_sr[u][t], g_snl[u][t], g_el2[u][t], g_egap[u][t]});
          yb_tr.push_back(unit.y_d3_strict[t]);
        }
      }
    }

    const auto w_sb = detail::fit_ridge_logistic(Xb_tr, yb_tr, 1.0);
    auto g_sb_comp = make_empty_grid();
    for (std::size_t u = 0; u < U; ++u) {
      for (std::size_t t = 0; t < g_sb_comp[u].size(); ++t) {
        g_sb_comp[u][t] = detail::predict_linear_score(
            w_sb, {g_rho[u][t], g_nn[u][t], g_sr[u][t], g_snl[u][t], g_el2[u][t], g_egap[u][t]});
      }
    }

    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "stage_b_tangent_rho", "StageB_LocalEq", "tangent_spectral_radius", g_rho));
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "stage_b_tangent_nonnorm", "StageB_LocalEq", "tangent_non_normality", g_nn));
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "stage_b_sindy_nl_energy", "StageB_LocalEq", "sindy_nonlinear_energy", g_snl));
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "stage_b_sindy_residual", "StageB_LocalEq", "sindy_residual_norm", g_sr));
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "stage_b_edmd_slow_eig", "StageB_LocalEq", "edmd_slow_eigenvalue", g_el2));
    rep.methods.push_back(detail::audit_score_grid_full(
        panel, slabs, "stage_b_composite", "StageB_LocalEq",
        "L2_logistic(stage_b_6_observables, lambda=1.0)", g_sb_comp));
  }

  return rep;
}

inline Json method_audit_to_json(const MethodAuditRow& m) {
  Json j = Json::object();
  j.set("name", Json(m.name));
  j.set("category", Json(m.category));
  j.set("formula", Json(m.formula));
  j.set("train", split_metrics_to_json(m.train_metrics));
  j.set("val", split_metrics_to_json(m.val_metrics));
  j.set("blind_test", split_metrics_to_json(m.blind_metrics));
  j.set("blind_test_capped", split_metrics_to_json(m.blind_capped_metrics));
  j.set("blind_theta_075", split_metrics_to_json(m.blind_theta_075));
  j.set("blind_theta_125", split_metrics_to_json(m.blind_theta_125));
  j.set("blind_far_rev", detail::finite_or_null(m.blind_far_rev));
  j.set("blind_p_iaaft", detail::finite_or_null(m.blind_p_iaaft));
  j.set("blind_p_rev", detail::finite_or_null(m.blind_p_rev));
  j.set("blind_c1_c2_spearman", detail::finite_or_null(m.blind_c1_c2_spearman));
  j.set("blind_c1_c2_dice", detail::finite_or_null(m.blind_c1_c2_dice));
  j.set("blind_c3_dice", detail::finite_or_null(m.blind_c3_dice));
  return j;
}

// ============================================================================
// 8. Curated Panel JSON & Channel C3 Textual Ledger Parsers
// ============================================================================

inline PanelDataset parse_panel_from_json(const Json& root) {
  PanelDataset ds;
  ds.tier = detail::json_string(root, "tier", "custom");

  if (root.has("temporal_splits") && root["temporal_splits"].is_object()) {
    const auto& ts = root["temporal_splits"];
    ds.train_end = detail::json_int(ts, "train_end", 2014);
    ds.val_start = detail::json_int(ts, "val_start", ds.train_end + 1);
    ds.val_end = detail::json_int(ts, "val_end", 2018);
    ds.blind_test_start = detail::json_int(ts, "blind_test_start", ds.val_end + 1);
  }

  if (root.has("channels") && root["channels"].is_array()) {
    std::size_t idx = 0;
    for (const auto& ch : root["channels"].as_array()) {
      if (ch.is_string()) {
        ds.channel_names.push_back(ch.as_string());
      } else if (ch.is_object()) {
        ds.channel_names.push_back(detail::json_string(ch, "id", ("ch_" + std::to_string(idx)).c_str()));
        const std::string tc = detail::json_string(ch, "triangulation_channel", "");
        if (tc.rfind("C1", 0) == 0) ds.c1_indices.push_back(idx);
        else if (tc.rfind("C2", 0) == 0) ds.c2_indices.push_back(idx);
      }
      ++idx;
    }
  }
  if (root.has("channel_names") && root["channel_names"].is_array() && ds.channel_names.empty()) {
    for (const auto& s : root["channel_names"].as_array()) ds.channel_names.push_back(s.as_string());
  }
  if (root.has("c1_indices") && root["c1_indices"].is_array()) {
    ds.c1_indices.clear();
    for (const auto& el : root["c1_indices"].as_array()) {
      ds.c1_indices.push_back(static_cast<std::size_t>(detail::parse_exact_int(el.as_number(), "c1_indices")));
    }
  }
  if (root.has("c2_indices") && root["c2_indices"].is_array()) {
    ds.c2_indices.clear();
    for (const auto& el : root["c2_indices"].as_array()) {
      ds.c2_indices.push_back(static_cast<std::size_t>(detail::parse_exact_int(el.as_number(), "c2_indices")));
    }
  }

  std::unordered_map<std::string, std::size_t> block_to_id;
  if (root.has("spatial_blocks_ordered") && root["spatial_blocks_ordered"].is_array()) {
    for (const auto& b : root["spatial_blocks_ordered"].as_array()) {
      const std::string bn = b.as_string();
      if (block_to_id.find(bn) == block_to_id.end()) {
        block_to_id[bn] = ds.block_names.size();
        ds.block_names.push_back(bn);
      }
    }
  }

  if (!root.has("units") || !root["units"].is_array()) {
    throw std::invalid_argument("science::psr_discovery: panel JSON missing 'units' array");
  }

  for (const auto& uj : root["units"].as_array()) {
    UnitRecord ur;
    ur.unit_id = detail::json_string(uj, "unit_id", "unit");
    ur.country_code = detail::json_string(uj, "country_code", "");
    ur.spatial_block = detail::json_string(uj, "spatial_block", "Block_0");
    auto bit = block_to_id.find(ur.spatial_block);
    if (bit == block_to_id.end()) {
      ur.block_id = ds.block_names.size();
      block_to_id[ur.spatial_block] = ur.block_id;
      ds.block_names.push_back(ur.spatial_block);
    } else {
      ur.block_id = bit->second;
    }

    if (uj.has("years") && uj["years"].is_array()) {
      ur.years = detail::parse_int_vec(uj["years"], "years");
    }

    // Support both curated T x Q ("z" or "raw") and API Q x T ("channels") layouts
    if (uj.has("z") && uj["z"].is_array()) {
      const auto mat = detail::parse_double_matrix(uj["z"], "z");
      const std::size_t T = mat.size();
      const std::size_t Q = (T > 0) ? mat[0].size() : 0;
      ur.channels.assign(Q, std::vector<double>(T, 0.0));
      for (std::size_t t = 0; t < T; ++t) {
        if (mat[t].size() != Q) {
          throw std::invalid_argument("science::psr_discovery: ragged 'z' matrix in unit " + ur.unit_id);
        }
        for (std::size_t c = 0; c < Q; ++c) ur.channels[c][t] = mat[t][c];
      }
      if (ur.years.empty()) {
        ur.years.resize(T);
        std::iota(ur.years.begin(), ur.years.end(), 2000);
      }
    } else if (uj.has("channels") && uj["channels"].is_array()) {
      const auto raw_ch = detail::parse_double_matrix(uj["channels"], "channels");
      const std::size_t T = raw_ch.empty() ? 0 : raw_ch[0].size();
      if (ur.years.empty()) {
        ur.years.resize(T);
        std::iota(ur.years.begin(), ur.years.end(), 2000);
      }
      std::size_t fit_end = 0;
      for (std::size_t t = 0; t < T; ++t) {
        if (ur.years[t] <= ds.train_end) fit_end = t + 1;
      }
      if (fit_end == 0) fit_end = std::max<std::size_t>(1, (T * 6) / 10);
      const bool already_std = detail::json_bool(uj, "already_standardized", false);
      ur.channels = already_std
                        ? raw_ch
                        : klimax::psr::standardize_channels_causal(raw_ch, fit_end, true);
    } else {
      throw std::invalid_argument("science::psr_discovery: unit missing 'z' or 'channels'");
    }

    const std::size_t T = ur.years.size();
    if (ds.channel_names.empty() && !ur.channels.empty()) {
      for (std::size_t c = 0; c < ur.channels.size(); ++c) {
        ds.channel_names.push_back("ch_" + std::to_string(c));
      }
    }

    // Temporal splits per timestamp
    if (uj.has("split") && uj["split"].is_array()) {
      ur.split = detail::parse_int_vec(uj["split"], "split");
    } else {
      ur.split.resize(T, 0);
      for (std::size_t t = 0; t < T; ++t) {
        if (ur.years[t] <= ds.train_end) ur.split[t] = 0;
        else if (ur.years[t] <= ds.val_end) ur.split[t] = 1;
        else ur.split[t] = 2;
      }
    }

    // Labels: support curated "labels" object or flat unit keys ("y", "onset", "reversible")
    if (uj.has("labels") && uj["labels"].is_object()) {
      const auto& lj = uj["labels"];
      if (lj.has("E_100")) ur.onset_100 = detail::parse_int_vec(lj["E_100"], "E_100");
      if (lj.has("R_100")) ur.rev_100 = detail::parse_int_vec(lj["R_100"], "R_100");
      if (lj.has("Y_d3_strict")) ur.y_d3_strict = detail::parse_int_vec(lj["Y_d3_strict"], "Y_d3_strict");
      if (lj.has("Y_d3_capped")) ur.y_d3_capped = detail::parse_int_vec(lj["Y_d3_capped"], "Y_d3_capped");
      if (lj.has("Y_d2_strict")) ur.y_d2_strict = detail::parse_int_vec(lj["Y_d2_strict"], "Y_d2_strict");
      if (lj.has("Y_d1_strict")) ur.y_d1_strict = detail::parse_int_vec(lj["Y_d1_strict"], "Y_d1_strict");
      if (lj.has("E_075")) ur.onset_075 = detail::parse_int_vec(lj["E_075"], "E_075");
      if (lj.has("R_075")) ur.rev_075 = detail::parse_int_vec(lj["R_075"], "R_075");
      if (lj.has("Y_d3_075_strict")) {
        ur.y_d3_075_strict = detail::parse_int_vec(lj["Y_d3_075_strict"], "Y_d3_075_strict");
      }
      if (lj.has("E_125")) ur.onset_125 = detail::parse_int_vec(lj["E_125"], "E_125");
      if (lj.has("R_125")) ur.rev_125 = detail::parse_int_vec(lj["R_125"], "R_125");
      if (lj.has("Y_d3_125_strict")) {
        ur.y_d3_125_strict = detail::parse_int_vec(lj["Y_d3_125_strict"], "Y_d3_125_strict");
      }
    } else {
      if (uj.has("y")) ur.y_d3_strict = detail::parse_int_vec(uj["y"], "y");
      if (uj.has("onset")) ur.onset_100 = detail::parse_int_vec(uj["onset"], "onset");
      if (uj.has("reversible")) ur.rev_100 = detail::parse_int_vec(uj["reversible"], "reversible");
    }

    if (ur.onset_100.empty()) ur.onset_100.assign(T, 0);
    if (ur.rev_100.empty()) ur.rev_100.assign(T, 0);
    if (ur.y_d3_strict.empty()) {
      ur.y_d3_strict.assign(T, 0);
      for (std::size_t t = 0; t < T; ++t) {
        if (ur.onset_100[t] == 1) {
          ur.y_d3_strict[t] = -1;
          for (std::size_t lag = 1; lag <= 3; ++lag) {
            if (t >= lag && ur.y_d3_strict[t - lag] != -1) ur.y_d3_strict[t - lag] = 1;
          }
        }
      }
    }
    if (ur.y_d3_capped.empty()) ur.y_d3_capped = ur.y_d3_strict;
    if (ur.y_d3_075_strict.empty()) ur.y_d3_075_strict = ur.y_d3_strict;
    if (ur.y_d3_125_strict.empty()) ur.y_d3_125_strict = ur.y_d3_strict;
    ur.c3_pre_onset.assign(T, 0);

    ds.units.push_back(std::move(ur));
  }

  return ds;
}

// Attach independent UN/WB multilateral textual turning-point ledger (Channel C3) with
// strict obs_year <= pub_year and zero cross-split lookahead.
inline std::size_t attach_c3_io_events(PanelDataset& ds, const Json& io_ledger) {
  if (!io_ledger.has("events") || !io_ledger["events"].is_array()) return 0;

  std::unordered_map<std::string, std::vector<int>> iso3_esc_years;
  std::unordered_map<std::string, std::vector<int>> eublock_esc_years;

  for (const auto& ev : io_ledger["events"].as_array()) {
    const int obs_yr = detail::json_int(ev, "obs_year", -1);
    const int pub_yr = detail::json_int(ev, "pub_year", -1);
    if (obs_yr < 0 || pub_yr < obs_yr) continue;  // strict zero-leakage guard
    const std::string pol = detail::json_string(ev, "shock_polarity", "");
    if (pol != "cascade_escalation") continue;
    const std::string iso3 = detail::json_string(ev, "entity_iso3", "");
    if (!iso3.empty() && iso3.rfind("REG_", 0) != 0) {
      iso3_esc_years[iso3].push_back(obs_yr);
    }
    const std::string eub = detail::json_string(ev, "european_block", "");
    if (!eub.empty()) {
      eublock_esc_years[eub].push_back(obs_yr);
    }
  }

  std::size_t matched_units = 0;
  for (auto& unit : ds.units) {
    std::vector<int> ev_years;
    auto it1 = iso3_esc_years.find(unit.unit_id);
    if (it1 != iso3_esc_years.end()) {
      ev_years.insert(ev_years.end(), it1->second.begin(), it1->second.end());
    }
    const std::string iso3 = detail::iso2_to_iso3_europe(unit.country_code);
    if (!iso3.empty()) {
      auto it2 = iso3_esc_years.find(iso3);
      if (it2 != iso3_esc_years.end()) {
        ev_years.insert(ev_years.end(), it2->second.begin(), it2->second.end());
      }
    }
    if (ev_years.empty()) {
      auto it3 = eublock_esc_years.find(unit.spatial_block);
      if (it3 != eublock_esc_years.end()) {
        ev_years.insert(ev_years.end(), it3->second.begin(), it3->second.end());
      }
    }
    if (ev_years.empty()) continue;

    unit.has_c3_coverage = true;
    ++matched_units;
    const std::size_t T = unit.years.size();
    unit.c3_pre_onset.assign(T, 0);
    for (std::size_t t = 0; t < T; ++t) {
      const int yr = unit.years[t];
      const int sp = (t < unit.split.size()) ? unit.split[t] : 0;
      const int sp_max = (sp == 0) ? ds.train_end : ((sp == 1) ? ds.val_end : 9999);
      for (int ey : ev_years) {
        if (ey > yr && ey <= yr + 3 && ey <= sp_max) {
          unit.c3_pre_onset[t] = 1;
          break;
        }
      }
    }
  }
  return matched_units;
}

// ============================================================================
// 9. Compiled JSON Engine Dispatch (`science::psr_discovery::answer`)
// ============================================================================

inline Json answer(const Json& req) {
  if (!req.is_object()) {
    throw std::invalid_argument("science::psr_discovery: request must be a JSON object");
  }
  const std::string op = detail::json_string(req, "op", "");
  if (op.empty()) {
    throw std::invalid_argument("science::psr_discovery: missing 'op'");
  }

  // **************************************************************************
  // Op 1: compute_psr_primitives
  // **************************************************************************
  if (op == "compute_psr_primitives") {
    if (!req.has("channels")) {
      throw std::invalid_argument("compute_psr_primitives: missing 'channels' (Q x T)");
    }
    const auto raw_ch = detail::parse_double_matrix(req["channels"], "channels");
    if (raw_ch.empty() || raw_ch[0].empty()) {
      throw std::invalid_argument("compute_psr_primitives: 'channels' must be non-empty");
    }
    const std::size_t T = raw_ch[0].size();
    const std::size_t window = static_cast<std::size_t>(detail::json_int(req, "window", 7));
    const bool standardize = detail::json_bool(req, "standardize", true);
    const bool robust_mad = detail::json_bool(req, "robust_mad", true);
    const bool include_stage_b = detail::json_bool(req, "include_stage_b", true);
    const std::size_t fit_end = static_cast<std::size_t>(
        detail::json_int(req, "fit_end", static_cast<int>(T)));

    std::vector<std::string> ch_names;
    if (req.has("channel_names") && req["channel_names"].is_array()) {
      for (const auto& s : req["channel_names"].as_array()) ch_names.push_back(s.as_string());
    }
    const std::string pm_str = detail::json_string(req, "purpose_mode", "DiagnosticCascadeAudit");
    const auto pm_opt = parse_purpose_mode(pm_str);
    if (!pm_opt) {
      throw std::invalid_argument("compute_psr_primitives: unrecognized purpose_mode '" + pm_str + "'");
    }
    const auto fw = evaluate_full_firewall(*pm_opt, ch_names);
    if (!fw.admitted) {
      Json out = firewall_audit_to_json(fw);
      out.set("ok", Json(false));
      return out;
    }

    const auto ch = standardize
                        ? klimax::psr::standardize_channels_causal(raw_ch, fit_end, robust_mad)
                        : raw_ch;
    const auto ext = extract_unit_primitive_tensor(ch, window, include_stage_b);

    Json out = Json::object();
    out.set("ok", Json(true));
    out.set("n_channels", Json(static_cast<double>(ch.size())));
    out.set("n_times", Json(static_cast<double>(T)));
    out.set("window", Json(static_cast<double>(ext.slab.window)));

    Json pnames = Json::array();
    Json pfams = Json::array();
    for (std::size_t i = 0; i < kNumPrimitives; ++i) {
      pnames.push(Json(kPrimitiveNames[i]));
      pfams.push(Json(kFamilyNames[kPrimitiveFamily[i]]));
    }
    out.set("primitive_names", std::move(pnames));
    out.set("primitive_families", std::move(pfams));

    Json valid_arr = Json::array();
    Json prim_mat = Json::array();
    for (std::size_t t = 0; t < ext.slab.n_times; ++t) {
      valid_arr.push(Json(ext.slab.valid[t] != 0));
      Json row = Json::array();
      for (std::size_t k = 0; k < kNumPrimitives; ++k) {
        row.push(detail::finite_or_null(ext.slab.prim[t][k]));
      }
      prim_mat.push(std::move(row));
    }
    out.set("valid", std::move(valid_arr));
    out.set("primitives", std::move(prim_mat));

    if (include_stage_b) {
      Json sb_arr = Json::array();
      for (std::size_t t = 0; t < ext.stage_b.size(); ++t) {
        const auto& s = ext.stage_b[t];
        Json row = Json::object();
        row.set("tangent_spectral_radius", detail::finite_or_null(s.tangent_spectral_radius));
        row.set("tangent_non_normality", detail::finite_or_null(s.tangent_non_normality));
        row.set("sindy_residual_norm", detail::finite_or_null(s.sindy_residual_norm));
        row.set("sindy_nonlinear_energy", detail::finite_or_null(s.sindy_nonlinear_energy));
        row.set("edmd_slow_eigenvalue", detail::finite_or_null(s.edmd_slow_eigenvalue));
        row.set("edmd_spectral_gap", detail::finite_or_null(s.edmd_spectral_gap));
        sb_arr.push(std::move(row));
      }
      out.set("stage_b", std::move(sb_arr));
    }

    out.set("firewall", firewall_audit_to_json(fw));
    return out;
  }

  // **************************************************************************
  // Op 2: run_surrogate_null_audit
  // **************************************************************************
  if (op == "run_surrogate_null_audit") {
    if (!req.has("channels")) {
      throw std::invalid_argument("run_surrogate_null_audit: missing 'channels' (Q x T)");
    }
    const auto raw_ch = detail::parse_double_matrix(req["channels"], "channels");
    if (raw_ch.empty() || raw_ch[0].size() < 6) {
      throw std::invalid_argument("run_surrogate_null_audit: channels must have length >= 6");
    }
    const std::size_t window = static_cast<std::size_t>(detail::json_int(req, "window", 7));
    const std::size_t n_surr = static_cast<std::size_t>(detail::json_int(req, "n_surrogates", 39));
    const std::uint64_t seed = detail::json_u64(req, "seed", 20261202ULL);
    const std::size_t block_len = static_cast<std::size_t>(
        detail::json_int(req, "block_len", static_cast<int>(std::max<std::size_t>(3, window / 2))));
    const bool standardize = detail::json_bool(req, "standardize", true);

    const auto ch = standardize
                        ? klimax::psr::standardize_channels_causal(raw_ch, raw_ch[0].size(), true)
                        : raw_ch;
    const auto real_ext = extract_unit_primitive_tensor(ch, window, false);
    const auto iaaft_ens = klimax::psr::generate_multivariate_iaaft(ch, n_surr, seed, 35);
    const auto rev_ens = klimax::psr::generate_block_time_reversed(
        ch, block_len, n_surr, seed ^ 0x5A5A5A5A5A5A5A5AULL);

    auto mean_slab = [](const UnitPrimitiveSlab& sl) {
      std::array<double, kNumPrimitives> acc{};
      acc.fill(0.0);
      std::size_t cnt = 0;
      for (std::size_t t = 0; t < sl.n_times; ++t) {
        if (!sl.valid[t]) continue;
        ++cnt;
        for (std::size_t k = 0; k < kNumPrimitives; ++k) acc[k] += sl.prim[t][k];
      }
      if (cnt > 0) {
        for (double& v : acc) v /= static_cast<double>(cnt);
      }
      return acc;
    };

    const auto real_mean = mean_slab(real_ext.slab);
    std::array<std::size_t, kNumPrimitives> iaaft_ge{}, rev_ge{};
    iaaft_ge.fill(0);
    rev_ge.fill(0);
    std::array<double, kNumPrimitives> iaaft_avg{}, rev_avg{};
    iaaft_avg.fill(0.0);
    rev_avg.fill(0.0);

    for (std::size_t b = 0; b < iaaft_ens.size(); ++b) {
      const auto ms = mean_slab(extract_unit_primitive_tensor(iaaft_ens[b], window, false).slab);
      for (std::size_t k = 0; k < kNumPrimitives; ++k) {
        iaaft_avg[k] += ms[k];
        if (std::fabs(ms[k]) >= std::fabs(real_mean[k]) - 1e-12) ++iaaft_ge[k];
      }
    }
    for (std::size_t b = 0; b < rev_ens.size(); ++b) {
      const auto ms = mean_slab(extract_unit_primitive_tensor(rev_ens[b], window, false).slab);
      for (std::size_t k = 0; k < kNumPrimitives; ++k) {
        rev_avg[k] += ms[k];
        if (std::fabs(ms[k]) >= std::fabs(real_mean[k]) - 1e-12) ++rev_ge[k];
      }
    }

    Json per_prim = Json::object();
    for (std::size_t k = 0; k < kNumPrimitives; ++k) {
      Json pj = Json::object();
      pj.set("family", Json(kFamilyNames[kPrimitiveFamily[k]]));
      pj.set("real_mean", detail::finite_or_null(real_mean[k]));
      pj.set("iaaft_mean", detail::finite_or_null(
                               iaaft_ens.empty() ? 0.0 : iaaft_avg[k] / static_cast<double>(iaaft_ens.size())));
      pj.set("rev_mean", detail::finite_or_null(
                             rev_ens.empty() ? 0.0 : rev_avg[k] / static_cast<double>(rev_ens.size())));
      pj.set("p_iaaft", detail::finite_or_null(
                            static_cast<double>(1 + iaaft_ge[k]) / static_cast<double>(iaaft_ens.size() + 1)));
      pj.set("p_rev", detail::finite_or_null(
                          static_cast<double>(1 + rev_ge[k]) / static_cast<double>(rev_ens.size() + 1)));
      per_prim.set(kPrimitiveNames[k], std::move(pj));
    }

    Json out = Json::object();
    out.set("ok", Json(true));
    out.set("n_surrogates", Json(static_cast<double>(n_surr)));
    out.set("window", Json(static_cast<double>(window)));
    out.set("primitive_audit", std::move(per_prim));
    return out;
  }

  // **************************************************************************
  // Op 3: evolve_cascade_markers
  // **************************************************************************
  if (op == "evolve_cascade_markers") {
    const std::string pm_str = detail::json_string(req, "purpose_mode", "PreventiveInfrastructureSupport");
    const auto pm_opt = parse_purpose_mode(pm_str);
    if (!pm_opt) {
      throw std::invalid_argument("evolve_cascade_markers: unrecognized purpose_mode '" + pm_str + "'");
    }

    const Json& panel_json = req.has("panel") ? req["panel"] : req;
    PanelDataset ds = parse_panel_from_json(panel_json);
    if (req.has("io_ledger") && req["io_ledger"].is_object()) {
      (void)attach_c3_io_events(ds, req["io_ledger"]);
    }

    const auto fw = evaluate_full_firewall(*pm_opt, ds.channel_names);
    if (!fw.admitted) {
      Json out = firewall_audit_to_json(fw);
      out.set("ok", Json(false));
      out.set("pareto_front", Json::array());
      out.set("map_elites_archive", Json::array());
      return out;
    }

    EvolutionConfig cfg;
    cfg.pop_size = static_cast<std::size_t>(detail::json_int(req, "pop_size", 32));
    cfg.generations = static_cast<std::size_t>(detail::json_int(req, "generations", 20));
    cfg.b_inner = static_cast<std::size_t>(detail::json_int(req, "b_inner", 15));
    cfg.b_final = static_cast<std::size_t>(detail::json_int(req, "b_final", static_cast<int>(cfg.b_inner)));
    cfg.migrate_interval = static_cast<std::size_t>(detail::json_int(req, "migrate_interval", 5));
    cfg.migrate_count = static_cast<std::size_t>(detail::json_int(req, "migrate_count", 4));
    cfg.seed = detail::json_u64(req, "seed", 20261202ULL);
    cfg.p_cx = detail::json_double(req, "p_cx", 0.80);
    cfg.p_mut = detail::json_double(req, "p_mut", 0.35);
    cfg.purpose_mode = *pm_opt;

    const std::size_t window = static_cast<std::size_t>(detail::json_int(req, "window", 7));
    const std::size_t n_surr = std::max(cfg.b_inner, cfg.b_final);
    const bool use_capped = detail::json_bool(req, "use_capped_labels", false);

    const auto slabs = build_panel_slabs(ds, window, n_surr, n_surr, cfg.seed, false);
    const auto eres = evolve_stgp_nsga2_map_elites(ds, slabs, cfg, use_capped);

    Json out = Json::object();
    out.set("ok", Json(true));
    out.set("tier", Json(ds.tier));
    out.set("seed", Json(static_cast<double>(eres.seed)));
    out.set("completed_generations", Json(static_cast<double>(eres.completed_generations)));
    out.set("final_hypervolume_5d", detail::finite_or_null(eres.final_hypervolume_5d));
    out.set("final_map_elites_coverage", detail::finite_or_null(eres.final_map_elites_coverage));
    out.set("final_map_elites_qd_score", detail::finite_or_null(eres.final_map_elites_qd_score));
    out.set("operator_stats", operator_stats_to_json(eres.op_stats));
    out.set("firewall", firewall_audit_to_json(eres.firewall));

    Json tr_arr = Json::array();
    for (const auto& tr : eres.traces) tr_arr.push(detail::trace_to_json(tr));
    out.set("generation_traces", std::move(tr_arr));

    Json pf_arr = Json::array();
    for (const auto& ae : eres.pareto_front) pf_arr.push(archive_entry_to_json(ae));
    out.set("pareto_front", std::move(pf_arr));

    Json me_arr = Json::array();
    for (const auto& ae : eres.map_elites_archive) me_arr.push(archive_entry_to_json(ae));
    out.set("map_elites_archive", std::move(me_arr));

    if (!eres.champion.tree.empty()) {
      out.set("champion", archive_entry_to_json(eres.champion));
    }
    return out;
  }

  // **************************************************************************
  // Op 4: benchmark_stage_a_vs_stage_b
  // **************************************************************************
  if (op == "benchmark_stage_a_vs_stage_b") {
    const std::string pm_str = detail::json_string(req, "purpose_mode", "DiagnosticCascadeAudit");
    const auto pm_opt = parse_purpose_mode(pm_str);
    if (!pm_opt) {
      throw std::invalid_argument("benchmark_stage_a_vs_stage_b: unrecognized purpose_mode '" + pm_str + "'");
    }

    const Json& panel_json = req.has("panel") ? req["panel"] : req;
    PanelDataset ds = parse_panel_from_json(panel_json);
    if (req.has("io_ledger") && req["io_ledger"].is_object()) {
      (void)attach_c3_io_events(ds, req["io_ledger"]);
    }

    const auto fw = evaluate_full_firewall(*pm_opt, ds.channel_names);
    if (!fw.admitted) {
      Json out = firewall_audit_to_json(fw);
      out.set("ok", Json(false));
      out.set("methods", Json::array());
      return out;
    }

    const std::size_t window = static_cast<std::size_t>(detail::json_int(req, "window", 7));
    const std::size_t n_surr = static_cast<std::size_t>(detail::json_int(req, "n_surrogates", 15));
    const std::uint64_t seed = detail::json_u64(req, "seed", 20261202ULL);
    const bool evolve_champion = detail::json_bool(req, "evolve_champion", true);

    const auto slabs = build_panel_slabs(ds, window, n_surr, n_surr, seed, true);
    const PsrSignatureBundle bundle = build_psr_signature();

    std::vector<std::pair<std::string, heuresis::programs::Tree>> stage_a;
    if (req.has("stage_a_trees") && req["stage_a_trees"].is_array()) {
      std::size_t idx = 0;
      for (const auto& tj : req["stage_a_trees"].as_array()) {
        std::string nm = "stage_a_custom_" + std::to_string(idx++);
        if (tj.is_object() && tj.has("tree")) {
          nm = detail::json_string(tj, "name", nm.c_str());
          stage_a.emplace_back(nm, tree_from_json(tj["tree"]));
        } else if (tj.is_array()) {
          stage_a.emplace_back(nm, tree_from_json(tj));
        }
      }
    }
    if (stage_a.empty() && evolve_champion) {
      EvolutionConfig ecfg;
      ecfg.pop_size = static_cast<std::size_t>(detail::json_int(req, "pop_size", 24));
      ecfg.generations = static_cast<std::size_t>(detail::json_int(req, "generations", 12));
      ecfg.b_inner = std::min<std::size_t>(n_surr, 9);
      ecfg.b_final = n_surr;
      ecfg.seed = seed;
      ecfg.purpose_mode = *pm_opt;
      const auto eres = evolve_stgp_nsga2_map_elites(ds, slabs, ecfg, false);
      if (!eres.champion.tree.empty()) {
        stage_a.emplace_back("stage_a_evolved_champion", eres.champion.tree);
      }
    }
    if (stage_a.empty()) {
      stage_a.emplace_back("stage_a_rqa_holonomy", make_binary_tree(bundle, bundle.sym_add, 5, 0));
    }

    const auto bench = run_stage_a_vs_stage_b_benchmark(ds, slabs, stage_a, *pm_opt);

    Json out = Json::object();
    out.set("ok", Json(true));
    out.set("tier", Json(ds.tier));
    out.set("firewall", firewall_audit_to_json(bench.firewall));
    Json marr = Json::array();
    for (const auto& m : bench.methods) marr.push(method_audit_to_json(m));
    out.set("methods", std::move(marr));
    return out;
  }

  // **************************************************************************
  // Op 5: audit_section36_firewall
  // **************************************************************************
  if (op == "audit_section36_firewall") {
    std::vector<std::string> attrs;
    if (req.has("attributes") && req["attributes"].is_array()) {
      for (const auto& a : req["attributes"].as_array()) attrs.push_back(a.as_string());
    }

    const bool full_suite = detail::json_bool(req, "full_suite", false);
    if (full_suite) {
      using PM = klimax::psr::PurposeMode;
      constexpr std::array<PM, 8> kAllModes = {
          PM::PreventiveInfrastructureSupport,
          PM::SolidarityBudgetAllocation,
          PM::CareFloorProtection,
          PM::DiagnosticCascadeAudit,
          PM::NeighborhoodRedlining,
          PM::PunitiveWelfareScreening,
          PM::SpeculativeDisplacementTargeting,
          PM::CoerciveCreditOrInsuranceScoring};
      Json modes = Json::array();
      std::size_t n_admitted = 0, n_refused = 0;
      for (PM m : kAllModes) {
        const auto fa = evaluate_full_firewall(m, attrs);
        if (fa.admitted) ++n_admitted;
        else ++n_refused;
        modes.push(firewall_audit_to_json(fa));
      }
      Json out = Json::object();
      out.set("ok", Json(true));
      out.set("n_admitted", Json(static_cast<double>(n_admitted)));
      out.set("n_refused", Json(static_cast<double>(n_refused)));
      out.set("verdicts", std::move(modes));
      return out;
    }

    const std::string pm_str = detail::json_string(req, "purpose_mode", "PreventiveInfrastructureSupport");
    const auto pm_opt = parse_purpose_mode(pm_str);
    if (!pm_opt) {
      Json out = Json::object();
      out.set("ok", Json(false));
      out.set("admitted", Json(false));
      out.set("care_ethics_guardrail_passed", Json(false));
      out.set("firewall_verdict", Json("RejectedProhibitedUse"));
      out.set("code", Json("REFUSED_UNKNOWN_PURPOSE"));
      out.set("purpose_mode", Json(pm_str));
      out.set("neutrality_citation",
              Json("Wanhong Huang Declaration of Permanent Political Neutrality Section 3.6"));
      out.set("reason", Json("Refused under Section 3.6: unrecognized purpose mode."));
      out.set("prohibited_attributes", Json::array());
      return out;
    }

    const auto fa = evaluate_full_firewall(*pm_opt, attrs);
    Json out = firewall_audit_to_json(fa);
    out.set("ok", Json(fa.admitted));
    return out;
  }

  throw std::invalid_argument("science::psr_discovery: unknown operation '" + op + "'");
}

}  // namespace science::psr_discovery
