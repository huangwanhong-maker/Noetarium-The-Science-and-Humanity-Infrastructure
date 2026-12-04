// The JSON forms of the linguistics domain (ADR 0215): declared languages, interlinear glosses and corpora (`noetarium.corpus/1`),
// read and written exactly, for the API's composition (`science/linguistics.hpp`).
//
// A time is given as ISO 8601 text ("2026-12", "2026-12-05T10:00:00Z", "1890/1910") or as {start, end, precision, text} in
// seconds since 1970 (UTC), which is how it is written back. A place is {lat, lon, radius} in degrees on WGS 84 and metres. An
// anchor is {material, fragment} with a Media Fragment (t=, xywh=) or "char=begin,end" with exact/prefix/suffix, or {material,
// node}. A language is given whole as JSON, or as {declaration: text} (languages::canonical's text). Unknown keys are ignored;
// a value of the wrong type is refused with its path.

#pragma once

#include "json.hpp"

#include <linguistics/corpus/corpus.hpp>
#include <linguistics/protocols/protocols.hpp>

#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::linguistics {

namespace lx = ::linguistics;
namespace lang = ::linguistics::languages;
namespace lc = ::linguistics::corpus;

namespace forms {

inline std::invalid_argument refused(const std::string& where, const std::string& what) { return std::invalid_argument(where + ": " + what); }

inline const Json& at(const Json& j, const char* key) { return j[key]; }
inline std::string str(const Json& j, const char* key, const std::string& fallback = {}) {
  const Json* v = j.find(key);
  if (!v || v->is_null()) return fallback;
  if (!v->is_string()) throw refused(key, "is not text");
  return v->as_string();
}
inline double num(const Json& j, const char* key, double fallback = 0) {
  const Json* v = j.find(key);
  if (!v || v->is_null()) return fallback;
  if (v->is_string()) return std::strtod(v->as_string().c_str(), nullptr);
  if (!v->is_number()) throw refused(key, "is not a number");
  return v->as_number();
}
inline bool flag(const Json& j, const char* key, bool fallback = false) {
  const Json* v = j.find(key);
  if (!v || v->is_null()) return fallback;
  if (!v->is_bool()) throw refused(key, "is not true or false");
  return v->as_bool();
}
inline std::uint64_t u64(const Json& j, const char* key, std::uint64_t fallback = 0) {
  const Json* v = j.find(key);
  if (!v || v->is_null()) return fallback;
  if (v->is_string()) return std::strtoull(v->as_string().c_str(), nullptr, 10);
  if (!v->is_number() || v->as_number() < 0) throw refused(key, "is not a whole number");
  return static_cast<std::uint64_t>(std::llround(v->as_number()));
}
// A whole number written as a number while exact in a double, as text beyond 2^53.
inline Json u64_json(std::uint64_t v) { return v < (1ull << 53) ? Json(static_cast<double>(v)) : Json(std::to_string(v)); }
inline std::vector<std::string> strings(const Json& j, const char* key) {
  std::vector<std::string> out;
  const Json* v = j.find(key);
  if (!v || v->is_null()) return out;
  if (!v->is_array()) throw refused(key, "is not a list");
  for (const auto& x : v->as_array()) {
    if (!x.is_string()) throw refused(key, "holds something that is not text");
    out.push_back(x.as_string());
  }
  return out;
}
inline std::map<std::string, std::string> string_map(const Json& j, const char* key) {
  std::map<std::string, std::string> out;
  const Json* v = j.find(key);
  if (!v || v->is_null()) return out;
  if (!v->is_object()) throw refused(key, "is not an object");
  for (const auto& [k, x] : v->as_object()) out[k] = x.text();
  return out;
}
inline Json string_map_json(const std::map<std::string, std::string>& m) {
  Json o = Json::object();
  for (const auto& [k, v] : m) o.set(k, Json(v));
  return o;
}
inline Json faults_json(const std::vector<lx::Fault>& f) {
  Json a = Json::array();
  for (const auto& x : f) a.push(Json::object({{"where", Json(x.where)}, {"what", Json(x.what)}}));
  return a;
}

// ---- time and place -----------------------------------------------------------------------------------------------------------

inline lx::Precision precision_of(const std::string& n) {
  for (lx::Precision p : {lx::Precision::none, lx::Precision::year, lx::Precision::month, lx::Precision::day, lx::Precision::minute, lx::Precision::second})
    if (n == lx::precision_name(p)) return p;
  return lx::Precision::none;
}
inline lx::When when_from(const Json* v, const std::string& where) {
  lx::When w;
  if (!v || v->is_null()) return w;
  if (v->is_string()) {
    if (v->as_string().empty()) return w;
    std::string fault;
    w = lx::read_when(v->as_string(), &fault);
    if (!fault.empty()) throw refused(where, fault);
    return w;
  }
  if (!v->is_object()) throw refused(where, "a time is ISO 8601 text or {start, end, precision, text}");
  w.known = true;
  w.start = num(*v, "start");
  w.end = num(*v, "end", w.start);
  w.precision = precision_of(str(*v, "precision", "second"));
  w.text = str(*v, "text");
  return w;
}
inline Json when_json(const lx::When& w) {
  if (!w.known) return Json(nullptr);
  Json o = Json::object({{"start", Json(w.start)}, {"end", Json(w.end)}, {"precision", Json(lx::precision_name(w.precision))}});
  o.set("text", Json(w.text.empty() ? lx::iso_utc(w.start) : w.text));
  o.set("iso", Json(lx::iso_utc(w.start)));
  if (!w.instant()) o.set("iso_end", Json(lx::iso_utc(w.end)));
  return o;
}
inline lx::Place place_from(const Json* v, const std::string& where) {
  if (!v || v->is_null()) return {};
  if (!v->is_object()) throw refused(where, "a place is {lat, lon, radius}");
  return lx::at(num(*v, "lat"), num(*v, "lon"), num(*v, "radius"));
}
inline Json place_json(const lx::Place& p) {
  if (!p.known) return Json(nullptr);
  return Json::object({{"lat", Json(p.lat_deg)}, {"lon", Json(p.lon_deg)}, {"radius", Json(p.radius_m)}});
}

// ---- languages ----------------------------------------------------------------------------------------------------------------

inline lang::Etymology etymology_from(const Json* v) {
  lang::Etymology e;
  if (!v || !v->is_object()) return e;
  const std::string k = str(*v, "kind", "unknown");
  using K = lang::Etymology::Kind;
  e.kind = k == "inherited" ? K::inherited : k == "borrowed" ? K::borrowed : k == "coined" ? K::coined : K::unknown;
  e.source_language = str(*v, "source_language");
  e.source_entry = str(*v, "source_entry");
  e.changes = strings(*v, "changes");
  e.note = str(*v, "note");
  return e;
}
inline Json etymology_json(const lang::Etymology& e) {
  return Json::object({{"kind", Json(lang::kind_name(e.kind))}, {"source_language", Json(e.source_language)}, {"source_entry", Json(e.source_entry)},
                       {"changes", Json(e.changes)}, {"note", Json(e.note)}});
}

inline lang::Phoneme phoneme_from(const Json& v, const std::string& where) {
  if (v.is_string()) {
    const auto p = lang::lookup(v.as_string());
    if (!p) throw refused(where, "/" + v.as_string() + "/ is not in the IPA table; declare its features");
    return *p;
  }
  if (!v.is_object()) throw refused(where, "a phoneme is its IPA symbol or {symbol, consonant, place, manner, voiced, height, backness, rounded}");
  const std::string sym = str(v, "symbol");
  const bool declared = v.find("consonant") != nullptr;
  if (!declared) {
    const auto p = lang::lookup(sym);
    if (!p) throw refused(where, "/" + sym + "/ is not in the IPA table; declare its features");
    return *p;
  }
  lang::Phoneme p;
  p.symbol = sym;
  p.consonant = flag(v, "consonant", true);
  p.place = str(v, "place");
  p.manner = str(v, "manner");
  p.voiced = flag(v, "voiced");
  p.height = str(v, "height");
  p.backness = str(v, "backness");
  p.rounded = flag(v, "rounded");
  p.declared = flag(v, "declared", true);
  return p;
}
inline Json phoneme_json(const lang::Phoneme& p) {
  Json o = Json::object({{"symbol", Json(p.symbol)}, {"consonant", Json(p.consonant)}});
  if (p.consonant) {
    o.set("place", Json(p.place));
    o.set("manner", Json(p.manner));
    o.set("voiced", Json(p.voiced));
  } else {
    o.set("height", Json(p.height));
    o.set("backness", Json(p.backness));
    o.set("rounded", Json(p.rounded));
  }
  o.set("modifiers", Json(p.modifiers));
  o.set("declared", Json(p.declared));
  return o;
}

// A production as {lhs, rhs, weight} or as text "S -> NP VP @2".
inline lang::Production production_from(const Json& v, const std::string& where) {
  lang::Production p;
  if (v.is_string()) {
    const std::string& s = v.as_string();
    const auto arrow = s.find("->");
    if (arrow == std::string::npos) throw refused(where, "a production is written 'A -> x y @weight'");
    std::string lhs = s.substr(0, arrow), rest = s.substr(arrow + 2);
    const auto at = rest.rfind('@');
    if (at != std::string::npos) {
      p.weight = std::strtod(rest.c_str() + at + 1, nullptr);
      rest = rest.substr(0, at);
    }
    const auto trim = [](std::string x) {
      const auto a = x.find_first_not_of(" \t"), b = x.find_last_not_of(" \t");
      return a == std::string::npos ? std::string() : x.substr(a, b - a + 1);
    };
    p.lhs = trim(lhs);
    std::istringstream xs(rest);
    for (std::string x; xs >> x;) p.rhs.push_back(x);
    return p;
  }
  if (!v.is_object()) throw refused(where, "a production is {lhs, rhs, weight} or 'A -> x y @weight'");
  p.lhs = str(v, "lhs");
  p.rhs = strings(v, "rhs");
  p.weight = num(v, "weight", 1);
  return p;
}

inline lang::Language language_from(const Json& v) {
  if (!v.is_object()) throw refused("language", "is not an object");
  if (const Json* d = v.find("declaration"); d && d->is_string()) {
    std::vector<lx::Fault> f;
    auto l = lang::read_declaration(d->as_string(), &f);
    if (!f.empty()) throw refused("language declaration " + f[0].where, f[0].what);
    return l;
  }
  lang::Language l;
  l.id = str(v, "id");
  l.name = str(v, "name");
  l.codes = strings(v, "codes");
  l.constructed = flag(v, "constructed");
  l.parent = str(v, "parent");
  l.changes = strings(v, "changes");
  l.source = str(v, "source");
  if (const Json* inv = v.find("inventory"); inv && inv->is_array())
    for (const auto& p : inv->as_array()) l.inventory.push_back(phoneme_from(p, "language " + l.id + " inventory"));
  if (const Json* o = v.find("orthography"); o && o->is_object()) {
    l.orthography.fold_case = flag(*o, "fold_case");
    l.orthography.punctuation = str(*o, "punctuation", l.orthography.punctuation);
    if (const Json* g = o->find("graphemes")) {
      if (g->is_array())
        for (const auto& x : g->as_array()) l.orthography.graphemes.push_back({str(x, "grapheme"), strings(x, "phonemes")});
      else if (g->is_object())
        for (const auto& [k, x] : g->as_object()) {
          lang::Grapheme gr;
          gr.grapheme = k;
          if (x.is_string()) gr.phonemes = {x.as_string()};
          else for (const auto& p : x.as_array()) gr.phonemes.push_back(p.text());
          l.orthography.graphemes.push_back(gr);
        }
    }
  } else {
    for (const auto& p : l.inventory) l.orthography.graphemes.push_back({p.symbol, {p.symbol}});  // no orthography: each phoneme spelt by its symbol
  }
  if (const Json* pt = v.find("phonotactics"); pt && pt->is_object()) {
    if (const Json* cl = pt->find("classes"); cl && cl->is_object())
      for (const auto& [k, x] : cl->as_object())
        for (const auto& p : x.as_array()) l.phonotactics.classes[k].push_back(p.text());
    l.phonotactics.syllables = strings(*pt, "syllables");
  }
  if (const Json* lex = v.find("lexicon"); lex && lex->is_array())
    for (const auto& x : lex->as_array()) {
      lang::Entry e;
      e.id = str(x, "id");
      e.form = str(x, "form");
      e.category = str(x, "category");
      e.gloss = str(x, "gloss");
      e.meaning = str(x, "meaning");
      e.weight = num(x, "weight", 1);
      e.etymology = etymology_from(x.find("etymology"));
      if (e.id.empty()) e.id = e.form;
      l.lexicon.push_back(e);
    }
  if (const Json* af = v.find("affixes"); af && af->is_array())
    for (const auto& x : af->as_array()) {
      lang::Affix a;
      a.id = str(x, "id");
      a.form = str(x, "form");
      a.gloss = str(x, "gloss");
      a.position = str(x, "position", "suffix") == "prefix" ? lang::Position::prefix : lang::Position::suffix;
      a.categories = strings(x, "categories");
      a.slot = static_cast<int>(num(x, "slot"));
      a.etymology = etymology_from(x.find("etymology"));
      l.affixes.push_back(a);
    }
  if (const Json* sy = v.find("syntax"); sy && sy->is_object()) {
    l.syntax.start = str(*sy, "start", "S");
    if (const Json* ps = sy->find("productions"); ps && ps->is_array())
      for (const auto& p : ps->as_array()) l.syntax.productions.push_back(production_from(p, "language " + l.id + " syntax"));
  }
  for (const auto& x : strings(v, "labels")) l.labels.insert(x);
  return l;
}

inline Json language_json(const lang::Language& l) {
  Json o = Json::object({{"id", Json(l.id)}, {"name", Json(l.name)}, {"codes", Json(l.codes)}, {"constructed", Json(l.constructed)},
                         {"parent", Json(l.parent)}, {"changes", Json(l.changes)}, {"source", Json(l.source)}});
  Json inv = Json::array();
  for (const auto& p : l.inventory) inv.push(phoneme_json(p));
  o.set("inventory", inv);
  Json gr = Json::array();
  for (const auto& g : l.orthography.graphemes) gr.push(Json::object({{"grapheme", Json(g.grapheme)}, {"phonemes", Json(g.phonemes)}}));
  o.set("orthography", Json::object({{"graphemes", gr}, {"fold_case", Json(l.orthography.fold_case)}, {"punctuation", Json(l.orthography.punctuation)}}));
  Json cl = Json::object();
  for (const auto& [k, v] : l.phonotactics.classes) cl.set(k, Json(v));
  o.set("phonotactics", Json::object({{"classes", cl}, {"syllables", Json(l.phonotactics.syllables)}}));
  Json lex = Json::array();
  for (const auto& e : l.lexicon)
    lex.push(Json::object({{"id", Json(e.id)}, {"form", Json(e.form)}, {"category", Json(e.category)}, {"gloss", Json(e.gloss)}, {"meaning", Json(e.meaning)},
                           {"weight", Json(e.weight)}, {"etymology", etymology_json(e.etymology)}}));
  o.set("lexicon", lex);
  Json af = Json::array();
  for (const auto& a : l.affixes)
    af.push(Json::object({{"id", Json(a.id)}, {"form", Json(a.form)}, {"gloss", Json(a.gloss)}, {"position", Json(a.position == lang::Position::prefix ? "prefix" : "suffix")},
                          {"categories", Json(a.categories)}, {"slot", Json(a.slot)}, {"etymology", etymology_json(a.etymology)}}));
  o.set("affixes", af);
  Json ps = Json::array();
  for (const auto& p : l.syntax.productions) ps.push(Json::object({{"lhs", Json(p.lhs)}, {"rhs", Json(p.rhs)}, {"weight", Json(p.weight)}}));
  o.set("syntax", Json::object({{"start", Json(l.syntax.start)}, {"productions", ps}}));
  o.set("labels", Json(std::vector<std::string>(l.labels.begin(), l.labels.end())));
  o.set("digest", Json(lang::digest(l)));
  return o;
}

// ---- glosses ------------------------------------------------------------------------------------------------------------------

inline lx::glossing::Interlinear gloss_from(const Json& v) {
  lx::glossing::Interlinear g;
  g.language = str(v, "language");
  g.text = str(v, "text");
  g.words = strings(v, "words");
  g.segmented = strings(v, "segmented");
  g.glosses = strings(v, "glosses");
  g.translation = str(v, "translation");
  g.literal = flag(v, "literal");
  return g;
}
inline Json gloss_json(const lx::glossing::Interlinear& g) {
  return Json::object({{"language", Json(g.language)}, {"text", Json(g.text)}, {"words", Json(g.words)}, {"segmented", Json(g.segmented)},
                       {"glosses", Json(g.glosses)}, {"translation", Json(g.translation)}, {"literal", Json(g.literal)}, {"printed", Json(lx::glossing::print(g))}});
}

// ---- materials and anchors ----------------------------------------------------------------------------------------------------

inline lx::materials::Descriptor descriptor_from(const Json* v) {
  lx::materials::Descriptor d;
  if (!v || !v->is_object()) return d;
  d.medium = lx::materials::medium_of(str(*v, "medium", "other"));
  d.bytes = u64(*v, "bytes");
  d.sample_rate = num(*v, "sample_rate");
  d.channels = static_cast<int>(num(*v, "channels"));
  d.bits = static_cast<int>(num(*v, "bits"));
  d.frames = u64(*v, "frames");
  d.width = static_cast<int>(num(*v, "width"));
  d.height = static_cast<int>(num(*v, "height"));
  d.duration_s = num(*v, "duration_s");
  d.frame_rate = num(*v, "frame_rate");
  d.characters = u64(*v, "characters");
  d.triples = u64(*v, "triples");
  d.format = str(*v, "format");
  return d;
}
inline Json descriptor_json(const lx::materials::Descriptor& d) {
  return Json::object({{"medium", Json(lx::materials::medium_name(d.medium))}, {"bytes", u64_json(d.bytes)}, {"sample_rate", Json(d.sample_rate)},
                       {"channels", Json(d.channels)}, {"bits", Json(d.bits)}, {"frames", u64_json(d.frames)}, {"width", Json(d.width)}, {"height", Json(d.height)},
                       {"duration_s", Json(d.duration())}, {"frame_rate", Json(d.frame_rate)}, {"characters", u64_json(d.characters)}, {"triples", u64_json(d.triples)},
                       {"format", Json(d.format)}});
}
inline lx::materials::Material material_from(const Json& v) {
  lx::materials::Material m;
  m.id = str(v, "id");
  m.sha256 = str(v, "sha256");
  m.media_type = str(v, "media_type");
  m.title = str(v, "title");
  m.licence = str(v, "licence");
  m.rights = str(v, "rights");
  m.made_how = str(v, "made_how");
  m.made_by = str(v, "made_by");
  m.made_when = str(v, "made_when");
  m.derived_from = str(v, "derived_from");
  m.protocol = str(v, "protocol");
  m.descriptor = descriptor_from(v.find("descriptor"));
  if (!v.find("descriptor") && !m.media_type.empty()) m.descriptor.medium = lx::materials::medium_of_type(m.media_type);
  return m;
}
inline Json material_json(const lx::materials::Material& m) {
  return Json::object({{"id", Json(m.id)}, {"sha256", Json(m.sha256)}, {"media_type", Json(m.media_type)}, {"title", Json(m.title)}, {"licence", Json(m.licence)},
                       {"rights", Json(m.rights)}, {"made_how", Json(m.made_how)}, {"made_by", Json(m.made_by)}, {"made_when", Json(m.made_when)},
                       {"derived_from", Json(m.derived_from)}, {"protocol", Json(m.protocol)}, {"descriptor", descriptor_json(m.descriptor)}});
}
inline lx::materials::Selector selector_from(const Json& v, const std::string& where) {
  lx::materials::Selector s;
  if (const std::string node = str(v, "node"); !node.empty()) {
    s.kind = lx::materials::SelectorKind::node;
    s.node = node;
    return s;
  }
  if (const std::string f = str(v, "fragment"); !f.empty()) {
    const auto r = lx::materials::parse_fragment(f);
    if (!r) throw refused(where, "the fragment " + f + " does not read (t=a,b; xywh=pixel:x,y,w,h; char=a,b)");
    s = *r;
  }
  s.exact = str(v, "exact", s.exact);
  s.prefix = str(v, "prefix", s.prefix);
  s.suffix = str(v, "suffix", s.suffix);
  return s;
}
inline Json anchor_json(const lx::materials::Anchor& a) {
  const auto& s = a.selector;
  Json o = Json::object({{"material", Json(a.material)}, {"kind", Json(lx::materials::selector_name(s.kind))}});
  if (s.kind == lx::materials::SelectorKind::node) o.set("node", Json(s.node));
  else o.set("fragment", Json(lx::materials::fragment(s)));
  if (s.kind == lx::materials::SelectorKind::time || s.kind == lx::materials::SelectorKind::time_region) {
    o.set("t0", Json(s.t0));
    o.set("t1", Json(s.t1));
  }
  if (s.kind == lx::materials::SelectorKind::region || s.kind == lx::materials::SelectorKind::time_region)
    o.set("box", Json::array({Json(s.x), Json(s.y), Json(s.w), Json(s.h)}));
  if (s.kind == lx::materials::SelectorKind::text) {
    o.set("begin", u64_json(s.begin));
    o.set("end", u64_json(s.end));
  }
  if (!s.exact.empty()) o.set("exact", Json(s.exact));
  if (!s.prefix.empty()) o.set("prefix", Json(s.prefix));
  if (!s.suffix.empty()) o.set("suffix", Json(s.suffix));
  return o;
}

// ---- the corpus ---------------------------------------------------------------------------------------------------------------

template <class E>
E enum_from(const Json& v, const char* key, E fallback, std::initializer_list<E> all, const std::string& where) {
  const std::string s = str(v, key);
  if (s.empty()) return fallback;
  if (const auto e = lc::parse_enum<E>(s, all)) return *e;
  throw refused(where + " " + key, "'" + s + "' is not one of its values");
}
inline lc::Grade grade_from(const Json& v, const std::string& where, lc::Grade fallback = lc::Grade::B) {
  return enum_from<lc::Grade>(v, "grade", fallback, {lc::Grade::A, lc::Grade::B, lc::Grade::C}, where);
}

inline lc::Corpus corpus_from(const Json& v) {
  if (!v.is_object()) throw refused("corpus", "is not an object");
  lc::Corpus c;
  c.id = str(v, "id");
  c.name = str(v, "name");
  const std::string schema = str(v, "schema");
  if (schema.empty()) c.schema = lc::default_schema();
  else {
    const auto r = kategoria::ontologies::read(schema);
    if (!r.faults.empty()) throw refused("corpus schema, line " + std::to_string(r.faults[0].line), r.faults[0].message);
    c.schema = r.ontology;
  }
  if (const Json* ls = v.find("languages"); ls && ls->is_array())
    for (const auto& x : ls->as_array()) c.languages.push_back(language_from(x));
  if (const Json* ms = v.find("materials"); ms && ms->is_array())
    for (const auto& x : ms->as_array()) c.materials.push_back(material_from(x));
  if (const Json* es = v.find("entities"); es && es->is_array())
    for (const auto& x : es->as_array()) {
      lc::Entity e;
      e.id = str(x, "id");
      e.kind = str(x, "kind");
      e.name = str(x, "name");
      e.axes = string_map(x, "axes");
      e.place = place_from(x.find("place"), "entity " + e.id + " place");
      e.when = when_from(x.find("when"), "entity " + e.id + " when");
      e.language = str(x, "language");
      e.identifiers = strings(x, "identifiers");
      e.protocol = str(x, "protocol");
      e.note = str(x, "note");
      c.entities.push_back(e);
    }
  if (const Json* is = v.find("items"); is && is->is_array())
    for (const auto& x : is->as_array()) {
      lc::Item i;
      i.id = str(x, "id");
      const std::string where = "item " + i.id;
      i.kind = str(x, "kind");
      i.languages = strings(x, "languages");
      i.text = str(x, "text");
      i.translations = string_map(x, "translations");
      if (const Json* gs = x.find("glosses"); gs && gs->is_array())
        for (const auto& g : gs->as_array()) i.glosses.push_back(gloss_from(g));
      if (const Json* ps = x.find("producers"); ps && ps->is_array())
        for (const auto& p : ps->as_array()) i.producers.push_back({str(p, "entity"), str(p, "role")});
      i.when = when_from(x.find("when"), where + " when");
      i.place = place_from(x.find("place"), where + " place");
      if (const Json* as = x.find("anchors"); as && as->is_array())
        for (const auto& a : as->as_array()) i.anchors.push_back({str(a, "material"), selector_from(a, where + " anchor")});
      using lc::Origin;
      i.origin = enum_from<Origin>(x, "origin", Origin::attested, {Origin::attested, Origin::elicited, Origin::transcribed, Origin::translated, Origin::generated, Origin::invented}, where);
      i.generator = str(x, "generator");
      i.generator_digest = str(x, "generator_digest");
      i.seed = u64(x, "seed");
      i.protocol = str(x, "protocol");
      if (const Json* ms = x.find("mentions"); ms && ms->is_array())
        for (const auto& m : ms->as_array()) {
          lc::Mention mm;
          mm.id = str(m, "id");
          mm.begin = u64(m, "begin");
          mm.end = u64(m, "end");
          mm.quote = str(m, "quote");
          mm.entity = str(m, "entity");
          mm.basis = str(m, "basis");
          mm.by = str(m, "by");
          mm.grade = grade_from(m, where + " mention " + mm.id);
          i.mentions.push_back(mm);
        }
      i.note = str(x, "note");
      c.items.push_back(i);
    }
  if (const Json* as = v.find("attestations"); as && as->is_array())
    for (const auto& x : as->as_array()) {
      lc::Attestation a;
      a.id = str(x, "id");
      const std::string where = "attestation " + a.id;
      a.relation = str(x, "relation");
      a.subject = str(x, "subject");
      a.object = str(x, "object");
      using lc::Change;
      using lc::Basis;
      a.change = enum_from<Change>(x, "change", Change::holds, {Change::holds, Change::begins, Change::ends, Change::denies}, where);
      a.holder = str(x, "holder");
      a.basis = enum_from<Basis>(x, "basis", Basis::report, {Basis::self_report, Basis::report, Basis::observation, Basis::inference, Basis::generated}, where);
      a.item = str(x, "item");
      a.mentions = strings(x, "mentions");
      a.valid = when_from(x.find("valid"), where + " valid");
      a.grade = grade_from(x, where);
      a.intensity = num(x, "intensity", std::numeric_limits<double>::quiet_NaN());
      a.recorded_by = str(x, "recorded_by");
      a.note = str(x, "note");
      c.attestations.push_back(a);
    }
  if (const Json* ps = v.find("protocols"); ps && ps->is_array())
    for (const auto& x : ps->as_array()) {
      lc::Protocol p;
      p.id = str(x, "id");
      p.name = str(x, "name");
      p.audience = str(x, "audience", "public");
      p.roles = strings(x, "roles");
      p.embargo = when_from(x.find("embargo"), "protocol " + p.id + " embargo");
      if (const Json* m = x.find("months"); m && m->is_array())
        for (const auto& k : m->as_array()) p.months.push_back(static_cast<int>(k.as_number()));
      p.place = str(x, "place", "exact");
      p.exportable = flag(x, "exportable", true);
      p.notices = strings(x, "notices");
      p.authority = str(x, "authority");
      c.protocols.push_back(p);
    }
  if (const Json* ks = v.find("consents"); ks && ks->is_array())
    for (const auto& x : ks->as_array()) {
      lc::Consent k;
      k.id = str(x, "id");
      k.person = str(x, "person");
      for (const auto& s : strings(x, "scopes")) k.scopes.insert(s);
      k.given = when_from(x.find("given"), "consent " + k.id + " given");
      k.withdrawn = when_from(x.find("withdrawn"), "consent " + k.id + " withdrawn");
      k.items = strings(x, "items");
      k.note = str(x, "note");
      c.consents.push_back(k);
    }
  return c;
}

inline Json corpus_json(const lc::Corpus& c) {
  Json o = Json::object({{"format", Json("noetarium.corpus/1")}, {"id", Json(c.id)}, {"name", Json(c.name)}, {"schema", Json(kategoria::ontologies::print(c.schema))}});
  Json ls = Json::array();
  for (const auto& l : c.languages) ls.push(language_json(l));
  o.set("languages", ls);
  Json ms = Json::array();
  for (const auto& m : c.materials) ms.push(material_json(m));
  o.set("materials", ms);
  Json es = Json::array();
  for (const auto& e : c.entities)
    es.push(Json::object({{"id", Json(e.id)}, {"kind", Json(e.kind)}, {"name", Json(e.name)}, {"axes", string_map_json(e.axes)}, {"place", place_json(e.place)},
                          {"when", when_json(e.when)}, {"language", Json(e.language)}, {"identifiers", Json(e.identifiers)}, {"protocol", Json(e.protocol)},
                          {"note", Json(e.note)}}));
  o.set("entities", es);
  Json is = Json::array();
  for (const auto& i : c.items) {
    Json gs = Json::array(), ps = Json::array(), as = Json::array(), mn = Json::array();
    for (const auto& g : i.glosses) gs.push(gloss_json(g));
    for (const auto& p : i.producers) ps.push(Json::object({{"entity", Json(p.entity)}, {"role", Json(p.role)}}));
    for (const auto& a : i.anchors) as.push(anchor_json(a));
    for (const auto& m : i.mentions)
      mn.push(Json::object({{"id", Json(m.id)}, {"begin", u64_json(m.begin)}, {"end", u64_json(m.end)}, {"quote", Json(m.quote)}, {"entity", Json(m.entity)},
                            {"basis", Json(m.basis)}, {"by", Json(m.by)}, {"grade", Json(lc::name(m.grade))}}));
    is.push(Json::object({{"id", Json(i.id)}, {"kind", Json(i.kind)}, {"languages", Json(i.languages)}, {"text", Json(i.text)},
                          {"translations", string_map_json(i.translations)}, {"glosses", gs}, {"producers", ps}, {"when", when_json(i.when)},
                          {"place", place_json(i.place)}, {"anchors", as}, {"origin", Json(lc::name(i.origin))}, {"generator", Json(i.generator)},
                          {"generator_digest", Json(i.generator_digest)}, {"seed", u64_json(i.seed)}, {"protocol", Json(i.protocol)}, {"mentions", mn},
                          {"note", Json(i.note)}}));
  }
  o.set("items", is);
  Json at = Json::array();
  for (const auto& a : c.attestations) {
    Json x = Json::object({{"id", Json(a.id)}, {"relation", Json(a.relation)}, {"subject", Json(a.subject)}, {"object", Json(a.object)},
                           {"change", Json(lc::name(a.change))}, {"holder", Json(a.holder)}, {"basis", Json(lc::name(a.basis))}, {"item", Json(a.item)},
                           {"mentions", Json(a.mentions)}, {"valid", when_json(a.valid)}, {"grade", Json(lc::name(a.grade))},
                           {"recorded_by", Json(a.recorded_by)}, {"note", Json(a.note)}});
    x.set("intensity", std::isfinite(a.intensity) ? Json(a.intensity) : Json(nullptr));
    at.push(x);
  }
  o.set("attestations", at);
  Json ps = Json::array();
  for (const auto& p : c.protocols)
    ps.push(Json::object({{"id", Json(p.id)}, {"name", Json(p.name)}, {"audience", Json(p.audience)}, {"roles", Json(p.roles)}, {"embargo", when_json(p.embargo)},
                          {"months", Json(p.months)}, {"place", Json(p.place)}, {"exportable", Json(p.exportable)}, {"notices", Json(p.notices)},
                          {"authority", Json(p.authority)}}));
  o.set("protocols", ps);
  Json ks = Json::array();
  for (const auto& k : c.consents)
    ks.push(Json::object({{"id", Json(k.id)}, {"person", Json(k.person)}, {"scopes", Json(std::vector<std::string>(k.scopes.begin(), k.scopes.end()))},
                          {"given", when_json(k.given)}, {"withdrawn", when_json(k.withdrawn)}, {"items", Json(k.items)}, {"note", Json(k.note)}}));
  o.set("consents", ks);
  return o;
}

// ---- layers and readers -------------------------------------------------------------------------------------------------------

inline lc::Layer layer_from(const Json* v) {
  lc::Layer L;
  if (!v || !v->is_object()) return L;
  L.lowest = grade_from(*v, "layer", lc::Grade::B);
  if (const std::string s = str(*v, "lowest"); !s.empty())
    L.lowest = lc::parse_enum<lc::Grade>(s, {lc::Grade::A, lc::Grade::B, lc::Grade::C}).value_or(lc::Grade::B);
  L.generated = flag(*v, "generated");
  L.invented = flag(*v, "invented");
  if (const Json* h = v->find("horizon_days"); h && h->is_number()) L.horizon_s = h->as_number() * 86400.0;
  for (const auto& h : strings(*v, "holders")) L.holders.insert(h);
  return L;
}
inline Json layer_json(const lc::Layer& L) {
  return Json::object({{"lowest", Json(lc::name(L.lowest))}, {"generated", Json(L.generated)}, {"invented", Json(L.invented)},
                       {"horizon_days", std::isfinite(L.horizon_s) ? Json(L.horizon_s / 86400.0) : Json(nullptr)},
                       {"holders", Json(std::vector<std::string>(L.holders.begin(), L.holders.end()))}});
}
inline lx::protocols::Reader reader_from(const Json* v) {
  lx::protocols::Reader r;
  if (!v || !v->is_object()) return r;
  r.id = str(*v, "id");
  for (const auto& x : strings(*v, "roles")) r.roles.insert(x);
  r.keeper = flag(*v, "keeper");
  r.use = str(*v, "use", "public");
  return r;
}
// An instant: seconds since 1970, or ISO 8601 text (the start of what it names).
inline double instant(const Json& j, const char* key, double fallback) {
  const Json* v = j.find(key);
  if (!v || v->is_null()) return fallback;
  if (v->is_number()) return v->as_number();
  if (v->is_string()) {
    std::string f;
    const auto w = lx::read_when(v->as_string(), &f);
    if (!f.empty() || !w.known) throw refused(key, f.empty() ? "not a time" : f);
    return w.start;
  }
  throw refused(key, "an instant is seconds since 1970 or ISO 8601 text");
}

}  // namespace forms
}  // namespace science::linguistics
