#include "urban/persistent_urban_causal/resilience_causal.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace urban::persistent_urban_causal;

    // 1. Persistent Homology & Persistent 1-Hodge Laplacian Urban Resilience
    const auto res = diagnose_urban_persistent_resilience(1.0, 1.85);
    if (!res.persistent_spectral_match || res.intact_betti1_open != 1 || res.intact_betti1_filled != 0 ||
        std::abs(res.intact_h1_persistence - (std::sqrt(2.0) - 1.0)) > 1e-11 ||
        res.damaged_h1_persistence >= res.intact_h1_persistence) {
        std::cerr << "Urban persistent resilience failed: intact=" << res.intact_h1_persistence
                  << " dmg=" << res.damaged_h1_persistence << "\n";
        return 1;
    }

    // 2. Urban Policy Pearl do-Calculus Simpson's Reversal + Traffic Transfer Entropy
    const auto cau = audit_urban_policy_causality(0.10, 0.80, 0.20);
    if (!cau.simpsons_reversal_detected ||
        std::abs(cau.pearl_do_ace - 0.10) > 1e-12 ||
        std::abs(cau.naive_observational_diff - (-0.14)) > 1e-12 ||
        !cau.causal_direction_identified) {
        std::cerr << "Urban Pearl causal audit failed: obs=" << cau.naive_observational_diff
                  << " ace=" << cau.pearl_do_ace << "\n";
        return 1;
    }

    std::cout << "check_urban_persistent_urban_causal PASSED (H1 intact=sqrt(2)-1 > dmg, Pearl ACE=+0.10 vs obs=-0.14)\n";
    return 0;
}
