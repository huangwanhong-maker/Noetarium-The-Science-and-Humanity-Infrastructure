#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::quantum_wasserstein_ot {

// Noncommutative 1-Qubit Quantum Optimal Transport, Uhlmann Fidelity & Fuchs-van de Graaf Bounds:
// Qubit density states rho = (1/2)*(I + r_x * sigma_x), sigma = (1/2)*(I + s_z * sigma_z), |r_x| <= 1, |s_z| <= 1.
// - Exact Quantum Trace Distance (Bloch W1):    T(rho, sigma) = (1/2) * sqrt(r_x^2 + s_z^2)
//   (At canonical r_x = 3/5, s_z = 4/5: T = 1/2 exact!)
// - Exact Uhlmann Fidelity:                     F(rho, sigma) = (1/2) * (1 + sqrt((1 - r_x^2)*(1 - s_z^2)))
//   (At canonical r_x = 3/5, s_z = 4/5: F = (1/2)*(1 + 12/25) = 37/50 = 0.74 exact!)
// - Exact Fuchs-van de Graaf Sandwich:          1 - sqrt(F) <= T(rho, sigma) <= sqrt(1 - F)
// - Exact Noncommutative Frobenius Commutator:  ||[rho, sigma]||_F = |r_x * s_z| / sqrt(2) > 0 (when r_x, s_z != 0!)
// - Exact Bures Squared Distance:               D_Bures^2 = 2 * (1 - sqrt(F))
struct QuantumOtAudit {
  double bloch_rx = 0.60;
  double bloch_sz = 0.80;

  double trace_distance_T = 0.0;       // 0.50 exact
  double uhlmann_fidelity_F = 0.0;     // 0.74 = 37/50 exact
  double fvg_lower_bound = 0.0;        // 1 - sqrt(F)
  double fvg_upper_bound = 0.0;        // sqrt(1 - F)
  double commutator_frobenius = 0.0;   // |rx*sz| / sqrt(2) = 12/(25*sqrt(2))
  double bures_dist_sq = 0.0;          // 2 * (1 - sqrt(F))
  double purity_rho = 0.0;             // (1 + rx^2)/2 = 17/25
  double purity_sigma = 0.0;           // (1 + sz^2)/2 = 41/50
  bool fvg_sandwich_certified = false;

  std::vector<double> rx_sweep;
  std::vector<double> T_sweep;
  std::vector<double> fvg_lo_sweep;
  std::vector<double> fvg_hi_sweep;
};

inline QuantumOtAudit audit_quantum_ot(double bloch_rx = 0.60, double bloch_sz = 0.80) {
  QuantumOtAudit rep{};
  rep.bloch_rx = std::clamp(bloch_rx, 0.0, 0.99);
  rep.bloch_sz = std::clamp(bloch_sz, 0.0, 0.99);
  const double rx = rep.bloch_rx;
  const double sz = rep.bloch_sz;

  rep.trace_distance_T = 0.5 * std::sqrt(rx * rx + sz * sz);
  rep.uhlmann_fidelity_F = 0.5 * (1.0 + std::sqrt(std::max(0.0, (1.0 - rx * rx) * (1.0 - sz * sz))));
  rep.fvg_lower_bound = 1.0 - std::sqrt(rep.uhlmann_fidelity_F);
  rep.fvg_upper_bound = std::sqrt(std::max(0.0, 1.0 - rep.uhlmann_fidelity_F));
  rep.commutator_frobenius = std::abs(rx * sz) / std::sqrt(2.0);
  rep.bures_dist_sq = 2.0 * (1.0 - std::sqrt(rep.uhlmann_fidelity_F));
  rep.purity_rho = 0.5 * (1.0 + rx * rx);
  rep.purity_sigma = 0.5 * (1.0 + sz * sz);
  rep.fvg_sandwich_certified =
      (rep.fvg_lower_bound <= rep.trace_distance_T + 1e-13 &&
       rep.trace_distance_T <= rep.fvg_upper_bound + 1e-13);

  for (int i = 0; i <= 9; ++i) {
    const double r = 0.1 * static_cast<double>(i);  // 0.0 .. 0.9
    const double T = 0.5 * std::sqrt(r * r + sz * sz);
    const double F = 0.5 * (1.0 + std::sqrt(std::max(0.0, (1.0 - r * r) * (1.0 - sz * sz))));
    rep.rx_sweep.push_back(r);
    rep.T_sweep.push_back(T);
    rep.fvg_lo_sweep.push_back(1.0 - std::sqrt(F));
    rep.fvg_hi_sweep.push_back(std::sqrt(std::max(0.0, 1.0 - F)));
  }
  return rep;
}

}  // namespace phainein::quantum_wasserstein_ot
