// Geometric Excess-Housekeeping Stochastic Thermodynamics, Exact Onsager-Hodge
// Orthogonal Entropy Production Decomposition, and Discrete Wasserstein
// Thermodynamic Speed Limits (`klimax::geometric_excess_housekeeping`, ADR 0307).
//
// Realizes Yoshimura & Ito (PRX 2023 / 2024-2025) geometric decomposition:
//   Sigma_dot_tot = Sigma_dot_ex + Sigma_dot_hk  (exact Onsager inner-product Pythagoras)
//   Sigma_dot_ex >= ||dp/dt||_1^2 / (2 * A_tot)  (discrete thermodynamic speed limit)
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace klimax::geometric_excess_housekeeping {

struct ExcessHousekeepingAudit {
  double sigma_total{0.0};
  double sigma_excess{0.0};
  double sigma_housekeeping{0.0};
  double pythagorean_residual{0.0};     // |sigma_tot - (sigma_ex + sigma_hk)|
  double onsager_orthogonality{0.0};    // |<F_ex, F_hk>_a|
  double dynamical_activity{0.0};       // A = sum_{i<j} (W_ij p_j + W_ji p_i)
  double l1_speed_sq{0.0};              // ||dp/dt||_1^2
  double speed_limit_lower_bound{0.0};  // ||dp/dt||_1^2 / (2 * A)
  double speed_limit_efficiency{0.0};   // bound / sigma_excess in [0, 1]
  bool speed_limit_satisfied{false};
  std::vector<double> dp_dt{};
  std::vector<double> potential_phi{};
};

namespace detail {

// Solve symmetric positive-semidefinite grounded linear system A*x = b (grounding last node x[n-1]=0)
inline std::vector<double> solve_grounded_laplacian(const std::vector<std::vector<double>>& L,
                                                    const std::vector<double>& b) {
  const std::size_t n = L.size();
  if (n <= 1) return std::vector<double>(n, 0.0);
  const std::size_t m = n - 1;
  std::vector<std::vector<double>> M(m, std::vector<double>(m + 1, 0.0));
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j < m; ++j) M[i][j] = L[i][j];
    M[i][m] = b[i];
  }
  for (std::size_t col = 0; col < m; ++col) {
    std::size_t piv = col;
    for (std::size_t r = col + 1; r < m; ++r) {
      if (std::abs(M[r][col]) > std::abs(M[piv][col])) piv = r;
    }
    if (std::abs(M[piv][col]) < 1e-15) continue;
    std::swap(M[piv], M[col]);
    const double diag = M[col][col];
    for (std::size_t j = col; j <= m; ++j) M[col][j] /= diag;
    for (std::size_t r = 0; r < m; ++r) {
      if (r == col) continue;
      const double f = M[r][col];
      for (std::size_t j = col; j <= m; ++j) M[r][j] -= f * M[col][j];
    }
  }
  std::vector<double> phi(n, 0.0);
  for (std::size_t i = 0; i < m; ++i) phi[i] = M[i][m];
  return phi;
}

}  // namespace detail

// W[i][j] = transition rate from j -> i (i != j), p[i] > 0 with sum p = 1.
inline ExcessHousekeepingAudit decompose_excess_housekeeping(
    const std::vector<std::vector<double>>& W,
    const std::vector<double>& p) {
  const std::size_t n = p.size();
  if (n < 2 || W.size() != n) {
    throw std::invalid_argument("Need n >= 2 states and n x n rate matrix W");
  }
  double psum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (W[i].size() != n) throw std::invalid_argument("W must be square");
    if (p[i] <= 0.0) throw std::invalid_argument("All state probabilities p[i] must be > 0");
    psum += p[i];
  }
  if (std::abs(psum - 1.0) > 1e-8) {
    throw std::invalid_argument("Probability vector p must sum to 1");
  }

  struct ActiveEdge {
    std::size_t u;
    std::size_t v;
    double J;      // net current u -> v: W[v][u]*p[u] - W[u][v]*p[v]
    double F;      // thermodynamic force ln((W[v][u]*p[u]) / (W[u][v]*p[v]))
    double a;      // Onsager conductance J / F > 0
    double act;    // edge dynamical activity W[v][u]*p[u] + W[u][v]*p[v]
  };

  std::vector<ActiveEdge> edges{};
  std::vector<double> dp(n, 0.0);
  double total_activity = 0.0;

  for (std::size_t u = 0; u < n; ++u) {
    for (std::size_t v = u + 1; v < n; ++v) {
      const double f_uv = W[v][u] * p[u];  // u -> v
      const double f_vu = W[u][v] * p[v];  // v -> u
      if (f_uv <= 1e-18 && f_vu <= 1e-18) continue;
      if (f_uv <= 1e-18 || f_vu <= 1e-18) {
        throw std::invalid_argument("Microscopic reversibility required (both directions positive)");
      }
      const double J = f_uv - f_vu;
      const double F = std::log(f_uv / f_vu);
      const double a = (std::abs(F) < 1e-12) ? 0.5 * (f_uv + f_vu) : (J / F);
      const double act = f_uv + f_vu;
      edges.push_back({u, v, J, F, a, act});
      dp[u] -= J;
      dp[v] += J;
      total_activity += act;
    }
  }

  // Weighted Onsager graph Laplacian L_a: (L_a phi)_i = sum_e B_ie a_e (B^T phi)_e
  // Here B[u][e] = -1, B[v][e] = +1 so dp = B * J = L_a * phi where F_ex = B^T phi = phi[v] - phi[u]
  std::vector<std::vector<double>> La(n, std::vector<double>(n, 0.0));
  for (const auto& e : edges) {
    La[e.u][e.u] += e.a;
    La[e.v][e.v] += e.a;
    La[e.u][e.v] -= e.a;
    La[e.v][e.u] -= e.a;
  }

  // Solve L_a phi = dp (since (B^T phi)_e = phi[v] - phi[u] and (B diag(a) B^T phi)_u = sum a_e (phi[u] - phi[v]) = -dp[u],
  // wait: dp[u] = -J_uv = -a_e F_e -> if F_ex = phi[u] - phi[v], then (L_a phi)_u = sum a_e (phi[u] - phi[v]) = -dp[u]!)
  std::vector<double> rhs(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) rhs[i] = -dp[i];
  const auto phi = detail::solve_grounded_laplacian(La, rhs);

  double sig_tot = 0.0;
  double sig_ex = 0.0;
  double sig_hk = 0.0;
  double cross = 0.0;
  for (const auto& e : edges) {
    const double f_ex = phi[e.u] - phi[e.v];
    const double f_hk = e.F - f_ex;
    sig_tot += e.a * e.F * e.F;
    sig_ex += e.a * f_ex * f_ex;
    sig_hk += e.a * f_hk * f_hk;
    cross += e.a * f_ex * f_hk;
  }

  double l1_speed = 0.0;
  for (double x : dp) l1_speed += std::abs(x);
  const double l1_sq = l1_speed * l1_speed;
  const double tsl_bound = (total_activity > 1e-15) ? (l1_sq / (2.0 * total_activity)) : 0.0;

  ExcessHousekeepingAudit out{};
  out.sigma_total = sig_tot;
  out.sigma_excess = sig_ex;
  out.sigma_housekeeping = sig_hk;
  out.pythagorean_residual = std::abs(sig_tot - (sig_ex + sig_hk));
  out.onsager_orthogonality = std::abs(cross);
  out.dynamical_activity = total_activity;
  out.l1_speed_sq = l1_sq;
  out.speed_limit_lower_bound = tsl_bound;
  out.speed_limit_efficiency = (sig_ex > 1e-15) ? (tsl_bound / sig_ex) : 0.0;
  out.speed_limit_satisfied = (sig_ex + 1e-12 >= tsl_bound);
  out.dp_dt = dp;
  out.potential_phi = phi;
  return out;
}

}  // namespace klimax::geometric_excess_housekeeping
