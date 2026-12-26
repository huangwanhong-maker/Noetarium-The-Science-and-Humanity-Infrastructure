#pragma once

#include <phainein/divisia_gauge_curvature.hpp>

namespace economics::malaney_weinstein_price_gauge {

struct PriceGaugeReport {
  phainein::divisia_gauge_curvature::DivisiaGaugeAudit gauge{};
  bool price_gauge_certified = false;
};

inline PriceGaugeReport audit_price_gauge(double share_swing_dw = 0.25,
                                          double rel_logprice_dx = 0.80,
                                          double numeraire_shift = 0.50) {
  PriceGaugeReport rep{};
  rep.gauge = phainein::divisia_gauge_curvature::audit_divisia_gauge(share_swing_dw, rel_logprice_dx, numeraire_shift);
  rep.price_gauge_certified =
      (rep.gauge.stokes_gauge_err < 1e-13 && rep.gauge.numeraire_invariance_err < 1e-13 &&
       rep.gauge.cobb_douglas_holonomy == 0.0);
  return rep;
}

}  // namespace economics::malaney_weinstein_price_gauge
