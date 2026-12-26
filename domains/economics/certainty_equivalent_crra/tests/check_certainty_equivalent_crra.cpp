#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/certainty_equivalent_crra.hpp>
int main() {
    const auto rep = economics::certainty_equivalent_crra::evaluate({});
    assert(rep.ap.strictly_risk_averse && rep.premium_pct_wealth > 3.5);
    return 0;
}
