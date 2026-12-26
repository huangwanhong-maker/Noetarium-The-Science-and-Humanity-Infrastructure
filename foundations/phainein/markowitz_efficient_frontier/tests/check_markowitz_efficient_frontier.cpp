#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "phainein/markowitz_efficient_frontier.hpp"

int main() {
    phainein::Markowitz2AssetParams p{};
    p.mu1 = 0.08;
    p.mu2 = 0.14;
    p.sigma1 = 0.12;
    p.sigma2 = 0.24;
    p.rho = 0.20;
    p.risk_free_rate = 0.03;
    p.target_return = 0.11;

    const auto r = phainein::solve_markowitz_2asset(p);
    assert(r.merton_A > 0.0);
    assert(r.merton_Delta > 0.0);
    assert(std::abs(r.w_gmv_1 + r.w_gmv_2 - 1.0) < 1e-12);
    assert(std::abs(r.w_tan_1 + r.w_tan_2 - 1.0) < 1e-12);
    assert(std::abs(r.target_w1 + r.target_w2 - 1.0) < 1e-12);
    assert(r.hyperbola_residual < 1e-12);
    assert(r.tangency_kkt_residual < 1e-12);
    assert(r.gmv_dominates_individuals);
    assert(r.sigma_gmv < p.sigma1);

    // Exact GMV weight check: (0.0576 - 0.2*0.12*0.24) / (0.0144 + 0.0576 - 2*0.2*0.12*0.24)
    // = (0.0576 - 0.00576) / (0.072 - 0.01152) = 0.05184 / 0.06048 = 6/7
    assert(std::abs(r.w_gmv_1 - (6.0 / 7.0)) < 1e-12);
    assert(std::abs(r.w_gmv_2 - (1.0 / 7.0)) < 1e-12);

    // Max Sharpe strictly dominates each single asset's Sharpe ratio
    const double s1 = (p.mu1 - p.risk_free_rate) / p.sigma1;
    const double s2 = (p.mu2 - p.risk_free_rate) / p.sigma2;
    assert(r.max_sharpe > s1);
    assert(r.max_sharpe > s2);
    return 0;
}
