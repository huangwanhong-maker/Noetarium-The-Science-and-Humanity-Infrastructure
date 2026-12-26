#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

#include "ploke/menger_connectivity_paths.hpp"

int main() {
    // 1. Default 4-trunk, 2-tie, 2-staggered-fault network
    const auto r = ploke::evaluate_menger_redundancy(4, 2, 2);
    assert(r.active.max_disjoint_paths == 3);
    assert(r.active.min_edge_cut == 3);
    assert(r.active.menger_duality_gap == 0);
    assert(r.active.whitney_bound_holds);
    assert(r.active.survives_single_cut);
    assert(r.active.survives_double_cut);

    // Without cross-ties, staggered faults remove 2 independent trunks -> only 2 survive
    assert(r.baseline_no_ties.max_disjoint_paths == 2);
    assert(r.baseline_no_ties.min_edge_cut == 2);
    assert(r.baseline_no_ties.menger_duality_gap == 0);
    assert(r.rerouting_gain == 1);

    // Exact degradation curve: no ties = [4, 3, 2, 1], with ties = [4, 3, 3, 2]
    assert(r.lambda_curve_no_ties[0] == 4);
    assert(r.lambda_curve_no_ties[1] == 3);
    assert(r.lambda_curve_no_ties[2] == 2);
    assert(r.lambda_curve_no_ties[3] == 1);
    assert(r.lambda_curve_with_ties[0] == 4);
    assert(r.lambda_curve_with_ties[1] == 3);
    assert(r.lambda_curve_with_ties[2] == 3);
    assert(r.lambda_curve_with_ties[3] == 2);

    // 2. Menger duality across all valid (trunks, ties, faults)
    for (int k = 1; k <= 4; ++k) {
        for (int t = 0; t <= 3; ++t) {
            for (int f = 0; f <= 3; ++f) {
                const auto res = ploke::evaluate_menger_redundancy(k, t, f);
                assert(res.active.menger_duality_gap == 0);
                assert(res.active.whitney_bound_holds);
                assert(res.rerouting_gain >= 0);
                assert(res.active.max_disjoint_paths <= k);
            }
        }
    }
    return 0;
}
