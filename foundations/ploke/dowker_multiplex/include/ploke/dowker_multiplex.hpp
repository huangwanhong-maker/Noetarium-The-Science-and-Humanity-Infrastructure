// Weighted Dowker Complexes, Four-Way Boolean-Cube Reconstruction Obstructions, and
// Multiplex Supra-Laplacian Structural Transitions (`ploke::dowker_multiplex`).
//
// Realizes the user's original algebraic-topological formalisms:
//   - Weighted Dowker dual complexes D_row(R, theta) and D_col(R, theta) with exact homology
//     duality beta_k(D_row) == beta_k(D_col) via ploke::sheaf_gauge::build_hodge_dirac,
//   - Universal Boolean-cube alternating parity trade & 4-way reconstruction obstruction
//     (exact zero (d-1)-marginal difference despite strictly positive d-way joint separation)
//     plus lossless 2D witness-triangle recovery,
//   - Multiplex supra-Laplacian L(D_x) = diag(L^(1),...,L^(M)) + D_x (K_M - I_M) kron I_N
//     and Radicchi-Arenas algebraic connectivity structural phase transition lambda_2(D_x).
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <calx/linalg/eigen.hpp>
#include <morphe/topology/cw_complex.hpp>
#include <ploke/sheaf_gauge.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ploke::dowker_multiplex {

using DenseMat = ploke::sheaf_gauge::DenseMat;

// ============================================================================
// 1. Dual Weighted Dowker 2-Complexes & Exact Dowker Homology Duality
// ============================================================================

struct DowkerDualityReport {
  std::size_t row_vertices = 0, row_edges = 0, row_faces = 0;
  std::size_t col_vertices = 0, col_edges = 0, col_faces = 0;
  std::size_t row_betti0 = 0, row_betti1 = 0;
  std::size_t col_betti0 = 0, col_betti1 = 0;
  bool betti0_duality_holds = false;
  bool betti1_duality_holds = false;
};

namespace detail {

// Build 2-skeleton of the Dowker complex whose vertices are active rows (having >=1 col >= theta);
// an edge {i, j} exists iff some column c has R[i][c] >= theta and R[j][c] >= theta;
// a triangular 2-cell {i, j, k} exists iff some column c witnesses all three.
inline morphe::topology::CWComplex build_one_dowker(const DenseMat& R, double theta) {
  const std::size_t m = R.size();
  const std::size_t n = (m > 0) ? R[0].size() : 0;
  std::vector<std::size_t> active_rows;
  for (std::size_t i = 0; i < m; ++i) {
    bool act = false;
    for (std::size_t c = 0; c < n; ++c) {
      if (R[i][c] >= theta) {
        act = true;
        break;
      }
    }
    if (act) active_rows.push_back(i);
  }
  const std::size_t V = active_rows.size();
  morphe::topology::CWComplex X;
  X.vertices = V;
  if (V == 0) return X;

  std::map<std::pair<std::size_t, std::size_t>, std::size_t> edge_idx;
  std::set<std::array<std::size_t, 3>> tri_set;

  for (std::size_t c = 0; c < n; ++c) {
    std::vector<std::size_t> cover;
    for (std::size_t vi = 0; vi < V; ++vi) {
      if (R[active_rows[vi]][c] >= theta) cover.push_back(vi);
    }
    for (std::size_t a = 0; a < cover.size(); ++a) {
      for (std::size_t b = a + 1; b < cover.size(); ++b) {
        const auto key = std::make_pair(cover[a], cover[b]);
        if (!edge_idx.count(key)) {
          const std::size_t eid = X.edges.size();
          edge_idx[key] = eid;
          X.edges.push_back({cover[a], cover[b]});
        }
      }
    }
    for (std::size_t a = 0; a < cover.size(); ++a) {
      for (std::size_t b = a + 1; b < cover.size(); ++b) {
        for (std::size_t d = b + 1; d < cover.size(); ++d) {
          tri_set.insert({cover[a], cover[b], cover[d]});
        }
      }
    }
  }
  for (const auto& t : tri_set) {
    const std::size_t e_ab = edge_idx[{t[0], t[1]}];
    const std::size_t e_bc = edge_idx[{t[1], t[2]}];
    const std::size_t e_ac = edge_idx[{t[0], t[2]}];
    X.faces.push_back({t[0], {{e_ab, +1}, {e_bc, +1}, {e_ac, -1}}});
  }
  X.validate();
  return X;
}

}  // namespace detail

inline DowkerDualityReport audit_dowker_duality(const DenseMat& relation_matrix, double theta) {
  if (relation_matrix.empty() || relation_matrix[0].empty()) {
    throw std::invalid_argument("audit_dowker_duality: non-empty bipartite matrix required");
  }
  const auto D_row = detail::build_one_dowker(relation_matrix, theta);
  const auto D_col = detail::build_one_dowker(ploke::sheaf_gauge::detail::transpose(relation_matrix), theta);
  const auto h_row = ploke::sheaf_gauge::build_hodge_dirac(D_row);
  const auto h_col = ploke::sheaf_gauge::build_hodge_dirac(D_col);
  return DowkerDualityReport{
      D_row.vertices, D_row.edges.size(), D_row.faces.size(),
      D_col.vertices, D_col.edges.size(), D_col.faces.size(),
      h_row.betti0, h_row.betti1,
      h_col.betti0, h_col.betti1,
      h_row.betti0 == h_col.betti0,
      h_row.betti1 == h_col.betti1,
  };
}

// ============================================================================
// 2. Four-Way Boolean-Cube Parity Trade Reconstruction Obstruction & Witness Lift
//    On d = 3 binary variables (8 joint configurations in {0,1}^3):
//      w_even(x) = base + delta   if popcount(x) is even, else base - delta
//      w_odd(x)  = base - delta   if popcount(x) is even, else base + delta
//    Every 1-way AND 2-way marginal projection of w_even and w_odd is IDENTICAL (diff = 0),
//    yet the full joint L1 distance is 16 * delta > 0!
//    Attaching the 2D witness-triangle parity coordinate restores exact lossless decoding!
// ============================================================================

struct FourWayObstructionReport {
  double max_pairwise_marginal_diff = 0.0;  // exact 0.0 across all 3 pairs of variables!
  double joint_l1_separation = 0.0;         // exact 16 * delta > 0!
  double witness_triangle_recovery_err = 0.0;  // exact 0.0 after 2D witness triangle lift!
  bool obstruction_witnessed = false;
};

inline FourWayObstructionReport audit_fourway_dowker_obstruction(double base_weight = 2.0,
                                                                 double trade_delta = 0.75) {
  if (!(base_weight > trade_delta && trade_delta > 0.0)) {
    throw std::invalid_argument("audit_fourway_dowker_obstruction: require base_weight > trade_delta > 0");
  }
  std::array<double, 8> w_even{}, w_odd{};
  for (std::size_t mask = 0; mask < 8; ++mask) {
    const int bits = static_cast<int>((mask & 1u) + ((mask >> 1u) & 1u) + ((mask >> 2u) & 1u));
    const bool even = (bits % 2 == 0);
    w_even[mask] = even ? (base_weight + trade_delta) : (base_weight - trade_delta);
    w_odd[mask] = even ? (base_weight - trade_delta) : (base_weight + trade_delta);
  }

  // Verify ALL 3 two-way marginal projections (summing over the omitted variable) match identically!
  double max_marg_diff = 0.0;
  for (int drop = 0; drop < 3; ++drop) {
    for (std::size_t other = 0; other < 4; ++other) {
      double s_even = 0.0, s_odd = 0.0;
      for (int bit = 0; bit < 2; ++bit) {
        std::size_t b[3] = {0, 0, 0};
        int pos = 0;
        for (int k = 0; k < 3; ++k) {
          if (k == drop) {
            b[k] = static_cast<std::size_t>(bit);
          } else {
            b[k] = (other >> pos) & 1u;
            ++pos;
          }
        }
        const std::size_t mask = b[0] | (b[1] << 1u) | (b[2] << 2u);
        s_even += w_even[mask];
        s_odd += w_odd[mask];
      }
      max_marg_diff = std::max(max_marg_diff, std::fabs(s_even - s_odd));
    }
  }

  double l1_gap = 0.0;
  for (std::size_t mask = 0; mask < 8; ++mask) l1_gap += std::fabs(w_even[mask] - w_odd[mask]);

  // Exact Boolean Möbius / witness-triangle parity coordinate recovers full joint distribution with 0 error.
  double witness_even = 0.0, witness_odd = 0.0;
  for (std::size_t mask = 0; mask < 8; ++mask) {
    const int bits = static_cast<int>((mask & 1u) + ((mask >> 1u) & 1u) + ((mask >> 2u) & 1u));
    const double sgn = (bits % 2 == 0) ? +1.0 : -1.0;
    witness_even += sgn * w_even[mask];
    witness_odd += sgn * w_odd[mask];
  }
  // Reconstruct w_even from mean + witness_even / 8 * (-1)^popcount:
  const double mean_w = std::accumulate(w_even.begin(), w_even.end(), 0.0) / 8.0;
  double max_rec_err = 0.0;
  for (std::size_t mask = 0; mask < 8; ++mask) {
    const int bits = static_cast<int>((mask & 1u) + ((mask >> 1u) & 1u) + ((mask >> 2u) & 1u));
    const double sgn = (bits % 2 == 0) ? +1.0 : -1.0;
    const double rec = mean_w + sgn * (witness_even / 8.0);
    max_rec_err = std::max(max_rec_err, std::fabs(rec - w_even[mask]));
  }
  (void)witness_odd;

  return FourWayObstructionReport{
      max_marg_diff,
      l1_gap,
      max_rec_err,
      (max_marg_diff < 1e-12) && (l1_gap > 1e-6) && (max_rec_err < 1e-12),
  };
}

// ============================================================================
// 3. Multiplex Supra-Laplacian & Radicchi-Arenas Structural Phase Transition
//    For M layers on N shared nodes with intra-layer Laplacians L^{(a)} and inter-layer
//    all-to-all coupling D_x:
//      L_supra = diag(L^(1), ..., L^(M)) + D_x * (M I_M - 1_M 1_M^T) kron I_N.
//    Decoupled regime (small D_x): lambda_2(L_supra) = M * D_x (exact linear slope M!).
//    Systemic fused regime (large D_x): lambda_2(L_supra) -> lambda_2(mean_a L^{(a)})!
// ============================================================================

struct MultiplexTransitionReport {
  std::size_t n_layers = 0;
  std::size_t n_nodes = 0;
  double fused_average_fiedler = 0.0;  // lambda_2( (1/M) sum_a L^(a) )
  double critical_dx_upper_bound = 0.0;// exact Radicchi-Arenas bound D_x^* <= fused_fiedler / M
  std::vector<double> dx_grid;
  std::vector<double> lambda2_curve;
  std::vector<bool> is_decoupled_regime;
  double estimated_critical_dx = 0.0;
};

inline DenseMat graph_laplacian(const DenseMat& adj) {
  const std::size_t n = adj.size();
  DenseMat L = ploke::sheaf_gauge::detail::zeros(n, n);
  for (std::size_t i = 0; i < n; ++i) {
    double deg = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      const double w = std::max(0.0, 0.5 * (adj[i][j] + adj[j][i]));
      L[i][j] = -w;
      deg += w;
    }
    L[i][i] = deg;
  }
  return L;
}

inline double second_smallest_eigenvalue(const DenseMat& sym) {
  if (sym.size() < 2) return 0.0;
  const auto eig = calx::linalg::symmetric_eigen(ploke::sheaf_gauge::detail::to_calx(sym));
  return std::max(0.0, eig.values[1]);
}

inline MultiplexTransitionReport audit_multiplex_supra_laplacian(
    const std::vector<DenseMat>& layer_adjacencies,
    const std::vector<double>& dx_grid) {
  const std::size_t M = layer_adjacencies.size();
  if (M < 2 || dx_grid.empty()) {
    throw std::invalid_argument("audit_multiplex_supra_laplacian: require >= 2 layers and non-empty dx_grid");
  }
  const std::size_t N = layer_adjacencies[0].size();
  if (N < 2) throw std::invalid_argument("audit_multiplex_supra_laplacian: require >= 2 nodes");

  std::vector<DenseMat> L_layers(M);
  DenseMat L_avg = ploke::sheaf_gauge::detail::zeros(N, N);
  for (std::size_t a = 0; a < M; ++a) {
    if (layer_adjacencies[a].size() != N) {
      throw std::invalid_argument("audit_multiplex_supra_laplacian: layer size mismatch");
    }
    L_layers[a] = graph_laplacian(layer_adjacencies[a]);
    for (std::size_t i = 0; i < N; ++i)
      for (std::size_t j = 0; j < N; ++j) L_avg[i][j] += L_layers[a][i][j] / static_cast<double>(M);
  }

  MultiplexTransitionReport rep;
  rep.n_layers = M;
  rep.n_nodes = N;
  rep.fused_average_fiedler = second_smallest_eigenvalue(L_avg);
  rep.critical_dx_upper_bound = rep.fused_average_fiedler / static_cast<double>(M);
  rep.dx_grid = dx_grid;

  const std::size_t MN = M * N;
  bool found_transition = false;
  for (double dx : dx_grid) {
    DenseMat S = ploke::sheaf_gauge::detail::zeros(MN, MN);
    for (std::size_t a = 0; a < M; ++a) {
      for (std::size_t i = 0; i < N; ++i) {
        for (std::size_t j = 0; j < N; ++j) S[a * N + i][a * N + j] = L_layers[a][i][j];
        S[a * N + i][a * N + i] += dx * static_cast<double>(M - 1);
      }
      for (std::size_t b = 0; b < M; ++b) {
        if (a == b) continue;
        for (std::size_t i = 0; i < N; ++i) S[a * N + i][b * N + i] -= dx;
      }
    }
    const double l2 = second_smallest_eigenvalue(S);
    const bool dec = (std::fabs(l2 - static_cast<double>(M) * dx) < 1e-6 * (1.0 + static_cast<double>(M) * dx));
    rep.lambda2_curve.push_back(l2);
    rep.is_decoupled_regime.push_back(dec);
    if (!dec && !found_transition) {
      rep.estimated_critical_dx = dx;
      found_transition = true;
    }
  }
  if (!found_transition) rep.estimated_critical_dx = rep.critical_dx_upper_bound;
  return rep;
}

}  // namespace ploke::dowker_multiplex
