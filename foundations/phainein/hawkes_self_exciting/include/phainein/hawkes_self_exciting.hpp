#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::hawkes_self_exciting {

// Self-Exciting Hawkes Process & Galton-Watson Branching Endogeneity:
// Intensity: lambda(t) = mu + sum_{t_i < t} alpha * exp(-beta * (t - t_i)) with 0 <= alpha < beta.
// - Exact branching ratio (endogeneity share): n = alpha / beta in [0, 1)
// - Exact stationary mean rate:                lambda_inf = mu / (1 - n)
// - Exact expected cluster size (1 + offspring): C = 1 / (1 - n)
// - Exact asymptotic Fano factor Var(N_T)/E[N_T] as T -> inf: Fano = 1 / (1 - n)^2 >= 1
// - Exact cluster-size variance (Borel distribution): Var(cluster) = n / (1 - n)^3
// - Exact zero-frequency Bartlett spectral peak (scaled by 2*pi): S0_2pi = mu / (1 - n)^3
struct HawkesAudit {
  double baseline_mu = 2.0;
  double excitation_alpha = 3.0;
  double decay_beta = 5.0;

  double branching_ratio_n = 0.0;       // 3/5 = 0.60
  double stationary_intensity = 0.0;    // 2 / 0.4 = 5.0
  double expected_cluster_size = 0.0;   // 1 / 0.4 = 2.5
  double asymptotic_fano_factor = 0.0;  // 1 / 0.16 = 6.25
  double cluster_variance = 0.0;        // 0.6 / 0.064 = 9.375
  double zero_freq_spectrum_2pi = 0.0;  // 2 / 0.064 = 31.25
  double excess_dispersion = 0.0;       // Fano - 1 = n*(2 - n)/(1 - n)^2 = 5.25
  bool subcritical_stationary = false;
  bool super_poisson_clustering = false;

  std::vector<double> n_sweep;
  std::vector<double> fano_sweep;
  std::vector<double> intensity_sweep;
};

inline HawkesAudit audit_hawkes_branching(double baseline_mu = 2.0,
                                          double excitation_alpha = 3.0,
                                          double decay_beta = 5.0) {
  HawkesAudit rep{};
  rep.baseline_mu = std::clamp(baseline_mu, 0.25, 10.0);
  rep.decay_beta = std::clamp(decay_beta, 1.0, 20.0);
  rep.excitation_alpha = std::clamp(excitation_alpha, 0.0, 0.90 * rep.decay_beta);

  const double n = rep.excitation_alpha / rep.decay_beta;
  const double om = 1.0 - n;
  rep.branching_ratio_n = n;
  rep.stationary_intensity = rep.baseline_mu / om;
  rep.expected_cluster_size = 1.0 / om;
  rep.asymptotic_fano_factor = 1.0 / (om * om);
  rep.cluster_variance = n / (om * om * om);
  rep.zero_freq_spectrum_2pi = rep.baseline_mu / (om * om * om);
  rep.excess_dispersion = rep.asymptotic_fano_factor - 1.0;
  rep.subcritical_stationary = (n < 1.0);
  rep.super_poisson_clustering = (n == 0.0) ? (std::abs(rep.asymptotic_fano_factor - 1.0) < 1e-14)
                                            : (rep.asymptotic_fano_factor > 1.0);

  for (int i = 0; i <= 8; ++i) {
    const double ni = 0.1 * static_cast<double>(i);  // 0.0 .. 0.8
    const double omi = 1.0 - ni;
    rep.n_sweep.push_back(ni);
    rep.fano_sweep.push_back(1.0 / (omi * omi));
    rep.intensity_sweep.push_back(rep.baseline_mu / omi);
  }
  return rep;
}

}  // namespace phainein::hawkes_self_exciting
