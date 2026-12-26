// Multiscale Input-Output Laplacian Renormalization (IO-LRG), Dual-Place Arithmetic Clearing
// Tensor Fields (ADR 0281), and Generative Surplus vs. Extractive Curvature Rent
// (`economics::multiscale_value`, realizing `report-multiscale-global-value-circulation`).
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <klimax/rg.hpp>
#include <ploke/sheaf_gauge.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <vector>

namespace economics::multiscale_value {

using DenseMat = ploke::sheaf_gauge::DenseMat;

// ============================================================================
// 1. Multiscale Input-Output Laplacian Renormalization Group (IO-LRG)
//    Coarse-grains a fine-scale Leontief technical matrix A (n x n) via LRG Kadanoff supernodes
//    into a macro-sector matrix A_tilde (M x M) and measures exact aggregation-commutator defect
//    ||P (I - A)^{-1} - (I - A_tilde)^{-1} P||_F.
// ============================================================================

struct MultiscaleIOReport {
  klimax::rg::LRGReport lrg;
  int n_macro_sectors = 0;
  DenseMat fine_leontief_inverse;
  DenseMat macro_leontief_inverse;
  double aggregation_commutator_defect = 0.0;  // ||P L_fine - L_macro P||_F
  double mean_fine_multiplier = 0.0;
  double mean_macro_multiplier = 0.0;
  double spectral_productivity_gap = 0.0;
};

inline DenseMat leontief_inverse(const DenseMat& A) {
  const std::size_t n = A.size();
  DenseMat IminusA = ploke::sheaf_gauge::detail::eye(n);
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n) throw std::invalid_argument("leontief_inverse: matrix must be square");
    for (std::size_t j = 0; j < n; ++j) IminusA[i][j] -= A[i][j];
  }
  return ploke::sheaf_gauge::detail::det_and_inv(IminusA).second;
}

inline MultiscaleIOReport analyze_multiscale_io_lrg(const DenseMat& tech_matrix_A,
                                                    int target_macro_sectors = 2) {
  const std::size_t n = tech_matrix_A.size();
  if (n < 2) throw std::invalid_argument("analyze_multiscale_io_lrg: require n >= 2 sectors");

  // Symmetrized supply-chain trade adjacency W_{ij} = 0.5 * (A_{ij} + A_{ji}) for LRG.
  DenseMat sym_adj = ploke::sheaf_gauge::detail::zeros(n, n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      if (i != j) sym_adj[i][j] = 0.5 * (std::max(0.0, tech_matrix_A[i][j]) + std::max(0.0, tech_matrix_A[j][i]));

  klimax::rg::LRGOptions opts;
  opts.target_supernodes = target_macro_sectors;
  const auto lrg = klimax::rg::analyze_laplacian_rg(sym_adj, opts);

  // Relabel coarse supernodes contiguously 0..M-1.
  std::map<int, std::size_t> remap;
  std::vector<std::size_t> labels(n, 0);
  for (std::size_t i = 0; i < n; ++i) {
    const int raw = lrg.coarse_labels[i];
    if (!remap.count(raw)) {
      const std::size_t next_id = remap.size();
      remap[raw] = next_id;
    }
    labels[i] = remap[raw];
  }
  const std::size_t M = remap.size();
  std::vector<double> cluster_size(M, 0.0);
  for (std::size_t i = 0; i < n; ++i) cluster_size[labels[i]] += 1.0;

  // Aggregation projector P (M x n): sums sector outputs in each macro cluster.
  // Prolongation R (n x M): equal-weight disaggregation inside each cluster (P * R = I_M).
  DenseMat P = ploke::sheaf_gauge::detail::zeros(M, n);
  DenseMat R = ploke::sheaf_gauge::detail::zeros(n, M);
  for (std::size_t i = 0; i < n; ++i) {
    P[labels[i]][i] = 1.0;
    R[i][labels[i]] = 1.0 / cluster_size[labels[i]];
  }

  // Galerkin / Petrov-Galerkin coarse Leontief technical matrix: A_tilde = P * A * R.
  const DenseMat A_tilde =
      ploke::sheaf_gauge::detail::matmul(ploke::sheaf_gauge::detail::matmul(P, tech_matrix_A), R);
  const DenseMat L_fine = leontief_inverse(tech_matrix_A);
  const DenseMat L_macro = leontief_inverse(A_tilde);

  // Exact Aggregation-Renormalization Commutator Defect ||P L_fine - L_macro P||_F.
  const DenseMat PL = ploke::sheaf_gauge::detail::matmul(P, L_fine);
  const DenseMat LP = ploke::sheaf_gauge::detail::matmul(L_macro, P);
  const double comm_def = ploke::sheaf_gauge::detail::frob_diff(PL, LP);

  double sum_f = 0.0, sum_m = 0.0;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) sum_f += L_fine[i][j];
  for (std::size_t i = 0; i < M; ++i)
    for (std::size_t j = 0; j < M; ++j) sum_m += L_macro[i][j];

  MultiscaleIOReport rep;
  rep.lrg = lrg;
  rep.n_macro_sectors = static_cast<int>(M);
  rep.fine_leontief_inverse = L_fine;
  rep.macro_leontief_inverse = L_macro;
  rep.aggregation_commutator_defect = comm_def;
  rep.mean_fine_multiplier = sum_f / static_cast<double>(n);
  rep.mean_macro_multiplier = sum_m / static_cast<double>(M);
  rep.spectral_productivity_gap = std::fabs(rep.mean_fine_multiplier - rep.mean_macro_multiplier);
  return rep;
}

// ============================================================================
// 2. Dual-Place Arithmetic Clearing Tensor Field (ADR 0281 in Economics)
//    Detects discrete indivisible-lot clearing bottlenecks where real clearing is invertible
//    (det_R != 0) yet modular clearing fails over F_p (det_p == 0).
// ============================================================================

struct ClearingATFAudit {
  ploke::sheaf_gauge::DualPlaceATFAudit atf;
  bool real_clearing_solvable = false;
  bool universal_prime_lot_solvable = false;
};

inline ClearingATFAudit audit_clearing_atf(const std::vector<std::vector<std::int64_t>>& clearing_matrix) {
  const auto atf = ploke::sheaf_gauge::audit_dual_place_atf(clearing_matrix);
  ClearingATFAudit r;
  r.atf = atf;
  r.real_clearing_solvable = (std::fabs(atf.real_determinant) > 1e-9);
  r.universal_prime_lot_solvable = r.real_clearing_solvable && atf.singular_primes.empty();
  return r;
}

// ============================================================================
// 3. Generative Surplus vs. Extractive Curvature Rent Functional
// ============================================================================

struct GenerativeSurplusReport {
  double gross_leontief_output = 0.0;
  double curvature_rent_leakage = 0.0;
  double net_generative_surplus = 0.0;
  double generative_efficiency_ratio = 0.0;
  bool net_generative = false;
};

inline GenerativeSurplusReport evaluate_generative_surplus(const DenseMat& tech_matrix_A,
                                                           const std::vector<double>& final_demand,
                                                           double mean_gauge_loop_deficit) {
  const DenseMat L = leontief_inverse(tech_matrix_A);
  const auto x = ploke::sheaf_gauge::detail::matvec(L, final_demand);
  double gross = 0.0, base = 0.0;
  for (double xi : x) gross += xi;
  for (double di : final_demand) base += di;
  const double value_added_gain = std::max(0.0, gross - base);
  const double rent = std::max(0.0, mean_gauge_loop_deficit) * gross;

  GenerativeSurplusReport rep;
  rep.gross_leontief_output = gross;
  rep.curvature_rent_leakage = rent;
  rep.net_generative_surplus = value_added_gain - rent;
  rep.generative_efficiency_ratio = (gross > 1e-15) ? (rep.net_generative_surplus / gross) : 0.0;
  rep.net_generative = (rep.net_generative_surplus > 0.0);
  return rep;
}

}  // namespace economics::multiscale_value
