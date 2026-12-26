#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/shapley_folkman_convexification.hpp>
int main() {
    const auto r = hermeneia::shapley_folkman_convexification::analyze({16, 4, 2.0});
    assert(r.max_nonconvex_terms == 4);
    assert(std::abs(r.sum_starr_bound - 4.0) < 1e-12);
    assert(std::abs(r.avg_starr_bound - 0.25) < 1e-12);
    return 0;
}
