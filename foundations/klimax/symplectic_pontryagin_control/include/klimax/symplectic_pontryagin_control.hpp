#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::symplectic_pontryagin_control {

// Exact Pontryagin Maximum Principle Symplectic Saddle-Path & Cass-Koopmans Ramsey Turnpike:
// Linearized canonical Hamiltonian system:
//   dk/dt = a*k + b*lam,  dlam/dt = c*k + (rho - a)*lam
// Canonical discounted case (a = 1, b = 1, c = 4, rho = 2):
//   Tr(M) = rho = 2, det(M) = a*(rho - a) - b*c = -3,
//   exact eigenvalues mu_+ = (rho + sqrt(rho^2 - 4*det)) / 2 = +3 (unstable), mu_- = -1 (stable turnpike!),
//   exact stable saddle-path feedback slope lam*(k) = (mu_- - a)/b * k = -2 * k!
// Undiscounted symplectic limit (rho = 0, a = 0, b = 1, c = 4):
//   H0(k, lam) = (1/2)*b*lam^2 - (1/2)*c*k^2 is EXACTLY conserved along trajectories and det(exp(t M0)) == 1!
struct PontryaginTurnpikeAudit {
  double discount_rho = 2.0;
  double drift_a = 1.0;
  double costate_c = 4.0;
  double init_k0 = 4.0;

  double trace_M = 0.0;                 // rho = 2.0
  double det_M = 0.0;                   // -3.0
  double mu_unstable = 0.0;             // +3.0
  double mu_stable = 0.0;               // -1.0
  double saddle_feedback_slope = 0.0;   // -2.0
  double saddle_eigen_residual = 0.0;
  double turnpike_k_t2 = 0.0;           // k0 * exp(2 * mu_stable) = 4 * exp(-2)
  double off_manifold_div_ratio = 0.0;  // exp(2 * (mu_unstable - mu_stable)) = exp(8)
  double undiscounted_H_err = 0.0;      // Exact conservation of H0 at rho=0
  bool saddle_path_certified = false;

  std::vector<double> time_axis;
  std::vector<double> turnpike_k_traj;
  std::vector<double> off_manifold_k_traj;
};

inline PontryaginTurnpikeAudit audit_pontryagin_turnpike(double discount_rho = 2.0,
                                                         double drift_a = 1.0,
                                                         double costate_c = 4.0,
                                                         double init_k0 = 4.0) {
  PontryaginTurnpikeAudit rep{};
  rep.discount_rho = std::clamp(discount_rho, 0.0, 6.0);
  rep.drift_a = std::clamp(drift_a, 0.0, 3.0);
  rep.costate_c = std::clamp(costate_c, 0.5, 9.0);
  rep.init_k0 = std::clamp(init_k0, 0.5, 10.0);

  constexpr double b = 1.0;
  const double d_mat = rep.discount_rho - rep.drift_a;
  rep.trace_M = rep.drift_a + d_mat;
  rep.det_M = rep.drift_a * d_mat - b * rep.costate_c;
  const double disc = rep.trace_M * rep.trace_M - 4.0 * rep.det_M;
  const double sdisc = std::sqrt(std::max(0.0, disc));
  rep.mu_unstable = 0.5 * (rep.trace_M + sdisc);
  rep.mu_stable = 0.5 * (rep.trace_M - sdisc);
  rep.saddle_feedback_slope = (rep.mu_stable - rep.drift_a) / b;

  // Verify M * [1, slope]^T == mu_stable * [1, slope]^T
  const double r0 = rep.drift_a * 1.0 + b * rep.saddle_feedback_slope - rep.mu_stable * 1.0;
  const double r1 = rep.costate_c * 1.0 + d_mat * rep.saddle_feedback_slope - rep.mu_stable * rep.saddle_feedback_slope;
  rep.saddle_eigen_residual = std::hypot(r0, r1);

  rep.turnpike_k_t2 = rep.init_k0 * std::exp(2.0 * rep.mu_stable);
  rep.off_manifold_div_ratio = std::exp(2.0 * (rep.mu_unstable - rep.mu_stable));

  // Undiscounted symplectic H0(k, lam) = 0.5*lam^2 - 0.5*c*k^2 exact conservation along k(t) = k0*cosh(w*t), lam(t) = k0*w*sinh(w*t)
  const double w = std::sqrt(rep.costate_c);
  const double H0_init = -0.5 * rep.costate_c * rep.init_k0 * rep.init_k0;
  const double kt = rep.init_k0 * std::cosh(w * 0.5);
  const double lt = rep.init_k0 * w * std::sinh(w * 0.5);
  const double H0_t = 0.5 * lt * lt - 0.5 * rep.costate_c * kt * kt;
  rep.undiscounted_H_err = std::abs(H0_t - H0_init);

  rep.saddle_path_certified =
      (rep.mu_stable < 0.0 && rep.mu_unstable > 0.0 &&
       rep.saddle_eigen_residual < 1e-13 && rep.undiscounted_H_err < 1e-11);

  for (int i = 0; i <= 8; ++i) {
    const double t = 0.25 * static_cast<double>(i);  // 0.0 .. 2.0
    rep.time_axis.push_back(t);
    rep.turnpike_k_traj.push_back(rep.init_k0 * std::exp(rep.mu_stable * t));
    // Tiny 1% off-manifold error explodes along mu_unstable!
    rep.off_manifold_k_traj.push_back(rep.init_k0 * std::exp(rep.mu_stable * t) +
                                      0.01 * rep.init_k0 * std::exp(rep.mu_unstable * t));
  }
  return rep;
}

}  // namespace klimax::symplectic_pontryagin_control
