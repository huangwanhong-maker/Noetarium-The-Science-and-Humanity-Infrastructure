// Checks of physical_computing::memristive::ConicalChannel (ionic_memristor.hpp), the Teorell–Meyer–Sievers cone.
//
// Closed forms and exact properties:
// - an uncharged cone is Ohmic, I = G₀ V with G₀ = 2F²D c_b π R_b R_t/(R T L), at ±0.5 V in its steady state, the salt
//   uniform (relative 1e-12);
// - in an uncharged cylinder a perturbation of the salt decays at the rate D π²/L² (relative 2e-3: the time step's
//   λ dt/2 and the grid's second-order error);
// - the instantaneous conductance at equilibrium equals F D/(V_T ∫ dx/(A n_eq)) by Gauss–Kronrod quadrature
//   (relative 1e-3, the midpoint rule's error on the grid);
// - with a uniform fixed charge (X′ = 0) the salt never leaves equilibrium under a sinusoidal drive and the current
//   is G_eq V throughout: no memory, the loop a line (relative 1e-12).
// An independent method:
// - the steady currents of the charged cone at ±0.5 V by relaxing the time-dependent model equal those of shooting on
//   the steady ODE with Brent's method (relative 1e-3 on 100 cells; the error falls fourfold on 200, second order);
//   the cone rectifies, salt accumulating when cations enter through the tip.
// Memory (the monograph's ch. 38, Kamsma mechanism):
// - the lobes' area peaks near ω τ_diff = 1 with τ_diff = L²/(12D) and collapses at ω τ_diff = 0.01 and 100 (both
//   below a tenth of the peak);
// - at V = 0 the current is not zero while the salt is polarised: its residual at ω τ_diff = 1 is more than a hundred
//   times the grid's floor (a finding against the monograph's I_diff = 0 at V = 0).
// Printed: the slowest relaxation of the cone's salt against L²/(12D) and L²/(π²D); the noise-limited read of one
// pore against the EC6 operating point.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

#include "calx/verification/check.hpp"
#include "physical_computing/memristive/ionic_memristor.hpp"

using namespace physical_computing;
using memristive::ConicalChannel;
using memristive::ConicalChannelParameters;

namespace {
struct Loop {
  double lobes = 0, peak = 0, residual = 0;  // Σ |lobe area|, max |I|, |I| at the last V = 0
};
// Drives V₀ sin ωt from equilibrium until three diffusion times have passed (at least two periods) and measures the
// last period.
Loop sweep(ConicalChannel& ch, double v0, double omega_tau) {
  const double tau = ch.kamsma_time(), w = omega_tau / tau, T = 2 * std::numbers::pi / w;
  ch.reset(0);
  const std::size_t n = std::max<std::size_t>(200, static_cast<std::size_t>(std::ceil(T / (tau / 20))));
  const std::size_t n_even = n + (n % 2);
  const double dt = T / static_cast<double>(n_even);
  const std::size_t periods = std::max<std::size_t>(2, static_cast<std::size_t>(std::ceil(3 * ch.diffusion_time() / T)) + 1);
  Loop out;
  double half[2] = {0, 0}, i_prev = 0, v_prev = 0;
  for (std::size_t per = 0; per < periods; per++)
    for (std::size_t k = 0; k < n_even; k++) {
      const double v = v0 * std::sin(w * dt * static_cast<double>(per * n_even + k + 1));
      ch.step(v, dt);
      const double i = ch.current(v);
      if (per + 1 == periods) half[k < n_even / 2] += 0.5 * (i + i_prev) * (v - v_prev), out.peak = std::max(out.peak, std::abs(i));
      i_prev = i, v_prev = v;
    }
  out.lobes = std::abs(half[0]) + std::abs(half[1]);
  out.residual = std::abs(ch.current(0.0));
  return out;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  ConicalChannelParameters base;  // 100 cells

  // Closed forms and exact properties.
  {
    ConicalChannelParameters p = base;
    p.surface_charge = 0;
    ConicalChannel ch(p);
    double worst = 0;
    for (double v : {0.5, -0.5}) {
      ch.reset(0);
      ch.hold(v, 2 * ch.diffusion_time(), ch.kamsma_time() / 10);
      worst = std::max(worst, std::abs(ch.current(v) / (ch.uncharged_conductance() * v) - 1));
      for (double n : ch.salt()) worst = std::max(worst, std::abs(n / (2 * p.bulk_concentration) - 1));
    }
    s.check("uncharged cone: Ohmic with G₀ = 2F²D c_b π R_b R_t/(R T L), the salt uniform", worst, 1e-12);
  }
  {
    ConicalChannelParameters p = base;
    p.surface_charge = 0, p.tip_radius = p.base_radius;
    ConicalChannel ch(p);
    for (std::size_t k = 0; k < p.cells; k++) ch.salt()[k] = 2 * p.bulk_concentration * (1 + 0.01 * std::sin(std::numbers::pi * ch.centres()[k] / p.length));
    const double t1 = ch.first_mode_time(), dt = t1 / 1000;
    auto deviation = [&] {
      double m = 0;
      for (double n : ch.salt()) m = std::max(m, std::abs(n - 2 * p.bulk_concentration));
      return m;
    };
    ch.hold(0, t1, dt);
    const double d1 = deviation();
    ch.hold(0, t1, dt);
    const double rate = std::log(d1 / deviation()) / t1;
    s.check("uncharged cylinder: the salt relaxes at D π²/L²", rate * t1 - 1, 2e-3);
  }
  {
    ConicalChannel ch(base);
    const double g = ch.current(1e-3) / 1e-3;
    std::printf("      instantaneous conductance at equilibrium %.6e S (quadrature %.6e S; uncharged %.6e S)\n", g, ch.equilibrium_conductance(),
                ch.uncharged_conductance());
    s.check("charged cone: the instantaneous conductance at equilibrium is F D/(V_T ∫ dx/(A n_eq))", g / ch.equilibrium_conductance() - 1, 1e-3);
  }
  {
    ConicalChannelParameters p = base;
    p.uniform_charge = true;
    ConicalChannel ch(p);
    const double g = ch.current(1.0), tau = ch.kamsma_time();  // the grid's conductance at equilibrium
    double worst = 0;
    for (int k = 1; k <= 2000; k++) {
      const double v = 0.5 * std::sin(k / 100.0);  // ω τ_diff = 1, a hundred steps per τ_diff
      ch.step(v, tau / 100);
      if (v != 0) worst = std::max(worst, std::abs(ch.current(v) / (g * v) - 1));
      for (std::size_t c = 0; c < p.cells; c++) worst = std::max(worst, std::abs(ch.salt()[c] / ch.equilibrium(ch.centres()[c]) - 1));
    }
    s.check("uniform fixed charge (X′ = 0): no memory, the salt stays at equilibrium and I = G_eq V", worst, 1e-12);
  }

  // The steady state by an independent method.
  {
    double err[2] = {0, 0}, shoot[2] = {0, 0};
    for (int i = 0; i < 2; i++) {
      const double v = i == 0 ? 0.5 : -0.5;
      ConicalChannel ch(base);
      ch.relax(v, ch.kamsma_time() / 2, 1e-13);
      shoot[i] = ch.shooting_current(v);
      err[i] = ch.current(v) / shoot[i] - 1;
    }
    std::printf("      steady currents at ±0.5 V: %.6e A and %.6e A (shooting); relaxation on 100 cells off by %.2e and %.2e\n", shoot[0], shoot[1], err[0],
                err[1]);
    s.check("charged cone: steady currents at ±0.5 V agree with shooting on the steady ODE", std::max(std::abs(err[0]), std::abs(err[1])), 1e-3);
    ConicalChannelParameters fine = base;
    fine.cells = 200;
    ConicalChannel ch(fine);
    ch.relax(-0.5, ch.kamsma_time() / 2, 1e-13);
    const double ratio = err[1] / (ch.current(-0.5) / shoot[1] - 1);
    std::printf("      error on 100 cells over that on 200: %.3f; rectification |I(−0.5 V)|/|I(+0.5 V)| = %.4f\n", ratio, std::abs(shoot[1] / shoot[0]));
    s.check("charged cone: the steady error is second order in the grid (ratio 4)", ratio / 4 - 1, 0.1);
    s.require("charged cone: it rectifies, conducting more when cations enter through the tip (V < 0)", std::abs(shoot[1] / shoot[0]) > 1.1);
  }

  // Memory.
  {
    ConicalChannel ch(base);
    ch.relax(0.0, ch.kamsma_time() / 2, 1e-14);
    const double floor = std::abs(ch.current(0.0));
    const double scan[] = {0.01, 0.1, 0.5, 1.0, 2.0, 10.0, 100.0};
    std::vector<Loop> loops;
    double best = 0, best_wt = 0;
    for (double wt : scan) {
      loops.push_back(sweep(ch, 0.5, wt));
      const auto& l = loops.back();
      std::printf("      ω τ_diff = %6.2f: lobes %.4e of I_peak V₀, residual at V = 0 %.3e of I_peak\n", wt, l.lobes / (l.peak * 0.5), l.residual / l.peak);
      if (l.lobes / l.peak > best) best = l.lobes / l.peak, best_wt = wt;
    }
    const double low = loops.front().lobes / loops.front().peak, high = loops.back().lobes / loops.back().peak;
    s.require("memory: the lobes peak within a factor 2 of ω τ_diff = 1 and collapse at 0.01 and 100", best_wt >= 0.5 && best_wt <= 2 && low < best / 10 && high < best / 10);
    const Loop& one = loops[3];
    std::printf("      residual at V = 0, ω τ_diff = 1: %.3e A against the grid's floor %.3e A\n", one.residual, floor);
    s.require("pinch: at V = 0 the current of a polarised cone is not zero (residual above 100 times the floor)", one.residual > 100 * floor);
  }

  // Printed: the cone's slowest relaxation and the noise-limited read.
  {
    ConicalChannel ref(base);
    ref.relax(0.0, ref.kamsma_time() / 2, 1e-14);
    const double m_eq = ref.mean_salt();
    ConicalChannel ch(base);
    ch.relax(-0.5, ch.kamsma_time() / 2, 1e-12);
    const double tau = ch.kamsma_time(), dt = tau / 400;
    ch.hold(0, 6 * tau, dt);
    const double d1 = ch.mean_salt() - m_eq;
    ch.hold(0, 2 * tau, dt);
    const double rate = std::log(d1 / (ch.mean_salt() - m_eq)) / (2 * tau);
    std::printf("      the cone's salt relaxes as L²/(%.2f D) (Kamsma's τ_diff: L²/(12 D); a uniform channel: L²/(%.2f D))\n", 12 * rate * tau,
                std::numbers::pi * std::numbers::pi);
    const double g = ch.equilibrium_conductance(), kt = physis::units::si::boltzmann * base.temperature, v = 0.2;
    // Johnson noise of the pore over a window τ, σ² = 4 k_B T G/(2τ), held to the quantisation noise of b bits over the
    // read current, (G V/2^b)²/12: τ = 24 k_B T 4^b/(G V²), the energy G V² τ = 24 k_B T 4^b whatever G (the monograph's
    // ch. 38 precision bound with η_per = 1).
    for (int bits : {4, 6, 8}) {
      const double t_read = 24 * kt * std::pow(4.0, bits) / (g * v * v);
      std::printf("      one pore read at 0.2 V to %d bits against Johnson noise: %.3e s, %.3e J; EC6's 20 ns read at 2.5 µS needs %.0f pores in parallel\n",
                  bits, t_read, g * v * v * t_read, 2.5e-6 / g);
    }
  }
  return s.done();
}
