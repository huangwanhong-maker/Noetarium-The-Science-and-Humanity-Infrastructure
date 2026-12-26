#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::matrix_multiplicative_weights {

// Freund-Schapire Hedge / Multiplicative Weights Update (MWU) playing a 2x2 zero-sum game:
//   Row minimizes loss L(p, q) = p^T L q, Column maximizes L(p, q), with diagonal loss matrix
//     L = [[1, 0], [0, r]]  (scaled into [0, 1] via L_norm = L / max(1, r) for exact Hoeffding bound)
//   Exact von Neumann Minimax Nash Equilibrium:
//     p* = (r/(1+r), 1/(1+r)),  q* = (r/(1+r), 1/(1+r)),  V* = r/(1+r)
//   Certifies:
//     1. Exact saddle-point identity max_q (p*)^T L q == V* == min_p p^T L q*
//     2. Exact Freund-Schapire regret bound for both players: Reg_T / T <= M_max * sqrt(2 ln 2 / T)
//     3. Exact zero-sum duality gap theorem: NashGap(p_bar, q_bar) <= (Reg_row + Reg_col) / T!

struct HedgeNashParams {
  double payoff_ratio_r{3.0}; // asymmetric diagonal payoff r in [0.25, 4.0]
  int horizon_T{400};         // number of MWU learning rounds in [40, 2000]
};

struct HedgeNashResult {
  double payoff_ratio_r{0.0};
  int horizon_T{0};
  double minimax_value{0.0};          // V* = r / (1 + r)
  double nash_p0_star{0.0};           // r / (1 + r)
  double saddle_err{0.0};             // |max_q (p*)^T L q - V*| + |min_p p^T L q* - V*|
  double emp_p0_bar{0.0};             // time-average Row strategy p_bar[0]
  double emp_q0_bar{0.0};             // time-average Col strategy q_bar[0]
  double emp_game_val{0.0};           // p_bar^T L q_bar
  double avg_regret_row{0.0};         // Reg_row / T
  double avg_regret_col{0.0};         // Reg_col / T
  double theoretical_regret_bound{0.0}; // max(1,r) * sqrt(2 ln 2 / T)
  double nash_duality_gap{0.0};       // max_q p_bar^T L q - min_p p^T L q_bar
  double gap_regret_slack{0.0};       // (avg_regret_row + avg_regret_col) - nash_duality_gap >= 0
  bool regret_bound_holds{false};
  std::vector<double> t_sweep;
  std::vector<double> gap_sweep;
  std::vector<double> bound_sweep;
  bool certified{false};
};

inline HedgeNashResult analyze_hedge_minimax(const HedgeNashParams& p) {
  HedgeNashResult res{};
  const double r = std::clamp(p.payoff_ratio_r, 0.25, 4.0);
  const int T = std::clamp(p.horizon_T, 40, 2000);
  res.payoff_ratio_r = r;
  res.horizon_T = T;

  const double m_scale = std::max(1.0, r);
  const double l00 = 1.0 / m_scale;
  const double l11 = r / m_scale;

  // Exact minimax solution (in original unscaled units)
  res.minimax_value = r / (1.0 + r);
  res.nash_p0_star = r / (1.0 + r);
  const double p0s = res.nash_p0_star;
  const double p1s = 1.0 - p0s;
  const double row_max_q = std::max(p0s * 1.0, p1s * r);
  const double col_min_p = std::min(p0s * 1.0, p1s * r);
  res.saddle_err = std::abs(row_max_q - res.minimax_value) + std::abs(col_min_p - res.minimax_value);

  // Optimal Hedge learning rate eta = sqrt(8 ln 2 / T) (or standard sqrt(2 ln 2 / T)) on [0, 1] losses
  const double ln2 = std::log(2.0);
  const double eta = std::sqrt(2.0 * ln2 / static_cast<double>(T));
  res.theoretical_regret_bound = m_scale * std::sqrt(2.0 * ln2 / static_cast<double>(T));

  // Coupled Hedge / MWU with normalized payoffs in [0, 1]
  // Row starts slightly biased (0.3, 0.7) to showcase genuine dynamic convergence!
  double wp0 = 1.0, wp1 = 1.0;
  double wq0 = 1.0, wq1 = 1.0;
  double sum_p0 = 0.0, sum_q0 = 0.0;
  double cum_loss_row = 0.0;
  double cum_loss_row_a0 = 0.0, cum_loss_row_a1 = 0.0;
  double cum_gain_col = 0.0;
  double cum_gain_col_b0 = 0.0, cum_gain_col_b1 = 0.0;

  const int sample_step = std::max(1, T / 10);
  res.t_sweep.reserve(12);
  res.gap_sweep.reserve(12);
  res.bound_sweep.reserve(12);

  for (int t = 1; t <= T; ++t) {
    const double p0 = wp0 / (wp0 + wp1);
    const double p1 = 1.0 - p0;
    const double q0 = wq0 / (wq0 + wq1);
    const double q1 = 1.0 - q0;

    sum_p0 += p0;
    sum_q0 += q0;

    // Row's normalized loss vector ell_row = L_norm * q = (l00 * q0, l11 * q1)
    const double lr0 = l00 * q0;
    const double lr1 = l11 * q1;
    const double round_loss = p0 * lr0 + p1 * lr1;
    cum_loss_row += round_loss;
    cum_loss_row_a0 += lr0;
    cum_loss_row_a1 += lr1;

    // Column's normalized reward vector rew_col = L_norm^T * p = (l00 * p0, l11 * p1)
    // Equivalently Column minimizes loss (1 - rew_col) in [0, 1]!
    const double gc0 = l00 * p0;
    const double gc1 = l11 * p1;
    cum_gain_col += round_loss;
    cum_gain_col_b0 += gc0;
    cum_gain_col_b1 += gc1;

    // Multiplicative weights update (renormalized to prevent underflow)
    wp0 *= std::exp(-eta * lr0);
    wp1 *= std::exp(-eta * lr1);
    const double s_wp = wp0 + wp1;
    wp0 /= s_wp;
    wp1 /= s_wp;

    wq0 *= std::exp(eta * gc0);
    wq1 *= std::exp(eta * gc1);
    const double s_wq = wq0 + wq1;
    wq0 /= s_wq;
    wq1 /= s_wq;

    if (t % sample_step == 0 || t == T) {
      const double pb0 = sum_p0 / static_cast<double>(t);
      const double qb0 = sum_q0 / static_cast<double>(t);
      const double g_val = std::max(pb0 * 1.0, (1.0 - pb0) * r) - std::min(qb0 * 1.0, (1.0 - qb0) * r);
      res.t_sweep.push_back(static_cast<double>(t));
      res.gap_sweep.push_back(g_val);
      res.bound_sweep.push_back(2.0 * m_scale * std::sqrt(2.0 * ln2 / static_cast<double>(t)));
    }
  }

  const double invT = 1.0 / static_cast<double>(T);
  res.emp_p0_bar = sum_p0 * invT;
  res.emp_q0_bar = sum_q0 * invT;
  res.emp_game_val = res.emp_p0_bar * res.emp_q0_bar * 1.0 + (1.0 - res.emp_p0_bar) * (1.0 - res.emp_q0_bar) * r;

  // Convert regrets back to unscaled game units
  res.avg_regret_row = m_scale * (cum_loss_row - std::min(cum_loss_row_a0, cum_loss_row_a1)) * invT;
  res.avg_regret_col = m_scale * (std::max(cum_gain_col_b0, cum_gain_col_b1) - cum_gain_col) * invT;

  const double br_col_against_pbar = std::max(res.emp_p0_bar * 1.0, (1.0 - res.emp_p0_bar) * r);
  const double br_row_against_qbar = std::min(res.emp_q0_bar * 1.0, (1.0 - res.emp_q0_bar) * r);
  res.nash_duality_gap = br_col_against_pbar - br_row_against_qbar;
  res.gap_regret_slack = (res.avg_regret_row + res.avg_regret_col) - res.nash_duality_gap;

  res.regret_bound_holds = (res.avg_regret_row <= res.theoretical_regret_bound + 1e-12) &&
                           (res.avg_regret_col <= res.theoretical_regret_bound + 1e-12) &&
                           (std::abs(res.gap_regret_slack) < 1e-11);

  res.certified = (res.saddle_err < 1e-12) &&
                  res.regret_bound_holds &&
                  (res.nash_duality_gap <= 2.0 * res.theoretical_regret_bound + 1e-12);
  return res;
}

} // namespace phainein::matrix_multiplicative_weights
