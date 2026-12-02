// Comprehensive pure C++20 verification suite for climate::predictability (ADR 0195):
//   (1) Ensemble Skill Verification: O(M log M) vs O(M^2) empirical CRPS, analytical
//       Gaussian CRPS, exact Murphy (1973) Brier decomposition, calibrated vs under/over-
//       dispersive SSR & strict CRPS propriety, Lorenz (1982) & Dalcher-Kalnay (1987)
//       error-growth saturation fits, and multi-lead AIGEFS-style verification
//   (2) Chaotic Predictability: Single-scale Lorenz-96 (K=40, F=8; K=8, F=8; laminar F=0.5)
//       and two-scale Lorenz-96 Lyapunov spectra, exact phase-space divergence identity,
//       Kaplan-Yorke D_KY, Kolmogorov-Sinai h_KS, error doubling time tau_2, and
//       Toth-Kalnay bred-vector growth rate, alignment, & Patil BV dimension
//   (3) Spectral Error Cascade: Arbitrary-length 1D zonal (n_lon=360 Bluestein FFT) and
//       2D isotropic (48x96) spectra, Parseval identity, k^-3 vs k^-5/3 inertial slopes,
//       upscale saturation wavenumber cascade k_sat(t), and synoptic-vs-planetary ratio
//   (4) Renormalized Subgrid-Scale Closure: Two-scale Lorenz-96 cubic polynomial + AR(1)
//       Mori-Zwanzig red-noise memory fit and head-to-head ensemble hindcasts proving
//       strict reduction in RMSE & CRPS and extension of predictability horizon T_pred
//   (5) Edge-Case & Adversarial NaN/Inf Safety Fortress

#include <climate/predictability/predictability.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <vector>

using namespace climate::predictability;

namespace {

bool vec_finite(const std::vector<double>& v) {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

// Reference O(M^2) brute-force empirical CRPS for exact verification against O(M log M).
double empirical_crps_bruteforce(const std::vector<double>& members, double obs) {
  const std::size_t m = members.size();
  if (m == 0) return 0.0;
  double t1 = 0.0;
  for (double x : members) t1 += std::fabs(x - obs);
  t1 /= static_cast<double>(m);
  double t2 = 0.0;
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j < m; ++j) {
      t2 += std::fabs(members[i] - members[j]);
    }
  }
  t2 /= (2.0 * static_cast<double>(m) * static_cast<double>(m));
  return t1 - t2;
}

// Synthesize a real 1D periodic field of arbitrary length N with exact one-sided power
// spectrum E(k) = amp_k^2 (for k = 1 .. floor((N-1)/2)) and deterministic random phases.
std::vector<double> synth_1d_spectrum(std::size_t n,
                                      const std::vector<double>& target_E,
                                      DeterministicRng& rng) {
  std::vector<double> x(n, 0.0);
  const std::size_t k_max = std::min(target_E.size() - 1, (n - 1) / 2);
  for (std::size_t k = 1; k <= k_max; ++k) {
    if (target_E[k] <= 0.0) continue;
    // E(k) = (1/2) A_k^2 for a pure sinusoid A_k cos(2*pi*k*j/N + phi_k) => A_k = sqrt(2 * E(k)).
    const double amp = std::sqrt(2.0 * target_E[k]);
    const double phase = 2.0 * std::numbers::pi * rng.uniform01();
    const double freq = 2.0 * std::numbers::pi * static_cast<double>(k) / static_cast<double>(n);
    for (std::size_t j = 0; j < n; ++j) {
      x[j] += amp * std::cos(freq * static_cast<double>(j) + phase);
    }
  }
  return x;
}

// Synthesize a 2D periodic field with exact isotropic radial spectrum by inverse 2D FFT.
std::vector<std::vector<double>> synth_2d_spectrum(std::size_t ny,
                                                   std::size_t nx,
                                                   const std::vector<double>& radial_amp,
                                                   DeterministicRng& rng) {
  std::vector<std::vector<calx::transforms::Complex>> F(
      ny, std::vector<calx::transforms::Complex>(nx, {0.0, 0.0}));
  const std::size_t k_cap = radial_amp.size() - 1;
  // Populate Hermitian-symmetric spectrum so inverse 2D FFT is purely real.
  for (std::size_t i = 0; i < ny; ++i) {
    const std::size_t ic = (ny - i) % ny;
    const double ky = static_cast<double>(std::min(i, ny - i));
    for (std::size_t j = 0; j < nx; ++j) {
      const std::size_t jc = (nx - j) % nx;
      if (i > ic || (i == ic && j > jc)) continue;
      if (i == 0 && j == 0) continue;
      const double kx = static_cast<double>(std::min(j, nx - j));
      const std::size_t kr = static_cast<std::size_t>(std::lround(std::hypot(ky, kx)));
      if (kr == 0 || kr > k_cap || radial_amp[kr] <= 0.0) continue;
      const double scale = radial_amp[kr] * static_cast<double>(ny * nx);
      if (i == ic && j == jc) {
        F[i][j] = {scale * (rng.uniform01() < 0.5 ? 1.0 : -1.0), 0.0};
      } else {
        const double ph = 2.0 * std::numbers::pi * rng.uniform01();
        const calx::transforms::Complex val(scale * std::cos(ph), scale * std::sin(ph));
        F[i][j] = val;
        F[ic][jc] = std::conj(val);
      }
    }
  }
  for (std::size_t i = 0; i < ny; ++i) calx::transforms::fft(F[i], true);
  std::vector<calx::transforms::Complex> col(ny);
  for (std::size_t j = 0; j < nx; ++j) {
    for (std::size_t i = 0; i < ny; ++i) col[i] = F[i][j];
    calx::transforms::fft(col, true);
    for (std::size_t i = 0; i < ny; ++i) F[i][j] = col[i];
  }
  std::vector<std::vector<double>> out(ny, std::vector<double>(nx, 0.0));
  for (std::size_t i = 0; i < ny; ++i) {
    for (std::size_t j = 0; j < nx; ++j) out[i][j] = F[i][j].real();
  }
  return out;
}

bool skill_finite(const EnsembleSkillReport& r) {
  return std::isfinite(r.mean_crps) && std::isfinite(r.rmse) && std::isfinite(r.mae) &&
         std::isfinite(r.bias) && std::isfinite(r.rms_spread) &&
         std::isfinite(r.spread_skill_ratio) && std::isfinite(r.unbiased_spread_skill_ratio) &&
         std::isfinite(r.acc) && std::isfinite(r.brier_score) &&
         std::isfinite(r.brier_skill_score) && std::isfinite(r.brier_reliability) &&
         std::isfinite(r.brier_resolution) && std::isfinite(r.brier_uncertainty) &&
         std::isfinite(r.brier_within_bin_term) && std::isfinite(r.decorrelation_time_tau) &&
         std::isfinite(r.predictability_horizon);
}

bool chaos_finite(const ChaoticPredictabilityReport& r) {
  return std::isfinite(r.max_lyapunov) && std::isfinite(r.sum_lyapunov) &&
         std::isfinite(r.theoretical_divergence) && std::isfinite(r.divergence_error) &&
         std::isfinite(r.kaplan_yorke_dim) && std::isfinite(r.ks_entropy) &&
         std::isfinite(r.error_doubling_time) && std::isfinite(r.bred_vector_growth_rate) &&
         std::isfinite(r.bred_vector_alignment) && std::isfinite(r.bred_vector_effective_dim) &&
         std::isfinite(r.bred_vector_lyapunov_alignment) && vec_finite(r.lyapunov_spectrum) &&
         vec_finite(r.final_state);
}

bool cascade_finite(const SpectralErrorCascadeReport& r) {
  if (!std::isfinite(r.parseval_max_error) || !std::isfinite(r.inertial_slope) ||
      !std::isfinite(r.upscale_cascade_speed) || !std::isfinite(r.upscale_log_cascade_rate) ||
      !vec_finite(r.wavenumbers) || !vec_finite(r.signal_spectrum)) {
    return false;
  }
  for (const auto& lp : r.leads) {
    if (!std::isfinite(lp.lead_time) || !std::isfinite(lp.total_signal_energy) ||
        !std::isfinite(lp.total_error_energy) || !std::isfinite(lp.saturation_wavenumber) ||
        !std::isfinite(lp.planetary_error) || !std::isfinite(lp.synoptic_error) ||
        !std::isfinite(lp.synoptic_to_planetary_ratio) ||
        !std::isfinite(lp.normalized_synoptic_to_planetary_ratio) ||
        !vec_finite(lp.error_spectrum) || !vec_finite(lp.saturation_ratio_by_k)) {
      return false;
    }
  }
  return true;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // (1) Ensemble Verification: CRPS, Murphy Brier, SSR/ACC, Lorenz Fit
  // ==========================================================================

  // 1-4. Exact O(M log M) empirical CRPS vs brute-force O(M^2) and analytical Gaussian CRPS.
  {
    DeterministicRng rng(2026019510ULL);
    double max_crps_diff = 0.0;
    for (int trial = 0; trial < 50; ++trial) {
      const std::size_t m = static_cast<std::size_t>(1 + (trial % 37));
      const double offset = (trial % 2 == 0) ? 300.0 : 0.0; // Test Kelvin-scale cancellation resistance
      std::vector<double> mem(m);
      for (std::size_t k = 0; k < m; ++k) mem[k] = offset + 3.5 * rng.normal01();
      const double obs = offset + 3.5 * rng.normal01();
      const double fast = empirical_crps_single(mem, obs);
      const double brute = empirical_crps_bruteforce(mem, obs);
      max_crps_diff = std::max(max_crps_diff, std::fabs(fast - brute));
    }
    s.check("O(M log M) empirical CRPS matches O(M^2) brute-force across 50 ensembles",
            max_crps_diff, 1e-12);

    // Exact closed-form Gaussian CRPS at z = 0 and deterministic sigma -> 0 limit.
    const double sig = 2.4;
    const double expected_z0 = sig * (std::numbers::sqrt2 - 1.0) / std::sqrt(std::numbers::pi);
    s.check("Analytical Gaussian CRPS at y = mu matches sigma*(sqrt(2)-1)/sqrt(pi)",
            gaussian_crps_single(15.0, sig, 15.0) - expected_z0, 1e-14);

    s.check("Gaussian CRPS reduces to exact MAE |y - mu| as sigma -> 0",
            gaussian_crps_single(10.0, 0.0, 13.7) - 3.7, 1e-14);

    // Monte Carlo empirical CRPS (M = 4000) converges to analytical Gaussian CRPS.
    std::vector<double> mc_ens(4000);
    for (double& x : mc_ens) x = 2.5 + 1.8 * rng.normal01();
    const double obs_g = 4.1;
    const double emp_mc = empirical_crps_single(mc_ens, obs_g);
    const double ana_g = gaussian_crps_single(2.5, 1.8, obs_g);
    s.check("Large-M empirical CRPS converges to analytical Gaussian CRPS",
            emp_mc - ana_g, 0.025);
  }

  // 5-9. Exact Murphy (1973) Brier decomposition, calibrated vs misspecified ensemble skill.
  {
    DeterministicRng rng(2026019511ULL);
    const std::size_t N = 400;
    const std::size_t M = 25;

    // Generate AR(1) autocorrelated latent signal so tau_dec > 3.
    std::vector<double> signal(N, 0.0);
    double z = 0.0;
    for (std::size_t i = 0; i < N; ++i) {
      z = 0.8 * z + std::sqrt(1.0 - 0.8 * 0.8) * rng.normal01();
      signal[i] = 2.5 * z;
    }

    std::vector<double> obs(N, 0.0);
    std::vector<double> fcst_mean(N, 0.0);
    std::vector<double> fcst_sd_cal(N, 1.0);
    std::vector<double> fcst_sd_under(N, 0.3);
    std::vector<double> fcst_sd_over(N, 3.0);
    std::vector<std::vector<double>> members_cal(N, std::vector<double>(M, 0.0));

    for (std::size_t i = 0; i < N; ++i) {
      fcst_mean[i] = signal[i];
      obs[i] = signal[i] + 1.0 * rng.normal01();
      for (std::size_t m = 0; m < M; ++m) {
        members_cal[i][m] = fcst_mean[i] + 1.0 * rng.normal01();
      }
    }

    EnsembleSkillOptions opt;
    opt.event_threshold = 0.5;
    opt.brier_bins = 0; // Exact discrete Murphy bins for M-member ensemble

    const EnsembleSkillReport r_mem = evaluate_ensemble_skill(members_cal, obs, opt);
    const double murphy_err_mem = std::fabs(
        r_mem.brier_score - (r_mem.brier_reliability - r_mem.brier_resolution + r_mem.brier_uncertainty));

    s.check("Exact Murphy (1973) identity BS = REL - RES + UNC on M-member ensemble",
            murphy_err_mem, 1e-13);

    s.require("Discrete ensemble Murphy has zero within-bin term & positive BSS > 0.3",
              skill_finite(r_mem) && std::fabs(r_mem.brier_within_bin_term) < 1e-14 &&
                  r_mem.brier_skill_score > 0.3 && r_mem.acc > 0.85 &&
                  r_mem.unbiased_spread_skill_ratio > 0.85 &&
                  r_mem.unbiased_spread_skill_ratio < 1.15 &&
                  r_mem.decorrelation_time_tau > 3.0,
              "BSS=" + std::to_string(r_mem.brier_skill_score) +
                  ", SSR=" + std::to_string(r_mem.unbiased_spread_skill_ratio) +
                  ", tau=" + std::to_string(r_mem.decorrelation_time_tau));

    // Parametric Gaussian AIGEFS-style verification with 10 Brier bins.
    EnsembleSkillOptions opt_g = opt;
    opt_g.brier_bins = 10;
    const EnsembleSkillReport r_cal = evaluate_ensemble_skill(fcst_mean, fcst_sd_cal, obs, opt_g);
    const EnsembleSkillReport r_und = evaluate_ensemble_skill(fcst_mean, fcst_sd_under, obs, opt_g);
    const EnsembleSkillReport r_ovr = evaluate_ensemble_skill(fcst_mean, fcst_sd_over, obs, opt_g);

    s.check("Binned Gaussian Murphy & Stephenson exact decomposition identity",
            std::max(r_cal.brier_murphy.murphy_identity_error,
                     r_cal.brier_murphy.exact_decomposition_error),
            1e-13);

    s.require("Strict CRPS propriety: calibrated Gaussian ensemble beats both under- & over-dispersed",
              skill_finite(r_cal) && r_cal.is_parametric_gaussian &&
                  r_cal.mean_crps < r_und.mean_crps && r_cal.mean_crps < r_ovr.mean_crps &&
                  r_cal.spread_skill_ratio > 0.85 && r_cal.spread_skill_ratio < 1.15 &&
                  r_und.spread_skill_ratio < 0.45 && r_ovr.spread_skill_ratio > 2.2,
              "CRPS(cal/und/ovr)=" + std::to_string(r_cal.mean_crps) + "/" +
                  std::to_string(r_und.mean_crps) + "/" + std::to_string(r_ovr.mean_crps));

    // Climatology forecast has BSS ~ 0; inverted forecast has BSS < 0.
    std::vector<int> bin_out(N, 0);
    double o_bar = 0.0;
    for (std::size_t i = 0; i < N; ++i) {
      bin_out[i] = (obs[i] >= 0.5) ? 1 : 0;
      o_bar += static_cast<double>(bin_out[i]);
    }
    o_bar /= static_cast<double>(N);
    const BrierMurphyReport bm_clim = compute_brier_murphy(std::vector<double>(N, o_bar), bin_out);
    std::vector<double> inv_p(N);
    for (std::size_t i = 0; i < N; ++i) inv_p[i] = (bin_out[i] == 1) ? 0.1 : 0.9;
    const BrierMurphyReport bm_bad = compute_brier_murphy(inv_p, bin_out);
    s.require("Climatology forecast yields BSS=0, REL=0, RES=0; inverted forecast yields BSS < 0",
              std::fabs(bm_clim.brier_skill_score) < 1e-12 &&
                  std::fabs(bm_clim.reliability) < 1e-12 &&
                  std::fabs(bm_clim.resolution) < 1e-12 && bm_bad.brier_skill_score < -1.0);
  }

  // 10-12. Exact Lorenz (1982) & Dalcher-Kalnay (1987) error-growth fits + multi-lead AIGEFS flow.
  {
    // Exact pure logistic (alpha = 0).
    const double lam_true = 0.75;
    const double einf_true = 5.0;
    const double e0_true = 0.15;
    std::vector<double> leads, rmse_log;
    for (int k = 0; k <= 16; ++k) {
      const double t = 0.5 * static_cast<double>(k);
      leads.push_back(t);
      const double e_t = einf_true / (1.0 + (einf_true / e0_true - 1.0) * std::exp(-lam_true * t));
      rmse_log.push_back(e_t);
    }
    LorenzErrorGrowthOptions lopt;
    lopt.allow_model_error_alpha = false;
    const LorenzErrorGrowthReport lg_log = fit_lorenz_error_growth(leads, rmse_log, {}, lopt);
    const double target_log = einf_true / std::numbers::sqrt2;
    const double tpred_exact =
        std::log(((einf_true - e0_true) * target_log) / (e0_true * (einf_true - target_log))) /
        lam_true;

    s.check("Lorenz (1982) logistic fit recovers exact lambda, E_inf, and T_pred",
            std::max({std::fabs(lg_log.lambda - lam_true),
                      std::fabs(lg_log.e_inf - einf_true),
                      std::fabs(lg_log.predictability_horizon - tpred_exact)}),
            1e-5);

    // Exact Dalcher-Kalnay (alpha_model = 0.30 > 0).
    const double lam_dk = 0.55;
    const double einf_dk = 4.0;
    const double alp_dk = 0.30;
    const double e0_dk = 0.10;
    std::vector<double> rmse_dk;
    for (double t : leads) {
      rmse_dk.push_back(detail::eval_lorenz_riccati(t, 0.0, lam_dk, einf_dk, alp_dk, e0_dk));
    }
    LorenzErrorGrowthOptions dk_opt;
    dk_opt.allow_model_error_alpha = true;
    const LorenzErrorGrowthReport lg_dk = fit_lorenz_error_growth(leads, rmse_dk, {}, dk_opt);
    s.require("Dalcher-Kalnay (alpha > 0) fit recovers positive model-error rate with R^2 > 0.9999",
              lg_dk.converged && lg_dk.alpha_model > 0.1 && lg_dk.fit_rmse < 1e-3 &&
                  lg_dk.r_squared > 0.9999 && lg_dk.asymptotic_error_e_plus > einf_dk,
              "alpha=" + std::to_string(lg_dk.alpha_model) +
                  ", fit_rmse=" + std::to_string(lg_dk.fit_rmse));

    // Multi-lead parametric Gaussian (AIGEFS-style) synthetic forecast suite.
    DeterministicRng rng(2026019512ULL);
    const std::vector<double> ml_leads = {0.5, 1.0, 2.0, 3.0, 4.0, 6.0, 8.0, 10.0};
    const std::size_t n_pts = 150;
    std::vector<std::vector<double>> ml_means(ml_leads.size(), std::vector<double>(n_pts));
    std::vector<std::vector<double>> ml_sds(ml_leads.size(), std::vector<double>(n_pts));
    std::vector<std::vector<double>> ml_obs(ml_leads.size(), std::vector<double>(n_pts));

    for (std::size_t l = 0; l < ml_leads.size(); ++l) {
      const double t = ml_leads[l];
      const double err_sd = 3.0 / (1.0 + (3.0 / 0.25 - 1.0) * std::exp(-0.55 * t));
      const double sig_sd = 2.5;
      for (std::size_t i = 0; i < n_pts; ++i) {
        const double truth = sig_sd * rng.normal01();
        const double rho = std::exp(-0.35 * t);
        const double fcst = rho * truth + std::sqrt(std::max(0.0, 1.0 - rho * rho)) * err_sd * rng.normal01();
        ml_obs[l][i] = truth;
        ml_means[l][i] = fcst;
        ml_sds[l][i] = std::max(0.1, err_sd);
      }
    }
    const MultiLeadEnsembleSkillReport ml_rep =
        evaluate_ensemble_skill_by_lead(ml_leads, ml_means, ml_sds, ml_obs);
    s.require("Multi-lead Gaussian AIGEFS verification tracks growing RMSE/CRPS, decaying ACC & T_pred",
              ml_rep.n_leads == 8 && ml_rep.is_parametric_gaussian &&
                  ml_rep.rmse_by_lead.back() > 3.0 * ml_rep.rmse_by_lead.front() &&
                  ml_rep.crps_by_lead.back() > 3.0 * ml_rep.crps_by_lead.front() &&
                  ml_rep.acc_by_lead.front() > 0.7 && ml_rep.acc_by_lead.back() < 0.3 &&
                  ml_rep.predictability_horizon > 2.0 && ml_rep.predictability_horizon < 10.0 &&
                  ml_rep.decorrelation_time_tau > 1.0,
              "T_pred=" + std::to_string(ml_rep.predictability_horizon) +
                  ", tau_dec=" + std::to_string(ml_rep.decorrelation_time_tau));
  }

  // ==========================================================================
  // (2) Chaotic Predictability: Single-Scale & Two-Scale Lorenz-96
  // ==========================================================================

  // 13-19. Canonical single-scale Lorenz-96 (K = 40, F = 8).
  {
    Lorenz96Params p40;
    p40.K = 40;
    p40.J = 0;
    p40.F = 8.0;
    p40.dt = 0.01;
    p40.spinup_time = 20.0;
    p40.integration_time = 60.0;
    p40.qr_interval_steps = 5;
    p40.n_bred_vectors = 5;
    p40.bred_cycles = 40;
    p40.bred_interval = 0.2;
    p40.bred_amplitude = 1e-3;
    p40.seed = 2026019520ULL;

    const ChaoticPredictabilityReport r40 = analyze_chaotic_predictability(p40);

    s.require("Lorenz-96 (K=40, F=8) chaotic report is finite and full 40-exponent spectrum computed",
              chaos_finite(r40) && r40.is_chaotic && !r40.is_two_scale &&
                  r40.n_exponents_computed == 40 && r40.lyapunov_spectrum.size() == 40);

    s.check("Lorenz-96 (K=40, F=8) leading Lyapunov exponent lambda_1 vs canonical ~1.67",
            r40.max_lyapunov - 1.67, 0.15);

    s.check("Lorenz-96 (K=40, F=8) exact phase-space divergence sum(lambda_i) = -40",
            r40.divergence_error, 0.15);

    s.require("Lorenz-96 (K=40, F=8) has ~13 positive exponents, D_KY ~ 27, h_KS ~ 11.7",
              r40.n_positive_exponents >= 12 && r40.n_positive_exponents <= 15 &&
                  r40.kaplan_yorke_dim > 24.5 && r40.kaplan_yorke_dim < 29.5 &&
                  r40.ks_entropy > 9.5 && r40.ks_entropy < 14.5,
              "n_pos=" + std::to_string(r40.n_positive_exponents) +
                  ", D_KY=" + std::to_string(r40.kaplan_yorke_dim) +
                  ", h_KS=" + std::to_string(r40.ks_entropy));

    s.check("Lorenz-96 (K=40, F=8) error doubling time tau_2 = ln(2)/lambda_1",
            r40.error_doubling_time - (std::numbers::ln2 / r40.max_lyapunov), 1e-13);

    s.require("Toth-Kalnay bred vectors grow at chaotic rate & align above isotropic baseline",
              r40.bred_vector_growth_rate > 1.0 && r40.bred_vector_growth_rate < 2.2 &&
                  r40.bred_vector_alignment > 0.25 &&
                  r40.bred_vector_lyapunov_alignment > 0.35 &&
                  r40.bred_vector_effective_dim >= 1.0 &&
                  r40.bred_vector_effective_dim < 4.2,
              "bv_rate=" + std::to_string(r40.bred_vector_growth_rate) +
                  ", align=" + std::to_string(r40.bred_vector_alignment) +
                  ", lv_align=" + std::to_string(r40.bred_vector_lyapunov_alignment) +
                  ", psi_BV=" + std::to_string(r40.bred_vector_effective_dim));
  }

  // 20-22. Small chaotic (K=8, F=8), laminar non-chaotic (K=8, F=0.5), and two-scale Lorenz-96.
  {
    Lorenz96Params p8;
    p8.K = 8;
    p8.J = 0;
    p8.F = 8.0;
    p8.spinup_time = 15.0;
    p8.integration_time = 50.0;
    p8.seed = 2026019521ULL;
    const ChaoticPredictabilityReport r8 = analyze_chaotic_predictability(p8);

    s.require("Canonical Lorenz-96 (K=8, F=8) is chaotic with lambda_1 > 1.1, sum = -8, D_KY in [4,6]",
              chaos_finite(r8) && r8.is_chaotic && r8.max_lyapunov > 1.1 &&
                  r8.divergence_error < 0.08 && r8.kaplan_yorke_dim > 4.0 &&
                  r8.kaplan_yorke_dim < 6.2,
              "l1=" + std::to_string(r8.max_lyapunov) + ", D_KY=" + std::to_string(r8.kaplan_yorke_dim));

    Lorenz96Params p_lam = p8;
    p_lam.F = 0.5;
    p_lam.integration_time = 25.0;
    const ChaoticPredictabilityReport r_lam = analyze_chaotic_predictability(p_lam);
    s.require("Laminar Lorenz-96 (K=8, F=0.5) is non-chaotic (lambda_1 < 0, D_KY=0, h_KS=0, div=-8)",
              chaos_finite(r_lam) && !r_lam.is_chaotic && r_lam.max_lyapunov < -0.1 &&
                  r_lam.n_positive_exponents == 0 && r_lam.kaplan_yorke_dim == 0.0 &&
                  r_lam.ks_entropy == 0.0 && r_lam.divergence_error < 0.05);

    Lorenz96Params p2s;
    p2s.K = 8;
    p2s.J = 4;
    p2s.F = 10.0;
    p2s.h = 1.0;
    p2s.c = 10.0;
    p2s.b = 10.0;
    p2s.dt = 0.005;
    p2s.spinup_time = 10.0;
    p2s.integration_time = 20.0;
    p2s.qr_interval_steps = 4;
    p2s.bred_cycles = 20;
    p2s.seed = 2026019522ULL;
    const ChaoticPredictabilityReport r2s = analyze_chaotic_predictability(p2s);

    s.require("Two-scale Lorenz-96 (K=8, J=4) is chaotic with exact divergence -K - c*K*J = -328",
              chaos_finite(r2s) && r2s.is_two_scale && r2s.state_dim == 40 && r2s.is_chaotic &&
                  r2s.max_lyapunov > 1.0 &&
                  std::fabs(r2s.theoretical_divergence + 328.0) < 1e-12 &&
                  r2s.divergence_error < 1.5,
              "l1=" + std::to_string(r2s.max_lyapunov) +
                  ", sum=" + std::to_string(r2s.sum_lyapunov));
  }

  // ==========================================================================
  // (3) Spectral Error Cascade (1D Zonal n_lon=360 & 2D Isotropic 48x96)
  // ==========================================================================

  // 23-28. 1D Zonal arbitrary-length n_lon=360 (Bluestein FFT): k^-3 slope & upscale cascade.
  {
    DeterministicRng rng(2026019530ULL);
    const std::size_t n_lon = 360;
    const std::size_t k_max = n_lon / 2;
    std::vector<double> sig_E(k_max + 1, 0.0);
    for (std::size_t k = 1; k <= k_max; ++k) {
      sig_E[k] = 100.0 * std::pow(static_cast<double>(k), -3.0);
    }

    const std::vector<double> leads = {1.0, 2.0, 3.0, 4.0, 5.0};
    const std::vector<double> true_kc = {60.0, 40.0, 25.0, 14.0, 7.0};
    std::vector<std::vector<double>> truth_list(leads.size());
    std::vector<std::vector<double>> fcst_list(leads.size());

    for (std::size_t l = 0; l < leads.size(); ++l) {
      truth_list[l] = synth_1d_spectrum(n_lon, sig_E, rng);
      std::vector<double> err_E(k_max + 1, 0.0);
      for (std::size_t k = 1; k <= k_max; ++k) {
        // Smooth saturation front crossing gamma_sat = 0.5 exactly at k = true_kc[l].
        const double ratio = 1.0 / (1.0 + std::pow(true_kc[l] / static_cast<double>(k), 6.0));
        err_E[k] = ratio * sig_E[k];
      }
      const std::vector<double> err_field = synth_1d_spectrum(n_lon, err_E, rng);
      fcst_list[l].resize(n_lon);
      for (std::size_t j = 0; j < n_lon; ++j) fcst_list[l][j] = truth_list[l][j] + err_field[j];
    }

    SpectralCascadeOptions opt;
    opt.gamma_sat = 0.5;
    opt.inertial_k_min = 4;
    opt.inertial_k_max = 80;
    const SpectralErrorCascadeReport r360 =
        analyze_spectral_error_cascade(leads, truth_list, fcst_list, opt);

    s.require("1D zonal spectral cascade (n_lon=360 Bluestein FFT) report is finite",
              cascade_finite(r360) && r360.grid_n_lon == 360 && r360.k_max == 180 &&
                  r360.leads.size() == 5);

    s.check("1D Bluestein FFT (n_lon=360) exact Parseval energy conservation",
            r360.parseval_max_error, 1e-11);

    s.check("1D k^-3 enstrophy-cascade inertial slope accuracy",
            r360.inertial_slope - (-3.0), 0.05);

    s.require("1D k^-3 spectrum classified as EnstrophyCascadeK3",
              r360.slope_regime == SpectralSlopeRegime::EnstrophyCascadeK3);

    double max_ksat_err = 0.0;
    bool mono_dec = true;
    for (std::size_t l = 0; l < leads.size(); ++l) {
      max_ksat_err = std::max(max_ksat_err, std::fabs(r360.leads[l].saturation_wavenumber - true_kc[l]));
      if (l > 0 && r360.leads[l].saturation_wavenumber >= r360.leads[l - 1].saturation_wavenumber) {
        mono_dec = false;
      }
    }
    s.require("Saturation wavenumber k_sat(t) cascades strictly upscale matching true front",
              mono_dec && max_ksat_err < 1.2 && r360.upscale_cascade_speed > 8.0 &&
                  r360.upscale_log_cascade_rate > 0.35,
              "max_ksat_err=" + std::to_string(max_ksat_err) +
                  ", speed=" + std::to_string(r360.upscale_cascade_speed));

    s.require("Normalized synoptic-to-planetary error ratio starts >> 1 and falls as error cascades upscale",
              r360.leads.front().normalized_synoptic_to_planetary_ratio > 10.0 &&
                  r360.leads.back().normalized_synoptic_to_planetary_ratio <
                      0.1 * r360.leads.front().normalized_synoptic_to_planetary_ratio);
  }

  // 29-31. Kolmogorov k^-5/3 energy-cascade slope & 2D isotropic (48x96) non-pow2 cascade.
  {
    DeterministicRng rng(2026019531ULL);
    const std::size_t n_lon = 256;
    const std::size_t k_max = n_lon / 2;
    std::vector<double> sig_E(k_max + 1, 0.0);
    for (std::size_t k = 1; k <= k_max; ++k) {
      sig_E[k] = 50.0 * std::pow(static_cast<double>(k), -5.0 / 3.0);
    }
    const std::vector<double> f0 = synth_1d_spectrum(n_lon, sig_E, rng);
    const std::vector<double> f1 = f0;
    SpectralCascadeOptions opt;
    opt.inertial_k_min = 4;
    opt.inertial_k_max = 64;
    const SpectralErrorCascadeReport r53 =
        analyze_spectral_error_cascade({1.0}, {f0}, {f1}, opt);

    s.check("1D k^-5/3 Kolmogorov energy-cascade inertial slope accuracy",
            r53.inertial_slope - (-5.0 / 3.0), 0.05);
    s.require("1D k^-5/3 spectrum classified as EnergyCascadeK53",
              r53.slope_regime == SpectralSlopeRegime::EnergyCascadeK53 &&
                  r53.parseval_max_error < 1e-11);

    // 2D non-power-of-two (48 x 96) isotropic upscale error cascade.
    const std::size_t ny = 48, nx = 96;
    const std::size_t k2d = std::min(ny, nx) / 2;
    std::vector<double> amp_sig(k2d + 1, 0.0);
    for (std::size_t k = 1; k <= k2d; ++k) {
      amp_sig[k] = 10.0 * std::pow(static_cast<double>(k), -1.5);
    }
    const std::vector<double> l2d = {1.0, 2.0, 3.0};
    const std::vector<double> kc2d = {18.0, 11.0, 5.0};
    std::vector<std::vector<std::vector<double>>> t2d(3), f2d(3);
    for (std::size_t l = 0; l < 3; ++l) {
      t2d[l] = synth_2d_spectrum(ny, nx, amp_sig, rng);
      std::vector<double> amp_err(k2d + 1, 0.0);
      for (std::size_t k = 1; k <= k2d; ++k) {
        const double r = 1.0 / (1.0 + std::pow(kc2d[l] / static_cast<double>(k), 6.0));
        amp_err[k] = std::sqrt(r) * amp_sig[k];
      }
      const auto egrid = synth_2d_spectrum(ny, nx, amp_err, rng);
      f2d[l].assign(ny, std::vector<double>(nx, 0.0));
      for (std::size_t i = 0; i < ny; ++i) {
        for (std::size_t j = 0; j < nx; ++j) f2d[l][i][j] = t2d[l][i][j] + egrid[i][j];
      }
    }
    const SpectralErrorCascadeReport r2d = analyze_spectral_error_cascade_2d(l2d, t2d, f2d);
    s.require("2D isotropic (48x96) spectral cascade verifies Parseval & positive upscale speed",
              cascade_finite(r2d) && r2d.grid_n_lat == 48 && r2d.grid_n_lon == 96 &&
                  r2d.parseval_max_error < 1e-11 &&
                  r2d.leads[0].saturation_wavenumber > r2d.leads[1].saturation_wavenumber &&
                  r2d.leads[1].saturation_wavenumber > r2d.leads[2].saturation_wavenumber &&
                  r2d.upscale_cascade_speed > 3.0,
              "k_sat=" + std::to_string(r2d.leads[0].saturation_wavenumber) + "->" +
                  std::to_string(r2d.leads[2].saturation_wavenumber));
  }

  // ==========================================================================
  // (4) Renormalized Subgrid-Scale Parameterization (Two-Scale Lorenz-96)
  // ==========================================================================

  // 32-38. Head-to-head Unparameterized vs Deterministic vs Stochastic-Memory Closure.
  {
    SubgridClosureParams sp;
    sp.K = 8;
    sp.J = 10;
    sp.F = 20.0;
    sp.h = 1.0;
    sp.c = 10.0;
    sp.b = 10.0;
    sp.dt_truth = 0.005;
    sp.dt_macro = 0.01;
    sp.spinup_time = 15.0;
    sp.train_time = 40.0;
    sp.n_hindcasts = 28;
    sp.hindcast_spacing = 1.0;
    sp.n_members = 20;
    sp.forecast_horizon = 2.5;
    sp.n_lead_eval = 10;
    sp.ic_perturbation_std = 0.03;
    sp.seed = 2026019540ULL;

    const SubgridClosureReport sr = fit_renormalized_subgrid_parameterization(sp);

    s.require("Subgrid closure fit produces finite cubic polynomial & Mori-Zwanzig red-noise memory",
              std::isfinite(sr.deterministic_r2) && std::isfinite(sr.ar1_phi) &&
                  std::isfinite(sr.ar1_sigma_e) && std::isfinite(sr.memory_timescale_tau) &&
                  sr.deterministic_r2 > 0.4 && sr.poly_coeffs[1] > 0.2 &&
                  sr.ar1_phi > 0.5 && sr.ar1_phi < 0.996 &&
                  sr.ar1_sigma_e > 0.2 && sr.memory_timescale_tau > 0.01,
              "R2=" + std::to_string(sr.deterministic_r2) +
                  ", c1=" + std::to_string(sr.poly_coeffs[1]) +
                  ", phi=" + std::to_string(sr.ar1_phi) +
                  ", sig_e=" + std::to_string(sr.ar1_sigma_e));

    s.require("Deterministic closure strictly reduces macro RMSE vs Unparameterized (> 20%)",
              sr.deterministic_closure.mean_rmse < sr.unparameterized.mean_rmse &&
                  sr.rmse_reduction_det_vs_unparam > 0.20,
              "unparam=" + std::to_string(sr.unparameterized.mean_rmse) +
                  ", det=" + std::to_string(sr.deterministic_closure.mean_rmse) +
                  " (red=" + std::to_string(100.0 * sr.rmse_reduction_det_vs_unparam) + "%)");

    s.require("Renormalized Stochastic-Memory closure strictly reduces macro RMSE vs Unparameterized & Deterministic",
              sr.stochastic_memory_closure.mean_rmse < sr.deterministic_closure.mean_rmse &&
                  sr.stochastic_memory_closure.mean_rmse < sr.unparameterized.mean_rmse &&
                  sr.rmse_reduction_stoch_vs_unparam > 0.25,
              "RMSE(unp/det/stoch)=" + std::to_string(sr.unparameterized.mean_rmse) + "/" +
                  std::to_string(sr.deterministic_closure.mean_rmse) + "/" +
                  std::to_string(sr.stochastic_memory_closure.mean_rmse));

    s.require("Renormalized Stochastic-Memory closure strictly beats BOTH Unparam and Deterministic on CRPS",
              sr.stochastic_memory_closure.mean_crps < sr.deterministic_closure.mean_crps &&
                  sr.deterministic_closure.mean_crps < sr.unparameterized.mean_crps &&
                  sr.crps_reduction_stoch_vs_unparam > 0.30 &&
                  sr.crps_reduction_stoch_vs_det > 0.03,
              "CRPS(unp/det/stoch)=" + std::to_string(sr.unparameterized.mean_crps) + "/" +
                  std::to_string(sr.deterministic_closure.mean_crps) + "/" +
                  std::to_string(sr.stochastic_memory_closure.mean_crps));

    s.require("Renormalized Stochastic-Memory closure improves ensemble Spread-Skill calibration over Deterministic",
              std::fabs(sr.stochastic_memory_closure.mean_ssr - 1.0) <
                  std::fabs(sr.deterministic_closure.mean_ssr - 1.0) &&
                  sr.stochastic_memory_closure.mean_ssr > sr.deterministic_closure.mean_ssr,
              "SSR(det/stoch)=" + std::to_string(sr.deterministic_closure.mean_ssr) + "/" +
                  std::to_string(sr.stochastic_memory_closure.mean_ssr));

    s.require("Both closures strictly extend predictability horizon T_pred over Unparameterized",
              sr.horizon_gain_det_vs_unparam > 0.10 && sr.horizon_gain_stoch_vs_unparam > 0.15,
              "T_pred(unp/det/stoch)=" +
                  std::to_string(sr.unparameterized.predictability_horizon) + "/" +
                  std::to_string(sr.deterministic_closure.predictability_horizon) + "/" +
                  std::to_string(sr.stochastic_memory_closure.predictability_horizon));

    s.require("Both closures strictly improve lead-averaged ACC over Unparameterized",
              sr.stochastic_memory_closure.mean_acc > sr.unparameterized.mean_acc + 0.15 &&
                  sr.deterministic_closure.mean_acc > sr.unparameterized.mean_acc + 0.15,
              "ACC(unp/det/stoch)=" + std::to_string(sr.unparameterized.mean_acc) + "/" +
                  std::to_string(sr.deterministic_closure.mean_acc) + "/" +
                  std::to_string(sr.stochastic_memory_closure.mean_acc));
  }

  // ==========================================================================
  // (5) Edge-Case & Adversarial NaN/Inf Safety Fortress
  // ==========================================================================

  // 39-43. Empty, extreme, and NaN/Inf inputs never crash or produce NaN/Inf.
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    const double c_nan = empirical_crps_single({qnan, inf, 2.0, 4.0}, 3.0);
    const double g_tail = gaussian_crps_single(0.0, 1.0, 60.0);
    const double g_nan = gaussian_crps_single(qnan, -5.0, inf);
    s.require("CRPS helpers survive NaN/Inf/negative-stddev and extreme |z|=60 tails cleanly",
              std::isfinite(c_nan) && std::fabs(c_nan - 0.5) < 1e-12 &&
                  std::isfinite(g_tail) && g_tail > 59.0 && g_tail < 60.0 &&
                  std::isfinite(g_nan) && g_nan == 0.0);

    const BrierMurphyReport bm_empty = compute_brier_murphy({}, {});
    const BrierMurphyReport bm_nan = compute_brier_murphy({qnan, -1.0, 2.0, 0.5}, {1, 0, 1, 1});
    s.require("Brier-Murphy handles empty and out-of-range/NaN probabilities safely",
              bm_empty.n_samples == 0 && bm_nan.n_samples == 3 &&
                  std::isfinite(bm_nan.brier_score) && bm_nan.murphy_identity_error < 1e-13);

    const EnsembleSkillReport es_empty =
        evaluate_ensemble_skill(std::vector<std::vector<double>>{}, std::vector<double>{});
    const EnsembleSkillReport es_g_nan =
        evaluate_ensemble_skill({qnan, 1.0, 2.0}, {1.0, -3.0, inf}, {1.0, 1.5, qnan});
    s.require("evaluate_ensemble_skill survives empty & NaN/Inf member and Gaussian inputs",
              skill_finite(es_empty) && skill_finite(es_g_nan) && es_empty.n_samples == 0 &&
                  es_g_nan.n_samples == 1);

    const LorenzErrorGrowthReport lg_empty = fit_lorenz_error_growth({}, {});
    const LorenzErrorGrowthReport lg_one = fit_lorenz_error_growth({1.0}, {0.5});
    const SpectralErrorCascadeReport sc_empty = analyze_spectral_error_cascade({}, {}, {});
    const SpectralErrorCascadeReport sc_nan =
        analyze_spectral_error_cascade({1.0, 2.0}, {{1.0, qnan, 3.0, inf}, {2.0, 1.0, 0.0, -1.0}},
                                       {{1.5, 2.0, qnan, 4.0}, {inf, 1.0, 0.5, -0.5}});
    const SpectralErrorCascadeReport sc2_empty = analyze_spectral_error_cascade_2d({}, {}, {});
    s.require("Lorenz fitter & 1D/2D spectral cascades survive empty, 1-point, and NaN/Inf inputs",
              std::isfinite(lg_empty.predictability_horizon) &&
                  std::isfinite(lg_one.predictability_horizon) && cascade_finite(sc_empty) &&
                  cascade_finite(sc_nan) && cascade_finite(sc2_empty));

    DeterministicRng g1(98765ULL), g2(98765ULL);
    bool exact_repro = true;
    for (int i = 0; i < 64; ++i) {
      if (g1.normal01() != g2.normal01()) exact_repro = false;
    }
    s.require("Deterministic SplitMix64+xoshiro256**+Box-Muller RNG is bit-for-bit reproducible",
              exact_repro);
  }

  return s.done();
}
