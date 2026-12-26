#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/landscape_pareto_frontier.hpp>

int main() {
    urban::landscape_pareto_frontier::LandscapePosetConfig cfg;
    const auto rep = urban::landscape_pareto_frontier::evaluate(cfg);
    assert(rep.poset.frontier_count >= 3);
    assert(rep.poset.frontier_internal_edges == 0);
    assert(rep.pareto_missed_by_scalar == rep.poset.frontier_count - 1);
    return 0;
}
