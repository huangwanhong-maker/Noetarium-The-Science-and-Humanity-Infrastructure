// A Coandă wall-attachment flip-flop: a jet in a mirror-symmetric chamber that attaches to one wall or the other,
// read through the pitchfork normal form of its deflection, with a control port, a bias of the walls, noise,
// threshold gates built from it, and the hydraulic cost of keeping it running (substrates/fluids/README.md;
// _additions-monograph-fluids.md).
//
// The substrate. A jet entering a chamber between two walls entrains fluid on both sides; past a critical Reynolds
// number the symmetric jet is unstable and the jet bends and attaches to one wall (the Coandă effect), where it
// stays until a control jet at the side pushes it across. The two walls are the two states of a bit, and the
// outlet the jet leaves by is the output. Wall-attachment elements of this kind are the bistable amplifiers of
// classical pneumatic fluidics (1960s).
//
// The model. The deflection θ (rad) of the jet obeys the supercritical pitchfork normal form with an imperfection,
//   dθ/dt = a θ − γ θ³ + u(t) + h + ξ(t),   a = μ (Re − Re_c),   ⟨ξ(t) ξ(t′)⟩ = 2 D δ(t − t′),
// the reduction of a Z₂-symmetric flow to its centre manifold near a symmetry-breaking bifurcation (Guckenheimer
// and Holmes 1983, ch. 3; Strogatz 2015, §3.4). It is the monograph's model (ch. 18, the theorem on the centre-
// manifold pitchfork reduction, eq:ch18_coanda_ode), with its EC2 values as the defaults: Re_c = 120, μ = 0.015,
// γ = 2.5, Re = 260. Time is the normal form's own, one unit being `time_unit` seconds (declared); the control u
// is the control port's momentum in the same units as a θ; h is a bias of the walls (a splitter offset or a vent),
// h ≠ 0 breaking the mirror. No coefficient is derived here from a geometry: a, γ and the time unit are inputs.
//
// Closed forms (with h = 0 where a form needs the mirror):
// - the walls θ* = ±√(a/γ) relax at 2a; the barrier of V(θ) = −aθ²/2 + γθ⁴/4 − (u + h)θ between them is
//   ΔV = a²/(4γ);
// - the fold: a wall vanishes when |u + h| exceeds u_snap = (2/(3√3)) a^{3/2}/√γ, at θ_sn = ±θ*/√3, so a slow
//   sweep of u traces a hysteresis loop of width 2 u_snap; a sweep at rate r passes the fold by
//   Δu* = z₁ (r²/K)^{1/3} before the jet leaves, K = 3γ|θ_sn| and z₁ = 2.338107 the first zero of Ai(−s) (the
//   slow passage through a fold, a Riccati equation solved by Airy functions; Haberman 1979, SIAM J. Appl. Math.);
// - a pulse of control u with |u| > u_snap switches the wall only if it lasts at least
//   T(u) = ∫ dθ/|aθ − γθ³ + u + h| from the wall to the saddle of the unforced chamber, after which the jet goes on
//   to the far wall unforced (pulse_time(), by quadrature); near the fold T(u) → π/((3γa)^{1/4} √(|u| − u_snap)),
//   the bottleneck law (Strogatz 2015, §4.3; the monograph's eq:ch18_bottleneck_time);
// - with noise, Kramers's rate of flipping from one wall to the other is
//   k = √(V″(θ*) |V″(0)|)/(2π) · e^{−ΔV/D} = (√2 a/2π) e^{−a²/(4γD)} (Kramers 1940, Physica 7; Gardiner 2009,
//   Stochastic Methods), the mean time to flip 1/k = (√2 π/a) e^{a²/(4γD)}; mean_passage_time() gives the
//   exact mean first-passage time of the one-dimensional diffusion between two angles, a double integral.
//
// The gates. A chamber biased toward one wall with |h| > u_snap has that wall alone at rest; inputs pushing the jet
// with total U carry it to the other wall exactly when U > |h| + u_snap (threshold()), and it returns when they
// stop. With a single input above the threshold its two outlets are OR and NOR; with each input below the threshold
// and the pair above it they are AND and NAND. An unbiased chamber holds either wall and is a set/reset latch. These
// are the monograph's rules eq:ch18_rule_latch and eq:ch18_rule_nor; its AND by the collision of two free jets
// (eq:ch18_rule_and) is realised here as the threshold gate, not modelled as colliding jets.
//
// Cost. The supply flows whatever the gate does, so its hydraulic power Q ΔP is spent continuously and one switch
// costs Q ΔP τ_sw (the monograph's eq:ch18_quiescent_power and eq:ch18_ec2_energy; the EC2 figures Q = 2e−6 m³/s,
// ΔP = 250 Pa and τ_sw = 0.04 s are declared, the monograph's, not measured). landauer_ratio() compares a switch
// with Landauer's bound and tur_floor() gives the least relative uncertainty of an output current produced with
// that dissipation (the thermodynamic uncertainty relation), both from physis's statistical_mechanics.
// wallplug() encloses N gates fed by a blower of declared efficiency: the hydraulic work is the core, the blower's
// loss the drive; the other boundaries are the caller's to declare.
//
// Integrators: the classical fourth-order Runge–Kutta method without noise (error O(h⁴)); with noise, Euler and
// Maruyama's scheme, of strong order 1 for additive noise (Kloeden and Platen 1992). Noise only from calx's
// keyed streams.
//
// Limits: a normal form, valid near Re_c (terms O(θ⁵) and O((Re − Re_c)² θ) left out), so large deflections are
// qualitative; no geometry, compressibility or acoustic delay between stages, no loading by the gates downstream
// (fan-out); white, additive noise; the coefficients, the time unit and the hydraulic figures declared.
//
// Provisional: to move to physis: mean_passage_time(), the mean first-passage time of a one-dimensional diffusion in
// a potential by double quadrature (Gardiner 2009), which physis's statistical_mechanics lacks.
//
// Checks: substrates/fluids/tests/check_coanda.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/random/stream.hpp>

#include <physis/statistical_mechanics/fluctuations.hpp>
#include <physis/units/constants.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

inline constexpr double airy_first_zero = 2.338107410459767;  // z₁: Ai(−z₁) = 0, the first zero (Abramowitz and Stegun 1964, §10.4)

class CoandaFlipFlop final : public runtime::Backend {
 public:
  struct Parameters {
    double reynolds = 260, critical_reynolds = 120;  // Re, Re_c (EC2, declared)
    double growth_per_reynolds = 0.015;              // μ = dσ₁/dRe at Re_c (EC2, declared)
    double saturation = 2.5;                         // γ > 0 (EC2, declared)
    double bias = 0;                                 // h, the walls' bias
    double noise = 0;                                // D, the noise's intensity
    double step = 1e-3;                              // the integrator's step, normal-form time
    double time_unit = 1;                            // s per unit of normal-form time (declared)
    double supply_flow = 2e-6;                       // Q, m³/s (EC2, declared)
    double supply_pressure = 250;                    // ΔP, Pa (EC2, declared)
    double switching_time = 0.04;                    // τ_sw, s (EC2, declared)
  };

  CoandaFlipFlop() : CoandaFlipFlop(Parameters{}) {}
  explicit CoandaFlipFlop(Parameters p) : p_(p) {
    if (!(p_.saturation > 0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop: a positive saturation γ");
    if (!(p_.noise >= 0) || !(p_.step > 0) || !(p_.time_unit > 0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop: noise ≥ 0, a positive step and time unit");
    if (!(p_.supply_flow >= 0) || !(p_.supply_pressure >= 0) || !(p_.switching_time >= 0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop: non-negative hydraulic figures");
    reset(0);
  }

  const Parameters& parameters() const { return p_; }

  // The closed forms.
  double growth() const { return p_.growth_per_reynolds * (p_.reynolds - p_.critical_reynolds); }  // a
  double wall_angle() const { return growth() > 0 ? std::sqrt(growth() / p_.saturation) : 0.0; }   // θ*
  double relaxation_rate() const { return growth() > 0 ? 2 * growth() : -growth(); }
  double barrier() const { return growth() > 0 ? growth() * growth() / (4 * p_.saturation) : 0.0; }  // ΔV
  double snap_control() const {  // u_snap
    const double a = growth();
    return a > 0 ? 2 / (3 * std::sqrt(3.0)) * std::pow(a, 1.5) / std::sqrt(p_.saturation) : 0.0;
  }
  double fold_angle() const { return wall_angle() / std::sqrt(3.0); }  // |θ_sn|
  bool bistable(double control = 0) const { return growth() > 0 && std::fabs(control + p_.bias) < snap_control(); }
  // The least total input that carries a biased chamber off its resting wall.
  double threshold() const { return std::fabs(p_.bias) + snap_control(); }

  double drift(double theta, double control = 0) const { return growth() * theta - p_.saturation * theta * theta * theta + control + p_.bias; }
  double potential(double theta, double control = 0) const {
    return -0.5 * growth() * theta * theta + 0.25 * p_.saturation * theta * theta * theta * theta - (control + p_.bias) * theta;
  }

  // The equilibria at constant control, in increasing order: the real roots of γθ³ − aθ − (u + h) = 0.
  std::vector<double> equilibria(double control = 0) const {
    const double p = -growth() / p_.saturation, q = -(control + p_.bias) / p_.saturation;
    const double disc = 4 * p * p * p + 27 * q * q;
    std::vector<double> r;
    if (p < 0 && disc < 0) {
      const double m = 2 * std::sqrt(-p / 3), phi = std::acos(std::clamp(1.5 * q / p * std::sqrt(-3 / p), -1.0, 1.0)) / 3;
      for (int k = 0; k < 3; k++) r.push_back(m * std::cos(phi - 2 * std::numbers::pi * k / 3));
    } else {
      const double s = std::sqrt(std::max(0.0, q * q / 4 + p * p * p / 27));
      r.push_back(std::cbrt(-q / 2 + s) + std::cbrt(-q / 2 - s));
    }
    std::sort(r.begin(), r.end());
    return r;
  }

  // The bottleneck law for a control |u| = u_snap + overdrive.
  double bottleneck_time(double overdrive) const {
    if (!(overdrive > 0) || !(growth() > 0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::bottleneck_time: a positive overdrive past a bistable chamber's fold");
    return std::numbers::pi / (std::pow(3 * p_.saturation * growth(), 0.25) * std::sqrt(overdrive));
  }
  // How far a sweep of the control at rate r (per unit time) passes the fold before the jet leaves.
  double sweep_overshoot(double rate) const {
    const double K = 3 * p_.saturation * fold_angle();
    return airy_first_zero * std::cbrt(rate * rate / K);
  }

  // The least duration (normal-form time) of a pulse of control u that switches the jet from the wall on the side
  // `from` (±1) of an unforced bistable chamber: the time from that wall to the unforced saddle. Infinite when the
  // pulse leaves an equilibrium between them.
  double pulse_time(double control, int from) const {
    if (!bistable(0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::pulse_time: a chamber bistable at rest");
    const auto rest = equilibria(0);
    const double wall = from > 0 ? rest[2] : rest[0], saddle = rest[1];
    const double lo = std::min(wall, saddle), hi = std::max(wall, saddle);
    for (double e : equilibria(control))
      if (e >= lo && e <= hi) return std::numeric_limits<double>::infinity();
    if ((saddle - wall) * drift(0.5 * (wall + saddle), control) <= 0) return std::numeric_limits<double>::infinity();
    std::vector<double> cuts{lo, hi};
    for (double c : {-fold_angle(), fold_angle()})
      if (c > lo && c < hi) cuts.push_back(c);
    std::sort(cuts.begin(), cuts.end());
    double total = 0;
    for (std::size_t i = 0; i + 1 < cuts.size(); i++)
      total += calx::quadrature::integrate([&](double th) { return 1 / std::fabs(drift(th, control)); }, cuts[i], cuts[i + 1], 0.0, 1e-12, 4000).value;
    return total;
  }

  // Kramers's rate of flipping between the walls of the unbiased chamber, and its reciprocal.
  double kramers_rate() const {
    if (!(p_.noise > 0) || !(growth() > 0) || p_.bias != 0) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::kramers_rate: noise, a bistable chamber and no bias");
    return std::sqrt(2.0) * growth() / (2 * std::numbers::pi) * std::exp(-barrier() / p_.noise);
  }
  double retention_time() const { return 1 / kramers_rate(); }

  // Provisional: to move to physis. The exact mean first-passage time from `from` to `to` of
  // dθ = −V′(θ) dt + √(2D) dW at constant control, reflected far beyond `from`:
  //   to < from: T = (1/D) ∫_to^from dy e^{V(y)/D} ∫_y^∞ e^{−V(z)/D} dz,
  //   to > from: T = (1/D) ∫_from^to dy e^{V(y)/D} ∫_−∞^y e^{−V(z)/D} dz
  // (Gardiner 2009), by nested adaptive quadrature with cuts at the equilibria, the exponents shifted by the
  // potential's extremes so that no factor overflows.
  double mean_passage_time(double from, double to, double control = 0) const {
    if (!(p_.noise > 0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::mean_passage_time: noise");
    if (from == to) return 0;
    const double D = p_.noise, lo = std::min(from, to), hi = std::max(from, to);
    const auto eq = equilibria(control);
    auto V = [&](double x) { return potential(x, control); };
    const bool down = to < from;
    double vmin = std::min(V(from), V(to)), vmax = std::max(V(from), V(to));
    for (double e : eq)
      if (down ? e >= to : e <= to) vmin = std::min(vmin, V(e));  // the wells the inner integral reaches
    for (double e : eq)
      if (e > lo && e < hi) vmax = std::max(vmax, V(e));
    double far = down ? std::max(hi, eq.back()) + 0.5 : std::min(lo, eq.front()) - 0.5;
    while (V(far) - vmin < 60 * D) far += down ? 0.5 : -0.5;
    auto pieces = [&](double a, double b) {
      std::vector<double> c{a, b};
      for (double e : eq)
        if (e > std::min(a, b) && e < std::max(a, b)) c.push_back(e);
      std::sort(c.begin(), c.end());
      return c;
    };
    auto inner = [&](double y) {
      const auto c = down ? pieces(y, far) : pieces(far, y);
      double s = 0;
      for (std::size_t i = 0; i + 1 < c.size(); i++)
        s += calx::quadrature::integrate([&](double z) { return std::exp(-(V(z) - vmin) / D); }, c[i], c[i + 1], 0.0, 1e-11, 2000).value;
      return s;
    };
    const auto c = pieces(lo, hi);
    double s = 0;
    for (std::size_t i = 0; i + 1 < c.size(); i++)
      s += calx::quadrature::integrate([&](double y) { return std::exp((V(y) - vmax) / D) * inner(y); }, c[i], c[i + 1], 0.0, 1e-10, 2000).value;
    return s / D * std::exp((vmax - vmin) / D);
  }

  // The state.
  double angle() const { return theta_; }
  int wall() const { return theta_ > 0 ? 1 : (theta_ < 0 ? -1 : 0); }
  void set_angle(double theta) { theta_ = theta; }
  double time() const override { return t_; }

  // Hold the control at u for a duration (normal-form time).
  void run(double control, double duration) {
    if (duration < 0) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::run: a non-negative duration");
    const auto n = static_cast<std::size_t>(std::ceil(duration / p_.step - 1e-9));
    const double h = n ? duration / static_cast<double>(n) : 0;
    for (std::size_t i = 0; i < n; i++) advance(control, control, control, h);
  }
  // Hold the control at u until the angle first passes `target` from the side it starts on, for at most max_duration;
  // the time taken, or NaN if it did not pass.
  double run_until_past(double control, double target, double max_duration) {
    const double side = theta_ - target, t0 = t_;
    if (side == 0) return 0;
    while (t_ - t0 < max_duration) {
      advance(control, control, control, p_.step);
      if ((theta_ - target) * side <= 0) return t_ - t0;
    }
    return std::numeric_limits<double>::quiet_NaN();
  }
  // Sweep the control linearly from `from` to `to` at rate r > 0 per unit time; the control at which the jet first
  // crosses θ = 0 (interpolated within a step), or NaN.
  double sweep(double from, double to, double rate) {
    if (!(rate > 0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::sweep: a positive rate");
    const double dir = to > from ? 1 : -1, duration = std::fabs(to - from) / rate;
    const auto n = static_cast<std::size_t>(std::ceil(duration / p_.step));
    const double h = duration / static_cast<double>(n);
    for (std::size_t i = 0; i < n; i++) {
      const double u0 = from + dir * rate * h * static_cast<double>(i), before = theta_;
      advance(u0, u0 + dir * rate * h / 2, u0 + dir * rate * h, h);
      if (before * theta_ <= 0 && before != 0) return u0 + dir * rate * h * before / (before - theta_);
    }
    return std::numeric_limits<double>::quiet_NaN();
  }

  // Cost, from the declared hydraulic figures.
  double static_power() const { return p_.supply_flow * p_.supply_pressure; }                 // W
  double switching_energy() const { return static_power() * p_.switching_time; }              // J
  double landauer_ratio(double temperature) const { return switching_energy() / physis::statistical_mechanics::landauer_bound(temperature); }
  double tur_floor(double temperature) const { return std::sqrt(2 * physis::units::si::boltzmann * temperature / switching_energy()); }
  // N gates running for `seconds`, fed by a blower of declared wall-plug efficiency η: core Q ΔP t N, drive its loss.
  computer::WallPlugAccount wallplug(std::size_t gates, double pump_efficiency, double seconds, const std::string& efficiency_source, double pue = 1.0) const {
    if (!(pump_efficiency > 0 && pump_efficiency <= 1) || !(seconds >= 0)) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::wallplug: an efficiency in (0, 1] and a duration");
    computer::WallPlugAccount w(pue);
    const double work = static_cast<double>(gates) * static_power() * seconds;
    w.add({"hydraulic work of the supply jets, Q ΔP t per gate", computer::Boundary::core, work, computer::Basis::derived, "the declared Q and ΔP (EC2)"});
    w.add({"the blower's loss at efficiency η", computer::Boundary::drive, work * (1 / pump_efficiency - 1), computer::Basis::declared, efficiency_source});
    return w;
  }

  // The Backend interface: one input, the control; outputs the angle and the wall.
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "Coanda flip-flop";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"control-port momentum", "1 (normal-form units)"}};
    d.outputs = {{"jet deflection", "rad"}, {"wall attached to", "1"}};
    d.time_scale = growth() > 0 ? p_.time_unit / relaxation_rate() : p_.time_unit;
    d.power = static_power();
    d.materials.materials = {{"air", "the working fluid and its supply"}, {"polymethyl methacrylate (acrylic)", "the chamber (declared)"}};
    d.model = "the supercritical pitchfork normal form of the jet's deflection with control, bias and additive noise (the monograph's ch. 18, after Guckenheimer and Holmes 1983 and Kramers 1940)";
    d.limits = {"a normal form valid near Re_c; large deflections qualitative", "no geometry, compressibility, acoustic delay or fan-out loading",
                "white additive noise", "coefficients, time unit and hydraulic figures declared"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, t_ = 0, theta_ = wall_angle();
    rng_ = calx::random::Stream(seed, 0xC0A4D4u, 0, 0);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::fluids::CoandaFlipFlop::apply: one input, the control");
    run(inputs[0], duration);
  }
  std::vector<double> read() const override { return {theta_, static_cast<double>(wall())}; }
  runtime::Provenance provenance() const override {
    auto p = simulator_provenance("Coanda flip-flop", describe().model, seed_);
    p.conditions = {{"Reynolds number", p_.reynolds}, {"bias", p_.bias}, {"noise intensity", p_.noise}};
    return p;
  }

 private:
  void advance(double u0, double um, double u1, double h) {
    if (p_.noise > 0) {
      theta_ += h * drift(theta_, u0) + std::sqrt(2 * p_.noise * h) * rng_.normal();
    } else {
      const double k1 = drift(theta_, u0), k2 = drift(theta_ + 0.5 * h * k1, um), k3 = drift(theta_ + 0.5 * h * k2, um), k4 = drift(theta_ + h * k3, u1);
      theta_ += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
    }
    t_ += h;
  }

  Parameters p_;
  double theta_ = 0, t_ = 0;
  std::uint64_t seed_ = 0;
  calx::random::Stream rng_{0, 0xC0A4D4u, 0, 0};
};

}  // namespace physical_computing::fluids
