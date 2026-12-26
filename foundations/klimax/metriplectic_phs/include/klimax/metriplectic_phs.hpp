#pragma once

// klimax::metriplectic_phs — GENERIC / Metriplectic Reversible-Irreversible
// Bracket Dynamics with Exact Degeneracy Certification (L grad S == 0,
// M grad E == 0), Energy-Entropy-Preserving Gonzalez Discrete-Gradient
// Integrator, and Open Port-Hamiltonian Power-Balance / Passivity Solver.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace klimax::metriplectic_phs {

using Vec = std::vector<double>;
using Mat = std::vector<std::vector<double>>;

namespace detail {

inline double dot(const Vec& a, const Vec& b) {
    double s = 0.0;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) s += a[i] * b[i];
    return s;
}

inline double norm2(const Vec& a) { return std::sqrt(std::max(0.0, dot(a, a))); }

inline Vec matvec(const Mat& A, const Vec& x) {
    const std::size_t m = A.size();
    Vec y(m, 0.0);
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = 0; j < A[i].size() && j < x.size(); ++j) {
            y[i] += A[i][j] * x[j];
        }
    }
    return y;
}

// Small dense Gaussian elimination with partial pivoting for Ax = b.
inline Vec solve_linear(Mat A, Vec b) {
    const std::size_t n = b.size();
    for (std::size_t col = 0; col < n; ++col) {
        std::size_t piv = col;
        double best = std::abs(A[col][col]);
        for (std::size_t r = col + 1; r < n; ++r) {
            if (std::abs(A[r][col]) > best) {
                best = std::abs(A[r][col]);
                piv = r;
            }
        }
        std::swap(A[col], A[piv]);
        std::swap(b[col], b[piv]);
        const double diag = A[col][col];
        if (std::abs(diag) < 1e-15) continue;
        for (std::size_t r = col + 1; r < n; ++r) {
            const double f = A[r][col] / diag;
            for (std::size_t c = col; c < n; ++c) A[r][c] -= f * A[col][c];
            b[r] -= f * b[col];
        }
    }
    Vec x(n, 0.0);
    for (std::size_t i = n; i-- > 0;) {
        double sum = b[i];
        for (std::size_t c = i + 1; c < n; ++c) sum -= A[i][c] * x[c];
        x[i] = (std::abs(A[i][i]) > 1e-15) ? (sum / A[i][i]) : 0.0;
    }
    return x;
}

} // namespace detail

struct GenericDegeneracyAudit {
    double skew_L_error{0.0};        // || L + L^T ||_F
    double symm_M_error{0.0};        // || M - M^T ||_F
    double degeneracy_L_gradS{0.0};  // || L grad S ||_2 (must be 0)
    double degeneracy_M_gradE{0.0};  // || M grad E ||_2 (must be 0)
    double dE_dt{0.0};               // First Law: must be 0
    double dS_dt{0.0};               // Second Law: must be >= 0
    bool valid_generic{false};
};

inline GenericDegeneracyAudit audit_generic_brackets(
    const Mat& L,
    const Mat& M,
    const Vec& grad_E,
    const Vec& grad_S) {

    GenericDegeneracyAudit rep;
    const std::size_t n = grad_E.size();
    double skew2 = 0.0, symm2 = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            const double sk = L[i][j] + L[j][i];
            const double sy = M[i][j] - M[j][i];
            skew2 += sk * sk;
            symm2 += sy * sy;
        }
    }
    rep.skew_L_error = std::sqrt(skew2);
    rep.symm_M_error = std::sqrt(symm2);

    const Vec L_gS = detail::matvec(L, grad_S);
    const Vec M_gE = detail::matvec(M, grad_E);
    rep.degeneracy_L_gradS = detail::norm2(L_gS);
    rep.degeneracy_M_gradE = detail::norm2(M_gE);

    const Vec L_gE = detail::matvec(L, grad_E);
    const Vec M_gS = detail::matvec(M, grad_S);
    Vec xdot(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) xdot[i] = L_gE[i] + M_gS[i];

    rep.dE_dt = detail::dot(grad_E, xdot);
    rep.dS_dt = detail::dot(grad_S, xdot);
    rep.valid_generic = (rep.skew_L_error < 1e-12) &&
                        (rep.symm_M_error < 1e-12) &&
                        (rep.degeneracy_L_gradS < 1e-12) &&
                        (rep.degeneracy_M_gradE < 1e-12) &&
                        (std::abs(rep.dE_dt) < 1e-12) &&
                        (rep.dS_dt >= -1e-12);
    return rep;
}

// ============================================================================
// Canonical 3D GENERIC Thermo-Mechanical / Macro-Thermal Oscillator
// State x = (q, p, s):
//   E(q, p, s) = 0.5*k*q^2 + 0.5*p^2/m + T0*s + 0.5*c_th*s^2  (quadratic in x!)
//   S(q, p, s) = s
// Exact Gonzalez midpoint discrete gradient conserves E(x) to machine precision
// (~1e-15) while guaranteeing S(x_{n+1}) >= S(x_n) at every finite step dt!
// ============================================================================

struct GenericOscillatorParams {
    double stiffness_k{1.5};
    double mass_m{1.0};
    double base_temp_T0{1.0};
    double heat_cap_c{0.25};
    double friction_gamma{0.4};
};

struct GenericTrajectoryReport {
    std::vector<double> time_grid;
    std::vector<double> q_curve;
    std::vector<double> p_curve;
    std::vector<double> s_curve;
    std::vector<double> energy_curve;
    double initial_energy{0.0};
    double final_energy{0.0};
    double max_energy_drift{0.0};
    double total_entropy_produced{0.0};
    bool entropy_monotone{true};
    GenericDegeneracyAudit initial_audit;
};

inline GenericTrajectoryReport simulate_generic_thermo_oscillator(
    const GenericOscillatorParams& par,
    double q0,
    double p0,
    double s0,
    double dt = 0.04,
    std::size_t steps = 200) {

    auto eval_E = [&](double q, double p, double s) {
        return 0.5 * par.stiffness_k * q * q
             + 0.5 * p * p / par.mass_m
             + par.base_temp_T0 * s
             + 0.5 * par.heat_cap_c * s * s;
    };
    auto eval_gradE = [&](double q, double p, double s) -> Vec {
        return {par.stiffness_k * q, p / par.mass_m, par.base_temp_T0 + par.heat_cap_c * s};
    };
    auto build_LM = [&](double p_mid, double T_mid) -> std::pair<Mat, Mat> {
        Mat L = {{0.0, 1.0, 0.0}, {-1.0, 0.0, 0.0}, {0.0, 0.0, 0.0}};
        const double r = (p_mid / par.mass_m) / std::max(T_mid, 1e-9);
        const double coef = par.friction_gamma * T_mid;
        Mat M = {
            {0.0, 0.0, 0.0},
            {0.0, coef, -coef * r},
            {0.0, -coef * r, coef * r * r}
        };
        return {L, M};
    };

    GenericTrajectoryReport rep;
    double q = q0, p = p0, s = s0;
    const double E0 = eval_E(q, p, s);
    rep.initial_energy = E0;
    {
        const Vec gE0 = eval_gradE(q, p, s);
        const Vec gS0 = {0.0, 0.0, 1.0};
        const auto [L0, M0] = build_LM(p, gE0[2]);
        rep.initial_audit = audit_generic_brackets(L0, M0, gE0, gS0);
    }

    for (std::size_t step = 0; step <= steps; ++step) {
        const double E_now = eval_E(q, p, s);
        rep.time_grid.push_back(static_cast<double>(step) * dt);
        rep.q_curve.push_back(q);
        rep.p_curve.push_back(p);
        rep.s_curve.push_back(s);
        rep.energy_curve.push_back(E_now);
        rep.max_energy_drift = std::max(rep.max_energy_drift, std::abs(E_now - E0));
        if (step == steps) break;

        // Implicit midpoint discrete-gradient step (exact for quadratic E & linear S!):
        // x_{n+1} - x_n = dt * (L(x_mid) gradE(x_mid) + M(x_mid) gradS)
        double qn = q, pn = p, sn = s;
        for (int fix = 0; fix < 24; ++fix) {
            const double qm = 0.5 * (q + qn);
            const double pm = 0.5 * (p + pn);
            const double sm = 0.5 * (s + sn);
            const Vec gEm = eval_gradE(qm, pm, sm);
            const Vec gS = {0.0, 0.0, 1.0};
            const auto [Lm, Mm] = build_LM(pm, gEm[2]);
            const Vec rev = detail::matvec(Lm, gEm);
            const Vec irr = detail::matvec(Mm, gS);
            const double q_next = q + dt * (rev[0] + irr[0]);
            const double p_next = p + dt * (rev[1] + irr[1]);
            const double s_next = s + dt * (rev[2] + irr[2]);
            const double err = std::abs(q_next - qn) + std::abs(p_next - pn) + std::abs(s_next - sn);
            qn = q_next;
            pn = p_next;
            sn = s_next;
            if (err < 1e-14) break;
        }
        if (sn < s - 1e-12) rep.entropy_monotone = false;
        q = qn;
        p = pn;
        s = sn;
    }

    rep.final_energy = eval_E(q, p, s);
    rep.total_entropy_produced = s - s0;
    return rep;
}

// ============================================================================
// Open Port-Hamiltonian Network System (Exact Implicit-Midpoint Passivity)
//   xdot = (J - R) Q x + B u,   y = B^T Q x,   H(x) = 0.5 x^T Q x
//   Exact Power Balance: H(T) - H(0) = int y^T u dt - int (Q x)^T R (Q x) dt <= int y^T u dt
// ============================================================================

struct PortHamiltonianSystem {
    Mat J; // skew-symmetric interconnection (n x n)
    Mat R; // symmetric PSD resistive dissipation (n x n)
    Mat Q; // symmetric PD energy Hessian (n x n)
    Mat B; // port input matrix (n x m)
};

struct PortHamiltonianReport {
    double initial_energy{0.0};
    double final_energy{0.0};
    double supplied_work{0.0};         // integral y^T u dt
    double dissipated_energy{0.0};     // integral (Q x)^T R (Q x) dt >= 0
    double power_balance_residual{0.0}; // | (H_T - H_0) - (W_sup - D_diss) |
    bool passive{false};               // H_T - H_0 <= W_sup + tol
    std::vector<double> energy_curve;
    std::vector<Vec> state_trajectory;
};

inline PortHamiltonianReport simulate_port_hamiltonian(
    const PortHamiltonianSystem& sys,
    Vec x,
    const std::vector<Vec>& u_schedule,
    double dt = 0.05) {

    PortHamiltonianReport rep;
    const std::size_t n = x.size();
    const std::size_t T = u_schedule.size();
    if (n == 0 || T == 0) return rep;

    auto eval_H = [&](const Vec& v) {
        return 0.5 * detail::dot(v, detail::matvec(sys.Q, v));
    };

    // Build A = (J - R) Q and linear midpoint operator M_lhs = I - (dt/2) A, M_rhs = I + (dt/2) A
    Mat A(n, Vec(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            double s = 0.0;
            for (std::size_t k = 0; k < n; ++k) s += (sys.J[i][k] - sys.R[i][k]) * sys.Q[k][j];
            A[i][j] = s;
        }
    }
    Mat lhs(n, Vec(n, 0.0)), rhs_mat(n, Vec(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            const double eye = (i == j) ? 1.0 : 0.0;
            lhs[i][j] = eye - 0.5 * dt * A[i][j];
            rhs_mat[i][j] = eye + 0.5 * dt * A[i][j];
        }
    }

    rep.initial_energy = eval_H(x);
    rep.energy_curve.push_back(rep.initial_energy);
    rep.state_trajectory.push_back(x);

    for (std::size_t t = 0; t < T; ++t) {
        const Vec& u = u_schedule[t];
        const Vec Bu = detail::matvec(sys.B, u);
        Vec rhs = detail::matvec(rhs_mat, x);
        for (std::size_t i = 0; i < n; ++i) rhs[i] += dt * Bu[i];
        const Vec x_next = detail::solve_linear(lhs, rhs);

        Vec x_mid(n, 0.0);
        for (std::size_t i = 0; i < n; ++i) x_mid[i] = 0.5 * (x[i] + x_next[i]);
        const Vec gradH_mid = detail::matvec(sys.Q, x_mid);

        // Output port y_mid = B^T Q x_mid
        const std::size_t m = u.size();
        double y_dot_u = 0.0;
        for (std::size_t p = 0; p < m; ++p) {
            double yp = 0.0;
            for (std::size_t i = 0; i < n; ++i) yp += sys.B[i][p] * gradH_mid[i];
            y_dot_u += yp * u[p];
        }
        const double diss = detail::dot(gradH_mid, detail::matvec(sys.R, gradH_mid));
        rep.supplied_work += dt * y_dot_u;
        rep.dissipated_energy += dt * diss;

        x = x_next;
        rep.energy_curve.push_back(eval_H(x));
        rep.state_trajectory.push_back(x);
    }

    rep.final_energy = eval_H(x);
    const double dH = rep.final_energy - rep.initial_energy;
    rep.power_balance_residual = std::abs(dH - (rep.supplied_work - rep.dissipated_energy));
    rep.passive = (dH <= rep.supplied_work + 1e-10) && (rep.dissipated_energy >= -1e-12);
    return rep;
}

} // namespace klimax::metriplectic_phs
