#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/heat_kernel_district_signature.hpp>

int main() {
    urban::heat_kernel_district_signature::DistrictHKSConfig cfg;
    const auto rep = urban::heat_kernel_district_signature::evaluate(cfg);
    assert(rep.hks.trace_identity_error < 1e-12);
    assert(rep.hub_centrality_contrast > 1.0);
    return 0;
}
