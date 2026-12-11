// The chemical family's experiments (substrates/chemical/; ADR 0223), after the photonics adapter.
//
//   chemical.oregonator         the Oregonator's window of oscillation in f, and an excitable pulse on a chain
//   chemical.bz-array           two BZ cells of different frequency, locked or drifting by their coupling
//   chemical.electrodes         an array of electrochemical oscillators and Kuramoto's transition to partial synchrony
//   chemical.programs           a reaction network computing a function of counts, exactly and along a Gillespie path
//   chemical.dual-rail          Lorenz's flow lowered to a mass-action network by dual rails, held to the flow
//   chemical.bz-reservoir       twelve coupled BZ cells driven by light on NARMA10, beside their linear twin and a delay line
//   chemical.coevolution        a Brusselator whose parameter drifts with its own oscillation: a latch written by input
//   chemical.thermochemical     an exothermic stirred reactor: ignition, extinction and a latch set by the coolant
//   chemical.compartments       two Schlögl compartments (writing below and above D_c) and fronts pinned on a chain
//   chemical.context-gated      an allosteric enzyme read as OR, AND or XOR by its context, and the copies it needs
//   chemical.early-warning      a chemical detector of slowing down on a record that ramps through a fold
//   chemical.energy-audit       the six workloads of engine CC8 on the wall-plug account
//   chemical.context-switch     a three-state switch pumped round a loop of parameters: the geometric charge
//   chemical.clocked-pump       a three-state pump clocked by a field, against the thermodynamic uncertainty relations
//   chemical.hierarchical       a six-state module read through three macro states: its leakage and the bound on it
//   chemical.vibrational-bond   a bond with a vibrational ladder eliminated into a free energy, and Ising decimation
//   chemical.language-energy    the intrinsic energy of a chemical language: Landauer, affinity, mismatch, precision
//   chemical.vacuum             the clocked zero test (absence read by a clock) and the clocked doubler
//   chemical.wave-gates         colliding pulses in an excitable channel compute XOR; a lit gap blocks a pulse
//
// The adapter computes nothing of its own: the runs are the domain's, the readouts tyche's, the floors physis's. The
// chemical models run in scaled time: each experiment declares the seconds a unit stands for (t_unit), as photonics
// declares its filter's time.
#pragma once

#include "experiment.hpp"

#include <physical_computing/chemical/bz_array.hpp>
#include <physical_computing/chemical/bz_reservoir.hpp>
#include <physical_computing/chemical/coevolution.hpp>
#include <physical_computing/chemical/compartments.hpp>
#include <physical_computing/chemical/context_gated.hpp>
#include <physical_computing/chemical/early_warning.hpp>
#include <physical_computing/chemical/electrochemical.hpp>
#include <physical_computing/chemical/energy_audit.hpp>
#include <physical_computing/chemical/field_control.hpp>
#include <physical_computing/chemical/hierarchical.hpp>
#include <physical_computing/chemical/language_energy.hpp>
#include <physical_computing/chemical/oregonator.hpp>
#include <physical_computing/chemical/programs.hpp>
#include <physical_computing/chemical/thermochemical.hpp>
#include <physical_computing/chemical/vacuum.hpp>
#include <physical_computing/chemical/wave_gates.hpp>
#include <physical_computing/computer/square.hpp>

#include <calx/random/stream.hpp>
#include <calx/solvers/roots.hpp>
#include <physis/chemistry/dual_rail.hpp>
#include <physis/chemistry/kinetics.hpp>
#include <physis/dynamics/continuation.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/statistical_mechanics/lumping.hpp>
#include <physis/statistical_mechanics/master_equation.hpp>
#include <physis/units/constants.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace science::physical_computing {

namespace chemical_detail {

inline std::string num(double x) { return Json::number_text(x); }

inline Param time_unit(double v, double lo, double hi, std::string help) { return {"t_unit", "time unit", "s", v, lo, hi, false, true, std::move(help)}; }

// A bar chart over named categories (the categories in the abscissa's label, as photonics draws them).
inline Series bars(std::string id, std::string title, std::string categories, std::string y_label, std::string y_unit,
                   std::vector<std::string> names, std::vector<std::vector<double>> ys) {
  Series s;
  s.id = std::move(id), s.title = std::move(title), s.kind = "bars", s.x_label = std::move(categories);
  s.y_label = std::move(y_label), s.y_unit = std::move(y_unit), s.names = std::move(names), s.ys = std::move(ys);
  for (std::size_t i = 0; i < (s.ys.empty() ? 0 : s.ys[0].size()); i++) s.x.push_back(static_cast<double>(i));
  return s;
}

// The bits that hold a count of n (at least one).
inline double bits_of(double n) { return n < 1 ? 1.0 : std::ceil(std::log2(n + 1)); }

}  // namespace chemical_detail

inline void add_chemical(Catalogue& c) {
  namespace ch = ::physical_computing::chemical;
  namespace pcc = ::physical_computing::computer;
  namespace pd = ::physis::dynamics;
  namespace pchem = ::physis::chemistry;
  namespace sm = ::physis::statistical_mechanics;
  namespace tl = ::tyche::learning;
  using chemical_detail::bars;
  using chemical_detail::bits_of;
  using chemical_detail::num;
  using chemical_detail::time_unit;
  using morphe::arithmetic::Integer;
  using morphe::arithmetic::Rational;

  // ---- the Oregonator ------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.oregonator";
    e.family = "chemical", e.substrate = "Belousov–Zhabotinsky medium", e.title = "The BZ medium: a window of oscillation and an excitable pulse";
    e.header = "substrates/chemical/include/physical_computing/chemical/oregonator.hpp";
    e.model = "the two-variable Oregonator (Field and Noyes 1974; Tyson and Fife 1980), stirred by physis::dynamics::integrate and on a chain by physis::chemistry::FieldKinetics, implicit in the kinetics";
    e.about = "The stirred medium oscillates between two Hopf points in the stoichiometric factor f. Beyond the upper one it "
              "rests but is excitable: on a chain whose lattice resolves the front, a strong kick runs a pulse 25 units and "
              "a weak one dies. The pulse is the BZ medium's primitive for wave logic.";
    e.sources = {"Field and Noyes 1974, J. Chem. Phys. 60, 1877", "Tyson and Fife 1980, J. Chem. Phys. 73, 2224", "Huang 2026, Emerging Computing for Climate Changes, ch. 7–11"};
    e.task = "an excitable pulse carried 25 units along a chain";
    e.profile = "chemical.oregonator";
    e.params = {
        {"epsilon", "ε", "", 0.04, 0.02, 0.1, false, false, "the activator's time relative to the catalyst's"},
        {"q", "q", "", 0.002, 0.001, 0.01, false, true, "the Oregonator's q"},
        {"beyond", "f beyond the upper Hopf point", "", 0.3, 0.05, 1.0, false, false, "the medium rests there and is excitable"},
        {"kick", "kick", "", 0.8, 0.05, 1.0, false, false, "the activator set over the chain's first unit"},
        {"spacing", "lattice spacing", "", 0.1, 0.08, 0.2, false, false, "a front is about √(εD) wide: a coarser lattice pins it"},
        time_unit(1, 0.01, 100, "declared: seconds per unit of scaled time (seconds to minutes in a real gel, wave_gates.hpp)"),
    };
    e.run = [](const Args& a) {
      ch::Oregonator o;
      o.epsilon = a("epsilon"), o.q = a("q");
      const auto hopf = ch::hopf_points_in_f(o);
      const bool window = hopf.size() == 2;
      // the catalyst's range after settling; the claims' runs settle 80 units and watch 25, the drawn sweep 60 and 20
      auto amplitude = [&](double f, double settle = 80.0, double watch = 25.0) {
        ch::Oregonator p = o;
        p.f = f;
        pd::State x{p.steady_u() * 1.2, p.steady_u()};
        pd::integrate(p, 0.0, settle, x, 1e-3);
        double lo = 1e300, hi = -1e300;
        pd::integrate(p, 0.0, watch, x, 1e-3, [&](double, const pd::State& y) { lo = std::min(lo, y[1]), hi = std::max(hi, y[1]); });
        return std::isfinite(hi - lo) ? hi - lo : -1.0;
      };
      const double f_top = window ? hopf[1] : 1.5;
      std::vector<double> fs, amps;
      for (int k = 0; k < 14; k++) {
        const double f = 0.2 + (f_top + 0.6 - 0.2) * k / 13.0;
        fs.push_back(f), amps.push_back(amplitude(f, 60.0, 20.0));
      }
      const double mid_amp = window ? amplitude(0.5 * (hopf[0] + hopf[1])) : 0.0, rest_amp = amplitude(f_top + 0.4);
      // the pulse on a chain beyond the upper Hopf point
      ch::Oregonator ex = o;
      ex.f = f_top + a("beyond");
      const double spacing = a("spacing");
      const std::size_t n = static_cast<std::size_t>(30 / spacing), stride = (n + 149) / 150;
      const std::size_t p10 = static_cast<std::size_t>(10 / spacing), p25 = static_cast<std::size_t>(25 / spacing);
      double h = 0;
      auto pulse = [&](double kick, Field* field, double& speed, double& arrival) {
        auto m = ch::BZMedium::chain(ex, n, spacing);
        for (std::size_t i = 0; i < static_cast<std::size_t>(1.0 / spacing); i++) m.excite(i, 0, kick);
        double far = 0, t10 = -1;
        arrival = -1, speed = 0;
        h = m.stable_step();
        for (int k = 0; k < 120; k++) {
          m.run(0.05, h);
          const auto u = m.activator();
          far = std::max(far, u[p25]);
          if (t10 < 0 && u[p10] > 0.2) t10 = m.time();
          if (arrival < 0 && u[p25] > 0.2) arrival = m.time();
          if (field) {
            field->rows++;
            for (std::size_t i = 0; i < n; i += stride) field->values.push_back(u[i]);
          }
        }
        if (t10 > 0 && arrival > 0) speed = 15 / (arrival - t10);
        return far;
      };
      Field st;
      st.id = "pulse", st.title = "the activator u along the chain (columns) over time (rows, every 0.05)", st.unit = "";
      double speed = 0, arrival = -1, weak_speed = 0, weak_arrival = -1;
      const double far = pulse(a("kick"), &st, speed, arrival);
      st.cols = (n + stride - 1) / stride;
      const double weak = pulse(ex.steady_u() * 1.05, nullptr, weak_speed, weak_arrival);

      Result r;
      r.summary = std::string(window ? "The stirred medium oscillates for f in [" + num(std::round(hopf[0] * 1e4) / 1e4) + ", " + num(std::round(hopf[1] * 1e4) / 1e4) + "]; "
                                     : "No window of oscillation at these ε and q; ") +
                  (far > 0.5 ? "beyond it a kick runs a pulse at speed " + num(std::round(speed * 1e3) / 1e3) + "." : "beyond it the kick did not carry a pulse 25 units.");
      r.values = {value("hopf_lo", "lower Hopf point in f", window ? hopf[0] : -1), value("hopf_hi", "upper Hopf point in f", window ? hopf[1] : -1),
                  value("f", "f of the excitable chain", ex.f), value("speed", "pulse speed", speed, "units per unit time", "between 10 and 25 units; 0 if it did not arrive"),
                  value("peak", "largest u at 25 units, strong kick", far), value("weak", "largest u at 25 units, weak kick", weak),
                  value("amplitude", "catalyst's range at the window's middle", mid_amp)};
      Series s = series("window", "the stirred medium's catalyst range against f", "f", "", fs, "range of v", "", {"range"}, {amps});
      s.note = "positive between the Hopf points, nought beyond";
      r.series.push_back(s);
      r.fields.push_back(st);
      r.claims.push_back(claim("oregonator.window", "The Oregonator oscillates between two Hopf points in f and rests beyond the upper one",
                               "Field and Noyes 1974", window && mid_amp > 0.01 && rest_amp >= 0 && rest_amp < 1e-6,
                               window ? "Hopf points " + num(hopf[0]) + " and " + num(hopf[1]) + "; range " + num(mid_amp) + " at the middle, " + num(rest_amp) + " beyond"
                                      : std::to_string(hopf.size()) + " Hopf points found"));
      r.claims.push_back(claim("oregonator.excitable", "Beyond the upper Hopf point the medium is excitable: a strong kick runs a pulse without decay, a weak one dies",
                               "Tyson and Fife 1980", far > 0.5 && weak < 0.01, "largest u at 25 units: " + num(far) + " (strong), " + num(weak) + " (weak)"));
      oh::Workload& w = r.workload;
      const double t_unit = a("t_unit");
      w.duration = (arrival > 0 ? arrival : 6.0) * t_unit;  // the pulse's arrival at 25 units, or the whole run
      w.samples_in = 1, w.bits_in = 1;                     // the kick
      w.samples_out = 1, w.bits_out = 1;                   // its arrival read at 25 units
      w.memory_bits = 1;
      // a digital machine stepping the same chain: about 40 flops per site and step (the kinetics with their Jacobian
      // for the implicit split step, and the Laplacian), at the run's step
      const double steps = 6.0 / h;
      w.digital_operations = 40.0 * static_cast<double>(n) * steps;
      w.digital_memory_bits = 2 * 64.0 * static_cast<double>(n);
      w.source = "chemical.oregonator";
      r.limits = {"two variables; scaled parameters, not a recipe", "the core's energy (the reaction's free energy dissipated) is not computed by the simulator",
                  "one dimension: spirals and targets in a dish are not run here"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- coupled BZ cells ----------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.bz-array";
    e.family = "chemical", e.substrate = "programmable BZ array", e.title = "Two BZ cells lock when coupled";
    e.header = "substrates/chemical/include/physical_computing/chemical/bz_array.hpp";
    e.model = "Oregonator cells coupled through the activator (Parrilla-Gutierrez et al. 2020), stepped by physis::chemistry::FieldKinetics";
    e.about = "Two cells whose stoichiometric factors differ oscillate at different periods. Uncoupled, the gap between their "
              "peaks drifts; coupled strongly enough, it settles: the cells lock. Locking is the array's way to hold a pattern.";
    e.sources = {"Parrilla-Gutierrez et al. 2020, Nat. Commun. 11, 1442", "Field and Noyes 1974, J. Chem. Phys. 60, 1877"};
    e.task = "phase locking of two oscillating cells";
    e.profile = "chemical.bz-array";
    e.params = {
        {"position", "f's place in the Hopf window", "", 0.5, 0.1, 0.9, false, false, "0 the lower Hopf point, 1 the upper"},
        {"detune", "second cell's f, relative excess", "", 0.05, 0.0, 0.2, false, false, ""},
        {"coupling", "coupling", "", 2.0, 0.0, 5.0, false, false, "through the activator"},
        {"duration", "run", "", 300, 100, 600, false, false, "in scaled time"},
        time_unit(1, 0.01, 100, "declared: seconds per unit of scaled time"),
    };
    e.run = [](const Args& a) {
      ch::Oregonator base;
      const auto hopf = ch::hopf_points_in_f(base);
      if (hopf.size() != 2) throw std::runtime_error("chemical.bz-array: the Oregonator should have two Hopf points in f");
      const double fm = hopf[0] + a("position") * (hopf[1] - hopf[0]);
      ch::Oregonator ca = base, cb = base;
      ca.f = fm, cb.f = fm * (1 + a("detune"));
      const double T = a("duration"), step = 2e-3;
      struct Gaps {
        std::vector<double> g;
        double period = 0;
        std::size_t peaks = 0;
      };
      auto gaps = [&](double coupling) {
        ch::BZArray arr({ca, cb}, {{0, 1, coupling}});
        const auto peaks = arr.run(T, step);
        Gaps out;
        out.peaks = std::min(peaks[0].size(), peaks[1].size());
        if (peaks[0].size() < 8 || peaks[1].size() < 8) return out;
        const std::size_t n = out.peaks;
        out.period = (peaks[0].back() - peaks[0][peaks[0].size() - 6]) / 5;
        for (std::size_t k = n > 12 ? n - 12 : 0; k < n; k++) out.g.push_back((peaks[1][k] - peaks[0][k]) / out.period);
        return out;
      };
      const Gaps on = gaps(a("coupling")), off = gaps(0.0);
      auto spread = [](const std::vector<double>& g) {
        if (g.empty()) return -1.0;
        const auto [lo, hi] = std::minmax_element(g.begin(), g.end());
        return *hi - *lo;
      };
      const double s_on = spread(on.g), s_off = off.g.empty() ? -1.0 : std::fabs(off.g.back() - off.g.front());
      const bool locked = s_on >= 0 && s_on < 0.01;
      Result r;
      r.summary = on.g.empty() ? "The cells did not oscillate long enough to compare their peaks."
                               : locked ? "Coupled, the cells lock: the gap between their peaks varies by " + (s_on < 1e-4 ? std::string("less than 10⁻⁴") : num(std::round(s_on * 1e4) / 1e4)) + " of a period."
                                        : "Coupled at this strength the cells do not lock: the gap between their peaks varies by " + num(std::round(s_on * 1e3) / 1e3) + " of a period.";
      r.values = {value("period", "period of the first cell", on.period, "units"), value("spread", "spread of the gap, coupled", s_on, "periods"),
                  value("drift", "drift of the gap, uncoupled", s_off, "periods"), value("peaks", "peaks compared", static_cast<double>(on.peaks)),
                  value("f", "f of the first cell", fm)};
      std::vector<double> idx_on, idx_off;
      for (std::size_t k = 0; k < on.g.size(); k++) idx_on.push_back(static_cast<double>(k));
      for (std::size_t k = 0; k < off.g.size(); k++) idx_off.push_back(static_cast<double>(k));
      if (!on.g.empty()) r.series.push_back(series("gap-coupled", "gap between the cells' peaks, coupled (last peaks)", "peak", "", idx_on, "gap", "periods", {"coupled"}, {on.g}));
      if (!off.g.empty()) r.series.push_back(series("gap-uncoupled", "gap between the cells' peaks, uncoupled", "peak", "", idx_off, "gap", "periods", {"uncoupled"}, {off.g}));
      r.claims.push_back(claim("bz-array.lock", "Coupled BZ cells of different frequency lock, so that an array holds a pattern of phases",
                               "Parrilla-Gutierrez et al. 2020", locked && s_off > 0.05,
                               "spread coupled " + num(s_on) + " periods; drift uncoupled " + num(s_off) + " periods"));
      oh::Workload& w = r.workload;
      w.duration = T * a("t_unit");
      w.samples_in = 2, w.bits_in = 16;   // the two cells' settings
      w.samples_out = static_cast<double>(2 * on.peaks), w.bits_out = 8.0 * w.samples_out;  // the peaks read by a camera
      w.memory_bits = w.bits_out;
      // a digital machine integrating the two cells at the run's step: about 30 flops per cell and step
      w.digital_operations = 30.0 * 2 * T / step;
      w.digital_memory_bits = 4 * 64.0;
      w.source = "chemical.bz-array";
      r.limits = {"two cells, one coupling; the 5 × 5 array and its light control are not run", "the reaction's dissipated free energy is not computed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- electrochemical oscillators -----------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.electrodes";
    e.family = "chemical", e.substrate = "electrochemical oscillators", e.title = "An array of dissolving electrodes synchronises";
    e.header = "substrates/chemical/include/physical_computing/chemical/electrochemical.hpp";
    e.model = "nickel electrodes in acid as phase oscillators coupled all to all through a common resistance: Kuramoto's network with a Lorentzian of natural frequencies (Kiss, Zhai and Hudson 2002; physis::dynamics::Kuramoto)";
    e.about = "Below K_c = 2γ the electrodes keep their own frequencies; above it a part of them locks and the order "
              "parameter rises as √(1 − 2γ/K). The sweep runs the array at each coupling.";
    e.sources = {"Kiss, Zhai and Hudson 2002, Science 296, 1676", "Kuramoto 1984, Chemical Oscillations, Waves, and Turbulence"};
    e.task = "synchronisation of an oscillator array";
    e.profile = "chemical.electrodes";
    e.params = {
        {"electrodes", "electrodes", "", 500, 50, 1000, true, false, ""},
        {"frequency", "centre frequency", "1/unit", 0.4, 0.05, 2.0, false, false, "ω₀ / 2π"},
        {"gamma", "half-width γ", "rad/unit", 0.05, 0.01, 0.2, false, false, "of the Lorentzian of natural frequencies"},
        {"coupling", "coupling K / K_c", "", 2.0, 0.0, 4.0, false, false, ""},
        {"duration", "run", "units", 400, 100, 800, false, false, "the last quarter averaged"},
        {"power", "electrical power per electrode", "W", 1e-3, 1e-5, 1e-1, false, true, "declared: the dissolution current times the potential"},
        time_unit(1, 0.01, 100, "declared: seconds per unit (Kiss, Zhai and Hudson's electrodes oscillate at a fraction of a hertz)"),
    };
    e.run = [](const Args& a) {
      const std::size_t N = a.count("electrodes");
      const double w0 = 2 * std::numbers::pi * a("frequency"), g = a("gamma"), T = a("duration"), step = 0.05;
      // r(t) over the run in 40 chunks, each the mean of the order parameter over the chunk; the result the mean over the last quarter
      auto course = [&](double K, std::vector<double>& rt) {
        ch::ElectrodeArray arr(N, w0, g);
        double last = 0;
        for (int k = 0; k < 40; k++) {
          rt.push_back(arr.run(K, T / 40, T / 40, step));
          if (k >= 30) last += rt.back() / 10;
        }
        return last;
      };
      ch::ElectrodeArray probe(N, w0, g);
      const double Kc = probe.critical_coupling(), K = a("coupling") * Kc;
      std::vector<double> r_main, r_half, r_two;
      const double rK = course(K, r_main);
      const double rh = course(0.5 * Kc, r_half);
      const double rt2 = std::fabs(a("coupling") - 2) < 1e-12 ? rK : course(2 * Kc, r_two);
      std::vector<double> ts, pred, pred_half;
      for (int k = 0; k < 40; k++) ts.push_back(T * (k + 1) / 40.0), pred.push_back(probe.predicted_order(K)), pred_half.push_back(0.0);
      Result r;
      r.summary = "At K = " + num(std::round(a("coupling") * 100) / 100) + " K_c the order parameter is " + num(std::round(rK * 1e3) / 1e3) + " (Kuramoto's √(1 − 2γ/K): " +
                  num(std::round(probe.predicted_order(K) * 1e3) / 1e3) + ").";
      r.values = {value("kc", "critical coupling K_c = 2γ", Kc), value("r", "order parameter r", rK), value("predicted", "√(1 − 2γ/K) (0 below K_c)", probe.predicted_order(K)),
                  value("r_half", "r at K_c / 2", rh), value("r_two", "r at 2 K_c", rt2)};
      r.series.push_back(series("course", "the order parameter over the run, at K and at K_c / 2, with Kuramoto's values", "t", "units", ts, "r", "",
                                {"at K", "at K_c / 2", "√(1 − 2γ/K)", "0"}, {r_main, r_half, pred, pred_half}));
      r.claims.push_back(claim("electrodes.transition", "An array of chemical oscillators passes to partial synchrony at K_c = 2γ, its order parameter √(1 − 2γ/K) above it",
                               "Kiss, Zhai and Hudson 2002; Kuramoto 1984", std::fabs(rt2 - probe.predicted_order(2 * Kc)) < 0.04 && rh < 0.12,
                               "r = " + num(rt2) + " at 2K_c against " + num(probe.predicted_order(2 * Kc)) + "; r = " + num(rh) + " at K_c/2"));
      oh::Workload& w = r.workload;
      w.duration = T * a("t_unit");
      // the core: the electrodes' own electrical power over the run (the potentiostat's losses by the profile's core_efficiency)
      w.core_energy = static_cast<double>(N) * a("power") * w.duration;
      w.samples_in = 1, w.bits_in = 8;                                      // the coupling resistance set
      w.samples_out = static_cast<double>(N), w.bits_out = 8.0 * static_cast<double>(N);  // each electrode's current read once
      w.memory_bits = w.bits_out;
      // a digital machine running the same phases by mean field: about 20 flops per electrode and step, at the run's step
      w.digital_operations = 20.0 * static_cast<double>(N) * T / step;
      w.digital_memory_bits = 64.0 * static_cast<double>(N);
      w.source = "chemical.electrodes";
      r.limits = {"phases only, not the electrodes' current and potential; the map from resistance to K is not modelled", "the electrodes dissolve: the array is consumed slowly"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- programs on counts --------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.programs";
    e.family = "chemical", e.substrate = "chemical reaction network", e.title = "A reaction network computes a function of counts";
    e.header = "substrates/chemical/include/physical_computing/chemical/programs.hpp";
    e.model = "networks of mass action as Markov chains on counts, absorbed exactly in rationals (physis::chemistry::absorption) and sampled by Gillespie's method";
    e.about = "Sum, double, half, min and max are each computed by a few reactions whatever order they fire in: the chain "
              "is absorbed with the output g(x) with probability exactly 1. One Gillespie path gives the time it takes.";
    e.sources = {"Chen, Doty and Soloveichik 2014, Natural Computing 13, 517", "Soloveichik, Cook, Winfree and Bruck 2008, Natural Computing 7, 615"};
    e.task = "a function of counts: x₁ + x₂, 2x, ⌊x/2⌋, min or max";
    e.profile = "chemical.programs";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"program", "program", "", 4, 0, 4, true, false, "0 sum, 1 double, 2 half, 3 min, 4 max"},
        {"x1", "x₁", "molecules", 3, 0, 8, true, false, ""},
        {"x2", "x₂", "molecules", 2, 0, 8, true, false, "unused by double and half"},
        {"t_unit", "time unit", "s", 1, 1e-3, 1e3, false, true, "declared: the inverse of a reaction's rate constant times the volume"},
        {"seed", "seed", "", 1, 0, 1000, true, false, "of the Gillespie path"},
    };
    e.run = [](const Args& a) {
      const int which = static_cast<int>(a.count("program"));
      const ch::Program p = which == 0 ? ch::sum_program() : which == 1 ? ch::double_program() : which == 2 ? ch::half_program() : which == 3 ? ch::min_program() : ch::max_program();
      std::vector<long long> x;
      const long long x1 = static_cast<long long>(a.count("x1")), x2 = static_cast<long long>(a.count("x2"));
      x.push_back(x1);
      if (p.inputs.size() > 1) x.push_back(x2);
      const long long want = which == 0 ? x1 + x2 : which == 1 ? 2 * x1 : which == 2 ? x1 / 2 : which == 3 ? std::min(x1, x2) : std::max(x1, x2);
      const auto law = ch::run_exactly(p, x);
      const bool exact = law.size() == 1 && law.begin()->first == want && law.begin()->second == Rational(1);
      // one path
      pchem::State start(p.network.species.size(), 0);
      for (std::size_t k = 0; k < p.inputs.size(); k++) start[p.network.find(p.inputs[k])] = x[k];
      calx::random::Stream rng(a.count("seed"), 41, 0, 0);
      std::vector<double> times;
      std::vector<pchem::State> states;
      pchem::gillespie(p.network, start, 1e9, rng, times, states);
      const std::size_t out = p.network.find(p.output);
      std::vector<double> tt, yy;
      for (std::size_t k = 0; k < times.size(); k++) tt.push_back(times[k]), yy.push_back(static_cast<double>(states[k][out]));
      const double t_end = times.empty() ? 0.0 : times.back();
      std::vector<double> outputs, probs;
      for (const auto& [y, pr] : law) outputs.push_back(static_cast<double>(y)), probs.push_back(pr.to_double());
      Result r;
      r.summary = p.name + " of (" + std::to_string(x1) + (p.inputs.size() > 1 ? ", " + std::to_string(x2) : std::string()) + ") is " +
                  (exact ? std::to_string(want) + " with probability exactly 1." : "not computed exactly: the output's law has " + std::to_string(law.size()) + " values.");
      r.values = {value("output", "the output on the path", yy.empty() ? 0.0 : yy.back()), value("expected", "g(x)", static_cast<double>(want)),
                  value("values", "output values with positive probability", static_cast<double>(law.size())),
                  value("firings", "reactions fired on the path", static_cast<double>(times.empty() ? 0 : times.size() - 1)),
                  value("time", "time to absorption on the path", t_end, "units")};
      Series lawbars = bars("law", "the output's law at absorption, exactly", "output y = " + [&] {
        std::string s;
        for (double v : outputs) s += (s.empty() ? "" : " · ") + num(v);
        return s;
      }(), "probability", "", {"P(y)"}, {probs});
      r.series.push_back(lawbars);
      if (tt.size() >= 2) {
        Series path = series("path", "the output along one Gillespie path", "time", "units", tt, "Y", "molecules", {"Y"}, {yy});
        path.kind = "steps";
        r.series.push_back(path);
      }
      r.claims.push_back(claim("crn.stable", "A deterministic reaction network computes its function of counts whatever order its reactions fire in",
                               "Chen, Doty and Soloveichik 2014", exact, "law of the output: " + std::to_string(law.size()) + " value(s); g(x) = " + std::to_string(want)));
      oh::Workload& w = r.workload;
      w.duration = t_end * a("t_unit");
      w.samples_in = static_cast<double>(x.size());
      w.bits_in = 0;
      for (long long v : x) w.bits_in += bits_of(static_cast<double>(v));
      w.samples_out = 1, w.bits_out = bits_of(static_cast<double>(want));
      w.success = exact ? 1.0 : (law.count(want) ? law.at(want).to_double() : 0.0);
      w.memory_bits = w.bits_out;
      w.digital_operations = 1;  // one addition, shift, comparison or doubling
      w.digital_memory_bits = w.bits_in + w.bits_out;
      w.source = "chemical.programs, seed " + std::to_string(a.count("seed"));
      r.limits = {"well mixed, every rate 1 per unit; the molecules are counted, not read optically", "the reactions' free energy is not computed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- dual rails ----------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.dual-rail";
    e.family = "chemical", e.substrate = "chemical reaction network", e.title = "Lorenz's flow on dual rails";
    e.header = "substrates/chemical/include/physical_computing/chemical/programs.hpp";
    e.model = "a polynomial ODE lowered to mass action by dual rails x = x⁺ − x⁻ with x⁺ + x⁻ → ∅ (Fages et al. 2017; physis::chemistry::dual_rail), held to the flow by computer::commutes";
    e.about = "Lorenz's three equations become six species and their reactions. From each start the network, read as "
              "differences of its rails, follows the flow: the commuting square holds within 10⁻⁶.";
    e.sources = {"Fages, Le Guludec, Bournez and Pouly 2017, CMSB 2017, LNCS 10545, 108", "Lorenz 1963"};
    e.task = "Lorenz's flow to a time t";
    e.profile = "chemical.dual-rail";
    e.params = {
        {"sigma", "σ", "", 10, 1, 20, true, false, ""},
        {"rho", "ρ", "", 28, 1, 50, true, false, "b = 8/3"},
        {"t_end", "horizon", "units", 0.5, 0.1, 1.0, false, false, ""},
        {"starts", "starts", "", 10, 1, 20, true, false, "the cases of the square"},
        {"bits", "bits per concentration", "bit", 8, 4, 16, true, false, "set and read"},
        time_unit(1, 1e-3, 1e3, "declared: seconds per unit of the network's time"),
    };
    e.run = [](const Args& a) {
      const long long sigma = static_cast<long long>(a.count("sigma")), rho = static_cast<long long>(a.count("rho"));
      const auto P = pchem::lorenz_polynomials(Rational(sigma), Rational(rho), Rational(Integer(8), Integer(3)));
      const auto D = ch::lower_flow(P);
      const double T = a("t_end"), h = 1e-4;
      std::vector<pd::State> K;
      for (std::size_t k = 0; k < a.count("starts"); k++) K.push_back({-8.0 + 1.7 * k, 5.0 - 1.1 * k, 15.0 + 1.3 * k});
      auto encode = [&](const pd::State& x) {
        pd::State c(6, 0.0);
        for (int i = 0; i < 3; i++) c[D.plus[i]] = std::max(x[i], 0.0), c[D.minus[i]] = std::max(-x[i], 0.0);
        return c;
      };
      auto field = [&](double, const pd::State& y, pd::State& dy) { pchem::mass_action(D.network, y, dy); };
      auto evolve = [&](pd::State cc) {
        pd::integrate(field, 0.0, T, cc, h);
        return cc;
      };
      auto read = [&](const pd::State& cc) { return pd::State{cc[D.plus[0]] - cc[D.minus[0]], cc[D.plus[1]] - cc[D.minus[1]], cc[D.plus[2]] - cc[D.minus[2]]}; };
      const pd::Lorenz lorenz{static_cast<double>(sigma), static_cast<double>(rho), 8.0 / 3.0};
      auto model = [&](pd::State x) {
        pd::integrate(lorenz, 0.0, T, x, h);
        return x;
      };
      auto metric = [](const pd::State& u, const pd::State& v) {
        double d = 0;
        for (std::size_t i = 0; i < u.size(); i++) d = std::max(d, std::fabs(u[i] - v[i]));
        return d;
      };
      const auto v = pcc::commutes(K, encode, evolve, read, model, metric, 1e-6, pcc::Map::linear, pcc::Map::linear);
      // the first start's trajectory, both ways
      std::vector<double> t1, xa, xb;
      {
        pd::State cc = encode(K[0]);
        pd::integrate(field, 0.0, T, cc, h, [&](double t, const pd::State& y) { t1.push_back(t), xa.push_back(y[D.plus[0]] - y[D.minus[0]]); });
        pd::State x = K[0];
        pd::integrate(lorenz, 0.0, T, x, h, [&](double, const pd::State& y) { xb.push_back(y[0]); });
        const std::size_t m = std::min({t1.size(), xa.size(), xb.size()});
        t1.resize(m), xa.resize(m), xb.resize(m);
      }
      Result r;
      r.summary = v.holds ? "The dual-rail network follows Lorenz's flow from every start: largest error " + num(v.error) + "."
                          : "The square does not commute within 10⁻⁶: largest error " + num(v.error) + ".";
      r.values = {value("error", "largest error over the starts", v.error), value("tolerance", "tolerance", v.tolerance),
                  value("species", "species", static_cast<double>(D.network.species.size())), value("reactions", "reactions", static_cast<double>(D.network.reactions.size())),
                  value("cases", "starts", static_cast<double>(v.cases))};
      r.series.push_back(series("x", "x(t) from the first start: the network read by its rails, and the flow", "t", "units", t1, "x", "", {"network", "flow"}, {xa, xb}));
      r.claims.push_back(claim("crn.dual-rail", "Any polynomial ODE is realised by a mass-action network after a dual-rail encoding",
                               "Fages et al. 2017", v.holds, "largest error " + num(v.error) + " over " + std::to_string(v.cases) + " starts, tolerance 1e-6"));
      oh::Workload& w = r.workload;
      const double bits = a("bits");
      w.duration = T * a("t_unit");
      w.samples_in = 6, w.bits_in = 6 * bits;  // the six rails' concentrations set
      w.samples_out = 6, w.bits_out = 6 * bits;
      // no run_error: the lowering's error is deterministic, not a run's random error (it is in the values)
      w.memory_bits = w.bits_out;
      // a digital machine integrating Lorenz's flow by RK4 at the run's step: four evaluations of ten flops and their combination, about 60 a step
      w.digital_operations = 60.0 * T / h;
      w.digital_memory_bits = 3 * 64.0;
      w.source = "chemical.dual-rail";
      r.limits = {"rate constants as written, no leak, no volume: the network's realisation in DNA is molecular.strand-displacement's",
                  "a chaotic flow is followed only for a short horizon; a long run would be judged by its invariants"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the BZ reservoir ----------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.bz-reservoir";
    e.family = "chemical", e.substrate = "photosensitive BZ cell network", e.title = "Coupled BZ cells driven by light learn NARMA10";
    e.header = "substrates/chemical/include/physical_computing/chemical/bz_reservoir.hpp";
    e.model = "excitable Oregonator cells on a ring with chords, each lit by φ₀ + g w_i (u − u_ref), held for τ_h per input (the manuscripts' engine CC2), read by tyche::learning::compare";
    e.about = "The cells' 24 concentrations are read by a linear readout trained on NARMA10, and the same readout is trained "
              "on the network's linear twin and on a delay line of ten taps: the chemistry computes only if it beats both.";
    e.sources = {"the chemistry-computing manuscripts, engines CC2 and CC13", "Huang 2026, ch. 7–11", "Jaeger 2002, GMD Report 152"};
    e.task = "NARMA10, one step ahead";
    e.profile = "chemical.bz-reservoir";
    e.params = {
        {"cells", "cells", "", 12, 4, 24, true, false, "each gives two features"},
        {"hold", "hold τ_h", "units", 0.25, 0.1, 0.75, false, false, "each input's duration"},
        {"light_gain", "light gain g", "", 0.01, 0.0025, 0.04, false, true, "at most 0.04 with φ₀ = 0.01"},
        {"ring", "ring coupling", "", 0.5, 0.0, 2.0, false, false, ""},
        {"chord", "chord coupling", "", 0.3, 0.0, 2.0, false, false, ""},
        {"samples", "symbols", "", 2000, 800, 4000, true, false, "the first 200 wash out; five ninths of the rest train"},
        {"led_power", "LED power", "W", 5e-3, 1e-4, 0.1, false, true, "declared: energy_audit.hpp's W3, LED and sensor at 5 mW"},
        time_unit(1, 0.01, 100, "declared: seconds per unit of scaled time"),
        {"seed", "seed", "", 1, 0, 1000, true, false, "of the inputs and the cells' draws"},
    };
    e.run = [](const Args& a) {
      ch::BZReservoirOptions o;
      o.cells = a.count("cells"), o.hold = a("hold"), o.light_gain = a("light_gain"), o.ring = a("ring"), o.chord = a("chord");
      const std::uint64_t seed = a.count("seed");
      o.seed = 20261207 + seed - 1;
      const ch::BZReservoir R(o);
      const std::size_t T = a.count("samples"), N = R.features();
      calx::random::Stream rng(20261209 + seed - 1, 7, 0, 0);
      std::vector<double> u(T);
      for (auto& x : u) x = rng.uniform(0.0, 0.5);
      const tl::Split split{200, 200 + (T - 200) * 5 / 9};
      const auto target = tl::narma(u, 10);
      const auto X = ch::standardise(R.drive(u), split.washout, split.train_end);
      const auto L = ch::standardise(R.linear_twin(u), split.washout, split.train_end);
      const auto cmp = tl::compare(X, L, u, target.y, split, 10, 1e-6);
      const auto mx = tl::memory_capacity(X, u, split, 30, 1e-6), ml = tl::memory_capacity(L, u, split, 30, 1e-6);
      const auto fit = tl::fit_readout(X, target.y, split.washout, split.train_end);
      const auto yhat = tl::apply_readout(fit, X);
      Result r;
      r.summary = cmp.system_wins() ? "The BZ network beats its linear twin and the delay line on NARMA10."
                                    : "A baseline does as well as the BZ network or better: on NARMA10 the chemistry does not compute beyond them.";
      r.values = {value("nrmse", "NRMSE of the network", cmp.system), value("twin", "NRMSE of the linear twin", cmp.linear_twin),
                  value("line", "NRMSE of a ten-tap delay line", cmp.delay_line), value("gain", "best baseline / network", cmp.gain()),
                  value("memory", "memory capacity of the network", mx.total), value("memory_twin", "memory capacity of the twin", ml.total),
                  value("symbol", "symbol time", o.hold * a("t_unit"), "s")};
      std::vector<double> t, y1, y2;
      for (std::size_t n = split.train_end; n < std::min(T, split.train_end + 300); n++) t.push_back(static_cast<double>(n)), y1.push_back(target.y[n]), y2.push_back(yhat[n]);
      r.series.push_back(series("narma", "NARMA10 held out: the target and the network's readout", "symbol", "", t, "y", "", {"target", "network"}, {y1, y2}));
      r.series.push_back(bars("errors", "held-out error: the network against its baselines", "network · linear twin · delay line", "NRMSE", "", {"NRMSE"},
                              {{cmp.system, cmp.linear_twin, cmp.delay_line}}));
      r.claims.push_back(claim("cc2.narma", "The chemical nonlinearity of a BZ network computes NARMA10 beyond its linear twin and a delay line",
                               "the chemistry-computing manuscripts, engine CC2", cmp.system_wins(),
                               "network " + num(cmp.system) + ", linear twin " + num(cmp.linear_twin) + ", delay line " + num(cmp.delay_line)));
      r.claims.push_back(claim("jaeger.bound", "The memory capacity of a reservoir is at most its number of features",
                               "Jaeger 2002", mx.total <= static_cast<double>(N) && ml.total <= static_cast<double>(N),
                               "network " + num(mx.total) + ", twin " + num(ml.total) + ", features " + std::to_string(N)));
      oh::Workload& w = r.workload;
      w.duration = o.hold * a("t_unit");
      w.samples_in = 1, w.bits_in = 8;                                        // the input's light level
      w.samples_out = static_cast<double>(N), w.bits_out = 8.0 * static_cast<double>(N);  // every cell's two concentrations read by a camera
      w.delivered_power = a("led_power");                                     // the light that writes the input
      // no run_error: the readout's NRMSE is a deterministic error of the trained system, not a run's noise
      w.memory_bits = 32.0 * static_cast<double>(N);                          // the readout's weights read once a symbol
      // a digital echo-state network of the same size: per node a ring, a chord and the input (three MACs) and a
      // nonlinearity (about ten flops), and the readout's MAC: about 15 flops per feature
      w.digital_operations = 15.0 * static_cast<double>(N);
      w.digital_memory_bits = 2 * 32.0 * static_cast<double>(N);
      w.source = "chemical.bz-reservoir, seed " + std::to_string(seed);
      r.limits = {"scaled Oregonator cells, light as a bromide source only; the reaction's free energy is not computed",
                  "the readout's multiply–accumulates run on a digital machine and are booked at memory, not at the core"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- co-evolution: a latch -----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.coevolution";
    e.family = "chemical", e.substrate = "Brusselator with a slow library", e.title = "A chemical latch written by its own oscillation";
    e.header = "substrates/chemical/include/physical_computing/chemical/coevolution.hpp";
    e.model = "a Brusselator whose b = b(s) is set by a slow library s that grows with ⟨x²⟩ (the manuscripts' engine CC6, part C1), averaged at O(ε)";
    e.about = "The library's averaged drift is negative near 0 and positive near 1: two stable states. An input of +1 pushes "
              "it to 1 and the oscillation then holds it; −1 resets it to 0 and the medium falls silent. The run writes both.";
    e.sources = {"the chemistry-computing manuscripts, engine CC6 (C1)", "Prigogine and Lefever 1968, J. Chem. Phys. 48, 1695"};
    e.task = "a bit written and held";
    e.profile = "chemical.coevolution";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"a", "a", "", 1.0, 0.5, 2.0, false, false, "the Brusselator's feed"},
        {"b0", "b at s = 0", "", 1.6, 1.0, 2.5, false, false, "below the Hopf point 1 + a²"},
        {"kappa", "κ, the library's reach", "", 0.8, 0.2, 1.5, false, false, "b = b₀ + κ s"},
        {"epsilon", "ε, the library's slowness", "", 0.01, 0.005, 0.05, false, true, ""},
        {"write", "write and hold", "units", 600, 200, 1200, false, false, "input for this long, then free for as long"},
        time_unit(1, 0.01, 100, "declared: seconds per unit of scaled time"),
    };
    e.run = [](const Args& a) {
      ch::Coevolution C;
      C.a = a("a"), C.b0 = a("b0"), C.kappa = a("kappa"), C.epsilon = a("epsilon");
      const double Tw = a("write");
      std::vector<double> ss, drift;
      for (int k = 1; k <= 19; k++) {
        const double s = 0.05 * k;
        const auto cyc = C.frozen(C.b_of(s));
        ss.push_back(s), drift.push_back(C.averaged_drift(s, cyc.mean_x2));
      }
      int changes = 0;
      for (std::size_t k = 1; k < drift.size(); k++)
        if ((drift[k] > 0) != (drift[k - 1] > 0)) changes++;
      std::vector<double> tw, sw;
      auto latch = [&](double s0, double input, bool running, double& s_end, double& var, bool record) {
        const auto start = running ? C.frozen(C.b_of(s0)) : C.frozen(C.b0 - 1);
        pd::State z{running ? start.x : C.a, running ? start.y : C.b_of(s0) / C.a, s0};
        double t0 = 0;
        auto observe = [&](double t, const pd::State& q) {
          if (record && (tw.empty() || t0 + t - tw.back() >= 2.0)) tw.push_back(t0 + t), sw.push_back(q[2]);
        };
        C.run(z, Tw, [&](double) { return input; }, observe);
        t0 = Tw;
        C.run(z, Tw, {}, observe);
        double m = 0, m2 = 0;
        int k = 0;
        C.run(z, 100, {}, [&](double, const pd::State& q) { m += q[0], m2 += q[0] * q[0], k++; });
        s_end = z[2], var = m2 / k - (m / k) * (m / k);
      };
      double s1, v1, s0, v0;
      latch(0.05, +1.0, false, s1, v1, true);
      latch(0.95, -1.0, true, s0, v0, false);
      const bool wrote = s1 > 0.95 && v1 > 0.1 && s0 < 0.05 && v0 < 1e-6;
      Result r;
      r.summary = wrote ? "+1 writes 1 and −1 writes 0, and each is held after the input ends." : "The latch did not hold both writes at these parameters.";
      r.values = {value("hopf", "Hopf point 1 + a²", C.hopf_b()), value("s1", "library after writing 1", s1), value("var1", "variance of x, written 1", v1),
                  value("s0", "library after writing 0", s0), value("var0", "variance of x, written 0", v0)};
      r.series.push_back(series("drift", "the library's averaged drift against s", "s", "", ss, "ds/dt", "1/unit", {"drift"}, {drift}));
      r.series.push_back(series("write", "the library while 1 is written, then held", "t", "units", tw, "s", "", {"s"}, {sw}));
      r.claims.push_back(claim("cc6.bistable", "The library is bistable: its drift is negative near 0, positive near 1, with one zero between",
                               "the chemistry-computing manuscripts, engine CC6 (C1)", !drift.empty() && drift.front() < 0 && drift.back() > 0 && changes == 1,
                               "drift " + num(drift.front()) + " at s = 0.05, " + num(drift.back()) + " at s = 0.95, " + std::to_string(changes) + " change(s) of sign"));
      r.claims.push_back(claim("cc6.latch", "An input of +1 writes 1 and −1 writes 0, each held after the input ends",
                               "the chemistry-computing manuscripts, engine CC6 (C1)", wrote,
                               "written 1: s " + num(s1) + ", var x " + num(v1) + "; written 0: s " + num(s0) + ", var x " + num(v0)));
      oh::Workload& w = r.workload;
      w.duration = 2 * Tw * a("t_unit");  // one write: the input, then the hold that shows it kept
      w.samples_in = 1, w.bits_in = 1;
      w.samples_out = 1, w.bits_out = 1;
      w.erased_bits = 1;                  // the bit held before is overwritten
      w.memory_bits = 1;
      w.digital_operations = 1;           // a digital latch: one store
      w.digital_memory_bits = 1;
      w.source = "chemical.coevolution";
      r.limits = {"scaled kinetics, not a recipe; the reaction's free energy is not computed", "noise free: the latch's errors under fluctuation are not run"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the exothermic reactor ----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.thermochemical";
    e.family = "chemical", e.substrate = "exothermic stirred reactor", e.title = "A reactor that ignites and extinguishes: a latch set by the coolant";
    e.header = "substrates/chemical/include/physical_computing/chemical/thermochemical.hpp";
    e.model = "the exothermic CSTR of Uppal, Ray and Poore (1974) in its dimensionless form, with folds and a Hopf point found in closed form (the manuscripts' engine CC6, part C2)";
    e.about = "Swept up in coolant temperature the reactor ignites beyond one fold; swept down it falls where its ignited "
              "branch loses stability. Between them it is bistable, and a hot or cold transient of the coolant sets or resets it.";
    e.sources = {"Uppal, Ray and Poore 1974, Chem. Eng. Sci. 29, 967", "the chemistry-computing manuscripts, engine CC6 (C2)"};
    e.task = "a bit written by a thermal transient and held";
    e.profile = "chemical.thermochemical";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"damkohler", "Damköhler number Da", "", 0.065, 0.04, 0.09, false, false, ""},
        {"heat", "heat of reaction B", "", 15, 8, 20, false, false, ""},
        {"cooling", "cooling β", "", 1.0, 0.5, 2.0, false, false, ""},
        {"activation", "activation γ", "", 20, 10, 30, false, false, ""},
        {"pulse", "transient beyond the fold", "", 1.0, 0.2, 2.0, false, false, "in θ_c"},
        {"t_unit", "residence time", "s", 60, 1, 3600, false, true, "declared: the reactor's residence time, its unit of time"},
    };
    e.run = [](const Args& a) {
      ch::ExothermicReactor R;
      R.damkohler = a("damkohler"), R.heat = a("heat"), R.cooling = a("cooling"), R.activation = a("activation");
      const auto folds = R.folds();
      const auto hp = R.hopf_points();
      Result r;
      oh::Workload& w = r.workload;
      w.samples_in = 1, w.bits_in = 1, w.samples_out = 1, w.bits_out = 1, w.memory_bits = 1;
      w.digital_operations = 1, w.digital_memory_bits = 1;
      w.source = "chemical.thermochemical";
      r.limits = {"dimensionless; heat and mass in one stirred volume; the feed's flow and its chemistry are declared, not run",
                  "the reaction's heat is computed in the model's units only: its energy in joules is not"};
      if (folds.size() != 2) {
        r.summary = "No bistable window at these parameters: the reactor has " + std::to_string(folds.size()) + " fold(s).";
        r.values = {value("folds", "folds", static_cast<double>(folds.size()))};
        r.claims.push_back(claim("cc6.hysteresis", "Between ignition and extinction the reactor is bistable, and a thermal transient sets or resets it",
                                 "the chemistry-computing manuscripts, engine CC6 (C2)", false, "no pair of folds"));
        w.duration = 230 * a("t_unit");
        return r;
      }
      const double ignite = std::max(folds[0].second, folds[1].second), extinguish = std::min(folds[0].second, folds[1].second);
      const double lost = hp.empty() ? extinguish : hp[0].second;
      const double lo = extinguish - 1, hi = ignite + 1, dg = 0.02;
      std::vector<double> grid;
      for (double g = lo; g <= hi + 1e-12; g += dg) grid.push_back(g);
      std::vector<double> up(grid.size()), down(grid.size());
      pd::State z{R.steady_conversion(-1), -1};
      double jump_up = 1e300, jump_down = -1e300;
      for (std::size_t i = 0; i < grid.size(); i++) {
        R.run(z, 60, [&](double) { return grid[i]; });
        up[i] = z[0];
        if (i > 0 && up[i] - up[i - 1] > 0.3 && jump_up > 1e299) jump_up = grid[i];
      }
      for (std::size_t i = grid.size(); i-- > 0;) {
        R.run(z, 60, [&](double) { return grid[i]; });
        down[i] = z[0];
        if (i + 1 < grid.size() && down[i + 1] - down[i] > 0.3 && jump_down < -1e299) jump_down = grid[i];
      }
      double gap = 0;
      for (std::size_t i = 0; i < grid.size(); i++)
        if (grid[i] > lost && grid[i] < ignite) gap = std::max(gap, down[i] - up[i]);
      const double mid = 0.5 * (ignite + extinguish);
      std::vector<double> roots;
      double prev = R.coolant_for(-2) - mid;
      for (int i = 1; i <= 20000; i++) {
        const double th = -2 + 0.001 * i, v = R.coolant_for(th) - mid;
        if ((v > 0) != (prev > 0)) roots.push_back(calx::solvers::brent([&](double t) { return R.coolant_for(t) - mid; }, th - 0.001, th, 1e-14).x);
        prev = v;
      }
      double on = -1, off = -1;
      bool latched = false;
      if (roots.size() == 3) {
        const double pulse = a("pulse");
        pd::State q{R.steady_conversion(roots.front()), roots.front()};
        R.run(q, 30, [&](double t) { return t < 10 ? ignite + pulse : mid; });
        R.run(q, 200, [&](double) { return mid; });
        on = q[0];
        R.run(q, 30, [&](double t) { return t < 10 ? extinguish - pulse : mid; });
        R.run(q, 200, [&](double) { return mid; });
        off = q[0];
        latched = std::fabs(on - R.steady_conversion(roots.back())) < 1e-6 && std::fabs(off - R.steady_conversion(roots.front())) < 1e-6;
      }
      r.summary = "Bistable for θ_c in [" + num(std::round(extinguish * 1e3) / 1e3) + ", " + num(std::round(ignite * 1e3) / 1e3) + "]; it ignites at " +
                  num(std::round(jump_up * 1e3) / 1e3) + " and falls at " + num(std::round(jump_down * 1e3) / 1e3) + (latched ? "; the latch holds both writes." : "; the latch did not hold both writes.");
      r.values = {value("ignition", "ignition fold θ_c", ignite), value("extinction", "extinction fold θ_c", extinguish),
                  value("hopf", "Hopf point of the ignited branch θ_c", hp.empty() ? -1.0 : hp[0].second), value("jump_up", "ignites at θ_c", jump_up),
                  value("jump_down", "extinguishes at θ_c", jump_down), value("gap", "largest gap between the sweeps", gap, "conversion"),
                  value("on", "conversion written on", on), value("off", "conversion written off", off)};
      r.series.push_back(series("hysteresis", "conversion swept up and down in coolant temperature", "θ_c", "", grid, "x", "", {"up", "down"}, {up, down}));
      r.claims.push_back(claim("cc6.hysteresis", "Between ignition and extinction the reactor is bistable: swept up and down it follows two branches",
                               "the chemistry-computing manuscripts, engine CC6 (C2)", gap > 0.5 && jump_up > ignite - 1e-12,
                               "ignites at " + num(jump_up) + " (fold " + num(ignite) + "), falls at " + num(jump_down) + " (Hopf " + num(lost) + "), largest gap " + num(gap)));
      r.claims.push_back(claim("cc6.latch", "A hot transient of the coolant ignites the reactor and a cold one extinguishes it, each held on its branch",
                               "the chemistry-computing manuscripts, engine CC6 (C2)", latched, "x on " + num(on) + ", off " + num(off) + " at θ_c = " + num(mid)));
      w.duration = 230 * a("t_unit");  // one write: the transient and its settling
      w.erased_bits = 1;
      return r;
    };
    c.add(std::move(e));
  }

  // ---- compartments --------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.compartments";
    e.family = "chemical", e.substrate = "coupled Schlögl compartments", e.title = "A written state that stays local or spreads";
    e.header = "substrates/chemical/include/physical_computing/chemical/compartments.hpp";
    e.model = "Schlögl's bistable reaction in compartments coupled by diffusion D (the manuscripts' engine CC6, part C3): the fold D_c by continuation and Newton, fronts on a chain";
    e.about = "A pulse written in one of two compartments stays there below D_c and recruits its neighbour above it. On a "
              "chain the same front is pinned by weak coupling and moves beyond a threshold, at Huxley's speed when strong.";
    e.sources = {"the chemistry-computing manuscripts, engine CC6 (C3)", "Schlögl 1972, Z. Phys. 253, 147"};
    e.task = "a bit written in one compartment, kept local or spread";
    e.profile = "chemical.compartments";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"threshold", "Schlögl threshold", "", 0.4, 0.3, 0.6, false, false, "between the low 0.05 and high 1 states"},
        {"ratio", "coupling D / D_c", "", 1.1, 0.5, 2.0, false, false, "of the written pair"},
        {"chain_d", "chain coupling D", "", 50, 0.003, 100, false, true, "for the front's speed"},
        {"sites", "chain sites for the pinning sweep", "", 60, 20, 200, true, false, ""},
        time_unit(1, 0.01, 100, "declared: seconds per unit (1 / k₂)"),
    };
    e.run = [](const Args& a) {
      ch::SchloglCell cell;
      cell.threshold = a("threshold");
      const ch::TwoCompartments two{cell};
      auto f = [&](const pd::State& z, double D, pd::State& out) {
        const auto rr = two.rate(z[0], z[1], D);
        out[0] = rr[0], out[1] = rr[1];
      };
      pd::ContinuationOptions co;
      co.step = 0.001, co.max_step = 0.005, co.mu_min = 0, co.mu_max = 1, co.max_points = 20000;
      const auto B = pd::continue_equilibria(f, {cell.high, cell.low}, 0.0, co);
      double found = -1;
      for (const auto& p : B.bifurcations)
        if (p.kind == pd::Bifurcation::Kind::fold && found < 0) found = p.mu;
      double gx = cell.high, gy = cell.low;
      for (const auto& p : B.points)
        if (std::fabs(p.mu - found) < 0.01) gx = p.x[0], gy = p.x[1];
      const double Dc = found > 0 ? two.fold({gx, gy, found})[2] : -1;
      auto write = [&](double D) {
        pd::State z{cell.low, cell.low};
        const auto rhs = [&](double t, const pd::State& q, pd::State& dq) {
          const auto rr = two.rate(q[0], q[1], D);
          dq[0] = rr[0] + (t < 5 ? 0.5 : 0.0), dq[1] = rr[1];
        };
        pd::integrate(rhs, 0.0, 400.0, z, 0.01);
        return z;
      };
      const double Dset = (Dc > 0 ? Dc : 0.03) * a("ratio");
      const auto set = write(Dset), lo = write(0.9 * std::max(Dc, 1e-6)), hi = write(1.1 * std::max(Dc, 1e-6));
      const bool local = lo[0] > cell.threshold && lo[1] < cell.threshold, spread = hi[0] > cell.threshold && hi[1] > cell.threshold;
      std::vector<double> ds, vs, hux;
      std::string pattern;
      bool moving = false, monotone = true;
      for (double D : {0.003, 0.01, 0.03, 0.1, 0.3, 1.0}) {
        const double v = ch::chain_front_speed(cell, D, a.count("sites"), 400);
        const bool m = std::fabs(v) >= 1e-3;
        if (moving && !m) monotone = false;
        moving = moving || m;
        pattern += m ? "1" : "0";
        ds.push_back(D), vs.push_back(v), hux.push_back(std::sqrt(D) * cell.front_speed());
      }
      const double Dchain = a("chain_d"), v = ch::chain_front_speed(cell, Dchain), huxley = std::sqrt(Dchain) * cell.front_speed();
      Result r;
      r.summary = "D_c = " + num(std::round(Dc * 1e5) / 1e5) + ": at " + num(std::round(a("ratio") * 100) / 100) + " D_c the written state " +
                  (set[1] > cell.threshold ? "spreads to the neighbour." : "stays in its compartment.");
      r.values = {value("dc", "fold D_c", Dc), value("x", "written compartment", set[0]), value("y", "neighbour", set[1]),
                  value("speed", "front speed on the chain at D", v, "sites per unit"), value("huxley", "Huxley's speed √D c", huxley, "sites per unit")};
      Series sp = series("pinning", "the front's speed on a chain against the coupling", "D", "", ds, "speed", "sites per unit", {"chain", "Huxley √D c"}, {vs, hux});
      sp.log_x = true;
      r.series.push_back(sp);
      r.claims.push_back(claim("cc6.writing", "A pulse written in one compartment stays local below D_c and recruits its neighbour above it",
                               "the chemistry-computing manuscripts, engine CC6 (C3)", local && spread,
                               "D_c " + num(Dc) + "; at 0.9 D_c (" + num(lo[0]) + ", " + num(lo[1]) + "), at 1.1 D_c (" + num(hi[0]) + ", " + num(hi[1]) + ")"));
      r.claims.push_back(claim("cc6.pinning", "On a chain a front is pinned up to a threshold coupling and moves beyond it",
                               "the chemistry-computing manuscripts, engine CC6 (C3)", monotone && pattern.front() == '0' && pattern.back() == '1', "moving " + pattern + " over D = 0.003 … 1"));
      oh::Workload& w = r.workload;
      w.duration = 400 * a("t_unit");
      w.samples_in = 1, w.bits_in = 1;
      w.samples_out = 2, w.bits_out = 2;  // both compartments read
      w.memory_bits = 1;
      w.digital_operations = 1;  // a digital store of one bit
      w.digital_memory_bits = 1;
      w.source = "chemical.compartments";
      r.limits = {"deterministic, scaled kinetics; the reaction's free energy is not computed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- context-gated enzyme ------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.context-gated";
    e.family = "chemical", e.substrate = "allosteric enzyme gated by context", e.title = "One enzyme read as OR, AND or XOR";
    e.header = "substrates/chemical/include/physical_computing/chemical/context_gated.hpp";
    e.model = "an enzyme activated by n_a and inhibited by n_i bound substrates, its active fraction a binding polynomial; the context sets K_a and K_i (the manuscripts' engine CC6, part C4); N independent copies read by majority";
    e.about = "The same rate law, under three contexts, gives the truth tables of OR, AND and XOR in the summed input. N copies "
              "read together err with a binomial probability below Chernoff's bound; the run finds the copies a target error needs.";
    e.sources = {"the chemistry-computing manuscripts, engine CC6 (C4)"};
    e.task = "a two-input gate";
    e.profile = "chemical.context-gated";
    e.baseline = "digital.int8-45nm";
    e.rule = "success";
    e.params = {
        {"activating", "activating sites n_a", "", 4, 1, 8, true, false, ""},
        {"inhibitory", "inhibitory sites n_i", "", 6, 1, 10, true, false, ""},
        {"copies", "copies N", "", 12, 1, 200, true, false, "read together"},
        {"target", "target error", "", 1e-6, 1e-12, 1e-2, false, true, "for the copies needed"},
        {"t_unit", "binding time", "s", 1, 1e-3, 100, false, true, "declared: the time for binding to settle"},
    };
    e.run = [](const Args& a) {
      ch::GatedEnzyme E;
      E.activating = static_cast<int>(a.count("activating")), E.inhibitory = static_cast<int>(a.count("inhibitory"));
      const auto contexts = ch::GatedEnzyme::contexts();
      const char* expected[] = {"0111", "0001", "0110"};
      const unsigned N = static_cast<unsigned>(a.count("copies"));
      bool tables = true;
      double worst_margin = 1, worst_error = 0;
      std::string rows, copies;
      std::vector<std::vector<double>> fractions(3);
      std::vector<double> needed;
      for (std::size_t k = 0; k < contexts.size(); k++) {
        std::string row;
        double lowest_one = 2, highest_zero = -1;
        for (auto [u1, u2] : {std::pair{0, 0}, {1, 0}, {0, 1}, {1, 1}}) {
          const bool o = E.output(u1, u2, contexts[k]);
          row += o ? "1" : "0";
          const double p = E.active_fraction(u1 + u2, contexts[k]);
          fractions[k].push_back(p);
          o ? lowest_one = std::min(lowest_one, p) : highest_zero = std::max(highest_zero, p);
          worst_error = std::max(worst_error, ch::GatedEnzyme::error(o ? p : 1 - p, N));
        }
        tables = tables && row == expected[k];
        worst_margin = std::min(worst_margin, (lowest_one > 1 ? 1.0 : lowest_one) - (highest_zero < 0 ? 0.0 : highest_zero));
        rows += contexts[k].name + " " + row + " ";
        unsigned m = 0;
        try {
          m = E.minimum_copies(contexts[k], a("target"));
        } catch (const std::exception&) {
          m = 0;
        }
        needed.push_back(static_cast<double>(m));
        copies += contexts[k].name + " " + std::to_string(m) + " ";
      }
      // the error of the weakest input against the copies, in each context
      std::vector<double> ns;
      std::vector<std::vector<double>> errs(3);
      for (unsigned n = 1; n <= 61; n += 4) {
        ns.push_back(n);
        for (std::size_t k = 0; k < contexts.size(); k++) {
          double worst = 0;
          for (int S = 0; S <= 2; S++) {
            const double p = E.active_fraction(S, contexts[k]);
            worst = std::max(worst, ch::GatedEnzyme::error(p > 0.5 ? p : 1 - p, n));
          }
          errs[k].push_back(std::max(worst, 1e-300));
        }
      }
      bool bounded = true;
      for (const auto& cx : contexts)
        for (int S = 0; S <= 2; S++) {
          const double p = E.active_fraction(S, cx), q = p > 0.5 ? p : 1 - p;
          for (unsigned n = 1; n <= 200; n++) bounded = bounded && ch::GatedEnzyme::error(q, n) <= ch::GatedEnzyme::chernoff(q, n) * (1 + 1e-12);
        }
      Result r;
      r.summary = std::string(tables ? "The three contexts give OR, AND and XOR" : "The contexts do not give OR, AND and XOR") + " (" + rows + "); smallest margin " +
                  num(std::round(worst_margin * 1e3) / 1e3) + ".";
      r.values = {value("margin", "smallest margin between a one and a zero", worst_margin), value("error", "largest error of N copies", worst_error),
                  value("or", "copies for the target error, OR", needed[0]), value("and", "copies for the target error, AND", needed[1]),
                  value("xor", "copies for the target error, XOR", needed[2])};
      r.series.push_back(bars("fractions", "the active fraction for inputs 00 · 10 · 01 · 11", "00 · 10 · 01 · 11", "active fraction", "", {"OR", "AND", "XOR"}, fractions));
      Series se = series("copies", "the error of the weakest input against the copies read", "N", "", ns, "error", "", {"OR", "AND", "XOR"}, errs);
      se.log_y = true;
      r.series.push_back(se);
      r.claims.push_back(claim("cc6.contexts", "One enzyme's rate law, under three contexts, computes OR, AND and XOR", "the chemistry-computing manuscripts, engine CC6 (C4)",
                               tables && worst_margin > 0.55, rows + "; smallest margin " + num(worst_margin)));
      r.claims.push_back(claim("cc6.copies", "N copies read together err below Chernoff's bound", "the chemistry-computing manuscripts, engine CC6 (C4)", bounded,
                               "N = 1 … 200, every context and input; copies for " + num(a("target")) + ": " + copies));
      oh::Workload& w = r.workload;
      w.duration = a("t_unit");
      w.samples_in = 2, w.bits_in = 2;
      w.samples_out = 1, w.bits_out = 1;
      w.success = 1 - worst_error;
      w.memory_bits = 1;
      w.digital_operations = 1;  // one logic gate
      w.digital_memory_bits = 3;
      w.source = "chemical.context-gated";
      r.limits = {"equilibrium binding; the kinetics of binding are declared as a time, not run", "the copies are independent; the reading of the majority is not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- early warning -------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.early-warning";
    e.family = "chemical", e.substrate = "chemical detector of slowing down", e.title = "A chemical sensor warns of a fold";
    e.header = "substrates/chemical/include/physical_computing/chemical/early_warning.hpp";
    e.model = "a record ramping through a fold, dx = (μ(t) − x²) dt + σ dW, read by a two-stage chemical filter whose output is the detrended variance (the manuscripts' engine CC9)";
    e.about = "As μ falls the record's relaxation slows and its variance grows. The detector's output doubles before the "
              "collapse, and an alarm set at three deviations above its baseline rings first; the detrending caps its rise.";
    e.sources = {"the chemistry-computing manuscripts, engine CC9", "Scheffer et al. 2009, Nature 461, 53"};
    e.task = "an early warning of a critical transition";
    e.profile = "chemical.early-warning";
    e.params = {
        {"sigma", "noise σ", "", 0.045, 0.01, 0.1, false, false, ""},
        {"ramp", "fall of μ over the record", "", 1.12, 0.6, 1.5, false, false, "μ runs from 1 to 1 − ramp"},
        {"samples", "samples", "", 4000, 2000, 8000, true, false, "at a step of 0.02"},
        {"tau_m", "detrending time τ_m", "units", 0.85, 0.2, 3.0, false, false, ""},
        {"tau_v", "averaging time τ_v", "units", 4.5, 1.0, 10.0, false, false, ""},
        time_unit(1, 0.01, 100, "declared: seconds per unit of the record's time"),
        {"seed", "seed", "", 0, 0, 1e9, true, false, "0: the check's own realisation (the stream 20261209 after the draws of its two stationary records)"},
    };
    e.run = [](const Args& a) {
      ch::FoldRecord F;
      F.sigma = a("sigma");
      const std::size_t n = a.count("samples");
      const double ramp = a("ramp");
      const auto mu = [&](double t) { return 1.0 - ramp * t / (static_cast<double>(n - 1) * F.step); };
      const std::size_t seed = a.count("seed");
      calx::random::Stream rng(seed == 0 ? 20261209 : seed, 9, 0, 0);
      if (seed == 0) {
        // the check first runs two stationary records of 20 000 units at a step of 0.005 on this stream: one normal per step
        const double fine = 0.005;
        const std::size_t m = static_cast<std::size_t>(20000 / fine);
        for (std::size_t i = 0; i < 2 * (m - 1); i++) (void)rng.normal();
      }
      const auto x = F.run(1.0, n, mu, rng);
      ch::SlowingDetector D;
      D.tau_m = a("tau_m"), D.tau_v = a("tau_v");
      const auto out = D.run(x);
      double base = 0, base2 = 0, warn = 0;
      int nb = 0, nw = 0;
      std::size_t collapse = n;
      const double end = static_cast<double>(n) * F.step;  // the check's window, 60 to 70 of 80
      for (std::size_t i = 0; i < n; i++) {
        const double t = static_cast<double>(i) * F.step;
        if (t >= 10 && t <= 24) base += out.variance[i], base2 += out.variance[i] * out.variance[i], nb++;
        if (t >= 0.75 * end && t <= 0.875 * end) warn += out.variance[i], nw++;
        if (collapse == n && x[i] < -0.3) collapse = i;
      }
      base /= std::max(nb, 1), warn /= std::max(nw, 1);
      const double sd = std::sqrt(std::max(0.0, base2 / std::max(nb, 1) - base * base)), threshold = base + 3 * sd;
      std::size_t alarm = n;
      for (std::size_t i = 0; i < n; i++)
        if (static_cast<double>(i) * F.step > 25 && out.variance[i] > threshold) {
          alarm = i;
          break;
        }
      const double cap = D.cap(F.relaxation(mu(17.0)));
      std::vector<double> t, xs, vs, th;
      for (std::size_t i = 0; i < n; i++) t.push_back(static_cast<double>(i) * F.step), xs.push_back(x[i]), vs.push_back(out.variance[i]), th.push_back(threshold);
      const double t_alarm = alarm < n ? static_cast<double>(alarm) * F.step : -1, t_collapse = collapse < n ? static_cast<double>(collapse) * F.step : -1;
      Result r;
      r.summary = alarm < collapse ? "The alarm rings at t = " + num(std::round(t_alarm * 10) / 10) + (collapse < n ? ", before the collapse at t = " + num(std::round(t_collapse * 10) / 10) + "." : "; the record did not collapse.")
                                   : "The alarm did not ring before the collapse.";
      r.values = {value("alarm", "alarm", t_alarm, "units", "−1: never"), value("collapse", "collapse (x < −0.3)", t_collapse, "units", "−1: never"),
                  value("rise", "detector's output, late over baseline", warn / base), value("cap", "the detrending's cap", cap),
                  value("threshold", "alarm threshold", threshold)};
      r.series.push_back(series("record", "the record", "t", "units", t, "x", "", {"x"}, {xs}));
      r.series.push_back(series("detector", "the detector's output and its alarm threshold", "t", "units", t, "v", "", {"output", "threshold"}, {vs, th}));
      r.claims.push_back(claim("cc9.alarm", "The chemical detector raises its alarm before the collapse", "the chemistry-computing manuscripts, engine CC9",
                               alarm < collapse && collapse < n, "alarm at t " + num(t_alarm) + ", collapse at t " + num(t_collapse)));
      r.claims.push_back(claim("cc9.cap", "Its output at least doubles before the transition, below the detrending's cap", "the chemistry-computing manuscripts, engine CC9",
                               warn > 2 * base && warn / base < cap, "rise " + num(warn / base) + " against cap " + num(cap)));
      oh::Workload& w = r.workload;
      w.duration = end * a("t_unit");
      w.samples_in = 0;                                   // the sensor sits in the medium it watches
      w.samples_out = static_cast<double>(n), w.bits_out = 8.0 * static_cast<double>(n);  // its output read at every step
      w.memory_bits = 8.0 * static_cast<double>(n);
      // a digital detector on the same record: two exponential filters and a lagged product, about ten flops a sample
      w.digital_operations = 10.0 * static_cast<double>(n);
      w.digital_memory_bits = 32.0 * static_cast<double>(n);
      w.source = "chemical.early-warning, seed " + std::to_string(a.count("seed"));
      r.limits = {"a normal form of the fold, not a particular system; the filter's chemistry is its linear law", "the record's inputs into the medium are not costed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the energy audit ----------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.energy-audit";
    e.family = "chemical", e.substrate = "six chemical workloads", e.title = "Six chemical workloads on the wall-plug account";
    e.header = "substrates/chemical/include/physical_computing/chemical/energy_audit.hpp";
    e.model = "the manuscripts' six workloads (engine CC8), each a chemical core, a declared periphery and a digital baseline, put on computer::wallplug's accounts";
    e.about = "Every figure is declared by the manuscript. The chemical core is below 0.5% of its wall-plug total in every "
              "workload, so the verdict turns on the periphery: superior on W4–W6 within their latencies, inferior on W1–W3.";
    e.sources = {"the chemistry-computing manuscripts, engine CC8"};
    e.task = "the audit of one workload";
    e.profile = "chemical.energy-audit";
    e.params = {
        {"workload", "workload", "", 3, 1, 6, true, false, "W1 … W6"},
        {"ceiling", "latency ceiling, times the stated", "", 1, 0.01, 100, false, true, ""},
        {"carbon", "carbon intensity", "g/kWh", 440, 0, 1000, false, false, "the engine's 440"},
        {"core_only", "chemical core alone (0/1)", "", 0, 0, 1, true, false, "the account without the periphery"},
    };
    e.run = [](const Args& a) {
      auto W = ch::cc8_workloads();
      for (auto& x : W) x.latency_ceiling *= a("ceiling");
      const std::size_t i = a.count("workload") - 1;
      const auto& x = W[i];
      std::vector<double> adv, share;
      bool zones = true, cores = true;
      for (std::size_t k = 0; k < W.size(); k++) {
        adv.push_back(W[k].log10_advantage()), share.push_back(W[k].chemical().core_share());
        cores = cores && W[k].chemical().core_share() < 0.005;
      }
      const auto base = ch::cc8_workloads();
      for (std::size_t k = 0; k < base.size(); k++) zones = zones && (base[k].verdict().superior() == (k >= 3));
      const auto v = x.verdict();
      pcc::WallPlugAccount core_only;
      core_only.add({"intrinsic", pcc::Boundary::core, x.chemical_core, pcc::Basis::declared, "engine CC8"});
      const double flipped = pcc::advantage(core_only, x.digital(), 0, 1).ratio;
      const bool core = a.count("core_only") == 1;
      Result r;
      r.summary = x.id + " (" + x.name + "): " + (v.superior() ? "the chemistry is superior" : "the chemistry is not superior") + ", the digital machine spending " +
                  num(std::round(v.ratio * 1e4) / 1e4) + " times its wall-plug energy" + (v.latency_met ? "." : "; its latency is beyond the ceiling.");
      r.values = {value("digital", "digital energy", x.digital_joules, "J"), value("chemical", "chemical wall-plug energy", x.chemical_wallplug, "J"),
                  value("core", "chemical core", x.chemical_core, "J"), value("ratio", "digital / chemical", v.ratio),
                  value("core_ratio", "digital / chemical core alone", flipped), value("share", "core's share of the chemical total", x.chemical().core_share()),
                  value("co2_digital", "digital carbon", ch::Workload::grams_co2(x.digital_joules, a("carbon")), "g"),
                  value("co2_chemical", "chemical carbon", ch::Workload::grams_co2(x.chemical_wallplug, a("carbon")), "g")};
      r.series.push_back(bars("advantage", "log₁₀ of digital over chemical wall-plug energy, by workload", "W1 · W2 · W3 · W4 · W5 · W6", "log₁₀ advantage", "", {"advantage"}, {adv}));
      Series sh = bars("share", "the chemical core's share of its wall-plug total", "W1 · W2 · W3 · W4 · W5 · W6", "share", "", {"core share"}, {share});
      sh.log_y = true;
      r.series.push_back(sh);
      r.claims.push_back(claim("cc8.zones", "The chemistry is superior on W4, W5 and W6 within their stated latencies, and not on W1, W2 and W3",
                               "the chemistry-computing manuscripts, engine CC8", zones, "at the stated ceilings"));
      r.claims.push_back(claim("cc8.core", "The chemical core is a negligible share of every workload's wall-plug energy (below 0.5%)",
                               "the chemistry-computing manuscripts, engine CC8", cores, "largest share " + num(*std::max_element(share.begin(), share.end()))));
      oh::Workload& w = r.workload;
      w.duration = x.chemical_latency;
      w.core_energy = x.chemical_core;
      // the declared periphery, whatever its boundary, booked as power delivered over the latency; none with the core alone
      w.delivered_power = core ? 0.0 : (x.chemical_wallplug - x.chemical_core) / x.chemical_latency;
      w.source = "chemical.energy-audit, " + x.id;
      // digital_operations: the audit declares the baseline's joules, not its operations; left unknown
      r.limits = {"every figure declared by the manuscript (engine CC8); cooling, memory and control are missing from its accounts",
                  "the digital baseline is given in joules, so the dispatcher's baseline made from operations cannot be formed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the context switch (geometric pump) ---------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.context-switch";
    e.family = "chemical", e.substrate = "three-state switch driven round a loop", e.title = "A switch pumped by a slow loop of its parameters";
    e.header = "substrates/chemical/include/physical_computing/chemical/field_control.hpp";
    e.model = "a three-state Markov switch whose rates follow a circle of radius R in their parameters; the charge per period by the exact periodic master equation and its geometric part by Sinitsyn and Nemenman's curvature (the manuscripts' engine CC11)";
    e.about = "Driven slowly round a loop, the switch moves a charge per period that tends to a geometric (Berry) charge, odd in "
              "the loop's orientation, with an even 1/T part. Its count fluctuates with a variance that grows with the period.";
    e.sources = {"the chemistry-computing manuscripts, engine CC11", "Sinitsyn and Nemenman 2007, EPL 77, 58001"};
    e.task = "a charge pumped per period";
    e.profile = "chemical.context-switch";
    e.params = {
        {"radius", "loop radius R", "", 1.2, 0.2, 2.5, false, false, ""},
        {"period", "period T", "units", 2000, 100, 4000, false, true, ""},
        {"alpha", "α", "", 0.8, 0.2, 1.5, false, false, "the rates' sensitivity"},
        {"base", "base", "", 1.2, 0.5, 2.0, false, false, "the rates' base level"},
        {"steps", "steps per period", "", 4000, 1000, 8000, true, false, "of the periodic master equation"},
        time_unit(1e-3, 1e-6, 1, "declared: seconds per unit of the switch's time"),
        {"temperature", "temperature", "K", 300, 273, 373, false, false, ""},
    };
    e.run = [](const Args& a) {
      ch::ContextSwitch S;
      S.alpha = a("alpha"), S.base = a("base");
      const double R = a("radius"), T = a("period");
      const std::size_t steps = a.count("steps");
      const double g = S.geometric_charge(R), gm = S.geometric_charge(R, -1);
      const double qp = S.charge(R, T, 1, steps, 3), qm = S.charge(R, T, -1, steps, 3);
      const double qp2 = S.charge(R, 2 * T, 1, 2 * steps, 3), qm2 = S.charge(R, 2 * T, -1, 2 * steps, 3);
      const double c1 = 0.5 * (qp + qm) * T, c2 = 0.5 * (qp2 + qm2) * 2 * T;
      const auto cnt = S.counting(R, T, steps);
      std::vector<double> ts, plus, minus, geo;
      for (double f : {0.125, 0.25, 0.5, 1.0}) {
        const double Tk = f * T;
        const std::size_t sk = std::max<std::size_t>(500, static_cast<std::size_t>(f * static_cast<double>(steps)));
        ts.push_back(Tk), plus.push_back(S.charge(R, Tk, 1, sk, 3)), minus.push_back(-S.charge(R, Tk, -1, sk, 3)), geo.push_back(g);
      }
      const double kT = physis::units::si::boltzmann * a("temperature");
      Result r;
      r.summary = "The charge per period is " + num(std::round(qp * 1e6) / 1e6) + " one way and " + num(std::round(qm * 1e6) / 1e6) + " the other, about the geometric " +
                  num(std::round(g * 1e6) / 1e6) + ".";
      r.values = {value("geometric", "geometric charge", g), value("plus", "charge per period, forward", qp), value("minus", "charge per period, reversed", qm),
                  value("even", "even part × T", c1), value("variance", "variance of the count per period", cnt.variance),
                  value("entropy", "entropy produced per period", cnt.entropy, "k_B")};
      Series s = series("charge", "charge per period against the period, both orientations (reversed negated)", "T", "units", ts, "charge", "", {"forward", "reversed, negated", "geometric"},
                        {plus, minus, geo});
      s.log_x = true;
      r.series.push_back(s);
      r.claims.push_back(claim("cc11.geometric", "Driven slowly round a loop, the switch pumps a geometric charge, odd in the loop's orientation",
                               "Sinitsyn and Nemenman 2007; the chemistry-computing manuscripts, engine CC11",
                               std::fabs(g + gm) < 1e-9 && std::fabs(0.5 * (qp - qm) - g) < 0.05 * std::fabs(g) + 1e-9,
                               "geometric " + num(g) + " (reversed " + num(gm) + "); odd part of the charges " + num(0.5 * (qp - qm))));
      r.claims.push_back(claim("cc11.even", "The asymmetry between orientations is an even part falling as 1/T", "the chemistry-computing manuscripts, engine CC11",
                               std::fabs(c1 / c2 - 1) < 1e-2, "C = " + num(c1) + " at T, " + num(c2) + " at 2T"));
      oh::Workload& w = r.workload;
      w.duration = T * a("t_unit");
      w.core_energy = cnt.entropy * kT;  // the entropy the driven switch produces per period, at k_B T
      w.samples_in = 1, w.bits_in = 8;   // the loop's setting
      w.samples_out = 1, w.bits_out = 8; // the count read
      w.memory_bits = 8;
      // the stationary TUR does not bind a periodically driven switch (Koyuk and Seifert), so no precision is given
      // a digital machine computing the same charges: the switch's three-state master equation propagated over three
      // periods each way at the run's steps, about 100 flops a step (the rates and a Runge–Kutta step of a 3 × 3 generator)
      w.digital_operations = 100.0 * 3 * 2 * static_cast<double>(steps);
      w.digital_memory_bits = 9 * 64.0;
      w.source = "chemical.context-switch";
      r.limits = {"three states; the field that moves the rates is not costed", "a pump moves charge and computes no function: no digital baseline matches it"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the clocked pump ----------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.clocked-pump";
    e.family = "chemical", e.substrate = "three-state pump clocked by a field", e.title = "A clocked pump against the uncertainty relations";
    e.header = "substrates/chemical/include/physical_computing/chemical/field_control.hpp";
    e.model = "a three-state pump whose energies and barriers are clocked by a periodic field, its counting statistics from the exact periodic master equation (the manuscripts' engine CC15)";
    e.about = "Periodic driving lets the pump's current fluctuate less than the stationary uncertainty relation allows "
              "(σD/J² < 1), while Koyuk and Seifert's relation for periodic driving still holds (its ratio at least 1).";
    e.sources = {"the chemistry-computing manuscripts, engine CC15", "Barato and Seifert 2015, Phys. Rev. Lett. 114, 158101", "Koyuk and Seifert 2019, Phys. Rev. Lett. 122, 230601"};
    e.task = "a current pumped by a clock";
    e.profile = "chemical.clocked-pump";
    e.params = {
        {"omega", "clock frequency ω", "rad/unit", 1, 0.2, 4, false, true, ""},
        {"depth", "depth of the energies", "k_B T", 4, 1, 8, false, false, ""},
        {"barrier", "barrier", "k_B T", 5, 1, 10, false, false, ""},
        {"attempt", "attempt rate", "1/unit", 8, 1, 20, false, false, ""},
        time_unit(1e-3, 1e-6, 1, "declared: seconds per unit of the pump's time"),
        {"temperature", "temperature", "K", 300, 273, 373, false, false, ""},
    };
    e.run = [](const Args& a) {
      ch::ClockedPump P;
      P.omega = a("omega"), P.depth = a("depth"), P.barrier = a("barrier"), P.attempt = a("attempt");
      const auto u = P.uncertainty(720);
      std::vector<double> ws, st, pe, ones;
      double worst_stationary = 0, least_periodic = 1e300;
      for (double f : {0.25, 0.5, 1.0, 2.0, 3.0, 4.0}) {
        ch::ClockedPump Q = P;
        Q.omega = f;
        const auto v = Q.uncertainty(720);
        ws.push_back(f), st.push_back(v.stationary), pe.push_back(v.periodic), ones.push_back(1.0);
        worst_stationary = std::max(worst_stationary, v.stationary), least_periodic = std::min(least_periodic, v.periodic);
      }
      const double kT = physis::units::si::boltzmann * a("temperature");
      Result r;
      r.summary = "At ω = " + num(P.omega) + ": σD/J² = " + num(std::round(u.stationary * 1e3) / 1e3) + (u.stationary < 1 ? ", below the stationary bound" : ", not below the stationary bound") +
                  "; Koyuk and Seifert's ratio " + num(std::round(u.periodic * 1e3) / 1e3) + ".";
      r.values = {value("current", "current J", u.current, "1/unit"), value("diffusion", "diffusion D", u.diffusion, "1/unit"),
                  value("entropy", "entropy production σ", u.entropy_rate, "k_B/unit"), value("stationary", "σD/J²", u.stationary),
                  value("periodic", "σD/(J − ω∂_ωJ)²", u.periodic), value("period", "period", P.period(), "units")};
      Series s = series("ratios", "the uncertainty ratios against the clock's frequency", "ω", "rad/unit", ws, "ratio", "", {"σD/J² (stationary)", "σD/(J − ω∂_ωJ)² (periodic)", "1"},
                        {st, pe, ones});
      s.log_y = true;
      r.series.push_back(s);
      std::string above;
      for (std::size_t k = 0; k < ws.size(); k++)
        if (st[k] >= 1) above += (above.empty() ? "" : ", ") + num(ws[k]);
      r.claims.push_back(claim("cc15.stationary", "Periodic driving lets the current beat the stationary uncertainty relation (σD/J² < 1)",
                               "the chemistry-computing manuscripts, engine CC15", u.stationary < 1,
                               "σD/J² = " + num(u.stationary) + " at ω = " + num(P.omega) + "; over ω = 0.25 … 4 the largest is " + num(worst_stationary) +
                                   (above.empty() ? ", below 1 throughout" : ", at or above 1 at ω = " + above)));
      r.claims.push_back(claim("ks.periodic", "Koyuk and Seifert's relation for periodic driving holds (ratio at least 1)", "Koyuk and Seifert 2019", least_periodic >= 1,
                               "least ratio " + num(least_periodic)));
      oh::Workload& w = r.workload;
      w.duration = P.period() * a("t_unit");
      w.core_energy = u.entropy_rate * P.period() * kT;  // the entropy produced over a period, at k_B T
      w.samples_in = 1, w.bits_in = 8, w.samples_out = 1, w.bits_out = 8;
      w.memory_bits = 8;
      // the stationary TUR is the floor the account knows, and a clocked pump beats it legitimately: no precision is given
      // a digital machine computing the same statistics: the tilted monodromy at 720 steps a period, three times (the
      // response needs two more), about 300 flops a step (a 3 × 3 propagator and its first two derivatives in the counting field)
      w.digital_operations = 300.0 * 720 * 3;
      w.digital_memory_bits = 27 * 64.0;
      w.source = "chemical.clocked-pump";
      r.limits = {"three states; the field's own source is not costed", "a pump moves charge and computes no function: no digital baseline matches it"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the hierarchical module ---------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.hierarchical";
    e.family = "chemical", e.substrate = "six-state hierarchical module", e.title = "A module read through three macro states, and its leakage";
    e.header = "substrates/chemical/include/physical_computing/chemical/hierarchical.hpp";
    e.model = "a six-state Markov generator whose δ breaks its strong lumpability onto a three-state macro generator; the closure error and the Duhamel–Dobrushin bound on it (the manuscripts' engines CC6, CC12 and CC14)";
    e.about = "At δ = 0 the module lumps exactly and its macro description is closed. As δ grows the macro state leaks: the "
              "closure error grows with δ and stays under the uniform Duhamel–Dobrushin bound from every start.";
    e.sources = {"the chemistry-computing manuscripts, engines CC6 (C6), CC12 and CC14", "Kemeny and Snell 1960, Finite Markov Chains"};
    e.task = "a macro state read from a six-state module";
    e.profile = "chemical.hierarchical";
    e.params = {
        {"delta", "δ", "", 0.1, 0.0, 0.5, false, false, "above 0.2 the rebalanced family is used"},
        {"rebalanced", "rebalanced family (0/1)", "", 0, 0, 1, true, false, "the family that stays a generator to δ = 0.5"},
        {"start", "start", "", 0, 0, 6, true, false, "0 the skewed (0.9, 0.1, 0, …); k the k-th state"},
        {"horizon", "horizon", "units", 2, 0.5, 20, false, false, ""},
        time_unit(1, 1e-6, 100, "declared: seconds per unit of the module's time"),
    };
    e.run = [](const Args& a) {
      const double delta = a("delta");
      const bool rb = a.count("rebalanced") == 1 || delta > 0.2;
      const auto blocks = ch::HierarchicalModule::blocks();
      const auto M = ch::HierarchicalModule::macro();
      const auto k = ch::HierarchicalModule{delta, rb}.micro();
      std::vector<double> p0(6, 0.0);
      if (a.count("start") == 0) p0[0] = 0.9, p0[1] = 0.1;
      else p0[a.count("start") - 1] = 1;
      const double H = a("horizon");
      std::vector<double> ts, l1s, bounds;
      double max_l1 = 0, max_li = 0, worst = 0;
      for (int i = 1; i <= 40; i++) {
        const double t = H * i / 40.0;
        double l1 = 0, li = 0;
        for (double x : ch::closure_error(k, blocks, M, p0, t)) l1 += std::fabs(x), li = std::max(li, std::fabs(x));
        const double b = ch::leakage_bound(k, blocks, M, t);
        ts.push_back(t), l1s.push_back(0.5 * l1), bounds.push_back(b);
        max_l1 = std::max(max_l1, l1), max_li = std::max(max_li, li);
        if (b > 0) worst = std::max(worst, 0.5 * l1 / b);
      }
      const auto L = sm::strongly_lumpable(k, blocks);
      double closure0 = 0;
      const auto k0 = ch::HierarchicalModule{0.0, rb}.micro();
      for (double t : {0.1, 0.5, 2.0, 10.0})
        for (double x : ch::closure_error(k0, blocks, M, p0, t)) closure0 = std::max(closure0, std::fabs(x));
      const auto pi = sm::stationary(M);
      Result r;
      r.summary = "At δ = " + num(delta) + (rb ? " (rebalanced)" : "") + " the macro state leaks by at most " + num(std::round(0.5 * max_l1 * 1e6) / 1e6) +
                  " in total variation, " + num(std::round(worst * 1e3) / 1e3) + " of the bound.";
      r.values = {value("linf", "largest ‖e‖∞", max_li), value("l1", "largest ‖e‖₁", max_l1), value("ratio", "largest error / bound", worst),
                  value("defect", "defect row norm", ch::defect_row_norm(k, blocks, M)), value("dobrushin", "Dobrushin rate of the macro generator", ch::dobrushin_rate(M)),
                  value("lumpable", "lumpability discrepancy", L.discrepancy), value("pi0", "macro law, first state", pi[0])};
      r.series.push_back(series("leakage", "the closure error in total variation and its bound", "t", "units", ts, "TV", "", {"½‖e‖₁", "bound"}, {l1s, bounds}));
      r.claims.push_back(claim("cc12.bound", "The macro state's leakage stays within the Duhamel–Dobrushin bound", "the chemistry-computing manuscripts, engines CC12 and CC14",
                               worst <= 1.0, "largest ratio " + num(worst) + " over t ≤ " + num(H)));
      r.claims.push_back(claim("cc6.lumps", "At δ = 0 the module lumps exactly onto its macro generator: the closure error vanishes", "the chemistry-computing manuscripts, engine CC6 (C6)",
                               closure0 < 1e-12, "largest closure error at δ = 0: " + num(closure0)));
      oh::Workload& w = r.workload;
      w.duration = H * a("t_unit");
      w.samples_in = 1, w.bits_in = 3;    // the start
      w.samples_out = 1, w.bits_out = 2;  // the macro state, one of three
      // no run_error: the leakage is a deterministic error of the lumping, not a run's noise
      w.memory_bits = 2;
      // a digital machine evolving the six-state chain: a 6 × 6 matrix–vector product (72 flops) per step of 0.01
      w.digital_operations = 72.0 * H / 0.01;
      w.digital_memory_bits = 36 * 64.0;
      w.source = "chemical.hierarchical";
      r.limits = {"an abstract module: its states are not yet chemical species, and no free energy is computed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the vibrational bond and Ising decimation ---------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.vibrational-bond";
    e.family = "chemical", e.substrate = "bond with a vibrational ladder", e.title = "A fast vibration eliminated into a bond's free energy";
    e.header = "substrates/chemical/include/physical_computing/chemical/hierarchical.hpp";
    e.model = "a two-state bond, each state with a vibrational ladder, the fast sector eliminated into an effective free energy (the manuscripts' engine CC12), and Ising decimation on a ring";
    e.about = "The aggregated bond chain carries the effective free energy exactly in its detailed balance at every ε; its "
              "relaxation rate is right only to first order in ε. Decimation of an Ising ring flows its coupling to zero.";
    e.sources = {"the chemistry-computing manuscripts, engine CC12", "Kadanoff 1966, Physics 2, 263"};
    e.task = "a slow description of a bond";
    e.profile = "chemical.vibrational-bond";
    e.params = {
        {"beta", "β", "1/k_B T", 1, 0.2, 5, false, false, ""},
        {"vib", "vibrational quantum", "k_B T", 0.65, 0.1, 2, false, false, ""},
        {"bond", "bond energy", "k_B T", 1.2, 0.0, 3, false, false, ""},
        {"coupling", "softening when bound", "k_B T", 0.45, 0.0, 0.6, false, false, "below the quantum"},
        {"epsilon", "ε, the slow over the fast", "", 0.01, 1e-3, 0.1, false, true, ""},
        {"ising", "Ising coupling K", "", 1.2, 0.1, 2.0, false, false, ""},
        time_unit(1e-12, 1e-15, 1e-6, "declared: seconds per unit of the bond's time"),
    };
    e.run = [](const Args& a) {
      ch::BondWithVibrations B;
      B.beta = a("beta"), B.vib = a("vib"), B.bond = a("bond"), B.coupling = std::min(a("coupling"), 0.95 * a("vib")), B.epsilon = a("epsilon");
      const auto chain = B.bond_chain();
      const double balance = std::fabs(chain(0, 1) / chain(1, 0) / std::exp(-B.beta * B.effective_free_energy()) - 1);
      const double rel = std::fabs((chain(0, 1) + chain(1, 0)) / B.slow_rate() - 1);
      std::vector<double> es, errs;
      for (double eps : {0.1, 0.03, 0.01, 0.003, 0.001}) {
        ch::BondWithVibrations Bk = B;
        Bk.epsilon = eps;
        const auto ck = Bk.bond_chain();
        es.push_back(eps), errs.push_back(std::max(1e-300, std::fabs((ck(0, 1) + ck(1, 0)) / Bk.slow_rate() - 1)));
      }
      const double order = std::log(errs[0] / errs[2]) / std::log(es[0] / es[2]);  // the error's slope over two decades
      std::vector<double> step, ks;
      double K = a("ising");
      for (int i = 0; i <= 8; i++) {
        step.push_back(i), ks.push_back(K);
        K = ch::IsingDecimation::next(K);
      }
      double ising = 0;
      for (std::size_t N : {4u, 8u, 16u}) {
        using I = ch::IsingDecimation;
        const double K0 = a("ising");
        ising = std::max(ising, std::fabs(I::ring_partition(2 * N, K0) / (std::pow(I::factor(K0), static_cast<double>(N)) * I::ring_partition(N, I::next(K0))) - 1));
      }
      Result r;
      r.summary = "The bond's effective free energy is " + num(std::round(B.effective_free_energy() * 1e4) / 1e4) + " k_B T, carried exactly; its rate is off by " +
                  num(std::round(rel * 1e6) / 1e6) + " at ε = " + num(B.epsilon) + ".";
      r.values = {value("free_energy", "effective free energy", B.effective_free_energy(), "k_B T"), value("balance", "detailed-balance error", balance),
                  value("rate_error", "relaxation rate's relative error", rel), value("order", "order of the rate's error in ε", order),
                  value("slow", "slow eigenvalue", B.slow_rate(), "1/unit"), value("ising", "Ising coupling after eight decimations", ks.back())};
      Series se = series("order", "the relaxation rate's relative error against ε", "ε", "", es, "error", "", {"error"}, {errs});
      se.log_x = true, se.log_y = true;
      r.series.push_back(se);
      r.series.push_back(series("flow", "Ising decimation: the coupling step by step", "step", "", step, "K", "", {"K"}, {ks}));
      r.claims.push_back(claim("cc12.exact", "The aggregated bond chain has the effective free energy exactly", "the chemistry-computing manuscripts, engine CC12",
                               balance < 1e-12, "detailed-balance error " + num(balance)));
      r.claims.push_back(claim("cc12.first-order", "Its relaxation rate is right only to first order in ε", "the chemistry-computing manuscripts, engine CC12",
                               order > 0.8 && order < 1.2, "slope of the error over ε = 0.1 … 0.01: " + num(order)));
      r.claims.push_back(claim("ising.exact", "Decimation of an Ising ring is exact: Z_2N(K) = A^N Z_N(K′)", "Kadanoff 1966", ising < 1e-12, "largest relative error " + num(ising)));
      oh::Workload& w = r.workload;
      w.duration = a("t_unit") / B.slow_rate();  // one relaxation of the bond
      w.samples_out = 1, w.bits_out = 1;         // bound or not
      w.memory_bits = 1;
      // a digital machine computing the same: the two partition sums over the ladder (about 20 terms, 5 flops each)
      w.digital_operations = 100;
      w.digital_memory_bits = 64;
      w.source = "chemical.vibrational-bond";
      r.limits = {"harmonic ladders; the bond's energies are in k_B T, not a molecule's", "a slow description, not a computation with inputs"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the energy of a chemical language -----------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.language-energy";
    e.family = "chemical", e.substrate = "polymer grammar of driven firings", e.title = "The intrinsic energy of a chemical language";
    e.header = "substrates/chemical/include/physical_computing/chemical/language_energy.hpp";
    e.model = "a word of a polymer grammar written by N firings, each a driven cycle of affinity Δμ: Landauer's cost of the bits erased, the firings' affinity, a mismatch and the precision's cost by the thermodynamic uncertainty relation (the manuscripts' engine CC7)";
    e.about = "The word's intrinsic energy is B ln 2 + D + max(NΔμ, 2/ε²) k_B T. At coarse precision the affinity pays for it; "
              "at fine precision the uncertainty relation dominates. On the wall plug the reading dwarfs it.";
    e.sources = {"the chemistry-computing manuscripts, engine CC7", "Barato and Seifert 2015, Phys. Rev. Lett. 114, 158101", "Landauer 1961, IBM J. Res. Dev. 5, 183"};
    e.task = "a word of a chemical language written to a precision";
    e.profile = "chemical.language-energy";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"firings", "firings N", "", 5, 1, 50, false, false, ""},
        {"delta_mu", "affinity Δμ", "k_B T", 12, 0.5, 30, false, false, "per firing"},
        {"p", "grammar's p", "", 0.8, 0.1, 0.95, false, false, "the bits erased are its derivation entropy"},
        {"mismatch", "mismatch", "nats", 0.5, 0.0, 2.0, false, false, ""},
        {"precision", "precision ε", "", 0.05, 0.001, 0.5, false, true, "relative, of the firings' timing"},
        {"temperature", "temperature", "K", 300, 273, 373, false, false, ""},
        time_unit(1, 1e-3, 100, "declared: seconds per firing"),
    };
    e.run = [](const Args& a) {
      const ch::PolymerGrammar G{a("p")};
      const double H = G.derivation_entropy_bits();
      ch::LanguageEnergy L{a("temperature"), a("firings"), H, a("delta_mu"), a("mismatch"), a("precision")};
      std::vector<double> eps, intrinsic;
      for (int i = 0; i <= 24; i++) {
        const double x = std::pow(10.0, -3.0 + 2.5 * i / 24.0);
        ch::LanguageEnergy Lk = L;
        Lk.precision = x;
        eps.push_back(x), intrinsic.push_back(Lk.intrinsic() / Lk.kT());
      }
      ch::LanguageEnergy fine = L;
      fine.precision = 0.001;
      std::vector<double> shares;
      for (double per : {1e-18, 6e-12, 6e-3}) {
        std::vector<pcc::BoundaryTerm> peri;
        if (per == 1e-18) peri = {{"amortised mixing", pcc::Boundary::drive, per, pcc::Basis::declared, "engine CC7"}};
        else peri = {{"pump, 1 mW", pcc::Boundary::drive, per / 6, pcc::Basis::declared, "engine CC7"}, {"LED optical reading, 5 mW", pcc::Boundary::conversion, 5 * per / 6, pcc::Basis::declared, "engine CC7"}};
        shares.push_back(L.wall_plug(peri).core_share());
      }
      Result r;
      r.summary = "The word's intrinsic energy is " + num(std::round(L.intrinsic() / L.kT() * 100) / 100) + " k_B T (" + num(L.intrinsic()) + " J), " +
                  (L.tur_excess() > 0 ? "set by the precision." : "set by the firings' affinity.");
      r.values = {value("intrinsic", "intrinsic energy", L.intrinsic(), "J"), value("landauer", "Landauer, bits erased", L.landauer(), "J"),
                  value("affinity", "affinity of the firings", L.affinity(), "J"), value("tur", "precision beyond the affinity", L.tur_excess(), "J"),
                  value("bits", "bits erased (derivation entropy)", H, "bit"), value("length", "expected word length", G.expected_length()),
                  value("substeps", "least sub-steps for the precision", L.least_substeps())};
      Series s = series("precision", "the intrinsic energy against the precision", "ε", "", eps, "energy", "k_B T", {"intrinsic"}, {intrinsic});
      s.log_x = true, s.log_y = true;
      r.series.push_back(s);
      Series sh = bars("shares", "the core's share of the wall plug in the engine's three peripheral regimes", "1e−18 J · 6e−12 J · 6e−3 J", "core share", "", {"share"}, {shares});
      sh.log_y = true;
      r.series.push_back(sh);
      r.claims.push_back(claim("cc7.precision", "At fine precision the uncertainty relation dominates: above 1.9 × 10⁶ k_B T at ε = 0.001", "the chemistry-computing manuscripts, engine CC7",
                               fine.intrinsic() / fine.kT() > 1.9e6, "intrinsic " + num(fine.intrinsic() / fine.kT()) + " k_B T at ε = 0.001"));
      r.claims.push_back(claim("cc7.reading", "On the wall plug the reading dominates: the core's share is negligible once a pump and an LED run", "the chemistry-computing manuscripts, engine CC7",
                               shares[1] < 0.01 && shares[2] < 0.01, "shares " + num(shares[0]) + ", " + num(shares[1]) + ", " + num(shares[2])));
      oh::Workload& w = r.workload;
      w.duration = a("firings") * a("t_unit");
      w.core_energy = L.intrinsic();
      w.erased_bits = H;
      w.precision = a("precision");
      w.samples_out = 1, w.bits_out = std::ceil(H);
      w.memory_bits = std::ceil(H);
      w.digital_operations = G.expected_length();  // a digital machine writes the word symbol by symbol
      w.digital_memory_bits = 8 * G.expected_length();
      w.source = "chemical.language-energy";
      r.limits = {"the firings as uniform cycles; the grammar's chemistry is its counting", "the mismatch is declared, not computed from a channel"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the vacuum: the clocked zero test -----------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.vacuum";
    e.family = "chemical", e.substrate = "clocked reaction network on small numbers", e.title = "Absence read by a clock";
    e.header = "substrates/chemical/include/physical_computing/chemical/vacuum.hpp";
    e.model = "mass action cannot ask whether X is absent; a clock of m slow stages races X's fast quench, erring one way with (1 + γN/Ω)^(−m), exactly by absorption and along Gillespie's paths (the manuscripts' engines CC1, CC10 and CC13)";
    e.about = "A clock finishing before any X is caught declares X absent. Its error is one-sided and depends on the "
              "concentration N/Ω, not on N; the time it needs at a confidence is an Erlang quantile under Chernoff's bound. "
              "A clocked doubler built the same way is right with a probability given in closed form.";
    e.sources = {"the chemistry-computing manuscripts, engines CC1, CC10 and CC13", "Soloveichik, Cook, Winfree and Bruck 2008, Natural Computing 7, 615"};
    e.task = "a zero test: is X absent?";
    e.profile = "chemical.vacuum";
    e.baseline = "digital.int8-45nm";
    e.rule = "success";
    e.params = {
        {"stages", "clock stages m", "", 2, 1, 6, true, false, ""},
        {"gamma", "fast / slow γ", "", 50, 2, 500, true, true, ""},
        {"copies", "molecules of X, N", "", 5, 1, 20, true, false, ""},
        {"volume", "volume Ω", "", 1, 1, 4, true, false, ""},
        {"delta", "confidence δ", "", 1e-3, 1e-6, 0.1, false, true, "the clock completes with probability 1 − δ"},
        {"runs", "Gillespie paths", "", 2000, 200, 20000, true, true, ""},
        {"slow_rate", "slow rate k_s", "1/s", 1, 1e-3, 1e3, false, true, "declared; the network's unit of time"},
        {"seed", "seed", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      ch::ClockedZeroTest t{static_cast<unsigned>(a.count("stages")), Rational(static_cast<long long>(a.count("gamma"))), a("slow_rate")};
      const long long N = static_cast<long long>(a.count("copies")), V = static_cast<long long>(a.count("volume"));
      const Rational formula = t.false_zero(N, V), exact = t.exact_false_zero(N, V), doubled = t.exact_false_zero(2 * N, 2 * V);
      const double delta = a("delta"), tq = t.decision_time(delta), tc = t.chernoff_time(delta);
      // completion of the clock with X absent, along Gillespie's paths, against the Erlang law
      const auto net = t.network();
      calx::random::Stream rng(a.count("seed"), 2, 0, 0);
      const std::size_t runs = a.count("runs");
      const double horizon = 3 * tq, ks = a("slow_rate");  // seconds; the network's paths run in units of 1/k_s
      const std::size_t done = a.count("stages") + 1;        // the clock's last stage, C_m
      std::vector<double> done_at;
      for (std::size_t k = 0; k < runs; k++) {
        std::vector<double> times;
        std::vector<pchem::State> states;
        pchem::gillespie(net, t.start(0), horizon * ks, rng, times, states);
        for (std::size_t j = 0; j < states.size(); j++)
          if (states[j][done] == 1) {
            done_at.push_back(times[j] / ks);
            break;
          }
      }
      std::sort(done_at.begin(), done_at.end());
      std::vector<double> ts, emp, law;
      double worst = 0;
      for (int i = 1; i <= 30; i++) {
        const double x = horizon * i / 30.0;
        const double f = static_cast<double>(std::upper_bound(done_at.begin(), done_at.end(), x) - done_at.begin()) / static_cast<double>(runs);
        ts.push_back(x), emp.push_back(f), law.push_back(t.completion_by(x));
        worst = std::max(worst, std::fabs(f - t.completion_by(x)));
      }
      std::vector<double> ns, errs;
      for (long long n = 1; n <= 20; n++) ns.push_back(static_cast<double>(n)), errs.push_back(t.false_zero(n, V).to_double());
      const ch::ClockedDoubler d{static_cast<unsigned>(a.count("stages")), Rational(static_cast<long long>(a.count("gamma")))};
      const double right = d.correct(std::min<long long>(N, 8)).to_double();
      Result r;
      r.summary = "With " + std::to_string(N) + " molecules in volume " + std::to_string(V) + " the clock declares X absent with probability " + num(exact.to_double()) +
                  " (exactly (1 + γN/Ω)^(−m)); it completes within " + num(std::round(tq * 1e3) / 1e3) + " s at confidence 1 − " + num(delta) + ".";
      r.values = {value("false_zero", "false zero, exact absorption", exact.to_double()), value("formula", "(1 + γN/Ω)^(−m)", formula.to_double()),
                  value("decision", "decision time (Erlang quantile)", tq, "s"), value("chernoff", "Chernoff's time", tc, "s"),
                  value("gillespie", "largest gap between paths and the Erlang law", worst), value("doubler", "doubler right, N ≤ 8", right)};
      r.series.push_back(series("completion", "the clock's completion with X absent: Gillespie's paths and the Erlang law", "t", "s", ts, "P(done)", "", {"paths", "Erlang"}, {emp, law}));
      Series se = series("error", "the false zero against N, at this volume", "N", "molecules", ns, "P(false zero)", "", {"ε"}, {errs});
      se.log_y = true;
      r.series.push_back(se);
      r.claims.push_back(claim("cc10.exact", "The clocked zero test errs only one way, with ε = (1 + γN/Ω)^(−m) exactly", "the chemistry-computing manuscripts, engine CC10",
                               exact == formula, "exact " + num(exact.to_double()) + ", formula " + num(formula.to_double())));
      r.claims.push_back(claim("cc10.concentration", "Its error depends on the concentration N/Ω, not on the number of molecules", "the chemistry-computing manuscripts, engine CC10",
                               exact == doubled, "N, Ω: " + num(exact.to_double()) + "; 2N, 2Ω: " + num(doubled.to_double())));
      r.claims.push_back(claim("cc13.chernoff", "Chernoff's time bounds the time the clock needs at a confidence", "the chemistry-computing manuscripts, engine CC13",
                               tc >= tq, "Erlang quantile " + num(tq) + " s, Chernoff " + num(tc) + " s"));
      oh::Workload& w = r.workload;
      w.duration = tq;
      w.samples_in = 1, w.bits_in = bits_of(static_cast<double>(N));
      w.samples_out = 1, w.bits_out = 1;
      w.success = 1 - exact.to_double();
      w.memory_bits = 1;
      w.digital_operations = 1;  // a comparison with zero
      w.digital_memory_bits = 8;
      w.source = "chemical.vacuum, seed " + std::to_string(a.count("seed"));
      r.limits = {"well mixed, small numbers, ideal rates; the network's realisation in strands is not run", "the reactions' free energy is not computed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- wave gates ----------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "chemical.wave-gates";
    e.family = "chemical", e.substrate = "excitable BZ channel", e.title = "Colliding pulses compute XOR";
    e.header = "substrates/chemical/include/physical_computing/chemical/wave_gates.hpp";
    e.model = "pulses in an excitable Oregonator channel that annihilate when they meet (the manuscripts' engine CC5, part 2), and a lit gap that blocks a pulse beyond a critical width";
    e.about = "A pulse from either end reaches the far detector alone; two annihilate in the middle. The detectors read "
              "A ∧ ¬B and ¬A ∧ B, whose union is XOR. Light raises the threshold, so a lit gap wider than a critical width blocks a pulse.";
    e.sources = {"the chemistry-computing manuscripts, engine CC5 (part 2)", "Adamatzky, De Lacy Costello and Asai 2005, Reaction–Diffusion Computers"};
    e.task = "XOR of two pulses";
    e.profile = "chemical.wave-gates";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"margin", "f beyond the upper Hopf point", "", 0.3, 0.1, 0.6, false, false, "the medium's excitability"},
        {"length", "channel length", "units", 20, 15, 25, false, false, "the check's 30 is slower than a page can wait"},
        {"spacing", "lattice spacing", "units", 0.2, 0.1, 0.25, false, false, "a front is about 0.2 wide; the check's 0.1 resolves it, at ten times the cost"},
        {"light", "light on the gap φ", "", 0.3, 0.1, 0.6, false, false, ""},
        time_unit(1, 0.01, 100, "declared: seconds per unit of scaled time (seconds to minutes in a real gel)"),
    };
    e.run = [](const Args& a) {
      const auto medium = ch::excitable_medium(a("margin"));
      const ch::CollisionGate gate(medium, a("length"), a("spacing"));
      std::string right, left, exor;
      double high = 1e300, low = 0, final_one = 0, final_both = 0;
      std::vector<double> rp, lp;
      for (int k = 0; k < 4; k++) {
        const bool A = k & 1, Bb = k & 2;
        const auto out = gate(A, Bb);
        right += out.right ? "1" : "0", left += out.left ? "1" : "0", exor += out.xor_() ? "1" : "0";
        for (const auto& [on, peak] : {std::pair{out.right, out.right_peak}, std::pair{out.left, out.left_peak}}) on ? high = std::min(high, peak) : low = std::max(low, peak);
        if (k == 1) final_one = out.final_excitation;
        if (k == 3) final_both = out.final_excitation;
        rp.push_back(out.right_peak), lp.push_back(out.left_peak);
      }
      const bool table = right == "0100" && left == "0010" && exor == "0110";
      const double widths[] = {0.2, 0.5, 1.0, 2.0, 3.0};
      std::string pattern;
      bool blocked = false, monotone = true;
      double last_crossed = 0, first_blocked = 0;
      for (double wd : widths) {
        const bool cr = ch::crosses_gap(medium, wd, a("light"), a("spacing"));
        pattern += cr ? "1" : "0";
        if (cr && blocked) monotone = false;
        if (cr) last_crossed = wd;
        if (!cr && !blocked) first_blocked = wd, blocked = true;
      }
      const double wc = blocked && last_crossed > 0 ? ch::critical_gap(medium, a("light"), last_crossed, first_blocked, a("spacing")) : -1;
      Result r;
      r.summary = std::string(table ? "The channel computes XOR (" : "The channel does not give XOR (") + exor + ")" +
                  (wc > 0 ? "; a gap lit at φ = " + num(a("light")) + " blocks a pulse beyond " + num(std::round(wc * 1e3) / 1e3) + " units." : ".");
      r.values = {value("speed", "pulse speed", gate.speed(), "units per unit time"), value("lowest_one", "lowest peak read as one", high),
                  value("highest_zero", "highest peak read as zero", low), value("critical", "critical width of the lit gap", wc, "units", "−1: no threshold in 0.2 … 3"),
                  value("annihilation", "excitation left after the collision", final_both)};
      r.series.push_back(bars("detectors", "peaks at the detectors for inputs 00 · 10 · 01 · 11", "00 · 10 · 01 · 11", "peak u", "", {"right (A ∧ ¬B)", "left (¬A ∧ B)"}, {rp, lp}));
      r.claims.push_back(claim("cc5.xor", "Colliding pulses annihilate, so an excitable channel computes A ∧ ¬B, ¬A ∧ B and XOR",
                               "the chemistry-computing manuscripts, engine CC5 (part 2)", table && final_both < 0.01 && final_one < 0.01,
                               right + " " + left + " " + exor + "; left after the collision " + num(final_both)));
      r.claims.push_back(claim("cc5.gap", "A lit gap blocks a pulse beyond a critical width", "the chemistry-computing manuscripts, engine CC5 (part 2)",
                               monotone && blocked && wc > last_crossed && wc < first_blocked, "crossed " + pattern + " over widths 0.2 … 3; critical width " + num(wc)));
      oh::Workload& w = r.workload;
      w.duration = a("length") / gate.speed() * a("t_unit");  // a pulse crossing the channel
      w.samples_in = 2, w.bits_in = 2;
      w.samples_out = 2, w.bits_out = 2;
      w.memory_bits = 2;
      w.digital_operations = 1;  // one XOR
      w.digital_memory_bits = 4;
      w.source = "chemical.wave-gates";
      r.limits = {"one dimension; scaled kinetics, not a recipe", "the reaction's free energy and the light's source are not computed",
                  "by default a lattice of 0.2 and a channel of 20 (the check's 0.1 and 30 take half a minute): the critical width is resolved only to the lattice"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
