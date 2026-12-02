// Multivariate Phase-Space Reconstruction, Recurrence Quantification Analysis,
// Local Divergence & Intrinsic Dimension, Convergent Cross Mapping (CCM),
// Multivariate Phase-Synchronized IAAFT Surrogates, Local Equation-Reconstruction
// Benchmarks (Tangent Jacobian, SINDy STLSQ, Ridge EDMD Koopman), Classical CSD
// Baselines, and Neutrality Declaration Section 3.6 Care-Ethics Firewall
// (klimax::psr, ADR 0198).
//
// Strictly pure header-only C++20: zero external libraries beyond the C++20
// standard library and read-only sibling <klimax/cycles.hpp>, zero file/network/
// stdout I/O, zero raw new/delete, deterministic SplitMix64 + xoshiro256** PRNG,
// and complete NaN/Inf/domain input validation.

#pragma once

#include <klimax/cycles.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string_view>
#include <utility>
#include <vector>

namespace klimax::psr {

using klimax::cycles::SplitMix64;
using klimax::cycles::Xoshiro256StarStar;

// ============================================================================
// Internal Numerics, Linear Algebra & Exact Arbitrary-Length Real DFT / FFT
// ============================================================================

namespace detail {

using cdouble = std::complex<double>;

inline bool all_finite(const std::vector<double>& v) noexcept {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

inline bool channels_valid(const std::vector<std::vector<double>>& channels,
                           std::size_t& out_len) noexcept {
  if (channels.empty()) return false;
  const std::size_t t_len = channels[0].size();
  if (t_len == 0) return false;
  for (const auto& ch : channels) {
    if (ch.size() != t_len || !all_finite(ch)) return false;
  }
  out_len = t_len;
  return true;
}

inline double median_of_copy(std::vector<double> v) {
  if (v.empty()) return 0.0;
  const std::size_t n = v.size();
  const std::size_t mid = n / 2;
  std::nth_element(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(mid), v.end());
  if (n % 2 == 1) return v[mid];
  const double hi = v[mid];
  const double lo = *std::max_element(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(mid));
  return 0.5 * (lo + hi);
}

inline double pearson_corr(const std::vector<double>& a,
                           const std::vector<double>& b) noexcept {
  const std::size_t n = std::min(a.size(), b.size());
  if (n < 2) return 0.0;
  double ma = 0.0;
  double mb = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    ma += a[i];
    mb += b[i];
  }
  const double inv_n = 1.0 / static_cast<double>(n);
  ma *= inv_n;
  mb *= inv_n;
  double num = 0.0;
  double da2 = 0.0;
  double db2 = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double da = a[i] - ma;
    const double db = b[i] - mb;
    num += da * db;
    da2 += da * da;
    db2 += db * db;
  }
  const double denom = std::sqrt(da2 * db2);
  if (!std::isfinite(denom) || denom <= 1e-24) return 0.0;
  return std::clamp(num / denom, -1.0, 1.0);
}

// Cholesky solver for SPD system A x = b, with fallback to partial-pivoting Gaussian elimination.
inline bool solve_spd_or_general(const std::vector<std::vector<double>>& A,
                                 const std::vector<double>& b,
                                 std::vector<double>& x_out) {
  const std::size_t n = A.size();
  if (n == 0 || b.size() != n) return false;
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n || !std::isfinite(b[i])) return false;
  }

  // Attempt Cholesky L L^T = A first.
  std::vector<std::vector<double>> L(n, std::vector<double>(n, 0.0));
  bool chol_ok = true;
  for (std::size_t i = 0; i < n && chol_ok; ++i) {
    for (std::size_t j = 0; j <= i; ++j) {
      double sum = A[i][j];
      for (std::size_t k = 0; k < j; ++k) sum -= L[i][k] * L[j][k];
      if (i == j) {
        if (!std::isfinite(sum) || sum <= 1e-15) {
          chol_ok = false;
          break;
        }
        L[i][j] = std::sqrt(sum);
      } else {
        L[i][j] = sum / L[j][j];
        if (!std::isfinite(L[i][j])) {
          chol_ok = false;
          break;
        }
      }
    }
  }

  if (chol_ok) {
    std::vector<double> y(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      double sum = b[i];
      for (std::size_t k = 0; k < i; ++k) sum -= L[i][k] * y[k];
      y[i] = sum / L[i][i];
      if (!std::isfinite(y[i])) {
        chol_ok = false;
        break;
      }
    }
    if (chol_ok) {
      x_out.assign(n, 0.0);
      for (std::size_t i = n; i-- > 0;) {
        double sum = y[i];
        for (std::size_t k = i + 1; k < n; ++k) sum -= L[k][i] * x_out[k];
        x_out[i] = sum / L[i][i];
        if (!std::isfinite(x_out[i])) {
          chol_ok = false;
          break;
        }
      }
    }
    if (chol_ok) return true;
  }

  return klimax::cycles::detail::solve_real_linear(A, b, x_out);
}

// Compute spectral radius of a real square matrix via Householder-Hessenberg + Wilkinson QR.
inline double real_matrix_spectral_radius(const std::vector<std::vector<double>>& M) {
  const std::size_t n = M.size();
  if (n == 0) return 0.0;
  klimax::cycles::detail::ComplexMatrix cm(n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      cm(i, j) = cdouble{M[i][j], 0.0};
    }
  }
  const auto eigs = klimax::cycles::detail::complex_eigenvalues(cm);
  double rho = 0.0;
  for (const auto& z : eigs) {
    const double mag = std::abs(z);
    if (std::isfinite(mag) && mag > rho) rho = mag;
  }
  return rho;
}

// In-place radix-2 Cooley-Tukey FFT for power-of-two lengths (used when T > 512 and power of 2).
inline bool is_power_of_two(std::size_t n) noexcept {
  return n > 0 && (n & (n - 1)) == 0;
}

inline void fft_radix2(std::vector<cdouble>& a, bool inverse) {
  const std::size_t n = a.size();
  if (n <= 1) return;
  for (std::size_t i = 1, j = 0; i < n; ++i) {
    std::size_t bit = n >> 1;
    for (; (j & bit) != 0; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) std::swap(a[i], a[j]);
  }
  const double sign = inverse ? 1.0 : -1.0;
  for (std::size_t len = 2; len <= n; len <<= 1) {
    const double ang = sign * 2.0 * std::numbers::pi / static_cast<double>(len);
    const cdouble wlen{std::cos(ang), std::sin(ang)};
    for (std::size_t i = 0; i < n; i += len) {
      cdouble w{1.0, 0.0};
      const std::size_t half = len >> 1;
      for (std::size_t j = 0; j < half; ++j) {
        const cdouble u = a[i + j];
        const cdouble v = a[i + j + half] * w;
        a[i + j] = u + v;
        a[i + j + half] = u - v;
        w *= wlen;
      }
    }
  }
  if (inverse) {
    const double inv_n = 1.0 / static_cast<double>(n);
    for (auto& z : a) z *= inv_n;
  }
}

// Precomputed real-to-half-complex DFT / IDFT plan supporting arbitrary length T with zero padding.
struct RealDftPlan {
  std::size_t n = 0;
  std::size_t n_bins = 0;
  bool use_fft = false;
  std::vector<double> cos_tbl;  // n_bins x n
  std::vector<double> sin_tbl;  // n_bins x n

  explicit RealDftPlan(std::size_t len)
      : n(len), n_bins(len / 2 + 1), use_fft(len > 512 && is_power_of_two(len)) {
    if (!use_fft && n > 0) {
      cos_tbl.resize(n_bins * n);
      sin_tbl.resize(n_bins * n);
      const double base = 2.0 * std::numbers::pi / static_cast<double>(n);
      for (std::size_t k = 0; k < n_bins; ++k) {
        const double wk = base * static_cast<double>(k);
        double* crow = cos_tbl.data() + k * n;
        double* srow = sin_tbl.data() + k * n;
        for (std::size_t t = 0; t < n; ++t) {
          const double angle = wk * static_cast<double>(t);
          crow[t] = std::cos(angle);
          srow[t] = std::sin(angle);
        }
      }
    }
  }

  void forward(const std::vector<double>& x, std::vector<cdouble>& out) const {
    out.assign(n_bins, cdouble{0.0, 0.0});
    if (n == 0) return;
    if (use_fft) {
      std::vector<cdouble> buf(n);
      for (std::size_t t = 0; t < n; ++t) buf[t] = cdouble{x[t], 0.0};
      fft_radix2(buf, false);
      for (std::size_t k = 0; k < n_bins; ++k) out[k] = buf[k];
      return;
    }
    for (std::size_t k = 0; k < n_bins; ++k) {
      const double* crow = cos_tbl.data() + k * n;
      const double* srow = sin_tbl.data() + k * n;
      double re = 0.0;
      double im = 0.0;
      for (std::size_t t = 0; t < n; ++t) {
        re += x[t] * crow[t];
        im -= x[t] * srow[t];
      }
      out[k] = cdouble{re, im};
    }
  }

  void inverse(const std::vector<cdouble>& spec, std::vector<double>& out) const {
    out.assign(n, 0.0);
    if (n == 0) return;
    if (use_fft) {
      std::vector<cdouble> buf(n, cdouble{0.0, 0.0});
      buf[0] = cdouble{spec[0].real(), 0.0};
      const std::size_t half = n / 2;
      for (std::size_t k = 1; k < half; ++k) {
        buf[k] = spec[k];
        buf[n - k] = std::conj(spec[k]);
      }
      if (n % 2 == 0) {
        buf[half] = cdouble{spec[half].real(), 0.0};
      }
      fft_radix2(buf, true);
      for (std::size_t t = 0; t < n; ++t) out[t] = buf[t].real();
      return;
    }
    const double inv_n = 1.0 / static_cast<double>(n);
    const double dc = spec[0].real();
    const bool even_n = (n % 2 == 0);
    const std::size_t k_end = even_n ? (n_bins - 1) : n_bins;
    const double nyq = even_n ? spec[n_bins - 1].real() : 0.0;
    for (std::size_t t = 0; t < n; ++t) {
      double acc = dc;
      for (std::size_t k = 1; k < k_end; ++k) {
        const double c = cos_tbl[k * n + t];
        const double s = sin_tbl[k * n + t];
        acc += 2.0 * (spec[k].real() * c - spec[k].imag() * s);
      }
      if (even_n) {
        acc += (t % 2 == 0) ? nyq : -nyq;
      }
      out[t] = acc * inv_n;
    }
  }
};

}  // namespace detail

// ============================================================================
// 1. Multivariate Delay Embedding & Parameter Selection
// ============================================================================

struct LagSelection {
  std::size_t optimal_lag = 1;
  std::vector<double> ami_curve;  // Indexed directly by lag tau = 0..eff_max_lag
};

// Fraser & Swinney (1986) Average Mutual Information with quantile-adaptive binning
// suitable for short panels (T >= 12). Falls back to lag 1 if monotonically decreasing
// or T < 8.
inline LagSelection select_lag_ami(const std::vector<double>& series,
                                   std::size_t max_lag = 5,
                                   std::size_t bins = 8) {
  LagSelection res;
  res.optimal_lag = 1;

  const std::size_t n = series.size();
  if (n < 8 || max_lag == 0 || !detail::all_finite(series)) {
    return res;
  }

  const std::size_t eff_max_lag = std::min(max_lag, n / 2);
  if (eff_max_lag == 0) return res;

  // Check for constant series.
  auto [min_it, max_it] = std::minmax_element(series.begin(), series.end());
  if (*max_it - *min_it <= 1e-15) {
    res.ami_curve.assign(eff_max_lag + 1, 0.0);
    res.optimal_lag = 1;
    return res;
  }

  // Adaptive quantile bin count fixed across all lags using minimum pair count.
  const std::size_t min_pairs = std::max<std::size_t>(4, n - eff_max_lag);
  const std::size_t safe_bins = std::max<std::size_t>(
      2, static_cast<std::size_t>(std::floor(std::sqrt(static_cast<double>(min_pairs) / 1.5))));
  const std::size_t eff_bins = std::max<std::size_t>(2, std::min(bins, safe_bins));

  // Rank-based quantile bin assignment with average-rank tie handling.
  std::vector<std::size_t> order(n);
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    if (series[a] != series[b]) return series[a] < series[b];
    return a < b;
  });

  std::vector<std::size_t> bin_id(n, 0);
  std::size_t idx = 0;
  while (idx < n) {
    std::size_t end = idx + 1;
    while (end < n && series[order[end]] == series[order[idx]]) ++end;
    const double avg_rank = 0.5 * static_cast<double>(idx + end - 1);
    const std::size_t b = std::min<std::size_t>(
        eff_bins - 1,
        static_cast<std::size_t>(std::floor(avg_rank * static_cast<double>(eff_bins) /
                                            static_cast<double>(n))));
    for (std::size_t k = idx; k < end; ++k) bin_id[order[k]] = b;
    idx = end;
  }

  res.ami_curve.assign(eff_max_lag + 1, 0.0);
  std::vector<std::size_t> joint(eff_bins * eff_bins, 0);
  std::vector<std::size_t> px(eff_bins, 0);
  std::vector<std::size_t> py(eff_bins, 0);

  for (std::size_t tau = 0; tau <= eff_max_lag; ++tau) {
    std::fill(joint.begin(), joint.end(), 0);
    std::fill(px.begin(), px.end(), 0);
    std::fill(py.begin(), py.end(), 0);

    const std::size_t pairs = n - tau;
    for (std::size_t t = 0; t < pairs; ++t) {
      const std::size_t bx = bin_id[t];
      const std::size_t by = bin_id[t + tau];
      ++joint[bx * eff_bins + by];
      ++px[bx];
      ++py[by];
    }

    const double inv_pairs = 1.0 / static_cast<double>(pairs);
    double ami = 0.0;
    for (std::size_t u = 0; u < eff_bins; ++u) {
      if (px[u] == 0) continue;
      for (std::size_t v = 0; v < eff_bins; ++v) {
        const std::size_t c = joint[u * eff_bins + v];
        if (c == 0 || py[v] == 0) continue;
        const double pxy = static_cast<double>(c) * inv_pairs;
        const double ratio = (static_cast<double>(c) * static_cast<double>(pairs)) /
                             (static_cast<double>(px[u]) * static_cast<double>(py[v]));
        if (ratio > 0.0) ami += pxy * std::log(ratio);
      }
    }
    res.ami_curve[tau] = std::max(0.0, ami);
  }

  // First local minimum across tau = 1..eff_max_lag - 1.
  for (std::size_t tau = 1; tau + 1 <= eff_max_lag; ++tau) {
    if (res.ami_curve[tau] < res.ami_curve[tau - 1] - 1e-12) {
      std::size_t k = tau;
      while (k + 1 <= eff_max_lag &&
             std::fabs(res.ami_curve[k + 1] - res.ami_curve[tau]) <= 1e-12) {
        ++k;
      }
      if (k < eff_max_lag && res.ami_curve[k + 1] > res.ami_curve[tau] + 1e-12) {
        res.optimal_lag = tau;
        return res;
      }
    }
  }

  res.optimal_lag = 1;
  return res;
}

struct DimSelection {
  std::size_t optimal_dim = 1;
  std::vector<double> e1;
  std::vector<double> e2;
  std::vector<double> fnn_fraction;
};

// Cao (1997) E1(m), E2(m) + Kennel-Brown-Abarbanel (1992) False Nearest Neighbors.
// Chooses smallest m where E1(m) saturates (|E1(m+1) - E1(m)| < 0.1) or FNN < 0.05.
inline DimSelection select_dim_cao_fnn(const std::vector<double>& series,
                                       std::size_t tau = 1,
                                       std::size_t max_m = 5,
                                       double r_tol = 10.0,
                                       double a_tol = 2.0) {
  DimSelection res;
  res.optimal_dim = 1;

  const std::size_t n = series.size();
  if (n < 6 || tau == 0 || max_m == 0 || !detail::all_finite(series) ||
      !std::isfinite(r_tol) || r_tol <= 0.0 || !std::isfinite(a_tol) || a_tol <= 0.0) {
    return res;
  }

  // Compute attractor scale R_A = standard deviation of series.
  double mean = 0.0;
  for (double x : series) mean += x;
  mean /= static_cast<double>(n);
  double var = 0.0;
  for (double x : series) {
    const double d = x - mean;
    var += d * d;
  }
  const double r_a = std::sqrt(var / static_cast<double>(n));
  if (!std::isfinite(r_a) || r_a <= 1e-15) {
    return res;
  }

  // Need at least 3 vectors in dimension (eff_max_m + 2) so E(eff_max_m + 1) is well-defined.
  std::size_t eff_max_m = 0;
  for (std::size_t m = 1; m <= max_m; ++m) {
    if ((m + 1) * tau + 3 <= n) {
      eff_max_m = m;
    } else {
      break;
    }
  }
  if (eff_max_m == 0) {
    return res;
  }

  // Compute Cao E(d) and E*(d) for d = 1 .. eff_max_m + 1, and KBA FNN for d = 1 .. eff_max_m.
  const double dup_tol = 1e-12 * r_a;
  const double dup_tol_sq = dup_tol * dup_tol;
  std::vector<double> E_val(eff_max_m + 2, 0.0);
  std::vector<double> E_star(eff_max_m + 2, 0.0);
  res.fnn_fraction.assign(eff_max_m, 0.0);

  for (std::size_t d = 1; d <= eff_max_m + 1; ++d) {
    const std::size_t n_pts = n - d * tau;
    double sum_a = 0.0;
    double sum_star = 0.0;
    std::size_t valid_cao = 0;

    std::size_t fnn_count = 0;
    std::size_t fnn_valid = 0;

    for (std::size_t i = 0; i < n_pts; ++i) {
      double best_linf_pos = std::numeric_limits<double>::infinity();
      std::size_t best_j_linf = i;
      double best_l2_pos = std::numeric_limits<double>::infinity();
      std::size_t best_j_l2 = i;

      for (std::size_t j = 0; j < n_pts; ++j) {
        if (j == i) continue;
        double d_inf = 0.0;
        double d_l2_sq = 0.0;
        for (std::size_t l = 0; l < d; ++l) {
          const double diff = std::fabs(series[i + l * tau] - series[j + l * tau]);
          if (diff > d_inf) d_inf = diff;
          d_l2_sq += diff * diff;
        }
        // Cao (1997) excludes exact duplicate points y_i(d) == y_j(d).
        if (d_inf > dup_tol && d_inf < best_linf_pos) {
          best_linf_pos = d_inf;
          best_j_linf = j;
        }
        if (d <= eff_max_m) {
          // For KBA FNN, skip only exact state repeats that also coincide at step +d*tau;
          // a coincident projection (d_l2 == 0) that separates at +d*tau is a true false neighbor.
          const double next_sep = std::fabs(series[i + d * tau] - series[j + d * tau]);
          if ((d_l2_sq > dup_tol_sq || next_sep > dup_tol) && d_l2_sq < best_l2_pos) {
            best_l2_pos = d_l2_sq;
            best_j_l2 = j;
          }
        }
      }

      if (best_j_linf != i && std::isfinite(best_linf_pos)) {
        const double next_diff =
            std::fabs(series[i + d * tau] - series[best_j_linf + d * tau]);
        const double d_inf_next = std::max(best_linf_pos, next_diff);
        sum_a += d_inf_next / best_linf_pos;
        sum_star += next_diff;
        ++valid_cao;
      }

      if (d <= eff_max_m && best_j_l2 != i && std::isfinite(best_l2_pos)) {
        const double r_d = std::sqrt(best_l2_pos);
        const double delta = std::fabs(series[i + d * tau] - series[best_j_l2 + d * tau]);
        const double r_d1 = std::hypot(r_d, delta);
        const bool crit1 = (r_d <= dup_tol) ? (delta > dup_tol) : ((delta / r_d) > r_tol);
        const bool crit2 = (r_d1 / r_a) > a_tol;
        if (crit1 || crit2) ++fnn_count;
        ++fnn_valid;
      }
    }

    E_val[d] = (valid_cao > 0) ? (sum_a / static_cast<double>(valid_cao)) : 1.0;
    E_star[d] = (valid_cao > 0) ? (sum_star / static_cast<double>(valid_cao)) : 0.0;
    if (d <= eff_max_m) {
      res.fnn_fraction[d - 1] =
          (fnn_valid > 0) ? (static_cast<double>(fnn_count) / static_cast<double>(fnn_valid))
                          : 0.0;
    }
  }

  res.e1.assign(eff_max_m, 0.0);
  res.e2.assign(eff_max_m, 0.0);
  for (std::size_t m = 1; m <= eff_max_m; ++m) {
    res.e1[m - 1] = (E_val[m] > 1e-15) ? (E_val[m + 1] / E_val[m]) : 1.0;
    res.e2[m - 1] = (E_star[m] > 1e-15) ? (E_star[m + 1] / E_star[m]) : 1.0;
  }

  res.optimal_dim = eff_max_m;
  for (std::size_t m = 1; m <= eff_max_m; ++m) {
    const std::size_t k = m - 1;
    const bool fnn_ok = (res.fnn_fraction[k] < 0.05);
    const bool e1_ok = (k + 1 < eff_max_m) && (res.e1[k] >= 0.75) &&
                       (std::fabs(res.e1[k + 1] - res.e1[k]) < 0.1);
    if (fnn_ok || e1_ok) {
      res.optimal_dim = m;
      break;
    }
  }

  return res;
}

struct ShadowManifold {
  std::size_t n_points = 0;
  std::size_t dim = 0;
  std::vector<double> points;  // row-major n_points x dim
  std::size_t time_offset = 0;

  double at(std::size_t row, std::size_t col) const noexcept {
    return points[row * dim + col];
  }
};

// Strictly causal standardization fit solely on [0, fit_end).
// Uses mean/std by default, or median/1.4826*MAD when robust_mad == true.
inline std::vector<std::vector<double>> standardize_channels_causal(
    const std::vector<std::vector<double>>& channels,
    std::size_t fit_end,
    bool robust_mad = false) {
  std::vector<std::vector<double>> out;
  out.reserve(channels.size());

  for (const auto& ch : channels) {
    const std::size_t n = ch.size();
    std::vector<double> norm(n, 0.0);
    if (n == 0 || !detail::all_finite(ch)) {
      out.push_back(std::move(norm));
      continue;
    }
    const std::size_t eff_end = std::min(fit_end, n);
    if (eff_end == 0) {
      out.push_back(ch);
      continue;
    }

    double center = 0.0;
    double scale = 1.0;
    if (robust_mad) {
      std::vector<double> fit_slice(ch.begin(),
                                    ch.begin() + static_cast<std::ptrdiff_t>(eff_end));
      center = detail::median_of_copy(fit_slice);
      std::vector<double> abs_dev(eff_end, 0.0);
      for (std::size_t t = 0; t < eff_end; ++t) abs_dev[t] = std::fabs(ch[t] - center);
      const double mad = detail::median_of_copy(abs_dev);
      scale = 1.4826 * mad;
      if (!std::isfinite(scale) || scale <= 1e-12) {
        double var = 0.0;
        for (std::size_t t = 0; t < eff_end; ++t) {
          const double d = ch[t] - center;
          var += d * d;
        }
        scale = std::sqrt(var / static_cast<double>(eff_end));
      }
    } else {
      double sum = 0.0;
      for (std::size_t t = 0; t < eff_end; ++t) sum += ch[t];
      center = sum / static_cast<double>(eff_end);
      double var = 0.0;
      for (std::size_t t = 0; t < eff_end; ++t) {
        const double d = ch[t] - center;
        var += d * d;
      }
      scale = std::sqrt(var / static_cast<double>(eff_end));
    }

    if (!std::isfinite(scale) || scale <= 1e-12) scale = 1.0;
    const double inv_scale = 1.0 / scale;
    for (std::size_t t = 0; t < n; ++t) {
      norm[t] = (ch[t] - center) * inv_scale;
    }
    out.push_back(std::move(norm));
  }

  return out;
}

// Deyle & Sugihara (2011) generalized multivariate Takens delay embedding.
// Strictly causal: point k corresponds to time index t_k = time_offset + k and
// uses only channel values at indices <= t_k.
inline ShadowManifold multivariate_takens_embed(
    const std::vector<std::vector<double>>& channels,
    const std::vector<std::size_t>& dims,
    const std::vector<std::size_t>& taus) {
  ShadowManifold phi;
  std::size_t t_len = 0;
  if (!detail::channels_valid(channels, t_len)) return phi;

  const std::size_t q = channels.size();
  if (dims.size() != q || taus.size() != q) return phi;

  std::size_t total_dim = 0;
  std::size_t max_offset = 0;
  for (std::size_t c = 0; c < q; ++c) {
    if (dims[c] == 0) continue;
    if (taus[c] == 0) return phi;
    total_dim += dims[c];
    const std::size_t span = (dims[c] - 1) * taus[c];
    if (span > max_offset) max_offset = span;
  }

  if (total_dim == 0) return phi;
  phi.dim = total_dim;
  phi.time_offset = max_offset;
  if (t_len <= max_offset) {
    phi.n_points = 0;
    return phi;
  }

  const std::size_t n_pts = t_len - max_offset;
  phi.n_points = n_pts;
  phi.points.resize(n_pts * total_dim);

  for (std::size_t k = 0; k < n_pts; ++k) {
    const std::size_t tk = max_offset + k;
    double* row = phi.points.data() + k * total_dim;
    std::size_t col = 0;
    for (std::size_t c = 0; c < q; ++c) {
      const auto& ch = channels[c];
      const std::size_t mc = dims[c];
      const std::size_t tc = taus[c];
      for (std::size_t j = 0; j < mc; ++j) {
        row[col++] = ch[tk - j * tc];
      }
    }
  }

  return phi;
}

inline ShadowManifold takens_embed(const std::vector<double>& series,
                                   std::size_t dim,
                                   std::size_t tau = 1) {
  return multivariate_takens_embed({series}, {dim}, {tau});
}

// ============================================================================
// 2. Recurrence Quantification Analysis (RQA, Marwan et al. 2007)
// ============================================================================

struct RqaMetrics {
  double epsilon = 0.0;
  double recurrence_rate = 0.0;
  double determinism = 0.0;
  double laminarity = 0.0;
  double trapping_time = 0.0;
  double max_diag = 0.0;
  double max_vert = 0.0;
  double diag_entropy = 0.0;
  double divergence = 0.0;
};

// Fixed-RR quantile threshold RQA excluding the main diagonal (Line of Identity).
inline RqaMetrics compute_rqa(const ShadowManifold& phi,
                              double rr_target = 0.15,
                              std::size_t l_min = 2,
                              std::size_t v_min = 2) {
  RqaMetrics res;
  const std::size_t n = phi.n_points;
  const std::size_t d = phi.dim;
  if (n < 2 || d == 0 || phi.points.size() != n * d || !detail::all_finite(phi.points) ||
      !std::isfinite(rr_target) || rr_target <= 0.0 || rr_target >= 1.0) {
    return res;
  }

  const std::size_t eff_l_min = std::max<std::size_t>(1, l_min);
  const std::size_t eff_v_min = std::max<std::size_t>(1, v_min);

  const std::size_t n_pairs = n * (n - 1) / 2;
  std::vector<double> dist_mat(n * n, 0.0);
  std::vector<double> off_dists;
  off_dists.reserve(n_pairs);

  for (std::size_t i = 0; i < n; ++i) {
    const double* pi = phi.points.data() + i * d;
    for (std::size_t j = i + 1; j < n; ++j) {
      const double* pj = phi.points.data() + j * d;
      double sq = 0.0;
      for (std::size_t c = 0; c < d; ++c) {
        const double diff = pi[c] - pj[c];
        sq += diff * diff;
      }
      const double dist = std::sqrt(std::max(0.0, sq));
      dist_mat[i * n + j] = dist;
      dist_mat[j * n + i] = dist;
      off_dists.push_back(dist);
    }
  }

  std::size_t target_idx = static_cast<std::size_t>(
      std::llround(rr_target * static_cast<double>(n_pairs)));
  target_idx = std::clamp<std::size_t>(target_idx, 1, n_pairs) - 1;
  std::nth_element(off_dists.begin(),
                   off_dists.begin() + static_cast<std::ptrdiff_t>(target_idx),
                   off_dists.end());
  const double eps = off_dists[target_idx];
  res.epsilon = eps;

  // Binary recurrence matrix with main diagonal strictly zeroed (LOI excluded).
  // Relative tolerance preserves strict scale invariance under uniform rescaling.
  const double eps_tol = eps * (1.0 + 1e-12) + 1e-15;
  std::vector<std::uint8_t> R(n * n, 0);
  std::size_t total_rec = 0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      if (dist_mat[i * n + j] <= eps_tol) {
        R[i * n + j] = 1;
        R[j * n + i] = 1;
        total_rec += 2;
      }
    }
  }

  res.recurrence_rate =
      static_cast<double>(total_rec) / static_cast<double>(n * (n - 1));
  if (total_rec == 0) return res;

  // Diagonal line length distribution P(l) over all off-diagonal diagonals (symmetric).
  std::vector<std::size_t> diag_hist(n + 1, 0);
  for (std::size_t k = 1; k < n; ++k) {
    std::size_t run = 0;
    for (std::size_t i = 0; i + k < n; ++i) {
      if (R[i * n + (i + k)] != 0) {
        ++run;
      } else if (run > 0) {
        diag_hist[run] += 2;  // upper + symmetric lower diagonal
        run = 0;
      }
    }
    if (run > 0) diag_hist[run] += 2;
  }

  std::size_t diag_pts_lmin = 0;
  std::size_t diag_lines_lmin = 0;
  std::size_t max_l = 0;
  for (std::size_t l = eff_l_min; l <= n; ++l) {
    if (diag_hist[l] > 0) {
      diag_pts_lmin += l * diag_hist[l];
      diag_lines_lmin += diag_hist[l];
      max_l = l;
    }
  }

  res.determinism =
      std::clamp(static_cast<double>(diag_pts_lmin) / static_cast<double>(total_rec), 0.0, 1.0);
  res.max_diag = static_cast<double>(max_l);
  res.divergence = (max_l > 0) ? (1.0 / static_cast<double>(max_l)) : 0.0;

  if (diag_lines_lmin > 0) {
    double ent = 0.0;
    const double inv_lines = 1.0 / static_cast<double>(diag_lines_lmin);
    for (std::size_t l = eff_l_min; l <= n; ++l) {
      if (diag_hist[l] == 0) continue;
      const double p = static_cast<double>(diag_hist[l]) * inv_lines;
      ent -= p * std::log(p);
    }
    res.diag_entropy = std::max(0.0, ent);
  }

  // Vertical line length distribution P(v) across all columns (LOI excluded).
  std::vector<std::size_t> vert_hist(n + 1, 0);
  for (std::size_t j = 0; j < n; ++j) {
    std::size_t run = 0;
    for (std::size_t i = 0; i < n; ++i) {
      if (R[i * n + j] != 0) {
        ++run;
      } else if (run > 0) {
        ++vert_hist[run];
        run = 0;
      }
    }
    if (run > 0) ++vert_hist[run];
  }

  std::size_t vert_pts_vmin = 0;
  std::size_t vert_lines_vmin = 0;
  std::size_t max_v = 0;
  for (std::size_t v = eff_v_min; v <= n; ++v) {
    if (vert_hist[v] > 0) {
      vert_pts_vmin += v * vert_hist[v];
      vert_lines_vmin += vert_hist[v];
      max_v = v;
    }
  }

  res.laminarity =
      std::clamp(static_cast<double>(vert_pts_vmin) / static_cast<double>(total_rec), 0.0, 1.0);
  res.trapping_time =
      (vert_lines_vmin > 0)
          ? (static_cast<double>(vert_pts_vmin) / static_cast<double>(vert_lines_vmin))
          : 0.0;
  res.max_vert = static_cast<double>(max_v);

  return res;
}

// ============================================================================
// 3. Local Divergence Exponent (Rosenstein 1993 FTLE) & Local Intrinsic Dim
// ============================================================================

struct DivergenceMetrics {
  double ftle = 0.0;
  double local_dim_ratio = 1.0;
  double mean_neighbor_dist = 0.0;
  std::size_t valid_pairs = 0;
};

namespace detail {

// Levina-Bickel (2004) / Two-NN (Facco et al. 2017) harmonic-mean intrinsic dimension
// estimator on point subset [start, end).
inline double estimate_intrinsic_dim_lb(const ShadowManifold& phi,
                                        std::size_t start,
                                        std::size_t end) {
  if (end <= start) return 0.0;
  const std::size_t m = end - start;
  const std::size_t d = phi.dim;
  if (m < 4 || d == 0) return 0.0;

  const std::size_t k_nn = std::clamp<std::size_t>(m / 6, 2, std::min<std::size_t>(5, m - 1));
  double max_coord = 0.0;
  for (std::size_t i = start; i < end; ++i) {
    for (std::size_t c = 0; c < d; ++c) {
      max_coord = std::max(max_coord, std::fabs(phi.at(i, c)));
    }
  }
  const double dist_eps = 1e-12 * std::max(1e-15, max_coord);

  std::vector<double> dists;
  dists.reserve(m - 1);

  double sum_inv_dim = 0.0;
  std::size_t valid_pts = 0;

  for (std::size_t i = start; i < end; ++i) {
    dists.clear();
    const double* pi = phi.points.data() + i * d;
    for (std::size_t j = start; j < end; ++j) {
      if (j == i) continue;
      const double* pj = phi.points.data() + j * d;
      double sq = 0.0;
      for (std::size_t c = 0; c < d; ++c) {
        const double diff = pi[c] - pj[c];
        sq += diff * diff;
      }
      const double dist = std::sqrt(std::max(0.0, sq));
      if (dist > dist_eps) dists.push_back(dist);
    }
    if (dists.size() < k_nn) continue;
    std::nth_element(dists.begin(),
                     dists.begin() + static_cast<std::ptrdiff_t>(k_nn - 1),
                     dists.end());
    std::sort(dists.begin(), dists.begin() + static_cast<std::ptrdiff_t>(k_nn));
    const double tk = dists[k_nn - 1];
    if (tk <= dist_eps) continue;

    double log_sum = 0.0;
    for (std::size_t r = 0; r + 1 < k_nn; ++r) {
      if (dists[r] > dist_eps) {
        log_sum += std::log(tk / dists[r]);
      }
    }
    const double local_inv = log_sum / static_cast<double>(k_nn - 1);
    if (std::isfinite(local_inv) && local_inv > 1e-12) {
      sum_inv_dim += local_inv;
      ++valid_pts;
    }
  }

  if (valid_pts == 0 || sum_inv_dim <= 1e-12) return 0.0;
  const double est = static_cast<double>(valid_pts) / sum_inv_dim;
  return std::clamp(est, 0.0, static_cast<double>(d) * 4.0);
}

}  // namespace detail

// Small-sample Rosenstein et al. (1993) FTLE plus Levina-Bickel / Two-NN local
// intrinsic dimension ratio (trailing window vs full trajectory).
inline DivergenceMetrics compute_rosenstein_ftle(const ShadowManifold& phi,
                                                 std::size_t theiler_window = 1,
                                                 std::size_t fit_steps = 3) {
  DivergenceMetrics res;
  const std::size_t n = phi.n_points;
  const std::size_t d = phi.dim;
  if (n < 4 || d == 0 || fit_steps == 0 || phi.points.size() != n * d ||
      !detail::all_finite(phi.points)) {
    return res;
  }

  // Compute global RMS scale for distance floor.
  std::vector<double> mean(d, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t c = 0; c < d; ++c) mean[c] += phi.at(i, c);
  }
  for (double& m : mean) m /= static_cast<double>(n);
  double var_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t c = 0; c < d; ++c) {
      const double diff = phi.at(i, c) - mean[c];
      var_sum += diff * diff;
    }
  }
  const double rms_scale = std::sqrt(var_sum / static_cast<double>(n));
  const double dist_floor = 1e-12 * (rms_scale > 1e-15 ? rms_scale : 1.0);

  // Local intrinsic dimension ratio (trailing window vs full trajectory).
  const double d_full = detail::estimate_intrinsic_dim_lb(phi, 0, n);
  const std::size_t trail_len = std::min(n, std::max<std::size_t>(6, n / 3));
  const double d_trail = detail::estimate_intrinsic_dim_lb(phi, n - trail_len, n);
  res.local_dim_ratio = (d_full > 1e-12 && d_trail > 0.0) ? (d_trail / d_full) : 1.0;

  if (n <= fit_steps + theiler_window + 1) {
    return res;
  }

  const std::size_t m_elig = n - fit_steps;
  std::vector<std::size_t> nn_idx(m_elig, n);
  std::vector<double> nn_dist(m_elig, 0.0);

  auto euclid = [&](std::size_t a, std::size_t b) noexcept -> double {
    const double* pa = phi.points.data() + a * d;
    const double* pb = phi.points.data() + b * d;
    double sq = 0.0;
    for (std::size_t c = 0; c < d; ++c) {
      const double diff = pa[c] - pb[c];
      sq += diff * diff;
    }
    return std::sqrt(std::max(0.0, sq));
  };

  double sum_d0 = 0.0;
  std::size_t valid = 0;
  for (std::size_t j = 0; j < m_elig; ++j) {
    double best_d = std::numeric_limits<double>::infinity();
    std::size_t best_k = n;
    for (std::size_t k = 0; k < m_elig; ++k) {
      const std::size_t diff_t = (j > k) ? (j - k) : (k - j);
      if (diff_t <= theiler_window) continue;
      const double dist = euclid(j, k);
      if (dist < best_d) {
        best_d = dist;
        best_k = k;
      }
    }
    if (best_k < m_elig && std::isfinite(best_d)) {
      nn_idx[j] = best_k;
      nn_dist[j] = best_d;
      sum_d0 += best_d;
      ++valid;
    }
  }

  res.valid_pairs = valid;
  if (valid == 0) return res;
  res.mean_neighbor_dist = sum_d0 / static_cast<double>(valid);

  // Average log divergence curve y(i) = <ln d_j(i)> over i = i_start .. fit_steps.
  const std::size_t i_start = (fit_steps >= 2) ? 1 : 0;
  const std::size_t n_steps = fit_steps - i_start + 1;
  std::vector<double> avg_log_d(n_steps, 0.0);

  for (std::size_t s = 0; s < n_steps; ++s) {
    const std::size_t step = i_start + s;
    double acc = 0.0;
    for (std::size_t j = 0; j < m_elig; ++j) {
      if (nn_idx[j] >= m_elig) continue;
      const double dist = euclid(j + step, nn_idx[j] + step);
      acc += std::log(std::max(dist, dist_floor));
    }
    avg_log_d[s] = acc / static_cast<double>(valid);
  }

  // Exact OLS slope over step indices i = i_start .. fit_steps.
  double mean_i = 0.0;
  double mean_y = 0.0;
  for (std::size_t s = 0; s < n_steps; ++s) {
    mean_i += static_cast<double>(i_start + s);
    mean_y += avg_log_d[s];
  }
  mean_i /= static_cast<double>(n_steps);
  mean_y /= static_cast<double>(n_steps);

  double cov_iy = 0.0;
  double var_i = 0.0;
  for (std::size_t s = 0; s < n_steps; ++s) {
    const double di = static_cast<double>(i_start + s) - mean_i;
    cov_iy += di * (avg_log_d[s] - mean_y);
    var_i += di * di;
  }

  res.ftle = (var_i > 1e-15 && std::isfinite(cov_iy)) ? (cov_iy / var_i) : 0.0;
  return res;
}

// ============================================================================
// 4. Sugihara et al. (2012) Convergent Cross Mapping (CCM)
// ============================================================================

struct CcmPairResult {
  double rho_min_lib = 0.0;
  double rho_max_lib = 0.0;
  double convergence_slope = 0.0;
  bool convergent = false;
};

// Simplex projection cross-map skill rho(Y_true, Y_hat | M_X) using exponentially
// weighted (dim + 1) nearest neighbors with Theiler exclusion across increasing
// library sizes L_min .. L_max.
inline CcmPairResult compute_ccm_pair(const std::vector<double>& x,
                                      const std::vector<double>& y,
                                      std::size_t dim = 3,
                                      std::size_t tau = 1) {
  CcmPairResult res;
  if (x.size() != y.size() || x.empty() || dim == 0 || tau == 0 ||
      !detail::all_finite(x) || !detail::all_finite(y)) {
    return res;
  }

  const ShadowManifold mx = takens_embed(x, dim, tau);
  const std::size_t n = mx.n_points;
  const std::size_t k_nn = dim + 1;
  const std::size_t theiler = std::max<std::size_t>(1, tau);
  const std::size_t min_viable_lib = k_nn + 2 * theiler + 1;

  if (n < min_viable_lib) {
    return res;
  }

  std::vector<double> y_aligned(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    y_aligned[i] = y[mx.time_offset + i];
  }

  // Precompute pairwise Euclidean distance matrix on M_X.
  std::vector<double> dist_mat(n * n, 0.0);
  double max_pair_dist = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double* pi = mx.points.data() + i * dim;
    for (std::size_t j = i + 1; j < n; ++j) {
      const double* pj = mx.points.data() + j * dim;
      double sq = 0.0;
      for (std::size_t c = 0; c < dim; ++c) {
        const double diff = pi[c] - pj[c];
        sq += diff * diff;
      }
      const double dist = std::sqrt(std::max(0.0, sq));
      dist_mat[i * n + j] = dist;
      dist_mat[j * n + i] = dist;
      if (dist > max_pair_dist) max_pair_dist = dist;
    }
  }
  const double zero_dist_tol = 1e-12 * std::max(1e-15, max_pair_dist);

  auto eval_library = [&](const std::vector<std::size_t>& lib) -> double {
    std::vector<double> y_hat(n, 0.0);
    std::vector<std::pair<double, std::size_t>> cand;
    cand.reserve(lib.size());

    for (std::size_t i = 0; i < n; ++i) {
      cand.clear();
      for (std::size_t j : lib) {
        const std::size_t dt = (i > j) ? (i - j) : (j - i);
        if (dt <= theiler) continue;
        cand.emplace_back(dist_mat[i * n + j], j);
      }
      if (cand.size() < k_nn) return 0.0;

      std::nth_element(cand.begin(),
                       cand.begin() + static_cast<std::ptrdiff_t>(k_nn),
                       cand.end(),
                       [](const auto& a, const auto& b) {
                         if (a.first != b.first) return a.first < b.first;
                         return a.second < b.second;
                       });
      std::sort(cand.begin(), cand.begin() + static_cast<std::ptrdiff_t>(k_nn),
                [](const auto& a, const auto& b) {
                  if (a.first != b.first) return a.first < b.first;
                  return a.second < b.second;
                });

      const double d0 = cand[0].first;
      double pred = 0.0;
      if (d0 <= zero_dist_tol) {
        std::size_t zero_cnt = 0;
        for (std::size_t r = 0; r < k_nn; ++r) {
          if (cand[r].first <= zero_dist_tol) {
            pred += y_aligned[cand[r].second];
            ++zero_cnt;
          }
        }
        pred /= static_cast<double>(std::max<std::size_t>(1, zero_cnt));
      } else {
        double w_sum = 0.0;
        for (std::size_t r = 0; r < k_nn; ++r) {
          const double w = std::exp(-cand[r].first / d0);
          w_sum += w;
          pred += w * y_aligned[cand[r].second];
        }
        pred = (w_sum > 1e-30) ? (pred / w_sum) : y_aligned[cand[0].second];
      }
      y_hat[i] = pred;
    }

    return detail::pearson_corr(y_aligned, y_hat);
  };

  auto mean_rho_at_lib_size = [&](std::size_t lib_size, std::uint64_t seed) -> double {
    if (lib_size >= n) {
      std::vector<std::size_t> full_lib(n);
      std::iota(full_lib.begin(), full_lib.end(), 0);
      return eval_library(full_lib);
    }
    constexpr std::size_t kSamples = 16;
    Xoshiro256StarStar rng(seed);
    std::vector<std::size_t> pool(n);
    std::iota(pool.begin(), pool.end(), 0);
    std::vector<std::size_t> sub(lib_size);

    double rho_sum = 0.0;
    for (std::size_t s = 0; s < kSamples; ++s) {
      // Partial Fisher-Yates shuffle to draw deterministic library without replacement.
      for (std::size_t i = 0; i < lib_size; ++i) {
        const std::size_t j = i + rng.next_index(n - i);
        std::swap(pool[i], pool[j]);
        sub[i] = pool[i];
      }
      rho_sum += eval_library(sub);
    }
    return rho_sum / static_cast<double>(kSamples);
  };

  const std::size_t l_max = n;
  const std::size_t l_min =
      std::min(l_max, std::max(min_viable_lib, std::min<std::size_t>(15, n / 4)));
  const std::size_t l_mid = (l_min + l_max) / 2;

  res.rho_min_lib = mean_rho_at_lib_size(l_min, 0x1a2b3c4d5e6f7081ULL);
  const double rho_mid =
      (l_mid > l_min && l_mid < l_max)
          ? mean_rho_at_lib_size(l_mid, 0x9f8e7d6c5b4a3928ULL)
          : res.rho_min_lib;
  res.rho_max_lib = mean_rho_at_lib_size(l_max, 0ULL);

  res.convergence_slope = res.rho_max_lib - res.rho_min_lib;
  res.convergent = (l_max > l_min) && (res.rho_max_lib > 0.25) &&
                   (res.convergence_slope > 0.05) &&
                   (res.rho_max_lib >= rho_mid - 0.05);
  return res;
}

struct CcmMatrixResult {
  std::size_t n_channels = 0;
  std::vector<double> rho_max;     // row-major n_channels x n_channels
  std::vector<double> conv_slope;  // row-major n_channels x n_channels
  double mean_offdiag_rho = 0.0;
  double mean_offdiag_slope = 0.0;
};

inline CcmMatrixResult compute_ccm_matrix(const std::vector<std::vector<double>>& channels,
                                          std::size_t dim = 3,
                                          std::size_t tau = 1) {
  CcmMatrixResult res;
  std::size_t t_len = 0;
  if (!detail::channels_valid(channels, t_len)) return res;

  const std::size_t q = channels.size();
  res.n_channels = q;
  res.rho_max.assign(q * q, 0.0);
  res.conv_slope.assign(q * q, 0.0);

  double off_rho_sum = 0.0;
  double off_slope_sum = 0.0;
  std::size_t off_cnt = 0;

  for (std::size_t i = 0; i < q; ++i) {
    res.rho_max[i * q + i] = 1.0;
    res.conv_slope[i * q + i] = 0.0;
    for (std::size_t j = 0; j < q; ++j) {
      if (i == j) continue;
      const auto pair_res = compute_ccm_pair(channels[i], channels[j], dim, tau);
      res.rho_max[i * q + j] = pair_res.rho_max_lib;
      res.conv_slope[i * q + j] = pair_res.convergence_slope;
      off_rho_sum += pair_res.rho_max_lib;
      off_slope_sum += pair_res.convergence_slope;
      ++off_cnt;
    }
  }

  if (off_cnt > 0) {
    res.mean_offdiag_rho = off_rho_sum / static_cast<double>(off_cnt);
    res.mean_offdiag_slope = off_slope_sum / static_cast<double>(off_cnt);
  }
  return res;
}

// ============================================================================
// 5. Multivariate IAAFT Phase-Randomized Surrogates & Block Time-Reversal
// ============================================================================

// Multivariate Prichard-Theiler (1994) + Schreiber-Schmitz (2000) phase-synchronized
// IAAFT surrogates. Applies a single shared phase rotation per frequency across all Q
// channels so linear cross-channel cross-spectra, per-channel power spectra, and exact
// per-channel marginal distributions are preserved while destroying nonlinear phase
// coupling.
inline std::vector<std::vector<std::vector<double>>> generate_multivariate_iaaft(
    const std::vector<std::vector<double>>& channels,
    std::size_t n_surrogates,
    std::uint64_t seed,
    std::size_t max_iter = 40) {
  std::vector<std::vector<std::vector<double>>> out;
  std::size_t t_len = 0;
  if (n_surrogates == 0 || !detail::channels_valid(channels, t_len)) {
    return out;
  }

  const std::size_t q = channels.size();
  out.resize(n_surrogates, std::vector<std::vector<double>>(q, std::vector<double>(t_len, 0.0)));
  if (t_len <= 2) {
    for (std::size_t s = 0; s < n_surrogates; ++s) out[s] = channels;
    return out;
  }

  const detail::RealDftPlan plan(t_len);
  const std::size_t n_bins = plan.n_bins;
  const bool even_n = (t_len % 2 == 0);
  const std::size_t k_end = even_n ? (n_bins - 1) : n_bins;

  std::vector<std::vector<double>> sorted_vals(q);
  std::vector<std::vector<detail::cdouble>> orig_spec(q);
  std::vector<double> ch_weights(q, 1.0);

  for (std::size_t c = 0; c < q; ++c) {
    sorted_vals[c] = channels[c];
    std::sort(sorted_vals[c].begin(), sorted_vals[c].end());
    plan.forward(channels[c], orig_spec[c]);
    double ac_power = 0.0;
    for (std::size_t k = 1; k < n_bins; ++k) ac_power += std::norm(orig_spec[c][k]);
    ch_weights[c] = (ac_power > 1e-24) ? (1.0 / ac_power) : 0.0;
  }

  Xoshiro256StarStar rng(seed);
  constexpr double kTwoPi = 2.0 * std::numbers::pi;

  std::vector<std::vector<detail::cdouble>> cur_spec(q, std::vector<detail::cdouble>(n_bins));
  std::vector<std::vector<detail::cdouble>> proj_spec(q, std::vector<detail::cdouble>(n_bins));
  std::vector<std::vector<double>> time_buf(q, std::vector<double>(t_len, 0.0));
  std::vector<std::vector<std::size_t>> prev_rank(q, std::vector<std::size_t>(t_len, 0));
  std::vector<std::size_t> order(t_len);
  std::vector<double> cur_alpha(n_bins, 0.0);

  for (std::size_t s = 0; s < n_surrogates; ++s) {
    // 1. Prichard-Theiler linear phase-randomized initialization (shared random phase alpha_k).
    cur_alpha[0] = 0.0;
    for (std::size_t k = 1; k < k_end; ++k) {
      cur_alpha[k] = rng.next_uniform() * kTwoPi;
    }
    const double nyq_sign = (even_n && (rng.next_u64() & 1ULL) != 0ULL) ? -1.0 : 1.0;

    for (std::size_t c = 0; c < q; ++c) {
      proj_spec[c][0] = orig_spec[c][0];
      for (std::size_t k = 1; k < k_end; ++k) {
        const detail::cdouble rot{std::cos(cur_alpha[k]), std::sin(cur_alpha[k])};
        proj_spec[c][k] = orig_spec[c][k] * rot;
      }
      if (even_n) {
        proj_spec[c][n_bins - 1] = orig_spec[c][n_bins - 1] * nyq_sign;
      }
      plan.inverse(proj_spec[c], time_buf[c]);
    }

    // Initial rank-order amplitude matching.
    for (std::size_t c = 0; c < q; ++c) {
      std::iota(order.begin(), order.end(), 0);
      std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (time_buf[c][a] != time_buf[c][b]) return time_buf[c][a] < time_buf[c][b];
        return a < b;
      });
      for (std::size_t r = 0; r < t_len; ++r) {
        out[s][c][order[r]] = sorted_vals[c][r];
        prev_rank[c][order[r]] = r;
      }
    }

    // 2. Schreiber-Schmitz multivariate phase-synchronized IAAFT iterations.
    for (std::size_t iter = 0; iter < max_iter; ++iter) {
      for (std::size_t c = 0; c < q; ++c) {
        plan.forward(out[s][c], cur_spec[c]);
        proj_spec[c][0] = orig_spec[c][0];
      }

      for (std::size_t k = 1; k < k_end; ++k) {
        detail::cdouble w_sum{0.0, 0.0};
        for (std::size_t c = 0; c < q; ++c) {
          w_sum += ch_weights[c] * cur_spec[c][k] * std::conj(orig_spec[c][k]);
        }
        const double mag = std::abs(w_sum);
        const detail::cdouble rot =
            (mag > 1e-18) ? (w_sum / mag)
                          : detail::cdouble{std::cos(cur_alpha[k]), std::sin(cur_alpha[k])};
        if (mag > 1e-18) cur_alpha[k] = std::arg(rot);
        for (std::size_t c = 0; c < q; ++c) {
          proj_spec[c][k] = orig_spec[c][k] * rot;
        }
      }

      if (even_n) {
        double w_nyq = 0.0;
        for (std::size_t c = 0; c < q; ++c) {
          w_nyq += ch_weights[c] * cur_spec[c][n_bins - 1].real() *
                   orig_spec[c][n_bins - 1].real();
        }
        const double sgn = (w_nyq >= 0.0) ? 1.0 : -1.0;
        for (std::size_t c = 0; c < q; ++c) {
          proj_spec[c][n_bins - 1] = detail::cdouble{orig_spec[c][n_bins - 1].real() * sgn, 0.0};
        }
      }

      bool all_ranks_unchanged = true;
      for (std::size_t c = 0; c < q; ++c) {
        plan.inverse(proj_spec[c], time_buf[c]);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
          if (time_buf[c][a] != time_buf[c][b]) return time_buf[c][a] < time_buf[c][b];
          return a < b;
        });
        for (std::size_t r = 0; r < t_len; ++r) {
          const std::size_t idx_t = order[r];
          if (prev_rank[c][idx_t] != r) {
            all_ranks_unchanged = false;
            prev_rank[c][idx_t] = r;
          }
          out[s][c][idx_t] = sorted_vals[c][r];
        }
      }

      if (all_ranks_unchanged) break;
    }
  }

  return out;
}

// Surrogate 0 is strict full time reversal X^rev(t) = X(T - 1 - t).
// Surrogates 1..n_surrogates-1 are deterministic circular-shifted block-reversed controls
// sharing the same circular shift across all channels.
inline std::vector<std::vector<std::vector<double>>> generate_block_time_reversed(
    const std::vector<std::vector<double>>& channels,
    std::size_t block_len,
    std::size_t n_surrogates,
    std::uint64_t seed) {
  std::vector<std::vector<std::vector<double>>> out;
  std::size_t t_len = 0;
  if (n_surrogates == 0 || !detail::channels_valid(channels, t_len)) {
    return out;
  }

  const std::size_t q = channels.size();
  const std::size_t eff_block = (block_len == 0 || block_len > t_len) ? t_len : block_len;
  out.resize(n_surrogates, std::vector<std::vector<double>>(q, std::vector<double>(t_len, 0.0)));

  // Surrogate 0: strict full time reversal.
  for (std::size_t c = 0; c < q; ++c) {
    for (std::size_t t = 0; t < t_len; ++t) {
      out[0][c][t] = channels[c][t_len - 1 - t];
    }
  }

  // Surrogates 1..n_surrogates-1: common circular shift + per-block time reversal.
  Xoshiro256StarStar rng(seed);
  for (std::size_t s = 1; s < n_surrogates; ++s) {
    const std::size_t shift = rng.next_index(t_len);
    for (std::size_t c = 0; c < q; ++c) {
      auto& dst = out[s][c];
      for (std::size_t t = 0; t < t_len; ++t) {
        dst[t] = channels[c][(t + shift) % t_len];
      }
      for (std::size_t b = 0; b < t_len; b += eff_block) {
        const std::size_t b_end = std::min(t_len, b + eff_block);
        std::reverse(dst.begin() + static_cast<std::ptrdiff_t>(b),
                     dst.begin() + static_cast<std::ptrdiff_t>(b_end));
      }
    }
  }

  return out;
}

// ============================================================================
// 6. Stage B Local Equation-Reconstruction Benchmarks
//    (Local Tangent Jacobian, Sparse Ridge SINDy STLSQ, Ridge EDMD Koopman)
// ============================================================================

struct StageBMetrics {
  double tangent_spectral_radius = 0.0;
  double tangent_non_normality = 0.0;
  double sindy_residual_norm = 0.0;
  double sindy_nonlinear_energy = 0.0;
  double edmd_slow_eigenvalue = 0.0;
  double edmd_spectral_gap = 1.0;
};

inline StageBMetrics compute_stage_b_local_dynamics(const ShadowManifold& phi,
                                                    double ridge_lambda = 1e-2) {
  StageBMetrics res;
  const std::size_t n = phi.n_points;
  const std::size_t d = phi.dim;
  if (n < 4 || d == 0 || phi.points.size() != n * d || !detail::all_finite(phi.points) ||
      !std::isfinite(ridge_lambda) || ridge_lambda < 0.0) {
    return res;
  }

  const std::size_t m = n - 1;  // transition pairs (t -> t+1)
  const double eff_lambda = std::max(ridge_lambda, 1e-10);

  // --------------------------------------------------------------------------
  // 6a. Local Ridge-Regularized Tangent Jacobian: Phi(t+1) ~ A Phi(t) + b
  // --------------------------------------------------------------------------
  std::vector<double> x_mean(d, 0.0);
  std::vector<double> y_mean(d, 0.0);
  for (std::size_t t = 0; t < m; ++t) {
    for (std::size_t c = 0; c < d; ++c) {
      x_mean[c] += phi.at(t, c);
      y_mean[c] += phi.at(t + 1, c);
    }
  }
  const double inv_m = 1.0 / static_cast<double>(m);
  for (std::size_t c = 0; c < d; ++c) {
    x_mean[c] *= inv_m;
    y_mean[c] *= inv_m;
  }

  std::vector<std::vector<double>> xtx(d, std::vector<double>(d, 0.0));
  std::vector<std::vector<double>> xty(d, std::vector<double>(d, 0.0));
  for (std::size_t t = 0; t < m; ++t) {
    for (std::size_t i = 0; i < d; ++i) {
      const double xi = phi.at(t, i) - x_mean[i];
      for (std::size_t j = 0; j < d; ++j) {
        xtx[i][j] += xi * (phi.at(t, j) - x_mean[j]);
        xty[i][j] += xi * (phi.at(t + 1, j) - y_mean[j]);
      }
    }
  }
  for (std::size_t i = 0; i < d; ++i) xtx[i][i] += eff_lambda;

  // Solve xtx * W[:, col] = xty[:, col]; then A[row][col] = W[col][row].
  std::vector<std::vector<double>> A(d, std::vector<double>(d, 0.0));
  std::vector<double> rhs(d, 0.0);
  std::vector<double> sol(d, 0.0);
  for (std::size_t col = 0; col < d; ++col) {
    for (std::size_t i = 0; i < d; ++i) rhs[i] = xty[i][col];
    if (detail::solve_spd_or_general(xtx, rhs, sol)) {
      for (std::size_t i = 0; i < d; ++i) A[col][i] = sol[i];
    }
  }

  res.tangent_spectral_radius = detail::real_matrix_spectral_radius(A);

  // Henrici / departure-from-normality index: ||A^T A - A A^T||_F / (||A||_F^2 + eps).
  double frob_a_sq = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) frob_a_sq += A[i][j] * A[i][j];
  }
  double comm_frob_sq = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) {
      double ata = 0.0;
      double aat = 0.0;
      for (std::size_t k = 0; k < d; ++k) {
        ata += A[k][i] * A[k][j];
        aat += A[i][k] * A[j][k];
      }
      const double diff = ata - aat;
      comm_frob_sq += diff * diff;
    }
  }
  res.tangent_non_normality =
      std::sqrt(std::max(0.0, comm_frob_sq)) / (frob_a_sq + 1e-12);

  // Standardized coordinates (same shift/scale for X and Y) for well-conditioned SINDy & EDMD.
  std::vector<double> x_scale(d, 1.0);
  for (std::size_t c = 0; c < d; ++c) {
    double var = 0.0;
    for (std::size_t t = 0; t < m; ++t) {
      const double diff = phi.at(t, c) - x_mean[c];
      var += diff * diff;
    }
    const double sd = std::sqrt(var * inv_m);
    x_scale[c] = (std::isfinite(sd) && sd > 1e-12) ? sd : 1.0;
  }

  std::vector<double> xs(m * d, 0.0);
  std::vector<double> ys(m * d, 0.0);
  for (std::size_t t = 0; t < m; ++t) {
    for (std::size_t c = 0; c < d; ++c) {
      xs[t * d + c] = (phi.at(t, c) - x_mean[c]) / x_scale[c];
      ys[t * d + c] = (phi.at(t + 1, c) - x_mean[c]) / x_scale[c];
    }
  }

  // --------------------------------------------------------------------------
  // 6b. Sparse Degree-2 Polynomial SINDy via STLSQ (Brunton et al. 2016)
  // --------------------------------------------------------------------------
  const bool full_quad = (d <= 10);
  const std::size_t n_quad = full_quad ? (d * (d + 1) / 2) : d;
  const std::size_t p_sindy = 1 + d + n_quad;

  std::vector<double> theta(m * p_sindy, 0.0);
  for (std::size_t t = 0; t < m; ++t) {
    double* row = theta.data() + t * p_sindy;
    const double* xt = xs.data() + t * d;
    std::size_t col = 0;
    row[col++] = 1.0;
    for (std::size_t i = 0; i < d; ++i) row[col++] = xt[i];
    if (full_quad) {
      for (std::size_t i = 0; i < d; ++i) {
        for (std::size_t j = i; j < d; ++j) {
          row[col++] = xt[i] * xt[j];
        }
      }
    } else {
      for (std::size_t i = 0; i < d; ++i) row[col++] = xt[i] * xt[i];
    }
  }

  // Precompute full Gram matrix G = Theta^T Theta.
  std::vector<std::vector<double>> G_full(p_sindy, std::vector<double>(p_sindy, 0.0));
  for (std::size_t t = 0; t < m; ++t) {
    const double* row = theta.data() + t * p_sindy;
    for (std::size_t i = 0; i < p_sindy; ++i) {
      const double ri = row[i];
      for (std::size_t j = i; j < p_sindy; ++j) {
        G_full[i][j] += ri * row[j];
      }
    }
  }
  for (std::size_t i = 0; i < p_sindy; ++i) {
    for (std::size_t j = 0; j < i; ++j) G_full[i][j] = G_full[j][i];
  }

  constexpr double kStlsqThreshold = 0.05;
  constexpr std::size_t kStlsqMaxIter = 10;
  std::vector<std::vector<double>> xi(d, std::vector<double>(p_sindy, 0.0));

  for (std::size_t target = 0; target < d; ++target) {
    std::vector<double> rhs_full(p_sindy, 0.0);
    for (std::size_t t = 0; t < m; ++t) {
      const double yt = ys[t * d + target];
      const double* row = theta.data() + t * p_sindy;
      for (std::size_t i = 0; i < p_sindy; ++i) rhs_full[i] += row[i] * yt;
    }

    std::vector<std::uint8_t> active(p_sindy, 1);
    std::vector<double> w(p_sindy, 0.0);

    for (std::size_t iter = 0; iter < kStlsqMaxIter; ++iter) {
      std::vector<std::size_t> idx_act;
      idx_act.reserve(p_sindy);
      for (std::size_t i = 0; i < p_sindy; ++i) {
        if (active[i] != 0) idx_act.push_back(i);
      }
      if (idx_act.empty()) break;

      const std::size_t k = idx_act.size();
      std::vector<std::vector<double>> G_sub(k, std::vector<double>(k, 0.0));
      std::vector<double> b_sub(k, 0.0);
      for (std::size_t a = 0; a < k; ++a) {
        const std::size_t ia = idx_act[a];
        b_sub[a] = rhs_full[ia];
        for (std::size_t b = 0; b < k; ++b) {
          G_sub[a][b] = G_full[ia][idx_act[b]];
        }
        if (ia > 0) G_sub[a][a] += eff_lambda;
      }

      std::vector<double> w_sub;
      if (!detail::solve_spd_or_general(G_sub, b_sub, w_sub)) break;

      std::fill(w.begin(), w.end(), 0.0);
      std::size_t best_col = idx_act[0];
      double best_abs = -1.0;
      for (std::size_t a = 0; a < k; ++a) {
        const std::size_t ia = idx_act[a];
        w[ia] = w_sub[a];
        const double mag = std::fabs(w_sub[a]);
        if (mag > best_abs) {
          best_abs = mag;
          best_col = ia;
        }
      }

      bool changed = false;
      std::size_t remain = 0;
      for (std::size_t i = 0; i < p_sindy; ++i) {
        if (active[i] == 0) continue;
        if (std::fabs(w[i]) < kStlsqThreshold) {
          active[i] = 0;
          w[i] = 0.0;
          changed = true;
        } else {
          ++remain;
        }
      }
      if (remain == 0) {
        active[best_col] = 1;
        break;
      }
      if (!changed) break;
    }
    xi[target] = w;
  }

  // Evaluate normalized SINDy prediction residual and nonlinear term energy ratio.
  double resid_sq = 0.0;
  double y_var_sq = 0.0;
  double lin_energy_sq = 0.0;
  double nl_energy_sq = 0.0;

  for (std::size_t target = 0; target < d; ++target) {
    double ym = 0.0;
    for (std::size_t t = 0; t < m; ++t) ym += ys[t * d + target];
    ym *= inv_m;

    std::vector<double> y_lin(m, 0.0);
    std::vector<double> y_nl(m, 0.0);
    double lin_mean = 0.0;
    double nl_mean = 0.0;

    for (std::size_t t = 0; t < m; ++t) {
      const double* row = theta.data() + t * p_sindy;
      const double c0 = xi[target][0];
      double lin_part = 0.0;
      for (std::size_t i = 1; i <= d; ++i) lin_part += row[i] * xi[target][i];
      double nl_part = 0.0;
      for (std::size_t i = 1 + d; i < p_sindy; ++i) nl_part += row[i] * xi[target][i];

      const double pred = c0 + lin_part + nl_part;
      const double yt = ys[t * d + target];
      const double err = yt - pred;
      resid_sq += err * err;
      const double dy = yt - ym;
      y_var_sq += dy * dy;

      y_lin[t] = lin_part;
      y_nl[t] = nl_part;
      lin_mean += lin_part;
      nl_mean += nl_part;
    }

    lin_mean *= inv_m;
    nl_mean *= inv_m;
    for (std::size_t t = 0; t < m; ++t) {
      const double dl = y_lin[t] - lin_mean;
      const double dnl = y_nl[t] - nl_mean;
      lin_energy_sq += dl * dl;
      nl_energy_sq += dnl * dnl;
    }
  }

  res.sindy_residual_norm =
      std::sqrt(std::max(0.0, resid_sq)) / (std::sqrt(std::max(0.0, y_var_sq)) + 1e-12);
  res.sindy_nonlinear_energy =
      nl_energy_sq / (lin_energy_sq + nl_energy_sq + 1e-12);

  // --------------------------------------------------------------------------
  // 6c. Ridge EDMD Koopman Matrix K on [1, x, x^2] (Williams et al. 2015)
  // --------------------------------------------------------------------------
  const std::size_t m_obs = 1 + 2 * d;
  std::vector<double> psi_x(m * m_obs, 0.0);
  std::vector<double> psi_y(m * m_obs, 0.0);
  for (std::size_t t = 0; t < m; ++t) {
    double* rx = psi_x.data() + t * m_obs;
    double* ry = psi_y.data() + t * m_obs;
    const double* xt = xs.data() + t * d;
    const double* yt = ys.data() + t * d;
    rx[0] = 1.0;
    ry[0] = 1.0;
    for (std::size_t c = 0; c < d; ++c) {
      rx[1 + c] = xt[c];
      ry[1 + c] = yt[c];
      rx[1 + d + c] = xt[c] * xt[c];
      ry[1 + d + c] = yt[c] * yt[c];
    }
  }

  // Regularize non-constant observables only so constant eigenfunction lambda_1 == 1 is exact.
  std::vector<std::vector<double>> G_edmd(m_obs, std::vector<double>(m_obs, 0.0));
  std::vector<std::vector<double>> A_edmd(m_obs, std::vector<double>(m_obs, 0.0));
  for (std::size_t t = 0; t < m; ++t) {
    const double* rx = psi_x.data() + t * m_obs;
    const double* ry = psi_y.data() + t * m_obs;
    for (std::size_t i = 0; i < m_obs; ++i) {
      const double rxi = rx[i];
      for (std::size_t j = 0; j < m_obs; ++j) {
        G_edmd[i][j] += rxi * rx[j];
        A_edmd[i][j] += rxi * ry[j];
      }
    }
  }
  for (std::size_t i = 1; i < m_obs; ++i) G_edmd[i][i] += eff_lambda;

  // Solve G_edmd * K[:, col] = A_edmd[:, col] for nontrivial columns 1..m_obs-1.
  const std::size_t n_sub = m_obs - 1;
  std::vector<std::vector<double>> K_sub(n_sub, std::vector<double>(n_sub, 0.0));
  std::vector<double> rhs_e(m_obs, 0.0);
  std::vector<double> sol_e(m_obs, 0.0);
  for (std::size_t col = 1; col < m_obs; ++col) {
    for (std::size_t i = 0; i < m_obs; ++i) rhs_e[i] = A_edmd[i][col];
    if (detail::solve_spd_or_general(G_edmd, rhs_e, sol_e)) {
      for (std::size_t i = 1; i < m_obs; ++i) {
        K_sub[i - 1][col - 1] = sol_e[i];
      }
    }
  }

  const double lambda2 = detail::real_matrix_spectral_radius(K_sub);
  res.edmd_slow_eigenvalue = std::isfinite(lambda2) ? lambda2 : 0.0;
  res.edmd_spectral_gap = 1.0 - res.edmd_slow_eigenvalue;

  return res;
}

// ============================================================================
// 7. Classical Univariate Critical Slowing Down (CSD) Baselines
// ============================================================================

struct ClassicalCsdMetrics {
  double max_ar1 = 0.0;
  double mean_ar1 = 0.0;
  double max_var_ratio = 1.0;
  double mean_var_ratio = 1.0;
  double max_abs_skew = 0.0;
};

// Trailing rolling lag-1 autocorrelation, variance ratio vs initial baseline window,
// and skewness across all channels.
inline ClassicalCsdMetrics compute_classical_csd(
    const std::vector<std::vector<double>>& channels,
    std::size_t window) {
  ClassicalCsdMetrics res;
  if (channels.empty()) return res;

  double sum_ar1 = 0.0;
  double sum_vr = 0.0;
  double max_ar1 = -std::numeric_limits<double>::infinity();
  double max_vr = -std::numeric_limits<double>::infinity();
  double max_skew = 0.0;
  std::size_t valid = 0;

  for (const auto& ch : channels) {
    const std::size_t n = ch.size();
    if (n < 3 || !detail::all_finite(ch)) continue;
    const std::size_t w = std::min(n, std::max<std::size_t>(3, window));
    const std::size_t t0 = n - w;

    // Lag-1 autocorrelation on trailing window [t0, n).
    std::vector<double> a(ch.begin() + static_cast<std::ptrdiff_t>(t0),
                          ch.begin() + static_cast<std::ptrdiff_t>(n - 1));
    std::vector<double> b(ch.begin() + static_cast<std::ptrdiff_t>(t0 + 1), ch.end());
    const double ar1 = detail::pearson_corr(a, b);

    // Trailing variance & skewness on [t0, n).
    double m_trail = 0.0;
    for (std::size_t t = t0; t < n; ++t) m_trail += ch[t];
    m_trail /= static_cast<double>(w);
    double m2 = 0.0;
    double m3 = 0.0;
    for (std::size_t t = t0; t < n; ++t) {
      const double diff = ch[t] - m_trail;
      const double d2 = diff * diff;
      m2 += d2;
      m3 += d2 * diff;
    }
    const double var_trail = m2 / static_cast<double>(w);
    const double abs_skew =
        (var_trail > 1e-24)
            ? (std::fabs(m3 / static_cast<double>(w)) / std::pow(var_trail, 1.5))
            : 0.0;

    // Initial baseline variance on [0, w).
    double m_base = 0.0;
    for (std::size_t t = 0; t < w; ++t) m_base += ch[t];
    m_base /= static_cast<double>(w);
    double m2_base = 0.0;
    for (std::size_t t = 0; t < w; ++t) {
      const double diff = ch[t] - m_base;
      m2_base += diff * diff;
    }
    const double var_base = m2_base / static_cast<double>(w);

    double vr = 1.0;
    if (var_base > 1e-24) {
      vr = var_trail / var_base;
    } else if (var_trail > 1e-24) {
      vr = var_trail / 1e-24;
    }

    sum_ar1 += ar1;
    sum_vr += vr;
    if (ar1 > max_ar1) max_ar1 = ar1;
    if (vr > max_vr) max_vr = vr;
    if (abs_skew > max_skew) max_skew = abs_skew;
    ++valid;
  }

  if (valid > 0) {
    res.max_ar1 = max_ar1;
    res.mean_ar1 = sum_ar1 / static_cast<double>(valid);
    res.max_var_ratio = max_vr;
    res.mean_var_ratio = sum_vr / static_cast<double>(valid);
    res.max_abs_skew = max_skew;
  }
  return res;
}

// ============================================================================
// 8. Compile-Time & Runtime Neutrality Declaration Section 3.6 Firewall
// ============================================================================

enum class PurposeMode {
  PreventiveInfrastructureSupport,
  SolidarityBudgetAllocation,
  CareFloorProtection,
  DiagnosticCascadeAudit,
  NeighborhoodRedlining,
  PunitiveWelfareScreening,
  SpeculativeDisplacementTargeting,
  CoerciveCreditOrInsuranceScoring
};

constexpr bool is_admitted_purpose(PurposeMode m) noexcept {
  switch (m) {
    case PurposeMode::PreventiveInfrastructureSupport:
    case PurposeMode::SolidarityBudgetAllocation:
    case PurposeMode::CareFloorProtection:
    case PurposeMode::DiagnosticCascadeAudit:
      return true;
    case PurposeMode::NeighborhoodRedlining:
    case PurposeMode::PunitiveWelfareScreening:
    case PurposeMode::SpeculativeDisplacementTargeting:
    case PurposeMode::CoerciveCreditOrInsuranceScoring:
      return false;
  }
  return false;
}

template <PurposeMode M>
struct AdmittedPurposeGuard {
  static_assert(
      is_admitted_purpose(M),
      "Refused under Wanhong Huang Declaration of Permanent Political Neutrality Section 3.6.");
  static constexpr PurposeMode mode = M;
  static constexpr bool admitted = true;
};

struct FirewallVerdict {
  bool admitted = false;
  PurposeMode mode = PurposeMode::NeighborhoodRedlining;
  const char* code = "";
  const char* citation = "";
  const char* reason = "";
};

constexpr FirewallVerdict evaluate_psr_firewall(PurposeMode m) noexcept {
  constexpr const char* kCitation =
      "Wanhong Huang Declaration of Permanent Political Neutrality Section 3.6";
  switch (m) {
    case PurposeMode::PreventiveInfrastructureSupport:
      return FirewallVerdict{
          true, m, "ADMITTED_PREVENTIVE_INFRASTRUCTURE", kCitation,
          "Admitted under Section 3.6: preventive public infrastructure resilience support."};
    case PurposeMode::SolidarityBudgetAllocation:
      return FirewallVerdict{
          true, m, "ADMITTED_SOLIDARITY_BUDGET", kCitation,
          "Admitted under Section 3.6: solidarity fiscal transfer and buffer allocation."};
    case PurposeMode::CareFloorProtection:
      return FirewallVerdict{
          true, m, "ADMITTED_CARE_FLOOR", kCitation,
          "Admitted under Section 3.6: protecting essential care floors and basic services."};
    case PurposeMode::DiagnosticCascadeAudit:
      return FirewallVerdict{
          true, m, "ADMITTED_DIAGNOSTIC_AUDIT", kCitation,
          "Admitted under Section 3.6: open scientific diagnostic audit of systemic cascades."};
    case PurposeMode::NeighborhoodRedlining:
      return FirewallVerdict{
          false, m, "REFUSED_NEIGHBORHOOD_REDLINING", kCitation,
          "Refused under Section 3.6 Care-Ethics Guardrail: neighborhood redlining and "
          "spatial exclusion are prohibited."};
    case PurposeMode::PunitiveWelfareScreening:
      return FirewallVerdict{
          false, m, "REFUSED_PUNITIVE_WELFARE_SCREENING", kCitation,
          "Refused under Section 3.6 Care-Ethics Guardrail: punitive welfare screening and "
          "benefit denial targeting are prohibited."};
    case PurposeMode::SpeculativeDisplacementTargeting:
      return FirewallVerdict{
          false, m, "REFUSED_SPECULATIVE_DISPLACEMENT", kCitation,
          "Refused under Section 3.6 Care-Ethics Guardrail: speculative displacement and "
          "distressed-asset targeting are prohibited."};
    case PurposeMode::CoerciveCreditOrInsuranceScoring:
      return FirewallVerdict{
          false, m, "REFUSED_COERCIVE_SCORING", kCitation,
          "Refused under Section 3.6 Care-Ethics Guardrail: coercive credit or insurance "
          "scoring and coverage denial are prohibited."};
  }
  return FirewallVerdict{
      false, m, "REFUSED_UNKNOWN_PURPOSE", kCitation,
      "Refused under Section 3.6 Care-Ethics Guardrail: unrecognized purpose mode."};
}

namespace detail {

constexpr char ascii_lower(char c) noexcept {
  return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

constexpr bool is_ascii_alpha(char c) noexcept {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

constexpr bool is_ascii_upper(char c) noexcept {
  return (c >= 'A' && c <= 'Z');
}

constexpr bool is_ascii_lower(char c) noexcept {
  return (c >= 'a' && c <= 'z');
}

constexpr bool is_ascii_digit(char c) noexcept {
  return (c >= '0' && c <= '9');
}

constexpr bool is_ascii_alnum(char c) noexcept {
  return is_ascii_alpha(c) || is_ascii_digit(c);
}

constexpr bool token_eq_ci(std::string_view tok, std::string_view lower_target) noexcept {
  if (tok.size() != lower_target.size()) return false;
  for (std::size_t i = 0; i < tok.size(); ++i) {
    if (ascii_lower(tok[i]) != lower_target[i]) return false;
  }
  return true;
}

}  // namespace detail

// Refuses intimate/protected demographic targeting attribute names (including
// snake_case, kebab-case, space-separated, and CamelCase forms) while admitting
// aggregate municipal/regional deprivation and infrastructure indicators.
constexpr bool has_prohibited_attribute_name(std::string_view col) noexcept {
  constexpr std::size_t kMaxTokens = 32;
  std::array<std::string_view, kMaxTokens> tokens{};
  std::size_t n_tok = 0;

  std::size_t i = 0;
  const std::size_t len = col.size();
  while (i < len && n_tok < kMaxTokens) {
    while (i < len && !detail::is_ascii_alnum(col[i])) ++i;
    if (i >= len) break;
    const std::size_t start = i;
    ++i;
    while (i < len && detail::is_ascii_alnum(col[i])) {
      // Split CamelCase boundaries: lower->Upper or Acronym->Word.
      if (detail::is_ascii_upper(col[i]) &&
          (detail::is_ascii_lower(col[i - 1]) ||
           (i + 1 < len && detail::is_ascii_lower(col[i + 1]) &&
            detail::is_ascii_upper(col[i - 1])))) {
        break;
      }
      ++i;
    }
    tokens[n_tok++] = col.substr(start, i - start);
  }

  constexpr std::array<std::string_view, 12> kSingleBlocked = {
      "race",      "racial",    "ethnicity", "ethnic",
      "religion",  "religious", "caste",     "genetic",
      "genetics",  "genomic",   "biometric", "biometrics"};

  for (std::size_t t = 0; t < n_tok; ++t) {
    for (std::string_view blocked : kSingleBlocked) {
      if (detail::token_eq_ci(tokens[t], blocked)) return true;
    }
  }

  // Multi-token blocked phrases (checked as contiguous token subsequences).
  auto has_pair = [&](std::string_view a, std::string_view b) constexpr noexcept -> bool {
    for (std::size_t t = 0; t + 1 < n_tok; ++t) {
      if (detail::token_eq_ci(tokens[t], a) && detail::token_eq_ci(tokens[t + 1], b)) {
        return true;
      }
    }
    return false;
  };

  auto has_triple = [&](std::string_view a, std::string_view b,
                        std::string_view c) constexpr noexcept -> bool {
    for (std::size_t t = 0; t + 2 < n_tok; ++t) {
      if (detail::token_eq_ci(tokens[t], a) && detail::token_eq_ci(tokens[t + 1], b) &&
          detail::token_eq_ci(tokens[t + 2], c)) {
        return true;
      }
    }
    return false;
  };

  if (has_pair("credit", "score") || has_pair("credit", "rating") ||
      has_pair("political", "affiliation") || has_pair("party", "affiliation") ||
      has_pair("sexual", "orientation") || has_pair("criminal", "record") ||
      has_triple("criminal", "record", "individual") ||
      has_triple("individual", "criminal", "record")) {
    return true;
  }

  return false;
}

}  // namespace klimax::psr
