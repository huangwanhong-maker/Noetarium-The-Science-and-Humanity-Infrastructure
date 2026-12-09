// Checks of the spin-torque oscillator (spin_torque_oscillator.hpp).
//
// - Stationary power: at ζ = 1.5 and 3 a deterministic run settles at p₀ = (ζ − 1)/(ζ + Q) (relative 1e-6).
// - Frequency: the phase in the rotating frame turns at −N p₀, so the frequency is ω₀ + N p₀ (relative 1e-6).
// - Relaxation: a 1% departure of the power decays at 2Γ_G(ζ − 1) (relative 2e-2, the departure's own
//   nonlinear correction).
// - Noise below threshold: at ζ = 0.5 the mean power over 2·10⁵ steps is D/(Γ_G(1 − ζ)) (relative 0.1: 5 standard
//   errors of the time average plus the O(p) nonlinear correction, p ≈ 0.01).
// - Injection locking: the edge of locking to a weak signal, found by bisection on the detuning, is
//   (f/√p₀)√(1 + ν²) (relative 5e-2, the adiabatic reduction's error at f/Γ_p ≈ 0.05).
// - Mutual locking: with an in-phase coupling (β = 0) two oscillators lock up to |Δω| = 2κ, not widened by the
//   nonlinear shift; at tan β = ν up to 2κ√(1 + ν²) (relative 5e-2 each).
// - Reservoir (Torrejon's virtual nodes, 24 nodes, NARMA2 through tyche::learning): the memory capacity is at most
//   the number of nodes (Jaeger's bound); at a drive depth of 1% the oscillator and its linear twin give the same
//   held-out error within 5% (the linearisation's own regime); at a depth of 30% the comparison of the oscillator
//   with its twin and a delay line of 24 taps is reported.
// - Energy: the Joule energy per input sample is I² R N_v θ from the model's current.

#include <physical_computing/spintronics/spin_torque_oscillator.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <tyche/learning/readout.hpp>

#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <vector>

using namespace physical_computing;
using spintronics::AutoOscillatorParameters;
using spintronics::SpinTorqueOscillator;

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi;
  AutoOscillatorParameters p;
  for (double zeta : {1.5, 3.0}) {
    SpinTorqueOscillator o(p);
    const double I = zeta * o.threshold_current();
    o.set_amplitude({0.1, 0});
    const long n = static_cast<long>(40 / (p.damping_rate * (zeta - 1)) / o.step_size());
    for (long k = 0; k < n; k++) o.step(I, nullptr);
    s.check("stationary power at ζ = " + std::to_string(zeta).substr(0, 3) + " against (ζ − 1)/(ζ + Q)", o.power() / o.stationary_power(I) - 1, 1e-6);
    if (zeta == 3.0) {
      const double phase0 = std::arg(o.amplitude());
      double turned = 0, prev = phase0;
      for (long k = 0; k < 10000; k++) {
        o.step(I, nullptr);
        double d = std::arg(o.amplitude()) - prev;
        if (d > pi) d -= 2 * pi;
        if (d < -pi) d += 2 * pi;
        turned += d, prev = std::arg(o.amplitude());
      }
      const double omega = p.resonance - turned / (10000 * o.step_size());
      s.check("frequency against ω₀ + N p₀", omega / o.frequency(o.stationary_power(I)) - 1, 1e-6);
      // Relaxation of a 1% departure.
      const double p0 = o.stationary_power(I);
      o.set_amplitude({std::sqrt(1.01 * p0), 0});
      const double t1 = 0.5 / o.power_relaxation_rate(I);
      const long m = static_cast<long>(t1 / o.step_size());
      for (long k = 0; k < m; k++) o.step(I, nullptr);
      const double rate = -std::log((o.power() - p0) / (0.01 * p0)) / (m * o.step_size());
      s.check("relaxation of the power at 2Γ_G(ζ − 1)", rate / o.power_relaxation_rate(I) - 1, 2e-2);
    }
  }
  // Noise below threshold.
  {
    AutoOscillatorParameters q = p;
    q.noise = 0.01 * q.damping_rate * 0.5;  // ⟨p⟩ ≈ 0.01
    SpinTorqueOscillator o(q, 0.02 / q.damping_rate);
    const double I = 0.5 * o.threshold_current();
    calx::random::Stream rng(7, 1, 0, 0);
    o.set_amplitude({0, 0});
    for (int k = 0; k < 2000; k++) o.step(I, &rng);
    double sum = 0;
    const int n = 200000;
    for (int k = 0; k < n; k++) o.step(I, &rng), sum += o.power();
    s.check("noise below threshold: ⟨p⟩ against D/(Γ_G(1 − ζ))", (sum / n) / o.subthreshold_power(I) - 1, 0.1);
  }
  // Injection locking.
  {
    SpinTorqueOscillator o(p);
    const double I = 2 * o.threshold_current(), p0 = o.stationary_power(I);
    const double f = 0.01 * o.power_relaxation_rate(I) * std::sqrt(p0);  // weak: f/√p₀ = 0.01 Γ_p
    const double w0 = o.frequency(p0);
    auto drift = [&](double detuning) {
      SpinTorqueOscillator q(p);
      q.set_amplitude({std::sqrt(p0), 0});
      const double we = w0 + detuning;  // the signal's frequency
      auto g = [&](double t) { return std::polar(f, -(we - p.resonance) * t); };
      const double T = 400 / o.power_relaxation_rate(I);
      const long n = static_cast<long>(T / q.step_size());
      // the oscillator's phase relative to the signal's
      double prev = std::arg(q.amplitude() * std::conj(g(0))), turned = 0, half = 0;
      for (long k = 0; k < n; k++) {
        q.step(I, g, nullptr);
        const double now = std::arg(q.amplitude() * std::conj(g((k + 1) * q.step_size())));
        double d = now - prev;
        if (d > pi) d -= 2 * pi;
        if (d < -pi) d += 2 * pi;
        turned += d, prev = now;
        if (k == n / 2) half = turned;
      }
      return std::fabs(turned - half) / ((n - n / 2) * q.step_size());
    };
    const double predicted = o.locking_half_range(I, f);
    double lo = 0.5 * predicted, hi = 1.5 * predicted;
    for (int it = 0; it < 14; it++) {
      const double mid = 0.5 * (lo + hi);
      (drift(mid) < 1e-3 * predicted ? lo : hi) = mid;
    }
    std::printf("      locking: ν = %.3f, the edge at %.4e rad/s against Adler's %.4e and the widened %.4e\n", o.nu(I), 0.5 * (lo + hi),
                f / std::sqrt(p0), predicted);
    s.check("injection locking: the edge against (f/√p₀)√(1 + ν²)", 0.5 * (lo + hi) / predicted - 1, 5e-2);
  }
  // Mutual locking.
  {
    SpinTorqueOscillator o(p);
    const double I = 2 * o.threshold_current(), kappa = 0.025 * o.power_relaxation_rate(I);
    for (double beta : {0.0, std::atan(o.nu(I))}) {
      const double predicted = o.mutual_locking_half_range(I, kappa, beta);
      double lo = 0.3 * predicted, hi = 1.7 * predicted;
      for (int it = 0; it < 14; it++) {
        const double mid = 0.5 * (lo + hi);
        const double d = spintronics::mutual_phase_drift(p, I, kappa, beta, mid, 600 / o.power_relaxation_rate(I), o.step_size());
        (std::fabs(d) < 1e-3 * predicted ? lo : hi) = mid;
      }
      s.check(std::string("mutual locking: edge at ") + (beta == 0 ? "β = 0 against 2κ" : "tan β = ν against 2κ√(1 + ν²)"), 0.5 * (lo + hi) / predicted - 1, 5e-2);
    }
  }
  // Reservoir.
  {
    calx::random::Stream rng(99, 2, 0, 0);
    const std::size_t T = 1600, nodes = 24;
    std::vector<double> u(T), drive(T);
    for (std::size_t t = 0; t < T; t++) u[t] = 0.5 * rng.uniform(), drive[t] = 4 * (u[t] - 0.25);
    const auto y = tyche::learning::narma(u, 2);
    const tyche::learning::Split split{100, 1100};
    SpinTorqueOscillator o(p);
    const double I = 2 * o.threshold_current();
    const double theta = 0.4 / o.power_relaxation_rate(I);
    auto small = spintronics::virtual_node_states(p, drive, I, 0.01, nodes, theta, 5);
    const auto cs = tyche::learning::compare(small.oscillator, small.linear_twin, u, y.y, split, nodes, 1e-10);
    s.check("reservoir: at 1% depth the oscillator and its linear twin agree", cs.system / cs.linear_twin - 1, 5e-2);
    auto big = spintronics::virtual_node_states(p, drive, I, 0.3, nodes, theta, 5);
    const auto mc = tyche::learning::memory_capacity(big.oscillator, drive, {30, 1100}, 30, 1e-8);
    s.require("reservoir: memory capacity at most the number of nodes", mc.total <= nodes + 0.5,
              "MC = " + std::to_string(mc.total));
    const auto cb = tyche::learning::compare(big.oscillator, big.linear_twin, u, y.y, split, nodes, 1e-8);
    std::printf("      reservoir at 30%% depth, NARMA2: oscillator %.4f, linear twin %.4f, delay line %.4f; oscillator wins: %s (gain %.3f)\n",
                cb.system, cb.linear_twin, cb.delay_line, cb.system_wins() ? "yes" : "no", cb.gain());
    s.require("reservoir: the comparison is computed on one split for the three", std::isfinite(cb.system) && std::isfinite(cb.linear_twin) && std::isfinite(cb.delay_line));
    s.check("energy: Joule energy per sample against I² R N θ", o.joule_energy(I, nodes * theta) / (I * I * p.resistance * nodes * theta) - 1, 1e-15);
    std::printf("      energy per input sample: %.3e J at I = %.2f mA, R = %.0f ohm, %zu nodes of %.3e s\n", o.joule_energy(I, nodes * theta), I * 1e3,
                p.resistance, nodes, theta);
  }
  return s.done();
}
