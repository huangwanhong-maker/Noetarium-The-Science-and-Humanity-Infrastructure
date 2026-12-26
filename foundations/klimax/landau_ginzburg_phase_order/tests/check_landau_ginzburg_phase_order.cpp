#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/landau_ginzburg_phase_order.hpp>

int main() {
    using namespace klimax::landau_ginzburg_phase_order;
    const auto below = analyze({-1.0, 1.0, 0.0});
    const auto above = analyze({+1.0, 1.0, 0.0});
    assert(below.symmetry_broken && !above.symmetry_broken);
    assert(std::abs(below.order_param_eq - 1.0) < 1e-12);
    assert(std::abs(below.free_energy_eq - (-0.25)) < 1e-12);
    // Universal factor-of-2 Landau susceptibility ratio: chi(-|r|) / chi(+|r|) == 1/2
    assert(std::abs(below.susceptibility_active / above.susceptibility_active - 0.5) < 1e-12);
    return 0;
}
