// An electronic analogue computer: Shannon's general-purpose analogue computer as a netlist of summing integrators,
// multipliers and coefficient potentiometers, in machine units, with its non-idealities switchable
// (substrates/analogue-electronics/README.md, simulator 1).
//
// The machine. Every quantity is a voltage in machine units X = V / V_ref, |X| ≤ 1 (V_ref the reference, the rails).
// An integrator of time constant τ = R₀C sums weighted signals: τ dX_i/dt = Σ_k w_ik S_k, the weights set by
// potentiometers and input resistors (|w| ≤ the largest input gain). A signal is an integrator's output, a product
// of two signals (a multiplier), or the reference (the constant 1). Shannon (1941) showed that such machines generate
// the solutions of polynomial (more generally, differentially algebraic) systems; Graça and Costa (2003) made the
// statement precise. The sign of a weight is taken as given (inverters ideal).
//
// Compilation (Ulmann 2022, ch. 4, amplitude and time scaling; from memory, to be checked). A polynomial system
// dx_i/dt_p = Σ_m c_m Π_j x_j^{e_mj} (physis::chemistry::PolynomialSystem) with declared bounds |x_i| ≤ b_i and a
// speed α (problem time per second of machine time) becomes x_i = b_i X_i, t_p = α t, and
//   τ dX_i/dt = Σ_m w_m P_m(X),   w_m = τ α c_m Π_j b_j^{e_mj} / b_i,   P_m the product Π X_j^{e_mj},
// each product built by a chain of multipliers (shared where products repeat), constants from the reference. The
// largest speed whose weights are all realisable is α_max = G / max_m |τ c_m Π b^e / b_i|, G the largest input gain.
// Scaling invariance: the problem-time trajectory b ⊙ X(t_p / α) does not depend on b or α while |X| ≤ 1.
//
// Non-idealities (each off by default; derivations here, from the op-amp's equations):
// - finite DC gain A₀: at the summing node v₋ = −V_out/A₀, and Kirchhoff's law gives
//   τ(1 + 1/A₀) dX_i/dt = Σ w_ik S_k − (Σ_k |w_ik| / A₀) X_i: a leak d_i = Σ|w_ik|/A₀ and a slower clock. Two such
//   integrators in a loop, τ'ẋ = y − d x, τ'ẏ = −x − d y, have eigenvalues (−d ± i)/τ': the harmonic oscillator decays
//   as e^{−d t/τ'} at frequency 1/τ'. Leaks lower the divergence of the flow, and so the sum of the Lyapunov
//   exponents, by Σ_i d_i / τ'_i;
// - finite gain–bandwidth GBW: each integrator's output follows its ideal output through a first-order lag of time
//   constant (1 + Σ|w_ik|)/(2π GBW), the closed-loop bandwidth of a stage of noise gain 1 + Σ|w| (a single-pole op-amp;
//   a first-order model);
// - input offset voltages o_i (machine units), integrated with the noise gain: + (1 + Σ|w_ik|) o_i;
// - multipliers with a relative gain error and an output offset: S = (1 + ε) S_a S_b + o_m;
// - component tolerance: each weight and each τ drawn once with relative standard deviation σ_tol;
// - saturation: integrators clipped at ±1 (the rails), each clipped step counted and reported, never silent;
// - thermal noise: the Johnson current of the input resistors, two-sided spectral density 2k_BT/R_k, gives
//   dX_i = … + √(2 k_BT Σ|w_ik| / (C τ_i)) / (V_ref (1 + 1/A₀)) dW. An integrator closed on itself through a resistor
//   (a weight −g on its own output, no other input) is an RC low-pass, whose stationary variance is k_BT/C
//   (in machine units k_BT/(C V_ref²)) whatever g: the kT/C noise of every sampled analogue state.
//
// Stepping: the classical Runge–Kutta step in machine time for the deterministic field, then the noise added as
// √(D h) N(0, 1) (Euler–Maruyama for the additive noise), then the rails. The output lags are stiff (an op-amp's
// closed-loop time constant is far below τ), and the step must resolve them: below about 2.8 lag time constants for
// the step to be stable. Cost: op-amps counted (one per integrator,
// one per multiplier, one inverter per signal used with both signs), each at a declared power.
//
// Limits: inverters, potentiometers and the reference ideal; a single-pole op-amp; no slew-rate limit, no 1/f noise,
// no drift with temperature; the noise only of the input resistors. Checks: tests/check_analogue_computer.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/random/stream.hpp>

#include <physis/chemistry/dual_rail.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/units/constants.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::analogue {

using State = std::vector<double>;

struct Signal {
  enum class Kind { integrator, product, reference };
  Kind kind = Kind::integrator;
  std::size_t a = 0, b = 0;  // the integrator (kind integrator) or the two factors (kind product)
};

struct Input {
  std::size_t signal = 0;
  double weight = 0;
};

struct Integrator {
  std::string name;
  std::vector<Input> inputs;
  double initial = 0;  // machine units
};

// A netlist of n integrators: signals 0 … n−1 are their outputs, signal n the reference; products are appended.
class Netlist {
 public:
  explicit Netlist(std::size_t integrators) : integrators_(integrators) {
    for (std::size_t i = 0; i < integrators; i++) signals_.push_back({Signal::Kind::integrator, i, 0});
    signals_.push_back({Signal::Kind::reference, 0, 0});
  }
  std::size_t size() const { return integrators_.size(); }
  std::size_t output(std::size_t i) const { return i; }
  std::size_t reference() const { return integrators_.size(); }
  std::size_t product(std::size_t a, std::size_t b) {
    if (a >= signals_.size() || b >= signals_.size()) throw std::invalid_argument("physical_computing::analogue::Netlist::product: unknown signal");
    for (std::size_t s = 0; s < signals_.size(); s++)
      if (signals_[s].kind == Signal::Kind::product && ((signals_[s].a == a && signals_[s].b == b) || (signals_[s].a == b && signals_[s].b == a))) return s;
    signals_.push_back({Signal::Kind::product, a, b});
    return signals_.size() - 1;
  }
  void connect(std::size_t integrator, std::size_t signal, double weight) {
    if (integrator >= size() || signal >= signals_.size()) throw std::invalid_argument("physical_computing::analogue::Netlist::connect: unknown integrator or signal");
    integrators_[integrator].inputs.push_back({signal, weight});
  }
  Integrator& integrator(std::size_t i) { return integrators_.at(i); }
  const Integrator& integrator(std::size_t i) const { return integrators_.at(i); }
  const std::vector<Signal>& signals() const { return signals_; }
  std::size_t multipliers() const {
    std::size_t m = 0;
    for (const auto& s : signals_) m += s.kind == Signal::Kind::product;
    return m;
  }
  double largest_weight() const {
    double w = 0;
    for (const auto& g : integrators_)
      for (const auto& in : g.inputs) w = std::max(w, std::fabs(in.weight));
    return w;
  }
  std::size_t potentiometers() const {
    std::size_t p = 0;
    for (const auto& g : integrators_)
      for (const auto& in : g.inputs) p += std::fabs(in.weight) != 1 && std::fabs(in.weight) != 10;
    return p;
  }
  // One op-amp per integrator, one per multiplier, one inverter per signal used with both signs.
  std::size_t operational_amplifiers() const {
    std::vector<int> sign(signals_.size(), 0);
    std::size_t inverters = 0;
    for (const auto& g : integrators_)
      for (const auto& in : g.inputs) {
        const int s = in.weight > 0 ? 1 : 2;
        if ((sign[in.signal] | s) == 3 && sign[in.signal] != 3) inverters++;
        sign[in.signal] |= s;
      }
    return size() + multipliers() + inverters;
  }

 private:
  std::vector<Integrator> integrators_;
  std::vector<Signal> signals_;
};

// ---- compilation --------------------------------------------------------------------------------------------------------

struct Scaling {
  std::vector<double> bounds;  // b_i: x_i = b_i X_i
  double speed = 1;            // α: problem time per second of machine time
};

struct Compiled {
  Netlist netlist{0};
  Scaling scaling;
  double time_constant = 1;  // τ, s
};

// The largest speed at which every weight is at most `largest_gain`.
inline double fastest_speed(const physis::chemistry::PolynomialSystem& P, const std::vector<double>& bounds, double time_constant, double largest_gain) {
  double worst = 0;
  for (std::size_t i = 0; i < P.rates.size(); i++)
    for (const auto& m : P.rates[i]) {
      double w = time_constant * std::fabs(m.coefficient.to_double()) / bounds[i];
      for (std::size_t j = 0; j < bounds.size(); j++) w *= std::pow(bounds[j], m.exponents[j]);
      worst = std::max(worst, w);
    }
  return largest_gain / worst;
}

inline Compiled compile(const physis::chemistry::PolynomialSystem& P, const std::vector<double>& bounds, const std::vector<double>& initial, double speed, double time_constant) {
  const std::size_t n = P.rates.size();
  if (bounds.size() != n || initial.size() != n) throw std::invalid_argument("physical_computing::analogue::compile: one bound and one initial value per variable");
  for (std::size_t i = 0; i < n; i++)
    if (!(bounds[i] > 0) || std::fabs(initial[i]) > bounds[i]) throw std::invalid_argument("physical_computing::analogue::compile: positive bounds containing the initial state");
  if (!(speed > 0) || !(time_constant > 0)) throw std::invalid_argument("physical_computing::analogue::compile: a positive speed and time constant");
  Compiled c;
  c.netlist = Netlist(n);
  c.scaling = {bounds, speed};
  c.time_constant = time_constant;
  std::map<std::vector<unsigned>, std::size_t> products;
  auto signal_of = [&](const std::vector<unsigned>& e) {
    // Build Π X_j^{e_j} by a chain of multipliers, each prefix shared.
    std::size_t s = c.netlist.reference();
    std::vector<unsigned> prefix(n, 0);
    bool first = true;
    for (std::size_t j = 0; j < n; j++)
      for (unsigned k = 0; k < e[j]; k++) {
        prefix[j]++;
        auto it = products.find(prefix);
        if (it != products.end()) {
          s = it->second;
        } else {
          s = first ? c.netlist.output(j) : c.netlist.product(s, c.netlist.output(j));
          products[prefix] = s;
        }
        first = false;
      }
    return s;
  };
  for (std::size_t i = 0; i < n; i++) {
    c.netlist.integrator(i).name = i < P.variables.size() ? P.variables[i] : "x" + std::to_string(i);
    c.netlist.integrator(i).initial = initial[i] / bounds[i];
    for (const auto& m : P.rates[i]) {
      double w = time_constant * speed * m.coefficient.to_double() / bounds[i];
      for (std::size_t j = 0; j < n; j++) w *= std::pow(bounds[j], m.exponents[j]);
      c.netlist.connect(i, signal_of(m.exponents), w);
    }
  }
  return c;
}

// ---- the machine --------------------------------------------------------------------------------------------------------

struct NonIdealities {
  double dc_gain = INFINITY;          // A₀
  double gain_bandwidth = INFINITY;   // Hz
  std::vector<double> offset;         // per integrator, machine units; empty for none
  double multiplier_error = 0;        // ε, relative
  double multiplier_offset = 0;       // machine units
  double tolerance = 0;               // σ_tol, relative, of each weight and each τ
  bool saturation = false;            // clip at ±1
  bool thermal_noise = false;
};

struct MachineOptions {
  double time_constant = 1e-3;     // τ = R₀C, s (a declared value; machines span microseconds to seconds)
  double capacitance = 1e-9;       // C, F (declared; enters only the thermal noise)
  double reference_voltage = 10;   // V_ref, V (declared; ±10 V machines are classic, Ulmann 2022, from memory)
  double temperature = 300;        // K
  double largest_gain = 10;        // the largest input gain of an integrator
  double step = 0;                 // machine-time step, s; 0: τ / 100
  double opamp_power = 0;          // W per op-amp, declared by the caller; 0: unknown
  NonIdealities nonideal;
  std::uint64_t seed = 0;
};

class AnalogueComputer final : public runtime::Backend {
 public:
  AnalogueComputer(Netlist netlist, MachineOptions o, Scaling scaling = {}) : net_(std::move(netlist)), o_(std::move(o)), scaling_(std::move(scaling)), rng_(o_.seed, 0x616e61u, 0, 0) {
    const std::size_t n = net_.size();
    if (n == 0) throw std::invalid_argument("physical_computing::analogue::AnalogueComputer: at least one integrator");
    if (scaling_.bounds.empty()) scaling_.bounds.assign(n, 1.0);
    if (!o_.nonideal.offset.empty() && o_.nonideal.offset.size() != n) throw std::invalid_argument("physical_computing::analogue::AnalogueComputer: one offset per integrator");
    if (net_.largest_weight() > o_.largest_gain * (1 + 1e-12)) throw std::invalid_argument("physical_computing::analogue::AnalogueComputer: a weight beyond the largest input gain");
    if (o_.step <= 0) o_.step = o_.time_constant / 100;
    realise();
    reset(o_.seed);
  }

  std::size_t size() const { return net_.size(); }
  const Netlist& netlist() const { return net_; }
  const Scaling& scaling() const { return scaling_; }
  bool lagged() const { return std::isfinite(o_.nonideal.gain_bandwidth); }
  // The state: the integrators' X, then (with finite bandwidth) their lagged outputs.
  const State& state() const { return z_; }
  State machine_values() const { return {z_.begin(), z_.begin() + static_cast<std::ptrdiff_t>(size())}; }
  State problem_values() const {
    State x(size());
    for (std::size_t i = 0; i < size(); i++) x[i] = scaling_.bounds[i] * z_[i];
    return x;
  }
  double problem_time() const { return t_ * scaling_.speed; }
  std::size_t saturated_steps() const { return saturated_; }
  double largest_excursion() const { return excursion_; }
  // The leak d_i and effective time constant τ'_i of each integrator, as realised.
  double leak(std::size_t i) const { return leak_[i]; }
  double effective_time_constant(std::size_t i) const { return tau_eff_[i]; }
  // The noise intensity D_i of each integrator (machine units² per second): dX = … + √D dW.
  double noise_intensity(std::size_t i) const { return noise_[i]; }

  // The deterministic machine field in machine time (the callable form physis::dynamics takes).
  void field(double, const State& z, State& dz) const {
    const std::size_t n = size();
    sig_.assign(net_.signals().size(), 0.0);
    const std::size_t out = lagged() ? n : 0;
    for (std::size_t s = 0; s < sig_.size(); s++) {
      const auto& g = net_.signals()[s];
      if (g.kind == Signal::Kind::integrator) sig_[s] = z[out + g.a];
      else if (g.kind == Signal::Kind::reference) sig_[s] = 1;
      else sig_[s] = (1 + o_.nonideal.multiplier_error) * sig_[g.a] * sig_[g.b] + o_.nonideal.multiplier_offset;  // factors precede products
    }
    for (std::size_t i = 0; i < n; i++) {
      double u = 0;
      for (std::size_t k = 0; k < net_.integrator(i).inputs.size(); k++) u += weights_[i][k] * sig_[net_.integrator(i).inputs[k].signal];
      u -= leak_[i] * z[i];
      u += drift_[i];
      dz[i] = u / tau_eff_[i];
      if (lagged()) dz[n + i] = (z[i] - z[n + i]) / lag_[i];
    }
  }
  // One step of length h (machine time).
  void step(double h) {
    physis::dynamics::rk4_step([this](double t, const State& z, State& dz) { field(t, z, dz); }, t_, z_, h);
    if (o_.nonideal.thermal_noise)
      for (std::size_t i = 0; i < size(); i++) z_[i] += std::sqrt(noise_[i] * h) * rng_.normal();
    bool clipped = false;
    for (std::size_t i = 0; i < size(); i++) {
      excursion_ = std::max(excursion_, std::fabs(z_[i]));
      if (o_.nonideal.saturation && std::fabs(z_[i]) > 1) z_[i] = std::copysign(1.0, z_[i]), clipped = true;
    }
    saturated_ += clipped;
    t_ += h;
  }
  // Runs for a machine time, observe(problem_time, problem_values) after each step.
  template <class Observer>
  void run(double machine_time, Observer&& observe) {
    const auto steps = static_cast<std::size_t>(std::llround(machine_time / o_.step));
    for (std::size_t k = 0; k < steps; k++) {
      step(o_.step);
      observe(problem_time(), problem_values());
    }
  }
  void run(double machine_time) {
    run(machine_time, [](double, const State&) {});
  }
  void set_state(State z) {
    if (z.size() != z_.size()) throw std::invalid_argument("physical_computing::analogue::AnalogueComputer::set_state: the whole state");
    z_ = std::move(z);
  }

  // Power: the op-amps at their declared power (W); energy per unit of problem time (J).
  double power() const { return static_cast<double>(net_.operational_amplifiers()) * o_.opamp_power; }
  double energy_per_problem_time() const { return power() / scaling_.speed; }

  // ---- Backend ---------------------------------------------------------------------------------------------------------
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "analogue-electronics", d.substrate = "electronic analogue computer";
    d.accepts = {tasks::Kind::flow, tasks::Kind::filter, tasks::Kind::phenomenon};
    for (std::size_t i = 0; i < size(); i++) d.inputs.push_back({"drive of " + net_.integrator(i).name, "machine units"});
    for (std::size_t i = 0; i < size(); i++) d.outputs.push_back({net_.integrator(i).name, "problem units"});
    d.time_scale = o_.time_constant;
    d.power = power();
    d.materials.materials = {{"silicon metal", "operational amplifiers and multipliers"}, {"copper", "patch cords and interconnect"}, {"tantalum", "capacitors, where tantalum is used"}};
    d.model = "summing integrators, multipliers and potentiometers in machine units (Shannon 1941); the op-amp's finite gain and bandwidth, offsets, tolerance, rails and Johnson noise";
    d.limits = {"single-pole op-amp", "no slew rate, no 1/f noise, no thermal drift", "ideal inverters and potentiometers"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    rng_ = calx::random::Stream(seed, 0x616e61u, 0, 0);
    const std::size_t n = size();
    z_.assign(lagged() ? 2 * n : n, 0.0);
    for (std::size_t i = 0; i < n; i++) z_[i] = net_.integrator(i).initial;
    if (lagged())
      for (std::size_t i = 0; i < n; i++) z_[n + i] = z_[i];
    t_ = 0, saturated_ = 0, excursion_ = 0;
    drive_.assign(n, 0.0);
    seed_ = seed;
  }
  // Inputs: a drive added to each integrator's input (machine units), held for `duration` s of machine time.
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != size()) throw std::invalid_argument("physical_computing::analogue::AnalogueComputer::apply: one drive per integrator");
    for (std::size_t i = 0; i < size(); i++) drift_[i] += inputs[i] - drive_[i], drive_[i] = inputs[i];
    run(duration);
  }
  std::vector<double> read() const override { return problem_values(); }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance p;
    p.kind = runtime::BackendKind::simulator;
    p.family = "analogue-electronics", p.substrate = "electronic analogue computer", p.model = "GPAC netlist with op-amp non-idealities", p.version = "0.1 (ADR 0076)";
    p.seed = seed_;
    p.conditions = {{"tau", o_.time_constant}, {"A0", o_.nonideal.dc_gain}, {"GBW", o_.nonideal.gain_bandwidth}, {"tolerance", o_.nonideal.tolerance}};
    return p;
  }

 private:
  // Draws the realised components once and derives the leaks, lags, offsets and noise.
  void realise() {
    calx::random::Stream parts(o_.seed, 0x70617274u, 0, 0);
    const std::size_t n = size();
    const auto& ni = o_.nonideal;
    weights_.assign(n, {});
    leak_.assign(n, 0.0), tau_eff_.assign(n, 0.0), lag_.assign(n, 0.0), drift_.assign(n, 0.0), noise_.assign(n, 0.0);
    const double kT = physis::units::si::boltzmann * o_.temperature;
    for (std::size_t i = 0; i < n; i++) {
      double sum = 0;
      for (const auto& in : net_.integrator(i).inputs) {
        const double w = in.weight * (ni.tolerance > 0 ? 1 + ni.tolerance * parts.normal() : 1.0);
        weights_[i].push_back(w);
        sum += std::fabs(w);
      }
      const double tau = o_.time_constant * (ni.tolerance > 0 ? 1 + ni.tolerance * parts.normal() : 1.0);
      const double a0 = ni.dc_gain;
      leak_[i] = std::isfinite(a0) ? sum / a0 : 0.0;
      tau_eff_[i] = std::isfinite(a0) ? tau * (1 + 1 / a0) : tau;
      lag_[i] = (1 + sum) / (2 * std::numbers::pi * ni.gain_bandwidth);
      drift_[i] = ni.offset.empty() ? 0.0 : (1 + sum) * ni.offset[i];
      const double scale = std::isfinite(a0) ? 1 + 1 / a0 : 1.0;
      noise_[i] = 2 * kT * sum / (o_.capacitance * tau) / (o_.reference_voltage * o_.reference_voltage * scale * scale);
    }
  }

  Netlist net_;
  MachineOptions o_;
  Scaling scaling_;
  std::vector<std::vector<double>> weights_;
  std::vector<double> leak_, tau_eff_, lag_, drift_, noise_, drive_;
  mutable std::vector<double> sig_;
  State z_;
  double t_ = 0, excursion_ = 0;
  std::size_t saturated_ = 0;
  calx::random::Stream rng_;
  std::uint64_t seed_ = 0;
};

// Lorenz's system as a polynomial system (physis), for compilation.
inline physis::chemistry::PolynomialSystem lorenz_system() {
  using morphe::arithmetic::Rational;
  return physis::chemistry::lorenz_polynomials(Rational(10), Rational(28), Rational(morphe::arithmetic::Integer(8), morphe::arithmetic::Integer(3)));
}

}  // namespace physical_computing::analogue
