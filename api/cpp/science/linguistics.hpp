// The linguistics domain composed for works (ADR 0215): a generative relational corpus of language in place and relation, with
// declared languages, behind one JSON request (`answer`), asked by the engine `api/cpp/engines/linguistics/main.cpp` and from
// Python by `api/python/science/linguistics.py`.
//
// Operations (each a request {op, ...}; the forms of languages and corpora are in science/linguistics_forms.hpp):
//
//   linguistics.language.check      {language}                         its faults, digest and declaration
//   linguistics.language.read       {declaration}                      a language read from its declaration's text
//   linguistics.language.parse      {language, sentence}               the parse (tree, the analysis of each word, the gloss) or
//                                                                      where it fails and what could have come next
//   linguistics.language.generate   {language, seed, count}            sentences drawn from its grammar, each with its seed
//   linguistics.language.coin       {language, count, seed, ...}       new words its phonotactics allows, spelt
//   linguistics.language.derive     {language, rules, id, name}        a daughter by sound changes
//   linguistics.language.family     {languages}                        LDN and LDND between them, a UPGMA tree, changes between
//   linguistics.gloss.check         {gloss, labels}                    an interlinear gloss held to the Leipzig rules
//   linguistics.corpus.check        {corpus}                           its faults, counts, and the corpus written back
//   linguistics.corpus.view         {corpus, reader, at}               what a reader may see at an instant, and what is withheld
//   linguistics.corpus.graph        {corpus, at, layer}                the relations read at an instant, with what decides each
//   linguistics.corpus.relation     {corpus, relation, subject, object, layer, at?}   one relation's spans, standing and reading
//   linguistics.corpus.timeline     {corpus, from, to, steps, layer}   the relational state over time
//   linguistics.corpus.referents    {corpus, item, kind, radius}       entities near an item, as candidates for what it mentions
//   linguistics.landscape           {corpus, selection, ...}           the languages of a place: counts, diversity, comparison,
//                                                                      a language's field over H3 cells, visibility against a census
//                                                                      (counted over items of the kinds the selection names, signs
//                                                                      when it names none)
//   linguistics.vitality            {profile | answers}                UNESCO's profile read, or the EGIDS level by its tree
//   linguistics.shift.fit           {observations, fix_a, ...}         Abrams and Strogatz fitted to shares over time
//   linguistics.shift.run           {parameters, x0, t0, times}        the model's shares and its fixed points
//   linguistics.dynamics.model      {corpus, statistics, ...}          a relational event model of the attested relations
//   linguistics.dynamics.lives      {corpus, record_end, relations}    the lives of relations and their survival
//   linguistics.dynamics.field      {corpus, at, resolution, ...}      relations holding gathered by cell, with Moran's I
//   linguistics.linked.write        {corpus, reader?, at?, readings?}  the corpus (or a reader's view) as TriG
//   linguistics.linked.read         {text}                             a corpus read from TriG
//   linguistics.material.inspect    {path, material}                   a holding's bytes read: its digest, its descriptor, faults

#pragma once

#include "linguistics_forms.hpp"

#include <linguistics/dynamics/dynamics.hpp>
#include <linguistics/glossing/glossing.hpp>
#include <linguistics/landscape/landscape.hpp>
#include <linguistics/linked/linked.hpp>
#include <linguistics/shift/shift.hpp>
#include <linguistics/vitality/vitality.hpp>

#include <fstream>
#include <iterator>
#include <sstream>

namespace science::linguistics {

using namespace forms;

namespace detail {

inline Json word_json(const lang::Word& w) {
  return Json::object({{"stem", Json(w.stem ? w.stem->id : "")}, {"surface", Json(lang::surface(w))}, {"segmented", Json(lang::segmented(w))},
                       {"gloss", Json(lang::gloss(w))}, {"signature", Json(lang::signature(w))}});
}
inline Json tree_json(const lang::Constituent& c) {
  Json o = Json::object({{"label", Json(c.label)}, {"begin", Json(c.begin)}, {"end", Json(c.end)}, {"leaf", Json(c.leaf)}});
  Json ch = Json::array();
  for (const auto& k : c.children) ch.push(tree_json(k));
  o.set("children", ch);
  return o;
}
inline Json generated_json(const lang::Generated& g) {
  Json ws = Json::array();
  for (const auto& w : g.words) ws.push(word_json(w));
  return Json::object({{"text", Json(g.text)}, {"gloss", gloss_json(g.gloss)}, {"tree", tree_json(g.tree)}, {"bracketed", Json(lang::bracketed(g.tree))},
                       {"words", ws}, {"log_probability", Json(g.log_probability)}, {"seed", u64_json(g.seed)}, {"attempt", Json(g.attempt)},
                       {"language_digest", Json(g.language_digest)}});
}
inline Json reading_json(const lc::Reading& r) {
  return Json::object({{"state", Json(lc::name(r.state))}, {"by_inertia", Json(r.by_inertia)}, {"since", r.by_inertia ? Json(r.since) : Json(nullptr)},
                       {"for", Json(r.for_)}, {"against", Json(r.against)}});
}
inline Json key_json(const lc::Key& k) {
  return Json::object({{"relation", Json(k.relation)}, {"subject", Json(k.subject)}, {"object", Json(k.object)}});
}
inline Json moran_json(const tyche::spatial::Moran& m) {
  return Json::object({{"I", Json(m.I)}, {"expected", Json(m.expected)}, {"z", Json(m.z_randomisation)}, {"p_randomisation", Json(m.p_randomisation)},
                       {"p_permutation", Json(m.p_permutation)}, {"n", Json(m.n)}, {"permutations", Json(m.permutations)}});
}
inline Json cell_json(std::uint64_t h) {
  const auto c = lx::centre(h);
  return Json::object({{"cell", Json(lx::cell_name(h))}, {"lat", Json(c.lat_deg)}, {"lon", Json(c.lon_deg)}});
}
inline std::set<std::string> string_set(const Json& j, const char* key) {
  const auto v = strings(j, key);
  return {v.begin(), v.end()};
}
inline lx::landscape::Selection selection_from(const Json* v) {
  lx::landscape::Selection s;
  if (!v || !v->is_object()) return s;
  s.centre = place_from(v->find("centre"), "selection centre");
  s.radius_m = num(*v, "radius_m", std::numeric_limits<double>::infinity());
  s.from = instant(*v, "from", -std::numeric_limits<double>::infinity());
  s.to = instant(*v, "to", std::numeric_limits<double>::infinity());
  if (const Json* to = v->find("to"); to && to->is_string()) s.to = lx::read_when(to->as_string()).end;  // the end of what it names
  for (const auto& k : strings(*v, "kinds")) s.kinds.insert(k);
  s.made = flag(*v, "made");
  return s;
}
inline Json diversity_json(const lx::landscape::Diversity& d) {
  Json counts = Json::object();
  for (std::size_t i = 0; i < d.languages.size(); i++) counts.set(d.languages[i], Json(d.counts[i]));
  return Json::object({{"counts", counts}, {"items", Json(d.items)}, {"undetermined", Json(d.undetermined)}, {"observed", Json::array({Json(d.observed[0]), Json(d.observed[1]), Json(d.observed[2])})},
                       {"estimate", Json::array({Json(d.estimate[0]), Json(d.estimate[1]), Json(d.estimate[2])})}, {"coverage", Json(d.coverage)},
                       {"chao1", Json::object({{"estimate", Json(d.richness.estimate)}, {"lower", Json(d.richness.lower)}, {"upper", Json(d.richness.upper)}})}});
}
inline std::string read_file(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) throw refused("path", "cannot read " + path);
  return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
inline lc::Corpus corpus_of(const Json& r) {
  const Json* c = r.find("corpus");
  if (!c) throw refused("request", "has no corpus");
  return corpus_from(*c);
}
inline lang::Language language_of(const Json& r) {
  const Json* l = r.find("language");
  if (!l) throw refused("request", "has no language");
  return language_from(*l);
}

}  // namespace detail

inline Json answer(const Json& r) {
  using namespace detail;
  const std::string op = r["op"].text();

  // ---- languages ----
  if (op == "linguistics.language.check" || op == "linguistics.language.read") {
    const auto l = op == "linguistics.language.read" ? language_from(Json::object({{"declaration", r["declaration"]}})) : language_of(r);
    return Json::object({{"language", language_json(l)}, {"faults", faults_json(lang::faults(l))}, {"declaration", Json(lang::canonical(l))}, {"digest", Json(lang::digest(l))}});
  }
  if (op == "linguistics.language.parse") {
    const auto l = language_of(r);
    const auto p = lang::parse(l, str(r, "sentence"));
    Json tokens = Json::array(), analyses = Json::array(), chosen = Json::array();
    for (const auto& t : p.tokens) tokens.push(Json::object({{"text", Json(t.text)}, {"begin", u64_json(t.begin)}, {"end", u64_json(t.end)}}));
    for (const auto& a : p.analyses) {
      Json each = Json::array();
      for (const auto& w : a) each.push(word_json(w));
      analyses.push(each);
    }
    for (const auto& w : p.chosen) chosen.push(word_json(w));
    Json o = Json::object({{"accepts", Json(p.accepts)}, {"tokens", tokens}, {"analyses", analyses}, {"faults", faults_json(p.faults)}, {"furthest", Json(p.furthest)},
                           {"expected", Json(p.expected)}});
    if (p.accepts) {
      o.set("chosen", chosen);
      o.set("tree", tree_json(p.tree));
      o.set("bracketed", Json(lang::bracketed(p.tree)));
      o.set("log_probability", Json(p.log_probability));
      o.set("gloss", gloss_json(lang::interlinear(l, str(r, "sentence"), p.tokens, p.chosen)));
    }
    return o;
  }
  if (op == "linguistics.language.generate") {
    const auto l = language_of(r);
    const std::uint64_t seed = u64(r, "seed", 1);
    const std::size_t count = static_cast<std::size_t>(num(r, "count", 1));
    Json out = Json::array();
    std::string fault;
    for (std::size_t k = 0; k < count; k++) {
      const auto g = lang::generate(l, seed + k, static_cast<std::size_t>(num(r, "max_depth", 12)), static_cast<std::size_t>(num(r, "attempts", 64)), &fault);
      if (!g) return Json::object({{"sentences", out}, {"fault", Json(fault)}});
      out.push(generated_json(*g));
    }
    return Json::object({{"sentences", out}, {"language_digest", Json(lang::digest(l))}});
  }
  if (op == "linguistics.language.coin") {
    const auto l = language_of(r);
    std::set<std::string> avoid;
    for (const auto& e : l.lexicon) avoid.insert(e.form);
    const auto words = lang::coin(l, static_cast<std::size_t>(num(r, "count", 10)), u64(r, "seed", 1), static_cast<std::size_t>(num(r, "min_syllables", 1)),
                                  static_cast<std::size_t>(num(r, "max_syllables", 3)), avoid);
    Json out = Json::array();
    for (const auto& w : words) {
      const auto spelt = lang::spell(l.orthography, w);
      out.push(Json::object({{"phonemes", Json(w)}, {"form", spelt ? Json(*spelt) : Json(nullptr)}}));
    }
    return Json::object({{"words", out}});
  }
  if (op == "linguistics.language.derive") {
    const auto l = language_of(r);
    const auto d = lang::derive(l, strings(r, "rules"), str(r, "id", l.id + "-daughter"), str(r, "name", l.name + " (daughter)"));
    return Json::object({{"language", language_json(d.daughter)}, {"faults", faults_json(d.faults)}});
  }
  if (op == "linguistics.language.family") {
    std::vector<lang::Language> family;
    for (const auto& x : r["languages"].as_array()) family.push_back(language_from(x));
    std::vector<std::string> names;
    std::vector<std::size_t> leaves;
    const auto chosen = strings(r, "leaves");
    for (std::size_t i = 0; i < family.size(); i++)
      if (chosen.empty() || std::find(chosen.begin(), chosen.end(), family[i].id) != chosen.end()) {
        leaves.push_back(i);
        names.push_back(family[i].id);
      }
    const std::size_t n = leaves.size();
    calx::linalg::Matrix ldn(n), ldnd(n);
    Json pairs = Json::array();
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = i + 1; j < n; j++) {
        const auto d = lang::distance(family[leaves[i]], family[leaves[j]]);
        ldn(i, j) = ldn(j, i) = d.ldn;
        ldnd(i, j) = ldnd(j, i) = d.ldnd;
        const auto steps = lang::changes_between(family, names[i], names[j]);
        pairs.push(Json::object({{"a", Json(names[i])}, {"b", Json(names[j])}, {"ldn", Json(d.ldn)}, {"ldnd", Json(d.ldnd)}, {"concepts", Json(d.concepts)},
                                 {"skipped", Json(d.skipped)}, {"changes_between", steps ? Json(*steps) : Json(nullptr)}}));
      }
    Json o = Json::object({{"leaves", Json(names)}, {"pairs", pairs}});
    if (n >= 2) {
      const bool by_ldnd = str(r, "distance", "ldnd") == "ldnd";
      const auto t = lang::upgma(names, by_ldnd ? ldnd : ldn);
      Json nodes = Json::array();
      for (const auto& nd : t.nodes) nodes.push(Json::object({{"left", Json(nd.left)}, {"right", Json(nd.right)}, {"height", Json(nd.height)}, {"members", Json(nd.members)}}));
      o.set("tree", Json::object({{"newick", Json(t.newick())}, {"nodes", nodes}, {"by", Json(by_ldnd ? "ldnd" : "ldn")}}));
    }
    return o;
  }
  if (op == "linguistics.gloss.check") {
    const auto g = gloss_from(r["gloss"]);
    const auto labels = string_set(r, "labels");
    return Json::object({{"faults", faults_json(lx::glossing::check(g, labels))}, {"printed", Json(lx::glossing::print(g))}});
  }

  // ---- the corpus ----
  if (op == "linguistics.corpus.check") {
    const auto c = corpus_of(r);
    const auto rec = lc::record(c);
    return Json::object({{"faults", faults_json(lc::faults(c))},
                         {"counts", Json::object({{"languages", Json(c.languages.size())}, {"materials", Json(c.materials.size())}, {"entities", Json(c.entities.size())},
                                                  {"items", Json(c.items.size())}, {"attestations", Json(c.attestations.size())}, {"protocols", Json(c.protocols.size())},
                                                  {"consents", Json(c.consents.size())}, {"facts", Json(rec.facts.size())}, {"links", Json(rec.links.size())}})},
                         {"corpus", corpus_json(c)}});
  }
  if (op == "linguistics.corpus.view") {
    const auto c = corpus_of(r);
    const auto v = lx::protocols::view(c, reader_from(r.find("reader")), instant(r, "at", 0));
    return Json::object({{"corpus", corpus_json(v.corpus)}, {"withheld", string_map_json(v.withheld)}, {"places", string_map_json(v.places)},
                         {"notices", Json(v.notices)}, {"exportable", Json(v.exportable)}});
  }
  if (op == "linguistics.corpus.graph") {
    const auto c = corpus_of(r);
    const auto L = layer_from(r.find("layer"));
    const double t = instant(r, "at", 0);
    Json edges = Json::array();
    for (const auto& e : lc::graph_at(c, t, L, flag(r, "contested", true))) {
      Json x = key_json(e.key);
      x.set("reading", reading_json(e.reading));
      x.set("standing", Json(lc::name(lc::standing(c, e.key))));
      edges.push(x);
    }
    return Json::object({{"at", Json(t)}, {"iso", Json(lx::iso_utc(t))}, {"layer", layer_json(L)}, {"edges", edges}});
  }
  if (op == "linguistics.corpus.relation") {
    const auto c = corpus_of(r);
    const auto L = layer_from(r.find("layer"));
    const lc::Key k{str(r, "relation"), str(r, "subject"), str(r, "object")};
    Json spans = Json::array();
    for (const auto& s : lc::spans(c, k, L))
      spans.push(Json::object({{"start", std::isfinite(s.start) ? Json(s.start) : Json(nullptr)}, {"end", std::isfinite(s.end) ? Json(s.end) : Json(nullptr)},
                               {"state", Json(lc::name(s.state))}}));
    Json atts = Json::array();
    for (const auto& a : c.attestations)
      if (lc::key(a) == k) atts.push(Json::object({{"id", Json(a.id)}, {"change", Json(lc::name(a.change))}, {"item", Json(a.item)}, {"valid", when_json(lc::valid_time(c, a))},
                                                   {"grade", Json(lc::name(a.grade))}, {"admitted", Json(lc::admitted(c, a, L))}}));
    Json o = Json::object({{"key", key_json(k)}, {"spans", spans}, {"standing", Json(lc::name(lc::standing(c, k)))}, {"attestations", atts}});
    if (r.find("at")) o.set("reading", reading_json(lc::read(c, k, instant(r, "at", 0), L)));
    return o;
  }
  if (op == "linguistics.corpus.timeline") {
    const auto c = corpus_of(r);
    const auto L = layer_from(r.find("layer"));
    const double from = instant(r, "from", 0), to = instant(r, "to", from);
    const std::size_t steps = std::max<std::size_t>(1, static_cast<std::size_t>(num(r, "steps", 24)));
    std::vector<double> times;
    for (std::size_t k = 0; k <= steps; k++) times.push_back(from + (to - from) * static_cast<double>(k) / static_cast<double>(steps));
    Json out = Json::array();
    for (const auto& s : lx::dynamics::trajectory(c, times, L, string_set(r, "relations")))
      out.push(Json::object({{"t", Json(s.t)}, {"iso", Json(lx::iso_utc(s.t))}, {"holds", Json(s.holds)}, {"contested", Json(s.contested)},
                             {"subjects", Json(s.subjects)}, {"objects", Json(s.objects)}, {"mean_degree", Json(s.mean_degree)}}));
    return Json::object({{"snapshots", out}});
  }
  if (op == "linguistics.corpus.referents") {
    const auto c = corpus_of(r);
    const auto* i = c.item(str(r, "item"));
    if (!i) throw refused("item", "no item " + str(r, "item"));
    Json out = Json::array();
    for (const auto& p : lc::referents_near(c, *i, str(r, "kind", "entity"), num(r, "radius", 50)))
      out.push(Json::object({{"entity", Json(p.entity)}, {"distance_m", Json(p.distance_m)}, {"margin_m", Json(p.margin_m)}}));
    return Json::object({{"proposals", out}, {"note", Json("candidates by place only: a person decides what an item refers to")}});
  }

  // ---- the languages of a place ----
  if (op == "linguistics.landscape") {
    const auto c = corpus_of(r);
    const auto sel = selection_from(r.find("selection"));
    const auto counts = lx::landscape::counts(c, sel);
    Json o = Json::object({{"diversity", diversity_json(lx::landscape::diversity(counts))}});
    if (const Json* other = r.find("compare")) {
      const auto oc = lx::landscape::counts(c, selection_from(other));
      const auto q = static_cast<int>(num(r, "order", 0));
      const auto cmp = lx::landscape::at_common_coverage(counts, oc, q);
      o.set("other", diversity_json(lx::landscape::diversity(oc)));
      o.set("comparison", Json::object({{"order", Json(q)}, {"coverage", Json(cmp.coverage)}, {"size_a", Json(cmp.size_a)}, {"size_b", Json(cmp.size_b)},
                                        {"a", Json(cmp.a)}, {"b", Json(cmp.b)}}));
    }
    if (const std::string lang_id = str(r, "language"); !lang_id.empty()) {
      const auto f = lx::landscape::field(c, lang_id, static_cast<int>(num(r, "resolution", 9)), sel, static_cast<std::size_t>(num(r, "k", 4)),
                                          static_cast<std::size_t>(num(r, "permutations", 999)));
      Json cells = Json::array();
      for (std::size_t i = 0; i < f.cells.size(); i++) {
        Json x = cell_json(f.cells[i]);
        x.set("items", Json(f.items[i]));
        x.set("share", Json(f.share[i]));
        cells.push(x);
      }
      Json field = Json::object({{"language", Json(lang_id)}, {"resolution", Json(f.resolution)}, {"cells", cells}, {"tested", Json(f.tested)}});
      if (f.tested) field.set("moran", moran_json(f.moran));
      o.set("field", field);
    }
    if (const Json* census = r.find("census"); census && census->is_object()) {
      auto ssel = sel;
      if (ssel.kinds.empty()) ssel.kinds = {"sign"};
      std::map<std::string, double> share;
      for (const auto& [k, v] : census->as_object()) share[k] = v.as_number();
      Json vis = Json::array();
      for (const auto& v : lx::landscape::visibility(lx::landscape::counts(c, ssel), lx::landscape::signs(c, ssel), share, num(r, "confidence", 0.95)))
        vis.push(Json::object({{"language", Json(v.language)}, {"signs", Json(v.signs)}, {"total", Json(v.total)}, {"share", Json(v.share)}, {"lower", Json(v.lower)},
                               {"upper", Json(v.upper)}, {"undetermined", Json(v.undetermined)}, {"upper_bound", Json(v.upper_bound)},
                               {"census", std::isfinite(v.census) ? Json(v.census) : Json(nullptr)}, {"reading", Json(v.reading)}}));
      o.set("visibility", vis);
    }
    return o;
  }
  if (op == "linguistics.vitality") {
    if (const Json* a = r.find("answers")) {
      lx::vitality::Answers x;
      x.identity = str(*a, "identity");
      x.official = str(*a, "official");
      if (const Json* t = a->find("all_parents_transmit"); t && t->is_bool()) x.all_parents_transmit = t->as_bool() ? 1 : 0;
      x.literacy = str(*a, "literacy");
      x.youngest = str(*a, "youngest");
      const auto l = lx::vitality::egids(x);
      return Json::object({{"level", Json(l.level)}, {"label", Json(l.label)}, {"path", Json(l.path)}, {"fault", Json(l.fault)}});
    }
    const Json& p = r["profile"];
    lx::vitality::Profile pr;
    pr.language = str(p, "language");
    if (const Json* g = p.find("grades"); g && g->is_array())
      for (std::size_t i = 0; i < 9 && i < g->size(); i++) pr.grades[i] = (*g)[i].is_null() ? -1 : static_cast<int>((*g)[i].as_number());
    pr.speakers = p.find("speakers") && (*p.find("speakers")).is_number() ? static_cast<long long>(p["speakers"].as_number()) : -1;
    pr.source = str(p, "source");
    pr.date = str(p, "date");
    const auto rd = lx::vitality::read(pr);
    Json factors = Json::array();
    for (const auto& f : lx::vitality::factors()) factors.push(Json::object({{"number", Json(f.number)}, {"name", Json(f.name)}, {"graded", Json(f.graded)}}));
    return Json::object({{"faults", faults_json(lx::vitality::faults(pr))}, {"weakest", Json(rd.weakest)}, {"lowest", Json(rd.lowest)}, {"missing", Json(rd.missing)},
                         {"transmission", Json(rd.transmission)}, {"factors", factors},
                         {"note", Json("UNESCO (2003): the factors are a profile, not to be added up")}});
  }
  if (op == "linguistics.shift.fit" || op == "linguistics.shift.run") {
    lx::shift::Parameters p;
    if (const Json* q = r.find("parameters"); q && q->is_object()) {
      p.a = num(*q, "a", p.a);
      p.s = num(*q, "s", p.s);
      p.c = num(*q, "c", p.c);
      p.mu = num(*q, "mu", p.mu);
      p.x_in = num(*q, "x_in", p.x_in);
    }
    const auto params_json = [](const lx::shift::Parameters& x) {
      return Json::object({{"a", Json(x.a)}, {"s", Json(x.s)}, {"c", Json(x.c)}, {"mu", Json(x.mu)}, {"x_in", Json(x.x_in)}});
    };
    const auto fixed_json = [](const lx::shift::Parameters& x) {
      Json f = Json::array();
      for (const auto& fp : lx::shift::fixed_points(x)) f.push(Json::object({{"x", Json(fp.x)}, {"slope", Json(fp.slope)}, {"stable", Json(fp.stable)}}));
      return f;
    };
    if (op == "linguistics.shift.run") {
      const double x0 = num(r, "x0", 0.5), t0 = num(r, "t0", 0);
      Json path = Json::array();
      for (const auto& t : r["times"].as_array()) path.push(Json::array({t, Json(lx::shift::share_at(p, x0, t0, t.as_number()))}));
      return Json::object({{"parameters", params_json(p)}, {"path", path}, {"fixed_points", fixed_json(p)}});
    }
    std::vector<lx::shift::Observation> obs;
    for (const auto& o : r["observations"].as_array()) obs.push_back({num(o, "t"), num(o, "share")});
    const auto f = lx::shift::fit(obs, flag(r, "fix_a", true), p);
    const auto& fp = f.parameters;  // the fitted s, c (and a) with the declared turnover, the model the fixed points belong to
    return Json::object({{"parameters", params_json(f.parameters)}, {"x0", Json(f.x0)}, {"t0", Json(f.t0)}, {"rmse", Json(f.rmse)}, {"observations", Json(f.observations)},
                         {"fitted", Json(f.fitted)}, {"identified", Json(f.identified)}, {"turns", Json(f.turns)}, {"converged", Json(f.converged)}, {"predicted", Json(f.predicted)},
                         {"fixed_points", fixed_json(fp)},
                         {"note", Json(std::string(f.identified ? "a degree of freedom is left to test the model" : "not identified: as many parameters as observations or more; a declared reading, not an estimate") +
                                       (f.turns ? "; the shares turn, and no path of a one-dimensional autonomous flow does: they are outside the model whatever its parameters" : ""))}});
  }

  // ---- relational dynamics ----
  if (op == "linguistics.dynamics.model") {
    const auto c = corpus_of(r);
    nomos::relational::Specification spec;
    spec.statistics = strings(r, "statistics");
    if (spec.statistics.empty()) spec.statistics = {"inertia", "popularity"};
    if (const Json* h = r.find("half_life_days"); h && h->is_number()) spec.half_life = h->as_number();
    const bool one_mode = flag(r, "one_mode");
    const auto rels = string_set(r, "relations");
    const auto L = layer_from(r.find("layer"));
    if (flag(r, "nearness")) {
      const auto e = lx::dynamics::events(c, rels, L, one_mode);
      spec.covariates.push_back(lx::dynamics::nearness(c, e));
    }
    const auto m = lx::dynamics::model(c, spec, rels, L, one_mode, num(r, "train_share", 1.0), static_cast<std::size_t>(num(r, "sample", 0)), u64(r, "seed", 1));
    Json coef = Json::array();
    const auto& f = m.fit.choice;
    for (std::size_t i = 0; i < m.fit.names.size(); i++)
      coef.push(Json::object({{"name", Json(m.fit.names[i])}, {"beta", Json(f.beta[i])}, {"se", Json(f.se[i])}, {"z", Json(f.z[i])}, {"p", Json(f.p[i])}}));
    Json o = Json::object({{"coefficients", coef}, {"events", Json(m.fit.events)}, {"senders", Json(m.events.senders)}, {"receivers", Json(m.events.receivers)},
                           {"log_likelihood", Json(f.log_likelihood)}, {"null_log_likelihood", Json(f.null_log_likelihood)}, {"converged", Json(f.converged)},
                           {"largest_risk_set", Json(m.fit.largest_risk_set)}, {"epoch", Json(m.events.epoch)}});
    if (m.held_out > 0)
      o.set("held_out", Json::object({{"events", Json(m.held_out)}, {"mean_reciprocal_rank", Json(m.ranking.mean_reciprocal_rank)},
                                      {"uniform_reciprocal_rank", Json(m.ranking.uniform_reciprocal_rank)}, {"within_5", Json(m.ranking.within_5)}}));
    return o;
  }
  if (op == "linguistics.dynamics.lives") {
    const auto c = corpus_of(r);
    const auto L = lx::dynamics::lives(c, instant(r, "record_end", 0), string_set(r, "relations"), layer_from(r.find("layer")));
    Json lives = Json::array();
    for (const auto& l : L.lives)
      lives.push(Json::object({{"key", key_json(l.key)}, {"start", Json(l.start)}, {"days", Json(l.duration / 86400.0)}, {"ended", Json(l.ended)}}));
    const auto& km = L.survival;
    return Json::object({{"lives", lives}, {"survival", Json::object({{"days", Json(km.time)}, {"survival", Json(km.survival)}, {"lower", Json(km.lower)},
                                                                      {"upper", Json(km.upper)}, {"median_days", std::isfinite(km.median) ? Json(km.median) : Json(nullptr)}})}});
  }
  if (op == "linguistics.dynamics.field") {
    const auto c = corpus_of(r);
    const auto f = lx::dynamics::field(c, instant(r, "at", 0), static_cast<int>(num(r, "resolution", 9)), layer_from(r.find("layer")), string_set(r, "relations"),
                                       static_cast<std::size_t>(num(r, "k", 4)), static_cast<std::size_t>(num(r, "permutations", 999)));
    Json cells = Json::array();
    for (std::size_t i = 0; i < f.cells.size(); i++) {
      Json x = cell_json(f.cells[i]);
      x.set("relations", Json(f.relations[i]));
      cells.push(x);
    }
    Json o = Json::object({{"resolution", Json(f.resolution)}, {"cells", cells}, {"tested", Json(f.tested)}});
    if (f.tested) o.set("moran", moran_json(f.moran));
    return o;
  }

  // ---- linked data and materials ----
  if (op == "linguistics.linked.write") {
    const auto c = corpus_of(r);
    lx::linked::Options o;
    o.base = str(r, "base", o.base);
    o.layer = layer_from(r.find("layer"));
    if (const Json* rs = r.find("readings"); rs && rs->is_array())
      for (std::size_t i = 0; i < rs->size(); i++) {
        const Json one = Json::object({{"t", (*rs)[i]}});
        o.readings.push_back(instant(one, "t", 0));
      }
    if (const Json* reader = r.find("reader")) {
      const auto v = lx::protocols::view(c, reader_from(reader), instant(r, "at", 0));
      const auto e = lx::linked::publish(v, o);
      return Json::object({{"refused", Json(e.refused)}, {"reason", Json(e.reason)}, {"text", Json(e.text)}, {"notices", Json(e.notices)}, {"withheld", Json(e.withheld)}});
    }
    return Json::object({{"refused", Json(false)}, {"text", Json(lx::linked::trig(c, o))}});
  }
  if (op == "linguistics.linked.read") {
    const auto rd = lx::linked::read_trig(str(r, "text"));
    return Json::object({{"faults", faults_json(rd.faults)}, {"corpus", corpus_json(rd.corpus)}});
  }
  if (op == "linguistics.material.inspect") {
    const std::string bytes = read_file(str(r, "path"));
    auto m = r.find("material") ? material_from(r["material"]) : lx::materials::Material{};
    if (m.media_type.empty()) m.media_type = str(r, "media_type");
    const std::string digest = archeion::fixity::sha256_hex(bytes);
    if (m.sha256.empty()) m.sha256 = digest;
    const auto described = lx::materials::describe(bytes, m.media_type);
    return Json::object({{"sha256", Json(digest)}, {"bytes", u64_json(bytes.size())}, {"descriptor", descriptor_json(described)},
                         {"effective", descriptor_json(lx::materials::effective(m, bytes))}, {"faults", faults_json(lx::materials::inspect(m, bytes))}});
  }
  throw std::invalid_argument("no operation " + op);
}

}  // namespace science::linguistics
