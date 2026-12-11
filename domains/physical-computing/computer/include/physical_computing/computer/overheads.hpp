// The energy of a verified result with every overhead, beside its physical floors, as intervals (theory note §1.7).
//
// A substrate's primitive (a waveguide's interference, a junction's switch, a reaction's step) is rarely what its
// results cost. The account here books one verified result of a workload W on a substrate S in eleven stages:
//
//   encoding      digital-to-analogue conversion of the inputs and the transducer that puts them into the medium;
//   core          the primitive itself, derived from the simulator's run or declared per operation;
//   readout       the detector and the analogue-to-digital conversion of the outputs;
//   memory_io     the bits moved to and from memory and across links;
//   drive         what holds the medium in its working state (pumps, heaters, bias, fields), at its source's
//                 efficiency, and the losses of the source that supplies the core's own energy (a laser's wall-plug
//                 inefficiency: the core keeps the light that interferes, the drive the rest of the laser's draw);
//   control       calibration and the classical controller that runs beside the medium;
//   cooling       the refrigerator's work to lift the heat left at a cold stage to the room (Carnot, at a declared
//                 fraction of Carnot's coefficient);
//   consumables   the energy embodied in what a run uses up (reagents, cells, feedstock), spread over its reuse;
//   idle          the standby power drawn while the substrate waits between results (a utilisation below one);
//   verification  the digital check that makes a result a verified one;
//   embodied      fabrication and materials spread over the results of a lifetime;
//
// with the facility's PUE multiplying the electrical stages (all but consumables and embodied), and the per-run
// stages (encoding, core, readout, memory_io, drive, the controller's running power, consumables) multiplied by the
// repetitions a noisy substrate needs to reach the declared accuracy: n = ⌈(σ/τ)²⌉ independent runs averaged for a
// run's error σ and a target τ, or n = ⌈ln δ / ln(1 − p)⌉ runs for a run that succeeds with probability p and a
// confidence 1 − δ (at least one).
//
// It extends the seven-term wall-plug account of the monograph's chapter 5 (wallplug.hpp; Huang 2026) in four ways:
// each term is computed from physical parameters (rates, efficiencies, temperatures) rather than entered as joules;
// each parameter is an interval with a grade (A measured, B derived from a model, C declared) and a source; idle
// time, repetitions, verification and embodied energy are booked; and each stage stands beside its floor:
//
//   encoding      k_B T ln 2 per bit carried through a channel limited by thermal noise (Shannon 1949: E_b/N_0 ≥ ln 2);
//   core          the larger of Landauer's k_B T ln 2 per bit erased (Landauer 1961) and the thermodynamic
//                 uncertainty relation's 2 k_B T / ε² for a result read from a current to a relative precision ε
//                 (Barato and Seifert 2015; physis statistical_mechanics);
//   readout       electrical: 8 k_B T · SNR per conversion, the charge of a sampling capacitor whose k_B T / C noise
//                 allows the SNR of b effective bits, SNR = 1.5 · 4^b (Murmann 2008; physis optics' snr_for_bits);
//                 optical: the shot-noise floor, SNR(b) photons of h ν each at quantum efficiency one (physis optics);
//   memory_io     k_B T ln 2 per bit communicated (the same Shannon floor);
//   drive         the power delivered into the medium at efficiency one: a reference for the source's losses, not a
//                 law, and left out of the total of the floors;
//   cooling       Carnot's work, at fraction one;
//   consumables   the Gibbs energy the run's reaction consumes, where the profile declares it;
//   idle          zero (a waiting substrate can in principle be switched off);
//   control, verification, embodied: no floor is known, and the report says so rather than writing zero.
//
// A stage with no declared parameter is missing, never zero; a stage declared zero carries its reason. A declared
// energy below its floor is a fault (a coefficient is wrong), reported with the stage.
//
// Exactness. Every stage is a sum of products of the parameters, each parameter entering every stage in one
// direction (energies, powers, durations, bits and errors increase a stage; efficiencies, utilisation, reuse,
// lifetime, the cold temperature, Carnot's fraction, the target precision and the success probability decrease it).
// The total is therefore monotone in each parameter with one direction throughout, and its range over the box of
// intervals is attained at two corners: the account's interval of the total is exact, not an enclosure (theory note
// §1.7, Proposition 1; tests/check_overheads.cpp holds it to every corner and to random interior points). Shares and
// ratios of two stages that share a parameter are enclosures; they are exact when no parameter is shared.
//
// Midpoints are geometric (√(lo·hi)) for intervals with lo > 0, since declared figures span orders of magnitude, and
// arithmetic otherwise; sensitivities are read on the logarithm of the total, as a tornado: each parameter moved from
// its low to its high end with the others at their midpoints.
//
// Limits: stages are additive and the parameters independent; how a faster core needs more cooling, or a longer run
// more calibration, is the caller's to declare through the parameters. The account is per result, not per operation.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <physical_computing/computer/cost.hpp>
#include <physical_computing/computer/wallplug.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>
#include <physis/units/constants.hpp>

namespace physical_computing::computer::overheads {

// ---- intervals of non-negative quantities --------------------------------------------------------------------------

struct Interval {
  double lo = 0, hi = 0;
  Interval() = default;
  Interval(double v) : lo(v), hi(v) {}  // NOLINT: a point is an interval
  Interval(double l, double h) : lo(l), hi(h) {
    if (!(l <= h) || std::isnan(l) || std::isnan(h)) throw std::invalid_argument("physical_computing::computer::overheads::Interval: lo ≤ hi");
  }
  bool point() const { return lo == hi; }
  double width() const { return hi - lo; }
  // The geometric midpoint where both ends are positive, the arithmetic one otherwise.
  double mid() const { return lo > 0 && std::isfinite(hi) ? std::sqrt(lo * hi) : 0.5 * (lo + hi); }
  bool contains(double x, double rel = 1e-12) const { return x >= lo * (1 - rel) - 1e-300 && x <= hi * (1 + rel) + 1e-300; }
};

inline Interval operator+(Interval a, Interval b) { return {a.lo + b.lo, a.hi + b.hi}; }
inline Interval operator*(Interval a, Interval b) {  // both non-negative
  return {a.lo * b.lo, a.hi * b.hi};
}
inline Interval operator/(Interval a, Interval b) {  // a ≥ 0, b > 0
  if (!(b.lo > 0)) throw std::invalid_argument("physical_computing::computer::overheads: division by an interval that reaches zero");
  return {a.lo / b.hi, a.hi / b.lo};
}
inline Interval& operator+=(Interval& a, Interval b) { return a = a + b; }
inline Interval scale(Interval a, double k) { return {a.lo * k, a.hi * k}; }
inline Interval exp2(Interval bits) { return {std::exp2(bits.lo), std::exp2(bits.hi)}; }

// ---- parameters ------------------------------------------------------------------------------------------------------

enum class Grade { A, B, C };  // measured, derived from a model, declared
inline std::string_view name(Grade g) { return g == Grade::A ? "A" : g == Grade::B ? "B" : "C"; }
inline Basis basis(Grade g) { return g == Grade::A ? Basis::measured : g == Grade::B ? Basis::derived : Basis::declared; }

struct Parameter {
  Interval value;
  std::string unit;
  Grade grade = Grade::C;
  std::string source;
  std::string reason;  // why it is zero, where it is declared zero
};

// The parameters an account reads, each optional: an absent one leaves its stage missing (or takes the stated default
// where a default is physics, not a guess: one repetition, a utilisation of one, no reuse).
enum class Key {
  // encoding
  dac_bits, dac_fom, input_energy, input_efficiency,
  // core
  core_energy_per_operation, core_power,
  // readout
  adc_bits, adc_fom, detector_energy, photon_energy, detector_efficiency,
  // memory and I/O
  memory_bits, memory_energy_per_bit,
  // drive
  drive_power, drive_efficiency, core_efficiency,
  // control
  control_power, calibration_energy, results_per_calibration,
  // cooling
  cold_temperature, hot_temperature, carnot_fraction, heat_at_cold_fraction, heat_leak,
  // consumables
  consumable_energy, reuse_runs, consumable_gibbs,
  // idle
  idle_power, utilisation,
  // verification
  verification_energy,
  // embodied
  fabrication_energy, materials_energy, lifetime,
  // facility
  pue,
  // accuracy
  target_error, confidence, success_probability,
  // the substrate
  temperature,
};

inline constexpr std::array<Key, 38> all_keys{
    Key::dac_bits, Key::dac_fom, Key::input_energy, Key::input_efficiency, Key::core_energy_per_operation, Key::core_power,
    Key::adc_bits, Key::adc_fom, Key::detector_energy, Key::photon_energy, Key::detector_efficiency, Key::memory_bits,
    Key::memory_energy_per_bit, Key::drive_power, Key::drive_efficiency, Key::core_efficiency, Key::control_power, Key::calibration_energy,
    Key::results_per_calibration, Key::cold_temperature, Key::hot_temperature, Key::carnot_fraction, Key::heat_at_cold_fraction,
    Key::heat_leak, Key::consumable_energy, Key::reuse_runs, Key::consumable_gibbs, Key::idle_power, Key::utilisation,
    Key::verification_energy, Key::fabrication_energy, Key::materials_energy, Key::lifetime, Key::pue, Key::target_error,
    Key::confidence, Key::success_probability, Key::temperature};

inline std::string_view name(Key k) {
  switch (k) {
    case Key::dac_bits: return "dac_bits";
    case Key::dac_fom: return "dac_fom";
    case Key::input_energy: return "input_energy";
    case Key::input_efficiency: return "input_efficiency";
    case Key::core_energy_per_operation: return "core_energy_per_operation";
    case Key::core_power: return "core_power";
    case Key::adc_bits: return "adc_bits";
    case Key::adc_fom: return "adc_fom";
    case Key::detector_energy: return "detector_energy";
    case Key::photon_energy: return "photon_energy";
    case Key::detector_efficiency: return "detector_efficiency";
    case Key::memory_bits: return "memory_bits";
    case Key::memory_energy_per_bit: return "memory_energy_per_bit";
    case Key::drive_power: return "drive_power";
    case Key::drive_efficiency: return "drive_efficiency";
    case Key::core_efficiency: return "core_efficiency";
    case Key::control_power: return "control_power";
    case Key::calibration_energy: return "calibration_energy";
    case Key::results_per_calibration: return "results_per_calibration";
    case Key::cold_temperature: return "cold_temperature";
    case Key::hot_temperature: return "hot_temperature";
    case Key::carnot_fraction: return "carnot_fraction";
    case Key::heat_at_cold_fraction: return "heat_at_cold_fraction";
    case Key::heat_leak: return "heat_leak";
    case Key::consumable_energy: return "consumable_energy";
    case Key::reuse_runs: return "reuse_runs";
    case Key::consumable_gibbs: return "consumable_gibbs";
    case Key::idle_power: return "idle_power";
    case Key::utilisation: return "utilisation";
    case Key::verification_energy: return "verification_energy";
    case Key::fabrication_energy: return "fabrication_energy";
    case Key::materials_energy: return "materials_energy";
    case Key::lifetime: return "lifetime";
    case Key::pue: return "pue";
    case Key::target_error: return "target_error";
    case Key::confidence: return "confidence";
    case Key::success_probability: return "success_probability";
    case Key::temperature: return "temperature";
  }
  return "unknown";
}

inline std::optional<Key> key_named(std::string_view s) {
  for (Key k : all_keys)
    if (name(k) == s) return k;
  return std::nullopt;
}

// Whether a larger value of the parameter makes the total larger (+1) or smaller (−1). Proposition 1 rests on this
// direction being the same in every stage that reads the parameter.
inline int direction(Key k) {
  switch (k) {
    case Key::input_efficiency: case Key::detector_efficiency: case Key::drive_efficiency: case Key::core_efficiency: case Key::results_per_calibration:
    case Key::cold_temperature: case Key::carnot_fraction: case Key::reuse_runs: case Key::utilisation: case Key::lifetime:
    case Key::target_error: case Key::success_probability:
      return -1;
    default:
      return +1;
  }
}

// The unit each parameter is read in (SI throughout).
inline std::string_view unit_of(Key k) {
  switch (k) {
    case Key::dac_bits: case Key::adc_bits: return "bit";
    case Key::dac_fom: case Key::adc_fom: return "J/step";
    case Key::input_energy: case Key::detector_energy: return "J/sample";
    case Key::core_energy_per_operation: return "J/op";
    case Key::photon_energy: return "J";
    case Key::memory_bits: return "bit/result";
    case Key::memory_energy_per_bit: return "J/bit";
    case Key::core_power: case Key::drive_power: case Key::control_power: case Key::heat_leak: case Key::idle_power: return "W";
    case Key::calibration_energy: case Key::consumable_energy: case Key::consumable_gibbs: case Key::verification_energy:
    case Key::fabrication_energy: case Key::materials_energy: return "J";
    case Key::results_per_calibration: case Key::reuse_runs: return "1";
    case Key::cold_temperature: case Key::hot_temperature: case Key::temperature: return "K";
    case Key::lifetime: return "s";
    case Key::input_efficiency: case Key::detector_efficiency: case Key::drive_efficiency: case Key::core_efficiency: case Key::carnot_fraction:
    case Key::heat_at_cold_fraction: case Key::utilisation: case Key::pue: case Key::target_error: case Key::confidence:
    case Key::success_probability: return "1";
  }
  return "";
}

// The admissible range of each parameter; a value outside it is refused with its name.
inline std::pair<double, double> admissible(Key k) {
  constexpr double inf = std::numeric_limits<double>::infinity();
  switch (k) {
    case Key::input_efficiency: case Key::detector_efficiency: case Key::drive_efficiency: case Key::core_efficiency:
    case Key::carnot_fraction: case Key::utilisation: case Key::success_probability:
      return {std::numeric_limits<double>::min(), 1.0};
    case Key::heat_at_cold_fraction: return {0.0, 1.0};
    case Key::confidence: return {0.0, 1.0 - 1e-15};
    case Key::pue: case Key::reuse_runs: case Key::results_per_calibration: return {1.0, inf};
    case Key::cold_temperature: case Key::hot_temperature: case Key::temperature: case Key::target_error: case Key::lifetime:
      return {std::numeric_limits<double>::min(), inf};
    default: return {0.0, inf};
  }
}

// ---- the workload: what the simulator's run says a result needs ----------------------------------------------------

// Quantities derived from a run (grade B by construction, the run being a model). A negative value is unknown.
struct Workload {
  double duration = -1;        // s of the substrate's time per run
  double core_energy = -1;     // J the primitive dissipates per run, where the model computes it
  double operations = -1;      // primitive operations per run (for a core declared per operation)
  double samples_in = 0;       // input conversions per run
  double samples_out = 0;      // output conversions per run
  double bits_in = 0;          // information encoded per run (for the encoding floor)
  double bits_out = 0;         // information read per run
  double erased_bits = 0;      // logically irreversible erasures per run (Landauer's floor)
  double run_error = -1;       // a run's error σ against the model's answer (the square's), for averaging
  double precision = -1;       // the relative precision ε a current is read to (the TUR's floor); −1: not a current
  double success = -1;         // a run's probability of success, for stochastic solvers
  double delivered_power = -1; // W the drive delivers into the medium in the model (overrides drive_power where known)
  double memory_bits = -1;     // bits moved to and from memory per run, where the run says (overrides memory_bits)
  double digital_operations = -1;  // operations a matched digital baseline needs for the same result
  double digital_memory_bits = -1; // bits that baseline moves to and from memory
  std::string source;          // the run: model and seed
};

// ---- the profile: what a technology is declared to cost ------------------------------------------------------------

class Profile {
 public:
  std::string id, title;
  void set(Key k, Parameter p) {
    const auto [lo, hi] = admissible(k);
    if (!(p.value.lo >= lo) || !(p.value.hi <= hi))
      throw std::invalid_argument("physical_computing::computer::overheads::Profile: " + std::string(name(k)) + " outside its admissible range");
    for (auto& e : entries_)
      if (e.first == k) {
        e.second = std::move(p);
        return;
      }
    entries_.emplace_back(k, std::move(p));
  }
  bool has(Key k) const { return find(k) != nullptr; }
  const Parameter* find(Key k) const {
    for (const auto& e : entries_)
      if (e.first == k) return &e.second;
    return nullptr;
  }
  Interval value(Key k, Interval fallback) const {
    const auto* p = find(k);
    return p ? p->value : fallback;
  }
  const std::vector<std::pair<Key, Parameter>>& entries() const { return entries_; }

 private:
  std::vector<std::pair<Key, Parameter>> entries_;
};

// ---- stages ----------------------------------------------------------------------------------------------------------

enum class Stage { encoding, core, readout, memory_io, drive, control, cooling, consumables, idle, verification, embodied };
inline constexpr std::array<Stage, 11> all_stages{Stage::encoding, Stage::core,        Stage::readout, Stage::memory_io,
                                                  Stage::drive,    Stage::control,     Stage::cooling, Stage::consumables,
                                                  Stage::idle,     Stage::verification, Stage::embodied};

inline std::string_view name(Stage s) {
  switch (s) {
    case Stage::encoding: return "encoding";
    case Stage::core: return "core";
    case Stage::readout: return "readout";
    case Stage::memory_io: return "memory_io";
    case Stage::drive: return "drive";
    case Stage::control: return "control";
    case Stage::cooling: return "cooling";
    case Stage::consumables: return "consumables";
    case Stage::idle: return "idle";
    case Stage::verification: return "verification";
    case Stage::embodied: return "embodied";
  }
  return "unknown";
}

// The wall-plug boundary (wallplug.hpp) each stage is booked at.
inline Boundary boundary(Stage s) {
  switch (s) {
    case Stage::encoding: case Stage::readout: return Boundary::conversion;
    case Stage::core: return Boundary::core;
    case Stage::memory_io: return Boundary::memory_io;
    case Stage::drive: return Boundary::drive;
    case Stage::control: case Stage::verification: case Stage::idle: return Boundary::control;
    case Stage::cooling: return Boundary::cooling;
    case Stage::consumables: case Stage::embodied: return Boundary::consumables;
  }
  return Boundary::core;
}

// Whether the facility's PUE multiplies the stage (electrical draw), and whether repetitions multiply it (per run).
inline bool electrical(Stage s) { return s != Stage::consumables && s != Stage::embodied; }

// The floors.
inline double shannon_floor(double temperature, double bits) { return bits * physis::statistical_mechanics::landauer_bound(temperature); }
inline double snr_for_bits(double bits) { return 1.5 * std::exp2(2 * bits); }
inline double adc_floor(double temperature, double bits) { return 8 * physis::units::si::boltzmann * temperature * snr_for_bits(bits); }
inline double shot_noise_floor(double photon_energy, double bits) { return snr_for_bits(bits) * photon_energy; }
inline double carnot_work(double heat, double t_cold, double t_hot) { return heat * (t_hot - t_cold) / t_cold; }

// The repetitions a result needs.
enum class Rule { none, averaging, success };
inline std::string_view name(Rule r) { return r == Rule::none ? "none" : r == Rule::averaging ? "averaging" : "success"; }
inline double repetitions_averaging(double run_error, double target) {
  if (!(target > 0)) throw std::invalid_argument("physical_computing::computer::overheads: a positive target error");
  const double n = std::ceil((run_error / target) * (run_error / target) * (1 - 1e-12));
  return std::max(1.0, n);
}
inline double repetitions_success(double p, double confidence) {
  if (!(p > 0) || p > 1) throw std::invalid_argument("physical_computing::computer::overheads: a success probability in (0, 1]");
  if (p == 1 || confidence <= 0) return 1;
  return std::max(1.0, std::ceil(std::log(1 - confidence) / std::log(1 - p) * (1 - 1e-12)));
}

struct StageReport {
  Stage stage = Stage::core;
  bool present = false;        // some parameter of the stage was declared (or derived from the run)
  Interval energy;             // J per verified result, with PUE and repetitions
  std::optional<Interval> floor;  // J per verified result; absent where no floor is known
  std::string floor_law;       // which law the floor is, or why there is none
  bool physical = true;        // the floor is a law of physics (false: the drive's delivered energy, a reference)
  std::string detail;          // how the energy was formed, in words
  std::vector<Key> reads;      // the parameters it read
  bool below_floor = false;    // a fault: the declared energy's high end is below the floor's low end
  std::string reason;          // where it is declared zero, why
};

struct Sensitivity {
  Key key;
  double low = 0, high = 0;    // the total at the parameter's low and high ends, the others at their midpoints
  double log_swing = 0;        // |ln(high) − ln(low)|
};

struct Account {
  std::vector<StageReport> stages;
  Interval total, core, overheads;  // J per verified result
  Interval floor;                   // the sum of the known physical floors (the drive's delivered energy is not one)
  Interval repetitions;
  Rule rule = Rule::none;
  Interval pue{1.0};
  Interval core_share;              // an enclosure: core / total
  Interval overhead_factor;         // an enclosure: total / core
  Stage dominant = Stage::core;     // at the midpoints; meaningful only when has_dominant
  bool has_dominant = false;        // false when every stage is nought at the midpoints
  bool robustly_dominant = false;   // its low end above every other stage's high end
  double declared_share = 0;        // the share of the midpoint total resting on grade-C parameters
  std::vector<Stage> missing;
  std::vector<Stage> faults;        // stages whose declared energy lies below their floor
  std::vector<Sensitivity> tornado; // ranked by swing
  const StageReport& at(Stage s) const {
    for (const auto& r : stages)
      if (r.stage == s) return r;
    throw std::out_of_range("physical_computing::computer::overheads::Account: no such stage");
  }
};

// ---- the account -----------------------------------------------------------------------------------------------------

namespace detail {

// The stages at one point of the parameter box: `pick` chooses, for each parameter, the end (lo, hi or mid) to use.
struct Point {
  const Profile& p;
  const Workload& w;
  int mode;  // 0: low corner of the total, 1: high corner, 2: midpoints, 3: given override
  std::optional<Key> moved;
  bool moved_high = false;
  double get(Key k, double fallback) const {
    const auto* q = p.find(k);
    if (!q) return fallback;
    const Interval v = q->value;
    if (moved && *moved == k) return moved_high ? v.hi : v.lo;
    if (mode == 2 || mode == 3) return v.mid();
    // the end that makes the total smallest (mode 0) or largest (mode 1)
    const bool high = (mode == 1) == (direction(k) > 0);
    return high ? v.hi : v.lo;
  }
};

struct StageValues {
  std::array<double, 11> e{};
  double repetitions = 1;
};

inline StageValues evaluate(const Point& x, Rule rule) {
  const Profile& p = x.p;
  const Workload& w = x.w;
  StageValues out;
  // repetitions
  double n = 1;
  if (rule == Rule::averaging) n = repetitions_averaging(w.run_error, x.get(Key::target_error, 1.0));
  if (rule == Rule::success) {
    const double prob = w.success >= 0 ? w.success : x.get(Key::success_probability, 1.0);
    n = repetitions_success(prob, x.get(Key::confidence, 0.95));
  }
  out.repetitions = n;
  const double pue = x.get(Key::pue, 1.0);
  const double t = std::max(0.0, w.duration);
  auto& e = out.e;
  // encoding
  {
    double v = 0;
    if (p.has(Key::dac_fom)) v += w.samples_in * x.get(Key::dac_fom, 0) * std::exp2(x.get(Key::dac_bits, 8));
    if (p.has(Key::input_energy)) v += w.samples_in * x.get(Key::input_energy, 0) / x.get(Key::input_efficiency, 1.0);
    e[0] = pue * n * v;
  }
  // core
  {
    double v = 0;
    if (w.core_energy >= 0) v = w.core_energy;
    else if (p.has(Key::core_energy_per_operation) && w.operations >= 0) v = w.operations * x.get(Key::core_energy_per_operation, 0);
    else if (p.has(Key::core_power)) v = x.get(Key::core_power, 0) * t;
    e[1] = pue * n * v;
  }
  // readout
  {
    double v = 0;
    if (p.has(Key::adc_fom)) v += w.samples_out * x.get(Key::adc_fom, 0) * std::exp2(x.get(Key::adc_bits, 8));
    if (p.has(Key::detector_energy)) v += w.samples_out * x.get(Key::detector_energy, 0) / x.get(Key::detector_efficiency, 1.0);
    e[2] = pue * n * v;
  }
  // memory and I/O
  e[3] = pue * n * (w.memory_bits >= 0 ? w.memory_bits : x.get(Key::memory_bits, 0)) * x.get(Key::memory_energy_per_bit, 0);
  // drive: what holds the medium in its working state, at its source's efficiency, and the losses of the source that
  // supplies the core's own energy (a laser's wall-plug inefficiency), so that the core keeps only the primitive's energy
  const double delivered = w.delivered_power >= 0 ? w.delivered_power : x.get(Key::drive_power, 0);
  {
    double v = (p.has(Key::drive_power) || w.delivered_power >= 0) ? delivered * t / x.get(Key::drive_efficiency, 1.0) : 0.0;
    if (p.has(Key::core_efficiency)) v += (e[1] / (pue * n)) * (1 / x.get(Key::core_efficiency, 1.0) - 1);
    e[4] = pue * n * v;
  }
  // control: the controller runs with each run; calibration is spread over the results between calibrations
  e[5] = pue * (n * x.get(Key::control_power, 0) * t + x.get(Key::calibration_energy, 0) / x.get(Key::results_per_calibration, 1.0));
  // cooling: the heat left at the cold stage per result (a fraction of what the core dissipates and of what the drive
  // delivers into the medium, the source's own losses staying in the room, and the static leak over the active time)
  // lifted to the room
  if (p.has(Key::cold_temperature)) {
    const double tc = x.get(Key::cold_temperature, 300), th = x.get(Key::hot_temperature, 300);
    const double into_medium = (p.has(Key::drive_power) || w.delivered_power >= 0) ? n * delivered * t : 0.0;
    const double heat = x.get(Key::heat_at_cold_fraction, 1.0) * (e[1] / pue + into_medium) + x.get(Key::heat_leak, 0) * n * t;
    e[6] = th > tc ? pue * carnot_work(heat, tc, th) / x.get(Key::carnot_fraction, 1.0) : 0.0;
  }
  // consumables
  e[7] = n * x.get(Key::consumable_energy, 0) / x.get(Key::reuse_runs, 1.0);
  // idle: standby power over the waiting time, (1 − u)/u of the active time
  {
    const double u = x.get(Key::utilisation, 1.0);
    e[8] = pue * x.get(Key::idle_power, 0) * n * t * (1 - u) / u;
  }
  // verification
  e[9] = pue * x.get(Key::verification_energy, 0);
  // embodied: spread over the results of a lifetime, the substrate active a fraction u of it, n runs of t each per result
  {
    const double fixed = x.get(Key::fabrication_energy, 0) + x.get(Key::materials_energy, 0);
    if (fixed > 0) {
      const double life = x.get(Key::lifetime, std::numeric_limits<double>::infinity());
      const double u = x.get(Key::utilisation, 1.0);
      const double results = (n * t > 0) ? life * u / (n * t) : std::numeric_limits<double>::infinity();
      e[10] = std::isfinite(results) && results > 0 ? fixed / std::max(1.0, results) : 0.0;
    }
  }
  return out;
}

inline double total(const StageValues& v) {
  double s = 0;
  for (double x : v.e) s += x;
  return s;
}

}  // namespace detail

// The account of one verified result of `w` under `p`, by `rule` for the repetitions.
inline Account account(const Profile& p, const Workload& w, Rule rule = Rule::none) {
  if (rule == Rule::averaging && !(w.run_error >= 0)) throw std::invalid_argument("physical_computing::computer::overheads::account: averaging needs the run's error");
  if (rule == Rule::averaging && !p.has(Key::target_error)) throw std::invalid_argument("physical_computing::computer::overheads::account: averaging needs a target error");
  if (rule == Rule::success && !(w.success >= 0) && !p.has(Key::success_probability))
    throw std::invalid_argument("physical_computing::computer::overheads::account: repetitions to success need a run's probability of success");
  const detail::Point lo{p, w, 0, {}, false}, hi{p, w, 1, {}, false}, mid{p, w, 2, {}, false};
  const auto vlo = detail::evaluate(lo, rule), vhi = detail::evaluate(hi, rule), vmid = detail::evaluate(mid, rule);

  Account a;
  a.rule = rule;
  a.repetitions = {vlo.repetitions, vhi.repetitions};
  a.pue = p.value(Key::pue, 1.0);
  const double temp_lo = p.value(Key::temperature, 300.0).lo, temp_hi = p.value(Key::temperature, 300.0).hi;
  auto present = [&](std::initializer_list<Key> keys) {
    for (Key k : keys)
      if (p.has(k)) return true;
    return false;
  };
  // Each stage's report, its energy from the two corners (exact by Proposition 1 stage by stage: a stage is monotone in
  // each parameter in the same direction as the total).
  for (std::size_t i = 0; i < all_stages.size(); i++) {
    StageReport r;
    r.stage = all_stages[i];
    r.energy = {vlo.e[i], vhi.e[i]};
    switch (r.stage) {
      case Stage::encoding:
        r.present = present({Key::dac_fom, Key::input_energy});
        r.reads = {Key::dac_bits, Key::dac_fom, Key::input_energy, Key::input_efficiency};
        r.detail = "samples in × (DAC figure of merit × 2^bits + input energy / transducer efficiency)";
        r.floor = Interval{shannon_floor(temp_lo, w.bits_in), shannon_floor(temp_hi, w.bits_in)} * a.repetitions;
        r.floor_law = "k_B T ln 2 per bit carried through thermal noise (Shannon)";
        break;
      case Stage::core: {
        r.present = w.core_energy >= 0 || present({Key::core_energy_per_operation, Key::core_power});
        r.reads = {Key::core_energy_per_operation, Key::core_power};
        r.detail = w.core_energy >= 0 ? "dissipated in the run, derived from the model"
                   : p.has(Key::core_energy_per_operation) && w.operations >= 0 ? "operations × energy per operation"
                                                                               : "core power × duration";
        const double l_lo = shannon_floor(temp_lo, w.erased_bits), l_hi = shannon_floor(temp_hi, w.erased_bits);
        double t_lo = 0, t_hi = 0;
        if (w.precision > 0) {
          t_lo = physis::statistical_mechanics::precision_cost_bound(temp_lo, w.precision);
          t_hi = physis::statistical_mechanics::precision_cost_bound(temp_hi, w.precision);
        }
        r.floor = Interval{std::max(l_lo, t_lo), std::max(l_hi, t_hi)} * a.repetitions;
        r.floor_law = w.precision > 0 ? "the larger of Landauer's k_B T ln 2 per bit erased and the TUR's 2 k_B T / ε²"
                                      : "Landauer's k_B T ln 2 per bit erased";
        break;
      }
      case Stage::readout: {
        r.present = present({Key::adc_fom, Key::detector_energy});
        r.reads = {Key::adc_bits, Key::adc_fom, Key::detector_energy, Key::photon_energy, Key::detector_efficiency};
        r.detail = "samples out × (ADC figure of merit × 2^bits + detector energy / efficiency)";
        std::optional<Interval> known;
        if (p.has(Key::adc_bits)) known = p.value(Key::adc_bits, 8.0);
        else if (w.samples_out > 0 && w.bits_out > 0) known = Interval{w.bits_out / w.samples_out};
        if (!known || !(w.samples_out > 0)) {
          r.floor_law = w.samples_out > 0 ? "the bits each reading resolves are not declared" : "nothing is read";
          if (!(w.samples_out > 0)) r.floor = Interval{0.0};
        } else if (const Interval bits = *known; p.has(Key::photon_energy)) {
          const Interval hv = p.value(Key::photon_energy, 0.0);
          r.floor = Interval{w.samples_out * shot_noise_floor(hv.lo, bits.lo), w.samples_out * shot_noise_floor(hv.hi, bits.hi)} * a.repetitions;
          r.floor_law = "the shot-noise floor: SNR(b) = 1.5 · 4^b photons of h ν per reading";
        } else {
          r.floor = Interval{w.samples_out * adc_floor(temp_lo, bits.lo), w.samples_out * adc_floor(temp_hi, bits.hi)} * a.repetitions;
          r.floor_law = "8 k_B T · SNR per conversion, SNR(b) = 1.5 · 4^b (a sampling capacitor's k_B T / C)";
        }
        break;
      }
      case Stage::memory_io: {
        r.present = present({Key::memory_energy_per_bit});
        r.reads = {Key::memory_bits, Key::memory_energy_per_bit};
        r.detail = "bits moved per result × energy per bit";
        const Interval bits = w.memory_bits >= 0 ? Interval{w.memory_bits} : p.value(Key::memory_bits, 0.0);
        r.floor = Interval{shannon_floor(temp_lo, bits.lo), shannon_floor(temp_hi, bits.hi)} * a.repetitions;
        r.floor_law = "k_B T ln 2 per bit communicated (Shannon)";
        break;
      }
      case Stage::drive: {
        r.present = w.delivered_power >= 0 || present({Key::drive_power, Key::core_efficiency});
        r.reads = {Key::drive_power, Key::drive_efficiency, Key::core_efficiency};
        r.detail = std::string(w.delivered_power >= 0 ? "power the model delivers into the medium × duration / the source's efficiency"
                                                      : "declared drive power × duration / the source's efficiency") +
                   (p.has(Key::core_efficiency) ? ", and the core's energy × (1/η_core − 1), the losses of the source that supplies it" : "");
        const Interval delivered = w.delivered_power >= 0 ? Interval{w.delivered_power} : p.value(Key::drive_power, 0.0);
        const double t = std::max(0.0, w.duration);
        r.floor = scale(delivered, t) * a.repetitions;
        r.floor_law = "the power delivered into the medium at efficiency one: a reference for the source's losses, not a law of physics";
        r.physical = false;
        break;
      }
      case Stage::control:
        r.present = present({Key::control_power, Key::calibration_energy});
        r.reads = {Key::control_power, Key::calibration_energy, Key::results_per_calibration};
        r.detail = "controller power × duration + calibration / results between calibrations";
        r.floor_law = "no floor known";
        break;
      case Stage::cooling: {
        r.present = present({Key::cold_temperature});
        r.reads = {Key::cold_temperature, Key::hot_temperature, Key::carnot_fraction, Key::heat_at_cold_fraction, Key::heat_leak};
        r.detail = "heat at the cold stage × (T_hot − T_cold) / T_cold / Carnot's fraction";
        if (r.present) {
          // Carnot's work for the heat booked: the fraction held at one
          Profile q = p;
          q.set(Key::carnot_fraction, {Interval{1.0}, "1", Grade::B, "Carnot", ""});
          const detail::Point flo{q, w, 0, {}, false}, fhi{q, w, 1, {}, false};
          r.floor = Interval{detail::evaluate(flo, rule).e[6], detail::evaluate(fhi, rule).e[6]};
          r.floor_law = "Carnot's work for the heat booked (fraction one)";
        } else {
          r.floor_law = "no cold stage";
        }
        break;
      }
      case Stage::consumables:
        r.present = present({Key::consumable_energy});
        r.reads = {Key::consumable_energy, Key::reuse_runs, Key::consumable_gibbs};
        r.detail = "embodied energy of what a run uses up × repetitions / runs of reuse";
        if (p.has(Key::consumable_gibbs)) {
          r.floor = (p.value(Key::consumable_gibbs, 0.0) / p.value(Key::reuse_runs, 1.0)) * a.repetitions;
          r.floor_law = "the Gibbs energy the run's reaction consumes";
        } else {
          r.floor_law = "no Gibbs energy declared";
        }
        break;
      case Stage::idle:
        r.present = present({Key::idle_power});
        r.reads = {Key::idle_power, Key::utilisation};
        r.detail = "standby power × active time × (1 − u) / u";
        r.floor = Interval{0.0};
        r.floor_law = "zero: a waiting substrate can in principle be switched off";
        break;
      case Stage::verification:
        r.present = present({Key::verification_energy});
        r.reads = {Key::verification_energy};
        r.detail = "the digital check of a result";
        r.floor_law = "no floor known";
        break;
      case Stage::embodied:
        r.present = present({Key::fabrication_energy, Key::materials_energy});
        r.reads = {Key::fabrication_energy, Key::materials_energy, Key::lifetime, Key::utilisation};
        r.detail = "(fabrication + materials) / results over the lifetime";
        r.floor_law = "no floor known";
        break;
    }
    for (Key k : r.reads)
      if (const auto* q = p.find(k); q && !q->reason.empty()) r.reason = q->reason;
    if (r.floor && r.present && r.energy.hi < r.floor->lo * (1 - 1e-12) && r.energy.hi > 0) {
      r.below_floor = true;
      a.faults.push_back(r.stage);
    }
    if (!r.present) a.missing.push_back(r.stage);
    a.stages.push_back(std::move(r));
  }
  // Totals.
  a.total = {detail::total(vlo), detail::total(vhi)};
  a.core = a.at(Stage::core).energy;
  // the overheads: the sum of the other stages' intervals (exact, each stage being exact and monotone alike)
  Interval rest{0.0};
  for (const auto& r : a.stages)
    if (r.stage != Stage::core) rest += r.energy;
  a.overheads = rest;
  Interval fl{0.0};
  for (const auto& r : a.stages)
    if (r.floor && r.physical) fl += *r.floor;
  a.floor = fl;
  if (a.total.hi > 0) {
    a.core_share = {a.core.lo + rest.hi > 0 ? a.core.lo / (a.core.lo + rest.hi) : 0.0, a.core.hi + rest.lo > 0 ? a.core.hi / (a.core.hi + rest.lo) : 0.0};
    if (a.core.lo > 0) a.overhead_factor = {1 + rest.lo / a.core.hi, 1 + rest.hi / a.core.lo};
    else a.overhead_factor = {std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()};
  }
  // The dominant stage at the midpoints, and whether it dominates over the whole box.
  std::size_t best = 0;
  for (std::size_t i = 0; i < vmid.e.size(); i++)
    if (vmid.e[i] > vmid.e[best]) best = i;
  a.dominant = all_stages[best];
  a.has_dominant = vmid.e[best] > 0;
  a.robustly_dominant = a.has_dominant;
  for (std::size_t i = 0; a.has_dominant && i < all_stages.size(); i++)
    if (i != best && a.stages[i].energy.hi >= a.stages[best].energy.lo) a.robustly_dominant = false;
  // The declared share. A parameter's share of a sum of products does not separate, so the share is read stage by stage:
  // a stage counts as declared when any parameter it read at a non-zero value is of grade C.
  double declared = 0, whole = detail::total(vmid);
  for (std::size_t i = 0; i < all_stages.size(); i++) {
    bool c = false;
    for (Key k : a.stages[i].reads)
      if (const auto* q = p.find(k); q && q->grade == Grade::C && q->value.hi > 0) c = true;
    if (c) declared += vmid.e[i];
  }
  a.declared_share = whole > 0 ? declared / whole : 0.0;
  // The tornado.
  for (const auto& [k, q] : p.entries()) {
    if (q.value.point()) continue;
    const detail::Point dl{p, w, 3, k, false}, dh{p, w, 3, k, true};
    Sensitivity s{k, detail::total(detail::evaluate(dl, rule)), detail::total(detail::evaluate(dh, rule)), 0};
    s.log_swing = (s.low > 0 && s.high > 0) ? std::abs(std::log(s.high) - std::log(s.low)) : (s.low == s.high ? 0.0 : std::numeric_limits<double>::infinity());
    a.tornado.push_back(s);
  }
  std::stable_sort(a.tornado.begin(), a.tornado.end(), [](const Sensitivity& x, const Sensitivity& y) { return x.log_swing > y.log_swing; });
  return a;
}

// The account at one end (0 low, 1 high, 2 midpoints) as a wall-plug account of chapter 5, its terms each booked at a
// boundary with PUE taken out (the wall-plug account applies it again) and consumables and embodied energy before
// reuse is folded in: the totals agree.
inline WallPlugAccount to_wallplug(const Profile& p, const Workload& w, Rule rule, int end) {
  const detail::Point x{p, w, end, {}, false};
  const auto v = detail::evaluate(x, rule);
  const double pue = x.get(Key::pue, 1.0);
  WallPlugAccount out(pue, 1.0);
  for (std::size_t i = 0; i < all_stages.size(); i++) {
    const Stage s = all_stages[i];
    const double j = electrical(s) ? v.e[i] / pue : v.e[i];
    out.add({std::string(name(s)), boundary(s), j, Basis::derived, "overheads::account"});
  }
  return out;
}

// ---- the verdict against a baseline ----------------------------------------------------------------------------------

enum class Verdict { superior, inferior, tie, undecided, latency_missed };
inline std::string_view name(Verdict v) {
  switch (v) {
    case Verdict::superior: return "superior";
    case Verdict::inferior: return "inferior";
    case Verdict::tie: return "tie";
    case Verdict::undecided: return "undecided";
    case Verdict::latency_missed: return "latency missed";
  }
  return "unknown";
}

struct Comparison {
  Interval ratio;  // baseline / substrate, exact when the two accounts share no parameter
  Verdict verdict = Verdict::undecided;
};

// R = E(baseline) / E(substrate); superior only when R > 1 at every point of both boxes and the latency is met,
// inferior when R < 1 at every point, a tie when R = 1 exactly (no win), undecided otherwise.
// It is read on the two totals, whatever account made them (a system of devices, hardware/account.hpp, among them).
inline Comparison compare(Interval substrate, Interval baseline, double latency = 0, double ceiling = std::numeric_limits<double>::infinity()) {
  if (!(substrate.lo > 0) || !(baseline.lo > 0)) throw std::invalid_argument("physical_computing::computer::overheads::compare: two accounts with positive totals");
  Comparison c;
  c.ratio = baseline / substrate;
  if (latency > ceiling) c.verdict = Verdict::latency_missed;
  else if (c.ratio.lo > 1) c.verdict = Verdict::superior;
  else if (c.ratio.hi < 1) c.verdict = Verdict::inferior;
  else if (c.ratio.lo == 1 && c.ratio.hi == 1) c.verdict = Verdict::tie;
  else c.verdict = Verdict::undecided;
  return c;
}
inline Comparison compare(const Account& substrate, const Account& baseline, double latency = 0, double ceiling = std::numeric_limits<double>::infinity()) {
  return compare(substrate.total, baseline.total, latency, ceiling);
}

// The energy per result as the substrate's utilisation varies, at the midpoints (for the curve a page draws): idle
// and embodied energy fall as u rises, the rest does not move.
inline std::vector<std::pair<double, double>> over_utilisation(Profile p, const Workload& w, Rule rule, const std::vector<double>& us) {
  std::vector<std::pair<double, double>> out;
  for (double u : us) {
    p.set(Key::utilisation, {Interval{u}, "1", Grade::B, "swept", ""});
    const detail::Point x{p, w, 2, {}, false};
    out.emplace_back(u, detail::total(detail::evaluate(x, rule)));
  }
  return out;
}

}  // namespace physical_computing::computer::overheads
