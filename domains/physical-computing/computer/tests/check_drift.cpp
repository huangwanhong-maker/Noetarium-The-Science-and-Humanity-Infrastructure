// Checks of substrates under drift (drift.hpp), against ch. 73 of *Emerging Computing for Climate Changes*
// (Huang 2026) and its suite EC16.
//
// 1. Survival without feedback. The birth–death chain (diffusion_survival) converges to the reflection principle's
//    exact survival of a drifted Brownian motion at second order (halving h divides the error by 3.5 to 4.5). ch. 73's
//    part 1 bound Φ((Δ − vT)/√(2DT)) holds for f = 0 (exactly, 0 violations on 60 cases) and on 15 of 16 cases with
//    f = Λe, Λ > 0 (chain, two walls), but it fails inside its hypothesis Λ ≥ 0: at Λ = 0.5, v = 0.2, D = 0.01, T = 30
//    the substrate's unstable point −v/Λ lies within tolerance, survival decays at rate ≈ Λ while the bound decays at
//    v²/(4D), and survival is 3.0·10⁻⁸ against the bound's 5.4·10⁻¹¹ (chains of 120 and 300 cells agree to 3 %).
//    With a self-restoring substrate (f = −e, outside the hypothesis) the bound is 7.8·10⁻⁴ against survival 0.9999.
//    The corollary's "fails with probability above 50 % before mid-life" is false: at v = 0.101 Δ/yr, T_life = 10 yr,
//    D = 10⁻³ Δ²/yr, survival at mid-life exceeds 0.999.
// 2. Survival with feedback. The chain's mean exit time equals the scale–speed quadrature (relative 10⁻³, second
//    order). ch. 73's Kramers floor exp(−κ₀ e^{−ΔU/D} T) holds at ΔU/D = 12.25, 4.9, 2.45 and fails at ΔU/D = 1 and
//    0.245; 1/(κ₀ e^{−ΔU/D}) is the asymptotic mean exit time from the well's centre, its relative error halving from
//    ΔU/D = 20 to 40 (the quadrature then integrating from the walls, without cancellation).
// 3. Delay (ch. 73's delay theorem). delay_margin() equals τ where physis's hopf_gain(Λ, τ) = −γ for Λ ≤ 0; for
//    Λ > 0 physis's characteristic root crosses the axis at τ_max (Re λ < 0 at 0.999 τ_max, > 0 at 1.001 τ_max) with
//    frequency √(γ² − Λ²); physis's DelayIntegrator decays at 0.9 τ_max and grows at 1.1 τ_max at the root's rate.
//    ch. 73's four ceilings (6.32 ms, 392.7 ms, 2.65 d, 0.393 yr) are reproduced; at the "GPU surrogate's" 6.5 ms the
//    loop is unstable, not on the boundary; Λ τ_max < 1 and τ_max falls with γ.
// 4. Thermal runaway. semenov_fold() equals the fold physis's continuation finds (and the second turning point the
//    closed form T_± = (Θ/2)(1 ± √(1 − 4T_a/Θ)) gives); no fold for Θ < 4 T_a; physis's integrator settles at
//    0.99 P₀* and runs away at 1.01 P₀*; Frank-Kamenetskii's relative error is 1/θ to first order. ch. 73's "10–20 %"
//    retention change of a junction at Δ E/k_B T₀ = 5–10 under +4 K is 6.8–14.1 %.
// 5. Fouling. The logistic closed form equals physis's Runge–Kutta solution; 0.84⁴ = 0.498 as ch. 73 prints;
//    the conductance at fouling_time() is g*; impulsive cleaning keeps it above g* at 0.98 t* and not at 1.02 t*.
// 6. Shocks. Poisson thinning exp(−ν p T) lies in the 99.9 % Wilson interval of 40,000 simulated histories.
// 7. Rate-induced tipping. For ẋ = (x + λ)² − 1, λ' = r, the trajectory tracks at r = 0.99 and tips at 1.01 and at
//    r = 2, where ch. 73's lemma (r_crit = γ w/|x*'| = 4) calls it safe and its guard R_lag ≥ 0.6 is silent;
//    translation_critical_rate() = 1. For a cubic with max g = 1.41 γ w the lemma's sufficiency fails too: at r = 1.2
//    (R_lag = 1.2 > 1) the trajectory tracks.
// 8. Compound failures. The linear programme over 2ⁿ atoms equals Fréchet–Hoeffding on 200 random instances; pairwise
//    joint failures narrow it and contain the truth; correlation_for_survival() reproduces a constructed law. ch. 73's
//    compound table is reproduced (independent, floor, ceiling, lift; the six-vector independent survival is 62.807 %,
//    printed 62.80); its "below 2.34 % on every disaster triad" holds for its four triads but not for all twenty (two
//    exceed it, the largest 2.98 %); the distribution-free lifts are 3.0–12.2×.
// 9. EC16's counts. Every count lies in the central 99 % binomial range at EC16's declared probabilities; the Wilson
//    intervals are reproduced to the printed 0.1 %, and the pooled z to 0.025 (V1 and V4 differ in the second
//    decimal); P(hybrid count ≤ unmitigated count) is below 10⁻³⁰ for every vector (binomial_not_greater against a
//    direct sum with tyche's binomial).
// 10. EC16 from ch. 73's model. In the neutral-drift limit ch. 73 assigns to V1 and V5 (Λ = 0) and at its stated
//    vT/Δ ≥ 1.2, open-loop survival is at most 0.2755 at any noise level (one wall; a grid scan and the chain agree),
//    below EC16's 39.0 % and 30.0 %.

#include <physical_computing/computer/drift.hpp>

#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physis/dynamics/continuation.hpp>
#include <physis/dynamics/delay.hpp>
#include <physis/dynamics/flows.hpp>

#include <tyche/probability/distributions.hpp>
#include <tyche/probability/proportions.hpp>
#include <tyche/testing/two_sample.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#include <string>
#include <vector>

using namespace physical_computing;
namespace pd = physis::dynamics;

namespace {

// The mean exit time from (a, b) of de = (−μ e + v) dt + √(2D) dW started at x0, by the scale and speed densities:
// T(x0) = ∫ G(x0, y) m(y) dy, G(x, y) = (S(x ∧ y) − S(a))(S(b) − S(x ∨ y))/(S(b) − S(a)), s' = e^{φ}, m = e^{−φ}/D,
// φ(y) = (μ y²/2 − v y)/D (generator D d² + b d = (1/m) d/dx (1/s') d/dx).
double exit_by_quadrature(double mu, double v, double a, double b, double d, double x0) {
  auto phi = [&](double y) { return (0.5 * mu * y * y - v * y) / d; };
  const double c = std::max(phi(a), phi(b));  // s' scaled by e^{−c}: no overflow, and S(b) − S(y) integrated from b, not subtracted
  auto ds = [&](double y) { return std::exp(phi(y) - c); };
  auto left = [&](double y) { return calx::quadrature::integrate(ds, a, y, 0.0, 1e-12).value; };
  auto right = [&](double y) { return calx::quadrature::integrate(ds, y, b, 0.0, 1e-12).value; };
  const double total = left(b), lx = left(x0), rx = right(x0);
  auto integrand = [&](double y) {
    const double g = y <= x0 ? left(y) * rx / total : lx * right(y) / total;
    return g * std::exp(c - phi(y)) / d;
  };
  const double r = v / mu;
  // split at the start and at the well's centre, where the integrand bends
  const double lo = std::min(x0, r), hi = std::max(x0, r);
  double sum = calx::quadrature::integrate(integrand, a, lo, 0.0, 1e-11).value + calx::quadrature::integrate(integrand, hi, b, 0.0, 1e-11).value;
  if (hi > lo) sum += calx::quadrature::integrate(integrand, lo, hi, 0.0, 1e-11).value;
  return sum;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  calx::random::Stream rng(20261210, 73, 1, 0);

  // ---- 1. Survival without feedback ----
  {
    const double a = 1, v = 0.3, D = 0.05, T = 2;
    const double exact = computer::drifted_brownian_survival(a, v, D, T);
    const double c1 = computer::diffusion_survival([&](double) { return v; }, D, -4, a, false, true, 0.0, T, 200).survival;
    const double c2 = computer::diffusion_survival([&](double) { return v; }, D, -4, a, false, true, 0.0, T, 400).survival;
    const double e1 = std::fabs(c1 - exact), e2 = std::fabs(c2 - exact);
    s.check("reflection principle: the chain (400 cells) equals the exact one-sided survival 0.8706…", e2, 2e-5);
    s.check("reflection principle: halving h divides the chain's error by 3.5–4.5 (second order)", e1 / e2 - 4.0, 0.5);

    int violations = 0;
    for (double vv : {0.05, 0.1, 0.2, 0.5, 1.0})
      for (double dd : {0.005, 0.05, 0.5})
        for (double tt : {0.5, 2.0, 5.0, 20.0})
          if (computer::drifted_brownian_survival(1, vv, dd, tt) > computer::terminal_probability(1, vv, dd, tt) + 1e-15) violations++;
    s.require("part 1, f = 0: the exact one-sided survival never exceeds Φ((Δ − vT)/√(2DT)) (60 cases)", violations == 0, std::to_string(violations) + " violations");

    int violations_lambda = 0;
    for (double lam : {0.1, 0.5})
      for (double vv : {0.05, 0.2})
        for (double dd : {0.01, 0.1})
          for (double tt : {5.0, 20.0}) {
            const auto c = computer::diffusion_survival([&](double e) { return lam * e + vv; }, dd, -1, 1, true, true, 0.0, tt, 120);
            if (c.survival > computer::terminal_probability(1, vv, dd, tt)) violations_lambda++;
          }
    s.require("part 1, f = Λe with Λ ∈ {0.1, 0.5}: the bound holds on 15 of 16 cases (two walls, chain)", violations_lambda == 1,
              std::to_string(violations_lambda) + " violation (Λ = 0.5, v = 0.2, D = 0.01, T = 20: 4.4e-6 against 1.05e-6)");
    auto unstable = [](std::size_t cells) { return computer::diffusion_survival([](double e) { return 0.5 * e + 0.2; }, 0.01, -1, 1, true, true, 0.0, 30.0, cells).survival; };
    const double u120 = unstable(120), u300 = unstable(300), bound30 = computer::terminal_probability(1, 0.2, 0.01, 30.0);
    s.require("part 1 fails within Λ ≥ 0: Λ = 0.5, v = 0.2, D = 0.01, T = 30 survives 3.0e-8 against the bound 5.4e-11 (chains of 120 and 300 cells within 3 %)",
              u300 > 100 * bound30 && std::fabs(u120 / u300 - 1) < 0.03, "survival " + std::to_string(u300 * 1e8) + "e-8, bound " + std::to_string(bound30 * 1e11) + "e-11");

    const auto restoring = computer::diffusion_survival([](double e) { return -e + 0.3; }, 0.02, -1, 1, true, true, 0.0, 10.0, 200);
    const double bound_restoring = computer::terminal_probability(1, 0.3, 0.02, 10.0);
    s.require("part 1 needs Λ ≥ 0: with f = −e, v = 0.3, D = 0.02, T = 10 survival 0.9999 against the bound 7.8e-4",
              restoring.survival > 0.999 && std::fabs(bound_restoring - 7.83e-4) < 1e-5,
              "survival " + std::to_string(restoring.survival) + ", bound " + std::to_string(bound_restoring));

    // the corollary: v > Δ/T_life, yet survival at mid-life is near 1 (two walls, chain)
    const auto mid = computer::diffusion_survival([](double) { return 0.101; }, 1e-3, -1, 1, true, true, 0.0, 5.0, 200);
    const double end_bound = computer::terminal_probability(1, 0.101, 1e-3, 10.0);
    s.require("corollary: at v = 0.101 > Δ/T_life, D = 1e-3, survival at mid-life exceeds 0.999 (its claim: below 0.5)",
              mid.survival > 0.999 && end_bound < 0.5, "mid-life survival " + std::to_string(mid.survival) + ", bound at T_life " + std::to_string(end_bound));
  }

  // ---- 2. Survival with feedback ----
  {
    const double mu = 1, v = 0.3, delta = 1;
    auto drift = [&](double e) { return -mu * e + v; };
    const double quad = exit_by_quadrature(mu, v, -delta, delta, 0.1, 0.0);
    const double m1 = computer::diffusion_survival(drift, 0.1, -delta, delta, true, true, 0.0, 1.0, 100).mean_exit;
    const double m2 = computer::diffusion_survival(drift, 0.1, -delta, delta, true, true, 0.0, 1.0, 200).mean_exit;
    s.check("closed loop: the chain's mean exit time equals the scale–speed quadrature (relative, 200 cells)", (m2 - quad) / quad, 1e-3);
    s.check("closed loop: halving h divides the mean-exit error by 3.5–4.5", (m1 - quad) / (m2 - quad) - 4.0, 0.5);

    const auto barrier = computer::calibration_barrier(mu, 0.0, v, delta);
    s.check("barrier ΔU = μ (Δ − r)²/2 = 0.245 at μ = 1, r = 0.3", barrier.barrier - 0.245, 1e-15);
    struct Case {
      double d, t;
      bool holds;
    };
    int wrong = 0;
    std::string detail;
    for (const Case c : {Case{0.02, 10, true}, Case{0.05, 10, true}, Case{0.1, 10, true}, Case{0.245, 10, false}, Case{1.0, 1, false}}) {
      const double surv = computer::diffusion_survival(drift, c.d, -delta, delta, true, true, 0.0, c.t, 200).survival;
      const double floor = std::exp(-computer::kramers_wall_rate(mu, barrier.barrier, c.d) * c.t);
      const bool holds = surv >= floor;
      if (holds != c.holds) wrong++;
      detail += " ΔU/D=" + std::to_string(barrier.barrier / c.d).substr(0, 5) + ": " + std::to_string(surv).substr(0, 7) + (holds ? " ≥ " : " < ") +
                std::to_string(floor).substr(0, 7) + ";";
    }
    s.require("ch. 73's Kramers floor holds at ΔU/D = 12.25, 4.9, 2.45 and fails at 1 and 0.245", wrong == 0, detail);

    auto deviation = [&](double ratio) {
      const double d = barrier.barrier / ratio;
      return exit_by_quadrature(mu, v, -delta, delta, d, v / mu) * computer::kramers_wall_rate(mu, barrier.barrier, d) - 1;
    };
    const double dev20 = deviation(20), dev40 = deviation(40);
    s.check("Kramers asymptotics: mean exit × κ₀e^{−ΔU/D} → 1, the error halving from ΔU/D = 20 to 40", dev40 / dev20 - 0.5, 0.1);
  }

  // ---- 3. Delay ----
  {
    double worst = 0;
    for (double lam : {-3.0, -1.0, -0.2, 0.0})
      for (double gam : {0.5, 4.0, 10.0}) {
        if (lam <= -gam) continue;
        const double tm = computer::delay_margin(lam, gam);
        worst = std::max(worst, std::fabs(pd::hopf_gain(lam, tm) + gam) / gam);
      }
    s.check("delay, Λ ≤ 0: physis's hopf_gain(Λ, τ_max) = −γ (relative)", worst, 1e-10);

    int wrong = 0;
    double worst_w = 0;
    for (double lam : {0.15, 0.5, 80.0})
      for (double ratio : {0.3, 0.4, 0.8}) {
        const double gam = lam / ratio, tm = computer::delay_margin(lam, gam), w = std::sqrt(gam * gam - lam * lam);
        const auto at = pd::characteristic_root(lam, -gam, tm, {0.0, w});
        const auto below = pd::characteristic_root(lam, -gam, tm * 0.999, at);
        const auto above = pd::characteristic_root(lam, -gam, tm * 1.001, at);
        worst_w = std::max({worst_w, std::fabs(at.imag() - w) / w, std::fabs(at.real()) / w});
        if (!(below.real() < 0 && above.real() > 0)) wrong++;
      }
    s.check("delay, Λ > 0: the root at τ_max is ±i√(γ² − Λ²) (physis's Newton, relative)", worst_w, 1e-9);
    s.require("delay, Λ > 0: Re λ < 0 at 0.999 τ_max and > 0 at 1.001 τ_max (9 cases)", wrong == 0);

    // DelayIntegrator: decay below τ_max and growth above, at the leading root's rate
    const double lam = 80, gam = 200, tm = computer::delay_margin(lam, gam);
    auto rate_of = [&](double tau) {
      auto f = [&](double, const pd::State& x, const pd::State& xd, pd::State& dx) { dx[0] = lam * x[0] - gam * xd[0]; };
      pd::DelayIntegrator<decltype(f)> run(f, 1, tau, 400, pd::constant_history({1.0}));
      run.advance(40 * tau);
      double m1 = 0, m2 = 0;
      for (int k = 0; k < 4000; k++) {
        run.step();
        m1 = std::max(m1, std::fabs(run.state()[0]));
      }
      for (int k = 0; k < 4000; k++) {
        run.step();
        m2 = std::max(m2, std::fabs(run.state()[0]));
      }
      return std::log(m2 / m1) / (10 * tau);
    };
    const double w = std::sqrt(gam * gam - lam * lam);
    const auto r_lo = pd::characteristic_root(lam, -gam, 0.9 * tm, {0.0, w}), r_hi = pd::characteristic_root(lam, -gam, 1.1 * tm, {0.0, w});
    const double g_lo = rate_of(0.9 * tm), g_hi = rate_of(1.1 * tm);
    s.require("delay: DelayIntegrator decays at 0.9 τ_max and grows at 1.1 τ_max (Λ = 80, γ = 200 s⁻¹)", g_lo < 0 && g_hi > 0,
              "rates " + std::to_string(g_lo) + ", " + std::to_string(g_hi) + " s⁻¹");
    s.check("delay: the simulated rates equal the characteristic roots' real parts (relative to ω)", std::max(std::fabs(g_lo - r_lo.real()), std::fabs(g_hi - r_hi.real())) / w, 0.02);

    // ch. 73's examples
    s.check("ceiling: Λ = 80, γ = 200 s⁻¹ gives 6.32 ms (ch. 73)", computer::delay_margin(80, 200) * 1e3 - 6.32, 0.005, "ms");
    s.check("ceiling: Λ = 0, γ = 4 s⁻¹ gives 392.7 ms (ch. 73)", computer::delay_margin(0, 4) * 1e3 - 392.7, 0.05, "ms");
    s.check("ceiling: Λ = 0.15, γ = 0.5 d⁻¹ gives 2.65 d (ch. 73)", computer::delay_margin(0.15, 0.5) - 2.65, 0.005, "d");
    s.check("ceiling: Λ = 0, γ = 4 yr⁻¹ gives 0.393 yr (ch. 73)", computer::delay_margin(0, 4) - 0.393, 0.0005, "yr");
    const auto gpu = pd::characteristic_root(80, -200, 6.5e-3, {0.0, w});
    s.require("the GPU surrogate at 6.5 ms is past the ceiling (Re λ > 0), not on it (ch. 73: \"on the boundary\")", gpu.real() > 0,
              "Re λ = " + std::to_string(gpu.real()) + " s⁻¹, e-folding " + std::to_string(1e3 / gpu.real()) + " ms");

    bool product_below_one = true, decreasing = true;
    for (double lam2 : {-0.5, 0.0, 0.3, 0.9}) {
      double prev = std::numeric_limits<double>::infinity();
      for (double gam2 = std::max(lam2, 0.0) + 0.01; gam2 < 20; gam2 *= 1.1) {
        if (lam2 <= -gam2) continue;
        const double tm2 = computer::delay_margin(lam2, gam2);
        if (lam2 > 0 && !(lam2 * tm2 < 1)) product_below_one = false;
        if (!(tm2 < prev)) decreasing = false;
        prev = tm2;
      }
    }
    s.require("Λ τ_max < 1 for Λ > 0, and τ_max strictly decreasing in γ (ch. 73's step 3)", product_below_one && decreasing);
  }

  // ---- 4. Thermal runaway ----
  {
    const double theta = 20;  // Θ/T_a; x = T/T_a, μ = P₀ e^{−Θ/T_a}/(G T_a), time in C/G
    auto f = [&](const pd::State& x, double mu, pd::State& out) { out.assign(1, mu * std::exp(theta * (1 - 1 / x[0])) - (x[0] - 1)); };
    pd::ContinuationOptions o;
    o.step = 1e-4;
    o.max_step = 0.05;
    o.mu_min = 0;
    o.mu_max = 0.05;
    o.max_points = 1500;
    o.tolerance = 1e-13;
    const auto branch = pd::continue_equilibria(f, pd::State{1.0001}, 1e-4, o);
    std::vector<pd::Bifurcation> folds;
    for (const auto& b : branch.bifurcations)
      if (b.kind == pd::Bifurcation::Kind::fold) folds.push_back(b);
    const double ta = 300, g = 0.5;
    const auto fold = computer::semenov_fold(theta * ta, ta, g);
    const double mu_star = fold.critical_power / (g * ta * std::exp(theta));
    const double x_hi = 0.5 * theta * (1 + std::sqrt(1 - 4 / theta)), mu_hi = (x_hi - 1) * std::exp(-theta * (1 - 1 / x_hi));
    s.require("runaway: continuation finds two folds (the ignition and extinction points)", folds.size() >= 2, std::to_string(folds.size()) + " folds");
    if (folds.size() >= 2) {
      s.check("runaway: semenov_fold()'s T*/T_a equals the continuation's fold", folds[0].x[0] - fold.temperature / ta, 1e-6);
      s.check("runaway: semenov_fold()'s P₀* equals the continuation's fold (relative)", folds[0].mu / mu_star - 1, 1e-7);
      s.check("runaway: the second fold is at T_+ = (Θ/2)(1 + √(1 − 4T_a/Θ)) (relative in μ)", folds[1].mu / mu_hi - 1, 1e-5);
    }
    auto f_low = [&](const pd::State& x, double mu, pd::State& out) { out.assign(1, mu * std::exp(3.5 * (1 - 1 / x[0])) - (x[0] - 1)); };
    pd::ContinuationOptions o2 = o;
    o2.mu_max = 10;
    const auto mono = pd::continue_equilibria(f_low, pd::State{1.0001}, 1e-4, o2);
    s.require("runaway: for Θ = 3.5 T_a no fold, by the closed form and by continuation", !computer::semenov_fold(3.5 * ta, ta, g).exists && mono.bifurcations.empty());

    auto settle = [&](double mu) {
      pd::State x{1.0};
      auto rhs = [&](double, const pd::State& y, pd::State& dy) { dy[0] = mu * std::exp(theta * (1 - 1 / y[0])) - (y[0] - 1); };
      for (int k = 0; k < 400; k++) {
        pd::integrate(rhs, k, k + 1, x, 0.01);
        if (x[0] > 2) return x[0];
      }
      return x[0];
    };
    const double x_below = settle(0.99 * mu_star), x_above = settle(1.01 * mu_star);
    s.require("runaway: physis's integrator settles below T* at 0.99 P₀* and runs past 2 T_a at 1.01 P₀*", x_below < fold.temperature / ta && x_above > 2,
              "T/T_a = " + std::to_string(x_below) + " and " + std::to_string(x_above));
    const double err80 = computer::semenov_fold(80 * ta, ta, g).critical_power / computer::semenov_fold(80 * ta, ta, g).frank_kamenetskii - 1;
    const double err40 = computer::semenov_fold(40 * ta, ta, g).critical_power / computer::semenov_fold(40 * ta, ta, g).frank_kamenetskii - 1;
    s.check("Frank-Kamenetskii's relative error is 1/θ to first order: θ·err → 1 (θ = 40, 80)", std::max(std::fabs(40 * err40 - 1), std::fabs(80 * err80 - 1) * 2), 0.08);
    const double lo = computer::arrhenius_retention_ratio(5, 300, 4) - 1, hi = computer::arrhenius_retention_ratio(10, 300, 4) - 1;
    s.require("retention under +4 K at ΔE/k_B T₀ = 5–10 changes by 6.8–14.1 % (ch. 73: 10–20 %)", std::fabs(lo - 0.0680) < 5e-4 && std::fabs(hi - 0.1406) < 5e-4,
              std::to_string(100 * lo) + " % to " + std::to_string(100 * hi) + " %");
  }

  // ---- 5. Fouling ----
  {
    const double b0 = 0.001, bmax = 0.5, r = 0.15, r0 = 1.0;  // declared film (radius units) and ch. 73's r_b = 0.15 d⁻¹
    pd::State b{b0};
    double worst = 0;
    pd::integrate([&](double, const pd::State& y, pd::State& dy) { dy[0] = r * y[0] * (1 - y[0] / bmax); }, 0, 60, b, 0.01,
                  [&](double t, const pd::State& y) { worst = std::max(worst, std::fabs(y[0] / computer::logistic_thickness(b0, bmax, r, t) - 1)); });
    s.check("fouling: the logistic closed form equals physis's Runge–Kutta solution (relative, 60 d)", worst, 1e-9);
    s.check("fouling: 0.84⁴ = 0.498 (ch. 73)", computer::poiseuille_fraction(0.16, 1.0) - 0.498, 5e-4);
    double worst_g = 0;
    for (double gs : {0.5, 0.9}) {
      const double ts = computer::fouling_time(b0, bmax, r, r0, gs);
      worst_g = std::max(worst_g, std::fabs(computer::poiseuille_fraction(computer::logistic_thickness(b0, bmax, r, ts), r0) - gs));
    }
    s.check("fouling: the conductance at fouling_time() is g* (g* = 0.5, 0.9)", worst_g, 1e-12);
    const double ts = computer::fouling_time(b0, bmax, r, r0, 0.9);
    auto min_conductance = [&](double interval) {
      double least = 1;
      for (int cycle = 0; cycle < 5; cycle++) {
        pd::State y{b0};
        pd::integrate([&](double, const pd::State& z, pd::State& dz) { dz[0] = r * z[0] * (1 - z[0] / bmax); }, 0, interval, y, interval / 2000,
                      [&](double, const pd::State& z) { least = std::min(least, computer::poiseuille_fraction(z[0], r0)); });
      }
      return least;
    };
    s.require("fouling: cleaning every 0.98 t* keeps the conductance above 0.9, every 1.02 t* does not", min_conductance(0.98 * ts) > 0.9 && min_conductance(1.02 * ts) < 0.9,
              "t* = " + std::to_string(ts) + " d for the declared film");
    s.require("fouling: b/r₀ < 0.02 keeps the loss below 10 % (ch. 73); the 10 % threshold is b/r₀ = 1 − 0.9^{1/4} = 0.0260",
              computer::poiseuille_fraction(0.02, 1) > 0.9 && std::fabs(computer::poiseuille_fraction(1 - std::pow(0.9, 0.25), 1) - 0.9) < 1e-14);
  }

  // ---- 6. Shocks ----
  {
    const double nu = 3, p = 0.2, T = 2;
    const std::int64_t n = 40000;
    std::int64_t alive = 0;
    for (std::int64_t i = 0; i < n; i++) {
      double t = rng.exponential() / nu;
      bool dead = false;
      while (t < T && !dead) {
        if (rng.uniform() < p) dead = true;
        t += rng.exponential() / nu;
      }
      if (!dead) alive++;
    }
    const auto ci = tyche::probability::wilson_interval(alive, n, 0.999);
    const double exact = computer::thinned_poisson_survival(nu, p, T);
    s.require("shocks: exp(−ν p T) = 0.3012 lies in the 99.9 % Wilson interval of 40,000 simulated histories", exact >= ci.first && exact <= ci.second,
              std::to_string(ci.first) + " to " + std::to_string(ci.second));
  }

  // ---- 7. Rate-induced tipping ----
  {
    auto tips = [](double rate) {
      // ẋ = (x + λ)² − 1, λ = r t, from the stable point x = −1; tipped once x + λ passes the threshold 1
      pd::State x{-1.0};
      auto rhs = [&](double t, const pd::State& y, pd::State& dy) { dy[0] = (y[0] + rate * t) * (y[0] + rate * t) - 1; };
      for (int k = 0; k < 400; k++) {
        pd::integrate(rhs, 0.5 * k, 0.5 * (k + 1), x, 1e-3);
        if (x[0] + rate * 0.5 * (k + 1) > 1.5) return true;
      }
      return false;
    };
    auto g = [](double y) { return y * y - 2 * y; };  // comoving: y = x − x*(λ), x* = −λ − 1
    const double exact = computer::translation_critical_rate(g, 0, 2, -1), lemma = computer::lemma_critical_rate(-1, 2, 2);
    s.check("R-tipping: translation_critical_rate() = 1 for the normal form", exact - 1, 1e-9);
    s.check("R-tipping: ch. 73's lemma gives γ w/|x*'| = 4", lemma - 4, 1e-15);
    s.require("R-tipping: the normal form tracks at r = 0.99 and tips at r = 1.01", !tips(0.99) && tips(1.01));
    s.require("R-tipping: at r = 2 it tips, though the lemma calls it safe (R_lag = 0.5 < 1) and the guard R_lag ≥ 0.6 stays silent",
              tips(2.0) && computer::rate_lag_ratio(2.0, -1, 2, 2) < 0.6);

    // a cubic whose |g| exceeds the linear extrapolation: g(y) = −y(1 + y)(1 − 8y), basin [−1, 0], γ = 1, x*' = 1
    auto gc = [](double y) { return -y * (1 + y) * (1 - 8 * y); };
    const double exact_c = computer::translation_critical_rate(gc, 0, -1, 1);
    auto tips_c = [&](double rate) {
      pd::State y{0.0};
      auto rhs = [&](double, const pd::State& z, pd::State& dz) { dz[0] = gc(z[0]) - rate; };
      for (int k = 0; k < 200; k++) {
        pd::integrate(rhs, 0.5 * k, 0.5 * (k + 1), y, 1e-3);
        if (y[0] < -1.5) return true;
      }
      return false;
    };
    s.check("R-tipping, cubic: max g over the basin = 1.4105 (a fine scan)", exact_c - 1.41055, 1e-4);
    s.require("R-tipping, cubic: at r = 1.2 (R_lag = 1.2 > 1, the lemma: exit) it tracks; at 1.05 × the exact rate it tips",
              !tips_c(1.2) && tips_c(1.05 * exact_c) && !tips_c(0.95 * exact_c));
  }

  // ---- 8. Compound failures ----
  {
    int wrong = 0;
    for (int trial = 0; trial < 200; trial++) {
      const std::size_t n = 2 + static_cast<std::size_t>(rng.uniform() * 5);
      std::vector<double> q(n);
      for (auto& x : q) x = rng.uniform() < 0.3 ? 0.5 * rng.uniform() : rng.uniform();
      const auto fh = computer::frechet_bounds(q);
      const auto lp = computer::joint_survival_bounds(q);
      if (!lp.feasible || std::fabs(lp.lower - fh.lower) > 1e-9 || std::fabs(lp.upper - fh.upper) > 1e-9) wrong++;
    }
    s.require("compound: the linear programme over 2ⁿ atoms equals Fréchet–Hoeffding (200 instances, n = 2–6)", wrong == 0, std::to_string(wrong) + " differ");

    int narrower = 0, contained = 0;
    for (int trial = 0; trial < 100; trial++) {
      std::vector<double> atom(8);
      double sum = 0;
      for (auto& x : atom) sum += (x = rng.exponential());
      for (auto& x : atom) x /= sum;
      std::vector<double> q(3, 0.0);
      std::vector<std::vector<double>> pair(3, std::vector<double>(3, std::nan("")));
      for (std::size_t w = 0; w < 8; w++)
        for (std::size_t i = 0; i < 3; i++) {
          if (w >> i & 1u) q[i] += atom[w];
          for (std::size_t j = i + 1; j < 3; j++)
            if ((w >> i & 1u) && (w >> j & 1u)) pair[i][j] = (std::isnan(pair[i][j]) ? 0.0 : pair[i][j]) + atom[w];
        }
      for (std::size_t i = 0; i < 3; i++)
        for (std::size_t j = i + 1; j < 3; j++)
          if (std::isnan(pair[i][j])) pair[i][j] = 0;
      const auto fh = computer::frechet_bounds(q);
      const auto jb = computer::joint_survival_bounds(q, pair);
      if (jb.feasible && jb.lower >= fh.lower - 1e-9 && jb.upper <= fh.upper + 1e-9 && (jb.upper - jb.lower) < (fh.upper - fh.lower) - 1e-6) narrower++;
      if (jb.feasible && atom[0] >= jb.lower - 1e-9 && atom[0] <= jb.upper + 1e-9) contained++;
    }
    s.require("compound: with pairwise joint failures the bounds narrow and contain the true P(all survive) (100 random laws)", narrower == 100 && contained == 100,
              std::to_string(narrower) + " narrower, " + std::to_string(contained) + " contain");

    const double q1 = 0.015, q2 = 0.095, target = 0.89;
    const double rho = computer::correlation_for_survival(q1, q2, target);
    const double both_fail = q1 * q2 + rho * std::sqrt(q1 * (1 - q1) * q2 * (1 - q2));
    const auto pinned = computer::joint_survival_bounds({q1, q2}, {{0, both_fail}, {0, 0}});
    s.check("compound: correlation_for_survival() builds the law whose P(both survive) is the target (LP pins it)", std::max(std::fabs(pinned.lower - target), std::fabs(pinned.upper - target)), 1e-9);
    s.check("compound: V1 + V5 (hybrid) reaches its Fréchet floor at a failure correlation of −0.040", rho + 0.0398, 5e-4);

    // ch. 73's compound table, from EC16's counts
    const std::vector<double> su{78 / 200.0, 47 / 200.0, 13 / 200.0, 51 / 200.0, 60 / 200.0, 33 / 200.0};
    const std::vector<double> sh{197 / 200.0, 186 / 200.0, 181 / 200.0, 185 / 200.0, 181 / 200.0, 181 / 200.0};
    struct Row {
      std::vector<int> v;
      double unm_ind, hyb_ind, hyb_floor, hyb_ceiling, lift;
    };
    const std::vector<Row> table{{{1, 2, 5}, 0.25, 76.17, 74.00, 90.50, 302.3}, {{0, 2, 5}, 0.42, 80.67, 79.50, 90.50, 192.9}, {{0, 1, 3}, 2.34, 84.73, 84.00, 92.50, 36.3},
                                 {{0, 4}, 11.70, 89.14, 89.00, 90.50, 7.6},      {{2, 4, 5}, 0.32, 74.12, 71.50, 90.50, 230.4}, {{0, 1, 2, 3, 4, 5}, 0.0075, 62.80, 55.50, 90.50, 8353}};
    double worst_rel = 0, least_lift = 1e9, most_lift = 0;
    for (const auto& row : table) {
      std::vector<double> qu, qh;
      for (int i : row.v) qu.push_back(1 - su[static_cast<std::size_t>(i)]), qh.push_back(1 - sh[static_cast<std::size_t>(i)]);
      const auto bu = computer::frechet_bounds(qu), bh = computer::frechet_bounds(qh);
      // each printed figure to half a unit of its last printed digit; a lift also to 10⁻⁴ relative, since ch. 73 divides
      // products it rounded to four figures (7.519·10⁻⁵ for the six vectors, whose lift 8,352.5 it prints 8,353)
      auto off = [](double got, double printed, double half) { return std::fabs(got - printed) / half; };
      const double unm_half = row.unm_ind < 0.01 ? 0.00005 : 0.005;
      const bool six = row.v.size() == 6;  // its independent hybrid survival 62.807 % is printed 62.80, checked apart
      worst_rel = std::max({worst_rel, off(100 * bu.independent, row.unm_ind, unm_half), six ? 0.0 : off(100 * bh.independent, row.hyb_ind, 0.005), off(100 * bh.lower, row.hyb_floor, 0.005),
                            off(100 * bh.upper, row.hyb_ceiling, 0.005), off(bh.independent / bu.independent, row.lift, std::max(row.lift < 100 ? 0.05 : 0.5, 1e-4 * row.lift)), bu.lower > 0 ? 9.0 : 0.0});
      least_lift = std::min(least_lift, bh.lower / bu.upper);
      most_lift = std::max(most_lift, bh.lower / bu.upper);
    }
    s.check("compound: ch. 73's table (independent, FH floor 0 unmitigated, hybrid floor and ceiling, lift) to its printed rounding (in half-units)", worst_rel, 1.0);
    double six_hyb = 1;
    for (double x : sh) six_hyb *= x;
    s.check("compound: the six-vector independent hybrid survival is 62.807 % (printed 62.80, a truncation)", 100 * six_hyb - 62.807, 5e-4, "pp");
    s.require("compound: the distribution-free lift (hybrid floor over unmitigated ceiling) is 3.0–12.2×, not 7.6–8,353×",
              std::fabs(least_lift - 2.967) < 0.005 && std::fabs(most_lift - 12.23) < 0.01, std::to_string(least_lift) + " to " + std::to_string(most_lift));
    int above = 0;
    double largest = 0;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++)
        for (int k = j + 1; k < 6; k++) {
          const double p = su[static_cast<std::size_t>(i)] * su[static_cast<std::size_t>(j)] * su[static_cast<std::size_t>(k)];
          largest = std::max(largest, p);
          if (p >= 0.0234) above++;
        }
    s.require("compound: \"below 2.34 % on every disaster triad\" fails over all 20 triads (2 exceed it; largest 2.98 %, V1+V4+V5)", above == 2 && std::fabs(largest - 0.029835) < 1e-6,
              std::to_string(above) + " triads, largest " + std::to_string(100 * largest) + " %");
  }

  // ---- 9. EC16's counts ----
  {
    const std::vector<std::int64_t> ku{78, 47, 13, 51, 60, 33}, kh{197, 186, 181, 185, 181, 181};
    const std::vector<double> pu{0.58, 0.74, 0.89, 0.81, 0.67, 0.78}, ph{0.045, 0.085, 0.060, 0.055, 0.090, 0.115};  // EC16's declared failure probabilities
    int outside = 0;
    for (std::size_t i = 0; i < 6; i++)
      for (int side = 0; side < 2; side++) {
        const tyche::probability::Binomial bin{200, 1 - (side ? ph[i] : pu[i])};
        std::int64_t lo = 0, hi = 200;
        while (bin.cdf(lo) <= 0.005) lo++;
        while (hi > 0 && bin.cdf(hi - 1) >= 0.995) hi--;
        const std::int64_t k = side ? kh[i] : ku[i];
        if (k < lo || k > hi) outside++;
      }
    s.require("EC16: all twelve counts lie in the central 99 % binomial ranges at the declared probabilities", outside == 0, std::to_string(outside) + " outside");

    const std::vector<std::pair<double, double>> wilson{{95.7, 99.5}, {88.6, 95.8}, {85.6, 93.8}, {88.0, 95.4}, {85.6, 93.8}, {85.6, 93.8}};
    const std::vector<double> z_printed{12.86, 14.09, 16.81, 13.63, 12.36, 14.84};
    double worst_w = 0, worst_z = 0;
    for (std::size_t i = 0; i < 6; i++) {
      const auto ci = tyche::probability::wilson_interval(kh[i], 200, 0.95);
      worst_w = std::max({worst_w, std::fabs(100 * ci.first - wilson[i].first), std::fabs(100 * ci.second - wilson[i].second)});
      const auto cmp = tyche::testing::share_difference(static_cast<double>(kh[i]), 200, static_cast<double>(ku[i]), 200);
      worst_z = std::max(worst_z, std::fabs(std::fabs(cmp.statistic) - z_printed[i]));
    }
    s.check("EC16: the hybrid 95 % Wilson intervals as printed (percentage points)", worst_w, 0.05 + 1e-9, "pp");
    s.check("EC16: the pooled two-proportion z as printed (V1 12.84 against 12.86, V4 13.62 against 13.63)", worst_z, 0.025);

    double largest = 0, worst_direct = 0;
    for (std::size_t i = 0; i < 6; i++) largest = std::max(largest, computer::binomial_not_greater(200, 1 - pu[i], 200, 1 - ph[i]));
    for (const auto& c : std::vector<std::array<double, 4>>{{20, 0.3, 20, 0.5}, {30, 0.6, 25, 0.4}, {12, 0.9, 40, 0.2}}) {
      const tyche::probability::Binomial x{static_cast<std::int64_t>(c[0]), c[1]}, y{static_cast<std::int64_t>(c[2]), c[3]};
      double direct = 0;
      for (std::int64_t a = 0; a <= x.n; a++) direct += x.pmf(a) * y.cdf(a);
      worst_direct = std::max(worst_direct, std::fabs(computer::binomial_not_greater(x.n, x.p, y.n, y.p) / direct - 1));
    }
    s.check("binomial_not_greater() equals Σ P(X = x) P(Y ≤ x) with tyche's binomial (relative)", worst_direct, 1e-10);
    s.require("EC16: P(hybrid count ≤ unmitigated count) < 1e-30 for every vector: its \"dominance\" was fixed by the declared p", largest < 1e-30,
              "largest " + std::to_string(largest));
  }

  // ---- 10. EC16 from ch. 73's model ----
  {
    // one wall at Δ = 1, T = 1, v = κ = vT/Δ; the noise s = √(2DT)/Δ free
    auto surv = [](double kappa, double sigma) { return computer::drifted_brownian_survival(1, kappa, 0.5 * sigma * sigma, 1); };
    const auto best = calx::optimisation::brent_minimise([&](double sg) { return -surv(1.2, sg); }, 0.05, 20, 1e-10);
    double scan = 0;
    for (int i = 1; i <= 4000; i++) scan = std::max(scan, surv(1.2, 0.005 * i));
    const double sg = best.x;
    const auto chain = computer::diffusion_survival([](double) { return 1.2; }, 0.5 * sg * sg, -8, 1, false, true, 0.0, 1.0, 240);
    s.check("EC16 model: max open-loop survival at vT/Δ = 1.2 is 0.2755 (Brent), equal to a fine scan", std::max(std::fabs(-best.f - 0.27549), std::fabs(scan + best.f)), 2e-5);
    s.check("EC16 model: the chain confirms the maximum (240 cells, far reflecting wall)", chain.survival + best.f, 2e-3);
    bool decreasing = true;
    double prev = -best.f;
    for (double kappa : {1.5, 2.0, 3.0}) {
      const double m = -calx::optimisation::brent_minimise([&](double x) { return -surv(kappa, x); }, 0.05, 30, 1e-10).f;
      if (!(m < prev)) decreasing = false;
      prev = m;
    }
    s.require("EC16 model: V1's 39.0 % and V5's 30.0 % (Λ = 0 by ch. 73) exceed the most any noise allows at vT/Δ ∈ [1.2, 3.0]", -best.f < 0.30 && decreasing,
              "maximum " + std::to_string(-best.f) + " at s = " + std::to_string(sg) + ", falling to " + std::to_string(prev) + " at vT/Δ = 3");
  }

  return s.done();
}
