#pragma once

// urban::active_inference_city — Urban Neighborhood Markov-Blanket Active
// Inference on Amari Information Manifolds (Fisher-Rao Adaptation & Epistemic
// Civic Sensing) Coupled with DARE Optimal Multi-District Congestion & Urban
// Heat-Island Stabilization Control.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "klimax/stochastic_control.hpp"
#include "phainein/information_geometry.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace urban::active_inference_city {

struct AdaptiveUrbanControlReport {
    double belief_fisher_rao_shift{0.0};
    double vfe_reduction{0.0};
    double vfe_identity_residual{0.0};
    double smart_sensor_info_gain{0.0};
    double smart_sensor_G{0.0};
    double blind_policy_G{0.0};
    double lqr_closed_loop_contract{0.0};
    double lqr_bellman_value{0.0};
    double lqr_bellman_gap{0.0};
    double final_congestion_norm{0.0};
    bool adaptive_city_stabilized{false};
};

// Couple active-inference urban sensing (Fisher-Rao belief update + EFE sensor
// selection) with infinite-horizon DARE optimal control stabilizing an unstable
// coupled district congestion & urban thermal-load state.
inline AdaptiveUrbanControlReport simulate_active_inference_city(
    double sensor_precision = 0.90,
    double urban_heat_growth = 1.04,
    double control_cost_R = 0.40) {

    using namespace phainein::information_geometry;
    using namespace klimax::stochastic_control;

    // 1. Active-inference neighborhood Markov blanket belief update
    const std::vector<double> prior = {0.55, 0.30, 0.15};
    const std::vector<double> lik = {0.20, 0.50, 0.85};
    const auto v0 = evaluate_variational_free_energy(prior, prior, lik);
    const auto v1 = evaluate_variational_free_energy(v0.exact_posterior, prior, lik);
    const double fr = fisher_rao_distance(prior, v0.exact_posterior);

    const double p_hi = std::clamp(sensor_precision, 0.55, 0.99);
    const double p_lo = 1.0 - p_hi;
    const auto efe_smart = evaluate_expected_free_energy({0.5, 0.5}, {{p_hi, p_lo}, {p_lo, p_hi}}, {0.5, 0.5});
    const auto efe_blind = evaluate_expected_free_energy({0.5, 0.5}, {{0.5, 0.5}, {0.5, 0.5}}, {0.5, 0.5});

    // 2. DARE optimal stabilization of 2D coupled urban congestion & heat island anomaly
    const Mat A = {{0.95, 0.15}, {0.05, urban_heat_growth}};
    const Mat B = {{0.25, 0.0}, {0.0, 0.25}};
    const Mat Q = {{1.5, 0.0}, {0.0, 2.0}};
    const Mat R = {{std::max(0.05, control_cost_R), 0.0}, {0.0, std::max(0.05, control_cost_R)}};

    const auto dare = solve_dare(A, B, Q, R, 500, 1e-12);
    const auto sim = simulate_lqr_closed_loop(A, B, Q, R, dare, {1.2, 0.9}, 140);

    return {
        fr,
        v0.variational_free_energy - v1.variational_free_energy,
        v0.vfe_identity_residual,
        efe_smart.epistemic_info_gain,
        efe_smart.expected_free_energy,
        efe_blind.expected_free_energy,
        dare.closed_loop_contract,
        sim.bellman_exact_value,
        sim.bellman_gap,
        sim.final_state_norm,
        dare.converged && (dare.closed_loop_contract < 0.98) && (sim.final_state_norm < 1e-4) &&
        (efe_smart.expected_free_energy < efe_blind.expected_free_energy)
    };
}

} // namespace urban::active_inference_city
