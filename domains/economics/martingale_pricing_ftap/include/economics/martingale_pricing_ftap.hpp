#pragma once

// economics::martingale_pricing_ftap — Complete vs. Incomplete Asset Market Pricing
// Certifying FTAP I & II, Farkas State-Price Duality, and Doob Optional Stopping.
// Pure header-only C++20, zero I/O.

#include "phainein/martingale_doob_optional.hpp"

namespace economics::martingale_pricing_ftap {

struct AssetPricingFtapReport {
  phainein::martingale_doob_optional::FtapMarketReport market;
  bool asset_pricing_certified = false;
};

[[nodiscard]] inline AssetPricingFtapReport audit_asset_pricing_ftap(
    double risk_free_R = 1.05,
    double up_factor = 1.25,
    double down_factor = 0.85,
    double strike_K = 1.00) {
  AssetPricingFtapReport rep;
  rep.market = phainein::martingale_doob_optional::audit_ftap_and_doob(
      risk_free_R, up_factor, down_factor, strike_K);
  rep.asset_pricing_certified = rep.market.ftap_and_doob_certified;
  return rep;
}

}  // namespace economics::martingale_pricing_ftap

