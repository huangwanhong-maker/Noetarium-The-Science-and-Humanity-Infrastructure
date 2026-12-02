// Multi-Timescale Climate Thermal/Carbon/Cryosphere Memory, Delayed Climate
// Feedback Oscillators (ENSO & Delayed Ice-Albedo/Permafrost DDE), Empirical
// Mori-Zwanzig Climate Kernel Extraction, and Out-of-Equilibrium Criticality
// Masking Diagnostics (climate::memory_lag, ADR 0195).
//
// Pure header-only C++20; zero file/network/stdout I/O; zero raw new/delete;
// built cleanly atop klimax::memory::{solve_dde, extract_mori_zwanzig_kernel}.
//
// Three core engines:
//   1. simulate_multiscale_climate_memory:
//      Coupled 4-timescale Earth-system memory model: mixed-layer T_m (C_m, yr),
//      deep ocean T_d (C_d, Geoffroy et al. 2013 efficacy epsilon, decades-centuries),
//      cryosphere ice-sheet anomaly I (centuries-millennia), and Joos et al. (2013)
//      4-box CO2 impulse-response function; computes exact ECS, ESS, TCR (1%/yr CO2
//      doubling at yr ~70), realized warming fraction RWF = TCR/ECS, committed warming
//      and Zero Emissions Commitment (ZEC), and effective lag tau_eff.
//   2. simulate_delayed_climate_feedback:
//      Invokes klimax::memory::solve_dde for the Suarez-Schopf ENSO Delayed Oscillator
//      (dh/dt = a h(t) - b h(t - tau) - c h^3) and multi-lag delayed ice-albedo /
//      permafrost-methane EBM, identifying exact delay-Hopf threshold tau_crit and
//      oscillation period T_osc.
//   3. analyze_climate_masking_and_dde:
//      Extracts exact linear & empirical Mori-Zwanzig climate memory kernels K(tau)
//      via klimax::memory::extract_mori_zwanzig_kernel AND evaluates the Out-of-
//      Equilibrium Criticality Masking Diagnostic: thermal-inertia lag T_eq(F) - T,
//      forcing overshoot past equilibrium fold (committed_tipping_flag, overshoot_debt_K),
//      EWS masking index under fast forcing ramp dF/dt, and remaining safe reversal
//      window in years (including Ritchie et al. 2021 safe-overshoot physics).

#pragma once

#include <klimax/memory.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace climate::memory_lag {

namespace detail {

inline double finite_or(double x, double fallback) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double positive_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

// Golden-section search for extremum of f on [lo, hi].
template <class Fn>
inline std::pair<double, double> golden_extremum(Fn&& f, double lo, double hi, bool find_max,
                                                 int iters = 100) {
  const double phi = 0.5 * (std::sqrt(5.0) - 1.0);
  double l = lo, r = hi;
  double m1 = r - phi * (r - l);
  double m2 = l + phi * (r - l);
  double f1 = f(m1), f2 = f(m2);
  for (int k = 0; k < iters; ++k) {
    if (find_max ? (f1 > f2) : (f1 < f2)) {
      r = m2; m2 = m1; f2 = f1;
      m1 = r - phi * (r - l);
      f1 = f(m1);
    } else {
      l = m1; m1 = m2; f1 = f2;
      m2 = l + phi * (r - l);
      f2 = f(m2);
    }
  }
  const double x = 0.5 * (l + r);
  return {x, f(x)};
}

// Bisection root finder on a sign-changing bracket [a, b].
template <class Fn>
inline std::optional<double> bisect_root(Fn&& f, double a, double b, int iters = 80) {
  double fa = f(a), fb = f(b);
  if (!std::isfinite(fa) || !std::isfinite(fb)) return std::nullopt;
  if (fa == 0.0) return a;
  if (fb == 0.0) return b;
  if (fa * fb > 0.0) return std::nullopt;
  for (int k = 0; k < iters; ++k) {
    const double m = 0.5 * (a + b);
    const double fm = f(m);
    if (!std::isfinite(fm)) return std::nullopt;
    if (fa * fm <= 0.0) { b = m; fb = fm; }
    else { a = m; fa = fm; }
  }
  return 0.5 * (a + b);
}

}  // namespace detail

// ============================================================================
// 1. Coupled 4-Timescale Earth-System Climate Memory Model
//    (Mixed Layer + Geoffroy Deep Ocean + Cryosphere Ice Sheet + Joos 4-Box CO2)
// ============================================================================

struct MultiscaleClimateParams {
  // Geoffroy et al. (2013) CMIP5 multi-model mean two-layer ocean parameters:
  double C_m = 7.3;            // Mixed-layer heat capacity (W yr m^-2 K^-1)
  double C_d = 106.0;          // Deep-ocean heat capacity (W yr m^-2 K^-1)
  double lambda = 1.13;        // Radiative feedback parameter (W m^-2 K^-1)
  double gamma = 0.73;         // Deep-ocean heat exchange coeff (W m^-2 K^-1)
  double efficacy = 1.28;      // Deep-ocean heat-uptake efficacy epsilon (Geoffroy et al. 2013)

  // Cryosphere / slow ice-sheet memory (centuries to millennia):
  //   tau_ice dI/dt = beta_ice T_m - I,  radiative contribution +alpha_ice * I.
  double tau_ice_yr = 1000.0;  // Ice-sheet relaxation timescale (yr)
  double beta_ice = 0.20;      // Equilibrium ice-loss response per K
  double alpha_ice = 0.35;     // Ice-sheet radiative feedback (W m^-2 per unit I; alpha*beta = 0.07)

  // Joos et al. (2013) 4-box CO2 impulse-response function (exact IPCC AR5 Table 5):
  //   a = {0.2173, 0.2240, 0.2824, 0.2763}, sum = 1.0
  //   tau = {inf, 394.4, 36.54, 4.304} yr; 1 ppm CO2 = 2.124 GtC.
  std::array<double, 4> joos_a = {0.2173, 0.2240, 0.2824, 0.2763};
  std::array<double, 3> joos_tau_yr = {394.4, 36.54, 4.304};
  double co2_pi_ppm = 280.0;
  double gtc_per_ppm = 2.124;
  double F_2x = 3.7083;        // 5.35 * ln(2) (W m^-2)

  // Scenario configuration (emissions ramp/pulse then cessation for ZEC & committed warming):
  double emission_rate_gtc_yr = 10.0;  // Constant emissions rate during emission phase (GtC/yr)
  double emission_duration_yr = 100.0; // Emissions cease at t = emission_duration_yr (1000 GtC total)
  double post_cessation_yr = 150.0;    // Simulation length after emissions stop (yr)
  double dt_yr = 0.25;                 // RK4 time step (yr)
};

struct MultiscaleClimateReport {
  bool ok = true;
  // Exact analytical & dynamically simulated climate response metrics:
  double ecs_K = 0.0;                        // Equilibrium Climate Sensitivity F_2x / lambda
  double ess_K = 0.0;                        // Earth System Sensitivity F_2x / (lambda - alpha_ice*beta_ice)
  double tcr_K = 0.0;                        // Transient Climate Response at yr ~69.66 (1%/yr CO2 doubling)
  double rwf = 0.0;                          // Realized Warming Fraction TCR / ECS in (0, 1)
  double tau_fast_yr = 0.0;                  // Geoffroy fast ocean eigen-timescale (yr)
  double tau_slow_yr = 0.0;                  // Geoffroy slow deep-ocean eigen-timescale (yr)
  double tau_eff_analytic_yr = 0.0;          // Exact step-response lag (C_m + eps * C_d) / lambda (yr)
  double tau_eff_step_integral_yr = 0.0;     // Numerical integral int (1 - T_m(t)/ECS) dt (yr)

  // Cessation / committed warming & ZEC diagnostics:
  double cumulative_emissions_gtc = 0.0;
  double co2_at_cessation_ppm = 0.0;
  double T_at_cessation_K = 0.0;
  double zec_50yr_K = 0.0;                   // T_m(t_cess + 50) - T_m(t_cess) under zero emissions
  double zec_100yr_K = 0.0;                  // T_m(t_cess + 100) - T_m(t_cess) under zero emissions
  double committed_warming_const_conc_K = 0.0; // T_eq(F_cess) - T_m(t_cess) if CO2 held fixed
  double tcre_K_per_1000gtc = 0.0;           // Transient Climate Response to Cumulative Emissions

  // Scenario time series:
  std::vector<double> t_yr;
  std::vector<double> co2_ppm;
  std::vector<double> forcing_Wm2;
  std::vector<double> T_m_K;
  std::vector<double> T_d_K;
  std::vector<double> ice_anomaly;
  std::vector<double> T_eq_instant_K;
};

namespace detail {

// Integrate the 7-state coupled Earth-system memory ODE by classical RK4:
//   state = [T_m, T_d, I, C_0, C_1, C_2, C_3].
template <class EmissFn, class ExtraForcFn>
inline void integrate_4timescale_rk4(const MultiscaleClimateParams& p,
                                     double t_end,
                                     double dt,
                                     bool include_ice_feedback,
                                     EmissFn&& emiss_fn,
                                     ExtraForcFn&& extra_forcing_fn,
                                     std::vector<double>& t_out,
                                     std::vector<std::array<double, 7>>& y_out,
                                     std::vector<double>& f_out) {
  const int n_steps = std::max(1, static_cast<int>(std::ceil(t_end / dt - 1e-12)));
  const double h = t_end / static_cast<double>(n_steps);

  t_out.clear();
  y_out.clear();
  f_out.clear();
  t_out.reserve(static_cast<std::size_t>(n_steps) + 1);
  y_out.reserve(static_cast<std::size_t>(n_steps) + 1);
  f_out.reserve(static_cast<std::size_t>(n_steps) + 1);

  std::array<double, 7> y{0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  const double f_coeff = p.F_2x / std::numbers::ln2;
  const double ice_fb = include_ice_feedback ? p.alpha_ice : 0.0;

  auto calc_forcing = [&](double t, const std::array<double, 7>& st) noexcept {
    const double co2 = std::max(1.0, p.co2_pi_ppm + st[3] + st[4] + st[5] + st[6]);
    return f_coeff * std::log(co2 / p.co2_pi_ppm) + extra_forcing_fn(t);
  };

  auto rhs = [&](double t, const std::array<double, 7>& st) -> std::array<double, 7> {
    const double F = calc_forcing(t, st);
    const double E_ppm = emiss_fn(t) / p.gtc_per_ppm;
    const double dTm = (F - p.lambda * st[0] - p.efficacy * p.gamma * (st[0] - st[1]) + ice_fb * st[2]) / p.C_m;
    const double dTd = p.gamma * (st[0] - st[1]) / p.C_d;
    const double dI  = (p.beta_ice * st[0] - st[2]) / p.tau_ice_yr;
    const double dC0 = p.joos_a[0] * E_ppm;
    const double dC1 = p.joos_a[1] * E_ppm - st[4] / p.joos_tau_yr[0];
    const double dC2 = p.joos_a[2] * E_ppm - st[5] / p.joos_tau_yr[1];
    const double dC3 = p.joos_a[3] * E_ppm - st[6] / p.joos_tau_yr[2];
    return {dTm, dTd, dI, dC0, dC1, dC2, dC3};
  };

  t_out.push_back(0.0);
  y_out.push_back(y);
  f_out.push_back(calc_forcing(0.0, y));

  for (int step = 0; step < n_steps; ++step) {
    const double t = static_cast<double>(step) * h;
    const auto k1 = rhs(t, y);
    std::array<double, 7> yt{};
    for (std::size_t i = 0; i < 7; ++i) yt[i] = y[i] + 0.5 * h * k1[i];
    const auto k2 = rhs(t + 0.5 * h, yt);
    for (std::size_t i = 0; i < 7; ++i) yt[i] = y[i] + 0.5 * h * k2[i];
    const auto k3 = rhs(t + 0.5 * h, yt);
    for (std::size_t i = 0; i < 7; ++i) yt[i] = y[i] + h * k3[i];
    const auto k4 = rhs(t + h, yt);
    for (std::size_t i = 0; i < 7; ++i) {
      y[i] += (h / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
    const double tn = (step + 1 == n_steps) ? t_end : (static_cast<double>(step + 1) * h);
    t_out.push_back(tn);
    y_out.push_back(y);
    f_out.push_back(calc_forcing(tn, y));
  }
}

}  // namespace detail

inline MultiscaleClimateReport simulate_multiscale_climate_memory(
    const MultiscaleClimateParams& p = {}) {
  MultiscaleClimateReport rep;
  if (!std::isfinite(p.C_m) || p.C_m <= 0.0 || !std::isfinite(p.C_d) || p.C_d <= 0.0 ||
      !std::isfinite(p.lambda) || p.lambda <= 0.0 || !std::isfinite(p.gamma) || p.gamma <= 0.0 ||
      !std::isfinite(p.efficacy) || p.efficacy <= 0.0 || !std::isfinite(p.tau_ice_yr) ||
      p.tau_ice_yr <= 0.0 || !std::isfinite(p.F_2x) || p.F_2x <= 0.0 ||
      !std::isfinite(p.co2_pi_ppm) || p.co2_pi_ppm <= 0.0 ||
      !std::isfinite(p.gtc_per_ppm) || p.gtc_per_ppm <= 0.0 ||
      !std::isfinite(p.dt_yr) || p.dt_yr <= 0.0 ||
      !std::isfinite(p.emission_duration_yr) || p.emission_duration_yr < 0.0 ||
      !std::isfinite(p.post_cessation_yr) || p.post_cessation_yr < 0.0) {
    rep.ok = false;
    return rep;
  }
  const double lambda_ess = p.lambda - p.alpha_ice * p.beta_ice;
  if (lambda_ess <= 0.0) {
    rep.ok = false;
    return rep;
  }

  // 1. Exact ECS, ESS, Geoffroy eigen-timescales tau_fast, tau_slow, and analytical tau_eff.
  rep.ecs_K = p.F_2x / p.lambda;
  rep.ess_K = p.F_2x / lambda_ess;
  rep.tau_eff_analytic_yr = (p.C_m + p.efficacy * p.C_d) / p.lambda;

  // Eigenvalues of 2x2 Geoffroy matrix:
  //   M = [ [-(lambda + eps*gamma)/C_m,  eps*gamma/C_m],
  //         [gamma/C_d,                 -gamma/C_d    ] ].
  const double b_tr = (p.lambda + p.efficacy * p.gamma) / p.C_m + p.gamma / p.C_d;
  const double c_det = (p.lambda * p.gamma) / (p.C_m * p.C_d);
  const double disc = std::max(0.0, b_tr * b_tr - 4.0 * c_det);
  const double rate_fast = 0.5 * (b_tr + std::sqrt(disc));
  const double rate_slow = 0.5 * (b_tr - std::sqrt(disc));
  rep.tau_fast_yr = (rate_fast > 1e-15) ? (1.0 / rate_fast) : 0.0;
  rep.tau_slow_yr = (rate_slow > 1e-15) ? (1.0 / rate_slow) : 0.0;

  // 2. Exact TCR via 1%/yr compounding CO2 ramp (doubling at t_2x = ln 2 / ln 1.01 ~ 69.6607 yr).
  //    In IPCC convention, TCR is evaluated on the fast-feedback climate system (ice sheets fixed).
  const double t_doubling = std::numbers::ln2 / std::log(1.01);
  {
    std::vector<double> t_tcr, f_tcr;
    std::vector<std::array<double, 7>> y_tcr;
    const double rate_ramp = p.F_2x / t_doubling;  // exact linear forcing ramp for 1%/yr CO2
    detail::integrate_4timescale_rk4(
        p, t_doubling, 0.1, false,
        [](double /*t*/) { return 0.0; },
        [rate_ramp](double t) { return rate_ramp * t; },
        t_tcr, y_tcr, f_tcr);
    rep.tcr_K = y_tcr.back()[0];
    rep.rwf = rep.tcr_K / rep.ecs_K;
  }

  // 3. Numerical step-response integral tau_eff_step = int_0^{T_long} (1 - T_m(t)/ECS) dt
  //    (verifies exact conservation law (C_m + eps * C_d) / lambda!).
  {
    const double T_long = std::max(2500.0, 12.0 * rep.tau_slow_yr);
    std::vector<double> t_step, f_step;
    std::vector<std::array<double, 7>> y_step;
    detail::integrate_4timescale_rk4(
        p, T_long, 0.5, false,
        [](double /*t*/) { return 0.0; },
        [&p](double /*t*/) { return p.F_2x; },
        t_step, y_step, f_step);
    double integral = 0.0;
    for (std::size_t i = 0; i + 1 < t_step.size(); ++i) {
      const double h = t_step[i + 1] - t_step[i];
      const double g0 = 1.0 - y_step[i][0] / rep.ecs_K;
      const double g1 = 1.0 - y_step[i + 1][0] / rep.ecs_K;
      integral += 0.5 * h * (g0 + g1);
    }
    rep.tau_eff_step_integral_yr = integral;
  }

  // 4. Full 4-timescale coupled emissions + zero-emissions cessation simulation.
  const double t_total = p.emission_duration_yr + p.post_cessation_yr;
  std::vector<std::array<double, 7>> y_scen;
  detail::integrate_4timescale_rk4(
      p, t_total, p.dt_yr, true,
      [&p](double t) { return (t < p.emission_duration_yr) ? p.emission_rate_gtc_yr : 0.0; },
      [](double /*t*/) { return 0.0; },
      rep.t_yr, y_scen, rep.forcing_Wm2);

  const std::size_t n_pts = rep.t_yr.size();
  rep.co2_ppm.resize(n_pts);
  rep.T_m_K.resize(n_pts);
  rep.T_d_K.resize(n_pts);
  rep.ice_anomaly.resize(n_pts);
  rep.T_eq_instant_K.resize(n_pts);

  for (std::size_t i = 0; i < n_pts; ++i) {
    rep.T_m_K[i] = y_scen[i][0];
    rep.T_d_K[i] = y_scen[i][1];
    rep.ice_anomaly[i] = y_scen[i][2];
    rep.co2_ppm[i] = p.co2_pi_ppm + y_scen[i][3] + y_scen[i][4] + y_scen[i][5] + y_scen[i][6];
    rep.T_eq_instant_K[i] = rep.forcing_Wm2[i] / p.lambda;
  }

  auto interp_at = [&](const std::vector<double>& arr, double target_t) -> double {
    if (rep.t_yr.empty()) return 0.0;
    if (target_t <= rep.t_yr.front()) return arr.front();
    if (target_t >= rep.t_yr.back()) return arr.back();
    const auto it = std::upper_bound(rep.t_yr.begin(), rep.t_yr.end(), target_t);
    const std::size_t hi = static_cast<std::size_t>(it - rep.t_yr.begin());
    const std::size_t lo = hi - 1;
    const double w = (target_t - rep.t_yr[lo]) / std::max(rep.t_yr[hi] - rep.t_yr[lo], 1e-15);
    return (1.0 - w) * arr[lo] + w * arr[hi];
  };

  rep.cumulative_emissions_gtc = p.emission_rate_gtc_yr * p.emission_duration_yr;
  rep.co2_at_cessation_ppm = interp_at(rep.co2_ppm, p.emission_duration_yr);
  rep.T_at_cessation_K = interp_at(rep.T_m_K, p.emission_duration_yr);
  const double F_at_cess = interp_at(rep.forcing_Wm2, p.emission_duration_yr);
  rep.committed_warming_const_conc_K = (F_at_cess / p.lambda) - rep.T_at_cessation_K;
  rep.zec_50yr_K = interp_at(rep.T_m_K, p.emission_duration_yr + 50.0) - rep.T_at_cessation_K;
  rep.zec_100yr_K = interp_at(rep.T_m_K, p.emission_duration_yr + 100.0) - rep.T_at_cessation_K;
  rep.tcre_K_per_1000gtc = (rep.cumulative_emissions_gtc > 1e-9)
                               ? (1000.0 * rep.T_at_cessation_K / rep.cumulative_emissions_gtc)
                               : 0.0;
  return rep;
}

// ============================================================================
// 2. Delayed Climate Feedback Oscillators via klimax::memory::solve_dde
//    (Suarez-Schopf ENSO Delayed Oscillator & Multi-Lag Ice-Albedo/Permafrost EBM)
// ============================================================================

struct EnsoDelayedOscillatorConfig {
  double a = 1.0;        // Bjerknes positive feedback rate (yr^-1)
  double b = 2.0;        // Delayed Rossby-wave negative feedback rate (yr^-1, b > a)
  double c = 1.0;        // Cubic nonlinear saturation (yr^-1)
  double tau = 0.85;     // Basin transit delay tau (yr)
  double h0 = 0.25;      // Initial thermocline anomaly history
  double t_end = 50.0;   // Horizon (yr)
  double dt = 0.02;      // RK4 DDE step (yr)
};

struct DelayedFeedbackReport {
  bool ok = true;
  bool supercritical_oscillation = false;
  double tau_crit_exact = std::numeric_limits<double>::infinity();
  double hopf_period_exact = std::numeric_limits<double>::infinity();
  double estimated_period = 0.0;
  double asymptotic_amplitude = 0.0;
  double final_state = 0.0;
  double peak_overshoot = 0.0;
  std::vector<double> t;
  std::vector<double> state;
};

// Suarez-Schopf (1988) ENSO Delayed Oscillator via klimax::memory::solve_dde:
//   dh/dt = a h(t) - b h(t - tau) - c h(t)^3.
// Exact delay-Hopf threshold around h = 0 (for b > a > 0):
//   tau_crit = arccos(a / b) / sqrt(b^2 - a^2),
//   T_Hopf   = 2 * pi / sqrt(b^2 - a^2).
inline DelayedFeedbackReport simulate_delayed_climate_feedback(
    const EnsoDelayedOscillatorConfig& cfg) {
  DelayedFeedbackReport rep;
  if (!std::isfinite(cfg.a) || !std::isfinite(cfg.b) || !std::isfinite(cfg.c) ||
      cfg.c < 0.0 || !std::isfinite(cfg.tau) || cfg.tau < 0.0 ||
      !std::isfinite(cfg.h0) || !std::isfinite(cfg.t_end) || cfg.t_end <= 0.0 ||
      !std::isfinite(cfg.dt) || cfg.dt <= 0.0) {
    rep.ok = false;
    return rep;
  }

  if (cfg.b > std::fabs(cfg.a)) {
    const double omega_h = std::sqrt(cfg.b * cfg.b - cfg.a * cfg.a);
    rep.tau_crit_exact = std::acos(cfg.a / cfg.b) / omega_h;
    rep.hopf_period_exact = 2.0 * std::numbers::pi / omega_h;
  }

  klimax::memory::DdeConfig dcfg;
  dcfg.t0 = 0.0;
  dcfg.t1 = cfg.t_end;
  dcfg.dt = cfg.dt;
  dcfg.delays = {cfg.tau};

  auto rhs = [cfg](double /*t*/, const std::vector<double>& x,
                   const std::vector<std::vector<double>>& xd) -> std::vector<double> {
    const double h = x[0];
    const double hd = xd[0][0];
    return {cfg.a * h - cfg.b * hd - cfg.c * h * h * h};
  };

  const auto sol = klimax::memory::solve_dde(dcfg, rhs, std::vector<double>{cfg.h0});
  if (!sol.ok || sol.t.empty()) {
    rep.ok = false;
    return rep;
  }

  rep.t = sol.t;
  rep.state.resize(sol.x.size());
  for (std::size_t i = 0; i < sol.x.size(); ++i) {
    rep.state[i] = sol.x[i][0];
  }
  rep.final_state = rep.state.back();

  // Measure asymptotic amplitude & oscillation period on the final 40% of the trajectory.
  const double t_stat = 0.6 * cfg.t_end;
  double mn = std::numeric_limits<double>::infinity();
  double mx = -std::numeric_limits<double>::infinity();
  std::vector<double> up_crossings;
  for (std::size_t i = 0; i < rep.t.size(); ++i) {
    if (rep.t[i] >= t_stat) {
      mn = std::min(mn, rep.state[i]);
      mx = std::max(mx, rep.state[i]);
      if (i > 0 && rep.state[i - 1] <= 0.0 && rep.state[i] > 0.0) {
        const double frac = -rep.state[i - 1] / std::max(rep.state[i] - rep.state[i - 1], 1e-15);
        up_crossings.push_back(rep.t[i - 1] + frac * (rep.t[i] - rep.t[i - 1]));
      }
    }
  }
  rep.asymptotic_amplitude = (mx > mn) ? (0.5 * (mx - mn)) : 0.0;
  rep.peak_overshoot = std::max(std::fabs(mn), std::fabs(mx));
  rep.supercritical_oscillation =
      (std::isfinite(rep.tau_crit_exact) && cfg.tau > rep.tau_crit_exact &&
       rep.asymptotic_amplitude > 0.05);

  if (up_crossings.size() >= 2) {
    double sum_p = 0.0;
    for (std::size_t k = 1; k < up_crossings.size(); ++k) {
      sum_p += up_crossings[k] - up_crossings[k - 1];
    }
    rep.estimated_period = sum_p / static_cast<double>(up_crossings.size() - 1);
  }
  return rep;
}

// Multi-lag Delayed Ice-Albedo & Permafrost-Methane EBM via klimax::memory::solve_dde:
//   C dT/dt = Q(1 - alpha(T(t - tau_ice))) - (A + B T(t)) + dF_pf(T(t - tau_pf)) + dF_ext.
struct DelayedClimateEbmConfig {
  double Q = 340.0;
  double A = 203.3;
  double B = 2.09;
  double heat_capacity = 10.0;
  double alpha_ice = 0.62;
  double alpha_open = 0.30;
  double T_albedo_center = -5.0;
  double T_albedo_width = 4.0;
  double tau_ice_yr = 8.0;          // Ice-sheet albedo adjustment lag (yr)
  double tau_permafrost_yr = 15.0;  // Permafrost-methane thaw release lag (yr)
  double permafrost_gain = 1.2;     // Max additional permafrost CH4 forcing (W m^-2)
  double permafrost_T0 = 14.0;      // Onset temperature for permafrost thaw (C)
  double df_ext = 3.7;              // Applied external radiative forcing step (W m^-2)
  double T0 = 14.0;                 // Pre-step equilibrium temperature history (C)
  double t_end_yr = 120.0;
  double dt_yr = 0.2;
};

inline DelayedFeedbackReport simulate_delayed_climate_feedback(
    const DelayedClimateEbmConfig& cfg) {
  DelayedFeedbackReport rep;
  if (!std::isfinite(cfg.Q) || cfg.Q <= 0.0 || !std::isfinite(cfg.B) || cfg.B <= 0.0 ||
      !std::isfinite(cfg.heat_capacity) || cfg.heat_capacity <= 0.0 ||
      !std::isfinite(cfg.tau_ice_yr) || cfg.tau_ice_yr < 0.0 ||
      !std::isfinite(cfg.tau_permafrost_yr) || cfg.tau_permafrost_yr < 0.0 ||
      !std::isfinite(cfg.t_end_yr) || cfg.t_end_yr <= 0.0 ||
      !std::isfinite(cfg.dt_yr) || cfg.dt_yr <= 0.0) {
    rep.ok = false;
    return rep;
  }

  klimax::memory::DdeConfig dcfg;
  dcfg.t0 = 0.0;
  dcfg.t1 = cfg.t_end_yr;
  dcfg.dt = cfg.dt_yr;
  dcfg.delays = {cfg.tau_ice_yr, cfg.tau_permafrost_yr};

  auto rhs = [cfg](double /*t*/, const std::vector<double>& x,
                   const std::vector<std::vector<double>>& xd) -> std::vector<double> {
    const double T_now = x[0];
    const double T_ice = xd[0][0];
    const double T_pf  = xd[1][0];
    const double alb = cfg.alpha_ice -
                       0.5 * (cfg.alpha_ice - cfg.alpha_open) *
                           (1.0 + std::tanh((T_ice - cfg.T_albedo_center) / cfg.T_albedo_width));
    const double pf = cfg.permafrost_gain *
                      0.5 * (1.0 + std::tanh((T_pf - cfg.permafrost_T0 - 1.5) / 2.0));
    const double dT = (cfg.Q * (1.0 - alb) - (cfg.A + cfg.B * T_now) + pf + cfg.df_ext) /
                      cfg.heat_capacity;
    return {dT};
  };

  const auto sol = klimax::memory::solve_dde(dcfg, rhs, std::vector<double>{cfg.T0});
  if (!sol.ok || sol.t.empty()) {
    rep.ok = false;
    return rep;
  }

  rep.t = sol.t;
  rep.state.resize(sol.x.size());
  double mx = -std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < sol.x.size(); ++i) {
    rep.state[i] = sol.x[i][0];
    mx = std::max(mx, rep.state[i]);
  }
  rep.final_state = rep.state.back();
  rep.peak_overshoot = mx - cfg.T0;
  return rep;
}

// ============================================================================
// 3. Empirical Mori-Zwanzig Kernel Extraction & Out-of-Equilibrium Criticality
//    Masking Diagnostic
// ============================================================================

struct ClimateMaskingConfig {
  // Bistable smooth ice-albedo EBM parameters:
  double Q = 340.0;
  double A = 203.3;
  double B = 2.09;
  double heat_capacity = 25.0;       // Large ocean thermal inertia C (W yr m^-2 K^-1)
  double alpha_ice = 0.62;
  double alpha_open = 0.30;
  double T_albedo_center = -5.0;
  double T_albedo_width = 4.0;

  // Forcing ramp F(t) = F_start + ramp_rate * t over [0, duration_yr].
  // Use negative ramp_rate (cooling toward warm fold) or positive (warming toward cold fold).
  double F_start_Wm2 = -15.0;
  double ramp_rate_Wm2_yr = -0.35;   // dF/dt (W m^-2 yr^-1)
  double duration_yr = 50.0;
  double dt_yr = 0.1;

  // Reversal scenario for safe reversal window (Ritchie et al. 2021 safe overshoot):
  double reversal_rate_Wm2_yr = 0.50; // Magnitude |dF/dt| during emergency reversal back to F_safe
  double F_safe_Wm2 = 0.0;            // Safe target forcing on original branch

  // Stochastic two-layer climate series for Mori-Zwanzig kernel extraction (used when
  // external temperature series is omitted):
  bool run_mori_zwanzig = true;
  double mz_dt = 0.05;
  int mz_n_samples = 16000;
  int mz_max_lag = 60;
  std::uint64_t mz_seed = 20261204ULL;
};

struct ClimateMaskingReport {
  bool ok = true;
  // Exact equilibrium fold geometry:
  double F_fold_Wm2 = 0.0;
  double T_fold_C = 0.0;
  bool cooling_toward_warm_fold = true;

  // Out-of-equilibrium trajectory & lag diagnostics:
  std::vector<double> t_yr;
  std::vector<double> F_series;
  std::vector<double> T_series;
  std::vector<double> T_eq_series;
  std::vector<double> lag_series;          // T_eq(F(t)) - T(t)
  std::vector<double> masking_series;      // EWS masking index M_EWS(t) in [0, 1]

  double final_F_Wm2 = 0.0;
  double final_T_C = 0.0;
  double final_T_eq_C = 0.0;
  double thermal_inertia_lag_K = 0.0;      // T_eq(F_end) - T_end
  double max_abs_thermal_lag_K = 0.0;

  bool crossed_equilibrium_fold = false;
  bool committed_tipping_flag = false;     // true if freezing F at F_end tips to other branch
  double overshoot_past_fold_Wm2 = 0.0;    // >= 0 forcing overshoot beyond F_fold
  double overshoot_debt_K = 0.0;           // |T_eq_attractor(F_end) - T_end| committed shift
  double ews_masking_index = 0.0;          // terminal EWS masking index in [0, 1]
  double peak_ews_masking_index = 0.0;     // max EWS masking index along ramp
  double safe_reversal_window_yr = 0.0;    // remaining years before reversal fails to rescue branch

  // Mori-Zwanzig memory kernel extraction (both exact two-layer projection & empirical GLE):
  klimax::memory::LinearMoriZwanzigReport linear_mz;
  klimax::memory::EmpiricalGleReport empirical_mz;
};

inline ClimateMaskingReport analyze_climate_masking_and_dde(
    const ClimateMaskingConfig& cfg = {},
    const std::vector<double>& observed_T_series = {},
    const std::vector<double>& observed_F_series = {}) {
  ClimateMaskingReport rep;
  if (!std::isfinite(cfg.Q) || cfg.Q <= 0.0 || !std::isfinite(cfg.B) || cfg.B <= 0.0 ||
      !std::isfinite(cfg.heat_capacity) || cfg.heat_capacity <= 0.0 ||
      !std::isfinite(cfg.T_albedo_width) || cfg.T_albedo_width <= 0.0 ||
      !std::isfinite(cfg.duration_yr) || cfg.duration_yr <= 0.0 ||
      !std::isfinite(cfg.dt_yr) || cfg.dt_yr <= 0.0 ||
      !std::isfinite(cfg.ramp_rate_Wm2_yr) || !std::isfinite(cfg.reversal_rate_Wm2_yr) ||
      cfg.reversal_rate_Wm2_yr <= 0.0) {
    rep.ok = false;
    return rep;
  }

  auto albedo = [&](double T) noexcept {
    return cfg.alpha_ice -
           0.5 * (cfg.alpha_ice - cfg.alpha_open) *
               (1.0 + std::tanh((T - cfg.T_albedo_center) / cfg.T_albedo_width));
  };
  auto albedo_slope = [&](double T) noexcept {
    const double u = (T - cfg.T_albedo_center) / cfg.T_albedo_width;
    const double s = 1.0 / std::cosh(std::clamp(u, -40.0, 40.0));
    return -0.5 * (cfg.alpha_ice - cfg.alpha_open) * s * s / cfg.T_albedo_width;
  };
  auto drift = [&](double T, double F) noexcept {
    return (cfg.Q * (1.0 - albedo(T)) - (cfg.A + cfg.B * T) + F) / cfg.heat_capacity;
  };
  auto restoring_rate = [&](double T) noexcept {
    return (cfg.B + cfg.Q * albedo_slope(T)) / cfg.heat_capacity;
  };
  auto F_eq_of_T = [&](double T) noexcept {
    return (cfg.A + cfg.B * T) - cfg.Q * (1.0 - albedo(T));
  };

  // 1. Locate exact warm-branch and cold-branch saddle-node folds of F_eq(T).
  const auto [T_warm_fold, F_warm_fold] = detail::golden_extremum(
      F_eq_of_T, cfg.T_albedo_center, cfg.T_albedo_center + 6.0 * cfg.T_albedo_width, false, 100);
  const auto [T_cold_fold, F_cold_fold] = detail::golden_extremum(
      F_eq_of_T, cfg.T_albedo_center - 6.0 * cfg.T_albedo_width, cfg.T_albedo_center, true, 100);

  const bool cooling_ramp = (cfg.ramp_rate_Wm2_yr <= 0.0);
  rep.cooling_toward_warm_fold = cooling_ramp;
  rep.F_fold_Wm2 = cooling_ramp ? F_warm_fold : F_cold_fold;
  rep.T_fold_C = cooling_ramp ? T_warm_fold : T_cold_fold;

  // Helper: find equilibrium on original branch (warm if cooling_ramp, cold if warming_ramp)
  // or the unique post-tipping branch equilibrium once F has passed F_fold.
  auto branch_eq_T = [&](double F, bool& exists_original) -> double {
    if (cooling_ramp) {
      if (F >= F_warm_fold) {
        exists_original = true;
        if (const auto r = detail::bisect_root([&](double T) { return drift(T, F); },
                                               T_warm_fold, 120.0)) {
          return *r;
        }
      }
      exists_original = false;
      if (const auto r = detail::bisect_root([&](double T) { return drift(T, F); },
                                             -140.0, T_cold_fold)) {
        return *r;
      }
      return -40.0;
    } else {
      if (F <= F_cold_fold) {
        exists_original = true;
        if (const auto r = detail::bisect_root([&](double T) { return drift(T, F); },
                                               -140.0, T_cold_fold)) {
          return *r;
        }
      }
      exists_original = false;
      if (const auto r = detail::bisect_root([&](double T) { return drift(T, F); },
                                             T_warm_fold, 140.0)) {
        return *r;
      }
      return 30.0;
    }
  };

  // Start at the exact equilibrium on the original branch at F_start.
  bool dummy_ex = false;
  double T = branch_eq_T(cfg.F_start_Wm2, dummy_ex);
  const double lambda_0 = std::max(restoring_rate(T), 1e-6);

  // 2. Integrate forward under forcing ramp F(t) = F_start + ramp_rate * t via RK4.
  const int n_steps = std::max(1, static_cast<int>(std::ceil(cfg.duration_yr / cfg.dt_yr - 1e-12)));
  const double h = cfg.duration_yr / static_cast<double>(n_steps);

  rep.t_yr.reserve(static_cast<std::size_t>(n_steps) + 1);
  rep.F_series.reserve(static_cast<std::size_t>(n_steps) + 1);
  rep.T_series.reserve(static_cast<std::size_t>(n_steps) + 1);
  rep.T_eq_series.reserve(static_cast<std::size_t>(n_steps) + 1);
  rep.lag_series.reserve(static_cast<std::size_t>(n_steps) + 1);
  rep.masking_series.reserve(static_cast<std::size_t>(n_steps) + 1);

  auto record_point = [&](double t_now, double F_now, double T_now) {
    bool on_orig = false;
    const double T_eq = branch_eq_T(F_now, on_orig);
    const double lag = T_eq - T_now;
    const double lam_now = std::max(0.0, restoring_rate(T_now));
    const double lam_eq = on_orig ? std::max(0.0, restoring_rate(T_eq)) : 0.0;
    const double mask = std::clamp((lam_now - lam_eq) / lambda_0, 0.0, 1.0);

    rep.t_yr.push_back(t_now);
    rep.F_series.push_back(F_now);
    rep.T_series.push_back(T_now);
    rep.T_eq_series.push_back(T_eq);
    rep.lag_series.push_back(lag);
    rep.masking_series.push_back(mask);
    rep.max_abs_thermal_lag_K = std::max(rep.max_abs_thermal_lag_K, std::fabs(lag));
    rep.peak_ews_masking_index = std::max(rep.peak_ews_masking_index, mask);
  };

  record_point(0.0, cfg.F_start_Wm2, T);

  for (int step = 0; step < n_steps; ++step) {
    const double t0 = static_cast<double>(step) * h;
    const double tm = t0 + 0.5 * h;
    const double t1 = (step + 1 == n_steps) ? cfg.duration_yr : (t0 + h);
    const double F0 = cfg.F_start_Wm2 + cfg.ramp_rate_Wm2_yr * t0;
    const double Fm = cfg.F_start_Wm2 + cfg.ramp_rate_Wm2_yr * tm;
    const double F1 = cfg.F_start_Wm2 + cfg.ramp_rate_Wm2_yr * t1;

    const double k1 = drift(T, F0);
    const double k2 = drift(T + 0.5 * h * k1, Fm);
    const double k3 = drift(T + 0.5 * h * k2, Fm);
    const double k4 = drift(T + h * k3, F1);
    T += (h / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    record_point(t1, F1, T);
  }

  rep.final_F_Wm2 = rep.F_series.back();
  rep.final_T_C = rep.T_series.back();
  rep.final_T_eq_C = rep.T_eq_series.back();
  rep.thermal_inertia_lag_K = rep.lag_series.back();
  rep.ews_masking_index = rep.masking_series.back();

  rep.crossed_equilibrium_fold = cooling_ramp
                                     ? (rep.final_F_Wm2 < rep.F_fold_Wm2)
                                     : (rep.final_F_Wm2 > rep.F_fold_Wm2);
  rep.overshoot_past_fold_Wm2 = rep.crossed_equilibrium_fold
                                    ? std::fabs(rep.final_F_Wm2 - rep.F_fold_Wm2)
                                    : 0.0;

  // 3. Committed tipping check: hold F frozen at final_F for long relaxation horizon and see
  //    whether T settles onto the opposite climate branch.
  auto settles_on_original_branch = [&](double T_init, double F_init, double wait_extra_yr,
                                        bool do_reversal) -> bool {
    double Ts = T_init;
    double Fs = F_init;
    const double dt_chk = 0.1;

    // Phase A: continue current ramp for wait_extra_yr years.
    if (wait_extra_yr > 0.0) {
      const int nw = std::max(1, static_cast<int>(std::ceil(wait_extra_yr / dt_chk)));
      const double hw = wait_extra_yr / static_cast<double>(nw);
      for (int s = 0; s < nw; ++s) {
        const double f0 = Fs;
        const double fm = Fs + 0.5 * cfg.ramp_rate_Wm2_yr * hw;
        const double f1 = Fs + cfg.ramp_rate_Wm2_yr * hw;
        const double k1 = drift(Ts, f0);
        const double k2 = drift(Ts + 0.5 * hw * k1, fm);
        const double k3 = drift(Ts + 0.5 * hw * k2, fm);
        const double k4 = drift(Ts + hw * k3, f1);
        Ts += (hw / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
        Fs = f1;
      }
    }

    // Phase B: either freeze F (for committed tipping) or reverse F back to F_safe.
    const double rev_dir = cooling_ramp ? +cfg.reversal_rate_Wm2_yr : -cfg.reversal_rate_Wm2_yr;
    const double target_F = do_reversal ? cfg.F_safe_Wm2 : Fs;
    const double relax_horizon = std::max(180.0, 18.0 * cfg.heat_capacity / cfg.B);
    const int nr = static_cast<int>(std::ceil(relax_horizon / dt_chk));
    for (int s = 0; s < nr; ++s) {
      auto next_F = [&](double f_cur, double dh) noexcept {
        if (!do_reversal) return f_cur;
        const double f_cand = f_cur + rev_dir * dh;
        if (rev_dir > 0.0) return std::min(f_cand, target_F);
        return std::max(f_cand, target_F);
      };
      const double f0 = Fs;
      const double fm = next_F(Fs, 0.5 * dt_chk);
      const double f1 = next_F(Fs, dt_chk);
      const double k1 = drift(Ts, f0);
      const double k2 = drift(Ts + 0.5 * dt_chk * k1, fm);
      const double k3 = drift(Ts + 0.5 * dt_chk * k2, fm);
      const double k4 = drift(Ts + dt_chk * k3, f1);
      Ts += (dt_chk / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
      Fs = f1;
    }
    return cooling_ramp ? (Ts > cfg.T_albedo_center) : (Ts < cfg.T_albedo_center);
  };

  rep.committed_tipping_flag = !settles_on_original_branch(rep.final_T_C, rep.final_F_Wm2, 0.0, false);

  // Overshoot debt: distance from current T to the equilibrium of the terminal frozen-F attractor.
  {
    double Ts = rep.final_T_C;
    const double dt_c = 0.2;
    const int nr = static_cast<int>(std::ceil(std::max(150.0, 15.0 * cfg.heat_capacity / cfg.B) / dt_c));
    for (int s = 0; s < nr; ++s) {
      const double k1 = drift(Ts, rep.final_F_Wm2);
      const double k2 = drift(Ts + 0.5 * dt_c * k1, rep.final_F_Wm2);
      const double k3 = drift(Ts + 0.5 * dt_c * k2, rep.final_F_Wm2);
      const double k4 = drift(Ts + dt_c * k3, rep.final_F_Wm2);
      Ts += (dt_c / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    }
    rep.overshoot_debt_K = std::fabs(Ts - rep.final_T_C);
  }

  // 4. Remaining safe reversal window (in years): max extra ramp duration dt_wait >= 0
  //    before reversing at reversal_rate back to F_safe fails to rescue the original branch.
  if (!settles_on_original_branch(rep.final_T_C, rep.final_F_Wm2, 0.0, true)) {
    rep.safe_reversal_window_yr = 0.0;
  } else if (std::fabs(cfg.ramp_rate_Wm2_yr) < 1e-12) {
    rep.safe_reversal_window_yr = std::numeric_limits<double>::infinity();
  } else {
    double lo = 0.0;
    double hi = 5.0;
    while (hi < 400.0 && settles_on_original_branch(rep.final_T_C, rep.final_F_Wm2, hi, true)) {
      lo = hi;
      hi *= 2.0;
    }
    if (settles_on_original_branch(rep.final_T_C, rep.final_F_Wm2, hi, true)) {
      rep.safe_reversal_window_yr = hi;
    } else {
      for (int it = 0; it < 28; ++it) {
        const double mid = 0.5 * (lo + hi);
        if (settles_on_original_branch(rep.final_T_C, rep.final_F_Wm2, mid, true)) lo = mid;
        else hi = mid;
      }
      rep.safe_reversal_window_yr = 0.5 * (lo + hi);
    }
  }

  // 5. Mori-Zwanzig memory kernel extraction via klimax::memory::extract_mori_zwanzig_kernel.
  if (cfg.run_mori_zwanzig) {
    // 5A. Exact linear MZ projection of a two-layer ocean climate system (slow T_m, fast/deep T_d):
    //     dT_m/dt = -(lambda + eps*gamma)/C_m T_m + (eps*gamma/C_m) T_d
    //     dT_d/dt = (gamma/C_d) T_m - (gamma/C_d) T_d
    const double Cm = 7.3, Cd = 106.0, lam = 1.13, gam = 0.73, eps = 1.28;
    klimax::memory::LinearMoriZwanzigConfig lcfg;
    lcfg.A = {{-(lam + eps * gam) / Cm}};
    lcfg.B = {{(eps * gam) / Cm}};
    lcfg.C = {{gam / Cd}};
    lcfg.D = {{-gam / Cd}};
    lcfg.tau_grid.resize(21);
    for (std::size_t i = 0; i < 21; ++i) lcfg.tau_grid[i] = static_cast<double>(i) * 20.0;
    rep.linear_mz = klimax::memory::extract_mori_zwanzig_kernel(lcfg);

    // 5B. Empirical Volterra GLE deconvolution on observed_T_series (if provided) or
    //     on a synthetic stochastic coupled ocean-weather climate trajectory.
    if (observed_T_series.size() >= 32) {
      klimax::memory::EmpiricalGleConfig ecfg;
      ecfg.dt = cfg.mz_dt;
      ecfg.max_lag = cfg.mz_max_lag;
      rep.empirical_mz = klimax::memory::extract_mori_zwanzig_kernel(
          observed_T_series, ecfg, observed_F_series);
    } else {
      // Synthetic 2-layer stochastic climate memory trajectory:
      //   dT_m/dt = -a_m T_m + b_m y_w       (mixed layer driven by colored ocean-atmosphere mode y_w)
      //   dy_w/dt = -c_m T_m - gamma_w y_w + sigma_w xi(t)
      // Exact GLE memory kernel K(tau) = (a_m*gamma_w + b_m*c_m) * exp(-(gamma_w + a_m)*tau)!
      klimax::memory::Xoshiro256StarStar rng(cfg.mz_seed);
      const double dt_s = 0.25 * cfg.mz_dt;
      const double sqrt_dts = std::sqrt(dt_s);
      double Tm = 0.0, yw = 0.0;
      const double am = 0.4, bm = 1.0, cm = 0.8, gw = 1.2, sw = 1.0;

      auto step_sde = [&]() {
        const double dw = rng.next_normal() * sqrt_dts;
        const double Tm_m = Tm + 0.5 * dt_s * (-am * Tm + bm * yw);
        const double yw_m = yw + 0.5 * dt_s * (-cm * Tm - gw * yw) + 0.5 * sw * dw;
        Tm += dt_s * (-am * Tm_m + bm * yw_m);
        yw += dt_s * (-cm * Tm_m - gw * yw_m) + sw * dw;
      };
      for (int i = 0; i < 2000; ++i) step_sde();
      const int ns = std::max(500, cfg.mz_n_samples);
      std::vector<double> synth_T(static_cast<std::size_t>(ns), 0.0);
      for (int n = 0; n < ns; ++n) {
        synth_T[static_cast<std::size_t>(n)] = Tm;
        for (int sub = 0; sub < 4; ++sub) step_sde();
      }
      klimax::memory::EmpiricalGleConfig ecfg;
      ecfg.dt = cfg.mz_dt;
      ecfg.max_lag = cfg.mz_max_lag;
      ecfg.tikhonov_lambda = 1e-3;
      ecfg.smoothness_lambda = 3e-3;
      rep.empirical_mz = klimax::memory::extract_mori_zwanzig_kernel(synth_T, ecfg);
    }
  }

  return rep;
}

}  // namespace climate::memory_lag
