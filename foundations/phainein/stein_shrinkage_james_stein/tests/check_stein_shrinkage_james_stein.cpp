#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/stein_shrinkage_james_stein.hpp>

int main() {
    using namespace phainein::stein_shrinkage_james_stein;
    JamesSteinConfig cfg{10, 1.0, 0.0, 4.0};
    const auto r0 = analyze(cfg);
    assert(std::abs(r0.risk_mle - 10.0) < 1e-12);
    assert(std::abs(r0.risk_js_exact - 2.0) < 1e-12);
    assert(r0.strictly_dominates_mle);

    cfg.theta_norm = 3.0;
    const auto r3 = analyze(cfg);
    assert(r3.risk_js_exact > 2.0 && r3.risk_js_exact < 10.0);
    assert(r3.sure_estimate < r3.risk_mle);
    return 0;
}
