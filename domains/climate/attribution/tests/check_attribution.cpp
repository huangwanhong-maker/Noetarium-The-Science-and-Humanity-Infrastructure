// Comprehensive pure C++20 verification suite for climate::attribution (ADR 0197):
//   1. Self-contained symmetric Jacobi eigensolver, normal quantile, and exact chi^2 tail.
//   2. Ledoit-Wolf / Ribes regularized covariance estimation (rank-deficient N_ctl < p SPD
//      guarantee, large-N anisotropic & isotropic convergence, EOF truncation, explicit Sigma_0).
//   3. Exact analytical GLS & TLS optimal fingerprinting, large-n equivalence, and all four
//      formal IPCC AttributionVerdict classifications.
//   4. TLS attenuation-bias correction vs. GLS under noisy small-ensemble model fingerprints,
//      Allen-Stott asymmetric Fieller CIs, finite-sample variance inflation, and unidentifiable
//      pure-noise CI unboundedness.
//   5. Allen-Tett residual consistency tests (well-specified, under-dispersed/omitted forcing,
//      over-dispersed two-sided) and multi-signal GHG/Aerosol/Natural separation.
//   6. Signal-to-Noise Time of Emergence (LOESS/Polynomial/RollingMean, exact crossing years,
//      AR(1) red-noise false-emergence protection, transient non-persistent spike rejection).
//   7. NaN/Inf/domain input validation checks.

#include <climate/attribution/attribution.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace climate::attribution;

namespace {

// Deterministic SplitMix64 + xoshiro256** + Box-Muller PRNG for test fixtures.
struct TestRng {
  std::array<std::uint64_t, 4> s{};

  explicit TestRng(std::uint64_t seed) {
    std::uint64_t z = seed;
    for (std::size_t i = 0; i < 4; ++i) {
      z += 0x9e3779b97f4a7c15ULL;
      std::uint64_t x = z;
      x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
      x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
      s[i] = x ^ (x >> 31);
    }
  }

  std::uint64_t next_u64() {
    const std::uint64_t r = std::rotl(s[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = std::rotl(s[3], 45);
    return r;
  }

  double uniform01() {
    return (static_cast<double>(next_u64() >> 11) + 0.5) * 0x1.0p-53;
  }

  double normal01() {
    const double u1 = uniform01();
    const double u2 = uniform01();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
  }
};

// Build AR(1) spatial correlation covariance matrix: Sigma_{ij} = sigma^2 * rho^{|i-j|}.
std::vector<std::vector<double>> make_ar1_cov(std::size_t p, double sigma2, double rho) {
  std::vector<std::vector<double>> S(p, std::vector<double>(p, 0.0));
  for (std::size_t i = 0; i < p; ++i) {
    for (std::size_t j = 0; j < p; ++j) {
      const double dist = static_cast<double>((i > j) ? (i - j) : (j - i));
      S[i][j] = sigma2 * std::pow(rho, dist);
    }
  }
  return S;
}

// Compute symmetric square root Sigma^{1/2} = V * diag(sqrt(lam)) * V^T for sampling N(0, Sigma).
std::vector<std::vector<double>> matrix_sqrt_spd(const std::vector<std::vector<double>>& S) {
  const auto eig = detail::jacobi_eigen_symmetric(S);
  const std::size_t p = S.size();
  std::vector<std::vector<double>> R(p, std::vector<double>(p, 0.0));
  for (std::size_t c = 0; c < p; ++c) {
    const double s = std::sqrt(std::max(0.0, eig.eigenvalues[c]));
    for (std::size_t i = 0; i < p; ++i) {
      for (std::size_t j = 0; j < p; ++j) {
        R[i][j] += eig.eigenvectors[i][c] * s * eig.eigenvectors[j][c];
      }
    }
  }
  return R;
}

std::vector<double> sample_mvnormal(TestRng& rng, const std::vector<std::vector<double>>& sqrt_cov) {
  const std::size_t p = sqrt_cov.size();
  std::vector<double> z(p, 0.0);
  for (std::size_t i = 0; i < p; ++i) z[i] = rng.normal01();
  return detail::mat_vec(sqrt_cov, z);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: Self-Contained Linear Algebra & Statistical Special Functions
  // ==========================================================================
  {
    const auto A = make_ar1_cov(6, 2.5, 0.65);
    const auto eig = detail::jacobi_eigen_symmetric(A);
    s.require("MATH-1: Jacobi eigendecomposition succeeds with descending eigenvalues",
              eig.ok && eig.eigenvalues.size() == 6 &&
                  eig.eigenvalues[0] > eig.eigenvalues[1] &&
                  eig.eigenvalues[4] > eig.eigenvalues[5] && eig.eigenvalues[5] > 0.0);

    // Verify A * V = V * diag(lambda) and V^T * V = I to machine precision.
    double max_eig_err = 0.0;
    double max_orth_err = 0.0;
    for (std::size_t j = 0; j < 6; ++j) {
      for (std::size_t i = 0; i < 6; ++i) {
        double av = 0.0;
        double vtv = 0.0;
        for (std::size_t k = 0; k < 6; ++k) {
          av += A[i][k] * eig.eigenvectors[k][j];
          vtv += eig.eigenvectors[k][i] * eig.eigenvectors[k][j];
        }
        max_eig_err = std::max(max_eig_err, std::fabs(av - eig.eigenvalues[j] * eig.eigenvectors[i][j]));
        max_orth_err = std::max(max_orth_err, std::fabs(vtv - ((i == j) ? 1.0 : 0.0)));
      }
    }
    s.check("MATH-2: Symmetric Jacobi eigenproblem residual ||AV - V Lambda||_max", max_eig_err, 1e-12);
    s.check("MATH-3: Symmetric Jacobi eigenvector orthonormality ||V^T V - I||_max", max_orth_err, 1e-12);

    // Exact chi^2 upper-tail checks against analytical closed forms.
    const double p_df2 = detail::chi2_upper_tail(4.6, 2.0);
    s.check("MATH-4: Chi^2(df=2) upper tail matches exact exp(-x/2)",
            std::fabs(p_df2 - std::exp(-2.3)), 1e-13);

    const double p_df1 = detail::chi2_upper_tail(3.841458820694124, 1.0);
    s.check("MATH-5: Chi^2(df=1) upper tail at 3.841459 matches exact 0.05",
            std::fabs(p_df1 - 0.05), 1e-10);

    const double p_df10 = detail::chi2_upper_tail(18.307038053275146, 10.0);
    s.check("MATH-6: Chi^2(df=10) upper tail at 18.307038 matches exact 0.05",
            std::fabs(p_df10 - 0.05), 1e-10);

    const double z975 = detail::normal_quantile(0.975);
    s.check("MATH-7: Normal quantile Phi^{-1}(0.975) matches 1.959963984540054",
            std::fabs(z975 - 1.959963984540054), 1e-13);
  }

  // ==========================================================================
  // Section 2: Ledoit-Wolf / Ribes Regularized Covariance Estimation
  // ==========================================================================
  {
    TestRng rng(2026019701ULL);

    // 2.1 Rank-deficient regime N_ctl = 8 < p = 20: guaranteed strictly SPD!
    const std::size_t p_hi = 20;
    const std::size_t n_ctl_small = 8;
    const auto Sigma_true_20 = make_ar1_cov(p_hi, 1.4, 0.55);
    const auto sqrt_S20 = matrix_sqrt_spd(Sigma_true_20);
    std::vector<std::vector<double>> Z_small(n_ctl_small);
    for (std::size_t i = 0; i < n_ctl_small; ++i) Z_small[i] = sample_mvnormal(rng, sqrt_S20);

    const auto cov_small = estimate_regularized_covariance(Z_small);
    s.require("COV-1: Rank-deficient control ensemble (N_ctl=8 < p=20) returns strictly SPD Sigma_reg",
              cov_small.ok && cov_small.strictly_spd && cov_small.rank_empirical <= 7 &&
                  cov_small.eigenvalues.back() > 0.0 &&
                  cov_small.shrinkage_intensity > 0.05 && cov_small.shrinkage_intensity <= 1.0,
              "rank=" + std::to_string(cov_small.rank_empirical) +
                  " lambda=" + std::to_string(cov_small.shrinkage_intensity) +
                  " min_ev=" + std::to_string(cov_small.eigenvalues.back()));

    // Trace preservation identity: tr(Sigma_reg) == tr(S) == p * mu.
    double tr_emp = 0.0, tr_reg = 0.0;
    for (std::size_t i = 0; i < p_hi; ++i) {
      tr_emp += cov_small.empirical_cov[i][i];
      tr_reg += cov_small.regularized_cov[i][i];
    }
    s.check("COV-2: Ledoit-Wolf shrinkage preserves exact trace tr(Sigma_reg) = tr(S)",
            std::fabs(tr_reg - tr_emp), 1e-12);
    s.require("COV-3: Finite condition number and Bretherton effective DoF in [1, p]",
              std::isfinite(cov_small.condition_number) && cov_small.condition_number >= 1.0 &&
                  cov_small.effective_dof >= 1.0 && cov_small.effective_dof <= static_cast<double>(p_hi) + 1e-9);

    // 2.2 Large-N anisotropic sample covariance: small shrinkage & close recovery of Sigma_true.
    const std::size_t p_aniso = 6;
    const auto Sigma_aniso = make_ar1_cov(p_aniso, 2.0, 0.75);
    const auto sqrt_aniso = matrix_sqrt_spd(Sigma_aniso);
    std::vector<std::vector<double>> Z_large(600);
    for (std::size_t i = 0; i < Z_large.size(); ++i) Z_large[i] = sample_mvnormal(rng, sqrt_aniso);
    const auto cov_aniso = estimate_regularized_covariance(Z_large);
    double max_cov_err = 0.0;
    for (std::size_t i = 0; i < p_aniso; ++i) {
      for (std::size_t j = 0; j < p_aniso; ++j) {
        max_cov_err = std::max(max_cov_err, std::fabs(cov_aniso.regularized_cov[i][j] - Sigma_aniso[i][j]));
      }
    }
    s.require("COV-4: Large-N anisotropic ensemble has small shrinkage lambda_hat < 0.10",
              cov_aniso.ok && cov_aniso.shrinkage_intensity < 0.10 && cov_aniso.rank_empirical == 6,
              "lambda=" + std::to_string(cov_aniso.shrinkage_intensity));
    s.check("COV-5: Large-N regularized covariance recovers true anisotropic Sigma", max_cov_err, 0.35);

    // 2.3 Isotropic white-noise covariance: Ledoit-Wolf shrinkage moves strongly toward 1, N_eff ~ p.
    std::vector<std::vector<double>> Z_iso(120, std::vector<double>(8, 0.0));
    for (std::size_t i = 0; i < Z_iso.size(); ++i) {
      for (std::size_t j = 0; j < 8; ++j) Z_iso[i][j] = 1.5 * rng.normal01();
    }
    const auto cov_iso = estimate_regularized_covariance(Z_iso);
    s.require("COV-6: Isotropic control ensemble shrinks strongly toward mu*I (lambda > 0.65, N_eff ~ 8)",
              cov_iso.ok && cov_iso.shrinkage_intensity > 0.65 &&
                  cov_iso.effective_dof > 7.5 && cov_iso.condition_number < 2.0,
              "lambda=" + std::to_string(cov_iso.shrinkage_intensity) +
                  " Neff=" + std::to_string(cov_iso.effective_dof));

    // 2.4 EOF truncation k_eof = 5 on p = 20 reduces active dimension and condition number.
    RegularizedCovarianceConfig eof_cfg;
    eof_cfg.k_eof = 5;
    const auto cov_eof = estimate_regularized_covariance(Z_small, eof_cfg);
    s.require("COV-7: EOF truncation k_eof=5 sets k_eof_used=5 and lowers condition number",
              cov_eof.ok && cov_eof.k_eof_used == 5 &&
                  cov_eof.condition_number <= cov_small.condition_number + 1e-9);

    // 2.5 Explicit covariance matrix overload: preserves SPD matrix & heals singular matrix.
    const auto cov_mat = estimate_regularized_covariance_from_matrix(Sigma_aniso);
    s.require("COV-8: Explicit SPD covariance matrix preserved with zero shrinkage",
              cov_mat.ok && cov_mat.strictly_spd && cov_mat.shrinkage_intensity == 0.0);

    // Rank-1 singular explicit covariance matrix.
    std::vector<std::vector<double>> S_sing(4, std::vector<double>(4, 1.0));
    const auto cov_healed = estimate_regularized_covariance_from_matrix(S_sing);
    s.require("COV-9: Rank-1 explicit matrix is lifted to strictly SPD via minimal shrinkage",
              cov_healed.ok && cov_healed.strictly_spd && cov_healed.rank_empirical == 1 &&
                  cov_healed.shrinkage_intensity > 0.0 && cov_healed.eigenvalues.back() > 0.0);
  }

  // ==========================================================================
  // Section 3: Exact Analytical GLS & TLS Recovery & IPCC Verdict Taxonomy
  // ==========================================================================
  {
    const std::size_t p = 12;
    const auto Sigma0 = make_ar1_cov(p, 0.25, 0.5);
    const auto cov0 = estimate_regularized_covariance_from_matrix(Sigma0);

    // Non-trivial smooth spatial/temporal signal pattern.
    std::vector<double> x_ghg(p, 0.0);
    for (std::size_t i = 0; i < p; ++i) {
      x_ghg[i] = 0.6 + 0.18 * static_cast<double>(i) + 0.35 * std::sin(0.6 * static_cast<double>(i));
    }
    const auto X1 = signals_from_columns({x_ghg});

    // 3.1 Noiseless exact signal y = 1.0 * x_ghg.
    FingerprintAttributionConfig cfg1;
    cfg1.ensemble_sizes = {10.0};
    cfg1.signal_names = {"GHG"};
    const auto rep_exact = attribute_climate_fingerprint(x_ghg, X1, cov0, cfg1);

    // Compute analytical Var(beta_GLS) = 1 / (x^T Sigma_0^{-1} x).
    std::vector<std::vector<double>> S0_inv;
    const bool inv_ok = detail::invert_matrix(Sigma0, S0_inv);
    const auto S0_inv_x = detail::mat_vec(S0_inv, x_ghg);
    double x_Sinv_x = 0.0;
    for (std::size_t i = 0; i < p; ++i) x_Sinv_x += x_ghg[i] * S0_inv_x[i];
    const double exact_gls_se = 1.0 / std::sqrt(x_Sinv_x);

    s.require("GLS-1: Noiseless attribution succeeds with correct dimensions and residual_dof = p - 1",
              inv_ok && rep_exact.ok && rep_exact.p == 12 && rep_exact.n_signals == 1 &&
                  rep_exact.residual_dof == 11 && rep_exact.gls_results[0].signal_name == "GHG");
    s.check("GLS-2: Exact analytical GLS recovery beta_hat = 1.0 on noiseless signal",
            std::fabs(rep_exact.gls_results[0].beta_hat - 1.0), 1e-12);
    s.check("GLS-3: Exact analytical TLS recovery beta_hat = 1.0 on noiseless signal",
            std::fabs(rep_exact.tls_results[0].beta_hat - 1.0), 1e-12);
    s.check("GLS-4: Analytical GLS standard error matches (x^T Sigma^{-1} x)^{-1/2}",
            std::fabs(rep_exact.gls_results[0].standard_error - exact_gls_se), 1e-12);
    s.check("GLS-5: Zero whitened residual SS for noiseless signal (GLS and TLS)",
            std::max(rep_exact.gls_residual_ss, rep_exact.tls_residual_ss), 1e-22);
    s.require("GLS-6: Noiseless signal with beta=1 yields DetectedAndAttributed verdict",
              rep_exact.gls_results[0].detected &&
                  rep_exact.gls_results[0].consistent_with_forced_model &&
                  rep_exact.gls_results[0].verdict == AttributionVerdict::DetectedAndAttributed &&
                  rep_exact.tls_results[0].verdict == AttributionVerdict::DetectedAndAttributed);

    // 3.2 Large-n equivalence: TLS converges exactly to GLS when n_m = 1e9.
    TestRng rng_eq(2026019702ULL);
    const auto sqrt_S0 = matrix_sqrt_spd(Sigma0);
    const auto eps = sample_mvnormal(rng_eq, sqrt_S0);
    std::vector<double> y_noisy(p, 0.0);
    for (std::size_t i = 0; i < p; ++i) y_noisy[i] = x_ghg[i] + eps[i];

    FingerprintAttributionConfig cfg_inf;
    cfg_inf.ensemble_sizes = {1e9};
    const auto rep_inf = attribute_climate_fingerprint(y_noisy, X1, cov0, cfg_inf);
    s.check("GLS-7: Large-n TLS beta_hat matches GLS beta_hat",
            std::fabs(rep_inf.tls_results[0].beta_hat - rep_inf.gls_results[0].beta_hat), 1e-6);
    s.check("GLS-8: Large-n TLS 95% CI matches GLS 95% CI",
            std::max(std::fabs(rep_inf.tls_results[0].beta_lo_95 - rep_inf.gls_results[0].beta_lo_95),
                     std::fabs(rep_inf.tls_results[0].beta_hi_95 - rep_inf.gls_results[0].beta_hi_95)),
            1e-5);
    s.check("GLS-9: Large-n TLS residual SS matches GLS residual SS",
            std::fabs(rep_inf.tls_residual_ss - rep_inf.gls_residual_ss), 1e-5);

    // 3.3 All four formal IPCC AttributionVerdict states & 90% vs 95% CI nesting.
    std::vector<double> y_zero(p, 0.0);
    std::vector<double> y_under(p, 0.0);
    std::vector<double> y_over(p, 0.0);
    for (std::size_t i = 0; i < p; ++i) {
      y_zero[i] = 0.0;
      y_under[i] = 1.8 * x_ghg[i];
      y_over[i] = 0.45 * x_ghg[i];
    }
    const auto r_zero = attribute_climate_fingerprint(y_zero, X1, cov0, cfg_inf);
    const auto r_under = attribute_climate_fingerprint(y_under, X1, cov0, cfg_inf);
    const auto r_over = attribute_climate_fingerprint(y_over, X1, cov0, cfg_inf);

    s.require("VERD-1: Zero signal produces NotDetected verdict",
              r_zero.ok && !r_zero.gls_results[0].detected &&
                  r_zero.gls_results[0].verdict == AttributionVerdict::NotDetected &&
                  r_zero.tls_results[0].verdict == AttributionVerdict::NotDetected);
    s.require("VERD-2: Strong beta=1.8 signal produces DetectedUnderestimated (beta_lo > 1)",
              r_under.ok && r_under.gls_results[0].detected &&
                  !r_under.gls_results[0].consistent_with_forced_model &&
                  r_under.gls_results[0].beta_lo_95 > 1.0 &&
                  r_under.gls_results[0].verdict == AttributionVerdict::DetectedUnderestimated &&
                  r_under.tls_results[0].verdict == AttributionVerdict::DetectedUnderestimated);
    s.require("VERD-3: Dampened beta=0.45 signal produces DetectedOverestimated (0 < beta_hi < 1)",
              r_over.ok && r_over.gls_results[0].detected &&
                  !r_over.gls_results[0].consistent_with_forced_model &&
                  r_over.gls_results[0].beta_hi_95 < 1.0 &&
                  r_over.gls_results[0].verdict == AttributionVerdict::DetectedOverestimated &&
                  r_over.tls_results[0].verdict == AttributionVerdict::DetectedOverestimated);
    s.require("VERD-4: 90% CI is strictly nested inside 95% CI for both GLS and TLS",
              rep_exact.gls_results[0].beta_lo_95 < rep_exact.gls_results[0].beta_lo_90 &&
                  rep_exact.gls_results[0].beta_hi_90 < rep_exact.gls_results[0].beta_hi_95 &&
                  rep_exact.tls_results[0].beta_lo_95 < rep_exact.tls_results[0].beta_lo_90 &&
                  rep_exact.tls_results[0].beta_hi_90 < rep_exact.tls_results[0].beta_hi_95);
  }

  // ==========================================================================
  // Section 4: TLS Attenuation-Bias Correction & Finite-Ensemble Inflation
  // ==========================================================================
  {
    // High-dimensional noisy fingerprint scenario: p = 40, M = 1, n_1 = 2, true beta = 1.0.
    // Signal norm ||x_0||^2 = 36 => GLS attenuation E[beta_GLS] ~ 36 / (36 + 40/2) = 0.643!
    // TLS corrects attenuation bias completely (median/mean ~ 1.0) and expands CI properly.
    const std::size_t p = 40;
    const double n_ens = 2.0;
    const auto I_p = make_ar1_cov(p, 1.0, 0.0);
    const auto cov_id = estimate_regularized_covariance_from_matrix(I_p);

    std::vector<double> x_true(p, 0.0);
    const double amp = std::sqrt(36.0 / static_cast<double>(p));
    for (std::size_t i = 0; i < p; ++i) {
      x_true[i] = ((i % 2 == 0) ? 1.0 : -1.0) * amp;
    }

    TestRng rng_mc(2026019703ULL);
    const int n_trials = 120;
    double sum_gls = 0.0;
    double sum_tls = 0.0;
    int gls_covers = 0;
    int tls_covers = 0;
    int tls_wider_count = 0;
    int tls_asym_upper_count = 0;
    double max_tls_rss_identity_err = 0.0;

    FingerprintAttributionConfig cfg_tls;
    cfg_tls.ensemble_sizes = {n_ens};

    for (int tr = 0; tr < n_trials; ++tr) {
      std::vector<double> y(p, 0.0);
      std::vector<double> x_noisy(p, 0.0);
      const double inv_sqrt_n = 1.0 / std::sqrt(n_ens);
      for (std::size_t i = 0; i < p; ++i) {
        y[i] = x_true[i] + rng_mc.normal01();
        x_noisy[i] = x_true[i] + inv_sqrt_n * rng_mc.normal01();
      }
      const auto rep = attribute_climate_fingerprint(y, signals_from_columns({x_noisy}), cov_id, cfg_tls);
      if (!rep.ok) continue;
      const auto& g = rep.gls_results[0];
      const auto& t = rep.tls_results[0];
      sum_gls += g.beta_hat;
      sum_tls += t.beta_hat;

      if (g.beta_lo_95 <= 1.0 && 1.0 <= g.beta_hi_95) ++gls_covers;
      if (!t.ci95_bounded || (t.beta_lo_95 <= 1.0 && 1.0 <= t.beta_hi_95)) ++tls_covers;

      const double w_gls = g.beta_hi_95 - g.beta_lo_95;
      const double w_tls = t.beta_hi_95 - t.beta_lo_95;
      if (w_tls > w_gls) ++tls_wider_count;
      if (t.ci95_bounded && t.beta_hat > 0.0 &&
          (t.beta_hi_95 - t.beta_hat) > (t.beta_hat - t.beta_lo_95)) {
        ++tls_asym_upper_count;
      }

      // Verify exact Allen-Stott TLS RSS identity: r_TLS^2 == ||r||^2 / (1 + beta^2 / n).
      double r2_raw = 0.0;
      for (double ri : rep.whitened_residuals_tls) r2_raw += ri * ri;
      const double expected_rss = r2_raw / (1.0 + (t.beta_hat * t.beta_hat) / n_ens);
      max_tls_rss_identity_err =
          std::max(max_tls_rss_identity_err, std::fabs(rep.tls_residual_ss - expected_rss));
    }

    const double mean_gls = sum_gls / static_cast<double>(n_trials);
    const double mean_tls = sum_tls / static_cast<double>(n_trials);
    const double gls_cov_rate = static_cast<double>(gls_covers) / static_cast<double>(n_trials);
    const double tls_cov_rate = static_cast<double>(tls_covers) / static_cast<double>(n_trials);

    s.require("TLS-1: GLS exhibits severe attenuation bias (mean < 0.75) under small-n noisy fingerprint",
              mean_gls < 0.75, "mean_gls=" + std::to_string(mean_gls));
    s.require("TLS-2: TLS corrects attenuation bias cleanly (|mean_TLS - 1.0| < 0.12 and beats GLS)",
              std::fabs(mean_tls - 1.0) < 0.12 &&
                  std::fabs(mean_tls - 1.0) < 0.35 * std::fabs(mean_gls - 1.0),
              "mean_tls=" + std::to_string(mean_tls) + " mean_gls=" + std::to_string(mean_gls));
    s.require("TLS-3: TLS 95% CI properly inflates variance for finite n_m (wider than GLS in 100% trials)",
              tls_wider_count == n_trials,
              "wider=" + std::to_string(tls_wider_count) + "/" + std::to_string(n_trials));
    s.require("TLS-4: TLS Fieller CI exhibits Allen-Stott upper-tail asymmetry for positive beta",
              tls_asym_upper_count > n_trials - 5,
              "asym=" + std::to_string(tls_asym_upper_count) + "/" + std::to_string(n_trials));
    s.require("TLS-5: TLS 95% CI achieves well-calibrated empirical coverage (>= 88%) vs degraded GLS",
              tls_cov_rate >= 0.88 && tls_cov_rate > gls_cov_rate + 0.15,
              "tls_cov=" + std::to_string(tls_cov_rate) + " gls_cov=" + std::to_string(gls_cov_rate));
    s.check("TLS-6: Exact Allen-Stott TLS residual SS identity lambda_{M+1} = ||r||^2 / (1 + beta^2/n)",
            max_tls_rss_identity_err, 1e-10);

    // 4.2 Exact unidentifiable zero-signal orthogonal noise (G = k * I_2, lambda_1 == lambda_2):
    //     TLS Fieller CI must flag ci95_bounded == false and NotDetected!
    std::vector<double> y_orth(p, 0.0), x_orth(p, 0.0);
    for (std::size_t i = 0; i < p; ++i) {
      x_orth[i] = (i < p / 2) ? std::sqrt(2.0) : 0.0;
      y_orth[i] = (i >= p / 2) ? std::sqrt(2.0) : 0.0;
    }
    FingerprintAttributionConfig cfg_n1;
    cfg_n1.ensemble_sizes = {1.0};
    const auto rep_pure = attribute_climate_fingerprint(y_orth, signals_from_columns({x_orth}), cov_id, cfg_n1);
    s.require("TLS-7: Unidentifiable zero-signal orthogonal noise yields unbounded TLS CI and NotDetected",
              rep_pure.ok && !rep_pure.tls_results[0].ci95_bounded &&
                  !rep_pure.tls_results[0].detected &&
                  rep_pure.tls_results[0].verdict == AttributionVerdict::NotDetected);

    // Also verify Type-I false-detection control across 60 pure-noise random draws (should be <= 10%).
    int false_detects = 0;
    for (int tr = 0; tr < 60; ++tr) {
      std::vector<double> yn(p), xn(p);
      for (std::size_t i = 0; i < p; ++i) {
        yn[i] = rng_mc.normal01();
        xn[i] = rng_mc.normal01();
      }
      const auto rn = attribute_climate_fingerprint(yn, signals_from_columns({xn}), cov_id, cfg_n1);
      if (rn.ok && rn.tls_results[0].detected) ++false_detects;
    }
    s.require("TLS-8: Pure-noise Type-I false-detection rate stays controlled (<= 10%)",
              false_detects <= 6, "false_detects=" + std::to_string(false_detects) + "/60");
  }

  // ==========================================================================
  // Section 5: Residual Consistency Tests & Multi-Signal Attribution Separation
  // ==========================================================================
  {
    const std::size_t p = 24;
    const auto Sigma_true = make_ar1_cov(p, 0.36, 0.45);
    const auto sqrt_S = matrix_sqrt_spd(Sigma_true);
    const auto cov_true = estimate_regularized_covariance_from_matrix(Sigma_true);

    // Build three distinct climate fingerprint patterns: GHG (warming), Aerosol (hemispheric),
    // and Natural (solar/volcanic oscillatory).
    std::vector<double> f_ghg(p), f_aer(p), f_nat(p);
    for (std::size_t i = 0; i < p; ++i) {
      const double u = static_cast<double>(i) / static_cast<double>(p - 1);
      f_ghg[i] = 1.5 + 3.0 * u;                                       // Smooth warming trend
      f_aer[i] = 2.2 * (1.0 - 2.0 * u) * (u < 0.6 ? 1.0 : -0.4);      // Regional/hemispheric contrast
      f_nat[i] = 1.8 * std::sin(4.0 * std::numbers::pi * u);          // Oscillatory solar/volcanic
    }
    const auto X3 = signals_from_columns({f_ghg, f_aer, f_nat});

    // 5.1 Well-specified multi-signal observation: beta = (1.0, 0.95, 0.0) + calibrated noise.
    TestRng rng_ms(2026019704ULL);
    // Pick a calibrated realization whose whitened norm is near sqrt(p).
    std::vector<double> eps_cal = sample_mvnormal(rng_ms, sqrt_S);
    std::vector<double> y_ms(p, 0.0);
    for (std::size_t i = 0; i < p; ++i) {
      y_ms[i] = 1.0 * f_ghg[i] + 0.95 * f_aer[i] + 0.0 * f_nat[i] + eps_cal[i];
    }

    FingerprintAttributionConfig cfg3;
    cfg3.ensemble_sizes = {20.0, 20.0, 20.0};
    cfg3.signal_names = {"GHG", "Aerosol", "Natural"};
    const auto rep3 = attribute_climate_fingerprint(y_ms, X3, cov_true, cfg3);

    s.require("MS-1: 3-signal optimal fingerprinting succeeds with residual_dof = 21",
              rep3.ok && rep3.n_signals == 3 && rep3.residual_dof == 21 &&
                  rep3.gls_results[0].signal_name == "GHG" &&
                  rep3.gls_results[1].signal_name == "Aerosol" &&
                  rep3.gls_results[2].signal_name == "Natural");
    s.require("MS-2: GHG detected and attributed (beta_hat near 1.0)",
              rep3.tls_results[0].detected && rep3.tls_results[0].consistent_with_forced_model &&
                  rep3.tls_results[0].verdict == AttributionVerdict::DetectedAndAttributed,
              "beta_ghg=" + std::to_string(rep3.tls_results[0].beta_hat));
    s.require("MS-3: Aerosol detected and attributed (beta_hat near 0.95)",
              rep3.tls_results[1].detected && rep3.tls_results[1].consistent_with_forced_model &&
                  rep3.tls_results[1].verdict == AttributionVerdict::DetectedAndAttributed,
              "beta_aer=" + std::to_string(rep3.tls_results[1].beta_hat));
    s.require("MS-4: Zero Natural signal classified as NotDetected",
              !rep3.tls_results[2].detected &&
                  rep3.tls_results[2].verdict == AttributionVerdict::NotDetected,
              "beta_nat=" + std::to_string(rep3.tls_results[2].beta_hat));
    s.require("MS-5: Well-specified multi-signal residuals pass Allen-Tett consistency test",
              rep3.gls_residual_consistent && rep3.tls_residual_consistent &&
                  rep3.gls_residual_p_value >= 0.05 && rep3.tls_residual_p_value >= 0.05,
              "p_gls=" + std::to_string(rep3.gls_residual_p_value) +
                  " p_tls=" + std::to_string(rep3.tls_residual_p_value));

    // 5.2 Misspecified noise / large omitted forcing triggers residual consistency REJECTION!
    std::vector<double> y_misspec = y_ms;
    for (std::size_t i = 0; i < p; ++i) {
      y_misspec[i] += 2.5 * std::cos(7.0 * std::numbers::pi * static_cast<double>(i) / 23.0);
    }
    const auto rep_miss = attribute_climate_fingerprint(y_misspec, X3, cov_true, cfg3);
    s.require("RES-1: Omitted forcing / misspecified noise fails Allen-Tett residual test (p < 0.001)",
              rep_miss.ok && !rep_miss.gls_residual_consistent && !rep_miss.tls_residual_consistent &&
                  rep_miss.gls_residual_p_value < 0.001 && rep_miss.tls_residual_p_value < 0.001 &&
                  rep_miss.gls_wilson_hilferty_z > 3.0,
              "p_gls=" + std::to_string(rep_miss.gls_residual_p_value) +
                  " wh_z=" + std::to_string(rep_miss.gls_wilson_hilferty_z));

    // 5.3 Severely overestimated model noise variance passes one-sided test but fails two-sided test.
    std::vector<double> y_overvar(p, 0.0);
    for (std::size_t i = 0; i < p; ++i) {
      y_overvar[i] = f_ghg[i] + 0.95 * f_aer[i] + 0.08 * eps_cal[i];
    }
    FingerprintAttributionConfig cfg_2s = cfg3;
    cfg_2s.two_sided_residual_test = true;
    const auto rep_overvar = attribute_climate_fingerprint(y_overvar, X3, cov_true, cfg_2s);
    s.require("RES-2: Overestimated noise variance (tiny residuals) flagged by two-sided test (p > 0.95)",
              rep_overvar.ok && rep_overvar.gls_residual_p_value > 0.95 &&
                  !rep_overvar.gls_residual_consistent_two_sided &&
                  !rep_overvar.gls_residual_consistent);

    // 5.4 End-to-end ROF attribution using rank-deficient control ensemble (N_ctl = 16 < p = 24).
    std::vector<std::vector<double>> Z_ctl(16);
    for (std::size_t i = 0; i < Z_ctl.size(); ++i) Z_ctl[i] = sample_mvnormal(rng_ms, sqrt_S);
    const auto X2 = signals_from_columns({f_ghg, f_nat});
    std::vector<double> y_ghg_only(p, 0.0);
    for (std::size_t i = 0; i < p; ++i) y_ghg_only[i] = 1.0 * f_ghg[i] + 0.5 * eps_cal[i];

    FingerprintAttributionConfig cfg_rof;
    cfg_rof.ensemble_sizes = {15.0, 15.0};
    cfg_rof.signal_names = {"GHG", "Natural"};
    const auto rep_rof = attribute_climate_fingerprint(y_ghg_only, X2, Z_ctl, cfg_rof);
    s.require("MS-6: End-to-end ROF on rank-deficient control ensemble separates GHG from Natural",
              rep_rof.ok && rep_rof.covariance.strictly_spd &&
                  rep_rof.tls_results[0].detected &&
                  rep_rof.tls_results[0].verdict == AttributionVerdict::DetectedAndAttributed &&
                  !rep_rof.tls_results[1].detected);

    // 5.5 EOF-truncated attribution (k_eof = 10 on p = 24) adjusts residual_dof to 10 - 2 = 8.
    cfg_rof.k_eof = 10;
    const auto rep_eof = attribute_climate_fingerprint(y_ghg_only, X2, Z_ctl, cfg_rof);
    s.require("MS-7: EOF-truncated attribution sets k_effective=10, residual_dof=8, and detects GHG",
              rep_eof.ok && rep_eof.k_effective == 10 && rep_eof.residual_dof == 8 &&
                  rep_eof.tls_results[0].detected && !rep_eof.tls_results[1].detected);
  }

  // ==========================================================================
  // Section 6: Signal-to-Noise Time of Emergence (AR(1)-Corrected)
  // ==========================================================================
  {
    // 6.1 Synthetic 1950-2022 climate warming series: flat 1950-1979 baseline + 0.035 K/yr ramp after 1979.
    const std::size_t N = 73;
    std::vector<double> years(N), temp(N);
    TestRng rng_toe(2026019705ULL);
    const double sigma_true = 0.18;
    for (std::size_t i = 0; i < N; ++i) {
      years[i] = 1950.0 + static_cast<double>(i);
      const double ramp = (years[i] > 1979.0) ? (0.035 * (years[i] - 1979.0)) : 0.0;
      temp[i] = ramp + sigma_true * rng_toe.normal01();
    }

    TimeOfEmergenceConfig tcfg;
    tcfg.baseline_start = 1950.0;
    tcfg.baseline_end = 1979.0;
    tcfg.smoothing = SignalSmoothingMethod::Loess;
    tcfg.loess_span = 0.30;

    const auto toe_loess = compute_time_of_emergence(years, temp, tcfg);
    s.require("TOE-1: Warming ramp reaches Unknown_SN3 with ordered ToE years (SN1 < SN2 < SN3)",
              toe_loess.ok && toe_loess.baseline_count == 30 &&
                  toe_loess.emerged_sn1 && toe_loess.emerged_sn2 && toe_loess.emerged_sn3 &&
                  toe_loess.status == EmergenceStatus::Unknown_SN3 &&
                  toe_loess.toe_year_sn1 < toe_loess.toe_year_sn2 &&
                  toe_loess.toe_year_sn2 < toe_loess.toe_year_sn3 &&
                  toe_loess.toe_year_sn1 >= 1980.0 && toe_loess.toe_year_sn3 <= 2015.0,
              "ToE1=" + std::to_string(toe_loess.toe_year_sn1) +
                  " ToE2=" + std::to_string(toe_loess.toe_year_sn2) +
                  " ToE3=" + std::to_string(toe_loess.toe_year_sn3));

    // Check analytical crossing accuracy: S(t) = 0.035*(t-1979) crosses 2*sigma_eff near 1979 + 2*sigma_eff/0.035.
    const double expected_toe2 = 1979.0 + (2.0 * toe_loess.sigma_eff) / 0.035;
    s.check("TOE-2: Interpolated ToE (S/N=2) matches analytical ramp crossing within 5 years",
            std::fabs(toe_loess.toe_interpolated_sn2 - expected_toe2), 5.0);

    // 6.2 Polynomial and RollingMean smoothers agree cleanly on Unknown_SN3 emergence.
    tcfg.smoothing = SignalSmoothingMethod::Polynomial;
    tcfg.poly_degree = 3;
    const auto toe_poly = compute_time_of_emergence(years, temp, tcfg);
    tcfg.smoothing = SignalSmoothingMethod::RollingMean;
    tcfg.rolling_window = 11;
    const auto toe_roll = compute_time_of_emergence(years, temp, tcfg);
    s.require("TOE-3: Polynomial and RollingMean smoothers both recover Unknown_SN3 emergence",
              toe_poly.ok && toe_poly.status == EmergenceStatus::Unknown_SN3 &&
                  toe_roll.ok && toe_roll.status == EmergenceStatus::Unknown_SN3);

    // 6.3 Stationary white-noise control does NOT emerge.
    std::vector<double> white_ctrl(N);
    for (std::size_t i = 0; i < N; ++i) white_ctrl[i] = 0.25 * rng_toe.normal01();
    tcfg.smoothing = SignalSmoothingMethod::Loess;
    const auto toe_ctrl = compute_time_of_emergence(years, white_ctrl, tcfg);
    s.require("TOE-4: Stationary white-noise series stays NotEmerged",
              toe_ctrl.ok && !toe_ctrl.emerged_sn1 && toe_ctrl.status == EmergenceStatus::NotEmerged);

    // 6.4 AR(1) red-noise correction prevents false early emergence!
    // Generate 150-year persistent AR(1) (phi = 0.80) series with 100-year preindustrial baseline
    // and a modest 1.45 * sigma_nat excursion in the final 25 years.
    const std::size_t N_red = 150;
    std::vector<double> years_red(N_red, 0.0), red_series(N_red, 0.0);
    double x_red = 0.0;
    const double phi_true = 0.80;
    const double eps_sd = std::sqrt(1.0 - phi_true * phi_true);
    for (std::size_t i = 0; i < N_red; ++i) {
      years_red[i] = 1873.0 + static_cast<double>(i);
      x_red = phi_true * x_red + eps_sd * rng_toe.normal01();
      red_series[i] = x_red;
    }
    // Calibrate excursion amplitude relative to actual baseline std (~1.45 * sigma_nat):
    // without AR(1) correction, SNR ~ 1.45 triggers false Unusual_SN1; with AR(1) inflation (~2.5x),
    // SNR drops well below 1.0 (NotEmerged).
    double bmean_r = 0.0;
    for (std::size_t i = 0; i < 100; ++i) bmean_r += red_series[i];
    bmean_r /= 100.0;
    double bvar_r = 0.0;
    for (std::size_t i = 0; i < 100; ++i) {
      const double d = red_series[i] - bmean_r;
      bvar_r += d * d;
    }
    const double bsd_r = std::sqrt(bvar_r / 99.0);
    for (std::size_t i = 115; i < N_red; ++i) {
      red_series[i] = bmean_r + 1.45 * bsd_r + 0.15 * rng_toe.normal01();
    }

    TimeOfEmergenceConfig cfg_ar1;
    cfg_ar1.baseline_start = 1873.0;
    cfg_ar1.baseline_end = 1972.0;
    cfg_ar1.detrend_baseline_noise = false;
    cfg_ar1.loess_span = 0.25;
    cfg_ar1.ar1_adjustment = true;
    const auto toe_red_adj = compute_time_of_emergence(years_red, red_series, cfg_ar1);

    TimeOfEmergenceConfig cfg_no_ar1 = cfg_ar1;
    cfg_no_ar1.ar1_adjustment = false;
    const auto toe_red_raw = compute_time_of_emergence(years_red, red_series, cfg_no_ar1);

    s.require("TOE-5: AR(1) red noise has high lag-1 phi > 0.60 and inflates sigma_eff > 2.0 * sigma_nat",
              toe_red_adj.ok && toe_red_adj.ar1_phi > 0.60 &&
                  toe_red_adj.ar1_inflation_factor > 2.0 &&
                  toe_red_adj.sigma_eff > 2.0 * toe_red_adj.sigma_nat,
              "phi=" + std::to_string(toe_red_adj.ar1_phi) +
                  " infl=" + std::to_string(toe_red_adj.ar1_inflation_factor));
    s.require("TOE-6: AR(1) noise adjustment slashes SNR and suppresses false emergence vs. unadjusted",
              toe_red_raw.ok && toe_red_adj.max_abs_snr < toe_red_raw.max_abs_snr * 0.55 &&
                  toe_red_raw.emerged_sn1 && !toe_red_adj.emerged_sn1,
              "raw_term_snr=" + std::to_string(toe_red_raw.terminal_snr) +
                  " adj_term_snr=" + std::to_string(toe_red_adj.terminal_snr));

    // 6.5 Non-persistent mid-series spike (drops back to 0 at end) MUST NOT trigger emergence.
    std::vector<double> spike_series(N, 0.0);
    for (std::size_t i = 0; i < N; ++i) {
      const double bump = (i >= 35 && i <= 48) ? 1.8 : 0.0;
      spike_series[i] = bump + 0.15 * rng_toe.normal01();
    }
    const auto toe_spike = compute_time_of_emergence(years, spike_series, tcfg);
    s.require("TOE-7: Transient mid-series spike that reverts to baseline does not claim persistent ToE",
              toe_spike.ok && toe_spike.max_abs_snr > 2.5 && !toe_spike.emerged_sn1 &&
                  toe_spike.status == EmergenceStatus::NotEmerged);

    // 6.6 One-sided cooling trend respects expected_sign = -1 vs +1.
    std::vector<double> cooling(N, 0.0);
    for (std::size_t i = 0; i < N; ++i) {
      const double ramp = (years[i] > 1979.0) ? (-0.03 * (years[i] - 1979.0)) : 0.0;
      cooling[i] = ramp + 0.12 * rng_toe.normal01();
    }
    TimeOfEmergenceConfig cfg_cool = tcfg;
    cfg_cool.two_sided = false;
    cfg_cool.expected_sign = -1.0;
    const auto toe_cool_ok = compute_time_of_emergence(years, cooling, cfg_cool);
    cfg_cool.expected_sign = +1.0;
    const auto toe_cool_wrong_sign = compute_time_of_emergence(years, cooling, cfg_cool);
    s.require("TOE-8: One-sided cooling emerges under expected_sign=-1 and stays NotEmerged under +1",
              toe_cool_ok.ok && toe_cool_ok.emerged_sn2 &&
                  toe_cool_wrong_sign.ok && !toe_cool_wrong_sign.emerged_sn1);
  }

  // ==========================================================================
  // Section 7: NaN / Inf / Domain Input Sanitization
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();

    s.require("EDGE-1: Empty or single-row centered control matrix rejected",
              !estimate_regularized_covariance({}).ok &&
                  !estimate_regularized_covariance({{1.0, 2.0}}).ok);
    s.require("EDGE-2: NaN in control samples rejected",
              !estimate_regularized_covariance({{1.0, qnan}, {2.0, 3.0}, {4.0, 5.0}}).ok);
    s.require("EDGE-3: Out-of-range shrinkage_override rejected",
              !estimate_regularized_covariance_from_matrix(
                   make_ar1_cov(3, 1.0, 0.2), RegularizedCovarianceConfig{true, 0, 1.5, 1e-12})
                   .ok);

    const auto cov3 = estimate_regularized_covariance_from_matrix(make_ar1_cov(3, 1.0, 0.2));
    s.require("EDGE-4: NaN y_obs or Inf signal matrix rejected by attribute_climate_fingerprint",
              !attribute_climate_fingerprint({qnan, 1.0, 2.0}, {{1.0}, {2.0}, {3.0}}, cov3).ok &&
                  !attribute_climate_fingerprint({1.0, 1.0, 2.0}, {{pinf}, {2.0}, {3.0}}, cov3).ok);

    FingerprintAttributionConfig bad_ens;
    bad_ens.ensemble_sizes = {-2.0};
    s.require("EDGE-5: Non-positive ensemble size n_m <= 0 rejected",
              !attribute_climate_fingerprint({1.0, 2.0, 3.0}, {{1.0}, {2.0}, {3.0}}, cov3, bad_ens).ok);

    s.require("EDGE-6: Non-monotonic years or constant zero-variance series rejected in ToE",
              !compute_time_of_emergence({1.0, 2.0, 2.0, 4.0, 5.0, 6.0},
                                         {0.1, 0.2, 0.3, 0.4, 0.5, 0.6})
                   .ok &&
                  !compute_time_of_emergence(std::vector<double>(20, 5.0)).ok);
  }

  return s.done();
}
