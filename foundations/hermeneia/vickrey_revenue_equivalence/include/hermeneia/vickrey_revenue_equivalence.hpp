#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::vickrey_revenue_equivalence {

struct RevenueEquivConfig {
    std::size_t bidders_n = 5;     // n >= 2 i.i.d. U[0, v_max]
    double max_valuation = 100.0;  // V_max > 0
    double probe_val_frac = 0.70;  // v / V_max in [0, 1]
};

struct BidCurvePoint {
    double v_frac = 0.0;
    double bid_second_price = 0.0;
    double bid_first_price = 0.0;
    double bid_all_pay = 0.0;
};

struct RevenueEquivResult {
    double expected_rev_first_price = 0.0;  // V_max * (n-1)/(n+1)
    double expected_rev_second_price = 0.0; // V_max * (n-1)/(n+1)
    double expected_rev_all_pay = 0.0;      // V_max * (n-1)/(n+1)
    double max_revenue_discrepancy = 0.0;   // exact 0
    double expected_max_val = 0.0;          // V_max * n/(n+1)
    double expected_bidder_surplus = 0.0;   // V_max / (n+1)
    double probe_bid_1st = 0.0;             // V * (n-1)/n * v_frac
    double probe_bid_2nd = 0.0;             // V * v_frac
    double probe_bid_allpay = 0.0;          // V * (n-1)/n * v_frac^n
    double shading_factor = 0.0;            // (n-1)/n
    std::vector<BidCurvePoint> bid_curves;
};

inline RevenueEquivResult analyze(const RevenueEquivConfig& cfg) {
    const std::size_t n = std::clamp<std::size_t>(cfg.bidders_n, 2, 30);
    const double dn = static_cast<double>(n);
    const double V = std::max(1.0, cfg.max_valuation);
    const double vf = std::clamp(cfg.probe_val_frac, 0.0, 1.0);

    // Exact closed-form expected revenue across all 3 standard auctions for U[0, V]
    // 1st-price: E[b_1(Y_1)] = ((n-1)/n) * E[max_i v_i] = ((n-1)/n) * (n/(n+1))*V = ((n-1)/(n+1))*V
    // 2nd-price: E[Y_2] = ((n-1)/(n+1))*V
    // All-pay:   n * E[b_ap(v)] = n * ((n-1)/n) * V * integral_0^1 u^n du = ((n-1)/(n+1))*V
    const double rev1 = ((dn - 1.0) / dn) * (dn / (dn + 1.0)) * V;
    const double rev2 = ((dn - 1.0) / (dn + 1.0)) * V;
    const double rev_ap = dn * ((dn - 1.0) / dn) * V / (dn + 1.0);

    RevenueEquivResult out;
    out.expected_rev_first_price = rev1;
    out.expected_rev_second_price = rev2;
    out.expected_rev_all_pay = rev_ap;
    out.max_revenue_discrepancy = std::max({std::abs(rev1 - rev2), std::abs(rev1 - rev_ap), std::abs(rev2 - rev_ap)});
    out.expected_max_val = (dn / (dn + 1.0)) * V;
    out.expected_bidder_surplus = out.expected_max_val - rev2;
    out.shading_factor = (dn - 1.0) / dn;
    out.probe_bid_1st = V * out.shading_factor * vf;
    out.probe_bid_2nd = V * vf;
    out.probe_bid_allpay = V * out.shading_factor * std::pow(vf, dn);

    const std::size_t M = 25;
    out.bid_curves.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double u = static_cast<double>(i) / static_cast<double>(M - 1);
        out.bid_curves.push_back({u, V * u, V * out.shading_factor * u, V * out.shading_factor * std::pow(u, dn)});
    }
    return out;
}

} // namespace hermeneia::vickrey_revenue_equivalence
