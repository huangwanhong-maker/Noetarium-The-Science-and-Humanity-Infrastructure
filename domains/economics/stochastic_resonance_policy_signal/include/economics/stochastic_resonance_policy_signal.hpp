#pragma once

#include <klimax/stochastic_resonance_kramers.hpp>

namespace economics::stochastic_resonance_policy_signal {

struct PolicySignalParams {
  double regime_barrier_dV{2.0};
  double policy_signal_A{0.2};
  double market_noise_D{1.0};
  double business_cycle_omega{0.1};
};

struct PolicySignalReport {
  klimax::stochastic_resonance_kramers::StochasticResResult sr;
  double optimal_market_noise{0.0};
  double snr_efficiency_ratio{0.0}; // SNR(D) / SNR(D*) in (0, 1]
  double low_noise_amplification{0.0};
  bool policy_resonance_certified{false};
};

inline PolicySignalReport analyze_policy_resonance(const PolicySignalParams& p) {
  PolicySignalReport rep{};
  klimax::stochastic_resonance_kramers::StochasticResParams sp{};
  sp.barrier_dV = p.regime_barrier_dV;
  sp.signal_amp_A = p.policy_signal_A;
  sp.active_noise_D = p.market_noise_D;
  sp.drive_freq_omega = p.business_cycle_omega;

  rep.sr = klimax::stochastic_resonance_kramers::analyze_stochastic_resonance(sp);
  rep.optimal_market_noise = rep.sr.optimal_noise_D_star;
  rep.snr_efficiency_ratio = rep.sr.snr_active / std::max(1e-30, rep.sr.snr_peak);
  rep.low_noise_amplification = rep.sr.resonance_gain_vs_low;
  rep.policy_resonance_certified = rep.sr.certified && rep.snr_efficiency_ratio <= 1.0 + 1e-12;
  return rep;
}

} // namespace economics::stochastic_resonance_policy_signal
