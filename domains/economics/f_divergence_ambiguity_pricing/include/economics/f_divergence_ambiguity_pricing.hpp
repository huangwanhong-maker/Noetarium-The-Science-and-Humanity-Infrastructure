#pragma once

#include <phainein/f_divergence_variational_dual.hpp>

namespace economics::f_divergence_ambiguity_pricing {

struct AmbiguityPricingConfig {
    double stress_shift = 0.20;       // shift probability mass toward crash state 0
    double risk_aversion_theta = 2.0; // Hansen-Sargent multiplier
    double crash_loss = 10.0;
};

struct AmbiguityPricingReport {
    phainein::f_divergence_variational_dual::FDivergenceResult div;
    double robust_kl_penalty = 0.0;
    double robust_chi2_penalty = 0.0;
};

inline AmbiguityPricingReport evaluate(const AmbiguityPricingConfig& cfg) {
    const double s = std::clamp(cfg.stress_shift, 0.0, 0.65);
    phainein::f_divergence_variational_dual::FDivergenceConfig c;
    c.q_raw = {{0.25, 0.25, 0.25, 0.25}};
    c.p_raw = {{0.25 + s, 0.25 - s / 3.0, 0.25 - s / 3.0, 0.25 - s / 3.0}};
    AmbiguityPricingReport rep;
    rep.div = phainein::f_divergence_variational_dual::analyze(c);
    const double th = std::max(0.1, cfg.risk_aversion_theta);
    rep.robust_kl_penalty = th * rep.div.kl_primal * cfg.crash_loss;
    rep.robust_chi2_penalty = th * rep.div.chi2_primal * cfg.crash_loss;
    return rep;
}

} // namespace economics::f_divergence_ambiguity_pricing
