#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/schmiedl_seifert_jump_ot.hpp>

int main() {
    using namespace klimax::schmiedl_seifert_jump_ot;
    JumpOTConfig cfg{2.0, 2.0, 4.0, 2.0}; // omega = 1, tau = 2
    const auto res = analyze(cfg);
    // Exact check at tau = 2: w_opt = k*lf^2 / 4 = 8.0, w_quench = 16.0
    assert(std::abs(res.w_opt - 8.0) < 1e-12);
    assert(std::abs(res.w_quench - 16.0) < 1e-12);
    assert(res.w_opt < res.w_linear && res.w_linear < res.w_quench);
    assert(res.savings_vs_linear > 0.0);
    return 0;
}
