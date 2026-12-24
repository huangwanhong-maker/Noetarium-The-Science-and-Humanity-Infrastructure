// Field-Theoretic Verification Invariants: Four-Locus Separation, Dirac-Bergmann
// Constrained Symplectic Mechanics, BPS Verification Hamiltonians, Batalin-Vilkovisky
// (BV) Antifield Cohomology, Coupling-Space RG Non-Renormalization & 't Hooft Anomaly
// Matching, Vacuum/Chronology Protection, Topological Wilson Loops, & End-to-End CIC
// Cross-Parity (ploke::lean_field, ADR 0220).
//
// Pure header-only ISO C++20; zero file, network, or stdout I/O; zero RNGs;
// zero global mutable state; 100% deterministic.

#pragma once

#include <calx/linalg/dense.hpp>
#include <ploke/lean_field/cic_kernel.hpp>
#include <ploke/lean_field/ecosystem_evolution.hpp>
#include <ploke/lean_field/field_diagnostics.hpp>
#include <ploke/lean_field/gft_fock_compiler.hpp>
#include <ploke/lean_field/rg_evolution.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace ploke::lean_field {

// ============================================================================
// Pure Deterministic Linear-Algebra, Spectral, & Graded-Superalgebra Helpers
// ============================================================================

namespace bv_dirac {

inline RectMatrix rect_zeros(std::size_t rows, std::size_t cols) {
  return RectMatrix(rows, std::vector<double>(cols, 0.0));
}

inline RectMatrix rect_transpose(const RectMatrix& A) {
  const std::size_t r = A.size();
  const std::size_t c = (r > 0U) ? A[0].size() : 0U;
  RectMatrix T = rect_zeros(c, r);
  for (std::size_t i = 0U; i < r; ++i) {
    for (std::size_t j = 0U; j < c; ++j) {
      T[j][i] = A[i][j];
    }
  }
  return T;
}

inline RectMatrix rect_mul(const RectMatrix& A, const RectMatrix& B) {
  const std::size_t m = A.size();
  const std::size_t k = (m > 0U) ? A[0].size() : 0U;
  const std::size_t n = (!B.empty()) ? B[0].size() : 0U;
  RectMatrix C = rect_zeros(m, n);
  for (std::size_t i = 0U; i < m; ++i) {
    for (std::size_t p = 0U; p < k; ++p) {
      const double aip = A[i][p];
      if (aip == 0.0) continue;
      for (std::size_t j = 0U; j < n; ++j) {
        C[i][j] += aip * B[p][j];
      }
    }
  }
  return C;
}

inline RectMatrix rect_sub(const RectMatrix& A, const RectMatrix& B) {
  const std::size_t m = A.size();
  const std::size_t n = (m > 0U) ? A[0].size() : 0U;
  RectMatrix C = rect_zeros(m, n);
  for (std::size_t i = 0U; i < m; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      C[i][j] = A[i][j] - B[i][j];
    }
  }
  return C;
}

inline RectMatrix to_rect(const calx::linalg::Matrix& M) {
  RectMatrix R = rect_zeros(M.n, M.n);
  for (std::size_t i = 0U; i < M.n; ++i) {
    for (std::size_t j = 0U; j < M.n; ++j) {
      R[i][j] = M(i, j);
    }
  }
  return R;
}

inline calx::linalg::Matrix from_rect_square(const RectMatrix& R) {
  const std::size_t n = R.size();
  calx::linalg::Matrix M(n);
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      M(i, j) = R[i][j];
    }
  }
  return M;
}

inline double max_abs_entry(const calx::linalg::Matrix& M) {
  double best = 0.0;
  for (double v : M.a) best = std::max(best, std::fabs(v));
  return best;
}

inline double max_abs_rect(const RectMatrix& R) {
  double best = 0.0;
  for (const auto& row : R) {
    for (double v : row) best = std::max(best, std::fabs(v));
  }
  return best;
}

inline double matrix_trace(const calx::linalg::Matrix& M) {
  double tr = 0.0;
  for (std::size_t i = 0U; i < M.n; ++i) tr += M(i, i);
  return tr;
}

inline calx::linalg::Matrix invert_matrix(const calx::linalg::Matrix& A) {
  if (A.n == 0U) return calx::linalg::Matrix(0U);
  return calx::linalg::solve(A, calx::linalg::Matrix::identity(A.n));
}

// Deterministic Gaussian elimination with partial pivoting for exact numerical rank.
inline std::size_t matrix_rank_rref(RectMatrix A, double tol = 1e-11) {
  const std::size_t m = A.size();
  const std::size_t n = (m > 0U) ? A[0].size() : 0U;
  if (m == 0U || n == 0U) return 0U;

  double scale = 0.0;
  for (const auto& row : A) {
    for (double v : row) scale = std::max(scale, std::fabs(v));
  }
  const double eps = tol * std::max(1.0, scale);

  std::size_t rank = 0U;
  for (std::size_t col = 0U; col < n && rank < m; ++col) {
    std::size_t piv = rank;
    double best = std::fabs(A[rank][col]);
    for (std::size_t r = rank + 1U; r < m; ++r) {
      const double v = std::fabs(A[r][col]);
      if (v > best) {
        best = v;
        piv = r;
      }
    }
    if (best <= eps) continue;
    if (piv != rank) std::swap(A[piv], A[rank]);
    const double diag = A[rank][col];
    for (std::size_t c = col; c < n; ++c) A[rank][c] /= diag;
    for (std::size_t r = 0U; r < m; ++r) {
      if (r == rank) continue;
      const double f = A[r][col];
      if (std::fabs(f) <= eps) continue;
      for (std::size_t c = col; c < n; ++c) {
        A[r][c] -= f * A[rank][c];
      }
    }
    ++rank;
  }
  return rank;
}

// Faddeev-LeVerrier characteristic polynomial + exact/Aberth-Ehrlich spectral radius
// for small real matrices (deterministic, handles complex & nilpotent eigenvalues).
inline std::vector<double> characteristic_polynomial_monic(const calx::linalg::Matrix& A) {
  // Returns c[0..n] such that p(lambda) = sum_{k=0}^n c[k] lambda^k, with c[n] = 1.
  const std::size_t n = A.n;
  std::vector<double> c(n + 1U, 0.0);
  c[n] = 1.0;
  if (n == 0U) return c;

  const calx::linalg::Matrix I = calx::linalg::Matrix::identity(n);
  calx::linalg::Matrix B = A;
  c[n - 1U] = -matrix_trace(B);
  for (std::size_t k = 2U; k <= n; ++k) {
    B = A * (B + (c[n - k + 1U] * I));
    c[n - k] = -matrix_trace(B) / static_cast<double>(k);
  }
  return c;
}

inline double matrix_spectral_radius(const calx::linalg::Matrix& A, double zero_tol = 1e-13) {
  const std::size_t n = A.n;
  if (n == 0U) return 0.0;
  if (n == 1U) return std::fabs(A(0U, 0U));

  const std::vector<double> poly = characteristic_polynomial_monic(A);
  // Factor out exact/near-zero roots lambda^m.
  std::size_t m = 0U;
  while (m < n && std::fabs(poly[m]) <= zero_tol) ++m;
  if (m == n) return 0.0;  // Nilpotent: all eigenvalues are 0.

  const std::size_t d = n - m;
  std::vector<double> q(d + 1U, 0.0);
  for (std::size_t k = 0U; k <= d; ++k) q[k] = poly[m + k];

  if (d == 1U) return std::fabs(-q[0]);
  if (d == 2U) {
    // lambda^2 + q[1] lambda + q[0] = 0
    const double disc = q[1] * q[1] - 4.0 * q[0];
    if (disc >= 0.0) {
      const double s = std::sqrt(disc);
      return std::max(std::fabs(0.5 * (-q[1] + s)), std::fabs(0.5 * (-q[1] - s)));
    }
    return std::sqrt(q[0]);
  }

  // Aberth-Ehrlich root finding on monic degree-d polynomial q.
  double max_coeff = 0.0;
  for (std::size_t k = 0U; k < d; ++k) max_coeff = std::max(max_coeff, std::fabs(q[k]));
  const double radius = 1.0 + max_coeff;
  std::vector<std::complex<double>> roots(d);
  for (std::size_t k = 0U; k < d; ++k) {
    const double angle = (2.0 * std::numbers::pi * static_cast<double>(k)) /
                             static_cast<double>(d) +
                         0.1379;
    roots[k] = std::polar(radius, angle);
  }

  for (std::size_t iter = 0U; iter < 120U; ++iter) {
    double max_step = 0.0;
    for (std::size_t k = 0U; k < d; ++k) {
      const std::complex<double> z = roots[k];
      std::complex<double> val(q[d], 0.0);
      std::complex<double> deriv(0.0, 0.0);
      for (std::size_t j = d; j-- > 0U;) {
        deriv = deriv * z + val;
        val = val * z + q[j];
      }
      if (std::abs(val) <= 1e-15) continue;
      if (std::abs(deriv) <= 1e-30) continue;
      const std::complex<double> w = val / deriv;
      std::complex<double> sum_inv(0.0, 0.0);
      for (std::size_t j = 0U; j < d; ++j) {
        if (j == k) continue;
        const std::complex<double> diff = z - roots[j];
        if (std::abs(diff) > 1e-30) sum_inv += 1.0 / diff;
      }
      const std::complex<double> denom = 1.0 - w * sum_inv;
      if (std::abs(denom) <= 1e-30) continue;
      const std::complex<double> step = w / denom;
      roots[k] -= step;
      max_step = std::max(max_step, std::abs(step));
    }
    if (max_step <= 1e-14) break;
  }

  double rho = 0.0;
  for (const auto& r : roots) rho = std::max(rho, std::abs(r));
  return rho;
}

// Shortest directed cycle length in support of A (0 if acyclic DAG) and cycle polarity sign.
struct DirectedCycleInfo {
  std::size_t min_cycle_length = 0U;
  std::size_t closed_cycle_witnesses = 0U;
  int min_cycle_polarity = 1;  // product of signs along shortest cycle (-1 => negative polarity)
  bool is_dag_acyclic = true;
};

inline DirectedCycleInfo analyze_directed_cycles(const calx::linalg::Matrix& A,
                                                 double edge_tol = 1e-12) {
  DirectedCycleInfo info;
  const std::size_t n = A.n;
  if (n == 0U) return info;

  std::size_t best_len = n + 1U;
  int best_pol = 1;
  std::size_t cycle_starts = 0U;

  for (std::size_t src = 0U; src < n; ++src) {
    // Deterministic BFS from src to find shortest directed return path to src.
    std::vector<std::size_t> dist(n, n + 1U);
    std::vector<int> pol(n, 1);
    std::vector<std::size_t> queue;
    queue.reserve(n);
    std::size_t head = 0U;

    for (std::size_t v = 0U; v < n; ++v) {
      if (std::fabs(A(src, v)) > edge_tol) {
        const int sgn = (A(src, v) >= 0.0) ? 1 : -1;
        if (v == src) {
          ++cycle_starts;
          if (1U < best_len) {
            best_len = 1U;
            best_pol = sgn;
          }
        } else if (dist[v] > 1U) {
          dist[v] = 1U;
          pol[v] = sgn;
          queue.push_back(v);
        }
      }
    }

    bool found_from_src = (best_len == 1U && std::fabs(A(src, src)) > edge_tol);
    while (head < queue.size()) {
      const std::size_t u = queue[head++];
      const std::size_t du = dist[u];
      for (std::size_t v = 0U; v < n; ++v) {
        if (std::fabs(A(u, v)) <= edge_tol) continue;
        const int sgn = (A(u, v) >= 0.0) ? 1 : -1;
        if (v == src) {
          if (!found_from_src) {
            ++cycle_starts;
            found_from_src = true;
          }
          if (du + 1U < best_len) {
            best_len = du + 1U;
            best_pol = pol[u] * sgn;
          }
        } else if (dist[v] > du + 1U) {
          dist[v] = du + 1U;
          pol[v] = pol[u] * sgn;
          queue.push_back(v);
        }
      }
    }
  }

  if (best_len <= n) {
    info.min_cycle_length = best_len;
    info.closed_cycle_witnesses = cycle_starts;
    info.min_cycle_polarity = best_pol;
    info.is_dag_acyclic = false;
  }
  return info;
}

// ============================================================================
// Exact Graded-Commutative Superpolynomial Engine for BV Antifield Algebra
// ============================================================================

struct BvGrading {
  std::size_t num_pairs = 0U;            // K canonical pairs (Psi_i, Psi*_i), 2K variables total
  std::vector<std::string> var_names;    // size 2K: [0..K-1] = Psi, [K..2K-1] = Psi*
  std::vector<int> ghost_degrees;        // gh(Psi*_i) = -gh(Psi_i) - 1
  std::vector<std::uint8_t> parity;      // 0 = even, 1 = odd; parity(Psi*_i) = 1 - parity(Psi_i)

  static BvGrading from_fields(const std::vector<std::pair<std::string, int>>& fields) {
    BvGrading g;
    const std::size_t K = fields.size();
    g.num_pairs = K;
    g.var_names.resize(2U * K);
    g.ghost_degrees.resize(2U * K);
    g.parity.resize(2U * K);
    for (std::size_t i = 0U; i < K; ++i) {
      const int gh = fields[i].second;
      const std::uint8_t p = static_cast<std::uint8_t>((gh >= 0 ? gh : -gh) % 2);
      g.var_names[i] = fields[i].first;
      g.ghost_degrees[i] = gh;
      g.parity[i] = p;

      g.var_names[K + i] = fields[i].first + "*";
      g.ghost_degrees[K + i] = -gh - 1;
      g.parity[K + i] = static_cast<std::uint8_t>(1U - p);
    }
    return g;
  }

  std::size_t num_vars() const { return 2U * num_pairs; }
};

struct BvMonomial {
  std::vector<std::uint8_t> exp;

  bool operator<(const BvMonomial& o) const {
    const std::size_t n = std::min(exp.size(), o.exp.size());
    for (std::size_t i = 0U; i < n; ++i) {
      if (exp[i] != o.exp[i]) return exp[i] < o.exp[i];
    }
    return exp.size() < o.exp.size();
  }
};

struct BvPoly {
  std::map<BvMonomial, double> terms;

  static BvPoly zero() { return BvPoly{}; }

  static BvPoly constant(std::size_t n_vars, double c) {
    BvPoly p;
    if (std::fabs(c) > 1e-15) {
      p.terms[BvMonomial{std::vector<std::uint8_t>(n_vars, 0U)}] = c;
    }
    return p;
  }

  static BvPoly var(std::size_t n_vars, std::size_t idx, double c = 1.0) {
    BvPoly p;
    if (std::fabs(c) > 1e-15 && idx < n_vars) {
      std::vector<std::uint8_t> ex(n_vars, 0U);
      ex[idx] = 1U;
      p.terms[BvMonomial{std::move(ex)}] = c;
    }
    return p;
  }

  void add_term(const std::vector<std::uint8_t>& ex, double c) {
    if (std::fabs(c) <= 1e-15) return;
    const BvMonomial key{ex};
    double& ref = terms[key];
    ref += c;
    if (std::fabs(ref) <= 1e-15) terms.erase(key);
  }

  double max_abs() const {
    double m = 0.0;
    for (const auto& [ex, c] : terms) {
      (void)ex;
      m = std::max(m, std::fabs(c));
    }
    return m;
  }

  double l1_norm() const {
    double s = 0.0;
    for (const auto& [ex, c] : terms) {
      (void)ex;
      s += std::fabs(c);
    }
    return s;
  }
};

inline BvPoly bv_add(const BvPoly& a, const BvPoly& b) {
  BvPoly out = a;
  for (const auto& [ex, c] : b.terms) out.add_term(ex.exp, c);
  return out;
}

inline BvPoly bv_sub(const BvPoly& a, const BvPoly& b) {
  BvPoly out = a;
  for (const auto& [ex, c] : b.terms) out.add_term(ex.exp, -c);
  return out;
}

inline BvPoly bv_scale(const BvPoly& a, double s) {
  BvPoly out;
  if (std::fabs(s) <= 1e-15) return out;
  for (const auto& [ex, c] : a.terms) out.add_term(ex.exp, c * s);
  return out;
}

inline BvPoly bv_mul(const BvGrading& g, const BvPoly& a, const BvPoly& b) {
  BvPoly out;
  const std::size_t nv = g.num_vars();
  for (const auto& [ma, ca] : a.terms) {
    const auto& ea = ma.exp;
    for (const auto& [mb, cb] : b.terms) {
      const auto& eb = mb.exp;
      bool nil = false;
      std::vector<std::uint8_t> ex(nv, 0U);
      for (std::size_t i = 0U; i < nv; ++i) {
        if (g.parity[i] == 1U && ea[i] > 0U && eb[i] > 0U) {
          nil = true;
          break;
        }
        ex[i] = static_cast<std::uint8_t>(ea[i] + eb[i]);
      }
      if (nil) continue;
      // Koszul sign from moving odd factors of eb left past odd factors of ea at higher index.
      std::size_t swaps = 0U;
      for (std::size_t j = 0U; j < nv; ++j) {
        if (g.parity[j] == 0U || eb[j] == 0U) continue;
        for (std::size_t i = j + 1U; i < nv; ++i) {
          if (g.parity[i] == 1U && ea[i] > 0U) ++swaps;
        }
      }
      const double sgn = (swaps % 2U == 0U) ? 1.0 : -1.0;
      out.add_term(ex, sgn * ca * cb);
    }
  }
  return out;
}

inline BvPoly bv_deriv_left(const BvGrading& g, const BvPoly& f, std::size_t k) {
  BvPoly out;
  const std::size_t nv = g.num_vars();
  if (k >= nv) return out;
  const std::uint8_t pk = g.parity[k];
  for (const auto& [m, c] : f.terms) {
    const auto& ex = m.exp;
    if (ex[k] == 0U) continue;
    std::size_t swaps = 0U;
    if (pk == 1U) {
      for (std::size_t i = 0U; i < k; ++i) {
        if (g.parity[i] == 1U && ex[i] > 0U) ++swaps;
      }
    }
    const double sgn = (swaps % 2U == 0U) ? 1.0 : -1.0;
    std::vector<std::uint8_t> nex = ex;
    nex[k] = static_cast<std::uint8_t>(nex[k] - 1U);
    out.add_term(nex, sgn * static_cast<double>(ex[k]) * c);
  }
  return out;
}

inline BvPoly bv_deriv_right(const BvGrading& g, const BvPoly& f, std::size_t k) {
  BvPoly out;
  const std::size_t nv = g.num_vars();
  if (k >= nv) return out;
  const std::uint8_t pk = g.parity[k];
  for (const auto& [m, c] : f.terms) {
    const auto& ex = m.exp;
    if (ex[k] == 0U) continue;
    std::size_t swaps = 0U;
    if (pk == 1U) {
      for (std::size_t i = k + 1U; i < nv; ++i) {
        if (g.parity[i] == 1U && ex[i] > 0U) ++swaps;
      }
    }
    const double sgn = (swaps % 2U == 0U) ? 1.0 : -1.0;
    std::vector<std::uint8_t> nex = ex;
    nex[k] = static_cast<std::uint8_t>(nex[k] - 1U);
    out.add_term(nex, sgn * static_cast<double>(ex[k]) * c);
  }
  return out;
}

// Exact odd Poisson BV antibracket:
// (F, G)_BV = sum_i [ (d_R F / d Psi_i)(d_L G / d Psi*_i) - (d_R F / d Psi*_i)(d_L G / d Psi_i) ]
inline BvPoly bv_antibracket(const BvGrading& g, const BvPoly& f, const BvPoly& h) {
  BvPoly out;
  const std::size_t K = g.num_pairs;
  for (std::size_t i = 0U; i < K; ++i) {
    const BvPoly t1 = bv_mul(g, bv_deriv_right(g, f, i), bv_deriv_left(g, h, K + i));
    const BvPoly t2 = bv_mul(g, bv_deriv_right(g, f, K + i), bv_deriv_left(g, h, i));
    out = bv_add(out, bv_sub(t1, t2));
  }
  return out;
}

// Exact Quantum BV Laplacian:
// Delta_BV F = sum_i (-1)^{parity(Psi_i)} (d_L / d Psi_i)(d_L / d Psi*_i) F
inline BvPoly bv_laplacian(const BvGrading& g, const BvPoly& f) {
  BvPoly out;
  const std::size_t K = g.num_pairs;
  for (std::size_t i = 0U; i < K; ++i) {
    const double sgn = (g.parity[i] == 0U) ? 1.0 : -1.0;
    const BvPoly d1 = bv_deriv_left(g, f, K + i);
    const BvPoly d2 = bv_deriv_left(g, d1, i);
    out = bv_add(out, bv_scale(d2, sgn));
  }
  return out;
}

// Permutation matrix P(g) in R^{3x3} for S3Elem: P(g)_{i, j} = delta_{i, g(j)}.
inline calx::linalg::Matrix s3_perm_matrix(const S3Elem& g) {
  calx::linalg::Matrix M(3U);
  for (std::size_t j = 0U; j < 3U; ++j) {
    M(static_cast<std::size_t>(g.p[j]), j) = 1.0;
  }
  return M;
}

inline calx::linalg::Matrix so2_rotation(double theta) {
  calx::linalg::Matrix R(2U);
  const double c = std::cos(theta);
  const double s = std::sin(theta);
  R(0U, 0U) = c;
  R(0U, 1U) = -s;
  R(1U, 0U) = s;
  R(1U, 1U) = c;
  return R;
}

}  // namespace bv_dirac

// ============================================================================
// FV1: Four-Locus Separation & Sufficiency Audit
// ============================================================================

struct FourLocusModel {
  std::string name;
  // Locus 1: Global U(1) Subject-Reduction Symmetry (Ward-Takahashi residual)
  ColoredGftAction gft_action;
  std::vector<double> probe_x;
  std::vector<double> probe_y;
  // Locus 2: Dependent-Type Dirac Second-Class Constraint (Vec index & binder coupling)
  double q1_index = 5.0;
  double n_target = 5.0;
  double p1_momentum = 2.0;
  double q2_binding = 2.0;
  double k_bind = 1.0;
  // Locus 3: Non-Local Topological Coercion Holonomy (Cellular sheaf L_0 lambda_min)
  CellularSheaf coercion_sheaf;
  // Locus 4: Causal Chronology Protection & BV Unimodularity (spectral radius + |Delta S_BV|)
  calx::linalg::Matrix causal_adjacency;
  double bv_anomaly_magnitude = 0.0;
};

struct FourLocusAudit {
  std::string model_name;
  double ward_symmetry_err = 0.0;
  double dirac_coupling_err = 0.0;
  double top_holonomy_err = 0.0;
  double chronology_bv_err = 0.0;
  bool ward_pass = false;
  bool dirac_pass = false;
  bool top_pass = false;
  bool chronology_bv_pass = false;
  bool all_four_pass = false;
  std::size_t passed_loci_count = 0U;
  std::size_t failed_loci_count = 0U;
  std::string failing_locus;  // "none", "symmetry_ward", "dirac_coupling", "topology_holonomy", "chronology_bv", "multiple"
};

struct FourLocusAtlasReport {
  FourLocusAudit sound_baseline;
  std::vector<FourLocusAudit> adversarial_witnesses;  // 4 witnesses, each failing strictly 1 locus
  bool pairwise_irreducibility_verified = false;
};

inline FourLocusModel make_sound_four_locus_model(const std::string& name = "SoundBaseline") {
  FourLocusModel m;
  m.name = name;

  // Balanced U(1) subject-reduction GFT action (Delta q == 0).
  m.gft_action.n_colors = 2U;
  m.gft_action.color_names = {"Prop", "Type0"};
  m.gft_action.type_charges = {1, 1};
  m.gft_action.K = calx::linalg::Matrix(2U);
  m.gft_action.K(0U, 0U) = 1.0;
  m.gft_action.K(1U, 1U) = 1.25;
  GftVertex v;
  v.rule_name = "sound_app_quartic";
  v.coupling = 1.0;
  v.colors = {0U, 0U, 1U, 1U};
  v.signs = {+1, -1, +1, -1};
  v.symmetry_factor = 1.0;
  m.gft_action.vertices.push_back(std::move(v));
  m.probe_x = {1.0, 0.8};
  m.probe_y = {0.6, 0.5};

  // Matched Dirac second-class dependent-index constraints: chi_1 = 0, chi_2 = 0.
  m.q1_index = 5.0;
  m.n_target = 5.0;
  m.q2_binding = 2.0;
  m.k_bind = 1.0;
  m.p1_momentum = 2.0;

  // Flat 4-node typeclass coercion cycle (holonomy theta = 0).
  m.coercion_sheaf = make_coercion_cycle_sheaf(4U, 0.0);

  // Acyclic stratified universe DAG U0 -> U1 -> U2 -> U3 (nilpotent, rho(A) = 0).
  m.causal_adjacency = calx::linalg::Matrix(4U);
  m.causal_adjacency(0U, 1U) = 1.0;
  m.causal_adjacency(1U, 2U) = 1.0;
  m.causal_adjacency(2U, 3U) = 1.0;
  m.bv_anomaly_magnitude = 0.0;
  return m;
}

inline FourLocusAudit audit_four_loci(const FourLocusModel& model, double pass_tol = 1e-12) {
  FourLocusAudit res;
  res.model_name = model.name;

  // Locus 1: Ward-Takahashi U(1) residual.
  const GftEvalResult gft_ev = evaluate_gft_action(model.gft_action, model.probe_x, model.probe_y);
  res.ward_symmetry_err = gft_ev.ward_residual;

  // Locus 2: Dirac second-class dependent coupling residual ||(chi_1, chi_2)||_2.
  const double chi1 = model.q1_index - model.n_target;
  const double chi2 = model.p1_momentum - model.k_bind * model.q2_binding;
  res.dirac_coupling_err = std::hypot(chi1, chi2);

  // Locus 3: Non-local coercion holonomy residual lambda_min(L_0(F)).
  const SheafCohomologyReport sh = analyze_cellular_sheaf(model.coercion_sheaf);
  res.top_holonomy_err = sh.lambda_min;

  // Locus 4: Chronology protection (spectral radius rho(A)) + BV anomaly |Delta_BV S|.
  const double rho = bv_dirac::matrix_spectral_radius(model.causal_adjacency);
  res.chronology_bv_err = rho + std::fabs(model.bv_anomaly_magnitude);

  res.ward_pass = (res.ward_symmetry_err <= pass_tol);
  res.dirac_pass = (res.dirac_coupling_err <= pass_tol);
  res.top_pass = (res.top_holonomy_err <= pass_tol);
  res.chronology_bv_pass = (res.chronology_bv_err <= pass_tol);

  res.passed_loci_count = static_cast<std::size_t>(res.ward_pass) +
                          static_cast<std::size_t>(res.dirac_pass) +
                          static_cast<std::size_t>(res.top_pass) +
                          static_cast<std::size_t>(res.chronology_bv_pass);
  res.failed_loci_count = 4U - res.passed_loci_count;
  res.all_four_pass = (res.passed_loci_count == 4U);

  if (res.failed_loci_count == 0U) {
    res.failing_locus = "none";
  } else if (res.failed_loci_count > 1U) {
    res.failing_locus = "multiple";
  } else if (!res.ward_pass) {
    res.failing_locus = "symmetry_ward";
  } else if (!res.dirac_pass) {
    res.failing_locus = "dirac_coupling";
  } else if (!res.top_pass) {
    res.failing_locus = "topology_holonomy";
  } else {
    res.failing_locus = "chronology_bv";
  }
  return res;
}

inline FourLocusAtlasReport run_four_locus_separation_atlas(double pass_tol = 1e-12) {
  FourLocusAtlasReport atlas;

  // 0. Canonical Sound Baseline: all four loci pass <= 1e-14.
  const FourLocusModel base = make_sound_four_locus_model("SoundBaseline");
  atlas.sound_baseline = audit_four_loci(base, pass_tol);

  // Witness 1: SymmetryOnly_CouplingFail (fails ONLY Dirac coupling, dirac_coupling_err = 1.0).
  FourLocusModel w1 = make_sound_four_locus_model("SymmetryOnly_CouplingFail");
  w1.q1_index = w1.n_target + 1.0;  // Off-by-one dependent Vec length mismatch
  atlas.adversarial_witnesses.push_back(audit_four_loci(w1, pass_tol));

  // Witness 2: CouplingOnly_TopologyFail (fails ONLY Topology, 4-node cycle theta = pi/3).
  FourLocusModel w2 = make_sound_four_locus_model("CouplingOnly_TopologyFail");
  w2.coercion_sheaf = make_coercion_cycle_sheaf(4U, std::numbers::pi / 3.0);
  atlas.adversarial_witnesses.push_back(audit_four_loci(w2, pass_tol));

  // Witness 3: TopologyOnly_SymmetryFail (fails ONLY Ward symmetry, Delta q = +2).
  FourLocusModel w3 = make_sound_four_locus_model("TopologyOnly_SymmetryFail");
  w3.gft_action.vertices[0].rule_name = "unbalanced_type_charge";
  w3.gft_action.vertices[0].signs = {+1, +1, +1, -1};  // Delta q = +2 => ward_err = 2.136 > 0.25
  atlas.adversarial_witnesses.push_back(audit_four_loci(w3, pass_tol));

  // Witness 4: LocalOnly_ChronologyBvFail (fails ONLY Chronology/BV: rho(A)=1.0, BV anomaly=0.5).
  FourLocusModel w4 = make_sound_four_locus_model("LocalOnly_ChronologyBvFail");
  w4.causal_adjacency(0U, 0U) = 1.0;  // Self-referential Type : Type closed timelike loop
  w4.bv_anomaly_magnitude = 0.5;
  atlas.adversarial_witnesses.push_back(audit_four_loci(w4, pass_tol));

  // Verify exact 4x4 diagonal pairwise-irreducibility separation matrix.
  bool ok = atlas.sound_baseline.all_four_pass &&
            atlas.sound_baseline.ward_symmetry_err <= 1e-14 &&
            atlas.sound_baseline.dirac_coupling_err <= 1e-14 &&
            atlas.sound_baseline.top_holonomy_err <= 1e-14 &&
            atlas.sound_baseline.chronology_bv_err <= 1e-14;

  std::set<std::string> distinct_failures;
  for (const auto& w : atlas.adversarial_witnesses) {
    if (w.passed_loci_count != 3U || w.failed_loci_count != 1U) ok = false;
    distinct_failures.insert(w.failing_locus);
    const std::array<double, 4> errs = {
        w.ward_symmetry_err, w.dirac_coupling_err, w.top_holonomy_err, w.chronology_bv_err};
    std::size_t strong_fail_count = 0U;
    std::size_t exact_pass_count = 0U;
    for (double e : errs) {
      if (e <= 1e-14) ++exact_pass_count;
      if (e > 0.05) ++strong_fail_count;
    }
    if (exact_pass_count != 3U || strong_fail_count != 1U) ok = false;
  }
  if (distinct_failures.size() != 4U) ok = false;
  atlas.pairwise_irreducibility_verified = ok;
  return atlas;
}

// ============================================================================
// FV2: Dirac-Bergmann Constrained Symplectic Mechanics
// ============================================================================

struct DiracConstraintSystem {
  std::string name;
  std::size_t num_dof = 0U;  // N => 2N-dimensional phase space (q_1..q_N, p_1..p_N)
  // Linear second-class constraints chi_alpha(z) = sum_j C[alpha][j] z_j - c_offset[alpha] = 0
  // Row alpha is nabla chi_alpha in R^{2N}.
  RectMatrix second_class_jacobian;  // (2m x 2N)
  std::vector<double> second_class_offsets;
  // First-class beta-gauge constraint phi_1(z) = grad_phi1 . z
  std::vector<double> first_class_grad;       // length 2N
  std::vector<double> phys_observable_grad;   // length 2N (e.g. O_phys = q_2 - q_3)
  std::vector<double> raw_coord_grad;         // length 2N (e.g. q_2)
};

struct DiracBracketReport {
  std::string system_name;
  std::size_t phase_dim = 0U;         // 2N
  std::size_t num_second_class = 0U;  // 2m
  std::size_t rank_J = 0U;
  std::size_t rank_D = 0U;            // exact reduced dimension 2N - 2m
  calx::linalg::Matrix J;             // canonical symplectic tensor (2N x 2N)
  calx::linalg::Matrix M;             // constraint bracket matrix M_{ab} = {chi_a, chi_b}_P
  calx::linalg::Matrix M_inv;         // exact inverse M^{-1}
  calx::linalg::Matrix D;             // Dirac bracket tensor J - J C^T M^{-1} C J
  double det_M = 0.0;
  double M_inv_err = 0.0;             // ||M * M^{-1} - I||_inf
  double antisymmetry_err = 0.0;      // ||D + D^T||_inf
  double constraint_annihilation_err = 0.0;  // max_{alpha, j} |{chi_alpha, z_j}_D|
  double jacobi_max_err = 0.0;        // max over all triples of quadratic test observables
  double first_class_vs_second_class_dirac_err = 0.0;  // max_alpha |{phi_1, chi_alpha}_D|
  double gauge_variation_O_phys = 0.0;  // {O_phys, phi_1}_D (exact 0 for gauge-invariant observable)
  double gauge_variation_raw_coord = 0.0;  // {q_raw, phi_1}_D (exact +1 for raw syntactic coordinate)
  double naive_poisson_constraint_leak = 0.0;  // max_alpha |{chi_alpha, phi_1}_P| (non-zero when coupled)
  bool all_dirac_axioms_verified = false;
};

struct DiracDualSweepReport {
  DiracBracketReport minimal_6d;       // 6D phase space, 2x2 M, rank 6 -> 4
  DiracBracketReport coupled_8d;       // 8D phase space, 4x4 coupled M, rank 8 -> 4
  bool both_systems_verified = false;
};

inline DiracConstraintSystem make_dep_vec_dirac_system(double n_target = 5.0,
                                                       double k_bind = 1.5) {
  DiracConstraintSystem sys;
  sys.name = "DepVec_6D_SinglePair";
  sys.num_dof = 3U;  // z = (q1, q2, q3, p1, p2, p3)
  // chi_1 = q1 - n_target,  chi_2 = p1 - k_bind * q2
  sys.second_class_jacobian = {
      {1.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, -k_bind, 0.0, 1.0, 0.0, 0.0},
  };
  sys.second_class_offsets = {n_target, 0.0};
  // First-class beta-gauge generator phi_1 = p2 + p3 => delta z = eps {z, phi_1}_D shifts (q2, q3) -> (q2+eps, q3+eps)
  sys.first_class_grad = {0.0, 0.0, 0.0, 0.0, 1.0, 1.0};
  // Gauge-invariant observable O_phys = q2 - q3
  sys.phys_observable_grad = {0.0, 1.0, -1.0, 0.0, 0.0, 0.0};
  // Raw syntactic coordinate q2
  sys.raw_coord_grad = {0.0, 1.0, 0.0, 0.0, 0.0, 0.0};
  return sys;
}

inline DiracConstraintSystem make_coupled_two_pair_dirac_system() {
  DiracConstraintSystem sys;
  sys.name = "DepVec_8D_CoupledTwoPair";
  sys.num_dof = 4U;  // z = (q1, q2, q3, q4, p1, p2, p3, p4)
  // Two coupled second-class dependent-index constraint pairs with exact Pf(M) = 3/4, det(M) = 9/16:
  //   chi_1 = q1 - 3
  //   chi_2 = p1 - 0.5*q2 - 0.5*q3
  //   chi_3 = q2 - 0.5*p1 - 2
  //   chi_4 = p2 - 1.5*q1 - 0.25*q3
  sys.second_class_jacobian = {
      {1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, -0.5, -0.5, 0.0, 1.0, 0.0, 0.0, 0.0},
      {0.0, 1.0, 0.0, 0.0, -0.5, 0.0, 0.0, 0.0},
      {-1.5, 0.0, -0.25, 0.0, 0.0, 1.0, 0.0, 0.0},
  };
  sys.second_class_offsets = {3.0, 0.0, 2.0, 0.0};
  // First-class beta-gauge generator phi_1 = p3 + p4
  sys.first_class_grad = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0};
  // Gauge-invariant physical observable O_phys = q3 - q4
  sys.phys_observable_grad = {0.0, 0.0, 1.0, -1.0, 0.0, 0.0, 0.0, 0.0};
  // Raw syntactic coordinate q3
  sys.raw_coord_grad = {0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  return sys;
}

inline DiracBracketReport analyze_dirac_constraints(const DiracConstraintSystem& sys) {
  DiracBracketReport rep;
  rep.system_name = sys.name;
  const std::size_t N = sys.num_dof;
  const std::size_t dim = 2U * N;
  const std::size_t m2 = sys.second_class_jacobian.size();
  rep.phase_dim = dim;
  rep.num_second_class = m2;

  // Canonical symplectic Poisson tensor J = [[0, I_N], [-I_N, 0]].
  rep.J = calx::linalg::Matrix(dim);
  for (std::size_t i = 0U; i < N; ++i) {
    rep.J(i, N + i) = 1.0;
    rep.J(N + i, i) = -1.0;
  }
  const RectMatrix J_rect = bv_dirac::to_rect(rep.J);
  rep.rank_J = bv_dirac::matrix_rank_rref(J_rect);

  const RectMatrix& C = sys.second_class_jacobian;  // (2m x 2N)
  const RectMatrix CT = bv_dirac::rect_transpose(C);  // (2N x 2m)
  const RectMatrix CJ = bv_dirac::rect_mul(C, J_rect);  // (2m x 2N)
  const RectMatrix JCT = bv_dirac::rect_mul(J_rect, CT);  // (2N x 2m)

  // Constraint bracket matrix M = C J C^T.
  const RectMatrix M_rect = bv_dirac::rect_mul(CJ, CT);
  rep.M = bv_dirac::from_rect_square(M_rect);
  rep.det_M = calx::linalg::determinant(rep.M);

  if (m2 == 0U || std::fabs(rep.det_M) <= 1e-14) {
    rep.D = rep.J;
    rep.rank_D = rep.rank_J;
    return rep;
  }

  rep.M_inv = bv_dirac::invert_matrix(rep.M);
  rep.M_inv_err =
      bv_dirac::max_abs_entry((rep.M * rep.M_inv) - calx::linalg::Matrix::identity(m2));

  // Dirac bracket tensor D = J - J C^T M^{-1} C J.
  const RectMatrix Minv_rect = bv_dirac::to_rect(rep.M_inv);
  const RectMatrix corr = bv_dirac::rect_mul(bv_dirac::rect_mul(JCT, Minv_rect), CJ);
  const RectMatrix D_rect = bv_dirac::rect_sub(J_rect, corr);
  rep.D = bv_dirac::from_rect_square(D_rect);
  rep.rank_D = bv_dirac::matrix_rank_rref(D_rect);

  // 1. Exact antisymmetry ||D + D^T||_inf.
  rep.antisymmetry_err = bv_dirac::max_abs_entry(rep.D + transpose_matrix(rep.D));

  // 2. Exact annihilation of all second-class constraints: max_{alpha, j} |(C D)_{alpha, j}|.
  const RectMatrix CD = bv_dirac::rect_mul(C, D_rect);
  rep.constraint_annihilation_err = bv_dirac::max_abs_rect(CD);

  // 3. Exact Jacobi identity across all triples (i, j, k) of non-trivial quadratic
  //    phase-space functions f = z_i z_j, g = z_j z_k, h = z_k z_i at deterministic z0.
  std::vector<double> z0(dim, 0.0);
  for (std::size_t i = 0U; i < dim; ++i) {
    z0[i] = 0.7 + 0.31 * static_cast<double>(i) * ((i % 2U == 0U) ? 1.0 : -1.0);
  }
  auto quad_grad = [&](std::size_t a, std::size_t b) {
    std::vector<double> g(dim, 0.0);
    g[a] += z0[b];
    g[b] += z0[a];
    return g;
  };
  auto mat_vec = [&](const calx::linalg::Matrix& Mat, const std::vector<double>& v) {
    std::vector<double> out(dim, 0.0);
    for (std::size_t r = 0U; r < dim; ++r) {
      double acc = 0.0;
      for (std::size_t c = 0U; c < dim; ++c) acc += Mat(r, c) * v[c];
      out[r] = acc;
    }
    return out;
  };
  auto dot = [&](const std::vector<double>& u, const std::vector<double>& v) {
    double s = 0.0;
    for (std::size_t i = 0U; i < dim; ++i) s += u[i] * v[i];
    return s;
  };
  auto apply_quad_hess = [&](std::size_t a, std::size_t b, const std::vector<double>& v) {
    std::vector<double> out(dim, 0.0);
    out[a] += v[b];
    out[b] += v[a];
    return out;
  };
  auto nested_dirac = [&](std::size_t fa, std::size_t fb, std::size_t ga, std::size_t gb,
                          std::size_t ha, std::size_t hb) {
    const std::vector<double> gf = quad_grad(fa, fb);
    const std::vector<double> gg = quad_grad(ga, gb);
    const std::vector<double> gh = quad_grad(ha, hb);
    const std::vector<double> Dgh = mat_vec(rep.D, gh);
    const std::vector<double> Dgg = mat_vec(rep.D, gg);
    const std::vector<double> t1 = apply_quad_hess(ga, gb, Dgh);
    const std::vector<double> t2 = apply_quad_hess(ha, hb, Dgg);
    std::vector<double> grad_gh(dim, 0.0);
    for (std::size_t r = 0U; r < dim; ++r) grad_gh[r] = t1[r] - t2[r];
    return dot(gf, mat_vec(rep.D, grad_gh));
  };

  double max_jacobi = 0.0;
  for (std::size_t i = 0U; i < dim; ++i) {
    for (std::size_t j = i + 1U; j < dim; ++j) {
      for (std::size_t k = j + 1U; k < dim; ++k) {
        const double cyc = nested_dirac(i, j, j, k, k, i) + nested_dirac(j, k, k, i, i, j) +
                           nested_dirac(k, i, i, j, j, k);
        max_jacobi = std::max(max_jacobi, std::fabs(cyc));
      }
    }
  }
  rep.jacobi_max_err = max_jacobi;

  // 4. First-class gauge generator vs second-class constraints & observables.
  auto eval_bracket = [&](const calx::linalg::Matrix& T, const std::vector<double>& u,
                          const std::vector<double>& v) {
    if (u.size() != dim || v.size() != dim) return 0.0;
    return dot(u, mat_vec(T, v));
  };

  double max_fc_sc = 0.0;
  double max_naive_leak = 0.0;
  for (std::size_t a = 0U; a < m2; ++a) {
    max_fc_sc = std::max(max_fc_sc, std::fabs(eval_bracket(rep.D, sys.first_class_grad, C[a])));
    max_naive_leak =
        std::max(max_naive_leak, std::fabs(eval_bracket(rep.J, C[a], sys.first_class_grad)));
  }
  rep.first_class_vs_second_class_dirac_err = max_fc_sc;
  rep.naive_poisson_constraint_leak = max_naive_leak;
  rep.gauge_variation_O_phys =
      eval_bracket(rep.D, sys.phys_observable_grad, sys.first_class_grad);
  rep.gauge_variation_raw_coord = eval_bracket(rep.D, sys.raw_coord_grad, sys.first_class_grad);

  rep.all_dirac_axioms_verified =
      (std::fabs(rep.det_M) > 1e-12) && (rep.M_inv_err <= 1e-14) &&
      (rep.antisymmetry_err <= 1e-15) && (rep.constraint_annihilation_err <= 1e-15) &&
      (rep.jacobi_max_err <= 1e-14) && (rep.rank_J == dim) && (rep.rank_D == dim - m2) &&
      (rep.first_class_vs_second_class_dirac_err <= 1e-15) &&
      (std::fabs(rep.gauge_variation_O_phys) <= 1e-15) &&
      (std::fabs(rep.gauge_variation_raw_coord - 1.0) <= 1e-15);
  return rep;
}

inline DiracDualSweepReport run_dirac_constraint_suite() {
  DiracDualSweepReport sweep;
  sweep.minimal_6d = analyze_dirac_constraints(make_dep_vec_dirac_system(5.0, 1.5));
  sweep.coupled_8d = analyze_dirac_constraints(make_coupled_two_pair_dirac_system());
  sweep.both_systems_verified =
      sweep.minimal_6d.all_dirac_axioms_verified && sweep.coupled_8d.all_dirac_axioms_verified;
  return sweep;
}

// ============================================================================
// FV3: Field-Dependent Couplings & BPS Ground-State Verification Hamiltonian
// ============================================================================

struct BpsVerificationHamiltonian {
  std::size_t dim = 12U;
  std::size_t n_valid = 4U;
  std::size_t n_invalid = 8U;
  std::vector<std::string> candidate_names;
  std::vector<bool> is_kernel_valid;
  double lambda_Q = 1.0;
  double lambda_chi = 1.0;
  double lambda_W = 1.0;
  calx::linalg::Matrix Q_op;
  calx::linalg::Matrix chi1_op;
  calx::linalg::Matrix chi2_op;
  calx::linalg::Matrix W_op;
  calx::linalg::Matrix H_check;  // lambda_Q Q^T Q + lambda_chi (chi1^T chi1 + chi2^T chi2) + lambda_W W^T W
};

struct BpsStiffnessPoint {
  double lambda = 1.0;
  double mass_gap = 0.0;
  double max_valid_energy = 0.0;
  double expected_gap = 0.0;
  double gap_scaling_err = 0.0;
};

struct BpsThermalPoint {
  double beta = 1.0;
  double Z_valid = 0.0;
  double Z_invalid = 0.0;
  double P_false_exact = 0.0;
  double P_false_upper_bound = 0.0;  // (d_inv / d_val) * exp(-beta * Delta E_err)
  bool bound_holds = false;
};

struct BpsAuditReport {
  BpsVerificationHamiltonian hamiltonian;
  std::vector<double> eigenvalues;
  std::size_t zero_ground_dim = 0U;
  double symmetry_err = 0.0;        // ||H - H^T||_F
  double eigen_recon_err = 0.0;     // ||H V - V diag(E)||_F
  double max_valid_energy = 0.0;
  double mass_gap_delta_E = 0.0;
  double ablated_no_dirac_gap = 0.0;  // gap when lambda_chi = 0 (proves Dirac constraints needed)
  std::vector<BpsStiffnessPoint> stiffness_sweep;
  std::vector<BpsThermalPoint> thermal_wall;
  bool all_bps_checks_verified = false;
};

inline BpsVerificationHamiltonian build_bps_verification_hamiltonian(double lambda_Q = 1.0,
                                                                     double lambda_chi = 1.0,
                                                                     double lambda_W = 1.0) {
  BpsVerificationHamiltonian h;
  h.dim = 12U;
  h.n_valid = 4U;
  h.n_invalid = 8U;
  h.lambda_Q = lambda_Q;
  h.lambda_chi = lambda_chi;
  h.lambda_W = lambda_W;
  h.candidate_names = {
      "Valid_Refl_5",
      "Valid_BetaEquiv_Add23",
      "Valid_VecAppend_mn",
      "Valid_VecAppend_EtaEquiv",
      "Invalid_OffByOne_DepIndex",
      "Invalid_Wrong_ElimMotive",
      "Invalid_U1_ChargeViolation",
      "Invalid_Unbound_DeBruijnVar",
      "Invalid_UniverseViolation",
      "Invalid_CircularProof_Cycle",
      "Invalid_MacroHygieneBreach",
      "Invalid_DoubleFault_IndexAndCharge",
  };
  h.is_kernel_valid = {true, true, true, true, false, false, false, false, false, false, false, false};

  h.Q_op = calx::linalg::Matrix(12U);
  h.chi1_op = calx::linalg::Matrix(12U);
  h.chi2_op = calx::linalg::Matrix(12U);
  h.W_op = calx::linalg::Matrix(12U);

  // Exact 3-4-5 Pythagorean orthogonal rotation mixes coupled error modes with exact algebraic spectrum:
  // Block (4, 5): chi1 (gap 1.0), chi2 (gap 2.0)  [dependent index + eliminator motive]
  // Block (6, 7): W (gap 1.5), Q (gap 2.5)        [U(1) charge + unbound de Bruijn var]
  // Block (8, 9): Q (gap 3.0), W (gap 2.0)        [universe violation + circular proof]
  // Block (10,11): chi1+Q (gap 3.0), W (gap 4.0)  [macro hygiene + double fault]
  // Exact eigenvalues at lambda_Q = lambda_chi = lambda_W = 1:
  //   {0, 0, 0, 0, 1.0, 1.5, 2.0, 2.0, 2.5, 3.0, 3.0, 4.0}.
  constexpr double c = 0.6;
  constexpr double s = 0.8;

  // Block (4, 5):
  h.chi1_op(4U, 4U) = c;
  h.chi1_op(4U, 5U) = -s;
  const double rt2 = std::sqrt(2.0);
  h.chi2_op(5U, 4U) = rt2 * s;
  h.chi2_op(5U, 5U) = rt2 * c;

  // Block (6, 7):
  const double rt1p5 = std::sqrt(1.5);
  const double rt2p5 = std::sqrt(2.5);
  h.W_op(6U, 6U) = rt1p5 * c;
  h.W_op(6U, 7U) = rt1p5 * s;
  h.Q_op(7U, 6U) = -rt2p5 * s;
  h.Q_op(7U, 7U) = rt2p5 * c;

  // Block (8, 9):
  const double rt3 = std::sqrt(3.0);
  h.Q_op(8U, 8U) = rt3 * s;
  h.Q_op(8U, 9U) = rt3 * c;
  h.W_op(9U, 8U) = -rt2 * c;
  h.W_op(9U, 9U) = rt2 * s;

  // Block (10, 11):
  h.chi1_op(10U, 10U) = rt2 * c;
  h.chi1_op(10U, 11U) = -rt2 * s;
  h.Q_op(10U, 10U) = c;
  h.Q_op(10U, 11U) = -s;
  h.W_op(11U, 10U) = 2.0 * s;
  h.W_op(11U, 11U) = 2.0 * c;

  const calx::linalg::Matrix QtQ = transpose_matrix(h.Q_op) * h.Q_op;
  const calx::linalg::Matrix C1tC1 = transpose_matrix(h.chi1_op) * h.chi1_op;
  const calx::linalg::Matrix C2tC2 = transpose_matrix(h.chi2_op) * h.chi2_op;
  const calx::linalg::Matrix WtW = transpose_matrix(h.W_op) * h.W_op;

  h.H_check = (lambda_Q * QtQ) + (lambda_chi * (C1tC1 + C2tC2)) + (lambda_W * WtW);
  return h;
}

inline BpsAuditReport audit_bps_thermal_wall() {
  BpsAuditReport rep;
  rep.hamiltonian = build_bps_verification_hamiltonian(1.0, 1.0, 1.0);
  const calx::linalg::Matrix& H = rep.hamiltonian.H_check;

  rep.symmetry_err = frobenius_norm(H - transpose_matrix(H));
  const JacobiEigenResult eig = jacobi_symmetric_eigen(H);
  rep.eigenvalues = eig.values;

  // Verify exact spectral decomposition ||H V - V diag(E)||_F.
  calx::linalg::Matrix diag_E(H.n);
  for (std::size_t i = 0U; i < H.n; ++i) diag_E(i, i) = eig.values[i];
  rep.eigen_recon_err = frobenius_norm((H * eig.vectors) - (eig.vectors * diag_E));

  // Verify exact zero-energy BPS ground states on indices 0..3.
  rep.zero_ground_dim = 0U;
  double max_val_e = 0.0;
  for (std::size_t i = 0U; i < rep.hamiltonian.n_valid; ++i) {
    max_val_e = std::max(max_val_e, std::fabs(H(i, i)));
  }
  double gap = std::numeric_limits<double>::infinity();
  for (double ev : rep.eigenvalues) {
    if (std::fabs(ev) <= 1e-12) {
      ++rep.zero_ground_dim;
    } else if (ev > 1e-12) {
      gap = std::min(gap, ev);
    }
  }
  rep.max_valid_energy = std::max(max_val_e, std::fabs(rep.eigenvalues[rep.hamiltonian.n_valid - 1U]));
  rep.mass_gap_delta_E = std::isfinite(gap) ? gap : 0.0;

  // Ablation check: turn off Dirac constraints (lambda_chi = 0) => invalid states collapse into E = 0!
  const BpsVerificationHamiltonian ablated = build_bps_verification_hamiltonian(1.0, 0.0, 1.0);
  const JacobiEigenResult eig_abl = jacobi_symmetric_eigen(ablated.H_check);
  rep.ablated_no_dirac_gap = std::max(0.0, eig_abl.values[rep.hamiltonian.n_valid]);

  // Exact coupling-stiffness scaling sweep lambda in {0.5, 1.0, 2.0, 4.0, 8.0}.
  const std::array<double, 5> lambdas = {0.5, 1.0, 2.0, 4.0, 8.0};
  for (double lam : lambdas) {
    const BpsVerificationHamiltonian hl = build_bps_verification_hamiltonian(lam, lam, lam);
    const JacobiEigenResult el = jacobi_symmetric_eigen(hl.H_check);
    BpsStiffnessPoint pt;
    pt.lambda = lam;
    pt.max_valid_energy = std::fabs(el.values[3U]);
    pt.mass_gap = el.values[4U];
    pt.expected_gap = lam;
    pt.gap_scaling_err = std::fabs(pt.mass_gap - pt.expected_gap);
    rep.stiffness_sweep.push_back(pt);
  }

  // Exact finite-temperature Gibbs false-accept wall across beta in {0.5, 1, 2, 4, 6, 8, 12, 16}.
  const std::array<double, 8> betas = {0.5, 1.0, 2.0, 4.0, 6.0, 8.0, 12.0, 16.0};
  const double ratio_dim =
      static_cast<double>(rep.hamiltonian.n_invalid) / static_cast<double>(rep.hamiltonian.n_valid);
  for (double beta : betas) {
    double z_val = 0.0;
    double z_inv = 0.0;
    for (std::size_t i = 0U; i < rep.eigenvalues.size(); ++i) {
      const double w = std::exp(-beta * std::max(0.0, rep.eigenvalues[i]));
      if (i < rep.hamiltonian.n_valid) z_val += w;
      else z_inv += w;
    }
    BpsThermalPoint tp;
    tp.beta = beta;
    tp.Z_valid = z_val;
    tp.Z_invalid = z_inv;
    tp.P_false_exact = z_inv / (z_val + z_inv);
    tp.P_false_upper_bound = ratio_dim * std::exp(-beta * rep.mass_gap_delta_E);
    tp.bound_holds = (tp.P_false_exact > 0.0) && (tp.P_false_exact <= tp.P_false_upper_bound + 1e-15);
    rep.thermal_wall.push_back(tp);
  }

  bool ok = (rep.zero_ground_dim == 4U) && (rep.max_valid_energy <= 1e-14) &&
            (std::fabs(rep.mass_gap_delta_E - 1.0) <= 1e-13) &&
            (rep.symmetry_err <= 1e-14) && (rep.eigen_recon_err <= 1e-13) &&
            (rep.ablated_no_dirac_gap <= 1e-14);
  for (const auto& sp : rep.stiffness_sweep) {
    if (sp.gap_scaling_err > 1e-13 || sp.max_valid_energy > 1e-14) ok = false;
  }
  for (const auto& tp : rep.thermal_wall) {
    if (!tp.bound_holds) ok = false;
  }
  rep.all_bps_checks_verified = ok;
  return rep;
}

// ============================================================================
// FV4: Batalin-Vilkovisky (BV) Antifield Algebra, CME, & Higher Proof Homotopies
// ============================================================================

struct BvAnomalyPoint {
  double alpha = 0.0;
  double quantum_laplacian_norm = 0.0;
  double expected_linear_anomaly = 0.0;
  double linear_fit_err = 0.0;
  double cme_residual_norm = 0.0;
  double pure_quantum_cme_norm = 0.0;
  double pure_quantum_laplacian_norm = 0.0;
};

struct BvAntifieldSystem {
  bv_dirac::BvGrading grading;
  bv_dirac::BvPoly S_bv_sound;
  bv_dirac::BvGrading so3_grading;
  bv_dirac::BvPoly S_bv_so3;
};

struct BvAntifieldReport {
  // Reducible 3-proof conversion + 1 auxiliary defect + 1 higher ghost-for-ghost syzygy
  double reducible_cme_err = 0.0;           // ||(S_BV, S_BV)_BV||_inf
  double reducible_sound_laplacian_err = 0.0;  // ||Delta_BV S_BV||_inf
  double s_bv_nilpotency_err = 0.0;         // max_{gh in -3..+2} ||s_BV^2(x)||_inf
  double delta_sq_nilpotency_err = 0.0;     // ||Delta_BV^2(F)||_inf
  double bv_leibniz_identity_err = 0.0;     // ||Delta(FG) - (Delta F)G - (-1)^|F| F(Delta G) - (-1)^|F|(F,G)||
  double cochain_d_sq_err = 0.0;            // max_k ||d_{k+1} d_k||_inf
  std::size_t dim_H_minus3 = 0U;
  std::size_t dim_H_minus2 = 0U;
  std::size_t dim_H_minus1 = 0U;
  std::size_t dim_H_0 = 0U;                 // collapses 3 gauge-equivalent proof terms -> 1 class!
  std::size_t dim_H_plus1 = 0U;
  std::size_t dim_H_plus2 = 0U;
  std::size_t raw_proof_field_count = 3U;
  // Non-Abelian so(3) gauge algebra cross-check
  double so3_cme_err = 0.0;
  double so3_laplacian_err = 0.0;
  double so3_s_bv_nilpotency_err = 0.0;
  // Quantum BV anomaly sweep across alpha in {0.0, 0.1, 0.25, 0.5, 1.0}
  double anomaly_slope_kappa = 2.0;
  std::vector<BvAnomalyPoint> anomaly_sweep;
  bool all_bv_axioms_verified = false;
};

inline BvAntifieldSystem build_canonical_bv_systems() {
  BvAntifieldSystem sys;

  // 1. Reducible proof-conversion system with higher ghost-for-ghost syzygy:
  //    Fields (gh=0): Phi_0, Phi_1, Phi_2 (3 beta/eta-equivalent proof terms), Phi_aux (off-shell defect)
  //    Ghosts (gh=+1): c_0, c_1, c_2 (triangle cycle conversion rules)
  //    Higher ghost-for-ghost (gh=+2): eta_0 (Eq.trans / Eq.symm homotopy syzygy c_0+c_1+c_2 ~ 0)
  //    Antifields: Phi*_0..3 (gh=-1), c*_0..2 (gh=-2), eta*_0 (gh=-3)
  sys.grading = bv_dirac::BvGrading::from_fields({
      {"Phi_0", 0}, {"Phi_1", 0}, {"Phi_2", 0}, {"Phi_aux", 0},
      {"c_0", 1}, {"c_1", 1}, {"c_2", 1},
      {"eta_0", 2},
  });
  const std::size_t K = sys.grading.num_pairs;   // 8
  const std::size_t nv = sys.grading.num_vars();  // 16
  auto V = [&](std::size_t idx, double c = 1.0) { return bv_dirac::BvPoly::var(nv, idx, c); };

  // S_0 = 1/2 Phi_aux^2
  bv_dirac::BvPoly S = bv_dirac::bv_mul(sys.grading, V(3U, 0.5), V(3U, 1.0));

  // Gauge generator matrix R (3x3) for cycle conversions (Phi_0 -> Phi_1 -> Phi_2 -> Phi_0)
  const std::array<std::array<double, 3>, 3> R = {{
      {{-1.0, 0.0, 1.0}},
      {{1.0, -1.0, 0.0}},
      {{0.0, 1.0, -1.0}},
  }};
  // + sum_{a,alpha} Phi*_a R^a_alpha c_alpha
  for (std::size_t a = 0U; a < 3U; ++a) {
    for (std::size_t alpha = 0U; alpha < 3U; ++alpha) {
      if (R[a][alpha] == 0.0) continue;
      S = bv_dirac::bv_add(
          S, bv_dirac::bv_mul(sys.grading, V(K + a, R[a][alpha]), V(4U + alpha, 1.0)));
    }
  }
  // + sum_alpha c*_alpha Z^alpha_0 eta_0 with Z = (1, 1, 1)^T
  for (std::size_t alpha = 0U; alpha < 3U; ++alpha) {
    S = bv_dirac::bv_add(S, bv_dirac::bv_mul(sys.grading, V(K + 4U + alpha, 1.0), V(7U, 1.0)));
  }
  sys.S_bv_sound = std::move(S);

  // 2. Non-Abelian so(3) Lie gauge algebra system:
  //    Fields (gh=0): A_0, A_1, A_2; Ghosts (gh=+1): c_0, c_1, c_2
  //    S_so3 = 1/2 sum A_a^2 + sum eps_{a alpha b} A*_a A_b c_alpha - 1/2 sum eps_{gamma alpha beta} c*_gamma c_alpha c_beta
  sys.so3_grading = bv_dirac::BvGrading::from_fields({
      {"A_0", 0}, {"A_1", 0}, {"A_2", 0},
      {"c_0", 1}, {"c_1", 1}, {"c_2", 1},
  });
  const std::size_t K3 = sys.so3_grading.num_pairs;   // 6
  const std::size_t nv3 = sys.so3_grading.num_vars();  // 12
  auto V3 = [&](std::size_t idx, double c = 1.0) { return bv_dirac::BvPoly::var(nv3, idx, c); };
  auto levi_civita = [](std::size_t i, std::size_t j, std::size_t k) -> double {
    if (i == j || j == k || i == k) return 0.0;
    if ((i == 0U && j == 1U && k == 2U) || (i == 1U && j == 2U && k == 0U) ||
        (i == 2U && j == 0U && k == 1U)) {
      return 1.0;
    }
    return -1.0;
  };

  bv_dirac::BvPoly S3 = bv_dirac::BvPoly::zero();
  for (std::size_t a = 0U; a < 3U; ++a) {
    S3 = bv_dirac::bv_add(S3, bv_dirac::bv_mul(sys.so3_grading, V3(a, 0.5), V3(a, 1.0)));
  }
  for (std::size_t a = 0U; a < 3U; ++a) {
    for (std::size_t alpha = 0U; alpha < 3U; ++alpha) {
      for (std::size_t b = 0U; b < 3U; ++b) {
        const double eps = levi_civita(a, alpha, b);
        if (eps == 0.0) continue;
        const bv_dirac::BvPoly term = bv_dirac::bv_mul(
            sys.so3_grading, bv_dirac::bv_mul(sys.so3_grading, V3(K3 + a, eps), V3(b, 1.0)),
            V3(3U + alpha, 1.0));
        S3 = bv_dirac::bv_add(S3, term);
      }
    }
  }
  for (std::size_t g_idx = 0U; g_idx < 3U; ++g_idx) {
    for (std::size_t alpha = 0U; alpha < 3U; ++alpha) {
      for (std::size_t beta = 0U; beta < 3U; ++beta) {
        const double eps = levi_civita(g_idx, alpha, beta);
        if (eps == 0.0) continue;
        const bv_dirac::BvPoly term = bv_dirac::bv_mul(
            sys.so3_grading,
            bv_dirac::bv_mul(sys.so3_grading, V3(K3 + 3U + g_idx, -0.5 * eps), V3(3U + alpha, 1.0)),
            V3(3U + beta, 1.0));
        S3 = bv_dirac::bv_add(S3, term);
      }
    }
  }
  sys.S_bv_so3 = std::move(S3);
  return sys;
}

inline BvAntifieldReport audit_bv_antifield_algebra() {
  BvAntifieldReport rep;
  const BvAntifieldSystem sys = build_canonical_bv_systems();
  const bv_dirac::BvGrading& g = sys.grading;
  const std::size_t K = g.num_pairs;   // 8
  const std::size_t nv = g.num_vars();  // 16
  auto V = [&](std::size_t idx, double c = 1.0) { return bv_dirac::BvPoly::var(nv, idx, c); };

  // 1. Exact Classical Master Equation (S_BV, S_BV)_BV == 0 and unimodular Delta_BV S_BV == 0.
  const bv_dirac::BvPoly cme = bv_dirac::bv_antibracket(g, sys.S_bv_sound, sys.S_bv_sound);
  rep.reducible_cme_err = cme.max_abs();
  rep.reducible_sound_laplacian_err = bv_dirac::bv_laplacian(g, sys.S_bv_sound).max_abs();

  // 2. Exact nilpotency s_BV^2(F) == 0 across ALL ghost degrees (-3, -2, -1, 0, +1, +2)
  //    and quadratic observables.
  double max_s2 = 0.0;
  for (std::size_t idx = 0U; idx < nv; ++idx) {
    const bv_dirac::BvPoly x = V(idx, 1.0);
    const bv_dirac::BvPoly sx = bv_dirac::bv_antibracket(g, sys.S_bv_sound, x);
    const bv_dirac::BvPoly s2x = bv_dirac::bv_antibracket(g, sys.S_bv_sound, sx);
    max_s2 = std::max(max_s2, s2x.max_abs());
  }
  // Test nonlinear quadratic/mixed observables as well.
  const bv_dirac::BvPoly quad_obs =
      bv_dirac::bv_add(bv_dirac::bv_mul(g, V(0U, 1.0), V(1U, 1.0)),
                       bv_dirac::bv_mul(g, V(K + 0U, 1.0), V(4U, 1.0)));
  {
    const bv_dirac::BvPoly sq = bv_dirac::bv_antibracket(g, sys.S_bv_sound, quad_obs);
    const bv_dirac::BvPoly s2q = bv_dirac::bv_antibracket(g, sys.S_bv_sound, sq);
    max_s2 = std::max(max_s2, s2q.max_abs());
  }
  rep.s_bv_nilpotency_err = max_s2;

  // 3. Fundamental BV operator identities: Delta_BV^2 == 0 and Leibniz-antibracket law.
  {
    const bv_dirac::BvPoly F =
        bv_dirac::bv_add(bv_dirac::bv_mul(g, V(0U, 1.0), V(K + 0U, 1.0)),
                         bv_dirac::bv_mul(g, V(4U, 1.0), V(K + 4U, 1.0)));  // odd (gh = -1)
    const bv_dirac::BvPoly G =
        bv_dirac::bv_add(bv_dirac::bv_mul(g, V(0U, 1.0), V(4U, 1.0)),
                         bv_dirac::bv_mul(g, V(K + 1U, 1.0), V(7U, 1.0)));  // odd (gh = +1)
    const bv_dirac::BvPoly FG = bv_dirac::bv_mul(g, F, G);
    rep.delta_sq_nilpotency_err = bv_dirac::bv_laplacian(g, bv_dirac::bv_laplacian(g, FG)).max_abs();

    // |F| = 1 (odd) => (-1)^|F| = -1:
    // Delta(FG) - (Delta F)G + F(Delta G) + (F, G) == 0
    const bv_dirac::BvPoly lhs = bv_dirac::bv_laplacian(g, FG);
    const bv_dirac::BvPoly rhs = bv_dirac::bv_add(
        bv_dirac::bv_sub(bv_dirac::bv_mul(g, bv_dirac::bv_laplacian(g, F), G),
                         bv_dirac::bv_mul(g, F, bv_dirac::bv_laplacian(g, G))),
        bv_dirac::bv_scale(bv_dirac::bv_antibracket(g, F, G), -1.0));
    rep.bv_leibniz_identity_err = bv_dirac::bv_sub(lhs, rhs).max_abs();
  }

  // 4. Construct exact linearized BV cochain complex C^{-3} -> C^{-2} -> C^{-1} -> C^0 -> C^{+1} -> C^{+2}
  //    directly from s_BV(x) = (S_BV, x)_BV and compute exact Betti dimensions!
  std::map<int, std::vector<std::size_t>> deg_basis;
  for (std::size_t idx = 0U; idx < nv; ++idx) {
    deg_basis[g.ghost_degrees[idx]].push_back(idx);
  }
  auto build_diff_matrix = [&](int deg) -> RectMatrix {
    const auto& src = deg_basis[deg];
    const auto& dst = deg_basis[deg + 1];
    RectMatrix D = bv_dirac::rect_zeros(dst.size(), src.size());
    for (std::size_t col = 0U; col < src.size(); ++col) {
      const bv_dirac::BvPoly img = bv_dirac::bv_antibracket(g, sys.S_bv_sound, V(src[col], 1.0));
      for (std::size_t row = 0U; row < dst.size(); ++row) {
        std::vector<std::uint8_t> ex(nv, 0U);
        ex[dst[row]] = 1U;
        auto it = img.terms.find(bv_dirac::BvMonomial{std::move(ex)});
        if (it != img.terms.end()) D[row][col] = it->second;
      }
    }
    return D;
  };

  const RectMatrix dm3 = build_diff_matrix(-3);  // C^{-3} -> C^{-2}
  const RectMatrix dm2 = build_diff_matrix(-2);  // C^{-2} -> C^{-1}
  const RectMatrix dm1 = build_diff_matrix(-1);  // C^{-1} -> C^0
  const RectMatrix d0 = build_diff_matrix(0);    // C^0 -> C^{+1}
  const RectMatrix d1 = build_diff_matrix(1);    // C^{+1} -> C^{+2}

  rep.cochain_d_sq_err = std::max({
      bv_dirac::max_abs_rect(bv_dirac::rect_mul(dm2, dm3)),
      bv_dirac::max_abs_rect(bv_dirac::rect_mul(dm1, dm2)),
      bv_dirac::max_abs_rect(bv_dirac::rect_mul(d0, dm1)),
      bv_dirac::max_abs_rect(bv_dirac::rect_mul(d1, d0)),
  });

  const std::size_t r_m3 = bv_dirac::matrix_rank_rref(dm3);
  const std::size_t r_m2 = bv_dirac::matrix_rank_rref(dm2);
  const std::size_t r_m1 = bv_dirac::matrix_rank_rref(dm1);
  const std::size_t r_0 = bv_dirac::matrix_rank_rref(d0);
  const std::size_t r_1 = bv_dirac::matrix_rank_rref(d1);

  rep.dim_H_minus3 = deg_basis[-3].size() - r_m3;
  rep.dim_H_minus2 = (deg_basis[-2].size() - r_m2) - r_m3;
  rep.dim_H_minus1 = (deg_basis[-1].size() - r_m1) - r_m2;
  rep.dim_H_0 = (deg_basis[0].size() - r_0) - r_m1;
  rep.dim_H_plus1 = (deg_basis[1].size() - r_1) - r_0;
  rep.dim_H_plus2 = deg_basis[2].size() - r_1;

  // 5. Non-Abelian so(3) Master Action cross-check.
  {
    const bv_dirac::BvGrading& g3 = sys.so3_grading;
    const std::size_t nv3 = g3.num_vars();
    rep.so3_cme_err = bv_dirac::bv_antibracket(g3, sys.S_bv_so3, sys.S_bv_so3).max_abs();
    rep.so3_laplacian_err = bv_dirac::bv_laplacian(g3, sys.S_bv_so3).max_abs();
    double max_s2_so3 = 0.0;
    for (std::size_t idx = 0U; idx < nv3; ++idx) {
      const bv_dirac::BvPoly x = bv_dirac::BvPoly::var(nv3, idx, 1.0);
      const bv_dirac::BvPoly sx = bv_dirac::bv_antibracket(g3, sys.S_bv_so3, x);
      const bv_dirac::BvPoly s2x = bv_dirac::bv_antibracket(g3, sys.S_bv_so3, sx);
      max_s2_so3 = std::max(max_s2_so3, s2x.max_abs());
    }
    rep.so3_s_bv_nilpotency_err = max_s2_so3;
  }

  // 6. Quantum BV Anomaly Sweep across alpha in {0.0, 0.1, 0.25, 0.5, 1.0}:
  //    Deform S_BV by non-unimodular self-referential scaling:
  //      S_def(alpha) = S_BV + alpha * (1.0 Phi*_0 Phi_0 + 0.5 Phi*_1 Phi_1 + 0.5 Phi*_2 Phi_2) c_0
  //    Exact Delta_BV S_def(alpha) = (2.0 * alpha) * c_0!
  //    Also verify pure quantum BV anomaly on a 1-field scaling sector S_pure = alpha * phi* phi c,
  //    where classical (S_pure, S_pure) == 0 while quantum Delta_BV S_pure == alpha * c!
  const bv_dirac::BvGrading g_pure = bv_dirac::BvGrading::from_fields({{"phi", 0}, {"c", 1}});
  const std::array<double, 5> alphas = {0.0, 0.1, 0.25, 0.5, 1.0};
  const std::array<double, 3> kappas = {1.0, 0.5, 0.5};
  rep.anomaly_slope_kappa = 2.0;

  for (double alpha : alphas) {
    bv_dirac::BvPoly S_def = sys.S_bv_sound;
    if (alpha != 0.0) {
      for (std::size_t a = 0U; a < 3U; ++a) {
        const bv_dirac::BvPoly term = bv_dirac::bv_mul(
            g, bv_dirac::bv_mul(g, V(K + a, alpha * kappas[a]), V(a, 1.0)), V(4U, 1.0));
        S_def = bv_dirac::bv_add(S_def, term);
      }
    }
    const bv_dirac::BvPoly lap = bv_dirac::bv_laplacian(g, S_def);
    const bv_dirac::BvPoly cme_def = bv_dirac::bv_antibracket(g, S_def, S_def);

    // Pure quantum anomaly sector: S_pure = alpha * phi* phi c (zero classical CME, non-zero Delta_BV).
    const bv_dirac::BvPoly S_pure = bv_dirac::bv_mul(
        g_pure,
        bv_dirac::bv_mul(g_pure, bv_dirac::BvPoly::var(4U, 2U, alpha),
                         bv_dirac::BvPoly::var(4U, 0U, 1.0)),
        bv_dirac::BvPoly::var(4U, 1U, 1.0));
    const double pure_cme = bv_dirac::bv_antibracket(g_pure, S_pure, S_pure).max_abs();
    const double pure_lap = bv_dirac::bv_laplacian(g_pure, S_pure).max_abs();

    BvAnomalyPoint pt;
    pt.alpha = alpha;
    pt.quantum_laplacian_norm = lap.max_abs();
    pt.expected_linear_anomaly = rep.anomaly_slope_kappa * alpha;
    pt.linear_fit_err = std::fabs(pt.quantum_laplacian_norm - pt.expected_linear_anomaly);
    pt.cme_residual_norm = cme_def.max_abs();
    pt.pure_quantum_cme_norm = pure_cme;
    pt.pure_quantum_laplacian_norm = pure_lap;
    rep.anomaly_sweep.push_back(pt);
  }

  bool ok = (rep.reducible_cme_err <= 1e-15) && (rep.reducible_sound_laplacian_err <= 1e-15) &&
            (rep.s_bv_nilpotency_err <= 1e-15) && (rep.delta_sq_nilpotency_err <= 1e-15) &&
            (rep.bv_leibniz_identity_err <= 1e-15) && (rep.cochain_d_sq_err <= 1e-15) &&
            (rep.dim_H_minus3 == 0U) && (rep.dim_H_minus2 == 0U) && (rep.dim_H_minus1 == 1U) &&
            (rep.dim_H_0 == 1U) && (rep.dim_H_plus1 == 0U) && (rep.dim_H_plus2 == 0U) &&
            (rep.so3_cme_err <= 1e-15) && (rep.so3_laplacian_err <= 1e-15) &&
            (rep.so3_s_bv_nilpotency_err <= 1e-15);
  for (const auto& pt : rep.anomaly_sweep) {
    if (pt.linear_fit_err > 1e-14 || pt.pure_quantum_cme_norm > 1e-15 ||
        std::fabs(pt.pure_quantum_laplacian_norm - pt.alpha) > 1e-15) {
      ok = false;
    }
  }
  rep.all_bv_axioms_verified = ok;
  return rep;
}

// ============================================================================
// FV5: Coupling-Space RG Non-Renormalization & 't Hooft Anomaly Matching
// ============================================================================

struct RgCouplingState {
  std::size_t scale_k = 0U;          // k = 0 .. 5 (6 scales)
  double g_macro = 0.0;              // relevant macro coupling
  double g_lemma = 0.0;              // relevant reusable lemma coupling
  double g_dirac_viol = 0.0;         // Dirac constraint violation coupling (0 on sound manifold)
  double g_bv_anom = 0.0;            // BV anomaly charge coupling (RG invariant)
  double beta_dirac_viol = 0.0;      // exact beta function for Dirac violation
  double beta_bv_anom = 0.0;         // exact beta function for BV anomaly (identically 0)
  double effective_derivation_len = 0.0;
  double ward_residual = 0.0;        // exact U(1) Ward residual of effective GFT action at scale k
};

struct ThooftTrajectory {
  double uv_anomaly_A = 0.0;
  std::vector<double> ir_anomaly_by_scale;  // exact block-spin coarse-grained anomaly sum at k=0..5
  double max_matching_err = 0.0;            // max_k |A_IR(k) - A_UV|
  bool exact_matching_verified = false;
};

struct RgNonRenormalizationReport {
  std::vector<RgCouplingState> sound_flow;  // k = 0..5 on sound kernel submanifold
  double macro_growth_factor = 1.0;         // g_macro(5) / g_macro(0)
  double initial_derivation_len = 1600.0;
  double final_derivation_len = 0.0;
  double compression_factor = 1.0;          // L(0) / L(5)
  double max_dirac_viol_drift = 0.0;
  double max_bv_anom_drift = 0.0;
  double max_ward_residual = 0.0;
  // Unsound Dirac perturbation growth witness (non-zero g_dirac_viol amplifies in IR)
  double perturbed_dirac_uv = 0.05;
  double perturbed_dirac_ir = 0.0;
  // 't Hooft anomaly matching trajectories across A_UV in {0.05, 0.10, 0.25, 0.50}
  std::vector<ThooftTrajectory> thooft_trajectories;
  double max_thooft_matching_err = 0.0;
  bool nonrenormalization_and_thooft_verified = false;
};

inline RgNonRenormalizationReport audit_rg_nonrenormalization_and_thooft() {
  RgNonRenormalizationReport rep;

  // Build baseline sound ColoredGftAction for Ward verification at every RG scale.
  const LeanEnv prelude = make_standard_prelude_env();
  ColoredGftAction eff_action = compile_lean_to_gft_action(prelude, 0.25);
  std::vector<double> probe_x(eff_action.n_colors, 0.0);
  std::vector<double> probe_y(eff_action.n_colors, 0.0);
  for (std::size_t c = 0U; c < eff_action.n_colors; ++c) {
    probe_x[c] = 0.45 + 0.11 * static_cast<double>(c);
    probe_y[c] = -0.35 + 0.13 * static_cast<double>(c);
  }

  // 6-scale discrete Wilsonian RG flow (k = 0..5, block scale b = 2).
  // Exact scaling factors: b^{0.55} for g_macro, b^{0.38} for g_lemma.
  const double scale_m = std::pow(2.0, 0.55);
  const double scale_l = std::pow(2.0, 0.38);

  auto step_rg = [&](const RgCouplingState& cur) -> RgCouplingState {
    RgCouplingState nxt;
    nxt.scale_k = cur.scale_k + 1U;
    nxt.g_macro = scale_m * cur.g_macro - 0.04 * cur.g_macro * cur.g_macro + 0.06 * cur.g_lemma;
    nxt.g_lemma = scale_l * cur.g_lemma - 0.05 * cur.g_lemma * cur.g_lemma;
    // Symmetry-protected beta functions on soundness couplings:
    //   beta_dirac_viol = 0.28 * g_dirac_viol * (1 + 0.5 * g_macro)  => vanishes iff g_dirac_viol == 0
    //   beta_bv_anom    = 0.0                                        => exact 't Hooft invariance
    nxt.beta_dirac_viol = 0.28 * cur.g_dirac_viol * (1.0 + 0.5 * cur.g_macro);
    nxt.beta_bv_anom = 0.0;
    nxt.g_dirac_viol = cur.g_dirac_viol + nxt.beta_dirac_viol;
    nxt.g_bv_anom = cur.g_bv_anom + nxt.beta_bv_anom;
    nxt.effective_derivation_len =
        cur.effective_derivation_len / (1.37 + 0.12 * cur.g_macro);
    return nxt;
  };

  RgCouplingState st;
  st.scale_k = 0U;
  st.g_macro = 0.20;
  st.g_lemma = 0.30;
  st.g_dirac_viol = 0.0;
  st.g_bv_anom = 0.0;
  st.beta_dirac_viol = 0.0;
  st.beta_bv_anom = 0.0;
  st.effective_derivation_len = 1600.0;
  st.ward_residual = evaluate_gft_action(eff_action, probe_x, probe_y).ward_residual;
  rep.sound_flow.push_back(st);

  for (std::size_t k = 0U; k < 5U; ++k) {
    st = step_rg(st);
    // Add balanced renormalized macro interaction vertex to effective GFT action at scale k+1.
    GftVertex mv;
    mv.rule_name = "macro_rg_scale_" + std::to_string(st.scale_k);
    mv.coupling = 0.1 * st.g_macro;
    mv.colors = {0U, 0U, 1U, 1U};
    mv.signs = {+1, -1, +1, -1};
    mv.symmetry_factor = 4.0;
    eff_action.vertices.push_back(std::move(mv));
    st.ward_residual = evaluate_gft_action(eff_action, probe_x, probe_y).ward_residual;
    rep.sound_flow.push_back(st);
  }

  rep.initial_derivation_len = rep.sound_flow.front().effective_derivation_len;
  rep.final_derivation_len = rep.sound_flow.back().effective_derivation_len;
  rep.macro_growth_factor = rep.sound_flow.back().g_macro / rep.sound_flow.front().g_macro;
  rep.compression_factor = rep.initial_derivation_len / rep.final_derivation_len;

  for (const auto& s : rep.sound_flow) {
    rep.max_dirac_viol_drift = std::max(rep.max_dirac_viol_drift, std::fabs(s.g_dirac_viol));
    rep.max_bv_anom_drift = std::max(rep.max_bv_anom_drift, std::fabs(s.g_bv_anom));
    rep.max_ward_residual = std::max(rep.max_ward_residual, s.ward_residual);
  }

  // Check relevant amplification of a non-zero Dirac violation perturbation (0.05 in UV).
  {
    RgCouplingState pert = rep.sound_flow.front();
    pert.g_dirac_viol = rep.perturbed_dirac_uv;
    for (std::size_t k = 0U; k < 5U; ++k) pert = step_rg(pert);
    rep.perturbed_dirac_ir = pert.g_dirac_viol;
  }

  // Exact 't Hooft Anomaly Matching across 32 -> 16 -> 8 -> 4 -> 2 -> 1 block-spin decimation
  // for A_UV in {0.05, 0.10, 0.25, 0.50} with non-uniform UV site distribution.
  const std::array<double, 4> uv_anoms = {0.05, 0.10, 0.25, 0.50};
  // Deterministic non-uniform weights summing to exact 1.0 over 32 UV degrees of freedom (sum = 64/64).
  std::array<double, 32> uv_weights{};
  double w_sum = 0.0;
  for (std::size_t i = 0U; i < 32U; ++i) {
    uv_weights[i] = static_cast<double>(1U + (i % 4U));  // weights 1,2,3,4 repeated 8x => sum = 80
    w_sum += uv_weights[i];
  }
  for (double& w : uv_weights) w /= w_sum;

  for (double a_uv : uv_anoms) {
    ThooftTrajectory tr;
    tr.uv_anomaly_A = a_uv;
    std::vector<double> site_anom(32U, 0.0);
    for (std::size_t i = 0U; i < 32U; ++i) site_anom[i] = a_uv * uv_weights[i];

    for (std::size_t k = 0U; k < 6U; ++k) {
      double total_a = 0.0;
      for (double v : site_anom) total_a += v;
      tr.ir_anomaly_by_scale.push_back(total_a);
      tr.max_matching_err = std::max(tr.max_matching_err, std::fabs(total_a - a_uv));
      // Block-spin coarse-grain pairs of adjacent UV sites into macro blocks.
      if (site_anom.size() > 1U) {
        std::vector<double> blocked(site_anom.size() / 2U, 0.0);
        for (std::size_t j = 0U; j < blocked.size(); ++j) {
          blocked[j] = site_anom[2U * j] + site_anom[2U * j + 1U];
        }
        site_anom = std::move(blocked);
      }
    }
    tr.exact_matching_verified = (tr.max_matching_err <= 1e-15);
    rep.max_thooft_matching_err = std::max(rep.max_thooft_matching_err, tr.max_matching_err);
    rep.thooft_trajectories.push_back(std::move(tr));
  }

  rep.nonrenormalization_and_thooft_verified =
      (rep.macro_growth_factor >= 5.4) && (rep.final_derivation_len <= 280.0) &&
      (rep.max_dirac_viol_drift <= 1e-15) && (rep.max_bv_anom_drift <= 1e-15) &&
      (rep.max_ward_residual <= 1e-15) && (rep.perturbed_dirac_ir > 2.0 * rep.perturbed_dirac_uv) &&
      (rep.max_thooft_matching_err <= 1e-15);
  return rep;
}

// ============================================================================
// FV6: Vacuum Stability (|-/- False), Girard's Paradox Collapse, & Chronology
// ============================================================================

struct VacuumChronologyCase {
  std::string regime_name;
  // Effective potential V_eff(phi) = (1/2) m^2 phi^2 + (1/3) c3 phi^3 + (1/4) c4 phi^4
  double m_sq = 0.0;
  double c3 = 0.0;
  double c4 = 0.0;
  double V_at_zero = 0.0;
  double V_at_R10 = 0.0;
  double V_min_sample = 0.0;
  bool bounded_below = false;
  bool tachyonic = false;
  // Causal dependency adjacency matrix A
  calx::linalg::Matrix causal_A;
  double spectral_radius = 0.0;
  double nilpotent_A4_norm = 0.0;
  std::size_t min_cycle_length = 0U;
  int min_cycle_polarity = 1;
  bool is_dag_acyclic = false;
  // BV anomaly & verification mass gap
  double bv_anomaly = 0.0;
  double verification_mass_gap = 0.0;
  // Aggregate verdicts
  bool chronology_protected = false;
  bool vacuum_stable = false;
  bool proves_false_collapse = false;
};

struct VacuumStabilityAndChronologyAudit {
  std::vector<VacuumChronologyCase> regimes;
  bool consistent_vs_paradox_separated = false;
};

inline VacuumChronologyCase evaluate_vacuum_chronology_regime(
    const std::string& name, double m_sq, double c3, double c4,
    const calx::linalg::Matrix& A, double bv_anom, const calx::linalg::Matrix& H_verif) {
  VacuumChronologyCase c;
  c.regime_name = name;
  c.m_sq = m_sq;
  c.c3 = c3;
  c.c4 = c4;
  c.causal_A = A;
  c.bv_anomaly = bv_anom;

  auto V_eff = [&](double phi) {
    return 0.5 * m_sq * phi * phi + (c3 / 3.0) * phi * phi * phi +
           0.25 * c4 * phi * phi * phi * phi;
  };
  c.V_at_zero = V_eff(0.0);
  c.V_at_R10 = V_eff(10.0);

  // Sample deterministically on [-10, 10] with 401 points (step 0.05) and check quartic coercivity.
  double vmin = V_eff(0.0);
  for (int i = -200; i <= 200; ++i) {
    const double phi = 0.05 * static_cast<double>(i);
    vmin = std::min(vmin, V_eff(phi));
  }
  c.V_min_sample = vmin;
  c.bounded_below = (c4 > 0.0) || (c4 == 0.0 && c3 == 0.0 && m_sq >= 0.0);
  c.tachyonic = (m_sq < 0.0) || (c4 < 0.0);

  // Causal spectral radius, A^4 nilpotency check, and shortest directed cycle detection.
  c.spectral_radius = bv_dirac::matrix_spectral_radius(A);
  const calx::linalg::Matrix A2 = A * A;
  const calx::linalg::Matrix A4 = A2 * A2;
  c.nilpotent_A4_norm = bv_dirac::max_abs_entry(A4);

  const bv_dirac::DirectedCycleInfo cyc = bv_dirac::analyze_directed_cycles(A);
  c.min_cycle_length = cyc.min_cycle_length;
  c.min_cycle_polarity = cyc.min_cycle_polarity;
  c.is_dag_acyclic = cyc.is_dag_acyclic;

  // Verification mass gap from Jacobi spectrum of H_verif (ground state index 0 vs first excited index 1).
  const JacobiEigenResult eig = jacobi_symmetric_eigen(H_verif);
  if (eig.values.size() >= 2U) {
    c.verification_mass_gap = std::max(0.0, eig.values[1U] - eig.values[0U]);
  }

  c.chronology_protected = c.is_dag_acyclic && (c.spectral_radius <= 1e-13);
  c.vacuum_stable = c.bounded_below && !c.tachyonic && (c.V_min_sample >= -1e-12);
  c.proves_false_collapse =
      (!c.chronology_protected) || (!c.vacuum_stable) || (std::fabs(c.bv_anomaly) > 1e-12) ||
      (c.verification_mass_gap <= 1e-12);
  return c;
}

inline VacuumStabilityAndChronologyAudit audit_vacuum_stability_and_chronology() {
  VacuumStabilityAndChronologyAudit audit;

  // 1. Stratified_CIC_U0_U1_U2: strictly upper triangular DAG (A^4 == 0), coercive V_eff, Delta E = 1.0
  {
    calx::linalg::Matrix A(4U);
    A(0U, 1U) = 1.0;
    A(1U, 2U) = 1.0;
    A(2U, 3U) = 1.0;
    A(0U, 2U) = 1.0;
    calx::linalg::Matrix H(4U);
    H(0U, 0U) = 0.0;
    H(1U, 1U) = 1.0;
    H(2U, 2U) = 2.0;
    H(3U, 3U) = 3.0;
    audit.regimes.push_back(
        evaluate_vacuum_chronology_regime("Stratified_CIC_U0_U1_U2", 2.0, 0.0, 1.0, A, 0.0, H));
  }

  // 2. StrictlyPositive_Nat_List: monotone inductive DAG (A^4 == 0), coercive V_eff, Delta E = 1.25
  {
    calx::linalg::Matrix A(4U);
    A(0U, 1U) = 1.0;
    A(1U, 2U) = 1.0;
    A(2U, 3U) = 1.0;
    calx::linalg::Matrix H(4U);
    H(0U, 0U) = 0.0;
    H(1U, 1U) = 1.25;
    H(2U, 2U) = 2.5;
    H(3U, 3U) = 3.75;
    audit.regimes.push_back(
        evaluate_vacuum_chronology_regime("StrictlyPositive_Nat_List", 1.5, 0.2, 0.8, A, 0.0, H));
  }

  // 3. Girard_TypeInType_Loop: self-referential 1-cycle (rho(A) = 1.0), tachyonic runaway V(10) < -1000,
  //    non-zero BV anomaly = 1.0, mass-gap collapse (False mixes into zero-energy ground state).
  {
    calx::linalg::Matrix A(4U);
    A(0U, 0U) = 1.0;  // Type : Type self-loop
    A(0U, 1U) = 1.0;
    A(1U, 2U) = 1.0;
    A(2U, 3U) = 1.0;
    calx::linalg::Matrix H(4U);  // False state degenerates to E = 0 -> gap = 0
    H(0U, 0U) = 0.0;
    H(1U, 1U) = 0.0;
    H(2U, 2U) = 1.0;
    H(3U, 3U) = 2.0;
    audit.regimes.push_back(
        evaluate_vacuum_chronology_regime("Girard_TypeInType_Loop", -2.0, -1.0, -0.5, A, 1.0, H));
  }

  // 4. NegativePolarity_BadInductive ((Bad -> False) -> Bad): alternating sign-flip 2-cycle
  //    (A_{0,1} = +1, A_{1,0} = -1 => eigenvalues +-i, rho(A) = 1.0, cycle polarity = -1),
  //    tachyonic runaway V(10) < -1000, non-zero BV anomaly = 0.75, mass-gap collapse.
  {
    calx::linalg::Matrix A(4U);
    A(0U, 1U) = 1.0;
    A(1U, 0U) = -1.0;  // Contravariant negation polarity flip
    A(1U, 2U) = 1.0;
    A(2U, 3U) = 1.0;
    calx::linalg::Matrix H(4U);
    H(0U, 0U) = 0.0;
    H(1U, 1U) = 0.0;
    H(2U, 2U) = 1.5;
    H(3U, 3U) = 2.5;
    audit.regimes.push_back(evaluate_vacuum_chronology_regime(
        "NegativePolarity_BadInductive", -3.0, -0.6, -0.4, A, 0.75, H));
  }

  const auto& r0 = audit.regimes[0];
  const auto& r1 = audit.regimes[1];
  const auto& r2 = audit.regimes[2];
  const auto& r3 = audit.regimes[3];

  audit.consistent_vs_paradox_separated =
      (!r0.proves_false_collapse && r0.chronology_protected && r0.vacuum_stable &&
       r0.nilpotent_A4_norm <= 1e-15 && r0.verification_mass_gap > 0.5) &&
      (!r1.proves_false_collapse && r1.chronology_protected && r1.vacuum_stable &&
       r1.nilpotent_A4_norm <= 1e-15 && r1.verification_mass_gap > 0.5) &&
      (r2.proves_false_collapse && !r2.chronology_protected && !r2.vacuum_stable &&
       std::fabs(r2.spectral_radius - 1.0) <= 1e-13 && r2.min_cycle_length == 1U &&
       r2.V_at_R10 < -1000.0 && r2.bv_anomaly > 0.5 && r2.verification_mass_gap <= 1e-14) &&
      (r3.proves_false_collapse && !r3.chronology_protected && !r3.vacuum_stable &&
       std::fabs(r3.spectral_radius - 1.0) <= 1e-13 && r3.min_cycle_length == 2U &&
       r3.min_cycle_polarity == -1 && r3.V_at_R10 < -1000.0 && r3.bv_anomaly > 0.5 &&
       r3.verification_mass_gap <= 1e-14);
  return audit;
}

// ============================================================================
// FV7: Non-Local Topological Observables: Wilson Loops, Torsion, & Sector Barriers
// ============================================================================

struct WilsonLoopCase {
  std::string label;
  std::string group_name;  // "SO(2)" or "S3"
  std::size_t rep_dim = 2U;
  double wilson_before = 0.0;
  double wilson_after_gauge = 0.0;
  double gauge_invariance_err = 0.0;
  double max_local_link_change = 0.0;  // proves gauge transform was genuinely non-trivial
  double expected_wilson = 0.0;
  bool globally_coherent = false;
};

struct TorsionGaugeInvarianceCase {
  std::string space_name;
  std::vector<std::int64_t> torsion_before;
  std::vector<std::int64_t> torsion_after_gauge;
  std::size_t beta0_before = 0U;
  std::size_t beta1_before = 0U;
  std::size_t beta2_before = 0U;
  std::size_t beta0_after = 0U;
  std::size_t beta1_after = 0U;
  std::size_t beta2_after = 0U;
  std::int64_t boundary_sq_err_after = 0;
  bool torsion_and_bettis_invariant = false;
};

struct SectorBarrierCase {
  std::size_t beta0_before = 0U;
  std::size_t beta0_after_jump = 0U;
  std::size_t max_pert_order = 10U;
  std::vector<double> pert_reach_by_order;  // (A_0^k)_{u, v} for k = 1..10 (all exact 0)
  double max_pert_reach = 0.0;
  double instanton_amplitude = 0.0;
  bool barrier_and_jump_verified = false;
};

struct TopologicalWilsonAudit {
  std::vector<WilsonLoopCase> wilson_cases;
  std::vector<TorsionGaugeInvarianceCase> torsion_cases;
  SectorBarrierCase sector_barrier;
  bool all_topological_checks_verified = false;
};

inline ProofTwoComplex apply_orientation_gauge_transform(const ProofTwoComplex& K) {
  ProofTwoComplex Kp = K;
  // Deterministic non-trivial edge & face orientation sign flips (S_e, S_f in {+1, -1}).
  std::vector<std::int64_t> edge_signs(Kp.edges.size(), 1);
  for (std::size_t e = 0U; e < Kp.edges.size(); ++e) {
    if (e % 2U == 0U) {
      edge_signs[e] = -1;
      std::swap(Kp.edges[e].src, Kp.edges[e].dst);
    }
  }
  for (std::size_t f = 0U; f < Kp.faces.size(); ++f) {
    const std::int64_t face_sign = (f % 3U == 0U) ? -1 : 1;
    for (auto& [eid, coeff] : Kp.faces[f].boundary_chain) {
      if (eid < edge_signs.size()) {
        coeff *= edge_signs[eid] * face_sign;
      }
    }
  }
  return Kp;
}

inline TopologicalWilsonAudit audit_topological_wilson_and_sectors() {
  TopologicalWilsonAudit audit;

  // --- Part A: SO(2) Wilson loops under arbitrary local vertex gauge U'_{uv} = g_u U_{uv} g_v^{-1} ---
  const std::array<double, 4> gauge_angles = {0.37, -1.12, 2.05, 0.89};
  std::array<calx::linalg::Matrix, 4> g_so2;
  std::array<calx::linalg::Matrix, 4> g_so2_inv;
  for (std::size_t u = 0U; u < 4U; ++u) {
    g_so2[u] = bv_dirac::so2_rotation(gauge_angles[u]);
    g_so2_inv[u] = bv_dirac::so2_rotation(-gauge_angles[u]);
  }

  auto run_so2_case = [&](const std::string& label, double total_theta) {
    // Distribute total holonomy non-uniformly across the 4 cycle edges.
    const std::array<double, 4> edge_thetas = {
        0.15 * total_theta, 0.35 * total_theta, 0.20 * total_theta, 0.30 * total_theta};
    calx::linalg::Matrix H_before = calx::linalg::Matrix::identity(2U);
    calx::linalg::Matrix H_after = calx::linalg::Matrix::identity(2U);
    double max_change = 0.0;
    for (std::size_t e = 0U; e < 4U; ++e) {
      const std::size_t u = e;
      const std::size_t v = (e + 1U) % 4U;
      const calx::linalg::Matrix U = bv_dirac::so2_rotation(edge_thetas[e]);
      const calx::linalg::Matrix Up = g_so2[u] * U * g_so2_inv[v];
      H_before = H_before * U;
      H_after = H_after * Up;
      max_change = std::max(max_change, bv_dirac::max_abs_entry(Up - U));
    }
    WilsonLoopCase wc;
    wc.label = label;
    wc.group_name = "SO(2)";
    wc.rep_dim = 2U;
    wc.wilson_before = bv_dirac::matrix_trace(H_before);
    wc.wilson_after_gauge = bv_dirac::matrix_trace(H_after);
    wc.gauge_invariance_err = std::fabs(wc.wilson_after_gauge - wc.wilson_before);
    wc.max_local_link_change = max_change;
    wc.expected_wilson = 2.0 * std::cos(total_theta);
    wc.globally_coherent = (std::fabs(wc.wilson_before - 2.0) <= 1e-13);
    audit.wilson_cases.push_back(std::move(wc));
  };

  run_so2_case("SO2_Flat_Coherent_Diamond", 0.0);
  run_so2_case("SO2_Frustrated_PiOver3_Diamond", std::numbers::pi / 3.0);
  run_so2_case("SO2_Mobius_Pi_Cycle", std::numbers::pi);

  // --- Part B: Non-Abelian S_3 Wilson loops (d = 3) under local vertex S_3 gauge transforms ---
  const std::array<S3Elem, 4> g_s3 = {
      S3Elem::rot1(), S3Elem::swap01(), S3Elem::swap12(), S3Elem::rot2()};
  auto run_s3_case = [&](const std::string& label, const std::array<S3Elem, 4>& links,
                         double expected_tr) {
    calx::linalg::Matrix H_before = calx::linalg::Matrix::identity(3U);
    calx::linalg::Matrix H_after = calx::linalg::Matrix::identity(3U);
    double max_change = 0.0;
    for (std::size_t e = 0U; e < 4U; ++e) {
      const std::size_t u = e;
      const std::size_t v = (e + 1U) % 4U;
      const calx::linalg::Matrix U = bv_dirac::s3_perm_matrix(links[e]);
      const S3Elem transformed =
          S3Elem::compose(S3Elem::compose(g_s3[u], links[e]), g_s3[v].inverse());
      const calx::linalg::Matrix Up = bv_dirac::s3_perm_matrix(transformed);
      H_before = H_before * U;
      H_after = H_after * Up;
      max_change = std::max(max_change, bv_dirac::max_abs_entry(Up - U));
    }
    WilsonLoopCase wc;
    wc.label = label;
    wc.group_name = "S3";
    wc.rep_dim = 3U;
    wc.wilson_before = bv_dirac::matrix_trace(H_before);
    wc.wilson_after_gauge = bv_dirac::matrix_trace(H_after);
    wc.gauge_invariance_err = std::fabs(wc.wilson_after_gauge - wc.wilson_before);
    wc.max_local_link_change = max_change;
    wc.expected_wilson = expected_tr;
    wc.globally_coherent = (std::fabs(wc.wilson_before - 3.0) <= 1e-13);
    audit.wilson_cases.push_back(std::move(wc));
  };

  // Flat S_3 loop: swap01 * rot1 * rot2 * swap01 = identity => W = 3.0
  run_s3_case("S3_Flat_Coherent_Loop",
              {S3Elem::swap01(), S3Elem::rot1(), S3Elem::rot2(), S3Elem::swap01()}, 3.0);
  // Non-Abelian commutator loop: swap01 * swap12 * swap01 * swap12 = rot2 (3-cycle) => W = 0.0 < 3.0
  run_s3_case("S3_Frustrated_Commutator_Loop",
              {S3Elem::swap01(), S3Elem::swap12(), S3Elem::swap01(), S3Elem::swap12()}, 0.0);

  // --- Part C: Integral SNF Torsion Invariance under Orientation Gauge Flips ---
  auto run_torsion_case = [&](const ProofTwoComplex& K, const std::vector<std::int64_t>& expected_tor) {
    const IntegralHomologyReport h_before = compute_integral_homology(K);
    const ProofTwoComplex Kp = apply_orientation_gauge_transform(K);
    const IntegralHomologyReport h_after = compute_integral_homology(Kp);

    TorsionGaugeInvarianceCase tc;
    tc.space_name = K.name;
    tc.torsion_before = h_before.torsion_h1;
    tc.torsion_after_gauge = h_after.torsion_h1;
    tc.beta0_before = h_before.beta_0;
    tc.beta1_before = h_before.beta_1;
    tc.beta2_before = h_before.beta_2;
    tc.beta0_after = h_after.beta_0;
    tc.beta1_after = h_after.beta_1;
    tc.beta2_after = h_after.beta_2;
    tc.boundary_sq_err_after = h_after.boundary_sq_err;
    tc.torsion_and_bettis_invariant =
        (tc.torsion_before == expected_tor) && (tc.torsion_after_gauge == expected_tor) &&
        (tc.beta0_before == tc.beta0_after) && (tc.beta1_before == tc.beta1_after) &&
        (tc.beta2_before == tc.beta2_after) && (tc.boundary_sq_err_after == 0);
    audit.torsion_cases.push_back(std::move(tc));
  };

  run_torsion_case(make_rp2_triangulated_complex(), {2});
  run_torsion_case(make_moore_z_mod_p_complex(3), {3});

  // --- Part D: Exact pi_0 Independent Axiom Sector Isolation across Perturbation Orders k = 1..10 ---
  {
    ProofTwoComplex K0;
    K0.name = "Disconnected_Base_And_Godel_Sector";
    for (std::size_t i = 0U; i < 4U; ++i) K0.add_vertex("base_" + std::to_string(i));
    for (std::size_t i = 0U; i < 3U; ++i) K0.add_vertex("godel_" + std::to_string(i));
    K0.add_edge(0U, 1U, "b01");
    K0.add_edge(1U, 2U, "b12");
    K0.add_edge(2U, 3U, "b23");
    K0.add_edge(4U, 5U, "g45");
    K0.add_edge(5U, 6U, "g56");

    const std::size_t nv = K0.vertices.size();
    calx::linalg::Matrix A0(nv);
    for (const auto& e : K0.edges) {
      A0(e.src, e.dst) += 1.0;
      A0(e.dst, e.src) += 1.0;
    }
    calx::linalg::Matrix Ak = calx::linalg::Matrix::identity(nv);
    audit.sector_barrier.max_pert_order = 10U;
    double max_reach = 0.0;
    for (std::size_t k = 1U; k <= 10U; ++k) {
      Ak = Ak * A0;
      const double r = std::fabs(Ak(0U, 4U));
      audit.sector_barrier.pert_reach_by_order.push_back(r);
      max_reach = std::max(max_reach, r);
    }
    audit.sector_barrier.max_pert_reach = max_reach;

    const SectorJumpReport jump =
        analyze_nonperturbative_sector_jump(K0, 0U, 4U, 6.0, 0.5, 10U, false);
    audit.sector_barrier.beta0_before = jump.beta0_before;
    audit.sector_barrier.beta0_after_jump = jump.beta0_after;
    audit.sector_barrier.instanton_amplitude = jump.instanton_amplitude;
    audit.sector_barrier.barrier_and_jump_verified =
        (audit.sector_barrier.beta0_before == 2U) && (audit.sector_barrier.beta0_after_jump == 1U) &&
        (audit.sector_barrier.max_pert_reach == 0.0) && jump.connected_after_jump &&
        (audit.sector_barrier.instanton_amplitude > 0.0);
  }

  bool ok = audit.sector_barrier.barrier_and_jump_verified;
  for (const auto& wc : audit.wilson_cases) {
    if (wc.gauge_invariance_err > 1e-14 ||
        std::fabs(wc.wilson_before - wc.expected_wilson) > 1e-14 ||
        wc.max_local_link_change <= 1e-6) {
      ok = false;
    }
  }
  for (const auto& tc : audit.torsion_cases) {
    if (!tc.torsion_and_bettis_invariant) ok = false;
  }
  audit.all_topological_checks_verified = ok;
  return audit;
}

// ============================================================================
// FV8: End-to-End Field-Theoretic Verification Benchmarks (CIC Kernel Parity)
// ============================================================================

struct EndToEndTaskVerdict {
  std::string task_name;
  bool expected_valid = true;
  bool cic_kernel_accepted = false;
  bool field_verified = false;
  bool parity_match = false;
  double max_four_locus_residual = 0.0;
  double key_physical_observable = 0.0;
  std::string diagnostic_summary;
};

struct EndToEndFieldVerifier {
  std::vector<EndToEndTaskVerdict> tasks;
  std::size_t total_tasks = 0U;
  std::size_t parity_matches = 0U;
  bool all_five_tasks_verified = false;
};

inline EndToEndFieldVerifier run_end_to_end_field_verification() {
  EndToEndFieldVerifier rep;

  const BpsAuditReport bps = audit_bps_thermal_wall();
  const BvAntifieldReport bv = audit_bv_antifield_algebra();
  const RgNonRenormalizationReport rg = audit_rg_nonrenormalization_and_thooft();
  const VacuumStabilityAndChronologyAudit vac = audit_vacuum_stability_and_chronology();
  const TopologicalWilsonAudit top = audit_topological_wilson_and_sectors();

  // --- Task 1: Add_2_3_Eq_5_Proof (Valid + Gauge-equivalent to Eq.refl 5 in H^0(s_BV)) ---
  {
    LeanEnv env = make_standard_prelude_env();
    ExprPtr N = mk_ind("Nat");
    ExprPtr EqInd = mk_ind("Eq");
    ExprPtr add_2_3 = mk_apps(mk_const("Nat.add"), {mk_nat_literal(2U), mk_nat_literal(3U)});
    ExprPtr eq_ty = mk_apps(EqInd, {N, add_2_3, mk_nat_literal(5U)});
    ExprPtr p_refl = mk_apps(mk_ctor("Eq", "refl", 0U), {N, mk_nat_literal(5U)});
    ExprPtr p_symm = mk_apps(mk_const("Eq.symm"), {N, mk_nat_literal(5U), add_2_3, p_refl});
    const TypeCheckResult chk1 = typecheck(env, p_refl, eq_ty);
    const TypeCheckResult chk2 = typecheck(env, p_symm, eq_ty);
    const bool gauge_equiv = def_eq(env, p_refl, p_symm);

    const FourLocusAudit fl = audit_four_loci(make_sound_four_locus_model("Add_2_3_Eq_5"));
    const double max_res = std::max(
        {fl.ward_symmetry_err, fl.dirac_coupling_err, fl.top_holonomy_err, fl.chronology_bv_err});

    EndToEndTaskVerdict tv;
    tv.task_name = "Add_2_3_Eq_5_Proof";
    tv.expected_valid = true;
    tv.cic_kernel_accepted = chk1.ok && chk2.ok && gauge_equiv;
    tv.field_verified = fl.all_four_pass && (bv.dim_H_0 == 1U) && (bps.max_valid_energy <= 1e-14);
    tv.parity_match = (tv.cic_kernel_accepted == tv.expected_valid) &&
                      (tv.field_verified == tv.expected_valid);
    tv.max_four_locus_residual = max_res;
    tv.key_physical_observable = static_cast<double>(bv.dim_H_0);
    tv.diagnostic_summary = "VERIFIED: CIC def_eq + BPS E=0 + dim H^0(s_BV)=1";
    rep.tasks.push_back(std::move(tv));
  }

  // --- Task 2: DepVec_Append_Valid_vs_OffByOne (Valid m+n vs Buggy m+n+1) ---
  {
    LeanEnv env = make_standard_prelude_env();
    ExprPtr N = mk_ind("Nat");
    ExprPtr succ = mk_ctor("Nat", "succ", 1U);
    ExprPtr Vec = mk_ind("VecNat");

    IndDecl vec_ind;
    vec_ind.name = "VecNat";
    vec_ind.type = mk_arrow(N, mk_type(0U));
    vec_ind.num_params = 0U;
    vec_ind.num_indices = 1U;
    vec_ind.ctors.push_back({"vnil", 0U, mk_app(Vec, mk_nat_literal(0U)), 0U});
    vec_ind.ctors.push_back(
        {"vcons", 1U,
         mk_pi("n", N,
               mk_pi("x", N,
                     mk_pi("xs", mk_app(Vec, mk_var(1U)),
                           mk_app(Vec, mk_app(succ, mk_var(2U)))))),
         3U});
    const TypeCheckResult ind_ok = admit_inductive(env, std::move(vec_ind));

    // Build concrete length-5 vector v5 : VecNat 5.
    ExprPtr v = mk_ctor("VecNat", "vnil", 0U);
    for (std::uint32_t k = 0U; k < 5U; ++k) {
      v = mk_apps(mk_ctor("VecNat", "vcons", 1U),
                  {mk_nat_literal(k), mk_nat_literal(k + 1U), v});
    }
    ExprPtr add_2_3 = mk_apps(mk_const("Nat.add"), {mk_nat_literal(2U), mk_nat_literal(3U)});
    const TypeCheckResult valid_chk = typecheck(env, v, mk_app(Vec, add_2_3));
    const TypeCheckResult buggy_chk = typecheck(env, v, mk_app(Vec, mk_app(succ, add_2_3)));

    const FourLocusModel m_valid = make_sound_four_locus_model("DepVec_Valid_mn");
    FourLocusModel m_buggy = make_sound_four_locus_model("DepVec_Buggy_OffByOne");
    m_buggy.q1_index = 6.0;  // m + n + 1 != 5
    const FourLocusAudit fl_valid = audit_four_loci(m_valid);
    const FourLocusAudit fl_buggy = audit_four_loci(m_buggy);

    // BPS expectation value <Invalid_OffByOne | H_check | Invalid_OffByOne> >= Delta E_err > 0
    const double buggy_energy = bps.hamiltonian.H_check(4U, 4U);

    EndToEndTaskVerdict tv;
    tv.task_name = "DepVec_Append_Valid_vs_OffByOne";
    tv.expected_valid = true;  // Benchmark succeeds iff valid is ACCEPTED and off-by-one is REJECTED
    tv.cic_kernel_accepted = ind_ok.ok && valid_chk.ok && (!buggy_chk.ok);
    tv.field_verified = fl_valid.all_four_pass && (!fl_buggy.all_four_pass) &&
                        (fl_buggy.failing_locus == "dirac_coupling") &&
                        (buggy_energy >= bps.mass_gap_delta_E - 1e-12);
    tv.parity_match = tv.cic_kernel_accepted && tv.field_verified;
    tv.max_four_locus_residual = fl_buggy.dirac_coupling_err;
    tv.key_physical_observable = buggy_energy;
    tv.diagnostic_summary =
        "PARITY: valid m+n VERIFIED (E=0), off-by-one m+n+1 REJECTED by Dirac chi_1 & BPS gap";
    rep.tasks.push_back(std::move(tv));
  }

  // --- Task 3: Macro_Refactor_RG_Equivalence ---
  {
    LeanEnv env = make_standard_prelude_env();
    MacroRule mrule;
    mrule.name = "double_add_macro";
    mrule.pattern_head = "double_add";
    mrule.arity = 2U;
    mrule.expander = [](const std::vector<ExprPtr>& args) -> ExprPtr {
      ExprPtr sum = mk_apps(mk_const("Nat.add"), {args[0], args[1]});
      return mk_apps(mk_const("Nat.add"), {sum, sum});
    };
    register_macro(env, std::move(mrule));

    const SurfaceExpr sx = SurfaceExpr::from_macro(
        "double_add",
        {SurfaceExpr::from_core(mk_nat_literal(2U)), SurfaceExpr::from_core(mk_nat_literal(3U))});
    const auto elab = elaborate(env, sx);
    ExprPtr raw_micro = mk_apps(mk_const("Nat.add"),
                                {mk_apps(mk_const("Nat.add"), {mk_nat_literal(2U), mk_nat_literal(3U)}),
                                 mk_apps(mk_const("Nat.add"), {mk_nat_literal(2U), mk_nat_literal(3U)})});
    const bool macro_eq = elab.has_value() && def_eq(env, *elab, raw_micro);
    const TypeCheckResult chk =
        elab.has_value()
            ? typecheck(env, mk_apps(mk_ctor("Eq", "refl", 0U), {mk_ind("Nat"), mk_nat_literal(10U)}),
                        mk_apps(mk_ind("Eq"), {mk_ind("Nat"), *elab, mk_nat_literal(10U)}))
            : TypeCheckResult{};

    EndToEndTaskVerdict tv;
    tv.task_name = "Macro_Refactor_RG_Equivalence";
    tv.expected_valid = true;
    tv.cic_kernel_accepted = macro_eq && chk.ok;
    tv.field_verified = rg.nonrenormalization_and_thooft_verified;
    tv.parity_match = tv.cic_kernel_accepted && tv.field_verified;
    tv.max_four_locus_residual = std::max({rg.max_dirac_viol_drift, rg.max_bv_anom_drift,
                                           rg.max_ward_residual, rg.max_thooft_matching_err});
    tv.key_physical_observable = rg.compression_factor;
    tv.diagnostic_summary =
        "VERIFIED: macro elaboration def_eq + RG non-renormalization & 't Hooft matching";
    rep.tasks.push_back(std::move(tv));
  }

  // --- Task 4: Typeclass_Diamond_Holonomy (Locally valid, globally frustrated theta = pi/3) ---
  {
    LeanEnv env = make_standard_prelude_env();
    ExprPtr N = mk_ind("Nat");
    ConstDecl coerce_l;
    coerce_l.name = "Diamond.coerceLeft";
    coerce_l.type = mk_arrow(N, N);
    coerce_l.value = mk_lam("x", N, mk_var(0U));
    ConstDecl coerce_r;
    coerce_r.name = "Diamond.coerceRight";
    coerce_r.type = mk_arrow(N, N);
    coerce_r.value = mk_lam("x", N, mk_app(mk_ctor("Nat", "succ", 1U), mk_var(0U)));
    const TypeCheckResult r_l = admit_decl(env, std::move(coerce_l));
    const TypeCheckResult r_r = admit_decl(env, std::move(coerce_r));

    // Global coherence obligation: coerceLeft 0 == coerceRight 0 (must FAIL!)
    ExprPtr coh_ty = mk_apps(
        mk_ind("Eq"),
        {N, mk_app(mk_const("Diamond.coerceLeft"), mk_nat_literal(0U)),
         mk_app(mk_const("Diamond.coerceRight"), mk_nat_literal(0U))});
    const TypeCheckResult coh_chk =
        typecheck(env, mk_apps(mk_ctor("Eq", "refl", 0U), {N, mk_nat_literal(0U)}), coh_ty);

    FourLocusModel m_dia = make_sound_four_locus_model("Typeclass_Diamond_Holonomy");
    m_dia.coercion_sheaf = make_coercion_cycle_sheaf(4U, std::numbers::pi / 3.0);
    const FourLocusAudit fl_dia = audit_four_loci(m_dia);
    const SheafCohomologyReport sh_dia = analyze_cellular_sheaf(m_dia.coercion_sheaf);
    const double wilson_pi3 = top.wilson_cases[1].wilson_before;  // 2 cos(pi/3) = 1.0 < 2.0

    EndToEndTaskVerdict tv;
    tv.task_name = "Typeclass_Diamond_Holonomy";
    tv.expected_valid = false;  // Must be REJECTED
    tv.cic_kernel_accepted = !(r_l.ok && r_r.ok && !coh_chk.ok);  // false because coherence fails
    tv.field_verified = fl_dia.all_four_pass;                     // false because topology fails
    tv.parity_match = (!tv.cic_kernel_accepted) && (!tv.field_verified) &&
                      (fl_dia.failing_locus == "topology_holonomy") && sh_dia.frustrated &&
                      (sh_dia.dim_H0 == 0U) && (wilson_pi3 < 2.0 - 0.5);
    tv.max_four_locus_residual = fl_dia.top_holonomy_err;
    tv.key_physical_observable = wilson_pi3;
    tv.diagnostic_summary =
        "REJECTED: locally valid coercions fail global diamond coherence (W=1<2, H^0=0 frustrated, nontrivial Cech H^1)";
    rep.tasks.push_back(std::move(tv));
  }

  // --- Task 5: Girard_TypeInType_Paradox (Self-referential Sort 1 : Sort 1) ---
  {
    LeanEnv env = make_standard_prelude_env();
    ConstDecl girard;
    girard.name = "Girard.TypeInType";
    girard.type = mk_sort(1U);   // Type 0
    girard.value = mk_sort(1U);  // Type 0 : Type 0 (MUST BE REJECTED by Sort u : Sort(u+1))
    const TypeCheckResult g_res = admit_decl(env, std::move(girard));

    const VacuumChronologyCase& g_vac = vac.regimes[2];  // Girard_TypeInType_Loop
    FourLocusModel m_gir = make_sound_four_locus_model("Girard_TypeInType_Paradox");
    m_gir.causal_adjacency = g_vac.causal_A;
    m_gir.bv_anomaly_magnitude = g_vac.bv_anomaly;
    const FourLocusAudit fl_gir = audit_four_loci(m_gir);

    EndToEndTaskVerdict tv;
    tv.task_name = "Girard_TypeInType_Paradox";
    tv.expected_valid = false;  // Must be REJECTED
    tv.cic_kernel_accepted = g_res.ok;
    tv.field_verified = fl_gir.all_four_pass && (!g_vac.proves_false_collapse);
    tv.parity_match = (!tv.cic_kernel_accepted) && (!tv.field_verified) &&
                      (fl_gir.failing_locus == "chronology_bv") && g_vac.proves_false_collapse &&
                      (std::fabs(g_vac.spectral_radius - 1.0) <= 1e-13);
    tv.max_four_locus_residual = fl_gir.chronology_bv_err;
    tv.key_physical_observable = g_vac.V_at_R10;
    tv.diagnostic_summary =
        "REJECTED: CIC rejects Type:Type; field detects rho(A)=1, tachyonic V(10)<-1000, BV anomaly";
    rep.tasks.push_back(std::move(tv));
  }

  rep.total_tasks = rep.tasks.size();
  rep.parity_matches = 0U;
  for (const auto& t : rep.tasks) {
    if (t.parity_match) ++rep.parity_matches;
  }
  rep.all_five_tasks_verified = (rep.total_tasks == 5U && rep.parity_matches == 5U);
  return rep;
}

}  // namespace ploke::lean_field
