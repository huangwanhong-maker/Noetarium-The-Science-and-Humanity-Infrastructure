// Higher-Order Topological Dirac-Kuramoto Metropolitan Rhythm Synchronization
// and Geometric Excess-Housekeeping Urban Commuter Speed Limits
// (`urban::dirac_urban_sync`, ADR 0308).
//
// Composes `ploke::topological_dirac_sync` and `klimax::geometric_excess_housekeeping`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <klimax/geometric_excess_housekeeping.hpp>
#include <ploke/topological_dirac_sync.hpp>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace urban::dirac_urban_sync {

struct UrbanDiracMobilityAudit {
  // Massive Topological Dirac spectrum on 4-plaza + 5-arterial metropolitan complex
  double dirac_sq_residual{0.0};
  double dirac_dispersion_residual{0.0};
  double dirac_mass_gap{0.0};
  std::size_t dirac_harmonic_modes{0};
  // Higher-order coupled plaza-node & arterial-edge rhythm synchronization
  double initial_plaza_order_R{0.0};
  double final_plaza_order_R{0.0};
  double final_corridor_mismatch{0.0};
  bool metropolitan_sync_achieved{false};
  // Geometric Excess-Housekeeping decomposition of commuter OD mobility
  double commuter_sigma_total{0.0};
  double commuter_sigma_excess{0.0};
  double commuter_sigma_housekeeping{0.0};
  double commuter_pythagorean_residual{0.0};
  double commuter_speed_limit_bound{0.0};
  double commuter_speed_limit_efficiency{0.0};
  bool speed_limit_holds{false};
  std::vector<double> time_grid{};
  std::vector<double> plaza_R_curve{};
  std::vector<double> corridor_mismatch_curve{};
};

inline UrbanDiracMobilityAudit audit_urban_dirac_mobility(double dirac_mass = 0.60,
                                                          double sync_coupling = 2.50,
                                                          double rush_hour_drive = 3.50,
                                                          double cbd_concentration = 0.65) {
  if (dirac_mass < 0.0 || sync_coupling < 0.0 || rush_hour_drive <= 1.0 ||
      cbd_concentration <= 0.1 || cbd_concentration >= 0.85) {
    throw std::invalid_argument("Invalid urban Dirac-mobility parameters");
  }
  using namespace ploke::topological_dirac_sync;
  using namespace klimax::geometric_excess_housekeeping;

  // 4-plaza ring + cross-town arterial chord (n0=4, n1=5 -> beta_0=1, beta_1=2 -> 3 zero modes!)
  const std::vector<Edge> metro = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {0, 2}};
  const auto spec = audit_topological_dirac(4, metro, dirac_mass);
  const auto sync = simulate_dirac_kuramoto(4, metro, sync_coupling, 0.20, 0.04, 240);

  // 3-zone metropolitan commuter ring (CBD, Inner Ring, Suburb) under peak directional drive
  const std::vector<std::vector<double>> W_comm = {
      {0.0, 1.0, rush_hour_drive},
      {rush_hour_drive, 0.0, 1.0},
      {1.0, rush_hour_drive, 0.0},
  };
  const double rem = 1.0 - cbd_concentration;
  const auto mob = decompose_excess_housekeeping(W_comm, {cbd_concentration, 0.6 * rem, 0.4 * rem});

  UrbanDiracMobilityAudit out{};
  out.dirac_sq_residual = spec.supersymmetric_sq_residual;
  out.dirac_dispersion_residual = spec.dispersion_residual;
  out.dirac_mass_gap = spec.spectral_gap;
  out.dirac_harmonic_modes = spec.harmonic_zero_modes;
  out.initial_plaza_order_R = sync.initial_node_order_R;
  out.final_plaza_order_R = sync.final_node_order_R;
  out.final_corridor_mismatch = sync.final_edge_sync_mismatch;
  out.metropolitan_sync_achieved = sync.synchronized;
  out.commuter_sigma_total = mob.sigma_total;
  out.commuter_sigma_excess = mob.sigma_excess;
  out.commuter_sigma_housekeeping = mob.sigma_housekeeping;
  out.commuter_pythagorean_residual = mob.pythagorean_residual;
  out.commuter_speed_limit_bound = mob.speed_limit_lower_bound;
  out.commuter_speed_limit_efficiency = mob.speed_limit_efficiency;
  out.speed_limit_holds = mob.speed_limit_satisfied;
  out.time_grid = sync.time_grid;
  out.plaza_R_curve = sync.node_R_curve;
  out.corridor_mismatch_curve = sync.edge_mismatch_curve;
  return out;
}

}  // namespace urban::dirac_urban_sync
