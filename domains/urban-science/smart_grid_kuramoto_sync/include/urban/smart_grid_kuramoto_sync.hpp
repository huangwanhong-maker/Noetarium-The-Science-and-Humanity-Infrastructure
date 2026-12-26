#pragma once

#include <ploke/kuramoto_spectral_sync.hpp>

namespace urban::smart_grid_kuramoto_sync {

struct SmartGridSyncParams {
  double line_susceptance_K{3.0};
  double power_imbalance_omega{1.0};
};

struct SmartGridSyncReport {
  ploke::kuramoto_spectral_sync::KuramotoResult kuramoto;
  double sync_stability_margin{0.0};  // K / Kc
  double phase_coherence_pct{0.0};    // 100 * r
  bool grid_sync_certified{false};
};

inline SmartGridSyncReport analyze_smart_grid_sync(const SmartGridSyncParams& p) noexcept {
  SmartGridSyncReport rep{};
  ploke::kuramoto_spectral_sync::KuramotoParams kp{};
  kp.coupling_K = p.line_susceptance_K;
  kp.detuning_omega = p.power_imbalance_omega;

  rep.kuramoto = ploke::kuramoto_spectral_sync::analyze_kuramoto_sync(kp);
  rep.sync_stability_margin = rep.kuramoto.coupling_K / rep.kuramoto.critical_Kc;
  rep.phase_coherence_pct = 100.0 * rep.kuramoto.order_param_r;
  rep.grid_sync_certified = rep.kuramoto.certified;
  return rep;
}

}  // namespace urban::smart_grid_kuramoto_sync
