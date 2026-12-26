#include "urban/bitemporal_civic/civic_petri_justice.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace urban::bitemporal_civic;

    // 1. Compositional Open Petri-Net civic permit pipeline: exact P-semiflow token conservation
    const auto petri = simulate_civic_permit_pipeline(10, {0, 0, 1, 0, 1, 1, 0});
    if (!petri.p_semiflow_exact || petri.final_token_invariant != 10 || petri.successful_firings != 7) {
        std::cerr << "Civic Petri P-semiflow conservation failed: inv=" << petri.final_token_invariant
                  << " fired=" << petri.successful_firings << "\n";
        return 1;
    }

    // 2. Trajectory-justice multi-group turn-taking schedule: balanced vs monopolistic
    const std::vector<double> weights = {0.5, 0.3, 0.2};
    const auto balanced = build_balanced_turntaking_schedule(weights, 30);
    const std::vector<std::size_t> monopoly(30, 0); // Group 0 captures all 30 civic slots

    const auto rep_bal = audit_turntaking_trajectory_justice(balanced, weights);
    const auto rep_mon = audit_turntaking_trajectory_justice(monopoly, weights);

    if (rep_bal.final_jain_fairness < 0.99 || rep_mon.final_jain_fairness > 0.5) {
        std::cerr << "Jain fairness separation failed: bal=" << rep_bal.final_jain_fairness
                  << " mon=" << rep_mon.final_jain_fairness << "\n";
        return 1;
    }
    if (rep_bal.max_starvation_wait >= 8 || rep_mon.max_starvation_wait < 25) {
        std::cerr << "Starvation wait separation failed: bal=" << rep_bal.max_starvation_wait
                  << " mon=" << rep_mon.max_starvation_wait << "\n";
        return 1;
    }
    if (rep_bal.max_trajectory_envy >= rep_mon.max_trajectory_envy) {
        std::cerr << "Trajectory envy ordering failed\n";
        return 1;
    }

    // 3. Civic plural-basin escape from institutional dead attractor
    const auto trapped = evaluate_civic_basin_escape(0.0);
    const auto escaped = evaluate_civic_basin_escape(3.0);
    if (trapped.escaped_dead_attractor || !escaped.escaped_dead_attractor || trapped.dead_escape_barrier <= 0.5) {
        std::cerr << "Civic plural-basin escape failed: barrier=" << trapped.dead_escape_barrier << "\n";
        return 1;
    }

    std::cout << "check_urban_bitemporal_civic PASSED (Petri P-inv=10, Jain="
              << rep_bal.final_jain_fairness << " vs " << rep_mon.final_jain_fairness
              << ", barrier=" << trapped.dead_escape_barrier << ")\n";
    return 0;
}
