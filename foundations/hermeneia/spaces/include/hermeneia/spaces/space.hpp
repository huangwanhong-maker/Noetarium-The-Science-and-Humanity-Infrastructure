// Space-agnostic semantic space admission and typed non-metric / opt-in metric & open-dynamical carriers
// (hermeneia::spaces).
//
// Invariant 2: NO metric is required. Discrete, relational (Rel), order-enriched (Pos/Heyting), and Grothendieck
// site/sheaf semantic spaces are admitted directly when kategoria::spaces::verify_space_category succeeds.
// Opt-in metric/Lipschitz spaces gain numerical-to-formal enclosure certification (Equation 4 of discussion.md).

#pragma once

#include <hermeneia/kernel/package.hpp>
#include <kategoria/factorization/factorization.hpp>
#include <kategoria/procedural/paths.hpp>
#include <kategoria/spaces/semantic_space.hpp>

#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace hermeneia::spaces {

using kategoria::finite::Index;
using kategoria::spaces::Capabilities;
using kategoria::spaces::SpaceCategory;
using kernel::Verdict;

enum class CarrierFamily {
  discrete_set,
  relational_rel,
  order_lattice,
  site_sheaf,
  metric_lipschitz,
  open_dynamical,
};

inline std::string_view word(CarrierFamily f) {
  switch (f) {
    case CarrierFamily::discrete_set: return "discrete_set";
    case CarrierFamily::relational_rel: return "relational_rel";
    case CarrierFamily::order_lattice: return "order_lattice";
    case CarrierFamily::site_sheaf: return "site_sheaf";
    case CarrierFamily::metric_lipschitz: return "metric_lipschitz";
    case CarrierFamily::open_dynamical: return "open_dynamical";
  }
  return "discrete_set";
}

// General heterogeneous interpreter open-system specification (Equations 2–3 of discussion.md):
//   Δ ⊆ Z × U × Z (transition relation), Ω ⊆ Z × O (observation relation), A : O → 𝒫(S) (semantic adapter).
struct OpenSystemSpec {
  std::string name;
  std::vector<std::string> internal_states;   // Z
  std::vector<std::string> inputs;            // U
  std::vector<std::string> observations;      // O
  std::vector<std::string> semantic_elements; // S
  // transition[z][u] lists all admissible next states z' ∈ Z
  std::vector<std::vector<std::vector<Index>>> transition;
  // observe[z] lists all observations o ∈ O compatible with internal state z
  std::vector<std::vector<Index>> observe;
  // adapter[o] lists all proposed semantic elements s ∈ S for observation o
  std::vector<std::vector<Index>> adapter;

  // All semantic elements proposed from internal state z via any compatible observation o.
  std::vector<Index> proposals_from(Index z) const {
    std::vector<Index> out;
    if (z >= observe.size()) return out;
    for (Index o : observe[z]) {
      if (o >= adapter.size()) continue;
      for (Index s : adapter[o]) {
        if (std::find(out.begin(), out.end(), s) == out.end()) out.push_back(s);
      }
    }
    return out;
  }
};

inline Verdict validate_open_system(const OpenSystemSpec& sys) {
  const std::string claim = (sys.name.empty() ? "open system" : sys.name) + " is a valid open interpreter interface";
  const std::size_t nZ = sys.internal_states.size(), nU = sys.inputs.size(), nO = sys.observations.size(), nS = sys.semantic_elements.size();
  if (sys.transition.size() != nZ || sys.observe.size() != nZ || sys.adapter.size() != nO) {
    return Verdict::no(claim, "transition, observation, or adapter table size does not match state/observation counts");
  }
  std::size_t examined = 0;
  for (std::size_t z = 0; z < nZ; z++) {
    if (sys.transition[z].size() != nU) return Verdict::no(claim, "transition row at " + sys.internal_states[z] + " does not match input count");
    for (std::size_t u = 0; u < nU; u++)
      for (Index zn : sys.transition[z][u]) {
        examined++;
        if (zn >= nZ) return Verdict::no(claim, "transition target out of range at " + sys.internal_states[z]);
      }
    for (Index o : sys.observe[z]) {
      examined++;
      if (o >= nO) return Verdict::no(claim, "observation out of range at " + sys.internal_states[z]);
    }
  }
  for (std::size_t o = 0; o < nO; o++)
    for (Index s : sys.adapter[o]) {
      examined++;
      if (s >= nS) return Verdict::no(claim, "adapted semantic element out of range at " + sys.observations[o]);
    }
  return Verdict::yes(claim, "open interpreter relations (Δ, Ω, A) validated", examined);
}

// Complete semantic space declaration (may be non-metric or metric).
struct SemanticSpace {
  std::string id;
  CarrierFamily family = CarrierFamily::discrete_set;
  SpaceCategory category_spec;
  std::optional<OpenSystemSpec> open_system;

  bool is_metric() const { return category_spec.capabilities.is_metric(); }
};

// An admitted semantic space carries the kategoria certification proving its category is well-formed.
struct AdmittedSpace {
  SemanticSpace space;
  Verdict admission_verdict;
  bool admitted = false;

  bool has_capabilities(const Capabilities& req) const {
    if (!admitted) return false;
    const auto& c = space.category_spec.capabilities;
    if (req.order_enriched && !c.order_enriched) return false;
    if (req.relational && !c.relational) return false;
    if (req.site_sheaf && !c.site_sheaf) return false;
    if (req.metric_lipschitz && !c.metric_lipschitz) return false;
    if (req.open_dynamical && !c.open_dynamical) return false;
    return true;
  }
};

// Categorical admission gate: refuses ANY semantic space whose category or declared algebraic axioms fail.
inline AdmittedSpace admit_space(SemanticSpace spec) {
  const std::string claim = "semantic space " + (spec.id.empty() ? spec.category_spec.name : spec.id) + " is admitted for reasoning";
  if (spec.id.empty()) {
    return {std::move(spec), Verdict::no(claim, "semantic space id must not be empty"), false};
  }
  const auto kv = kategoria::spaces::verify_space_category(spec.category_spec);
  auto v = kernel::lift_verdict(kv);
  if (!v.holds()) {
    return {std::move(spec), std::move(v), false};
  }
  if (spec.category_spec.capabilities.open_dynamical) {
    if (!spec.open_system.has_value()) {
      return {std::move(spec), Verdict::no(claim, "declared open_dynamical without providing OpenSystemSpec"), false};
    }
    const auto vo = validate_open_system(*spec.open_system);
    if (!vo.holds()) return {std::move(spec), vo, false};
    v.examined += vo.examined;
  }
  v.with("space_id", spec.id).with("family", std::string(word(spec.family))).with("metric", spec.is_metric() ? "yes" : "no");
  return {std::move(spec), std::move(v), true};
}

// ---- Optional Metric/Lipschitz Numerical-to-Formal Enclosure Certificate (Equation 4 of discussion.md) --------------------

struct LipschitzEnclosure {
  Verdict verdict;
  double lower_bound = 0.0;  // a - L * eps
  double upper_bound = 0.0;  // b + L * eps
  bool exceeds_threshold = false;
};

// Given an admitted metric_lipschitz space, Lipschitz constant L >= 0, state error bound eps >= 0,
// numerical enclosure f(ẑ) ∈ [a, b], and threshold θ:
//   certifies f(z) ∈ [a - L·ε, b + L·ε] and checks whether a - L·ε > θ (matching Lean's `lipschitz_threshold_certificate`).
// Refuses cleanly if called on a non-metric space!
inline LipschitzEnclosure certify_lipschitz_enclosure(
    const AdmittedSpace& space,
    double L,
    double eps,
    double a,
    double b,
    double threshold) {
  const std::string claim = "Lipschitz enclosure threshold f(z) > " + std::to_string(threshold) + " in " + space.space.id;
  if (!space.admitted) return {Verdict::no(claim, "semantic space was not admitted"), 0.0, 0.0, false};
  if (!space.space.category_spec.capabilities.metric_lipschitz) {
    return {Verdict::no(claim, "space " + space.space.id + " is non-metric and does not declare metric_lipschitz capability"), 0.0, 0.0, false};
  }
  if (!std::isfinite(L) || L < 0.0 || !std::isfinite(eps) || eps < 0.0 || !std::isfinite(a) || !std::isfinite(b) || a > b || !std::isfinite(threshold)) {
    return {Verdict::no(claim, "invalid enclosure parameters (require L ≥ 0, ε ≥ 0, a ≤ b, finite)"), 0.0, 0.0, false};
  }
  const double low = a - L * eps;
  const double high = b + L * eps;
  if (low > threshold) {
    auto v = Verdict::yes(claim, "certified lower bound " + std::to_string(low) + " > " + std::to_string(threshold), 1)
                 .with("enclosure", "[" + std::to_string(low) + ", " + std::to_string(high) + "]");
    return {std::move(v), low, high, true};
  }
  if (high <= threshold) {
    auto v = Verdict::no(claim, "certified upper bound " + std::to_string(high) + " ≤ " + std::to_string(threshold), 1)
                 .with("enclosure", "[" + std::to_string(low) + ", " + std::to_string(high) + "]");
    return {std::move(v), low, high, false};
  }
  auto v = Verdict::unknown(claim, "enclosure [" + std::to_string(low) + ", " + std::to_string(high) + "] straddles threshold " + std::to_string(threshold), 1)
               .with("enclosure", "[" + std::to_string(low) + ", " + std::to_string(high) + "]");
  return {std::move(v), low, high, false};
}

}  // namespace hermeneia::spaces
