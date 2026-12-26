// Symplectic Goodwin Predator-Prey Macroeconomic Cycles, Wilson-Kadanoff Macro
// Critical Scaling, and Credit-Leverage Cusp-Catastrophe Hysteresis
// (`economics::symplectic_cycles`, ADR 0306).
//
// Composes `ploke::symplectic_integrators` and `klimax::nonlinear_rg_criticality`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <klimax/nonlinear_rg_criticality.hpp>
#include <ploke/symplectic_integrators.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace economics::symplectic_cycles {

// ============================================================================
// 1. Symplectic Goodwin (1967) Wage-Share / Employment Cycle in Darboux Log-Coords
//    q = ln(u) (log wage share), p = ln(v) (log employment rate)
//    H(q, p) = T(p) + V(q) = (delta*e^p - gamma*p) + (beta*e^q - alpha*q)
//    dq/dt = dH/dp = delta*e^p - gamma, dp/dt = -dH/dq = alpha - beta*e^q
// ============================================================================

struct SymplecticGoodwinAudit {
  double eq_wage_share{0.0};       // u* = alpha / beta
  double eq_employment{0.0};       // v* = gamma / delta
  double initial_hamiltonian{0.0};
  double min_hamiltonian{0.0};     // H(ln u*, ln v*)
  double euler_max_H_err{0.0};
  double verlet_max_H_err{0.0};
  double yoshida4_max_H_err{0.0};
  double yoshida_symplectic_err{0.0};
  double yoshida_det_err{0.0};
  double euler_det_err{0.0};
  bool symplectic_dominates_euler{false};
  std::vector<double> time_grid{};
  std::vector<double> yoshida_u_curve{};
  std::vector<double> yoshida_v_curve{};
  std::vector<double> euler_H_err_curve{};
  std::vector<double> yoshida_H_err_curve{};
};

inline SymplecticGoodwinAudit audit_symplectic_goodwin(double alpha = 1.0,
                                                       double beta = 1.5,
                                                       double gamma = 0.8,
                                                       double delta = 1.2,
                                                       double u0 = 0.85,
                                                       double v0 = 0.80,
                                                       double dt = 0.06,
                                                       std::size_t steps = 400) {
  if (alpha <= 0.0 || beta <= 0.0 || gamma <= 0.0 || delta <= 0.0 ||
      u0 <= 0.0 || v0 <= 0.0 || dt <= 0.0 || steps < 20) {
    throw std::invalid_argument("Goodwin parameters, initial states, and dt must be positive");
  }
  using ploke::symplectic_integrators::PhasePoint;
  using ploke::symplectic_integrators::audit_symplecticity;
  using ploke::symplectic_integrators::step_explicit_euler;
  using ploke::symplectic_integrators::step_stormer_verlet;
  using ploke::symplectic_integrators::step_yoshida4;

  auto goodwin_H = [alpha, beta, gamma, delta](const PhasePoint& z) {
    const double q = z.q[0];
    const double p = z.p[0];
    return (delta * std::exp(p) - gamma * p) + (beta * std::exp(q) - alpha * q);
  };
  auto grad_T = [gamma, delta](const std::vector<double>& p) {
    return std::vector<double>{delta * std::exp(p[0]) - gamma};
  };
  auto grad_V = [alpha, beta](const std::vector<double>& q) {
    return std::vector<double>{beta * std::exp(q[0]) - alpha};
  };

  const double u_star = alpha / beta;
  const double v_star = gamma / delta;
  const PhasePoint z_eq{{std::log(u_star)}, {std::log(v_star)}};
  const PhasePoint z0{{std::log(u0)}, {std::log(v0)}};

  SymplecticGoodwinAudit out{};
  out.eq_wage_share = u_star;
  out.eq_employment = v_star;
  out.initial_hamiltonian = goodwin_H(z0);
  out.min_hamiltonian = goodwin_H(z_eq);

  PhasePoint ze = z0;
  PhasePoint zv = z0;
  PhasePoint zy = z0;
  const std::size_t stride = std::max<std::size_t>(1, steps / 40);

  for (std::size_t k = 0; k <= steps; ++k) {
    const double ee = std::abs(goodwin_H(ze) - out.initial_hamiltonian);
    const double ev = std::abs(goodwin_H(zv) - out.initial_hamiltonian);
    const double ey = std::abs(goodwin_H(zy) - out.initial_hamiltonian);
    out.euler_max_H_err = std::max(out.euler_max_H_err, ee);
    out.verlet_max_H_err = std::max(out.verlet_max_H_err, ev);
    out.yoshida4_max_H_err = std::max(out.yoshida4_max_H_err, ey);

    if (k % stride == 0) {
      out.time_grid.push_back(static_cast<double>(k) * dt);
      out.yoshida_u_curve.push_back(std::exp(zy.q[0]));
      out.yoshida_v_curve.push_back(std::exp(zy.p[0]));
      out.euler_H_err_curve.push_back(ee);
      out.yoshida_H_err_curve.push_back(ey);
    }
    if (k < steps) {
      ze = step_explicit_euler(ze, dt, grad_T, grad_V);
      zv = step_stormer_verlet(zv, dt, grad_T, grad_V);
      zy = step_yoshida4(zy, dt, grad_T, grad_V);
    }
  }

  const auto sym_y = audit_symplecticity(z0, [&](const PhasePoint& pt) {
    return step_yoshida4(pt, dt, grad_T, grad_V);
  });
  const auto sym_e = audit_symplecticity(z0, [&](const PhasePoint& pt) {
    return step_explicit_euler(pt, dt, grad_T, grad_V);
  });
  out.yoshida_symplectic_err = sym_y.symplectic_form_error;
  out.yoshida_det_err = sym_y.det_error;
  out.euler_det_err = sym_e.det_error;
  out.symplectic_dominates_euler =
      (out.yoshida4_max_H_err < 1e-5) &&
      (out.euler_max_H_err > 100.0 * out.yoshida4_max_H_err) &&
      sym_y.is_symplectic;
  return out;
}

// ============================================================================
// 2. Credit-Leverage Cusp Catastrophe & Wilson-Kadanoff Macro Criticality
// ============================================================================

struct MacroCuspRGAudit {
  double leverage_splitting_a{-1.5};
  double exact_crisis_threshold_b{0.0};
  double exact_rescue_hysteresis_width{0.0};
  double numeric_hysteresis_width{0.0};
  double wf_u_star{0.0};
  double wf_nu{0.0};
  double wf_beta{0.0};
  double wf_gamma{0.0};
  double wf_delta{0.0};
  bool all_scaling_laws_exact{false};
  std::vector<double> b_sweep{};
  std::vector<double> x_forward{};
  std::vector<double> x_backward{};
};

inline MacroCuspRGAudit audit_macro_cusp_rg(double leverage_coupling = 2.5,
                                            double effective_dim = 3.0) {
  if (leverage_coupling <= 1.05) {
    throw std::invalid_argument("leverage_coupling must exceed 1.05 for bistable cusp crisis");
  }
  const double a = -(leverage_coupling - 1.0);
  const auto cusp = klimax::nonlinear_rg_criticality::audit_cusp_hysteresis(a, 161);
  const auto wf = klimax::nonlinear_rg_criticality::audit_wilson_fisher_rg(effective_dim, 0.05, 10.0, 200);

  MacroCuspRGAudit out{};
  out.leverage_splitting_a = a;
  out.exact_crisis_threshold_b = cusp.exact_b_fold;
  out.exact_rescue_hysteresis_width = cusp.exact_hysteresis_width;
  out.numeric_hysteresis_width = cusp.numeric_hysteresis_width;
  out.wf_u_star = wf.u_star;
  out.wf_nu = wf.exponents.nu;
  out.wf_beta = wf.exponents.beta;
  out.wf_gamma = wf.exponents.gamma;
  out.wf_delta = wf.exponents.delta;
  out.all_scaling_laws_exact = wf.exponents.all_scaling_laws_exact;
  out.b_sweep = cusp.b_sweep;
  out.x_forward = cusp.x_forward;
  out.x_backward = cusp.x_backward;
  return out;
}

}  // namespace economics::symplectic_cycles
