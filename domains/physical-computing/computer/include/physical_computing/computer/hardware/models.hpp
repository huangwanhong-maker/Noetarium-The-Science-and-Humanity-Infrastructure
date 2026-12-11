// The kinds of device a computer is made of, each a model of its energy (theory note §1.8), and the registry that
// holds them.
//
// Eighteen kinds, each as small as its physics allows:
//
//   core          the primitive: the run's dissipation, or operations × energy per operation, or power × duration
//   converter     a DAC (role input) or an ADC (role output): Walden's figure of merit × 2^bits per sample, or power / rate
//   transducer    what puts an input into the medium (a modulator, an electrode, a piezo): energy per sample / efficiency
//   detector      what takes an output from it (a photodiode and its amplifier, a camera): energy per sample, or power ×
//                 integration time, / efficiency
//   memory        bits moved per run × energy per bit
//   link          communication: bits / payload efficiency × hops × (energy per bit + energy per bit-metre × length),
//                 and a constant power while the link is up
//   source        what supplies the core's own energy (a laser, an RF amplifier): its losses, core × (1/η − 1)
//   drive         what holds the medium in its working state (bias, fields, heaters on a chip): delivered power × time / η
//   pump          a fluidic drive: pressure × flow × time / η
//   heater        a thermostat holding its zone above the ambient: conductance × (setpoint − ambient)⁺ / η, on all the time
//   refrigerator  lifts its zone's heat to the room: Carnot's work / fraction, or a specific power, or a constant input
//                 power with a capacity it must not exceed
//   controller    the classical controller: power × time, and calibration spread over the results between calibrations
//   consumable    what a run uses up: embodied energy × runs / reuse (not electrical)
//   verifier      the digital check of a result
//   fabrication   making the substrate: (fabrication + materials) over the results of its lifetime (not electrical)
//   supply        power conversion between the wall and the devices it feeds: their draw / η
//   standby       a draw while the system waits
//   generic       a device described as data: power, and energies per run, result, sample, operation and bit
//
// Every kind also takes count (identical units), standby_power (while waiting), embodied and lifetime.
//
// Each model satisfies the obligations of system.hpp: monotone in each input in its declared direction (M1), branches
// on what is declared and never on values (M2), reading everything through the Reader (M3).
#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <physical_computing/computer/hardware/system.hpp>

namespace physical_computing::computer::hardware {

namespace models {

inline constexpr double inf = std::numeric_limits<double>::infinity();
inline constexpr double tiny = std::numeric_limits<double>::min();

inline double samples_of(const Reader& x, std::string_view role) {
  if (x.has("samples_per_run")) return x.get("samples_per_run", 0);
  const Workload& w = x.workload();
  return role == "input" ? w.samples_in : w.samples_out;
}

// The bits a memory or a link moves per run: what it carries of the run, or what it declares.
inline double bits_of(const Reader& x, const Device& d) {
  const Workload& w = x.workload();
  if (d.carries == "inputs") return w.bits_in;
  if (d.carries == "outputs") return w.bits_out;
  if (d.carries == "inputs_outputs") return w.bits_in + w.bits_out;
  if (d.carries == "memory") return w.memory_bits >= 0 ? w.memory_bits : x.get("bits_per_run", 0);
  if (x.has("bits_per_run")) return x.get("bits_per_run", 0);
  return std::max(0.0, w.memory_bits);
}

inline void require_role(const Device& d, bool allow_empty) {
  if (d.role == "input" || d.role == "output" || (allow_empty && d.role.empty())) return;
  throw std::invalid_argument("the device " + d.id + " (" + d.kind + ") has role \"" + d.role + "\": input or output");
}

class Core final : public Model {
 public:
  std::string_view kind() const override { return "core"; }
  std::string_view about() const override { return "the primitive itself: the run's dissipation where the model computes it, else operations × energy per operation, else power × duration"; }
  std::vector<Input> inputs() const override { return {{"energy_per_operation", "J/op", +1, 0, inf, "declared per operation"}, {"power", "W", +1, 0, inf, "while the substrate runs"}}; }
  Stage stage(const Device&) const override { return Stage::core; }
  Order order() const override { return Order::core; }
  bool present(const Device& d, const Workload& w) const override { return w.core_energy >= 0 || d.has("energy_per_operation") || d.has("power"); }
  Output evaluate(const Reader& x, const Device&) const override {
    const Workload& w = x.workload();
    double per = 0;
    if (w.core_energy >= 0) per = w.core_energy;
    else if (x.has("energy_per_operation") && w.operations >= 0) per = w.operations * x.get("energy_per_operation", 0);
    else if (x.has("power")) per = x.get("power", 0) * std::max(0.0, w.duration);
    Output o;
    o.energy = x.runs() * per;
    o.heat = o.energy;
    return o;
  }
  std::string detail(const Device&) const override { return "the run's dissipation where the model computes it; else operations × energy per operation, or power × duration"; }
};

class Converter final : public Model {
 public:
  std::string_view kind() const override { return "converter"; }
  std::string_view about() const override { return "a DAC (role input) or an ADC (role output): Walden's figure of merit × 2^bits per sample, or power / rate"; }
  std::vector<Input> inputs() const override {
    return {{"bits", "bit", +1, 0, 64, "resolution (effective bits)"},
            {"fom", "J/step", +1, 0, inf, "Walden's figure of merit: energy per conversion step"},
            {"power", "W", +1, 0, inf, "drawn at the sampling rate"},
            {"rate", "1/s", -1, tiny, inf, "samples per second at that power"},
            {"samples_per_run", "1", +1, 0, inf, "where the run does not say"}};
  }
  Stage stage(const Device& d) const override { return d.role == "input" ? Stage::encoding : Stage::readout; }
  void validate(const Device& d) const override { require_role(d, false); }
  bool present(const Device& d, const Workload&) const override { return d.has("fom") || (d.has("power") && d.has("rate")); }
  Output evaluate(const Reader& x, const Device& d) const override {
    double per = 0;
    if (x.has("fom")) per = x.get("fom", 0) * std::exp2(x.get("bits", 8));
    else if (x.has("power") && x.has("rate")) per = x.get("power", 0) / x.get("rate", 1);
    Output o;
    o.energy = x.runs() * samples_of(x, d.role) * per;
    o.heat = o.energy;
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device& d) const override {
    if (d.role != "output") return std::nullopt;
    const double bits = x.has("bits") ? x.get("bits", 8) : (x.workload().samples_out > 0 && x.workload().bits_out > 0 ? x.workload().bits_out / x.workload().samples_out : -1);
    if (bits < 0) return std::nullopt;
    return x.runs() * samples_of(x, d.role) * oh::adc_floor(x.zone_temperature(+1), bits);
  }
  std::string floor_law(const Device& d) const override { return d.role == "output" ? "8 k_B T · SNR per conversion, SNR = 1.5 · 4^b (Murmann 2008)" : ""; }
  std::string detail(const Device& d) const override {
    return std::string(d.role == "input" ? "samples in" : "samples out") + " × (figure of merit × 2^bits, or power / rate)";
  }
};

class Transducer final : public Model {
 public:
  std::string_view kind() const override { return "transducer"; }
  std::string_view about() const override { return "what puts an input into the medium, or takes an output out as an actuator: energy per sample / efficiency"; }
  std::vector<Input> inputs() const override {
    return {{"energy_per_sample", "J/sample", +1, 0, inf, ""}, {"efficiency", "1", -1, tiny, 1, ""}, {"samples_per_run", "1", +1, 0, inf, ""}};
  }
  Stage stage(const Device& d) const override { return d.role == "output" ? Stage::readout : Stage::encoding; }
  void validate(const Device& d) const override { require_role(d, true); }
  bool present(const Device& d, const Workload&) const override { return d.has("energy_per_sample"); }
  Output evaluate(const Reader& x, const Device& d) const override {
    Output o;
    o.energy = x.runs() * samples_of(x, d.role.empty() ? "input" : d.role) * x.get("energy_per_sample", 0) / x.get("efficiency", 1);
    o.heat = o.energy;
    return o;
  }
  std::string detail(const Device&) const override { return "samples × energy per sample / efficiency"; }
};

class Detector final : public Model {
 public:
  std::string_view kind() const override { return "detector"; }
  std::string_view about() const override { return "what takes an output from the medium (a photodiode and its amplifier, a camera): energy per sample, or power × integration time, / efficiency"; }
  std::vector<Input> inputs() const override {
    return {{"energy_per_sample", "J/sample", +1, 0, inf, ""},
            {"power", "W", +1, 0, inf, "while integrating"},
            {"integration_time", "s", +1, 0, inf, "per sample"},
            {"efficiency", "1", -1, tiny, 1, ""},
            {"photon_energy", "J", +1, 0, inf, "for the shot-noise floor"},
            {"samples_per_run", "1", +1, 0, inf, ""}};
  }
  Stage stage(const Device& d) const override { return d.role == "input" ? Stage::encoding : Stage::readout; }
  void validate(const Device& d) const override { require_role(d, true); }
  bool present(const Device& d, const Workload&) const override { return d.has("energy_per_sample") || (d.has("power") && d.has("integration_time")); }
  Output evaluate(const Reader& x, const Device& d) const override {
    double per = 0;
    if (x.has("energy_per_sample")) per = x.get("energy_per_sample", 0);
    else if (x.has("power") && x.has("integration_time")) per = x.get("power", 0) * x.get("integration_time", 0);
    Output o;
    o.energy = x.runs() * samples_of(x, d.role.empty() ? "output" : d.role) * per / x.get("efficiency", 1);
    o.heat = o.energy;
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device& d) const override {
    const Workload& w = x.workload();
    if (!x.has("photon_energy") || !(w.samples_out > 0) || !(w.bits_out > 0)) return std::nullopt;
    return x.runs() * samples_of(x, d.role.empty() ? "output" : d.role) * oh::shot_noise_floor(x.get("photon_energy", 0), w.bits_out / w.samples_out);
  }
  std::string floor_law(const Device&) const override { return "the shot-noise floor: SNR(b) = 1.5 · 4^b photons of h ν per reading"; }
  std::string detail(const Device&) const override { return "samples × (energy per sample, or power × integration time) / efficiency"; }
};

class Memory final : public Model {
 public:
  std::string_view kind() const override { return "memory"; }
  std::string_view about() const override { return "bits moved to and from memory per run × energy per bit"; }
  std::vector<Input> inputs() const override { return {{"energy_per_bit", "J/bit", +1, 0, inf, ""}, {"bits_per_run", "bit", +1, 0, inf, "where the run does not say"}}; }
  Stage stage(const Device&) const override { return Stage::memory_io; }
  bool present(const Device& d, const Workload&) const override { return d.has("energy_per_bit"); }
  Output evaluate(const Reader& x, const Device& d) const override {
    Output o;
    o.energy = x.runs() * bits_of(x, d) * x.get("energy_per_bit", 0);
    o.heat = o.energy;
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device& d) const override { return x.runs() * oh::shannon_floor(x.zone_temperature(+1), bits_of(x, d)); }
  std::string floor_law(const Device&) const override { return "k_B T ln 2 per bit communicated (Shannon)"; }
  std::string detail(const Device&) const override { return "bits moved per run × energy per bit"; }
};

class Link final : public Model {
 public:
  std::string_view kind() const override { return "link"; }
  std::string_view about() const override { return "communication: bits / payload efficiency × hops × (energy per bit + energy per bit-metre × length), and power while the link is up"; }
  std::vector<Input> inputs() const override {
    return {{"energy_per_bit", "J/bit", +1, 0, inf, "the transceiver's or serialiser's, whatever the distance"},
            {"energy_per_bit_metre", "J/bit/m", +1, 0, inf, "what grows with distance (a wire's charge)"},
            {"length", "m", +1, 0, inf, ""},
            {"hops", "1", +1, 0, inf, "links traversed"},
            {"payload_efficiency", "1", -1, tiny, 1, "payload bits / line bits: coding and protocol"},
            {"bits_per_run", "bit", +1, 0, inf, "where the run does not say"},
            {"power", "W", +1, 0, inf, "drawn while the link is up, whatever it carries"}};
  }
  Stage stage(const Device&) const override { return Stage::memory_io; }
  bool present(const Device& d, const Workload&) const override { return d.has("energy_per_bit") || d.has("energy_per_bit_metre") || d.has("power"); }
  Output evaluate(const Reader& x, const Device& d) const override {
    const double line_bits = bits_of(x, d) / x.get("payload_efficiency", 1);
    const double per_bit = x.get("energy_per_bit", 0) + x.get("energy_per_bit_metre", 0) * x.get("length", 0);
    const double power = x.get("power", 0);
    Output o;
    o.energy = x.runs() * line_bits * x.get("hops", 1) * per_bit + power * x.active();
    if (x.always_on()) o.waiting = power * x.waiting();
    o.heat = o.energy + o.waiting;
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device& d) const override { return x.runs() * oh::shannon_floor(x.zone_temperature(+1), bits_of(x, d)); }
  std::string floor_law(const Device&) const override { return "k_B T ln 2 per payload bit communicated (Shannon)"; }
  std::string detail(const Device&) const override { return "bits / payload efficiency × hops × (energy per bit + energy per bit-metre × length) + power × time up"; }
};

class Source final : public Model {
 public:
  std::string_view kind() const override { return "source"; }
  std::string_view about() const override { return "what supplies the core's own energy (a laser, an RF amplifier): its losses, the core's energy × (1/η − 1)"; }
  std::vector<Input> inputs() const override { return {{"efficiency", "1", -1, tiny, 1, "wall-plug"}}; }
  Stage stage(const Device&) const override { return Stage::drive; }
  Order order() const override { return Order::source; }
  bool present(const Device& d, const Workload&) const override { return d.has("efficiency"); }
  Output evaluate(const Reader& x, const Device&) const override {
    Output o;
    o.energy = x.has("efficiency") ? x.supplied_core() * (1 / x.get("efficiency", 1) - 1) : 0.0;
    o.heat = o.energy;
    return o;
  }
  std::string detail(const Device&) const override { return "the energy of the cores it supplies × (1/η − 1): the source's own losses"; }
};

// The power a drive delivers into the medium. A drive of role "run" takes the run's, where the model computes it, else
// its declared power (the eleven-stage account's rule, which a translated profile keeps); any other drive takes its
// declared power, else the run's, so that several drives of one system (a bias, phase heaters) do not each book the
// run's power. The branch is on what is declared (M2).
inline double delivered_of(const Reader& x, const Device& d) {
  const double run = x.workload().delivered_power;
  if (d.role == "run") return run >= 0 ? run : x.get("power", 0);
  return x.has("power") ? x.get("power", 0) : (run >= 0 ? run : 0.0);
}

class Drive final : public Model {
 public:
  std::string_view kind() const override { return "drive"; }
  std::string_view about() const override { return "what holds the medium in its working state (bias, fields, phase heaters): delivered power × time / efficiency"; }
  std::vector<Input> inputs() const override { return {{"power", "W", +1, 0, inf, "delivered into the medium"}, {"efficiency", "1", -1, tiny, 1, "of the source"}}; }
  Stage stage(const Device&) const override { return Stage::drive; }
  bool present(const Device& d, const Workload& w) const override { return w.delivered_power >= 0 || d.has("power"); }
  void validate(const Device& d) const override {
    if (!d.role.empty() && d.role != "run")
      throw std::invalid_argument("the drive " + d.id + " has role \"" + d.role + "\": \"run\" (the run's delivered power first) or none (its declared power first)");
  }
  Output evaluate(const Reader& x, const Device& d) const override {
    const double p = delivered_of(x, d), eta = x.get("efficiency", 1);
    Output o;
    o.energy = p * x.active() / eta;
    if (x.always_on()) o.waiting = p * x.waiting() / eta;
    o.heat = p * (x.active() + (x.always_on() ? x.waiting() : 0.0));
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device& d) const override { return delivered_of(x, d) * x.active(); }
  std::string floor_law(const Device&) const override { return "the power delivered into the medium at efficiency one: a reference, not a law"; }
  std::string detail(const Device&) const override { return "power delivered into the medium × time / the source's efficiency"; }
};

class Pump final : public Model {
 public:
  std::string_view kind() const override { return "pump"; }
  std::string_view about() const override { return "a fluidic drive: pressure × flow × time / efficiency"; }
  std::vector<Input> inputs() const override { return {{"pressure", "Pa", +1, 0, inf, ""}, {"flow", "m3/s", +1, 0, inf, ""}, {"efficiency", "1", -1, tiny, 1, "hydraulic power / electrical power"}}; }
  Stage stage(const Device&) const override { return Stage::drive; }
  bool present(const Device& d, const Workload&) const override { return d.has("pressure") && d.has("flow"); }
  Output evaluate(const Reader& x, const Device&) const override {
    const double p = x.get("pressure", 0) * x.get("flow", 0), eta = x.get("efficiency", 1);
    Output o;
    o.energy = p * x.active() / eta;
    if (x.always_on()) o.waiting = p * x.waiting() / eta;
    o.heat = p * (x.active() + (x.always_on() ? x.waiting() : 0.0));
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device&) const override { return x.get("pressure", 0) * x.get("flow", 0) * x.active(); }
  std::string floor_law(const Device&) const override { return "the hydraulic power delivered at efficiency one: a reference, not a law"; }
  std::string detail(const Device&) const override { return "pressure × flow × time / efficiency"; }
};

class Heater final : public Model {
 public:
  std::string_view kind() const override { return "heater"; }
  std::string_view about() const override { return "a thermostat holding its zone above the ambient: conductance × (setpoint − ambient)⁺ / efficiency, on through the waiting as well"; }
  std::vector<Input> inputs() const override {
    return {{"conductance", "W/K", +1, 0, inf, "from the zone to the ambient"},
            {"setpoint", "K", +1, tiny, inf, "the zone's temperature where not declared"},
            {"efficiency", "1", -1, tiny, inf, "1 for a resistance; a heat pump's coefficient of performance may exceed 1"}};
  }
  Stage stage(const Device&) const override { return Stage::drive; }
  bool default_always_on(const Device&) const override { return true; }
  bool present(const Device& d, const Workload&) const override { return d.has("conductance"); }
  Output evaluate(const Reader& x, const Device&) const override {
    const double set = x.has("setpoint") ? x.get("setpoint", 300) : x.zone_temperature(+1);
    const double ambient = x.condition("ambient_temperature", -1, 300);
    const double p = x.get("conductance", 0) * std::max(0.0, set - ambient) / x.get("efficiency", 1);
    Output o;
    o.energy = p * x.active();
    if (x.always_on()) o.waiting = p * x.waiting();
    return o;  // its heat replaces what the zone loses to the ambient
  }
  std::string detail(const Device&) const override { return "conductance × (setpoint − ambient)⁺ / efficiency × time held"; }
};

class Refrigerator final : public Model {
 public:
  std::string_view kind() const override { return "refrigerator"; }
  std::string_view about() const override { return "lifts the heat of the zone it cools to the room: Carnot's work / fraction, or a specific power, or a constant input power with a capacity"; }
  std::vector<Input> inputs() const override {
    return {{"carnot_fraction", "1", -1, tiny, 1, "its coefficient of performance / Carnot's"},
            {"specific_power", "1", +1, 0, inf, "wall watts per watt lifted at the cold temperature"},
            {"input_power", "W", +1, 0, inf, "a constant draw while it runs, whatever the load"},
            {"capacity", "W", +1, 0, inf, "what it can lift at the cold temperature"},
            {"cold_temperature", "K", -1, tiny, inf, "the zone's temperature where not declared"},
            {"reject_temperature", "K", +1, tiny, inf, "the ambient, or the zone it rejects to, where not declared"},
            {"heat_fraction", "1", +1, 0, 1, "the share of its zone's dissipation that reaches the cold stage"},
            {"heat_leak", "W", +1, 0, inf, "static, into the cold stage"}};
  }
  Stage stage(const Device&) const override { return Stage::cooling; }
  Order order() const override { return Order::refrigerator; }
  bool default_always_on(const Device& d) const override { return d.has("input_power"); }
  void validate(const Device& d) const override {
    if (d.cools.empty()) throw std::invalid_argument("the refrigerator " + d.id + " names no zone it cools");
  }
  bool present(const Device& d, const Workload&) const override {
    return d.has("input_power") || d.has("specific_power") || d.has("carnot_fraction") || d.has("cold_temperature");
  }
  struct Lift {
    double heat = 0, cold = 0, reject = 0, on = 0;
  };
  static Lift lift(const Reader& x, const Device& d) {
    Lift l;
    l.cold = x.has("cold_temperature") ? x.get("cold_temperature", 4) : x.zone_temperature_of(d.cools, -1);
    l.reject = x.has("reject_temperature") ? x.get("reject_temperature", 300)
               : d.rejects_to.empty()      ? x.condition("ambient_temperature", +1, 300)
                                           : x.zone_temperature_of(d.rejects_to, +1);
    l.on = x.active() + (x.always_on() ? x.waiting() : 0.0);
    l.heat = x.get("heat_fraction", 1) * x.zone_heat() + x.get("heat_leak", 0) * l.on;
    return l;
  }
  Output evaluate(const Reader& x, const Device& d) const override {
    const Lift l = lift(x, d);
    const double carnot = l.reject > l.cold ? oh::carnot_work(l.heat, l.cold, l.reject) : 0.0;
    Output o;
    if (x.has("input_power")) {
      const double p = x.get("input_power", 0);
      o.energy = p * x.active();
      if (x.always_on()) o.waiting = p * x.waiting();
      if (l.on > 0 && x.has("capacity") && l.heat / l.on > x.get("capacity", inf) * (1 + 1e-12))
        o.fault = "it must lift " + std::to_string(l.heat / l.on) + " W at " + std::to_string(l.cold) + " K and holds " + std::to_string(x.get("capacity", 0)) + " W";
      else if (l.on > 0 && carnot / l.on > p * (1 + 1e-12))
        o.fault = "lifting " + std::to_string(l.heat / l.on) + " W at " + std::to_string(l.cold) + " K needs at least " + std::to_string(carnot / l.on) + " W by Carnot, more than its " + std::to_string(p) + " W";
    } else if (x.has("specific_power")) {
      o.energy = l.heat * x.get("specific_power", 0);
    } else {
      o.energy = carnot / x.get("carnot_fraction", 1);
    }
    o.heat = l.heat + o.energy + o.waiting;  // rejected, into the zone it rejects to
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device& d) const override {
    const Lift l = lift(x, d);
    return l.reject > l.cold ? oh::carnot_work(l.heat, l.cold, l.reject) : 0.0;
  }
  std::string floor_law(const Device&) const override { return "Carnot's work for the heat it lifts (fraction one)"; }
  std::string detail(const Device& d) const override {
    if (d.has("input_power")) return "its input power × the time it runs";
    if (d.has("specific_power")) return "heat lifted × specific power";
    return "heat lifted × (T_reject − T_cold) / T_cold / Carnot's fraction";
  }
};

class Controller final : public Model {
 public:
  std::string_view kind() const override { return "controller"; }
  std::string_view about() const override { return "the classical controller: power × time, and calibration spread over the results between calibrations"; }
  std::vector<Input> inputs() const override {
    return {{"power", "W", +1, 0, inf, ""}, {"calibration_energy", "J", +1, 0, inf, ""}, {"results_per_calibration", "1", -1, 1, inf, ""}};
  }
  Stage stage(const Device&) const override { return Stage::control; }
  bool present(const Device& d, const Workload&) const override { return d.has("power") || d.has("calibration_energy"); }
  Output evaluate(const Reader& x, const Device&) const override {
    const double p = x.get("power", 0);
    Output o;
    o.energy = p * x.active() + x.get("calibration_energy", 0) / x.get("results_per_calibration", 1);
    if (x.always_on()) o.waiting = p * x.waiting();
    o.heat = o.energy + o.waiting;
    return o;
  }
  std::string detail(const Device&) const override { return "power × time + calibration / results between calibrations"; }
};

class Consumable final : public Model {
 public:
  std::string_view kind() const override { return "consumable"; }
  std::string_view about() const override { return "what a run uses up (reagents, cells, cryogens): its embodied energy × runs / reuse"; }
  std::vector<Input> inputs() const override { return {{"energy", "J", +1, 0, inf, "embodied, per run's worth"}, {"reuse_runs", "1", -1, 1, inf, ""}, {"gibbs", "J", +1, 0, inf, "per run's worth: the floor"}}; }
  Stage stage(const Device&) const override { return Stage::consumables; }
  bool electrical(const Device&) const override { return false; }
  bool present(const Device& d, const Workload&) const override { return d.has("energy"); }
  Output evaluate(const Reader& x, const Device&) const override {
    Output o;
    o.energy = x.runs() * x.get("energy", 0) / x.get("reuse_runs", 1);
    return o;
  }
  std::optional<double> floor(const Reader& x, const Device&) const override {
    if (!x.has("gibbs")) return std::nullopt;
    return x.runs() * x.get("gibbs", 0) / x.get("reuse_runs", 1);
  }
  std::string floor_law(const Device&) const override { return "the Gibbs energy the run's reaction consumes"; }
  std::string detail(const Device&) const override { return "embodied energy × runs / runs of reuse"; }
};

class Verifier final : public Model {
 public:
  std::string_view kind() const override { return "verifier"; }
  std::string_view about() const override { return "the digital check that makes a result a verified one"; }
  std::vector<Input> inputs() const override { return {{"energy", "J", +1, 0, inf, "per result"}}; }
  Stage stage(const Device&) const override { return Stage::verification; }
  bool present(const Device& d, const Workload&) const override { return d.has("energy"); }
  Output evaluate(const Reader& x, const Device&) const override {
    Output o;
    o.energy = x.get("energy", 0);
    o.heat = o.energy;
    return o;
  }
  std::string detail(const Device&) const override { return "the digital check of a result"; }
};

// Results over a lifetime, the substrate active a fraction u of it, `active` seconds of runs per result; the per-result
// share of a fixed energy is fixed / max(1, results), nought where no lifetime is declared.
inline double spread(double fixed, double lifetime, double utilisation, double active) {
  if (!(fixed > 0)) return 0.0;
  const double results = active > 0 ? lifetime * utilisation / active : inf;
  return std::isfinite(results) && results > 0 ? fixed / std::max(1.0, results) : 0.0;
}

class Fabrication final : public Model {
 public:
  std::string_view kind() const override { return "fabrication"; }
  std::string_view about() const override { return "making the substrate: (fabrication + materials) over the results of its lifetime"; }
  std::vector<Input> inputs() const override { return {{"energy", "J", +1, 0, inf, "fabrication"}, {"materials", "J", +1, 0, inf, "embodied in the materials"}}; }
  Stage stage(const Device&) const override { return Stage::embodied; }
  bool electrical(const Device&) const override { return false; }
  bool present(const Device& d, const Workload&) const override { return d.has("energy") || d.has("materials"); }
  Output evaluate(const Reader& x, const Device&) const override {
    Output o;
    o.embodied = spread(x.get("energy", 0) + x.get("materials", 0), x.get("lifetime", inf), x.utilisation(-1), x.active());
    return o;
  }
  std::string detail(const Device&) const override { return "(fabrication + materials) / results over the lifetime"; }
};

class Supply final : public Model {
 public:
  std::string_view kind() const override { return "supply"; }
  std::string_view about() const override { return "power conversion between the wall and the devices it feeds: their draw / η, the losses booked with each device fed"; }
  std::vector<Input> inputs() const override { return {{"efficiency", "1", -1, tiny, 1, "output / input power"}}; }
  Stage stage(const Device&) const override { return Stage::idle; }
  Order order() const override { return Order::supply; }
  bool present(const Device& d, const Workload&) const override { return d.has("efficiency"); }
  Output evaluate(const Reader&, const Device&) const override { return {}; }
  std::string detail(const Device&) const override { return "the draw of the devices it feeds × (1/η − 1), booked with each; its no-load loss while waiting"; }
};

class Standby final : public Model {
 public:
  std::string_view kind() const override { return "standby"; }
  std::string_view about() const override { return "a draw while the system waits between results"; }
  std::vector<Input> inputs() const override { return {{"power", "W", +1, 0, inf, "while waiting"}}; }
  Stage stage(const Device&) const override { return Stage::idle; }
  bool present(const Device& d, const Workload&) const override { return d.has("power"); }
  Output evaluate(const Reader& x, const Device&) const override {
    Output o;
    o.waiting = x.get("power", 0) * x.waiting();
    o.heat = o.waiting;
    return o;
  }
  std::string detail(const Device&) const override { return "standby power × waiting time, (1 − u)/u of the active time"; }
};

class Generic final : public Model {
 public:
  std::string_view kind() const override { return "generic"; }
  std::string_view about() const override { return "a device described as data: power, and energies per run, per result, per sample, per operation and per bit, / efficiency"; }
  std::vector<Input> inputs() const override {
    return {{"power", "W", +1, 0, inf, "while the substrate runs (and waits, where always on)"},
            {"energy_per_run", "J", +1, 0, inf, ""},
            {"energy_per_result", "J", +1, 0, inf, ""},
            {"energy_per_sample_in", "J/sample", +1, 0, inf, ""},
            {"energy_per_sample_out", "J/sample", +1, 0, inf, ""},
            {"energy_per_operation", "J/op", +1, 0, inf, "of the run's primitive operations"},
            {"energy_per_bit", "J/bit", +1, 0, inf, "of the run's memory traffic"},
            {"efficiency", "1", -1, tiny, inf, ""}};
  }
  Stage stage(const Device& d) const override { return d.stage.value_or(Stage::control); }
  bool electrical(const Device& d) const override { return !(d.stage == Stage::consumables || d.stage == Stage::embodied); }
  void validate(const Device& d) const override {
    if (!d.stage) throw std::invalid_argument("the generic device " + d.id + " names no stage");
  }
  bool present(const Device& d, const Workload&) const override {
    for (const char* k : {"power", "energy_per_run", "energy_per_result", "energy_per_sample_in", "energy_per_sample_out", "energy_per_operation", "energy_per_bit"})
      if (d.has(k)) return true;
    return false;
  }
  Output evaluate(const Reader& x, const Device&) const override {
    const Workload& w = x.workload();
    const double per_run = x.get("energy_per_run", 0) + w.samples_in * x.get("energy_per_sample_in", 0) + w.samples_out * x.get("energy_per_sample_out", 0) +
                           std::max(0.0, w.operations) * x.get("energy_per_operation", 0) + std::max(0.0, w.memory_bits) * x.get("energy_per_bit", 0);
    const double eta = x.get("efficiency", 1), p = x.get("power", 0);
    Output o;
    o.energy = (x.runs() * per_run + x.get("energy_per_result", 0) + p * x.active()) / eta;
    if (x.always_on()) o.waiting = p * x.waiting() / eta;
    o.heat = o.energy + o.waiting;
    return o;
  }
  std::string detail(const Device&) const override { return "(runs × energy per run, sample, operation and bit + energy per result + power × time) / efficiency"; }
};

}  // namespace models

// The kinds a system may use. A registry is copied and extended: a new kind is a new Model added, with no other change.
class Registry {
 public:
  void add(std::shared_ptr<const Model> m) {
    const std::string k(m->kind());
    for (const auto& c : common_inputs())
      for (const auto& i : m->inputs())
        if (i.key == c.key) throw std::invalid_argument("hardware::Registry: the kind " + k + " declares the common input " + c.key);
    models_[k] = std::move(m);
  }
  const Model* find(std::string_view kind) const {
    const auto it = models_.find(std::string(kind));
    return it == models_.end() ? nullptr : it->second.get();
  }
  const Model& get(std::string_view kind) const {
    if (const Model* m = find(kind)) return *m;
    std::string known;
    for (const auto& [k, m] : models_) known += (known.empty() ? "" : ", ") + k;
    throw std::invalid_argument("no kind of device named \"" + std::string(kind) + "\" (the kinds: " + known + ")");
  }
  std::vector<const Model*> all() const {
    std::vector<const Model*> out;
    for (const auto& [k, m] : models_) out.push_back(m.get());
    return out;
  }
  static const Registry& builtin() {
    static const Registry r = [] {
      Registry x;
      x.add(std::make_shared<models::Core>());
      x.add(std::make_shared<models::Converter>());
      x.add(std::make_shared<models::Transducer>());
      x.add(std::make_shared<models::Detector>());
      x.add(std::make_shared<models::Memory>());
      x.add(std::make_shared<models::Link>());
      x.add(std::make_shared<models::Source>());
      x.add(std::make_shared<models::Drive>());
      x.add(std::make_shared<models::Pump>());
      x.add(std::make_shared<models::Heater>());
      x.add(std::make_shared<models::Refrigerator>());
      x.add(std::make_shared<models::Controller>());
      x.add(std::make_shared<models::Consumable>());
      x.add(std::make_shared<models::Verifier>());
      x.add(std::make_shared<models::Fabrication>());
      x.add(std::make_shared<models::Supply>());
      x.add(std::make_shared<models::Standby>());
      x.add(std::make_shared<models::Generic>());
      return x;
    }();
    return r;
  }

 private:
  std::map<std::string, std::shared_ptr<const Model>> models_;
};

}  // namespace physical_computing::computer::hardware
