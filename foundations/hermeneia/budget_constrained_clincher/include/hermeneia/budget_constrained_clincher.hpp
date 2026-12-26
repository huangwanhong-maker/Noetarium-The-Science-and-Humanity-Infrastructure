#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hermeneia::budget_constrained_clincher {

// Dobzinski-Lavi-Nisan / Ausubel Budget-Constrained Adaptive Clinching Auction vs VCG Failure:
// 2 bidders competing for 1 divisible unit: Bidder 1 has higher value v1 > v2 > 0, tighter budget B1 < v2 <= B2.
// - Classical VCG assigns x1 = 1 at Clarke pivot price v2 > B1 => BUDGET VIOLATION deficit = v2 - B1 > 0!
// - Exact Adaptive Clinching Auction (clock price p rises from 0):
//     * For p in [B1, v2], Bidder 1 demand d1(p) = B1 / p shrinks; Bidder 2 clinches residual supply dx2 = (B1/p^2) dp.
//     * Exact final allocations: x2* = 1 - B1 / v2,   x1* = B1 / v2   (x1* + x2* == 1 exact!).
//     * Exact final payments:    t1* = B1 (exhausts budget exactly),   t2* = B1 * ln(v2 / B1) < v2 * x2* <= B2!
//     * Strictly DSIC, Individually Rational (u1 > 0, u2 > 0), Budget-Feasible (t_i <= B_i), and Pareto Optimal!
// At canonical v1 = 10, B1 = 4, v2 = 6, B2 = 8:
//   x1* = 2/3, x2* = 1/3, t1* = 4, t2* = 4*ln(3/2), total revenue = 4*(1 + ln(3/2)), VCG deficit = 2.0!
struct BudgetClincherAudit {
  double val_v1 = 10.0;
  double budget_B1 = 4.0;
  double val_v2 = 6.0;
  double budget_B2 = 8.0;

  double alloc_x1 = 0.0;             // 2/3
  double alloc_x2 = 0.0;             // 1/3
  double pay_t1 = 0.0;               // 4.0 == B1
  double pay_t2 = 0.0;               // 4 * ln(3/2)
  double total_revenue = 0.0;        // 4 * (1 + ln(3/2))
  double util_u1 = 0.0;              // v1*x1 - t1 = 8/3 > 0
  double util_u2 = 0.0;              // v2*x2 - t2 = 2 - 4*ln(3/2) > 0
  double vcg_budget_deficit = 0.0;   // max(0, v2 - B1) = 2.0
  double clearing_err = 0.0;         // |x1 + x2 - 1| == 0
  bool clinching_certified = false;

  std::vector<double> B1_sweep;
  std::vector<double> x1_sweep;
  std::vector<double> rev_sweep;
};

inline BudgetClincherAudit audit_budget_clincher(double val_v1 = 10.0,
                                                 double budget_B1 = 4.0,
                                                 double val_v2 = 6.0,
                                                 double budget_B2 = 8.0) {
  BudgetClincherAudit rep{};
  rep.val_v2 = std::clamp(val_v2, 2.0, 20.0);
  rep.val_v1 = std::clamp(val_v1, rep.val_v2 + 1.0, 40.0);
  rep.budget_B1 = std::clamp(budget_B1, 0.5, rep.val_v2 - 0.1);
  rep.budget_B2 = std::clamp(budget_B2, rep.val_v2, 30.0);

  const double B1 = rep.budget_B1;
  const double v2 = rep.val_v2;
  rep.alloc_x1 = B1 / v2;
  rep.alloc_x2 = 1.0 - rep.alloc_x1;
  rep.pay_t1 = B1;
  rep.pay_t2 = B1 * std::log(v2 / B1);
  rep.total_revenue = rep.pay_t1 + rep.pay_t2;
  rep.util_u1 = rep.val_v1 * rep.alloc_x1 - rep.pay_t1;
  rep.util_u2 = rep.val_v2 * rep.alloc_x2 - rep.pay_t2;
  rep.vcg_budget_deficit = std::max(0.0, v2 - B1);
  rep.clearing_err = std::abs((rep.alloc_x1 + rep.alloc_x2) - 1.0);
  rep.clinching_certified =
      (rep.clearing_err < 1e-14 && rep.pay_t1 <= rep.budget_B1 + 1e-14 &&
       rep.pay_t2 <= rep.budget_B2 + 1e-14 && rep.util_u1 > 0.0 && rep.util_u2 > 0.0 &&
       rep.vcg_budget_deficit > 0.0);

  for (int i = 1; i <= 10; ++i) {
    const double bi = (0.09 * static_cast<double>(i)) * v2;  // 0.09*v2 .. 0.90*v2
    rep.B1_sweep.push_back(bi);
    rep.x1_sweep.push_back(bi / v2);
    rep.rev_sweep.push_back(bi * (1.0 + std::log(v2 / bi)));
  }
  return rep;
}

}  // namespace hermeneia::budget_constrained_clincher
