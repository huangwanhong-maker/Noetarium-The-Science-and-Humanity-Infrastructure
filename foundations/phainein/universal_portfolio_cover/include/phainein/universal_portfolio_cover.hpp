#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::universal_portfolio_cover {

// Cover's Universal Portfolio & Shannon's Demon Constant-Rebalanced Volatility Pumping:
// 2-asset oscillatory market: Asset 1 (Cash) = 1 every step; Asset 2 alternates u > 1 and d = 1/u < 1.
// Buy-and-Hold wealth after any 2-step cycle = 1.0 for BOTH assets (zero buy-and-hold growth!).
// Constant-Rebalanced Portfolio CRP(b) (fraction b in volatile asset, 1-b in cash):
//   W_2(b) = (1 - b + b*u) * (1 - b + b*d)
// Exact optimal CRP fraction maximizing W_2(b):
//   b* = (u + d - 2) / (2 * (u - 1) * (1 - d))   (== 1/2 for EVERY symmetric pair d = 1/u!)
// At canonical u = 2, d = 1/2, b* = 1/2:
//   W_2(1/2) = (3/2) * (3/4) = 9/8 = 1.125 > 1 => per-step volatility pumping growth = (1/2)*ln(9/8) > 0!
// Exact Cover Universal Portfolio (uniform Dirichlet(1,1) integral over b in [0,1]):
//   - 1 cycle (2 steps):  W_univ_1 = int_0^1 W_2(b) db = 1 + (u+d-2)/2 - (u-1)*(1-d)/3  (= 13/12 at u=2, d=1/2!)
//   - 2 cycles (4 steps): W_univ_2 = int_0^1 W_2(b)^2 db (= 47/40 = 1.175 at u=2, d=1/2!)
//   - Exact Cover Regret bound: ln(W_2(b*)^2 / W_univ_2) <= (1/2) * ln(5) (actually ln((81/64)/(47/40)) = ln(405/376) << 0.5*ln(5)!)
struct UniversalPortfolioAudit {
  double up_u = 2.0;
  double down_d = 0.5;
  double weight_b = 0.5;

  double buy_hold_best_wealth = 1.0;
  double opt_crp_b_star = 0.0;          // 0.5 exact
  double opt_crp_cycle_wealth = 0.0;    // 9/8 = 1.125
  double opt_crp_per_step_growth = 0.0; // (1/2)*ln(9/8) > 0
  double active_crp_cycle_wealth = 0.0;
  double cover_univ_1cycle = 0.0;       // 13/12 exact
  double cover_univ_2cycle = 0.0;       // 47/40 = 1.175 exact
  double cover_2cycle_regret = 0.0;     // ln((9/8)^2 / (47/40)) = ln(405/376)
  double cover_regret_bound = 0.0;      // 0.5 * ln(5)
  bool volatility_pumping_certified = false;

  std::vector<double> b_sweep;
  std::vector<double> cycle_wealth_sweep;
};

inline double cycle_wealth(double b, double u, double d) noexcept {
  return (1.0 + b * (u - 1.0)) * (1.0 - b * (1.0 - d));
}

inline UniversalPortfolioAudit audit_universal_portfolio(double up_u = 2.0,
                                                         double down_d = 0.5,
                                                         double weight_b = 0.5) {
  UniversalPortfolioAudit rep{};
  rep.up_u = std::clamp(up_u, 1.25, 4.0);
  rep.down_d = std::clamp(down_d, 0.25, 0.90);
  rep.weight_b = std::clamp(weight_b, 0.0, 1.0);

  const double u = rep.up_u;
  const double d = rep.down_d;
  const double A = u - 1.0;
  const double B = 1.0 - d;
  // W_2(b) = 1 + c1*b + c2*b^2 where c1 = A - B = u + d - 2, c2 = -A*B
  const double c1 = A - B;
  const double c2 = -A * B;

  rep.buy_hold_best_wealth = std::max(1.0, u * d);
  rep.opt_crp_b_star = std::clamp(c1 / (2.0 * A * B), 0.0, 1.0);
  rep.opt_crp_cycle_wealth = cycle_wealth(rep.opt_crp_b_star, u, d);
  rep.opt_crp_per_step_growth = 0.5 * std::log(rep.opt_crp_cycle_wealth);
  rep.active_crp_cycle_wealth = cycle_wealth(rep.weight_b, u, d);

  // Exact analytic polynomial integrals over b in [0, 1]:
  rep.cover_univ_1cycle = 1.0 + c1 / 2.0 + c2 / 3.0;
  // (1 + c1*b + c2*b^2)^2 = 1 + 2*c1*b + (c1^2 + 2*c2)*b^2 + 2*c1*c2*b^3 + c2^2*b^4
  rep.cover_univ_2cycle = 1.0 + c1 + (c1 * c1 + 2.0 * c2) / 3.0 + (c1 * c2) / 2.0 + (c2 * c2) / 5.0;
  const double opt_2cycle = rep.opt_crp_cycle_wealth * rep.opt_crp_cycle_wealth;
  rep.cover_2cycle_regret = std::log(opt_2cycle / rep.cover_univ_2cycle);
  rep.cover_regret_bound = 0.5 * std::log(5.0);
  rep.volatility_pumping_certified =
      (rep.opt_crp_cycle_wealth >= rep.buy_hold_best_wealth - 1e-14 &&
       rep.cover_2cycle_regret >= -1e-14 &&
       rep.cover_2cycle_regret <= rep.cover_regret_bound + 1e-12);

  for (int i = 0; i <= 10; ++i) {
    const double bi = 0.1 * static_cast<double>(i);
    rep.b_sweep.push_back(bi);
    rep.cycle_wealth_sweep.push_back(cycle_wealth(bi, u, d));
  }
  return rep;
}

}  // namespace phainein::universal_portfolio_cover
