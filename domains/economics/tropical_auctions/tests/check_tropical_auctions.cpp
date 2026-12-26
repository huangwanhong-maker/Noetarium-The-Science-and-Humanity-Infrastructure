#include "economics/tropical_auctions/product_mix_tropical.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace economics::tropical_auctions;
    using namespace ploke::tropical_geometry;

    // 1. Baldwin-Klemperer 2-good product-mix auction
    const TropicalBidder b0{{{{0, 0}, 0.0}, {{1, 0}, 10.0}, {{0, 1}, 6.0}, {{1, 1}, 12.0}}};
    const TropicalBidder b1{{{{0, 0}, 0.0}, {{1, 0}, 7.0},  {{0, 1}, 9.0}, {{1, 1}, 11.0}}};
    const auto pm = audit_product_mix_auction({b0, b1}, {1, 1});
    if (!pm.substitutes_unimodular || !pm.non_unimodular_detected ||
        !pm.market_cleared || std::abs(pm.walrasian_welfare - 19.0) > 1e-6) {
        std::cerr << "Product-mix tropical auction failed: cleared=" << pm.market_cleared
                  << " welfare=" << pm.walrasian_welfare << "\n";
        return 1;
    }

    // 2. EWL Quantum-Entangled R&D / Green-Tech Public-Goods Cooperation
    const auto ewl = audit_market_cooperation_ewl(3.0, 5.0, 0.0, 1.0);
    if (!ewl.dilemma_resolved || std::abs(ewl.pareto_efficiency_gain - 2.0) > 1e-12 ||
        ewl.quantum_nash_regret > 1e-9 || ewl.unitarity_drift > 1e-12) {
        std::cerr << "EWL market cooperation failed: gain=" << ewl.pareto_efficiency_gain
                  << " regret=" << ewl.quantum_nash_regret << "\n";
        return 1;
    }

    std::cout << "check_economics_tropical_auctions PASSED (Walrasian welfare=19, EWL Pareto gain=+2.0)\n";
    return 0;
}
