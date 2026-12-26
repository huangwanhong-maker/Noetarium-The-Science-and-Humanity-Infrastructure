#include "ploke/persistent_hodge.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace ploke::persistent_hodge;

    // 1. Exact Vietoris-Rips persistence on unit square { (0,0), (1,0), (1,1), (0,1) }:
    //    Four edges at r = 1.0 form a single H_1 cycle; diagonals at r = sqrt(2) fill triangles and kill H_1!
    //    Exact H_1 barcode: single finite bar (1.0, sqrt(2)), lifetime = sqrt(2) - 1!
    const double rt2 = std::sqrt(2.0);
    const std::vector<std::vector<double>> sq = {
        {0.0, 1.0, rt2, 1.0},
        {1.0, 0.0, 1.0, rt2},
        {rt2, 1.0, 0.0, 1.0},
        {1.0, rt2, 1.0, 0.0}
    };
    const auto ph = compute_vr_persistence(sq);
    if (ph.essential_h0 != 1 || ph.essential_h1 != 0) {
        std::cerr << "Unit square essential Betti counts wrong: H0=" << ph.essential_h0
                  << " H1=" << ph.essential_h1 << "\n";
        return 1;
    }
    if (std::abs(ph.max_h1_persistence - (rt2 - 1.0)) > 1e-11 ||
        std::abs(ph.total_h1_persistence - (rt2 - 1.0)) > 1e-11) {
        std::cerr << "Unit square H_1 persistence mismatch: got " << ph.max_h1_persistence
                  << " expected " << (rt2 - 1.0) << "\n";
        return 1;
    }

    // 2. Exact Persistent 1-Hodge Laplacian Delta_1^{s, t} spectral-homology correspondence!
    //    At s = 1.0, t = 1.2 (before diagonal r = sqrt(2)): beta_1^{s,t} == 1 (1 zero eigenvalue in Delta_1^{s,t})!
    //    At s = 1.0, t = 1.5 (after diagonal fills square): beta_1^{s,t} == 0 (all eigenvalues strictly positive)!
    const auto phl_open = persistent_hodge_laplacian_1(sq, 1.0, 1.2);
    const auto phl_filled = persistent_hodge_laplacian_1(sq, 1.0, 1.5);
    if (phl_open.persistent_betti_1 != 1 || phl_open.persistent_betti_1 != ph.persistent_betti(1, 1.0, 1.2)) {
        std::cerr << "Persistent Hodge Laplacian open loop nullity mismatch: " << phl_open.persistent_betti_1 << "\n";
        return 1;
    }
    if (phl_filled.persistent_betti_1 != 0 || phl_filled.persistent_betti_1 != ph.persistent_betti(1, 1.0, 1.5)) {
        std::cerr << "Persistent Hodge Laplacian filled loop nullity mismatch: " << phl_filled.persistent_betti_1 << "\n";
        return 1;
    }
    if (phl_filled.persistent_fiedler_1 <= 0.5) {
        std::cerr << "Filled square persistent Fiedler eigenvalue too small: " << phl_filled.persistent_fiedler_1 << "\n";
        return 1;
    }

    std::cout << "check_ploke_persistent_hodge PASSED (square H1=sqrt(2)-1, Delta_1^{1,1.2} b1=1 -> Delta_1^{1,1.5} b1=0, fiedler="
              << phl_filled.persistent_fiedler_1 << ")\n";
    return 0;
}
