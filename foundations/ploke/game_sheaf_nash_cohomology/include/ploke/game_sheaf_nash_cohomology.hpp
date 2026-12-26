#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::game_sheaf_nash_cohomology {

struct SheafGameConfig {
    double alpha_01 = 1.0;   // restriction map 0->1 (+1 coord, -1 anti-coord)
    double alpha_12 = 1.0;   // restriction map 1->2
    double alpha_20 = -1.0;  // restriction map 2->0 (product mu = -1 => H^1 obstruction!)
    double w01 = 1.0;
    double w12 = 1.0;
    double w20 = 1.0;
};

struct SheafSweepPoint {
    double holonomy_mu = 0.0;
    double det_laplacian = 0.0;
    double lambda_min = 0.0;
};

struct SheafGameResult {
    double holonomy_mu = 0.0;
    double det_laplacian = 0.0;
    double exact_det_formula = 0.0;
    double trace_laplacian = 0.0;
    double lambda_min = 0.0;
    double lambda_mid = 0.0;
    double lambda_max = 0.0;
    int h0_dim = 0;
    int h1_obstruction = 0;
    std::array<double, 3> eigenvalues{{0.0, 0.0, 0.0}};
    std::vector<SheafSweepPoint> holonomy_sweep;
};

inline std::array<double, 3> sym3_eigenvalues(const std::array<std::array<double, 3>, 3>& A) noexcept {
    // Exact trigonometric Cardano formula for real symmetric 3x3 matrix
    const double p1 = A[0][1] * A[0][1] + A[0][2] * A[0][2] + A[1][2] * A[1][2];
    if (p1 < 1e-24) {
        std::array<double, 3> ev{{A[0][0], A[1][1], A[2][2]}};
        std::sort(ev.begin(), ev.end());
        return ev;
    }
    const double q = (A[0][0] + A[1][1] + A[2][2]) / 3.0;
    const double p2 = (A[0][0] - q) * (A[0][0] - q) + (A[1][1] - q) * (A[1][1] - q) +
                      (A[2][2] - q) * (A[2][2] - q) + 2.0 * p1;
    const double p = std::sqrt(p2 / 6.0);
    std::array<std::array<double, 3>, 3> B{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            B[i][j] = (A[i][j] - (i == j ? q : 0.0)) / p;
        }
    }
    const double detB = B[0][0] * (B[1][1] * B[2][2] - B[1][2] * B[2][1])
                      - B[0][1] * (B[1][0] * B[2][2] - B[1][2] * B[2][0])
                      + B[0][2] * (B[1][0] * B[2][1] - B[1][1] * B[2][0]);
    const double r = std::clamp(0.5 * detB, -1.0, 1.0);
    const double phi = std::acos(r) / 3.0;
    constexpr double two_pi_3 = 2.0943951023931954923;
    std::array<double, 3> ev{{
        q + 2.0 * p * std::cos(phi),
        q + 2.0 * p * std::cos(phi + two_pi_3),
        q + 2.0 * p * std::cos(phi + 2.0 * two_pi_3)
    }};
    std::sort(ev.begin(), ev.end());
    for (double& v : ev) {
        if (std::abs(v) < 1e-13) v = 0.0;
    }
    return ev;
}

inline std::array<std::array<double, 3>, 3> build_laplacian(
    double a01, double a12, double a20, double w01, double w12, double w20) noexcept {
    // Coboundary B: row0 = sqrt(w01)*(-a01, 1, 0), row1 = sqrt(w12)*(0, -a12, 1), row2 = sqrt(w20)*(1, 0, -a20)
    // L = B^T B
    std::array<std::array<double, 3>, 3> L{};
    L[0][0] = w01 * a01 * a01 + w20;
    L[1][1] = w01 + w12 * a12 * a12;
    L[2][2] = w12 + w20 * a20 * a20;
    L[0][1] = L[1][0] = -w01 * a01;
    L[1][2] = L[2][1] = -w12 * a12;
    L[0][2] = L[2][0] = -w20 * a20;
    return L;
}

inline double det3(const std::array<std::array<double, 3>, 3>& A) noexcept {
    return A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1])
         - A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0])
         + A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
}

inline SheafGameResult analyze(const SheafGameConfig& cfg) {
    const double w01 = std::max(0.05, cfg.w01);
    const double w12 = std::max(0.05, cfg.w12);
    const double w20 = std::max(0.05, cfg.w20);
    const double a01 = cfg.alpha_01;
    const double a12 = cfg.alpha_12;
    const double a20 = cfg.alpha_20;

    const auto L = build_laplacian(a01, a12, a20, w01, w12, w20);
    const auto ev = sym3_eigenvalues(L);
    const double mu = a01 * a12 * a20;

    SheafGameResult out;
    out.holonomy_mu = mu;
    out.det_laplacian = det3(L);
    out.exact_det_formula = w01 * w12 * w20 * (1.0 - mu) * (1.0 - mu);
    out.trace_laplacian = L[0][0] + L[1][1] + L[2][2];
    out.eigenvalues = ev;
    out.lambda_min = ev[0];
    out.lambda_mid = ev[1];
    out.lambda_max = ev[2];
    out.h0_dim = (std::abs(1.0 - mu) < 1e-9) ? 1 : 0;
    out.h1_obstruction = (out.h0_dim == 0) ? 1 : 0;

    const std::size_t M = 33;
    out.holonomy_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double a20_s = -1.5 + 3.0 * static_cast<double>(i) / static_cast<double>(M - 1);
        const auto Ls = build_laplacian(a01, a12, a20_s, w01, w12, w20);
        const auto evs = sym3_eigenvalues(Ls);
        out.holonomy_sweep.push_back({a01 * a12 * a20_s, det3(Ls), evs[0]});
    }
    return out;
}

} // namespace ploke::game_sheaf_nash_cohomology
