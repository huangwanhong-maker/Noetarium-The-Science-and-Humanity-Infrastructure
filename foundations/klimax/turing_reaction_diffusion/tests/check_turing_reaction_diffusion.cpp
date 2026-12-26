#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/turing_reaction_diffusion.hpp>

int main() {
    using namespace klimax::turing_reaction_diffusion;
    TuringConfig cfg{1.0, -2.0, 1.5, -2.2, 1.0, 12.0};
    const auto res = analyze(cfg);
    assert(res.homogeneous_stable);
    assert(res.turing_unstable);
    assert(res.diffusivity_ratio > res.critical_ratio_dc);
    assert(res.min_det_jk < 0.0);
    assert(res.max_growth_rate > 0.0);

    // Below critical ratio: no Turing instability
    cfg.dv = 2.0;
    const auto stable = analyze(cfg);
    assert(stable.homogeneous_stable);
    assert(!stable.turing_unstable);
    assert(stable.max_growth_rate <= 1e-12);
    return 0;
}
