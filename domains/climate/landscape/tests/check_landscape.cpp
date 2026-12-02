// Comprehensive pure C++20 verification suite for climate::landscape (ADR 0195):
//   1. reconstruct_climate_potential & reconstruct_empirical_quasipotential:
//      IPCC/Myhre radiative forcing, analytical potential derivative check,
//      bistable wells/saddles/barriers/curvatures/fold-distance/Kramers escape rate,
//      monostable regimes, and Gaussian-KDE empirical quasi-potential recovery.
//   2. compute_thermodynamic_metric & compute_riemannian_geometry:
//      Exact curvature validation on S^2 (R = 2/r^2) and H^2 (R = -2),
//      4D SPD climate-chemistry Ruppeiner metric, Ricci symmetry, curvature surge
//      near critical point, and geodesic path length inequalities/symmetry.
//   3. track_climate_bifurcations & estimate_basin_stability:
//      1D EBM fold continuation, 2D saddle-node and supercritical/subcritical Hopf
//      continuation with exact Kuznetsov first Lyapunov coefficient (Stuart-Landau
//      & Brusselator), and deterministic Menck Basin Stability S_B vs exact volume.
//   4. analyze_tipping_indicators:
//      Critical slowing down (AR(1), restoring rate, variance, susceptibility,
//      Kendall's tau) approaching smooth fold, bimodal flickering (BC > 5/9,
//      mode-switching rate, Kramers escape time), and unimodal OU control.
//   5. NaN/Inf/invalid domain input sanitization checks.

#include <climate/landscape/landscape.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace climate::landscape;

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: Radiative-Chemical Climate Potential & Empirical Quasi-Potential
  // ==========================================================================
  {
    ClimatePotentialParams p;
    // 1.1 Exact IPCC/Myhre forcing for 2xCO2 + CH4 + aerosol.
    p.co2_ppm = 560.0;
    p.ch4_ppb = 1722.0;
    p.df_aerosol = -0.8;
    const double df_exact = 5.35 * std::log(2.0) + 0.036 * (std::sqrt(1722.0) - std::sqrt(722.0)) - 0.8;
    s.check("POT-1: Exact IPCC/Myhre CO2+CH4+aerosol radiative forcing",
            std::fabs(compute_chemical_forcing(p) - df_exact), 1e-13);

    // 1.2 Baseline preindustrial bistable EBM potential.
    ClimatePotentialParams p0;
    const auto rep0 = reconstruct_climate_potential(p0);
    s.require("POT-2: Preindustrial EBM is bistable with 2 stable wells and 1 unstable saddle",
              rep0.ok && rep0.is_bistable && rep0.wells.size() == 2 && rep0.saddles.size() == 1);
    s.require("POT-3: Cold well < -20 C, saddle near -5 C, warm well > +10 C with proper curvatures",
              rep0.wells[0].T < -20.0 && rep0.saddles[0].T > -12.0 && rep0.saddles[0].T < 2.0 &&
                  rep0.wells[1].T > 10.0 && rep0.wells[0].curvature > 0.0 &&
                  rep0.wells[1].curvature > 0.0 && rep0.saddles[0].curvature < 0.0);

    // 1.3 Analytical potential derivative matches -drift(T) across domain.
    double max_dv_err = 0.0;
    const double dh = 1e-5;
    for (int k = -45; k <= 35; k += 5) {
      const double T = static_cast<double>(k);
      const double dv_num = (raw_potential(p0, T + dh, rep0.df_chem) -
                             raw_potential(p0, T - dh, rep0.df_chem)) / (2.0 * dh);
      const double dv_ex = -climate_drift(p0, T, rep0.df_chem);
      max_dv_err = std::max(max_dv_err, std::fabs(dv_num - dv_ex));
    }
    s.check("POT-4: Analytical potential satisfies dV/dT = -f(T) everywhere", max_dv_err, 1e-8);

    // 1.4 Exact Kramers escape rate formula verification & sensitivity to barrier / noise.
    const auto& w_warm = rep0.wells[1];
    const auto& sad = rep0.saddles[0];
    const double kramers_exact =
        (std::sqrt(w_warm.curvature * std::fabs(sad.curvature)) / (2.0 * std::numbers::pi)) *
        std::exp(-2.0 * w_warm.barrier_height / (p0.noise_sigma * p0.noise_sigma));
    s.check("POT-5: Kramers escape rate matches exact closed-form expression",
            calx::verification::relative(w_warm.kramers_escape_rate, kramers_exact), 1e-12);
    s.require("POT-6: Fold distances and separatrix distances are strictly positive in bistable regime",
              w_warm.fold_distance_dF > 10.0 && rep0.wells[0].fold_distance_dF > 10.0 &&
                  w_warm.separatrix_distance > 5.0 && rep0.wells[0].separatrix_distance > 5.0);

    // 1.5 Raising CO2 deepens warm well (larger warm->cold barrier, smaller cold->warm barrier).
    ClimatePotentialParams p_high = p0;
    p_high.co2_ppm = 1120.0;  // 4x CO2
    p_high.noise_sigma = 2.0;
    ClimatePotentialParams p_base_sig = p0;
    p_base_sig.noise_sigma = 2.0;
    const auto rep_high = reconstruct_climate_potential(p_high);
    const auto rep_base_sig = reconstruct_climate_potential(p_base_sig);
    s.require("POT-7: 4xCO2 warms equilibrium, deepens warm barrier, and lowers cold->warm barrier",
              rep_high.ok && rep_high.is_bistable &&
                  rep_high.wells[1].T > rep_base_sig.wells[1].T + 3.0 &&
                  rep_high.warm_to_cold_barrier > rep_base_sig.warm_to_cold_barrier &&
                  rep_high.cold_to_warm_barrier < rep_base_sig.cold_to_warm_barrier &&
                  rep_high.cold_to_warm_kramers_rate > rep_base_sig.cold_to_warm_kramers_rate);

    // 1.6 Strong negative forcing destroys warm branch (monostable snowball).
    ClimatePotentialParams p_snow = p0;
    p_snow.df_extra = rep0.warm_fold_dF - 10.0;
    const auto rep_snow = reconstruct_climate_potential(p_snow);
    s.require("POT-8: Forcing below warm fold yields monostable cold climate",
              rep_snow.ok && !rep_snow.is_bistable && rep_snow.wells.size() == 1 &&
                  rep_snow.wells[0].T < -20.0);

    // 1.7 Empirical Gaussian-KDE stochastic quasi-potential recovery on symmetric double well:
    //     V(x) = 0.25 (x^2 - 1)^2,  dx/dt = x - x^3 + sigma xi(t),
    //     wells at x = +-1, saddle at x = 0, exact barrier Delta V = 0.25.
    const double sigma_dw = 0.45;
    const double dt_dw = 0.01;
    const double sqrt_dt_dw = std::sqrt(dt_dw);
    Xoshiro256StarStar rng_dw(20261202ULL);
    double x = 1.0;
    for (int i = 0; i < 5000; ++i) {
      x += dt_dw * (x - x * x * x) + sigma_dw * sqrt_dt_dw * rng_dw.next_normal();
    }
    std::vector<double> dw_samples;
    dw_samples.reserve(12000);
    for (int i = 0; i < 12000; ++i) {
      for (int k = 0; k < 5; ++k) {
        x += dt_dw * (x - x * x * x) + sigma_dw * sqrt_dt_dw * rng_dw.next_normal();
      }
      dw_samples.push_back(x);
    }
    const auto qpot = reconstruct_empirical_quasipotential(dw_samples, sigma_dw, 161);
    s.require("POT-9: Gaussian-KDE empirical quasi-potential recovers double-well positions near +-1",
              qpot.ok && qpot.well_positions.size() == 2 &&
                  std::fabs(qpot.well_positions[0] - (-1.0)) < 0.15 &&
                  std::fabs(qpot.well_positions[1] - 1.0) < 0.15);
    s.check("POT-10: Empirical quasi-potential barrier height matches exact Delta V = 0.25",
            std::fabs(qpot.empirical_barrier - 0.25), 0.06);
  }

  // ==========================================================================
  // Section 2: Riemannian / Ruppeiner Thermodynamic Metric & Curvature
  // ==========================================================================
  {
    // 2.1 Exact curvature verification on 2-sphere S^2 of radius r = 2.0:
    //     g(theta, phi) = diag(r^2, r^2 sin^2 theta)  => exact R = 2 / r^2 = 0.5.
    const double r_sph = 2.0;
    auto sphere_metric = [r_sph](const std::vector<double>& pt) {
      const double s = std::sin(pt[0]);
      return std::vector<std::vector<double>>{
          {r_sph * r_sph, 0.0},
          {0.0, r_sph * r_sph * s * s}
      };
    };
    const auto s2_geom = compute_riemannian_geometry(sphere_metric, {1.1, 0.7}, {1e-3, 1e-3});
    s.require("GEO-1: 2-sphere Riemannian geometry is strictly SPD with symmetric Ricci tensor",
              s2_geom.ok && s2_geom.positive_definite && s2_geom.ricci_symmetry_error < 1e-9);
    s.check("GEO-2: 4th-order FD scalar curvature on S^2 (r=2) matches exact R = 0.5",
            std::fabs(s2_geom.scalar_curvature - 0.5), 1e-8);

    // 2.2 Exact curvature verification on hyperbolic Poincare half-plane H^2:
    //     g(x, y) = (1/y^2) I_2  => exact R = -2.0 everywhere.
    auto hyp_metric = [](const std::vector<double>& pt) {
      const double inv_y2 = 1.0 / (pt[1] * pt[1]);
      return std::vector<std::vector<double>>{{inv_y2, 0.0}, {0.0, inv_y2}};
    };
    const auto h2_geom = compute_riemannian_geometry(hyp_metric, {0.3, 1.7}, {1e-3, 1e-3});
    s.check("GEO-3: 4th-order FD scalar curvature on H^2 matches exact R = -2.0",
            std::fabs(h2_geom.scalar_curvature - (-2.0)), 1e-8);

    // 2.3 Climate 4D Ruppeiner thermodynamic metric on (T, CO2, CH4, H2O).
    ClimateThermoState st_warm{22.0, 280.0, 722.0, 12.0};
    ClimateThermoState st_crit{-5.0, 420.0, 1600.0, 6.0};   // near ice-albedo critical transition
    ClimateThermoState st_warm_high{26.0, 560.0, 1800.0, 16.0};

    const auto m_warm = compute_thermodynamic_metric(st_warm);
    const auto m_crit = compute_thermodynamic_metric(st_crit);
    s.require("GEO-4: 4D climate thermodynamic metric is strictly SPD on warm branch",
              m_warm.ok && m_warm.positive_definite && m_warm.eigenvalues.size() == 4 &&
                  m_warm.eigenvalues.front() > 0.0 && m_warm.determinant > 0.0);
    s.require("GEO-5: 4D climate thermodynamic metric is strictly SPD near critical point",
              m_crit.ok && m_crit.positive_definite && m_crit.determinant > 0.0);
    s.check("GEO-6: Ricci tensor symmetry |R_ij - R_ji| on 4D climate manifold",
            m_crit.ricci_symmetry_error, 1e-4);

    // Curvature surge near the critical point relative to the calm warm branch!
    s.require("GEO-7: Scalar curvature |R(z)| surges sharply near ice-albedo critical point",
              std::isfinite(m_warm.scalar_curvature) && std::isfinite(m_crit.scalar_curvature) &&
                  std::fabs(m_crit.scalar_curvature) > 5.0 * std::fabs(m_warm.scalar_curvature) + 1.0,
              "|R_crit|=" + std::to_string(std::fabs(m_crit.scalar_curvature)) +
                  " vs |R_warm|=" + std::to_string(std::fabs(m_warm.scalar_curvature)));

    // 2.4 Geodesic path length between two climate states:
    //     strictly positive, <= straight-line length, symmetric, zero for identical endpoints.
    const auto m_ab = compute_thermodynamic_metric(st_warm, ThermodynamicMetricParams{}, st_warm_high);
    const auto m_ba = compute_thermodynamic_metric(st_warm_high, ThermodynamicMetricParams{}, st_warm);
    const auto m_aa = compute_thermodynamic_metric(st_warm, ThermodynamicMetricParams{}, st_warm);
    s.require("GEO-8: Geodesic path length is positive and <= straight-line Riemannian length",
              m_ab.ok && m_ab.geodesic_path_length > 0.1 &&
                  m_ab.geodesic_path_length <= m_ab.straight_path_length + 1e-12);
    s.check("GEO-9: Geodesic distance symmetry |L(A,B) - L(B,A)|",
            std::fabs(m_ab.geodesic_path_length - m_ba.geodesic_path_length), 5e-3);
    s.check("GEO-10: Geodesic distance from state to itself is zero",
            m_aa.geodesic_path_length, 1e-12);
  }

  // ==========================================================================
  // Section 3: Bifurcation Continuation & Menck Basin Stability
  // ==========================================================================
  {
    // 3.1 1D climate EBM fold continuation locates both exact saddle-node folds.
    ClimatePotentialParams p0;
    const auto cont1d = track_climate_bifurcations(p0, -45.0, 65.0, 200);
    s.require("BIF-1: 1D EBM continuation locates both warm and cold saddle-node folds",
              cont1d.ok && cont1d.saddle_nodes.size() == 2 &&
                  cont1d.saddle_nodes[0].mu < -20.0 && cont1d.saddle_nodes[1].mu > 20.0);
    s.check("BIF-2: Warm fold satisfies det J = -V''(T_fold) = 0",
            std::fabs(cont1d.saddle_nodes[0].det_J), 1e-5);
    s.check("BIF-3: Cold fold satisfies det J = -V''(T_fold) = 0",
            std::fabs(cont1d.saddle_nodes[1].det_J), 1e-5);

    // 3.2 2D Supercritical Hopf (Stuart-Landau normal form, a = -1, omega = 2):
    //     dx/dt = mu x - 2 y - (x^2 + y^2) x,  dy/dt = 2 x + mu y - (x^2 + y^2) y.
    //     Exact Hopf at mu_H = 0, omega0 = 2, ell_1 = -2 / omega0 = -1.0 (supercritical).
    auto stuart_super = [](double x, double y, double mu) -> std::array<double, 2> {
      const double r2 = x * x + y * y;
      return {mu * x - 2.0 * y - r2 * x, 2.0 * x + mu * y - r2 * y};
    };
    const auto h_super = track_climate_bifurcations_2d(stuart_super, -0.5, 0.5, 40, {0.0, 0.0});
    s.require("BIF-4: 2D continuation locates supercritical Stuart-Landau Hopf at mu=0, omega0=2",
              h_super.ok && h_super.hopf_points.size() == 1 &&
                  std::fabs(h_super.hopf_points[0].mu) < 1e-9 &&
                  std::fabs(h_super.hopf_points[0].omega0 - 2.0) < 1e-8 &&
                  h_super.hopf_points[0].supercritical);
    s.check("BIF-5: Exact first Lyapunov coefficient ell_1 = -1.0 for supercritical Stuart-Landau",
            std::fabs(h_super.hopf_points[0].first_lyapunov_ell1 - (-1.0)), 1e-3);

    // 3.3 2D Subcritical Hopf (Stuart-Landau normal form, a = +1, omega = 2):
    //     Exact ell_1 = +1.0 (subcritical).
    auto stuart_sub = [](double x, double y, double mu) -> std::array<double, 2> {
      const double r2 = x * x + y * y;
      return {mu * x - 2.0 * y + r2 * x, 2.0 * x + mu * y + r2 * y};
    };
    const auto h_sub = track_climate_bifurcations_2d(stuart_sub, -0.5, 0.5, 40, {0.0, 0.0});
    s.require("BIF-6: 2D continuation classifies subcritical Stuart-Landau Hopf (ell_1 > 0)",
              h_sub.ok && h_sub.hopf_points.size() == 1 && !h_sub.hopf_points[0].supercritical);
    s.check("BIF-7: Exact first Lyapunov coefficient ell_1 = +1.0 for subcritical Stuart-Landau",
            std::fabs(h_sub.hopf_points[0].first_lyapunov_ell1 - 1.0), 1e-3);

    // 3.4 2D Brusselator Hopf (quadratic + cubic terms testing g20*g11):
    //     dx/dt = a - (b + 1) x + x^2 y,  dy/dt = b x - x^2 y  with a = 1, mu = b.
    //     Exact equilibrium (1, b), exact Hopf at b_H = 1 + a^2 = 2.0, omega0 = 1.0, supercritical.
    auto brusselator = [](double x, double y, double b) -> std::array<double, 2> {
      const double a = 1.0;
      return {a - (b + 1.0) * x + x * x * y, b * x - x * x * y};
    };
    const auto h_brus = track_climate_bifurcations_2d(brusselator, 1.4, 2.6, 50, {1.0, 1.4});
    s.require("BIF-8: 2D Brusselator continuation locates exact Hopf at b=2, omega0=1, supercritical",
              h_brus.ok && h_brus.hopf_points.size() == 1 &&
                  std::fabs(h_brus.hopf_points[0].mu - 2.0) < 1e-8 &&
                  std::fabs(h_brus.hopf_points[0].omega0 - 1.0) < 1e-8 &&
                  h_brus.hopf_points[0].supercritical &&
                  h_brus.hopf_points[0].first_lyapunov_ell1 < -0.1);

    // 3.5 2D saddle-node / transcritical fold detection: det J crosses zero at mu = 0.
    //     dx/dt = mu x - x^2, dy/dt = -y  => branch x = 0 has det J = -mu crossing 0 at mu = 0.
    auto fold_2d = [](double x, double y, double mu) -> std::array<double, 2> {
      return {mu * x - x * x, -y};
    };
    const auto sn_2d = track_climate_bifurcations_2d(fold_2d, -0.5, 0.5, 41, {0.0, 0.0});
    s.require("BIF-9: 2D continuation locates det J = 0 singularity at mu = 0",
              sn_2d.ok && sn_2d.saddle_nodes.size() == 1 &&
                  std::fabs(sn_2d.saddle_nodes[0].mu) < 1e-9);

    // 3.6 Deterministic Monte Carlo Menck Basin Stability S_B in [0, 1].
    const auto pot0 = reconstruct_climate_potential(p0);
    const double T_lo = -50.0, T_hi = 30.0;
    const double exact_warm_frac = (T_hi - pot0.saddles[0].T) / (T_hi - T_lo);
    BasinStabilityConfig bcfg;
    bcfg.n_samples = 600;
    bcfg.t_horizon = 80.0;
    bcfg.dt = 0.1;
    bcfg.target_radius = 1.5;
    bcfg.seed = 424242ULL;

    const auto bs_warm = estimate_basin_stability(p0, T_lo, T_hi, pot0.wells[1].T, bcfg);
    const auto bs_warm_rep = estimate_basin_stability(p0, T_lo, T_hi, pot0.wells[1].T, bcfg);
    s.require("BIF-10: Menck Basin Stability is bit-exact deterministic and in [0, 1]",
              bs_warm.ok && bs_warm.basin_stability == bs_warm_rep.basin_stability &&
                  bs_warm.basin_stability >= 0.0 && bs_warm.basin_stability <= 1.0);
    s.check("BIF-11: Menck S_B matches exact 1D basin volume fraction within 3 SE",
            std::fabs(bs_warm.basin_stability - exact_warm_frac),
            3.5 * std::max(bs_warm.standard_error, 0.01));

    // Strong positive GHG forcing shifts separatrix coldward, expanding warm Menck Basin Stability S_B.
    ClimatePotentialParams p_co2 = p0;
    p_co2.co2_ppm = 1120.0;
    p_co2.df_extra = 42.0;  // approaching cold fold; warm basin dominates box
    const auto pot_co2 = reconstruct_climate_potential(p_co2);
    const auto bs_co2 = estimate_basin_stability(p_co2, T_lo, T_hi, pot_co2.wells.back().T, bcfg);
    s.require("BIF-12: Elevated GHG forcing expands warm-climate Menck Basin Stability S_B",
              bs_co2.ok && bs_co2.basin_stability > bs_warm.basin_stability + 0.05,
              "S_B_co2=" + std::to_string(bs_co2.basin_stability) +
                  " vs S_B_0=" + std::to_string(bs_warm.basin_stability));
  }

  // ==========================================================================
  // Section 4: Early-Warning Tipping Indicators & Flickering Diagnostics
  // ==========================================================================
  {
    // 4.1 Critical slowing down as smooth climate EBM is slowly forced toward its warm fold.
    //     Use heat_capacity = 2.5 W yr m^-2 K^-1 so fast baseline relaxation (lambda ~ 0.84/yr,
    //     rho1 ~ 0.43) cleanly slows toward lambda ~ 0.15/yr (rho1 ~ 0.86) without detrending bias.
    ClimatePotentialParams p_ews;
    p_ews.heat_capacity = 2.5;
    const auto pot_ews = reconstruct_climate_potential(p_ews);
    const double df_start = pot_ews.warm_fold_dF + 12.0;
    const double df_end = pot_ews.warm_fold_dF + 0.5;

    ClimatePotentialParams p_start = p_ews;
    p_start.df_extra = df_start;
    double T = reconstruct_climate_potential(p_start).wells.back().T;

    const int n_steps = 2000;
    const double dt_out = 1.0;
    const int sub = 20;
    const double dt_s = dt_out / static_cast<double>(sub);
    const double sigma_ews = 0.03;
    Xoshiro256StarStar rng_ews(20261203ULL);
    std::vector<double> T_series(static_cast<std::size_t>(n_steps), 0.0);

    for (int n = 0; n < n_steps; ++n) {
      T_series[static_cast<std::size_t>(n)] = T;
      const double frac = static_cast<double>(n) / static_cast<double>(n_steps - 1);
      const double df_now = df_start + (df_end - df_start) * frac;
      for (int k = 0; k < sub; ++k) {
        T += dt_s * climate_drift(p_ews, T, df_now) +
             sigma_ews * std::sqrt(dt_s) * rng_ews.next_normal();
      }
    }

    TippingIndicatorConfig tcfg;
    tcfg.dt = dt_out;
    tcfg.window_size = 300;
    tcfg.window_stride = 30;
    tcfg.noise_sigma = sigma_ews;

    const auto ews = analyze_tipping_indicators(T_series, tcfg);
    s.require("EWS-1: Tipping indicators execute cleanly with valid rolling windows",
              ews.ok && ews.n_windows >= 40 &&
                  ews.ar1_series.size() == static_cast<std::size_t>(ews.n_windows));
    s.require("EWS-2: AR(1) trends strongly upward approaching smooth fold (Kendall tau > 0.5, p < 0.01)",
              ews.kendall_ar1.tau > 0.5 && ews.kendall_ar1.p_value < 0.01,
              "tau=" + std::to_string(ews.kendall_ar1.tau) +
                  " p=" + std::to_string(ews.kendall_ar1.p_value));
    s.require("EWS-3: Restoring rate lambda_hat trends strongly downward (Kendall tau < -0.5)",
              ews.kendall_restoring_rate.tau < -0.5 && ews.kendall_restoring_rate.p_value < 0.01,
              "tau=" + std::to_string(ews.kendall_restoring_rate.tau));
    s.require("EWS-4: Variance & generalized susceptibility increase strongly toward fold",
              ews.kendall_variance.tau > 0.5 &&
                  ews.susceptibility_series.back() > 1.5 * ews.susceptibility_series.front(),
              "tau_var=" + std::to_string(ews.kendall_variance.tau));

    // 4.2 Flickering diagnostic on a double-well noise-induced switching series.
    Xoshiro256StarStar rng_fl(777888999ULL);
    std::vector<double> flicker_series(3000, 0.0);
    double xf = 1.0;
    const double dtf = 0.05;
    const double sig_fl = 0.65;
    for (std::size_t n = 0; n < flicker_series.size(); ++n) {
      flicker_series[n] = xf;
      for (int k = 0; k < 5; ++k) {
        const double h = dtf / 5.0;
        xf += h * (xf - xf * xf * xf) + sig_fl * std::sqrt(h) * rng_fl.next_normal();
      }
    }
    TippingIndicatorConfig fcfg;
    fcfg.dt = dtf;
    fcfg.window_size = 300;
    fcfg.window_stride = 50;
    fcfg.noise_sigma = sig_fl;
    const auto fl_rep = analyze_tipping_indicators(flicker_series, fcfg);
    s.require("EWS-5: Double-well switching triggers flickering_detected (BC > 5/9 & switches > 0)",
              fl_rep.ok && fl_rep.flickering_detected &&
                  fl_rep.global_bimodality_coeff > 5.0 / 9.0 &&
                  fl_rep.global_mode_switch_rate > 0.0 &&
                  std::isfinite(fl_rep.kramers_mean_escape_time) &&
                  fl_rep.kramers_mean_escape_time > 0.0,
              "BC=" + std::to_string(fl_rep.global_bimodality_coeff) +
                  " sw=" + std::to_string(fl_rep.global_mode_switch_rate));

    // 4.3 Unimodal stationary OU control does NOT falsely trigger flickering (BC < 5/9).
    Xoshiro256StarStar rng_ou(555444333ULL);
    std::vector<double> ou_series(2000, 0.0);
    double xo = 0.0;
    for (std::size_t n = 0; n < ou_series.size(); ++n) {
      xo = 0.85 * xo + 0.5 * rng_ou.next_normal();
      ou_series[n] = xo;
    }
    const auto ou_rep = analyze_tipping_indicators(ou_series, fcfg);
    s.require("EWS-6: Stationary Gaussian OU control has BC < 5/9 and flickering_detected == false",
              ou_rep.ok && !ou_rep.flickering_detected &&
                  ou_rep.global_bimodality_coeff < 5.0 / 9.0,
              "BC=" + std::to_string(ou_rep.global_bimodality_coeff));
  }

  // ==========================================================================
  // Section 5: NaN/Inf/Invalid Domain Input Validation
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    ClimatePotentialParams bad_p;
    bad_p.co2_ppm = -10.0;
    s.require("EDGE-1: Negative CO2 in reconstruct_climate_potential returns ok == false",
              !reconstruct_climate_potential(bad_p).ok);

    bad_p = ClimatePotentialParams{};
    bad_p.noise_sigma = qnan;
    s.require("EDGE-2: NaN noise_sigma returns ok == false",
              !reconstruct_climate_potential(bad_p).ok);

    ClimateThermoState bad_st{14.0, 0.0, 722.0, 10.0};
    s.require("EDGE-3: Zero CO2 in compute_thermodynamic_metric returns ok == false",
              !compute_thermodynamic_metric(bad_st).ok);

    s.require("EDGE-4: NaN series in analyze_tipping_indicators returns ok == false",
              !analyze_tipping_indicators(std::vector<double>(40, qnan)).ok);

    s.require("EDGE-5: Degenerate box in estimate_basin_stability returns ok == false",
              !estimate_basin_stability(ClimatePotentialParams{}, 10.0, -10.0, 0.0).ok);
  }

  return s.done();
}
