#include "klimax/metriplectic_phs.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace klimax::metriplectic_phs;

    // 1. Canonical 3D GENERIC thermo-mechanical oscillator:
    //    Exact degeneracy (L grad S == 0, M grad E == 0), machine-precision energy conservation
    //    via Gonzalez discrete-gradient midpoint integrator, and strictly monotone entropy production!
    GenericOscillatorParams par;
    par.stiffness_k = 1.5;
    par.mass_m = 1.0;
    par.base_temp_T0 = 1.0;
    par.heat_cap_c = 0.25;
    par.friction_gamma = 0.45;

    const auto gen = simulate_generic_thermo_oscillator(par, 1.4, 0.8, 0.2, 0.04, 250);
    if (!gen.initial_audit.valid_generic) {
        std::cerr << "GENERIC degeneracy audit failed: L_gS=" << gen.initial_audit.degeneracy_L_gradS
                  << " M_gE=" << gen.initial_audit.degeneracy_M_gradE << "\n";
        return 1;
    }
    if (gen.max_energy_drift > 1e-11 || !gen.entropy_monotone || gen.total_entropy_produced <= 0.1) {
        std::cerr << "GENERIC 1st/2nd law conservation failed: drift=" << gen.max_energy_drift
                  << " dS=" << gen.total_entropy_produced << " mono=" << gen.entropy_monotone << "\n";
        return 1;
    }

    // 2. Open Port-Hamiltonian network system: exact implicit-midpoint power balance & strict passivity
    PortHamiltonianSystem phs;
    phs.J = {{0.0, 1.0}, {-1.0, 0.0}};
    phs.R = {{0.0, 0.0}, {0.0, 0.35}};
    phs.Q = {{2.0, 0.0}, {0.0, 1.0}};
    phs.B = {{0.0}, {1.0}};

    std::vector<Vec> u_sched(120);
    for (std::size_t t = 0; t < u_sched.size(); ++t) {
        u_sched[t] = {0.8 * std::sin(0.15 * static_cast<double>(t))};
    }
    const auto rep = simulate_port_hamiltonian(phs, {0.5, 0.0}, u_sched, 0.05);
    if (!rep.passive || rep.power_balance_residual > 1e-11 || rep.dissipated_energy <= 0.0) {
        std::cerr << "Port-Hamiltonian power balance/passivity failed: res=" << rep.power_balance_residual
                  << " diss=" << rep.dissipated_energy << "\n";
        return 1;
    }

    std::cout << "check_klimax_metriplectic_phs PASSED (GENERIC drift=" << gen.max_energy_drift
              << ", dS=" << gen.total_entropy_produced
              << ", PHS power_res=" << rep.power_balance_residual << ")\n";
    return 0;
}
