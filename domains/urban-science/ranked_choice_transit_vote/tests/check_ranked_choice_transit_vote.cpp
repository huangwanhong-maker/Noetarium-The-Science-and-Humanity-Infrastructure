#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/ranked_choice_transit_vote.hpp>
int main() {
    const auto rep = urban::ranked_choice_transit_vote::evaluate({});
    assert(rep.vote.condorcet_cycle && rep.total_borda_points == 300);
    return 0;
}
