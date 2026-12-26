#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::fisher_rao_cramer_rao_bound {

struct FisherRaoConfig {
    double mu1 = 0.0;
    double sigma1 = 1.0;
    double mu2 = 1.2;
    double sigma2 = 1.6;
    std::size_t sample_size_n = 25;
};

struct FisherSweepPoint {
    double mu_shift = 0.0;
    double fisher_rao_dist = 0.0;
    double kl_sym_root = 0.0;
};

struct FisherRaoResult {
    double fisher_info_mu = 0.0;        // 1 / sigma1^2
    double fisher_info_sigma = 0.0;     // 2 / sigma1^2
    double crlb_mean_var = 0.0;         // sigma1^2 / n
    double crlb_sigma_var = 0.0;        // sigma1^2 / (2 * n)
    double sample_median_var = 0.0;     // (pi/2) * sigma1^2 / n (asymptotic efficiency = 2/pi)
    double asymptotic_eff_median = 0.0; // 2 / pi
    double fisher_rao_geodesic = 0.0;   // sqrt(2)*acosh(1 + ((mu1-mu2)^2 + 2*(s1-s2)^2)/(4*s1*s2))
    double pure_scale_geodesic = 0.0;   // sqrt(2)*|ln(s1/s2)|
    double kl_forward = 0.0;
    std::vector<FisherSweepPoint> geodesic_sweep;
};

inline double fr_dist(double m1, double s1, double m2, double s2) noexcept {
    const double dm = m1 - m2;
    const double ds = s1 - s2;
    const double arg = 1.0 + (dm * dm + 2.0 * ds * ds) / (4.0 * s1 * s2);
    return std::sqrt(2.0) * std::acosh(std::max(1.0, arg));
}

inline FisherRaoResult analyze(const FisherRaoConfig& cfg) {
    const double s1 = std::max(0.1, cfg.sigma1);
    const double s2 = std::max(0.1, cfg.sigma2);
    const double n = static_cast<double>(std::clamp<std::size_t>(cfg.sample_size_n, 2, 10000));
    constexpr double kPi = 3.14159265358979323846;

    FisherRaoResult out;
    out.fisher_info_mu = 1.0 / (s1 * s1);
    out.fisher_info_sigma = 2.0 / (s1 * s1);
    out.crlb_mean_var = (s1 * s1) / n;
    out.crlb_sigma_var = (s1 * s1) / (2.0 * n);
    out.sample_median_var = 0.5 * kPi * out.crlb_mean_var;
    out.asymptotic_eff_median = 2.0 / kPi;
    out.fisher_rao_geodesic = fr_dist(cfg.mu1, s1, cfg.mu2, s2);
    out.pure_scale_geodesic = std::sqrt(2.0) * std::abs(std::log(s1 / s2));
    const double dm = cfg.mu1 - cfg.mu2;
    out.kl_forward = std::log(s2 / s1) + (s1 * s1 + dm * dm) / (2.0 * s2 * s2) - 0.5;

    const std::size_t M = 29;
    out.geodesic_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double dmu = 4.0 * static_cast<double>(i) / static_cast<double>(M - 1);
        const double dfr = fr_dist(0.0, s1, dmu, s2);
        const double kl12 = std::log(s2 / s1) + (s1 * s1 + dmu * dmu) / (2.0 * s2 * s2) - 0.5;
        const double kl21 = std::log(s1 / s2) + (s2 * s2 + dmu * dmu) / (2.0 * s1 * s1) - 0.5;
        out.geodesic_sweep.push_back({dmu, dfr, std::sqrt(std::max(0.0, 0.5 * (kl12 + kl21)))});
    }
    return out;
}

} // namespace phainein::fisher_rao_cramer_rao_bound
