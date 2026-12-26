#pragma once

#include <hermeneia/budget_constrained_clincher.hpp>

namespace economics::ausubel_clinching_budget_auctions {

struct BudgetAuctionReport {
  hermeneia::budget_constrained_clincher::BudgetClincherAudit clincher{};
  bool budget_auction_certified = false;
};

inline BudgetAuctionReport audit_budget_auction(double val_v1 = 10.0,
                                                double budget_B1 = 4.0,
                                                double val_v2 = 6.0,
                                                double budget_B2 = 8.0) {
  BudgetAuctionReport rep{};
  rep.clincher = hermeneia::budget_constrained_clincher::audit_budget_clincher(val_v1, budget_B1, val_v2, budget_B2);
  rep.budget_auction_certified = rep.clincher.clinching_certified;
  return rep;
}

}  // namespace economics::ausubel_clinching_budget_auctions
