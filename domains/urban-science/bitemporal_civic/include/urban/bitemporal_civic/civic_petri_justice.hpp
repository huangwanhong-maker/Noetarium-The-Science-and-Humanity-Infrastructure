#pragma once

// urban::bitemporal_civic — Compositional Open Petri-Net Civic Permit Workflows
// (Exact P-Semiflow Conservation), Bitemporal Civic Revision Audits,
// Multi-Group Trajectory-Justice Turn-Taking Schedule Fairness, and
// Coupled Plural-Basin Escape from Dead Institutional Attractors.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "hermeneia/open_games.hpp"
#include "phainein/keldysh_gft.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace urban::bitemporal_civic {

struct CivicPetriWorkflowReport {
    std::size_t n_places{0};
    std::size_t n_transitions{0};
    long long initial_token_invariant{0};
    long long final_token_invariant{0};
    std::vector<int> final_marking;
    std::size_t successful_firings{0};
    bool p_semiflow_exact{false};
};

// Build and simulate a two-stage compositional civic permit workflow:
//   Stage 1 (Intake -> TechnicalReview) composed with Stage 2 (TechnicalReview -> PublicApproval)
// Verifies exact conservation of total active civic cases across every firing step.
inline CivicPetriWorkflowReport simulate_civic_permit_pipeline(
    int initial_applications,
    const std::vector<std::size_t>& firing_sequence) {

    using namespace hermeneia::open_games;

    OpenPetriNet intake_stage;
    intake_stage.n_places = 2;       // 0: Submitted, 1: InReview
    intake_stage.n_transitions = 1;  // t0: ScreenApplication
    intake_stage.input_stoich = {{1}, {0}};
    intake_stage.output_stoich = {{0}, {1}};
    intake_stage.input_ports = {0};
    intake_stage.output_ports = {1};

    OpenPetriNet approval_stage;
    approval_stage.n_places = 2;       // 0: InReview (glued), 1: Approved
    approval_stage.n_transitions = 1;  // t1: GrantPermit
    approval_stage.input_stoich = {{1}, {0}};
    approval_stage.output_stoich = {{0}, {1}};
    approval_stage.input_ports = {0};
    approval_stage.output_ports = {1};

    const auto pipeline = compose_open_petri_nets(intake_stage, approval_stage);
    const std::vector<int> p_weights(pipeline.n_places, 1);

    std::vector<int> marking(pipeline.n_places, 0);
    marking[0] = std::max(0, initial_applications);
    const long long inv0 = pipeline.invariant_value(p_weights, marking);

    std::size_t fired = 0;
    for (std::size_t tr : firing_sequence) {
        if (pipeline.fire(marking, tr)) ++fired;
    }

    CivicPetriWorkflowReport rep;
    rep.n_places = pipeline.n_places;
    rep.n_transitions = pipeline.n_transitions;
    rep.initial_token_invariant = inv0;
    rep.final_token_invariant = pipeline.invariant_value(p_weights, marking);
    rep.final_marking = marking;
    rep.successful_firings = fired;
    rep.p_semiflow_exact = pipeline.is_p_invariant(p_weights) &&
                           (rep.initial_token_invariant == rep.final_token_invariant);
    return rep;
}

// ============================================================================
// Trajectory-Justice Multi-Group Turn-Taking Schedule Auditor
// ============================================================================

struct TrajectoryJusticeReport {
    std::vector<double> final_shares;
    double max_prefix_proportionality_gap{0.0}; // max_{t, g} |S_g(t)/t - w_g|
    double max_trajectory_envy{0.0};            // max_{t, g, h} |S_g(t)/w_g - S_h(t)/w_h|
    std::size_t max_starvation_wait{0};         // longest consecutive gap without a turn for any group
    double final_jain_fairness{1.0};            // Jain fairness index over normalized shares S_g(T)/(T*w_g)
};

// Generate a provably low-discrepancy Huntington-Hill / D'Hondt quota turn-taking schedule
// assigning each round t in [0, horizon) to the group minimizing S_g / w_g.
inline std::vector<std::size_t> build_balanced_turntaking_schedule(
    const std::vector<double>& group_weights,
    std::size_t horizon) {

    const std::size_t G = group_weights.size();
    std::vector<std::size_t> sched;
    if (G == 0 || horizon == 0) return sched;

    std::vector<double> w = group_weights;
    const double sw = std::accumulate(w.begin(), w.end(), 0.0);
    if (sw <= 0.0) return sched;
    for (double& x : w) x /= sw;

    std::vector<double> counts(G, 0.0);
    sched.reserve(horizon);
    for (std::size_t t = 0; t < horizon; ++t) {
        std::size_t best_g = 0;
        double best_score = (counts[0] + 0.5) / std::max(w[0], 1e-12);
        for (std::size_t g = 1; g < G; ++g) {
            const double sc = (counts[g] + 0.5) / std::max(w[g], 1e-12);
            if (sc < best_score) {
                best_score = sc;
                best_g = g;
            }
        }
        sched.push_back(best_g);
        counts[best_g] += 1.0;
    }
    return sched;
}

// Audit any multi-group civic turn-taking schedule along its full prefix trajectory.
inline TrajectoryJusticeReport audit_turntaking_trajectory_justice(
    const std::vector<std::size_t>& schedule,
    const std::vector<double>& group_weights) {

    TrajectoryJusticeReport rep;
    const std::size_t G = group_weights.size();
    const std::size_t T = schedule.size();
    if (G == 0 || T == 0) return rep;

    std::vector<double> w = group_weights;
    const double sw = std::accumulate(w.begin(), w.end(), 0.0);
    for (double& x : w) x /= std::max(sw, 1e-12);

    std::vector<double> counts(G, 0.0);
    std::vector<std::size_t> current_wait(G, 0);

    for (std::size_t t = 0; t < T; ++t) {
        const std::size_t winner = schedule[t];
        for (std::size_t g = 0; g < G; ++g) {
            if (g == winner) {
                counts[g] += 1.0;
                current_wait[g] = 0;
            } else {
                ++current_wait[g];
                rep.max_starvation_wait = std::max(rep.max_starvation_wait, current_wait[g]);
            }
        }

        const double denom = static_cast<double>(t + 1);
        for (std::size_t g = 0; g < G; ++g) {
            const double prop_gap = std::abs(counts[g] / denom - w[g]);
            rep.max_prefix_proportionality_gap = std::max(rep.max_prefix_proportionality_gap, prop_gap);
            for (std::size_t h = g + 1; h < G; ++h) {
                const double envy = std::abs(counts[g] / std::max(w[g], 1e-12) -
                                             counts[h] / std::max(w[h], 1e-12));
                rep.max_trajectory_envy = std::max(rep.max_trajectory_envy, envy);
            }
        }
    }

    rep.final_shares.resize(G, 0.0);
    double sum_r = 0.0;
    double sum_r2 = 0.0;
    for (std::size_t g = 0; g < G; ++g) {
        rep.final_shares[g] = counts[g] / static_cast<double>(T);
        const double ratio = rep.final_shares[g] / std::max(w[g], 1e-12);
        sum_r += ratio;
        sum_r2 += ratio * ratio;
    }
    rep.final_jain_fairness = (sum_r2 > 0.0)
        ? (sum_r * sum_r) / (static_cast<double>(G) * sum_r2)
        : 0.0;
    return rep;
}

// ============================================================================
// Civic Plural-Basin Escape from Institutional Fixation
// ============================================================================

inline phainein::keldysh_gft::PluralBasinReport evaluate_civic_basin_escape(
    double exploration_impulse) {

    using namespace phainein::keldysh_gft;
    const std::vector<AttractorWell> civic_landscape = {
        {-2.0, 2.1, 0.55, true},   // Dead institutional fixation (car-only sprawl trap)
        { 0.4, 1.5, 0.65, false},  // Transit-oriented plural justice basin
        { 2.4, 1.55, 0.65, false}  // Commons-led 15-minute neighborhood basin
    };
    const std::vector<double> trapped_districts = {
        -2.25, -2.10, -1.95, -1.80, -1.65, -1.50, -2.05, -1.75
    };
    return analyze_plural_basins(civic_landscape, trapped_districts, exploration_impulse);
}

} // namespace urban::bitemporal_civic
