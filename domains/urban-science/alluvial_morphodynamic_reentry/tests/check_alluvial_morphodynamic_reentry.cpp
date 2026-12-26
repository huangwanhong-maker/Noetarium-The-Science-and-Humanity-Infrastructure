#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/alluvial_morphodynamic_reentry.hpp>

int main() {
    urban::alluvial_morphodynamic_reentry::BasinReentryConfig cfg;
    const auto rep = urban::alluvial_morphodynamic_reentry::evaluate(cfg);
    assert(rep.core.anti_arrest_active);
    assert(rep.structural_persistence_gain > 0.0);
    assert(std::abs(rep.optimal_flood_energy - 3.0) < 1e-12);
    return 0;
}
