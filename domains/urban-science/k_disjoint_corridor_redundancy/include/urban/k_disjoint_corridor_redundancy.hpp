#pragma once

#include <algorithm>
#include <array>

#include "ploke/menger_connectivity_paths.hpp"

namespace urban {

struct CorridorRedundancyInput {
    int trunks = 4;
    int cross_ties = 2;
    int staggered_faults = 2;
    double capacity_per_corridor_kph = 12.0;
};

struct CorridorRedundancyResult {
    int trunks = 4;
    int cross_ties = 2;
    int staggered_faults = 2;
    int surviving_corridors = 0;
    int min_cut_bottleneck = 0;
    int menger_duality_gap = 0;
    int baseline_no_tie_corridors = 0;
    int rerouting_gain_corridors = 0;
    double surviving_throughput_kph = 0.0;
    double baseline_throughput_kph = 0.0;
    double resilience_ratio = 0.0;
    bool whitney_bound_holds = false;
    bool n_minus_1_secure = false;
    bool n_minus_2_secure = false;
    std::array<int, 4> degradation_no_ties{};
    std::array<int, 4> degradation_with_ties{};
};

[[nodiscard]] inline CorridorRedundancyResult evaluate_corridor_redundancy(
    const CorridorRedundancyInput& in) noexcept {
    const double cap = std::max(0.1, in.capacity_per_corridor_kph);
    const auto m = ploke::evaluate_menger_redundancy(
        in.trunks, in.cross_ties, in.staggered_faults);

    CorridorRedundancyResult out{};
    out.trunks = m.trunks;
    out.cross_ties = m.cross_ties;
    out.staggered_faults = m.staggered_faults;
    out.surviving_corridors = m.active.max_disjoint_paths;
    out.min_cut_bottleneck = m.active.min_edge_cut;
    out.menger_duality_gap = m.active.menger_duality_gap;
    out.baseline_no_tie_corridors = m.baseline_no_ties.max_disjoint_paths;
    out.rerouting_gain_corridors = m.rerouting_gain;
    out.surviving_throughput_kph = static_cast<double>(out.surviving_corridors) * cap;
    out.baseline_throughput_kph = static_cast<double>(out.baseline_no_tie_corridors) * cap;
    out.resilience_ratio =
        static_cast<double>(out.surviving_corridors) / static_cast<double>(out.trunks);
    out.whitney_bound_holds = m.active.whitney_bound_holds;
    out.n_minus_1_secure = m.active.survives_single_cut;
    out.n_minus_2_secure = m.active.survives_double_cut;
    out.degradation_no_ties = m.lambda_curve_no_ties;
    out.degradation_with_ties = m.lambda_curve_with_ties;
    return out;
}

}  // namespace urban
