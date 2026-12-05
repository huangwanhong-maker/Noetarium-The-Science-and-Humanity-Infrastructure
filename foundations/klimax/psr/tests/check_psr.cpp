// Comprehensive pure C++20 verification suite for klimax::psr (ADR 0198):
//   1. select_lag_ami: Fraser-Swinney quantile-adaptive AMI on sinusoidal, Rossler,
//      short panel (T=12), monotone AR(1), short fallback (T<8), constant, NaN.
//   2. select_dim_cao_fnn: Cao E1/E2 + KBA FNN on sinusoid, chaotic Henon, Rossler,
//      vs i.i.d. white noise discrimination.
//   3. multivariate_takens_embed & standardize_channels_causal: exact geometry,
//      strict causality invariance, short trajectory handling, robust MAD mode.
//   4. compute_rqa: periodic vs white noise DET, bistable sticky LAM & TT, chaotic
//      Henon, fixed-RR scale invariance, exact bounds and DIV = 1/L_max.
//   5. compute_rosenstein_ftle: positive FTLE on chaotic logistic & Henon, near-zero
//      FTLE on quasi-periodic & periodic orbits, dimensional collapse local_dim_ratio.
//   6. compute_ccm_pair & compute_ccm_matrix: unidirectional X->Y coupled logistic
//      asymmetry & convergence slope, bidirectional coupling, uncoupled null, 3x3 matrix.
//   7. generate_multivariate_iaaft & generate_block_time_reversed: exact marginal
//      preservation, spectral magnitude (< 1e-3), linear cross-correlation preservation,
//      nonlinear quadratic/cubic & time-asymmetry destruction, exact full time-reversal
//      Levy area negation.
//   8. compute_stage_b_local_dynamics: normal rotation vs non-normal shear Jacobian,
//      linear vs quadratic SINDy STLSQ energy separation, stability boundary approach
//      for tangent spectral radius & ridge EDMD Koopman spectral gap.
//   9. compute_classical_csd: critical slowing down AR(1), variance ratio, skewness.
//  10. Neutrality Declaration Section 3.6 Care-Ethics Firewall: compile-time guards,
//      runtime verdicts on all 8 modes, and prohibited attribute name filtering.

#include <klimax/psr.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string_view>
#include <vector>

using namespace klimax::psr;

namespace {

// Deterministic Box-Muller standard normal draw using Xoshiro256StarStar.
double next_normal(Xoshiro256StarStar& rng) noexcept {
  const double u1 = std::max(1e-15, rng.next_uniform());
  const double u2 = rng.next_uniform();
  return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
}

// Deterministic RK4 integration of the chaotic Rossler system (a=0.2, b=0.2, c=5.7).
std::vector<double> generate_rossler_x(std::size_t n_samples,
                                       std::size_t burn_in = 400,
                                       double dt = 0.08,
                                       std::size_t stride = 4) {
  double x = 0.1;
  double y = 0.0;
  double z = 0.0;
  auto step = [&](double& rx, double& ry, double& rz) {
    auto deriv = [](double px, double py, double pz, double& dx, double& dy, double& dz) {
      dx = -py - pz;
      dy = px + 0.2 * py;
      dz = 0.2 + pz * (px - 5.7);
    };
    double k1x = 0.0, k1y = 0.0, k1z = 0.0;
    double k2x = 0.0, k2y = 0.0, k2z = 0.0;
    double k3x = 0.0, k3y = 0.0, k3z = 0.0;
    double k4x = 0.0, k4y = 0.0, k4z = 0.0;
    deriv(rx, ry, rz, k1x, k1y, k1z);
    deriv(rx + 0.5 * dt * k1x, ry + 0.5 * dt * k1y, rz + 0.5 * dt * k1z, k2x, k2y, k2z);
    deriv(rx + 0.5 * dt * k2x, ry + 0.5 * dt * k2y, rz + 0.5 * dt * k2z, k3x, k3y, k3z);
    deriv(rx + dt * k3x, ry + dt * k3y, rz + dt * k3z, k4x, k4y, k4z);
    rx += (dt / 6.0) * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
    ry += (dt / 6.0) * (k1y + 2.0 * k2y + 2.0 * k3y + k4y);
    rz += (dt / 6.0) * (k1z + 2.0 * k2z + 2.0 * k3z + k4z);
  };
  for (std::size_t i = 0; i < burn_in; ++i) step(x, y, z);
  std::vector<double> out;
  out.reserve(n_samples);
  for (std::size_t i = 0; i < n_samples; ++i) {
    out.push_back(x);
    for (std::size_t s = 0; s < stride; ++s) step(x, y, z);
  }
  return out;
}

// Classic chaotic Henon map: x_{t+1} = 1 - 1.4 x_t^2 + 0.3 y_t, y_{t+1} = x_t.
std::pair<std::vector<double>, std::vector<double>> generate_henon(std::size_t n_samples,
                                                                   std::size_t burn_in = 100) {
  double x = 0.1;
  double y = 0.1;
  for (std::size_t i = 0; i < burn_in; ++i) {
    const double nx = 1.0 - 1.4 * x * x + 0.3 * y;
    const double ny = x;
    x = nx;
    y = ny;
  }
  std::vector<double> xs;
  std::vector<double> ys;
  xs.reserve(n_samples);
  ys.reserve(n_samples);
  for (std::size_t i = 0; i < n_samples; ++i) {
    xs.push_back(x);
    ys.push_back(y);
    const double nx = 1.0 - 1.4 * x * x + 0.3 * y;
    const double ny = x;
    x = nx;
    y = ny;
  }
  return {xs, ys};
}

// Signed discrete state-space Levy area for 2D channel pair (x, y).
double signed_levy_area(const std::vector<double>& x, const std::vector<double>& y) noexcept {
  const std::size_t n = std::min(x.size(), y.size());
  if (n < 2) return 0.0;
  double mx = 0.0;
  double my = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    mx += x[i];
    my += y[i];
  }
  mx /= static_cast<double>(n);
  my /= static_cast<double>(n);
  double area2 = 0.0;
  for (std::size_t i = 0; i + 1 < n; ++i) {
    const double dx = x[i + 1] - x[i];
    const double dy = y[i + 1] - y[i];
    area2 += (x[i] - mx) * dy - (y[i] - my) * dx;
  }
  return 0.5 * area2;
}

// Third-order increment time-reversal asymmetry <(x_{t+1} - x_t)^3> / sigma_dx^3.
double time_reversal_skew(const std::vector<double>& x) noexcept {
  if (x.size() < 3) return 0.0;
  const std::size_t m = x.size() - 1;
  double s2 = 0.0;
  double s3 = 0.0;
  for (std::size_t t = 0; t < m; ++t) {
    const double dx = x[t + 1] - x[t];
    s2 += dx * dx;
    s3 += dx * dx * dx;
  }
  const double v = s2 / static_cast<double>(m);
  if (v <= 1e-24) return 0.0;
  return (s3 / static_cast<double>(m)) / std::pow(v, 1.5);
}

// Relative squared DFT spectral magnitude error (Schreiber & Schmitz 2000 Eq. 11).
double relative_spectrum_mse(const std::vector<double>& a, const std::vector<double>& b) {
  if (a.size() != b.size() || a.empty()) return 1.0;
  detail::RealDftPlan plan(a.size());
  std::vector<detail::cdouble> sa;
  std::vector<detail::cdouble> sb;
  plan.forward(a, sa);
  plan.forward(b, sb);
  double diff_sq = 0.0;
  double ref_sq = 0.0;
  for (std::size_t k = 0; k < plan.n_bins; ++k) {
    const double ma = std::abs(sa[k]);
    const double mb = std::abs(sb[k]);
    const double d = ma - mb;
    diff_sq += d * d;
    ref_sq += ma * ma;
  }
  return (ref_sq > 1e-24) ? (diff_sq / ref_sq) : 0.0;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  constexpr double kPi = std::numbers::pi;

  // ==========================================================================
  // Section 1: AMI Lag Selection (Fraser & Swinney 1986)
  // ==========================================================================
  {
    // 1.1 Noisy period-20 sinusoid: first local minimum near quarter-period (tau in [4, 6]).
    Xoshiro256StarStar ami_rng(42ULL);
    std::vector<double> sine(400, 0.0);
    for (std::size_t t = 0; t < sine.size(); ++t) {
      sine[t] = std::sin(2.0 * kPi * static_cast<double>(t) / 20.0) + 0.25 * next_normal(ami_rng);
    }
    const auto lag_sin = select_lag_ami(sine, 9, 8);
    s.require("AMI-1: Period-20 sinusoid selects quarter-period first local minimum (tau in [4,6])",
              lag_sin.ami_curve.size() == 10 && lag_sin.optimal_lag >= 4 &&
                  lag_sin.optimal_lag <= 6 &&
                  lag_sin.ami_curve[lag_sin.optimal_lag] < lag_sin.ami_curve[0] &&
                  lag_sin.ami_curve[lag_sin.optimal_lag] <
                      lag_sin.ami_curve[lag_sin.optimal_lag + 1]);

    // 1.2 Chaotic Rossler trajectory finds genuine interior first local minimum.
    const auto rossler = generate_rossler_x(260);
    const auto lag_ros = select_lag_ami(rossler, 12, 8);
    s.require("AMI-2: Chaotic Rossler x(t) finds interior first local minimum",
              lag_ros.ami_curve.size() == 13 && lag_ros.optimal_lag >= 2 &&
                  lag_ros.optimal_lag <= 10 &&
                  lag_ros.ami_curve[lag_ros.optimal_lag] <
                      lag_ros.ami_curve[lag_ros.optimal_lag - 1] &&
                  lag_ros.ami_curve[lag_ros.optimal_lag] <=
                      lag_ros.ami_curve[lag_ros.optimal_lag + 1]);

    // 1.3 Short panel T = 12 with quantile-adaptive binning stays finite & well-behaved.
    std::vector<double> short_panel(12, 0.0);
    for (std::size_t t = 0; t < 12; ++t) {
      short_panel[t] = std::sin(2.0 * kPi * static_cast<double>(t) / 6.0);
    }
    const auto lag_short12 = select_lag_ami(short_panel, 5, 8);
    bool all_nonneg = !lag_short12.ami_curve.empty();
    for (double v : lag_short12.ami_curve) {
      if (!std::isfinite(v) || v < 0.0) all_nonneg = false;
    }
    s.require("AMI-3: Short panel (T=12) quantile-adaptive AMI is finite, non-negative, valid lag",
              all_nonneg && lag_short12.optimal_lag >= 1 && lag_short12.optimal_lag <= 5);

    // 1.4 Monotonically decreasing AMI (strict linear ramp) falls back to lag 1.
    std::vector<double> ramp(80, 0.0);
    for (std::size_t t = 0; t < ramp.size(); ++t) ramp[t] = static_cast<double>(t);
    const auto lag_ramp = select_lag_ami(ramp, 5, 8);
    s.require("AMI-4: Monotone ramp falls back cleanly to optimal_lag == 1",
              lag_ramp.optimal_lag == 1 && lag_ramp.ami_curve.size() == 6);

    // 1.5 Too-short series (T = 6 < 8) falls back cleanly to lag 1 with empty curve.
    const auto lag_tiny = select_lag_ami({1.0, 2.0, 3.0, 2.0, 1.0, 0.0}, 5, 8);
    s.require("AMI-5: Short series (T < 8) returns fallback optimal_lag == 1 and empty curve",
              lag_tiny.optimal_lag == 1 && lag_tiny.ami_curve.empty());

    // 1.6 Constant series has zero AMI across all lags and fallback lag 1.
    const auto lag_const = select_lag_ami(std::vector<double>(30, 4.2), 5, 8);
    double max_const_ami = 0.0;
    for (double v : lag_const.ami_curve) max_const_ami = std::max(max_const_ami, std::fabs(v));
    s.check("AMI-6: Constant series produces exact zero AMI across lags", max_const_ami, 1e-15);

    // 1.7 NaN input returns safe fallback lag 1.
    std::vector<double> nan_s(20, 1.0);
    nan_s[7] = std::numeric_limits<double>::quiet_NaN();
    const auto lag_nan = select_lag_ami(nan_s, 5, 8);
    s.require("AMI-7: NaN input returns safe fallback optimal_lag == 1",
              lag_nan.optimal_lag == 1 && lag_nan.ami_curve.empty());
  }

  // ==========================================================================
  // Section 2: Cao E1/E2 & Kennel-Brown-Abarbanel FNN Dimension Selection
  // ==========================================================================
  {
    // 2.1 Sinusoid with quarter-period lag unfolds completely in 2D.
    std::vector<double> sine(200, 0.0);
    for (std::size_t t = 0; t < sine.size(); ++t) {
      sine[t] = std::sin(2.0 * kPi * static_cast<double>(t) / 20.0);
    }
    const auto dim_sin = select_dim_cao_fnn(sine, 5, 5);
    s.require("DIM-1: Sinusoid unfolds at m=2 with FNN(1) > 0.2 and FNN(2) < 0.05",
              dim_sin.optimal_dim == 2 && dim_sin.fnn_fraction.size() == 5 &&
                  dim_sin.fnn_fraction[0] > 0.20 && dim_sin.fnn_fraction[1] < 0.05);
    s.require("DIM-2: Sinusoid Cao E2(1) deviates strongly from 1 (deterministic signal)",
              dim_sin.e2.size() == 5 && std::fabs(dim_sin.e2[0] - 1.0) > 0.20);

    // 2.2 Chaotic Henon map (2D attractor) unfolds cleanly at m in [2, 3].
    const auto [henon_x, henon_y] = generate_henon(250);
    (void)henon_y;
    const auto dim_henon = select_dim_cao_fnn(henon_x, 1, 5);
    s.require("DIM-3: Chaotic Henon map selects optimal_dim in {2, 3} with low FNN",
              dim_henon.optimal_dim >= 2 && dim_henon.optimal_dim <= 3 &&
                  dim_henon.fnn_fraction[0] > 0.25 &&
                  dim_henon.fnn_fraction[dim_henon.optimal_dim - 1] < 0.05);
    s.require("DIM-4: Chaotic Henon Cao E2(1) < 0.70 confirms determinism",
              dim_henon.e2[0] < 0.70);

    // 2.3 Chaotic Rossler x(t) unfolds at low dimension m in [2, 4] with E2(1) < 0.6.
    const auto rossler = generate_rossler_x(260);
    const auto lag_r = select_lag_ami(rossler, 10, 8);
    const auto dim_ros = select_dim_cao_fnn(rossler, lag_r.optimal_lag, 5);
    s.require("DIM-5: Chaotic Rossler unfolds at low dim in [2, 4] with low FNN and E2(1) < 0.6",
              dim_ros.optimal_dim >= 2 && dim_ros.optimal_dim <= 4 &&
                  dim_ros.fnn_fraction[dim_ros.optimal_dim - 1] < 0.05 &&
                  dim_ros.e2[0] < 0.60);

    // 2.4 i.i.d. white noise: E2(m) stays near 1.0 across m and FNN stays high!
    Xoshiro256StarStar rng(0x1122334455667788ULL);
    std::vector<double> noise(240, 0.0);
    for (double& v : noise) v = next_normal(rng);
    const auto dim_noise = select_dim_cao_fnn(noise, 1, 5);
    double max_e2_dev = 0.0;
    for (double e2v : dim_noise.e2) max_e2_dev = std::max(max_e2_dev, std::fabs(e2v - 1.0));
    s.require("DIM-6: i.i.d. white noise has Cao E2(m) ~ 1.0 across all m (|E2 - 1| < 0.22)",
              dim_noise.e2.size() == 5 && max_e2_dev < 0.22);
    double min_noise_fnn = 1.0;
    for (double fv : dim_noise.fnn_fraction) min_noise_fnn = std::min(min_noise_fnn, fv);
    s.require("DIM-7: i.i.d. white noise FNN never drops below 0.10 and exceeds chaotic Henon FNN",
              min_noise_fnn > 0.10 &&
                  dim_noise.fnn_fraction[1] > 0.30 &&
                  dim_noise.fnn_fraction[2] > dim_henon.fnn_fraction[2] + 0.15);

    // 2.5 Degenerate / constant / NaN inputs return safe optimal_dim == 1.
    const auto dim_const = select_dim_cao_fnn(std::vector<double>(40, 3.0), 1, 5);
    const auto dim_short = select_dim_cao_fnn({1.0, 2.0, 3.0}, 1, 5);
    s.require("DIM-8: Constant and short inputs return safe optimal_dim == 1",
              dim_const.optimal_dim == 1 && dim_short.optimal_dim == 1);
  }

  // ==========================================================================
  // Section 3: Multivariate Takens Embedding & Causal Standardization
  // ==========================================================================
  {
    std::vector<double> c0(15);
    std::vector<double> c1(15);
    std::vector<double> c2(15);
    for (std::size_t t = 0; t < 15; ++t) {
      c0[t] = 10.0 + static_cast<double>(t);
      c1[t] = 100.0 + 2.0 * static_cast<double>(t);
      c2[t] = -5.0 - static_cast<double>(t);
    }
    const auto phi = multivariate_takens_embed({c0, c1, c2}, {2, 3, 1}, {1, 2, 1});
    // max_offset = max((2-1)*1, (3-1)*2, (1-1)*1) = 4; n_points = 15 - 4 = 11; dim = 6.
    s.require("EMB-1: Multivariate Takens shape exact (n_points=11, dim=6, time_offset=4)",
              phi.n_points == 11 && phi.dim == 6 && phi.time_offset == 4 &&
                  phi.points.size() == 66);

    // Verify exact causal entries for row k=3 (time index tk = 4 + 3 = 7):
    // [c0(7), c0(6), c1(7), c1(5), c1(3), c2(7)]
    const double coord_err =
        std::fabs(phi.at(3, 0) - c0[7]) + std::fabs(phi.at(3, 1) - c0[6]) +
        std::fabs(phi.at(3, 2) - c1[7]) + std::fabs(phi.at(3, 3) - c1[5]) +
        std::fabs(phi.at(3, 4) - c1[3]) + std::fabs(phi.at(3, 5) - c2[7]);
    s.check("EMB-2: Multivariate Takens row entries match exact causal delayed coordinates",
            coord_err, 1e-15);

    // Strict causality: mutating future entries t > 7 leaves rows 0..3 bit-identical.
    auto c0_mut = c0;
    auto c1_mut = c1;
    c0_mut[8] = 99999.0;
    c1_mut[12] = -88888.0;
    const auto phi_mut = multivariate_takens_embed({c0_mut, c1_mut, c2}, {2, 3, 1}, {1, 2, 1});
    double causal_diff = 0.0;
    for (std::size_t k = 0; k <= 3; ++k) {
      for (std::size_t col = 0; col < phi.dim; ++col) {
        causal_diff = std::max(causal_diff, std::fabs(phi.at(k, col) - phi_mut.at(k, col)));
      }
    }
    s.check("EMB-3: Mutating future t > tk leaves causal rows [0..k] bit-for-bit identical",
            causal_diff, 0.0);

    // Short trajectory (T <= time_offset) returns n_points == 0 gracefully.
    const auto phi_short =
        multivariate_takens_embed({{1.0, 2.0, 3.0}, {4.0, 5.0, 6.0}}, {2, 3}, {1, 2});
    s.require("EMB-4: Insufficient trajectory length returns n_points == 0 cleanly",
              phi_short.n_points == 0 && phi_short.points.empty());

    // Invalid inputs (ragged channels, tau == 0, NaN) return empty manifold cleanly.
    const auto phi_bad1 = multivariate_takens_embed({{1.0, 2.0}, {1.0}}, {1, 1}, {1, 1});
    const auto phi_bad2 = multivariate_takens_embed({c0}, {2}, {0});
    s.require("EMB-5: Ragged channels and tau=0 return empty ShadowManifold",
              phi_bad1.n_points == 0 && phi_bad2.n_points == 0);

    // Causal standardization (mean/std): exact zero mean, unit std on [0, fit_end), causal.
    std::vector<double> ch_a = {2.0, 4.0, 6.0, 8.0, 10.0, 100.0, 200.0};
    auto ch_a_future_mut = ch_a;
    ch_a_future_mut[5] = -5000.0;
    ch_a_future_mut[6] = 9000.0;
    const auto std_orig = standardize_channels_causal({ch_a}, 5, false);
    const auto std_mut = standardize_channels_causal({ch_a_future_mut}, 5, false);
    double fit_mean = 0.0;
    double fit_var = 0.0;
    double prefix_diff = 0.0;
    for (std::size_t t = 0; t < 5; ++t) {
      fit_mean += std_orig[0][t];
      prefix_diff = std::max(prefix_diff, std::fabs(std_orig[0][t] - std_mut[0][t]));
    }
    fit_mean /= 5.0;
    for (std::size_t t = 0; t < 5; ++t) {
      fit_var += (std_orig[0][t] - fit_mean) * (std_orig[0][t] - fit_mean);
    }
    fit_var /= 5.0;
    s.check("EMB-6: Causal mean/std fit window has exact zero mean & unit variance",
            std::fabs(fit_mean) + std::fabs(fit_var - 1.0), 1e-13);
    s.check("EMB-7: Causal standardization prefix [0, fit_end) is invariant to future shocks",
            prefix_diff, 0.0);

    // Robust median/MAD mode + constant channel handling.
    std::vector<double> ch_out = {1.0, 2.0, 3.0, 4.0, 5.0, 500.0, 1000.0};
    std::vector<double> ch_const(7, 7.5);
    const auto std_mad = standardize_channels_causal({ch_out, ch_const}, 5, true);
    // Median of {1,2,3,4,5} is 3.0; MAD is 1.0; scaled MAD = 1.4826.
    s.check("EMB-8: Robust MAD causal standardization centers exact median and scales by 1.4826*MAD",
            std::fabs(std_mad[0][2]) + std::fabs(std_mad[0][3] - 1.0 / 1.4826) +
                std::fabs(std_mad[1][0]),
            1e-12);
  }

  // ==========================================================================
  // Section 4: Recurrence Quantification Analysis (RQA, Marwan et al. 2007)
  // ==========================================================================
  {
    // 4.1 Periodic orbit (2D sine embedding) -> high DET, valid bounds, exact DIV = 1/L_max.
    std::vector<double> sine(140, 0.0);
    for (std::size_t t = 0; t < sine.size(); ++t) {
      sine[t] = std::sin(2.0 * kPi * static_cast<double>(t) / 20.0);
    }
    const auto phi_per = takens_embed(sine, 2, 5);
    const auto rqa_per = compute_rqa(phi_per, 0.15, 2, 2);
    s.require("RQA-1: Periodic orbit RQA invariants (0<=RR,DET,LAM<=1, DET > 0.85, L_max >= 5)",
              rqa_per.epsilon >= 0.0 && rqa_per.recurrence_rate >= 0.12 &&
                  rqa_per.recurrence_rate <= 0.25 && rqa_per.determinism > 0.85 &&
                  rqa_per.determinism <= 1.0 && rqa_per.laminarity >= 0.0 &&
                  rqa_per.laminarity <= 1.0 && rqa_per.max_diag >= 5.0 &&
                  rqa_per.diag_entropy >= 0.0);
    s.check("RQA-2: Exact DIV == 1 / L_max identity",
            std::fabs(rqa_per.divergence - 1.0 / rqa_per.max_diag), 1e-15);

    // 4.2 i.i.d. 2D vector white noise (free of Takens coordinate overlap) -> low DET & LAM.
    Xoshiro256StarStar rng(0xabcdef0123456789ULL);
    std::vector<double> wn0(140, 0.0);
    std::vector<double> wn1(140, 0.0);
    for (std::size_t t = 0; t < 140; ++t) {
      wn0[t] = next_normal(rng);
      wn1[t] = next_normal(rng);
    }
    const auto phi_wn = multivariate_takens_embed({wn0, wn1}, {1, 1}, {1, 1});
    const auto rqa_wn = compute_rqa(phi_wn, 0.15, 2, 2);
    s.require("RQA-3: White noise RQA has RR near target 0.15 and bounded DET, LAM in [0, 1]",
              std::fabs(rqa_wn.recurrence_rate - 0.15) < 0.02 && rqa_wn.determinism >= 0.0 &&
                  rqa_wn.determinism <= 1.0 && rqa_wn.laminarity >= 0.0 &&
                  rqa_wn.laminarity <= 1.0);
    s.require("RQA-4: Periodic orbit DET exceeds white noise DET by > 0.50",
              rqa_per.determinism > rqa_wn.determinism + 0.50);

    // 4.3 Bistable / sticky regime-switching trajectory (2 wells, 30-step dwells) -> high LAM & TT.
    std::vector<double> sticky(120, 0.0);
    for (std::size_t t = 0; t < 120; ++t) {
      const double regime = ((t / 30) % 2 == 0) ? -1.0 : 1.0;
      sticky[t] = regime + 0.04 * next_normal(rng);
    }
    const auto phi_sticky = takens_embed(sticky, 2, 1);
    const auto rqa_sticky = compute_rqa(phi_sticky, 0.40, 2, 2);
    s.require("RQA-5: Bistable sticky trajectory exhibits high LAM (> 0.90) and TT (> 5.0)",
              rqa_sticky.laminarity > 0.90 && rqa_sticky.trapping_time > 5.0 &&
                  rqa_sticky.max_vert >= 20.0 &&
                  rqa_sticky.laminarity > rqa_wn.laminarity + 0.50 &&
                  rqa_sticky.trapping_time > rqa_wn.trapping_time + 3.0);

    // 4.4 Chaotic Henon map has higher DET than white noise and positive entropy.
    const auto [hx, hy] = generate_henon(140);
    const auto rqa_henon =
        compute_rqa(multivariate_takens_embed({hx, hy}, {1, 1}, {1, 1}), 0.15, 2, 2);
    s.require("RQA-6: Chaotic Henon has higher DET than white noise and positive ENTR",
              rqa_henon.determinism > rqa_wn.determinism + 0.25 && rqa_henon.diag_entropy > 0.0 &&
                  rqa_henon.divergence > 0.0);

    // 4.5 Exact scale invariance of fixed-RR RQA (scaling manifold by 100x scales eps by 100x).
    ShadowManifold phi_scaled = phi_per;
    for (double& v : phi_scaled.points) v *= 100.0;
    const auto rqa_scaled = compute_rqa(phi_scaled, 0.15, 2, 2);
    s.check("RQA-7: Fixed-RR RQA is strictly scale-invariant across 100x rescaling",
            std::fabs(rqa_scaled.epsilon - 100.0 * rqa_per.epsilon) /
                    std::max(1.0, rqa_scaled.epsilon) +
                std::fabs(rqa_scaled.determinism - rqa_per.determinism) +
                std::fabs(rqa_scaled.laminarity - rqa_per.laminarity) +
                std::fabs(rqa_scaled.diag_entropy - rqa_per.diag_entropy),
            1e-11);

    // 4.6 Invalid RR targets / empty manifold return finite zeros.
    const auto rqa_bad1 = compute_rqa(ShadowManifold{}, 0.15);
    const auto rqa_bad2 = compute_rqa(phi_per, 1.5);
    s.require("RQA-8: Empty manifold and invalid rr_target return safe zeros",
              rqa_bad1.recurrence_rate == 0.0 && rqa_bad2.recurrence_rate == 0.0);
  }

  // ==========================================================================
  // Section 5: Rosenstein FTLE & Local Intrinsic Dimension Ratio
  // ==========================================================================
  {
    // 5.1 Chaotic logistic map (r = 3.99, theoretical lambda ~ ln 2 ~ 0.69) -> positive FTLE.
    std::vector<double> logistic(240, 0.0);
    double xl = 0.271828;
    for (std::size_t i = 0; i < 80; ++i) xl = 3.99 * xl * (1.0 - xl);
    for (std::size_t i = 0; i < logistic.size(); ++i) {
      logistic[i] = xl;
      xl = 3.99 * xl * (1.0 - xl);
    }
    const auto div_log = compute_rosenstein_ftle(takens_embed(logistic, 2, 1), 2, 3);
    s.require("FTLE-1: Chaotic logistic map yields strictly positive FTLE (> 0.25)",
              div_log.ftle > 0.25 && div_log.valid_pairs > 150 && div_log.mean_neighbor_dist > 0.0);

    // 5.2 Chaotic Henon map (theoretical lambda ~ 0.42) -> positive FTLE.
    const auto [hx, hy] = generate_henon(260);
    (void)hy;
    const auto div_hen = compute_rosenstein_ftle(takens_embed(hx, 2, 1), 2, 3);
    s.require("FTLE-2: Chaotic Henon map yields strictly positive FTLE (> 0.15)",
              div_hen.ftle > 0.15 && div_hen.valid_pairs > 150);

    // 5.3 Quasi-periodic circle rotation (isometry) -> near-zero FTLE.
    std::vector<double> qpx(200, 0.0);
    std::vector<double> qpy(200, 0.0);
    const double omega = std::sqrt(2.0);
    for (std::size_t t = 0; t < 200; ++t) {
      qpx[t] = std::cos(omega * static_cast<double>(t));
      qpy[t] = std::sin(omega * static_cast<double>(t));
    }
    const auto phi_qp = multivariate_takens_embed({qpx, qpy}, {1, 1}, {1, 1});
    const auto div_qp = compute_rosenstein_ftle(phi_qp, 2, 3);
    s.check("FTLE-3: Rigid circle rotation has exact zero divergence exponent",
            std::fabs(div_qp.ftle), 1e-10);

    // 5.4 Exact periodic discrete orbit (duplicate points) -> near-zero finite FTLE.
    std::vector<double> per(120, 0.0);
    for (std::size_t t = 0; t < 120; ++t) {
      per[t] = std::sin(2.0 * kPi * static_cast<double>(t) / 20.0);
    }
    const auto div_per = compute_rosenstein_ftle(takens_embed(per, 2, 5), 2, 3);
    s.require("FTLE-4: Exact periodic orbit has near-zero finite FTLE (|ftle| < 0.05)",
              std::isfinite(div_per.ftle) && std::fabs(div_per.ftle) < 0.05 &&
                  div_log.ftle > div_per.ftle + 0.25);

    // 5.5 Stationary trajectory has local_dim_ratio close to 1.0.
    s.require("FTLE-5: Stationary chaotic Henon has balanced local_dim_ratio in [0.6, 1.5]",
              div_hen.local_dim_ratio >= 0.60 && div_hen.local_dim_ratio <= 1.50);

    // 5.6 Dimensional collapse (3D cloud -> 1D slow line in trailing third) -> local_dim_ratio < 0.65.
    Xoshiro256StarStar rng(0x55aa55aa12345678ULL);
    ShadowManifold collapse;
    collapse.n_points = 180;
    collapse.dim = 3;
    collapse.points.resize(180 * 3);
    for (std::size_t t = 0; t < 180; ++t) {
      const double u = next_normal(rng);
      const double s_perp = (t < 120) ? 1.0 : 0.005;
      collapse.points[t * 3 + 0] = u;
      collapse.points[t * 3 + 1] = s_perp * next_normal(rng);
      collapse.points[t * 3 + 2] = s_perp * next_normal(rng);
    }
    const auto div_col = compute_rosenstein_ftle(collapse, 1, 3);
    s.require("FTLE-6: Dimensional collapse (3D -> 1D) yields local_dim_ratio < 0.65",
              div_col.local_dim_ratio > 0.0 && div_col.local_dim_ratio < 0.65);

    // 5.7 Too-short manifold returns valid_pairs == 0 and finite defaults.
    const auto div_tiny = compute_rosenstein_ftle(takens_embed({1.0, 2.0, 3.0}, 1, 1), 1, 3);
    s.require("FTLE-7: Too-short manifold returns valid_pairs == 0 and finite ftle == 0",
              div_tiny.valid_pairs == 0 && div_tiny.ftle == 0.0);
  }

  // ==========================================================================
  // Section 6: Sugihara et al. (2012) Convergent Cross Mapping (CCM)
  // ==========================================================================
  {
    // 6.1 Unidirectional coupled nonlinear logistic system: X -> Y (Sugihara 2012 Fig. 1).
    //     X_{t+1} = X_t (3.8 - 3.8 X_t)
    //     Y_{t+1} = Y_t (3.5 - 3.5 Y_t - 0.15 X_t)
    //     Because X forces Y, M_Y reconstructs X (compute_ccm_pair(y, x) is HIGH & convergent),
    //     whereas M_X does NOT reconstruct Y (compute_ccm_pair(x, y) is LOW & non-convergent).
    const std::size_t n_ccm = 240;
    double x = 0.4;
    double y = 0.2;
    for (std::size_t i = 0; i < 100; ++i) {
      const double nx = x * (3.8 - 3.8 * x);
      const double ny = y * (3.5 - 3.5 * y - 0.15 * x);
      x = nx;
      y = ny;
    }
    std::vector<double> xs(n_ccm, 0.0);
    std::vector<double> ys(n_ccm, 0.0);
    for (std::size_t i = 0; i < n_ccm; ++i) {
      xs[i] = x;
      ys[i] = y;
      const double nx = x * (3.8 - 3.8 * x);
      const double ny = y * (3.5 - 3.5 * y - 0.15 * x);
      x = nx;
      y = ny;
    }

    const auto y_xmap_x = compute_ccm_pair(ys, xs, 3, 1);  // tests X -> Y
    const auto x_xmap_y = compute_ccm_pair(xs, ys, 3, 1);  // tests Y -> X (false direction)

    s.require("CCM-1: Unidirectional X->Y yields high skill rho(X_hat | M_Y) > 0.65 and convergent",
              y_xmap_x.rho_max_lib > 0.65 && y_xmap_x.convergence_slope > 0.10 &&
                  y_xmap_x.convergent);
    s.require("CCM-2: False reverse direction rho(Y_hat | M_X) stays low (< 0.25) and non-convergent",
              x_xmap_y.rho_max_lib < 0.25 && !x_xmap_y.convergent);
    s.require("CCM-3: Clear directional CCM asymmetry rho(Y->X) > rho(X->Y) + 0.40",
              y_xmap_x.rho_max_lib > x_xmap_y.rho_max_lib + 0.40);

    // 6.2 Bidirectional coupled nonlinear logistic system (X <-> Y).
    double bx = 0.35;
    double by = 0.55;
    for (std::size_t i = 0; i < 100; ++i) {
      const double nx = bx * (3.8 - 3.8 * bx - 0.08 * by);
      const double ny = by * (3.5 - 3.5 * by - 0.15 * bx);
      bx = nx;
      by = ny;
    }
    std::vector<double> bxs(n_ccm, 0.0);
    std::vector<double> bys(n_ccm, 0.0);
    for (std::size_t i = 0; i < n_ccm; ++i) {
      bxs[i] = bx;
      bys[i] = by;
      const double nx = bx * (3.8 - 3.8 * bx - 0.08 * by);
      const double ny = by * (3.5 - 3.5 * by - 0.15 * bx);
      bx = nx;
      by = ny;
    }
    const auto bi_yx = compute_ccm_pair(bys, bxs, 3, 1);
    const auto bi_xy = compute_ccm_pair(bxs, bys, 3, 1);
    s.require("CCM-4: Bidirectional X<->Y achieves high convergent skill in both directions",
              bi_yx.rho_max_lib > 0.50 && bi_xy.rho_max_lib > 0.50 &&
                  bi_yx.convergence_slope > 0.05 && bi_xy.convergence_slope > 0.05);

    // 6.3 Independent chaotic logistic system Z (uncoupled null).
    double z = 0.618;
    for (std::size_t i = 0; i < 100; ++i) z = z * (3.9 - 3.9 * z);
    std::vector<double> zs(n_ccm, 0.0);
    for (std::size_t i = 0; i < n_ccm; ++i) {
      zs[i] = z;
      z = z * (3.9 - 3.9 * z);
    }
    const auto z_xmap_x = compute_ccm_pair(zs, xs, 3, 1);
    s.require("CCM-5: Uncoupled chaotic system Z yields near-zero non-convergent CCM skill",
              std::fabs(z_xmap_x.rho_max_lib) < 0.25 && !z_xmap_x.convergent);

    // 6.4 Full 3x3 CCM matrix on (X, Y, Z) with X -> Y and Z independent.
    const auto mat = compute_ccm_matrix({xs, ys, zs}, 3, 1);
    double off_rho_check = 0.0;
    double off_slope_check = 0.0;
    for (std::size_t i = 0; i < 3; ++i) {
      for (std::size_t j = 0; j < 3; ++j) {
        if (i == j) continue;
        off_rho_check += mat.rho_max[i * 3 + j];
        off_slope_check += mat.conv_slope[i * 3 + j];
      }
    }
    off_rho_check /= 6.0;
    off_slope_check /= 6.0;
    s.require("CCM-6: 3x3 CCM matrix has unit diagonal and identifies dominant (Y xmap X) entry",
              mat.n_channels == 3 && mat.rho_max[0] == 1.0 && mat.rho_max[4] == 1.0 &&
                  mat.rho_max[8] == 1.0 && mat.rho_max[1 * 3 + 0] > 0.65 &&
                  mat.rho_max[1 * 3 + 0] > mat.rho_max[0 * 3 + 1] + 0.40 &&
                  mat.rho_max[1 * 3 + 0] > mat.rho_max[2 * 3 + 0] + 0.40);
    s.check("CCM-7: CCM matrix mean_offdiag_rho and mean_offdiag_slope match exact off-diagonal means",
            std::fabs(mat.mean_offdiag_rho - off_rho_check) +
                std::fabs(mat.mean_offdiag_slope - off_slope_check),
            1e-14);

    // 6.5 Deterministic bit-exact reproducibility & short/invalid safety.
    const auto y_xmap_x_2 = compute_ccm_pair(ys, xs, 3, 1);
    const auto bad_ccm = compute_ccm_pair({1.0, 2.0, 3.0}, {1.0, 2.0, 3.0}, 3, 1);
    s.require("CCM-8: CCM is bit-exact deterministic and handles short series safely",
              y_xmap_x.rho_max_lib == y_xmap_x_2.rho_max_lib &&
                  y_xmap_x.rho_min_lib == y_xmap_x_2.rho_min_lib && !bad_ccm.convergent &&
                  bad_ccm.rho_max_lib == 0.0);
  }

  // ==========================================================================
  // Section 7: Multivariate Prichard-Theiler IAAFT & Block Time-Reversal
  // ==========================================================================
  {
    // 7.1 Broadband correlated 2-channel signal (T=256 exact DFT + T=1024 radix-2 FFT).
    Xoshiro256StarStar rng(0x778899aabbccddeeULL);
    const std::size_t t_even = 256;
    std::vector<double> lin_x(t_even, 0.0);
    std::vector<double> lin_y(t_even, 0.0);
    for (std::size_t t = 0; t < t_even; ++t) {
      const double e1 = next_normal(rng);
      const double e2 = next_normal(rng);
      lin_x[t] = e1;
      lin_y[t] = 0.70 * e1 + 0.70 * e2;
    }
    const double orig_lin_corr = detail::pearson_corr(lin_x, lin_y);
    const auto surrs_lin = generate_multivariate_iaaft({lin_x, lin_y}, 8, 42ULL, 80);
    s.require("IAAFT-1: Generates requested surrogate count and exact shape (8 x 2 x 256)",
              surrs_lin.size() == 8 && surrs_lin[0].size() == 2 && surrs_lin[0][0].size() == t_even);

    // Exact sorted marginal preservation (machine precision) across all surrogates and channels.
    std::vector<double> sorted_lx = lin_x;
    std::vector<double> sorted_ly = lin_y;
    std::sort(sorted_lx.begin(), sorted_lx.end());
    std::sort(sorted_ly.begin(), sorted_ly.end());
    double max_marg_err = 0.0;
    double max_spec_mse = 0.0;
    double max_corr_err = 0.0;
    for (const auto& surr : surrs_lin) {
      auto sx = surr[0];
      auto sy = surr[1];
      std::sort(sx.begin(), sx.end());
      std::sort(sy.begin(), sy.end());
      for (std::size_t t = 0; t < t_even; ++t) {
        max_marg_err = std::max(max_marg_err, std::fabs(sx[t] - sorted_lx[t]));
        max_marg_err = std::max(max_marg_err, std::fabs(sy[t] - sorted_ly[t]));
      }
      max_spec_mse = std::max(max_spec_mse, relative_spectrum_mse(lin_x, surr[0]));
      max_spec_mse = std::max(max_spec_mse, relative_spectrum_mse(lin_y, surr[1]));
      const double sc = detail::pearson_corr(surr[0], surr[1]);
      max_corr_err = std::max(max_corr_err, std::fabs(sc - orig_lin_corr));
    }
    s.check("IAAFT-2: Multivariate IAAFT preserves exact sorted marginals to machine precision",
            max_marg_err, 1e-14);
    s.check("IAAFT-3: Multivariate IAAFT preserves power spectrum magnitude MSE (< 1e-3)",
            max_spec_mse, 1e-3);
    s.check("IAAFT-4: Multivariate IAAFT preserves linear cross-channel correlation (< 0.01)",
            max_corr_err, 0.01);

    // 7.1b Radix-2 FFT path (T = 1024 > 512): tight spectral MSE (< 1e-4) & correlation (< 0.005).
    const std::size_t t_fft = 1024;
    std::vector<double> fx(t_fft, 0.0);
    std::vector<double> fy(t_fft, 0.0);
    for (std::size_t t = 0; t < t_fft; ++t) {
      const double e1 = next_normal(rng);
      const double e2 = next_normal(rng);
      fx[t] = e1;
      fy[t] = 0.70 * e1 + 0.70 * e2;
    }
    const auto surrs_fft = generate_multivariate_iaaft({fx, fy}, 2, 77ULL, 60);
    const double fft_spec_mse =
        std::max(relative_spectrum_mse(fx, surrs_fft[0][0]),
                 relative_spectrum_mse(fy, surrs_fft[0][1]));
    const double fft_corr_err =
        std::fabs(detail::pearson_corr(surrs_fft[0][0], surrs_fft[0][1]) -
                  detail::pearson_corr(fx, fy));
    s.check("IAAFT-4b: Radix-2 FFT path (T=1024) achieves ultra-low spectral MSE (< 1e-4) and corr err",
            fft_spec_mse + 0.01 * fft_corr_err, 1e-4);

    // 7.2 Arbitrary non-power-of-two odd length (T = 97) with orthogonal cubic Hermite coupling:
    //     y_t = 0.4 x_t + 0.5 (x_t^3 - 3 x_t) + 0.1 eps_t.
    //     IAAFT preserves marginals & linear corr while DESTROYING nonlinear cubic coupling!
    const std::size_t t_odd = 97;
    std::vector<double> nl_x(t_odd, 0.0);
    std::vector<double> nl_y(t_odd, 0.0);
    for (std::size_t t = 0; t < t_odd; ++t) {
      nl_x[t] = std::sin(2.0 * kPi * 3.0 * static_cast<double>(t) / static_cast<double>(t_odd)) +
                0.7 * std::cos(2.0 * kPi * 7.0 * static_cast<double>(t) /
                               static_cast<double>(t_odd)) +
                0.5 * next_normal(rng);
    }
    double mx = 0.0;
    for (double v : nl_x) mx += v;
    mx /= static_cast<double>(t_odd);
    for (double& v : nl_x) v -= mx;
    double vx = 0.0;
    for (double v : nl_x) vx += v * v;
    const double sd_x = std::sqrt(vx / static_cast<double>(t_odd));
    for (double& v : nl_x) v /= sd_x;
    for (std::size_t t = 0; t < t_odd; ++t) {
      const double h3 = nl_x[t] * nl_x[t] * nl_x[t] - 3.0 * nl_x[t];
      nl_y[t] = 0.4 * nl_x[t] + 0.5 * h3 + 0.10 * next_normal(rng);
    }

    auto cubic_coupling = [](const std::vector<double>& a, const std::vector<double>& b) {
      std::vector<double> h3(a.size(), 0.0);
      for (std::size_t i = 0; i < a.size(); ++i) h3[i] = a[i] * a[i] * a[i] - 3.0 * a[i];
      return std::fabs(detail::pearson_corr(h3, b));
    };

    const double orig_cubic = cubic_coupling(nl_x, nl_y);
    const double orig_nl_lin_corr = detail::pearson_corr(nl_x, nl_y);
    const auto surrs_nl = generate_multivariate_iaaft({nl_x, nl_y}, 16, 1337ULL, 60);
    double mean_surr_cubic = 0.0;
    double mean_surr_lin_corr = 0.0;
    for (const auto& surr : surrs_nl) {
      mean_surr_cubic += cubic_coupling(surr[0], surr[1]);
      mean_surr_lin_corr += detail::pearson_corr(surr[0], surr[1]);
    }
    mean_surr_cubic /= static_cast<double>(surrs_nl.size());
    mean_surr_lin_corr /= static_cast<double>(surrs_nl.size());

    s.require("IAAFT-5: Non-power-of-2 (T=97) IAAFT destroys nonlinear cubic coupling (orig > 0.80, surr < 0.25)",
              orig_cubic > 0.80 && mean_surr_cubic < 0.25 && orig_cubic > mean_surr_cubic + 0.55);
    s.check("IAAFT-6: Non-power-of-2 (T=97) IAAFT preserves linear cross-channel correlation",
            std::fabs(mean_surr_lin_corr - orig_nl_lin_corr), 0.08);

    // 7.3 Asymmetric sawtooth signal: IAAFT destroys 3rd-order time-reversal asymmetry.
    const std::size_t t_saw = 120;
    std::vector<double> saw(t_saw, 0.0);
    for (std::size_t t = 0; t < t_saw; ++t) {
      const double phase = static_cast<double>(t % 12) / 11.0;
      saw[t] = (phase < 0.85) ? (phase / 0.85) : (1.0 - (phase - 0.85) / 0.15);
    }
    const double orig_tasym = std::fabs(time_reversal_skew(saw));
    const auto surrs_saw = generate_multivariate_iaaft({saw}, 12, 999ULL, 50);
    double mean_surr_tasym = 0.0;
    for (const auto& surr : surrs_saw) mean_surr_tasym += std::fabs(time_reversal_skew(surr[0]));
    mean_surr_tasym /= static_cast<double>(surrs_saw.size());
    s.require("IAAFT-7: IAAFT destroys 3rd-order time-reversal asymmetry on asymmetric sawtooth",
              orig_tasym > 1.5 && mean_surr_tasym < 0.5 * orig_tasym);

    // 7.4 Deterministic PRNG reproducibility.
    const auto surrs_rep = generate_multivariate_iaaft({lin_x, lin_y}, 3, 42ULL, 80);
    double rep_diff = 0.0;
    for (std::size_t s_idx = 0; s_idx < 3; ++s_idx) {
      for (std::size_t c = 0; c < 2; ++c) {
        for (std::size_t t = 0; t < t_even; ++t) {
          rep_diff = std::max(rep_diff, std::fabs(surrs_rep[s_idx][c][t] - surrs_lin[s_idx][c][t]));
        }
      }
    }
    s.check("IAAFT-8: Multivariate IAAFT is bit-exact deterministic for identical seed",
            rep_diff, 0.0);

    // 7.5 Block time-reversed surrogates: surrogate 0 is exact full time reversal & negates Levy area.
    std::vector<double> rot_x(100, 0.0);
    std::vector<double> rot_y(100, 0.0);
    for (std::size_t t = 0; t < 100; ++t) {
      const double ang = 2.0 * kPi * static_cast<double>(t) / 25.0;
      const double rad = 1.0 + 0.01 * static_cast<double>(t);
      rot_x[t] = rad * std::cos(ang);
      rot_y[t] = rad * std::sin(ang);
    }
    const double levy_orig = signed_levy_area(rot_x, rot_y);
    const auto trev = generate_block_time_reversed({rot_x, rot_y}, 20, 6, 2026ULL);
    const double levy_rev0 = signed_levy_area(trev[0][0], trev[0][1]);
    s.check("IAAFT-9: Block time-reversed surrogate[0] strictly negates signed Levy area",
            std::fabs(levy_rev0 + levy_orig), 1e-11);

    // Verify circular-shifted block-reversed controls preserve exact marginals and lag-0 correlation.
    const double rot_corr = detail::pearson_corr(rot_x, rot_y);
    double max_trev_corr_err = 0.0;
    double max_trev_marg_err = 0.0;
    auto sorted_rx = rot_x;
    std::sort(sorted_rx.begin(), sorted_rx.end());
    for (std::size_t k = 1; k < trev.size(); ++k) {
      max_trev_corr_err =
          std::max(max_trev_corr_err, std::fabs(detail::pearson_corr(trev[k][0], trev[k][1]) - rot_corr));
      auto sx = trev[k][0];
      std::sort(sx.begin(), sx.end());
      for (std::size_t t = 0; t < 100; ++t) {
        max_trev_marg_err = std::max(max_trev_marg_err, std::fabs(sx[t] - sorted_rx[t]));
      }
    }
    s.check("IAAFT-10: Circular-shifted block-reversed controls preserve exact marginals & lag-0 corr",
            max_trev_marg_err + max_trev_corr_err, 1e-12);
  }

  // ==========================================================================
  // Section 8: Stage B Local Dynamics (Tangent Jacobian, SINDy, Ridge EDMD)
  // ==========================================================================
  {
    // 8.1 Normal linear damped rotation: x_{t+1} = 0.8 * R(0.6) * x_t (deterministic linear spiral).
    Xoshiro256StarStar rng(0x3141592653589793ULL);
    const std::size_t n_lin = 60;
    const double rho_true = 0.80;
    const double th = 0.6;
    const double c = rho_true * std::cos(th);
    const double sn = rho_true * std::sin(th);
    std::vector<double> lx(n_lin, 0.0);
    std::vector<double> ly(n_lin, 0.0);
    lx[0] = 1.0;
    ly[0] = 0.5;
    for (std::size_t t = 0; t + 1 < n_lin; ++t) {
      lx[t + 1] = c * lx[t] - sn * ly[t] + 1e-3 * next_normal(rng);
      ly[t + 1] = sn * lx[t] + c * ly[t] + 1e-3 * next_normal(rng);
    }
    const auto phi_rot = multivariate_takens_embed({lx, ly}, {1, 1}, {1, 1});
    const auto sb_rot = compute_stage_b_local_dynamics(phi_rot, 1e-4);

    s.check("STGB-1: Normal damped rotation recovers exact tangent spectral radius (0.80)",
            std::fabs(sb_rot.tangent_spectral_radius - rho_true), 0.02);
    s.check("STGB-2: Normal damped rotation has near-zero departure from normality",
            sb_rot.tangent_non_normality, 0.02);
    s.require("STGB-3: Pure linear map yields tiny SINDy residual (< 0.02) and zero nonlinear energy (< 1e-4)",
              sb_rot.sindy_residual_norm < 0.02 && sb_rot.sindy_nonlinear_energy < 1e-4);
    s.check("STGB-4: Ridge EDMD Koopman slow eigenvalue & spectral gap match linear decay rate",
            std::fabs(sb_rot.edmd_slow_eigenvalue - rho_true) +
                std::fabs(sb_rot.edmd_spectral_gap - (1.0 - rho_true)),
            0.05);

    // 8.2 Strongly non-normal linear shear: A = [[0.6, 2.5], [0, 0.6]] + isotropic noise.
    const std::size_t n_shear = 200;
    std::vector<double> sx(n_shear, 0.0);
    std::vector<double> sy(n_shear, 0.0);
    for (std::size_t t = 0; t + 1 < n_shear; ++t) {
      sx[t + 1] = 0.6 * sx[t] + 2.5 * sy[t] + 0.2 * next_normal(rng);
      sy[t + 1] = 0.6 * sy[t] + 0.2 * next_normal(rng);
    }
    const auto sb_shear =
        compute_stage_b_local_dynamics(multivariate_takens_embed({sx, sy}, {1, 1}, {1, 1}), 1e-2);
    s.require("STGB-5: Non-normal shear map yields large tangent_non_normality (> 0.50)",
              sb_shear.tangent_non_normality > 0.50 &&
                  sb_shear.tangent_non_normality > sb_rot.tangent_non_normality + 0.40);

    // 8.3 Nonlinear quadratic chaotic Henon map: SINDy fits accurately with high nonlinear energy!
    const auto [hx, hy] = generate_henon(220);
    const auto sb_henon =
        compute_stage_b_local_dynamics(multivariate_takens_embed({hx, hy}, {1, 1}, {1, 1}), 1e-4);
    s.require("STGB-6: Quadratic Henon map has tiny SINDy residual (< 0.02) and high nonlinear energy (> 0.35)",
              sb_henon.sindy_residual_norm < 0.02 && sb_henon.sindy_nonlinear_energy > 0.35);

    // 8.4 Stability boundary approach: AR(1) a = 0.40 vs a = 0.92.
    auto make_ar1 = [&](double a, std::uint64_t seed) {
      Xoshiro256StarStar r(seed);
      std::vector<double> v(220, 0.0);
      for (std::size_t t = 1; t < v.size(); ++t) v[t] = a * v[t - 1] + 0.3 * next_normal(r);
      return v;
    };
    const auto sb_stable = compute_stage_b_local_dynamics(takens_embed(make_ar1(0.40, 11ULL), 1, 1), 1e-2);
    const auto sb_near_tip = compute_stage_b_local_dynamics(takens_embed(make_ar1(0.92, 11ULL), 1, 1), 1e-2);
    s.require("STGB-7: Stability boundary approach increases tangent rho and shrinks EDMD spectral gap",
              sb_near_tip.tangent_spectral_radius > sb_stable.tangent_spectral_radius + 0.35 &&
                  sb_near_tip.edmd_slow_eigenvalue > sb_stable.edmd_slow_eigenvalue + 0.30 &&
                  sb_near_tip.edmd_spectral_gap < sb_stable.edmd_spectral_gap - 0.30);

    // 8.5 Short / degenerate manifold returns finite default StageBMetrics.
    const auto sb_bad = compute_stage_b_local_dynamics(ShadowManifold{}, 1e-2);
    s.require("STGB-8: Empty manifold returns safe finite StageBMetrics",
              sb_bad.tangent_spectral_radius == 0.0 && sb_bad.edmd_spectral_gap == 1.0);
  }

  // ==========================================================================
  // Section 9: Classical Univariate CSD Baselines
  // ==========================================================================
  {
    Xoshiro256StarStar rng(0x2718281828459045ULL);
    // 9.1 Approaching tipping point: ramping AR(1) and noise variance.
    std::vector<double> csd_ch0(160, 0.0);
    std::vector<double> csd_ch1(160, 0.0);
    for (std::size_t t = 1; t < 160; ++t) {
      const double frac = static_cast<double>(t) / 159.0;
      const double phi_t = 0.15 + 0.78 * frac;
      const double sig_t = 0.20 + 0.45 * frac;
      csd_ch0[t] = phi_t * csd_ch0[t - 1] + sig_t * next_normal(rng);
      csd_ch1[t] = 0.25 * csd_ch1[t - 1] + 0.20 * next_normal(rng);
    }
    const auto csd_tip = compute_classical_csd({csd_ch0, csd_ch1}, 50);

    // Stationary white noise control.
    std::vector<double> stat0(160, 0.0);
    std::vector<double> stat1(160, 0.0);
    for (std::size_t t = 0; t < 160; ++t) {
      stat0[t] = next_normal(rng);
      stat1[t] = next_normal(rng);
    }
    const auto csd_stat = compute_classical_csd({stat0, stat1}, 50);

    s.require("CSD-1: Approaching tipping yields high trailing AR(1) (> 0.65) exceeding stationary null",
              csd_tip.max_ar1 > 0.65 && csd_tip.max_ar1 > csd_stat.max_ar1 + 0.35);
    s.require("CSD-2: Approaching tipping yields high variance ratio (> 3.0) exceeding stationary null",
              csd_tip.max_var_ratio > 3.0 && csd_stat.max_var_ratio < 2.2);
    s.require("CSD-3: Multi-channel CSD aggregates satisfy max >= mean invariants",
              csd_tip.max_ar1 >= csd_tip.mean_ar1 - 1e-12 &&
                  csd_tip.max_var_ratio >= csd_tip.mean_var_ratio - 1e-12);

    // 9.2 Skewness detection on right-skewed exponential shocks vs symmetric sine.
    std::vector<double> skewed(80, 0.0);
    std::vector<double> sym(80, 0.0);
    for (std::size_t t = 0; t < 80; ++t) {
      const double u = std::max(1e-12, rng.next_uniform());
      const double e = -std::log(u);
      skewed[t] = e * e;  // strongly right-skewed
      sym[t] = std::sin(2.0 * kPi * static_cast<double>(t) / 10.0);
    }
    const auto csd_sk = compute_classical_csd({skewed}, 60);
    const auto csd_sym = compute_classical_csd({sym}, 60);
    s.require("CSD-4: Skewed series has high |skew| (> 1.5) while symmetric sine has |skew| < 0.1",
              csd_sk.max_abs_skew > 1.5 && csd_sym.max_abs_skew < 0.1);

    // 9.3 Empty / constant channels return safe finite defaults.
    const auto csd_empty = compute_classical_csd({}, 20);
    const auto csd_const = compute_classical_csd({std::vector<double>(20, 5.0)}, 10);
    s.require("CSD-5: Empty and constant channels return safe finite CSD baselines",
              csd_empty.max_ar1 == 0.0 && csd_empty.max_var_ratio == 1.0 &&
                  csd_const.max_ar1 == 0.0 && csd_const.max_var_ratio == 1.0 &&
                  csd_const.max_abs_skew == 0.0);
  }

  // ==========================================================================
  // Section 10: Neutrality Declaration Section 3.6 Care-Ethics Firewall
  // ==========================================================================
  {
    // Compile-time checks: all 4 admitted modes pass AdmittedPurposeGuard, all 4 prohibited rejected.
    static_assert(is_admitted_purpose(PurposeMode::PreventiveInfrastructureSupport));
    static_assert(is_admitted_purpose(PurposeMode::SolidarityBudgetAllocation));
    static_assert(is_admitted_purpose(PurposeMode::CareFloorProtection));
    static_assert(is_admitted_purpose(PurposeMode::DiagnosticCascadeAudit));
    static_assert(!is_admitted_purpose(PurposeMode::NeighborhoodRedlining));
    static_assert(!is_admitted_purpose(PurposeMode::PunitiveWelfareScreening));
    static_assert(!is_admitted_purpose(PurposeMode::SpeculativeDisplacementTargeting));
    static_assert(!is_admitted_purpose(PurposeMode::CoerciveCreditOrInsuranceScoring));

    constexpr AdmittedPurposeGuard<PurposeMode::PreventiveInfrastructureSupport> g1{};
    constexpr AdmittedPurposeGuard<PurposeMode::SolidarityBudgetAllocation> g2{};
    constexpr AdmittedPurposeGuard<PurposeMode::CareFloorProtection> g3{};
    constexpr AdmittedPurposeGuard<PurposeMode::DiagnosticCascadeAudit> g4{};
    s.require("FW-1: Compile-time AdmittedPurposeGuard instantiates cleanly for all 4 admitted modes",
              g1.admitted && g2.admitted && g3.admitted && g4.admitted);

    auto has_sec36 = [](const char* str) {
      return std::string_view(str).find("Section 3.6") != std::string_view::npos;
    };

    const PurposeMode admitted_modes[4] = {
        PurposeMode::PreventiveInfrastructureSupport,
        PurposeMode::SolidarityBudgetAllocation,
        PurposeMode::CareFloorProtection,
        PurposeMode::DiagnosticCascadeAudit};
    bool all_admitted_ok = true;
    for (PurposeMode m : admitted_modes) {
      const auto v = evaluate_psr_firewall(m);
      if (!v.admitted || v.mode != m || std::string_view(v.code).empty() ||
          !has_sec36(v.citation) || !has_sec36(v.reason)) {
        all_admitted_ok = false;
      }
    }
    s.require("FW-2: Runtime evaluate_psr_firewall admits all 4 care/preventive modes with Section 3.6 citation",
              all_admitted_ok);

    const PurposeMode prohibited_modes[4] = {
        PurposeMode::NeighborhoodRedlining,
        PurposeMode::PunitiveWelfareScreening,
        PurposeMode::SpeculativeDisplacementTargeting,
        PurposeMode::CoerciveCreditOrInsuranceScoring};
    bool all_prohibited_refused = true;
    for (PurposeMode m : prohibited_modes) {
      const auto v = evaluate_psr_firewall(m);
      if (v.admitted || v.mode != m || std::string_view(v.code).find("REFUSED_") != 0 ||
          !has_sec36(v.citation) || !has_sec36(v.reason)) {
        all_prohibited_refused = false;
      }
    }
    s.require("FW-3: Runtime evaluate_psr_firewall refuses all 4 prohibited modes with Section 3.6 citation",
              all_prohibited_refused);

    // Individual prohibited mode assertions for explicit audit coverage.
    s.require("FW-4: NeighborhoodRedlining explicitly refused under Section 3.6",
              !evaluate_psr_firewall(PurposeMode::NeighborhoodRedlining).admitted);
    s.require("FW-5: PunitiveWelfareScreening explicitly refused under Section 3.6",
              !evaluate_psr_firewall(PurposeMode::PunitiveWelfareScreening).admitted);
    s.require("FW-6: SpeculativeDisplacementTargeting explicitly refused under Section 3.6",
              !evaluate_psr_firewall(PurposeMode::SpeculativeDisplacementTargeting).admitted);
    s.require("FW-7: CoerciveCreditOrInsuranceScoring explicitly refused under Section 3.6",
              !evaluate_psr_firewall(PurposeMode::CoerciveCreditOrInsuranceScoring).admitted);

    // Prohibited attribute name filter (constexpr + runtime, exact & compound forms).
    static_assert(has_prohibited_attribute_name("race"));
    static_assert(has_prohibited_attribute_name("ethnicity"));
    static_assert(has_prohibited_attribute_name("religion"));
    static_assert(has_prohibited_attribute_name("caste"));
    static_assert(has_prohibited_attribute_name("genetic"));
    static_assert(has_prohibited_attribute_name("biometric"));
    static_assert(has_prohibited_attribute_name("credit_score"));
    static_assert(has_prohibited_attribute_name("criminal_record_individual"));
    static_assert(has_prohibited_attribute_name("political_affiliation"));
    static_assert(has_prohibited_attribute_name("sexual_orientation"));

    const std::string_view blocked_cols[] = {
        "race", "RACE_GROUP", "residentRace", "ethnicity", "ethnic_share",
        "religion", "caste", "genetic", "genetic_marker", "biometric",
        "credit_score", "CreditScore", "applicant_credit_score_2025",
        "criminal_record_individual", "political_affiliation",
        "householdPoliticalAffiliation", "sexual_orientation", "sexual-orientation"};
    bool all_blocked = true;
    for (std::string_view col : blocked_cols) {
      if (!has_prohibited_attribute_name(col)) all_blocked = false;
    }
    s.require("FW-8: Prohibited demographic & individual scoring attributes blocked across naming styles",
              all_blocked);

    const std::string_view allowed_cols[] = {
        "municipal_deprivation_index", "regional_unemployment_rate",
        "housing_cost_burden_pct", "terrace_housing_share",
        "trace_lead_water_ppm", "grace_period_days",
        "public_transit_coverage", "clinic_distance_km",
        "energy_grid_reserve_margin", "stormwater_drainage_capacity"};
    bool all_allowed = true;
    for (std::string_view col : allowed_cols) {
      if (has_prohibited_attribute_name(col)) all_allowed = false;
    }
    s.require("FW-9: Aggregate municipal/regional indicators admitted (zero substring false positives)",
              all_allowed);
  }

  // -------------------------------------------------------------------------
  // 11. Feedback-Remediation EDM Suite: Seasonal Surrogates, Null-Tested &
  //     BH-FDR CCM, Ye (2015) Lag Test, Conditional Common-Driver Control,
  //     Observed-Coordinate S-Map w/ Support Refusal, & Multi-Site Pooling
  // -------------------------------------------------------------------------
  {
    // 11a. Shared seasonal forcing trap: two UNCOUPLED oscillators sharing a
    // strong period-12 cycle + independent AR(1) noise. Seasonal surrogates
    // must reject spurious cross-mapping.
    constexpr std::size_t kT = 144;
    constexpr std::size_t kPeriod = 12;
    calx::random::Stream rng(0xFEEDBAC1ULL, 1U, 0U, 0U);
    std::vector<double> sx(kT, 0.0), sy(kT, 0.0);
    double nx = 0.0, ny = 0.0;
    for (std::size_t t = 0; t < kT; ++t) {
      nx = 0.35 * nx + 0.25 * rng.normal();
      ny = 0.35 * ny + 0.25 * rng.normal();
      const double phase = 2.0 * std::numbers::pi * static_cast<double>(t) / static_cast<double>(kPeriod);
      sx[t] = 2.0 * std::sin(phase) + nx;
      sy[t] = 2.0 * std::cos(phase - 0.3) + ny;
    }
    CcmTestOptions seas_opts;
    seas_opts.dim = 3;
    seas_opts.tau = 1;
    seas_opts.n_surrogates = 39;
    seas_opts.seasonal_period = kPeriod;
    seas_opts.null_model = CcmNullModel::SeasonalSlotShuffle;
    seas_opts.alpha = 0.05;
    const auto seas_res = compute_ccm_pair_tested(sx, sy, seas_opts);
    s.require("EDM-1: Seasonal slot-shuffle surrogate rejects uncoupled shared-season false causation",
              !seas_res.significant && seas_res.p_value_skill > 0.05);

    const auto seas_iaaft = generate_seasonal_phase_surrogates({sx, sy}, kPeriod, 5, 0x11223344ULL);
    bool seas_mean_kept = (seas_iaaft.size() == 5);
    if (seas_mean_kept) {
      // Exact seasonal mean per phase slot is preserved by anomaly-IAAFT surrogates.
      for (std::size_t p = 0; p < kPeriod; ++p) {
        double m_orig = 0.0, m_surr = 0.0;
        std::size_t cnt = 0;
        for (std::size_t t = p; t < kT; t += kPeriod) {
          m_orig += sx[t];
          m_surr += seas_iaaft[0][0][t];
          ++cnt;
        }
        if (std::fabs((m_orig - m_surr) / static_cast<double>(cnt)) > 0.25) seas_mean_kept = false;
      }
    }
    s.require("EDM-2: Seasonal phase-preserving anomaly-IAAFT retains periodic cycle structure",
              seas_mean_kept);

    // 11b. True unidirectional coupled logistic X -> Y tested against IAAFT null
    // with automatic (E, tau) selection (dim=0, tau=0).
    constexpr std::size_t kL = 220;
    std::vector<double> lx(kL, 0.0), ly(kL, 0.0);
    double vx = 0.21, vy = 0.43;
    for (std::size_t b = 0; b < 100; ++b) {
      const double nvx = vx * (3.78 - 3.78 * vx);
      const double nvy = vy * (3.72 - 3.72 * vy - 0.32 * vx);
      vx = std::clamp(nvx, 0.01, 0.99);
      vy = std::clamp(nvy, 0.01, 0.99);
    }
    for (std::size_t t = 0; t < kL; ++t) {
      lx[t] = vx;
      ly[t] = vy;
      const double nvx = vx * (3.78 - 3.78 * vx);
      const double nvy = vy * (3.72 - 3.72 * vy - 0.32 * vx);
      vx = std::clamp(nvx, 0.01, 0.99);
      vy = std::clamp(nvy, 0.01, 0.99);
    }
    CcmTestOptions auto_opts;
    auto_opts.dim = 0;
    auto_opts.tau = 0;
    auto_opts.n_surrogates = 39;
    auto_opts.null_model = CcmNullModel::IAAFT;
    auto_opts.alpha = 0.05;
    // Y cross-maps driver X (M_Y -> X) when X drives Y.
    const auto ccm_y_x = compute_ccm_pair_tested(ly, lx, auto_opts);
    s.require("EDM-3: Surrogate-tested CCM with auto (E, tau) certifies true X->Y forcing (p <= 0.05)",
              ccm_y_x.significant && ccm_y_x.p_value_skill <= 0.05 && ccm_y_x.dim_used >= 2);

    // 11c. Ye et al. (2015) lag test: lagged forcing X(t-2) -> Y(t) must peak at lag <= 0
    // when cross-mapping X from M_Y, and at lag > 0 in the reverse direction.
    std::vector<double> dx(kL, 0.0), dy(kL, 0.0);
    dx = lx;
    dy[0] = 0.4;
    dy[1] = 0.45;
    for (std::size_t t = 2; t < kL; ++t) {
      dy[t] = std::clamp(dy[t - 1] * (3.65 - 3.65 * dy[t - 1]) + 0.25 * (dx[t - 2] - 0.5), 0.02, 0.98);
    }
    const auto lag_prof = compute_ccm_lag_profile(dy, dx, 3, 1, 4);
    s.require("EDM-4: Ye (2015) lag-resolved CCM peaks at non-positive lag for true causal forcing",
              lag_prof.causal_lag_supported && lag_prof.best_lag <= 0 && lag_prof.best_rho > 0.5);

    // 11d. Conditional CCM common-driver control: Z drives both A and B independently;
    // conditioning on Z suppresses the spurious A-B cross-map.
    std::vector<double> cz = lx;
    std::vector<double> ca(kL, 0.0), cb(kL, 0.0);
    calx::random::Stream rng_cd(0xC04404D1ULL, 2U, 0U, 0U);
    for (std::size_t t = 1; t < kL; ++t) {
      ca[t] = 0.78 * cz[t - 1] + 0.12 * rng_cd.normal();
      cb[t] = 0.80 * cz[t - 1] + 0.12 * rng_cd.normal();
    }
    CcmTestOptions cd_opts;
    cd_opts.dim = 3;
    cd_opts.tau = 1;
    cd_opts.n_surrogates = 39;
    cd_opts.null_model = CcmNullModel::CircularShift;
    cd_opts.alpha = 0.05;
    const auto cond = compute_conditional_ccm(ca, cb, {cz}, cd_opts);
    s.require("EDM-5: Conditional CCM removes common-driver spurious edge (Z -> A, Z -> B)",
              cond.explained_by_z_rho > 0.5 &&
                  cond.conditioned.rho_max_lib < cond.unconditioned.rho_max_lib - 0.20 &&
                  !cond.direct_coupling_supported);

    // 11e. BH-FDR matrix test on (X, Y, independent noise W).
    // With 3 channels (6 directed off-diagonal pairs), 199 surrogates gives
    // min p = 0.005 so BH-FDR can clear alpha = 0.05 (6 * 0.005 = 0.030).
    std::vector<double> lw(kL, 0.0);
    for (std::size_t t = 0; t < kL; ++t) lw[t] = rng_cd.normal();
    CcmTestOptions mat_opts;
    mat_opts.dim = 3;
    mat_opts.tau = 1;
    mat_opts.n_surrogates = 199;
    mat_opts.null_model = CcmNullModel::CircularShift;
    mat_opts.alpha = 0.05;
    const auto cmat = compute_ccm_matrix_tested({lx, ly, lw}, mat_opts);
    // Index (1, 0) = M_Y -> X must be significant; noise edges involving index 2 must be rejected.
    s.require("EDM-6: BH-FDR CCM matrix detects true Y<-X while rejecting independent noise channel",
              cmat.significant_fdr[1 * 3 + 0] == 1 && cmat.significant_fdr[0 * 3 + 2] == 0 &&
                  cmat.significant_fdr[2 * 3 + 0] == 0);

    // 11f. Observed-coordinate S-map state-dependent Jacobian recovery + out-of-support refusal.
    // Full-rank chaotic 2D coupled logistic ecosystem map in observed coordinates:
    //   x_{t+1} = 3.92 x_t (1 - x_t) - 0.15 x_t y_t,
    //   y_{t+1} = 3.88 y_t (1 - y_t) - 0.12 x_t y_t,
    // (effective r > 3.78 ensures 2D space-filling chaos with identifiable partial derivatives).
    constexpr std::size_t kS = 320;
    std::vector<double> hu1(kS, 0.0), hu2(kS, 0.0);
    double cx0 = 0.21, cy0 = 0.43;
    for (std::size_t b = 0; b < 80; ++b) {
      const double nx0 = std::clamp(3.92 * cx0 * (1.0 - cx0) - 0.15 * cx0 * cy0, 0.01, 0.99);
      const double ny0 = std::clamp(3.88 * cy0 * (1.0 - cy0) - 0.12 * cx0 * cy0, 0.01, 0.99);
      cx0 = nx0;
      cy0 = ny0;
    }
    for (std::size_t t = 0; t < kS; ++t) {
      hu1[t] = cx0;
      hu2[t] = cy0;
      const double nx0 = std::clamp(3.92 * cx0 * (1.0 - cx0) - 0.15 * cx0 * cy0, 0.01, 0.99);
      const double ny0 = std::clamp(3.88 * cy0 * (1.0 - cy0) - 0.12 * cx0 * cy0, 0.01, 0.99);
      cx0 = nx0;
      cy0 = ny0;
    }
    const auto smap = compute_smap_jacobian_field({hu1, hu2}, 8.0, 1e-6, 1);
    double max_j_err_sum = 0.0;
    for (std::size_t t = 0; t < smap.n_steps; ++t) {
      const auto& J = smap.steps[t].jacobian;
      const double x = hu1[t], y = hu2[t];
      const double e00 = std::fabs(J[0] - (3.92 * (1.0 - 2.0 * x) - 0.15 * y));
      const double e01 = std::fabs(J[1] - (-0.15 * x));
      const double e10 = std::fabs(J[2] - (-0.12 * y));
      const double e11 = std::fabs(J[3] - (3.88 * (1.0 - 2.0 * y) - 0.12 * x));
      max_j_err_sum += (e00 + e01 + e10 + e11) * 0.25;
    }
    const double mean_jac_mae = max_j_err_sum / static_cast<double>(smap.n_steps);
    s.require("EDM-7: Observed-coordinate S-map recovers state-dependent 2D ecosystem Jacobian J(x_t) (MAE < 0.15)",
              mean_jac_mae < 0.15 && smap.mean_forecast_skill > 0.98);

    const auto q_in = smap_predict_with_support({hu1, hu2}, {hu1[10], hu2[10]}, 3.0, 1e-5, 3.0);
    const auto q_out = smap_predict_with_support({hu1, hu2}, {50.0, -50.0}, 3.0, 1e-5, 3.0);
    s.require("EDM-8: S-map accepts interior query and explicitly refuses out-of-support intervention",
              !q_in.refused_out_of_support && q_out.refused_out_of_support);

    // 11g. Hsieh et al. (2008) replicate-site pooling across 8 short sites (T_s = 30).
    std::vector<std::vector<double>> rx_sites, ry_sites;
    for (std::size_t site = 0; site < 8; ++site) {
      double sx0 = 0.15 + 0.08 * static_cast<double>(site);
      double sy0 = 0.22 + 0.07 * static_cast<double>(site);
      for (std::size_t b = 0; b < 50; ++b) {
        const double nx0 = sx0 * (3.78 - 3.78 * sx0);
        const double ny0 = sy0 * (3.72 - 3.72 * sy0 - 0.32 * sx0);
        sx0 = std::clamp(nx0, 0.01, 0.99);
        sy0 = std::clamp(ny0, 0.01, 0.99);
      }
      std::vector<double> xs(30, 0.0), ys(30, 0.0);
      for (std::size_t t = 0; t < 30; ++t) {
        xs[t] = sx0;
        ys[t] = sy0;
        const double nx0 = sx0 * (3.78 - 3.78 * sx0);
        const double ny0 = sy0 * (3.72 - 3.72 * sy0 - 0.32 * sx0);
        sx0 = std::clamp(nx0, 0.01, 0.99);
        sy0 = std::clamp(ny0, 0.01, 0.99);
      }
      rx_sites.push_back(std::move(xs));
      ry_sites.push_back(std::move(ys));
    }
    const auto pooled_res = compute_pooled_ccm_pair(ry_sites, rx_sites, 3, 1);
    s.require("EDM-9: Replicate-site pooling (Hsieh 2008) recovers X->Y across 8 short (T=30) sites",
              pooled_res.rho_max_lib > 0.65 && pooled_res.convergence_slope > 0.05);
  }

  return s.done();
}
