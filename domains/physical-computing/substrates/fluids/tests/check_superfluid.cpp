// Checks of the driven-dissipative quantum fluid (superfluid.hpp).
//
// 1. Without gain and loss the norm ∫|ψ|² is kept to rounding over 300 steps of a strongly nonlinear smooth field
//    (10⁻¹²; 32 × 32 points here and below, side 32 ξ₀).
// 2. The energy is kept to the method's second order: its largest departure over t ∈ [0, 3] falls by a factor in
//    [3.5, 4.5] when the step is halved, and is below 10⁻⁵ of the energy at h = 0.01.
// 3. Bogoliubov's dispersion, phonon regime: a small density wave of k = 2π/L on a uniform condensate first passes
//    through zero at ωt = π/2 with ω = √(c²k² + (k²/2)²) (10⁻⁵ relative).
// 4. The same at k = 16π/L, where the dispersion is no longer linear (10⁻⁵).
// 5. A uniform pumped condensate settles at n* = n_s (P/γ − 1) (10⁻¹¹, rounding's floor ε/(λh)) and relaxes at the
//    rate γ (1 − γ/P) (10⁻⁵ relative, from 10⁻⁶ below n*).
// 6. A ring pumped from a state of winding one: the winding of the phase around the ring is one at every sampled
//    time (to rounding, 10⁻⁹).
// 7. In the ring's steady state the gain balances the loss, ∫ P_eff ρ = γ ∫ρ, to the splitting's order: the steady
//    imbalance falls by a factor in [3.5, 4.5] when the step is halved, and is below 10⁻⁵ at h = 0.01.

#include <algorithm>
#include <cmath>
#include <cstdio>

#include <calx/verification/check.hpp>

#include <physical_computing/fluids/superfluid.hpp>

using calx::verification::Suite;
using namespace physical_computing::fluids;
using Complex = std::complex<double>;

namespace {

// The time of the first zero of the density wave cos(kx) of amplitude a on a uniform condensate of density 1.
double first_zero(int mode, double h) {
  SuperfluidOptions o;
  o.n = 32, o.side = 32, o.interaction = 1, o.step = h;
  Superfluid f(o);
  const double k = 2 * Superfluid::pi() * mode / o.side, a = 1e-4;
  f.set([&](double x, double) { return Complex(1 + a * std::cos(k * x), 0); });
  auto amplitude = [&] {
    double s = 0;
    for (std::size_t j = 0; j < o.n; j++)
      for (std::size_t i = 0; i < o.n; i++) s += std::norm(f.field()[j * o.n + i]) * std::cos(k * f.x(i));
    return s;
  };
  double prev = amplitude(), t = 0;
  while (true) {
    f.step();
    const double cur = amplitude();
    if (cur <= 0) return t + h * prev / (prev - cur);
    prev = cur, t += h;
  }
}

double max_energy_departure(double h) {
  SuperfluidOptions o;
  o.n = 32, o.side = 32, o.interaction = 1, o.step = h;
  Superfluid f(o);
  const double L = o.side, tp = 2 * Superfluid::pi();
  f.set([&](double x, double y) { return (1 + 0.3 * std::cos(tp * x / L) * std::cos(2 * tp * y / L)) * std::exp(Complex(0, 0.5 * std::sin(tp * y / L))); });
  const double e0 = f.energy();
  double worst = 0;
  const auto steps = static_cast<std::size_t>(std::lround(3 / h));
  for (std::size_t n = 0; n < steps; n++) f.step(), worst = std::max(worst, std::abs(f.energy() - e0));
  return worst / std::abs(e0);
}

}  // namespace

int main() {
  Suite s;
  const double pi = Superfluid::pi();

  // 1. The norm.
  {
    SuperfluidOptions o;
    o.n = 32;
    Superfluid f(o);
    const double L = o.side;
    f.set([&](double x, double y) { return (1 + 0.5 * std::sin(2 * pi * x / L + 3 * std::cos(2 * pi * y / L))) * std::exp(Complex(0, std::cos(4 * pi * x / L))); });
    const double n0 = f.norm();
    f.step(300);
    s.check("norm kept without gain and loss", std::abs(f.norm() / n0 - 1), 1e-12);
  }

  // 2. The energy, second order.
  {
    const double e1 = max_energy_departure(0.02), e2 = max_energy_departure(0.01);
    std::printf("note  energy: largest relative departure %.3g at h = 0.02, %.3g at h = 0.01 (ratio %.3f)\n", e1, e2, e1 / e2);
    s.require("energy kept to second order (ratio in [3.5, 4.5], below 1e-5 at h = 0.01)", e1 / e2 > 3.5 && e1 / e2 < 4.5 && e2 < 1e-5);
  }

  // 3 and 4. Bogoliubov.
  for (int mode : {1, 8}) {
    const double k = 2 * pi * mode / 32.0, omega = std::sqrt(k * k + 0.25 * k * k * k * k);
    const double t0 = first_zero(mode, 5e-3);
    std::printf("note  Bogoliubov k = %.4f: zero at %.6f, π/(2ω) = %.6f\n", k, t0, pi / (2 * omega));
    s.check(mode == 1 ? "Bogoliubov dispersion, phonon regime (k = 2π/L)" : "Bogoliubov dispersion, beyond the phonons (k = 16π/L)",
            std::abs(t0 * 2 * omega / pi - 1), 1e-5);
  }

  // 5. A uniform pumped condensate.
  {
    SuperfluidOptions o;
    o.n = 8, o.side = 8, o.loss = 0.1, o.saturation = 1, o.step = 0.01;
    Superfluid f(o);
    std::fill(f.pump().begin(), f.pump().end(), 0.2);
    f.set([](double, double) { return Complex(std::sqrt(0.1), 0); });
    const double target = o.saturation * (0.2 / o.loss - 1), rate = o.loss * (1 - o.loss / 0.2);
    auto density = [&] { return std::norm(f.field()[0]); };
    f.step(static_cast<std::size_t>(700 / o.step));
    const double settled = std::abs(density() - target);
    // The rate, from a start 10⁻⁶ below n* (the linear regime, above the rounding floor).
    f.set([&](double, double) { return Complex(std::sqrt(target * (1 - 1e-6)), 0); });
    const double d1 = std::abs(density() - target);
    f.step(static_cast<std::size_t>(100 / o.step));
    const double measured = std::log(d1 / std::abs(density() - target)) / 100;
    std::printf("note  pumped condensate: |n − n*| %.2e after t = 700; rate %.10f (γ(1 − γ/P) = %.10f)\n", settled, measured, rate);
    s.check("uniform pumped condensate: n* = n_s (P/γ − 1) (to the rounding floor ε/(λh)) and the rate γ(1 − γ/P)",
            std::max(settled / 1e-11, std::abs(measured / rate - 1) / 1e-5), 1.0);
  }

  // 6 and 7. A pumped ring (32 × 32 points over 32 ξ₀), run to t = 40 at two steps.
  {
    auto ring = [&](double h, double& worst_winding, double& rho_max) {
      SuperfluidOptions o;
      o.n = 32, o.side = 32, o.loss = 1, o.saturation = 1, o.step = h;
      Superfluid f(o);
      const double R = 6.2, w = 1.5, P0 = 3;
      for (std::size_t j = 0; j < o.n; j++)
        for (std::size_t i = 0; i < o.n; i++) {
          const double r = std::hypot(f.x(i), f.x(j));
          f.pump()[j * o.n + i] = P0 * std::exp(-(r - R) * (r - R) / (w * w));
        }
      f.set([&](double x, double y) {
        const double r = std::hypot(x, y);
        return 0.1 * Complex(x, y) / R * std::exp(-(r - R) * (r - R) / 8);
      });
      worst_winding = 0;
      const auto chunk = static_cast<std::size_t>(std::lround(2.5 / h));
      for (int k = 0; k < 16; k++) f.step(chunk), worst_winding = std::max(worst_winding, std::abs(f.winding(R) - 1));
      rho_max = 0;
      for (const auto& v : f.field()) rho_max = std::max(rho_max, std::norm(v));
      Superfluid::Scale scale;
      const double op = 1.995e-12;  // the manuscript's switching time, s
      const auto a = f.account(scale, op);
      if (h < 0.015)
        std::printf("note  ring at t = %.0f: ρ_max %.4f; v/c at the ring %.3f (√2 ξ/R with ξ = 1/√(2gρ)); %.4g polaritons, pump ≥ %.3g W, ≥ %.3g J per "
                    "1.995 ps operation (the manuscript's target 5e-16 J); %zu of 7 boundaries missing\n",
                    f.time(), rho_max, (1 / R) / std::sqrt(o.interaction * rho_max), f.polaritons(scale), f.least_pump_power(scale), a.total(), a.missing().size());
      return std::abs(f.gain() / f.loss_rate() - 1);
    };
    double w1 = 0, w2 = 0, r1 = 0, r2 = 0;
    const double b1 = ring(0.02, w1, r1), b2 = ring(0.01, w2, r2);
    s.check("pumped ring: the phase winds once around the ring at every sampled time", std::max(w1, w2), 1e-9);
    std::printf("note  ring's steady gain/loss − 1: %.3g at h = 0.02, %.3g at h = 0.01 (ratio %.3f)\n", b1, b2, b1 / b2);
    s.require("pumped ring: gain balances loss in the steady state, to the splitting's second order (ratio in [3.5, 4.5], below 1e-5)",
              b1 / b2 > 3.5 && b1 / b2 < 4.5 && b2 < 1e-5);
  }
  return s.done();
}
