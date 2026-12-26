#pragma once

#include <phainein/kalman_riccati_steady.hpp>

namespace economics::kalman_macro_nowcasting_riccati {

struct MacroNowcastParams {
  double gdp_persistence_a{0.8};
  double shock_variance_Q{1.0};
  double survey_noise_R{2.0};
};

struct MacroNowcastReport {
  phainein::kalman_riccati_steady::KalmanRiccatiResult kalman;
  double optimal_nowcast_weight{0.0}; // K*
  double steady_nowcast_mse{0.0};     // P_post
  double noise_filtering_pct{0.0};    // 100 * (R - P_post) / R
  bool nowcasting_certified{false};
};

inline MacroNowcastReport analyze_macro_nowcast(const MacroNowcastParams& p) {
  MacroNowcastReport rep{};
  phainein::kalman_riccati_steady::KalmanRiccatiParams kp{};
  kp.persist_a = p.gdp_persistence_a;
  kp.process_Q = p.shock_variance_Q;
  kp.obs_noise_R = p.survey_noise_R;

  rep.kalman = phainein::kalman_riccati_steady::analyze_kalman_riccati(kp);
  rep.optimal_nowcast_weight = rep.kalman.kalman_gain_K;
  rep.steady_nowcast_mse = rep.kalman.posterior_var;
  rep.noise_filtering_pct = 100.0 * rep.kalman.raw_obs_gain_frac;
  rep.nowcasting_certified = rep.kalman.certified;
  return rep;
}

} // namespace economics::kalman_macro_nowcasting_riccati
