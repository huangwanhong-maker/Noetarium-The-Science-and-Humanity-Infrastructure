// Cell Biology — Metabolic Networks: stoichiometric matrices S, exact conservation-law moiety nullspace ker(S^T),
// Flux Balance Analysis (FBA) via two-phase Simplex LP, core bioenergetic Warburg/Pasteur model, and direct coupling
// of intracellular pyrimidine/UTP biosynthesis into genomics::regulation::five_prime_expansion (ADR 0279, ADR 0284).
//
// Pure header-only C++20, zero I/O.

#pragma once

#include <genomics/regulation/five_prime_expansion.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cell_biology::metabolism {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("cell_biology::metabolism: ") + what);
}
}  // namespace detail

// ---- 1. Stoichiometric Metabolic Network & Exact Conservation Laws ker(S^T) -------------------------------------------------

struct MetabolicNetwork {
  std::vector<std::string> metabolites;
  std::vector<std::string> reactions;
  std::vector<std::vector<double>> S;  // m x r stoichiometric matrix
  std::vector<double> lb;              // length r lower flux bounds
  std::vector<double> ub;              // length r upper flux bounds
  std::vector<double> objective;       // length r linear maximization objective c^T v

  std::size_t num_metabolites() const noexcept { return metabolites.size(); }
  std::size_t num_reactions() const noexcept { return reactions.size(); }

  void validate() const {
    const std::size_t m = metabolites.size();
    const std::size_t r = reactions.size();
    detail::require(m >= 1 && r >= 1, "network must have at least 1 metabolite and 1 reaction");
    detail::require(S.size() == m, "S row count must match metabolites");
    for (const auto& row : S) detail::require(row.size() == r, "S column count must match reactions");
    detail::require(lb.size() == r && ub.size() == r && objective.size() == r, "bounds/objective must match reaction count");
    for (std::size_t j = 0; j < r; ++j) detail::require(lb[j] <= ub[j] + 1e-12, "lower bound must not exceed upper bound");
  }
};

// Computes a basis for the left nullspace ker(S^T) = { c in R^m : c^T S = 0 } (exact moiety conservation pools).
inline std::vector<std::vector<double>> conservation_laws(const MetabolicNetwork& net, double tol = 1e-10) {
  net.validate();
  const std::size_t m = net.num_metabolites();
  const std::size_t r = net.num_reactions();

  // Compute right nullspace of A = S^T (r x m) via Gauss-Jordan RREF.
  std::vector<std::vector<double>> A(r, std::vector<double>(m, 0.0));
  for (std::size_t i = 0; i < m; ++i)
    for (std::size_t j = 0; j < r; ++j)
      A[j][i] = net.S[i][j];

  std::vector<int> pivot_col_of_row(r, -1);
  std::vector<bool> is_pivot_col(m, false);
  std::size_t row = 0;
  for (std::size_t col = 0; col < m && row < r; ++col) {
    std::size_t best = row;
    double best_val = std::fabs(A[row][col]);
    for (std::size_t k = row + 1; k < r; ++k) {
      if (std::fabs(A[k][col]) > best_val) {
        best_val = std::fabs(A[k][col]);
        best = k;
      }
    }
    if (best_val <= tol) continue;
    std::swap(A[row], A[best]);
    const double piv = A[row][col];
    for (std::size_t j = col; j < m; ++j) A[row][j] /= piv;
    for (std::size_t k = 0; k < r; ++k) {
      if (k == row) continue;
      const double f = A[k][col];
      if (std::fabs(f) <= tol) continue;
      for (std::size_t j = col; j < m; ++j) A[k][j] -= f * A[row][j];
    }
    pivot_col_of_row[row] = static_cast<int>(col);
    is_pivot_col[col] = true;
    ++row;
  }

  std::vector<std::vector<double>> basis;
  for (std::size_t free_col = 0; free_col < m; ++free_col) {
    if (is_pivot_col[free_col]) continue;
    std::vector<double> v(m, 0.0);
    v[free_col] = 1.0;
    for (std::size_t k = 0; k < row; ++k) {
      const std::size_t pcol = static_cast<std::size_t>(pivot_col_of_row[k]);
      v[pcol] = -A[k][free_col];
    }
    basis.push_back(std::move(v));
  }
  return basis;
}

// ---- 2. Flux Balance Analysis (FBA) Exact Two-Phase Simplex Solver ----------------------------------------------------------
// Solves: maximize c^T v  s.t.  S v = 0,  lb <= v <= ub.
// Shifts variables x = v - lb >= 0 with upper bounds u' = ub - lb >= 0 (encoded cleanly as x_j + s_j = u'_j),
// and runs exact two-phase Simplex with Bland's anti-cycling rule.

struct FbaResult {
  bool feasible = false;
  bool bounded = true;
  double objective_value = 0.0;
  std::vector<double> fluxes;
  double max_balance_residual = 0.0;  // ||S v||_inf
  std::size_t iterations = 0;
};

inline FbaResult solve_fba(const MetabolicNetwork& net, double tol = 1e-9, std::size_t max_iter = 5000) {
  net.validate();
  const std::size_t m = net.num_metabolites();
  const std::size_t r = net.num_reactions();

  // Build standard equality form A_eq * z = b_eq, z >= 0:
  // Variables z = [x_0..x_{r-1}, slack_0..slack_{r-1}] where x_j = v_j - lb_j and x_j + slack_j = ub_j - lb_j.
  // Constraints (M = m + r rows):
  //   Row 0..m-1: sum_j S_{ij} x_j = -sum_j S_{ij} lb_j
  //   Row m+j   : x_j + slack_j    = ub_j - lb_j
  const std::size_t M = m + r;
  const std::size_t N = 2 * r;
  std::vector<std::vector<double>> A(M, std::vector<double>(N, 0.0));
  std::vector<double> b(M, 0.0);

  for (std::size_t i = 0; i < m; ++i) {
    double rhs = 0.0;
    for (std::size_t j = 0; j < r; ++j) {
      A[i][j] = net.S[i][j];
      rhs -= net.S[i][j] * net.lb[j];
    }
    if (rhs < 0.0) {
      for (std::size_t j = 0; j < N; ++j) A[i][j] = -A[i][j];
      rhs = -rhs;
    }
    b[i] = rhs;
  }
  for (std::size_t j = 0; j < r; ++j) {
    A[m + j][j] = 1.0;
    A[m + j][r + j] = 1.0;
    b[m + j] = std::max(0.0, net.ub[j] - net.lb[j]);
  }

  // Phase I: add artificial variables a_0..a_{M-1} (only strictly needed for rows 0..m-1; slacks already give basis for rows m..m+r-1).
  const std::size_t num_art = m;
  const std::size_t total_vars = N + num_art;
  std::vector<std::vector<double>> T(M + 1, std::vector<double>(total_vars + 1, 0.0));
  std::vector<std::size_t> basis(M, 0);

  for (std::size_t i = 0; i < M; ++i) {
    for (std::size_t j = 0; j < N; ++j) T[i][j] = A[i][j];
    T[i][total_vars] = b[i];
    if (i < m) {
      T[i][N + i] = 1.0;
      basis[i] = N + i;
    } else {
      basis[i] = r + (i - m);  // slack variable
    }
  }

  auto pivot = [&](std::size_t pr, std::size_t pc) {
    const double pval = T[pr][pc];
    for (std::size_t j = 0; j < T[pr].size(); ++j) T[pr][j] /= pval;
    for (std::size_t i = 0; i < T.size(); ++i) {
      if (i == pr) continue;
      const double f = T[i][pc];
      if (std::fabs(f) <= 1e-15) continue;
      for (std::size_t j = 0; j < T[i].size(); ++j) T[i][j] -= f * T[pr][j];
    }
    basis[pr] = pc;
  };

  auto run_simplex = [&](std::size_t active_cols, std::size_t& iters) -> bool {
    const std::size_t rhs_col = T[0].size() - 1;
    while (iters < max_iter) {
      // Bland's rule: first column with reduced cost < -tol (minimizing objective row T[M])
      std::size_t enter = active_cols;
      for (std::size_t j = 0; j < active_cols; ++j) {
        if (T[M][j] < -tol) { enter = j; break; }
      }
      if (enter == active_cols) return true;  // optimal

      std::size_t leave = M;
      double best_ratio = std::numeric_limits<double>::infinity();
      for (std::size_t i = 0; i < M; ++i) {
        if (T[i][enter] > tol) {
          const double ratio = T[i][rhs_col] / T[i][enter];
          if (ratio < best_ratio - 1e-12 || (std::fabs(ratio - best_ratio) <= 1e-12 && basis[i] < basis[leave])) {
            best_ratio = ratio;
            leave = i;
          }
        }
      }
      if (leave == M) return false;  // unbounded
      pivot(leave, enter);
      ++iters;
    }
    return true;
  };

  FbaResult res;
  // Phase I objective: minimize sum of artificial variables a_0..a_{m-1}.
  for (std::size_t i = 0; i < m; ++i) T[M][N + i] = 1.0;
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j <= total_vars; ++j) T[M][j] -= T[i][j];
  }
  run_simplex(total_vars, res.iterations);

  if (std::fabs(T[M][total_vars]) > 1e-6) {
    res.feasible = false;
    return res;
  }

  // Pivot out any degenerate zero-valued artificial variable still in the basis if possible.
  for (std::size_t i = 0; i < M; ++i) {
    if (basis[i] >= N) {
      for (std::size_t j = 0; j < N; ++j) {
        if (std::fabs(T[i][j]) > tol) {
          pivot(i, j);
          break;
        }
      }
    }
  }

  // Phase II: maximize c^T x <=> minimize -c^T x over the original N columns.
  std::fill(T[M].begin(), T[M].end(), 0.0);
  for (std::size_t j = 0; j < r; ++j) T[M][j] = -net.objective[j];
  for (std::size_t i = 0; i < M; ++i) {
    const std::size_t bj = basis[i];
    if (bj < N && std::fabs(T[M][bj]) > 1e-15) {
      const double f = T[M][bj];
      for (std::size_t j = 0; j <= total_vars; ++j) T[M][j] -= f * T[i][j];
    }
  }
  // Zero out artificial columns so they never enter Phase II.
  res.bounded = run_simplex(N, res.iterations);
  res.feasible = true;

  res.fluxes.assign(r, 0.0);
  for (std::size_t i = 0; i < M; ++i) {
    if (basis[i] < r) res.fluxes[basis[i]] = std::max(0.0, T[i][total_vars]);
  }
  for (std::size_t j = 0; j < r; ++j) res.fluxes[j] += net.lb[j];

  res.objective_value = 0.0;
  for (std::size_t j = 0; j < r; ++j) res.objective_value += net.objective[j] * res.fluxes[j];

  double max_res = 0.0;
  for (std::size_t i = 0; i < m; ++i) {
    double bal = 0.0;
    for (std::size_t j = 0; j < r; ++j) bal += net.S[i][j] * res.fluxes[j];
    max_res = std::max(max_res, std::fabs(bal));
  }
  res.max_balance_residual = max_res;
  return res;
}

// ---- 3. Core Bioenergetics Network (Glycolysis + Fermentation vs. OXPHOS) --------------------------------------------------
// Metabolites: 0: Glc, 1: Pyr, 2: O2, 3: ATP, 4: ADP
// Reactions:
//   v0: Glucose uptake   (-> Glc)                  [0, glc_cap]
//   v1: O2 uptake        (-> O2)                   [0, o2_cap]
//   v2: Glycolysis       (Glc + 2 ADP -> 2 Pyr + 2 ATP)
//   v3: Fermentation     (Pyr -> Lactate_out)      [0, 100]
//   v4: OXPHOS           (Pyr + 3 O2 + 15 ADP -> 15 ATP)  [2 Pyr + 6 O2 -> 30 ATP; total 32 ATP/Glc!]
//   v5: ATP demand/maint (ATP -> ADP)              [0, 1000]  (Objective: maximize v5!)
// Note exact moiety conservation law: [ATP] + [ADP] = const (vector [0, 0, 0, 1, 1] in ker(S^T)!).

inline MetabolicNetwork core_bioenergetics_network(double glc_cap = 1.0, double o2_cap = 6.0) {
  MetabolicNetwork net;
  net.metabolites = {"Glc", "Pyr", "O2", "ATP", "ADP"};
  net.reactions = {"v_glc_in", "v_o2_in", "v_glycolysis", "v_ferment", "v_oxphos", "v_atp_maint"};
  net.S = {
      // glc  o2   glyc  ferm  oxph  atp_m
      { 1.0,  0.0, -1.0,  0.0,  0.0,  0.0},  // Glc
      { 0.0,  0.0,  2.0, -1.0, -1.0,  0.0},  // Pyr
      { 0.0,  1.0,  0.0,  0.0, -3.0,  0.0},  // O2
      { 0.0,  0.0,  2.0,  0.0, 15.0, -1.0},  // ATP
      { 0.0,  0.0, -2.0,  0.0,-15.0,  1.0},  // ADP
  };
  net.lb = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  net.ub = {glc_cap, o2_cap, 100.0, 100.0, 100.0, 1000.0};
  net.objective = {0.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  return net;
}

// ---- 4. Direct Bridge to ADR 0279 (genomics::regulation::five_prime_expansion.hpp) -----------------------------------------
// Couples intracellular de novo pyrimidine synthesis (DHODH flux, inhibitable by brequinar) + exogenous uridine salvage
// into steady-state intracellular [UTP] (mM), and immediately solves the cotranscriptional 5' expansion 2-complex!

struct PyrimidineExpansionCoupling {
  double dhodh_activity = 1.0;       // 1.0 = untreated, 0.05 = strong DHODH inhibition
  double uridine_salvage_flux = 0.0; // exogenous uridine supplementation flux (mM/min)
  double steady_utp_mM = 0.0;
  genomics::regulation::InitiationSolution expansion;
};

inline PyrimidineExpansionCoupling couple_pyrimidine_to_five_prime_expansion(
    double dhodh_activity,
    double uridine_salvage_flux = 0.0,
    double de_novo_vmax = 0.48,
    double utp_turnover_rate = 0.80,
    const genomics::regulation::FivePrimeParams& fp_params = {}) {
  detail::require(dhodh_activity >= 0.0 && uridine_salvage_flux >= 0.0 && utp_turnover_rate > 0.0,
                  "invalid pyrimidine coupling parameters");
  PyrimidineExpansionCoupling out;
  out.dhodh_activity = dhodh_activity;
  out.uridine_salvage_flux = uridine_salvage_flux;
  // Exact steady-state metabolic mass balance: d[UTP]/dt = v_denovo * dhodh + v_salvage - k_use * [UTP] = 0
  out.steady_utp_mM = std::max(1e-4, (de_novo_vmax * dhodh_activity + uridine_salvage_flux) / utp_turnover_rate);
  out.expansion = genomics::regulation::solve_initiation_2complex(fp_params, out.steady_utp_mM);
  return out;
}

}  // namespace cell_biology::metabolism
