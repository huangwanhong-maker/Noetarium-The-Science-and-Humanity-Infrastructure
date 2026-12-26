#pragma once

// economics::hodge_optimistic_markets — Candogan Exact Potential-Harmonic Game Hodge
// Decomposition of Oligopoly vs Zero-Sum Market-Making Games, Symplectic vs Optimistic
// Last-Iterate Saddle Dynamics (OGDA), and Bochner-Weitzenbock Spectral Clearing Risk Gaps.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include "hermeneia/game_hodge_optimistic.hpp"
#include "ploke/yamabe_bochner_geometry.hpp"

namespace economics::hodge_optimistic_markets {

struct HodgeOptimisticMarketsAudit {
  hermeneia::game_hodge_optimistic::GameHodgeReport potential_oligopoly;
  hermeneia::game_hodge_optimistic::GameHodgeReport harmonic_market_making;
  hermeneia::game_hodge_optimistic::GameHodgeReport mixed_strategic_market;
  hermeneia::game_hodge_optimistic::BilinearDynamicsReport saddle_dynamics;
  ploke::yamabe_bochner_geometry::BochnerHodgeReport clearing_bochner;
  bool hodge_market_certified{false};
};

inline HodgeOptimisticMarketsAudit audit_hodge_optimistic_markets(
    double mix_weight = 0.50, double step_eta = 0.25, double coupling_a = 1.0) {
  HodgeOptimisticMarketsAudit out;
  const double w = std::clamp(mix_weight, 0.0, 1.0);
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
  out.potential_oligopoly = hermeneia::game_hodge_optimistic::decompose_2x2_game_hodge(Ap, Ap);
  out.harmonic_market_making = hermeneia::game_hodge_optimistic::decompose_2x2_game_hodge(Ah, Bh);
  out.mixed_strategic_market = hermeneia::game_hodge_optimistic::decompose_2x2_game_hodge(Am, Bm);
  out.saddle_dynamics = hermeneia::game_hodge_optimistic::compare_bilinear_saddle_dynamics(step_eta, coupling_a, 120);
  out.clearing_bochner = ploke::yamabe_bochner_geometry::audit_bochner_weitzenbock_hodge();

  out.hodge_market_certified = (out.potential_oligopoly.harmonic_norm_sq < 1e-12) &&
                               (out.harmonic_market_making.potential_norm_sq < 1e-12) &&
                               (out.mixed_strategic_market.pythagorean_err < 1e-12) &&
                               out.saddle_dynamics.gda_diverges &&
                               out.saddle_dynamics.symplectic_conserves_H &&
                               out.saddle_dynamics.ogda_last_iterate_converges &&
                               out.clearing_bochner.bochner_vanishing_verified;
  return out;
}

}  // namespace economics::hodge_optimistic_markets
