// Checks of the coupled social–climate system and its satellites (social_tipping.hpp).
//
// - The engine's Euler with clipping gives every row of the chapter's ledger table (both trajectories, nine times)
//   and the avoided 40.2033 ppm; RK4 without clipping converges to 159.9149 and 119.1238 (avoided 40.7911).
// - The interior equilibrium in closed form is a zero of the field; the saddle and its eigenvalues are the chapter's,
//   and agree with a Jacobian by central differences.
// - Regimes: the polarised case is bistable, the coherent one a cascade; inside the Theorem's hypotheses there is a
//   third case it does not name (x* > 1, the trap global), and beyond γ = 75/88 a fourth where neither boundary is
//   stable: physis's continuation finds the Hopf point the closed form gives, and the attractor is a relaxation cycle
//   (period about 1127 yr at x_c = 0.4, γ = 1.2) whose excursions reach x ≈ 1e−29.
// - The separatrix at C = 145 by bisection equals the saddle's stable manifold integrated backward; it lies just
//   below the nullcline, so f₀ < 0 does not decide the basin.
// - A jump of +0.10 in x_c traps the coherent cascade; the chapter's ramp over three years does not, nor any ramp
//   longer than 0.249 yr; over three years it takes +0.12.
// - The year-30 gap is still widening, and within the model's own carbon box the avoided airborne carbon is most of
//   the avoided emission, not 46% of it; the radiative arithmetic is right as arithmetic.
// - The naming game's tipping point by continuation equals bisection on the end state and Xie et al.'s 0.0979;
//   agents with N = 1000 stay at B below it and reach A above it. Granovetter's mean field gives different minorities
//   for different threshold widths, held to brute force on the complete graph.
// - The jump process: mean within four standard errors of the ODE, N·Var within 20% of the linear-noise covariance,
//   at N = 500 and 2000.
// - Escape from the trap at fixed C: −ln P/N from the exact gambler's-ruin sum tends to ∫ ln(W₋/W₊) dx (0.2418),
//   which neither the diffusion approximation (0.2078) nor the chapter's quadratic (0.2622 with σ frozen at x → 0)
//   gives.
// - The domino: below w_crit the follower pins at the closed-form root, above it cascades; a pioneer free to move
//   raises the threshold by 3.55% (the split state's fold by continuation, matched by bisection on the end state).

#include <physical_computing/language/social_tipping.hpp>

#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <physis/dynamics/continuation.hpp>
#include <physis/statistical_mechanics/threshold_cascades.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing::language;

int main() {
  calx::verification::Suite s;
  const SocialClimate polar(0.32, 0.18), coherent(0.14, 0.45);

  // 1. The engine's ledger.
  {
    const double t[] = {2.0, 3.6, 5.2, 8.0, 10.0, 14.6, 20.0, 25.0, 30.0};
    const double tab[][4] = {{0.1450, 145.6237, 0.2122, 145.4923}, {0.1162, 146.2196, 0.2510, 145.7598}, {0.0891, 146.8985, 0.3097, 145.8628},
                             {0.0506, 148.2526, 0.5035, 145.3667}, {0.0318, 149.3097, 0.7335, 144.1069}, {0.0100, 151.8545, 0.9900, 138.5093},
                             {0.0100, 154.7658, 0.9900, 131.4328}, {0.0100, 157.2983, 0.9900, 125.2771}, {0.0100, 159.6832, 0.9900, 119.4800}};
    double worst = 0;
    for (int i = 0; i < 9; i++) {
      const int n = static_cast<int>(std::lround(t[i] / 0.05));
      const auto a = polar.ec12(0.18, 145, n), b = coherent.ec12(0.18, 145, n);
      worst = std::max({worst, std::fabs(a[0] - tab[i][0]), std::fabs(a[1] - tab[i][1]), std::fabs(b[0] - tab[i][2]), std::fabs(b[1] - tab[i][3])});
    }
    s.check("ledger: the engine's Euler with clipping gives the chapter's table (36 entries, 4 decimals)", worst, 5.01e-5);
    const auto a = polar.ec12(), b = coherent.ec12();
    s.check("ledger: avoided anomaly at year 30 is 40.2033 ppm", a[1] - b[1] - 40.2033, 5e-5);
    const auto p1 = polar.rk4(0.18, 145, 30, 0.05), c1 = coherent.rk4(0.18, 145, 30, 0.05);
    const auto p2 = polar.rk4(0.18, 145, 30, 0.025), c2 = coherent.rk4(0.18, 145, 30, 0.025);
    s.check("ledger: RK4 without clipping is converged (h = 0.05 against 0.025)", std::max({std::fabs(p1[1] - p2[1]), std::fabs(c1[1] - c2[1]), std::fabs(p1[0] - p2[0])}), 1e-7);
    std::printf("      engine: polar (%.4f, %.4f), coherent (%.4f, %.4f), avoided %.4f\n", a[0], a[1], b[0], b[1], a[1] - b[1]);
    std::printf("      RK4, no clipping: polar (%.6f, %.4f), coherent (%.6f, %.4f), avoided %.4f\n", p2[0], p2[1], c2[0], c2[1], p2[1] - c2[1]);
  }

  // 2. The interior equilibrium and the saddle.
  {
    double resid = 0;
    for (const auto& m : {polar, SocialClimate(0.5, 0.3), SocialClimate(0.2, 0.05)}) {
      const auto e = m.interior();
      const auto r = m.rate(e[0], e[1]);
      resid = std::max({resid, std::fabs(r[0]), std::fabs(r[1])});
    }
    s.check("equilibrium: x* = (x_c − 29γ/60)/(1 − 88γ/75), C* = 200(1 − 0.88x*) is a zero of the field", resid, 1e-13);
    const auto e = polar.interior();
    const auto ev = polar.eigenvalues(e[0], e[1]);
    s.check("saddle: (0.295385, 148.0122) and eigenvalues +0.195309, −0.009583, as the chapter states",
            std::max({std::fabs(e[0] - 0.295385) / 5, std::fabs(e[1] - 148.0122) / 500, std::fabs(ev[0] - 0.195309), std::fabs(ev[1] + 0.009583)}), 5e-7);
    // Independent: a Jacobian by central differences.
    const double hx = 1e-6, hC = 1e-4;
    const auto fxp = polar.rate(e[0] + hx, e[1]), fxm = polar.rate(e[0] - hx, e[1]), fcp = polar.rate(e[0], e[1] + hC), fcm = polar.rate(e[0], e[1] - hC);
    const double a = (fxp[0] - fxm[0]) / (2 * hx), b = (fcp[0] - fcm[0]) / (2 * hC), c = (fxp[1] - fxm[1]) / (2 * hx), d = (fcp[1] - fcm[1]) / (2 * hC);
    const double tr = a + d, det = a * d - b * c, l1 = tr / 2 + std::sqrt(tr * tr / 4 - det), l2 = tr / 2 - std::sqrt(tr * tr / 4 - det);
    s.check("saddle: eigenvalues agree with a Jacobian by central differences", std::max(std::fabs(l1 - ev[0]), std::fabs(l2 - ev[1])), 1e-8);
    std::printf("      saddle (%.7f, %.5f), eigenvalues %+.6f, %+.6f; f0 polar %.6f, coherent %.6f\n", e[0], e[1], ev[0], ev[1], polar.forcing(0.18, 145), coherent.forcing(0.18, 145));
  }

  // 3. Regimes, inside the hypotheses and beyond.
  {
    const SocialClimate third(0.95, 0.10), fourth(0.4, 1.2);
    s.require("regimes: polarised bistable, coherent cascade", polar.regime() == SocialClimate::Regime::bistable && coherent.regime() == SocialClimate::Regime::cascade);
    const auto e = third.interior();
    const auto end = third.rk4(0.99, 24, 300, 0.02);
    s.require("regimes: inside the hypotheses (x_c < 1, γ < 75/88) a third case the Theorem omits: x* > 1, x = 1 unstable, the trap global",
              third.regime() == SocialClimate::Regime::trap && e[0] > 1 && end[0] < 1e-3);
    s.require("regimes: beyond γ = 75/88 neither boundary is stable (x_c = 0.4, γ = 1.2)", fourth.regime() == SocialClimate::Regime::neither);
    std::printf("      third case (0.95, 0.10): x* = %.5f; from (0.99, 24) x(300) = %.2e\n", e[0], end[0]);

    // Hopf point by continuation in x_c along the interior branch at γ = 1.2.
    const double g = 1.2;
    const auto f = [g](const physis::dynamics::State& y, double xc, physis::dynamics::State& out) {
      const auto r = SocialClimate(xc, g).rate(y[0], y[1]);
      out[0] = r[0], out[1] = r[1];
    };
    const auto i0 = SocialClimate(0.4, g).interior();
    physis::dynamics::ContinuationOptions o;
    o.step = 0.002, o.max_step = 0.005, o.mu_min = 0.3, o.mu_max = 0.5795, o.max_points = 20000, o.tolerance = 1e-12;
    const auto B = physis::dynamics::continue_equilibria(f, physis::dynamics::State{i0[0], i0[1]}, 0.4, o);
    const auto hc = SocialClimate(0.4, g).hopf_low_x();
    double mu = -1, freq = -1;
    for (const auto& b : B.bifurcations)
      if (b.kind == physis::dynamics::Bifurcation::Kind::hopf) mu = b.mu, freq = b.frequency;
    s.check("beyond: continuation's Hopf point equals x_c = x_H(1 − 88γ/75) + 29γ/60 with x_H = (1 − √(1 − 4λ/κ))/2", mu - hc[0], 1e-6);
    s.check("beyond: and its frequency √(λ(γβE₀/C₀ − λ))", freq - hc[1], 1e-6);
    std::printf("      Hopf at x_c = %.6f (closed form %.6f), frequency %.6f /yr (%.6f)\n", mu, hc[0], freq, hc[1]);

    // The attractor: a relaxation cycle, integrated in logit coordinates.
    const auto cycle = [&](double h, double& period, double& zmin) {
      std::vector<std::array<double, 3>> path;
      fourth.rk4_logit(std::log(0.3 / 0.7), 150, 7000, h, path);
      std::vector<double> up;
      zmin = 0;
      for (std::size_t i = 1; i < path.size(); i++) {
        if (path[i - 1][1] < 0 && path[i][1] >= 0) up.push_back(path[i - 1][0] + (path[i][0] - path[i - 1][0]) * (-path[i - 1][1]) / (path[i][1] - path[i - 1][1]));
        if (path[i][0] > 4000) zmin = std::min(zmin, path[i][1]);
      }
      const std::size_t k = up.size();
      period = up[k - 1] - up[k - 2];
      return std::fabs((up[k - 1] - up[k - 2]) - (up[k - 2] - up[k - 3])) / period;
    };
    double P1, z1, P2, z2;
    const double drift = cycle(0.05, P1, z1);
    cycle(0.025, P2, z2);
    s.check("beyond: the orbit is periodic (successive periods agree, relative)", drift, 1e-4);
    s.check("beyond: the period is converged in the step (h = 0.05 against 0.025, relative)", (P1 - P2) / P2, 1e-4);
    s.require("beyond: each cycle passes below x = 1e−26, absorption for any finite population", z1 < std::log(1e-26));
    std::printf("      relaxation cycle at (0.4, 1.2): period %.2f yr, least z = %.2f (x = %.1e)\n", P2, z2, std::exp(z2));
  }

  // 4. The separatrix.
  {
    const double sep = polar.separatrix_x(145);
    const auto e = polar.interior();
    const auto ev = polar.eigenvalues(e[0], e[1]);
    // The stable manifold, integrated backward from the saddle until C = 145.
    const double a = polar.kappa * e[0] * (1 - e[0]), b = a * polar.gamma / polar.C0;
    double vx = b, vC = ev[1] - a;
    const double nv = std::hypot(vx, vC);
    vx /= nv, vC /= nv;  // vC < 0: the branch toward lower C
    std::array<double, 2> y{e[0] + 1e-7 * vx, e[1] + 1e-7 * vC}, prev = y;
    const double h = -0.01;
    for (int i = 0; i < 2000000 && y[1] > 145; i++) {
      prev = y;
      const auto k1 = polar.rate(y[0], y[1]);
      const auto k2 = polar.rate(y[0] + h / 2 * k1[0], y[1] + h / 2 * k1[1]);
      const auto k3 = polar.rate(y[0] + h / 2 * k2[0], y[1] + h / 2 * k2[1]);
      const auto k4 = polar.rate(y[0] + h * k3[0], y[1] + h * k3[1]);
      for (int j = 0; j < 2; j++) y[j] += h / 6 * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j]);
    }
    const double manifold = prev[0] + (y[0] - prev[0]) * (145 - prev[1]) / (y[1] - prev[1]);
    s.check("separatrix: bisection on the end state equals the stable manifold integrated backward from the saddle", sep - manifold, 1e-6);
    const double null = polar.x_eff(145), mid = 0.5 * (sep + null);
    s.require("separatrix: lies below the nullcline; from between them f₀ < 0 yet adoption rises to 1",
              sep < null && polar.forcing(mid, 145) < 0 && polar.rk4(mid, 145, 600, 0.02)[0] > 0.99);
    std::printf("      separatrix x = %.7f at C = 145 (manifold %.7f); nullcline %.4f\n", sep, manifold, null);
  }

  // 5. Rate-induced tipping of the coherent cascade.
  {
    const bool jump_traps = coherent.rk4(0.18, 145, 400, 0.005, 0.10, 0)[0] < 0.01;
    const bool ramp_cascades = coherent.rk4(0.18, 145, 400, 0.005, 0.10, 3)[0] > 0.99;
    s.require("R-tipping: an instantaneous +0.10 in x_c traps; the chapter's +0.10 over 3 years does not", jump_traps && ramp_cascades);
    const double tc = coherent.critical_ramp_duration(0.10), tc2 = coherent.critical_ramp_duration(0.10, 0.18, 145, 5, 400, 0.0025);
    s.check("R-tipping: the longest trapping ramp of +0.10 is converged in the step (yr)", tc - tc2, 1e-4);
    const double d3 = coherent.critical_amplitude(3);
    std::printf("      critical ramp of +0.10: %.4f yr (rate %.4f /yr, against the chapter's bound 0.013-0.036); least trapping amplitude over 3 yr %.4f\n", tc,
                0.10 / tc, d3);
    s.require("R-tipping: the critical rate exceeds the chapter's bound by an order of magnitude", 0.10 / tc > 10 * 0.0356);
  }

  // 6. The overshoot, the year-30 gap and the radiative arithmetic.
  {
    double below = -1, peakC = 0, peak_t = 0;
    for (int n = 1; n <= 600; n++) {
      const auto b = coherent.ec12(0.18, 145, n);
      if (b[1] > peakC) peakC = b[1], peak_t = 0.05 * n;
      if (below < 0 && peak_t > 0 && 0.05 * n > peak_t && b[1] < 145) below = 0.05 * n;
    }
    s.check("overshoot: the engine's coherent peak is 145.8628 ppm at 5.20 yr", std::max(std::fabs(peakC - 145.8628), std::fabs(peak_t - 5.20) / 1e4), 5e-5);
    std::printf("      coherent C first below 145 at t = %.2f yr (the proposition says 8.80; the table's row at 10.00 says 'drops below')\n", below);
    const auto a = polar.ec12(), b = coherent.ec12();
    const double ga = polar.rate(a[0], a[1])[1], gb = coherent.rate(b[0], b[1])[1];
    s.require("year 30: polarised C still rises, coherent falls; the gap widens at more than 1.5 ppm/yr", ga > 0.4 && gb < -1 && ga - gb > 1.5);
    // Avoided emissions within the model: Σ Δt E₀β(x_coh − x_pol) on the engine's series.
    double avoided_E = 0;
    for (int n = 0; n < 600; n++) {
      const auto pa = polar.ec12(0.18, 145, n), pb = coherent.ec12(0.18, 145, n);
      avoided_E += 0.05 * polar.E0 * polar.beta * (pb[0] - pa[0]);
    }
    const double frac = (a[1] - b[1]) / avoided_E;
    s.require("year 30: in the model's own box the avoided airborne anomaly is over 80% of the avoided emission, not 46%", frac > 0.8);
    const double dF = 5.35 * std::log(439.6832 / 399.48);
    s.check("radiative: 5.35 ln(439.6832/399.4800) = 0.5130 W/m², as arithmetic", dF - 0.5130, 5e-5);
    s.check("radiative: 3.0/3.7 of it is the chapter's 'approximately 0.42 °C'", 3.0 / 3.7 * dF - 0.42, 5e-3);
    std::printf("      dC/dt at year 30: polar %+.3f, coherent %+.3f ppm/yr; avoided emission %.2f ppm, airborne share %.3f; forcing %.4f W/m2\n", ga, gb, avoided_E, frac, dF);
  }

  // 7. The naming game.
  {
    const double pc = naming_game_tipping_point();
    double lo = 0.09, hi = 0.11;
    for (int it = 0; it < 40; it++) {
      const double m = 0.5 * (lo + hi);
      (naming_game_after(m, 4000, 0.05)[0] > 0.5 ? hi : lo) = m;
    }
    s.check("naming game: continuation's fold equals bisection on the state after 4000 time units", pc - 0.5 * (lo + hi), 2e-5);
    s.check("naming game: and Xie et al.'s p_c = 0.0979 (Phys. Rev. E 84, 011130)", pc - 0.0979, 1e-4);
    std::printf("      p_c = %.7f (bisection %.7f); the chapter's 25%% is Centola's experiment, not this model's threshold\n", pc, 0.5 * (lo + hi));
    const std::size_t N = 1000;
    double worst_low = 1, worst_high = 1;
    for (std::uint32_t rep = 0; rep < 3; rep++) {
      calx::random::Stream r1(66, 1, rep, 0), r2(66, 2, rep, 0);
      const auto low = naming_game_agents(N, 0.06, 200 * N, r1), high = naming_game_agents(N, 0.14, 200 * N, r2);
      worst_low = std::min(worst_low, low.only_B), worst_high = std::min(worst_high, high.only_A);
    }
    s.require("naming game: 1000 agents stay at B with p = 0.06 and reach A with p = 0.14 (3 runs each, 200 N meetings)", worst_low > 0.7 && worst_high > 0.999);
    std::printf("      agents: least B share at p = 0.06 %.3f; least A share at p = 0.14 %.4f\n", worst_low, worst_high);
  }

  // 8. Granovetter's mean field: the tipping minority depends on the threshold distribution.
  {
    const auto logistic = [](double mu, double sc) { return [mu, sc](double x) { return 1 / (1 + std::exp(-(x - mu) / sc)); }; };
    const auto pc_of = [&](double sc) {
      const auto F = logistic(0.25, sc);
      double lo = 0, hi = 0.6;
      for (int it = 0; it < 50; it++) {
        const double m = 0.5 * (lo + hi);
        (physis::statistical_mechanics::granovetter_mean_field(m, F).fraction > 0.5 ? hi : lo) = m;
      }
      return 0.5 * (lo + hi);
    };
    const double p1 = pc_of(0.03), p2 = pc_of(0.06), p3 = pc_of(0.12);
    s.require("Granovetter: the minority that tips differs with the thresholds' width around one median 0.25", std::fabs(p1 - p2) > 0.02 && std::fabs(p2 - p3) > 0.02);
    // Brute force on K_n: the uncommitted hold the logistic quantiles.
    const std::size_t n = 800;
    const auto g = physis::statistical_mechanics::ThresholdGraph::complete(n);
    const auto final_fraction = [&](double p) {
      const auto K = static_cast<std::size_t>(std::llround(p * static_cast<double>(n)));
      std::vector<double> th(n, 0.0);
      std::vector<std::size_t> committed;
      for (std::size_t i = 0; i < K; i++) committed.push_back(i);
      for (std::size_t i = K; i < n; i++) {
        const double q = (static_cast<double>(i - K) + 0.5) / static_cast<double>(n - K);
        th[i] = std::clamp(0.25 + 0.06 * std::log(q / (1 - q)), 0.0, 1.0);
      }
      return physis::statistical_mechanics::threshold_cascade(g, th, physis::statistical_mechanics::ThresholdKind::fraction, committed).fraction();
    };
    const double below = final_fraction(p2 - 0.01), above = final_fraction(p2 + 0.01);
    s.require("Granovetter: on K_800 the cascade fails 0.01 below the mean-field minority and succeeds 0.01 above", below < 0.5 && above > 0.5);
    std::printf("      tipping minority for logistic thresholds (median 0.25): width 0.03 -> %.4f, 0.06 -> %.4f, 0.12 -> %.4f; K_800 at +-0.01: %.3f, %.3f\n", p1, p2,
                p3, below, above);
  }

  // 9. The jump process against its limit.
  {
    const double T = 3;
    const auto ode = polar.rk4(0.18, 145, T, 1e-3);
    const double sxx = lna_variance(polar, 0.18, 145, T);
    double worst_mean = 0, worst_var = 0;
    for (std::size_t N : {500u, 2000u}) {
      const int R = 600;
      double sum = 0, sum2 = 0;
      for (int k = 0; k < R; k++) {
        calx::random::Stream r(66, 3, static_cast<std::uint32_t>(N), static_cast<std::uint32_t>(k));
        const double x = kurtz_ctmc(polar, N, 0.18, 145, T, r)[0];
        sum += x, sum2 += x * x;
      }
      const double mean = sum / R, var = (sum2 - R * mean * mean) / (R - 1), se = std::sqrt(var / R);
      worst_mean = std::max(worst_mean, std::fabs(mean - ode[0]) / se);
      worst_var = std::max(worst_var, std::fabs(static_cast<double>(N) * var / sxx - 1));
      std::printf("      N = %zu: mean x(3) %.5f (ODE %.5f, %.1f SE); N Var %.5f (LNA %.5f)\n", N, mean, ode[0], std::fabs(mean - ode[0]) / se, static_cast<double>(N) * var, sxx);
    }
    s.check("jump process: mean of x_N(3) within 4 standard errors of the ODE (600 runs, N = 500 and 2000)", worst_mean, 4);
    s.check("jump process: N·Var x_N(3) within 20% of the linear-noise Σ_xx with B_xx = κx(1−x)[x + x_c + γ|u|]", worst_var, 0.2);
  }

  // 10. Escape from the trap at fixed C.
  {
    const double C = 145, ex = polar.barrier_exact(C);
    const double quad = calx::quadrature::integrate(
                            [&](double x) { return std::log(polar.xc / (x + polar.gamma * (C / polar.C0 - polar.eta0))); }, 0.0, polar.x_eff(C), 1e-14, 1e-13, 4000)
                            .value;
    const double quad_d = calx::quadrature::integrate(
                              [&](double x) {
                                return 2 * (polar.x_eff(C) - x) / (x + polar.xc + polar.gamma * std::fabs(C / polar.C0 - polar.eta0));
                              },
                              0.0, polar.x_eff(C), 1e-14, 1e-13, 4000)
                              .value;
    s.check("escape: the closed forms of ∫ ln(W₋/W₊) and of ∫ 2F/B equal quadrature", std::max(std::fabs(ex - quad), std::fabs(polar.barrier_diffusion(C) - quad_d)), 1e-12);
    const double e4 = polar.escape_exponent(10000, C), e5 = polar.escape_exponent(100000, C), e6 = polar.escape_exponent(1000000, C);
    s.require("escape: −ln P/N from the exact sum approaches ∫ ln(W₋/W₊) dx monotonically", std::fabs(e6 - ex) < std::fabs(e5 - ex) && std::fabs(e5 - ex) < std::fabs(e4 - ex));
    s.check("escape: at N = 10⁶ it is within 1e−4 of the large-deviation barrier", e6 - ex, 1e-4);
    s.require("escape: neither the diffusion approximation nor the chapter's quadratic gives the chain's barrier (both off by over 8%)",
              std::fabs(polar.barrier_diffusion(C) / ex - 1) > 0.08 && std::fabs(polar.barrier_quadratic(C) / ex - 1) > 0.08);
    std::printf("      barriers per N at C = 145: chain %.4f (N = 1e4, 1e5, 1e6: %.4f, %.4f, %.5f), diffusion %.4f, quadratic %.4f\n", ex, e4, e5, e6,
                polar.barrier_diffusion(C), polar.barrier_quadratic(C));
  }

  // 11. The domino between two regions at fixed C.
  {
    const double k = polar.kappa, xe = polar.x_eff(145), wc = domino_threshold(k, xe);
    const auto pin = two_regions(k, xe, 0.99 * wc, 1, 0, 4000, true, 0.05), go = two_regions(k, xe, 1.01 * wc, 1, 0, 6000, true, 0.05);
    s.check("domino: below w_crit = κx_eff²/4 the follower pins at (x_eff − √(x_eff² − 4w/κ))/2", pin[1] - pinned_adoption(k, xe, 0.99 * wc), 1e-6);
    s.require("domino: the pinned follower stays below x_eff/2; above w_crit it cascades", pin[1] < xe / 2 && go[1] > 0.99);
    // A pioneer free to move: the asymmetric equilibrium (x_a near 1, x_b low) followed in w by physis's continuation
    // to its fold, against bisection on where the pair ends.
    const auto f = [k, xe](const physis::dynamics::State& y, double w, physis::dynamics::State& out) {
      const auto F = [&](double x) { return k * x * (1 - x) * (x - xe); };
      out[0] = F(y[0]) + w * (y[1] - y[0]), out[1] = F(y[1]) + w * (y[0] - y[1]);
    };
    physis::dynamics::ContinuationOptions o;
    o.step = 1e-4, o.max_step = 1e-3, o.mu_min = -1e-3, o.mu_max = 0.05, o.max_points = 20000, o.tolerance = 1e-13;
    const auto B = physis::dynamics::continue_equilibria(f, physis::dynamics::State{1, 0}, 0.0, o);
    double fold = -1;
    for (const auto& b : B.bifurcations)
      if (b.kind == physis::dynamics::Bifurcation::Kind::fold) {
        fold = b.mu;
        break;
      }
    double lo = 0, hi = 2 * wc;
    const auto both_up = [&](double w) {
      const auto e = two_regions(k, xe, w, 1, 0, 20000, false, 0.1);
      return e[0] > 0.99 && e[1] > 0.99;
    };
    const bool brackets = !both_up(lo) && both_up(hi);
    for (int it = 0; brackets && it < 30; it++) {
      const double m = 0.5 * (lo + hi);
      (both_up(m) ? hi : lo) = m;
    }
    s.check("domino: with the pioneer free, the fold of the split state equals where the pair stops ending split (relative)", brackets ? (0.5 * (lo + hi) - fold) / fold : 1.0,
            1e-3);
    s.require("domino: a free pioneer needs a stronger coupling than κx_eff²/4 (by over 1%)", fold / wc - 1 > 0.01);
    std::printf("      w_crit = %.5f; pinned follower %.5f; with a free pioneer the fold is at w = %.6f (%.4f w_crit; bisection %.6f)\n", wc, pin[1], fold, fold / wc,
                0.5 * (lo + hi));
  }

  // 12. Description.
  s.require("describe: says it is a model with no material substrate", polar.describe().family == "language" && !polar.describe().limits.empty());
  return s.done();
}
