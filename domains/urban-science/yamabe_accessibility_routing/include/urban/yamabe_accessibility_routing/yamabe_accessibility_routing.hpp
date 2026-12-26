#pragma once

// urban::yamabe_accessibility_routing — Conformal Discrete Yamabe Urban Accessibility
// Equalization (Homogenizing Center-Periphery Curvature & Boosting Transit Spectral Gap),
// Bochner-Weitzenbock Topological Stability, and Potential vs Harmonic Urban Routing Games.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include "hermeneia/game_hodge_optimistic.hpp"
#include "ploke/yamabe_bochner_geometry.hpp"

namespace urban::yamabe_accessibility_routing {

struct UrbanYamabeRoutingAudit {
  ploke::yamabe_bochner_geometry::YamabeFlowReport yamabe_equalization;
  ploke::yamabe_bochner_geometry::BochnerHodgeReport street_bochner;
  hermeneia::game_hodge_optimistic::GameHodgeReport routing_hodge;
  hermeneia::game_hodge_optimistic::BilinearDynamicsReport adaptive_routing_dynamics;
  bool yamabe_routing_certified{false};
};

inline UrbanYamabeRoutingAudit audit_yamabe_accessibility_routing(
    double hub_asymmetry = 2.5, double k_target = 3.0,
    double braess_curl_weight = 0.65, double step_eta = 0.25) {
  UrbanYamabeRoutingAudit out;
  out.yamabe_equalization = ploke::yamabe_bochner_geometry::run_discrete_yamabe_flow(
      hub_asymmetry, k_target);
  out.street_bochner = ploke::yamabe_bochner_geometry::audit_bochner_weitzenbock_hodge();

  const double w = std::clamp(braess_curl_weight, 0.0, 1.0);
  const std::array<std::array<double, 2>, 2> Ap = {{{2.0, 0.0}, {0.0, 3.0}}};
  const std::array<std::array<double, 2>, 2> Ah = {{{1.0, -1.0}, {-1.0, 1.0}}};
  const std::array<std::array<double, 2>, 2> Bh = {{{-1.0, 1.0}, {1.0, -1.0}}};
  std::array<std::array<double, 2>, 2> Am{}, Bm{};
  for (int i = 0; i < 2; ++i) {
    for (int j = 0; j < 2; ++j) {
      Am[i][j] = (1.0 - w) * Ap[i][j] + w * Ah[i][j];
      Bm[i][j] = (1.0 - w) * Ap[i][j] + w * Bh[i][j];
    }
  }
  out.routing_hodge = hermeneia::game_hodge_optimistic::decompose_2x2_game_hodge(Am, Bm);
  out.adaptive_routing_dynamics = hermeneia::game_hodge_optimistic::compare_bilinear_saddle_dynamics(
      step_eta, 1.0, 120);

  out.yamabe_routing_certified = out.yamabe_equalization.converged_uniform_curvature &&
                                 out.yamabe_equalization.energy_monotone_decreasing &&
                                 (out.yamabe_equalization.final_fiedler_gap > out.yamabe_equalization.initial_fiedler_gap) &&
                                 out.street_bochner.bochner_vanishing_verified &&
                                 (out.routing_hodge.pythagorean_err < 1e-12) &&
                                 out.adaptive_routing_dynamics.ogda_last_iterate_converges;
  return out;
}

}  // namespace urban::yamabe_accessibility_routing
