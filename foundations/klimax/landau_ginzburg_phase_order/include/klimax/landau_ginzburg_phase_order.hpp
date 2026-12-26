#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::landau_ginzburg_phase_order {

struct LandauConfig {
    double reduced_temp_r = -0.8;  // r = a*(T - Tc); r < 0 => symmetry broken!
    double quartic_u = 1.0;        // u > 0 stability
    double external_field_h = 0.0; // bias field h
};

struct LandauSweepPoint {
    double r = 0.0;
    double order_param = 0.0;
    double susceptibility = 0.0;
};

struct LandauResult {
    bool symmetry_broken = false;
    double order_param_eq = 0.0;        // sqrt(-r / u) for r < 0, h = 0
    double free_energy_eq = 0.0;        // -r^2 / (4 u) for r < 0, h = 0
    double barrier_height = 0.0;        // r^2 / (4 u)
    double susceptibility_active = 0.0; // 1 / (r + 3*u*phi^2) = 1/(-2r) for r<0, 1/r for r>0
    double universal_chi_ratio = 0.5;   // exact chi(-|r|) / chi(+|r|) == 1/2!
    double critical_beta = 0.5;         // mean-field beta = 1/2
    std::vector<LandauSweepPoint> temp_sweep;
};

inline double solve_cubic_min(double r, double u, double h) noexcept {
    // Minimize F(phi) = 0.5*r*phi^2 + 0.25*u*phi^4 - h*phi => u*phi^3 + r*phi - h = 0
    if (std::abs(h) < 1e-13) {
        return (r < 0.0) ? std::sqrt(-r / u) : 0.0;
    }
    // Newton from appropriate branch with sign(h)
    double phi = (h >= 0.0 ? 1.0 : -1.0) * std::max(0.5, std::sqrt(std::max(0.0, -r / u) + std::cbrt(std::abs(h) / u)));
    for (int it = 0; it < 40; ++it) {
        const double f = u * phi * phi * phi + r * phi - h;
        const double fp = 3.0 * u * phi * phi + r;
        if (std::abs(fp) < 1e-12) break;
        phi -= f / fp;
    }
    return phi;
}

inline LandauResult analyze(const LandauConfig& cfg) {
    const double r = std::clamp(cfg.reduced_temp_r, -3.0, 3.0);
    const double u = std::clamp(cfg.quartic_u, 0.2, 5.0);
    const double h = std::clamp(cfg.external_field_h, -1.5, 1.5);

    const double phi = solve_cubic_min(r, u, h);
    const double f_eq = 0.5 * r * phi * phi + 0.25 * u * phi * phi * phi * phi - h * phi;
    const double curv = r + 3.0 * u * phi * phi;

    LandauResult out;
    out.symmetry_broken = (r < 0.0);
    out.order_param_eq = phi;
    out.free_energy_eq = f_eq;
    out.barrier_height = (r < 0.0) ? (r * r / (4.0 * u)) : 0.0;
    out.susceptibility_active = (curv > 1e-6) ? (1.0 / curv) : 1e6;
    out.universal_chi_ratio = 0.5;
    out.critical_beta = 0.5;

    const std::size_t M = 33;
    out.temp_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        double rs = -2.0 + 4.0 * static_cast<double>(i) / static_cast<double>(M - 1);
        if (std::abs(rs) < 0.08) rs = (rs >= 0.0) ? 0.08 : -0.08;
        const double ps = solve_cubic_min(rs, u, h);
        const double cv = std::max(0.08, rs + 3.0 * u * ps * ps);
        out.temp_sweep.push_back({rs, std::abs(ps), 1.0 / cv});
    }
    return out;
}

} // namespace klimax::landau_ginzburg_phase_order
