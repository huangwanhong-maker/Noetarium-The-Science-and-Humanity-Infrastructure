#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/galichon_hedonic_matching_ot.hpp>

int main() {
    using namespace phainein::galichon_hedonic_matching_ot;
    HedonicOTConfig cfg;
    const auto res = analyze(cfg);
    assert(res.pam_surplus > res.random_surplus);
    assert(res.random_surplus > res.nam_surplus);
    assert(std::abs((res.pam_surplus - res.nam_surplus) - res.exact_becker_spread) < 1e-11);
    assert(res.duality_gap < 1e-12);
    assert(res.optimal_surplus == res.pam_surplus);

    // Check dual feasibility u_i + v_j >= Phi_ij for all i, j
    auto x = cfg.worker_types;
    auto y = cfg.firm_types;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            const double phi = cfg.base_surplus + cfg.complementarity_gamma * x[i] * y[j] +
                               cfg.worker_linear * x[i] + cfg.firm_linear * y[j];
            assert(res.dual_u[i] + res.dual_v[j] + 1e-11 >= phi);
        }
    }
    return 0;
}
