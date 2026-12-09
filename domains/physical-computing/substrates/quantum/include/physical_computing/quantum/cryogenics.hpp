// The cryogenic and fault-tolerant account of a superconducting quantum computer: the work a dilution refrigerator
// draws stage by stage, the thermal photons its attenuated drive lines carry and the heat they leave, the cooling a
// mixing chamber gives, the power per physical qubit from declared heat loads, the surface code's overhead, and the
// wall-plug energy of a fault-tolerant run, after ch. 41, 42, 44 and 45 of *Emerging Computing for Climate Changes*
// (Huang 2026) and its suite EC7, whose figures are recomputed here from their parts.
//
// Substrate. A module of superconducting qubits in a dilution refrigerator (Platform::superconducting for the
// materials' marks), its stages at temperatures T_s below the room at T_H, and the room-temperature electronics that
// drive, read and decode it. Nothing here evolves in time: the account is a set of steady powers, and an energy is a
// power held for a declared time. No noise and no integrator; every result is a closed form.
//
// Laws and their sources.
// - Refrigeration: lifting Q̇ from T to T_H takes at least Q̇ (T_H − T)/T (Carnot 1824; the second law), and a real
//   stage Q̇ (T_H − T)/(η T) at a declared fraction η of Carnot (computer::lift_work; ch. 44, Definition "Multi-stage
//   cryogenic magnification tensor", without cross-stage coupling). A plant is its stages and a static base power.
// - The mixing chamber's cooling: Q̇ = 84 J mol⁻¹ K⁻² ṅ T² at a ³He circulation ṅ (Pobell, Matter and Methods at Low
//   Temperatures, ch. 7, from memory, to be checked; ch. 44, eq. "dilution cooling"), so that a load needs
//   ⌈Q̇/(84 ṅ T²)⌉ refrigerators at a declared largest ṅ.
// - Drive lines: a matched attenuator of power ratio A at temperature T maps a mode's thermal occupation n to
//   n/A + (1 − 1/A) n̄(T), with n̄(f, T) = 1/(e^{hf/kT} − 1) Bose's occupation (a general law, kept here until physis
//   holds it; h and k the SI's defining constants, physis::units::si), and absorbs (1 − 1/A) of the power entering
//   it as heat at T (ch. 44, Lemma "Cascaded attenuation floor").
// - The surface code: 2d² physical qubits a logical qubit and a logical error p_L(d) = A (p/p_th)^{(d+1)/2} a cycle
//   (the heuristic law of Fowler et al. 2012, Phys. Rev. A 86, 032324, from memory; ch. 45, eqs. "sc overhead" and
//   "sc logical err", with A = 0.1 and p_th = 10⁻² declared there); the least odd distance meeting a target.
// - A fault-tolerant run: N_phys = 2d² N_log physical qubits at p watts each for its runtime (ch. 42, eqs. "p_ft"
//   and "e_ft"); EC7's three catalysis runs and its classical-PDE penalty with every figure named.
// - The data-loading floor E ≥ α p c_T d³ τ N log₂(1/ε) per load (ch. 44, eq. "load energy floor").
//
// State and parameters: temperatures (K), heat loads and powers (W), circulation (mol/s), frequencies (Hz),
// attenuation (dB), times (s); energies (J) unless a name says MWh. Every declared figure carries its source.
//
// Limits. Steady state only (no cool-down, no ride-through); stages are independent (no heat passed from one stage's
// refrigerator to another's, the coupling matrix of ch. 44 taken as zero); conduction along cables is not modelled
// (it is a declared stage load); the surface-code law is a heuristic fit, not a decoder's simulation; the
// fault-tolerant runtimes are declared, not compiled. Checks: tests/check_cryogenics.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <physis/units/constants.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/quantum/platform.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::quantum {

inline constexpr double joules_per_mwh = 3.6e9;

// ---- refrigeration ----

// (T_H − T)/T: the least work a watt lifted from T to T_H costs.
inline double carnot_factor(double cold, double hot) {
  if (!(cold > 0) || !(hot > cold)) throw std::invalid_argument("physical_computing::quantum::carnot_factor: 0 < T_cold < T_hot");
  return (hot - cold) / cold;
}

struct Stage {
  std::string name;
  double temperature = 0;       // K
  double heat_load = 0;         // W deposited at the stage
  double carnot_fraction = 1;   // η, the fraction of Carnot's coefficient the stage's refrigeration achieves
  std::string source;
};

struct CryogenicPlant {
  std::vector<Stage> stages;
  double base = 0;          // W: pumps, compressors and chillers drawn at no load
  double ambient = 300;     // K: T_H
  std::string base_source;
  double stage_work(std::size_t s) const {
    const Stage& st = stages.at(s);
    return computer::lift_work(st.heat_load, st.temperature, ambient, st.carnot_fraction);
  }
  double magnification(std::size_t s) const { return carnot_factor(stages.at(s).temperature, ambient) / stages.at(s).carnot_fraction; }
  double power() const {
    double p = base;
    for (std::size_t s = 0; s < stages.size(); s++) p += stage_work(s);
    return p;
  }
  // The second law's floor for the same loads: every stage at Carnot, no base.
  double carnot_power() const {
    double p = 0;
    for (const auto& st : stages) p += st.heat_load * carnot_factor(st.temperature, ambient);
    return p;
  }
};

// Q̇ = 84 ṅ T² (W, with ṅ in mol/s and T in K).
inline double dilution_cooling_power(double circulation, double temperature) { return 84.0 * circulation * temperature * temperature; }
// The refrigerators a mixing-chamber load needs at a declared largest circulation each.
inline std::size_t dilution_units(double load, double temperature, double circulation) {
  const double each = dilution_cooling_power(circulation, temperature);
  if (!(each > 0) || load < 0) throw std::invalid_argument("physical_computing::quantum::dilution_units: positive cooling, non-negative load");
  return static_cast<std::size_t>(std::ceil(load / each - 1e-12));
}

// ---- drive lines ----

// Bose's occupation of a mode of frequency f at temperature T (a general law: to move to physis's statistical
// mechanics).
inline double bose_occupation(double frequency, double temperature) {
  const double x = physis::units::si::planck * frequency / (physis::units::si::boltzmann * temperature);
  return 1.0 / std::expm1(x);
}

struct Attenuator {
  double decibels = 0;
  double temperature = 0;  // K, the stage it is anchored to
  double ratio() const { return std::pow(10.0, decibels / 10); }
};

// The occupation reaching the chip from a line at T_hot through attenuators listed from the warmest down, stage by
// stage: n ← n/A + (1 − 1/A) n̄(T).
inline double line_occupation(double frequency, double hot, const std::vector<Attenuator>& line) {
  double n = bose_occupation(frequency, hot);
  for (const auto& a : line) n = n / a.ratio() + (1 - 1 / a.ratio()) * bose_occupation(frequency, a.temperature);
  return n;
}
// The heat each attenuator absorbs when the chip receives P_chip: the room injects P_chip Π A, and attenuator m keeps
// (1 − 1/A_m) of what reaches it.
inline std::vector<double> line_heat(double chip_power, const std::vector<Attenuator>& line) {
  double total = 1;
  for (const auto& a : line) total *= a.ratio();
  double entering = chip_power * total;
  std::vector<double> out;
  for (const auto& a : line) {
    out.push_back(entering * (1 - 1 / a.ratio()));
    entering /= a.ratio();
  }
  return out;
}

// ---- the module and its power per qubit ----

// A module of qubits in one cryostat with its room-temperature racks (ch. 44, Proposition "Full-stack wall-plug
// scaling law per physical superconducting qubit": PUE × (cryostat + AWG + decoders)).
class QubitModule {
 public:
  QubitModule(CryogenicPlant plant, double qubits, double electronics, double decoders, double pue, double chip_power_per_qubit)
      : plant_(std::move(plant)), qubits_(qubits), electronics_(electronics), decoders_(decoders), pue_(pue), chip_(chip_power_per_qubit) {
    if (!(qubits > 0) || electronics < 0 || decoders < 0 || !(pue >= 1) || chip_power_per_qubit < 0)
      throw std::invalid_argument("physical_computing::quantum::QubitModule: positive qubits, non-negative powers, PUE ≥ 1");
  }
  const CryogenicPlant& plant() const { return plant_; }
  double qubits() const { return qubits_; }
  double power() const { return pue_ * (plant_.power() + electronics_ + decoders_); }  // W at the wall
  double per_qubit() const { return power() / qubits_; }

  // The module held for a duration in the seven-boundary account: the chip's own dissipation as the core, the
  // plant under cooling, the drive and readout racks under conversion, the decoders under control. The chip's power
  // is delivered by the racks, so it is taken out of their term and nothing is counted twice; the microwave drive is
  // inside the racks' term (the table does not split DACs from ADCs), entered under drive with no energy of its own
  // so that it is not reported missing. Left missing: memory and I/O (the classical host), and consumables (helium-3
  // lost and replaced, not declared).
  computer::WallPlugAccount account(double duration) const {
    computer::WallPlugAccount a(pue_);
    const double core = chip_ * qubits_ * duration;
    a.add({"qubits' own dissipation", computer::Boundary::core, core, computer::Basis::declared, "Huang 2026, ch. 44 (about 1 nW a qubit at 15 mK)"});
    a.add({"dilution refrigerator, stages and base", computer::Boundary::cooling, plant_.power() * duration, computer::Basis::derived,
           "stage loads and fractions of Carnot of Huang 2026, ch. 44, Table cryo stage budget"});
    a.add({"room-temperature AWGs, synthesisers, mixers and ADCs, less what reaches the chip", computer::Boundary::conversion, electronics_ * duration - core,
           computer::Basis::declared, "Huang 2026, ch. 44, Table cryo stage budget"});
    a.add({"microwave drive (inside the racks' term)", computer::Boundary::drive, 0.0, computer::Basis::declared, "Huang 2026, ch. 44, Table cryo stage budget"});
    a.add({"real-time syndrome decoders", computer::Boundary::control, decoders_ * duration, computer::Basis::declared, "Huang 2026, ch. 44, Table cryo stage budget"});
    return a;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription t;
    t.family = "quantum";
    t.substrate = "dilution-refrigerated module of superconducting qubits (its plant)";
    t.accepts = {};  // a plant, not a substrate tasks are lowered onto
    t.time_scale = 0;
    t.power = power();
    t.materials = marks(Platform::superconducting);
    t.model = "steady stage loads lifted at declared fractions of Carnot, room-temperature racks, PUE (Huang 2026, ch. 44)";
    t.limits = {"steady state, independent stages", "cable conduction as declared loads", "no helium-3 inventory or losses"};
    return t;
  }

 private:
  CryogenicPlant plant_;
  double qubits_, electronics_, decoders_, pue_, chip_;
};

// Ch. 44's table "Five-stage millikelvin dilution-refrigerator thermal load ... per 1,000 physical qubits": its
// declared loads, fractions of Carnot, base, racks and PUE, from which its 25.0 W a qubit is to follow.
inline QubitModule ch44_module() {
  const std::string src = "Huang 2026, ch. 44, Table cryo stage budget";
  CryogenicPlant p;
  p.ambient = 300;
  p.stages = {{"PT1 shield", 50.0, 72.0, 0.12, src},
              {"PT2 precool", 4.0, 2.15, 0.025, src},
              {"still", 0.8, 42.0e-3, 0.045, src},
              {"cold plate", 0.1, 4.8e-3, 0.040, src},
              {"mixing chamber", 0.015, 0.65e-3, 0.025, src}};
  p.base = 2.41e3, p.base_source = src;
  return QubitModule(p, 1000, 6.50e3, 3.20e3, 1.10, 1e-9);
}

// ---- the surface code ----

struct SurfaceCode {
  double physical_error = 1e-3;  // p
  double threshold = 1e-2;       // p_th (ch. 45, declared)
  double prefactor = 0.1;        // A (ch. 45, declared)
  static double physical_per_logical(std::size_t d) { return 2.0 * static_cast<double>(d * d); }
  double logical_error(std::size_t d) const { return prefactor * std::pow(physical_error / threshold, (static_cast<double>(d) + 1) / 2); }
  // The least odd distance d ≥ 3 with p_L(d) ≤ target (p < p_th), equality taken within a relative 10⁻¹² so that
  // p_L(27) = 0.1 × 0.1¹⁴ meets 10⁻¹⁵ despite rounding.
  std::size_t least_distance(double target) const {
    if (!(physical_error < threshold) || !(target > 0)) throw std::invalid_argument("physical_computing::quantum::SurfaceCode: p < p_th and a positive target");
    std::size_t d = 3;
    while (logical_error(d) > target * (1 + 1e-12)) d += 2;
    return d;
  }
  // The least odd distance at which `qubit_cycles` logical qubit-cycles fail with probability at most P (union bound).
  std::size_t least_distance_for(double qubit_cycles, double failure) const { return least_distance(failure / qubit_cycles); }
};

// The wall-plug energy of one logical qubit for one code cycle: 2d² physical qubits at p watts for τ_cyc.
inline double energy_per_logical_cycle(std::size_t d, double per_qubit_power, double cycle) { return SurfaceCode::physical_per_logical(d) * per_qubit_power * cycle; }

// ---- fault-tolerant runs ----

struct FaultTolerantRun {
  std::string name;
  double logical_qubits = 0;
  double t_gates = 0;
  double runtime = 0;            // s, declared
  std::size_t distance = 27;
  double per_qubit_power = 25;   // W at the wall a physical qubit
  std::string source;
  double physical_qubits() const { return SurfaceCode::physical_per_logical(distance) * logical_qubits; }
  double power() const { return physical_qubits() * per_qubit_power; }
  double energy() const { return power() * runtime; }
  double energy_per_t_gate() const { return energy() / t_gates; }
  double qubit_cycles(double cycle) const { return logical_qubits * runtime / cycle; }
  double expected_failures(const SurfaceCode& code, double cycle) const { return qubit_cycles(cycle) * code.logical_error(distance); }
  // c_dist/F implied by the runtime under τ_sol = N_T c_dist d τ_cyc / F (ch. 42).
  double implied_factory_ratio(double cycle) const { return runtime / (t_gates * static_cast<double>(distance) * cycle); }
};

// Suite EC7's three catalysis runs (validate_eccc_master.py, run_ec7_quantum_cryo; ch. 42, Part 1 of the proof).
inline std::vector<FaultTolerantRun> ec7_catalysis() {
  const std::string src = "Huang 2026, suite EC7 (run_ec7_quantum_cryo)";
  return {{"FeMoco N2 fixation", 2200, 3.2e10, 96.0 * 3600, 27, 25, src},
          {"Ru CO2 reduction", 1650, 1.1e10, 34.0 * 3600, 27, 25, src},
          {"solid-state Li electrolyte", 1200, 4.5e9, 14.0 * 3600, 27, 25, src}};
}

// EC7's classical-PDE penalty with each figure named: 8,640 MWh = 1.92 × 10⁷ physical qubits × 25 W × 18 h against
// 0.85 MWh on a GPU cluster (validate_eccc_master.py; ch. 44, after Proposition "Full-stack wall-plug scaling").
struct PdePenalty {
  double physical_qubits = 1.92e7;  // declared ("~10⁴ logical qubits + QRAM loading wall"; ch. 44: "10⁴–1.3 × 10⁴ logical")
  double per_qubit_power = 25;      // W (ch. 44's table)
  double hours = 18;                // declared, not derived
  double classical_mwh = 0.85;      // declared (the validator's comment says "~0.8 MWh")
  double quantum_mwh() const { return physical_qubits * per_qubit_power * hours * 3600 / joules_per_mwh; }
  double ratio() const { return quantum_mwh() / classical_mwh; }
};

// Ch. 44's floor on loading N classical values: α p c_T d³ τ_cyc N log₂(1/ε) joules per load.
inline double loading_energy(double points, double per_qubit_power, double c_t, std::size_t d, double cycle, double precision, double alpha = 1.0) {
  return alpha * per_qubit_power * c_t * std::pow(static_cast<double>(d), 3) * cycle * points * std::log2(1 / precision);
}

}  // namespace physical_computing::quantum
