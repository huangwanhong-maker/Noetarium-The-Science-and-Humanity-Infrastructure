// Scrutiny of a law over JSON (ADR 0211): `legislation::scrutiny` read from and written to the document `noetarium.scrutiny/1`.
//
//   scrutiny            a whole declaration (world, law, variants, histories, criteria, strategies) scrutinised: every outcome,
//                       each criterion's envelope and standing in its own space with the theories its space establishes, the
//                       relations between variants, the frontier, the covering relation, the loopholes and the digest
//   scrutiny_example    the invented relief on tips, as a declaration (to read and change) and, with `run`, scrutinised
//   scrutiny_strategies the strategies of emergence and the measures this engine knows
//
// A declaration names its strategies by the registry's names with settings; a measure by its kind with its parameters. Values are
// written as their spaces print them, and reals also as numbers. A request that names something unknown is refused with what is
// known.

#pragma once

#include "json.hpp"

#include <legislation/scrutiny/examples.hpp>

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::scrutiny_api {

using science::Json;
namespace ls = legislation::scrutiny;
namespace he = hermeneia::evaluation;

namespace detail {
inline double num(const Json& j, const char* key, double fallback) {
  const Json& v = j[key];
  return v.is_number() ? v.as_number() : fallback;
}
inline bool flag(const Json& j, const char* key, bool fallback) {
  const Json& v = j[key];
  return v.is_bool() ? v.as_bool() : fallback;
}
inline std::vector<std::string> strings(const Json& j) {
  std::vector<std::string> out;
  if (j.is_array())
    for (const auto& x : j.as_array()) out.push_back(x.text());
  return out;
}
inline std::vector<double> numbers(const Json& j) {
  std::vector<double> out;
  if (j.is_array())
    for (const auto& x : j.as_array()) out.push_back(x.as_number());
  return out;
}
// A pair given as ["a", "b"] or as {"<first>": "a", "<second>": "b"}.
inline std::pair<std::string, std::string> pair(const Json& j, const char* first, const char* second) {
  if (j.is_array()) return {j[std::size_t{0}].text(), j[std::size_t{1}].text()};
  return {j[first].text(), j[second].text()};
}
inline std::vector<std::pair<std::string, std::string>> pairs(const Json& j, const char* first, const char* second) {
  std::vector<std::pair<std::string, std::string>> out;
  if (j.is_array())
    for (const auto& x : j.as_array()) out.push_back(pair(x, first, second));
  return out;
}
inline ls::Protocol protocol(const std::string& s) {
  using P = ls::Protocol;
  if (s.empty() || s == "logit") return P::logit;
  if (s == "replicator") return P::replicator;
  if (s == "best_response") return P::best_response;
  if (s == "bnn") return P::bnn;
  if (s == "smith") return P::smith;
  throw std::invalid_argument("science::scrutiny: no protocol " + s + " (logit, replicator, best_response, bnn, smith)");
}
inline std::string protocol_name(ls::Protocol p) { return nomos::games::dynamics::name(p); }
inline ls::Settings settings(const Json& j) {
  ls::Settings s;
  if (j.is_object())
    for (const auto& [k, v] : j.as_object())
      if (v.is_number()) s[k] = v.as_number();
  return s;
}
inline Json real_or_null(double x) { return std::isfinite(x) ? Json(x) : Json(nullptr); }
}  // namespace detail

// ---- Reading a declaration --------------------------------------------------------------------------------------------------------

inline ls::World read_world(const Json& j) {
  ls::World w;
  w.id = j["id"].text();
  for (const auto& k : j["kinds"].as_array()) {
    ls::Kind x;
    x.id = k["id"].text(), x.label = k["label"].text(x.id), x.mass = detail::num(k, "mass", 1);
    x.actions = detail::strings(k["actions"]), x.base = detail::numbers(k["base"]);
    x.scruple = detail::num(k, "scruple", 0), x.protocol = detail::protocol(k["protocol"].text()), x.rate = detail::num(k, "rate", 1);
    w.kinds.push_back(x);
  }
  if (j["interactions"].is_array())
    for (const auto& i : j["interactions"].as_array())
      w.interactions.push_back({i["kind"].text(), i["action"].text(), i["other_kind"].text(), i["other_action"].text(), detail::num(i, "weight", 0), i["note"].text()});
  const Json& e = j["enforcement"];
  if (e.is_object()) {
    if (e["capacity"].is_number()) w.enforcement.capacity = e["capacity"].as_number();
    w.enforcement.floor = detail::num(e, "floor", 0);
  }
  w.eta = detail::num(j, "eta", 0.05);
  return w;
}

inline ls::Rule read_rule(const Json& r) {
  ls::Rule x;
  x.id = r["id"].text(), x.provision = r["provision"].text(), x.text = r["text"].text();
  x.kind = r["kind"].text(), x.action = r["action"].text();
  x.when = detail::pairs(r["when"], "term", "reading");
  x.prohibits = detail::flag(r, "prohibits", false), x.transfer = detail::num(r, "transfer", 0), x.sanction = detail::num(r, "sanction", 0);
  if (r["quantities"].is_object())
    for (const auto& [q, v] : r["quantities"].as_object()) x.quantities[q] = v.as_number();
  return x;
}

inline ls::Law read_law(const Json& j) {
  ls::Law L;
  L.id = j["id"].text(), L.title = j["title"].text(L.id);
  if (j["terms"].is_array())
    for (const auto& t : j["terms"].as_array()) L.terms.push_back({t["id"].text(), t["text"].text(), detail::strings(t["readings"]), detail::strings(t["holders"])});
  if (j["rules"].is_array())
    for (const auto& r : j["rules"].as_array()) L.rules.push_back(read_rule(r));
  if (j["arguments"].is_array())
    for (const auto& a : j["arguments"].as_array()) L.arguments.push_back({a["id"].text(), a["term"].text(), a["reading"].text(), a["canon"].text(), a["text"].text()});
  L.canon_order = detail::pairs(j["canon_order"], "weaker", "stronger");
  L.undercuts = detail::pairs(j["undercuts"], "attacker", "attacked");
  return L;
}

inline ls::Amendment read_amendment(const Json& a) {
  ls::Amendment x;
  const std::string op = a["op"].text();
  if (op == "fix") x.op = ls::Amendment::Op::fix;
  else if (op == "add_reading") x.op = ls::Amendment::Op::add_reading;
  else if (op == "drop") x.op = ls::Amendment::Op::drop;
  else if (op == "add") x.op = ls::Amendment::Op::add;
  else if (op == "set") x.op = ls::Amendment::Op::set;
  else throw std::invalid_argument("science::scrutiny: no amendment " + op + " (fix, add_reading, drop, add, set)");
  x.target = a["target"].text(), x.value = a["value"].text(), x.number = detail::num(a, "number", 0), x.words = a["words"].text();
  if (a["rule"].is_object()) x.rule = read_rule(a["rule"]);
  return x;
}

inline ls::MeasureDecl read_measure(const Json& m) {
  ls::MeasureDecl d;
  d.kind = m["kind"].text(), d.quantity = m["quantity"].text(), d.unit = m["unit"].text();
  d.kinds = detail::strings(m["kinds"]), d.outside = detail::strings(m["outside"]);
  d.conduct = detail::pairs(m["conduct"], "kind", "action");
  d.threshold = detail::num(m, "threshold", d.threshold), d.tol = detail::num(m, "tol", d.tol), d.resolution = detail::num(m, "resolution", d.resolution);
  if (m["likeness"].is_array())
    for (const auto& b : m["likeness"].as_array()) d.likeness.push_back(detail::strings(b));
  d.cuts = detail::numbers(m["cuts"]), d.levels = detail::strings(m["levels"]);
  return d;
}

inline he::SetOrder read_order(const std::string& s) {
  if (s.empty() || s == "both") return he::SetOrder::both;
  if (s == "best") return he::SetOrder::best;
  if (s == "worst") return he::SetOrder::worst;
  if (s == "every") return he::SetOrder::every;
  throw std::invalid_argument("science::scrutiny: no set order " + s + " (best, worst, both, every)");
}
inline std::string order_name(he::SetOrder o) {
  switch (o) {
    case he::SetOrder::best: return "best";
    case he::SetOrder::worst: return "worst";
    case he::SetOrder::both: return "both";
    case he::SetOrder::every: return "every";
  }
  return "both";
}

inline ls::Scrutiny read(const Json& j) {
  ls::Scrutiny S;
  S.world = read_world(j["world"]);
  S.law = read_law(j["law"]);
  if (j["variants"].is_array())
    for (const auto& v : j["variants"].as_array()) {
      ls::Variant x{v["id"].text(), v["label"].text(v["id"].text()), {}};
      if (v["amendments"].is_array())
        for (const auto& a : v["amendments"].as_array()) x.amendments.push_back(read_amendment(a));
      S.variants.push_back(x);
    }
  if (j["histories"].is_array())
    for (const auto& h : j["histories"].as_array()) {
      ls::History x{h["id"].text(), h["label"].text(), {}};
      for (const auto& row : h["state"].as_array()) x.state.push_back(detail::numbers(row));
      S.histories.push_back(x);
    }
  for (const auto& c : j["criteria"].as_array()) {
    const std::string better = c["better"].text("greater");
    if (better != "greater" && better != "lesser") throw std::invalid_argument("science::scrutiny: better is greater or lesser");
    std::optional<std::string> threshold;
    if (c["threshold"].is_string()) threshold = c["threshold"].as_string();
    S.criteria.push_back(ls::criterion(S.world, c["id"].text(), c["purpose"].text(), c["declared_by"].text(), read_measure(c["measure"]),
                                       better == "greater" ? he::Better::greater : he::Better::lesser, read_order(c["order"].text()), threshold,
                                       static_cast<std::size_t>(detail::num(c, "tier", 0)), detail::flag(c, "compared", true), detail::flag(c, "of_purpose", false)));
  }
  const auto reg = ls::Strategies::standard();
  const Json& in = j["interpretation"];
  S.interpretation = reg.make_interpretive(in["strategy"].text("declared"), detail::settings(in["settings"]));
  const Json& co = j["conduct"];
  S.conduct = reg.make_conduct(co["strategy"].text("dynamics"), detail::settings(co["settings"]));
  S.loopholes = detail::flag(j, "loopholes", true);
  S.chosen = detail::num(j, "chosen", 0.5);
  return S;
}

// ---- Writing a declaration --------------------------------------------------------------------------------------------------------

inline Json write_rule(const ls::Rule& r) {
  Json when = Json::array();
  for (const auto& [t, x] : r.when) when.push(Json::array({t, x}));
  Json q = Json::object();
  for (const auto& [k, v] : r.quantities) q.set(k, v);
  return Json::object({{"id", r.id}, {"provision", r.provision}, {"text", r.text}, {"kind", r.kind}, {"action", r.action}, {"when", when},
                       {"prohibits", r.prohibits}, {"transfer", r.transfer}, {"sanction", r.sanction}, {"quantities", q}});
}

inline Json write(const ls::Scrutiny& S) {
  Json kinds = Json::array();
  for (const auto& k : S.world.kinds)
    kinds.push(Json::object({{"id", k.id}, {"label", k.label}, {"mass", k.mass}, {"actions", k.actions}, {"base", k.base}, {"scruple", k.scruple},
                             {"protocol", detail::protocol_name(k.protocol)}, {"rate", k.rate}}));
  Json inter = Json::array();
  for (const auto& i : S.world.interactions)
    inter.push(Json::object({{"kind", i.kind}, {"action", i.action}, {"other_kind", i.other_kind}, {"other_action", i.other_action}, {"weight", i.weight}, {"note", i.note}}));
  Json world = Json::object({{"id", S.world.id}, {"kinds", kinds}, {"interactions", inter},
                             {"enforcement", Json::object({{"capacity", detail::real_or_null(S.world.enforcement.capacity)}, {"floor", S.world.enforcement.floor}})},
                             {"eta", S.world.eta}});
  Json terms = Json::array(), rules = Json::array(), args = Json::array(), canon = Json::array(), under = Json::array();
  for (const auto& t : S.law.terms) terms.push(Json::object({{"id", t.id}, {"text", t.text}, {"readings", t.readings}, {"holders", t.holders}}));
  for (const auto& r : S.law.rules) rules.push(write_rule(r));
  for (const auto& a : S.law.arguments) args.push(Json::object({{"id", a.id}, {"term", a.term}, {"reading", a.reading}, {"canon", a.canon}, {"text", a.text}}));
  for (const auto& [a, b] : S.law.canon_order) canon.push(Json::array({a, b}));
  for (const auto& [a, b] : S.law.undercuts) under.push(Json::array({a, b}));
  Json law = Json::object({{"id", S.law.id}, {"title", S.law.title}, {"terms", terms}, {"rules", rules}, {"arguments", args}, {"canon_order", canon}, {"undercuts", under}});
  Json variants = Json::array();
  for (const auto& v : S.variants) {
    Json am = Json::array();
    for (const auto& a : v.amendments) {
      Json x = Json::object({{"op", ls::word(a.op)}, {"words", a.words}});
      if (a.op == ls::Amendment::Op::add) x.set("rule", write_rule(a.rule));
      else x.set("target", a.target), x.set("value", a.value);
      if (a.op == ls::Amendment::Op::set) x.set("number", a.number);
      am.push(x);
    }
    variants.push(Json::object({{"id", v.id}, {"label", v.label}, {"amendments", am}}));
  }
  Json histories = Json::array();
  for (const auto& h : S.histories) {
    Json st = Json::array();
    for (const auto& row : h.state) st.push(Json(row));
    histories.push(Json::object({{"id", h.id}, {"label", h.label}, {"state", st}}));
  }
  Json criteria = Json::array();
  for (const auto& c : S.criteria) {
    if (!c.declared) throw std::invalid_argument("science::scrutiny: the criterion " + c.id + " has a measure of a work's own, which a declaration cannot hold");
    const auto& d = *c.declared;
    Json like = Json::array();
    for (const auto& b : d.likeness) like.push(Json(b));
    Json conduct = Json::array();
    for (const auto& [k, a] : d.conduct) conduct.push(Json::array({k, a}));
    Json m = Json::object({{"kind", d.kind}});
    if (!d.quantity.empty()) m.set("quantity", d.quantity);
    if (!d.unit.empty()) m.set("unit", d.unit);
    if (!d.kinds.empty()) m.set("kinds", d.kinds);
    if (!d.outside.empty()) m.set("outside", d.outside);
    if (!d.conduct.empty()) m.set("conduct", conduct);
    if (d.kind == "reached") m.set("threshold", d.threshold);
    if (d.kind == "alike") m.set("tol", d.tol), m.set("likeness", like);
    if (d.kind == "breach") m.set("cuts", d.cuts), m.set("levels", d.levels);
    if (d.kind == "amount" || d.kind == "share" || d.kind == "payoffs") m.set("resolution", d.resolution);
    Json x = Json::object({{"id", c.id}, {"purpose", c.purpose}, {"declared_by", c.declared_by}, {"measure", m},
                           {"better", c.better == he::Better::greater ? "greater" : "lesser"}, {"order", order_name(c.order)}, {"tier", c.tier},
                           {"compared", c.compared}, {"of_purpose", c.of_purpose}});
    if (c.threshold) x.set("threshold", *c.threshold);
    criteria.push(x);
  }
  return Json::object({{"format", "noetarium.scrutiny/1"}, {"world", world}, {"law", law}, {"variants", variants}, {"histories", histories}, {"criteria", criteria},
                       {"interpretation", Json::object({{"strategy", S.interpretation ? S.interpretation->name() : "declared"}})},
                       {"conduct", Json::object({{"strategy", S.conduct ? S.conduct->name() : "dynamics"}})},
                       {"loopholes", S.loopholes}, {"chosen", S.chosen}});
}

// ---- Writing a report -------------------------------------------------------------------------------------------------------------

inline Json value_json(const he::Space& sp, const he::Value& v) {
  Json x = Json::object({{"text", sp.print(v)}});
  if (v.kind == he::Value::Kind::number) x.set("number", v.number);
  return x;
}
inline Json values_json(const he::Space& sp, const std::vector<he::Value>& vs) {
  Json a = Json::array();
  for (const auto& v : vs) a.push(value_json(sp, v));
  return a;
}

inline Json report(const ls::Scrutiny& S, const ls::Report& R) {
  const auto& A = R.assessment;
  Json criteria = Json::array();
  for (const auto& c : A.criteria) {
    Json theories = Json::array();
    for (const auto& p : R.evaluation.profiles)
      if (p.space == c.space->id())
        for (const auto& [name, t] : p.checks)
          theories.push(Json::object({{"theory", t.theory}, {"standing", he::word(t.standing)}, {"established", he::establishes(t.standing)}, {"reason", t.reason}}));
    Json x = Json::object({{"id", c.id}, {"purpose", c.purpose}, {"declared_by", c.declared_by}, {"space", c.space->describe()}, {"family", c.space->family()},
                           {"better", c.better == he::Better::greater ? "greater" : "lesser"}, {"order", order_name(c.order)}, {"tier", c.tier},
                           {"compared", c.compared}, {"theories", theories}});
    if (c.threshold) x.set("threshold", c.space->print(*c.threshold));
    criteria.push(x);
  }
  Json variants = Json::array();
  for (std::size_t i = 0; i < A.alternatives.size(); i++) {
    Json am = Json::array();
    const auto& vs = S.variants.empty() ? std::vector<ls::Variant>{} : S.variants;
    if (i < vs.size())
      for (const auto& a : vs[i].amendments)
        if (!a.words.empty()) am.push(a.words);
    variants.push(Json::object({{"id", A.alternatives[i].id}, {"label", A.alternatives[i].label}, {"amendments", am}}));
  }
  Json outcomes = Json::array();
  for (const auto& o : R.outcomes) {
    Json choices = Json::array();
    for (const auto& [t, r] : ls::choices(R.laws[o.variant], o.reading.choice)) choices.push(Json::array({t, r}));
    Json regimes = Json::array();
    for (std::size_t g = 0; g < o.regimes.size(); g++) {
      const auto& r = o.regimes[g];
      Json st = Json::array();
      for (const auto& row : r.state) st.push(Json(row));
      Json vals = Json::object();
      for (std::size_t c = 0; c < A.criteria.size(); c++) vals.set(A.criteria[c].id, value_json(*A.criteria[c].space, o.values[g][c]));
      regimes.push(Json::object({{"state", st}, {"kind", r.kind}, {"share", detail::real_or_null(r.share)}, {"histories", r.histories}, {"stable", r.stable},
                                 {"nash", r.nash}, {"how", r.how}, {"values", vals}}));
    }
    outcomes.push(Json::object({{"variant", A.alternatives[o.variant].id}, {"reading", o.words}, {"choices", choices}, {"how", o.reading.how},
                                {"share", detail::real_or_null(o.reading.share)}, {"regimes", regimes}}));
  }
  Json summaries = Json::array();
  for (const auto& sm : R.evaluation.summaries) {
    const auto& sp = *A.criteria[sm.criterion].space;
    Json env = Json::object({{"kind", sm.envelope.kind}, {"licence", sm.envelope.licence}, {"values", values_json(sp, sm.envelope.values)},
                             {"minimal", values_json(sp, sm.envelope.minimal)}, {"maximal", values_json(sp, sm.envelope.maximal)}});
    if (sm.envelope.meet) env.set("meet", value_json(sp, *sm.envelope.meet));
    if (sm.envelope.join) env.set("join", value_json(sp, *sm.envelope.join));
    summaries.push(Json::object({{"variant", A.alternatives[sm.alternative].id}, {"criterion", A.criteria[sm.criterion].id}, {"envelope", env},
                                 {"standing", sm.standing}, {"met", sm.met}, {"cells", sm.cells}, {"pivots", sm.pivots},
                                 {"turns_on_history", sm.turns_on_history}, {"notes", sm.notes}}));
  }
  Json pairs = Json::array();
  for (const auto& p : R.evaluation.pairs) {
    Json per = Json::object();
    for (std::size_t c = 0; c < A.criteria.size(); c++)
      per.set(A.criteria[c].id, p.per_criterion[c] ? Json(he::word(*p.per_criterion[c])) : Json(nullptr));
    pairs.push(Json::object({{"a", A.alternatives[p.a].id}, {"b", A.alternatives[p.b].id}, {"relation", he::word(p.relation)},
                             {"tier", p.tier ? Json(*p.tier) : Json(nullptr)}, {"per_criterion", per}, {"a_better", p.a_better}, {"b_better", p.b_better},
                             {"incomparable", p.incomparable}, {"refused", p.refused}}));
  }
  Json frontier = Json::array();
  for (auto f : R.evaluation.frontier) frontier.push(A.alternatives[f].id);
  Json covers = Json::array();
  for (auto [a, b] : R.evaluation.covers) covers.push(Json::array({A.alternatives[a].id, A.alternatives[b].id}));
  auto loophole_json = [&](const ls::Loophole& h) {
    Json cl = Json::array();
    for (const auto& c : h.closures) {
      std::size_t ci = 0;
      for (std::size_t i = 0; i < A.criteria.size(); i++)
        if (A.criteria[i].id == c.criterion) ci = i;
      const auto& sp = *A.criteria[ci].space;
      cl.push(Json::object({{"criterion", c.criterion}, {"before", values_json(sp, c.before)}, {"after", values_json(sp, c.after)},
                            {"relation", c.relation ? Json(he::word(*c.relation)) : Json(nullptr)}, {"reason", c.reason}}));
    }
    Json regs = Json::array();
    for (auto g : h.regimes) regs.push(g + 1);
    return Json::object({{"variant", A.alternatives[h.variant].id}, {"reading", h.reading}, {"kind", h.kind}, {"action", h.action}, {"rules", h.rules},
                         {"regimes", regs}, {"improves", h.improves}, {"closures", cl}, {"words", h.words}});
  };
  Json loopholes = Json::array(), examined = Json::array();
  for (const auto& h : R.loopholes) loopholes.push(loophole_json(h));
  for (const auto& h : R.examined) examined.push(loophole_json(h));
  return Json::object({{"format", "noetarium.scrutiny-report/1"}, {"digest", R.digest}, {"interpretation", R.interpretation}, {"conduct", R.conduct},
                       {"criteria", criteria}, {"variants", variants}, {"outcomes", outcomes}, {"summaries", summaries}, {"pairs", pairs},
                       {"frontier", frontier}, {"covers", covers}, {"loopholes", loopholes}, {"examined", examined},
                       {"refused", R.evaluation.refused}, {"notes", [&] {
                          std::vector<std::string> n = R.evaluation.notes;
                          n.insert(n.end(), R.notes.begin(), R.notes.end());
                          return Json(n);
                        }()}});
}

inline Json strategies() {
  const auto reg = ls::Strategies::standard();
  Json in = Json::array(), co = Json::array(), me = Json::array();
  for (const auto& [name, make] : reg.interpretive) in.push(Json::object({{"name", name}, {"describe", make({})->describe()}}));
  for (const auto& [name, make] : reg.conduct) co.push(Json::object({{"name", name}, {"describe", make({})->describe()}}));
  for (const auto& [name, _] : ls::measure_registry()) me.push(name);
  return Json::object({{"interpretive", in}, {"conduct", co}, {"measures", me},
                       {"amendments", Json::array({"fix", "add_reading", "drop", "add", "set"})},
                       {"set_orders", Json::array({"best", "worst", "both", "every"})}});
}

inline Json answer(const Json& req) {
  const std::string op = req["op"].text("");
  if (op == "scrutiny") {
    const auto S = read(req);
    return report(S, ls::scrutinise(S));
  }
  if (op == "scrutiny_example") {
    const auto S = ls::examples::tip_relief();
    Json out = Json::object({{"declaration", write(S)},
                             {"notice", "The Gratuities Relief Act is invented: stylised after public debate, no jurisdiction's statute, every number declared."}});
    if (detail::flag(req, "run", false)) out.set("report", report(S, ls::scrutinise(S)));
    return out;
  }
  if (op == "scrutiny_strategies") return strategies();
  throw std::invalid_argument("science::scrutiny: unknown operation " + op);
}

}  // namespace science::scrutiny_api
