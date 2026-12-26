#include "klimax/stochastic_control.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace klimax::stochastic_control;

    // 1. Exact scalar DARE analytical benchmark: A = 1, B = 1, Q = 1, R = 1:
    //    P = 1 + P - P^2/(1 + P) => P^2 - P - 1 = 0 => P* = phi = (1 + sqrt(5))/2!
    //    K* = P*/(1 + P*) = 1 / phi = (sqrt(5) - 1)/2!
    const double phi = 0.5 * (1.0 + std::sqrt(5.0));
    const auto d1 = solve_dare({{1.0}}, {{1.0}}, {{1.0}}, {{1.0}}, 300, 1e-13);
    if (!d1.converged || std::abs(d1.P[0][0] - phi) > 1e-11 ||
        std::abs(d1.K[0][0] - (1.0 / phi)) > 1e-11 || d1.closed_loop_contract >= 1.0) {
        std::cerr << "Scalar golden-ratio DARE failed: P=" << d1.P[0][0] << " expected phi=" << phi << "\n";
        return 1;
    }

    // 2. 2D unstable double-integrator stabilization + exact Bellman optimality V(x_0) = x_0^T P x_0
    const Mat A = {{1.0, 0.2}, {0.0, 1.05}}; // open-loop unstable (eigenvalue 1.05 > 1)
    const Mat B = {{0.02}, {0.2}};
    const Mat Q = {{2.0, 0.0}, {0.0, 1.0}};
    const Mat R = {{0.5}};
    const auto d2 = solve_dare(A, B, Q, R, 500, 1e-12);
    const auto sim = simulate_lqr_closed_loop(A, B, Q, R, d2, {1.5, -0.5}, 150);
    if (!d2.converged || d2.closed_loop_contract >= 0.98 ||
        sim.bellman_gap > 1e-8 || sim.final_state_norm > 1e-6) {
        std::cerr << "2D DARE LQR Bellman optimality failed: gap=" << sim.bellman_gap
                  << " final=" << sim.final_state_norm << "\n";
        return 1;
    }

    std::cout << "check_klimax_stochastic_control PASSED (Scalar DARE P=phi, 2D Bellman gap="
              << sim.bellman_gap << ")\n";
    return 0;
}
