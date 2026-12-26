#pragma once
#include <hermeneia/borda_condorcet_voting_paradox.hpp>
namespace urban::ranked_choice_transit_vote {
struct TransitVoteConfig {
    int rail_first = 40;
    int bus_first = 35;
    int bike_first = 25;
    int compromise_bus = 0;
};
struct TransitVoteReport {
    hermeneia::borda_condorcet_voting_paradox::VotingProfileResult vote;
    int total_borda_points = 0;
};
inline TransitVoteReport evaluate(const TransitVoteConfig& cfg) {
    TransitVoteReport rep;
    rep.vote = hermeneia::borda_condorcet_voting_paradox::analyze({cfg.rail_first, cfg.bus_first, cfg.bike_first, cfg.compromise_bus});
    rep.total_borda_points = rep.vote.borda_scores[0] + rep.vote.borda_scores[1] + rep.vote.borda_scores[2];
    return rep;
}
} // namespace urban::ranked_choice_transit_vote
