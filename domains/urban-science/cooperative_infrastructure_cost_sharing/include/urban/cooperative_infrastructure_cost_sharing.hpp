#pragma once

// urban::cooperative_infrastructure_cost_sharing — Inter-Municipal Transit Hub
// Cooperative Cost Sharing: Shapley Value, Convex Core, Schmeidler Nucleolus & Empty Core.
// Pure header-only C++20, zero I/O.

#include "hermeneia/shapley_core_nucleolus.hpp"

namespace urban::cooperative_infrastructure_cost_sharing {

struct MunicipalCostSharingReport {
  hermeneia::shapley_core_nucleolus::CoopGame3Report game;
  double nucleolus_fairness_gain = 0.0;  // (-nucleolus_max_excess) - (-shapley_max_excess) >= 0
  bool municipal_sharing_certified = false;
};

[[nodiscard]] inline MunicipalCostSharingReport audit_municipal_cost_sharing(
    double hub_synergy = 12.0) {
  MunicipalCostSharingReport rep;
  rep.game = hermeneia::shapley_core_nucleolus::audit_cooperative_cost_sharing(hub_synergy);
  rep.nucleolus_fairness_gain = rep.game.shapley_max_excess - rep.game.nucleolus_max_excess;
  rep.municipal_sharing_certified = rep.game.cooperative_duality_certified;
  return rep;
}

}  // namespace urban::cooperative_infrastructure_cost_sharing
