#pragma once

#include <ploke/discrete_morse_forman.hpp>

namespace urban::morse_terrain_watershed_flow {

struct WatershedMorseParams {
  int catchment_topology{0}; // 0 = Bounded Urban Disk D^2, 1 = Periodic Torus T^2
  double retention_depth{2.5};
  double levee_saddle_height{1.5};
};

struct WatershedMorseReport {
  ploke::discrete_morse_forman::FormanMorseResult morse;
  int active_flood_sinks{0};       // c0
  int critical_overflow_passes{0}; // c1
  double levee_breach_margin{0.0}; // cancellation persistence = max(0, d - b)
  bool watershed_morse_certified{false};
};

inline WatershedMorseReport analyze_watershed_morse(const WatershedMorseParams& p) {
  WatershedMorseReport rep{};
  ploke::discrete_morse_forman::FormanMorseParams mp{};
  mp.topology_mode = p.catchment_topology;
  mp.basin_depth_d = p.retention_depth;
  mp.saddle_wall_b = p.levee_saddle_height;

  rep.morse = ploke::discrete_morse_forman::analyze_forman_morse(mp);
  rep.active_flood_sinks = rep.morse.c0;
  rep.critical_overflow_passes = rep.morse.c1;
  rep.levee_breach_margin = rep.morse.cancellation_persistence;
  rep.watershed_morse_certified = rep.morse.certified;
  return rep;
}

} // namespace urban::morse_terrain_watershed_flow
