// Continuous-Time Quantum Walks (CTQW), Ihara Graph Zeta Function via Exact
// Bass-Hashimoto Determinant, and Ramanujan Optimal Expander Bounds
// (`ploke::quantum_walks_spectral_zeta`, ADR 0309).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ploke::quantum_walks_spectral_zeta {

namespace detail {

inline double matrix_det(std::vector<std::vector<double>> M) {
  const std::size_t n = M.size();
  double det = 1.0;
  for (std::size_t i = 0; i < n; ++i) {
    std::size_t piv = i;
    for (std::size_t r = i + 1; r < n; ++r) {
      if (std::abs(M[r][i]) > std::abs(M[piv][i])) piv = r;
    }
    if (std::abs(M[piv][i]) < 1e-18) return 0.0;
    if (piv != i) {
      std::swap(M[piv], M[i]);
      det = -det;
    }
    det *= M[i][i];
    for (std::size_t r = i + 1; r < n; ++r) {
      const double f = M[r][i] / M[i][i];
      for (std::size_t c = i + 1; c < n; ++c) M[r][c] -= f * M[i][c];
    }
  }
  return det;
}

inline std::pair<std::vector<double>, std::vector<std::vector<double>>>
symmetric_jacobi_eigensystem(std::vector<std::vector<double>> A, int max_sweeps = 100) {
  const std::size_t n = A.size();
  std::vector<std::vector<double>> V(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) V[i][i] = 1.0;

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
        for (std::size_t r = 0; r < n; ++r) {
          const double vrp = V[r][p];
          const double vrq = V[r][q];
          V[r][p] = c * vrp - s * vrq;
          V[r][q] = s * vrp + c * vrq;
        }
      }
    }
  }
  std::vector<double> eigs(n);
  for (std::size_t i = 0; i < n; ++i) eigs[i] = A[i][i];
  return {eigs, V};
}

}  // namespace detail

// ============================================================================
// 1. Continuous-Time Quantum Walk U(t) = exp(-i * t * A) vs Classical Diffusion
// ============================================================================

struct QuantumWalkAudit {
  std::size_t num_nodes{0};
  double final_time{0.0};
  double unitarity_error{0.0};      // |sum_j |psi_j(t)|^2 - 1|
  double origin_prob_quantum{0.0};
  double target_prob_quantum{0.0};
  double target_prob_classical{0.0};
  double max_target_prob_quantum{0.0};
  double revival_fidelity{0.0};     // max return prob at t > 0.2
  std::vector<double> time_grid{};
  std::vector<double> quantum_origin_curve{};
  std::vector<double> quantum_target_curve{};
  std::vector<double> classical_target_curve{};
};

inline QuantumWalkAudit simulate_ctqw(const std::vector<std::vector<double>>& adj,
                                      std::size_t start_node = 0,
                                      std::size_t target_node = 1,
                                      double t_max = 3.141592653589793,
                                      std::size_t steps = 40) {
  const std::size_t n = adj.size();
  if (n < 2 || start_node >= n || target_node >= n || steps < 4) {
    throw std::invalid_argument("Invalid adjacency matrix or walk endpoints");
  }
  // Build symmetric Laplacian L = D - A for classical continuous-time diffusion exp(-t L)
  std::vector<std::vector<double>> L(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    double deg = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      deg += adj[i][j];
      L[i][j] = -adj[i][j];
    }
    L[i][i] = deg;
  }

  const auto [eigs_A, V_A] = detail::symmetric_jacobi_eigensystem(adj);
  const auto [eigs_L, V_L] = detail::symmetric_jacobi_eigensystem(L);

  QuantumWalkAudit out{};
  out.num_nodes = n;
  out.final_time = t_max;

  for (std::size_t k = 0; k <= steps; ++k) {
    const double t = t_max * static_cast<double>(k) / static_cast<double>(steps);
    double norm_sq = 0.0;
    double p_orig = 0.0;
    double p_targ_q = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      std::complex<double> amp(0.0, 0.0);
      for (std::size_t m = 0; m < n; ++m) {
        const std::complex<double> phase(std::cos(eigs_A[m] * t), -std::sin(eigs_A[m] * t));
        amp += V_A[j][m] * V_A[start_node][m] * phase;
      }
      const double pj = std::norm(amp);
      norm_sq += pj;
      if (j == start_node) p_orig = pj;
      if (j == target_node) p_targ_q = pj;
    }

    double p_targ_c = 0.0;
    for (std::size_t m = 0; m < n; ++m) {
      p_targ_c += V_L[target_node][m] * V_L[start_node][m] * std::exp(-std::max(0.0, eigs_L[m]) * t);
    }

    out.unitarity_error = std::max(out.unitarity_error, std::abs(norm_sq - 1.0));
    out.max_target_prob_quantum = std::max(out.max_target_prob_quantum, p_targ_q);
    if (t > 0.25) out.revival_fidelity = std::max(out.revival_fidelity, p_orig);
    out.time_grid.push_back(t);
    out.quantum_origin_curve.push_back(p_orig);
    out.quantum_target_curve.push_back(p_targ_q);
    out.classical_target_curve.push_back(std::max(0.0, p_targ_c));
    if (k == steps) {
      out.origin_prob_quantum = p_orig;
      out.target_prob_quantum = p_targ_q;
      out.target_prob_classical = std::max(0.0, p_targ_c);
    }
  }
  return out;
}

// ============================================================================
// 2. Ihara Graph Zeta Function (Bass Formula) & Ramanujan Expander Audit
//    zeta_G(u)^{-1} = (1 - u^2)^{|E| - |V|} * det(I - u*A + u^2*(D - I))
// ============================================================================

struct IharaRamanujanAudit {
  std::size_t num_nodes{0};
  std::size_t num_edges{0};
  int euler_rank_r{0};                // |E| - |V|
  double max_degree{0.0};
  bool is_regular{false};
  double lambda_1{0.0};               // largest adjacency eigenvalue
  double max_nontrivial_abs_eig{0.0}; // max |lambda_i| excluding +lambda_1
  double ramanujan_bound{0.0};        // 2 * sqrt(k - 1)
  double ramanujan_margin{0.0};       // bound - max_nontrivial_abs_eig (>= 0 iff Ramanujan)
  bool is_ramanujan{false};
  double spectral_gap{0.0};           // lambda_1 - lambda_2
  double bass_inv_zeta_u{0.0};        // zeta_G(u)^{-1} via Bass formula
  double hashimoto_inv_zeta_u{0.0};   // det(I - u * B_NB) via explicit 2|E| x 2|E| Hashimoto matrix
  double bass_hashimoto_residual{0.0};
};

inline IharaRamanujanAudit audit_ihara_ramanujan(const std::vector<std::vector<double>>& adj,
                                                 double u_eval = 0.25) {
  const std::size_t n = adj.size();
  if (n < 3) throw std::invalid_argument("Need at least 3 nodes for Ihara zeta audit");

  std::vector<double> deg(n, 0.0);
  std::vector<std::pair<std::size_t, std::size_t>> dir_edges{};
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (adj[i][j] > 0.5) {
        deg[i] += 1.0;
        dir_edges.push_back({i, j});
      }
    }
  }
  const std::size_t m2 = dir_edges.size();
  const std::size_t num_edges = m2 / 2;
  const int r = static_cast<int>(num_edges) - static_cast<int>(n);

  bool regular = true;
  double d_max = deg[0];
  for (double d : deg) {
    if (std::abs(d - deg[0]) > 1e-12) regular = false;
    d_max = std::max(d_max, d);
  }

  // Adjacency eigenvalues
  auto [eigs, _V] = detail::symmetric_jacobi_eigensystem(adj);
  std::sort(eigs.begin(), eigs.end(), std::greater<double>());
  const double lam1 = eigs[0];
  double max_nontriv = 0.0;
  for (std::size_t i = 1; i < n; ++i) {
    // Exclude -lam1 only if bipartite; for standard Ramanujan check keep all i >= 1
    max_nontriv = std::max(max_nontriv, std::abs(eigs[i]));
  }
  const double ram_bound = (d_max > 1.0) ? (2.0 * std::sqrt(d_max - 1.0)) : 0.0;

  // Bass determinant formula: (1 - u^2)^{|E| - |V|} * det(I - u*A + u^2*(D - I))
  std::vector<std::vector<double>> M(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      M[i][j] = -u_eval * adj[i][j];
    }
    M[i][i] += 1.0 + u_eval * u_eval * (deg[i] - 1.0);
  }
  const double bass_inv = std::pow(1.0 - u_eval * u_eval, static_cast<double>(r)) *
                          detail::matrix_det(M);

  // Explicit 2|E| x 2|E| Hashimoto non-backtracking determinant det(I - u * B_NB)
  std::vector<std::vector<double>> H(m2, std::vector<double>(m2, 0.0));
  for (std::size_t a = 0; a < m2; ++a) {
    H[a][a] = 1.0;
    for (std::size_t b = 0; b < m2; ++b) {
      // Non-backtracking: head(a) == tail(b) and tail(a) != head(b)
      if (dir_edges[a].second == dir_edges[b].first &&
          dir_edges[a].first != dir_edges[b].second) {
        H[a][b] -= u_eval;
      }
    }
  }
  const double hash_inv = detail::matrix_det(H);

  IharaRamanujanAudit out{};
  out.num_nodes = n;
  out.num_edges = num_edges;
  out.euler_rank_r = r;
  out.max_degree = d_max;
  out.is_regular = regular;
  out.lambda_1 = lam1;
  out.max_nontrivial_abs_eig = max_nontriv;
  out.ramanujan_bound = ram_bound;
  out.ramanujan_margin = ram_bound - max_nontriv;
  out.is_ramanujan = regular && (max_nontriv <= ram_bound + 1e-11);
  out.spectral_gap = lam1 - eigs[1];
  out.bass_inv_zeta_u = bass_inv;
  out.hashimoto_inv_zeta_u = hash_inv;
  out.bass_hashimoto_residual = std::abs(bass_inv - hash_inv);
  return out;
}

}  // namespace ploke::quantum_walks_spectral_zeta
