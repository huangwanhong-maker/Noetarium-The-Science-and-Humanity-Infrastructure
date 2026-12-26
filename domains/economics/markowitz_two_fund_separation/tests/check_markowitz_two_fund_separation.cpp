#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "economics/markowitz_two_fund_separation.hpp"

int main() {
    economics::MarkowitzTwoFundInput in{};
    in.mu1 = 0.08;
    in.mu2 = 0.14;
    in.sigma1 = 0.12;
    in.sigma2 = 0.24;
    in.rho = 0.20;
    in.risk_free_rate = 0.03;
    in.target_return = 0.11;

    const auto r = economics::evaluate_markowitz_two_fund(in);
    assert(std::abs(r.w_gmv_1 - (6.0 / 7.0)) < 1e-12);
    assert(r.hyperbola_residual < 1e-12);
    assert(r.kkt_residual < 1e-12);
    assert(r.gmv_dominates_assets);
    // Capital Market Line strictly weakly dominates risky-only frontier at any target return
    assert(r.cml_risk_reduction >= -1e-12);
    assert(r.cml_sigma_at_target <= r.target_sigma + 1e-12);
    assert(r.max_sharpe_ratio > 0.5);
    return 0;
}
