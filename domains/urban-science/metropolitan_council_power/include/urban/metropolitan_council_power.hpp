#pragma once

#include <hermeneia/banzhaf_shapley_power_index.hpp>

namespace urban::metropolitan_council_power {

struct CouncilConfig {
    int seat_core = 4;
    int seat_north = 3;
    int seat_south = 2;
    int seat_port = 1;
    int quota = 6;
};

struct CouncilReport {
    hermeneia::banzhaf_shapley_power_index::VotingPowerResult power;
    double core_overrepresentation = 0.0;
};

inline CouncilReport evaluate(const CouncilConfig& cfg) {
    hermeneia::banzhaf_shapley_power_index::VotingGameConfig c{
        {{cfg.seat_core, cfg.seat_north, cfg.seat_south, cfg.seat_port}}, cfg.quota};
    CouncilReport rep;
    rep.power = hermeneia::banzhaf_shapley_power_index::analyze(c);
    rep.core_overrepresentation = rep.power.shapley_shubik[0] - rep.power.weight_shares[0];
    return rep;
}

} // namespace urban::metropolitan_council_power
