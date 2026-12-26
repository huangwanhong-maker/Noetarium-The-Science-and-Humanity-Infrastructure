#pragma once

// urban::schrodinger_urban_flows — Dynamic Graph Schrodinger Bridges for Urban
// Mobility & Microclimate Density Interpolation paired with Non-Hermitian
// One-Way Arterial Skin Localization and Spectral Winding.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "klimax/schrodinger_bridges.hpp"
#include "ploke/non_hermitian_skin.hpp"

namespace urban::schrodinger_urban_flows {

struct UrbanBridgeReport {
  bool converged{false};
  double row_marginal_err{0.0};
  double col_marginal_err{0.0};
  double max_interp_mass_err{0.0};
  double kl_bridge{0.0};
  double kl_product{0.0};
  double kl_gain{0.0};
  double natural_evolution_kl{0.0};
  std::vector<double> time_steps;
  std::vector<double> cbd_density_curve;
  std::vector<double> suburb_density_curve;
};

struct ArterialSkinReport {
  double outbound_flow{1.6};
  double inbound_flow{0.7};
  double similarity_err{0.0};
  double obc_eigen_err{0.0};
  int winding_number{0};
  double boundary_piling_fraction{0.0};
  bool skin_localized{false};
  std::vector<double> corridor_pos;
  std::vector<double> mode_density;
};

struct SchrodingerUrbanFlowsReport {
  UrbanBridgeReport urban_bridge;
  ArterialSkinReport arterial_skin;
};

inline SchrodingerUrbanFlowsReport analyze_schrodinger_urban_flows(
    double diffusion_alpha = 0.40,
    double cbd_target_share = 0.65,
    double outbound_flow = 1.60,
    double inbound_flow = 0.70) {
  SchrodingerUrbanFlowsReport rep;

  // 4-district metropolitan graph (CBD=0 connected to inner ring 1,2 and suburb 3)
  const klimax::schrodinger_bridges::Matrix adj = {
      {0, 1, 1, 0},
      {1, 0, 1, 1},
      {1, 1, 0, 1},
      {0, 1, 1, 0},
  };
  const auto k_step = klimax::schrodinger_bridges::make_graph_markov_step(adj, diffusion_alpha);
  const std::vector<double> mu0 = {0.15, 0.25, 0.20, 0.40};
  const double rem = (1.0 - cbd_target_share) / 3.0;
  const std::vector<double> mu1 = {cbd_target_share, rem, rem, rem};

  const auto sb = klimax::schrodinger_bridges::solve_graph_schrodinger_bridge(k_step, mu0, mu1, 6);
  // Check exact natural evolution KL == 0
  const auto km = klimax::schrodinger_bridges::mat_pow(k_step, 6);
  std::vector<double> mu1_nat(4, 0.0);
  for (std::size_t i = 0; i < 4; ++i) {
    for (std::size_t j = 0; j < 4; ++j) mu1_nat[j] += mu0[i] * km[i][j];
  }
  const auto sb_nat = klimax::schrodinger_bridges::solve_graph_schrodinger_bridge(k_step, mu0, mu1_nat, 6);

  rep.urban_bridge.converged = sb.converged;
  rep.urban_bridge.row_marginal_err = sb.row_marginal_err;
  rep.urban_bridge.col_marginal_err = sb.col_marginal_err;
  rep.urban_bridge.max_interp_mass_err = sb.max_interp_mass_err;
  rep.urban_bridge.kl_bridge = sb.kl_bridge_to_prior;
  rep.urban_bridge.kl_product = sb.kl_product_to_prior;
  rep.urban_bridge.kl_gain = sb.kl_optimality_gain;
  rep.urban_bridge.natural_evolution_kl = sb_nat.kl_bridge_to_prior;
  for (std::size_t s = 0; s < sb.interp_densities.size(); ++s) {
    rep.urban_bridge.time_steps.push_back(static_cast<double>(s));
    rep.urban_bridge.cbd_density_curve.push_back(sb.interp_densities[s][0]);
    rep.urban_bridge.suburb_density_curve.push_back(sb.interp_densities[s][3]);
  }

  const auto hn = ploke::non_hermitian_skin::analyze_hatano_nelson(10, outbound_flow, inbound_flow);
  rep.arterial_skin.outbound_flow = outbound_flow;
  rep.arterial_skin.inbound_flow = inbound_flow;
  rep.arterial_skin.similarity_err = hn.similarity_hermitian_err;
  rep.arterial_skin.obc_eigen_err = hn.obc_eigen_max_residual;
  rep.arterial_skin.winding_number = hn.winding_number_at_origin;
  rep.arterial_skin.boundary_piling_fraction = hn.right_half_skin_weight;
  rep.arterial_skin.skin_localized = hn.skin_effect_active;
  for (std::size_t i = 0; i < hn.ground_mode_density.size(); ++i) {
    rep.arterial_skin.corridor_pos.push_back(static_cast<double>(i));
    rep.arterial_skin.mode_density.push_back(hn.ground_mode_density[i]);
  }
  return rep;
}

}  // namespace urban::schrodinger_urban_flows
