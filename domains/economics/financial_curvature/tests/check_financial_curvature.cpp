#include "economics/financial_curvature/systemic_curvature.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace economics::financial_curvature;
    using namespace ploke::discrete_ricci;

    // 1. Barbell interbank network (two 4-bank clearing cliques connected by a single systemic bridge)
    WeightedComplex2D interbank;
    interbank.graph.n_vertices = 8;
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = i + 1; j < 4; ++j)
            interbank.graph.edges.push_back({i, j, 1.0});
    for (std::size_t i = 4; i < 8; ++i)
        for (std::size_t j = i + 1; j < 8; ++j)
            interbank.graph.edges.push_back({i, j, 1.0});
    interbank.graph.edges.push_back({3, 4, 1.0}); // fragile inter-cluster bridge

    // Add triangular clearing-house 2-faces inside clique 1: (0,1,2) -> edges 0,1,3
    interbank.faces = {{{0, 1, 3}, 1.0}};

    const auto curv = diagnose_financial_curvature(interbank, 0.0, 10);
    if (!curv.systemic_fragility_detected || curv.fragile_bridge_count == 0) {
        std::cerr << "Interbank fragile bridge not detected: min_orc=" << curv.min_ollivier_ricci << "\n";
        return 1;
    }
    if (curv.clearing_triangle_curvature_gain <= 0.0) {
        std::cerr << "Clearing triangle failed to boost 2D Forman curvature\n";
        return 1;
    }

    // 2. Soft-matter topological value vortices on a 10x10 periodic spatial economy
    const std::size_t L = 10;
    std::vector<double> phase(L * L, 0.0);
    for (std::size_t y = 0; y < L; ++y) {
        for (std::size_t x = 0; x < L; ++x) {
            phase[y * L + x] = std::atan2(static_cast<double>(y) - 4.5, static_cast<double>(x) - 2.5)
                             - std::atan2(static_cast<double>(y) - 4.5, static_cast<double>(x) - 7.5);
        }
    }
    const auto vrep = analyze_value_vortex_field(L, L, phase);
    if (!vrep.poincare_hopf_conserved || vrep.vortex_count < 1 || vrep.antivortex_count < 1) {
        std::cerr << "Value vortex Poincare-Hopf conservation failed\n";
        return 1;
    }

    // 3. Keldysh non-equilibrium market FDT diagnostic: equilibrium vs speculative bubble
    const auto m_eq = diagnose_market_keldysh_fdt(2.0, 0.3, 1.2, 0.3, 1.2);
    const auto m_bub = diagnose_market_keldysh_fdt(2.0, 0.3, 5.0, 0.3, 0.8);
    if (!m_eq.efficient_equilibrium || m_eq.regime_bures_distance > 1e-9) {
        std::cerr << "Equilibrium market failed zero-FDT / zero-Bures check\n";
        return 1;
    }
    if (m_bub.efficient_equilibrium || m_bub.speculative_heat_flux <= 0.0 ||
        m_bub.market_entropy_production <= 0.0 || m_bub.regime_bures_distance <= 0.01) {
        std::cerr << "Speculative bubble Keldysh FDT / Bures detection failed\n";
        return 1;
    }

    std::cout << "check_economics_financial_curvature PASSED (min ORC=" << curv.min_ollivier_ricci
              << ", vortices=" << vrep.vortex_count << "/" << vrep.antivortex_count
              << ", bubble FDT=" << m_bub.mean_fdt_violation << ")\n";
    return 0;
}
