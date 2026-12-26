// Geometric Excess-Housekeeping Stochastic Thermodynamics of Payment Circulation,
// Discrete Wasserstein Speed Limits, and Interbank Topological Dirac Synchronization
// (`economics::housekeeping_markets`, ADR 0308).
//
// Composes `klimax::geometric_excess_housekeeping` and `ploke::topological_dirac_sync`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <klimax/geometric_excess_housekeeping.hpp>
#include <ploke/topological_dirac_sync.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace economics::housekeeping_markets {

struct PaymentThermodynamicsDiracAudit {
  // Payment circulation geometric entropy decomposition (excess rebalancing vs cyclic housekeeping)
  double ness_sigma_housekeeping{0.0};
  double ness_sigma_excess{0.0};
  double transient_sigma_total{0.0};
  double transient_sigma_excess{0.0};
  double transient_sigma_housekeeping{0.0};
  double pythagorean_residual{0.0};
  double onsager_orthogonality{0.0};
  double speed_limit_bound{0.0};
  double speed_limit_efficiency{0.0};
  bool speed_limit_satisfied{false};
  // Interbank node-edge massive Topological Dirac spectrum & synchronization
  double dirac_sq_residual{0.0};
  double dirac_spectral_gap{0.0};
  double dirac_sync_order_R{0.0};
  double dirac_edge_mismatch{0.0};
  bool interbank_synchronized{false};
  std::vector<double> skew_grid{};
  std::vector<double> sigma_ex_curve{};
  std::vector<double> sigma_hk_curve{};
};

inline PaymentThermodynamicsDiracAudit audit_payment_thermo_dirac(double payment_drive = 3.0,
                                                                  double liquidity_skew = 0.60,
                                                                  double dirac_mass = 0.50,
                                                                  double bank_coupling = 2.50) {
  if (payment_drive <= 1.0 || liquidity_skew <= 0.1 || liquidity_skew >= 0.85 || dirac_mass < 0.0) {
    throw std::invalid_argument("Invalid payment drive, liquidity skew, or Dirac mass");
  }
  using namespace klimax::geometric_excess_housekeeping;
  using namespace ploke::topological_dirac_sync;

  const std::vector<std::vector<double>> W_pay = {
      {0.0, 1.0, payment_drive},
      {payment_drive, 0.0, 1.0},
      {1.0, payment_drive, 0.0},
  };
  const auto ness = decompose_excess_housekeeping(W_pay, {1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0});
  const double rem = 1.0 - liquidity_skew;
  const auto trans = decompose_excess_housekeeping(W_pay, {liquidity_skew, 0.6 * rem, 0.4 * rem});

  // 4-bank clearing ring + central-bank chord
  const std::vector<Edge> interbank = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {0, 2}};
  const auto dspec = audit_topological_dirac(4, interbank, dirac_mass);
  const auto dsync = simulate_dirac_kuramoto(4, interbank, bank_coupling, 0.20, 0.04, 240);

  PaymentThermodynamicsDiracAudit out{};
  out.ness_sigma_housekeeping = ness.sigma_housekeeping;
  out.ness_sigma_excess = ness.sigma_excess;
  out.transient_sigma_total = trans.sigma_total;
  out.transient_sigma_excess = trans.sigma_excess;
  out.transient_sigma_housekeeping = trans.sigma_housekeeping;
  out.pythagorean_residual = trans.pythagorean_residual;
  out.onsager_orthogonality = trans.onsager_orthogonality;
  out.speed_limit_bound = trans.speed_limit_lower_bound;
  out.speed_limit_efficiency = trans.speed_limit_efficiency;
  out.speed_limit_satisfied = trans.speed_limit_satisfied;
  out.dirac_sq_residual = dspec.supersymmetric_sq_residual;
  out.dirac_spectral_gap = dspec.spectral_gap;
  out.dirac_sync_order_R = dsync.final_node_order_R;
  out.dirac_edge_mismatch = dsync.final_edge_sync_mismatch;
  out.interbank_synchronized = dsync.synchronized;

  for (int i = 0; i <= 8; ++i) {
    const double sk = (1.0 / 3.0) + 0.055 * static_cast<double>(i);
    const double r = 1.0 - sk;
    const auto d = decompose_excess_housekeeping(W_pay, {sk, 0.5 * r, 0.5 * r});
    out.skew_grid.push_back(sk);
    out.sigma_ex_curve.push_back(d.sigma_excess);
    out.sigma_hk_curve.push_back(d.sigma_housekeeping);
  }
  return out;
}

}  // namespace economics::housekeeping_markets
