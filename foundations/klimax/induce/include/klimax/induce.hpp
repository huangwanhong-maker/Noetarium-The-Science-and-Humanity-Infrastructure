// Empirical Norm Induction from Trajectory Data in Dynamical-System and Generative Formalisms
// (klimax::induce, ADR 0193).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Reuses calx::linalg::{Matrix, cholesky, cholesky_solve, symmetric_eigen, eigenvalues}
// for backward-stable spectral decompositions and regularized inverse problems.
//
// Four mathematically rigorous, deterministic, NaN-safe inverse-problem engines:
//   (A) Dynamical-System Slow Meta-Structure, Koopman/EDMD Generator Induction,
//       Restoring-Force Norm Signature & Fourth-Channel Rule-Drift Detector
//       (Williams, Kevrekidis & Rowley 2015, J. Nonlinear Sci. 25, 1307-1346; Claim 6.1)
//   (B) Generative-Formalism Inverse Maximum-Entropy & Fisher Equivalence-Class
//       Non-Identifiability Diagnostics
//       (Jaynes 1957; Wainwright & Jordan 2008; Gutenkunst et al. 2007)
//   (C) Relational Enforcement & Counterfactual Sanction Discriminator
//       (separating habitual regularity, relational/custodial normative enforcement,
//        and coercive/colonizing compliance)
//   (D) Cross-Formalism Epistemic Identifiability & Norm-Taxonomy Adjudicator
//       (explicit identifiability bounds separating statistical regularities,
//        exogenous constraints, living reflexive norms, and coerced compliance)

#pragma once

#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/eigenvalues.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace klimax::induce {

// ============================================================================
// Deterministic PRNG Primitives (SplitMix64 / xoshiro256**)
// ============================================================================

struct SplitMix64 {
  std::uint64_t state = 0x9e3779b97f4a7c15ULL;

  explicit constexpr SplitMix64(std::uint64_t seed = 0x9e3779b97f4a7c15ULL) noexcept
      : state(seed) {}

  constexpr std::uint64_t next() noexcept {
    std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }
};

struct Xoshiro256StarStar {
  std::array<std::uint64_t, 4> s{};

  explicit constexpr Xoshiro256StarStar(std::uint64_t seed = 0x243f6a8885a308d3ULL) noexcept {
    SplitMix64 sm(seed);
    for (std::size_t i = 0; i < 4; ++i) {
      s[i] = sm.next();
    }
    if ((s[0] | s[1] | s[2] | s[3]) == 0ULL) {
      s[0] = 0x9e3779b97f4a7c15ULL;
    }
  }

  constexpr std::uint64_t next_u64() noexcept {
    const std::uint64_t result = std::rotl(s[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = std::rotl(s[3], 45);
    return result;
  }

  // Uniform double in [0, 1) with full 53-bit significand precision.
  constexpr double next_uniform() noexcept {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
  }

  // Deterministic standard normal sample via Box-Muller transform.
  double next_normal() noexcept {
    const double u1 = std::max(next_uniform(), 1e-15);
    const double u2 = next_uniform();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
  }
};

// ============================================================================
// Data Structures
// ============================================================================

struct DynamicalNormInductionReport {
  int n_steps = 0;
  int dim = 0;
  double one_step_r2 = 0.0;
  double slow_mode_eigenvalue = 0.0;
  double fast_mode_eigenvalue = 0.0;
  double timescale_separation_ratio = 1.0;
  double restoring_force_strength = 0.0;
  double restoring_asymmetry_score = 0.0;
  double fourth_channel_drift_max = 0.0;
  double fourth_channel_drift_mean = 0.0;
  std::vector<int> detected_rule_shift_epochs;
  std::vector<double> candidate_meta_structure_basis;
  std::vector<double> epoch_drift_series;
  std::string induced_classification = "PASSIVE_DRIFT_OR_NOISE";
};

struct GenerativeNormInductionReport {
  bool converged = false;
  int iterations = 0;
  double log_likelihood = 0.0;
  double kl_from_baseline = 0.0;
  double feature_match_error = 0.0;
  int identifiable_rank = 0;
  double fisher_condition_number = 0.0;
  double ambiguity_radius = 0.0;
  double sloppy_direction_fraction = 1.0;
  bool requires_perturbation_or_sanction_evidence = true;
  std::vector<double> maxent_weights;
  std::vector<double> induced_distribution;
  std::vector<double> fisher_eigenvalues;
  std::vector<double> sloppy_eigenvector;
  std::string epistemic_status = "UNDERDETERMINED_OBSERVATIONAL";
};

struct EnforcementEpisode {
  double deviation_magnitude = 0.0;
  double peer_response_intensity = 0.0;
  double self_correction_next_step = 0.0;
  double exit_attempted = 0.0;
};

struct EnforcementDiscriminationReport {
  double deviation_peer_corr = 0.0;
  double deviation_restoration_corr = 0.0;
  double exit_openness_rate = 0.0;
  double sanction_asymmetry = 0.0;
  std::string enforcement_signature = "UNSTRUCTURED";
};

struct EmpiricalNormAdjudicationReport {
  double identifiability_confidence = 0.0;
  double observational_equivalence_risk = 1.0;
  bool perturbation_evidence_sufficient = false;
  std::string norm_taxonomy_verdict = "UNIDENTIFIABLE_OR_AMBIGUOUS";
};

// ============================================================================
// Internal Sanitization & Linear-Algebra Primitives
// ============================================================================

namespace detail {

inline double finite_or(double x, double fallback = 0.0) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double nonneg_finite(double x) noexcept {
  return (std::isfinite(x) && x > 0.0) ? x : 0.0;
}

inline double clamp_finite(double x, double lo, double hi, double fallback = 0.0) noexcept {
  const double v = finite_or(x, fallback);
  return std::clamp(v, lo, hi);
}

inline double l2_norm(const std::vector<double>& v) noexcept {
  double sum_sq = 0.0;
  for (double x : v) {
    sum_sq += x * x;
  }
  return std::sqrt(sum_sq);
}

inline double dot_product(const std::vector<double>& a, const std::vector<double>& b) noexcept {
  const std::size_t n = std::min(a.size(), b.size());
  double s = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    s += a[i] * b[i];
  }
  return s;
}

inline void canonicalize_unit_vector(std::vector<double>& v) noexcept {
  const double norm = l2_norm(v);
  if (norm <= 1e-15) {
    std::fill(v.begin(), v.end(), 0.0);
    return;
  }
  double max_abs = 0.0;
  double sign = 1.0;
  for (double& x : v) {
    x /= norm;
    if (std::fabs(x) > max_abs) {
      max_abs = std::fabs(x);
      sign = (x < 0.0) ? -1.0 : 1.0;
    }
  }
  if (sign < 0.0) {
    for (double& x : v) x = -x;
  }
}

inline double frobenius_norm(const calx::linalg::Matrix& m) noexcept {
  double sum_sq = 0.0;
  for (double v : m.a) {
    if (std::isfinite(v)) sum_sq += v * v;
  }
  return std::sqrt(sum_sq);
}

inline double frobenius_diff(const calx::linalg::Matrix& a,
                             const calx::linalg::Matrix& b) noexcept {
  const std::size_t sz = std::min(a.a.size(), b.a.size());
  double sum_sq = 0.0;
  for (std::size_t i = 0; i < sz; ++i) {
    const double d = finite_or(a.a[i]) - finite_or(b.a[i]);
    sum_sq += d * d;
  }
  return std::sqrt(sum_sq);
}

// Solve symmetric positive-(semi)definite linear system G * x = rhs cleanly without throwing.
// Uses Cholesky first, escalating diagonal damping if needed, and falls back to spectral
// decomposition (calx::linalg::symmetric_eigen) for SVD-safe Tikhonov regularization.
inline std::vector<double> solve_spd_vector(const calx::linalg::Matrix& G,
                                            const std::vector<double>& rhs,
                                            double base_damping = 0.0) {
  const std::size_t n = G.n;
  std::vector<double> sol(n, 0.0);
  if (n == 0 || rhs.size() != n) return sol;

  double trace = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    trace += std::max(0.0, finite_or(G(i, i)));
  }
  const double scale = std::max(trace / static_cast<double>(n), 1.0);

  double damp = nonneg_finite(base_damping);
  for (int attempt = 0; attempt < 8; ++attempt) {
    calx::linalg::Matrix Gd = G;
    for (std::size_t i = 0; i < n; ++i) {
      Gd(i, i) += damp;
    }
    const calx::linalg::Cholesky chol = calx::linalg::cholesky(Gd);
    if (chol.positive_definite) {
      try {
        std::vector<double> candidate = calx::linalg::cholesky_solve(chol, rhs);
        bool all_ok = true;
        for (double v : candidate) {
          if (!std::isfinite(v)) {
            all_ok = false;
            break;
          }
        }
        if (all_ok) return candidate;
      } catch (...) {
        // Fall through to escalating damping or spectral fallback.
      }
    }
    damp = (damp <= 0.0) ? (1e-12 * scale) : (damp * 100.0);
  }

  // Unconditionally safe spectral pseudo-inverse fallback.
  try {
    const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(G);
    const double reg = std::max(nonneg_finite(base_damping), 1e-12 * scale);
    for (std::size_t k = 0; k < n; ++k) {
      const double lam = std::max(0.0, finite_or(eig.values[k])) + reg;
      double proj = 0.0;
      for (std::size_t i = 0; i < n; ++i) {
        proj += eig.vectors(i, k) * rhs[i];
      }
      const double coeff = proj / lam;
      for (std::size_t i = 0; i < n; ++i) {
        sol[i] += coeff * eig.vectors(i, k);
      }
    }
  } catch (...) {
    std::fill(sol.begin(), sol.end(), 0.0);
  }
  for (double& v : sol) v = finite_or(v);
  return sol;
}

// Solve G * X = B for square matrices G, B of order n (G symmetric positive definite).
inline calx::linalg::Matrix solve_spd_matrix(const calx::linalg::Matrix& G,
                                             const calx::linalg::Matrix& B,
                                             double base_damping = 0.0) {
  const std::size_t n = G.n;
  calx::linalg::Matrix X(n);
  if (n == 0 || B.n != n) return X;

  // Try single Cholesky factorization and solve column-by-column.
  double trace = 0.0;
  for (std::size_t i = 0; i < n; ++i) trace += std::max(0.0, finite_or(G(i, i)));
  const double scale = std::max(trace / static_cast<double>(n), 1.0);

  double damp = nonneg_finite(base_damping);
  for (int attempt = 0; attempt < 6; ++attempt) {
    calx::linalg::Matrix Gd = G;
    for (std::size_t i = 0; i < n; ++i) Gd(i, i) += damp;
    const calx::linalg::Cholesky chol = calx::linalg::cholesky(Gd);
    if (chol.positive_definite) {
      bool all_ok = true;
      std::vector<double> col_b(n, 0.0);
      for (std::size_t j = 0; j < n; ++j) {
        for (std::size_t i = 0; i < n; ++i) col_b[i] = finite_or(B(i, j));
        try {
          const std::vector<double> col_x = calx::linalg::cholesky_solve(chol, col_b);
          for (std::size_t i = 0; i < n; ++i) {
            if (!std::isfinite(col_x[i])) {
              all_ok = false;
              break;
            }
            X(i, j) = col_x[i];
          }
        } catch (...) {
          all_ok = false;
        }
        if (!all_ok) break;
      }
      if (all_ok) return X;
    }
    damp = (damp <= 0.0) ? (1e-12 * scale) : (damp * 100.0);
  }

  // Fallback: spectral ridge inverse column by column.
  std::vector<double> col_b(n, 0.0);
  for (std::size_t j = 0; j < n; ++j) {
    for (std::size_t i = 0; i < n; ++i) col_b[i] = finite_or(B(i, j));
    const std::vector<double> col_x = solve_spd_vector(G, col_b, std::max(base_damping, 1e-12 * scale));
    for (std::size_t i = 0; i < n; ++i) X(i, j) = finite_or(col_x[i]);
  }
  return X;
}

// Fit centered ridge-regularized Koopman operator K_hat on snapshot pairs [begin_idx, end_idx):
//   X1_c ~ X0_c * K_hat,  where  K_hat = (X0_c^T X0_c + lambda * I)^{-1} X0_c^T X1_c
// Also computes G^{-1} and per-coordinate residual variances for exact multivariate
// Gauss-Markov Wald chi^2 testing of Fourth-Channel rule shifts across adjacent epochs.
struct KoopmanFit {
  calx::linalg::Matrix K;
  calx::linalg::Matrix G_inv;
  std::vector<double> mean0;
  std::vector<double> mean1;
  std::vector<double> resid_var;
  double one_step_r2 = 0.0;
};

inline KoopmanFit fit_koopman_subset(const std::vector<std::vector<double>>& X0,
                                     const std::vector<std::vector<double>>& X1,
                                     const std::vector<std::size_t>& active_dims,
                                     std::size_t begin_idx,
                                     std::size_t end_idx,
                                     double ridge_lambda) {
  KoopmanFit fit;
  const std::size_t a = active_dims.size();
  fit.K = calx::linalg::Matrix(a);
  fit.G_inv = calx::linalg::Matrix(a);
  fit.mean0.assign(a, 0.0);
  fit.mean1.assign(a, 0.0);
  fit.resid_var.assign(a, 0.0);
  if (a == 0 || end_idx <= begin_idx) return fit;

  const std::size_t count = end_idx - begin_idx;
  const double inv_n = 1.0 / static_cast<double>(count);

  for (std::size_t t = begin_idx; t < end_idx; ++t) {
    for (std::size_t i = 0; i < a; ++i) {
      const std::size_t col = active_dims[i];
      fit.mean0[i] += X0[t][col];
      fit.mean1[i] += X1[t][col];
    }
  }
  for (std::size_t i = 0; i < a; ++i) {
    fit.mean0[i] *= inv_n;
    fit.mean1[i] *= inv_n;
  }

  calx::linalg::Matrix G(a);
  calx::linalg::Matrix C(a);
  std::vector<double> z0(a, 0.0);
  std::vector<double> z1(a, 0.0);

  for (std::size_t t = begin_idx; t < end_idx; ++t) {
    for (std::size_t i = 0; i < a; ++i) {
      const std::size_t col = active_dims[i];
      z0[i] = X0[t][col] - fit.mean0[i];
      z1[i] = X1[t][col] - fit.mean1[i];
    }
    for (std::size_t i = 0; i < a; ++i) {
      const double zi = z0[i];
      for (std::size_t j = i; j < a; ++j) {
        G(i, j) += zi * z0[j];
      }
      for (std::size_t j = 0; j < a; ++j) {
        C(i, j) += zi * z1[j];
      }
    }
  }
  for (std::size_t i = 0; i < a; ++i) {
    for (std::size_t j = 0; j < i; ++j) {
      G(i, j) = G(j, i);
    }
    G(i, i) += ridge_lambda;
  }

  fit.K = solve_spd_matrix(G, C, 0.0);
  fit.G_inv = solve_spd_matrix(G, calx::linalg::Matrix::identity(a), 0.0);
  for (std::size_t i = 0; i < a; ++i) {
    for (std::size_t j = i + 1; j < a; ++j) {
      const double sym = 0.5 * (fit.G_inv(i, j) + fit.G_inv(j, i));
      fit.G_inv(i, j) = sym;
      fit.G_inv(j, i) = sym;
    }
  }

  // Evaluate one-step R^2 and per-coordinate residual variance.
  double sse = 0.0;
  double sst = 0.0;
  std::vector<double> sse_col(a, 0.0);
  for (std::size_t t = begin_idx; t < end_idx; ++t) {
    for (std::size_t i = 0; i < a; ++i) {
      const std::size_t col = active_dims[i];
      z0[i] = X0[t][col] - fit.mean0[i];
      z1[i] = X1[t][col] - fit.mean1[i];
    }
    for (std::size_t j = 0; j < a; ++j) {
      double pred = 0.0;
      for (std::size_t i = 0; i < a; ++i) {
        pred += z0[i] * fit.K(i, j);
      }
      const double err = z1[j] - pred;
      sse_col[j] += err * err;
      sse += err * err;
      sst += z1[j] * z1[j];
    }
  }

  if (sst > 1e-18) {
    fit.one_step_r2 = clamp_finite(1.0 - sse / sst, -1.0, 1.0, 0.0);
  } else {
    fit.one_step_r2 = 0.0;
  }

  const double dof = static_cast<double>(count > (a + 1) ? (count - a - 1) : 1);
  for (std::size_t j = 0; j < a; ++j) {
    fit.resid_var[j] = nonneg_finite(sse_col[j] / dof);
  }
  return fit;
}

// Wilson-Hilferty 99.5% upper quantile of chi^2_k (high power with low family-wise false-alarm rate).
inline double chi2_critical_005(std::size_t df) noexcept {
  if (df <= 1) return 7.8794;
  const double k = static_cast<double>(df);
  const double h = 2.0 / (9.0 * k);
  const double term = 1.0 - h + 2.5758293 * std::sqrt(h);
  return k * term * term * term;
}

// Multivariate Gauss-Markov Wald chi^2 statistic testing H_0: K_a == K_b.
inline double koopman_wald_chi2(const KoopmanFit& fa, const KoopmanFit& fb) {
  const std::size_t a = fa.K.n;
  if (a == 0 || fb.K.n != a) return 0.0;
  double wald = 0.0;
  std::vector<double> diff(a, 0.0);
  calx::linalg::Matrix Sigma(a);
  for (std::size_t j = 0; j < a; ++j) {
    for (std::size_t i = 0; i < a; ++i) {
      diff[i] = finite_or(fb.K(i, j)) - finite_or(fa.K(i, j));
    }
    const double va = std::max(fa.resid_var[j], 1e-12);
    const double vb = std::max(fb.resid_var[j], 1e-12);
    for (std::size_t r = 0; r < a; ++r) {
      for (std::size_t c = r; c < a; ++c) {
        const double s = va * fa.G_inv(r, c) + vb * fb.G_inv(r, c);
        Sigma(r, c) = s;
        Sigma(c, r) = s;
      }
    }
    const std::vector<double> sol = solve_spd_vector(Sigma, diff, 1e-12);
    wald += nonneg_finite(dot_product(diff, sol));
  }
  return nonneg_finite(wald);
}

// Compute the unit right eigenvector of state propagator A = K^T associated with target real
// eigenvalue mu_target by finding the minimum singular vector of (A - mu_target * I) via
// symmetric_eigen((A - mu I)^T (A - mu I)). Always deterministic and backward stable.
inline std::vector<double> compute_slow_state_eigenvector(const calx::linalg::Matrix& K,
                                                          double mu_target) {
  const std::size_t a = K.n;
  std::vector<double> vec(a, 0.0);
  if (a == 0) return vec;
  if (a == 1) {
    vec[0] = 1.0;
    return vec;
  }

  // B = A - mu_target * I, where A = K^T so B(i, j) = K(j, i) - mu_target * delta_ij.
  calx::linalg::Matrix B(a);
  for (std::size_t i = 0; i < a; ++i) {
    for (std::size_t j = 0; j < a; ++j) {
      B(i, j) = finite_or(K(j, i)) - (i == j ? mu_target : 0.0);
    }
  }

  // M = B^T B (symmetric PSD).
  calx::linalg::Matrix M(a);
  for (std::size_t i = 0; i < a; ++i) {
    for (std::size_t j = i; j < a; ++j) {
      double s = 0.0;
      for (std::size_t r = 0; r < a; ++r) {
        s += B(r, i) * B(r, j);
      }
      M(i, j) = s;
      M(j, i) = s;
    }
  }

  try {
    const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(M);
    for (std::size_t i = 0; i < a; ++i) {
      vec[i] = finite_or(eig.vectors(i, 0));
    }
  } catch (...) {
    vec[0] = 1.0;
  }
  canonicalize_unit_vector(vec);
  if (l2_norm(vec) <= 1e-12) {
    vec.assign(a, 0.0);
    vec[0] = 1.0;
  }
  return vec;
}

inline double safe_pearson_corr(const std::vector<double>& x,
                                const std::vector<double>& y) noexcept {
  const std::size_t n = std::min(x.size(), y.size());
  if (n < 3) return 0.0;
  double mx = 0.0;
  double my = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    mx += x[i];
    my += y[i];
  }
  mx /= static_cast<double>(n);
  my /= static_cast<double>(n);

  double cov = 0.0;
  double vx = 0.0;
  double vy = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double dx = x[i] - mx;
    const double dy = y[i] - my;
    cov += dx * dy;
    vx += dx * dx;
    vy += dy * dy;
  }
  const double denom = std::sqrt(vx * vy);
  if (!(denom > 1e-15)) return 0.0;
  return clamp_finite(cov / denom, -1.0, 1.0, 0.0);
}

inline double relaxation_time(double eigenvalue_mod) noexcept {
  const double m = clamp_finite(eigenvalue_mod, 1e-6, 1.0 - 1e-5, 1e-6);
  return -1.0 / std::log(m);
}

}  // namespace detail

// ============================================================================
// (A) Dynamical-System Slow Meta-Structure & Koopman/EDMD Generator Induction
// ============================================================================

inline DynamicalNormInductionReport induce_dynamical_meta_norm_snapshots(
    const std::vector<std::vector<double>>& X_0_raw,
    const std::vector<std::vector<double>>& X_1_raw,
    double ridge_lambda = 1e-4,
    int epoch_window = 0) {
  DynamicalNormInductionReport report;
  const std::size_t n_pairs = std::min(X_0_raw.size(), X_1_raw.size());
  if (n_pairs == 0) return report;

  std::size_t dim = 0;
  for (std::size_t t = 0; t < n_pairs; ++t) {
    dim = std::max(dim, X_0_raw[t].size());
    dim = std::max(dim, X_1_raw[t].size());
  }
  report.n_steps = static_cast<int>(n_pairs);
  report.dim = static_cast<int>(dim);
  if (dim == 0) return report;
  report.candidate_meta_structure_basis.assign(dim, 0.0);

  // Sanitize snapshot matrices to strict n_pairs x dim finite buffers.
  std::vector<std::vector<double>> X0(n_pairs, std::vector<double>(dim, 0.0));
  std::vector<std::vector<double>> X1(n_pairs, std::vector<double>(dim, 0.0));
  for (std::size_t t = 0; t < n_pairs; ++t) {
    for (std::size_t j = 0; j < dim; ++j) {
      if (j < X_0_raw[t].size()) X0[t][j] = detail::finite_or(X_0_raw[t][j]);
      if (j < X_1_raw[t].size()) X1[t][j] = detail::finite_or(X_1_raw[t][j]);
    }
  }

  // Require at least 3 transition pairs (T >= 4 states) for reliable dynamical induction.
  if (n_pairs < 3) {
    report.induced_classification = "PASSIVE_DRIFT_OR_NOISE";
    return report;
  }

  // Identify active (non-constant) dimensions so constant columns never inject spurious modes.
  std::vector<double> global_mean(dim, 0.0);
  for (std::size_t t = 0; t < n_pairs; ++t) {
    for (std::size_t j = 0; j < dim; ++j) {
      global_mean[j] += 0.5 * (X0[t][j] + X1[t][j]);
    }
  }
  for (std::size_t j = 0; j < dim; ++j) {
    global_mean[j] /= static_cast<double>(n_pairs);
  }

  std::vector<std::size_t> active_dims;
  active_dims.reserve(dim);
  for (std::size_t j = 0; j < dim; ++j) {
    double var0 = 0.0;
    double var1 = 0.0;
    double m0 = 0.0;
    double m1 = 0.0;
    for (std::size_t t = 0; t < n_pairs; ++t) {
      m0 += X0[t][j];
      m1 += X1[t][j];
    }
    m0 /= static_cast<double>(n_pairs);
    m1 /= static_cast<double>(n_pairs);
    for (std::size_t t = 0; t < n_pairs; ++t) {
      const double d0 = X0[t][j] - m0;
      const double d1 = X1[t][j] - m1;
      var0 += d0 * d0;
      var1 += d1 * d1;
    }
    if (var0 > 1e-18 || var1 > 1e-18) {
      active_dims.push_back(j);
    }
  }

  if (active_dims.empty()) {
    report.induced_classification = "PASSIVE_DRIFT_OR_NOISE";
    return report;
  }

  const double lambda = (std::isfinite(ridge_lambda) && ridge_lambda > 0.0) ? ridge_lambda : 1e-8;
  const std::size_t act_dim = active_dims.size();

  // 1. Global ridge-regularized Koopman/EDMD fit.
  const detail::KoopmanFit global_fit =
      detail::fit_koopman_subset(X0, X1, active_dims, 0, n_pairs, lambda);
  report.one_step_r2 = detail::clamp_finite(global_fit.one_step_r2, -1.0, 1.0, 0.0);

  // 2. Eigenvalue spectrum of K_hat via balanced Hessenberg + Francis QR (with symmetric fallback).
  std::vector<std::complex<double>> spectrum;
  try {
    spectrum = calx::linalg::eigenvalues(global_fit.K);
  } catch (...) {
    calx::linalg::Matrix K_sym(act_dim);
    for (std::size_t i = 0; i < act_dim; ++i) {
      for (std::size_t j = 0; j < act_dim; ++j) {
        K_sym(i, j) = 0.5 * (global_fit.K(i, j) + global_fit.K(j, i));
      }
    }
    const calx::linalg::SymmetricEigen se = calx::linalg::symmetric_eigen(K_sym);
    spectrum.reserve(act_dim);
    for (double ev : se.values) {
      spectrum.emplace_back(detail::finite_or(ev), 0.0);
    }
  }

  if (spectrum.empty()) {
    spectrum.assign(act_dim, std::complex<double>{0.0, 0.0});
  }
  for (auto& z : spectrum) {
    z = std::complex<double>{detail::finite_or(z.real()), detail::finite_or(z.imag())};
  }

  double max_mod = 0.0;
  for (const auto& z : spectrum) {
    max_mod = std::max(max_mod, std::abs(z));
  }

  // Select the persistent slow mode: largest modulus preferring Re(mu) >= 0 when non-trivial.
  std::size_t slow_idx = 0;
  bool found_pos_slow = false;
  double best_pos_mod = -1.0;
  for (std::size_t k = 0; k < spectrum.size(); ++k) {
    const double mod = std::abs(spectrum[k]);
    if (spectrum[k].real() >= 0.0 && mod >= 0.5 * max_mod && mod > best_pos_mod) {
      best_pos_mod = mod;
      slow_idx = k;
      found_pos_slow = true;
    }
  }
  if (!found_pos_slow) {
    double best_any = -1.0;
    for (std::size_t k = 0; k < spectrum.size(); ++k) {
      const double mod = std::abs(spectrum[k]);
      if (mod > best_any) {
        best_any = mod;
        slow_idx = k;
      }
    }
  }

  double fast_mod = std::abs(spectrum[0]);
  for (std::size_t k = 1; k < spectrum.size(); ++k) {
    fast_mod = std::min(fast_mod, std::abs(spectrum[k]));
  }
  const double slow_mod = std::abs(spectrum[slow_idx]);

  report.slow_mode_eigenvalue = detail::finite_or(slow_mod);
  report.fast_mode_eigenvalue = detail::finite_or(fast_mod);

  if (act_dim >= 2) {
    const double tau_slow = detail::relaxation_time(slow_mod);
    const double tau_fast = detail::relaxation_time(fast_mod);
    report.timescale_separation_ratio =
        detail::clamp_finite(tau_slow / std::max(tau_fast, 1e-9), 1.0, 1e6, 1.0);
  } else {
    report.timescale_separation_ratio = 1.0;
  }

  // 3. Slow invariant subspace basis vector (embedded back into full R^dim).
  const std::vector<double> slow_vec_act =
      detail::compute_slow_state_eigenvector(global_fit.K, spectrum[slow_idx].real());
  for (std::size_t i = 0; i < act_dim; ++i) {
    report.candidate_meta_structure_basis[active_dims[i]] = slow_vec_act[i];
  }
  detail::canonicalize_unit_vector(report.candidate_meta_structure_basis);

  // 4. Restoring-Force Norm Signature: regress outward deviations from the slow invariant
  //    subspace against next-step inward restoring impulses, calibrated by one-step R^2 to
  //    prevent spurious white-noise regression-to-the-mean artifacts.
  {
    double sum_d2 = 0.0;
    double sum_d_fin = 0.0;
    double sum_inward_pos = 0.0;
    double sum_outward_neg = 0.0;

    std::vector<double> r0(act_dim, 0.0);
    std::vector<double> r1(act_dim, 0.0);

    for (std::size_t t = 0; t < n_pairs; ++t) {
      for (std::size_t i = 0; i < act_dim; ++i) {
        const std::size_t col = active_dims[i];
        r0[i] = X0[t][col] - global_mean[col];
        r1[i] = X1[t][col] - global_mean[col];
      }
      if (act_dim >= 2) {
        const double proj0 = detail::dot_product(slow_vec_act, r0);
        const double proj1 = detail::dot_product(slow_vec_act, r1);
        for (std::size_t i = 0; i < act_dim; ++i) {
          r0[i] -= proj0 * slow_vec_act[i];
          r1[i] -= proj1 * slow_vec_act[i];
        }
      }

      const double d_t = detail::l2_norm(r0);
      if (d_t <= 1e-12) continue;

      double dot_r0_dr = 0.0;
      for (std::size_t i = 0; i < act_dim; ++i) {
        dot_r0_dr += r0[i] * (r0[i] - r1[i]);
      }
      const double f_in = dot_r0_dr / d_t;  // signed inward impulse along unit outward ray
      sum_d2 += d_t * d_t;
      sum_d_fin += d_t * f_in;  // equals dot_r0_dr
      if (f_in > 0.0) {
        sum_inward_pos += f_in;
      } else {
        sum_outward_neg += -f_in;
      }
    }

    const double r2_pos = std::max(0.0, report.one_step_r2);
    if (sum_d2 > 1e-18) {
      const double raw_beta = sum_d_fin / sum_d2;
      report.restoring_force_strength = detail::finite_or(raw_beta * r2_pos);
    }
    const double total_impulse = sum_inward_pos + sum_outward_neg;
    if (total_impulse > 1e-18) {
      const double dir_asym = (sum_inward_pos - sum_outward_neg) / total_impulse;
      report.restoring_asymmetry_score =
          detail::clamp_finite(dir_asym * r2_pos, -1.0, 1.0, 0.0);
    }
  }

  // 5. Fourth-Channel Rule-Drift Detector (Claim 6.1): partition into contiguous epochs,
  //    estimate K_hat_e per epoch, and measure relative Frobenius change across consecutive epochs.
  if (n_pairs >= 4) {
    const std::size_t min_win = std::max<std::size_t>(4, 2 * act_dim + 4);
    const std::size_t max_win = std::max<std::size_t>(2, n_pairs / 2);
    std::size_t win = 0;
    if (epoch_window > 0) {
      win = std::clamp(static_cast<std::size_t>(epoch_window), std::size_t{2}, max_win);
    } else {
      const std::size_t auto_w = n_pairs / 8;
      win = std::clamp(auto_w, std::min(min_win, max_win), max_win);
    }

    const std::size_t n_epochs = n_pairs / win;
    if (n_epochs >= 2) {
      std::vector<detail::KoopmanFit> epoch_fits;
      epoch_fits.reserve(n_epochs);

      for (std::size_t e = 0; e < n_epochs; ++e) {
        const std::size_t b = e * win;
        epoch_fits.push_back(
            detail::fit_koopman_subset(X0, X1, active_dims, b, b + win, lambda));
      }

      report.epoch_drift_series.reserve(n_epochs - 1);
      double drift_sum = 0.0;
      double drift_max = 0.0;
      constexpr double kDriftEps = 1e-6;
      constexpr double kShiftThreshold = 0.25;
      const double wald_crit = detail::chi2_critical_005(act_dim * act_dim);

      for (std::size_t e = 0; e + 1 < n_epochs; ++e) {
        const double norm_ke = detail::frobenius_norm(epoch_fits[e].K);
        const double diff_norm = detail::frobenius_diff(epoch_fits[e + 1].K, epoch_fits[e].K);
        const double drift = detail::finite_or(diff_norm / (norm_ke + kDriftEps));
        report.epoch_drift_series.push_back(drift);
        drift_sum += drift;
        drift_max = std::max(drift_max, drift);

        // Gate shift detection on:
        //   (1) genuine dynamical predictability in at least one adjacent epoch (blocks white noise),
        //   (2) relative Frobenius change > 25%, and
        //   (3) multivariate Gauss-Markov Wald chi^2 exceeding the 99.5% critical threshold.
        const double r2_hi = std::max(epoch_fits[e].one_step_r2, epoch_fits[e + 1].one_step_r2);
        const double r2_lo = std::min(epoch_fits[e].one_step_r2, epoch_fits[e + 1].one_step_r2);
        const bool predictable_generator = (r2_hi >= 0.30 && (r2_lo >= 0.15 || r2_hi >= 0.50));
        const double wald_stat = detail::koopman_wald_chi2(epoch_fits[e], epoch_fits[e + 1]);
        if (predictable_generator && drift > kShiftThreshold && wald_stat > wald_crit) {
          report.detected_rule_shift_epochs.push_back(static_cast<int>(e));
        }
      }

      report.fourth_channel_drift_max = detail::finite_or(drift_max);
      report.fourth_channel_drift_mean =
          detail::finite_or(drift_sum / static_cast<double>(report.epoch_drift_series.size()));
    }
  }

  // 6. Regime classification.
  if (!report.detected_rule_shift_epochs.empty()) {
    report.induced_classification = "FOURTH_CHANNEL_RULE_SHIFT";
  } else if (report.one_step_r2 < 0.25 || report.restoring_force_strength < 0.08) {
    report.induced_classification = "PASSIVE_DRIFT_OR_NOISE";
  } else if (act_dim >= 2 && report.slow_mode_eigenvalue >= 0.80 &&
             report.timescale_separation_ratio >= 2.0 &&
             report.restoring_asymmetry_score > 0.05) {
    report.induced_classification = "ENDOGENOUS_RESTORING_NORM_CANDIDATE";
  } else {
    report.induced_classification = "EXOGENOUS_CONFINEMENT_CANDIDATE";
  }

  return report;
}

inline DynamicalNormInductionReport induce_dynamical_meta_norm(
    const std::vector<std::vector<double>>& trajectories,
    double ridge_lambda = 1e-4,
    int epoch_window = 0) {
  if (trajectories.size() < 2) {
    DynamicalNormInductionReport empty;
    empty.n_steps = 0;
    empty.dim = trajectories.empty() ? 0 : static_cast<int>(trajectories[0].size());
    if (empty.dim > 0) {
      empty.candidate_meta_structure_basis.assign(static_cast<std::size_t>(empty.dim), 0.0);
    }
    return empty;
  }

  const std::size_t n_pairs = trajectories.size() - 1;
  std::vector<std::vector<double>> X0(n_pairs);
  std::vector<std::vector<double>> X1(n_pairs);
  for (std::size_t t = 0; t < n_pairs; ++t) {
    X0[t] = trajectories[t];
    X1[t] = trajectories[t + 1];
  }
  return induce_dynamical_meta_norm_snapshots(X0, X1, ridge_lambda, epoch_window);
}

// ============================================================================
// (B) Generative-Formalism Inverse Maximum-Entropy & Equivalence-Class Induction
// ============================================================================

inline GenerativeNormInductionReport induce_generative_norm_class(
    const std::vector<std::vector<double>>& feature_matrix,
    const std::vector<double>& empirical_expectations,
    double obs_tolerance = 1e-2,
    double l2_reg = 1e-9,
    const std::vector<double>& baseline_prior = {},
    bool has_perturbation_or_sanction_evidence = false,
    int max_iterations = 200,
    double grad_tol = 1e-10) {
  GenerativeNormInductionReport report;
  report.requires_perturbation_or_sanction_evidence = !has_perturbation_or_sanction_evidence;

  const std::size_t K = feature_matrix.size();
  const std::size_t m = empirical_expectations.size();
  report.maxent_weights.assign(m, 0.0);
  report.fisher_eigenvalues.assign(m, 0.0);
  report.sloppy_eigenvector.assign(m, 0.0);
  if (K > 0) {
    report.induced_distribution.assign(K, 1.0 / static_cast<double>(K));
  }

  const double eps_obs = (std::isfinite(obs_tolerance) && obs_tolerance > 0.0)
                             ? obs_tolerance
                             : 1e-2;
  const double lambda = (std::isfinite(l2_reg) && l2_reg >= 0.0) ? l2_reg : 1e-9;
  const int max_iter = std::max(1, max_iterations);
  const double tol = (std::isfinite(grad_tol) && grad_tol > 0.0) ? grad_tol : 1e-10;

  if (K == 0 || m == 0) {
    report.ambiguity_radius = eps_obs / std::sqrt(1e-8);
    report.fisher_condition_number = 1e12;
    report.epistemic_status = "UNDERDETERMINED_OBSERVATIONAL";
    return report;
  }

  // Sanitize feature matrix Phi (K x m) and target expectations phi_emp (m).
  std::vector<std::vector<double>> Phi(K, std::vector<double>(m, 0.0));
  for (std::size_t k = 0; k < K; ++k) {
    for (std::size_t j = 0; j < m; ++j) {
      if (j < feature_matrix[k].size()) {
        Phi[k][j] = detail::finite_or(feature_matrix[k][j]);
      }
    }
  }
  std::vector<double> phi_emp(m, 0.0);
  for (std::size_t j = 0; j < m; ++j) {
    phi_emp[j] = detail::finite_or(empirical_expectations[j]);
  }

  // Sanitize baseline prior q (defaults to uniform 1/K).
  std::vector<double> q(K, 1.0 / static_cast<double>(K));
  if (baseline_prior.size() == K) {
    double q_sum = 0.0;
    for (std::size_t k = 0; k < K; ++k) {
      q[k] = detail::nonneg_finite(baseline_prior[k]);
      q_sum += q[k];
    }
    if (q_sum > 1e-15) {
      for (double& qk : q) qk /= q_sum;
    } else {
      q.assign(K, 1.0 / static_cast<double>(K));
    }
  }

  // Base log-weights: log(q_k * K), so for uniform q_k = 1/K, base_log_w[k] == 0.0 identically.
  std::vector<double> base_log_w(K, 0.0);
  std::vector<bool> active_profile(K, true);
  std::size_t active_profiles = 0;
  for (std::size_t k = 0; k < K; ++k) {
    if (q[k] > 0.0) {
      base_log_w[k] = std::log(q[k] * static_cast<double>(K));
      active_profile[k] = true;
      ++active_profiles;
    } else {
      base_log_w[k] = -std::numeric_limits<double>::infinity();
      active_profile[k] = false;
    }
  }

  if (active_profiles <= 1) {
    report.induced_distribution = q;
    report.ambiguity_radius = eps_obs / std::sqrt(1e-8);
    report.fisher_condition_number = 1e12;
    report.identifiable_rank = 0;
    report.sloppy_direction_fraction = 1.0;
    report.sloppy_eigenvector[0] = 1.0;
    report.epistemic_status = "UNDERDETERMINED_OBSERVATIONAL";
    return report;
  }

  // Helper evaluating objective J(theta), log-likelihood, p_theta, expected features mu(theta).
  struct EvalState {
    double objective = 0.0;
    double log_lik = 0.0;
    std::vector<double> p;
    std::vector<double> mu;
  };

  auto evaluate = [&](const std::vector<double>& theta) -> EvalState {
    EvalState st;
    st.p.assign(K, 0.0);
    st.mu.assign(m, 0.0);

    std::vector<double> logits(K, 0.0);
    double max_logit = -std::numeric_limits<double>::infinity();
    for (std::size_t k = 0; k < K; ++k) {
      if (!active_profile[k]) continue;
      double lg = base_log_w[k];
      for (std::size_t j = 0; j < m; ++j) {
        lg += theta[j] * Phi[k][j];
      }
      logits[k] = lg;
      if (lg > max_logit) max_logit = lg;
    }

    double sum_exp = 0.0;
    for (std::size_t k = 0; k < K; ++k) {
      if (!active_profile[k]) continue;
      const double w = std::exp(logits[k] - max_logit);
      st.p[k] = w;
      sum_exp += w;
    }
    const double inv_z = (sum_exp > 0.0 && std::isfinite(sum_exp)) ? (1.0 / sum_exp) : 0.0;
    const double log_z = max_logit + std::log(std::max(sum_exp, 1e-300));

    for (std::size_t k = 0; k < K; ++k) {
      if (!active_profile[k]) continue;
      st.p[k] *= inv_z;
      const double pk = st.p[k];
      for (std::size_t j = 0; j < m; ++j) {
        st.mu[j] += pk * Phi[k][j];
      }
    }

    const double linear_term = detail::dot_product(theta, phi_emp);
    const double reg_term = 0.5 * lambda * detail::dot_product(theta, theta);
    st.log_lik = detail::finite_or(linear_term - log_z, -1e12);
    st.objective = detail::finite_or(st.log_lik - reg_term, -1e12);
    return st;
  };

  auto compute_fisher = [&](const std::vector<double>& p,
                            const std::vector<double>& mu) -> calx::linalg::Matrix {
    calx::linalg::Matrix F(m);
    std::vector<double> diff(m, 0.0);
    for (std::size_t k = 0; k < K; ++k) {
      const double pk = p[k];
      if (pk <= 0.0) continue;
      for (std::size_t j = 0; j < m; ++j) {
        diff[j] = Phi[k][j] - mu[j];
      }
      for (std::size_t i = 0; i < m; ++i) {
        const double pi = pk * diff[i];
        for (std::size_t j = i; j < m; ++j) {
          F(i, j) += pi * diff[j];
        }
      }
    }
    for (std::size_t i = 0; i < m; ++i) {
      for (std::size_t j = 0; j < i; ++j) {
        F(i, j) = F(j, i);
      }
    }
    return F;
  };

  // Deterministic Newton-Raphson with Armijo backtracking line search.
  std::vector<double> theta(m, 0.0);
  EvalState cur = evaluate(theta);
  bool converged = false;
  int iter = 0;

  for (iter = 0; iter < max_iter; ++iter) {
    std::vector<double> grad(m, 0.0);
    double grad_inf = 0.0;
    for (std::size_t j = 0; j < m; ++j) {
      grad[j] = phi_emp[j] - cur.mu[j] - lambda * theta[j];
      grad_inf = std::max(grad_inf, std::fabs(grad[j]));
    }
    if (grad_inf <= tol) {
      converged = true;
      break;
    }

    calx::linalg::Matrix H = compute_fisher(cur.p, cur.mu);
    for (std::size_t j = 0; j < m; ++j) {
      H(j, j) += lambda;
    }

    std::vector<double> step = detail::solve_spd_vector(H, grad, 0.0);
    double directional = detail::dot_product(grad, step);
    if (!(directional > 0.0) || !std::isfinite(directional)) {
      step = grad;
      directional = detail::dot_product(grad, step);
    }

    // Trust-region cap to prevent logit overflow on near-boundary targets.
    const double step_norm = detail::l2_norm(step);
    if (step_norm > 25.0) {
      const double scale = 25.0 / step_norm;
      for (double& s : step) s *= scale;
      directional *= scale;
    }

    // Armijo backtracking line search.
    double alpha = 1.0;
    bool accepted = false;
    std::vector<double> next_theta(m, 0.0);
    EvalState next_st;
    for (int ls = 0; ls < 50; ++ls) {
      for (std::size_t j = 0; j < m; ++j) {
        next_theta[j] = theta[j] + alpha * step[j];
      }
      if (detail::l2_norm(next_theta) <= 1e4) {
        next_st = evaluate(next_theta);
        if (next_st.objective >= cur.objective + 1e-4 * alpha * directional) {
          accepted = true;
          break;
        }
      }
      alpha *= 0.5;
      if (alpha < 1e-14) break;
    }

    if (!accepted) {
      break;
    }

    double step_inf = 0.0;
    for (std::size_t j = 0; j < m; ++j) {
      step_inf = std::max(step_inf, std::fabs(next_theta[j] - theta[j]));
    }
    theta = std::move(next_theta);
    cur = std::move(next_st);

    if (step_inf < 1e-13 && grad_inf <= std::max(tol * 100.0, 1e-8)) {
      converged = true;
      ++iter;
      break;
    }
  }

  // Final gradient check if loop terminated at max_iter.
  if (!converged) {
    double grad_inf = 0.0;
    for (std::size_t j = 0; j < m; ++j) {
      grad_inf = std::max(grad_inf, std::fabs(phi_emp[j] - cur.mu[j] - lambda * theta[j]));
    }
    if (grad_inf <= std::max(tol * 10.0, 1e-7)) {
      converged = true;
    }
  }

  report.converged = converged;
  report.iterations = iter;
  report.maxent_weights = theta;
  report.induced_distribution = cur.p;
  report.log_likelihood = detail::finite_or(cur.log_lik);

  // Feature match error: ||E_{p_hat}[phi] - phi_emp||_2.
  double match_sq = 0.0;
  for (std::size_t j = 0; j < m; ++j) {
    const double diff = cur.mu[j] - phi_emp[j];
    match_sq += diff * diff;
  }
  report.feature_match_error = detail::finite_or(std::sqrt(match_sq));

  // KL divergence from baseline prior: KL(p_hat || q) >= 0.
  double kl = 0.0;
  for (std::size_t k = 0; k < K; ++k) {
    if (cur.p[k] > 1e-300 && q[k] > 1e-300) {
      kl += cur.p[k] * std::log(cur.p[k] / q[k]);
    }
  }
  report.kl_from_baseline = detail::nonneg_finite(kl);

  // Unregularized Fisher Information Matrix I(theta_hat) = Cov_{p_hat}(phi) spectral diagnostics.
  const calx::linalg::Matrix fisher = compute_fisher(cur.p, cur.mu);
  calx::linalg::SymmetricEigen eig;
  try {
    eig = calx::linalg::symmetric_eigen(fisher);
  } catch (...) {
    eig.values.assign(m, 0.0);
    eig.vectors = calx::linalg::Matrix::identity(m);
  }

  report.fisher_eigenvalues.resize(m);
  for (std::size_t j = 0; j < m; ++j) {
    report.fisher_eigenvalues[j] = detail::nonneg_finite(eig.values[j]);
  }
  for (std::size_t i = 0; i < m; ++i) {
    report.sloppy_eigenvector[i] = detail::finite_or(eig.vectors(i, 0));
  }
  detail::canonicalize_unit_vector(report.sloppy_eigenvector);
  if (detail::l2_norm(report.sloppy_eigenvector) <= 1e-12) {
    report.sloppy_eigenvector.assign(m, 0.0);
    report.sloppy_eigenvector[0] = 1.0;
  }

  const double lam_min = report.fisher_eigenvalues.front();
  const double lam_max = report.fisher_eigenvalues.back();

  // Identifiability threshold combining numerical sloppiness and observational tolerance.
  const double id_thresh = std::max({1e-6, 1e-4 * lam_max, eps_obs * eps_obs});
  int id_rank = 0;
  for (double ev : report.fisher_eigenvalues) {
    if (ev >= id_thresh) ++id_rank;
  }
  report.identifiable_rank = id_rank;
  report.sloppy_direction_fraction =
      detail::clamp_finite(static_cast<double>(m - static_cast<std::size_t>(id_rank)) /
                               static_cast<double>(m),
                           0.0, 1.0, 1.0);

  if (lam_max <= 1e-15) {
    report.fisher_condition_number = 1e12;
  } else {
    report.fisher_condition_number =
        detail::clamp_finite(lam_max / std::max(lam_min, 1e-12), 1.0, 1e12, 1e12);
  }
  report.ambiguity_radius =
      detail::finite_or(eps_obs / std::sqrt(std::max(lam_min, 1e-8)));

  // Epistemic status separating well-identified regularity, equivalence-class ambiguity,
  // and underdetermined/infeasible observational regimes.
  const bool infeasible = report.feature_match_error > std::max(eps_obs, 1e-2);
  const bool structurally_underdetermined =
      (m > active_profiles - 1) && (report.sloppy_direction_fraction >= 0.5);

  if (!report.converged || report.identifiable_rank == 0 || infeasible ||
      structurally_underdetermined) {
    report.epistemic_status = "UNDERDETERMINED_OBSERVATIONAL";
  } else if (report.identifiable_rank < static_cast<int>(m) ||
             report.sloppy_direction_fraction > 0.0 ||
             report.ambiguity_radius > 0.5 ||
             report.fisher_condition_number > 1e4) {
    report.epistemic_status = "EQUIVALENCE_CLASS_AMBIGUOUS";
  } else {
    report.epistemic_status = "WELL_IDENTIFIED_REGULARITY";
  }

  return report;
}

// ============================================================================
// (C) Relational Enforcement & Counterfactual Sanction Discriminator
// ============================================================================

inline EnforcementDiscriminationReport test_relational_enforcement(
    const std::vector<EnforcementEpisode>& episodes) {
  EnforcementDiscriminationReport report;
  const std::size_t n = episodes.size();
  if (n < 4) {
    if (n > 0) {
      double exit_sum = 0.0;
      for (const auto& ep : episodes) {
        exit_sum += detail::clamp_finite(ep.exit_attempted, 0.0, 1.0, 0.0);
      }
      report.exit_openness_rate = exit_sum / static_cast<double>(n);
    }
    report.enforcement_signature = "UNSTRUCTURED";
    return report;
  }

  std::vector<double> dev(n, 0.0);
  std::vector<double> peer(n, 0.0);
  std::vector<double> corr(n, 0.0);
  std::vector<double> exit_v(n, 0.0);

  double sum_d = 0.0;
  double sum_p = 0.0;
  double sum_c = 0.0;
  double sum_e = 0.0;
  double sum_p_exit = 0.0;
  double sum_p_no_exit = 0.0;
  std::size_t n_exit = 0;
  std::size_t n_no_exit = 0;

  for (std::size_t i = 0; i < n; ++i) {
    dev[i] = detail::nonneg_finite(episodes[i].deviation_magnitude);
    peer[i] = detail::nonneg_finite(episodes[i].peer_response_intensity);
    corr[i] = detail::finite_or(episodes[i].self_correction_next_step);
    exit_v[i] = detail::clamp_finite(episodes[i].exit_attempted, 0.0, 1.0, 0.0);

    sum_d += dev[i];
    sum_p += peer[i];
    sum_c += corr[i];
    sum_e += exit_v[i];

    if (exit_v[i] > 0.5) {
      sum_p_exit += peer[i];
      ++n_exit;
    } else {
      sum_p_no_exit += peer[i];
      ++n_no_exit;
    }
  }

  const double inv_n = 1.0 / static_cast<double>(n);
  const double mean_d = sum_d * inv_n;
  const double mean_p = sum_p * inv_n;
  const double mean_c = sum_c * inv_n;

  double var_d = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double dd = dev[i] - mean_d;
    var_d += dd * dd;
  }
  const double std_d = std::sqrt(var_d * inv_n);
  const double cv_d = (mean_d > 1e-12) ? (std_d / mean_d) : 0.0;

  report.deviation_peer_corr = detail::safe_pearson_corr(dev, peer);
  report.deviation_restoration_corr = detail::safe_pearson_corr(dev, corr);
  report.exit_openness_rate = detail::clamp_finite(sum_e * inv_n, 0.0, 1.0, 0.0);

  if (mean_p + mean_d > 1e-12) {
    report.sanction_asymmetry =
        detail::clamp_finite((mean_p - mean_d) / (mean_p + mean_d + 1e-6), -1.0, 1.0, 0.0);
  } else {
    report.sanction_asymmetry = 0.0;
  }

  const double penalty_ratio = mean_p / (mean_d + 1e-6);
  const bool active_peer = (mean_p > 1e-6) && (mean_p > 0.10 * (mean_d + 1e-6));
  const bool exit_suppressed = (report.exit_openness_rate < 0.05);
  const bool exit_open = !exit_suppressed;

  bool exit_retaliation = false;
  if (n_exit > 0 && n_no_exit > 0) {
    const double mean_p_exit = sum_p_exit / static_cast<double>(n_exit);
    const double mean_p_no_exit = sum_p_no_exit / static_cast<double>(n_no_exit);
    if (mean_p_exit > 3.0 * (mean_p_no_exit + 1e-6) && mean_p_exit > 2.5 * (mean_d + 1e-6)) {
      exit_retaliation = true;
    }
  }

  const bool coercive_extreme_suppressed =
      active_peer && exit_suppressed &&
      (report.sanction_asymmetry > 0.45 || penalty_ratio > 2.5);
  const bool coercive_variance_collapse =
      active_peer && exit_suppressed &&
      (report.deviation_peer_corr > 0.30 || mean_p > mean_d) &&
      (cv_d < 0.25 || report.sanction_asymmetry > 0.30);
  const bool coercive_overwhelming =
      active_peer && ((report.sanction_asymmetry > 0.65 && mean_p > 1.0) || exit_retaliation);

  if (coercive_extreme_suppressed || coercive_variance_collapse || coercive_overwhelming) {
    report.enforcement_signature = "COERCIVE_COMPLIANCE_CANDIDATE";
  } else if (active_peer && exit_open && report.deviation_peer_corr >= 0.40 &&
             (report.deviation_restoration_corr >= 0.10 || mean_c > 0.0)) {
    report.enforcement_signature = "RELATIONAL_NORMATIVE_ENFORCEMENT";
  } else if (report.deviation_restoration_corr >= 0.45 &&
             (report.deviation_peer_corr < 0.35 || !active_peer)) {
    report.enforcement_signature = "HABITUAL_REGULARITY";
  } else {
    report.enforcement_signature = "UNSTRUCTURED";
  }

  return report;
}

// ============================================================================
// (D) Cross-Formalism Epistemic Identifiability & Norm-Taxonomy Adjudicator
// ============================================================================

inline EmpiricalNormAdjudicationReport adjudicate_empirical_norm(
    const DynamicalNormInductionReport& dyn,
    const GenerativeNormInductionReport& gen,
    const EnforcementDiscriminationReport& enf = {},
    bool has_enforcement_or_perturbation_data = false) {
  EmpiricalNormAdjudicationReport out;

  const double dyn_quality = detail::clamp_finite(dyn.one_step_r2, 0.0, 1.0, 0.0);
  const double gen_id_frac =
      detail::clamp_finite(1.0 - gen.sloppy_direction_fraction, 0.0, 1.0, 0.0);
  const double amb_penalty =
      1.0 / (1.0 + detail::nonneg_finite(gen.ambiguity_radius));
  const bool perturbation_ready =
      has_enforcement_or_perturbation_data || !gen.requires_perturbation_or_sanction_evidence;

  out.perturbation_evidence_sufficient = perturbation_ready;

  // Observational equivalence risk captures both Fisher sloppiness and missing perturbation data.
  double eq_risk = 1.0 - gen_id_frac * amb_penalty;
  if (!perturbation_ready) {
    eq_risk = std::max(eq_risk, 0.5);
  }
  out.observational_equivalence_risk = detail::clamp_finite(eq_risk, 0.0, 1.0, 1.0);

  const double evidence_factor = perturbation_ready ? 1.0 : 0.5;
  out.identifiability_confidence = detail::clamp_finite(
      evidence_factor * (0.5 * dyn_quality + 0.5 * gen_id_frac * amb_penalty), 0.0, 1.0, 0.0);

  if (has_enforcement_or_perturbation_data &&
      enf.enforcement_signature == "COERCIVE_COMPLIANCE_CANDIDATE") {
    out.norm_taxonomy_verdict = "COERCED_COMPLIANCE";
  } else if (has_enforcement_or_perturbation_data &&
             enf.enforcement_signature == "RELATIONAL_NORMATIVE_ENFORCEMENT" &&
             (dyn.induced_classification == "ENDOGENOUS_RESTORING_NORM_CANDIDATE" ||
              dyn.induced_classification == "FOURTH_CHANNEL_RULE_SHIFT") &&
             gen.epistemic_status != "UNDERDETERMINED_OBSERVATIONAL") {
    out.norm_taxonomy_verdict = "LIVING_REFLEXIVE_NORM";
  } else if (dyn.induced_classification == "EXOGENOUS_CONFINEMENT_CANDIDATE" &&
             (!has_enforcement_or_perturbation_data ||
              enf.enforcement_signature != "RELATIONAL_NORMATIVE_ENFORCEMENT")) {
    out.norm_taxonomy_verdict = "EXOGENOUS_CONSTRAINT";
  } else if ((has_enforcement_or_perturbation_data &&
              enf.enforcement_signature == "HABITUAL_REGULARITY") ||
             (gen.epistemic_status == "WELL_IDENTIFIED_REGULARITY" &&
              dyn.induced_classification == "PASSIVE_DRIFT_OR_NOISE")) {
    out.norm_taxonomy_verdict = "STATISTICAL_REGULARITY";
  } else if (gen.epistemic_status == "WELL_IDENTIFIED_REGULARITY" && !perturbation_ready) {
    // Passive observational frequencies alone can establish a regularity, not a living norm.
    out.norm_taxonomy_verdict = "STATISTICAL_REGULARITY";
  } else {
    out.norm_taxonomy_verdict = "UNIDENTIFIABLE_OR_AMBIGUOUS";
  }

  return out;
}

}  // namespace klimax::induce
