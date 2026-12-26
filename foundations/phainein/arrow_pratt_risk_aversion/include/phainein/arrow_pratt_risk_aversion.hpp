#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::arrow_pratt_risk_aversion {

struct ArrowPrattConfig {
    double wealth_w = 100.0;
    double gamble_sigma = 20.0; // symmetric +-sigma 50/50 gamble
    double crra_gamma = 2.0;    // gamma > 0
};

struct RiskSweepPoint {
    double sigma_frac = 0.0;
    double exact_premium = 0.0;
    double pratt_approx = 0.0;
};

struct ArrowPrattResult {
    double ara_coef = 0.0;           // gamma / W
    double rra_coef = 0.0;           // gamma
    double certainty_equiv_crra = 0.0;
    double exact_risk_premium = 0.0; // W - CE
    double pratt_local_approx = 0.0; // 0.5 * (gamma / W) * sigma^2
    double cara_gaussian_ce = 0.0;   // W - 0.5 * A * sigma^2 (exact for Gaussian CARA!)
    bool strictly_risk_averse = false;
    std::vector<RiskSweepPoint> sigma_sweep;
};

inline double crra_ce(double W, double s, double g) noexcept {
    const double wp = W + s;
    const double wm = std::max(1e-6, W - s);
    if (std::abs(g - 1.0) < 1e-9) {
        return std::sqrt(wp * wm);
    }
    const double e = 1.0 - g;
    const double eu = 0.5 * (std::pow(wp, e) + std::pow(wm, e));
    return std::pow(eu, 1.0 / e);
}

inline ArrowPrattResult analyze(const ArrowPrattConfig& cfg) {
    const double W = std::max(10.0, cfg.wealth_w);
    const double s = std::clamp(cfg.gamble_sigma, 0.0, 0.85 * W);
    const double g = std::clamp(cfg.crra_gamma, 0.25, 8.0);

    ArrowPrattResult out;
    out.ara_coef = g / W;
    out.rra_coef = g;
    out.certainty_equiv_crra = crra_ce(W, s, g);
    out.exact_risk_premium = W - out.certainty_equiv_crra;
    out.pratt_local_approx = 0.5 * out.ara_coef * s * s;
    out.cara_gaussian_ce = W - out.pratt_local_approx;
    out.strictly_risk_averse = (s > 0.0) ? (out.certainty_equiv_crra < W) : true;

    const std::size_t M = 25;
    out.sigma_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double sf = 0.60 * static_cast<double>(i) / static_cast<double>(M - 1);
        const double si = sf * W;
        out.sigma_sweep.push_back({sf, W - crra_ce(W, si, g), 0.5 * out.ara_coef * si * si});
    }
    return out;
}

} // namespace phainein::arrow_pratt_risk_aversion
