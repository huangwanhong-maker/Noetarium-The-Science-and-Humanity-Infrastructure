#pragma once

// economics::gift_generative_diplomacy — Wanhong Huang's "Gift as Generative Wealth" (Paper 2):
//   1. Operational Fading Test (g -> 0) separating Genuine Generative Gift Diplomacy from Trojan-Horse Aid
//   2. Non-Commodification Crowding-Out Hysteresis (irreversible collapse of relational reciprocity under
//      monetization shock, requiring strictly larger scaffolding restoration flux than the tipping threshold)
//   3. Principal-Weighted Anti-Cloning Invariance & Section 3.6 Constitutional Anti-Manipulation Firewall.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <vector>

#include "hermeneia/standing_judgment_poset.hpp"
#include "klimax/scaffolding_helix.hpp"

namespace economics::gift_generative_diplomacy {

struct CrowdingOutHysteresisReport {
  double baseline_reciprocity{0.0};
  double shocked_reciprocity{0.0};
  double unassisted_post_shock_reciprocity{0.0};
  double scaffolded_restored_reciprocity{0.0};
  bool irreversible_crowding_out{false};
  bool scaffolding_restores_gift{false};
};

struct GiftDiplomacyAudit {
  klimax::scaffolding_helix::FadingTestReport fading;
  CrowdingOutHysteresisReport crowding_out;
  hermeneia::standing_judgment_poset::EpistemicInjusticeAudit governance_standing;
  bool genuine_gift_certified{false};
};

// Integrate coupled reciprocity dynamics under an exogenous marketization/commodification tax c(t):
//   dr/dt = g(t) + a * r^2 * (1 - r) - (d + c(t)) * r
// Showing that a temporary commodification pulse c_shock destroys endogenous reciprocity irreversibly
// even after c(t) returns to 0 (hysteresis trap!), unless deliberate scaffolding flux g_restore > 0 is applied.
inline CrowdingOutHysteresisReport analyze_commodification_hysteresis(
    double a_coop = 3.20, double d_decay = 0.65,
    double c_shock = 0.55, double g_restore = 0.32) {
  CrowdingOutHysteresisReport rep;
  auto step_rk4 = [&](double r, double g, double c, double dt, int n_steps) {
    auto rhs = [&](double x) {
      return g + a_coop * x * x * (1.0 - x) - (d_decay + c) * x;
    };
    for (int i = 0; i < n_steps; ++i) {
      const double k1 = rhs(r);
      const double k2 = rhs(std::clamp(r + 0.5 * dt * k1, 0.0, 1.0));
      const double k3 = rhs(std::clamp(r + 0.5 * dt * k2, 0.0, 1.0));
      const double k4 = rhs(std::clamp(r + dt * k3, 0.0, 1.0));
      r = std::clamp(r + (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4), 0.0, 1.0);
    }
    return r;
  };

  // Phase 1: Baseline autonomous gift equilibrium (c=0, g=0) starting from high reciprocity
  const double r_base = step_rk4(0.80, 0.0, 0.0, 0.02, 400);
  // Phase 2: Temporary commodification shock c = c_shock pushes r below the saddle-node barrier
  const double r_shock = step_rk4(r_base, 0.0, c_shock, 0.02, 400);
  // Phase 3A: Remove commodification (c=0, g=0) WITHOUT scaffolding -> collapses to 0!
  const double r_unassisted = step_rk4(r_shock, 0.0, 0.0, 0.02, 500);
  // Phase 3B: Apply temporary generative scaffolding (g = g_restore, then fade g -> 0) -> restores upper fixed point!
  const double r_scaff_mid = step_rk4(r_shock, g_restore, 0.0, 0.02, 400);
  const double r_restored = step_rk4(r_scaff_mid, 0.0, 0.0, 0.02, 500);

  rep.baseline_reciprocity = r_base;
  rep.shocked_reciprocity = r_shock;
  rep.unassisted_post_shock_reciprocity = r_unassisted;
  rep.scaffolded_restored_reciprocity = r_restored;
  rep.irreversible_crowding_out = (r_base > 0.65) && (r_unassisted < 0.05);
  rep.scaffolding_restores_gift = (r_restored > 0.65);
  return rep;
}

inline GiftDiplomacyAudit audit_gift_generative_diplomacy(
    double external_g = 0.30, double t_fade = 6.0, double c_shock = 0.55, int sybil_clones = 5) {
  GiftDiplomacyAudit out;
  out.fading = klimax::scaffolding_helix::run_huang_fading_test(external_g, t_fade, 18.0);
  out.crowding_out = analyze_commodification_hysteresis(3.20, 0.65, c_shock, external_g + 0.02);

  const hermeneia::standing_judgment_poset::StandingVector host_community{0.92, 0.86, 0.90, 0.84, false};
  const hermeneia::standing_judgment_poset::StandingVector external_donor{0.20, 0.35, 0.15, 0.30, true};
  out.governance_standing = hermeneia::standing_judgment_poset::audit_epistemic_standing(
      host_community, external_donor, 3.2, 0.09, 2, 5, sybil_clones);

  out.genuine_gift_certified = out.fading.gift_passes_fading_test &&
                               out.fading.trojan_fails_fading_test &&
                               out.crowding_out.irreversible_crowding_out &&
                               out.crowding_out.scaffolding_restores_gift &&
                               (out.governance_standing.clone_power_invariant_err < 1e-13) &&
                               out.governance_standing.manipulation_firewall_refused;
  return out;
}

}  // namespace economics::gift_generative_diplomacy
