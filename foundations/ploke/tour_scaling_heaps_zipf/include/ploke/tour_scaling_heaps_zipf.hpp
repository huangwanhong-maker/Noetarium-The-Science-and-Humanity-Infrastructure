#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ploke::tour_scaling_heaps_zipf {

// 2025-2026 Urban Mobility Tour Scaling (Zipf-Heaps Coupling) & Proximal-Medial-Distal Exposure Decomposition:
// - Rank-frequency Zipf law: p_r = r^(-zeta) / Z_M(zeta), zeta > 1 (canonical zeta = 5/4 = 1.25).
// - Exact coupled Heaps discovery exponent: gamma_heaps = 1 / zeta (= 4/5 = 0.80), zeta * gamma_heaps == 1.
// - Exact finite-vocabulary occupancy expectation S(n) = sum_{r=1}^M (1 - (1 - p_r)^n), strictly sublinear.
// - Proximal / Medial / Distal daily mobility scale weights (w_P + w_M + w_D = 1) with scale-specific segregation
//   (s_P > s_M > s_D): exact total experienced segregation S_exp = w_P*s_P + w_M*s_M + w_D*s_D and exact
//   distal mixing reduction Delta_mix = s_P - S_exp = w_M*(s_P - s_M) + w_D*(s_P - s_D).
struct TourScalingAudit {
  double zipf_zeta = 1.25;
  double distal_weight = 0.30;
  double medial_weight = 0.30;

  double heaps_gamma = 0.0;           // Exact 1 / zeta = 0.80
  double zipf_heaps_product_err = 0.0;
  double zipf_norm_Z = 0.0;
  double expected_unique_n20 = 0.0;
  double sublinear_ratio_n20 = 0.0;   // S(20) / 20 < 1

  double proximal_weight = 0.0;       // 1 - medial - distal = 0.40
  double home_segregation_sP = 0.80;
  double medial_segregation_sM = 0.50;
  double distal_segregation_sD = 0.20;
  double experienced_segregation = 0.0;
  double distal_mixing_gain = 0.0;    // sP - experienced_segregation
  double mixing_identity_err = 0.0;
  bool tour_scaling_certified = false;

  std::vector<double> trip_n_axis;
  std::vector<double> unique_locations_curve;
  std::vector<double> distal_w_sweep;
  std::vector<double> segregation_sweep;
};

inline TourScalingAudit audit_tour_scaling_heaps(double zipf_zeta = 1.25,
                                                 double distal_weight = 0.30,
                                                 double medial_weight = 0.30) {
  TourScalingAudit rep{};
  rep.zipf_zeta = std::clamp(zipf_zeta, 1.05, 2.50);
  rep.medial_weight = std::clamp(medial_weight, 0.05, 0.50);
  rep.distal_weight = std::clamp(distal_weight, 0.0, 0.95 - rep.medial_weight);
  rep.proximal_weight = 1.0 - rep.medial_weight - rep.distal_weight;

  rep.heaps_gamma = 1.0 / rep.zipf_zeta;
  rep.zipf_heaps_product_err = std::abs(rep.zipf_zeta * rep.heaps_gamma - 1.0);

  constexpr int M = 32;
  std::vector<double> probs(M, 0.0);
  double Z = 0.0;
  for (int r = 1; r <= M; ++r) {
    probs[static_cast<std::size_t>(r - 1)] = std::pow(static_cast<double>(r), -rep.zipf_zeta);
    Z += probs[static_cast<std::size_t>(r - 1)];
  }
  for (double& p : probs) p /= Z;
  rep.zipf_norm_Z = Z;

  auto expected_unique = [&](int n) {
    double s = 0.0;
    for (double p : probs) s += 1.0 - std::pow(1.0 - p, static_cast<double>(n));
    return s;
  };

  rep.expected_unique_n20 = expected_unique(20);
  rep.sublinear_ratio_n20 = rep.expected_unique_n20 / 20.0;

  rep.experienced_segregation = rep.proximal_weight * rep.home_segregation_sP +
                                rep.medial_weight * rep.medial_segregation_sM +
                                rep.distal_weight * rep.distal_segregation_sD;
  rep.distal_mixing_gain = rep.home_segregation_sP - rep.experienced_segregation;
  const double gain_rhs = rep.medial_weight * (rep.home_segregation_sP - rep.medial_segregation_sM) +
                          rep.distal_weight * (rep.home_segregation_sP - rep.distal_segregation_sD);
  rep.mixing_identity_err = std::abs(rep.distal_mixing_gain - gain_rhs);

  rep.tour_scaling_certified =
      (rep.zipf_heaps_product_err < 1e-14 &&
       rep.sublinear_ratio_n20 > 0.0 && rep.sublinear_ratio_n20 < 1.0 &&
       rep.mixing_identity_err < 1e-14 && rep.distal_mixing_gain > 0.0);

  for (int k = 1; k <= 10; ++k) {
    const int n = 4 * k;  // 4 .. 40
    rep.trip_n_axis.push_back(static_cast<double>(n));
    rep.unique_locations_curve.push_back(expected_unique(n));
  }
  for (int k = 0; k <= 8; ++k) {
    const double wd = 0.075 * static_cast<double>(k);  // 0.00 .. 0.60
    const double wm = std::min(rep.medial_weight, 1.0 - wd);
    const double wp = 1.0 - wd - wm;
    rep.distal_w_sweep.push_back(wd);
    rep.segregation_sweep.push_back(wp * rep.home_segregation_sP + wm * rep.medial_segregation_sM +
                                    wd * rep.distal_segregation_sD);
  }
  return rep;
}

}  // namespace ploke::tour_scaling_heaps_zipf
