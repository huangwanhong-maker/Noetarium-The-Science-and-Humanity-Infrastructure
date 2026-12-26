#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/merton_icapm_hjb.hpp>
int main() {
    const auto r = klimax::merton_icapm_hjb::analyze({0.09, 0.03, 0.20, 2.0, 0.04, 100.0});
    assert(std::abs(r.optimal_risky_share - 0.75) < 1e-12);
    assert(r.hjb_residual < 1e-12 && r.well_posed);
    return 0;
}
