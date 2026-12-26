#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/landscape_similitude_wall.hpp>

int main() {
    urban::landscape_similitude_wall::FlumeSimilitudeConfig cfg;
    const auto rep = urban::landscape_similitude_wall::evaluate(cfg);
    assert(std::abs(rep.log10_reynolds_loss - 3.0) < 1e-12);
    return 0;
}
