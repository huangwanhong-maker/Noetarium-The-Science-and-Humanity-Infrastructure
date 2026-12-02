// Renormalization Group Engine for Complex Networks, Wilsonian Dynamical Flows,
// Empirical Multi-Scale Couplings & Operator-Algebraic Coarse-Graining
// (klimax::rg, ADR 0193).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Reuses calx::linalg::Matrix and calx::linalg::symmetric_eigen for deterministic,
// backward-stable spectral decompositions.
//
// Four mathematically exact, deterministic, NaN-safe components:
//   (A) Laplacian Renormalization Group (LRG) for Complex Networks
//       (Villegas, Gili, Caldarelli & Gabrielli, Nature Physics 19, 445-450, 2023)
//   (B1) Wilsonian Dynamical RG Flow, Beta Functions, Fixed Points & Universality
//        Classification (damped Newton-Raphson + Householder/Francis real Schur solver)
//   (B2) Analytical Benchmarks (1D Ising Exact Kadanoff Decimation & Wilson-Fisher phi^4
//        One-Loop epsilon-Expansion) & Empirical Multi-Scale Coupling Flow Estimator
//   (C) Operator-Algebraic Coarse-Graining & c-Theorem Scale-Information Loss
//       (Umegaki 1962; Petz 1988; Zamolodchikov 1986; Data Processing Inequality)

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <utility>
#include <vector>

namespace klimax::rg {

// ============================================================================
// Data Structures
// ============================================================================

struct LRGOptions {
  std::vector<double> tau_grid;
  double cluster_quantile = 0.5;
  int target_supernodes = 0;
};

struct LRGScalePoint {
  double tau = 0.0;
  double spectral_entropy = 0.0;
  double specific_heat = 0.0;
  double effective_rank = 0.0;
  int n_metanodes = 0;
  double fiedler_lambda2 = 0.0;
};

struct LRGReport {
  int n_nodes = 0;
  double characteristic_tau = 0.0;
  double max_specific_heat = 0.0;
  double scale_invariance_index = 0.0;
  double semigroup_composition_error = 0.0;
  std::vector<LRGScalePoint> flow;
  std::vector<int> coarse_labels;
  std::vector<std::vector<double>> renormalized_laplacian;
  std::vector<std::vector<double>> renormalized_adj;
};

enum class CouplingClass { Relevant, Marginal, Irrelevant };

struct RGDirection {
  double eigenvalue = 0.0;
  CouplingClass classification = CouplingClass::Marginal;
  std::vector<double> eigenvector;
};

struct FixedPointReport {
  bool converged = false;
  int iterations = 0;
  double residual_norm = 0.0;
  std::vector<double> fixed_point;
  std::vector<std::vector<double>> stability_jacobian;
  std::vector<RGDirection> directions;
  int n_relevant = 0;
  int n_marginal = 0;
  int n_irrelevant = 0;
  double correlation_exponent_nu = 0.0;
};

struct Ising1DRGResult {
  double initial_k = 0.0;
  double final_k = 0.0;
  std::vector<double> trajectory;
  std::vector<double> free_energy_shift;
  bool monotone_decreasing = true;
};

struct EmpiricalRGFlowReport {
  int n_scales = 0;
  int n_couplings = 0;
  std::vector<double> log_scales;
  std::vector<std::vector<double>> discrete_beta;
  std::vector<double> mean_beta;
  std::vector<double> scaling_exponents;
  std::vector<std::vector<double>> scale_migration_jacobian;
  std::vector<CouplingClass> classifications;
  std::vector<RGDirection> jacobian_directions;
  int n_relevant = 0;
  int n_marginal = 0;
  int n_irrelevant = 0;
};

struct CoarseGrainingInfoReport {
  double micro_entropy = 0.0;
  double macro_entropy = 0.0;
  double information_loss_kl = 0.0;
  bool dpi_monotone_ok = true;
  double effective_degrees_of_freedom_c = 0.0;
  std::vector<double> c_curve_by_scale;
  std::vector<double> info_loss_curve;
};

// ============================================================================
// Internal Numerics & Linear Algebra Helpers
// ============================================================================

namespace detail {

inline double sanitize_finite(double x, double fallback = 0.0) {
  return std::isfinite(x) ? x : fallback;
}

inline double sanitize_nonneg(double x) {
  return (std::isfinite(x) && x > 0.0) ? x : 0.0;
}

inline std::vector<std::vector<double>> make_zero_matrix(std::size_t rows, std::size_t cols) {
  return std::vector<std::vector<double>>(rows, std::vector<double>(cols, 0.0));
}

inline double vec_norm2(const std::vector<double>& v) {
  double sum = 0.0;
  for (double x : v) {
    if (std::isfinite(x)) sum += x * x;
  }
  return std::sqrt(sum);
}

inline void canonicalize_unit_vector(std::vector<double>& v) {
  const double nrm = vec_norm2(v);
  if (nrm <= 0.0 || !std::isfinite(nrm)) {
    std::fill(v.begin(), v.end(), 0.0);
    if (!v.empty()) v[0] = 1.0;
    return;
  }
  double sign = 1.0;
  for (double x : v) {
    if (std::fabs(x) > 1e-12 * nrm) {
      if (x < 0.0) sign = -1.0;
      break;
    }
  }
  const double scale = sign / nrm;
  for (double& x : v) x *= scale;
}

inline CouplingClass classify_eigenvalue(double eig, double marginal_tol) {
  const double tol = (std::isfinite(marginal_tol) && marginal_tol >= 0.0) ? marginal_tol : 1e-3;
  if (!std::isfinite(eig)) return CouplingClass::Marginal;
  if (eig > tol) return CouplingClass::Relevant;
  if (eig < -tol) return CouplingClass::Irrelevant;
  return CouplingClass::Marginal;
}

// Disjoint-set union for deterministic Kadanoff metanode clustering.
struct UnionFind {
  std::vector<int> parent;
  int components = 0;

  explicit UnionFind(int n) : parent(static_cast<std::size_t>(std::max(0, n))), components(std::max(0, n)) {
    std::iota(parent.begin(), parent.end(), 0);
  }

  int find(int x) {
    while (parent[static_cast<std::size_t>(x)] != x) {
      parent[static_cast<std::size_t>(x)] =
          parent[static_cast<std::size_t>(parent[static_cast<std::size_t>(x)])];
      x = parent[static_cast<std::size_t>(x)];
    }
    return x;
  }

  bool unite(int a, int b) {
    int ra = find(a);
    int rb = find(b);
    if (ra == rb) return false;
    if (ra > rb) std::swap(ra, rb);
    parent[static_cast<std::size_t>(rb)] = ra;
    --components;
    return true;
  }
};

// Sanitize adjacency into symmetric nonnegative weights W with zero diagonal, and construct L.
inline calx::linalg::Matrix build_sanitized_laplacian_matrix(
    const std::vector<std::vector<double>>& adj,
    std::vector<std::vector<double>>& clean_adj_out) {
  const std::size_t n = adj.size();
  clean_adj_out = make_zero_matrix(n, n);
  calx::linalg::Matrix L(n);
  if (n == 0) return L;

  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double wij = (j < adj[i].size()) ? sanitize_nonneg(adj[i][j]) : 0.0;
      const double wji = (i < adj[j].size()) ? sanitize_nonneg(adj[j][i]) : 0.0;
      const double w = 0.5 * (wij + wji);
      if (w > 0.0) {
        clean_adj_out[i][j] = w;
        clean_adj_out[j][i] = w;
      }
    }
  }

  for (std::size_t i = 0; i < n; ++i) {
    double deg = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      const double w = clean_adj_out[i][j];
      if (w > 0.0) {
        L(i, j) = -w;
        deg += w;
      }
    }
    L(i, i) = deg;
  }
  return L;
}

// Compute K(tau) = exp(-tau L) = V diag(exp(-tau * lambda)) V^T using precomputed eigensystem.
inline calx::linalg::Matrix heat_kernel_from_eigen(
    const calx::linalg::SymmetricEigen& eig,
    const std::vector<double>& clean_evals,
    double tau) {
  const std::size_t n = clean_evals.size();
  calx::linalg::Matrix K(n);
  if (n == 0) return K;
  const double t = sanitize_nonneg(tau);

  std::vector<double> w(n, 0.0);
  for (std::size_t k = 0; k < n; ++k) {
    const double arg = -t * clean_evals[k];
    w[k] = (arg < -745.0) ? 0.0 : std::exp(arg);
  }

  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i; j < n; ++j) {
      double acc = 0.0;
      for (std::size_t k = 0; k < n; ++k) {
        if (w[k] == 0.0) continue;
        acc += w[k] * eig.vectors(i, k) * eig.vectors(j, k);
      }
      K(i, j) = acc;
      K(j, i) = acc;
    }
  }
  return K;
}

// Exact shift-invariant spectral entropy, analytical specific heat, and effective rank at scale tau.
struct SpectralThermo {
  double spectral_entropy = 0.0;
  double specific_heat = 0.0;
  double effective_rank = 0.0;
};

inline SpectralThermo compute_spectral_thermo(const std::vector<double>& clean_evals, double tau) {
  SpectralThermo out;
  const std::size_t n = clean_evals.size();
  if (n == 0) return out;
  if (n == 1) {
    out.spectral_entropy = 0.0;
    out.specific_heat = 0.0;
    out.effective_rank = 1.0;
    return out;
  }

  const double t = sanitize_nonneg(tau);
  const double lmin = clean_evals[0];
  std::vector<double> weights(n, 0.0);
  double z_shifted = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double diff = std::max(0.0, clean_evals[i] - lmin);
    const double arg = -t * diff;
    const double wi = (arg < -745.0) ? 0.0 : std::exp(arg);
    weights[i] = wi;
    z_shifted += wi;
  }
  if (z_shifted <= 0.0 || !std::isfinite(z_shifted)) {
    out.effective_rank = 1.0;
    return out;
  }

  const double inv_z = 1.0 / z_shifted;
  double entropy_nats = 0.0;
  double mean_lambda = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double pi = weights[i] * inv_z;
    if (pi > 0.0) {
      entropy_nats -= pi * std::log(pi);
      mean_lambda += pi * clean_evals[i];
    }
  }
  entropy_nats = std::max(0.0, entropy_nats);

  // Centered two-pass variance for full machine precision without cancellation.
  double var_lambda = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double pi = weights[i] * inv_z;
    if (pi > 0.0) {
      const double delta = clean_evals[i] - mean_lambda;
      var_lambda += pi * delta * delta;
    }
  }

  const double ln_n = std::log(static_cast<double>(n));
  out.spectral_entropy = std::clamp(entropy_nats / ln_n, 0.0, 1.0);
  out.effective_rank = std::exp(entropy_nats);
  const double c_val = (t * t * std::max(0.0, var_lambda)) / ln_n;
  out.specific_heat = std::isfinite(c_val) ? std::max(0.0, c_val) : 0.0;
  return out;
}

// Kadanoff metanode clustering via normalized heat-kernel propagator similarity:
//   zeta_ij(tau) = K_ij(tau) / sqrt(K_ii(tau) * K_jj(tau)) in [0, 1].
// If target_supernodes > 0, performs deterministic Kruskal agglomeration in descending zeta_ij
// until target_supernodes (or connected-component floor) is reached; otherwise thresholds
// zeta_ij >= clamp(cluster_quantile, 1e-12, 1 - 1e-12).
inline std::vector<int> cluster_kadanoff_metanodes(
    const calx::linalg::Matrix& K,
    double cluster_quantile,
    int target_supernodes) {
  const std::size_t n = K.n;
  std::vector<int> labels(n, 0);
  if (n == 0) return labels;
  if (n == 1) return labels;

  std::vector<double> sqrt_diag(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    sqrt_diag[i] = (K(i, i) > 0.0) ? std::sqrt(K(i, i)) : 0.0;
  }

  UnionFind uf(static_cast<int>(n));

  if (target_supernodes > 0) {
    const int target = std::clamp(target_supernodes, 1, static_cast<int>(n));
    struct SimEdge {
      double sim;
      int u;
      int v;
    };
    std::vector<SimEdge> edges;
    edges.reserve((n * (n - 1)) / 2);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        const double denom = sqrt_diag[i] * sqrt_diag[j];
        const double sim = (denom > 0.0 && K(i, j) > 0.0) ? (K(i, j) / denom) : 0.0;
        if (sim > 1e-15) {
          edges.push_back({sim, static_cast<int>(i), static_cast<int>(j)});
        }
      }
    }
    std::sort(edges.begin(), edges.end(), [](const SimEdge& a, const SimEdge& b) {
      if (std::fabs(a.sim - b.sim) > 1e-15) return a.sim > b.sim;
      if (a.u != b.u) return a.u < b.u;
      return a.v < b.v;
    });
    for (const auto& e : edges) {
      if (uf.components <= target) break;
      uf.unite(e.u, e.v);
    }
  } else {
    const double q_raw = sanitize_finite(cluster_quantile, 0.5);
    const double thresh = std::clamp(q_raw, 1e-12, 1.0 - 1e-12);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        const double denom = sqrt_diag[i] * sqrt_diag[j];
        if (denom <= 0.0) continue;
        const double sim = K(i, j) / denom;
        if (sim >= thresh) {
          uf.unite(static_cast<int>(i), static_cast<int>(j));
        }
      }
    }
  }

  // Canonicalize cluster IDs in order of first appearance (0 .. M-1).
  std::map<int, int> root_to_id;
  int next_id = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const int r = uf.find(static_cast<int>(i));
    auto it = root_to_id.find(r);
    if (it == root_to_id.end()) {
      root_to_id[r] = next_id;
      labels[i] = next_id++;
    } else {
      labels[i] = it->second;
    }
  }
  return labels;
}

// Galerkin coarse-graining L' = P L P^T with block-indicator P_{a,i} = 1[label[i] == a].
// Preserves symmetry, exact zero row sums L' 1 = 0, PSD structure, and off-diagonal A'_{ab} = -L'_{ab}.
inline void build_galerkin_renormalized_operators(
    const calx::linalg::Matrix& L,
    const std::vector<int>& labels,
    int n_metanodes,
    std::vector<std::vector<double>>& L_prime,
    std::vector<std::vector<double>>& A_prime,
    calx::linalg::Matrix& L_prime_mat) {
  const std::size_t m = static_cast<std::size_t>(std::max(0, n_metanodes));
  const std::size_t n = L.n;
  L_prime = make_zero_matrix(m, m);
  A_prime = make_zero_matrix(m, m);
  L_prime_mat = calx::linalg::Matrix(m);
  if (m == 0 || n == 0) return;

  for (std::size_t i = 0; i < n; ++i) {
    const std::size_t a = static_cast<std::size_t>(labels[i]);
    for (std::size_t j = 0; j < n; ++j) {
      const std::size_t b = static_cast<std::size_t>(labels[j]);
      L_prime_mat(a, b) += L(i, j);
    }
  }

  // Enforce exact symmetry and clean non-negative off-diagonal adjacency A'_{ab} = -L'_{ab}.
  for (std::size_t a = 0; a < m; ++a) {
    double deg = 0.0;
    for (std::size_t b = 0; b < m; ++b) {
      if (a == b) continue;
      const double sym_val = 0.5 * (L_prime_mat(a, b) + L_prime_mat(b, a));
      const double w = std::max(0.0, -sym_val);
      A_prime[a][b] = w;
      L_prime[a][b] = -w;
      L_prime_mat(a, b) = -w;
      deg += w;
    }
    A_prime[a][a] = 0.0;
    L_prime[a][a] = deg;
    L_prime_mat(a, a) = deg;
  }
}

inline double compute_fiedler_value(const calx::linalg::Matrix& L_mat) {
  const std::size_t m = L_mat.n;
  if (m <= 1) return 0.0;
  if (m == 2) {
    // For a 2x2 combinatorial Laplacian [[w, -w], [-w, w]], eigenvalues are 0 and 2w = L(0,0)+L(1,1).
    return std::max(0.0, L_mat(0, 0) + L_mat(1, 1));
  }
  const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(L_mat);
  if (eig.values.size() < 2) return 0.0;
  return std::max(0.0, sanitize_finite(eig.values[1], 0.0));
}

// Linear solver A x = b via Gaussian elimination with partial pivoting; returns false if singular.
inline bool solve_linear_system(std::vector<std::vector<double>> A,
                                std::vector<double> b,
                                std::vector<double>& x_out) {
  const std::size_t n = b.size();
  x_out.assign(n, 0.0);
  if (n == 0) return true;
  if (A.size() != n) return false;
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n) return false;
  }

  for (std::size_t col = 0; col < n; ++col) {
    std::size_t pivot = col;
    double best = std::fabs(A[col][col]);
    for (std::size_t row = col + 1; row < n; ++row) {
      const double val = std::fabs(A[row][col]);
      if (val > best) {
        best = val;
        pivot = row;
      }
    }
    if (!std::isfinite(best) || best < 1e-14) return false;
    if (pivot != col) {
      std::swap(A[col], A[pivot]);
      std::swap(b[col], b[pivot]);
    }
    const double diag = A[col][col];
    for (std::size_t row = col + 1; row < n; ++row) {
      const double factor = A[row][col] / diag;
      if (factor == 0.0) continue;
      A[row][col] = 0.0;
      for (std::size_t k = col + 1; k < n; ++k) {
        A[row][k] -= factor * A[col][k];
      }
      b[row] -= factor * b[col];
    }
  }

  for (std::size_t row = n; row-- > 0;) {
    double sum = b[row];
    for (std::size_t k = row + 1; k < n; ++k) {
      sum -= A[row][k] * x_out[k];
    }
    const double xi = sum / A[row][row];
    if (!std::isfinite(xi)) return false;
    x_out[row] = xi;
  }
  return true;
}

// Regularized normal-equations fallback (J^T J + reg I) x = J^T b for singular/ill-conditioned Jacobians.
inline bool solve_damped_normal(const std::vector<std::vector<double>>& J,
                                const std::vector<double>& rhs,
                                double reg,
                                std::vector<double>& x_out) {
  const std::size_t m = J.size();
  const std::size_t n = (m > 0) ? J[0].size() : 0;
  std::vector<std::vector<double>> ata = make_zero_matrix(n, n);
  std::vector<double> atb(n, 0.0);
  for (std::size_t r = 0; r < m; ++r) {
    for (std::size_t i = 0; i < n; ++i) {
      atb[i] += J[r][i] * rhs[r];
      for (std::size_t j = 0; j < n; ++j) {
        ata[i][j] += J[r][i] * J[r][j];
      }
    }
  }
  for (std::size_t i = 0; i < n; ++i) ata[i][i] += reg;
  return solve_linear_system(ata, atb, x_out);
}

// Householder reduction to upper Hessenberg form H = Q^T A Q, accumulating orthogonal Q.
inline void reduce_to_hessenberg(calx::linalg::Matrix& H, calx::linalg::Matrix& Q) {
  const std::size_t n = H.n;
  Q = calx::linalg::Matrix::identity(n);
  if (n < 3) return;
  std::vector<double> ort(n, 0.0);

  for (std::size_t m = 1; m + 1 < n; ++m) {
    double scale = 0.0;
    for (std::size_t i = m; i < n; ++i) scale += std::fabs(H(i, m - 1));
    if (scale == 0.0) continue;

    double hh = 0.0;
    for (std::size_t i = n; i-- > m;) {
      ort[i] = H(i, m - 1) / scale;
      hh += ort[i] * ort[i];
    }
    double g = std::sqrt(hh);
    if (ort[m] > 0.0) g = -g;
    hh -= ort[m] * g;
    ort[m] -= g;
    if (hh <= 0.0) continue;

    // Left update: H <- (I - u u^T / hh) H
    for (std::size_t j = m; j < n; ++j) {
      double f = 0.0;
      for (std::size_t i = n; i-- > m;) f += ort[i] * H(i, j);
      f /= hh;
      for (std::size_t i = m; i < n; ++i) H(i, j) -= f * ort[i];
    }
    // Right update: H <- H (I - u u^T / hh)
    for (std::size_t i = 0; i < n; ++i) {
      double f = 0.0;
      for (std::size_t j = n; j-- > m;) f += ort[j] * H(i, j);
      f /= hh;
      for (std::size_t j = m; j < n; ++j) H(i, j) -= f * ort[j];
    }
    // Accumulate Q <- Q (I - u u^T / hh)
    for (std::size_t i = 0; i < n; ++i) {
      double f = 0.0;
      for (std::size_t j = n; j-- > m;) f += ort[j] * Q(i, j);
      f /= hh;
      for (std::size_t j = m; j < n; ++j) Q(i, j) -= f * ort[j];
    }
    H(m, m - 1) = scale * g;
    for (std::size_t i = m + 1; i < n; ++i) H(i, m - 1) = 0.0;
  }
}

// Francis implicit double-shift QR iteration (hqr2) producing real Schur form A = Q T Q^T,
// where T is quasi-upper-triangular with 1x1 real blocks and 2x2 complex-conjugate blocks.
inline void real_schur_decompose(calx::linalg::Matrix& T, calx::linalg::Matrix& Q) {
  const int nn = static_cast<int>(T.n);
  Q = calx::linalg::Matrix::identity(T.n);
  if (nn <= 1) return;

  reduce_to_hessenberg(T, Q);

  const double eps = std::ldexp(1.0, -52);
  double norm = 0.0;
  for (int i = 0; i < nn; ++i) {
    for (int j = std::max(i - 1, 0); j < nn; ++j) {
      norm += std::fabs(T(static_cast<std::size_t>(i), static_cast<std::size_t>(j)));
    }
  }
  if (norm == 0.0 || !std::isfinite(norm)) return;

  int n_cur = nn - 1;
  double exshift = 0.0;
  int iter = 0;
  int total = 0;
  const int max_total = std::max(120, 60 * nn);

  while (n_cur >= 0) {
    int l = n_cur;
    while (l > 0) {
      double s_test = std::fabs(T(static_cast<std::size_t>(l - 1), static_cast<std::size_t>(l - 1))) +
                      std::fabs(T(static_cast<std::size_t>(l), static_cast<std::size_t>(l)));
      if (s_test == 0.0) s_test = norm;
      if (std::fabs(T(static_cast<std::size_t>(l), static_cast<std::size_t>(l - 1))) <= eps * s_test) {
        T(static_cast<std::size_t>(l), static_cast<std::size_t>(l - 1)) = 0.0;
        break;
      }
      --l;
    }

    if (l == n_cur) {
      // Single 1x1 real block deflated.
      T(static_cast<std::size_t>(n_cur), static_cast<std::size_t>(n_cur)) += exshift;
      --n_cur;
      iter = 0;
    } else if (l == n_cur - 1) {
      // 2x2 block deflated.
      const std::size_t idx0 = static_cast<std::size_t>(n_cur - 1);
      const std::size_t idx1 = static_cast<std::size_t>(n_cur);
      const double w = T(idx1, idx0) * T(idx0, idx1);
      const double p = 0.5 * (T(idx0, idx0) - T(idx1, idx1));
      const double q = p * p + w;
      double z = std::sqrt(std::fabs(q));
      T(idx1, idx1) += exshift;
      T(idx0, idx0) += exshift;

      if (q >= 0.0) {
        // Real pair: triangularize 2x2 block via exact Givens similarity.
        z = (p >= 0.0) ? (p + z) : (p - z);
        const double h_sub = T(idx1, idx0);
        const double r_giv = std::hypot(z, h_sub);
        if (r_giv > 0.0) {
          const double cg = z / r_giv;
          const double sg = h_sub / r_giv;
          for (int j = n_cur - 1; j < nn; ++j) {
            const std::size_t ju = static_cast<std::size_t>(j);
            const double t1 = T(idx0, ju);
            const double t2 = T(idx1, ju);
            T(idx0, ju) = cg * t1 + sg * t2;
            T(idx1, ju) = -sg * t1 + cg * t2;
          }
          for (int i = 0; i <= n_cur; ++i) {
            const std::size_t iu = static_cast<std::size_t>(i);
            const double t1 = T(iu, idx0);
            const double t2 = T(iu, idx1);
            T(iu, idx0) = cg * t1 + sg * t2;
            T(iu, idx1) = -sg * t1 + cg * t2;
          }
          for (int i = 0; i < nn; ++i) {
            const std::size_t iu = static_cast<std::size_t>(i);
            const double t1 = Q(iu, idx0);
            const double t2 = Q(iu, idx1);
            Q(iu, idx0) = cg * t1 + sg * t2;
            Q(iu, idx1) = -sg * t1 + cg * t2;
          }
          T(idx1, idx0) = 0.0;
        }
      }
      n_cur -= 2;
      iter = 0;
    } else {
      // Francis double-shift QR step.
      if (++total > max_total) {
        for (int i = 0; i <= n_cur; ++i) {
          T(static_cast<std::size_t>(i), static_cast<std::size_t>(i)) += exshift;
        }
        break;
      }

      const std::size_t nu = static_cast<std::size_t>(n_cur);
      const std::size_t nm1 = static_cast<std::size_t>(n_cur - 1);
      double x = T(nu, nu);
      double y = T(nm1, nm1);
      double w = T(nu, nm1) * T(nm1, nu);

      if (iter == 10 || iter == 40) {
        // Wilkinson exceptional shift.
        exshift += x;
        for (int i = 0; i <= n_cur; ++i) {
          T(static_cast<std::size_t>(i), static_cast<std::size_t>(i)) -= x;
        }
        const double s_ex = std::fabs(T(nu, nm1)) +
                            std::fabs(T(nm1, static_cast<std::size_t>(n_cur - 2)));
        x = y = 0.75 * s_ex;
        w = -0.4375 * s_ex * s_ex;
      } else if (iter == 20 || iter == 50) {
        // Ad-hoc exceptional shift.
        double s_ex = 0.5 * (y - x);
        s_ex = s_ex * s_ex + w;
        if (s_ex > 0.0) {
          s_ex = std::sqrt(s_ex);
          if (y < x) s_ex = -s_ex;
          const double denom = 0.5 * (y - x) + s_ex;
          if (std::fabs(denom) > 0.0) {
            s_ex = x - w / denom;
            for (int i = 0; i <= n_cur; ++i) {
              T(static_cast<std::size_t>(i), static_cast<std::size_t>(i)) -= s_ex;
            }
            exshift += s_ex;
            x = y = w = 0.964;
          }
        }
      }
      ++iter;

      // Locate starting row m for bulge chase.
      int m = n_cur - 2;
      double p = 0.0, q = 0.0, r = 0.0;
      while (m >= l) {
        const std::size_t mu = static_cast<std::size_t>(m);
        const std::size_t mp1 = static_cast<std::size_t>(m + 1);
        const std::size_t mp2 = static_cast<std::size_t>(m + 2);
        const double z = T(mu, mu);
        const double rm = x - z;
        const double sm = y - z;
        const double h_sub = T(mp1, mu);
        if (std::fabs(h_sub) == 0.0) {
          p = 1.0;
          q = 0.0;
          r = 0.0;
          break;
        }
        p = (rm * sm - w) / h_sub + T(mu, mp1);
        q = T(mp1, mp1) - z - rm - sm;
        r = T(mp2, mp1);
        const double s_scale = std::fabs(p) + std::fabs(q) + std::fabs(r);
        if (s_scale > 0.0) {
          p /= s_scale;
          q /= s_scale;
          r /= s_scale;
        }
        if (m == l) break;
        const std::size_t mm1 = static_cast<std::size_t>(m - 1);
        const double lhs = std::fabs(T(mu, mm1)) * (std::fabs(q) + std::fabs(r));
        const double rhs = eps * (std::fabs(p) * (std::fabs(T(mm1, mm1)) + std::fabs(z) + std::fabs(T(mp1, mp1))));
        if (lhs < rhs) break;
        --m;
      }

      for (int i = m + 2; i <= n_cur; ++i) {
        T(static_cast<std::size_t>(i), static_cast<std::size_t>(i - 2)) = 0.0;
        if (i > m + 2) {
          T(static_cast<std::size_t>(i), static_cast<std::size_t>(i - 3)) = 0.0;
        }
      }

      // Double-shift QR bulge chase on columns m..n_cur-1.
      for (int k = m; k <= n_cur - 1; ++k) {
        const bool notlast = (k != n_cur - 1);
        const std::size_t ku = static_cast<std::size_t>(k);
        const std::size_t kp1 = static_cast<std::size_t>(k + 1);
        const std::size_t kp2 = static_cast<std::size_t>(k + 2);
        double xk = 0.0;
        if (k != m) {
          const std::size_t km1 = static_cast<std::size_t>(k - 1);
          p = T(ku, km1);
          q = T(kp1, km1);
          r = notlast ? T(kp2, km1) : 0.0;
          xk = std::fabs(p) + std::fabs(q) + std::fabs(r);
          if (xk == 0.0) continue;
          p /= xk;
          q /= xk;
          r /= xk;
        }
        double sk = std::sqrt(p * p + q * q + r * r);
        if (p < 0.0) sk = -sk;
        if (sk == 0.0) continue;

        if (k != m) {
          T(ku, static_cast<std::size_t>(k - 1)) = -sk * xk;
        } else if (l != m) {
          T(ku, static_cast<std::size_t>(k - 1)) = -T(ku, static_cast<std::size_t>(k - 1));
        }

        p += sk;
        const double px = p / sk;
        const double py = q / sk;
        const double pz = r / sk;
        q /= p;
        r /= p;

        // Row update on T (columns k .. nn-1).
        for (int j = k; j < nn; ++j) {
          const std::size_t ju = static_cast<std::size_t>(j);
          double val = T(ku, ju) + q * T(kp1, ju);
          if (notlast) {
            val += r * T(kp2, ju);
            T(kp2, ju) -= val * pz;
          }
          T(ku, ju) -= val * px;
          T(kp1, ju) -= val * py;
        }

        // Column update on T (rows 0 .. min(n_cur, k+3)).
        const int i_max = std::min(n_cur, k + 3);
        for (int i = 0; i <= i_max; ++i) {
          const std::size_t iu = static_cast<std::size_t>(i);
          double val = px * T(iu, ku) + py * T(iu, kp1);
          if (notlast) {
            val += pz * T(iu, kp2);
            T(iu, kp2) -= val * r;
          }
          T(iu, ku) -= val;
          T(iu, kp1) -= val * q;
        }

        // Accumulate orthogonal similarity into Q (all rows 0 .. nn-1).
        for (int i = 0; i < nn; ++i) {
          const std::size_t iu = static_cast<std::size_t>(i);
          double val = px * Q(iu, ku) + py * Q(iu, kp1);
          if (notlast) {
            val += pz * Q(iu, kp2);
            Q(iu, kp2) -= val * r;
          }
          Q(iu, ku) -= val;
          Q(iu, kp1) -= val * q;
        }
      }
    }
  }
}

// Compute RG eigen-directions (sorted by descending real eigenvalue) for arbitrary real d x d matrix.
inline std::vector<RGDirection> decompose_rg_jacobian(
    const std::vector<std::vector<double>>& J_in,
    double marginal_tol) {
  const std::size_t d = J_in.size();
  std::vector<RGDirection> dirs;
  if (d == 0) return dirs;

  calx::linalg::Matrix A(d);
  double max_abs = 0.0;
  double max_asym = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) {
      const double v = (j < J_in[i].size()) ? sanitize_finite(J_in[i][j], 0.0) : 0.0;
      A(i, j) = v;
      max_abs = std::max(max_abs, std::fabs(v));
    }
  }
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = i + 1; j < d; ++j) {
      max_asym = std::max(max_asym, std::fabs(A(i, j) - A(j, i)));
    }
  }

  // Case d == 1: exact.
  if (d == 1) {
    RGDirection dir;
    dir.eigenvalue = A(0, 0);
    dir.classification = classify_eigenvalue(dir.eigenvalue, marginal_tol);
    dir.eigenvector = {1.0};
    dirs.push_back(std::move(dir));
    return dirs;
  }

  // Case d == 2: exact closed-form for real and complex-conjugate pairs.
  if (d == 2) {
    const double a00 = A(0, 0), a01 = A(0, 1), a10 = A(1, 0), a11 = A(1, 1);
    const double tr = a00 + a11;
    const double det = a00 * a11 - a01 * a10;
    const double half_diff = 0.5 * (a00 - a11);
    const double disc = half_diff * half_diff + a01 * a10;

    if (disc >= 0.0) {
      const double sq = std::sqrt(disc);
      double l1 = 0.5 * tr + sq;
      double l2 = 0.5 * tr - sq;
      // Preserve relative accuracy of the smaller-magnitude root.
      if (std::fabs(l1) >= std::fabs(l2) && std::fabs(l1) > 0.0) {
        l2 = det / l1;
      } else if (std::fabs(l2) > 0.0) {
        l1 = det / l2;
      }
      if (l1 < l2) std::swap(l1, l2);

      auto eigenvec_2x2 = [&](double lam, int fallback_idx) {
        const double m00 = a00 - lam;
        const double m01 = a01;
        const double m10 = a10;
        const double m11 = a11 - lam;
        const double n0 = m00 * m00 + m01 * m01;
        const double n1 = m10 * m10 + m11 * m11;
        std::vector<double> v(2, 0.0);
        if (n0 >= n1 && n0 > 1e-30) {
          v[0] = -m01;
          v[1] = m00;
        } else if (n1 > 1e-30) {
          v[0] = m11;
          v[1] = -m10;
        } else {
          v[static_cast<std::size_t>(fallback_idx)] = 1.0;
        }
        canonicalize_unit_vector(v);
        return v;
      };

      RGDirection d1;
      d1.eigenvalue = l1;
      d1.classification = classify_eigenvalue(l1, marginal_tol);
      d1.eigenvector = eigenvec_2x2(l1, 0);

      RGDirection d2;
      d2.eigenvalue = l2;
      d2.classification = classify_eigenvalue(l2, marginal_tol);
      d2.eigenvector = eigenvec_2x2(l2, 1);

      dirs.push_back(std::move(d1));
      dirs.push_back(std::move(d2));
      return dirs;
    } else {
      // Complex conjugate pair alpha +- i omega: real part governs RG relevance.
      const double alpha = 0.5 * tr;
      const double omega = std::sqrt(-disc);
      std::vector<double> vr(2, 0.0), vi(2, 0.0);
      if (std::fabs(a01) >= std::fabs(a10) && std::fabs(a01) > 1e-15) {
        vr = {a01, alpha - a00};
        vi = {0.0, omega};
      } else if (std::fabs(a10) > 1e-15) {
        vr = {alpha - a11, a10};
        vi = {omega, 0.0};
      } else {
        vr = {1.0, 0.0};
        vi = {0.0, 1.0};
      }
      canonicalize_unit_vector(vr);
      canonicalize_unit_vector(vi);

      RGDirection d1{alpha, classify_eigenvalue(alpha, marginal_tol), std::move(vr)};
      RGDirection d2{alpha, classify_eigenvalue(alpha, marginal_tol), std::move(vi)};
      dirs.push_back(std::move(d1));
      dirs.push_back(std::move(d2));
      return dirs;
    }
  }

  // Symmetric fast path via calx::linalg::symmetric_eigen.
  if (max_asym <= 1e-12 * (max_abs + 1.0)) {
    calx::linalg::Matrix Asym(d);
    for (std::size_t i = 0; i < d; ++i) {
      for (std::size_t j = 0; j < d; ++j) {
        Asym(i, j) = 0.5 * (A(i, j) + A(j, i));
      }
    }
    const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(Asym);
    dirs.reserve(d);
    for (std::size_t k = d; k-- > 0;) {
      RGDirection dir;
      dir.eigenvalue = sanitize_finite(eig.values[k], 0.0);
      dir.classification = classify_eigenvalue(dir.eigenvalue, marginal_tol);
      dir.eigenvector.resize(d);
      for (std::size_t i = 0; i < d; ++i) dir.eigenvector[i] = eig.vectors(i, k);
      canonicalize_unit_vector(dir.eigenvector);
      dirs.push_back(std::move(dir));
    }
    return dirs;
  }

  // General non-symmetric d >= 3: Real Schur decomposition A = Q T Q^T + back-substitution.
  calx::linalg::Matrix T = A;
  calx::linalg::Matrix Q(d);
  real_schur_decompose(T, Q);

  const double t_eps = std::ldexp(1.0, -52) * std::max(1.0, max_abs);
  const double block_tol = 1e-11 * std::max(1.0, max_abs);

  auto backsolve_real = [&](std::size_t k, double lam) {
    std::vector<double> y(d, 0.0);
    y[k] = 1.0;
    for (int ii = static_cast<int>(k) - 1; ii >= 0; --ii) {
      const std::size_t i = static_cast<std::size_t>(ii);
      const bool is_2x2_bottom = (i > 0 && std::fabs(T(i, i - 1)) > block_tol);
      if (!is_2x2_bottom) {
        double rhs = 0.0;
        for (std::size_t j = i + 1; j <= k; ++j) rhs += T(i, j) * y[j];
        double diag = T(i, i) - lam;
        if (std::fabs(diag) < t_eps) diag = (diag >= 0.0) ? t_eps : -t_eps;
        y[i] = -rhs / diag;
      } else {
        const std::size_t im1 = i - 1;
        double rhs1 = 0.0;
        double rhs2 = 0.0;
        for (std::size_t j = i + 1; j <= k; ++j) {
          rhs1 += T(im1, j) * y[j];
          rhs2 += T(i, j) * y[j];
        }
        const double c00 = T(im1, im1) - lam;
        const double c01 = T(im1, i);
        const double c10 = T(i, im1);
        const double c11 = T(i, i) - lam;
        double det2 = c00 * c11 - c01 * c10;
        if (std::fabs(det2) < t_eps * t_eps) det2 = (det2 >= 0.0) ? (t_eps * t_eps) : -(t_eps * t_eps);
        y[im1] = (-rhs1 * c11 + rhs2 * c01) / det2;
        y[i] = (-c00 * rhs2 + c10 * rhs1) / det2;
        --ii;
      }
      double max_y = 0.0;
      for (std::size_t j = 0; j <= k; ++j) max_y = std::max(max_y, std::fabs(y[j]));
      if (max_y > 1e8 && std::isfinite(max_y)) {
        const double inv_s = 1.0 / max_y;
        for (std::size_t j = 0; j <= k; ++j) y[j] *= inv_s;
      }
    }
    std::vector<double> v(d, 0.0);
    for (std::size_t r = 0; r < d; ++r) {
      double acc = 0.0;
      for (std::size_t j = 0; j <= k; ++j) acc += Q(r, j) * y[j];
      v[r] = sanitize_finite(acc, 0.0);
    }
    canonicalize_unit_vector(v);
    return v;
  };

  // Walk Schur blocks top-to-bottom.
  std::size_t idx = 0;
  while (idx < d) {
    const bool has_2x2 = (idx + 1 < d && std::fabs(T(idx + 1, idx)) > block_tol);
    if (!has_2x2) {
      const double lam = sanitize_finite(T(idx, idx), 0.0);
      RGDirection dir;
      dir.eigenvalue = lam;
      dir.classification = classify_eigenvalue(lam, marginal_tol);
      dir.eigenvector = backsolve_real(idx, lam);
      dirs.push_back(std::move(dir));
      idx += 1;
    } else {
      const double a00 = T(idx, idx);
      const double a01 = T(idx, idx + 1);
      const double a10 = T(idx + 1, idx);
      const double a11 = T(idx + 1, idx + 1);
      const double tr = a00 + a11;
      const double half_diff = 0.5 * (a00 - a11);
      const double disc = half_diff * half_diff + a01 * a10;

      if (disc >= 0.0) {
        const double sq = std::sqrt(disc);
        const double l1 = 0.5 * tr + sq;
        const double l2 = 0.5 * tr - sq;
        std::vector<double> v1(d, 0.0), v2(d, 0.0);
        for (std::size_t r = 0; r < d; ++r) {
          v1[r] = Q(r, idx);
          v2[r] = Q(r, idx + 1);
        }
        canonicalize_unit_vector(v1);
        canonicalize_unit_vector(v2);
        dirs.push_back({l1, classify_eigenvalue(l1, marginal_tol), std::move(v1)});
        dirs.push_back({l2, classify_eigenvalue(l2, marginal_tol), std::move(v2)});
      } else {
        // Complex conjugate pair alpha +- i omega.
        const double alpha = 0.5 * tr;
        const double omega = std::sqrt(-disc);
        // Solve complex upper quasi-triangular system (T - (alpha + i omega)I)(yr + i yi) = 0
        // on indices 0 .. idx+1 for accurate real & imaginary invariant directions.
        std::vector<double> yr(d, 0.0), yi(d, 0.0);
        if (std::fabs(a01) >= std::fabs(a10)) {
          yr[idx] = a01;
          yi[idx] = 0.0;
          yr[idx + 1] = alpha - a00;
          yi[idx + 1] = omega;
        } else {
          yr[idx] = alpha - a11;
          yi[idx] = omega;
          yr[idx + 1] = a10;
          yi[idx + 1] = 0.0;
        }
        for (int ii = static_cast<int>(idx) - 1; ii >= 0; --ii) {
          const std::size_t i = static_cast<std::size_t>(ii);
          const bool is_2x2_bot = (i > 0 && std::fabs(T(i, i - 1)) > block_tol);
          if (!is_2x2_bot) {
            double rr = 0.0, ri = 0.0;
            for (std::size_t j = i + 1; j <= idx + 1; ++j) {
              rr += T(i, j) * yr[j];
              ri += T(i, j) * yi[j];
            }
            const double dr = T(i, i) - alpha;
            const double di = -omega;
            const double denom = std::max(t_eps * t_eps, dr * dr + di * di);
            yr[i] = (-rr * dr - ri * di) / denom;
            yi[i] = (-ri * dr + rr * di) / denom;
          } else {
            // Fall back cleanly to Schur basis for nested complex blocks.
            yr[i - 1] = 0.0;
            yi[i - 1] = 0.0;
            yr[i] = 0.0;
            yi[i] = 0.0;
            --ii;
          }
        }
        std::vector<double> vr(d, 0.0), vi(d, 0.0);
        for (std::size_t r = 0; r < d; ++r) {
          double acc_r = 0.0, acc_i = 0.0;
          for (std::size_t j = 0; j <= idx + 1; ++j) {
            acc_r += Q(r, j) * yr[j];
            acc_i += Q(r, j) * yi[j];
          }
          vr[r] = sanitize_finite(acc_r, 0.0);
          vi[r] = sanitize_finite(acc_i, 0.0);
        }
        canonicalize_unit_vector(vr);
        canonicalize_unit_vector(vi);
        dirs.push_back({alpha, classify_eigenvalue(alpha, marginal_tol), std::move(vr)});
        dirs.push_back({alpha, classify_eigenvalue(alpha, marginal_tol), std::move(vi)});
      }
      idx += 2;
    }
  }

  std::sort(dirs.begin(), dirs.end(), [](const RGDirection& a, const RGDirection& b) {
    if (std::fabs(a.eigenvalue - b.eigenvalue) > 1e-14) return a.eigenvalue > b.eigenvalue;
    return a.eigenvector < b.eigenvector;
  });
  return dirs;
}

// Matrix exponential exp(M) via scaling-and-squaring with 12-term Taylor series (clean, small d).
inline std::vector<std::vector<double>> matrix_exp_small(const std::vector<std::vector<double>>& M) {
  const std::size_t d = M.size();
  std::vector<std::vector<double>> I_mat = make_zero_matrix(d, d);
  for (std::size_t i = 0; i < d; ++i) I_mat[i][i] = 1.0;
  if (d == 0) return I_mat;

  calx::linalg::Matrix A(d);
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) {
      A(i, j) = sanitize_finite(M[i][j], 0.0);
    }
  }
  const double n1 = calx::linalg::norm1(A);
  if (!std::isfinite(n1) || n1 == 0.0) return I_mat;

  int squarings = 0;
  double scale = 1.0;
  while (n1 * scale > 0.5 && squarings < 30) {
    scale *= 0.5;
    ++squarings;
  }
  const calx::linalg::Matrix As = scale * A;

  calx::linalg::Matrix res = calx::linalg::Matrix::identity(d);
  calx::linalg::Matrix term = calx::linalg::Matrix::identity(d);
  for (int k = 1; k <= 18; ++k) {
    term = (1.0 / static_cast<double>(k)) * (term * As);
    res = res + term;
    if (calx::linalg::norm1(term) < 1e-16 * std::max(1.0, calx::linalg::norm1(res))) break;
  }
  for (int s = 0; s < squarings; ++s) {
    res = res * res;
  }

  std::vector<std::vector<double>> out = make_zero_matrix(d, d);
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) {
      out[i][j] = sanitize_finite(res(i, j), 0.0);
    }
  }
  return out;
}

}  // namespace detail

// ============================================================================
// (A) Laplacian Renormalization Group (LRG) for Complex Networks
// ============================================================================

inline std::vector<std::vector<double>> build_graph_laplacian(
    const std::vector<std::vector<double>>& adj) {
  std::vector<std::vector<double>> clean_adj;
  const calx::linalg::Matrix L_mat = detail::build_sanitized_laplacian_matrix(adj, clean_adj);
  const std::size_t n = L_mat.n;
  std::vector<std::vector<double>> L = detail::make_zero_matrix(n, n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      L[i][j] = L_mat(i, j);
    }
  }
  return L;
}

inline std::vector<std::vector<double>> heat_kernel(
    const std::vector<std::vector<double>>& adj,
    double tau) {
  std::vector<std::vector<double>> clean_adj;
  const calx::linalg::Matrix L_mat = detail::build_sanitized_laplacian_matrix(adj, clean_adj);
  const std::size_t n = L_mat.n;
  if (n == 0) return {};

  const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(L_mat);
  std::vector<double> evals(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    evals[i] = std::max(0.0, detail::sanitize_finite(eig.values[i], 0.0));
  }
  const calx::linalg::Matrix K_mat = detail::heat_kernel_from_eigen(eig, evals, tau);

  std::vector<std::vector<double>> K = detail::make_zero_matrix(n, n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      K[i][j] = detail::sanitize_finite(K_mat(i, j), 0.0);
    }
  }
  return K;
}

inline double heat_kernel_semigroup_error(
    const std::vector<std::vector<double>>& adj,
    double tau1,
    double tau2) {
  std::vector<std::vector<double>> clean_adj;
  const calx::linalg::Matrix L_mat = detail::build_sanitized_laplacian_matrix(adj, clean_adj);
  const std::size_t n = L_mat.n;
  if (n == 0) return 0.0;

  const double t1 = detail::sanitize_nonneg(tau1);
  const double t2 = detail::sanitize_nonneg(tau2);
  const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(L_mat);
  std::vector<double> evals(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    evals[i] = std::max(0.0, detail::sanitize_finite(eig.values[i], 0.0));
  }
  const calx::linalg::Matrix K1 = detail::heat_kernel_from_eigen(eig, evals, t1);
  const calx::linalg::Matrix K2 = detail::heat_kernel_from_eigen(eig, evals, t2);
  const calx::linalg::Matrix K12 = detail::heat_kernel_from_eigen(eig, evals, t1 + t2);
  const calx::linalg::Matrix prod = K1 * K2;

  double err_sq = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      const double diff = prod(i, j) - K12(i, j);
      err_sq += diff * diff;
    }
  }
  return detail::sanitize_finite(std::sqrt(err_sq), 0.0);
}

inline LRGReport analyze_laplacian_rg(
    const std::vector<std::vector<double>>& adj,
    const LRGOptions& options = LRGOptions{}) {
  LRGReport report;
  const std::size_t n = adj.size();
  report.n_nodes = static_cast<int>(n);
  if (n == 0) return report;

  std::vector<std::vector<double>> clean_adj;
  const calx::linalg::Matrix L_mat = detail::build_sanitized_laplacian_matrix(adj, clean_adj);
  const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(L_mat);

  std::vector<double> evals(n, 0.0);
  double lambda_min_pos = std::numeric_limits<double>::infinity();
  double lambda_max = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    evals[i] = std::max(0.0, detail::sanitize_finite(eig.values[i], 0.0));
    if (evals[i] > 1e-11) {
      lambda_min_pos = std::min(lambda_min_pos, evals[i]);
    }
    lambda_max = std::max(lambda_max, evals[i]);
  }
  const double orig_fiedler = (n >= 2) ? evals[1] : 0.0;

  // Build sanitized, strictly positive, sorted tau grid.
  std::vector<double> taus;
  for (double t : options.tau_grid) {
    if (std::isfinite(t) && t > 0.0) taus.push_back(t);
  }
  if (!taus.empty()) {
    std::sort(taus.begin(), taus.end());
    std::vector<double> dedup;
    dedup.reserve(taus.size());
    for (double t : taus) {
      if (dedup.empty() || std::fabs(t - dedup.back()) > 1e-14 * std::max(1.0, t)) {
        dedup.push_back(t);
      }
    }
    taus = std::move(dedup);
  } else {
    double tau_lo = 1e-3;
    double tau_hi = 1e3;
    if (lambda_max > 1e-11 && std::isfinite(lambda_min_pos)) {
      tau_lo = std::min(1e-3, 0.02 / lambda_max);
      tau_hi = std::max(1e2, 40.0 / lambda_min_pos);
    } else {
      tau_lo = 1e-2;
      tau_hi = 1e2;
    }
    const int n_pts = 61;
    taus.reserve(static_cast<std::size_t>(n_pts));
    const double log_lo = std::log(tau_lo);
    const double log_hi = std::log(tau_hi);
    for (int k = 0; k < n_pts; ++k) {
      const double frac = static_cast<double>(k) / static_cast<double>(n_pts - 1);
      taus.push_back(std::exp(log_lo + frac * (log_hi - log_lo)));
    }
  }

  // Evaluate LRG flow across tau grid.
  report.flow.reserve(taus.size());
  double best_c = -1.0;
  double best_tau = taus[0];

  for (double tau : taus) {
    const detail::SpectralThermo thermo = detail::compute_spectral_thermo(evals, tau);
    const calx::linalg::Matrix K_tau = detail::heat_kernel_from_eigen(eig, evals, tau);
    const std::vector<int> labels_tau =
        detail::cluster_kadanoff_metanodes(K_tau, options.cluster_quantile, 0);
    int n_meta = 0;
    for (int lbl : labels_tau) n_meta = std::max(n_meta, lbl + 1);

    double coarse_fiedler = 0.0;
    if (n_meta <= 1) {
      coarse_fiedler = 0.0;
    } else if (n_meta == static_cast<int>(n)) {
      coarse_fiedler = orig_fiedler;
    } else {
      std::vector<std::vector<double>> lp_tmp, ap_tmp;
      calx::linalg::Matrix lp_mat;
      detail::build_galerkin_renormalized_operators(L_mat, labels_tau, n_meta, lp_tmp, ap_tmp, lp_mat);
      coarse_fiedler = detail::compute_fiedler_value(lp_mat);
    }

    LRGScalePoint pt;
    pt.tau = tau;
    pt.spectral_entropy = thermo.spectral_entropy;
    pt.specific_heat = thermo.specific_heat;
    pt.effective_rank = thermo.effective_rank;
    pt.n_metanodes = n_meta;
    pt.fiedler_lambda2 = coarse_fiedler;
    report.flow.push_back(pt);

    if (pt.specific_heat > best_c) {
      best_c = pt.specific_heat;
      best_tau = tau;
    }
  }

  report.max_specific_heat = std::max(0.0, best_c);
  report.characteristic_tau = best_tau;

  // Scale-invariance index: plateau flatness score of C(tau) across a decade of tau.
  // Score(W) = (mean_C / max_C) / (1 + std_C / mean_C) in [0, 1], maximized over windows
  // spanning at least one logarithmic decade (ln(10)).
  if (report.max_specific_heat > 1e-12 && report.flow.size() >= 3) {
    const double ln10 = std::log(10.0);
    double best_score = 0.0;
    bool found_decade = false;
    const std::size_t m_pts = report.flow.size();

    for (std::size_t a = 0; a < m_pts; ++a) {
      const double log_a = std::log(report.flow[a].tau);
      std::size_t b = a + 2;
      while (b < m_pts && (std::log(report.flow[b].tau) - log_a) < ln10) {
        ++b;
      }
      if (b >= m_pts) break;
      found_decade = true;
      const std::size_t cnt = b - a + 1;
      double sum_c = 0.0;
      for (std::size_t k = a; k <= b; ++k) sum_c += report.flow[k].specific_heat;
      const double mean_c = sum_c / static_cast<double>(cnt);
      if (mean_c <= 1e-12 * report.max_specific_heat) continue;
      double var_c = 0.0;
      for (std::size_t k = a; k <= b; ++k) {
        const double diff = report.flow[k].specific_heat - mean_c;
        var_c += diff * diff;
      }
      const double std_c = std::sqrt(var_c / static_cast<double>(cnt));
      const double cv = std_c / mean_c;
      const double score = (mean_c / report.max_specific_heat) / (1.0 + cv);
      best_score = std::max(best_score, score);
    }

    if (!found_decade) {
      double sum_c = 0.0;
      for (const auto& pt : report.flow) sum_c += pt.specific_heat;
      const double mean_c = sum_c / static_cast<double>(m_pts);
      if (mean_c > 1e-12 * report.max_specific_heat) {
        double var_c = 0.0;
        for (const auto& pt : report.flow) {
          const double diff = pt.specific_heat - mean_c;
          var_c += diff * diff;
        }
        const double cv = std::sqrt(var_c / static_cast<double>(m_pts)) / mean_c;
        best_score = (mean_c / report.max_specific_heat) / (1.0 + cv);
      }
    }
    report.scale_invariance_index = std::clamp(best_score, 0.0, 1.0);
  } else {
    report.scale_invariance_index = 0.0;
  }

  // Exact heat-kernel semigroup composition error at tau* = 0.4 tau* + 0.6 tau*.
  const double tau_ref = (report.characteristic_tau > 0.0) ? report.characteristic_tau : 1.0;
  const calx::linalg::Matrix K1 = detail::heat_kernel_from_eigen(eig, evals, 0.4 * tau_ref);
  const calx::linalg::Matrix K2 = detail::heat_kernel_from_eigen(eig, evals, 0.6 * tau_ref);
  const calx::linalg::Matrix K_star = detail::heat_kernel_from_eigen(eig, evals, tau_ref);
  const calx::linalg::Matrix K_comp = K1 * K2;
  double semi_err_sq = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      const double diff = K_comp(i, j) - K_star(i, j);
      semi_err_sq += diff * diff;
    }
  }
  report.semigroup_composition_error = detail::sanitize_finite(std::sqrt(semi_err_sq), 0.0);

  // Kadanoff metanode clustering and exact Galerkin renormalized operators at tau*.
  report.coarse_labels =
      detail::cluster_kadanoff_metanodes(K_star, options.cluster_quantile, options.target_supernodes);
  int n_meta_star = 0;
  for (int lbl : report.coarse_labels) n_meta_star = std::max(n_meta_star, lbl + 1);
  calx::linalg::Matrix L_prime_mat;
  detail::build_galerkin_renormalized_operators(
      L_mat, report.coarse_labels, n_meta_star,
      report.renormalized_laplacian, report.renormalized_adj, L_prime_mat);

  return report;
}

// ============================================================================
// (B) Wilsonian Dynamical RG Flow, Fixed Points & Universality Classification
// ============================================================================

inline FixedPointReport analyze_rg_fixed_point(
    const std::function<std::vector<double>(const std::vector<double>&)>& beta_fn,
    const std::vector<double>& initial_guess,
    double marginal_tol = 1e-3,
    double step_h = 1e-5,
    int max_iter = 80) {
  FixedPointReport report;
  const std::size_t d = initial_guess.size();
  if (d == 0 || !beta_fn) return report;

  const double m_tol = (std::isfinite(marginal_tol) && marginal_tol >= 0.0) ? marginal_tol : 1e-3;
  const double h_base = (std::isfinite(step_h) && step_h > 1e-12 && step_h < 1.0) ? step_h : 1e-5;
  const int iter_cap = std::clamp(max_iter, 1, 1000);

  std::vector<double> x(d, 0.0);
  for (std::size_t i = 0; i < d; ++i) x[i] = detail::sanitize_finite(initial_guess[i], 0.0);

  auto eval_beta = [&](const std::vector<double>& pt, std::vector<double>& out) -> bool {
    out = beta_fn(pt);
    if (out.size() != d) return false;
    for (double v : out) {
      if (!std::isfinite(v)) return false;
    }
    return true;
  };

  auto compute_jacobian = [&](const std::vector<double>& pt,
                              const std::vector<double>& f0) -> std::vector<std::vector<double>> {
    std::vector<std::vector<double>> J = detail::make_zero_matrix(d, d);
    std::vector<double> xp = pt;
    std::vector<double> xm = pt;
    std::vector<double> fp, fm;
    for (std::size_t j = 0; j < d; ++j) {
      const double hj = h_base * std::max(1.0, std::fabs(pt[j]));
      xp[j] = pt[j] + hj;
      xm[j] = pt[j] - hj;
      const bool ok_p = eval_beta(xp, fp);
      const bool ok_m = eval_beta(xm, fm);
      if (ok_p && ok_m) {
        const double inv_2h = 1.0 / (2.0 * hj);
        for (std::size_t i = 0; i < d; ++i) {
          J[i][j] = detail::sanitize_finite((fp[i] - fm[i]) * inv_2h, 0.0);
        }
      } else if (ok_p) {
        const double inv_h = 1.0 / hj;
        for (std::size_t i = 0; i < d; ++i) {
          J[i][j] = detail::sanitize_finite((fp[i] - f0[i]) * inv_h, 0.0);
        }
      } else if (ok_m) {
        const double inv_h = 1.0 / hj;
        for (std::size_t i = 0; i < d; ++i) {
          J[i][j] = detail::sanitize_finite((f0[i] - fm[i]) * inv_h, 0.0);
        }
      }
      xp[j] = pt[j];
      xm[j] = pt[j];
    }
    return J;
  };

  std::vector<double> f;
  if (!eval_beta(x, f)) {
    report.fixed_point = x;
    report.stability_jacobian = detail::make_zero_matrix(d, d);
    return report;
  }

  double f_norm = detail::vec_norm2(f);
  const double res_tol = 1e-11;
  int iters = 0;
  bool converged = (f_norm <= res_tol);

  while (!converged && iters < iter_cap) {
    ++iters;
    const std::vector<std::vector<double>> J = compute_jacobian(x, f);
    std::vector<double> neg_f(d, 0.0);
    for (std::size_t i = 0; i < d; ++i) neg_f[i] = -f[i];

    std::vector<double> step(d, 0.0);
    bool solved = detail::solve_linear_system(J, neg_f, step);
    if (!solved) {
      const double reg = std::max(1e-12, 1e-8 * std::min(1.0, f_norm));
      solved = detail::solve_damped_normal(J, neg_f, reg, step);
    }
    if (!solved) break;

    const double step_norm = detail::vec_norm2(step);
    if (!std::isfinite(step_norm) || step_norm == 0.0) break;

    // Armijo backtracking line search.
    double alpha = 1.0;
    bool accepted = false;
    double best_cand_norm = std::numeric_limits<double>::infinity();
    std::vector<double> best_cand_x = x;
    std::vector<double> best_cand_f = f;

    for (int ls = 0; ls < 16; ++ls) {
      std::vector<double> x_cand(d, 0.0);
      for (std::size_t i = 0; i < d; ++i) x_cand[i] = x[i] + alpha * step[i];
      std::vector<double> f_cand;
      if (eval_beta(x_cand, f_cand)) {
        const double cand_norm = detail::vec_norm2(f_cand);
        if (cand_norm < best_cand_norm) {
          best_cand_norm = cand_norm;
          best_cand_x = x_cand;
          best_cand_f = f_cand;
        }
        if (cand_norm <= (1.0 - 1e-4 * alpha) * f_norm || cand_norm <= res_tol) {
          x = std::move(x_cand);
          f = std::move(f_cand);
          f_norm = cand_norm;
          accepted = true;
          break;
        }
      }
      alpha *= 0.5;
    }

    if (!accepted) {
      if (best_cand_norm < f_norm) {
        x = std::move(best_cand_x);
        f = std::move(best_cand_f);
        f_norm = best_cand_norm;
      } else {
        break;
      }
    }

    if (f_norm <= res_tol ||
        (alpha * step_norm <= 1e-13 * (1.0 + detail::vec_norm2(x)) && f_norm <= 1e-9)) {
      converged = true;
      break;
    }
  }

  report.converged = converged;
  report.iterations = iters;
  report.residual_norm = detail::sanitize_finite(f_norm, 0.0);
  report.fixed_point = x;
  report.stability_jacobian = compute_jacobian(x, f);
  report.directions = detail::decompose_rg_jacobian(report.stability_jacobian, m_tol);

  double max_rel_eig = 0.0;
  for (const auto& dir : report.directions) {
    if (dir.classification == CouplingClass::Relevant) {
      ++report.n_relevant;
      max_rel_eig = std::max(max_rel_eig, dir.eigenvalue);
    } else if (dir.classification == CouplingClass::Marginal) {
      ++report.n_marginal;
    } else {
      ++report.n_irrelevant;
    }
  }
  report.correlation_exponent_nu = (report.n_relevant > 0 && max_rel_eig > 0.0) ? (1.0 / max_rel_eig) : 0.0;
  return report;
}

// ----------------------------------------------------------------------------
// Analytical Benchmark 1: 1D Ising Exact Kadanoff Decimation (b = 2)
//   K' = (1/2) ln cosh(2K)
// ----------------------------------------------------------------------------

inline double ising1d_decimation_step(double K) {
  if (!std::isfinite(K)) return 0.0;
  const double ak = std::fabs(K);
  if (ak == 0.0) return 0.0;
  if (ak <= 10.0) {
    // Exact cancellation-free identity: cosh(2K) = 1 + 2 sinh^2(K).
    const double s = std::sinh(ak);
    return 0.5 * std::log1p(2.0 * s * s);
  }
  // Exact overflow-free asymptotic form: (1/2) ln cosh(2K) = |K| - (ln 2)/2 + (1/2) ln(1 + e^{-4|K|}).
  return ak - 0.5 * std::numbers::ln2 + 0.5 * std::log1p(std::exp(-4.0 * ak));
}

inline Ising1DRGResult run_ising1d_decimation(double K0, int steps = 20) {
  Ising1DRGResult res;
  const double k_init = detail::sanitize_nonneg(K0);
  const int n_steps = std::clamp(steps, 0, 10000);
  res.initial_k = k_init;
  res.trajectory.reserve(static_cast<std::size_t>(n_steps + 1));
  res.free_energy_shift.reserve(static_cast<std::size_t>(n_steps));

  double k_cur = k_init;
  res.trajectory.push_back(k_cur);
  res.monotone_decreasing = true;

  for (int s = 0; s < n_steps; ++s) {
    const double k_next = ising1d_decimation_step(k_cur);
    // Exact Kadanoff additive free-energy shift g(K) = ln(2 * sqrt(cosh(2K))) = ln 2 + K'.
    res.free_energy_shift.push_back(std::numbers::ln2 + k_next);
    if (k_next > k_cur + 1e-15) res.monotone_decreasing = false;
    k_cur = k_next;
    res.trajectory.push_back(k_cur);
  }
  res.final_k = k_cur;
  return res;
}

inline std::vector<double> ising1d_beta(const std::vector<double>& u) {
  if (u.empty()) return {};
  const double k = detail::sanitize_finite(u[0], 0.0);
  return {(ising1d_decimation_step(k) - k) / std::numbers::ln2};
}

// ----------------------------------------------------------------------------
// Analytical Benchmark 2: Wilson-Fisher phi^4 One-Loop epsilon-Expansion
//   beta_r = 2r + g / (1 + r)
//   beta_g = eps * g - (3/2) * g^2
// ----------------------------------------------------------------------------

inline std::vector<double> wilson_fisher_beta(const std::vector<double>& u, double epsilon = 0.5) {
  if (u.size() < 2) return std::vector<double>(u.size(), 0.0);
  const double r = detail::sanitize_finite(u[0], 0.0);
  const double g = detail::sanitize_finite(u[1], 0.0);
  const double eps = detail::sanitize_finite(epsilon, 0.5);
  double denom = 1.0 + r;
  if (std::fabs(denom) < 1e-9) {
    denom = (denom >= 0.0) ? 1e-9 : -1e-9;
  }
  const double br = 2.0 * r + g / denom;
  const double bg = eps * g - 1.5 * g * g;
  return {detail::sanitize_finite(br, 0.0), detail::sanitize_finite(bg, 0.0)};
}

inline std::function<std::vector<double>(const std::vector<double>&)> make_wilson_fisher_beta(
    double epsilon = 0.5) {
  const double eps = detail::sanitize_finite(epsilon, 0.5);
  return [eps](const std::vector<double>& u) { return wilson_fisher_beta(u, eps); };
}

inline FixedPointReport analyze_wilson_fisher_fixed_point(
    double epsilon,
    const std::vector<double>& initial_guess,
    double marginal_tol = 1e-3) {
  return analyze_rg_fixed_point(make_wilson_fisher_beta(epsilon), initial_guess, marginal_tol);
}

// ----------------------------------------------------------------------------
// Empirical Multi-Scale Coupling Flow Estimator
// ----------------------------------------------------------------------------

inline EmpiricalRGFlowReport estimate_empirical_rg_flow(
    const std::vector<double>& scales,
    const std::vector<std::vector<double>>& couplings_by_scale,
    double marginal_tol = 0.05) {
  EmpiricalRGFlowReport report;
  const double m_tol = (std::isfinite(marginal_tol) && marginal_tol >= 0.0) ? marginal_tol : 0.05;
  const std::size_t raw_n = std::min(scales.size(), couplings_by_scale.size());
  if (raw_n == 0) return report;

  // Pair positive finite scales with their coupling vectors and sort ascending by scale.
  struct ScaleSample {
    double log_b;
    std::vector<double> theta;
  };
  std::size_t d = 0;
  std::vector<ScaleSample> raw_samples;
  raw_samples.reserve(raw_n);
  for (std::size_t s = 0; s < raw_n; ++s) {
    if (!std::isfinite(scales[s]) || scales[s] <= 0.0) continue;
    d = std::max(d, couplings_by_scale[s].size());
    raw_samples.push_back({std::log(scales[s]), couplings_by_scale[s]});
  }
  if (raw_samples.empty() || d == 0) return report;

  std::sort(raw_samples.begin(), raw_samples.end(), [](const ScaleSample& a, const ScaleSample& b) {
    return a.log_b < b.log_b;
  });

  // Sanitize dimensions/entries and deduplicate identical log-scales.
  std::vector<ScaleSample> samples;
  samples.reserve(raw_samples.size());
  for (auto& sm : raw_samples) {
    sm.theta.resize(d, 0.0);
    for (double& v : sm.theta) v = detail::sanitize_finite(v, 0.0);
    if (samples.empty() || (sm.log_b - samples.back().log_b) > 1e-12) {
      samples.push_back(std::move(sm));
    }
  }

  const std::size_t S = samples.size();
  report.n_scales = static_cast<int>(S);
  report.n_couplings = static_cast<int>(d);
  report.log_scales.resize(S);
  for (std::size_t s = 0; s < S; ++s) report.log_scales[s] = samples[s].log_b;

  report.mean_beta.assign(d, 0.0);
  report.scaling_exponents.assign(d, 0.0);
  report.classifications.assign(d, CouplingClass::Marginal);
  report.scale_migration_jacobian = detail::make_zero_matrix(d, d);
  for (std::size_t i = 0; i < d; ++i) report.scale_migration_jacobian[i][i] = 1.0;

  if (S < 2) {
    report.n_marginal = static_cast<int>(d);
    report.jacobian_directions =
        detail::decompose_rg_jacobian(detail::make_zero_matrix(d, d), m_tol);
    return report;
  }

  // Discrete log-scale beta functions: beta_hat_i(s) = (theta_i(s+1) - theta_i(s)) / (ell(s+1) - ell(s)).
  const std::size_t n_steps = S - 1;
  report.discrete_beta.assign(n_steps, std::vector<double>(d, 0.0));
  for (std::size_t s = 0; s < n_steps; ++s) {
    const double d_ell = samples[s + 1].log_b - samples[s].log_b;
    for (std::size_t i = 0; i < d; ++i) {
      const double b_val = (samples[s + 1].theta[i] - samples[s].theta[i]) / d_ell;
      report.discrete_beta[s][i] = detail::sanitize_finite(b_val, 0.0);
      report.mean_beta[i] += report.discrete_beta[s][i];
    }
  }
  for (std::size_t i = 0; i < d; ++i) {
    report.mean_beta[i] /= static_cast<double>(n_steps);
  }

  // Fit per-coupling scaling exponents y_i = d ln|theta_i| / d ln b (or linear beta/theta fallback).
  double mean_ell = 0.0;
  for (std::size_t s = 0; s < S; ++s) mean_ell += samples[s].log_b;
  mean_ell /= static_cast<double>(S);
  double var_ell = 0.0;
  for (std::size_t s = 0; s < S; ++s) {
    const double dl = samples[s].log_b - mean_ell;
    var_ell += dl * dl;
  }

  for (std::size_t i = 0; i < d; ++i) {
    bool all_pos = true;
    bool all_neg = true;
    double max_abs_t = 0.0;
    for (std::size_t s = 0; s < S; ++s) {
      const double val = samples[s].theta[i];
      max_abs_t = std::max(max_abs_t, std::fabs(val));
      if (val <= 1e-12) all_pos = false;
      if (val >= -1e-12) all_neg = false;
    }

    double y_est = 0.0;
    if (max_abs_t <= 1e-14 || var_ell <= 1e-24) {
      y_est = 0.0;
    } else if (all_pos || all_neg) {
      double mean_lt = 0.0;
      std::vector<double> lt(S, 0.0);
      for (std::size_t s = 0; s < S; ++s) {
        lt[s] = std::log(std::fabs(samples[s].theta[i]));
        mean_lt += lt[s];
      }
      mean_lt /= static_cast<double>(S);
      double cov = 0.0;
      for (std::size_t s = 0; s < S; ++s) {
        cov += (samples[s].log_b - mean_ell) * (lt[s] - mean_lt);
      }
      y_est = detail::sanitize_finite(cov / var_ell, 0.0);
    } else {
      // Sign-changing or zero-crossing coupling: fit beta_i = y_i * theta_mid_i via OLS.
      double num = 0.0;
      double den = 0.0;
      for (std::size_t s = 0; s < n_steps; ++s) {
        const double t_mid = 0.5 * (samples[s].theta[i] + samples[s + 1].theta[i]);
        num += t_mid * report.discrete_beta[s][i];
        den += t_mid * t_mid;
      }
      y_est = (den > 1e-24) ? detail::sanitize_finite(num / den, 0.0) : 0.0;
    }

    report.scaling_exponents[i] = y_est;
    const CouplingClass cls = detail::classify_eigenvalue(y_est, m_tol);
    report.classifications[i] = cls;
    if (cls == CouplingClass::Relevant) {
      ++report.n_relevant;
    } else if (cls == CouplingClass::Marginal) {
      ++report.n_marginal;
    } else {
      ++report.n_irrelevant;
    }
  }

  // Construct scale-migration Jacobian T_{ell_0 -> ell_{S-1}} and infinitesimal generator G.
  const double total_d_ell = samples.back().log_b - samples.front().log_b;
  std::vector<std::vector<double>> G_mat = detail::make_zero_matrix(d, d);

  // Measure diagonal power-law reconstruction residual across all samples.
  double diag_err_sq = 0.0;
  double data_norm_sq = 0.0;
  for (std::size_t s = 0; s < S; ++s) {
    const double dl = samples[s].log_b - samples[0].log_b;
    for (std::size_t i = 0; i < d; ++i) {
      const double y_clamped = std::clamp(report.scaling_exponents[i] * dl, -60.0, 60.0);
      const double pred = samples[0].theta[i] * std::exp(y_clamped);
      const double err = samples[s].theta[i] - pred;
      diag_err_sq += err * err;
      data_norm_sq += samples[s].theta[i] * samples[s].theta[i];
    }
  }
  const double diag_rel_err = (data_norm_sq > 1e-24) ? std::sqrt(diag_err_sq / data_norm_sq) : 0.0;

  if (n_steps < d || diag_rel_err < 1e-5) {
    // Diagonal scaling generator is exact (or system is underdetermined for dense d x d).
    for (std::size_t i = 0; i < d; ++i) {
      G_mat[i][i] = report.scaling_exponents[i];
      const double arg = std::clamp(report.scaling_exponents[i] * total_d_ell, -60.0, 60.0);
      report.scale_migration_jacobian[i][i] = std::exp(arg);
    }
  } else {
    // Fit coupled d x d generator G solving beta(s) ~= G * theta_mid(s) with mild ridge regularization.
    std::vector<std::vector<double>> X_mid(n_steps, std::vector<double>(d, 0.0));
    for (std::size_t s = 0; s < n_steps; ++s) {
      for (std::size_t j = 0; j < d; ++j) {
        X_mid[s][j] = 0.5 * (samples[s].theta[j] + samples[s + 1].theta[j]);
      }
    }
    bool all_ok = true;
    for (std::size_t i = 0; i < d; ++i) {
      std::vector<double> rhs(n_steps, 0.0);
      for (std::size_t s = 0; s < n_steps; ++s) rhs[s] = report.discrete_beta[s][i];
      std::vector<double> row_g;
      if (detail::solve_damped_normal(X_mid, rhs, 1e-8, row_g)) {
        G_mat[i] = std::move(row_g);
      } else {
        all_ok = false;
        break;
      }
    }
    if (!all_ok) {
      G_mat = detail::make_zero_matrix(d, d);
      for (std::size_t i = 0; i < d; ++i) G_mat[i][i] = report.scaling_exponents[i];
    }
    std::vector<std::vector<double>> G_scaled = detail::make_zero_matrix(d, d);
    for (std::size_t i = 0; i < d; ++i) {
      for (std::size_t j = 0; j < d; ++j) {
        G_scaled[i][j] = G_mat[i][j] * total_d_ell;
      }
    }
    report.scale_migration_jacobian = detail::matrix_exp_small(G_scaled);
  }

  report.jacobian_directions = detail::decompose_rg_jacobian(G_mat, m_tol);
  return report;
}

// ============================================================================
// (C) Operator-Algebraic Coarse-Graining & c-Theorem Scale-Information Loss
// ============================================================================

inline CoarseGrainingInfoReport analyze_coarse_graining_loss(
    const std::vector<double>& micro_prob,
    const std::vector<std::vector<int>>& nested_partitions) {
  CoarseGrainingInfoReport report;
  const std::size_t n = micro_prob.size();
  if (n == 0) return report;

  // Sanitize and normalize microscopic probability distribution rho.
  std::vector<double> p(n, 0.0);
  double p_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    p[i] = detail::sanitize_nonneg(micro_prob[i]);
    p_sum += p[i];
  }
  if (p_sum <= 0.0 || !std::isfinite(p_sum)) {
    const double u = 1.0 / static_cast<double>(n);
    std::fill(p.begin(), p.end(), u);
  } else {
    const double inv_sum = 1.0 / p_sum;
    for (double& pi : p) pi *= inv_sum;
  }

  double h_micro = 0.0;
  for (double pi : p) {
    if (pi > 0.0) h_micro -= pi * std::log(pi);
  }
  h_micro = std::max(0.0, detail::sanitize_finite(h_micro, 0.0));
  const double c_micro = std::exp(h_micro);

  report.micro_entropy = h_micro;
  report.macro_entropy = h_micro;
  report.information_loss_kl = 0.0;
  report.effective_degrees_of_freedom_c = c_micro;
  report.dpi_monotone_ok = true;

  if (nested_partitions.empty()) return report;

  const std::size_t k_scales = nested_partitions.size();
  report.c_curve_by_scale.reserve(k_scales);
  report.info_loss_curve.reserve(k_scales);

  const double tol = 1e-11;
  double prev_c = c_micro;
  double prev_kl = 0.0;
  double last_h_macro = h_micro;

  for (std::size_t s = 0; s < k_scales; ++s) {
    const std::vector<int>& part = nested_partitions[s];

    // Map arbitrary partition labels to dense block IDs 0..M-1.
    std::map<int, std::size_t> label_map;
    std::vector<std::size_t> block_of(n, 0);
    std::vector<double> block_prob;
    std::vector<std::size_t> block_size;
    int next_missing_label = -1;
    if (!part.empty()) {
      int min_lbl = *std::min_element(part.begin(), part.end());
      if (min_lbl <= next_missing_label) {
        next_missing_label = (min_lbl > std::numeric_limits<int>::min() + 1) ? (min_lbl - 1) : min_lbl;
      }
    }

    for (std::size_t i = 0; i < n; ++i) {
      int raw_lbl = 0;
      if (i < part.size()) {
        raw_lbl = part[i];
      } else {
        raw_lbl = next_missing_label--;
      }
      auto it = label_map.find(raw_lbl);
      std::size_t bid = 0;
      if (it == label_map.end()) {
        bid = block_prob.size();
        label_map[raw_lbl] = bid;
        block_prob.push_back(0.0);
        block_size.push_back(0);
      } else {
        bid = it->second;
      }
      block_of[i] = bid;
      block_prob[bid] += p[i];
      block_size[bid] += 1;
    }

    // Coarse-grained macrostate entropy H_macro(Pi) = -sum_a P_a ln P_a.
    double h_macro = 0.0;
    for (double pa : block_prob) {
      if (pa > 0.0) h_macro -= pa * std::log(pa);
    }
    h_macro = std::max(0.0, detail::sanitize_finite(h_macro, 0.0));
    const double c_scale = std::exp(h_macro);

    // Exact trace-preserving conditional expectation relative entropy:
    //   (E_Pi(rho))_i = P_{block(i)} / |block(i)|
    //   D(rho || E_Pi(rho)) = sum_{i: p_i > 0} p_i ln( p_i / (P_{block(i)} / |block(i)|) ) >= 0.
    double kl = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if (p[i] <= 0.0) continue;
      const std::size_t bid = block_of[i];
      const double e_rho_i = block_prob[bid] / static_cast<double>(block_size[bid]);
      if (e_rho_i > 0.0) {
        kl += p[i] * std::log(p[i] / e_rho_i);
      }
    }
    if (!std::isfinite(kl)) kl = 0.0;
    if (kl < -tol) report.dpi_monotone_ok = false;
    kl = std::max(0.0, kl);

    // Check monotonicity: c(ell) non-increasing and D(rho || E(rho)) non-decreasing.
    if (c_scale > prev_c + tol * std::max(1.0, prev_c)) {
      report.dpi_monotone_ok = false;
    }
    if (s > 0 && kl + tol < prev_kl) {
      report.dpi_monotone_ok = false;
    }

    report.c_curve_by_scale.push_back(c_scale);
    report.info_loss_curve.push_back(kl);

    prev_c = c_scale;
    prev_kl = kl;
    last_h_macro = h_macro;
  }

  report.macro_entropy = last_h_macro;
  report.information_loss_kl = report.info_loss_curve.back();
  report.effective_degrees_of_freedom_c = report.c_curve_by_scale.back();
  return report;
}

}  // namespace klimax::rg
