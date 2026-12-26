#pragma once

#include <ploke/cellular_automata_conservation.hpp>

namespace urban::nagel_schreckenberg_fundamental_diagram {

struct TrafficDiagramParams {
  int road_cells_L{60};
  int vehicle_count_N{15};
  int speed_limit_vmax{3};
};

struct TrafficDiagramReport {
  ploke::cellular_automata_conservation::TrafficCaResult ca;
  double capacity_utilization{0.0}; // J / J_max in [0, 1]
  double congestion_speed_ratio{0.0}; // mean_velocity / v_max
  bool is_congested{false};
  bool traffic_ca_certified{false};
};

inline TrafficDiagramReport analyze_traffic_diagram(const TrafficDiagramParams& p) {
  TrafficDiagramReport rep{};
  ploke::cellular_automata_conservation::TrafficCaParams cp{};
  cp.ring_length_L = p.road_cells_L;
  cp.num_vehicles_N = p.vehicle_count_N;
  cp.v_max = p.speed_limit_vmax;

  rep.ca = ploke::cellular_automata_conservation::analyze_traffic_ca(cp);
  rep.capacity_utilization = rep.ca.analytic_flux_J / rep.ca.max_capacity_J;
  rep.congestion_speed_ratio = rep.ca.mean_velocity / static_cast<double>(rep.ca.v_max);
  rep.is_congested = rep.ca.jammed_phase;
  rep.traffic_ca_certified = rep.ca.certified;
  return rep;
}

} // namespace urban::nagel_schreckenberg_fundamental_diagram
