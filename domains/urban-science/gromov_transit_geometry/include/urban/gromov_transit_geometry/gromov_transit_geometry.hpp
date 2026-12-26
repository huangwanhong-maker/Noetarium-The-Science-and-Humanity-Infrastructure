#pragma once

// urban::gromov_transit_geometry — Gromov Delta-Hyperbolicity of Urban Transit
// Topologies (Hierarchical Hub-and-Spoke Trees vs. Ring-Grid Fabrics),
// Coordinate-Free Gromov-Wasserstein Link Criticality, and Simplicial
// Neighborhood Adoption Tipping + Non-Orientable Civic Voting Topology.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "hermeneia/nonorientable_simplicial.hpp"
#include "ploke/gromov_hyperbolicity_gw.hpp"

namespace urban::gromov_transit_geometry {

struct TransitGeometryReport {
  double hub_tree_delta{0.0};
  double grid_ring_delta{0.0};
  double grid_relative_delta{0.0};
  double gw_isometry_err{0.0};
  double gw_ring_vs_tree_dist{0.0};
  double gw_cut_link_dist{0.0};
  double gw_cut_link_sq{0.0};
};

struct NeighborhoodAdoptionReport {
  double peer_beta1{0.70};
  double group_beta2{3.60};
  bool explosive_tipping{false};
  double saddle_node_beta1{1.0};
  double bistability_width{0.0};
  double jump_adoption_size{0.0};
  double low_seed_rho{0.0};
  double high_seed_rho{0.0};
  int civic_condorcet_w1{0};
  int civic_double_cover_chi{0};
  std::vector<double> beta1_sweep;
  std::vector<double> forward_curve;
  std::vector<double> backward_curve;
};

struct GromovTransitReport {
  TransitGeometryReport transit_geometry;
  NeighborhoodAdoptionReport adoption;
};

inline GromovTransitReport analyze_gromov_transit_geometry(
    double peer_beta1 = 0.70, double group_beta2 = 3.60) {
  GromovTransitReport rep;

  // Compare 6-node hierarchical hub-and-spoke transit tree vs. 6-node cycle ring C_6 vs. cut path P_6
  const ploke::gromov_hyperbolicity_gw::DistMatrix tree6 = {
      {0, 1, 1, 0, 0, 0},
      {1, 0, 0, 1, 1, 0},
      {1, 0, 0, 0, 0, 1},
      {0, 1, 0, 0, 0, 0},
      {0, 1, 0, 0, 0, 0},
      {0, 0, 1, 0, 0, 0},
  };
  const ploke::gromov_hyperbolicity_gw::DistMatrix ring6 = {
      {0, 1, 0, 0, 0, 1},
      {1, 0, 1, 0, 0, 0},
      {0, 1, 0, 1, 0, 0},
      {0, 0, 1, 0, 1, 0},
      {0, 0, 0, 1, 0, 1},
      {1, 0, 0, 0, 1, 0},
  };
  const ploke::gromov_hyperbolicity_gw::DistMatrix cut6 = {
      {0, 1, 0, 0, 0, 0},
      {1, 0, 1, 0, 0, 0},
      {0, 1, 0, 1, 0, 0},
      {0, 0, 1, 0, 1, 0},
      {0, 0, 0, 1, 0, 1},
      {0, 0, 0, 0, 1, 0},
  };
  const auto dt = ploke::gromov_hyperbolicity_gw::shortest_path_metric(tree6);
  const auto dr = ploke::gromov_hyperbolicity_gw::shortest_path_metric(ring6);
  const auto dc = ploke::gromov_hyperbolicity_gw::shortest_path_metric(cut6);

  const auto ht = ploke::gromov_hyperbolicity_gw::compute_gromov_hyperbolicity(dt);
  const auto hr = ploke::gromov_hyperbolicity_gw::compute_gromov_hyperbolicity(dr);
  const auto gw_iso = ploke::gromov_hyperbolicity_gw::compute_exact_gw2_uniform(
      dt, ploke::gromov_hyperbolicity_gw::permute_metric(dt, {4, 2, 0, 5, 1, 3}));
  const auto gw_rt = ploke::gromov_hyperbolicity_gw::compute_exact_gw2_uniform(dr, dt);
  const auto gw_cut = ploke::gromov_hyperbolicity_gw::compute_exact_gw2_uniform(dr, dc);

  rep.transit_geometry.hub_tree_delta = ht.delta_hyperbolicity;
  rep.transit_geometry.grid_ring_delta = hr.delta_hyperbolicity;
  rep.transit_geometry.grid_relative_delta = hr.relative_hyperbolicity;
  rep.transit_geometry.gw_isometry_err = gw_iso.gw2_distance;
  rep.transit_geometry.gw_ring_vs_tree_dist = gw_rt.gw2_distance;
  rep.transit_geometry.gw_cut_link_dist = gw_cut.gw2_distance;
  rep.transit_geometry.gw_cut_link_sq = gw_cut.gw2_squared;

  // Higher-order neighborhood green-tech adoption tipping & non-orientable Condorcet voting
  const auto sc = hermeneia::nonorientable_simplicial::analyze_simplicial_contagion(peer_beta1, group_beta2, 1.0);
  const auto tc = hermeneia::nonorientable_simplicial::audit_condorcet_surface(
      {{0, 1, -1}, {-1, 0, 1}, {1, -1, 0}});

  rep.adoption.peer_beta1 = sc.beta1;
  rep.adoption.group_beta2 = sc.beta2;
  rep.adoption.explosive_tipping = sc.explosive_regime;
  rep.adoption.saddle_node_beta1 = sc.saddle_node_beta1;
  rep.adoption.bistability_width = sc.bistability_width;
  rep.adoption.jump_adoption_size = sc.explosive_jump_size;
  rep.adoption.low_seed_rho = sc.forward_final_rho;
  rep.adoption.high_seed_rho = sc.backward_final_rho;
  rep.adoption.civic_condorcet_w1 = tc.stiefel_whitney_w1;
  rep.adoption.civic_double_cover_chi = tc.double_cover_euler;
  rep.adoption.beta1_sweep = sc.beta1_sweep;
  rep.adoption.forward_curve = sc.rho_forward_sweep;
  rep.adoption.backward_curve = sc.rho_backward_sweep;
  return rep;
}

}  // namespace urban::gromov_transit_geometry
