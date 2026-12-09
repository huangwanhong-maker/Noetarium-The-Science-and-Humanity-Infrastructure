// Checks of the hydrogel latch (include/physical_computing/soft_matter/hydrogel.hpp).
//
// - The monograph's example (φ₀ = 0.08, ν₀ = 0.002, f = 0.006, χ = 0.9): its three equilibria and their slopes to
//   the four decimals it prints (roots: half a unit of the last; slopes: one unit, since it truncates), and their
//   stability.
// - The critical point from h(φ) = (f + ν₀/2)/φ₀: both ∂μ̃/∂φ and ∂²μ̃/∂φ² vanish there (1e−10); below χ_c there is no
//   spinodal band about φ_c.
// - Near χ_c (δ = 1e−6): the spinodal band's half-width against √(2δ/χ_s'') (1e−3 relative: the next order in δ);
//   the hysteresis width's exponent 3/2 from δ and 4δ (2e−3).
// - The bulk modulus at the swollen equilibrium vanishes as the square root of the distance to the fold (exponent
//   within 1e−2 from two distances).
// - Diffusive uptake of a clamped slab and of a sphere against the series (Crank–Nicolson with D Δt/h² = 1; limits
//   set by the grid's O(h²) error at h = 1/200, the error ratio within 0.1 of 4 when h is halved; the time step's
//   error is far smaller), and their slowest rates.
// - The monograph's τ table for D = 2.5e−11 m²/s reproduced to its three digits.
// - The free sphere: x₁ = π without shear; the finite-volume operator's slowest eigenvalue against x₁² of (2)
//   (converging as h is halved); the rate 15K/(ζa²) as K → 0.
#include <physical_computing/soft_matter/hydrogel.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

using namespace physical_computing::soft_matter;

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi;

  // 1. The monograph's example.
  FloryRehnerGel gel;  // φ₀ = 0.08, ν₀ = 0.002, f = 0.006, χ = 0.9
  {
    const auto eq = gel.equilibria(0);
    std::printf("  equilibria at chi = 0.9:");
    for (double p : eq) std::printf(" %.6f (slope %+.5f)", p, gel.dmu(p));
    std::printf("\n");
    s.require("three equilibria", eq.size() == 3);
    if (eq.size() == 3) {
      const double quoted[3] = {0.0134, 0.2616, 0.4325}, slopes[3] = {-0.0495, 0.0329, -0.0684};
      double worst = 0, worst_slope = 0;
      for (int i = 0; i < 3; i++) worst = std::max(worst, std::abs(eq[i] - quoted[i])), worst_slope = std::max(worst_slope, std::abs(gel.dmu(eq[i]) - slopes[i]));
      s.check("the monograph's roots 0.0134, 0.2616, 0.4325", worst, 5e-5);
      s.check("and their slopes −0.0495, +0.0329, −0.0684 (truncated, not rounded: −0.06846 is printed −0.0684)", worst_slope, 1e-4);
      s.require("swollen and collapsed stable, the middle one not", gel.stable(eq[0]) && !gel.stable(eq[1]) && gel.stable(eq[2]));
      std::printf("  swelling ratio phi0/phi: swollen %.3f, collapsed %.3f\n", gel.phi0 / eq[0], gel.phi0 / eq[2]);
    }
  }

  // 2. The critical point.
  const auto crit = gel.critical();
  s.require("a critical point exists for the example's network", crit.has_value());
  if (!crit) return s.done();
  {
    FloryRehnerGel at = gel;
    at.chi = crit->chi;
    std::printf("  critical point phi_c = %.6f, chi_c = %.6f; local maximum of chi_s at phi = %.3e, chi = %.4f\n", crit->phi, crit->chi, crit->phi_max, crit->chi_max);
    s.check("∂μ̃/∂φ = 0 at (φ_c, χ_c)", at.dmu(crit->phi), 1e-10);
    s.check("∂²μ̃/∂φ² = 0 at (φ_c, χ_c)", at.d2mu(crit->phi), 1e-10);
    FloryRehnerGel below = gel;
    below.chi = crit->chi - 0.01;
    s.require("below χ_c no spinodal band about φ_c", !below.spinodal_band().has_value());
  }

  // 3. Near χ_c: the band's half-width and the hysteresis width's exponent.
  {
    const double delta = 1e-6;
    FloryRehnerGel g1 = gel, g4 = gel;
    g1.chi = crit->chi + delta, g4.chi = crit->chi + 4 * delta;
    const auto band = g1.spinodal_band();
    s.require("above χ_c a spinodal band about φ_c", band.has_value());
    if (band) {
      const double half = 0.5 * (band->second - band->first);
      const double ours = std::sqrt(2 * delta / gel.chi_spinodal_second(crit->phi));
      const double monograph = 2 * std::sqrt(delta / gel.chi_spinodal_second(crit->phi));
      std::printf("  band half-width at chi_c + 1e-6: %.6e; sqrt(2 delta/chi_s'') = %.6e; the monograph's 2 sqrt(delta/chi_s'') = %.6e (ratio %.4f)\n", half, ours,
                  monograph, monograph / half);
      s.check("the spinodal band's half-width is √(2(χ − χ_c)/χ_s'')", std::abs(half / ours - 1), 1e-3);
      const double w1 = g1.hysteresis_width(), w4 = g4.hysteresis_width();
      const double exponent = std::log(w4 / w1) / std::log(4.0);
      std::printf("  hysteresis width %.4e at delta, %.4e at 4 delta: exponent %.5f\n", w1, w4, exponent);
      s.check("the hysteresis width grows as (χ − χ_c)^{3/2}", exponent - 1.5, 2e-3);
    }
  }

  // 4. The bulk modulus at the swollen equilibrium near its fold χ_up (where μ̃'s local minimum at the spinodal
  // reaches 0): K ∝ (χ_up − χ)^{1/2}.
  {
    const auto local_min = [&](double chi) {
      FloryRehnerGel g = gel;
      g.chi = chi;
      const auto b = g.spinodal_band();
      return b ? g.mu(b->first) : 1.0;
    };
    double lo = 0.9, hi = crit->chi_max - 1e-6;  // μ̃(φ_s1) < 0 at 0.9 (three roots)
    if (local_min(hi) < 0) hi = lo;  // no fold below χ_max (not expected)
    for (int it = 0; it < 200; it++) {
      const double m = 0.5 * (lo + hi);
      (local_min(m) < 0 ? lo : hi) = m;
    }
    const double chi_up = 0.5 * (lo + hi);
    const auto bulk = [&](double d) {
      FloryRehnerGel g = gel;
      g.chi = chi_up - d;
      const auto eq = g.equilibria(0);
      return g.bulk_modulus(eq.front());
    };
    const double k1 = bulk(1e-6), k2 = bulk(4e-6);
    const double exponent = std::log(k2 / k1) / std::log(4.0);
    std::printf("  swollen branch folds at chi_up = %.6f; K v_s/kT %.3e at 1e-6 below, %.3e at 4e-6 below: exponent %.4f\n", chi_up, k1, k2, exponent);
    s.check("the swollen gel's bulk modulus vanishes as (χ_up − χ)^{1/2}", exponent - 0.5, 1e-2);
    FloryRehnerGel g = gel;
    g.chi = chi_up - 1e-6;
    const double p = g.equilibria(0).front();
    std::printf("  there G/K = %.1f: the longitudinal modulus K + 4G/3 stays at %.3e (kT/v_s)\n", g.shear_modulus(p) / g.bulk_modulus(p),
                g.bulk_modulus(p) + 4 * g.shear_modulus(p) / 3);
  }

  // 5. Diffusive uptake (L = a = D = 1).
  {
    const std::vector<double> times = {0.2 / (pi * pi), 0.5 / (pi * pi), 1 / (pi * pi), 2 / (pi * pi)};  // in units of τ
    const auto slab_err = [&](std::size_t n) {
      const double h = 1.0 / static_cast<double>(n + 1);
      const auto m = slab_uptake(1, 1, n, h * h, times);
      double e = 0;
      for (std::size_t i = 0; i < times.size(); i++) e = std::max(e, std::abs(m[i] - slab_uptake_series(times[i], 1, 1)));
      return e;
    };
    const double e1 = slab_err(99), e2 = slab_err(199);
    std::printf("  slab uptake: worst error %.3e (h = 1/100), %.3e (h = 1/200), ratio %.2f\n", e1, e2, e1 / e2);
    s.check("clamped slab: uptake against the series (h = 1/200)", e2, 3e-5);
    s.check("clamped slab: the error falls fourfold when h is halved (second order)", e1 / e2 - 4, 0.1);
    const double t1 = 1 / (pi * pi), t2 = 2 / (pi * pi);
    const auto m = slab_uptake(1, 1, 199, 1.0 / (200.0 * 200.0), {t1, t2});
    const double rate = std::log((1 - m[0]) / (1 - m[1])) / (t2 - t1);
    s.check("clamped slab: slowest rate π²D/L² from the uptake between τ and 2τ", std::abs(rate / (pi * pi) - 1), 1e-4);

    const std::vector<double> stimes = {0.5 / (pi * pi), 1 / (pi * pi), 2 / (pi * pi)};
    const auto sphere_err = [&](std::size_t n) {
      const double h = 1.0 / static_cast<double>(n);
      const auto u = sphere_uptake(1, 1, n, h * h, stimes);
      double e = 0;
      for (std::size_t i = 0; i < stimes.size(); i++) e = std::max(e, std::abs(u[i] - sphere_uptake_series(stimes[i], 1, 1)));
      return e;
    };
    const double f1 = sphere_err(100), f2 = sphere_err(200);
    std::printf("  sphere uptake: worst error %.3e (h = 1/100), %.3e (h = 1/200), ratio %.2f\n", f1, f2, f1 / f2);
    s.check("sphere: uptake against the series (h = 1/200)", f2, 1e-5);
    s.check("sphere: the error falls fourfold when h is halved (second order)", f1 / f2 - 4, 0.1);
    const double u1 = 3 / (pi * pi), u2 = 4 / (pi * pi);
    const auto u = sphere_uptake(1, 1, 200, 1.0 / (200.0 * 200.0), {u1, u2});
    const double srate = std::log((1 - u[0]) / (1 - u[1])) / (u2 - u1);
    s.check("sphere: slowest rate π²D/a² from the uptake between 3τ and 4τ", std::abs(srate / (pi * pi) - 1), 1e-3);
  }

  // 6. The monograph's table of τ and the bandwidth D/(πL²) at D = 2.5e−11 m²/s.
  {
    const double D = 2.5e-11;
    const double L[4] = {10e-6, 100e-6, 1e-3, 1e-2}, tau[4] = {0.405, 40.5, 4053, 4.05e5}, fmax[4] = {7.96e-2, 7.96e-4, 7.96e-6, 7.96e-8};
    double worst = 0;
    for (int i = 0; i < 4; i++)
      worst = std::max({worst, std::abs(slab_time(L[i], D) / tau[i] - 1), std::abs(slab_bandwidth(L[i], D) / fmax[i] - 1)});
    std::printf("  tau(10 um) = %.4f s, tau(1 cm) = %.4e s = %.3f days\n", slab_time(L[0], D), slab_time(L[3], D), slab_time(L[3], D) / 86400);
    s.check("the monograph's τ and f_max at 10 μm, 100 μm, 1 mm, 1 cm (to its three digits)", worst, 1.5e-3);
  }

  // 7. The free sphere.
  {
    s.check("free sphere without shear: x₁ = π (Tanaka and Fillmore's time)", free_sphere_root(0) - pi, 1e-15);
    const double R = 0.3;  // G/(K + 4G/3) = 0.3: K = 2G (Poisson's ratio 2/7)
    const double x = free_sphere_root(R);
    const double l1 = free_sphere_slowest(R, 1, 200), l2 = free_sphere_slowest(R, 1, 400);
    const double e1 = std::abs(l1 - x * x), e2 = std::abs(l2 - x * x);
    std::printf("  R = 0.3: x1 = %.8f, x1^2 = %.8f; operator %.8f (N = 200), %.8f (N = 400); errors %.2e, %.2e\n", x, x * x, l1, l2, e1, e2);
    s.check("free sphere: the operator's slowest eigenvalue against x₁² of (2) (N = 400)", e2 / (x * x), 1e-3);
    s.require("and it converges as h is halved (error at least halved)", e2 < e1 / 2);
    // At the example's swollen equilibrium.
    const auto eq = gel.equilibria(0);
    const double K = gel.bulk_modulus(eq.front()), G = gel.shear_modulus(eq.front());
    const double xr = free_sphere_root(G / (K + 4 * G / 3));
    std::printf("  at the example's swollen state G/K = %.3f: x1 = %.4f, the free sphere relaxes %.2f times more slowly than a^2/(pi^2 D)\n", G / K, xr,
                (pi * pi) / (xr * xr));
    // K → 0 at fixed G: rate ζa²/K → 15.
    const double Gs = 1, Ks = 1e-6;
    const double limit = free_sphere_rate(Ks, Gs, 1, 1) / Ks;
    std::printf("  K/G = 1e-6: rate zeta a^2/K = %.6f (limit 15)\n", limit);
    s.check("free sphere: the rate tends to 15K/(ζa²) as K → 0", std::abs(limit / 15 - 1), 1e-5);
  }

  return s.done();
}
