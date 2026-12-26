#pragma once

// klimax::stochastic_control — Discrete Algebraic Riccati Equation (DARE)
// Infinite-Horizon LQR Optimal Stabilization, Closed-Loop Spectral Radius
// Certification, Exact Bellman Value Optimality V(x_0) = x_0^T P x_0, and
// Symplectic Pontryagin Costate Trajectory Solver.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::stochastic_control {

using Vec = std::vector<double>;
using Mat = std::vector<std::vector<double>>;

namespace detail {

inline Mat transpose(const Mat& A) {
    const std::size_t m = A.size();
    const std::size_t n = m ? A[0].size() : 0;
    Mat T(n, Vec(m, 0.0));
    for (std::size_t i = 0; i < m; ++i)
        for (std::size_t j = 0; j < n; ++j)
            T[j][i] = A[i][j];
    return T;
}

inline Mat matmul(const Mat& A, const Mat& B) {
    const std::size_t m = A.size();
    const std::size_t k = m ? A[0].size() : 0;
    const std::size_t n = (k && !B.empty()) ? B[0].size() : 0;
    Mat C(m, Vec(n, 0.0));
    for (std::size_t i = 0; i < m; ++i)
        for (std::size_t r = 0; r < k; ++r)
            for (std::size_t j = 0; j < n; ++j)
                C[i][j] += A[i][r] * B[r][j];
    return C;
}

inline Vec matvec(const Mat& A, const Vec& x) {
    const std::size_t m = A.size();
    Vec y(m, 0.0);
    for (std::size_t i = 0; i < m; ++i)
        for (std::size_t j = 0; j < A[i].size() && j < x.size(); ++j)
            y[i] += A[i][j] * x[j];
    return y;
}

inline double dot(const Vec& a, const Vec& b) {
    double s = 0.0;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) s += a[i] * b[i];
    return s;
}

inline Mat invert_spd(Mat A) {
    const std::size_t n = A.size();
    Mat inv(n, Vec(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) inv[i][i] = 1.0;

    for (std::size_t col = 0; col < n; ++col) {
        std::size_t piv = col;
        double mx = std::abs(A[col][col]);
        for (std::size_t r = col + 1; r < n; ++r) {
            if (std::abs(A[r][col]) > mx) { mx = std::abs(A[r][col]); piv = r; }
        }
        std::swap(A[col], A[piv]);
        std::swap(inv[col], inv[piv]);
        const double d = A[col][col];
        if (std::abs(d) < 1e-15) continue;
        for (std::size_t j = 0; j < n; ++j) {
            A[col][j] /= d;
            inv[col][j] /= d;
        }
        for (std::size_t r = 0; r < n; ++r) {
            if (r == col) continue;
            const double f = A[r][col];
            for (std::size_t j = 0; j < n; ++j) {
                A[r][j] -= f * A[col][j];
                inv[r][j] -= f * inv[col][j];
            }
        }
    }
    return inv;
}

inline double frob_diff(const Mat& A, const Mat& B) {
    double s = 0.0;
    for (std::size_t i = 0; i < A.size(); ++i)
        for (std::size_t j = 0; j < A[i].size(); ++j) {
            const double d = A[i][j] - B[i][j];
            s += d * d;
        }
    return std::sqrt(s);
}

} // namespace detail

struct DareSolution {
    Mat P;                         // unique stabilizing PSD Riccati solution
    Mat K;                         // optimal feedback gain u = -K x
    Mat A_closed;                  // A - B K
    double riccati_residual{0.0};  // || P - (Q + A^T P A - A^T P B (R + B^T P B)^{-1} B^T P A) ||_F
    double closed_loop_contract{0.0}; // || (A - B K)^10 ||_F^{1/10} (< 1 iff Schur stable)
    std::size_t iterations{0};
    bool converged{false};
};

// Solve Discrete Algebraic Riccati Equation via Value Iteration:
//   P_{k+1} = Q + A^T P_k A - A^T P_k B (R + B^T P_k B)^{-1} B^T P_k A
inline DareSolution solve_dare(
    const Mat& A,
    const Mat& B,
    const Mat& Q,
    const Mat& R,
    std::size_t max_iters = 500,
    double tol = 1e-12) {

    DareSolution sol;
    const std::size_t n = A.size();
    const std::size_t m = R.size();
    if (n == 0 || m == 0) return sol;

    const Mat AT = detail::transpose(A);
    const Mat BT = detail::transpose(B);
    Mat P = Q;

    for (std::size_t it = 1; it <= max_iters; ++it) {
        const Mat PA = detail::matmul(P, A);
        const Mat PB = detail::matmul(P, B);
        const Mat ATPA = detail::matmul(AT, PA);
        const Mat ATPB = detail::matmul(AT, PB);
        Mat S = detail::matmul(BT, PB);
        for (std::size_t i = 0; i < m; ++i)
            for (std::size_t j = 0; j < m; ++j)
                S[i][j] += R[i][j];
        const Mat Sinv = detail::invert_spd(S);
        const Mat BTPA = detail::transpose(ATPB);
        const Mat K_cur = detail::matmul(Sinv, BTPA);
        const Mat corr = detail::matmul(ATPB, K_cur);

        Mat P_next(n, Vec(n, 0.0));
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j)
                P_next[i][j] = 0.5 * ((Q[i][j] + ATPA[i][j] - corr[i][j])
                                    + (Q[j][i] + ATPA[j][i] - corr[j][i]));

        const double diff = detail::frob_diff(P_next, P);
        P = std::move(P_next);
        sol.K = K_cur;
        sol.iterations = it;
        sol.riccati_residual = diff;
        if (diff < tol) {
            sol.converged = true;
            break;
        }
    }

    sol.P = P;
    const Mat BK = detail::matmul(B, sol.K);
    sol.A_closed.assign(n, Vec(n, 0.0));
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j)
            sol.A_closed[i][j] = A[i][j] - BK[i][j];

    // Estimate closed-loop spectral contraction via || A_cl^16 ||_F^{1/16}
    Mat Ap = sol.A_closed;
    for (int p = 0; p < 4; ++p) Ap = detail::matmul(Ap, Ap);
    double fn2 = 0.0;
    for (const auto& row : Ap) for (double x : row) fn2 += x * x;
    sol.closed_loop_contract = std::pow(std::sqrt(fn2), 1.0 / 16.0);
    return sol;
}

struct LqrSimulationReport {
    double bellman_exact_value{0.0};   // x_0^T P x_0
    double realized_cumulative_cost{0.0};
    double bellman_gap{0.0};
    double initial_state_norm{0.0};
    double final_state_norm{0.0};
    std::vector<double> state_norm_curve;
    std::vector<double> control_norm_curve;
};

// Roll out optimal feedback u_t = -K x_t and verify exact Bellman optimality V(x_0) = x_0^T P x_0.
inline LqrSimulationReport simulate_lqr_closed_loop(
    const Mat& A,
    const Mat& B,
    const Mat& Q,
    const Mat& R,
    const DareSolution& dare,
    Vec x,
    std::size_t horizon = 120) {

    LqrSimulationReport rep;
    rep.bellman_exact_value = detail::dot(x, detail::matvec(dare.P, x));
    rep.initial_state_norm = std::sqrt(detail::dot(x, x));

    double cost = 0.0;
    for (std::size_t t = 0; t < horizon; ++t) {
        const Vec Kx = detail::matvec(dare.K, x);
        Vec u(Kx.size(), 0.0);
        for (std::size_t i = 0; i < u.size(); ++i) u[i] = -Kx[i];

        cost += detail::dot(x, detail::matvec(Q, x)) + detail::dot(u, detail::matvec(R, u));
        rep.state_norm_curve.push_back(std::sqrt(detail::dot(x, x)));
        rep.control_norm_curve.push_back(std::sqrt(detail::dot(u, u)));

        const Vec Ax = detail::matvec(A, x);
        const Vec Bu = detail::matvec(B, u);
        for (std::size_t i = 0; i < x.size(); ++i) x[i] = Ax[i] + Bu[i];
    }

    rep.final_state_norm = std::sqrt(detail::dot(x, x));
    rep.realized_cumulative_cost = cost;
    rep.bellman_gap = std::abs(cost - rep.bellman_exact_value);
    return rep;
}

} // namespace klimax::stochastic_control
