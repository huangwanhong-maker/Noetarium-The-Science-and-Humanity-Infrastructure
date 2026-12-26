#pragma once

// economics::bethe_trade_blocs — Latent Trade-Bloc & Supply-Chain Community Recovery
// Across the Kesten-Stigum Detectability Threshold and Hub-Robust Bethe-Hessian Clustering.
// Pure header-only C++20, zero I/O.

#include "phainein/graphon_bethe_hessian.hpp"

#include <cstddef>
#include <vector>

namespace economics::bethe_trade_blocs {

struct TradeBlocDetectabilityReport {
  phainein::graphon_bethe_hessian::RegularBetheReport supercritical_blocs;
  phainein::graphon_bethe_hessian::RegularBetheReport subcritical_blocs;
  phainein::graphon_bethe_hessian::HubRobustnessReport entrepot_hub_audit;
  std::vector<double> mu_sweep;
  std::vector<double> snr_sweep;
  std::vector<double> h_eig1_sweep;
  bool phase_transition_certified = false;
};

[[nodiscard]] inline TradeBlocDetectabilityReport audit_trade_bloc_detectability(
    std::size_t d_in_super = 6,
    std::size_t d_out_super = 1) {
  TradeBlocDetectabilityReport rep;
  rep.supercritical_blocs = phainein::graphon_bethe_hessian::analyze_regular_sbm_bethe(
      8, d_in_super, d_out_super);
  rep.subcritical_blocs = phainein::graphon_bethe_hessian::analyze_regular_sbm_bethe(
      8, 4, 3);
  rep.entrepot_hub_audit = phainein::graphon_bethe_hessian::compare_bethe_vs_adjacency_hub();

  // Sweep fixed-degree d = 7 across (d_in, d_out) = (4,3), (5,2), (6,1), (7,0)
  for (std::size_t din = 4; din <= 7; ++din) {
    const std::size_t dout = 7 - din;
    const auto r = phainein::graphon_bethe_hessian::analyze_regular_sbm_bethe(8, din, dout);
    rep.mu_sweep.push_back(r.community_bias_mu);
    rep.snr_sweep.push_back(r.ks_snr_regular);
    rep.h_eig1_sweep.push_back(r.h_eig1_community);
  }

  rep.phase_transition_certified = (rep.supercritical_blocs.above_ks_regular &&
                                    rep.supercritical_blocs.negative_eigenvalue_count == 2 &&
                                    rep.supercritical_blocs.recovery_accuracy > 0.999 &&
                                    !rep.subcritical_blocs.above_ks_regular &&
                                    rep.subcritical_blocs.negative_eigenvalue_count == 1 &&
                                    rep.entrepot_hub_audit.bethe_recovers_perfectly &&
                                    rep.entrepot_hub_audit.bethe_advantage > 0.05);
  return rep;
}

}  // namespace economics::bethe_trade_blocs
