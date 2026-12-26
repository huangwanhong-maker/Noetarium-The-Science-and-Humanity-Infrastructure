#include "urban/tropical_transit_phs/metro_energy_phs.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace urban::tropical_transit_phs;

    // 1. Max-Plus Metro Timetable Synchronization & Bottleneck Upgrade
    const auto metro = analyze_metro_maxplus_timetable(3.0, 5.0, 4.0, 2.0, 1.5);
    if (std::abs(metro.baseline_min_headway - 4.0) > 1e-11 ||
        std::abs(metro.upgraded_min_headway - 3.5) > 1e-11 ||
        std::abs(metro.headway_savings - 0.5) > 1e-11 ||
        metro.eigen_residual_linf > 1e-11) {
        std::cerr << "Metro max-plus headway mismatch: base=" << metro.baseline_min_headway
                  << " upg=" << metro.upgraded_min_headway << " res=" << metro.eigen_residual_linf << "\n";
        return 1;
    }

    // 2. Multi-Vector Urban District Energy-Heat Port-Hamiltonian Passivity
    const auto grid = simulate_urban_energy_phs(0.25, 0.15, 1.0, 120);
    if (!grid.grid_passive || grid.power_balance_residual > 1e-11 || grid.distribution_losses <= 0.0) {
        std::cerr << "Urban multi-vector PHS grid failed: res=" << grid.power_balance_residual << "\n";
        return 1;
    }

    std::cout << "check_urban_tropical_transit_phs PASSED (headway 4.0->3.5 min, PHS grid res="
              << grid.power_balance_residual << ")\n";
    return 0;
}
