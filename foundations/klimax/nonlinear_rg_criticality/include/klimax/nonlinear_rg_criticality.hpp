// Wilson-Kadanoff Nonlinear Renormalization Group Beta-Functions,
// Exact Critical Hyperscaling Relations, and Cusp-Catastrophe Hysteresis Loops
// (`klimax::nonlinear_rg_criticality`, ADR 0305).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace klimax::nonlinear_rg_criticality {

// ============================================================================
// 1. Critical Exponents & Exact Scaling / Hyperscaling Identities
// ============================================================================

struct CriticalExponents {
  double d{3.0};
  double nu{0.5};
  double eta{0.0};
  double alpha{0.0};
  double beta{0.5};
  double gamma{1.0};
  double delta{3.0};
  // Exact scaling law residuals (all zero at exact hyperscaling)
  double fisher_residual{0.0};      // gamma - (2 - eta)*nu
  double josephson_residual{0.0};   // d*nu - (2 - alpha)
  double rushbrooke_residual{0.0};  // alpha + 2*beta + gamma - 2
  double widom_residual{0.0};       // gamma - beta*(delta - 1)
  bool all_scaling_laws_exact{false};
};

inline CriticalExponents exponents_from_d_nu_eta(double d, double nu, double eta) {
  if (d <= 2.0 || nu <= 0.0) {
    throw std::invalid_argument("Require d > 2 and nu > 0 for hyperscaling exponents");
  }
  const double denom_delta = d - 2.0 + eta;
  if (denom_delta <= 1e-12) {
    throw std::invalid_argument("Require d - 2 + eta > 0");
  }
  CriticalExponents e{};
  e.d = d;
  e.nu = nu;
  e.eta = eta;
  e.alpha = 2.0 - d * nu;
  e.gamma = (2.0 - eta) * nu;
  e.beta = 0.5 * (d - 2.0 + eta) * nu;
  e.delta = (d + 2.0 - eta) / denom_delta;

  e.fisher_residual = std::abs(e.gamma - (2.0 - e.eta) * e.nu);
  e.josephson_residual = std::abs(e.d * e.nu - (2.0 - e.alpha));
  e.rushbrooke_residual = std::abs(e.alpha + 2.0 * e.beta + e.gamma - 2.0);
  e.widom_residual = std::abs(e.gamma - e.beta * (e.delta - 1.0));
  e.all_scaling_laws_exact =
      (e.fisher_residual < 1e-12 && e.josephson_residual < 1e-12 &&
       e.rushbrooke_residual < 1e-12 && e.widom_residual < 1e-12);
  return e;
}

// ============================================================================
// 2. Wilson-Fisher 1-Loop Nonlinear RG Flow: du/dl = eps*u - 3*u^2
// ============================================================================

struct WilsonFisherRGAudit {
  double d{3.0};
  double epsilon{1.0};
  double u_star{0.0};            // exact nontrivial fixed point eps / 3
  double beta_prime_gaussian{0.0};  // +eps (IR unstable)
  double beta_prime_wf{0.0};        // -eps (IR stable)
  double final_u_rk4{0.0};
  double final_u_exact{0.0};
  double trajectory_max_err{0.0};
  CriticalExponents exponents{};
  std::vector<double> ell_grid{};
  std::vector<double> u_flow_curve{};
};

inline WilsonFisherRGAudit audit_wilson_fisher_rg(double d = 3.0,
                                                  double u0 = 0.05,
                                                  double ell_max = 10.0,
                                                  std::size_t steps = 200) {
  if (d <= 2.0 || d >= 4.0) {
    throw std::invalid_argument("Wilson-Fisher epsilon-expansion requires 2 < d < 4");
  }
  if (u0 <= 0.0 || ell_max <= 0.0 || steps < 10) {
    throw std::invalid_argument("Invalid u0, ell_max, or steps");
  }
  const double eps = 4.0 - d;
  const double u_star = eps / 3.0;
  auto beta_u = [eps](double u) { return eps * u - 3.0 * u * u; };
  auto exact_u = [eps, u0](double ell) {
    const double e = std::exp(eps * ell);
    return (eps * u0 * e) / (eps + 3.0 * u0 * (e - 1.0));
  };

  const double dl = ell_max / static_cast<double>(steps);
  double u = u0;
  double max_err = 0.0;

  WilsonFisherRGAudit out{};
  out.d = d;
  out.epsilon = eps;
  out.u_star = u_star;
  out.beta_prime_gaussian = eps;
  out.beta_prime_wf = -eps;

  const std::size_t stride = std::max<std::size_t>(1, steps / 40);
  for (std::size_t k = 0; k <= steps; ++k) {
    const double ell = static_cast<double>(k) * dl;
    const double ue = exact_u(ell);
    max_err = std::max(max_err, std::abs(u - ue));
    if (k % stride == 0) {
      out.ell_grid.push_back(ell);
      out.u_flow_curve.push_back(u);
    }
    if (k < steps) {
      const double k1 = beta_u(u);
      const double k2 = beta_u(u + 0.5 * dl * k1);
      const double k3 = beta_u(u + 0.5 * dl * k2);
      const double k4 = beta_u(u + dl * k3);
      u += (dl / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    }
  }

  out.final_u_rk4 = u;
  out.final_u_exact = exact_u(ell_max);
  out.trajectory_max_err = max_err;
  // 1-loop Wilson-Fisher exponents: nu = 1 / (2 - eps/3), eta = eps^2 / 54 (O(eps^2) Ising N=1)
  const double nu_wf = 1.0 / (2.0 - eps / 3.0);
  const double eta_wf = (eps * eps) / 54.0;
  out.exponents = exponents_from_d_nu_eta(d, nu_wf, eta_wf);
  return out;
}

// ============================================================================
// 3. Cusp Catastrophe Potential V(x; a, b) = x^4/4 + a*x^2/2 + b*x
//    Fold Bifurcation Discriminant: Delta = 4*a^3 + 27*b^2 = 0
// ============================================================================

struct CuspHysteresisAudit {
  double a{-1.5};
  double exact_b_fold{0.0};            // (2 / (3*sqrt(3))) * (-a)^(3/2)
  double exact_hysteresis_width{0.0};  // 2 * b_fold
  double discriminant_at_fold{0.0};    // 4*a^3 + 27*b_fold^2 == 0
  double numeric_forward_jump_b{0.0};
  double numeric_backward_jump_b{0.0};
  double numeric_hysteresis_width{0.0};
  double width_error{0.0};
  std::vector<double> b_sweep{};
  std::vector<double> x_forward{};
  std::vector<double> x_backward{};
};

inline double cusp_discriminant(double a, double b) noexcept {
  return 4.0 * a * a * a + 27.0 * b * b;
}

namespace detail {

// Follow local minimum of V(x; a, b) = x^4/4 + a*x^2/2 + b*x via damped gradient/Newton flow
inline double relax_cusp_minimum(double x_init, double a, double b) {
  double x = x_init;
  // First take gentle gradient steps if sitting in concave region (3x^2 + a <= 0)
  for (int step = 0; step < 300; ++step) {
    const double g = x * x * x + a * x + b;
    const double h = 3.0 * x * x + a;
    if (std::abs(g) < 1e-13 && h > 0.0) break;
    if (h > 1e-4) {
      double dx = -g / h;
      // Guard step size so we stay in the same local basin when stable
      dx = std::clamp(dx, -0.25, 0.25);
      x += dx;
    } else {
      // Unstable spinodal region: follow negative gradient downhill
      double dx = -0.05 * g;
      if (std::abs(dx) < 1e-8) dx = (b > 0.0 ? -1e-4 : 1e-4);
      x += std::clamp(dx, -0.25, 0.25);
    }
  }
  // Polish with exact Newton on stable basin
  for (int it = 0; it < 20; ++it) {
    const double g = x * x * x + a * x + b;
    const double h = 3.0 * x * x + a;
    if (h <= 1e-9 || std::abs(g) < 1e-14) break;
    x -= g / h;
  }
  return x;
}

}  // namespace detail

inline CuspHysteresisAudit audit_cusp_hysteresis(double a = -1.5,
                                                 std::size_t grid_points = 121) {
  if (a >= -1e-6) {
    throw std::invalid_argument("Cusp hysteresis requires splitting parameter a < 0");
  }
  if (grid_points < 21) {
    throw std::invalid_argument("grid_points must be >= 21");
  }
  const double b_fold = (2.0 / (3.0 * std::sqrt(3.0))) * std::pow(-a, 1.5);
  const double b_max = 1.6 * b_fold;

  CuspHysteresisAudit out{};
  out.a = a;
  out.exact_b_fold = b_fold;
  out.exact_hysteresis_width = 2.0 * b_fold;
  out.discriminant_at_fold = std::abs(cusp_discriminant(a, b_fold));

  out.b_sweep.resize(grid_points);
  out.x_forward.resize(grid_points);
  out.x_backward.resize(grid_points);

  for (std::size_t i = 0; i < grid_points; ++i) {
    out.b_sweep[i] =
        -b_max + (2.0 * b_max) * static_cast<double>(i) / static_cast<double>(grid_points - 1);
  }

  // Forward sweep: start at b = -b_max on upper branch x > 0
  double x_cur = std::sqrt(-a) + 0.5;
  double max_fwd_jump = 0.0;
  for (std::size_t i = 0; i < grid_points; ++i) {
    const double x_next = detail::relax_cusp_minimum(x_cur, a, out.b_sweep[i]);
    if (i > 0) {
      const double jump = std::abs(x_next - x_cur);
      if (jump > max_fwd_jump) {
        max_fwd_jump = jump;
        out.numeric_forward_jump_b = 0.5 * (out.b_sweep[i - 1] + out.b_sweep[i]);
      }
    }
    x_cur = x_next;
    out.x_forward[i] = x_cur;
  }

  // Backward sweep: start at b = +b_max on lower branch x < 0
  x_cur = -std::sqrt(-a) - 0.5;
  double max_bwd_jump = 0.0;
  for (std::size_t idx = grid_points; idx-- > 0;) {
    const double x_next = detail::relax_cusp_minimum(x_cur, a, out.b_sweep[idx]);
    if (idx + 1 < grid_points) {
      const double jump = std::abs(x_next - x_cur);
      if (jump > max_bwd_jump) {
        max_bwd_jump = jump;
        out.numeric_backward_jump_b = 0.5 * (out.b_sweep[idx] + out.b_sweep[idx + 1]);
      }
    }
    x_cur = x_next;
    out.x_backward[idx] = x_cur;
  }

  out.numeric_hysteresis_width = out.numeric_forward_jump_b - out.numeric_backward_jump_b;
  out.width_error = std::abs(out.numeric_hysteresis_width - out.exact_hysteresis_width);
  return out;
}

}  // namespace klimax::nonlinear_rg_criticality
