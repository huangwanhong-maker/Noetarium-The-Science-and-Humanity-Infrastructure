#pragma once

#include <hermeneia/all_pay_tullock_contest.hpp>

namespace economics::tullock_rent_seeking_dissipation {

struct LobbyingContestConfig {
    std::size_t lobby_firms = 5;
    double license_rent = 100.0;
    double lobbying_sensitivity_r = 1.0;
    double incumbent_val = 140.0;
    double entrant_val = 70.0;
};

struct LobbyingContestReport {
    hermeneia::all_pay_tullock_contest::TullockResult contest;
    double social_waste_pct = 0.0;
};

inline LobbyingContestReport evaluate(const LobbyingContestConfig& cfg) {
    hermeneia::all_pay_tullock_contest::TullockConfig c{
        cfg.lobby_firms, cfg.license_rent, cfg.lobbying_sensitivity_r,
        cfg.incumbent_val, cfg.entrant_val};
    LobbyingContestReport rep;
    rep.contest = hermeneia::all_pay_tullock_contest::analyze(c);
    rep.social_waste_pct = 100.0 * rep.contest.dissipation_ratio;
    return rep;
}

} // namespace economics::tullock_rent_seeking_dissipation
