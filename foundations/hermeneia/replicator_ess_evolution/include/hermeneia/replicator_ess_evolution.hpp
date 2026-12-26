#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::replicator_ess_evolution {

struct ReplicatorConfig {
    double resource_value_v = 4.0;   // V > 0
    double conflict_cost_c = 10.0;   // C > V for interior mixed ESS
    double initial_hawk_p0 = 0.12;   // p0 in (0, 1)
    double horizon_t = 6.0;          // integration horizon
    std::size_t steps = 40;          // RK4 steps
};

struct ReplicatorTrajectoryPoint {
    double t = 0.0;
    double p_hawk = 0.0;
    double kl_lyapunov = 0.0;
    double dkl_dt = 0.0;
};

struct ReplicatorResult {
    double ess_hawk_share = 0.0;      // p* = min(1, V/C)
    double ess_mean_payoff = 0.0;     // V(C-V)/(2C) for C > V
    double initial_kl = 0.0;
    double final_kl = 0.0;
    double final_hawk_share = 0.0;
    double exact_dkl_dt_0 = 0.0;      // -(C/2)*(p0 - p*)^2
    double rps_conserved_volume = 0.0; // x1*x2*x3 = 1/27 at Nash (1/3,1/3,1/3)
    bool interior_ess = false;
    std::vector<ReplicatorTrajectoryPoint> trajectory;
};

inline double kl_bernoulli(double p_star, double p) noexcept {
    const double ps = std::clamp(p_star, 1e-9, 1.0 - 1e-9);
    const double q = std::clamp(p, 1e-9, 1.0 - 1e-9);
    return ps * std::log(ps / q) + (1.0 - ps) * std::log((1.0 - ps) / (1.0 - q));
}

inline ReplicatorResult analyze(const ReplicatorConfig& cfg) {
    const double V = std::max(0.1, cfg.resource_value_v);
    const double C = std::max(0.1, cfg.conflict_cost_c);
    const double p0 = std::clamp(cfg.initial_hawk_p0, 0.02, 0.98);
    const double T = std::clamp(cfg.horizon_t, 0.5, 25.0);
    const std::size_t N = std::clamp<std::size_t>(cfg.steps, 10, 120);

    ReplicatorResult out;
    out.interior_ess = (C > V);
    out.ess_hawk_share = out.interior_ess ? (V / C) : 1.0;
    out.ess_mean_payoff = out.interior_ess ? (0.5 * V * (C - V) / C) : (0.5 * (V - C));
    out.rps_conserved_volume = 1.0 / 27.0;

    auto rhs = [&](double p) noexcept {
        return 0.5 * p * (1.0 - p) * (V - C * p);
    };

    const double dt = T / static_cast<double>(N);
    double p = p0;
    out.initial_kl = out.interior_ess ? kl_bernoulli(out.ess_hawk_share, p0) : 0.0;
    out.exact_dkl_dt_0 = out.interior_ess ? (-0.5 * C * (p0 - out.ess_hawk_share) * (p0 - out.ess_hawk_share)) : 0.0;

    out.trajectory.reserve(N + 1);
    for (std::size_t i = 0; i <= N; ++i) {
        const double t = dt * static_cast<double>(i);
        const double kl = out.interior_ess ? kl_bernoulli(out.ess_hawk_share, p) : 0.0;
        const double dkl = out.interior_ess ? (-0.5 * C * (p - out.ess_hawk_share) * (p - out.ess_hawk_share)) : 0.0;
        out.trajectory.push_back({t, p, kl, dkl});
        if (i < N) {
            const double k1 = rhs(p);
            const double k2 = rhs(std::clamp(p + 0.5 * dt * k1, 1e-9, 1.0 - 1e-9));
            const double k3 = rhs(std::clamp(p + 0.5 * dt * k2, 1e-9, 1.0 - 1e-9));
            const double k4 = rhs(std::clamp(p + dt * k3, 1e-9, 1.0 - 1e-9));
            p = std::clamp(p + (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4), 1e-9, 1.0 - 1e-9);
        }
    }
    out.final_hawk_share = out.trajectory.back().p_hawk;
    out.final_kl = out.trajectory.back().kl_lyapunov;
    return out;
}

} // namespace hermeneia::replicator_ess_evolution
