#pragma once
#include <phainein/arrow_pratt_risk_aversion.hpp>
namespace economics::certainty_equivalent_crra {
struct HouseholdRiskConfig {
    double wealth_w = 100.0;
    double shock_sigma = 20.0;
    double crra_gamma = 2.0;
};
struct HouseholdRiskReport {
    phainein::arrow_pratt_risk_aversion::ArrowPrattResult ap;
    double premium_pct_wealth = 0.0;
};
inline HouseholdRiskReport evaluate(const HouseholdRiskConfig& cfg) {
    HouseholdRiskReport rep;
    rep.ap = phainein::arrow_pratt_risk_aversion::analyze({cfg.wealth_w, cfg.shock_sigma, cfg.crra_gamma});
    rep.premium_pct_wealth = 100.0 * rep.ap.exact_risk_premium / std::max(1e-9, cfg.wealth_w);
    return rep;
}
} // namespace economics::certainty_equivalent_crra
