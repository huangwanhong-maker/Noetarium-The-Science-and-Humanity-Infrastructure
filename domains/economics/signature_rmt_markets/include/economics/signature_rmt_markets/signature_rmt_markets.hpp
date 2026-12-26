#pragma once

// economics::signature_rmt_markets — Rough-Path Lead-Lag Market Signatures,
// Reparametrization-Invariant Levy Area, Marchenko-Pastur Bulk Noise Filtering,
// Voiculescu Free Convolution, and BBP Systemic Correlation Spike Detachment.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "phainein/free_probability_rmt.hpp"
#include "ploke/rough_path_signatures.hpp"

namespace economics::signature_rmt_markets {

struct LeadLagSignatureReport {
  double phase_lag_rad{0.0};
  double levy_signed_area{0.0};
  double reversed_levy_area{0.0};
  double chen_identity_err{0.0};
  double shuffle_identity_err{0.0};
  double reparam_invariance_err{0.0};
  double antisymmetry_err{0.0};
  bool all_rough_path_laws_exact{false};
  std::vector<double> t_grid;
  std::vector<double> leader_curve;
  std::vector<double> follower_curve;
  std::vector<double> lag_sweep;
  std::vector<double> area_sweep;
};

struct SystemicRMTReport {
  double aspect_ratio_q{0.25};
  double spike_theta{1.10};
  double mp_lambda_minus{0.0};
  double mp_lambda_plus{0.0};
  double bbp_threshold_theta{0.0};
  double bbp_outlier_lambda{0.0};
  double bbp_overlap_sq{0.0};
  bool spike_detached{false};
  double free_cumulant_1{0.0};
  double free_cumulant_2{0.0};
  double free_cumulant_3{0.0};
  double r_transform_additivity_err{0.0};
  double moment_cumulant_err{0.0};
  std::vector<double> theta_sweep;
  std::vector<double> bbp_curve;
  std::vector<double> mp_x_grid;
  std::vector<double> mp_density;
};

struct SignatureRMTMarketReport {
  LeadLagSignatureReport lead_lag;
  SystemicRMTReport systemic_rmt;
};

inline std::vector<std::vector<double>> make_lead_lag_path(double phase_lag_rad, std::size_t steps) {
  constexpr double kTwoPi = 6.28318530717958647692;
  std::vector<std::vector<double>> path;
  path.reserve(steps + 1);
  for (std::size_t k = 0; k <= steps; ++k) {
    const double s = static_cast<double>(k) / static_cast<double>(steps);
    const double ang = kTwoPi * s;
    path.push_back({std::cos(ang), std::cos(ang - phase_lag_rad)});
  }
  return path;
}

inline SignatureRMTMarketReport analyze_signature_rmt_markets(
    double phase_lag_rad = 1.05,
    double aspect_ratio_q = 0.25,
    double spike_theta = 1.10,
    double volatility_sq = 1.0) {
  SignatureRMTMarketReport rep;

  // 1. Lead-lag rough-path signature & algebraic identities
  const std::size_t steps = 40;
  const auto path = make_lead_lag_path(phase_lag_rad, steps);
  const auto aud = ploke::rough_path_signatures::audit_path_signature(path);

  rep.lead_lag.phase_lag_rad = phase_lag_rad;
  rep.lead_lag.levy_signed_area = aud.levy_area_01;
  rep.lead_lag.reversed_levy_area = aud.reversed_levy_area_01;
  rep.lead_lag.chen_identity_err = aud.chen_identity_residual;
  rep.lead_lag.shuffle_identity_err = aud.shuffle_identity_residual;
  rep.lead_lag.reparam_invariance_err = aud.reparam_invariance_residual;
  rep.lead_lag.antisymmetry_err = aud.levy_antisymmetry_residual;
  rep.lead_lag.all_rough_path_laws_exact = aud.all_rough_path_laws_exact;

  for (std::size_t k = 0; k <= steps; ++k) {
    rep.lead_lag.t_grid.push_back(static_cast<double>(k) / static_cast<double>(steps));
    rep.lead_lag.leader_curve.push_back(path[k][0]);
    rep.lead_lag.follower_curve.push_back(path[k][1]);
  }
  for (int i = 0; i <= 12; ++i) {
    const double lag = -3.14159265358979323846 + (6.28318530717958647692 * i) / 12.0;
    const auto sp = ploke::rough_path_signatures::compute_signature_2(make_lead_lag_path(lag, 40));
    rep.lead_lag.lag_sweep.push_back(lag);
    rep.lead_lag.area_sweep.push_back(ploke::rough_path_signatures::levy_area(sp, 0, 1));
  }

  // 2. Marchenko-Pastur Bulk, Voiculescu Free Cumulants & BBP Systemic Spike
  const auto rmt = phainein::free_probability_rmt::audit_free_probability_rmt(
      aspect_ratio_q, volatility_sq, spike_theta);

  rep.systemic_rmt.aspect_ratio_q = rmt.aspect_q;
  rep.systemic_rmt.spike_theta = rmt.spike_theta;
  rep.systemic_rmt.mp_lambda_minus = rmt.mp_lambda_minus;
  rep.systemic_rmt.mp_lambda_plus = rmt.mp_lambda_plus;
  rep.systemic_rmt.bbp_threshold_theta = rmt.bbp_threshold_theta_c;
  rep.systemic_rmt.bbp_outlier_lambda = rmt.bbp_outlier_lambda;
  rep.systemic_rmt.bbp_overlap_sq = rmt.bbp_eigenvector_overlap_sq;
  rep.systemic_rmt.spike_detached = rmt.spike_detached;
  rep.systemic_rmt.free_cumulant_1 = rmt.free_cumulant_1;
  rep.systemic_rmt.free_cumulant_2 = rmt.free_cumulant_2;
  rep.systemic_rmt.free_cumulant_3 = rmt.free_cumulant_3;
  rep.systemic_rmt.r_transform_additivity_err = rmt.r_transform_additivity_err;
  rep.systemic_rmt.moment_cumulant_err = rmt.moment_cumulant_residual;
  rep.systemic_rmt.theta_sweep = rmt.theta_grid;
  rep.systemic_rmt.bbp_curve = rmt.bbp_lambda_curve;
  rep.systemic_rmt.mp_x_grid = rmt.lam_grid;
  rep.systemic_rmt.mp_density = rmt.mp_density_curve;

  return rep;
}

}  // namespace economics::signature_rmt_markets
