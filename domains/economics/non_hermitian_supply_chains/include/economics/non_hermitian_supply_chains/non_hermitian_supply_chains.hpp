#pragma once

// economics::non_hermitian_supply_chains — Non-Hermitian Hatano-Nelson Asymmetric
// Supply-Chain Skin Localization, PT-Symmetric Credit Exceptional Points, and
// Graph Schrodinger Bridge Minimum-KL Interbank Liquidity Reallocation.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "klimax/schrodinger_bridges.hpp"
#include "ploke/non_hermitian_skin.hpp"

namespace economics::non_hermitian_supply_chains {

struct SupplyChainSkinReport {
  double t_forward{1.8};
  double t_backward{0.6};
  double similarity_hermitian_err{0.0};
  double obc_eigen_max_res{0.0};
  double obc_spectral_radius{0.0};
  double pbc_spectral_radius{0.0};
  double pbc_ellipse_area{0.0};
  int spectral_winding{0};
  double boundary_skin_weight{0.0};
  bool skin_effect_active{false};
  bool pt_unbroken{true};
  double pt_discriminant{0.0};
  std::vector<double> site_index;
  std::vector<double> skin_density;
};

struct LiquidityBridgeReport {
  bool converged{false};
  double row_marginal_err{0.0};
  double col_marginal_err{0.0};
  double max_interp_mass_err{0.0};
  double kl_bridge{0.0};
  double kl_product{0.0};
  double kl_optimality_gain{0.0};
  std::vector<double> step_grid;
  std::vector<double> hub0_trajectory;
  std::vector<double> hub2_trajectory;
};

struct NonHermitianSupplyReport {
  SupplyChainSkinReport supply_skin;
  LiquidityBridgeReport liquidity_bridge;
};

inline NonHermitianSupplyReport analyze_non_hermitian_supply_chains(
    double t_forward = 1.80,
    double t_backward = 0.60,
    double pt_gain_loss = 0.60,
    double bridge_alpha = 0.45) {
  NonHermitianSupplyReport rep;

  const auto hn = ploke::non_hermitian_skin::analyze_hatano_nelson(12, t_forward, t_backward);
  const auto pt = ploke::non_hermitian_skin::analyze_pt_symmetric_dimer(1.0, pt_gain_loss);

  rep.supply_skin.t_forward = t_forward;
  rep.supply_skin.t_backward = t_backward;
  rep.supply_skin.similarity_hermitian_err = hn.similarity_hermitian_err;
  rep.supply_skin.obc_eigen_max_res = hn.obc_eigen_max_residual;
  rep.supply_skin.obc_spectral_radius = hn.obc_spectral_radius;
  rep.supply_skin.pbc_spectral_radius = hn.pbc_spectral_radius;
  rep.supply_skin.pbc_ellipse_area = hn.pbc_ellipse_area;
  rep.supply_skin.spectral_winding = hn.winding_number_at_origin;
  rep.supply_skin.boundary_skin_weight = hn.right_half_skin_weight;
  rep.supply_skin.skin_effect_active = hn.skin_effect_active;
  rep.supply_skin.pt_unbroken = pt.pt_unbroken;
  rep.supply_skin.pt_discriminant = pt.discriminant;
  for (std::size_t i = 0; i < hn.ground_mode_density.size(); ++i) {
    rep.supply_skin.site_index.push_back(static_cast<double>(i));
    rep.supply_skin.skin_density.push_back(hn.ground_mode_density[i]);
  }

  // 4-hub interbank clearing ring dynamic Schrodinger Bridge
  const klimax::schrodinger_bridges::Matrix adj = {
      {0, 1, 0, 1},
      {1, 0, 1, 0},
      {0, 1, 0, 1},
      {1, 0, 1, 0},
  };
  const auto k_step = klimax::schrodinger_bridges::make_graph_markov_step(adj, bridge_alpha);
  const std::vector<double> mu0 = {0.70, 0.10, 0.10, 0.10};
  const std::vector<double> mu1 = {0.10, 0.20, 0.60, 0.10};
  const auto sb = klimax::schrodinger_bridges::solve_graph_schrodinger_bridge(k_step, mu0, mu1, 6);

  rep.liquidity_bridge.converged = sb.converged;
  rep.liquidity_bridge.row_marginal_err = sb.row_marginal_err;
  rep.liquidity_bridge.col_marginal_err = sb.col_marginal_err;
  rep.liquidity_bridge.max_interp_mass_err = sb.max_interp_mass_err;
  rep.liquidity_bridge.kl_bridge = sb.kl_bridge_to_prior;
  rep.liquidity_bridge.kl_product = sb.kl_product_to_prior;
  rep.liquidity_bridge.kl_optimality_gain = sb.kl_optimality_gain;
  for (std::size_t s = 0; s < sb.interp_densities.size(); ++s) {
    rep.liquidity_bridge.step_grid.push_back(static_cast<double>(s));
    rep.liquidity_bridge.hub0_trajectory.push_back(sb.interp_densities[s][0]);
    rep.liquidity_bridge.hub2_trajectory.push_back(sb.interp_densities[s][2]);
  }
  return rep;
}

}  // namespace economics::non_hermitian_supply_chains
