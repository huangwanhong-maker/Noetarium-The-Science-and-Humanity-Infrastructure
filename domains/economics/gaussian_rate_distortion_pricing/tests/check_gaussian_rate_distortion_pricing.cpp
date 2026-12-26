#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/gaussian_rate_distortion_pricing.hpp>

int main() {
    economics::gaussian_rate_distortion_pricing::FactorAttentionConfig cfg;
    const auto rep = economics::gaussian_rate_distortion_pricing::evaluate(cfg);
    assert(rep.rd.active_encoded_modes == 3);
    assert(rep.variance_explained_pct > 60.0);
    return 0;
}
