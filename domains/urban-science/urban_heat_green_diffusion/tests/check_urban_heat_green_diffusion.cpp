#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/urban_heat_green_diffusion.hpp>
int main() {
    const auto rep = urban::urban_heat_green_diffusion::evaluate({});
    assert(rep.plume_decay_fraction > 0.0 && rep.plume_decay_fraction < 1.0);
    return 0;
}
