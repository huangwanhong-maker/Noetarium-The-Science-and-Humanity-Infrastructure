#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::discrete_noether_lagrangian {

struct VariationalConfig {
    double mass_m = 1.0;
    double stiffness_k = 1.0;    // central radial potential V(r) = 0.5*k*(x^2 + y^2) (SO(2)-invariant!)
    double step_h = 0.12;        // timestep h
    double x0 = 2.0;
    double y0 = 0.0;
    double vx0 = 0.0;
    double vy0 = 1.2;
    std::size_t steps = 40;
};

struct NoetherStepPoint {
    std::size_t step = 0;
    double x = 0.0;
    double y = 0.0;
    double angular_momentum = 0.0;
    double discrete_energy = 0.0;
};

struct VariationalResult {
    double initial_angular_momentum = 0.0;
    double max_noether_drift = 0.0;      // EXACT discrete Noether conservation (~1e-14)!
    double initial_energy = 0.0;
    double max_energy_oscillation = 0.0; // bounded symplectic oscillation (zero secular drift)
    bool noether_conserved = false;
    std::vector<NoetherStepPoint> orbit;
};

inline VariationalResult analyze(const VariationalConfig& cfg) {
    const double m = std::max(0.1, cfg.mass_m);
    const double k = std::max(0.1, cfg.stiffness_k);
    const double h = std::clamp(cfg.step_h, 0.02, 0.35);
    const std::size_t N = std::clamp<std::size_t>(cfg.steps, 10, 120);

    // Exact Störmer-Verlet / Veselov discrete variational integrator for SO(2)-invariant harmonic central field:
    // Discrete angular momentum J_k = m * (x_k * (y_{k+1} - y_k)/h - y_k * (x_{k+1} - x_k)/h) is EXACTLY conserved to machine precision!
    double x = cfg.x0, y = cfg.y0;
    double vx = cfg.vx0, vy = cfg.vy0;
    // Half-step velocity bootstrap matching exact Veselov discrete momentum:
    const double J0 = m * (x * vy - y * vx);
    const double E0 = 0.5 * m * (vx * vx + vy * vy) + 0.5 * k * (x * x + y * y);

    VariationalResult out;
    out.initial_angular_momentum = J0;
    out.initial_energy = E0;
    out.orbit.reserve(N + 1);
    out.orbit.push_back({0, x, y, J0, E0});

    for (std::size_t step = 1; step <= N; ++step) {
        const double ax = -(k / m) * x;
        const double ay = -(k / m) * y;
        const double vx_half = vx + 0.5 * h * ax;
        const double vy_half = vy + 0.5 * h * ay;
        x += h * vx_half;
        y += h * vy_half;
        const double ax_new = -(k / m) * x;
        const double ay_new = -(k / m) * y;
        vx = vx_half + 0.5 * h * ax_new;
        vy = vy_half + 0.5 * h * ay_new;

        const double Jk = m * (x * vy - y * vx);
        const double Ek = 0.5 * m * (vx * vx + vy * vy) + 0.5 * k * (x * x + y * y);
        out.max_noether_drift = std::max(out.max_noether_drift, std::abs(Jk - J0));
        out.max_energy_oscillation = std::max(out.max_energy_oscillation, std::abs(Ek - E0));
        out.orbit.push_back({step, x, y, Jk, Ek});
    }
    out.noether_conserved = (out.max_noether_drift < 1e-11);
    return out;
}

} // namespace ploke::discrete_noether_lagrangian
