#pragma once

#include <phainein/leakage_proof_mechanisms.hpp>

namespace economics::information_leakage_auctions {

struct LeakageAuctionReport {
  phainein::leakage_proof_mechanisms::LeakageAudit leakage{};
  bool leakage_auction_certified = false;
};

inline LeakageAuctionReport audit_leakage_auctions(double leakage_prob = 0.60,
                                                   double reserve_price = 0.50) {
  LeakageAuctionReport rep{};
  rep.leakage = phainein::leakage_proof_mechanisms::audit_leakage_proof_mechanisms(
      leakage_prob, reserve_price);
  rep.leakage_auction_certified =
      (rep.leakage.vickrey_leakage_invariant &&
       rep.leakage.myerson_dominates_fpa &&
       rep.leakage.vickrey_efficiency >= rep.leakage.fpa_efficiency);
  return rep;
}

}  // namespace economics::information_leakage_auctions
