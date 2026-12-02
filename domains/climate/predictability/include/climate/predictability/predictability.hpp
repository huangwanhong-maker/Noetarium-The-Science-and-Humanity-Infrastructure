// Weather & Climate Ensemble Predictability, Chaotic Dynamics, Spectral Error
// Cascade & Renormalized Subgrid-Scale Closure Engine (climate::predictability,
// ADR 0195).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Reuses calx::transforms::fft (radix-2 + Bluestein arbitrary-length DFT) and
// calx::linalg for deterministic, backward-stable linear algebra.
// Uses cross-platform deterministic SplitMix64 + xoshiro256** + Box-Muller PRNG.
//
// Four mathematically exact, deterministic, NaN-safe components:
//   (1) evaluate_ensemble_skill (+ empirical/Gaussian CRPS, exact Murphy 1973
//       Brier decomposition, Lorenz 1982 / Dalcher-Kalnay 1987 error-growth
//       saturation fit, and multi-lead verification):
//       Supports both full ensemble member arrays (n_samples x n_members) and
//       parametric Gaussian ensemble grids (mean, stddev, e.g. NOAA AIGEFS).
//   (2) analyze_chaotic_predictability:
//       Canonical single-scale and two-scale Lorenz-96 fast-slow weather-climate
//       system with full tangent-linear QR Lyapunov spectrum, exact divergence
//       verification, Kaplan-Yorke dimension D_KY, Kolmogorov-Sinai entropy h_KS,
//       error doubling time tau_2, and Toth-Kalnay bred-vector growth rate,
//       alignment, and Patil bred-vector dimension.
//   (3) analyze_spectral_error_cascade (+ analyze_spectral_error_cascade_2d):
//       Arbitrary-length 1D zonal and 2D isotropic wavenumber energy spectra E(k)
//       and forecast-error spectra E_err(k, t) via calx::transforms::fft,
//       extracting saturation wavenumber k_sat(t), upscale error-cascade speed,
//       synoptic-vs.-planetary error ratio, and inertial log-log spectral slope
//       (k^-3 enstrophy cascade vs. k^-5/3 energy cascade).
//   (4) fit_renormalized_subgrid_parameterization:
//       Trains a deterministic cubic polynomial closure U(X) plus AR(1) /
//       Mori-Zwanzig stochastic red-noise memory residual e_k(t) on ground-truth
//       two-scale Lorenz-96 and runs head-to-head ensemble hindcasts comparing
//       Unparameterized Macro vs. Deterministic Closure vs. Renormalized
//       Stochastic-Memory Closure.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/transforms/fft.hpp>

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
#include <string>
#include <utility>
#include <vector>

namespace climate::predictability {

// ============================================================================
// Deterministic Cross-Platform PRNG (SplitMix64 + xoshiro256** + Box-Muller)
// ============================================================================

class DeterministicRng {
 public:
  explicit DeterministicRng(std::uint64_t seed = 0x5EED9876543210ABULL) {
    std::uint64_t sm = seed;
    for (std::size_t i = 0; i < 4; ++i) {
      state_[i] = splitmix64(sm);
    }
    if ((state_[0] | state_[1] | state_[2] | state_[3]) == 0ULL) {
      state_[0] = 0x9E3779B97F4A7C15ULL;
    }
  }

  std::uint64_t next_u64() {
    const std::uint64_t result = rotl64(state_[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = state_[1] << 17;
    state_[2] ^= state_[0];
    state_[3] ^= state_[1];
    state_[1] ^= state_[2];
    state_[0] ^= state_[3];
    state_[2] ^= t;
    state_[3] = rotl64(state_[3], 45);
    return result;
  }

  // Strictly inside (0, 1) using 53 random bits shifted by half an ULP.
  double uniform01() {
    return (static_cast<double>(next_u64() >> 11) + 0.5) * 0x1.0p-53;
  }

  double normal01() {
    if (has_spare_) {
      has_spare_ = false;
      return spare_;
    }
    const double u1 = uniform01();
    const double u2 = uniform01();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = 2.0 * std::numbers::pi * u2;
    spare_ = r * std::sin(theta);
    has_spare_ = true;
    return r * std::cos(theta);
  }

 private:
  static std::uint64_t splitmix64(std::uint64_t& x) {
    std::uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
  }

  static std::uint64_t rotl64(std::uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
  }

  std::array<std::uint64_t, 4> state_{};
  bool has_spare_ = false;
  double spare_ = 0.0;
};

// ============================================================================
// Data Structures
// ============================================================================

struct BrierMurphyReport {
  int n_samples = 0;
  int n_bins_used = 0;
  double base_rate = 0.0;
  double brier_score = 0.0;
  double binned_brier_score = 0.0;
  double reliability = 0.0;
  double resolution = 0.0;
  double uncertainty = 0.0;
  double within_bin_term = 0.0;
  double brier_skill_score = 0.0;
  double murphy_identity_error = 0.0;
  double exact_decomposition_error = 0.0;
};

struct LorenzErrorGrowthOptions {
  double saturation_fraction = 1.0 / std::numbers::sqrt2; // Target fraction of E_+ when fixed_error_threshold <= 0
  double fixed_error_threshold = 0.0;                     // Optional absolute error threshold (e.g. climatological std)
  double acc_threshold = 0.5;                             // ACC skill horizon crossing threshold
  bool allow_model_error_alpha = true;                    // Fit alpha_model >= 0 (Dalcher-Kalnay) or restrict alpha = 0
};

struct LorenzErrorGrowthReport {
  bool converged = false;
  int n_points = 0;
  double lambda = 0.0;                  // Exponential growth rate lambda (> 0)
  double e_inf = 0.0;                   // Intrinsic saturation level E_inf (> 0)
  double alpha_model = 0.0;             // Additive model-error rate alpha_model (>= 0)
  double e0 = 0.0;                      // Fitted initial error E(t_0)
  double asymptotic_error_e_plus = 0.0; // True saturation E_+ = (E_inf/2)(1 + sqrt(1 + 4*alpha/(lambda*E_inf)))
  double predictability_horizon = 0.0;  // T_pred where E(T_pred) reaches target threshold
  double acc_horizon = 0.0;             // Lead time where ACC crosses acc_threshold (if ACC provided)
  double decorrelation_time = 0.0;      // Lead time where ACC decays to 1/e (if ACC provided)
  double fit_rmse = 0.0;
  double r_squared = 0.0;
  std::vector<double> lead_times;
  std::vector<double> fitted_curve;
};

struct EnsembleSkillOptions {
  double event_threshold = 0.0;        // Binary event indicator obs >= event_threshold
  int brier_bins = 0;                  // 0 = exact unique-probability bins (exact Murphy for discrete ensembles); >0 = K equal bins
  double sample_dt = 1.0;              // Sampling step for empirical observation decorrelation time tau_dec
  std::vector<double> climatology;     // Optional climatology vector (size N) for anomaly ACC
  double single_lead_time = 0.0;       // Optional: single-lead Lorenz horizon estimate when > 0
  double single_lead_initial_err = 0.0;
  double single_lead_saturation_err = 0.0;
  LorenzErrorGrowthOptions lorenz_options;
};

struct EnsembleSkillReport {
  int n_samples = 0;
  int n_members = 0; // 0 for parametric Gaussian mode
  bool is_parametric_gaussian = false;
  double mean_crps = 0.0;
  double rmse = 0.0;
  double mae = 0.0;
  double bias = 0.0;
  double rms_spread = 0.0;
  double spread_skill_ratio = 0.0;          // rms_spread / rmse
  double unbiased_spread_skill_ratio = 0.0; // sqrt((M+1)/M) * rms_spread / rmse (same as SSR for Gaussian)
  double acc = 0.0;                         // Anomaly Correlation Coefficient in [-1, 1]
  double brier_score = 0.0;
  double brier_skill_score = 0.0;
  double brier_reliability = 0.0;
  double brier_resolution = 0.0;
  double brier_uncertainty = 0.0;
  double brier_within_bin_term = 0.0;
  double decorrelation_time_tau = 0.0;      // Empirical decorrelation time tau_dec
  double predictability_horizon = 0.0;      // Single-lead Lorenz T_pred if lead info supplied
  BrierMurphyReport brier_murphy;
};

struct MultiLeadEnsembleSkillReport {
  int n_leads = 0;
  bool is_parametric_gaussian = false;
  std::vector<double> lead_times;
  std::vector<EnsembleSkillReport> per_lead;
  std::vector<double> rmse_by_lead;
  std::vector<double> crps_by_lead;
  std::vector<double> ssr_by_lead;
  std::vector<double> acc_by_lead;
  std::vector<double> bss_by_lead;
  double mean_crps = 0.0;
  double mean_rmse = 0.0;
  double mean_ssr = 0.0;
  double mean_acc = 0.0;
  double decorrelation_time_tau = 0.0;
  double predictability_horizon = 0.0;
  LorenzErrorGrowthReport lorenz_growth;
};

struct Lorenz96Params {
  int K = 40;                         // Slow/macro variables (clamped [4, 256])
  int J = 0;                          // Fast/micro variables per slow variable (0 = single-scale)
  double F = 8.0;                     // External forcing
  double h = 1.0;                     // Fast-slow coupling
  double c = 10.0;                    // Fast-to-slow timescale ratio
  double b = 10.0;                    // Fast-to-slow amplitude scale ratio
  double dt = 0.0;                    // <= 0 selects stable default
  double spinup_time = 20.0;
  double integration_time = 60.0;
  int qr_interval_steps = 5;
  int n_exponents = 0;                // <= 0 computes full spectrum (all N = K + K*J exponents)
  int n_bred_vectors = 5;
  int bred_cycles = 40;
  double bred_interval = 0.2;
  double bred_amplitude = 1e-3;
  std::uint64_t seed = 2026019501ULL;
};

struct ChaoticPredictabilityReport {
  int K = 0;
  int J = 0;
  int state_dim = 0;
  int n_exponents_computed = 0;
  double dt_used = 0.0;
  double integration_time_used = 0.0;
  bool is_two_scale = false;
  bool is_chaotic = false;
  std::vector<double> lyapunov_spectrum; // Descending lambda_1 >= lambda_2 >= ...
  double max_lyapunov = 0.0;
  double sum_lyapunov = 0.0;
  double theoretical_divergence = 0.0;   // -K - c*K*J
  double divergence_error = 0.0;         // |sum_lyapunov - theoretical_divergence| when full spectrum computed
  int n_positive_exponents = 0;
  double kaplan_yorke_dim = 0.0;         // D_KY
  double ks_entropy = 0.0;               // h_KS = sum_{lambda_i > 0} lambda_i
  double error_doubling_time = 0.0;      // tau_2 = ln(2) / lambda_1 (0 if non-chaotic)
  double bred_vector_growth_rate = 0.0;  // Toth-Kalnay finite-amplitude growth rate
  double bred_vector_alignment = 0.0;    // Mean pairwise |cos(theta)| among independent bred vectors
  double bred_vector_effective_dim = 0.0; // Patil et al. (2001) bred-vector dimension psi_BV
  double bred_vector_lyapunov_alignment = 0.0;
  std::vector<double> final_state;
};

enum class SpectralSlopeRegime { EnstrophyCascadeK3, EnergyCascadeK53, FlatOrWhite };

struct SpectralCascadeOptions {
  double gamma_sat = 0.5;
  int planetary_k_min = 1;
  int planetary_k_max = 4;
  int synoptic_k_min = 5;
  int synoptic_k_max = 15;
  int inertial_k_min = 0; // 0 = auto
  int inertial_k_max = 0; // 0 = auto
};

struct SpectralCascadeLeadPoint {
  double lead_time = 0.0;
  double total_signal_energy = 0.0;
  double total_error_energy = 0.0;
  double saturation_wavenumber = 0.0;
  bool any_wavenumber_saturated = false;
  bool fully_saturated = false;
  double planetary_error = 0.0;
  double synoptic_error = 0.0;
  double synoptic_to_planetary_ratio = 0.0;
  double normalized_synoptic_to_planetary_ratio = 0.0;
  std::vector<double> error_spectrum;
  std::vector<double> saturation_ratio_by_k;
};

struct SpectralErrorCascadeReport {
  int grid_n_lat = 1;
  int grid_n_lon = 0;
  int k_max = 0;
  double parseval_max_error = 0.0;
  double inertial_slope = 0.0;
  int inertial_k_min_used = 0;
  int inertial_k_max_used = 0;
  SpectralSlopeRegime slope_regime = SpectralSlopeRegime::FlatOrWhite;
  double upscale_cascade_speed = 0.0;    // -d(k_sat)/dt (> 0 for upscale cascade)
  double upscale_log_cascade_rate = 0.0; // -d(ln k_sat)/dt (> 0 for upscale cascade)
  std::vector<double> wavenumbers;
  std::vector<double> signal_spectrum;
  std::vector<SpectralCascadeLeadPoint> leads;
};

struct SubgridClosureParams {
  int K = 8;
  int J = 10;
  double F = 20.0;
  double h = 1.0;
  double c = 10.0;
  double b = 10.0;
  double dt_truth = 0.005;
  double dt_macro = 0.01;
  double spinup_time = 15.0;
  double train_time = 40.0;
  int n_hindcasts = 28;
  double hindcast_spacing = 1.0;
  int n_members = 20;
  double forecast_horizon = 2.5;
  int n_lead_eval = 10;
  double ic_perturbation_std = 0.03;
  double ridge_reg = 1e-8;
  std::uint64_t seed = 2026019502ULL;
};

struct ClosureModelMetrics {
  std::string name;
  std::vector<double> lead_times;
  std::vector<double> rmse_by_lead;
  std::vector<double> crps_by_lead;
  std::vector<double> ssr_by_lead;
  std::vector<double> acc_by_lead;
  double mean_rmse = 0.0;
  double mean_crps = 0.0;
  double mean_ssr = 0.0;
  double mean_acc = 0.0;
  double predictability_horizon = 0.0;
  LorenzErrorGrowthReport lorenz_growth;
};

struct SubgridClosureReport {
  int K = 0;
  int J = 0;
  int n_train_samples = 0;
  double dt_macro_used = 0.0;
  std::array<double, 4> poly_coeffs{}; // c0 + c1*X + c2*X^2 + c3*X^3
  double deterministic_r2 = 0.0;
  double ar1_phi = 0.0;
  double ar1_sigma_e = 0.0;
  double memory_timescale_tau = 0.0;
  double truth_clim_std = 0.0;
  ClosureModelMetrics unparameterized;
  ClosureModelMetrics deterministic_closure;
  ClosureModelMetrics stochastic_memory_closure;
  double rmse_reduction_det_vs_unparam = 0.0;
  double rmse_reduction_stoch_vs_unparam = 0.0;
  double crps_reduction_det_vs_unparam = 0.0;
  double crps_reduction_stoch_vs_det = 0.0;
  double crps_reduction_stoch_vs_unparam = 0.0;
  double horizon_gain_det_vs_unparam = 0.0;
  double horizon_gain_stoch_vs_unparam = 0.0;
  double horizon_gain_stoch_vs_det = 0.0;
};

// ============================================================================
// Internal Numerics Helpers
// ============================================================================

namespace detail {

inline double sanitize_finite(double x, double fallback = 0.0) {
  return std::isfinite(x) ? x : fallback;
}

inline double sanitize_positive(double x, double fallback = 1.0) {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

inline double sanitize_nonneg(double x) {
  return (std::isfinite(x) && x > 0.0) ? x : 0.0;
}

inline double fit_ols_slope(const std::vector<double>& x, const std::vector<double>& y) {
  const std::size_t n = std::min(x.size(), y.size());
  if (n < 2) return 0.0;
  double mx = 0.0, my = 0.0;
  std::size_t cnt = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if (std::isfinite(x[i]) && std::isfinite(y[i])) {
      mx += x[i];
      my += y[i];
      ++cnt;
    }
  }
  if (cnt < 2) return 0.0;
  mx /= static_cast<double>(cnt);
  my /= static_cast<double>(cnt);
  double num = 0.0, den = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (std::isfinite(x[i]) && std::isfinite(y[i])) {
      const double dx = x[i] - mx;
      num += dx * (y[i] - my);
      den += dx * dx;
    }
  }
  if (den <= 1e-24 || !std::isfinite(num)) return 0.0;
  return sanitize_finite(num / den, 0.0);
}

// Small dense linear system solver with partial pivoting; returns false if singular.
inline bool solve_small_linear(std::vector<std::vector<double>> A,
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
    std::size_t piv = col;
    double best = std::fabs(A[col][col]);
    for (std::size_t r = col + 1; r < n; ++r) {
      const double v = std::fabs(A[r][col]);
      if (v > best) {
        best = v;
        piv = r;
      }
    }
    if (!std::isfinite(best) || best < 1e-15) return false;
    if (piv != col) {
      std::swap(A[col], A[piv]);
      std::swap(b[col], b[piv]);
    }
    const double diag = A[col][col];
    for (std::size_t r = col + 1; r < n; ++r) {
      const double f = A[r][col] / diag;
      if (f == 0.0) continue;
      A[r][col] = 0.0;
      for (std::size_t k = col + 1; k < n; ++k) {
        A[r][k] -= f * A[col][k];
      }
      b[r] -= f * b[col];
    }
  }
  for (std::size_t r = n; r-- > 0;) {
    double sum = b[r];
    for (std::size_t k = r + 1; k < n; ++k) {
      sum -= A[r][k] * x_out[k];
    }
    const double xr = sum / A[r][r];
    if (!std::isfinite(xr)) return false;
    x_out[r] = xr;
  }
  return true;
}

// Empirical integral decorrelation time tau_dec from a 1D time series sampled at dt.
inline double compute_series_decorrelation_time(const std::vector<double>& y, double dt) {
  const double step = sanitize_positive(dt, 1.0);
  std::vector<double> clean;
  clean.reserve(y.size());
  for (double v : y) {
    if (std::isfinite(v)) clean.push_back(v);
  }
  const std::size_t n = clean.size();
  if (n < 4) return 0.0;

  double mean = 0.0;
  for (double v : clean) mean += v;
  mean /= static_cast<double>(n);

  double var = 0.0;
  for (double v : clean) {
    const double d = v - mean;
    var += d * d;
  }
  if (var <= 1e-24) return 0.0;

  const std::size_t max_lag = std::min<std::size_t>(n / 3, 256);
  double tau_sum = 0.0;
  for (std::size_t lag = 1; lag <= max_lag; ++lag) {
    double cov = 0.0;
    for (std::size_t i = 0; i + lag < n; ++i) {
      cov += (clean[i] - mean) * (clean[i + lag] - mean);
    }
    const double rho = cov / var;
    if (rho <= 0.0 || !std::isfinite(rho)) break;
    tau_sum += rho;
  }
  return std::max(0.0, step * (1.0 + 2.0 * tau_sum));
}

// Exact analytical solution of the Lorenz (1982) / Dalcher-Kalnay (1987) Riccati ODE:
//   dE/dt = lambda * E * (1 - E / E_inf) + alpha_model,  E(t0) = e0.
inline double eval_lorenz_riccati(double t,
                                  double t0,
                                  double lambda,
                                  double e_inf,
                                  double alpha_model,
                                  double e0) {
  const double lam = std::max(1e-9, lambda);
  const double einf = std::max(1e-9, e_inf);
  const double alp = std::max(0.0, alpha_model);
  const double e_init = std::max(1e-12, e0);
  const double dt = t - t0;

  const double disc = std::sqrt(1.0 + (4.0 * alp) / (lam * einf));
  const double e_plus = 0.5 * einf * (1.0 + disc);
  const double e_minus = 0.5 * einf * (1.0 - disc); // <= 0
  const double lam_tilde = lam * disc;

  const double denom_c = e_init - e_minus;
  if (denom_c <= 1e-15) return e_plus;
  const double c_val = (e_plus - e_init) / denom_c;
  const double arg = std::clamp(-lam_tilde * dt, -500.0, 500.0);
  const double ex = std::exp(arg);
  const double num = e_plus + c_val * e_minus * ex;
  const double den = 1.0 + c_val * ex;
  if (std::fabs(den) <= 1e-15 || !std::isfinite(num / den)) return e_plus;
  return std::max(0.0, num / den);
}

// Closed-form Lorenz predictability horizon T_pred where E(T_pred) = e_target.
inline double invert_lorenz_horizon(double t0,
                                    double lambda,
                                    double e_inf,
                                    double alpha_model,
                                    double e0,
                                    double e_target) {
  const double lam = std::max(1e-9, lambda);
  const double einf = std::max(1e-9, e_inf);
  const double alp = std::max(0.0, alpha_model);
  const double e_init = std::max(1e-12, e0);

  const double disc = std::sqrt(1.0 + (4.0 * alp) / (lam * einf));
  const double e_plus = 0.5 * einf * (1.0 + disc);
  const double e_minus = 0.5 * einf * (1.0 - disc);
  const double lam_tilde = lam * disc;

  if (e_target <= e_init) return t0;
  const double target_clamped = std::min(e_target, e_plus * 0.98);
  if (e_plus <= e_init * (1.0 + 1e-12)) return t0;

  const double num = (e_plus - e_init) * (target_clamped - e_minus);
  const double den = (e_init - e_minus) * (e_plus - target_clamped);
  if (num <= 0.0 || den <= 0.0 || !std::isfinite(num / den)) return t0;
  const double ratio = num / den;
  if (ratio <= 1.0) return t0;
  return t0 + std::log(ratio) / lam_tilde;
}

// Lorenz-96 RHS (single-scale when J == 0, two-scale when J > 0).
inline void lorenz96_rhs(const std::vector<double>& state,
                         int K,
                         int J,
                         double F,
                         double h,
                         double c,
                         double b,
                         std::vector<double>& deriv) {
  const std::size_t ku = static_cast<std::size_t>(K);
  const std::size_t ju = static_cast<std::size_t>(std::max(0, J));
  const std::size_t mu = ku * ju;
  deriv.resize(ku + mu);

  const double hcb = (std::fabs(b) > 1e-12) ? ((h * c) / b) : 0.0;
  for (std::size_t k = 0; k < ku; ++k) {
    const std::size_t km2 = (k + ku - 2) % ku;
    const std::size_t km1 = (k + ku - 1) % ku;
    const std::size_t kp1 = (k + 1) % ku;
    double d = -state[km1] * (state[km2] - state[kp1]) - state[k] + F;
    if (ju > 0) {
      double y_sum = 0.0;
      const std::size_t base = ku + k * ju;
      for (std::size_t j = 0; j < ju; ++j) {
        y_sum += state[base + j];
      }
      d -= hcb * y_sum;
    }
    deriv[k] = d;
  }

  if (ju > 0) {
    const double cb = c * b;
    for (std::size_t m = 0; m < mu; ++m) {
      const std::size_t mm1 = (m + mu - 1) % mu;
      const std::size_t mp1 = (m + 1) % mu;
      const std::size_t mp2 = (m + 2) % mu;
      const std::size_t k = m / ju;
      const double ym = state[ku + m];
      const double ymp1 = state[ku + mp1];
      const double ymp2 = state[ku + mp2];
      const double ymm1 = state[ku + mm1];
      deriv[ku + m] = -cb * ymp1 * (ymp2 - ymm1) - c * ym + hcb * state[k];
    }
  }
}

// Lorenz-96 tangent-linear Jacobian action: d(delta_x)/dt = J(state) * delta_x.
inline void lorenz96_tangent_rhs(const std::vector<double>& state,
                                 const std::vector<double>& delta,
                                 int K,
                                 int J,
                                 double h,
                                 double c,
                                 double b,
                                 std::vector<double>& out) {
  const std::size_t ku = static_cast<std::size_t>(K);
  const std::size_t ju = static_cast<std::size_t>(std::max(0, J));
  const std::size_t mu = ku * ju;
  out.resize(ku + mu);

  const double hcb = (std::fabs(b) > 1e-12) ? ((h * c) / b) : 0.0;
  for (std::size_t k = 0; k < ku; ++k) {
    const std::size_t km2 = (k + ku - 2) % ku;
    const std::size_t km1 = (k + ku - 1) % ku;
    const std::size_t kp1 = (k + 1) % ku;
    double d = delta[km1] * (state[kp1] - state[km2]) +
               state[km1] * (delta[kp1] - delta[km2]) - delta[k];
    if (ju > 0) {
      double dy_sum = 0.0;
      const std::size_t base = ku + k * ju;
      for (std::size_t j = 0; j < ju; ++j) {
        dy_sum += delta[base + j];
      }
      d -= hcb * dy_sum;
    }
    out[k] = d;
  }

  if (ju > 0) {
    const double cb = c * b;
    for (std::size_t m = 0; m < mu; ++m) {
      const std::size_t mm1 = (m + mu - 1) % mu;
      const std::size_t mp1 = (m + 1) % mu;
      const std::size_t mp2 = (m + 2) % mu;
      const std::size_t k = m / ju;
      const double ymp1 = state[ku + mp1];
      const double ymp2 = state[ku + mp2];
      const double ymm1 = state[ku + mm1];
      const double dym = delta[ku + m];
      const double dymp1 = delta[ku + mp1];
      const double dymp2 = delta[ku + mp2];
      const double dymm1 = delta[ku + mm1];
      out[ku + m] = -cb * (dymp1 * (ymp2 - ymm1) + ymp1 * (dymp2 - dymm1)) -
                    c * dym + hcb * delta[k];
    }
  }
}

inline void lorenz96_rk4_step(std::vector<double>& state,
                              double dt,
                              int K,
                              int J,
                              double F,
                              double h,
                              double c,
                              double b,
                              std::vector<double>& k1,
                              std::vector<double>& k2,
                              std::vector<double>& k3,
                              std::vector<double>& k4,
                              std::vector<double>& tmp) {
  const std::size_t n = state.size();
  tmp.resize(n);
  lorenz96_rhs(state, K, J, F, h, c, b, k1);
  for (std::size_t i = 0; i < n; ++i) tmp[i] = state[i] + 0.5 * dt * k1[i];
  lorenz96_rhs(tmp, K, J, F, h, c, b, k2);
  for (std::size_t i = 0; i < n; ++i) tmp[i] = state[i] + 0.5 * dt * k2[i];
  lorenz96_rhs(tmp, K, J, F, h, c, b, k3);
  for (std::size_t i = 0; i < n; ++i) tmp[i] = state[i] + dt * k3[i];
  lorenz96_rhs(tmp, K, J, F, h, c, b, k4);
  const double c6 = dt / 6.0;
  for (std::size_t i = 0; i < n; ++i) {
    state[i] += c6 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
  }
}

// Re-orthogonalized two-pass Modified Gram-Schmidt QR on column vectors Q[0..m-1].
// Returns diagonal R norms in r_norms.
inline void mgs_reorthonormalize(std::vector<std::vector<double>>& Q,
                                 std::vector<double>& r_norms) {
  const std::size_t m = Q.size();
  r_norms.assign(m, 0.0);
  if (m == 0) return;
  const std::size_t n = Q[0].size();

  for (std::size_t j = 0; j < m; ++j) {
    // Two-pass MGS eliminates loss of orthogonality to machine precision.
    for (int pass = 0; pass < 2; ++pass) {
      for (std::size_t i = 0; i < j; ++i) {
        double dot = 0.0;
        for (std::size_t r = 0; r < n; ++r) dot += Q[i][r] * Q[j][r];
        for (std::size_t r = 0; r < n; ++r) Q[j][r] -= dot * Q[i][r];
      }
    }
    double norm_sq = 0.0;
    for (std::size_t r = 0; r < n; ++r) norm_sq += Q[j][r] * Q[j][r];
    const double nrm = std::sqrt(norm_sq);
    r_norms[j] = nrm;
    if (nrm > 1e-30 && std::isfinite(nrm)) {
      const double inv = 1.0 / nrm;
      for (std::size_t r = 0; r < n; ++r) Q[j][r] *= inv;
    } else {
      std::fill(Q[j].begin(), Q[j].end(), 0.0);
      if (j < n) Q[j][j] = 1.0;
      r_norms[j] = 1e-30;
    }
  }
}

}  // namespace detail

// ============================================================================
// (1) Ensemble Verification, CRPS, Exact Murphy (1973) Brier, Lorenz Fit
// ============================================================================

// Exact O(M log M) empirical CRPS for a single observation and ensemble vector:
//   CRPS(F_M, y) = (1/M) sum_i |x_i - y| - (1/(2 M^2)) sum_i sum_j |x_i - x_j|
//                = (1/M) sum_k |x_(k) - y| - (1/M^2) sum_k (2k - M + 1)(x_(k) - mean_x).
inline double empirical_crps_single(const std::vector<double>& members, double obs) {
  if (!std::isfinite(obs)) return 0.0;
  std::vector<double> sorted;
  sorted.reserve(members.size());
  for (double x : members) {
    if (std::isfinite(x)) sorted.push_back(x);
  }
  const std::size_t m = sorted.size();
  if (m == 0) return 0.0;
  if (m == 1) return std::fabs(sorted[0] - obs);

  std::sort(sorted.begin(), sorted.end());
  double mean_x = 0.0;
  double term1 = 0.0;
  for (double x : sorted) {
    mean_x += x;
    term1 += std::fabs(x - obs);
  }
  const double md = static_cast<double>(m);
  mean_x /= md;
  term1 /= md;

  double gini_num = 0.0;
  for (std::size_t k = 0; k < m; ++k) {
    const double coeff = 2.0 * static_cast<double>(k) - md + 1.0;
    gini_num += coeff * (sorted[k] - mean_x);
  }
  const double term2 = gini_num / (md * md);
  return std::max(0.0, detail::sanitize_finite(term1 - term2, 0.0));
}

// Exact analytical Gaussian CRPS (Gneiting et al. 2005):
//   CRPS(N(mu, sigma^2), y) = sigma * [z * (2*Phi(z) - 1) + 2*phi(z) - 1/sqrt(pi)].
inline double gaussian_crps_single(double mean, double stddev, double obs) {
  if (!std::isfinite(mean) || !std::isfinite(obs)) return 0.0;
  const double sig = detail::sanitize_nonneg(stddev);
  if (sig <= 1e-15) return std::fabs(obs - mean);
  const double inv_sqrt_pi = 1.0 / std::sqrt(std::numbers::pi);
  const double z = (obs - mean) / sig;
  if (std::fabs(z) > 35.0) {
    return std::max(0.0, std::fabs(obs - mean) - sig * inv_sqrt_pi);
  }
  const double two_phi_minus_1 = std::erf(z / std::numbers::sqrt2);
  const double pdf_term = std::sqrt(2.0 / std::numbers::pi) * std::exp(-0.5 * z * z);
  const double crps = sig * (z * two_phi_minus_1 + pdf_term - inv_sqrt_pi);
  return std::max(0.0, detail::sanitize_finite(crps, 0.0));
}

// Exact Murphy (1973) Brier Score decomposition (plus Stephenson 2008 within-bin term when binned).
inline BrierMurphyReport compute_brier_murphy(const std::vector<double>& probs,
                                              const std::vector<int>& outcomes,
                                              int n_bins = 0) {
  BrierMurphyReport rep;
  const std::size_t raw_n = std::min(probs.size(), outcomes.size());
  if (raw_n == 0) return rep;

  std::vector<double> p_clean;
  std::vector<double> o_clean;
  p_clean.reserve(raw_n);
  o_clean.reserve(raw_n);
  for (std::size_t i = 0; i < raw_n; ++i) {
    if (!std::isfinite(probs[i])) continue;
    p_clean.push_back(std::clamp(probs[i], 0.0, 1.0));
    o_clean.push_back((outcomes[i] != 0) ? 1.0 : 0.0);
  }
  const std::size_t n = p_clean.size();
  if (n == 0) return rep;

  rep.n_samples = static_cast<int>(n);
  const double nd = static_cast<double>(n);

  double bs_sum = 0.0;
  double o_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double d = p_clean[i] - o_clean[i];
    bs_sum += d * d;
    o_sum += o_clean[i];
  }
  rep.brier_score = bs_sum / nd;
  rep.base_rate = o_sum / nd;
  rep.uncertainty = rep.base_rate * (1.0 - rep.base_rate);
  rep.brier_skill_score =
      (rep.uncertainty > 1e-15) ? (1.0 - rep.brier_score / rep.uncertainty) : 0.0;

  // Assign samples to bins (either exact unique values when n_bins <= 0 or n_bins equal intervals).
  std::map<std::int64_t, std::vector<std::size_t>> bins;
  if (n_bins <= 0) {
    for (std::size_t i = 0; i < n; ++i) {
      const auto key = static_cast<std::int64_t>(std::llround(p_clean[i] * 1e12));
      bins[key].push_back(i);
    }
  } else {
    const int k_bins = std::clamp(n_bins, 1, 10000);
    for (std::size_t i = 0; i < n; ++i) {
      int b = static_cast<int>(std::floor(p_clean[i] * static_cast<double>(k_bins)));
      b = std::clamp(b, 0, k_bins - 1);
      bins[static_cast<std::int64_t>(b)].push_back(i);
    }
  }

  rep.n_bins_used = static_cast<int>(bins.size());
  double rel_sum = 0.0;
  double res_sum = 0.0;
  double binned_bs_sum = 0.0;
  double within_sum = 0.0;

  for (const auto& kv : bins) {
    const auto& idxs = kv.second;
    const double nk = static_cast<double>(idxs.size());
    double pk_mean = 0.0;
    double ok_mean = 0.0;
    for (std::size_t idx : idxs) {
      pk_mean += p_clean[idx];
      ok_mean += o_clean[idx];
    }
    pk_mean /= nk;
    ok_mean /= nk;

    rel_sum += nk * (pk_mean - ok_mean) * (pk_mean - ok_mean);
    res_sum += nk * (ok_mean - rep.base_rate) * (ok_mean - rep.base_rate);
    for (std::size_t idx : idxs) {
      const double db = pk_mean - o_clean[idx];
      binned_bs_sum += db * db;
      const double dp = p_clean[idx] - pk_mean;
      const double do_i = o_clean[idx] - ok_mean;
      within_sum += dp * dp - 2.0 * dp * do_i;
    }
  }

  rep.reliability = rel_sum / nd;
  rep.resolution = res_sum / nd;
  rep.binned_brier_score = binned_bs_sum / nd;
  rep.within_bin_term = within_sum / nd;

  const double murphy_rhs = rep.reliability - rep.resolution + rep.uncertainty;
  rep.murphy_identity_error = std::fabs(rep.binned_brier_score - murphy_rhs);
  rep.exact_decomposition_error = std::fabs(rep.brier_score - (murphy_rhs + rep.within_bin_term));
  return rep;
}

// Fit Lorenz (1982) / Dalcher-Kalnay (1987) quadratic error-growth saturation model:
//   dE/dt = lambda * E * (1 - E / E_inf) + alpha_model
inline LorenzErrorGrowthReport fit_lorenz_error_growth(
    const std::vector<double>& lead_times,
    const std::vector<double>& rmse_curve,
    const std::vector<double>& acc_curve = {},
    const LorenzErrorGrowthOptions& options = LorenzErrorGrowthOptions{}) {
  LorenzErrorGrowthReport rep;
  const std::size_t raw_n = std::min(lead_times.size(), rmse_curve.size());
  if (raw_n == 0) return rep;

  struct Pt {
    double t;
    double e;
    double acc;
    bool has_acc;
  };
  std::vector<Pt> pts;
  pts.reserve(raw_n);
  for (std::size_t i = 0; i < raw_n; ++i) {
    if (std::isfinite(lead_times[i]) && std::isfinite(rmse_curve[i]) && rmse_curve[i] >= 0.0) {
      const bool ha = (i < acc_curve.size() && std::isfinite(acc_curve[i]));
      pts.push_back({lead_times[i], rmse_curve[i], ha ? acc_curve[i] : 0.0, ha});
    }
  }
  if (pts.empty()) return rep;

  std::sort(pts.begin(), pts.end(), [](const Pt& a, const Pt& b) { return a.t < b.t; });
  const std::size_t n = pts.size();
  rep.n_points = static_cast<int>(n);
  rep.lead_times.resize(n);
  for (std::size_t i = 0; i < n; ++i) rep.lead_times[i] = pts[i].t;

  // Optional ACC-based horizon and 1/e decorrelation time.
  bool all_acc = true;
  for (const auto& p : pts) {
    if (!p.has_acc) all_acc = false;
  }
  if (all_acc && n >= 2) {
    const double acc_thr = std::clamp(detail::sanitize_finite(options.acc_threshold, 0.5), -1.0, 1.0);
    const double inv_e = std::exp(-1.0);
    auto find_crossing = [&](double thr) -> double {
      if (pts[0].acc <= thr) return pts[0].t;
      for (std::size_t i = 0; i + 1 < n; ++i) {
        if (pts[i].acc >= thr && pts[i + 1].acc <= thr) {
          const double da = pts[i].acc - pts[i + 1].acc;
          const double frac = (std::fabs(da) > 1e-15) ? ((pts[i].acc - thr) / da) : 0.0;
          return pts[i].t + std::clamp(frac, 0.0, 1.0) * (pts[i + 1].t - pts[i].t);
        }
      }
      return pts.back().t;
    };
    rep.acc_horizon = find_crossing(acc_thr);
    rep.decorrelation_time = find_crossing(inv_e);
  }

  if (n == 1) {
    rep.e0 = pts[0].e;
    rep.e_inf = std::max(1e-6, pts[0].e);
    rep.asymptotic_error_e_plus = rep.e_inf;
    rep.fitted_curve = {pts[0].e};
    rep.predictability_horizon = pts[0].t;
    return rep;
  }

  const double t0 = pts.front().t;
  const double t_span = std::max(1e-6, pts.back().t - t0);
  double e_min = pts[0].e;
  double e_max = pts[0].e;
  double e_mean = 0.0;
  for (const auto& p : pts) {
    e_min = std::min(e_min, p.e);
    e_max = std::max(e_max, p.e);
    e_mean += p.e;
  }
  e_mean /= static_cast<double>(n);

  if (e_max <= 1e-15) {
    rep.fitted_curve.assign(n, 0.0);
    rep.predictability_horizon = pts.back().t;
    return rep;
  }

  // Helper to run projected Levenberg-Marquardt for (log_lam, log_einf, alpha, log_e0).
  struct FitCandidate {
    double lam = 1.0;
    double einf = 1.0;
    double alpha = 0.0;
    double e0 = 0.1;
    double sse = std::numeric_limits<double>::infinity();
    bool converged = false;
  };

  auto compute_sse = [&](double lam, double einf, double alpha, double e0) -> double {
    double sse = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double pred = detail::eval_lorenz_riccati(pts[i].t, t0, lam, einf, alpha, e0);
      const double diff = pred - pts[i].e;
      sse += diff * diff;
    }
    return std::isfinite(sse) ? sse : std::numeric_limits<double>::infinity();
  };

  auto run_lm = [&](double lam0, double einf0, double alpha0, double e0_init, bool fit_alpha) {
    FitCandidate best;
    const std::size_t np = fit_alpha ? 4 : 3;
    // Parameter vector: [log(lam), log(einf), log(e0)] (+ [alpha] if fit_alpha).
    std::vector<double> theta(np, 0.0);
    theta[0] = std::log(std::clamp(lam0, 1e-4, 1e3));
    theta[1] = std::log(std::clamp(einf0, std::max(1e-6, 0.2 * e_max), std::max(1.0, 20.0 * e_max)));
    theta[2] = std::log(std::clamp(e0_init, 1e-9, std::max(1e-6, 2.0 * e_max)));
    if (fit_alpha) theta[3] = std::max(0.0, alpha0);

    auto unpack = [&](const std::vector<double>& th, double& lam, double& einf, double& alp,
                      double& e0v) {
      lam = std::exp(std::clamp(th[0], -12.0, 8.0));
      einf = std::exp(std::clamp(th[1], -15.0, 15.0));
      e0v = std::exp(std::clamp(th[2], -25.0, 15.0));
      alp = fit_alpha ? std::max(0.0, th[3]) : 0.0;
    };

    double lam = 0.0, einf = 0.0, alp = 0.0, e0v = 0.0;
    unpack(theta, lam, einf, alp, e0v);
    double cur_sse = compute_sse(lam, einf, alp, e0v);
    double mu = 1e-3;

    for (int iter = 0; iter < 120; ++iter) {
      std::vector<double> res(n, 0.0);
      for (std::size_t i = 0; i < n; ++i) {
        res[i] = detail::eval_lorenz_riccati(pts[i].t, t0, lam, einf, alp, e0v) - pts[i].e;
      }

      // Central-difference Jacobian wrt theta.
      std::vector<std::vector<double>> J(n, std::vector<double>(np, 0.0));
      for (std::size_t j = 0; j < np; ++j) {
        const double step = (j == 3) ? std::max(1e-6, 1e-4 * std::max(1.0, theta[j])) : 1e-5;
        std::vector<double> th_p = theta;
        std::vector<double> th_m = theta;
        th_p[j] += step;
        th_m[j] -= step;
        if (j == 3 && th_m[j] < 0.0) {
          // Forward difference at boundary alpha = 0.
          double lp, ep, ap, e0p;
          unpack(th_p, lp, ep, ap, e0p);
          for (std::size_t i = 0; i < n; ++i) {
            const double fp = detail::eval_lorenz_riccati(pts[i].t, t0, lp, ep, ap, e0p);
            const double f0 = res[i] + pts[i].e;
            J[i][j] = (fp - f0) / step;
          }
        } else {
          double lp, ep, ap, e0p, lm, em, am, e0m;
          unpack(th_p, lp, ep, ap, e0p);
          unpack(th_m, lm, em, am, e0m);
          const double inv_2h = 0.5 / step;
          for (std::size_t i = 0; i < n; ++i) {
            const double fp = detail::eval_lorenz_riccati(pts[i].t, t0, lp, ep, ap, e0p);
            const double fm = detail::eval_lorenz_riccati(pts[i].t, t0, lm, em, am, e0m);
            J[i][j] = (fp - fm) * inv_2h;
          }
        }
      }

      // Normal equations (J^T J + mu * diag) delta = -J^T res.
      std::vector<std::vector<double>> H(np, std::vector<double>(np, 0.0));
      std::vector<double> g(np, 0.0);
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t a = 0; a < np; ++a) {
          g[a] -= J[i][a] * res[i];
          for (std::size_t b = 0; b < np; ++b) {
            H[a][b] += J[i][a] * J[i][b];
          }
        }
      }
      for (std::size_t a = 0; a < np; ++a) {
        H[a][a] += mu * std::max(1.0, H[a][a]);
      }

      std::vector<double> step_vec;
      if (!detail::solve_small_linear(H, g, step_vec)) {
        mu *= 10.0;
        if (mu > 1e12) break;
        continue;
      }

      std::vector<double> cand_th = theta;
      for (std::size_t a = 0; a < np; ++a) {
        cand_th[a] += std::clamp(step_vec[a], -2.0, 2.0);
      }
      cand_th[0] = std::clamp(cand_th[0], -10.0, 7.0);
      cand_th[1] = std::clamp(cand_th[1], std::log(std::max(1e-6, 0.1 * e_max)),
                              std::log(std::max(10.0, 20.0 * e_max)));
      cand_th[2] = std::clamp(cand_th[2], -22.0, std::log(std::max(1e-5, 5.0 * e_max)));
      if (fit_alpha) cand_th[3] = std::clamp(cand_th[3], 0.0, 20.0 * e_max / t_span);

      double lc, ec, ac, e0c;
      unpack(cand_th, lc, ec, ac, e0c);
      const double cand_sse = compute_sse(lc, ec, ac, e0c);
      if (cand_sse < cur_sse) {
        const double improvement = cur_sse - cand_sse;
        theta = std::move(cand_th);
        lam = lc;
        einf = ec;
        alp = ac;
        e0v = e0c;
        cur_sse = cand_sse;
        mu = std::max(1e-9, mu * 0.3);
        if (improvement <= 1e-16 * std::max(1.0, cur_sse) || cur_sse <= 1e-24) {
          best.converged = true;
          break;
        }
      } else {
        mu *= 5.0;
        if (mu > 1e12) break;
      }
    }

    best.lam = lam;
    best.einf = einf;
    best.alpha = alp;
    best.e0 = e0v;
    best.sse = cur_sse;
    best.converged = best.converged || std::isfinite(cur_sse);
    return best;
  };

  // Construct physics-informed initial guesses (finite-difference quadratic + logistic heuristics).
  double lam_fd = 2.0 / t_span;
  double einf_fd = std::max(e_max * 1.05, 1e-6);
  double alpha_fd = 0.0;
  if (n >= 4) {
    std::vector<std::vector<double>> A(3, std::vector<double>(3, 0.0));
    std::vector<double> b_rhs(3, 0.0);
    for (std::size_t i = 0; i + 1 < n; ++i) {
      const double dt_i = pts[i + 1].t - pts[i].t;
      if (dt_i <= 1e-12) continue;
      const double em = 0.5 * (pts[i].e + pts[i + 1].e);
      const double de = (pts[i + 1].e - pts[i].e) / dt_i;
      const double basis[3] = {1.0, em, em * em};
      for (int r = 0; r < 3; ++r) {
        b_rhs[static_cast<std::size_t>(r)] += basis[r] * de;
        for (int c = 0; c < 3; ++c) {
          A[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] += basis[r] * basis[c];
        }
      }
    }
    for (int r = 0; r < 3; ++r) A[static_cast<std::size_t>(r)][static_cast<std::size_t>(r)] += 1e-10;
    std::vector<double> coef;
    if (detail::solve_small_linear(A, b_rhs, coef) && coef[1] > 1e-4 && coef[2] < -1e-9) {
      lam_fd = std::clamp(coef[1], 1e-3, 100.0 / t_span);
      einf_fd = std::clamp(-coef[1] / coef[2], 0.5 * e_max, 5.0 * e_max);
      alpha_fd = std::clamp(coef[0], 0.0, 2.0 * e_max / t_span);
    }
  }

  const double e0_guess = std::max(1e-6, pts.front().e);
  // First fit pure logistic (alpha = 0) across two growth-rate scales.
  FitCandidate best = run_lm(lam_fd, einf_fd, 0.0, e0_guess, false);
  {
    const FitCandidate alt = run_lm(4.0 / t_span, e_max * 1.1, 0.0, e0_guess, false);
    if (alt.sse < best.sse) best = alt;
  }
  // Then try Dalcher-Kalnay (alpha >= 0) if enabled, preferring it only if it genuinely improves fit.
  if (options.allow_model_error_alpha) {
    const FitCandidate dk1 = run_lm(best.lam, best.einf, std::max(1e-4, alpha_fd), best.e0, true);
    if (dk1.sse + 1e-12 * std::max(1.0, best.sse) < best.sse) {
      best = dk1;
    }
    const FitCandidate dk2 = run_lm(lam_fd, einf_fd, alpha_fd + 0.05 * e_max / t_span, e0_guess, true);
    if (dk2.sse + 1e-12 * std::max(1.0, best.sse) < best.sse) {
      best = dk2;
    }
  }

  rep.converged = best.converged;
  rep.lambda = best.lam;
  rep.e_inf = best.einf;
  rep.alpha_model = best.alpha;
  rep.e0 = best.e0;

  const double disc = std::sqrt(1.0 + (4.0 * rep.alpha_model) / (rep.lambda * rep.e_inf));
  rep.asymptotic_error_e_plus = 0.5 * rep.e_inf * (1.0 + disc);

  rep.fitted_curve.resize(n);
  double ss_res = 0.0;
  double ss_tot = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double pred = detail::eval_lorenz_riccati(pts[i].t, t0, rep.lambda, rep.e_inf,
                                                    rep.alpha_model, rep.e0);
    rep.fitted_curve[i] = pred;
    const double diff = pred - pts[i].e;
    ss_res += diff * diff;
    const double dtot = pts[i].e - e_mean;
    ss_tot += dtot * dtot;
  }
  rep.fit_rmse = std::sqrt(ss_res / static_cast<double>(n));
  rep.r_squared = (ss_tot > 1e-24) ? std::clamp(1.0 - ss_res / ss_tot, -10.0, 1.0) : 1.0;

  const double target_err =
      (std::isfinite(options.fixed_error_threshold) && options.fixed_error_threshold > 0.0)
          ? options.fixed_error_threshold
          : (std::clamp(detail::sanitize_positive(options.saturation_fraction,
                                                  1.0 / std::numbers::sqrt2),
                        0.05, 0.999) *
             rep.asymptotic_error_e_plus);

  rep.predictability_horizon = detail::invert_lorenz_horizon(
      t0, rep.lambda, rep.e_inf, rep.alpha_model, rep.e0, target_err);
  return rep;
}

namespace detail {

// Shared finalization for single-lead ensemble skill evaluation given per-sample moments.
inline EnsembleSkillReport finalize_ensemble_skill(
    const std::vector<double>& means,
    const std::vector<double>& spreads,
    const std::vector<double>& obs,
    const std::vector<double>& crps_vals,
    const std::vector<double>& event_probs,
    const std::vector<int>& event_outcomes,
    int n_members,
    bool is_gaussian,
    const EnsembleSkillOptions& options) {
  EnsembleSkillReport rep;
  const std::size_t n = means.size();
  rep.n_samples = static_cast<int>(n);
  rep.n_members = n_members;
  rep.is_parametric_gaussian = is_gaussian;
  if (n == 0) return rep;

  const double nd = static_cast<double>(n);
  double crps_sum = 0.0;
  double mse_sum = 0.0;
  double mae_sum = 0.0;
  double bias_sum = 0.0;
  double spread_sq_sum = 0.0;

  for (std::size_t i = 0; i < n; ++i) {
    crps_sum += crps_vals[i];
    const double err = means[i] - obs[i];
    mse_sum += err * err;
    mae_sum += std::fabs(err);
    bias_sum += err;
    spread_sq_sum += spreads[i] * spreads[i];
  }

  rep.mean_crps = crps_sum / nd;
  rep.rmse = std::sqrt(mse_sum / nd);
  rep.mae = mae_sum / nd;
  rep.bias = bias_sum / nd;
  rep.rms_spread = std::sqrt(spread_sq_sum / nd);
  rep.spread_skill_ratio = (rep.rmse > 1e-15) ? (rep.rms_spread / rep.rmse) : 0.0;
  if (!is_gaussian && n_members >= 2 && rep.rmse > 1e-15) {
    const double fin_corr = std::sqrt(static_cast<double>(n_members + 1) /
                                      static_cast<double>(n_members));
    rep.unbiased_spread_skill_ratio = fin_corr * rep.spread_skill_ratio;
  } else {
    rep.unbiased_spread_skill_ratio = rep.spread_skill_ratio;
  }

  // Anomaly Correlation Coefficient (ACC), subtracting optional climatology when provided.
  const bool has_clim = (options.climatology.size() == n);
  std::vector<double> fa(n, 0.0), oa(n, 0.0);
  double mf = 0.0, mo = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double c = (has_clim && std::isfinite(options.climatology[i])) ? options.climatology[i] : 0.0;
    fa[i] = means[i] - c;
    oa[i] = obs[i] - c;
    mf += fa[i];
    mo += oa[i];
  }
  mf /= nd;
  mo /= nd;
  double cov = 0.0, vf = 0.0, vo = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double df = fa[i] - mf;
    const double do_i = oa[i] - mo;
    cov += df * do_i;
    vf += df * df;
    vo += do_i * do_i;
  }
  const double denom_acc = std::sqrt(vf * vo);
  rep.acc = (denom_acc > 1e-24 && std::isfinite(cov)) ? std::clamp(cov / denom_acc, -1.0, 1.0) : 0.0;

  // Brier Score, BSS & exact Murphy (1973) decomposition.
  rep.brier_murphy = compute_brier_murphy(event_probs, event_outcomes, options.brier_bins);
  rep.brier_score = rep.brier_murphy.brier_score;
  rep.brier_skill_score = rep.brier_murphy.brier_skill_score;
  rep.brier_reliability = rep.brier_murphy.reliability;
  rep.brier_resolution = rep.brier_murphy.resolution;
  rep.brier_uncertainty = rep.brier_murphy.uncertainty;
  rep.brier_within_bin_term = rep.brier_murphy.within_bin_term;

  // Empirical decorrelation time of the verification series.
  rep.decorrelation_time_tau = compute_series_decorrelation_time(obs, options.sample_dt);

  // Optional single-lead logistic Lorenz predictability horizon if lead metadata supplied.
  if (options.single_lead_time > 0.0 && options.single_lead_initial_err > 0.0 &&
      options.single_lead_saturation_err > options.single_lead_initial_err &&
      rep.rmse > options.single_lead_initial_err &&
      rep.rmse < options.single_lead_saturation_err) {
    const double e0 = options.single_lead_initial_err;
    const double einf = options.single_lead_saturation_err;
    const double ratio = (rep.rmse * (einf - e0)) / (e0 * (einf - rep.rmse));
    if (ratio > 1.0) {
      const double lam_est = std::log(ratio) / options.single_lead_time;
      const double target =
          (options.lorenz_options.fixed_error_threshold > 0.0)
              ? options.lorenz_options.fixed_error_threshold
              : (options.lorenz_options.saturation_fraction * einf);
      rep.predictability_horizon = invert_lorenz_horizon(0.0, lam_est, einf, 0.0, e0, target);
    }
  }

  return rep;
}

}  // namespace detail

// Full ensemble member array overload: members is n_samples x n_members.
inline EnsembleSkillReport evaluate_ensemble_skill(
    const std::vector<std::vector<double>>& ensemble_members,
    const std::vector<double>& observations,
    const EnsembleSkillOptions& options = EnsembleSkillOptions{}) {
  const std::size_t raw_n = std::min(ensemble_members.size(), observations.size());
  if (raw_n == 0) return EnsembleSkillReport{};

  const double ev_thr = detail::sanitize_finite(options.event_threshold, 0.0);
  std::vector<double> means, spreads, obs_clean, crps_vals, probs;
  std::vector<int> outcomes;
  means.reserve(raw_n);
  spreads.reserve(raw_n);
  obs_clean.reserve(raw_n);
  crps_vals.reserve(raw_n);
  probs.reserve(raw_n);
  outcomes.reserve(raw_n);

  int max_m = 0;
  for (std::size_t i = 0; i < raw_n; ++i) {
    if (!std::isfinite(observations[i])) continue;
    std::vector<double> mem;
    mem.reserve(ensemble_members[i].size());
    for (double x : ensemble_members[i]) {
      if (std::isfinite(x)) mem.push_back(x);
    }
    if (mem.empty()) continue;

    const std::size_t m = mem.size();
    max_m = std::max(max_m, static_cast<int>(m));
    double mu = 0.0;
    int exceed = 0;
    for (double x : mem) {
      mu += x;
      if (x >= ev_thr) ++exceed;
    }
    mu /= static_cast<double>(m);
    double var = 0.0;
    if (m >= 2) {
      for (double x : mem) {
        const double d = x - mu;
        var += d * d;
      }
      var /= static_cast<double>(m - 1);
    }

    means.push_back(mu);
    spreads.push_back(std::sqrt(std::max(0.0, var)));
    obs_clean.push_back(observations[i]);
    crps_vals.push_back(empirical_crps_single(mem, observations[i]));
    probs.push_back(static_cast<double>(exceed) / static_cast<double>(m));
    outcomes.push_back((observations[i] >= ev_thr) ? 1 : 0);
  }

  return detail::finalize_ensemble_skill(means, spreads, obs_clean, crps_vals, probs, outcomes,
                                         max_m, false, options);
}

// Parametric Gaussian ensemble overload: (mean, stddev) matching NOAA AIGEFS grids.
inline EnsembleSkillReport evaluate_ensemble_skill(
    const std::vector<double>& forecast_mean,
    const std::vector<double>& forecast_stddev,
    const std::vector<double>& observations,
    const EnsembleSkillOptions& options = EnsembleSkillOptions{}) {
  const std::size_t raw_n =
      std::min({forecast_mean.size(), forecast_stddev.size(), observations.size()});
  if (raw_n == 0) return EnsembleSkillReport{};

  const double ev_thr = detail::sanitize_finite(options.event_threshold, 0.0);
  std::vector<double> means, spreads, obs_clean, crps_vals, probs;
  std::vector<int> outcomes;
  means.reserve(raw_n);
  spreads.reserve(raw_n);
  obs_clean.reserve(raw_n);
  crps_vals.reserve(raw_n);
  probs.reserve(raw_n);
  outcomes.reserve(raw_n);

  for (std::size_t i = 0; i < raw_n; ++i) {
    if (!std::isfinite(forecast_mean[i]) || !std::isfinite(observations[i])) continue;
    const double mu = forecast_mean[i];
    const double sd = detail::sanitize_nonneg(forecast_stddev[i]);
    const double y = observations[i];

    double p_ev = 0.0;
    if (sd <= 1e-15) {
      p_ev = (mu >= ev_thr) ? 1.0 : 0.0;
    } else {
      const double z_thr = (ev_thr - mu) / (sd * std::numbers::sqrt2);
      p_ev = std::clamp(0.5 * std::erfc(z_thr), 0.0, 1.0);
    }

    means.push_back(mu);
    spreads.push_back(sd);
    obs_clean.push_back(y);
    crps_vals.push_back(gaussian_crps_single(mu, sd, y));
    probs.push_back(p_ev);
    outcomes.push_back((y >= ev_thr) ? 1 : 0);
  }

  return detail::finalize_ensemble_skill(means, spreads, obs_clean, crps_vals, probs, outcomes,
                                         0, true, options);
}

// Multi-lead ensemble verification (member arrays) + Lorenz error-growth saturation fit.
inline MultiLeadEnsembleSkillReport evaluate_ensemble_skill_by_lead(
    const std::vector<double>& lead_times,
    const std::vector<std::vector<std::vector<double>>>& ensemble_members_by_lead,
    const std::vector<std::vector<double>>& observations_by_lead,
    const EnsembleSkillOptions& options = EnsembleSkillOptions{}) {
  MultiLeadEnsembleSkillReport rep;
  const std::size_t n_leads =
      std::min({lead_times.size(), ensemble_members_by_lead.size(), observations_by_lead.size()});
  if (n_leads == 0) return rep;

  rep.n_leads = static_cast<int>(n_leads);
  rep.is_parametric_gaussian = false;
  rep.lead_times.reserve(n_leads);
  rep.per_lead.reserve(n_leads);
  rep.rmse_by_lead.reserve(n_leads);
  rep.crps_by_lead.reserve(n_leads);
  rep.ssr_by_lead.reserve(n_leads);
  rep.acc_by_lead.reserve(n_leads);
  rep.bss_by_lead.reserve(n_leads);

  for (std::size_t l = 0; l < n_leads; ++l) {
    const EnsembleSkillReport lr =
        evaluate_ensemble_skill(ensemble_members_by_lead[l], observations_by_lead[l], options);
    rep.lead_times.push_back(detail::sanitize_finite(lead_times[l], static_cast<double>(l)));
    rep.rmse_by_lead.push_back(lr.rmse);
    rep.crps_by_lead.push_back(lr.mean_crps);
    rep.ssr_by_lead.push_back(lr.spread_skill_ratio);
    rep.acc_by_lead.push_back(lr.acc);
    rep.bss_by_lead.push_back(lr.brier_skill_score);
    rep.mean_crps += lr.mean_crps;
    rep.mean_rmse += lr.rmse;
    rep.mean_ssr += lr.spread_skill_ratio;
    rep.mean_acc += lr.acc;
    rep.per_lead.push_back(lr);
  }
  const double ld = static_cast<double>(n_leads);
  rep.mean_crps /= ld;
  rep.mean_rmse /= ld;
  rep.mean_ssr /= ld;
  rep.mean_acc /= ld;

  rep.lorenz_growth =
      fit_lorenz_error_growth(rep.lead_times, rep.rmse_by_lead, rep.acc_by_lead, options.lorenz_options);
  rep.predictability_horizon = rep.lorenz_growth.predictability_horizon;
  rep.decorrelation_time_tau = rep.lorenz_growth.decorrelation_time;
  return rep;
}

// Multi-lead ensemble verification (parametric Gaussian grids) + Lorenz saturation fit.
inline MultiLeadEnsembleSkillReport evaluate_ensemble_skill_by_lead(
    const std::vector<double>& lead_times,
    const std::vector<std::vector<double>>& means_by_lead,
    const std::vector<std::vector<double>>& stddevs_by_lead,
    const std::vector<std::vector<double>>& observations_by_lead,
    const EnsembleSkillOptions& options = EnsembleSkillOptions{}) {
  MultiLeadEnsembleSkillReport rep;
  const std::size_t n_leads = std::min({lead_times.size(), means_by_lead.size(),
                                        stddevs_by_lead.size(), observations_by_lead.size()});
  if (n_leads == 0) return rep;

  rep.n_leads = static_cast<int>(n_leads);
  rep.is_parametric_gaussian = true;
  rep.lead_times.reserve(n_leads);
  rep.per_lead.reserve(n_leads);
  rep.rmse_by_lead.reserve(n_leads);
  rep.crps_by_lead.reserve(n_leads);
  rep.ssr_by_lead.reserve(n_leads);
  rep.acc_by_lead.reserve(n_leads);
  rep.bss_by_lead.reserve(n_leads);

  for (std::size_t l = 0; l < n_leads; ++l) {
    const EnsembleSkillReport lr = evaluate_ensemble_skill(
        means_by_lead[l], stddevs_by_lead[l], observations_by_lead[l], options);
    rep.lead_times.push_back(detail::sanitize_finite(lead_times[l], static_cast<double>(l)));
    rep.rmse_by_lead.push_back(lr.rmse);
    rep.crps_by_lead.push_back(lr.mean_crps);
    rep.ssr_by_lead.push_back(lr.spread_skill_ratio);
    rep.acc_by_lead.push_back(lr.acc);
    rep.bss_by_lead.push_back(lr.brier_skill_score);
    rep.mean_crps += lr.mean_crps;
    rep.mean_rmse += lr.rmse;
    rep.mean_ssr += lr.spread_skill_ratio;
    rep.mean_acc += lr.acc;
    rep.per_lead.push_back(lr);
  }
  const double ld = static_cast<double>(n_leads);
  rep.mean_crps /= ld;
  rep.mean_rmse /= ld;
  rep.mean_ssr /= ld;
  rep.mean_acc /= ld;

  rep.lorenz_growth =
      fit_lorenz_error_growth(rep.lead_times, rep.rmse_by_lead, rep.acc_by_lead, options.lorenz_options);
  rep.predictability_horizon = rep.lorenz_growth.predictability_horizon;
  rep.decorrelation_time_tau = rep.lorenz_growth.decorrelation_time;
  return rep;
}

// ============================================================================
// (2) Chaotic Predictability: Single/Two-Scale Lorenz-96 Lyapunov + Bred Vectors
// ============================================================================

inline ChaoticPredictabilityReport analyze_chaotic_predictability(
    const Lorenz96Params& params = Lorenz96Params{}) {
  ChaoticPredictabilityReport rep;

  const int K = std::clamp(params.K, 4, 256);
  const int J = std::clamp(params.J, 0, 64);
  const double F = detail::sanitize_finite(params.F, 8.0);
  const double h = detail::sanitize_finite(params.h, 1.0);
  const double c = detail::sanitize_positive(params.c, 10.0);
  const double b = detail::sanitize_positive(params.b, 10.0);
  const double dt = (std::isfinite(params.dt) && params.dt > 1e-5 && params.dt <= 0.1)
                        ? params.dt
                        : ((J > 0) ? std::min(0.005, 0.05 / std::max(1.0, c)) : 0.01);
  const double spin_t = std::clamp(detail::sanitize_nonneg(params.spinup_time), 0.0, 500.0);
  const double int_t = std::clamp(detail::sanitize_positive(params.integration_time, 60.0), 1.0, 2000.0);
  const int qr_every = std::clamp(params.qr_interval_steps, 1, 200);

  const std::size_t state_dim = static_cast<std::size_t>(K + K * J);
  const std::size_t n_exp =
      (params.n_exponents > 0)
          ? std::min(state_dim, static_cast<std::size_t>(params.n_exponents))
          : state_dim;

  rep.K = K;
  rep.J = J;
  rep.state_dim = static_cast<int>(state_dim);
  rep.n_exponents_computed = static_cast<int>(n_exp);
  rep.dt_used = dt;
  rep.is_two_scale = (J > 0);
  rep.theoretical_divergence = -static_cast<double>(K) - c * static_cast<double>(K * J);

  DeterministicRng rng(params.seed);

  // Initialize state near equilibrium F with deterministic perturbation to break symmetry.
  std::vector<double> state(state_dim, 0.0);
  for (int k = 0; k < K; ++k) {
    state[static_cast<std::size_t>(k)] = F + 0.1 * rng.normal01();
  }
  if (J > 0) {
    const double y_scale = (std::fabs(b) > 1e-12) ? (h * F / b) : 0.0;
    for (std::size_t m = static_cast<std::size_t>(K); m < state_dim; ++m) {
      state[m] = 0.05 * y_scale + 0.05 * rng.normal01();
    }
  }

  std::vector<double> k1, k2, k3, k4, tmp;
  const int spin_steps = static_cast<int>(std::llround(spin_t / dt));
  for (int s = 0; s < spin_steps; ++s) {
    detail::lorenz96_rk4_step(state, dt, K, J, F, h, c, b, k1, k2, k3, k4, tmp);
  }
  const std::vector<double> attractor_ic = state;

  // Orthonormal tangent basis Q (n_exp columns of length state_dim).
  std::vector<std::vector<double>> Q(n_exp, std::vector<double>(state_dim, 0.0));
  for (std::size_t j = 0; j < n_exp; ++j) {
    for (std::size_t i = 0; i < state_dim; ++i) {
      Q[j][i] = rng.normal01();
    }
  }
  std::vector<double> r_norms;
  detail::mgs_reorthonormalize(Q, r_norms);

  // Simultaneous RK4 integration of state and n_exp tangent vectors + periodic QR.
  const int total_steps = std::max(qr_every, static_cast<int>(std::llround(int_t / dt)));
  const int n_qr_blocks = std::max(1, total_steps / qr_every);
  const int actual_steps = n_qr_blocks * qr_every;
  const double total_time = static_cast<double>(actual_steps) * dt;
  rep.integration_time_used = total_time;

  std::vector<double> log_sum(n_exp, 0.0);
  std::vector<double> x2(state_dim), x3(state_dim), x4(state_dim);
  std::vector<double> dk1(state_dim), dk2(state_dim), dk3(state_dim), dk4(state_dim), qtmp(state_dim);

  for (int blk = 0; blk < n_qr_blocks; ++blk) {
    for (int st = 0; st < qr_every; ++st) {
      detail::lorenz96_rhs(state, K, J, F, h, c, b, k1);
      for (std::size_t i = 0; i < state_dim; ++i) x2[i] = state[i] + 0.5 * dt * k1[i];
      detail::lorenz96_rhs(x2, K, J, F, h, c, b, k2);
      for (std::size_t i = 0; i < state_dim; ++i) x3[i] = state[i] + 0.5 * dt * k2[i];
      detail::lorenz96_rhs(x3, K, J, F, h, c, b, k3);
      for (std::size_t i = 0; i < state_dim; ++i) x4[i] = state[i] + dt * k3[i];
      detail::lorenz96_rhs(x4, K, J, F, h, c, b, k4);

      const double c6 = dt / 6.0;
      for (std::size_t col = 0; col < n_exp; ++col) {
        auto& q = Q[col];
        detail::lorenz96_tangent_rhs(state, q, K, J, h, c, b, dk1);
        for (std::size_t i = 0; i < state_dim; ++i) qtmp[i] = q[i] + 0.5 * dt * dk1[i];
        detail::lorenz96_tangent_rhs(x2, qtmp, K, J, h, c, b, dk2);
        for (std::size_t i = 0; i < state_dim; ++i) qtmp[i] = q[i] + 0.5 * dt * dk2[i];
        detail::lorenz96_tangent_rhs(x3, qtmp, K, J, h, c, b, dk3);
        for (std::size_t i = 0; i < state_dim; ++i) qtmp[i] = q[i] + dt * dk3[i];
        detail::lorenz96_tangent_rhs(x4, qtmp, K, J, h, c, b, dk4);
        for (std::size_t i = 0; i < state_dim; ++i) {
          q[i] += c6 * (dk1[i] + 2.0 * dk2[i] + 2.0 * dk3[i] + dk4[i]);
        }
      }

      for (std::size_t i = 0; i < state_dim; ++i) {
        state[i] += c6 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
      }
    }

    detail::mgs_reorthonormalize(Q, r_norms);
    for (std::size_t col = 0; col < n_exp; ++col) {
      if (r_norms[col] > 0.0 && std::isfinite(r_norms[col])) {
        log_sum[col] += std::log(r_norms[col]);
      }
    }
  }

  rep.final_state = state;
  rep.lyapunov_spectrum.resize(n_exp, 0.0);
  for (std::size_t col = 0; col < n_exp; ++col) {
    rep.lyapunov_spectrum[col] = detail::sanitize_finite(log_sum[col] / total_time, 0.0);
  }
  std::sort(rep.lyapunov_spectrum.begin(), rep.lyapunov_spectrum.end(), std::greater<double>());

  rep.max_lyapunov = rep.lyapunov_spectrum.front();
  rep.is_chaotic = (rep.max_lyapunov > 1e-3);
  rep.error_doubling_time =
      (rep.max_lyapunov > 1e-12) ? (std::numbers::ln2 / rep.max_lyapunov) : 0.0;

  double sum_all = 0.0;
  double sum_pos = 0.0;
  int n_pos = 0;
  for (double lam : rep.lyapunov_spectrum) {
    sum_all += lam;
    if (lam > 0.0) {
      sum_pos += lam;
      ++n_pos;
    }
  }
  rep.sum_lyapunov = sum_all;
  rep.ks_entropy = sum_pos;
  rep.n_positive_exponents = n_pos;
  if (n_exp == state_dim) {
    rep.divergence_error = std::fabs(sum_all - rep.theoretical_divergence);
  }

  // Kaplan-Yorke dimension D_KY = j + (sum_{i=1..j} lambda_i) / |lambda_{j+1}|.
  double partial_sum = 0.0;
  if (rep.lyapunov_spectrum[0] < 0.0) {
    rep.kaplan_yorke_dim = 0.0;
  } else {
    std::size_t j_ky = 0;
    for (std::size_t i = 0; i < n_exp; ++i) {
      if (partial_sum + rep.lyapunov_spectrum[i] >= 0.0) {
        partial_sum += rep.lyapunov_spectrum[i];
        j_ky = i + 1;
      } else {
        break;
      }
    }
    if (j_ky >= n_exp) {
      rep.kaplan_yorke_dim = static_cast<double>(n_exp);
    } else {
      const double denom = std::fabs(rep.lyapunov_spectrum[j_ky]);
      rep.kaplan_yorke_dim =
          static_cast<double>(j_ky) + ((denom > 1e-15) ? (partial_sum / denom) : 0.0);
    }
  }

  // Toth-Kalnay Bred-Vector (BV) breeding cycle + Patil et al. (2001) BV dimension.
  const int m_bv = std::clamp(params.n_bred_vectors, 1, 32);
  const int n_cycles = std::clamp(params.bred_cycles, 4, 500);
  const double t_bv = std::clamp(detail::sanitize_positive(params.bred_interval, 0.2), dt, 5.0);
  const double eps_bv = std::clamp(detail::sanitize_positive(params.bred_amplitude, 1e-3), 1e-7, 1.0);
  const int bv_steps = std::max(1, static_cast<int>(std::llround(t_bv / dt)));
  const double actual_t_bv = static_cast<double>(bv_steps) * dt;

  std::vector<double> ctrl = attractor_ic;
  // Also track leading tangent vector along the same breeding trajectory to measure BV-Lyapunov alignment.
  std::vector<double> lead_lv(state_dim, 0.0);
  for (std::size_t i = 0; i < state_dim; ++i) lead_lv[i] = rng.normal01();
  {
    double nrm = 0.0;
    for (double v : lead_lv) nrm += v * v;
    nrm = std::sqrt(std::max(1e-30, nrm));
    for (double& v : lead_lv) v /= nrm;
  }

  std::vector<std::vector<double>> bv_pert(static_cast<std::size_t>(m_bv),
                                           std::vector<double>(state_dim, 0.0));
  for (int m = 0; m < m_bv; ++m) {
    double nrm = 0.0;
    for (std::size_t i = 0; i < state_dim; ++i) {
      bv_pert[static_cast<std::size_t>(m)][i] = rng.normal01();
      nrm += bv_pert[static_cast<std::size_t>(m)][i] * bv_pert[static_cast<std::size_t>(m)][i];
    }
    nrm = std::sqrt(std::max(1e-30, nrm));
    for (double& v : bv_pert[static_cast<std::size_t>(m)]) v *= (eps_bv / nrm);
  }

  const int discard_cycles = std::max(1, (3 * n_cycles) / 10);
  double growth_sum = 0.0;
  int growth_cnt = 0;
  double align_sum = 0.0;
  int align_cnt = 0;
  double lv_align_sum = 0.0;
  int lv_align_cnt = 0;
  double patil_dim_sum = 0.0;
  int patil_dim_cnt = 0;

  std::vector<std::vector<double>> pert_states(static_cast<std::size_t>(m_bv),
                                               std::vector<double>(state_dim, 0.0));
  std::vector<std::vector<double>> unit_bvs(static_cast<std::size_t>(m_bv),
                                            std::vector<double>(state_dim, 0.0));

  for (int cyc = 0; cyc < n_cycles; ++cyc) {
    for (int m = 0; m < m_bv; ++m) {
      for (std::size_t i = 0; i < state_dim; ++i) {
        pert_states[static_cast<std::size_t>(m)][i] =
            ctrl[i] + bv_pert[static_cast<std::size_t>(m)][i];
      }
    }

    for (int st = 0; st < bv_steps; ++st) {
      // Advance control + leading tangent vector simultaneously.
      detail::lorenz96_rhs(ctrl, K, J, F, h, c, b, k1);
      for (std::size_t i = 0; i < state_dim; ++i) x2[i] = ctrl[i] + 0.5 * dt * k1[i];
      detail::lorenz96_rhs(x2, K, J, F, h, c, b, k2);
      for (std::size_t i = 0; i < state_dim; ++i) x3[i] = ctrl[i] + 0.5 * dt * k2[i];
      detail::lorenz96_rhs(x3, K, J, F, h, c, b, k3);
      for (std::size_t i = 0; i < state_dim; ++i) x4[i] = ctrl[i] + dt * k3[i];
      detail::lorenz96_rhs(x4, K, J, F, h, c, b, k4);

      const double c6 = dt / 6.0;
      detail::lorenz96_tangent_rhs(ctrl, lead_lv, K, J, h, c, b, dk1);
      for (std::size_t i = 0; i < state_dim; ++i) qtmp[i] = lead_lv[i] + 0.5 * dt * dk1[i];
      detail::lorenz96_tangent_rhs(x2, qtmp, K, J, h, c, b, dk2);
      for (std::size_t i = 0; i < state_dim; ++i) qtmp[i] = lead_lv[i] + 0.5 * dt * dk2[i];
      detail::lorenz96_tangent_rhs(x3, qtmp, K, J, h, c, b, dk3);
      for (std::size_t i = 0; i < state_dim; ++i) qtmp[i] = lead_lv[i] + dt * dk3[i];
      detail::lorenz96_tangent_rhs(x4, qtmp, K, J, h, c, b, dk4);
      for (std::size_t i = 0; i < state_dim; ++i) {
        lead_lv[i] += c6 * (dk1[i] + 2.0 * dk2[i] + 2.0 * dk3[i] + dk4[i]);
        ctrl[i] += c6 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
      }

      // Advance each perturbed nonlinear trajectory.
      for (int m = 0; m < m_bv; ++m) {
        detail::lorenz96_rk4_step(pert_states[static_cast<std::size_t>(m)], dt, K, J, F, h, c, b,
                                  k1, k2, k3, k4, tmp);
      }
    }

    // Renormalize leading Lyapunov vector.
    {
      double nrm = 0.0;
      for (double v : lead_lv) nrm += v * v;
      nrm = std::sqrt(std::max(1e-30, nrm));
      for (double& v : lead_lv) v /= nrm;
    }

    // Rescale bred vectors back to eps_bv and record growth rate.
    for (int m = 0; m < m_bv; ++m) {
      const std::size_t mu = static_cast<std::size_t>(m);
      double nrm_sq = 0.0;
      for (std::size_t i = 0; i < state_dim; ++i) {
        const double d = pert_states[mu][i] - ctrl[i];
        bv_pert[mu][i] = d;
        nrm_sq += d * d;
      }
      const double nrm = std::sqrt(std::max(1e-30, nrm_sq));
      const double inv_nrm = 1.0 / nrm;
      for (std::size_t i = 0; i < state_dim; ++i) {
        unit_bvs[mu][i] = bv_pert[mu][i] * inv_nrm;
        bv_pert[mu][i] = unit_bvs[mu][i] * eps_bv;
      }
      if (cyc >= discard_cycles) {
        growth_sum += std::log(nrm / eps_bv) / actual_t_bv;
        ++growth_cnt;
        double dot_lv = 0.0;
        for (std::size_t i = 0; i < state_dim; ++i) dot_lv += unit_bvs[mu][i] * lead_lv[i];
        lv_align_sum += std::fabs(dot_lv);
        ++lv_align_cnt;
      }
    }

    if (cyc >= discard_cycles) {
      if (m_bv >= 2) {
        calx::linalg::Matrix gram(static_cast<std::size_t>(m_bv));
        for (int a = 0; a < m_bv; ++a) {
          gram(static_cast<std::size_t>(a), static_cast<std::size_t>(a)) = 1.0;
          for (int b_idx = a + 1; b_idx < m_bv; ++b_idx) {
            double dot = 0.0;
            for (std::size_t i = 0; i < state_dim; ++i) {
              dot += unit_bvs[static_cast<std::size_t>(a)][i] *
                     unit_bvs[static_cast<std::size_t>(b_idx)][i];
            }
            gram(static_cast<std::size_t>(a), static_cast<std::size_t>(b_idx)) = dot;
            gram(static_cast<std::size_t>(b_idx), static_cast<std::size_t>(a)) = dot;
            align_sum += std::fabs(dot);
            ++align_cnt;
          }
        }
        const calx::linalg::SymmetricEigen eig_g = calx::linalg::symmetric_eigen(gram);
        double sum_sv = 0.0;
        double sum_sv2 = 0.0;
        for (double ev : eig_g.values) {
          const double ev_pos = std::max(0.0, detail::sanitize_finite(ev, 0.0));
          sum_sv += std::sqrt(ev_pos);
          sum_sv2 += ev_pos;
        }
        if (sum_sv2 > 1e-15) {
          patil_dim_sum += (sum_sv * sum_sv) / sum_sv2;
          ++patil_dim_cnt;
        }
      } else {
        patil_dim_sum += 1.0;
        ++patil_dim_cnt;
      }
    }
  }

  rep.bred_vector_growth_rate = (growth_cnt > 0) ? (growth_sum / static_cast<double>(growth_cnt)) : 0.0;
  rep.bred_vector_alignment = (align_cnt > 0) ? (align_sum / static_cast<double>(align_cnt)) : 1.0;
  rep.bred_vector_lyapunov_alignment =
      (lv_align_cnt > 0) ? (lv_align_sum / static_cast<double>(lv_align_cnt)) : 0.0;
  rep.bred_vector_effective_dim =
      (patil_dim_cnt > 0) ? (patil_dim_sum / static_cast<double>(patil_dim_cnt)) : 1.0;

  return rep;
}

// ============================================================================
// (3) Spectral Error Cascade Analysis (1D Zonal & 2D Isotropic FFT Spectra)
// ============================================================================

// Compute exact one-sided 1D power spectrum E(k) for k = 0 .. floor(N/2) using
// calx::transforms::fft (handles arbitrary N via radix-2 + Bluestein).
// Returns {spectrum, parseval_abs_error}.
inline std::pair<std::vector<double>, double> compute_power_spectrum_1d(
    const std::vector<double>& field) {
  const std::size_t n = field.size();
  if (n == 0) return {{}, 0.0};

  std::vector<double> clean(n, 0.0);
  double spatial_energy = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    clean[i] = detail::sanitize_finite(field[i], 0.0);
    spatial_energy += clean[i] * clean[i];
  }
  spatial_energy /= static_cast<double>(n);

  const std::vector<calx::transforms::Complex> X = calx::transforms::fft(clean);
  const std::size_t k_max = n / 2;
  std::vector<double> E(k_max + 1, 0.0);
  const double inv_n2 = 1.0 / (static_cast<double>(n) * static_cast<double>(n));

  E[0] = std::norm(X[0]) * inv_n2;
  for (std::size_t k = 1; k < k_max; ++k) {
    E[k] = 2.0 * std::norm(X[k]) * inv_n2;
  }
  if (k_max > 0) {
    if (n % 2 == 0) {
      E[k_max] = std::norm(X[k_max]) * inv_n2;
    } else {
      E[k_max] = 2.0 * std::norm(X[k_max]) * inv_n2;
    }
  }

  double spec_sum = 0.0;
  for (double e : E) spec_sum += e;
  return {E, std::fabs(spec_sum - spatial_energy)};
}

// Compute isotropic 2D radial power spectrum E(k) for k = 0 .. floor(min(n_lat, n_lon)/2)
// via separable 2D FFT using calx::transforms::fft (handles arbitrary n_lat x n_lon).
inline std::pair<std::vector<double>, double> compute_power_spectrum_2d(
    const std::vector<std::vector<double>>& grid) {
  const std::size_t ny = grid.size();
  if (ny == 0) return {{}, 0.0};
  std::size_t nx = 0;
  for (const auto& row : grid) nx = std::max(nx, row.size());
  if (nx == 0) return {{}, 0.0};

  std::vector<std::vector<calx::transforms::Complex>> buf(
      ny, std::vector<calx::transforms::Complex>(nx, {0.0, 0.0}));
  double spatial_energy = 0.0;
  for (std::size_t i = 0; i < ny; ++i) {
    for (std::size_t j = 0; j < nx; ++j) {
      const double v = (j < grid[i].size()) ? detail::sanitize_finite(grid[i][j], 0.0) : 0.0;
      buf[i][j] = {v, 0.0};
      spatial_energy += v * v;
    }
  }
  spatial_energy /= static_cast<double>(ny * nx);

  // 1D FFT along rows.
  for (std::size_t i = 0; i < ny; ++i) {
    calx::transforms::fft(buf[i], false);
  }
  // 1D FFT along columns.
  std::vector<calx::transforms::Complex> col(ny);
  for (std::size_t j = 0; j < nx; ++j) {
    for (std::size_t i = 0; i < ny; ++i) col[i] = buf[i][j];
    calx::transforms::fft(col, false);
    for (std::size_t i = 0; i < ny; ++i) buf[i][j] = col[i];
  }

  const std::size_t k_max = std::min(ny, nx) / 2;
  std::vector<double> E(k_max + 1, 0.0);
  const double inv_n2 = 1.0 / (static_cast<double>(ny * nx) * static_cast<double>(ny * nx));
  double full_spec_sum = 0.0;

  for (std::size_t i = 0; i < ny; ++i) {
    const double ky = static_cast<double>(std::min(i, ny - i));
    for (std::size_t j = 0; j < nx; ++j) {
      const double kx = static_cast<double>(std::min(j, nx - j));
      const double pwr = std::norm(buf[i][j]) * inv_n2;
      full_spec_sum += pwr;
      const std::size_t kr = static_cast<std::size_t>(std::lround(std::hypot(ky, kx)));
      if (kr <= k_max) {
        E[kr] += pwr;
      }
    }
  }
  return {E, std::fabs(full_spec_sum - spatial_energy)};
}

namespace detail {

inline SpectralErrorCascadeReport finalize_spectral_cascade(
    int grid_n_lat,
    int grid_n_lon,
    const std::vector<double>& lead_times,
    const std::vector<std::vector<double>>& sig_specs,
    const std::vector<std::vector<double>>& err_specs,
    double parseval_max_err,
    const SpectralCascadeOptions& options) {
  SpectralErrorCascadeReport rep;
  rep.grid_n_lat = grid_n_lat;
  rep.grid_n_lon = grid_n_lon;
  rep.parseval_max_error = parseval_max_err;
  const std::size_t n_leads = std::min({lead_times.size(), sig_specs.size(), err_specs.size()});
  if (n_leads == 0 || sig_specs[0].empty()) return rep;

  const std::size_t n_bins = sig_specs[0].size();
  const int k_max = static_cast<int>(n_bins) - 1;
  rep.k_max = k_max;
  rep.wavenumbers.resize(n_bins);
  rep.signal_spectrum.assign(n_bins, 0.0);
  for (std::size_t k = 0; k < n_bins; ++k) {
    rep.wavenumbers[k] = static_cast<double>(k);
    for (std::size_t l = 0; l < n_leads; ++l) {
      rep.signal_spectrum[k] += (k < sig_specs[l].size()) ? sig_specs[l][k] : 0.0;
    }
    rep.signal_spectrum[k] /= static_cast<double>(n_leads);
  }

  // Fit inertial log-log spectral slope E(k) ~ k^alpha.
  int k_lo = (options.inertial_k_min > 0) ? options.inertial_k_min : std::max(2, k_max / 8);
  int k_hi = (options.inertial_k_max > 0) ? options.inertial_k_max : std::max(k_lo + 1, k_max / 2);
  k_lo = std::clamp(k_lo, 1, std::max(1, k_max));
  k_hi = std::clamp(k_hi, k_lo, std::max(1, k_max));
  rep.inertial_k_min_used = k_lo;
  rep.inertial_k_max_used = k_hi;

  std::vector<double> lk, le;
  for (int k = k_lo; k <= k_hi; ++k) {
    const double ek = rep.signal_spectrum[static_cast<std::size_t>(k)];
    if (ek > 1e-30 && std::isfinite(ek)) {
      lk.push_back(std::log(static_cast<double>(k)));
      le.push_back(std::log(ek));
    }
  }
  rep.inertial_slope = fit_ols_slope(lk, le);
  if (rep.inertial_slope <= -2.33) {
    rep.slope_regime = SpectralSlopeRegime::EnstrophyCascadeK3;
  } else if (rep.inertial_slope <= -1.1) {
    rep.slope_regime = SpectralSlopeRegime::EnergyCascadeK53;
  } else {
    rep.slope_regime = SpectralSlopeRegime::FlatOrWhite;
  }

  // Sort leads ascending by lead time.
  std::vector<std::size_t> order(n_leads);
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(),
            [&](std::size_t a, std::size_t b) { return lead_times[a] < lead_times[b]; });

  const double gamma_sat = sanitize_positive(options.gamma_sat, 0.5);
  const int p_min = std::clamp(options.planetary_k_min, 1, std::max(1, k_max));
  const int p_max = std::clamp(options.planetary_k_max, p_min, std::max(1, k_max));
  const int s_min = std::clamp(options.synoptic_k_min, 1, std::max(1, k_max));
  const int s_max = std::clamp(options.synoptic_k_max, s_min, std::max(1, k_max));

  double e_sig_max = 0.0;
  for (std::size_t k = 1; k < n_bins; ++k) {
    e_sig_max = std::max(e_sig_max, rep.signal_spectrum[k]);
  }
  const double e_floor = 1e-15 * std::max(1e-30, e_sig_max);

  rep.leads.reserve(n_leads);
  std::vector<double> t_for_speed, ksat_for_speed, lksat_for_speed;

  for (std::size_t idx : order) {
    SpectralCascadeLeadPoint lp;
    lp.lead_time = sanitize_finite(lead_times[idx], 0.0);
    lp.error_spectrum = err_specs[idx];
    lp.saturation_ratio_by_k.assign(n_bins, 0.0);

    double sig_tot = 0.0, err_tot = 0.0;
    double plan_err = 0.0, plan_sig = 0.0;
    double syn_err = 0.0, syn_sig = 0.0;

    for (std::size_t k = 0; k < n_bins; ++k) {
      const double sk = (k < sig_specs[idx].size()) ? sig_specs[idx][k] : 0.0;
      const double ek = (k < err_specs[idx].size()) ? err_specs[idx][k] : 0.0;
      sig_tot += sk;
      err_tot += ek;
      const double ref_e = std::max(sk, rep.signal_spectrum[k]);
      lp.saturation_ratio_by_k[k] = (ref_e > e_floor) ? (ek / ref_e) : 0.0;

      const int ki = static_cast<int>(k);
      if (ki >= p_min && ki <= p_max) {
        plan_err += ek;
        plan_sig += ref_e;
      }
      if (ki >= s_min && ki <= s_max) {
        syn_err += ek;
        syn_sig += ref_e;
      }
    }

    lp.total_signal_energy = sig_tot;
    lp.total_error_energy = err_tot;
    lp.planetary_error = plan_err;
    lp.synoptic_error = syn_err;
    lp.synoptic_to_planetary_ratio = (plan_err > 1e-30) ? (syn_err / plan_err) : 0.0;
    const double norm_plan = (plan_sig > 1e-30) ? (plan_err / plan_sig) : 0.0;
    const double norm_syn = (syn_sig > 1e-30) ? (syn_err / syn_sig) : 0.0;
    lp.normalized_synoptic_to_planetary_ratio = (norm_plan > 1e-30) ? (norm_syn / norm_plan) : 0.0;

    // Extract saturation wavenumber k_sat(t) by scanning from high k downward across the
    // saturated tail where R(k) = E_err(k, t) / E(k) >= gamma_sat.
    int highest_sat = -1;
    for (int k = k_max; k >= 1; --k) {
      if (rep.signal_spectrum[static_cast<std::size_t>(k)] > e_floor &&
          lp.saturation_ratio_by_k[static_cast<std::size_t>(k)] >= gamma_sat) {
        highest_sat = k;
        break;
      }
    }

    if (highest_sat < 0) {
      lp.any_wavenumber_saturated = false;
      lp.fully_saturated = false;
      lp.saturation_wavenumber = static_cast<double>(std::max(1, k_max));
    } else {
      lp.any_wavenumber_saturated = true;
      int k_unsat = 0;
      for (int k = highest_sat; k >= 1; --k) {
        if (rep.signal_spectrum[static_cast<std::size_t>(k)] <= e_floor) continue;
        if (lp.saturation_ratio_by_k[static_cast<std::size_t>(k)] < gamma_sat) {
          k_unsat = k;
          break;
        }
      }
      if (k_unsat == 0) {
        lp.fully_saturated = true;
        lp.saturation_wavenumber = 1.0;
      } else {
        lp.fully_saturated = false;
        const double r_lo = lp.saturation_ratio_by_k[static_cast<std::size_t>(k_unsat)];
        const double r_hi = lp.saturation_ratio_by_k[static_cast<std::size_t>(k_unsat + 1)];
        const double dr = r_hi - r_lo;
        const double frac = (dr > 1e-15) ? std::clamp((gamma_sat - r_lo) / dr, 0.0, 1.0) : 0.5;
        lp.saturation_wavenumber = static_cast<double>(k_unsat) + frac;
      }
    }

    t_for_speed.push_back(lp.lead_time);
    ksat_for_speed.push_back(lp.saturation_wavenumber);
    lksat_for_speed.push_back(std::log(std::max(1e-6, lp.saturation_wavenumber)));
    rep.leads.push_back(std::move(lp));
  }

  rep.upscale_cascade_speed = -fit_ols_slope(t_for_speed, ksat_for_speed);
  rep.upscale_log_cascade_rate = -fit_ols_slope(t_for_speed, lksat_for_speed);
  return rep;
}

}  // namespace detail

// 1D zonal spectral error cascade across lead times (supports arbitrary grid length e.g. 360).
inline SpectralErrorCascadeReport analyze_spectral_error_cascade(
    const std::vector<double>& lead_times,
    const std::vector<std::vector<double>>& truth_by_lead,
    const std::vector<std::vector<double>>& forecast_by_lead,
    const SpectralCascadeOptions& options = SpectralCascadeOptions{}) {
  const std::size_t n_leads =
      std::min({lead_times.size(), truth_by_lead.size(), forecast_by_lead.size()});
  if (n_leads == 0) return SpectralErrorCascadeReport{};

  std::size_t n_lon = truth_by_lead[0].size();
  for (std::size_t l = 0; l < n_leads; ++l) {
    n_lon = std::min({n_lon, truth_by_lead[l].size(), forecast_by_lead[l].size()});
  }
  if (n_lon < 2) return SpectralErrorCascadeReport{};

  std::vector<std::vector<double>> sig_specs(n_leads), err_specs(n_leads);
  double max_parseval = 0.0;

  for (std::size_t l = 0; l < n_leads; ++l) {
    std::vector<double> truth_v(n_lon, 0.0);
    std::vector<double> err_v(n_lon, 0.0);
    for (std::size_t j = 0; j < n_lon; ++j) {
      const double y = detail::sanitize_finite(truth_by_lead[l][j], 0.0);
      const double f = detail::sanitize_finite(forecast_by_lead[l][j], 0.0);
      truth_v[j] = y;
      err_v[j] = f - y;
    }
    auto [es, ps] = compute_power_spectrum_1d(truth_v);
    auto [ee, pe] = compute_power_spectrum_1d(err_v);
    sig_specs[l] = std::move(es);
    err_specs[l] = std::move(ee);
    max_parseval = std::max({max_parseval, ps, pe});
  }

  return detail::finalize_spectral_cascade(1, static_cast<int>(n_lon), lead_times, sig_specs,
                                           err_specs, max_parseval, options);
}

// 2D gridded isotropic spectral error cascade across lead times (arbitrary n_lat x n_lon).
inline SpectralErrorCascadeReport analyze_spectral_error_cascade_2d(
    const std::vector<double>& lead_times,
    const std::vector<std::vector<std::vector<double>>>& truth_2d_by_lead,
    const std::vector<std::vector<std::vector<double>>>& forecast_2d_by_lead,
    const SpectralCascadeOptions& options = SpectralCascadeOptions{}) {
  const std::size_t n_leads =
      std::min({lead_times.size(), truth_2d_by_lead.size(), forecast_2d_by_lead.size()});
  if (n_leads == 0) return SpectralErrorCascadeReport{};

  const std::size_t n_lat =
      std::min(truth_2d_by_lead[0].size(), forecast_2d_by_lead[0].size());
  if (n_lat < 2) return SpectralErrorCascadeReport{};
  const std::size_t n_lon =
      std::min(truth_2d_by_lead[0][0].size(), forecast_2d_by_lead[0][0].size());
  if (n_lon < 2) return SpectralErrorCascadeReport{};

  std::vector<std::vector<double>> sig_specs(n_leads), err_specs(n_leads);
  double max_parseval = 0.0;

  for (std::size_t l = 0; l < n_leads; ++l) {
    std::vector<std::vector<double>> tgrid(n_lat, std::vector<double>(n_lon, 0.0));
    std::vector<std::vector<double>> egrid(n_lat, std::vector<double>(n_lon, 0.0));
    for (std::size_t i = 0; i < n_lat; ++i) {
      for (std::size_t j = 0; j < n_lon; ++j) {
        const double y = (i < truth_2d_by_lead[l].size() && j < truth_2d_by_lead[l][i].size())
                             ? detail::sanitize_finite(truth_2d_by_lead[l][i][j], 0.0)
                             : 0.0;
        const double f = (i < forecast_2d_by_lead[l].size() && j < forecast_2d_by_lead[l][i].size())
                             ? detail::sanitize_finite(forecast_2d_by_lead[l][i][j], 0.0)
                             : 0.0;
        tgrid[i][j] = y;
        egrid[i][j] = f - y;
      }
    }
    auto [es, ps] = compute_power_spectrum_2d(tgrid);
    auto [ee, pe] = compute_power_spectrum_2d(egrid);
    sig_specs[l] = std::move(es);
    err_specs[l] = std::move(ee);
    max_parseval = std::max({max_parseval, ps, pe});
  }

  return detail::finalize_spectral_cascade(static_cast<int>(n_lat), static_cast<int>(n_lon),
                                           lead_times, sig_specs, err_specs, max_parseval, options);
}

// ============================================================================
// (4) Renormalized Subgrid-Scale Parameterization (Two-Scale Lorenz-96 Closure)
// ============================================================================

inline SubgridClosureReport fit_renormalized_subgrid_parameterization(
    const SubgridClosureParams& params = SubgridClosureParams{}) {
  SubgridClosureReport rep;

  const int K = std::clamp(params.K, 4, 64);
  const int J = std::clamp(params.J, 2, 64);
  const double F = detail::sanitize_finite(params.F, 20.0);
  const double h = detail::sanitize_finite(params.h, 1.0);
  const double c = detail::sanitize_positive(params.c, 10.0);
  const double b = detail::sanitize_positive(params.b, 10.0);
  const double dt_truth =
      std::clamp(detail::sanitize_positive(params.dt_truth, 0.005), 1e-4, 0.02);
  const int substeps = std::max(
      1, static_cast<int>(std::llround(
             std::clamp(detail::sanitize_positive(params.dt_macro, 0.01), dt_truth, 0.05) /
             dt_truth)));
  const double dt_macro = static_cast<double>(substeps) * dt_truth;

  const double spin_t = std::clamp(detail::sanitize_nonneg(params.spinup_time), 1.0, 200.0);
  const double train_t = std::clamp(detail::sanitize_positive(params.train_time, 40.0), 5.0, 500.0);
  const int n_hind = std::clamp(params.n_hindcasts, 4, 200);
  const double hind_space = std::clamp(detail::sanitize_positive(params.hindcast_spacing, 1.0), 0.1, 20.0);
  const int n_mem = std::clamp(params.n_members, 4, 100);
  const double fcst_h = std::clamp(detail::sanitize_positive(params.forecast_horizon, 2.5), 0.2, 20.0);
  const int n_eval = std::clamp(params.n_lead_eval, 3, 40);
  const double ic_std = std::clamp(detail::sanitize_positive(params.ic_perturbation_std, 0.03), 1e-4, 2.0);
  const double ridge = std::clamp(detail::sanitize_nonneg(params.ridge_reg), 1e-12, 1e-2);

  rep.K = K;
  rep.J = J;
  rep.dt_macro_used = dt_macro;

  DeterministicRng rng(params.seed);

  const std::size_t ku = static_cast<std::size_t>(K);
  const std::size_t ju = static_cast<std::size_t>(J);
  const std::size_t state_dim = ku + ku * ju;
  const double hcb = (h * c) / b;

  std::vector<double> state(state_dim, 0.0);
  for (std::size_t k = 0; k < ku; ++k) state[k] = F * 0.5 + 0.5 * rng.normal01();
  for (std::size_t m = ku; m < state_dim; ++m) state[m] = 0.1 * rng.normal01();

  std::vector<double> k1, k2, k3, k4, tmp;
  const int spin_steps = static_cast<int>(std::llround(spin_t / dt_truth));
  for (int s = 0; s < spin_steps; ++s) {
    detail::lorenz96_rk4_step(state, dt_truth, K, J, F, h, c, b, k1, k2, k3, k4, tmp);
  }

  // Stage 1: Generate ground-truth training trajectory and record (X_k(t_n), g_k(t_n)) at dt_macro.
  const int n_train_steps = std::max(50, static_cast<int>(std::llround(train_t / dt_macro)));
  rep.n_train_samples = n_train_steps * K;

  std::vector<std::vector<double>> x_hist(static_cast<std::size_t>(n_train_steps),
                                          std::vector<double>(ku, 0.0));
  std::vector<std::vector<double>> g_hist(static_cast<std::size_t>(n_train_steps),
                                          std::vector<double>(ku, 0.0));

  double x_min = std::numeric_limits<double>::infinity();
  double x_max = -std::numeric_limits<double>::infinity();
  double x_sum = 0.0;
  double g_sum = 0.0;

  for (int n_st = 0; n_st < n_train_steps; ++n_st) {
    for (std::size_t k = 0; k < ku; ++k) {
      const double xk = state[k];
      double y_sum = 0.0;
      const std::size_t base = ku + k * ju;
      for (std::size_t j = 0; j < ju; ++j) y_sum += state[base + j];
      const double gk = hcb * y_sum;
      x_hist[static_cast<std::size_t>(n_st)][k] = xk;
      g_hist[static_cast<std::size_t>(n_st)][k] = gk;
      x_min = std::min(x_min, xk);
      x_max = std::max(x_max, xk);
      x_sum += xk;
      g_sum += gk;
    }
    for (int sub = 0; sub < substeps; ++sub) {
      detail::lorenz96_rk4_step(state, dt_truth, K, J, F, h, c, b, k1, k2, k3, k4, tmp);
    }
  }

  const double n_tot_d = static_cast<double>(n_train_steps) * static_cast<double>(K);
  const double x_mean = x_sum / n_tot_d;
  const double g_mean = g_sum / n_tot_d;

  double x_var = 0.0;
  double g_ss_tot = 0.0;
  for (int n_st = 0; n_st < n_train_steps; ++n_st) {
    for (std::size_t k = 0; k < ku; ++k) {
      const double dx = x_hist[static_cast<std::size_t>(n_st)][k] - x_mean;
      const double dg = g_hist[static_cast<std::size_t>(n_st)][k] - g_mean;
      x_var += dx * dx;
      g_ss_tot += dg * dg;
    }
  }
  const double clim_std = std::sqrt(std::max(1e-12, x_var / n_tot_d));
  rep.truth_clim_std = clim_std;

  // Stage 2: Fit deterministic cubic polynomial U(X) = c0 + c1*X + c2*X^2 + c3*X^3 via OLS.
  std::vector<std::vector<double>> A(4, std::vector<double>(4, 0.0));
  std::vector<double> rhs(4, 0.0);
  for (int n_st = 0; n_st < n_train_steps; ++n_st) {
    for (std::size_t k = 0; k < ku; ++k) {
      const double x = x_hist[static_cast<std::size_t>(n_st)][k];
      const double g = g_hist[static_cast<std::size_t>(n_st)][k];
      const double phi_x[4] = {1.0, x, x * x, x * x * x};
      for (int r = 0; r < 4; ++r) {
        rhs[static_cast<std::size_t>(r)] += phi_x[r] * g;
        for (int c_i = 0; c_i < 4; ++c_i) {
          A[static_cast<std::size_t>(r)][static_cast<std::size_t>(c_i)] += phi_x[r] * phi_x[c_i];
        }
      }
    }
  }
  for (int r = 0; r < 4; ++r) A[static_cast<std::size_t>(r)][static_cast<std::size_t>(r)] += ridge * n_tot_d;

  std::vector<double> c_vec;
  if (detail::solve_small_linear(A, rhs, c_vec) && c_vec.size() == 4) {
    for (std::size_t i = 0; i < 4; ++i) rep.poly_coeffs[i] = c_vec[i];
  } else {
    rep.poly_coeffs = {g_mean, 0.0, 0.0, 0.0};
  }

  // Safe polynomial evaluator (exact cubic inside generous attractor envelope, linear extrapolation beyond).
  const double x_span = std::max(1.0, x_max - x_min);
  const double x_lo_safe = x_min - 0.5 * x_span;
  const double x_hi_safe = x_max + 0.5 * x_span;
  const auto coeffs = rep.poly_coeffs;
  auto eval_U = [coeffs, x_lo_safe, x_hi_safe](double x) -> double {
    if (x < x_lo_safe) {
      const double xc = x_lo_safe;
      const double u_b = coeffs[0] + xc * (coeffs[1] + xc * (coeffs[2] + xc * coeffs[3]));
      const double du_b = coeffs[1] + xc * (2.0 * coeffs[2] + 3.0 * xc * coeffs[3]);
      return u_b + du_b * (x - xc);
    }
    if (x > x_hi_safe) {
      const double xc = x_hi_safe;
      const double u_b = coeffs[0] + xc * (coeffs[1] + xc * (coeffs[2] + xc * coeffs[3]));
      const double du_b = coeffs[1] + xc * (2.0 * coeffs[2] + 3.0 * xc * coeffs[3]);
      return u_b + du_b * (x - xc);
    }
    return coeffs[0] + x * (coeffs[1] + x * (coeffs[2] + x * coeffs[3]));
  };

  // Stage 3: Fit AR(1) / Mori-Zwanzig stochastic red-noise memory residual e_k(t).
  std::vector<std::vector<double>> res_hist(static_cast<std::size_t>(n_train_steps),
                                            std::vector<double>(ku, 0.0));
  double res_ss = 0.0;
  for (int n_st = 0; n_st < n_train_steps; ++n_st) {
    for (std::size_t k = 0; k < ku; ++k) {
      const double r_val = g_hist[static_cast<std::size_t>(n_st)][k] -
                           eval_U(x_hist[static_cast<std::size_t>(n_st)][k]);
      res_hist[static_cast<std::size_t>(n_st)][k] = r_val;
      res_ss += r_val * r_val;
    }
  }
  rep.deterministic_r2 = (g_ss_tot > 1e-24) ? std::clamp(1.0 - res_ss / g_ss_tot, 0.0, 1.0) : 0.0;
  rep.ar1_sigma_e = std::sqrt(std::max(0.0, res_ss / n_tot_d));

  double lag1_num = 0.0;
  double lag1_den = 0.0;
  for (int n_st = 0; n_st + 1 < n_train_steps; ++n_st) {
    for (std::size_t k = 0; k < ku; ++k) {
      const double r0 = res_hist[static_cast<std::size_t>(n_st)][k];
      const double r1 = res_hist[static_cast<std::size_t>(n_st + 1)][k];
      lag1_num += r0 * r1;
      lag1_den += r0 * r0;
    }
  }
  rep.ar1_phi = (lag1_den > 1e-24) ? std::clamp(lag1_num / lag1_den, 0.0, 0.995) : 0.0;
  rep.memory_timescale_tau =
      (rep.ar1_phi > 1e-6 && rep.ar1_phi < 1.0) ? (-dt_macro / std::log(rep.ar1_phi)) : 0.0;

  // Stage 4: Run head-to-head ensemble hindcasts across n_hind independent initial states.
  const int steps_per_fcst = std::max(n_eval, static_cast<int>(std::llround(fcst_h / dt_macro)));
  std::vector<int> eval_step_idx(static_cast<std::size_t>(n_eval), 0);
  std::vector<double> lead_times(static_cast<std::size_t>(n_eval), 0.0);
  for (int l = 0; l < n_eval; ++l) {
    const int st = std::max(1, static_cast<int>(std::llround(
                                   static_cast<double>(l + 1) * static_cast<double>(steps_per_fcst) /
                                   static_cast<double>(n_eval))));
    eval_step_idx[static_cast<std::size_t>(l)] = st;
    lead_times[static_cast<std::size_t>(l)] = static_cast<double>(st) * dt_macro;
  }

  // Storage: [model 0..2][lead 0..n_eval-1][sample 0..n_hind*K-1][member 0..n_mem-1]
  using MemGrid = std::vector<std::vector<std::vector<double>>>;
  std::array<MemGrid, 3> model_ens;
  for (int m = 0; m < 3; ++m) {
    model_ens[static_cast<std::size_t>(m)].assign(static_cast<std::size_t>(n_eval), {});
    for (int l = 0; l < n_eval; ++l) {
      model_ens[static_cast<std::size_t>(m)][static_cast<std::size_t>(l)].reserve(
          static_cast<std::size_t>(n_hind * K));
    }
  }
  std::vector<std::vector<double>> truth_obs_by_lead(static_cast<std::size_t>(n_eval));
  for (int l = 0; l < n_eval; ++l) {
    truth_obs_by_lead[static_cast<std::size_t>(l)].reserve(static_cast<std::size_t>(n_hind * K));
  }

  // Macro RK4 step with optional deterministic closure U(X) and additive subgrid residual e_k.
  auto macro_rk4_step = [&](std::vector<double>& x,
                            bool use_det,
                            const std::vector<double>* stoch_e) {
    auto rhs_m = [&](const std::vector<double>& xv, std::vector<double>& dv) {
      dv.resize(ku);
      for (std::size_t k = 0; k < ku; ++k) {
        const std::size_t km2 = (k + ku - 2) % ku;
        const std::size_t km1 = (k + ku - 1) % ku;
        const std::size_t kp1 = (k + 1) % ku;
        double d = -xv[km1] * (xv[km2] - xv[kp1]) - xv[k] + F;
        if (use_det) d -= eval_U(xv[k]);
        if (stoch_e != nullptr) d -= (*stoch_e)[k];
        dv[k] = d;
      }
    };
    std::vector<double> mk1, mk2, mk3, mk4, mtmp(ku);
    rhs_m(x, mk1);
    for (std::size_t i = 0; i < ku; ++i) mtmp[i] = x[i] + 0.5 * dt_macro * mk1[i];
    rhs_m(mtmp, mk2);
    for (std::size_t i = 0; i < ku; ++i) mtmp[i] = x[i] + 0.5 * dt_macro * mk2[i];
    rhs_m(mtmp, mk3);
    for (std::size_t i = 0; i < ku; ++i) mtmp[i] = x[i] + dt_macro * mk3[i];
    rhs_m(mtmp, mk4);
    const double c6 = dt_macro / 6.0;
    for (std::size_t i = 0; i < ku; ++i) {
      x[i] += c6 * (mk1[i] + 2.0 * mk2[i] + 2.0 * mk3[i] + mk4[i]);
    }
  };

  const int spacing_steps = std::max(1, static_cast<int>(std::llround(hind_space / dt_truth)));
  const double ar1_innov_std =
      rep.ar1_sigma_e * std::sqrt(std::max(0.0, 1.0 - rep.ar1_phi * rep.ar1_phi));

  for (int hc = 0; hc < n_hind; ++hc) {
    // Advance base truth state by hindcast_spacing to get an independent initial condition.
    for (int s = 0; s < spacing_steps; ++s) {
      detail::lorenz96_rk4_step(state, dt_truth, K, J, F, h, c, b, k1, k2, k3, k4, tmp);
    }

    // Generate shared initial-condition perturbations across all 3 models for fair comparison.
    std::vector<std::vector<double>> ic_ens(static_cast<std::size_t>(n_mem),
                                            std::vector<double>(ku, 0.0));
    for (int mem = 0; mem < n_mem; ++mem) {
      for (std::size_t k = 0; k < ku; ++k) {
        ic_ens[static_cast<std::size_t>(mem)][k] = state[k] + ic_std * rng.normal01();
      }
    }

    std::vector<double> truth_run = state;
    std::array<std::vector<std::vector<double>>, 3> ens_states = {ic_ens, ic_ens, ic_ens};
    std::vector<std::vector<double>> stoch_e(static_cast<std::size_t>(n_mem),
                                             std::vector<double>(ku, 0.0));
    for (int mem = 0; mem < n_mem; ++mem) {
      for (std::size_t k = 0; k < ku; ++k) {
        stoch_e[static_cast<std::size_t>(mem)][k] = rep.ar1_sigma_e * rng.normal01();
      }
    }

    int next_eval = 0;
    for (int st = 1; st <= steps_per_fcst; ++st) {
      // Advance truth by 1 macro step (= substeps fine steps).
      for (int sub = 0; sub < substeps; ++sub) {
        detail::lorenz96_rk4_step(truth_run, dt_truth, K, J, F, h, c, b, k1, k2, k3, k4, tmp);
      }

      // Advance all 3 macro ensemble models by 1 macro step.
      for (int mem = 0; mem < n_mem; ++mem) {
        const std::size_t mu = static_cast<std::size_t>(mem);
        macro_rk4_step(ens_states[0][mu], false, nullptr);
        macro_rk4_step(ens_states[1][mu], true, nullptr);
        macro_rk4_step(ens_states[2][mu], true, &stoch_e[mu]);

        // Update Mori-Zwanzig AR(1) red-noise residual for next step.
        for (std::size_t k = 0; k < ku; ++k) {
          stoch_e[mu][k] = rep.ar1_phi * stoch_e[mu][k] + ar1_innov_std * rng.normal01();
        }
      }

      while (next_eval < n_eval && st == eval_step_idx[static_cast<std::size_t>(next_eval)]) {
        const std::size_t lu = static_cast<std::size_t>(next_eval);
        for (std::size_t k = 0; k < ku; ++k) {
          truth_obs_by_lead[lu].push_back(truth_run[k]);
          for (int mod = 0; mod < 3; ++mod) {
            std::vector<double> mvals(static_cast<std::size_t>(n_mem), 0.0);
            for (int mem = 0; mem < n_mem; ++mem) {
              mvals[static_cast<std::size_t>(mem)] =
                  ens_states[static_cast<std::size_t>(mod)][static_cast<std::size_t>(mem)][k];
            }
            model_ens[static_cast<std::size_t>(mod)][lu].push_back(std::move(mvals));
          }
        }
        ++next_eval;
      }
    }
  }

  // Stage 5: Evaluate full multi-lead verification & fair climatological-threshold T_pred.
  // Use 0.85 * clim_std (corresponding to ACC ~ sqrt(1 - 0.85^2) = 0.53, standard NWP skill
  // horizon), safely below the 1.0 * clim_std asymptotic floor of a calibrated ensemble mean.
  EnsembleSkillOptions eval_opt;
  eval_opt.event_threshold = x_mean;
  eval_opt.lorenz_options.fixed_error_threshold = 0.85 * clim_std;
  eval_opt.lorenz_options.allow_model_error_alpha = true;

  auto build_metrics = [&](const std::string& label, const MemGrid& ens) -> ClosureModelMetrics {
    const MultiLeadEnsembleSkillReport ml =
        evaluate_ensemble_skill_by_lead(lead_times, ens, truth_obs_by_lead, eval_opt);
    ClosureModelMetrics cm;
    cm.name = label;
    cm.lead_times = ml.lead_times;
    cm.rmse_by_lead = ml.rmse_by_lead;
    cm.crps_by_lead = ml.crps_by_lead;
    cm.ssr_by_lead = ml.ssr_by_lead;
    cm.acc_by_lead = ml.acc_by_lead;
    cm.mean_rmse = ml.mean_rmse;
    cm.mean_crps = ml.mean_crps;
    cm.mean_ssr = ml.mean_ssr;
    cm.mean_acc = ml.mean_acc;
    cm.lorenz_growth = ml.lorenz_growth;
    cm.predictability_horizon = ml.predictability_horizon;
    return cm;
  };

  rep.unparameterized = build_metrics("unparameterized_macro", model_ens[0]);
  rep.deterministic_closure = build_metrics("deterministic_cubic_closure", model_ens[1]);
  rep.stochastic_memory_closure = build_metrics("renormalized_stochastic_memory_closure", model_ens[2]);

  const double u_rmse = std::max(1e-12, rep.unparameterized.mean_rmse);
  const double u_crps = std::max(1e-12, rep.unparameterized.mean_crps);
  const double d_crps = std::max(1e-12, rep.deterministic_closure.mean_crps);

  rep.rmse_reduction_det_vs_unparam =
      (rep.unparameterized.mean_rmse - rep.deterministic_closure.mean_rmse) / u_rmse;
  rep.rmse_reduction_stoch_vs_unparam =
      (rep.unparameterized.mean_rmse - rep.stochastic_memory_closure.mean_rmse) / u_rmse;
  rep.crps_reduction_det_vs_unparam =
      (rep.unparameterized.mean_crps - rep.deterministic_closure.mean_crps) / u_crps;
  rep.crps_reduction_stoch_vs_det =
      (rep.deterministic_closure.mean_crps - rep.stochastic_memory_closure.mean_crps) / d_crps;
  rep.crps_reduction_stoch_vs_unparam =
      (rep.unparameterized.mean_crps - rep.stochastic_memory_closure.mean_crps) / u_crps;

  rep.horizon_gain_det_vs_unparam =
      rep.deterministic_closure.predictability_horizon - rep.unparameterized.predictability_horizon;
  rep.horizon_gain_stoch_vs_unparam =
      rep.stochastic_memory_closure.predictability_horizon - rep.unparameterized.predictability_horizon;
  rep.horizon_gain_stoch_vs_det =
      rep.stochastic_memory_closure.predictability_horizon - rep.deterministic_closure.predictability_horizon;

  return rep;
}

}  // namespace climate::predictability
