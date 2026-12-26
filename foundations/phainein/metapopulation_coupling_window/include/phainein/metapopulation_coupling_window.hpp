#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::metapopulation_coupling_window {

// 4-patch cycle metapopulation (C_4, Laplacian eigenvalues {0, 2, 2, 4}, Fiedler lambda_2 = 2.0):
// Local extinction hazard mu > 0 demands minimum recolonization coupling D_min = mu / 2.0.
// Niche heterogeneity delta_r > 0 splits across C_4 with spectral mixing rate lambda_2 * D_edge = 2 * D_edge,
// yielding exact upper diversity threshold D_max = delta_r / 2.0.
// Inside D_min < D_edge < D_max, both metapopulation persistence and spatial niche coexistence hold.
struct MetapopulationAudit {
  double d_edge = 0.40;
  double extinction_mu = 0.30;
  double niche_heterogeneity = 1.60;

  double fiedler_lambda2 = 2.0;
  double d_min = 0.0;                 // mu / 2
  double d_max = 0.0;                 // delta_r / 2
  bool inside_coupling_window = false;
  double window_width = 0.0;          // d_max - d_min

  double persistence_score = 0.0;     // 1 - exp(-2 * d_edge / mu) when d_edge > 0
  double niche_diversity_score = 0.0; // max(0, 1 - 2 * d_edge / delta_r)
  double joint_generativity_score = 0.0;
  double optimal_d_midpoint = 0.0;    // (d_min + d_max) / 2

  // Three kinetic signal-to-noise criteria (ADR 0306 v2.0):
  //   (1) Da_lock = k_rxn / d_edge > 1
  //   (2) SNR_cat = delta_signal / noise_sigma >= 3
  //   (3) tau_coop < tau_gel < tau_par
  double damkohler_lock = 0.0;
  double catalytic_snr = 0.0;
  double tau_coop = 0.25;
  double tau_gel = 1.00;
  double tau_par = 4.00;
  bool all_kinetic_criteria_met = false;

  std::vector<double> d_sweep;
  std::vector<double> persistence_sweep;
  std::vector<double> diversity_sweep;
  std::vector<double> joint_sweep;
};

inline double persistence_at(double d, double mu) noexcept {
  if (d <= 0.0) return 0.0;
  // Exact survival margin: vanishes smoothly at d -> 0, equals 1 - d_min/d for d > d_min
  const double d_min = 0.5 * mu;
  return d <= d_min ? 0.0 : (1.0 - d_min / d);
}

inline double diversity_at(double d, double delta_r) noexcept {
  const double d_max = 0.5 * delta_r;
  return d >= d_max ? 0.0 : (1.0 - d / d_max);
}

inline MetapopulationAudit audit_metapopulation_window(double d_edge = 0.40,
                                                       double extinction_mu = 0.30,
                                                       double niche_heterogeneity = 1.60,
                                                       double k_rxn = 1.20,
                                                       double delta_signal = 0.90,
                                                       double noise_sigma = 0.25) {
  MetapopulationAudit rep{};
  rep.d_edge = std::clamp(d_edge, 0.02, 1.50);
  rep.extinction_mu = std::clamp(extinction_mu, 0.05, 0.80);
  rep.niche_heterogeneity = std::clamp(niche_heterogeneity, 0.60, 3.00);
  rep.fiedler_lambda2 = 2.0;

  rep.d_min = rep.extinction_mu / rep.fiedler_lambda2;
  rep.d_max = rep.niche_heterogeneity / rep.fiedler_lambda2;
  rep.window_width = rep.d_max - rep.d_min;
  rep.inside_coupling_window = (rep.d_edge > rep.d_min && rep.d_edge < rep.d_max);

  rep.persistence_score = persistence_at(rep.d_edge, rep.extinction_mu);
  rep.niche_diversity_score = diversity_at(rep.d_edge, rep.niche_heterogeneity);
  rep.joint_generativity_score = rep.persistence_score * rep.niche_diversity_score;
  // Exact analytic maximizer of (1 - d_min/d)(1 - d/d_max) is geometric mean sqrt(d_min * d_max)!
  rep.optimal_d_midpoint = std::sqrt(rep.d_min * rep.d_max);

  rep.damkohler_lock = k_rxn / rep.d_edge;
  rep.catalytic_snr = delta_signal / std::max(1e-9, noise_sigma);
  rep.all_kinetic_criteria_met =
      (rep.inside_coupling_window && rep.damkohler_lock > 1.0 && rep.catalytic_snr >= 3.0 &&
       rep.tau_coop < rep.tau_gel && rep.tau_gel < rep.tau_par);

  for (int i = 0; i <= 10; ++i) {
    const double d = 0.05 + 0.10 * static_cast<double>(i);  // 0.05 .. 1.05
    const double ps = persistence_at(d, rep.extinction_mu);
    const double dv = diversity_at(d, rep.niche_heterogeneity);
    rep.d_sweep.push_back(d);
    rep.persistence_sweep.push_back(ps);
    rep.diversity_sweep.push_back(dv);
    rep.joint_sweep.push_back(ps * dv);
  }
  return rep;
}

}  // namespace phainein::metapopulation_coupling_window
