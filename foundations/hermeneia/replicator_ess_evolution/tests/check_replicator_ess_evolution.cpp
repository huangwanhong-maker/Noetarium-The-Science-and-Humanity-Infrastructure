#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/replicator_ess_evolution.hpp>

int main() {
    using namespace hermeneia::replicator_ess_evolution;
    ReplicatorConfig cfg{4.0, 10.0, 0.10, 6.0, 60};
    const auto res = analyze(cfg);
    assert(res.interior_ess);
    assert(std::abs(res.ess_hawk_share - 0.4) < 1e-12);
    assert(std::abs(res.ess_mean_payoff - 1.2) < 1e-12);
    assert(res.final_kl < res.initial_kl);
    assert(res.exact_dkl_dt_0 < 0.0);
    // Strict monotone Lyapunov decay along trajectory
    for (std::size_t i = 1; i < res.trajectory.size(); ++i) {
        assert(res.trajectory[i].kl_lyapunov <= res.trajectory[i - 1].kl_lyapunov + 1e-12);
    }
    return 0;
}
