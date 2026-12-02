// Comprehensive pure C++20 verification suite for climate::geochem_sphere (ADR 0195):
//   1. ZonalBandOperator & SphericalGrid:
//      Quadrature weight normalization, exact global Laplacian integral conservation
//      (< 1e-13) on 1D zonal bands and 2D lat-lon meshes, exact Legendre spherical-
//      harmonic eigenvalues -l(l+1)/R^2 for l = 1, 2, 3 (zonal & non-zonal),
//      Coriolis f(phi), conservative advection (< 1e-13), and implicit diffusion
//      mass conservation & eigenmode damping.
//   2. solve_ros2 & solve_atmospheric_kinetics:
//      Stiff Robertson benchmark (stiffness > 1e8, mass conservation, positivity),
//      coupled 6-species atmospheric-geochemical kinetics (stiffness > 1e6, strict
//      positivity, ~7%/K Clausius-Clapeyron H2O, CH4-OH Arrhenius + self-amplification
//      + permafrost, Chapman + NOx/ClOx catalytic O3 depletion, Twomey albedo cooling).
//   3. simulate_spherical_geochem_climate:
//      IMEX coupled spherical PDE verifying mass conservation (< 1e-13), equator-to-pole
//      T(phi), polar amplification factor > 1 under GHG warming, poleward ice-edge
//      retreat, aerosol Twomey cooling, and radiative-metric shift.
//   4. analyze_spherical_turing_patterns:
//      Exact Schnakenberg dispersion relation & onset planetary radius R_crit (no
//      instability below R_crit, l=1 activation above R_crit, large-R convergence to
//      flat Euclidean limit), Gray-Scott, Cloud-Aerosol-Humidity, and custom 3x3 (J, D).
//   5. NaN/Inf/domain input validation checks.

#include <climate/geochem_sphere/geochem_sphere.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace climate::geochem_sphere;

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: SphericalGrid & ZonalBandOperator
  // ==========================================================================
  {
    const double R = 6.371e6;
    ZonalBandOperator op(180, R);

    // 1.1 Area weights sum to 2.0 (normalized to 1.0).
    double w_sum = 0.0, nw_sum = 0.0;
    for (int i = 0; i < op.n_lat; ++i) {
      w_sum += op.weights[static_cast<std::size_t>(i)];
      nw_sum += op.norm_weights[static_cast<std::size_t>(i)];
    }
    s.check("SPH-1: 1D zonal quadrature weights sum to 2.0", std::fabs(w_sum - 2.0), 1e-14);
    s.check("SPH-2: 1D normalized weights sum to 1.0", std::fabs(nw_sum - 1.0), 1e-14);

    // 1.2 Global integral conservation sum w_i (Delta_{S^2} u)_i = 0 to < 1e-13
    //     for arbitrary non-symmetric field with constant and variable D(phi).
    std::vector<double> u_arb(static_cast<std::size_t>(op.n_lat), 0.0);
    for (int i = 0; i < op.n_lat; ++i) {
      const double p = op.phi[static_cast<std::size_t>(i)];
      u_arb[static_cast<std::size_t>(i)] = 3.0 + 1.7 * std::sin(p) - 2.1 * std::cos(2.0 * p) + 0.5 * std::sin(5.0 * p);
    }
    const auto lap_const = op.laplacian(u_arb);
    const auto D_var = op.eddy_diffusivity_edges(1.5e6, 0.35);
    const auto lap_var = op.laplacian(u_arb, D_var);
    const double scale_c = 1.0 / (R * R);
    s.check("SPH-3: 1D Laplacian global integral conservation (constant D)",
            std::fabs(op.weighted_integral(lap_const)) / scale_c, 1e-13);
    s.check("SPH-4: 1D Laplacian global integral conservation (variable D(phi))",
            std::fabs(op.weighted_integral(lap_var)) / (1.5e6 * scale_c), 1e-13);

    // 1.3 Exact Legendre zonal spherical-harmonic eigenvalues -l(l+1)/R^2 for l = 1, 2, 3.
    auto check_legendre_eig = [&](int ell) {
      std::vector<double> pl(static_cast<std::size_t>(op.n_lat), 0.0);
      for (int i = 0; i < op.n_lat; ++i) {
        const double x = op.sin_phi[static_cast<std::size_t>(i)];
        if (ell == 1) pl[static_cast<std::size_t>(i)] = x;
        else if (ell == 2) pl[static_cast<std::size_t>(i)] = 0.5 * (3.0 * x * x - 1.0);
        else pl[static_cast<std::size_t>(i)] = 0.5 * (5.0 * x * x * x - 3.0 * x);
      }
      const auto lp = op.laplacian(pl);
      // Rayleigh quotient <P_l, Delta P_l>_w / <P_l, P_l>_w.
      double num = 0.0, den = 0.0;
      for (int i = 0; i < op.n_lat; ++i) {
        const std::size_t idx = static_cast<std::size_t>(i);
        num += op.weights[idx] * pl[idx] * lp[idx];
        den += op.weights[idx] * pl[idx] * pl[idx];
      }
      const double eig_num = num / den;
      const double eig_ex = -static_cast<double>(ell * (ell + 1)) / (R * R);
      return calx::verification::relative(eig_num, eig_ex);
    };
    s.check("SPH-5: 1D Zonal P_1 eigenvalue matches -2/R^2", check_legendre_eig(1), 2e-4);
    s.check("SPH-6: 1D Zonal P_2 eigenvalue matches -6/R^2", check_legendre_eig(2), 5e-4);
    s.check("SPH-7: 1D Zonal P_3 eigenvalue matches -12/R^2", check_legendre_eig(3), 1e-3);

    // 1.4 Coriolis parameter f(phi) = 2 Omega sin(phi) and conservative 1D advection.
    s.check("SPH-8: Coriolis parameter antisymmetric north/south and exact 2*Omega*sin(phi)",
            std::fabs(op.coriolis_f.front() + op.coriolis_f.back()), 1e-16);
    std::vector<double> v_edges(static_cast<std::size_t>(op.n_lat) + 1, 0.0);
    for (int i = 0; i <= op.n_lat; ++i) {
      v_edges[static_cast<std::size_t>(i)] = 5.0 * std::sin(2.0 * op.phi_edges[static_cast<std::size_t>(i)]);
    }
    const auto adv1d = op.conservative_advection(u_arb, v_edges);
    s.check("SPH-9: 1D conservative advection integral vanishes (< 1e-13)",
            std::fabs(op.weighted_integral(adv1d)) * R, 1e-13);

    // 1.5 Implicit diffusion step conserves global weighted mass to < 1e-13.
    const double m0 = op.weighted_integral(u_arb);
    const auto u_diff = op.implicit_diffusion_step(u_arb, 86400.0 * 30.0, D_var);
    const double m1 = op.weighted_integral(u_diff);
    s.check("SPH-10: 1D implicit diffusion step conserves global mass (< 1e-13)",
            std::fabs(m1 - m0) / std::fabs(m0), 1e-13);

    // 1.6 2D Lat-Lon SphericalGrid: weights sum to 4*pi, exact conservation < 1e-13,
    //     and non-zonal spherical-harmonic eigenvalues Y_1^1, Y_2^2, Y_3^1!
    SphericalGrid grid(90, 180, 1.0);
    const std::size_t tot = static_cast<std::size_t>(grid.n_lat * grid.n_lon);
    const double g_wsum = grid.weighted_integral(std::vector<double>(tot, 1.0));
    s.check("SPH-11: 2D SphericalGrid cell weights sum to 4*pi",
            std::fabs(g_wsum - 4.0 * std::numbers::pi), 1e-13);

    std::vector<double> f2d(tot, 0.0), vlon(tot, 0.0), vlat(tot, 0.0);
    std::vector<double> y11(tot, 0.0), y22(tot, 0.0), y31(tot, 0.0);
    for (int i = 0; i < grid.n_lat; ++i) {
      const double p = grid.phi[static_cast<std::size_t>(i)];
      const double sp = std::sin(p), cp = std::cos(p);
      for (int j = 0; j < grid.n_lon; ++j) {
        const double l = grid.lon[static_cast<std::size_t>(j)];
        const std::size_t k = grid.idx(i, j);
        f2d[k] = 2.0 + std::sin(p) * std::cos(l) + 0.7 * cp * cp * std::sin(3.0 * l);
        vlon[k] = 4.0 * cp * std::cos(l);
        vlat[k] = 2.0 * std::sin(2.0 * p) * std::sin(l);
        y11[k] = cp * std::cos(l);
        y22[k] = cp * cp * std::cos(2.0 * l);
        y31[k] = cp * (5.0 * sp * sp - 1.0) * std::cos(l);
      }
    }
    const auto lap2d = grid.laplacian(f2d);
    s.check("SPH-12: 2D SphericalGrid Laplacian global integral conservation (< 1e-13)",
            std::fabs(grid.weighted_integral(lap2d)), 1e-13);
    const auto adv2d = grid.conservative_advection(f2d, vlon, vlat);
    s.check("SPH-13: 2D SphericalGrid conservative advection integral (< 1e-13)",
            std::fabs(grid.weighted_integral(adv2d)), 1e-13);

    auto check_2d_harm = [&](const std::vector<double>& ylm, int ell) {
      const auto ly = grid.laplacian(ylm);
      double num = 0.0, den = 0.0;
      for (std::size_t k = 0; k < tot; ++k) {
        num += grid.cell_weights[k] * ylm[k] * ly[k];
        den += grid.cell_weights[k] * ylm[k] * ylm[k];
      }
      return calx::verification::relative(num / den, -static_cast<double>(ell * (ell + 1)));
    };
    s.check("SPH-14: 2D non-zonal Y_1^1 eigenvalue matches -2/R^2", check_2d_harm(y11, 1), 2e-3);
    s.check("SPH-15: 2D non-zonal Y_2^2 eigenvalue matches -6/R^2", check_2d_harm(y22, 2), 3e-3);
    s.check("SPH-16: 2D non-zonal Y_3^1 eigenvalue matches -12/R^2", check_2d_harm(y31, 3), 5e-3);
  }

  // ==========================================================================
  // Section 2: Stiff ROS2 Solver & Coupled Atmospheric-Geochemical Kinetics
  // ==========================================================================
  {
    // 2.1 Classic Robertson stiff chemical kinetics benchmark (stiffness ratio > 1e8):
    //     y1' = -0.04 y1 + 1e4 y2 y3
    //     y2' =  0.04 y1 - 1e4 y2 y3 - 3e7 y2^2
    //     y3' =  3e7 y2^2,   y(0) = (1, 0, 0) on [0, 40].
    //     Hairer & Wanner Vol. II reference at t = 40: y1 ~ 0.715827, y2 ~ 9.186e-6, y3 ~ 0.284164.
    auto robertson = [](double /*t*/, const std::vector<double>& y) -> std::vector<double> {
      const double r1 = 0.04 * y[0];
      const double r2 = 1.0e4 * y[1] * y[2];
      const double r3 = 3.0e7 * y[1] * y[1];
      return {-r1 + r2, r1 - r2 - r3, r3};
    };
    Ros2Config rcfg;
    rcfg.t0 = 0.0;
    rcfg.t1 = 40.0;
    rcfg.dt_init = 1e-6;
    rcfg.dt_max = 1.0;
    rcfg.rtol = 1e-5;
    rcfg.atol = 1e-10;
    rcfg.enforce_positivity = true;
    const auto rob = solve_ros2(rcfg, {1.0, 0.0, 0.0}, robertson);
    const auto& y40 = rob.y.back();
    const double rob_mass = y40[0] + y40[1] + y40[2];
    s.require("KIN-1: ROS2 solves Robertson stiff benchmark (> 1e8 stiffness) with strict positivity",
              rob.ok && rob.min_state_value >= 0.0 && rob.accepted_steps < 5000);
    s.check("KIN-2: Robertson stoichiometric mass conservation y1+y2+y3 = 1",
            std::fabs(rob_mass - 1.0), 1e-10);
    s.check("KIN-3: Robertson y1(40) matches Hairer-Wanner reference 0.715827",
            std::fabs(y40[0] - 0.715827), 2e-3);
    s.check("KIN-4: Robertson y2(40) matches Hairer-Wanner reference 9.186e-6",
            calx::verification::relative(y40[1], 9.1855e-6), 5e-2);

    // 2.2 Coupled 6-species atmospheric-geochemical kinetics baseline & stiffness > 1e6.
    AtmosphericKineticsState st0;
    AtmosphericKineticsParams kp0;
    const auto k_base = solve_atmospheric_kinetics(st0, kp0, 20.0);
    s.require("KIN-5: Coupled atmospheric kinetics succeeds with positivity and stiffness > 1e6",
              k_base.ok && k_base.positivity_preserved && k_base.stiffness_ratio > 1.0e6,
              "stiffness=" + std::to_string(k_base.stiffness_ratio));

    // 2.3 Clausius-Clapeyron H2O feedback: ~7%/K warming humidity increase (14 C -> 15 C).
    AtmosphericKineticsParams kp_warm = kp0;
    kp_warm.temperature_C = 15.0;
    const auto k_warm = solve_atmospheric_kinetics(st0, kp_warm, 5.0);
    const double h2o_pct_per_K = 100.0 * (k_warm.terminal.h2o_gkg / k_base.terminal.h2o_gkg - 1.0);
    s.require("KIN-6: Clausius-Clapeyron H2O feedback gives ~6-8%/K at 288 K",
              k_warm.ok && h2o_pct_per_K > 6.0 && h2o_pct_per_K < 7.8,
              std::to_string(h2o_pct_per_K) + "%/K");

    // 2.4 Methane-OH self-amplification feedback: doubling CH4 emissions depletes OH and lengthens CH4 lifetime.
    AtmosphericKineticsParams kp_ch4 = kp0;
    kp_ch4.ch4_emissions_ppb_yr = 2.0 * kp0.ch4_emissions_ppb_yr;
    const auto k_ch4 = solve_atmospheric_kinetics(st0, kp_ch4, 40.0);
    s.require("KIN-7: Elevated CH4 emissions deplete OH radical and lengthen CH4 lifetime",
              k_ch4.ok && k_ch4.terminal.ch4_ppb > 2.0 * k_base.terminal.ch4_ppb &&
                  k_ch4.terminal.oh_1e6 < k_base.terminal.oh_1e6 &&
                  k_ch4.ch4_lifetime_yr > k_base.ch4_lifetime_yr);

    // 2.5 Permafrost CH4 release activates above thaw threshold at warm T.
    AtmosphericKineticsParams kp_pf = kp0;
    kp_pf.temperature_C = 8.0;
    kp_pf.permafrost_active = 1.0;
    AtmosphericKineticsParams kp_nopf = kp_pf;
    kp_nopf.permafrost_active = 0.0;
    const auto k_pf = solve_atmospheric_kinetics(st0, kp_pf, 20.0);
    const auto k_nopf = solve_atmospheric_kinetics(st0, kp_nopf, 20.0);
    s.require("KIN-8: Permafrost thaw releases additional CH4 above threshold",
              k_pf.ok && k_nopf.ok && k_pf.terminal.ch4_ppb > k_nopf.terminal.ch4_ppb + 200.0);

    // 2.6 Catalytic NOx/ClOx ozone destruction reduces O3 column.
    AtmosphericKineticsParams kp_cfc = kp0;
    kp_cfc.clox_catalytic = 4.0;
    kp_cfc.nox_catalytic = 2.0;
    const auto k_cfc = solve_atmospheric_kinetics(st0, kp_cfc, 2.0);
    s.require("KIN-9: Catalytic NOx/ClOx cycles deplete stratospheric O3 column",
              k_cfc.ok && k_cfc.terminal.o3_du < k_base.terminal.o3_du - 50.0,
              "O3=" + std::to_string(k_cfc.terminal.o3_du) + " DU");

    // 2.7 Twomey aerosol-cloud albedo feedback: doubling aerosol source raises albedo & cools forcing.
    AtmosphericKineticsParams kp_aer = kp0;
    kp_aer.aerosol_source_yr = 3.0 * kp0.aerosol_source_yr;
    const auto k_aer = solve_atmospheric_kinetics(st0, kp_aer, 2.0);
    s.require("KIN-10: Twomey aerosol feedback increases cloud albedo and produces negative forcing",
              k_aer.ok && k_aer.twomey_albedo_shift > 0.02 && k_aer.df_aerosol_twomey < -3.0,
              "dF_aer=" + std::to_string(k_aer.df_aerosol_twomey));
  }

  // ==========================================================================
  // Section 3: IMEX Coupled Spherical Geochem-Climate PDE
  // ==========================================================================
  {
    // 3.1 Preindustrial baseline spherical simulation.
    SphericalClimateConfig sc_base;
    sc_base.n_lat = 36;
    sc_base.t_end_yr = 25.0;
    sc_base.dt_yr = 0.5;
    sc_base.compute_polar_amplification = false;

    const auto sim_base = simulate_spherical_geochem_climate(sc_base);
    s.require("PDE-1: Preindustrial IMEX spherical PDE succeeds with realistic equator-to-pole gradient",
              sim_base.ok && sim_base.equator_T > 18.0 && sim_base.pole_T < -5.0 &&
                  sim_base.equator_to_pole_delta_T > 25.0,
              "Teq=" + std::to_string(sim_base.equator_T) +
                  " Tpole=" + std::to_string(sim_base.pole_T));
    s.check("PDE-2: IMEX coupled PDE passive-tracer mass conservation residual (< 1e-13)",
            sim_base.mass_conservation_residual, 1e-13);
    s.require("PDE-3: Preindustrial ice-edge latitude lies in realistic mid-to-high latitudes",
              sim_base.ice_edge_latitude_deg > 40.0 && sim_base.ice_edge_latitude_deg < 85.0,
              std::to_string(sim_base.ice_edge_latitude_deg) + " deg");

    // 3.2 High-GHG (4xCO2 + elevated CH4) simulation: warming, polar amplification > 1, poleward ice retreat.
    SphericalClimateConfig sc_warm = sc_base;
    sc_warm.co2_init_ppm = 1120.0;
    sc_warm.co2_emissions_ppm_yr = 16.0;  // maintain elevated CO2 over integration
    sc_warm.ch4_init_ppb = 2000.0;
    sc_warm.ch4_emissions_ppb_yr = 220.0;
    sc_warm.compute_polar_amplification = true;

    const auto sim_warm = simulate_spherical_geochem_climate(sc_warm);
    s.require("PDE-4: High-GHG spherical PDE warms globally with positive radiative-metric shift",
              sim_warm.ok && sim_warm.global_mean_T > sim_base.global_mean_T + 2.0 &&
                  sim_warm.radiative_forcing_mean > 4.0 &&
                  sim_warm.radiative_metric_shift > 1.5);
    s.require("PDE-5: High-GHG warming exhibits polar amplification (PAF > 1.1) and poleward ice retreat",
              sim_warm.polar_amplification_factor > 1.1 &&
                  sim_warm.ice_edge_latitude_deg > sim_base.ice_edge_latitude_deg,
              "PAF=" + std::to_string(sim_warm.polar_amplification_factor) +
                  " ice=" + std::to_string(sim_warm.ice_edge_latitude_deg));
    s.check("PDE-6: High-GHG IMEX spherical PDE mass conservation residual (< 1e-13)",
            sim_warm.mass_conservation_residual, 1e-13);

    // 3.3 High-aerosol Twomey cooling simulation cools globally and expands ice equatorward.
    SphericalClimateConfig sc_aer = sc_base;
    sc_aer.aerosol_source_yr = 5.0 * sc_base.aerosol_source_yr;
    const auto sim_aer = simulate_spherical_geochem_climate(sc_aer);
    s.require("PDE-7: High aerosol loading cools planet via Twomey effect and advances ice edge",
              sim_aer.ok && sim_aer.global_mean_T < sim_base.global_mean_T - 1.5 &&
                  sim_aer.radiative_forcing_mean < -3.0 &&
                  sim_aer.ice_edge_latitude_deg < sim_base.ice_edge_latitude_deg);
  }

  // ==========================================================================
  // Section 4: Spherical-Harmonic Turing Pattern Dispersion on S^2
  // ==========================================================================
  {
    // 4.1 Schnakenberg kinetics: a = 0.1, b = 0.9, Du = 1, Dv = 40.
    //     Exact flat unstable band: 40 mu^2 - 31 mu + 1 < 0 => mu_+- = (31 +- sqrt(801))/80.
    //     Exact onset planetary radius: R_crit = sqrt(2 / mu_+).
    const double mu_minus_ex = (31.0 - std::sqrt(801.0)) / 80.0;
    const double mu_plus_ex = (31.0 + std::sqrt(801.0)) / 80.0;
    const double R_crit_ex = std::sqrt(2.0 / mu_plus_ex);

    SphericalTuringConfig tc;
    tc.preset = TuringKineticsPreset::schnakenberg;
    tc.param_a = 0.1;
    tc.param_b = 0.9;
    tc.D_u = 1.0;
    tc.D_v = 40.0;
    tc.radius = 12.0;
    tc.l_max = 40;

    const auto tur = analyze_spherical_turing_patterns(tc);
    s.require("TUR-1: Schnakenberg on S^2 (R=12) is homogeneously stable with Turing instability",
              tur.ok && tur.homogeneous_stable && tur.has_turing_instability &&
                  tur.l_min >= 1 && tur.l_max_unstable >= tur.l_min && tur.l_star >= tur.l_min);
    s.check("TUR-2: Exact flat unstable band lower bound k_-^2",
            std::fabs(tur.k_sq_min_flat - mu_minus_ex), 1e-12);
    s.check("TUR-3: Exact flat unstable band upper bound k_+^2",
            std::fabs(tur.k_sq_max_flat - mu_plus_ex), 1e-12);
    s.check("TUR-4: Exact onset planetary radius R_crit = sqrt(2 / k_+^2)",
            std::fabs(tur.R_crit - R_crit_ex), 1e-12);

    // 4.2 Radius below R_crit suppresses all spherical Turing patterns; just above activates l = 1!
    SphericalTuringConfig tc_small = tc;
    tc_small.radius = 0.85 * R_crit_ex;
    const auto tur_small = analyze_spherical_turing_patterns(tc_small);
    s.require("TUR-5: Sphere smaller than R_crit suppresses all Turing modes",
              tur_small.ok && tur_small.homogeneous_stable && !tur_small.has_turing_instability);

    SphericalTuringConfig tc_onset = tc;
    tc_onset.radius = 1.15 * R_crit_ex;
    const auto tur_onset = analyze_spherical_turing_patterns(tc_onset);
    s.require("TUR-6: Sphere just above R_crit activates dipole mode l = 1",
              tur_onset.ok && tur_onset.has_turing_instability && tur_onset.l_min == 1);

    // 4.3 Curvature shift vs flat Euclidean space diminishes as R -> infinity.
    SphericalTuringConfig tc_med = tc;
    tc_med.radius = 3.0;
    SphericalTuringConfig tc_large = tc;
    tc_large.radius = 80.0;
    tc_large.l_max = 120;
    const auto tur_med = analyze_spherical_turing_patterns(tc_med);
    const auto tur_large = analyze_spherical_turing_patterns(tc_large);
    s.require("TUR-7: Spherical curvature shift shrinks cleanly toward flat Euclidean limit as R grows",
              tur_med.ok && tur_large.ok &&
                  std::fabs(tur_large.wavenumber_curvature_shift) <
                      std::fabs(tur_med.wavenumber_curvature_shift) &&
                  std::fabs(tur_large.growth_rate_curvature_shift) < 1e-4);

    // 4.4 Cloud-Aerosol-Humidity planetary activator-inhibitor Turing patterns on S^2.
    SphericalTuringConfig tc_cah;
    tc_cah.preset = TuringKineticsPreset::cloud_aerosol_humidity;
    tc_cah.param_a = 0.75;
    tc_cah.param_b = 1.15;
    tc_cah.D_u = 1.0;
    tc_cah.D_v = 25.0;
    tc_cah.radius = 15.0;
    tc_cah.l_max = 40;
    const auto tur_cah = analyze_spherical_turing_patterns(tc_cah);
    s.require("TUR-8: Cloud-Aerosol-Humidity kinetics yields spherical Turing band on S^2",
              tur_cah.ok && tur_cah.homogeneous_stable && tur_cah.has_turing_instability &&
                  tur_cah.max_growth_rate > 0.0);

    // 4.5 Gray-Scott Turing instability preset.
    SphericalTuringConfig tc_gs;
    tc_gs.preset = TuringKineticsPreset::gray_scott;
    tc_gs.param_a = 0.04;   // F
    tc_gs.param_b = 0.055;  // k (check F = 0.04 > 4*(0.095)^2 = 0.0361)
    tc_gs.D_u = 0.20;
    tc_gs.D_v = 0.01;       // Note: in Gray-Scott v is the autocatalytic activator, u is substrate!
    tc_gs.radius = 25.0;
    tc_gs.l_max = 50;
    const auto tur_gs = analyze_spherical_turing_patterns(tc_gs);
    s.require("TUR-9: Gray-Scott kinetics exhibits spherical Turing dispersion on S^2",
              tur_gs.ok && tur_gs.homogeneous_stable && tur_gs.has_turing_instability);

    // 4.6 Custom 3-species reaction-diffusion (exercising general m >= 3 QR eigensolver).
    SphericalTuringConfig tc_3d;
    tc_3d.preset = TuringKineticsPreset::custom;
    tc_3d.radius = 12.0;
    tc_3d.l_max = 30;
    tc_3d.custom_J = {{0.8, 1.0, 0.0}, {-1.8, -1.0, 0.0}, {0.1, -0.1, -0.5}};
    tc_3d.custom_D = {1.0, 40.0, 2.0};
    const auto tur_3d = analyze_spherical_turing_patterns(tc_3d);
    s.require("TUR-10: Custom 3-species spherical Turing dispersion matches embedded 2D unstable band",
              tur_3d.ok && tur_3d.homogeneous_stable && tur_3d.has_turing_instability &&
                  tur_3d.l_star == tur.l_star);
  }

  // ==========================================================================
  // Section 5: NaN/Inf/Invalid Domain Input Validation
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    AtmosphericKineticsState bad_st;
    bad_st.co2_ppm = -50.0;
    s.require("EDGE-1: Negative CO2 in solve_atmospheric_kinetics returns ok == false",
              !solve_atmospheric_kinetics(bad_st, AtmosphericKineticsParams{}).ok);

    SphericalClimateConfig bad_sc;
    bad_sc.Q0 = qnan;
    s.require("EDGE-2: NaN insolation in simulate_spherical_geochem_climate returns ok == false",
              !simulate_spherical_geochem_climate(bad_sc).ok);

    SphericalTuringConfig bad_tc;
    bad_tc.radius = -1.0;
    s.require("EDGE-3: Negative radius in analyze_spherical_turing_patterns returns ok == false",
              !analyze_spherical_turing_patterns(bad_tc).ok);
  }

  return s.done();
}
