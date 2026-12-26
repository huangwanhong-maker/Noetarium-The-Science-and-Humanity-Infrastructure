#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::stein_shrinkage_james_stein {

struct JamesSteinConfig {
    std::size_t dim_p = 8;        // p >= 3 for strict global Stein dominance
    double sigma = 1.0;           // observation noise sigma > 0
    double theta_norm = 2.0;      // true signal ||theta|| >= 0
    double sample_norm = 3.2;     // observed ||y|| > 0 for SURE
};

struct SteinRiskPoint {
    double theta_norm = 0.0;
    double risk_mle = 0.0;
    double risk_js = 0.0;
    double risk_saving = 0.0;
};

struct JamesSteinResult {
    double risk_mle = 0.0;          // p * sigma^2
    double risk_js_exact = 0.0;     // exact Poisson series R(theta, JS) < p*sigma^2
    double risk_js_at_zero = 0.0;   // exact 2 * sigma^2
    double risk_saving = 0.0;       // risk_mle - risk_js_exact > 0
    double shrinkage_factor = 0.0;  // 1 - (p-2)*sigma^2 / ||y||^2
    double positive_part_factor = 0.0;
    double sure_estimate = 0.0;     // p*sigma^2 - (p-2)^2 * sigma^4 / ||y||^2
    bool strictly_dominates_mle = false;
    std::vector<SteinRiskPoint> risk_curve;
};

inline double exact_js_risk(std::size_t p, double sigma, double theta_norm) noexcept {
    const double s2 = sigma * sigma;
    const double dp = static_cast<double>(p);
    if (p <= 2) return dp * s2;
    const double lam = 0.5 * (theta_norm * theta_norm) / s2; // noncentrality parameter / 2
    // E[1 / (p - 2 + 2K)] for K ~ Poisson(lam)
    // Use numerically stable log-Poisson weights around mode k = floor(lam)
    const double exp_inv = [&]() {
        if (lam < 1e-12) return 1.0 / (dp - 2.0);
        const std::size_t k_max = static_cast<std::size_t>(std::ceil(lam + 12.0 * std::sqrt(lam) + 30.0));
        double sum = 0.0;
        const double log_lam = std::log(lam);
        double log_fact = 0.0;
        for (std::size_t k = 0; k <= k_max; ++k) {
            if (k > 0) log_fact += std::log(static_cast<double>(k));
            const double log_pk = -lam + static_cast<double>(k) * log_lam - log_fact;
            if (log_pk > -700.0) {
                sum += std::exp(log_pk) / (dp - 2.0 + 2.0 * static_cast<double>(k));
            }
        }
        return sum;
    }();
    return dp * s2 - (dp - 2.0) * (dp - 2.0) * s2 * exp_inv;
}

inline JamesSteinResult analyze(const JamesSteinConfig& cfg) {
    const std::size_t p = std::clamp<std::size_t>(cfg.dim_p, 3, 64);
    const double sigma = std::max(0.05, cfg.sigma);
    const double s2 = sigma * sigma;
    const double tnorm = std::max(0.0, cfg.theta_norm);
    const double ynorm = std::max(0.1, cfg.sample_norm);
    const double dp = static_cast<double>(p);

    JamesSteinResult out;
    out.risk_mle = dp * s2;
    out.risk_js_exact = exact_js_risk(p, sigma, tnorm);
    out.risk_js_at_zero = 2.0 * s2;
    out.risk_saving = out.risk_mle - out.risk_js_exact;
    out.shrinkage_factor = 1.0 - (dp - 2.0) * s2 / (ynorm * ynorm);
    out.positive_part_factor = std::max(0.0, out.shrinkage_factor);
    out.sure_estimate = out.risk_mle - (dp - 2.0) * (dp - 2.0) * s2 * s2 / (ynorm * ynorm);
    out.strictly_dominates_mle = (out.risk_js_exact < out.risk_mle) && (out.sure_estimate < out.risk_mle);

    const std::size_t M = 32;
    out.risk_curve.reserve(M);
    const double t_max = std::max(6.0, 2.0 * tnorm);
    for (std::size_t i = 0; i < M; ++i) {
        const double tn = t_max * static_cast<double>(i) / static_cast<double>(M - 1);
        const double rjs = exact_js_risk(p, sigma, tn);
        out.risk_curve.push_back({tn, out.risk_mle, rjs, out.risk_mle - rjs});
    }
    return out;
}

} // namespace phainein::stein_shrinkage_james_stein
