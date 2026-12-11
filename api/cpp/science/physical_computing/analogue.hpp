// The analogue-electronics family's experiments (substrates/analogue-electronics/; ADR 0223), after the photonics adapter.
//
//   analogue.lorenz-machine    Lorenz's system compiled onto an electronic analogue computer (Shannon's GPAC as a
//                              netlist), with finite op-amp gain, component tolerance and the rails: its Lyapunov
//                              spectrum against the monograph's (ch. 80, EC17 Part A), the clipping it suffers and when
//                              it leaves the ideal trajectory; one run of the trajectory over a horizon.
//   analogue.oscillator-ising  an oscillator Ising machine annealing a random MAX-CUT instance under the protocol's
//                              ramp of the second-harmonic injection, beside a frozen start: the probability of the
//                              maximum cut, the freezing threshold and ch. 37's ETS₉₉; one anneal, repeated to 99%.
//   analogue.reservoir         a continuous-time recurrent network of leaky integrators and tanh amplifiers on NARMA-10,
//                              beside its linear twin and a delay line (tyche::learning::compare), with its memory
//                              capacity and its conditional Lyapunov exponent (EC17 Part B); one series.
//
// The adapter computes nothing of its own: the runs are the domain's, the readouts tyche's, the spectra physis's. It
// draws the random graph of the oscillator machine as the family's check does.
#pragma once

#include "experiment.hpp"

#include <physical_computing/analogue/analogue_computer.hpp>
#include <physical_computing/analogue/chaotic_reservoir.hpp>
#include <physical_computing/analogue/oscillator_ising.hpp>

#include <calx/linalg/eigen.hpp>
#include <calx/random/stream.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/statistical_mechanics/ising.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace analogue_detail {

inline std::string fixed(double x, int digits = 4) {
  const double s = std::pow(10.0, digits);
  return Json::number_text(std::round(x * s) / s);
}

// x to `digits` significant figures, for the words of a summary or a claim.
inline std::string sig(double x, int digits = 4) {
  char b[32];
  std::snprintf(b, sizeof b, "%.*g", digits, x);
  return b;
}

}  // namespace analogue_detail

inline void add_analogue(Catalogue& c) {
  namespace an = ::physical_computing::analogue;
  namespace sm = physis::statistical_mechanics;
  namespace dyn = physis::dynamics;
  namespace learn = tyche::learning;
  using analogue_detail::fixed;
  using analogue_detail::sig;

  // ---- the analogue computer running Lorenz ------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "analogue.lorenz-machine";
    e.family = "analogue", e.substrate = "electronic analogue computer", e.title = "An analogue computer runs Lorenz's system";
    e.header = "substrates/analogue-electronics/include/physical_computing/analogue/analogue_computer.hpp";
    e.model = "Shannon's general-purpose analogue computer as a netlist of summing integrators, multipliers and potentiometers in machine units, compiled from Lorenz's polynomials by amplitude and time scaling, with the op-amp's finite DC gain, component tolerance and the rails (Shannon 1941; Ulmann 2022)";
    e.about = "Lorenz's system is compiled at a fraction of its fastest realisable speed and run on the machine. Its Lyapunov "
              "spectrum (physis) is held to the monograph's, its trajectory run against the rails with every clipped step counted, "
              "and its departure from the ideal machine timed. Finite op-amp gain leaks the integrators and slows the chaos.";
    e.sources = {"Huang 2026, ch. 80 (EC17, Part A)", "Shannon 1941, J. Math. Phys. 20, 337", "Ulmann 2022, Analog and Hybrid Computer Programming"};
    e.task = "Lorenz's trajectory over a horizon";
    e.profile = "analogue.lorenz-machine";
    e.rule = "none";
    e.params = {
        {"speed", "speed as a fraction of the fastest", "", 1.0, 0.1, 1.0, false, false, "the fastest keeps every weight within the largest gain, 10"},
        {"tau", "integrator time constant τ = R₀C", "s", 1e-3, 1e-6, 1.0, false, true, "the check's 1 ms"},
        {"dc_gain", "op-amp DC gain A₀", "", 0, 0, 1e6, false, false, "0 for an ideal op-amp; 10² destroys the chaos"},
        {"tolerance", "component tolerance σ_tol", "", 0, 0, 0.05, false, false, "each weight and τ drawn once"},
        {"bound_x", "declared bound on x", "", 25, 8, 50, false, false, "Lorenz's attractor reaches about 20; smaller bounds clip at the rails"},
        {"horizon", "trajectory horizon", "time units", 20, 2, 100, false, false, "the run that is booked"},
        {"lyapunov_time", "time the exponents are averaged over", "time units", 600, 50, 2000, false, true, "the check's 600"},
        {"opamp_power", "power per op-amp", "W", 0.045, 1e-4, 0.1, false, true, "declared, illustrative: ±15 V at 1.5 mA (README §5.2), not a datasheet's"},
        {"seed", "seed of the components' draw", "", 0, 0, 1000, true, false, "used when the tolerance is not 0"},
    };
    e.run = [](const Args& a) {
      const auto P = an::lorenz_system();
      const std::vector<double> bounds = {a("bound_x"), 35, 60};
      const std::vector<double> start = {1, 1, 20};
      const double tau = a("tau");
      const double speed = a("speed") * an::fastest_speed(P, bounds, tau, 10);
      const auto comp = an::compile(P, bounds, start, speed, tau);
      auto options = [&](bool ideal) {
        an::MachineOptions o;
        o.time_constant = tau, o.step = 1e-3 / speed, o.opamp_power = a("opamp_power"), o.seed = a.count("seed");
        o.nonideal.saturation = true;
        if (!ideal) {
          if (a("dc_gain") > 0) o.nonideal.dc_gain = a("dc_gain");
          o.nonideal.tolerance = a("tolerance");
        }
        return o;
      };
      an::AnalogueComputer m(comp.netlist, options(false), comp.scaling), ideal(comp.netlist, options(true), comp.scaling);

      // the spectrum, per problem time unit (the check's settings)
      dyn::LyapunovOptions lo;
      lo.step = 0.01 / speed, lo.transient = 20 / speed, lo.time = a("lyapunov_time") / speed;
      auto f = [&](double t, const an::State& z, an::State& dz) { m.field(t, z, dz); };
      const auto sp = dyn::lyapunov_spectrum(f, m.state(), lo);
      std::vector<double> lam(sp.exponents.size());
      for (std::size_t i = 0; i < lam.size(); i++) lam[i] = sp.exponents[i] / speed;
      const double dky = dyn::kaplan_yorke(lam);
      const double sum = lam[0] + lam[1] + lam[2];

      // the trajectory against the rails, and its departure from the ideal machine
      const double horizon = a("horizon");
      std::vector<an::State> ref;
      ideal.run(horizon / speed, [&](double, const an::State& p) { ref.push_back(p); });
      std::vector<double> xs, zs;
      double apart = -1;
      std::size_t k = 0;
      m.run(horizon / speed, [&](double t, const an::State& p) {
        xs.push_back(p[0]), zs.push_back(p[2]);
        if (apart < 0 && k < ref.size()) {
          double d = 0;
          for (int i = 0; i < 3; i++) d = std::max(d, std::fabs(p[i] - ref[k][i]));
          if (d > 1) apart = t;
        }
        k++;
      });
      const std::size_t opamps = m.netlist().operational_amplifiers();

      Result r;
      r.summary = "The machine runs Lorenz at " + fixed(speed, 1) + " time units per second with λ₁ = " + fixed(lam[0], 4) + " (the monograph's 0.912278) and D_KY = " +
                  fixed(dky, 4) + "; " + std::to_string(m.saturated_steps()) + " steps clipped at the rails" +
                  (apart >= 0 ? ", and it leaves the ideal machine by one unit at t = " + fixed(apart, 2) + "." : ", and it stays within one unit of the ideal machine.");
      r.values = {value("lambda1", "largest Lyapunov exponent λ₁", lam[0], "per time unit"),
                  value("lambda3", "most contracting exponent λ₃", lam[2], "per time unit"),
                  value("dky", "Kaplan–Yorke dimension", dky),
                  value("sum", "sum of the exponents", sum, "per time unit", "ideal: −(σ + 1 + b) = −13.667"),
                  value("speed", "speed", speed, "time units/s", std::to_string(opamps) + " op-amps, " + std::to_string(m.netlist().multipliers()) + " multipliers"),
                  value("clipped", "steps clipped at the rails", static_cast<double>(m.saturated_steps()), "", "largest excursion " + fixed(m.largest_excursion(), 3)),
                  value("energy", "energy per problem time unit", m.energy_per_problem_time(), "J", "at the declared op-amp power")};
      if (apart >= 0) r.values.push_back(value("apart", "time it leaves the ideal machine by one unit", apart, "time units"));
      std::vector<std::vector<double>> zz = {zs};
      Series s = series("attractor", "the machine's trajectory, x against z (problem units)", "x", "", xs, "z", "", {"trajectory"}, zz);
      s.kind = "points";
      r.series.push_back(s);
      r.claims.push_back(claim("ec17.lambda1", "Lorenz's largest Lyapunov exponent is 0.912278 (within 0.02 for a finite-time estimate)", "Huang 2026, ch. 80, EC17 Part A",
                               std::fabs(lam[0] - 0.912278) <= 0.02, "λ₁ = " + fixed(lam[0], 5) + " over " + fixed(a("lyapunov_time"), 0) + " time units"));
      r.claims.push_back(claim("ec17.dky", "Lorenz's Kaplan–Yorke dimension is 2.061917 (within 0.01)", "Huang 2026, ch. 80, EC17 Part A",
                               std::fabs(dky - 2.061917) <= 0.01, "D_KY = " + fixed(dky, 5) + " from (" + fixed(lam[0], 4) + ", " + fixed(lam[1], 4) + ", " + fixed(lam[2], 4) + ")"));

      oh::Workload& w = r.workload;
      w.duration = horizon / speed;
      w.core_energy = m.power() * w.duration;  // the op-amps at their declared power over the run
      // the three initial conditions and every potentiometer set by a 12-bit DAC
      w.samples_in = 3.0 + static_cast<double>(m.netlist().potentiometers()), w.bits_in = 12 * w.samples_in;
      // the three outputs sampled 100 times per problem time unit by a 12-bit ADC
      w.samples_out = 3 * 100 * horizon, w.bits_out = 12 * w.samples_out;
      w.erased_bits = 0;  // a continuous machine erases nothing; the readout's floor is booked at the converters
      w.memory_bits = w.bits_out;
      // the check's count: a Runge–Kutta step of Lorenz is 33 multiplications and 32 additions in 32-bit floats, at 100
      // steps per time unit; the trajectory written out as 32-bit words
      w.digital_operations = 65 * 100 * horizon;
      w.digital_memory_bits = 32 * w.samples_out;
      w.source = "analogue.lorenz-machine, seed " + std::to_string(a.count("seed"));
      r.limits = {"finite gain–bandwidth not offered: resolving the op-amps' lag needs a step far below the problem's", "no thermal noise, offsets or multiplier errors in this run",
                  "the exponents from the machine's field, which the rails do not clip", "inverters and potentiometers ideal; the op-amp power declared, not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the oscillator Ising machine ----------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "analogue.oscillator-ising";
    e.family = "analogue", e.substrate = "oscillator Ising machine", e.title = "Coupled oscillators find a maximum cut";
    e.header = "substrates/analogue-electronics/include/physical_computing/analogue/oscillator_ising.hpp";
    e.model = "The phase model of coupled oscillators under a ramped second-harmonic injection (Wang and Roychowdhury 2019), carried by physis's phase networks, the phases read by the sign of cos θ";
    e.about = "A random graph's MAX-CUT is written as an Ising model and annealed from random phases: no injection, then a linear ramp "
              "to 1.5 K D_max, then a settling hold. The maximum cut is found by brute force, and the share of anneals that reach "
              "it is the run's probability of success. The same anneals from a frozen start show what the ramp does.";
    e.sources = {"Huang 2026, ch. 37", "Wang and Roychowdhury 2019, UCNC, LNCS 11493, 232"};
    e.task = "the maximum cut of a random graph";
    e.profile = "analogue.oscillator-ising";
    e.baseline = "digital.int8-45nm";
    e.rule = "success";
    e.params = {
        {"n", "vertices", "", 12, 6, 14, true, false, "the maximum cut found by enumeration"},
        {"density", "edge probability", "", 0.5, 0.2, 1.0, false, false, ""},
        {"graph", "graph", "", 1, 1, 1000, true, false, "the check's graphs are 1 to 4"},
        {"anneals", "anneals", "", 60, 10, 400, true, false, "the check runs 60 per graph"},
        {"ramp", "ramp time", "1/K", 30, 0, 100, false, false, "0 for a constant injection from the start"},
        {"injection", "final injection", "K D_max", 1.5, 0.5, 3.0, false, false, "the protocol's 1.5"},
        {"spread", "detuning spread σ", "K", 0, 0, 10, false, false, "drawn once per seed"},
        {"diffusion", "phase diffusion D", "K", 0, 0, 0.5, false, false, "Euler–Maruyama when not 0"},
        {"seed", "seed", "", 100, 0, 100000, true, false, "the frozen start uses seed + 1, as the check does"},
        {"time_unit", "the model's time unit 1/K", "s", 5e-8, 1e-9, 1e-3, false, true, "5e-8 s makes an anneal of 40/K the 2 µs of ch. 37's example"},
    };
    e.run = [](const Args& a) {
      const std::size_t n = a.count("n");
      const std::uint64_t g = a.count("graph");
      calx::random::Stream grng(g, 0x6d6178u, 0, 0);  // the check's random graph
      calx::linalg::Matrix wgt(n);
      for (std::size_t i = 0; i < n; i++)
        for (std::size_t j = i + 1; j < n; j++)
          if (grng.uniform() < a("density")) wgt(i, j) = wgt(j, i) = 1;
      const double edges = sm::total_weight(wgt);
      const double unit = a("time_unit");
      Result r;
      if (edges == 0) {
        r.summary = "The graph drawn has no edges; there is nothing to cut.";
        r.claims.push_back(undecided("ch37.ramp", "The ramp of the injection finds the ground state far more often than a frozen start", "Huang 2026, ch. 37", "no edges"));
        r.workload.source = "analogue.oscillator-ising, graph " + std::to_string(g);
        return r;
      }
      const auto m = sm::max_cut_model(wgt);
      const auto exact = sm::ground_states(m);
      const double best = (edges - exact.energy) / 2;

      struct Tally {
        std::size_t hits = 0, unlocked = 0, not_minimum = 0;
        double ratio = 0, run_time = 0, power = 0, injection = 0;
        std::vector<double> cuts;
        sm::Spins last_best;
      };
      auto protocol = [&](bool frozen) {
        an::OimOptions o;
        o.seed = a.count("seed") + (frozen ? 1 : 0);
        o.injection_factor = a("injection"), o.detuning_spread = a("spread"), o.diffusion = a("diffusion");
        o.ramp_time = frozen ? 0 : a("ramp"), o.settle_time = frozen ? a("ramp") + 10 : 10;
        an::OscillatorIsingMachine oim(m, o);
        const auto net = an::ising_network(m, 1.0, oim.final_injection());
        Tally t;
        t.run_time = oim.run_time(), t.power = oim.power(), t.injection = oim.final_injection();
        for (const auto& run : oim.anneals(a.count("anneals"))) {
          const double cut = sm::cut_value(wgt, run.spins);
          t.cuts.push_back(cut);
          if (std::fabs(cut - best) < 1e-9) t.hits++, t.last_best = run.spins;
          t.ratio += cut / best;
          t.unlocked += run.distance_to_lock > 1e-3;
          t.not_minimum += calx::linalg::symmetric_eigen(dyn::vertex_hessian(net, run.spins)).values.front() <= 0;
        }
        t.ratio /= static_cast<double>(t.cuts.size());
        return t;
      };
      const auto ramp = protocol(false);
      const bool ramped = a("ramp") > 0;
      const auto frozen = ramped ? protocol(true) : ramp;
      const double N = static_cast<double>(a.count("anneals"));
      const double p = static_cast<double>(ramp.hits) / N, q = static_cast<double>(frozen.hits) / N;
      const double n99 = p > 0 ? an::runs_for_99(p) : -1;
      const double anneal = ramp.run_time * unit;
      const double threshold = an::exact_freezing_threshold(m, 1.0), ceiling = an::freezing_ceiling(m, 1.0);

      // ch. 37's ETS₉₉ example (a tile of 1,000 oscillators at 100 mW) with the run's N₉₉ and anneal time
      an::Ets99Figures tile;
      tile.oscillators = 1000, tile.oscillator_power = 1e-4, tile.source = "Huang 2026, ch. 37, §ETS99 (100 mW per 1,000 oscillators)";

      r.summary = "The ramp found the maximum cut of " + fixed(best, 0) + " in " + std::to_string(ramp.hits) + " of " + std::to_string(a.count("anneals")) + " anneals" +
                  (ramped ? ", a frozen start in " + std::to_string(frozen.hits) : "") + (p > 0 ? "; 99% confidence takes " + fixed(n99, 0) + " anneals." : "; no anneal reached it.");
      r.values = {value("best", "maximum cut", best), value("success", "probability of the maximum cut per anneal", p),
                  value("frozen", "the same from a frozen start", q), value("ratio", "mean cut ratio", ramp.ratio),
                  value("threshold", "exact freezing threshold over Gershgorin's ceiling", threshold / ceiling)};
      if (p > 0) {
        r.values.push_back(value("n99", "anneals for 99% confidence", n99));
        r.values.push_back(value("tts99", "time to solution at 99%", n99 * anneal, "s"));
        r.values.push_back(value("ets99", "ETS₉₉ of this instance", ramp.power * anneal * n99, "J", "at the header's 10 µW per oscillator, oscillators only"));
      }
      // the cuts as a histogram
      std::vector<double> xs, yr, yf;
      for (double cut = 0; cut <= best + 0.5; cut += 1) {
        xs.push_back(cut);
        yr.push_back(static_cast<double>(std::count_if(ramp.cuts.begin(), ramp.cuts.end(), [&](double v) { return std::fabs(v - cut) < 0.5; })));
        yf.push_back(static_cast<double>(std::count_if(frozen.cuts.begin(), frozen.cuts.end(), [&](double v) { return std::fabs(v - cut) < 0.5; })));
      }
      Series s = series("cuts", "cuts found by the anneals", "cut", "edges", xs, "anneals", "", {"ramp", ramped ? "frozen start" : "ramp (no frozen run)"}, {yr, yf});
      s.kind = "bars";
      r.series.push_back(s);
      Field f;
      f.id = "edges", f.title = "the graph: +1 an edge the best anneal cuts, −1 one it leaves, 0 no edge", f.rows = n, f.cols = n, f.palette = "diverging";
      for (std::size_t i = 0; i < n; i++)
        for (std::size_t j = 0; j < n; j++)
          f.values.push_back(wgt(i, j) == 0 || ramp.last_best.empty() ? 0.0 : (ramp.last_best[i] != ramp.last_best[j] ? 1.0 : -1.0));
      r.fields.push_back(f);

      if (ramped) {
        const double pp = (p + q) / 2, se = std::sqrt(pp * (1 - pp) * 2 / N), z = se > 0 ? (p - q) / se : 0.0;
        const std::string d = "ramp " + std::to_string(ramp.hits) + ", frozen " + std::to_string(frozen.hits) + " of " + std::to_string(a.count("anneals")) + " (z = " + fixed(z, 2) +
                              "); mean cut ratios " + fixed(ramp.ratio, 3) + " and " + fixed(frozen.ratio, 3);
        if (z >= 3 || p - q <= 0)
          r.claims.push_back(claim("ch37.ramp", "The ramp of the injection lets the coupling order the phases first: it finds the ground state far more often than a frozen start",
                                   "Huang 2026, ch. 37 (the proposition on SHIL ramping)", z >= 3, d));
        else
          r.claims.push_back(undecided("ch37.ramp", "The ramp of the injection lets the coupling order the phases first: it finds the ground state far more often than a frozen start",
                                       "Huang 2026, ch. 37 (the proposition on SHIL ramping)", d + "; too few anneals to tell"));
      } else {
        r.claims.push_back(undecided("ch37.ramp", "The ramp of the injection lets the coupling order the phases first: it finds the ground state far more often than a frozen start",
                                     "Huang 2026, ch. 37 (the proposition on SHIL ramping)", "the ramp is set to 0: only a frozen start was run"));
      }
      r.claims.push_back(claim("ch37.freezing", "Above K D_max every vertex is a strict local minimum", "Huang 2026, ch. 37 (the proposition on SHIL ramping, part 1)",
                               threshold <= ceiling * (1 + 1e-12),
                               "the exact threshold over all 2^" + std::to_string(n) + " vertices is " + fixed(threshold / ceiling, 3) + " of the ceiling"));
      if (p > 0) {
        const double ets = an::ets99_account(tile, anneal, n99).total();
        const double lo = 2e-4 / ets, hi = 5e-3 / ets;
        r.claims.push_back(claim("ch37.ets99", "An oscillator Ising machine's ETS₉₉ is 11–22 times below simulated annealing's (its figures: 100 mW per 1,000 oscillators against 0.2–5 mJ)",
                                 "Huang 2026, ch. 37, §ETS99", lo <= 11 && hi >= 22,
                                 "with the run's N₉₉ = " + fixed(n99, 0) + " and anneals of " + sig(anneal) + " s, the tile's ETS₉₉ is " + sig(ets) + " J, an advantage of " + sig(lo) + "–" +
                                     sig(hi) + "×"));
      } else {
        r.claims.push_back(undecided("ch37.ets99", "An oscillator Ising machine's ETS₉₉ is 11–22 times below simulated annealing's", "Huang 2026, ch. 37, §ETS99",
                                     "no anneal reached the maximum cut, so N₉₉ is unbounded"));
      }

      oh::Workload& w = r.workload;
      w.duration = anneal;
      w.core_energy = ramp.power * anneal;  // the oscillators at the header's declared 10 µW each over one anneal
      // the couplers, one bit for each unweighted edge (set once per instance; booked per anneal, an upper bound)
      w.samples_in = edges, w.bits_in = edges;
      w.samples_out = static_cast<double>(n), w.bits_out = static_cast<double>(n);  // one comparator per phase
      w.erased_bits = static_cast<double>(n);  // every phase redrawn at each anneal
      if (p > 0) w.success = p;
      w.memory_bits = edges + static_cast<double>(n);
      // exhaustive search, the same result with certainty: 2^N assignments, each scored over its E edges (a comparison
      // and an addition per edge) and compared with the best so far
      w.digital_operations = std::ldexp(2 * edges + 1, static_cast<int>(n));
      w.digital_memory_bits = 8 * edges + static_cast<double>(n);
      w.source = "analogue.oscillator-ising, graph " + std::to_string(g) + ", seed " + std::to_string(a.count("seed"));
      r.limits = {"the averaged phase model: amplitudes slaved, weak coupling and injection", "white phase noise and static detunings only",
                  "the oscillators' power declared by the header (the lower end of ch. 37's range), not modelled",
                  std::to_string(ramp.unlocked) + " of the ramp's anneals ended more than 1e-3 rad from a vertex, " + std::to_string(ramp.not_minimum) + " at no strict local minimum"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the analogue reservoir ----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "analogue.reservoir";
    e.family = "analogue", e.substrate = "analogue recurrent network", e.title = "A network of analogue integrators as a reservoir";
    e.header = "substrates/analogue-electronics/include/physical_computing/analogue/chaotic_reservoir.hpp";
    e.model = "N leaky integrators with saturating tanh amplifiers coupled through a sparse random resistor matrix, τẋ = −x + tanh(Wx + W_in u + b), integrated by Runge–Kutta or taken as its Euler map (Hopfield 1984; Jaeger et al. 2007)";
    e.about = "The network is driven by NARMA-10's input, centred, and a linear readout fitted to its states (tyche). It is compared "
              "with its linear twin and a delay line of ten taps, its memory capacity measured, and its conditional Lyapunov exponent "
              "read to see whether it keeps the echo-state property.";
    e.sources = {"Huang 2026, ch. 80 (EC17, Part B)", "Jaeger, Lukoševičius, Popovici and Siewert 2007, Neural Networks 20, 335", "Atiya and Parlos 2000, IEEE TNN 11, 697"};
    e.task = "NARMA10";
    e.profile = "analogue.reservoir";
    e.rule = "none";
    e.params = {
        {"nodes", "nodes N", "", 50, 10, 150, true, false, "the check's 50"},
        {"rho", "spectral radius ρ of W", "", 0.5, 0.1, 3.0, false, false, "the check's 0.5; EC17 sweeps 0.35–1.55"},
        {"input_scale", "input scale", "", 1.0, 0.1, 3.0, false, false, "W_in uniform in [−s, s]"},
        {"bias", "bias scale", "", 0.5, 0.0, 1.5, false, false, "a bias moves tanh off its symmetric point and gives it even products"},
        {"leak", "leak α = Δ/τ", "", 0.35, 0.05, 1.0, false, false, "EC17's 0.35"},
        {"samples", "samples", "", 4000, 1500, 8000, true, false, "the first 200 washed out, three quarters trained, the rest tested"},
        {"scheme", "scheme (0 Runge–Kutta, 1 Euler map)", "", 0, 0, 1, true, false, "the Euler map is the leaky echo-state network"},
        {"seed", "seed of the network", "", 33, 0, 100000, true, false, "the check's 33"},
        {"tau", "integrator time constant τ", "s", 1e-3, 1e-9, 1.0, false, true, "the analogue computer's declared 1 ms"},
        {"node_power", "power per node", "W", 0.09, 1e-6, 0.2, false, true, "two op-amps (an integrator and an amplifier) at the README's illustrative 45 mW each"},
    };
    e.run = [](const Args& a) {
      an::ReservoirOptions o;
      o.nodes = a.count("nodes"), o.spectral_radius = a("rho"), o.input_scale = a("input_scale"), o.bias_scale = a("bias"), o.leak = a("leak"), o.seed = a.count("seed");
      o.scheme = a.count("scheme") == 1 ? an::ReservoirScheme::euler_map : an::ReservoirScheme::runge_kutta;
      const std::size_t L = a.count("samples"), N = o.nodes;
      calx::random::Stream rng(21, 3, 0, 0);  // the check's input
      std::vector<double> u(L), centred(L);
      for (double& x : u) x = rng.uniform(0, 0.5);
      for (std::size_t k = 0; k < L; k++) centred[k] = u[k] - 0.25;
      const auto target = learn::narma(u, 10);
      const learn::Split split{200, L * 3 / 4};
      an::ChaoticReservoir sys(o);
      an::ReservoirOptions ot = o;
      ot.linear = true;
      an::ChaoticReservoir twin(ot);
      const auto Xs = sys.drive(centred), Xt = twin.drive(centred);
      const auto cmp = learn::compare(Xs, Xt, centred, target.y, split, 10, 1e-8);
      const auto mc = learn::memory_capacity(Xs, centred, split, 40), mct = learn::memory_capacity(Xt, centred, split, 40);
      an::ChaoticReservoir probe(o);
      const std::size_t lyap_len = std::min<std::size_t>(L, 2000);
      const double lc = probe.conditional_lyapunov(std::span<const double>(centred).subspan(0, lyap_len), 200);
      std::size_t nnz = 0;
      const auto W = sys.coupling();
      for (double v : W.a) nnz += v != 0;

      const auto rs = learn::fit_readout(Xs, target.y, split.washout, split.train_end, 1e-8), rt = learn::fit_readout(Xt, target.y, split.washout, split.train_end, 1e-8);
      const auto ps = learn::apply_readout(rs, Xs), pt = learn::apply_readout(rt, Xt);
      std::vector<double> ks, ys, yp, yt;
      for (std::size_t k = split.train_end; k < std::min(L, split.train_end + 200); k++)
        ks.push_back(static_cast<double>(k)), ys.push_back(target.y[k]), yp.push_back(ps[k]), yt.push_back(pt[k]);
      std::vector<double> dk;
      for (std::size_t k = 0; k < mc.by_delay.size(); k++) dk.push_back(static_cast<double>(k + 1));

      const double dt = a("leak") * a("tau");  // a sample, s
      Result r;
      r.summary = std::string(cmp.system_wins() ? "The network beats" : "A baseline does as well as the network: it does not beat") + " its linear twin and a delay line on NARMA-10 (NRMSE " +
                  fixed(cmp.system, 3) + " against " + fixed(cmp.linear_twin, 3) + " and " + fixed(cmp.delay_line, 3) + "); its conditional exponent is " + fixed(lc, 2) + ".";
      r.values = {value("nrmse", "held-out NRMSE, network", cmp.system), value("twin", "held-out NRMSE, linear twin", cmp.linear_twin),
                  value("delay", "held-out NRMSE, delay line of 10 taps", cmp.delay_line), value("gain", "best baseline over the network", cmp.gain()),
                  value("mc", "memory capacity, network", mc.total, "", "of N = " + std::to_string(N)), value("mc_twin", "memory capacity, linear twin", mct.total),
                  value("lyapunov", "conditional Lyapunov exponent", lc, "per input time unit"),
                  value("energy", "energy per sample", static_cast<double>(N) * a("node_power") * dt, "J", "at the declared node power")};
      r.series.push_back(series("test", "NARMA-10 on held-out samples: the target and the two readouts", "sample", "", ks, "y", "", {"target", "network", "linear twin"}, {ys, yp, yt}));
      r.series.push_back(series("memory", "memory capacity by delay", "delay", "samples", dk, "MC_k", "", {"network", "linear twin"}, {mc.by_delay, mct.by_delay}));
      if (target.bounded)
        r.claims.push_back(claim("ch80.nonlinear", "The reservoir's skill is its physical nonlinear dynamics: it beats its linear twin and a delay line given the same readout",
                                 "Huang 2026, ch. 80 (the theorem on physical delay embedding)", cmp.system_wins(),
                                 "NRMSE " + fixed(cmp.system, 4) + " against the twin's " + fixed(cmp.linear_twin, 4) + " and the delay line's " + fixed(cmp.delay_line, 4)));
      else
        r.claims.push_back(undecided("ch80.nonlinear", "The reservoir's skill is its physical nonlinear dynamics: it beats its linear twin and a delay line given the same readout",
                                     "Huang 2026, ch. 80", "NARMA-10's recursion left its bounds on this input"));
      const bool below = a("rho") < 1;
      r.claims.push_back(claim("ec17.edge", "Below the edge (ρ < 1) the driven reservoir is generalised-synchronised (conditional exponent negative); above it, it loses that (exponent positive)",
                               "Huang 2026, ch. 80, EC17 Part B (the edge-of-chaos theorem)", below ? lc < 0 : lc > 0,
                               "at ρ = " + fixed(a("rho"), 3) + " the conditional exponent is " + fixed(lc, 3)));

      oh::Workload& w = r.workload;
      w.duration = static_cast<double>(L) * dt;
      w.core_energy = static_cast<double>(N) * a("node_power") * w.duration;  // every node at its declared power over the series
      w.samples_in = static_cast<double>(L), w.bits_in = 8 * w.samples_in;    // one 8-bit input conversion per sample
      w.samples_out = static_cast<double>(L * N), w.bits_out = 8 * w.samples_out;  // every node read at every sample for the readout
      w.erased_bits = 0;
      w.memory_bits = w.bits_out;  // the states stored for the readout's fit
      // a digital echo-state network of the same size, per sample: 2·nnz(W) for W x, 2N for W_in u, N for the bias, a
      // tanh counted as 20 operations (a declared rational approximation), 3N for the leaky update; the readout is
      // digital on both sides and left out of both
      w.digital_operations = static_cast<double>(L) * (2.0 * static_cast<double>(nnz) + 26.0 * static_cast<double>(N));
      w.digital_memory_bits = 32.0 * static_cast<double>(L * N);
      w.source = "analogue.reservoir, seed " + std::to_string(a.count("seed"));
      r.limits = {"ideal integrators and amplifiers: no offsets, noise or finite bandwidth", "inputs held, not filtered; the readout digital",
                  "the node power declared from the analogue computer's illustrative op-amp figure, not modelled"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
