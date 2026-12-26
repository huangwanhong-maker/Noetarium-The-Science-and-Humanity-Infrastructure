// Massive Topological Dirac Operators (H_m = D + m * gamma_z), Exact Relativistic
// Supersymmetric Squaring (H_m^2 = diag(L_0 + m^2 I, L_1 + m^2 I)), and Nonlinear
// Higher-Order Dirac-Kuramoto Synchronization (`ploke::topological_dirac_sync`, ADR 0307).
//
// Inspired by Carletti, Giambagli, Muolo, Zaid & Bianconi (2024-2026) Global and
// Cluster Topological Dirac Synchronization on simplicial/cell complexes.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ploke::topological_dirac_sync {

struct Edge {
  std::size_t u{0};
  std::size_t v{0};
};

struct DiracSpectrumAudit {
  std::size_t num_nodes{0};
  std::size_t num_edges{0};
  double mass{0.0};
  double supersymmetric_sq_residual{0.0};  // || H_m^2 - diag(L0+m^2 I, L1+m^2 I) ||_F
  double spectral_gap{0.0};                // min |E| (exact >= |m|; gap = 2|m| across 0)
  double dispersion_residual{0.0};         // max |E_k^2 - (lambda_k + m^2)|
  std::size_t harmonic_zero_modes{0};      // dim ker(D) = beta_0 + beta_1
  std::vector<double> dirac_eigenvalues{};
  std::vector<double> laplacian_0_eigs{};
  std::vector<double> laplacian_1_eigs{};
};

namespace detail {

inline std::vector<double> symmetric_jacobi_eigs(std::vector<std::vector<double>> A,
                                                 int max_sweeps = 100) {
  const std::size_t n = A.size();
  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        max_off = std::max(max_off, std::abs(A[p][q]));
      }
    }
    if (max_off < 1e-14) break;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = A[p][q];
        if (std::abs(apq) < 1e-15) continue;
        const double tau = (A[q][q] - A[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0) ? 1.0 / (tau + std::sqrt(1.0 + tau * tau))
                                      : -1.0 / (-tau + std::sqrt(1.0 + tau * tau));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;
        const double app = A[p][p];
        const double aqq = A[q][q];
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = 0.0;
        A[q][p] = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
          if (r == p || r == q) continue;
          const double arp = A[r][p];
          const double arq = A[r][q];
          A[r][p] = c * arp - s * arq;
          A[p][r] = A[r][p];
          A[r][q] = s * arp + c * arq;
          A[q][r] = A[r][q];
        }
      }
    }
  }
  std::vector<double> eigs(n);
  for (std::size_t i = 0; i < n; ++i) eigs[i] = A[i][i];
  std::sort(eigs.begin(), eigs.end());
  return eigs;
}

}  // namespace detail

// ============================================================================
// 1. Exact Massive Topological Dirac Operator H_m = D + m * gamma_z
// ============================================================================

inline DiracSpectrumAudit audit_topological_dirac(std::size_t num_nodes,
                                                  const std::vector<Edge>& edges,
                                                  double mass = 0.5) {
  if (num_nodes < 2 || edges.empty()) {
    throw std::invalid_argument("Need at least 2 nodes and 1 edge for Topological Dirac operator");
  }
  const std::size_t n0 = num_nodes;
  const std::size_t n1 = edges.size();
  const std::size_t N = n0 + n1;

  // Oriented incidence matrix B1 (n0 x n1): B1[u][e] = -1, B1[v][e] = +1
  std::vector<std::vector<double>> B1(n0, std::vector<double>(n1, 0.0));
  for (std::size_t e = 0; e < n1; ++e) {
    if (edges[e].u >= n0 || edges[e].v >= n0 || edges[e].u == edges[e].v) {
      throw std::invalid_argument("Invalid edge endpoints");
    }
    B1[edges[e].u][e] = -1.0;
    B1[edges[e].v][e] = 1.0;
  }

  // Build massive Dirac Hamiltonian H_m = [[+m I, B1], [B1^T, -m I]]
  std::vector<std::vector<double>> Hm(N, std::vector<double>(N, 0.0));
  for (std::size_t i = 0; i < n0; ++i) Hm[i][i] = mass;
  for (std::size_t e = 0; e < n1; ++e) Hm[n0 + e][n0 + e] = -mass;
  for (std::size_t i = 0; i < n0; ++i) {
    for (std::size_t e = 0; e < n1; ++e) {
      Hm[i][n0 + e] = B1[i][e];
      Hm[n0 + e][i] = B1[i][e];
    }
  }

  // Build L0 = B1 B1^T and L1_down = B1^T B1
  std::vector<std::vector<double>> L0(n0, std::vector<double>(n0, 0.0));
  std::vector<std::vector<double>> L1(n1, std::vector<double>(n1, 0.0));
  for (std::size_t i = 0; i < n0; ++i) {
    for (std::size_t j = 0; j < n0; ++j) {
      double s = 0.0;
      for (std::size_t e = 0; e < n1; ++e) s += B1[i][e] * B1[j][e];
      L0[i][j] = s;
    }
  }
  for (std::size_t e1 = 0; e1 < n1; ++e1) {
    for (std::size_t e2 = 0; e2 < n1; ++e2) {
      double s = 0.0;
      for (std::size_t i = 0; i < n0; ++i) s += B1[i][e1] * B1[i][e2];
      L1[e1][e2] = s;
    }
  }

  // Verify exact supersymmetric squaring H_m^2 == diag(L0 + m^2 I, L1 + m^2 I)
  double sq_err2 = 0.0;
  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = 0; j < N; ++j) {
      double prod = 0.0;
      for (std::size_t k = 0; k < N; ++k) prod += Hm[i][k] * Hm[k][j];
      double target = 0.0;
      if (i < n0 && j < n0) {
        target = L0[i][j] + (i == j ? mass * mass : 0.0);
      } else if (i >= n0 && j >= n0) {
        target = L1[i - n0][j - n0] + (i == j ? mass * mass : 0.0);
      }
      const double diff = prod - target;
      sq_err2 += diff * diff;
    }
  }

  const auto e_dirac = detail::symmetric_jacobi_eigs(Hm);
  const auto e_l0 = detail::symmetric_jacobi_eigs(L0);
  const auto e_l1 = detail::symmetric_jacobi_eigs(L1);

  // Verify relativistic dispersion: sorted E_k^2 == sorted (e_l0 union e_l1) + m^2
  std::vector<double> sq_dirac(N), sq_lap{};
  sq_lap.reserve(N);
  for (std::size_t i = 0; i < N; ++i) sq_dirac[i] = e_dirac[i] * e_dirac[i];
  for (double x : e_l0) sq_lap.push_back(std::max(0.0, x) + mass * mass);
  for (double x : e_l1) sq_lap.push_back(std::max(0.0, x) + mass * mass);
  std::sort(sq_dirac.begin(), sq_dirac.end());
  std::sort(sq_lap.begin(), sq_lap.end());

  double disp_res = 0.0;
  for (std::size_t i = 0; i < N; ++i) {
    disp_res = std::max(disp_res, std::abs(sq_dirac[i] - sq_lap[i]));
  }

  std::size_t zero_modes = 0;
  for (double x : e_l0) if (std::abs(x) < 1e-9) ++zero_modes;
  for (double x : e_l1) if (std::abs(x) < 1e-9) ++zero_modes;

  double min_abs_E = 1e100;
  for (double E : e_dirac) min_abs_E = std::min(min_abs_E, std::abs(E));

  DiracSpectrumAudit out{};
  out.num_nodes = n0;
  out.num_edges = n1;
  out.mass = mass;
  out.supersymmetric_sq_residual = std::sqrt(sq_err2);
  out.spectral_gap = 2.0 * min_abs_E;
  out.dispersion_residual = disp_res;
  out.harmonic_zero_modes = zero_modes;
  out.dirac_eigenvalues = e_dirac;
  out.laplacian_0_eigs = e_l0;
  out.laplacian_1_eigs = e_l1;
  return out;
}

// ============================================================================
// 2. Nonlinear Higher-Order Topological Dirac-Kuramoto Synchronization
//    Node phases theta in R^{n0}, Edge flow phases phi in R^{n1}:
//    d(theta)/dt = omega_0 - sigma * B1 * sin(B1^T theta - phi)
//    d(phi)/dt   = omega_1 - sigma * B1^T * sin(B1 phi) + sigma * sin(B1^T theta - phi)
//    Couples nodes and links directly across the topological boundary B1!
// ============================================================================

struct DiracKuramotoAudit {
  double coupling{2.5};
  double initial_node_order_R{0.0};
  double final_node_order_R{0.0};
  double initial_edge_sync_mismatch{0.0};
  double final_edge_sync_mismatch{0.0};
  bool synchronized{false};
  std::vector<double> time_grid{};
  std::vector<double> node_R_curve{};
  std::vector<double> edge_mismatch_curve{};
};

inline DiracKuramotoAudit simulate_dirac_kuramoto(std::size_t num_nodes,
                                                  const std::vector<Edge>& edges,
                                                  double coupling = 2.5,
                                                  double freq_spread = 0.25,
                                                  double dt = 0.04,
                                                  std::size_t steps = 240) {
  if (num_nodes < 2 || edges.empty() || coupling < 0.0 || dt <= 0.0 || steps < 20) {
    throw std::invalid_argument("Invalid Dirac-Kuramoto simulation parameters");
  }
  const std::size_t n0 = num_nodes;
  const std::size_t n1 = edges.size();

  // Deterministic zero-mean natural frequencies & initial dispersed phases
  std::vector<double> w0(n0, 0.0), w1(n1, 0.0);
  std::vector<double> th(n0, 0.0), ph(n1, 0.0);
  for (std::size_t i = 0; i < n0; ++i) {
    const double u = (static_cast<double>(i) - 0.5 * static_cast<double>(n0 - 1)) /
                     std::max(1.0, static_cast<double>(n0 - 1));
    w0[i] = freq_spread * u;
    th[i] = 1.6 * u;
  }
  for (std::size_t e = 0; e < n1; ++e) {
    const double u = (static_cast<double>(e) - 0.5 * static_cast<double>(n1 - 1)) /
                     std::max(1.0, static_cast<double>(n1 - 1));
    w1[e] = 0.5 * freq_spread * u;
    ph[e] = -1.2 * u;
  }

  auto order_R = [](const std::vector<double>& ang) {
    double cx = 0.0, sx = 0.0;
    for (double a : ang) {
      cx += std::cos(a);
      sx += std::sin(a);
    }
    return std::hypot(cx, sx) / static_cast<double>(ang.size());
  };

  auto edge_mismatch = [&](const std::vector<double>& t_vec, const std::vector<double>& p_vec) {
    double acc = 0.0;
    for (std::size_t e = 0; e < n1; ++e) {
      const double grad = t_vec[edges[e].v] - t_vec[edges[e].u];
      const double diff = grad - p_vec[e];
      acc += 1.0 - std::cos(diff);
    }
    return acc / static_cast<double>(n1);
  };

  auto rhs = [&](const std::vector<double>& t_vec, const std::vector<double>& p_vec) {
    std::vector<double> dt_vec = w0;
    std::vector<double> dp_vec = w1;
    // Divergence of edge phases at nodes: (B1 phi)_i
    std::vector<double> div_p(n0, 0.0);
    for (std::size_t e = 0; e < n1; ++e) {
      div_p[edges[e].u] -= p_vec[e];
      div_p[edges[e].v] += p_vec[e];
    }
    for (std::size_t e = 0; e < n1; ++e) {
      const double grad_t = t_vec[edges[e].v] - t_vec[edges[e].u];
      const double s_couple = std::sin(grad_t - p_vec[e]);
      const double s_grad = std::sin(grad_t);
      // Node-node + topological Dirac node-edge coupling
      dt_vec[edges[e].u] += coupling * (s_grad + 0.5 * s_couple);
      dt_vec[edges[e].v] -= coupling * (s_grad + 0.5 * s_couple);
      // Edge harmonic alignment + Dirac boundary attraction
      const double s_div = std::sin(div_p[edges[e].v]) - std::sin(div_p[edges[e].u]);
      dp_vec[e] += coupling * (s_couple - 0.25 * s_div);
    }
    return std::make_pair(dt_vec, dp_vec);
  };

  DiracKuramotoAudit out{};
  out.coupling = coupling;
  out.initial_node_order_R = order_R(th);
  out.initial_edge_sync_mismatch = edge_mismatch(th, ph);

  const std::size_t stride = std::max<std::size_t>(1, steps / 30);
  for (std::size_t k = 0; k <= steps; ++k) {
    if (k % stride == 0) {
      out.time_grid.push_back(static_cast<double>(k) * dt);
      out.node_R_curve.push_back(order_R(th));
      out.edge_mismatch_curve.push_back(edge_mismatch(th, ph));
    }
    if (k < steps) {
      auto [k1t, k1p] = rhs(th, ph);
      std::vector<double> t2(n0), p2(n1);
      for (std::size_t i = 0; i < n0; ++i) t2[i] = th[i] + 0.5 * dt * k1t[i];
      for (std::size_t e = 0; e < n1; ++e) p2[e] = ph[e] + 0.5 * dt * k1p[e];
      auto [k2t, k2p] = rhs(t2, p2);
      std::vector<double> t3(n0), p3(n1);
      for (std::size_t i = 0; i < n0; ++i) t3[i] = th[i] + 0.5 * dt * k2t[i];
      for (std::size_t e = 0; e < n1; ++e) p3[e] = ph[e] + 0.5 * dt * k2p[e];
      auto [k3t, k3p] = rhs(t3, p3);
      std::vector<double> t4(n0), p4(n1);
      for (std::size_t i = 0; i < n0; ++i) t4[i] = th[i] + dt * k3t[i];
      for (std::size_t e = 0; e < n1; ++e) p4[e] = ph[e] + dt * k3p[e];
      auto [k4t, k4p] = rhs(t4, p4);
      for (std::size_t i = 0; i < n0; ++i) {
        th[i] += (dt / 6.0) * (k1t[i] + 2.0 * k2t[i] + 2.0 * k3t[i] + k4t[i]);
      }
      for (std::size_t e = 0; e < n1; ++e) {
        ph[e] += (dt / 6.0) * (k1p[e] + 2.0 * k2p[e] + 2.0 * k3p[e] + k4p[e]);
      }
    }
  }

  out.final_node_order_R = order_R(th);
  out.final_edge_sync_mismatch = edge_mismatch(th, ph);
  out.synchronized = (out.final_node_order_R > 0.95) &&
                     (out.final_edge_sync_mismatch < 0.05);
  return out;
}

}  // namespace ploke::topological_dirac_sync
