#pragma once

// economics::metriplectic_macro — GENERIC Reversible-Irreversible Macro-Thermal
// Business Cycles (Exact Degeneracy & Gonzalez Energy Conservation), Open
// Port-Hamiltonian Fiscal-Monetary Passivity, and Financial Correlation
// Persistent Homology / Persistent Hodge Laplacian Crash Hallmarks.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "klimax/metriplectic_phs.hpp"
#include "ploke/persistent_hodge.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace economics::metriplectic_macro {

struct GenericMacroReport {
    bool degeneracy_exact{false};
    double max_energy_drift{0.0};
    double total_entropy_produced{0.0};
    bool entropy_monotone{false};
    double phs_power_balance_residual{0.0};
    double phs_supplied_work{0.0};
    double phs_dissipated_energy{0.0};
    bool phs_passive{false};
    std::vector<double> capital_curve;
    std::vector<double> entropy_curve;
};

// Simulate coupled reversible capital-investment oscillation + irreversible thermodynamic
// dissipation (GENERIC) alongside an open Port-Hamiltonian fiscal-monetary network.
inline GenericMacroReport simulate_generic_macro_phs(
    double depreciation_gamma = 0.45,
    double fiscal_stimulus_amp = 0.80,
    double capital_stiffness = 1.50,
    std::size_t steps = 180) {

    using namespace klimax::metriplectic_phs;

    GenericOscillatorParams par;
    par.stiffness_k = capital_stiffness;
    par.mass_m = 1.0;
    par.base_temp_T0 = 1.0;
    par.heat_cap_c = 0.25;
    par.friction_gamma = depreciation_gamma;

    const auto gen = simulate_generic_thermo_oscillator(par, 1.4, 0.8, 0.2, 0.04, steps);

    // 2-state Port-Hamiltonian fiscal-monetary core: x = (capital_deviation, liquidity_flow)
    PortHamiltonianSystem phs;
    phs.J = {{0.0, 1.0}, {-1.0, 0.0}};
    phs.R = {{0.0, 0.0}, {0.0, depreciation_gamma}};
    phs.Q = {{capital_stiffness, 0.0}, {0.0, 1.0}};
    phs.B = {{0.0}, {1.0}};

    std::vector<Vec> u_sched(steps);
    for (std::size_t t = 0; t < steps; ++t) {
        u_sched[t] = {fiscal_stimulus_amp * std::sin(0.12 * static_cast<double>(t))};
    }
    const auto prep = simulate_port_hamiltonian(phs, {0.5, 0.0}, u_sched, 0.05);

    GenericMacroReport rep;
    rep.degeneracy_exact = gen.initial_audit.valid_generic;
    rep.max_energy_drift = gen.max_energy_drift;
    rep.total_entropy_produced = gen.total_entropy_produced;
    rep.entropy_monotone = gen.entropy_monotone;
    rep.phs_power_balance_residual = prep.power_balance_residual;
    rep.phs_supplied_work = prep.supplied_work;
    rep.phs_dissipated_energy = prep.dissipated_energy;
    rep.phs_passive = prep.passive;
    rep.capital_curve = gen.q_curve;
    rep.entropy_curve = gen.s_curve;
    return rep;
}

struct FinancialPersistenceCrashReport {
    double calm_total_h1_persistence{0.0};
    double panic_total_h1_persistence{0.0};
    double calm_h0_persistence{0.0};
    double panic_h0_persistence{0.0};
    std::size_t calm_persistent_betti1{0};
    std::size_t panic_persistent_betti1{0};
    double panic_persistent_fiedler{0.0};
    bool crash_synchronization_detected{false};
};

// Compare calm diversified 4-sector asset correlation geometry (unit square in ultrametric
// Mantegna correlation distance d = sqrt(2*(1-rho))) against synchronized panic compression.
inline FinancialPersistenceCrashReport diagnose_correlation_persistence_crash(
    double calm_edge_dist = 1.0,
    double panic_compression = 0.45) {

    using namespace ploke::persistent_hodge;
    const double rt2 = std::sqrt(2.0);
    const std::vector<std::vector<double>> d_calm = {
        {0.0, calm_edge_dist, calm_edge_dist * rt2, calm_edge_dist},
        {calm_edge_dist, 0.0, calm_edge_dist, calm_edge_dist * rt2},
        {calm_edge_dist * rt2, calm_edge_dist, 0.0, calm_edge_dist},
        {calm_edge_dist, calm_edge_dist * rt2, calm_edge_dist, 0.0}
    };
    auto d_panic = d_calm;
    for (auto& row : d_panic) {
        for (double& x : row) x *= panic_compression;
    }

    const auto ph_calm = compute_vr_persistence(d_calm);
    const auto ph_panic = compute_vr_persistence(d_panic);
    const auto hodge_calm = persistent_hodge_laplacian_1(d_calm, calm_edge_dist, calm_edge_dist * 1.2);
    const auto hodge_panic = persistent_hodge_laplacian_1(d_panic, calm_edge_dist, calm_edge_dist * 1.2);

    FinancialPersistenceCrashReport rep;
    rep.calm_total_h1_persistence = ph_calm.total_h1_persistence;
    rep.panic_total_h1_persistence = ph_panic.total_h1_persistence;
    rep.calm_h0_persistence = ph_calm.total_h0_persistence;
    rep.panic_h0_persistence = ph_panic.total_h0_persistence;
    rep.calm_persistent_betti1 = hodge_calm.persistent_betti_1;
    rep.panic_persistent_betti1 = hodge_panic.persistent_betti_1;
    rep.panic_persistent_fiedler = hodge_panic.persistent_fiedler_1;
    rep.crash_synchronization_detected =
        (rep.panic_total_h1_persistence < rep.calm_total_h1_persistence) &&
        (rep.calm_persistent_betti1 == 1) && (rep.panic_persistent_betti1 == 0);
    return rep;
}

} // namespace economics::metriplectic_macro
