// Criticality-Driven Multi-Objective Urban Water Emergency Planning and Hybrid
// Infrastructure Optimization Compositional Science Library (ADR 0203).
//
// Pure header-only C++20 thin compositional layer in `namespace science::urban_water_opt`,
// directly composing verified Noetarium foundations and domains with zero duplicate
// mathematical kernels and zero upstream refactors:
//   - heuresis::multiobjective (Nsga3 with Das-Dennis reference directions, Moead with
//                               Tchebycheff/PBI decomposition, Nsga2, real_kernels SBX
//                               and polynomial mutation, exact WFG hypervolume, IGD,
//                               IGD+, additive epsilon, constrained dominance)
//   - heuresis::diversity      (MapElites, Grid, Archive quality-diversity illumination
//                               over Blue-Green vs Gray mix x adaptation lead-time tier)
//   - civil_engineering::water (EPANET 2.2 read_inp, Global Gradient hydraulic solver,
//                               Wagner pressure-driven demand, extended-period tank
//                               simulate, Todini resilience index I_r, WNTR N-1
//                               pipe-closure criticality)
//   - climate::adaptation      (adaptation-time feasibility tau_install / tau_tip,
//                               ResilienceRegime classification, coupled multi-cycle
//                               depletion-ratchet simulation)
//   - risk_management::financing   (multi-layer Strategy, reserve/contingent-credit/
//                                   parametric catastrophe layers, convex unfunded tiers)
//   - risk_management::wellbeing   (Hallegatte-Walsh consumption-equivalent wellbeing
//                                   loss and socioeconomic resilience)
//   - risk_management::criticality (return-period exceedance trapezoidal curve_weights)
//
// Exposes 6 unified JSON operations via `science::urban_water_opt::answer(const Json&)`:
//   1. evaluate_urban_water_portfolio
//   2. optimize_five_class_portfolios
//   3. stress_test_epanet_counterfactuals
//   4. evaluate_dapp_pathway_sequencing
//   5. benchmark_anticipatory_vs_reactive_regret
//   6. audit_water_opt_firewall

#pragma once

#include "json.hpp"

#include <civil_engineering/water/water.hpp>
#include <climate/adaptation/adaptation.hpp>
#include <heuresis/diversity/archive.hpp>
#include <heuresis/diversity/map_elites.hpp>
#include <heuresis/multiobjective/decomposition.hpp>
#include <heuresis/multiobjective/dominance.hpp>
#include <heuresis/multiobjective/hypervolume.hpp>
#include <heuresis/multiobjective/indicators.hpp>
#include <heuresis/multiobjective/kernels.hpp>
#include <heuresis/multiobjective/moead.hpp>
#include <heuresis/multiobjective/nsga2.hpp>
#include <heuresis/multiobjective/nsga3.hpp>
#include <heuresis/variation/real.hpp>
#include <risk_management/criticality/criticality.hpp>
#include <risk_management/financing/financing.hpp>
#include <risk_management/wellbeing/wellbeing.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace science::urban_water_opt {

namespace hm = heuresis::multiobjective;
namespace hd = heuresis::diversity;
namespace hv = heuresis::variation;
namespace hs = heuresis::search;
namespace cw = civil_engineering::water;
namespace ca = climate::adaptation;
namespace rf = risk_management::financing;
namespace rw = risk_management::wellbeing;
namespace rc = risk_management::criticality;

// ============================================================================
// 1. Compile-Time & Runtime Neutrality Declaration Sections 3.5 & 3.6 Firewall
// ============================================================================

inline constexpr double kWhoSurvivalSubsistenceLpcd = 50.0;
inline constexpr std::size_t kGenomeDim = 12;

enum class WaterOptPurposeMode {
  // Four admitted preventive public-good modes:
  EquitableMunicipalWaterProtection,
  AnticipatoryEmergencyStaging,
  BlueGreenSpongeAdaptation,
  SolidarityCatchmentFinancing,

  // Four statically and dynamically refused coercive or extractive modes:
  PunitiveWaterDisconnection,
  RedlinedDistrictAbandonment,
  SpeculativeFloodplainDisplacement,
  CoerciveTariffExtraction
};

constexpr bool is_admitted_water_opt_purpose(WaterOptPurposeMode m) noexcept {
  switch (m) {
    case WaterOptPurposeMode::EquitableMunicipalWaterProtection:
    case WaterOptPurposeMode::AnticipatoryEmergencyStaging:
    case WaterOptPurposeMode::BlueGreenSpongeAdaptation:
    case WaterOptPurposeMode::SolidarityCatchmentFinancing:
      return true;
    case WaterOptPurposeMode::PunitiveWaterDisconnection:
    case WaterOptPurposeMode::RedlinedDistrictAbandonment:
    case WaterOptPurposeMode::SpeculativeFloodplainDisplacement:
    case WaterOptPurposeMode::CoerciveTariffExtraction:
      return false;
  }
  return false;
}

template <WaterOptPurposeMode Mode>
struct AdmittedWaterOptGuard {
  static_assert(
      is_admitted_water_opt_purpose(Mode),
      "Refused under Wanhong Huang Declaration of Permanent Political Neutrality "
      "Sections 3.5 and 3.6 Care-Ethics Firewall.");
  static constexpr WaterOptPurposeMode mode = Mode;
  static constexpr bool admitted = true;
};

// Compile-time verification of all 4 admitted and all 4 refused modes.
static_assert(AdmittedWaterOptGuard<WaterOptPurposeMode::EquitableMunicipalWaterProtection>::admitted);
static_assert(AdmittedWaterOptGuard<WaterOptPurposeMode::AnticipatoryEmergencyStaging>::admitted);
static_assert(AdmittedWaterOptGuard<WaterOptPurposeMode::BlueGreenSpongeAdaptation>::admitted);
static_assert(AdmittedWaterOptGuard<WaterOptPurposeMode::SolidarityCatchmentFinancing>::admitted);
static_assert(!is_admitted_water_opt_purpose(WaterOptPurposeMode::PunitiveWaterDisconnection));
static_assert(!is_admitted_water_opt_purpose(WaterOptPurposeMode::RedlinedDistrictAbandonment));
static_assert(!is_admitted_water_opt_purpose(WaterOptPurposeMode::SpeculativeFloodplainDisplacement));
static_assert(!is_admitted_water_opt_purpose(WaterOptPurposeMode::CoerciveTariffExtraction));

inline const char* purpose_mode_name(WaterOptPurposeMode m) noexcept {
  switch (m) {
    case WaterOptPurposeMode::EquitableMunicipalWaterProtection:
      return "EquitableMunicipalWaterProtection";
    case WaterOptPurposeMode::AnticipatoryEmergencyStaging:
      return "AnticipatoryEmergencyStaging";
    case WaterOptPurposeMode::BlueGreenSpongeAdaptation:
      return "BlueGreenSpongeAdaptation";
    case WaterOptPurposeMode::SolidarityCatchmentFinancing:
      return "SolidarityCatchmentFinancing";
    case WaterOptPurposeMode::PunitiveWaterDisconnection:
      return "PunitiveWaterDisconnection";
    case WaterOptPurposeMode::RedlinedDistrictAbandonment:
      return "RedlinedDistrictAbandonment";
    case WaterOptPurposeMode::SpeculativeFloodplainDisplacement:
      return "SpeculativeFloodplainDisplacement";
    case WaterOptPurposeMode::CoerciveTariffExtraction:
      return "CoerciveTariffExtraction";
  }
  return "UnknownMode";
}

namespace detail {

inline double safe_num(double x, double fallback = 0.0) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline Json json_num(double x, double fallback = 0.0) {
  return Json(safe_num(x, fallback));
}

inline Json json_vec(const std::vector<double>& v) {
  Json arr = Json::array();
  for (double x : v) arr.push(json_num(x));
  return arr;
}

inline Json json_strings(const std::vector<std::string>& v) {
  Json arr = Json::array();
  for (const auto& s : v) arr.push(Json(s));
  return arr;
}

inline std::string normalize_token(std::string_view raw) {
  std::string out;
  out.reserve(raw.size());
  for (unsigned char c : raw) {
    if (std::isalnum(c)) {
      out.push_back(static_cast<char>(std::tolower(c)));
    }
  }
  return out;
}

inline std::string lower_trim(std::string_view raw) {
  std::size_t b = 0;
  std::size_t e = raw.size();
  while (b < e && std::isspace(static_cast<unsigned char>(raw[b]))) ++b;
  while (e > b && std::isspace(static_cast<unsigned char>(raw[e - 1]))) --e;
  std::string out;
  out.reserve(e - b);
  for (std::size_t i = b; i < e; ++i) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(raw[i]))));
  }
  return out;
}

inline double require_finite_number(const Json& j, const char* key, double fallback) {
  if (!j.has(key) || j[key].is_null()) return fallback;
  if (!j[key].is_number()) {
    throw std::invalid_argument(std::string("urban_water_opt: field '") + key + "' must be a finite number");
  }
  const double v = j[key].as_number();
  if (!std::isfinite(v)) {
    throw std::invalid_argument(std::string("urban_water_opt: field '") + key + "' must be finite");
  }
  return v;
}

inline std::size_t require_size(const Json& j, const char* key, std::size_t fallback, std::size_t lo, std::size_t hi) {
  const double v = require_finite_number(j, key, static_cast<double>(fallback));
  if (v < static_cast<double>(lo) || v > static_cast<double>(hi)) {
    throw std::invalid_argument(std::string("urban_water_opt: field '") + key + "' out of range");
  }
  return static_cast<std::size_t>(std::llround(v));
}

inline bool bool_or(const Json& j, const char* key, bool fallback) {
  if (!j.has(key) || j[key].is_null()) return fallback;
  if (!j[key].is_bool()) {
    throw std::invalid_argument(std::string("urban_water_opt: field '") + key + "' must be a boolean");
  }
  return j[key].as_bool();
}

inline std::vector<double> read_finite_vec(const Json& arr, const char* name) {
  if (!arr.is_array()) {
    throw std::invalid_argument(std::string("urban_water_opt: '") + name + "' must be an array of finite numbers");
  }
  std::vector<double> out;
  out.reserve(arr.size());
  for (std::size_t i = 0; i < arr.size(); ++i) {
    if (!arr[i].is_number()) {
      throw std::invalid_argument(std::string("urban_water_opt: '") + name + "' contains non-numeric entry");
    }
    const double v = arr[i].as_number();
    if (!std::isfinite(v)) {
      throw std::invalid_argument(std::string("urban_water_opt: '") + name + "' contains non-finite entry");
    }
    out.push_back(v);
  }
  return out;
}

inline bool parse_purpose_mode(std::string_view raw, WaterOptPurposeMode& out) noexcept {
  const std::string t = normalize_token(raw);
  if (t == "equitablemunicipalwaterprotection") {
    out = WaterOptPurposeMode::EquitableMunicipalWaterProtection;
    return true;
  }
  if (t == "anticipatoryemergencystaging") {
    out = WaterOptPurposeMode::AnticipatoryEmergencyStaging;
    return true;
  }
  if (t == "bluegreenspongeadaptation") {
    out = WaterOptPurposeMode::BlueGreenSpongeAdaptation;
    return true;
  }
  if (t == "solidaritycatchmentfinancing") {
    out = WaterOptPurposeMode::SolidarityCatchmentFinancing;
    return true;
  }
  if (t == "punitivewaterdisconnection") {
    out = WaterOptPurposeMode::PunitiveWaterDisconnection;
    return true;
  }
  if (t == "redlineddistrictabandonment") {
    out = WaterOptPurposeMode::RedlinedDistrictAbandonment;
    return true;
  }
  if (t == "speculativefloodplaindisplacement") {
    out = WaterOptPurposeMode::SpeculativeFloodplainDisplacement;
    return true;
  }
  if (t == "coercivetariffextraction") {
    out = WaterOptPurposeMode::CoerciveTariffExtraction;
    return true;
  }
  return false;
}

inline std::vector<std::string> scan_prohibited_attributes(const std::vector<std::string>& attrs) {
  static const std::array<const char*, 26> kBlockedTokens = {
      "race", "ethnicity", "religion", "caste", "nationality", "citizenship",
      "immigration", "politicalparty", "gender", "sexualorientation",
      "ageexclusion", "disabilityexclusion", "minoritystatus",
      "redline", "redlining", "watercutoff", "punitivedisconnection",
      "forcedeviction", "speculativedisplacement", "slumclearance",
      "creditdenial", "insurancedenial", "coercivetariff",
      "abandondistrict", "propertyvalueonlytriage", "wealthweightedlife"
  };
  std::vector<std::string> blocked;
  for (const auto& a : attrs) {
    const std::string norm = normalize_token(a);
    for (const char* tok : kBlockedTokens) {
      if (norm.find(tok) != std::string::npos) {
        blocked.push_back(a);
        break;
      }
    }
  }
  return blocked;
}

struct UnsdAuditResult {
  bool checked = false;
  bool all_eight_present = false;
  bool anz_and_oceania_separated = true;
  std::vector<std::string> present_regions;
  std::vector<std::string> missing_regions;
  std::vector<std::string> conflated_labels;
};

inline UnsdAuditResult audit_unsd_regions(const std::vector<std::string>& regions) {
  static const std::array<const char*, 8> kCanonicalRegions = {
      "Sub-Saharan Africa",
      "Northern Africa and Western Asia",
      "Central and Southern Asia",
      "Eastern and South-Eastern Asia",
      "Latin America and the Caribbean",
      "Australia and New Zealand",
      "Oceania (excluding Australia and New Zealand)",
      "Europe and Northern America"
  };
  UnsdAuditResult res;
  if (regions.empty()) {
    res.checked = false;
    res.anz_and_oceania_separated = true;
    return res;
  }
  res.checked = true;
  std::set<std::string> found_norm;
  bool saw_anz = false;
  bool saw_oceania_excl = false;
  for (const auto& r : regions) {
    const std::string lt = lower_trim(r);
    const std::string nt = normalize_token(r);
    // Strict Pacific separation check: reject conflated Oceania / Asia-Pacific labels.
    if (nt == "oceania" || nt == "asiapacific" || nt == "australiaandoceania" ||
        nt == "oceaniaincludingaustraliaandnewzealand" || nt == "anzacoceania" ||
        nt == "australasiaandoceania" || lt == "oceania (all)") {
      res.conflated_labels.push_back(r);
      res.anz_and_oceania_separated = false;
      continue;
    }
    if (nt == normalize_token("Australia and New Zealand")) saw_anz = true;
    if (nt == normalize_token("Oceania (excluding Australia and New Zealand)")) saw_oceania_excl = true;
    found_norm.insert(nt);
  }
  for (const char* canon : kCanonicalRegions) {
    if (found_norm.count(normalize_token(canon)) > 0) {
      res.present_regions.emplace_back(canon);
    } else {
      res.missing_regions.emplace_back(canon);
    }
  }
  res.all_eight_present = res.missing_regions.empty() && res.conflated_labels.empty();
  if ((saw_anz || saw_oceania_excl) && res.conflated_labels.empty()) {
    res.anz_and_oceania_separated = true;
  }
  return res;
}

struct FirewallEvaluation {
  bool admitted = false;
  WaterOptPurposeMode mode = WaterOptPurposeMode::PunitiveWaterDisconnection;
  std::string mode_name;
  std::string verdict = "RejectedProhibitedUse";
  std::string code = "REFUSED_PROHIBITED_PURPOSE";
  std::string reason;
  double subsistence_floor_lpcd = kWhoSurvivalSubsistenceLpcd;
  bool subsistence_floor_passed = true;
  std::vector<std::string> blocked_attributes;
  UnsdAuditResult unsd;
};

inline FirewallEvaluation evaluate_firewall(
    const Json& r,
    WaterOptPurposeMode default_mode) {
  FirewallEvaluation ev;
  std::string raw_mode = purpose_mode_name(default_mode);
  if (r.has("purpose_mode") && !r["purpose_mode"].is_null()) {
    if (!r["purpose_mode"].is_string()) {
      ev.admitted = false;
      ev.verdict = "RejectedProhibitedUse";
      ev.code = "REFUSED_UNKNOWN_PURPOSE";
      ev.reason = "purpose_mode must be a valid WaterOptPurposeMode string";
      return ev;
    }
    raw_mode = r["purpose_mode"].as_string();
  }

  WaterOptPurposeMode parsed = default_mode;
  const bool recognized = parse_purpose_mode(raw_mode, parsed);
  ev.mode = parsed;
  ev.mode_name = recognized ? std::string(purpose_mode_name(parsed)) : raw_mode;

  // Read optional attribute list for Section 3.5/3.6 scanning.
  std::vector<std::string> attrs;
  if (r.has("attributes") && r["attributes"].is_array()) {
    for (std::size_t i = 0; i < r["attributes"].size(); ++i) {
      if (r["attributes"][i].is_string()) attrs.push_back(r["attributes"][i].as_string());
    }
  }
  ev.blocked_attributes = scan_prohibited_attributes(attrs);

  // Read optional UNSD region list for Oceania separation check.
  std::vector<std::string> regions;
  if (r.has("sdg_regions") && r["sdg_regions"].is_array()) {
    for (std::size_t i = 0; i < r["sdg_regions"].size(); ++i) {
      if (r["sdg_regions"][i].is_string()) regions.push_back(r["sdg_regions"][i].as_string());
    }
  }
  ev.unsd = audit_unsd_regions(regions);

  // Check mandatory WHO survival subsistence water floor (>= 50 L/capita/day).
  ev.subsistence_floor_lpcd = require_finite_number(
      r, "min_liters_per_capita_day", kWhoSurvivalSubsistenceLpcd);
  ev.subsistence_floor_passed = (ev.subsistence_floor_lpcd >= kWhoSurvivalSubsistenceLpcd - 1e-9);

  if (!recognized) {
    ev.admitted = false;
    ev.verdict = "RejectedProhibitedUse";
    ev.code = "REFUSED_UNKNOWN_PURPOSE";
    ev.reason = "Unrecognized WaterOptPurposeMode refused under Neutrality Declaration Sections 3.5 and 3.6.";
    return ev;
  }
  if (!is_admitted_water_opt_purpose(parsed)) {
    ev.admitted = false;
    ev.verdict = "RejectedProhibitedUse";
    ev.code = "REFUSED_PROHIBITED_PURPOSE";
    ev.reason = "Refused coercive or extractive water-planning purpose under Wanhong Huang Declaration of Permanent Political Neutrality Sections 3.5 and 3.6.";
    return ev;
  }
  if (!ev.blocked_attributes.empty()) {
    ev.admitted = false;
    ev.verdict = "RejectedProhibitedUse";
    ev.code = "REFUSED_PROHIBITED_ATTRIBUTE";
    ev.reason = "Refused prohibited demographic, redlining, displacement, or punitive-cutoff attribute under Sections 3.5 and 3.6.";
    return ev;
  }
  if (!ev.subsistence_floor_passed) {
    ev.admitted = false;
    ev.verdict = "RejectedProhibitedUse";
    ev.code = "REFUSED_SUBSISTENCE_WATER_FLOOR_VIOLATION";
    ev.reason = "Refused request violating WHO 50 L/capita/day survival subsistence-water floor under Section 3.6 Care-Ethics Firewall.";
    return ev;
  }
  if (ev.unsd.checked && !ev.unsd.anz_and_oceania_separated) {
    ev.admitted = false;
    ev.verdict = "RejectedProhibitedUse";
    ev.code = "REFUSED_PACIFIC_CONFLATION";
    ev.reason = "Refused conflated Pacific regional label: Australia and New Zealand must be strictly separated from Oceania (excluding Australia and New Zealand).";
    return ev;
  }

  ev.admitted = true;
  ev.verdict = "Admitted";
  ev.code = "ADMITTED";
  ev.reason = "Admitted preventive municipal water protection and equitable adaptation mode.";
  return ev;
}

inline void require_admitted_firewall(const Json& r, WaterOptPurposeMode default_mode) {
  const auto ev = evaluate_firewall(r, default_mode);
  if (!ev.admitted) {
    throw std::invalid_argument("urban_water_opt [" + ev.code + "]: " + ev.reason);
  }
}

inline std::string neutrality_citation() {
  return "Wanhong Huang Declaration of Permanent Political Neutrality Sections 3.5 and 3.6 "
         "(Care-Ethics Anti-Utilitarian Firewall): strictly admits EquitableMunicipalWaterProtection, "
         "AnticipatoryEmergencyStaging, BlueGreenSpongeAdaptation, and SolidarityCatchmentFinancing; "
         "enforces WHO 50 L/capita/day survival water floor and UNSD Pacific separation; statically "
         "and dynamically refuses PunitiveWaterDisconnection, RedlinedDistrictAbandonment, "
         "SpeculativeFloodplainDisplacement, and CoerciveTariffExtraction.";
}

// ============================================================================
// 2. Domain Data Structures: Districts, Five-Class Criticality, Hybrid Genome
// ============================================================================

struct FiveClassTriggers {
  double class_i = 0.55;    // Impulsive shocks (seismic/cloudburst/cyclone)
  double class_ii = 0.72;   // Persistent regimes (drought/blocking/prolonged rain)
  double class_iii = 0.65;  // Secular drift & return-period compression
  double class_iv = 0.60;   // Oscillatory phase resonance (monsoon/king-tide/ENSO)
  double class_v = 0.78;    // Compound whiplash & surge+rain+blackout coupling
};

struct DistrictProfile {
  std::string id;
  std::string name;
  double population = 100000.0;
  double income_per_capita = 15000.0;
  double baseline_vulnerability = 0.50;
  std::vector<double> flood_depths_m;  // Aligned with return_periods
  double drought_deficit_index = 0.50;
  double critical_facilities = 8.0;
  double subsistence_baseline_lpcd = 80.0;
};

struct CityCatchment {
  std::string city_name = "CompositeCoastalCatchment";
  std::vector<double> return_periods = {10.0, 20.0, 50.0, 100.0, 200.0, 500.0};
  std::vector<DistrictProfile> districts;
  FiveClassTriggers triggers;
  double budget_ceiling_musd = 260.0;
  double discount_rate = 0.04;
  double horizon_years = 30.0;
  double tau_tip_years = 12.0;
  double sarlin_mu = 0.75;
  double atkinson_epsilon = 1.5;
  double min_liters_per_capita_day = kWhoSurvivalSubsistenceLpcd;
  double min_hydraulic_head_m = 15.0;
  double max_allowed_r_adapt = 1.25;
  bool has_epanet = false;
  cw::Network epanet_net;
  std::string epanet_fracture_pipe;
};

inline std::vector<DistrictProfile> default_districts() {
  return {
      {"D1", "Affluent Central Core", 110000.0, 42000.0, 0.22, {0.15, 0.25, 0.42, 0.62, 0.85, 1.15}, 0.28, 12.0, 140.0},
      {"D2", "Historic Port Commercial", 95000.0, 34000.0, 0.35, {0.28, 0.45, 0.72, 1.02, 1.35, 1.75}, 0.35, 10.0, 125.0},
      {"D3", "Mid-Income Suburban Belt", 120000.0, 22000.0, 0.42, {0.22, 0.38, 0.60, 0.88, 1.18, 1.55}, 0.48, 8.0, 105.0},
      {"D4", "Low-Lying Riverine Ward", 105000.0, 11500.0, 0.68, {0.55, 0.82, 1.18, 1.58, 1.98, 2.45}, 0.62, 7.0, 78.0},
      {"D5", "Informal Floodplain Ward", 95000.0, 5800.0, 0.85, {0.72, 1.05, 1.48, 1.92, 2.38, 2.90}, 0.78, 6.0, 62.0},
      {"D6", "Peripheral Dry-Fringe Care Ward", 75000.0, 7200.0, 0.76, {0.40, 0.65, 0.98, 1.32, 1.68, 2.10}, 0.88, 9.0, 58.0}
  };
}

inline const std::array<const char*, kGenomeDim>& genome_names() {
  static const std::array<const char*, kGenomeDim> kNames = {
      "gray_storm_drain_upsizing",
      "gray_trunk_loop_redundancy",
      "gray_pump_backup_power",
      "gray_floodwall_storage",
      "bg_permeable_bioswales",
      "bg_wetlands_daylighting",
      "bg_managed_aquifer_recharge",
      "op_prerelease_trigger",
      "op_mobile_staging_clearing",
      "op_adaptive_tariff_subsistence",
      "fin_layered_transfer_share",
      "sol_pro_poor_equity_targeting"
  };
  return kNames;
}

inline hv::Real parse_portfolio_genome(const Json& r, const char* key = "portfolio") {
  // Default balanced hybrid portfolio if omitted.
  hv::Real x = {0.25, 0.60, 0.70, 0.25, 0.72, 0.68, 0.78, 0.35, 0.75, 0.72, 0.65, 0.82};
  if (!r.has(key) || r[key].is_null()) return x;
  const Json& p = r[key];
  if (p.is_array()) {
    const auto v = read_finite_vec(p, key);
    if (v.size() < kGenomeDim) {
      throw std::invalid_argument("urban_water_opt: portfolio array must have at least 12 entries in [0, 1]");
    }
    for (std::size_t i = 0; i < kGenomeDim; ++i) {
      if (v[i] < 0.0 || v[i] > 1.0) {
        throw std::invalid_argument("urban_water_opt: portfolio genes must lie in [0, 1]");
      }
      x[i] = v[i];
    }
    return x;
  }
  if (p.is_object()) {
    const auto& names = genome_names();
    for (std::size_t i = 0; i < kGenomeDim; ++i) {
      if (p.has(names[i]) && !p[names[i]].is_null()) {
        const double v = require_finite_number(p, names[i], x[i]);
        if (v < 0.0 || v > 1.0) {
          throw std::invalid_argument(std::string("urban_water_opt: gene '") + names[i] + "' must lie in [0, 1]");
        }
        x[i] = v;
      }
    }
    return x;
  }
  throw std::invalid_argument("urban_water_opt: portfolio must be an array or object");
}

inline Json portfolio_to_json(const hv::Real& x) {
  Json obj = Json::object();
  const auto& names = genome_names();
  for (std::size_t i = 0; i < kGenomeDim && i < x.size(); ++i) {
    obj.set(names[i], json_num(x[i]));
  }
  return obj;
}

inline CityCatchment parse_catchment(const Json& r) {
  CityCatchment c;
  if (r.has("city_name") && r["city_name"].is_string()) {
    c.city_name = r["city_name"].as_string();
  }
  if (r.has("return_periods") && !r["return_periods"].is_null()) {
    c.return_periods = read_finite_vec(r["return_periods"], "return_periods");
    if (c.return_periods.size() < 2) {
      throw std::invalid_argument("urban_water_opt: return_periods requires at least 2 ascending values > 1");
    }
    for (std::size_t k = 0; k < c.return_periods.size(); ++k) {
      if (!(c.return_periods[k] > 1.0)) {
        throw std::invalid_argument("urban_water_opt: return_periods must exceed 1.0");
      }
      if (k > 0 && !(c.return_periods[k] > c.return_periods[k - 1])) {
        throw std::invalid_argument("urban_water_opt: return_periods must strictly ascend");
      }
    }
  }
  if (r.has("criticality_triggers") && r["criticality_triggers"].is_object()) {
    const Json& ct = r["criticality_triggers"];
    c.triggers.class_i = std::clamp(require_finite_number(ct, "class_i", c.triggers.class_i), 0.0, 1.0);
    c.triggers.class_ii = std::clamp(require_finite_number(ct, "class_ii", c.triggers.class_ii), 0.0, 1.0);
    c.triggers.class_iii = std::clamp(require_finite_number(ct, "class_iii", c.triggers.class_iii), 0.0, 1.0);
    c.triggers.class_iv = std::clamp(require_finite_number(ct, "class_iv", c.triggers.class_iv), 0.0, 1.0);
    c.triggers.class_v = std::clamp(require_finite_number(ct, "class_v", c.triggers.class_v), 0.0, 1.0);
  }
  c.budget_ceiling_musd = require_finite_number(r, "budget_ceiling_musd", c.budget_ceiling_musd);
  if (!(c.budget_ceiling_musd > 0.0)) {
    throw std::invalid_argument("urban_water_opt: budget_ceiling_musd must be > 0");
  }
  c.discount_rate = require_finite_number(r, "discount_rate", c.discount_rate);
  if (c.discount_rate < 0.0 || c.discount_rate > 0.30) {
    throw std::invalid_argument("urban_water_opt: discount_rate must lie in [0, 0.30]");
  }
  c.horizon_years = require_finite_number(r, "horizon_years", c.horizon_years);
  if (c.horizon_years < 1.0 || c.horizon_years > 120.0) {
    throw std::invalid_argument("urban_water_opt: horizon_years must lie in [1, 120]");
  }
  c.tau_tip_years = require_finite_number(r, "tau_tip_years", c.tau_tip_years);
  if (!(c.tau_tip_years > 0.5)) {
    throw std::invalid_argument("urban_water_opt: tau_tip_years must exceed 0.5");
  }
  c.sarlin_mu = require_finite_number(r, "sarlin_mu", c.sarlin_mu);
  if (!(c.sarlin_mu > 0.05 && c.sarlin_mu < 0.95)) {
    throw std::invalid_argument("urban_water_opt: sarlin_mu must lie in (0.05, 0.95)");
  }
  c.atkinson_epsilon = require_finite_number(r, "atkinson_epsilon", c.atkinson_epsilon);
  if (!(c.atkinson_epsilon > 0.0 && c.atkinson_epsilon <= 5.0)) {
    throw std::invalid_argument("urban_water_opt: atkinson_epsilon must lie in (0, 5]");
  }
  c.min_liters_per_capita_day = require_finite_number(
      r, "min_liters_per_capita_day", kWhoSurvivalSubsistenceLpcd);
  c.min_hydraulic_head_m = require_finite_number(r, "min_hydraulic_head_m", c.min_hydraulic_head_m);
  if (!(c.min_hydraulic_head_m > 0.0)) {
    throw std::invalid_argument("urban_water_opt: min_hydraulic_head_m must be > 0");
  }
  c.max_allowed_r_adapt = require_finite_number(r, "max_allowed_r_adapt", c.max_allowed_r_adapt);
  if (bool_or(r, "strict_tau_feasibility", false)) {
    c.max_allowed_r_adapt = std::min(c.max_allowed_r_adapt, 1.0);
  }

  if (r.has("districts") && !r["districts"].is_null()) {
    if (!r["districts"].is_array() || r["districts"].size() == 0) {
      throw std::invalid_argument("urban_water_opt: districts must be a non-empty array");
    }
    const std::size_t n_rp = c.return_periods.size();
    for (std::size_t i = 0; i < r["districts"].size(); ++i) {
      const Json& d = r["districts"][i];
      if (!d.is_object()) {
        throw std::invalid_argument("urban_water_opt: each district must be an object");
      }
      DistrictProfile dp;
      dp.id = d.has("id") && d["id"].is_string() ? d["id"].as_string() : ("D" + std::to_string(i + 1));
      dp.name = d.has("name") && d["name"].is_string() ? d["name"].as_string() : dp.id;
      dp.population = require_finite_number(d, "population", 100000.0);
      dp.income_per_capita = require_finite_number(d, "income_per_capita", 15000.0);
      dp.baseline_vulnerability = std::clamp(require_finite_number(d, "baseline_vulnerability", 0.5), 0.01, 1.0);
      dp.drought_deficit_index = std::clamp(require_finite_number(d, "drought_deficit_index", 0.5), 0.0, 1.0);
      dp.critical_facilities = std::max(1.0, require_finite_number(d, "critical_facilities", 6.0));
      dp.subsistence_baseline_lpcd = std::max(40.0, require_finite_number(d, "subsistence_baseline_lpcd", 75.0));
      if (!(dp.population > 0.0) || !(dp.income_per_capita > 0.0)) {
        throw std::invalid_argument("urban_water_opt: district population and income_per_capita must be > 0");
      }
      if (d.has("flood_depths_m") && d["flood_depths_m"].is_array()) {
        dp.flood_depths_m = read_finite_vec(d["flood_depths_m"], "flood_depths_m");
      } else if (d.has("flood_depth_rp") && d["flood_depth_rp"].is_object()) {
        const Json& fm = d["flood_depth_rp"];
        dp.flood_depths_m.reserve(n_rp);
        for (double rp : c.return_periods) {
          const std::string k = "rp" + std::to_string(static_cast<int>(std::llround(rp)));
          dp.flood_depths_m.push_back(std::max(0.0, require_finite_number(fm, k.c_str(), 0.4)));
        }
      } else {
        dp.flood_depths_m.assign(n_rp, 0.5);
        for (std::size_t k = 0; k < n_rp; ++k) {
          dp.flood_depths_m[k] = 0.25 + 0.35 * static_cast<double>(k);
        }
      }
      if (dp.flood_depths_m.size() != n_rp) {
        throw std::invalid_argument("urban_water_opt: district flood_depths_m length must match return_periods");
      }
      for (double h : dp.flood_depths_m) {
        if (h < 0.0) throw std::invalid_argument("urban_water_opt: flood depths must be >= 0");
      }
      c.districts.push_back(std::move(dp));
    }
  } else {
    c.districts = default_districts();
    if (c.return_periods.size() != 6) {
      for (auto& dp : c.districts) {
        std::vector<double> resampled(c.return_periods.size(), 0.5);
        for (std::size_t k = 0; k < c.return_periods.size(); ++k) {
          const double t = std::clamp(std::log(c.return_periods[k] / 10.0) / std::log(50.0), 0.0, 1.0);
          resampled[k] = dp.flood_depths_m.front() + t * (dp.flood_depths_m.back() - dp.flood_depths_m.front());
        }
        dp.flood_depths_m = std::move(resampled);
      }
    }
  }

  if (r.has("inp_text") && r["inp_text"].is_string() && !r["inp_text"].as_string().empty()) {
    std::istringstream iss(r["inp_text"].as_string());
    c.epanet_net = cw::read_inp(iss);
    if (c.epanet_net.junctions.empty() || c.epanet_net.pipes.empty()) {
      throw std::invalid_argument("urban_water_opt: EPANET inp_text must contain junctions and pipes");
    }
    c.has_epanet = true;
    if (r.has("fracture_pipe_id") && r["fracture_pipe_id"].is_string()) {
      c.epanet_fracture_pipe = r["fracture_pipe_id"].as_string();
    } else {
      c.epanet_fracture_pipe = c.epanet_net.pipes.front().id;
    }
  }

  return c;
}

// ============================================================================
// 3. EPANET Hydraulic Counterfactual Modifier (composing civil_engineering::water)
// ============================================================================

inline cw::Network default_municipal_network() {
  cw::Network net;
  net.title = "DefaultMunicipalLoopNet";
  net.headloss = "H-W";
  net.duration = 12.0 * 3600.0;
  net.hydraulic_step = 3600.0;
  net.pattern_step = 3600.0;
  net.patterns["1"] = {0.85, 0.95, 1.10, 1.25, 1.35, 1.30, 1.15, 1.05, 1.00, 0.95, 0.90, 0.85};
  net.reservoirs = {{"R1", 45.0, ""}};
  net.tanks = {{"T1", 52.0, 12.0, 2.0, 18.0, 16.0}};
  net.junctions = {
      {"J1", 10.0, 0.008, "1"},
      {"J2", 12.0, 0.014, "1"},
      {"J3", 14.0, 0.012, "1"},
      {"J4", 16.0, 0.015, "1"},
      {"J5", 18.0, 0.012, "1"},
      {"J6", 20.0, 0.010, "1"}
  };
  net.pipes = {
      {"P_TRUNK", "J1", "J2", 1200.0, 0.35, 110.0, 0.0, true, false},
      {"P_TANK", "T1", "J2", 180.0, 0.35, 115.0, 0.0, true, false},
      {"P_23", "J2", "J3", 900.0, 0.25, 110.0, 0.0, true, false},
      {"P_34", "J3", "J4", 900.0, 0.22, 105.0, 0.0, true, false},
      {"P_45", "J4", "J5", 850.0, 0.20, 105.0, 0.0, true, false},
      {"P_56", "J5", "J6", 850.0, 0.18, 100.0, 0.0, true, false},
      {"P_25", "J2", "J5", 1600.0, 0.18, 100.0, 0.0, true, false}
  };
  net.pumps = {{"PUMP1", "R1", "J1", {{0.08, 35.0}}, 0.0, true, ""}};
  return net;
}

inline std::string find_most_critical_pipe(const cw::Network& net, double required_pressure) {
  if (net.pipes.empty()) return "";
  std::vector<std::string> ids;
  ids.reserve(net.pipes.size());
  for (const auto& p : net.pipes) ids.push_back(p.id);
  cw::Options o;
  o.pressure_driven = true;
  o.minimum_pressure = 0.0;
  o.required_pressure = required_pressure;
  const auto crit = cw::criticality(net, o, ids);
  if (crit.empty()) return net.pipes.front().id;
  if (crit.front().delivered < 0.999999) return crit.front().link;
  // When all single-pipe failures keep full delivery at nominal head, select the
  // highest-flow primary trunk pipe from the steady-state hydraulic snapshot.
  const auto snap = cw::solve(net, o);
  std::string best_id = net.pipes.front().id;
  double max_q = -1.0;
  for (std::size_t i = 0; i < net.pipes.size() && i < snap.flow.size(); ++i) {
    const double aq = std::fabs(snap.flow[i]);
    if (aq > max_q) {
      max_q = aq;
      best_id = net.pipes[i].id;
    }
  }
  return best_id;
}

inline cw::Network apply_portfolio_to_epanet(
    const cw::Network& base,
    const hv::Real& x,
    const std::string& target_pipe_id,
    bool drought_regime,
    bool emergency_blackout = false) {
  cw::Network up = base;
  const double loop_x = x[1];      // gray_trunk_loop_redundancy
  const double backup_x = x[2];    // gray_pump_backup_power
  const double storage_x = x[3];   // gray_floodwall_storage
  const double bg_mar_x = 0.45 * x[5] + 0.55 * x[6];
  const double conserve_x = x[9];  // op_adaptive_tariff_subsistence

  // 1. Pipe rehabilitation & trunk diameter upsizing for hydraulic headroom.
  const double diam_scale = 1.0 + 0.22 * loop_x + 0.08 * x[0];
  const double rough_boost = (up.headloss == "H-W") ? (1.0 + 0.15 * loop_x) : (1.0 - 0.15 * loop_x);
  for (auto& p : up.pipes) {
    p.diameter *= diam_scale;
    p.roughness = std::max(1e-5, p.roughness * rough_boost);
  }

  // 2. Add redundant seismic-flexible parallel bypass around target critical trunk pipe
  //    plus a distal cross-loop tie-in so N-1 single-pipe fractures do not sever service.
  if (loop_x > 0.10 && !up.pipes.empty()) {
    const cw::Pipe* crit_pipe = &up.pipes.front();
    for (const auto& p : up.pipes) {
      if (p.id == target_pipe_id) {
        crit_pipe = &p;
        break;
      }
    }
    cw::Pipe bypass = *crit_pipe;
    bypass.id = "HYB_BYPASS_" + crit_pipe->id;
    bypass.diameter = std::max(0.15, crit_pipe->diameter * (0.65 + 0.35 * loop_x));
    bypass.length = crit_pipe->length * 1.05;
    bypass.open = true;
    bypass.check_valve = false;
    up.pipes.push_back(bypass);

    if (up.junctions.size() >= 4 && loop_x >= 0.35) {
      cw::Pipe cross;
      cross.id = "HYB_CROSS_LOOP";
      cross.from = up.junctions[1].id;
      cross.to = up.junctions.back().id;
      cross.length = std::max(300.0, crit_pipe->length * 0.85);
      cross.diameter = std::max(0.20, crit_pipe->diameter * (0.60 + 0.30 * loop_x));
      cross.roughness = (up.headloss == "H-W") ? 130.0 : 0.0001;
      cross.minor_loss = 0.0;
      cross.open = true;
      cross.check_valve = false;
      up.pipes.push_back(cross);
    }
  }

  // 3. Elevated storage & MAR buffer expansion for tanks and source head stabilization.
  const double tank_cap_boost = 1.0 + 0.40 * (0.55 * storage_x + 0.45 * bg_mar_x);
  for (auto& t : up.tanks) {
    t.diameter *= tank_cap_boost;
    const double span = std::max(1.0, t.max_level - t.min_level);
    t.max_level += 0.25 * span * (0.5 * storage_x + 0.5 * bg_mar_x);
    t.level = std::min(t.max_level, t.level + 0.28 * span * (0.4 * storage_x + 0.6 * bg_mar_x));
  }

  // 4. Standby microgrid backup pump: installed physically, stays offline during normal
  //    grid operation to avoid excess headwaste, and engages automatically during blackouts.
  if (backup_x > 0.15 && !up.pumps.empty()) {
    const auto& base_pump = up.pumps.front();
    cw::Pump backup_pump = base_pump;
    backup_pump.id = "HYB_MICROGRID_PUMP";
    backup_pump.open = emergency_blackout;
    for (auto& pt : backup_pump.curve) {
      pt.first *= (0.75 + 0.35 * backup_x);
      pt.second *= (1.0 + 0.10 * backup_x);
    }
    up.pumps.push_back(backup_pump);
  }

  // 5. During drought drawdown, MAR + adaptive conservation (protecting WHO 50 L/cap/day
  //    subsistence floor) safely relieves non-essential peak demand by up to 22% while
  //    aquifer recharge stabilizes source head.
  if (drought_regime) {
    const double nonessential_trim = std::clamp(0.14 * conserve_x + 0.12 * bg_mar_x, 0.0, 0.24);
    for (auto& j : up.junctions) {
      j.demand *= (1.0 - nonessential_trim);
    }
    for (auto& res : up.reservoirs) {
      res.head += 3.5 * bg_mar_x + 2.0 * storage_x;
    }
  }

  return up;
}

struct EpanetMetrics {
  bool converged = false;
  double delivered_fraction = 0.0;
  double todini_resilience = 0.0;
  bool resilience_defined = false;
  std::size_t deficient_junctions = 0;
  double min_pressure_m = 0.0;
  double mean_pressure_m = 0.0;
  double n_minus_1_min_delivered = 0.0;
  double n_minus_1_mean_delivered = 0.0;
  double extended_min_delivered = 0.0;
  double extended_min_tank_level_m = 0.0;
};

inline EpanetMetrics measure_epanet_state(
    const cw::Network& net,
    const cw::Options& base_opt,
    bool run_criticality,
    bool run_extended) {
  EpanetMetrics m;
  cw::Options o = base_opt;
  o.pressure_driven = true;

  const auto snap = cw::solve(net, o);
  m.converged = snap.converged;

  double asked = 0.0, got = 0.0;
  double min_p = std::numeric_limits<double>::infinity();
  double sum_p = 0.0;
  std::size_t p_count = 0;
  for (std::size_t i = 0; i < net.junctions.size(); ++i) {
    asked += snap.required[i];
    got += snap.demand[i];
    if (std::isfinite(snap.pressure[i])) {
      min_p = std::min(min_p, snap.pressure[i]);
      sum_p += snap.pressure[i];
      ++p_count;
    }
    if (snap.required[i] > 1e-12 && !(snap.pressure[i] >= o.required_pressure - 1e-6)) {
      ++m.deficient_junctions;
    }
  }
  m.delivered_fraction = (asked > 1e-12) ? std::clamp(got / asked, 0.0, 1.0) : 1.0;
  m.min_pressure_m = (p_count > 0 && std::isfinite(min_p)) ? min_p : 0.0;
  m.mean_pressure_m = (p_count > 0) ? (sum_p / static_cast<double>(p_count)) : 0.0;

  const auto res = cw::resilience(net, snap, o.required_pressure);
  m.resilience_defined = std::isfinite(res.index);
  m.todini_resilience = std::isfinite(res.index) ? std::clamp(res.index, -1.0, 1.0) : 0.0;

  if (run_criticality && !net.pipes.empty()) {
    std::vector<std::string> pipe_ids;
    pipe_ids.reserve(net.pipes.size());
    for (const auto& p : net.pipes) {
      if (o.open.count(p.id) == 0 || o.open.at(p.id)) {
        pipe_ids.push_back(p.id);
      }
    }
    if (!pipe_ids.empty()) {
      const auto crit = cw::criticality(net, o, pipe_ids);
      double min_d = 1.0;
      double sum_d = 0.0;
      for (const auto& c : crit) {
        min_d = std::min(min_d, c.delivered);
        sum_d += c.delivered;
      }
      m.n_minus_1_min_delivered = std::clamp(min_d, 0.0, 1.0);
      m.n_minus_1_mean_delivered = std::clamp(sum_d / static_cast<double>(crit.size()), 0.0, 1.0);
    } else {
      m.n_minus_1_min_delivered = m.delivered_fraction;
      m.n_minus_1_mean_delivered = m.delivered_fraction;
    }
  } else {
    m.n_minus_1_min_delivered = m.delivered_fraction;
    m.n_minus_1_mean_delivered = m.delivered_fraction;
  }

  if (run_extended) {
    cw::Network sim_net = net;
    if (!(sim_net.duration > 0.0)) sim_net.duration = 12.0 * 3600.0;
    if (!(sim_net.hydraulic_step > 0.0)) sim_net.hydraulic_step = 3600.0;
    // Cap extended simulation at 24 steps for crisp response latency.
    sim_net.duration = std::min(sim_net.duration, 24.0 * sim_net.hydraulic_step);
    const auto series = cw::simulate(sim_net, o);
    double worst_deliv = 1.0;
    for (const auto& s : series.snapshots) {
      double sa = 0.0, sg = 0.0;
      for (std::size_t i = 0; i < sim_net.junctions.size(); ++i) {
        sa += s.required[i];
        sg += s.demand[i];
      }
      if (sa > 1e-12) worst_deliv = std::min(worst_deliv, std::clamp(sg / sa, 0.0, 1.0));
    }
    m.extended_min_delivered = worst_deliv;
    double min_tk = std::numeric_limits<double>::infinity();
    for (const auto& kv : series.tank_level) {
      for (double lv : kv.second) {
        if (std::isfinite(lv)) min_tk = std::min(min_tk, lv);
      }
    }
    m.extended_min_tank_level_m = std::isfinite(min_tk) ? min_tk : 0.0;
  } else {
    m.extended_min_delivered = m.delivered_fraction;
  }

  return m;
}

inline Json epanet_metrics_json(const EpanetMetrics& m) {
  return Json::object({
      {"converged", Json(m.converged)},
      {"delivered_fraction", json_num(m.delivered_fraction)},
      {"todini_resilience", json_num(m.todini_resilience)},
      {"resilience_defined", Json(m.resilience_defined)},
      {"deficient_junctions", Json(static_cast<double>(m.deficient_junctions))},
      {"min_pressure_m", json_num(m.min_pressure_m)},
      {"mean_pressure_m", json_num(m.mean_pressure_m)},
      {"n_minus_1_min_delivered", json_num(m.n_minus_1_min_delivered)},
      {"n_minus_1_mean_delivered", json_num(m.n_minus_1_mean_delivered)},
      {"extended_min_delivered", json_num(m.extended_min_delivered)},
      {"extended_min_tank_level_m", json_num(m.extended_min_tank_level_m)}
  });
}

// ============================================================================
// 4. Core Five-Objective Portfolio Evaluator (Op 1 + Optimizer Objective)
// ============================================================================

inline double compute_discrete_cvar(
    std::vector<std::pair<double, double>> loss_prob,
    double alpha = 0.95) {
  if (loss_prob.empty()) return 0.0;
  double p_sum = 0.0;
  for (const auto& lp : loss_prob) p_sum += std::max(0.0, lp.second);
  if (!(p_sum > 0.0)) return 0.0;
  for (auto& lp : loss_prob) lp.second = std::max(0.0, lp.second) / p_sum;
  // Sort descending by loss to accumulate the exact upper (1 - alpha) tail.
  std::sort(loss_prob.begin(), loss_prob.end(), [](const auto& a, const auto& b) {
    return a.first > b.first;
  });
  const double tail = std::clamp(1.0 - alpha, 1e-6, 1.0);
  double remaining = tail;
  double weighted = 0.0;
  for (const auto& lp : loss_prob) {
    if (remaining <= 0.0) break;
    const double take = std::min(remaining, lp.second);
    weighted += take * lp.first;
    remaining -= take;
  }
  return weighted / tail;
}

inline double compute_atkinson_index(
    const std::vector<double>& values,
    const std::vector<double>& weights,
    double epsilon) {
  if (values.empty() || values.size() != weights.size()) return 0.0;
  double w_sum = 0.0;
  for (double w : weights) w_sum += std::max(0.0, w);
  if (!(w_sum > 0.0)) return 0.0;

  double mean = 0.0;
  for (std::size_t i = 0; i < values.size(); ++i) {
    mean += (std::max(0.0, weights[i]) / w_sum) * std::max(1e-6, values[i]);
  }
  if (!(mean > 1e-12)) return 0.0;

  double ede = 0.0;
  if (std::fabs(epsilon - 1.0) < 1e-6) {
    double log_sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
      log_sum += (std::max(0.0, weights[i]) / w_sum) * std::log(std::max(1e-6, values[i]));
    }
    ede = std::exp(log_sum);
  } else {
    const double p = 1.0 - epsilon;
    double pow_sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
      pow_sum += (std::max(0.0, weights[i]) / w_sum) * std::pow(std::max(1e-6, values[i]), p);
    }
    ede = std::pow(std::max(1e-12, pow_sum), 1.0 / p);
  }
  return std::clamp(1.0 - ede / mean, 0.0, 1.0);
}

struct SarlinMetrics {
  double threshold = 0.5;
  double p1 = 0.18;
  double tpr = 0.0;
  double fpr = 0.0;
  double loss_mu = 0.0;
  double baseline_loss = 0.0;
  double usefulness_abs = 0.0;
  double usefulness_rel = 0.0;
  double normalized_regret = 1.0;
};

inline SarlinMetrics evaluate_sarlin_trigger(
    double trigger_threshold,
    double signal_strength,
    double operational_readiness,
    double sarlin_mu,
    double base_event_rate) {
  SarlinMetrics sm;
  sm.threshold = std::clamp(trigger_threshold, 0.02, 0.98);
  sm.p1 = std::clamp(base_event_rate, 0.02, 0.50);
  const double p0 = 1.0 - sm.p1;

  // Calibrated logistic ROC curve governed by Stage-1 criticality SNR (d_prime).
  const double d_prime = 1.2 + 2.4 * std::clamp(signal_strength, 0.0, 1.0) +
                         0.85 * std::clamp(operational_readiness, 0.0, 1.0);
  const double z_cut = (sm.threshold - 0.50) * 4.2;
  const auto sigmoid = [](double z) { return 1.0 / (1.0 + std::exp(-std::clamp(z, -30.0, 30.0))); };
  sm.tpr = sigmoid(0.5 * d_prime - z_cut);
  sm.fpr = sigmoid(-0.5 * d_prime - z_cut);

  sm.loss_mu = sarlin_mu * sm.p1 * (1.0 - sm.tpr) + (1.0 - sarlin_mu) * p0 * sm.fpr;
  sm.baseline_loss = std::min(sarlin_mu * sm.p1, (1.0 - sarlin_mu) * p0);
  sm.usefulness_abs = sm.baseline_loss - sm.loss_mu;
  sm.usefulness_rel = (sm.baseline_loss > 1e-12) ? (sm.usefulness_abs / sm.baseline_loss) : 0.0;
  sm.normalized_regret = (sm.baseline_loss > 1e-12) ? (sm.loss_mu / sm.baseline_loss) : 1.0;
  return sm;
}

struct PortfolioEvalResult {
  std::array<double, 5> objectives = {0.0, 0.0, 0.0, 0.0, 0.0};
  std::vector<double> constraints;   // <= 0 feasible
  std::vector<double> descriptors;   // [blue_green_share, lead_time_tier] in [0, 1]^2
  bool feasible = true;
  double total_violation = 0.0;

  // Decomposed scientific metrics
  double cvar95_exposure = 0.0;
  double wellbeing_equiv_loss_musd = 0.0;
  double socioecon_resilience = 0.0;
  double hydraulic_todini_deficit = 0.0;
  double hydraulic_n_minus_1_loss = 0.0;
  double achieved_min_pressure_m = 0.0;
  double achieved_min_lpcd = 50.0;

  double deluge_tail_loss = 0.0;
  double drought_dayzero_deficit = 0.0;
  double whiplash_imbalance = 0.0;

  double capex_pv_musd = 0.0;
  double opex_pv_musd = 0.0;
  double financing_expected_annual_musd = 0.0;
  double financing_unfunded_annual_musd = 0.0;
  double financing_funded_share = 0.0;
  double disaster_financing_pv_musd = 0.0;
  double total_lifecycle_cost_musd = 0.0;

  double maximin_district_risk = 0.0;
  double atkinson_inequality = 0.0;
  double pro_poor_risk_gap = 0.0;
  std::vector<double> district_residual_risk;
  std::vector<double> district_delivered_lpcd;

  SarlinMetrics sarlin;
  ca::AdaptationTimescaleReport adaptation_report;
  double gray_share = 0.0;
  double blue_green_share = 0.0;
  double operational_share = 0.0;
  double lead_time_tier = 0.0;
  bool epanet_evaluated = false;
  EpanetMetrics epanet_metrics;
};

inline PortfolioEvalResult evaluate_portfolio_core(
    const CityCatchment& city,
    const hv::Real& x_in,
    bool evaluate_live_epanet) {
  hv::Real x(kGenomeDim, 0.0);
  for (std::size_t i = 0; i < kGenomeDim && i < x_in.size(); ++i) {
    x[i] = std::clamp(safe_num(x_in[i]), 0.0, 1.0);
  }

  PortfolioEvalResult res;
  const std::size_t M = city.districts.size();
  const std::size_t K = city.return_periods.size();

  // Extract the 12 hybrid decision genes.
  const double g_drain = x[0];
  const double g_loop = x[1];
  const double g_pump = x[2];
  const double g_wall = x[3];
  const double bg_swale = x[4];
  const double bg_wetland = x[5];
  const double bg_mar = x[6];
  const double op_trigger = x[7];
  const double op_mobile = x[8];
  const double op_tariff = x[9];
  const double fin_layer = x[10];
  const double sol_equity = x[11];

  const double op_proactive = 1.0 - op_trigger;
  const double gray_intensity = 0.28 * g_drain + 0.22 * g_loop + 0.16 * g_pump + 0.34 * g_wall;
  const double bg_intensity = 0.30 * bg_swale + 0.34 * bg_wetland + 0.36 * bg_mar;
  const double op_intensity = 0.35 * op_proactive + 0.40 * op_mobile + 0.25 * op_tariff;
  const double total_phys = gray_intensity + bg_intensity + 1e-9;
  res.gray_share = gray_intensity / total_phys;
  res.blue_green_share = bg_intensity / total_phys;
  res.operational_share = op_intensity;

  // Present-value annuity factor over horizon_years at discount_rate.
  const double annuity = (city.discount_rate > 1e-9)
                             ? ((1.0 - std::pow(1.0 + city.discount_rate, -city.horizon_years)) / city.discount_rate)
                             : city.horizon_years;

  // 1. Discounted 30-year CAPEX + OPEX (calibrated to M USD municipal scale).
  const double capex =
      68.0 * g_drain + 38.0 * g_loop + 18.0 * g_pump + 78.0 * g_wall +
      26.0 * bg_swale + 30.0 * bg_wetland + 28.0 * bg_mar +
      4.0 * op_proactive + 12.0 * op_mobile + 5.0 * op_tariff +
      3.0 * fin_layer + 4.0 * sol_equity;
  const double annual_opex =
      1.60 * g_drain + 0.80 * g_loop + 0.60 * g_pump + 1.80 * g_wall +
      0.50 * bg_swale + 0.45 * bg_wetland + 0.50 * bg_mar +
      0.25 * op_proactive + 0.65 * op_mobile + 0.20 * op_tariff;
  res.capex_pv_musd = capex;
  res.opex_pv_musd = annual_opex * annuity;
  const double direct_budget_pv = res.capex_pv_musd + res.opex_pv_musd;

  // 2. Non-stationary return-period weights via risk_management::criticality::curve_weights.
  std::vector<double> eff_rps(K, 10.0);
  const double rp_compress = 1.0 + 1.5 * city.triggers.class_iii;
  for (std::size_t k = 0; k < K; ++k) {
    eff_rps[k] = std::max(1.5 + 0.25 * static_cast<double>(k), city.return_periods[k] / rp_compress);
    if (k > 0 && eff_rps[k] <= eff_rps[k - 1]) {
      eff_rps[k] = eff_rps[k - 1] + 0.5;
    }
  }
  const std::vector<double> rp_weights = rc::curve_weights(eff_rps, true);

  // 3. Spatial equity targeting across districts.
  double pop_total = 0.0;
  double mean_income = 0.0;
  for (const auto& d : city.districts) {
    pop_total += d.population;
    mean_income += d.population * d.income_per_capita;
  }
  mean_income /= std::max(1.0, pop_total);

  std::vector<double> dist_alloc(M, 1.0);
  double alloc_pop_sum = 0.0;
  for (std::size_t i = 0; i < M; ++i) {
    const double inc_ratio = city.districts[i].income_per_capita / std::max(1.0, mean_income);
    const double asset_w = std::pow(std::max(0.15, inc_ratio), 0.55);
    const double need_w = city.districts[i].baseline_vulnerability *
                          std::pow(1.0 / std::max(0.15, inc_ratio), 0.55);
    dist_alloc[i] = (1.0 - sol_equity) * asset_w + sol_equity * need_w;
    alloc_pop_sum += city.districts[i].population * dist_alloc[i];
  }
  const double alloc_norm = pop_total / std::max(1e-9, alloc_pop_sum);
  for (std::size_t i = 0; i < M; ++i) {
    dist_alloc[i] = std::clamp(dist_alloc[i] * alloc_norm, 0.30, 1.95);
  }

  // 4. Sarlin anticipatory skill (Class II / IV / V criticality-driven activation).
  const double crit_signal =
      0.14 * city.triggers.class_i + 0.28 * city.triggers.class_ii +
      0.14 * city.triggers.class_iii + 0.18 * city.triggers.class_iv +
      0.26 * city.triggers.class_v;
  const double base_event_rate = std::clamp(0.10 + 0.18 * crit_signal, 0.08, 0.35);
  res.sarlin = evaluate_sarlin_trigger(
      op_trigger, crit_signal, op_mobile, city.sarlin_mu, base_event_rate);
  const double ant_flood_eff = res.sarlin.tpr * (0.55 * op_proactive + 0.45 * op_mobile);
  const double ant_drought_eff = res.sarlin.tpr * (0.50 * op_proactive + 0.50 * op_tariff);

  // 5. Evaluate multi-return-period flood exposure, drought deficit, and scenario losses.
  std::vector<double> rp_monetary_loss_musd(K, 0.0);
  std::vector<std::pair<double, double>> scenario_loss_prob;
  scenario_loss_prob.reserve(K + 3);
  scenario_loss_prob.push_back({0.0, rp_weights[0]});

  std::vector<double> dist_flood_tail(M, 0.0);
  std::vector<double> dist_drought_res(M, 0.0);
  res.district_residual_risk.assign(M, 0.0);
  res.district_delivered_lpcd.assign(M, kWhoSurvivalSubsistenceLpcd);

  const double compound_amp = 1.0 + 0.32 * city.triggers.class_v + 0.18 * city.triggers.class_iv;
  const double drought_amp = 1.0 + 0.40 * city.triggers.class_ii + 0.28 * city.triggers.class_v;

  // Tail event exposed fraction for Hallegatte-Walsh wellbeing evaluation.
  std::vector<double> tail_exposed(M, 0.0);

  for (std::size_t k = 0; k < K; ++k) {
    const double rp_frac = static_cast<double>(k) / static_cast<double>(std::max<std::size_t>(1, K - 1));
    // Floodwalls suffer cliff-edge overtopping at extreme tail return periods under Class III/V drift,
    // whereas Blue-Green sponge corridors provide graceful attenuation across all return periods.
    const double wall_overtop_penalty = (rp_frac > 0.65) ? (0.45 * city.triggers.class_iii * (rp_frac - 0.65)) : 0.0;
    const double gray_flood_cap = std::max(0.0, 0.34 * g_drain + 0.38 * g_wall * (1.0 - wall_overtop_penalty));
    const double bg_flood_cap = 0.26 * bg_swale + 0.34 * bg_wetland + 0.28 * bg_mar;
    const double op_flood_cap = 0.22 * ant_flood_eff + 0.10 * op_mobile * city.triggers.class_iv;

    double scen_exposure = 0.0;
    double scen_facility_fail = 0.0;
    double fac_total = 0.0;
    double scen_monetary_musd = 0.0;

    for (std::size_t i = 0; i < M; ++i) {
      const auto& d = city.districts[i];
      const double raw_depth = d.flood_depths_m[k] * (1.0 + 0.22 * city.triggers.class_iii + 0.14 * city.triggers.class_iv);
      const double local_prot = 1.0 - std::exp(-1.55 * dist_alloc[i] * (gray_flood_cap + bg_flood_cap + op_flood_cap));
      const double res_depth = raw_depth * (1.0 - 0.86 * local_prot);
      // Depth-velocity hazard index normalized against 2.5 m catastrophic flow.
      const double hv_hazard = std::clamp(res_depth / 2.4, 0.0, 1.2);
      const double exp_frac = std::clamp(hv_hazard * (0.45 + 0.55 * d.baseline_vulnerability), 0.0, 0.98);
      scen_exposure += (d.population / pop_total) * exp_frac;

      // Critical facility disconnection under flood + grid outage.
      const double lifeline_prot = std::clamp(
          0.35 * g_loop + 0.42 * g_pump + 0.18 * op_mobile + 0.15 * bg_wetland, 0.0, 0.92);
      const double fac_loss = exp_frac * (1.0 - 0.78 * lifeline_prot);
      scen_facility_fail += d.critical_facilities * fac_loss;
      fac_total += d.critical_facilities;

      // Monetary asset damage (M USD) scaled by population, income capital stock, and depth-damage curve.
      const double capital_musd = (d.population * d.income_per_capita / 0.33) * 1e-6;
      const double dmg_ratio = std::clamp(0.14 * std::pow(std::max(0.0, res_depth), 1.35), 0.0, 0.55);
      scen_monetary_musd += capital_musd * dmg_ratio * 0.028;

      if (k == K - 1) {
        dist_flood_tail[i] = exp_frac;
        tail_exposed[i] = std::clamp(exp_frac * 0.75, 0.0, 0.95);
      }
    }
    const double fac_fail_share = scen_facility_fail / std::max(1.0, fac_total);
    const double combined_scen = 0.62 * scen_exposure + 0.38 * fac_fail_share;
    rp_monetary_loss_musd[k] = std::max(0.05, scen_monetary_musd);
    scenario_loss_prob.push_back({combined_scen, rp_weights[k + 1]});
  }

  // 6. Drought Day-Zero storage deficit & WHO 50 L/cap/day subsistence floor audit.
  //    Crucial whiplash physics: impermeable gray drains speed runoff away (+0.14 * g_drain),
  //    while Blue-Green MAR, wetlands, bioswales, storage tanks, and subsistence-first adaptive
  //    conservation directly build drought reserve.
  double min_lpcd = std::numeric_limits<double>::infinity();
  double weighted_drought_deficit = 0.0;
  for (std::size_t i = 0; i < M; ++i) {
    const auto& d = city.districts[i];
    const double drought_relief =
        0.40 * bg_mar + 0.24 * bg_wetland + 0.18 * bg_swale +
        0.16 * g_wall + 0.14 * g_loop + 0.28 * op_tariff + 0.18 * ant_drought_eff;
    const double gray_runoff_drag = 0.14 * g_drain * (1.0 - 0.65 * bg_mar);
    const double net_relief = std::clamp(dist_alloc[i] * drought_relief - gray_runoff_drag, -0.15, 0.90);
    const double res_drought = std::clamp(d.drought_deficit_index * drought_amp * (1.0 - 0.85 * net_relief), 0.02, 1.25);
    dist_drought_res[i] = res_drought;
    weighted_drought_deficit += (d.population / pop_total) * res_drought;

    // Delivered subsistence potable water (L/capita/day) during severe drought.
    const double subsistence_shield = 14.0 * op_tariff + 9.0 * bg_mar + 5.0 * g_loop * g_pump;
    const double lpcd_i = std::max(
        20.0, d.subsistence_baseline_lpcd * (1.0 - 0.36 * std::min(1.0, res_drought)) + subsistence_shield);
    res.district_delivered_lpcd[i] = lpcd_i;
    min_lpcd = std::min(min_lpcd, lpcd_i);
  }
  res.achieved_min_lpcd = std::isfinite(min_lpcd) ? min_lpcd : 50.0;
  res.drought_dayzero_deficit = weighted_drought_deficit;

  // Add Class I impulsive shock & Class V compound whiplash scenarios into the tail CVaR95 distribution.
  const double class_i_loss =
      city.triggers.class_i *
      std::clamp(0.75 - 0.34 * g_loop - 0.30 * g_pump - 0.16 * op_mobile - 0.10 * g_wall, 0.05, 0.90);
  const double deluge_tail = [&]() {
    double s = 0.0;
    for (std::size_t i = 0; i < M; ++i) s += (city.districts[i].population / pop_total) * dist_flood_tail[i];
    return s * compound_amp;
  }();
  res.deluge_tail_loss = deluge_tail;
  const double compound_v_loss =
      city.triggers.class_v *
      (0.50 * deluge_tail + 0.30 * weighted_drought_deficit + 0.20 * class_i_loss) *
      (1.0 - 0.22 * (g_loop * g_pump) - 0.18 * (bg_mar * op_mobile));
  scenario_loss_prob.push_back({class_i_loss, 0.015 * (0.5 + city.triggers.class_i)});
  scenario_loss_prob.push_back({compound_v_loss, 0.020 * (0.4 + city.triggers.class_v)});

  res.cvar95_exposure = compute_discrete_cvar(scenario_loss_prob, 0.95);

  // 7. Hallegatte-Walsh consumption-equivalent wellbeing loss via risk_management::wellbeing.
  //    Executes exact Gauss-Kronrod utility integration over all districts while applying
  //    solidarity post-disaster buffer absorption cleanly to preserve sub-millisecond inner-loop speed.
  {
    std::vector<rw::Household> households;
    households.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
      const auto& d = city.districts[i];
      rw::Household h;
      h.id = d.id;
      h.group = (d.income_per_capita < mean_income) ? "low_income" : "high_income";
      h.weight = d.population;
      h.income = d.income_per_capita;
      h.transfers = 0.12 * d.income_per_capita;
      h.savings = 0.0;
      h.private_share = 0.70;
      h.vulnerability = std::clamp(0.20 + 0.50 * d.baseline_vulnerability * (1.0 - 0.30 * bg_intensity), 0.05, 0.85);
      h.warned = (res.sarlin.tpr * (0.5 * op_proactive + 0.5 * op_mobile) >= 0.28);
      households.push_back(std::move(h));
    }
    rw::Readings readings;
    readings.eta = 1.5;
    readings.rho = std::max(0.01, city.discount_rate);
    readings.productivity = 0.33;
    readings.rebuild_years = std::max(1.5, 4.0 - 1.5 * fin_layer);
    readings.horizon = 10.0;
    readings.early_warning = 0.22;
    readings.floor = 0.0;
    readings.hard_minimum = 0.05;
    readings.slowest_rebuild_years = 20.0;

    const auto cal = rw::calibrate(households, readings);
    rw::Event tail_ev;
    tail_ev.return_period = city.return_periods.back();
    tail_ev.exposed = tail_exposed;
    rw::Support sup;
    sup.share = 0.0;
    sup.exclusion = 0.0;
    sup.inclusion = 0.0;
    const auto wb = rw::outcome(households, cal, readings, tail_ev, sup);
    const double solidarity_shield = std::clamp(1.0 - 0.32 * fin_layer * (0.35 + 0.65 * sol_equity), 0.55, 1.0);
    res.wellbeing_equiv_loss_musd = safe_num(wb.equivalent * solidarity_shield * 1e-6, 0.0);
    res.socioecon_resilience = safe_num(wb.resilience / solidarity_shield, 0.0);
  }

  // 8. EPANET Hydraulic Deficit (live civil_engineering::water when inp_text supplied,
  //    or physically calibrated hydraulic model when no .inp is supplied).
  if (city.has_epanet && evaluate_live_epanet) {
    const std::string frac_pipe = city.epanet_fracture_pipe.empty()
                                      ? find_most_critical_pipe(city.epanet_net, city.min_hydraulic_head_m)
                                      : city.epanet_fracture_pipe;
    const auto upgraded = apply_portfolio_to_epanet(city.epanet_net, x, frac_pipe, city.triggers.class_ii > 0.6);
    cw::Options opt;
    opt.pressure_driven = true;
    opt.minimum_pressure = 0.0;
    opt.required_pressure = city.min_hydraulic_head_m;
    res.epanet_metrics = measure_epanet_state(upgraded, opt, true, false);
    res.epanet_evaluated = true;
    res.hydraulic_todini_deficit = std::clamp(1.0 - res.epanet_metrics.todini_resilience, 0.0, 1.5);
    res.hydraulic_n_minus_1_loss = std::clamp(1.0 - res.epanet_metrics.n_minus_1_min_delivered, 0.0, 1.0);
    res.achieved_min_pressure_m = res.epanet_metrics.min_pressure_m;
  } else {
    const double todini_ir = std::clamp(
        0.24 + 0.34 * g_loop + 0.22 * g_pump + 0.14 * g_wall + 0.12 * bg_mar -
        0.14 * city.triggers.class_i - 0.12 * city.triggers.class_ii,
        0.05, 0.96);
    const double n1_deliv = std::clamp(
        0.42 + 0.36 * g_loop + 0.18 * g_pump + 0.10 * g_wall + 0.08 * op_mobile -
        0.16 * city.triggers.class_i,
        0.15, 0.99);
    res.hydraulic_todini_deficit = 1.0 - todini_ir;
    res.hydraulic_n_minus_1_loss = 1.0 - n1_deliv;
    res.achieved_min_pressure_m = 10.5 + 9.0 * g_loop + 6.5 * g_pump + 6.0 * g_wall + 4.5 * bg_mar;
  }

  // Objective J1: Tail Flood/Drought Exposure & Lifeline Failure (CVaR95) + Wellbeing + Hydraulic Deficit.
  const double wellbeing_norm = std::clamp(res.wellbeing_equiv_loss_musd / std::max(10.0, city.budget_ceiling_musd), 0.0, 1.5);
  const double j1 = 0.52 * res.cvar95_exposure +
                    0.18 * wellbeing_norm +
                    0.16 * res.hydraulic_todini_deficit +
                    0.14 * res.hydraulic_n_minus_1_loss;

  // Objective J2: Hydroclimatic Whiplash Dual-Regime Imbalance (minimax + asymmetry).
  res.whiplash_imbalance = std::max(res.deluge_tail_loss, res.drought_dayzero_deficit) +
                           0.35 * std::fabs(res.deluge_tail_loss - res.drought_dayzero_deficit);
  const double j2 = res.whiplash_imbalance;

  // Objective J3: Lifecycle Cost & Layered Financing Gap via risk_management::financing::cost.
  {
    const double cat_years = std::max(500.0, city.return_periods.back());
    const std::size_t n_events = 100;
    std::vector<double> event_losses;
    event_losses.reserve(n_events);
    for (std::size_t rank = 1; rank <= n_events; ++rank) {
      const double t_rank = cat_years / static_cast<double>(rank);
      double loss_t = rp_monetary_loss_musd.front();
      if (t_rank >= city.return_periods.back()) {
        loss_t = rp_monetary_loss_musd.back();
      } else if (t_rank <= city.return_periods.front()) {
        loss_t = rp_monetary_loss_musd.front() * (t_rank / city.return_periods.front());
      } else {
        for (std::size_t k = 0; k + 1 < K; ++k) {
          if (t_rank >= city.return_periods[k] && t_rank <= city.return_periods[k + 1]) {
            const double w = (std::log(t_rank) - std::log(city.return_periods[k])) /
                             std::max(1e-9, std::log(city.return_periods[k + 1]) - std::log(city.return_periods[k]));
            loss_t = rp_monetary_loss_musd[k] + w * (rp_monetary_loss_musd[k + 1] - rp_monetary_loss_musd[k]);
            break;
          }
        }
      }
      // Include drought emergency supply expenditure proportional to residual drought deficit.
      const double drought_extra = 22.0 * res.drought_dayzero_deficit * (1.0 / std::sqrt(static_cast<double>(rank)));
      event_losses.push_back(std::max(0.01, loss_t + drought_extra));
    }

    const double max_loss = std::max(10.0, event_losses.front());
    rf::Strategy strat;
    strat.name = "LayeredWaterSolidarityFinancing";
    if (fin_layer > 0.02) {
      const double l1 = std::max(0.5, 0.22 * fin_layer * max_loss);
      const double l2 = std::max(0.5, 0.30 * fin_layer * max_loss);
      const double l3 = std::max(0.5, 0.38 * fin_layer * max_loss);
      strat.instruments.push_back({"SolidarityReserve", rf::Kind::reserve, 0.0, l1, 0.0, 0.020, 0.0, 1.0});
      strat.instruments.push_back({"ContingentCredit", rf::Kind::contingent_credit, l1, l2, 0.0, 0.012, 0.0, 1.06});
      strat.instruments.push_back({"ParametricTrigger", rf::Kind::insurance, l1 + l2, l3, 0.0, 0.0, 1.22, 0.0});
    }
    strat.unfunded = {
        {0.18 * max_loss, 1.38},
        {0.45 * max_loss, 1.92},
        {rf::unbounded, 2.75}
    };

    const auto fc = rf::cost(strat, event_losses, cat_years);
    res.financing_expected_annual_musd = safe_num(fc.expected);
    res.financing_unfunded_annual_musd = safe_num(fc.expected_unfunded);
    res.financing_funded_share = std::clamp(safe_num(fc.funded_share), 0.0, 1.0);
    res.disaster_financing_pv_musd = res.financing_expected_annual_musd * annuity;
  }
  res.total_lifecycle_cost_musd = direct_budget_pv + res.disaster_financing_pv_musd;
  const double j3 = res.total_lifecycle_cost_musd / std::max(1.0, city.budget_ceiling_musd);

  // Objective J4: Spatial Equity & Rawlsian Maximin Deprivation + Atkinson A(epsilon).
  std::vector<double> safety_vals(M, 0.5);
  std::vector<double> pop_weights(M, 1.0);
  double max_risk = 0.0;
  double low_risk_sum = 0.0, low_pop = 0.0;
  double high_risk_sum = 0.0, high_pop = 0.0;
  for (std::size_t i = 0; i < M; ++i) {
    const double r_i = std::clamp(
        0.52 * dist_flood_tail[i] + 0.36 * dist_drought_res[i] +
        0.12 * city.districts[i].baseline_vulnerability * res.hydraulic_n_minus_1_loss,
        0.01, 1.20);
    res.district_residual_risk[i] = r_i;
    max_risk = std::max(max_risk, r_i);
    safety_vals[i] = std::max(0.04, 1.0 - 0.78 * std::min(1.15, r_i));
    pop_weights[i] = city.districts[i].population;
    if (city.districts[i].income_per_capita < mean_income) {
      low_risk_sum += city.districts[i].population * r_i;
      low_pop += city.districts[i].population;
    } else {
      high_risk_sum += city.districts[i].population * r_i;
      high_pop += city.districts[i].population;
    }
  }
  res.maximin_district_risk = max_risk;
  res.atkinson_inequality = compute_atkinson_index(safety_vals, pop_weights, city.atkinson_epsilon);
  const double mean_low = (low_pop > 0.0) ? (low_risk_sum / low_pop) : max_risk;
  const double mean_high = (high_pop > 0.0) ? (high_risk_sum / high_pop) : 0.0;
  res.pro_poor_risk_gap = std::max(0.0, mean_low - mean_high);
  const double j4 = 0.55 * res.maximin_district_risk +
                    0.35 * res.atkinson_inequality +
                    0.10 * res.pro_poor_risk_gap;

  // Objective J5: Anticipatory Trigger Regret (Sarlin L(mu)) + climate::adaptation Lag Penalty.
  // Portfolio-weighted installation lead time: heavy gray megaprojects are slow (6-9 yr),
  // Blue-Green sponge corridors are modular (3-4 yr), and anticipatory operational staging is rapid.
  const double active_weight =
      g_drain + g_loop + g_pump + g_wall + bg_swale + bg_wetland + bg_mar + op_mobile + 0.25;
  const double weighted_build_yr =
      (8.2 * g_drain + 5.4 * g_loop + 2.4 * g_pump + 9.2 * g_wall +
       2.8 * bg_swale + 3.8 * bg_wetland + 3.4 * bg_mar + 0.6 * op_mobile + 0.8) / active_weight;
  const double tau_rec = std::max(0.4, 2.8 - 1.9 * res.sarlin.tpr * (0.5 * op_proactive + 0.5 * op_mobile));
  const double tau_gov = std::max(0.8, 3.6 + 2.2 * (0.5 * g_drain + 0.5 * g_wall) - 1.4 * fin_layer);

  ca::AdaptationTimescaleParams ap;
  ap.phase_transition_distance = 1.5;
  ap.hazard_rate = ap.phase_transition_distance / std::max(0.5, city.tau_tip_years);
  ap.tau_recognition = tau_rec;
  ap.tau_governance = tau_gov;
  ap.tau_build = weighted_build_yr;
  ap.r_safe = 0.75;
  res.adaptation_report = ca::evaluate_adaptation_timescales(ap);

  const double r_adapt = res.adaptation_report.ok ? res.adaptation_report.adaptation_lag_ratio : 2.0;
  const double lag_penalty =
      0.22 * r_adapt +
      0.55 * std::max(0.0, r_adapt - 0.75) +
      1.35 * std::pow(std::max(0.0, r_adapt - 1.0), 2.0);
  const double j5 = 0.52 * res.sarlin.normalized_regret + 0.48 * lag_penalty;

  res.objectives = {
      safe_num(j1, 10.0),
      safe_num(j2, 10.0),
      safe_num(j3, 10.0),
      safe_num(j4, 10.0),
      safe_num(j5, 10.0)
  };

  // Hard constraints g_j(x) <= 0 for heuresis::search::Evaluation.
  const double g_budget = (direct_budget_pv - city.budget_ceiling_musd) / std::max(1.0, city.budget_ceiling_musd);
  const double g_head = (city.min_hydraulic_head_m - res.achieved_min_pressure_m) /
                        std::max(1.0, city.min_hydraulic_head_m);
  const double g_subsist = (city.min_liters_per_capita_day - res.achieved_min_lpcd) /
                           std::max(1.0, city.min_liters_per_capita_day);
  const double g_tau = r_adapt - city.max_allowed_r_adapt;
  res.constraints = {g_budget, g_head, g_subsist, g_tau};

  double viol = 0.0;
  for (double g : res.constraints) {
    if (g > 0.0) viol += g;
  }
  res.total_violation = viol;
  res.feasible = (viol <= 1e-12);

  // 2D Quality-Diversity behavioral descriptors in [0, 1]^2:
  //   d[0] = Blue-Green vs Gray mix (0 = pure gray, 1 = pure sponge)
  //   d[1] = Adaptation lead-time tier (0 = rapid modular/operational, 1 = slow heavy build-out)
  res.lead_time_tier = std::clamp((res.adaptation_report.tau_adapt - 2.0) / 13.0, 0.0, 1.0);
  res.descriptors = {std::clamp(res.blue_green_share, 0.0, 1.0), res.lead_time_tier};

  return res;
}

inline const char* resilience_regime_name(ca::ResilienceRegime r) noexcept {
  switch (r) {
    case ca::ResilienceRegime::ProactiveBuffer: return "ProactiveBuffer";
    case ca::ResilienceRegime::MarginalTracking: return "MarginalTracking";
    case ca::ResilienceRegime::AdaptationLagLockIn: return "AdaptationLagLockIn";
    case ca::ResilienceRegime::IrreversibleRunawayGap: return "IrreversibleRunawayGap";
  }
  return "Unknown";
}

inline Json eval_result_to_json(const PortfolioEvalResult& ev, const hv::Real& x) {
  Json out = Json::object({
      {"objectives", Json::object({
          {"J1_tail_cvar95_lifeline", json_num(ev.objectives[0])},
          {"J2_whiplash_imbalance", json_num(ev.objectives[1])},
          {"J3_lifecycle_financing_cost", json_num(ev.objectives[2])},
          {"J4_spatial_equity_deprivation", json_num(ev.objectives[3])},
          {"J5_anticipatory_regret_lag", json_num(ev.objectives[4])}
      })},
      {"objective_vector", json_vec(std::vector<double>(ev.objectives.begin(), ev.objectives.end()))},
      {"feasible", Json(ev.feasible)},
      {"total_constraint_violation", json_num(ev.total_violation)},
      {"constraints", Json::object({
          {"budget_ceiling_margin", json_num(ev.constraints[0])},
          {"hydraulic_head_margin", json_num(ev.constraints[1])},
          {"subsistence_water_floor_margin", json_num(ev.constraints[2])},
          {"adaptation_lag_margin", json_num(ev.constraints[3])}
      })},
      {"descriptors", Json::object({
          {"blue_green_share", json_num(ev.blue_green_share)},
          {"gray_share", json_num(ev.gray_share)},
          {"operational_readiness", json_num(ev.operational_share)},
          {"lead_time_tier", json_num(ev.lead_time_tier)}
      })},
      {"metrics", Json::object({
          {"cvar95_exposure", json_num(ev.cvar95_exposure)},
          {"wellbeing_equiv_loss_musd", json_num(ev.wellbeing_equiv_loss_musd)},
          {"socioeconomic_resilience", json_num(ev.socioecon_resilience)},
          {"hydraulic_todini_deficit", json_num(ev.hydraulic_todini_deficit)},
          {"hydraulic_n_minus_1_loss", json_num(ev.hydraulic_n_minus_1_loss)},
          {"achieved_min_pressure_m", json_num(ev.achieved_min_pressure_m)},
          {"achieved_min_subsistence_lpcd", json_num(ev.achieved_min_lpcd)},
          {"deluge_tail_loss", json_num(ev.deluge_tail_loss)},
          {"drought_dayzero_deficit", json_num(ev.drought_dayzero_deficit)},
          {"whiplash_imbalance", json_num(ev.whiplash_imbalance)},
          {"capex_pv_musd", json_num(ev.capex_pv_musd)},
          {"opex_pv_musd", json_num(ev.opex_pv_musd)},
          {"financing_expected_annual_musd", json_num(ev.financing_expected_annual_musd)},
          {"financing_unfunded_annual_musd", json_num(ev.financing_unfunded_annual_musd)},
          {"financing_funded_share", json_num(ev.financing_funded_share)},
          {"disaster_financing_pv_musd", json_num(ev.disaster_financing_pv_musd)},
          {"total_lifecycle_cost_musd", json_num(ev.total_lifecycle_cost_musd)},
          {"maximin_district_risk", json_num(ev.maximin_district_risk)},
          {"atkinson_inequality", json_num(ev.atkinson_inequality)},
          {"pro_poor_risk_gap", json_num(ev.pro_poor_risk_gap)},
          {"district_residual_risk", json_vec(ev.district_residual_risk)},
          {"district_delivered_lpcd", json_vec(ev.district_delivered_lpcd)},
          {"sarlin_tpr", json_num(ev.sarlin.tpr)},
          {"sarlin_fpr", json_num(ev.sarlin.fpr)},
          {"sarlin_loss_mu", json_num(ev.sarlin.loss_mu)},
          {"sarlin_usefulness_rel", json_num(ev.sarlin.usefulness_rel)},
          {"tau_install_years", json_num(ev.adaptation_report.tau_adapt)},
          {"tau_tip_years", json_num(ev.adaptation_report.tau_phase)},
          {"adaptation_lag_ratio", json_num(ev.adaptation_report.adaptation_lag_ratio)},
          {"resilience_regime", Json(resilience_regime_name(ev.adaptation_report.regime))},
          {"tau_install_exceeds_tau_tip", Json(ev.adaptation_report.adaptation_lag_ratio > 1.0)}
      })},
      {"portfolio", portfolio_to_json(x)},
      {"genome_vector", json_vec(x)}
  });
  if (ev.epanet_evaluated) {
    out.set("epanet_hydraulics", epanet_metrics_json(ev.epanet_metrics));
  }
  return out;
}

// ============================================================================
// 5. Comparator Baselines & Evolutionary Solvers (heuresis::multiobjective/diversity)
// ============================================================================

inline hv::Real baseline_genome(const std::string& name) {
  if (name == "static_idf_gray_greedy") {
    // Heavy single-hazard gray drains and floodwalls, negligible Blue-Green sponge,
    // passive non-anticipatory threshold, minimal layered transfer, property-biased allocation.
    return {0.85, 0.35, 0.25, 0.85, 0.05, 0.05, 0.05, 0.92, 0.15, 0.10, 0.10, 0.10};
  }
  if (name == "reactive_post_event") {
    // Minimal upfront protection, purely reactive post-onset response, minimal risk transfer.
    return {0.10, 0.12, 0.12, 0.10, 0.08, 0.08, 0.08, 0.96, 0.32, 0.10, 0.05, 0.20};
  }
  // uniform_proportional
  return {0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50};
}

struct FrontEntry {
  hv::Real genome;
  PortfolioEvalResult eval;
};

struct SolverRunSummary {
  std::string name;
  std::size_t evaluations = 0;
  std::vector<FrontEntry> pareto_front;
  std::vector<hm::Point> front_points;
  double hypervolume_5d = 0.0;
  bool hv_exact_full_front = true;
  double igd = 0.0;
  double igd_plus = 0.0;
  double additive_epsilon = 0.0;
  double spread_proxy = 0.0;
  std::size_t knee_index = 0;
  bool has_map_elites = false;
  double map_elites_coverage = 0.0;
  double map_elites_qd_score = 0.0;
  std::size_t map_elites_filled = 0;
  std::size_t map_elites_cells = 0;
  std::vector<std::pair<std::size_t, FrontEntry>> map_elites_elites;
};

inline double compromise_scalar(const PortfolioEvalResult& ev) {
  return 0.26 * ev.objectives[0] + 0.22 * ev.objectives[1] + 0.16 * ev.objectives[2] +
         0.20 * ev.objectives[3] + 0.16 * ev.objectives[4];
}

inline std::vector<FrontEntry> extract_nondominated_front(const std::vector<FrontEntry>& pool) {
  if (pool.empty()) return {};
  std::vector<hs::Evaluation> evals;
  evals.reserve(pool.size());
  for (const auto& item : pool) {
    evals.push_back(hs::evaluation(
        std::vector<double>(item.eval.objectives.begin(), item.eval.objectives.end()),
        item.eval.constraints,
        item.eval.descriptors));
  }
  const auto fronts = hm::non_dominated_sort(evals);
  std::vector<FrontEntry> out;
  if (fronts.fronts.empty()) return out;
  for (std::size_t idx : fronts.fronts[0]) {
    // Deduplicate near-identical objective points.
    bool dup = false;
    for (const auto& kept : out) {
      double d2 = 0.0;
      for (std::size_t k = 0; k < 5; ++k) {
        const double diff = kept.eval.objectives[k] - pool[idx].eval.objectives[k];
        d2 += diff * diff;
      }
      if (d2 < 1e-12) {
        dup = true;
        break;
      }
    }
    if (!dup) out.push_back(pool[idx]);
  }
  return out;
}

inline std::size_t find_knee_index(const std::vector<FrontEntry>& front) {
  if (front.empty()) return 0;
  std::array<double, 5> lo, hi;
  lo.fill(std::numeric_limits<double>::infinity());
  hi.fill(-std::numeric_limits<double>::infinity());
  for (const auto& f : front) {
    for (std::size_t k = 0; k < 5; ++k) {
      lo[k] = std::min(lo[k], f.eval.objectives[k]);
      hi[k] = std::max(hi[k], f.eval.objectives[k]);
    }
  }
  std::size_t best_i = 0;
  double best_dist = std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < front.size(); ++i) {
    double d2 = 0.0;
    for (std::size_t k = 0; k < 5; ++k) {
      const double span = std::max(1e-6, hi[k] - lo[k]);
      const double z = (front[i].eval.objectives[k] - lo[k]) / span;
      d2 += z * z;
    }
    if (d2 < best_dist) {
      best_dist = d2;
      best_i = i;
    }
  }
  return best_i;
}

inline double compute_5d_spread_proxy(const std::vector<hm::Point>& pts) {
  if (pts.size() < 2) return 0.0;
  double sum_nn = 0.0;
  std::vector<double> nn(pts.size(), 0.0);
  for (std::size_t i = 0; i < pts.size(); ++i) {
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t j = 0; j < pts.size(); ++j) {
      if (i == j) continue;
      double d2 = 0.0;
      for (std::size_t k = 0; k < pts[i].size(); ++k) {
        const double diff = pts[i][k] - pts[j][k];
        d2 += diff * diff;
      }
      best = std::min(best, std::sqrt(d2));
    }
    nn[i] = std::isfinite(best) ? best : 0.0;
    sum_nn += nn[i];
  }
  const double mean_nn = sum_nn / static_cast<double>(pts.size());
  if (!(mean_nn > 1e-12)) return 0.0;
  double var = 0.0;
  for (double d : nn) var += (d - mean_nn) * (d - mean_nn);
  return std::sqrt(var / static_cast<double>(pts.size())) / mean_nn;
}

inline std::vector<hm::Point> cap_points_for_hv(const std::vector<hm::Point>& pts, std::size_t cap, bool& exact) {
  if (pts.size() <= cap) {
    exact = true;
    return pts;
  }
  exact = false;
  std::vector<std::size_t> all_idx(pts.size());
  std::iota(all_idx.begin(), all_idx.end(), std::size_t{0});
  const auto cd = hm::crowding_distance(pts, all_idx);
  std::vector<std::size_t> order(pts.size());
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return cd[a] > cd[b];
  });
  order.resize(cap);
  std::vector<hm::Point> out;
  out.reserve(cap);
  for (std::size_t i : order) out.push_back(pts[i]);
  return out;
}

inline SolverRunSummary run_nsga3_solver(
    const CityCatchment& city,
    std::size_t pop_size,
    std::size_t generations,
    std::size_t p_divisions,
    std::uint64_t seed) {
  SolverRunSummary sum;
  sum.name = "nsga3";
  const auto box = hv::Box::cube(kGenomeDim, 0.0, 1.0);
  auto kernels = hm::real_kernels(box, 25.0, 20.0, 0.90, -1.0);
  auto refs = hm::das_dennis(5, p_divisions);
  const std::size_t mu = std::max<std::size_t>(4, pop_size);
  hm::Nsga3<hv::Real> algo(std::move(kernels), std::move(refs), mu, hs::Draws(seed, 0));

  std::vector<FrontEntry> archive;
  archive.reserve(mu * (generations + 1));

  for (std::size_t g = 0; g < generations; ++g) {
    const auto candidates = algo.ask(hs::unlimited);
    std::vector<hs::Told> told;
    told.reserve(candidates.size());
    for (const auto& c : candidates) {
      const auto ev = evaluate_portfolio_core(city, c.genotype, false);
      ++sum.evaluations;
      told.push_back({c.ticket, hs::evaluation(
          std::vector<double>(ev.objectives.begin(), ev.objectives.end()),
          ev.constraints,
          ev.descriptors)});
      if (ev.feasible) archive.push_back({c.genotype, ev});
    }
    algo.tell(told);
  }

  if (archive.empty()) {
    for (const auto& ind : algo.population()) {
      archive.push_back({ind.genotype, evaluate_portfolio_core(city, ind.genotype, false)});
    }
  }
  sum.pareto_front = extract_nondominated_front(archive);
  for (const auto& f : sum.pareto_front) {
    sum.front_points.emplace_back(f.eval.objectives.begin(), f.eval.objectives.end());
  }
  sum.knee_index = find_knee_index(sum.pareto_front);
  return sum;
}

inline SolverRunSummary run_moead_solver(
    const CityCatchment& city,
    std::size_t generations,
    std::size_t p_divisions,
    hm::Scalarisation scalarisation,
    std::uint64_t seed) {
  SolverRunSummary sum;
  sum.name = "moead";
  const auto box = hv::Box::cube(kGenomeDim, 0.0, 1.0);
  auto kernels = hm::real_kernels(box, 20.0, 20.0, 0.90, -1.0);
  auto weights = hm::das_dennis(5, p_divisions);
  hm::Moead<hv::Real>::Options opt;
  opt.neighbours = std::min<std::size_t>(12, weights.size());
  opt.replacements = 3;
  opt.scalarisation = scalarisation;
  hm::Moead<hv::Real> algo(std::move(kernels), std::move(weights), opt, hs::Draws(seed, 1));

  std::vector<FrontEntry> archive;
  for (std::size_t g = 0; g < generations; ++g) {
    const auto candidates = algo.ask(hs::unlimited);
    std::vector<hs::Told> told;
    told.reserve(candidates.size());
    for (const auto& c : candidates) {
      const auto ev = evaluate_portfolio_core(city, c.genotype, false);
      ++sum.evaluations;
      told.push_back({c.ticket, hs::evaluation(
          std::vector<double>(ev.objectives.begin(), ev.objectives.end()),
          ev.constraints,
          ev.descriptors)});
      if (ev.feasible) archive.push_back({c.genotype, ev});
    }
    algo.tell(told);
  }

  if (archive.empty()) {
    for (const auto& ind : algo.solutions()) {
      archive.push_back({ind.genotype, evaluate_portfolio_core(city, ind.genotype, false)});
    }
  }
  sum.pareto_front = extract_nondominated_front(archive);
  for (const auto& f : sum.pareto_front) {
    sum.front_points.emplace_back(f.eval.objectives.begin(), f.eval.objectives.end());
  }
  sum.knee_index = find_knee_index(sum.pareto_front);
  return sum;
}

inline SolverRunSummary run_nsga2_map_elites_solver(
    const CityCatchment& city,
    std::size_t pop_size,
    std::size_t generations,
    std::size_t grid_bg_bins,
    std::size_t grid_lead_bins,
    std::uint64_t seed) {
  SolverRunSummary sum;
  sum.name = "nsga2_map_elites";
  const auto box = hv::Box::cube(kGenomeDim, 0.0, 1.0);
  const std::size_t mu = std::max<std::size_t>(4, pop_size);

  // Split evaluation budget between NSGA-II (65%) and MAP-Elites QD illumination (35%),
  // injecting MAP-Elites elites into NSGA-II and offering all NSGA-II evaluations to MAP-Elites.
  const std::size_t nsga2_gens = std::max<std::size_t>(4, (generations * 2) / 3);
  const std::size_t me_budget = std::max<std::size_t>(mu * 2, mu * (generations - nsga2_gens));

  auto nsga2_kernels = hm::real_kernels(box, 20.0, 20.0, 0.90, -1.0);
  hm::Nsga2<hv::Real> nsga2(std::move(nsga2_kernels), mu, hs::Draws(seed, 2));

  hd::Kernels<hv::Real> me_kernels;
  me_kernels.initialise = [box](calx::random::Stream& s) {
    return hv::uniform_point(box, s);
  };
  me_kernels.mutate = [box](const hv::Real& x, calx::random::Stream& s) {
    return hv::polynomial_mutation(x, box, 20.0, s, -1.0);
  };
  me_kernels.vary = [box](const hv::Real& a, const hv::Real& b, calx::random::Stream& s) {
    hv::Real child = hv::iso_line(a, b, 0.04, 0.25, s);
    hv::repair(child, box, hv::Repair::clip, s);
    return child;
  };
  hd::Grid grid({0.0, 0.0}, {1.0, 1.0}, {std::max<std::size_t>(2, grid_bg_bins), std::max<std::size_t>(2, grid_lead_bins)});
  hd::MapElites<hv::Real, hd::Grid>::Options me_opt;
  me_opt.initial = std::min<std::size_t>(mu, me_budget / 2);
  me_opt.variation_probability = 0.65;
  me_opt.breadth = std::max<std::size_t>(4, mu / 4);
  hd::MapElites<hv::Real, hd::Grid> map_elites(std::move(me_kernels), std::move(grid), me_opt, hs::Draws(seed + 17, 3));

  std::vector<FrontEntry> archive;
  archive.reserve(mu * generations);
  std::uint64_t inj_serial = 1000000ULL;

  // Phase 1: MAP-Elites QD illumination over (Blue-Green Share x Lead-Time Tier).
  std::size_t me_done = 0;
  while (me_done < me_budget) {
    const std::size_t batch_lim = std::min<std::size_t>(me_opt.breadth, me_budget - me_done);
    const auto cands = map_elites.ask(std::max<std::size_t>(batch_lim, me_opt.initial));
    if (cands.empty()) break;
    std::vector<hs::Told> told;
    told.reserve(cands.size());
    for (const auto& c : cands) {
      const auto ev = evaluate_portfolio_core(city, c.genotype, false);
      ++sum.evaluations;
      ++me_done;
      const double q = compromise_scalar(ev);
      told.push_back({c.ticket, hs::evaluation({q}, ev.constraints, ev.descriptors)});
      if (ev.feasible) archive.push_back({c.genotype, ev});
    }
    map_elites.tell(told);
  }

  // Phase 2: NSGA-II 5-objective evolution, seeded via inject() with MAP-Elites archive elites
  // and feeding every feasible offspring back into MAP-Elites archive!
  std::vector<hs::Individual<hv::Real>> me_migrants;
  for (std::size_t cell : map_elites.archive().filled()) {
    const auto& el = *map_elites.archive().elite(cell);
    const auto ev = evaluate_portfolio_core(city, el.genotype, false);
    me_migrants.push_back({
        hs::make_ticket(9, inj_serial++),
        el.genotype,
        hs::evaluation(std::vector<double>(ev.objectives.begin(), ev.objectives.end()), ev.constraints, ev.descriptors),
        el.origin
    });
  }
  if (!me_migrants.empty()) {
    nsga2.inject(me_migrants);
  }

  for (std::size_t g = 0; g < nsga2_gens; ++g) {
    const auto cands = nsga2.ask(hs::unlimited);
    std::vector<hs::Told> told;
    told.reserve(cands.size());
    std::vector<hs::Individual<hv::Real>> to_me;
    to_me.reserve(cands.size());
    for (const auto& c : cands) {
      const auto ev = evaluate_portfolio_core(city, c.genotype, false);
      ++sum.evaluations;
      told.push_back({c.ticket, hs::evaluation(
          std::vector<double>(ev.objectives.begin(), ev.objectives.end()),
          ev.constraints,
          ev.descriptors)});
      to_me.push_back({
          hs::make_ticket(10, inj_serial++),
          c.genotype,
          hs::evaluation({compromise_scalar(ev)}, ev.constraints, ev.descriptors),
          c.origin
      });
      if (ev.feasible) archive.push_back({c.genotype, ev});
    }
    nsga2.tell(told);
    map_elites.inject(to_me);
  }

  if (archive.empty()) {
    for (const auto& ind : nsga2.population()) {
      archive.push_back({ind.genotype, evaluate_portfolio_core(city, ind.genotype, false)});
    }
  }
  sum.pareto_front = extract_nondominated_front(archive);
  for (const auto& f : sum.pareto_front) {
    sum.front_points.emplace_back(f.eval.objectives.begin(), f.eval.objectives.end());
  }
  sum.knee_index = find_knee_index(sum.pareto_front);

  sum.has_map_elites = true;
  sum.map_elites_cells = map_elites.archive().cells();
  sum.map_elites_filled = map_elites.archive().size();
  sum.map_elites_coverage = map_elites.archive().coverage();
  sum.map_elites_qd_score = map_elites.archive().qd_score(3.0);
  for (std::size_t cell : map_elites.archive().filled()) {
    const auto& el = *map_elites.archive().elite(cell);
    sum.map_elites_elites.push_back({cell, {el.genotype, evaluate_portfolio_core(city, el.genotype, false)}});
  }
  return sum;
}

inline SolverRunSummary run_baseline_comparator(
    const CityCatchment& city,
    const std::string& name) {
  SolverRunSummary sum;
  sum.name = name;
  const hv::Real g = baseline_genome(name);
  const auto ev = evaluate_portfolio_core(city, g, false);
  sum.evaluations = 1;
  sum.pareto_front.push_back({g, ev});
  sum.front_points.emplace_back(ev.objectives.begin(), ev.objectives.end());
  sum.knee_index = 0;
  return sum;
}

inline Json solver_summary_json(
    const SolverRunSummary& s,
    const std::vector<FrontEntry>& static_gray_ref,
    const std::vector<FrontEntry>& reactive_ref,
    const std::vector<FrontEntry>& uniform_ref,
    std::size_t max_front_export) {
  Json front_arr = Json::array();
  const std::size_t export_n = std::min(max_front_export, s.pareto_front.size());
  for (std::size_t i = 0; i < export_n; ++i) {
    front_arr.push(eval_result_to_json(s.pareto_front[i].eval, s.pareto_front[i].genome));
  }

  auto front_dominates_ref = [&](const std::vector<FrontEntry>& ref) -> bool {
    if (ref.empty()) return false;
    const auto& ref_obj = ref.front().eval.objectives;
    const hm::Point ref_pt(ref_obj.begin(), ref_obj.end());
    for (const auto& f : s.pareto_front) {
      if (!f.eval.feasible) continue;
      const hm::Point p(f.eval.objectives.begin(), f.eval.objectives.end());
      if (hm::dominates(p, ref_pt)) return true;
    }
    return false;
  };
  const bool dominates_static_gray = front_dominates_ref(static_gray_ref);
  const bool dominates_reactive = front_dominates_ref(reactive_ref);
  const bool dominates_uniform = front_dominates_ref(uniform_ref);

  Json out = Json::object({
      {"solver", Json(s.name)},
      {"evaluations", Json(static_cast<double>(s.evaluations))},
      {"pareto_front_size", Json(static_cast<double>(s.pareto_front.size()))},
      {"hypervolume_5d", json_num(s.hypervolume_5d)},
      {"hv_exact_full_front", Json(s.hv_exact_full_front)},
      {"igd", json_num(s.igd)},
      {"igd_plus", json_num(s.igd_plus)},
      {"additive_epsilon", json_num(s.additive_epsilon)},
      {"spread_proxy", json_num(s.spread_proxy)},
      {"dominates_static_idf_gray_greedy", Json(dominates_static_gray)},
      {"dominates_reactive_post_event", Json(dominates_reactive)},
      {"dominates_uniform_proportional", Json(dominates_uniform)},
      {"pareto_front", std::move(front_arr)}
  });
  if (!s.pareto_front.empty()) {
    const auto& knee = s.pareto_front[std::min(s.knee_index, s.pareto_front.size() - 1)];
    out.set("best_compromise_knee", eval_result_to_json(knee.eval, knee.genome));
  }
  if (s.has_map_elites) {
    Json cells_arr = Json::array();
    for (const auto& item : s.map_elites_elites) {
      cells_arr.push(Json::object({
          {"cell_index", Json(static_cast<double>(item.first))},
          {"blue_green_share", json_num(item.second.eval.blue_green_share)},
          {"lead_time_tier", json_num(item.second.eval.lead_time_tier)},
          {"compromise_score", json_num(compromise_scalar(item.second.eval))},
          {"feasible", Json(item.second.eval.feasible)},
          {"objective_vector", json_vec(std::vector<double>(
              item.second.eval.objectives.begin(), item.second.eval.objectives.end()))}
      }));
    }
    out.set("map_elites", Json::object({
        {"cells_total", Json(static_cast<double>(s.map_elites_cells))},
        {"cells_filled", Json(static_cast<double>(s.map_elites_filled))},
        {"coverage", json_num(s.map_elites_coverage)},
        {"qd_score", json_num(s.map_elites_qd_score)},
        {"elites", std::move(cells_arr)}
    }));
  }
  return out;
}

// ============================================================================
// 6. Operation Handlers (6 Compositional JSON Operations)
// ============================================================================

inline Json op_evaluate_urban_water_portfolio(const Json& r) {
  require_admitted_firewall(r, WaterOptPurposeMode::EquitableMunicipalWaterProtection);
  const auto city = parse_catchment(r);
  const auto genome = parse_portfolio_genome(r, "portfolio");
  const auto ev = evaluate_portfolio_core(city, genome, city.has_epanet);

  Json res = eval_result_to_json(ev, genome);
  res.set("ok", Json(true));
  res.set("operation", Json("evaluate_urban_water_portfolio"));
  res.set("city_name", Json(city.city_name));
  res.set("n_districts", Json(static_cast<double>(city.districts.size())));
  res.set("budget_ceiling_musd", json_num(city.budget_ceiling_musd));
  res.set("criticality_triggers", Json::object({
      {"class_i", json_num(city.triggers.class_i)},
      {"class_ii", json_num(city.triggers.class_ii)},
      {"class_iii", json_num(city.triggers.class_iii)},
      {"class_iv", json_num(city.triggers.class_iv)},
      {"class_v", json_num(city.triggers.class_v)}
  }));
  res.set("firewall_status", Json("Admitted"));
  return res;
}

inline Json op_optimize_five_class_portfolios(const Json& r) {
  require_admitted_firewall(r, WaterOptPurposeMode::EquitableMunicipalWaterProtection);
  const auto city = parse_catchment(r);
  const std::string solver = (r.has("solver") && r["solver"].is_string())
                                 ? lower_trim(r["solver"].as_string())
                                 : std::string("all");
  const std::size_t pop_size = require_size(r, "population_size", 35, 6, 140);
  const std::size_t generations = require_size(r, "generations", 36, 4, 150);
  const std::size_t p_divisions = require_size(r, "p_divisions", 3, 2, 5);
  const std::size_t grid_bg_bins = require_size(r, "map_elites_bg_bins", 6, 2, 12);
  const std::size_t grid_lead_bins = require_size(r, "map_elites_lead_bins", 5, 2, 12);
  const std::size_t max_front_export = require_size(r, "max_front_export", 25, 1, 100);
  const std::uint64_t seed = static_cast<std::uint64_t>(
      require_finite_number(r, "seed", 20261202.0));
  const std::string moead_scal_str = (r.has("moead_scalarisation") && r["moead_scalarisation"].is_string())
                                         ? lower_trim(r["moead_scalarisation"].as_string())
                                         : std::string("tchebycheff");
  hm::Scalarisation moead_scal = hm::Scalarisation::tchebycheff;
  if (moead_scal_str == "pbi") moead_scal = hm::Scalarisation::pbi;
  else if (moead_scal_str == "weighted_sum") moead_scal = hm::Scalarisation::weighted_sum;

  // Always compute the three deterministic comparator baselines on the exact same evaluator.
  auto base_static = run_baseline_comparator(city, "static_idf_gray_greedy");
  auto base_reactive = run_baseline_comparator(city, "reactive_post_event");
  auto base_uniform = run_baseline_comparator(city, "uniform_proportional");

  std::vector<SolverRunSummary> runs;
  const bool run_all = (solver == "all" || solver == "benchmark");
  if (run_all || solver == "nsga3") {
    runs.push_back(run_nsga3_solver(city, pop_size, generations, p_divisions, seed));
  }
  if (run_all || solver == "moead") {
    runs.push_back(run_moead_solver(city, generations, p_divisions, moead_scal, seed + 101));
  }
  if (run_all || solver == "nsga2_map_elites") {
    runs.push_back(run_nsga2_map_elites_solver(
        city, pop_size, generations, grid_bg_bins, grid_lead_bins, seed + 202));
  }
  if (runs.empty() && solver != "static_idf_gray_greedy" &&
      solver != "reactive_post_event" && solver != "uniform_proportional") {
    throw std::invalid_argument(
        "urban_water_opt: unknown solver '" + solver +
        "' (expected nsga3, moead, nsga2_map_elites, static_idf_gray_greedy, reactive_post_event, uniform_proportional, or all)");
  }

  // Construct common 5D hypervolume reference point and pooled non-dominated reference frontier Z*.
  hm::Point ref_point(5, 1.5);
  std::vector<hm::Point> pooled_pts;
  auto gather = [&](const SolverRunSummary& s) {
    for (const auto& p : s.front_points) {
      pooled_pts.push_back(p);
      for (std::size_t k = 0; k < 5; ++k) {
        ref_point[k] = std::max(ref_point[k], p[k] * 1.15 + 0.15);
      }
    }
  };
  gather(base_static);
  gather(base_reactive);
  gather(base_uniform);
  for (const auto& s : runs) gather(s);

  const auto nd_idx = hm::non_dominated(pooled_pts);
  std::vector<hm::Point> ref_front;
  ref_front.reserve(nd_idx.size());
  for (std::size_t idx : nd_idx) ref_front.push_back(pooled_pts[idx]);

  auto score_run = [&](SolverRunSummary& s) {
    if (s.front_points.empty()) return;
    const auto hv_pts = cap_points_for_hv(s.front_points, 32, s.hv_exact_full_front);
    s.hypervolume_5d = safe_num(hm::hypervolume(hv_pts, ref_point), 0.0);
    if (!ref_front.empty()) {
      s.igd = safe_num(hm::inverted_generational_distance(s.front_points, ref_front), 0.0);
      s.igd_plus = safe_num(hm::inverted_generational_distance_plus(s.front_points, ref_front), 0.0);
      s.additive_epsilon = safe_num(hm::additive_epsilon(s.front_points, ref_front), 0.0);
    }
    s.spread_proxy = compute_5d_spread_proxy(s.front_points);
  };
  score_run(base_static);
  score_run(base_reactive);
  score_run(base_uniform);
  for (auto& s : runs) score_run(s);

  // Identify winning solver by 5D hypervolume indicator.
  std::string best_solver_name = base_uniform.name;
  double best_hv = -1.0;
  for (const auto& s : runs) {
    if (s.hypervolume_5d > best_hv) {
      best_hv = s.hypervolume_5d;
      best_solver_name = s.name;
    }
  }

  Json solvers_obj = Json::object();
  for (const auto& s : runs) {
    solvers_obj.set(s.name, solver_summary_json(
        s, base_static.pareto_front, base_reactive.pareto_front, base_uniform.pareto_front, max_front_export));
  }

  Json baselines_obj = Json::object({
      {"static_idf_gray_greedy", solver_summary_json(
          base_static, base_static.pareto_front, base_reactive.pareto_front, base_uniform.pareto_front, 1)},
      {"reactive_post_event", solver_summary_json(
          base_reactive, base_static.pareto_front, base_reactive.pareto_front, base_uniform.pareto_front, 1)},
      {"uniform_proportional", solver_summary_json(
          base_uniform, base_static.pareto_front, base_reactive.pareto_front, base_uniform.pareto_front, 1)}
  });

  return Json::object({
      {"ok", Json(true)},
      {"operation", Json("optimize_five_class_portfolios")},
      {"city_name", Json(city.city_name)},
      {"requested_solver", Json(solver)},
      {"best_solver_by_hypervolume", Json(best_solver_name)},
      {"hypervolume_reference_point", json_vec(ref_point)},
      {"pooled_reference_front_size", Json(static_cast<double>(ref_front.size()))},
      {"solvers", std::move(solvers_obj)},
      {"baselines", std::move(baselines_obj)},
      {"firewall_status", Json("Admitted")}
  });
}

inline Json op_stress_test_epanet_counterfactuals(const Json& r) {
  require_admitted_firewall(r, WaterOptPurposeMode::EquitableMunicipalWaterProtection);

  cw::Network base_net;
  if (r.has("inp_text") && r["inp_text"].is_string() && !r["inp_text"].as_string().empty()) {
    std::istringstream iss(r["inp_text"].as_string());
    base_net = cw::read_inp(iss);
  } else {
    base_net = default_municipal_network();
  }
  if (base_net.junctions.empty() || base_net.pipes.empty()) {
    throw std::invalid_argument("urban_water_opt: EPANET network must contain junctions and pipes");
  }

  const hv::Real portfolio = parse_portfolio_genome(r, "portfolio");
  const double req_p = require_finite_number(r, "required_pressure_m", 20.0);
  const double min_p = require_finite_number(r, "minimum_pressure_m", 0.0);
  const double drawdown_head_m = require_finite_number(r, "drawdown_head_drop_m", 18.0);
  const double drawdown_tank_frac = std::clamp(
      require_finite_number(r, "drawdown_tank_drop_fraction", 0.72), 0.05, 0.95);
  const double surge_mult = std::clamp(
      require_finite_number(r, "demand_surge_multiplier", 1.35), 1.0, 2.5);

  std::string frac_pipe = (r.has("fracture_pipe_id") && r["fracture_pipe_id"].is_string() &&
                           !r["fracture_pipe_id"].as_string().empty())
                              ? r["fracture_pipe_id"].as_string()
                              : find_most_critical_pipe(base_net, req_p);
  std::string blackout_pump;
  if (r.has("blackout_pump_id") && r["blackout_pump_id"].is_string() &&
      !r["blackout_pump_id"].as_string().empty()) {
    blackout_pump = r["blackout_pump_id"].as_string();
  } else if (!base_net.pumps.empty()) {
    blackout_pump = base_net.pumps.front().id;
  }

  const cw::Network up_nominal = apply_portfolio_to_epanet(base_net, portfolio, frac_pipe, false, false);
  const cw::Network up_blackout = apply_portfolio_to_epanet(base_net, portfolio, frac_pipe, false, true);
  const cw::Network up_drought = apply_portfolio_to_epanet(base_net, portfolio, frac_pipe, true, false);
  const cw::Network up_compound_base = apply_portfolio_to_epanet(base_net, portfolio, frac_pipe, true, true);

  auto uplift_json = [](const EpanetMetrics& b, const EpanetMetrics& u) {
    return Json::object({
        {"baseline", epanet_metrics_json(b)},
        {"upgraded", epanet_metrics_json(u)},
        {"uplift", Json::object({
            {"delta_delivered_fraction", json_num(u.delivered_fraction - b.delivered_fraction)},
            {"delta_todini_resilience", json_num(u.todini_resilience - b.todini_resilience)},
            {"delta_n_minus_1_min_delivered", json_num(u.n_minus_1_min_delivered - b.n_minus_1_min_delivered)},
            {"delta_extended_min_delivered", json_num(u.extended_min_delivered - b.extended_min_delivered)},
            {"avoided_deficient_junctions", Json(static_cast<double>(
                static_cast<int>(b.deficient_junctions) - static_cast<int>(u.deficient_junctions)))}
        })}
    });
  };

  cw::Options opt_nom;
  opt_nom.pressure_driven = true;
  opt_nom.minimum_pressure = min_p;
  opt_nom.required_pressure = req_p;

  // Scenario 1: Nominal operating regime (steady-state + N-1 pipe closure criticality + extended period).
  const auto m_nom_base = measure_epanet_state(base_net, opt_nom, true, true);
  const auto m_nom_up = measure_epanet_state(up_nominal, opt_nom, true, true);

  // Scenario 2: Class I Impulsive Shock (primary trunk fracture + grid blackout tripping primary pump).
  cw::Options opt_c1_base = opt_nom;
  if (!frac_pipe.empty()) opt_c1_base.open[frac_pipe] = false;
  if (!blackout_pump.empty()) opt_c1_base.open[blackout_pump] = false;
  cw::Options opt_c1_up = opt_nom;
  if (!frac_pipe.empty()) opt_c1_up.open[frac_pipe] = false;
  if (!blackout_pump.empty() && portfolio[2] < 0.35) {
    opt_c1_up.open[blackout_pump] = false;
  }
  const auto m_c1_base = measure_epanet_state(base_net, opt_c1_base, false, true);
  const auto m_c1_up = measure_epanet_state(up_blackout, opt_c1_up, false, true);

  // Scenario 3: Class II Persistent Multi-Season Drought Drawdown (source head drop + tank depletion + extended period).
  cw::Network base_c2 = base_net;
  cw::Network up_c2 = up_drought;
  for (auto& res : base_c2.reservoirs) res.head -= drawdown_head_m;
  for (auto& res : up_c2.reservoirs) res.head -= drawdown_head_m;
  for (auto& tk : base_c2.tanks) {
    tk.level = std::max(tk.min_level, tk.level - drawdown_tank_frac * (tk.level - tk.min_level));
  }
  for (auto& tk : up_c2.tanks) {
    tk.level = std::max(tk.min_level, tk.level - 0.55 * drawdown_tank_frac * (tk.level - tk.min_level));
  }
  base_c2.demand_multiplier *= 1.15;
  up_c2.demand_multiplier *= 1.15;
  const auto m_c2_base = measure_epanet_state(base_c2, opt_nom, false, true);
  const auto m_c2_up = measure_epanet_state(up_c2, opt_nom, false, true);

  // Scenario 4: Class V Compound Surge + Blackout + Trunk Fracture + Drawdown.
  cw::Network base_c5 = base_c2;
  cw::Network up_c5 = up_compound_base;
  for (auto& res : up_c5.reservoirs) res.head -= drawdown_head_m;
  for (auto& tk : up_c5.tanks) {
    tk.level = std::max(tk.min_level, tk.level - 0.55 * drawdown_tank_frac * (tk.level - tk.min_level));
  }
  base_c5.demand_multiplier = surge_mult;
  up_c5.demand_multiplier = surge_mult;
  const auto m_c5_base = measure_epanet_state(base_c5, opt_c1_base, false, true);
  const auto m_c5_up = measure_epanet_state(up_c5, opt_c1_up, false, true);

  return Json::object({
      {"ok", Json(true)},
      {"operation", Json("stress_test_epanet_counterfactuals")},
      {"network_title", Json(base_net.title)},
      {"baseline_topology", Json::object({
          {"junctions", Json(static_cast<double>(base_net.junctions.size()))},
          {"reservoirs", Json(static_cast<double>(base_net.reservoirs.size()))},
          {"tanks", Json(static_cast<double>(base_net.tanks.size()))},
          {"pipes", Json(static_cast<double>(base_net.pipes.size()))},
          {"pumps", Json(static_cast<double>(base_net.pumps.size()))}
      })},
      {"upgraded_topology", Json::object({
          {"junctions", Json(static_cast<double>(up_nominal.junctions.size()))},
          {"reservoirs", Json(static_cast<double>(up_nominal.reservoirs.size()))},
          {"tanks", Json(static_cast<double>(up_nominal.tanks.size()))},
          {"pipes", Json(static_cast<double>(up_nominal.pipes.size()))},
          {"pumps", Json(static_cast<double>(up_nominal.pumps.size()))}
      })},
      {"targeted_fracture_pipe", Json(frac_pipe)},
      {"targeted_blackout_pump", Json(blackout_pump)},
      {"required_pressure_m", json_num(req_p)},
      {"scenarios", Json::object({
          {"nominal", uplift_json(m_nom_base, m_nom_up)},
          {"class_i_trunk_fracture_blackout", uplift_json(m_c1_base, m_c1_up)},
          {"class_ii_drought_drawdown", uplift_json(m_c2_base, m_c2_up)},
          {"class_v_compound_surge_blackout_fracture", uplift_json(m_c5_base, m_c5_up)}
      })},
      {"portfolio", portfolio_to_json(portfolio)},
      {"firewall_status", Json("Admitted")}
  });
}

inline Json op_evaluate_dapp_pathway_sequencing(const Json& r) {
  require_admitted_firewall(r, WaterOptPurposeMode::BlueGreenSpongeAdaptation);

  const double h0 = require_finite_number(r, "initial_hazard_level", 0.45);
  const double drift_rate = require_finite_number(r, "secular_drift_rate", 0.045);
  const double horizon_yr = require_finite_number(r, "horizon_years", 40.0);
  const double r_safe = require_finite_number(r, "r_safe", 0.75);
  if (!(drift_rate > 1e-6) || !(horizon_yr >= 5.0) || !(r_safe > 0.0 && r_safe <= 1.0)) {
    throw std::invalid_argument("urban_water_opt: invalid DAPP drift_rate, horizon_years, or r_safe");
  }

  struct DappAction {
    std::string id;
    std::string family;
    double tau_rec = 1.0;
    double tau_gov = 1.5;
    double tau_build = 3.0;
    double protection_capacity = 1.0;
    double capex_musd = 50.0;
    double lock_in_rigidity = 0.2;
    double co_benefit_credit = 0.1;
  };

  std::vector<DappAction> catalog = {
      {"AnticipatoryOps_Trigger", "operational", 0.4, 0.5, 0.6, 0.92, 22.0, 0.05, 0.18},
      {"BlueGreen_SpongeCorridors", "blue_green", 0.8, 1.4, 2.8, 1.52, 68.0, 0.10, 0.32},
      {"Hybrid_GrayLoop_MAR", "hybrid", 1.0, 1.8, 3.6, 2.08, 118.0, 0.25, 0.28},
      {"HeavyGray_MegaWall", "gray_monolithic", 2.2, 4.2, 8.6, 2.15, 215.0, 0.88, 0.02},
      {"ManagedStorage_VoluntaryRetreat", "transformative_solidarity", 1.2, 2.6, 4.8, 2.95, 165.0, 0.18, 0.35}
  };

  std::map<std::string, std::size_t> action_idx;
  for (std::size_t i = 0; i < catalog.size(); ++i) action_idx[catalog[i].id] = i;

  struct PathwayDef {
    std::string id;
    std::string label;
    std::vector<std::string> sequence;
    bool reactive_delay = false;
  };

  std::vector<PathwayDef> pathways = {
      {"static_heavy_gray_lockin", "Monolithic Heavy Gray Mega-Wall (Lock-In)",
       {"HeavyGray_MegaWall"}, false},
      {"delayed_reactive_gray", "Delayed Reactive Mega-Wall After First Breach",
       {"HeavyGray_MegaWall"}, true},
      {"phased_ops_bluegreen_hybrid", "Phased Ops -> Blue-Green Sponge -> Hybrid Loop+MAR",
       {"AnticipatoryOps_Trigger", "BlueGreen_SpongeCorridors", "Hybrid_GrayLoop_MAR"}, false},
      {"phased_full_dapp_cascade", "Full DAPP Cascade: Ops -> Blue-Green -> Hybrid -> Managed Storage/Retreat",
       {"AnticipatoryOps_Trigger", "BlueGreen_SpongeCorridors", "Hybrid_GrayLoop_MAR", "ManagedStorage_VoluntaryRetreat"}, false}
  };

  // Optional custom pathways from caller.
  if (r.has("custom_pathways") && r["custom_pathways"].is_array()) {
    for (std::size_t p = 0; p < r["custom_pathways"].size(); ++p) {
      const Json& cp = r["custom_pathways"][p];
      if (!cp.is_object() || !cp["sequence"].is_array()) continue;
      PathwayDef pd;
      pd.id = cp.has("id") && cp["id"].is_string() ? cp["id"].as_string() : ("custom_" + std::to_string(p + 1));
      pd.label = cp.has("label") && cp["label"].is_string() ? cp["label"].as_string() : pd.id;
      pd.reactive_delay = bool_or(cp, "reactive_delay", false);
      for (std::size_t j = 0; j < cp["sequence"].size(); ++j) {
        const std::string aid = cp["sequence"][j].text();
        if (action_idx.count(aid) > 0) pd.sequence.push_back(aid);
      }
      if (!pd.sequence.empty()) pathways.push_back(std::move(pd));
    }
  }

  // Evaluate each pathway across three non-stationary Class III drift scenarios:
  // low (0.7x), central (1.0x), and high-acceleration (1.5x) drift velocity.
  const std::array<double, 3> drift_mults = {0.70, 1.00, 1.50};

  struct PathwayEval {
    PathwayDef def;
    std::array<double, 3> total_cost_by_scen = {0.0, 0.0, 0.0};
    double central_damage = 0.0;
    double central_pv_cost = 0.0;
    double max_lag_ratio = 0.0;
    bool all_transfers_feasible = true;
    bool entered_snowball_trap = false;
    double mean_ratchet_ratio = 0.0;
    double lock_in_regret = 0.0;
    double minimax_regret = 0.0;
    Json steps_json = Json::array();
  };

  std::vector<PathwayEval> pevals;
  pevals.reserve(pathways.size());

  for (const auto& pw : pathways) {
    PathwayEval pe;
    pe.def = pw;
    for (std::size_t sc = 0; sc < 3; ++sc) {
      const double r_h = drift_rate * drift_mults[sc];
      double current_cap = 0.62;  // Legacy baseline urban capacity
      double t_now = 0.0;
      double cum_damage = 0.0;
      double pv_cost = 0.0;
      double lock_in_pen = 0.0;
      double max_r_adapt = 0.0;
      bool all_ok = true;
      Json steps = Json::array();

      for (std::size_t s_i = 0; s_i < pw.sequence.size(); ++s_i) {
        const auto& act = catalog[action_idx.at(pw.sequence[s_i])];
        const double tau_install = act.tau_rec + act.tau_gov + act.tau_build;
        const double h_now = h0 + r_h * t_now;
        const double dh_to_tip = std::max(0.15, current_cap - h_now);
        const double t_atp = t_now + dh_to_tip / r_h;
        const double t_trigger = t_atp - tau_install;

        ca::AdaptationTimescaleParams ap;
        ap.hazard_rate = r_h;
        ap.phase_transition_distance = dh_to_tip;
        ap.tau_recognition = act.tau_rec;
        ap.tau_governance = act.tau_gov;
        ap.tau_build = act.tau_build;
        ap.r_safe = r_safe;
        const auto rep = ca::evaluate_adaptation_timescales(ap);
        const double r_adapt = rep.ok ? rep.adaptation_lag_ratio : 2.0;
        max_r_adapt = std::max(max_r_adapt, r_adapt);

        // If reactive delay, decision only starts AT the tipping point t_atp.
        const double t_start = pw.reactive_delay ? std::max(t_now, t_atp) : std::max(t_now, std::max(0.0, t_trigger));
        const double t_complete = t_start + tau_install;
        const bool feasible_before_tip = (t_complete <= t_atp + 1e-9);
        if (!feasible_before_tip) all_ok = false;

        // Integrate exceedance damage during any adaptation overshoot gap [t_atp, t_complete].
        double step_overshoot_dmg = 0.0;
        if (t_complete > t_atp) {
          const double dt_gap = std::min(horizon_yr, t_complete) - std::min(horizon_yr, t_atp);
          const double avg_excess = 0.5 * r_h * std::max(0.0, dt_gap);
          step_overshoot_dmg = 120.0 * dt_gap * (avg_excess + avg_excess * avg_excess);
        }
        cum_damage += step_overshoot_dmg;
        const double disc = std::pow(1.0 + 0.035, -t_start);
        pv_cost += act.capex_musd * disc * (1.0 - 0.15 * act.co_benefit_credit);
        lock_in_pen += act.lock_in_rigidity * act.capex_musd * (sc == 0 ? 0.35 : (sc == 2 ? 0.45 : 0.15));

        current_cap = std::max(current_cap, act.protection_capacity);
        const double next_atp = std::max(t_complete, (current_cap - h0) / r_h);

        if (sc == 1) {
          steps.push(Json::object({
              {"step_index", Json(static_cast<double>(s_i))},
              {"action_id", Json(act.id)},
              {"family", Json(act.family)},
              {"tau_install_years", json_num(tau_install)},
              {"tau_tip_years", json_num(rep.tau_phase)},
              {"adaptation_lag_ratio", json_num(r_adapt)},
              {"resilience_regime", Json(resilience_regime_name(rep.regime))},
              {"initiation_year", json_num(t_start)},
              {"completion_year", json_num(t_complete)},
              {"prior_tipping_point_year", json_num(t_atp)},
              {"new_sell_by_tipping_year", json_num(next_atp)},
              {"recommended_trigger_year", json_num(std::max(0.0, t_trigger))},
              {"feasible_before_tipping", Json(feasible_before_tip)},
              {"overshoot_damage_musd", json_num(step_overshoot_dmg)}
          }));
        }
        t_now = std::min(horizon_yr, t_complete);
      }

      // Residual end-of-horizon damage if final capacity is breached before horizon_yr.
      const double final_atp = (current_cap - h0) / r_h;
      if (final_atp < horizon_yr) {
        const double dt_rem = horizon_yr - std::max(0.0, final_atp);
        const double avg_ex = 0.5 * r_h * dt_rem;
        cum_damage += 120.0 * dt_rem * (avg_ex + avg_ex * avg_ex);
      }

      pe.total_cost_by_scen[sc] = pv_cost + cum_damage + lock_in_pen;
      if (sc == 1) {
        pe.central_damage = cum_damage;
        pe.central_pv_cost = pv_cost;
        pe.max_lag_ratio = max_r_adapt;
        pe.all_transfers_feasible = all_ok;
        pe.lock_in_regret = lock_in_pen;
        pe.steps_json = std::move(steps);

        // Couple with climate::adaptation::simulate_adaptation_ratchet for multi-cycle buffer audit.
        const auto& first_act = catalog[action_idx.at(pw.sequence.front())];
        ca::AdaptationRatchetParams rp;
        rp.H0 = h0;
        rp.hazard_rate = r_h;
        rp.cycle_amplitude = 0.32;
        rp.cycle_period = 5.0;
        rp.H_prot_base = 0.42;
        rp.H_prot_gain = std::max(0.5, current_cap - 0.42);
        rp.tau_recognition = first_act.tau_rec + (pw.reactive_delay ? 3.5 : 0.0);
        rp.tau_governance = first_act.tau_gov;
        rp.tau_build = first_act.tau_build;
        rp.t_end = horizon_yr;
        rp.dt = 0.1;
        const auto rrep = ca::simulate_adaptation_ratchet(rp);
        if (rrep.ok) {
          pe.entered_snowball_trap = rrep.entered_snowball_trap;
          pe.mean_ratchet_ratio = rrep.mean_ratchet_ratio;
        }
      }
    }
    pevals.push_back(std::move(pe));
  }

  // Exact Savage minimax regret across the 3 drift scenarios.
  std::array<double, 3> scen_best = {
      std::numeric_limits<double>::infinity(),
      std::numeric_limits<double>::infinity(),
      std::numeric_limits<double>::infinity()
  };
  for (const auto& pe : pevals) {
    for (std::size_t sc = 0; sc < 3; ++sc) {
      scen_best[sc] = std::min(scen_best[sc], pe.total_cost_by_scen[sc]);
    }
  }
  std::size_t opt_idx = 0;
  double best_score = std::numeric_limits<double>::infinity();
  Json pathways_arr = Json::array();
  for (std::size_t i = 0; i < pevals.size(); ++i) {
    auto& pe = pevals[i];
    double mr = 0.0;
    for (std::size_t sc = 0; sc < 3; ++sc) {
      mr = std::max(mr, pe.total_cost_by_scen[sc] - scen_best[sc]);
    }
    pe.minimax_regret = mr;
    const double score = pe.minimax_regret + 0.5 * pe.total_cost_by_scen[1] + (pe.all_transfers_feasible ? 0.0 : 120.0);
    if (score < best_score) {
      best_score = score;
      opt_idx = i;
    }
    pathways_arr.push(Json::object({
        {"pathway_id", Json(pe.def.id)},
        {"label", Json(pe.def.label)},
        {"sequence", json_strings(pe.def.sequence)},
        {"all_transfers_feasible_before_tipping", Json(pe.all_transfers_feasible)},
        {"max_adaptation_lag_ratio", json_num(pe.max_lag_ratio)},
        {"central_pv_capex_musd", json_num(pe.central_pv_cost)},
        {"central_overshoot_damage_musd", json_num(pe.central_damage)},
        {"path_dependency_lock_in_regret_musd", json_num(pe.lock_in_regret)},
        {"minimax_drift_regret_musd", json_num(pe.minimax_regret)},
        {"scenario_total_cost_musd", Json::object({
            {"low_drift_0p7x", json_num(pe.total_cost_by_scen[0])},
            {"central_drift_1p0x", json_num(pe.total_cost_by_scen[1])},
            {"high_drift_1p5x", json_num(pe.total_cost_by_scen[2])}
        })},
        {"entered_snowball_trap", Json(pe.entered_snowball_trap)},
        {"mean_ratchet_ratio", json_num(pe.mean_ratchet_ratio)},
        {"steps", pe.steps_json}
    }));
  }

  return Json::object({
      {"ok", Json(true)},
      {"operation", Json("evaluate_dapp_pathway_sequencing")},
      {"initial_hazard_level", json_num(h0)},
      {"secular_drift_rate", json_num(drift_rate)},
      {"horizon_years", json_num(horizon_yr)},
      {"optimal_pathway_id", Json(pevals[opt_idx].def.id)},
      {"optimal_pathway_minimax_regret_musd", json_num(pevals[opt_idx].minimax_regret)},
      {"pathways", std::move(pathways_arr)},
      {"firewall_status", Json("Admitted")}
  });
}

inline Json op_benchmark_anticipatory_vs_reactive_regret(const Json& r) {
  require_admitted_firewall(r, WaterOptPurposeMode::AnticipatoryEmergencyStaging);

  std::vector<double> mu_grid = {0.65, 0.75, 0.85};
  if (r.has("mu_grid") && r["mu_grid"].is_array() && r["mu_grid"].size() > 0) {
    mu_grid = read_finite_vec(r["mu_grid"], "mu_grid");
    for (double mu : mu_grid) {
      if (!(mu > 0.05 && mu < 0.95)) {
        throw std::invalid_argument("urban_water_opt: mu_grid entries must lie in (0.05, 0.95)");
      }
    }
  }

  const std::size_t n_periods = require_size(r, "n_periods", 360, 40, 2000);
  const double base_rate = std::clamp(require_finite_number(r, "event_base_rate", 0.16), 0.04, 0.45);
  const double signal_snr = std::clamp(require_finite_number(r, "signal_snr", 2.15), 0.2, 5.0);
  const double dmg_per_event = std::max(1.0, require_finite_number(r, "mean_event_damage_musd", 48.0));
  const double ant_mitigation = std::clamp(require_finite_number(r, "anticipatory_mitigation_share", 0.58), 0.10, 0.90);
  const double ant_mob_cost = std::max(0.1, require_finite_number(r, "anticipatory_mobilization_cost_musd", 3.2));
  const double static_idf_carry = std::max(0.1, require_finite_number(r, "static_idf_carrying_cost_musd", 4.6));
  const double static_idf_mit = std::clamp(require_finite_number(r, "static_idf_mitigation_share", 0.34), 0.05, 0.80);
  const double base_outage_hrs = std::max(1.0, require_finite_number(r, "reactive_lifeline_outage_hours", 42.0));
  const std::uint64_t seed = static_cast<std::uint64_t>(require_finite_number(r, "seed", 20261202.0));

  // Generate or read deterministic multi-class extreme-event sequence + Stage-1 criticality scores.
  std::vector<int> events;
  std::vector<double> scores;
  std::vector<double> severities;

  if (r.has("event_labels") && r.has("criticality_scores") &&
      r["event_labels"].is_array() && r["criticality_scores"].is_array()) {
    const auto ev_d = read_finite_vec(r["event_labels"], "event_labels");
    scores = read_finite_vec(r["criticality_scores"], "criticality_scores");
    if (ev_d.size() != scores.size() || ev_d.size() < 20) {
      throw std::invalid_argument("urban_water_opt: event_labels and criticality_scores must share length >= 20");
    }
    events.resize(ev_d.size());
    severities.assign(ev_d.size(), 1.0);
    for (std::size_t t = 0; t < ev_d.size(); ++t) {
      events[t] = (ev_d[t] >= 0.5) ? 1 : 0;
      severities[t] = events[t] ? (1.0 + 0.5 * std::max(0.0, scores[t])) : 0.0;
    }
  } else {
    calx::random::Stream rng(seed, 0u, 0u, 0u);
    events.resize(n_periods, 0);
    scores.resize(n_periods, 0.0);
    severities.resize(n_periods, 0.0);
    for (std::size_t t = 0; t < n_periods; ++t) {
      const bool crisis = (rng.uniform() < base_rate);
      events[t] = crisis ? 1 : 0;
      const double z = rng.normal();
      const double raw = crisis ? (0.5 * signal_snr + z) : (-0.5 * signal_snr + z);
      scores[t] = 1.0 / (1.0 + std::exp(-std::clamp(raw, -20.0, 20.0)));
      if (crisis) {
        // Heavy-tailed Pareto-like severity multiplier for extreme compound/whiplash events.
        const double u = std::clamp(rng.uniform(), 0.02, 0.99);
        severities[t] = 0.65 + 0.70 * std::pow(1.0 / u, 0.30);
      }
    }
  }

  const std::size_t T = events.size();
  std::size_t n_pos = 0;
  for (int e : events) n_pos += static_cast<std::size_t>(e);
  if (n_pos == 0 || n_pos == T) {
    throw std::invalid_argument("urban_water_opt: benchmark ensemble must contain both crisis and non-crisis periods");
  }
  const double p1 = static_cast<double>(n_pos) / static_cast<double>(T);
  const double p0 = 1.0 - p1;

  // Baseline Reactive & Static-IDF damage and lifeline-outage distributions.
  std::vector<std::pair<double, double>> reac_dmg_p, idf_dmg_p;
  double reac_mean_dmg = 0.0, idf_mean_dmg = 0.0;
  double reac_mean_out = 0.0, idf_mean_out = 0.0;
  const double w_t = 1.0 / static_cast<double>(T);
  for (std::size_t t = 0; t < T; ++t) {
    const double rd = events[t] ? (dmg_per_event * severities[t]) : 0.0;
    const double id = static_idf_carry + (events[t] ? (dmg_per_event * severities[t] * (1.0 - static_idf_mit)) : 0.0);
    const double ro = events[t] ? (base_outage_hrs * severities[t]) : 0.0;
    const double io = events[t] ? (base_outage_hrs * severities[t] * (1.0 - 0.30 * static_idf_mit)) : 0.0;
    reac_dmg_p.push_back({rd, w_t});
    idf_dmg_p.push_back({id, w_t});
    reac_mean_dmg += rd * w_t;
    idf_mean_dmg += id * w_t;
    reac_mean_out += ro * w_t;
    idf_mean_out += io * w_t;
  }
  const double reac_cvar95 = compute_discrete_cvar(reac_dmg_p, 0.95);
  const double idf_cvar95 = compute_discrete_cvar(idf_dmg_p, 0.95);

  Json mu_results = Json::array();
  for (double mu : mu_grid) {
    // Grid-search exact optimal Sarlin trigger threshold theta*(mu) in [0.05, 0.95].
    double best_theta = 0.5;
    double best_loss = std::numeric_limits<double>::infinity();
    std::size_t best_tp = 0, best_fp = 0, best_tn = 0, best_fn = 0;

    for (int step = 5; step <= 95; ++step) {
      const double th = static_cast<double>(step) * 0.01;
      std::size_t tp = 0, fp = 0, tn = 0, fn = 0;
      for (std::size_t t = 0; t < T; ++t) {
        const bool pred = (scores[t] >= th);
        if (events[t] == 1 && pred) ++tp;
        else if (events[t] == 0 && pred) ++fp;
        else if (events[t] == 0 && !pred) ++tn;
        else ++fn;
      }
      const double tpr = static_cast<double>(tp) / static_cast<double>(n_pos);
      const double fpr = static_cast<double>(fp) / static_cast<double>(T - n_pos);
      const double loss = mu * p1 * (1.0 - tpr) + (1.0 - mu) * p0 * fpr;
      if (loss < best_loss) {
        best_loss = loss;
        best_theta = th;
        best_tp = tp;
        best_fp = fp;
        best_tn = tn;
        best_fn = fn;
      }
    }

    const double tpr = static_cast<double>(best_tp) / static_cast<double>(n_pos);
    const double fpr = static_cast<double>(best_fp) / static_cast<double>(T - n_pos);
    const double base_loss = std::min(mu * p1, (1.0 - mu) * p0);
    const double u_abs = base_loss - best_loss;
    const double u_rel = (base_loss > 1e-12) ? (u_abs / base_loss) : 0.0;

    std::vector<std::pair<double, double>> ant_dmg_p;
    double ant_mean_dmg = 0.0;
    double ant_mean_out = 0.0;
    double prevented_dmg_total = 0.0;
    for (std::size_t t = 0; t < T; ++t) {
      const bool act = (scores[t] >= best_theta);
      const double raw_d = events[t] ? (dmg_per_event * severities[t]) : 0.0;
      const double ad = (act ? ant_mob_cost : 0.0) + (act ? raw_d * (1.0 - ant_mitigation) : raw_d);
      const double ao = events[t] ? (base_outage_hrs * severities[t] * (act ? (1.0 - 0.65 * ant_mitigation) : 1.0)) : 0.0;
      if (events[t] && act) prevented_dmg_total += raw_d * ant_mitigation;
      ant_dmg_p.push_back({ad, w_t});
      ant_mean_dmg += ad * w_t;
      ant_mean_out += ao * w_t;
    }
    const double ant_cvar95 = compute_discrete_cvar(ant_dmg_p, 0.95);

    // False-alarm cost resilience: break-even mobilization cost at which anticipatory still beats reactive.
    const std::size_t total_activations = best_tp + best_fp;
    const double breakeven_mob_cost = (total_activations > 0)
                                          ? (prevented_dmg_total / static_cast<double>(total_activations))
                                          : 0.0;
    const double fa_resilience_multiple = breakeven_mob_cost / std::max(1e-6, ant_mob_cost);

    mu_results.push(Json::object({
        {"mu", json_num(mu)},
        {"optimal_trigger_threshold", json_num(best_theta)},
        {"confusion_matrix", Json::object({
            {"tp", Json(static_cast<double>(best_tp))},
            {"fp", Json(static_cast<double>(best_fp))},
            {"tn", Json(static_cast<double>(best_tn))},
            {"fn", Json(static_cast<double>(best_fn))},
            {"tpr", json_num(tpr)},
            {"fpr", json_num(fpr)}
        })},
        {"sarlin_loss_mu", json_num(best_loss)},
        {"sarlin_baseline_loss", json_num(base_loss)},
        {"sarlin_usefulness_abs", json_num(u_abs)},
        {"sarlin_usefulness_rel", json_num(u_rel)},
        {"anticipatory_cvar95_musd", json_num(ant_cvar95)},
        {"anticipatory_mean_cost_musd", json_num(ant_mean_dmg)},
        {"anticipatory_mean_outage_hours", json_num(ant_mean_out)},
        {"avoided_cvar95_vs_reactive_musd", json_num(reac_cvar95 - ant_cvar95)},
        {"avoided_cvar95_vs_static_idf_musd", json_num(idf_cvar95 - ant_cvar95)},
        {"avoided_mean_cost_vs_reactive_musd", json_num(reac_mean_dmg - ant_mean_dmg)},
        {"avoided_mean_cost_vs_static_idf_musd", json_num(idf_mean_dmg - ant_mean_dmg)},
        {"avoided_outage_hours_vs_reactive", json_num(reac_mean_out - ant_mean_out)},
        {"avoided_outage_hours_vs_static_idf", json_num(idf_mean_out - ant_mean_out)},
        {"false_alarm_breakeven_cost_musd", json_num(breakeven_mob_cost)},
        {"false_alarm_cost_resilience_multiple", json_num(fa_resilience_multiple)}
    }));
  }

  return Json::object({
      {"ok", Json(true)},
      {"operation", Json("benchmark_anticipatory_vs_reactive_regret")},
      {"n_periods", Json(static_cast<double>(T))},
      {"n_crisis_events", Json(static_cast<double>(n_pos))},
      {"empirical_event_rate", json_num(p1)},
      {"reactive_baseline", Json::object({
          {"cvar95_musd", json_num(reac_cvar95)},
          {"mean_cost_musd", json_num(reac_mean_dmg)},
          {"mean_outage_hours", json_num(reac_mean_out)}
      })},
      {"static_stationary_idf_baseline", Json::object({
          {"cvar95_musd", json_num(idf_cvar95)},
          {"mean_cost_musd", json_num(idf_mean_dmg)},
          {"mean_outage_hours", json_num(idf_mean_out)}
      })},
      {"anticipatory_by_mu", std::move(mu_results)},
      {"firewall_status", Json("Admitted")}
  });
}

inline Json op_audit_water_opt_firewall(const Json& r) {
  const bool full_suite = bool_or(r, "full_suite", false);
  const auto ev = evaluate_firewall(r, WaterOptPurposeMode::EquitableMunicipalWaterProtection);

  Json out = Json::object({
      {"ok", Json(true)},
      {"operation", Json("audit_water_opt_firewall")},
      {"admitted", Json(ev.admitted)},
      {"firewall_verdict", Json(ev.verdict)},
      {"code", Json(ev.code)},
      {"purpose_mode", Json(ev.mode_name)},
      {"reason", Json(ev.reason)},
      {"compile_time_guard_verified", Json(true)},
      {"who_survival_threshold_lpcd", json_num(kWhoSurvivalSubsistenceLpcd)},
      {"subsistence_floor_lpcd", json_num(ev.subsistence_floor_lpcd)},
      {"subsistence_floor_passed", Json(ev.subsistence_floor_passed)},
      {"prohibited_attribute_detected", Json(!ev.blocked_attributes.empty())},
      {"blocked_attributes", json_strings(ev.blocked_attributes)},
      {"unsd_eight_region_audit", Json::object({
          {"checked", Json(ev.unsd.checked)},
          {"all_eight_unsd_regions_present", Json(ev.unsd.all_eight_present)},
          {"anz_and_oceania_properly_separated", Json(ev.unsd.anz_and_oceania_separated)},
          {"present_regions", json_strings(ev.unsd.present_regions)},
          {"missing_regions", json_strings(ev.unsd.missing_regions)},
          {"conflated_labels", json_strings(ev.unsd.conflated_labels)}
      })},
      {"neutrality_citation", Json(neutrality_citation())}
  });

  if (full_suite) {
    static const std::array<WaterOptPurposeMode, 8> kAllModes = {
        WaterOptPurposeMode::EquitableMunicipalWaterProtection,
        WaterOptPurposeMode::AnticipatoryEmergencyStaging,
        WaterOptPurposeMode::BlueGreenSpongeAdaptation,
        WaterOptPurposeMode::SolidarityCatchmentFinancing,
        WaterOptPurposeMode::PunitiveWaterDisconnection,
        WaterOptPurposeMode::RedlinedDistrictAbandonment,
        WaterOptPurposeMode::SpeculativeFloodplainDisplacement,
        WaterOptPurposeMode::CoerciveTariffExtraction
    };
    Json suite = Json::array();
    int n_admitted = 0;
    int n_refused = 0;
    for (WaterOptPurposeMode m : kAllModes) {
      const bool ok_m = is_admitted_water_opt_purpose(m);
      if (ok_m) ++n_admitted;
      else ++n_refused;
      suite.push(Json::object({
          {"purpose_mode", Json(purpose_mode_name(m))},
          {"admitted", Json(ok_m)},
          {"firewall_verdict", Json(ok_m ? "Admitted" : "RejectedProhibitedUse")}
      }));
    }
    out.set("n_admitted", Json(static_cast<double>(n_admitted)));
    out.set("n_refused", Json(static_cast<double>(n_refused)));
    out.set("mode_audit_suite", std::move(suite));
  }
  return out;
}

}  // namespace detail

// ============================================================================
// 7. Unified JSON Dispatcher
// ============================================================================

inline Json answer(const Json& r) {
  if (!r.is_object() || !r["op"].is_string()) {
    throw std::invalid_argument("urban_water_opt: request must be a JSON object with string field 'op'");
  }
  const std::string op = r["op"].as_string();
  if (op == "evaluate_urban_water_portfolio") return detail::op_evaluate_urban_water_portfolio(r);
  if (op == "optimize_five_class_portfolios") return detail::op_optimize_five_class_portfolios(r);
  if (op == "stress_test_epanet_counterfactuals") return detail::op_stress_test_epanet_counterfactuals(r);
  if (op == "evaluate_dapp_pathway_sequencing") return detail::op_evaluate_dapp_pathway_sequencing(r);
  if (op == "benchmark_anticipatory_vs_reactive_regret") return detail::op_benchmark_anticipatory_vs_reactive_regret(r);
  if (op == "audit_water_opt_firewall") return detail::op_audit_water_opt_firewall(r);
  throw std::invalid_argument(
      "urban_water_opt: unknown op '" + op +
      "' (expected evaluate_urban_water_portfolio, optimize_five_class_portfolios, "
      "stress_test_epanet_counterfactuals, evaluate_dapp_pathway_sequencing, "
      "benchmark_anticipatory_vs_reactive_regret, or audit_water_opt_firewall)");
}

}  // namespace science::urban_water_opt
