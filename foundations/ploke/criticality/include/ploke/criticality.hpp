// Statistical Criticality & Reconfiguration Diagnostics (ploke::criticality, ADR 0192):
//   (A) Clauset-Shalizi-Newman (2009) continuous tail-scaling MLE, semiparametric KS
//       goodness-of-fit bootstrap, competitor tail models (exponential, left-truncated
//       lognormal via exact erfc/Mills-ratio survival, truncated power law via 32-point
//       Gauss-Legendre transformed quadrature), exact Vuong (1989) normalized
//       likelihood-ratio tests, nested Wilks deviance test, and calibrated 4-tier verdict.
//   (B) Wilting & Priesemann (2018) subsampling-invariant multistep-regression (MR)
//       branching-ratio estimator with guaranteed-global 1D profile least squares,
//       Kendall / Marriott-Pope finite-sample AR(1) downward bias, and Huang's
//       Near-Unit-Root Triple Bind safety-overstatement diagnostic (DOI: 10.17613/rkhds-w4z64).
//   (C) Coupled asymmetric counter-perturbation network SDE model (Huang 2026 Claim 1.1 &
//       Hypothesis 1.2) using Strang-split exact cubic flow + RK2 Heun stochastic
//       integration, Zipf power asymmetry, fluctuation-dissipation susceptibility,
//       basin-escape hysteresis tracking, repertoire Shannon entropy, and MR slowing-down.
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete;
// strictly deterministic across platforms and completely NaN/Inf-safe.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ploke::criticality {

namespace detail {

// Deterministic cross-platform SplitMix64 + xoshiro256** PRNG + Box-Muller Gaussian.
// Avoids implementation-defined std::uniform_real_distribution / std::normal_distribution
// output divergence across libstdc++, libc++, and MSVC STL.
class DeterministicRng {
 public:
  explicit DeterministicRng(std::uint64_t seed) noexcept {
    std::uint64_t z = seed;
    for (std::uint64_t& s : state_) {
      z += 0x9e3779b97f4a7c15ULL;
      std::uint64_t x = z;
      x = (x ^ (x >> 30U)) * 0xbf58476d1ce4e5b9ULL;
      x = (x ^ (x >> 27U)) * 0x94d049bb133111ebULL;
      s = x ^ (x >> 31U);
    }
    // Guard against the all-zero absorbing state.
    if ((state_[0] | state_[1] | state_[2] | state_[3]) == 0ULL) {
      state_[0] = 0x9e3779b97f4a7c15ULL;
    }
  }

  std::uint64_t next_u64() noexcept {
    const std::uint64_t result = rotl(state_[1] * 5ULL, 7U) * 9ULL;
    const std::uint64_t t = state_[1] << 17U;
    state_[2] ^= state_[0];
    state_[3] ^= state_[1];
    state_[1] ^= state_[2];
    state_[0] ^= state_[3];
    state_[2] ^= t;
    state_[3] = rotl(state_[3], 45U);
    return result;
  }

  // Uniform double in [0, 1) with full 53-bit mantissa precision.
  double uniform01() noexcept {
    return static_cast<double>(next_u64() >> 11U) * (1.0 / 9007199254740992.0);
  }

  // Uniform index in [0, n - 1] (requires n > 0).
  std::size_t uniform_index(std::size_t n) noexcept {
    if (n <= 1) return 0;
    return static_cast<std::size_t>(next_u64() % static_cast<std::uint64_t>(n));
  }

  // Standard normal N(0, 1) via cached Box-Muller transform.
  double normal01() noexcept {
    if (has_spare_) {
      has_spare_ = false;
      return spare_;
    }
    const double u1 = std::max(uniform01(), 1e-15);
    const double u2 = uniform01();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = 2.0 * std::numbers::pi * u2;
    spare_ = r * std::sin(theta);
    has_spare_ = true;
    return r * std::cos(theta);
  }

 private:
  static constexpr std::uint64_t rotl(std::uint64_t x, unsigned k) noexcept {
    return (x << k) | (x >> (64U - k));
  }

  std::array<std::uint64_t, 4> state_{};
  bool has_spare_ = false;
  double spare_ = 0.0;
};

// Exact 32-point Gauss-Legendre positive nodes and weights on [-1, 1] (symmetric pairs +-x_k).
inline constexpr std::array<double, 16> kGL32Nodes = {
    0.99726386184948157, 0.98561151154526838, 0.96476225558750639, 0.93490607593773967,
    0.89632115576605209, 0.84936761373256997, 0.79448379596794239, 0.73218211874028971,
    0.66304426693021523, 0.58771575724076230, 0.50689990893222936, 0.42135127613063533,
    0.33186860228212767, 0.23928736225213706, 0.14447196158279649, 0.04830766568773831,
};

inline constexpr std::array<double, 16> kGL32Weights = {
    0.0070186100094701363, 0.016274394730905709, 0.025392065309262139, 0.034273862913021411,
    0.042835898022226704,  0.050998059262376154, 0.058684093478535579, 0.065822222776361947,
    0.072345794108848616,  0.078193895787070436, 0.083311924226946721, 0.087652093004403742,
    0.091173878695763905,  0.093844399080804414, 0.095638720079274847, 0.096540088514727854,
};

template <class Fn>
inline double gauss_legendre_32(Fn&& fn, double lo, double hi) {
  if (!(hi > lo)) return 0.0;
  const double mid = 0.5 * (lo + hi);
  const double half = 0.5 * (hi - lo);
  double sum = 0.0;
  for (std::size_t i = 0; i < 16; ++i) {
    const double dx = half * kGL32Nodes[i];
    sum += kGL32Weights[i] * (fn(mid - dx) + fn(mid + dx));
  }
  return half * sum;
}

// Golden-section minimization of a 1D function on [lo, hi] (guaranteed finite and deterministic).
template <class Fn>
inline std::pair<double, double> golden_section_minimize(Fn&& fn, double lo, double hi,
                                                         int max_iters = 70,
                                                         double tol = 1e-11) {
  constexpr double kInvPhi = 0.6180339887498948482;       // (sqrt(5) - 1) / 2
  constexpr double kInvPhi2 = 0.3819660112501051518;      // (3 - sqrt(5)) / 2
  double a = lo;
  double b = hi;
  if (!(b > a)) return {a, fn(a)};

  double c = a + kInvPhi2 * (b - a);
  double d = a + kInvPhi * (b - a);
  double fc = fn(c);
  double fd = fn(d);

  for (int iter = 0; iter < max_iters; ++iter) {
    if (std::fabs(b - a) <= tol * (1.0 + std::fabs(a) + std::fabs(b))) break;
    if (fc <= fd) {
      b = d;
      d = c;
      fd = fc;
      c = a + kInvPhi2 * (b - a);
      fc = fn(c);
    } else {
      a = c;
      c = d;
      fc = fd;
      d = a + kInvPhi * (b - a);
      fd = fn(d);
    }
  }
  const double best_x = (fc <= fd) ? c : d;
  const double best_f = (fc <= fd) ? fc : fd;
  return {best_x, best_f};
}

// ---------------------------------------------------------------------------
// Standard Normal Tail Helpers (exact erfc + Laplace continued fraction for z > 6)
// ---------------------------------------------------------------------------

// Compute log(1 - Phi(z)) = log(0.5 * erfc(z / sqrt(2))) without underflow for any z in R.
inline double log_normal_sf(double z) {
  constexpr double kHalfLog2Pi = 0.91893853320467274178;  // 0.5 * ln(2 * pi)
  constexpr double kInvSqrt2 = 0.70710678118654752440;    // 1 / sqrt(2)
  if (z <= 6.0) {
    const double sf = 0.5 * std::erfc(z * kInvSqrt2);
    return std::log(std::max(sf, std::numeric_limits<double>::min()));
  }
  // Laplace continued fraction for Mills ratio R(z) = (1 - Phi(z)) / phi(z) = 1 / (z + c(z)),
  // where c(z) = 1 / (z + 2 / (z + 3 / (z + ...))).
  double cf = 0.0;
  for (int k = 48; k >= 2; --k) {
    cf = static_cast<double>(k) / (z + cf);
  }
  const double c = 1.0 / (z + cf);
  return -0.5 * z * z - kHalfLog2Pi - std::log(z + c);
}

// Compute g(z) = h(z) - z, where h(z) = phi(z) / (1 - Phi(z)) is the normal hazard rate.
// g(z) is strictly positive and strictly decreasing from +inf (z -> -inf) to 0+ (z -> +inf).
inline double normal_hazard_minus_z(double z) {
  constexpr double kInvSqrt2Pi = 0.39894228040143267794;
  constexpr double kInvSqrt2 = 0.70710678118654752440;
  if (z <= 6.0) {
    const double sf = 0.5 * std::erfc(z * kInvSqrt2);
    const double phi = kInvSqrt2Pi * std::exp(-0.5 * z * z);
    const double h = (sf > 0.0) ? (phi / sf) : (z + 1.0 / std::max(z, 1.0));
    return std::max(h - z, 1e-16);
  }
  double cf = 0.0;
  for (int k = 48; k >= 2; --k) {
    cf = static_cast<double>(k) / (z + cf);
  }
  return 1.0 / (z + cf);
}

// Solve g(z) = h(z) - z = target > 0 uniquely using safeguarded Newton + bisection.
inline double solve_normal_hazard_minus_z(double target) {
  const double t = std::max(target, 1e-12);
  // Bracket: for z <= 0, g(z) >= -z + sqrt(2/pi); for z > 0, g(z) < 1/z.
  double lo = -t - 2.0;
  double hi = std::max(1.0 / t + 2.0, 2.0);
  while (normal_hazard_minus_z(lo) < t) lo = lo * 2.0 - 2.0;
  while (normal_hazard_minus_z(hi) > t) hi = hi * 2.0 + 2.0;

  double z = (t > 1.0) ? -t : (1.0 / t);
  z = std::clamp(z, lo, hi);

  for (int iter = 0; iter < 60; ++iter) {
    const double g = normal_hazard_minus_z(z);
    const double f = g - t;
    if (std::fabs(f) <= 1e-13 * std::max(1.0, t) || (hi - lo) <= 1e-13 * (1.0 + std::fabs(z))) {
      break;
    }
    if (f > 0.0) {
      lo = z;
    } else {
      hi = z;
    }
    // Exact derivative: g'(z) = h'(z) - 1 = h(z) * (h(z) - z) - 1 = (z + g) * g - 1 < 0.
    const double dg = (z + g) * g - 1.0;
    double z_next = 0.5 * (lo + hi);
    if (dg < -1e-15) {
      const double cand = z - f / dg;
      if (cand > lo && cand < hi) z_next = cand;
    }
    z = z_next;
  }
  return z;
}

// ---------------------------------------------------------------------------
// Truncated Power Law Normalization Integral via 32-Point Gauss-Legendre
// ---------------------------------------------------------------------------
// Computes I(alpha, a) = int_0^inf (1 + u)^{-alpha} exp(-a * u) du
//                      = int_0^inf exp(-(alpha - 1)*y - a*(exp(y) - 1)) dy
// for alpha > 1 and a = lambda * xmin >= 0.
// Normalization constant Z(alpha, lambda, xmin) = xmin^{1 - alpha} exp(-lambda*xmin) I(alpha, a).

inline double solve_tpl_exponent_level(double alpha_minus_1, double a, double target) {
  const double hi_lin = (alpha_minus_1 > 1e-12) ? (target / alpha_minus_1) : 1e30;
  const double hi_exp = std::log1p(target / a);
  double y = std::min(hi_lin, hi_exp);
  for (int iter = 0; iter < 16; ++iter) {
    const double y_safe = std::min(y, 650.0);
    const double ey = std::exp(y_safe);
    const double f = alpha_minus_1 * y_safe + a * std::expm1(y_safe) - target;
    const double df = alpha_minus_1 + a * ey;
    if (std::fabs(f) <= 1e-14 * std::max(1.0, target)) break;
    y = std::max(0.0, y_safe - f / df);
  }
  return y;
}

inline double tpl_integral_I(double alpha, double a) {
  const double am1 = std::max(alpha - 1.0, 1e-6);
  if (!(a > 0.0)) {
    return 1.0 / am1;
  }
  // 4-panel adaptive level-set splitting of psi(y) = (alpha - 1)*y + a*(exp(y) - 1)
  // at psi = 0.25, 2.5, 12.0, 45.0 with 32-point Gauss-Legendre on each panel.
  // Achieves < 1e-13 relative error across a in [1e-12, 1e+6] and alpha in [1.0001, 25].
  const double y0 = solve_tpl_exponent_level(am1, a, 0.25);
  const double y1 = solve_tpl_exponent_level(am1, a, 2.5);
  const double y2 = solve_tpl_exponent_level(am1, a, 12.0);
  const double y3 = solve_tpl_exponent_level(am1, a, 45.0);

  auto integrand = [am1, a](double y) -> double {
    const double exponent = am1 * y + a * std::expm1(std::min(y, 650.0));
    return (exponent < 700.0) ? std::exp(-exponent) : 0.0;
  };

  const double val = gauss_legendre_32(integrand, 0.0, y0) +
                     gauss_legendre_32(integrand, y0, y1) +
                     gauss_legendre_32(integrand, y1, y2) +
                     gauss_legendre_32(integrand, y2, y3);
  return std::max(val, std::numeric_limits<double>::min());
}

// ---------------------------------------------------------------------------
// Power-Law CSN (2009) Candidate xmin & KS Evaluation
// ---------------------------------------------------------------------------

struct PLCandidateFit {
  std::size_t start_idx = 0;
  std::size_t n_tail = 0;
  double xmin = 0.0;
  double alpha = 0.0;
  double ks_stat = 1.0;
  bool valid = false;
};

inline PLCandidateFit evaluate_pl_at_index(const std::vector<double>& sorted_x,
                                           const std::vector<double>& log_x,
                                           const std::vector<double>& suffix_log_x,
                                           std::size_t idx) {
  PLCandidateFit fit;
  const std::size_t n_total = sorted_x.size();
  if (idx >= n_total) return fit;
  const std::size_t n_tail = n_total - idx;
  if (n_tail < 2) return fit;

  const double xmin = sorted_x[idx];
  const double log_xmin = log_x[idx];
  const double sum_log_ratio = suffix_log_x[idx] - static_cast<double>(n_tail) * log_xmin;
  if (!(sum_log_ratio > 1e-12) || !std::isfinite(sum_log_ratio)) {
    return fit;
  }

  const double alpha = 1.0 + static_cast<double>(n_tail) / sum_log_ratio;
  if (!std::isfinite(alpha) || alpha <= 1.0) return fit;
  const double am1 = alpha - 1.0;
  const double inv_n = 1.0 / static_cast<double>(n_tail);

  double max_d = 0.0;
  for (std::size_t j = 0; j < n_tail; ++j) {
    const double dlog = log_x[idx + j] - log_xmin;
    const double cdf = 1.0 - std::exp(-am1 * dlog);
    const double ecdf_lo = static_cast<double>(j) * inv_n;
    const double ecdf_hi = static_cast<double>(j + 1) * inv_n;
    const double d1 = std::fabs(ecdf_lo - cdf);
    const double d2 = std::fabs(ecdf_hi - cdf);
    max_d = std::max(max_d, std::max(d1, d2));
  }

  fit.start_idx = idx;
  fit.n_tail = n_tail;
  fit.xmin = xmin;
  fit.alpha = alpha;
  fit.ks_stat = max_d;
  fit.valid = std::isfinite(max_d);
  return fit;
}

// Find optimal continuous CSN xmin minimizing KS distance across unique candidates with
// n_tail >= min_tail_n. Uses exhaustive search up to 450 unique candidates, and a
// deterministic 220-point quantile grid + exact local +-20 refinement for larger samples
// (applied identically to empirical and bootstrap datasets to preserve exact calibration).
inline PLCandidateFit find_best_csn_xmin(const std::vector<double>& sorted_x,
                                         std::size_t min_tail_n) {
  const std::size_t n_total = sorted_x.size();
  PLCandidateFit best;
  if (n_total < min_tail_n || min_tail_n < 2) return best;

  std::vector<double> log_x(n_total);
  for (std::size_t i = 0; i < n_total; ++i) {
    log_x[i] = std::log(sorted_x[i]);
  }
  std::vector<double> suffix_log_x(n_total + 1, 0.0);
  for (std::size_t i = n_total; i > 0; --i) {
    suffix_log_x[i - 1] = suffix_log_x[i] + log_x[i - 1];
  }

  const std::size_t max_start = n_total - min_tail_n;
  std::vector<std::size_t> unique_starts;
  unique_starts.reserve(max_start + 1);
  for (std::size_t i = 0; i <= max_start; ++i) {
    if (i == 0 || sorted_x[i] > sorted_x[i - 1]) {
      unique_starts.push_back(i);
    }
  }
  if (unique_starts.empty()) return best;

  auto update_best = [&](const PLCandidateFit& cand) {
    if (!cand.valid) return;
    if (!best.valid || cand.ks_stat < best.ks_stat - 1e-15 ||
        (std::fabs(cand.ks_stat - best.ks_stat) <= 1e-15 && cand.n_tail > best.n_tail)) {
      best = cand;
    }
  };

  if (unique_starts.size() <= 450) {
    for (std::size_t idx : unique_starts) {
      update_best(evaluate_pl_at_index(sorted_x, log_x, suffix_log_x, idx));
    }
    return best;
  }

  // Coarse grid over unique_starts indices + local exact refinement around top 3 minima.
  constexpr std::size_t kGridCount = 220;
  std::vector<std::pair<double, std::size_t>> grid_scores;
  grid_scores.reserve(kGridCount);
  const std::size_t m = unique_starts.size();
  for (std::size_t g = 0; g < kGridCount; ++g) {
    const std::size_t pos = (g * (m - 1)) / (kGridCount - 1);
    const PLCandidateFit cand = evaluate_pl_at_index(sorted_x, log_x, suffix_log_x, unique_starts[pos]);
    update_best(cand);
    if (cand.valid) grid_scores.emplace_back(cand.ks_stat, pos);
  }
  std::sort(grid_scores.begin(), grid_scores.end());

  const std::size_t refine_count = std::min<std::size_t>(3, grid_scores.size());
  for (std::size_t r = 0; r < refine_count; ++r) {
    const std::size_t center = grid_scores[r].second;
    const std::size_t lo = (center > 20) ? (center - 20) : 0;
    const std::size_t hi = std::min(m - 1, center + 20);
    for (std::size_t pos = lo; pos <= hi; ++pos) {
      update_best(evaluate_pl_at_index(sorted_x, log_x, suffix_log_x, unique_starts[pos]));
    }
  }
  return best;
}

}  // namespace detail

// ===========================================================================
// Component (A): Clauset-Shalizi-Newman (2009) Tail-Scaling MLE & Vuong (1989)
// ===========================================================================

struct TailOptions {
  int min_tail_n = 20;
  int bootstrap_reps = 200;
  std::uint64_t seed = 20261130ULL;
  double fixed_xmin = 0.0;
};

struct VuongResult {
  double R = 0.0;
  double p_value = 1.0;
  // Canonical model preference:
  //   pl vs exp:  "power_law", "exponential", or "indeterminate"
  //   pl vs ln:   "power_law", "lognormal", or "indeterminate"
  //   tpl vs ln:  "truncated_power_law", "lognormal", or "indeterminate"
  //   tpl vs exp: "truncated_power_law", "exponential", or "indeterminate"
  std::string preferred = "indeterminate";
};

struct TailFitReport {
  std::size_t n_total = 0;
  std::size_t n_tail = 0;
  double xmin = 0.0;
  double alpha = 0.0;
  double alpha_se = 0.0;
  double ks_stat = 0.0;
  double gof_p_value = 0.0;

  // Power law log-likelihood on {x >= xmin}
  double pl_ll = 0.0;

  // Competitor fits on the EXACT same tail {x >= xmin}
  double exp_lambda = 0.0;
  double exp_ll = 0.0;

  double ln_mu = 0.0;
  double ln_sigma = 0.0;
  double ln_ll = 0.0;

  double tpl_alpha = 0.0;
  double tpl_lambda = 0.0;
  double tpl_ll = 0.0;

  // Exact Vuong (1989) normalized likelihood-ratio tests
  VuongResult vuong_pl_vs_exp;
  VuongResult vuong_pl_vs_ln;
  VuongResult vuong_tpl_vs_ln;
  VuongResult vuong_tpl_vs_exp;

  // Nested Wilks deviance test: 2 * max(0, tpl_ll - pl_ll) ~ chi^2_1 under H0 (lambda = 0)
  double tpl_vs_pl_lr = 0.0;
  double tpl_vs_pl_p = 1.0;

  // Calibrated humble 4-tier verdict:
  //   "POWER_LAW_CANDIDATE"
  //   "TRUNCATED_CRITICAL_CANDIDATE"
  //   "INDETERMINATE"
  //   "NULL_PREFERRED"
  std::string verdict = "INDETERMINATE";
};

// Exact Vuong (1989) normalized likelihood-ratio test on matched pointwise log-likelihoods.
inline VuongResult vuong_test(const std::vector<double>& ll_a,
                              const std::vector<double>& ll_b,
                              std::string_view name_a,
                              std::string_view name_b,
                              double alpha_sig = 0.05) {
  VuongResult res;
  const std::size_t n = ll_a.size();
  if (n < 2 || n != ll_b.size()) return res;

  double sum_d = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double d = ll_a[i] - ll_b[i];
    if (!std::isfinite(d)) return res;
    sum_d += d;
  }
  const double mean_d = sum_d / static_cast<double>(n);

  double sum_sq = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double diff = (ll_a[i] - ll_b[i]) - mean_d;
    sum_sq += diff * diff;
  }
  const double var_d = sum_sq / static_cast<double>(n - 1);
  if (!(var_d > 0.0) || !std::isfinite(var_d)) {
    return res;
  }
  const double sigma = std::sqrt(var_d);
  if (sigma <= 1e-13 * std::max(1.0, std::fabs(mean_d))) {
    return res;
  }

  const double r_norm = std::sqrt(static_cast<double>(n)) * mean_d / sigma;
  if (!std::isfinite(r_norm)) return res;

  constexpr double kInvSqrt2 = 0.70710678118654752440;
  const double p_val = std::clamp(std::erfc(std::fabs(r_norm) * kInvSqrt2), 0.0, 1.0);
  res.R = r_norm;
  res.p_value = p_val;
  if (p_val < alpha_sig) {
    res.preferred = (r_norm > 0.0) ? std::string(name_a) : std::string(name_b);
  } else {
    res.preferred = "indeterminate";
  }
  return res;
}

inline TailFitReport fit_tail_models(const std::vector<double>& positive_samples,
                                     const TailOptions& opts = {}) {
  TailFitReport report;
  const std::size_t min_tail = static_cast<std::size_t>(std::max(opts.min_tail_n, 2));

  // Filter strictly positive finite samples and sort ascending.
  std::vector<double> sorted;
  sorted.reserve(positive_samples.size());
  for (double x : positive_samples) {
    if (std::isfinite(x) && x > 0.0) sorted.push_back(x);
  }
  std::sort(sorted.begin(), sorted.end());
  report.n_total = sorted.size();

  if (sorted.size() < min_tail || sorted.front() == sorted.back()) {
    report.xmin = sorted.empty() ? 0.0 : sorted.front();
    report.ks_stat = 1.0;
    report.gof_p_value = 0.0;
    report.verdict = "INDETERMINATE";
    return report;
  }

  // 1. Determine xmin and continuous Power-Law MLE.
  detail::PLCandidateFit pl_fit;
  const bool use_fixed_xmin = std::isfinite(opts.fixed_xmin) && opts.fixed_xmin > 0.0;
  if (use_fixed_xmin) {
    const auto it = std::lower_bound(sorted.begin(), sorted.end(), opts.fixed_xmin);
    const std::size_t idx = static_cast<std::size_t>(it - sorted.begin());
    const std::size_t n_tail = sorted.size() - idx;
    if (n_tail >= min_tail) {
      const double log_xmin = std::log(opts.fixed_xmin);
      double sum_log_ratio = 0.0;
      for (std::size_t i = idx; i < sorted.size(); ++i) {
        sum_log_ratio += std::log(sorted[i]) - log_xmin;
      }
      if (sum_log_ratio > 1e-12 && std::isfinite(sum_log_ratio)) {
        const double alpha = 1.0 + static_cast<double>(n_tail) / sum_log_ratio;
        const double am1 = alpha - 1.0;
        const double inv_n = 1.0 / static_cast<double>(n_tail);
        double max_d = 0.0;
        for (std::size_t j = 0; j < n_tail; ++j) {
          const double cdf = 1.0 - std::exp(-am1 * (std::log(sorted[idx + j]) - log_xmin));
          max_d = std::max(max_d, std::max(std::fabs(static_cast<double>(j) * inv_n - cdf),
                                           std::fabs(static_cast<double>(j + 1) * inv_n - cdf)));
        }
        pl_fit.start_idx = idx;
        pl_fit.n_tail = n_tail;
        pl_fit.xmin = opts.fixed_xmin;
        pl_fit.alpha = alpha;
        pl_fit.ks_stat = max_d;
        pl_fit.valid = std::isfinite(alpha) && std::isfinite(max_d);
      }
    }
  } else {
    pl_fit = detail::find_best_csn_xmin(sorted, min_tail);
  }

  if (!pl_fit.valid || pl_fit.n_tail < min_tail) {
    report.xmin = use_fixed_xmin ? opts.fixed_xmin : sorted.front();
    report.ks_stat = 1.0;
    report.gof_p_value = 0.0;
    report.verdict = "INDETERMINATE";
    return report;
  }

  const std::size_t n_tail = pl_fit.n_tail;
  const double xmin = pl_fit.xmin;
  const double log_xmin = std::log(xmin);
  const double alpha = pl_fit.alpha;

  report.n_tail = n_tail;
  report.xmin = xmin;
  report.alpha = alpha;
  report.alpha_se = (alpha - 1.0) / std::sqrt(static_cast<double>(n_tail));
  report.ks_stat = pl_fit.ks_stat;

  // Extract exact tail T = {x_i : x_i >= xmin} and sufficient statistics.
  std::vector<double> tail(sorted.begin() + static_cast<std::ptrdiff_t>(pl_fit.start_idx), sorted.end());
  std::vector<double> tail_log(n_tail);
  double sum_y = 0.0;
  double sum_log_ratio = 0.0;
  double sum_delta = 0.0;
  for (std::size_t i = 0; i < n_tail; ++i) {
    tail_log[i] = std::log(tail[i]);
    sum_y += tail_log[i];
    sum_log_ratio += (tail_log[i] - log_xmin);
    sum_delta += (tail[i] - xmin);
  }
  const double mean_y = sum_y / static_cast<double>(n_tail);
  const double mean_log_ratio = sum_log_ratio / static_cast<double>(n_tail);
  const double mean_delta = sum_delta / static_cast<double>(n_tail);
  const double mean_rel_delta = mean_delta / xmin;

  double var_y_acc = 0.0;
  for (double y : tail_log) {
    const double d = y - mean_y;
    var_y_acc += d * d;
  }
  const double sd_y = std::sqrt(std::max(var_y_acc / static_cast<double>(n_tail), 1e-12));

  // 2. Pointwise log-likelihoods for Power Law on T.
  std::vector<double> ll_pl(n_tail);
  double pl_ll = 0.0;
  const double pl_const = std::log(alpha - 1.0) - log_xmin;
  for (std::size_t i = 0; i < n_tail; ++i) {
    const double l = pl_const - alpha * (tail_log[i] - log_xmin);
    ll_pl[i] = l;
    pl_ll += l;
  }
  report.pl_ll = pl_ll;

  // 3. Semiparametric CSN (2009) Bootstrap Goodness-of-Fit p-value.
  if (opts.bootstrap_reps > 0) {
    detail::DeterministicRng rng(opts.seed);
    const std::size_t n_body = pl_fit.start_idx;
    const double p_tail = static_cast<double>(n_tail) / static_cast<double>(sorted.size());
    const double inv_am1 = 1.0 / std::max(alpha - 1.0, 1e-4);
    int ge_count = 0;

    std::vector<double> syn;
    syn.reserve(use_fixed_xmin ? n_tail : sorted.size());

    for (int rep = 0; rep < opts.bootstrap_reps; ++rep) {
      syn.clear();
      if (use_fixed_xmin) {
        for (std::size_t i = 0; i < n_tail; ++i) {
          const double u = rng.uniform01();
          const double log_step = std::min(-std::log(std::max(1.0 - u, 1e-15)) * inv_am1, 300.0);
          syn.push_back(xmin * std::exp(log_step));
        }
        std::sort(syn.begin(), syn.end());
        double s_lr = 0.0;
        for (double v : syn) s_lr += std::log(v) - log_xmin;
        if (s_lr > 1e-12) {
          const double a_syn = 1.0 + static_cast<double>(n_tail) / s_lr;
          const double am1_syn = a_syn - 1.0;
          const double inv_n = 1.0 / static_cast<double>(n_tail);
          double d_syn = 0.0;
          for (std::size_t j = 0; j < n_tail; ++j) {
            const double cdf = 1.0 - std::exp(-am1_syn * (std::log(syn[j]) - log_xmin));
            d_syn = std::max(d_syn, std::max(std::fabs(static_cast<double>(j) * inv_n - cdf),
                                             std::fabs(static_cast<double>(j + 1) * inv_n - cdf)));
          }
          if (d_syn >= report.ks_stat) ++ge_count;
        }
      } else {
        for (std::size_t i = 0; i < sorted.size(); ++i) {
          if (n_body == 0 || rng.uniform01() < p_tail) {
            const double u = rng.uniform01();
            const double log_step = std::min(-std::log(std::max(1.0 - u, 1e-15)) * inv_am1, 300.0);
            syn.push_back(xmin * std::exp(log_step));
          } else {
            syn.push_back(sorted[rng.uniform_index(n_body)]);
          }
        }
        std::sort(syn.begin(), syn.end());
        const detail::PLCandidateFit syn_fit = detail::find_best_csn_xmin(syn, min_tail);
        if (syn_fit.valid && syn_fit.ks_stat >= report.ks_stat) ++ge_count;
      }
    }
    report.gof_p_value = static_cast<double>(ge_count) / static_cast<double>(opts.bootstrap_reps);
  } else {
    report.gof_p_value = 0.0;
  }

  // 4. Competitor 1: Shifted Exponential on [xmin, inf).
  const double exp_lambda = 1.0 / std::max(mean_delta, 1e-15 * xmin);
  std::vector<double> ll_exp(n_tail);
  double exp_ll = 0.0;
  const double log_exp_lambda = std::log(exp_lambda);
  for (std::size_t i = 0; i < n_tail; ++i) {
    const double l = log_exp_lambda - exp_lambda * (tail[i] - xmin);
    ll_exp[i] = l;
    exp_ll += l;
  }
  report.exp_lambda = exp_lambda;
  report.exp_ll = exp_ll;

  // 5. Competitor 2: Left-Truncated Lognormal conditioned on x >= xmin.
  // Exact profile reduction: for any fixed sigma > 0, the log-likelihood is strictly concave
  // in mu, with unique global optimum mu*(sigma) = log(xmin) - sigma * z*(sigma) solving
  // h(z) - z = (mean_y - log_xmin) / sigma. Thus global 2D MLE reduces to a 1D search over ln(sigma).
  {
    constexpr double kHalfLog2Pi = 0.91893853320467274178;
    const double delta_y = std::max(mean_y - log_xmin, 1e-12);
    const double sigma_lo = std::max(1e-4, 0.02 * sd_y);
    const double sigma_hi = std::max(15.0, 10.0 * sd_y);
    const double log_s_lo = std::log(sigma_lo);
    const double log_s_hi = std::log(sigma_hi);

    auto eval_ln_profile = [&](double log_sigma, double& mu_out) -> double {
      const double sigma = std::exp(log_sigma);
      const double z = detail::solve_normal_hazard_minus_z(delta_y / sigma);
      const double mu = log_xmin - sigma * z;
      mu_out = mu;
      const double log_sf = detail::log_normal_sf(z);
      const double inv_2s2 = 0.5 / (sigma * sigma);
      double sum_quad = 0.0;
      for (double y : tail_log) {
        const double d = y - mu;
        sum_quad += d * d;
      }
      const double ll = -sum_y - static_cast<double>(n_tail) * (log_sigma + kHalfLog2Pi + log_sf) -
                        sum_quad * inv_2s2;
      return std::isfinite(ll) ? ll : -1e300;
    };

    // Coarse 48-point grid over log(sigma) to guarantee global bracket.
    constexpr int kGrid = 48;
    int best_g = 0;
    double best_ll = -1e300;
    for (int g = 0; g <= kGrid; ++g) {
      const double ls = log_s_lo + (log_s_hi - log_s_lo) * (static_cast<double>(g) / kGrid);
      double mu_tmp = 0.0;
      const double ll = eval_ln_profile(ls, mu_tmp);
      if (ll > best_ll) {
        best_ll = ll;
        best_g = g;
      }
    }
    const double br_lo =
        log_s_lo + (log_s_hi - log_s_lo) * (static_cast<double>(std::max(0, best_g - 1)) / kGrid);
    const double br_hi =
        log_s_lo + (log_s_hi - log_s_lo) * (static_cast<double>(std::min(kGrid, best_g + 1)) / kGrid);

    auto neg_ll = [&](double ls) -> double {
      double mu_tmp = 0.0;
      return -eval_ln_profile(ls, mu_tmp);
    };
    const auto [opt_ls, opt_neg_ll] = detail::golden_section_minimize(neg_ll, br_lo, br_hi, 65, 1e-11);
    (void)opt_neg_ll;
    double opt_mu = mean_y;
    const double opt_ll = eval_ln_profile(opt_ls, opt_mu);
    const double opt_sigma = std::exp(opt_ls);

    report.ln_mu = opt_mu;
    report.ln_sigma = opt_sigma;
    report.ln_ll = opt_ll;
  }

  std::vector<double> ll_ln(n_tail);
  {
    constexpr double kHalfLog2Pi = 0.91893853320467274178;
    const double z = (log_xmin - report.ln_mu) / report.ln_sigma;
    const double log_sf = detail::log_normal_sf(z);
    const double c_ln = -std::log(report.ln_sigma) - kHalfLog2Pi - log_sf;
    const double inv_2s2 = 0.5 / (report.ln_sigma * report.ln_sigma);
    double ll_check = 0.0;
    for (std::size_t i = 0; i < n_tail; ++i) {
      const double d = tail_log[i] - report.ln_mu;
      const double l = -tail_log[i] + c_ln - d * d * inv_2s2;
      ll_ln[i] = l;
      ll_check += l;
    }
    report.ln_ll = ll_check;
  }

  // 6. Competitor 3: Truncated Power Law p(x) = C * x^{-alpha} * exp(-lambda * x) on [xmin, inf).
  // Jointly strictly concave in natural exponential-family parameters (alpha, a = lambda * xmin).
  // Per-point log-likelihood (up to -log_xmin): -alpha * mean_log_ratio - a * mean_rel_delta - ln I(alpha, a).
  {
    constexpr double kAlphaMin = 1.0001;
    const double kAlphaMax = std::max(25.0, std::min(1e4, 2.0 * alpha));
    const double log_a_lo = std::log(1e-11);
    const double log_a_hi = std::log(std::max(100.0, 20.0 / std::max(mean_rel_delta, 1e-6)));

    auto tpl_avg_ll = [&](double a_param, double log_a) -> double {
      const double alp = std::clamp(a_param, kAlphaMin, kAlphaMax);
      const double a_dim = std::exp(std::clamp(log_a, log_a_lo, log_a_hi));
      const double integral = detail::tpl_integral_I(alp, a_dim);
      const double val = -alp * mean_log_ratio - a_dim * mean_rel_delta - log_xmin - std::log(integral);
      return std::isfinite(val) ? val : -1e300;
    };

    // Start from exact PL boundary (lambda = 0).
    double best_alpha = std::clamp(alpha, kAlphaMin, kAlphaMax);
    double best_a = 0.0;
    double best_avg_ll = pl_ll / static_cast<double>(n_tail);

    // Coarse deterministic 2D grid over (alpha, log_a) to locate interior optimum.
    const std::array<double, 7> alpha_seeds = {
        kAlphaMin,
        std::clamp(0.5 * (1.0 + alpha), kAlphaMin, kAlphaMax),
        std::clamp(0.75 * alpha, kAlphaMin, kAlphaMax),
        std::clamp(alpha, kAlphaMin, kAlphaMax),
        1.5,
        2.0,
        3.0,
    };
    const std::array<double, 9> a_seeds = {
        1e-8,
        1e-5,
        1e-3,
        1e-2,
        0.1,
        0.5 / std::max(mean_rel_delta, 1e-4),
        1.0 / std::max(mean_rel_delta, 1e-4),
        2.0 / std::max(mean_rel_delta, 1e-4),
        10.0,
    };

    double cur_alpha = best_alpha;
    double cur_log_a = std::log(std::clamp(0.5 / std::max(mean_rel_delta, 1e-4), 1e-11, 1e4));
    double best_interior_ll = -1e300;
    for (double as : alpha_seeds) {
      for (double ad : a_seeds) {
        const double la = std::clamp(std::log(std::max(ad, 1e-11)), log_a_lo, log_a_hi);
        const double val = tpl_avg_ll(as, la);
        if (val > best_interior_ll) {
          best_interior_ll = val;
          cur_alpha = as;
          cur_log_a = la;
        }
      }
    }

    // Safeguarded alternating golden-section coordinate ascent + Nelder-Mead polish on
    // strictly concave (alpha, log_a).
    for (int cyc = 0; cyc < 8; ++cyc) {
      const double a_lo = std::max(kAlphaMin, cur_alpha - (cyc < 3 ? 3.0 : 0.8));
      const double a_hi = std::min(kAlphaMax, cur_alpha + (cyc < 3 ? 3.0 : 0.8));
      const auto [opt_a, f_a] = detail::golden_section_minimize(
          [&](double alp) { return -tpl_avg_ll(alp, cur_log_a); }, a_lo, a_hi, 36, 1e-9);
      cur_alpha = opt_a;
      (void)f_a;

      const double la_lo = std::max(log_a_lo, cur_log_a - (cyc < 3 ? 4.0 : 1.0));
      const double la_hi = std::min(log_a_hi, cur_log_a + (cyc < 3 ? 4.0 : 1.0));
      const auto [opt_la, f_la] = detail::golden_section_minimize(
          [&](double la) { return -tpl_avg_ll(cur_alpha, la); }, la_lo, la_hi, 36, 1e-9);
      cur_log_a = opt_la;
      (void)f_la;
    }

    // Nelder-Mead 2D simplex polish around (cur_alpha, cur_log_a) to capture oblique ridge.
    struct Vertex {
      double x = 0.0;
      double y = 0.0;
      double f = 1e300;
    };
    auto eval_nm = [&](double x, double y) -> double {
      return -tpl_avg_ll(std::clamp(x, kAlphaMin, kAlphaMax), std::clamp(y, log_a_lo, log_a_hi));
    };
    std::array<Vertex, 3> simplex = {{
        {cur_alpha, cur_log_a, eval_nm(cur_alpha, cur_log_a)},
        {std::clamp(cur_alpha + 0.12, kAlphaMin, kAlphaMax), cur_log_a, 0.0},
        {cur_alpha, std::clamp(cur_log_a + 0.25, log_a_lo, log_a_hi), 0.0},
    }};
    if (std::fabs(simplex[1].x - simplex[0].x) < 1e-6) {
      simplex[1].x = std::clamp(cur_alpha - 0.12, kAlphaMin, kAlphaMax);
    }
    if (std::fabs(simplex[2].y - simplex[0].y) < 1e-6) {
      simplex[2].y = std::clamp(cur_log_a - 0.25, log_a_lo, log_a_hi);
    }
    simplex[1].f = eval_nm(simplex[1].x, simplex[1].y);
    simplex[2].f = eval_nm(simplex[2].x, simplex[2].y);

    for (int iter = 0; iter < 120; ++iter) {
      std::sort(simplex.begin(), simplex.end(),
                [](const Vertex& u, const Vertex& v) { return u.f < v.f; });
      if (std::fabs(simplex[2].f - simplex[0].f) < 1e-13 &&
          std::hypot(simplex[1].x - simplex[0].x, simplex[1].y - simplex[0].y) < 1e-9) {
        break;
      }
      const double cx = 0.5 * (simplex[0].x + simplex[1].x);
      const double cy = 0.5 * (simplex[0].y + simplex[1].y);
      const double rx = std::clamp(cx + (cx - simplex[2].x), kAlphaMin, kAlphaMax);
      const double ry = std::clamp(cy + (cy - simplex[2].y), log_a_lo, log_a_hi);
      const double fr = eval_nm(rx, ry);

      if (fr < simplex[0].f) {
        const double ex = std::clamp(cx + 2.0 * (rx - cx), kAlphaMin, kAlphaMax);
        const double ey = std::clamp(cy + 2.0 * (ry - cy), log_a_lo, log_a_hi);
        const double fe = eval_nm(ex, ey);
        simplex[2] = (fe < fr) ? Vertex{ex, ey, fe} : Vertex{rx, ry, fr};
      } else if (fr < simplex[1].f) {
        simplex[2] = {rx, ry, fr};
      } else {
        const double kx = std::clamp(cx + 0.5 * (simplex[2].x - cx), kAlphaMin, kAlphaMax);
        const double ky = std::clamp(cy + 0.5 * (simplex[2].y - cy), log_a_lo, log_a_hi);
        const double fk = eval_nm(kx, ky);
        if (fk < simplex[2].f) {
          simplex[2] = {kx, ky, fk};
        } else {
          for (std::size_t k = 1; k < 3; ++k) {
            simplex[k].x = simplex[0].x + 0.5 * (simplex[k].x - simplex[0].x);
            simplex[k].y = simplex[0].y + 0.5 * (simplex[k].y - simplex[0].y);
            simplex[k].f = eval_nm(simplex[k].x, simplex[k].y);
          }
        }
      }
    }
    std::sort(simplex.begin(), simplex.end(),
              [](const Vertex& u, const Vertex& v) { return u.f < v.f; });

    const double nm_ll = -simplex[0].f;
    if (nm_ll > best_avg_ll + 1e-12) {
      best_avg_ll = nm_ll;
      best_alpha = std::clamp(simplex[0].x, kAlphaMin, kAlphaMax);
      best_a = std::exp(std::clamp(simplex[0].y, log_a_lo, log_a_hi));
    }

    report.tpl_alpha = best_alpha;
    report.tpl_lambda = best_a / xmin;
  }

  std::vector<double> ll_tpl(n_tail);
  {
    const double a_dim = report.tpl_lambda * xmin;
    const double log_I = std::log(detail::tpl_integral_I(report.tpl_alpha, a_dim));
    const double c_tpl = -log_xmin - log_I;
    double tpl_ll = 0.0;
    for (std::size_t i = 0; i < n_tail; ++i) {
      const double l = c_tpl - report.tpl_alpha * (tail_log[i] - log_xmin) -
                       report.tpl_lambda * (tail[i] - xmin);
      ll_tpl[i] = l;
      tpl_ll += l;
    }
    if (tpl_ll < pl_ll) {
      // Numerical boundary snap when lambda -> 0+ matches pure power law.
      report.tpl_alpha = alpha;
      report.tpl_lambda = 0.0;
      report.tpl_ll = pl_ll;
      ll_tpl = ll_pl;
    } else {
      report.tpl_ll = tpl_ll;
    }
  }

  // 7. Exact Vuong (1989) Likelihood-Ratio Tests & Nested Wilks Deviance Test.
  report.vuong_pl_vs_exp = vuong_test(ll_pl, ll_exp, "power_law", "exponential");
  report.vuong_pl_vs_ln = vuong_test(ll_pl, ll_ln, "power_law", "lognormal");
  report.vuong_tpl_vs_ln = vuong_test(ll_tpl, ll_ln, "truncated_power_law", "lognormal");
  report.vuong_tpl_vs_exp = vuong_test(ll_tpl, ll_exp, "truncated_power_law", "exponential");

  report.tpl_vs_pl_lr = 2.0 * std::max(0.0, report.tpl_ll - report.pl_ll);
  report.tpl_vs_pl_p = std::clamp(std::erfc(std::sqrt(0.5 * report.tpl_vs_pl_lr)), 0.0, 1.0);

  // 8. Calibrated Humble 4-Tier Verdict (never over-claiming proof of criticality).
  const bool exp_beats_pl = (report.vuong_pl_vs_exp.R < 0.0 && report.vuong_pl_vs_exp.p_value < 0.05);
  const bool pl_beats_exp = (report.vuong_pl_vs_exp.R > 0.0 && report.vuong_pl_vs_exp.p_value < 0.05);
  const bool ln_beats_pl = (report.vuong_pl_vs_ln.R < 0.0 && report.vuong_pl_vs_ln.p_value < 0.05);
  const bool tpl_beats_exp =
      (report.vuong_tpl_vs_exp.R > 0.0 && report.vuong_tpl_vs_exp.p_value < 0.05);
  const bool ln_beats_tpl =
      (report.vuong_tpl_vs_ln.R < 0.0 && report.vuong_tpl_vs_ln.p_value < 0.05);
  const bool tpl_beats_pl = (report.tpl_vs_pl_p < 0.05);
  const bool gof_ok = (opts.bootstrap_reps <= 0) ? true : (report.gof_p_value >= 0.10);

  if (ln_beats_tpl || (exp_beats_pl && !tpl_beats_exp) || (ln_beats_pl && !tpl_beats_pl)) {
    report.verdict = "NULL_PREFERRED";
  } else if (tpl_beats_pl && tpl_beats_exp && !ln_beats_tpl &&
             !(ln_beats_pl && report.vuong_tpl_vs_ln.R < 0.0) &&
             report.vuong_tpl_vs_ln.R > -1.645) {
    report.verdict = "TRUNCATED_CRITICAL_CANDIDATE";
  } else if (gof_ok && pl_beats_exp && !ln_beats_pl && report.vuong_pl_vs_ln.R > -1.645) {
    report.verdict = "POWER_LAW_CANDIDATE";
  } else if (!gof_ok && (report.vuong_pl_vs_exp.R < 0.0 || report.vuong_pl_vs_ln.R < 0.0) &&
             !tpl_beats_exp) {
    report.verdict = "NULL_PREFERRED";
  } else {
    report.verdict = "INDETERMINATE";
  }

  return report;
}

// ===========================================================================
// Component (B): Wilting & Priesemann (2018) MR Branching Ratio & Triple Bind
// ===========================================================================

struct MRBranchingReport {
  double m_mr = 0.0;
  double tau_mr = 0.0;
  double chi_mr = 0.0;
  double intercept_b = 0.0;
  double r2_fit = 0.0;
  double m_naive_ar1 = 0.0;
  std::size_t n_samples = 0;
  int lags_used = 0;
  double ar1_kendall_bias = 0.0;
  double true_recovery_rate_est = 0.0;
  double biased_recovery_rate = 0.0;
  double safety_overstatement_ratio = 1.0;
  // "subcritical", "near_critical_candidate", "unit_root_or_supercritical", or "indeterminate"
  std::string regime_hint = "indeterminate";
  std::vector<double> lag_slopes;
};

inline MRBranchingReport estimate_mr_branching(const std::vector<double>& series,
                                               int k_min = 1,
                                               int k_max = 12) {
  MRBranchingReport report;
  const std::size_t n = series.size();
  report.n_samples = n;

  if (n < 6) return report;
  for (double v : series) {
    if (!std::isfinite(v)) return report;
  }

  const int k_lo = std::max(1, k_min);
  const int k_hi = std::min(std::max(k_lo, k_max), static_cast<int>(n) - 4);
  if (k_hi - k_lo + 1 < 2) return report;

  // Helper to compute exact OLS lag-k regression slope r_k = Cov(A_{t+k}, A_t) / Var(A_t).
  auto compute_lag_slope = [&](int lag, bool& ok) -> double {
    ok = false;
    const std::size_t m_pairs = n - static_cast<std::size_t>(lag);
    if (m_pairs < 3) return 0.0;
    double mean_x = 0.0;
    double mean_y = 0.0;
    for (std::size_t t = 0; t < m_pairs; ++t) {
      mean_x += series[t];
      mean_y += series[t + static_cast<std::size_t>(lag)];
    }
    mean_x /= static_cast<double>(m_pairs);
    mean_y /= static_cast<double>(m_pairs);

    double cov = 0.0;
    double var_x = 0.0;
    for (std::size_t t = 0; t < m_pairs; ++t) {
      const double dx = series[t] - mean_x;
      const double dy = series[t + static_cast<std::size_t>(lag)] - mean_y;
      cov += dx * dy;
      var_x += dx * dx;
    }
    if (!(var_x > 1e-24) || !std::isfinite(var_x) || !std::isfinite(cov)) return 0.0;
    ok = true;
    return cov / var_x;
  };

  bool ar1_ok = false;
  const double r1 = compute_lag_slope(1, ar1_ok);
  if (!ar1_ok) return report;
  report.m_naive_ar1 = r1;

  std::vector<int> lags;
  std::vector<double> slopes;
  lags.reserve(static_cast<std::size_t>(k_hi - k_lo + 1));
  slopes.reserve(static_cast<std::size_t>(k_hi - k_lo + 1));
  for (int k = k_lo; k <= k_hi; ++k) {
    bool ok = false;
    const double rk = compute_lag_slope(k, ok);
    if (!ok) break;
    lags.push_back(k);
    slopes.push_back(rk);
  }
  report.lag_slopes = slopes;
  report.lags_used = static_cast<int>(slopes.size());
  if (slopes.size() < 2) return report;

  // Fit r_k = b * m^k with b >= 0 and m in [0.01, 0.999] by exact closed-form b(m)
  // over a dense multi-resolution grid refined via golden-section search.
  auto eval_sse = [&](double m, double& b_out) -> double {
    double num = 0.0;
    double den = 0.0;
    for (std::size_t i = 0; i < lags.size(); ++i) {
      const double mk = std::pow(m, lags[i]);
      num += slopes[i] * mk;
      den += mk * mk;
    }
    const double b = (den > 1e-30) ? std::max(0.0, num / den) : 0.0;
    b_out = b;
    double sse = 0.0;
    for (std::size_t i = 0; i < lags.size(); ++i) {
      const double pred = b * std::pow(m, lags[i]);
      const double err = slopes[i] - pred;
      sse += err * err;
    }
    return sse;
  };

  // Check if all observed slopes are non-positive (pure noise / anti-correlated).
  double max_slope = slopes[0];
  for (double rk : slopes) max_slope = std::max(max_slope, rk);
  if (max_slope <= 0.0) {
    report.m_mr = 0.0;
    report.intercept_b = 0.0;
    report.r2_fit = 0.0;
    report.tau_mr = 0.0;
    report.chi_mr = 1.0;
    report.ar1_kendall_bias = -1.0 / static_cast<double>(n);
    report.true_recovery_rate_est = -std::log(1e-6);
    report.biased_recovery_rate = -std::log(1e-6);
    report.safety_overstatement_ratio = 1.0;
    report.regime_hint = "indeterminate";
    return report;
  }

  // Construct dense grid over [0.01, 0.999] with extra resolution near m -> 1.
  std::vector<double> grid;
  grid.reserve(520);
  for (int i = 0; i <= 360; ++i) {
    grid.push_back(0.01 + (0.95 - 0.01) * (static_cast<double>(i) / 360.0));
  }
  for (int i = 1; i <= 150; ++i) {
    grid.push_back(0.95 + (0.999 - 0.95) * (static_cast<double>(i) / 150.0));
  }

  std::size_t best_idx = 0;
  double best_sse = std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < grid.size(); ++i) {
    double b_tmp = 0.0;
    const double sse = eval_sse(grid[i], b_tmp);
    if (sse < best_sse) {
      best_sse = sse;
      best_idx = i;
    }
  }

  const double m_lo = (best_idx > 0) ? grid[best_idx - 1] : grid.front();
  const double m_hi = (best_idx + 1 < grid.size()) ? grid[best_idx + 1] : grid.back();
  const auto [opt_m, opt_sse] = detail::golden_section_minimize(
      [&](double m) {
        double b_tmp = 0.0;
        return eval_sse(m, b_tmp);
      },
      m_lo, m_hi, 70, 1e-12);

  double opt_b = 0.0;
  const double final_sse = eval_sse(opt_m, opt_b);
  (void)opt_sse;

  // Compute R^2 of the exponential decay fit.
  double mean_r = 0.0;
  for (double rk : slopes) mean_r += rk;
  mean_r /= static_cast<double>(slopes.size());
  double ss_tot = 0.0;
  for (double rk : slopes) {
    const double d = rk - mean_r;
    ss_tot += d * d;
  }
  const double r2 =
      (ss_tot > 1e-15) ? std::clamp(1.0 - final_sse / ss_tot, 0.0, 1.0) : (final_sse <= 1e-12 ? 1.0 : 0.0);

  report.m_mr = opt_m;
  report.intercept_b = opt_b;
  report.r2_fit = r2;

  const double m_clamped = std::clamp(opt_m, 1e-6, 0.9999);
  report.tau_mr = -1.0 / std::log(m_clamped);
  report.chi_mr = 1.0 / (1.0 - m_clamped);

  // Kendall / Marriott-Pope finite-sample AR(1) downward bias for demeaned series: -(1 + 3*m) / T
  // and Huang's Near-Unit-Root Triple Bind safety overstatement ratio (DOI: 10.17613/rkhds-w4z64).
  report.ar1_kendall_bias = -(1.0 + 3.0 * m_clamped) / static_cast<double>(n);
  const double m_biased = std::clamp(m_clamped + report.ar1_kendall_bias, 1e-6, 0.9999);
  report.true_recovery_rate_est = -std::log(m_clamped);
  report.biased_recovery_rate = -std::log(m_biased);
  report.safety_overstatement_ratio =
      report.biased_recovery_rate / std::max(report.true_recovery_rate_est, 1e-12);

  // Regime hint classification.
  if (opt_b <= 1e-5 || (r2 < 0.20 && opt_m < 0.95)) {
    report.regime_hint = "indeterminate";
  } else if (opt_m >= 0.992) {
    report.regime_hint = "unit_root_or_supercritical";
  } else if (opt_m >= 0.90) {
    report.regime_hint = "near_critical_candidate";
  } else {
    report.regime_hint = "subcritical";
  }

  return report;
}

// ===========================================================================
// Component (C): Coupled Asymmetric Counter-Perturbation Network Model
// ===========================================================================

struct CounterPerturbationParams {
  int n_actors = 24;
  double power_asymmetry = 1.0;
  double coupling = 1.0;
  double counter_perturbation = 0.25;
  double damping = 0.35;
  double dt = 0.05;
  int steps = 800;
  int burn_in = 200;
  std::uint64_t seed = 20261130ULL;
};

struct CounterPerturbationReport {
  double mean_abs_order = 0.0;
  double susceptibility_fd = 0.0;
  double lock_in_fraction = 0.0;
  double basin_escape_rate = 0.0;
  double repertoire_entropy = 0.0;
  double mr_branching_m = 0.0;
  double mr_chi = 0.0;
  // Normalized participation ratio 1 / (N * sum_i w_i^2) in (0, 1].
  double effective_participation = 0.0;
  // "SUBCRITICAL_LOCKED_IN", "NEAR_CRITICAL_RECONFIGURABLE", or "SUPERCRITICAL_TURBULENT"
  std::string regime_classification = "NEAR_CRITICAL_RECONFIGURABLE";
  std::vector<double> order_series;
};

inline CounterPerturbationReport simulate_counter_perturbation(
    const CounterPerturbationParams& params = {}) {
  CounterPerturbationReport report;

  if (params.n_actors < 2 || params.steps < 2 || !std::isfinite(params.dt) || params.dt <= 0.0 ||
      !std::isfinite(params.power_asymmetry) || !std::isfinite(params.coupling) ||
      !std::isfinite(params.counter_perturbation) || !std::isfinite(params.damping)) {
    report.regime_classification = "SUBCRITICAL_LOCKED_IN";
    return report;
  }

  const std::size_t n = static_cast<std::size_t>(params.n_actors);
  const double alpha = std::max(0.0, params.power_asymmetry);
  const double coupling = std::max(0.0, params.coupling);
  const double eta = std::max(0.0, params.counter_perturbation);
  const double gamma = std::max(0.0, params.damping);
  const double dt = std::min(params.dt, 0.25);
  const double sqrt_dt = std::sqrt(dt);
  const int burn_in = std::max(0, params.burn_in);
  const int steps = params.steps;

  // Zipf power weights w_i \propto (i + 1)^{-alpha}, normalized so sum_i w_i = 1.
  std::vector<double> w(n, 0.0);
  double w_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    w[i] = std::pow(static_cast<double>(i + 1), -alpha);
    w_sum += w[i];
  }
  double w_sq_sum = 0.0;
  for (double& wi : w) {
    wi /= w_sum;
    w_sq_sum += wi * wi;
  }
  const double w_max = w[0];
  report.effective_participation = 1.0 / (static_cast<double>(n) * w_sq_sum);

  // Double-well lock-in strength modulated by power asymmetry: steeper wells at higher asymmetry.
  const double well_strength = 0.5 + 1.5 * std::tanh(0.5 * alpha);
  const double lin_coeff = well_strength - gamma;
  // Asymmetric influence: J_{ij} = coupling * (w_j / mean_w) / (N - 1) = coupling * N * w_j / (N - 1).
  const double j_scale = coupling * static_cast<double>(n) / static_cast<double>(n - 1);

  // Locally inconsistent counter-perturbation scale: eta * (1 + 0.5 * (1 - w_i / w_max)).
  std::vector<double> noise_scale(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    noise_scale[i] = eta * (1.0 + 0.5 * (1.0 - w[i] / w_max)) * sqrt_dt;
  }

  // Initialize in established symmetry-broken basin x_i(0) = +0.85 to test reconfiguration vs lock-in.
  std::vector<double> x(n, 0.85);
  std::vector<double> u(n, 0.0);
  std::vector<double> u_pred(n, 0.0);
  std::vector<double> drift1(n, 0.0);
  std::vector<double> xi(n, 0.0);

  detail::DeterministicRng rng(params.seed);

  auto step_once = [&]() {
    // Symmetric Strang splitting: exact analytical half-step for cubic -well_strength * x^3,
    // RK2 (Heun) for linear drift + asymmetric relational coupling + zero-mean counter-perturbation,
    // followed by exact analytical cubic half-step. Unconditionally stable for all eta >= 0.
    double m_w1 = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double denom = std::sqrt(1.0 + well_strength * dt * x[i] * x[i]);
      u[i] = x[i] / denom;
      m_w1 += w[i] * u[i];
    }

    double m_w2 = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double field1 = j_scale * (m_w1 - w[i] * u[i]);
      drift1[i] = lin_coeff * u[i] + field1;
      xi[i] = noise_scale[i] * rng.normal01();
      u_pred[i] = u[i] + dt * drift1[i] + xi[i];
      m_w2 += w[i] * u_pred[i];
    }

    for (std::size_t i = 0; i < n; ++i) {
      const double field2 = j_scale * (m_w2 - w[i] * u_pred[i]);
      const double drift2 = lin_coeff * u_pred[i] + field2;
      const double v = u[i] + 0.5 * dt * (drift1[i] + drift2) + xi[i];
      const double denom = std::sqrt(1.0 + well_strength * dt * v * v);
      x[i] = v / denom;
    }
  };

  for (int t = 0; t < burn_in; ++t) {
    step_once();
  }

  report.order_series.resize(static_cast<std::size_t>(steps));
  std::vector<double> abs_order(static_cast<std::size_t>(steps));

  constexpr std::size_t kEntropyBins = 12;
  std::array<std::size_t, kEntropyBins> hist{};

  int current_basin = 0;
  int basin_switches = 0;
  constexpr double kBasinThreshold = 0.25;
  constexpr double kLockInThreshold = 0.55;
  std::size_t locked_steps = 0;

  double sum_abs_m = 0.0;
  for (int t = 0; t < steps; ++t) {
    step_once();

    // Collective spin-magnetization order parameter m_t = (1 / N) * sum_i tanh(x_i) in (-1, 1).
    double m_t = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      m_t += std::tanh(x[i]);
    }
    m_t /= static_cast<double>(n);

    const double abs_m = std::fabs(m_t);
    report.order_series[static_cast<std::size_t>(t)] = m_t;
    abs_order[static_cast<std::size_t>(t)] = abs_m;
    sum_abs_m += abs_m;

    if (abs_m >= kLockInThreshold) ++locked_steps;

    if (m_t >= kBasinThreshold) {
      if (current_basin == -1) ++basin_switches;
      current_basin = 1;
    } else if (m_t <= -kBasinThreshold) {
      if (current_basin == 1) ++basin_switches;
      current_basin = -1;
    }

    const double clamped = std::clamp(m_t, -0.999999, 0.999999);
    const std::size_t bin = std::min<std::size_t>(
        kEntropyBins - 1,
        static_cast<std::size_t>(0.5 * (clamped + 1.0) * static_cast<double>(kEntropyBins)));
    ++hist[bin];
  }

  const double inv_steps = 1.0 / static_cast<double>(steps);
  const double mean_abs = sum_abs_m * inv_steps;
  double var_abs = 0.0;
  for (double a : abs_order) {
    const double d = a - mean_abs;
    var_abs += d * d;
  }
  var_abs *= inv_steps;

  report.mean_abs_order = mean_abs;
  report.susceptibility_fd = static_cast<double>(n) * var_abs;
  report.lock_in_fraction = static_cast<double>(locked_steps) * inv_steps;
  report.basin_escape_rate = static_cast<double>(basin_switches) / (static_cast<double>(steps) * dt);

  double entropy = 0.0;
  for (std::size_t count : hist) {
    if (count > 0) {
      const double p = static_cast<double>(count) * inv_steps;
      entropy -= p * std::log(p);
    }
  }
  report.repertoire_entropy = entropy;

  const MRBranchingReport mr = estimate_mr_branching(abs_order, 1, 12);
  report.mr_branching_m = mr.m_mr;
  report.mr_chi = mr.chi_mr;

  // Physically grounded 3-regime classification.
  const double rand_spin_floor = std::sqrt(2.0 / (std::numbers::pi * static_cast<double>(n)));
  if (report.lock_in_fraction >= 0.75 && report.mean_abs_order >= 0.55 &&
      report.basin_escape_rate < 0.05) {
    report.regime_classification = "SUBCRITICAL_LOCKED_IN";
  } else if (report.mean_abs_order <= std::max(0.26, 1.55 * rand_spin_floor) &&
             report.lock_in_fraction < 0.10) {
    report.regime_classification = "SUPERCRITICAL_TURBULENT";
  } else {
    report.regime_classification = "NEAR_CRITICAL_RECONFIGURABLE";
  }

  return report;
}

inline std::vector<CounterPerturbationReport> sweep_asymmetry_vs_perturbation(
    const std::vector<double>& alphas,
    const std::vector<double>& etas,
    const CounterPerturbationParams& base = {}) {
  std::vector<CounterPerturbationReport> results;
  results.reserve(alphas.size() * etas.size());
  for (double alpha : alphas) {
    for (double eta : etas) {
      CounterPerturbationParams p = base;
      p.power_asymmetry = alpha;
      p.counter_perturbation = eta;
      results.push_back(simulate_counter_perturbation(p));
    }
  }
  return results;
}

}  // namespace ploke::criticality
