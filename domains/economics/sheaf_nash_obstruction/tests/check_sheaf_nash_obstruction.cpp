#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/sheaf_nash_obstruction.hpp>

int main() {
    economics::sheaf_nash_obstruction::CyclicMarketSheafConfig cfg;
    const auto rep = economics::sheaf_nash_obstruction::evaluate(cfg);
    assert(!rep.pure_nash_section_exists);
    assert(rep.irreducible_frustration_energy > 0.0);
    return 0;
}
