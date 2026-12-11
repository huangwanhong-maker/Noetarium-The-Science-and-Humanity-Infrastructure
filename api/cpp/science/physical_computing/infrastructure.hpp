// The infrastructure family's experiments (substrates/infrastructure/; ADR 0223), after the photonics adapter.
//
//   infrastructure.grid-droop        EC13's twelve-bus grid after the loss of generation: droop computes the average
//                                    of the deficit and shares it out; the suite's "physical droop" and its oracle (ch. 68)
//   infrastructure.grid-delay        the same grid under a centralised controller whose commands arrive late: the
//                                    network's critical delay by D-subdivision against the chapter's theorem (ch. 68)
//   infrastructure.district-heating  a district-heating network as a delay-line computer on NARMA10, beside delay lines,
//                                    and its memory against the chapter's horizon (ch. 69)
//
// A city runs these networks for their own purposes: the profiles say which energy (generation delivered to the
// loads, the plant's heat, the pumps' work) is already spent for that purpose and is not booked. The adapter
// computes nothing of its own beyond reading the runs: the runs are the domain's, the readouts tyche's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/infrastructure/power_grid.hpp>
#include <physical_computing/infrastructure/urban_fabric.hpp>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace infrastructure_detail {

// Four significant figures, for summaries and the details of claims (the values keep every digit).
inline std::string text(double x) {
  char b[32];
  std::snprintf(b, sizeof b, "%.4g", x);
  return b;
}

// The energy the kept damping and droop dissipate over a run, ∫ Σ f Dᵢ ωᵢ² dt (p.u. × s), by the trapezoid on the
// run's own steps: a reading of the run (the domain's check reads it by Simpson's rule).
inline double dissipated(const ::physical_computing::infrastructure::PowerGrid& g, const ::physical_computing::infrastructure::GridRun& run, double f) {
  const std::size_t n = g.size();
  auto rate = [&](std::size_t k) {
    double s = 0;
    for (std::size_t i = 0; i < n; i++) s += f * g.net.damping[i] * run.states[k][n + i] * run.states[k][n + i];
    return s;
  };
  double e = 0;
  for (std::size_t k = 0; k + 1 < run.time.size(); k++) e += 0.5 * (rate(k) + rate(k + 1)) * (run.time[k + 1] - run.time[k]);
  return e;
}

// The largest |ωᵢ − mean ω| over a window of a run (rad/s), and the growth rate of a small perturbation of the
// controlled network's locked state by the nonlinear run (1/s), as the domain's check reads them.
inline double excursion(const ::physical_computing::infrastructure::GridRun& run, std::size_t n, double t0, double t1) {
  double worst = 0;
  for (std::size_t k = 0; k < run.time.size(); k++) {
    if (run.time[k] < t0 || run.time[k] > t1) continue;
    double mean = 0;
    for (std::size_t i = 0; i < n; i++) mean += run.states[k][n + i];
    mean /= static_cast<double>(n);
    for (std::size_t i = 0; i < n; i++) worst = std::max(worst, std::fabs(run.states[k][n + i] - mean));
  }
  return worst;
}
inline double growth(const ::physical_computing::infrastructure::PowerGrid& g0, const ::physical_computing::infrastructure::GridScenario& sc, double T) {
  auto g = g0;
  g.fault_time = -sc.delay;  // the fault has happened and the controller acts from the start
  const std::size_t n = g.size();
  const auto ls = g.locked(sc);
  physis::dynamics::State x0(3 * n, 0.0);
  for (std::size_t i = 0; i < n; i++) x0[i] = ls.theta[i], x0[n + i] = ls.frequency + 1e-5 * std::sin(1.0 + static_cast<double>(i));
  const auto run = g.simulate(sc, T, 0.005, &x0);
  return std::log(excursion(run, n, T - 20, T) / excursion(run, n, 10, 30)) / (T - 30);
}

}  // namespace infrastructure_detail

inline void add_infrastructure(Catalogue& c) {
  namespace inf = ::physical_computing::infrastructure;
  namespace tl = ::tyche::learning;
  using infrastructure_detail::text;
  constexpr double pi = std::numbers::pi;

  // ---- droop as averaging ------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "infrastructure.grid-droop";
    e.family = "infrastructure", e.substrate = "AC power network (swing equation, droop)", e.title = "A grid averages its own deficit";
    e.header = "substrates/infrastructure/include/physical_computing/infrastructure/power_grid.hpp";
    e.model = "EC13's twelve buses on lossless lines by the swing equation (Filatrella, Nielsen and Pedersen 2008; Kundur 1994), physis's InertialOscillators by RK4";
    e.about = "Four generators, four inverters and four loads; at 2 s the inverters lose part of their output. With droop alone "
              "the locked network turns at Ω = ΣP/ΣfD: it computes the deficit's average and shares it by damping. The "
              "suite's \"physical droop\" adds a feedforward of the exact deficit, which returns the frequency to nominal.";
    e.sources = {"Huang 2026, ch. 68; suite EC13", "Filatrella, Nielsen and Pedersen 2008, Eur. Phys. J. B 61, 485", "Dörfler, Chertkov and Bullo 2013, PNAS 110, 2005"};
    e.task = "the deficit's average, held as the grid's frequency";
    e.profile = e.id;
    e.params = {
        {"damping", "damping and droop kept f", "", 1, 0.1, 1, false, false, "the suite's cloud case keeps 0.15"},
        {"fault", "output kept by the inverters", "", 0.65, 0.3, 0.95, false, false, "EC13 keeps 65%"},
        {"ramp", "the suite's feedforward", "", 0, 0, 1, true, false, "1: the exact deficit supplied on the generators (the suite's \"physical droop\")"},
        {"duration", "duration", "s", 10, 5, 60, false, false, ""},
        {"noise", "load noise", "p.u.", 0, 0, 0.1, false, false, "held for 0.1 s"},
        {"base", "power base", "MW", 100, 1, 1000, false, true, "declared: one per-unit of power"},
        {"seed", "seed", "", 0, 0, 1000, true, false, "the load noise"},
    };
    e.run = [pi](const Args& a) {
      auto g = inf::PowerGrid::ec13();
      g.fault_factor = a("fault");
      const std::size_t n = g.size();
      inf::GridScenario sc;
      sc.damping_fraction = a("damping"), sc.monograph_ramp = a.count("ramp") == 1, sc.load_noise = a("noise"), sc.key = a.count("seed");
      const double T = a("duration");
      const auto run = g.simulate(sc, T, 0.005);
      inf::GridScenario droop;
      droop.damping_fraction = sc.damping_fraction;
      const auto settle = g.simulate(droop, 60.0, 0.005);
      double sumD = 0;
      for (double d : g.net.damping) sumD += sc.damping_fraction * d;
      const double omega = -g.deficit() / sumD;
      inf::GridScenario ramp;
      ramp.monograph_ramp = true;
      const auto spec = g.laplacian_spectrum();
      const auto ec13 = inf::PowerGrid::ec13();
      const double s_before = ec13.stress(ramp, false), s_after = ec13.stress(ramp, true);
      const double diss = infrastructure_detail::dissipated(g, run, sc.damping_fraction);
      const bool synchronous = run.max_deviation < 0.5 && run.min_order > 0.9;
      const double f_end = run.final_frequency / (2 * pi);
      const double settle_err = std::fabs(settle.final_frequency / omega - 1);
      std::vector<double> t, ord, w0, w4, w8;
      for (std::size_t k = 0; k < run.time.size(); k++) {
        t.push_back(run.time[k]), ord.push_back(run.order[k]);
        w0.push_back(run.states[k][n + 0] / (2 * pi)), w4.push_back(run.states[k][n + 4] / (2 * pi)), w8.push_back(run.states[k][n + 8] / (2 * pi));
      }
      Field fld;
      fld.id = "frequencies", fld.title = "each bus's frequency deviation through the event", fld.unit = "Hz", fld.palette = "diverging";
      const std::size_t cols = 200, stride = std::max<std::size_t>(1, run.time.size() / cols);
      fld.rows = n, fld.cols = (run.time.size() + stride - 1) / stride;
      for (std::size_t i = 0; i < n; i++)
        for (std::size_t k = 0; k < run.time.size(); k += stride) fld.values.push_back(run.states[k][n + i] / (2 * pi));
      fld.note = "rows: generators 1–4, inverters 5–8, loads 9–12; columns: time from 0 to the end";

      Result r;
      r.summary = "After losing " + text(g.deficit()) + " p.u. the grid ends at " + text(1e3 * f_end) + " mHz (droop's average: " + text(1e3 * omega / (2 * pi)) +
                  " mHz), its largest excursion " + text(run.max_deviation) + " Hz and its least order " + text(run.min_order) + ".";
      r.values = {value("deficit", "generation lost ΔP", g.deficit(), "p.u."), value("omega", "droop's average −ΔP/ΣfD", omega / (2 * pi), "Hz"),
                  value("final", "frequency at the end", f_end, "Hz"), value("excursion", "largest |Δf| after the fault", run.max_deviation, "Hz"),
                  value("order", "least order r after the fault", run.min_order), value("fiedler", "algebraic connectivity λ₂", spec[1]),
                  value("dissipated", "energy the damping and droop dissipate (not booked)", diss * a("base") * 1e6, "J")};
      r.series.push_back(series("frequency", "frequencies of one bus of each kind", "time", "s", t, "Δf", "Hz", {"generator 1", "inverter 5", "load 9"}, {w0, w4, w8}));
      r.series.push_back(series("order", "the order parameter r", "time", "s", t, "r", "", {"r"}, {ord}));
      r.fields.push_back(fld);
      r.claims.push_back(claim("ec13.static", "The grid has λ₂ = 3.652673, λ_max = 22.0746, and stresses 0.569819 before and 0.583051 after the fault", "Huang 2026, ch. 68; suite EC13",
                               std::fabs(spec[1] - 3.652673) < 5e-7 && std::fabs(spec.back() - 22.0746) < 5e-5 && std::fabs(s_before - 0.569819) < 5e-7 && std::fabs(s_after - 0.583051) < 5e-7,
                               "λ₂ = " + Json::number_text(spec[1]) + ", λ_max = " + Json::number_text(spec.back()) + ", stresses " + Json::number_text(s_before) + " and " +
                                   Json::number_text(s_after)));
      if (settle_err < 1e-3)
        r.claims.push_back(claim("ch68.averaging", "Droop makes the network compute the average of its deficit, Ω = −ΔP/ΣD", "Huang 2026, ch. 68", true,
                                 "droop alone settles at " + text(settle.final_frequency) + " rad/s against −ΔP/ΣfD = " + text(omega) + " rad/s after 60 s"));
      else
        r.claims.push_back(undecided("ch68.averaging", "Droop makes the network compute the average of its deficit, Ω = −ΔP/ΣD", "Huang 2026, ch. 68",
                                     "droop alone has not settled after 60 s: " + text(settle.final_frequency) + " rad/s against " + text(omega)));
      r.claims.push_back(claim("ec13.droop", "Physical droop keeps the grid synchronous after the loss (|Δf| < 0.5 Hz, r > 0.9)", "Huang 2026, ch. 68; suite EC13", synchronous,
                               std::string(sc.monograph_ramp ? "with the suite's feedforward" : "with droop alone, no oracle") + ": |Δf| ≤ " + text(run.max_deviation) + " Hz, r ≥ " +
                                   text(run.min_order)));
      r.claims.push_back(claim("ec13.nominal", "Physical droop returns the frequency to nominal after the loss", "Huang 2026, ch. 68; suite EC13", std::fabs(f_end) < 1e-3,
                               "the frequency ends at " + text(1e3 * f_end) + " mHz; " +
                                   (sc.monograph_ramp ? std::string("the suite's \"droop\" is a feedforward that knows the deficit") : "droop alone holds the average, −ΔP/ΣfD")));
      oh::Workload& w = r.workload;
      w.duration = T;
      w.core_energy = 0;       // the damping and droop dissipate to hold the grid's frequency, its own purpose: not booked
      w.delivered_power = 0;                   // the generation delivered to the loads serves the loads: not booked
      w.samples_in = 0, w.samples_out = 1, w.bits_out = 16;
      w.digital_operations = 2.0 * static_cast<double>(n) + 2;  // Ω = ΣP/ΣD and each bus's share: 2N additions and multiplications, a division
      w.digital_memory_bits = 32.0 * 2 * static_cast<double>(n);
      w.source = "infrastructure.grid-droop, seed " + std::to_string(a.count("seed"));
      r.limits = {"lossless lines, no voltages, protection or cascades; constant-power loads",
                  "the damping's dissipation and the generation serve the grid's own purpose and are not booked; the dissipation is reported"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- delayed control ---------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "infrastructure.grid-delay";
    e.family = "infrastructure", e.substrate = "AC power network under delayed central control", e.title = "How late a grid's controller may be";
    e.header = "substrates/infrastructure/include/physical_computing/infrastructure/power_grid.hpp";
    e.model = "EC13's grid with u = −k ωᵢ(t − τ) on the generators, by physis's DelayIntegrator; the critical delay by D-subdivision (Michiels and Niculescu 2007, ch. 1)";
    e.about = "A centralised controller acts on the generators from measurements τ seconds old. The network's critical delay "
              "is where its characteristic roots reach the imaginary axis; the chapter's theorem treats the centre-of-inertia "
              "mode alone. The run integrates the suite's scenario accurately.";
    e.sources = {"Huang 2026, ch. 68; suite EC13", "Michiels and Niculescu 2007, Stability and Stabilization of Time-Delay Systems, SIAM, ch. 1"};
    e.task = "synchrony after a loss of generation under delayed control";
    e.profile = e.id;
    e.params = {
        {"damping", "damping and droop kept f", "", 0.15, 0.1, 1, false, false, "the suite's cloud case"},
        {"gain", "controller gain k per generator", "p.u. per rad/s", 2.8, 0.5, 6, false, false, "the suite's"},
        {"delay", "delay τ", "s", 1.2, 0, 3, false, false, "the suite's 1.2 s"},
        {"duration", "duration", "s", 10, 5, 30, false, false, ""},
        {"at_rest", "start at rest", "", 1, 0, 1, true, false, "1: θ = ω = 0 at t = 0, as the suite starts"},
        {"confirm", "confirmation time", "s", 100, 60, 150, false, false, "the nonlinear runs at 0.85 τ* and 1.15 τ*"},
        {"base", "power base", "MW", 100, 1, 1000, false, true, "declared: one per-unit of power"},
    };
    e.run = [pi](const Args& a) {
      const auto g = inf::PowerGrid::ec13();
      const std::size_t n = g.size();
      inf::GridScenario sc;
      sc.damping_fraction = a("damping"), sc.gain = a("gain"), sc.delay = a("delay"), sc.start_at_rest = a.count("at_rest") == 1;
      const double T = a("duration");
      inf::GridScenario undelayed = sc;
      undelayed.delay = 0;
      inf::GridScenario full = undelayed;
      full.damping_fraction = 1;
      // The independent pieces run on threads of their own; nothing of the result depends on it.
      auto f_tau = std::async(std::launch::async, [&] { return g.critical_delay(undelayed); });
      auto f_full = std::async(std::launch::async, [&] { return g.critical_delay(full); });
      auto f_run = std::async(std::launch::async, [&] { return g.simulate(sc, T, 0.005); });
      constexpr int gains = 17, sweepers = 4;
      std::vector<double> ks(gains), taus(gains);
      std::vector<std::future<void>> sweep;
      for (int j = 0; j < sweepers; j++)
        sweep.push_back(std::async(std::launch::async, [&, j] {
          for (int i = j; i < gains; i += sweepers) {
            inf::GridScenario s2 = undelayed;
            s2.gain = 0.5 + 5.5 * i / double(gains - 1);
            const double tk = g.critical_delay(s2, 1500);
            ks[i] = s2.gain, taus[i] = std::isfinite(tk) ? tk : std::numeric_limits<double>::quiet_NaN();
          }
        }));
      const bool stable0 = g.stable_without_delay(undelayed);
      const double tau = f_tau.get();
      double gb = std::numeric_limits<double>::quiet_NaN(), ga = gb;
      if (std::isfinite(tau) && stable0) {
        inf::GridScenario below = undelayed, above = undelayed;
        below.delay = 0.85 * tau, above.delay = 1.15 * tau;
        auto f_below = std::async(std::launch::async, [&] { return infrastructure_detail::growth(g, below, a("confirm")); });
        ga = infrastructure_detail::growth(g, above, a("confirm"));
        gb = f_below.get();
      }
      double sumM = 0, sumD = 0;
      for (std::size_t i = 0; i < n; i++) sumM += g.net.inertia[i], sumD += g.net.damping[i];
      const double sumK = sc.gain * static_cast<double>(g.controlled.size());
      const double aggregate = inf::PowerGrid::aggregate_critical_delay(sumM, sc.damping_fraction * sumD, sumK);
      const double tau_full = f_full.get();
      const auto run = f_run.get();
      for (auto& job : sweep) job.get();
      const bool lost = run.max_deviation > 0.5 || run.min_order < 0.8;
      const double diss = infrastructure_detail::dissipated(g, run, sc.damping_fraction);
      std::vector<double> t, ord, w0, w8;
      for (std::size_t k = 0; k < run.time.size(); k++)
        t.push_back(run.time[k]), ord.push_back(run.order[k]), w0.push_back(run.states[k][n] / (2 * pi)), w8.push_back(run.states[k][n + 8] / (2 * pi));

      Result r;
      r.summary = "The network's critical delay is " + text(tau) + " s (the chapter's centre-of-inertia mode allows " + text(aggregate) + " s); at τ = " + text(sc.delay) +
                  " s the grid " + (lost ? "loses" : "keeps") + " synchrony (least order " + text(run.min_order) + ", largest |Δf| " + text(run.max_deviation) + " Hz).";
      r.values = {value("tau", "network's critical delay τ*", tau, "s"), value("aggregate", "centre-of-inertia delay (the chapter's theorem)", aggregate, "s"),
                  value("tau_full", "critical delay with full damping", tau_full, "s"), value("below", "growth at 0.85 τ*", gb, "1/s"), value("above", "growth at 1.15 τ*", ga, "1/s"),
                  value("order", "least order r", run.min_order), value("excursion", "largest |Δf|", run.max_deviation, "Hz"),
                  value("dissipated", "energy the damping dissipates (not booked)", diss * a("base") * 1e6, "J")};
      r.series.push_back(series("frequency", "a generator's and a load's frequency under the delayed controller", "time", "s", t, "Δf", "Hz", {"generator 1", "load 9"}, {w0, w8}));
      r.series.push_back(series("order", "the order parameter r", "time", "s", t, "r", "", {"r"}, {ord}));
      r.series.push_back(series("boundary", "the network's critical delay against the controller's gain", "gain k", "p.u. per rad/s", ks, "τ*", "s", {"τ*"}, {taus}));
      r.claims.push_back(claim("ch68.one-bus", "The controller tolerates delays up to 0.718 s", "Huang 2026, ch. 68", tau >= 0.718,
                               "the network's critical delay is " + text(tau) + " s" +
                                   (std::isfinite(gb) ? ", confirmed nonlinearly (growth " + text(gb) + " /s at 0.85 τ*, " + text(ga) + " /s at 1.15 τ*)" : "")));
      r.claims.push_back(claim("ch68.aggregate", "The delay boundary is τ = M acos(−D/κ)/√(κ² − D²)", "Huang 2026, ch. 68, its theorem on the centre-of-inertia mode",
                               std::isinf(aggregate) ? std::isinf(tau) : std::fabs(tau / aggregate - 1) < 1e-2,
                               "with ΣM = " + text(sumM) + ", ΣfD = " + text(sc.damping_fraction * sumD) + ", Σk = " + text(sumK) + " it gives " + text(aggregate) +
                                   " s; the network's controlled buses cross at " + text(tau) + " s"));
      if (sumD >= sumK)
        r.claims.push_back(claim("ch68.delay-independent", "With ΣD ≥ Σk every delay is stable", "Huang 2026, ch. 68", std::isinf(tau_full),
                                 "with full damping (ΣD = " + text(sumD) + ", Σk = " + text(sumK) + ") the network's critical delay is " + text(tau_full) + " s"));
      else
        r.claims.push_back(undecided("ch68.delay-independent", "With ΣD ≥ Σk every delay is stable", "Huang 2026, ch. 68",
                                     "Σk = " + text(sumK) + " exceeds even the full ΣD = " + text(sumD) + ": the hypothesis does not hold"));
      r.claims.push_back(claim("ec13.cloud", "A centralised controller whose commands arrive late loses the grid's synchrony", "Huang 2026, ch. 68; suite EC13", lost,
                               "at τ = " + text(sc.delay) + " s (τ* = " + text(tau) + " s): |Δf| " + text(run.max_deviation) + " Hz, least r " + text(run.min_order) + ", final r " +
                                   text(run.final_order)));
      const bool suite = std::fabs(sc.damping_fraction - 0.15) < 1e-12 && std::fabs(sc.gain - 2.8) < 1e-12 && std::fabs(sc.delay - 1.2) < 1e-12 && sc.start_at_rest && std::fabs(T - 10) < 1e-12;
      if (suite)
        r.claims.push_back(claim("ec13.cloud-numbers", "The cloud scenario falls to r = 0.111521 with |Δf| = 1.0125 Hz", "Huang 2026, ch. 68; suite EC13",
                                 std::fabs(run.min_order - 0.111521) < 5e-7 && std::fabs(run.max_deviation - 1.0125) < 5e-5,
                                 "integrated for the delay by RK4 with Hermite interpolation: least r " + text(run.min_order) + ", |Δf| " + text(run.max_deviation) +
                                     " Hz (the suite's explicit Euler gives its numbers)"));
      else
        r.claims.push_back(undecided("ec13.cloud-numbers", "The cloud scenario falls to r = 0.111521 with |Δf| = 1.0125 Hz", "Huang 2026, ch. 68; suite EC13",
                                     "the settings differ from the suite's (f = 0.15, k = 2.8, τ = 1.2 s, from rest, 10 s)"));
      oh::Workload& w = r.workload;
      w.duration = T;
      w.core_energy = 0;       // the damping dissipates to hold the grid's frequency, its own purpose: not booked
      w.delivered_power = 0;                   // the generation delivered to the loads serves the loads: not booked
      w.samples_in = static_cast<double>(g.controlled.size()), w.samples_out = static_cast<double>(g.controlled.size());
      w.bits_in = 16.0 * w.samples_in, w.bits_out = 16.0 * w.samples_out;
      w.digital_operations = -1;  // a phenomenon judged (synchrony), not a function a digital machine computes
      w.source = "infrastructure.grid-delay, deterministic";
      r.limits = {"one constant delay for measurement, computation and actuation, the command held continuously (no sampling)",
                  "lossless lines, constant-power loads; the boundary sweep uses 17 gains and 1500 frequencies per gain"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- district heating --------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "infrastructure.district-heating";
    e.family = "infrastructure", e.substrate = "district-heating network", e.title = "A district's heating loops as a delay-line computer";
    e.header = "substrates/infrastructure/include/physical_computing/infrastructure/urban_fabric.hpp";
    e.model = "plug flow with ground loss along each pipe and enthalpy mixing at junctions (the node method; ch. 69), on six pipes with a plant, two consumers and parallel paths";
    e.about = "The plant's supply temperature carries the input; the four junctions' temperatures are read by a linear "
              "readout trained on NARMA10. A tapped delay line spanning the longest path, and one of five taps, are its "
              "baselines. Two contents run with the same inputs show how long the network remembers.";
    e.sources = {"Huang 2026, ch. 69", "Benonysson 1991, PhD thesis, Technical University of Denmark (the node method)"};
    e.task = "NARMA10, one step ahead";
    e.profile = e.id;
    e.params = {
        {"step", "sample interval", "s", 60, 30, 300, false, false, ""},
        {"swing", "supply swing", "K", 20, 2, 40, false, false, "60 °C + swing × u above the soil"},
        {"samples", "samples", "", 3000, 1000, 6000, true, false, "200 wash out; training to 2/3"},
        {"loss", "ground-loss conductance U", "W/(m K)", 0.3, 0, 2, false, false, "declared in the check, an insulated pipe"},
        {"flow", "flow scale", "", 1, 0.5, 2, false, false, "every pipe's flow and speed"},
        {"seed", "stream", "", 6, 0, 1000, true, false, "the input stream (the check's is 6)"},
    };
    e.run = [](const Args& a) {
      const double dt = a("step"), soil = 283.15, U = a("loss"), fs = a("flow");
      const double Ls[6] = {1500, 1200, 900, 700, 1100, 2000}, Qs[6] = {0.04, 0.025, 0.015, 0.025, 0.015, 0.04}, vs[6] = {1.0, 0.8, 0.6, 0.9, 0.7, 1.0};
      const std::size_t from[6] = {0, 1, 1, 2, 3, 4}, to[6] = {1, 2, 3, 4, 4, 0};
      std::vector<inf::Pipe> pipes;
      for (int k = 0; k < 6; k++) pipes.push_back({from[k], to[k], Ls[k], Qs[k] / vs[k], Qs[k] * fs, U});
      const std::vector<bool> imposed{true, false, false, false, false};
      inf::DistrictHeating probe(5, pipes, imposed, dt, soil);
      const auto& pp = probe.pipes();
      const double flush = probe.transit(pp[0]) + std::max(probe.transit(pp[1]) + probe.transit(pp[3]), probe.transit(pp[2]) + probe.transit(pp[4])) + probe.transit(pp[5]);
      double mu_min = 1e300, tau_max = 0;
      for (const auto& p : pp) mu_min = std::min(mu_min, probe.decay_exponent(p)), tau_max = std::max(tau_max, probe.transit(p));
      // The steady balance.
      inf::DistrictHeating steady(5, pipes, imposed, dt, soil);
      steady.reset(soil + 50);
      const std::vector<double> held{soil + 70, 0, -2e5, -1.5e5, 0};
      for (int k = 0; k < static_cast<int>(std::ceil(4 * flush / dt)); k++) steady.step(held);
      double losses = 0;
      for (std::size_t k = 0; k < steady.pipes().size(); k++) losses += steady.ground_loss(k);
      const double supply = steady.plant_supply(0);
      // Memory: two contents, the same inputs, the plant's temperature imposed.
      double after = 0;
      {
        inf::DistrictHeating x(5, pipes, imposed, dt, soil), y(5, pipes, imposed, dt, soil);
        x.reset(soil + 60), y.reset(soil + 60);
        for (std::size_t k = 0; k < y.pipes().size(); k++) {
          std::vector<double> h(y.history_length(k));
          for (std::size_t j = 0; j < h.size(); j++) h[j] = soil + 60 + 3.0 * std::sin(0.7 * static_cast<double>(j) + static_cast<double>(k));
          y.set_history(k, h);
        }
        const std::size_t steps = static_cast<std::size_t>(std::ceil(2 * flush / dt)) + 4;
        for (std::size_t k = 0; k < steps; k++) {
          x.step(held), y.step(held);
          if (static_cast<double>(k + 1) * dt > flush + 2 * dt)
            for (std::size_t i = 0; i < 5; i++) after = std::max(after, std::fabs(x.temperatures()[i] - y.temperatures()[i]));
        }
      }
      // The reservoir.
      const std::size_t rows = a.count("samples");
      calx::random::Stream rng(69, static_cast<std::uint32_t>(a.count("seed")), 0, 0);
      std::vector<double> u(rows);
      for (auto& v : u) v = rng.uniform(0.0, 0.5);
      const auto target = tl::narma(u, 10);
      if (!target.bounded) throw std::domain_error("NARMA10 diverged on this stream: choose another seed");
      inf::DistrictHeating net(5, pipes, imposed, dt, soil);
      net.reset(soil + 70);
      calx::linalg::Rectangular X(rows, 4);
      for (std::size_t k = 0; k < rows; k++) {
        net.step({soil + 60 + a("swing") * u[k], 0, -2e5, -1.5e5, 0});
        for (std::size_t i = 1; i < 5; i++) X(k, i - 1) = net.temperatures()[i];
      }
      const std::size_t span = static_cast<std::size_t>(std::ceil(flush / dt)) + 2;
      const tl::Split split{200, rows * 2 / 3};
      const auto fullc = tl::compare(X, calx::linalg::Rectangular(0, 0), u, target.y, split, span, 1e-8);
      const auto matched = tl::compare(X, calx::linalg::Rectangular(0, 0), u, target.y, split, 5, 1e-8);
      std::vector<double> k1, j1, j4;
      for (std::size_t k = split.train_end; k < std::min(rows, split.train_end + 300); k++)
        k1.push_back(static_cast<double>(k)), j1.push_back(X(k, 0) - 273.15), j4.push_back(X(k, 3) - 273.15);

      Result r;
      r.summary = "On NARMA10 the junctions' readout errs " + text(fullc.system) + " where a delay line of " + std::to_string(span) + " taps errs " + text(fullc.delay_line) +
                  " and one of 5 taps " + text(matched.delay_line) + "; with the supply imposed the network forgets everything in " + text(flush) + " s.";
      r.values = {value("nrmse", "NRMSE of the network's readout", fullc.system), value("line", "NRMSE of a delay line spanning the longest path", fullc.delay_line),
                  value("line5", "NRMSE of a 5-tap delay line", matched.delay_line), value("flush", "time to flush the longest path", flush, "s"),
                  value("horizon", "the chapter's horizon τ_max/μ_min", tau_max / mu_min, "s"), value("supply", "plant supply at steady state", supply, "W"),
                  value("losses", "ground losses at steady state", losses, "W")};
      r.series.push_back(series("junctions", "two junctions' temperatures, held out", "sample", "", k1, "T", "°C", {"junction 1", "return"}, {j1, j4}));
      Series bars;
      bars.id = "errors", bars.title = "held-out NARMA10 error: the network against delay lines", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"NRMSE"}, bars.ys = {{fullc.system, fullc.delay_line, matched.delay_line}};
      bars.x_label = "network · delay line over the longest path · 5-tap delay line", bars.y_label = "NRMSE";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch69.reservoir", "The district's thermal loops compute with their fading memory, beyond a delay line", "Huang 2026, ch. 69",
                               fullc.system_wins() && fullc.gain() > 1.02,
                               "network " + text(fullc.system) + " against a delay line of " + std::to_string(span) + " taps " + text(fullc.delay_line) + " (gain " + text(fullc.gain()) + ")"));
      r.claims.push_back(claim("ch69.memory", "The network's memory fades over τ_max/μ_min", "Huang 2026, ch. 69, its proposition on fading memory", after > 0,
                               "the chapter's horizon is " + text(tau_max / mu_min / 86400) + " days; with the supply imposed two contents differ by " + text(after) +
                                   " K once the longest path is flushed, after " + text(flush) + " s"));
      r.claims.push_back(claim("ch69.balance", "At steady state the plant supplies the consumers' draw and the ground's losses", "Huang 2026, ch. 69",
                               std::fabs(supply - 3.5e5 - losses) / supply < 1e-6,
                               "plant " + text(supply / 1e3) + " kW, draw 350 kW, losses " + text(losses / 1e3) + " kW"));
      oh::Workload& w = r.workload;
      w.duration = dt;
      w.core_energy = 0;  // the heat the network carries serves the consumers: nothing is spent to make it compute
      w.samples_in = 1, w.bits_in = 8, w.samples_out = 4, w.bits_out = 32;
      w.run_error = fullc.system;
      w.memory_bits = 32.0 * 4;
      // a digital twin of the same network per step: six pipes (a read at the delay, interpolation, loss: about 8 flops
      // each), five junctions (about 4 each) and the readout's four MACs
      w.digital_operations = 6 * 8 + 5 * 4 + 4 * 2;
      w.digital_memory_bits = 32.0 * (2 * 6 + 4);
      w.source = "infrastructure.district-heating, stream " + std::to_string(a.count("seed"));
      r.limits = {"steady flows, no axial dispersion, no wall heat capacity, consumers as declared powers",
                  "the plant's heat and the pumps' work serve the consumers and are not booked"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
