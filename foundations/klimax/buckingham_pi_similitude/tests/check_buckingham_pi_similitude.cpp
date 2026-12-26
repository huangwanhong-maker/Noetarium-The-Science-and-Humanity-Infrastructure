#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/buckingham_pi_similitude.hpp>

int main() {
    using namespace klimax::buckingham_pi_similitude;
    SimilitudeConfig cfg{0.01, 1.0, 1.0, 0.65, 1.0e5};
    const auto res = analyze(cfg);
    assert(std::abs(res.froude_velocity_scale - 0.1) < 1e-12);
    assert(std::abs(res.reynolds_compression_ratio - 0.001) < 1e-12);
    assert(std::abs(res.exact_similitude_gravity - 1.0e6) < 1e-6);
    assert(res.hits_1g_compression_wall);
    return 0;
}
