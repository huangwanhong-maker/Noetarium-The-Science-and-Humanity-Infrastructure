#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <hermeneia/borda_condorcet_voting_paradox.hpp>
int main() {
    // Classic Condorcet cycle: 40 ABC, 35 BCA, 25 CAB => A>B (65-35), B>C (75-25), C>A (60-40)!
    const auto cyc = hermeneia::borda_condorcet_voting_paradox::analyze({40, 35, 25, 0});
    assert(cyc.condorcet_cycle && cyc.condorcet_winner == -1);
    assert(cyc.plurality_winner == 0 && cyc.borda_winner == 1 && cyc.borda_plurality_disagree);
    return 0;
}
