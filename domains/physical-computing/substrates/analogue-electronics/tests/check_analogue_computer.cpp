// Checks of the electronic analogue computer (analogue_computer.hpp).
//
// - Compilation: Lorenz's system compiled at its fastest realisable speed runs, ideal, as the direct integration of
//   physis's Lorenz field with the same problem-time step (1e-9 relative over two time units); every weight within the
//   largest gain, and the largest equal to it.
// - Scaling invariance: compiled with other bounds and half the speed, the problem-time trajectory is the same
//   (1e-10 relative).
// - Finite DC gain: the harmonic oscillator of two integrators decays as e^{−d t/τ'} at frequency 1/τ', d = 1/A₀,
//   τ' = τ(1 + 1/A₀), the whole state to 1e-8 over thirty periods.
// - Leaks and Lyapunov exponents: on the compiled Lorenz machine with A₀ = 10³ the sum of the exponents equals the
//   leaky divergence (τ/τ')·div − Σd_i/(τ'α), and ideal it equals −(σ + 1 + b), each to 1e-7 relative at a step of
//   0.0025 time units (the Runge–Kutta error of the contracting direction); λ₁ lies within 0.02 of the monograph's
//   0.912278 (ch. 80, finite-time estimates both). Reported: λ₁ as A₀ falls.
// - Finite gain–bandwidth: the error against the ideal run over half a time unit falls as 1/GBW from 100 kHz to 10 MHz
//   at τ = 1 ms (log-log slope −1 within 0.1).
// - Saturation: bounds too small for Lorenz's attractor clip steps, counted; adequate bounds clip none.
// - Offsets: an integrator with no inputs and an offset o ramps as o t/τ (1e-12).
// - Thermal noise: an integrator closed on itself through a resistor has the stationary variance of its discrete
//   scheme, D h / (1 − φ²), φ the Runge–Kutta factor (four standard errors, batch means), which is kT/(C V_ref²) with
//   its first-order bias z = h/τ, to z².
// - Reported: the time a machine with 1% tolerance stays within one problem unit of the ideal; the
//   op-amps of the Lorenz netlist and the energy per problem time unit at declared, illustrative figures beside a
//   digital Runge–Kutta step at declared figures.

#include <physical_computing/analogue/analogue_computer.hpp>
#include <physical_computing/computer/wallplug.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing;
using namespace physical_computing::analogue;

namespace {

const std::vector<double> lorenz_bounds = {25, 35, 60};
const std::vector<double> lorenz_start = {1, 1, 20};

AnalogueComputer lorenz_machine(double speed_fraction, std::vector<double> bounds, NonIdealities ni = {}, double h_problem = 1e-3) {
  const double tau = 1e-3;
  const auto P = lorenz_system();
  const double speed = speed_fraction * fastest_speed(P, bounds, tau, 10);
  auto c = compile(P, bounds, lorenz_start, speed, tau);
  MachineOptions o;
  o.time_constant = tau, o.step = h_problem / speed, o.nonideal = ni;
  return AnalogueComputer(c.netlist, o, c.scaling);
}

double batch_se(const std::vector<double>& x, double& mean) {
  const std::size_t B = 50, L = x.size() / B;
  std::vector<double> m(B, 0.0);
  for (std::size_t b = 0; b < B; b++)
    for (std::size_t k = 0; k < L; k++) m[b] += x[b * L + k] / L;
  mean = 0;
  for (double v : m) mean += v / B;
  double var = 0;
  for (double v : m) var += (v - mean) * (v - mean) / (B - 1);
  return std::sqrt(var / B);
}

}  // namespace

int main() {
  calx::verification::Suite suite;
  const double div_lorenz = -(10 + 1 + 8.0 / 3);

  // ---- compilation and scaling -------------------------------------------------------------------------------------
  {
    auto m = lorenz_machine(1.0, lorenz_bounds);
    suite.check("compiled Lorenz: largest weight equals the largest gain", m.netlist().largest_weight() - 10, 1e-12);
    physis::dynamics::Lorenz L;
    physis::dynamics::State x = lorenz_start;
    double worst = 0;
    std::size_t k = 0;
    m.run(2.0 / m.scaling().speed, [&](double, const State& p) {
      physis::dynamics::rk4_step(L, 1e-3 * k, x, 1e-3);
      k++;
      for (int i = 0; i < 3; i++) worst = std::max(worst, std::fabs(p[i] - x[i]) / 50);
    });
    suite.check("compiled Lorenz, ideal: the direct integration (relative, two time units)", worst, 1e-9);

    auto m2 = lorenz_machine(0.5, {30, 40, 70});
    auto m1 = lorenz_machine(1.0, lorenz_bounds);
    std::vector<State> a, b;
    m1.run(1.0 / m1.scaling().speed, [&](double, const State& p) { a.push_back(p); });
    m2.run(1.0 / m2.scaling().speed, [&](double, const State& p) { b.push_back(p); });
    double ws = 0;
    for (std::size_t i = 0; i < std::min(a.size(), b.size()); i++)
      for (int j = 0; j < 3; j++) ws = std::max(ws, std::fabs(a[i][j] - b[i][j]) / 50);
    suite.require("scaling invariance: same number of problem-time steps", a.size() == b.size());
    suite.check("scaling invariance: other bounds, half the speed (relative)", ws, 1e-10);
  }

  // ---- finite DC gain: the harmonic oscillator ---------------------------------------------------------------------
  {
    Netlist n(2);
    n.connect(0, n.output(1), 1.0);
    n.connect(1, n.output(0), -1.0);
    n.integrator(0).initial = 0.8;
    MachineOptions o;
    o.time_constant = 1.0, o.step = 0.0025, o.nonideal.dc_gain = 1e4;
    AnalogueComputer m(n, o);
    const double T = 30 * 2 * std::numbers::pi;
    m.run(T);
    const double d = 1e-4, tp = 1 + 1e-4, t = m.time();
    const double ex = 0.8 * std::exp(-d * t / tp) * std::cos(t / tp), ey = -0.8 * std::exp(-d * t / tp) * std::sin(t / tp);
    // The Runge–Kutta phase error is about T h⁴/120 of the amplitude: 6e-11 here.
    suite.check("finite DC gain: harmonic oscillator decays as e^{−dt/τ'} at frequency 1/τ'", std::max(std::fabs(m.state()[0] - ex), std::fabs(m.state()[1] - ey)), 1e-9);
  }

  // ---- Lyapunov exponents ------------------------------------------------------------------------------------------
  {
    // The sum identity at a step of 0.0025 time units: the Runge–Kutta error of the most contracting direction's growth,
    // about (λ₃h)⁵/120 per step, is then near 1e-8 of the sum.
    auto ideal = lorenz_machine(1.0, lorenz_bounds);
    const double a = ideal.scaling().speed;
    physis::dynamics::LyapunovOptions ls;
    ls.step = 0.0025 / a, ls.transient = 5 / a, ls.time = 20 / a;
    auto f = [&](double t, const State& z, State& dz) { ideal.field(t, z, dz); };
    const auto s0 = physis::dynamics::lyapunov_spectrum(f, ideal.state(), ls);
    suite.check("Lyapunov, ideal machine: sum equals −(σ + 1 + b) (relative)", (s0.exponents[0] + s0.exponents[1] + s0.exponents[2]) / a / div_lorenz - 1, 1e-7);
    {
      NonIdealities ni;
      ni.dc_gain = 1e3;
      auto m = lorenz_machine(1.0, lorenz_bounds, ni);
      auto g = [&](double t, const State& z, State& dz) { m.field(t, z, dz); };
      const auto s2 = physis::dynamics::lyapunov_spectrum(g, m.state(), ls);
      double sum = 0, leaks = 0;
      for (int i = 0; i < 3; i++) sum += s2.exponents[i] / a, leaks += m.leak(i) / m.effective_time_constant(i);
      const double expect = (1e-3 / m.effective_time_constant(0)) * div_lorenz - leaks / a;
      suite.check("Lyapunov, A₀ = 10³: sum equals the leaky divergence (τ/τ')·div − Σd/(τ'α) (relative)", sum / expect - 1, 1e-7);
    }

    physis::dynamics::LyapunovOptions lo;
    lo.step = 0.01 / a, lo.transient = 20 / a, lo.time = 600 / a;
    const auto sp = physis::dynamics::lyapunov_spectrum(f, ideal.state(), lo);
    std::vector<double> lam(3);
    for (int i = 0; i < 3; i++) lam[i] = sp.exponents[i] / a;
    std::printf("info  Lyapunov exponents of the ideal machine over 600 time units: %.6f, %.6f, %.6f; D_KY %.6f (the monograph: 0.912278, −0.010238, −14.568604; 2.061917)\n",
                lam[0], lam[1], lam[2], physis::dynamics::kaplan_yorke(lam));
    suite.check("Lyapunov, ideal machine: λ₁ against the monograph's 0.912278 (finite-time estimates)", lam[0] - 0.912278, 0.02);
    for (double A0 : {1e4, 1e3, 3e2, 1e2}) {
      NonIdealities ni;
      ni.dc_gain = A0;
      auto m = lorenz_machine(1.0, lorenz_bounds, ni);
      auto g = [&](double t, const State& z, State& dz) { m.field(t, z, dz); };
      physis::dynamics::LyapunovOptions l2 = lo;
      l2.count = 1, l2.time = 200 / a;
      std::printf("info  A₀ = %.0e (leak of the largest integrator %.3f): λ₁ = %.4f over 200 time units\n", A0, m.leak(1), physis::dynamics::lyapunov_spectrum(g, m.state(), l2).exponents[0] / a);
    }
  }

  // ---- finite gain–bandwidth ---------------------------------------------------------------------------------------
  {
    // A problem-time step of 2e-5 (86 ns of machine time) resolves the lags down to the 1.75e-7 s of 10 MHz.
    auto ideal = lorenz_machine(1.0, lorenz_bounds, {}, 2e-5);
    const double horizon = 0.5 / ideal.scaling().speed;
    ideal.run(horizon);
    const auto xi = ideal.problem_values();
    std::vector<double> gbw = {1e5, 1e6, 1e7}, err;
    for (double g : gbw) {
      NonIdealities ni;
      ni.gain_bandwidth = g;
      auto m = lorenz_machine(1.0, lorenz_bounds, ni, 2e-5);
      m.run(horizon);
      const auto x = m.problem_values();
      double e = 0;
      for (int i = 0; i < 3; i++) e = std::isnan(x[i]) ? NAN : std::max(e, std::fabs(x[i] - xi[i]));
      err.push_back(e);
    }
    const double slope = (std::log(err[2]) - std::log(err[0])) / (std::log(gbw[2]) - std::log(gbw[0]));
    std::printf("info  finite GBW over half a time unit: errors %.3e, %.3e, %.3e at 100 kHz, 1 MHz, 10 MHz (τ = 1 ms)\n", err[0], err[1], err[2]);
    suite.check("finite GBW: the error falls as 1/GBW (slope + 1)", slope + 1, 0.1);
  }

  // ---- saturation --------------------------------------------------------------------------------------------------
  {
    NonIdealities ni;
    ni.saturation = true;
    auto small = lorenz_machine(1.0, {12, 35, 60}, ni);
    small.run(20 / small.scaling().speed);
    auto fine = lorenz_machine(1.0, lorenz_bounds, ni);
    fine.run(20 / fine.scaling().speed);
    std::printf("info  saturation over 20 time units: bound 12 on x clips %zu steps (largest excursion %.3f); bound 25 clips %zu (largest %.3f)\n", small.saturated_steps(),
                small.largest_excursion(), fine.saturated_steps(), fine.largest_excursion());
    suite.require("saturation: bounds too small clip steps, counted; adequate bounds none", small.saturated_steps() > 0 && fine.saturated_steps() == 0);
  }

  // ---- offsets -----------------------------------------------------------------------------------------------------
  {
    Netlist n(1);
    MachineOptions o;
    o.time_constant = 0.01, o.step = 1e-4, o.nonideal.offset = {2e-4};
    AnalogueComputer m(n, o);
    m.run(0.5);
    suite.check("offset: a free integrator ramps as o t/τ", m.state()[0] - 2e-4 * m.time() / 0.01, 1e-12);
  }

  // ---- thermal noise: kT/C -----------------------------------------------------------------------------------------
  {
    Netlist n(1);
    n.connect(0, n.output(0), -1.0);
    MachineOptions o;
    o.time_constant = 1e-6, o.step = 2e-8, o.capacitance = 1e-12, o.reference_voltage = 1, o.nonideal.thermal_noise = true, o.seed = 3;
    AnalogueComputer m(n, o);
    m.run(2e-5);
    std::vector<double> x2;
    for (int k = 0; k < 400000; k++) {
      m.step(2e-8);
      x2.push_back(m.state()[0] * m.state()[0]);
    }
    double mean = 0;
    const double se = batch_se(x2, mean);
    const double z = 2e-8 / 1e-6, phi = 1 - z + z * z / 2 - z * z * z / 6 + z * z * z * z / 24;
    const double scheme = m.noise_intensity(0) * 2e-8 / (1 - phi * phi);
    const double ktc = physis::units::si::boltzmann * 300 / 1e-12;
    std::printf("info  kT/C: sampled variance %.4e V², the scheme's %.4e, kT/C %.4e (rms %.1f µV)\n", mean, scheme, ktc, 1e6 * std::sqrt(ktc));
    suite.check("thermal noise: the stationary variance of the scheme (z)", (mean - scheme) / se, 4);
    // Dh/(1 − φ²) = (kT/C) · 2z/(1 − e^{−2z}) to fifth order: kT/C (1 + z + z²/3 + …), z = h/τ.
    suite.check("thermal noise: the scheme's variance is kT/C with its first-order bias z = h/τ (to z²)", scheme / ktc - 1 - z, z * z);
  }

  // ---- reported: tolerance and cost --------------------------------------------------------------------------------
  {
    NonIdealities ni;
    ni.tolerance = 0.01;
    auto ideal = lorenz_machine(1.0, lorenz_bounds), tol = lorenz_machine(1.0, lorenz_bounds, ni);
    double t_apart = -1;
    std::vector<State> a;
    ideal.run(30 / ideal.scaling().speed, [&](double, const State& p) { a.push_back(p); });
    std::size_t k = 0;
    tol.run(30 / tol.scaling().speed, [&](double t, const State& p) {
      if (t_apart < 0 && k < a.size()) {
        double e = 0;
        for (int i = 0; i < 3; i++) e = std::max(e, std::fabs(p[i] - a[k][i]));
        if (e > 1) t_apart = t;
      }
      k++;
    });
    std::printf("info  1%% component tolerance: the run leaves the ideal by one problem unit at t = %.2f time units\n", t_apart);

    // Energy per problem time unit at declared, illustrative figures (not a datasheet's): an op-amp on ±15 V at 1.5 mA.
    MachineOptions o;
    o.opamp_power = 30 * 1.5e-3;
    const auto P = lorenz_system();
    const double tau = 1e-3, speed = fastest_speed(P, lorenz_bounds, tau, 10);
    auto c = compile(P, lorenz_bounds, lorenz_start, speed, tau);
    o.time_constant = tau;
    AnalogueComputer m(c.netlist, o, c.scaling);
    // Digital: a Runge–Kutta step of Lorenz in 32-bit floats, 33 multiplications and 32 additions (counted from the
    // field and the step), at 3.7 pJ and 0.9 pJ (Horowitz 2014, 45 nm; written from memory, to be checked), 100 steps per
    // time unit; the core only.
    const double digital = 100 * (33 * 3.7e-12 + 32 * 0.9e-12);
    computer::WallPlugAccount an, dg;
    an.add({"op-amps", computer::Boundary::core, m.energy_per_problem_time(), computer::Basis::declared, "illustrative: 45 mW per op-amp"});
    dg.add({"RK4 arithmetic", computer::Boundary::core, digital, computer::Basis::declared, "Horowitz 2014, 45 nm, from memory"});
    std::printf("info  Lorenz netlist: %zu integrators, %zu multipliers, %zu op-amps, %zu potentiometers; speed %.1f time units per second at τ = 1 ms\n", m.size(), m.netlist().multipliers(),
                m.netlist().operational_amplifiers(), m.netlist().potentiometers(), speed);
    std::printf("info  energy per problem time unit: analogue %.3e J at the illustrative figures, digital arithmetic %.3e J; the analogue machine's advantage %.2e×\n",
                m.energy_per_problem_time(), digital, computer::advantage(an, dg, 1, 1).ratio);
  }

  return suite.done();
}
