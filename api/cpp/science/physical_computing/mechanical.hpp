// The mechanical family's experiments (substrates/mechanical/; ADR 0223), after the photonics adapter.
//
//   mechanical.elastic-reservoir     a chain of anharmonic mass–spring nodes on NARMA10 and memory capacity, beside its
//                                    linear twin and a delay line (tyche::learning); ch. 26's contraction rate tested
//   mechanical.snap-latch            a quartic snap-through cell switched by a dead load, its loop's work, its Kramers
//                                    retention and its rocker gates at a chosen coupling (ch. 25, ch. 29)
//   mechanical.shift-register        the three-phase clocked register of such cells carrying random bits, and its clock's
//                                    work at the chosen slot and at twice it (ch. 25)
//   mechanical.hysterons             bistable elements in series cycled once, and two designs of interacting hysterons
//                                    (a counter and a toggle) under random perturbation (ch. 25)
//   mechanical.metronomes            metronomes on a rolling platform released at a sweep of phases, the state each
//                                    locks into and its frequency (Pantaleone 2002)
//   mechanical.resonant-filter       a locally resonant chain's transmission across its band of negative mass (ch. 26)
//   mechanical.topological-wall      the two-spring chain's wall mode under spring and mass disorder, the valley fluxes and
//                                    the wall modes of a valley-Hall ribbon (ch. 26)
//   mechanical.stochastic-resonance  a bistable element's SNR and response to a weak periodic load over a sweep of the
//                                    noise (ch. 80, suite EC17)
//   mechanical.transition-waves      a junction of bistable chains as a two-input gate, its four rows and the energy its
//                                    fronts release (ch. 25)
//   mechanical.fatigue               a hinge's crack grown by Paris's law, its retention against ch. 29's Miner bound
//
// The adapter computes nothing of its own: the runs are the domain's, the readout tyche's, the floors physis's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/mechanical/elastic_reservoir.hpp>
#include <physical_computing/mechanical/fatigue.hpp>
#include <physical_computing/mechanical/hysterons.hpp>
#include <physical_computing/mechanical/metronomes.hpp>
#include <physical_computing/mechanical/phononic.hpp>
#include <physical_computing/mechanical/snap_latch.hpp>
#include <physical_computing/mechanical/stochastic_resonance.hpp>
#include <physical_computing/mechanical/transition_waves.hpp>

#include <calx/random/stream.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>
#include <physis/units/constants.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace mechanical_detail {

// Four significant figures, for summaries and the details of claims (the values keep every digit).
inline std::string text(double x) {
  char b[32];
  std::snprintf(b, sizeof b, "%.4g", x);
  return b;
}

// The correlation of two metronomes' angles over `samples` further steps of dt (the run continues).
inline double angle_correlation(::physical_computing::mechanical::Metronomes& m, std::size_t i, std::size_t j, double dt, std::size_t samples) {
  double s11 = 0, s22 = 0, s12 = 0;
  for (std::size_t k = 0; k < samples; k++) {
    m.run(dt, dt);
    s11 += m.angle(i) * m.angle(i), s22 += m.angle(j) * m.angle(j), s12 += m.angle(i) * m.angle(j);
  }
  return s12 / std::sqrt(s11 * s22);
}

}  // namespace mechanical_detail

inline void add_mechanical(Catalogue& c) {
  namespace me = ::physical_computing::mechanical;
  namespace tl = ::tyche::learning;
  using mechanical_detail::text;

  // ---- the elastic reservoir ---------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.elastic-reservoir";
    e.family = "mechanical", e.substrate = "elastic reservoir of anharmonic mass–spring nodes", e.title = "A chain of springs learns NARMA10";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/elastic_reservoir.hpp";
    e.model = "the monograph's reduced modal equation M q̈ + Γ q̇ + K q + ∇V_nl = B u (ch. 26; Hauser et al. 2011; Nakajima et al. 2013), a chain of Duffing nodes integrated by Runge–Kutta";
    e.about = "A force drives a chain of damped anharmonic nodes; their displacements and velocities are read by a linear "
              "readout trained on NARMA10 and on the delayed input (memory capacity). The same readout is trained on the "
              "chain's linear twin and on a delay line: the chain computes only if it beats both.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 26", "Hauser et al. 2011, Biol. Cybern. 105, 355", "Nakajima et al. 2013"};
    e.task = "NARMA10, one step ahead; memory capacity";
    e.profile = e.id;
    e.params = {
        {"nodes", "nodes N", "", 20, 4, 40, true, false, "2N signals are read"},
        {"damping", "damping γ", "1/s", 0.3, 0.05, 5.0, false, true, "Γ = 2γM; above √λ₀ a node is overdamped"},
        {"coupling", "neighbour spring k_c", "N/m", 0.3, 0.0, 2.0, false, false, ""},
        {"alpha", "cubic force α", "N/m²", 0.5, 0.0, 2.0, false, false, "0: an even potential, which reaches only odd functionals of the input"},
        {"input_gain", "input gain", "N", 0.3, 0.05, 1.0, false, false, "B uniform in ±gain"},
        {"interval", "sample interval Δt", "s", 1.5, 0.2, 5.0, false, false, "the input held over each interval"},
        {"samples", "samples", "", 4000, 1500, 6000, true, false, "200 wash out; training ends at 5/8 of them"},
        {"delays", "delays for the memory capacity", "samples", 40, 10, 80, true, false, "the check's standard case reads 80"},
        {"seed", "seed", "", 26, 0, 1000, true, false, "the input gains and the input"},
    };
    e.run = [](const Args& a) {
      me::ElasticReservoirParameters p;
      p.nodes = a.count("nodes"), p.damping = a("damping"), p.coupling = a("coupling"), p.alpha = a("alpha");
      p.input_gain = a("input_gain"), p.interval = a("interval");
      const std::uint64_t seed = a.count("seed");
      p.seed = seed;
      const me::ElasticReservoir res(p);
      const me::ElasticReservoir twin = res.linear_twin();
      const std::size_t rows = a.count("samples");
      calx::random::Stream rng(seed, 7, 0, 0);
      std::vector<double> u(rows), un(rows);
      for (auto& x : u) x = rng.uniform(-1, 1);
      for (std::size_t t = 0; t < rows; t++) un[t] = 0.25 * (u[t] + 1);  // NARMA's inputs in [0, 0.5]
      const tl::Split split{200, rows * 5 / 8};
      const auto target = tl::narma(un, 10);
      const auto X = res.run(un), Xt = twin.run(un);
      const auto cmp = tl::compare(X, Xt, un, target.y, split, p.nodes, 1e-8);
      const std::size_t delays = a.count("delays");
      const auto Xu = res.run(u), Xtu = twin.run(u);
      const auto mc = tl::memory_capacity(Xu, u, split, delays, 1e-10), mct = tl::memory_capacity(Xtu, u, split, delays, 1e-10);
      const double lambda0 = p.onsite / p.mass;
      const double slowest = me::oscillator_decay_rate(p.damping, lambda0), claimed = me::monograph_contraction_rate(p.damping, lambda0, 0.0);

      Result r;
      r.summary = cmp.system_wins() ? "The chain beats its linear twin and the delay line on NARMA10."
                                    : "A baseline does as well as the chain or better: on NARMA10 the chain does not compute beyond them.";
      r.values = {value("nrmse", "NRMSE of the chain", cmp.system), value("twin", "NRMSE of the linear twin", cmp.linear_twin),
                  value("line", "NRMSE of a delay line of N taps", cmp.delay_line), value("gain", "best baseline / chain", cmp.gain()),
                  value("mc", "memory capacity of the chain", mc.total), value("mc_twin", "memory capacity of the linear twin", mct.total),
                  value("bound", "Jaeger's bound 2N", static_cast<double>(2 * p.nodes))};
      std::vector<double> k, m1, m2;
      for (std::size_t d = 0; d < mc.by_delay.size(); d++) k.push_back(static_cast<double>(d + 1)), m1.push_back(mc.by_delay[d]), m2.push_back(mct.by_delay[d]);
      r.series.push_back(series("capacity", "memory capacity by delay", "delay", "samples", k, "MC_k", "", {"chain", "linear twin"}, {m1, m2}));
      Series bars;
      bars.id = "errors", bars.title = "held-out NARMA10 error: the chain against its baselines", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"NRMSE"}, bars.ys = {{cmp.system, cmp.linear_twin, cmp.delay_line}};
      bars.x_label = "chain · linear twin · delay line", bars.y_label = "NRMSE";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch26.reservoir", "A nonlinear elastic reservoir computes NARMA10 better than a linear system of the same size",
                               "Huang 2026, ch. 26", cmp.system_wins(),
                               "chain " + text(cmp.system) + ", linear twin " + text(cmp.linear_twin) + ", delay line " + text(cmp.delay_line) +
                                   "; memory capacity " + text(mc.total) + " against the twin's " + text(mct.total)));
      r.claims.push_back(claim("ch26.contraction", "A node forgets its past at least at μ_el = (2γ√λ₀ − Δλ)/(2√λ₀ + 2γ)", "Huang 2026, ch. 26, the fading-memory theorem",
                               slowest >= claimed,
                               "at γ = " + text(p.damping) + " s⁻¹ and λ₀ = " + text(lambda0) + " s⁻², a linear node's slowest rate is " + text(slowest) +
                                   " s⁻¹ against μ_el = " + text(claimed) + " s⁻¹ (Δλ = 0)"));
      oh::Workload& w = r.workload;
      w.duration = p.interval;
      w.samples_in = 1, w.samples_out = static_cast<double>(2 * p.nodes);
      w.bits_in = 8, w.bits_out = 8.0 * static_cast<double>(2 * p.nodes);
      w.run_error = cmp.system;
      w.memory_bits = 32.0 * static_cast<double>(2 * p.nodes);  // the readout's weights read once a sample
      // a digital machine computing the same reservoir: per sample, substeps × 4 stages × about 20 flops per node
      // (the on-site quartic, two neighbour springs and quartic couplings, the update), and the readout's 2N MACs
      w.digital_operations = static_cast<double>(p.substeps) * 4 * 20 * static_cast<double>(p.nodes) + 4.0 * static_cast<double>(p.nodes);
      w.digital_memory_bits = 2 * 32.0 * static_cast<double>(2 * p.nodes);
      w.source = "mechanical.elastic-reservoir, seed " + std::to_string(seed);
      r.limits = {"lumped nodes, no noise, a computed readout; the model gives no energy, so the core is not booked",
                  "the actuator that writes the force and the sensors that read the nodes are declared in the profile, not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the snap-through latch --------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.snap-latch";
    e.family = "mechanical", e.substrate = "snap-through latch", e.title = "A bistable cell stores a bit";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/snap_latch.hpp";
    e.model = "a quartic double well U = k₄q⁴/4 − k₂q²/2 − Fq moved by m q̈ + γ q̇ + U′ = F (ch. 25; suite EC4), Kramers's retention, rocker gates of coupled cells";
    e.about = "A dead load is ramped through the snap force and back: the work the load does over the cycle is what two "
              "switches cost, set against ch. 25's switching energy. Rocker gates of three cells are run at the chosen coupling "
              "against ch. 25's threshold, and the bit's retention follows Kramers's law at the declared temperature.";
    e.sources = {"Huang 2026, ch. 25 and 29; suite EC4", "Kramers 1940", "Hänggi, Talkner and Borkovec 1990, Rev. Mod. Phys. 62, 251"};
    e.task = "one bit written and held";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"k2", "quadratic stiffness k₂", "N", 4.2, 1.0, 10.0, false, false, "EC4's value"},
        {"k4", "quartic stiffness k₄", "N", 8.5, 2.0, 20.0, false, false, "EC4's value"},
        {"length", "length scale L₀", "m", 0.01, 1e-4, 0.05, false, true, "EC4's centimetre"},
        {"damping", "damping γ", "N s", 0.5, 0.1, 5.0, false, true, "per unit of q; mass 1 N s²"},
        {"ramp", "ramp of one switch", "s", 32000, 1000, 64000, false, true, "the load ramped from −1.5 F_c to 1.5 F_c over this time"},
        {"coupling", "gate coupling J₀ / J*", "", 1.05, 0.8, 1.3, false, false, "J* is ch. 25's threshold J₀q_eq = F_c(k₂ − 2J₀)"},
        {"temperature", "temperature", "K", 300, 200, 400, false, false, "for the retention"},
    };
    e.run = [](const Args& a) {
      me::QuarticWell well{a("k2"), a("k4"), a("length")};
      const double Fc = well.snap_force(), ramp = a("ramp"), T = a("temperature");
      me::SnapLatch latch(well, 1.0, a("damping"));
      latch.set(well.equilibria(-1.5 * Fc)[0]);
      const auto steps = static_cast<std::size_t>(ramp / 0.02);
      const double dt = ramp / static_cast<double>(steps);
      // the loop: the load up and down, every step's work F Δq as SnapLatch::step_dead returns it (ramp_dead's sum)
      std::vector<double> loop_F, loop_q;
      double up = 0, down = 0;
      const std::size_t every = std::max<std::size_t>(1, steps / 300);
      for (int leg = 0; leg < 2; leg++) {
        const double F0 = leg == 0 ? -1.5 * Fc : 1.5 * Fc, F1 = -F0;
        for (std::size_t k = 0; k < steps; k++) {
          const double F = F0 + (F1 - F0) * (static_cast<double>(k) + 0.5) / static_cast<double>(steps);
          (leg == 0 ? up : down) += latch.step_dead(dt, F) * well.length;
          if (k % every == 0) loop_F.push_back(F), loop_q.push_back(latch.position());
        }
      }
      const double cycle = up + down, per_switch = 0.5 * cycle;
      const double esw = well.monograph_switching_energy(), dead = well.dead_load_snap_dissipation();
      const double landauer = physis::statistical_mechanics::landauer_bound(T);
      const double Jstar = me::Gate::threshold(well), J = a("coupling") * Jstar;
      const bool nand = me::Gate(well, J, -1, +1).realises([](int x, int y) { return 1 - (x & y); });
      const bool nor = me::Gate(well, J, -1, -1).realises([](int x, int y) { return 1 - (x | y); });
      const bool band = me::Gate(well, J, +1, -1).realises([](int x, int y) { return x & y; });
      const bool bor = me::Gate(well, J, +1, +1).realises([](int x, int y) { return x | y; });
      const double retention = well.retention_time(1.0 / well.length, a("damping") / well.length, T);
      const double barrier_kT = well.barrier() * well.length / (physis::units::si::boltzmann * T);

      Result r;
      r.summary = "A switch by a dead load costs " + text(per_switch) + " J, " + text(per_switch / esw) + " times ch. 25's switching energy; the gates " +
                  ((nand && nor && band && bor) ? "all work" : "do not all work") + " at J₀ = " + text(a("coupling")) + " J*.";
      r.values = {value("work", "the load's work per switch", per_switch, "J"), value("dead", "3ΔU L₀, the dead-load snap's closed form", dead, "J"),
                  value("esw", "ch. 25's E_sw = F_c q_eq L₀", esw, "J"), value("barrier", "barrier ΔU L₀", well.barrier() * well.length, "J"),
                  value("barrier_kT", "barrier over k_BT", barrier_kT), value("snap", "snap force F_c", Fc, "N"),
                  value("threshold", "gate threshold J*", Jstar, "N")};
      if (std::isfinite(retention)) r.values.push_back(value("retention", "Kramers's retention time", retention, "s", "an effective mass of 1 N s² over L₀"));
      r.series.push_back(series("loop", "the cell's position against the load over one cycle", "load F", "N", loop_F, "q", "", {"q"}, {loop_q}));
      Series bars;
      bars.id = "gates", bars.title = "which gates the rockers realise at the chosen coupling (1: every row from both prior states)", bars.kind = "bars";
      bars.x = {0, 1, 2, 3}, bars.names = {"realised"}, bars.ys = {{nand ? 1.0 : 0.0, nor ? 1.0 : 0.0, band ? 1.0 : 0.0, bor ? 1.0 : 0.0}};
      bars.x_label = "NAND · NOR · AND · OR", bars.y_label = "realised";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch25.switching-energy", "A switch costs E_sw = F_c q_eq L₀", "Huang 2026, ch. 25", std::abs(per_switch / esw - 1) <= 0.05,
                               "the dead load's work per switch is " + text(per_switch) + " J against E_sw = " + text(esw) + " J (ratio " + text(per_switch / esw) +
                                   "; the criterion is 5%); the closed form 3ΔU L₀ is " + text(dead) + " J"));
      r.claims.push_back(claim("ch29.landauer-ratio", "A switch costs 2.78 × 10¹⁸ times k_BT ln 2", "Huang 2026, ch. 29", std::abs(per_switch / landauer / 2.78e18 - 1) <= 0.05,
                               "at " + text(T) + " K the work per switch is " + text(per_switch / landauer) + " k_BT ln 2 (the criterion is 5%)"));
      const bool predicted = a("coupling") > 1;
      r.claims.push_back(claim("ch25.gate", "A rocker gate evaluates its table exactly when J₀q_eq exceeds the softened snap force F_c(k₂ − 2J₀)", "Huang 2026, ch. 25",
                               nand == predicted && nor == predicted && band == predicted && bor == predicted,
                               "at J₀ = " + text(a("coupling")) + " J*: NAND " + (nand ? "works" : "fails") + ", NOR " + (nor ? "works" : "fails") + ", AND " +
                                   (band ? "works" : "fails") + ", OR " + (bor ? "works" : "fails")));
      oh::Workload& w = r.workload;
      w.duration = ramp;
      w.core_energy = per_switch;  // the work the load does, all dissipated over a cycle
      w.delivered_power = 0;       // nothing holds the cell between switches
      w.samples_in = 1, w.samples_out = 1, w.bits_in = 1, w.bits_out = 1;
      w.erased_bits = 1;           // a write overwrites the bit held
      w.digital_operations = 1;    // a register written once
      w.digital_memory_bits = 8;   // a byte stored
      w.source = "mechanical.snap-latch, deterministic";
      r.limits = {"one soft coordinate, no shell or crease mechanics; thermal noise only in the retention law",
                  "the load is an ideal actuator: its electrical losses are booked at the drive by the profile's declared efficiency"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the shift register ------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.shift-register";
    e.family = "mechanical", e.substrate = "clocked register of snap-through cells", e.title = "A clocked chain of cells carries bits";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/snap_latch.hpp";
    e.model = "ch. 25's three-phase shift register: each cell's k₂ ramped down, through zero and up, overdamped relaxation γq̇ = −∂U/∂q by Runge–Kutta";
    e.about = "Random bits are written into the first cell and carried one cell per clock phase to the last; the clocks' work "
              "is measured at the chosen slot and at twice it. Clocked switching costs less as it slows, where a snap under a "
              "dead load does not.";
    e.sources = {"Huang 2026, ch. 25 and 29"};
    e.task = "a bit carried through N − 1 stages";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"cells", "cells N", "", 7, 4, 15, true, false, ""},
        {"bits", "bits carried", "", 12, 4, 48, true, false, ""},
        {"slot", "clock slot", "γ/k₂", 30, 5, 240, false, true, "a third of a clock period"},
        {"coupling", "link stiffness J₀", "N", 0.5, 0.2, 1.5, false, false, ""},
        {"reset", "reset depth k_r", "N", 2.0, 0.5, 4.0, false, false, "k₂ ramped down to −k_r to erase"},
        {"length", "length scale L₀", "m", 0.01, 1e-4, 0.05, false, true, "EC4's centimetre"},
        {"time_unit", "time unit γ/k₂", "s", 1e-3, 1e-6, 1.0, false, true, "declared; turns the model's time into seconds"},
        {"seed", "seed", "", 20261209, 0, 1e9, true, false, "the bits"},
    };
    e.run = [](const Args& a) {
      const me::QuarticWell well;
      const std::size_t N = a.count("cells"), nb = a.count("bits");
      const std::uint64_t seed = a.count("seed");
      calx::random::Stream rng(seed, 71, 0, 0);
      std::vector<int> bits(nb);
      for (auto& b : bits) b = static_cast<int>(rng.below(2));
      auto input = [&](std::size_t k) { return k < bits.size() ? bits[k] : 0; };
      const std::size_t slots = 3 * nb + N + 1;
      me::ShiftRegister reg(well, N, a("coupling"), a("reset"), a("slot"));
      const auto out = reg.run(slots, input);
      me::ShiftRegister slow(well, N, a("coupling"), a("reset"), 2 * a("slot"));
      slow.run(slots, input);
      std::size_t wrong = 0;
      std::vector<double> idx, sent, got;
      for (std::size_t k = 0; k < nb; k++) {
        const int b = out[3 * k + 1 + (N - 1)][N - 1];
        wrong += b != bits[k];
        idx.push_back(static_cast<double>(k)), sent.push_back(bits[k]), got.push_back(b);
      }
      const double stages = static_cast<double>(N - 1), carried = static_cast<double>(nb);
      const double per_bit = reg.clock_work() * well.length / carried, per_bit_slow = slow.clock_work() * well.length / carried;
      const double per_stage = per_bit / stages, dead = well.dead_load_snap_dissipation();

      Result r;
      r.summary = (wrong == 0 ? "Every bit arrived" : std::to_string(wrong) + " bits arrived wrong") + "; the clocks spend " + text(per_stage) +
                  " J per bit and stage, " + text(per_stage / dead) + " of a dead-load snap.";
      r.values = {value("errors", "bits wrong at the last cell", static_cast<double>(wrong)), value("work", "clock work per bit and stage", per_stage, "J"),
                  value("work_slow", "the same at twice the slot", per_bit_slow / stages, "J"), value("dead", "a dead-load snap, 3ΔU L₀", dead, "J"),
                  value("ratio", "work at twice the slot / at the slot", per_bit_slow / per_bit)};
      r.series.push_back(series("bits", "the bits written and read at the last cell", "bit", "", idx, "bit", "", {"written", "read"}, {sent, got}));
      Series bars;
      bars.id = "work", bars.title = "work per bit and stage", bars.kind = "bars", bars.log_y = true;
      bars.x = {0, 1, 2}, bars.names = {"J"}, bars.ys = {{per_stage, per_bit_slow / stages, dead}};
      bars.x_label = "slot · twice the slot · dead-load snap", bars.y_label = "J";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch25.register", "A three-phase clocked chain of bistable cells carries bits one cell per phase", "Huang 2026, ch. 25", wrong == 0,
                               std::to_string(nb - wrong) + " of " + std::to_string(nb) + " bits arrived at cell " + std::to_string(N)));
      r.claims.push_back(claim("ch29.adiabatic", "Clocked switching tends to no dissipation as it slows", "Huang 2026, ch. 29", per_bit_slow < 0.5 * per_bit,
                               "doubling the slot takes the clock's work per bit from " + text(per_bit) + " J to " + text(per_bit_slow) + " J (more than halved: " +
                                   (per_bit_slow < 0.5 * per_bit ? "yes" : "no") + ")"));
      oh::Workload& w = r.workload;
      w.duration = 3 * a("slot") * stages * a("time_unit");  // a bit's passage: three slots a stage
      w.core_energy = per_bit;
      w.delivered_power = 0;
      w.samples_in = 1, w.samples_out = 1, w.bits_in = 1, w.bits_out = 1;
      w.erased_bits = 0;  // each erasure is of a bit held downstream as a copy: no information is lost
      w.digital_operations = stages;  // the bit moved through N − 1 flip-flops
      w.digital_memory_bits = 0;
      w.source = "mechanical.shift-register, seed " + std::to_string(seed);
      r.limits = {"the clock's own drive and its losses are outside the cells' energy (ch. 25's model)", "overdamped cells; ideal actuators at the input"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- hysterons ---------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.hysterons";
    e.family = "mechanical", e.substrate = "bistable elements in series (interacting hysterons)", e.title = "Bistable elements count without a ratchet";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/hysterons.hpp";
    e.model = "two-branch bistable elements in a hard device as interacting hysterons (Puglisi and Truskinovsky 2000; van Hecke 2021), on physis::statistical_mechanics";
    e.about = "A chain of identical bistable elements is stretched and released once: each snaps in turn, and the cycle's work is "
              "the loop's area. Two designs of three interacting hysterons, a counter and a toggle, are driven by repeated cycles "
              "with every parameter perturbed at random, and their sequences compared with the unperturbed ones.";
    e.sources = {"Huang 2026, ch. 25", "Puglisi and Truskinovsky 2000", "van Hecke 2021", "Keim and Paulsen 2021"};
    e.task = "N bits written and cleared; cycles counted";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"elements", "elements N", "", 8, 2, 30, true, false, ""},
        {"stiffness", "stiffness k", "N/m", 100, 20, 500, false, true, ""},
        {"shift", "branch shift a", "m", 0.01, 0.001, 0.05, false, true, ""},
        {"f_up", "upper threshold f_up", "N", 1.0, 0.2, 5.0, false, false, ""},
        {"f_down", "lower threshold f_down", "N", 0.2, -1.0, 1.0, false, false, "a chain needs f_up − f_down > a/C"},
        {"perturbation", "perturbation of the designs", "", 1e-3, 1e-5, 0.05, false, true, "each threshold, coupling and bound moved uniformly within ±this"},
        {"trials", "perturbed trials per design", "", 200, 20, 1000, true, false, ""},
        {"cycle_time", "time of one cycle", "s", 1.0, 1e-3, 100, false, true, "declared: the model is quasistatic"},
        {"seed", "seed", "", 20261209, 0, 1e9, true, false, "the perturbations"},
    };
    e.run = [](const Args& a) {
      const std::size_t N = a.count("elements");
      const me::BistableElement el{a("stiffness"), a("shift"), a("f_up"), a("f_down")};
      me::SeriesChain chain(std::vector<me::BistableElement>(N, el));  // refuses a chain whose elements are not bistable in it
      const double C = chain.compliance(), width = el.f_up - el.f_down;
      const double lo = C * el.f_down - C * width, hi = C * el.f_up + static_cast<double>(N) * el.shift + C * width;
      chain.reset(lo);
      const auto up = chain.drive(hi);
      const auto down = chain.drive(lo);
      chain.reset(lo);
      const double work = chain.work(hi) + chain.work(lo);
      std::vector<double> ext, force;
      for (const auto& [L, s] : up) ext.push_back(L), force.push_back(chain.force(L, s));
      for (const auto& [L, s] : down) ext.push_back(L), force.push_back(chain.force(L, s));
      const auto counter = me::three_cycle_counter(), toggle = me::period_two_toggle();
      const auto cseq = counter.run(6), tseq = toggle.run(9);
      const std::vector<me::sm::Bits> want{0, 1, 4, 6, 6, 6, 6};
      const bool counts = cseq == want;
      const auto per = me::sm::periodicity(tseq);
      const std::uint64_t seed = a.count("seed");
      calx::random::Stream rng(seed, 61, 0, 0);
      const double del = a("perturbation");
      const std::size_t trials = a.count("trials");
      std::size_t kept[2] = {0, 0};
      int which = 0;
      for (const auto* d : {&counter, &toggle}) {
        const auto ref = d->run(8);
        for (std::size_t t = 0; t < trials; t++) {
          auto q = *d;
          q.low += rng.uniform(-del, del), q.high += rng.uniform(-del, del);
          for (auto& h : q.hysterons) h.up += rng.uniform(-del, del), h.down += rng.uniform(-del, del);
          for (std::size_t i = 0; i < q.couplings.size(); i++)
            for (std::size_t j = 0; j < q.couplings.size(); j++)
              if (i != j) q.couplings[i][j] += rng.uniform(-del, del);
          kept[which] += q.run(8) == ref;
        }
        which++;
      }
      const double kc = static_cast<double>(kept[0]) / static_cast<double>(trials), kt = static_cast<double>(kept[1]) / static_cast<double>(trials);

      Result r;
      r.summary = "The chain snaps " + std::to_string(up.size()) + " times up and " + std::to_string(down.size()) + " down for " + text(work) +
                  " J a cycle; the counter keeps its sequence in " + text(kc * 100) + "% of perturbed trials, the toggle in " + text(kt * 100) + "%.";
      r.values = {value("work", "work of a cycle", work, "J"), value("closed", "N a (f_up − f_down) − N a²/C", chain.identical_cycle_dissipation(), "J"),
                  value("snaps_up", "snaps on loading", static_cast<double>(up.size())), value("snaps_down", "snaps on unloading", static_cast<double>(down.size())),
                  value("counter_kept", "counter: share of trials keeping the sequence", kc), value("toggle_kept", "toggle: share of trials keeping the sequence", kt),
                  value("toggle_period", "toggle: period of its orbit", static_cast<double>(per.period))};
      Series saw = series("sawtooth", "the force at each snap (just before it), loading then unloading", "extension", "m", ext, "force", "N", {"force"}, {force});
      saw.kind = "points";
      r.series.push_back(saw);
      std::vector<double> cyc, cs;
      for (std::size_t k = 0; k < cseq.size(); k++) cyc.push_back(static_cast<double>(k)), cs.push_back(static_cast<double>(cseq[k]));
      Series steps = series("counter", "the counter's state after each cycle (bits read as a number)", "cycles", "", cyc, "state", "", {"state"}, {cs});
      steps.kind = "steps";
      r.series.push_back(steps);
      r.claims.push_back(claim("ch25.ratchet", "Counting snap events needs a ratchet", "Huang 2026, ch. 25", !counts,
                               std::string("three interacting hysterons with no ratchet read 0, 1, 2, 3 cycles as states 000, 001, 100, 110: ") +
                                   (counts ? "they do" : "they do not") + "; under perturbations of " + text(del) + " the counter keeps its sequence in " +
                                   std::to_string(kept[0]) + " of " + std::to_string(trials) + " trials"));
      r.claims.push_back(claim("pt2000.sawtooth", "Identical elements in series snap one at a time, N on loading and N on unloading", "Puglisi and Truskinovsky 2000",
                               up.size() == N && down.size() == N, std::to_string(up.size()) + " snaps up and " + std::to_string(down.size()) + " down for N = " + std::to_string(N)));
      oh::Workload& w = r.workload;
      w.duration = a("cycle_time");
      w.core_energy = work;
      w.delivered_power = 0;
      w.samples_in = 2, w.samples_out = 1;  // the extension set twice; the chain's state read once
      w.bits_in = 2, w.bits_out = static_cast<double>(N);
      w.erased_bits = static_cast<double>(N);  // the cycle clears the N elements it set
      // a digital register written and cleared: 2 byte writes per 8 elements
      w.digital_operations = 2 * std::ceil(static_cast<double>(N) / 8);
      w.digital_memory_bits = 2 * static_cast<double>(N);
      w.source = "mechanical.hysterons, seed " + std::to_string(seed);
      r.limits = {"quasistatic: no inertia, no rate dependence, no noise", "the counter and toggle are designs in the hysteron model, not built in steel: their energy is not booked"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- metronomes --------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.metronomes";
    e.family = "mechanical", e.substrate = "metronomes on a rolling platform", e.title = "Metronomes on a platform fall into step";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/metronomes.hpp";
    e.model = "N pendula with a van der Pol escapement on a platform that rolls with friction (Pantaleone 2002), by Runge–Kutta";
    e.about = "The metronomes are released at a sweep of phases and left to settle; the correlation of their angles says whether "
              "they locked in phase or in anti-phase, and their frequency is measured against the closed forms. The outcome is the "
              "phase relation the platform selects.";
    e.sources = {"Pantaleone 2002", "the family plan's coupled mechanical oscillators"};
    e.task = "the locked phase relation";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"count", "metronomes N", "", 2, 2, 4, true, false, ""},
        {"platform", "platform mass M", "kg", 0.2, 0.05, 2.0, false, true, ""},
        {"friction", "rolling friction c", "kg/s", 0.0, 0.0, 1.0, false, false, ""},
        {"releases", "releases swept", "", 6, 2, 10, true, false, "the second and later metronomes released at phases π(k + ½)/n behind the first"},
        {"settle", "settling time", "s", 600, 100, 900, false, false, ""},
        {"theta0", "escapement angle θ₀", "rad", 0.02, 0.005, 0.05, false, false, "the limit cycle's amplitude is 2θ₀"},
    };
    e.run = [](const Args& a) {
      me::MetronomeParameters p;
      p.count = a.count("count"), p.platform = a("platform"), p.friction = a("friction"), p.theta0 = a("theta0");
      const double dt = 0.004, settle = a("settle");
      const std::size_t n = a.count("releases"), corr_steps = 5000;
      const double w0 = me::Metronomes(p).fixed_frequency(), win = me::Metronomes(p).in_phase_frequency();
      std::vector<double> phase, corr, freq;
      std::size_t in_phase = 0, anti = 0;
      double w_in = -1, w_anti = -1;
      for (std::size_t k = 0; k < n; k++) {
        const double phi = std::numbers::pi * (static_cast<double>(k) + 0.5) / static_cast<double>(n);
        me::Metronomes m(p);
        m.set(0, 2 * p.theta0, 0);
        for (std::size_t i = 1; i < p.count; i++)
          m.set(i, 2 * p.theta0 * std::cos(phi * static_cast<double>(i)), 2 * p.theta0 * w0 * std::sin(phi * static_cast<double>(i)));
        m.run(settle, dt);
        double lowest = 1, highest = -1;
        for (std::size_t i = 1; i < p.count; i++) {
          const double cij = mechanical_detail::angle_correlation(m, 0, i, dt, corr_steps);
          lowest = std::min(lowest, cij), highest = std::max(highest, cij);
        }
        const double wf = m.measure_frequency(0, 50, dt);
        if (lowest > 0.999) in_phase++, w_in = w_in < 0 ? wf : w_in;
        else if (p.count == 2 && highest < -0.999) anti++, w_anti = w_anti < 0 ? wf : w_anti;
        phase.push_back(phi), corr.push_back(p.count == 2 ? highest : lowest), freq.push_back(wf);
      }

      Result r;
      r.summary = std::to_string(in_phase) + " of " + std::to_string(n) + " releases locked in phase" + (p.count == 2 ? ", " + std::to_string(anti) + " in anti-phase" : std::string()) + ".";
      r.values = {value("in_phase", "releases locked in phase", static_cast<double>(in_phase)), value("anti", "releases locked in anti-phase", static_cast<double>(anti)),
                  value("w0", "fixed-base frequency ω₀", w0, "rad/s"), value("w_in", "in-phase frequency ω_in (closed form)", win, "rad/s")};
      if (w_in > 0) r.values.push_back(value("w_in_run", "measured frequency locked in phase", w_in, "rad/s"));
      if (w_anti > 0) r.values.push_back(value("w_anti_run", "measured frequency locked in anti-phase", w_anti, "rad/s"));
      Series s1 = series("lock", p.count == 2 ? "correlation of the two angles after settling, by release phase" : "lowest correlation with the first after settling, by release phase",
                         "release phase", "rad", phase, "correlation", "", {"correlation"}, {corr});
      s1.kind = "points";
      r.series.push_back(s1);
      Series s2 = series("frequency", "measured frequency by release phase", "release phase", "rad", phase, "ω", "rad/s", {"measured"}, {freq});
      s2.kind = "points";
      r.series.push_back(s2);
      if (w_in > 0)
        r.claims.push_back(claim("p2002.in-phase", "Metronomes locked in phase swing at ω_in = √(m g r/(I − N m²r²/(M + Nm)))", "Pantaleone 2002",
                                 std::abs(w_in / win - 1) < 1e-3, "measured " + text(w_in) + " rad/s against " + text(win) + " rad/s (criterion 10⁻³)"));
      else
        r.claims.push_back(undecided("p2002.in-phase", "Metronomes locked in phase swing at ω_in = √(m g r/(I − N m²r²/(M + Nm)))", "Pantaleone 2002",
                                     "no release locked in phase"));
      if (w_anti > 0)
        r.claims.push_back(claim("p2002.anti-phase", "Two metronomes in anti-phase leave the platform still and swing at ω₀ = √(m g r/I)", "Pantaleone 2002",
                                 std::abs(w_anti / w0 - 1) < 1e-3, "measured " + text(w_anti) + " rad/s against " + text(w0) + " rad/s (criterion 10⁻³)"));
      else
        r.claims.push_back(undecided("p2002.anti-phase", "Two metronomes in anti-phase leave the platform still and swing at ω₀ = √(m g r/I)", "Pantaleone 2002",
                                     "no release locked in anti-phase"));
      oh::Workload& w = r.workload;
      w.duration = settle;
      w.samples_in = static_cast<double>(p.count);  // the release angles set
      w.samples_out = static_cast<double>(corr_steps * p.count);  // the angles read over the correlation window
      w.bits_in = 8.0 * static_cast<double>(p.count), w.bits_out = 1;
      // a digital machine integrating the same equations: settle/dt steps × 4 stages × about (60 N + 20) flops
      // (each pendulum's sine, cosine and escapement, the platform's Schur row)
      w.digital_operations = settle / dt * 4 * (60.0 * static_cast<double>(p.count) + 20);
      w.digital_memory_bits = 0;
      w.source = "mechanical.metronomes, deterministic";
      r.limits = {"the escapement's energy is internal to the model (a smooth van der Pol torque): the core and the drive are not booked",
                  "rigid pendula on a rigid platform; no noise; two platforms (chimeras) not built"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- phononic: the resonant filter -------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.resonant-filter";
    e.family = "mechanical", e.substrate = "locally resonant phononic chain", e.title = "A chain of resonators stops a band of vibration";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/phononic.hpp";
    e.model = "N cells of a mass carrying a resonator, joined by springs, on physis::mechanics's lattices (Liu et al. 2000; Huang, Sun and Huang 2009)";
    e.about = "The chain's forced response is computed across frequency: in the band where the effective mass is negative the wave "
              "falls by e^{−κ} per cell, as the local-resonance law says, and the chain filters that band out.";
    e.sources = {"Huang 2026, ch. 26", "Liu et al. 2000, Science 289, 1734", "Huang, Sun and Huang 2009"};
    e.task = "a band-stop filter";
    e.profile = e.id;
    e.params = {
        {"k", "coupling spring k", "N/m", 1.0, 0.2, 5.0, false, true, ""},
        {"m0", "cell mass m₀", "kg", 1.0, 0.2, 5.0, false, true, ""},
        {"mr", "resonator mass m_r", "kg", 0.5, 0.05, 2.0, false, true, ""},
        {"kr", "resonator spring k_r", "N/m", 1.0, 0.2, 5.0, false, true, ""},
        {"cells", "cells N", "", 60, 5, 200, true, false, ""},
        {"damping", "Rayleigh mass damping", "1/s", 0.01, 0.0, 0.1, false, false, "for the transmission sweep"},
        {"points", "frequencies", "", 80, 20, 200, true, false, ""},
    };
    e.run = [](const Args& a) {
      const me::ResonantFilter f{a("k"), a("m0"), a("mr"), a("kr"), a.count("cells")};
      const auto band = f.stop_band();
      const double om = 0.5 * (band.first + band.second), kappa = f.attenuation(om);
      const double T = f.transmission(om), N = static_cast<double>(f.cells);
      const double law = -kappa * (N - 1);
      const std::size_t np = a.count("points");
      const double wmax = 1.5 * band.second, wmin = 0.05 * band.first;
      std::vector<double> om_s, tr, lw;
      Field fld;
      fld.id = "profile", fld.title = "log₁₀ of the amplitude along the chain (rows: frequency from low to high)", fld.unit = "log₁₀ |u|";
      fld.cols = 2 * f.cells;
      for (std::size_t i = 0; i < np; i++) {
        const double w = wmin + (wmax - wmin) * static_cast<double>(i) / static_cast<double>(np - 1);
        om_s.push_back(w), tr.push_back(f.transmission(w, a("damping"), 0));
        const double kw = (w > band.first && w < band.second) ? f.attenuation(w) : 0.0;
        lw.push_back(std::exp(-kw * (N - 1)));
        if (i % std::max<std::size_t>(1, np / 40) == 0) {
          const auto prof = f.profile(w);
          for (std::size_t s = 0; s < fld.cols; s++) fld.values.push_back(std::log10(std::max(std::abs(s < prof.size() ? prof[s] : 0.0), 1e-300)));
          fld.rows++;
        }
      }
      const double f0 = me::resonator_frequency_hz(490, 0.125);

      Result r;
      r.summary = "The band from " + text(band.first) + " to " + text(band.second) + " rad/s is stopped: at its centre the chain transmits " + text(T) + ".";
      r.values = {value("band_lo", "stop band, lower edge", band.first, "rad/s"), value("band_hi", "stop band, upper edge", band.second, "rad/s"),
                  value("kappa", "attenuation per cell at the centre", kappa), value("transmission", "transmission at the centre", T),
                  value("law", "the law's e^{−κ(N−1)}", std::exp(law)), value("f0", "ch. 26's plate resonator √(k_r/m₀)/2π", f0, "Hz", "k_r = 490 N/m, m₀ = 0.125 kg")};
      Series s = series("transmission", "transmission across frequency, and the local-resonance law in the band", "ω", "rad/s", om_s, "|u_N / u_1|", "",
                        {"chain (damped)", "law e^{−κ(N−1)}"}, {tr, lw});
      s.log_y = true;
      r.series.push_back(s);
      r.fields.push_back(fld);
      r.claims.push_back(claim("ch26.stop-band", "In its band of negative effective mass a locally resonant chain transmits e^{−κ(N−1)}", "Huang 2026, ch. 26",
                               std::abs(std::log(T) / law - 1) < 0.02, "ln T = " + text(std::log(T)) + " against −κ(N − 1) = " + text(law) + " (criterion 2%)"));
      r.claims.push_back(claim("ch26.resonator", "The plate's resonators stand at 9.96 Hz", "Huang 2026, ch. 26", std::abs(f0 - 9.96) < 5e-3,
                               "√(490/0.125)/2π = " + text(f0) + " Hz"));
      oh::Workload& w = r.workload;
      w.duration = 2 * std::numbers::pi / om;  // one period of a wave at the band's centre
      w.samples_in = 0, w.samples_out = 0;     // the vibration enters and leaves as vibration
      // a digital band-stop filter: a second-order section per sample, five multiplies and four adds
      w.digital_operations = 9;
      w.digital_memory_bits = 2 * 32;
      w.source = "mechanical.resonant-filter, deterministic";
      r.limits = {"scalar displacements, linear springs; the wave's own energy is the signal's, not a computation's: the core is not booked",
                  "a digital baseline would also need the vibration sensed and converted, which it is not charged here"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- phononic: the topological wall ------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.topological-wall";
    e.family = "mechanical", e.substrate = "topological phononic lattices", e.title = "A wall mode and its protection";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/phononic.hpp";
    e.model = "a two-spring (Su–Schrieffer–Heeger) chain with a domain wall and a valley-Hall honeycomb ribbon of masses, on physis::mechanics (Xiao, Yao and Niu 2007; Ma and Shvets 2016)";
    e.about = "The two-spring chain holds a mode at its wall. Disorder of the springs that keeps the diagonal leaves the mode where it "
              "was; disorder of the masses moves it. The valley fluxes of two honeycomb domains are compared with the unit "
              "difference ch. 26 states, and the ribbon's wall modes are traced across the gap.";
    e.sources = {"Huang 2026, ch. 26", "Xiao, Yao and Niu 2007", "Ma and Shvets 2016"};
    e.task = "a protected channel";
    e.profile = e.id;
    e.params = {
        {"k1", "weak spring k₁", "N/m", 1.0, 0.2, 2.0, false, false, ""},
        {"k2", "strong spring k₂", "N/m", 2.0, 0.5, 5.0, false, false, ""},
        {"sites", "half-length p", "", 10, 3, 40, true, false, "sites 0 … 4p, the wall at 2p"},
        {"spring_disorder", "spring (chiral) disorder", "", 0.2, 0.0, 0.5, false, false, "relative spread of every spring"},
        {"mass_disorder", "mass disorder", "", 0.05, 0.0, 0.3, false, false, "relative spread of every mass"},
        {"contrast", "honeycomb mass contrast", "", 0.16, 0.01, 0.5, false, false, "ch. 26's 0.16"},
        {"rows", "ribbon rows", "", 24, 8, 40, true, false, ""},
        {"seed", "seed", "", 1, 0, 1000, true, false, "the disorder"},
    };
    e.run = [](const Args& a) {
      me::SshWall wall{a("k1"), a("k2"), 1.0, a.count("sites")};
      wall.seed = a.count("seed");
      const auto clean = wall.wall_mode();
      const double target = std::sqrt(wall.build().diagonal / wall.m);
      wall.chiral_disorder = a("spring_disorder");
      const auto chiral = wall.wall_mode();
      const double chiral_target = std::sqrt(wall.build().diagonal / wall.m);
      wall.chiral_disorder = 0, wall.mass_disorder = a("mass_disorder");
      const auto massy = wall.wall_mode();
      const double shift_chiral = std::abs(chiral.first / chiral_target - 1), shift_mass = std::abs(massy.first / target - 1);
      const double cst = a("contrast");
      const double vu = me::valley_flux(physis::mechanics::honeycomb(1.0, 1 + cst / 2, 1 - cst / 2));
      const double vd = me::valley_flux(physis::mechanics::honeycomb(1.0, 1 - cst / 2, 1 + cst / 2));
      me::ValleyRibbon rb{1.0, 1 + cst / 2, 1 - cst / 2, a.count("rows"), true};
      const auto gap = rb.bulk_gap();
      std::vector<double> th, fr;
      const int nth = 60;
      for (int i = 0; i < nth; i++) {
        const double t = 2 * std::numbers::pi * i / nth;
        for (const auto& m : rb.modes(t))
          if (m.frequency > gap.first && m.frequency < gap.second && m.near_wall > 0.5) th.push_back(t), fr.push_back(m.frequency);
      }
      std::vector<double> site, u0, u1, u2;
      for (std::size_t i = 0; i < wall.sites(); i++) site.push_back(static_cast<double>(i)), u0.push_back(clean.second[i]), u1.push_back(chiral.second[i]), u2.push_back(massy.second[i]);

      Result r;
      r.summary = "Spring disorder moves the wall mode by " + text(shift_chiral) + " and mass disorder by " + text(shift_mass) + "; the valley fluxes differ by " +
                  text(std::abs(vu - vd)) + ".";
      r.values = {value("wall", "wall mode, clean", clean.first, "rad/s"), value("shift_springs", "relative shift under spring disorder", shift_chiral),
                  value("shift_masses", "relative shift under mass disorder", shift_mass), value("flux", "difference of the valley fluxes", std::abs(vu - vd)),
                  value("gap_lo", "ribbon bulk gap, lower edge", gap.first, "rad/s"), value("gap_hi", "ribbon bulk gap, upper edge", gap.second, "rad/s"),
                  value("wall_modes", "wall-localised modes found in the gap", static_cast<double>(fr.size()))};
      r.series.push_back(series("shape", "the wall mode's shape", "site", "", site, "u", "", {"clean", "spring disorder", "mass disorder"}, {u0, u1, u2}));
      if (!th.empty()) {
        Series s = series("ribbon", "wall-localised modes of the ribbon in the bulk gap", "θ", "rad", th, "ω", "rad/s", {"wall modes"}, {fr});
        s.kind = "points";
        r.series.push_back(s);
      }
      r.claims.push_back(claim("ch26.protection", "The wall mode is protected against disorder", "Huang 2026, ch. 26", shift_chiral < 1e-3 && shift_mass < 1e-3,
                               "relative shift " + text(shift_chiral) + " under " + text(a("spring_disorder") * 100) + "% spring disorder, " + text(shift_mass) +
                                   " under " + text(a("mass_disorder") * 100) + "% mass disorder (criterion 10⁻³): the protection is the chiral symmetry's"));
      r.claims.push_back(claim("ch26.valley", "The two domains' valley fluxes differ by one", "Huang 2026, ch. 26", std::abs(std::abs(vu - vd) - 1) < 0.02,
                               "at contrast " + text(cst) + " they differ by " + text(std::abs(vu - vd)) + " (criterion 2%)"));
      oh::Workload& w = r.workload;
      w.duration = 2 * std::numbers::pi / clean.first;  // one period of the wall mode
      w.samples_in = 0, w.samples_out = 0;
      w.digital_operations = -1;  // a waveguide carries a signal; no digital computation stands for it
      w.source = "mechanical.topological-wall, seed " + std::to_string(wall.seed);
      r.limits = {"scalar lattices; no plate, bends or time-domain transmission", "a channel, not a computation: no digital baseline and no core energy"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- stochastic resonance ----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.stochastic-resonance";
    e.family = "mechanical", e.substrate = "bistable element under noise", e.title = "Noise makes a weak load legible";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/stochastic_resonance.hpp";
    e.model = "dx = (x − x³ + A cos ωτ) dτ + √(2D) dW (Benzi, Sutera and Vulpiani 1981; Gammaitoni et al. 1998), Euler–Maruyama ensembles and the periodic Fokker–Planck solution";
    e.about = "A subthreshold periodic load drives an overdamped bistable element. Over a sweep of the noise D the spectral SNR of "
              "the readout sign x (as EC17 measures it, on whole periods, averaged over realisations) and the exact amplitude of "
              "⟨sign x⟩ are computed, and their optima set against EC17's.";
    e.sources = {"Huang 2026, ch. 80 and 29; suite EC17", "Gammaitoni et al. 1998, Rev. Mod. Phys. 70, 223", "McNamara and Wiesenfeld 1989, Phys. Rev. A 39, 4854"};
    e.task = "detecting a weak periodic load";
    e.profile = e.id;
    e.params = {
        {"amplitude", "drive A", "", 0.22, 0.02, 0.38, false, false, "subthreshold below 2/(3√3) = 0.385"},
        {"frequency", "drive frequency f", "1/τ", 0.025, 0.015, 0.1, false, true, ""},
        {"d_lo", "lowest noise D", "", 0.05, 0.02, 0.3, false, true, ""},
        {"d_hi", "highest noise D", "", 0.6, 0.2, 1.5, false, true, ""},
        {"points", "noise levels", "", 8, 4, 10, true, false, ""},
        {"runs", "realisations", "", 8, 4, 24, true, false, "the domain's README reports 48"},
        {"periods", "periods per record", "", 32, 8, 40, true, false, ""},
        {"time_unit", "time unit γ/k₂", "s", 1e-3, 1e-6, 1.0, false, true, "declared; turns τ into seconds"},
        {"seed", "seed", "", 17, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      me::BistableNoise p;
      p.amplitude = a("amplitude"), p.frequency = a("frequency");
      const std::size_t np = a.count("points"), runs = a.count("runs"), periods = a.count("periods");
      const double lo = a("d_lo"), hi = std::max(a("d_hi"), 1.5 * a("d_lo")), sample = 0.5, dt = 0.01;
      const std::uint64_t seed = a.count("seed");
      std::vector<double> D, snr_db, amp;
      double best_d = 0, best = -1e300, best_amp_d = 0, best_amp = -1;
      for (std::size_t i = 0; i < np; i++) {
        const double d = lo * std::pow(hi / lo, static_cast<double>(i) / static_cast<double>(np - 1));
        me::BistableNoise q = p;
        q.noise = d;
        const auto s = me::spectral_snr(q, runs, periods, 2, dt, sample, seed);
        me::FokkerPlanck fp(q, 240);
        const double am = fp.periodic(3, 2, 1200).sign_amplitude();
        const double db = 10 * std::log10(std::max(s.ratio, 1e-300));
        D.push_back(d), snr_db.push_back(db), amp.push_back(am);
        if (db > best) best = db, best_d = d;
        if (am > best_amp) best_amp = am, best_amp_d = d;
      }
      const double step = std::pow(hi / lo, 1.0 / static_cast<double>(np - 1));

      Result r;
      r.summary = "The SNR is largest, " + text(best) + " dB, at D = " + text(best_d) + "; the response amplitude at D = " + text(best_amp_d) + ".";
      r.values = {value("best_snr", "largest spectral SNR", best, "dB"), value("best_d", "noise at the largest SNR", best_d),
                  value("best_amp", "largest amplitude of ⟨sign x⟩", best_amp), value("best_amp_d", "noise at the largest amplitude", best_amp_d),
                  value("kramers", "Kramers's rate at the best SNR", me::kramers_rate(best_d), "1/τ")};
      Series s1 = series("snr", "spectral SNR of sign x against the noise", "D", "", D, "SNR", "dB", {"SNR"}, {snr_db});
      s1.log_x = true;
      r.series.push_back(s1);
      Series s2 = series("amplitude", "first harmonic of ⟨sign x⟩ (Fokker–Planck) against the noise", "D", "", D, "amplitude", "", {"|⟨sign x⟩₁|"}, {amp});
      s2.log_x = true;
      r.series.push_back(s2);
      const bool near40 = best_d / 0.40 < step && 0.40 / best_d < step;
      r.claims.push_back(claim("ec17.optimum", "The SNR is largest at D* = 0.40", "Huang 2026, ch. 80, suite EC17", near40,
                               "on a grid of ratio " + text(step) + " the SNR is largest at D = " + text(best_d) + " (" + text(best) + " dB), the response amplitude at D = " + text(best_amp_d)));
      r.claims.push_back(claim("ec17.gain", "At its optimum the SNR reaches +47 dB", "Huang 2026, ch. 80, suite EC17", std::abs(best - 47) <= 3,
                               "largest SNR " + text(best) + " dB over " + std::to_string(runs) + " realisations of " + std::to_string(periods) + " periods (criterion ±3 dB)"));
      const double T = 1 / p.frequency;
      oh::Workload& w = r.workload;
      w.duration = static_cast<double>(periods) * T * a("time_unit");
      w.samples_in = 0;  // the load is the signal itself, not encoded
      w.samples_out = static_cast<double>(periods) * T / sample;  // the sign read every half unit of τ
      w.bits_out = w.samples_out;
      w.digital_operations = 4 * w.samples_out;  // a lock-in on the samples: two multiply–accumulates each
      w.digital_memory_bits = 0;
      w.source = "mechanical.stochastic-resonance, seed " + std::to_string(seed);
      r.limits = {"overdamped, white noise, a symmetric well; the element's dissipation is not computed, so the core is not booked",
                  "the noise is thermal and costs nothing; at a declared cell's scale it would be far smaller than here"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- transition waves --------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.transition-waves";
    e.family = "mechanical", e.substrate = "bistable lattice with transition waves", e.title = "Fronts meeting at a junction compute OR or AND";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/transition_waves.hpp";
    e.model = "overdamped bistable chains γ u̇ = −V′(u) + Σ k (u_j − u_i) joined at a junction (Nadkarni, Daraio and Kochmann 2014; Raney et al. 2016), by Runge–Kutta with the dissipation carried";
    e.about = "Two input chains and one output chain meet at a site. An input set to 1 launches a front that switches cells as it "
              "goes, paid for by the energy stored in them. Below the critical tilt α_c the junction lets one front through (OR); "
              "above it only two fronts together pass (AND). The four rows are run and the energy the fronts release is booked.";
    e.sources = {"Huang 2026, ch. 25", "Nadkarni, Daraio and Kochmann 2014", "Raney et al. 2016, PNAS 113, 9722"};
    e.task = "a two-input gate";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"alpha", "tilt α", "", 0.343, 0.2, 0.45, false, false, "the barrier's place; α_c ≈ 0.373 for one front into two branches"},
        {"k", "coupling k", "β", 16, 6, 32, false, false, "in units of a cell's stiffness"},
        {"duration", "time allowed", "γ/β", 1200, 300, 2000, false, false, ""},
        {"beta", "cell energy scale β", "J", 1e-3, 1e-9, 1.0, false, true, "declared: a cell's stiffness times its travel squared"},
        {"time_unit", "time unit γ/β", "s", 1e-3, 1e-6, 1.0, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      const double alpha = a("alpha"), k = a("k"), dur = a("duration"), dt = 0.6 / k;
      const auto L = static_cast<std::size_t>(14 * std::sqrt(k / 0.34));
      const double ac = me::critical_tilt(1, 2);
      int row = 0;
      bool is_or = true, is_and = true;
      double heat_sum = 0, u_out11 = 0;
      std::vector<double> rows, heat, outs;
      for (int x = 0; x < 2; x++)
        for (int y = 0; y < 2; y++) {
          auto j = me::transition_junction(2, 1, L, k, 1.0, alpha, 0.0, 1.0);  // junction_gate's network, its dissipation kept
          j.network.clamp(j.far_end(0), x ? 1.0 : 0.0);
          j.network.clamp(j.far_end(1), y ? 1.0 : 0.0);
          j.network.run(dur, dt);
          const double uo = j.network.u(j.far_end(2));
          const bool out = uo > 0.5;
          is_or = is_or && out == (x || y), is_and = is_and && out == (x && y);
          heat_sum += j.network.dissipated();
          if (x && y) u_out11 = uo;
          rows.push_back(row++), heat.push_back(j.network.dissipated()), outs.push_back(out ? 1.0 : 0.0);
        }
      const double mean_heat = 0.25 * heat_sum * a("beta");
      const bool blocks = me::junction_blocks(alpha, 1, 2);
      const double linear = std::exp(-me::linear_decay(k, alpha) * static_cast<double>(L));

      Result r;
      r.summary = std::string("At α = ") + text(alpha) + " the junction computes " + (is_or ? "OR" : is_and ? "AND" : "neither OR nor AND") + " (α_c = " + text(ac) + ").";
      r.values = {value("alpha_c", "critical tilt α_c", ac), value("heat", "mean energy released per evaluation", mean_heat, "J"),
                  value("length", "sites per branch", static_cast<double>(L)), value("u11", "output's far end after (1, 1)", u_out11),
                  value("linear", "a linear chain's carriage e^{−κL}", linear, "", "the same held displacement through a chain of the well's curvature")};
      Series s1;
      s1.id = "rows", s1.title = "the output of each row (00, 01, 10, 11)", s1.kind = "bars", s1.x = rows, s1.names = {"output"}, s1.ys = {outs};
      s1.x_label = "row", s1.y_label = "output bit";
      r.series.push_back(s1);
      Series s2;
      s2.id = "heat", s2.title = "energy released by each row", s2.kind = "bars", s2.x = rows, s2.names = {"β"}, s2.ys = {heat};
      s2.x_label = "row", s2.y_label = "β";
      r.series.push_back(s2);
      r.claims.push_back(claim("ch25.regeneration", "A front of bistable cells carries a signal along a chain without loss", "Huang 2026, ch. 25", u_out11 > 0.5,
                               "after (1, 1) the output's far end stands at u = " + text(u_out11) + " after " + std::to_string(L) + " sites, where a linear chain carries " + text(linear)));
      r.claims.push_back(claim("tw.junction", "One front into two branches is blocked above α_c, so a junction computes OR below α_c and AND above it",
                               "transition_waves.hpp's continuum law (after Nadkarni, Daraio and Kochmann 2014)", blocks ? is_and : is_or,
                               "at α = " + text(alpha) + " (α_c = " + text(ac) + ") the law predicts " + (blocks ? "AND" : "OR") + "; the lattice computes " +
                                   (is_or ? "OR" : is_and ? "AND" : "neither")));
      oh::Workload& w = r.workload;
      w.duration = dur * a("time_unit");
      w.core_energy = mean_heat;  // the stored energy the fronts release, averaged over the four rows
      w.delivered_power = 0;      // the inputs are held by ideal actuators that do no work while they hold
      w.samples_in = 2, w.samples_out = 1, w.bits_in = 2, w.bits_out = 1;
      w.erased_bits = 1;          // two bits in, one out
      w.digital_operations = 1;   // one logic operation
      w.digital_memory_bits = 0;
      w.source = "mechanical.transition-waves, deterministic";
      r.limits = {"the chains must be reset after use, at a cost of at least ΔV per cell switched, which is not simulated and not booked",
                  "one degree of freedom per cell; continuum thresholds carry an error of order β/k"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- fatigue -----------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "mechanical.fatigue";
    e.family = "mechanical", e.substrate = "fatigued bistable hinge", e.title = "A crack wears down a latch";
    e.header = "substrates/mechanical/include/physical_computing/mechanical/fatigue.hpp";
    e.model = "an edge crack grown by Paris and Erdogan's law in a snap-through hinge whose k₂ and k₄ scale with the intact ligament (ch. 29)";
    e.about = "Each snap loads the hinge by a stress range; the crack's depth over the damage fraction toward the logic depth gives "
              "the latch's retention, set against ch. 29's Palmgren–Miner bound. The life in snaps is the number of writes a latch "
              "can make before its threshold falls to the floor.";
    e.sources = {"Huang 2026, ch. 29", "Paris and Erdogan 1963"};
    e.task = "one write of a wearing latch";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"a0", "initial crack a₀/h", "", 1e-3, 1e-5, 1e-2, false, true, ""},
        {"stress", "stress range Δσ", "MPa", 200, 20, 600, false, true, "per snap"},
        {"m", "Paris exponent m", "", 3.0, 2.2, 5.0, false, false, ""},
        {"C", "Paris coefficient C", "m/cycle per (MPa√m)^m", 1e-11, 1e-13, 1e-9, false, true, "declared within ch. 29's ranges"},
        {"thickness", "hinge thickness h", "m", 1e-3, 1e-5, 1e-2, false, true, "declared"},
        {"floor", "retention floor", "", 0.8, 0.5, 0.95, false, false, "ch. 29's 80%"},
        {"cycle_time", "time of one write", "s", 1.0, 1e-3, 100, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      const me::ParisLaw paris{a("C"), a("m"), 1.12};
      const double h = a("thickness"), a0 = a("a0") * h, depth = me::logic_depth(a("floor")), al = depth * h;
      const double life = paris.cycles(a0, al, a("stress"));
      auto retention_at = [&](double D) {  // the depth at damage fraction D and its retention through the cell's snap force
        const double S = paris.s(a0) - D * (paris.s(a0) - paris.s(al));
        return me::snap_retention(me::QuarticWell{}, paris.depth_at(S) / h);
      };
      std::vector<double> Ds, ret, bound;
      bool holds = true;
      for (int i = 0; i <= 100; i++) {
        const double D = i / 100.0;
        Ds.push_back(D), ret.push_back(retention_at(D)), bound.push_back(me::monograph_miner_bound(D, paris.m));
        holds = holds && ret.back() <= bound.back() + 1e-15;
      }
      double lo = 0, hi = 1;
      for (int k = 0; k < 60; k++) {
        const double mid = 0.5 * (lo + hi);
        (retention_at(mid) <= me::monograph_miner_bound(mid, paris.m) ? lo : hi) = mid;
      }
      const double end_by_bound = 1 - std::pow(a("floor"), paris.m / 4);
      const double law_err = std::abs(me::snap_retention(me::QuarticWell{}, me::logic_depth(0.8)) - std::pow(1 - me::logic_depth(0.8), 4));
      const me::QuarticWell cell;

      Result r;
      r.summary = "The latch makes " + text(life) + " writes before its threshold falls to " + text(a("floor") * 100) + "%; ch. 29's Miner bound fails from D = " + text(0.5 * (lo + hi)) + ".";
      r.values = {value("life", "writes in a life", life), value("life_s", "the life at the declared write time", life * a("cycle_time"), "s"),
                  value("depth", "logic depth a/h", depth), value("first_fail", "damage fraction where the Miner bound first fails", 0.5 * (lo + hi)),
                  value("end_by_bound", "where the bound's criterion ends the life", end_by_bound), value("retention_there", "retention at that damage", retention_at(end_by_bound)),
                  value("snap", "energy of one snap, 3ΔU L₀", cell.dead_load_snap_dissipation(), "J")};
      r.series.push_back(series("miner", "retention against the damage fraction, and ch. 29's bound", "damage fraction D", "", Ds, "retention", "",
                                {"retention (Paris)", "bound (1 − D)^{4/m}"}, {ret, bound}));
      r.claims.push_back(claim("ch29.depth", "Retention falls to 80% at a/h = 0.05426", "Huang 2026, ch. 29", std::abs(me::logic_depth(0.8) - 0.05426) < 5e-6,
                               "1 − 0.8^{1/4} = " + text(me::logic_depth(0.8))));
      r.claims.push_back(claim("ch29.retention", "A crack of depth a leaves (1 − a/h)⁴ of the snap threshold", "Huang 2026, ch. 29", law_err < 1e-12,
                               "through the cell's snap force with k₂ and k₄ scaled, at the logic depth: difference " + text(law_err)));
      r.claims.push_back(claim("ch29.miner", "Retention stays below the Palmgren–Miner bound (1 − D)^{4/m}", "Huang 2026, ch. 29", holds,
                               "the bound first fails at D = " + text(0.5 * (lo + hi)) + "; its criterion ends the life at D = " + text(end_by_bound) + ", where retention is still " +
                                   text(retention_at(end_by_bound))));
      oh::Workload& w = r.workload;
      w.duration = a("cycle_time");
      w.core_energy = cell.dead_load_snap_dissipation();  // EC4's cell snapped by a dead load
      w.delivered_power = 0;
      w.samples_in = 1, w.samples_out = 1, w.bits_in = 1, w.bits_out = 1;
      w.erased_bits = 1;
      w.digital_operations = 1;
      w.digital_memory_bits = 8;
      w.source = "mechanical.fatigue, deterministic";
      r.limits = {"the life computed here cannot be given to the account: the profile's declared lifetime spreads the embodied energy, not this one",
                  "linear-elastic fracture with no threshold, closure or plastic zone; one edge crack; creep left out"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
