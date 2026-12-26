#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/spectral_heat_kernel_signature.hpp>

int main() {
    using namespace ploke::spectral_heat_kernel_signature;
    HeatKernelConfig cfg{10, 0.5};
    const auto res = analyze(cfg);
    assert(res.trace_identity_error < 1e-12);
    assert(res.hks_star_hub < res.hks_star_leaf);
    assert(res.diffusion_dist_sq_hub_leaf > 0.0 && res.diffusion_dist_sq_hub_leaf < 2.0);
    return 0;
}
