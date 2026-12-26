#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/gibbs_helmholtz_partition.hpp>
int main() {
    const auto r = klimax::gibbs_helmholtz_partition::analyze({{{3.0, 2.0, 1.0, 0.0}}, 1.5});
    assert(r.legendre_error < 1e-12);
    assert(r.free_energy > r.mean_utility);
    assert(r.var_utility > 0.0);
    return 0;
}
