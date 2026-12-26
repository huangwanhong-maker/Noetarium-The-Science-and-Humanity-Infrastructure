#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::merton_icapm_hjb {

struct MertonConfig {
    double expected_return_mu = 0.09;
    double risk_free_r = 0.03;
    double volatility_sigma = 0.20;
    double crra_gamma = 2.5;        // gamma > 0, gamma != 1
    double impatience_rho = 0.04;
    double initial_wealth = 100.0;
};

struct MertonSweepPoint {
    double gamma = 0.0;
    double risky_share = 0.0;
    double merton_cons_rate = 0.0;
};

struct MertonResult {
    double sharpe_ratio = 0.0;         // (mu - r) / sigma
    double optimal_risky_share = 0.0;  // (mu - r) / (gamma * sigma^2)
    double certainty_growth_g = 0.0;   // r + (mu - r)^2 / (2 * gamma * sigma^2)
    double optimal_cons_rate = 0.0;    // nu = rho/gamma + (1 - 1/gamma) * (r + (mu-r)^2/(2*gamma*sigma^2))
    double optimal_consumption = 0.0;  // nu * W
    double hjb_residual = 0.0;         // exact analytical cancellation = 0
    bool well_posed = false;           // nu > 0
    std::vector<MertonSweepPoint> gamma_sweep;
};

inline double merton_nu(double mu, double r, double sig, double gam, double rho) noexcept {
    const double excess = mu - r;
    const double sr2 = (excess * excess) / (sig * sig);
    return (rho / gam) + (1.0 - 1.0 / gam) * (r + 0.5 * sr2 / gam);
}

inline MertonResult analyze(const MertonConfig& cfg) {
    const double mu = cfg.expected_return_mu;
    const double r = cfg.risk_free_r;
    const double sig = std::max(0.05, cfg.volatility_sigma);
    const double gam = std::clamp(cfg.crra_gamma, 0.5, 10.0);
    const double rho = std::max(0.005, cfg.impatience_rho);
    const double W = std::max(1.0, cfg.initial_wealth);

    const double sr = (mu - r) / sig;
    const double pi_star = (mu - r) / (gam * sig * sig);
    const double nu = merton_nu(mu, r, sig, gam, rho);
    // Exact Merton HJB identity: gamma*nu + (1 - gamma)*(r + pi*(mu-r) - 0.5*gamma*pi^2*sigma^2) - rho == 0
    const double bracket = gam * nu + (1.0 - gam) * (r + pi_star * (mu - r) - 0.5 * gam * pi_star * pi_star * sig * sig) - rho;

    MertonResult out;
    out.sharpe_ratio = sr;
    out.optimal_risky_share = pi_star;
    out.certainty_growth_g = r + 0.5 * sr * sr / gam;
    out.optimal_cons_rate = nu;
    out.optimal_consumption = nu * W;
    out.hjb_residual = std::abs(bracket);
    out.well_posed = (nu > 0.0);

    const std::size_t M = 25;
    out.gamma_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double g = 1.0 + 7.0 * static_cast<double>(i) / static_cast<double>(M - 1);
        out.gamma_sweep.push_back({g, (mu - r) / (g * sig * sig), merton_nu(mu, r, sig, g, rho)});
    }
    return out;
}

} // namespace klimax::merton_icapm_hjb
