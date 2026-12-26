#pragma once
#include <klimax/merton_icapm_hjb.hpp>
namespace economics::merton_consumption_portfolio {
struct PortfolioHJBConfig {
    double equity_return = 0.09;
    double bond_yield = 0.03;
    double equity_vol = 0.20;
    double risk_aversion_gamma = 2.5;
    double discount_rho = 0.04;
    double wealth_w = 100.0;
};
struct PortfolioHJBReport {
    klimax::merton_icapm_hjb::MertonResult merton;
    double bond_share = 0.0;
};
inline PortfolioHJBReport evaluate(const PortfolioHJBConfig& cfg) {
    PortfolioHJBReport rep;
    rep.merton = klimax::merton_icapm_hjb::analyze({cfg.equity_return, cfg.bond_yield, cfg.equity_vol, cfg.risk_aversion_gamma, cfg.discount_rho, cfg.wealth_w});
    rep.bond_share = 1.0 - rep.merton.optimal_risky_share;
    return rep;
}
} // namespace economics::merton_consumption_portfolio
