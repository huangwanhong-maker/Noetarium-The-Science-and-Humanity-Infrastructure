#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/street_branching_fusion_opt.hpp>

int main() {
    urban::street_branching_fusion_opt::StreetMorphoConfig cfg;
    const auto rep = urban::street_branching_fusion_opt::evaluate(cfg);
    assert(rep.detour_savings_pct > 0.0);
    assert(rep.morpho.betti_1_loops == 6);
    return 0;
}
