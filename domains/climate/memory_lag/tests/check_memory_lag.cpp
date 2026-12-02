// Comprehensive pure C++20 verification suite for climate::memory_lag (ADR 0195):
//   1. simulate_multiscale_climate_memory:
//      4-timescale Earth-system memory (mixed layer, Geoffroy et al. 2013 deep ocean
//      with efficacy epsilon, cryosphere ice sheet, Joos et al. 2013 4-box CO2 IRF):
//      exact ECS/ESS, TCR (1%/yr CO2 doubling at yr ~69.66), RWF = TCR/ECS, exact
//      step-response lag conservation law (C_m + eps*C_d)/lambda, Joos CO2 drawdown
//      vs permanent fraction a_0 = 0.2173, committed warming vs ZEC, and efficacy impact.
//   2. simulate_delayed_climate_feedback (via klimax::memory::solve_dde):
//      Suarez-Schopf ENSO Delayed Oscillator exact delay-Hopf threshold tau_crit &
//      Hopf period T_Hopf, subcritical decay vs supercritical limit cycle & period,
//      and multi-lag delayed ice-albedo / permafrost-methane EBM dynamics.
//   3. analyze_climate_masking_and_dde (via klimax::memory::extract_mori_zwanzig_kernel):
//      Exact linear MZ projection of two-layer ocean (tau_mem = C_d / gamma),
//      empirical Volterra GLE climate kernel recovery (eta_NM, 2nd FDT, orthogonality),
//      custom observed series overload, and Out-of-Equilibrium Criticality Masking
//      (slow vs fast ramp masking index, thermal-inertia lag, committed tipping flag,
//      overshoot debt, Ritchie et al. 2021 safe overshoot window vs point of no return).
//   4. NaN/Inf/domain edge-case validation.

#include <climate/memory_lag/memory_lag.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace climate::memory_lag;

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: 4-Timescale Multiscale Climate Memory (Geoffroy + Cryo + Joos)
  // ==========================================================================
  {
    MultiscaleClimateParams p;
    const auto rep = simulate_multiscale_climate_memory(p);

    s.require("MEM-1: 4-timescale Earth-system memory simulation succeeds with finite series",
              rep.ok && rep.t_yr.size() > 100 && rep.co2_ppm.size() == rep.t_yr.size() &&
                  rep.T_m_K.size() == rep.t_yr.size() && rep.ice_anomaly.size() == rep.t_yr.size());

    // 1.1 Exact ECS = F_2x / lambda and ESS = F_2x / (lambda - alpha_ice * beta_ice) > ECS.
    const double ecs_ex = p.F_2x / p.lambda;
    const double ess_ex = p.F_2x / (p.lambda - p.alpha_ice * p.beta_ice);
    s.check("MEM-2: Exact ECS = F_2x / lambda", std::fabs(rep.ecs_K - ecs_ex), 1e-12);
    s.check("MEM-3: Exact ESS = F_2x / (lambda - alpha_ice * beta_ice) > ECS",
            std::fabs(rep.ess_K - ess_ex), 1e-12);
    s.require("MEM-4: Realistic CMIP5 TCR < ECS and Realized Warming Fraction RWF in (0.45, 0.75)",
              rep.tcr_K > 1.5 && rep.tcr_K < rep.ecs_K && rep.rwf > 0.45 && rep.rwf < 0.75,
              "ECS=" + std::to_string(rep.ecs_K) + " TCR=" + std::to_string(rep.tcr_K) +
                  " RWF=" + std::to_string(rep.rwf));

    // 1.2 Exact Geoffroy step-response lag conservation law:
    //     int_0^inf (1 - T_m(t)/ECS) dt = (C_m + eps * C_d) / lambda.
    const double tau_eff_ex = (p.C_m + p.efficacy * p.C_d) / p.lambda;
    s.check("MEM-5: Exact analytical effective lag tau_eff = (C_m + eps*C_d)/lambda",
            std::fabs(rep.tau_eff_analytic_yr - tau_eff_ex), 1e-12);
    s.check("MEM-6: Numerical step-response integral matches analytical tau_eff (< 1%)",
            calx::verification::relative(rep.tau_eff_step_integral_yr, tau_eff_ex), 0.01);
    s.require("MEM-7: Geoffroy fast (~4 yr) and slow (~200 yr) eigen-timescales separate cleanly",
              rep.tau_fast_yr > 2.0 && rep.tau_fast_yr < 10.0 &&
                  rep.tau_slow_yr > 100.0 && rep.tau_slow_yr < 400.0,
              "tau_f=" + std::to_string(rep.tau_fast_yr) +
                  " tau_s=" + std::to_string(rep.tau_slow_yr));

    // 1.3 Joos et al. (2013) 4-box CO2 drawdown after 1000 GtC cessation vs permanent a_0 = 0.2173.
    const double co2_final = rep.co2_ppm.back();
    const double permanent_floor_ppm =
        p.co2_pi_ppm + p.joos_a[0] * (rep.cumulative_emissions_gtc / p.gtc_per_ppm);
    s.require("MEM-8: Joos 4-box CO2 peaks at cessation, decays afterward, and stays above permanent floor",
              rep.co2_at_cessation_ppm > 500.0 && co2_final < rep.co2_at_cessation_ppm - 40.0 &&
                  co2_final > permanent_floor_ppm);

    // 1.4 Committed warming under constant concentration >> ZEC under zero emissions.
    s.require("MEM-9: Constant-concentration committed warming > 0.5 K while ZEC is much smaller",
              rep.committed_warming_const_conc_K > 0.5 &&
                  std::fabs(rep.zec_50yr_K) < rep.committed_warming_const_conc_K &&
                  std::fabs(rep.zec_50yr_K) < 0.6,
              "commit=" + std::to_string(rep.committed_warming_const_conc_K) +
                  " ZEC50=" + std::to_string(rep.zec_50yr_K));

    // 1.5 Slow cryosphere ice-sheet anomaly continues growing after emissions cease.
    const std::size_t idx_cess = static_cast<std::size_t>(p.emission_duration_yr / p.dt_yr);
    s.require("MEM-10: Millennial cryosphere ice anomaly lags T_m and grows post-cessation",
              idx_cess < rep.ice_anomaly.size() &&
                  rep.ice_anomaly.back() > rep.ice_anomaly[idx_cess] &&
                  rep.T_d_K.back() > rep.T_d_K[idx_cess]);

    // 1.6 Higher deep-ocean efficacy epsilon lowers TCR & RWF while preserving ECS identically.
    MultiscaleClimateParams p_high_eps = p;
    p_high_eps.efficacy = 1.8;
    const auto rep_eps = simulate_multiscale_climate_memory(p_high_eps);
    s.require("MEM-11: Higher Geoffroy efficacy lowers TCR/RWF while keeping ECS exact",
              rep_eps.ok && std::fabs(rep_eps.ecs_K - rep.ecs_K) < 1e-12 &&
                  rep_eps.tcr_K < rep.tcr_K && rep_eps.rwf < rep.rwf &&
                  rep_eps.tau_eff_analytic_yr > rep.tau_eff_analytic_yr);
  }

  // ==========================================================================
  // Section 2: Delayed Climate Feedback Oscillators (klimax::memory::solve_dde)
  // ==========================================================================
  {
    // 2.1 Suarez-Schopf ENSO Delayed Oscillator: dh/dt = a h(t) - b h(t - tau) - c h^3.
    //     a = 1, b = 2, c = 1 => exact tau_crit = (pi/3)/sqrt(3) ~ 0.6046 yr, T_Hopf = 2*pi/sqrt(3) ~ 3.6276 yr.
    const double tau_crit_ex = std::acos(0.5) / std::sqrt(3.0);
    const double T_hopf_ex = 2.0 * std::numbers::pi / std::sqrt(3.0);

    EnsoDelayedOscillatorConfig enso_sub;
    enso_sub.a = 1.0; enso_sub.b = 2.0; enso_sub.c = 1.0;
    enso_sub.tau = 0.40;  // < tau_crit ~ 0.6046
    enso_sub.t_end = 45.0;
    const auto r_sub = simulate_delayed_climate_feedback(enso_sub);

    s.check("DDE-CLIM-1: Exact ENSO delay-Hopf threshold tau_crit = arccos(a/b)/sqrt(b^2-a^2)",
            std::fabs(r_sub.tau_crit_exact - tau_crit_ex), 1e-12);
    s.check("DDE-CLIM-2: Exact ENSO Hopf onset period T_Hopf = 2*pi/sqrt(b^2-a^2)",
            std::fabs(r_sub.hopf_period_exact - T_hopf_ex), 1e-12);
    s.require("DDE-CLIM-3: Subcritical ENSO delay (tau=0.40 < tau_crit) damps to equilibrium",
              r_sub.ok && !r_sub.supercritical_oscillation && r_sub.asymptotic_amplitude < 1e-3);

    EnsoDelayedOscillatorConfig enso_near = enso_sub;
    enso_near.tau = 0.72;  // just above tau_crit => limit cycle near T_Hopf
    enso_near.t_end = 60.0;
    const auto r_near = simulate_delayed_climate_feedback(enso_near);
    s.require("DDE-CLIM-4: Supercritical ENSO delay (tau=0.72 > tau_crit) enters limit cycle",
              r_near.ok && r_near.supercritical_oscillation && r_near.asymptotic_amplitude > 0.3,
              "amp=" + std::to_string(r_near.asymptotic_amplitude) +
                  " T_osc=" + std::to_string(r_near.estimated_period));
    s.check("DDE-CLIM-5: Near-onset ENSO oscillation period matches analytical Hopf period (~3.63 yr)",
            calx::verification::relative(r_near.estimated_period, T_hopf_ex), 0.15);

    EnsoDelayedOscillatorConfig enso_long = enso_sub;
    enso_long.tau = 1.20;
    enso_long.t_end = 60.0;
    const auto r_long = simulate_delayed_climate_feedback(enso_long);
    s.require("DDE-CLIM-6: Larger basin transit delay tau=1.20 lengthens period and amplifies ENSO",
              r_long.ok && r_long.supercritical_oscillation &&
                  r_long.estimated_period > r_near.estimated_period &&
                  r_long.asymptotic_amplitude > r_near.asymptotic_amplitude);

    // 2.2 Multi-lag delayed ice-albedo & permafrost-methane EBM via klimax::memory::solve_dde.
    DelayedClimateEbmConfig ebm_pf;
    ebm_pf.df_ext = 3.7;
    ebm_pf.permafrost_gain = 1.5;
    ebm_pf.tau_ice_yr = 6.0;
    ebm_pf.tau_permafrost_yr = 12.0;
    ebm_pf.t_end_yr = 140.0;
    const auto r_pf = simulate_delayed_climate_feedback(ebm_pf);

    DelayedClimateEbmConfig ebm_nopf = ebm_pf;
    ebm_nopf.permafrost_gain = 0.0;
    const auto r_nopf = simulate_delayed_climate_feedback(ebm_nopf);

    s.require("DDE-CLIM-7: Multi-lag delayed ice-albedo + permafrost EBM succeeds cleanly",
              r_pf.ok && r_nopf.ok && r_pf.t.size() == r_nopf.t.size());
    s.require("DDE-CLIM-8: Delayed permafrost-methane feedback adds long-term warming above baseline",
              r_pf.final_state > r_nopf.final_state + 0.35,
              "T_pf=" + std::to_string(r_pf.final_state) +
                  " vs T_nopf=" + std::to_string(r_nopf.final_state));
  }

  // ==========================================================================
  // Section 3: Mori-Zwanzig Climate Kernel & Out-of-Equilibrium Criticality Masking
  // ==========================================================================
  {
    // 3.1 Slow quasistatic ramp stopping well BEFORE warm fold (no tipping, low EWS masking).
    ClimateMaskingConfig slow_cfg;
    slow_cfg.heat_capacity = 25.0;
    slow_cfg.F_start_Wm2 = -10.0;
    slow_cfg.ramp_rate_Wm2_yr = -0.05;  // very slow cooling ramp
    slow_cfg.duration_yr = 100.0;       // ends at F = -15.0 (well above warm fold ~ -30.5)
    slow_cfg.F_safe_Wm2 = 0.0;
    slow_cfg.run_mori_zwanzig = true;

    const auto r_slow = analyze_climate_masking_and_dde(slow_cfg);
    s.require("MASK-1: Slow pre-fold ramp succeeds with valid fold location and no tipping",
              r_slow.ok && r_slow.F_fold_Wm2 < -20.0 &&
                  !r_slow.crossed_equilibrium_fold && !r_slow.committed_tipping_flag);
    s.require("MASK-2: Slow pre-fold ramp has low thermal lag, low EWS masking, and wide safe window",
              std::fabs(r_slow.thermal_inertia_lag_K) < 1.5 &&
                  r_slow.ews_masking_index < 0.15 &&
                  r_slow.safe_reversal_window_yr > 100.0,
              "lag=" + std::to_string(r_slow.thermal_inertia_lag_K) +
                  " mask=" + std::to_string(r_slow.ews_masking_index) +
                  " win=" + std::to_string(r_slow.safe_reversal_window_yr));

    // 3.2 Exact linear MZ projection of Geoffroy two-layer ocean inside analyze_climate_masking_and_dde.
    const double tau_deep_ex = 106.0 / 0.73;  // C_d / gamma ~ 145.205 yr
    const double m0_ex = (1.28 * 0.73) / 7.3; // -B D^-1 C = eps * gamma / C_m
    s.require("MZ-CLIM-1: Exact linear MZ projection of two-layer ocean succeeds on Hurwitz deep layer",
              r_slow.linear_mz.ok && r_slow.linear_mz.fast_block_hurwitz);
    s.check("MZ-CLIM-2: Exact deep-ocean memory time tau_mem = C_d / gamma",
            std::fabs(r_slow.linear_mz.tau_mem - tau_deep_ex), 1e-10);
    s.check("MZ-CLIM-3: Exact two-layer ocean memory weight M_0 = eps*gamma/C_m",
            std::fabs(r_slow.linear_mz.integral_weight_M0[0][0] - m0_ex), 1e-12);

    // 3.3 Empirical Volterra GLE extraction on synthetic 2-layer stochastic climate trajectory.
    //     Exact kernel: K(tau) = (a_m*gamma_w + b_m*c_m) * exp(-(gamma_w + a_m)*tau) = 1.28 * exp(-1.6*tau).
    const double k0_ex = 0.4 * 1.2 + 1.0 * 0.8;  // 1.28
    const double rate_ex = 1.2 + 0.4;            // 1.6
    const double T_max_k = slow_cfg.mz_max_lag * slow_cfg.mz_dt;
    const double m0_emp_ex = (k0_ex / rate_ex) * (1.0 - std::exp(-rate_ex * T_max_k));
    s.require("MZ-CLIM-4: Empirical Mori-Zwanzig climate kernel deconvolution succeeds",
              r_slow.empirical_mz.ok && r_slow.empirical_mz.kernel.size() == 61 &&
                  r_slow.empirical_mz.non_markovianity_index > 0.6);
    s.check("MZ-CLIM-5: Empirical climate memory integral M_0 matches exact 2-layer GLE",
            calx::verification::relative(r_slow.empirical_mz.memory_integral, m0_emp_ex), 0.15);
    s.require("MZ-CLIM-6: Empirical climate GLE satisfies orthogonality and 2nd FDT",
              r_slow.empirical_mz.orthogonality_residual < 0.08 &&
                  r_slow.empirical_mz.fdt_correlation > 0.90,
              "orth=" + std::to_string(r_slow.empirical_mz.orthogonality_residual) +
                  " fdt_corr=" + std::to_string(r_slow.empirical_mz.fdt_correlation));

    // 3.4 Fast ramp overshooting just past the equilibrium fold:
    //     Demonstrates high EWS masking, committed tipping if frozen, AND Ritchie et al. (2021)
    //     thermal-inertia safe overshoot (immediate reversal still rescues the warm branch!).
    ClimateMaskingConfig fast_safe_os;
    fast_safe_os.heat_capacity = 30.0;
    fast_safe_os.F_start_Wm2 = -10.0;
    fast_safe_os.ramp_rate_Wm2_yr = -1.2;  // fast cooling ramp
    fast_safe_os.duration_yr = 20.0;       // ends at F = -34.0 (past warm fold ~ -30.5 by ~3.5 W/m^2!)
    fast_safe_os.reversal_rate_Wm2_yr = 2.0;
    fast_safe_os.F_safe_Wm2 = 0.0;
    fast_safe_os.run_mori_zwanzig = false;

    const auto r_fast = analyze_climate_masking_and_dde(fast_safe_os);
    s.require("MASK-3: Fast ramp overshoots warm fold and sets committed_tipping_flag == true",
              r_fast.ok && r_fast.crossed_equilibrium_fold && r_fast.committed_tipping_flag &&
                  r_fast.overshoot_past_fold_Wm2 > 1.0 && r_fast.overshoot_debt_K > 20.0,
              "overshoot=" + std::to_string(r_fast.overshoot_past_fold_Wm2) +
                  " debt=" + std::to_string(r_fast.overshoot_debt_K));
    s.require("MASK-4: Fast ramp exhibits massive EWS masking index (> 0.65) vs slow ramp",
              r_fast.ews_masking_index > 0.65 &&
                  r_fast.ews_masking_index > r_slow.ews_masking_index + 0.5 &&
                  std::fabs(r_fast.thermal_inertia_lag_K) > 10.0,
              "mask_fast=" + std::to_string(r_fast.ews_masking_index) +
                  " lag=" + std::to_string(r_fast.thermal_inertia_lag_K));
    s.require("MASK-5: Ritchie safe-overshoot window remains positive just past fold under large inertia",
              r_fast.safe_reversal_window_yr > 0.5 && r_fast.safe_reversal_window_yr < 40.0,
              "safe_window=" + std::to_string(r_fast.safe_reversal_window_yr) + " yr");

    // 3.5 Deep overshoot past the point of no return => safe_reversal_window_yr drops to 0!
    ClimateMaskingConfig deep_os = fast_safe_os;
    deep_os.duration_yr = 45.0;  // ends at F = -64 W/m^2, T already plunged onto cold branch
    const auto r_deep = analyze_climate_masking_and_dde(deep_os);
    s.require("MASK-6: Deep overshoot past point of no return yields safe_reversal_window_yr == 0",
              r_deep.ok && r_deep.committed_tipping_flag && r_deep.safe_reversal_window_yr == 0.0);

    // 3.6 Warming ramp past the cold fold symmetrically detects committed warming tipping & masking.
    ClimateMaskingConfig warm_ramp;
    warm_ramp.heat_capacity = 25.0;
    warm_ramp.F_start_Wm2 = 20.0;
    warm_ramp.ramp_rate_Wm2_yr = 1.5;  // fast warming ramp toward cold fold (~ +45 W/m^2)
    warm_ramp.duration_yr = 22.0;      // ends at F = +53 W/m^2 (past cold fold!)
    warm_ramp.F_safe_Wm2 = 0.0;
    warm_ramp.run_mori_zwanzig = false;
    const auto r_warm = analyze_climate_masking_and_dde(warm_ramp);
    s.require("MASK-7: Warming ramp past cold fold detects committed tipping and high EWS masking",
              r_warm.ok && !r_warm.cooling_toward_warm_fold && r_warm.crossed_equilibrium_fold &&
                  r_warm.committed_tipping_flag && r_warm.ews_masking_index > 0.5);

    // 3.7 Caller-supplied observed climate temperature & forcing series passes directly to MZ GLE.
    klimax::memory::Xoshiro256StarStar rng_obs(314159ULL);
    std::vector<double> obs_T(8000, 0.0), obs_F(8000, 0.0);
    double to = 0.0;
    const double dto = 0.02;
    for (std::size_t n = 0; n < obs_T.size(); ++n) {
      const double t = static_cast<double>(n) * dto;
      obs_F[n] = std::sin(0.5 * t) + 0.4 * std::cos(1.3 * t);
      obs_T[n] = to;
      to += dto * (-0.8 * to + 0.6 * obs_F[n]) + 0.03 * std::sqrt(dto) * rng_obs.next_normal();
    }
    ClimateMaskingConfig obs_cfg = fast_safe_os;
    obs_cfg.run_mori_zwanzig = true;
    obs_cfg.mz_dt = dto;
    obs_cfg.mz_max_lag = 30;
    const auto r_obs = analyze_climate_masking_and_dde(obs_cfg, obs_T, obs_F);
    s.check("MZ-CLIM-7: External observed (T, F) series recovers forcing susceptibility beta ~ 0.6",
            std::fabs(r_obs.empirical_mz.forcing_coeff - 0.6), 0.08);
  }

  // ==========================================================================
  // Section 4: NaN/Inf/Invalid Domain Input Validation
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    MultiscaleClimateParams bad_m;
    bad_m.lambda = -1.0;
    s.require("EDGE-1: Negative feedback lambda in simulate_multiscale_climate_memory -> ok == false",
              !simulate_multiscale_climate_memory(bad_m).ok);

    bad_m = MultiscaleClimateParams{};
    bad_m.alpha_ice = 10.0;  // unstable runaway ESS (lambda - alpha*beta <= 0)
    s.require("EDGE-2: Unstable runaway ice feedback (lambda_ess <= 0) -> ok == false",
              !simulate_multiscale_climate_memory(bad_m).ok);

    EnsoDelayedOscillatorConfig bad_e;
    bad_e.tau = -0.5;
    s.require("EDGE-3: Negative delay in ENSO DDE -> ok == false",
              !simulate_delayed_climate_feedback(bad_e).ok);

    DelayedClimateEbmConfig bad_ebm;
    bad_ebm.heat_capacity = qnan;
    s.require("EDGE-4: NaN heat capacity in delayed EBM -> ok == false",
              !simulate_delayed_climate_feedback(bad_ebm).ok);

    ClimateMaskingConfig bad_mask;
    bad_mask.reversal_rate_Wm2_yr = 0.0;
    s.require("EDGE-5: Zero reversal rate in analyze_climate_masking_and_dde -> ok == false",
              !analyze_climate_masking_and_dde(bad_mask).ok);
  }

  return s.done();
}
