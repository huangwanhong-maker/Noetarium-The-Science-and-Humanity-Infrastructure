#pragma once

// economics::myerson_land_auctions — Municipal Urban Land-Lease & Spectrum Auctions:
// Revenue Equivalence, Bulow-Klemperer Competition Advantage Over Monopoly Reserve Design,
// and Exact Greatest-Convex-Minorant Ironing of Bimodal Developer Valuations.
// Pure header-only C++20, zero I/O.

#include "hermeneia/myerson_ironing_duality.hpp"

#include <cstddef>
#include <vector>

namespace economics::myerson_land_auctions {

struct LandAuctionDesignReport {
  hermeneia::myerson_ironing_duality::RevenueEquivalenceBulowReport bulow_klemperer;
  hermeneia::myerson_ironing_duality::MyersonIroningReport bimodal_ironing;
  bool auction_design_certified = false;
};

[[nodiscard]] inline LandAuctionDesignReport audit_municipal_land_auctions(
    std::size_t n_developers = 2,
    double luxury_bid_top = 10.0) {
  LandAuctionDesignReport rep;
  rep.bulow_klemperer = hermeneia::myerson_ironing_duality::audit_revenue_equivalence_bulow_klemperer(
      n_developers);
  const std::vector<double> vals = {1.0, 3.0, 4.0, luxury_bid_top};
  const std::vector<double> probs = {0.15, 0.45, 0.15, 0.25};
  rep.bimodal_ironing = hermeneia::myerson_ironing_duality::audit_myerson_ironing(vals, probs);

  rep.auction_design_certified = (rep.bulow_klemperer.bulow_klemperer_holds &&
                                  rep.bimodal_ironing.raw_is_non_regular &&
                                  rep.bimodal_ironing.ironed_is_monotone &&
                                  rep.bimodal_ironing.optimal_rev_match_err < 1e-13 &&
                                  rep.bimodal_ironing.hull_dominance_min_gap >= -1e-13);
  return rep;
}

}  // namespace economics::myerson_land_auctions

