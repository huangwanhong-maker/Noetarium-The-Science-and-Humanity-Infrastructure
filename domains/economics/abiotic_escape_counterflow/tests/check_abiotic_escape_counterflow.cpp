#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/abiotic_escape_counterflow.hpp>

int main() {
    economics::abiotic_escape_counterflow::SupplyCounterflowConfig cfg;
    const auto rep = economics::abiotic_escape_counterflow::evaluate(cfg);
    assert(rep.core.second_law_satisfied);
    assert(rep.thermodynamic_control_roi > 5.0);
    return 0;
}
