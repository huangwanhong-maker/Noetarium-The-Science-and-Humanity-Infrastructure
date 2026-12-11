// The thermal family's experiments (substrates/thermal/; ADR 0223), after the photonics adapter.
//
//   thermal.lattice-diode         two Frenkel–Kontorova segments between Langevin baths: the heat current forward and
//                                 reversed, and the harmonic counterpart that cannot rectify (ch. 12, ch. 13)
//   thermal.bulk-diode            two bars of temperature-dependent conductivity in series: rectification, the
//                                 Kirchhoff-transform lemma and the absence of negative differential resistance (ch. 13)
//   thermal.radiative-transistor  a far-field radiative transistor with a switching-emissivity base, its gain measured
//                                 by a gate step, and the monograph's declared EC1 branches tested (ch. 13)
//   thermal.phase-change-cell     a paraffin latch written and erased by the enthalpy method against Neumann (ch. 14)
//   thermal.radiative-switch      a sky-facing VO₂ switch latched by a write pulse and erased (ch. 15, EC1)
//   thermal.heat-waves            a Cattaneo–Vernotte junction of N arms on which pulses meet: the coincidence gate (ch. 14)
//   thermal.heat-packets          a heat conveyor's current against the TUR, the bits a packet leaves resolvable, and
//                                 the wall plug of ch. 17's passive zone (ch. 16, ch. 17)
//   thermal.waste-heat-reservoir  ch. 17's network of twelve nodes with NDTR bridges on NARMA10, beside its linear twin
//                                 and a delay line (tyche::learning)
//
// radiation.hpp is a helper (σ, grey exchange, the switching emissivity) and has no experiment of its own.
// The adapter computes nothing of its own: the runs are the domain's, the readout tyche's, the floors physis's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/thermal/heat_waves.hpp>
#include <physical_computing/thermal/phase_change_cell.hpp>
#include <physical_computing/thermal/radiation.hpp>
#include <physical_computing/thermal/radiative_switch.hpp>
#include <physical_computing/thermal/thermal_bounds.hpp>
#include <physical_computing/thermal/thermal_diode.hpp>
#include <physical_computing/thermal/thermal_transistor.hpp>
#include <physical_computing/thermal/waste_heat_reservoir.hpp>

#include <calx/random/stream.hpp>
#include <physis/continuum/stefan.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace thermal_detail {

// Four significant figures, for summaries and the details of claims (the values keep every digit).
inline std::string text(double x) {
  char b[32];
  std::snprintf(b, sizeof b, "%.4g", x);
  return b;
}

}  // namespace thermal_detail

inline void add_thermal(Catalogue& c) {
  namespace th = ::physical_computing::thermal;
  namespace tl = ::tyche::learning;
  using thermal_detail::text;

  // ---- the lattice diode -------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.lattice-diode";
    e.family = "thermal", e.substrate = "Frenkel–Kontorova lattice diode", e.title = "A lattice carries heat one way";
    e.header = "substrates/thermal/include/physical_computing/thermal/thermal_diode.hpp";
    e.model = "two Frenkel–Kontorova segments joined by a weak bond between Langevin baths (Terraneo, Peyrard and Casati 2002; Li, Wang and Casati 2004), BAOAB on physis's heat chains";
    e.about = "The stiffly pinned segment's bath is hot and the other cold, then the two are exchanged: the current falls when the "
              "phonon bands part. The harmonic counterpart, each potential replaced by its curvature, carries exactly opposite "
              "currents: rectification is the nonlinearity's.";
    e.sources = {"Huang 2026, ch. 12 and 13", "Terraneo, Peyrard and Casati 2002, Phys. Rev. Lett. 88, 094302", "Li, Wang and Casati 2004, Phys. Rev. Lett. 93, 184301"};
    e.task = "a rectified heat current";
    e.profile = e.id;
    e.params = {
        {"hot", "hot bath θ_H", "", 0.3, 0.1, 0.6, false, false, "lattice units (θ = k_B T)"},
        {"cold", "cold bath θ_C", "", 0.05, 0.01, 0.09, false, false, ""},
        {"sites", "sites per segment", "", 16, 4, 32, true, false, ""},
        {"measure", "measuring time", "lattice", 40000, 5000, 80000, false, true, "after a relaxation of 4000"},
        {"energy_unit", "energy unit", "J", 1e-20, 1e-22, 1e-18, false, true, "declared: one lattice energy unit"},
        {"time_unit", "time unit", "s", 1e-13, 1e-15, 1e-10, false, true, "declared: one lattice time unit"},
        {"seed", "seed", "", 11, 0, 1000, true, false, "the forward run's baths; the reverse run's is seed + 1"},
    };
    e.run = [](const Args& a) {
      th::LatticeDiode d;
      d.sites_left = d.sites_right = a.count("sites");
      th::LatticeDiode::Run run;
      run.measure = a("measure");
      const std::uint64_t seed = a.count("seed");
      const double hot = a("hot"), cold = a("cold");
      // the two runs are independent (their own baths and seeds): the reverse one runs on a second thread
      auto reverse = std::async(std::launch::async, [&] { return d.current(cold, hot, seed + 1, run); });
      const auto fwd = d.current(hot, cold, seed, run);
      const auto rev = reverse.get();
      const double hf = d.harmonic_current(hot, cold), hr = d.harmonic_current(cold, hot);
      const double ratio = fwd.flux / std::fabs(rev.flux), pessimistic = (fwd.flux - 4 * fwd.flux_error) / (std::fabs(rev.flux) + 4 * rev.flux_error);
      std::vector<double> site, tf, tr;
      for (std::size_t i = 0; i < fwd.temperature.size() && i < rev.temperature.size(); i++)
        site.push_back(static_cast<double>(i)), tf.push_back(fwd.temperature[i]), tr.push_back(rev.temperature[i]);

      Result r;
      r.summary = "Forward the lattice carries " + text(fwd.flux) + " ± " + text(fwd.flux_error) + ", reversed " + text(rev.flux) + " ± " + text(rev.flux_error) +
                  ": a rectification of " + text(ratio) + ".";
      r.values = {value("forward", "forward current J₊", fwd.flux, "lattice"), value("forward_se", "its standard error", fwd.flux_error, "lattice"),
                  value("reverse", "reverse current J₋", rev.flux, "lattice"), value("reverse_se", "its standard error", rev.flux_error, "lattice"),
                  value("ratio", "rectification J₊/|J₋|", ratio), value("pessimistic", "(J₊ − 4σ₊)/(|J₋| + 4σ₋)", pessimistic),
                  value("harmonic", "harmonic counterpart, forward", hf, "lattice")};
      r.series.push_back(series("profile", "the kinetic temperature along the chain", "site", "", site, "θ", "", {"forward", "reversed"}, {tf, tr}));
      Series bars;
      bars.id = "currents", bars.title = "heat currents forward and reversed", bars.kind = "bars", bars.x = {0, 1, 2, 3}, bars.names = {"current"};
      bars.ys = {{fwd.flux, std::fabs(rev.flux), hf, std::fabs(hr)}};
      bars.x_label = "lattice forward · lattice reversed · harmonic forward · harmonic reversed", bars.y_label = "|J|";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch12.no-go", "A harmonic chain cannot rectify heat, however asymmetric", "Huang 2026, ch. 12", std::fabs((hf + hr) / hf) < 1e-9,
                               "the harmonic counterpart carries " + text(hf) + " forward and " + text(hr) + " reversed"));
      r.claims.push_back(claim("ch13.rectifier", "A junction of two nonlinear lattices rectifies heat (rectification above 2 at the pessimistic ends)", "Huang 2026, ch. 13",
                               pessimistic > 2, "J₊/|J₋| = " + text(ratio) + "; at four standard errors " + text(pessimistic)));
      oh::Workload& w = r.workload;
      w.duration = a("measure") * a("time_unit");
      w.core_energy = std::fabs(fwd.flux) * a("measure") * a("energy_unit");  // the heat carried over the measurement
      w.delivered_power = 0;  // the baths are the environment: nothing else holds the lattice
      w.samples_in = 0, w.samples_out = 0;
      w.digital_operations = -1;  // a diode passes heat; no digital computation stands for it
      w.source = "thermal.lattice-diode, seeds " + std::to_string(seed) + " and " + std::to_string(seed + 1);
      r.limits = {"a one-dimensional classical lattice of 16 + 16 sites in lattice units: the mechanism, not a device",
                  "the account's TUR floor takes one temperature; the lattice has two baths, so no precision is given to it"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the bulk diode ----------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.bulk-diode";
    e.family = "thermal", e.substrate = "bulk thermal rectifier", e.title = "Two bars rectify heat when their conductivities differ in kind";
    e.header = "substrates/thermal/include/physical_computing/thermal/thermal_diode.hpp";
    e.model = "two bars in series with κ(T) = κ₀ (T/T_ref)^p, the steady current by the Kirchhoff potential and Brent's interface temperature (Peyrard 2006; Dames 2009)";
    e.about = "With the end temperatures exchanged, the current changes in size only if the two bars' conductivities depend on "
              "temperature differently: a separable conductivity cannot rectify (the monograph's Kirchhoff-transform lemma), and "
              "no bulk conductor shows negative differential thermal resistance.";
    e.sources = {"Huang 2026, ch. 13", "Peyrard 2006, Europhys. Lett. 76, 49", "Dames 2009, J. Heat Transfer 131, 061301"};
    e.task = "a rectified heat current";
    e.profile = e.id;
    e.params = {
        {"t0", "cold end T₀", "K", 300, 100, 600, false, false, ""},
        {"dt", "temperature difference ΔT", "K", 100, 1, 300, false, true, ""},
        {"p_a", "exponent of bar A", "", -1, -2, 2, false, false, "κ_A ∝ T^p_A"},
        {"p_b", "exponent of bar B", "", 1, -2, 2, false, false, "equal to p_A: separable"},
        {"length_b", "length of bar B", "m", 1e-3, 1e-4, 1e-2, false, true, "bar A is 1 mm"},
        {"area", "cross-section", "m²", 1e-4, 1e-6, 1e-2, false, true, "declared"},
        {"reading", "time of one reading", "s", 1.0, 1e-3, 100, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      th::BulkJunction b;
      b.exponent_a = a("p_a"), b.exponent_b = a("p_b"), b.length_b = a("length_b");
      const double T0 = a("t0"), dT = a("dt");
      const auto fwd = b.current(T0 + dT, T0), rev = b.current(T0, T0 + dT);
      const double rect = b.rectification(T0, dT);
      th::BulkJunction sep = b;
      sep.exponent_b = sep.exponent_a;
      const double rect_sep = sep.rectification(T0, dT);
      std::vector<double> Ta, Jf, Jr;
      bool rising = true;
      double last = -1e300;
      for (int i = 1; i <= 60; i++) {
        const double T = T0 + 2 * dT * i / 60.0;
        const double J = b.current(T, T0).first;
        rising = rising && J > last;
        last = J;
        Ta.push_back(T), Jf.push_back(J), Jr.push_back(std::fabs(b.current(T0, T).first));
      }

      Result r;
      r.summary = "Forward " + text(fwd.first) + " W/m², reversed " + text(std::fabs(rev.first)) + " W/m²: rectification " + text(rect) + "; a separable pair gives " + text(rect_sep) + ".";
      r.values = {value("forward", "forward current", fwd.first, "W/m²"), value("reverse", "reverse current (magnitude)", std::fabs(rev.first), "W/m²"),
                  value("rectification", "(J₊ − |J₋|)/|J₋|", rect), value("separable", "the same for a separable pair (p_B = p_A)", rect_sep),
                  value("interface", "interface temperature, forward", fwd.second, "K")};
      r.series.push_back(series("curve", "current against the hot end's temperature, each way", "hot end", "K", Ta, "|J|", "W/m²", {"hot on A", "hot on B"}, {Jf, Jr}));
      r.claims.push_back(claim("ch13.kirchhoff", "A conductor whose conductivity is separable, κ = f(x) g(T), cannot rectify", "Huang 2026, ch. 13, the Kirchhoff-transform lemma",
                               std::fabs(rect_sep) < 1e-9, "with p_B = p_A = " + text(b.exponent_a) + " the rectification is " + text(rect_sep)));
      r.claims.push_back(claim("ch13.no-ndtr", "A bulk conductor never shows negative differential thermal resistance", "thermal_diode.hpp (after ch. 13's three-terminal transistor)",
                               rising, std::string("the current ") + (rising ? "rises" : "does not always rise") + " with the hot end's temperature over [" + text(T0) + ", " + text(T0 + 2 * dT) + "] K"));
      oh::Workload& w = r.workload;
      w.duration = a("reading");
      w.core_energy = std::fabs(fwd.first) * a("area") * a("reading");  // the heat through the junction over a reading
      w.delivered_power = 0;
      w.samples_in = 0, w.samples_out = 0;
      w.digital_operations = -1;
      w.source = "thermal.bulk-diode, deterministic";
      r.limits = {"no interface (Kapitza) resistance; power laws for κ(T); steady state only", "a rectifier is a component, not a computation: no digital baseline"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the radiative transistor ------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.radiative-transistor";
    e.family = "thermal", e.substrate = "far-field radiative thermal transistor", e.title = "A switching emitter amplifies heat";
    e.header = "substrates/thermal/include/physical_computing/thermal/thermal_transistor.hpp";
    e.model = "a base of switching emissivity between a black source and drain across vacuum gaps, C_M dT/dt = J_S − J_D + J_G (Ben-Abdallah and Biehs 2014 for the concept), and the monograph's declared EC1 branches";
    e.about = "The base sits where its emissivity falls fastest; a small gate step moves the drain current by −α times as much. "
              "With a constant emissivity the gain is exactly ½. The monograph's declared branches (EC1) are tested against its "
              "own definitions: amplification, stability, folds and latch states.";
    e.sources = {"Huang 2026, ch. 13; suite EC1", "Li, Wang and Casati 2006, Appl. Phys. Lett. 88, 143501", "Ben-Abdallah and Biehs 2014, Phys. Rev. Lett. 112, 044301"};
    e.task = "an amplified heat signal";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"cold", "emissivity, insulating", "", 0.8, 0.3, 0.95, false, false, ""},
        {"hot", "emissivity, metallic", "", 0.2, 0.05, 0.6, false, false, ""},
        {"tc", "transition T_c", "K", 341, 310, 400, false, false, "VO₂'s"},
        {"width", "transition width w", "K", 2, 0.5, 10, false, true, ""},
        {"drain", "drain T_D", "K", 300, 250, 305, false, false, "the source is set at (2T_c⁴ − T_D⁴)^¼"},
        {"step", "gate step δJ_G", "W/m²", 0.01, 1e-3, 1, false, true, ""},
        {"area", "area", "m²", 1e-4, 1e-6, 1e-2, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      th::SwitchingEmissivity em;
      em.cold = a("cold"), em.hot = a("hot"), em.T_up = em.T_down = a("tc"), em.width = a("width");
      const double Tc = a("tc"), TD = a("drain"), TS = std::pow(2 * std::pow(Tc, 4) - std::pow(TD, 4), 0.25);
      const double C = 1e3, settle = 4000, dJ = a("step");
      const auto tr = th::ThermalTransistor::radiative(em, TS, TD, C);
      const double alpha = tr.amplification(Tc);
      const double T1 = tr.evolve(Tc, [dJ](double) { return dJ; }, settle, 0.5);
      const double measured = (tr.drain_current(T1) - tr.drain_current(Tc)) / dJ;
      th::SwitchingEmissivity flat = em;
      flat.cold = flat.hot = 0.5 * (em.cold + em.hot);
      const double alpha_flat = th::ThermalTransistor::radiative(flat, TS, TD, C).amplification(Tc);
      const auto ec1 = th::ThermalTransistor::monograph();
      const double a330 = ec1.amplification(330.4);
      const bool stable330 = ec1.stable_under_gate_current(330.4);
      const auto folds = ec1.folds(310, 368);
      const auto eq = ec1.equilibria(0, 300, 400);
      std::vector<double> Ts, gain, jg;
      for (int i = 0; i <= 120; i++) {
        const double T = Tc - 15 + 30 * i / 120.0;
        Ts.push_back(T), gain.push_back(tr.amplification(T));
      }
      std::vector<double> Te;
      for (int i = 0; i <= 120; i++) {
        const double T = 310 + 60 * i / 120.0;
        Te.push_back(T), jg.push_back(ec1.gate_current(T));
      }

      Result r;
      r.summary = "At its transition the base amplifies by " + text(alpha) + "; a gate step of " + text(dJ) + " W/m² moved the drain by " + text(measured) +
                  " times as much; with a flat emissivity the gain is " + text(alpha_flat) + ".";
      r.values = {value("alpha", "amplification α at T_c", alpha), value("measured", "δJ_D/δJ_G after the step", measured),
                  value("flat", "α with a constant emissivity", alpha_flat), value("source_t", "source temperature", TS, "K"),
                  value("source_current", "source current at T_c", tr.source_current(Tc), "W/m²"), value("ec1_alpha", "EC1's α at 330.4 K (exact)", a330)};
      r.series.push_back(series("gain", "amplification of the radiative transistor around its transition", "base temperature", "K", Ts, "α", "", {"α"}, {gain}));
      r.series.push_back(series("ec1", "EC1's declared branches: the gate current that holds each temperature", "node temperature", "K", Te, "J_G", "EC1's units", {"J_G"}, {jg}));
      r.claims.push_back(claim("ec1.alpha", "At its operating point 330.4 K the transistor amplifies by α = 5.307555", "Huang 2026, ch. 13; suite EC1", std::fabs(a330 - 5.307555) < 5e-7,
                               "the exact derivative gives α = " + Json::number_text(a330) + " (5.307555 is a central difference on a 0.2 K grid)"));
      r.claims.push_back(claim("ec1.operating-point", "The transistor is operated at 330.4 K under a gate current", "Huang 2026, ch. 13; suite EC1", stable330,
                               "g_D + g_S = " + text(ec1.drain_conductance(330.4) + ec1.source_conductance(330.4)) + " there: " + (stable330 ? "stable" : "unstable under a fixed gate current")));
      if (folds.size() == 2)
        r.claims.push_back(claim("ec1.folds", "The folds lie at 330.00 and 350.00 K (on a 0.2 K grid)", "Huang 2026, ch. 13; suite EC1",
                                 std::fabs(folds[0] - 330.0) <= 0.1 && std::fabs(folds[1] - 350.0) <= 0.1,
                                 "exactly at " + Json::number_text(folds[0]) + " and " + Json::number_text(folds[1]) + " K (criterion: half the grid)"));
      if (eq.size() == 3)
        r.claims.push_back(claim("ec1.latch", "The latch's equilibria at zero gate current are 323.3499, 338.0652 and 371.1082 K", "Huang 2026, ch. 13; suite EC1",
                                 std::fabs(eq[0] - 323.3499) < 5e-5 && std::fabs(eq[1] - 338.0652) < 5e-5 && std::fabs(eq[2] - 371.1082) < 5e-5,
                                 Json::number_text(eq[0]) + ", " + Json::number_text(eq[1]) + " and " + Json::number_text(eq[2]) + " K"));
      r.claims.push_back(claim("ch13.monotone", "A monotone conductor never amplifies heat", "Huang 2026, ch. 13", alpha_flat <= 1, "with a constant emissivity α = " + text(alpha_flat)));
      oh::Workload& w = r.workload;
      w.duration = settle;
      w.core_energy = dJ * a("area") * settle;  // the gate's heat over the settling time
      w.delivered_power = tr.source_current(Tc) * a("area");  // the hot source that holds the base at its working point
      w.samples_in = 1, w.samples_out = 1, w.bits_in = 8, w.bits_out = 8;
      w.digital_operations = 1;  // one amplifying (inverting) stage: a multiply
      w.digital_memory_bits = 0;
      w.source = "thermal.radiative-transistor, deterministic";
      r.limits = {"one lumped node, grey far-field radiation, a declared logistic emissivity without hysteresis on the branch used",
                  "the source's heat is booked as drive: it is supplied for as long as the stage stands"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the phase-change cell ---------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.phase-change-cell";
    e.family = "thermal", e.substrate = "phase-change latch (Stefan cell)", e.title = "Paraffin melted and frozen stores a bit";
    e.header = "substrates/thermal/include/physical_computing/thermal/phase_change_cell.hpp";
    e.model = "a slab of paraffin melted from one face by the enthalpy method on physis's Stefan problem, against Neumann's exact solution";
    e.about = "The face is held hot until 95% of the slab has melted (a write) and then cold until 95% has frozen (an erase). "
              "The times and the heat drawn are set against Neumann's solution and the monograph's thickness table and series.";
    e.sources = {"Huang 2026, ch. 14", "Carslaw and Jaeger 1959, §11.2 (Neumann's solution)"};
    e.task = "one bit written and erased";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"thickness", "thickness d", "m", 2e-3, 1e-4, 1e-2, false, true, ""},
        {"write", "write temperature", "K", 330, 320, 360, false, false, "the paraffin melts at 315 K"},
        {"erase", "erase temperature", "K", 300, 280, 310, false, false, ""},
        {"cells", "cells", "", 200, 50, 300, true, false, ""},
        {"area", "area", "m²", 1e-4, 1e-6, 1e-2, false, true, "declared"},
        {"loss", "loss to the room U", "W/(m² K)", 1, 0.01, 10, false, true, "declared, for the retention"},
    };
    e.run = [](const Args& a) {
      const auto mat = th::PhaseChangeCell::monograph_paraffin();
      const double d = a("thickness"), Tw = a("write"), Te = a("erase"), area = a("area");
      const std::size_t n = a.count("cells");
      const physis::continuum::NeumannSolution nw(mat, Tw, mat.melting_temperature), ne(mat, Te, mat.melting_temperature);
      const double write_ref = nw.time_to_reach(0.95 * d), erase_ref = ne.time_to_reach(0.95 * d);
      th::PhaseChangeCell w_cell(mat, d, n, mat.melting_temperature);
      const double e0 = w_cell.enthalpy_per_area();
      const double t_write = w_cell.hold_until(Tw, 0.95, 20 * write_ref);
      const double q_write = w_cell.heat_through_face();
      const double gained = w_cell.enthalpy_per_area() - e0;
      th::PhaseChangeCell e_cell(mat, d, n, mat.melting_temperature, true);
      const double t_erase = e_cell.hold_until(Te, 0.95, 20 * erase_ref, true);
      const double q_erase = e_cell.heat_through_face();
      const double t5 = th::PhaseChangeCell(mat, 5e-3, 4, 315).exact_time(330);
      const th::PhaseChangeCell std_cell(mat, 2e-3, 4, 315);
      const double ste = std_cell.stefan_number(330), ratio = std_cell.exact_time(330) / std_cell.quasi_steady_time(330), crude = (1 + ste / 3) / ratio - 1;
      auto series_lambda = [](double s) { return std::sqrt(s / 2) * (1 - s / 6 + 7 * s * s / 180); };
      const double e1 = series_lambda(0.01) / physis::continuum::neumann_one_phase_lambda(0.01) - 1, e2 = series_lambda(0.02) / physis::continuum::neumann_one_phase_lambda(0.02) - 1;
      std::vector<double> ds, texact, tqs;
      for (int i = 0; i <= 20; i++) {
        const double di = 1e-4 * std::pow(100.0, i / 20.0);
        const th::PhaseChangeCell ci(mat, di, 4, 315);
        ds.push_back(di), texact.push_back(ci.exact_time(Tw)), tqs.push_back(ci.quasi_steady_time(Tw));
      }

      Result r;
      r.summary = "Written in " + text(t_write) + " s for " + text(q_write * area) + " J and erased in " + text(t_erase) + " s; Neumann gives " + text(write_ref) + " and " + text(erase_ref) + " s.";
      r.values = {value("t_write", "time to melt 95%", t_write, "s"), value("t_write_ref", "Neumann's time", write_ref, "s"), value("t_erase", "time to freeze 95%", t_erase, "s"),
                  value("t_erase_ref", "Neumann's freezing time", erase_ref, "s"), value("heat", "heat drawn by a write", q_write * area, "J"),
                  value("heat_erase", "heat given up by an erase (magnitude)", std::fabs(q_erase) * area, "J"),
                  value("retention", "retention against the room", w_cell.retention_time(a("loss"), 300), "s"),
                  value("landauer", "a cycle's latent entropy over k_B ln 2", w_cell.landauer_ratio(Tw, Te, area))};
      Series s = series("table", "time to carry the front across, by thickness", "thickness", "m", ds, "time", "s", {"Neumann (exact)", "quasi-steady"}, {texact, tqs});
      s.log_x = true, s.log_y = true;
      r.series.push_back(s);
      r.claims.push_back(claim("ch14.table", "At 5 mm the time to melt is 682.7931 s", "Huang 2026, ch. 14, the thickness table", std::fabs(t5 - 682.7931) < 5e-5,
                               "Neumann gives " + Json::number_text(t5) + " s, which rounds to 682.7932"));
      r.claims.push_back(claim("ch14.correction", "The quasi-steady time corrected by 1 + Ste/3 is within 0.14% of the exact", "Huang 2026, ch. 14", std::fabs(crude) <= 0.0014,
                               "at Ste = " + text(ste) + ", 1 + Ste/3 overstates the exact ratio by " + text(100 * crude) + "%"));
      r.claims.push_back(claim("ch14.series", "λ = √(Ste/2)(1 − Ste/6 + 7Ste²/180) to third order", "Huang 2026, ch. 14", std::fabs(e2 / e1 - 8) < std::fabs(e2 / e1 - 4),
                               "its error against Neumann's root falls " + text(e2 / e1) + "-fold as Ste doubles from 0.01 (third order would be eightfold)"));
      r.claims.push_back(claim("ch14.write", "A write melts the cell in Neumann's time", "Huang 2026, ch. 14", std::fabs(t_write / write_ref - 1) < 1e-2,
                               "enthalpy method " + text(t_write) + " s against " + text(write_ref) + " s with " + std::to_string(n) + " cells (criterion 1%)"));
      oh::Workload& w = r.workload;
      w.duration = t_write + t_erase;
      w.core_energy = q_write * area;  // the heat a write draws from its reservoir; the erase gives heat up to the cold one
      w.delivered_power = 0;
      w.samples_in = 1, w.samples_out = 1, w.bits_in = 1, w.bits_out = 1;
      w.erased_bits = 1;
      w.digital_operations = 1;
      w.digital_memory_bits = 8;
      w.source = "thermal.phase-change-cell, deterministic (gained " + text(gained) + " J/m²)";
      r.limits = {"one-dimensional slab with the material's declared properties; no supercooling or convection in the melt",
                  "the write's heat is booked at the core; the reservoirs that hold the faces' temperatures are declared in the profile"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the radiative switch ----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.radiative-switch";
    e.family = "thermal", e.substrate = "sky-facing radiative switch", e.title = "A VO₂ emitter under the sky latches a bit";
    e.header = "substrates/thermal/include/physical_computing/thermal/radiative_switch.hpp";
    e.model = "a surface of switching emissivity rejecting heat to a cold sky and the air, C_A dT/dt = q − εσ(T⁴ − T_sky⁴) − h(T − T_amb), on EC1's sky (ch. 15)";
    e.about = "Held at the symmetric load the switch has two stable states. A write pulse above the upper fold sets the warm "
              "state and an erase below the lower fold the cool one; the window, the feedback gain and the states are set "
              "against the monograph's figures.";
    e.sources = {"Huang 2026, ch. 15; suite EC1"};
    e.task = "one bit written and erased";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"hysteresis", "intrinsic hysteresis", "K", 0, 0, 10, false, false, "split about T_c = 295 K"},
        {"overdrive", "write overdrive", "W/m²", 20, 5, 60, false, false, "beyond each fold"},
        {"pulse", "pulse length", "s", 1500, 300, 5000, false, true, ""},
        {"hold", "hold after a pulse", "s", 5000, 1000, 20000, false, true, ""},
        {"area", "area", "m²", 1, 1e-4, 10, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      auto sw = th::RadiativeSwitch::monograph(a("hysteresis"));
      const auto win = sw.window();
      const double qs = sw.symmetric_forcing(), od = a("overdrive"), pulse = a("pulse"), hold = a("hold"), h = 2;
      const auto eq = sw.equilibria(qs, true);
      std::vector<double> t, T, q;
      auto record = [&](double dur, double load) {
        sw.set_absorbed(load);
        const int pieces = 40;
        for (int k = 0; k < pieces; k++) {
          sw.evolve(dur / pieces, h);
          t.push_back(sw.time()), T.push_back(sw.temperature()), q.push_back(load);
        }
      };
      sw.set_absorbed(qs), sw.set_state(sw.environment().equilibrium(sw.emissivity_law().cold, qs), 0), sw.evolve(2000, h);
      const double cool0 = sw.temperature();
      record(pulse, win.upper + od), record(hold, qs);
      const double warm = sw.temperature();
      const double erase_load = std::max(0.0, win.lower - od);  // a load cannot be negative: shading removes it all at most
      record(pulse, erase_load), record(hold, qs);
      const double cool = sw.temperature();
      const bool wrote = warm > sw.centre(), erased = cool < sw.centre();
      const double gamma = sw.feedback_gain(), budget = th::stefan_boltzmann() * (std::pow(295.0, 4) - std::pow(245.0, 4));
      const auto ec1 = th::contrast_enclosure(th::SkyEnvironment{}, 0.92, 15, 0.18, 85);

      Result r;
      r.summary = std::string("The write ") + (wrote ? "set" : "did not set") + " the warm state (" + text(warm) + " K) and the erase " + (erased ? "restored" : "did not restore") +
                  " the cool one (" + text(cool) + " K); the window is " + text(win.width()) + " W/m² wide.";
      r.values = {value("lower", "window, lower fold q₋", win.lower, "W/m²"), value("upper", "window, upper fold q₊", win.upper, "W/m²"),
                  value("q_sym", "symmetric load", qs, "W/m²"), value("gamma", "feedback gain Γ", gamma), value("warm", "temperature after the write", warm, "K"),
                  value("cool", "temperature after the erase", cool, "K"), value("start", "cool state before the write", cool0, "K")};
      r.series.push_back(series("latch", "the surface's temperature through a write and an erase", "time", "s", t, "T", "K", {"T"}, {T}));
      r.series.push_back(series("load", "the absorbed load", "time", "s", t, "q", "W/m²", {"q"}, {q}));
      r.claims.push_back(claim("ch15.gain", "The feedback gain is Γ = 2.707, from σ(T_c⁴ − T_sky⁴) = 225.35 W/m²", "Huang 2026, ch. 15", std::fabs(gamma - 2.707) < 5e-4,
                               "Γ = " + Json::number_text(gamma) + "; σ(295⁴ − 245⁴) = " + Json::number_text(budget) + " W/m²"));
      r.claims.push_back(claim("ch15.window", "The bistable window is about 62.6 W/m² wide", "Huang 2026, ch. 15", std::fabs(win.width() - 62.6) < 0.5,
                               "the exact folds give " + text(win.width()) + " W/m² (frozen formula " + text(sw.window_estimate()) + ", bound " + text(sw.window_bound()) + ")"));
      if (eq.size() == 3)
        r.claims.push_back(claim("ec1.states", "The latch's two states are EC1's 276.93 and 306.93 K", "Huang 2026, ch. 15; suite EC1",
                                 std::fabs(eq[0] - 276.93) < 0.01 && std::fabs(eq[2] - 306.93) < 0.01,
                                 "at the symmetric load the stable states are " + text(eq[0]) + " and " + text(eq[2]) + " K; EC1's need two loads (" + text(ec1.cool) + " and " + text(ec1.warm) + " K)"));
      r.claims.push_back(claim("ch15.latch", "A pulse beyond each fold writes and erases the bit", "Huang 2026, ch. 15", wrote && erased,
                               "warm " + text(warm) + " K after the write, cool " + text(cool) + " K after the erase (T_c = " + text(sw.centre()) + " K)"));
      oh::Workload& w = r.workload;
      w.duration = 2 * (pulse + hold);
      w.core_energy = ((win.upper + od - qs) + (qs - erase_load)) * pulse * a("area");  // the load added and withheld by the two pulses
      w.delivered_power = 0;  // the standing load is the sun's
      w.samples_in = 2, w.samples_out = 1, w.bits_in = 2, w.bits_out = 1;
      w.erased_bits = 1;
      w.digital_operations = 2;  // a bit written and cleared
      w.digital_memory_bits = 8;
      w.source = "thermal.radiative-switch, deterministic";
      r.limits = {"one lumped surface; a declared logistic emissivity; EC1's sky held constant", "the erase pulse withholds load: shading is booked as if it cost as much heat as it withholds"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- heat waves --------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.heat-waves";
    e.family = "thermal", e.substrate = "Cattaneo–Vernotte waveguides", e.title = "Heat pulses that meet compute AND";
    e.header = "substrates/thermal/include/physical_computing/thermal/heat_waves.hpp";
    e.model = "C ∂ₜT + ∂ₓq = 0, τ ∂ₜq + q = −κ ∂ₓT on N equal arms of silicon meeting at a node, by characteristics (Cattaneo 1948; Vernotte 1958)";
    e.about = "Temperature pulses launched on two input arms arrive at the node at the speed of second sound and add there. "
              "The monograph's corollary sets the threshold at 1.5 ΔT e^{−L/ℓ}: on a line this computes AND, on a T with an "
              "outlet arm the coincidence falls short of it.";
    e.sources = {"Huang 2026, ch. 14", "Cattaneo 1948", "Vernotte 1958", "Joseph and Preziosi 1989"};
    e.task = "a two-input coincidence gate";
    e.profile = e.id;
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"arms", "arms N", "", 2, 2, 4, true, false, "2: a line; 3: a T with an outlet"},
        {"length", "arm length L", "m", 5e-8, 1e-8, 3e-7, false, true, "ℓ = 118.66 nm"},
        {"height", "pulse height ΔT", "K", 1, 0.01, 20, false, true, ""},
        {"width", "pulse width", "steps", 30, 5, 200, true, false, "in steps of the characteristics"},
        {"intervals", "intervals per arm", "", 500, 100, 2000, true, false, ""},
        {"area", "cross-section", "m²", 1e-14, 1e-16, 1e-12, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      const auto g = th::HeatWaveguide::silicon_monograph();
      const std::size_t N = a.count("arms");
      const double L = a("length"), H = a("height"), edge = g.front_amplitude(L);
      th::PulseJunction J(g.medium, N, 2, L, a.count("intervals"), 300);
      const double wdt = static_cast<double>(a.count("width")) * J.time_step();
      std::vector<double> rise, heat;
      for (std::vector<int> bits : {std::vector<int>{0, 0}, {1, 0}, {0, 1}, {1, 1}}) {
        rise.push_back(J.peak_rise(bits, H, wdt, 2 * wdt));
        heat.push_back(J.heat_in());
      }
      const double theirs = 1.5 * H * edge, ours = 1.5 * (2.0 / static_cast<double>(N)) * H * edge;
      auto gate = [&](double th_) { return rise[0] < th_ && rise[1] < th_ && rise[2] < th_ && rise[3] > th_; };
      const bool and_theirs = gate(theirs), and_ours = gate(ours);
      const double mean_heat = 0.25 * (heat[0] + heat[1] + heat[2] + heat[3]) * a("area");
      const double window = static_cast<double>(a.count("intervals")) * J.time_step() + 2 * wdt;

      Result r;
      r.summary = "The coincidence raises the node by " + text(rise[3]) + " K against the monograph's threshold " + text(theirs) + " K: " +
                  (and_theirs ? "the gate computes AND." : "the gate never fires; 1.5·(2/N)ΔT e^{−L/ℓ} = " + text(ours) + " K " + (and_ours ? "restores it." : "does not restore it either."));
      r.values = {value("speed", "second-sound speed v", g.speed(), "m/s"), value("ell", "attenuation length ℓ", g.attenuation_length(), "m"),
                  value("edge", "front height at the node, e^{−L/ℓ}", edge), value("rise11", "node's rise for (1, 1)", rise[3], "K"),
                  value("rise10", "node's rise for (1, 0)", rise[1], "K"), value("threshold", "the monograph's threshold", theirs, "K"),
                  value("heat", "heat launched per evaluation", mean_heat, "J")};
      Series bars;
      bars.id = "rises", bars.title = "the node's peak rise for each row, against the two thresholds", bars.kind = "bars", bars.x = {0, 1, 2, 3};
      bars.names = {"rise", "monograph's threshold", "1.5·(2/N)"}, bars.ys = {rise, {theirs, theirs, theirs, theirs}, {ours, ours, ours, ours}};
      bars.x_label = "00 · 10 · 01 · 11", bars.y_label = "K";
      r.series.push_back(bars);
      std::vector<double> Ls, amp;
      for (int i = 0; i <= 40; i++) {
        const double x = 3 * g.attenuation_length() * i / 40.0;
        Ls.push_back(x), amp.push_back(g.front_amplitude(x));
      }
      r.series.push_back(series("front", "a front's height along the guide", "distance", "m", Ls, "height", "ΔT", {"e^{−x/ℓ}"}, {amp}));
      r.claims.push_back(claim("ch14.speed", "Heat waves in silicon travel at about 1,480 m/s and fade over ℓ = 118.66 nm", "Huang 2026, ch. 14",
                               std::fabs(g.speed() - 1480) < 5 && std::fabs(g.attenuation_length() * 1e9 - 118.66) < 5e-3,
                               "v = " + text(g.speed()) + " m/s, ℓ = " + text(g.attenuation_length() * 1e9) + " nm"));
      r.claims.push_back(claim("ch14.corollary", "Pulses meeting at a junction with threshold 1.5 ΔT e^{−L/ℓ} compute AND", "Huang 2026, ch. 14, the corollary on second-sound pulse-collision logic",
                               and_theirs, "on " + std::to_string(N) + " arms the rises are " + text(rise[0]) + ", " + text(rise[1]) + ", " + text(rise[2]) + ", " + text(rise[3]) +
                                               " K against " + text(theirs) + " K"));
      oh::Workload& w = r.workload;
      w.duration = window;
      w.core_energy = mean_heat;  // the heat the pulses launch, averaged over the four rows
      w.delivered_power = 0;
      w.samples_in = 2, w.samples_out = 1, w.bits_in = 2, w.bits_out = 1;
      w.erased_bits = 1;
      w.digital_operations = 1;
      w.digital_memory_bits = 0;
      w.source = "thermal.heat-waves, deterministic";
      r.limits = {"one-dimensional arms with no interface resistance; the node has no heat capacity", "the pulses' sources and the node's thermometer are declared in the profile"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- heat packets and the wall plug ------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.heat-packets";
    e.family = "thermal", e.substrate = "heat packets and a heat conveyor", e.title = "What a packet of heat can say, and what a passive zone saves";
    e.header = "substrates/thermal/include/physical_computing/thermal/thermal_bounds.hpp";
    e.model = "a three-state heat conveyor whose current statistics are exact (physis's fluctuations), the TUR's floor on a packet's relative variance (Barato and Seifert 2015), and ch. 17's wall-plug account";
    e.about = "A conveyor carries heat from a hot to a cold bath in quanta of a gap E; its relative variance meets the TUR's "
              "floor near equilibrium and rises above it far from it. A packet of heat Q is read to the bits its floor leaves "
              "resolvable. Ch. 17's passive zone is set against a digital controller on its own figures.";
    e.sources = {"Huang 2026, ch. 16 and 17", "Barato and Seifert 2015, Phys. Rev. Lett. 114, 158101", "Gingrich et al. 2016, Phys. Rev. Lett. 116, 120601"};
    e.task = "a packet of heat read to B bits";
    e.profile = e.id;
    e.params = {
        {"heat", "packet heat Q", "J", 1e-6, 1e-18, 1e-3, false, true, ""},
        {"hot", "hot bath T_H", "K", 350, 305, 600, false, false, ""},
        {"cold", "cold bath T_C", "K", 300, 250, 300, false, false, ""},
        {"gap", "conveyor gap E", "k_B T_C", 2, 0.01, 10, false, true, "the figure of the TUR sweeps 0.01 to 100 whatever is set"},
        {"margin", "margin", "σ", 3, 1, 12, false, false, "B = log₂(1/(margin · ε))"},
        {"rate", "attempt rate", "1/s", 1e12, 1e6, 1e14, false, true, "declared: the conveyor's steps per second"},
    };
    e.run = [](const Args& a) {
      const double Q = a("heat"), TH = a("hot"), TC = a("cold"), kB = th::boltzmann;
      th::HeatConveyor conv{a("gap") * kB * TC, TH, TC, a("rate"), a("rate")};
      const auto st = conv.heat_current();
      const double eps2 = conv.relative_variance(Q), floor = th::tur_floor(Q, TH, TC);
      const double bits = th::resolvable_bits(Q, TH, TC, a("margin"));
      const double dS = th::packet_entropy(Q, TH, TC);
      const double carried = std::max(0.0, std::floor(std::log2(1 / (a("margin") * std::sqrt(eps2)))));
      std::vector<double> gs, ratio;
      for (int i = 0; i <= 32; i++) {
        const double gg = 0.01 * std::pow(1e4, i / 32.0);
        gs.push_back(gg), ratio.push_back(th::HeatConveyor{gg * kB * TC, TH, TC, a("rate"), a("rate")}.heat_current().tur_ratio);
      }
      std::vector<double> Qs, bq;
      for (int i = 0; i <= 30; i++) {
        const double qq = 1e-18 * std::pow(1e15, i / 30.0);
        Qs.push_back(qq), bq.push_back(th::resolvable_bits(qq, TH, TC, a("margin")));
      }
      // ch. 17's W8 zone on its own figures: 12 W of CMOS, a 12,000× advantage, a 50 µW sleep, 20 mJ a reading
      const double P_cmos = 12.0, A = 12000, P_sleep = 50e-6, E_read = 20e-3, day = 86400;
      const double f_break = th::break_even_polling(P_cmos, A, P_sleep, E_read);
      const double adv = th::digital_zone_account(day, P_cmos).total() / th::passive_zone_account(day, P_sleep, f_break, E_read).total();
      const double cap = th::digital_zone_account(day, P_cmos).total() / th::passive_zone_account(day, 10e-3, 0, E_read).total();
      const double landauer_factor = th::thermal_landauer(315, 300) / physis::statistical_mechanics::landauer_bound(300);

      Result r;
      r.summary = "A packet of " + text(Q) + " J between " + text(TH) + " and " + text(TC) + " K resolves " + text(bits) + " bits at the TUR's floor; the conveyor's variance stands " +
                  text(st.tur_ratio) + " times above it.";
      r.values = {value("entropy", "packet entropy ΔS", dS, "J/K"), value("floor", "TUR floor on ε²", floor), value("eps2", "the conveyor's ε²", eps2),
                  value("tur_ratio", "conveyor's ε² over the floor", st.tur_ratio), value("bits", "bits resolvable at the floor", bits),
                  value("bits_conveyor", "bits the conveyor carries", carried), value("f_break", "ch. 17's break-even polling rate", f_break, "Hz"),
                  value("advantage", "ch. 17's passive zone over the digital zone", adv)};
      Series s1 = series("tur", "the conveyor's relative variance over the TUR's floor, by gap", "gap", "k_B T_C", gs, "ε² / floor", "", {"ratio"}, {ratio});
      s1.log_x = true;
      r.series.push_back(s1);
      Series s2 = series("bits", "bits a packet leaves resolvable at the floor", "packet heat", "J", Qs, "bits", "bit", {"B"}, {bq});
      s2.log_x = true;
      r.series.push_back(s2);
      r.claims.push_back(claim("ch16.packet", "A microjoule packet between 350 and 300 K has ε² ≥ 5.798726 × 10⁻¹⁴", "Huang 2026, ch. 16; suite EC1",
                               std::fabs(th::tur_floor(1e-6, 350, 300) / 5.798726e-14 - 1) < 1e-6, "the floor is " + Json::number_text(th::tur_floor(1e-6, 350, 300))));
      r.claims.push_back(claim("ch16.tur", "No heat current beats the thermodynamic uncertainty relation", "Barato and Seifert 2015; Huang 2026, ch. 16",
                               *std::min_element(ratio.begin(), ratio.end()) >= 1 - 1e-12, "the conveyor's least ratio over gaps 0.01–100 k_B T_C is " + text(*std::min_element(ratio.begin(), ratio.end()))));
      r.claims.push_back(claim("ch16.landauer", "Erasing a bit with heat between 315 and 300 K costs 21 times k_B T ln 2", "Huang 2026, ch. 16", std::fabs(landauer_factor - 21) < 0.5,
                               "k_B T_C ln 2/η_C over k_B T ln 2 is " + text(landauer_factor)));
      r.claims.push_back(claim("ch17.wall-plug", "A passive zone polled at f_break = 0.0475 Hz uses 12,000 times less than a 12 W controller", "Huang 2026, ch. 17",
                               std::fabs(f_break - 0.0475) < 5e-5 && std::fabs(adv / A - 1) < 1e-9,
                               "f_break = " + text(f_break) + " Hz, advantage " + text(adv) + "; with a 10 mW sleep the advantage is capped at " + text(cap)));
      oh::Workload& w = r.workload;
      w.duration = Q / (st.mean_rate * conv.gap);  // the time the conveyor takes to carry Q
      w.core_energy = Q;                         // the heat drawn from the hot bath
      w.precision = std::sqrt(eps2);
      w.delivered_power = 0;
      w.samples_in = 0, w.samples_out = 1, w.bits_out = carried;
      w.digital_operations = 1;  // the value written once
      w.digital_memory_bits = 32;
      w.source = "thermal.heat-packets, deterministic";
      r.limits = {"a three-state ring stands for a heat engine's working body; its attempt rate is declared",
                  "the account's TUR floor is read at the profile's temperature, the cold bath's; the packet's own floor is the value above"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the waste-heat reservoir ------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "thermal.waste-heat-reservoir";
    e.family = "thermal", e.substrate = "waste-heat reservoir", e.title = "A network of warm plates learns NARMA10";
    e.header = "substrates/thermal/include/physical_computing/thermal/waste_heat_reservoir.hpp";
    e.model = "ch. 17's lumped network of twelve nodes in three tiers of capacity with conductors and NDTR bridges, its input coupled as heat, by Runge–Kutta; its linear twin at the mean input";
    e.about = "Waste heat modulated by the input warms two nodes of a network whose bridges carry less as they grow hotter. Its "
              "temperatures are read by a linear readout trained on NARMA10; the same readout is trained on the network's "
              "linear twin and a delay line of twelve taps.";
    e.sources = {"Huang 2026, ch. 17"};
    e.task = "NARMA10, one step ahead";
    e.profile = e.id;
    e.params = {
        {"beta", "input coupling β", "W/m²", 120, 30, 600, false, true, "per unit of input, on nodes 0 and 6"},
        {"ndtr", "NDTR bridge conductance g₀", "W/(m² K)", 5, 0, 10, false, false, "0: conductors only"},
        {"width", "NDTR width w", "K", 1, 0.5, 3, false, false, ""},
        {"period", "sample period", "s", 20, 5, 60, false, false, ""},
        {"samples", "samples", "", 3200, 1500, 6000, true, false, "200 wash out; training ends at 2200 (or 11/16 of the samples)"},
        {"area", "area", "m²", 1, 1e-2, 100, false, true, "declared"},
        {"seed", "stream", "", 5, 0, 1000, true, false, "the input stream (the check's is 5)"},
    };
    e.run = [](const Args& a) {
      std::vector<th::WasteHeatReservoir::Node> nodes(12);
      const double tiers[3] = {1700, 3400, 5950};
      for (std::size_t i = 0; i < 12; i++) nodes[i].capacity = tiers[i % 3];
      nodes[0].coupling = a("beta"), nodes[6].coupling = a("beta");
      std::vector<th::ThermalBridge> bridges;
      for (std::size_t i = 0; i + 1 < 12; i++) bridges.push_back({i, i + 1, th::ThermalBridge::Kind::conductor, 3.0, 1.0});
      if (a("ndtr") > 0)
        for (std::size_t i : {0u, 3u, 6u, 9u}) bridges.push_back({i, (i + 3) % 12, th::ThermalBridge::Kind::ndtr, a("ndtr"), a("width")});
      const th::WasteHeatReservoir base(nodes, bridges);
      const double ubar = 0.25, period = a("period"), dt = 2;
      const std::size_t rows = a.count("samples");
      calx::random::Stream rng(20261210, static_cast<std::uint32_t>(a.count("seed")), 0, 0);
      std::vector<double> u(rows);
      for (auto& x : u) x = rng.uniform(0.0, 0.5);
      th::WasteHeatReservoir sys = base;
      sys.set_state(base.steady_state(ubar));
      th::LinearThermalTwin lin(base, ubar);
      const double in0 = sys.heat_in();
      const auto X = sys.drive(u, period, dt), Y = lin.drive(u, period, dt);
      const double heat_per_sample = (sys.heat_in() - in0) / static_cast<double>(rows);
      const tl::Split split{200, rows == 3200 ? std::size_t{2200} : rows * 11 / 16};
      const auto target = tl::narma(u, 10);
      if (!target.bounded) throw std::domain_error("NARMA10 diverged on this stream: choose another seed");
      const auto cmp = tl::compare(X, Y, u, target.y, split, 12);
      const auto mc = tl::memory_capacity(X, u, split, 40), mct = tl::memory_capacity(Y, u, split, 40);
      std::vector<double> k, n0, n6;
      for (std::size_t i = split.train_end; i < std::min(rows, split.train_end + 300); i++) k.push_back(static_cast<double>(i)), n0.push_back(X(i, 0)), n6.push_back(X(i, 6));

      Result r;
      r.summary = "On NARMA10 the network's held-out error is " + text(cmp.system) + " against its linear twin's " + text(cmp.linear_twin) + " and a delay line's " +
                  text(cmp.delay_line) + (cmp.system_wins() ? ": it beats both." : ": a baseline does as well or better.");
      r.values = {value("nrmse", "NRMSE of the network", cmp.system), value("twin", "NRMSE of the linear twin", cmp.linear_twin),
                  value("line", "NRMSE of a 12-tap delay line", cmp.delay_line), value("gain", "best baseline / network", cmp.gain()),
                  value("mc", "memory capacity of the network", mc.total), value("mc_twin", "memory capacity of the twin", mct.total),
                  value("heat", "waste heat taken in per sample (not booked)", heat_per_sample * a("area"), "J")};
      r.series.push_back(series("temperatures", "the driven nodes' temperatures, held out", "sample", "", k, "T", "K", {"node 0", "node 6"}, {n0, n6}));
      Series bars;
      bars.id = "errors", bars.title = "held-out NARMA10 error: the network against its baselines", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"NRMSE"}, bars.ys = {{cmp.system, cmp.linear_twin, cmp.delay_line}};
      bars.x_label = "network · linear twin · delay line", bars.y_label = "NRMSE";
      r.series.push_back(bars);
      r.claims.push_back(claim("ch17.reservoir", "A network of thermal nodes with NDTR bridges computes NARMA10 better than its linear twin and a delay line",
                               "Huang 2026, ch. 17, its anti-readout firewall", cmp.system_wins(),
                               "network " + text(cmp.system) + ", linear twin " + text(cmp.linear_twin) + ", delay line " + text(cmp.delay_line)));
      oh::Workload& w = r.workload;
      w.duration = period;
      // The waste heat the input carries in over a sample is spent for the process that rejects it, which runs for its
      // own purpose: it is not booked. The primitive adds nothing of its own; the dampers that modulate the stream are
      // the encoding's (the profile's input energy).
      w.core_energy = 0;
      w.samples_in = 1, w.samples_out = 12, w.bits_in = 8, w.bits_out = 8 * 12;
      w.run_error = cmp.system;
      w.memory_bits = 32.0 * 12;
      // a digital machine computing the same network: period/dt steps × 4 stages × about 200 flops (twelve sinks with
      // a fourth power each, fifteen bridges, four with an exponential) and the readout's 12 MACs
      w.digital_operations = period / dt * 4 * 200 + 24;
      w.digital_memory_bits = 2 * 32.0 * 12;
      w.source = "thermal.waste-heat-reservoir, stream " + std::to_string(a.count("seed"));
      r.limits = {"lumped nodes with declared capacities; ambient and sky held constant",
                  "the waste heat is not booked: it is spent for the process that rejects it, which would run without the network"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
