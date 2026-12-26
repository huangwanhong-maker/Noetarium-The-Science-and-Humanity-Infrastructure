#pragma once

#include <ploke/tropical_eigen_maxplus_sync.hpp>

namespace urban::maxplus_rail_buffer_propagation {

struct RailSyncParams {
  double turnaround_min{2.0};
  double leg_ab_min{5.0};
  double leg_ba_min{3.0};
  double leg_bc_min{4.0};
  double leg_ca_min{6.0};
  double initial_delay_min{3.0};
  double recovery_buffer_min{1.5};
};

struct RailSyncReport {
  ploke::tropical_eigen_maxplus_sync::MaxPlusSyncResult sync;
  double minimum_headway_min{0.0};     // lambda
  double persistent_knockon_min{0.0};  // buffered residual delay
  double buffer_absorption_min{0.0};   // shock - buffered residual
  bool rail_sync_certified{false};
};

inline RailSyncReport analyze_rail_sync(const RailSyncParams& p) {
  RailSyncReport rep{};
  ploke::tropical_eigen_maxplus_sync::MaxPlusSyncParams mp{};
  mp.self_dwell = p.turnaround_min;
  mp.leg_01 = p.leg_ab_min;
  mp.leg_10 = p.leg_ba_min;
  mp.leg_12 = p.leg_bc_min;
  mp.leg_20 = p.leg_ca_min;
  mp.shock_delay = p.initial_delay_min;
  mp.buffer_slack = p.recovery_buffer_min;

  rep.sync = ploke::tropical_eigen_maxplus_sync::analyze_maxplus_sync(mp);
  rep.minimum_headway_min = rep.sync.maxplus_eigenvalue;
  rep.persistent_knockon_min = rep.sync.buffered_residual_delay;
  rep.buffer_absorption_min = rep.sync.shock_delay - rep.sync.buffered_residual_delay;
  rep.rail_sync_certified = rep.sync.certified;
  return rep;
}

} // namespace urban::maxplus_rail_buffer_propagation
