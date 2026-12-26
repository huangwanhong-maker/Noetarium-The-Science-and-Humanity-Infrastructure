#pragma once

// urban::spatial_mfg — Urban Mean-Field Game Congestion vs. Agglomeration
// City Formation, Maas Discrete Wasserstein-2 Land-Use Relaxation,
// Ollivier-Ricci Street Bottleneck Surgery, and Nematic Street-Orientation
// Disclination Topology (+/- 1/2 Defects with Exact Poincare-Hopf Sum = 0).
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "klimax/optimal_transport.hpp"
#include "ploke/discrete_ricci.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace urban::spatial_mfg {

struct CityFormationPhaseReport {
    std::vector<double> monocentric_density;
    std::vector<double> polycentric_density;
    double monocentric_hhi{0.0};
    double polycentric_hhi{0.0};
    double monocentric_entropy{0.0};
    double polycentric_entropy{0.0};
    double free_energy_drop{0.0};
    double w2_mass_drift{0.0};
    bool phase_separation_verified{false};
};

// Contrast agglomeration-driven monocentric city formation (gamma_agg < 0) against
// congestion-driven polycentric dispersion (gamma_cong > 0) on a multi-district corridor,
// alongside Maas discrete Wasserstein-2 relaxation of land-use free energy.
inline CityFormationPhaseReport analyze_urban_city_formation(
    const std::vector<double>& initial_pop,
    const std::vector<double>& district_cost_potential,
    const std::vector<std::vector<double>>& travel_cost,
    double gamma_agglomeration = -0.35,
    double gamma_congestion = 1.6,
    double temperature = 0.22,
    std::size_t horizon = 10) {

    using namespace klimax::optimal_transport;

    PotentialMFGConfig cfg_agg;
    cfg_agg.initial_density = initial_pop;
    cfg_agg.base_potential = district_cost_potential;
    cfg_agg.move_cost = travel_cost;
    cfg_agg.congestion_gamma = gamma_agglomeration;
    cfg_agg.temperature = temperature;
    cfg_agg.horizon = horizon;

    PotentialMFGConfig cfg_cong = cfg_agg;
    cfg_cong.congestion_gamma = gamma_congestion;

    const auto mfg_agg = solve_potential_mfg(cfg_agg);
    const auto mfg_cong = solve_potential_mfg(cfg_cong);

    // Maas W2 free-energy relaxation with congestion kernel K = gamma_cong * I
    const std::size_t n = initial_pop.size();
    std::vector<std::vector<double>> K(n, std::vector<double>(n, 0.0));
    std::vector<std::vector<double>> W(n, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        K[i][i] = gamma_congestion;
        for (std::size_t j = 0; j < n; ++j) {
            if (i != j && travel_cost[i][j] > 0.0) {
                W[i][j] = 1.0 / (0.2 + travel_cost[i][j]);
            }
        }
    }
    const auto w2_flow = discrete_wasserstein_flow(
        initial_pop, district_cost_potential, K, W, temperature, 0.015, 250);

    CityFormationPhaseReport rep;
    rep.monocentric_density = mfg_agg.terminal_density;
    rep.polycentric_density = mfg_cong.terminal_density;
    rep.monocentric_hhi = mfg_agg.terminal_herfindahl;
    rep.polycentric_hhi = mfg_cong.terminal_herfindahl;
    rep.monocentric_entropy = mfg_agg.terminal_entropy;
    rep.polycentric_entropy = mfg_cong.terminal_entropy;
    rep.free_energy_drop = w2_flow.initial_free_energy - w2_flow.final_free_energy;
    rep.w2_mass_drift = w2_flow.max_mass_drift;
    rep.phase_separation_verified =
        mfg_agg.converged && mfg_cong.converged && w2_flow.strictly_monotone &&
        (rep.monocentric_hhi > rep.polycentric_hhi) &&
        (rep.polycentric_entropy > rep.monocentric_entropy);
    return rep;
}

struct StreetCurvatureReport {
    double mean_ollivier_ricci{0.0};
    double min_ollivier_ricci{0.0};
    double max_ollivier_ricci{0.0};
    std::vector<std::size_t> bottleneck_street_edges;
    double ricci_flow_separation_ratio{1.0};
    double max_duality_gap{0.0};
};

// Diagnose urban street network congestion bottlenecks via exact Ollivier-Ricci curvature
// and discrete Ricci-flow community surgery.
inline StreetCurvatureReport diagnose_street_curvature_bottlenecks(
    const ploke::discrete_ricci::WeightedGraph& street_graph,
    std::size_t flow_iters = 12) {

    const auto orc = ploke::discrete_ricci::ollivier_ricci(street_graph, 0.0, 0.0);
    const auto flow = ploke::discrete_ricci::run_ricci_flow(street_graph, flow_iters, 0.25, 0.5, true);

    StreetCurvatureReport rep;
    rep.mean_ollivier_ricci = orc.mean_curvature;
    rep.min_ollivier_ricci = orc.min_curvature;
    rep.max_ollivier_ricci = orc.max_curvature;
    rep.bottleneck_street_edges = flow.bottleneck_edges;
    rep.max_duality_gap = orc.max_duality_gap;
    if (!flow.history.empty()) {
        rep.ricci_flow_separation_ratio = flow.history.back().weight_gap_ratio;
    }
    return rep;
}

struct UrbanOrientationDefectReport {
    std::size_t plus_half_defects{0};
    std::size_t minus_half_defects{0};
    double net_topological_charge{0.0};
    double defect_energy{0.0};
    bool poincare_hopf_exact{false};
};

// Diagnose +/- 1/2 nematic street-grid orientation disclinations (radial plazas vs T-junctions)
// on an Lx x Ly periodic urban district.
inline UrbanOrientationDefectReport diagnose_urban_orientation_defects(
    std::size_t lx,
    std::size_t ly,
    const std::vector<double>& street_director_angles) {

    const auto d = ploke::discrete_ricci::analyze_periodic_defects(lx, ly, street_director_angles, true);
    return {
        d.positive_count,
        d.negative_count,
        d.total_charge,
        d.coulomb_energy,
        d.charge_conserved
    };
}

} // namespace urban::spatial_mfg
