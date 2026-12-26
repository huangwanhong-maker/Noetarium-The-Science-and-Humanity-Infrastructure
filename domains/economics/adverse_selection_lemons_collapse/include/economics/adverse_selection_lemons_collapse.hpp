#pragma once

#include <hermeneia/akerlof_lemons_unraveling.hpp>

namespace economics::adverse_selection_lemons_collapse {

struct LemonsMarketParams {
  double buyer_valuation_alpha{1.5};
  double minimum_quality_floor{0.2};
};

struct LemonsMarketReport {
  hermeneia::akerlof_lemons_unraveling::LemonsResult lemons;
  double market_volume_pct{0.0};
  double welfare_retained_pct{0.0};
  double deadweight_loss{0.0};
  bool lemons_certified{false};
};

inline LemonsMarketReport analyze_lemons_collapse(const LemonsMarketParams& p) {
  LemonsMarketReport rep{};
  hermeneia::akerlof_lemons_unraveling::LemonsParams lp{};
  lp.buyer_mult_alpha = p.buyer_valuation_alpha;
  lp.quality_floor_q0 = p.minimum_quality_floor;

  rep.lemons = hermeneia::akerlof_lemons_unraveling::analyze_lemons_market(lp);
  rep.market_volume_pct = 100.0 * rep.lemons.traded_fraction;
  rep.welfare_retained_pct = 100.0 * rep.lemons.welfare_efficiency;
  rep.deadweight_loss = rep.lemons.adverse_sel_dwl;
  rep.lemons_certified = rep.lemons.certified;
  return rep;
}

} // namespace economics::adverse_selection_lemons_collapse
