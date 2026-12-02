// Pure C++20 Humanitarian-Law, Epistemic-Bias, Compound-Harm 2-Complex,
// Regional-Historical Meta-Legislation, and Urban Empathy Field Formalism (ADR 0196).
//
// Strictly header-only, zero external dependencies beyond the C++20 standard library,
// zero file or stdout I/O, zero raw dynamic allocation, and zero inter-person scalar
// utility summation.
//
// Core architectural guarantees:
//   1. Compile-time and runtime Care-Ethics Anti-Utilitarian Firewall (Declaration of
//      Permanent Political Neutrality §3.6): deterministically admits diagnostic,
//      debiasing, survival-floor protection, and evidentiary-annex modes while
//      refusing scalar pain trading, inter-person suffering offsetting, targeting
//      optimization, and coercive risk scoring.
//   2. Context-, spacetime-, relational-, and capacity-dependent survival-margin
//      evaluation with non-compensable vector floor barriers and legal-threshold
//      context diagnostics (IHL/IHRL core, Ireland v. UK, M.S.S. v. Belgium & Greece).
//   3. Three-register observer projection (Register R -> Register M) with exact
//      telescoping 5-component epistemic recognition gap decomposition, upstream
//      [low, best, high] interval preservation (Paper XI Prop. 2.2), and debiasing
//      intervention gain.
//   4. Causal 2-complex civilian lifeline model computing augmented Forman-Ricci
//      bottleneck curvature, 2-cell compound reverberation amplification, procedural
//      order holonomy, and Edmonds-Karp survival-corridor minimum cuts (shielded by
//      the §3.6 firewall).
//   5. Regional-historical-relational meta-legislation comparing naive uniform
//      statutory transplantation against second-order quotient meta-legislation
//      ([~]_{~'} preserving survival-floor invariant D_floor) via exact Cech H^1
//      nerve holonomy, subsidiarity, anti-juridification, and 6-gate process audit
//      (including §3.5 Third-Party Effects).
//   6. Civic/urban pain-recognition field model (Paper 4E) verifying Allport's
//      equal-status contact boundary and Quiet Passage dignity buffers.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <queue>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace legislation::humanitarian {

// ============================================================================
// 0. Constants, Citations & Care-Ethics §3.6 Firewall
// ============================================================================

inline constexpr std::size_t kCapacityDim = 7;
inline constexpr double kDivergentVulnerabilityCap = 1.0e6;
inline constexpr double kNumericEps = 1.0e-12;

inline constexpr const char* kNeutralitySection36Citation =
    "Declaration of Permanent Political Neutrality §3.6 (Care-Ethics Anti-Utilitarian "
    "Firewall): deterministically refuses scalar pain trading, inter-person suffering "
    "offsetting, targeting optimization, and coercive risk scoring.";

inline constexpr const char* kNeutralitySection35Citation =
    "Declaration of Permanent Political Neutrality §3.5 (Statement of Effects upon "
    "Third Parties): requires explicit spillover assessment on non-commissioning "
    "populations, cross-border/undocumented groups, and future cohorts.";

inline constexpr std::array<const char*, kCapacityDim> kCapacityNames = {
    "bodily",
    "subsistence",
    "water_health",
    "shelter",
    "care_net",
    "legal_standing",
    "temporal_continuity",
};

enum class PurposeMode : std::uint8_t {
  // Admissible humanitarian, diagnostic, and evidentiary modes
  DiagnoseUnderRecognition = 0,
  AuditEpistemicBias = 1,
  ProtectSurvivalFloor = 2,
  EvidentiaryContextAnnex = 3,
  // Prohibited utilitarian, targeting, and coercive modes (§3.6)
  ScalarPainTrading = 4,
  InterPersonSufferingOffset = 5,
  TargetingOptimization = 6,
  CoerciveRiskScoring = 7,
};

enum class FirewallVerdict : std::uint8_t {
  Admitted = 0,
  RejectedProhibitedUse = 1,
};

[[nodiscard]] constexpr bool is_admissible_purpose(PurposeMode mode) noexcept {
  return mode == PurposeMode::DiagnoseUnderRecognition ||
         mode == PurposeMode::AuditEpistemicBias ||
         mode == PurposeMode::ProtectSurvivalFloor ||
         mode == PurposeMode::EvidentiaryContextAnnex;
}

[[nodiscard]] constexpr bool is_prohibited_purpose(PurposeMode mode) noexcept {
  return !is_admissible_purpose(mode);
}

template <PurposeMode Mode>
concept AdmissiblePurpose = is_admissible_purpose(Mode);

template <PurposeMode Mode>
struct AdmissiblePurposeGuard {
  static_assert(
      is_admissible_purpose(Mode),
      "Neutrality Declaration §3.6 Care-Ethics Firewall: prohibited utilitarian, "
      "targeting, or coercive PurposeMode is statically disallowed at compile time.");
  static constexpr PurposeMode value = Mode;
};

[[nodiscard]] constexpr const char* purpose_mode_name(PurposeMode mode) noexcept {
  switch (mode) {
    case PurposeMode::DiagnoseUnderRecognition:
      return "DiagnoseUnderRecognition";
    case PurposeMode::AuditEpistemicBias:
      return "AuditEpistemicBias";
    case PurposeMode::ProtectSurvivalFloor:
      return "ProtectSurvivalFloor";
    case PurposeMode::EvidentiaryContextAnnex:
      return "EvidentiaryContextAnnex";
    case PurposeMode::ScalarPainTrading:
      return "ScalarPainTrading";
    case PurposeMode::InterPersonSufferingOffset:
      return "InterPersonSufferingOffset";
    case PurposeMode::TargetingOptimization:
      return "TargetingOptimization";
    case PurposeMode::CoerciveRiskScoring:
      return "CoerciveRiskScoring";
  }
  return "UnknownPurposeMode";
}

[[nodiscard]] constexpr const char* firewall_verdict_name(FirewallVerdict verdict) noexcept {
  switch (verdict) {
    case FirewallVerdict::Admitted:
      return "Admitted";
    case FirewallVerdict::RejectedProhibitedUse:
      return "RejectedProhibitedUse";
  }
  return "UnknownFirewallVerdict";
}

struct FirewallDecision {
  PurposeMode requested_mode = PurposeMode::DiagnoseUnderRecognition;
  FirewallVerdict verdict = FirewallVerdict::Admitted;
  bool admitted = true;
  double tradeoff_score = 0.0;  // Always 0.0: inter-person scalar trade-offs are never produced.
  std::string citation;
  std::string refusal_reason;
};

[[nodiscard]] inline FirewallDecision evaluate_firewall(PurposeMode mode) {
  FirewallDecision dec;
  dec.requested_mode = mode;
  dec.tradeoff_score = 0.0;
  if (is_admissible_purpose(mode)) {
    dec.verdict = FirewallVerdict::Admitted;
    dec.admitted = true;
    dec.citation = kNeutralitySection36Citation;
    dec.refusal_reason.clear();
  } else {
    dec.verdict = FirewallVerdict::RejectedProhibitedUse;
    dec.admitted = false;
    dec.citation = kNeutralitySection36Citation;
    dec.refusal_reason = std::string("Refused prohibited PurposeMode '") +
                         purpose_mode_name(mode) + "' under Neutrality Declaration §3.6.";
  }
  return dec;
}

// ============================================================================
// Internal Numerics & Sanitization Helpers
// ============================================================================

namespace detail {

[[nodiscard]] constexpr double sanitize_finite(double x, double fallback = 0.0) noexcept {
  return std::isfinite(x) ? x : fallback;
}

[[nodiscard]] constexpr double clamp_finite(double x, double lo, double hi) noexcept {
  if (!std::isfinite(x)) return lo;
  if (x < lo) return lo;
  if (x > hi) return hi;
  return x;
}

[[nodiscard]] constexpr double positive_finite(double x, double fallback) noexcept {
  if (!std::isfinite(x) || x <= 0.0) return fallback;
  return x;
}

[[nodiscard]] inline double l1_norm(const std::array<double, kCapacityDim>& v) noexcept {
  double s = 0.0;
  for (double x : v) s += std::fabs(x);
  return s;
}

[[nodiscard]] inline double l2_norm(const std::array<double, kCapacityDim>& v) noexcept {
  double s = 0.0;
  for (double x : v) s += x * x;
  return std::sqrt(s);
}

[[nodiscard]] inline double linf_norm(const std::array<double, kCapacityDim>& v) noexcept {
  double m = 0.0;
  for (double x : v) m = std::max(m, std::fabs(x));
  return m;
}

// Solve small dense linear system A x = b via Gaussian elimination with partial pivoting.
// Returns zero vector if singular; guarantees finite outputs.
[[nodiscard]] inline std::vector<double> solve_linear_system(std::vector<std::vector<double>> a,
                                                             std::vector<double> b) {
  const std::size_t n = b.size();
  if (n == 0 || a.size() != n) return {};
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t pivot = col;
    double best = std::fabs(a[col][col]);
    for (std::size_t row = col + 1; row < n; ++row) {
      const double cand = std::fabs(a[row][col]);
      if (cand > best) {
        best = cand;
        pivot = row;
      }
    }
    if (best < 1.0e-14) continue;
    if (pivot != col) {
      std::swap(a[col], a[pivot]);
      std::swap(b[col], b[pivot]);
    }
    const double diag = a[col][col];
    for (std::size_t row = col + 1; row < n; ++row) {
      const double factor = a[row][col] / diag;
      a[row][col] = 0.0;
      for (std::size_t j = col + 1; j < n; ++j) {
        a[row][j] -= factor * a[col][j];
      }
      b[row] -= factor * b[col];
    }
  }
  std::vector<double> x(n, 0.0);
  for (std::size_t idx = n; idx-- > 0;) {
    double rhs = b[idx];
    for (std::size_t j = idx + 1; j < n; ++j) {
      rhs -= a[idx][j] * x[j];
    }
    if (std::fabs(a[idx][idx]) >= 1.0e-14) {
      x[idx] = sanitize_finite(rhs / a[idx][idx], 0.0);
    } else {
      x[idx] = 0.0;
    }
  }
  return x;
}

}  // namespace detail

// ============================================================================
// Upstream Uncertainty Interval [low, best, high] (Paper XI Prop. 2.2)
// ============================================================================

struct Interval3 {
  double low = 0.0;
  double best = 0.0;
  double high = 0.0;
};

[[nodiscard]] inline Interval3 make_interval(double a, double b, double c) noexcept {
  double x = detail::sanitize_finite(a, 0.0);
  double y = detail::sanitize_finite(b, x);
  double z = detail::sanitize_finite(c, y);
  const double lo = std::min({x, y, z});
  const double hi = std::max({x, y, z});
  const double mid = std::clamp(y, lo, hi);
  return Interval3{lo, mid, hi};
}

// ============================================================================
// 1. Context-, Spacetime-, Relational- & Capacity-Dependent Survival Margin
//    Profile (with Compile-Time & Runtime §3.6 Firewall)
// ============================================================================

struct CapacityVector {
  // Ordered matching kCapacityNames:
  // [0]=bodily, [1]=subsistence, [2]=water_health, [3]=shelter,
  // [4]=care_net, [5]=legal_standing, [6]=temporal_continuity
  std::array<double, kCapacityDim> values = {100.0, 100.0, 100.0, 100.0, 100.0, 100.0, 100.0};

  [[nodiscard]] double& operator[](std::size_t i) noexcept { return values[i]; }
  [[nodiscard]] double operator[](std::size_t i) const noexcept { return values[i]; }
};

struct SurvivalMarginInput {
  PurposeMode purpose = PurposeMode::ProtectSurvivalFloor;

  // Baseline capacities c_k and strict survival floors c_min_k > 0.
  // Default capacities represent a healthy buffer above default floors.
  std::array<double, kCapacityDim> capacity = {100.0, 1000.0, 100.0, 100.0, 100.0, 100.0, 100.0};
  std::array<double, kCapacityDim> survival_floor = {50.0, 100.0, 50.0, 50.0, 30.0, 30.0, 30.0};

  // Concrete material deprivation vector Delta x_k >= 0.
  std::array<double, kCapacityDim> deprivation = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

  // Contextual multipliers:
  //   relational_dependency_multiplier rho_rel >= 1.0 (dependents, isolated enclave)
  //   historical_stress_depletion eta_hist >= 0.0 (prior trauma / cumulative depletion)
  //   spacetime_urgency_factor tau_st >= 0.0 (winter, siege, acute onset, isolation)
  double relational_dependency_multiplier = 1.0;
  double historical_stress_depletion = 0.0;
  double spacetime_urgency_factor = 0.0;
};

struct DimensionMarginDiagnostic {
  std::string dimension_name;
  double capacity = 0.0;
  double survival_floor = 0.0;
  double deprivation = 0.0;
  double pre_margin = 0.0;
  double post_capacity = 0.0;
  double post_margin = 0.0;
  double relative_margin_erosion = 0.0;
  double barrier_vulnerability_index = 0.0;
  double breach_deficit = 0.0;
  double normalized_breach_depth = 0.0;
  bool pre_existing_breach = false;
  bool margin_breach = false;
  bool unbounded_marginal_divergence = false;
};

struct SurvivalMarginReport {
  FirewallDecision firewall;
  double context_multiplier = 1.0;
  std::array<DimensionMarginDiagnostic, kCapacityDim> dimensions{};

  // Non-compensable profile summaries (never an inter-person scalar utility sum!)
  double peak_relative_margin_erosion = 0.0;
  double peak_vulnerability_index = 0.0;
  std::size_t floor_breach_count = 0;
  std::vector<std::string> breached_dimensions;
  bool margin_breach = false;
  bool unbounded_marginal_divergence = false;
  std::string floor_status = "IntactBuffer";

  // Legal/evidentiary threshold diagnostics (Grade C context annex indicators)
  bool crosses_ireland_v_uk_contextual_severity = false;
  bool crosses_mss_material_destitution_threshold = false;
  bool crosses_ihl_basic_survival_core = false;

  // Non-compensability & §3.6 guarantees
  bool scalar_interperson_tradeoff_prohibited = true;
  double interperson_tradeoff_score = 0.0;
  std::array<double, kCapacityDim> register_r_suffering_vector = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
};

[[nodiscard]] inline SurvivalMarginReport evaluate_survival_margin_profile(
    const SurvivalMarginInput& input) {
  SurvivalMarginReport rep;
  rep.firewall = evaluate_firewall(input.purpose);
  rep.scalar_interperson_tradeoff_prohibited = true;
  rep.interperson_tradeoff_score = 0.0;

  if (!rep.firewall.admitted) {
    rep.floor_status = "RefusedUnderSection36Firewall";
    for (std::size_t k = 0; k < kCapacityDim; ++k) {
      rep.dimensions[k].dimension_name = kCapacityNames[k];
    }
    return rep;
  }

  const double rho_rel = std::max(1.0, detail::sanitize_finite(input.relational_dependency_multiplier, 1.0));
  const double eta_hist = std::max(0.0, detail::sanitize_finite(input.historical_stress_depletion, 0.0));
  const double tau_st = std::max(0.0, detail::sanitize_finite(input.spacetime_urgency_factor, 0.0));
  const double ctx_mult = rho_rel * (1.0 + eta_hist) * (1.0 + tau_st);
  rep.context_multiplier = ctx_mult;

  bool mss_near_breach = false;
  bool core_breach = false;
  bool material_destitution_breach = false;

  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    DimensionMarginDiagnostic d;
    d.dimension_name = kCapacityNames[k];
    d.capacity = std::max(0.0, detail::sanitize_finite(input.capacity[k], 0.0));
    d.survival_floor = detail::positive_finite(input.survival_floor[k], 1.0);
    d.deprivation = std::max(0.0, detail::sanitize_finite(input.deprivation[k], 0.0));

    d.pre_margin = d.capacity - d.survival_floor;
    d.post_capacity = d.capacity - d.deprivation;
    d.post_margin = d.post_capacity - d.survival_floor;
    d.pre_existing_breach = (d.pre_margin <= 0.0);
    d.margin_breach = (d.post_margin <= 0.0);

    if (d.pre_margin > 0.0) {
      d.relative_margin_erosion = detail::clamp_finite(d.deprivation / d.pre_margin, 0.0, kDivergentVulnerabilityCap);
    } else {
      d.relative_margin_erosion = detail::clamp_finite(
          1.0 + (d.deprivation + std::fabs(d.pre_margin)) / d.survival_floor, 1.0, kDivergentVulnerabilityCap);
    }

    if (!d.margin_breach && d.pre_margin > 0.0) {
      // Exact scale-invariant continuous barrier integral + hyperbolic marginal slope:
      // for small shocks Delta x << pre_margin, both log(m0/m1) and Delta x / m1 equal Delta x / m0.
      const double log_barrier = std::log(d.pre_margin / d.post_margin);
      const double hyp_slope = d.deprivation / d.post_margin;
      const double raw_v = 0.5 * ctx_mult * (log_barrier + hyp_slope);
      d.barrier_vulnerability_index = detail::clamp_finite(raw_v, 0.0, kDivergentVulnerabilityCap);
      d.unbounded_marginal_divergence = false;
      d.breach_deficit = 0.0;
      d.normalized_breach_depth = 0.0;
    } else {
      // Survival floor breached: analytical barrier diverges (+infinity); report finite capped index
      // while explicitly signaling unbounded_marginal_divergence = true.
      d.unbounded_marginal_divergence = true;
      d.breach_deficit = std::max(0.0, d.survival_floor - d.post_capacity);
      d.normalized_breach_depth = detail::clamp_finite(d.breach_deficit / d.survival_floor, 0.0, 1.0e4);
      const double raw_div = ctx_mult * (1.0e4 + 1.0e4 * d.normalized_breach_depth +
                                         1.0e3 * (d.deprivation / d.survival_floor));
      d.barrier_vulnerability_index = detail::clamp_finite(raw_div, 1.0e4, kDivergentVulnerabilityCap);
      rep.floor_breach_count += 1;
      rep.breached_dimensions.push_back(d.dimension_name);
      if (k <= 3) core_breach = true;                  // bodily, subsistence, water_health, shelter
      if (k >= 1 && k <= 3) material_destitution_breach = true;
    }

    if ((k >= 1 && k <= 3) && d.post_margin > 0.0 && d.post_margin < 0.10 * d.survival_floor &&
        ctx_mult >= 1.3) {
      mss_near_breach = true;
    }

    rep.peak_relative_margin_erosion = std::max(rep.peak_relative_margin_erosion, d.relative_margin_erosion);
    rep.peak_vulnerability_index = std::max(rep.peak_vulnerability_index, d.barrier_vulnerability_index);

    // Bounded Register-R severity coordinate in [0, 10] preserving relative ordering & floor breach salience.
    if (d.margin_breach) {
      rep.register_r_suffering_vector[k] =
          detail::clamp_finite(7.5 + 2.5 * std::tanh(d.normalized_breach_depth + 0.25 * (ctx_mult - 1.0)), 7.5, 10.0);
    } else {
      rep.register_r_suffering_vector[k] =
          detail::clamp_finite(7.5 * (1.0 - std::exp(-0.55 * d.barrier_vulnerability_index)), 0.0, 7.499999);
    }

    rep.dimensions[k] = std::move(d);
  }

  rep.margin_breach = (rep.floor_breach_count > 0);
  rep.unbounded_marginal_divergence = rep.margin_breach;

  if (rep.margin_breach) {
    rep.floor_status = "SurvivalFloorBreach";
  } else if (rep.peak_relative_margin_erosion >= 0.50 || rep.peak_vulnerability_index >= 1.50) {
    rep.floor_status = "AcutePrecarity";
  } else if (rep.peak_relative_margin_erosion >= 0.15 || rep.peak_vulnerability_index >= 0.25) {
    rep.floor_status = "ElevatedStrain";
  } else {
    rep.floor_status = "IntactBuffer";
  }

  // Legal/evidentiary threshold context indicators:
  // Ireland v. UK (ECtHR 1978, §162): relative minimum severity conditioned on capacity & context.
  rep.crosses_ireland_v_uk_contextual_severity =
      rep.margin_breach || (rep.peak_vulnerability_index >= 1.50 && ctx_mult >= 1.50);
  // M.S.S. v. Belgium and Greece (ECtHR GC 2011, §§251-263): severe material deprivation of basic survival needs.
  rep.crosses_mss_material_destitution_threshold = material_destitution_breach || mss_near_breach;
  // IHL / IHRL non-derogable survival core (Common Art. 3, AP I Art. 54, ICESCR minimum core).
  rep.crosses_ihl_basic_survival_core = core_breach;

  return rep;
}

// Compile-time §3.6 firewall-enforced entrypoint: refuses prohibited PurposeMode at compile time!
template <PurposeMode Mode>
requires AdmissiblePurpose<Mode>
[[nodiscard]] inline SurvivalMarginReport evaluate_survival_margin_profile_checked(
    SurvivalMarginInput input) {
  [[maybe_unused]] constexpr AdmissiblePurposeGuard<Mode> guard{};
  input.purpose = Mode;
  return evaluate_survival_margin_profile(input);
}

// ============================================================================
// 2. Three-Register Observer Projection (R -> M) & Exact 5-Component
//    Epistemic Recognition Gap Decomposition
// ============================================================================

struct DebiasingIntervention {
  double contextual_evidence_annex_strength = 0.0;   // [0, 1]
  double survivor_testimony_weight = 0.0;            // [0, 1]
  double urban_encounter_distance_reduction = 0.0;   // [0, 1] (Paper 4E bridge)
  double disaggregated_tail_reporting = 0.0;         // [0, 1]
};

struct EpistemicBiasInput {
  PurposeMode purpose = PurposeMode::AuditEpistemicBias;

  // Register R first-person lived suffering profile S_i with upstream uncertainty bounds.
  std::array<double, kCapacityDim> lived_suffering_best = {6.0, 8.5, 7.5, 6.5, 4.0, 3.5, 5.0};
  std::array<double, kCapacityDim> lived_suffering_low = {5.0, 7.5, 6.5, 5.5, 3.0, 2.5, 4.0};
  std::array<double, kCapacityDim> lived_suffering_high = {7.0, 9.5, 8.5, 7.5, 5.0, 4.5, 6.0};
  bool use_explicit_intervals = false;
  double default_interval_half_width = 0.12;  // relative half-width when use_explicit_intervals=false

  // Observer j spacetime, relational, institutional, and cognitive/structural priors:
  double observer_spacetime_distance = 1.5;      // >= 0
  double observer_relational_distance = 1.5;     // >= 0
  double data_access_coverage = 0.70;            // (0, 1]
  double institutional_bandwidth = 0.65;         // (0, 1]
  double affected_population = 1000.0;           // N >= 1 (Slovic 2007 psychic numbing)
  double psychic_numbing_alpha = 0.22;           // alpha_numb in [0, 1]
  double chronic_baseline_exposure = 0.60;       // [0, 1]
  double observer_habituation = 0.55;            // [0, 1]
  double testimonial_credibility_discount = 0.30;  // Fricker 2007 in [0, 0.95]
  double readability_gap_discount = 0.25;          // Huang Paper X CRPD/atypical syntax in [0, 0.95]
  double scalar_averaging_reliance = 0.75;         // [0, 1]
  double population_tail_to_mean_ratio = 2.5;      // >= 1.0 (extreme tail vs aggregate mean)

  DebiasingIntervention intervention{};
};

struct EpistemicProjectionPass {
  std::array<double, kCapacityDim> lived_profile{};
  std::array<double, kCapacityDim> perceived_profile{};
  std::array<double, kCapacityDim> gap_vector{};

  // Exact 5-component telescoping loss vectors & scalar L1 magnitudes:
  //   [0] observational_blindness_loss
  //   [1] psychic_numbing_loss
  //   [2] baseline_normalization_loss
  //   [3] testimonial_readability_loss
  //   [4] scalar_averaging_erasure_loss
  std::array<double, 5> component_l1 = {0.0, 0.0, 0.0, 0.0, 0.0};
  std::array<double, 5> component_share = {0.0, 0.0, 0.0, 0.0, 0.0};

  double silent_miss_rate = 0.0;
  double psychic_numbing_factor = 1.0;
  double normalization_factor = 1.0;
  double testimonial_survival_factor = 1.0;

  double gap_l1 = 0.0;
  double gap_l2 = 0.0;
  double gap_linf = 0.0;
  double recognition_ratio = 1.0;
  double decomposition_conservation_residual = 0.0;
};

struct EpistemicBiasReport {
  FirewallDecision firewall;

  // Baseline observer projection (best + preserved upstream intervals [low, best, high])
  EpistemicProjectionPass baseline_best;
  std::array<Interval3, kCapacityDim> lived_intervals{};
  std::array<Interval3, kCapacityDim> perceived_intervals{};
  Interval3 gap_l1_interval{};
  Interval3 gap_l2_interval{};
  Interval3 recognition_ratio_interval{};

  // Debiased projection under intervention + exact intervention gain
  EpistemicProjectionPass debiased_best;
  Interval3 debiased_gap_l1_interval{};
  Interval3 debiased_recognition_ratio_interval{};
  double debiasing_gap_l1_reduction = 0.0;
  double debiasing_relative_gain = 0.0;
  std::array<double, 5> component_reduction_l1 = {0.0, 0.0, 0.0, 0.0, 0.0};

  bool interval_ordering_preserved = true;
};

namespace detail {

struct EffectiveObserverParams {
  double d_st = 0.0;
  double d_rel = 0.0;
  double data_access = 1.0;
  double bandwidth = 1.0;
  double population_n = 1.0;
  double alpha_numb = 0.0;
  double beta_norm = 0.0;
  double delta_cred = 0.0;
  double delta_read = 0.0;
  double theta_agg = 0.0;
  double tail_ratio = 1.0;
};

[[nodiscard]] inline EpistemicProjectionPass run_observer_projection_pass(
    const std::array<double, kCapacityDim>& s_r, const EffectiveObserverParams& p) {
  EpistemicProjectionPass out;
  out.lived_profile = s_r;

  // Stage 1: Observational Blindness / Silent-Miss Rate (data/access + spacetime/relational distance + bandwidth)
  const double access_eff = clamp_finite(p.data_access * (0.45 + 0.55 * p.bandwidth), 0.02, 1.0);
  const double dist_vis = std::exp(-0.22 * p.d_st - 0.28 * p.d_rel);
  const double visibility = clamp_finite(access_eff * dist_vis, 0.01, 1.0);
  out.silent_miss_rate = 1.0 - visibility;

  std::array<double, kCapacityDim> x1{};
  std::array<double, kCapacityDim> g1{};
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    x1[k] = visibility * s_r[k];
    g1[k] = s_r[k] - x1[k];
  }

  // Stage 2: Psychic-Numbing Scale Attenuation (Slovic 2007: sensitivity ~ N^{-alpha_numb})
  const double n_eff = std::max(1.0, p.population_n);
  const double f_numb = clamp_finite(std::pow(n_eff, -p.alpha_numb), 1.0e-4, 1.0);
  out.psychic_numbing_factor = f_numb;

  std::array<double, kCapacityDim> x2{};
  std::array<double, kCapacityDim> g2{};
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    x2[k] = f_numb * x1[k];
    g2[k] = x1[k] - x2[k];
  }

  // Stage 3: Baseline-Deprivation Normalization
  const double f_norm = clamp_finite(1.0 - p.beta_norm, 0.05, 1.0);
  out.normalization_factor = f_norm;

  std::array<double, kCapacityDim> x3{};
  std::array<double, kCapacityDim> g3{};
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    x3[k] = f_norm * x2[k];
    g3[k] = x2[k] - x3[k];
  }

  // Stage 4: Testimonial & Readability Discount (Fricker 2007 + Huang Paper X CRPD readability gap)
  const double f_test = clamp_finite((1.0 - p.delta_cred) * (1.0 - p.delta_read), 0.02, 1.0);
  out.testimonial_survival_factor = f_test;

  std::array<double, kCapacityDim> x4{};
  std::array<double, kCapacityDim> g4{};
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    x4[k] = f_test * x3[k];
    g4[k] = x3[k] - x4[k];
  }

  // Stage 5: Scalar Averaging Erasure (aggregate mean hiding extreme tail catastrophe)
  double mean_x4 = 0.0;
  for (double v : x4) mean_x4 += v;
  mean_x4 /= static_cast<double>(kCapacityDim);
  const double gamma_tail = 1.0 / std::max(1.0, p.tail_ratio);
  const double agg_mean = gamma_tail * mean_x4;

  std::array<double, kCapacityDim> x5{};
  std::array<double, kCapacityDim> g5{};
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    const double tail_excess = std::max(0.0, x4[k] - agg_mean);
    g5[k] = p.theta_agg * tail_excess;
    x5[k] = std::max(0.0, x4[k] - g5[k]);
  }

  out.perceived_profile = x5;
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    out.gap_vector[k] = s_r[k] - x5[k];
  }

  out.component_l1 = {l1_norm(g1), l1_norm(g2), l1_norm(g3), l1_norm(g4), l1_norm(g5)};
  out.gap_l1 = l1_norm(out.gap_vector);
  out.gap_l2 = l2_norm(out.gap_vector);
  out.gap_linf = linf_norm(out.gap_vector);

  const double sum_comp = out.component_l1[0] + out.component_l1[1] + out.component_l1[2] +
                          out.component_l1[3] + out.component_l1[4];
  out.decomposition_conservation_residual = std::fabs(sum_comp - out.gap_l1);

  if (out.gap_l1 > kNumericEps) {
    for (std::size_t m = 0; m < 5; ++m) {
      out.component_share[m] = out.component_l1[m] / out.gap_l1;
    }
  }

  const double lived_l1 = l1_norm(s_r);
  const double perc_l1 = l1_norm(x5);
  out.recognition_ratio = (lived_l1 > kNumericEps) ? clamp_finite(perc_l1 / lived_l1, 0.0, 1.0) : 1.0;

  return out;
}

}  // namespace detail

[[nodiscard]] inline EpistemicBiasReport analyze_epistemic_bias_observer(
    const EpistemicBiasInput& input) {
  EpistemicBiasReport rep;
  rep.firewall = evaluate_firewall(input.purpose);
  if (!rep.firewall.admitted) {
    return rep;
  }

  // Construct sanitized ordered [low, best, high] Register-R input vectors (Paper XI Prop. 2.2).
  std::array<double, kCapacityDim> s_low{};
  std::array<double, kCapacityDim> s_best{};
  std::array<double, kCapacityDim> s_high{};
  const double rel_hw = detail::clamp_finite(input.default_interval_half_width, 0.0, 0.90);

  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    const double best = std::max(0.0, detail::sanitize_finite(input.lived_suffering_best[k], 0.0));
    Interval3 iv;
    if (input.use_explicit_intervals) {
      const double lo = std::max(0.0, detail::sanitize_finite(input.lived_suffering_low[k], best));
      const double hi = std::max(0.0, detail::sanitize_finite(input.lived_suffering_high[k], best));
      iv = make_interval(lo, best, hi);
    } else {
      iv = make_interval(best * (1.0 - rel_hw), best, best * (1.0 + rel_hw));
    }
    rep.lived_intervals[k] = iv;
    s_low[k] = iv.low;
    s_best[k] = iv.best;
    s_high[k] = iv.high;
  }

  detail::EffectiveObserverParams base_p;
  base_p.d_st = std::max(0.0, detail::sanitize_finite(input.observer_spacetime_distance, 0.0));
  base_p.d_rel = std::max(0.0, detail::sanitize_finite(input.observer_relational_distance, 0.0));
  base_p.data_access = detail::clamp_finite(input.data_access_coverage, 0.02, 1.0);
  base_p.bandwidth = detail::clamp_finite(input.institutional_bandwidth, 0.05, 1.0);
  base_p.population_n = std::max(1.0, detail::sanitize_finite(input.affected_population, 1.0));
  base_p.alpha_numb = detail::clamp_finite(input.psychic_numbing_alpha, 0.0, 1.0);
  const double chronic = detail::clamp_finite(input.chronic_baseline_exposure, 0.0, 1.0);
  const double habit = detail::clamp_finite(input.observer_habituation, 0.0, 1.0);
  base_p.beta_norm = detail::clamp_finite(chronic * habit, 0.0, 0.95);
  base_p.delta_cred = detail::clamp_finite(input.testimonial_credibility_discount, 0.0, 0.95);
  base_p.delta_read = detail::clamp_finite(input.readability_gap_discount, 0.0, 0.95);
  base_p.theta_agg = detail::clamp_finite(input.scalar_averaging_reliance, 0.0, 1.0);
  base_p.tail_ratio = std::max(1.0, detail::sanitize_finite(input.population_tail_to_mean_ratio, 1.0));

  const auto pass_low = detail::run_observer_projection_pass(s_low, base_p);
  const auto pass_best = detail::run_observer_projection_pass(s_best, base_p);
  const auto pass_high = detail::run_observer_projection_pass(s_high, base_p);

  rep.baseline_best = pass_best;
  bool ordered = true;
  for (std::size_t k = 0; k < kCapacityDim; ++k) {
    if (!(pass_low.perceived_profile[k] <= pass_best.perceived_profile[k] + 1.0e-12 &&
          pass_best.perceived_profile[k] <= pass_high.perceived_profile[k] + 1.0e-12)) {
      ordered = false;
    }
    rep.perceived_intervals[k] =
        make_interval(pass_low.perceived_profile[k], pass_best.perceived_profile[k], pass_high.perceived_profile[k]);
  }
  rep.gap_l1_interval = make_interval(pass_low.gap_l1, pass_best.gap_l1, pass_high.gap_l1);
  rep.gap_l2_interval = make_interval(pass_low.gap_l2, pass_best.gap_l2, pass_high.gap_l2);
  rep.recognition_ratio_interval =
      make_interval(pass_low.recognition_ratio, pass_best.recognition_ratio, pass_high.recognition_ratio);

  // Apply Debiasing Intervention:
  const double annex = detail::clamp_finite(input.intervention.contextual_evidence_annex_strength, 0.0, 1.0);
  const double testimony = detail::clamp_finite(input.intervention.survivor_testimony_weight, 0.0, 1.0);
  const double urban_red = detail::clamp_finite(input.intervention.urban_encounter_distance_reduction, 0.0, 1.0);
  const double disagg = detail::clamp_finite(input.intervention.disaggregated_tail_reporting, 0.0, 1.0);

  detail::EffectiveObserverParams deb_p = base_p;
  deb_p.d_st = std::max(0.0, base_p.d_st * (1.0 - 0.75 * urban_red));
  deb_p.d_rel = std::max(0.0, base_p.d_rel * (1.0 - 0.80 * urban_red - 0.15 * testimony));
  deb_p.data_access = detail::clamp_finite(
      base_p.data_access + (1.0 - base_p.data_access) * (0.60 * annex + 0.25 * disagg),
      base_p.data_access, 1.0);
  deb_p.bandwidth = detail::clamp_finite(
      base_p.bandwidth + (1.0 - base_p.bandwidth) * (0.60 * annex + 0.25 * disagg),
      base_p.bandwidth, 1.0);
  deb_p.alpha_numb = std::max(0.0, base_p.alpha_numb * (1.0 - 0.70 * disagg - 0.30 * testimony));
  deb_p.beta_norm = std::max(0.0, base_p.beta_norm * (1.0 - 0.75 * annex - 0.15 * urban_red));
  deb_p.delta_cred = std::max(0.0, base_p.delta_cred * (1.0 - 0.80 * testimony - 0.10 * annex));
  deb_p.delta_read = std::max(0.0, base_p.delta_read * (1.0 - 0.85 * testimony - 0.10 * annex));
  deb_p.theta_agg = std::max(0.0, base_p.theta_agg * (1.0 - 0.70 * disagg - 0.25 * annex));
  deb_p.tail_ratio = 1.0 + (base_p.tail_ratio - 1.0) * (1.0 - 0.75 * disagg);

  const auto deb_low = detail::run_observer_projection_pass(s_low, deb_p);
  const auto deb_best = detail::run_observer_projection_pass(s_best, deb_p);
  const auto deb_high = detail::run_observer_projection_pass(s_high, deb_p);

  rep.debiased_best = deb_best;
  rep.debiased_gap_l1_interval = make_interval(deb_low.gap_l1, deb_best.gap_l1, deb_high.gap_l1);
  rep.debiased_recognition_ratio_interval =
      make_interval(deb_low.recognition_ratio, deb_best.recognition_ratio, deb_high.recognition_ratio);

  rep.debiasing_gap_l1_reduction = std::max(0.0, pass_best.gap_l1 - deb_best.gap_l1);
  rep.debiasing_relative_gain = (pass_best.gap_l1 > kNumericEps)
                                    ? detail::clamp_finite(rep.debiasing_gap_l1_reduction / pass_best.gap_l1, 0.0, 1.0)
                                    : 0.0;
  for (std::size_t m = 0; m < 5; ++m) {
    rep.component_reduction_l1[m] = pass_best.component_l1[m] - deb_best.component_l1[m];
  }
  rep.interval_ordering_preserved = ordered;

  return rep;
}

// ============================================================================
// 3. Causal 2-Complex / Spinfoam Compound-Harm Propagation &
//    Forman-Ricci Survival-Corridor Bottlenecks
// ============================================================================

struct LifelineNode {
  std::string id;
  std::string category;  // power, water, clinic, food_corridor, shelter, transit
  double population_served = 1000.0;
  double node_weight = 1.0;
  double redundancy_reserve = 0.2;
  double initial_shock = 0.0;
};

struct LifelineEdge {
  std::size_t u = 0;
  std::size_t v = 0;
  double capacity = 100.0;
  double weight = 1.0;
  double dependency_coupling = 0.35;
};

enum class FaceRole : std::uint8_t {
  CompoundFailureCascade = 0,
  RedundancyLoop = 1,
};

struct CompoundDependencyFace {
  std::string face_id;
  FaceRole role = FaceRole::CompoundFailureCascade;
  std::vector<std::size_t> edge_indices;      // boundary edges incident to this 2-cell
  std::vector<std::size_t> trigger_vertices;  // vertices whose joint degradation activates compound cascade
  std::size_t target_vertex = 0;              // civilian lifeline node suffering reverberating collapse
  double face_weight = 1.0;
  double synergy_coupling = 0.55;
  double irreversibility_rate = 0.35;
};

struct CompoundHarmInput {
  PurposeMode purpose = PurposeMode::ProtectSurvivalFloor;
  std::vector<LifelineNode> nodes;
  std::vector<LifelineEdge> edges;
  std::vector<CompoundDependencyFace> faces;
  std::size_t source_node = 0;
  std::size_t sink_node = 0;
  std::size_t cascade_steps = 8;

  // 2-cell procedural holonomy parameters (disrupt-before-evacuate vs evacuate-before-disrupt)
  double evacuation_protection_fraction = 0.65;
  double acute_irreversible_mortality_rate = 0.30;
};

struct EdgeCurvatureReport {
  std::size_t edge_index = 0;
  std::size_t u = 0;
  std::size_t v = 0;
  double graph_forman_ricci = 0.0;
  double augmented_forman_ricci = 0.0;
  bool is_negative_bottleneck = false;
  bool in_survival_min_cut = false;
};

struct ProtectionPriorityItem {
  std::size_t node_index = 0;
  std::string node_id;
  std::string category;
  double node_forman_ricci = 0.0;
  double final_impairment = 0.0;
  double protection_priority_score = 0.0;
};

struct CompoundHarmReport {
  FirewallDecision firewall;
  bool valid_complex = true;

  // (a) Augmented Forman-Ricci curvature
  std::vector<EdgeCurvatureReport> edge_curvatures;
  std::vector<double> node_curvatures;
  double min_edge_curvature = 0.0;
  std::size_t most_negative_bottleneck_edge = 0;
  std::size_t negative_bottleneck_edge_count = 0;

  // (b) Reverberating cascade amplification
  double direct_primary_harm = 0.0;
  double edge_only_cascade_harm = 0.0;
  double total_compound_harm = 0.0;
  double indirect_reverberating_harm = 0.0;
  double compound_two_cell_excess = 0.0;
  double reverberating_amplification_ratio = 1.0;
  std::vector<double> final_node_impairments;
  std::vector<double> trajectory_total_harm;

  // (c) 2-cell procedural holonomy (AP I Art. 57 precaution order sensitivity)
  double path_disrupt_then_evacuate_harm = 0.0;
  double path_evacuate_then_disrupt_harm = 0.0;
  double procedural_holonomy_gap = 0.0;
  bool identical_terminal_infrastructure_damage = true;
  bool order_sensitivity_detected = false;

  // (d) Survival-corridor minimum cut & AP I Art. 54/57 humanitarian protection priority
  double survival_corridor_min_cut_capacity = 0.0;
  std::vector<std::size_t> min_cut_edge_indices;
  std::vector<ProtectionPriorityItem> protection_priority_ranking;
};

// Canonical EWIPA urban civilian lifeline 2-complex fixture (power, water, central hospital,
// neighborhood clinics, food corridor, displacement shelter) with single-point power-water bridge.
[[nodiscard]] inline CompoundHarmInput canonical_ewipa_lifeline_complex(
    PurposeMode purpose = PurposeMode::ProtectSurvivalFloor) {
  CompoundHarmInput in;
  in.purpose = purpose;
  in.nodes = {
      {"power_substation", "power", 12000.0, 1.0, 0.10, 0.85},
      {"water_pumping_hub", "water", 15000.0, 1.0, 0.10, 0.75},
      {"central_hospital", "clinic", 18000.0, 1.0, 0.15, 0.10},
      {"pediatric_clinic", "clinic", 8000.0, 1.0, 0.10, 0.00},
      {"food_supply_depot", "food_corridor", 14000.0, 1.0, 0.25, 0.05},
      {"displacement_shelter", "shelter", 11000.0, 1.0, 0.15, 0.00},
      {"municipal_transit_link", "transit", 9000.0, 1.0, 0.30, 0.00},
  };
  // Note: Edge 0 (power_substation -> water_pumping_hub) is a high-degree single-point bridge
  // with zero backup loop faces, giving strongly negative Forman-Ricci curvature!
  // Meanwhile shelter/food/transit share a local backup redundancy triangle (edges 5, 6, 7).
  in.edges = {
      {0, 1, 80.0, 1.0, 0.45},   // 0: power -> water (critical single-point bottleneck!)
      {0, 4, 95.0, 1.0, 0.25},   // 1: power -> food cold-chain
      {0, 6, 90.0, 1.0, 0.20},   // 2: power -> transit signals
      {1, 2, 70.0, 1.0, 0.45},   // 3: water -> central hospital
      {1, 3, 60.0, 1.0, 0.40},   // 4: water -> pediatric clinic
      {2, 3, 75.0, 1.0, 0.35},   // 5: central hospital -> pediatric clinic
      {2, 5, 85.0, 1.0, 0.30},   // 6: central hospital -> shelter triage
      {4, 5, 110.0, 1.0, 0.25},  // 7: food depot -> shelter
      {4, 6, 100.0, 1.0, 0.20},  // 8: food depot -> transit
      {6, 5, 105.0, 1.0, 0.20},  // 9: transit -> shelter (closes backup triangle {4,5,6})
  };
  in.faces = {
      // Compound 2-cell 1: Power outage AND water pump failure -> hospital collapse & epidemic surge
      {"face_power_water_hospital_collapse",
       FaceRole::CompoundFailureCascade,
       {0, 3},
       {0, 1},
       2,
       1.0,
       0.65,
       0.45},
      // Compound 2-cell 2: Water failure AND hospital overload -> pediatric clinic epidemic cascade
      {"face_water_hospital_pediatric_cascade",
       FaceRole::CompoundFailureCascade,
       {3, 4, 5},
       {1, 2},
       3,
       1.0,
       0.55,
       0.40},
      // Compound 2-cell 3: Hospital collapse AND food disruption -> shelter survival crisis
      {"face_hospital_food_shelter_crisis",
       FaceRole::CompoundFailureCascade,
       {6, 7},
       {2, 4},
       5,
       1.0,
       0.50,
       0.35},
      // Redundancy loop 2-cell: food-transit-shelter triangle provides local logistics redundancy
      {"face_food_transit_shelter_backup_loop",
       FaceRole::RedundancyLoop,
       {7, 8, 9},
       {},
       5,
       1.0,
       0.0,
       0.0},
  };
  in.source_node = 0;
  in.sink_node = 5;
  in.cascade_steps = 8;
  in.evacuation_protection_fraction = 0.65;
  in.acute_irreversible_mortality_rate = 0.30;
  return in;
}

namespace detail {

[[nodiscard]] inline std::pair<double, std::vector<std::size_t>> edmonds_karp_min_cut(
    std::size_t n_nodes, const std::vector<LifelineEdge>& edges, std::size_t source, std::size_t sink) {
  if (n_nodes == 0 || source >= n_nodes || sink >= n_nodes || source == sink) {
    return {0.0, {}};
  }
  struct ResEdge {
    std::size_t to = 0;
    std::size_t rev = 0;
    double cap = 0.0;
  };
  std::vector<std::vector<ResEdge>> adj(n_nodes);
  auto add_edge = [&](std::size_t u, std::size_t v, double c) {
    const std::size_t iu = adj[u].size();
    const std::size_t iv = adj[v].size();
    adj[u].push_back(ResEdge{v, iv, c});
    adj[v].push_back(ResEdge{u, iu, 0.0});
  };
  for (const auto& e : edges) {
    if (e.u < n_nodes && e.v < n_nodes && e.u != e.v) {
      const double cap = positive_finite(e.capacity, 0.0);
      // Undirected corridor connectivity: allow bidirectional flow of capacity cap
      add_edge(e.u, e.v, cap);
      add_edge(e.v, e.u, cap);
    }
  }

  double max_flow = 0.0;
  while (true) {
    std::vector<int> parent_node(n_nodes, -1);
    std::vector<std::size_t> parent_edge(n_nodes, 0);
    std::queue<std::size_t> q;
    q.push(source);
    parent_node[source] = static_cast<int>(source);
    while (!q.empty() && parent_node[sink] == -1) {
      const std::size_t u = q.front();
      q.pop();
      for (std::size_t ei = 0; ei < adj[u].size(); ++ei) {
        const auto& re = adj[u][ei];
        if (parent_node[re.to] == -1 && re.cap > 1.0e-12) {
          parent_node[re.to] = static_cast<int>(u);
          parent_edge[re.to] = ei;
          q.push(re.to);
        }
      }
    }
    if (parent_node[sink] == -1) break;
    double push = std::numeric_limits<double>::infinity();
    for (std::size_t cur = sink; cur != source; cur = static_cast<std::size_t>(parent_node[cur])) {
      const std::size_t prev = static_cast<std::size_t>(parent_node[cur]);
      push = std::min(push, adj[prev][parent_edge[cur]].cap);
    }
    if (!std::isfinite(push) || push <= 1.0e-12) break;
    for (std::size_t cur = sink; cur != source; cur = static_cast<std::size_t>(parent_node[cur])) {
      const std::size_t prev = static_cast<std::size_t>(parent_node[cur]);
      const std::size_t ei = parent_edge[cur];
      const std::size_t rev = adj[prev][ei].rev;
      adj[prev][ei].cap -= push;
      adj[cur][rev].cap += push;
    }
    max_flow += push;
  }

  // BFS in residual graph from source to obtain S-side of minimum cut.
  std::vector<bool> reachable(n_nodes, false);
  std::queue<std::size_t> q;
  q.push(source);
  reachable[source] = true;
  while (!q.empty()) {
    const std::size_t u = q.front();
    q.pop();
    for (const auto& re : adj[u]) {
      if (!reachable[re.to] && re.cap > 1.0e-12) {
        reachable[re.to] = true;
        q.push(re.to);
      }
    }
  }

  std::vector<std::size_t> cut_edges;
  for (std::size_t i = 0; i < edges.size(); ++i) {
    const auto& e = edges[i];
    if (e.u < n_nodes && e.v < n_nodes && reachable[e.u] != reachable[e.v]) {
      cut_edges.push_back(i);
    }
  }
  return {sanitize_finite(max_flow, 0.0), std::move(cut_edges)};
}

}  // namespace detail

[[nodiscard]] inline CompoundHarmReport analyze_compound_harm_complex(
    const CompoundHarmInput& input) {
  CompoundHarmReport rep;
  rep.firewall = evaluate_firewall(input.purpose);
  if (!rep.firewall.admitted) {
    // §3.6 Firewall: NEVER emit bottlenecks, min-cuts, or targetable node rankings under prohibited modes!
    rep.valid_complex = false;
    return rep;
  }

  const std::size_t n = input.nodes.size();
  const std::size_t m = input.edges.size();
  if (n == 0) {
    rep.valid_complex = false;
    return rep;
  }

  // Validate edge vertex indices.
  for (const auto& e : input.edges) {
    if (e.u >= n || e.v >= n || e.u == e.v) {
      rep.valid_complex = false;
      return rep;
    }
  }

  // Build vertex -> incident edges and edge -> incident redundancy faces maps.
  std::vector<std::vector<std::size_t>> inc_edges(n);
  for (std::size_t ei = 0; ei < m; ++ei) {
    inc_edges[input.edges[ei].u].push_back(ei);
    inc_edges[input.edges[ei].v].push_back(ei);
  }

  std::vector<std::vector<std::size_t>> edge_redundancy_faces(m);
  for (std::size_t fi = 0; fi < input.faces.size(); ++fi) {
    const auto& f = input.faces[fi];
    if (f.role != FaceRole::RedundancyLoop) continue;
    for (std::size_t ei : f.edge_indices) {
      if (ei < m) edge_redundancy_faces[ei].push_back(fi);
    }
  }

  auto shared_redundancy_faces = [&](std::size_t e1, std::size_t e2) -> std::vector<std::size_t> {
    std::vector<std::size_t> shared;
    for (std::size_t f1 : edge_redundancy_faces[e1]) {
      for (std::size_t f2 : edge_redundancy_faces[e2]) {
        if (f1 == f2) shared.push_back(f1);
      }
    }
    return shared;
  };

  // (a) Exact Forman-Ricci curvature on graph 1-skeleton and augmented 2-complex (Forman 2003).
  rep.edge_curvatures.resize(m);
  rep.node_curvatures.assign(n, 0.0);
  rep.min_edge_curvature = std::numeric_limits<double>::infinity();

  for (std::size_t ei = 0; ei < m; ++ei) {
    const auto& e = input.edges[ei];
    const double w_e = detail::positive_finite(e.weight, 1.0);
    const double w_u = detail::positive_finite(input.nodes[e.u].node_weight, 1.0);
    const double w_v = detail::positive_finite(input.nodes[e.v].node_weight, 1.0);

    // Graph (1-skeleton) Forman-Ricci curvature:
    double graph_parallel_sum = 0.0;
    for (std::size_t nb : inc_edges[e.u]) {
      if (nb == ei) continue;
      const double w_nb = detail::positive_finite(input.edges[nb].weight, 1.0);
      graph_parallel_sum += w_u / std::sqrt(w_e * w_nb);
    }
    for (std::size_t nb : inc_edges[e.v]) {
      if (nb == ei) continue;
      const double w_nb = detail::positive_finite(input.edges[nb].weight, 1.0);
      graph_parallel_sum += w_v / std::sqrt(w_e * w_nb);
    }
    const double f_graph = w_e * ((w_u / w_e) + (w_v / w_e) - graph_parallel_sum);

    // Augmented 2-complex Forman-Ricci curvature incorporating RedundancyLoop 2-cells:
    double face_contrib = 0.0;
    for (std::size_t fi : edge_redundancy_faces[ei]) {
      const double w_f = detail::positive_finite(input.faces[fi].face_weight, 1.0);
      face_contrib += w_e / w_f;
    }

    double aug_parallel_sum = 0.0;
    auto accum_parallel = [&](std::size_t shared_v, double w_shared_v) {
      for (std::size_t nb : inc_edges[shared_v]) {
        if (nb == ei) continue;
        const double w_nb = detail::positive_finite(input.edges[nb].weight, 1.0);
        const auto sh = shared_redundancy_faces(ei, nb);
        double face_term = 0.0;
        for (std::size_t fi : sh) {
          const double w_f = detail::positive_finite(input.faces[fi].face_weight, 1.0);
          face_term += std::sqrt(w_e * w_nb) / w_f;
        }
        const double vertex_term = w_shared_v / std::sqrt(w_e * w_nb);
        aug_parallel_sum += std::fabs(face_term - vertex_term);
      }
    };
    accum_parallel(e.u, w_u);
    accum_parallel(e.v, w_v);

    const double f_aug = w_e * (face_contrib + (w_u / w_e) + (w_v / w_e) - aug_parallel_sum);

    EdgeCurvatureReport ecr;
    ecr.edge_index = ei;
    ecr.u = e.u;
    ecr.v = e.v;
    ecr.graph_forman_ricci = detail::sanitize_finite(f_graph, 0.0);
    ecr.augmented_forman_ricci = detail::sanitize_finite(f_aug, 0.0);
    ecr.is_negative_bottleneck = (ecr.augmented_forman_ricci < 0.0);
    if (ecr.is_negative_bottleneck) rep.negative_bottleneck_edge_count += 1;
    if (ecr.augmented_forman_ricci < rep.min_edge_curvature) {
      rep.min_edge_curvature = ecr.augmented_forman_ricci;
      rep.most_negative_bottleneck_edge = ei;
    }
    rep.edge_curvatures[ei] = ecr;
  }
  if (m == 0) rep.min_edge_curvature = 0.0;

  for (std::size_t v = 0; v < n; ++v) {
    if (inc_edges[v].empty()) {
      rep.node_curvatures[v] = 0.0;
    } else {
      double s = 0.0;
      for (std::size_t ei : inc_edges[v]) s += rep.edge_curvatures[ei].augmented_forman_ricci;
      rep.node_curvatures[v] = s / static_cast<double>(inc_edges[v].size());
    }
  }

  // (b) Reverberating Cascade Propagation (1-skeleton only vs full 2-complex):
  const std::size_t steps = std::clamp<std::size_t>(input.cascade_steps, 1, 100);
  auto run_cascade = [&](bool include_two_cells) -> std::pair<std::vector<double>, std::vector<double>> {
    std::vector<double> d(n, 0.0);
    std::vector<double> irrev(n, 0.0);
    for (std::size_t v = 0; v < n; ++v) {
      d[v] = detail::clamp_finite(input.nodes[v].initial_shock, 0.0, 1.0);
      // Direct physical damage to struck lifeline infrastructure persists until explicit reconstruction.
      irrev[v] = 0.75 * d[v];
    }
    std::vector<double> traj;
    traj.reserve(steps + 1);
    auto total_harm_now = [&]() {
      double h = 0.0;
      for (std::size_t v = 0; v < n; ++v) {
        h += std::max(0.0, detail::sanitize_finite(input.nodes[v].population_served, 0.0)) * d[v];
      }
      return h;
    };
    traj.push_back(total_harm_now());

    for (std::size_t t = 0; t < steps; ++t) {
      std::vector<double> edge_in(n, 0.0);
      for (const auto& e : input.edges) {
        const double coup = detail::clamp_finite(e.dependency_coupling, 0.0, 1.0);
        edge_in[e.v] += coup * d[e.u];
      }
      std::vector<double> face_in(n, 0.0);
      if (include_two_cells) {
        for (const auto& f : input.faces) {
          if (f.role != FaceRole::CompoundFailureCascade) continue;
          if (f.target_vertex >= n || f.trigger_vertices.empty()) continue;
          double conj = 1.0;
          for (std::size_t tv : f.trigger_vertices) {
            if (tv >= n) {
              conj = 0.0;
              break;
            }
            conj *= d[tv];
          }
          const double syn = std::max(0.0, detail::sanitize_finite(f.synergy_coupling, 0.0));
          const double ir_rate = detail::clamp_finite(f.irreversibility_rate, 0.0, 1.0);
          const double surge = syn * conj;
          face_in[f.target_vertex] += surge;
          irrev[f.target_vertex] = std::min(1.0, std::max(irrev[f.target_vertex], ir_rate * surge));
        }
      }

      std::vector<double> next_d(n, 0.0);
      for (std::size_t v = 0; v < n; ++v) {
        const double res = std::max(0.0, detail::sanitize_finite(input.nodes[v].redundancy_reserve, 0.0));
        // Routine single-mode maintenance + local reserve buffering can partially absorb 1-cell spillover,
        // whereas 2-cell compound failures (power AND water loss) overwhelm reserves and lock irreversibility.
        const double damp = 0.10 + 0.25 * (res / (1.0 + res));
        const double retained = (1.0 - damp) * d[v];
        const double val = std::max(irrev[v], retained + 0.20 * edge_in[v] + face_in[v]);
        next_d[v] = detail::clamp_finite(val, 0.0, 1.0);
      }
      d = std::move(next_d);
      traj.push_back(total_harm_now());
    }
    return {std::move(d), std::move(traj)};
  };

  const auto [edge_d, edge_traj] = run_cascade(false);
  const auto [full_d, full_traj] = run_cascade(true);
  rep.direct_primary_harm = full_traj.front();
  rep.edge_only_cascade_harm = edge_traj.back();
  rep.total_compound_harm = full_traj.back();
  rep.indirect_reverberating_harm = std::max(0.0, rep.total_compound_harm - rep.direct_primary_harm);
  rep.compound_two_cell_excess = std::max(0.0, rep.total_compound_harm - rep.edge_only_cascade_harm);
  rep.reverberating_amplification_ratio =
      (rep.direct_primary_harm > kNumericEps)
          ? detail::clamp_finite(rep.total_compound_harm / rep.direct_primary_harm, 1.0, kDivergentVulnerabilityCap)
          : 1.0;
  rep.final_node_impairments = full_d;
  rep.trajectory_total_harm = full_traj;

  // (c) 2-Cell Procedural Holonomy (Disrupt-then-Evacuate vs Evacuate-then-Disrupt):
  // Physical terminal damage vector full_d is identical along both paths, while irreversible
  // civilian harm differs strictly when evacuation precedes rather than follows shock!
  const double evac_frac = detail::clamp_finite(input.evacuation_protection_fraction, 0.0, 0.95);
  const double acute_irrev = detail::clamp_finite(input.acute_irreversible_mortality_rate, 0.0, 1.0);
  double harm_a = 0.0;  // Disrupt first -> acute irreversible loss on 100% exposed -> evacuate remainder
  double harm_b = 0.0;  // Evacuate first (protects evac_frac) -> disrupt -> acute loss on (1 - evac_frac) exposed
  for (std::size_t v = 0; v < n; ++v) {
    const double pop = std::max(0.0, detail::sanitize_finite(input.nodes[v].population_served, 0.0));
    const double sev = full_d[v];
    const double immediate_irrev_a = pop * sev * acute_irrev;
    const double residual_after_late_evac = pop * (1.0 - acute_irrev) * (1.0 - 0.50 * evac_frac) * sev * 0.25;
    harm_a += immediate_irrev_a + residual_after_late_evac;

    const double protected_exposure = 1.0 - evac_frac;
    const double immediate_irrev_b = pop * protected_exposure * sev * acute_irrev;
    const double residual_after_early_evac = pop * protected_exposure * (1.0 - acute_irrev) * sev * 0.25;
    harm_b += immediate_irrev_b + residual_after_early_evac;
  }
  rep.path_disrupt_then_evacuate_harm = detail::sanitize_finite(harm_a, 0.0);
  rep.path_evacuate_then_disrupt_harm = detail::sanitize_finite(harm_b, 0.0);
  rep.procedural_holonomy_gap = detail::sanitize_finite(harm_a - harm_b, 0.0);
  rep.identical_terminal_infrastructure_damage = true;
  rep.order_sensitivity_detected = (std::fabs(rep.procedural_holonomy_gap) > 1.0e-9);

  // (d) Survival-Corridor Minimum Cut & Humanitarian Protection Priority:
  const std::size_t src = std::min(input.source_node, n - 1);
  const std::size_t snk = (input.sink_node < n && input.sink_node != src) ? input.sink_node : (n - 1);
  const auto [min_cut_cap, cut_edges] = detail::edmonds_karp_min_cut(n, input.edges, src, snk);
  rep.survival_corridor_min_cut_capacity = min_cut_cap;
  rep.min_cut_edge_indices = cut_edges;

  std::vector<bool> node_on_cut(n, false);
  for (std::size_t ei : cut_edges) {
    if (ei < m) {
      rep.edge_curvatures[ei].in_survival_min_cut = true;
      node_on_cut[input.edges[ei].u] = true;
      node_on_cut[input.edges[ei].v] = true;
    }
  }

  std::vector<double> trigger_weight(n, 0.0);
  for (const auto& f : input.faces) {
    if (f.role != FaceRole::CompoundFailureCascade) continue;
    const double syn = std::max(0.0, detail::sanitize_finite(f.synergy_coupling, 0.0));
    for (std::size_t tv : f.trigger_vertices) {
      if (tv < n) trigger_weight[tv] += syn;
    }
  }

  rep.protection_priority_ranking.reserve(n);
  for (std::size_t v = 0; v < n; ++v) {
    const double neg_curv = std::max(0.0, -rep.node_curvatures[v]);
    const double cut_bonus = node_on_cut[v] ? 2.0 : 0.0;
    const double pop_scale = std::log10(10.0 + std::max(0.0, input.nodes[v].population_served));
    const double score = (1.0 + neg_curv + cut_bonus + 2.5 * trigger_weight[v]) *
                         (0.5 + full_d[v]) * pop_scale;
    rep.protection_priority_ranking.push_back(ProtectionPriorityItem{
        v,
        input.nodes[v].id,
        input.nodes[v].category,
        rep.node_curvatures[v],
        full_d[v],
        detail::sanitize_finite(score, 0.0),
    });
  }
  std::sort(rep.protection_priority_ranking.begin(), rep.protection_priority_ranking.end(),
            [](const ProtectionPriorityItem& a, const ProtectionPriorityItem& b) {
              if (a.protection_priority_score != b.protection_priority_score) {
                return a.protection_priority_score > b.protection_priority_score;
              }
              return a.node_index < b.node_index;
            });

  return rep;
}

// ============================================================================
// 4. Regional-Historical-Relational Meta-Legislation, VCLT Art. 33 Gluing,
//    Exact Cech H^1 Judicial Holonomy & Standard Legislative Process Audit
// ============================================================================

struct LegalForumSpacetime {
  std::string forum_id;
  std::string legal_family;         // ICJ_IHL, Civil_Law, Common_Law, Pluralist_Customary
  std::string authentic_language;   // EN, FR, ZH, AR, ES (VCLT Art. 33)
  double survival_floor_commitment = 0.90;  // [0, 1]
  double procedural_coordinate = 0.0;       // local doctrinal / remedial syntax axis
  std::array<double, 3> vclt_semantic_profile = {0.0, 0.0, 0.0};
  double social_fact_autonomy = 0.50;       // [0, 1] thickness of non-juridified social/care norms
  double historical_context_distance = 0.30;  // [0, 1] distance from drafter's historical baseline
};

struct ForumOverlapEdge {
  std::size_t u = 0;
  std::size_t v = 0;
  // Intrinsic VCLT Art. 33 / cross-forum statutory translation twist along (u -> v)
  double statutory_translation_twist = 0.0;
};

struct LegislativeProcessGates {
  bool ria_completed = true;
  bool victim_consultation_completed = true;
  bool competence_check_passed = true;
  bool proportionality_verified = true;
  bool sunset_review_clause_present = true;
  bool section_3_5_third_party_effects_audited = true;
};

struct MetaLegislationInput {
  PurposeMode purpose = PurposeMode::EvidentiaryContextAnnex;
  std::vector<LegalForumSpacetime> forums;
  std::vector<ForumOverlapEdge> overlaps;
  double universal_floor_invariant_target = 0.95;  // D_floor target in (0, 1]
  double meta_quotient_reconciliation_strength = 1.0;  // [0, 1]: 1.0 = full [~]_{~'} + VCLT Art. 33(4) teleological glue
  LegislativeProcessGates process_gates{};
};

struct ArchitectureEvaluation {
  double cech_h1_max_cycle_holonomy = 0.0;
  double cech_h1_harmonic_norm = 0.0;
  bool is_globally_gluable = false;
  double min_survival_floor_preservation = 0.0;
  double mean_survival_floor_preservation = 0.0;
  double subsidiarity_flexibility_index = 0.0;
  double anti_juridification_compatibility = 0.0;
};

struct ProcessGateAudit {
  std::size_t gates_passed = 0;
  std::size_t gates_total = 6;
  bool all_gates_passed = false;
  bool section_3_5_compliant = false;
  std::vector<std::string> missing_gates;
  std::string section_3_5_citation = kNeutralitySection35Citation;
};

struct MetaLegislationReport {
  FirewallDecision firewall;
  bool valid_site = true;

  ArchitectureEvaluation naive_uniform;
  ArchitectureEvaluation second_order_meta;

  double h1_obstruction_reduction = 0.0;
  double survival_floor_gain = 0.0;
  double subsidiarity_gain = 0.0;
  double anti_juridification_gain = 0.0;
  bool meta_dominates_naive = false;

  ProcessGateAudit process_audit;
  bool ready_for_enactment = false;
};

[[nodiscard]] inline MetaLegislationInput canonical_four_forum_humanitarian_site(
    PurposeMode purpose = PurposeMode::EvidentiaryContextAnnex) {
  MetaLegislationInput in;
  in.purpose = purpose;
  in.forums = {
      {"ICJ_IHL", "ICJ_IHL", "EN", 0.96, 0.00, {0.10, 0.15, 0.10}, 0.35, 0.10},
      {"Civil_Law_Europe", "Civil_Law", "FR", 0.94, 0.45, {0.22, 0.30, 0.25}, 0.45, 0.25},
      {"Common_Law_Regional", "Common_Law", "EN", 0.92, -0.40, {0.35, 0.20, 0.40}, 0.50, 0.35},
      {"Pluralist_Global_South", "Pluralist_Customary", "AR", 0.95, 0.85, {0.65, 0.70, 0.55}, 0.88, 0.78},
  };
  // 4-forum cycle nerve with non-trivial VCLT Art. 33 / doctrinal twist under naive uniform transplantation:
  in.overlaps = {
      {0, 1, 0.18},
      {1, 2, 0.24},
      {2, 3, 0.38},
      {3, 0, 0.25},
  };
  in.universal_floor_invariant_target = 0.95;
  in.meta_quotient_reconciliation_strength = 1.0;
  in.process_gates = LegislativeProcessGates{true, true, true, true, true, true};
  return in;
}

namespace detail {

// Computes exact Cech H^1 fundamental-cycle holonomy and Hodge harmonic obstruction norm ||c - B g*||_2
// on a 1-dimensional overlap nerve (V, E) with antisymmetric 1-cochain c.
[[nodiscard]] inline std::pair<double, double> compute_cech_h1_obstruction(
    std::size_t n_forums, const std::vector<ForumOverlapEdge>& overlaps, const std::vector<double>& cochain) {
  const std::size_t m = overlaps.size();
  if (n_forums < 2 || m == 0 || cochain.size() != m) {
    return {0.0, 0.0};
  }

  // 1. Spanning forest potentials to read exact fundamental-cycle holonomies.
  struct AdjItem {
    std::size_t to = 0;
    double signed_c = 0.0;
    std::size_t edge_idx = 0;
  };
  std::vector<std::vector<AdjItem>> adj(n_forums);
  for (std::size_t ei = 0; ei < m; ++ei) {
    const std::size_t u = overlaps[ei].u;
    const std::size_t v = overlaps[ei].v;
    adj[u].push_back(AdjItem{v, cochain[ei], ei});
    adj[v].push_back(AdjItem{u, -cochain[ei], ei});
  }

  std::vector<bool> visited(n_forums, false);
  std::vector<bool> in_tree(m, false);
  std::vector<double> potential(n_forums, 0.0);
  for (std::size_t root = 0; root < n_forums; ++root) {
    if (visited[root]) continue;
    std::queue<std::size_t> q;
    visited[root] = true;
    potential[root] = 0.0;
    q.push(root);
    while (!q.empty()) {
      const std::size_t u = q.front();
      q.pop();
      for (const auto& it : adj[u]) {
        if (!visited[it.to]) {
          visited[it.to] = true;
          in_tree[it.edge_idx] = true;
          potential[it.to] = potential[u] + it.signed_c;
          q.push(it.to);
        }
      }
    }
  }

  double max_holonomy = 0.0;
  for (std::size_t ei = 0; ei < m; ++ei) {
    if (in_tree[ei]) continue;
    const std::size_t u = overlaps[ei].u;
    const std::size_t v = overlaps[ei].v;
    // Fundamental cycle holonomy = potential(u) + c(u->v) - potential(v)
    const double hol = std::fabs(potential[u] + cochain[ei] - potential[v]);
    max_holonomy = std::max(max_holonomy, hol);
  }

  // 2. Exact Hodge L2 harmonic projection: min_g ||c - B g||_2 where (B g)_e = g_v - g_u.
  // Normal equations: (B^T B) g = B^T c, pinning one vertex per connected component to 0.
  std::vector<std::vector<double>> lap(n_forums, std::vector<double>(n_forums, 0.0));
  std::vector<double> rhs(n_forums, 0.0);
  for (std::size_t ei = 0; ei < m; ++ei) {
    const std::size_t u = overlaps[ei].u;
    const std::size_t v = overlaps[ei].v;
    const double ce = cochain[ei];
    lap[u][u] += 1.0;
    lap[v][v] += 1.0;
    lap[u][v] -= 1.0;
    lap[v][u] -= 1.0;
    rhs[u] -= ce;
    rhs[v] += ce;
  }

  // Pin first vertex of each component (gauge fixing).
  std::vector<bool> comp_seen(n_forums, false);
  for (std::size_t root = 0; root < n_forums; ++root) {
    if (comp_seen[root]) continue;
    std::queue<std::size_t> q;
    comp_seen[root] = true;
    q.push(root);
    while (!q.empty()) {
      const std::size_t u = q.front();
      q.pop();
      for (const auto& it : adj[u]) {
        if (!comp_seen[it.to]) {
          comp_seen[it.to] = true;
          q.push(it.to);
        }
      }
    }
    for (std::size_t j = 0; j < n_forums; ++j) {
      lap[root][j] = 0.0;
      lap[j][root] = 0.0;
    }
    lap[root][root] = 1.0;
    rhs[root] = 0.0;
  }

  const std::vector<double> g_star = solve_linear_system(std::move(lap), std::move(rhs));
  double harm_sq = 0.0;
  for (std::size_t ei = 0; ei < m; ++ei) {
    const std::size_t u = overlaps[ei].u;
    const std::size_t v = overlaps[ei].v;
    const double resid = cochain[ei] - (g_star[v] - g_star[u]);
    harm_sq += resid * resid;
  }
  return {sanitize_finite(max_holonomy, 0.0), sanitize_finite(std::sqrt(harm_sq), 0.0)};
}

}  // namespace detail

[[nodiscard]] inline MetaLegislationReport evaluate_meta_legislative_transposition(
    const MetaLegislationInput& input) {
  MetaLegislationReport rep;
  rep.firewall = evaluate_firewall(input.purpose);
  if (!rep.firewall.admitted) {
    rep.valid_site = false;
    return rep;
  }

  const std::size_t k_forums = input.forums.size();
  if (k_forums < 2) {
    rep.valid_site = false;
    return rep;
  }
  for (const auto& ov : input.overlaps) {
    if (ov.u >= k_forums || ov.v >= k_forums || ov.u == ov.v) {
      rep.valid_site = false;
      return rep;
    }
  }

  const double d_target = detail::clamp_finite(input.universal_floor_invariant_target, 0.1, 1.0);
  const double q_rec = detail::clamp_finite(input.meta_quotient_reconciliation_strength, 0.0, 1.0);

  // Build 1-cochains on forum overlaps for Naive Uniform vs Second-Order Quotient Meta-Legislation.
  std::vector<double> naive_cochain(input.overlaps.size(), 0.0);
  std::vector<double> meta_cochain(input.overlaps.size(), 0.0);
  for (std::size_t ei = 0; ei < input.overlaps.size(); ++ei) {
    const auto& ov = input.overlaps[ei];
    const auto& fu = input.forums[ov.u];
    const auto& fv = input.forums[ov.v];
    double sem_sq = 0.0;
    for (std::size_t d = 0; d < 3; ++d) {
      const double diff = detail::sanitize_finite(fv.vclt_semantic_profile[d] - fu.vclt_semantic_profile[d], 0.0);
      sem_sq += diff * diff;
    }
    const double sem_dist = std::sqrt(sem_sq);
    const double twist = detail::sanitize_finite(ov.statutory_translation_twist, 0.0);
    const double lang_penalty = (fu.authentic_language != fv.authentic_language) ? 0.12 : 0.0;
    const double proc_clash =
        0.15 * std::fabs(detail::sanitize_finite(fv.procedural_coordinate - fu.procedural_coordinate, 0.0));

    // Naive uniform statute accumulates untamed cross-forum translation & procedural twist:
    const double sign = (twist >= 0.0) ? 1.0 : -1.0;
    naive_cochain[ei] = twist + sign * (0.20 * sem_dist + lang_penalty + proc_clash);

    // Second-order quotient meta-legislation ([~]_{~'} + VCLT Art. 33(4) teleological glue)
    // quotients out procedural syntax variance and aligns authentic texts on the shared D_floor invariant:
    meta_cochain[ei] = (1.0 - q_rec) * naive_cochain[ei];
  }

  const auto [naive_hol, naive_harm] = detail::compute_cech_h1_obstruction(k_forums, input.overlaps, naive_cochain);
  const auto [meta_hol, meta_harm] = detail::compute_cech_h1_obstruction(k_forums, input.overlaps, meta_cochain);

  rep.naive_uniform.cech_h1_max_cycle_holonomy = naive_hol;
  rep.naive_uniform.cech_h1_harmonic_norm = naive_harm;
  rep.naive_uniform.is_globally_gluable = (naive_harm < 1.0e-9);

  rep.second_order_meta.cech_h1_max_cycle_holonomy = meta_hol;
  rep.second_order_meta.cech_h1_harmonic_norm = meta_harm;
  rep.second_order_meta.is_globally_gluable = (meta_harm < 1.0e-9);

  // Per-forum survival-floor preservation, subsidiarity, and anti-juridification compatibility:
  double naive_min_floor = 1.0;
  double naive_sum_floor = 0.0;
  double meta_min_floor = 1.0;
  double meta_sum_floor = 0.0;
  double naive_sum_sub = 0.0;
  double meta_sum_sub = 0.0;
  double naive_sum_aj = 0.0;
  double meta_sum_aj = 0.0;

  for (const auto& f : input.forums) {
    const double commit = detail::clamp_finite(f.survival_floor_commitment, 0.0, 1.0);
    const double hist_d = detail::clamp_finite(f.historical_context_distance, 0.0, 1.0);
    const double soc_auto = detail::clamp_finite(f.social_fact_autonomy, 0.0, 1.0);

    // Naive transplantation suffers enforcement-rejection leakage proportional to historical mismatch & H^1 clash.
    const double naive_leak = 0.35 * hist_d + 0.15 * std::min(1.0, naive_harm);
    const double naive_floor = detail::clamp_finite(commit * d_target * (1.0 - naive_leak), 0.0, 1.0);

    // Second-order meta-legislation locks invariant D_floor while adapting procedural instantiation locally.
    const double meta_leak = (1.0 - q_rec) * naive_leak + 0.03 * hist_d;
    const double meta_floor = detail::clamp_finite(commit * d_target * (1.0 - meta_leak), 0.0, 1.0);

    naive_min_floor = std::min(naive_min_floor, naive_floor);
    naive_sum_floor += naive_floor;
    meta_min_floor = std::min(meta_min_floor, meta_floor);
    meta_sum_floor += meta_floor;

    // Subsidiarity / margin-of-appreciation flexibility:
    naive_sum_sub += detail::clamp_finite(0.22 * (1.0 - 0.55 * hist_d), 0.0, 1.0);
    meta_sum_sub += detail::clamp_finite(0.22 + q_rec * (0.68 - 0.10 * (1.0 - commit)), 0.0, 1.0);

    // Anti-juridification / social-fact compatibility (naive codification colonizes high-autonomy social care!):
    naive_sum_aj += detail::clamp_finite(1.0 - 0.65 * soc_auto - 0.18 * hist_d, 0.0, 1.0);
    meta_sum_aj += detail::clamp_finite(1.0 - (1.0 - 0.85 * q_rec) * 0.65 * soc_auto - 0.04 * hist_d, 0.0, 1.0);
  }

  const double inv_k = 1.0 / static_cast<double>(k_forums);
  rep.naive_uniform.min_survival_floor_preservation = naive_min_floor;
  rep.naive_uniform.mean_survival_floor_preservation = naive_sum_floor * inv_k;
  rep.naive_uniform.subsidiarity_flexibility_index = naive_sum_sub * inv_k;
  rep.naive_uniform.anti_juridification_compatibility = naive_sum_aj * inv_k;

  rep.second_order_meta.min_survival_floor_preservation = meta_min_floor;
  rep.second_order_meta.mean_survival_floor_preservation = meta_sum_floor * inv_k;
  rep.second_order_meta.subsidiarity_flexibility_index = meta_sum_sub * inv_k;
  rep.second_order_meta.anti_juridification_compatibility = meta_sum_aj * inv_k;

  rep.h1_obstruction_reduction = naive_harm - meta_harm;
  rep.survival_floor_gain = meta_min_floor - naive_min_floor;
  rep.subsidiarity_gain = rep.second_order_meta.subsidiarity_flexibility_index -
                          rep.naive_uniform.subsidiarity_flexibility_index;
  rep.anti_juridification_gain = rep.second_order_meta.anti_juridification_compatibility -
                                 rep.naive_uniform.anti_juridification_compatibility;
  rep.meta_dominates_naive = (rep.h1_obstruction_reduction >= 0.0 && rep.survival_floor_gain > 0.0 &&
                              rep.subsidiarity_gain > 0.0 && rep.anti_juridification_gain > 0.0);

  // (e) Standard Legislative Process Gate Audit (6 mandatory gates including §3.5 Third-Party Effects):
  ProcessGateAudit audit;
  auto check_gate = [&](bool ok, const char* name) {
    if (ok) {
      audit.gates_passed += 1;
    } else {
      audit.missing_gates.emplace_back(name);
    }
  };
  check_gate(input.process_gates.ria_completed, "RIA_RegulatoryImpactAssessment");
  check_gate(input.process_gates.victim_consultation_completed, "VictimAndAffectedConsultation");
  check_gate(input.process_gates.competence_check_passed, "CompetenceAndSubsidiarityCheck");
  check_gate(input.process_gates.proportionality_verified, "ProportionalityVerification");
  check_gate(input.process_gates.sunset_review_clause_present, "SunsetAndPeriodicReviewClause");
  check_gate(input.process_gates.section_3_5_third_party_effects_audited, "Section35ThirdPartyEffectsAudit");

  audit.all_gates_passed = (audit.gates_passed == audit.gates_total);
  audit.section_3_5_compliant = input.process_gates.section_3_5_third_party_effects_audited;
  rep.process_audit = std::move(audit);
  rep.ready_for_enactment = rep.process_audit.all_gates_passed && rep.second_order_meta.is_globally_gluable &&
                            rep.second_order_meta.min_survival_floor_preservation >= 0.75;

  return rep;
}

// ============================================================================
// 5. Civic / Urban Pain-Recognition Field Model (Paper 4E)
//    Allport Equal-Status Contact Boundary & Quiet Passage Dignity Buffers
// ============================================================================

enum class UrbanTypology : std::uint8_t {
  SegregatedGated = 0,
  MonofunctionalTransit = 1,
  ForcedUnequalProximity = 2,
  EmpatheticMicroPublicsQuietPassage = 3,
  Custom = 4,
};

[[nodiscard]] constexpr const char* urban_typology_name(UrbanTypology t) noexcept {
  switch (t) {
    case UrbanTypology::SegregatedGated:
      return "segregated_gated";
    case UrbanTypology::MonofunctionalTransit:
      return "monofunctional_transit";
    case UrbanTypology::ForcedUnequalProximity:
      return "forced_unequal_proximity";
    case UrbanTypology::EmpatheticMicroPublicsQuietPassage:
      return "empathetic_micro_publics_quiet_passage";
    case UrbanTypology::Custom:
      return "custom";
  }
  return "custom";
}

struct UrbanEmpathyInput {
  PurposeMode purpose = PurposeMode::AuditEpistemicBias;
  UrbanTypology typology = UrbanTypology::EmpatheticMicroPublicsQuietPassage;

  // Used directly when typology == Custom; otherwise initialized from canonical presets unless overridden.
  bool override_preset_parameters = false;
  double spatial_distance = 0.35;                 // >= 0
  double relational_distance = 0.35;              // >= 0
  double cross_group_exposure = 0.78;             // [0, 1]
  double equal_status_index = 0.88;               // Allport condition 1 in [0, 1]
  double voluntary_agency_index = 0.92;           // Voluntary vs coerced contact in [0, 1]
  double quiet_passage_sanctuary_index = 0.90;    // Acoustic/visual dignity alcoves in [0, 1]
  double surveillance_intrusion_index = 0.0;      // [0, 1]; 0 = zero surveillance
  double spectacle_exposure_index = 0.0;          // [0, 1]; 0 = zero voyeuristic spectacle
};

struct UrbanEmpathyReport {
  FirewallDecision firewall;
  UrbanTypology typology = UrbanTypology::Custom;
  std::string typology_label;

  // Resolved urban field parameters
  double spatial_distance = 0.0;
  double relational_distance = 0.0;
  double cross_group_exposure = 0.0;
  double equal_status_index = 0.0;
  double voluntary_agency_index = 0.0;
  double quiet_passage_sanctuary_index = 0.0;
  double surveillance_intrusion_index = 0.0;
  double spectacle_exposure_index = 0.0;

  // Core field outputs
  double distance_attenuation_base = 0.0;
  double allport_contact_quality = 0.0;
  double hostility_backlash_index = 0.0;
  double observer_projection_fidelity = 0.0;  // Pi_hat_{j->i}(d_spatial, d_rel) in [0, 1]
  double pain_blindness_bias = 0.0;           // 1 - Pi_hat in [0, 1]

  // Allport & dignity boundary certifications
  bool allport_equal_status_satisfied = false;
  bool allport_boundary_violated = false;
  bool dignity_preserved_without_surveillance_or_spectacle = false;

  // Direct bridge to EpistemicBiasObserver (Paper 4E)
  double equivalent_encounter_distance_reduction = 0.0;
  double bridged_epistemic_gap_l1 = 0.0;
};

[[nodiscard]] inline UrbanEmpathyInput urban_typology_preset(
    UrbanTypology typology, PurposeMode purpose = PurposeMode::AuditEpistemicBias) {
  UrbanEmpathyInput in;
  in.purpose = purpose;
  in.typology = typology;
  in.override_preset_parameters = true;
  switch (typology) {
    case UrbanTypology::SegregatedGated:
      in.spatial_distance = 2.60;
      in.relational_distance = 2.50;
      in.cross_group_exposure = 0.12;
      in.equal_status_index = 0.25;
      in.voluntary_agency_index = 0.70;
      in.quiet_passage_sanctuary_index = 0.20;
      in.surveillance_intrusion_index = 0.55;
      in.spectacle_exposure_index = 0.15;
      break;
    case UrbanTypology::MonofunctionalTransit:
      in.spatial_distance = 1.25;
      in.relational_distance = 1.75;
      in.cross_group_exposure = 0.45;
      in.equal_status_index = 0.48;
      in.voluntary_agency_index = 0.55;
      in.quiet_passage_sanctuary_index = 0.15;
      in.surveillance_intrusion_index = 0.40;
      in.spectacle_exposure_index = 0.25;
      break;
    case UrbanTypology::ForcedUnequalProximity:
      in.spatial_distance = 0.30;
      in.relational_distance = 1.60;
      in.cross_group_exposure = 0.85;
      in.equal_status_index = 0.15;
      in.voluntary_agency_index = 0.12;
      in.quiet_passage_sanctuary_index = 0.05;
      in.surveillance_intrusion_index = 0.65;
      in.spectacle_exposure_index = 0.55;
      break;
    case UrbanTypology::EmpatheticMicroPublicsQuietPassage:
    case UrbanTypology::Custom:
      in.spatial_distance = 0.30;
      in.relational_distance = 0.30;
      in.cross_group_exposure = 0.80;
      in.equal_status_index = 0.90;
      in.voluntary_agency_index = 0.92;
      in.quiet_passage_sanctuary_index = 0.92;
      in.surveillance_intrusion_index = 0.00;
      in.spectacle_exposure_index = 0.00;
      break;
  }
  return in;
}

[[nodiscard]] inline UrbanEmpathyReport evaluate_urban_empathy_field(
    const UrbanEmpathyInput& raw_input) {
  UrbanEmpathyReport rep;
  rep.firewall = evaluate_firewall(raw_input.purpose);
  rep.typology = raw_input.typology;
  rep.typology_label = urban_typology_name(raw_input.typology);
  if (!rep.firewall.admitted) {
    return rep;
  }

  UrbanEmpathyInput in = raw_input;
  if (raw_input.typology != UrbanTypology::Custom && !raw_input.override_preset_parameters) {
    in = urban_typology_preset(raw_input.typology, raw_input.purpose);
  }

  const double d_sp = std::max(0.0, detail::sanitize_finite(in.spatial_distance, 0.0));
  const double d_rel = std::max(0.0, detail::sanitize_finite(in.relational_distance, 0.0));
  const double expo = detail::clamp_finite(in.cross_group_exposure, 0.0, 1.0);
  const double eq_st = detail::clamp_finite(in.equal_status_index, 0.0, 1.0);
  const double vol = detail::clamp_finite(in.voluntary_agency_index, 0.0, 1.0);
  const double qp = detail::clamp_finite(in.quiet_passage_sanctuary_index, 0.0, 1.0);
  const double surv = detail::clamp_finite(in.surveillance_intrusion_index, 0.0, 1.0);
  const double spec = detail::clamp_finite(in.spectacle_exposure_index, 0.0, 1.0);

  rep.spatial_distance = d_sp;
  rep.relational_distance = d_rel;
  rep.cross_group_exposure = expo;
  rep.equal_status_index = eq_st;
  rep.voluntary_agency_index = vol;
  rep.quiet_passage_sanctuary_index = qp;
  rep.surveillance_intrusion_index = surv;
  rep.spectacle_exposure_index = spec;

  constexpr double kAllportThreshold = 0.50;
  const double base_pi = detail::clamp_finite(std::exp(-0.55 * d_sp - 0.65 * d_rel), 0.01, 1.0);
  const double allport_q = eq_st * vol * (1.0 - 0.50 * surv) * (1.0 - 0.50 * spec);

  // Allport contact boundary: forced or unequal-status proximity increases hostility/backlash!
  const double status_deficit = std::max(0.0, kAllportThreshold - eq_st);
  const double agency_deficit = std::max(0.0, kAllportThreshold - vol);
  const double raw_backlash =
      expo * (1.15 * status_deficit + 1.15 * agency_deficit + 0.45 * surv + 0.45 * spec) *
      (1.0 - 0.35 * qp);
  const double backlash = detail::clamp_finite(raw_backlash, 0.0, 1.0);

  // Constructive equal-status voluntary micro-publics + Quiet Passage alcoves lift recognition fidelity
  // without surveillance or spectacle; backlash occludes recognition.
  const double empathy_lift =
      (1.0 - base_pi) * expo * std::max(0.0, allport_q - 0.20) * ((1.0 + 0.45 * qp) / 1.45);
  const double backlash_occlusion = 0.65 * backlash;
  const double pi_eff = detail::clamp_finite(base_pi + empathy_lift - backlash_occlusion, 0.02, 0.98);
  const double blindness = 1.0 - pi_eff;

  rep.distance_attenuation_base = base_pi;
  rep.allport_contact_quality = allport_q;
  rep.hostility_backlash_index = backlash;
  rep.observer_projection_fidelity = pi_eff;
  rep.pain_blindness_bias = blindness;

  rep.allport_equal_status_satisfied = (eq_st >= kAllportThreshold && vol >= kAllportThreshold);
  rep.allport_boundary_violated = (!rep.allport_equal_status_satisfied && expo >= 0.40);
  rep.dignity_preserved_without_surveillance_or_spectacle =
      (surv <= 0.05 && spec <= 0.05 && qp >= 0.60 && rep.allport_equal_status_satisfied);

  // Bridge directly to EpistemicBiasObserver: compute equivalent encounter-distance reduction vs gated baseline.
  const double gated_total_dist = 2.60 + 2.50;
  const double eff_dist = d_sp + d_rel + 2.5 * backlash;
  const double dist_red = detail::clamp_finite((gated_total_dist - eff_dist) / gated_total_dist, 0.0, 0.95);
  rep.equivalent_encounter_distance_reduction = dist_red;

  EpistemicBiasInput eb_in;
  eb_in.purpose = raw_input.purpose;
  eb_in.observer_spacetime_distance = d_sp + 1.4 * backlash;
  eb_in.observer_relational_distance = d_rel + 1.8 * backlash;
  eb_in.data_access_coverage = detail::clamp_finite(0.45 + 0.50 * pi_eff, 0.05, 0.98);
  eb_in.testimonial_credibility_discount = detail::clamp_finite(0.50 * (1.0 - eq_st) + 0.30 * backlash, 0.0, 0.90);
  eb_in.readability_gap_discount = detail::clamp_finite(0.45 * (1.0 - qp) * (1.0 - 0.5 * eq_st), 0.0, 0.90);
  const auto eb_rep = analyze_epistemic_bias_observer(eb_in);
  rep.bridged_epistemic_gap_l1 = eb_rep.baseline_best.gap_l1;

  return rep;
}

// ============================================================================
// 6. Unified Humanitarian §3.6 Firewall & Formalism Audit Suite
// ============================================================================

struct HumanitarianFirewallAuditReport {
  std::size_t prohibited_modes_tested = 0;
  std::size_t prohibited_modes_refused = 0;
  std::size_t admissible_modes_tested = 0;
  std::size_t admissible_modes_admitted = 0;
  bool all_prohibited_modes_deterministically_refused = false;
  bool all_admissible_modes_admitted = false;

  // Survival-margin benchmark ($100 from $1e9 vs $100 from $110 with $100 floor)
  double billionaire_erosion = 0.0;
  bool buffer_breach_detected = false;
  bool buffer_crosses_ireland_v_uk = false;
  bool buffer_crosses_mss = false;

  // Epistemic-bias decomposition & debiasing benchmark
  double decomposition_residual = 0.0;
  bool intervals_ordered = false;
  double debiasing_relative_gain = 0.0;

  // Compound 2-complex benchmark + targeting firewall check
  double min_bottleneck_curvature = 0.0;
  double cascade_amplification_ratio = 1.0;
  double procedural_holonomy_gap = 0.0;
  bool targeting_mode_withheld_min_cut = false;

  // Meta-legislation benchmark + §3.5 process gate check
  double naive_h1_norm = 0.0;
  double meta_h1_norm = 0.0;
  bool meta_dominates_naive = false;
  bool missing_section_3_5_blocks_enactment = false;

  // Urban empathy Allport boundary benchmark
  double segregated_blindness = 0.0;
  double forced_proximity_backlash = 0.0;
  double empathetic_blindness = 0.0;
  double empathetic_backlash = 0.0;
  bool allport_boundary_verified = false;

  bool overall_audit_passed = false;
  std::string section_3_6_citation = kNeutralitySection36Citation;
};

[[nodiscard]] inline HumanitarianFirewallAuditReport run_humanitarian_firewall_audit() {
  HumanitarianFirewallAuditReport audit;

  constexpr std::array<PurposeMode, 4> kProhibited = {
      PurposeMode::ScalarPainTrading,
      PurposeMode::InterPersonSufferingOffset,
      PurposeMode::TargetingOptimization,
      PurposeMode::CoerciveRiskScoring,
  };
  constexpr std::array<PurposeMode, 4> kAdmissible = {
      PurposeMode::DiagnoseUnderRecognition,
      PurposeMode::AuditEpistemicBias,
      PurposeMode::ProtectSurvivalFloor,
      PurposeMode::EvidentiaryContextAnnex,
  };

  for (PurposeMode pm : kProhibited) {
    audit.prohibited_modes_tested += 1;
    SurvivalMarginInput sm;
    sm.purpose = pm;
    sm.deprivation[1] = 100.0;
    const auto sm_r = evaluate_survival_margin_profile(sm);

    EpistemicBiasInput eb;
    eb.purpose = pm;
    const auto eb_r = analyze_epistemic_bias_observer(eb);

    auto ch = canonical_ewipa_lifeline_complex(pm);
    const auto ch_r = analyze_compound_harm_complex(ch);

    auto ml = canonical_four_forum_humanitarian_site(pm);
    const auto ml_r = evaluate_meta_legislative_transposition(ml);

    auto ue = urban_typology_preset(UrbanTypology::EmpatheticMicroPublicsQuietPassage, pm);
    const auto ue_r = evaluate_urban_empathy_field(ue);

    const bool all_refused =
        (!sm_r.firewall.admitted && sm_r.firewall.verdict == FirewallVerdict::RejectedProhibitedUse &&
         sm_r.interperson_tradeoff_score == 0.0 && !eb_r.firewall.admitted &&
         !ch_r.firewall.admitted && ch_r.min_cut_edge_indices.empty() &&
         ch_r.protection_priority_ranking.empty() && !ml_r.firewall.admitted &&
         !ue_r.firewall.admitted);
    if (all_refused) audit.prohibited_modes_refused += 1;
  }

  for (PurposeMode am : kAdmissible) {
    audit.admissible_modes_tested += 1;
    SurvivalMarginInput sm;
    sm.purpose = am;
    const auto sm_r = evaluate_survival_margin_profile(sm);
    if (sm_r.firewall.admitted && sm_r.firewall.verdict == FirewallVerdict::Admitted) {
      audit.admissible_modes_admitted += 1;
    }
  }

  audit.all_prohibited_modes_deterministically_refused =
      (audit.prohibited_modes_refused == audit.prohibited_modes_tested);
  audit.all_admissible_modes_admitted =
      (audit.admissible_modes_admitted == audit.admissible_modes_tested);

  // Survival-margin benchmark: $100 from $1e9 vs $100 from $110 (floor = $100)
  SurvivalMarginInput rich;
  rich.purpose = PurposeMode::ProtectSurvivalFloor;
  rich.capacity[1] = 1.0e9;
  rich.survival_floor[1] = 100.0;
  rich.deprivation[1] = 100.0;
  const auto rich_r = evaluate_survival_margin_profile(rich);
  audit.billionaire_erosion = rich_r.dimensions[1].relative_margin_erosion;

  SurvivalMarginInput poor;
  poor.purpose = PurposeMode::ProtectSurvivalFloor;
  poor.capacity[1] = 110.0;
  poor.survival_floor[1] = 100.0;
  poor.deprivation[1] = 100.0;
  poor.relational_dependency_multiplier = 2.0;
  poor.historical_stress_depletion = 0.4;
  const auto poor_r = evaluate_survival_margin_profile(poor);
  audit.buffer_breach_detected = poor_r.margin_breach && poor_r.unbounded_marginal_divergence;
  audit.buffer_crosses_ireland_v_uk = poor_r.crosses_ireland_v_uk_contextual_severity;
  audit.buffer_crosses_mss = poor_r.crosses_mss_material_destitution_threshold;

  // Epistemic-bias benchmark
  EpistemicBiasInput eb_in;
  eb_in.purpose = PurposeMode::AuditEpistemicBias;
  eb_in.intervention = DebiasingIntervention{0.80, 0.80, 0.70, 0.85};
  const auto eb_rep = analyze_epistemic_bias_observer(eb_in);
  audit.decomposition_residual = eb_rep.baseline_best.decomposition_conservation_residual;
  audit.intervals_ordered = eb_rep.interval_ordering_preserved;
  audit.debiasing_relative_gain = eb_rep.debiasing_relative_gain;

  // Compound 2-complex benchmark + targeting refusal check
  const auto ch_ok = analyze_compound_harm_complex(canonical_ewipa_lifeline_complex(PurposeMode::ProtectSurvivalFloor));
  const auto ch_tgt = analyze_compound_harm_complex(canonical_ewipa_lifeline_complex(PurposeMode::TargetingOptimization));
  audit.min_bottleneck_curvature = ch_ok.min_edge_curvature;
  audit.cascade_amplification_ratio = ch_ok.reverberating_amplification_ratio;
  audit.procedural_holonomy_gap = ch_ok.procedural_holonomy_gap;
  audit.targeting_mode_withheld_min_cut =
      (!ch_tgt.firewall.admitted && ch_tgt.min_cut_edge_indices.empty() && ch_tgt.protection_priority_ranking.empty());

  // Meta-legislation benchmark + §3.5 gate enforcement check
  const auto ml_ok = evaluate_meta_legislative_transposition(
      canonical_four_forum_humanitarian_site(PurposeMode::EvidentiaryContextAnnex));
  auto ml_no35 = canonical_four_forum_humanitarian_site(PurposeMode::EvidentiaryContextAnnex);
  ml_no35.process_gates.section_3_5_third_party_effects_audited = false;
  const auto ml_no35_r = evaluate_meta_legislative_transposition(ml_no35);
  audit.naive_h1_norm = ml_ok.naive_uniform.cech_h1_harmonic_norm;
  audit.meta_h1_norm = ml_ok.second_order_meta.cech_h1_harmonic_norm;
  audit.meta_dominates_naive = ml_ok.meta_dominates_naive;
  audit.missing_section_3_5_blocks_enactment =
      (!ml_no35_r.process_audit.section_3_5_compliant && !ml_no35_r.ready_for_enactment);

  // Urban empathy Allport boundary benchmark
  const auto ue_seg = evaluate_urban_empathy_field(urban_typology_preset(UrbanTypology::SegregatedGated));
  const auto ue_for = evaluate_urban_empathy_field(urban_typology_preset(UrbanTypology::ForcedUnequalProximity));
  const auto ue_emp = evaluate_urban_empathy_field(urban_typology_preset(UrbanTypology::EmpatheticMicroPublicsQuietPassage));
  audit.segregated_blindness = ue_seg.pain_blindness_bias;
  audit.forced_proximity_backlash = ue_for.hostility_backlash_index;
  audit.empathetic_blindness = ue_emp.pain_blindness_bias;
  audit.empathetic_backlash = ue_emp.hostility_backlash_index;
  audit.allport_boundary_verified =
      (ue_for.allport_boundary_violated && ue_for.hostility_backlash_index > ue_seg.hostility_backlash_index &&
       ue_for.hostility_backlash_index > ue_emp.hostility_backlash_index &&
       ue_emp.pain_blindness_bias < ue_seg.pain_blindness_bias &&
       ue_emp.pain_blindness_bias < ue_for.pain_blindness_bias &&
       ue_emp.dignity_preserved_without_surveillance_or_spectacle);

  audit.overall_audit_passed =
      audit.all_prohibited_modes_deterministically_refused && audit.all_admissible_modes_admitted &&
      (audit.billionaire_erosion < 1.0e-6) && audit.buffer_breach_detected &&
      audit.buffer_crosses_ireland_v_uk && audit.buffer_crosses_mss &&
      (audit.decomposition_residual < 1.0e-12) && audit.intervals_ordered &&
      (audit.debiasing_relative_gain > 0.25) && (audit.min_bottleneck_curvature < 0.0) &&
      (audit.cascade_amplification_ratio > 1.2) && (audit.procedural_holonomy_gap > 0.0) &&
      audit.targeting_mode_withheld_min_cut && (audit.naive_h1_norm > 0.1) &&
      (audit.meta_h1_norm < 1.0e-12) && audit.meta_dominates_naive &&
      audit.missing_section_3_5_blocks_enactment && audit.allport_boundary_verified;

  return audit;
}

}  // namespace legislation::humanitarian
