#pragma once

#include <klimax/feynman_kac_black_scholes.hpp>

namespace economics::black_scholes_greeks_pde {

struct OptionPdeParams {
  double spot_S{100.0};
  double strike_K{100.0};
  double rate_r{0.05};
  double vol_sigma{0.20};
  double maturity_T{1.0};
};

struct OptionPdeReport {
  klimax::feynman_kac_black_scholes::BlackScholesResult bs;
  double intrinsic_call{0.0};
  double time_value_call{0.0};
  double hedge_ratio_delta{0.0};
  bool bs_pde_certified{false};
};

inline OptionPdeReport analyze_option_pde(const OptionPdeParams& p) noexcept {
  OptionPdeReport rep{};
  klimax::feynman_kac_black_scholes::BlackScholesParams bp{};
  bp.spot_S = p.spot_S;
  bp.strike_K = p.strike_K;
  bp.rate_r = p.rate_r;
  bp.vol_sigma = p.vol_sigma;
  bp.maturity_T = p.maturity_T;

  rep.bs = klimax::feynman_kac_black_scholes::analyze_black_scholes(bp);
  rep.intrinsic_call = std::max(0.0, rep.bs.spot_S - rep.bs.strike_K);
  rep.time_value_call = rep.bs.call_price - rep.intrinsic_call;
  rep.hedge_ratio_delta = rep.bs.delta_call;
  rep.bs_pde_certified = rep.bs.certified;
  return rep;
}

}  // namespace economics::black_scholes_greeks_pde
