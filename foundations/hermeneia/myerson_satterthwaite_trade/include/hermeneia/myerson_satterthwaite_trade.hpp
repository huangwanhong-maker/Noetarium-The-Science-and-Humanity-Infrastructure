#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hermeneia::myerson_satterthwaite_trade {

// Myerson-Satterthwaite (1983) Bilateral Trade Impossibility & Chatterjee-Samuelson Second-Best Double Auction:
// Independent Uniform[0, L] buyer value v and seller cost c (canonical L = 1.0).
// Trade rule: trade occurs whenever v - c >= delta * L, for normalized threshold delta in [0, 1].
// - Exact Expected Gains from Trade: W(delta) = L * (1/6 - delta^2 / 2 + delta^3 / 3)
//     * First-Best (delta = 0):                W_FB = L / 6,   trade prob = 1/2.
//     * Second-Best Chatterjee-Samuelson (delta = 1/4):
//       W_SB = (9/64) * L,  exact efficiency ratio W_SB / W_FB = 27/32 = 0.84375,  trade prob = 9/32!
// - Exact Myerson-Satterthwaite Virtual-Surplus Budget Balance Function:
//     BB(delta) = L * (4*delta - 1) * (1 - delta)^2 / 6!
//     * At delta = 0 (First-Best VCG): BB(0) = -L / 6 < 0 (STRICTLY IMPOSSIBLE to budget-balance!)
//     * For EVERY delta in [0, 1/4):   BB(delta) < 0 (impossibility zone!)
//     * At delta* = 1/4:               BB(1/4) == 0.0 EXACT (first budget-balanced BIC/IR optimum!)
//     * Unavoidable private-information deadweight loss: W_FB - W_SB = (5/192)*L (= 5/32 of First-Best)!
struct MyersonSatterthwaiteAudit {
  double scale_L = 1.0;
  double threshold_delta = 0.25;

  double first_best_welfare = 0.0;       // L / 6
  double vcg_budget_balance = 0.0;       // -L / 6 < 0 (Impossibility!)
  double second_best_welfare = 0.0;      // (9/64) * L
  double second_best_eff_ratio = 0.0;    // 27/32 = 0.84375
  double info_deadweight_loss = 0.0;     // (5/192) * L
  double second_best_trade_prob = 0.0;   // 9/32 = 0.28125
  double active_welfare = 0.0;
  double active_budget_balance = 0.0;
  bool active_budget_feasible = false;
  bool impossibility_certified = false;

  std::vector<double> delta_sweep;
  std::vector<double> welfare_sweep;
  std::vector<double> budget_sweep;
};

inline double expected_welfare(double d, double L) noexcept {
  return L * ((1.0 / 6.0) - 0.5 * d * d + (1.0 / 3.0) * d * d * d);
}

inline double virtual_budget_balance(double d, double L) noexcept {
  return L * (4.0 * d - 1.0) * (1.0 - d) * (1.0 - d) / 6.0;
}

inline MyersonSatterthwaiteAudit audit_myerson_satterthwaite(double scale_L = 1.0,
                                                             double threshold_delta = 0.25) {
  MyersonSatterthwaiteAudit rep{};
  rep.scale_L = std::clamp(scale_L, 0.5, 20.0);
  rep.threshold_delta = std::clamp(threshold_delta, 0.0, 0.90);
  const double L = rep.scale_L;

  rep.first_best_welfare = expected_welfare(0.0, L);
  rep.vcg_budget_balance = virtual_budget_balance(0.0, L);
  rep.second_best_welfare = expected_welfare(0.25, L);
  rep.second_best_eff_ratio = rep.second_best_welfare / rep.first_best_welfare;
  rep.info_deadweight_loss = rep.first_best_welfare - rep.second_best_welfare;
  rep.second_best_trade_prob = 0.5 * 0.75 * 0.75;
  rep.active_welfare = expected_welfare(rep.threshold_delta, L);
  rep.active_budget_balance = virtual_budget_balance(rep.threshold_delta, L);
  rep.active_budget_feasible = (rep.active_budget_balance >= -1e-14);
  rep.impossibility_certified =
      (rep.vcg_budget_balance < 0.0 && std::abs(virtual_budget_balance(0.25, L)) < 1e-14 &&
       std::abs(rep.second_best_eff_ratio - (27.0 / 32.0)) < 1e-14);

  for (int i = 0; i <= 12; ++i) {
    const double di = 0.0625 * static_cast<double>(i);  // 0.00 .. 0.75 (hits 0.25 at i=4!)
    rep.delta_sweep.push_back(di);
    rep.welfare_sweep.push_back(expected_welfare(di, L));
    rep.budget_sweep.push_back(virtual_budget_balance(di, L));
  }
  return rep;
}

}  // namespace hermeneia::myerson_satterthwaite_trade
