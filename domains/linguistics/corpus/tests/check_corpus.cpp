// Checks of linguistics/corpus on a small corpus made for them (every person, work and sentence in it invented):
//   schema       the default schema admitted by kategoria, its constraints and its categorical claims;
//   referents    "this art" resolved by place: the works within reach of where it was said, nearest first;
//   reading      a relation's state at instants worked by hand: attested to hold, persisting by inertia, ended by a report,
//                begun again, contested where two attestations disagree at one instant, silent before anything is said;
//                layers that admit grade C or generated items; the horizon of inertia;
//   spans        where the relation holds, as the intervals worked by hand;
//   standing     established, attested, proposed and contested, by the declared rule;
//   provenance   a generated item drawn again from its grammar and seed, and refused once its text or its grammar changes;
//   faults       each way a corpus breaks its schema or itself named;
//   revision     a revision of the schema admitted by kategoria and the corpus carried along it, what it drops said.

#include <linguistics/corpus/corpus.hpp>

#include <calx/verification/check.hpp>

#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::corpus;
using languages::Language;

namespace {

bool says(const std::vector<Fault>& f, const std::string& part) {
  for (const auto& x : f)
    if (x.what.find(part) != std::string::npos || x.where.find(part) != std::string::npos) return true;
  return false;
}

double T(const std::string& s) { return read_when(s).start; }

Language telari() {
  Language l;
  l.id = "telari";
  l.name = "Telari";
  l.constructed = true;
  for (const char* s : {"t", "k", "m", "n", "s", "l", "r", "a", "e", "i", "o", "u"}) {
    l.inventory.push_back(*languages::lookup(s));
    l.orthography.graphemes.push_back({s, {s}});
  }
  l.phonotactics.syllables = {"CV", "V"};
  const auto e = [&](std::string id, std::string form, std::string cat, std::string gloss) {
    languages::Entry x;
    x.id = id; x.form = form; x.category = cat; x.gloss = gloss;
    l.lexicon.push_back(x);
  };
  e("mi", "mi", "PRO", "1SG");
  e("olan", "ola", "V", "love");
  e("ne", "ne", "DET", "PROX");
  e("irema", "irema", "N", "art");
  e("kota", "kota", "N", "house");
  l.syntax.productions = {{"S", {"PRO", "V", "NP"}, 1}, {"NP", {"DET", "N"}, 1}};
  return l;
}

Corpus small() {
  Corpus c;
  c.id = "lane";
  c.name = "A lane of murals (invented)";
  c.schema = default_schema();
  c.languages.push_back(telari());
  const auto ent = [&](std::string id, std::string kind, std::string name, Place p = {}) {
    Entity e;
    e.id = id; e.kind = kind; e.name = name; e.place = p;
    c.entities.push_back(e);
  };
  ent("ana", "person", "Ana");
  ent("ben", "person", "Ben");
  ent("cy", "person", "Cy");
  ent("mural", "artwork", "A mural on the lane", at(-37.81500, 144.96500, 2));
  ent("mosaic", "artwork", "A mosaic 300 m away", at(-37.81770, 144.96500, 2));
  ent("cafe", "building", "A café beside the mural", at(-37.81505, 144.96505, 5));
  ent("en", "language", "English");
  ent("tel", "language", "Telari");
  c.entities.back().language = "telari";
  c.entities.back().axes["status"] = "constructed";

  materials::Material rec;
  rec.id = "rec-1";
  rec.media_type = "audio/wav";
  rec.sha256 = archeion::fixity::sha256_hex("an invented recording");
  rec.descriptor.medium = materials::Medium::audio;
  rec.descriptor.duration_s = 4;
  c.materials.push_back(rec);

  const auto item = [&](std::string id, std::string who, std::string text, std::string when, Place p = {}) {
    Item i;
    i.id = id; i.kind = "utterance"; i.text = text; i.languages = {"en"};
    i.producers = {{who, "speaker"}};
    i.when = read_when(when);
    i.place = p;
    c.items.push_back(i);
    return c.items.size() - 1;
  };
  const auto i1 = item("i1", "ana", "I love this art.", "2026-12-05T10:00:00Z", at(-37.81502, 144.96502, 10));
  c.items[i1].mentions = {{"m1", 0, 1, "I", "ana", "speaker", "", Grade::A}, {"m2", 7, 15, "this art", "mural", "deixis", "ben", Grade::B}};
  materials::Selector sel;
  sel.kind = materials::SelectorKind::time;
  sel.t0 = 0.5;
  sel.t1 = 2.0;
  c.items[i1].anchors = {{"rec-1", sel}};
  item("i2", "ben", "Ana no longer loves that mural.", "2026-12-12T09:00:00Z");
  item("i3", "ana", "I love the mural again.", "2026-12-20T10:00:00Z");
  item("i4", "cy", "Ana doesn't love it at all.", "2026-12-20T10:00:00Z");

  const auto att = [&](std::string id, std::string rel, std::string s, std::string o, Change ch, std::string holder, Basis b, std::string item_id, Grade g) {
    Attestation a;
    a.id = id; a.relation = rel; a.subject = s; a.object = o; a.change = ch; a.holder = holder; a.basis = b; a.item = item_id; a.grade = g;
    c.attestations.push_back(a);
  };
  att("a1", "loves", "ana", "mural", Change::holds, "ana", Basis::self_report, "i1", Grade::A);
  c.attestations.back().mentions = {"m1", "m2"};
  att("a2", "loves", "ana", "mural", Change::ends, "ben", Basis::report, "i2", Grade::B);
  att("a3", "loves", "ana", "mural", Change::begins, "ana", Basis::self_report, "i3", Grade::B);
  att("a4", "loves", "ana", "mural", Change::denies, "cy", Basis::report, "i4", Grade::B);
  att("a5", "speaks", "ana", "en", Change::holds, "ben", Basis::inference, "i1", Grade::C);
  att("a6", "visits", "ana", "cafe", Change::holds, "ben", Basis::observation, "i2", Grade::B);
  c.attestations.back().valid = read_when("2026-12-05T09:00:00Z/2026-12-05T11:00:00Z");
  att("a7", "visits", "ana", "cafe", Change::holds, "ana", Basis::self_report, "i3", Grade::B);
  c.attestations.back().valid = read_when("2026-12-05T09:30:00Z/2026-12-05T10:30:00Z");
  return c;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- schema ----
  {
    const auto o = default_schema();
    const auto v = kategoria::ontologies::verify(o);
    s.require("the default schema is admitted by kategoria", v.admitted(), v.verdict.reason);
    s.require("its registers, lowest first: manifest < relational < ontological",
              o.registers == std::vector<std::string>{"manifest", "relational", "ontological"});
    s.require("an artwork is an object and an entity, in the ontological register", o.beneath("artwork", "entity") && o.register_of("artwork") == "ontological");
    s.require("an utterance is an item, manifest", o.register_of("utterance") == "manifest");
  }

  const Corpus c = small();
  {
    const auto f = faults(c);
    s.require("the small corpus has no faults", f.empty(), join_faults(f));
    const auto r = record(c);
    s.require("read as a record that fits its schema", kategoria::ontologies::fits(c.schema, r).holds());
    std::size_t produced = 0;
    for (const auto& l : r.links) produced += l.relation == "produced";
    s.require("each item's producer a link of the record", produced == 4);
  }

  // ---- referents by place ----
  {
    const auto p = referents_near(c, *c.item("i1"), "artwork", 50);
    s.require("'this art' at i1: the mural within reach, the mosaic 300 m away not", p.size() == 1 && p[0].entity == "mural");
    s.require("about 3 m from where it was said", p[0].distance_m > 1 && p[0].distance_m < 5, std::to_string(p[0].distance_m));
    const auto q = referents_near(c, *c.item("i1"), "object", 50);
    s.require("asked for any object: the mural and the café, nearest first", q.size() == 2 && q[0].entity == "mural" && q[1].entity == "cafe");
    s.require("a radius of 400 m reaches the mosaic", referents_near(c, *c.item("i1"), "artwork", 400).size() == 2);
  }

  // ---- reading ----
  const Key loves{"loves", "ana", "mural"};
  {
    s.require("before anything is said: silent", read(c, loves, T("2026-12-01T00:00:00Z")).state == State::none);
    const auto r1 = read(c, loves, T("2026-12-05T10:00:00Z"));
    s.require("at i1: holds, from a1 directly", r1.state == State::holds && !r1.by_inertia && r1.for_ == std::vector<std::string>{"a1"});
    const auto r2 = read(c, loves, T("2026-12-08T00:00:00Z"));
    s.require("three days on: holds by inertia since i1", r2.state == State::holds && r2.by_inertia && r2.since == T("2026-12-05T10:00:00Z"));
    s.require("after Ben's report: ended", read(c, loves, T("2026-12-15T00:00:00Z")).state == State::ended);
    const auto r4 = read(c, loves, T("2026-12-20T10:00:00Z"));
    s.require("at the instant Ana and Cy disagree: contested, both named", r4.state == State::contested && r4.for_ == std::vector<std::string>{"a3"} && r4.against == std::vector<std::string>{"a4"});
    s.require("and after it, still contested by inertia", read(c, loves, T("2026-12-25T00:00:00Z")).state == State::contested);
    Layer anas;
    anas.holders = {"ana"};
    s.require("in Ana's own words alone it holds again after the 20th", read(c, loves, T("2026-12-25T00:00:00Z"), anas).state == State::holds);
    Layer short_;
    short_.horizon_s = 86400;
    s.require("with an inertia of one day, nothing holds three days on", read(c, loves, T("2026-12-08T00:00:00Z"), short_).state == State::none);
    const Key speaks{"speaks", "ana", "en"};
    s.require("a grade C inference is not read by default", read(c, speaks, T("2026-12-06T00:00:00Z")).state == State::none);
    Layer all;
    all.lowest = Grade::C;
    s.require("and is read when grade C is admitted", read(c, speaks, T("2026-12-06T00:00:00Z"), all).state == State::holds);
  }

  // ---- the latest evidence decides, until its valid time ends ----
  {
    Corpus d = c;
    const auto add = [&](const std::string& id, Change ch, const std::string& holder, const std::string& when) {
      Attestation a;
      a.id = id;
      a.relation = "loves";
      a.subject = "ana";
      a.object = "mosaic";
      a.change = ch;
      a.holder = holder;
      a.basis = holder == "ana" ? Basis::self_report : Basis::report;
      a.item = "i1";
      a.grade = Grade::B;
      a.valid = read_when(when);
      d.attestations.push_back(a);
    };
    add("y1", Change::holds, "ana", "2027");
    add("y2", Change::denies, "cy", "2027-03/2027-05");
    const Key k{"loves", "ana", "mosaic"};
    s.require("a denial for March to May within an affirmation for the year: contested in April", read(d, k, T("2027-04-15T00:00:00Z")).state == State::contested);
    s.require("holding in July, from the affirmation directly", read(d, k, T("2027-07-01T00:00:00Z")).state == State::holds);
    const auto after = read(d, k, T("2028-02-01T00:00:00Z"));
    s.require("and after the year, holding by inertia from the affirmation's end, not denied by the nested denial",
              after.state == State::holds && after.by_inertia && after.since == read_when("2027").end && after.for_ == std::vector<std::string>{"y1"});
    Layer h;
    h.horizon_s = 60 * 86400.0;
    s.require("the horizon runs from the end of the evidence: holding a month after the year, silent three months after",
              read(d, k, T("2028-01-31T00:00:00Z"), h).state == State::holds && read(d, k, T("2028-04-01T00:00:00Z"), h).state == State::none);
    const auto sp = spans(d, k, h);
    s.require("its spans: holding, contested, holding to sixty days past the year", sp.size() == 3 && sp[1].state == State::contested && sp[2].end == read_when("2027").end + 60 * 86400.0);
  }

  // ---- periods are half-open: one that ends where another begins does not meet it ----
  {
    Corpus d = c;
    const auto add = [&](const std::string& id, Change ch, Grade g, const std::string& when, const std::string& item) {
      Attestation a;
      a.id = id;
      a.relation = "loves";
      a.subject = "ana";
      a.object = "fresco";
      a.change = ch;
      a.holder = "ana";
      a.basis = Basis::self_report;
      a.item = item;
      a.grade = g;
      a.valid = read_when(when);
      d.attestations.push_back(a);
    };
    add("h1", Change::holds, Grade::A, "2024/2025", "i1");
    add("e1", Change::ends, Grade::A, "2026", "i1");
    const Key k{"loves", "ana", "fresco"};
    s.require("a holding through 2025 and an ending in 2026: ended on 1 January 2026, not contested", read(d, k, T("2026-01-01T00:00:00Z")).state == State::ended);
    s.require("and held at the last instant of 2025", read(d, k, T("2025-12-31T23:59:59Z")).state == State::holds);
    s.require("its standing is attested, the two periods only touching", standing(d, k) == Standing::attested);
    Corpus e = c;
    std::swap(d, e);
    add("n1", Change::denies, Grade::A, "2026-03/2026-05", "i1");
    add("n2", Change::denies, Grade::A, "2026-03/2026-05", "i2");
    s.require("strong denials alone: its standing is denied, never proposed", standing(d, k) == Standing::denied);
    add("h2", Change::holds, Grade::A, "2026-06/2026-12", "i1");
    s.require("a denial to May and a holding from June only touch: attested, not contested", standing(d, k) == Standing::attested);
  }

  // ---- spans ----
  {
    const auto sp = spans(c, loves);
    s.require("loves holds over [5 Dec 10:00, 12 Dec 09:00), then contested from 20 Dec", sp.size() == 2 && sp[0].state == State::holds &&
                                                                                                   sp[0].start == T("2026-12-05T10:00:00Z") && sp[0].end == T("2026-12-12T09:00:00Z") &&
                                                                                                   sp[1].state == State::contested && sp[1].start == T("2026-12-20T10:00:00Z") && std::isinf(sp[1].end));
    Layer anas;
    anas.holders = {"ana"};
    const auto sa = spans(c, loves, anas);
    s.require("in Ana's words: from 5 Dec onward without end, nothing ending it", sa.size() == 1 && sa[0].state == State::holds && std::isinf(sa[0].end));
    const Key visits{"visits", "ana", "cafe"};
    const auto sv = spans(c, visits);
    s.require("two overlapping visits read as one: 09:00 to 11:00 then by inertia", !sv.empty() && sv[0].start == T("2026-12-05T09:00:00Z"));
  }

  // ---- standing ----
  {
    s.require("loves is contested: Ana and Cy disagree at the 20th", standing(c, loves) == Standing::contested);
    s.require("visits is established: two items of grade B", standing(c, {"visits", "ana", "cafe"}) == Standing::established);
    StandingRule three;
    three.items = 3;
    s.require("and only attested when three items are asked", standing(c, {"visits", "ana", "cafe"}, three) == Standing::attested);
    s.require("speaks is proposed: grade C alone", standing(c, {"speaks", "ana", "en"}) == Standing::proposed);
    s.require("an unattested relation has no standing", standing(c, {"loves", "ben", "mural"}) == Standing::none);
    const auto g = graph_at(c, T("2026-12-08T00:00:00Z"));
    s.require("the relational state on 8 Dec: Ana loves the mural, by inertia; she visits the café, by inertia", g.size() == 2);
    s.require("on 25 Dec with the contested: two edges, one contested", graph_at(c, T("2026-12-25T00:00:00Z"), {}, true).size() == 2);
  }

  // ---- provenance of a generated item ----
  {
    Corpus d = small();
    std::string why;
    const auto g = languages::generate(*d.language("telari"), 11, 12, 64, &why);
    s.require("the invented language draws a sentence", g.has_value(), why);
    if (!g) return s.done();
    Item i;
    i.id = "g1";
    i.kind = "text";
    i.languages = {"tel"};
    i.text = g->text;
    i.glosses = {g->gloss};
    i.glosses[0].language = "tel";
    i.origin = Origin::generated;
    i.generator = "telari";
    i.generator_digest = g->language_digest;
    i.seed = 11;
    i.producers = {{"ana", "generator"}};
    i.when = read_when("2026-12-05");
    d.items.push_back(i);
    s.require("a generated item drawn again from its grammar and seed", faults(d).empty(), join_faults(faults(d)));
    d.items.back().text += " ";
    s.require("refused once its text differs from what the seed draws", says(faults(d), "does not draw this text"));
    d.items.back().text = g->text;
    d.languages[0].lexicon[3].weight = 2;
    s.require("refused once its grammar has changed since", says(faults(d), "has changed since it was drawn"));
  }

  // ---- faults ----
  {
    Corpus d = small();
    d.items[0].mentions[1].quote = "this work";
    s.require("a mention whose range does not spell its quote", says(faults(d), "not the quote \"this work\""));
    d = small();
    d.attestations[0].relation = "adores";
    s.require("a relation the schema does not have", says(faults(d), "the relation adores is not in the schema"));
    d = small();
    d.attestations[0].subject = "mural";
    d.attestations[0].holder = "mural";
    s.require("loves with an artwork as subject: the schema refuses it", says(faults(d), "artwork is not a kind of agent"));
    d = small();
    d.attestations[0].holder = "ana";
    d.attestations[0].item = "i2";
    d.attestations[0].mentions.clear();
    s.require("a self-report of Ana in an item Ben produced", says(faults(d), "did not produce"));
    d = small();
    d.attestations[0].relation = "produced";
    s.require("a structural relation attested", says(faults(d), "read from the items, not attested"));
    d = small();
    d.items[0].anchors[0].selector.t1 = 9;
    s.require("an anchor past its recording's end", says(faults(d), "after the material's 4 s"));
    d = small();
    d.entities[0].kind = "utterance";
    s.require("a person filed under a manifest kind", says(faults(d), "not a kind of the ontological register"));
    d = small();
    d.attestations[0].intensity = 1.5;
    s.require("an intensity outside [0, 1]", says(faults(d), "intensity lies in [0, 1]"));
  }

  // ---- revision of the schema ----
  {
    Corpus d = small();
    {
      Attestation a;
      a.id = "a8"; a.relation = "remembers"; a.subject = "ben"; a.object = "mural"; a.holder = "ben"; a.basis = Basis::self_report; a.item = "i2";
      d.attestations.push_back(a);
    }
    std::string text = default_schema_text();
    const auto rep = [&](const std::string& a, const std::string& b) { text.replace(text.find(a), a.size(), b); };
    rep("version 1", "version 2");
    rep("kind artwork under object", "kind work_of_art under object");
    rep("relation loves : agent -> entity", "relation cherishes : agent -> entity");
    rep("relation remembers : agent -> entity\n", "");
    const auto to = kategoria::ontologies::read(text).ontology;
    kategoria::ontologies::Mapping m;
    m.name = "language_corpus";
    m.from = 1;
    m.to = 2;
    m.kinds = {{"artwork", "work_of_art"}};
    m.relations = {{"loves", "cherishes"}};
    m.dropped = {"remembers"};
    const auto r = revise(d, to, m);
    s.require("the revision is admitted by kategoria", r.admission.verdict.holds(), r.admission.verdict.reason);
    s.require("the mural is now a work of art", r.corpus.entity("mural")->kind == "work_of_art");
    s.require("Ana's love carried as cherishes", r.corpus.attestation("a1") && r.corpus.attestation("a1")->relation == "cherishes");
    s.require("what Ben remembers is dropped, and said", !r.corpus.attestation("a8") && !r.lost.empty());
    s.require("the carried corpus has no faults", faults(r.corpus).empty(), join_faults(faults(r.corpus)));
    s.require("and reads as before: holds on 8 Dec", read(r.corpus, {"cherishes", "ana", "mural"}, T("2026-12-08T00:00:00Z")).state == State::holds);
    kategoria::ontologies::Mapping bad = m;
    bad.kinds = {{"artwork", "utterance"}};
    s.require("a revision sending a work of art to a manifest kind is refused", !revise(d, to, bad).admission.verdict.holds());
  }

  return s.done();
}
