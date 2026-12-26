#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hermeneia::vickrey_combinatorial_core {

// Exact Day-Milgrom (2008) Core-Selecting Combinatorial Auction vs VCG Revenue Collapse under Complements:
// 2 items {A, B}; Bidder 1 values A at v_loc, Bidder 2 values B at v_loc, Bidder 3 values bundle AB at v_bundle,
// in the complementary core-tension regime v_loc < v_bundle < 2 * v_loc (canonical v_loc = 6, v_bundle = 10).
// - Efficient winners: {1, 2}, total welfare W* = 2 * v_loc = 12.0.
// - Exact VCG Clarke-Pivot payments: p1_vcg = p2_vcg = max(0, v_bundle - v_loc) = 4.0 => R_VCG = 8.0 < 10.0 = v_bundle!
//   Blocking coalition deficit (Bidder 3 + Seller): v_bundle - R_VCG = 2*v_loc - v_bundle = 2.0 > 0 (NOT IN CORE!).
// - Exact Day-Milgrom Nearest-VCG Core-Selecting payments:
//   min ||p - p_vcg||_2^2 s.t. p1 + p2 >= v_bundle, p1 <= v_loc, p2 <= v_loc
//   => p1_core = p2_core = v_bundle / 2 = 5.0, R_core = v_bundle = 10.0, exact 0.0 blocking deficit,
//   and Day-Milgrom max unilateral bid-shading incentive bound = p_core - p_vcg = v_loc - v_bundle/2 = 1.0!
struct CoreAuctionAudit {
  double v_local = 6.0;
  double v_bundle = 10.0;

  double efficient_welfare = 0.0;       // 12.0
  double vcg_payment_each = 0.0;        // 4.0
  double vcg_total_revenue = 0.0;       // 8.0
  double vcg_core_blocking_deficit = 0.0;  // 2.0 > 0
  bool vcg_in_core = false;

  double core_payment_each = 0.0;       // 5.0
  double core_total_revenue = 0.0;      // 10.0
  double core_blocking_deficit = 0.0;   // 0.0
  bool nearest_vcg_in_core = false;
  double core_revenue_lift = 0.0;       // 2.0
  double max_shading_incentive = 0.0;   // p_core - p_vcg = 1.0
  double vcg_collapse_at_equal_v = 0.0; // When v_bundle = v_local => R_VCG == 0.0!

  std::vector<double> vb_sweep;
  std::vector<double> vcg_rev_sweep;
  std::vector<double> core_rev_sweep;
};

inline CoreAuctionAudit audit_core_selecting_auction(double v_local = 6.0, double v_bundle = 10.0) {
  CoreAuctionAudit rep{};
  rep.v_local = std::clamp(v_local, 4.0, 12.0);
  rep.v_bundle = std::clamp(v_bundle, rep.v_local, 2.0 * rep.v_local - 0.25);

  rep.efficient_welfare = 2.0 * rep.v_local;
  rep.vcg_payment_each = std::max(0.0, rep.v_bundle - rep.v_local);
  rep.vcg_total_revenue = 2.0 * rep.vcg_payment_each;
  rep.vcg_core_blocking_deficit = std::max(0.0, rep.v_bundle - rep.vcg_total_revenue);
  rep.vcg_in_core = (rep.vcg_core_blocking_deficit <= 1e-13);

  rep.core_payment_each = std::max(rep.vcg_payment_each, 0.5 * rep.v_bundle);
  rep.core_total_revenue = 2.0 * rep.core_payment_each;
  rep.core_blocking_deficit = std::max(0.0, rep.v_bundle - rep.core_total_revenue);
  rep.nearest_vcg_in_core = (rep.core_blocking_deficit <= 1e-13 && rep.core_payment_each <= rep.v_local + 1e-13);
  rep.core_revenue_lift = rep.core_total_revenue - rep.vcg_total_revenue;
  rep.max_shading_incentive = rep.core_payment_each - rep.vcg_payment_each;
  rep.vcg_collapse_at_equal_v = 2.0 * std::max(0.0, rep.v_local - rep.v_local);

  for (int i = 0; i <= 8; ++i) {
    const double vb = rep.v_local + (rep.v_local - 0.5) * (static_cast<double>(i) / 8.0);
    rep.vb_sweep.push_back(vb);
    rep.vcg_rev_sweep.push_back(2.0 * std::max(0.0, vb - rep.v_local));
    rep.core_rev_sweep.push_back(vb);
  }
  return rep;
}

}  // namespace hermeneia::vickrey_combinatorial_core
