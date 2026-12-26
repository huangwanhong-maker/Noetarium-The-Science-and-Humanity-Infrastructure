#pragma once

#include <ploke/graph_cut_maxflow_mincut.hpp>

namespace urban::urban_evacuation_maxflow_mincut {

struct EvacuationParams {
  double primary_bridge_cap{4.0};
  double north_arterial_cap{10.0};
  double south_arterial_cap{10.0};
};

struct EvacuationReport {
  ploke::graph_cut_maxflow_mincut::MaxFlowResult network;
  double max_evacuation_rate{0.0};
  double bottleneck_cut_cap{0.0};
  bool bridge_is_binding{false};
  bool evacuation_certified{false};
};

inline EvacuationReport analyze_evacuation(const EvacuationParams& p) {
  EvacuationReport rep{};
  ploke::graph_cut_maxflow_mincut::MaxFlowParams mp{};
  mp.bridge_cb = p.primary_bridge_cap;
  mp.cap_src1 = p.north_arterial_cap;
  mp.cap_src2 = p.south_arterial_cap;

  rep.network = ploke::graph_cut_maxflow_mincut::analyze_maxflow_mincut(mp);
  rep.max_evacuation_rate = rep.network.max_flow;
  rep.bottleneck_cut_cap = rep.network.min_cut_cap;
  rep.bridge_is_binding = (rep.network.bridge_shadow_price > 0.5);
  rep.evacuation_certified = rep.network.certified;
  return rep;
}

} // namespace urban::urban_evacuation_maxflow_mincut
