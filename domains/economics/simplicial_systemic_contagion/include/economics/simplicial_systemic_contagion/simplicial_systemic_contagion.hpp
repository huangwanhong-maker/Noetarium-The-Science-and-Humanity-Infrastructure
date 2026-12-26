#pragma once

// economics::simplicial_systemic_contagion — Higher-Order 2-Simplex Explosive
// Interbank Crisis Contagion, Non-Orientable Condorcet Preference Surface Topology
// (arXiv:2601.07283), and Gromov-Wasserstein Market Network Structural Vulnerability.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "hermeneia/nonorientable_simplicial.hpp"
#include "ploke/gromov_hyperbolicity_gw.hpp"

namespace economics::simplicial_systemic_contagion {

struct SimplicialCrisisReport {
  double beta1{0.75};
  double beta2{3.50};
  bool explosive_regime{false};
  double saddle_node_beta1{1.0};
  double bistability_width{0.0};
  double explosive_jump_size{0.0};
  bool in_bistable_zone{false};
  double forward_final_rho{0.0};
  double backward_final_rho{0.0};
  double ode_fixed_point_err{0.0};
  int condorcet_w1{0};
  int condorcet_double_cover_euler{0};
  int transitive_w1{0};
  std::vector<double> beta1_sweep;
  std::vector<double> rho_forward_sweep;
  std::vector<double> rho_backward_sweep;
};

struct MarketGromovReport {
  double tree_delta_hyperbolicity{0.0};
  double ring_delta_hyperbolicity{0.0};
  double gw_isometry_err{0.0};
  double gw_link_disruption_dist{0.0};
  double gw_link_disruption_sq{0.0};
};

struct SimplicialSystemicReport {
  SimplicialCrisisReport crisis;
  MarketGromovReport market_geometry;
};

inline SimplicialSystemicReport analyze_simplicial_systemic_contagion(
    double beta1 = 0.75, double beta2 = 3.50, double mu = 1.0) {
  SimplicialSystemicReport rep;

  const auto sc = hermeneia::nonorientable_simplicial::analyze_simplicial_contagion(beta1, beta2, mu);
  const auto tc = hermeneia::nonorientable_simplicial::audit_condorcet_surface(
      {{0, 1, -1}, {-1, 0, 1}, {1, -1, 0}});
  const auto tt = hermeneia::nonorientable_simplicial::audit_condorcet_surface(
      {{0, 1, 1}, {-1, 0, 1}, {-1, -1, 0}});

  rep.crisis.beta1 = sc.beta1;
  rep.crisis.beta2 = sc.beta2;
  rep.crisis.explosive_regime = sc.explosive_regime;
  rep.crisis.saddle_node_beta1 = sc.saddle_node_beta1;
  rep.crisis.bistability_width = sc.bistability_width;
  rep.crisis.explosive_jump_size = sc.explosive_jump_size;
  rep.crisis.in_bistable_zone = sc.in_bistable_zone;
  rep.crisis.forward_final_rho = sc.forward_final_rho;
  rep.crisis.backward_final_rho = sc.backward_final_rho;
  rep.crisis.ode_fixed_point_err = sc.ode_fixed_point_err;
  rep.crisis.condorcet_w1 = tc.stiefel_whitney_w1;
  rep.crisis.condorcet_double_cover_euler = tc.double_cover_euler;
  rep.crisis.transitive_w1 = tt.stiefel_whitney_w1;
  rep.crisis.beta1_sweep = sc.beta1_sweep;
  rep.crisis.rho_forward_sweep = sc.rho_forward_sweep;
  rep.crisis.rho_backward_sweep = sc.rho_backward_sweep;

  // Gromov hyperbolicity & GW_2 structural vulnerability of clearing ring C_4 vs disrupted path P_4
  const ploke::gromov_hyperbolicity_gw::DistMatrix c4 = {
      {0, 1, 0, 1}, {1, 0, 1, 0}, {0, 1, 0, 1}, {1, 0, 1, 0}
  };
  const ploke::gromov_hyperbolicity_gw::DistMatrix p4 = {
      {0, 1, 0, 0}, {1, 0, 1, 0}, {0, 1, 0, 1}, {0, 0, 1, 0}
  };
  const auto dc4 = ploke::gromov_hyperbolicity_gw::shortest_path_metric(c4);
  const auto dp4 = ploke::gromov_hyperbolicity_gw::shortest_path_metric(p4);
  const auto hc4 = ploke::gromov_hyperbolicity_gw::compute_gromov_hyperbolicity(dc4);
  const auto hp4 = ploke::gromov_hyperbolicity_gw::compute_gromov_hyperbolicity(dp4);
  const auto gw_iso = ploke::gromov_hyperbolicity_gw::compute_exact_gw2_uniform(
      dc4, ploke::gromov_hyperbolicity_gw::permute_metric(dc4, {2, 3, 0, 1}));
  const auto gw_cut = ploke::gromov_hyperbolicity_gw::compute_exact_gw2_uniform(dc4, dp4);

  rep.market_geometry.tree_delta_hyperbolicity = hp4.delta_hyperbolicity;
  rep.market_geometry.ring_delta_hyperbolicity = hc4.delta_hyperbolicity;
  rep.market_geometry.gw_isometry_err = gw_iso.gw2_distance;
  rep.market_geometry.gw_link_disruption_sq = gw_cut.gw2_squared;
  rep.market_geometry.gw_link_disruption_dist = gw_cut.gw2_distance;

  return rep;
}

}  // namespace economics::simplicial_systemic_contagion
