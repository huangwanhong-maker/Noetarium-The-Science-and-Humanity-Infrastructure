#pragma once

// economics::financial_curvature — Systemic Interbank/Trade Curvature Diagnostics
// (Ollivier-Ricci & 2-Complex Forman-Ricci + Ricci Flow Crash Bottlenecks),
// Soft-Matter Topological Defect Value Vortices, and Keldysh Non-Equilibrium
// Market Fluctuation-Dissipation Violation & Uhlmann-Bures Regime Distance.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "phainein/keldysh_gft.hpp"
#include "ploke/discrete_ricci.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace economics::financial_curvature {

struct SystemicCurvatureReport {
    double mean_ollivier_ricci{0.0};
    double min_ollivier_ricci{0.0};
    double mean_forman_graph{0.0};
    double mean_forman_2complex{0.0};
    double clearing_triangle_curvature_gain{0.0}; // 2D Forman - Graph Forman
    std::size_t fragile_bridge_count{0};
    double post_flow_weight_gap{1.0};
    bool systemic_fragility_detected{false};
};

// Diagnose systemic fragility on an interbank/trade exposure network with optional
// triangular clearing-house / mutual-guarantee 2-faces.
inline SystemicCurvatureReport diagnose_financial_curvature(
    const ploke::discrete_ricci::WeightedComplex2D& exposure_complex,
    double lazy_alpha = 0.0,
    std::size_t flow_iters = 10) {

    const auto orc = ploke::discrete_ricci::ollivier_ricci(exposure_complex.graph, lazy_alpha, 0.0);
    const auto fr_g = ploke::discrete_ricci::forman_ricci_graph(exposure_complex.graph);
    const auto fr_2 = ploke::discrete_ricci::forman_ricci_2complex(exposure_complex);
    const auto flow = ploke::discrete_ricci::run_ricci_flow(exposure_complex.graph, flow_iters, 0.25, 0.5, true);

    SystemicCurvatureReport rep;
    rep.mean_ollivier_ricci = orc.mean_curvature;
    rep.min_ollivier_ricci = orc.min_curvature;
    rep.mean_forman_graph = fr_g.mean_curvature;
    rep.mean_forman_2complex = fr_2.mean_curvature;
    rep.clearing_triangle_curvature_gain = fr_2.mean_curvature - fr_g.mean_curvature;

    for (double k : orc.edge_curvatures) {
        if (k < 0.0) ++rep.fragile_bridge_count;
    }
    if (!flow.history.empty()) {
        rep.post_flow_weight_gap = flow.history.back().weight_gap_ratio;
    }
    rep.systemic_fragility_detected = (rep.min_ollivier_ricci < -0.1);
    return rep;
}

struct ValueVortexFieldReport {
    std::size_t vortex_count{0};
    std::size_t antivortex_count{0};
    double net_topological_charge{0.0};
    double defect_interaction_energy{0.0};
    bool poincare_hopf_conserved{false};
};

// Analyze spatial price/arbitrage phase field on an Lx x Ly periodic economic lattice
// for soft-matter topological value vortices (+1) and antivortices (-1).
inline ValueVortexFieldReport analyze_value_vortex_field(
    std::size_t lx,
    std::size_t ly,
    const std::vector<double>& price_phase_field) {

    const auto d = ploke::discrete_ricci::analyze_periodic_defects(lx, ly, price_phase_field, false);
    return {
        d.positive_count,
        d.negative_count,
        d.total_charge,
        d.coulomb_energy,
        d.charge_conserved
    };
}

struct MarketKeldyshReport {
    double spectral_sum_rule{0.0};
    double mean_fdt_violation{0.0};
    double max_fdt_violation{0.0};
    double speculative_heat_flux{0.0};
    double market_entropy_production{0.0};
    double regime_uhlmann_fidelity{0.0};
    double regime_bures_distance{0.0};
    bool efficient_equilibrium{false};
};

// Diagnose non-equilibrium market departure from Fluctuation-Dissipation equilibrium
// when fast speculative liquidity temperature T_spec diverges from real-economy T_fund,
// alongside Uhlmann-Bures quantum-state distance between equilibrium and driven regimes.
inline MarketKeldyshReport diagnose_market_keldysh_fdt(
    double natural_cycle_freq,
    double gamma_speculative,
    double temp_speculative,
    double gamma_fundamental,
    double temp_fundamental) {

    using namespace phainein::keldysh_gft;

    KeldyshTwoBathParams params{
        natural_cycle_freq,
        gamma_speculative,
        temp_speculative,
        gamma_fundamental,
        temp_fundamental
    };
    const auto audit = audit_keldysh_mode(params, 35.0, 3000);

    // Encode regime density matrices on Bloch sphere: equilibrium = pure z-polar (0, 0, tanh(w/2T_ref)),
    // driven speculative regime tilts coherence in x proportional to FDT violation.
    const double gtot = std::max(gamma_speculative + gamma_fundamental, 1e-12);
    const double t_ref = (gamma_speculative * temp_speculative + gamma_fundamental * temp_fundamental) / gtot;
    const double rz_eq = std::tanh(natural_cycle_freq / (2.0 * std::max(t_ref, 1e-6)));
    const double tilt = std::min(0.95, audit.mean_fdt_violation * 2.0);
    const double rz_dr = rz_eq * std::sqrt(std::max(0.0, 1.0 - tilt * tilt));
    const double rx_dr = rz_eq * tilt;

    const auto rho_eq = DensityMatrix2x2::from_bloch(0.0, 0.0, rz_eq);
    const auto rho_dr = DensityMatrix2x2::from_bloch(rx_dr, 0.0, rz_dr);

    MarketKeldyshReport rep;
    rep.spectral_sum_rule = audit.spectral_sum_rule;
    rep.mean_fdt_violation = audit.mean_fdt_violation;
    rep.max_fdt_violation = audit.max_fdt_violation;
    rep.speculative_heat_flux = audit.heat_current_hot_to_cold;
    rep.market_entropy_production = audit.entropy_production_rate;
    rep.regime_uhlmann_fidelity = uhlmann_fidelity_2x2(rho_eq, rho_dr);
    rep.regime_bures_distance = bures_distance_2x2(rho_eq, rho_dr);
    rep.efficient_equilibrium = audit.in_equilibrium;
    return rep;
}

} // namespace economics::financial_curvature
