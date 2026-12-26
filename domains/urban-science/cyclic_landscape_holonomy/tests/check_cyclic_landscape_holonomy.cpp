#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/cyclic_landscape_holonomy.hpp>

int main() {
    urban::cyclic_landscape_holonomy::SeasonalHolonomyConfig cfg;
    const auto rep = urban::cyclic_landscape_holonomy::evaluate(cfg);
    assert(!rep.core.scallop_trapped);
    assert(rep.net_chiral_ratchet_drift > rep.core.linear_accumulated_phase);
    assert(rep.hysteresis_commutator > 0.0);
    return 0;
}
