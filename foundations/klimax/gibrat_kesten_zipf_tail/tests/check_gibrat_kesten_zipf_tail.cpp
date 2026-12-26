#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/gibrat_kesten_zipf_tail.hpp>
int main() {
    const auto r = klimax::gibrat_kesten_zipf_tail::analyze({0.20, 10.0, 16});
    assert(std::abs(r.gabaix_exponent_zeta - 1.25) < 1e-12);
    assert(std::abs(r.gini_pareto - (1.0 / 1.5)) < 1e-12);
    return 0;
}
