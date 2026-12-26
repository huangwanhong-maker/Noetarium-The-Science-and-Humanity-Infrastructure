#include "economics/tensor_network_contagion/ising_lqr_macro.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace economics::tensor_network_contagion;

    const auto cc = analyze_credit_contagion_chain(1.0, 0.85, 0.25, 12);
    if (!cc.area_law_verified || cc.product_mps_entropy > 1e-12 ||
        std::abs(cc.ghz_mps_entropy - std::log(2.0)) > 1e-11 ||
        cc.default_magnetization <= 0.5) {
        std::cerr << "Tensor-network credit contagion check failed\n";
        return 1;
    }

    const double phi = 0.5 * (1.0 + std::sqrt(5.0));
    const auto lqr = solve_macro_prudential_lqr(1.05, 0.50);
    if (!lqr.stabilized || std::abs(lqr.scalar_golden_P - phi) > 1e-11 || lqr.bellman_gap > 1e-8) {
        std::cerr << "Macro-prudential DARE LQR check failed: gap=" << lqr.bellman_gap << "\n";
        return 1;
    }

    std::cout << "check_economics_tensor_network_contagion PASSED (GHZ=ln2, mag="
              << cc.default_magnetization << ", DARE Bellman gap=" << lqr.bellman_gap << ")\n";
    return 0;
}
