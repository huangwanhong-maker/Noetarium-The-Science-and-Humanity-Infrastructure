#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/hedonic_labor_housing_ot.hpp>

int main() {
    economics::hedonic_labor_housing_ot::HedonicMarketConfig cfg;
    const auto rep = economics::hedonic_labor_housing_ot::evaluate(cfg);
    assert(rep.sorting_efficiency_gain > 0.0);
    assert(rep.ot.duality_gap < 1e-12);
    return 0;
}
