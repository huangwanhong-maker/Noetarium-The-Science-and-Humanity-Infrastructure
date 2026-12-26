#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/cyclic_holonomy_geometric_phase.hpp>

int main() {
    using namespace ploke::cyclic_holonomy_geometric_phase;
    HolonomyConfig cfg;
    cfg.amp_a1 = 1.0;
    cfg.amp_a2 = 1.0;
    cfg.phase_delta_rad = 0.0;
    cfg.curvature_omega0 = 0.2;
    cfg.backreaction_beta = 0.1;
    cfg.season_a = 1.0;
    cfg.season_b = 1.0;
    cfg.cycles = 5;

    const auto res = analyze(cfg);
    assert(!res.scallop_trapped);
    assert(std::abs(res.enclosed_area - kPi) < 1e-12);
    assert(std::abs(res.enclosed_area + res.chiral_reversed_area) < 1e-12);
    assert(res.backreacted_psi_n > res.linear_accumulated_phase);
    assert(std::abs(res.commutator_frobenius_norm - 2.0 * std::sqrt(2.0)) < 1e-12);

    HolonomyConfig trap = cfg;
    trap.amp_a2 = 0.0;
    const auto rt = analyze(trap);
    assert(rt.scallop_trapped);
    assert(std::abs(rt.single_cycle_phase) < 1e-12);
    return 0;
}
