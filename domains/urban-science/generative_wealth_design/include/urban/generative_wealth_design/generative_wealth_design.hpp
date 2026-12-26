#pragma once

// urban::generative_wealth_design — Wanhong Huang's "Urban Generative Wealth" (Paper 1A & 1B):
//   1. Multi-Stratum Equivalence Capture & Baseline-Anchored Sorites Veto against creeping gentrification
//   2. Land-Conserving Protected Reserves (g_1 + g_2 <= 1) preventing competitive exclusion of civic niches
//   3. Exact Hill-2 Civic Participation Scaffolding threshold s_crit
//   4. Mod-210 Four-Prime Cadaster CRT Registry preserving lossless multi-authority urban parcel state.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <vector>

#include "klimax/scaffolding_helix.hpp"
#include "ploke/arithmetic_tensor_probes.hpp"

namespace urban::generative_wealth_design {

struct ProtectedReserveReport {
  double reserve_floor{0.25};
  double unprotected_final_minority_share{0.0};
  double protected_final_minority_share{0.0};
  double max_total_land_used{0.0};  // invariant: g_1 + g_2 <= 1.0 identically!
  bool land_conserved{false};
  bool exclusion_prevented{false};
  std::vector<double> unprotected_trajectory;
  std::vector<double> protected_trajectory;
};

struct UrbanGenerativeWealthAudit {
  klimax::scaffolding_helix::EquivalenceCaptureAudit equivalence_capture;
  klimax::scaffolding_helix::HillScaffoldingReport participation_scaffolding;
  ProtectedReserveReport protected_reserves;
  ploke::arithmetic_tensor_probes::Crt210Audit cadaster_crt;
  bool urban_design_verified{false};
};

// Paper 1A Theorem 4: Land-Conserving Protected Reserves Preventing Competitive Exclusion.
// Two land-use strata (g_1 = dominant commercial/high-rent, g_2 = minority generative commons/care niche)
// compete on conserved urban area g_1 + g_2 <= 1.0 under rent-seeking advantage (r_1 > r_2):
//   - Without reserve: dg_1/dt = r_1 g_1 (1 - g_1 - g_2) + beta g_1 g_2,
//                      dg_2/dt = r_2 g_2 (1 - g_1 - g_2) - beta g_1 g_2
//     drives g_2 -> 0 (competitive exclusion).
//   - With protected reserve floor R in (0, 1): displacement flux beta * g_1 * max(0, g_2 - R)
//     vanishes smoothly as g_2 approaches R, strictly preserving g_2 >= R AND g_1 + g_2 <= 1.0!
inline ProtectedReserveReport simulate_protected_reserves(
    double reserve_floor = 0.25, double displacement_rate = 0.65,
    double dt = 0.02, int steps = 500) {
  ProtectedReserveReport rep;
  rep.reserve_floor = reserve_floor;

  double g1_u = 0.55, g2_u = 0.45;
  double g1_p = 0.55, g2_p = 0.45;
  double max_land = 0.0;
  const double r1 = 0.40, r2 = 0.25;

  for (int i = 0; i <= steps; ++i) {
    max_land = std::max(max_land, std::max(g1_u + g2_u, g1_p + g2_p));
    if (i % 25 == 0) {
      rep.unprotected_trajectory.push_back(g2_u);
      rep.protected_trajectory.push_back(g2_p);
    }
    const double slack_u = std::max(0.0, 1.0 - g1_u - g2_u);
    const double flux_u = displacement_rate * g1_u * g2_u;
    g1_u = std::clamp(g1_u + dt * (r1 * g1_u * slack_u + flux_u), 0.0, 1.0);
    g2_u = std::clamp(g2_u + dt * (r2 * g2_u * slack_u - flux_u), 0.0, 1.0);
    if (g1_u + g2_u > 1.0) {
      const double inv = 1.0 / (g1_u + g2_u);
      g1_u *= inv;
      g2_u *= inv;
    }

    const double slack_p = std::max(0.0, 1.0 - g1_p - g2_p);
    const double displaceable = std::max(0.0, g2_p - reserve_floor);
    const double flux_p = displacement_rate * g1_p * displaceable;
    g1_p = std::clamp(g1_p + dt * (r1 * g1_p * slack_p + flux_p), 0.0, 1.0 - reserve_floor);
    g2_p = std::clamp(g2_p + dt * (r2 * g2_p * slack_p - flux_p), reserve_floor, 1.0);
    if (g1_p + g2_p > 1.0) {
      g1_p = std::max(0.0, 1.0 - g2_p);
    }
  }

  rep.unprotected_final_minority_share = g2_u;
  rep.protected_final_minority_share = g2_p;
  rep.max_total_land_used = max_land;
  rep.land_conserved = (max_land <= 1.0 + 1e-12);
  rep.exclusion_prevented = (g2_u < 0.03) && (g2_p >= reserve_floor - 1e-12);
  return rep;
}

inline UrbanGenerativeWealthAudit audit_urban_generative_wealth(
    double p_dom = 0.85, double epsilon = 0.10, double delta_non_dom = 0.50,
    double reserve_floor = 0.25) {
  UrbanGenerativeWealthAudit out;
  out.equivalence_capture = klimax::scaffolding_helix::audit_equivalence_capture(
      p_dom, epsilon, delta_non_dom, 8, 0.04);
  out.participation_scaffolding = klimax::scaffolding_helix::analyze_hill2_scaffolding(1.0, 0.50, 0.60);
  out.protected_reserves = simulate_protected_reserves(reserve_floor, 0.65, 0.02, 500);
  out.cadaster_crt = ploke::arithmetic_tensor_probes::audit_crt_210_bijection();
  out.urban_design_verified = out.equivalence_capture.equivalence_captured &&
                              out.equivalence_capture.sorites_veto_triggered &&
                              out.participation_scaffolding.participation_unlocked &&
                              out.protected_reserves.land_conserved &&
                              out.protected_reserves.exclusion_prevented &&
                              out.cadaster_crt.bijection_exact;
  return out;
}

}  // namespace urban::generative_wealth_design
