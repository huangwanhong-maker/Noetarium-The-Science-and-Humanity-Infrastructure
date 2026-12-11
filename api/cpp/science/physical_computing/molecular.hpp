// The molecular family's experiments (substrates/molecular/; ADR 0223), after the photonics adapter.
//
//   molecular.strand-displacement  a formal network compiled to DNA strand displacement, held to the formal network as
//                                  the fuel and the cascades' speed grow tenfold; its fuel and its leak
//   molecular.seesaw               a seesaw gate's truth table at a threshold: OR at 0.6, AND at 1.2
//   molecular.pen                  the PEN predator–prey ecosystem: its Hopf point in the prey's template, and the
//                                  prey's front against Fisher's speed with Bramson's correction
//   molecular.assembly-history     A₂B₂ assembled as a ring or a linear trap according to the order of addition
//   molecular.vibrational          a protein's vibrational network routing heat to its catalytic site or a decoy
//
// The adapter computes nothing of its own: the runs are the domain's, the floors physis's. The models run in scaled
// time and concentration: each experiment declares the seconds a unit stands for (t_unit), as photonics declares its
// filter's time; the vibrational network declares the angular frequency its unit stands for.
#pragma once

#include "experiment.hpp"

#include <physical_computing/molecular/assembly_history.hpp>
#include <physical_computing/molecular/pen.hpp>
#include <physical_computing/molecular/seesaw.hpp>
#include <physical_computing/molecular/strand_displacement.hpp>
#include <physical_computing/molecular/vibrational.hpp>

#include <physis/chemistry/field_kinetics.hpp>
#include <physis/chemistry/kinetics.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace science::physical_computing {

namespace molecular_detail {

inline std::string num(double x) { return Json::number_text(x); }
inline std::string round_to(double x, double unit) {
  const double k = std::round(1 / unit);  // a power of ten: dividing by it prints cleanly
  return num(std::round(x * k) / k);
}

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

}  // namespace molecular_detail

inline void add_molecular(Catalogue& c) {
  namespace mo = ::physical_computing::molecular;
  namespace pd = ::physis::dynamics;
  namespace pchem = ::physis::chemistry;
  using molecular_detail::bars;
  using molecular_detail::num;
  using molecular_detail::round_to;
  using molecular_detail::time_unit;
  using morphe::arithmetic::Integer;
  using morphe::arithmetic::Rational;

  // ---- compiled strand displacement --------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "molecular.strand-displacement";
    e.family = "molecular", e.substrate = "DNA strand displacement", e.title = "A formal network compiled to DNA strand displacement";
    e.header = "substrates/molecular/include/physical_computing/molecular/strand_displacement.hpp";
    e.model = "Soloveichik, Seelig and Winfree's compilation of X → Y, X + Y → Z into fuel complexes and cascades, by mass action, integrated implicitly (physis::chemistry::integrate_stiff), against the formal network (physis::dynamics::integrate)";
    e.about = "Each formal reaction becomes a cascade of strand displacements among fuel complexes held at C_max. While the fuel is in "
              "excess and the cascades are fast, the formal species obey the formal network; the realisation's error falls as C_max and "
              "q_max grow together. Every firing uses up a fuel complex, and a gate that leaks releases its output with no input.";
    e.sources = {"Soloveichik, Seelig and Winfree 2010, Proc. Natl. Acad. Sci. 107, 5393"};
    e.task = "a formal reaction network's trajectory: X → Y, X + Y → Z from X = 1";
    e.profile = "molecular.strand-displacement";
    e.params = {
        {"c_max", "fuel concentration C_max", "units", 1000, 100, 10000, true, true, "the formal species start at 1"},
        {"q_max", "cascade rate q_max", "1/(unit·time)", 10000, 1000, 100000, true, true, "the fast steps' rate constant"},
        {"leak", "leak rate", "1/(unit·time)", 1e-6, 0, 1e-4, false, false, "G + T → output with no input; 0: none"},
        {"t_end", "duration", "units", 2, 0.5, 5, false, false, "of formal time"},
        time_unit(1000, 1, 1e5, "declared: seconds per unit of formal time (strand displacement's formal reactions run over minutes to hours)"),
    };
    e.run = [](const Args& a) {
      pchem::Network formal;
      formal.species = {"X", "Y", "Z"};
      formal.add("X → Y", {{"X", 1}}, {{"Y", 1}}, 1);
      formal.add("X + Y → Z", {{"X", 1}, {"Y", 1}}, {{"Z", 1}}, 1);
      const double T = a("t_end");
      const long long cmax = static_cast<long long>(a.count("c_max")), qmax = static_cast<long long>(a.count("q_max"));
      const std::size_t chunks = 40;
      const double dt = T / static_cast<double>(chunks);
      // the formal network, in the same chunks
      std::vector<std::vector<double>> formal_path;
      {
        pd::State x{1, 0, 0};
        auto f = [&](double, const pd::State& y, pd::State& dy) { pchem::mass_action(formal, y, dy); };
        formal_path.push_back({x[0], x[1], x[2]});
        for (std::size_t k = 0; k < chunks; k++) {
          pd::integrate(f, 0.0, dt, x, 1e-4);
          formal_path.push_back({x[0], x[1], x[2]});
        }
      }
      struct Run {
        std::vector<std::vector<double>> path;
        double error = 0, gate_identity = 0, fuel_used = 0;
      };
      // a realisation at (C, q), started from X = x0, with a leak; the path of the formal species, its largest error
      // against the formal network, and the gates' bookkeeping (C − G₀ against the outputs released, C − T₀, and those in flight, O₀)
      auto realise = [&](long long C, long long q, double x0, const Rational& leak) {
        const auto D = mo::compile_strand_displacement(formal, Rational(C), Rational(q), leak);
        std::vector<double> y(D.initial.begin(), D.initial.end());
        y[0] = x0;
        const std::size_t n = D.network.species.size();
        auto kin = [&D, n](const double* in, double* out) {
          std::vector<double> yy(in, in + n), dd(n);
          pchem::mass_action(D.network, yy, dd);
          for (std::size_t i = 0; i < n; i++) out[i] = dd[i];
        };
        const std::size_t G = D.network.find("G0"), O = D.network.find("O0"), Tg = D.network.find("T0");
        const std::size_t L = D.network.find("L1"), H = D.network.find("H1");
        const double Cd = static_cast<double>(C);
        Run run;
        run.path.push_back({y[0], y[1], y[2]});
        for (std::size_t k = 0; k < chunks; k++) {
          y = pchem::integrate_stiff(n, kin, y, dt, 1e-3);
          run.path.push_back({y[0], y[1], y[2]});
          for (int i = 0; i < 3; i++) run.error = std::max(run.error, std::fabs(y[i] - formal_path[k + 1][i]));
          run.gate_identity = std::max(run.gate_identity, std::fabs((Cd - y[G]) - (Cd - y[Tg]) - y[O]));
        }
        run.fuel_used = (Cd - y[G]) + (Cd - y[L] - y[H]);
        return run;
      };
      Rational leak(0);
      if (a("leak") > 0) leak = Rational(Integer(std::llround(a("leak") * 1e12)), Integer(1000000000000LL));
      const Run main = realise(cmax, qmax, 1.0, 0), tenth = realise(cmax / 10, qmax / 10, 1.0, 0);
      double leaked = 0, leaked_tenth = 0;
      if (a("leak") > 0) {
        leaked = realise(cmax, qmax, 0.0, leak).path.back()[1];
        leaked_tenth = realise(cmax / 10, qmax / 10, 0.0, leak).path.back()[1];
      }
      const double fired = 1 - formal_path.back()[0];  // X used by both formal reactions
      std::vector<double> ts, fx, fy, fz, rx, ry, rz;
      for (std::size_t k = 0; k <= chunks; k++) {
        ts.push_back(dt * static_cast<double>(k));
        fx.push_back(formal_path[k][0]), fy.push_back(formal_path[k][1]), fz.push_back(formal_path[k][2]);
        rx.push_back(main.path[k][0]), ry.push_back(main.path[k][1]), rz.push_back(main.path[k][2]);
      }
      const double ratio = main.error > 0 ? tenth.error / main.error : 0;
      Result r;
      r.summary = "At C_max = " + std::to_string(cmax) + " and q_max = " + std::to_string(qmax) + " the strands follow the formal network to " +
                  num(std::round(main.error * 1e6) / 1e6) + "; a tenth of each leaves an error " + round_to(ratio, 0.1) + " times larger.";
      r.values = {value("error", "largest error of X, Y, Z against the formal network", main.error),
                  value("error_tenth", "the same at C_max/10 and q_max/10", tenth.error),
                  value("ratio", "error at a tenth over error", ratio),
                  value("fuel", "fuel complexes used up (G₀ and committed L₁)", main.fuel_used, "units"),
                  value("fired", "formal reactions fired (X used)", fired, "units"),
                  value("leaked", "Y released with no input, at C_max", leaked, "units", "0 without a leak"),
                  value("leaked_tenth", "Y released with no input, at C_max/10", leaked_tenth, "units")};
      r.series.push_back(series("trajectories", "the formal species: the formal network's and the strands'", "t", "units", ts, "concentration", "units",
                                {"X formal", "Y formal", "Z formal", "X strands", "Y strands", "Z strands"}, {fx, fy, fz, rx, ry, rz}));
      Series eb = bars("errors", "the realisation's error at two scales of fuel and speed", "C_max/10, q_max/10 · C_max, q_max", "largest error", "units",
                       {"error"}, {{tenth.error, main.error}});
      eb.log_y = true;
      r.series.push_back(eb);
      r.claims.push_back(claim("dsd.convergence", "As C_max and q_max grow tenfold together the realisation approaches the formal network (its error falls more than fivefold)",
                               "Soloveichik, Seelig and Winfree 2010", ratio > 5, "errors " + num(tenth.error) + " and " + num(main.error)));
      r.claims.push_back(claim("dsd.fuel", "Every firing of a gate uses up one fuel complex: the gates lost equal the outputs released plus those in flight",
                               "Soloveichik, Seelig and Winfree 2010", main.gate_identity <= 1e-9 * static_cast<double>(cmax),
                               "largest |(C − G₀) − (C − T₀) − O₀| = " + num(main.gate_identity) + "; fuel used " + num(main.fuel_used) + " against " + num(fired) + " formal firings"));
      if (a("leak") > 0)
        r.claims.push_back(claim("dsd.leak", "A gate that leaks releases its output with no input at all", "strand_displacement.hpp (declared)", leaked > 0,
                                 "Y = " + num(leaked) + " at C_max, " + num(leaked_tenth) + " at C_max/10, after " + num(T) + " units"));
      else
        r.claims.push_back(undecided("dsd.leak", "A gate that leaks releases its output with no input at all", "strand_displacement.hpp (declared)", "no leak declared (leak = 0)"));
      oh::Workload& w = r.workload;
      w.duration = T * a("t_unit");
      w.samples_in = 1, w.bits_in = 8;  // X's concentration set; 8 bits declared
      w.samples_out = 3;                // X, Y and Z read by fluorescent reporters at the end
      w.bits_out = 3 * std::max(1.0, std::floor(-std::log2(std::max(main.error, 1e-6))));  // as many bits as the realisation's error resolves
      w.memory_bits = w.bits_out;
      // a digital machine integrating the formal network to the same end: classical Runge–Kutta at a step of 0.01
      // (an error far below the realisation's), four evaluations of two reactions, about 40 flops a step
      w.digital_operations = 40.0 * T / 0.01;
      w.digital_memory_bits = 6 * 32.0;
      w.source = "molecular.strand-displacement";
      r.limits = {"wastes left out; leaks one declared rate; no toehold kinetics or secondary structure",
                  "the strands' free energy is not computed: the core is the profile's or missing",
                  "the leaked output grows as C_max², the accuracy as C_max: the two pull apart"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- seesaw gates ------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "molecular.seesaw";
    e.family = "molecular", e.substrate = "seesaw circuits", e.title = "A seesaw gate: OR or AND by its threshold";
    e.header = "substrates/molecular/include/physical_computing/molecular/seesaw.hpp";
    e.model = "an integrating gate, a threshold and an amplifying seesaw with fuel by mass action (Qian and Winfree 2011), integrated by physis::dynamics::integrate";
    e.about = "Two inputs each free one signal strand; a threshold absorbs what is below θ, and fuel drives the seesaw to release the "
              "output from what is left. With inputs of one unit, θ = 0.6 makes OR and θ = 1.2 makes AND.";
    e.sources = {"Qian and Winfree 2011, Science 332, 1196"};
    e.task = "a two-input Boolean function";
    e.profile = "molecular.seesaw";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"theta", "threshold θ", "units", 0.6, 0.2, 1.8, false, false, "0.6 makes OR, 1.2 AND"},
        {"ks", "seesaw rate k_s", "1/(unit·time)", 1, 0.2, 5, false, true, ""},
        {"kf", "threshold rate k_f", "1/(unit·time)", 100, 20, 300, false, true, "fast against k_s"},
        {"t", "time read", "units", 200, 50, 300, false, false, ""},
        time_unit(30, 1, 1e4, "declared: seconds per unit of time (gate rates of the order of 10⁵–10⁶ /M/s at tens of nanomolar)"),
    };
    e.run = [](const Args& a) {
      const double ks = a("ks"), kf = a("kf"), T = a("t"), theta = a("theta");
      // the step: the threshold's rate k_f (θ + s) is the fastest, s at most 2; classical Runge–Kutta is stable to 2.78
      // over it, and a step of 2.2 over it reaches the same steady state as the check's 10⁻³ (its fixed points are the law's)
      auto step = [&](double th) { return std::min(0.01, 2.2 / (kf * (th + 2))); };
      auto table = [&](double th) {
        const auto g = mo::two_input_gate(th, ks, kf);
        const double h = step(th);
        return std::array<double, 4>{mo::run_gate(g, false, false, T, h), mo::run_gate(g, true, false, T, h), mo::run_gate(g, false, true, T, h),
                                     mo::run_gate(g, true, true, T, h)};
      };
      // the check's margins: on above 0.6, off below 0.05
      auto name = [](const std::array<double, 4>& y) {
        auto on = [](double v) { return v > 0.6; };
        auto off = [](double v) { return v < 0.05; };
        if (off(y[0]) && on(y[1]) && on(y[2]) && on(y[3])) return std::string("OR");
        if (off(y[0]) && off(y[1]) && off(y[2]) && on(y[3])) return std::string("AND");
        if (off(y[0]) && off(y[1]) && off(y[2]) && off(y[3])) return std::string("constant 0");
        if (on(y[0]) && on(y[1]) && on(y[2]) && on(y[3])) return std::string("constant 1");
        return std::string("not digital at these margins");
      };
      const auto at_or = table(0.6), at_and = table(1.2);
      const auto here = std::fabs(theta - 0.6) < 1e-12 ? at_or : std::fabs(theta - 1.2) < 1e-12 ? at_and : table(theta);
      const std::string fn = name(here);
      // the information the gate erases on uniform inputs: two bits in, the output's entropy out
      double ones = 0;
      for (double v : here) ones += v > 0.5 ? 1 : 0;
      const double p = ones / 4, h_out = (p > 0 && p < 1) ? -(p * std::log2(p) + (1 - p) * std::log2(1 - p)) : 0.0;
      double margin = 1e300;
      for (std::size_t i = 0; i < 4; i++) margin = std::min(margin, here[i] > 0.5 ? here[i] - 0.6 : 0.05 - here[i]);
      Result r;
      r.summary = "At θ = " + num(theta) + " the gate computes " + fn + ": outputs " + round_to(here[0], 1e-3) + ", " + round_to(here[1], 1e-3) + ", " +
                  round_to(here[2], 1e-3) + ", " + round_to(here[3], 1e-3) + " for inputs 00, 10, 01, 11.";
      r.values = {value("y00", "output, inputs 00", here[0], "units"), value("y10", "output, inputs 10", here[1], "units"),
                  value("y01", "output, inputs 01", here[2], "units"), value("y11", "output, inputs 11", here[3], "units"),
                  value("margin", "smallest margin to the check's thresholds (on > 0.6, off < 0.05)", margin, "units", "negative: a margin missed")};
      r.series.push_back(bars("table", "the truth tables at θ, at 0.6 and at 1.2", "inputs 00 · 10 · 01 · 11", "output", "units",
                              {"θ = " + num(theta), "θ = 0.6", "θ = 1.2"},
                              {{here[0], here[1], here[2], here[3]}, {at_or[0], at_or[1], at_or[2], at_or[3]}, {at_and[0], at_and[1], at_and[2], at_and[3]}}));
      r.claims.push_back(claim("seesaw.or", "A threshold of 0.6 makes the gate OR", "Qian and Winfree 2011", name(at_or) == "OR",
                               "outputs " + num(at_or[0]) + ", " + num(at_or[1]) + ", " + num(at_or[2]) + ", " + num(at_or[3])));
      r.claims.push_back(claim("seesaw.and", "A threshold of 1.2 makes the gate AND", "Qian and Winfree 2011", name(at_and) == "AND",
                               "outputs " + num(at_and[0]) + ", " + num(at_and[1]) + ", " + num(at_and[2]) + ", " + num(at_and[3])));
      oh::Workload& w = r.workload;
      w.duration = T * a("t_unit");
      w.samples_in = 2, w.bits_in = 2;
      w.samples_out = 1, w.bits_out = 1;
      w.erased_bits = 2 - h_out;  // on uniform inputs
      w.memory_bits = 1;
      w.digital_operations = 1;  // one OR or AND
      w.digital_memory_bits = 3;
      w.source = "molecular.seesaw";
      r.limits = {"signals as single species, read directly by a reporter", "rates as declared constants, not the toeholds' energies",
                  "integrated at a step of 2.2 over the threshold's fastest rate (the check's 10⁻³): the steady state read at t is the same",
                  "the strands' free energy is not computed: the core is the profile's or missing"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- PEN predator and prey -----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "molecular.pen";
    e.family = "molecular", e.substrate = "enzymatic DNA networks (PEN)", e.title = "A molecular ecosystem: oscillation and a travelling front";
    e.header = "substrates/molecular/include/physical_computing/molecular/pen.hpp";
    e.model = "Fujii and Rondelez's predator–prey ecosystem in Rosenzweig and MacArthur's form (physis::dynamics), stirred; the prey alone on a chain (physis::chemistry::FieldKinetics)";
    e.about = "The prey strand replicates on its template, the predator on the prey, and an exonuclease destroys the predator. Above "
              "the template K_H = 2x* + 1/(ah) the ecosystem oscillates; below it settles. The prey alone invades as a pulled front at "
              "Fisher's speed 2√(Dr), less Bramson's correction.";
    e.sources = {"Fujii and Rondelez 2013, ACS Nano 7, 27", "Padirac, Fujii, Estévez-Torres and Rondelez 2013, Proc. Natl. Acad. Sci. 110, 7537",
                 "Fisher 1937, Annals of Eugenics 7, 355"};
    e.task = "a phenomenon: oscillation set by a template, and a travelling front";
    e.profile = "molecular.pen";
    e.params = {
        {"ratio", "prey template K / K_H", "", 1.3, 1.1, 2.0, false, false, "the oscillating run; the settling one is at 0.9"},
        {"m", "predator destruction m", "1/time", 0.2, 0.1, 0.35, false, false, "by the exonuclease"},
        {"r", "prey growth r", "1/time", 1.0, 0.5, 1.2, false, false, ""},
        {"diffusion", "prey diffusion D", "length²/time", 1.0, 0.5, 1.2, false, false, "on a chain of 1600 sites at spacing 0.1"},
        time_unit(600, 10, 1e4, "declared: seconds per unit of time (PEN oscillators cycle over hours)"),
    };
    e.run = [](const Args& a) {
      mo::PenPredatorPrey pen;
      pen.law.m = a("m"), pen.law.r = a("r");
      const double KH = pen.hopf_template();
      auto settle = [&](double K, std::vector<double>* tt, std::vector<double>* prey, std::vector<double>* pred) {
        auto L = pen.law;
        L.K = K;
        pd::State x{L.prey_at_coexistence() * 1.1, L.predator_at_coexistence()};
        pd::integrate(L, 0.0, 800.0, x, 0.01);
        double lo = 1e300, hi = -1e300, last = -1;
        pd::integrate(L, 0.0, 200.0, x, 0.01, [&](double t, const pd::State& y) {
          lo = std::min(lo, y[0]), hi = std::max(hi, y[0]);
          if (tt && t - last >= 0.5) tt->push_back(t), prey->push_back(y[0]), pred->push_back(y[1]), last = t;
        });
        return hi - lo;
      };
      std::vector<double> tt, prey, pred;
      const double below = settle(0.9 * KH, nullptr, nullptr, nullptr), above = settle(a("ratio") * KH, &tt, &prey, &pred);
      // the front
      const double D = a("diffusion"), spacing = 0.1;
      const std::size_t n = 1600, stride = 10;  // 160 lengths: the front, at most 2·1.2·60 + 2, stays inside
      auto F = pen.prey_front(n, spacing, D);
      const double K = pen.law.K;
      for (std::size_t i = 0; i < 20; i++) F.state()[i] = K;
      auto front = [&]() {
        for (std::size_t i = 0; i < F.vertices(); i++)
          if (F.at(i, 0) < 0.5 * K) return static_cast<double>(i) * spacing;
        return static_cast<double>(F.vertices()) * spacing;
      };
      const double dt = 0.5 * F.diffusive_step();  // half the explicit bound (the check's fifth)
      Field st;
      st.id = "front", st.title = "the prey along the chain (columns, every 1 length) over time (rows, every 1)", st.unit = "", st.cols = n / stride;
      auto record = [&]() {
        for (std::size_t i = 0; i < n; i += stride) st.values.push_back(F.at(i, 0));
        st.rows++;
      };
      record();
      double x1 = 0, t1 = 0;
      for (int k = 0; k < 60; k++) {
        F.run(1.0, dt);
        record();
        if (k == 29) x1 = front(), t1 = F.time();
      }
      const double t2 = F.time(), x2 = front(), speed = (x2 - x1) / (t2 - t1);
      const double r0 = pen.law.r, fisher = 2 * std::sqrt(D * r0), bramson = fisher - 1.5 * std::sqrt(D / r0) * std::log(t2 / t1) / (t2 - t1);
      Result r;
      r.summary = "Above its Hopf template (K_H = " + round_to(KH, 1e-4) + ") the ecosystem cycles with a prey range of " + round_to(above, 1e-3) +
                  "; the prey's front runs at " + round_to(speed, 1e-3) + " against Bramson's " + round_to(bramson, 1e-3) + ".";
      r.values = {value("kh", "Hopf template K_H = 2x* + 1/(ah)", KH), value("below", "prey range at 0.9 K_H", below),
                  value("above", "prey range at the chosen K", above), value("speed", "front speed", speed, "length/time"),
                  value("bramson", "2√(Dr) less Bramson's correction", bramson, "length/time"), value("fisher", "Fisher's 2√(Dr)", fisher, "length/time")};
      r.series.push_back(series("cycle", "prey and predator over the last 200 units at the chosen template", "t", "units", tt, "concentration", "scaled",
                                {"prey", "predator"}, {prey, pred}));
      r.fields.push_back(st);
      r.claims.push_back(claim("pen.hopf", "The ecosystem settles below the template K_H and oscillates above it", "Fujii and Rondelez 2013",
                               below < 1e-6 && above > 0.1, "prey range " + num(below) + " at 0.9 K_H, " + num(above) + " at " + num(a("ratio")) + " K_H"));
      r.claims.push_back(claim("pen.front", "The prey invades as a pulled front at 2√(Dr) less Bramson's correction (within 2%)", "Fisher 1937; Padirac et al. 2013",
                               std::fabs(speed / bramson - 1) < 0.02, "speed " + num(speed) + " against " + num(bramson) + " (Fisher " + num(fisher) + ")"));
      oh::Workload& w = r.workload;
      // the run: the oscillator observed for 200 units; the front is a second preparation, booked with it
      w.duration = (200.0 + 60.0) * a("t_unit");
      w.samples_in = 1, w.bits_in = 8;                               // the template's concentration, 8 bits declared
      w.samples_out = static_cast<double>(tt.size() + st.values.size());  // the cycle's and the front's fluorescence readings
      w.bits_out = 8.0 * w.samples_out;                              // 8 bits declared per reading
      w.memory_bits = w.bits_out;
      // a digital machine computing the same: the stirred law by RK4 at a step of 0.01 over 1000 units (about 60 flops
      // a step), and the chain over 60 units at the run's step (about 12 flops a site and stage, four stages)
      w.digital_operations = 60.0 * 1000.0 / 0.01 + 48.0 * static_cast<double>(n) * 60.0 / dt;
      w.digital_memory_bits = 64.0 * static_cast<double>(n);
      w.source = "molecular.pen";
      r.limits = {"scaled parameters, not fitted to the papers' recipes", "the enzymes' saturation folded into the prey's logistic term; no binding kinetics",
                  "the front measured over 30 to 60 units on a chain of 160 lengths at half the explicit step's bound (the check: 200 lengths, a fifth)",
                  "the dNTPs' and enzymes' free energy is not computed: the core is the profile's or missing"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- assembly that remembers its history --------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "molecular.assembly-history";
    e.family = "molecular", e.substrate = "self-assembly of A₂B₂", e.title = "Self-assembly whose product records the order of addition";
    e.header = "substrates/molecular/include/physical_computing/molecular/assembly_history.hpp";
    e.model = "mass-action rate equations of A + B → AB, 2A → A₂, 2B → B₂, 2AB → R, A₂ + B₂ → L (the manuscripts' engine CC4), RK4 in logarithmic time; the exact absorbing chain of N molecules (physis::chemistry::absorption)";
    e.about = "Mixed at once, A and B mostly pair and close into the cyclic catalyst R; added after a delay, B finds A already "
              "dimerised and the linear trap L forms. The selectivity R/(R + L) falls with the delay: one stoichiometry, two products, "
              "chosen by the history of mixing.";
    e.sources = {"the chemistry-computing manuscripts, engine CC4"};
    e.task = "a memory of one bit: whether B was added with A or after a delay";
    e.profile = "molecular.assembly-history";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"delay", "delay τ before B", "units", 3, 0.1, 10, false, false, "protocol H2"},
        {"run", "run after the last addition", "units", 40, 10, 200, false, false, ""},
        {"k_ab", "heterodimerisation k_ab", "1/(unit·time)", 6, 3.5, 12, false, false, "above 2k_aa for the closed limit"},
        {"k_aa", "homodimerisation k_aa = k_bb", "1/(unit·time)", 1.5, 0.5, 1.7, false, false, ""},
        {"N", "molecules of each monomer (exact chain)", "molecules", 16, 2, 20, true, false, ""},
        time_unit(1, 1e-3, 1e3, "declared: seconds per unit of time (the engine's constants are scaled)"),
    };
    e.run = [](const Args& a) {
      mo::HistoryAssembly h;
      h.k_ab = a("k_ab"), h.k_aa = a("k_aa"), h.k_bb = a("k_aa");
      const double tau = a("delay"), run = a("run");
      const auto h1 = h.protocol(0, run), h2 = h.protocol(tau, run);
      std::vector<double> delays{0, 0.1, 0.25, 0.5, 1, 2, 3, 5};
      std::vector<double> fs, limits;
      bool decreasing = true;
      for (std::size_t i = 0; i < delays.size(); i++) {
        fs.push_back(h.protocol(delays[i], run).selectivity());
        limits.push_back(delays[i] > 0 ? h.history_limit(delays[i]) : h.branching());
        if (i && !(fs[i] < fs[i - 1])) decreasing = false;
      }
      const double p = h.branching(), far = h.protocol(0, 1e6, 40000).selectivity();
      const double lim2 = h.history_limit(tau), far2 = h.protocol(tau, 1e6, 40000).selectivity();
      const long long N = static_cast<long long>(a.count("N"));
      const auto c1 = h.exact(N), c2 = h.exact(N, tau);
      const double inv = 1 / static_cast<double>(N);
      Result r;
      r.summary = "Mixed at once the selectivity R/(R + L) is " + round_to(h1.selectivity(), 1e-4) + "; with B added after " + num(tau) + " units it is " +
                  round_to(h2.selectivity(), 1e-4) + ": the product records the order of addition.";
      r.values = {value("f_h1", "selectivity, mixed at once (H1)", h1.selectivity()), value("f_h2", "selectivity, B after the delay (H2)", h2.selectivity()),
                  value("branching", "H1's limit k_ab/(k_ab + 2k_aa)", p), value("limit_h2", "H2's limit (closed form)", lim2),
                  value("ring_h1", "R after H1", h1.end[mo::HistoryAssembly::ring], "units"), value("linear_h2", "L after H2", h2.end[mo::HistoryAssembly::linear], "units"),
                  value("exact_h1", "selectivity of N molecules, H1 (exact chain)", c1.selectivity()), value("exact_h2", "selectivity of N molecules, H2 (exact chain)", c2.selectivity())};
      r.series.push_back(series("history", "selectivity against the delay, after the run and in the limit", "τ", "units", delays, "R/(R + L)", "",
                                {"after the run", "limit"}, {fs, limits}));
      r.series.push_back(bars("protocols", "the products of the two protocols", "R (H1) · L (H1) · R (H2) · L (H2)", "concentration", "units", {"product"},
                              {{h1.end[mo::HistoryAssembly::ring], h1.end[mo::HistoryAssembly::linear], h2.end[mo::HistoryAssembly::ring], h2.end[mo::HistoryAssembly::linear]}}));
      r.claims.push_back(claim("cc4.history", "Mixed at once the catalyst dominates (f > 0.65); B added after the delay gives the trap (f < 0.10)",
                               "the chemistry-computing manuscripts, engine CC4", h1.selectivity() > 0.65 && h2.selectivity() < 0.10,
                               "f(H1) = " + num(h1.selectivity()) + ", f(H2) = " + num(h2.selectivity()) + " at τ = " + num(tau)));
      r.claims.push_back(claim("cc4.monotone", "The selectivity falls strictly with the delay", "the chemistry-computing manuscripts, engine CC4", decreasing,
                               "f at τ = 0 … 5: " + [&] {
                                 std::string s;
                                 for (double v : fs) s += (s.empty() ? "" : ", ") + num(std::round(v * 1e4) / 1e4);
                                 return s;
                               }()));
      r.claims.push_back(claim("cc4.limits", "The limits are the branching ratio (at once) and the closed form of the reduction (after the delay)",
                               "assembly_history.hpp (derived)", std::fabs(far - p) < 1e-6 && std::fabs(far2 - lim2) < 1e-6,
                               "at t = 10⁶: " + num(far) + " against " + num(p) + "; " + num(far2) + " against " + num(lim2)));
      r.claims.push_back(claim("cc4.small", "N molecules of each lie within 1/N of the rate equations' limits", "assembly_history.hpp (the scale of an O(1/N) correction)",
                               std::fabs(c1.selectivity() - p) < inv && std::fabs(c2.selectivity() - lim2) < inv,
                               "N = " + std::to_string(N) + ": " + num(c1.selectivity()) + " and " + num(c2.selectivity()) + " against " + num(p) + " and " + num(lim2)));
      oh::Workload& w = r.workload;
      w.duration = (tau + run) * a("t_unit");  // the delayed protocol, the longer of the two
      w.samples_in = 1, w.bits_in = 1;         // the history: together or delayed
      w.samples_out = 1, w.bits_out = 1;       // the product read: catalyst or trap
      w.memory_bits = 1;
      w.digital_operations = 1;  // storing one bit
      w.digital_memory_bits = 1;
      w.source = "molecular.assembly-history";
      r.limits = {"the engine's constants, not a measured system", "well mixed; additions instantaneous; no reverse reactions",
                  "the monomers' free energy is not computed: the core is the profile's or missing"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the vibrational heat router -----------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "molecular.vibrational";
    e.family = "molecular", e.substrate = "a protein's vibrational network", e.title = "A protein routes heat to its catalytic site or a decoy";
    e.header = "substrates/molecular/include/physical_computing/molecular/vibrational.hpp";
    e.model = "six residues, pinned and coupled by springs, each damped into its own Langevin bath; heat currents by Caroli's transmission and by the Lyapunov equation (the manuscripts' engine CC5)";
    e.about = "Heat put in at residue 0 reaches the catalytic site 4 or the decoy 5 according to whether a ligand is bound: the "
              "bound state stiffens the path to the catalytic site and softens the one to the decoy. The ligand routes the heat.";
    e.sources = {"the chemistry-computing manuscripts, engine CC5", "Dhar 2008, Advances in Physics 57, 457", "Leitner 2008, Annual Review of Physical Chemistry 59, 233"};
    e.task = "a router: one bit (ligand bound) chooses where the heat goes";
    e.profile = "molecular.vibrational";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"pinning", "on-site stiffness", "m ω_u²", 0.6, 0.3, 1.2, false, false, ""},
        {"contact", "damping at sites 0, 4, 5", "m ω_u", 0.45, 0.15, 0.9, false, false, "the input, catalytic and decoy baths"},
        {"internal", "damping at sites 1, 2, 3", "m ω_u", 0.05, 0.0, 0.2, false, false, "the residues' own baths, which take part of the heat"},
        {"omega_unit", "frequency unit ω_u", "rad/s", 1e13, 1e11, 1e14, false, true, "declared: the angular frequency the model's unit stands for"},
        {"delta_t", "input excess temperature ΔT", "K", 10, 1, 50, false, false, ""},
        {"read_time", "reading time", "s", 1e-9, 1e-12, 1e-6, false, true, "declared: how long the heat is routed per reading"},
        {"temperature", "bath temperature", "K", 300, 250, 350, false, false, ""},
    };
    e.run = [](const Args& a) {
      auto make = [&](bool bound) {
        mo::VibrationalNetwork v;
        v.bound = bound, v.pinning = a("pinning");
        v.damping = {a("contact"), a("internal"), a("internal"), a("internal"), a("contact"), a("contact")};
        return v;
      };
      const auto apo = make(false), holo = make(true);
      const double a0 = apo.conductance(0, 4), d0 = apo.conductance(0, 5), a1 = holo.conductance(0, 4), d1 = holo.conductance(0, 5);
      const double r0 = a0 / d0, r1 = a1 / d1, contrast = r1 / r0;
      const auto J0 = apo.heat_into_baths({1, 0, 0, 0, 0, 0}), J1 = holo.heat_into_baths({1, 0, 0, 0, 0, 0});
      bool second = J0[0] < 0 && J1[0] < 0;
      for (std::size_t b = 1; b < 6; b++) second = second && J0[b] >= 0 && J1[b] >= 0;
      double total0 = 0, total1 = 0;
      for (std::size_t b = 0; b < 6; b++) total0 += J0[b], total1 += J1[b];
      const double agree = std::max({std::fabs(J0[4] / a0 - 1), std::fabs(J0[5] / d0 - 1), std::fabs(J1[4] / a1 - 1), std::fabs(J1[5] / d1 - 1)});
      std::vector<double> ws, t04a, t05a, t04h, t05h;
      for (int k = 1; k <= 300; k++) {
        const double om = 4.5 * k / 300.0;
        ws.push_back(om), t04a.push_back(apo.transmission(0, 4, om)), t05a.push_back(apo.transmission(0, 5, om));
        t04h.push_back(holo.transmission(0, 4, om)), t05h.push_back(holo.transmission(0, 5, om));
      }
      const double kB = physis::units::si::boltzmann, hbar = physis::units::si::planck / (2 * std::numbers::pi);
      const double scale = kB * a("delta_t") * a("omega_unit");  // W per model unit of heat current at k_B ΔT
      const double heat0 = -J0[0] * scale, heat1 = -J1[0] * scale;
      const double quantum = hbar * 3.0 * a("omega_unit") / (kB * a("temperature"));  // ħω/k_BT at ω = 3 ω_u, near the network's highest mode
      Result r;
      r.summary = "Bound, the network sends " + round_to(r1, 0.01) + " times as much heat to the catalytic site as to the decoy; free, " + round_to(r0, 1e-3) +
                  " times: a contrast of " + round_to(contrast, 0.1) + ".";
      r.values = {value("apo_ratio", "catalytic over decoy, ligand free", r0), value("holo_ratio", "catalytic over decoy, ligand bound", r1),
                  value("contrast", "holo ratio over apo ratio", contrast), value("kappa_active_holo", "conductance to the catalytic site, bound", a1, "k_B ω_u"),
                  value("kappa_decoy_apo", "conductance to the decoy, free", d0, "k_B ω_u"), value("heat_in", "heat put in, bound", heat1, "W"),
                  value("quantum", "ħω/k_BT at 3ω_u (the classical limit needs ≪ 1)", quantum)};
      Series ts = series("transmission", "Caroli's transmission from the input to the catalytic site and the decoy", "ω", "ω_u", ws, "𝒯", "",
                         {"to catalytic, free", "to decoy, free", "to catalytic, bound", "to decoy, bound"}, {t04a, t05a, t04h, t05h});
      ts.log_y = true;
      r.series.push_back(ts);
      r.series.push_back(bars("baths", "the heat into each bath, input at k_B T = 1", "input 0 · 1 · 2 · 3 · catalytic 4 · decoy 5", "heat current", "k_B ω_u",
                              {"free", "bound"}, {{J0[0], J0[1], J0[2], J0[3], J0[4], J0[5]}, {J1[0], J1[1], J1[2], J1[3], J1[4], J1[5]}}));
      r.claims.push_back(claim("cc5.router", "Free, the heat goes to the decoy (ratio < 0.25); bound, to the catalytic site (ratio > 5); a contrast above 40",
                               "the chemistry-computing manuscripts, engine CC5", r0 < 0.25 && r1 > 5 && contrast > 40,
                               "free " + num(r0) + ", bound " + num(r1) + ", contrast " + num(contrast)));
      r.claims.push_back(claim("cc5.routes", "Caroli's transmission and the Lyapunov equation give the same currents, and the heat into all baths sums to zero",
                               "Dhar 2008", agree < 1e-6 && std::fabs(total0) < 1e-12 && std::fabs(total1) < 1e-12,
                               "largest relative difference " + num(agree) + "; sums " + num(total0) + " and " + num(total1)));
      r.claims.push_back(claim("cc5.second-law", "Heat leaves the hot bath and enters every cold one", "the second law", second,
                               "into the input bath " + num(J0[0]) + " (free), " + num(J1[0]) + " (bound)"));
      oh::Workload& w = r.workload;
      w.duration = 2 * a("read_time");                    // both states read once each
      w.core_energy = (heat0 + heat1) * a("read_time");  // the heat put in at the input over each reading
      w.samples_in = 2, w.bits_in = 2;                   // the ligand's state and the input's heat, once per state
      w.samples_out = 4, w.bits_out = 2;                 // the heat at the two sites, once per state; which site wins, one bit each
      w.memory_bits = 2;
      w.digital_operations = 2;  // one selection per state
      w.digital_memory_bits = 2;
      w.source = "molecular.vibrational";
      r.limits = {"harmonic; classical baths (k_BT ≫ ħω): see the quantum value", "the engine's stiffnesses and damping, not a measured protein",
                  "the frequency unit and reading time are declared; the heat put in is the core, the heating of the input site is not booked"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
