#pragma once

#include <array>
#include <hermeneia/pareto_hasse_poset.hpp>

namespace urban::landscape_pareto_frontier {

struct LandscapePosetConfig {
    double bio_amplification = 1.0;     // boosts M8 re-entry/anti-arrest
    double tectonic_timescale = 1.0;    // boosts M3 spatial/temporal horizon
    double dormancy_lift = 0.45;        // boosts M5 salt/dormancy resilience
    double weight_retention = 0.25;
    double weight_reentry = 0.25;
    double weight_horizon = 0.25;
    double weight_antiarrest = 0.25;
};

struct LandscapePosetReport {
    hermeneia::pareto_hasse_poset::PosetResult poset;
    std::size_t scalar_winner_index = 0;
    double scalar_winner_score = 0.0;
    std::size_t pareto_missed_by_scalar = 0;
};

inline LandscapePosetReport evaluate(const LandscapePosetConfig& cfg) {
    const double bio = std::clamp(cfg.bio_amplification, 0.4, 1.5);
    const double tec = std::clamp(cfg.tectonic_timescale, 0.4, 1.5);
    const double dorm = std::clamp(cfg.dormancy_lift, 0.1, 1.4);

    // 8 landscape regimes: B0, M1, M2, M3, M4, M5, M6, M8
    std::vector<hermeneia::pareto_hasse_poset::PosetItem> items = {
        {{{0.88, 0.12, 0.25, 0.10}}},                           // 0: B0 passive crystal
        {{{0.72, 0.88, 0.78, 0.86}}},                           // 1: M1 alluvial river
        {{{0.96, 0.58, 0.52, 0.68}}},                           // 2: M2 karst carbonate
        {{{0.55, 0.76, std::min(1.0, 0.92 * tec), 0.82}}},      // 3: M3 tectonic belt
        {{{0.58, 0.54, 0.55, 0.52}}},                           // 4: M4 aeolian dune (dominated)
        {{{std::min(1.0, 0.80 * dorm + 0.20), 0.42, 0.68, 0.48}}}, // 5: M5 salt dormancy
        {{{0.50, 0.48, 0.45, 0.44}}},                           // 6: M6 glacial moraine (dominated)
        {{{0.84, std::min(1.0, 0.94 * bio), 0.74, std::min(1.0, 0.92 * bio)}}}, // 7: M8 bio-geomorphic
    };

    const double wsum = std::max(1e-9, cfg.weight_retention + cfg.weight_reentry + cfg.weight_horizon + cfg.weight_antiarrest);
    const std::array<double, 4> w{{
        cfg.weight_retention / wsum,
        cfg.weight_reentry / wsum,
        cfg.weight_horizon / wsum,
        cfg.weight_antiarrest / wsum
    }};

    LandscapePosetReport rep;
    rep.poset = hermeneia::pareto_hasse_poset::analyze(items, w);
    rep.scalar_winner_index = 0;
    rep.scalar_winner_score = rep.poset.linear_scalar_scores[0];
    for (std::size_t i = 1; i < items.size(); ++i) {
        if (rep.poset.linear_scalar_scores[i] > rep.scalar_winner_score) {
            rep.scalar_winner_score = rep.poset.linear_scalar_scores[i];
            rep.scalar_winner_index = i;
        }
    }
    rep.pareto_missed_by_scalar = (rep.poset.frontier_count > 0) ? (rep.poset.frontier_count - 1) : 0;
    return rep;
}

} // namespace urban::landscape_pareto_frontier
