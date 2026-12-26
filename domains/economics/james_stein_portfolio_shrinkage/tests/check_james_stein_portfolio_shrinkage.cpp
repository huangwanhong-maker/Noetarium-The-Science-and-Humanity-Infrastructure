#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/james_stein_portfolio_shrinkage.hpp>

int main() {
    economics::james_stein_portfolio_shrinkage::PortfolioShrinkageConfig cfg;
    const auto rep = economics::james_stein_portfolio_shrinkage::evaluate(cfg);
    assert(rep.stein.strictly_dominates_mle);
    assert(rep.mse_reduction_pct > 20.0);
    return 0;
}
