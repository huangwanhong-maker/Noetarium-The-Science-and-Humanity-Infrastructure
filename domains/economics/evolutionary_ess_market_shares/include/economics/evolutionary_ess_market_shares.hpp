#pragma once

#include <hermeneia/replicator_ess_evolution.hpp>

namespace economics::evolutionary_ess_market_shares {

struct MarketESSConfig {
    double monopoly_prize_v = 4.0;
    double price_war_cost_c = 10.0;
    double initial_aggressive_share = 0.15;
    double time_horizon = 6.0;
};

struct MarketESSReport {
    hermeneia::replicator_ess_evolution::ReplicatorResult core;
    double convergence_gap = 0.0;
};

inline MarketESSReport evaluate(const MarketESSConfig& cfg) {
    hermeneia::replicator_ess_evolution::ReplicatorConfig c{
        cfg.monopoly_prize_v, cfg.price_war_cost_c, cfg.initial_aggressive_share, cfg.time_horizon, 48};
    MarketESSReport rep;
    rep.core = hermeneia::replicator_ess_evolution::analyze(c);
    rep.convergence_gap = std::abs(rep.core.final_hawk_share - rep.core.ess_hawk_share);
    return rep;
}

} // namespace economics::evolutionary_ess_market_shares
