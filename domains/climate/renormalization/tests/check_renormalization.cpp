// Comprehensive pure C++20 verification suite for climate::renormalization (ADR 0195):
//   (1) Spatial Block-Spin RG on Gridded Climate Fields (white noise, correlated OU/Gaussian
//       fields, exact cos(phi) mean conservation, critical opalescence, Umegaki DPI)
//   (2) One-Loop Momentum-Shell Wilsonian Climate PDE RG (d=2, 3, 3.5, 4; eddy diffusivity,
//       potential flattening near criticality, effective albedo, critical exponents,
//       Fisher & Rushbrooke scaling, klimax::rg Wilson-Fisher cross-verification)
//   (3) Climate Teleconnection Network LRG (modular climate basins, Kadanoff super-region
//       recovery, specific-heat peaks, regime-shift effective-rank collapse)
//   (4) Edge-Case & Adversarial NaN/Inf Safety Fortress

#include <climate/renormalization/renormalization.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <set>
#include <string>
#include <vector>

using namespace climate::renormalization;

namespace {

using Grid = std::vector<std::vector<double>>;

bool vec_finite(const std::vector<double>& v) {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

bool spatial_report_finite(const SpatialRGReport& r) {
  if (!std::isfinite(r.global_mean) || !std::isfinite(r.global_variance) ||
      !std::isfinite(r.max_mean_conservation_error) ||
      !std::isfinite(r.variance_scaling_exponent_zeta) ||
      !std::isfinite(r.susceptibility_growth_exponent) ||
      !std::isfinite(r.correlation_length_xi) || !std::isfinite(r.system_length_L) ||
      !std::isfinite(r.critical_opalescence_ratio) ||
      !std::isfinite(r.susceptibility_ratio_max_to_base)) {
    return false;
  }
  if (!vec_finite(r.radial_lags) || !vec_finite(r.radial_correlation) ||
      !vec_finite(r.discrete_beta_K)) {
    return false;
  }
  for (const auto& pt : r.scales) {
    if (!std::isfinite(pt.log_scale) || !std::isfinite(pt.area_weighted_mean) ||
        !std::isfinite(pt.coarse_variance) || !std::isfinite(pt.susceptibility) ||
        !std::isfinite(pt.nearest_neighbor_corr) || !std::isfinite(pt.effective_coupling_K) ||
        !std::isfinite(pt.coherence_gain) || !std::isfinite(pt.c_effective_dof) ||
        !std::isfinite(pt.info_loss_kl)) {
      return false;
    }
  }
  return true;
}

bool spectral_report_finite(const SpectralClimateRGReport& r) {
  if (!std::isfinite(r.dimension) || !std::isfinite(r.epsilon) ||
      !std::isfinite(r.phase_space_Kd) || !std::isfinite(r.critical_bare_r_c) ||
      !std::isfinite(r.distance_to_criticality) || !std::isfinite(r.potential_flattening_factor) ||
      !std::isfinite(r.diffusivity_enhancement_ratio) || !std::isfinite(r.initial_albedo) ||
      !std::isfinite(r.final_albedo) || !std::isfinite(r.y_t) || !std::isfinite(r.y_h) ||
      !std::isfinite(r.y_g) || !std::isfinite(r.omega) || !std::isfinite(r.nu) ||
      !std::isfinite(r.beta) || !std::isfinite(r.gamma) || !std::isfinite(r.eta_crit) ||
      !std::isfinite(r.alpha_crit) || !std::isfinite(r.rushbrooke_residual) ||
      !std::isfinite(r.fisher_residual) || !std::isfinite(r.wf_g_star_diff) ||
      !std::isfinite(r.wf_omega_diff)) {
    return false;
  }
  for (const auto& pt : r.flow) {
    if (!std::isfinite(pt.ell) || !std::isfinite(pt.scale_b) ||
        !std::isfinite(pt.cutoff_lambda) || !std::isfinite(pt.D_eff) ||
        !std::isfinite(pt.r_eff) || !std::isfinite(pt.u_eff) || !std::isfinite(pt.alpha_eff) ||
        !std::isfinite(pt.r_dimless) || !std::isfinite(pt.g_dimless) ||
        !std::isfinite(pt.subgrid_variance) || !std::isfinite(pt.potential_curvature_ratio)) {
      return false;
    }
  }
  return true;
}

bool network_report_finite(const ClimateNetworkLRGReport& r) {
  if (!std::isfinite(r.mean_positive_correlation) || !std::isfinite(r.network_density) ||
      !std::isfinite(r.characteristic_tau) || !std::isfinite(r.max_specific_heat) ||
      !std::isfinite(r.scale_invariance_index) || !std::isfinite(r.semigroup_composition_error) ||
      !std::isfinite(r.lrg_effective_rank_at_tau_star) ||
      !std::isfinite(r.correlation_effective_rank) ||
      !std::isfinite(r.rank_collapse_indicator) ||
      !std::isfinite(r.lrg_entropy_collapse_at_tau_star)) {
    return false;
  }
  if (!vec_finite(r.specific_heat_peaks_tau) || !vec_finite(r.specific_heat_peaks_value)) {
    return false;
  }
  for (const auto& row : r.correlation_matrix) {
    if (!vec_finite(row)) return false;
  }
  for (const auto& row : r.adjacency_matrix) {
    if (!vec_finite(row)) return false;
  }
  return true;
}

// Generate i.i.d. N(0, 1) white-noise 2D field.
Grid make_white_noise_grid(std::size_t n_lat, std::size_t n_lon, std::uint64_t seed) {
  DeterministicRng rng(seed);
  Grid g(n_lat, std::vector<double>(n_lon, 0.0));
  for (std::size_t i = 0; i < n_lat; ++i) {
    for (std::size_t j = 0; j < n_lon; ++j) {
      g[i][j] = rng.normal01();
    }
  }
  return g;
}

// Generate correlated 2D Gaussian-OU field by solving (I - kappa * Laplacian)^(-m) via
// deterministic explicit diffusive relaxation on a periodic/reflecting lattice.
Grid make_correlated_field(std::size_t n_lat, std::size_t n_lon, int diff_steps, std::uint64_t seed) {
  Grid cur = make_white_noise_grid(n_lat, n_lon, seed);
  Grid next = cur;
  const double alpha = 0.2;
  for (int step = 0; step < diff_steps; ++step) {
    for (std::size_t i = 0; i < n_lat; ++i) {
      const std::size_t im = (i > 0) ? (i - 1) : 0;
      const std::size_t ip = (i + 1 < n_lat) ? (i + 1) : (n_lat - 1);
      for (std::size_t j = 0; j < n_lon; ++j) {
        const std::size_t jm = (j + n_lon - 1) % n_lon;
        const std::size_t jp = (j + 1) % n_lon;
        const double lap = cur[im][j] + cur[ip][j] + cur[i][jm] + cur[i][jp] - 4.0 * cur[i][j];
        next[i][j] = cur[i][j] + alpha * lap;
      }
    }
    cur.swap(next);
  }
  // Standardize to unit variance for clean cross-comparison.
  double mean = 0.0;
  for (const auto& row : cur) {
    for (double v : row) mean += v;
  }
  mean /= static_cast<double>(n_lat * n_lon);
  double var = 0.0;
  for (const auto& row : cur) {
    for (double v : row) {
      const double d = v - mean;
      var += d * d;
    }
  }
  const double sd = std::sqrt(var / static_cast<double>(n_lat * n_lon));
  if (sd > 1e-12) {
    for (auto& row : cur) {
      for (double& v : row) v = (v - mean) / sd;
    }
  }
  return cur;
}

// Generate 2D separable Ornstein-Uhlenbeck field with exact autocorrelation exp(-|dr|/xi0).
Grid make_ou_2d_field(std::size_t n_lat, std::size_t n_lon, double xi0, std::uint64_t seed) {
  DeterministicRng rng(seed);
  const double phi = std::exp(-1.0 / std::max(0.1, xi0));
  const double s1 = std::sqrt(1.0 - phi * phi);
  const std::size_t pad = 32;
  const std::size_t H = n_lat + pad;
  const std::size_t W = n_lon + pad;

  Grid tmp(H, std::vector<double>(W, 0.0));
  // First pass: 1D OU along rows.
  for (std::size_t i = 0; i < H; ++i) {
    double x = rng.normal01();
    for (std::size_t j = 0; j < W; ++j) {
      x = phi * x + s1 * rng.normal01();
      tmp[i][j] = x;
    }
  }
  // Second pass: 1D OU along columns.
  Grid out(n_lat, std::vector<double>(n_lon, 0.0));
  for (std::size_t j = 0; j < n_lon; ++j) {
    double y = tmp[0][j + pad];
    for (std::size_t i = 0; i < H; ++i) {
      y = phi * y + s1 * tmp[i][j + pad];
      if (i >= pad) {
        out[i - pad][j] = y;
      }
    }
  }
  return out;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // (1) Spatial Block-Spin RG on Gridded Climate Fields
  // ==========================================================================

  // 1-6. Synthetic 2D Gaussian white noise (64 x 64): sigma^2(b) ~ b^-2, chi(b) ~ const, xi ~ 0.
  {
    const Grid wn = make_white_noise_grid(64, 64, 202601951ULL);
    const SpatialRGReport rep = analyze_field_spatial_rg(wn, {}, {1, 2, 4, 8});

    s.require("White-noise spatial RG report is finite with 4 dyadic scales",
              spatial_report_finite(rep) && rep.n_lat == 64 && rep.n_lon == 64 &&
                  !rep.used_latitude_weights && rep.scales.size() == 4 &&
                  rep.discrete_beta_K.size() == 3);

    s.check("White-noise exact global mean conservation across scales",
            rep.max_mean_conservation_error, 1e-13);

    s.check("White-noise variance scaling exponent zeta vs theoretical 2.0",
            rep.variance_scaling_exponent_zeta - 2.0, 0.18);

    s.require("White-noise correlation length xi ~ 0 and small opalescence ratio xi/L < 0.02",
              rep.correlation_length_xi < 0.5 && rep.critical_opalescence_ratio < 0.02 &&
                  std::fabs(rep.scales[0].effective_coupling_K) < 0.08,
              "xi=" + std::to_string(rep.correlation_length_xi) +
                  ", K1=" + std::to_string(rep.scales[0].effective_coupling_K));

    s.require("White-noise susceptibility chi(b) stays near flat (|gamma_chi| < 0.2)",
              std::fabs(rep.susceptibility_growth_exponent) < 0.2 &&
                  rep.susceptibility_ratio_max_to_base < 1.5,
              "gamma_chi=" + std::to_string(rep.susceptibility_growth_exponent));

    const bool kl_monotone_inc =
        rep.scales[0].info_loss_kl <= 1e-12 &&
        rep.scales[1].info_loss_kl > rep.scales[0].info_loss_kl &&
        rep.scales[2].info_loss_kl > rep.scales[1].info_loss_kl &&
        rep.scales[3].info_loss_kl > rep.scales[2].info_loss_kl;
    const bool c_monotone_dec =
        rep.scales[0].c_effective_dof > rep.scales[1].c_effective_dof &&
        rep.scales[1].c_effective_dof > rep.scales[2].c_effective_dof &&
        rep.scales[2].c_effective_dof > rep.scales[3].c_effective_dof;
    s.require("White-noise Umegaki DPI monotone info loss & decreasing c(b)",
              rep.dpi_monotone_ok && kl_monotone_inc && c_monotone_dec);

    s.require("White-noise empirical RG flow classifies variance as Irrelevant",
              rep.empirical_rg_flow.n_scales == 4 && rep.empirical_rg_flow.n_couplings == 3 &&
                  rep.empirical_rg_flow.classifications[0] == klimax::rg::CouplingClass::Irrelevant &&
                  rep.empirical_rg_flow.scaling_exponents[0] < -1.7);
  }

  // 7-12. Correlated 2D Ornstein-Uhlenbeck & diffused Gaussian fields: xi > 0 & critical opalescence.
  {
    const Grid ou_short = make_ou_2d_field(64, 64, 2.5, 202601952ULL);
    const Grid ou_long = make_ou_2d_field(64, 64, 8.0, 202601953ULL);
    const Grid diff_crit = make_correlated_field(64, 64, 60, 202601954ULL);

    const SpatialRGReport r_short = analyze_field_spatial_rg(ou_short, {}, {1, 2, 4, 8});
    const SpatialRGReport r_long = analyze_field_spatial_rg(ou_long, {}, {1, 2, 4, 8});
    const SpatialRGReport r_crit = analyze_field_spatial_rg(diff_crit, {}, {1, 2, 4, 8});

    s.require("Correlated OU/diffused spatial RG reports finite and DPI monotone",
              spatial_report_finite(r_short) && spatial_report_finite(r_long) &&
                  spatial_report_finite(r_crit) && r_short.dpi_monotone_ok &&
                  r_long.dpi_monotone_ok && r_crit.dpi_monotone_ok);

    s.require("Fitted correlation length xi and xi/L grow with true correlation scale",
              r_long.correlation_length_xi > r_short.correlation_length_xi &&
                  r_short.correlation_length_xi > 1.2 && r_long.correlation_length_xi > 4.0 &&
                  r_long.critical_opalescence_ratio > r_short.critical_opalescence_ratio,
              "xi_short=" + std::to_string(r_short.correlation_length_xi) +
                  ", xi_long=" + std::to_string(r_long.correlation_length_xi));

    s.require("Critical opalescence: correlated field chi(b) grows strongly with scale b",
              r_crit.scales[3].susceptibility > 10.0 * r_crit.scales[0].susceptibility &&
                  r_crit.susceptibility_growth_exponent > 1.2 &&
                  r_crit.variance_scaling_exponent_zeta < 0.8,
              "chi(8)/chi(1)=" + std::to_string(r_crit.susceptibility_ratio_max_to_base) +
                  ", zeta=" + std::to_string(r_crit.variance_scaling_exponent_zeta));

    s.require("Correlated field has strong positive K_eff(1) and negative coarse beta_K flow",
              r_crit.scales[0].effective_coupling_K > 1.0 &&
                  r_crit.scales[3].effective_coupling_K < r_crit.scales[0].effective_coupling_K &&
                  r_crit.discrete_beta_K.back() < 0.0,
              "K1=" + std::to_string(r_crit.scales[0].effective_coupling_K) +
                  ", K8=" + std::to_string(r_crit.scales[3].effective_coupling_K));

    s.require("Correlated field empirical RG flow classifies susceptibility as Relevant",
              r_crit.empirical_rg_flow.classifications[1] == klimax::rg::CouplingClass::Relevant &&
                  r_crit.empirical_rg_flow.scaling_exponents[1] > 1.0);

    s.require("Radial correlation C(0)=1 and decays monotonically across short lags",
              std::fabs(r_crit.radial_correlation[0] - 1.0) < 1e-12 &&
                  r_crit.radial_correlation[1] > r_crit.radial_correlation[3] &&
                  r_crit.radial_correlation[3] > r_crit.radial_correlation[6]);
  }

  // 13-16. Exact cos(phi) latitude-area-weighted conservation (divisors, non-divisors, poles).
  {
    const std::size_t n_lat = 36, n_lon = 72;
    std::vector<double> lats(n_lat);
    for (std::size_t i = 0; i < n_lat; ++i) {
      lats[i] = -87.5 + 5.0 * static_cast<double>(i);
    }
    DeterministicRng rng(202601955ULL);
    Grid spherical(n_lat, std::vector<double>(n_lon, 0.0));
    double unw_sum = 0.0;
    double w_sum = 0.0, wt_sum = 0.0;
    for (std::size_t i = 0; i < n_lat; ++i) {
      const double phi = lats[i] * (std::numbers::pi / 180.0);
      const double wi = std::cos(phi);
      for (std::size_t j = 0; j < n_lon; ++j) {
        const double lon = 2.0 * std::numbers::pi * static_cast<double>(j) / static_cast<double>(n_lon);
        // Strong equator-to-pole gradient so unweighted and cos(phi)-weighted means differ sharply.
        const double val = 28.0 * std::cos(phi) - 12.0 + 4.0 * std::sin(2.0 * lon) + 0.5 * rng.normal01();
        spherical[i][j] = val;
        unw_sum += val;
        w_sum += wi;
        wt_sum += wi * val;
      }
    }
    const double expected_wmean = wt_sum / w_sum;
    const double unw_mean = unw_sum / static_cast<double>(n_lat * n_lon);

    const SpatialRGReport r_div = analyze_field_spatial_rg(spherical, lats, {1, 2, 4, 6});
    const SpatialRGReport r_nondiv = analyze_field_spatial_rg(spherical, lats, {1, 2, 3, 5, 7});

    s.require("Spherical field activates cos(phi) weights and differs from unweighted mean",
              r_div.used_latitude_weights &&
                  std::fabs(r_div.global_mean - expected_wmean) < 1e-13 &&
                  std::fabs(r_div.global_mean - unw_mean) > 2.0);

    s.check("Exact cos(phi) global mean conservation across divisor scales {1,2,4,6}",
            r_div.max_mean_conservation_error, 1e-13);

    s.check("Exact cos(phi) global mean conservation across non-divisor scales {1,2,3,5,7}",
            r_nondiv.max_mean_conservation_error, 1e-13);

    // Exact pole rows (+90 / -90 where cos(phi)=0) handled cleanly without NaN.
    std::vector<double> pole_lats(16);
    for (std::size_t i = 0; i < 16; ++i) {
      pole_lats[i] = -90.0 + 180.0 * static_cast<double>(i) / 15.0;
    }
    const Grid pole_grid = make_white_noise_grid(16, 16, 202601956ULL);
    const SpatialRGReport r_pole = analyze_field_spatial_rg(pole_grid, pole_lats, {1, 2, 4});
    s.require("Grid including exact +-90 deg poles stays finite and conserves cos(phi) mean",
              spatial_report_finite(r_pole) && r_pole.used_latitude_weights &&
                  r_pole.max_mean_conservation_error < 1e-13 && r_pole.dpi_monotone_ok);
  }

  // ==========================================================================
  // (2) Spectral Momentum-Shell Wilsonian RG for Diffusive Climate PDE
  // ==========================================================================

  // 17-22. d = 3.5 (eps = 0.5): Exact Wilson-Fisher fixed point & klimax::rg cross-check.
  {
    SpectralClimateRGParams p;
    p.dimension = 3.5;
    p.D0 = 1.0;
    p.r0 = 0.25;
    p.u0 = 0.8;
    p.sigma = 1.0;
    p.l_max = 3.0;
    p.n_steps = 120;
    const SpectralClimateRGReport rep = analyze_spectral_climate_rg(p);

    s.require("Spectral climate RG (d=3.5, eps=0.5) finite, converged, Wilson-Fisher regime",
              spectral_report_finite(rep) && rep.is_wilson_fisher_regime &&
                  rep.fixed_point_report.converged &&
                  rep.fixed_point_report.residual_norm < 1e-11);

    s.check("d=3.5 thermal eigenvalue y_t vs exact 2 - eps/3 = 11/6",
            rep.y_t - (11.0 / 6.0), 1e-7);

    s.check("d=3.5 quartic correction exponent omega vs exact eps = 0.5",
            rep.omega - 0.5, 1e-7);

    s.check("d=3.5 correlation exponent nu = 1/y_t vs exact 6/11",
            rep.nu - (6.0 / 11.0), 1e-7);

    s.require("d=3.5 classifies r and h as Relevant and u as Irrelevant",
              rep.operators.size() == 3 &&
                  rep.operators[0].classification == klimax::rg::CouplingClass::Relevant &&
                  rep.operators[1].classification == klimax::rg::CouplingClass::Relevant &&
                  rep.operators[2].classification == klimax::rg::CouplingClass::Irrelevant);

    s.require("d=3.5 cross-verifies g* and omega against klimax::rg::analyze_wilson_fisher_fixed_point",
              rep.wilson_fisher_cross_check.converged &&
                  rep.wf_g_star_diff < 1e-10 && rep.wf_omega_diff < 1e-7,
              "dg*=" + std::to_string(rep.wf_g_star_diff) +
                  ", domega=" + std::to_string(rep.wf_omega_diff));

    s.check("d=3.5 exact Fisher & Rushbrooke scaling identities",
            std::max(rep.fisher_residual, rep.rushbrooke_residual), 1e-13);
  }

  // 23-28. d = 3.0 (eps = 1.0): Eddy diffusivity enhancement, albedo shift, potential flattening.
  {
    SpectralClimateRGParams p_stable;
    p_stable.dimension = 3.0;
    p_stable.D0 = 1.2;
    p_stable.r0 = 0.5;
    p_stable.u0 = 1.5;
    p_stable.sigma = 1.2;
    p_stable.mean_temperature = 2.0; // Warm branch (> T_c = -5)
    p_stable.l_max = 3.0;
    const SpectralClimateRGReport r_stable = analyze_spectral_climate_rg(p_stable);

    // Near-critical climate: tune bare r0 right near critical bare mass r_c < 0
    // and bare u0 near the momentum-shell fixed point g_star_shell.
    SpectralClimateRGParams p_crit = p_stable;
    const double eps3 = 1.0;
    const double r_star_shell = -eps3 / (6.0 + eps3);
    const double g_star_shell = (2.0 / 3.0) * eps3 * (1.0 + r_star_shell) * (1.0 + r_star_shell);
    const double kd3 = 2.0 / (std::pow(4.0 * std::numbers::pi, 1.5) * std::tgamma(1.5));
    p_crit.r0 = p_crit.D0 * p_crit.lambda_uv * p_crit.lambda_uv * r_star_shell;
    p_crit.u0 = (p_crit.D0 * p_crit.D0 * std::pow(p_crit.lambda_uv, 4.0 - 3.0) * g_star_shell) /
                (kd3 * p_crit.sigma * p_crit.sigma);
    p_crit.l_max = 3.0;
    const SpectralClimateRGReport r_crit = analyze_spectral_climate_rg(p_crit);

    s.require("d=3.0 critical exponents match 1-loop 3D Ising (nu=0.6, eta=1/54, omega=1.0)",
              spectral_report_finite(r_stable) && std::fabs(r_stable.nu - 0.6) < 1e-7 &&
                  std::fabs(r_stable.eta_crit - (1.0 / 54.0)) < 1e-12 &&
                  std::fabs(r_stable.omega - 1.0) < 1e-7 &&
                  r_stable.fisher_residual < 1e-13 && r_stable.rushbrooke_residual < 1e-13);

    s.require("d=3.0 eddy diffusivity D_eff(ell) grows monotonically & u_eff screens downward",
              r_stable.diffusivity_enhancement_ratio > 1.0 &&
                  r_stable.flow.back().D_eff > r_stable.flow.front().D_eff &&
                  r_stable.flow.back().u_eff < r_stable.flow.front().u_eff);

    s.require("Potential flattening near criticality: |r_eff(l_max)/r0| << 1 vs >= 1 when stable",
              spectral_report_finite(r_crit) &&
                  r_crit.potential_flattening_factor < 0.05 &&
                  r_stable.potential_flattening_factor > 1.0,
              "crit_flat=" + std::to_string(r_crit.potential_flattening_factor) +
                  ", stable_ratio=" + std::to_string(r_stable.potential_flattening_factor));

    // Warm branch vs cold branch effective albedo renormalization.
    SpectralClimateRGParams p_cold = p_stable;
    p_cold.mean_temperature = -12.0; // Cold branch (< T_c = -5)
    const SpectralClimateRGReport r_cold = analyze_spectral_climate_rg(p_cold);
    s.require("Effective albedo bounded in [alpha_o, alpha_i], shifts up on warm & down on cold branch",
              r_stable.final_albedo > r_stable.initial_albedo &&
                  r_cold.final_albedo < r_cold.initial_albedo &&
                  r_stable.final_albedo >= p_stable.albedo_open &&
                  r_stable.final_albedo <= p_stable.albedo_ice &&
                  r_cold.final_albedo >= p_cold.albedo_open &&
                  r_cold.final_albedo <= p_cold.albedo_ice);

    // Noiseless limit (sigma = 0): zero loop corrections.
    SpectralClimateRGParams p_det = p_stable;
    p_det.sigma = 0.0;
    const SpectralClimateRGReport r_det = analyze_spectral_climate_rg(p_det);
    s.check("Noiseless limit (sigma=0) preserves bare D0, r0, u0, alpha0 identically",
            std::max({std::fabs(r_det.flow.back().D_eff - p_det.D0),
                      std::fabs(r_det.flow.back().r_eff - p_det.r0),
                      std::fabs(r_det.flow.back().u_eff - p_det.u0),
                      std::fabs(r_det.final_albedo - r_det.initial_albedo)}),
            1e-13);
  }

  // 29-31. Dimensionality hierarchy d=2 vs d=3 vs d=4 (upper critical dimension Marginal quartic).
  {
    SpectralClimateRGParams p2;
    p2.dimension = 2.0;
    SpectralClimateRGParams p3;
    p3.dimension = 3.0;
    SpectralClimateRGParams p4;
    p4.dimension = 4.0;

    const SpectralClimateRGReport r2 = analyze_spectral_climate_rg(p2);
    const SpectralClimateRGReport r3 = analyze_spectral_climate_rg(p3);
    const SpectralClimateRGReport r4 = analyze_spectral_climate_rg(p4);

    s.require("d=2 (eps=2) has nu=0.75, y_g=-2 (Irrelevant), exact Fisher & Rushbrooke",
              spectral_report_finite(r2) && std::fabs(r2.nu - 0.75) < 1e-7 &&
                  std::fabs(r2.y_g + 2.0) < 1e-7 &&
                  r2.operators[2].classification == klimax::rg::CouplingClass::Irrelevant &&
                  r2.fisher_residual < 1e-13 && r2.rushbrooke_residual < 1e-13);

    s.require("d=4 (eps=0) hits Gaussian mean-field FP (nu=0.5, beta=0.5, gamma=1, Marginal u)",
              spectral_report_finite(r4) && !r4.is_wilson_fisher_regime &&
                  std::fabs(r4.nu - 0.5) < 1e-7 && std::fabs(r4.gamma - 1.0) < 1e-7 &&
                  std::fabs(r4.beta - 0.5) < 1e-7 && std::fabs(r4.eta_crit) < 1e-14 &&
                  r4.operators[2].classification == klimax::rg::CouplingClass::Marginal);

    s.require("Monotone dimensionality hierarchy: nu(d=2) > nu(d=3) > nu(d=4)",
              r2.nu > r3.nu && r3.nu > r4.nu);
  }

  // ==========================================================================
  // (3) Climate Teleconnection Network LRG
  // ==========================================================================

  // 32-37. Modular 3-basin teleconnection network vs independent vs global regime shift.
  {
    const std::size_t n_nodes = 12;
    const std::size_t n_time = 400;
    DeterministicRng rng(202601957ULL);

    // (a) Independent regional noise series.
    Grid indep(n_nodes, std::vector<double>(n_time, 0.0));
    for (std::size_t i = 0; i < n_nodes; ++i) {
      for (std::size_t t = 0; t < n_time; ++t) indep[i][t] = rng.normal01();
    }

    // (b) Modular 3-basin climate (4 nodes per basin) + weak global teleconnection.
    std::vector<std::vector<double>> basin_modes(3, std::vector<double>(n_time, 0.0));
    std::vector<double> global_mode(n_time, 0.0);
    for (std::size_t t = 0; t < n_time; ++t) {
      global_mode[t] = rng.normal01();
      for (std::size_t b = 0; b < 3; ++b) basin_modes[b][t] = rng.normal01();
    }
    Grid modular(n_nodes, std::vector<double>(n_time, 0.0));
    for (std::size_t i = 0; i < n_nodes; ++i) {
      const std::size_t b = i / 4;
      for (std::size_t t = 0; t < n_time; ++t) {
        modular[i][t] = 0.90 * basin_modes[b][t] + 0.15 * global_mode[t] + 0.35 * rng.normal01();
      }
    }

    // (c) Approaching global climate regime shift: dominant critical slow AR(1) mode synchronizes all nodes.
    std::vector<double> crit_mode(n_time, 0.0);
    double cm = 0.0;
    for (std::size_t t = 0; t < n_time; ++t) {
      cm = 0.95 * cm + std::sqrt(1.0 - 0.95 * 0.95) * rng.normal01();
      crit_mode[t] = cm;
    }
    Grid shift(n_nodes, std::vector<double>(n_time, 0.0));
    for (std::size_t i = 0; i < n_nodes; ++i) {
      for (std::size_t t = 0; t < n_time; ++t) {
        shift[i][t] = 0.96 * crit_mode[t] + 0.18 * rng.normal01();
      }
    }

    ClimateNetworkLRGOptions opt_mod;
    opt_mod.corr_threshold = 0.05;
    opt_mod.soft_power = 2.0;
    opt_mod.lrg_options.target_supernodes = 3;

    const ClimateNetworkLRGReport r_ind = analyze_climate_network_lrg(indep);
    const ClimateNetworkLRGReport r_mod = analyze_climate_network_lrg(modular, opt_mod);
    const ClimateNetworkLRGReport r_shf = analyze_climate_network_lrg(shift);

    s.require("Teleconnection LRG reports are finite with exact heat-kernel semigroup",
              network_report_finite(r_ind) && network_report_finite(r_mod) &&
                  network_report_finite(r_shf) &&
                  r_mod.semigroup_composition_error < 1e-11 &&
                  r_shf.semigroup_composition_error < 1e-11);

    s.require("Modular teleconnection network exhibits positive specific-heat peak and characteristic tau*",
              r_mod.max_specific_heat > 0.05 && r_mod.characteristic_tau > 0.0 &&
                  !r_mod.specific_heat_peaks_tau.empty() &&
                  r_mod.specific_heat_peaks_tau.size() == r_mod.specific_heat_peaks_value.size());

    // Check exact 3-basin Kadanoff super-region recovery (100% purity).
    bool exact_basins = (r_mod.n_super_regions == 3 && r_mod.super_region_labels.size() == 12);
    if (exact_basins) {
      std::set<int> basin_lbls;
      for (std::size_t b = 0; b < 3; ++b) {
        const int ref = r_mod.super_region_labels[4 * b];
        basin_lbls.insert(ref);
        for (std::size_t k = 1; k < 4; ++k) {
          if (r_mod.super_region_labels[4 * b + k] != ref) exact_basins = false;
        }
      }
      if (basin_lbls.size() != 3) exact_basins = false;
    }
    s.require("Kadanoff LRG super-regions recover exact 3 climate basins with 100% purity",
              exact_basins);

    s.require("Effective-rank collapse indicator increases monotonically: independent < modular < regime shift",
              r_ind.rank_collapse_indicator < 0.10 &&
                  r_ind.rank_collapse_indicator < r_mod.rank_collapse_indicator &&
                  r_mod.rank_collapse_indicator < r_shf.rank_collapse_indicator &&
                  r_shf.rank_collapse_indicator > 0.75,
              "ind=" + std::to_string(r_ind.rank_collapse_indicator) +
                  ", mod=" + std::to_string(r_mod.rank_collapse_indicator) +
                  ", shift=" + std::to_string(r_shf.rank_collapse_indicator));

    s.require("Correlation effective rank collapses sharply near regime shift (ind > 9 > mod > shift < 2)",
              r_ind.correlation_effective_rank > 9.0 &&
                  r_mod.correlation_effective_rank > 2.2 &&
                  r_mod.correlation_effective_rank < 6.0 &&
                  r_shf.correlation_effective_rank < 2.0,
              "Reff_ind=" + std::to_string(r_ind.correlation_effective_rank) +
                  ", Reff_mod=" + std::to_string(r_mod.correlation_effective_rank) +
                  ", Reff_shf=" + std::to_string(r_shf.correlation_effective_rank));

    // High correlation threshold filters weak inter-basin links, reducing density strictly.
    ClimateNetworkLRGOptions opt_strict = opt_mod;
    opt_strict.corr_threshold = 0.5;
    const ClimateNetworkLRGReport r_strict = analyze_climate_network_lrg(modular, opt_strict);
    s.require("Higher correlation threshold strictly reduces teleconnection graph density",
              network_report_finite(r_strict) && r_strict.network_density < r_mod.network_density &&
                  r_strict.network_density > 0.1);
  }

  // ==========================================================================
  // (4) Edge-Case & Adversarial NaN/Inf Safety Fortress
  // ==========================================================================

  // 38-42. Empty, tiny, constant, ragged, and NaN/Inf inputs never crash or leak NaN/Inf.
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    const SpatialRGReport r_empty = analyze_field_spatial_rg({});
    const SpatialRGReport r_one = analyze_field_spatial_rg({{3.14}});
    const SpatialRGReport r_const = analyze_field_spatial_rg(Grid(8, std::vector<double>(8, 5.0)));
    const Grid ragged_nan = {
        {1.0, qnan, 3.0, inf},
        {-inf, 2.0},
        {4.0, 5.0, qnan, 6.0},
        {1.0, 2.0, 3.0, 4.0},
    };
    const SpatialRGReport r_nan =
        analyze_field_spatial_rg(ragged_nan, {qnan, 0.0, 45.0, -inf}, {-2, 0, 1, 2, 99});

    s.require("Spatial RG handles empty, 1x1, and constant zero-variance grids safely",
              spatial_report_finite(r_empty) && spatial_report_finite(r_one) &&
                  spatial_report_finite(r_const) && r_empty.n_lat == 0 &&
                  r_one.n_lat == 1 && r_const.global_variance == 0.0);

    s.require("Spatial RG sanitizes ragged NaN/Inf grids, NaN latitudes, and invalid block sizes",
              spatial_report_finite(r_nan) && !r_nan.used_latitude_weights &&
                  r_nan.scales.size() == 2 && r_nan.dpi_monotone_ok);

    SpectralClimateRGParams p_adv;
    p_adv.dimension = qnan;
    p_adv.D0 = -5.0;
    p_adv.r0 = -100.0;
    p_adv.u0 = qnan;
    p_adv.sigma = inf;
    p_adv.lambda_uv = 0.0;
    p_adv.l_max = -1.0;
    p_adv.n_steps = -10;
    const SpectralClimateRGReport r_spec_adv = analyze_spectral_climate_rg(p_adv);
    s.require("Spectral climate RG survives adversarial NaN/Inf/negative parameters cleanly",
              spectral_report_finite(r_spec_adv) && !r_spec_adv.flow.empty() &&
                  r_spec_adv.operators.size() == 3);

    const ClimateNetworkLRGReport r_net_empty = analyze_climate_network_lrg({});
    const ClimateNetworkLRGReport r_net_one = analyze_climate_network_lrg({{1.0, 2.0, 3.0}});
    const Grid net_nan = {
        {qnan, inf, -inf, 1.0, 2.0},
        {1.0, qnan, 3.0, 4.0},
        {5.0, 5.0, 5.0, 5.0, 5.0},
    };
    const ClimateNetworkLRGReport r_net_nan = analyze_climate_network_lrg(net_nan);
    s.require("Teleconnection LRG survives empty, 1-node, constant, and NaN/Inf time series",
              network_report_finite(r_net_empty) && network_report_finite(r_net_one) &&
                  network_report_finite(r_net_nan) && r_net_empty.n_nodes == 0 &&
                  r_net_one.n_nodes == 1 && r_net_nan.n_nodes == 3);

    // Deterministic RNG bit-exact reproducibility check.
    DeterministicRng g1(42ULL), g2(42ULL);
    bool exact_repro = true;
    for (int i = 0; i < 64; ++i) {
      if (g1.normal01() != g2.normal01()) exact_repro = false;
    }
    s.require("Deterministic SplitMix64+xoshiro256**+Box-Muller RNG is bit-for-bit reproducible",
              exact_repro);
  }

  return s.done();
}
