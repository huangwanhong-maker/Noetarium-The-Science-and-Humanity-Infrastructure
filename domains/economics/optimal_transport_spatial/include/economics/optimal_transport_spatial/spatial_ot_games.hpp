#pragma once

// economics::optimal_transport_spatial — Spatial Commuting Optimal Transport
// with Kantorovich Land-Rent & Wage Duality, Transit-Upgrade Welfare Evaluation,
// and Compositional Open-Game Supply-Chain Pricing (Double Marginalization &
// Metric Epsilon-Nash Regulatory Robustness).
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "hermeneia/open_games.hpp"
#include "klimax/optimal_transport.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace economics::optimal_transport_spatial {

struct SpatialCommutingEquilibrium {
    std::vector<std::vector<double>> commuting_flows; // Pi*_{ij}
    std::vector<double> residential_rents;            // r_i >= 0 (min shifted to 0)
    std::vector<double> workplace_wages;              // w_j aligned with base_wage
    double total_commuting_cost{0.0};
    double entropic_welfare{0.0};
    double duality_gap{0.0};
    double max_marginal_error{0.0};
    bool converged{false};
};

struct TransitUpgradeComparison {
    SpatialCommutingEquilibrium baseline;
    SpatialCommutingEquilibrium upgraded;
    double commuting_cost_reduction{0.0};
    double rent_dispersion_change{0.0};
    double flow_l1_reallocation{0.0};
};

inline SpatialCommutingEquilibrium solve_spatial_commuting_equilibrium(
    const std::vector<double>& residential_supply,
    const std::vector<double>& job_demand,
    const std::vector<std::vector<double>>& commute_cost,
    double choice_dispersion = 0.05,
    double base_wage = 10.0) {

    const auto ot = klimax::optimal_transport::sinkhorn_ot(
        residential_supply, job_demand, commute_cost, choice_dispersion, 3000, 1e-11);

    SpatialCommutingEquilibrium eq;
    eq.commuting_flows = ot.plan;
    eq.total_commuting_cost = ot.transport_cost;
    eq.entropic_welfare = -ot.entropic_objective;
    eq.duality_gap = ot.duality_gap;
    eq.max_marginal_error = std::max(ot.row_marginal_l1, ot.col_marginal_l1);
    eq.converged = ot.converged;

    // Kantorovich no-arbitrage duality: f_i + g_j <= c_{ij} -> (-f_i) acts as residential rent
    // and g_j acts as net workplace wage differential (w_j - r_i <= c_{ij}).
    const std::size_t n = ot.f_dual.size();
    const std::size_t m = ot.g_dual.size();
    eq.residential_rents.resize(n, 0.0);
    eq.workplace_wages.resize(m, 0.0);
    if (n > 0) {
        double max_f = *std::max_element(ot.f_dual.begin(), ot.f_dual.end());
        for (std::size_t i = 0; i < n; ++i) {
            eq.residential_rents[i] = max_f - ot.f_dual[i]; // >= 0, highest where f_i most negative (prime access)
        }
    }
    if (m > 0) {
        const double mean_g = std::accumulate(ot.g_dual.begin(), ot.g_dual.end(), 0.0) / static_cast<double>(m);
        for (std::size_t j = 0; j < m; ++j) {
            eq.workplace_wages[j] = base_wage + (ot.g_dual[j] - mean_g);
        }
    }
    return eq;
}

inline TransitUpgradeComparison evaluate_transit_upgrade(
    const std::vector<double>& residential_supply,
    const std::vector<double>& job_demand,
    const std::vector<std::vector<double>>& cost_before,
    const std::vector<std::vector<double>>& cost_after,
    double choice_dispersion = 0.05) {

    TransitUpgradeComparison cmp;
    cmp.baseline = solve_spatial_commuting_equilibrium(
        residential_supply, job_demand, cost_before, choice_dispersion);
    cmp.upgraded = solve_spatial_commuting_equilibrium(
        residential_supply, job_demand, cost_after, choice_dispersion);
    cmp.commuting_cost_reduction = cmp.baseline.total_commuting_cost - cmp.upgraded.total_commuting_cost;

    auto spread = [](const std::vector<double>& v) {
        if (v.empty()) return 0.0;
        const auto [mn, mx] = std::minmax_element(v.begin(), v.end());
        return *mx - *mn;
    };
    cmp.rent_dispersion_change = spread(cmp.upgraded.residential_rents) - spread(cmp.baseline.residential_rents);

    double l1 = 0.0;
    for (std::size_t i = 0; i < cmp.baseline.commuting_flows.size(); ++i) {
        for (std::size_t j = 0; j < cmp.baseline.commuting_flows[i].size(); ++j) {
            l1 += std::abs(cmp.upgraded.commuting_flows[i][j] - cmp.baseline.commuting_flows[i][j]);
        }
    }
    cmp.flow_l1_reallocation = l1;
    return cmp;
}

// ============================================================================
// Compositional Open-Game Supply Chain (Upstream Producer ; Downstream Retailer)
// ============================================================================

struct SupplyChainGameReport {
    double nash_wholesale_price{0.0};
    double nash_retail_price{0.0};
    double nash_quantity{0.0};
    double nash_total_profit{0.0};
    double nash_consumer_surplus{0.0};
    double integrated_optimal_price{0.0};
    double integrated_total_profit{0.0};
    double double_marginalization_loss{0.0};
    double perturbed_max_regret{0.0};
    bool lipschitz_bound_verified{false};
};

// Linear demand Q(p) = max(0, demand_intercept - demand_slope * p).
// Upstream sets wholesale price w in wholesale_grid; downstream adds markup m in markup_grid.
inline SupplyChainGameReport solve_supply_chain_open_game(
    double demand_intercept,
    double demand_slope,
    double marginal_cost,
    const std::vector<double>& wholesale_grid,
    const std::vector<double>& markup_grid,
    double regulatory_perturbation = 0.25) {

    using namespace hermeneia::open_games;

    FiniteOpenGame upstream;
    upstream.player_action_counts = {wholesale_grid.size()};
    upstream.play = [wholesale_grid](const std::vector<std::size_t>& s, const std::vector<double>&) {
        return std::vector<double>{wholesale_grid[s[0]]};
    };
    upstream.coplay = [](const std::vector<std::size_t>&,
                         const std::vector<double>&,
                         const std::vector<double>& r) {
        return r;
    };
    upstream.utility = [](std::size_t,
                          const std::vector<std::size_t>&,
                          const std::vector<double>&,
                          const std::vector<double>& r) {
        return r[0];
    };

    FiniteOpenGame downstream;
    downstream.player_action_counts = {markup_grid.size()};
    downstream.play = [markup_grid](const std::vector<std::size_t>& s, const std::vector<double>& y) {
        const double w = y[0];
        const double p = w + markup_grid[s[0]];
        return std::vector<double>{w, p};
    };
    downstream.coplay = [demand_intercept, demand_slope, marginal_cost](
                            const std::vector<std::size_t>&,
                            const std::vector<double>& y,
                            const std::vector<double>& q_cont) {
        const double w = y[0];
        const double p = q_cont[0];
        const double qty = std::max(0.0, demand_intercept - demand_slope * p);
        return std::vector<double>{(w - marginal_cost) * qty + q_cont[1]};
    };
    downstream.utility = [markup_grid, demand_intercept, demand_slope](
                             std::size_t,
                             const std::vector<std::size_t>& s,
                             const std::vector<double>& y,
                             const std::vector<double>& q_cont) {
        const double w = y[0];
        const double m = markup_grid[s[0]];
        const double p = w + m;
        const double qty = std::max(0.0, demand_intercept - demand_slope * p);
        return m * qty + q_cont[1];
    };

    const auto chain = compose_sequential(upstream, downstream);
    auto base_cont = [](const std::vector<double>& wp) {
        return std::vector<double>{wp[1], 0.0};
    };

    const auto eqs = find_epsilon_equilibria(chain, {}, base_cont, 1e-12);
    SupplyChainGameReport rep;

    // Integrated vertically-merged monopolist optimum over feasible discrete prices
    double best_int_profit = -1e100;
    double best_int_price = marginal_cost;
    for (double w : wholesale_grid) {
        for (double m : markup_grid) {
            const double p = w + m;
            const double q = std::max(0.0, demand_intercept - demand_slope * p);
            const double prof = (p - marginal_cost) * q;
            if (prof > best_int_profit) {
                best_int_profit = prof;
                best_int_price = p;
            }
        }
    }
    rep.integrated_optimal_price = best_int_price;
    rep.integrated_total_profit = best_int_profit;

    // Pick equilibrium with highest joint profit (or minimum regret fallback if grid has none exact)
    std::vector<std::size_t> chosen;
    if (!eqs.empty()) {
        auto best_it = std::max_element(eqs.begin(), eqs.end(), [](const auto& a, const auto& b) {
            return (a.payoffs[0] + a.payoffs[1]) < (b.payoffs[0] + b.payoffs[1]);
        });
        chosen = best_it->profile;
    } else {
        // Fallback: lowest-regret profile
        double best_reg = 1e100;
        for (std::size_t i = 0; i < wholesale_grid.size(); ++i) {
            for (std::size_t j = 0; j < markup_grid.size(); ++j) {
                const auto ev = evaluate_profile(chain, {i, j}, {}, base_cont, 1e-12);
                if (ev.max_regret < best_reg) {
                    best_reg = ev.max_regret;
                    chosen = {i, j};
                }
            }
        }
    }

    if (chosen.size() == 2) {
        rep.nash_wholesale_price = wholesale_grid[chosen[0]];
        rep.nash_retail_price = rep.nash_wholesale_price + markup_grid[chosen[1]];
        rep.nash_quantity = std::max(0.0, demand_intercept - demand_slope * rep.nash_retail_price);
        rep.nash_total_profit = (rep.nash_retail_price - marginal_cost) * rep.nash_quantity;
        rep.nash_consumer_surplus = 0.5 * rep.nash_quantity * rep.nash_quantity / std::max(demand_slope, 1e-9);
        rep.double_marginalization_loss = std::max(0.0, rep.integrated_total_profit - rep.nash_total_profit);

        // Metric epsilon-Nash check under bounded regulatory perturbation |delta| <= regulatory_perturbation
        auto pert_cont = [regulatory_perturbation, best_int_price](const std::vector<double>& wp) {
            const double bonus = (wp[1] <= best_int_price + 0.5) ? regulatory_perturbation : -regulatory_perturbation;
            return std::vector<double>{wp[1], bonus};
        };
        const auto ev_pert = evaluate_profile(chain, chosen, {}, pert_cont, 2.0 * regulatory_perturbation + 1e-9);
        rep.perturbed_max_regret = ev_pert.max_regret;
        rep.lipschitz_bound_verified = (!eqs.empty()) && ev_pert.is_epsilon_nash;
    }

    return rep;
}

} // namespace economics::optimal_transport_spatial
