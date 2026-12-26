#include "economics/active_inference_markets/active_inference_vcg.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace economics::active_inference_markets;

    const auto rep = evaluate_active_inference_market({0.6, 0.4}, {0.2, 0.8}, 0.92);
    if (rep.amari_duality_residual > 1e-12 || rep.pythagorean_residual > 1e-11 ||
        rep.vfe_identity_residual > 1e-12 || !(rep.vfe_exact_posterior < rep.vfe_approx) ||
        !rep.epistemic_policy_preferred) {
        std::cerr << "Active inference market verification failed\n";
        return 1;
    }

    std::cout << "check_economics_active_inference_markets PASSED (FR dist="
              << rep.fisher_rao_regime_distance << ", info gain=" << rep.epistemic_policy_info_gain << ")\n";
    return 0;
}
