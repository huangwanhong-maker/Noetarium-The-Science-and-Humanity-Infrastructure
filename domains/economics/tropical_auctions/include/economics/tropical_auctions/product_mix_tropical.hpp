#pragma once

// economics::tropical_auctions — Baldwin-Klemperer Product-Mix Multi-Item
// Auctions via Tropical Demand Hypersurfaces, Unimodularity Certification,
// Walrasian Clearing Prices, and EWL Quantum-Entangled R&D Cooperation.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "hermeneia/causal_quantum_games.hpp"
#include "ploke/tropical_geometry.hpp"

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace economics::tropical_auctions {

struct ProductMixAuctionReport {
    bool substitutes_unimodular{false};
    bool non_unimodular_detected{false};
    bool market_cleared{false};
    std::vector<double> clearing_prices;
    double walrasian_welfare{0.0};
    double dual_lyapunov_value{0.0};
    double excess_demand_l1{0.0};
    bool on_tropical_hypersurface{false};
};

// Solve a 2-good Baldwin-Klemperer product-mix auction and verify unimodularity
// vs. non-unimodular demand-type obstruction.
inline ProductMixAuctionReport audit_product_mix_auction(
    const std::vector<ploke::tropical_geometry::TropicalBidder>& bidders,
    const std::vector<int>& supply) {

    using namespace ploke::tropical_geometry;

    ProductMixAuctionReport rep;
    // Standard 2-good gross-substitutes edge directions {(1,0), (0,1), (1,-1)} are unimodular;
    // {(2,0), (0,1)} has |det| = 2 and fails Baldwin-Klemperer unimodularity.
    rep.substitutes_unimodular = is_2d_unimodular({{1, 0}, {0, 1}, {1, -1}});
    rep.non_unimodular_detected = !is_2d_unimodular({{2, 0}, {0, 1}});

    const auto clr = solve_tropical_walrasian(bidders, supply, 800);
    rep.market_cleared = clr.market_cleared;
    rep.clearing_prices = clr.clearing_prices;
    rep.walrasian_welfare = clr.total_welfare;
    rep.dual_lyapunov_value = clr.dual_lyapunov_value;
    rep.excess_demand_l1 = clr.excess_demand_l1;

    // Check if at least one bidder lies on a tropical demand hypersurface at clearing prices
    for (const auto& b : bidders) {
        if (evaluate_tropical_demand(b, clr.clearing_prices, 0.15).on_tropical_hypersurface) {
            rep.on_tropical_hypersurface = true;
            break;
        }
    }
    return rep;
}

struct QuantumCooperationReport {
    double classical_defection_payoff{0.0};
    double quantum_miracle_payoff{0.0};
    double pareto_efficiency_gain{0.0};
    double quantum_nash_regret{0.0};
    double unitarity_drift{0.0};
    bool dilemma_resolved{false};
};

// Apply the EWL quantum game protocol to a 2-firm green-technology / R&D public-goods
// coordination dilemma (R > P, T > R, S < P).
inline QuantumCooperationReport audit_market_cooperation_ewl(
    double reward_R = 3.0,
    double temptation_T = 5.0,
    double sucker_S = 0.0,
    double punishment_P = 1.0,
    double entanglement_gamma = 0.5 * hermeneia::causal_quantum_games::kPi) {

    using namespace hermeneia::causal_quantum_games;
    PayoffBimatrix2x2 game;
    game.alice = {reward_R, sucker_S, temptation_T, punishment_P};
    game.bob = {reward_R, temptation_T, sucker_S, punishment_P};

    const auto aud = audit_ewl_prisoners_dilemma(game, entanglement_gamma);
    return {
        aud.classical_dd_payoff,
        aud.quantum_qq_payoff,
        aud.quantum_qq_payoff - aud.classical_dd_payoff,
        aud.qq_regret,
        aud.unitarity_drift,
        aud.qq_is_pareto_quantum_nash
    };
}

} // namespace economics::tropical_auctions
