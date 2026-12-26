#pragma once

#include <klimax/ornstein_uhlenbeck_spectral.hpp>

namespace economics::vasicek_yield_curve_spectral {

struct VasicekCurveParams {
  double short_rate_r0{0.03};
  double mean_rate_rbar{0.06};
  double reversion_theta{0.5};
  double rate_vol_sigma{0.04};
  double maturity_T{10.0};
};

struct VasicekCurveReport {
  klimax::ornstein_uhlenbeck_spectral::OuVasicekResult ou;
  double term_spread_bps{0.0};    // (Y(T) - r0) * 10000
  double convexity_bias_bps{0.0}; // (sigma^2 / (2 theta^2)) * 10000
  double bond_duration_B{0.0};    // B(T)
  bool vasicek_curve_certified{false};
};

inline VasicekCurveReport analyze_vasicek_curve(const VasicekCurveParams& p) {
  VasicekCurveReport rep{};
  klimax::ornstein_uhlenbeck_spectral::OuVasicekParams op{};
  op.r0 = p.short_rate_r0;
  op.r_bar = p.mean_rate_rbar;
  op.theta = p.reversion_theta;
  op.sigma = p.rate_vol_sigma;
  op.horizon_T = p.maturity_T;

  rep.ou = klimax::ornstein_uhlenbeck_spectral::analyze_ou_vasicek(op);
  rep.term_spread_bps = (rep.ou.spot_yield_Y - rep.ou.r0) * 10000.0;
  rep.convexity_bias_bps = rep.ou.convexity_adj * 10000.0;
  rep.bond_duration_B = rep.ou.B_T;
  rep.vasicek_curve_certified = rep.ou.certified;
  return rep;
}

} // namespace economics::vasicek_yield_curve_spectral
