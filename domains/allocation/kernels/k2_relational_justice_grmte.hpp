#pragma once
// Kernel K2 C++20 Header-Only Primitives: Relational Justice, Gauge/Shear Firewalls,
// and GR-MTE Constitutional Boundary Gate (ADR 0259).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace noetarium::allocation::k2 {

struct CliffReport {
    double final_linear_sum{0.0};
    double min_reserve{0.0};
    bool breached{false};
    int first_breach_step{-1};
};

inline CliffReport last_ten_dollars_cliff(
    double initial_reserve,
    const std::vector<double>& deltas,
    double survival_floor = 0.0
) {
    CliffReport rep;
    double bal = initial_reserve;
    rep.min_reserve = bal;
    for (std::size_t i = 0; i < deltas.size(); ++i) {
        bal += deltas[i];
        if (bal < rep.min_reserve) rep.min_reserve = bal;
        if (!rep.breached && bal < survival_floor) {
            rep.breached = true;
            rep.first_breach_step = static_cast<int>(i + 1);
        }
    }
    rep.final_linear_sum = bal;
    return rep;
}

using Mat2 = std::array<std::array<double, 2>, 2>;

inline Mat2 mat2_mul(const Mat2& A, const Mat2& B) {
    Mat2 C{{{0.0, 0.0}, {0.0, 0.0}}};
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j)
            for (int k = 0; k < 2; ++k)
                C[i][j] += A[i][k] * B[k][j];
    return C;
}

inline double holonomy_frobenius_error(const Mat2& U12, const Mat2& U23, const Mat2& U31) {
    Mat2 W = mat2_mul(U31, mat2_mul(U23, U12));
    double d00 = W[0][0] - 1.0, d01 = W[0][1];
    double d10 = W[1][0], d11 = W[1][1] - 1.0;
    return std::sqrt(d00 * d00 + d01 * d01 + d10 * d10 + d11 * d11);
}

inline double jordan_shear_anchored_gap(double eps, int steps) {
    Mat2 J{{{1.0, eps}, {0.0, 1.0}}};
    Mat2 P{{{1.0, 0.0}, {0.0, 1.0}}};
    for (int i = 0; i < steps; ++i) P = mat2_mul(P, J);
    // Anchored probe c^T P v with c = (1,0), v = (0,1)
    return P[0][1];
}

inline bool constitutional_boundary_gate(
    const std::vector<double>& group_utilities,
    double survival_floor,
    bool external_ratification_override = false
) {
    if (external_ratification_override) return true;
    for (double u : group_utilities) {
        if (u < survival_floor) return false;
    }
    return true;
}

} // namespace noetarium::allocation::k2
