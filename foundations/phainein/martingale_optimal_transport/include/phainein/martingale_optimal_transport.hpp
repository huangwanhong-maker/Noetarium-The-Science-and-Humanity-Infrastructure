#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace phainein::martingale_optimal_transport {

// Exact Discrete Martingale Optimal Transport (MOT) Model-Free Option Bounds (Beiglbock-Henry-Labordere-Penkner):
// Marginal mu at t=1: Uniform on {-1, +1} (mean 0, Var(mu) = 1).
// Marginal nu at t=2: Supported on {-3, -1, +1, +3} with symmetric weights (w_tail, 0.5-w_tail, 0.5-w_tail, w_tail),
// where w_tail in [1/8, 1/4] (canonical w_tail = 1/8 => Var(nu) = 1 + 16*w_tail = 3.0 > 1.0, Strassen convex order!).
// Exact 1-parameter symmetric martingale coupling polytope conditional on X_1 = +1:
//   q_{-3}(t) = t,  q_{+3}(t) = 2*w_tail - t,
//   q_{+1}(t) = 1 - 2*w_tail + 3*t - (1 - 6*w_tail)/2 ? Wait: solve exact linear system:
//     q_{+1} + q_{-1} = 1 - 2*w_tail
//     q_{+1} - q_{-1} = 1 - 3*(2*w_tail - 2*t) = 1 - 6*w_tail + 6*t
//   => q_{+1}(t) = 1 - 4*w_tail + 3*t,  q_{-1}(t) = 2*w_tail - 3*t!
//   Feasibility: t >= 0 and q_{-1}(t) >= 0 <=> 0 <= t <= (2/3)*w_tail!
// Exact model-free observables:
//   1. Variance Swap E[(X_2 - X_1)^2] = 16*t + 4*(2*w_tail - 3*t) + 0 + 4*(2*w_tail - t) = 16*w_tail (EXACT INVARIANT!)
//      == Var(nu) - Var(mu) = (1 + 16*w_tail) - 1 = 16*w_tail identically for ALL martingale couplings!
//   2. Forward-Start Straddle E[|X_2 - X_1|](t) = 4*t + 2*(2*w_tail - 3*t) + 2*(2*w_tail - t) = 8*w_tail - 4*t:
//      Exact Lower Bound (t_max = 2*w_tail/3): P_inf = (16/3)*w_tail (= 2/3 at w_tail = 1/8)!
//      Exact Upper Bound (t_min = 0):          P_sup = 8*w_tail      (= 1.0 at w_tail = 1/8)!
//      Exact Model-Free MOT Band Width:        (8/3)*w_tail          (= 1/3 at w_tail = 1/8)!
struct MartingaleOTAudit {
  double tail_weight = 0.125;  // 1/8

  double var_mu = 1.0;
  double var_nu = 0.0;                  // 1 + 16*w_tail = 3.0
  double variance_swap_exact = 0.0;     // 16*w_tail = 2.0
  double variance_swap_invariance_err = 0.0;
  double martingale_mean_err = 0.0;
  double straddle_mot_inf = 0.0;        // (16/3)*w_tail = 2/3
  double straddle_mot_sup = 0.0;        // 8*w_tail = 1.0
  double straddle_band_width = 0.0;     // (8/3)*w_tail = 1/3
  double t_max = 0.0;                   // (2/3)*w_tail = 1/12
  bool convex_order_holds = false;

  std::vector<double> t_sweep;
  std::vector<double> straddle_sweep;
  std::vector<double> varswap_sweep;
};

inline MartingaleOTAudit audit_martingale_ot(double tail_weight = 0.125) {
  MartingaleOTAudit rep{};
  rep.tail_weight = std::clamp(tail_weight, 0.05, 0.25);

  rep.var_mu = 1.0;
  rep.var_nu = 1.0 + 16.0 * rep.tail_weight;
  rep.convex_order_holds = (rep.var_nu > rep.var_mu);
  rep.t_max = (2.0 / 3.0) * rep.tail_weight;

  auto eval_coupling = [&](double t) {
    const double qm3 = t;
    const double qm1 = 2.0 * rep.tail_weight - 3.0 * t;
    const double qp1 = 1.0 - 4.0 * rep.tail_weight + 3.0 * t;
    const double qp3 = 2.0 * rep.tail_weight - t;
    const double mean_x2 = -3.0 * qm3 - 1.0 * qm1 + 1.0 * qp1 + 3.0 * qp3;
    const double varswap = 16.0 * qm3 + 4.0 * qm1 + 0.0 * qp1 + 4.0 * qp3;
    const double straddle = 4.0 * qm3 + 2.0 * qm1 + 0.0 * qp1 + 2.0 * qp3;
    return std::array<double, 3>{mean_x2, varswap, straddle};
  };

  const auto r0 = eval_coupling(0.0);
  const auto rmax = eval_coupling(rep.t_max);
  rep.straddle_mot_sup = r0[2];
  rep.straddle_mot_inf = rmax[2];
  rep.straddle_band_width = rep.straddle_mot_sup - rep.straddle_mot_inf;
  rep.variance_swap_exact = rep.var_nu - rep.var_mu;

  double max_m_err = 0.0;
  double max_v_err = 0.0;
  for (int k = 0; k <= 8; ++k) {
    const double tk = rep.t_max * (static_cast<double>(k) / 8.0);
    const auto rk = eval_coupling(tk);
    max_m_err = std::max(max_m_err, std::abs(rk[0] - 1.0));
    max_v_err = std::max(max_v_err, std::abs(rk[1] - rep.variance_swap_exact));
    rep.t_sweep.push_back(tk);
    rep.straddle_sweep.push_back(rk[2]);
    rep.varswap_sweep.push_back(rk[1]);
  }
  rep.martingale_mean_err = max_m_err;
  rep.variance_swap_invariance_err = max_v_err;
  return rep;
}

}  // namespace phainein::martingale_optimal_transport
