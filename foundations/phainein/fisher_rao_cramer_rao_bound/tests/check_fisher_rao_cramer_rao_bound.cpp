#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/fisher_rao_cramer_rao_bound.hpp>

int main() {
    using namespace phainein::fisher_rao_cramer_rao_bound;
    FisherRaoConfig cfg{0.0, 1.0, 0.0, 2.0, 25};
    const auto res = analyze(cfg);
    assert(std::abs(res.fisher_rao_geodesic - res.pure_scale_geodesic) < 1e-12);
    assert(res.crlb_mean_var < res.sample_median_var);
    return 0;
}
