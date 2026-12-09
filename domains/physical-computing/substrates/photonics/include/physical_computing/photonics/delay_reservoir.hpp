// A delay reservoir: one electro-optic nonlinear node with delayed feedback, whose delay line holds N virtual nodes
// (substrates/photonics/README.md, simulator 2; the monograph's ch. 31, eq. ch31_ikeda_dde).
//
// The model. Ikeda's delay equation for a laser, a Mach–Zehnder modulator, a fibre spool, a photodiode and a low-pass
// amplifier (Ikeda 1979; Larger et al. 2012 for reservoir computing with it):
//     τ_L x'(t) + x(t) = β sin²(x(t − τ_D) + γ J(t) + Φ₀) + ξ(t),
// x the modulator's normalised drive phase. The input u(n) is held for a symbol of N slots of width θ, and in slot k
// multiplied by a fixed mask m_k ∈ [−1, 1] (Appeltant et al. 2011): J(t) = m_k u(n). The delay is desynchronised,
// τ_D = (N + 1)θ, so that each node is driven by its neighbour's delayed value as well as by the filter's inertia
// (Paquot et al. 2012), or synchronous, τ_D = Nθ. The N samples x(nT + kθ) at the ends of the slots of symbol n are
// the reservoir's state, read by a linear readout fitted in tyche::learning (this file trains nothing).
// Integrated by physis::dynamics::DelayIntegrator (RK4 with a Hermite midpoint for the delayed state), with a whole
// number of steps per slot.
//
// The linear twin, for the comparison the brief and the monograph's anti-readout-illusion rule ask: the same loop
// with sin² replaced by its tangent at the unforced operating phase z* = x* + Φ₀, where x* = β sin²(x* + Φ₀), so
// that it has the same slope κ = β sin(2z*) and no curvature.
//
// The monograph's discrete map (eq. ch31_virtual_recursion, synchronous coupling): x_k(n) = ρ x_{k−1}(n) + (1 − ρ) β
// sin²(x_k(n − 1) + γ m_k u(n) + Φ₀), ρ = e^{−θ/τ_L}. It is exact only when the delayed term is constant over a slot,
// which it is not (the delayed state relaxes within its own slot); virtual_node_map() gives it so that the two can
// be compared.
//
// Noise, both from calx's keyed streams and switchable: loop noise, an additive term ξ held for each slot with a
// declared standard deviation (in units of x; a noise band-limited at the slot rate, standing for laser relative
// intensity noise, shot noise and amplifier noise together); detection noise added to each sample read.
//
// Energy per input symbol (declared figures, DelayDevice): the laser's wall-plug power and the amplifier's over a
// symbol, and the readout's conversion: N samples of an ADC and N of the input DAC at computer::conversion_energy
// (a Walden figure of merit times 2^bits). The digital readout's N multiply-accumulates are not counted.
//
// Units: time in units of τ_L inside the simulation; a declared physical τ_L turns it into seconds.
// Limits: one scalar node (no polarisation, no dispersion in the fibre, which the bandwidth of the electronics
// dominates); a DC-coupled low-pass filter, as in the monograph's equation (many experiments use a band-pass filter
// that removes the mean, which changes x*); the stored derivative at a slot boundary is the left limit, so the
// delayed state's Hermite midpoint is first-order accurate on one step in each slot (the error is checked by halving
// the step).
//
// Checks: tests/check_delay_reservoir.cpp.
#pragma once

#include <cmath>
#include <cstdint>
#include <memory>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <calx/solvers/roots.hpp>

#include <physis/dynamics/delay.hpp>

#include <physical_computing/computer/cost.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::photonics {

enum class DelayCoupling { desynchronised, synchronous };

struct DelayLoop {
  double beta = 0.9;            // the loop gain β
  double phi0 = std::numbers::pi / 4;  // the modulator's bias Φ₀, rad
  double gamma = 0.5;           // the input's scaling γ
  std::size_t nodes = 50;       // N virtual nodes
  double theta = 0.2;           // the slot θ in units of τ_L (Appeltant et al. 2011 used 0.2)
  DelayCoupling coupling = DelayCoupling::desynchronised;
  std::size_t steps_per_slot = 4;
  double loop_noise = 0;        // standard deviation of ξ, held for a slot
  double detection_noise = 0;   // standard deviation added to each sample
  bool linear = false;          // the linear twin
};

struct DelayDevice {
  double tau_l = 100e-9;        // s: the filter's time, declared (θ = 20 ns, a symbol of 51 slots ≈ 1 MHz, within ch. 31's 0.1–20 MHz)
  double laser_power = 10e-3;   // W optical, declared
  double laser_efficiency = 0.25;  // wall-plug, declared within ch. 31's 0.15–0.35
  double amplifier_power = 0.5; // W: the RF feedback amplifier and photoreceiver, declared
  double adc_bits = 8, adc_figure_of_merit = 50e-15;  // J per conversion step, declared
  double dac_bits = 8, dac_figure_of_merit = 50e-15;  // declared
};

class DelayReservoir : public runtime::Backend {
 public:
  explicit DelayReservoir(DelayLoop loop, DelayDevice device = {}, std::uint64_t seed = 0) : p_(loop), dev_(device) {
    if (p_.nodes == 0 || !(p_.theta > 0) || p_.steps_per_slot == 0) throw std::invalid_argument("physical_computing::photonics::DelayReservoir: nodes, a positive slot and steps");
    x_star_ = fixed_point(p_.beta, p_.phi0);
    reset(seed);
  }

  // The unforced fixed point x* = β sin²(x* + Φ₀) on [0, β] (unique when β < 1; Brent's root otherwise).
  static double fixed_point(double beta, double phi0) {
    if (beta == 0) return 0;
    const auto g = [&](double x) { return x - beta * std::sin(x + phi0) * std::sin(x + phi0); };
    if (g(0) == 0) return 0;
    return calx::solvers::brent(g, 0.0, std::fabs(beta), 1e-15).x;
  }
  double operating_point() const { return x_star_; }
  double operating_phase() const { return x_star_ + p_.phi0; }
  // κ = β sin(2(x* + Φ₀)), the loop's slope at the operating point.
  double slope() const { return p_.beta * std::sin(2 * operating_phase()); }
  double delay() const { return p_.theta * static_cast<double>(p_.coupling == DelayCoupling::desynchronised ? p_.nodes + 1 : p_.nodes); }
  double symbol_time() const { return p_.theta * static_cast<double>(p_.nodes); }  // in units of τ_L
  const std::vector<double>& mask() const { return mask_; }
  const DelayLoop& loop() const { return p_; }

  // The nonlinearity β sin²(z), or its tangent at z* for the linear twin.
  double transfer(double z) const {
    if (!p_.linear) return p_.beta * std::sin(z) * std::sin(z);
    const double zs = operating_phase();
    return p_.beta * (std::sin(zs) * std::sin(zs) + std::sin(2 * zs) * (z - zs));
  }

  // Drives the loop with u from the fixed point and returns the N samples of every symbol (rows: symbols).
  calx::linalg::Rectangular run(std::span<const double> u) {
    calx::linalg::Rectangular X(u.size(), p_.nodes);
    Integrator in = make_integrator();
    for (std::size_t n = 0; n < u.size(); n++) {
      for (std::size_t k = 0; k < p_.nodes; k++) {
        drive_ = p_.gamma * mask_[k] * u[n];
        noise_ = p_.loop_noise > 0 ? p_.loop_noise * noise_stream_.normal() : 0.0;
        for (std::size_t s = 0; s < p_.steps_per_slot; s++) in.step();
        X(n, k) = in.state()[0] + (p_.detection_noise > 0 ? p_.detection_noise * detection_stream_.normal() : 0.0);
      }
    }
    return X;
  }

  // The unforced loop from the history x(t) = x0 on [−τ_D, 0], sampled at the end of every slot for `slots` slots.
  std::vector<double> free_run(double x0, std::size_t slots) {
    std::vector<double> out(slots);
    Integrator in = make_integrator(x0);
    drive_ = 0, noise_ = 0;
    for (std::size_t j = 0; j < slots; j++) {
      for (std::size_t s = 0; s < p_.steps_per_slot; s++) in.step();
      out[j] = in.state()[0];
    }
    return out;
  }
  // Two copies of the loop from different constant histories under one input: |x¹ − x²| at the end of every slot.
  std::vector<double> divergence(std::span<const double> u, double x1, double x2) {
    Integrator a = make_integrator(x1), b = make_integrator(x2);
    std::vector<double> out;
    out.reserve(u.size() * p_.nodes);
    for (double v : u)
      for (std::size_t k = 0; k < p_.nodes; k++) {
        drive_ = p_.gamma * mask_[k] * v, noise_ = 0;
        for (std::size_t s = 0; s < p_.steps_per_slot; s++) a.step(), b.step();
        out.push_back(std::fabs(a.state()[0] - b.state()[0]));
      }
    return out;
  }

  // The monograph's discrete virtual-node map (synchronous coupling), from the fixed point.
  calx::linalg::Rectangular virtual_node_map(std::span<const double> u) const {  // ρ = e^{−θ/τ_L}, θ in units of τ_L
    const double rho = std::exp(-p_.theta);
    calx::linalg::Rectangular X(u.size(), p_.nodes);
    std::vector<double> prev(p_.nodes, x_star_);
    double last = x_star_;
    for (std::size_t n = 0; n < u.size(); n++) {
      for (std::size_t k = 0; k < p_.nodes; k++) {
        last = rho * last + (1 - rho) * transfer(prev[k] + p_.gamma * mask_[k] * u[n] + p_.phi0);
        X(n, k) = last;
      }
      for (std::size_t k = 0; k < p_.nodes; k++) prev[k] = X(n, k);
    }
    return X;
  }

  // Energy per input symbol, J.
  double energy_per_symbol() const {
    const double t = symbol_time() * dev_.tau_l;
    const double per_node = computer::conversion_energy(dev_.adc_bits, dev_.adc_figure_of_merit) + computer::conversion_energy(dev_.dac_bits, dev_.dac_figure_of_merit);
    return (dev_.laser_power / dev_.laser_efficiency + dev_.amplifier_power) * t + static_cast<double>(p_.nodes) * per_node;
  }

  // --- Backend: one symbol per apply(), its N samples by read() ---
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "photonics", d.substrate = p_.linear ? "delay loop (linear twin)" : "electro-optic delay reservoir";
    d.accepts = {tasks::Kind::filter};
    d.inputs = {{"input symbol u", "1"}};
    for (std::size_t k = 0; k < p_.nodes; k++) d.outputs.push_back({"virtual node " + std::to_string(k), "rad"});
    d.time_scale = symbol_time() * dev_.tau_l;
    d.power = dev_.laser_power / dev_.laser_efficiency + dev_.amplifier_power;
    d.materials.materials = {{"silica", "the fibre spool"},
                             {"lithium", "the lithium niobate modulator"},
                             {"niobium", "the lithium niobate modulator"},
                             {"indium", "the laser (indium phosphide) and the photodiode (indium gallium arsenide)"},
                             {"phosphorus", "the laser (indium phosphide)"},
                             {"gallium", "the photodiode (indium gallium arsenide)"},
                             {"arsenic", "the photodiode (indium gallium arsenide)"},
                             {"silicon metal", "the amplifier, converters and readout electronics"}};
    d.materials.hazards = {"laser radiation at 1550 nm: an eye hazard by its class (IEC 60825-1)", "arsenic in the photodiode at its end of life"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "Ikeda's electro-optic delay equation with a time-multiplexed input mask (Ikeda 1979; Appeltant et al. 2011; Larger et al. 2012), on physis::dynamics::DelayIntegrator";
    d.limits = {"one scalar node", "DC-coupled low-pass filter", "noise held for a slot", "first-order delayed state at slot boundaries"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, time_ = 0;
    calx::random::Stream m(seed, 0xde1a, 1, 0);
    mask_.resize(p_.nodes);
    for (auto& v : mask_) v = 2 * m.uniform() - 1;
    noise_stream_ = calx::random::Stream(seed, 0xde1a, 2, 0);
    detection_stream_ = calx::random::Stream(seed, 0xde1a, 3, 0);
    live_.reset();
    last_.assign(p_.nodes, x_star_);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::photonics::DelayReservoir::apply: one input symbol");
    if (!live_) live_ = std::make_unique<Integrator>(make_integrator());
    for (std::size_t k = 0; k < p_.nodes; k++) {
      drive_ = p_.gamma * mask_[k] * inputs[0];
      noise_ = p_.loop_noise > 0 ? p_.loop_noise * noise_stream_.normal() : 0.0;
      for (std::size_t s = 0; s < p_.steps_per_slot; s++) live_->step();
      last_[k] = live_->state()[0] + (p_.detection_noise > 0 ? p_.detection_noise * detection_stream_.normal() : 0.0);
    }
    time_ += duration;
  }
  std::vector<double> read() const override { return last_; }
  double time() const override { return time_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance pr;
    pr.family = "photonics", pr.substrate = describe().substrate, pr.model = describe().model, pr.version = "1", pr.seed = seed_;
    pr.conditions = {{"beta", p_.beta}, {"phi0", p_.phi0}, {"gamma", p_.gamma}, {"nodes", static_cast<double>(p_.nodes)}, {"theta / tau_L", p_.theta}};
    return pr;
  }

 private:
  struct Rhs {
    const DelayReservoir* r;
    void operator()(double, const physis::dynamics::State& x, const physis::dynamics::State& xd, physis::dynamics::State& dx) const {
      dx[0] = -x[0] + r->transfer(xd[0] + r->drive_ + r->p_.phi0) + r->noise_;  // τ_L = 1
    }
  };
  using Integrator = physis::dynamics::DelayIntegrator<Rhs>;
  Integrator make_integrator() { return make_integrator(x_star_); }
  // The integrator's first stored derivative is read with the drive and noise in force, which are cleared first so that
  // it is the unforced history's.
  Integrator make_integrator(double x0) {
    drive_ = 0, noise_ = 0;
    const std::size_t slots = p_.coupling == DelayCoupling::desynchronised ? p_.nodes + 1 : p_.nodes;
    return Integrator(Rhs{this}, 1, delay(), slots * p_.steps_per_slot, physis::dynamics::constant_history({x0}));
  }

  DelayLoop p_;
  DelayDevice dev_;
  double x_star_ = 0;
  std::vector<double> mask_;
  calx::random::Stream noise_stream_{0, 0, 0, 0}, detection_stream_{0, 0, 0, 0};
  double drive_ = 0, noise_ = 0;
  std::unique_ptr<Integrator> live_;
  std::vector<double> last_;
  std::uint64_t seed_ = 0;
  double time_ = 0;
};

}  // namespace physical_computing::photonics
