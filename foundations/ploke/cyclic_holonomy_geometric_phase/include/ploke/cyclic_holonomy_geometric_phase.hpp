#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::cyclic_holonomy_geometric_phase {

inline constexpr double kPi = 3.14159265358979323846;

struct HolonomyConfig {
    double amp_a1 = 1.2;             // driving amplitude 1
    double amp_a2 = 0.9;             // driving amplitude 2 (0 => Scallop trap)
    double phase_delta_rad = 0.35;   // phase lag delta (pi/2 => degenerate line)
    double curvature_omega0 = 0.22;  // base Berry curvature Omega_0
    double backreaction_beta = 0.12; // state-dependent connection A(lambda; Psi_n)
    double season_a = 0.6;           // non-Abelian generator X strength
    double season_b = 0.8;           // non-Abelian generator Y strength
    std::size_t cycles = 10;         // number of closed seasonal cycles
};

struct HolonomyPhasePoint {
    double delta_rad = 0.0;
    double loop_area = 0.0;
    double single_cycle_phase = 0.0;
};

struct HolonomyResult {
    double enclosed_area = 0.0;
    double chiral_reversed_area = 0.0;
    double single_cycle_phase = 0.0;
    double linear_accumulated_phase = 0.0;
    double backreacted_psi_n = 0.0;
    double backreaction_amplification = 1.0;
    double commutator_frobenius_norm = 0.0;
    bool scallop_trapped = false;
    std::vector<double> cycle_psi_linear;
    std::vector<double> cycle_psi_backreacted;
    std::vector<HolonomyPhasePoint> delta_sweep;
};

inline double backreacted_state(double gamma, double beta, std::size_t n) noexcept {
    if (std::abs(beta) < 1e-12) {
        return static_cast<double>(n) * gamma;
    }
    const double base = 1.0 + beta * gamma;
    if (base <= 1e-9) {
        double psi = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
            psi = psi + gamma * (1.0 + beta * psi);
        }
        return psi;
    }
    return (std::pow(base, static_cast<double>(n)) - 1.0) / beta;
}

inline HolonomyResult analyze(const HolonomyConfig& cfg) {
    const double a1 = std::max(0.0, cfg.amp_a1);
    const double a2 = std::max(0.0, cfg.amp_a2);
    const double delta = cfg.phase_delta_rad;
    const double omega0 = cfg.curvature_omega0;
    const double beta = std::clamp(cfg.backreaction_beta, -0.35, 0.35);
    const std::size_t N = std::clamp<std::size_t>(cfg.cycles, 1, 30);

    HolonomyResult out;
    out.enclosed_area = kPi * a1 * a2 * std::cos(delta);
    out.chiral_reversed_area = kPi * a1 * a2 * std::cos(kPi - delta);
    out.single_cycle_phase = omega0 * out.enclosed_area;
    out.linear_accumulated_phase = static_cast<double>(N) * out.single_cycle_phase;
    out.backreacted_psi_n = backreacted_state(out.single_cycle_phase, beta, N);
    out.backreaction_amplification = (std::abs(out.linear_accumulated_phase) > 1e-12)
        ? (out.backreacted_psi_n / out.linear_accumulated_phase)
        : 1.0;
    out.commutator_frobenius_norm = 2.0 * std::sqrt(2.0) * std::abs(cfg.season_a * cfg.season_b);
    out.scallop_trapped = (std::abs(out.enclosed_area) < 1e-9);

    out.cycle_psi_linear.reserve(N + 1);
    out.cycle_psi_backreacted.reserve(N + 1);
    for (std::size_t k = 0; k <= N; ++k) {
        out.cycle_psi_linear.push_back(static_cast<double>(k) * out.single_cycle_phase);
        out.cycle_psi_backreacted.push_back(backreacted_state(out.single_cycle_phase, beta, k));
    }

    const std::size_t M = 33;
    out.delta_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double d = -kPi + 2.0 * kPi * static_cast<double>(i) / static_cast<double>(M - 1);
        const double area = kPi * a1 * a2 * std::cos(d);
        out.delta_sweep.push_back({d, area, omega0 * area});
    }
    return out;
}

} // namespace ploke::cyclic_holonomy_geometric_phase
