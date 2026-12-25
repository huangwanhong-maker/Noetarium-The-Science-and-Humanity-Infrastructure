// Aesthetics: non-scalar plural aesthetic evaluation, exact discrete Helmholtz-Hodge decomposition of pairwise aesthetic
// judgments (transitive potential vs. irreducible contextual/Condorcet curl), the Three-Step Aesthetic Quotient Tower with
// conditional information residue accounting, and cross-judge aesthetic alignment diagnostics (including Criticality-Asymmetry
// and Debt of Generativity exposure).
//
// The domain's theory note, theory/aesthetic-judgment-and-values.md, §2-§5.
// Pure header-only C++20, zero I/O, zero silent scalar collapse.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace philosophy::aesthetics {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("philosophy::aesthetics: ") + what);
}
}  // namespace detail

// ---- 1. Non-Scalar Plural Aesthetic Spaces & Pareto Frontier ----------------------------------------------------------------

struct AestheticWork {
  std::string id;
  std::string title;
  // Plural, incommensurable aesthetic register values (higher = stronger along that declared register).
  std::vector<double> registers;
  // Epistemic provenance grade ('A': primary empirical/exact, 'B': verified secondary, 'C': AI/provisional proposal).
  char provenance_grade = 'A';
  bool human_endorsed = true;
};

struct ParetoAnalysis {
  std::vector<std::size_t> frontier;                       // indices of Pareto-undominated works
  std::vector<std::size_t> dominated;                      // indices of strictly dominated works
  std::vector<std::pair<std::size_t, std::size_t>> dominance_edges;    // (dominator, dominated)
  std::vector<std::pair<std::size_t, std::size_t>> incomparable_pairs; // (i < j) mutually incomparable works
  double incomparability_rate = 0.0;
};

inline bool pareto_dominates(const std::vector<double>& a, const std::vector<double>& b, double tol = 1e-12) {
  detail::require(a.size() == b.size() && !a.empty(), "register vectors must be non-empty and equal length");
  bool strictly_better = false;
  for (std::size_t k = 0; k < a.size(); ++k) {
    if (a[k] < b[k] - tol) return false;
    if (a[k] > b[k] + tol) strictly_better = true;
  }
  return strictly_better;
}

inline ParetoAnalysis pareto_analysis(const std::vector<AestheticWork>& works, double tol = 1e-12) {
  detail::require(!works.empty(), "pareto_analysis requires at least one work");
  const std::size_t n = works.size();
  const std::size_t d = works[0].registers.size();
  detail::require(d >= 1, "each work must have at least one aesthetic register");
  for (const auto& w : works) detail::require(w.registers.size() == d, "all works must share the same register dimension");

  ParetoAnalysis out;
  std::vector<bool> is_dom(n, false);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const bool ij = pareto_dominates(works[i].registers, works[j].registers, tol);
      const bool ji = pareto_dominates(works[j].registers, works[i].registers, tol);
      if (ij) {
        is_dom[j] = true;
        out.dominance_edges.emplace_back(i, j);
      } else if (ji) {
        is_dom[i] = true;
        out.dominance_edges.emplace_back(j, i);
      } else {
        out.incomparable_pairs.emplace_back(i, j);
      }
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    if (is_dom[i]) out.dominated.push_back(i);
    else out.frontier.push_back(i);
  }
  const std::size_t total_pairs = n * (n - 1) / 2;
  out.incomparability_rate = total_pairs > 0 ? static_cast<double>(out.incomparable_pairs.size()) / static_cast<double>(total_pairs) : 0.0;
  return out;
}

// ---- 2. Exact Discrete Helmholtz-Hodge Decomposition of Pairwise Aesthetic Judgments ---------------------------------------
//
// Given a judge's skew-symmetric pairwise comparison matrix Y (Y[i][j] = -Y[j][i], Y[i][i] = 0) on n works,
// the complete comparison graph K_n admits an exact orthogonal decomposition (Jiang, Lim, Yao & Ye 2011):
//   Y = grad(s) + H,   where s_i = (1/n) sum_j Y_{ij},   grad(s)_{ij} = s_i - s_j,   H = Y - grad(s).
// Here:
//   - s is the unique least-squares transitive utility potential (mean zero);
//   - H is strictly divergence-free (sum_j H_{ij} = 0) and purely cyclic/contextual (Condorcet aesthetic curl);
//   - <grad(s), H>_F = 0 identically and ||Y||_F^2 = ||grad(s)||_F^2 + ||H||_F^2 identically.

using Matrix = std::vector<std::vector<double>>;

struct CurlTriangle {
  std::size_t i = 0, j = 0, k = 0;
  double curl = 0.0;  // Y[i][j] + Y[j][k] + Y[k][i]
};

struct HodgeJudgment {
  std::size_t n = 0;
  std::vector<double> potential;          // s_i (mean-zero transitive taste score)
  Matrix gradient;                        // G[i][j] = s_i - s_j
  Matrix harmonic_curl;                   // H[i][j] = Y[i][j] - G[i][j]
  double total_energy = 0.0;              // sum_{i<j} Y_{ij}^2
  double gradient_energy = 0.0;           // sum_{i<j} G_{ij}^2
  double curl_energy = 0.0;               // sum_{i<j} H_{ij}^2
  double transitivity_ratio = 1.0;        // gradient_energy / total_energy (1.0 if total_energy == 0)
  double curl_ratio = 0.0;                // curl_energy / total_energy
  double orthogonality_residual = 0.0;    // |<G, H>| (exact zero up to floating-point rounding)
  std::vector<CurlTriangle> top_cycles;   // triangles with |curl| > 1e-12, sorted descending by |curl|
};

inline void validate_skew_matrix(const Matrix& Y, double tol = 1e-10) {
  const std::size_t n = Y.size();
  detail::require(n >= 2, "pairwise judgment matrix requires at least 2 works");
  for (std::size_t i = 0; i < n; ++i) {
    detail::require(Y[i].size() == n, "pairwise judgment matrix must be square");
    detail::require(std::fabs(Y[i][i]) <= tol, "diagonal of skew-symmetric pairwise judgment must be zero");
    for (std::size_t j = i + 1; j < n; ++j) {
      detail::require(std::fabs(Y[i][j] + Y[j][i]) <= tol, "pairwise judgment matrix must be skew-symmetric (Y_ij = -Y_ji)");
    }
  }
}

inline HodgeJudgment hodge_decompose_judgment(const Matrix& Y) {
  validate_skew_matrix(Y);
  const std::size_t n = Y.size();

  HodgeJudgment out;
  out.n = n;
  out.potential.assign(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    double row_sum = 0.0;
    for (std::size_t j = 0; j < n; ++j) row_sum += Y[i][j];
    out.potential[i] = row_sum / static_cast<double>(n);
  }

  out.gradient.assign(n, std::vector<double>(n, 0.0));
  out.harmonic_curl.assign(n, std::vector<double>(n, 0.0));

  double inner_gh = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double g = out.potential[i] - out.potential[j];
      const double h = Y[i][j] - g;
      out.gradient[i][j] = g;
      out.gradient[j][i] = -g;
      out.harmonic_curl[i][j] = h;
      out.harmonic_curl[j][i] = -h;
      out.total_energy += Y[i][j] * Y[i][j];
      out.gradient_energy += g * g;
      out.curl_energy += h * h;
      inner_gh += g * h;
    }
  }
  out.orthogonality_residual = std::fabs(inner_gh);
  if (out.total_energy > 1e-15) {
    out.transitivity_ratio = out.gradient_energy / out.total_energy;
    out.curl_ratio = out.curl_energy / out.total_energy;
  } else {
    out.transitivity_ratio = 1.0;
    out.curl_ratio = 0.0;
  }

  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      for (std::size_t k = j + 1; k < n; ++k) {
        const double c = Y[i][j] + Y[j][k] + Y[k][i];
        if (std::fabs(c) > 1e-12) {
          out.top_cycles.push_back(CurlTriangle{i, j, k, c});
        }
      }
    }
  }
  std::sort(out.top_cycles.begin(), out.top_cycles.end(),
            [](const CurlTriangle& a, const CurlTriangle& b) { return std::fabs(a.curl) > std::fabs(b.curl); });
  return out;
}

// Helper: builds a skew-symmetric comparison matrix from explicit pairwise wins (winner, loser, weight).
inline Matrix build_pairwise_matrix(std::size_t n, const std::vector<std::tuple<std::size_t, std::size_t, double>>& comparisons) {
  detail::require(n >= 2, "matrix size must be at least 2");
  Matrix Y(n, std::vector<double>(n, 0.0));
  for (const auto& [w, l, wt] : comparisons) {
    detail::require(w < n && l < n && w != l, "invalid pairwise comparison indices");
    Y[w][l] += wt;
    Y[l][w] -= wt;
  }
  return Y;
}

// ---- 3. Three-Step Aesthetic Quotient Tower & Information Residue (Huang TRJ-0206, H4) -------------------------------------
//
// Models nested surjective quotients q_1 (individual plurality) -> q_2 (shared co-experience) -> q_3 (symbolized language)
// over N distinct fine-grained aesthetic states (uniform empirical law). Computes exact conditional Shannon entropies
// H(X | q_m(X)) in bits and the discriminative-inversion blindness rate at each quotient level.

struct QuotientTowerReport {
  std::size_t state_count = 0;
  std::size_t classes_q1 = 0;
  std::size_t classes_q2 = 0;
  std::size_t classes_q3 = 0;
  double residue_h1_bits = 0.0;           // H(X | q1(X))
  double residue_h2_bits = 0.0;           // H(X | q2(X))
  double residue_h3_bits = 0.0;           // H(X | q3(X))
  double blindness_rate_q1 = 0.0;         // share of distinct state pairs collapsed by q1
  double blindness_rate_q2 = 0.0;         // share of distinct state pairs collapsed by q2
  double blindness_rate_q3 = 0.0;         // share of distinct state pairs collapsed by q3
  bool strictly_increasing_residue = false;
};

inline QuotientTowerReport quotient_tower_residue(const std::vector<int>& q1_labels,
                                                  const std::vector<int>& q2_labels,
                                                  const std::vector<int>& q3_labels) {
  const std::size_t N = q1_labels.size();
  detail::require(N >= 2, "quotient tower requires at least 2 states");
  detail::require(q2_labels.size() == N && q3_labels.size() == N, "all quotient labelings must have equal length");

  // Check exact factorization: q1(x) == q1(y) => q2(x) == q2(y), and q2(x) == q2(y) => q3(x) == q3(y).
  std::map<int, int> map12, map23;
  for (std::size_t i = 0; i < N; ++i) {
    if (auto it = map12.find(q1_labels[i]); it != map12.end()) {
      detail::require(it->second == q2_labels[i], "q2 must factor through q1 (coarsening violated)");
    } else {
      map12[q1_labels[i]] = q2_labels[i];
    }
    if (auto it = map23.find(q2_labels[i]); it != map23.end()) {
      detail::require(it->second == q3_labels[i], "q3 must factor through q2 (coarsening violated)");
    } else {
      map23[q2_labels[i]] = q3_labels[i];
    }
  }

  auto analyze_level = [N](const std::vector<int>& labels) {
    std::map<int, std::size_t> fiber_sizes;
    for (int lbl : labels) ++fiber_sizes[lbl];
    double h_cond = 0.0;
    std::size_t collapsed_pairs = 0;
    for (const auto& [lbl, sz] : fiber_sizes) {
      (void)lbl;
      if (sz > 1) {
        h_cond += (static_cast<double>(sz) / static_cast<double>(N)) * std::log2(static_cast<double>(sz));
        collapsed_pairs += sz * (sz - 1) / 2;
      }
    }
    const double total_pairs = static_cast<double>(N * (N - 1) / 2);
    return std::tuple<std::size_t, double, double>{fiber_sizes.size(), h_cond, static_cast<double>(collapsed_pairs) / total_pairs};
  };

  QuotientTowerReport rep;
  rep.state_count = N;
  std::tie(rep.classes_q1, rep.residue_h1_bits, rep.blindness_rate_q1) = analyze_level(q1_labels);
  std::tie(rep.classes_q2, rep.residue_h2_bits, rep.blindness_rate_q2) = analyze_level(q2_labels);
  std::tie(rep.classes_q3, rep.residue_h3_bits, rep.blindness_rate_q3) = analyze_level(q3_labels);
  rep.strictly_increasing_residue =
      (rep.residue_h1_bits > 1e-12) && (rep.residue_h2_bits > rep.residue_h1_bits + 1e-12) &&
      (rep.residue_h3_bits > rep.residue_h2_bits + 1e-12);
  return rep;
}

// ---- 4. Cross-Judge Aesthetic Alignment & Debt of Generativity Diagnostics --------------------------------------------------

struct AestheticAlignment {
  HodgeJudgment judge_a;
  HodgeJudgment judge_b;
  double total_cosine = 0.0;                   // overall Frobenius cosine <Y_A, Y_B> / (||Y_A|| ||Y_B||)
  double gradient_cosine = 0.0;                // transitive potential alignment <G_A, G_B> / (||G_A|| ||G_B||)
  double curl_cosine = 0.0;                    // contextual/cyclic tension alignment <H_A, H_B> / (||H_A|| ||H_B||)
  double kendall_tau = 0.0;                    // rank correlation of transitive potentials s_A, s_B
  double orthogonal_inner_product_error = 0.0; // |<Y_A, Y_B> - (<G_A, G_B> + <H_A, H_B>)|
  double criticality_asymmetry = 0.0;          // |curl_ratio(A) - curl_ratio(B)|
  double pareto_jaccard = 1.0;                 // frontier concordance when frontiers supplied
  double debt_of_generativity_share = 0.0;     // share of evaluated works unendorsed by human steward
};

inline double upper_tri_inner(const Matrix& A, const Matrix& B) noexcept {
  double s = 0.0;
  const std::size_t n = A.size();
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = i + 1; j < n; ++j)
      s += A[i][j] * B[i][j];
  return s;
}

inline double kendall_tau_vectors(const std::vector<double>& a, const std::vector<double>& b, double tol = 1e-12) noexcept {
  const std::size_t n = a.size();
  if (n < 2) return 1.0;
  long long conc = 0, disc = 0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double da = a[i] - a[j];
      const double db = b[i] - b[j];
      const int sa = std::fabs(da) <= tol ? 0 : (da > 0 ? 1 : -1);
      const int sb = std::fabs(db) <= tol ? 0 : (db > 0 ? 1 : -1);
      if (sa != 0 && sb != 0) {
        if (sa == sb) ++conc;
        else ++disc;
      }
    }
  }
  const long long denom = conc + disc;
  return denom > 0 ? static_cast<double>(conc - disc) / static_cast<double>(denom) : 0.0;
}

inline AestheticAlignment compare_judgments(const Matrix& Y_a, const Matrix& Y_b,
                                            const std::vector<AestheticWork>& works = {}) {
  validate_skew_matrix(Y_a);
  validate_skew_matrix(Y_b);
  detail::require(Y_a.size() == Y_b.size(), "both judges must evaluate the same number of works");

  AestheticAlignment out;
  out.judge_a = hodge_decompose_judgment(Y_a);
  out.judge_b = hodge_decompose_judgment(Y_b);

  const double ip_y = upper_tri_inner(Y_a, Y_b);
  const double ip_g = upper_tri_inner(out.judge_a.gradient, out.judge_b.gradient);
  const double ip_h = upper_tri_inner(out.judge_a.harmonic_curl, out.judge_b.harmonic_curl);

  out.orthogonal_inner_product_error = std::fabs(ip_y - (ip_g + ip_h));
  out.total_cosine = (out.judge_a.total_energy > 1e-15 && out.judge_b.total_energy > 1e-15)
                         ? ip_y / std::sqrt(out.judge_a.total_energy * out.judge_b.total_energy)
                         : 0.0;
  out.gradient_cosine = (out.judge_a.gradient_energy > 1e-15 && out.judge_b.gradient_energy > 1e-15)
                            ? ip_g / std::sqrt(out.judge_a.gradient_energy * out.judge_b.gradient_energy)
                            : 0.0;
  out.curl_cosine = (out.judge_a.curl_energy > 1e-15 && out.judge_b.curl_energy > 1e-15)
                        ? ip_h / std::sqrt(out.judge_a.curl_energy * out.judge_b.curl_energy)
                        : 0.0;
  out.kendall_tau = kendall_tau_vectors(out.judge_a.potential, out.judge_b.potential);
  out.criticality_asymmetry = std::fabs(out.judge_a.curl_ratio - out.judge_b.curl_ratio);

  if (!works.empty()) {
    std::size_t unendorsed = 0;
    for (const auto& w : works) {
      if (!w.human_endorsed || w.provenance_grade == 'C') ++unendorsed;
    }
    out.debt_of_generativity_share = static_cast<double>(unendorsed) / static_cast<double>(works.size());
  }
  return out;
}

}  // namespace philosophy::aesthetics
