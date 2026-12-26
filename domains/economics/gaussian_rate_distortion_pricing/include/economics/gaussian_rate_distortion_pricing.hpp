#pragma once

#include <phainein/rate_distortion_gaussian_waterfill.hpp>

namespace economics::gaussian_rate_distortion_pricing {

struct FactorAttentionConfig {
    double var_macro = 4.0;
    double var_sector = 2.0;
    double var_credit = 1.0;
    double var_idiosyncratic = 0.4;
    double target_tracking_mse = 2.8;
};

struct FactorAttentionReport {
    phainein::rate_distortion_gaussian_waterfill::WaterfillRDResult rd;
    double variance_explained_pct = 0.0;
};

inline FactorAttentionReport evaluate(const FactorAttentionConfig& cfg) {
    phainein::rate_distortion_gaussian_waterfill::WaterfillRDConfig c{
        {{cfg.var_macro, cfg.var_sector, cfg.var_credit, cfg.var_idiosyncratic}},
        cfg.target_tracking_mse};
    FactorAttentionReport rep;
    rep.rd = phainein::rate_distortion_gaussian_waterfill::analyze(c);
    rep.variance_explained_pct = 100.0 * (1.0 - rep.rd.achieved_distortion / std::max(1e-12, rep.rd.total_variance));
    return rep;
}

} // namespace economics::gaussian_rate_distortion_pricing
