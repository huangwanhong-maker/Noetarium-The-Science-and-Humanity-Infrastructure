// Categorical Cybernetics: Parameterized Bidirectional Optics, Actegory Compositional
// Lenses, Bellman Value Iteration as Optic Composition, and Algorithmic Pricing
// Collusion Diagnostics (`hermeneia::categorical_cybernetics`, ADR 0307).
//
// Inspired by Capucci, Gavranovic, Hedges & Rischel (2024-2026) Categorical Cybernetics
// and Value Iteration as Optic Composition.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace hermeneia::categorical_cybernetics {

// ============================================================================
// 1. Parameterized Differentiable Affine-Nonlinear Optic (Actegory Lens)
//    Forward:  y = a * x + b * p + c * x^2
//    Backward: given cotangent dy, returns (dp = dy * b, dx = dy * (a + 2*c*x))
// ============================================================================

struct ParamOptic {
  double a{1.0};   // linear state gain
  double b{1.0};   // parameter actuation gain
  double c{0.0};   // quadratic nonlinearity

  double fwd(double p, double x) const noexcept {
    return a * x + b * p + c * x * x;
  }

  // Returns {dL/dp, dL/dx} pulled back from cotangent dy
  std::pair<double, double> bwd(double /*p*/, double x, double dy) const noexcept {
    return {dy * b, dy * (a + 2.0 * c * x)};
  }
};

struct ComposedOpticEval {
  double y{0.0};
  double dp1{0.0};
  double dp2{0.0};
  double dx{0.0};
};

// Sequential composition (L2 o L1) acting on joint parameter pair (p1, p2)
inline ComposedOpticEval compose_optic_eval(const ParamOptic& L1,
                                            const ParamOptic& L2,
                                            double p1,
                                            double p2,
                                            double x,
                                            double dy) noexcept {
  const double mid = L1.fwd(p1, x);
  const double y = L2.fwd(p2, mid);
  const auto [dp2, dmid] = L2.bwd(p2, mid, dy);
  const auto [dp1, dx] = L1.bwd(p1, x, dmid);
  return {y, dp1, dp2, dx};
}

struct OpticFunctorAudit {
  double chain_rule_dx_err{0.0};
  double chain_rule_dp1_err{0.0};
  double chain_rule_dp2_err{0.0};
  double associativity_fwd_err{0.0};
  double associativity_bwd_err{0.0};
  bool optic_laws_verified{false};
};

inline OpticFunctorAudit audit_optic_composition(const ParamOptic& L1,
                                                 const ParamOptic& L2,
                                                 const ParamOptic& L3,
                                                 double p1 = 0.4,
                                                 double p2 = -0.3,
                                                 double p3 = 0.2,
                                                 double x = 0.7,
                                                 double dy = 1.5) noexcept {
  const auto ev = compose_optic_eval(L1, L2, p1, p2, x, dy);
  const double eps = 1e-6;
  auto f_comp = [&](double pp1, double pp2, double xx) {
    return L2.fwd(pp2, L1.fwd(pp1, xx));
  };
  const double num_dx = (f_comp(p1, p2, x + eps) - f_comp(p1, p2, x - eps)) / (2.0 * eps) * dy;
  const double num_dp1 = (f_comp(p1 + eps, p2, x) - f_comp(p1 - eps, p2, x)) / (2.0 * eps) * dy;
  const double num_dp2 = (f_comp(p1, p2 + eps, x) - f_comp(p1, p2 - eps, x)) / (2.0 * eps) * dy;

  // Check strict associativity: (L3 o (L2 o L1)) vs ((L3 o L2) o L1)
  const double m1 = L1.fwd(p1, x);
  const double m2 = L2.fwd(p2, m1);
  const double y_left = L3.fwd(p3, m2);
  const auto [dp3_l, dm2_l] = L3.bwd(p3, m2, dy);
  const auto [dp2_l, dm1_l] = L2.bwd(p2, m1, dm2_l);
  const auto [dp1_l, dx_l] = L1.bwd(p1, x, dm1_l);

  const auto ev23 = compose_optic_eval(L2, L3, p2, p3, m1, dy);
  const auto [dp1_r, dx_r] = L1.bwd(p1, x, ev23.dx);

  OpticFunctorAudit out{};
  out.chain_rule_dx_err = std::abs(ev.dx - num_dx);
  out.chain_rule_dp1_err = std::abs(ev.dp1 - num_dp1);
  out.chain_rule_dp2_err = std::abs(ev.dp2 - num_dp2);
  out.associativity_fwd_err = std::abs(y_left - ev23.y);
  out.associativity_bwd_err =
      std::max({std::abs(dx_l - dx_r), std::abs(dp1_l - dp1_r),
                std::abs(dp2_l - ev23.dp1), std::abs(dp3_l - ev23.dp2)});
  out.optic_laws_verified =
      (out.chain_rule_dx_err < 1e-8 && out.chain_rule_dp1_err < 1e-8 &&
       out.chain_rule_dp2_err < 1e-8 && out.associativity_fwd_err < 1e-14 &&
       out.associativity_bwd_err < 1e-14);
  return out;
}

// ============================================================================
// 2. Bellman Value Iteration as Iterated Optic Composition (Hedges-Sakamoto 2024)
//    MDP with S states, A actions, reward R[s][a], transition P[s][a][s'], gamma in (0,1).
// ============================================================================

struct BellmanOpticAudit {
  std::size_t iterations{0};
  double gamma{0.9};
  double final_bellman_residual{0.0};
  double max_contraction_ratio{0.0};  // sup_k ||V_{k+1} - V_k|| / ||V_k - V_{k-1}|| <= gamma
  bool contraction_bound_holds{false};
  std::vector<double> optimal_value{};
  std::vector<std::size_t> optimal_policy{};
  std::vector<double> residual_curve{};
};

inline BellmanOpticAudit run_bellman_optic_iteration(
    const std::vector<std::vector<double>>& R,
    const std::vector<std::vector<std::vector<double>>>& P,
    double gamma = 0.85,
    std::size_t max_iters = 200,
    double tol = 1e-12) {
  const std::size_t S = R.size();
  if (S == 0 || P.size() != S || gamma <= 0.0 || gamma >= 1.0) {
    throw std::invalid_argument("Invalid MDP specification for Bellman optic");
  }
  const std::size_t A = R[0].size();
  std::vector<double> V(S, 0.0);
  std::vector<std::size_t> pi(S, 0);

  BellmanOpticAudit out{};
  out.gamma = gamma;
  double prev_diff = 0.0;
  double max_ratio = 0.0;

  for (std::size_t it = 1; it <= max_iters; ++it) {
    std::vector<double> V_next(S, 0.0);
    double diff = 0.0;
    for (std::size_t s = 0; s < S; ++s) {
      double best_q = -1e100;
      std::size_t best_a = 0;
      for (std::size_t a = 0; a < A; ++a) {
        double ev = 0.0;
        for (std::size_t sp = 0; sp < S; ++sp) ev += P[s][a][sp] * V[sp];
        const double q = R[s][a] + gamma * ev;
        if (q > best_q) {
          best_q = q;
          best_a = a;
        }
      }
      V_next[s] = best_q;
      pi[s] = best_a;
      diff = std::max(diff, std::abs(V_next[s] - V[s]));
    }
    if (it > 1 && prev_diff > 1e-5) {
      max_ratio = std::max(max_ratio, diff / prev_diff);
    }
    if (it <= 25) out.residual_curve.push_back(diff);
    V = std::move(V_next);
    prev_diff = diff;
    out.iterations = it;
    out.final_bellman_residual = diff;
    if (diff <= tol) break;
  }

  out.max_contraction_ratio = max_ratio;
  out.contraction_bound_holds = (max_ratio <= gamma + 1e-9);
  out.optimal_value = std::move(V);
  out.optimal_policy = std::move(pi);
  return out;
}

// ============================================================================
// 3. Differentiated Bertrand Algorithmic Pricing & Collusion Index Optic
//    Linear demand q_i(p_1, p_2) = a - p_i + d * p_j  (0 <= d < 1), unit cost c >= 0.
//    Exact Nash price:     p_N = (a + c) / (2 - d)
//    Exact Monopoly price: p_M = (a + c*(1 - d)) / (2*(1 - d))
// ============================================================================

struct AlgorithmicPricingAudit {
  double nash_price{0.0};
  double monopoly_price{0.0};
  double nash_profit{0.0};
  double monopoly_profit{0.0};
  double realized_price{0.0};
  double realized_profit{0.0};
  double collusion_index_delta{0.0};  // (pi - pi_N) / (pi_M - pi_N) in [0, 1]
  double best_response_residual{0.0};
  bool nash_equilibrium_converged{false};
};

inline AlgorithmicPricingAudit audit_algorithmic_pricing(double a = 12.0,
                                                         double c = 2.0,
                                                         double subst_d = 0.5,
                                                         double collusion_weight = 0.0) {
  if (a <= c || subst_d < 0.0 || subst_d >= 0.95 || collusion_weight < 0.0 || collusion_weight > 1.0) {
    throw std::invalid_argument("Require a > c, 0 <= subst_d < 0.95, collusion_weight in [0, 1]");
  }
  auto profit = [&](double p_i, double p_j) {
    return (p_i - c) * (a - p_i + subst_d * p_j);
  };
  const double p_N = (a + c) / (2.0 - subst_d);
  const double p_M = (a + c * (1.0 - subst_d)) / (2.0 * (1.0 - subst_d));
  const double pi_N = profit(p_N, p_N);
  const double pi_M = profit(p_M, p_M);

  // Symmetric parameterized optic gradient ascent optimizing pi_i + lambda * pi_j
  // First-order condition: a - 2*p_i + d*p_j + c + lambda*d*(p_j - c) = 0
  double p = c + 1.0;
  for (int it = 0; it < 200; ++it) {
    const double grad = (a - 2.0 * p + subst_d * p + c) + collusion_weight * subst_d * (p - c);
    p += 0.25 * grad;
  }
  const double pi_real = profit(p, p);
  const double delta = (pi_M > pi_N + 1e-12) ? ((pi_real - pi_N) / (pi_M - pi_N)) : 0.0;

  // Competitive Nash best-response residual at p_N via pure optic iteration
  double pn_iter = c + 1.0;
  for (int it = 0; it < 120; ++it) {
    pn_iter = 0.5 * (a + c + subst_d * pn_iter);
  }

  AlgorithmicPricingAudit out{};
  out.nash_price = p_N;
  out.monopoly_price = p_M;
  out.nash_profit = pi_N;
  out.monopoly_profit = pi_M;
  out.realized_price = p;
  out.realized_profit = pi_real;
  out.collusion_index_delta = delta;
  out.best_response_residual = std::abs(pn_iter - p_N);
  out.nash_equilibrium_converged = (out.best_response_residual < 1e-12);
  return out;
}

}  // namespace hermeneia::categorical_cybernetics
