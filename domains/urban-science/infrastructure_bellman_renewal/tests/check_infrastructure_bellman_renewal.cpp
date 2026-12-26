#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/infrastructure_bellman_renewal.hpp>
int main() {
    const auto rep = urban::infrastructure_bellman_renewal::evaluate({});
    assert(rep.bellman.contraction_certified && rep.steady_asset_cost > 0.0);
    return 0;
}
