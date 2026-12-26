#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/nonconvex_market_convexification.hpp>
int main() {
    const auto rep = economics::nonconvex_market_convexification::evaluate({});
    assert(rep.sf.max_nonconvex_terms == 4 && rep.clearing_error_pct == 10.0);
    return 0;
}
