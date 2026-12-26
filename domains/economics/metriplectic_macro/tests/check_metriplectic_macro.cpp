#include "economics/metriplectic_macro/generic_macro_phs.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace economics::metriplectic_macro;

    // 1. GENERIC Macro-Thermal Business Cycle + Open Port-Hamiltonian Fiscal-Monetary Passivity
    const auto mac = simulate_generic_macro_phs(0.45, 0.80, 1.50, 180);
    if (!mac.degeneracy_exact || mac.max_energy_drift > 1e-11 || !mac.entropy_monotone ||
        !mac.phs_passive || mac.phs_power_balance_residual > 1e-11) {
        std::cerr << "GENERIC macro / PHS verification failed: drift=" << mac.max_energy_drift
                  << " phs_res=" << mac.phs_power_balance_residual << "\n";
        return 1;
    }

    // 2. Financial Correlation Persistent Homology & Persistent Hodge Laplacian Crash Hallmark
    const auto crash = diagnose_correlation_persistence_crash(1.0, 0.45);
    if (!crash.crash_synchronization_detected ||
        std::abs(crash.calm_total_h1_persistence - (std::sqrt(2.0) - 1.0)) > 1e-11 ||
        crash.panic_persistent_fiedler <= 0.5) {
        std::cerr << "Financial persistence crash diagnostic failed: calm_h1=" << crash.calm_total_h1_persistence
                  << " panic_h1=" << crash.panic_total_h1_persistence << "\n";
        return 1;
    }

    std::cout << "check_economics_metriplectic_macro PASSED (GENERIC drift=" << mac.max_energy_drift
              << ", PHS res=" << mac.phs_power_balance_residual
              << ", panic H1 collapse detected)\n";
    return 0;
}
