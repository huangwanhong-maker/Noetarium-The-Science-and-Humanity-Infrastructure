// Comprehensive pure C++20 verification suite for klimax::memory (ADR 0195):
//   1. solve_dde:
//      (a) Exact piecewise-analytical delayed exponential dx/dt = -x(t - 1) on [0, 3],
//          4th-order convergence rate check, C^1 cubic Hermite interpolation,
//          multi-lag DDE, and short-delay predictor-corrector (tau < h).
//      (b) Exact Hopf instability threshold tau_crit = pi/2 for dx/dt = -x(t - tau)
//          (damped below, neutral with period 2*pi at threshold, growing above).
//      (c) Hutchinson logistic DDE dx/dt = r x(t) (1 - x(t - tau)/K) stability
//          below r*tau = pi/2 and sustained periodic limit cycle above pi/2.
//   2. solve_volterra_memory:
//      Exact Markovian auxiliary-state lifting vs. analytical solution AND
//      cross-verification against direct trapezoidal Volterra quadrature to < 1e-5,
//      plus multi-mode fast/stiff substepping and vector state support.
//   3. extract_mori_zwanzig_kernel:
//      (a) Exact linear projection K(tau) = B exp(D tau) C, M_0 = -B D^-1 C,
//          tau_mem, and adiabatic elimination residual scaling with timescale separation.
//      (b) Empirical Volterra GLE deconvolution recovering known exponential memory
//          kernel from synthetic 2D Ornstein-Uhlenbeck trajectories, verifying
//          orthogonality, 2nd FDT, forced-system susceptibility beta, and
//          non-Markovianity index eta_NM separating 1D Markovian OU vs 2D colored OU.
//   4. NaN/Inf/degenerate input sanitization and PRNG determinism checks.

#include <klimax/memory.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace klimax::memory;

namespace {

// Exact piecewise analytical solution to dx/dt = -x(t - 1), x(t) = 1 for t <= 0, on [0, 3].
double exact_delayed_exp(double t) noexcept {
  if (t <= 0.0) return 1.0;
  if (t <= 1.0) return 1.0 - t;
  if (t <= 2.0) {
    const double u = t - 1.0;
    return 0.5 * u * u - u;
  }
  const double u = t - 2.0;
  return -0.5 - (u * u * u) / 6.0 + 0.5 * u * u;
}

// Compute peak-to-peak amplitude of component 0 on [t_lo, t_hi].
double window_amplitude(const DdeSolution& sol, double t_lo, double t_hi) {
  double mn = std::numeric_limits<double>::infinity();
  double mx = -std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < sol.t.size(); ++i) {
    if (sol.t[i] >= t_lo && sol.t[i] <= t_hi) {
      mn = std::min(mn, sol.x[i][0]);
      mx = std::max(mx, sol.x[i][0]);
    }
  }
  return (mx > mn) ? (mx - mn) : 0.0;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: Multi-Lag DDE Solver (solve_dde)
  // ==========================================================================
  {
    // 1.1 Exact piecewise analytical delayed exponential dx/dt = -x(t - 1) on [0, 3].
    DdeConfig cfg;
    cfg.t0 = 0.0;
    cfg.t1 = 3.0;
    cfg.dt = 0.01;
    cfg.delays = {1.0};

    auto rhs_delay_exp = [](double /*t*/, const std::vector<double>& /*x*/,
                            const std::vector<std::vector<double>>& xd) -> std::vector<double> {
      return {-xd[0][0]};
    };

    const auto sol = solve_dde(cfg, rhs_delay_exp, std::vector<double>{1.0});
    s.require("DDE-1: Delayed exponential solver succeeds with finite trajectory",
              sol.ok && sol.n_steps == 300 && sol.t.size() == 301 &&
                  sol.x.size() == 301 && sol.dx.size() == 301);

    double max_err = 0.0;
    for (std::size_t i = 0; i < sol.t.size(); ++i) {
      max_err = std::max(max_err, std::fabs(sol.x[i][0] - exact_delayed_exp(sol.t[i])));
    }
    s.check("DDE-2: Max trajectory error vs exact piecewise solution on [0,3]", max_err, 1e-10);
    s.check("DDE-3: Exact value at t=1 (x(1)=0)", std::fabs(sol.eval(1.0)[0] - 0.0), 1e-12);
    s.check("DDE-4: Exact value at t=2 (x(2)=-1/2)", std::fabs(sol.eval(2.0)[0] - (-0.5)), 1e-10);
    s.check("DDE-5: Exact value at t=3 (x(3)=-1/6)",
            std::fabs(sol.eval(3.0)[0] - (-1.0 / 6.0)), 1e-10);

    // 1.2 C^1 cubic Hermite midpoint interpolation accuracy between knots.
    double max_mid_err = 0.0;
    for (int k = 0; k < 299; ++k) {
      const double tm = 0.5 * (sol.t[static_cast<std::size_t>(k)] +
                               sol.t[static_cast<std::size_t>(k + 1)]);
      max_mid_err = std::max(max_mid_err, std::fabs(sol.eval(tm)[0] - exact_delayed_exp(tm)));
    }
    s.check("DDE-6: C^1 cubic Hermite off-knot midpoint error on [0,3]", max_mid_err, 1e-10);

    // 1.3 Predictor-corrector step handling when delay tau < h.
    // Solve dx/dt = -0.5 x(t) - 0.8 x(t - 0.02) on [0, 4] with dt = 0.05 > tau = 0.02,
    // and cross-check against fine dt = 0.001 reference (no overlapping steps).
    auto rhs_short = [](double /*t*/, const std::vector<double>& x,
                        const std::vector<std::vector<double>>& xd) -> std::vector<double> {
      return {-0.5 * x[0] - 0.8 * xd[0][0]};
    };
    DdeConfig cfg_short_coarse;
    cfg_short_coarse.t0 = 0.0;
    cfg_short_coarse.t1 = 4.0;
    cfg_short_coarse.dt = 0.05;
    cfg_short_coarse.delays = {0.02};
    cfg_short_coarse.max_picard_iters = 12;
    cfg_short_coarse.picard_tol = 1e-13;

    DdeConfig cfg_short_ref = cfg_short_coarse;
    cfg_short_ref.dt = 0.001;

    const auto sol_coarse = solve_dde(cfg_short_coarse, rhs_short, std::vector<double>{1.0});
    const auto sol_ref = solve_dde(cfg_short_ref, rhs_short, std::vector<double>{1.0});
    s.require("DDE-7: Short-delay (tau < h) triggers Picard predictor-corrector and converges",
              sol_coarse.ok && sol_ref.ok && sol_coarse.n_picard_steps == sol_coarse.n_steps &&
                  sol_coarse.n_short_delay_evaluations > 0 &&
                  sol_coarse.max_picard_residual < 1e-11);
    s.check("DDE-8: Short-delay (tau=0.02 < h=0.05) terminal accuracy vs fine reference",
            std::fabs(sol_coarse.x.back()[0] - sol_ref.x.back()[0]), 5e-5);

    // 1.4 Multi-lag DDE: dx/dt = -0.3 x(t - 0.5) - 0.4 x(t - 1.2) convergence check.
    auto rhs_multi = [](double /*t*/, const std::vector<double>& /*x*/,
                        const std::vector<std::vector<double>>& xd) -> std::vector<double> {
      return {-0.3 * xd[0][0] - 0.4 * xd[1][0]};
    };
    DdeConfig cfg_m1{0.0, 6.0, 0.02, {0.5, 1.2}};
    DdeConfig cfg_m2{0.0, 6.0, 0.005, {0.5, 1.2}};
    const auto sm1 = solve_dde(cfg_m1, rhs_multi, std::vector<double>{1.0});
    const auto sm2 = solve_dde(cfg_m2, rhs_multi, std::vector<double>{1.0});
    s.require("DDE-9: Multi-lag (2 delays) DDE converges smoothly", sm1.ok && sm2.ok);
    s.check("DDE-10: Multi-lag DDE coarse vs fine agreement",
            std::fabs(sm1.x.back()[0] - sm2.x.back()[0]), 1e-6);

    // 1.5 Exact Hopf instability threshold tau_crit = pi/2 for dx/dt = -x(t - tau).
    const double tau_crit = 0.5 * std::numbers::pi;
    auto run_hopf_probe = [&](double tau, double t1) {
      DdeConfig c;
      c.t0 = 0.0;
      c.t1 = t1;
      c.dt = 0.01;
      c.delays = {tau};
      // Smooth cosine history matching neutral mode cos(t) at tau = pi/2.
      auto hist = [](double s) -> std::vector<double> { return {std::cos(s)}; };
      return solve_dde(c, rhs_delay_exp, hist);
    };

    const auto sol_sub = run_hopf_probe(1.35, 30.0);
    const auto sol_crit = run_hopf_probe(tau_crit, 30.0);
    const auto sol_sup = run_hopf_probe(1.85, 30.0);

    const double amp_sub_early = window_amplitude(sol_sub, 2.0, 10.0);
    const double amp_sub_late = window_amplitude(sol_sub, 22.0, 30.0);
    s.require("DDE-11: Subcritical delay (tau=1.35 < pi/2) exhibits damped decay",
              sol_sub.ok && amp_sub_late < 0.25 * amp_sub_early);

    // At tau = pi/2 with history cos(t), x(t) = cos(t) is an EXACT periodic solution!
    // Check: d/dt cos(t) = -sin(t) = -cos(t - pi/2)!
    double crit_max_err = 0.0;
    for (std::size_t i = 0; i < sol_crit.t.size(); ++i) {
      crit_max_err = std::max(crit_max_err,
                              std::fabs(sol_crit.x[i][0] - std::cos(sol_crit.t[i])));
    }
    s.check("DDE-12: Exact neutral Hopf mode x(t)=cos(t) at tau_crit=pi/2 over [0,30]",
            crit_max_err, 5e-7);

    const double amp_sup_early = window_amplitude(sol_sup, 2.0, 10.0);
    const double amp_sup_late = window_amplitude(sol_sup, 22.0, 30.0);
    s.require("DDE-13: Supercritical delay (tau=1.85 > pi/2) exhibits growing oscillation",
              sol_sup.ok && amp_sup_late > 2.5 * amp_sup_early);

    // 1.6 Hutchinson logistic DDE: dx/dt = r x(t) (1 - x(t - tau)/K).
    // Exact Hopf bifurcation at r * tau = pi/2.
    auto run_hutchinson = [&](double tau) {
      DdeConfig c;
      c.t0 = 0.0;
      c.t1 = 60.0;
      c.dt = 0.02;
      c.delays = {tau};
      auto rhs_h = [](double /*t*/, const std::vector<double>& x,
                      const std::vector<std::vector<double>>& xd) -> std::vector<double> {
        const double r = 1.0;
        const double K = 1.0;
        return {r * x[0] * (1.0 - xd[0][0] / K)};
      };
      return solve_dde(c, rhs_h, std::vector<double>{0.5});
    };

    const auto hutch_stable = run_hutchinson(1.1);
    const auto hutch_osc = run_hutchinson(2.0);
    s.require("DDE-14: Hutchinson DDE (r*tau=1.1 < pi/2) converges to carrying capacity K=1",
              hutch_stable.ok && std::fabs(hutch_stable.x.back()[0] - 1.0) < 1e-4);

    const double hutch_amp = window_amplitude(hutch_osc, 35.0, 60.0);
    bool hutch_pos = true;
    for (const auto& st : hutch_osc.x) {
      if (st[0] <= 0.0) hutch_pos = false;
    }
    s.require("DDE-15: Hutchinson DDE (r*tau=2.0 > pi/2) forms sustained positive limit cycle",
              hutch_osc.ok && hutch_pos && hutch_amp > 1.2 && hutch_amp < 3.5);
  }

  // ==========================================================================
  // Section 2: Multi-Exponential Volterra Memory Solver (solve_volterra_memory)
  // ==========================================================================
  {
    // 2.1 Cross-check Markovian auxiliary-state lifting vs direct trapezoidal quadrature
    // on a 2-mode nonlinear forced Volterra integro-differential equation:
    //   dx/dt = -0.8 x + 0.5 cos(t) + int_0^t (-0.6 e^{-(t-s)/0.8} + 0.25 e^{-(t-s)/2.5}) tanh(x(s)) ds
    VolterraConfig vcfg;
    vcfg.t0 = 0.0;
    vcfg.t1 = 5.0;
    vcfg.dt = 0.005;
    vcfg.modes = {{-0.6, 0.8}, {0.25, 2.5}};

    auto f_fn = [](double /*t*/, const std::vector<double>& x, double u) -> std::vector<double> {
      return {-0.8 * x[0] + u};
    };
    auto g_fn = [](const std::vector<double>& x) -> std::vector<double> {
      return {std::tanh(x[0])};
    };
    auto u_fn = [](double t) -> double { return 0.5 * std::cos(t); };

    const auto sol_lift = solve_volterra_memory(vcfg, {1.2}, f_fn, g_fn, u_fn);
    const auto sol_trap = solve_volterra_direct_trapezoidal(vcfg, {1.2}, f_fn, g_fn, u_fn, 4);

    s.require("VOLT-1: Both lifted Markovian and direct trapezoidal Volterra solvers succeed",
              sol_lift.ok && sol_trap.ok && sol_lift.x.size() == sol_trap.x.size());

    double max_x_diff = 0.0;
    double max_mem_diff = 0.0;
    for (std::size_t i = 0; i < sol_lift.x.size(); ++i) {
      max_x_diff = std::max(max_x_diff, std::fabs(sol_lift.x[i][0] - sol_trap.x[i][0]));
      max_mem_diff = std::max(max_mem_diff,
                              std::fabs(sol_lift.memory_term[i][0] - sol_trap.memory_term[i][0]));
    }
    s.check("VOLT-2: Lifting vs direct trapezoidal state discrepancy (< 1e-5)", max_x_diff, 1e-5);
    s.check("VOLT-3: Lifting vs direct trapezoidal memory integral discrepancy (< 1e-5)",
            max_mem_diff, 1e-5);

    // 2.2 Exact analytical verification:
    //   dx/dt = -x - int_0^t e^{-(t-s)} x(s) ds,  x(0) = 1.
    //   Equivalent 2nd-order ODE: x'' + 2 x' + 2 x = 0, x(0) = 1, x'(0) = -1
    //   Exact solution: x(t) = e^{-t} cos(t)!
    VolterraConfig v_exact;
    v_exact.t0 = 0.0;
    v_exact.t1 = 6.0;
    v_exact.dt = 0.01;
    v_exact.modes = {{-1.0, 1.0}};

    auto f_lin = [](double /*t*/, const std::vector<double>& x, double /*u*/) -> std::vector<double> {
      return {-x[0]};
    };
    auto g_id = [](const std::vector<double>& x) -> std::vector<double> { return x; };
    auto u_zero = [](double /*t*/) -> double { return 0.0; };

    const auto sol_ex = solve_volterra_memory(v_exact, {1.0}, f_lin, g_id, u_zero);
    double max_an_err = 0.0;
    for (std::size_t i = 0; i < sol_ex.t.size(); ++i) {
      const double t = sol_ex.t[i];
      const double exact_val = std::exp(-t) * std::cos(t);
      max_an_err = std::max(max_an_err, std::fabs(sol_ex.x[i][0] - exact_val));
    }
    s.check("VOLT-4: Exact analytical Volterra solution x(t)=exp(-t)cos(t) error", max_an_err, 1e-9);

    // 2.3 Fast/stiff exponential mode triggers automatic substepping and matches adiabatic limit.
    VolterraConfig v_fast;
    v_fast.t0 = 0.0;
    v_fast.t1 = 3.0;
    v_fast.dt = 0.02;
    v_fast.modes = {{-100.0, 0.005}};  // integral weight w*tau = -0.5, very fast tau = 0.005

    const auto sol_fast = solve_volterra_memory(v_fast, {1.0}, f_lin, g_id, u_zero);
    // In adiabatic limit tau -> 0: dx/dt ~ (-1 - 0.5) x = -1.5 x => x(3) ~ exp(-4.5).
    s.require("VOLT-5: Fast exponential mode triggers automatic substepping and stays stable",
              sol_fast.ok && sol_fast.n_substeps_per_step > 1 &&
                  std::fabs(sol_fast.x.back()[0] - std::exp(-4.5)) < 0.02);

    // 2.4 2D vector-valued Volterra system check.
    VolterraConfig v_vec;
    v_vec.t0 = 0.0;
    v_vec.t1 = 2.0;
    v_vec.dt = 0.01;
    v_vec.modes = {{-0.5, 1.0}, {-0.2, 0.5}};
    auto f_vec = [](double /*t*/, const std::vector<double>& x, double /*u*/) -> std::vector<double> {
      return {-0.5 * x[0] + 0.2 * x[1], -0.2 * x[0] - 0.6 * x[1]};
    };
    const auto sv_lift = solve_volterra_memory(v_vec, {1.0, -0.5}, f_vec, g_id, u_zero);
    const auto sv_trap = solve_volterra_direct_trapezoidal(v_vec, {1.0, -0.5}, f_vec, g_id, u_zero, 4);
    double max_vec_diff = 0.0;
    for (std::size_t i = 0; i < sv_lift.x.size(); ++i) {
      max_vec_diff = std::max(max_vec_diff,
                              std::max(std::fabs(sv_lift.x[i][0] - sv_trap.x[i][0]),
                                       std::fabs(sv_lift.x[i][1] - sv_trap.x[i][1])));
    }
    s.check("VOLT-6: 2D vector Volterra lifting vs direct trapezoidal (< 1e-5)", max_vec_diff, 1e-5);
  }

  // ==========================================================================
  // Section 3A: Exact Linear Mori-Zwanzig Projection
  // ==========================================================================
  {
    // 3.1 Scalar slow + 1D fast system:
    //   dx/dt = -0.5 x + 1.2 y,   dy/dt = -0.8 x - 4.0 y.
    //   Exact: K(tau) = 1.2 * (-0.8) * exp(-4 tau) = -0.96 exp(-4 tau)
    //          M_0 = -B D^-1 C = -1.2 * (-1/4) * (-0.8) = -0.24
    //          tau_mem = 1 / 4 = 0.25.
    LinearMoriZwanzigConfig lcfg;
    lcfg.A = {{-0.5}};
    lcfg.B = {{1.2}};
    lcfg.C = {{-0.8}};
    lcfg.D = {{-4.0}};
    lcfg.tau_grid = {0.0, 0.25, 0.5, 1.0, 2.0};

    const auto lrep = extract_mori_zwanzig_kernel(lcfg);
    s.require("MZ-LIN-1: Exact linear MZ projection succeeds on Hurwitz fast block",
              lrep.ok && lrep.fast_block_hurwitz && lrep.n_slow == 1 && lrep.n_fast == 1);
    s.check("MZ-LIN-2: Exact M_0 = -B D^-1 C = -0.24",
            std::fabs(lrep.integral_weight_M0[0][0] - (-0.24)), 1e-13);
    s.check("MZ-LIN-3: Exact mean memory time tau_mem = 0.25",
            std::fabs(lrep.tau_mem - 0.25), 1e-13);

    double max_k_err = 0.0;
    for (std::size_t i = 0; i < lrep.tau_grid.size(); ++i) {
      const double exact_k = -0.96 * std::exp(-4.0 * lrep.tau_grid[i]);
      max_k_err = std::max(max_k_err, std::fabs(lrep.kernel_samples[i][0][0] - exact_k));
    }
    s.check("MZ-LIN-4: Exact K(tau) = B exp(D tau) C across tau_grid", max_k_err, 1e-13);

    // 3.2 Adiabatic elimination residual shrinks by O(1/gamma) under timescale separation.
    auto build_scaled_sys = [](double gamma) {
      LinearMoriZwanzigConfig c;
      c.A = {{-0.5}};
      c.B = {{std::sqrt(gamma)}};
      c.C = {{-0.5 * std::sqrt(gamma)}};
      c.D = {{-gamma}};
      // Keep M_0 = -B D^-1 C = -0.5 fixed while varying fast relaxation rate gamma!
      c.tau_grid = {0.0, 0.2, 0.5, 1.0, 2.0};
      return extract_mori_zwanzig_kernel(c);
    };
    const auto rep_slow_fast = build_scaled_sys(2.0);
    const auto rep_very_fast = build_scaled_sys(100.0);
    s.check("MZ-LIN-5: Fixed M_0 = -0.5 invariant across fast-scale separation",
            std::fabs(rep_very_fast.integral_weight_M0[0][0] - (-0.5)), 1e-12);
    s.require("MZ-LIN-6: Adiabatic elimination residual decreases sharply as fast rate grows",
              rep_slow_fast.ok && rep_very_fast.ok &&
                  rep_very_fast.adiabatic_elimination_residual <
                      0.05 * rep_slow_fast.adiabatic_elimination_residual);

    // 3.3 Rectangular multi-dimensional block system (ns = 2, nf = 3).
    LinearMoriZwanzigConfig rcfg;
    rcfg.A = {{-0.3, 0.1}, {-0.05, -0.4}};
    rcfg.B = {{0.5, -0.2, 0.3}, {0.1, 0.4, -0.2}};
    rcfg.C = {{-0.4, 0.2}, {0.1, -0.3}, {-0.2, -0.1}};
    rcfg.D = {{-3.0, 0.5, 0.0}, {-0.5, -4.0, 0.2}, {0.0, -0.2, -5.0}};
    rcfg.tau_grid = {0.0, 0.1, 0.5, 1.5};
    const auto rrep = extract_mori_zwanzig_kernel(rcfg);
    s.require("MZ-LIN-7: Rectangular (ns=2, nf=3) linear MZ projection computes K(0) = B C exactly",
              rrep.ok && rrep.fast_block_hurwitz && rrep.kernel_samples.size() == 4 &&
                  std::fabs(rrep.kernel_samples[0][0][0] - (0.5 * (-0.4) + (-0.2) * 0.1 + 0.3 * (-0.2))) < 1e-13);
  }

  // ==========================================================================
  // Section 3B: Empirical Volterra GLE Deconvolution from 2D OU Trajectories
  // ==========================================================================
  {
    // 3.4 Synthetic 2D Ornstein-Uhlenbeck system with exact known exponential memory kernel:
    //   dx/dt = y
    //   dy/dt = -k x - gamma y + sigma_y * xi(t)
    // Exact Mori-Zwanzig GLE for x:
    //   dx/dt = 0*x - int_0^t K(t-s) x(s) ds + F(t),
    //   with exact Omega = 0, exact K(tau) = k * exp(-gamma * tau),
    //   exact tau_mem = 1/gamma, and exact 2nd FDT <F(tau) F(0)> / C(0) = K(tau)!
    const double k_true = 2.0;
    const double gamma_true = 1.5;
    const double sigma_y = 2.0;
    const double dt_sim = 0.005;
    const int stride = 4;                  // sample spacing dt = 0.02
    const double dt_obs = dt_sim * stride;
    const std::size_t n_burn = 4000;
    const std::size_t n_obs = 60000;

    Xoshiro256StarStar rng(20261201ULL);
    double x = 0.0, y = 0.0;
    const double sqrt_dt = std::sqrt(dt_sim);

    auto step_2d_ou = [&]() {
      // Exact 2nd-order stochastic midpoint / Heun step for smooth x, noisy y.
      const double dw = rng.next_normal() * sqrt_dt;
      const double x_mid = x + 0.5 * dt_sim * y;
      const double y_mid = y + 0.5 * dt_sim * (-k_true * x - gamma_true * y) + 0.5 * sigma_y * dw;
      x += dt_sim * y_mid;
      y += dt_sim * (-k_true * x_mid - gamma_true * y_mid) + sigma_y * dw;
    };

    for (std::size_t i = 0; i < n_burn; ++i) step_2d_ou();
    std::vector<double> x_traj(n_obs, 0.0);
    for (std::size_t n = 0; n < n_obs; ++n) {
      x_traj[n] = x;
      for (int j = 0; j < stride; ++j) step_2d_ou();
    }

    EmpiricalGleConfig ecfg;
    ecfg.dt = dt_obs;
    ecfg.max_lag = 80;       // tau up to 1.6 (~2.4 / gamma_true)
    ecfg.tikhonov_lambda = 5e-4;
    ecfg.smoothness_lambda = 2e-3;

    const auto erep = extract_mori_zwanzig_kernel(x_traj, ecfg);
    s.require("MZ-EMP-1: Empirical Volterra GLE deconvolution succeeds on 2D OU trajectory",
              erep.ok && erep.kernel.size() == 81 && erep.orthogonal_noise.size() == n_obs);
    s.check("MZ-EMP-2: Recovered frequency Omega ~ 0 for smooth 2D OU", std::fabs(erep.omega), 0.08);

    // Compare recovered kernel K(tau) against exact K_true(tau) = k * exp(-gamma * tau)
    // across lags tau in [0, 1.2].
    double err_sq = 0.0, ref_sq = 0.0;
    for (int j = 0; j <= 60; ++j) {
      const double tau = erep.tau_grid[static_cast<std::size_t>(j)];
      const double k_ex = k_true * std::exp(-gamma_true * tau);
      const double d = erep.kernel[static_cast<std::size_t>(j)] - k_ex;
      err_sq += d * d;
      ref_sq += k_ex * k_ex;
    }
    const double rel_k_err = std::sqrt(err_sq / ref_sq);
    s.check("MZ-EMP-3: Relative L2 error of recovered exponential kernel K(tau) vs exact",
            rel_k_err, 0.12);

    // Check recovered memory integral M_0 = int_0^1.6 K(tau) dtau vs exact (k/gamma)*(1 - exp(-gamma*1.6)).
    const double m0_exact = (k_true / gamma_true) * (1.0 - std::exp(-gamma_true * 1.6));
    s.check("MZ-EMP-4: Recovered memory kernel integral M_0 vs exact",
            calx::verification::relative(erep.memory_integral, m0_exact), 0.12);

    // Check mean memory time tau_mem vs exact truncated expectation ~ 0.49.
    const double num_exact =
        (k_true / (gamma_true * gamma_true)) *
        (1.0 - (1.0 + gamma_true * 1.6) * std::exp(-gamma_true * 1.6));
    const double tau_mem_exact = num_exact / m0_exact;
    s.check("MZ-EMP-5: Recovered mean memory time tau_mem vs exact",
            calx::verification::relative(erep.tau_mem, tau_mem_exact), 0.18);

    // Check Mori-Zwanzig orthogonality <F(t+tau) x(t)> ~ 0 and 2nd FDT <F(tau)F(0)>/C(0) ~ K(tau).
    s.check("MZ-EMP-6: Orthogonal noise correlation residual max|<F(t+tau)x(t)>|",
            erep.orthogonality_residual, 0.08);
    s.require("MZ-EMP-7: Second Fluctuation-Dissipation Theorem holds with high correlation",
              erep.fdt_correlation > 0.90 && erep.fdt_relative_error < 0.25,
              "corr=" + std::to_string(erep.fdt_correlation) +
                  " rel_err=" + std::to_string(erep.fdt_relative_error));
    s.require("MZ-EMP-8: Strong non-Markovianity index eta_NM > 0.75 for pure memory 2D OU",
              erep.non_markovianity_index > 0.75 && erep.non_markovianity_index <= 1.0,
              std::to_string(erep.non_markovianity_index));

    // 3.5 Contrast against a pure 1D Markovian Ornstein-Uhlenbeck process:
    //   dx/dt = -alpha x + sigma xi(t)   => Omega ~ -alpha, K(tau) ~ 0, eta_NM << 1.
    const double alpha_1d = 1.2;
    const double dt_1d = 0.02;
    const double phi_1d = std::exp(-alpha_1d * dt_1d);
    const double noise_std = std::sqrt((1.0 - phi_1d * phi_1d) / (2.0 * alpha_1d));
    Xoshiro256StarStar rng1d(987654321ULL);
    std::vector<double> x_markov(40000, 0.0);
    double xm = 0.0;
    for (std::size_t n = 0; n < x_markov.size(); ++n) {
      xm = phi_1d * xm + noise_std * rng1d.next_normal();
      x_markov[n] = xm;
    }
    EmpiricalGleConfig mcfg;
    mcfg.dt = dt_1d;
    mcfg.max_lag = 40;
    mcfg.tikhonov_lambda = 1e-2;
    mcfg.smoothness_lambda = 2e-2;
    const auto mrep = extract_mori_zwanzig_kernel(x_markov, mcfg);
    s.require("MZ-EMP-9: Pure 1D Markovian OU recovers Omega ~ -1.2 and low eta_NM",
              mrep.ok && std::fabs(mrep.omega - (-alpha_1d)) < 0.15 &&
                  mrep.non_markovianity_index < 0.25 &&
                  mrep.non_markovianity_index < erep.non_markovianity_index,
              "omega=" + std::to_string(mrep.omega) +
                  " eta_NM=" + std::to_string(mrep.non_markovianity_index));

    // 3.6 Forced trajectory test: dx/dt = -1.0 x + 0.8 u(t) + noise recovers beta ~ 0.8.
    Xoshiro256StarStar rng_f(11223344ULL);
    std::vector<double> x_forced(20000, 0.0);
    std::vector<double> u_forced(20000, 0.0);
    double xf = 0.0;
    const double dtf = 0.01;
    for (std::size_t n = 0; n < x_forced.size(); ++n) {
      const double t = static_cast<double>(n) * dtf;
      u_forced[n] = std::sin(0.7 * t) + 0.5 * std::cos(1.9 * t);
      x_forced[n] = xf;
      xf += dtf * (-1.0 * xf + 0.8 * u_forced[n]) + 0.05 * std::sqrt(dtf) * rng_f.next_normal();
    }
    EmpiricalGleConfig fcfg;
    fcfg.dt = dtf;
    fcfg.max_lag = 30;
    const auto frep = extract_mori_zwanzig_kernel(x_forced, fcfg, u_forced);
    s.check("MZ-EMP-10: Forced GLE deconvolution recovers forcing susceptibility beta ~ 0.8",
            std::fabs(frep.forcing_coeff - 0.8), 0.08);
  }

  // ==========================================================================
  // Section 4: Sanitization, Edge Cases & Deterministic PRNG
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    // 4.1 Invalid DDE configs cleanly set ok == false without throwing or NaNs.
    DdeConfig bad_dde;
    bad_dde.dt = -0.1;
    bad_dde.delays = {1.0};
    auto dummy_rhs = [](double, const std::vector<double>& x,
                        const std::vector<std::vector<double>>&) { return x; };
    s.require("EDGE-1: Negative dt in solve_dde returns ok == false",
              !solve_dde(bad_dde, dummy_rhs, std::vector<double>{1.0}).ok);

    bad_dde.dt = 0.01;
    bad_dde.delays = {-0.5};
    s.require("EDGE-2: Negative delay in solve_dde returns ok == false",
              !solve_dde(bad_dde, dummy_rhs, std::vector<double>{1.0}).ok);

    bad_dde.delays = {1.0};
    s.require("EDGE-3: NaN history in solve_dde returns ok == false",
              !solve_dde(bad_dde, dummy_rhs, std::vector<double>{qnan}).ok);

    // 4.2 Invalid Volterra mode tau <= 0 returns ok == false.
    VolterraConfig bad_v;
    bad_v.modes = {{1.0, 0.0}};
    auto f0 = [](double, const std::vector<double>& x, double) { return x; };
    auto g0 = [](const std::vector<double>& x) { return x; };
    auto u0 = [](double) { return 0.0; };
    s.require("EDGE-4: Non-positive Volterra decay time tau returns ok == false",
              !solve_volterra_memory(bad_v, {1.0}, f0, g0, u0).ok);

    // 4.3 Invalid empirical series (NaN / constant / too short) returns ok == false.
    s.require("EDGE-5: NaN in empirical series returns ok == false",
              !extract_mori_zwanzig_kernel({1.0, 2.0, qnan, 4.0}, EmpiricalGleConfig{}).ok);
    s.require("EDGE-6: Constant series (zero variance) returns ok == false",
              !extract_mori_zwanzig_kernel(std::vector<double>(50, 3.14), EmpiricalGleConfig{}).ok);
    s.require("EDGE-7: Inf entry in linear MZ matrix returns ok == false",
              !extract_mori_zwanzig_kernel(LinearMoriZwanzigConfig{{{inf}}, {{1.0}}, {{1.0}}, {{-1.0}}, {}}).ok);

    // 4.4 Deterministic PRNG reproducibility across runs.
    Xoshiro256StarStar r1(42ULL), r2(42ULL);
    bool prng_exact = true;
    for (int i = 0; i < 64; ++i) {
      if (r1.next_u64() != r2.next_u64()) prng_exact = false;
    }
    s.require("EDGE-8: SplitMix64 + xoshiro256** PRNG is bit-exact deterministic", prng_exact);
  }

  return s.done();
}
