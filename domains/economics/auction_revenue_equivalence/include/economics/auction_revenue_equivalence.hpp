#pragma once

#include <hermeneia/vickrey_revenue_equivalence.hpp>

namespace economics::auction_revenue_equivalence {

struct SpectrumAuctionConfig {
    std::size_t bidders_n = 5;
    double license_max_val = 100.0;
    double bidder_type_frac = 0.70;
};

struct SpectrumAuctionReport {
    hermeneia::vickrey_revenue_equivalence::RevenueEquivResult rev;
    double seller_capture_pct = 0.0;
};

inline SpectrumAuctionReport evaluate(const SpectrumAuctionConfig& cfg) {
    hermeneia::vickrey_revenue_equivalence::RevenueEquivConfig c{
        cfg.bidders_n, cfg.license_max_val, cfg.bidder_type_frac};
    SpectrumAuctionReport rep;
    rep.rev = hermeneia::vickrey_revenue_equivalence::analyze(c);
    rep.seller_capture_pct = 100.0 * rep.rev.expected_rev_second_price / std::max(1e-12, rep.rev.expected_max_val);
    return rep;
}

} // namespace economics::auction_revenue_equivalence
