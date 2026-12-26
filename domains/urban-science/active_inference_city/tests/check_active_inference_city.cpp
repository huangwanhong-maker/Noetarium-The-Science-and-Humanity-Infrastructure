#include "urban/active_inference_city/adaptive_city_lqr.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace urban::active_inference_city;

    const auto rep = simulate_active_inference_city(0.90, 1.04, 0.40);
    if (!rep.adaptive_city_stabilized || rep.vfe_identity_residual > 1e-12 ||
        rep.vfe_reduction <= 0.0 || rep.lqr_bellman_gap > 1e-8) {
        std::cerr << "Active inference urban control check failed: gap=" << rep.lqr_bellman_gap << "\n";
        return 1;
    }

    std::cout << "check_urban_active_inference_city PASSED (FR=" << rep.belief_fisher_rao_shift
              << ", VFE drop=" << rep.vfe_reduction << ", LQR Bellman gap=" << rep.lqr_bellman_gap << ")\n";
    return 0;
}
