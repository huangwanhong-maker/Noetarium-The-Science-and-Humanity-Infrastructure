#pragma once

#include <hermeneia/rubinstein_alternating_bargaining.hpp>

namespace economics::rubinstein_subgame_bargaining {

struct WageBargainingParams {
  double match_surplus_S{10.0};
  double firm_discount_d1{0.8};
  double worker_discount_d2{0.6};
};

struct WageBargainingReport {
  hermeneia::rubinstein_alternating_bargaining::RubinsteinResult barg;
  double firm_share_frac{0.0};
  double worker_share_frac{0.0};
  double nash_limit_frac{0.0};
  double patience_premium_ratio{0.0}; // spe_x1 / spe_x2
  bool bargaining_certified{false};
};

inline WageBargainingReport analyze_wage_bargaining(const WageBargainingParams& p) {
  WageBargainingReport rep{};
  hermeneia::rubinstein_alternating_bargaining::RubinsteinParams rp{};
  rp.surplus_S = p.match_surplus_S;
  rp.delta1 = p.firm_discount_d1;
  rp.delta2 = p.worker_discount_d2;

  rep.barg = hermeneia::rubinstein_alternating_bargaining::analyze_rubinstein_bargaining(rp);
  rep.firm_share_frac = rep.barg.spe_x1 / rep.barg.surplus_S;
  rep.worker_share_frac = rep.barg.spe_x2 / rep.barg.surplus_S;
  rep.nash_limit_frac = rep.barg.brw_nash_x1 / rep.barg.surplus_S;
  rep.patience_premium_ratio = rep.barg.spe_x1 / std::max(1e-12, rep.barg.spe_x2);
  rep.bargaining_certified = rep.barg.certified;
  return rep;
}

} // namespace economics::rubinstein_subgame_bargaining
