#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/f_divergence_variational_dual.hpp>

int main() {
    using namespace phainein::f_divergence_variational_dual;
    FDivergenceConfig cfg;
    const auto res = analyze(cfg);
    assert(res.all_inequalities_hold);
    assert(res.max_duality_gap < 1e-12);
    assert(res.kl_primal > res.pinsker_lower);
    assert(res.chi2_primal > res.kl_primal);
    return 0;
}
