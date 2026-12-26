#pragma once

// urban::persistent_urban_causal — Persistent Homology & Persistent 1-Hodge
// Laplacian Urban Spatial Resilience Diagnostics, Pearl do(X=x) Backdoor Causal
// Policy Auditing (Exposing Confounded Simpson's Reversal), and Schreiber
// Directed Transfer Entropy Across Corridor Traffic Sensors.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "hermeneia/causal_quantum_games.hpp"
#include "ploke/persistent_hodge.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace urban::persistent_urban_causal {

struct UrbanResiliencePersistenceReport {
    double intact_h1_persistence{0.0};
    double damaged_h1_persistence{0.0};
    std::size_t intact_betti1_open{0};
    std::size_t intact_betti1_filled{0};
    double intact_filled_fiedler{0.0};
    double damaged_filled_fiedler{0.0};
    bool persistent_spectral_match{false};
};

// Diagnose urban plaza-block topological resilience via Vietoris-Rips persistence
// and exact Persistent 1-Hodge Laplacian Delta_1^{s, t}.
inline UrbanResiliencePersistenceReport diagnose_urban_persistent_resilience(
    double block_edge = 1.0,
    double damage_stretch = 1.85) {

    using namespace ploke::persistent_hodge;
    const double rt2 = std::sqrt(2.0);
    const std::vector<std::vector<double>> intact = {
        {0.0, block_edge, block_edge * rt2, block_edge},
        {block_edge, 0.0, block_edge, block_edge * rt2},
        {block_edge * rt2, block_edge, 0.0, block_edge},
        {block_edge, block_edge * rt2, block_edge, 0.0}
    };
    // Disaster damages one side street (2, 3), stretching its effective distance beyond diagonal
    auto damaged = intact;
    damaged[2][3] = damaged[3][2] = block_edge * damage_stretch;

    const auto ph_intact = compute_vr_persistence(intact);
    const auto ph_damaged = compute_vr_persistence(damaged);
    const auto hodge_open = persistent_hodge_laplacian_1(intact, block_edge, block_edge * 1.2);
    const auto hodge_fill = persistent_hodge_laplacian_1(intact, block_edge, block_edge * 1.5);
    const auto hodge_dmg = persistent_hodge_laplacian_1(damaged, block_edge, block_edge * 1.5);

    UrbanResiliencePersistenceReport rep;
    rep.intact_h1_persistence = ph_intact.total_h1_persistence;
    rep.damaged_h1_persistence = ph_damaged.total_h1_persistence;
    rep.intact_betti1_open = hodge_open.persistent_betti_1;
    rep.intact_betti1_filled = hodge_fill.persistent_betti_1;
    rep.intact_filled_fiedler = hodge_fill.persistent_fiedler_1;
    rep.damaged_filled_fiedler = hodge_dmg.persistent_fiedler_1;
    rep.persistent_spectral_match =
        (hodge_open.persistent_betti_1 == ph_intact.persistent_betti(1, block_edge, block_edge * 1.2)) &&
        (hodge_fill.persistent_betti_1 == ph_intact.persistent_betti(1, block_edge, block_edge * 1.5));
    return rep;
}

struct UrbanCausalInterventionReport {
    double naive_observational_diff{0.0};
    double pearl_do_ace{0.0};
    double confounding_bias{0.0};
    bool simpsons_reversal_detected{false};
    double te_upstream_to_downstream{0.0};
    double te_downstream_to_upstream{0.0};
    bool causal_direction_identified{false};
};

// Audit a confounded urban street-calming / transit-priority policy (e.g., deployed
// preferentially in high-congestion dense districts, creating observational Simpson's reversal)
// alongside Schreiber directed transfer entropy on an upstream -> downstream arterial corridor.
inline UrbanCausalInterventionReport audit_urban_policy_causality(
    double true_policy_lift = 0.10,
    double dense_treatment_prob = 0.80,
    double sparse_treatment_prob = 0.20) {

    using namespace hermeneia::causal_quantum_games;

    // Dense district has lower baseline free-flow probability (0.30); sparse has higher (0.70).
    // Policy genuinely lifts free-flow probability by +true_policy_lift in BOTH districts!
    const std::vector<ConfoundedStratum> strata = {
        {0.5, dense_treatment_prob,  std::min(1.0, 0.30 + true_policy_lift), 0.30},
        {0.5, sparse_treatment_prob, std::min(1.0, 0.70 + true_policy_lift), 0.70}
    };
    const auto pearl = audit_pearl_backdoor(strata);

    // Deterministic lagged corridor congestion wave: downstream_{t+1} = upstream_t
    std::vector<int> upstream(128), downstream(128, 0);
    for (std::size_t t = 0; t < upstream.size(); ++t) {
        upstream[t] = static_cast<int>(((t * 37 + 13) / 7) % 2);
        if (t > 0) downstream[t] = upstream[t - 1];
    }
    const double te_fwd = compute_transfer_entropy_binary(upstream, downstream);
    const double te_bwd = compute_transfer_entropy_binary(downstream, upstream);

    return {
        pearl.observational_diff,
        pearl.average_causal_effect,
        pearl.confounding_bias,
        pearl.simpsons_reversal,
        te_fwd,
        te_bwd,
        (te_fwd > te_bwd + 0.4)
    };
}

} // namespace urban::persistent_urban_causal
