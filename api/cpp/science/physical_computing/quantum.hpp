// The quantum family's experiments (substrates/quantum/; ADR 0223), after the photonics adapter.
//
//   quantum.ising-reservoir   a few spins with random couplings in a transverse field (Fujii and Nakajima 2017) on
//                             NARMA, beside its linear twin and a delay line (tyche::learning::compare); read as an
//                             ensemble in one run or by repetition, whose runs and device time are the header's.
//   quantum.vqe               a variational eigensolver on a noisy gate processor for a transverse-field Ising chain,
//                             against exact diagonalisation; ch. 41's contraction of the state under depolarising
//                             layers tested along the run.
//   quantum.cluster-hop       measurement-based computing on a linear cluster: one or two adaptive hops, ch. 42's
//                             formula for a hop tested against the measurement calculus.
//   quantum.rydberg-mis       an adiabatic sweep of a Rydberg array towards a maximum independent set of its unit-disk
//                             graph, ch. 42's ground-state window and its wall-plug law tested; repetitions to success.
//   quantum.fault-tolerant    a fault-tolerant run of suite EC7 under the surface-code law of ch. 45, booked with the
//                             cryogenic module of ch. 44, per physical qubit-second.
//
// Skipped: platform.hpp (the platforms' materials and provenance only; nothing to run).
//
// The adapter computes nothing of its own: the runs are the domain's, the readout tyche's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/quantum/cryogenics.hpp>
#include <physical_computing/quantum/gate_processor.hpp>
#include <physical_computing/quantum/ising_reservoir.hpp>
#include <physical_computing/quantum/rydberg.hpp>

#include <calx/random/stream.hpp>
#include <physis/quantum/spin_models.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <complex>
#include <iomanip>
#include <limits>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace science::physical_computing {

namespace quantum_detail {

// The reservoir check's input stream (check_ising_reservoir.cpp).
inline std::vector<double> uniform_input(std::size_t n, double lo, double hi, std::uint64_t seed) {
  calx::random::Stream z(seed, 0x494E50u, 0, 0);
  std::vector<double> u(n);
  for (auto& v : u) v = z.uniform(lo, hi);
  return u;
}

// Ch. 44's module (cryogenics.hpp's ch44_module()) read per physical qubit from its own account: the chip's
// dissipation, the room-temperature racks (with the chip's share they deliver), the decoders and the plant.
struct PerQubit {
  double chip = 0, racks = 0, decoders = 0, plant = 0, wall = 0, qubits = 0;
};
inline PerQubit ch44_per_qubit() {
  namespace pq = ::physical_computing::quantum;
  using B = ::physical_computing::computer::Boundary;
  const auto m = pq::ch44_module();
  const auto acc = m.account(1.0);
  double core = 0, conversion = 0, control = 0, cooling = 0;
  for (const auto& t : acc.terms()) {
    if (t.boundary == B::core) core += t.joules;
    if (t.boundary == B::conversion) conversion += t.joules;
    if (t.boundary == B::control) control += t.joules;
    if (t.boundary == B::cooling) cooling += t.joules;
  }
  const double q = m.qubits();
  return {core / q, (conversion + core) / q, control / q, cooling / q, m.per_qubit(), q};
}

// A 2 × 2 gate on a qubit's amplitudes, and the overlap |⟨a|b⟩|² of two normalised qubits: the readout of a hop.
inline std::vector<::physis::quantum::Complex> act(const ::physis::quantum::Gate1& g, const std::vector<::physis::quantum::Complex>& v) {
  return {g(0, 0) * v[0] + g(0, 1) * v[1], g(1, 0) * v[0] + g(1, 1) * v[1]};
}
// v to `digits` significant figures, as a sentence shows it.
inline std::string text(double v, int digits = 4) {
  std::ostringstream o;
  o << std::setprecision(digits) << v;
  return o.str();
}
inline double overlap(const std::vector<::physis::quantum::Complex>& a, const std::vector<::physis::quantum::Complex>& b) {
  const double na = std::norm(a[0]) + std::norm(a[1]), nb = std::norm(b[0]) + std::norm(b[1]);
  return std::norm(std::conj(a[0]) * b[0] + std::conj(a[1]) * b[1]) / (na * nb);
}

}  // namespace quantum_detail

inline void add_quantum(Catalogue& c) {
  namespace pq = ::physical_computing::quantum;
  namespace tl = ::tyche::learning;
  namespace ps = ::physis::quantum;

  {
    Experiment e;
    e.id = "quantum.ising-reservoir";
    e.family = "quantum", e.substrate = "transverse-field Ising spin reservoir", e.title = "A few spins learn NARMA";
    e.header = "substrates/quantum/include/physical_computing/quantum/ising_reservoir.hpp";
    e.model = "N spins with random XX couplings in a transverse field, the input written by replacing one spin and ⟨Z_i⟩ read at V times an input "
              "(Fujii and Nakajima 2017), evolved exactly in the Hamiltonian's eigenbasis or by physis's open spin evolution";
    e.about = "The spins' readings are fed to a linear readout trained on NARMA, and the same readout is trained on the reservoir linearised in "
              "its input (its linear twin) and on a delay line: the spins compute only if they beat both. Read as an NMR ensemble the "
              "sequence takes one run; read by projective measurement on one device every reading replays the inputs before it.";
    e.sources = {"Fujii and Nakajima 2017, Phys. Rev. Applied 8, 024030", "Huang 2026, Emerging Computing for Climate Changes, class VII (ch. 41–45)"};
    e.task = "NARMA, one step ahead";
    e.profile = "quantum.nmr-ensemble";
    e.rule = "none";  // the readout's error is the model's bias, not a noise repetition would average
    e.params = {
        {"qubits", "spins N", "", 5, 2, 6, true, false, "the state is 4^N entries; six spins take several seconds"},
        {"nodes", "virtual nodes V", "", 10, 1, 20, true, false, "readings an input, equally spaced over τ"},
        {"interval", "input interval τ", "1/J_s", 2.0, 0.25, 8.0, false, false, "in units of the coupling scale; the header's default 2 is its one winning cell"},
        {"field", "transverse field h", "J_s", 0.5, 0.0, 2.0, false, false, ""},
        {"order", "NARMA order", "", 2, 2, 10, true, false, ""},
        {"shots", "shots a reading (0: exact)", "", 0, 0, 10000, true, false, "the readings' shot noise; for an ensemble an effective count"},
        {"gamma", "relaxation and dephasing γ₁ = γ_φ", "J_s", 0.0, 0.0, 0.2, false, false, "a switchable non-ideality; the paper's reservoir is closed"},
        {"readout", "read as an ensemble (1) or by repetition (0)", "", 1, 0, 1, true, false, "by repetition: a window of 20 inputs replayed for every reading"},
        {"coupling_hz", "coupling scale J_s/2π", "Hz", 100, 1, 1e7, false, true, "declared; turns the model's time into seconds"},
        {"seed", "seed of the inputs", "", 9, 0, 1000, true, false, "the check's input sequence is 9"},
    };
    e.run = [](const Args& a) {
      pq::IsingReservoirParameters p;
      p.qubits = a.count("qubits"), p.virtual_nodes = a.count("nodes"), p.interval = a("interval"), p.field = a("field");
      p.shots = a.count("shots"), p.relaxation = a("gamma"), p.dephasing = a("gamma"), p.steps_per_node = 1;
      p.ensemble_readout = a.count("readout") == 1;
      if (a("gamma") > 0 && p.qubits > 6) throw std::invalid_argument("with dissipation the reservoir holds at most 6 spins");
      pq::IsingReservoir res(p);
      const std::size_t rows = 700, order = a.count("order");
      const tl::Split split{100, 450};  // the check's
      const std::uint64_t seed = a.count("seed");
      const auto un = quantum_detail::uniform_input(rows, 0, 0.5, seed);
      std::vector<double> u(rows);
      for (std::size_t t = 0; t < rows; t++) u[t] = 2 * un[t];
      const auto target = tl::narma(un, order);
      const auto rec = res.run(u, 0.5, true);
      const auto cmp = tl::compare(rec.signals, rec.linear_twin, un, target.y, split, 10, 1e-8);
      const auto mc = tl::memory_capacity(rec.signals, u, split, 20, 1e-8, 0), mt = tl::memory_capacity(rec.linear_twin, u, split, 20, 1e-8, 0);
      const auto fit = tl::fit_readout(rec.signals, target.y, split.washout, split.train_end);
      const auto yhat = tl::apply_readout(fit, rec.signals);
      const auto budget = res.measurement_budget(rows, 20);
      const double scale = 2 * std::numbers::pi * a("coupling_hz");  // the coupling scale in rad/s: model times are in 1/J_s
      const double T = static_cast<double>(rows), N = static_cast<double>(p.qubits), V = static_cast<double>(p.virtual_nodes);

      Result r;
      r.summary = cmp.system_wins() ? "The spins beat their linear twin and the delay line on NARMA-" + std::to_string(order) + "."
                                    : "A baseline does as well as the spins or better: on NARMA-" + std::to_string(order) + " the reservoir does not compute beyond them.";
      r.values = {value("nrmse", "NRMSE of the spins", cmp.system), value("twin", "NRMSE of the linear twin", cmp.linear_twin),
                  value("line", "NRMSE of a delay line of 10 taps", cmp.delay_line), value("gain", "best baseline / spins", cmp.gain()),
                  value("mc", "memory capacity of the spins", mc.total), value("mc_twin", "memory capacity of the twin", mt.total),
                  value("runs", "runs of the device per input", static_cast<double>(budget.runs) / T, "", p.ensemble_readout ? "an ensemble: one run for the sequence" : "by repetition, a window of 20 inputs"),
                  value("device_time", "device time per input", budget.device_time / T / scale, "s")};
      std::vector<double> t, y1, y2;
      for (std::size_t n = split.train_end; n < rows; n++) t.push_back(static_cast<double>(n)), y1.push_back(target.y[n]), y2.push_back(yhat[n]);
      r.series.push_back(series("narma", "NARMA held out: the target and the spins' readout", "input", "", t, "y", "", {"target", "spins"}, {y1, y2}));
      std::vector<double> k;
      for (std::size_t d = 0; d < mc.by_delay.size(); d++) k.push_back(static_cast<double>(d));
      r.series.push_back(series("memory", "memory capacity by delay: the spins and their linear twin", "delay", "inputs", k, "MC_k", "", {"spins", "linear twin"}, {mc.by_delay, mt.by_delay}));
      Series bars;
      bars.id = "errors", bars.title = "held-out error: the spins against their baselines", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"NRMSE"}, bars.ys = {{cmp.system, cmp.linear_twin, cmp.delay_line}};
      bars.x_label = "spins · linear twin · delay line", bars.y_label = "NRMSE";
      r.series.push_back(bars);
      r.claims.push_back(claim("fujii2017.narma", "A disordered few-spin quantum reservoir computes NARMA beyond a linear system of its size",
                               "Fujii and Nakajima 2017 (ADR 0076's plan; no claim of ch. 41–45 concerns a reservoir)", cmp.system_wins(),
                               "spins " + quantum_detail::text(cmp.system) + ", linear twin " + quantum_detail::text(cmp.linear_twin) + ", delay line " + quantum_detail::text(cmp.delay_line)));
      // the workload of one input, read as an ensemble or by repetition
      oh::Workload& w = r.workload;
      w.duration = budget.device_time / T / scale;
      w.samples_in = static_cast<double>(budget.injections) / T;
      if (p.ensemble_readout) {
        w.samples_out = N * V;  // every reading of the ensemble's signal, digitised once
        w.bits_in = 8 * w.samples_in, w.bits_out = 8 * w.samples_out;  // at the profile's declared converters' bits
      } else {
        w.samples_out = N * static_cast<double>(budget.runs) / T;  // every run ends in measuring each spin
        w.bits_in = 8 * w.samples_in, w.bits_out = w.samples_out;  // a projective measurement gives one bit
      }
      w.run_error = cmp.system;
      w.memory_bits = 32.0 * (N * V + 1);  // the readout's weights read once an input
      // a digital machine computing the same reservoir in its eigenbasis: each node multiplies the 4^N entries of ρ by
      // phases (a complex multiply, 6 flops), the injection's partial trace and product about 2 flops an entry, and the
      // readout's N·V multiply–accumulates; the state read and written once an input
      const double D2 = std::pow(4.0, N);
      w.digital_operations = V * 8 * D2 + 2 * N * V;
      w.digital_memory_bits = 2 * 128 * D2 + 32 * N * V;
      w.source = "quantum.ising-reservoir, seed " + std::to_string(seed);
      r.limits = {"no noise in the couplings or the field, no readout error beyond shot noise, no leakage",
                  "the spins' own dissipation and the RF pulses' power are not modelled: the core is not computed",
                  "the readout's multiply–accumulates run on a digital machine and are booked at memory, not at the core"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "quantum.vqe";
    e.family = "quantum", e.substrate = "noisy gate-model processor", e.title = "A noisy processor seeks a ground energy";
    e.header = "substrates/quantum/include/physical_computing/quantum/gate_processor.hpp";
    e.model = "a hardware-efficient ansatz of R_y layers and CNOT ladders (Kandala et al. 2017) minimised by BFGS with parameter-shift gradients, "
              "ideal on state vectors and noisy (local depolarising, dephasing) on density matrices, for a transverse-field Ising chain held to exact "
              "diagonalisation (physis::quantum)";
    e.about = "The eigensolver is minimised on an ideal processor from keyed starts, then again on the noisy processor from the ideal optimum; "
              "the noisy optimum stays above the exact ground energy. The state it reaches is passed through idle depolarising layers, along "
              "which ch. 41's contraction of the relative entropy to the maximally mixed state and its trace-norm bound are tested.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 41", "Peruzzo et al. 2014, Nat. Commun. 5, 4213", "Kandala et al. 2017, Nature 549, 242"};
    e.task = "the ground energy of a transverse-field Ising chain";
    e.profile = "quantum.superconducting-processor";
    e.rule = "none";  // the noisy bias is systematic; shot noise is not modelled
    e.params = {
        {"qubits", "qubits n", "", 4, 2, 5, true, false, "the noisy processor holds density matrices of order 2^n"},
        {"layers", "ansatz layers L", "", 3, 1, 3, true, false, "n(L + 1) angles; at five qubits a fourth layer costs half a minute"},
        {"field", "transverse field h", "J", 1.0, 0.2, 3.0, false, false, "1 is the chain's critical point"},
        {"p1", "depolarising after a one-qubit gate p₁", "", 1e-3, 0.0, 0.05, false, false, ""},
        {"p2", "depolarising on each qubit after a two-qubit gate p₂", "", 1e-2, 0.0, 0.1, false, false, ""},
        {"dephasing", "phase-flip probability after a gate", "", 0.0, 0.0, 0.05, false, false, ""},
        {"starts", "keyed starts of the ideal search", "", 4, 1, 6, true, false, ""},
        {"shots", "shots an energy setting", "", 1000, 100, 1e6, true, true, "declared: the run reads exact expectations; a device estimates each from shots"},
        {"shot_time", "time of one shot (gates, readout, reset)", "s", 1e-4, 1e-6, 1e-2, false, true, "declared"},
        {"seed", "seed of the starts", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      const std::size_t n = a.count("qubits"), L = a.count("layers");
      const auto H = ps::transverse_field_ising_chain(n, 1.0, a("field"), false);
      const double E0 = ps::diagonalise(H).ground();
      const pq::Ansatz ansatz{n, L};
      const pq::GateProcessor noisy_proc({a("p1"), a("p2"), a("dephasing"), 0});
      const pq::VariationalEigensolver ideal(H, ansatz, pq::GateProcessor(), false), noisy(H, ansatz, noisy_proc, true);
      const std::uint64_t seed = a.count("seed");
      const auto best = ideal.minimise(a.count("starts"), seed);
      const double read_noisy = noisy.energy(best.parameters);
      const auto best_noisy = noisy.minimise_from(best.parameters, 1e-6);
      // the state the noisy optimum prepares, through idle layers of depolarising noise alone (ch. 41's channel)
      ps::DensityRegister rho = noisy_proc.run(ansatz.circuit(best_noisy.parameters));
      const pq::GateProcessor idle_proc({a("p1"), 0, 0, 0});
      pq::Circuit idle(n);
      for (std::size_t q = 0; q < n; q++) idle.add(ps::gates::identity(), q);
      const double p = a("p1"), factor = (1 - p) * (1 - p);
      std::vector<double> ks, D, T1, bound;
      double worst_ratio = 0, worst_excess = -1;
      double prev = pq::relative_entropy_to_mixed(rho);
      for (std::size_t k = 0; k <= 30; k++) {
        if (k > 0) {
          rho = idle_proc.run(idle, rho);
          const double d = pq::relative_entropy_to_mixed(rho);
          if (prev > 1e-12) worst_ratio = std::max(worst_ratio, d / prev);
          prev = d;
        }
        const double tn = pq::trace_norm_to_mixed(rho), b = pq::claimed_trace_bound(n, p, k);
        worst_excess = std::max(worst_excess, tn - b);
        ks.push_back(static_cast<double>(k)), D.push_back(prev), T1.push_back(tn), bound.push_back(b);
      }
      const double ceiling = pq::claimed_depth_ceiling(152, 1e-3, 1e-3);
      const double rel = std::fabs(best_noisy.energy - E0) / std::fabs(E0);

      Result r;
      r.summary = "The noisy optimum lies " + quantum_detail::text(100 * rel, 3) + "% above the exact ground energy " + quantum_detail::text(E0, 6) + ".";
      r.values = {value("E0", "exact ground energy", E0, "J"), value("ideal", "ideal optimum − E₀", best.energy - E0, "J"),
                  value("read_noisy", "the ideal optimum read on the noisy processor − E₀", read_noisy - E0, "J"),
                  value("noisy", "noisy optimum − E₀", best_noisy.energy - E0, "J"), value("relative", "relative error of the noisy optimum", rel),
                  value("evaluations", "energy evaluations (ideal search and noisy re-optimisation)", static_cast<double>(best.evaluations + best_noisy.evaluations)),
                  value("two_qubit", "two-qubit gates in the circuit", static_cast<double>(ansatz.circuit(best.parameters).two_qubit_gates())),
                  value("ceiling", "ch. 41's depth ceiling at n = 152, p = ε = 10⁻³", ceiling, "layers")};
      Series s = series("contraction", "the noisy optimum's state through idle depolarising layers", "idle layers", "", ks, "distance to I/2ⁿ", "",
                        {"D(ρ ‖ I/2ⁿ) (nats)", "‖ρ − I/2ⁿ‖₁", "claimed bound √(2n ln 2)(1 − p)^k"}, {D, T1, bound});
      s.log_y = true;
      r.series.push_back(s);
      Series bars;
      bars.id = "energies", bars.title = "energy above the exact ground: ideal, the ideal optimum read noisy, re-optimised noisy", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"E − E₀"}, bars.ys = {{best.energy - E0, read_noisy - E0, best_noisy.energy - E0}};
      bars.x_label = "ideal · read noisy · noisy optimum", bars.y_label = "E − E₀", bars.y_unit = "J";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch41.contraction", "A depolarising layer contracts the relative entropy to the maximally mixed state by at least (1 − p)²",
                               "Huang 2026, ch. 41, Theorem \"Decoherence-induced expressivity contraction\"", worst_ratio <= factor * (1 + 1e-12) + 1e-15,
                               "largest ratio over 30 idle layers " + quantum_detail::text(worst_ratio) + " against (1 − p)² = " + quantum_detail::text(factor)));
      r.claims.push_back(claim("ch41.trace-bound", "After k layers the trace norm to the maximally mixed state is at most √(2n ln 2)(1 − p)^k",
                               "Huang 2026, ch. 41", worst_excess <= 1e-12, "largest excess over the bound " + quantum_detail::text(worst_excess)));
      r.claims.push_back(claim("ch41.ceiling", "At n = 152 and p = ε = 10⁻³ the depth ceiling p⁻¹ ln(√(2n ln 2)/ε) is about 9,600 layers",
                               "Huang 2026, ch. 41", std::fabs(ceiling - 9600) <= 50, "L_max = " + quantum_detail::text(ceiling)));
      // the workload of one result: the search on a device, each evaluation two measurement settings (ZZ and X) of shots
      const auto pqf = quantum_detail::ch44_per_qubit();
      const double executions = 2.0 * static_cast<double>(best.evaluations + best_noisy.evaluations) * a("shots");
      const double nn = static_cast<double>(n);
      oh::Workload& w = r.workload;
      w.duration = executions * a("shot_time");
      w.core_energy = nn * pqf.chip * w.duration;  // the qubits' own dissipation, ch. 44's 1 nW a qubit
      w.delivered_power = nn * pqf.racks;           // the room-temperature racks that drive and read them, ch. 44's table
      w.samples_out = executions * nn, w.bits_out = executions * nn;  // each shot reads every qubit, one bit each
      w.run_error = rel;
      w.memory_bits = w.bits_out;  // the shots' outcomes stored
      // the direct algorithm: Householder tridiagonalisation of the dense 2^n × 2^n Hamiltonian, (4/3)(2^n)³ flops
      // (Golub and Van Loan), its eigenvalues after it negligible; the matrix read once
      const double dim = std::pow(2.0, nn);
      w.digital_operations = 4.0 / 3.0 * dim * dim * dim;
      w.digital_memory_bits = 64 * dim * dim;
      w.source = "quantum.vqe, seed " + std::to_string(seed);
      r.limits = {"energies are exact expectations, not estimates from shots; the shots are declared to book the device's time",
                  "no crosstalk, leakage, coherent errors or drift; gates instantaneous",
                  "the classical optimiser's computer and the qubits' calibration are not booked"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "quantum.cluster-hop";
    e.family = "quantum", e.substrate = "linear cluster state (measurement-based)", e.title = "A gate made by measuring a cluster";
    e.header = "substrates/quantum/include/physical_computing/quantum/gate_processor.hpp";
    e.model = "a linear cluster |C⟩ = Π CZ |+⟩^⊗n, a qubit measured in the basis |±_α⟩ teleporting its state as X^s H P(−α) ψ (Raussendorf and Briegel 2001; "
              "the measurement calculus of Danos, Kashefi and Panangaden 2007)";
    e.about = "An input qubit is joined to a cluster and measured at the angles α (and, adapted to the first outcome, β). Every outcome is "
              "followed, and the output, its byproducts undone, is held to the measurement calculus; ch. 42's formula for one hop is set beside it.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 42", "Raussendorf and Briegel 2001, Phys. Rev. Lett. 86, 5188", "Danos, Kashefi and Panangaden 2007, J. ACM 54, 8"};
    e.task = "a one-qubit rotation";
    e.profile = "quantum.superconducting-processor";
    e.rule = "none";  // deterministic once the byproducts are undone
    e.params = {
        {"alpha", "first measurement angle α", "rad", std::numbers::pi / 4, -std::numbers::pi, std::numbers::pi, false, false, ""},
        {"beta", "second measurement angle β", "rad", 0.0, -std::numbers::pi, std::numbers::pi, false, false, "used by a second hop, adapted to the first outcome"},
        {"hops", "hops", "", 1, 1, 2, true, false, ""},
        {"theta", "input polar angle θ", "rad", std::numbers::pi / 2, 0.0, std::numbers::pi, false, false, "the input cos(θ/2)|0⟩ + e^{iφ} sin(θ/2)|1⟩; π/2, 0 is |+⟩"},
        {"phi", "input azimuth φ", "rad", 0.0, -std::numbers::pi, std::numbers::pi, false, false, ""},
        {"shot_time", "time of one execution (preparation, measurements, feed-forward)", "s", 1e-5, 1e-7, 1e-3, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      namespace g = ps::gates;
      using C = ps::Complex;
      const double alpha = a("alpha"), beta = a("beta"), th = a("theta"), ph = a("phi");
      const std::size_t hops = a.count("hops");
      const std::vector<C> psi{C(std::cos(th / 2), 0), std::polar(std::sin(th / 2), ph)};
      // every outcome, against the calculus
      double worst = 0, p_sum = 0;
      std::vector<double> branch_p;
      if (hops == 1) {
        const auto want = quantum_detail::act(g::h(), quantum_detail::act(pq::phase_gate(-alpha), psi));
        for (int s1 = 0; s1 < 2; s1++) {
          const auto t = pq::teleport(psi, alpha, s1);
          auto out = t.output;
          if (s1) out = quantum_detail::act(g::x(), out);
          worst = std::max(worst, 1 - quantum_detail::overlap(out, want));
          branch_p.push_back(t.probability), p_sum += t.probability;
        }
      } else {
        const auto want = quantum_detail::act(g::h(), quantum_detail::act(pq::phase_gate(-beta), quantum_detail::act(g::h(), quantum_detail::act(pq::phase_gate(-alpha), psi))));
        for (int s1 = 0; s1 < 2; s1++)
          for (int s2 = 0; s2 < 2; s2++) {
            const auto t = pq::teleport_twice(psi, alpha, beta, s1, s2);
            auto out = t.output;
            if (s2) out = quantum_detail::act(g::x(), out);
            if (s1) out = quantum_detail::act(g::z(), out);
            worst = std::max(worst, 1 - quantum_detail::overlap(out, want));
            branch_p.push_back(t.probability), p_sum += t.probability;
          }
      }
      // ch. 42's formula for one hop, H R_z(α) ψ, against the hop's output with outcome 0, at the run's input and over α
      const auto hop0 = pq::teleport(psi, alpha, 0);
      const double text_fid = quantum_detail::overlap(hop0.output, quantum_detail::act(g::h(), quantum_detail::act(g::rz(alpha), psi)));
      std::vector<double> xs, f_text, f_calc;
      for (int k = 0; k <= 120; k++) {
        const double al = -std::numbers::pi + 2 * std::numbers::pi * k / 120.0;
        const auto t = pq::teleport(psi, al, 0);
        xs.push_back(al);
        f_text.push_back(quantum_detail::overlap(t.output, quantum_detail::act(g::h(), quantum_detail::act(g::rz(al), psi))));
        f_calc.push_back(quantum_detail::overlap(t.output, quantum_detail::act(g::h(), quantum_detail::act(pq::phase_gate(-al), psi))));
      }
      Result r;
      r.summary = std::string(hops == 1 ? "One hop applies" : "Two adaptive hops apply") + " the calculus's gate to the input on every outcome (infidelity " +
                  quantum_detail::text(worst) + "); ch. 42's one-hop formula has fidelity " + quantum_detail::text(text_fid, 4) + " with it.";
      r.values = {value("infidelity", "largest infidelity with the calculus over the outcomes", worst), value("probability", "probability of each branch", branch_p.front()),
                  value("branches", "probabilities summed over the branches", p_sum), value("text_fidelity", "fidelity of H R_z(α)ψ with the hop's output (outcome 0)", text_fid)};
      r.series.push_back(series("fidelity", "the hop's output (outcome 0) against two formulas, over the angle", "α", "rad", xs, "fidelity", "",
                                {"ch. 42: H R_z(α)ψ", "calculus: H P(−α)ψ"}, {f_text, f_calc}));
      Series bars;
      bars.id = "branches", bars.title = "probability of each outcome", bars.kind = "bars";
      for (std::size_t i = 0; i < branch_p.size(); i++) bars.x.push_back(static_cast<double>(i));
      bars.names = {"probability"}, bars.ys = {branch_p}, bars.x_label = "outcome (s₁s₂ as a binary number)", bars.y_label = "p";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch42.hop", "Measuring a cluster qubit at the angle α applies H R_z(α) to its neighbour (the outcome 0)",
                               "Huang 2026, ch. 42", text_fid >= 1 - 1e-9,
                               "fidelity " + quantum_detail::text(text_fid) + " at α = " + quantum_detail::text(alpha) + "; the calculus gives H P(−α)ψ, the sign reversed"));
      const auto pqf = quantum_detail::ch44_per_qubit();
      const double qubits = static_cast<double>(hops + 1);
      oh::Workload& w = r.workload;
      w.duration = a("shot_time");
      w.core_energy = qubits * pqf.chip * w.duration;
      w.delivered_power = qubits * pqf.racks;
      w.samples_out = static_cast<double>(hops), w.bits_out = static_cast<double>(hops);
      w.memory_bits = static_cast<double>(hops);
      // a digital machine applying the same gate: a 2 × 2 complex matrix–vector product a hop, four complex
      // multiply–accumulates of 8 flops; two amplitudes in and out and four matrix entries of 128 bits
      w.digital_operations = 32.0 * static_cast<double>(hops);
      w.digital_memory_bits = 128.0 * 8 * static_cast<double>(hops);
      w.source = "quantum.cluster-hop";
      r.limits = {"ideal states: no noise on the cluster or the measurements", "feed-forward is instantaneous; its latency is inside the declared execution time",
                  "the processor's plant is the superconducting one; a photonic cluster would be booked otherwise"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "quantum.rydberg-mis";
    e.family = "quantum", e.substrate = "Rydberg atoms in optical tweezers", e.title = "Atoms in tweezers seek a maximum independent set";
    e.header = "substrates/quantum/include/physical_computing/quantum/rydberg.hpp";
    e.model = "the analogue Rydberg Hamiltonian under a global drive, every van der Waals pair kept, an adiabatic sweep from |0…0⟩ by Strang splitting "
              "(Jaksch et al. 2000; Ebadi et al. 2021, 2022), with ch. 42's ground-state window and wall-plug law";
    e.about = "Atoms on a grid form a unit-disk graph; a sweep of the detuning under a ramped drive carries them towards the final Hamiltonian's "
              "ground state, and the probability of reading a maximum independent set is the run's success. Ch. 42's window for those ground "
              "states and its comparison with superconducting qubits are tested.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 42", "Ebadi et al. 2022, Science 376, 1209", "Jaksch et al. 2000, Phys. Rev. Lett. 85, 2208"};
    e.task = "a maximum independent set of a unit-disk graph";
    e.profile = "quantum.rydberg-tweezers";
    e.rule = "success";
    e.params = {
        {"rows", "rows of atoms", "", 3, 2, 4, true, false, ""},
        {"cols", "columns of atoms", "", 3, 2, 3, true, false, "at most 12 atoms closed, 7 with noise"},
        {"spacing", "spacing a", "µm", 6.0, 4.0, 10.0, false, false, ""},
        {"radius", "unit-disk radius", "a", 7.0 / 6.0, 1.0, 1.6, false, false, "edges between atoms at most this far apart"},
        {"rabi", "peak Rabi frequency Ω/2π", "MHz", 4.0, 1.0, 10.0, false, false, ""},
        {"detuning_start", "detuning at the start Δ₀/2π", "MHz", -16.0, -30.0, 0.0, false, false, ""},
        {"detuning_end", "detuning at the end Δ_f/2π", "MHz", 12.0, 0.5, 30.0, false, false, ""},
        {"duration", "sweep time T", "µs", 1.6, 0.1, 6.4, false, true, "the drive ramps over a tenth of it at each end"},
        {"decay", "decay of |r⟩ γ₁", "1/s", 0.0, 0.0, 1e6, false, false, "noise needs at most 7 atoms"},
        {"dephasing", "dephasing γ_φ", "1/s", 0.0, 0.0, 1e6, false, false, "noise needs at most 7 atoms"},
    };
    e.run = [](const Args& a) {
      const double MHz = 2 * std::numbers::pi * 1e6, um = 1e-6, us = 1e-6;
      const std::size_t rows = a.count("rows"), cols = a.count("cols");
      const double sp = a("spacing") * um;
      std::vector<ps::Atom> atoms;
      for (std::size_t i = 0; i < rows; i++)
        for (std::size_t j = 0; j < cols; j++) atoms.push_back({static_cast<double>(j) * sp, static_cast<double>(i) * sp});
      const bool noisy = a("decay") > 0 || a("dephasing") > 0;
      if (noisy && atoms.size() > 7) throw std::invalid_argument("with noise the array holds at most 7 atoms (density matrices of order 128)");
      pq::RydbergArray arr({atoms, pq::rubidium_70s_c6, a("decay"), a("dephasing"), noisy ? 2e-9 : 1e-9, 1});
      const auto g = pq::unit_disk_graph(atoms, a("radius") * sp);
      const double T = a("duration") * us, df = a("detuning_end") * MHz;
      const pq::Sweep sweep{a("rabi") * MHz, a("detuning_start") * MHz, df, T, 0.1 * T};
      const auto o = arr.sweep(sweep, g);
      const auto win = pq::mis_window(g, pq::rubidium_70s_c6);
      const auto ground = pq::ground_states(arr.interaction(), df);
      bool all_maximum = !ground.empty();
      for (std::size_t b : ground) all_maximum = all_maximum && pq::independent(g, b) && static_cast<std::size_t>(std::popcount(b)) == win.alpha;
      // the window in the bulk of a 41 × 41 grid at the run's radius (in units of a, C₆ = 1): ch. 42's margin
      std::vector<ps::Atom> big;
      for (int i = 0; i < 41; i++)
        for (int j = 0; j < 41; j++) big.push_back({static_cast<double>(j), static_cast<double>(i)});
      double longest = 0;
      for (int m = 0; m <= 2; m++)
        for (int k = 0; k <= 2; k++)
          if ((m || k) && std::hypot(m, k) <= a("radius")) longest = std::max(longest, std::hypot(m, k));
      const double bulk_ratio = std::pow(longest, -6) / pq::tail_energy(big, a("radius"), 1.0);
      const pq::TweezerPower f;
      const std::size_t N = atoms.size();
      const auto cross = ::physical_computing::computer::crossover({f.base, f.marginal()}, {0, 25});
      // the probability of reading k atoms excited, from the sweep's distribution
      std::vector<double> ks(N + 1), pk(N + 1, 0.0);
      for (std::size_t k = 0; k <= N; k++) ks[k] = static_cast<double>(k);
      for (std::size_t b = 0; b < o.probabilities.size(); b++) pk[static_cast<std::size_t>(std::popcount(b))] += o.probabilities[b];
      Result r;
      r.summary = "The sweep reads a maximum independent set (α = " + std::to_string(win.alpha) + ") with probability " + quantum_detail::text(o.maximum, 4) + ".";
      r.values = {value("success", "probability of a maximum independent set", o.maximum), value("maximal", "probability of a maximal independent set", o.maximal),
                  value("independent", "probability of any independent set", o.independent), value("mean_size", "mean atoms excited", o.mean_size),
                  value("alpha", "independence number α(G)", static_cast<double>(win.alpha)),
                  value("tail", "ε_tail/2π", win.tail / MHz, "MHz"), value("edge", "C₆/R_edge⁶ /2π", win.edge / MHz, "MHz"),
                  value("power", "the apparatus's wall-plug power, ch. 42's law", f.power(N), "W")};
      Series s = series("sizes", "atoms read excited at the end", "atoms excited", "", ks, "probability", "", {"P(k)"}, {pk});
      s.kind = "bars";
      r.series.push_back(s);
      std::vector<double> tt, om, de;
      for (int k = 0; k <= 200; k++) {
        const double t = T * k / 200.0;
        tt.push_back(t / us), om.push_back(sweep.rabi_at(t) / MHz), de.push_back(sweep.detuning_at(t) / MHz);
      }
      r.series.push_back(series("schedule", "the sweep: drive and detuning", "time", "µs", tt, "/2π", "MHz", {"Ω", "Δ"}, {om, de}));
      Field fl;
      fl.id = "populations", fl.title = "Rydberg population of each atom at the end", fl.rows = rows, fl.cols = cols, fl.values = arr.read();
      r.fields.push_back(fl);
      const bool cond = win.maximum_guaranteed(df);
      if (cond)
        r.claims.push_back(claim("ch42.window", "When ε_tail < Δ < C₆/R_edge⁶ and ½α ε_tail < Δ, every ground state of the final Hamiltonian is a maximum independent set",
                                 "Huang 2026, ch. 42, Theorem \"Exact ground-state reduction of unit-disk MIS\"", all_maximum,
                                 std::to_string(ground.size()) + " ground states at Δ_f, all maximum: " + (all_maximum ? "yes" : "no")));
      else
        r.claims.push_back(undecided("ch42.window", "When ε_tail < Δ < C₆/R_edge⁶ and ½α ε_tail < Δ, every ground state of the final Hamiltonian is a maximum independent set",
                                     "Huang 2026, ch. 42, Theorem \"Exact ground-state reduction of unit-disk MIS\"",
                                     "Δ_f/2π = " + quantum_detail::text(df / MHz) + " MHz lies outside the theorem's conditions (ε_tail/2π " + quantum_detail::text(win.tail / MHz) +
                                         ", ½α ε_tail/2π " + quantum_detail::text(0.5 * win.alpha * win.tail / MHz) + ", C₆/R_edge⁶/2π " + quantum_detail::text(win.edge / MHz) +
                                         " MHz); the ground states are maximum sets all the same: " + (all_maximum ? "yes" : "no")));
      r.claims.push_back(claim("ch42.margin", "In the bulk of a square lattice the window's edge C₆/R_edge⁶ exceeds the van der Waals tail by a margin of 8",
                               "Huang 2026, ch. 42", bulk_ratio >= 8 * (1 - 0.05),
                               "C₆/R_edge⁶ over ε_tail at the centre of a 41 × 41 grid at the run's radius " + quantum_detail::text(a("radius")) + " a: " +
                                   quantum_detail::text(bulk_ratio) + " (taken to hold from 7.6); the text's 8 is the ratio to one diagonal pair"));
      r.claims.push_back(claim("ch42.advantage", "Neutral atoms in tweezers draw less wall-plug power than superconducting qubits at 25 W a qubit",
                               "Huang 2026, ch. 42, eq. p_ryd and Part 1 of its proof", f.power(N) < 25.0 * static_cast<double>(N),
                               quantum_detail::text(f.power(N)) + " W against " + quantum_detail::text(25.0 * static_cast<double>(N)) + " W at " + std::to_string(N) +
                                   " atoms; the crossover lies at " + quantum_detail::text(cross.threshold) + " atoms"));
      oh::Workload& w = r.workload;
      w.duration = 1.0 / f.repetition;  // a shot: loading, sweep and imaging, at ch. 42's worked 5 Hz
      w.success = o.maximum > 0 ? o.maximum : -1;
      w.delivered_power = static_cast<double>(N) * f.optical_per_tweezer;  // the trapping light, at ch. 42's worked 2 mW a tweezer
      w.samples_out = static_cast<double>(N), w.bits_out = static_cast<double>(N);  // one image reads every atom
      w.memory_bits = static_cast<double>(N);
      // the direct algorithm: the 2^N subsets enumerated, each checked against N neighbour masks
      w.digital_operations = static_cast<double>(N) * std::pow(2.0, static_cast<double>(N));
      w.digital_memory_bits = 64.0 * static_cast<double>(N);
      w.source = "quantum.rydberg-mis";
      r.limits = {"two-level atoms at fixed places, a global uniform drive, perfect readout; probabilities exact, not from shots",
                  "the Rydberg excitation lasers are outside ch. 42's law: the core is not computed",
                  "the lasers' chillers and the rubidium dispenser are not declared"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "quantum.fault-tolerant";
    e.family = "quantum", e.substrate = "fault-tolerant superconducting machine (surface code)", e.title = "A fault-tolerant run and its plant";
    e.header = "substrates/quantum/include/physical_computing/quantum/cryogenics.hpp";
    e.model = "2d² physical qubits a logical qubit and p_L(d) = A(p/p_th)^{(d+1)/2} a cycle (Fowler et al. 2012; ch. 45's A = 0.1, p_th = 10⁻²), suite EC7's "
              "declared runs, and ch. 44's module of 1,000 qubits in a five-stage dilution refrigerator lifted at declared fractions of Carnot";
    e.about = "One of EC7's catalysis runs is placed on the surface code at a chosen distance and physical error: its physical qubits, the "
              "logical failures it expects, and the least distance a target needs. Its energy is booked with ch. 44's module per physical "
              "qubit-second, so that the plant's figures enter as the table states them.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 42, 44 and 45, suite EC7", "Fowler et al. 2012, Phys. Rev. A 86, 032324"};
    e.task = "a fault-tolerant quantum chemistry run (declared)";
    e.profile = "quantum.fault-tolerant-module";
    e.rule = "success";
    e.params = {
        {"run", "EC7 run (0 FeMoco, 1 Ru CO₂, 2 Li electrolyte)", "", 0, 0, 2, true, false, "logical qubits, T gates and runtime as EC7 declares them"},
        {"physical_error", "physical error p a cycle", "", 1e-3, 1e-4, 5e-3, false, true, "below the threshold 10⁻²"},
        {"distance", "code distance d", "", 27, 3, 61, true, false, "EC7's 27"},
        {"cycle", "code cycle τ_cyc", "s", 1e-6, 1e-7, 1e-5, false, true, "the check's 1 µs"},
        {"target", "failure probability the least distance aims at", "", 0.5, 0.01, 0.9, false, true, "EC7's text requires at most 0.5"},
    };
    e.run = [](const Args& a) {
      const auto runs = pq::ec7_catalysis();
      pq::FaultTolerantRun run = runs.at(a.count("run"));
      run.distance = a.count("distance");
      const pq::SurfaceCode code{a("physical_error"), 1e-2, 0.1};
      const double cycle = a("cycle");
      const double failures = run.expected_failures(code, cycle);
      const std::size_t least = code.least_distance_for(run.qubit_cycles(cycle), a("target"));
      pq::FaultTolerantRun at27 = run;
      at27.distance = 27;
      const double failures27 = at27.expected_failures(code, cycle);
      // ch. 45's roadmap: the least distance for p_L ≤ 10⁻¹⁵ at the three physical errors it names
      const std::size_t d_run = code.least_distance(1e-15);
      double text_d = -1;
      for (const auto& [pp, dd] : {std::pair{1e-4, 15.0}, std::pair{1e-3, 27.0}, std::pair{3e-3, 55.0}})
        if (std::fabs(code.physical_error - pp) <= 1e-9 * pp) text_d = dd;
      const auto pqf = quantum_detail::ch44_per_qubit();
      const auto module = pq::ch44_module();
      std::vector<double> ds, pl, need;
      for (std::size_t d = 3; d <= 61; d += 2) {
        ds.push_back(static_cast<double>(d)), pl.push_back(code.logical_error(d)), need.push_back(a("target") / run.qubit_cycles(cycle));
      }
      Result r;
      r.summary = run.name + " at d = " + std::to_string(run.distance) + ": " + quantum_detail::text(run.physical_qubits()) + " physical qubits expect " +
                  quantum_detail::text(failures) + " logical failures; the least distance for " + quantum_detail::text(a("target")) + " is " + std::to_string(least) + ".";
      r.values = {value("physical_qubits", "physical qubits", run.physical_qubits()), value("logical_error", "logical error a cycle", code.logical_error(run.distance)),
                  value("qubit_cycles", "logical qubit-cycles", run.qubit_cycles(cycle)), value("failures", "expected logical failures", failures),
                  value("least_distance", "least odd distance for the target", static_cast<double>(least)),
                  value("energy_ec7", "energy at EC7's 25 W a qubit", run.energy(), "J"), value("t_gate", "energy a T gate at 25 W a qubit", run.energy_per_t_gate(), "J"),
                  value("per_qubit", "ch. 44's module per physical qubit at the wall", pqf.wall, "W"),
                  value("carnot", "the module's Carnot floor per qubit", module.plant().carnot_power() / pqf.qubits, "W")};
      Series s = series("logical", "logical error a cycle against the distance, and what the target allows", "d", "", ds, "per cycle", "",
                        {"p_L(d)", "target / qubit-cycles"}, {pl, need});
      s.log_y = true;
      r.series.push_back(s);
      Series bars;
      bars.id = "module", bars.title = "ch. 44's module per physical qubit: plant, racks, decoders, chip", bars.kind = "bars";
      bars.x = {0, 1, 2, 3}, bars.names = {"W a qubit (before PUE)"}, bars.ys = {{pqf.plant, pqf.racks, pqf.decoders, pqf.chip}};
      bars.x_label = "plant · racks · decoders · chip", bars.y_label = "power", bars.y_unit = "W";
      r.series.push_back(bars);
      r.claims.push_back(claim("ec7.distance", "At d = 27 the run's expected logical failures are at most 0.5",
                               "Huang 2026, suite EC7 (run_ec7_quantum_cryo), ch. 45", failures27 <= 0.5,
                               run.name + ": " + quantum_detail::text(failures27) + " at d = 27, p = " + quantum_detail::text(code.physical_error) + ", τ_cyc = " + quantum_detail::text(cycle) + " s"));
      const std::string roadmap = "For p_L ≤ 10⁻¹⁵ the least distance is 15 at p = 10⁻⁴, 27 at p = 10⁻³ and 55 at p = 3 × 10⁻³";
      if (text_d > 0)
        r.claims.push_back(claim("ch45.roadmap", roadmap, "Huang 2026, ch. 45", static_cast<double>(d_run) == text_d,
                                 "at p = " + quantum_detail::text(code.physical_error) + " the least odd distance is " + std::to_string(d_run) + " against the text's " + quantum_detail::text(text_d)));
      else
        r.claims.push_back(undecided("ch45.roadmap", roadmap, "Huang 2026, ch. 45",
                                     "the run's p = " + quantum_detail::text(code.physical_error) + " is none of the text's three (least distance " + std::to_string(d_run) + ")"));
      r.claims.push_back(claim("ch44.per-qubit", "A superconducting physical qubit draws about 25 W at the wall, its plant included", "Huang 2026, ch. 44, Proposition \"Full-stack wall-plug scaling law\"",
                               std::fabs(pqf.wall - 25.0) <= 0.5, "the module's table gives " + quantum_detail::text(pqf.wall) + " W a qubit"));
      // the workload of one run, per physical qubit-second: the profile's powers are ch. 44's per physical qubit
      oh::Workload& w = r.workload;
      w.duration = run.physical_qubits() * run.runtime;
      w.core_energy = pqf.chip * w.duration;  // the qubits' own dissipation, ch. 44's 1 nW a qubit
      w.success = failures < 1 ? 1 - failures : -1;  // the union bound; a failed run is taken to be recognised and repeated
      w.samples_out = 0.5 * run.physical_qubits() * run.runtime / cycle;  // half the qubits are measured ancillas, every cycle
      w.bits_out = w.samples_out;
      w.source = "quantum.fault-tolerant, run " + std::to_string(a.count("run"));
      r.limits = {"the workload's duration is the run's physical qubit-seconds, since the profile's powers are per physical qubit (the account holds one device of fixed size)",
                  "the cooling stage is one cold stage at 15 mK whose fraction of Carnot reproduces the whole plant's 13.0 W a qubit; its floor counts the mixing chamber's load alone",
                  "the surface-code law is a heuristic fit, not a decoder's simulation; runtimes are declared, not compiled",
                  "success is the union bound 1 − expected failures; no digital baseline is declared for these runs"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
