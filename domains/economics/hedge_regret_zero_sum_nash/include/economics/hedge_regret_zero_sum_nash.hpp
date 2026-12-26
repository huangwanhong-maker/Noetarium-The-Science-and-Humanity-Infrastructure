#pragma once

#include <phainein/matrix_multiplicative_weights.hpp>

namespace economics::hedge_regret_zero_sum_nash {

struct ZeroSumLearningParams {
  double inspection_penalty_r{3.0};
  int trading_rounds_T{400};
};

struct ZeroSumLearningReport {
  phainein::matrix_multiplicative_weights::HedgeNashResult mwu;
  double exact_minimax_value{0.0};
  double empirical_duality_gap{0.0};
  double nash_distance_l1{0.0}; // |p_bar - p*| + |q_bar - q*|
  bool hedge_nash_certified{false};
};

inline ZeroSumLearningReport analyze_hedge_nash(const ZeroSumLearningParams& p) {
  ZeroSumLearningReport rep{};
  phainein::matrix_multiplicative_weights::HedgeNashParams hp{};
  hp.payoff_ratio_r = p.inspection_penalty_r;
  hp.horizon_T = p.trading_rounds_T;

  rep.mwu = phainein::matrix_multiplicative_weights::analyze_hedge_minimax(hp);
  rep.exact_minimax_value = rep.mwu.minimax_value;
  rep.empirical_duality_gap = rep.mwu.nash_duality_gap;
  rep.nash_distance_l1 = std::abs(rep.mwu.emp_p0_bar - rep.mwu.nash_p0_star) +
                         std::abs(rep.mwu.emp_q0_bar - rep.mwu.nash_p0_star);
  rep.hedge_nash_certified = rep.mwu.certified;
  return rep;
}

} // namespace economics::hedge_regret_zero_sum_nash
