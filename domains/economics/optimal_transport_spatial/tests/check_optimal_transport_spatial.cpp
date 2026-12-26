#include "economics/optimal_transport_spatial/spatial_ot_games.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace economics::optimal_transport_spatial;

    // 1. Spatial commuting Sinkhorn equilibrium & Kantorovich land-rent duality
    const std::vector<double> residents = {0.40, 0.35, 0.25}; // inner, middle, outer ring
    const std::vector<double> jobs = {0.75, 0.15, 0.10};      // strong CBD concentration
    const std::vector<std::vector<double>> cost_before = {
        {0.1, 0.5, 1.2},
        {0.6, 0.1, 0.7},
        {1.5, 0.8, 0.1}
    };
    const std::vector<std::vector<double>> cost_after = {
        {0.1, 0.4, 0.8},
        {0.4, 0.1, 0.5},
        {0.7, 0.5, 0.1} // rapid rail upgrade cuts outer-to-CBD commute from 1.5 -> 0.7
    };

    const auto cmp = evaluate_transit_upgrade(residents, jobs, cost_before, cost_after, 0.04);
    if (!cmp.baseline.converged || !cmp.upgraded.converged) {
        std::cerr << "Spatial commuting OT failed to converge\n";
        return 1;
    }
    if (cmp.baseline.duality_gap > 1e-7 || cmp.baseline.max_marginal_error > 1e-8) {
        std::cerr << "Kantorovich duality or marginal clearing violated\n";
        return 1;
    }
    // Inner ring (prime CBD access) must command strictly higher Kantorovich rent than outer ring
    if (!(cmp.baseline.residential_rents[0] > cmp.baseline.residential_rents[2])) {
        std::cerr << "Monocentric rent gradient violated: r0=" << cmp.baseline.residential_rents[0]
                  << " r2=" << cmp.baseline.residential_rents[2] << "\n";
        return 1;
    }
    // Rapid rail upgrade must strictly reduce total commuting cost
    if (cmp.commuting_cost_reduction <= 0.05) {
        std::cerr << "Transit upgrade failed to reduce commuting cost: " << cmp.commuting_cost_reduction << "\n";
        return 1;
    }

    // 2. Compositional Open-Game supply chain: Double marginalization & metric epsilon-Nash bound
    // Exact integer solution for a=15, b=1, c=3:
    //   Vertically integrated optimum: p* = 9, Q* = 6, profit = 36.
    //   Simultaneous Nash equilibrium: w* = 7, m* = 4, p_NE = 11, Q_NE = 4, profit = 32, DM loss = 4!
    const std::vector<double> w_grid = {4.0, 5.0, 6.0, 7.0, 8.0, 9.0};
    const std::vector<double> m_grid = {1.0, 2.0, 3.0, 4.0, 5.0};
    const auto sc = solve_supply_chain_open_game(15.0, 1.0, 3.0, w_grid, m_grid, 0.2);

    if (std::abs(sc.integrated_optimal_price - 9.0) > 1e-9 ||
        std::abs(sc.integrated_total_profit - 36.0) > 1e-9) {
        std::cerr << "Integrated optimum mismatch: p=" << sc.integrated_optimal_price
                  << " prof=" << sc.integrated_total_profit << "\n";
        return 1;
    }
    if (std::abs(sc.nash_retail_price - 11.0) > 1e-9 ||
        std::abs(sc.nash_quantity - 4.0) > 1e-9 ||
        std::abs(sc.double_marginalization_loss - 4.0) > 1e-9 ||
        !sc.lipschitz_bound_verified) {
        std::cerr << "Double marginalization or Lipschitz verification failed: w="
                  << sc.nash_wholesale_price << " p=" << sc.nash_retail_price
                  << " loss=" << sc.double_marginalization_loss
                  << " lip=" << sc.lipschitz_bound_verified << "\n";
        return 1;
    }

    std::cout << "check_economics_optimal_transport_spatial PASSED (rent gradient, transit gain="
              << cmp.commuting_cost_reduction << ", DM loss=" << sc.double_marginalization_loss << ")\n";
    return 0;
}
