#pragma once

#include <hermeneia/shapley_airport_cost_game.hpp>

namespace urban::airport_runway_cost_sharing {

struct RunwaySharingParams {
  double commuter_cost{12.0};
  double regional_cost{24.0};
  double narrowbody_cost{36.0};
  double widebody_cost{60.0};
};

struct RunwaySharingReport {
  hermeneia::shapley_airport_cost_game::AirportCostResult game;
  double total_runway_budget{0.0};
  double widebody_fair_charge{0.0};
  double commuter_fair_charge{0.0};
  bool runway_sharing_certified{false};
};

inline RunwaySharingReport analyze_runway_sharing(const RunwaySharingParams& p) {
  RunwaySharingReport rep{};
  hermeneia::shapley_airport_cost_game::AirportCostParams ap{};
  ap.c0 = p.commuter_cost;
  ap.c1 = p.regional_cost;
  ap.c2 = p.narrowbody_cost;
  ap.c3 = p.widebody_cost;

  rep.game = hermeneia::shapley_airport_cost_game::analyze_airport_game(ap);
  rep.total_runway_budget = rep.game.total_cost_c3;
  rep.widebody_fair_charge = rep.game.shapley_phi[3];
  rep.commuter_fair_charge = rep.game.shapley_phi[0];
  rep.runway_sharing_certified = rep.game.certified;
  return rep;
}

} // namespace urban::airport_runway_cost_sharing
