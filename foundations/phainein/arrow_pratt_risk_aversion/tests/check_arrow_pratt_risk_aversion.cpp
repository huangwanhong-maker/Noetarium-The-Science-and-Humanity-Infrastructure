#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/arrow_pratt_risk_aversion.hpp>
int main() {
    // Log utility gamma=1: exact CE = sqrt((W+s)(W-s)) = sqrt(100^2 - 20^2) = sqrt(9600)
    const auto r = phainein::arrow_pratt_risk_aversion::analyze({100.0, 20.0, 1.0});
    assert(std::abs(r.certainty_equiv_crra - std::sqrt(9600.0)) < 1e-11);
    assert(r.strictly_risk_averse);
    return 0;
}
