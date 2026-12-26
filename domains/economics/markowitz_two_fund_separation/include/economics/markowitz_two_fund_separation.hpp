#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "phainein/markowitz_efficient_frontier.hpp"

namespace economics {

struct MarkowitzTwoFundInput {
    double mu1 = 0.08;
    double mu2 = 0.14;
    double sigma1 = 0.12;
    double sigma2 = 0.24;
    double rho = 0.20;
    double risk_free_rate = 0.03;
    double target_return = 0.11;
};

struct MarkowitzTwoFundResult {
    double w_gmv_1 = 0.0;
    double mu_gmv = 0.0;
    double sigma_gmv = 0.0;
    double w_tan_1 = 0.0;
    double mu_tan = 0.0;
    double sigma_tan = 0.0;
    double max_sharpe_ratio = 0.0;
    double target_w1 = 0.0;
    double target_sigma = 0.0;
    double cml_sigma_at_target = 0.0;
    double cml_risk_reduction = 0.0;
    double cml_risky_weight = 0.0;
    double two_fund_alpha = 0.0;
    double hyperbola_residual = 0.0;
    double kkt_residual = 0.0;
    bool gmv_dominates_assets = false;
    std::array<double, 9> frontier_sigma{};
    std::array<double, 9> frontier_mu{};
};

[[nodiscard]] inline MarkowitzTwoFundResult evaluate_markowitz_two_fund(
    const MarkowitzTwoFundInput& in) noexcept {
    const auto mk = phainein::solve_markowitz_2asset(phainein::Markowitz2AssetParams{
        in.mu1, in.mu2, in.sigma1, in.sigma2, in.rho, in.risk_free_rate, in.target_return});

    MarkowitzTwoFundResult out{};
    out.w_gmv_1 = mk.w_gmv_1;
    out.mu_gmv = mk.mu_gmv;
    out.sigma_gmv = mk.sigma_gmv;
    out.w_tan_1 = mk.w_tan_1;
    out.mu_tan = mk.mu_tan;
    out.sigma_tan = mk.sigma_tan;
    out.max_sharpe_ratio = mk.max_sharpe;
    out.target_w1 = mk.target_w1;
    out.target_sigma = mk.target_sigma;
    out.two_fund_alpha = mk.two_fund_alpha;
    out.hyperbola_residual = mk.hyperbola_residual;
    out.kkt_residual = mk.tangency_kkt_residual;
    out.gmv_dominates_assets = mk.gmv_dominates_individuals;
    out.frontier_sigma = mk.frontier_sigma;
    out.frontier_mu = mk.frontier_mu;

    // Capital Market Line (risk-free + tangency fund) achieving target_return
    const double excess_tan = mk.mu_tan - in.risk_free_rate;
    if (std::abs(excess_tan) > 1e-12) {
        out.cml_risky_weight = (in.target_return - in.risk_free_rate) / excess_tan;
        out.cml_sigma_at_target = std::abs(out.cml_risky_weight) * mk.sigma_tan;
    } else {
        out.cml_risky_weight = 1.0;
        out.cml_sigma_at_target = mk.target_sigma;
    }
    out.cml_risk_reduction = out.target_sigma - out.cml_sigma_at_target;
    return out;
}

}  // namespace economics
