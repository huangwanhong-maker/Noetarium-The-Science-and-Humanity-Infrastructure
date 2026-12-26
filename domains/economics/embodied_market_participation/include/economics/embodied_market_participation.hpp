#pragma once

#include <hermeneia/embodied_participation_interfaces.hpp>

namespace economics::embodied_market_participation {

struct MarketParticipationReport {
  hermeneia::embodied_participation_interfaces::ParticipationAudit participation{};
  bool embodied_markets_certified = false;
};

inline MarketParticipationReport audit_embodied_markets(int horizon_cycles = 80,
                                                        double drift_rate = 0.08,
                                                        double coopt_lift = 0.25) {
  MarketParticipationReport rep{};
  rep.participation = hermeneia::embodied_participation_interfaces::audit_embodied_participation(
      horizon_cycles, drift_rate, coopt_lift);
  rep.embodied_markets_certified =
      (rep.participation.four_way_ablation_verified &&
       rep.participation.reward_hacking_closure_necessary &&
       rep.participation.coopt_escapes_static_optimum &&
       rep.participation.polling_savings_vs_ga > 0.0);
  return rep;
}

}  // namespace economics::embodied_market_participation
