#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/metropolitan_council_power.hpp>

int main() {
    urban::metropolitan_council_power::CouncilConfig cfg;
    const auto rep = urban::metropolitan_council_power::evaluate(cfg);
    assert(std::abs(rep.power.shapley_sum - 1.0) < 1e-12);
    return 0;
}
