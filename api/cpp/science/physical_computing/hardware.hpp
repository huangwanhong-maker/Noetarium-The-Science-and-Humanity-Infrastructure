// Systems of devices in JSON, for the hardware account (computer/hardware/; ADR 0224).
//
// A system is `noetarium.hardware/1`:
//
//   {"format": "noetarium.hardware/1", "id", "title", "about", "substrate"?,
//    "environment": {"ambient_temperature": Q, "pue": Q, "temperature": Q, <any condition a law reads>: Q},
//    "operation": {"utilisation": Q, "target_error": Q, "confidence": Q, "success_probability": Q},
//    "zones": [{"id", "title", "temperature": "ambient" | Q}],
//    "devices": [{"id", "kind", "title"?, "preset"?, "zone"?, "fed_by"?, "stage"?, "role"?, "carries"?, "supplies"?,
//                 "cools"?, "rejects_to"?, "always_on"?, "reason"?, "parameters": {key: Q}}]}
//
// with a quantity Q a number, an interval [lo, hi], or {"value", "grade", "unit", "source", "reason", "law"}, and a law
// {"kind": "exponential" | "linear" | "arrhenius", "of": "zone" | <condition>, "at", "doubling" | "coefficient" |
// "activation_energy"}. "substrate" names the profile the system opens into devices, so that every experiment declaring
// that profile may run on it. Presets are resolved before a system is sent (science.physical_computing.resolve): the
// engine reads no file.
#pragma once

#include "../json.hpp"
#include "experiment.hpp"

#include <physical_computing/computer/hardware/account.hpp>

#include <cmath>
#include <stdexcept>
#include <string>

namespace science::physical_computing {

namespace hw = ::physical_computing::computer::hardware;

inline Json interval_text(oh::Interval v) { return Json::array({Json(v.lo), Json(v.hi)}); }
inline Json finite_or_null(double x) { return std::isfinite(x) ? Json(x) : Json(); }
inline Json interval_finite(oh::Interval v) { return std::isfinite(v.lo) && std::isfinite(v.hi) ? interval_text(v) : Json(); }

inline oh::Grade grade_of(const std::string& g) {
  if (g == "A") return oh::Grade::A;
  if (g == "B") return oh::Grade::B;
  if (g == "C" || g.empty()) return oh::Grade::C;
  throw std::invalid_argument("a grade is A, B or C, not " + g);
}

inline oh::Interval interval_of(const Json& v, const std::string& what) {
  if (v.is_number()) return {v.as_number()};
  if (v.is_array() && v.size() == 2) {
    const double lo = v[0].as_number(), hi = v[1].as_number();
    if (!std::isfinite(lo) || !std::isfinite(hi) || lo > hi) throw std::invalid_argument(what + ": an interval [lo, hi] with lo ≤ hi");
    return {lo, hi};
  }
  throw std::invalid_argument(what + ": a number or an interval [lo, hi]");
}

inline hw::Law law_from(const Json& j, const std::string& what) {
  hw::Law l;
  const auto k = hw::law_kind_named(j["kind"].text("exponential"));
  if (!k) throw std::invalid_argument(what + ": a law is exponential, linear or arrhenius, not " + j["kind"].text());
  l.kind = *k;
  l.of = j["of"].text("zone");
  if (j["at"].is_number()) l.at = j["at"].as_number();
  if (j["doubling"].is_number()) l.doubling = j["doubling"].as_number();
  if (j["coefficient"].is_number()) l.coefficient = j["coefficient"].as_number();
  if (j["activation_energy"].is_number()) l.activation = j["activation_energy"].as_number();
  l.validate(what);
  return l;
}

inline Json law_json(const hw::Law& l) {
  Json j = Json::object({{"kind", std::string(l.kind_name())}, {"of", l.of}, {"at", l.at}});
  if (l.kind == hw::Law::Kind::exponential) j.set("doubling", l.doubling);
  if (l.kind == hw::Law::Kind::linear) j.set("coefficient", l.coefficient);
  if (l.kind == hw::Law::Kind::arrhenius) j.set("activation_energy", l.activation);
  return j;
}

inline hw::Quantity quantity_from(const Json& v, const std::string& what) {
  hw::Quantity q;
  q.value = interval_of(v.is_object() ? v["value"] : v, what);
  if (v.is_object()) {
    q.grade = grade_of(v["grade"].text("C"));
    q.unit = v["unit"].text(), q.source = v["source"].text(), q.reason = v["reason"].text();
    if (v["law"].is_object()) q.law = law_from(v["law"], what);
  }
  return q;
}

inline Json quantity_json(const hw::Quantity& q) {
  Json j = Json::object({{"value", q.value.point() ? Json(q.value.lo) : interval_text(q.value)}, {"grade", std::string(oh::name(q.grade))}, {"unit", q.unit}, {"source", q.source}});
  if (!q.reason.empty()) j.set("reason", q.reason);
  if (q.law) j.set("law", law_json(*q.law));
  return j;
}

inline hw::Quantities quantities_from(const Json& j, const std::string& what) {
  hw::Quantities out;
  if (j.is_null()) return out;
  if (!j.is_object()) throw std::invalid_argument(what + " is an object of quantities");
  for (const auto& [k, v] : j.as_object()) out.emplace_back(k, quantity_from(v, what + "'s " + k));
  return out;
}

inline Json quantities_json(const hw::Quantities& qs) {
  Json j = Json::object();
  for (const auto& [k, q] : qs) j.set(k, quantity_json(q));
  return j;
}

inline hw::System system_from(const Json& j) {
  if (!j.is_object()) throw std::invalid_argument("a system is an object");
  if (j.has("format") && j["format"].text() != "noetarium.hardware/1") throw std::invalid_argument("a system is noetarium.hardware/1, not " + j["format"].text());
  hw::System s;
  s.id = j["id"].text(), s.title = j["title"].text(), s.about = j["about"].text(), s.substrate = j["substrate"].text();
  s.environment = quantities_from(j["environment"], "the environment");
  s.operation = quantities_from(j["operation"], "the operation");
  if (j["zones"].is_array())
    for (const auto& z : j["zones"].as_array()) {
      hw::Zone zone;
      zone.id = z["id"].text(), zone.title = z["title"].text();
      const Json& t = z["temperature"];
      if (t.is_null() || (t.is_string() && t.text() == "ambient")) zone.follows_ambient = true;
      else zone.follows_ambient = false, zone.temperature = quantity_from(t, "the zone " + zone.id + "'s temperature");
      s.zones.push_back(zone);
    }
  if (!j["devices"].is_array()) throw std::invalid_argument("the system " + s.id + " has no devices");
  for (const auto& d : j["devices"].as_array()) {
    hw::Device dev;
    dev.id = d["id"].text(), dev.kind = d["kind"].text(), dev.title = d["title"].text(), dev.preset = d["preset"].text();
    dev.zone = d["zone"].text("room");
    dev.fed_by = d["fed_by"].text(), dev.role = d["role"].text(), dev.carries = d["carries"].text(), dev.supplies = d["supplies"].text();
    dev.cools = d["cools"].text(), dev.rejects_to = d["rejects_to"].text(), dev.reason = d["reason"].text();
    if (d["stage"].is_string()) {
      const auto st = hw::stage_named(d["stage"].text());
      if (!st) throw std::invalid_argument("the device " + dev.id + " books to " + d["stage"].text() + ", which is none of the eleven stages");
      dev.stage = *st;
    }
    if (d["always_on"].is_bool()) dev.always_on = d["always_on"].as_bool();
    dev.parameters = quantities_from(d["parameters"], "the device " + dev.id);
    s.devices.push_back(std::move(dev));
  }
  return s;
}

inline Json system_json(const hw::System& s) {
  Json zones = Json::array(), devices = Json::array();
  for (const auto& z : s.zones)
    zones.push(Json::object({{"id", z.id}, {"title", z.title}, {"temperature", z.follows_ambient ? Json(std::string("ambient")) : quantity_json(z.temperature)}}));
  for (const auto& d : s.devices) {
    Json j = Json::object({{"id", d.id}, {"kind", d.kind}});
    auto opt = [&](const char* k, const std::string& v) {
      if (!v.empty()) j.set(k, v);
    };
    opt("title", d.title), opt("preset", d.preset);
    if (d.zone != "room") j.set("zone", d.zone);
    opt("fed_by", d.fed_by), opt("role", d.role), opt("carries", d.carries), opt("supplies", d.supplies), opt("cools", d.cools), opt("rejects_to", d.rejects_to), opt("reason", d.reason);
    if (d.stage) j.set("stage", std::string(oh::name(*d.stage)));
    if (d.always_on) j.set("always_on", *d.always_on);
    j.set("parameters", quantities_json(d.parameters));
    devices.push(j);
  }
  return Json::object({{"format", "noetarium.hardware/1"}, {"id", s.id}, {"title", s.title}, {"about", s.about}, {"substrate", s.substrate},
                       {"environment", quantities_json(s.environment)}, {"operation", quantities_json(s.operation)}, {"zones", zones}, {"devices", devices}});
}

// The kinds a system may use, with their inputs.
inline Json kinds_json(const hw::Registry& reg = hw::Registry::builtin()) {
  Json out = Json::array();
  for (const hw::Model* m : reg.all()) {
    Json inputs = Json::array();
    auto add = [&](const hw::Input& i, bool common) {
      inputs.push(Json::object({{"key", i.key}, {"unit", i.unit}, {"direction", i.direction}, {"lo", i.lo}, {"hi", finite_or_null(i.hi)}, {"about", i.about}, {"common", common}}));
    };
    for (const auto& i : m->inputs()) add(i, false);
    for (const auto& i : hw::common_inputs()) add(i, true);
    // the stage a device of the kind books to by default, and by role where its role decides it (a converter's DAC
    // encodes, its ADC reads out)
    hw::Device in, outp;
    in.kind = outp.kind = std::string(m->kind()), in.role = "input", outp.role = "output";
    Json k = Json::object({{"kind", std::string(m->kind())}, {"about", std::string(m->about())}, {"stage", std::string(oh::name(m->stage(in)))},
                           {"electrical", m->electrical(in)}, {"inputs", inputs}});
    if (m->stage(in) != m->stage(outp))
      k.set("stage_by_role", Json::object({{"input", std::string(oh::name(m->stage(in)))}, {"output", std::string(oh::name(m->stage(outp)))}}));
    out.push(k);
  }
  return out;
}

// The account in the shape of the eleven-stage account's JSON, and what a system adds: devices, zones, variables,
// whether the interval is exact.
inline Json to_json(const hw::Account& a, const hw::System& s) {
  auto direction = [](const hw::VariableReport& v) { return v.plus > 0 && v.minus > 0 ? 0 : v.minus > 0 ? -1 : 1; };
  auto stage_of_var = [&](const std::string& id) -> std::string {
    if (id.rfind("device.", 0) == 0) {
      for (const auto& d : a.devices)
        if (id.rfind("device." + d.id + ".", 0) == 0) return std::string(oh::name(d.stage));
    }
    return id.substr(0, id.find('.'));
  };
  Json stages = Json::array();
  for (const auto& r : a.stages) {
    Json gap;
    if (r.floor && r.present && r.floor->lo > 0) gap = Json::array({Json(r.energy.lo / r.floor->hi), r.floor->hi > 0 ? Json(r.energy.hi / r.floor->lo) : Json()});
    Json devs = Json::array();
    for (const auto& d : r.devices) devs.push(d);
    stages.push(Json::object({{"stage", std::string(oh::name(r.stage))},
                              {"boundary", std::string(::physical_computing::computer::name(oh::boundary(r.stage)))},
                              {"present", r.present},
                              {"energy", interval_text(r.energy)},
                              {"mid", r.energy.mid()}, {"at_midpoints", a.stages_mid[&r - &a.stages[0]]},
                              {"floor", r.floor ? interval_text(*r.floor) : Json()},
                              {"floor_law", r.floor_law},
                              {"floor_physical", r.physical},
                              {"gap", gap},
                              {"detail", r.detail},
                              {"reads", devs},
                              {"devices", devs},
                              {"below_floor", r.below_floor},
                              {"reason", r.reason},
                              {"electrical", oh::electrical(r.stage)}}));
  }
  Json devices = Json::array();
  for (const auto& d : a.devices) {
    Json reads = Json::array();
    for (const auto& k : d.reads) reads.push(k);
    const hw::Device* sd = s.device(d.id);  // what the drawing of the system needs beyond the report: roles and the zones a refrigerator joins
    devices.push(Json::object({{"id", d.id}, {"kind", d.kind}, {"title", d.title}, {"preset", d.preset}, {"zone", d.zone}, {"fed_by", d.fed_by},
                               {"role", sd ? sd->role : std::string()}, {"cools", sd ? sd->cools : std::string()}, {"rejects_to", sd ? sd->rejects_to : std::string()},
                               {"stage", std::string(oh::name(d.stage))}, {"electrical", d.electrical}, {"always_on", d.always_on}, {"present", d.present},
                               {"energy", interval_text(d.energy)}, {"waiting", interval_text(d.waiting)}, {"embodied", interval_text(d.embodied)},
                               {"losses", interval_text(d.losses)}, {"total", interval_text(d.total)}, {"mid", d.mid}, {"heat", interval_text(d.heat)},
                               {"floor", d.floor ? interval_text(*d.floor) : Json()}, {"floor_law", d.floor_law}, {"detail", d.detail},
                               {"reason", d.reason}, {"fault", d.fault}, {"reads", reads}, {"declared", d.declared}}));
  }
  Json zones = Json::array();
  for (const auto& z : a.zones)
    zones.push(Json::object({{"id", z.id}, {"title", z.title}, {"follows_ambient", z.follows_ambient}, {"temperature", interval_text(z.temperature)},
                             {"heat", interval_text(z.heat)}, {"cooled_by", z.cooled_by}}));
  Json params = Json::array();
  for (const auto& v : a.variables)
    params.push(Json::object({{"key", v.id}, {"value", interval_text(v.value)}, {"unit", v.unit}, {"grade", std::string(oh::name(v.grade))}, {"source", v.source},
                              {"reason", v.reason}, {"stage", stage_of_var(v.id)}, {"direction", direction(v)}, {"mixed", v.mixed()}, {"law", v.law},
                              {"uses", v.plus + v.minus}}));
  Json tornado = Json::array();
  for (const auto& t : a.tornado) {
    const hw::VariableReport* v = nullptr;
    for (const auto& x : a.variables)
      if (x.id == t.variable) v = &x;
    tornado.push(Json::object({{"key", t.variable}, {"low", t.low}, {"high", t.high}, {"log_swing", finite_or_null(t.log_swing)},
                               {"grade", v ? std::string(oh::name(v->grade)) : std::string()}, {"source", v ? v->source : std::string()},
                               {"value", v ? interval_text(v->value) : Json()}}));
  }
  Json missing = Json::array(), faults = Json::array(), device_faults = Json::array(), mixed = Json::array();
  for (auto x : a.missing) missing.push(std::string(oh::name(x)));
  for (auto x : a.faults) faults.push(std::string(oh::name(x)));
  for (const auto& x : a.device_faults) device_faults.push(x);
  for (const auto& x : a.mixed) mixed.push(x);
  return Json::object({{"profile", s.id},
                       {"system", s.id},
                       {"title", s.title},
                       {"stages", stages},
                       {"total", interval_text(a.total)},
                       {"total_mid", a.total_mid},
                       {"inner", interval_text(a.inner)},
                       {"exact", a.exact},
                       {"mixed", mixed},
                       {"cells", static_cast<double>(a.cells)},
                       {"core", interval_text(a.core)},
                       {"overheads", interval_text(a.overheads)},
                       {"floor", interval_text(a.floor)},
                       {"repetitions", interval_text(a.repetitions)},
                       {"rule", std::string(oh::name(a.rule))},
                       {"pue", interval_text(a.pue)},
                       {"core_share", interval_text(a.core_share)},
                       {"overhead_factor", interval_finite(a.overhead_factor)},
                       {"dominant", a.has_dominant ? std::string(oh::name(a.dominant)) : std::string()},
                       {"robustly_dominant", a.robustly_dominant},
                       {"declared_share", a.declared_share},
                       {"missing", missing},
                       {"faults", faults},
                       {"device_faults", device_faults},
                       {"tornado", tornado},
                       {"parameters", params},
                       {"devices", devices},
                       {"zones", zones}});
}

}  // namespace science::physical_computing
