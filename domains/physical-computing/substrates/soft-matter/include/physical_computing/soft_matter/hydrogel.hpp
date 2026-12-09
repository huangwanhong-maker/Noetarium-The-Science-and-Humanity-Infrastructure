// The poroelastic hydrogel as a threshold latch: its volume phase transition in the Flory–Rehner free energy, and
// the cooperative diffusion that sets how fast it swells (the monograph's ch. 28, its volume-phase bistability
// theorem and its poroelastic bandwidth wall).
//
// Equilibrium. The solvent's chemical potential in a gel of polymer fraction φ, cross-linked at φ₀ with
// cross-link density ν₀ = N v_s and an effective counterion multiplicity f (low salt), in units of kT, is
//
//   μ̃(φ) = ln(1 − φ) + φ + χφ² + ν₀[(φ/φ₀)^{1/3} − φ/(2φ₀)] − (f/φ₀) φ                                     (1)
//
// (mixing after Flory and Huggins, the network after Flory and Rehner in the form of Peppas and Merrill, the
// counterions' ideal osmotic pressure; the monograph's eq. ch28_dimless_mu). A free gel in a bath of chemical
// potential μ̃_ext swells to the roots of μ̃(φ) = μ̃_ext; a root is stable when ∂μ̃/∂φ < 0, its bulk modulus being
// K = −(kT/v_s) φ ∂μ̃/∂φ. Writing ∂μ̃/∂φ = 2φ(χ − χ_s(φ)) defines the spinodal curve χ_s; its local minimum is the
// critical point (φ_c, χ_c), φ_c the upper root of h(φ) = φ²/(1 − φ)² + (5ν₀/9)φ₀^{−1/3}φ^{−2/3} = (f + ν₀/2)/φ₀
// and χ_c = χ_s(φ_c) (the monograph's theorem; its derivation re-done and held here). Near it the spinodal band has
// half-width √(2(χ − χ_c)/χ_s''(φ_c)) and the hysteresis width ∫ ∂μ̃/∂φ dφ over the band grows as (χ − χ_c)^{3/2}.
// The shear modulus of the swollen network is taken as G = (kT/v_s) ν₀ (φ/φ₀)^{1/3} (an affine network swollen
// isotropically; rubber elasticity, from memory, to be checked).
//
// Kinetics. Small departures relax by cooperative diffusion (Tanaka and Fillmore 1979): ∂c/∂t = D∇²c for the
// solvent content (or the volumetric strain), D = (K + 4G/3)/ζ with ζ the friction between network and solvent.
// slab_uptake and sphere_uptake integrate it for a laterally clamped slab of thickness L open on both faces and for
// a sphere of radius a held to the bath at its surface, by Crank–Nicolson on calx's band LU (second order in space
// and time); the closed forms are the series M(t) = 1 − Σ_{n odd} (8/n²π²) e^{−n²π²Dt/L²} and
// M(t) = 1 − (6/π²) Σ_n (1/n²) e^{−n²π²Dt/a²} (Crank, The Mathematics of Diffusion, from memory, to be checked),
// with slowest times L²/(π²D) and a²/(π²D).
//
// A free sphere. A gel sphere with a free surface is not held to the bath's strain: its surface must carry no
// normal stress, σ_rr = (K + 4G/3) e − 4G u/r = 0 at r = a, with e = ∇·u. The radial displacement obeys
// ζ ∂u/∂t = (K + 4G/3) ∂e/∂r, whose modes u ∝ j₁(xr/a) satisfy the free surface when
//
//   sin x = 4R (sin x − x cos x)/x²,   R = G/(K + 4G/3) ∈ [0, 3/4),                                              (2)
//
// and the slowest relaxes at D x₁²/a² (derived here; the general solution is Peters and Candau's, 1988, from memory,
// to be checked). With G = 0, x₁ = π and Tanaka and Fillmore's time returns; as K → 0 at fixed G, x₁ → 0 and the
// rate tends to 15K/(ζa²): the free sphere slows down at the spinodal of (1), where K vanishes, although D, which
// holds K + 4G/3, does not. free_sphere_operator discretises this problem (finite volumes, the surface condition in
// a half cell) so that (2) can be held to it.
//
// Parameters: the monograph's example φ₀ = 0.08, ν₀ = 0.002, f = 0.006, χ = 0.9; its cooperative diffusivities
// (2.5e−11 m²/s for PNIPAM, 4.0e−11 for a polyelectrolyte, 1.8e−11 for a BZ gel), declared from its table and not
// checked. Limits: linear kinetics about an equilibrium (the large-strain swelling and the transition's front are
// not modelled); one solvent, no salt; χ constant in φ; the transition's coexistence of phases inside one gel is
// not modelled. Checks: tests/check_hydrogel.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/linalg/band.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::soft_matter {

// ---- the swelling equilibrium -----------------------------------------------------------------------------------------

struct FloryRehnerGel {
  double phi0 = 0.08;   // polymer fraction at cross-linking
  double nu0 = 0.002;   // N v_s
  double f = 0.006;     // effective counterion multiplicity
  double chi = 0.9;     // Flory–Huggins parameter

  double A() const { return (f + nu0 / 2) / phi0; }
  double c13() const { return nu0 / std::cbrt(phi0); }  // ν₀ φ₀^{−1/3}

  double mu(double p) const { return std::log1p(-p) + p + chi * p * p + nu0 * (std::cbrt(p / phi0) - p / (2 * phi0)) - f / phi0 * p; }
  double dmu(double p) const { return -p / (1 - p) + 2 * chi * p + c13() / 3 * std::pow(p, -2.0 / 3) - A(); }
  double d2mu(double p) const { return -1 / ((1 - p) * (1 - p)) + 2 * chi - 2 * c13() / 9 * std::pow(p, -5.0 / 3); }
  // χ_s(φ), with ∂μ̃/∂φ = 2φ(χ − χ_s(φ)), and its second derivative.
  double chi_spinodal(double p) const { return 0.5 * (1 / (1 - p) + A() / p - c13() / 3 * std::pow(p, -5.0 / 3)); }
  double chi_spinodal_second(double p) const {
    return 0.5 * (2 / std::pow(1 - p, 3) + 2 * A() / (p * p * p) - c13() / 3 * (40.0 / 9) * std::pow(p, -11.0 / 3));
  }
  double h(double p) const { return p * p / ((1 - p) * (1 - p)) + 5 * c13() / 9 * std::pow(p, -2.0 / 3); }

  // Dimensionless moduli K v_s/kT and G v_s/kT at φ.
  double bulk_modulus(double p) const { return -p * dmu(p); }
  double shear_modulus(double p) const { return nu0 * std::cbrt(p / phi0); }

  // The roots of g on (lo, hi), found by a geometric scan and bisection.
  template <class G>
  static std::vector<double> roots(G g, double lo, double hi, std::size_t scan = 6000) {
    std::vector<double> out;
    const double r = std::pow(hi / lo, 1.0 / static_cast<double>(scan));
    double a = lo, ga = g(a);
    for (std::size_t k = 1; k <= scan; k++) {
      const double b = (k == scan) ? hi : lo * std::pow(r, static_cast<double>(k));
      const double gb = g(b);
      if ((ga < 0) != (gb < 0)) {
        double x0 = a, x1 = b, g0 = ga;
        for (int it = 0; it < 200 && x1 - x0 > 1e-15 * x1; it++) {
          const double m = 0.5 * (x0 + x1), gm = g(m);
          if ((gm < 0) == (g0 < 0)) x0 = m, g0 = gm;
          else x1 = m;
        }
        out.push_back(0.5 * (x0 + x1));
      }
      a = b, ga = gb;
    }
    return out;
  }

  // The swelling equilibria in a bath of chemical potential μ̃_ext (stable where ∂μ̃/∂φ < 0).
  std::vector<double> equilibria(double mu_ext = 0) const {
    return roots([&](double p) { return mu(p) - mu_ext; }, 1e-8, 1 - 1e-9);
  }
  bool stable(double p) const { return dmu(p) < 0; }

  // The spinodal roots of ∂μ̃/∂φ = 0 at this χ.
  std::vector<double> spinodals() const {
    return roots([&](double p) { return dmu(p); }, 1e-8, 1 - 1e-9);
  }

  // The minimum of h, by golden section on (1e−9, 1 − 1e−9) (h is convex).
  double h_minimiser() const {
    double a = 1e-9, b = 1 - 1e-9;
    const double g = (std::sqrt(5.0) - 1) / 2;
    double c = b - g * (b - a), d = a + g * (b - a);
    for (int it = 0; it < 300; it++) {
      if (h(c) < h(d)) b = d;
      else a = c;
      c = b - g * (b - a), d = a + g * (b - a);
    }
    return 0.5 * (a + b);
  }

  struct Critical {
    double phi = 0, chi = 0;  // the critical point (local minimum of χ_s)
    double phi_max = 0, chi_max = 0;  // the local maximum of χ_s (bistability about φ_c needs χ_c < χ < χ_max)
  };
  // The critical point, if (f + ν₀/2)/φ₀ exceeds min h; none otherwise (the gel then swells continuously).
  std::optional<Critical> critical() const {
    const double ps = h_minimiser();
    if (A() <= h(ps)) return std::nullopt;
    const auto bisect = [&](double lo, double hi) {
      const bool up = h(lo) < A();
      for (int it = 0; it < 200; it++) {
        const double m = 0.5 * (lo + hi);
        if ((h(m) < A()) == up) lo = m;
        else hi = m;
      }
      return 0.5 * (lo + hi);
    };
    Critical c;
    c.phi = bisect(ps, 1 - 1e-12);
    c.phi_max = bisect(1e-12, ps);
    c.chi = chi_spinodal(c.phi);
    c.chi_max = chi_spinodal(c.phi_max);
    return c;
  }

  // The two spinodal roots adjacent to φ_c at this χ (χ_c < χ < χ_max), and the hysteresis width between them.
  std::optional<std::pair<double, double>> spinodal_band() const {
    const auto c = critical();
    if (!c || chi <= c->chi) return std::nullopt;
    const auto s = spinodals();
    double lo = -1, hi = -1;
    for (double r : s) {
      if (r < c->phi) lo = r;
      else if (hi < 0) hi = r;
    }
    if (lo < 0 || hi < 0) return std::nullopt;
    return std::make_pair(lo, hi);
  }
  double hysteresis_width() const {
    const auto b = spinodal_band();
    if (!b) return 0;
    return mu(b->second) - mu(b->first);
  }
};

// ---- diffusive swelling -----------------------------------------------------------------------------------------------

// The slowest time of a clamped slab of thickness L open on both faces, and the monograph's bandwidth D/(πL²).
inline double slab_time(double L, double D) { return L * L / (std::numbers::pi * std::numbers::pi * D); }
inline double slab_bandwidth(double L, double D) { return D / (std::numbers::pi * L * L); }
inline double sphere_time(double a, double D) { return a * a / (std::numbers::pi * std::numbers::pi * D); }

// The closed-form uptake fractions.
inline double slab_uptake_series(double t, double L, double D, std::size_t terms = 200) {
  double s = 0;
  for (std::size_t k = 0; k < terms; k++) {
    const double n = 2.0 * static_cast<double>(k) + 1;
    s += 8 / (n * n * std::numbers::pi * std::numbers::pi) * std::exp(-n * n * std::numbers::pi * std::numbers::pi * D * t / (L * L));
  }
  return 1 - s;
}
inline double sphere_uptake_series(double t, double a, double D, std::size_t terms = 400) {
  double s = 0;
  for (std::size_t k = 1; k <= terms; k++) {
    const double n = static_cast<double>(k);
    s += 1 / (n * n) * std::exp(-n * n * std::numbers::pi * std::numbers::pi * D * t / (a * a));
  }
  return 1 - 6 / (std::numbers::pi * std::numbers::pi) * s;
}

// Crank–Nicolson on a linear system dc/dt = −B c + b (B banded, b constant): returns the uptake at each of `times`,
// each interval cut into equal steps no longer than dt so that the solution lands on the times exactly.
namespace detail {
template <class Uptake>
std::vector<double> crank_nicolson(const calx::linalg::Band& B, const std::vector<double>& b, std::vector<double> c, double dt,
                                   const std::vector<double>& times, Uptake uptake) {
  const std::size_t n = c.size();
  std::vector<double> out;
  double t = 0;
  for (double target : times) {
    if (target > t) {
      const auto steps = static_cast<std::size_t>(std::ceil((target - t) / dt - 1e-9));
      const double k = (target - t) / static_cast<double>(steps);
      calx::linalg::Band lhs(n, B.kl, B.ku), rhs(n, B.kl, B.ku);
      for (std::size_t i = 0; i < n; i++)
        for (std::size_t j = (i >= B.kl ? i - B.kl : 0); j <= std::min(n - 1, i + B.ku); j++) {
          const double v = B(i, j);
          lhs(i, j) = (i == j ? 1.0 : 0.0) + 0.5 * k * v;
          rhs(i, j) = (i == j ? 1.0 : 0.0) - 0.5 * k * v;
        }
      const auto F = calx::linalg::band_lu(lhs);
      for (std::size_t m = 0; m < steps; m++) {
        auto r = calx::linalg::multiply(rhs, c);
        for (std::size_t i = 0; i < n; i++) r[i] += k * b[i];
        c = calx::linalg::band_solve(F, r);
      }
      t = target;
    }
    out.push_back(uptake(c));
  }
  return out;
}
}  // namespace detail

// A clamped slab of thickness L (interior nodes `interior`), solvent content 0 at first and 1 at both faces.
inline std::vector<double> slab_uptake(double L, double D, std::size_t interior, double dt, const std::vector<double>& times) {
  const double h = L / static_cast<double>(interior + 1);
  calx::linalg::Band B(interior, 1, 1);
  std::vector<double> b(interior, 0.0);
  for (std::size_t i = 0; i < interior; i++) {
    B(i, i) = 2 * D / (h * h);
    if (i > 0) B(i, i - 1) = -D / (h * h);
    if (i + 1 < interior) B(i, i + 1) = -D / (h * h);
  }
  b.front() += D / (h * h), b.back() += D / (h * h);
  return detail::crank_nicolson(B, b, std::vector<double>(interior, 0.0), dt, times, [&](const std::vector<double>& c) {
    double s = 1;  // the two boundary nodes, each half a cell, at 1
    for (double v : c) s += v;
    return s * h / L;
  });
}

// A sphere of radius a (nodes at r = jh, j < cells, the surface node held at 1), finite volumes in r.
inline std::vector<double> sphere_uptake(double a, double D, std::size_t cells, double dt, const std::vector<double>& times) {
  const double h = a / static_cast<double>(cells);
  const std::size_t n = cells;  // unknowns j = 0 … cells − 1
  const auto r = [&](double j) { return j * h; };
  std::vector<double> w(n + 1);
  for (std::size_t j = 0; j <= n; j++) {
    const double lo = j == 0 ? 0.0 : r(static_cast<double>(j) - 0.5), hi = j == n ? a : r(static_cast<double>(j) + 0.5);
    w[j] = (hi * hi * hi - lo * lo * lo) / 3;
  }
  calx::linalg::Band B(n, 1, 1);
  std::vector<double> b(n, 0.0);
  for (std::size_t j = 0; j < n; j++) {
    const double rp = r(static_cast<double>(j) + 0.5), gp = D * rp * rp / h;
    const double rm = j == 0 ? 0.0 : r(static_cast<double>(j) - 0.5), gm = D * rm * rm / h;
    B(j, j) = (gp + gm) / w[j];
    if (j > 0) B(j, j - 1) = -gm / w[j];
    if (j + 1 < n) B(j, j + 1) = -gp / w[j];
    else b[j] += gp / w[j];  // the surface node at 1
  }
  return detail::crank_nicolson(B, b, std::vector<double>(n, 0.0), dt, times, [&](const std::vector<double>& c) {
    double s = w[n];
    for (std::size_t j = 0; j < n; j++) s += w[j] * c[j];
    return 3 * s / (a * a * a);
  });
}

// ---- the free sphere --------------------------------------------------------------------------------------------------

// The least positive root of (2), sin x = 4R(sin x − x cos x)/x², R = G/(K + 4G/3) ∈ [0, 3/4).
inline double free_sphere_root(double R) {
  if (R < 0 || R >= 0.75) throw std::invalid_argument("free_sphere_root: R = G/(K + 4G/3) lies in [0, 3/4) for K > 0");
  const auto g = [&](double x) { return std::sin(x) - 4 * R * (std::sin(x) - x * std::cos(x)) / (x * x); };
  if (R == 0) return std::numbers::pi;
  double lo = 1e-8, hi = std::numbers::pi;  // g > 0 near 0 for R < 3/4, g(π) = −4R/π < 0
  for (int it = 0; it < 200; it++) {
    const double m = 0.5 * (lo + hi);
    (g(m) > 0 ? lo : hi) = m;
  }
  return 0.5 * (lo + hi);
}

// The slowest rate of a free gel sphere: (K + 4G/3)/ζ · x₁²/a².
inline double free_sphere_rate(double K, double G, double friction, double a) {
  const double M = K + 4 * G / 3;
  const double x = free_sphere_root(G / M);
  return M / friction * x * x / (a * a);
}

// The finite-volume operator of the free sphere, du/dt = −B u (u_j at r = ja/N, j = 1 … N; M = ζ = 1), and its
// slowest eigenvalue by inverse iteration (to be compared with x₁²/a²).
inline double free_sphere_slowest(double R, double a, std::size_t N, int iterations = 400) {
  const double h = a / static_cast<double>(N);
  const auto r = [&](std::size_t j) { return static_cast<double>(j) * h; };
  // e_{j+½} = 3(r_{j+1}² u_{j+1} − r_j² u_j)/(r_{j+1}³ − r_j³), exact for u ∝ r.
  const auto coeff = [&](std::size_t j) {  // returns the weights of u_j and u_{j+1} in e_{j+½}
    const double vol = std::pow(r(j + 1), 3) - std::pow(r(j), 3);
    return std::make_pair(-3 * r(j) * r(j) / vol, 3 * r(j + 1) * r(j + 1) / vol);
  };
  calx::linalg::Band B(N, 1, 1);  // unknown index k = j − 1
  for (std::size_t j = 1; j <= N; j++) {
    const std::size_t k = j - 1;
    const auto [am, ap] = coeff(j - 1);  // e_{j−½} = am u_{j−1} + ap u_j
    if (j < N) {
      const auto [bm, bp] = coeff(j);    // e_{j+½} = bm u_j + bp u_{j+1}
      // du_j/dt = (e_{j+½} − e_{j−½})/h
      B(k, k) = -(bm - ap) / h;
      B(k, k + 1) = -bp / h;
      if (j > 1) B(k, k - 1) = am / h;
    } else {
      // (h/2) du_N/dt = 4R u_N/a − e_{N−½}
      B(k, k) = -(4 * R / a - ap) / (h / 2);
      if (j > 1) B(k, k - 1) = am / (h / 2);
    }
  }
  const auto F = calx::linalg::band_lu(B);
  std::vector<double> x(N);
  for (std::size_t k = 0; k < N; k++) x[k] = r(k + 1);
  double lambda = 0;
  for (int it = 0; it < iterations; it++) {
    auto y = calx::linalg::band_solve(F, x);
    double nx = 0, ny = 0;
    for (std::size_t k = 0; k < N; k++) nx += x[k] * x[k], ny += y[k] * y[k];
    lambda = std::sqrt(nx / ny);
    for (std::size_t k = 0; k < N; k++) x[k] = y[k] / std::sqrt(ny);
  }
  return lambda;
}

// ---- the latch ------------------------------------------------------------------------------------------------------

// A gel slab as a latch on the bath's chemical potential: swollen (1) or collapsed (0).
struct HydrogelLatch {
  FloryRehnerGel gel;
  double thickness = 100e-6;  // m
  double diffusivity = 2.5e-11;  // m²/s, the monograph's PNIPAM value

  // The slowest time of the clamped slab, L²/(π²D).
  double time_constant() const { return slab_time(thickness, diffusivity); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "soft-matter", d.substrate = "Flory–Rehner hydrogel slab as a volume-transition latch";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"solvent chemical potential of the bath", "kT"}};
    d.outputs = {{"polymer volume fraction (swollen or collapsed)", "1"}};
    d.time_scale = time_constant();
    d.materials.materials = {{"poly(N-isopropylacrylamide) network", "the gel"},
                             {"N,N'-methylenebisacrylamide", "cross-linker"},
                             {"water", "the solvent"}};
    d.materials.hazards = {"acrylamide-type monomers are toxic before polymerisation"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "Flory–Rehner (Peppas–Merrill) equilibrium; linear cooperative diffusion (Tanaka–Fillmore)";
    d.limits = {"linear kinetics about an equilibrium", "χ constant in φ", "no salt", "no phase coexistence within the gel"};
    return d;
  }
};

}  // namespace physical_computing::soft_matter
