#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::branching_fusion_morphogenesis {

inline constexpr double kPi = 3.14159265358979323846;

struct MorphogenesisConfig {
    std::size_t peripheral_nodes = 12;  // N >= 4
    double radius = 1.0;                // R > 0
    double fusion_fraction = 0.5;       // phi in [0, 1] (0=tree, 1=full wheel)
    double wiring_weight_alpha = 0.45;  // alpha in [0, 1]
    double resilience_bonus = 0.20;     // beta_res >= 0
};

struct MorphoSweepPoint {
    double phi = 0.0;
    double norm_wiring = 0.0;
    double norm_path = 0.0;
    double composite_cost = 0.0;
};

struct MorphogenesisResult {
    double chord_length = 0.0;           // 2 R sin(pi/N)
    double tree_wiring_length = 0.0;     // N * R
    double fused_wiring_length = 0.0;    // N * R + phi * N * chord
    double tree_mean_distance = 0.0;     // 2 R
    double wheel_mean_distance = 0.0;    // exact mean shortest distance on full wheel
    double effective_mean_distance = 0.0;
    double norm_wiring_cost = 0.0;
    double norm_transport_cost = 0.0;
    double fault_resilience = 0.0;       // 2-edge-connected fraction
    int betti_1_loops = 0;
    double composite_cost = 0.0;
    double optimal_phi = 0.0;
    std::vector<MorphoSweepPoint> phi_sweep;
};

inline MorphogenesisResult analyze(const MorphogenesisConfig& cfg) {
    const std::size_t N = std::clamp<std::size_t>(cfg.peripheral_nodes, 4, 48);
    const double R = std::max(0.1, cfg.radius);
    const double phi = std::clamp(cfg.fusion_fraction, 0.0, 1.0);
    const double alpha = std::clamp(cfg.wiring_weight_alpha, 0.0, 1.0);
    const double bres = std::clamp(cfg.resilience_bonus, 0.0, 1.0);

    const double chord = 2.0 * R * std::sin(kPi / static_cast<double>(N));
    const double tree_wire = static_cast<double>(N) * R;
    const double tree_dist = 2.0 * R;

    // Exact average pairwise distance among N peripheral nodes on full wheel W_N
    double sum_wheel = 0.0;
    for (std::size_t k = 1; k < N; ++k) {
        const std::size_t steps = std::min(k, N - k);
        const double ring_d = static_cast<double>(steps) * chord;
        sum_wheel += std::min(tree_dist, ring_d);
    }
    const double wheel_dist = sum_wheel / static_cast<double>(N - 1);

    auto eval_at = [&](double p) {
        const double wire = tree_wire + p * static_cast<double>(N) * chord;
        const double nw = wire / tree_wire;
        // Concave transport shortcut gain from ring fusion links
        const double eff_d = tree_dist - (tree_dist - wheel_dist) * (1.0 - (1.0 - p) * (1.0 - p));
        const double nt = eff_d / tree_dist;
        const double res = 1.0 - std::pow(1.0 - p, 2.0);
        const double cost = alpha * nw + (1.0 - alpha) * nt - bres * res;
        return std::array<double, 5>{{wire, eff_d, nw, nt, cost}};
    };

    const auto cur = eval_at(phi);
    MorphogenesisResult out;
    out.chord_length = chord;
    out.tree_wiring_length = tree_wire;
    out.fused_wiring_length = cur[0];
    out.tree_mean_distance = tree_dist;
    out.wheel_mean_distance = wheel_dist;
    out.effective_mean_distance = cur[1];
    out.norm_wiring_cost = cur[2];
    out.norm_transport_cost = cur[3];
    out.fault_resilience = 1.0 - (1.0 - phi) * (1.0 - phi);
    out.betti_1_loops = static_cast<int>(std::floor(phi * static_cast<double>(N) + 1e-9));
    out.composite_cost = cur[4];

    const std::size_t M = 25;
    out.phi_sweep.reserve(M);
    double best_c = 1e300;
    out.optimal_phi = 0.0;
    for (std::size_t i = 0; i < M; ++i) {
        const double p = static_cast<double>(i) / static_cast<double>(M - 1);
        const auto v = eval_at(p);
        out.phi_sweep.push_back({p, v[2], v[3], v[4]});
        if (v[4] < best_c) {
            best_c = v[4];
            out.optimal_phi = p;
        }
    }
    return out;
}

} // namespace ploke::branching_fusion_morphogenesis
