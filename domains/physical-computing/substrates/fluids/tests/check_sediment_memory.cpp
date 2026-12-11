// Checks of the flow network with stone, mud and dust walls (sediment_memory.hpp).
//
// 1. Hagen–Poiseuille on Kirchhoff's network: one tube under Δp carries π r⁴ Δp/(8 μ ℓ), and its wall shear
//    4 μ Q/(π r³) equals r Δp/(2ℓ) (10⁻¹²).
// 2. A mud tube held at a flow Q opens to r* = (4 μ Q/(π τ_c))^{1/3} and stops (10⁻⁹ relative after 25 time
//    constants 3κτ_c/r*).
// 3. Peak hold: written at Q₁, then at Q₂ < Q₁ it stays at r*(Q₁) exactly; then at Q₃ > Q₁ it opens to r*(Q₃).
// 4. A mud tube held at a pressure difference runs away as r_c + (r₀ − r_c) e^{κ Δp t/(2ℓ)}, r_c = 2ℓτ_c/Δp
//    (10⁻⁸ relative after the radius has grown by half; Runge–Kutta's error at κΔp h/(2ℓ) = 10⁻³ is about 10⁻¹³ a
//    step).
// 5. Non-destructive reads: 1000 reads of random pressures whose shear stays below τ_c leave every stone and mud
//    radius bit for bit as it was; the same reads on an unthresholded wall (τ_c = 0) change it.
// 6. Dust: driven at angular frequency ω, the deposit follows with amplitude 1/√(1 + De²), De = ω τ_d, at
//    De = 0.05, 1 and 20 (10⁻⁴; the deposit made small, 10⁻⁹ m, so that its feedback on the shear is below 10⁻⁶).
// 7. An addressed program: a 3 × 3 crossbar of mud tubes written tube by tube at flows Q_ij reads out through
//    Kirchhoff's law the conductance matrix π r*(Q_ij)⁴/(8 μ ℓ) (10⁻⁹ relative).
// 8. An unaddressed write: three mud tubes in parallel from a source of fixed flow; all open at first, then the widest
//    keeps opening, its shear settling to τ_c (10⁻⁶ relative), while the others freeze below τ_c (the share each
//    keeps is printed).

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physical_computing/fluids/sediment_memory.hpp>

using calx::verification::Suite;
using namespace physical_computing::fluids;
using Vector = std::vector<double>;

int main() {
  Suite s;
  const double pi = 3.14159265358979323846;
  const SedimentMemoryOptions o;
  const double mu = o.viscosity, tc = o.critical_shear;

  // 1. Poiseuille.
  {
    SedimentMemory net(o, 2, {{0, 1, 0.1, 1.2e-3, Wall::stone}});
    const double dp = 3.0;
    const double Q = net.flows({{0, dp}, {1, 0.0}}).flow[0];
    const double r = 1.2e-3, exact = pi * std::pow(r, 4) * dp / (8 * mu * 0.1);
    const double e1 = std::abs(Q / exact - 1), e2 = std::abs(net.wall_shear(net.tubes()[0], Q) / (r * dp / (2 * 0.1)) - 1);
    s.check("Poiseuille: Q = π r⁴ Δp/(8 μ ℓ) and τ_w = 4 μ Q/(π r³) = r Δp/(2ℓ)", std::max(e1, e2), 1e-12);
  }

  // 2 and 3. Flow-driven writes: peak hold.
  {
    SedimentMemory net(o, 2, {{0, 1, 0.1, 1e-3, Wall::mud}});
    auto write = [&](double Q) {
      const double rs = net.peak_radius(Q), rate = 3 * net.erodibility() * tc / rs;  // the approach rate near r*
      const double h = 0.05 / rate;
      for (int n = 0; n < 500; n++) net.step_imposed(h, {Q});
      return rs;
    };
    const double Q1 = 8 * pi * tc * 1e-9 / (4 * mu);  // eight times the flow at which a 1 mm tube sits at τ_c
    const double r1 = write(Q1);
    s.check("mud at fixed flow: opens to r* = (4 μ Q/(π τ_c))^{1/3} and stops", std::abs(net.tubes()[0].radius / r1 - 1), 1e-9);
    const double kept = net.tubes()[0].radius;
    write(0.5 * Q1);
    const bool held = net.tubes()[0].radius == kept;
    const double r3 = write(2 * Q1);
    s.check("peak hold: a smaller flow changes nothing, a larger one opens to its own r*", held ? std::abs(net.tubes()[0].radius / r3 - 1) : 1.0, 1e-9);
  }

  // 4. Pressure-driven runaway.
  {
    const double l = 0.1, r0 = 1e-3;
    SedimentMemory net(o, 2, {{0, 1, l, r0, Wall::mud}});
    const double kappa = net.erodibility(), dp = 2 * l * tc / r0 * 1.2;  // 20% above the threshold at r₀
    const double rc = 2 * l * tc / dp, lambda = kappa * dp / (2 * l), h = 1e-3 / lambda;
    double t = 0;
    while (net.tubes()[0].radius < 1.5 * r0) net.step(h, {{0, dp}, {1, 0.0}}), t += h;
    const double exact = rc + (r0 - rc) * std::exp(lambda * t);
    s.check("mud at fixed pressure: runs away as r_c + (r₀ − r_c) e^{κΔp t/(2ℓ)}", std::abs(net.tubes()[0].radius / exact - 1), 1e-8);
  }

  // 5. Non-destructive reads.
  {
    // A small network: inputs 0, 1; outputs 3, 4; a junction 2. Stone and mud tubes.
    std::vector<SedimentTube> tubes = {{0, 2, 0.1, 1.1e-3, Wall::mud}, {1, 2, 0.1, 0.9e-3, Wall::stone}, {2, 3, 0.1, 1.3e-3, Wall::mud},
                               {2, 4, 0.1, 0.8e-3, Wall::mud}, {0, 3, 0.15, 0.7e-3, Wall::stone}, {1, 4, 0.12, 1.0e-3, Wall::mud}};
    SedimentMemory net(o, 5, tubes);
    SedimentMemoryOptions un = o;
    un.critical_shear = 0;
    SedimentMemory raw(un, 5, tubes);
    calx::random::Stream rng(51, 1, 0, 0);
    bool below = true;
    for (int k = 0; k < 1000; k++) {
      const SedimentMemory::Fixed p = {{0, 0.4 * rng.uniform()}, {1, 0.4 * rng.uniform()}, {3, 0.0}, {4, 0.0}};
      below = below && net.max_shear(p) < tc;
      net.step(1.0, p), raw.step(1.0, p);
    }
    bool same = below, moved = false;
    for (std::size_t k = 0; k < tubes.size(); k++) same = same && net.tubes()[k].radius == tubes[k].radius, moved = moved || raw.tubes()[k].radius != tubes[k].radius;
    s.require("non-destructive reads: 1000 reads below τ_c leave every radius bit for bit; an unthresholded wall moves", same && moved);
  }

  // 6. Dust: R(De) = 1/√(1 + De²).
  {
    SedimentMemoryOptions od = o;
    od.dust_max = 1e-9;
    double worst = 0;
    for (double De : {0.05, 1.0, 20.0}) {
      SedimentMemory net(od, 2, {{0, 1, 0.1, 1e-3, Wall::dust}});
      const double omega = De / od.dust_time, period = 2 * pi / omega, h = period / 2000;
      const double Q0 = 0.5 * pi * od.dust_shear * 1e-9 / (4 * mu), eps = 0.2;  // mean shear τ_s/2, ±20%
      // δ_eq = δ_max (1 − τ/τ_s) swings by δ_max · 0.5 · eps; settle for a whole number of periods covering 30
      // relaxation times (the forcing's phase continuous throughout), then project over four periods.
      const long settle = 2000L * static_cast<long>(std::ceil(std::max(30 * od.dust_time, 5 * period) / period));
      auto drive = [&](long n) { net.step_imposed(h, {Q0 * (1 + eps * std::sin(omega * (n + 0.5) * h))}); };
      for (long n = 0; n < settle; n++) drive(n);
      double a = 0, b = 0;
      for (long n = settle; n < settle + 2000 * 4; n++) {
        drive(n);
        const double d = net.tubes()[0].deposit, te = (n + 1) * h;
        a += d * std::sin(omega * te), b += d * std::cos(omega * te);
      }
      const double amp = 2 * std::sqrt(a * a + b * b) / (2000 * 4), forcing = od.dust_max * 0.5 * eps;
      worst = std::max(worst, std::abs(amp / forcing * std::sqrt(1 + De * De) - 1));
    }
    s.check("dust: amplitude 1/√(1 + De²) at De = 0.05, 1, 20", worst, 1e-4);
  }

  // 7. An addressed crossbar.
  {
    std::vector<SedimentTube> tubes;
    for (std::size_t i = 0; i < 3; i++)
      for (std::size_t j = 0; j < 3; j++) tubes.push_back({i, 3 + j, 0.1, 0.8e-3, Wall::mud});
    SedimentMemory net(o, 6, tubes);
    const double base = pi * tc * std::pow(0.8e-3, 3) / (4 * mu);  // the flow at which a fresh tube sits at τ_c
    const double factor[9] = {1.5, 4, 9, 2, 6, 3, 12, 2.5, 5};
    Vector Q(9);
    for (int k = 0; k < 9; k++) Q[k] = factor[k] * base;
    const double hmin = 0.05 * net.peak_radius(Q[0]) / (3 * net.erodibility() * tc);
    for (int n = 0; n < 1500; n++) net.step_imposed(hmin, Q);
    double worst = 0;
    for (std::size_t i = 0; i < 3; i++) {
      Vector p(3, 0.0);
      p[i] = 0.05;  // a read well below τ_c
      const auto out = net.read({0, 1, 2}, p, {3, 4, 5});
      for (std::size_t j = 0; j < 3; j++) {
        const double r = net.peak_radius(Q[i * 3 + j]), g = pi * std::pow(r, 4) / (8 * mu * 0.1);
        worst = std::max(worst, std::abs(out[j] / (g * 0.05) - 1));
      }
    }
    s.check("addressed program: the crossbar reads out π r*(Q_ij)⁴/(8 μ ℓ)", worst, 1e-9);
  }

  // 8. An unaddressed write: channelisation.
  {
    std::vector<SedimentTube> tubes = {{0, 1, 0.1, 1.00e-3, Wall::mud}, {0, 1, 0.1, 1.02e-3, Wall::mud}, {0, 1, 0.1, 0.98e-3, Wall::mud}};
    SedimentMemory net(o, 2, tubes);
    const double Qtot = 6 * pi * tc * 1e-9 / (4 * mu);
    Vector inj{Qtot, -Qtot};
    const double h = 0.05 * 1e-3 / (3 * net.erodibility() * tc);
    for (int n = 0; n < 4000; n++) net.step(h, {{1, 0.0}}, inj);
    const auto Q = net.flows({{1, 0.0}}, inj).flow;
    double tau[3];
    for (int k = 0; k < 3; k++) tau[k] = net.wall_shear(net.tubes()[k], Q[k]);
    std::printf("note  channelisation: radii %.4f, %.4f, %.4f mm; shears %.4f, %.4f, %.4f Pa; the widest carries %.1f%% of the flow\n",
                1e3 * net.tubes()[0].radius, 1e3 * net.tubes()[1].radius, 1e3 * net.tubes()[2].radius, tau[0], tau[1], tau[2], 100 * Q[1] / Qtot);
    s.check("unaddressed write: the widest tube opens furthest, its shear settling to τ_c, the others frozen below",
            tau[0] < tc && tau[2] < tc ? std::abs(tau[1] / tc - 1) : 1.0, 1e-6);
  }
  return s.done();
}
