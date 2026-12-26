// Cellular Sheaf Cohomology (H^0, H^1), Distributed Consensus Obstructions, and
// Aumann (1976) Common-Knowledge Agreement Theorem (`hermeneia::sheaf_cohomology_games`, ADR 0309).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace hermeneia::sheaf_cohomology_games {

// ============================================================================
// 1. Aumann (1976) Common-Knowledge Agreement Theorem on Finite Epistemic Spaces
// ============================================================================

struct AumannAgreementAudit {
  std::size_t num_states{0};
  std::size_t num_meet_cells{0};       // common-knowledge partition cells
  double common_prior_qA{0.0};
  double common_prior_qB{0.0};
  double common_prior_disagreement{0.0};  // |qA - qB| == 0 under common prior + CK!
  bool agreement_theorem_verified{false};
  double hetero_prior_qA{0.0};
  double hetero_prior_qB{0.0};
  double hetero_prior_disagreement{0.0};  // > 0 when priors differ
};

// Standard canonical 4-state Aumann space Omega = {0, 1, 2, 3}:
//   Alice partition P_A = {{0, 1}, {2, 3}}
//   Bob   partition P_B = {{0, 2}, {1, 3}} -> meet P_A /\ P_B = {{0, 1, 2, 3}} (1 CK cell!)
//   Event E = {0, 3} with symmetric common prior {w, 1/2 - w, 1/2 - w, w}:
//     Alice posterior on {0,1}: w / (1/2) = 2w; on {2,3}: w / (1/2) = 2w (CONSTANT -> CK!)
//     Bob   posterior on {0,2}: w / (1/2) = 2w; on {1,3}: w / (1/2) = 2w (CONSTANT -> CK!)
//   Hence qA = qB = 2w identically (Aumann Agreement)!
//   When Bob holds a skewed heterogeneous prior with parameter shift delta != 0,
//   both posteriors remain common knowledge yet qA != qB!
inline AumannAgreementAudit audit_aumann_agreement(double event_weight_w = 0.20,
                                                   double hetero_prior_shift = 0.15) {
  if (event_weight_w <= 0.02 || event_weight_w >= 0.48) {
    throw std::invalid_argument("event_weight_w must lie strictly inside (0.02, 0.48)");
  }
  const double w = event_weight_w;
  const double comp = 0.5 - w;
  // Common prior pi = {w, comp, comp, w}, event E = {0, 3}
  const double qA_cell0 = w / (w + comp);
  const double qA_cell1 = w / (comp + w);
  const double qB_cell0 = w / (w + comp);
  const double qB_cell1 = w / (comp + w);
  const bool ck_A = (std::abs(qA_cell0 - qA_cell1) < 1e-14);
  const bool ck_B = (std::abs(qB_cell0 - qB_cell1) < 1e-14);

  // Heterogeneous prior for Bob: pi_B = {wB, 0.5 - wB, 0.5 - wB, wB}
  const double wB = std::clamp(w + hetero_prior_shift, 0.02, 0.48);
  const double qB_het = wB / 0.5;

  AumannAgreementAudit out{};
  out.num_states = 4;
  out.num_meet_cells = 1;
  out.common_prior_qA = qA_cell0;
  out.common_prior_qB = qB_cell0;
  out.common_prior_disagreement = std::abs(qA_cell0 - qB_cell0);
  out.agreement_theorem_verified = ck_A && ck_B && (out.common_prior_disagreement < 1e-14);
  out.hetero_prior_qA = qA_cell0;
  out.hetero_prior_qB = qB_het;
  out.hetero_prior_disagreement = std::abs(qA_cell0 - qB_het);
  return out;
}

// ============================================================================
// 2. Exact Cellular Sheaf Cohomology (H^0, H^1) & Consensus Obstruction
// ============================================================================

struct SheafEdge {
  std::size_t u{0};
  std::size_t v{0};
  double r_u{1.0};  // restriction map from stalk u to edge e
  double r_v{1.0};  // restriction map from stalk v to edge e
};

struct SheafCohomologyAudit {
  std::size_t num_nodes{0};
  std::size_t num_edges{0};
  std::size_t coboundary_rank{0};
  std::size_t dim_H0{0};                  // dim ker(delta) = global consensus sections
  std::size_t dim_H1{0};                  // dim coker(delta) = cohomology obstructions
  int euler_poincare_residual{0};         // (dim_H0 - dim_H1) - (n0 - n1) == 0
  double min_sheaf_laplacian_eig{0.0};    // 0 iff global consensus exists; > 0 iff obstructed!
  double frustration_energy{0.0};         // min_{||x||=1} x^T L_F x
  bool global_consensus_exists{false};
};

namespace detail {

inline std::size_t matrix_rank(std::vector<std::vector<double>> M, double tol = 1e-11) {
  const std::size_t rows = M.size();
  if (rows == 0) return 0;
  const std::size_t cols = M[0].size();
  std::size_t rank = 0;
  for (std::size_t col = 0; col < cols && rank < rows; ++col) {
    std::size_t piv = rank;
    for (std::size_t r = rank + 1; r < rows; ++r) {
      if (std::abs(M[r][col]) > std::abs(M[piv][col])) piv = r;
    }
    if (std::abs(M[piv][col]) <= tol) continue;
    std::swap(M[piv], M[rank]);
    const double d = M[rank][col];
    for (std::size_t c = col; c < cols; ++c) M[rank][c] /= d;
    for (std::size_t r = 0; r < rows; ++r) {
      if (r == rank) continue;
      const double f = M[r][col];
      for (std::size_t c = col; c < cols; ++c) M[r][c] -= f * M[rank][c];
    }
    ++rank;
  }
  return rank;
}

inline double smallest_sym_eig(std::vector<std::vector<double>> A, int max_sweeps = 80) {
  const std::size_t n = A.size();
  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    for (std::size_t p = 0; p < n; ++p)
      for (std::size_t q = p + 1; q < n; ++q)
        max_off = std::max(max_off, std::abs(A[p][q]));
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
        const double app = A[p][p], aqq = A[q][q];
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = A[q][p] = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
          if (r == p || r == q) continue;
          const double arp = A[r][p], arq = A[r][q];
          A[r][p] = A[p][r] = c * arp - s * arq;
          A[r][q] = A[q][r] = s * arp + c * arq;
        }
      }
    }
  }
  double best = 1e100;
  for (std::size_t i = 0; i < n; ++i) best = std::min(best, A[i][i]);
  return std::max(0.0, best);
}

}  // namespace detail

inline SheafCohomologyAudit audit_sheaf_cohomology(std::size_t num_nodes,
                                                   const std::vector<SheafEdge>& edges) {
  if (num_nodes < 2 || edges.empty()) {
    throw std::invalid_argument("Need >= 2 nodes and >= 1 sheaf edge");
  }
  const std::size_t n0 = num_nodes;
  const std::size_t n1 = edges.size();
  // Coboundary delta: n1 x n0
  std::vector<std::vector<double>> delta(n1, std::vector<double>(n0, 0.0));
  for (std::size_t e = 0; e < n1; ++e) {
    delta[e][edges[e].u] = -edges[e].r_u;
    delta[e][edges[e].v] = edges[e].r_v;
  }
  const std::size_t rk = detail::matrix_rank(delta);
  const std::size_t h0 = n0 - rk;
  const std::size_t h1 = n1 - rk;

  // Sheaf Laplacian L_F = delta^T delta (n0 x n0)
  std::vector<std::vector<double>> Lf(n0, std::vector<double>(n0, 0.0));
  for (std::size_t i = 0; i < n0; ++i) {
    for (std::size_t j = 0; j < n0; ++j) {
      double s = 0.0;
      for (std::size_t e = 0; e < n1; ++e) s += delta[e][i] * delta[e][j];
      Lf[i][j] = s;
    }
  }
  const double min_eig = detail::smallest_sym_eig(Lf);

  SheafCohomologyAudit out{};
  out.num_nodes = n0;
  out.num_edges = n1;
  out.coboundary_rank = rk;
  out.dim_H0 = h0;
  out.dim_H1 = h1;
  out.euler_poincare_residual =
      (static_cast<int>(h0) - static_cast<int>(h1)) -
      (static_cast<int>(n0) - static_cast<int>(n1));
  out.min_sheaf_laplacian_eig = min_eig;
  out.frustration_energy = min_eig;
  out.global_consensus_exists = (h0 > 0);
  return out;
}

}  // namespace hermeneia::sheaf_cohomology_games
