// Checks of physical_computing::spintronics::MemoryJunction (macrospin.hpp), the STT-MRAM cell.
//
// - Threshold: from θ₀ = 0.05 rad in the AP state, a current of 0.98 I_c0 does not switch the cell within 1 µs
//   (it relaxes back) and 1.02 I_c0 does, I_c0 = (4eα/(ħη)) E_b (Sun 2000).
// - Switching time at 2 I_c0 from θ₀ = 0.05 rad against physis's closed form (relative 1e-3, the step's error).
// - Write energy under a current source up to the switch against the quadrature I² ∫ R(θ)/θ̇(θ) dθ with the polar
//   rate θ̇ = γ/(1 + α²) (a − α B_K cos θ) sin θ (an independent method; relative 1e-3).
// - Under a voltage source (I = V/R(θ), the torque following the current), the switching time and the energy
//   against the quadratures ∫ dθ/θ̇ and V² ∫ dθ/(R θ̇) (relative 1e-3 each).
// - Write error rate: 1000 cells drawn from the thermal equilibrium of the AP well, written at 2 I_c0 for a pulse
//   whose predicted error rate is near 0.3, fail at the Boltzmann probability of an initial angle below θ*(t_p)
//   (within 3 binomial standard errors).
// - Retention at Δ = 60: the exact mean time between reversals lies within 3/Δ of twice Brown's asymptote.
// Printed: Δ, I_c0, the write energy at 2 I_c0, its ratio to Landauer's bound, the retention time, the 10-year loss
// and the read disturbance at 0.2 I_c0 for 10 ns.

#include <cmath>
#include <cstdio>
#include <numbers>

#include "calx/quadrature/gauss_kronrod.hpp"
#include "calx/verification/check.hpp"
#include "physical_computing/spintronics/macrospin.hpp"
#include "physis/statistical_mechanics/fluctuations.hpp"

using namespace physical_computing;
using spintronics::JunctionParameters;
using spintronics::MemoryJunction;

int main() {
  calx::verification::Suite s;
  const JunctionParameters p;
  const double ic = p.critical_current(), gp = p.gyromagnetic_ratio / (1 + p.damping * p.damping);
  const double th0 = 0.05;
  const physis::electromagnetism::Vec3 tilted{std::sin(th0), 0, -std::cos(th0)};
  std::printf("      Δ = %.3f, I_c0 = %.4e A, R_P = %.0f ohm, R_AP = %.0f ohm\n", p.stability(), ic, p.resistance(1), p.resistance(-1));
  // Threshold.
  {
    MemoryJunction below(p, 1e-12), above(p, 1e-12);
    below.set_magnetisation(tilted), above.set_magnetisation(tilted);
    const auto rb = below.write(0.98 * ic, 1e-6), ra = above.write(1.02 * ic, 1e-6);
    s.require("threshold: 0.98 I_c0 leaves the AP state (relaxing back)", !rb.switched && rb.final_projection < -std::cos(th0),
              "final m·p = " + std::to_string(rb.final_projection));
    s.require("threshold: 1.02 I_c0 switches within 1 µs", ra.switched && ra.final_projection > 0.99, "final m·p = " + std::to_string(ra.final_projection));
  }
  // Switching time and energy under a current source.
  const double I = 2 * ic, a = p.torque_field(I);
  {
    MemoryJunction j(p);
    j.set_magnetisation(tilted);
    const double ts = j.switching_time(I, th0);
    const auto r = j.write(I, ts * 1.2);
    s.check("current source: switching time at 2 I_c0 against the closed form", r.switching_time / ts - 1, 1e-3);
    MemoryJunction k(p);
    k.set_magnetisation(tilted);
    const auto e = k.write(I, ts);
    auto rate = [&](double th, double ai) { return gp * (ai - p.damping * p.anisotropy_field * std::cos(th)) * std::sin(th); };
    const double quad = I * I * calx::quadrature::integrate([&](double th) { return p.resistance(-std::cos(th)) / rate(th, a); }, th0, std::numbers::pi / 2, 1e-30, 1e-12).value;
    s.check("current source: write energy to the switch against I² ∫ R/θ̇ dθ", e.energy / quad - 1, 1e-3);
    std::printf("      write at 2 I_c0: %.3f ns, %.3e J to the switch (%.3e times Landauer's k_B T ln 2 at %.0f K)\n", ts * 1e9, e.energy,
                e.energy / physis::statistical_mechanics::landauer_bound(p.temperature), p.temperature);
    // Voltage source: the drive that gives 2 I_c0 at the AP resistance.
    const double V = I * p.resistance(-1);
    auto vrate = [&](double th) { return rate(th, p.torque_field(V / p.resistance(-std::cos(th)))); };
    const double tq = calx::quadrature::integrate([&](double th) { return 1 / vrate(th); }, th0, std::numbers::pi / 2, 1e-30, 1e-12).value;
    const double eq = V * V * calx::quadrature::integrate([&](double th) { return 1 / (p.resistance(-std::cos(th)) * vrate(th)); }, th0, std::numbers::pi / 2, 1e-30, 1e-12).value;
    MemoryJunction v(p), w(p);
    v.set_magnetisation(tilted), w.set_magnetisation(tilted);
    const auto rv = v.write(V, tq * 1.2, true);
    s.check("voltage source: switching time against ∫ dθ/θ̇", rv.switching_time / tq - 1, 1e-3);
    const auto rw = w.write(V, tq, true);
    s.check("voltage source: energy to the switch against V² ∫ dθ/(R θ̇)", rw.energy / eq - 1, 1e-3);
  }
  // Write error rate.
  {
    MemoryJunction j(p, 5e-13);
    const double tp = 0.5 * (j.switching_time(I, 0.0817) + j.switching_time(I, 0.0816));  // near WER 0.3 at Δ = 60
    const double predicted = j.write_error_rate(I, tp);
    calx::random::Stream rng(2026, 12, 9, 1);
    const int N = 1000;
    int fails = 0;
    for (int n = 0; n < N; n++) {
      j.set_magnetisation(j.thermal_state(false, rng));
      if (!j.write(I, tp).switched) fails++;
    }
    const double se = std::sqrt(predicted * (1 - predicted) / N);
    std::printf("      write error rate at 2 I_c0 for %.3f ns: %d of %d against %.4f\n", tp * 1e9, fails, N, predicted);
    s.check("write errors: thermal initial states fail at the Boltzmann probability of θ₀ < θ*", static_cast<double>(fails) / N - predicted, 3 * se);
  }
  // Retention.
  {
    MemoryJunction j(p);
    const double tr = j.retention_time(), brown = 2 * physis::electromagnetism::brown_escape_time(p.stability(), p.neel_time());
    s.check("retention: exact mean time between reversals against twice Brown's asymptote", tr / brown - 1, 3 / p.stability());
    const double year = 365.25 * 86400;
    std::printf("      retention: τ_N = %.3e s, mean time between reversals %.3e s (%.3e years); loss within 10 years %.3e; read disturbance at 0.2 I_c0 for 10 ns %.3e\n",
                p.neel_time(), tr, tr / year, j.retention_failure(10 * year), j.read_disturbance(0.2 * ic, 10e-9));
  }
  return s.done();
}
