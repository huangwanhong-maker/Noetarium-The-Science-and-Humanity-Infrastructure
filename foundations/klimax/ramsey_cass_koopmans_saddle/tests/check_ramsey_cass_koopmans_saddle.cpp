#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/ramsey_cass_koopmans_saddle.hpp>

int main() {
    using namespace klimax::ramsey_cass_koopmans_saddle;
    RamseyConfig cfg{1.0 / 3.0, 1.0, 0.06, 0.04, 2.0};
    const auto res = analyze(cfg);
    assert(res.dynamic_efficient);
    assert(res.saddle_certified);
    assert(std::abs(res.jacobian_trace - 0.04) < 1e-12);
    assert(std::abs(res.jacobian_det - (-0.008)) < 1e-12);
    assert(std::abs((res.lambda_stable + res.lambda_unstable) - res.jacobian_trace) < 1e-12);
    assert(std::abs((res.lambda_stable * res.lambda_unstable) - res.jacobian_det) < 1e-12);
    return 0;
}
