#pragma once

#include <ploke/voronoi_power_laguerre.hpp>

namespace urban::laguerre_service_catchment {

struct ServiceCatchmentParams {
  double west_hub_quota{5.0};
  double east_hub_quota{3.0};
};

struct ServiceCatchmentReport {
  ploke::voronoi_power_laguerre::LaguerreResult laguerre;
  double central_hub_quota{0.0};
  double total_commute_cost{0.0};
  double capacity_rebalance_cost{0.0};
  bool catchment_certified{false};
};

inline ServiceCatchmentReport analyze_service_catchment(const ServiceCatchmentParams& p) {
  ServiceCatchmentReport rep{};
  ploke::voronoi_power_laguerre::LaguerreParams lp{};
  lp.quota_q0 = p.west_hub_quota;
  lp.quota_q2 = p.east_hub_quota;

  rep.laguerre = ploke::voronoi_power_laguerre::analyze_laguerre_diagram(lp);
  rep.central_hub_quota = rep.laguerre.target_q[1];
  rep.total_commute_cost = rep.laguerre.total_transport_cost;
  rep.capacity_rebalance_cost = rep.laguerre.capacity_cost_excess;
  rep.catchment_certified = rep.laguerre.certified;
  return rep;
}

} // namespace urban::laguerre_service_catchment
