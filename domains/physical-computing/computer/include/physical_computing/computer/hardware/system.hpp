// A computer as a system of devices in an environment: the objects of the hardware account (theory note §1.8).
//
// The account of overheads.hpp books eleven stages from 38 parameters, one formula a stage. Hardware is more various
// than that: a photonic chip has a laser, a modulator array, photodiodes with their amplifiers, ADCs, a SerDes link to
// a host, a controller and a thermostat holding the chip above a room whose temperature moves; a superconducting
// processor sits in a dilution refrigerator behind a pulse tube, with racks of electronics per qubit; a chemical
// reactor needs pumps, an incubator and a camera. Here a computer is
//
//   S = (E, Z, D, φ, ζ, σ, ρ),
//
// an environment E of conditions (the ambient temperature, the facility's PUE, any condition a law reads), thermal
// zones Z (each at a fixed temperature, or following the ambient), devices D, each with a kind κ(d) whose model
// computes its energy from its parameters θ_d, a supply φ(d) ∈ D ∪ {wall} that feeds it, a zone ζ(d) it dissipates
// into, the stage σ(d) of the eleven it books to, and the roles ρ that tie devices together (a source supplies a core,
// a refrigerator cools a zone and rejects to another). A device's parameters are quantities: an interval with a grade
// (A measured, B derived or published, C declared) and a source, and optionally a law that carries it with a condition
// (a leakage doubling every ten kelvin, a laser's efficiency falling as its zone warms).
//
// A device kind is a Model: it declares its inputs, each with the direction in which it moves the device's energy,
// and computes, at a point of the parameter box, the energy the device draws per verified result at its terminals,
// what it draws while the system waits, what it embodies, and the heat it leaves in its zone. A new kind of device is
// a new model registered (models.hpp), with no other change; a new device of a known kind is data.
//
// The obligations of a model, on which the account's exactness rests (account.hpp):
//   M1  its energy, waiting draw, embodied energy and heat are each monotone in every input it reads, in the direction
//       it declares (a parameter through Input::direction, a condition or a zone's temperature through the direction
//       it passes when it reads it), and its heat moves with its energy or not at all;
//   M2  its branches depend on which parameters are declared, never on their values (clipping at zero is allowed);
//   M3  everything it reads, it reads through the Reader, so that the account can see every use.
#pragma once

#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <physical_computing/computer/overheads.hpp>
#include <physis/units/constants.hpp>

namespace physical_computing::computer::hardware {

namespace oh = ::physical_computing::computer::overheads;
using oh::Grade;
using oh::Interval;
using oh::Rule;
using oh::Stage;
using oh::Workload;

inline std::optional<Stage> stage_named(std::string_view s) {
  for (Stage st : oh::all_stages)
    if (oh::name(st) == s) return st;
  return std::nullopt;
}

// ---- laws: how a quantity moves with a condition ----------------------------------------------------------------

// value(x) = base · factor(x), x a condition (the ambient temperature, a zone's temperature, any declared condition).
struct Law {
  enum class Kind { exponential, linear, arrhenius };
  Kind kind = Kind::exponential;
  std::string of = "zone";  // "zone": the temperature of the device's zone; otherwise a condition's name
  double at = 300;          // the reference, where factor = 1
  double doubling = 10;     // exponential: the change of x that doubles the value (negative: halves it)
  double coefficient = 0;   // linear: relative change per unit of x; the factor is clipped at zero
  double activation = 0;    // arrhenius: activation energy in eV (≥ 0); factor = exp(−E_a/k_B (1/x − 1/at))

  double factor(double x) const {
    switch (kind) {
      case Kind::exponential: return std::isfinite(doubling) && doubling != 0 ? std::exp2((x - at) / doubling) : 1.0;
      case Kind::linear: return std::max(0.0, 1 + coefficient * (x - at));
      case Kind::arrhenius: {
        if (!(x > 0)) throw std::invalid_argument("hardware::Law: an Arrhenius law of a positive temperature");
        const double ev = physis::units::si::elementary_charge / physis::units::si::boltzmann;  // K per eV
        return std::exp(-activation * ev * (1 / x - 1 / at));
      }
    }
    return 1.0;
  }
  // +1: the factor rises with x; −1: it falls; 0: constant.
  int direction() const {
    switch (kind) {
      case Kind::exponential: return std::isfinite(doubling) && doubling != 0 ? (doubling > 0 ? 1 : -1) : 0;
      case Kind::linear: return coefficient > 0 ? 1 : coefficient < 0 ? -1 : 0;
      case Kind::arrhenius: return activation > 0 ? 1 : 0;
    }
    return 0;
  }
  std::string_view kind_name() const { return kind == Kind::exponential ? "exponential" : kind == Kind::linear ? "linear" : "arrhenius"; }
  void validate(const std::string& where) const {
    if (kind == Kind::arrhenius && !(activation >= 0)) throw std::invalid_argument(where + ": an Arrhenius law's activation energy is ≥ 0");
    if (kind == Kind::arrhenius && !(at > 0)) throw std::invalid_argument(where + ": an Arrhenius law's reference temperature is positive");
    if (!std::isfinite(at)) throw std::invalid_argument(where + ": a law's reference is finite");
  }
};

inline std::optional<Law::Kind> law_kind_named(std::string_view s) {
  if (s == "exponential") return Law::Kind::exponential;
  if (s == "linear") return Law::Kind::linear;
  if (s == "arrhenius") return Law::Kind::arrhenius;
  return std::nullopt;
}

// ---- quantities ----------------------------------------------------------------------------------------------------

struct Quantity {
  Interval value;
  Grade grade = Grade::C;
  std::string unit, source;
  std::string reason;      // why it is zero, where it is declared zero
  std::optional<Law> law;  // where the value moves with a condition: value is then its base at the law's reference
};

using Quantities = std::vector<std::pair<std::string, Quantity>>;

inline const Quantity* find(const Quantities& qs, std::string_view key) {
  for (const auto& [k, q] : qs)
    if (k == key) return &q;
  return nullptr;
}
inline void set(Quantities& qs, std::string key, Quantity q) {
  for (auto& [k, v] : qs)
    if (k == key) {
      v = std::move(q);
      return;
    }
  qs.emplace_back(std::move(key), std::move(q));
}

// ---- zones, devices, systems ---------------------------------------------------------------------------------------

// A thermal zone: the room (following the ambient), an enclosure held at a setpoint, a cold stage.
struct Zone {
  std::string id, title;
  bool follows_ambient = true;
  Quantity temperature;  // K, where it does not follow the ambient
};

struct Device {
  std::string id, kind, title, preset;
  std::string zone = "room";
  std::string fed_by;               // a supply device's id; empty: the wall
  std::optional<Stage> stage;       // overrides the kind's own
  std::string role;                 // converter, transducer, detector: "input" or "output"; drive: "run", the run's power first
  std::string carries;              // link, memory: "memory", "inputs", "outputs" or "inputs_outputs"
  std::string supplies;             // source: the core device it supplies; empty: every core
  std::string cools;                // refrigerator: the zone it cools
  std::string rejects_to;           // refrigerator: the zone it rejects its heat to; empty: the ambient
  std::optional<bool> always_on;    // draws through the waiting time as well (a cryocooler, an incubator)
  Quantities parameters;
  std::string reason;               // where the device is declared to cost nothing, why
  const Quantity* find(std::string_view k) const { return hardware::find(parameters, k); }
  bool has(std::string_view k) const { return find(k) != nullptr; }
  void set(std::string k, Quantity q) { hardware::set(parameters, std::move(k), std::move(q)); }
};

struct System {
  std::string id, title, about, substrate;
  Quantities environment;  // ambient_temperature (K, 300 where not declared), pue (≥ 1), temperature (the floors'), any condition a law reads
  Quantities operation;    // utilisation, target_error, confidence, success_probability
  std::vector<Zone> zones; // "room", following the ambient, is there where not declared
  std::vector<Device> devices;
  const Device* device(std::string_view id) const {
    for (const auto& d : devices)
      if (d.id == id) return &d;
    return nullptr;
  }
};

// ---- what a model sees, and what it answers ------------------------------------------------------------------------

// The device's inputs at the point being evaluated. A parameter's value comes with its law applied; a condition and
// the zone's temperature are read with the direction in which they move the device's energy (M1, M3).
class Reader {
 public:
  virtual ~Reader() = default;
  virtual bool has(std::string_view key) const = 0;
  virtual double get(std::string_view key, double fallback) const = 0;
  virtual double condition(std::string_view name, int direction, double fallback) const = 0;
  virtual double zone_temperature(int direction) const = 0;
  virtual double zone_temperature_of(std::string_view zone, int direction) const = 0;
  virtual const Workload& workload() const = 0;
  virtual double runs() const = 0;          // repetitions per verified result
  virtual double active() const = 0;        // s the substrate runs per verified result: runs × duration
  virtual double waiting() const = 0;       // s it waits per verified result: active × (1 − u) / u
  virtual double utilisation(int direction) const = 0;
  virtual bool always_on() const = 0;
  virtual double zone_heat() const = 0;     // J per result arriving in the zone a refrigerator cools
  virtual double supplied_core() const = 0; // J per result the cores a source supplies draw at their terminals
};

struct Output {
  double energy = 0;    // J per verified result at the device's terminals, booked at its stage (before supply losses and PUE)
  double waiting = 0;   // J per result drawn while the system waits, booked at idle (before supply losses and PUE)
  double embodied = 0;  // J per result of making the device, booked at embodied (no supply, no PUE)
  double heat = 0;      // J per result left in the device's zone
  std::string fault;    // a device that cannot do what is asked of it (a refrigerator beyond its capacity)
};

struct Input {
  std::string key, unit;
  int direction = +1;   // of the device's energy
  double lo = 0, hi = std::numeric_limits<double>::infinity();  // admissible
  std::string about;
};

enum class Order { core, ordinary, source, refrigerator, supply };

class Model {
 public:
  virtual ~Model() = default;
  virtual std::string_view kind() const = 0;
  virtual std::string_view about() const = 0;
  virtual std::vector<Input> inputs() const = 0;  // the kind's own; the common ones (count, standby_power, embodied, lifetime) are added
  virtual Stage stage(const Device&) const = 0;
  virtual bool electrical(const Device&) const { return true; }
  virtual Order order() const { return Order::ordinary; }
  virtual bool default_always_on(const Device&) const { return false; }
  // Whether the device books anything: some parameter that gives it energy is declared, or the run supplies it.
  virtual bool present(const Device& d, const Workload& w) const = 0;
  virtual Output evaluate(const Reader& x, const Device& d) const = 0;
  // The device's own physical floor at the point, where one is known (for display; the stages' floors are the account's).
  virtual std::optional<double> floor(const Reader&, const Device&) const { return std::nullopt; }
  virtual std::string floor_law(const Device&) const { return ""; }
  virtual std::string detail(const Device& d) const = 0;
  // A device that needs a role or a field checks it here; the message names the device.
  virtual void validate(const Device&) const {}
};

// The inputs every device may declare, whatever its kind.
inline std::vector<Input> common_inputs() {
  constexpr double inf = std::numeric_limits<double>::infinity();
  return {{"count", "1", +1, 0, inf, "identical units"},
          {"standby_power", "W", +1, 0, inf, "drawn while the system waits between results"},
          {"embodied", "J", +1, 0, inf, "the energy of making one unit"},
          {"lifetime", "s", -1, std::numeric_limits<double>::min(), inf, "over which the embodied energy is spread"}};
}

}  // namespace physical_computing::computer::hardware
