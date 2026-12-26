// Perron-Frobenius Metastable Metropolitan Commuting Basins, Koopman Urban
// Density Linearization, and Quantum-Walk Street Search (`urban::koopman_urban_dynamics`, ADR 0310).
//
// Composes `klimax::koopman_edmd` and `ploke::quantum_walks_spectral_zeta`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <klimax/koopman_edmd.hpp>
#include <ploke/quantum_walks_spectral_zeta.hpp>

#include <cmath>
#include <cstddef>
#include <vector>

namespace urban::koopman_urban_dynamics {

struct UrbanKoopmanQuantumAudit {
  // Perron-Frobenius metastable commuting sub-regions
  double bridge_leakage_eps{0.05};
  double metastable_lambda_2{0.90};
  double implied_timescale_tau{0.0};
  double basin_coherence_rho{0.95};
  double pf_eigen_residual{0.0};
  // Exact Koopman EDMD urban growth linearization
  double koopman_recovery_err{0.0};
  bool koopman_exact{false};
  // Continuous-Time Quantum Walk vs Classical Diffusion on 4-plaza urban core K_4
  double ctqw_unitarity_err{0.0};
  double ctqw_revival_fidelity{0.0};
  double ctqw_max_target_prob{0.0};
  std::vector<double> time_grid{};
  std::vector<double> quantum_origin_curve{};
  std::vector<double> quantum_target_curve{};
  std::vector<double> classical_target_curve{};
};

inline UrbanKoopmanQuantumAudit audit_urban_koopman_quantum(double bridge_eps = 0.05,
                                                            double intra_mix = 0.35,
                                                            double koopman_alpha = 0.85,
                                                            double koopman_beta = 0.60) {
  using namespace klimax::koopman_edmd;
  using namespace ploke::quantum_walks_spectral_zeta;

  const auto pf = audit_perron_frobenius_basins(bridge_eps, intra_mix);
  const auto kp = audit_koopman_edmd(koopman_alpha, koopman_beta, 20);
  const std::vector<std::vector<double>> K4 = {
      {0, 1, 1, 1}, {1, 0, 1, 1}, {1, 1, 0, 1}, {1, 1, 1, 0}
  };
  const auto qw = simulate_ctqw(K4, 0, 1, 3.14159265358979323846, 40);

  UrbanKoopmanQuantumAudit out{};
  out.bridge_leakage_eps = bridge_eps;
  out.metastable_lambda_2 = pf.lambda_2_metastable;
  out.implied_timescale_tau = pf.implied_timescale_tau;
  out.basin_coherence_rho = pf.basin_coherence_rho;
  out.pf_eigen_residual = pf.power_iter_residual;
  out.koopman_recovery_err = kp.matrix_recovery_error;
  out.koopman_exact = kp.exact_closure_verified;
  out.ctqw_unitarity_err = qw.unitarity_error;
  out.ctqw_revival_fidelity = qw.revival_fidelity;
  out.ctqw_max_target_prob = qw.max_target_prob_quantum;
  out.time_grid = qw.time_grid;
  out.quantum_origin_curve = qw.quantum_origin_curve;
  out.quantum_target_curve = qw.quantum_target_curve;
  out.classical_target_curve = qw.classical_target_curve;
  return out;
}

}  // namespace urban::koopman_urban_dynamics
