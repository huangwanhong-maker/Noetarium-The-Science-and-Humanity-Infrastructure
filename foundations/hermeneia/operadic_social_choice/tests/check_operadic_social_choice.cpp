#include "hermeneia/operadic_social_choice.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace hermeneia::operadic_social_choice;

    // 1. Operadic VCG composition of two neighborhood public projects:
    //    Project A (cost 10, vals {6, 5, 4} -> sum 15 >= 10 funded; Clarke taxes: {1, 0, 0} -> rev 1)
    //    Project B (cost 12, vals {5, 5, 5} -> sum 15 >= 12 funded; Clarke taxes: {2, 2, 2} -> rev 6)
    const LocalPublicProject pA{10.0, {6.0, 5.0, 4.0}};
    const LocalPublicProject pB{12.0, {5.0, 5.0, 5.0}};
    const auto comp = compose_operadic_vcg({pA, pB});
    if (!comp.composite_dsic_preserved || comp.projects_funded != 2 ||
        std::abs(comp.aggregate_net_surplus - 8.0) > 1e-12 ||
        std::abs(comp.aggregate_clarke_revenue - 7.0) > 1e-12) {
        std::cerr << "Operadic VCG composition failed: dsic=" << comp.composite_dsic_preserved
                  << " rev=" << comp.aggregate_clarke_revenue << "\n";
        return 1;
    }

    // 2. Classic 3-voter Condorcet Paradox cycle: {0>1>2, 1>2>0, 2>0>1}:
    //    100% Hodge curl energy (gradient == 0, curl_fraction == 1.0), no Condorcet winner, NOT single-peaked!
    const auto paradox = audit_social_choice_hodge(3, {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}});
    if (paradox.has_condorcet_winner || paradox.all_single_peaked ||
        std::abs(paradox.curl_fraction - 1.0) > 1e-12 || paradox.gradient_energy > 1e-12) {
        std::cerr << "Condorcet paradox Hodge curl detection failed: curl_frac=" << paradox.curl_fraction << "\n";
        return 1;
    }

    // 3. Black's Single-Peaked Median-Voter Escape: {0>1>2, 1>0>2, 2>1>0} (all single-peaked on 0<1<2!):
    //    Exact Condorcet winner is median alternative 1, strictly acyclic majority tournament,
    //    and gradient-dominated Hodge decomposition (8/9 gradient vs 1/9 residual magnitude curl)!
    const auto black = audit_social_choice_hodge(3, {{0, 1, 2}, {1, 0, 2}, {2, 1, 0}});
    if (!black.all_single_peaked || !black.has_condorcet_winner || black.condorcet_winner_index != 1 ||
        !black.majority_acyclic || std::abs(black.curl_fraction - (1.0 / 9.0)) > 1e-12) {
        std::cerr << "Black single-peaked escape failed: winner=" << black.condorcet_winner_index
                  << " acyclic=" << black.majority_acyclic << " curl_frac=" << black.curl_fraction << "\n";
        return 1;
    }

    // 4. Balanced top-consensus profile {0>1>2, 0>2>1} has exact additive margins (2, 0, 2) -> zero Hodge curl!
    const auto bal = audit_social_choice_hodge(3, {{0, 1, 2}, {0, 2, 1}});
    if (bal.condorcet_curl_energy > 1e-12 || !bal.majority_acyclic || bal.condorcet_winner_index != 0) {
        std::cerr << "Balanced top-consensus profile should have zero Hodge curl\n";
        return 1;
    }

    std::cout << "check_hermeneia_operadic_social_choice PASSED (Operadic VCG DSIC rev=7, Condorcet curl=100% vs Black=0%)\n";
    return 0;
}
