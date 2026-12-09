#pragma once
// physical_computing::spintronics: the magnetic tunnel junction as a memory cell (spin-transfer-torque MRAM).
//
// The substrate. A perpendicular magnetic tunnel junction: a free layer of CoFeB whose magnetisation m is one
// macrospin, a fixed reference layer whose direction p = +z sets the low-resistance state, and an MgO tunnel
// barrier between them. A bit is m ≈ +p (parallel, P, low resistance) or m ≈ −p (antiparallel, AP); a current
// through the stack writes it by spin-transfer torque, a smaller one reads it.
//
// The model.
// - The free layer obeys the Landau–Lifshitz–Gilbert equation with Slonczewski's damping-like torque (physis
//   electromagnetism: Macrospin, step()), with an effective perpendicular anisotropy field B_K (interface
//   anisotropy less the shape term) and no transverse anisotropy, so that the cell is axially symmetric.
// - The torque as a field: a = ħ η I / (2 e M_s V) (Slonczewski 1996), η the spin-transfer efficiency, taken as
//   independent of the angle. The threshold current is I_c0 = 2 e α M_s V B_K / (ħ η) = (4 e α / (ħ η)) E_b, with
//   E_b = K V = M_s B_K V / 2 (Sun 2000), and the thermal stability factor is Δ = E_b / (k_B T).
// - The conductance follows Slonczewski's cosine law, G = (G_P + G_AP)/2 + (G_P − G_AP)/2 · m·p (Slonczewski
//   1989), with TMR = R_AP/R_P − 1.
// - Writing: a pulse of length t_p from a current source, or from a voltage source (I = V/R(m·p)); the energy
//   delivered is ∫ I V dt.
// - Write errors: with no thermal field during the pulse (the precessional regime), the switching time decreases
//   with the initial angle θ₀, which is thermal; a cell fails to switch within t_p exactly when θ₀ < θ*(t_p), so
//   the write error rate is the Boltzmann probability of a smaller initial angle,
//   ∫_{cos θ*}¹ e^{Δx²} dx / ∫₀¹ e^{Δx²} dx (x = cos θ₀ on the well's hemisphere).
// - Retention: at rest the bit reverses at the rate 1/(2T), T the exact mean first-passage time from the well's
//   bottom to the equator (physis axial_first_passage_time), to O(1/Δ); a bit is lost within t with probability
//   1 − exp(−t/(2T)).
// - Read disturbance: a read current I_r in the direction that writes AP biases the magnet by h = −I_r/I_c0 (exact
//   for this geometry, physis); the first passage over the lowered barrier gives the disturbance per read.
// State: m (unit vector), t (s). Parameters in SI (JunctionParameters); the material defaults are the monograph's
// table of materials (ch. 35: CoFeB, M_s = 1100 kA/m, α = 0.012), the geometry, B_K, η and the resistances are
// declared and illustrative, B_K set so that Δ = 60 at 300 K.
// Noise: the thermal field (Brown 1963) from a calx keyed stream; switchable (temperature 0 turns it off), and off
// during a write unless asked for.
// Integrator: Heun's method by rotations (physis), second order; the default step is 0.01/(γ B_K).
// Limits: one macrospin (no nucleation of domains in larger cells), η independent of angle and voltage, no
// field-like torque, no heating of the cell by the current, TMR independent of the bias, no transverse
// anisotropy (in-plane cells are not covered), the reference layer ideal.
// Checks: tests/check_macrospin.cpp.

#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "calx/quadrature/gauss_kronrod.hpp"
#include "calx/random/stream.hpp"
#include "calx/solvers/roots.hpp"
#include "physical_computing/runtime/backend.hpp"
#include "physis/electromagnetism/magnetisation.hpp"
#include "physis/units/constants.hpp"

namespace physical_computing::spintronics {

struct JunctionParameters {
  double diameter = 40e-9;                  // m, declared
  double thickness = 1.3e-9;                // free layer, m, declared
  double saturation_magnetisation = 1.1e6;  // A/m, CoFeB (monograph ch. 35, table of materials)
  double damping = 0.012;                   // α, CoFeB (monograph ch. 35)
  double anisotropy_field = 0.2765;         // effective perpendicular B_K, T; declared (Δ = 60 at 300 K)
  double efficiency = 0.6;                  // η, declared
  double resistance_parallel = 3e3;         // R_P, Ω, declared
  double tmr = 1.5;                         // R_AP/R_P − 1, declared
  double temperature = 300;                 // K
  double gyromagnetic_ratio = physis::electromagnetism::si::electron_gyromagnetic_ratio;

  double volume() const { return std::numbers::pi / 4 * diameter * diameter * thickness; }
  double barrier_energy() const { return 0.5 * saturation_magnetisation * anisotropy_field * volume(); }  // E_b, J
  double stability() const { return barrier_energy() / (physis::units::si::boltzmann * temperature); }  // Δ
  // I_c0 = 2 e α M_s V B_K / (ħ η), A.
  double critical_current() const {
    return 2 * physis::units::si::elementary_charge * damping * saturation_magnetisation * volume() * anisotropy_field /
           (physis::electromagnetism::si::reduced_planck * efficiency);
  }
  // Slonczewski's damping-like torque as a field, a = ħ η I / (2 e M_s V), T; a > 0 pushes m towards p.
  double torque_field(double current) const {
    return physis::electromagnetism::si::reduced_planck * efficiency * current /
           (2 * physis::units::si::elementary_charge * saturation_magnetisation * volume());
  }
  // R(m·p) by the cosine law of the conductance, Ω.
  double resistance(double mp) const {
    const double gp = 1 / resistance_parallel, gap = 1 / (resistance_parallel * (1 + tmr));
    return 1 / (0.5 * (gp + gap) + 0.5 * (gp - gap) * mp);
  }
  // Néel's time τ_N at the parameters' temperature, s.
  double neel_time() const {
    return (1 + damping * damping) * saturation_magnetisation * volume() /
           (2 * damping * gyromagnetic_ratio * physis::units::si::boltzmann * temperature);
  }
  // The free layer as a physis macrospin carrying the current I; the thermal field only if `thermal`.
  physis::electromagnetism::Macrospin macrospin(double current, bool thermal) const {
    physis::electromagnetism::Macrospin m;
    m.saturation_magnetisation = saturation_magnetisation, m.volume = volume(), m.damping = damping;
    m.gyromagnetic_ratio = gyromagnetic_ratio, m.anisotropy_field = anisotropy_field;
    m.easy_axis = {0, 0, 1}, m.polariser = {0, 0, 1}, m.damping_like = torque_field(current);
    m.temperature = thermal ? temperature : 0;
    return m;
  }
};

// The outcome of a write pulse.
struct WriteResult {
  bool switched = false;     // m·p changed sign before the pulse ended
  double switching_time = 0;  // the first crossing of the equator, s (0 if not switched)
  double energy = 0;          // ∫ I V dt over the pulse, J
  double final_projection = 0;  // m·p at the end
};

class MemoryJunction final : public runtime::Backend {
 public:
  explicit MemoryJunction(JunctionParameters p = {}, double step = 0) : p_(p) {
    if (!(p_.diameter > 0 && p_.thickness > 0 && p_.saturation_magnetisation > 0 && p_.damping > 0 && p_.anisotropy_field > 0 &&
          p_.efficiency > 0 && p_.resistance_parallel > 0 && p_.tmr > -1 && p_.temperature >= 0))
      throw std::invalid_argument("physical_computing::spintronics::MemoryJunction: positive geometry, magnetisation, damping, anisotropy, efficiency and resistance");
    dt_ = step > 0 ? step : 0.01 / (p_.gyromagnetic_ratio * p_.anisotropy_field);
    reset(0);
  }

  const JunctionParameters& parameters() const { return p_; }
  double step_size() const { return dt_; }
  const physis::electromagnetism::Vec3& magnetisation() const { return m_; }
  void set_magnetisation(const physis::electromagnetism::Vec3& m) { m_ = physis::electromagnetism::normalised(m); }
  double projection() const { return m_[2]; }  // m·p
  double resistance() const { return p_.resistance(m_[2]); }

  // A write pulse of length t_p from a current source (voltage_source = false: `drive` is I, A) or a voltage source
  // (`drive` is V, volts). With `thermal` the thermal field acts during the pulse, drawn from `noise`.
  WriteResult write(double drive, double duration, bool voltage_source = false, bool thermal = false, calx::random::Stream* noise = nullptr) {
    WriteResult r;
    const double s0 = m_[2];
    const long n = std::max(1L, static_cast<long>(std::llround(duration / dt_)));
    const double h = duration / n;
    auto current = [&](double mp) { return voltage_source ? drive / p_.resistance(mp) : drive; };
    for (long k = 0; k < n; k++) {
      const double mp0 = m_[2], i0 = current(mp0);
      physis::electromagnetism::step(p_.macrospin(i0, thermal), m_, h, thermal ? (noise ? noise : &rng_) : nullptr);
      const double mp1 = m_[2], i1 = current(mp1);
      r.energy += 0.5 * h * (i0 * i0 * p_.resistance(mp0) + i1 * i1 * p_.resistance(mp1));  // trapezoid of I²R
      if (!r.switched && mp0 * s0 > 0 && mp1 * s0 <= 0) {
        r.switched = true;
        r.switching_time = t_ + h * (mp0 / (mp0 - mp1));  // linear interpolation of the crossing
      }
      t_ += h;
    }
    if (r.switched) r.switching_time -= (t_ - n * h);
    r.final_projection = m_[2];
    return r;
  }

  // The switching time under a current source with no thermal field, from the initial angle θ₀ (measured from the
  // initial easy direction) to the equator: physis's closed form with a = torque_field(I).
  double switching_time(double current, double theta0) const {
    return physis::electromagnetism::stt_switching_time(p_.gyromagnetic_ratio, p_.damping, p_.anisotropy_field, p_.torque_field(current), theta0,
                                                        std::numbers::pi / 2);
  }
  // The write error rate of a current pulse (I, t_p) in the precessional regime, as above. Throws if I ≤ I_c0.
  double write_error_rate(double current, double duration) const {
    const double sigma = p_.stability();
    // θ*: the initial angle whose switching time is t_p; switching_time is decreasing in θ₀.
    auto f = [&](double th) { return switching_time(current, th) - duration; };
    double lo = 1e-12, hi = std::numbers::pi / 2 - 1e-9;
    if (f(lo) < 0) return 0;  // even the smallest angle switches in time
    if (f(hi) > 0) return 1;
    const double ts = calx::solvers::brent(f, lo, hi, 1e-15).x;
    return boltzmann_angle_probability(sigma, ts);
  }
  // P(θ₀ < θ*) for the equilibrium distribution on the well's hemisphere, density ∝ e^{σx²} in x = cos θ₀.
  static double boltzmann_angle_probability(double sigma, double theta) {
    auto w = [sigma](double x) { return std::exp(sigma * (x * x - 1)); };
    const double num = calx::quadrature::integrate(w, std::cos(theta), 1.0, 1e-300, 1e-12).value;
    const double den = calx::quadrature::integrate(w, 0.0, 1.0, 1e-300, 1e-12).value;
    return num / den;
  }
  // Draws an initial state of the well around −p or +p (`up`) from the equilibrium distribution at the
  // parameters' temperature, by inverting P(θ₀ < θ) by bisection (60 halvings).
  physis::electromagnetism::Vec3 thermal_state(bool up, calx::random::Stream& rng) const {
    const double sigma = p_.stability();
    const double u = rng.uniform();
    double lo = 0, hi = std::numbers::pi / 2;
    for (int it = 0; it < 60; it++) {
      const double mid = 0.5 * (lo + hi);
      (boltzmann_angle_probability(sigma, mid) < u ? lo : hi) = mid;
    }
    const double th = 0.5 * (lo + hi), ph = 2 * std::numbers::pi * rng.uniform();
    const double z = up ? std::cos(th) : -std::cos(th);
    return {std::sin(th) * std::cos(ph), std::sin(th) * std::sin(ph), z};
  }

  // The mean time between thermal reversals at rest, 2T (s), and the probability of losing a bit within t.
  double retention_time() const {
    return 2 * physis::electromagnetism::axial_first_passage_time(p_.stability(), p_.neel_time());
  }
  double retention_failure(double t) const { return -std::expm1(-t / retention_time()); }
  // The probability that a read of current I_r (in the direction that writes AP) for t_r disturbs a P bit: the
  // first passage over the barrier lowered by the bias h = −I_r/I_c0, 1 − exp(−t_r/(2T_h)).
  double read_disturbance(double read_current, double read_time) const {
    const double h = -read_current / p_.critical_current();
    const double t = physis::electromagnetism::axial_first_passage_time(p_.stability(), h, p_.neel_time(), 1.0, 0.0);
    return -std::expm1(-read_time / (2 * t));
  }

  // Backend: one input (the current through the stack, A), one output (the resistance, Ω); the thermal field acts.
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "spintronics", d.substrate = "magnetic tunnel junction (STT-MRAM cell)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"current", "A"}};
    d.outputs = {{"resistance", "ohm"}};
    d.time_scale = (1 + p_.damping * p_.damping) / (p_.damping * p_.gyromagnetic_ratio * p_.anisotropy_field);
    d.materials.materials = {{"cobalt", "CoFeB free and reference layers"}, {"boron", "CoFeB"}, {"magnesium", "MgO tunnel barrier"},
                             {"platinum group metals", "synthetic antiferromagnet spacers and seeds (Ru, Pt)"},
                             {"tantalum", "buffer and capping layers"}, {"silicon metal", "the substrate and its access transistors"}};
    d.materials.hazards = {"cobalt compounds: sensitising, carcinogenic category 1B as dusts (EU CLP)"};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "macrospin LLG with Slonczewski's torque (physis), cosine law of the tunnel conductance; Néel–Brown retention";
    d.limits = {"one macrospin", "torque efficiency independent of angle and bias", "no Joule heating", "TMR independent of bias",
                "illustrative geometry and resistances"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, t_ = 0, m_ = {0, 0, -1}, rng_ = calx::random::Stream(seed, 0x4D72, 0, 0);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::spintronics::MemoryJunction::apply: one input, the current");
    write(inputs[0], duration, false, p_.temperature > 0, &rng_);
  }
  std::vector<double> read() const override { return {resistance()}; }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance pr;
    pr.kind = runtime::BackendKind::simulator, pr.family = "spintronics", pr.substrate = "magnetic tunnel junction (STT-MRAM cell)";
    pr.model = "macrospin LLG with Slonczewski's torque", pr.version = "0.1 (ADR 0076)", pr.seed = seed_;
    pr.conditions = {{"stability factor", p_.stability()}, {"critical current (A)", p_.critical_current()}, {"temperature (K)", p_.temperature}};
    return pr;
  }

 private:
  JunctionParameters p_;
  double dt_ = 0, t_ = 0;
  physis::electromagnetism::Vec3 m_{0, 0, -1};
  std::uint64_t seed_ = 0;
  calx::random::Stream rng_{0, 0x4D72, 0, 0};
};

}  // namespace physical_computing::spintronics
