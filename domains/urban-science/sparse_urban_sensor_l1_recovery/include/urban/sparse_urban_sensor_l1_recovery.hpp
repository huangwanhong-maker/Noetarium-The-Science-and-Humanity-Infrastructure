#pragma once

#include <phainein/compressed_sensing_rip_l1.hpp>

namespace urban::sparse_urban_sensor_l1_recovery {

struct SensorRecoveryParams {
  double frame_coherence_c{0.5};
  double leak_magnitude_s{6.0};
};

struct SensorRecoveryReport {
  phainein::compressed_sensing_rip_l1::CompressedSensingResult cs;
  double l1_localization_err{0.0};
  double l2_false_alarm_leakage{0.0}; // |x_l2[1]| + |x_l2[2]|
  double welch_efficiency_gap{0.0};   // mu(A) - mu_Welch
  bool sensor_recovery_certified{false};
};

inline SensorRecoveryReport analyze_sensor_recovery(const SensorRecoveryParams& p) {
  SensorRecoveryReport rep{};
  phainein::compressed_sensing_rip_l1::CompressedSensingParams cp{};
  cp.frame_cosine_c = p.frame_coherence_c;
  cp.signal_amp_s = p.leak_magnitude_s;

  rep.cs = phainein::compressed_sensing_rip_l1::analyze_compressed_sensing(cp);
  rep.l1_localization_err = rep.cs.l1_recovery_err;
  rep.l2_false_alarm_leakage = std::abs(rep.cs.x_l2_pinv[1]) + std::abs(rep.cs.x_l2_pinv[2]);
  rep.welch_efficiency_gap = rep.cs.mutual_coherence_mu - rep.cs.welch_lower_bound;
  rep.sensor_recovery_certified = rep.cs.certified;
  return rep;
}

} // namespace urban::sparse_urban_sensor_l1_recovery
