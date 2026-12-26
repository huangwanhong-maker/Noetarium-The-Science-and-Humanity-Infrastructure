#include "phainein/keldysh_gft.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace phainein::keldysh_gft;

    // 1. Keldysh contour equilibrium (T_hot == T_cold): exact FDT holds (violation == 0) & heat current == 0
    KeldyshTwoBathParams eq_p;
    eq_p.omega0 = 2.0;
    eq_p.gamma_hot = 0.25;
    eq_p.gamma_cold = 0.25;
    eq_p.temp_hot = 1.5;
    eq_p.temp_cold = 1.5;

    const auto eq_audit = audit_keldysh_mode(eq_p, 40.0, 4000);
    if (!eq_audit.in_equilibrium || eq_audit.max_fdt_violation > 1e-12) {
        std::cerr << "Keldysh equilibrium FDT violated: " << eq_audit.max_fdt_violation << "\n";
        return 1;
    }
    if (std::abs(eq_audit.heat_current_hot_to_cold) > 1e-12) {
        std::cerr << "Equilibrium heat current nonzero: " << eq_audit.heat_current_hot_to_cold << "\n";
        return 1;
    }
    if (std::abs(eq_audit.spectral_sum_rule - 1.0) > 0.02) {
        std::cerr << "Spectral sum rule deviated from 1.0: " << eq_audit.spectral_sum_rule << "\n";
        return 1;
    }

    // 2. Non-equilibrium two-bath Keldysh (T_hot > T_cold): strictly positive FDT violation,
    //    positive heat current from hot to cold, and positive entropy production rate!
    KeldyshTwoBathParams neq_p = eq_p;
    neq_p.temp_hot = 4.0;
    neq_p.temp_cold = 0.6;
    const auto neq_audit = audit_keldysh_mode(neq_p, 40.0, 4000);
    if (neq_audit.in_equilibrium || neq_audit.mean_fdt_violation <= 0.01) {
        std::cerr << "Non-equilibrium FDT violation failed to trigger: " << neq_audit.mean_fdt_violation << "\n";
        return 1;
    }
    if (neq_audit.heat_current_hot_to_cold <= 0.0 || neq_audit.entropy_production_rate <= 0.0) {
        std::cerr << "Second-law heat current / EP sign failed: J=" << neq_audit.heat_current_hot_to_cold
                  << " EP=" << neq_audit.entropy_production_rate << "\n";
        return 1;
    }

    // 3. Exact 2x2 Uhlmann-Jozsa fidelity & Bures metric axioms + triangle inequality
    const auto rho_up = DensityMatrix2x2::from_bloch(0.0, 0.0, 1.0);   // |0><0|
    const auto rho_dn = DensityMatrix2x2::from_bloch(0.0, 0.0, -1.0);  // |1><1|
    const auto rho_max = DensityMatrix2x2::from_bloch(0.0, 0.0, 0.0);  // I/2
    const auto rho_mix = DensityMatrix2x2::from_bloch(0.4, 0.3, 0.5);

    if (std::abs(uhlmann_fidelity_2x2(rho_mix, rho_mix) - 1.0) > 1e-12) {
        std::cerr << "Uhlmann self-fidelity != 1\n";
        return 1;
    }
    if (std::abs(uhlmann_fidelity_2x2(rho_up, rho_dn) - 0.0) > 1e-12) {
        std::cerr << "Orthogonal pure-state fidelity != 0\n";
        return 1;
    }
    // Exact analytical fidelity F(|0><0|, I/2) = 0.5
    if (std::abs(uhlmann_fidelity_2x2(rho_up, rho_max) - 0.5) > 1e-12) {
        std::cerr << "F(|0>, I/2) mismatch\n";
        return 1;
    }
    // Bures triangle inequality: d_B(up, dn) <= d_B(up, mix) + d_B(mix, dn)
    const double d_ud = bures_distance_2x2(rho_up, rho_dn);
    const double d_um = bures_distance_2x2(rho_up, rho_mix);
    const double d_md = bures_distance_2x2(rho_mix, rho_dn);
    if (d_ud > d_um + d_md + 1e-12 || std::abs(d_ud - std::sqrt(2.0)) > 1e-12) {
        std::cerr << "Bures metric triangle inequality or orthogonal distance failed\n";
        return 1;
    }

    // 4. Coupled plural attracting basins & dead-attractor escape
    const std::vector<AttractorWell> wells = {
        {-2.0, 2.2, 0.55, true},   // deep dead attractor fixation trap
        { 0.5, 1.5, 0.65, false},  // plural justice basin A
        { 2.5, 1.6, 0.65, false}   // plural justice basin B
    };
    const std::vector<double> trapped_ensemble = {-2.2, -2.1, -2.0, -1.9, -1.8, -1.7};
    const auto rep_trapped = analyze_plural_basins(wells, trapped_ensemble, 0.0);
    const auto rep_escaped = analyze_plural_basins(wells, trapped_ensemble, 2.8);

    if (rep_trapped.dead_escape_barrier <= 0.5 || rep_trapped.escaped_dead_attractor) {
        std::cerr << "Dead attractor failed to trap zero-impulse ensemble\n";
        return 1;
    }
    if (!rep_escaped.escaped_dead_attractor) {
        std::cerr << "Exploration impulse failed to escape dead attractor\n";
        return 1;
    }

    std::cout << "check_phainein_keldysh_gft PASSED (Keldysh FDT exact, Uhlmann/Bures exact, basin escape)\n";
    return 0;
}
