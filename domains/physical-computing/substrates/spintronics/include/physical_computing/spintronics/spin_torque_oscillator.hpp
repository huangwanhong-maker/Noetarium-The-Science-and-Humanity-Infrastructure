// A spin-torque nano-oscillator: the universal auto-oscillator of Slavin and Tiberkevich (2009, IEEE Trans. Magn.
// 45, 1875–1918), alone, injection-locked, coupled to a second one, and as a reservoir with virtual nodes after
// Torrejon et al. (2017, Nature 547, 428–431) (substrates/spintronics/README.md, simulator 1).
//
// The model. The oscillator's complex amplitude c (power p = |c|², dimensionless, the normalised amplitude of
// precession) obeys
//
//   ċ = −i ω(p) c − Γ₊(p) c + Γ₋(p) c + f(t) + ξ(t),
//   ω(p) = ω₀ + N p,   Γ₊(p) = Γ_G (1 + Q p),   Γ₋(p) = σ I (1 − p),
//
// with ω₀ the ferromagnetic resonance (rad/s), N the nonlinear frequency shift (rad/s), Γ_G the linear damping
// rate (1/s), Q the nonlinear damping, σ the spin-torque efficiency (1/(A s)) and I the current (A); f is an
// injected signal and ξ complex white noise with ⟨ξ(t) ξ*(t')⟩ = 2 D δ(t − t'). The threshold is
// I_th = Γ_G/σ; above it, with ζ = I/I_th, the stationary power is p₀ = (ζ − 1)/(ζ + Q), the frequency ω₀ + N p₀,
// and a departure of the power relaxes at the rate 2 Γ_G (ζ − 1) (derived from the equation by linearisation:
// ṗ = 2p(Γ₋ − Γ₊)). Below threshold the noise holds a mean power D/(Γ_G (1 − ζ)) to first order in p.
//
// Locking. A signal f e^{−i ω_e t} locks the oscillator when |ω(p₀) − ω_e| < (f/√p₀) √(1 + ν²),
// ν = N/(Γ_G (ζ + Q)) the dimensionless nonlinear frequency shift: the power's adiabatic response to the phase
// widens Adler's range (Adler 1946) by √(1 + ν²) (Slavin and Tiberkevich 2009, §VI). Two oscillators coupled by
// κ e^{iβ} c_other each: their phase difference χ obeys χ' = Δω − 2κ (cos β + ν sin β) sin χ in the same adiabatic
// reduction, so that they lock when |Δω| < 2κ |cos β + ν sin β|. The widening by √(1 + ν²) is reached only at the
// coupling phase tan β = ν; with an in-phase coupling (β = 0) it is absent. This corrects the family README's
// first plan, which stated the widening for electrical coupling without the phase.
//
// The reservoir. Torrejon et al. drove one oscillator with a current I_dc (1 + ε m_k u_n), each input u_n held
// for N_v virtual nodes of duration θ with a fixed random mask m_k ∈ {−1, +1}, and read the amplitude √p at the
// end of each node; the amplitude's relaxation, slower than θ, mixes the nodes and recent inputs. Here the same
// scheme is run, and beside it its *linear twin* (the oscillator's power equation linearised about p₀, driven by
// the same masked input) and a tapped delay line, through tyche::learning's shared benchmark.
//
// Integration: in the frame rotating at ω₀ (an exact change of variable, under which the white noise keeps its
// law), by the classical Runge–Kutta method with the noise's increment added at each step (fourth order without
// noise; weak order one with this additive noise); the step is the caller's, a fraction of 1/Γ_G and of 1/|N|. Noise: thermal, from calx's keyed stream, switchable (D = 0).
//
// Parameters are illustrative, of the order of a nano-pillar oscillator's (ω₀/2π = 5 GHz, Γ_G/2π = 50 MHz), not a
// measured device's; the energy per sample is I² R times its duration with a declared resistance.
//
// Limits: the auto-oscillator is a single-mode reduction of the macrospin (physis::electromagnetism) valid near
// threshold; it leaves out the angle dependence of the torque, the mode's shape, 1/f noise and the vortex core's
// dynamics of Torrejon's device. Checks: tests/check_spin_torque_oscillator.cpp.
#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::spintronics {

struct AutoOscillatorParameters {
  double resonance = 2 * std::numbers::pi * 5e9;          // ω₀, rad/s
  double nonlinear_shift = -2 * std::numbers::pi * 2e9;   // N, rad/s
  double damping_rate = 2 * std::numbers::pi * 50e6;      // Γ_G, 1/s
  double nonlinear_damping = 2;                           // Q
  double torque_efficiency = 2 * std::numbers::pi * 50e6 / 2e-3;  // σ, 1/(A s): I_th = 2 mA
  double noise = 0;                                       // D, 1/s
  double resistance = 100;                                // Ω, declared (an MTJ pillar's order)
};

class SpinTorqueOscillator final : public runtime::Backend {
 public:
  using complex = std::complex<double>;
  explicit SpinTorqueOscillator(AutoOscillatorParameters p = {}, double step = 0) : p_(p) {
    if (!(p.damping_rate > 0) || !(p.torque_efficiency > 0) || !(p.nonlinear_damping > -1) || p.noise < 0)
      throw std::invalid_argument("physical_computing::spintronics::SpinTorqueOscillator: positive damping and efficiency, Q > −1, D ≥ 0");
    dt_ = step > 0 ? step : 0.02 / std::max(p.damping_rate * 10, std::fabs(p.nonlinear_shift));
  }

  const AutoOscillatorParameters& parameters() const { return p_; }
  double threshold_current() const { return p_.damping_rate / p_.torque_efficiency; }
  double supercriticality(double current) const { return current / threshold_current(); }
  double stationary_power(double current) const {
    const double z = supercriticality(current);
    return z > 1 ? (z - 1) / (z + p_.nonlinear_damping) : 0.0;
  }
  double frequency(double power) const { return p_.resonance + p_.nonlinear_shift * power; }
  double power_relaxation_rate(double current) const { return 2 * p_.damping_rate * (supercriticality(current) - 1); }
  double subthreshold_power(double current) const { return p_.noise / (p_.damping_rate * (1 - supercriticality(current))); }
  double nu(double current) const { return p_.nonlinear_shift / (p_.damping_rate * (supercriticality(current) + p_.nonlinear_damping)); }
  // Half the locking range to an injected signal of amplitude f (1/s).
  double locking_half_range(double current, double f) const {
    const double n = nu(current);
    return f / std::sqrt(stationary_power(current)) * std::sqrt(1 + n * n);
  }
  // Half the mutual locking range of two such oscillators coupled by κ e^{iβ}.
  double mutual_locking_half_range(double current, double kappa, double beta) const {
    return 2 * kappa * std::fabs(std::cos(beta) + nu(current) * std::sin(beta));
  }

  // The amplitude in the frame rotating at ω₀ (c = a e^{−iω₀t}).
  complex amplitude() const { return a_; }
  void set_amplitude(complex a) { a_ = a; }
  double power() const { return std::norm(a_); }
  double step_size() const { return dt_; }

  // ȧ = (−i N p − Γ₊ + Γ₋) a + g, with g the injected signal in the rotating frame.
  complex rate(complex a, double current, complex g) const {
    const double p = std::norm(a);
    return complex(p_.torque_efficiency * current * (1 - p) - p_.damping_rate * (1 + p_.nonlinear_damping * p), -p_.nonlinear_shift * p) * a + g;
  }
  // One step of size dt with the current held and the injected signal g(t) given in the rotating frame.
  template <class Signal>
  void step(double current, Signal&& g, calx::random::Stream* noise) {
    complex xi(0, 0);
    if (p_.noise > 0) {
      if (!noise) throw std::invalid_argument("physical_computing::spintronics::SpinTorqueOscillator::step: a stream for the noise");
      const double sd = std::sqrt(p_.noise * dt_);
      xi = complex(sd * noise->normal(), sd * noise->normal());
    }
    const double h = dt_;
    const complex k1 = rate(a_, current, g(t_));
    const complex k2 = rate(a_ + 0.5 * h * k1, current, g(t_ + 0.5 * h));
    const complex k3 = rate(a_ + 0.5 * h * k2, current, g(t_ + 0.5 * h));
    const complex k4 = rate(a_ + h * k3, current, g(t_ + h));
    a_ += h / 6 * (k1 + 2.0 * k2 + 2.0 * k3 + k4) + xi;
    t_ += h;
  }
  void step(double current, calx::random::Stream* noise) {
    step(current, [](double) { return complex(0, 0); }, noise);
  }

  // Backend: one input (the current, A), one output (the power p).
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "spintronics", d.substrate = "spin-torque nano-oscillator";
    d.accepts = {tasks::Kind::filter, tasks::Kind::phenomenon};
    d.inputs = {{"current", "A"}};
    d.outputs = {{"normalised power p", "1"}};
    d.time_scale = 1 / p_.damping_rate;
    d.materials.materials = {{"cobalt", "CoFeB free and reference layers"}, {"magnesium", "MgO tunnel barrier"},
                             {"platinum group metals", "heavy-metal and seed layers (Pt, Ru)"}, {"tantalum", "buffer and capping layers"},
                             {"boron", "CoFeB"}, {"silicon metal", "the substrate and its CMOS"}};
    d.materials.hazards = {"cobalt compounds: sensitising, carcinogenic category 1B as dusts (EU CLP)"};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "Slavin and Tiberkevich's universal auto-oscillator (2009), in the frame rotating at ω₀; Torrejon et al. 2017 for the reservoir";
    d.limits = {"single-mode reduction near threshold", "torque's angle dependence left out", "no 1/f noise", "illustrative parameters"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, t_ = 0, a_ = complex(1e-3, 0), rng_ = calx::random::Stream(seed, 0x5770, 0, 0);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::spintronics::SpinTorqueOscillator::apply: one input, the current");
    const auto n = static_cast<long>(std::llround(duration / dt_));
    for (long k = 0; k < std::max(1L, n); k++) step(inputs[0], &rng_);
  }
  std::vector<double> read() const override { return {power()}; }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance pr;
    pr.kind = runtime::BackendKind::simulator, pr.family = "spintronics", pr.substrate = "spin-torque nano-oscillator";
    pr.model = "universal auto-oscillator (Slavin and Tiberkevich 2009)", pr.version = "0.1 (ADR 0076)", pr.seed = seed_;
    pr.conditions = {{"noise D (1/s)", p_.noise}, {"threshold current (A)", threshold_current()}};
    return pr;
  }

  // Joule energy of holding a current I for a time t (J), with the declared resistance.
  double joule_energy(double current, double duration) const { return current * current * p_.resistance * duration; }

 private:
  AutoOscillatorParameters p_;
  double dt_ = 0, t_ = 0;
  complex a_{1e-3, 0};
  std::uint64_t seed_ = 0;
  calx::random::Stream rng_{0, 0x5770, 0, 0};
};

// Two oscillators of one design coupled by κ e^{iβ}: ȧ₁ = r(a₁) + κ e^{iβ} a₂, ȧ₂ = r(a₂) + κ e^{iβ} a₁, the
// second detuned by Δω (in the frame rotating at the first's ω₀). Returns the mean rate of the phase difference
// over the last half of the run (zero when locked), from deterministic runs.
inline double mutual_phase_drift(const AutoOscillatorParameters& p, double current, double kappa, double beta, double detuning, double duration, double dt) {
  using complex = std::complex<double>;
  SpinTorqueOscillator o(p, dt);
  const complex k = std::polar(kappa, beta);
  complex a1(0.3, 0), a2(0.3, 0.1);
  auto r1 = [&](complex a) { return o.rate(a, current, 0.0); };
  auto r2 = [&](complex a) { return o.rate(a, current, 0.0) + complex(0, -detuning) * a; };
  auto f = [&](complex x1, complex x2, complex& d1, complex& d2) { d1 = r1(x1) + k * x2, d2 = r2(x2) + k * x1; };
  const long n = static_cast<long>(duration / dt);
  double unwrapped = 0, start = 0;
  double prev = std::arg(a1 * std::conj(a2));
  for (long s = 0; s < n; s++) {
    complex k1a, k1b, k2a, k2b, k3a, k3b, k4a, k4b;
    f(a1, a2, k1a, k1b);
    f(a1 + 0.5 * dt * k1a, a2 + 0.5 * dt * k1b, k2a, k2b);
    f(a1 + 0.5 * dt * k2a, a2 + 0.5 * dt * k2b, k3a, k3b);
    f(a1 + dt * k3a, a2 + dt * k3b, k4a, k4b);
    a1 += dt / 6 * (k1a + 2.0 * k2a + 2.0 * k3a + k4a), a2 += dt / 6 * (k1b + 2.0 * k2b + 2.0 * k3b + k4b);
    const double now = std::arg(a1 * std::conj(a2));
    double d = now - prev;
    if (d > std::numbers::pi) d -= 2 * std::numbers::pi;
    if (d < -std::numbers::pi) d += 2 * std::numbers::pi;
    unwrapped += d, prev = now;
    if (s == n / 2) start = unwrapped;
  }
  return (unwrapped - start) / ((n - n / 2) * dt);
}

// The reservoir of Torrejon et al.: states (rows: input samples; columns: virtual nodes) of the oscillator driven
// by I_dc (1 + ε m_k u_n), each node held for θ, the amplitude √p read at each node's end; and the linear twin's
// states, δp' = −2Γ_G(ζ − 1) δp + 2 p₀ σ (1 − p₀) δI, read as √p₀ + δp/(2√p₀), from the same drive.
struct VirtualNodeStates {
  calx::linalg::Rectangular oscillator, linear_twin;
  std::vector<double> mask;
};

inline VirtualNodeStates virtual_node_states(const AutoOscillatorParameters& p, std::span<const double> u, double bias_current, double depth,
                                             std::size_t nodes, double node_time, std::uint64_t seed) {
  SpinTorqueOscillator o(p);
  calx::random::Stream mask_rng(seed, 0x6d61736b, 0, 0), noise_rng(seed, 0x6e6f6973, 0, 0);
  VirtualNodeStates out;
  out.mask.resize(nodes);
  for (auto& m : out.mask) m = mask_rng.uniform() < 0.5 ? -1.0 : 1.0;
  out.oscillator = calx::linalg::Rectangular(u.size(), nodes);
  out.linear_twin = calx::linalg::Rectangular(u.size(), nodes);
  const double p0 = o.stationary_power(bias_current);
  if (!(p0 > 0)) throw std::invalid_argument("physical_computing::spintronics::virtual_node_states: a bias above threshold");
  o.set_amplitude(std::sqrt(p0));
  const double relax = o.power_relaxation_rate(bias_current), gain = 2 * p0 * p.torque_efficiency * (1 - p0);
  const auto sub = std::max<long>(1, static_cast<long>(std::llround(node_time / o.step_size())));
  const double h = node_time / static_cast<double>(sub);
  SpinTorqueOscillator stepper(p, h);
  stepper.set_amplitude(std::sqrt(p0));
  double dp = 0;
  const double decay = std::exp(-relax * node_time);
  for (std::size_t n = 0; n < u.size(); n++)
    for (std::size_t k = 0; k < nodes; k++) {
      const double I = bias_current * (1 + depth * out.mask[k] * u[n]);
      for (long s = 0; s < sub; s++) stepper.step(I, p.noise > 0 ? &noise_rng : nullptr);
      out.oscillator(n, k) = std::sqrt(stepper.power());
      // The twin's linear equation integrated exactly over the node.
      dp = dp * decay + gain * (I - bias_current) * (1 - decay) / relax;
      out.linear_twin(n, k) = std::sqrt(p0) + dp / (2 * std::sqrt(p0));
    }
  return out;
}

}  // namespace physical_computing::spintronics
