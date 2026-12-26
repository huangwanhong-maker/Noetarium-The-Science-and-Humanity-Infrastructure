#pragma once

#include <phainein/fisher_rao_cramer_rao_bound.hpp>

namespace economics::fisher_efficiency_macro_est {

struct MacroEstimatorConfig {
    double base_mean = 0.0;
    double base_vol = 1.0;
    double regime_mean = 1.2;
    double regime_vol = 1.6;
    std::size_t quarters_n = 25;
};

struct MacroEstimatorReport {
    phainein::fisher_rao_cramer_rao_bound::FisherRaoResult fr;
    double crlb_std_error = 0.0;
};

inline MacroEstimatorReport evaluate(const MacroEstimatorConfig& cfg) {
    phainein::fisher_rao_cramer_rao_bound::FisherRaoConfig c{
        cfg.base_mean, cfg.base_vol, cfg.regime_mean, cfg.regime_vol, cfg.quarters_n};
    MacroEstimatorReport rep;
    rep.fr = phainein::fisher_rao_cramer_rao_bound::analyze(c);
    rep.crlb_std_error = std::sqrt(rep.fr.crlb_mean_var);
    return rep;
}

} // namespace economics::fisher_efficiency_macro_est
