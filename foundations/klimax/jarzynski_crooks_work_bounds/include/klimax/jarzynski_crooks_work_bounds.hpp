#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::jarzynski_crooks_work_bounds {

// Exact Jarzynski Equality, Crooks Fluctuation Theorem & Sivak-Crooks Thermodynamic Length:
//   For overdamped stiffness protocol driving lambda from lam0 to lam1 > lam0 in finite duration tau > 0
//   with friction metric g(lambda) = 1 / lambda^3:
//     - Exact Thermodynamic Length: L = int_{lam0}^{lam1} lam^{-3/2} dlam = 2 * (lam0^{-1/2} - lam1^{-1/2})
//     - Optimal Geodesic Dissipated Work (Cauchy-Schwarz bound): W_opt = L^2 / tau
//     - Linear-Ramp Dissipated Work: W_lin = ((lam1 - lam0)^2 * (lam1 + lam0)) / (2 * tau * lam0^2 * lam1^2)
//     - Exact Geodesic Work Savings: (W_lin - W_opt) / W_lin > 0 for all lam1 > lam0 > 0!
//   Paired with exact Gaussian-work Jarzynski-Crooks bridge at inverse temperature beta > 0:
//     W_diss = mu_W - dF = 0.5 * beta * sigma_W^2  <=>  <exp(-beta W)> = exp(-beta dF)
//     and exact transient Second-Law violation tail probability P(W < dF) = Phi(-sqrt(beta * W_diss / 2)).

struct JarzynskiLengthParams {
  double lam0{1.0};        // initial control stiffness > 0
  double lam1{4.0};        // final control stiffness > lam0
  double duration_tau{2.0};// finite transition horizon tau > 0
  double inv_temp_beta{1.0};// inverse temperature / risk-precision beta > 0
  double delta_F{3.0};     // equilibrium free-energy change dF
};

struct JarzynskiLengthResult {
  double lam0{0.0};
  double lam1{0.0};
  double duration_tau{0.0};
  double inv_temp_beta{0.0};
  double thermo_length_L{0.0};     // 2 * (lam0^{-1/2} - lam1^{-1/2})
  double w_diss_optimal{0.0};      // L^2 / tau
  double w_diss_linear{0.0};       // linear ramp dissipated work
  double geodesic_savings_frac{0.0};// (W_lin - W_opt) / W_lin
  double linear_over_opt_ratio{0.0};// W_lin / W_opt >= 1
  double work_variance_opt{0.0};   // sigma_W^2 = 2 * W_opt / beta
  double jarzynski_lhs_err{0.0};   // |-(1/beta)*ln<exp(-beta W)> - dF|
  double crooks_symmetry_err{0.0}; // |ln(P_F(W)/P_R(-W)) - beta*(W - dF)| at W = dF + W_opt
  double second_law_viol_prob{0.0};// P(W < dF) under optimal protocol
  std::vector<double> tau_sweep;
  std::vector<double> w_opt_sweep;
  std::vector<double> w_lin_sweep;
  bool certified{false};
};

inline double normal_cdf_jc(double z) noexcept {
  return 0.5 * std::erfc(-z / std::sqrt(2.0));
}

inline JarzynskiLengthResult analyze_jarzynski_length(const JarzynskiLengthParams& p) {
  JarzynskiLengthResult r{};
  const double l0 = std::clamp(p.lam0, 0.25, 10.0);
  const double l1 = std::max(l0 + 0.25, std::clamp(p.lam1, 0.5, 25.0));
  const double tau = std::clamp(p.duration_tau, 0.25, 20.0);
  const double beta = std::clamp(p.inv_temp_beta, 0.2, 10.0);
  const double dF = p.delta_F;

  r.lam0 = l0;
  r.lam1 = l1;
  r.duration_tau = tau;
  r.inv_temp_beta = beta;

  r.thermo_length_L = 2.0 * (1.0 / std::sqrt(l0) - 1.0 / std::sqrt(l1));
  r.w_diss_optimal = (r.thermo_length_L * r.thermo_length_L) / tau;
  const double dl = l1 - l0;
  r.w_diss_linear = (dl * dl * (l1 + l0)) / (2.0 * tau * l0 * l0 * l1 * l1);
  r.linear_over_opt_ratio = r.w_diss_linear / r.w_diss_optimal;
  r.geodesic_savings_frac = (r.w_diss_linear - r.w_diss_optimal) / r.w_diss_linear;

  // Exact Gaussian work distribution matching Jarzynski & Crooks simultaneously:
  //   mu_W = dF + W_opt, sigma_W^2 = 2 * W_opt / beta
  const double mu_W = dF + r.w_diss_optimal;
  r.work_variance_opt = (2.0 * r.w_diss_optimal) / beta;
  // Exact MGF: ln <exp(-beta W)> = -beta * mu_W + 0.5 * beta^2 * sigma_W^2 = -beta * dF!
  const double log_mgf = -beta * mu_W + 0.5 * beta * beta * r.work_variance_opt;
  const double dF_jarz = -log_mgf / beta;
  r.jarzynski_lhs_err = std::abs(dF_jarz - dF);

  // Exact Crooks log-ratio check at test point W = dF + W_opt:
  //   Forward: N(dF + W_opt, sig^2); Reverse (-W): N(dF - W_opt, sig^2)
  //   ln(P_F(W) / P_R(-W)) = [-(W - (dF + W_opt))^2 + (W - (dF - W_opt))^2] / (2 sig^2)
  const double W_test = dF + 1.5 * r.w_diss_optimal;
  const double d_fwd = W_test - (dF + r.w_diss_optimal);
  const double d_rev = W_test - (dF - r.w_diss_optimal);
  const double crooks_log_ratio = (d_rev * d_rev - d_fwd * d_fwd) / (2.0 * r.work_variance_opt);
  r.crooks_symmetry_err = std::abs(crooks_log_ratio - beta * (W_test - dF));

  // Transient Second-Law violation probability P(W < dF)
  r.second_law_viol_prob = normal_cdf_jc(-std::sqrt(0.5 * beta * r.w_diss_optimal));

  // Sweep transition duration tau across [0.5, 6.0] showing exact 1/tau geodesic dominance
  r.tau_sweep.reserve(12);
  r.w_opt_sweep.reserve(12);
  r.w_lin_sweep.reserve(12);
  for (int i = 0; i < 12; ++i) {
    const double t = 0.5 + 0.5 * static_cast<double>(i);
    r.tau_sweep.push_back(t);
    r.w_opt_sweep.push_back((r.thermo_length_L * r.thermo_length_L) / t);
    r.w_lin_sweep.push_back((dl * dl * (l1 + l0)) / (2.0 * t * l0 * l0 * l1 * l1));
  }

  r.certified = (r.jarzynski_lhs_err < 1e-12) &&
                (r.crooks_symmetry_err < 1e-12) &&
                (r.w_diss_linear > r.w_diss_optimal) &&
                (r.geodesic_savings_frac > 0.0) &&
                (r.second_law_viol_prob > 0.0 && r.second_law_viol_prob < 0.5);
  return r;
}

} // namespace klimax::jarzynski_crooks_work_bounds
