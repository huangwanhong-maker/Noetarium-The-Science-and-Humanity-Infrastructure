#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::pareto_hasse_poset {

struct PosetItem {
    std::array<double, 4> scores{{0.0, 0.0, 0.0, 0.0}};
};

struct PosetResult {
    std::size_t item_count = 0;
    std::size_t frontier_count = 0;
    std::size_t strict_dominance_edges = 0;
    std::size_t hasse_cover_edges = 0;
    std::size_t incomparable_pairs = 0;
    std::size_t frontier_internal_edges = 0; // must be 0 (antichain invariant)
    std::size_t dominated_count = 0;
    double mean_frontier_norm = 0.0;
    std::vector<int> is_frontier;
    std::vector<int> dominance_in_degree;
    std::vector<int> dominance_out_degree;
    std::vector<double> linear_scalar_scores;
};

inline bool strictly_dominates(const std::array<double, 4>& a, const std::array<double, 4>& b) noexcept {
    bool strictly_better = false;
    for (std::size_t k = 0; k < 4; ++k) {
        if (a[k] + 1e-12 < b[k]) return false;
        if (a[k] > b[k] + 1e-12) strictly_better = true;
    }
    return strictly_better;
}

inline PosetResult analyze(const std::vector<PosetItem>& items, const std::array<double, 4>& weights) {
    const std::size_t n = items.size();
    PosetResult out;
    out.item_count = n;
    out.is_frontier.assign(n, 1);
    out.dominance_in_degree.assign(n, 0);
    out.dominance_out_degree.assign(n, 0);
    out.linear_scalar_scores.assign(n, 0.0);

    std::vector<std::vector<int>> dom(n, std::vector<int>(n, 0));
    for (std::size_t i = 0; i < n; ++i) {
        double sc = 0.0;
        for (std::size_t k = 0; k < 4; ++k) sc += weights[k] * items[i].scores[k];
        out.linear_scalar_scores[i] = sc;
        for (std::size_t j = 0; j < n; ++j) {
            if (i != j && strictly_dominates(items[i].scores, items[j].scores)) {
                dom[i][j] = 1;
                out.strict_dominance_edges++;
                out.dominance_out_degree[i]++;
                out.dominance_in_degree[j]++;
                out.is_frontier[j] = 0;
            }
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (!dom[i][j] && !dom[j][i]) {
                out.incomparable_pairs++;
            }
        }
    }

    // Hasse cover edges: dom[i][j] and no k with dom[i][k] && dom[k][j]
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            if (!dom[i][j]) continue;
            bool mediated = false;
            for (std::size_t k = 0; k < n; ++k) {
                if (dom[i][k] && dom[k][j]) {
                    mediated = true;
                    break;
                }
            }
            if (!mediated) out.hasse_cover_edges++;
            if (out.is_frontier[i] && out.is_frontier[j]) {
                out.frontier_internal_edges++;
            }
        }
    }

    double sum_norm = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        if (out.is_frontier[i]) {
            out.frontier_count++;
            double s2 = 0.0;
            for (double v : items[i].scores) s2 += v * v;
            sum_norm += std::sqrt(s2);
        } else {
            out.dominated_count++;
        }
    }
    out.mean_frontier_norm = (out.frontier_count > 0) ? (sum_norm / static_cast<double>(out.frontier_count)) : 0.0;
    return out;
}

} // namespace hermeneia::pareto_hasse_poset
