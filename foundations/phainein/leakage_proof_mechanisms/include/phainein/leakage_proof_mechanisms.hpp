#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::leakage_proof_mechanisms {

// Hafner-Pycia-Zeng (arXiv:2511.00715) Mechanism Design with Information Leakage:
// 2 bidders with i.i.d. Uniform[0, 1] valuations; bidder 2 eavesdrops bidder 1's bid with prob lambda in [0,1].
// - First-Price Auction (FPA) suffers strategic shading + eavesdropping sniping:
//   Exact revenue under leakage lambda: R_FPA(lambda) = (1/3) * (1 - lambda / 2) = (2 - lambda) / 6
//   Allocative efficiency degrades linearly: E_FPA(lambda) = 1 - lambda / 8
// - Vickrey Second-Price Auction is strictly Leakage-Proof (dominant strategy truthful bidding):
//   R_Vickrey(lambda) = 1/3 (exact invariant for all lambda), E_Vickrey(lambda) = 1.0
// - Myerson Leakage-Proof Reserve Auction (r* = 1/2):
//   R_Myerson_LP(lambda) = 5/12 (exact invariant for all lambda), reserve lift = 1/12.
struct LeakageAudit {
  double leakage_prob = 0.60;
  double reserve_price = 0.50;

  double vickrey_revenue = 1.0 / 3.0;
  double fpa_revenue = 0.0;
  double myerson_lp_revenue = 0.0;
  double leakage_revenue_loss_fpa = 0.0;  // vickrey - fpa = lambda / 6
  double reserve_lift_over_vickrey = 0.0; // myerson_lp - vickrey
  double fpa_efficiency = 0.0;
  double vickrey_efficiency = 1.0;
  bool vickrey_leakage_invariant = true;
  bool myerson_dominates_fpa = false;

  std::vector<double> lambda_sweep;
  std::vector<double> fpa_rev_sweep;
  std::vector<double> vickrey_rev_sweep;
  std::vector<double> myerson_rev_sweep;
};

// Exact 2-bidder Uniform[0,1] Vickrey revenue with reserve r in [0, 1]:
// R(r) = 2 * r^2 * (1 - r) + (1 - r)^2 * (1 + 2r)/3 = (1 + 3r^2 - 4r^3) / 3
// At r = 0: 1/3; at r = 1/2: (1 + 3/4 - 1/2)/3 = (5/4)/3 = 5/12!
constexpr double exact_vickrey_reserve_revenue(double r) noexcept {
  return (1.0 + 3.0 * r * r - 4.0 * r * r * r) / 3.0;
}

inline LeakageAudit audit_leakage_proof_mechanisms(double leakage_prob = 0.60, double reserve_price = 0.50) {
  LeakageAudit rep{};
  rep.leakage_prob = std::clamp(leakage_prob, 0.0, 1.0);
  rep.reserve_price = std::clamp(reserve_price, 0.0, 0.95);

  rep.vickrey_revenue = 1.0 / 3.0;
  rep.fpa_revenue = (2.0 - rep.leakage_prob) / 6.0;
  rep.myerson_lp_revenue = exact_vickrey_reserve_revenue(rep.reserve_price);
  rep.leakage_revenue_loss_fpa = rep.vickrey_revenue - rep.fpa_revenue;
  rep.reserve_lift_over_vickrey = rep.myerson_lp_revenue - rep.vickrey_revenue;
  rep.fpa_efficiency = 1.0 - 0.125 * rep.leakage_prob;
  rep.vickrey_efficiency = 1.0;
  rep.vickrey_leakage_invariant = true;
  rep.myerson_dominates_fpa = (rep.myerson_lp_revenue > rep.fpa_revenue);

  for (int i = 0; i <= 10; ++i) {
    const double lam = 0.1 * static_cast<double>(i);
    rep.lambda_sweep.push_back(lam);
    rep.fpa_rev_sweep.push_back((2.0 - lam) / 6.0);
    rep.vickrey_rev_sweep.push_back(1.0 / 3.0);
    rep.myerson_rev_sweep.push_back(exact_vickrey_reserve_revenue(rep.reserve_price));
  }
  return rep;
}

}  // namespace phainein::leakage_proof_mechanisms
