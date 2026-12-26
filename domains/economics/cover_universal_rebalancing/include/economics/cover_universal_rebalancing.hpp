#pragma once

#include <phainein/universal_portfolio_cover.hpp>

namespace economics::cover_universal_rebalancing {

struct CoverRebalancingReport {
  phainein::universal_portfolio_cover::UniversalPortfolioAudit cover{};
  bool cover_rebalancing_certified = false;
};

inline CoverRebalancingReport audit_cover_rebalancing(double up_u = 2.0, double down_d = 0.5, double weight_b = 0.5) {
  CoverRebalancingReport rep{};
  rep.cover = phainein::universal_portfolio_cover::audit_universal_portfolio(up_u, down_d, weight_b);
  rep.cover_rebalancing_certified = rep.cover.volatility_pumping_certified;
  return rep;
}

}  // namespace economics::cover_universal_rebalancing
