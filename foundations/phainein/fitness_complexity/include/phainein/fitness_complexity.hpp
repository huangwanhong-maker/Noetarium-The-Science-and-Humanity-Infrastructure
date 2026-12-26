// Nonlinear Economic Fitness-Complexity Fixed-Point Maps, Bipartite NODF
// Nestedness, and Cross-Formalism Capability Complexity (`phainein::fitness_complexity`, ADR 0307).
//
// Realizes the Tacchella-Cristelli-Caldarelli-Gabrielli-Pietronero nonlinear map:
//   F_c^{(t+1)} = sum_p M_{cp} Q_p^{(t)}
//   Q_p^{(t+1)} = 1 / sum_c (M_{cp} / F_c^{(t)})
// alongside exact bipartite nestedness (NODF) and strict triangular capability ordering.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace phainein::fitness_complexity {

struct FitnessComplexityAudit {
  std::size_t num_entities{0};
  std::size_t num_capabilities{0};
  std::size_t iterations{0};
  double fixed_point_residual{0.0};
  double nodf_nestedness{0.0};       // exact NODF in [0, 1]
  double fitness_top_bottom_ratio{1.0};
  double complexity_top_bottom_ratio{1.0};
  bool strictly_ordered_fitness{false};
  bool strictly_ordered_complexity{false};
  std::vector<double> fitness{};
  std::vector<double> complexity{};
  std::vector<double> ubiquity{};
  std::vector<double> diversification{};
};

// Exact Almeida-Neto NODF nestedness metric in [0, 1] for binary matrix M (C x P)
inline double compute_nodf(const std::vector<std::vector<double>>& M) {
  const std::size_t C = M.size();
  const std::size_t P = M.empty() ? 0 : M[0].size();
  if (C < 2 || P < 2) return 0.0;

  std::vector<double> row_deg(C, 0.0), col_deg(P, 0.0);
  for (std::size_t c = 0; c < C; ++c) {
    for (std::size_t p = 0; p < P; ++p) {
      if (M[c][p] > 0.5) {
        row_deg[c] += 1.0;
        col_deg[p] += 1.0;
      }
    }
  }

  double sum_pairs = 0.0;
  std::size_t total_pairs = 0;

  // Row pairs (ordered by decreasing degree)
  for (std::size_t i = 0; i < C; ++i) {
    for (std::size_t j = i + 1; j < C; ++j) {
      ++total_pairs;
      const double di = row_deg[i], dj = row_deg[j];
      if (std::abs(di - dj) < 1e-12 || std::min(di, dj) < 0.5) continue;
      double shared = 0.0;
      for (std::size_t p = 0; p < P; ++p) {
        if (M[i][p] > 0.5 && M[j][p] > 0.5) shared += 1.0;
      }
      sum_pairs += shared / std::min(di, dj);
    }
  }

  // Column pairs
  for (std::size_t i = 0; i < P; ++i) {
    for (std::size_t j = i + 1; j < P; ++j) {
      ++total_pairs;
      const double di = col_deg[i], dj = col_deg[j];
      if (std::abs(di - dj) < 1e-12 || std::min(di, dj) < 0.5) continue;
      double shared = 0.0;
      for (std::size_t c = 0; c < C; ++c) {
        if (M[c][i] > 0.5 && M[c][j] > 0.5) shared += 1.0;
      }
      sum_pairs += shared / std::min(di, dj);
    }
  }
  return (total_pairs > 0) ? (sum_pairs / static_cast<double>(total_pairs)) : 0.0;
}

inline FitnessComplexityAudit solve_fitness_complexity(
    const std::vector<std::vector<double>>& M,
    std::size_t max_iters = 400,
    double tol = 1e-11) {
  const std::size_t C = M.size();
  if (C < 2 || M[0].size() < 2) {
    throw std::invalid_argument("Capability matrix M must be at least 2x2");
  }
  const std::size_t P = M[0].size();
  std::vector<double> div(C, 0.0), ubiq(P, 0.0);
  for (std::size_t c = 0; c < C; ++c) {
    if (M[c].size() != P) throw std::invalid_argument("M must be rectangular");
    for (std::size_t p = 0; p < P; ++p) {
      if (M[c][p] < 0.0) throw std::invalid_argument("M entries must be non-negative");
      div[c] += M[c][p];
      ubiq[p] += M[c][p];
    }
    if (div[c] <= 1e-15) throw std::invalid_argument("Every entity row must have positive capability");
  }
  for (std::size_t p = 0; p < P; ++p) {
    if (ubiq[p] <= 1e-15) throw std::invalid_argument("Every capability column must have positive producer");
  }

  std::vector<double> F(C, 1.0), Q(P, 1.0);
  double residual = 0.0;
  std::size_t it = 0;

  for (it = 1; it <= max_iters; ++it) {
    std::vector<double> F_next(C, 0.0), Q_next(P, 0.0);
    for (std::size_t c = 0; c < C; ++c) {
      double s = 0.0;
      for (std::size_t p = 0; p < P; ++p) s += M[c][p] * Q[p];
      F_next[c] = s;
    }
    for (std::size_t p = 0; p < P; ++p) {
      double denom = 0.0;
      for (std::size_t c = 0; c < C; ++c) {
        if (M[c][p] > 0.0) denom += M[c][p] / std::max(F[c], 1e-15);
      }
      Q_next[p] = 1.0 / std::max(denom, 1e-15);
    }

    // Normalize both F and Q to unit mean (sum = C and sum = P)
    double mean_F = 0.0, mean_Q = 0.0;
    for (double x : F_next) mean_F += x;
    for (double x : Q_next) mean_Q += x;
    mean_F /= static_cast<double>(C);
    mean_Q /= static_cast<double>(P);

    residual = 0.0;
    for (std::size_t c = 0; c < C; ++c) {
      F_next[c] /= mean_F;
      residual = std::max(residual, std::abs(F_next[c] - F[c]));
    }
    for (std::size_t p = 0; p < P; ++p) {
      Q_next[p] /= mean_Q;
      residual = std::max(residual, std::abs(Q_next[p] - Q[p]));
    }
    F = std::move(F_next);
    Q = std::move(Q_next);
    if (residual <= tol) break;
  }

  bool f_desc = true, q_asc = true;
  for (std::size_t i = 0; i + 1 < C; ++i) {
    if (!(F[i] > F[i + 1] + 1e-9)) f_desc = false;
  }
  for (std::size_t j = 0; j + 1 < P; ++j) {
    if (ubiq[j] > ubiq[j + 1] + 1e-9) {
      if (!(Q[j + 1] > Q[j] + 1e-9)) q_asc = false;
    } else if (Q[j + 1] + 1e-9 < Q[j]) {
      q_asc = false;
    }
  }

  const auto [f_min, f_max] = std::minmax_element(F.begin(), F.end());
  const auto [q_min, q_max] = std::minmax_element(Q.begin(), Q.end());

  FitnessComplexityAudit out{};
  out.num_entities = C;
  out.num_capabilities = P;
  out.iterations = it;
  out.fixed_point_residual = residual;
  out.nodf_nestedness = compute_nodf(M);
  out.fitness_top_bottom_ratio = (*f_max) / std::max(*f_min, 1e-12);
  out.complexity_top_bottom_ratio = (*q_max) / std::max(*q_min, 1e-12);
  out.strictly_ordered_fitness = f_desc;
  out.strictly_ordered_complexity = q_asc;
  out.fitness = std::move(F);
  out.complexity = std::move(Q);
  out.ubiquity = std::move(ubiq);
  out.diversification = std::move(div);
  return out;
}

// Canonical strictly nested n x n triangular capability matrix: M[c][p] = 1 iff c + p < n
inline std::vector<std::vector<double>> make_nested_triangular(std::size_t n) {
  std::vector<std::vector<double>> M(n, std::vector<double>(n, 0.0));
  for (std::size_t c = 0; c < n; ++c) {
    for (std::size_t p = 0; p < n; ++p) {
      if (c + p < n) M[c][p] = 1.0;
    }
  }
  return M;
}

}  // namespace phainein::fitness_complexity
