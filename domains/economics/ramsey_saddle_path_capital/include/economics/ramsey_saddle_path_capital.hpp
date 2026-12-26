#pragma once

#include <klimax/ramsey_cass_koopmans_saddle.hpp>

namespace economics::ramsey_saddle_path_capital {

struct MacroGrowthConfig {
    double capital_share_alpha = 0.35;
    double productivity_a = 1.0;
    double depreciation_delta = 0.06;
    double patience_rho = 0.04;
    double risk_aversion_theta = 2.0;
};

struct MacroGrowthReport {
    klimax::ramsey_cass_koopmans_saddle::RamseyResult rck;
    double convergence_half_life = 0.0;
};

inline MacroGrowthReport evaluate(const MacroGrowthConfig& cfg) {
    klimax::ramsey_cass_koopmans_saddle::RamseyConfig c{
        cfg.capital_share_alpha, cfg.productivity_a, cfg.depreciation_delta,
        cfg.patience_rho, cfg.risk_aversion_theta};
    MacroGrowthReport rep;
    rep.rck = klimax::ramsey_cass_koopmans_saddle::analyze(c);
    rep.convergence_half_life = std::log(2.0) / std::max(1e-9, -rep.rck.lambda_stable);
    return rep;
}

} // namespace economics::ramsey_saddle_path_capital
