#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/ramsey_saddle_path_capital.hpp>

int main() {
    economics::ramsey_saddle_path_capital::MacroGrowthConfig cfg;
    const auto rep = economics::ramsey_saddle_path_capital::evaluate(cfg);
    assert(rep.rck.saddle_certified);
    assert(rep.convergence_half_life > 0.0);
    return 0;
}
