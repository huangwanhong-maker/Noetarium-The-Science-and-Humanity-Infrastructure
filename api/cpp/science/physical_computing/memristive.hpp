// The memristive family's experiments (substrates/memristive/; ADR 0223), after the photonics adapter.
//
//   memristive.hp-memristor        Strukov's TiO₂ memristor swept by a sinusoidal current: its pinched loop and the
//                                  collapse of its lobes with frequency against (2/3) k I₀³/ω; one programming sweep.
//   memristive.bounded-memristor   the monograph's bounded law (ch. 38, EC6) in its periodic state: the lobe and net
//                                  areas against its closed forms, and EC6's own case; one cycle.
//   memristive.crossbar            a tile of memristors computing a matrix–vector product through its wires, with
//                                  spread, drift and an ADC; the IR drop against the monograph's bounds; one product.
//   memristive.ionic-channel       a charged conical nanochannel driven at seven frequencies: where its memory peaks,
//                                  whether its loop is pinched, how fast its salt relaxes; one read of its state.
//   memristive.mott-oscillator     a VO₂ relaxation oscillator: its period and power against ch. 37's table, its
//                                  sensitivity to the ambient, two coupled; one period of the clock.
//
// The adapter computes nothing of its own: the runs are the domain's, the floors physis's. Where the domain gives no
// reader of a loop's area, the adapter integrates the run's own samples by Simpson's or the trapezoidal rule, as the
// family's checks do.
#pragma once

#include "experiment.hpp"

#include <physical_computing/memristive/crossbar.hpp>
#include <physical_computing/memristive/ionic_memristor.hpp>
#include <physical_computing/memristive/memristor.hpp>
#include <physical_computing/memristive/mott_oscillator.hpp>

#include <calx/random/stream.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace memristive_detail {

inline std::string fixed(double x, int digits = 4) {
  const double s = std::pow(10.0, digits);
  return Json::number_text(std::round(x * s) / s);
}

// Simpson's weights over n + 1 samples (n even).
inline double simpson(const std::vector<double>& f, double h, std::size_t from, std::size_t to) {
  double s = 0;
  for (std::size_t k = from; k <= to; k++) s += ((k == from || k == to) ? 1.0 : ((k - from) % 2 ? 4.0 : 2.0)) * f[k];
  return s * h / 3;
}

// The bounded law's periodic state: g V V̇ over one period after `settle` periods (the check's procedure), and V, I.
struct BoundedLoop {
  double lobe = 0, net = 0;
  std::vector<double> v, i;
};

inline BoundedLoop bounded_loop(const ::physical_computing::memristive::BoundedMemristor& b, double v0, double omega, int settle, std::size_t n) {
  const double T = 2 * std::numbers::pi / omega, h = T / static_cast<double>(n);
  auto v = [&](double t) { return v0 * std::sin(omega * t); };
  double g = b.g_rest, t = 0;
  for (int c = 0; c < settle; c++)
    for (std::size_t s = 0; s < n; s++) g = b.step(g, v, t, h), t += h;
  BoundedLoop out;
  std::vector<double> f(n + 1);
  for (std::size_t s = 0; s <= n; s++) {
    f[s] = g * v(t) * v0 * omega * std::cos(omega * t);
    out.v.push_back(v(t)), out.i.push_back(g * v(t));
    if (s < n) g = b.step(g, v, t, h), t += h;
  }
  out.net = simpson(f, h, 0, n), out.lobe = simpson(f, h, 0, n / 2);
  return out;
}

// The ionic channel driven by V₀ sin ωt from equilibrium for three diffusion times (at least two periods), the last
// period read (the check's procedure).
struct IonicLoop {
  double lobes = 0, peak = 0, residual = 0;
  std::vector<double> v, i;
};

inline IonicLoop ionic_sweep(::physical_computing::memristive::ConicalChannel& ch, double v0, double omega_tau, bool keep) {
  const double tau = ch.kamsma_time(), w = omega_tau / tau, T = 2 * std::numbers::pi / w;
  ch.reset(0);
  const std::size_t n = std::max<std::size_t>(200, static_cast<std::size_t>(std::ceil(T / (tau / 20))));
  const std::size_t n_even = n + (n % 2);
  const double dt = T / static_cast<double>(n_even);
  const std::size_t periods = std::max<std::size_t>(2, static_cast<std::size_t>(std::ceil(3 * ch.diffusion_time() / T)) + 1);
  IonicLoop out;
  double half[2] = {0, 0}, i_prev = 0, v_prev = 0;
  for (std::size_t per = 0; per < periods; per++)
    for (std::size_t k = 0; k < n_even; k++) {
      const double v = v0 * std::sin(w * dt * static_cast<double>(per * n_even + k + 1));
      ch.step(v, dt);
      const double i = ch.current(v);
      if (per + 1 == periods) {
        half[k < n_even / 2] += 0.5 * (i + i_prev) * (v - v_prev), out.peak = std::max(out.peak, std::abs(i));
        if (keep) out.v.push_back(v), out.i.push_back(i);
      }
      i_prev = i, v_prev = v;
    }
  out.lobes = std::abs(half[0]) + std::abs(half[1]);
  out.residual = std::abs(ch.current(0.0));
  return out;
}

// x to `digits` significant figures, for the words of a summary or a claim.
inline std::string sig(double x, int digits = 4) {
  char b[32];
  std::snprintf(b, sizeof b, "%.*g", digits, x);
  return b;
}

}  // namespace memristive_detail

inline void add_memristive(Catalogue& c) {
  namespace mr = ::physical_computing::memristive;
  using memristive_detail::fixed;
  using memristive_detail::sig;
  using memristive_detail::simpson;

  // ---- the HP memristor -------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "memristive.hp-memristor";
    e.family = "memristive", e.substrate = "TiO₂ memristor (HP)", e.title = "A memristor's pinched loop";
    e.header = "substrates/memristive/include/physical_computing/memristive/memristor.hpp";
    e.model = "Strukov et al.'s linear dopant drift (2008), M(w) = R_on w/D + R_off (1 − w/D), with Joglekar and Wolf's window, by RK4";
    e.about = "A current I₀ sin ωt sweeps the film for half a period, from w/D = w₀; the voltage against the current traces a "
              "loop pinched at the origin. Without a window each lobe encloses (2/3) k I₀³/ω, so the loop collapses as the "
              "frequency rises; the run is repeated at ten times the frequency.";
    e.sources = {"Strukov et al. 2008, Nature 453, 80", "Joglekar and Wolf 2009, Eur. J. Phys. 30, 661", "Huang 2026, ch. 38"};
    e.task = "a programming sweep of one cell";
    e.profile = "memristive.hp-memristor";
    e.rule = "none";
    e.params = {
        {"current", "current amplitude I₀", "A", 1e-4, 1e-6, 1e-3, false, true, ""},
        {"frequency", "frequency", "Hz", 1, 0.1, 100, false, true, ""},
        {"w0", "initial state w₀/D", "", 0.1, 0.05, 0.9, false, false, ""},
        {"window", "window exponent p (0: none)", "", 0, 0, 4, true, false, "Joglekar and Wolf's f(x) = 1 − (2x − 1)^{2p}"},
        {"steps", "steps per half period", "", 20000, 2000, 50000, true, false, "even"},
    };
    e.run = [](const Args& a) {
      mr::HPParameters hp;
      hp.window = static_cast<int>(a.count("window"));
      const double I0 = a("current"), om = 2 * std::numbers::pi * a("frequency");
      std::size_t n = a.count("steps");
      n += n % 2;
      struct Sweep {
        double lobe = 0, energy = 0, m_end = 0;
        bool left = false;
        std::vector<double> i, v;
      };
      auto sweep = [&](double omega, bool keep) {
        mr::HPMemristor m(hp, a("w0"));
        const double T = std::numbers::pi / omega, h = T / static_cast<double>(n);
        auto cur = [&](double t) { return I0 * std::sin(omega * t); };
        std::vector<double> lobe_f(n + 1), power(n + 1);
        Sweep s;
        for (std::size_t k = 0; k <= n; k++) {
          if (k > 0) m.step(cur, static_cast<double>(k - 1) * h, h, true);
          const double t = static_cast<double>(k) * h, i = cur(t), v = m.memristance() * i;
          lobe_f[k] = v * I0 * omega * std::cos(omega * t), power[k] = v * i;
          if (keep) s.i.push_back(i), s.v.push_back(v);
        }
        s.lobe = std::fabs(simpson(lobe_f, h, 0, n)), s.energy = simpson(power, h, 0, n), s.m_end = m.memristance(), s.left = m.left_film();
        return s;
      };
      const auto one = sweep(om, true), ten = sweep(10 * om, false);
      const mr::HPMemristor ref(hp, a("w0"));
      const double k = ref.charge_slope(), closed = 2.0 / 3.0 * k * I0 * I0 * I0 / om;

      Result r;
      r.summary = "One sweep moves the memristance from " + sig(ref.memristance()) + " Ω to " + sig(one.m_end) + " Ω; the lobe shrinks " +
                  fixed(one.lobe / ten.lobe, 3) + " times at ten times the frequency.";
      r.values = {value("k", "charge slope k", k, "Ω/C"), value("lobe", "lobe area at ω", one.lobe, "W"), value("closed", "(2/3) k I₀³/ω", closed, "W"),
                  value("lobe10", "lobe area at 10ω", ten.lobe, "W"), value("m_end", "memristance after the sweep", one.m_end, "Ω"),
                  value("energy", "energy dissipated in the sweep", one.energy, "J", "∫ v i dt over the run's samples")};
      // the loop as the closed sweep and its return (the half-period's run, mirrored through the origin as the current reverses)
      std::vector<double> vi(one.i), vv(one.v);
      for (std::size_t q = 0; q < one.i.size(); q++) vi.push_back(-one.i[q]), vv.push_back(-one.v[q]);
      Series loop = series("loop", "voltage against current over the sweep (and its reflection through the origin)", "current", "A", vi, "voltage", "V", {"v"}, {vv});
      loop.kind = "points";
      r.series.push_back(loop);
      Series bars;
      bars.id = "collapse", bars.title = "lobe area at ω and at 10ω", bars.kind = "bars";
      bars.x = {0, 1}, bars.names = {"lobe area (W)"}, bars.ys = {{one.lobe, ten.lobe}};
      bars.x_label = "ω · 10ω", bars.y_label = "W";
      r.series.push_back(bars);
      if (hp.window == 0 && !one.left)
        r.claims.push_back(claim("strukov.lobe", "Each lobe of the pinched loop encloses (2/3) k I₀³/ω, so it collapses as the frequency rises (within 10⁻⁴)",
                                 "Strukov et al. 2008", std::fabs(one.lobe / closed - 1) < 1e-4 && std::fabs(ten.lobe / (closed / 10) - 1) < 1e-4,
                                 "at ω " + sig(one.lobe) + " W against " + sig(closed) + "; at 10ω " + sig(ten.lobe) + " W"));
      else
        r.claims.push_back(undecided("strukov.lobe", "Each lobe of the pinched loop encloses (2/3) k I₀³/ω", "Strukov et al. 2008",
                                     one.left ? "the state reached the film's edge, where the closed form no longer applies" : "the closed form holds without a window"));
      oh::Workload& w = r.workload;
      w.duration = std::numbers::pi / om;
      w.samples_in = 1, w.bits_in = 8;    // the sweep's amplitude set
      w.samples_out = 1, w.bits_out = 8;  // the memristance read after it
      w.core_energy = one.energy;         // the Joule heat of the sweep; the source's losses by the profile's core_efficiency
      w.memory_bits = 16;
      // a phenomenon: no digital machine computes the same result
      w.source = "memristive.hp-memristor";
      r.limits = {"linear dopant drift, one state variable, no temperature, no variability"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the monograph's bounded law --------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "memristive.bounded-memristor";
    e.family = "memristive", e.substrate = "bounded memristor (the monograph's law)", e.title = "The monograph's bounded memristor in its periodic state";
    e.header = "substrates/memristive/include/physical_computing/memristive/memristor.hpp";
    e.model = "ġ = αV(g_max − g)(g − g_min) − β(g − g₀), I = gV (Huang 2026, ch. 38, EC6), by RK4 at 4000 steps a period";
    e.about = "The law is driven by V₀ sin ωt until its periodic state and one period is read: the area of the positive lobe "
              "and the net area of the loop, against the monograph's leading-order forms in the small parameter "
              "ε = αV₀(g_max − g_min)/√(ω² + β²). EC6's own case is V₀ = 0.8, ω = 2π, read on the second cycle.";
    e.sources = {"Huang 2026, ch. 38 (EC6)"};
    e.task = "one cycle of the law";
    e.profile = "memristive.bounded-memristor";
    e.rule = "none";
    e.params = {
        {"v0", "amplitude V₀", "", 0.8, 0.001, 1.0, false, true, "in the law's units"},
        {"omega", "angular frequency ω", "1/time unit", 2 * std::numbers::pi, 0.05, 20, false, true, "β = 0.35"},
        {"settle", "periods before the one read", "", 1, 1, 20, true, false, "EC6 reads the second cycle"},
        {"time_unit", "time unit", "s", 1, 1e-9, 1, false, true, "declared: the law is dimensionless"},
    };
    e.run = [](const Args& a) {
      const mr::BoundedMemristor bm;
      const double v0 = a("v0"), om = a("omega");
      const int settle = static_cast<int>(a.count("settle"));
      const auto loop = memristive_detail::bounded_loop(bm, v0, om, settle, 4000);
      const double eps = bm.gain * v0 * (bm.g_max - bm.g_min) / std::hypot(om, bm.relaxation);
      const double cl = bm.claimed_lobe_area(v0, om), cn = bm.claimed_net_area(v0, om);
      const bool ec6 = std::fabs(v0 - 0.8) < 1e-12 && std::fabs(om - 2 * std::numbers::pi) < 1e-12 && settle == 1;

      Result r;
      r.summary = "ε = " + fixed(eps, 3) + ": the lobe is " + fixed(std::fabs(loop.lobe) / cl, 3) + " of the monograph's form and the net area " +
                  fixed(std::fabs(loop.net) / cn, 3) + " of its.";
      r.values = {value("epsilon", "small parameter ε", eps), value("lobe", "lobe area", std::fabs(loop.lobe)), value("claimed_lobe", "the monograph's lobe area", cl),
                  value("net", "net area of the loop", std::fabs(loop.net)), value("claimed_net", "the monograph's net area", cn)};
      Series s = series("loop", "the current against the voltage over the period read", "V", "", loop.v, "I = gV", "", {"I"}, {loop.i});
      s.kind = "points";
      r.series.push_back(s);
      if (eps < 0.3) {
        r.claims.push_back(claim("ch38.lobe", "A lobe encloses (2/3) α W₀ V₀³ ω/(ω² + β²) to leading order (within 10 ε²)", "Huang 2026, ch. 38",
                                 std::fabs(std::fabs(loop.lobe) / cl - 1) <= 10 * eps * eps, "ratio " + fixed(std::fabs(loop.lobe) / cl, 5) + " at ε = " + fixed(eps, 4)));
        r.claims.push_back(claim("ch38.net", "The net area is 3π α² W₀ |g_max + g_min − 2g₀| V₀⁴ β ω/(4(ω² + β²)(4ω² + β²)) to leading order (within 10 ε²)",
                                 "Huang 2026, ch. 38", std::fabs(std::fabs(loop.net) / cn - 1) <= 10 * eps * eps, "ratio " + fixed(std::fabs(loop.net) / cn, 5) + " at ε = " + fixed(eps, 4)));
      } else {
        r.claims.push_back(undecided("ch38.lobe", "A lobe encloses (2/3) α W₀ V₀³ ω/(ω² + β²) to leading order", "Huang 2026, ch. 38",
                                     "ε = " + fixed(eps, 3) + " lies outside the small-signal regime where the form is derived; ratio " + fixed(std::fabs(loop.lobe) / cl, 3)));
      }
      if (ec6)
        r.claims.push_back(claim("ec6.net", "EC6's case V₀ = 0.8, ω = 2π has a net area of 0.002731 on its second cycle (within 1 %)", "Huang 2026, ch. 38, EC6",
                                 std::fabs(std::fabs(loop.net) / 0.002731 - 1) < 0.01, "RK4 gives " + fixed(std::fabs(loop.net), 6) + "; EC6 reports 0.002731 by Euler's method"));
      oh::Workload& w = r.workload;
      w.duration = 2 * std::numbers::pi / om * a("time_unit");
      // the law's conductance and voltage carry no units: the energy of a cycle is not known
      w.source = "memristive.bounded-memristor";
      r.limits = {"a dimensionless law: no energy can be booked at its core", "one state variable; no noise"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the crossbar -----------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "memristive.crossbar";
    e.family = "memristive", e.substrate = "memristor crossbar", e.title = "A crossbar multiplies a matrix by a vector";
    e.header = "substrates/memristive/include/physical_computing/memristive/crossbar.hpp";
    e.model = "The tile as a resistor network with a wire segment between crosspoints, solved exactly by physis's Kirchhoff solver (Huang 2026, ch. 38's crossbar operator), with lognormal spread, power-law drift and a b-bit ADC";
    e.about = "A random N × N tile of conductances is read by random signed row voltages. The wires' drop makes the column "
              "currents depart from Gᵀ V; spread and drift move the cells, and the ADC quantises the result. The wires' error "
              "is held to the monograph's bounds.";
    e.sources = {"Huang 2026, ch. 38 and 39", "Ielmini and Wong 2018, Nat. Electron. 1, 333"};
    e.task = "a matrix–vector product";
    e.profile = "memristive.crossbar";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";  // the error is systematic for a given tile
    e.params = {
        {"n", "tile N × N", "", 8, 4, 64, true, false, ""},
        {"wire", "wire segment r_w", "Ω", 1.5, 0.0, 10, false, false, "ch. 39's design 1.5 Ω"},
        {"dual", "dual-sided drive (0/1)", "", 0, 0, 1, true, false, ""},
        {"spread", "cycle-to-cycle spread σ", "", 0.0, 0.0, 0.3, false, false, "ln G ← ln G + σ Z"},
        {"drift_time", "time since programming", "s", 1, 1, 1e8, false, true, "drift from t₀ = 1 s"},
        {"nu", "drift exponent ν", "", 0.02, 0.0, 0.1, false, false, "ch. 39's 0.02"},
        {"adc_bits", "ADC bits", "bit", 8, 4, 12, true, false, ""},
        {"seed", "seed", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      mr::CrossbarParameters p;
      p.rows = p.columns = a.count("n"), p.wire_resistance = a("wire"), p.dual_sided = a.count("dual") == 1;
      const std::size_t n = p.rows;
      const std::uint64_t seed = a.count("seed");
      calx::random::Stream rng(seed, 0x78626172, 0, 0);
      mr::Crossbar tile(p);
      for (std::size_t i = 0; i < n; i++)
        for (std::size_t j = 0; j < n; j++) tile.program(i, j, rng.uniform(p.g_min, p.g_max));
      std::vector<double> v(n);
      for (auto& x : v) x = rng.uniform(-0.2, 0.2);
      const auto ideal = tile.ideal(v);
      const double wire_error = p.wire_resistance > 0 ? tile.ir_error(v) : 0.0;
      mr::Crossbar aged = tile;
      if (a("spread") > 0) aged.spread(a("spread"), rng);
      if (a("drift_time") > 1) aged.drift(a("drift_time"), 1, a("nu"), 0, rng);
      const auto read = aged.solve(v);
      mr::Adc adc;
      adc.bits = static_cast<int>(a.count("adc_bits")), adc.full_scale = static_cast<double>(n) * p.g_max * 0.2;
      double err = 0, scale = 0;
      std::vector<double> col, yi, yr;
      for (std::size_t j = 0; j < n; j++) {
        const double q = adc.quantise(read.currents[j]);
        err = std::max(err, std::abs(q - ideal[j])), scale = std::max(scale, std::abs(ideal[j]));
        col.push_back(static_cast<double>(j)), yi.push_back(ideal[j]), yr.push_back(q);
      }
      const double rel = scale > 0 ? err / scale : 0.0;
      const double eta = static_cast<double>(n * n) * p.wire_resistance * p.g_max;
      const double single_bound = mr::Crossbar::monograph_single_bound(n, eta) * p.wire_resistance * p.g_max;
      const double coef_dual = mr::Crossbar::ir_coefficient(n, n, true), bound_dual = mr::Crossbar::monograph_dual_bound(n);
      const double loss = 1 - mr::drift_factor(1e7, 1, 0.02);

      Result r;
      r.summary = "The product's worst column departs from Gᵀ V by " + fixed(100 * rel, 3) + " % of the largest column; the wires alone account for " +
                  fixed(100 * wire_error, 3) + " % of the operator's norm.";
      r.values = {value("error", "worst column error, relative", rel), value("wire_error", "wires' error ‖I − GᵀV‖∞/(‖G‖∞‖V‖∞)", wire_error),
                  value("eta", "stiffness η = N² r_w g_max", eta), value("power", "power dissipated in the read", read.power, "W"),
                  value("energy", "energy of one read", read.power * p.read_time, "J", "over the 20 ns window (ch. 38, EC6)"),
                  value("lsb", "ADC step", adc.lsb(), "A")};
      Series s = series("columns", "column currents: the ideal product and the tile's, read through the ADC", "column", "", col, "current", "A", {"Gᵀ V", "read"}, {yi, yr});
      s.kind = "points";
      r.series.push_back(s);
      Field f;
      f.id = "conductances", f.title = "the tile's conductances as read (after spread and drift)", f.unit = "S", f.rows = n, f.cols = n;
      for (std::size_t i = 0; i < n; i++)
        for (std::size_t j = 0; j < n; j++) f.values.push_back(aged.conductance(i, j));
      r.fields.push_back(f);
      if (!p.dual_sided && p.wire_resistance > 0)
        r.claims.push_back(claim("ch38.single-bound", "The wires' error of a single-sided tile lies within N(N + 1)/(1 − η) r_w g_max", "Huang 2026, ch. 38 (its perturbation bound)",
                                 wire_error <= single_bound, sig(wire_error) + " against the bound " + sig(single_bound)));
      r.claims.push_back(claim("ch38.dual-bound", "Driving both ends bounds the first-order coefficient by N²/4", "Huang 2026, ch. 38",
                               coef_dual <= bound_dual, "the exact coefficient at N = " + std::to_string(n) + " is " + sig(coef_dual) + " against N²/4 = " + sig(bound_dual)));
      r.claims.push_back(claim("ch39.drift", "Drift at ν = 0.02 loses 27.6 % of the conductance over 10⁷ s (within 0.05 %)", "Huang 2026, ch. 39",
                               std::fabs(loss - 0.276) < 5e-4, "(t/t₀)^−ν gives a loss of " + fixed(100 * loss, 3) + " %"));
      oh::Workload& w = r.workload;
      w.duration = p.read_time;
      const double bits = static_cast<double>(a.count("adc_bits"));
      w.samples_in = static_cast<double>(n), w.bits_in = bits * static_cast<double>(n);    // a DAC per row
      w.samples_out = static_cast<double>(n), w.bits_out = bits * static_cast<double>(n);  // an ADC per column
      w.core_energy = read.power * p.read_time;  // the cells' and wires' dissipation over the read; the drivers' losses by core_efficiency
      w.memory_bits = 2 * bits * static_cast<double>(n);  // the activations in and out
      // a digital machine: N² multiply–accumulates of 8-bit operands, the weights read once and the activations in and out
      w.digital_operations = 2.0 * static_cast<double>(n * n);
      w.digital_memory_bits = 8.0 * static_cast<double>(n * n + 2 * n);
      w.source = "memristive.crossbar, seed " + std::to_string(seed);
      r.limits = {"cells as fixed conductances: no read disturb, no nonlinearity in V, no selector",
                  "writing the weights is booked by the profile's calibration, not by this run"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the ionic channel ------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "memristive.ionic-channel";
    e.family = "memristive", e.substrate = "conical nanofluidic channel", e.title = "A charged cone of water remembers";
    e.header = "substrates/memristive/include/physical_computing/memristive/ionic_memristor.hpp";
    e.model = "The Teorell–Meyer–Sievers cone: salt accumulating and depleting along a charged conical channel, finite volumes stepped by the linearly implicit Euler method (Kamsma et al. 2023)";
    e.about = "The channel is driven by V₀ sin ωt at seven frequencies about its diffusion time τ = L²/(12D), and the "
              "lobes of its current–voltage loop measured on the last period; at V = 0 the current is read while the salt is "
              "still polarised. Reading the channel's state to b bits against its Johnson noise sets the result's cost.";
    e.sources = {"Huang 2026, ch. 38", "Kamsma et al. 2023, Phys. Rev. Lett. 130, 268401"};
    e.task = "a read of the channel's state to b bits";
    e.profile = "memristive.ionic-channel";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"v0", "amplitude V₀", "V", 0.5, 0.05, 1.0, false, false, ""},
        {"length", "length L", "µm", 10, 2, 30, false, false, ""},
        {"tip", "tip radius", "nm", 50, 10, 150, false, false, "the base is 200 nm"},
        {"charge", "surface charge Σ", "C/m²", -0.02, -0.1, -0.002, false, false, ""},
        {"cells", "finite volumes", "", 100, 50, 300, true, false, ""},
        {"bits", "bits read", "bit", 6, 2, 10, true, false, "against the pore's Johnson noise"},
        {"read_voltage", "read voltage", "V", 0.2, 0.05, 0.5, false, false, ""},
    };
    e.run = [](const Args& a) {
      mr::ConicalChannelParameters p;
      p.length = a("length") * 1e-6, p.tip_radius = a("tip") * 1e-9, p.surface_charge = a("charge"), p.cells = a.count("cells");
      mr::ConicalChannel ch(p);
      ch.relax(0.0, ch.kamsma_time() / 2, 1e-14);
      const double floor = std::abs(ch.current(0.0));
      const double scan[] = {0.01, 0.1, 0.5, 1.0, 2.0, 10.0, 100.0};
      std::vector<double> xs, ys;
      double best = 0, best_wt = 0, low = 0, high = 0;
      memristive_detail::IonicLoop one;
      for (double wt : scan) {
        auto l = memristive_detail::ionic_sweep(ch, a("v0"), wt, wt == 1.0);
        const double norm = l.peak > 0 ? l.lobes / (l.peak * a("v0")) : 0.0;
        xs.push_back(wt), ys.push_back(norm);
        if (norm > best) best = norm, best_wt = wt;
        if (wt == 0.01) low = norm;
        if (wt == 100.0) high = norm;
        if (wt == 1.0) one = std::move(l);
      }
      // the salt's slowest relaxation, from a polarised state (the check's procedure)
      mr::ConicalChannel ref(p);
      ref.relax(0.0, ref.kamsma_time() / 2, 1e-14);
      const double m_eq = ref.mean_salt();
      mr::ConicalChannel rel(p);
      rel.relax(-0.5, rel.kamsma_time() / 2, 1e-12);
      const double tau = rel.kamsma_time(), dt = tau / 400;
      rel.hold(0, 6 * tau, dt);
      const double d1 = rel.mean_salt() - m_eq;
      rel.hold(0, 2 * tau, dt);
      const double rate = std::log(d1 / (rel.mean_salt() - m_eq)) / (2 * tau);
      const double c_relax = 12 * rate * tau;  // the relaxation as L²/(c D)
      // the read: Johnson noise over the window against the quantisation of b bits (ch. 38's precision bound, η_per = 1)
      const double g = ref.equilibrium_conductance(), kt = physis::units::si::boltzmann * p.temperature, vr = a("read_voltage");
      const double bits = a("bits"), t_read = 24 * kt * std::pow(4.0, bits) / (g * vr * vr);

      Result r;
      r.summary = "The memory peaks at ω τ = " + fixed(best_wt, 2) + "; at V = 0 the polarised cone still carries " + fixed(one.peak > 0 ? one.residual / one.peak : 0, 5) +
                  " of its peak current; the salt relaxes as L²/(" + fixed(c_relax, 2) + " D).";
      r.values = {value("tau", "diffusion time L²/(12D)", ch.kamsma_time(), "s"), value("best", "ω τ of the largest loop", best_wt),
                  value("residual", "current at V = 0 over the peak (ω τ = 1)", one.peak > 0 ? one.residual / one.peak : 0.0),
                  value("floor", "the grid's floor at equilibrium", floor, "A"), value("c_relax", "the salt's relaxation as L²/(c D): c", c_relax),
                  value("conductance", "equilibrium conductance", g, "S"), value("t_read", "time to read b bits", t_read, "s"),
                  value("e_read", "energy of the read", g * vr * vr * t_read, "J", "24 k_B T 4^b, whatever the conductance")};
      Series s = series("memory", "the loop's lobes (over I_peak V₀) against the drive's frequency", "ω τ", "", xs, "lobes", "", {"lobes"}, {ys});
      s.log_x = true;
      r.series.push_back(s);
      Series l = series("loop", "the current against the voltage at ω τ = 1", "V", "V", one.v, "I", "A", {"I"}, {one.i});
      l.kind = "points";
      r.series.push_back(l);
      r.claims.push_back(claim("ch38.kamsma", "The channel's memory peaks near ω τ_diff = 1, τ_diff = L²/(12D), and collapses far from it", "Huang 2026, ch. 38 (after Kamsma et al.)",
                               best_wt >= 0.5 && best_wt <= 2 && low < best / 10 && high < best / 10,
                               "largest loop at ω τ = " + fixed(best_wt, 2) + "; at 0.01 and 100 the lobes are " + fixed(low / best, 4) + " and " + fixed(high / best, 4) + " of it"));
      r.claims.push_back(claim("ch38.pinch", "With symmetric reservoirs the diffusion current vanishes at V = 0: the loop is pinched", "Huang 2026, ch. 38",
                               !(one.residual > 100 * floor), "at ω τ = 1 the current at V = 0 is " + sig(one.residual) + " A, " +
                                                                  fixed(floor > 0 ? one.residual / floor : 0, 1) + " times the grid's floor"));
      r.claims.push_back(claim("ch38.time", "The channel's memory time is τ_diff = L²/(12D) (within 25 %)", "Huang 2026, ch. 38 (after Kamsma et al.)",
                               std::fabs(c_relax / 12 - 1) < 0.25, "the salt relaxes as L²/(" + fixed(c_relax, 2) + " D); a uniform channel's would be L²/(π² D)"));
      oh::Workload& w = r.workload;
      w.duration = t_read;
      w.samples_out = 1, w.bits_out = bits;  // the state read
      w.core_energy = g * vr * vr * t_read;  // the pore's dissipation over the read
      w.precision = std::pow(2.0, -bits);    // the read's relative precision, for the TUR's floor
      w.memory_bits = bits;
      // a digital memory: one load of b bits
      w.digital_operations = 1;
      w.digital_memory_bits = bits;
      w.source = "memristive.ionic-channel";
      r.limits = {"one pore; the Kamsma mechanism alone: no electro-osmosis, no Bjerrum pairing, no swelling",
                  "the read's cost is the noise-limited bound with an ideal amplifier (η_per = 1)"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the Mott oscillator ----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "memristive.mott-oscillator";
    e.family = "memristive", e.substrate = "VO₂ Mott oscillator", e.title = "A Mott switch turns a supply into a clock";
    e.header = "substrates/memristive/include/physical_computing/memristive/mott_oscillator.hpp";
    e.model = "A VO₂ threshold switch across a capacitor charged through a series resistor (Pearson and Anson's circuit), its thresholds from the quasi-static heat balance, by RK4 with located switching";
    e.about = "The oscillator runs twenty periods; its period and the energy it draws per cycle are read from the run and "
              "set against ch. 37's table. The clock's sensitivity to the ambient follows from the heat balance, and two "
              "oscillators are coupled through a capacitor and through a resistor.";
    e.sources = {"Huang 2026, ch. 37", "Pickett and Williams 2012, Nanotechnology 23, 215202"};
    e.task = "one period of a clock";
    e.profile = "memristive.mott-oscillator";
    e.rule = "none";
    e.params = {
        {"supply", "supply V_s", "V", 2.0, 1.2, 4.0, false, false, ""},
        {"r_series", "series resistor R_s", "Ω", 5e4, 1e4, 2e5, false, true, ""},
        {"capacitance", "capacitor C", "F", 100e-12, 10e-12, 1e-9, false, true, ""},
        {"ambient", "ambient", "°C", 25, 0, 60, false, false, ""},
        {"r_th", "thermal resistance R_th", "K/W", 4e6, 1e6, 1e7, false, true, ""},
        {"c_couple", "coupling capacitor C_c / C", "", 0.2, 0.05, 1.0, false, false, ""},
        {"r_couple", "coupling resistor R_c / R_s", "", 10, 2, 50, false, true, ""},
    };
    e.run = [](const Args& a) {
      mr::MottParameters p;
      p.supply = a("supply"), p.r_series = a("r_series"), p.capacitance = a("capacitance"), p.ambient = a("ambient") + 273.15, p.thermal_resistance = a("r_th");
      const mr::MottOscillator o(p);
      const auto th = o.thresholds();
      Result r;
      oh::Workload& w = r.workload;
      w.source = "memristive.mott-oscillator";
      r.limits = {"two resistances, a lumped temperature, no noise, no spread between devices"};
      if (!o.oscillates(th)) {
        r.summary = "At these values the switch does not oscillate (V∞,on < V_hold < V_th < V∞,off fails).";
        r.values = {value("v_th", "V_th", th.v_th, "V"), value("v_hold", "V_hold", th.v_hold, "V"), value("highest", "highest ambient for a clock", o.highest_ambient() - 273.15, "°C")};
        r.claims.push_back(undecided("ch37.frequency", "A VO₂ oscillator runs at 0.1–10 MHz", "Huang 2026, ch. 37 (table)", "no oscillation at these values"));
        return r;
      }
      const double closed = o.period(th);
      const auto run = o.simulate_threshold(th, 20 * closed, o.time_constant(true) / 100);
      const std::size_t n = run.on_times.size();
      const double period = (run.on_times[n - 1] - run.on_times[1]) / static_cast<double>(n - 2);
      const double cycle = (run.on_energies[n - 1] - run.on_energies[1]) / static_cast<double>(n - 2);
      const double power = cycle / period;
      // sensitivity to the ambient (heat balance, ±0.05 K)
      mr::MottParameters lo = p, hi = p;
      lo.ambient -= 0.05, hi.ambient += 0.05;
      const mr::MottOscillator olo(lo), ohi(hi);
      const double sens = 100 * (std::log(olo.period(olo.thresholds())) - std::log(ohi.period(ohi.thresholds()))) / 0.1;
      // two coupled (the check's procedure)
      auto offset = [&](double cc, double rc) {
        const auto cr = mr::simulate_coupled(p, th, cc, rc, {th.v_hold, th.v_hold + 0.05 * (th.v_th - th.v_hold)}, 200 * closed, o.time_constant(true) / 100);
        const auto na = cr.on_times[0].size(), nb = cr.on_times[1].size();
        if (na < 12 || nb < 1) return -1.0;
        const double cp = (cr.on_times[0][na - 1] - cr.on_times[0][na - 11]) / 10;
        double off = std::fmod(cr.on_times[1][nb - 1] - cr.on_times[0][na - 1], cp) / cp;
        return off < 0 ? off + 1 : off;
      };
      const double anti = offset(a("c_couple") * p.capacitance, 0), in = offset(0, a("r_couple") * p.r_series);
      // the node's voltage over three periods
      std::vector<double> tt, vv;
      {
        double v = th.v_hold, t = 0;
        bool metal = false;
        const double step = closed / 300;
        for (int k = 0; k < 900; k++) {
          const auto seg = o.simulate_threshold(th, step, o.time_constant(true) / 100, v, metal);
          v = seg.end_voltage, metal = seg.end_metallic, t += step;
          tt.push_back(t * 1e6), vv.push_back(v);
        }
      }

      r.summary = "The clock runs at " + sig(1 / period) + " Hz and draws " + sig(power) + " W; its frequency moves by " + fixed(sens, 2) +
                  " % per kelvin.";
      r.values = {value("frequency", "frequency", 1 / period, "Hz"), value("power", "power drawn", power, "W"), value("cycle", "energy per cycle", cycle, "J"),
                  value("closed", "the closed form's period", closed, "s"), value("sensitivity", "frequency change per kelvin", sens, "%/K"),
                  value("highest", "highest ambient for a clock", o.highest_ambient() - 273.15, "°C"),
                  value("anti", "capacitive coupling: offset over the period", anti), value("in", "resistive coupling: offset over the period", in)};
      r.series.push_back(series("node", "the capacitor's voltage over three periods", "t", "µs", tt, "V", "V", {"V"}, {vv}));
      r.claims.push_back(claim("ch37.frequency", "A VO₂ oscillator runs at 0.1–10 MHz", "Huang 2026, ch. 37 (table)", 1 / period >= 1e5 && 1 / period <= 1e7,
                               sig(1 / period) + " Hz"));
      r.claims.push_back(claim("ch37.power", "A VO₂ oscillator draws 2–30 µW", "Huang 2026, ch. 37 (table)", power >= 2e-6 && power <= 30e-6, sig(power) + " W"));
      r.claims.push_back(claim("ch37.ambient", "The clock is acutely sensitive to the ambient temperature (taken as more than 1 % per kelvin)", "Huang 2026, ch. 37",
                               std::fabs(sens) > 1, fixed(sens, 3) + " % per kelvin at " + fixed(a("ambient"), 1) + " °C; the clock stops above " + fixed(o.highest_ambient() - 273.15, 2) + " °C"));
      w.duration = period;
      w.core_energy = cycle;  // the energy drawn from the supply in one cycle; the supply's own losses by core_efficiency
      w.memory_bits = 0;
      // a clock tick has no digital counterpart computing the same result
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
