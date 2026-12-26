#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <hermeneia/banach_bellman_contraction.hpp>
int main() {
    const auto r = hermeneia::banach_bellman_contraction::analyze({0.85, 3.0, 18.0});
    assert(r.contraction_certified);
    assert(r.observed_contraction_ratio <= 0.85 + 1e-9);
    assert(r.optimal_threshold_state >= 1 && r.optimal_threshold_state <= 4);
    return 0;
}
