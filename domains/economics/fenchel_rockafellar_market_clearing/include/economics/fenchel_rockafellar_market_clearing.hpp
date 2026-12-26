#pragma once

#include <hermeneia/categorical_convex_duality.hpp>

namespace economics::fenchel_rockafellar_market_clearing {

struct FenchelMarketReport {
  hermeneia::categorical_convex_duality::FenchelDualityAudit duality{};
  bool market_clearing_certified = false;
};

inline FenchelMarketReport audit_fenchel_market_clearing(double a1 = 2.0,
                                                         double a2 = 4.0,
                                                         double kappa = 1.0,
                                                         double d1 = 5.0,
                                                         double d2 = 1.0) {
  FenchelMarketReport rep{};
  rep.duality = hermeneia::categorical_convex_duality::audit_fenchel_rockafellar(a1, a2, kappa, d1, d2);
  rep.market_clearing_certified = rep.duality.strong_duality_certified;
  return rep;
}

}  // namespace economics::fenchel_rockafellar_market_clearing
