#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::spectral_heat_kernel_signature {

inline constexpr double kPi = 3.14159265358979323846;

struct HeatKernelConfig {
    std::size_t nodes_n = 10;   // n >= 4
    double diffusion_t = 0.45;  // t > 0
};

struct HeatSweepPoint {
    double t = 0.0;
    double hks_hub = 0.0;
    double hks_leaf = 0.0;
    double hks_cycle = 0.0;
};

struct HeatKernelResult {
    double hks_star_hub = 0.0;
    double hks_star_leaf = 0.0;
    double hks_cycle_node = 0.0;
    double star_heat_trace = 0.0;
    double cycle_heat_trace = 0.0;
    double trace_identity_error = 0.0;
    double diffusion_dist_sq_hub_leaf = 0.0;
    double hub_diffusion_advantage = 0.0; // hks_leaf - hks_hub > 0
    std::vector<HeatSweepPoint> time_sweep;
};

inline double cycle_trace(std::size_t n, double t) noexcept {
    double z = 0.0;
    for (std::size_t k = 0; k < n; ++k) {
        const double lam = 2.0 * (1.0 - std::cos(2.0 * kPi * static_cast<double>(k) / static_cast<double>(n)));
        z += std::exp(-t * lam);
    }
    return z;
}

inline HeatKernelResult analyze(const HeatKernelConfig& cfg) {
    const std::size_t n = std::clamp<std::size_t>(cfg.nodes_n, 4, 64);
    const double dn = static_cast<double>(n);
    const double t = std::clamp(cfg.diffusion_t, 0.02, 4.0);

    auto eval_t = [&](double tau) {
        const double e_nt = std::exp(-dn * tau);
        const double e_t = std::exp(-tau);
        const double hh = (1.0 + (dn - 1.0) * e_nt) / dn;
        const double hl = 1.0 / dn + ((dn - 2.0) / (dn - 1.0)) * e_t + e_nt / (dn * (dn - 1.0));
        const double zc = cycle_trace(n, tau);
        return std::array<double, 4>{{hh, hl, zc / dn, zc}};
    };

    const auto cur = eval_t(t);
    HeatKernelResult out;
    out.hks_star_hub = cur[0];
    out.hks_star_leaf = cur[1];
    out.hks_cycle_node = cur[2];
    out.star_heat_trace = 1.0 + (dn - 2.0) * std::exp(-t) + std::exp(-dn * t);
    out.cycle_heat_trace = cur[3];
    out.trace_identity_error = std::abs((out.hks_star_hub + (dn - 1.0) * out.hks_star_leaf) - out.star_heat_trace);
    out.diffusion_dist_sq_hub_leaf = (dn / (dn - 1.0)) * std::exp(-2.0 * dn * t) +
                                     ((dn - 2.0) / (dn - 1.0)) * std::exp(-2.0 * t);
    out.hub_diffusion_advantage = out.hks_star_leaf - out.hks_star_hub;

    const std::size_t M = 32;
    out.time_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double ts = 0.05 + 2.45 * static_cast<double>(i) / static_cast<double>(M - 1);
        const auto v = eval_t(ts);
        out.time_sweep.push_back({ts, v[0], v[1], v[2]});
    }
    return out;
}

} // namespace ploke::spectral_heat_kernel_signature
