#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/merton_consumption_portfolio.hpp>
int main() {
    const auto rep = economics::merton_consumption_portfolio::evaluate({});
    assert(rep.merton.hjb_residual < 1e-12);
    return 0;
}
