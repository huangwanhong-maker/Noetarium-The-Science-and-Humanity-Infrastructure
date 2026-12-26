#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/landau_urban_segregation_phase.hpp>

int main() {
    urban::landau_urban_segregation_phase::SegregationPhaseConfig cfg;
    const auto rep = urban::landau_urban_segregation_phase::evaluate(cfg);
    assert(rep.lg.symmetry_broken);
    assert(rep.segregation_index > 0.8);
    return 0;
}
