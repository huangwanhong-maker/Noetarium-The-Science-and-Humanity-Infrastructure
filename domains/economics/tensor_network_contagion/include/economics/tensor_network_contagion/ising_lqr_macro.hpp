#pragma once

// economics::tensor_network_contagion — Exact 1D Tensor-Network Transfer-Matrix
// Systemic Credit-Contagion Ising Chain, MPS Entanglement Area-Law Bounds,
// and Discrete Algebraic Riccati (DARE) Optimal Macro-Prudential Stabilization.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "klimax/stochastic_control.hpp"
#include "ploke/tensor_networks.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace economics::tensor_network_contagion {

struct CreditContagionTensorReport {
    double partition_function_Z{0.0};
    double free_energy_per_bank{0.0};
    double correlation_length_xi{0.0};
    double default_magnetization{0.0};
    double product_mps_entropy{0.0};
    double ghz_mps_entropy{0.0};
    bool area_law_verified{false};
};

// Analyze a 1D chain of L interconnected banks with interbank default coupling J,
// inverse macro-stress temperature beta, and external liquidity field h via exact
// transfer-matrix contraction alongside MPS area-law entanglement diagnostics.
inline CreditContagionTensorReport analyze_credit_contagion_chain(
    double beta_stress = 1.0,
    double interbank_coupling_J = 0.85,
    double macro_field_h = 0.25,
    std::size_t n_banks = 12) {

    using namespace ploke::tensor_networks;

    const auto ising = solve_1d_ising_transfer_matrix(beta_stress, interbank_coupling_J, macro_field_h, n_banks);
    const auto prod = audit_mps_entanglement(make_product_mps(6, 0.3), 3);
    const auto ghz = audit_mps_entanglement(make_ghz_mps(6), 3);

    return {
        ising.partition_function_Z,
        ising.free_energy_per_site,
        ising.correlation_length_xi,
        ising.exact_magnetization,
        prod.von_neumann_entropy,
        ghz.von_neumann_entropy,
        prod.area_law_satisfied && ghz.area_law_satisfied
    };
}

struct MacroPrudentialLqrReport {
    double scalar_golden_P{0.0};
    double scalar_golden_K{0.0};
    double closed_loop_contraction{0.0};
    double bellman_exact_value{0.0};
    double realized_cost{0.0};
    double bellman_gap{0.0};
    double final_state_norm{0.0};
    bool stabilized{false};
    std::vector<double> state_norm_curve;
};

// Design infinite-horizon DARE optimal macro-prudential stabilization for an
// unstable leverage-output cycle (open-loop spectral radius > 1) alongside the
// exact golden-ratio scalar benchmark.
inline MacroPrudentialLqrReport solve_macro_prudential_lqr(
    double instability_rate = 1.05,
    double policy_penalty_R = 0.50) {

    using namespace klimax::stochastic_control;

    const auto d1 = solve_dare({{1.0}}, {{1.0}}, {{1.0}}, {{1.0}}, 300, 1e-13);

    const Mat A = {{1.0, 0.2}, {0.0, instability_rate}};
    const Mat B = {{0.02}, {0.2}};
    const Mat Q = {{2.0, 0.0}, {0.0, 1.0}};
    const Mat R = {{std::max(0.05, policy_penalty_R)}};

    const auto d2 = solve_dare(A, B, Q, R, 500, 1e-12);
    const auto sim = simulate_lqr_closed_loop(A, B, Q, R, d2, {1.5, -0.5}, 150);

    return {
        d1.P[0][0],
        d1.K[0][0],
        d2.closed_loop_contract,
        sim.bellman_exact_value,
        sim.realized_cumulative_cost,
        sim.bellman_gap,
        sim.final_state_norm,
        d2.converged && (d2.closed_loop_contract < 0.98) && (sim.final_state_norm < 1e-4),
        sim.state_norm_curve
    };
}

} // namespace economics::tensor_network_contagion
