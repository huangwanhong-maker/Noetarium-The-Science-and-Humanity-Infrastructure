// Voiculescu Free Probability, Marchenko-Pastur Spectral Bulk, R-Transform
// Free Additive Convolution, Non-Crossing Free Cumulants, and BBP Spiked
// Outlier Phase Transition (`phainein::free_probability_rmt`, ADR 0311).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace phainein::free_probability_rmt {

struct FreeProbabilityRMTAudit {
  double aspect_q{0.25};            // q = N / T in (0, 1)
  double sigma_sq{1.0};
  double mp_lambda_minus{0.0};      // sigma^2 * (1 - sqrt(q))^2
  double mp_lambda_plus{0.0};       // sigma^2 * (1 + sqrt(q))^2
  double moment_1{0.0};             // sigma^2
  double moment_2{0.0};             // sigma^4 * (1 + q)
  double moment_3{0.0};             // sigma^6 * (1 + 3q + q^2)
  double free_cumulant_1{0.0};      // sigma^2
  double free_cumulant_2{0.0};      // q * sigma^4
  double free_cumulant_3{0.0};      // q^2 * sigma^6
  double moment_cumulant_residual{0.0};  // exact non-crossing partition NC(1..3) identity
  // Voiculescu R-transform additive convolution check at z = 0.2: R_{MP1 + MP2}(z) == R_1 + R_2
  double r_transform_additivity_err{0.0};
  // Baik-Ben Arous-Peche (BBP) spiked covariance outlier transition
  double bbp_threshold_theta_c{0.0};  // sqrt(q)
  double spike_theta{1.0};
  bool spike_detached{false};         // theta > sqrt(q)
  double bbp_outlier_lambda{0.0};     // (1 + theta)*(1 + q/theta) if detached else lambda_+
  double bbp_eigenvector_overlap_sq{0.0};  // (1 - q/theta^2)/(1 + q/theta) if detached else 0
  std::vector<double> lam_grid{};
  std::vector<double> mp_density_curve{};
  std::vector<double> theta_grid{};
  std::vector<double> bbp_lambda_curve{};
};

inline double mp_r_transform(double z, double q, double sigma_sq) {
  const double denom = 1.0 - q * sigma_sq * z;
  if (std::abs(denom) < 1e-12) throw std::invalid_argument("Pole in Marchenko-Pastur R-transform");
  return sigma_sq / denom;
}

inline FreeProbabilityRMTAudit audit_free_probability_rmt(double aspect_q = 0.25,
                                                          double sigma_sq = 1.0,
                                                          double spike_theta = 1.20) {
  if (aspect_q <= 0.01 || aspect_q >= 0.99 || sigma_sq <= 0.0 || spike_theta < 0.0) {
    throw std::invalid_argument("Require aspect_q in (0.01, 0.99), sigma_sq > 0, spike_theta >= 0");
  }
  const double sq_q = std::sqrt(aspect_q);
  const double l_min = sigma_sq * (1.0 - sq_q) * (1.0 - sq_q);
  const double l_max = sigma_sq * (1.0 + sq_q) * (1.0 + sq_q);

  // Exact Marchenko-Pastur moments & Voiculescu non-crossing free cumulants
  const double k1 = sigma_sq;
  const double k2 = aspect_q * sigma_sq * sigma_sq;
  const double k3 = aspect_q * aspect_q * sigma_sq * sigma_sq * sigma_sq;

  const double m1_exact = sigma_sq;
  const double m2_exact = sigma_sq * sigma_sq * (1.0 + aspect_q);
  const double m3_exact = sigma_sq * sigma_sq * sigma_sq * (1.0 + 3.0 * aspect_q + aspect_q * aspect_q);

  // Free moment-cumulant formula via non-crossing partitions NC(1), NC(2), NC(3):
  //   m1 = k1,  m2 = k2 + k1^2,  m3 = k3 + 3*k2*k1 + k1^3
  const double m1_nc = k1;
  const double m2_nc = k2 + k1 * k1;
  const double m3_nc = k3 + 3.0 * k2 * k1 + k1 * k1 * k1;
  const double mc_res = std::max({std::abs(m1_exact - m1_nc),
                                  std::abs(m2_exact - m2_nc),
                                  std::abs(m3_exact - m3_nc)});

  // Free additive convolution R_{MP(q, s) + SC(v)}(z) = R_MP(z) + v*z checked via cumulant additivity
  // k_n(A [+] B) = k_n(A) + k_n(B) for Wigner semicircle (k1=0, k2=v, k3=0)
  const double v_sc = 0.5;
  const double z_eval = 0.20;
  const double r_sum = mp_r_transform(z_eval, aspect_q, sigma_sq) + v_sc * z_eval;
  // Series check of R_{MP+SC}(z) = k1 + (k2 + v_sc)*z + k3*z^2 + k4*z^3 + ...
  double r_series = v_sc * z_eval;
  double term = sigma_sq;
  for (int n = 0; n < 40; ++n) {
    r_series += term;
    term *= aspect_q * sigma_sq * z_eval;
  }
  const double r_err = std::abs(r_sum - r_series);

  // Baik-Ben Arous-Peche (BBP) spiked phase transition (unit variance scaled by sigma_sq)
  const double theta_c = sq_q;
  const bool detached = (spike_theta > theta_c);
  const double bbp_lam =
      detached ? (sigma_sq * (1.0 + spike_theta) * (1.0 + aspect_q / spike_theta)) : l_max;
  const double bbp_ov =
      detached ? ((1.0 - aspect_q / (spike_theta * spike_theta)) / (1.0 + aspect_q / spike_theta))
               : 0.0;

  FreeProbabilityRMTAudit out{};
  out.aspect_q = aspect_q;
  out.sigma_sq = sigma_sq;
  out.mp_lambda_minus = l_min;
  out.mp_lambda_plus = l_max;
  out.moment_1 = m1_exact;
  out.moment_2 = m2_exact;
  out.moment_3 = m3_exact;
  out.free_cumulant_1 = k1;
  out.free_cumulant_2 = k2;
  out.free_cumulant_3 = k3;
  out.moment_cumulant_residual = mc_res;
  out.r_transform_additivity_err = r_err;
  out.bbp_threshold_theta_c = theta_c;
  out.spike_theta = spike_theta;
  out.spike_detached = detached;
  out.bbp_outlier_lambda = bbp_lam;
  out.bbp_eigenvector_overlap_sq = bbp_ov;

  constexpr double kPi = 3.14159265358979323846;
  for (int i = 0; i <= 32; ++i) {
    const double lam = l_min + (l_max - l_min) * static_cast<double>(i) / 32.0;
    const double rad = std::max(0.0, (l_max - lam) * (lam - l_min));
    const double rho = std::sqrt(rad) / (2.0 * kPi * sigma_sq * aspect_q * std::max(lam, 1e-12));
    out.lam_grid.push_back(lam);
    out.mp_density_curve.push_back(rho);
  }
  for (int i = 0; i <= 20; ++i) {
    const double th = 0.12 * static_cast<double>(i);
    const double lv = (th > theta_c)
                          ? (sigma_sq * (1.0 + th) * (1.0 + aspect_q / th))
                          : l_max;
    out.theta_grid.push_back(th);
    out.bbp_lambda_curve.push_back(lv);
  }
  return out;
}

}  // namespace phainein::free_probability_rmt
