// The photonics family's experiments (substrates/photonics/; ADR 0223). The reference adapter: every family's follows it.
//
//   photonics.delay-reservoir   Ikeda's electro-optic delay loop on NARMA10, beside its linear twin and a delay line
//                               (tyche::learning::compare); the workload of one symbol: N slots read and written, the
//                               laser's optical power delivered into the loop, the symbol's time.
//   photonics.mesh              a mesh of Mach–Zehnder interferometers computing a random matrix–vector product, with
//                               loss, phase quantisation, crosstalk and fabrication error; the fidelity, the heaters'
//                               holding power and the light the outputs' bits need.
//
// Appended for ADR 0223, the family's other headers:
//   photonics.coherent-ising       coherent_ising.hpp: a Sherrington–Kirkpatrick instance posed to the machine, success
//                                  against enumeration and single-flip descent; ch. 31's threshold and CAC theorem.
//   photonics.kerr-comb            kerr_comb.hpp: a soliton's comb, its lines, conversion and shot-limited bits; ch. 31's
//                                  detuning ceiling and its count of precise lines.
//   photonics.correlator-coherent  diffractive.hpp: EC5's plume classification in a coherent 4f correlator, noise-free and
//                                  counted, against EC5's digital score.
//   photonics.correlator-ambient   diffractive.hpp: the same task in the scene's own light by balanced pairs of passive
//                                  kernels; ch. 32's drift cancellation. It decides by tests/check_diffractive.cpp's
//                                  tournament over the pairs' margins, copied into the run: the header holds no such rule.
//   photonics.diffractive-network  diffractive.hpp: the rank of a network of phase masks against ch. 32's dimensions.
//   photonics.conversion-wall      conversion_wall.hpp: ch. 33's converters around an N × N product, its lossy window,
//                                  reuse and shot-noise floor.
//   photonics.pre-adc              conversion_wall.hpp: ch. 34's passive compression before the converters, EC5's frames.
//
// The adapter computes nothing of its own: the runs are the domain's, the readout tyche's, the floors physis's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/photonics/delay_reservoir.hpp>
#include <physical_computing/photonics/mesh.hpp>
#include <physical_computing/photonics/coherent_ising.hpp>
#include <physical_computing/photonics/conversion_wall.hpp>
#include <physical_computing/photonics/diffractive.hpp>
#include <physical_computing/photonics/kerr_comb.hpp>

#include <calx/random/stream.hpp>
#include <tyche/learning/readout.hpp>
#include <physis/optics/detection.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <future>
#include <limits>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace science::physical_computing {

namespace photonics_detail {

inline std::vector<double> uniform_input(std::size_t n, double lo, double hi, std::uint64_t seed) {
  calx::random::Stream z(seed, 31, 0, 0);
  std::vector<double> u(n);
  for (auto& v : u) v = lo + (hi - lo) * z.uniform();
  return u;
}

}  // namespace photonics_detail

inline void add_photonics(Catalogue& c) {
  namespace ph = ::physical_computing::photonics;
  namespace tl = ::tyche::learning;
  namespace po = ::physis::optics;

  {
    Experiment e;
    e.id = "photonics.delay-reservoir";
    e.family = "photonics", e.substrate = "electro-optic delay reservoir", e.title = "A delay loop learns NARMA10";
    e.header = "substrates/photonics/include/physical_computing/photonics/delay_reservoir.hpp";
    e.model = "Ikeda's delay equation with a time-multiplexed input mask (Ikeda 1979; Appeltant et al. 2011; Larger et al. 2012), integrated by physis::dynamics::DelayIntegrator";
    e.about = "One nonlinear node and a fibre delay hold N virtual nodes. Its states are read by a linear readout trained on "
              "NARMA10, and the same readout is trained on the loop's linear twin and on a delay line of N taps: the loop "
              "computes only if it beats both.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 31", "Appeltant et al. 2011, Nat. Commun. 2, 468", "Larger et al. 2012, Opt. Express 20, 3241"};
    e.task = "NARMA10, one step ahead";
    e.profile = "photonics.delay-reservoir";
    e.rule = "none";
    e.params = {
        {"nodes", "virtual nodes N", "", 50, 5, 200, true, false, "the slots of one input symbol"},
        {"beta", "loop gain β", "", 0.7, 0.1, 1.2, false, false, "above about 1 the loop oscillates"},
        {"phase", "operating phase", "rad", std::numbers::pi / 4, 0.0, std::numbers::pi / 2, false, false, "x* + Φ₀, where the loop rests"},
        {"gamma", "input scaling γ", "", 0.5, 0.05, 3.0, false, false, ""},
        {"theta", "slot θ", "τ_L", 1.0, 0.1, 4.0, false, false, "the slot in units of the filter's time"},
        {"samples", "symbols", "", 2400, 800, 6000, true, false, "the first 200 wash out; three quarters of the rest train"},
        {"noise", "detection noise", "", 0.0, 0.0, 0.05, false, false, "standard deviation added to each sample"},
        {"tau_l", "filter time τ_L", "s", 100e-9, 1e-9, 1e-6, false, true, "declared; turns the loop's time into seconds"},
        {"laser_power", "laser optical power", "W", 10e-3, 1e-4, 0.1, false, true, "declared"},
        {"seed", "seed", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      ph::DelayLoop p;
      p.nodes = a.count("nodes"), p.beta = a("beta"), p.gamma = a("gamma"), p.theta = a("theta"), p.steps_per_slot = 4;
      p.phi0 = a("phase") - a("beta") * std::pow(std::sin(a("phase")), 2);  // the bias that gives that operating phase
      p.detection_noise = a("noise");
      ph::DelayDevice dev;
      dev.tau_l = a("tau_l"), dev.laser_power = a("laser_power");
      ph::DelayLoop q = p;
      q.linear = true;
      const std::uint64_t seed = a.count("seed");
      ph::DelayReservoir sys(p, dev, seed), twin(q, dev, seed);
      const std::size_t rows = a.count("samples");
      const auto u = photonics_detail::uniform_input(rows, 0, 0.5, 5 + seed);
      const auto target = tl::narma(u, 10);
      const tl::Split split{200, 200 + (rows - 200) * 3 / 4};
      const auto X = sys.run(u), Xt = twin.run(u);
      const auto cmp = tl::compare(X, Xt, u, target.y, split, p.nodes);
      const auto fit = tl::fit_readout(X, target.y, split.washout, split.train_end);
      const auto yhat = tl::apply_readout(fit, X);

      Result r;
      r.summary = cmp.system_wins() ? "The loop beats its linear twin and the delay line on NARMA10."
                                    : "A baseline does as well as the loop or better: on NARMA10 the loop does not compute beyond them.";
      r.values = {value("nrmse", "NRMSE of the loop", cmp.system), value("twin", "NRMSE of the linear twin", cmp.linear_twin),
                  value("line", "NRMSE of a delay line of N taps", cmp.delay_line), value("gain", "best baseline / loop", cmp.gain()),
                  value("slope", "loop slope κ at rest", sys.slope()), value("symbol", "symbol time", sys.symbol_time() * dev.tau_l, "s"),
                  value("energy", "the simulator's own energy per symbol", sys.energy_per_symbol(), "J", "laser, amplifier and conversion, as delay_reservoir.hpp declares them")};
      std::vector<double> t, y1, y2;
      const std::size_t from = split.train_end, to = std::min(rows, from + 300);
      for (std::size_t n = from; n < to; n++) t.push_back(static_cast<double>(n)), y1.push_back(target.y[n]), y2.push_back(yhat[n]);
      r.series.push_back(series("narma", "NARMA10 held out: the target and the loop's readout", "symbol", "", t, "y", "", {"target", "loop"}, {y1, y2}));
      std::vector<double> slots, state;
      for (std::size_t k = 0; k < p.nodes * 4 && k < X.cols * 4; k++) slots.push_back(static_cast<double>(k)), state.push_back(X(split.train_end + k / p.nodes, k % p.nodes));
      r.series.push_back(series("state", "the virtual nodes over four symbols", "slot", "", slots, "x", "rad", {"x"}, {state}));
      Series bars;
      bars.id = "errors", bars.title = "held-out error: the loop against its baselines", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"NRMSE"}, bars.ys = {{cmp.system, cmp.linear_twin, cmp.delay_line}};
      bars.x_label = "loop · linear twin · delay line", bars.y_label = "NRMSE";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch31.narma", "A delay reservoir solves NARMA10 better than a linear system of the same size",
                               "Huang 2026, ch. 31", cmp.system_wins(),
                               "loop " + Json::number_text(cmp.system) + ", linear twin " + Json::number_text(cmp.linear_twin) + ", delay line " + Json::number_text(cmp.delay_line)));
      // the workload of one symbol
      oh::Workload& w = r.workload;
      w.duration = sys.symbol_time() * dev.tau_l;
      w.samples_in = static_cast<double>(p.nodes);   // the masked input written slot by slot
      w.samples_out = static_cast<double>(p.nodes);  // each virtual node read once
      w.bits_in = 8.0 * static_cast<double>(p.nodes);
      w.bits_out = 8.0 * static_cast<double>(p.nodes);
      // the core: the light in the loop over a symbol (the laser's wall-plug losses are the drive's, by the profile's
      // core_efficiency); the drive: the RF amplifier and photoreceiver that close the loop
      w.core_energy = dev.laser_power * w.duration;
      w.delivered_power = dev.amplifier_power;
      w.run_error = cmp.system;
      w.memory_bits = 32.0 * static_cast<double>(p.nodes);  // the readout's weights read once a symbol
      // a digital machine computing the same reservoir: N delayed-state updates (a sin² and a few flops) and the readout's N MACs
      w.digital_operations = 12.0 * static_cast<double>(p.nodes);
      w.digital_memory_bits = 2 * 32.0 * static_cast<double>(p.nodes);
      w.source = "photonics.delay-reservoir, seed " + std::to_string(seed);
      r.limits = {"one scalar node; no dispersion, polarisation or back-reflection", "the readout's multiply–accumulates run on a digital machine and are booked at memory and verification, not at the core"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "photonics.mesh";
    e.family = "photonics", e.substrate = "Mach–Zehnder mesh", e.title = "An interferometer mesh multiplies a matrix";
    e.header = "substrates/photonics/include/physical_computing/photonics/mesh.hpp";
    e.model = "Clements's rectangle of thermo-optic Mach–Zehnder interferometers, a general matrix by its singular value decomposition (Clements et al. 2016; Miller 2013; Shen et al. 2017), on physis::optics";
    e.about = "A random N × N matrix is set on two meshes and a column of attenuators. Loss, phase quantisation, thermal "
              "crosstalk and fabrication error lower the fidelity; the heaters' holding power and the light the outputs' "
              "bits need are what a product costs at the core.";
    e.sources = {"Huang 2026, ch. 30 and 33", "Clements et al. 2016, Optica 3, 1460", "Shen et al. 2017, Nat. Photon. 11, 441"};
    e.task = "a matrix–vector product";
    e.profile = "photonics.mesh";
    e.rule = "none";  // the matrix's error is systematic: repeating a product does not average it away
    e.params = {
        {"modes", "modes N", "", 8, 2, 32, true, false, ""},
        {"bits", "effective bits at each output", "bit", 6, 2, 12, false, false, "sets the light the shot noise needs"},
        {"phase_bits", "phase DAC bits (0: continuous)", "bit", 0, 0, 14, true, false, ""},
        {"crosstalk", "thermal crosstalk κ", "", 0.0, 0.0, 0.2, false, false, ""},
        {"compensate", "compensate crosstalk (0/1)", "", 0, 0, 1, true, false, ""},
        {"splitter_error", "splitter error (sd)", "rad", 0.0, 0.0, 0.1, false, false, "drawn at fabrication"},
        {"phase_error", "phase error (sd)", "rad", 0.0, 0.0, 0.1, false, false, "drawn at fabrication"},
        {"loss", "insertion loss (0/1)", "", 1, 0, 1, true, false, "0.1 dB per interferometer"},
        {"p_pi", "heater power per π", "W", 10e-3, 1e-4, 50e-3, false, true, "declared, ch. 30's 10–25 mW"},
        {"symbol_rate", "products per second", "1/s", 10e9, 1e6, 1e11, false, true, "declared"},
        {"seed", "seed", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      const std::size_t n = a.count("modes");
      const std::uint64_t seed = a.count("seed");
      calx::random::Stream z(seed, 33, 0, 0);
      po::ComplexMatrix A(n, n);
      for (auto& v : A.a) v = po::Complex(z.normal(), z.normal()) / std::sqrt(2.0 * static_cast<double>(n));
      ph::MeshDevice dev;
      dev.p_pi = a("p_pi"), dev.symbol_rate = a("symbol_rate");
      ph::MeshNonidealities non;
      non.loss = a.count("loss") == 1, non.phase_bits = static_cast<int>(a.count("phase_bits")), non.crosstalk = a("crosstalk");
      non.compensate_crosstalk = a.count("compensate") == 1, non.splitter_error = a("splitter_error"), non.phase_error = a("phase_error");
      ph::InterferometerMesh mesh(A, dev, non);
      mesh.reset(seed);
      const double fid = mesh.fidelity();
      const double bits = a("bits");
      // the fidelity against the phase bits, everything else as set
      std::vector<double> xb, yb;
      for (int b = 3; b <= 12; b++) {
        ph::MeshNonidealities m = non;
        m.phase_bits = b;
        ph::InterferometerMesh mb(A, dev, m);
        mb.reset(seed);
        xb.push_back(b), yb.push_back(1 - mb.fidelity());
      }
      Result r;
      r.summary = "Fidelity " + Json::number_text(std::round(fid * 1e4) / 1e4) + " for " + std::to_string(mesh.interferometers()) + " interferometers in a depth of " + std::to_string(mesh.depth()) + ".";
      r.values = {value("fidelity", "fidelity of the realised matrix", fid), value("interferometers", "interferometers", static_cast<double>(mesh.interferometers())),
                  value("depth", "optical depth", static_cast<double>(mesh.depth())), value("holding", "heaters' holding power", mesh.holding_power(), "W"),
                  value("transmission", "transmission for an isotropic input", mesh.matrix_transmission()),
                  value("optical", "wall-plug optical energy per product", mesh.optical_energy_per_product(bits), "J", "shot-limited, at the laser's efficiency"),
                  value("holding_energy", "holding energy per product", mesh.holding_energy_per_product(), "J")};
      Series s = series("phase-bits", "infidelity against the phase converter's bits", "phase bits", "bit", xb, "1 − fidelity", "", {"1 − F"}, {yb});
      s.log_y = true;
      r.series.push_back(s);
      Field f;
      f.id = "realised", f.title = "|realised − target|, entry by entry", f.rows = n, f.cols = n;
      const auto R = mesh.realised();
      for (std::size_t i = 0; i < n * n; i++) f.values.push_back(std::abs(R.a[i] - A.a[i]));
      r.fields.push_back(f);
      r.claims.push_back(claim("ch30.heaters", "Holding the phases with thermo-optic heaters costs more than the light a product needs",
                               "Huang 2026, ch. 30", mesh.holding_energy_per_product() > mesh.optical_energy_per_product(bits),
                               "holding " + Json::number_text(mesh.holding_energy_per_product()) + " J against light " + Json::number_text(mesh.optical_energy_per_product(bits)) + " J per product"));
      oh::Workload& w = r.workload;
      w.duration = 1.0 / dev.symbol_rate;
      // the core: the light the outputs' bits need, launched into the mesh (the laser's wall-plug losses are the
      // drive's, by the profile's core_efficiency); the drive: the heaters that hold the phases
      w.core_energy = mesh.optical_energy_per_product(bits) * dev.laser_efficiency;
      w.delivered_power = mesh.holding_power();
      w.samples_in = static_cast<double>(n), w.samples_out = static_cast<double>(n);
      w.bits_in = bits * static_cast<double>(n), w.bits_out = bits * static_cast<double>(n);
      w.run_error = 1 - fid;
      w.digital_operations = 8.0 * static_cast<double>(n * n);  // a complex multiply–accumulate is four real multiplies and four adds
      w.digital_memory_bits = 64.0 * static_cast<double>(n * n);
      w.memory_bits = 2 * bits * static_cast<double>(n);
      w.source = "photonics.mesh, seed " + std::to_string(seed);
      r.limits = {"one wavelength; the heaters' thermal time constant is not modelled", "the matrix is held fixed: reprogramming is not booked"};
      return r;
    };
    c.add(std::move(e));
  }
  // ---- appended for ADR 0223: the rest of the family's headers ----

  {
    Experiment e;
    e.id = "photonics.coherent-ising";
    e.family = "photonics", e.substrate = "coherent Ising machine (measurement feedback)", e.title = "Pulses of light seek an Ising ground state";
    e.header = "substrates/photonics/include/physical_computing/photonics/coherent_ising.hpp";
    e.model = "the canonical amplitude equations of degenerate optical parametric oscillators with measurement feedback (Wang et al. 2013; McMahon et "
              "al. 2016), chaotic amplitude control switchable (Leleu et al. 2019), by Euler–Maruyama; exhaustive enumeration and single-flip descent "
              "as references";
    e.about = "A Sherrington–Kirkpatrick instance of ±1 couplings is posed to the machine: its pump ramps through the threshold 1 − ξλ_max and "
              "the oscillators' signs, read at the end, are a spin state. Over keyed runs the share that reach a ground state (found by "
              "enumeration) is its success, beside single-flip descent from random starts. Ch. 31's threshold and its theorem on the fixed "
              "points of chaotic amplitude control are tested on the instance.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 31", "McMahon et al. 2016, Science 354, 614", "Leleu et al. 2019, Phys. Rev. Lett. 122, 040607"};
    e.task = "an Ising ground state (Sherrington–Kirkpatrick)";
    e.profile = "photonics.cim-fibre";
    e.baseline = "digital.int8-45nm";
    e.rule = "success";
    e.params = {
        {"spins", "spins N", "", 12, 4, 20, true, false, "enumeration covers 2^N states"},
        {"instance", "seed of the couplings", "", 3, 0, 1000, true, false, "the check's instance is 3"},
        {"xi", "feedback coupling ξ", "", 0.1, 0.02, 0.4, false, false, ""},
        {"cac", "chaotic amplitude control", "", 0, 0, 1, true, false, "1: a fixed pump of 0.9 with CAC (the check's)"},
        {"p_end", "pump at the ramp's end", "", 1.5, 1.0, 3.0, false, false, "in units of the oscillation threshold of one oscillator"},
        {"noise", "quantum noise D", "", 1e-4, 1e-6, 1e-2, false, true, "∝ 1/N_sat"},
        {"duration", "run time", "decay times", 50, 10, 200, false, false, "one round trip is 0.01"},
        {"runs", "keyed runs", "", 100, 10, 200, true, false, "and as many descents from random starts"},
        {"pump_power", "optical pump power", "W", 1.0, 0.5, 2.0, false, false, "declared within ch. 31's 0.5–2 W"},
        {"seed", "seed of the first run", "", 1000, 0, 1000000, true, false, "runs take seed, seed + 1, …"},
    };
    e.run = [](const Args& a) {
      const std::size_t n = a.count("spins");
      calx::linalg::Matrix J(n);
      {
        calx::random::Stream z(a.count("instance"), 77, 0, 0);  // the check's instance
        for (std::size_t i = 0; i < n; i++)
          for (std::size_t j = i + 1; j < n; j++) J(i, j) = J(j, i) = z.uniform() < 0.5 ? -1.0 : 1.0;
      }
      const auto g = ph::brute_force(J);
      ph::CimParameters p;
      p.xi = a("xi"), p.p_end = a("p_end"), p.noise = a("noise"), p.duration = a("duration");
      if (a.count("cac") == 1) p.cac = true, p.p_start = 0.9, p.cac_target = 1.0;
      ph::CimDevice dev;
      dev.pump_power = a("pump_power");
      const ph::CoherentIsingMachine m(J, {}, p, dev);
      const std::size_t runs = a.count("runs");
      const std::uint64_t seed = a.count("seed");
      double success = 0, gap = 0;
      std::size_t trips = 0;
      ph::CimRun last;
      for (std::size_t r = 0; r < runs; r++) {
        last = m.run(seed + r);
        if (last.energy <= g.energy + 1e-9) success += 1.0 / static_cast<double>(runs);
        gap += (last.energy - g.energy) / static_cast<double>(runs), trips = last.round_trips;
      }
      double descent = 0, sweeps = 0;
      {
        calx::random::Stream z(9, 78, 0, 0);  // the check's starts
        for (std::size_t r = 0; r < runs; r++) {
          ph::Spins s(n);
          for (auto& v : s) v = z.uniform() < 0.5 ? -1 : 1;
          sweeps += static_cast<double>(ph::greedy_descent(J, {}, s)) / static_cast<double>(runs);
          if (ph::ising_energy(J, {}, s) <= g.energy + 1e-9) descent += 1.0 / static_cast<double>(runs);
        }
      }
      const double up = m.vacuum_growth_rate(m.threshold() + 0.01, 1000, 1), down = m.vacuum_growth_rate(m.threshold() - 0.01, 1000, 1);
      // ch. 31's theorem on CAC: e_i > 0 for all i exactly at the strict local minima, every state of the instance
      ph::CimParameters pc = p;
      pc.cac = true, pc.p_start = 0.9, pc.cac_target = 1.0;
      const ph::CoherentIsingMachine mc(J, {}, pc, dev);
      std::size_t wrong = 0, minima = 0;
      for (std::uint64_t k = 0; k < (std::uint64_t{1} << n); k++) {
        ph::Spins sig(n);
        for (std::size_t i = 0; i < n; i++) sig[i] = (k >> i) & 1 ? 1 : -1;
        const auto ev = mc.cac_fixed_point(sig);
        bool positive = true;
        for (double v : ev) positive = positive && v > 0;
        const bool minimum = ph::strict_local_minimum(J, {}, sig);
        minima += minimum, wrong += positive != minimum;
      }
      const double runs95 = ph::runs_to_success(success, 0.95), restarts95 = ph::runs_to_success(descent, 0.95);  // at the dispatcher's default confidence

      Result r;
      r.summary = "The machine reached a ground state in " + Json::number_text(std::round(100 * success)) + "% of its runs, single-flip descent in " +
                  Json::number_text(std::round(100 * descent)) + "%.";
      r.values = {value("ground", "ground energy (enumeration)", g.energy), value("success", "machine: share of runs at a ground state", success),
                  value("gap", "machine: mean energy above the ground", gap), value("descent", "descent: share of starts at a ground state", descent),
                  value("sweeps", "descent: mean sweeps", sweeps), value("threshold", "pump threshold 1 − ξλ_max", m.threshold()),
                  value("round_trips", "round trips a run", static_cast<double>(trips)), value("minima", "strict local minima of the instance", static_cast<double>(minima))};
      Series bars;
      bars.id = "success", bars.title = "share of tries that reach a ground state", bars.kind = "bars";
      bars.x = {0, 1}, bars.names = {"success"}, bars.ys = {{success, descent}}, bars.x_label = "machine · single-flip descent", bars.y_label = "share";
      r.series.push_back(bars);
      std::vector<double> idx(n), amp(last.amplitudes.begin(), last.amplitudes.end());
      for (std::size_t i = 0; i < n; i++) idx[i] = static_cast<double>(i);
      Series s = series("amplitudes", "the oscillators' amplitudes at the end of the last run", "oscillator", "", idx, "c", "", {"c_i"}, {amp});
      s.kind = "bars";
      r.series.push_back(s);
      r.claims.push_back(claim("ch31.threshold", "The vacuum grows at p − p_th about the threshold p_th = 1 − ξλ_max", "Huang 2026, ch. 31",
                               std::fabs(up - 0.01) <= 1e-7 && std::fabs(down + 0.01) <= 1e-7,
                               "growth rates " + Json::number_text(up) + " at p_th + 0.01 and " + Json::number_text(down) + " at p_th − 0.01"));
      r.claims.push_back(claim("ch31.cac", "Chaotic amplitude control has a fixed point with every e_i > 0 exactly at the strict local minima", "Huang 2026, ch. 31",
                               wrong == 0, std::to_string(wrong) + " of " + std::to_string(std::uint64_t{1} << n) + " states disagree; " + std::to_string(minima) + " strict local minima"));
      oh::Workload& w = r.workload;
      w.duration = static_cast<double>(trips) * m.round_trip_time();
      w.success = success > 0 ? success : -1;
      w.core_energy = dev.pump_power * w.duration;  // the optical pump launched into the cavity; the laser's losses are the drive's
      w.samples_out = static_cast<double>(n), w.bits_out = static_cast<double>(n);  // the signs read at the end
      // the feedback J c on the FPGA: the couplings, 8 bits each, read every round trip (the profile prices a bit at ch. 31's
      // FPGA energy per multiply–accumulate over 8)
      w.memory_bits = 8.0 * static_cast<double>(n * n) * static_cast<double>(trips);
      // single-flip descent to a ground state at the same confidence: restarts × sweeps × N² multiply–accumulates
      // (two operations each), the couplings read once a sweep at 8 bits
      if (std::isfinite(restarts95)) {
        w.digital_operations = restarts95 * sweeps * 2.0 * static_cast<double>(n * n);
        w.digital_memory_bits = restarts95 * sweeps * 8.0 * static_cast<double>(n * n);
      }
      w.source = "photonics.coherent-ising, instance " + std::to_string(a.count("instance")) + ", seeds from " + std::to_string(seed);
      r.values.push_back(value("runs95", "machine: runs to a ground state at 0.95", runs95));
      r.limits = {"the in-phase quadrature only; white Gaussian noise; feedback within one round trip",
                  "the homodyne detectors, converters, FPGA and oven are booked as control at ch. 31's declared powers, not computed"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "photonics.kerr-comb";
    e.family = "photonics", e.substrate = "Kerr microresonator frequency comb", e.title = "A soliton in a microring makes a comb of carriers";
    e.header = "substrates/photonics/include/physical_computing/photonics/kerr_comb.hpp";
    e.model = "the Lugiato–Lefever equation ψ_τ = −(1 + iα)ψ + i d₂ψ_θθ + i|ψ|²ψ + f by a split step on the ring's modes (Lugiato and Lefever 1987; "
              "Herr et al. 2014), from a soliton ansatz";
    e.about = "A pumped ring holds a dissipative soliton whose spectrum is a comb of lines, each a carrier a photonic processor may use. The run "
              "counts the lines within a window of the strongest, the power converted out of the pump and the shot-limited bits the weakest "
              "of them carries at a declared pump and line rate. Ch. 31's ceiling on the detuning and its count of precise lines are tested.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 31", "Lugiato and Lefever 1987, Phys. Rev. Lett. 58, 2209", "Herr et al. 2014, Nat. Photonics 8, 145"};
    e.task = "carriers for a photonic processor";
    e.profile = "photonics.kerr-microcomb";
    e.rule = "none";
    e.params = {
        {"alpha", "detuning α", "", 8, 2, 12, false, false, ""},
        {"pump", "pump f", "", std::sqrt(64.0) / (0.8 * std::numbers::pi), 1.0, 6.0, false, false, "the check's f = √(8α)/(0.8π)"},
        {"dispersion", "dispersion d₂", "", 0.1, 0.02, 0.5, false, false, "anomalous"},
        {"log2_modes", "log₂ of the modes", "", 9, 7, 10, true, false, ""},
        {"duration", "time from the ansatz", "photon lifetimes", 30, 10, 60, false, false, ""},
        {"window_db", "window of the lines", "dB", 10, 3, 30, false, false, ""},
        {"pump_power", "pump power on the bus", "W", 0.075, 0.05, 0.1, false, false, "declared within ch. 31's 50–100 mW"},
        {"line_rate", "symbol rate of each line", "Hz", 10e9, 1e9, 1e11, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      ph::KerrResonator res;
      res.detuning = a("alpha"), res.pump = a("pump"), res.dispersion = a("dispersion"), res.modes = std::size_t{1} << a.count("log2_modes"), res.step = 2e-3;
      // ch. 31's ceiling tested as the check tests it (a soliton from the ansatz over τ = 40 at 0.97 and 1.03 of α_max),
      // the two runs on threads of their own beside the main one: the numbers are the same, the wait a third
      const double f = res.pump, amax = ph::soliton_detuning_ceiling(f);
      auto survives = [res](double alpha) {
        ph::KerrResonator q = res;
        q.detuning = alpha;
        ph::KerrComb k(q);
        k.set_soliton_ansatz();
        k.advance(40);
        return k.peak_intensity() > 4 * k.mean_intensity() + 1;
      };
      auto below_run = std::async(std::launch::async, survives, 0.97 * amax), above_run = std::async(std::launch::async, survives, 1.03 * amax);
      ph::KerrComb sol(res);
      sol.set_soliton_ansatz();
      sol.advance(a("duration"));
      const auto sp = sol.spectrum();
      const double wdb = a("window_db");
      const std::size_t lines = sol.comb_lines(wdb);
      const double eta = sol.conversion_efficiency(0.5);
      double top = 0, weakest = std::numeric_limits<double>::infinity();
      for (std::size_t j = 1; j < sp.size(); j++) top = std::max(top, std::norm(sp[j]));
      for (std::size_t j = 1; j < sp.size(); j++)
        if (std::norm(sp[j]) >= top * std::pow(10.0, -wdb / 10)) weakest = std::min(weakest, std::norm(sp[j]));
      const double line = 4 * 0.25 * weakest / (f * f) * a("pump_power");  // the weakest line's power on the bus at critical coupling (the check's)
      const double photons = line / po::photon_energy(1.55e-6) / a("line_rate");
      const double bits = po::effective_bits(photons);
      const bool soliton = sol.peak_intensity() > 4 * sol.mean_intensity() + 1;
      const bool below = below_run.get(), above = above_run.get();

      Result r;
      r.summary = soliton ? "The soliton gives " + std::to_string(lines) + " lines within " + Json::number_text(wdb) + " dB, its weakest carrying " +
                                Json::number_text(std::round(bits * 10) / 10) + " shot-limited bits."
                          : "No soliton stands at the end of the run: the ring has relaxed to the continuous wave.";
      r.values = {value("lines", "lines within the window", static_cast<double>(lines)), value("conversion", "pump power converted into the lines", eta),
                  value("weakest", "power of the weakest line in the window", line, "W"), value("photons", "its photons a symbol", photons),
                  value("bits", "its shot-limited effective bits", bits), value("ceiling", "ch. 31's detuning ceiling π²f²/8", amax),
                  value("soliton", "a soliton at the end (1) or not (0)", soliton ? 1 : 0)};
      std::vector<std::pair<double, double>> kv;
      for (std::size_t j = 0; j < sp.size(); j++) kv.push_back({sol.mode_number(j), 10 * std::log10(std::max(std::norm(sp[j]) / top, 1e-30))});
      std::sort(kv.begin(), kv.end());
      std::vector<double> ks, db;
      for (const auto& [k, d] : kv) ks.push_back(k), db.push_back(d);
      r.series.push_back(series("spectrum", "the comb: power of each mode relative to the strongest line", "mode number", "", ks, "power", "dB", {"|ψ_k|²"}, {db}));
      std::vector<double> th, in;
      for (std::size_t j = 0; j < res.modes; j++) th.push_back(sol.angle(j)), in.push_back(std::norm(sol.field()[j]));
      r.series.push_back(series("field", "intensity around the ring", "θ", "rad", th, "|ψ|²", "", {"|ψ|²"}, {in}));
      r.claims.push_back(claim("ch31.ceiling", "A soliton exists only below the detuning α_max = π²f²/8", "Huang 2026, ch. 31, eq. ch31_alpha_max", below && !above,
                               std::string("from the ansatz at f = ") + Json::number_text(f) + ": a soliton at 0.97 α_max " + (below ? "survives" : "decays") + ", at 1.03 α_max " +
                                   (above ? "survives" : "decays")));
      r.claims.push_back(claim("ch31.lines", "A microcomb offers 32 to 128 lines of high precision", "Huang 2026, ch. 31", lines >= 32 && bits >= 8,
                               std::to_string(lines) + " lines within " + Json::number_text(wdb) + " dB, the weakest at " + Json::number_text(bits) +
                                   " bits (taken as at least 32 lines of at least 8 bits)"));
      oh::Workload& w = r.workload;
      w.duration = 1.0 / a("line_rate");
      w.core_energy = a("pump_power") * w.duration;  // the pump on the bus over one symbol; the laser's losses are the drive's
      w.samples_out = 0, w.bits_out = static_cast<double>(lines) * std::max(0.0, bits);  // carriers for a processor: nothing is read here
      w.memory_bits = 0;
      w.source = "photonics.kerr-comb";
      r.limits = {"one soliton from an ansatz; no thermal effects, avoided crossings or higher-order dispersion",
                  "shot-limited bits with a perfect detector; the lines' modulators and the processor they feed are not booked",
                  "a comb replaces lasers, not a computation: no digital baseline is declared"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "photonics.correlator-coherent";
    e.family = "photonics", e.substrate = "coherent 4f correlator", e.title = "A 4f correlator classifies plumes";
    e.header = "substrates/photonics/include/physical_computing/photonics/diffractive.hpp";
    e.model = "Vander Lugt's matched filter in a 4f system (physis::optics four_f), one passive pupil and one detector per class, the scene on coherent light, "
              "Poisson counts at the detectors";
    e.about = "Suite EC5's three plume templates are the filters; noisy scenes of each class are shone through the 4f system and the field at "
              "each detector's centre gives the squared correlation EC5 computes digitally. The light's decisions are set beside EC5's digital "
              "score and the matched filter, noise-free and with the detectors' photon counts.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 32 and 34, suite EC5", "Vander Lugt 1964, IEEE Trans. Inf. Theory 10, 139"};
    e.task = "classify a plume among three templates";
    e.profile = "photonics.correlator-4f";
    e.rule = "none";
    e.params = {
        {"sigma", "scene noise σ", "", 0.18, 0.02, 1.5, false, false, "EC5's 0.18"},
        {"scenes", "scenes a class", "", 60, 10, 300, true, false, ""},
        {"photons", "photons at a detector for |field|² = 1", "", 30000, 1, 1e6, false, true, "declared; sets the shot noise of the counted decisions"},
        {"pixels", "pixels a side n", "", 16, 8, 32, true, false, "the templates on n × n"},
        {"seed", "seed of the scenes", "", 7711, 0, 100000, true, false, "the check's 7711"},
    };
    e.run = [](const Args& a) {
      const std::size_t n = a.count("pixels"), per = a.count("scenes");
      const auto T = ph::plume_templates(n);
      const ph::CorrelatorDevice dev;
      const ph::CoherentCorrelator cc(T, n, dev), counted(T, n, dev, a("photons"));
      calx::random::Stream z(a.count("seed"), 0xd1ff, 3, static_cast<std::uint32_t>(a("sigma") * 100));
      calx::random::Stream zc(31, 0xd1ff, 4, static_cast<std::uint32_t>(a("photons")));
      std::size_t ok_light = 0, ok_counted = 0, ok_ec5 = 0, ok_mf = 0, same = 0;
      double field_err = 0, mean_counts = 0, launched = 0;
      for (std::size_t s = 0; s < 3 * per; s++) {
        const std::size_t k = s % 3;
        const auto x = ph::plume_scene(T, k, a("sigma"), z);
        std::vector<double> q(3);
        for (std::size_t j = 0; j < 3; j++) {
          const double ip = ph::inner(T[j], x);
          q[j] = ip * ip;
          field_err = std::max(field_err, std::abs(cc.centre_field(j, x) + cc.alpha(j) * ip) / (cc.alpha(j) * std::sqrt(ph::inner(T[j], T[j]) * ph::inner(x, x))));
          mean_counts += a("photons") * std::norm(counted.centre_field(j, x)) / static_cast<double>(3 * per);
        }
        launched += 3 * a("photons") * ph::inner(x, x) / static_cast<double>(3 * per);  // the scene's light into each of the three 4f systems
        const auto light = cc.classify(x), ec5 = ph::classify_ec5(T, q), mf = ph::classify_matched(T, x), cnt = counted.classify(x, zc);
        ok_light += light == k, ok_ec5 += ec5 == k, ok_mf += mf == k, ok_counted += cnt == k, same += light == ec5;
      }
      const double total = 3.0 * static_cast<double>(per);
      Result r;
      r.summary = "The light makes EC5's digital decision on " + std::to_string(same) + " of " + std::to_string(3 * per) + " scenes; with photon counts it classifies " +
                  Json::number_text(std::round(1000 * ok_counted / total) / 10) + "% of them.";
      r.values = {value("light", "accuracy of the light, noise-free", ok_light / total), value("counted", "accuracy of the light, counted", ok_counted / total),
                  value("ec5", "accuracy of EC5's digital score", ok_ec5 / total), value("matched", "accuracy of the matched filter", ok_mf / total),
                  value("same", "scenes where the light decides as EC5", static_cast<double>(same)), value("counts", "mean count at a detector a frame", mean_counts / 3),
                  value("launched", "photons launched a frame", launched),
                  value("field_error", "largest |field + α⟨T, x⟩| relative to α‖T‖‖x‖", field_err)};
      Series bars;
      bars.id = "accuracy", bars.title = "accuracy over the scenes", bars.kind = "bars";
      bars.x = {0, 1, 2, 3}, bars.names = {"accuracy"}, bars.ys = {{ok_light / total, ok_counted / total, ok_ec5 / total, ok_mf / total}};
      bars.x_label = "light · light counted · EC5's score · matched filter", bars.y_label = "share";
      r.series.push_back(bars);
      Field fl;
      fl.id = "template", fl.title = "the first template's pupil, |P|", fl.rows = n, fl.cols = n;
      for (const auto& v : cc.pupil(0)) fl.values.push_back(std::abs(v));
      r.fields.push_back(fl);
      r.claims.push_back(claim("ec5.light", "A 4f correlator makes EC5's digital correlation decisions in light", "Huang 2026, ch. 34, suite EC5",
                               same == 3 * per, std::to_string(same) + " of " + std::to_string(3 * per) + " decisions the same, noise-free"));
      r.claims.push_back(claim("ch32.correlation", "The field at the correlation plane's centre is the inner product of template and scene", "Huang 2026, ch. 32",
                               field_err <= 1e-9, "largest relative departure from −α⟨T, x⟩ " + Json::number_text(field_err)));
      oh::Workload& w = r.workload;
      w.duration = 1.0 / dev.frame_rate;
      w.core_energy = launched * po::photon_energy(dev.wavelength);  // the light launched a frame (the pupils pass at most it); the laser's losses are the drive's
      w.samples_in = static_cast<double>(n * n), w.bits_in = 8.0 * static_cast<double>(n * n);  // the scene written onto coherent light
      w.samples_out = 3, w.bits_out = 3 * 10.0;  // three detectors at the profile's 10 bits
      w.memory_bits = w.bits_out;
      w.run_error = 1 - ok_counted / total;
      // EC5's digital correlation: three inner products of n² terms (two operations a term) and the score; the scene
      // and the templates read once
      w.digital_operations = 6.0 * static_cast<double>(n * n) + 12;
      w.digital_memory_bits = 4 * 32.0 * static_cast<double>(n * n);
      w.source = "photonics.correlator-coherent, seed " + std::to_string(a.count("seed"));
      r.limits = {"monochromatic light, ideal lenses and passive pupils; one detector pixel per class",
                  "the scene's modulator is booked by its converters only; its optical drive is not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "photonics.correlator-ambient";
    e.family = "photonics", e.substrate = "incoherent correlator in ambient light", e.title = "Passive optics classify plumes in their own light";
    e.header = "substrates/photonics/include/physical_computing/photonics/diffractive.hpp";
    e.model = "incoherent 4f correlation (kernels |h|² ≥ 0 from passive pupils), signed kernels as balanced pairs, the light split among the paths, "
              "Poisson counts (diffractive.hpp's IncoherentCorrelator)";
    e.about = "The scene glows in its own light (a background b and a plume). Three balanced pairs, one for each pair of classes, carry the "
              "log-likelihood ratios as signed kernels; their differential counts against thresholds decide by a tournament. Ch. 32's claim "
              "that a balanced pair cancels a uniform drift of the illumination is tested on the kernels the task needs.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 32 and 34, suite EC5", "Goodman 2005, Introduction to Fourier Optics, 3rd ed."};
    e.task = "classify a plume among three templates";
    e.profile = "photonics.correlator-ambient";
    e.rule = "none";
    e.params = {
        {"photons", "photons a pixel n₀", "", 100, 1, 1e5, false, true, "the scene's own light, S = n₀(b + T_k)"},
        {"background", "background b", "", 1.0, 0.1, 10.0, false, true, ""},
        {"drift", "uniform drift of the illumination", "photons a pixel", 100, 0, 1000, false, false, "for ch. 32's claim"},
        {"scenes", "scenes a class", "", 300, 30, 1000, true, false, ""},
        {"pixels", "pixels a side n", "", 16, 8, 32, true, false, ""},
        {"seed", "seed of the counts", "", 53, 0, 100000, true, false, "the check's 53"},
    };
    e.run = [](const Args& a) {
      const std::size_t n = a.count("pixels"), per = a.count("scenes");
      const auto T = ph::plume_templates(n);
      const ph::CorrelatorDevice dev;
      const double b = a("background"), n0 = a("photons");
      const std::size_t pi_[3] = {0, 0, 1}, pj_[3] = {1, 2, 2};
      std::vector<ph::Image> W;
      for (int pr = 0; pr < 3; pr++) {
        ph::Image wk(n * n);
        for (std::size_t q = 0; q < n * n; q++) wk[q] = std::log((b + T[pi_[pr]][q]) / (b + T[pj_[pr]][q]));
        W.push_back(wk);
      }
      // tests/check_diffractive.cpp's decision among three classes from pairwise margins: the class beating both others,
      // or on a cycle the largest summed margin (the header holds no pairwise decision)
      auto tournament = [](const double margin[3][3]) {
        for (std::size_t i = 0; i < 3; i++) {
          int wins = 0;
          for (std::size_t j = 0; j < 3; j++)
            if (j != i && margin[i][j] > 0) wins++;
          if (wins == 2) return i;
        }
        std::vector<double> sum(3, 0);
        for (std::size_t i = 0; i < 3; i++)
          for (std::size_t j = 0; j < 3; j++)
            if (j != i) sum[i] += margin[i][j];
        return ph::argmax(sum);
      };
      const ph::IncoherentCorrelator ic(W, n, dev);
      calx::random::Stream z(a.count("seed"), 0xd1ff, 7, static_cast<std::uint32_t>(n0));
      std::size_t ok = 0;
      double collected = 0;
      for (std::size_t s = 0; s < 3 * per; s++) {
        const std::size_t k = s % 3;
        ph::Image S(n * n);
        for (std::size_t q = 0; q < n * n; q++) S[q] = n0 * (b + T[k][q]);
        const auto d = ic.counts(S, z);
        double m[3][3] = {};
        for (std::size_t pr = 0; pr < 3; pr++) {
          double theta = 0;
          for (std::size_t q = 0; q < n * n; q++) theta += n0 * (T[pi_[pr]][q] - T[pj_[pr]][q]);
          m[pi_[pr]][pj_[pr]] = d[pr] - ic.efficiency(pr) * theta, m[pj_[pr]][pi_[pr]] = -m[pi_[pr]][pj_[pr]];
          collected += (ph::inner(ic.positive(pr), S) + ph::inner(ic.negative(pr), S)) / static_cast<double>(3 * per);
        }
        ok += tournament(m) == k;
      }
      // ch. 32's drift: the first pair's mean under a uniform drift, against its kernel's sum
      const ph::Image flat(n * n, a("drift"));
      const auto [wp, wm] = ph::lobes(W[0]);
      const double shift = ph::differential(wp, wm, flat).mean;
      double wsum = 0;
      for (double v : W[0]) wsum += v;
      double cmin = ic.efficiency(0), bound = std::numeric_limits<double>::infinity();
      for (std::size_t pr = 0; pr < 3; pr++) {
        cmin = std::min(cmin, ic.efficiency(pr));
        const auto [lp, lm] = ph::lobes(W[pr]);
        bound = std::min(bound, std::min(ph::shift_invariant_bound(lp), ph::shift_invariant_bound(lm)) / 6);
      }
      const double acc = static_cast<double>(ok) / (3.0 * static_cast<double>(per));
      // the photons a frame to two significant figures
      const double place = collected > 0 ? std::floor(std::log10(collected)) - 1 : 0;
      const double shown = place < 0 ? std::round(collected * std::pow(10.0, -place)) / std::pow(10.0, -place) : std::round(collected / std::pow(10.0, place)) * std::pow(10.0, place);
      Result r;
      r.summary = "The passive pairs classify " + Json::number_text(std::round(1000 * acc) / 10) + "% of the scenes at " + Json::number_text(n0) +
                  " photons a pixel, gathering " + Json::number_text(shown) + (shown == 1 ? " photon" : " photons") + " a frame.";
      r.values = {value("accuracy", "accuracy of the tournament", acc), value("collected", "photons collected a frame (six paths)", collected),
                  value("efficiency", "least share of the light a pair keeps, c", cmin), value("bound", "the shift-invariant bound on c (split six ways)", bound),
                  value("shift", "the first pair's shift under the drift", shift, "counts"), value("kernel_sum", "δ⟨W, 1⟩ for that pair", a("drift") * wsum, "counts")};
      Series bars;
      bars.id = "efficiency", bars.title = "share of the light each pair keeps, and the bound", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"c of the pupils"}, bars.ys = {{ic.efficiency(0), ic.efficiency(1), ic.efficiency(2)}};
      bars.x_label = "pair (0,1) · (0,2) · (1,2)", bars.y_label = "c", bars.log_y = true;
      r.series.push_back(bars);
      Field fl;
      fl.id = "kernel", fl.title = "the first pair's signed kernel W = log((b + T₀)/(b + T₁))", fl.rows = n, fl.cols = n, fl.values = W[0];
      r.fields.push_back(fl);
      if (a("drift") > 0)
        r.claims.push_back(claim("ch32.drift", "A balanced pair cancels a uniform drift of the illumination", "Huang 2026, ch. 32",
                                 std::fabs(shift) <= 1e-9 * a("drift") * static_cast<double>(n * n),
                                 "a drift of " + Json::number_text(a("drift")) + " photons a pixel shifts the pair for the task's kernel by " + Json::number_text(shift) +
                                     " counts; only a kernel with ⟨W, 1⟩ = 0 cancels it"));
      else
        r.claims.push_back(undecided("ch32.drift", "A balanced pair cancels a uniform drift of the illumination", "Huang 2026, ch. 32", "no drift was applied"));
      oh::Workload& w = r.workload;
      w.duration = 1.0 / dev.frame_rate;
      w.core_energy = collected * po::photon_energy(dev.wavelength);  // the scene's own light reaching the detectors
      w.samples_out = 6, w.bits_out = 6 * 10.0;  // six detectors at the profile's 10 bits
      w.memory_bits = w.bits_out;
      w.run_error = 1 - acc;
      // a camera and a digital correlation instead: three signed inner products of n² terms (two operations a term)
      // and the tournament; the frame and the kernels read once (the camera's own conversion is not booked)
      w.digital_operations = 6.0 * static_cast<double>(n * n) + 12;
      w.digital_memory_bits = 4 * 32.0 * static_cast<double>(n * n);
      w.source = "photonics.correlator-ambient, seed " + std::to_string(a.count("seed"));
      r.limits = {"the 4f pupils at the shift-invariant geometry; the light split evenly among six paths",
                  "the counts are drawn from their own stream, so the accuracy agrees with the check's table only within sampling",
                  "the digital baseline's camera and its converters are not booked: it starts from digital pixels"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "photonics.diffractive-network";
    e.family = "photonics", e.substrate = "diffractive network of phase masks", e.title = "What phase masks can reach";
    e.header = "substrates/photonics/include/physical_computing/photonics/diffractive.hpp";
    e.model = "L phase masks separated by angular-spectrum propagation (physis::optics), lit pixels in and detectors out; the Jacobian of the "
              "compression matrix in the masks' phases, its rank at random phases";
    e.about = "The masks' phases are the network's parameters; the rank of the Jacobian of what the detectors see with respect to them is the "
              "number of independent directions the network can move in. It is followed as layers are added, against the dimension ch. 32 "
              "assigns: the ball of compression matrices for M detectors, or the unitary group when every pixel is lit and read.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 32, Theorem ch32_d2nn_universality", "Lin et al. 2018, Science 361, 1004"};
    e.task = "a linear map in light (expressivity)";
    e.profile = "photonics.diffractive-network";
    e.rule = "none";
    e.params = {
        {"pixels", "pixels N", "", 16, 4, 24, true, false, ""},
        {"detectors", "detectors M", "", 2, 1, 4, true, false, "evenly placed; ignored when every pixel is read"},
        {"lit", "lit input pixels N_in", "", 16, 2, 24, true, false, "centred; at most N"},
        {"layers", "masks L (largest)", "", 5, 1, 12, true, false, "the rank is followed from one mask to L"},
        {"unitary", "every pixel lit and read (1)", "", 0, 0, 1, true, false, "then N ≤ 8"},
        {"spacing", "propagation distance z", "µm", 50, 10, 200, false, false, "pixels 2 µm at 1.65 µm"},
        {"seed", "seed of the phases", "", 61, 0, 100000, true, false, "the check's 61"},
    };
    e.run = [](const Args& a) {
      const std::size_t N = a.count("pixels"), L = a.count("layers");
      const bool uni = a.count("unitary") == 1;
      if (uni && N > 8) throw std::invalid_argument("every pixel lit and read: at most 8 pixels");
      const std::size_t lit = uni ? N : std::min(a.count("lit"), N), M = uni ? N : std::min(a.count("detectors"), N);
      const auto P = ph::propagation_matrix(N, 2e-6, 1.65e-6, a("spacing") * 1e-6);
      std::vector<std::size_t> in(lit), det(M);
      for (std::size_t i = 0; i < lit; i++) in[i] = (N - lit) / 2 + i;
      for (std::size_t i = 0; i < M; i++)
        det[i] = uni ? i : std::min<std::size_t>(N - 1, static_cast<std::size_t>(std::lround(static_cast<double>((i + 1) * N) / static_cast<double>(M + 1))));
      calx::random::Stream rz(a.count("seed"), 0xd1ff, 8, 0);
      std::vector<double> ls, ranks, claimed;
      const double dim = uni ? static_cast<double>(N * N) : 2.0 * static_cast<double>(M * lit);
      std::size_t first = 0, rank = 0;
      const double orthonormal = 2.0 * static_cast<double>(M * N) - static_cast<double>(M * M);  // every pixel lit: W's rows stay orthonormal
      for (std::size_t l = 1; l <= L; l++) {
        const ph::DiffractiveNetwork net(P, N, l, in, det);
        std::vector<double> phs(N * l);
        for (auto& v : phs) v = 2 * std::numbers::pi * rz.uniform();
        rank = net.jacobian_rank(phs);
        if (static_cast<double>(rank) >= dim && first == 0) first = l;
        ls.push_back(static_cast<double>(l)), ranks.push_back(static_cast<double>(rank)), claimed.push_back(dim);
      }
      Result r;
      r.summary = "With " + std::to_string(L) + " masks the Jacobian's rank is " + std::to_string(rank) + " of the " + Json::number_text(dim) +
                  (uni ? " dimensions of U(N)" : " ch. 32 assigns") + (first ? "; it is full from " + std::to_string(first) + " masks." : ".");
      r.values = {value("rank", "rank of the Jacobian at L masks", static_cast<double>(rank)), value("dimension", uni ? "dim U(N) = N²" : "ch. 32's dimension 2MN_in", dim),
                  value("parameters", "phases at L masks", static_cast<double>(N * L)), value("first", "masks at which the rank is full (0: not within L)", static_cast<double>(first))};
      if (!uni && lit == N) r.values.push_back(value("orthonormal", "every pixel lit: the rows' manifold, 2MN − M²", orthonormal));
      r.series.push_back(series("rank", "the Jacobian's rank as masks are added", "masks", "", ls, "rank", "", {"rank", uni ? "dim U(N)" : "2MN_in"}, {ranks, claimed}));
      if (uni) {
        if (first == 0)
          r.claims.push_back(undecided("ch32.unitary", "An arbitrary unitary needs L ≥ 2N + 1 phase masks", "Huang 2026, ch. 32, Theorem ch32_d2nn_universality",
                                       "the rank did not reach N² = " + std::to_string(N * N) + " within " + std::to_string(L) + " masks"));
        else
          r.claims.push_back(claim("ch32.unitary", "An arbitrary unitary needs L ≥ 2N + 1 phase masks", "Huang 2026, ch. 32, Theorem ch32_d2nn_universality",
                                   first >= 2 * N + 1, "the Jacobian has the full rank N² (every direction of U(" + std::to_string(N) + ") locally) at L = " + std::to_string(first) + " against 2N + 1 = " + std::to_string(2 * N + 1)));
      } else if (static_cast<double>(lit + (L - 1) * (N - 1)) < dim)
        r.claims.push_back(undecided("ch32.compression", "Phase masks reach every compression matrix: the Jacobian's rank grows to 2MN_in", "Huang 2026, ch. 32",
                                     "too few masks: at most N_in + (L − 1)(N − 1) = " + std::to_string(lit + (L - 1) * (N - 1)) + " directions"));
      else
        r.claims.push_back(claim("ch32.compression", "Phase masks reach every compression matrix: the Jacobian's rank grows to 2MN_in", "Huang 2026, ch. 32",
                                 static_cast<double>(rank) >= dim,
                                 "rank " + std::to_string(rank) + " against 2MN_in = " + Json::number_text(dim) +
                                     (lit == N ? "; with every pixel lit the rows stay orthonormal, a manifold of 2MN − M² = " + Json::number_text(orthonormal) : std::string())));
      oh::Workload& w = r.workload;
      w.duration = 1e-10;  // one input at a declared 10 GS/s modulation
      w.delivered_power = static_cast<double>(lit) * ph::ChannelBudget{}.laser / w.duration;  // ch. 33's laser energy a channel, at the wall plug
      w.samples_in = static_cast<double>(lit), w.bits_in = 8.0 * static_cast<double>(lit);
      w.samples_out = static_cast<double>(M), w.bits_out = 8.0 * static_cast<double>(M);
      w.memory_bits = w.bits_out;
      // the same compression on a digital machine: an M × N_in complex product (eight operations a term) and M squared moduli
      w.digital_operations = 8.0 * static_cast<double>(M * lit) + 3.0 * static_cast<double>(M);
      w.digital_memory_bits = 64.0 * static_cast<double>(M * lit);
      w.source = "photonics.diffractive-network, seed " + std::to_string(a.count("seed"));
      r.limits = {"one dimension of pixels; no training is run: the rank says what the masks can reach, not how well a trained network does",
                  "the light's own energy is not modelled: the core is left missing, the laser booked at ch. 33's declared 8 pJ a lit channel"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "photonics.conversion-wall";
    e.family = "photonics", e.substrate = "active photonic matrix product and its converters", e.title = "The converters around a product of light";
    e.header = "substrates/photonics/include/physical_computing/photonics/conversion_wall.hpp";
    e.model = "ch. 33's channel budget per input and output (DAC, modulator, TIA, ADC, laser), the mesh's holding energy per MAC and the detected "
              "energy carried through a lossy mesh, E(N) = E_EOE/N + E_det e^{γN}/(η_WPE η_coup N) + E_mesh, against a digital MAC; every figure declared";
    e.about = "An N × N product of light shares each converter among N MACs, so wider products amortise them until the mesh's loss, which grows "
              "as e^{γN}, takes over. The run finds the widths at which the product beats the declared digital MAC, the loss at which the window "
              "closes, the reuse at which written weights pay, and the bits the detected light supports. Ch. 33's window and floor are tested.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 33 (eqs. ch33_channel_budget, ch33_lossy_Ephot, Theorem ch33_shot_noise_floor)"};
    e.task = "an N × N matrix–vector product";
    e.profile = "photonics.active-product";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"width", "width N", "", 64, 4, 4096, true, true, ""},
        {"loss_db", "loss a stage of the mesh", "dB", 0.1, 0.0, 1.5, false, false, ""},
        {"mesh", "phase shifters' holding energy E_mesh", "J/MAC", 0.04e-12, 1e-15, 1e-11, false, true, "ch. 33's 0.04 pJ"},
        {"cmos", "digital MAC E_CMOS", "J/MAC", 1.5e-12, 1e-13, 1e-11, false, true, "ch. 33's INT8 1.5 pJ; the comparison of the account uses digital.json"},
        {"detected", "detected energy an output E_det,0", "J", 0.25e-15, 1e-17, 1e-13, false, true, "ch. 33's 0.25 fJ"},
        {"programming", "energy to write a weight E_prog", "J", 10e-9, 0, 1e-6, false, false, "0: weights free to write"},
        {"bits", "bits an output", "", 8, 4, 12, true, false, ""},
        {"symbol_rate", "symbol rate", "Hz", 10e9, 1e8, 1e11, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      ph::ActiveMatrix am;
      am.mesh = a("mesh"), am.cmos = a("cmos"), am.detected = a("detected"), am.loss_db = a("loss_db"), am.programming = a("programming");
      const double N = static_cast<double>(a.count("width")), bits = a("bits");
      const double ncrit = ph::critical_width(am);
      const auto window = ph::advantage_window(am), twice = ph::advantage_window(am, true);
      const double lossy = ph::lossy_energy_per_mac(am, N), ideal = ph::energy_per_mac(am, N);
      const double floor_e = ph::detected_energy_for_bits(bits, true), supported = ph::bits_at_detected_energy(am.detected);
      const auto reuse = ph::reuse_crossover(am, N);
      const double nopt = ph::optimal_width(am);
      std::vector<double> ns, e_ideal, e_lossy, e_twice, e_cmos;
      for (int k = 0; k <= 240; k++) {
        const double nn = std::pow(10.0, std::log10(2.0) + (std::log10(8192.0) - std::log10(2.0)) * k / 240.0);
        ns.push_back(nn), e_ideal.push_back(ph::energy_per_mac(am, nn)), e_lossy.push_back(ph::lossy_energy_per_mac(am, nn)),
            e_twice.push_back(ph::lossy_energy_per_mac(am, nn, true)), e_cmos.push_back(am.cmos);
      }
      const bool open = std::isfinite(window.first);
      Result r;
      r.summary = open ? "The lossy product beats the declared digital MAC between N = " + Json::number_text(std::round(10 * window.first) / 10) + " and " +
                             Json::number_text(std::round(10 * window.second) / 10) + "; at N = " + std::to_string(a.count("width")) + " it costs " +
                             Json::number_text(std::round(lossy * 1e15) / 1e3) + " pJ a MAC."
                       : "No width lets the lossy product beat the declared digital MAC.";
      r.values = {value("ncrit", "N_crit = E_ch/(E_CMOS − E_mesh)", ncrit), value("lower", "the lossy window's lower edge", open ? window.first : -1, "", "−1: no window"),
                  value("upper", "its upper edge", open ? window.second : -1), value("optimal", "the width of least lossy energy", nopt),
                  value("lossy", "lossy energy a MAC at N", lossy, "J"), value("ideal", "loss-free energy a MAC at N", ideal, "J"),
                  value("closing", "loss a stage at which the window closes", ph::critical_loss_db(am), "dB"),
                  value("supported", "bits the detected energy supports (homodyne)", supported)};
      if (std::isfinite(twice.first))
        r.values.push_back(value("lower_twice", "the window's lower edge with the laser counted twice (ch. 33's table)", twice.first));
      if (am.programming > 0 && reuse.kind == ::physical_computing::computer::CrossoverKind::beyond)
        r.values.push_back(value("reuse", "products after which written weights pay", reuse.threshold));
      Series s = series("energy", "energy a MAC against the width", "N", "", ns, "energy", "J/MAC", {"loss-free", "lossy (theorem)", "lossy (table: laser twice)", "digital MAC"},
                        {e_ideal, e_lossy, e_twice, e_cmos});
      s.log_x = true, s.log_y = true;
      r.series.push_back(s);
      if (open)
        r.claims.push_back(claim("ch33.window", "The lossy energy's advantage window opens at the crossover N_crit = E_ch/(E_CMOS − E_mesh)", "Huang 2026, ch. 33 (eqs. ch33_Ncrit_num, ch33_lossy_Ephot)",
                                 std::fabs(window.first / ncrit - 1) <= 0.01,
                                 "the theorem's lossy formula opens its window at " + Json::number_text(window.first) + " against N_crit = " + Json::number_text(ncrit) +
                                     " (taken to hold within 1%): the formula leaves out the laser's E_laser/N"));
      else
        r.claims.push_back(claim("ch33.window", "The lossy energy's advantage window opens at the crossover N_crit = E_ch/(E_CMOS − E_mesh)", "Huang 2026, ch. 33 (eqs. ch33_Ncrit_num, ch33_lossy_Ephot)",
                                 false, "no window opens at this loss; N_crit = " + Json::number_text(ncrit)));
      r.claims.push_back(claim("ch33.floor", "The detected energy E_det,0 supports outputs of the bits declared", "Huang 2026, ch. 33, Theorem ch33_shot_noise_floor",
                               supported >= bits, Json::number_text(am.detected) + " J supports " + Json::number_text(supported) + " bits; " + Json::number_text(bits) +
                                                      " bits need " + Json::number_text(floor_e) + " J"));
      oh::Workload& w = r.workload;
      w.duration = 1.0 / a("symbol_rate");
      w.core_energy = N * am.detected * std::exp(ph::loss_rate(am) * N);  // the light launched into the mesh for N outputs; laser and coupling at the drive
      w.delivered_power = N * N * am.mesh * a("symbol_rate");             // the phase shifters' holding power
      w.samples_in = N, w.bits_in = bits * N;
      w.samples_out = N, w.bits_out = bits * N;
      w.memory_bits = 2 * bits * N;
      // the same product on a digital machine: N² multiply–accumulates (two operations each), the N² weights and the
      // vectors read once at the outputs' bits
      w.digital_operations = 2 * N * N;
      w.digital_memory_bits = bits * (N * N + 2 * N);
      w.source = "photonics.conversion-wall";
      r.limits = {"every figure declared (ch. 33) but the loss's exponential, computed; one product at a time, no pipelining",
                  "the account books the profile's channel budget at ch. 33's declared values whatever E_CMOS the parameters set"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "photonics.pre-adc";
    e.family = "photonics", e.substrate = "passive optics before the converters", e.title = "Optics that compress before the converters";
    e.header = "substrates/photonics/include/physical_computing/photonics/conversion_wall.hpp";
    e.model = "ch. 34's frames: a digital frame pays a full-rate ADC for every sample and the CNN's MACs and fetches; passive optics pay the TIAs' bias, "
              "a low-rate ADC a detector and a linear head (eqs. ch34_E_dig_frame, ch34_E_phot_frame), EC5's declared figures; the digital matched "
              "filter, which suffices for EC5's task, as a second baseline";
    e.about = "Passive optics gather a frame onto a few detectors before any converter, so only K samples are digitised instead of the whole frame. "
              "The run sets the frames' energies side by side as the frame grows and tests ch. 34's ratio, its identity and its criterion for "
              "when compression pays.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 34 and suite EC5"};
    e.task = "classify a frame among three classes";
    e.profile = "photonics.pre-adc-optics";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"side", "frame side", "pixels", 64, 16, 256, true, false, "EC5's 64"},
        {"depth", "spectral bands", "", 16, 1, 64, true, false, "EC5's 16"},
        {"detectors", "detectors K", "", 8, 1, 64, true, false, "EC5's 8"},
        {"fetch", "the matched filter fetches its templates (1)", "", 1, 0, 1, true, false, ""},
        {"frame_rate", "frame rate", "Hz", 100, 1, 1000, false, false, "EC5's 100"},
    };
    e.run = [](const Args& a) {
      ph::PreAdcFrame f;  // EC5's declared figures
      const double base = f.samples;
      f.samples = static_cast<double>(a.count("side") * a.count("side") * a.count("depth"));
      f.cnn_macs *= f.samples / base, f.fetches *= f.samples / base;  // the CNN scaled with the samples (the check's)
      f.detectors = static_cast<double>(a.count("detectors"));
      const bool fetch = a.count("fetch") == 1;
      const auto dig = ph::digital_cnn_frame(f), mf = ph::digital_matched_frame(f, fetch), pas = ph::passive_frame(f);
      const double r_cnn = dig.total() / pas.total(), r_mf = mf.total() / pas.total(), identity = ph::compression_identity(f);
      const double rho = f.samples / f.detectors, e_mf = mf.total() / f.samples;  // the matched filter's energy a sample (the check's)
      const double stated = ph::stated_compression_threshold(f, e_mf), frame = ph::frame_compression_threshold(f, e_mf);
      using B = ::physical_computing::computer::Boundary;
      Result r;
      r.summary = "Passive optics spend " + Json::number_text(std::round(pas.total() * 1e9) / 1e3) + " µJ a frame: " + Json::number_text(std::round(r_cnn * 10) / 10) +
                  " times less than the CNN's frame and " + Json::number_text(std::round(r_mf * 100) / 100) + " times less than the matched filter's.";
      r.values = {value("digital", "digital CNN frame", dig.total(), "J"), value("matched", "digital matched-filter frame", mf.total(), "J"),
                  value("passive", "passive optics frame", pas.total(), "J"), value("ratio_cnn", "CNN / passive", r_cnn), value("ratio_mf", "matched filter / passive", r_mf),
                  value("rho", "samples a detector ρ", rho), value("stated", "ch. 34's threshold E_TIA,fr/e", stated), value("frame_threshold", "the frame's threshold E_TIA,fr/(K e)", frame)};
      Series bars;
      bars.id = "frames", bars.title = "energy a frame by boundary", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"conversion", "core", "memory and I/O"};
      bars.ys = {{dig.at(B::conversion), mf.at(B::conversion), pas.at(B::conversion)}, {dig.at(B::core), mf.at(B::core), pas.at(B::core)},
                 {dig.at(B::memory_io), mf.at(B::memory_io), pas.at(B::memory_io)}};
      bars.x_label = "CNN · matched filter · passive optics", bars.y_label = "energy", bars.y_unit = "J", bars.log_y = true;
      r.series.push_back(bars);
      std::vector<double> sides, rc, rm;
      for (int k = 16; k <= 256; k += 8) {
        ph::PreAdcFrame g = f;
        g.samples = static_cast<double>(k * k) * static_cast<double>(a.count("depth"));
        g.cnn_macs = ph::PreAdcFrame{}.cnn_macs * g.samples / base, g.fetches = ph::PreAdcFrame{}.fetches * g.samples / base;
        sides.push_back(k), rc.push_back(ph::digital_cnn_frame(g).total() / ph::passive_frame(g).total()),
            rm.push_back(ph::digital_matched_frame(g, fetch).total() / ph::passive_frame(g).total());
      }
      Series s = series("ratio", "the digital frames over the passive one, as the frame grows", "side", "pixels", sides, "ratio", "", {"CNN", "matched filter"}, {rc, rm});
      s.log_y = true;
      r.series.push_back(s);
      const bool declared = a.count("side") == 64 && a.count("depth") == 16 && a.count("detectors") == 8;
      if (declared)
        r.claims.push_back(claim("ec5.ratio", "EC5's pre-ADC ratio is 78.13", "Huang 2026, ch. 34, suite EC5", std::fabs(r_cnn - 78.1327) <= 1e-3, "the frames give " + Json::number_text(r_cnn)));
      else
        r.claims.push_back(undecided("ec5.ratio", "EC5's pre-ADC ratio is 78.13", "Huang 2026, ch. 34, suite EC5",
                                     "EC5's figure is for 64 × 64 × 16 samples on 8 detectors; this frame gives " + Json::number_text(r_cnn)));
      r.claims.push_back(claim("ch34.identity", "The compression ratio equals (ρ E_ADC + (M_CNN E_MAC + M_mem E_mem)/K)/(E_TIA,fr/K + E_ADC,low + C E_lin)",
                               "Huang 2026, ch. 34, eq. ch34_gain_identity", std::fabs(identity / r_cnn - 1) <= 1e-12, "identity " + Json::number_text(identity) + ", ratio " + Json::number_text(r_cnn)));
      r.claims.push_back(claim("ch34.criterion", "Passive compression pays against a digital frame of e a sample exactly when ρ > E_TIA,fr/e", "Huang 2026, ch. 34, Proposition ch34_workload_criterion",
                               (rho > stated) == (r_mf > 1),
                               "against the matched filter: ρ = " + Json::number_text(rho) + ", the criterion's threshold " + Json::number_text(stated) + ", the frame's ratio " +
                                   Json::number_text(r_mf) + " (its own threshold E_TIA,fr/(K e) = " + Json::number_text(frame) + ")"));
      oh::Workload& w = r.workload;
      w.duration = 1.0 / a("frame_rate");
      w.core_energy = f.detectors * f.classes * f.linear;  // the linear head, ch. 34's core (the ambient light is free)
      w.samples_out = f.detectors, w.bits_out = 10 * f.detectors;  // the low-rate ADC's 10 bits
      w.memory_bits = w.bits_out;
      // the digital matched filter on the frame: C multiply–accumulates a sample (two operations each); the templates
      // and the frame read once at 8 bits
      w.digital_operations = 2 * f.classes * f.samples;
      w.digital_memory_bits = 8 * (f.classes + 1) * f.samples;
      w.source = "photonics.pre-adc";
      r.limits = {"every figure EC5's, declared; equal accuracy is assumed, which tests/check_diffractive.cpp shows for the matched filter only",
                  "the account books the TIAs per detector at EC5's 1.2 µJ over 8; the frames' comparison keeps 1.2 µJ whatever K",
                  "the digital baseline of the account starts from digital pixels: the full-frame ADC is in the frames' comparison, not in it"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
