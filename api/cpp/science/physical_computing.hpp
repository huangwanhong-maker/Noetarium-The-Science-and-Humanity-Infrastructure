// The physical-computing domain composed for works (ADR 0223): its simulators run as experiments, and the energy of a
// verified result booked with every overhead beside its physical floors.
//
// A request is {"op": …}:
//
//   catalogue                  the experiments this engine holds, with their parameters
//   run {experiment, params}   one run: values, series, fields, the claims it tests, the workload of a result
//   account {profile, workload, rule?, baseline?, baseline_workload?, latency?, ceiling?, utilisations?}
//                              the account of a verified result (computer::overheads), and against a matched digital
//                              baseline, the ratio at the wall plug and at the core alone
//   run_account {experiment, params, profile, baseline?, …}
//                              a run and its account in one
//   keys                       the parameters an energy profile may declare: unit, direction, admissible range, stage
//   kinds                      the kinds of device a system may use, with their inputs (computer/hardware, ADR 0224)
//   translate {profile}        the system of devices whose account is the profile's
//   sweep {system, workload | experiment and params, variable, values, rule?}
//                              the account as one variable of a system (the ambient temperature, a device's parameter)
//                              is held at each value in turn
//   floors {temperature, bits, wavelength, precision, cold}
//                              the physical floors, for a page that draws them as a ladder
//
// Wherever a request names a profile it may instead name a system ("system": noetarium.hardware/1, and
// "baseline_system" for the baseline, which declares its "rate" as a profile does); the account is then the hardware
// account (computer/hardware/account.hpp), its JSON a superset of the profile's.
//
// A profile is `noetarium.energy-profile/1`: {"id", "title", "parameters": {key: {"value": x | [lo, hi], "grade":
// "A" | "B" | "C", "source", "unit"?, "reason"?}}, "rate"?: {"value", "source"}}; the data library of profiles is the
// domain's (domains/physical-computing/profiles/), read by the work and sent whole, so that the engine reads no file.
// The baseline's workload, where not given, is made from the run's: the operations the run says a digital machine
// needs, at the baseline's declared rate, moving the bits the run says (or its inputs and outputs once).
#pragma once

#include "json.hpp"
#include "physical_computing/experiment.hpp"
#include "physical_computing/hardware.hpp"

#include <physical_computing/computer/overheads.hpp>

#include <chrono>
#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::physical_computing {

inline Json interval_json(oh::Interval v) { return Json::array({Json(v.lo), Json(v.hi)}); }

inline oh::Grade grade_named(const std::string& g) {
  if (g == "A") return oh::Grade::A;
  if (g == "B") return oh::Grade::B;
  if (g == "C" || g.empty()) return oh::Grade::C;
  throw std::invalid_argument("a grade is A, B or C, not " + g);
}

inline oh::Interval interval_from(const Json& v, const std::string& what) {
  if (v.is_number()) return {v.as_number()};
  if (v.is_array() && v.size() == 2) {
    const double lo = v[0].as_number(), hi = v[1].as_number();
    if (!std::isfinite(lo) || !std::isfinite(hi) || lo > hi) throw std::invalid_argument(what + ": an interval [lo, hi] with lo ≤ hi");
    return {lo, hi};
  }
  throw std::invalid_argument(what + ": a number or an interval [lo, hi]");
}

inline oh::Profile profile_from(const Json& j) {
  if (!j.is_object()) throw std::invalid_argument("a profile is an object");
  oh::Profile p;
  p.id = j["id"].text(), p.title = j["title"].text();
  const Json& params = j["parameters"];
  if (!params.is_object()) throw std::invalid_argument("the profile " + p.id + " has no parameters");
  for (const auto& [k, v] : params.as_object()) {
    const auto key = oh::key_named(k);
    if (!key) throw std::invalid_argument("the profile " + p.id + " names an unknown parameter " + k);
    oh::Parameter q;
    q.value = interval_from(v.is_object() ? v["value"] : v, "the profile " + p.id + "'s " + k);
    if (v.is_object()) {
      q.grade = grade_named(v["grade"].text("C"));
      q.source = v["source"].text();
      q.reason = v["reason"].text();
      q.unit = v["unit"].text(std::string(oh::unit_of(*key)));
      if (!v["unit"].is_null() && q.unit != oh::unit_of(*key))
        throw std::invalid_argument("the profile " + p.id + "'s " + k + " is in " + q.unit + ", not " + std::string(oh::unit_of(*key)));
    } else {
      q.unit = std::string(oh::unit_of(*key));
    }
    try {
      p.set(*key, q);
    } catch (const std::invalid_argument&) {
      const auto [lo, hi] = oh::admissible(*key);
      throw std::invalid_argument("the profile " + p.id + "'s " + k + " must lie in [" + Json::number_text(lo) + ", " + Json::number_text(hi) + "]");
    }
  }
  return p;
}

inline oh::Rule rule_named(const std::string& r) {
  if (r == "averaging") return oh::Rule::averaging;
  if (r == "success") return oh::Rule::success;
  if (r == "none" || r.empty()) return oh::Rule::none;
  throw std::invalid_argument("the repetitions are none, averaging or success, not " + r);
}

inline const char* stage_of(oh::Key k) {
  using K = oh::Key;
  switch (k) {
    case K::dac_bits: case K::dac_fom: case K::input_energy: case K::input_efficiency: return "encoding";
    case K::core_energy_per_operation: case K::core_power: return "core";
    case K::adc_bits: case K::adc_fom: case K::detector_energy: case K::photon_energy: case K::detector_efficiency: return "readout";
    case K::memory_bits: case K::memory_energy_per_bit: return "memory_io";
    case K::drive_power: case K::drive_efficiency: case K::core_efficiency: return "drive";
    case K::control_power: case K::calibration_energy: case K::results_per_calibration: return "control";
    case K::cold_temperature: case K::hot_temperature: case K::carnot_fraction: case K::heat_at_cold_fraction: case K::heat_leak: return "cooling";
    case K::consumable_energy: case K::reuse_runs: case K::consumable_gibbs: return "consumables";
    case K::idle_power: case K::utilisation: return "idle";
    case K::verification_energy: return "verification";
    case K::fabrication_energy: case K::materials_energy: case K::lifetime: return "embodied";
    case K::pue: return "facility";
    case K::target_error: case K::confidence: case K::success_probability: return "accuracy";
    case K::temperature: return "substrate";
  }
  return "";
}

inline Json keys_json() {
  Json out = Json::array();
  for (oh::Key k : oh::all_keys) {
    const auto [lo, hi] = oh::admissible(k);
    out.push(Json::object({{"key", std::string(oh::name(k))}, {"unit", std::string(oh::unit_of(k))}, {"direction", oh::direction(k)},
                           {"lo", lo}, {"hi", std::isfinite(hi) ? Json(hi) : Json()}, {"stage", stage_of(k)}}));
  }
  return out;
}

inline Json to_json(const oh::Account& a, const oh::Profile& p) {
  Json stages = Json::array();
  for (const auto& r : a.stages) {
    Json reads = Json::array();
    for (auto k : r.reads) reads.push(std::string(oh::name(k)));
    Json gap;
    if (r.floor && r.present) {
      const oh::Interval f = *r.floor;
      if (f.lo > 0) gap = Json::array({Json(r.energy.lo / f.hi), f.hi > 0 ? Json(r.energy.hi / f.lo) : Json()});
    }
    stages.push(Json::object({{"stage", std::string(oh::name(r.stage))},
                              {"boundary", std::string(::physical_computing::computer::name(oh::boundary(r.stage)))},
                              {"present", r.present},
                              {"energy", interval_json(r.energy)},
                              {"mid", r.energy.mid()},
                              {"floor", r.floor ? interval_json(*r.floor) : Json()},
                              {"floor_law", r.floor_law},
                              {"floor_physical", r.physical},
                              {"gap", gap},
                              {"detail", r.detail},
                              {"reads", reads},
                              {"below_floor", r.below_floor},
                              {"reason", r.reason},
                              {"electrical", oh::electrical(r.stage)}}));
  }
  Json tornado = Json::array();
  for (const auto& t : a.tornado) {
    const auto* q = p.find(t.key);
    tornado.push(Json::object({{"key", std::string(oh::name(t.key))}, {"low", t.low}, {"high", t.high},
                               {"log_swing", std::isfinite(t.log_swing) ? Json(t.log_swing) : Json()},
                               {"grade", q ? std::string(oh::name(q->grade)) : std::string("")}, {"source", q ? q->source : std::string()},
                               {"value", q ? interval_json(q->value) : Json()}}));
  }
  Json missing = Json::array(), faults = Json::array();
  for (auto s : a.missing) missing.push(std::string(oh::name(s)));
  for (auto s : a.faults) faults.push(std::string(oh::name(s)));
  Json params = Json::array();
  for (const auto& [k, q] : p.entries())
    params.push(Json::object({{"key", std::string(oh::name(k))}, {"value", interval_json(q.value)}, {"unit", q.unit},
                              {"grade", std::string(oh::name(q.grade))}, {"source", q.source}, {"reason", q.reason},
                              {"stage", stage_of(k)}, {"direction", oh::direction(k)}}));
  auto finite = [](oh::Interval v) { return std::isfinite(v.hi) ? interval_json(v) : Json(); };
  return Json::object({{"profile", p.id},
                       {"title", p.title},
                       {"stages", stages},
                       {"total", interval_json(a.total)},
                       {"total_mid", a.total.mid()},
                       {"core", interval_json(a.core)},
                       {"overheads", interval_json(a.overheads)},
                       {"floor", interval_json(a.floor)},
                       {"repetitions", interval_json(a.repetitions)},
                       {"rule", std::string(oh::name(a.rule))},
                       {"pue", interval_json(a.pue)},
                       {"core_share", interval_json(a.core_share)},
                       {"overhead_factor", finite(a.overhead_factor)},
                       {"dominant", a.has_dominant ? std::string(oh::name(a.dominant)) : std::string()},  // "" when every stage is nought
                       {"robustly_dominant", a.robustly_dominant},
                       {"declared_share", a.declared_share},
                       {"missing", missing},
                       {"faults", faults},
                       {"tornado", tornado},
                       {"parameters", params}});
}

// The digital baseline's workload made from the run's, or none (with the reason) when the run does not say what a
// digital machine needs.
inline std::optional<oh::Workload> baseline_workload(const oh::Workload& w, const Json& baseline, std::string& why) {
  if (!(w.digital_operations > 0)) {
    why = "the run does not say how many operations a digital machine needs for the same result";
    return std::nullopt;
  }
  const double rate = baseline["rate"]["value"].as_number();
  if (!(rate > 0)) {
    why = "the baseline declares no rate of operations";
    return std::nullopt;
  }
  oh::Workload b;
  b.operations = w.digital_operations;
  b.duration = w.digital_operations / rate;
  b.memory_bits = w.digital_memory_bits >= 0 ? w.digital_memory_bits : w.bits_in + w.bits_out;
  b.bits_in = w.bits_in, b.bits_out = w.bits_out;
  b.source = "made from the run: " + Json::number_text(w.digital_operations) + " operations at " + Json::number_text(rate) + " per second";
  return b;
}

// One side's account: a profile's (overheads.hpp) or a system's (hardware/account.hpp), in one shape.
struct Booked {
  Json json;
  oh::Interval total, core;
  std::vector<std::string> missing;
  std::string id;
};

inline Booked book_profile(const oh::Profile& p, const oh::Workload& w, oh::Rule rule) {
  const oh::Account a = oh::account(p, w, rule);
  Booked b{to_json(a, p), a.total, a.core, {}, p.id};
  for (auto x : a.missing) b.missing.push_back(std::string(oh::name(x)));
  return b;
}

inline Booked book_system(const hw::System& s, const oh::Workload& w, oh::Rule rule, std::size_t cells) {
  const hw::Account a = hw::account(s, w, rule, hw::Registry::builtin(), cells);
  Booked b{to_json(a, s), a.total, a.core, {}, s.id};
  for (auto x : a.missing) b.missing.push_back(std::string(oh::name(x)));
  return b;
}

// The repetitions are booked only where the run and the declaration say what they need; otherwise none, and why.
inline oh::Rule bookable(oh::Rule rule, const oh::Workload& w, bool has_target, bool has_success, std::string& unbooked) {
  if (rule == oh::Rule::averaging && (!(w.run_error >= 0) || !has_target))
    unbooked = !(w.run_error >= 0) ? "the run gives no error to average" : "the declaration gives no target error";
  if (rule == oh::Rule::success && !(w.success >= 0) && !has_success) unbooked = "neither the run nor the declaration gives a probability of success";
  return unbooked.empty() ? rule : oh::Rule::none;
}

inline std::vector<double> numbers(const Json& j) {
  std::vector<double> out;
  if (j.is_array())
    for (const auto& u : j.as_array()) out.push_back(u.as_number());
  return out;
}

inline Json utilisation_curve(const Json& side, bool is_system, const oh::Workload& w, oh::Rule rule, const std::vector<double>& us) {
  Json curve = Json::array();
  if (is_system) {
    for (const auto& pt : hw::sweep(system_from(side), w, rule, "operation.utilisation", us)) curve.push(Json::array({Json(pt.value), Json(pt.mid)}));
  } else {
    for (const auto& [u, e] : oh::over_utilisation(profile_from(side), w, rule, us)) curve.push(Json::array({Json(u), Json(e)}));
  }
  return curve;
}

inline Json account_answer(const Json& r, const oh::Workload& w) {
  const bool is_system = r["system"].is_object();
  const std::size_t cells = r["cells"].is_number() ? static_cast<std::size_t>(r["cells"].as_number()) : 4096;
  oh::Rule rule = rule_named(r["rule"].text("none"));
  std::string unbooked;
  Booked a;
  if (is_system) {
    const hw::System s = system_from(r["system"]);
    rule = bookable(rule, w, hw::find(s.operation, "target_error") != nullptr, hw::find(s.operation, "success_probability") != nullptr, unbooked);
    a = book_system(s, w, rule, cells);
  } else {
    const oh::Profile p = profile_from(r["profile"]);
    rule = bookable(rule, w, p.has(oh::Key::target_error), p.has(oh::Key::success_probability), unbooked);
    a = book_profile(p, w, rule);
  }
  Json out = Json::object({{"account", a.json}, {"workload", to_json(w)}});
  if (!unbooked.empty()) out.set("repetitions_unbooked", unbooked);
  const std::vector<double> us = numbers(r["utilisations"]);
  if (!us.empty()) out.set("utilisation", utilisation_curve(is_system ? r["system"] : r["profile"], is_system, w, rule, us));
  const bool base_system = r["baseline_system"].is_object();
  if (base_system || r["baseline"].is_object()) {
    const Json& side = base_system ? r["baseline_system"] : r["baseline"];
    std::string why;
    std::optional<oh::Workload> bw;
    if (r["baseline_workload"].is_object()) bw = workload_from(r["baseline_workload"]);
    else bw = baseline_workload(w, side, why);
    const std::string base_id = side["id"].text();
    if (!bw) {
      out.set("comparison", Json::object({{"baseline", base_id}, {"verdict", "unknown"}, {"why", why}}));
    } else {
      const Booked b = base_system ? book_system(system_from(side), *bw, oh::Rule::none, cells) : book_profile(profile_from(side), *bw, oh::Rule::none);
      const double latency = r["latency"].is_number() ? r["latency"].as_number() : 0.0;
      const double ceiling = r["ceiling"].is_number() ? r["ceiling"].as_number() : std::numeric_limits<double>::infinity();
      Json cmp = Json::object({{"baseline", b.id}, {"baseline_account", b.json}, {"baseline_workload", to_json(*bw)}});
      if (a.total.lo > 0 && b.total.lo > 0) {
        const auto c = oh::compare(a.total, b.total, latency, ceiling);
        cmp.set("ratio", interval_json(c.ratio));
        cmp.set("verdict", std::string(oh::name(c.verdict)));
        // A missing stage can only add energy to its side. So a substrate found superior with stages of its own missing,
        // or inferior against a baseline with stages missing, or tied with either incomplete, is so only on what is
        // declared; inferior with the substrate incomplete, or superior with the baseline incomplete, stands.
        Json sm = Json::array(), bm = Json::array();
        for (const auto& x : a.missing) sm.push(x);
        for (const auto& x : b.missing) bm.push(x);
        cmp.set("substrate_missing", sm);
        cmp.set("baseline_missing", bm);
        const bool provisional = (c.verdict == oh::Verdict::superior && !a.missing.empty()) || (c.verdict == oh::Verdict::inferior && !b.missing.empty()) ||
                                 (c.verdict == oh::Verdict::tie && (!a.missing.empty() || !b.missing.empty()));
        cmp.set("standing", provisional ? "on what is declared" : "complete");
        // at the core alone: what a report of the primitive shows
        if (a.core.lo > 0 && b.core.lo > 0) {
          const oh::Interval cr = b.core / a.core;
          cmp.set("core_ratio", interval_json(cr));
          cmp.set("core_verdict", cr.lo > 1 ? "superior" : cr.hi < 1 ? "inferior" : (cr.lo == 1 && cr.hi == 1) ? "tie" : "undecided");
        }
      } else {
        cmp.set("verdict", "unknown");
        cmp.set("why", "an account with no energy at its low end cannot be compared");
      }
      if (!us.empty()) cmp.set("utilisation", utilisation_curve(side, base_system, *bw, oh::Rule::none, us));
      out.set("comparison", cmp);
    }
  }
  return out;
}

inline Json sweep_answer(const Json& r, const oh::Workload& w) {
  const hw::System s = system_from(r["system"]);
  const std::string var = r["variable"].text("environment.ambient_temperature");
  const std::vector<double> values = numbers(r["values"]);
  if (values.empty()) throw std::invalid_argument("sweep: the values to hold the variable at");
  std::string unbooked;
  const oh::Rule rule = bookable(rule_named(r["rule"].text("none")), w, hw::find(s.operation, "target_error") != nullptr,
                                 hw::find(s.operation, "success_probability") != nullptr, unbooked);
  const std::size_t cells = r["cells"].is_number() ? static_cast<std::size_t>(r["cells"].as_number()) : 256;
  Json pts = Json::array();
  for (const auto& p : hw::sweep(s, w, rule, var, values, hw::Registry::builtin(), cells)) {
    Json st = Json::object();
    for (std::size_t k = 0; k < oh::all_stages.size(); k++) st.set(std::string(oh::name(oh::all_stages[k])), p.stages[k]);
    pts.push(Json::object({{"value", p.value}, {"total", interval_json(p.total)}, {"inner", interval_json(p.inner)}, {"mid", p.mid}, {"exact", p.exact}, {"stages", st}}));
  }
  return Json::object({{"variable", var}, {"points", pts}, {"workload", to_json(w)}});
}

inline Json floors_answer(const Json& r) {
  const double T = r["temperature"].is_number() ? r["temperature"].as_number() : 300.0;
  const double lambda = r["wavelength"].is_number() ? r["wavelength"].as_number() : 1550e-9;
  const double eps = r["precision"].is_number() ? r["precision"].as_number() : 0.01;
  const double cold = r["cold"].is_number() ? r["cold"].as_number() : 4.0;
  if (!(T > 0) || !(lambda > 0) || !(eps > 0) || !(cold > 0)) throw std::invalid_argument("floors: positive temperature, wavelength, precision and cold stage");
  const double hv = physis::units::si::planck * physis::units::si::speed_of_light / lambda;
  Json bits = Json::array();
  for (int b = 1; b <= 16; b++)
    bits.push(Json::object({{"bits", b}, {"adc", oh::adc_floor(T, b)}, {"shot", oh::shot_noise_floor(hv, b)}, {"shannon", oh::shannon_floor(T, b)}}));
  return Json::object({{"temperature", T},
                       {"landauer", oh::shannon_floor(T, 1)},
                       {"photon", hv},
                       {"tur", physis::statistical_mechanics::precision_cost_bound(T, eps)},
                       {"precision", eps},
                       {"carnot_per_joule", cold < T ? oh::carnot_work(1.0, cold, T) : 0.0},
                       {"cold", cold},
                       {"by_bits", bits},
                       {"laws", Json::object({{"landauer", "k_B T ln 2 per bit erased (Landauer 1961), and per bit carried through thermal noise (Shannon 1949)"},
                                              {"adc", "8 k_B T · SNR per conversion, SNR = 1.5 · 4^b (Murmann 2008)"},
                                              {"shot", "SNR(b) photons of h ν per reading (shot noise)"},
                                              {"tur", "2 k_B T / ε² for a current read to relative precision ε (Barato and Seifert 2015)"},
                                              {"carnot", "(T_hot − T_cold) / T_cold per joule lifted (Carnot 1824)"}})}});
}

inline Json run_answer(const Experiment& e, const Json& params) {
  const Args args(e.params, params);
  const auto t0 = std::chrono::steady_clock::now();
  Result res = e.run(args);
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  if (res.workload.source.empty()) res.workload.source = e.id;
  Json given = Json::object();
  for (const auto& [k, v] : args.all()) given.set(k, v);
  return Json::object({{"experiment", describe(e)}, {"params", given}, {"result", to_json(res)}, {"seconds", seconds}});
}

inline Json answer(const Json& r, const Catalogue& c) {
  const std::string op = r["op"].text();
  if (op == "catalogue") {
    Json list = Json::array();
    for (const auto& e : c.list()) list.push(describe(e));
    return Json::object({{"experiments", list}});
  }
  if (op == "keys") return Json::object({{"keys", keys_json()}});
  if (op == "kinds") return Json::object({{"kinds", kinds_json()}});
  if (op == "translate") {
    Json sys = system_json(hw::from_profile(profile_from(r["profile"])));
    if (r["profile"]["rate"].is_object()) sys.set("rate", r["profile"]["rate"]);  // a baseline's rate of operations travels with it
    return Json::object({{"system", sys}});
  }
  if (op == "sweep") {
    if (r["experiment"].is_string()) {
      const Experiment& e = c.get(r["experiment"].text());
      Json run = run_answer(e, r["params"]);
      Json out = sweep_answer(r, workload_from(run["result"]["workload"]));
      out.set("experiment", r["experiment"].text());
      return out;
    }
    return sweep_answer(r, workload_from(r["workload"]));
  }
  if (op == "floors") return floors_answer(r);
  if (op == "account") return account_answer(r, workload_from(r["workload"]));
  if (op == "run") return run_answer(c.get(r["experiment"].text()), r["params"]);
  if (op == "run_account") {
    const Experiment& e = c.get(r["experiment"].text());
    Json run = run_answer(e, r["params"]);
    const oh::Workload w = workload_from(run["result"]["workload"]);
    Json req = r;
    if (!req.has("rule")) req.set("rule", e.rule);
    run.set("energy", account_answer(req, w));
    return run;
  }
  throw std::invalid_argument("no operation named " + op);
}

}  // namespace science::physical_computing
