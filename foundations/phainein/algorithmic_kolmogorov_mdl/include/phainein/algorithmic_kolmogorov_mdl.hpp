// Algorithmic Information, Exact Lempel-Ziv 76 (LZ76) Production Complexity,
// Rissanen Minimum Description Length (MDL), and Krichevsky-Trofimov Universal
// Coding Regret (`phainein::algorithmic_kolmogorov_mdl`, ADR 0309).
//
// Bridges L2_Lang (symbolic production) and L3_Info (universal coding entropy) in ADR 0282.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace phainein::algorithmic_kolmogorov_mdl {

// ============================================================================
// 1. Exact Lempel-Ziv 76 (LZ76) Production Complexity & Normalized Rate
// ============================================================================

struct LZ76ComplexityAudit {
  std::size_t length{0};
  std::size_t phrase_count_c{0};
  double normalized_complexity{0.0};  // c * log2(n) / n
};

// Exact Lempel-Ziv (1976) exhaustive history parsing:
// Scans string s[0..n-1]; at position i, finds longest substring s[i..i+l-1] appearing
// as a contiguous substring starting at some j < i, then emits phrase s[i..i+l] (innovation).
inline LZ76ComplexityAudit compute_lz76(const std::string& s) {
  const std::size_t n = s.size();
  if (n == 0) throw std::invalid_argument("LZ76 requires non-empty string");

  std::size_t c = 1;
  std::size_t i = 1;
  while (i < n) {
    std::size_t best_len = 0;
    for (std::size_t j = 0; j < i; ++j) {
      std::size_t l = 0;
      while (i + l < n && s[j + l] == s[i + l]) {
        ++l;
      }
      if (l > best_len) best_len = l;
    }
    ++c;
    i += best_len + 1;
  }

  const double norm =
      (n > 1) ? (static_cast<double>(c) * std::log2(static_cast<double>(n)) /
                 static_cast<double>(n))
              : 1.0;
  return {n, c, norm};
}

// ============================================================================
// 2. Exact Krichevsky-Trofimov (KT) Universal Binary Coding Regret
//    P_KT(k, n-k) = prod_{i=0}^{k-1} (i + 1/2) * prod_{j=0}^{n-k-1} (j + 1/2) / n!
//    Exact regret above oracle empirical entropy: R_KT = -log2 P_KT - n*H_2(k/n)
//    Satisfies exact universal minimax bound: R_KT <= 0.5*log2(n) + 1!
// ============================================================================

struct UniversalKTCodeAudit {
  std::size_t n{0};
  std::size_t k{0};
  double kt_code_length_bits{0.0};
  double oracle_entropy_bits{0.0};
  double universal_regret_bits{0.0};
  double minimax_upper_bound{0.0};  // 0.5 * log2(n) + 1
  bool minimax_bound_holds{false};
};

inline UniversalKTCodeAudit audit_krichevsky_trofimov(std::size_t n, std::size_t k) {
  if (n == 0 || k > n) throw std::invalid_argument("Require n > 0 and k <= n");
  // Compute -log2 P_KT sequentially: P_KT(x_t=1 | k_t, t) = (k_t + 0.5) / (t + 1)
  double neg_log2_p = 0.0;
  for (std::size_t i = 0; i < k; ++i) {
    neg_log2_p -= std::log2(static_cast<double>(i) + 0.5);
  }
  for (std::size_t j = 0; j < n - k; ++j) {
    neg_log2_p -= std::log2(static_cast<double>(j) + 0.5);
  }
  for (std::size_t t = 1; t <= n; ++t) {
    neg_log2_p += std::log2(static_cast<double>(t));
  }

  const double p_hat = static_cast<double>(k) / static_cast<double>(n);
  double h_bin = 0.0;
  if (p_hat > 0.0 && p_hat < 1.0) {
    h_bin = -(p_hat * std::log2(p_hat) + (1.0 - p_hat) * std::log2(1.0 - p_hat));
  }
  const double oracle = static_cast<double>(n) * h_bin;
  const double regret = neg_log2_p - oracle;
  const double ub = 0.5 * std::log2(static_cast<double>(n)) + 1.0;

  return {n, k, neg_log2_p, oracle, regret, ub, (regret >= -1e-12 && regret <= ub + 1e-12)};
}

// ============================================================================
// 3. Rissanen Two-Part MDL Polynomial Order Selection (Occam Factor Audit)
//    MDL(d) = (n/2) * ln(RSS(d)/n) + ((d + 1)/2) * ln(n)
// ============================================================================

struct MDLSelectionAudit {
  std::size_t selected_degree{0};
  std::vector<double> rss_by_degree{};
  std::vector<double> mdl_by_degree{};
  bool recovers_true_order{false};
};

namespace detail {

inline std::vector<double> solve_linear(std::vector<std::vector<double>> A,
                                        std::vector<double> b) {
  const std::size_t m = A.size();
  for (std::size_t col = 0; col < m; ++col) {
    std::size_t piv = col;
    for (std::size_t r = col + 1; r < m; ++r) {
      if (std::abs(A[r][col]) > std::abs(A[piv][col])) piv = r;
    }
    std::swap(A[piv], A[col]);
    std::swap(b[piv], b[col]);
    const double d = A[col][col];
    for (std::size_t j = col; j < m; ++j) A[col][j] /= d;
    b[col] /= d;
    for (std::size_t r = 0; r < m; ++r) {
      if (r == col) continue;
      const double f = A[r][col];
      for (std::size_t j = col; j < m; ++j) A[r][j] -= f * A[col][j];
      b[r] -= f * b[col];
    }
  }
  return b;
}

}  // namespace detail

inline MDLSelectionAudit audit_mdl_polynomial_selection(double noise_amp = 0.08,
                                                        std::size_t max_deg = 4) {
  if (noise_amp <= 1e-5 || max_deg < 2 || max_deg > 6) {
    throw std::invalid_argument("Require noise_amp > 1e-5 and 2 <= max_deg <= 6");
  }
  // Deterministic true degree-2 generator: y_i = 1.0 - 0.5*x + 1.2*x^2 + deterministic zero-mean ripple
  const std::size_t n = 25;
  std::vector<double> xs(n), ys(n);
  for (std::size_t i = 0; i < n; ++i) {
    const double x = -1.0 + 2.0 * static_cast<double>(i) / static_cast<double>(n - 1);
    const double ripple = noise_amp * std::sin(11.0 * static_cast<double>(i) + 0.5);
    xs[i] = x;
    ys[i] = 1.0 - 0.5 * x + 1.2 * x * x + ripple;
  }

  MDLSelectionAudit out{};
  double best_mdl = 1e100;
  std::size_t best_d = 0;

  for (std::size_t d = 0; d <= max_deg; ++d) {
    const std::size_t m = d + 1;
    std::vector<std::vector<double>> G(m, std::vector<double>(m, 0.0));
    std::vector<double> rhs(m, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      std::vector<double> phi(m, 1.0);
      for (std::size_t p = 1; p < m; ++p) phi[p] = phi[p - 1] * xs[i];
      for (std::size_t r = 0; r < m; ++r) {
        rhs[r] += phi[r] * ys[i];
        for (std::size_t c = 0; c < m; ++c) G[r][c] += phi[r] * phi[c];
      }
    }
    const auto w = detail::solve_linear(G, rhs);
    double rss = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      double pred = 0.0, xp = 1.0;
      for (std::size_t p = 0; p < m; ++p) {
        pred += w[p] * xp;
        xp *= xs[i];
      }
      const double e = ys[i] - pred;
      rss += e * e;
    }
    const double mdl =
        0.5 * static_cast<double>(n) * std::log(std::max(rss / static_cast<double>(n), 1e-15)) +
        0.5 * static_cast<double>(m) * std::log(static_cast<double>(n));
    out.rss_by_degree.push_back(rss);
    out.mdl_by_degree.push_back(mdl);
    if (mdl < best_mdl) {
      best_mdl = mdl;
      best_d = d;
    }
  }
  out.selected_degree = best_d;
  out.recovers_true_order = (best_d == 2);
  return out;
}

}  // namespace phainein::algorithmic_kolmogorov_mdl
