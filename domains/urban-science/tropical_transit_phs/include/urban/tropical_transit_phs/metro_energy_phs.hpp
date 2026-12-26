#pragma once

// urban::tropical_transit_phs — Max-Plus Urban Metro & Rail Timetable
// Synchronization (Exact Karp Minimum Headway, Critical Delay Circuit,
// Bottleneck Upgrade Gain) and Multi-Vector Port-Hamiltonian Urban
// Electricity-District-Heat Grid Power Balance & Passivity.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "klimax/metriplectic_phs.hpp"
#include "ploke/tropical_geometry.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace urban::tropical_transit_phs {

struct MetroTimetableReport {
    double baseline_min_headway{0.0};     // Karp tropical eigenvalue (minutes/cycle)
    double upgraded_min_headway{0.0};
    double headway_savings{0.0};
    double eigen_residual_linf{0.0};
    std::vector<double> synchronized_offsets; // exact max-plus eigenvector v (station departure offsets)
    std::vector<std::size_t> critical_stations;
};

// Analyze a 3-hub metropolitan rail transfer loop with a parallel shortcut feeder:
//   Main ring: Hub0 -> Hub1 (t01), Hub1 -> Hub2 (t12), Hub2 -> Hub0 (t20)
//   Feeder shuttle: Hub0 <-> Hub1 (t01, t10)
// Computes exact Karp minimum feasible headway and tests upgrading the critical bottleneck link t12.
inline MetroTimetableReport analyze_metro_maxplus_timetable(
    double t01 = 3.0,
    double t12 = 5.0,
    double t20 = 4.0,
    double t10_shuttle = 2.0,
    double upgrade_savings_t12 = 1.5) {

    using namespace ploke::tropical_geometry;

    auto build_mat = [&](double leg12) -> TropMatrix {
        return {
            {kTropZero, t10_shuttle, t20},
            {t01,       kTropZero,   kTropZero},
            {kTropZero, leg12,       kTropZero}
        };
    };

    const auto base = karp_tropical_eigen(build_mat(t12));
    const auto upg = karp_tropical_eigen(build_mat(std::max(0.5, t12 - upgrade_savings_t12)));

    MetroTimetableReport rep;
    rep.baseline_min_headway = base.eigenvalue;
    rep.upgraded_min_headway = upg.eigenvalue;
    rep.headway_savings = base.eigenvalue - upg.eigenvalue;
    rep.eigen_residual_linf = base.eigen_residual_linf;
    rep.synchronized_offsets = base.eigenvector;
    rep.critical_stations = base.critical_nodes;
    return rep;
}

struct UrbanMultiVectorGridReport {
    double initial_stored_energy{0.0};
    double final_stored_energy{0.0};
    double renewable_supplied_work{0.0};
    double distribution_losses{0.0};
    double power_balance_residual{0.0};
    bool grid_passive{false};
    std::vector<double> energy_curve;
};

// 3-vector urban district infrastructure Port-Hamiltonian network:
//   x = (battery_charge, electric_line_flux, thermal_district_storage)
//   Coupled lossless interconnection J + line/thermal resistive losses R + diurnal solar/heat port u(t).
inline UrbanMultiVectorGridReport simulate_urban_energy_phs(
    double line_resistance = 0.25,
    double thermal_loss = 0.15,
    double solar_drive_amp = 1.0,
    std::size_t steps = 120) {

    using namespace klimax::metriplectic_phs;

    PortHamiltonianSystem grid;
    grid.J = {
        { 0.0,  1.0,  0.0},
        {-1.0,  0.0,  0.6},
        { 0.0, -0.6,  0.0}
    };
    grid.R = {
        {0.0, 0.0, 0.0},
        {0.0, line_resistance, 0.0},
        {0.0, 0.0, thermal_loss}
    };
    grid.Q = {
        {1.5, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {0.0, 0.0, 1.2}
    };
    grid.B = {
        {1.0, 0.0},
        {0.0, 0.0},
        {0.0, 0.5}
    };

    std::vector<Vec> u_sched(steps);
    for (std::size_t t = 0; t < steps; ++t) {
        const double phase = 2.0 * 3.14159265358979323846 * static_cast<double>(t) / static_cast<double>(steps);
        u_sched[t] = {solar_drive_amp * std::max(0.0, std::sin(phase)), 0.3 * std::cos(phase)};
    }
    const auto rep = simulate_port_hamiltonian(grid, {0.6, 0.1, 0.5}, u_sched, 0.05);

    return {
        rep.initial_energy,
        rep.final_energy,
        rep.supplied_work,
        rep.dissipated_energy,
        rep.power_balance_residual,
        rep.passive,
        rep.energy_curve
    };
}

} // namespace urban::tropical_transit_phs
