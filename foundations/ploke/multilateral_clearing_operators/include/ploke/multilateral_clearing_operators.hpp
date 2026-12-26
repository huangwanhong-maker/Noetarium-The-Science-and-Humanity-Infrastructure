#pragma once

// ploke::multilateral_clearing_operators — Compositional Bilateral-Credit Deadlock vs
// Multilateral Cycle Clearing (Paper C Prop. 4.4), Leontief-Katz Multilateral Causal
// Deterrence Resolvent (Paper B Thm. 4.1), and Controllability-Gramian vs ISS
// Control-Response Asymmetry (Paper B Prop. 5.1).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::multilateral_clearing_operators {

struct MultilateralClearingReport {
  int bilateral_channels_for_a1{0};      // 0 under bilateral limit |w_ij| <= 1
  int net_balance_a3{0};                 // 0 (net balanced despite blocking a1 bilaterally!)
  int post_clearing_channels_for_a1{0};  // > 0 once cycle clearing transfers a2's +1 claim on a3!
  bool compositional_deadlock_cured{false};
};

struct LeontiefDeterrenceReport {
  double spectral_radius_A{0.0};
  std::array<double, 3> s_asym{0.0, 0.0, 0.0};
  double du0_asym{0.0};          // > 0: relative-gain deterrence FAILS under asymmetry!
  std::array<double, 3> du_bal{0.0, 0.0, 0.0};  // all < 0: universal balanced deterrence!
  double k_crash_threshold{0.0};
  double du0_with_shield{0.0};   // < 0: shared crash shield restores deterrence!
  bool theorem41_verified{false};
};

struct ControlResponseAsymmetryReport {
  double e_ctrl_strong{0.0};  // eps = 0.50
  double e_ctrl_weak{0.0};    // eps = 0.02 (> 600x blowup!)
  double blowup_ratio{0.0};
  double iss_asymp_bound{0.0};
  double iss_max_theta{0.0};
  double iss_response_energy{0.0};
  bool asymmetry_verified{false};
  std::vector<double> eps_grid;
  std::vector<double> ctrl_energy_curve;
};

// 1. Paper C Prop. 4.4: Compositional bilateral-credit exclusion cured by multilateral cycle clearing.
// Initial balances: w12 = -1, w13 = -1, w23 = +1 (skew-symmetric W = -W^T, every |w_ij| <= 1).
// Net balances: a1 = -2, a2 = +2, a3 = 0. Bilaterally, a1 has ZERO edges with w_{1j} > -1!
// Multilateral cycle clearing (a2 transfers 1 unit of claim on a3 to settle a1's debt to a3):
// w13 -> 0, w23 -> 0, w12 -> -2 (under net ceiling |sum_j w_ij| <= 2): a1 regains bilateral channel (1,3)!
inline MultilateralClearingReport audit_multilateral_credit_clearing() {
  MultilateralClearingReport rep;
  // Post-request skew-symmetric matrix W (actors 0=a1, 1=a2, 2=a3)
  int w[3][3] = {
      {0, -1, -1},
      {1, 0, 1},
      {1, -1, 0},
  };
  int avail_before = 0;
  for (int j = 1; j < 3; ++j) {
    if (w[0][j] > -1) ++avail_before;
  }
  rep.bilateral_channels_for_a1 = avail_before;
  rep.net_balance_a3 = w[2][0] + w[2][1];

  // Multilateral cycle clearing: shift 1 unit along cycle 0 -> 1 -> 2 -> 0 (preserving ALL net balances!)
  w[0][2] += 1; w[2][0] -= 1;
  w[1][2] -= 1; w[2][1] += 1;
  w[0][1] -= 1; w[1][0] += 1;
  int avail_after = 0;
  for (int j = 1; j < 3; ++j) {
    if (w[0][j] > -1) ++avail_after;
  }
  rep.post_clearing_channels_for_a1 = avail_after;
  const int net_a3_after = w[2][0] + w[2][1];
  rep.compositional_deadlock_cured = (rep.bilateral_channels_for_a1 == 0) &&
                                     (rep.net_balance_a3 == 0) &&
                                     (net_a3_after == 0) &&
                                     (rep.post_clearing_channels_for_a1 > 0);
  return rep;
}

// 2. Paper B Thm. 4.1: Exact Leontief-Katz causal deterrence resolvent L = (I - A)^{-1}.
inline LeontiefDeterrenceReport audit_leontief_deterrence(double asym_b0 = 0.05, double lam_rel = 0.65) {
  LeontiefDeterrenceReport rep;
  // A = [[0, 0.2, 0.1], [0.2, 0, 0.2], [0.1, 0.2, 0]] -> exact det(I - A) = 0.902
  const double det = 0.902;
  const double L[3][3] = {
      {0.96 / det, 0.22 / det, 0.14 / det},
      {0.22 / det, 0.99 / det, 0.22 / det},
      {0.14 / det, 0.22 / det, 0.96 / det},
  };
  // Exact dominant eigenvalue of symmetric A: (0.1 + sqrt(0.01 + 0.32)) / 2 = (0.1 + sqrt(0.33))/2 ~ 0.3372
  rep.spectral_radius_A = 0.5 * (0.1 + std::sqrt(0.33));

  const double b_asym[3] = {std::clamp(asym_b0, 0.01, 0.45), 0.60, 0.60};
  const double c_atk = 0.05;
  for (int i = 0; i < 3; ++i) {
    rep.s_asym[i] = L[i][0] * b_asym[0] + L[i][1] * b_asym[1] + L[i][2] * b_asym[2];
  }
  const double s_bar_0 = 0.5 * (rep.s_asym[1] + rep.s_asym[2]);
  rep.du0_asym = lam_rel * s_bar_0 - rep.s_asym[0] - c_atk;

  const double b_bal[3] = {0.45, 0.45, 0.45};
  double s_bal[3] = {0.0};
  for (int i = 0; i < 3; ++i) {
    s_bal[i] = L[i][0] * b_bal[0] + L[i][1] * b_bal[1] + L[i][2] * b_bal[2];
  }
  bool all_bal_neg = true;
  for (int j = 0; j < 3; ++j) {
    double sb = 0.0;
    for (int k = 0; k < 3; ++k) if (k != j) sb += 0.5 * s_bal[k];
    rep.du_bal[j] = lam_rel * sb - s_bal[j] - c_atk;
    if (rep.du_bal[j] >= 0.0) all_bal_neg = false;
  }

  rep.k_crash_threshold = std::max(0.0, rep.du0_asym / std::max(1.0 - lam_rel, 1e-6));
  const double k_crash = rep.k_crash_threshold + 0.50;
  rep.du0_with_shield = -(1.0 - lam_rel) * k_crash + rep.du0_asym;

  const bool all_harm = (rep.s_asym[0] > 0.0) && (rep.s_asym[1] > 0.0) && (rep.s_asym[2] > 0.0);
  rep.theorem41_verified = all_harm && (rep.du0_asym > 0.0) && all_bal_neg && (rep.du0_with_shield < 0.0);
  return rep;
}

// 3. Paper B Prop. 5.1: Controllability-Gramian vs ISS adaptive control-response asymmetry.
inline ControlResponseAsymmetryReport audit_control_response_asymmetry(
    double a_p = 0.50, double lam_inst = 0.40, double w_bar = 0.25, double delta = 0.20) {
  ControlResponseAsymmetryReport rep;
  const double T = 1.0;
  const double gram_factor = (1.0 - std::exp(-2.0 * a_p * T)) / (2.0 * a_p);

  rep.e_ctrl_strong = 1.0 / (0.50 * 0.50 * gram_factor);
  rep.e_ctrl_weak = 1.0 / (0.02 * 0.02 * gram_factor);
  rep.blowup_ratio = rep.e_ctrl_weak / rep.e_ctrl_strong;  // exact (0.50/0.02)^2 = 625!

  for (double eps : {0.50, 0.35, 0.20, 0.10, 0.05, 0.02}) {
    rep.eps_grid.push_back(eps);
    rep.ctrl_energy_curve.push_back(1.0 / (eps * eps * gram_factor));
  }

  const double k_r = lam_inst + (w_bar / delta) + 0.10;
  rep.iss_asymp_bound = w_bar / (k_r - lam_inst);
  double theta = 0.15;
  const double dt = 0.005;
  double max_th = std::abs(theta);
  double e_resp = 0.0;
  for (int s = 0; s < 200; ++s) {
    const double u_n = -k_r * theta;
    e_resp += u_n * u_n * dt;
    const double k1 = (lam_inst - k_r) * theta + w_bar;
    const double k2 = (lam_inst - k_r) * (theta + 0.5 * dt * k1) + w_bar;
    const double k3 = (lam_inst - k_r) * (theta + 0.5 * dt * k2) + w_bar;
    const double k4 = (lam_inst - k_r) * (theta + dt * k3) + w_bar;
    theta += (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    max_th = std::max(max_th, std::abs(theta));
  }
  rep.iss_max_theta = max_th;
  rep.iss_response_energy = e_resp;
  rep.asymmetry_verified = (std::abs(rep.blowup_ratio - 625.0) < 1e-9) &&
                           (rep.iss_asymp_bound < delta) && (rep.iss_max_theta < delta) &&
                           (rep.iss_response_energy < rep.e_ctrl_weak * 0.01);
  return rep;
}

}  // namespace ploke::multilateral_clearing_operators
