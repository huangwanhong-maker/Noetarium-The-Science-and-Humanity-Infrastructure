// Urban Metabolic Criticality, Climate-Urban-Nature 3-Layer Multiplex Topology, and
// Cyclic Urban Spacetime Scaffolds (`urban::metabolic_criticality`).
//
// Realizes `paper-criticality-driven-urban-water-optimization`,
// `paper-climate-urban-nature-codynamical-topology`, and
// `paper-cyclic-scaffolds-urban-spacetime-design` on top of ploke::dowker_multiplex
// and klimax::horizon_entrenchment.
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <klimax/horizon_entrenchment.hpp>
#include <ploke/dowker_multiplex.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace urban::metabolic_criticality {

// ============================================================================
// 1. Self-Organized Criticality (SOC) Urban Stormwater / Water-Emergency Cascade
//    with WHO 50 L/cap/day Care-Ethics Survival Water Floor Firewall
// ============================================================================

struct UrbanWaterSOCReport {
  std::size_t total_avalanches = 0;
  std::size_t max_avalanche_size = 0;
  double total_overflow_volume = 0.0;
  double mean_avalanche_size = 0.0;
  double who_min_capita_supply_lpd = 50.0;
  bool who_survival_floor_upheld = true;
};

// Deterministic directed catchment cascade on N urban sub-basins (0 -> 1 -> ... -> N-1 -> outfall)
// with per-basin threshold capacity (gray_cap + sponge_buffer) and storm-pulse sequence.
inline UrbanWaterSOCReport simulate_urban_water_soc(std::size_t n_basins,
                                                    double gray_capacity,
                                                    double sponge_buffer,
                                                    const std::vector<double>& storm_inputs,
                                                    double municipal_supply_lpd = 75.0,
                                                    double emergency_reserve_lpd = 55.0) {
  if (n_basins < 2 || !(gray_capacity > 0.0) || sponge_buffer < 0.0 || storm_inputs.empty()) {
    throw std::invalid_argument("simulate_urban_water_soc: invalid catchment parameters");
  }
  const double threshold = gray_capacity + sponge_buffer;
  std::vector<double> load(n_basins, 0.0);
  std::size_t n_aval = 0, max_aval = 0, sum_aval = 0;
  double overflow = 0.0;

  for (std::size_t t = 0; t < storm_inputs.size(); ++t) {
    // Inject storm pulse into deterministic rotating upstream sub-basin
    const std::size_t hit = t % n_basins;
    load[hit] += storm_inputs[t];

    // Relax toppling cascade until every sub-basin is below threshold
    std::size_t aval = 0;
    bool toppled = true;
    while (toppled) {
      toppled = false;
      for (std::size_t i = 0; i < n_basins; ++i) {
        if (load[i] > threshold + 1e-12) {
          const double excess = load[i] - threshold;
          load[i] = threshold * 0.75;  // sponge infiltration + drainage release
          const double release = excess + threshold * 0.25;
          if (i + 1 < n_basins) {
            load[i + 1] += release;
          } else {
            overflow += release;
          }
          ++aval;
          toppled = true;
        }
      }
    }
    if (aval > 0) {
      ++n_aval;
      sum_aval += aval;
      max_aval = std::max(max_aval, aval);
    }
  }

  // Care-Ethics WHO 50 L/cap/day survival water floor audit under overflow stress
  const double effective_supply = std::max(emergency_reserve_lpd, municipal_supply_lpd - 0.5 * overflow);
  return UrbanWaterSOCReport{
      n_aval,
      max_aval,
      overflow,
      n_aval > 0 ? static_cast<double>(sum_aval) / static_cast<double>(n_aval) : 0.0,
      effective_supply,
      effective_supply >= 50.0 - 1e-12,
  };
}

// ============================================================================
// 2. Climate-Urban-Nature 3-Layer Co-Dynamical Multiplex (Built + Green + Blue)
// ============================================================================

struct ClimateUrbanNatureReport {
  ploke::dowker_multiplex::MultiplexTransitionReport multiplex;
  double decoupled_fiedler_at_low_dx = 0.0;
  double fused_fiedler_at_high_dx = 0.0;
  double resilience_gain_ratio = 1.0;
};

inline ClimateUrbanNatureReport audit_climate_urban_nature_multiplex(
    double canopy_link_strength = 1.0,
    double blue_refuge_strength = 1.0) {
  using ploke::dowker_multiplex::DenseMat;
  // 4 urban districts across 3 connected co-dynamical layers:
  //   Layer 1 (Built Streets):  4-cycle arterial grid (0-1-2-3-0)
  //   Layer 2 (Green Canopy):   linear greenway corridor (0-1-2-3)
  //   Layer 3 (Blue Thermal):   river-basin star refuge network (hub 0 -> 1, 2, 3)
  const DenseMat built = {
      {0, 1, 0, 1},
      {1, 0, 1, 0},
      {0, 1, 0, 1},
      {1, 0, 1, 0},
  };
  const DenseMat green = {
      {0, canopy_link_strength, 0, 0},
      {canopy_link_strength, 0, canopy_link_strength, 0},
      {0, canopy_link_strength, 0, canopy_link_strength},
      {0, 0, canopy_link_strength, 0},
  };
  const DenseMat blue = {
      {0, blue_refuge_strength, blue_refuge_strength, blue_refuge_strength},
      {blue_refuge_strength, 0, 0, 0},
      {blue_refuge_strength, 0, 0, 0},
      {blue_refuge_strength, 0, 0, 0},
  };
  const std::vector<double> dx_grid = {0.05, 0.15, 0.30, 0.50, 0.80, 1.50, 3.00};
  const auto mpx = ploke::dowker_multiplex::audit_multiplex_supra_laplacian({built, green, blue}, dx_grid);
  const double low_f = mpx.lambda2_curve.front();
  const double high_f = mpx.lambda2_curve.back();
  return ClimateUrbanNatureReport{
      mpx,
      low_f,
      high_f,
      (low_f > 1e-12) ? (high_f / low_f) : 1.0,
  };
}

// ============================================================================
// 3. Cyclic Urban Spacetime Scaffolds & Horizon-Stratified Entrenchment
// ============================================================================

struct CyclicScaffoldReport {
  double temporal_utilization_entropy_bits = 0.0;  // Shannon entropy across diurnal use slots
  double normalized_utilization = 0.0;             // H / log2(K) in [0, 1]
  bool zero_displacement_feasible = true;          // sum(slot durations + turnarounds) <= 24h
  klimax::horizon_entrenchment::EntrenchmentReport entrenchment;
};

inline CyclicScaffoldReport audit_cyclic_urban_scaffold(const std::vector<double>& slot_hours,
                                                        double turnaround_hours_per_switch = 0.5) {
  if (slot_hours.size() < 2) {
    throw std::invalid_argument("audit_cyclic_urban_scaffold: require >= 2 diurnal program slots");
  }
  double total_active = 0.0;
  for (double h : slot_hours) {
    if (!(h > 0.0)) throw std::invalid_argument("audit_cyclic_urban_scaffold: slot hours must be > 0");
    total_active += h;
  }
  const double total_used = total_active + static_cast<double>(slot_hours.size()) * turnaround_hours_per_switch;

  double H = 0.0;
  for (double h : slot_hours) {
    const double p = h / total_active;
    H -= p * std::log2(p);
  }
  const double norm_u = H / std::log2(static_cast<double>(slot_hours.size()));

  // Architectural skeleton (tau=80) -> Utility/Shade Canopy (tau=25) -> Diurnal Program Slot (tau=1)
  const auto ent = klimax::horizon_entrenchment::audit_generative_entrenchment(
      {{80.0, 1.0}, {25.0, 1.0}, {1.0, 1.0}}, {{0, 1}, {1, 2}}, 0.5, 20.0);

  return CyclicScaffoldReport{H, norm_u, total_used <= 24.0 + 1e-12, ent};
}

}  // namespace urban::metabolic_criticality
