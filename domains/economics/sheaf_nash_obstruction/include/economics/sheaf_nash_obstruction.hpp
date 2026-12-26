#pragma once

#include <ploke/game_sheaf_nash_cohomology.hpp>

namespace economics::sheaf_nash_obstruction {

struct CyclicMarketSheafConfig {
    double link_01 = 1.0;
    double link_12 = 1.0;
    double link_20 = -1.0;
    double stake_01 = 1.2;
    double stake_12 = 1.0;
    double stake_20 = 1.5;
};

struct CyclicMarketSheafReport {
    ploke::game_sheaf_nash_cohomology::SheafGameResult sheaf;
    double irreducible_frustration_energy = 0.0;
    bool pure_nash_section_exists = false;
};

inline CyclicMarketSheafReport evaluate(const CyclicMarketSheafConfig& cfg) {
    ploke::game_sheaf_nash_cohomology::SheafGameConfig c{
        cfg.link_01, cfg.link_12, cfg.link_20, cfg.stake_01, cfg.stake_12, cfg.stake_20};
    CyclicMarketSheafReport rep;
    rep.sheaf = ploke::game_sheaf_nash_cohomology::analyze(c);
    rep.irreducible_frustration_energy = rep.sheaf.lambda_min;
    rep.pure_nash_section_exists = (rep.sheaf.h0_dim > 0);
    return rep;
}

} // namespace economics::sheaf_nash_obstruction
