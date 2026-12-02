// Formal Climate-Change Detection and Attribution via Regularized Optimal
// Fingerprinting (Hasselmann 1979; Allen & Tett 1999; Allen & Stott 2003;
// Ledoit & Wolf 2004; Ribes et al. 2013) and AR(1)-Corrected Signal-to-Noise
// Time of Emergence (Hawkins & Sutton 2012; Frame et al. 2017).
//
// Module: climate::attribution (ADR 0197).
// Strictly pure header-only C++20 depending ONLY on the C++20 standard library:
// zero external libraries, zero file/network/stdout I/O, zero raw new/delete,
// complete NaN/Inf/domain input validation, finite JSON-safe outputs.
//
// Three core engines:
//   1. estimate_regularized_covariance (+ from explicit covariance matrix):
//      Empirical internal-variability covariance S, exact Ledoit-Wolf / Ribes
//      analytical shrinkage intensity lambda_hat in [0, 1] toward scaled
//      identity mu * I_p, guaranteed SPD regularized covariance Sigma_reg,
//      exact Jacobi eigendecomposition, condition number, Bretherton effective
//      degrees of freedom, and optional EOF truncation k_eof.
//   2. attribute_climate_fingerprint:
//      Pre-whitening via Sigma_reg^{-1/2} (or leading k_eof EOFs), Generalized
//      Least Squares (GLS / Ordinary Optimal Fingerprinting) and Total Least
//      Squares (TLS / Allen-Stott 2003) with finite-ensemble scaling sqrt(n_m),
//      exact finite-sample Fieller/Allen-Stott/Ribes 90% and 95% confidence
//      intervals, Allen-Tett (1999) chi-square residual consistency test (exact
//      regularized upper incomplete gamma + Wilson-Hilferty diagnostic), and
//      formal IPCC per-signal Detection & Attribution verdicts.
//   3. compute_time_of_emergence:
//      Baseline internal variability sigma_nat with AR(1)-adjusted effective
//      noise sigma_eff to prevent autocorrelation-induced false early emergence,
//      smoothed forced signal S(t) (LOESS, polynomial, or rolling mean),
//      SNR(t) = S(t) / sigma_eff, exact persistent Time of Emergence T_ToE for
//      S/N = 1, 2, 3, and Frame et al. EmergenceStatus classification.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace climate::attribution {

// ============================================================================
// Internal Self-Contained Linear Algebra & Statistical Special Functions
// ============================================================================

namespace detail {

inline bool is_valid_matrix(const std::vector<std::vector<double>>& M,
                            std::size_t expected_rows,
                            std::size_t expected_cols) noexcept {
  if (M.size() != expected_rows) return false;
  for (const auto& row : M) {
    if (row.size() != expected_cols) return false;
    for (double v : row) {
      if (!std::isfinite(v)) return false;
    }
  }
  return true;
}

inline bool is_finite_vec(const std::vector<double>& v) noexcept {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

inline std::vector<std::vector<double>> make_identity(std::size_t n) {
  std::vector<std::vector<double>> I(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) I[i][i] = 1.0;
  return I;
}

inline std::vector<std::vector<double>> mat_mul(const std::vector<std::vector<double>>& A,
                                                const std::vector<std::vector<double>>& B) {
  const std::size_t m = A.size();
  const std::size_t k = (m > 0) ? A[0].size() : 0;
  const std::size_t n = (k > 0 && !B.empty()) ? B[0].size() : 0;
  std::vector<std::vector<double>> C(m, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t r = 0; r < k; ++r) {
      const double air = A[i][r];
      if (air == 0.0) continue;
      for (std::size_t j = 0; j < n; ++j) {
        C[i][j] += air * B[r][j];
      }
    }
  }
  return C;
}

inline std::vector<double> mat_vec(const std::vector<std::vector<double>>& A,
                                   const std::vector<double>& x) {
  const std::size_t m = A.size();
  const std::size_t n = x.size();
  std::vector<double> y(m, 0.0);
  for (std::size_t i = 0; i < m; ++i) {
    double acc = 0.0;
    for (std::size_t j = 0; j < n; ++j) acc += A[i][j] * x[j];
    y[i] = acc;
  }
  return y;
}

// Exact symmetric cyclic Jacobi eigendecomposition:
//   A = V * diag(eigenvalues) * V^T
// Eigenvalues are sorted DESCENDING; column j of V (i.e. V[i][j]) is eigenvector j.
struct SymmetricEigenResult {
  bool ok = false;
  std::vector<double> eigenvalues;                  // length n, descending
  std::vector<std::vector<double>> eigenvectors;    // n x n, columns are eigenvectors
};

inline SymmetricEigenResult jacobi_eigen_symmetric(std::vector<std::vector<double>> A,
                                                   int max_sweeps = 120) {
  SymmetricEigenResult res;
  const std::size_t n = A.size();
  if (n == 0) return res;
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n) return res;
    for (std::size_t j = 0; j < n; ++j) {
      if (!std::isfinite(A[i][j])) return res;
    }
  }

  // Symmetrize and compute Frobenius scale.
  double frob2 = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    frob2 += A[i][i] * A[i][i];
    for (std::size_t j = i + 1; j < n; ++j) {
      const double avg = 0.5 * (A[i][j] + A[j][i]);
      A[i][j] = avg;
      A[j][i] = avg;
      frob2 += 2.0 * avg * avg;
    }
  }
  const double scale = std::sqrt(frob2 / static_cast<double>(n));
  const double stop_off2 = 1e-28 * std::max(1.0, scale * scale);
  const double skip_apq = 1e-16 * std::max(1.0, scale);

  std::vector<std::vector<double>> V = make_identity(n);

  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double off2 = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        off2 += A[i][j] * A[i][j];
      }
    }
    if (off2 <= stop_off2) break;

    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = A[p][q];
        if (std::fabs(apq) <= skip_apq) continue;
        const double tau = (A[q][q] - A[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0)
                             ? (1.0 / (tau + std::hypot(1.0, tau)))
                             : (-1.0 / (-tau + std::hypot(1.0, tau)));
        const double c = 1.0 / std::hypot(1.0, t);
        const double s = t * c;
        const double app = A[p][p];
        const double aqq = A[q][q];
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = 0.0;
        A[q][p] = 0.0;

        for (std::size_t k = 0; k < n; ++k) {
          if (k == p || k == q) continue;
          const double akp = A[k][p];
          const double akq = A[k][q];
          const double nkp = c * akp - s * akq;
          const double nkq = s * akp + c * akq;
          A[k][p] = nkp;
          A[p][k] = nkp;
          A[k][q] = nkq;
          A[q][k] = nkq;
        }
        for (std::size_t k = 0; k < n; ++k) {
          const double vkp = V[k][p];
          const double vkq = V[k][q];
          V[k][p] = c * vkp - s * vkq;
          V[k][q] = s * vkp + c * vkq;
        }
      }
    }
  }

  std::vector<std::size_t> order(n);
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(),
            [&](std::size_t a, std::size_t b) { return A[a][a] > A[b][b]; });

  res.eigenvalues.resize(n);
  res.eigenvectors.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t col = 0; col < n; ++col) {
    const std::size_t src = order[col];
    res.eigenvalues[col] = A[src][src];
    for (std::size_t row = 0; row < n; ++row) {
      res.eigenvectors[row][col] = V[row][src];
    }
  }
  res.ok = true;
  return res;
}

// Gauss-Jordan matrix inversion with partial pivoting.
inline bool invert_matrix(const std::vector<std::vector<double>>& A,
                          std::vector<std::vector<double>>& inv_out) {
  const std::size_t n = A.size();
  if (n == 0) return false;
  std::vector<std::vector<double>> aug(n, std::vector<double>(2 * n, 0.0));
  double max_entry = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n) return false;
    for (std::size_t j = 0; j < n; ++j) {
      if (!std::isfinite(A[i][j])) return false;
      aug[i][j] = A[i][j];
      max_entry = std::max(max_entry, std::fabs(A[i][j]));
    }
    aug[i][n + i] = 1.0;
  }
  if (max_entry <= 0.0) return false;
  const double piv_tol = 1e-15 * max_entry;

  for (std::size_t c = 0; c < n; ++c) {
    std::size_t piv = c;
    double best = std::fabs(aug[c][c]);
    for (std::size_t r = c + 1; r < n; ++r) {
      const double v = std::fabs(aug[r][c]);
      if (v > best) {
        best = v;
        piv = r;
      }
    }
    if (!std::isfinite(best) || best <= piv_tol) return false;
    if (piv != c) std::swap(aug[c], aug[piv]);
    const double inv_diag = 1.0 / aug[c][c];
    for (std::size_t j = c; j < 2 * n; ++j) aug[c][j] *= inv_diag;
    for (std::size_t r = 0; r < n; ++r) {
      if (r == c) continue;
      const double f = aug[r][c];
      if (f == 0.0) continue;
      for (std::size_t j = c; j < 2 * n; ++j) aug[r][j] -= f * aug[c][j];
    }
  }
  inv_out.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (!std::isfinite(aug[i][n + j])) return false;
      inv_out[i][j] = aug[i][n + j];
    }
  }
  return true;
}

// Solve small linear system A * x = b via Gaussian elimination with partial pivoting.
inline bool solve_linear_system(std::vector<std::vector<double>> A,
                                std::vector<double> b,
                                std::vector<double>& x_out) {
  const std::size_t n = b.size();
  x_out.assign(n, 0.0);
  if (n == 0) return true;
  if (!is_valid_matrix(A, n, n) || !is_finite_vec(b)) return false;

  double max_entry = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) max_entry = std::max(max_entry, std::fabs(A[i][j]));
  }
  if (max_entry <= 0.0) return false;
  const double piv_tol = 1e-15 * max_entry;

  for (std::size_t c = 0; c < n; ++c) {
    std::size_t piv = c;
    double best = std::fabs(A[c][c]);
    for (std::size_t r = c + 1; r < n; ++r) {
      const double v = std::fabs(A[r][c]);
      if (v > best) {
        best = v;
        piv = r;
      }
    }
    if (!std::isfinite(best) || best <= piv_tol) return false;
    if (piv != c) {
      std::swap(A[c], A[piv]);
      std::swap(b[c], b[piv]);
    }
    const double diag = A[c][c];
    for (std::size_t r = c + 1; r < n; ++r) {
      const double f = A[r][c] / diag;
      if (f == 0.0) continue;
      A[r][c] = 0.0;
      for (std::size_t j = c + 1; j < n; ++j) A[r][j] -= f * A[c][j];
      b[r] -= f * b[c];
    }
  }
  for (std::size_t r = n; r-- > 0;) {
    double sum = b[r];
    for (std::size_t j = r + 1; j < n; ++j) sum -= A[r][j] * x_out[j];
    const double xr = sum / A[r][r];
    if (!std::isfinite(xr)) return false;
    x_out[r] = xr;
  }
  return true;
}

// Standard normal CDF Phi(z) and high-precision inverse normal CDF Phi^{-1}(p).
inline double normal_cdf(double z) noexcept {
  return 0.5 * std::erfc(-z / std::numbers::sqrt2);
}

inline double normal_quantile(double p) noexcept {
  if (!std::isfinite(p)) return 0.0;
  p = std::clamp(p, 1e-15, 1.0 - 1e-15);
  // Acklam's rational approximation + 2 Halley iterations (< 1e-15 error).
  constexpr double a1 = -3.969683028665376e+01;
  constexpr double a2 = 2.209460984245205e+02;
  constexpr double a3 = -2.759285104469687e+02;
  constexpr double a4 = 1.383577518672690e+02;
  constexpr double a5 = -3.066479806614716e+01;
  constexpr double a6 = 2.506628277459239e+00;

  constexpr double b1 = -5.447609879822406e+01;
  constexpr double b2 = 1.615858368580409e+02;
  constexpr double b3 = -1.556989798598866e+02;
  constexpr double b4 = 6.680131188771972e+01;
  constexpr double b5 = -1.328068155288572e+01;

  constexpr double c1 = -7.784894002430293e-03;
  constexpr double c2 = -3.223964580411365e-01;
  constexpr double c3 = -2.400758277161838e+00;
  constexpr double c4 = -2.549732539343734e+00;
  constexpr double c5 = 4.374664141464968e+00;
  constexpr double c6 = 2.938163982698783e+00;

  constexpr double d1 = 7.784695709041462e-03;
  constexpr double d2 = 3.224671290700398e-01;
  constexpr double d3 = 2.445134137142996e+00;
  constexpr double d4 = 3.754408661907416e+00;

  constexpr double p_low = 0.02425;
  constexpr double p_high = 1.0 - p_low;

  double x = 0.0;
  if (p < p_low) {
    const double q = std::sqrt(-2.0 * std::log(p));
    x = (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
        ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  } else if (p <= p_high) {
    const double q = p - 0.5;
    const double r = q * q;
    x = (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q /
        (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
  } else {
    const double q = std::sqrt(-2.0 * std::log(1.0 - p));
    x = -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
        ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  }

  // Two Halley refinement steps.
  const double inv_sqrt_2pi = 1.0 / std::sqrt(2.0 * std::numbers::pi);
  for (int it = 0; it < 2; ++it) {
    const double err = normal_cdf(x) - p;
    const double pdf = inv_sqrt_2pi * std::exp(-0.5 * x * x);
    if (pdf <= 1e-300) break;
    const double u = err / pdf;
    x -= u / (1.0 + 0.5 * x * u);
  }
  return x;
}

// Regularized lower incomplete gamma P(a, x) and upper incomplete gamma Q(a, x) = 1 - P(a, x).
// Uses series expansion for x < a + 1 and Lentz modified continued fraction for x >= a + 1.
inline double gamma_p_series(double a, double x) noexcept {
  if (x <= 0.0) return 0.0;
  const double gln = std::lgamma(a);
  double ap = a;
  double term = 1.0 / a;
  double sum = term;
  for (int n = 1; n <= 500; ++n) {
    ap += 1.0;
    term *= x / ap;
    sum += term;
    if (std::fabs(term) <= std::fabs(sum) * 1e-15) break;
  }
  const double log_pref = -x + a * std::log(x) - gln;
  if (log_pref < -740.0) return 0.0;
  return std::clamp(sum * std::exp(log_pref), 0.0, 1.0);
}

inline double gamma_q_cf(double a, double x) noexcept {
  const double gln = std::lgamma(a);
  constexpr double tiny = 1e-30;
  double b = x + 1.0 - a;
  double c = 1.0 / tiny;
  double d = (std::fabs(b) < tiny) ? (1.0 / tiny) : (1.0 / b);
  double h = d;
  for (int i = 1; i <= 500; ++i) {
    const double an = -static_cast<double>(i) * (static_cast<double>(i) - a);
    b += 2.0;
    d = an * d + b;
    if (std::fabs(d) < tiny) d = tiny;
    c = b + an / c;
    if (std::fabs(c) < tiny) c = tiny;
    d = 1.0 / d;
    const double del = d * c;
    h *= del;
    if (std::fabs(del - 1.0) <= 1e-15) break;
  }
  const double log_pref = -x + a * std::log(x) - gln;
  if (log_pref < -740.0) return 0.0;
  return std::clamp(std::exp(log_pref) * h, 0.0, 1.0);
}

// Exact upper-tail chi-square p-value P(chi^2_df >= x).
inline double chi2_upper_tail(double x, double df) noexcept {
  if (!std::isfinite(x) || !std::isfinite(df) || df <= 0.0) return 0.0;
  if (x <= 0.0) return 1.0;
  const double a = 0.5 * df;
  const double half_x = 0.5 * x;
  if (half_x < a + 1.0) {
    return std::clamp(1.0 - gamma_p_series(a, half_x), 0.0, 1.0);
  }
  return gamma_q_cf(a, half_x);
}

// Wilson-Hilferty cube-root normal z-score for chi^2_df.
inline double wilson_hilferty_z(double x, double df) noexcept {
  if (!std::isfinite(x) || !std::isfinite(df) || df <= 0.0) return 0.0;
  const double ratio = std::max(0.0, x) / df;
  const double two_over_9df = 2.0 / (9.0 * df);
  return (std::cbrt(ratio) - (1.0 - two_over_9df)) / std::sqrt(two_over_9df);
}

}  // namespace detail

// ============================================================================
// 1. Regularized Internal-Variability Covariance Estimation
//    (Ledoit & Wolf 2004; Ribes et al. 2013 Regularized Optimal Fingerprinting)
// ============================================================================

struct RegularizedCovarianceConfig {
  bool center_samples = true;        // Subtract sample mean from control realizations
  int k_eof = 0;                     // 0 = full regularized rank p; >0 = truncate to leading k_eof EOFs
  double shrinkage_override = -1.0;  // < 0 uses exact Ledoit-Wolf analytical shrinkage; [0, 1] forces lambda
  double min_eigenvalue_floor = 1e-12;
};

struct RegularizedCovarianceReport {
  bool ok = false;
  int p = 0;                                        // Observation space dimension
  int n_control_samples = 0;                        // Number of control realizations (0 if from explicit matrix)
  int rank_empirical = 0;                           // Numerical rank of empirical covariance S
  int k_eof_used = 0;                               // Active EOF dimension k (<= p)
  double shrinkage_intensity = 0.0;                 // Ledoit-Wolf lambda_hat in [0, 1]
  double target_mu = 0.0;                           // Scaled identity target mu = tr(S) / p
  double empirical_distance_sq = 0.0;               // d^2 = ||S - mu*I||_p^2
  double variance_estimate_b2 = 0.0;                // Ledoit-Wolf b^2 <= d^2
  double condition_number = 0.0;                    // lambda_1 / lambda_k of Sigma_reg
  double effective_dof = 0.0;                       // Bretherton N_eff = (tr Sigma)^2 / tr(Sigma^2)
  bool strictly_spd = false;
  std::vector<double> sample_mean;                  // Length p
  std::vector<std::vector<double>> empirical_cov;   // p x p empirical S
  std::vector<std::vector<double>> regularized_cov; // p x p Sigma_reg = (1-lambda)*S + lambda*mu*I
  std::vector<double> eigenvalues;                  // Descending eigenvalues of Sigma_reg (length p)
  std::vector<std::vector<double>> eigenvectors;    // p x p columns are EOFs of Sigma_reg
};

// Estimate regularized SPD internal-variability covariance from control-ensemble matrix
// Z in R^{N_ctl x p} (each row is one independent control realization).
inline RegularizedCovarianceReport estimate_regularized_covariance(
    const std::vector<std::vector<double>>& control_samples,
    const RegularizedCovarianceConfig& cfg = {}) {
  RegularizedCovarianceReport rep;
  const std::size_t N = control_samples.size();
  const std::size_t min_n = cfg.center_samples ? 2u : 1u;
  if (N < min_n) return rep;
  const std::size_t p = control_samples[0].size();
  if (p == 0) return rep;
  if (!detail::is_valid_matrix(control_samples, N, p)) return rep;
  if (!std::isfinite(cfg.min_eigenvalue_floor) || cfg.min_eigenvalue_floor < 0.0) return rep;
  if (cfg.shrinkage_override >= 0.0 &&
      (!std::isfinite(cfg.shrinkage_override) || cfg.shrinkage_override > 1.0)) {
    return rep;
  }

  rep.p = static_cast<int>(p);
  rep.n_control_samples = static_cast<int>(N);

  // Compute sample mean and centered matrix X_c.
  rep.sample_mean.assign(p, 0.0);
  if (cfg.center_samples) {
    for (std::size_t i = 0; i < N; ++i) {
      for (std::size_t j = 0; j < p; ++j) rep.sample_mean[j] += control_samples[i][j];
    }
    const double inv_n = 1.0 / static_cast<double>(N);
    for (std::size_t j = 0; j < p; ++j) rep.sample_mean[j] *= inv_n;
  }

  std::vector<std::vector<double>> Xc(N, std::vector<double>(p, 0.0));
  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = 0; j < p; ++j) {
      Xc[i][j] = control_samples[i][j] - rep.sample_mean[j];
    }
  }

  // Empirical unbiased sample covariance S = (1 / dof) * Xc^T Xc.
  const double dof = static_cast<double>(cfg.center_samples ? (N - 1) : N);
  const double inv_dof = 1.0 / dof;
  rep.empirical_cov.assign(p, std::vector<double>(p, 0.0));
  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = 0; j < p; ++j) {
      const double xij = Xc[i][j];
      for (std::size_t k = j; k < p; ++k) {
        rep.empirical_cov[j][k] += xij * Xc[i][k];
      }
    }
  }
  double trace_S = 0.0;
  double frob2_S = 0.0;
  for (std::size_t j = 0; j < p; ++j) {
    rep.empirical_cov[j][j] *= inv_dof;
    trace_S += rep.empirical_cov[j][j];
    frob2_S += rep.empirical_cov[j][j] * rep.empirical_cov[j][j];
    for (std::size_t k = j + 1; k < p; ++k) {
      rep.empirical_cov[j][k] *= inv_dof;
      rep.empirical_cov[k][j] = rep.empirical_cov[j][k];
      frob2_S += 2.0 * rep.empirical_cov[j][k] * rep.empirical_cov[j][k];
    }
  }

  const double pd = static_cast<double>(p);
  const double mu = trace_S / pd;
  if (!std::isfinite(mu) || mu <= 0.0) {
    // Degenerate zero-variance control ensemble.
    return rep;
  }
  rep.target_mu = mu;

  // Ledoit & Wolf (2004) / Ribes et al. (2013) analytical shrinkage constants:
  // Scaled rows y_i = sqrt(N / dof) * x_i satisfy (1 / N) sum_i y_i y_i^T = S exactly,
  // guaranteeing non-negative sum_i ||y_i y_i^T - S||_F^2 = sum_i ||y_i||_2^4 - N ||S||_F^2.
  const double d2 = std::max(0.0, frob2_S / pd - mu * mu);
  const double scale_row2 = static_cast<double>(N) / dof;
  double sum_norm4 = 0.0;
  for (std::size_t i = 0; i < N; ++i) {
    double norm2 = 0.0;
    for (std::size_t j = 0; j < p; ++j) norm2 += Xc[i][j] * Xc[i][j];
    norm2 *= scale_row2;
    sum_norm4 += norm2 * norm2;
  }
  const double nd = static_cast<double>(N);
  const double b_bar2 =
      std::max(0.0, (sum_norm4 - nd * frob2_S) / (nd * nd * pd));
  const double b2 = std::min(b_bar2, d2);

  rep.empirical_distance_sq = d2;
  rep.variance_estimate_b2 = b2;

  double lambda_hat = 1.0;
  if (cfg.shrinkage_override >= 0.0) {
    lambda_hat = std::clamp(cfg.shrinkage_override, 0.0, 1.0);
  } else if (d2 > 1e-30 * mu * mu) {
    lambda_hat = std::clamp(b2 / d2, 0.0, 1.0);
  } else {
    lambda_hat = 1.0;
  }

  // Empirical rank check for diagnostics.
  const auto emp_eig = detail::jacobi_eigen_symmetric(rep.empirical_cov);
  if (!emp_eig.ok) return rep;
  const double emp_max = std::max(1e-30, emp_eig.eigenvalues.front());
  int rank_emp = 0;
  for (double ev : emp_eig.eigenvalues) {
    if (ev > 1e-11 * emp_max) ++rank_emp;
  }
  rep.rank_empirical = rank_emp;

  // Guard degenerate collinear rank-deficient control sets when automatic shrinkage is used.
  if (cfg.shrinkage_override < 0.0 && rank_emp < static_cast<int>(p) && lambda_hat < 1e-6) {
    lambda_hat = 1e-6;
  }
  rep.shrinkage_intensity = lambda_hat;

  // Regularized covariance: Sigma_reg = (1 - lambda_hat) * S + lambda_hat * mu * I_p.
  rep.regularized_cov.assign(p, std::vector<double>(p, 0.0));
  const double w_emp = 1.0 - lambda_hat;
  const double w_tgt = lambda_hat * mu;
  for (std::size_t i = 0; i < p; ++i) {
    for (std::size_t j = 0; j < p; ++j) {
      rep.regularized_cov[i][j] = w_emp * rep.empirical_cov[i][j];
    }
    rep.regularized_cov[i][i] += w_tgt;
  }

  const auto reg_eig = detail::jacobi_eigen_symmetric(rep.regularized_cov);
  if (!reg_eig.ok) return rep;
  rep.eigenvalues = reg_eig.eigenvalues;
  rep.eigenvectors = reg_eig.eigenvectors;

  // Determine active EOF truncation dimension k_eof_used.
  int k_used = static_cast<int>(p);
  if (cfg.k_eof > 0 && cfg.k_eof < static_cast<int>(p)) {
    k_used = cfg.k_eof;
  }
  rep.k_eof_used = k_used;

  const double ev_max = rep.eigenvalues.front();
  const double ev_min_full = rep.eigenvalues.back();
  const double ev_min_active = rep.eigenvalues[static_cast<std::size_t>(k_used - 1)];
  rep.strictly_spd = (ev_min_full > cfg.min_eigenvalue_floor * std::max(1.0, ev_max));
  if (ev_min_active <= 0.0) return rep;

  rep.condition_number = ev_max / ev_min_active;

  // Bretherton et al. (1999) effective degrees of freedom: (sum lambda_j)^2 / (sum lambda_j^2).
  double sum_ev = 0.0;
  double sum_ev2 = 0.0;
  for (int j = 0; j < k_used; ++j) {
    const double ev = rep.eigenvalues[static_cast<std::size_t>(j)];
    sum_ev += ev;
    sum_ev2 += ev * ev;
  }
  rep.effective_dof = (sum_ev2 > 0.0) ? ((sum_ev * sum_ev) / sum_ev2) : 0.0;
  rep.ok = true;
  return rep;
}

// Build RegularizedCovarianceReport directly from an explicit symmetric p x p covariance Sigma_0.
inline RegularizedCovarianceReport estimate_regularized_covariance_from_matrix(
    const std::vector<std::vector<double>>& sigma0,
    const RegularizedCovarianceConfig& cfg = {}) {
  RegularizedCovarianceReport rep;
  const std::size_t p = sigma0.size();
  if (p == 0 || !detail::is_valid_matrix(sigma0, p, p)) return rep;
  if (!std::isfinite(cfg.min_eigenvalue_floor) || cfg.min_eigenvalue_floor < 0.0) return rep;
  if (cfg.shrinkage_override >= 0.0 &&
      (!std::isfinite(cfg.shrinkage_override) || cfg.shrinkage_override > 1.0)) {
    return rep;
  }

  rep.p = static_cast<int>(p);
  rep.n_control_samples = 0;
  rep.sample_mean.assign(p, 0.0);
  rep.empirical_cov.assign(p, std::vector<double>(p, 0.0));

  double trace_S = 0.0;
  double frob2_S = 0.0;
  for (std::size_t i = 0; i < p; ++i) {
    rep.empirical_cov[i][i] = sigma0[i][i];
    trace_S += rep.empirical_cov[i][i];
    frob2_S += rep.empirical_cov[i][i] * rep.empirical_cov[i][i];
    for (std::size_t j = i + 1; j < p; ++j) {
      const double avg = 0.5 * (sigma0[i][j] + sigma0[j][i]);
      rep.empirical_cov[i][j] = avg;
      rep.empirical_cov[j][i] = avg;
      frob2_S += 2.0 * avg * avg;
    }
  }

  const double pd = static_cast<double>(p);
  const double mu = trace_S / pd;
  if (!std::isfinite(mu) || mu <= 0.0) return rep;
  rep.target_mu = mu;
  rep.empirical_distance_sq = std::max(0.0, frob2_S / pd - mu * mu);
  rep.variance_estimate_b2 = 0.0;

  const auto emp_eig = detail::jacobi_eigen_symmetric(rep.empirical_cov);
  if (!emp_eig.ok) return rep;
  const double emp_max = std::max(1e-30, emp_eig.eigenvalues.front());
  int rank_emp = 0;
  for (double ev : emp_eig.eigenvalues) {
    if (ev > 1e-11 * emp_max) ++rank_emp;
  }
  rep.rank_empirical = rank_emp;

  double lambda_use = 0.0;
  if (cfg.shrinkage_override >= 0.0) {
    lambda_use = std::clamp(cfg.shrinkage_override, 0.0, 1.0);
  } else if (emp_eig.eigenvalues.back() <= cfg.min_eigenvalue_floor * std::max(1.0, emp_max)) {
    // Minimal shrinkage needed to lift non-positive eigenvalues cleanly above floor.
    const double ev_min = emp_eig.eigenvalues.back();
    const double target_min = std::max(cfg.min_eigenvalue_floor * emp_max, 1e-9 * mu);
    if (mu > ev_min) {
      lambda_use = std::clamp((target_min - ev_min) / (mu - ev_min), 1e-6, 1.0);
    } else {
      lambda_use = 1.0;
    }
  }
  rep.shrinkage_intensity = lambda_use;

  rep.regularized_cov.assign(p, std::vector<double>(p, 0.0));
  const double w_emp = 1.0 - lambda_use;
  const double w_tgt = lambda_use * mu;
  for (std::size_t i = 0; i < p; ++i) {
    for (std::size_t j = 0; j < p; ++j) {
      rep.regularized_cov[i][j] = w_emp * rep.empirical_cov[i][j];
    }
    rep.regularized_cov[i][i] += w_tgt;
  }

  const auto reg_eig = detail::jacobi_eigen_symmetric(rep.regularized_cov);
  if (!reg_eig.ok) return rep;
  rep.eigenvalues = reg_eig.eigenvalues;
  rep.eigenvectors = reg_eig.eigenvectors;

  int k_used = static_cast<int>(p);
  if (cfg.k_eof > 0 && cfg.k_eof < static_cast<int>(p)) k_used = cfg.k_eof;
  rep.k_eof_used = k_used;

  const double ev_max = rep.eigenvalues.front();
  const double ev_min_full = rep.eigenvalues.back();
  const double ev_min_active = rep.eigenvalues[static_cast<std::size_t>(k_used - 1)];
  rep.strictly_spd = (ev_min_full > cfg.min_eigenvalue_floor * std::max(1.0, ev_max));
  if (ev_min_active <= 0.0) return rep;

  rep.condition_number = ev_max / ev_min_active;
  double sum_ev = 0.0;
  double sum_ev2 = 0.0;
  for (int j = 0; j < k_used; ++j) {
    const double ev = rep.eigenvalues[static_cast<std::size_t>(j)];
    sum_ev += ev;
    sum_ev2 += ev * ev;
  }
  rep.effective_dof = (sum_ev2 > 0.0) ? ((sum_ev * sum_ev) / sum_ev2) : 0.0;
  rep.ok = true;
  return rep;
}

// ============================================================================
// 2. Optimal Fingerprinting: GLS (Hasselmann / Allen-Tett) & TLS (Allen-Stott)
// ============================================================================

enum class AttributionVerdict {
  NotDetected,           // beta_lo <= 0 (or confidence interval unbounded)
  DetectedUnderestimated,// beta_lo > 1.0 (model underestimates observed forced signal)
  DetectedAndAttributed, // 0 < beta_lo <= 1.0 <= beta_hi (detected & consistent with forced model)
  DetectedOverestimated  // 0 < beta_lo <= beta_hi < 1.0 (detected, model overestimates response)
};

struct SignalAttributionResult {
  std::string signal_name;
  double beta_hat = 0.0;
  double standard_error = 0.0;
  double beta_lo_90 = 0.0;
  double beta_hi_90 = 0.0;
  double beta_lo_95 = 0.0;
  double beta_hi_95 = 0.0;
  bool ci90_bounded = true;
  bool ci95_bounded = true;
  bool detected = false;                     // beta_lo > 0 at verdict confidence level
  bool consistent_with_forced_model = false; // beta_lo <= 1.0 <= beta_hi at verdict confidence level
  AttributionVerdict verdict = AttributionVerdict::NotDetected;
};

struct FingerprintAttributionConfig {
  std::vector<double> ensemble_sizes;       // Length M: n_m >= 1 per forced signal; empty => large-n (1e9)
  std::vector<std::string> signal_names;    // Optional labels for each signal
  int k_eof = 0;                            // Override EOF truncation (0 = inherit cov_rep.k_eof_used)
  double residual_alpha = 0.05;             // Allen-Tett residual consistency significance level
  bool two_sided_residual_test = false;     // false: p >= alpha (Allen-Tett); true: alpha <= p <= 1-alpha
  bool use_90pct_for_verdict = false;       // false: 95% CI verdict; true: IPCC 90% CI verdict
  RegularizedCovarianceConfig cov_config;   // Used by overload taking control_samples directly
};

struct FingerprintAttributionReport {
  bool ok = false;
  int p = 0;
  int k_effective = 0;                      // Effective whitened dimension k <= p
  int n_signals = 0;                        // M
  int residual_dof = 0;                     // nu = k - M

  // GLS (Ordinary Optimal Fingerprinting)
  std::vector<SignalAttributionResult> gls_results;
  std::vector<std::vector<double>> gls_covariance; // M x M
  double gls_residual_ss = 0.0;                    // r_GLS^2 = ||y_tilde - X_tilde beta_GLS||_2^2
  double gls_residual_p_value = 0.0;               // Exact upper-tail chi^2_nu p-value
  double gls_wilson_hilferty_z = 0.0;
  bool gls_residual_consistent = false;
  bool gls_residual_consistent_two_sided = false;

  // TLS (Allen & Stott 2003 / Ribes et al. 2013)
  std::vector<SignalAttributionResult> tls_results;
  std::vector<std::vector<double>> tls_covariance; // M x M asymptotic/finite-n covariance
  double tls_residual_ss = 0.0;                    // r_TLS^2 = lambda_{M+1}
  double tls_residual_p_value = 0.0;               // Exact upper-tail chi^2_nu p-value
  double tls_wilson_hilferty_z = 0.0;
  bool tls_residual_consistent = false;
  bool tls_residual_consistent_two_sided = false;
  std::vector<double> tls_singular_values;         // Length M+1 descending

  // Whitened diagnostics
  std::vector<double> whitened_y;
  std::vector<double> whitened_residuals_gls;
  std::vector<double> whitened_residuals_tls;

  RegularizedCovarianceReport covariance;
};

// Helper: convert M fingerprint column vectors (each of length p) into p x M matrix X.
inline std::vector<std::vector<double>> signals_from_columns(
    const std::vector<std::vector<double>>& signal_columns) {
  if (signal_columns.empty()) return {};
  const std::size_t M = signal_columns.size();
  const std::size_t p = signal_columns[0].size();
  for (std::size_t m = 1; m < M; ++m) {
    if (signal_columns[m].size() != p) return {};
  }
  std::vector<std::vector<double>> X(p, std::vector<double>(M, 0.0));
  for (std::size_t i = 0; i < p; ++i) {
    for (std::size_t m = 0; m < M; ++m) X[i][m] = signal_columns[m][i];
  }
  return X;
}

namespace detail {

inline AttributionVerdict classify_verdict(double lo, double hi, bool bounded) noexcept {
  if (!bounded || !std::isfinite(lo) || !std::isfinite(hi) || lo <= 0.0) {
    return AttributionVerdict::NotDetected;
  }
  if (lo > 1.0) return AttributionVerdict::DetectedUnderestimated;
  if (hi < 1.0) return AttributionVerdict::DetectedOverestimated;
  return AttributionVerdict::DetectedAndAttributed;
}

// Compute exact Allen-Stott (2003) / Ribes et al. (2013) Fieller confidence interval for TLS
// coordinate m at critical normal z_crit, given augmented eigendecomposition G = U diag(lam) U^T.
inline void compute_tls_fieller_ci(std::size_t m,
                                   double sqrt_nm,
                                   double beta_hat,
                                   double se_delta,
                                   double z_crit,
                                   const std::vector<double>& lam,
                                   const std::vector<std::vector<double>>& U,
                                   double& lo_out,
                                   double& hi_out,
                                   bool& bounded_out) {
  const std::size_t Mp1 = lam.size();
  const std::size_t M = Mp1 - 1;
  const double lam_min = std::max(0.0, lam[M]);

  // Orient null vector u_{M+1} so that q0 = u_{M+1, M+1} > 0.
  const double sign_u = (U[M][M] >= 0.0) ? 1.0 : -1.0;
  const double q0 = sign_u * U[M][M];

  if (q0 <= 1e-14) {
    bounded_out = false;
    const double span = std::max(10.0, std::fabs(beta_hat) + 10.0);
    lo_out = std::min(0.0, beta_hat) - span;
    hi_out = std::max(0.0, beta_hat) + span;
    return;
  }

  // Compute exact mode semi-axes r_j = tan(theta_{j, alpha}) from finite-sample pivot:
  //   (lam_j - lam_min)^2 sin^2(theta) cos^2(theta) / (lam_j cos^2(theta) + lam_min sin^2(theta)) = z^2
  std::vector<double> p_vec(M, 0.0);
  std::vector<double> q_vec(M, 0.0);
  bool touches_weak_mode = false;

  for (std::size_t j = 0; j < M; ++j) {
    const double lj = std::max(lam_min, lam[j]);
    const double delta = lj - lam_min;
    const double s_gap = std::sqrt(lj) - std::sqrt(lam_min);
    const double u_mj = U[m][j];
    const double u_last_j = U[M][j];

    if (s_gap <= z_crit + 1e-12 || delta <= 1e-14) {
      if (std::fabs(u_mj) > 1e-6 || std::fabs(u_last_j) > 1e-6) {
        touches_weak_mode = true;
      }
      continue;
    }

    const double z2 = z_crit * z_crit;
    const double disc_inner =
        std::max(0.0, (delta - z2) * (delta - z2) - 4.0 * z2 * lam_min);
    // Rationalized root avoids catastrophic cancellation when delta >> z2:
    //   ((delta + z2) - sqrt(disc_inner)) / (2 * delta)
    //     = 2 * z2 * lj / (delta * (delta + z2 + sqrt(disc_inner))).
    const double denom_sin2 = delta * (delta + z2 + std::sqrt(disc_inner));
    const double sin2 = (denom_sin2 > 0.0) ? ((2.0 * z2 * lj) / denom_sin2) : 1.0;
    if (sin2 <= 0.0 || sin2 >= 1.0 - 1e-14) {
      if (std::fabs(u_mj) > 1e-6 || std::fabs(u_last_j) > 1e-6) {
        touches_weak_mode = true;
      }
      continue;
    }
    const double rj = std::sqrt(sin2 / (1.0 - sin2));  // tan(theta_{j, alpha})
    p_vec[j] = -sqrt_nm * u_mj * rj;
    q_vec[j] = u_last_j * rj;
  }

  if (touches_weak_mode) {
    bounded_out = false;
    const double half = std::max(z_crit * se_delta, std::fabs(beta_hat) + 5.0);
    lo_out = std::min(0.0, beta_hat) - half;
    hi_out = std::max(0.0, beta_hat) + half;
    return;
  }

  double norm_q2 = 0.0;
  double norm_dp2 = 0.0;
  double dot_dp_q = 0.0;
  for (std::size_t j = 0; j < M; ++j) {
    const double dpj = p_vec[j] - beta_hat * q_vec[j];
    norm_q2 += q_vec[j] * q_vec[j];
    norm_dp2 += dpj * dpj;
    dot_dp_q += dpj * q_vec[j];
  }

  const double Af = q0 * q0 - norm_q2;
  if (Af <= 1e-14 * q0 * q0) {
    bounded_out = false;
    const double half = std::max(z_crit * se_delta, std::fabs(beta_hat) + 5.0);
    lo_out = std::min(0.0, beta_hat) - half;
    hi_out = std::max(0.0, beta_hat) + half;
    return;
  }

  // Cancellation-free Fieller discriminant: B_f^2 - A_f * C_f = A_f * ||dp||^2 + (dp^T q)^2 >= 0.
  const double root_d = std::sqrt(std::max(0.0, Af * norm_dp2 + dot_dp_q * dot_dp_q));
  lo_out = beta_hat + (-dot_dp_q - root_d) / Af;
  hi_out = beta_hat + (-dot_dp_q + root_d) / Af;
  if (lo_out > hi_out) std::swap(lo_out, hi_out);
  bounded_out = std::isfinite(lo_out) && std::isfinite(hi_out);
  if (!bounded_out) {
    const double half = std::max(z_crit * se_delta, std::fabs(beta_hat) + 5.0);
    lo_out = std::min(0.0, beta_hat) - half;
    hi_out = std::max(0.0, beta_hat) + half;
  }
}

}  // namespace detail

inline FingerprintAttributionReport attribute_climate_fingerprint(
    const std::vector<double>& y_obs,
    const std::vector<std::vector<double>>& X_signals,
    const RegularizedCovarianceReport& cov_rep,
    const FingerprintAttributionConfig& cfg = {}) {
  FingerprintAttributionReport rep;
  if (!cov_rep.ok) return rep;

  const std::size_t p = y_obs.size();
  if (p == 0 || static_cast<int>(p) != cov_rep.p) return rep;
  if (!detail::is_finite_vec(y_obs)) return rep;
  if (X_signals.size() != p || X_signals[0].empty()) return rep;
  const std::size_t M = X_signals[0].size();
  if (!detail::is_valid_matrix(X_signals, p, M)) return rep;
  if (!std::isfinite(cfg.residual_alpha) || cfg.residual_alpha <= 0.0 ||
      cfg.residual_alpha >= 0.5) {
    return rep;
  }

  // Validate ensemble sizes n_m.
  std::vector<double> n_ens(M, 1e9);
  if (!cfg.ensemble_sizes.empty()) {
    if (cfg.ensemble_sizes.size() != M) return rep;
    for (std::size_t m = 0; m < M; ++m) {
      const double nm = cfg.ensemble_sizes[m];
      if (!std::isfinite(nm) || nm <= 0.0) return rep;
      n_ens[m] = nm;
    }
  }

  // Determine effective whitened dimension k (EOF truncation or full p).
  int k_eff = (cfg.k_eof > 0) ? std::min(cfg.k_eof, cov_rep.p) : cov_rep.k_eof_used;
  if (k_eff <= 0 || k_eff > cov_rep.p) k_eff = cov_rep.p;
  if (k_eff < static_cast<int>(M)) return rep;

  const std::size_t ku = static_cast<std::size_t>(k_eff);
  if (cov_rep.eigenvalues.size() < ku || cov_rep.eigenvectors.size() != p) return rep;
  for (std::size_t j = 0; j < ku; ++j) {
    if (!std::isfinite(cov_rep.eigenvalues[j]) || cov_rep.eigenvalues[j] <= 0.0) return rep;
  }

  rep.p = static_cast<int>(p);
  rep.k_effective = k_eff;
  rep.n_signals = static_cast<int>(M);
  rep.residual_dof = k_eff - static_cast<int>(M);
  rep.covariance = cov_rep;

  // Build pre-whitening transformation W:
  //   Full rank (k == p): symmetric Sigma^{-1/2} = V * Lambda^{-1/2} * V^T (p x p)
  //   EOF truncated (k < p): Lambda_k^{-1/2} * V_k^T (k x p)
  std::vector<std::vector<double>> W(ku, std::vector<double>(p, 0.0));
  if (ku == p) {
    for (std::size_t c = 0; c < p; ++c) {
      const double inv_s = 1.0 / std::sqrt(cov_rep.eigenvalues[c]);
      for (std::size_t i = 0; i < p; ++i) {
        const double vic = cov_rep.eigenvectors[i][c] * inv_s;
        for (std::size_t j = 0; j < p; ++j) {
          W[i][j] += vic * cov_rep.eigenvectors[j][c];
        }
      }
    }
  } else {
    for (std::size_t c = 0; c < ku; ++c) {
      const double inv_s = 1.0 / std::sqrt(cov_rep.eigenvalues[c]);
      for (std::size_t j = 0; j < p; ++j) {
        W[c][j] = inv_s * cov_rep.eigenvectors[j][c];
      }
    }
  }

  // Whitened observation y_tilde (length k) and signal matrix X_tilde (k x M).
  const std::vector<double> y_tilde = detail::mat_vec(W, y_obs);
  const std::vector<std::vector<double>> X_tilde = detail::mat_mul(W, X_signals);
  rep.whitened_y = y_tilde;

  // --------------------------------------------------------------------------
  // A. GLS (Ordinary Optimal Fingerprinting): beta_GLS = (X^T X)^{-1} X^T y
  // --------------------------------------------------------------------------
  std::vector<std::vector<double>> XtX(M, std::vector<double>(M, 0.0));
  std::vector<double> Xty(M, 0.0);
  for (std::size_t i = 0; i < ku; ++i) {
    for (std::size_t m1 = 0; m1 < M; ++m1) {
      const double xm1 = X_tilde[i][m1];
      Xty[m1] += xm1 * y_tilde[i];
      for (std::size_t m2 = m1; m2 < M; ++m2) {
        XtX[m1][m2] += xm1 * X_tilde[i][m2];
      }
    }
  }
  for (std::size_t m1 = 0; m1 < M; ++m1) {
    for (std::size_t m2 = m1 + 1; m2 < M; ++m2) XtX[m2][m1] = XtX[m1][m2];
  }

  if (!detail::invert_matrix(XtX, rep.gls_covariance)) return rep;
  const std::vector<double> beta_gls = detail::mat_vec(rep.gls_covariance, Xty);

  // GLS whitened residuals and Allen-Tett residual consistency test.
  rep.whitened_residuals_gls.resize(ku);
  double rss_gls = 0.0;
  for (std::size_t i = 0; i < ku; ++i) {
    double pred = 0.0;
    for (std::size_t m = 0; m < M; ++m) pred += X_tilde[i][m] * beta_gls[m];
    const double r = y_tilde[i] - pred;
    rep.whitened_residuals_gls[i] = r;
    rss_gls += r * r;
  }
  rep.gls_residual_ss = rss_gls;
  if (rep.residual_dof > 0) {
    rep.gls_residual_p_value =
        detail::chi2_upper_tail(rss_gls, static_cast<double>(rep.residual_dof));
    rep.gls_wilson_hilferty_z =
        detail::wilson_hilferty_z(rss_gls, static_cast<double>(rep.residual_dof));
    rep.gls_residual_consistent_two_sided =
        (rep.gls_residual_p_value >= cfg.residual_alpha &&
         rep.gls_residual_p_value <= 1.0 - cfg.residual_alpha);
    rep.gls_residual_consistent =
        cfg.two_sided_residual_test ? rep.gls_residual_consistent_two_sided
                                    : (rep.gls_residual_p_value >= cfg.residual_alpha);
  } else {
    rep.gls_residual_p_value = 1.0;
    rep.gls_residual_consistent = true;
    rep.gls_residual_consistent_two_sided = false;
  }

  const double z90 = detail::normal_quantile(0.95);   // 1.6448536269514722
  const double z95 = detail::normal_quantile(0.975);  // 1.9599639845400540

  rep.gls_results.resize(M);
  for (std::size_t m = 0; m < M; ++m) {
    SignalAttributionResult sr;
    sr.signal_name = (m < cfg.signal_names.size() && !cfg.signal_names[m].empty())
                         ? cfg.signal_names[m]
                         : ("signal_" + std::to_string(m));
    sr.beta_hat = beta_gls[m];
    sr.standard_error = std::sqrt(std::max(0.0, rep.gls_covariance[m][m]));
    sr.beta_lo_90 = sr.beta_hat - z90 * sr.standard_error;
    sr.beta_hi_90 = sr.beta_hat + z90 * sr.standard_error;
    sr.beta_lo_95 = sr.beta_hat - z95 * sr.standard_error;
    sr.beta_hi_95 = sr.beta_hat + z95 * sr.standard_error;
    sr.ci90_bounded = true;
    sr.ci95_bounded = true;
    const double lo_v = cfg.use_90pct_for_verdict ? sr.beta_lo_90 : sr.beta_lo_95;
    const double hi_v = cfg.use_90pct_for_verdict ? sr.beta_hi_90 : sr.beta_hi_95;
    sr.detected = (lo_v > 0.0);
    sr.consistent_with_forced_model = (lo_v <= 1.0 && hi_v >= 1.0);
    sr.verdict = detail::classify_verdict(lo_v, hi_v, true);
    rep.gls_results[m] = std::move(sr);
  }

  // --------------------------------------------------------------------------
  // B. TLS (Allen & Stott 2003 / Ribes et al. 2013):
  //    Z_aug = [X_tilde_1 * sqrt(n_1), ..., X_tilde_M * sqrt(n_M), y_tilde]
  //    G = Z_aug^T Z_aug  in R^{(M+1) x (M+1)}
  // --------------------------------------------------------------------------
  const std::size_t Mp1 = M + 1;
  std::vector<double> sqrt_n(M, 1.0);
  for (std::size_t m = 0; m < M; ++m) sqrt_n[m] = std::sqrt(n_ens[m]);

  std::vector<std::vector<double>> G(Mp1, std::vector<double>(Mp1, 0.0));
  for (std::size_t m1 = 0; m1 < M; ++m1) {
    for (std::size_t m2 = m1; m2 < M; ++m2) {
      G[m1][m2] = sqrt_n[m1] * sqrt_n[m2] * XtX[m1][m2];
      G[m2][m1] = G[m1][m2];
    }
    G[m1][M] = sqrt_n[m1] * Xty[m1];
    G[M][m1] = G[m1][M];
  }
  double yty = 0.0;
  for (double yi : y_tilde) yty += yi * yi;
  G[M][M] = yty;

  const auto eig_G = detail::jacobi_eigen_symmetric(G);
  if (!eig_G.ok) return rep;

  rep.tls_singular_values.resize(Mp1);
  for (std::size_t j = 0; j < Mp1; ++j) {
    rep.tls_singular_values[j] = std::sqrt(std::max(0.0, eig_G.eigenvalues[j]));
  }

  // Smallest right singular vector u_{M+1} = column M of eig_G.eigenvectors.
  const double u_last = eig_G.eigenvectors[M][M];
  std::vector<double> beta_tls(M, 0.0);
  std::vector<double> beta_tilde_tls(M, 0.0);
  bool tls_well_posed = (std::fabs(u_last) > 1e-14);
  if (tls_well_posed) {
    for (std::size_t m = 0; m < M; ++m) {
      beta_tilde_tls[m] = -eig_G.eigenvectors[m][M] / u_last;
      beta_tls[m] = sqrt_n[m] * beta_tilde_tls[m];
    }
  } else {
    // Degenerate vertical null vector; fall back to GLS point estimate with unbounded TLS CI.
    beta_tls = beta_gls;
    for (std::size_t m = 0; m < M; ++m) beta_tilde_tls[m] = beta_tls[m] / sqrt_n[m];
  }

  // Exact TLS whitened residuals & variance-normalized RSS:
  //   r_TLS^2 = ||y_tilde - X_tilde beta_TLS||_2^2 / (1 + sum_m beta_TLS,m^2 / n_m) == lambda_{M+1}.
  rep.whitened_residuals_tls.resize(ku);
  double raw_rss_tls = 0.0;
  for (std::size_t i = 0; i < ku; ++i) {
    double pred = 0.0;
    for (std::size_t m = 0; m < M; ++m) pred += X_tilde[i][m] * beta_tls[m];
    const double r = y_tilde[i] - pred;
    rep.whitened_residuals_tls[i] = r;
    raw_rss_tls += r * r;
  }
  double norm_denom = 1.0;
  for (std::size_t m = 0; m < M; ++m) norm_denom += beta_tilde_tls[m] * beta_tilde_tls[m];
  rep.tls_residual_ss = tls_well_posed ? std::max(0.0, eig_G.eigenvalues[M])
                                       : (raw_rss_tls / norm_denom);

  if (rep.residual_dof > 0) {
    rep.tls_residual_p_value =
        detail::chi2_upper_tail(rep.tls_residual_ss, static_cast<double>(rep.residual_dof));
    rep.tls_wilson_hilferty_z =
        detail::wilson_hilferty_z(rep.tls_residual_ss, static_cast<double>(rep.residual_dof));
    rep.tls_residual_consistent_two_sided =
        (rep.tls_residual_p_value >= cfg.residual_alpha &&
         rep.tls_residual_p_value <= 1.0 - cfg.residual_alpha);
    rep.tls_residual_consistent =
        cfg.two_sided_residual_test ? rep.tls_residual_consistent_two_sided
                                    : (rep.tls_residual_p_value >= cfg.residual_alpha);
  } else {
    rep.tls_residual_p_value = 1.0;
    rep.tls_residual_consistent = true;
    rep.tls_residual_consistent_two_sided = false;
  }

  // Exact finite-sample TLS covariance matrix in beta space via tangent Jacobian:
  //   Cov(delta_eta_j) = lambda_j / (lambda_j - lambda_{M+1})^2
  //   J_{m, j} = -(sqrt(n_m) / u_last) * (U_{m,j} + beta_tilde_m * U_{M,j})
  rep.tls_covariance.assign(M, std::vector<double>(M, 0.0));
  const double lam_min = std::max(0.0, eig_G.eigenvalues[M]);
  if (tls_well_posed) {
    std::vector<std::vector<double>> J(M, std::vector<double>(M, 0.0));
    std::vector<double> var_eta(M, 0.0);
    for (std::size_t j = 0; j < M; ++j) {
      const double lj = std::max(lam_min, eig_G.eigenvalues[j]);
      const double gap = lj - lam_min;
      var_eta[j] = (gap > 1e-12 * std::max(1.0, lj)) ? (lj / (gap * gap)) : 1e12;
      for (std::size_t m = 0; m < M; ++m) {
        J[m][j] = -(sqrt_n[m] / u_last) *
                  (eig_G.eigenvectors[m][j] + beta_tilde_tls[m] * eig_G.eigenvectors[M][j]);
      }
    }
    for (std::size_t m1 = 0; m1 < M; ++m1) {
      for (std::size_t m2 = m1; m2 < M; ++m2) {
        double acc = 0.0;
        for (std::size_t j = 0; j < M; ++j) acc += J[m1][j] * var_eta[j] * J[m2][j];
        rep.tls_covariance[m1][m2] = acc;
        rep.tls_covariance[m2][m1] = acc;
      }
    }
  } else {
    rep.tls_covariance = rep.gls_covariance;
  }

  rep.tls_results.resize(M);
  for (std::size_t m = 0; m < M; ++m) {
    SignalAttributionResult sr;
    sr.signal_name = rep.gls_results[m].signal_name;
    sr.beta_hat = beta_tls[m];
    sr.standard_error = std::sqrt(std::max(0.0, rep.tls_covariance[m][m]));

    if (tls_well_posed) {
      detail::compute_tls_fieller_ci(m, sqrt_n[m], sr.beta_hat, sr.standard_error, z90,
                                     eig_G.eigenvalues, eig_G.eigenvectors,
                                     sr.beta_lo_90, sr.beta_hi_90, sr.ci90_bounded);
      detail::compute_tls_fieller_ci(m, sqrt_n[m], sr.beta_hat, sr.standard_error, z95,
                                     eig_G.eigenvalues, eig_G.eigenvectors,
                                     sr.beta_lo_95, sr.beta_hi_95, sr.ci95_bounded);
    } else {
      sr.ci90_bounded = false;
      sr.ci95_bounded = false;
      const double span = std::max(10.0, std::fabs(sr.beta_hat) + 10.0);
      sr.beta_lo_90 = sr.beta_lo_95 = std::min(0.0, sr.beta_hat) - span;
      sr.beta_hi_90 = sr.beta_hi_95 = std::max(0.0, sr.beta_hat) + span;
    }

    const bool bnd_v = cfg.use_90pct_for_verdict ? sr.ci90_bounded : sr.ci95_bounded;
    const double lo_v = cfg.use_90pct_for_verdict ? sr.beta_lo_90 : sr.beta_lo_95;
    const double hi_v = cfg.use_90pct_for_verdict ? sr.beta_hi_90 : sr.beta_hi_95;
    sr.detected = (bnd_v && lo_v > 0.0);
    sr.consistent_with_forced_model = (bnd_v && lo_v <= 1.0 && hi_v >= 1.0);
    sr.verdict = detail::classify_verdict(lo_v, hi_v, bnd_v);
    rep.tls_results[m] = std::move(sr);
  }

  rep.ok = true;
  return rep;
}

// Convenience overload: estimates Ledoit-Wolf / Ribes regularized covariance from control_samples
// and runs full GLS + TLS optimal fingerprinting attribution.
inline FingerprintAttributionReport attribute_climate_fingerprint(
    const std::vector<double>& y_obs,
    const std::vector<std::vector<double>>& X_signals,
    const std::vector<std::vector<double>>& control_samples,
    const FingerprintAttributionConfig& cfg = {}) {
  const auto cov_rep = estimate_regularized_covariance(control_samples, cfg.cov_config);
  if (!cov_rep.ok) return FingerprintAttributionReport{};
  return attribute_climate_fingerprint(y_obs, X_signals, cov_rep, cfg);
}

// ============================================================================
// 3. Signal-to-Noise Time of Emergence (Hawkins & Sutton 2012; Frame et al. 2017)
// ============================================================================

enum class SignalSmoothingMethod {
  Loess,       // Tricube-weighted local linear regression
  Polynomial,  // Global OLS polynomial trend of degree poly_degree
  RollingMean  // Centered moving average of width rolling_window
};

enum class EmergenceStatus {
  NotEmerged,
  Unusual_SN1,     // Persistent |S/N| >= 1.0
  Unfamiliar_SN2,  // Persistent |S/N| >= 2.0
  Unknown_SN3      // Persistent |S/N| >= 3.0
};

struct TimeOfEmergenceConfig {
  double baseline_start = -std::numeric_limits<double>::infinity();
  double baseline_end = std::numeric_limits<double>::infinity();
  int default_baseline_length = 30;  // Used when baseline_start/end are both unbounded
  SignalSmoothingMethod smoothing = SignalSmoothingMethod::Loess;
  double loess_span = 0.35;          // Fraction of series in tricube local linear neighborhood
  int poly_degree = 3;               // Polynomial degree for Polynomial smoothing (1..6)
  int rolling_window = 11;           // Window size for RollingMean smoothing
  bool detrend_baseline_noise = true;// Linearly detrend baseline residuals before estimating sigma_nat
  bool ar1_adjustment = true;        // Inflate sigma_nat by sqrt((1 + phi_1+) / (1 - phi_1+))
  bool two_sided = true;             // true: |S/N| >= threshold; false: expected_sign * (S/N) >= threshold
  double expected_sign = 1.0;        // +1 for warming/increase, -1 for cooling/decrease
  double threshold_sn1 = 1.0;
  double threshold_sn2 = 2.0;
  double threshold_sn3 = 3.0;
};

struct TimeOfEmergenceReport {
  bool ok = false;
  int n_points = 0;
  int baseline_count = 0;
  double baseline_start_used = 0.0;
  double baseline_end_used = 0.0;
  double baseline_mean = 0.0;
  double sigma_nat = 0.0;             // Raw baseline internal-variability standard deviation
  double ar1_phi = 0.0;               // Baseline lag-1 autocorrelation phi_1
  double ar1_inflation_factor = 1.0;  // sqrt((1 + phi_1+) / (1 - phi_1+))
  double sigma_eff = 0.0;             // AR(1)-adjusted effective noise scale

  std::vector<double> years;
  std::vector<double> smoothed_series;// S_raw(t)
  std::vector<double> signal_anomaly; // S(t) = S_raw(t) - baseline_mean
  std::vector<double> snr_series;     // S(t) / sigma_eff
  double terminal_snr = 0.0;
  double max_abs_snr = 0.0;

  bool emerged_sn1 = false;
  bool emerged_sn2 = false;
  bool emerged_sn3 = false;
  double toe_year_sn1 = 0.0;          // Discrete first persistent crossing year (0 if not emerged)
  double toe_year_sn2 = 0.0;
  double toe_year_sn3 = 0.0;
  double toe_interpolated_sn1 = 0.0;  // Linearly interpolated crossing year (0 if not emerged)
  double toe_interpolated_sn2 = 0.0;
  double toe_interpolated_sn3 = 0.0;

  EmergenceStatus status = EmergenceStatus::NotEmerged;
};

namespace detail {

inline std::vector<double> smooth_loess(const std::vector<double>& t,
                                        const std::vector<double>& y,
                                        double span) {
  const std::size_t n = t.size();
  std::vector<double> out(n, 0.0);
  if (n == 0) return out;
  if (n <= 2) return y;

  const double frac = std::clamp(span, 0.05, 1.0);
  const std::size_t q = std::max<std::size_t>(
      3, std::min<std::size_t>(n, static_cast<std::size_t>(std::ceil(frac * static_cast<double>(n)))));

  std::vector<double> dists(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    const double ti = t[i];
    for (std::size_t j = 0; j < n; ++j) dists[j] = std::fabs(t[j] - ti);
    std::nth_element(dists.begin(), dists.begin() + static_cast<std::ptrdiff_t>(q - 1), dists.end());
    double h = dists[q - 1];
    if (h <= 1e-15) h = 1.0;

    // Weighted local linear regression centered at ti: min sum w_j (y_j - a - b*(t_j - ti))^2.
    double sw = 0.0, swx = 0.0, swxx = 0.0, swy = 0.0, swxy = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      const double dx = t[j] - ti;
      const double u = std::fabs(dx) / (h * 1.000001);
      if (u >= 1.0) continue;
      const double one_m_u3 = 1.0 - u * u * u;
      const double w = one_m_u3 * one_m_u3 * one_m_u3;
      sw += w;
      swx += w * dx;
      swxx += w * dx * dx;
      swy += w * y[j];
      swxy += w * dx * y[j];
    }
    const double det = sw * swxx - swx * swx;
    if (det > 1e-24 * std::max(1.0, sw * swxx)) {
      out[i] = (swxx * swy - swx * swxy) / det;
    } else if (sw > 0.0) {
      out[i] = swy / sw;
    } else {
      out[i] = y[i];
    }
  }
  return out;
}

inline std::vector<double> smooth_polynomial(const std::vector<double>& t,
                                             const std::vector<double>& y,
                                             int degree) {
  const std::size_t n = t.size();
  if (n == 0) return {};
  const int deg = std::clamp(degree, 1, std::min(6, static_cast<int>(n) - 1));
  const std::size_t m = static_cast<std::size_t>(deg + 1);

  // Normalize time to [-1, 1] for Vandermonde numerical stability.
  const double t_lo = t.front();
  const double t_hi = t.back();
  const double t_mid = 0.5 * (t_lo + t_hi);
  const double t_half = std::max(1e-12, 0.5 * (t_hi - t_lo));

  std::vector<std::vector<double>> A(m, std::vector<double>(m, 0.0));
  std::vector<double> rhs(m, 0.0);
  std::vector<double> pows(m, 1.0);

  for (std::size_t i = 0; i < n; ++i) {
    const double u = (t[i] - t_mid) / t_half;
    pows[0] = 1.0;
    for (std::size_t k = 1; k < m; ++k) pows[k] = pows[k - 1] * u;
    for (std::size_t r = 0; r < m; ++r) {
      rhs[r] += pows[r] * y[i];
      for (std::size_t c = r; c < m; ++c) A[r][c] += pows[r] * pows[c];
    }
  }
  for (std::size_t r = 0; r < m; ++r) {
    for (std::size_t c = r + 1; c < m; ++c) A[c][r] = A[r][c];
  }

  std::vector<double> coeffs;
  if (!solve_linear_system(A, rhs, coeffs)) return y;

  std::vector<double> out(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    const double u = (t[i] - t_mid) / t_half;
    double val = 0.0;
    for (std::size_t k = m; k-- > 0;) val = val * u + coeffs[k];
    out[i] = val;
  }
  return out;
}

inline std::vector<double> smooth_rolling_mean(const std::vector<double>& y, int window) {
  const std::size_t n = y.size();
  std::vector<double> out(n, 0.0);
  if (n == 0) return out;
  const int w = std::max(1, window);
  const int half = w / 2;
  for (std::size_t i = 0; i < n; ++i) {
    const std::size_t lo = (static_cast<int>(i) > half) ? (i - static_cast<std::size_t>(half)) : 0u;
    const std::size_t hi = std::min(n - 1, i + static_cast<std::size_t>(half));
    double sum = 0.0;
    for (std::size_t j = lo; j <= hi; ++j) sum += y[j];
    out[i] = sum / static_cast<double>(hi - lo + 1);
  }
  return out;
}

inline void find_persistent_toe(const std::vector<double>& years,
                                const std::vector<double>& metric,
                                double threshold,
                                bool& emerged_out,
                                double& toe_year_out,
                                double& toe_interp_out) {
  emerged_out = false;
  toe_year_out = 0.0;
  toe_interp_out = 0.0;
  const std::size_t n = metric.size();
  if (n == 0 || metric.back() < threshold) return;

  // Walk backwards from end to find first index i* after which metric stays >= threshold.
  std::size_t idx = n - 1;
  while (idx > 0 && metric[idx - 1] >= threshold) {
    --idx;
  }
  emerged_out = true;
  toe_year_out = years[idx];
  if (idx == 0) {
    toe_interp_out = years[0];
  } else {
    const double m0 = metric[idx - 1];
    const double m1 = metric[idx];
    const double dm = m1 - m0;
    if (dm > 1e-15) {
      const double frac = std::clamp((threshold - m0) / dm, 0.0, 1.0);
      toe_interp_out = years[idx - 1] + frac * (years[idx] - years[idx - 1]);
    } else {
      toe_interp_out = years[idx];
    }
  }
}

}  // namespace detail

inline TimeOfEmergenceReport compute_time_of_emergence(
    const std::vector<double>& years,
    const std::vector<double>& series,
    const TimeOfEmergenceConfig& cfg = {}) {
  TimeOfEmergenceReport rep;
  const std::size_t n = series.size();
  if (n < 6 || years.size() != n) return rep;
  if (!detail::is_finite_vec(years) || !detail::is_finite_vec(series)) return rep;
  for (std::size_t i = 1; i < n; ++i) {
    if (years[i] <= years[i - 1]) return rep;
  }
  if (!std::isfinite(cfg.threshold_sn1) || !std::isfinite(cfg.threshold_sn2) ||
      !std::isfinite(cfg.threshold_sn3) || cfg.threshold_sn1 <= 0.0 ||
      cfg.threshold_sn2 < cfg.threshold_sn1 || cfg.threshold_sn3 < cfg.threshold_sn2) {
    return rep;
  }

  // Select baseline indices.
  std::vector<std::size_t> base_idx;
  const bool explicit_bounds =
      std::isfinite(cfg.baseline_start) || std::isfinite(cfg.baseline_end);
  if (explicit_bounds) {
    for (std::size_t i = 0; i < n; ++i) {
      if (years[i] >= cfg.baseline_start && years[i] <= cfg.baseline_end) {
        base_idx.push_back(i);
      }
    }
  } else {
    const std::size_t len = std::min<std::size_t>(
        n, static_cast<std::size_t>(std::max(5, cfg.default_baseline_length)));
    base_idx.resize(len);
    std::iota(base_idx.begin(), base_idx.end(), 0);
  }
  if (base_idx.size() < 4) return rep;

  rep.n_points = static_cast<int>(n);
  rep.baseline_count = static_cast<int>(base_idx.size());
  rep.baseline_start_used = years[base_idx.front()];
  rep.baseline_end_used = years[base_idx.back()];
  rep.years = years;

  // Baseline mean.
  double base_mean = 0.0;
  for (std::size_t idx : base_idx) base_mean += series[idx];
  base_mean /= static_cast<double>(base_idx.size());
  rep.baseline_mean = base_mean;

  // Baseline residuals (optionally linearly detrended so a baseline ramp does not inflate sigma_nat).
  const std::size_t nb = base_idx.size();
  std::vector<double> base_res(nb, 0.0);
  if (cfg.detrend_baseline_noise) {
    double mt = 0.0;
    for (std::size_t idx : base_idx) mt += years[idx];
    mt /= static_cast<double>(nb);
    double num = 0.0, den = 0.0;
    for (std::size_t idx : base_idx) {
      const double dt = years[idx] - mt;
      num += dt * (series[idx] - base_mean);
      den += dt * dt;
    }
    const double slope = (den > 1e-24) ? (num / den) : 0.0;
    for (std::size_t k = 0; k < nb; ++k) {
      const std::size_t idx = base_idx[k];
      base_res[k] = series[idx] - (base_mean + slope * (years[idx] - mt));
    }
  } else {
    for (std::size_t k = 0; k < nb; ++k) {
      base_res[k] = series[base_idx[k]] - base_mean;
    }
  }

  // Raw baseline standard deviation sigma_nat.
  double res_mean = 0.0;
  for (double r : base_res) res_mean += r;
  res_mean /= static_cast<double>(nb);
  double ss_res = 0.0;
  for (double r : base_res) {
    const double d = r - res_mean;
    ss_res += d * d;
  }
  const double sigma_nat = std::sqrt(ss_res / static_cast<double>(nb - 1));
  if (!std::isfinite(sigma_nat) || sigma_nat <= 1e-15) return rep;
  rep.sigma_nat = sigma_nat;

  // Lag-1 autocorrelation phi_1 on baseline residuals.
  double lag1_num = 0.0;
  for (std::size_t k = 1; k < nb; ++k) {
    lag1_num += (base_res[k] - res_mean) * (base_res[k - 1] - res_mean);
  }
  const double phi1 = std::clamp(lag1_num / std::max(1e-30, ss_res), -0.95, 0.95);
  rep.ar1_phi = phi1;

  // Conservative AR(1) effective noise variance inflation (Bretherton / Zwiers-von Storch):
  //   sigma_eff = sigma_nat * sqrt((1 + phi_1+) / (1 - phi_1+))
  double inflation = 1.0;
  if (cfg.ar1_adjustment && phi1 > 0.0) {
    inflation = std::sqrt((1.0 + phi1) / (1.0 - phi1));
  }
  rep.ar1_inflation_factor = inflation;
  rep.sigma_eff = sigma_nat * inflation;

  // Smooth forced signal S_raw(t).
  switch (cfg.smoothing) {
    case SignalSmoothingMethod::Loess:
      rep.smoothed_series = detail::smooth_loess(years, series, cfg.loess_span);
      break;
    case SignalSmoothingMethod::Polynomial:
      rep.smoothed_series = detail::smooth_polynomial(years, series, cfg.poly_degree);
      break;
    case SignalSmoothingMethod::RollingMean:
      rep.smoothed_series = detail::smooth_rolling_mean(series, cfg.rolling_window);
      break;
  }

  rep.signal_anomaly.resize(n);
  rep.snr_series.resize(n);
  std::vector<double> metric(n, 0.0);
  const double sgn = (cfg.expected_sign >= 0.0) ? 1.0 : -1.0;
  double max_abs = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    rep.signal_anomaly[i] = rep.smoothed_series[i] - base_mean;
    rep.snr_series[i] = rep.signal_anomaly[i] / rep.sigma_eff;
    max_abs = std::max(max_abs, std::fabs(rep.snr_series[i]));
    metric[i] = cfg.two_sided ? std::fabs(rep.snr_series[i]) : (sgn * rep.snr_series[i]);
  }
  rep.terminal_snr = rep.snr_series.back();
  rep.max_abs_snr = max_abs;

  // Exact persistent Time of Emergence for S/N = 1, 2, 3.
  detail::find_persistent_toe(years, metric, cfg.threshold_sn1,
                              rep.emerged_sn1, rep.toe_year_sn1, rep.toe_interpolated_sn1);
  detail::find_persistent_toe(years, metric, cfg.threshold_sn2,
                              rep.emerged_sn2, rep.toe_year_sn2, rep.toe_interpolated_sn2);
  detail::find_persistent_toe(years, metric, cfg.threshold_sn3,
                              rep.emerged_sn3, rep.toe_year_sn3, rep.toe_interpolated_sn3);

  if (rep.emerged_sn3) {
    rep.status = EmergenceStatus::Unknown_SN3;
  } else if (rep.emerged_sn2) {
    rep.status = EmergenceStatus::Unfamiliar_SN2;
  } else if (rep.emerged_sn1) {
    rep.status = EmergenceStatus::Unusual_SN1;
  } else {
    rep.status = EmergenceStatus::NotEmerged;
  }

  rep.ok = true;
  return rep;
}

inline TimeOfEmergenceReport compute_time_of_emergence(
    const std::vector<double>& series,
    const TimeOfEmergenceConfig& cfg = {}) {
  std::vector<double> years(series.size(), 0.0);
  for (std::size_t i = 0; i < series.size(); ++i) years[i] = static_cast<double>(i);
  return compute_time_of_emergence(years, series, cfg);
}

}  // namespace climate::attribution
