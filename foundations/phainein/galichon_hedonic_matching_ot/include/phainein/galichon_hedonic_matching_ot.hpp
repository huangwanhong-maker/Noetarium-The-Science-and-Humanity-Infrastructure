#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::galichon_hedonic_matching_ot {

struct HedonicOTConfig {
    std::array<double, 3> worker_types{{1.0, 2.0, 3.5}};
    std::array<double, 3> firm_types{{1.0, 2.2, 4.0}};
    double complementarity_gamma = 1.4; // >0 supermodular (PAM), <0 submodular (NAM)
    double base_surplus = 2.0;
    double worker_linear = 0.5;
    double firm_linear = 0.4;
};

struct HedonicOTResult {
    double pam_surplus = 0.0;
    double nam_surplus = 0.0;
    double random_surplus = 0.0;
    double optimal_surplus = 0.0;
    double exact_becker_spread = 0.0; // (gamma / 3) * (x3 - x1) * (y3 - y1)
    double dual_surplus = 0.0;
    double duality_gap = 0.0;
    double wage_spread_u3_u1 = 0.0;
    std::array<double, 3> dual_u{{0.0, 0.0, 0.0}};
    std::array<double, 3> dual_v{{0.0, 0.0, 0.0}};
    std::array<double, 6> permutation_surpluses{{0.0, 0.0, 0.0, 0.0, 0.0, 0.0}};
};

inline HedonicOTResult analyze(const HedonicOTConfig& cfg) {
    auto x = cfg.worker_types;
    auto y = cfg.firm_types;
    std::sort(x.begin(), x.end());
    std::sort(y.begin(), y.end());
    const double g = cfg.complementarity_gamma;

    std::array<std::array<double, 3>, 3> Phi{};
    double sum_all = 0.0;
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            Phi[i][j] = cfg.base_surplus + g * x[i] * y[j] + cfg.worker_linear * x[i] + cfg.firm_linear * y[j];
            sum_all += Phi[i][j];
        }
    }

    constexpr std::array<std::array<std::size_t, 3>, 6> perms{{
        {{0, 1, 2}}, {{0, 2, 1}}, {{1, 0, 2}}, {{1, 2, 0}}, {{2, 0, 1}}, {{2, 1, 0}}
    }};

    HedonicOTResult out;
    out.random_surplus = sum_all / 9.0;
    double best = -1e300;
    for (std::size_t p = 0; p < 6; ++p) {
        const double s = (Phi[0][perms[p][0]] + Phi[1][perms[p][1]] + Phi[2][perms[p][2]]) / 3.0;
        out.permutation_surpluses[p] = s;
        if (s > best) best = s;
    }
    out.pam_surplus = out.permutation_surpluses[0];
    out.nam_surplus = out.permutation_surpluses[5];
    out.optimal_surplus = best;
    out.exact_becker_spread = (g / 3.0) * (x[2] - x[0]) * (y[2] - y[0]);

    // Exact Kantorovich dual potentials (u_i, v_j) with u_i + v_j >= Phi_ij and equality on optimal matching
    // For bilinear supermodular (g >= 0) optimal matching is j=i; for g < 0 optimal matching is j=2-i.
    if (g >= 0.0) {
        // Set u_0 = 0, then exact monotone increments u_{i+1} - u_i = Phi_{i+1,i} - Phi_{i,i} (or midpoint)
        out.dual_u[0] = 0.0;
        out.dual_u[1] = out.dual_u[0] + cfg.worker_linear * (x[1] - x[0]) + 0.5 * g * (x[1] - x[0]) * (y[0] + y[1]);
        out.dual_u[2] = out.dual_u[1] + cfg.worker_linear * (x[2] - x[1]) + 0.5 * g * (x[2] - x[1]) * (y[1] + y[2]);
        for (std::size_t i = 0; i < 3; ++i) {
            out.dual_v[i] = Phi[i][i] - out.dual_u[i];
        }
    } else {
        // Optimal matching pairs i with 2-i
        out.dual_u[0] = 0.0;
        out.dual_u[1] = out.dual_u[0] + cfg.worker_linear * (x[1] - x[0]) + 0.5 * g * (x[1] - x[0]) * (y[2] + y[1]);
        out.dual_u[2] = out.dual_u[1] + cfg.worker_linear * (x[2] - x[1]) + 0.5 * g * (x[2] - x[1]) * (y[1] + y[0]);
        for (std::size_t i = 0; i < 3; ++i) {
            out.dual_v[2 - i] = Phi[i][2 - i] - out.dual_u[i];
        }
    }
    out.dual_surplus = (out.dual_u[0] + out.dual_u[1] + out.dual_u[2] +
                        out.dual_v[0] + out.dual_v[1] + out.dual_v[2]) / 3.0;
    out.duality_gap = std::abs(out.optimal_surplus - out.dual_surplus);
    out.wage_spread_u3_u1 = out.dual_u[2] - out.dual_u[0];
    return out;
}

} // namespace phainein::galichon_hedonic_matching_ot
