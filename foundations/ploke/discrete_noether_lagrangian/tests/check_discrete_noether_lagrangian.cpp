#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/discrete_noether_lagrangian.hpp>
int main() {
    const auto r = ploke::discrete_noether_lagrangian::analyze({1.0, 1.0, 0.12, 2.0, 0.0, 0.0, 1.2, 60});
    assert(std::abs(r.initial_angular_momentum - 2.4) < 1e-12);
    assert(r.noether_conserved && r.max_noether_drift < 1e-12);
    return 0;
}
