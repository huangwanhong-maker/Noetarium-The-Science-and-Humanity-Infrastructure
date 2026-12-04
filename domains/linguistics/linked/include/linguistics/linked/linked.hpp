// The corpus as linked data (ADR 0215): written as RDF on symploke, read back, and compared up to the names of blank nodes.
//
// WHAT IS WRITTEN. Every part of a corpus is a resource under the corpus's own IRI (base + id + "/" + section + "/" + id, each id
// percent-encoded): its entities, items, attestations, materials, protocols, consents and declared languages, with the corpus's
// schema as kategoria's text. What the corpus's own vocabulary (lg:, https://noetarium.org/ns/linguistics#) writes is what is read
// back, exactly; beside it the writer adds, for others, the standard vocabularies' view of the same things, which the reader never
// reads and the writer makes again from what it read:
//
//   W3C Web Annotation    an item's anchors as specific resources of a material with Media Fragments (t=, xywh=) and text
//                         positions and quotes; each mention as an annotation whose body is the entity it refers to, motivated
//                         by identifying (W3C 2017, Web Annotation Data Model, §4);
//   OntoLex-Lemon         a declared language's lexicon: its entries with their canonical forms, written with the language's
//                         BCP 47 tag (a private-use tag "qaa-x-…" for a created language), and their senses (W3C Ontology-Lexica
//                         Community Group 2016);
//   Ligt                  an interlinear gloss as an utterance with a word tier and a morph tier, ordered by next links (Chiarcos
//                         and Ionov 2019, namespace http://purl.org/ligt/ligt-0.3#); *Caveat.* only Ligt's tiers, items and their
//                         order are written, and the mapping has not been held to Ligt's published validator;
//   PROV-O                producers as attributions, items as derived from what they anchor, a derived language from its parent;
//   GeoSPARQL             places as WKT points in CRS84 (longitude first);
//   RDF reification       each attestation as an rdf:Statement of its subject, relation and object.
//
// THE REGISTERS. An attestation is written as a resource that names its subject, relation and object, never as the triple
// (subject relation object): RDF's reification does not assert what it describes (RDF 1.1 Semantics, §D), which is what an item
// does to a relation. The triple itself appears only in a named graph of a reading, when one is asked: the relations that hold at
// an instant under a layer, the graph described in the default graph with the instant and the attestations that decided it.
//
// PROTOCOLS. What is written of a reader's view (protocols::view) is what that reader may see; a view that a protocol forbids to
// export is refused whole, and the notices of the view travel with what is written.

#pragma once

#include <linguistics/corpus/corpus.hpp>
#include <linguistics/protocols/protocols.hpp>

#include <symploke/canonical/canonical.hpp>
#include <symploke/syntax/syntax.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace linguistics::linked {

namespace sy = symploke::terms;
using sy::Quad;
using sy::Term;
using sy::Triple;
using corpus::Corpus;

namespace ns {
inline const std::string lg = "https://noetarium.org/ns/linguistics#";
inline const std::string oa = "http://www.w3.org/ns/oa#";
inline const std::string ontolex = "http://www.w3.org/ns/lemon/ontolex#";
inline const std::string lime = "http://www.w3.org/ns/lemon/lime#";
inline const std::string ligt = "http://purl.org/ligt/ligt-0.3#";
inline const std::string prov = "http://www.w3.org/ns/prov#";
inline const std::string geo = "http://www.opengis.net/ont/geosparql#";
inline const std::string owltime = "http://www.w3.org/2006/time#";
inline const std::string dct = "http://purl.org/dc/terms/";
inline const std::string skos = "http://www.w3.org/2004/02/skos/core#";
inline const std::string rdf = sy::vocabulary::rdf;
inline const std::string rdfs = sy::vocabulary::rdfs;
inline const std::string xsd = sy::vocabulary::xsd;
inline const std::string media_fragments = "http://www.w3.org/TR/media-frags/";
}  // namespace ns

struct Options {
  std::string base = "https://noetarium.org/corpus/";  // the corpus is base + its id
  std::vector<double> readings;                        // instants at which the relations holding are written as named graphs
  corpus::Layer layer;                                 // the layer those readings are taken under
};

namespace detail {

inline std::string enc(const std::string& s) {
  static const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : s) {
    if (std::isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~') out += static_cast<char>(c);
    else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
  }
  return out;
}
inline std::string dec(const std::string& s) {
  std::string out;
  for (std::size_t i = 0; i < s.size(); i++) {
    if (s[i] == '%' && i + 2 < s.size()) {
      out += static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16));
      i += 2;
    } else out += s[i];
  }
  return out;
}
inline std::string num(double v) {
  char b[40];
  std::snprintf(b, sizeof b, "%.17g", v);
  return b;
}

inline Term L(const std::string& s) { return sy::literal(s); }
inline Term D(double v) { return sy::literal(num(v), ns::xsd + "double"); }
inline Term I(long long v) { return sy::literal(std::to_string(v), ns::xsd + "integer"); }
inline Term U(std::uint64_t v) { return sy::literal(std::to_string(v), ns::xsd + "integer"); }
inline Term B(bool v) { return sy::literal(v ? "true" : "false", ns::xsd + "boolean"); }
inline Term P(const std::string& space, const std::string& local) { return sy::iri(space + local); }
inline Term lg(const std::string& local) { return sy::iri(ns::lg + local); }
inline const Term& type() { static const Term t = sy::iri(sy::vocabulary::rdf_type); return t; }

struct Writer {
  std::vector<Quad> quads;
  std::size_t blanks = 0;
  std::string root;  // base + the corpus's id

  void add(const Term& s, const Term& p, const Term& o, const Term& g = {}) { quads.push_back({s, p, o, g}); }
  Term blank() { return sy::blank("b" + std::to_string(blanks++)); }
  Term at(const std::string& section, const std::string& id) const { return sy::iri(root + "/" + section + "/" + enc(id)); }
  // An ordered list (rdf:first, rdf:rest); nothing is written for an empty one.
  void list(const Term& s, const Term& p, const std::vector<Term>& items) {
    if (items.empty()) return;
    Term head = blank();
    add(s, p, head);
    for (std::size_t i = 0; i < items.size(); i++) {
      add(head, sy::iri(sy::vocabulary::rdf_first), items[i]);
      const Term next = i + 1 < items.size() ? blank() : sy::iri(sy::vocabulary::rdf_nil);
      add(head, sy::iri(sy::vocabulary::rdf_rest), next);
      head = next;
    }
  }
  void text(const Term& s, const Term& p, const std::string& v) {
    if (!v.empty()) add(s, p, L(v));
  }
};

inline std::string date_time(double t) { return iso_utc(t); }

inline void when(Writer& w, const Term& s, const Term& p, const When& t) {
  if (!t.known) return;
  const Term b = w.blank();
  w.add(s, p, b);
  w.add(b, type(), P(ns::owltime, t.instant() ? "Instant" : "Interval"));
  w.add(b, lg("start"), D(t.start));
  w.add(b, lg("end"), D(t.end));
  w.add(b, lg("precision"), L(precision_name(t.precision)));
  w.text(b, lg("text"), t.text);
  w.add(b, lg("startTime"), sy::literal(date_time(t.start), ns::xsd + "dateTime"));
  if (!t.instant()) w.add(b, lg("endTime"), sy::literal(date_time(t.end), ns::xsd + "dateTime"));
}

inline void place(Writer& w, const Term& s, const Place& p) {
  if (!p.known) return;
  const Term b = w.blank();
  w.add(s, P(ns::geo, "hasGeometry"), b);
  w.add(b, type(), P(ns::geo, "Geometry"));
  w.add(b, P(ns::geo, "asWKT"), sy::literal("POINT(" + num(p.lon_deg) + " " + num(p.lat_deg) + ")", ns::geo + "wktLiteral"));
  w.add(b, lg("radius"), D(p.radius_m));
}

inline Term selector(Writer& w, const materials::Selector& s) {
  using materials::SelectorKind;
  const Term b = w.blank();
  switch (s.kind) {
    case SelectorKind::time:
    case SelectorKind::region:
    case SelectorKind::time_region:
      w.add(b, type(), P(ns::oa, "FragmentSelector"));
      w.add(b, P(ns::dct, "conformsTo"), sy::iri(ns::media_fragments));
      w.add(b, sy::iri(ns::rdf + "value"), L(materials::fragment(s)));
      break;
    case SelectorKind::text:
      w.add(b, type(), P(ns::oa, "TextPositionSelector"));
      w.add(b, P(ns::oa, "start"), U(s.begin));
      w.add(b, P(ns::oa, "end"), U(s.end));
      w.text(b, P(ns::oa, "exact"), s.exact);
      w.text(b, P(ns::oa, "prefix"), s.prefix);
      w.text(b, P(ns::oa, "suffix"), s.suffix);
      break;
    case SelectorKind::node:
      w.add(b, type(), lg("NodeSelector"));
      w.add(b, sy::iri(ns::rdf + "value"), sy::literal(s.node, ns::xsd + "anyURI"));
      break;
    case SelectorKind::whole: break;
  }
  return b;
}

// The BCP 47 tag a declared language's forms are written with: an ISO 639 code of two or three letters when it has one, else a
// private-use tag (qaa is reserved for local use, ISO 639-2; x- marks what follows as private, RFC 5646 §2.2.7).
inline std::string tag(const languages::Language& l) {
  for (const auto& c : l.codes)
    if ((c.size() == 2 || c.size() == 3) && std::all_of(c.begin(), c.end(), [](unsigned char x) { return std::islower(x); })) return c;
  std::string t;
  for (unsigned char x : l.id)
    if (std::isalnum(x) && t.size() < 8) t += static_cast<char>(std::tolower(x));
  return t.empty() ? "qaa" : "qaa-x-" + t;
}

}  // namespace detail

// ---- writing ---------------------------------------------------------------------------------------------------------------------

inline std::string root(const Corpus& c, const Options& o = {}) { return o.base + detail::enc(c.id); }
inline Term iri_of(const Corpus& c, const std::string& section, const std::string& id, const Options& o = {}) {
  return sy::iri(root(c, o) + "/" + section + "/" + detail::enc(id));
}

// The corpus as quads: its own vocabulary in the default graph, the standard vocabularies beside it, and a named graph for each
// reading asked.
inline std::vector<Quad> quads(const Corpus& c, const Options& o = {}) {
  using namespace detail;
  Writer w;
  w.root = root(c, o);
  const Term C = sy::iri(w.root);
  const Term RDFS_LABEL = P(ns::rdfs, "label"), COMMENT = P(ns::rdfs, "comment"), VALUE = sy::iri(ns::rdf + "value"), ID = P(ns::dct, "identifier");
  w.add(C, type(), lg("Corpus"));
  w.add(C, ID, L(c.id));
  w.text(C, P(ns::dct, "title"), c.name);
  w.add(C, lg("schema"), L(kategoria::ontologies::print(c.schema)));
  const auto record = [&](const Term& s, const char* klass, const std::string& id, std::size_t position) {
    w.add(s, type(), lg(klass));
    w.add(s, ID, L(id));
    w.add(s, lg("position"), I(static_cast<long long>(position)));
    w.add(s, lg("corpus"), C);
  };

  for (std::size_t k = 0; k < c.languages.size(); k++) {
    const auto& l = c.languages[k];
    const Term s = w.at("language", l.id);
    record(s, "Language", l.id, k);
    w.add(s, lg("declaration"), L(languages::canonical(l)));
    w.add(s, lg("digest"), L(languages::digest(l)));
    // for others: the lexicon in OntoLex-Lemon
    w.add(s, type(), P(ns::lime, "Lexicon"));
    w.text(s, RDFS_LABEL, l.name);
    const std::string t = tag(l);
    w.add(s, P(ns::lime, "language"), L(t));
    if (!l.parent.empty()) w.add(s, P(ns::prov, "wasDerivedFrom"), w.at("language", l.parent));
    for (const auto& e : l.lexicon) {
      const Term le = sy::iri(s.value + "/entry/" + enc(e.id)), form = sy::iri(le.value + "/form"), sense = sy::iri(le.value + "/sense");
      w.add(s, P(ns::lime, "entry"), le);
      w.add(le, type(), P(ns::ontolex, "Word"));
      w.add(le, P(ns::ontolex, "canonicalForm"), form);
      w.add(form, type(), P(ns::ontolex, "Form"));
      w.add(form, P(ns::ontolex, "writtenRep"), sy::lang(e.form, t));
      w.text(le, lg("category"), e.category);
      if (!e.gloss.empty() || !e.meaning.empty()) {
        w.add(le, P(ns::ontolex, "sense"), sense);
        w.add(sense, type(), P(ns::ontolex, "LexicalSense"));
        w.text(sense, P(ns::skos, "definition"), e.gloss);
        w.text(sense, lg("meaning"), e.meaning);
      }
      if (e.etymology.kind == languages::Etymology::Kind::inherited && !e.etymology.source_language.empty())
        w.add(le, P(ns::prov, "wasDerivedFrom"), sy::iri(w.at("language", e.etymology.source_language).value + "/entry/" + enc(e.etymology.source_entry)));
    }
    for (const auto& a : l.affixes) {
      const Term le = sy::iri(s.value + "/affix/" + enc(a.id)), form = sy::iri(le.value + "/form");
      w.add(s, P(ns::lime, "entry"), le);
      w.add(le, type(), P(ns::ontolex, "Affix"));
      w.add(le, P(ns::ontolex, "canonicalForm"), form);
      w.add(form, type(), P(ns::ontolex, "Form"));
      w.add(form, P(ns::ontolex, "writtenRep"), sy::lang(a.form, t));
      w.text(le, lg("gloss"), a.gloss);
    }
  }

  for (std::size_t k = 0; k < c.protocols.size(); k++) {
    const auto& p = c.protocols[k];
    const Term s = w.at("protocol", p.id);
    record(s, "Protocol", p.id, k);
    w.text(s, RDFS_LABEL, p.name);
    w.add(s, lg("audience"), L(p.audience));
    std::vector<Term> roles, months, notices;
    for (const auto& r : p.roles) roles.push_back(L(r));
    for (int m : p.months) months.push_back(I(m));
    for (const auto& n : p.notices) notices.push_back(L(n));
    w.list(s, lg("roles"), roles);
    w.list(s, lg("months"), months);
    w.list(s, lg("notices"), notices);
    when(w, s, lg("embargo"), p.embargo);
    w.add(s, lg("place"), L(p.place));
    w.add(s, lg("exportable"), B(p.exportable));
    w.text(s, lg("authority"), p.authority);
  }

  for (std::size_t k = 0; k < c.materials.size(); k++) {
    const auto& m = c.materials[k];
    const Term s = w.at("material", m.id);
    record(s, "Material", m.id, k);
    w.add(s, type(), P(ns::prov, "Entity"));
    w.text(s, lg("sha256"), m.sha256);
    w.text(s, P(ns::dct, "format"), m.media_type);
    w.text(s, P(ns::dct, "title"), m.title);
    w.text(s, P(ns::dct, "license"), m.licence);
    w.text(s, P(ns::dct, "rights"), m.rights);
    w.text(s, lg("madeHow"), m.made_how);
    w.text(s, lg("madeBy"), m.made_by);
    w.text(s, lg("madeWhen"), m.made_when);
    w.text(s, lg("derivedFrom"), m.derived_from);
    if (!m.derived_from.empty() && c.material(m.derived_from)) w.add(s, P(ns::prov, "wasDerivedFrom"), w.at("material", m.derived_from));
    if (!m.protocol.empty()) w.add(s, lg("protocol"), w.at("protocol", m.protocol));
    const auto& d = m.descriptor;
    w.add(s, lg("medium"), L(materials::medium_name(d.medium)));
    const auto n = [&](const char* name, double v) { if (v != 0) w.add(s, lg(name), D(v)); };
    const auto u = [&](const char* name, std::uint64_t v) { if (v != 0) w.add(s, lg(name), U(v)); };
    u("bytes", d.bytes); n("sampleRate", d.sample_rate); u("channels", static_cast<std::uint64_t>(d.channels)); u("bits", static_cast<std::uint64_t>(d.bits));
    u("frames", d.frames); u("width", static_cast<std::uint64_t>(d.width)); u("height", static_cast<std::uint64_t>(d.height)); n("duration", d.duration_s);
    n("frameRate", d.frame_rate); u("characters", d.characters); u("triples", d.triples);
    w.text(s, lg("format"), d.format);
  }

  for (std::size_t k = 0; k < c.entities.size(); k++) {
    const auto& e = c.entities[k];
    const Term s = w.at("entity", e.id);
    record(s, "Entity", e.id, k);
    w.add(s, lg("kind"), L(e.kind));
    if (c.schema.beneath(e.kind, "agent")) w.add(s, type(), P(ns::prov, "Agent"));
    w.text(s, RDFS_LABEL, e.name);
    for (const auto& [axis, v] : e.axes) {
      const Term b = w.blank();
      w.add(s, lg("axis"), b);
      w.add(b, lg("name"), L(axis));
      w.add(b, VALUE, L(v));
    }
    place(w, s, e.place);
    when(w, s, lg("when"), e.when);
    if (!e.language.empty()) w.add(s, lg("models"), w.at("language", e.language));
    std::vector<Term> ids;
    for (const auto& i : e.identifiers) ids.push_back(L(i));
    w.list(s, lg("identifiers"), ids);
    if (!e.protocol.empty()) w.add(s, lg("protocol"), w.at("protocol", e.protocol));
    w.text(s, COMMENT, e.note);
  }

  for (std::size_t k = 0; k < c.items.size(); k++) {
    const auto& i = c.items[k];
    const Term s = w.at("item", i.id);
    record(s, "Item", i.id, k);
    w.add(s, lg("kind"), L(i.kind));
    std::vector<Term> langs;
    for (const auto& l : i.languages) langs.push_back(w.at("entity", l));
    w.list(s, lg("languages"), langs);
    for (const auto& l : i.languages) w.add(s, P(ns::dct, "language"), w.at("entity", l));
    w.text(s, VALUE, i.text);
    for (const auto& [l, t] : i.translations) {
      const Term b = w.blank();
      w.add(s, lg("translation"), b);
      w.add(b, lg("language"), w.at("entity", l));
      w.add(b, VALUE, L(t));
    }
    std::vector<Term> glosses;
    for (std::size_t g = 0; g < i.glosses.size(); g++) {
      const auto& x = i.glosses[g];
      const Term u = sy::iri(s.value + "/gloss/" + std::to_string(g));
      glosses.push_back(u);
      w.add(u, type(), lg("Gloss"));
      w.text(u, lg("language"), x.language);
      w.text(u, VALUE, x.text);
      std::vector<Term> words, seg, gl;
      for (const auto& v : x.words) words.push_back(L(v));
      for (const auto& v : x.segmented) seg.push_back(L(v));
      for (const auto& v : x.glosses) gl.push_back(L(v));
      w.list(u, lg("words"), words);
      w.list(u, lg("segmented"), seg);
      w.list(u, lg("glosses"), gl);
      w.text(u, lg("translation"), x.translation);
      w.add(u, lg("literal"), B(x.literal));
      // for others: Ligt's tiers
      w.add(u, type(), P(ns::ligt, "Utterance"));
      const Term wt = sy::iri(u.value + "/words"), mt = sy::iri(u.value + "/morphs");
      w.add(u, P(ns::ligt, "hasTier"), wt);
      w.add(wt, type(), P(ns::ligt, "WordTier"));
      w.add(u, P(ns::ligt, "hasTier"), mt);
      w.add(mt, type(), P(ns::ligt, "MorphTier"));
      std::size_t morph = 0;
      Term last_word, last_morph;
      for (std::size_t j = 0; j < x.words.size(); j++) {
        const Term wd = sy::iri(wt.value + "/" + std::to_string(j));
        w.add(wt, P(ns::ligt, "item"), wd);
        w.add(wd, type(), P(ns::ligt, "Word"));
        w.add(wd, RDFS_LABEL, L(x.words[j]));
        if (j < x.glosses.size()) w.add(wd, lg("gloss"), L(x.glosses[j]));
        if (!last_word.empty()) w.add(last_word, P(ns::ligt, "nextWord"), wd);
        last_word = wd;
        if (j < x.segmented.size() && j < x.glosses.size()) {
          const auto split = [](const std::string& t) {  // morphs parted by '-' and '=' (Leipzig rules 2 and 4)
            std::vector<std::string> out(1);
            for (char ch : t) {
              if (ch == '-' || ch == '=') out.emplace_back();
              else out.back() += ch;
            }
            return out;
          };
          const auto pieces = split(x.segmented[j]), labels = split(x.glosses[j]);
          for (std::size_t q = 0; q < pieces.size(); q++) {
            const Term md = sy::iri(mt.value + "/" + std::to_string(morph++));
            w.add(mt, P(ns::ligt, "item"), md);
            w.add(md, type(), P(ns::ligt, "Morph"));
            w.add(md, RDFS_LABEL, L(pieces[q]));
            if (q < labels.size()) w.add(md, lg("gloss"), L(labels[q]));
            if (!last_morph.empty()) w.add(last_morph, P(ns::ligt, "nextMorph"), md);
            last_morph = md;
          }
        }
      }
    }
    w.list(s, lg("glosses"), glosses);
    std::vector<Term> producers;
    for (const auto& p : i.producers) {
      const Term b = w.blank();
      producers.push_back(b);
      w.add(b, lg("entity"), w.at("entity", p.entity));
      w.add(b, lg("role"), L(p.role));
      w.add(s, P(ns::prov, "wasAttributedTo"), w.at("entity", p.entity));
    }
    w.list(s, lg("producers"), producers);
    when(w, s, lg("when"), i.when);
    place(w, s, i.place);
    std::vector<Term> anchors;
    for (const auto& a : i.anchors) {
      const Term b = w.blank();
      anchors.push_back(b);
      w.add(b, type(), P(ns::oa, "SpecificResource"));
      w.add(b, P(ns::oa, "hasSource"), w.at("material", a.material));
      if (a.selector.kind != materials::SelectorKind::whole) w.add(b, P(ns::oa, "hasSelector"), selector(w, a.selector));
      w.add(s, P(ns::prov, "wasDerivedFrom"), w.at("material", a.material));
    }
    w.list(s, lg("anchors"), anchors);
    w.add(s, lg("origin"), L(corpus::name(i.origin)));
    if (!i.generator.empty()) w.add(s, lg("generator"), w.at("language", i.generator));
    w.text(s, lg("generatorDigest"), i.generator_digest);
    if (i.origin == corpus::Origin::generated || i.seed != 0) w.add(s, lg("seed"), U(i.seed));
    if (!i.protocol.empty()) w.add(s, lg("protocol"), w.at("protocol", i.protocol));
    std::vector<Term> mentions;
    for (const auto& m : i.mentions) {
      const Term a = sy::iri(s.value + "/mention/" + enc(m.id));
      mentions.push_back(a);
      w.add(a, type(), P(ns::oa, "Annotation"));
      w.add(a, ID, L(m.id));
      w.add(a, P(ns::oa, "motivatedBy"), P(ns::oa, "identifying"));
      if (!m.entity.empty()) w.add(a, P(ns::oa, "hasBody"), w.at("entity", m.entity));
      const Term target = w.blank(), pos = w.blank();
      w.add(a, P(ns::oa, "hasTarget"), target);
      w.add(target, type(), P(ns::oa, "SpecificResource"));
      w.add(target, P(ns::oa, "hasSource"), s);
      w.add(target, P(ns::oa, "hasSelector"), pos);
      w.add(pos, type(), P(ns::oa, "TextPositionSelector"));
      w.add(pos, P(ns::oa, "start"), U(m.begin));
      w.add(pos, P(ns::oa, "end"), U(m.end));
      w.text(pos, P(ns::oa, "exact"), m.quote);
      w.text(a, lg("basis"), m.basis);
      w.text(a, lg("by"), m.by);
      w.add(a, lg("grade"), L(corpus::name(m.grade)));
    }
    w.list(s, lg("mentions"), mentions);
    w.text(s, COMMENT, i.note);
  }

  for (std::size_t k = 0; k < c.attestations.size(); k++) {
    const auto& a = c.attestations[k];
    const Term s = w.at("attestation", a.id);
    record(s, "Attestation", a.id, k);
    const Term rel = w.at("relation", a.relation), subj = w.at("entity", a.subject), obj = w.at("entity", a.object);
    w.add(s, lg("relation"), rel);
    w.add(s, lg("subject"), subj);
    w.add(s, lg("object"), obj);
    w.add(s, lg("change"), L(corpus::name(a.change)));
    if (!a.holder.empty()) w.add(s, lg("holder"), w.at("entity", a.holder));
    w.add(s, lg("basis"), L(corpus::name(a.basis)));
    if (!a.item.empty()) {
      w.add(s, lg("item"), w.at("item", a.item));
      w.add(s, P(ns::prov, "wasDerivedFrom"), w.at("item", a.item));
    }
    std::vector<Term> ms;
    for (const auto& m : a.mentions) ms.push_back(L(m));
    w.list(s, lg("mentions"), ms);
    when(w, s, lg("valid"), a.valid);
    w.add(s, lg("grade"), L(corpus::name(a.grade)));
    if (std::isfinite(a.intensity)) w.add(s, lg("intensity"), D(a.intensity));
    w.text(s, lg("recordedBy"), a.recorded_by);
    w.text(s, COMMENT, a.note);
    // for others: the statement it describes, which reification does not assert
    w.add(s, type(), sy::iri(ns::rdf + "Statement"));
    w.add(s, sy::iri(ns::rdf + "subject"), subj);
    w.add(s, sy::iri(ns::rdf + "predicate"), rel);
    w.add(s, sy::iri(ns::rdf + "object"), obj);
  }
  {
    std::set<std::string> relations;
    for (const auto& a : c.attestations) relations.insert(a.relation);
    for (const auto& r : relations) {
      const Term s = w.at("relation", r);
      w.add(s, type(), lg("Relation"));
      w.add(s, type(), sy::iri(ns::rdf + "Property"));
      w.add(s, RDFS_LABEL, L(r));
    }
  }

  for (std::size_t k = 0; k < c.consents.size(); k++) {
    const auto& x = c.consents[k];
    const Term s = w.at("consent", x.id);
    record(s, "Consent", x.id, k);
    w.add(s, lg("person"), w.at("entity", x.person));
    for (const auto& sc : x.scopes) w.add(s, lg("scope"), L(sc));
    when(w, s, lg("given"), x.given);
    when(w, s, lg("withdrawn"), x.withdrawn);
    std::vector<Term> items;
    for (const auto& i : x.items) items.push_back(w.at("item", i));
    w.list(s, lg("items"), items);
    w.text(s, COMMENT, x.note);
  }

  for (double t : o.readings) {
    const Term g = sy::iri(w.root + "/reading/" + enc(iso_utc(t)));
    w.add(g, type(), lg("Reading"));
    w.add(g, lg("corpus"), C);
    w.add(g, lg("at"), D(t));
    w.add(g, lg("atTime"), sy::literal(iso_utc(t), ns::xsd + "dateTime"));
    w.add(g, lg("lowest"), L(corpus::name(o.layer.lowest)));
    w.add(g, lg("generated"), B(o.layer.generated));
    w.add(g, lg("invented"), B(o.layer.invented));
    for (const auto& e : corpus::graph_at(c, t, o.layer)) {
      w.add(w.at("entity", e.key.subject), w.at("relation", e.key.relation), w.at("entity", e.key.object), g);
      for (const auto& id : e.reading.for_) w.add(g, P(ns::prov, "wasDerivedFrom"), w.at("attestation", id));
    }
  }
  return w.quads;
}

inline sy::Prefixes prefixes(const Corpus& c, const Options& o = {}) {
  sy::Prefixes p;
  p.map = {{"lg", ns::lg}, {"oa", ns::oa}, {"ontolex", ns::ontolex}, {"lime", ns::lime}, {"ligt", ns::ligt}, {"prov", ns::prov}, {"geo", ns::geo},
           {"time", ns::owltime}, {"dcterms", ns::dct}, {"skos", ns::skos}, {"rdf", ns::rdf}, {"rdfs", ns::rdfs}, {"xsd", ns::xsd}};
  const std::string r = root(c, o) + "/";
  for (const char* s : {"entity", "item", "attestation", "material", "protocol", "consent", "language", "relation"}) p.map[s] = r + s + "/";
  return p;
}

inline std::string trig(const Corpus& c, const Options& o = {}) { return symploke::syntax::write_trig(quads(c, o), prefixes(c, o)); }

// ---- reading ---------------------------------------------------------------------------------------------------------------------

struct Read {
  Corpus corpus;
  std::vector<Fault> faults;
};

namespace detail {

struct Graph {
  std::map<Term, std::vector<std::pair<Term, Term>>> by;
  explicit Graph(const std::vector<Quad>& q) {
    for (const auto& x : q)
      if (x.g.empty()) by[x.s].push_back({x.p, x.o});
  }
  std::vector<Term> all(const Term& s, const Term& p) const {
    std::vector<Term> out;
    const auto it = by.find(s);
    if (it == by.end()) return out;
    for (const auto& [pp, o] : it->second)
      if (pp == p) out.push_back(o);
    std::sort(out.begin(), out.end());
    return out;
  }
  std::optional<Term> one(const Term& s, const Term& p) const {
    const auto v = all(s, p);
    if (v.empty()) return std::nullopt;
    return v.front();
  }
  std::string str(const Term& s, const Term& p) const {
    const auto t = one(s, p);
    return t ? t->value : "";
  }
  double dbl(const Term& s, const Term& p, double otherwise = 0) const {
    const auto t = one(s, p);
    return t ? std::strtod(t->value.c_str(), nullptr) : otherwise;
  }
  std::uint64_t uint(const Term& s, const Term& p) const {
    const auto t = one(s, p);
    return t ? std::strtoull(t->value.c_str(), nullptr, 10) : 0;
  }
  bool boolean(const Term& s, const Term& p, bool otherwise = false) const {
    const auto t = one(s, p);
    return t ? (t->value == "true" || t->value == "1") : otherwise;
  }
  std::vector<Term> list(const Term& s, const Term& p, std::vector<Fault>& faults) const {
    std::vector<Term> out;
    auto head = one(s, p);
    std::set<Term> seen;
    while (head && head->value != sy::vocabulary::rdf_nil) {
      if (!seen.insert(*head).second) { faults.push_back({s.value, "a list that runs in a circle"}); break; }
      const auto f = one(*head, sy::iri(sy::vocabulary::rdf_first));
      if (!f) { faults.push_back({s.value, "a list cell without rdf:first"}); break; }
      out.push_back(*f);
      head = one(*head, sy::iri(sy::vocabulary::rdf_rest));
    }
    return out;
  }
  std::vector<Term> of_type(const Term& klass) const {
    std::vector<Term> out;
    for (const auto& [s, po] : by)
      for (const auto& [p, o] : po)
        if (p == type() && o == klass) { out.push_back(s); break; }
    return out;
  }
};

inline std::string last(const Term& t) {
  const auto k = t.value.rfind('/');
  return dec(k == std::string::npos ? t.value : t.value.substr(k + 1));
}

inline Precision precision_of(const std::string& n) {
  for (Precision p : {Precision::none, Precision::year, Precision::month, Precision::day, Precision::minute, Precision::second})
    if (n == precision_name(p)) return p;
  return Precision::none;
}

inline When read_when(const Graph& g, const Term& s, const Term& p) {
  When w;
  const auto b = g.one(s, p);
  if (!b) return w;
  w.known = true;
  w.start = g.dbl(*b, lg("start"));
  w.end = g.dbl(*b, lg("end"));
  w.precision = precision_of(g.str(*b, lg("precision")));
  w.text = g.str(*b, lg("text"));
  return w;
}

inline Place read_place(const Graph& g, const Term& s, std::vector<Fault>& faults) {
  Place p;
  const auto b = g.one(s, P(ns::geo, "hasGeometry"));
  if (!b) return p;
  const std::string wkt = g.str(*b, P(ns::geo, "asWKT"));
  double lon = 0, lat = 0;
  if (std::sscanf(wkt.c_str(), "POINT(%lf %lf)", &lon, &lat) != 2) {
    faults.push_back({s.value, "a geometry that is not a WKT point: " + wkt});
    return p;
  }
  p = at(lat, lon, g.dbl(*b, lg("radius")));
  return p;
}

inline materials::Selector read_selector(const Graph& g, const Term& b, std::vector<Fault>& faults) {
  materials::Selector s;
  const auto t = g.one(b, type());
  if (!t) return s;
  if (t->value == ns::oa + "FragmentSelector") {
    const std::string v = g.str(b, sy::iri(ns::rdf + "value"));
    if (const auto r = materials::parse_fragment(v)) s = *r;
    else faults.push_back({b.value, "a fragment that does not read: " + v});
  } else if (t->value == ns::oa + "TextPositionSelector") {
    s.kind = materials::SelectorKind::text;
    s.begin = g.uint(b, P(ns::oa, "start"));
    s.end = g.uint(b, P(ns::oa, "end"));
    s.exact = g.str(b, P(ns::oa, "exact"));
    s.prefix = g.str(b, P(ns::oa, "prefix"));
    s.suffix = g.str(b, P(ns::oa, "suffix"));
  } else if (t->value == ns::lg + "NodeSelector") {
    s.kind = materials::SelectorKind::node;
    s.node = g.str(b, sy::iri(ns::rdf + "value"));
  } else faults.push_back({b.value, "a selector of a kind not read: " + t->value});
  return s;
}

}  // namespace detail

// A corpus read from quads written by quads() (or by anyone using the corpus's vocabulary the same way). The standard
// vocabularies' triples are not read: they are what the writer adds for others.
inline Read read(const std::vector<Quad>& q) {
  using namespace detail;
  Read r;
  Corpus& c = r.corpus;
  auto& faults = r.faults;
  const Graph g(q);
  const Term RDFS_LABEL = P(ns::rdfs, "label"), COMMENT = P(ns::rdfs, "comment"), VALUE = sy::iri(ns::rdf + "value"), ID = P(ns::dct, "identifier");
  const auto corpora = g.of_type(lg("Corpus"));
  if (corpora.size() != 1) {
    faults.push_back({"corpus", "a document holds one corpus; this holds " + std::to_string(corpora.size())});
    return r;
  }
  const Term C = corpora.front();
  c.id = g.str(C, ID);
  c.name = g.str(C, P(ns::dct, "title"));
  {
    const auto s = kategoria::ontologies::read(g.str(C, lg("schema")));
    c.schema = s.ontology;
    for (const auto& f : s.faults) faults.push_back({"schema, line " + std::to_string(f.line), f.message});
  }
  const auto records = [&](const char* klass) {
    auto v = g.of_type(lg(klass));
    std::vector<Term> mine;
    for (const auto& s : v)
      if (g.one(s, lg("corpus")) == C) mine.push_back(s);
    std::stable_sort(mine.begin(), mine.end(), [&](const Term& a, const Term& b) { return g.dbl(a, lg("position")) < g.dbl(b, lg("position")); });
    return mine;
  };
  const auto ref = [&](const Term& s, const char* p) {
    const auto t = g.one(s, lg(p));
    return t ? last(*t) : std::string();
  };

  for (const auto& s : records("Language")) {
    std::vector<Fault> f;
    auto l = languages::read_declaration(g.str(s, lg("declaration")), &f);
    for (const auto& x : f) faults.push_back({"language " + l.id + " " + x.where, x.what});
    const std::string recorded = g.str(s, lg("digest"));
    if (!recorded.empty() && recorded != languages::digest(l)) faults.push_back({"language " + l.id, "its declaration does not give the digest written beside it"});
    c.languages.push_back(std::move(l));
  }
  for (const auto& s : records("Protocol")) {
    corpus::Protocol p;
    p.id = g.str(s, ID);
    p.name = g.str(s, RDFS_LABEL);
    p.audience = g.str(s, lg("audience"));
    for (const auto& t : g.list(s, lg("roles"), faults)) p.roles.push_back(t.value);
    for (const auto& t : g.list(s, lg("months"), faults)) p.months.push_back(std::atoi(t.value.c_str()));
    for (const auto& t : g.list(s, lg("notices"), faults)) p.notices.push_back(t.value);
    p.embargo = read_when(g, s, lg("embargo"));
    p.place = g.str(s, lg("place"));
    p.exportable = g.boolean(s, lg("exportable"), true);
    p.authority = g.str(s, lg("authority"));
    c.protocols.push_back(p);
  }
  for (const auto& s : records("Material")) {
    materials::Material m;
    m.id = g.str(s, ID);
    m.sha256 = g.str(s, lg("sha256"));
    m.media_type = g.str(s, P(ns::dct, "format"));
    m.title = g.str(s, P(ns::dct, "title"));
    m.licence = g.str(s, P(ns::dct, "license"));
    m.rights = g.str(s, P(ns::dct, "rights"));
    m.made_how = g.str(s, lg("madeHow"));
    m.made_by = g.str(s, lg("madeBy"));
    m.made_when = g.str(s, lg("madeWhen"));
    m.derived_from = g.str(s, lg("derivedFrom"));
    m.protocol = ref(s, "protocol");
    auto& d = m.descriptor;
    d.medium = materials::medium_of(g.str(s, lg("medium")));
    d.bytes = g.uint(s, lg("bytes"));
    d.sample_rate = g.dbl(s, lg("sampleRate"));
    d.channels = static_cast<int>(g.uint(s, lg("channels")));
    d.bits = static_cast<int>(g.uint(s, lg("bits")));
    d.frames = g.uint(s, lg("frames"));
    d.width = static_cast<int>(g.uint(s, lg("width")));
    d.height = static_cast<int>(g.uint(s, lg("height")));
    d.duration_s = g.dbl(s, lg("duration"));
    d.frame_rate = g.dbl(s, lg("frameRate"));
    d.characters = g.uint(s, lg("characters"));
    d.triples = g.uint(s, lg("triples"));
    d.format = g.str(s, lg("format"));
    c.materials.push_back(m);
  }
  for (const auto& s : records("Entity")) {
    corpus::Entity e;
    e.id = g.str(s, ID);
    e.kind = g.str(s, lg("kind"));
    e.name = g.str(s, RDFS_LABEL);
    for (const auto& b : g.all(s, lg("axis"))) e.axes[g.str(b, lg("name"))] = g.str(b, VALUE);
    e.place = read_place(g, s, faults);
    e.when = read_when(g, s, lg("when"));
    e.language = ref(s, "models");
    for (const auto& t : g.list(s, lg("identifiers"), faults)) e.identifiers.push_back(t.value);
    e.protocol = ref(s, "protocol");
    e.note = g.str(s, COMMENT);
    c.entities.push_back(e);
  }
  for (const auto& s : records("Item")) {
    corpus::Item i;
    i.id = g.str(s, ID);
    i.kind = g.str(s, lg("kind"));
    for (const auto& t : g.list(s, lg("languages"), faults)) i.languages.push_back(last(t));
    i.text = g.str(s, VALUE);
    for (const auto& b : g.all(s, lg("translation"))) {
      const auto l = g.one(b, lg("language"));
      if (l) i.translations[last(*l)] = g.str(b, VALUE);
    }
    for (const auto& u : g.list(s, lg("glosses"), faults)) {
      glossing::Interlinear x;
      x.language = g.str(u, lg("language"));
      x.text = g.str(u, VALUE);
      for (const auto& t : g.list(u, lg("words"), faults)) x.words.push_back(t.value);
      for (const auto& t : g.list(u, lg("segmented"), faults)) x.segmented.push_back(t.value);
      for (const auto& t : g.list(u, lg("glosses"), faults)) x.glosses.push_back(t.value);
      x.translation = g.str(u, lg("translation"));
      x.literal = g.boolean(u, lg("literal"));
      i.glosses.push_back(x);
    }
    for (const auto& b : g.list(s, lg("producers"), faults)) {
      const auto e = g.one(b, lg("entity"));
      i.producers.push_back({e ? last(*e) : std::string(), g.str(b, lg("role"))});
    }
    i.when = read_when(g, s, lg("when"));
    i.place = read_place(g, s, faults);
    for (const auto& b : g.list(s, lg("anchors"), faults)) {
      materials::Anchor a;
      const auto src = g.one(b, P(ns::oa, "hasSource"));
      a.material = src ? last(*src) : "";
      if (const auto sel = g.one(b, P(ns::oa, "hasSelector"))) a.selector = read_selector(g, *sel, faults);
      i.anchors.push_back(a);
    }
    const std::string origin = g.str(s, lg("origin"));
    using corpus::Origin;
    if (const auto o = corpus::parse_enum<Origin>(origin, {Origin::attested, Origin::elicited, Origin::transcribed, Origin::translated, Origin::generated, Origin::invented}))
      i.origin = *o;
    else faults.push_back({"item " + i.id, "an origin not known: " + origin});
    i.generator = ref(s, "generator");
    i.generator_digest = g.str(s, lg("generatorDigest"));
    i.seed = g.uint(s, lg("seed"));
    i.protocol = ref(s, "protocol");
    for (const auto& a : g.list(s, lg("mentions"), faults)) {
      corpus::Mention m;
      m.id = g.str(a, ID);
      if (const auto body = g.one(a, P(ns::oa, "hasBody"))) m.entity = last(*body);
      if (const auto t = g.one(a, P(ns::oa, "hasTarget")))
        if (const auto pos = g.one(*t, P(ns::oa, "hasSelector"))) {
          m.begin = g.uint(*pos, P(ns::oa, "start"));
          m.end = g.uint(*pos, P(ns::oa, "end"));
          m.quote = g.str(*pos, P(ns::oa, "exact"));
        }
      m.basis = g.str(a, lg("basis"));
      m.by = g.str(a, lg("by"));
      using corpus::Grade;
      m.grade = corpus::parse_enum<Grade>(g.str(a, lg("grade")), {Grade::A, Grade::B, Grade::C}).value_or(Grade::B);
      i.mentions.push_back(m);
    }
    i.note = g.str(s, COMMENT);
    c.items.push_back(i);
  }
  for (const auto& s : records("Attestation")) {
    corpus::Attestation a;
    a.id = g.str(s, ID);
    a.relation = ref(s, "relation");
    a.subject = ref(s, "subject");
    a.object = ref(s, "object");
    using corpus::Change;
    using corpus::Basis;
    using corpus::Grade;
    const std::string ch = g.str(s, lg("change")), ba = g.str(s, lg("basis")), gr = g.str(s, lg("grade"));
    if (const auto x = corpus::parse_enum<Change>(ch, {Change::holds, Change::begins, Change::ends, Change::denies})) a.change = *x;
    else faults.push_back({"attestation " + a.id, "a change not known: " + ch});
    if (const auto x = corpus::parse_enum<Basis>(ba, {Basis::self_report, Basis::report, Basis::observation, Basis::inference, Basis::generated})) a.basis = *x;
    else faults.push_back({"attestation " + a.id, "a basis not known: " + ba});
    if (const auto x = corpus::parse_enum<Grade>(gr, {Grade::A, Grade::B, Grade::C})) a.grade = *x;
    else faults.push_back({"attestation " + a.id, "a grade not known: " + gr});
    a.holder = ref(s, "holder");
    a.item = ref(s, "item");
    for (const auto& t : g.list(s, lg("mentions"), faults)) a.mentions.push_back(t.value);
    a.valid = read_when(g, s, lg("valid"));
    if (g.one(s, lg("intensity"))) a.intensity = g.dbl(s, lg("intensity"));
    a.recorded_by = g.str(s, lg("recordedBy"));
    a.note = g.str(s, COMMENT);
    c.attestations.push_back(a);
  }
  for (const auto& s : records("Consent")) {
    corpus::Consent x;
    x.id = g.str(s, ID);
    x.person = ref(s, "person");
    for (const auto& t : g.all(s, lg("scope"))) x.scopes.insert(t.value);
    x.given = read_when(g, s, lg("given"));
    x.withdrawn = read_when(g, s, lg("withdrawn"));
    for (const auto& t : g.list(s, lg("items"), faults)) x.items.push_back(last(t));
    x.note = g.str(s, COMMENT);
    c.consents.push_back(x);
  }
  return r;
}

inline Read read_trig(const std::string& text) {
  try {
    return read(symploke::syntax::read_trig(text).quads);
  } catch (const symploke::syntax::Error& e) {
    Read r;
    r.faults.push_back({"document", e.what()});
    return r;
  }
}

// ---- comparison and export ------------------------------------------------------------------------------------------------------

// The triples of one graph of the quads (the default graph when g is empty).
inline std::vector<Triple> graph(const std::vector<Quad>& q, const Term& g = {}) {
  std::vector<Triple> out;
  for (const auto& x : q)
    if (x.g == g) out.push_back(x.triple());
  return out;
}

// Whether two corpora write the same default graph up to the names of blank nodes.
inline apodeixis::kernel::Verdict same(const Corpus& a, const Corpus& b, const Options& o = {}) {
  Options plain = o;
  plain.readings.clear();
  return symploke::canonical::isomorphic(graph(quads(a, plain)), graph(quads(b, plain)));
}

struct Export {
  bool refused = false;
  std::string reason;
  std::string text;                    // TriG
  std::vector<std::string> notices;    // carried in the text too, on the corpus
  std::size_t withheld = 0;            // parts of the corpus the reader may not see
};

// What a reader may see, written as TriG, with the view's notices; refused whole when a protocol forbids export.
inline Export publish(const protocols::View& v, const Options& o = {}) {
  Export e;
  e.notices = v.notices;
  e.withheld = v.withheld.size();
  if (!v.exportable) {
    e.refused = true;
    e.reason = "a protocol of what this reader may see forbids export";
    return e;
  }
  auto q = quads(v.corpus, o);
  const Term C = sy::iri(root(v.corpus, o));
  for (const auto& n : v.notices) q.push_back({C, detail::lg("notice"), detail::L(n), {}});
  e.text = symploke::syntax::write_trig(q, prefixes(v.corpus, o));
  return e;
}

}  // namespace linguistics::linked
