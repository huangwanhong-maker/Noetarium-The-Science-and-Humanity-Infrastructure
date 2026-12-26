#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hermeneia::algorithmic_contract_design {

// Dutting-Roughgarden-Talgam-Cohen Algorithmic Contract Theory:
// Principal-agent hidden action (2 actions: shirk a0 cost 0, exert a1 cost c > 0; 2 outcomes: low 0, high R > 0).
// High-outcome success probs: p0 (shirk) < p1 (exert) with limited liability t >= 0.
// - First-best (observable action) principal profit: W_FB = p1 * R - c (when p1*R - c >= p0*R).
// - Exact Optimal Limited-Liability Contract (moral hazard):
//   Pays t_low = 0, t_high = c / (p1 - p0) => expected payment p1 * c / (p1 - p0),
//   exact agent limited-liability information rent = p0 * c / (p1 - p0) > 0,
//   exact optimal principal profit = p1 * R - p1 * c / (p1 - p0).
// - Exact Best Linear Contract alpha * outcome: alpha* = c / ((p1 - p0) * R) achieves exact SAME profit in 2-outcome
//   binary settings, while in a 3-outcome benchmark (0, R/2, R) optimal nonlinear pays ONLY on top outcome while
//   best linear overpays on middle outcome (strict linear-vs-optimal approximation gap > 1)!
struct ContractDesignAudit {
  double reward_R = 20.0;
  double effort_cost_c = 3.0;
  double prob_shirk_p0 = 0.25;
  double prob_effort_p1 = 0.75;

  double first_best_surplus = 0.0;        // 0.75*20 - 3 = 12.0
  double opt_high_bonus = 0.0;            // c / (p1 - p0) = 6.0
  double agent_info_rent = 0.0;           // p0 * c / (p1 - p0) = 1.5
  double opt_principal_profit = 0.0;      // 15.0 - 4.5 = 10.5
  double opt_linear_share_alpha = 0.0;    // 6.0 / 20.0 = 0.30
  double shirk_baseline_profit = 0.0;     // 0.25 * 20 = 5.0
  double ic_binding_err = 0.0;            // |(p1*t - c) - p0*t| == 0

  // 3-outcome gap benchmark: outcomes {0, 10, 20}, shirk=(0.4, 0.5, 0.1), effort=(0.1, 0.5, 0.4), c=3:
  // Exact optimal nonlinear pays ONLY on outcome 20: t20 = 3 / (0.4 - 0.1) = 10 => E[t] = 0.4*10 = 4.0 => Pi_opt = 13 - 4 = 9.0
  // Best linear contract alpha*r: E_1[r]=13, E_0[r]=7 => alpha = 3 / (13 - 7) = 0.5 => E_1[t] = 6.5 => Pi_lin = 13 - 6.5 = 6.5!
  // Exact OPT / LINEAR approximation ratio = 9.0 / 6.5 = 18/13 > 1 (<= 2 bound)!
  double three_outcome_opt_profit = 9.0;
  double three_outcome_lin_profit = 6.5;
  double opt_over_linear_ratio = 18.0 / 13.0;

  std::vector<double> c_sweep;
  std::vector<double> opt_profit_sweep;
  std::vector<double> info_rent_sweep;
};

inline ContractDesignAudit audit_algorithmic_contracts(double reward_R = 20.0,
                                                       double effort_cost_c = 3.0,
                                                       double prob_shirk_p0 = 0.25,
                                                       double prob_effort_p1 = 0.75) {
  ContractDesignAudit rep{};
  rep.reward_R = std::clamp(reward_R, 10.0, 50.0);
  rep.prob_shirk_p0 = std::clamp(prob_shirk_p0, 0.05, 0.50);
  rep.prob_effort_p1 = std::clamp(prob_effort_p1, rep.prob_shirk_p0 + 0.15, 0.95);
  rep.effort_cost_c = std::clamp(effort_cost_c, 0.5, 8.0);

  const double dp = rep.prob_effort_p1 - rep.prob_shirk_p0;
  rep.first_best_surplus = rep.prob_effort_p1 * rep.reward_R - rep.effort_cost_c;
  rep.opt_high_bonus = rep.effort_cost_c / dp;
  rep.agent_info_rent = rep.prob_shirk_p0 * rep.opt_high_bonus;
  rep.opt_principal_profit = rep.prob_effort_p1 * (rep.reward_R - rep.opt_high_bonus);
  rep.opt_linear_share_alpha = rep.opt_high_bonus / rep.reward_R;
  rep.shirk_baseline_profit = rep.prob_shirk_p0 * rep.reward_R;
  rep.ic_binding_err = std::abs((rep.prob_effort_p1 * rep.opt_high_bonus - rep.effort_cost_c) -
                                (rep.prob_shirk_p0 * rep.opt_high_bonus));

  rep.three_outcome_opt_profit = 9.0;
  rep.three_outcome_lin_profit = 6.5;
  rep.opt_over_linear_ratio = 18.0 / 13.0;

  for (int i = 0; i <= 8; ++i) {
    const double ci = 0.5 + 0.75 * static_cast<double>(i);  // 0.5 .. 6.5
    const double bi = ci / dp;
    rep.c_sweep.push_back(ci);
    rep.opt_profit_sweep.push_back(rep.prob_effort_p1 * (rep.reward_R - bi));
    rep.info_rent_sweep.push_back(rep.prob_shirk_p0 * bi);
  }
  return rep;
}

}  // namespace hermeneia::algorithmic_contract_design
