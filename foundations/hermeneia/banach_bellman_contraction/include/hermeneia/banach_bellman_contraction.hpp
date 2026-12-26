#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::banach_bellman_contraction {

struct BellmanConfig {
    double discount_beta = 0.85;       // beta in (0, 0.98)
    double maintenance_slope = 3.0;    // operating cost c(s) = slope * s for s in {0,1,2,3,4}
    double replacement_cost = 18.0;    // R > 0 resets state to s = 0
};

struct BellmanResult {
    std::array<double, 5> value_fn{{0.0, 0.0, 0.0, 0.0, 0.0}};
    std::array<int, 5> replace_policy{{0, 0, 0, 0, 0}}; // 1 = replace
    int optimal_threshold_state = 4;
    double max_bellman_residual = 0.0;
    double observed_contraction_ratio = 0.0; // <= beta strictly!
    bool contraction_certified = false;
    std::vector<double> residual_history;
};

inline BellmanResult analyze(const BellmanConfig& cfg) {
    const double beta = std::clamp(cfg.discount_beta, 0.1, 0.97);
    const double c_slope = std::max(0.5, cfg.maintenance_slope);
    const double R = std::max(2.0, cfg.replacement_cost);

    auto T_op = [&](const std::array<double, 5>& V) {
        std::array<double, 5> Vn{};
        for (std::size_t s = 0; s < 5; ++s) {
            const std::size_t s_next = std::min<std::size_t>(4, s + 1);
            const double keep_cost = c_slope * static_cast<double>(s) + beta * V[s_next];
            const double repl_cost = R + beta * V[0];
            Vn[s] = std::min(keep_cost, repl_cost);
        }
        return Vn;
    };

    auto sup_norm = [](const std::array<double, 5>& a, const std::array<double, 5>& b) {
        double m = 0.0;
        for (std::size_t i = 0; i < 5; ++i) m = std::max(m, std::abs(a[i] - b[i]));
        return m;
    };

    std::array<double, 5> V{{0.0, 0.0, 0.0, 0.0, 0.0}};
    BellmanResult out;
    out.residual_history.reserve(30);
    double max_ratio = 0.0;
    double prev_diff = 0.0;
    for (int it = 0; it < 200; ++it) {
        const auto Vn = T_op(V);
        const double diff = sup_norm(Vn, V);
        if (it > 0 && prev_diff > 1e-4) {
            max_ratio = std::max(max_ratio, diff / prev_diff);
        }
        if (it < 30) out.residual_history.push_back(diff);
        prev_diff = diff;
        V = Vn;
        if (diff < 1e-13) break;
    }

    const auto TV = T_op(V);
    out.value_fn = V;
    out.max_bellman_residual = sup_norm(TV, V);
    out.observed_contraction_ratio = max_ratio;
    out.contraction_certified = (max_ratio <= beta + 1e-9) && (out.max_bellman_residual < 1e-9);
    out.optimal_threshold_state = 5;
    for (std::size_t s = 0; s < 5; ++s) {
        const std::size_t s_next = std::min<std::size_t>(4, s + 1);
        const double keep_cost = c_slope * static_cast<double>(s) + beta * V[s_next];
        const double repl_cost = R + beta * V[0];
        if (repl_cost <= keep_cost + 1e-12) {
            out.replace_policy[s] = 1;
            out.optimal_threshold_state = std::min(out.optimal_threshold_state, static_cast<int>(s));
        }
    }
    return out;
}

} // namespace hermeneia::banach_bellman_contraction
