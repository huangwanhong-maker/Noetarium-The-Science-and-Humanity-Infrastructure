#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/spectral_cheeger_expander.hpp>

int main() {
    using namespace ploke::spectral_cheeger_expander;
    ExpanderConfig cfg{6, 4.2, 1000, 0.25, 0.25};
    const auto res = analyze(cfg);
    assert(res.is_ramanujan); // 4.2 <= 2*sqrt(5) = 4.4721
    assert(res.cheeger_lower < res.cheeger_upper);
    assert(res.mixing_time_bound > 0.0);
    return 0;
}
