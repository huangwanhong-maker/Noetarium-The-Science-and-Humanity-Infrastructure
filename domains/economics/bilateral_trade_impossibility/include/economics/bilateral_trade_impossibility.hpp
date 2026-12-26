#pragma once

#include <hermeneia/myerson_satterthwaite_trade.hpp>

namespace economics::bilateral_trade_impossibility {

struct BilateralTradeReport {
  hermeneia::myerson_satterthwaite_trade::MyersonSatterthwaiteAudit trade{};
  bool bilateral_impossibility_certified = false;
};

inline BilateralTradeReport audit_bilateral_trade(double scale_L = 1.0, double threshold_delta = 0.25) {
  BilateralTradeReport rep{};
  rep.trade = hermeneia::myerson_satterthwaite_trade::audit_myerson_satterthwaite(scale_L, threshold_delta);
  rep.bilateral_impossibility_certified = rep.trade.impossibility_certified;
  return rep;
}

}  // namespace economics::bilateral_trade_impossibility
