#pragma once

#include <phainein/stein_shrinkage_james_stein.hpp>

namespace economics::james_stein_portfolio_shrinkage {

struct PortfolioShrinkageConfig {
    std::size_t num_assets_p = 10;
    double estimation_sigma = 1.0;
    double true_alpha_norm = 2.0;
    double sample_alpha_norm = 3.5;
};

struct PortfolioShrinkageReport {
    phainein::stein_shrinkage_james_stein::JamesSteinResult stein;
    double mse_reduction_pct = 0.0;
};

inline PortfolioShrinkageReport evaluate(const PortfolioShrinkageConfig& cfg) {
    phainein::stein_shrinkage_james_stein::JamesSteinConfig c{
        cfg.num_assets_p, cfg.estimation_sigma, cfg.true_alpha_norm, cfg.sample_alpha_norm};
    PortfolioShrinkageReport rep;
    rep.stein = phainein::stein_shrinkage_james_stein::analyze(c);
    rep.mse_reduction_pct = 100.0 * rep.stein.risk_saving / std::max(1e-12, rep.stein.risk_mle);
    return rep;
}

} // namespace economics::james_stein_portfolio_shrinkage
