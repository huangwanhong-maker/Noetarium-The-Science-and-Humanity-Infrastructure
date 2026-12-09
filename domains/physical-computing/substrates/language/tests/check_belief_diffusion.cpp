// Checks of belief diffusion across a translation ridge and of the ridge's lock-in (belief_diffusion.hpp).
//
// - The engine's scheme, transcribed, gives EC12 Part B's printed numbers: the geodesic spans 2 and 3.5187981, the
//   crossed fractions 0.2316806 (flat) and 0.0132374 (κ = 14), their ratio 17.50.
// - The span L(κ) by adaptive quadrature agrees with the engine's 81-point trapezoid to 2.6e−9 and lies within the
//   theorem's bounds for κ from 0.1 to 10⁴ and σ from 0.1 to 0.5; the lower bound is tight as κ → 0 and the upper
//   as κ → ∞, slowly (its excess over the true one falls about as 1/√κ: 2.5% at 10⁴, 0.03% at 10⁸).
// - The chain's 1ᵀCΔ₀ vanishes column by column (the structural reason for conservation).
// - The conservative chain on physis's Hodge Laplacian keeps the Riemannian mass Σ C_i b_i to rounding while the
//   coordinate mass falls; its eigenvalues converge to (kπ/L)² at second order (error ratio 4 on halving Δx).
// - The fractions beyond 0 from the exact series (in arc length) and from the chain (an independent discretisation,
//   extrapolated by Richardson) agree; so do the series and the image sum of Gaussians in the flat case.
// - What the engine's 17.5 is made of: its numerator starts at x = 0.025, which the flat case alone moves by 0.012;
//   its scheme is 2.8% off at κ = 14 and 0.03% off when flat; and the fraction it reports is a coordinate one. The
//   Riemannian (invariant) attenuation is 6.22, the coordinate one from 0 is 14.74.
// - The chapter's erfc estimates are the free-space term alone: the reflection from the near end adds 0.041 (flat).
// - Mixing slows by (L/2)² exactly (μ₁ = (π/L)²); the homogenised diffusivity ⟨√g⟩⁻² sits in the Jensen chain
//   ⟨g⟩⁻¹ ≤ ⟨√g⟩⁻² ≤ ⟨g^{−1/2}⟩² ≤ ⟨g⁻¹⟩, and the chain's lowest eigenvalue is (π/2)²⟨√g⟩⁻².
// - The ridge's lock-in: physis's continuation in r finds the folds at θ± = (s ± √(s(s − 4)))/2 with r = r(θ±); in ũ
//   it finds the fold at ũ_c; the passage time by RK4 equals the quadrature; and passage·√δ tends to
//   π/√(θ_f |G''(θ_f)|/2) as δ → 0.

#include <physical_computing/language/belief_diffusion.hpp>

#include <calx/verification/check.hpp>
#include <physis/dynamics/continuation.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing::language;

namespace {

// Mass of N(μ, σ²) in [a, b].
double gauss_mass(double a, double b, double mu, double sigma) {
  const double k = 1 / (std::sqrt(2.0) * sigma);
  return 0.5 * (std::erf((b - mu) * k) - std::erf((a - mu) * k));
}

// Fraction in [sc, L] of the Neumann heat kernel on [0, L] from N(s0, σ²): the even 2L-periodic image sum.
double image_fraction(double s0, double sc, double L, double sigma) {
  double num = 0, den = 0;
  for (int m = -6; m <= 6; m++)
    for (double mu : {s0 + 2 * m * L, -s0 + 2 * m * L}) num += gauss_mass(sc, L, mu, sigma), den += gauss_mass(0, L, mu, sigma);
  return num / den;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double T = 0.3, x0 = -0.65, w = 0.12;

  // 1. The engine's numbers.
  const auto e0 = ec12_scheme(0), e14 = ec12_scheme(14);
  {
    double worst = 0;
    worst = std::max(worst, std::fabs(e0.geodesic - 2.0));
    worst = std::max(worst, std::fabs(e14.geodesic - 3.5187981176553675));
    worst = std::max(worst, std::fabs(e0.crossed - 0.23168060790321934));
    worst = std::max(worst, std::fabs(e14.crossed - 0.0132373883534846));
    worst = std::max(worst, std::fabs(e0.crossed / e14.crossed - 17.501987669) / 17.5);
    s.check("engine: the scheme transcribed reproduces EC12 Part B's spans, crossed fractions and their ratio", worst, 1e-9);
    std::printf("      crossed %.10f, %.10f; ratio %.6f; coordinate mass %.4f, Riemannian mass %.6f (kappa = 14)\n", e0.crossed, e14.crossed,
                e0.crossed / e14.crossed, e14.coordinate_mass_ratio, e14.riemannian_mass_ratio);
  }

  // 2. The span and its bounds.
  {
    const double L14 = geodesic_span({14, 0.25});
    s.check("span: L(14) by adaptive quadrature equals the engine's 81-point trapezoid to the trapezoid's error", L14 - 3.5187981176553675, 1e-8);
    std::printf("      L(14) = %.12f by quadrature; the engine's trapezoid 3.518798117655\n", L14);
    bool within = true;
    double tight_low = 1, tight_high = 1;
    for (double sigma : {0.1, 0.25, 0.5})
      for (double kappa : {0.1, 1.0, 14.0, 100.0, 1e4}) {
        const double L = geodesic_span({kappa, sigma}), lo = span_lower_bound(kappa, sigma), hi = span_upper_bound(kappa, sigma);
        within = within && lo <= L * (1 + 1e-12) && L <= hi * (1 + 1e-12);
      }
    // Tightness at the two ends, σ = 0.25: excess over 2 relative to the bound's.
    {
      const double k = 1e-4, L = geodesic_span({k, 0.25});
      tight_low = (span_lower_bound(k, 0.25) - 2) / (L - 2);
      const double K = 1e8, LK = geodesic_span({K, 0.25});
      tight_high = (span_upper_bound(K, 0.25) - 2) / (LK - 2);
      for (double kk : {1e2, 1e4, 1e6, 1e8})
        std::printf("      upper/true excess at kappa = %.0e: %.6f\n", kk, (span_upper_bound(kk, 0.25) - 2) / (geodesic_span({kk, 0.25}) - 2));
    }
    s.require("span: lower ≤ L(κ, σ) ≤ upper on 15 cases, κ from 0.1 to 1e4 and σ from 0.1 to 0.5", within);
    s.check("span: the lower bound is tight as κ → 0 and the upper as κ → ∞ (excess ratios − 1 at κ = 1e−4 and 1e8)",
            std::max(std::fabs(tight_low - 1), std::fabs(tight_high - 1)), 1e-3);
    std::printf("      excess ratios %.6f (lower, kappa = 1e-4), %.6f (upper, kappa = 1e8); at kappa = 14 the bounds give [%.4f, %.4f]\n", tight_low,
                tight_high, span_lower_bound(14, 0.25), span_upper_bound(14, 0.25));
  }

  // 3. The conservative chain: mass and spectrum.
  const Ridge r14{14, 0.25}, r0{0, 0.25};
  const ConservativeChain c401(r14, 401, x0, w), c801(r14, 801, x0, w);
  const RectifiedDiffusion d14(r14, x0, w), d0(r0, x0, w);
  {
    const auto b = c801.evolve(T);
    const double m0 = c801.riemannian_mass(c801.initial()), m = c801.riemannian_mass(b);
    double coord0 = 0, coord = 0;
    for (std::size_t i = 0; i < b.size(); i++) {
      const double cell = (i == 0 || i + 1 == b.size() ? 0.5 : 1.0) * 2.0 / 800;
      coord0 += cell * c801.initial()[i], coord += cell * b[i];
    }
    {
      // 1ᵀ C Δ₀ = 1ᵀ dᵀ G d = 0: the structural reason, column by column.
      const auto& H = c801.laplacian();
      double worst = 0, scale = 0;
      for (std::size_t j = 0; j < b.size(); j++) {
        double col = 0;
        for (std::size_t i = 0; i < b.size(); i++) col += H.weight[i] * H.laplacian(i, j), scale = std::max(scale, std::fabs(H.weight[i] * H.laplacian(i, j)));
        worst = std::max(worst, std::fabs(col));
      }
      s.check("chain: 1ᵀ C Δ₀ = 0 (each column's weighted sum over its largest term)", worst / scale, 1e-13);
    }
    s.check("chain: Σ C_i b_i is kept at t = 0.3 to the rounding of the eigenvectors, ε‖Δ₀‖/μ₁ (relative change)", (m - m0) / m0, 1e-9);
    s.check("chain: the coordinate mass falls as the exact solution's does (ratio at t = 0.3, chain against series)", coord / coord0 - d14.coordinate_mass_ratio(T), 1e-4);
    std::printf("      coordinate mass ratio: chain %.6f, series %.6f, engine %.6f\n", coord / coord0, d14.coordinate_mass_ratio(T), e14.coordinate_mass_ratio);
    double worst = 0;
    for (std::size_t k = 1; k <= 3; k++) {
      const double exact = d14.eigenvalue(k), e1 = c401.laplacian().values[k] - exact, e2 = c801.laplacian().values[k] - exact;
      worst = std::max(worst, std::fabs(e1 / e2 - 4));
      std::printf("      mu_%zu = %.8f; chain errors %.3e (N = 401), %.3e (N = 801)\n", k, exact, e1, e2);
    }
    s.check("chain: eigenvalues converge to (kπ/L)² at second order (error ratio − 4, k = 1, 2, 3)", worst, 0.1);
  }

  // 4. Fractions beyond 0: series against chain (Richardson) and against the image sum.
  const double flat = d0.coordinate_fraction_beyond(0, T), flat025 = d0.coordinate_fraction_beyond(0.025, T);
  const double coord14 = d14.coordinate_fraction_beyond(0, T), coord14_025 = d14.coordinate_fraction_beyond(0.025, T);
  const double riem14 = d14.riemannian_fraction_beyond(0, T);
  {
    const auto b1 = c401.evolve(T), b2 = c801.evolve(T);
    const double rc = (4 * c801.fraction_beyond_zero(b2, false) - c401.fraction_beyond_zero(b1, false)) / 3;
    const double rr = (4 * c801.fraction_beyond_zero(b2, true) - c401.fraction_beyond_zero(b1, true)) / 3;
    s.check("fractions: coordinate fraction beyond 0 at κ = 14, series against the chain (Richardson)", rc - coord14, 2e-6);
    s.check("fractions: Riemannian fraction beyond 0 at κ = 14, series against the chain (Richardson)", rr - riem14, 2e-6);
    const double sigma = std::sqrt(w * w / 2 + 2 * T);
    s.check("fractions: flat, the series against the Neumann image sum of Gaussians", flat - image_fraction(1 + x0, 1, 2, sigma), 1e-4);
    std::printf("      flat %.6f (from 0.025: %.6f); kappa = 14: coordinate %.6f (from 0.025: %.6f), Riemannian %.6f\n", flat, flat025, coord14, coord14_025,
                riem14);
  }

  // 5. What the engine's attenuation is made of.
  {
    const double scheme_flat = std::fabs(e0.crossed - flat025) / flat025, scheme14 = std::fabs(e14.crossed - coord14_025) / coord14_025;
    s.require("engine: its scheme is within 0.05% when flat and 2–4% off at κ = 14; the strip [0, 0.025] moves the flat fraction by more than 0.01",
              scheme_flat < 5e-4 && scheme14 > 0.02 && scheme14 < 0.04 && flat - flat025 > 0.01);
    std::printf("      attenuation: engine %.3f; exact coordinate from 0.025 %.3f; exact coordinate from 0 %.3f; Riemannian %.3f\n", e0.crossed / e14.crossed,
                flat025 / coord14_025, flat / coord14, flat / riem14);
    std::printf("      scheme errors %.4f%% (flat), %.2f%% (kappa = 14)\n", 100 * scheme_flat, 100 * scheme14);
  }

  // 6. The chapter's erfc estimates are the free-space term.
  {
    const double sigma = std::sqrt(w * w / 2 + 2 * T);
    const double free0 = 0.5 * std::erfc(-x0 / (std::sqrt(2.0) * sigma));  // flat: the distance from x0 to 0 is 0.65
    const double dist = arc_length(r14, x0, 0);
    const double sig14 = std::sqrt(w * w * r14.g(x0) / 2 + 2 * T);
    const double free14 = 0.5 * std::erfc(dist / (std::sqrt(2.0) * sig14));
    s.check("erfc: the chapter's estimates 0.2021 and 0.0353 are ½erfc(d/√(2(w²/2 + 2t))) with d in arc length",
            std::max(std::fabs(free0 - 0.2021), std::fabs(free14 - 0.0353)), 5e-5);
    const double images14 = image_fraction(d14.arc(x0), d14.arc(0), d14.span(), sig14);
    s.check("erfc: with the reflections, the image sum at κ = 14 meets the exact Riemannian fraction (relative)", (images14 - riem14) / riem14, 0.03);
    std::printf("      free-space %.4f, %.4f; with images %.4f, %.4f; exact (Riemannian) %.4f, %.4f\n", free0, free14, image_fraction(0.35, 1, 2, sigma), images14,
                flat, riem14);
  }

  // 7. Mixing and homogenisation.
  {
    const double ratio = d0.eigenvalue(1) / d14.eigenvalue(1), half = d14.span() / 2;
    s.check("mixing: μ₁(0)/μ₁(14) = (L/2)² and μ₁(0) = π²/4", std::max(std::fabs(ratio - half * half), std::fabs(d0.eigenvalue(1) - M_PI * M_PI / 4)), 1e-9);
    const auto mean = [&](auto f) { return calx::quadrature::integrate(f, -1.0, 1.0, 1e-14, 1e-13, 4000).value / 2; };
    const double g1 = mean([&](double x) { return r14.g(x); }), h1 = mean([&](double x) { return r14.root_g(x); });
    const double hm = mean([&](double x) { return 1 / r14.root_g(x); }), gm = mean([&](double x) { return 1 / r14.g(x); });
    const double Dhom = 1 / (h1 * h1);
    s.require("homogenisation: ⟨g⟩⁻¹ ≤ ⟨√g⟩⁻² ≤ ⟨g^{−1/2}⟩² ≤ ⟨g⁻¹⟩ for the ridge κ = 14", 1 / g1 <= Dhom && Dhom <= hm * hm && hm * hm <= gm);
    s.check("homogenisation: the chain's lowest eigenvalue (N = 801) is (π/2)² ⟨√g⟩⁻² (relative)", (c801.laplacian().values[1] - M_PI * M_PI / 4 * Dhom) / (M_PI * M_PI / 4 * Dhom), 2e-5);
    std::printf("      slow-down %.4f; <g>^-1 = %.4f <= D_hom = %.4f <= <g^-1/2>^2 = %.4f <= <g^-1> = %.4f\n", ratio, 1 / g1, Dhom, hm * hm, gm);
  }

  // 8. The ridge's folds by physis's continuation.
  {
    const double sv = 6;
    const auto th = JargonRidge::fold_thetas(sv);
    physis::dynamics::ContinuationOptions o;
    o.step = 0.01, o.max_step = 0.05, o.mu_min = 0.5, o.mu_max = 60, o.max_points = 20000;
    const auto f = [&](const physis::dynamics::State& x, double r, physis::dynamics::State& out) { out[0] = (sv - x[0]) - r * x[0] * std::exp(-x[0]); };
    const auto B = physis::dynamics::continue_equilibria(f, physis::dynamics::State{5.9}, 1.0, o);
    std::vector<physis::dynamics::Bifurcation> folds;
    for (const auto& b : B.bifurcations)
      if (b.kind == physis::dynamics::Bifurcation::Kind::fold) folds.push_back(b);
    double worst = 1;
    if (folds.size() == 2) {
      worst = 0;
      worst = std::max(worst, std::fabs(folds[0].x[0] - th[1]) + std::fabs(folds[0].mu - JargonRidge::coupling_at(sv, th[1])) / folds[0].mu);
      worst = std::max(worst, std::fabs(folds[1].x[0] - th[0]) + std::fabs(folds[1].mu - JargonRidge::coupling_at(sv, th[0])) / folds[1].mu);
      std::printf("      folds at (theta, r) = (%.6f, %.6f) and (%.6f, %.6f)\n", folds[0].x[0], folds[0].mu, folds[1].x[0], folds[1].mu);
    }
    s.check("ridge: continuation in r finds two folds, at θ± = (s ± √(s(s − 4)))/2 and r = (s − θ)e^θ/θ (s = 6)", worst, 1e-6);

    const JargonRidge J(sv, 20);
    const auto eq = J.equilibria();
    bool signs = eq.size() == 3;
    if (signs) {
      const auto slope = [&](double t) { return (J.rate(t + 1e-6) - J.rate(t - 1e-6)) / 2e-6; };
      signs = slope(eq[0]) < 0 && slope(eq[1]) > 0 && slope(eq[2]) < 0;
    }
    s.require("ridge: three equilibria at s = 6, r = 20, stable, unstable, stable", signs);
    const auto fu = J.fold();
    const auto gu = [&](const physis::dynamics::State& x, double u, physis::dynamics::State& out) { out[0] = J.rate(x[0], u); };
    physis::dynamics::ContinuationOptions ou;
    ou.step = 0.002, ou.max_step = 0.01, ou.mu_min = -0.5, ou.mu_max = 2, ou.max_points = 20000;
    const auto Bu = physis::dynamics::continue_equilibria(gu, physis::dynamics::State{eq[2]}, 0.0, ou);
    double uf = -1, tf = -1;
    for (const auto& b : Bu.bifurcations)
      if (b.kind == physis::dynamics::Bifurcation::Kind::fold) { uf = b.mu, tf = b.x[0]; break; }
    s.check("ridge: continuation in ũ meets the fold at ũ_c = max (s/θ − 1 − re^{−θ}) over [θ_sep, θ_trap]",
            std::fabs(uf - fu[0]) + std::fabs(tf - fu[1]) * 1e-3, 1e-7);
    std::printf("      equilibria %.6f, %.6f, %.6f; u_c = %.8f at theta_f = %.6f (continuation %.8f at %.6f)\n", eq[0], eq[1], eq[2], fu[0], fu[1], uf, tf);

    // 9. The passage time, two ways.
    const double u = fu[0] + 0.05, t_rk = J.passage_rk4(u, 1e-4), t_q = J.passage_quadrature(u);
    s.check("ridge: the passage time by RK4 to the crossing equals ∫ dθ/|F| (relative)", (t_rk - t_q) / t_q, 1e-7);

    // 10. The bottleneck.
    const double d1 = 1e-4, d2 = 1e-6;
    const double p1 = J.passage_quadrature(fu[0] + d1) * std::sqrt(d1), p2 = J.passage_quadrature(fu[0] + d2) * std::sqrt(d2);
    const double rich = (10 * p2 - p1) / 9, C = J.bottleneck_constant();
    s.check("ridge: passage·√δ → π/√(θ_f |G''(θ_f)|/2) (Richardson in √δ from δ = 1e−4 and 1e−6, relative)", (rich - C) / C, 1e-3);
    std::printf("      passage %.4f at u_c + 0.05; passage*sqrt(delta) %.6f, %.6f -> %.6f; constant %.6f\n", t_q, p1, p2, rich, C);
  }

  // 11. Descriptions.
  {
    const auto a = d14.describe(), b = JargonRidge(6, 20).describe();
    s.require("describe: both say they are models with no material substrate", a.family == "language" && b.family == "language" && !a.limits.empty() && !b.limits.empty());
  }
  return s.done();
}
