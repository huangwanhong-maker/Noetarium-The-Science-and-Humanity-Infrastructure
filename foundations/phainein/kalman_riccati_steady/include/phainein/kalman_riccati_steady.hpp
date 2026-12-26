#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::kalman_riccati_steady {

// Exact Scalar Discrete Algebraic Riccati Equation (DARE) & Steady-State Kalman Filter:
//   State:  x_{t+1} = a * x_t + w_t,   Var(w_t) = Q > 0
//   Obs:    y_t     = x_t + v_t,       Var(v_t) = R > 0
//   Exact DARE for prior error variance P = Var(x_t | y_{0:t-1}):
//     P = a^2 * (P * R) / (P + R) + Q
//     <=> P^2 + (R * (1 - a^2) - Q) * P - Q * R = 0
//   Unique positive stabilizing root:
//     P* = 0.5 * [ (Q - R*(1 - a^2)) + sqrt((Q - R*(1 - a^2))^2 + 4 * Q * R) ]
//   Steady-state Kalman Gain: K* = P* / (P* + R) in (0, 1)
//   Steady-state Posterior MSE: P_post = (1 - K*) * P* = (P* * R) / (P* + R) < min(P*, R)!
//   Closed-loop error contraction eigenvalue: lam_cl = a * (1 - K*) with |lam_cl| < 1 ALWAYS!

struct KalmanRiccatiParams {
  double persist_a{0.8};   // AR(1) persistence a in [0.1, 1.2] (works even for random walk a=1!)
  double process_Q{1.0};   // state innovation variance Q > 0
  double obs_noise_R{2.0}; // measurement noise variance R > 0
};

struct KalmanRiccatiResult {
  double persist_a{0.0};
  double process_Q{0.0};
  double obs_noise_R{0.0};
  double prior_var_P{0.0};       // exact DARE positive root P*
  double posterior_var{0.0};     // P_post = (1 - K*) * P*
  double kalman_gain_K{0.0};     // K* = P* / (P* + R)
  double innovation_var_S{0.0};  // S = P* + R
  double closed_loop_eig{0.0};   // a * (1 - K*)
  double dare_residual{0.0};     // |P* - (a^2 * P* * R / (P* + R) + Q)|
  double iter_conv_err{0.0};     // |P_iter(40) - P*|
  double mse_reduction_frac{0.0};// (R - P_post) / R = K* (wait: P_post / R = K*, so reduction vs raw obs = 1 - K*!)
  double raw_obs_gain_frac{0.0}; // (R - P_post) / R = 1 - K*
  std::vector<double> R_sweep;
  std::vector<double> gain_sweep;
  std::vector<double> post_var_sweep;
  bool certified{false};
};

inline double solve_dare_exact(double a, double Q, double R) noexcept {
  const double b = R * (1.0 - a * a) - Q;
  return 0.5 * (-b + std::sqrt(b * b + 4.0 * Q * R));
}

inline KalmanRiccatiResult analyze_kalman_riccati(const KalmanRiccatiParams& p) {
  KalmanRiccatiResult r{};
  const double a = std::clamp(p.persist_a, 0.1, 1.2);
  const double Q = std::clamp(p.process_Q, 0.05, 10.0);
  const double R = std::clamp(p.obs_noise_R, 0.05, 10.0);

  r.persist_a = a;
  r.process_Q = Q;
  r.obs_noise_R = R;

  r.prior_var_P = solve_dare_exact(a, Q, R);
  r.innovation_var_S = r.prior_var_P + R;
  r.kalman_gain_K = r.prior_var_P / r.innovation_var_S;
  r.posterior_var = (1.0 - r.kalman_gain_K) * r.prior_var_P;
  r.closed_loop_eig = a * (1.0 - r.kalman_gain_K);

  const double rhs = (a * a * r.prior_var_P * R) / (r.prior_var_P + R) + Q;
  r.dare_residual = std::abs(r.prior_var_P - rhs);

  // Verify Riccati recursion convergence from P_0 = 10.0 over 50 iterations
  double Pk = 10.0;
  for (int k = 0; k < 50; ++k) {
    Pk = (a * a * Pk * R) / (Pk + R) + Q;
  }
  r.iter_conv_err = std::abs(Pk - r.prior_var_P);
  r.mse_reduction_frac = (r.prior_var_P - r.posterior_var) / r.prior_var_P; // == K*
  r.raw_obs_gain_frac = (R - r.posterior_var) / R;                          // == 1 - K*

  // 13-point measurement noise sweep R in [0.25, 6.25]
  r.R_sweep.reserve(13);
  r.gain_sweep.reserve(13);
  r.post_var_sweep.reserve(13);
  for (int i = 0; i < 13; ++i) {
    const double Ri = 0.25 + 0.5 * static_cast<double>(i);
    const double Pi = solve_dare_exact(a, Q, Ri);
    const double Ki = Pi / (Pi + Ri);
    r.R_sweep.push_back(Ri);
    r.gain_sweep.push_back(Ki);
    r.post_var_sweep.push_back((1.0 - Ki) * Pi);
  }

  r.certified = (r.dare_residual < 1e-12) &&
                (r.iter_conv_err < 1e-10) &&
                (r.kalman_gain_K > 0.0 && r.kalman_gain_K < 1.0) &&
                (r.posterior_var < std::min(r.prior_var_P, R)) &&
                (std::abs(r.closed_loop_eig) < 1.0);
  return r;
}

} // namespace phainein::kalman_riccati_steady
