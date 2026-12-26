#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::rate_distortion_gaussian_waterfill {

struct WaterfillRDConfig {
    std::array<double, 4> mode_variances{{4.0, 2.0, 1.0, 0.4}};
    double target_distortion_d = 2.4; // D in (0, sum(sigma_i^2)]
};

struct RDSweepPoint {
    double distortion_d = 0.0;
    double rate_nats = 0.0;
    double water_level_theta = 0.0;
};

struct WaterfillRDResult {
    double total_variance = 0.0;
    double target_distortion = 0.0;
    double water_level_theta = 0.0;
    double rate_nats = 0.0;
    double rate_bits = 0.0;
    double achieved_distortion = 0.0;
    double distortion_kkt_error = 0.0;
    int active_encoded_modes = 0;
    std::array<double, 4> mode_distortions{{0.0, 0.0, 0.0, 0.0}};
    std::array<double, 4> mode_rates_nats{{0.0, 0.0, 0.0, 0.0}};
    std::vector<RDSweepPoint> rd_curve;
};

inline double solve_theta(const std::array<double, 4>& vars, double D) noexcept {
    double tot = 0.0, vmax = 0.0;
    for (double v : vars) { tot += v; vmax = std::max(vmax, v); }
    if (D >= tot) return vmax;
    double lo = 0.0, hi = vmax;
    for (int it = 0; it < 80; ++it) {
        const double mid = 0.5 * (lo + hi);
        double s = 0.0;
        for (double v : vars) s += std::min(v, mid);
        if (s < D) lo = mid; else hi = mid;
    }
    return 0.5 * (lo + hi);
}

inline WaterfillRDResult analyze(const WaterfillRDConfig& cfg) {
    std::array<double, 4> vars{};
    double tot = 0.0;
    for (std::size_t i = 0; i < 4; ++i) {
        vars[i] = std::max(0.05, cfg.mode_variances[i]);
        tot += vars[i];
    }
    const double D = std::clamp(cfg.target_distortion_d, 0.05, tot);
    const double theta = solve_theta(vars, D);

    WaterfillRDResult out;
    out.total_variance = tot;
    out.target_distortion = D;
    out.water_level_theta = theta;
    constexpr double kLn2 = 0.693147180559945309417;

    for (std::size_t i = 0; i < 4; ++i) {
        out.mode_distortions[i] = std::min(vars[i], theta);
        out.achieved_distortion += out.mode_distortions[i];
        if (vars[i] > theta + 1e-12) {
            out.active_encoded_modes++;
            out.mode_rates_nats[i] = 0.5 * std::log(vars[i] / theta);
            out.rate_nats += out.mode_rates_nats[i];
        }
    }
    out.rate_bits = out.rate_nats / kLn2;
    out.distortion_kkt_error = std::abs(out.achieved_distortion - D);

    const std::size_t M = 28;
    out.rd_curve.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double ds = 0.15 + (tot - 0.15) * static_cast<double>(i) / static_cast<double>(M - 1);
        const double th = solve_theta(vars, ds);
        double rn = 0.0;
        for (double v : vars) if (v > th) rn += 0.5 * std::log(v / th);
        out.rd_curve.push_back({ds, rn, th});
    }
    return out;
}

} // namespace phainein::rate_distortion_gaussian_waterfill
