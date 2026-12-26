#pragma once
#include <algorithm>
#include <array>

namespace hermeneia::borda_condorcet_voting_paradox {

struct VotingProfileConfig {
    // 3 strict preference rankings among {0:A, 1:B, 2:C}:
    // bloc1: A > B > C, bloc2: B > C > A, bloc3: C > A > B, bloc4: B > A > C
    int n_abc = 40;
    int n_bca = 35;
    int n_cab = 25;
    int n_bac = 0;
};

struct VotingProfileResult {
    int total_voters = 0;
    std::array<int, 3> plurality_scores{{0, 0, 0}};
    std::array<int, 3> borda_scores{{0, 0, 0}};
    int margin_ab = 0; // voters preferring A over B minus B over A
    int margin_bc = 0;
    int margin_ca = 0;
    int plurality_winner = 0;
    int borda_winner = 0;
    int condorcet_winner = -1; // -1 if Condorcet cycle!
    bool condorcet_cycle = false;
    bool borda_plurality_disagree = false;
};

inline VotingProfileResult analyze(const VotingProfileConfig& cfg) {
    const int n1 = std::max(0, cfg.n_abc);
    const int n2 = std::max(0, cfg.n_bca);
    const int n3 = std::max(0, cfg.n_cab);
    const int n4 = std::max(0, cfg.n_bac);

    VotingProfileResult out;
    out.total_voters = n1 + n2 + n3 + n4;
    // Plurality (first-place votes)
    out.plurality_scores = {{n1, n2 + n4, n3}};
    // Borda (2 pts for 1st, 1 pt for 2nd, 0 for 3rd)
    out.borda_scores = {{2 * n1 + n3 + n4, n1 + 2 * n2 + 2 * n4, n2 + 2 * n3}};
    // Pairwise margins
    out.margin_ab = (n1 + n3) - (n2 + n4);
    out.margin_bc = (n1 + n2 + n4) - n3;
    out.margin_ca = (n2 + n3) - (n1 + n4);

    out.plurality_winner = static_cast<int>(std::max_element(out.plurality_scores.begin(), out.plurality_scores.end()) - out.plurality_scores.begin());
    out.borda_winner = static_cast<int>(std::max_element(out.borda_scores.begin(), out.borda_scores.end()) - out.borda_scores.begin());

    if (out.margin_ab > 0 && out.margin_ca < 0) out.condorcet_winner = 0;
    else if (out.margin_ab < 0 && out.margin_bc > 0) out.condorcet_winner = 1;
    else if (out.margin_bc < 0 && out.margin_ca > 0) out.condorcet_winner = 2;
    else out.condorcet_winner = -1;

    out.condorcet_cycle = (out.margin_ab > 0 && out.margin_bc > 0 && out.margin_ca > 0) ||
                          (out.margin_ab < 0 && out.margin_bc < 0 && out.margin_ca < 0);
    out.borda_plurality_disagree = (out.borda_winner != out.plurality_winner);
    return out;
}

} // namespace hermeneia::borda_condorcet_voting_paradox
