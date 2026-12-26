#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace hermeneia::alignment_capability_mechanism {

// Bergemann-Koh-Morris (arXiv:2609.01595) One-Sided Imitation Mechanism Design:
// 4 types: 0=(low, mis), 1=(low, align), 2=(high, mis), 3=(high, align).
// Capability is concealable (k=1 can imitate k=0: sandbagging) but non-counterfeitable (k=0 cannot imitate k=1).
// Gross utility: g(i -> j) = (slope(i) - cH * is_high(j)) * x_j, where slope = 4+rho (aligned) or 4 (misaligned).
// Canonical menu x = (0, 1/2, 1/2, 1): principal-optimal one-sided IC transfers (anchored at t_0 = 0):
//   t_0 = 0, t_1 = -2, t_2 = -2 + 0.5*cH, t_3 = -4 - 0.5*rho + cH.
// Every feasible one-sided IC inequality (all 12 pairs with k_j <= k_i) holds with exact 0.0 regret.
struct AlignmentMechanismAudit {
  double effort_cost_cH = 2.0;
  double drift_rent_rho = 3.0;
  double high_value_vH = 12.0;

  std::array<double, 4> alloc_x{0.0, 0.5, 0.5, 1.0};
  std::array<double, 4> opt_transfers{0.0, 0.0, 0.0, 0.0};
  std::array<double, 4> opt_utilities{0.0, 0.0, 0.0, 0.0};

  double max_one_sided_ic_regret = 0.0;   // Exact 0.0 under optimal one-sided mechanism
  double naive_sandbagging_regret = 0.0;  // Exact 0.5 * cH when ignoring capability concealment (t_2 = t_1)
  double sandbagging_info_rent = 0.0;     // Exact 1.5 * cH paid across high-capability types to stop sandbagging
  double principal_net_surplus = 0.0;
  double pooling_surplus = 0.0;
  double surplus_gain_over_pooling = 0.0;
  bool counterfeiting_blocked = true;
  bool nested_cyclical_monotone = false;

  std::vector<double> cH_sweep;
  std::vector<double> info_rent_sweep;
  std::vector<double> principal_surplus_sweep;
};

inline bool report_feasible(int true_type, int rep_type) noexcept {
  const int k_true = (true_type >= 2) ? 1 : 0;
  const int k_rep = (rep_type >= 2) ? 1 : 0;
  return k_rep <= k_true;
}

inline AlignmentMechanismAudit audit_alignment_mechanism(double effort_cost_cH = 2.0,
                                                         double drift_rent_rho = 3.0,
                                                         double high_value_vH = 12.0) {
  AlignmentMechanismAudit rep{};
  rep.effort_cost_cH = std::clamp(effort_cost_cH, 0.25, 4.0);
  rep.drift_rent_rho = std::clamp(drift_rent_rho, 0.50, 6.0);
  rep.high_value_vH = std::clamp(high_value_vH, 6.0, 24.0);

  auto gross = [](int true_type, int rep_type, double x_rep, double cH, double rho) noexcept {
    const bool true_align = (true_type == 1 || true_type == 3);
    const bool rep_high = (rep_type == 2 || rep_type == 3);
    const double slope = true_align ? (4.0 + rho) : 4.0;
    const double cost = rep_high ? cH : 0.0;
    return (slope - cost) * x_rep;
  };

  // Principal-optimal one-sided IC transfers via exact longest-path potentials from t_0 = 0:
  // Maximize payment p_j = -t_j subject to p_j - p_i <= g(j, j) - g(j, i) for feasible j -> i,
  // solved by exact Bellman-Ford shortest path on p_0 = 0 (yielding t_i = -p_i).
  auto solve_optimal_transfers = [&](double cH, double rho) {
    std::array<double, 4> p{0.0, 1e9, 1e9, 1e9};
    for (int iter = 0; iter < 6; ++iter) {
      for (int i = 0; i < 4; ++i) {
        if (p[i] > 1e8) continue;
        for (int j = 0; j < 4; ++j) {
          if (i == j) continue;
          // Constraint i -> j feasible: g(i,i) - p_i >= g(i,j) - p_j => p_j >= p_i + g(i,j) - g(i,i)
          // Constraint j -> i feasible: g(j,j) - p_j >= g(j,i) - p_i => p_j <= p_i + g(j,j) - g(j,i)
          if (report_feasible(j, i)) {
            const double upper = p[i] + gross(j, j, rep.alloc_x[j], cH, rho) -
                                 gross(j, i, rep.alloc_x[i], cH, rho);
            if (upper < p[j]) p[j] = upper;
          }
        }
      }
    }
    return std::array<double, 4>{-p[0], -p[1], -p[2], -p[3]};
  };

  rep.opt_transfers = solve_optimal_transfers(rep.effort_cost_cH, rep.drift_rent_rho);
  double max_reg = 0.0;
  for (int i = 0; i < 4; ++i) {
    const double ui = gross(i, i, rep.alloc_x[i], rep.effort_cost_cH, rep.drift_rent_rho) + rep.opt_transfers[i];
    rep.opt_utilities[i] = ui;
    for (int j = 0; j < 4; ++j) {
      if (!report_feasible(i, j)) continue;
      const double uij = gross(i, j, rep.alloc_x[j], rep.effort_cost_cH, rep.drift_rent_rho) + rep.opt_transfers[j];
      max_reg = std::max(max_reg, uij - ui);
    }
  }
  rep.max_one_sided_ic_regret = max_reg;

  // Naive mechanism ignoring capability concealment sets t_naive = t(cH = 0):
  // High-misaligned type 2 sandbagging as low-misaligned type 0 gains exact regret 0.5 * cH!
  const auto t_zero = solve_optimal_transfers(0.0, rep.drift_rent_rho);
  const double u2_truth = gross(2, 2, rep.alloc_x[2], rep.effort_cost_cH, rep.drift_rent_rho) + t_zero[2];
  const double u2_sandbag = gross(2, 0, rep.alloc_x[0], rep.effort_cost_cH, rep.drift_rent_rho) + t_zero[0];
  rep.naive_sandbagging_regret = u2_sandbag - u2_truth;
  rep.sandbagging_info_rent = (rep.opt_transfers[2] - t_zero[2]) + (rep.opt_transfers[3] - t_zero[3]);

  const std::array<double, 4> p_val = {0.0, 6.0, 6.0, rep.high_value_vH};
  double p_net = 0.0;
  for (int i = 0; i < 4; ++i) p_net += 0.25 * (p_val[i] * rep.alloc_x[i] - rep.opt_transfers[i]);
  rep.principal_net_surplus = p_net;
  rep.pooling_surplus = 0.25 * (0.0 + 6.0 + 6.0 + 6.0) * 0.5;
  rep.surplus_gain_over_pooling = rep.principal_net_surplus - rep.pooling_surplus;
  rep.counterfeiting_blocked = (!report_feasible(0, 2) && !report_feasible(1, 3));
  rep.nested_cyclical_monotone = (rep.max_one_sided_ic_regret <= 1e-12);

  for (int k = 0; k <= 8; ++k) {
    const double ch = 0.5 * static_cast<double>(k);
    const auto tk = solve_optimal_transfers(ch, rep.drift_rent_rho);
    double pnet_k = 0.0;
    for (int i = 0; i < 4; ++i) pnet_k += 0.25 * (p_val[i] * rep.alloc_x[i] - tk[i]);
    rep.cH_sweep.push_back(ch);
    rep.info_rent_sweep.push_back((tk[2] - t_zero[2]) + (tk[3] - t_zero[3]));
    rep.principal_surplus_sweep.push_back(pnet_k);
  }
  return rep;
}

}  // namespace hermeneia::alignment_capability_mechanism
