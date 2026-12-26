#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "urban/k_disjoint_corridor_redundancy.hpp"

int main() {
    urban::CorridorRedundancyInput in{};
    in.trunks = 4;
    in.cross_ties = 2;
    in.staggered_faults = 2;
    in.capacity_per_corridor_kph = 12.0;

    const auto r = urban::evaluate_corridor_redundancy(in);
    assert(r.surviving_corridors == 3);
    assert(r.min_cut_bottleneck == 3);
    assert(r.menger_duality_gap == 0);
    assert(r.baseline_no_tie_corridors == 2);
    assert(r.rerouting_gain_corridors == 1);
    assert(std::abs(r.surviving_throughput_kph - 36.0) < 1e-12);
    assert(std::abs(r.baseline_throughput_kph - 24.0) < 1e-12);
    assert(std::abs(r.resilience_ratio - 0.75) < 1e-12);
    assert(r.whitney_bound_holds);
    assert(r.n_minus_1_secure);
    assert(r.n_minus_2_secure);
    assert(r.degradation_with_ties[2] == 3);
    assert(r.degradation_no_ties[2] == 2);
    return 0;
}
