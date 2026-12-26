#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/krugman_new_econ_geography.hpp>

int main() {
    urban::krugman_new_econ_geography::CorePeripheryCityConfig cfg;
    const auto rep = urban::krugman_new_econ_geography::evaluate(cfg);
    assert(rep.cp.no_black_hole_holds);
    assert(rep.cp.sustain_point_phi_s < rep.cp.break_point_phi_b);
    return 0;
}
