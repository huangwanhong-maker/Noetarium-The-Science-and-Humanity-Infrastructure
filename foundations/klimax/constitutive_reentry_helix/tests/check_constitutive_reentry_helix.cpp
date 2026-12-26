#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/constitutive_reentry_helix.hpp>

int main() {
    using namespace klimax::constitutive_reentry_helix;
    ReentryConfig cfg;
    cfg.retention_rho = 0.75;
    cfg.coupling_kappa = 0.60;
    cfg.e_act = 1.0;
    cfg.e_cyc = 3.0;
    cfg.e_erase = 5.0;
    cfg.info_inflow = 1.0;
    cfg.initial_complexity = 1.0;
    cfg.cycles = 10;

    const auto res = analyze(cfg);
    assert(res.in_goldilocks_band);
    assert(!res.remelt_erased);
    assert(std::abs(res.goldilocks_factor - 1.0) < 1e-12);
    assert(std::abs(res.growth_factor_lambda - 1.20) < 1e-12);
    assert(res.anti_arrest_active);
    assert(res.helix_complexity_cn > res.passive_archive_cn);
    assert(res.passive_archive_cn < res.passive_archive_ceiling);

    ReentryConfig remelt = cfg;
    remelt.e_cyc = 5.5;
    const auto r_er = analyze(remelt);
    assert(r_er.remelt_erased);
    assert(std::abs(r_er.helix_complexity_cn - 1.0) < 1e-12);
    return 0;
}
