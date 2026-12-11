// Checks of the hardware account (computer/hardware/; theory note §1.8, ADR 0224).
//
// - Each kind of device against its closed form: a core, an ADC by Walden's figure and by power / rate, a link with
//   hops, coding and distance, a heater against two ambients, a refrigerator by Carnot, by specific power and by input
//   power with its capacity, a source's losses, a pump, a generic device, supplies in a chain, PUE, count, embodied
//   energy spread over a lifetime, a law doubling every ten kelvin and an Arrhenius law.
// - Carnot composes: a two-stage cryostat at Carnot's fraction one costs what one ideal stage from the coldest zone
//   to the room costs.
// - Proposition 2: on 200 random systems with no mixed variable, the account's total is the least and the greatest
//   total over every corner of the box, and contains random interior points.
// - Mixed variables: a heater and a refrigerator meeting one ambient temperature make it mixed; the account says so,
//   its enclosure contains every sampled total, its inner interval lies within it, and more cells tighten it.
// - The translation: on 300 random eleven-stage profiles and workloads, the system made from the profile has the
//   profile's account: every stage's energy and floor, the total, the repetitions, the missing stages.
// - Refusals: an unknown kind or parameter, a parameter out of range, a supply cycle, a feed from what is no supply, two
//   refrigerators on one zone, a generic device with no stage.

#include <physical_computing/computer/hardware/account.hpp>
#include <physical_computing/computer/overheads.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <vector>

namespace overheads = physical_computing::computer::overheads;
namespace hw = physical_computing::computer::hardware;
using hw::Device;
using hw::Interval;
using hw::Quantity;
using hw::Stage;
using hw::System;
using hw::Workload;

namespace {

Quantity P(double v, const char* unit = "") { return {Interval{v}, hw::Grade::B, unit, "check", "", std::nullopt}; }
Quantity I(double lo, double hi, const char* unit = "") { return {Interval{lo, hi}, hw::Grade::C, unit, "check", "", std::nullopt}; }
double rel(double a, double b) { return a == b ? 0.0 : std::fabs(a - b) / std::max({std::fabs(a), std::fabs(b), 1e-300}); }

System base(double ambient = 300) {
  System s;
  s.id = "check";
  hw::set(s.environment, "ambient_temperature", P(ambient, "K"));
  return s;
}

Device dev(std::string id, std::string kind) {
  Device d;
  d.id = std::move(id), d.kind = std::move(kind);
  return d;
}

double stage_of(const hw::Account& a, Stage s) { return a.at(s).energy.lo; }

}  // namespace

int main() {
  calx::verification::Suite s;
  Workload w;
  w.duration = 1.0, w.samples_in = 100, w.samples_out = 100, w.bits_in = 800, w.bits_out = 800;

  // ---- the kinds against their closed forms ----
  {
    System sys = base();
    Device core = dev("core", "core");
    sys.devices.push_back(core);
    Workload wc = w;
    wc.core_energy = 2e-9;
    s.check("core: the run's dissipation", stage_of(hw::account(sys, wc), Stage::core) - 2e-9, 1e-24);
    sys.devices[0].set("energy_per_operation", P(1e-12, "J/op"));
    Workload wo = w;
    wo.operations = 1e6;
    s.check("core: operations × energy per operation", stage_of(hw::account(sys, wo), Stage::core) - 1e-6, 1e-20);
    sys.devices[0].parameters.clear();
    sys.devices[0].set("power", P(3.0, "W"));
    s.check("core: power × duration", stage_of(hw::account(sys, w), Stage::core) - 3.0, 1e-14);
  }
  {
    System sys = base();
    Device adc = dev("adc", "converter");
    adc.role = "output";
    adc.set("fom", P(5e-15, "J/step"));
    adc.set("bits", P(8, "bit"));
    sys.devices.push_back(adc);
    s.check("converter: 100 samples × 5 fJ/step × 2^8", stage_of(hw::account(sys, w), Stage::readout) - 100 * 5e-15 * 256, 1e-25);
    Device dac = dev("dac", "converter");
    dac.role = "input";
    dac.set("power", P(0.5, "W"));
    dac.set("rate", P(1e9, "1/s"));
    sys.devices.push_back(dac);
    s.check("converter: 100 samples × power / rate, at encoding", stage_of(hw::account(sys, w), Stage::encoding) - 100 * 0.5 / 1e9, 1e-22);
    Device bad = dev("bad", "converter");
    bool refused = false;
    try {
      System t = base();
      t.devices.push_back(bad);
      (void)hw::account(t, w);
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("converter: one with no role is refused", refused);
  }
  {
    System sys = base();
    Device l = dev("link", "link");
    l.set("bits_per_run", P(1e6, "bit"));
    l.set("payload_efficiency", P(0.8, "1"));
    l.set("hops", P(2, "1"));
    l.set("energy_per_bit", P(1e-12, "J/bit"));
    l.set("energy_per_bit_metre", P(1e-13, "J/bit/m"));
    l.set("length", P(0.5, "m"));
    sys.devices.push_back(l);
    s.check("link: 1e6 bits / 0.8 × 2 hops × (1 pJ + 0.1 pJ/m × 0.5 m)", stage_of(hw::account(sys, w), Stage::memory_io) - 1e6 / 0.8 * 2 * 1.05e-12, 1e-18);
    sys.devices[0].set("power", P(0.1, "W"));
    s.check("link: and 0.1 W while up for the second of the run", stage_of(hw::account(sys, w), Stage::memory_io) - (2.625e-6 + 0.1), 1e-15);
    sys.devices[0].carries = "outputs";
    s.check("link: carrying the outputs, 800 bits", stage_of(hw::account(sys, w), Stage::memory_io) - (800 / 0.8 * 2 * 1.05e-12 + 0.1), 1e-15);
  }
  {
    System sys = base(290);
    hw::set(sys.operation, "utilisation", P(0.5, "1"));
    Device h = dev("thermostat", "heater");
    h.set("conductance", P(0.5, "W/K"));
    h.set("setpoint", P(310, "K"));
    sys.devices.push_back(h);
    const auto a = hw::account(sys, w);
    s.check("heater: 0.5 W/K × (310 − 290) K over the second it runs", stage_of(a, Stage::drive) - 10, 1e-12);
    s.check("heater: and over the second it waits, at idle (u = 1/2)", stage_of(a, Stage::idle) - 10, 1e-12);
    s.require("heater: its account is exact", a.exact);
    System warm = sys;
    hw::set(warm.environment, "ambient_temperature", P(300, "K"));
    s.check("heater: a warmer room halves it", stage_of(hw::account(warm, w), Stage::drive) - 5, 1e-12);
    hw::set(warm.environment, "ambient_temperature", P(320, "K"));
    s.check("heater: a room above the setpoint asks nothing of it", stage_of(hw::account(warm, w), Stage::drive), 1e-15);
    const auto sw = hw::sweep(sys, w, hw::Rule::none, "environment.ambient_temperature", {280, 290, 300, 310});
    s.check("sweep: the heater's draw falls by 2 × 0.5 W/K per kelvin, waiting included", (sw[0].mid - sw[1].mid) - 10, 1e-12);
    s.check("sweep: nothing at the setpoint", sw[3].mid, 1e-15);
  }
  {
    // a refrigerator by Carnot: a core dissipating 1 J at 4 K, a room at 300 K, a tenth of Carnot
    System sys = base();
    sys.zones.push_back({"cold", "4 K", false, P(4, "K")});
    Device c = dev("core", "core");
    c.zone = "cold";
    sys.devices.push_back(c);
    Device f = dev("fridge", "refrigerator");
    f.cools = "cold";
    f.set("carnot_fraction", P(0.1, "1"));
    sys.devices.push_back(f);
    Workload wc = w;
    wc.core_energy = 1;
    const auto a = hw::account(sys, wc);
    s.check("refrigerator: 1 J × 296/4 / 0.1", stage_of(a, Stage::cooling) - 740, 1e-10);
    s.check("refrigerator: its floor, Carnot's 74 J", a.at(Stage::cooling).floor->lo - 74, 1e-11);
    s.check("refrigerator: its zone's heat", a.zones[0].id == "cold" ? a.zones[0].heat.lo - 1 : 1.0, 1e-15);
    sys.devices[1].parameters.clear();
    sys.devices[1].set("specific_power", P(500, "1"));
    s.check("refrigerator: 1 J × 500 W/W", stage_of(hw::account(sys, wc), Stage::cooling) - 500, 1e-10);
    hw::set(sys.environment, "ambient_temperature", P(310, "K"));
    sys.devices[1].parameters.clear();
    sys.devices[1].set("carnot_fraction", P(0.1, "1"));
    s.check("refrigerator: a warmer room costs it more, 306/4 / 0.1", stage_of(hw::account(sys, wc), Stage::cooling) - 765, 1e-10);
  }
  {
    // Carnot composes: 1 mJ at 0.1 K lifted to a still at 4 K, and all of it to the room at 300 K, at fraction one
    System sys = base();
    sys.zones.push_back({"mxc", "the mixing chamber", false, P(0.1, "K")});
    sys.zones.push_back({"still", "the 4 K stage", false, P(4, "K")});
    Device c = dev("core", "core");
    c.zone = "mxc";
    sys.devices.push_back(c);
    Device warm = dev("pulse", "refrigerator");  // listed first: the order is the account's to find
    warm.cools = "still";
    warm.set("carnot_fraction", P(1, "1"));
    sys.devices.push_back(warm);
    Device cold = dev("dilution", "refrigerator");
    cold.cools = "mxc", cold.rejects_to = "still";
    cold.set("carnot_fraction", P(1, "1"));
    sys.devices.push_back(cold);
    Workload wc = w;
    wc.core_energy = 1e-3;
    const auto a = hw::account(sys, wc);
    const double one_stage = 1e-3 * (300 - 0.1) / 0.1;
    s.check("cryostat: two ideal stages cost one ideal stage from 0.1 K to 300 K", rel(stage_of(a, Stage::cooling), one_stage), 1e-12);
    const auto still = std::find_if(a.zones.begin(), a.zones.end(), [](const hw::ZoneReport& z) { return z.id == "still"; });
    s.check("cryostat: the still receives the heat and the work of the stage below", rel(still->heat.lo, 1e-3 * 4 / 0.1), 1e-12);
  }
  {
    // a constant input power with its capacity
    System sys = base();
    hw::set(sys.operation, "utilisation", P(0.5, "1"));
    sys.zones.push_back({"cold", "4.2 K", false, P(4.2, "K")});
    Device c = dev("core", "core");
    c.zone = "cold";
    sys.devices.push_back(c);
    Device f = dev("pulse", "refrigerator");
    f.cools = "cold";
    f.set("input_power", P(1e4, "W"));
    f.set("capacity", P(1.5, "W"));
    sys.devices.push_back(f);
    Workload wc = w;
    wc.core_energy = 1;
    const auto a = hw::account(sys, wc);
    s.check("refrigerator: 10 kW while the substrate runs", stage_of(a, Stage::cooling) - 1e4, 1e-9);
    s.check("refrigerator: and while it waits, at idle (on all the time)", stage_of(a, Stage::idle) - 1e4, 1e-9);
    s.require("refrigerator: 1 J over 2 s, 0.5 W, within its 1.5 W", a.device_faults.empty());
    wc.core_energy = 4;
    s.require("refrigerator: 4 J over 2 s is 2 W, beyond its capacity: a fault", hw::account(sys, wc).device_faults.size() == 1);
  }
  {
    // a source, a pump, a generic device, supplies, PUE, count, embodied energy
    System sys = base();
    Device c = dev("core", "core");
    sys.devices.push_back(c);
    Device src = dev("laser", "source");
    src.set("efficiency", P(0.25, "1"));
    sys.devices.push_back(src);
    Workload wc = w;
    wc.core_energy = 1;
    s.check("source: a core of 1 J fed at 25 % loses 3 J, at drive", stage_of(hw::account(sys, wc), Stage::drive) - 3, 1e-14);
    System p = base();
    Device pump = dev("syringe", "pump");
    pump.set("pressure", P(1e5, "Pa"));
    pump.set("flow", P(1e-6, "m3/s"));
    pump.set("efficiency", P(0.2, "1"));
    p.devices.push_back(pump);
    s.check("pump: 1 bar × 1 mL/s / 0.2 for a second", stage_of(hw::account(p, w), Stage::drive) - 0.5, 1e-14);
    {
      // Several drives in one system: one of role "run" takes the run's delivered power, the others their own.
      System dd = base();
      Device bias = dev("bias", "drive");
      bias.role = "run";
      bias.set("power", P(5, "W"));  // ignored while the run gives its power
      Device heaters = dev("heaters", "drive");
      heaters.set("power", P(2, "W"));
      Device bare = dev("bare", "drive");  // no power of its own: the run's
      dd.devices = {bias, heaters};
      Workload wd = w;
      wd.delivered_power = 1;
      s.check("drives: the run's 1 W and the heaters' declared 2 W, over the second it runs", stage_of(hw::account(dd, wd), Stage::drive) - 3, 1e-14);
      s.check("drives: with no delivered power from the run, the bias takes its declared 5 W", stage_of(hw::account(dd, w), Stage::drive) - 7, 1e-14);
      dd.devices.push_back(bare);
      s.check("drives: a drive with no power of its own takes the run's", stage_of(hw::account(dd, wd), Stage::drive) - 4, 1e-14);
      Device wrong = dev("wrong", "drive");
      wrong.role = "output";
      System dw = base();
      dw.devices = {wrong};
      bool refused = false;
      try { hw::account(dw, w); } catch (const std::invalid_argument&) { refused = true; }
      s.require("drives: a drive's role is \"run\" or none", refused);
    }
    {
      // A cold zone that no refrigerator cools is named, its cooling not booked in silence.
      System cz = base();
      cz.zones.push_back({"cold", "a cold plate", false, P(4, "K")});
      Device core = dev("core", "core");
      core.zone = "cold";
      core.set("power", P(1e-3, "W"));
      cz.devices = {core};
      const auto a = hw::account(cz, w);
      const bool named = std::any_of(a.device_faults.begin(), a.device_faults.end(), [](const std::string& f) { return f.rfind("zone cold:", 0) == 0; });
      s.require("a zone held below the ambient with heat and no refrigerator is named, and cooling is missing",
                named && std::find(a.missing.begin(), a.missing.end(), Stage::cooling) != a.missing.end());
    }
    System g = base();
    Device gen = dev("box", "generic");
    gen.stage = Stage::control;
    gen.set("energy_per_result", P(2, "J"));
    gen.set("power", P(3, "W"));
    gen.set("efficiency", P(0.5, "1"));
    g.devices.push_back(gen);
    s.check("generic: (2 J + 3 W × 1 s) / 0.5", stage_of(hw::account(g, w), Stage::control) - 10, 1e-13);
    System q = base();
    hw::set(q.environment, "pue", P(1.5, "1"));
    Device ctl = dev("fpga", "controller");
    ctl.set("power", P(10, "W"));
    ctl.fed_by = "vrm";
    q.devices.push_back(ctl);
    Device vrm = dev("vrm", "supply");
    vrm.set("efficiency", P(0.9, "1"));
    vrm.fed_by = "psu";
    q.devices.push_back(vrm);
    Device psu = dev("psu", "supply");
    psu.set("efficiency", P(0.92, "1"));
    q.devices.push_back(psu);
    Device reagent = dev("reagent", "consumable");
    reagent.set("energy", P(7, "J"));
    q.devices.push_back(reagent);
    const auto aq = hw::account(q, w);
    s.check("supplies: 10 W through 0.9 and 0.92, at PUE 1.5", stage_of(aq, Stage::control) - 1.5 * 10 / (0.9 * 0.92), 1e-12);
    s.check("supplies: the losses booked with what they feed", aq.device("fpga")->losses.lo - 1.5 * 10 * (1 / (0.9 * 0.92) - 1), 1e-12);
    s.check("PUE: does not touch what a run uses up", stage_of(aq, Stage::consumables) - 7, 1e-14);
    s.require("supplies: a supply alone books no stage of its own", std::find(aq.missing.begin(), aq.missing.end(), Stage::idle) != aq.missing.end());
    System k = base();
    hw::set(k.operation, "utilisation", P(1, "1"));
    Device four = dev("adc", "converter");
    four.role = "output";
    four.set("fom", P(5e-15, "J/step"));
    four.set("bits", P(8, "bit"));
    four.set("count", P(4, "1"));
    four.set("embodied", P(1e6, "J"));
    four.set("lifetime", P(1e6, "s"));
    k.devices.push_back(four);
    const auto ak = hw::account(k, w);
    s.check("count: four ADCs", stage_of(ak, Stage::readout) - 4 * 100 * 5e-15 * 256, 1e-24);
    s.check("embodied: 1 MJ over 1e6 results of a second each, four units", stage_of(ak, Stage::embodied) - 4, 1e-12);
  }
  {
    // laws
    System sys = base(310);
    Device c = dev("leak", "generic");
    c.stage = Stage::control;
    Quantity q = P(1, "W");
    q.law = hw::Law{hw::Law::Kind::exponential, "ambient_temperature", 300, 10, 0, 0};
    c.set("power", q);
    sys.devices.push_back(c);
    s.check("law: a leakage doubling every 10 K, 1 W at 300 K, at 310 K", stage_of(hw::account(sys, w), Stage::control) - 2, 1e-13);
    hw::Law ar{hw::Law::Kind::arrhenius, "zone", 300, 0, 0, 0.5};
    const double ev = physis::units::si::elementary_charge / physis::units::si::boltzmann;
    s.check("law: Arrhenius at 0.5 eV from 300 K to 320 K", rel(ar.factor(320), std::exp(-0.5 * ev * (1.0 / 320 - 1.0 / 300))), 1e-14);
    hw::Law lin{hw::Law::Kind::linear, "zone", 300, 0, -0.01, 0};
    s.check("law: a linear law is clipped at zero", lin.factor(500), 0);
  }

  // ---- Proposition 2: exact where nothing is mixed ----
  calx::random::Stream rng(20261211, 7, 0, 0);
  struct Spec {
    std::string kind, key;
    double lo, hi;
    const char* unit;
    std::string role;
  };
  const std::vector<Spec> specs{
      {"core", "power", 1e-6, 10, "W", ""},
      {"converter", "fom", 1e-15, 1e-12, "J/step", "output"},
      {"converter", "bits", 2, 14, "bit", "output"},
      {"detector", "energy_per_sample", 1e-14, 1e-9, "J/sample", ""},
      {"detector", "efficiency", 0.05, 1, "1", ""},
      {"memory", "energy_per_bit", 1e-14, 1e-11, "J/bit", ""},
      {"link", "energy_per_bit", 1e-13, 1e-10, "J/bit", ""},
      {"link", "payload_efficiency", 0.5, 1, "1", ""},
      {"drive", "power", 1e-3, 10, "W", ""},
      {"drive", "efficiency", 0.05, 1, "1", ""},
      {"controller", "power", 1e-3, 100, "W", ""},
      {"standby", "power", 1e-3, 100, "W", ""},
      {"verifier", "energy", 1e-9, 1e-3, "J", ""},
      {"consumable", "energy", 1e-6, 1, "J", ""},
      {"fabrication", "energy", 1e3, 1e9, "J", ""},
  };
  auto draw = [&](double lo, double hi, bool interval) {
    auto one = [&] { return hi / lo > 100 ? std::exp(rng.uniform(std::log(lo), std::log(hi))) : rng.uniform(lo, hi); };
    double x = one(), y = interval ? one() : x;
    if (x > y) std::swap(x, y);
    return Interval{x, y};
  };
  int failures = 0, mixed_found = 0, checked = 0;
  for (int trial = 0; trial < 200; trial++) {
    System sys = base();
    sys.zones.push_back({"cold", "cold", false, {draw(1, 80, rng.uniform(0, 1) < 0.5), hw::Grade::C, "K", "", "", std::nullopt}});
    hw::set(sys.environment, "ambient_temperature", {draw(280, 320, rng.uniform(0, 1) < 0.5), hw::Grade::C, "K", "", "", std::nullopt});
    hw::set(sys.environment, "pue", {draw(1, 2, rng.uniform(0, 1) < 0.5), hw::Grade::C, "1", "", "", std::nullopt});
    hw::set(sys.operation, "utilisation", {draw(0.05, 1, rng.uniform(0, 1) < 0.5), hw::Grade::C, "1", "", "", std::nullopt});
    Device core = dev("core", "core");
    core.zone = rng.uniform(0, 1) < 0.5 ? "cold" : "room";
    sys.devices.push_back(core);
    int n_int = 0;
    for (std::size_t j = 0; j < specs.size(); j++) {
      if (rng.uniform(0, 1) < 0.5) continue;
      const Spec& sp = specs[j];
      Device* d = nullptr;
      for (auto& x : sys.devices)
        if (x.kind == sp.kind) d = &x;
      if (!d) {
        sys.devices.push_back(dev(sp.kind + std::to_string(j), sp.kind));
        d = &sys.devices.back();
        d->role = sp.role;
        if (rng.uniform(0, 1) < 0.3) d->zone = "cold";
      }
      const bool interval = n_int < 8 && rng.uniform(0, 1) < 0.6;
      n_int += interval;
      d->set(sp.key, {draw(sp.lo, sp.hi, interval), hw::Grade::C, sp.unit, "", "", std::nullopt});
    }
    if (rng.uniform(0, 1) < 0.6) {
      Device f = dev("fridge", "refrigerator");
      f.cools = "cold";
      f.set("carnot_fraction", {draw(0.01, 0.5, rng.uniform(0, 1) < 0.5), hw::Grade::C, "1", "", "", std::nullopt});
      sys.devices.push_back(f);
    }
    if (rng.uniform(0, 1) < 0.5) {
      Device psu = dev("psu", "supply");
      psu.set("efficiency", {draw(0.7, 0.98, rng.uniform(0, 1) < 0.5), hw::Grade::C, "1", "", "", std::nullopt});
      sys.devices.push_back(psu);
      for (auto& d : sys.devices)
        if (d.kind == "controller" || d.kind == "drive") d.fed_by = "psu";
    }
    Workload wq;
    wq.duration = std::exp(rng.uniform(std::log(1e-6), std::log(1.0)));
    wq.samples_in = std::floor(rng.uniform(0, 1000));
    wq.samples_out = std::floor(rng.uniform(0, 1000));
    wq.memory_bits = std::floor(rng.uniform(0, 1e6));
    wq.core_energy = rng.uniform(0, 1) < 0.5 ? std::exp(rng.uniform(std::log(1e-12), std::log(1.0))) : -1;
    const auto a = hw::account(sys, wq);
    if (!a.exact) {
      mixed_found++;
      continue;
    }
    // every corner of the variables with intervals
    std::vector<std::string> ids;
    for (const auto& v : a.variables)
      if (!v.value.point() && (v.plus || v.minus)) ids.push_back(v.id);
    if (ids.size() > 12) continue;
    checked++;
    double lo = INFINITY, hi = -INFINITY;
    for (std::size_t m = 0; m < (std::size_t{1} << ids.size()); m++) {
      System t = sys;
      std::vector<std::pair<std::string, double>> at;
      for (std::size_t j = 0; j < ids.size(); j++) {
        const Interval box = std::find_if(a.variables.begin(), a.variables.end(), [&](const hw::VariableReport& v) { return v.id == ids[j]; })->value;
        at.push_back({ids[j], (m >> j & 1) ? box.hi : box.lo});
      }
      // hold each variable at its corner value
      for (const auto& [id, x] : at) {
        if (id.rfind("environment.", 0) == 0) {
          for (auto& [k, q] : t.environment)
            if ("environment." + k == id) q.value = Interval{x};
        } else if (id.rfind("operation.", 0) == 0) {
          for (auto& [k, q] : t.operation)
            if ("operation." + k == id) q.value = Interval{x};
        } else if (id.rfind("zone.", 0) == 0) {
          for (auto& z : t.zones)
            if ("zone." + z.id + ".temperature" == id) z.temperature.value = Interval{x};
        } else {
          for (auto& d : t.devices)
            for (auto& [k, q] : d.parameters)
              if ("device." + d.id + "." + k == id) q.value = Interval{x};
        }
      }
      const auto at_corner = hw::account(t, wq);
      lo = std::min(lo, at_corner.total.lo), hi = std::max(hi, at_corner.total.hi);
    }
    if (rel(a.total.lo, lo) > 1e-9 || rel(a.total.hi, hi) > 1e-9) failures++;
    if (!(a.inner.lo == a.total.lo && a.inner.hi == a.total.hi)) failures++;
  }
  s.require("Proposition 2: with nothing mixed, the total is the least and greatest over every corner (random systems)", failures == 0,
            std::to_string(failures) + " failures in " + std::to_string(checked) + " systems checked at every corner; " + std::to_string(mixed_found) + " had a mixed variable");

  // ---- mixed variables: a heater and a refrigerator meet one ambient ----
  {
    System sys = base();
    hw::set(sys.environment, "ambient_temperature", I(285, 315, "K"));
    hw::set(sys.operation, "utilisation", P(0.5, "1"));
    sys.zones.push_back({"cold", "77 K", false, P(77, "K")});
    sys.zones.push_back({"bench", "the chip's mount", false, P(318, "K")});
    Device h = dev("thermostat", "heater");
    h.zone = "bench";
    h.set("conductance", I(0.3, 0.6, "W/K"));
    sys.devices.push_back(h);
    Device c = dev("core", "core");
    c.zone = "cold";
    sys.devices.push_back(c);
    Device f = dev("stirling", "refrigerator");
    f.cools = "cold";
    f.set("carnot_fraction", I(0.1, 0.2, "1"));
    f.set("heat_leak", P(2, "W"));
    sys.devices.push_back(f);
    Workload wc = w;
    wc.core_energy = 5;
    const auto coarse = hw::account(sys, wc, hw::Rule::none, hw::Registry::builtin(), 4);
    const auto fine = hw::account(sys, wc, hw::Rule::none, hw::Registry::builtin(), 256);
    s.require("mixed: the ambient temperature is named mixed, the account an enclosure",
              !fine.exact && fine.mixed.size() == 1 && fine.mixed[0] == "environment.ambient_temperature");
    s.require("mixed: the inner interval lies within the enclosure", fine.total.lo <= fine.inner.lo && fine.inner.hi <= fine.total.hi);
    s.require("mixed: more cells tighten it", fine.total.lo >= coarse.total.lo && fine.total.hi <= coarse.total.hi && fine.total.width() < coarse.total.width());
    // the true range by brute force over the ambient and the corners of the rest
    double tlo = INFINITY, thi = -INFINITY;
    int outside = 0;
    for (int i = 0; i <= 600; i++) {
      const double T = 285 + 30.0 * i / 600;
      for (int m = 0; m < 4; m++) {
        System t = sys;
        hw::set(t.environment, "ambient_temperature", P(T, "K"));
        t.devices[0].set("conductance", P((m & 1) ? 0.6 : 0.3, "W/K"));
        t.devices[2].set("carnot_fraction", P((m & 2) ? 0.2 : 0.1, "1"));
        t.devices[2].set("heat_leak", P(2, "W"));
        const double tot = hw::account(t, wc).total.lo;
        tlo = std::min(tlo, tot), thi = std::max(thi, tot);
        if (!fine.total.contains(tot, 1e-12)) outside++;
      }
    }
    s.require("mixed: every sampled total lies within the enclosure", outside == 0);
    s.check("mixed: the enclosure's low end is within 1 % of the true least", (tlo - fine.total.lo) / tlo, 0.01);
    s.check("mixed: the inner interval's low end is within 0.1 % of it", (fine.inner.lo - tlo) / tlo, 1e-3);
  }

  // ---- the translation of eleven-stage profiles ----
  {
    using oh_key = overheads::Key;
    namespace oh = overheads;
    const std::vector<oh_key> pool{oh_key::dac_bits, oh_key::dac_fom, oh_key::input_energy, oh_key::input_efficiency, oh_key::core_power, oh_key::core_energy_per_operation,
                                   oh_key::adc_bits, oh_key::adc_fom, oh_key::detector_energy, oh_key::detector_efficiency, oh_key::photon_energy, oh_key::memory_bits,
                                   oh_key::memory_energy_per_bit, oh_key::drive_power, oh_key::drive_efficiency, oh_key::core_efficiency, oh_key::control_power,
                                   oh_key::calibration_energy, oh_key::results_per_calibration, oh_key::cold_temperature, oh_key::hot_temperature, oh_key::carnot_fraction,
                                   oh_key::heat_at_cold_fraction, oh_key::heat_leak, oh_key::consumable_energy, oh_key::reuse_runs, oh_key::consumable_gibbs,
                                   oh_key::idle_power, oh_key::utilisation, oh_key::verification_energy, oh_key::fabrication_energy, oh_key::materials_energy,
                                   oh_key::lifetime, oh_key::pue, oh_key::target_error, oh_key::success_probability, oh_key::confidence, oh_key::temperature};
    auto range = [](oh_key key) -> std::pair<double, double> {
      switch (key) {
        case oh_key::dac_bits: case oh_key::adc_bits: return {2, 12};
        case oh_key::input_efficiency: case oh_key::detector_efficiency: case oh_key::drive_efficiency: case oh_key::core_efficiency:
        case oh_key::carnot_fraction: case oh_key::utilisation: case oh_key::success_probability: return {0.02, 1.0};
        case oh_key::heat_at_cold_fraction: return {0.01, 1};
        case oh_key::confidence: return {0.5, 0.99};
        case oh_key::pue: return {1, 2.5};
        case oh_key::reuse_runs: case oh_key::results_per_calibration: return {1, 1e4};
        case oh_key::cold_temperature: return {0.01, 290};
        case oh_key::hot_temperature: case oh_key::temperature: return {280, 320};
        case oh_key::lifetime: return {1e3, 1e9};
        case oh_key::target_error: return {0.01, 0.5};
        case oh_key::photon_energy: return {1e-20, 1e-18};
        default: return {1e-15, 1e-1};
      }
    };
    int mismatches = 0, floors = 0, missing = 0, compared = 0;
    std::string first;
    for (int trial = 0; trial < 300; trial++) {
      oh::Profile p;
      for (oh_key key : pool) {
        if (rng.uniform(0, 1) < 0.5) continue;
        const auto [a0, a1] = range(key);
        const Interval v = draw(a0, a1, rng.uniform(0, 1) < 0.5);
        p.set(key, {v, std::string(oh::unit_of(key)), oh::Grade::C, "random", ""});
      }
      Workload wq;
      wq.duration = std::exp(rng.uniform(std::log(1e-9), std::log(1.0)));
      wq.samples_in = std::floor(rng.uniform(0, 1000));
      wq.samples_out = std::floor(rng.uniform(0, 1000));
      wq.bits_in = std::floor(rng.uniform(0, 8000)), wq.bits_out = std::floor(rng.uniform(0, 8000));
      wq.erased_bits = std::floor(rng.uniform(0, 1e4));
      wq.precision = rng.uniform(0, 1) < 0.3 ? rng.uniform(0.001, 0.1) : -1;
      wq.run_error = rng.uniform(0, 1);
      wq.operations = rng.uniform(0, 1) < 0.5 ? std::floor(rng.uniform(0, 1e6)) : -1;
      wq.core_energy = rng.uniform(0, 1) < 0.4 ? std::exp(rng.uniform(std::log(1e-12), 0.0)) : -1;
      wq.delivered_power = rng.uniform(0, 1) < 0.3 ? rng.uniform(0, 1) : -1;
      wq.memory_bits = rng.uniform(0, 1) < 0.5 ? std::floor(rng.uniform(0, 1e6)) : -1;
      wq.success = rng.uniform(0, 1) < 0.3 ? rng.uniform(0.05, 1) : -1;
      oh::Rule rule = oh::Rule::none;
      const double r = rng.uniform(0, 1);
      if (r < 0.3 && p.has(oh_key::target_error)) rule = oh::Rule::averaging;
      else if (r < 0.6 && (wq.success >= 0 || p.has(oh_key::success_probability))) rule = oh::Rule::success;
      const auto old = oh::account(p, wq, rule);
      const auto neu = hw::account(hw::from_profile(p), wq, rule);
      compared++;
      bool bad = rel(old.total.lo, neu.total.lo) > 1e-12 || rel(old.total.hi, neu.total.hi) > 1e-12 || !neu.exact;
      bad = bad || old.repetitions.lo != neu.repetitions.lo || old.repetitions.hi != neu.repetitions.hi;
      for (std::size_t k = 0; k < 11; k++) {
        const auto& so = old.stages[k];
        const auto& sn = neu.stages[k];
        if (rel(so.energy.lo, sn.energy.lo) > 1e-12 || rel(so.energy.hi, sn.energy.hi) > 1e-12 || so.present != sn.present) {
          if (first.empty()) first = std::string(oh::name(so.stage)) + " in trial " + std::to_string(trial);
          bad = true;
        }
        if (so.floor.has_value() != sn.floor.has_value() || (so.floor && (rel(so.floor->lo, sn.floor->lo) > 1e-12 || rel(so.floor->hi, sn.floor->hi) > 1e-12))) {
          if (first.empty()) first = "the floor of " + std::string(oh::name(so.stage)) + " in trial " + std::to_string(trial);
          floors++;
        }
      }
      if (old.missing != neu.missing) missing++;
      if (bad) mismatches++;
    }
    s.require("translation: on 300 random profiles the system's stages, total and repetitions are the profile's", mismatches == 0,
              std::to_string(mismatches) + " of " + std::to_string(compared) + (first.empty() ? "" : "; first: " + first));
    s.require("translation: and every stage's floor", floors == 0, std::to_string(floors));
    s.require("translation: and the same stages missing", missing == 0, std::to_string(missing));
  }

  // ---- refusals ----
  auto refused = [&](const std::function<void(System&)>& spoil) {
    System sys = base();
    sys.devices.push_back(dev("core", "core"));
    spoil(sys);
    try {
      (void)hw::account(sys, w);
    } catch (const std::invalid_argument&) {
      return true;
    }
    return false;
  };
  s.require("refusal: a kind no model holds", refused([](System& t) { t.devices.push_back(dev("x", "flux-capacitor")); }));
  s.require("refusal: a parameter the kind does not read", refused([](System& t) { t.devices[0].set("fom", P(1e-15)); }));
  s.require("refusal: a parameter out of range", refused([](System& t) {
    Device d = dev("eta", "drive");
    d.set("efficiency", P(1.5, "1"));
    t.devices.push_back(d);
  }));
  s.require("refusal: a parameter in the wrong unit", refused([](System& t) { t.devices[0].set("power", P(1, "mW")); }));
  s.require("refusal: a feed from what is no supply", refused([](System& t) {
    Device d = dev("ctl", "controller");
    d.fed_by = "core";
    t.devices.push_back(d);
  }));
  s.require("refusal: supplies in a cycle", refused([](System& t) {
    Device a = dev("a", "supply"), b = dev("b", "supply");
    a.fed_by = "b", b.fed_by = "a";
    t.devices.push_back(a), t.devices.push_back(b);
  }));
  s.require("refusal: two refrigerators on one zone", refused([](System& t) {
    t.zones.push_back({"cold", "", false, P(4, "K")});
    Device a = dev("a", "refrigerator"), b = dev("b", "refrigerator");
    a.cools = b.cools = "cold";
    a.set("carnot_fraction", P(0.1, "1")), b.set("carnot_fraction", P(0.1, "1"));
    t.devices.push_back(a), t.devices.push_back(b);
  }));
  s.require("refusal: a generic device with no stage", refused([](System& t) {
    Device g = dev("g", "generic");
    g.set("power", P(1, "W"));
    t.devices.push_back(g);
  }));
  s.require("refusal: a law reading a condition the environment does not declare", refused([](System& t) {
    Quantity q = P(1, "W");
    q.law = hw::Law{hw::Law::Kind::linear, "humidity", 0.5, 0, 0.1, 0};
    t.devices[0].set("power", q);
  }));
  return s.done();
}
