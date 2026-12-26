#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/evolutionary_ess_market_shares.hpp>

int main() {
    economics::evolutionary_ess_market_shares::MarketESSConfig cfg;
    const auto rep = economics::evolutionary_ess_market_shares::evaluate(cfg);
    assert(rep.core.interior_ess);
    assert(rep.convergence_gap < 0.05);
    return 0;
}
