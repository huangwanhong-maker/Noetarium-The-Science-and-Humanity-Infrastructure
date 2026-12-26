#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::stochastic_resonance_kramers {

// Benzi-Sutera-Vulpiani / McNamara-Wiesenfeld Stochastic Resonance in a symmetric bistable
// double-well potential V(x) = -(a/2) x^2 + (b/4) x^4:
//   - Wells at x_m = +/- sqrt(a/b), barrier height dV = a^2 / (4 b)
//   - Kramers escape rate: r_K(D) = (a / (pi * sqrt(2))) * exp(-dV / D)
//   - Two-state adiabatic SNR(D) = (pi * A^2 * x_m^2 / D^2) * r_K(D)
//                                = (A^2 * a^2 / (b * sqrt(2))) * exp(-dV / D) / D^2
//   - EXACT UNIQUE OPTIMAL NOISE: D* = dV / 2!
//       d/dD ln SNR(D) = (dV - 2 D) / D^2 = 0  <=>  D* = dV / 2
//       d^2/dD^2 ln SNR(D*) = -2 / (D*)^2 < 0  (strict concave log-peak!)
//   - Certifies strict non-monotonicity: SNR(D*) > SNR(D*/4) and SNR(D*) > SNR(4*D*).

struct StochasticResParams {
  double barrier_dV{2.0};      // potential barrier height dV = a^2/(4b) > 0
  double signal_amp_A{0.2};    // weak sub-threshold periodic forcing amplitude A > 0
  double active_noise_D{1.0};  // active ambient noise intensity D > 0 (default = dV/2 = optimal!)
  double drive_freq_omega{0.1};// periodic signal frequency Omega > 0
};

struct StochasticResResult {
  double barrier_dV{0.0};
  double active_noise_D{0.0};
  double optimal_noise_D_star{0.0};  // exact dV / 2
  double kramers_rate_active{0.0};   // r_K(D)
  double snr_active{0.0};            // SNR(D)
  double snr_peak{0.0};              // SNR(D*)
  double snr_low_noise{0.0};         // SNR(D* / 4)
  double snr_high_noise{0.0};        // SNR(4 * D*)
  double resonance_gain_vs_low{0.0}; // SNR(D*) / SNR(D*/4) = (1/16) * exp(6) = e^6 / 16 ~ 25.21
  double resonance_gain_vs_high{0.0};// SNR(D*) / SNR(4*D*) = 16 * exp(-3/2) ~ 3.57
  double stationarity_err{0.0};      // |d/dD ln SNR(D*)|
  double log_concavity_at_peak{0.0}; // d^2/dD^2 ln SNR(D*) = -2 / (D*)^2 < 0
  double spectral_amp_eta{0.0};      // Lorentzian spectral amplification factor at active D
  bool non_monotone_peak_holds{false};
  std::vector<double> D_sweep;
  std::vector<double> snr_sweep;
  std::vector<double> kramers_sweep;
  bool certified{false};
};

inline double eval_kramers_rate(double dV, double D) noexcept {
  // With b = 1, a = 2*sqrt(dV) => r_K = (2*sqrt(dV) / (pi*sqrt(2))) * exp(-dV/D)
  constexpr double kPi = 3.14159265358979323846;
  const double a = 2.0 * std::sqrt(dV);
  return (a / (kPi * std::sqrt(2.0))) * std::exp(-dV / D);
}

inline double eval_snr(double dV, double A, double D) noexcept {
  // b = 1 => a^2 = 4*dV => C = A^2 * 4 * dV / sqrt(2) = 2*sqrt(2) * A^2 * dV
  const double C = 2.0 * std::sqrt(2.0) * A * A * dV;
  return C * std::exp(-dV / D) / (D * D);
}

inline StochasticResResult analyze_stochastic_resonance(const StochasticResParams& p) {
  StochasticResResult r{};
  const double dV = std::clamp(p.barrier_dV, 0.4, 8.0);
  const double A = std::clamp(p.signal_amp_A, 0.02, 1.0);
  const double D = std::clamp(p.active_noise_D, 0.08, 12.0);
  const double om = std::clamp(p.drive_freq_omega, 0.01, 2.0);

  r.barrier_dV = dV;
  r.active_noise_D = D;
  r.optimal_noise_D_star = 0.5 * dV;

  r.kramers_rate_active = eval_kramers_rate(dV, D);
  r.snr_active = eval_snr(dV, A, D);
  r.snr_peak = eval_snr(dV, A, r.optimal_noise_D_star);
  r.snr_low_noise = eval_snr(dV, A, 0.25 * r.optimal_noise_D_star);
  r.snr_high_noise = eval_snr(dV, A, 4.0 * r.optimal_noise_D_star);

  r.resonance_gain_vs_low = r.snr_peak / std::max(1e-30, r.snr_low_noise);
  r.resonance_gain_vs_high = r.snr_peak / std::max(1e-30, r.snr_high_noise);

  // Exact analytical first & second derivatives of ln SNR(D) at D* = dV/2
  const double d1_log = (dV - 2.0 * r.optimal_noise_D_star) / (r.optimal_noise_D_star * r.optimal_noise_D_star);
  const double d2_log = (-2.0 * dV) / (r.optimal_noise_D_star * r.optimal_noise_D_star * r.optimal_noise_D_star) +
                        2.0 / (r.optimal_noise_D_star * r.optimal_noise_D_star);
  // Note: d/dD(dV/D^2 - 2/D) = -2*dV/D^3 + 2/D^2; at D = dV/2, this equals -2/(D*)^2!
  r.stationarity_err = std::abs(d1_log);
  r.log_concavity_at_peak = d2_log;

  // Lorentzian spectral amplification factor eta(D)
  const double xm2 = 2.0 * std::sqrt(dV); // x_m^2 = a/b = 2*sqrt(dV)
  const double rk2 = 4.0 * r.kramers_rate_active * r.kramers_rate_active;
  r.spectral_amp_eta = (rk2 / (rk2 + om * om)) * ((A * A * xm2) / (D * D));

  r.non_monotone_peak_holds = (r.snr_peak > r.snr_low_noise) &&
                              (r.snr_peak > r.snr_high_noise) &&
                              (r.snr_active <= r.snr_peak + 1e-14);

  // 16-point noise intensity sweep spanning [0.15 * D*, 3.90 * D*]
  r.D_sweep.reserve(16);
  r.snr_sweep.reserve(16);
  r.kramers_sweep.reserve(16);
  for (int i = 0; i < 16; ++i) {
    const double di = r.optimal_noise_D_star * (0.15 + 0.25 * static_cast<double>(i));
    r.D_sweep.push_back(di);
    r.snr_sweep.push_back(eval_snr(dV, A, di));
    r.kramers_sweep.push_back(eval_kramers_rate(dV, di));
  }

  const double expected_low_gain = std::exp(6.0) / 16.0;
  const double expected_high_gain = 16.0 * std::exp(-1.5);
  r.certified = r.non_monotone_peak_holds &&
                (r.stationarity_err < 1e-14) &&
                (std::abs(r.log_concavity_at_peak + 2.0 / (r.optimal_noise_D_star * r.optimal_noise_D_star)) < 1e-12) &&
                (std::abs(r.resonance_gain_vs_low - expected_low_gain) < 1e-10) &&
                (std::abs(r.resonance_gain_vs_high - expected_high_gain) < 1e-10);
  return r;
}

} // namespace klimax::stochastic_resonance_kramers
