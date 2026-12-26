#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::shapley_folkman_convexification {

struct ShapleyFolkmanConfig {
    std::size_t firms_n = 20;      // N non-convex agents
    std::size_t goods_d = 3;       // dimension d
    double individual_radius = 1.0; // inner non-convexity radius L_i
};

struct SFSweepPoint {
    std::size_t n = 1;
    double starr_avg_bound = 0.0;   // sqrt(min(n, d)) * L / n
    double exact_binary_gap = 0.0;  // 0.5 * L / n (1D binary {0, L} gap)
};

struct ShapleyFolkmanResult {
    std::size_t max_nonconvex_terms = 0; // min(n, d)
    double sum_starr_bound = 0.0;        // sqrt(min(n, d)) * L
    double avg_starr_bound = 0.0;        // sqrt(min(n, d)) * L / n
    double binary_avg_gap = 0.0;         // 0.5 * L / n
    double convexification_factor = 0.0; // avg_starr_bound / individual_radius
    std::vector<SFSweepPoint> n_sweep;
};

inline ShapleyFolkmanResult analyze(const ShapleyFolkmanConfig& cfg) {
    const std::size_t n = std::clamp<std::size_t>(cfg.firms_n, 1, 200);
    const std::size_t d = std::clamp<std::size_t>(cfg.goods_d, 1, 16);
    const double L = std::max(0.1, cfg.individual_radius);

    const std::size_t k = std::min(n, d);
    ShapleyFolkmanResult out;
    out.max_nonconvex_terms = k;
    out.sum_starr_bound = std::sqrt(static_cast<double>(k)) * L;
    out.avg_starr_bound = out.sum_starr_bound / static_cast<double>(n);
    out.binary_avg_gap = 0.5 * L / static_cast<double>(n);
    out.convexification_factor = out.avg_starr_bound / L;

    for (std::size_t m = 1; m <= 30; ++m) {
        const std::size_t km = std::min(m, d);
        out.n_sweep.push_back({m, std::sqrt(static_cast<double>(km)) * L / static_cast<double>(m), 0.5 * L / static_cast<double>(m)});
    }
    return out;
}

} // namespace hermeneia::shapley_folkman_convexification
