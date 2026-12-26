#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/turing_urban_zoning_spots.hpp>

int main() {
    urban::turing_urban_zoning_spots::ZoningTuringConfig cfg;
    const auto rep = urban::turing_urban_zoning_spots::evaluate(cfg);
    assert(rep.core.turing_unstable);
    assert(rep.district_spacing_km > 0.0);
    assert(rep.instability_margin > 0.0);
    return 0;
}
