#pragma once

// urban::operadic_governance — Operadic Participatory Urban Budgeting
// (Composing Local Truthful VCG Neighborhood Mechanisms into City-Wide DSIC
// Governance) and Spatial Condorcet-Hodge Preference Obstructions vs. Black's
// Single-Peaked Corridor Escape.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "hermeneia/operadic_social_choice.hpp"

#include <cstddef>
#include <vector>

namespace urban::operadic_governance {

struct ParticipatoryGovernanceReport {
    std::size_t neighborhoods_funded{0};
    double total_net_surplus{0.0};
    double total_clarke_revenue{0.0};
    double max_misreport_gain{0.0};
    bool citywide_dsic_preserved{false};
    double paradox_curl_fraction{0.0};
    bool paradox_has_winner{false};
    double single_peaked_curl_fraction{0.0};
    bool single_peaked_acyclic{false};
    int single_peaked_median_winner{-1};
    double balanced_curl_energy{0.0};
};

// Compose three neighborhood public-space VCG budgets operadically and contrast
// a cyclic Condorcet urban zoning paradox against Black's single-peaked transit
// corridor preferences.
inline ParticipatoryGovernanceReport audit_urban_operadic_governance(
    double plaza_cost = 10.0,
    double greenway_cost = 12.0,
    double transit_cost = 18.0) {

    using namespace hermeneia::operadic_social_choice;

    const std::vector<LocalPublicProject> city_budget = {
        {plaza_cost,    {6.0, 5.0, 4.0}},  // sum 15
        {greenway_cost, {5.0, 5.0, 5.0}},  // sum 15
        {transit_cost,  {4.0, 4.0, 4.0}}   // sum 12 (< 18 if transit_cost=18 -> unfunded!)
    };
    const auto comp = compose_operadic_vcg(city_budget);

    const auto paradox = audit_social_choice_hodge(3, {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}});
    const auto single_pk = audit_social_choice_hodge(3, {{0, 1, 2}, {1, 0, 2}, {2, 1, 0}});
    const auto balanced = audit_social_choice_hodge(3, {{0, 1, 2}, {0, 2, 1}});

    return {
        comp.projects_funded,
        comp.aggregate_net_surplus,
        comp.aggregate_clarke_revenue,
        comp.composite_max_misreport_gain,
        comp.composite_dsic_preserved,
        paradox.curl_fraction,
        paradox.has_condorcet_winner,
        single_pk.curl_fraction,
        single_pk.majority_acyclic && single_pk.all_single_peaked,
        single_pk.condorcet_winner_index,
        balanced.condorcet_curl_energy
    };
}

} // namespace urban::operadic_governance
