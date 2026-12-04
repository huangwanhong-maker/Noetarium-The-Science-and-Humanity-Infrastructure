// Checks of linguistics/linked on a corpus made for them (every person, item and word invented; Telari is a made language):
//   writing    the corpus as TriG that symploke reads, every part under the corpus's IRI, the standard vocabularies beside;
//   reading    the corpus read back exactly: the default graph it writes isomorphic to the one first written, up to the names of
//              its blank nodes, its language's digest kept, its generated item drawn again; a corrupt document named;
//   registers  an attested relation written only as a reified statement, never as the triple, which appears only in the named
//              graph of a reading, with what decided it;
//   protocols  a view written as it is seen, a view a protocol forbids to export refused, notices carried.

#include <linguistics/linked/linked.hpp>

#include <calx/verification/check.hpp>

#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::corpus;
using languages::Language;
namespace sy = symploke::terms;

namespace {

double T(const std::string& s) { return read_when(s).start; }

Language telari() {
  Language l;
  l.id = "telari";
  l.name = "Telari";
  l.constructed = true;
  l.source = "invented for these checks";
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
  languages::Affix pl;
  pl.id = "PL"; pl.form = "s"; pl.gloss = "PL"; pl.categories = {"N"}; pl.etymology.kind = languages::Etymology::Kind::coined; pl.etymology.note = "by the checks";
  l.affixes.push_back(pl);
  l.syntax.productions = {{"S", {"PRO", "V", "NP"}, 1}, {"NP", {"DET", "N"}, 2}, {"NP", {"DET", "N+PL"}, 1}};
  return l;
}

Corpus made() {
  Corpus c;
  c.id = "lane of murals";
  c.name = "A lane of murals (invented)";
  c.schema = default_schema();
  c.languages = {telari()};
  const auto ent = [&](std::string id, std::string kind, std::string name, Place p = {}) {
    Entity e;
    e.id = id; e.kind = kind; e.name = name; e.place = p;
    c.entities.push_back(e);
    return c.entities.size() - 1;
  };
  ent("ana", "person", "Ana");
  ent("ben", "person", "Ben");
  ent("mural", "artwork", "A mural of birds", at(-37.81642, 144.96912, 3));
  c.entities[ent("en", "language", "English")].identifiers = {"ISO 639-3: eng", "Glottocode: stan1293"};
  c.entities.back().axes = {{"status", "living"}};
  c.entities[ent("tel", "language", "Telari")].language = "telari";
  c.entities.back().when = read_when("2026-12");
  ent("lane", "place", "The lane", at(-37.8164, 144.9690, 40));

  Protocol open;
  open.id = "open"; open.name = "Open"; open.authority = "the keepers";
  Protocol quiet;
  quiet.id = "quiet"; quiet.name = "Family, in winter"; quiet.audience = "members"; quiet.roles = {"family"}; quiet.months = {6, 7, 8};
  quiet.place = "cell:8"; quiet.exportable = false; quiet.notices = {"TK Family", "TK Seasonal"}; quiet.authority = "Ben's family";
  quiet.embargo = read_when("2027-01-01");
  c.protocols = {open, quiet};

  const auto mat = [&](std::string id, std::string type, materials::Medium m) {
    materials::Material x;
    x.id = id; x.media_type = type; x.sha256 = archeion::fixity::sha256_hex(id); x.descriptor.medium = m; x.licence = "CC BY 4.0"; x.made_how = "generated";
    c.materials.push_back(x);
    return c.materials.size() - 1;
  };
  {
    auto& r = c.materials[mat("rec", "audio/wav", materials::Medium::audio)].descriptor;
    r.sample_rate = 16000; r.channels = 1; r.bits = 16; r.frames = 80000; r.format = "wav";
  }
  {
    auto& p = c.materials[mat("photo", "image/png", materials::Medium::image)].descriptor;
    p.width = 640; p.height = 480;
  }
  {
    auto& f = c.materials[mat("film", "video/mp4", materials::Medium::video)].descriptor;
    f.width = 320; f.height = 240; f.duration_s = 12.5; f.frame_rate = 25;
  }
  c.materials[mat("doc", "text/turtle", materials::Medium::rdf)].descriptor.triples = 3;
  c.materials.back().derived_from = "photo";

  Item i1;
  i1.id = "i1"; i1.kind = "utterance"; i1.languages = {"en"}; i1.text = "I love this art.";
  i1.translations = {{"tel", "Mi ola ne irema."}};
  i1.producers = {{"ana", "speaker"}};
  i1.when = read_when("2026-12-05T10:00:00Z");
  i1.place = at(-37.81641, 144.96910, 5);
  materials::Selector whole, time, region, both, text;
  time.kind = materials::SelectorKind::time; time.t0 = 1.5; time.t1 = 3.25;
  region.kind = materials::SelectorKind::region; region.x = 10; region.y = 20; region.w = 300; region.h = 200;
  both.kind = materials::SelectorKind::time_region; both.t0 = 2; both.t1 = 4; both.x = 0; both.y = 0; both.w = 160; both.h = 120;
  text.kind = materials::SelectorKind::text; text.begin = 0; text.end = 4; text.exact = "@pre";
  i1.anchors = {{"rec", whole}, {"rec", time}, {"photo", region}, {"film", both}, {"doc", text}};
  Mention m1;
  m1.id = "m1"; m1.begin = 7; m1.end = 15; m1.quote = "this art"; m1.entity = "mural"; m1.basis = "deixis"; m1.by = "keeper"; m1.grade = Grade::A;
  i1.mentions = {m1};
  i1.protocol = "open";
  c.items.push_back(i1);

  Item i2;
  i2.id = "i2"; i2.kind = "conversation"; i2.languages = {"en"}; i2.text = "I loved it once; not since June.";
  i2.producers = {{"ben", "speaker"}};
  i2.when = read_when("2026-12-06T15:30:00Z");
  i2.place = at(-37.8165, 144.9692, 8);
  i2.protocol = "quiet";
  i2.note = "said in winter";
  c.items.push_back(i2);

  std::string why;
  const auto g = languages::generate(c.languages[0], 11, 12, 64, &why);
  Item i3;
  i3.id = "g1"; i3.kind = "text"; i3.languages = {"tel"};
  if (g) {
    i3.text = g->text;
    i3.glosses = {g->gloss};
    i3.glosses[0].language = "tel";
    i3.generator_digest = g->language_digest;
  }
  i3.origin = Origin::generated; i3.generator = "telari"; i3.seed = 11;
  i3.producers = {{"ana", "generator"}};
  i3.when = read_when("2026-12-05");
  c.items.push_back(i3);

  const auto att = [&](std::string id, std::string rel, std::string s, std::string o, Change ch, std::string item, std::string holder) {
    Attestation a;
    a.id = id; a.relation = rel; a.subject = s; a.object = o; a.change = ch; a.item = item; a.holder = holder;
    a.basis = holder == s ? Basis::self_report : Basis::report;
    c.attestations.push_back(a);
    return c.attestations.size() - 1;
  };
  {
    auto& a = c.attestations[att("a1", "loves", "ana", "mural", Change::holds, "i1", "ana")];
    a.mentions = {"m1"}; a.intensity = 0.9;
  }
  c.attestations[att("a2", "loves", "ben", "mural", Change::begins, "i2", "ben")].valid = read_when("2025-01");
  c.attestations[att("a3", "loves", "ben", "mural", Change::ends, "i2", "ben")].valid = read_when("2026-06");
  {
    auto& a = c.attestations[att("a4", "knows", "ana", "ben", Change::holds, "i2", "ben")];
    a.grade = Grade::C; a.recorded_by = "keeper"; a.note = "said of her";
  }
  Consent k;
  k.id = "k.ana"; k.person = "ana"; k.scopes = {"archive", "research", "public", "map"}; k.given = read_when("2026-12-01");
  Consent b;
  b.id = "k.ben"; b.person = "ben"; b.scopes = {"archive", "public"}; b.given = read_when("2026-12-01"); b.withdrawn = read_when("2028-03-01");
  b.items = {"i2"};
  c.consents = {k, b};
  return c;
}

bool holds_triple(const std::vector<sy::Quad>& q, const sy::Term& s, const sy::Term& p, const sy::Term& o, const sy::Term& g) {
  for (const auto& x : q)
    if (x.s == s && x.p == p && x.o == o && x.g == g) return true;
  return false;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const Corpus c = made();
  s.require("the corpus made for the checks has no faults", faults(c).empty(), join_faults(faults(c)));
  const linked::Options o;
  const std::string text = linked::trig(c, o);
  {
    bool reads = true;
    std::string why;
    try {
      symploke::syntax::read_trig(text);
    } catch (const std::exception& e) {
      reads = false;
      why = e.what();
    }
    s.require("the corpus written as TriG that symploke reads", reads, why);
    s.require("its parts under the corpus's IRI, its id percent-encoded", text.find("https://noetarium.org/corpus/lane%20of%20murals/") != std::string::npos);
    s.require("an anchor as a Web Annotation with a Media Fragment", text.find("oa:FragmentSelector") != std::string::npos && text.find("\"t=1.5,3.25\"") != std::string::npos);
    s.require("Telari's lexicon in OntoLex-Lemon, with a private-use tag", text.find("\"irema\"@qaa-x-telari") != std::string::npos);
    s.require("its gloss in Ligt's tiers", text.find("ligt:MorphTier") != std::string::npos && text.find("ligt:nextWord") != std::string::npos);
  }
  const auto back = linked::read_trig(text);
  s.require("read back without faults", back.faults.empty(), join_faults(back.faults));
  const Corpus& r = back.corpus;
  s.require("read back as a corpus without faults, its generated item drawn again from its grammar", faults(r).empty(), join_faults(faults(r)));
  {
    const auto v = linked::same(c, r);
    s.require("what it writes is the graph first written, up to the names of its blank nodes", v.holds(), v.reason);
    s.require("its language's digest kept", r.languages.size() == 1 && languages::digest(r.languages[0]) == languages::digest(c.languages[0]));
    s.require("its schema read back as the same ontology", kategoria::ontologies::print(r.schema) == kategoria::ontologies::print(c.schema));
    const auto* i = r.item("i1");
    s.require("an item's anchors read back, each selector kind", i && i->anchors.size() == 5 && i->anchors[1].selector.kind == materials::SelectorKind::time &&
              i->anchors[1].selector.t1 == 3.25 && i->anchors[3].selector.kind == materials::SelectorKind::time_region && i->anchors[4].selector.exact == "@pre");
    Corpus n = c;  // a node of an RDF document, which the corpus cannot verify without the document's bytes
    materials::Selector node;
    node.kind = materials::SelectorKind::node; node.node = "https://example.org/mural";
    n.items[0].anchors.push_back({"doc", node});
    const auto nb = linked::read_trig(linked::trig(n));
    s.require("a node selector read back", nb.faults.empty() && nb.corpus.items[0].anchors.size() == 6 && nb.corpus.items[0].anchors[5].selector.node == "https://example.org/mural" &&
              linked::same(n, nb.corpus).holds());
    s.require("its mention, the entity it names and its quote", i && i->mentions.size() == 1 && i->mentions[0].entity == "mural" && i->mentions[0].quote == "this art" &&
              i->mentions[0].grade == Grade::A);
    s.require("the order of every list kept", r.entities[3].identifiers == c.entities[3].identifiers && r.items[2].id == "g1" && r.attestations[3].id == "a4");
    const auto* a = r.attestation("a1");
    s.require("an attestation's intensity and mentions kept, and what is not said left unsaid", a && a->intensity == 0.9 && a->mentions == std::vector<std::string>{"m1"} &&
              std::isnan(r.attestation("a2")->intensity));
    s.require("a valid time and a protocol's embargo read back to the second", r.attestation("a3")->valid.start == c.attestation("a3")->valid.start &&
              r.protocol("quiet")->embargo.start == T("2027-01-01") && r.protocol("quiet")->months == std::vector<int>{6, 7, 8});
    s.require("an exact place read back exactly", r.item("i1")->place == c.item("i1")->place && r.entity("mural")->place == c.entity("mural")->place);
    Corpus w = r;
    w.attestations[0].grade = Grade::C;
    s.require("and a corpus changed in one grade is not the same", !linked::same(c, w).holds());
  }
  {
    const auto bad = linked::read_trig("@prefix lg: <https://noetarium.org/ns/linguistics#> .\n<x> a lg:Corpus ; <y> .");
    s.require("a document that does not read named with its line and column", !bad.faults.empty() && bad.faults[0].what.find("line 2") != std::string::npos, bad.faults.empty() ? "" : bad.faults[0].what);
    const auto none = linked::read_trig("<http://example.org/a> <http://example.org/b> <http://example.org/c> .");
    s.require("a document holding no corpus said so", !none.faults.empty() && none.faults[0].what.find("one corpus") != std::string::npos);
  }

  // the registers
  {
    linked::Options at;
    at.readings = {T("2026-12-10T00:00:00Z"), T("2026-03-01T00:00:00Z")};
    at.layer.lowest = Grade::B;
    const auto q = linked::quads(c, at);
    const auto E = [&](std::string id) { return linked::iri_of(c, "entity", id); };
    const auto loves = linked::iri_of(c, "relation", "loves");
    s.require("an attested relation is never asserted in the default graph", !holds_triple(q, E("ana"), loves, E("mural"), {}) && !holds_triple(q, E("ben"), loves, E("mural"), {}));
    const auto dec = sy::iri(linked::root(c) + "/reading/" + linked::detail::enc("2026-12-10T00:00:00Z"));
    const auto mar = sy::iri(linked::root(c) + "/reading/" + linked::detail::enc("2026-03-01T00:00:00Z"));
    s.require("in December, the reading's graph holds that Ana loves the mural, and Ben no longer does", holds_triple(q, E("ana"), loves, E("mural"), dec) &&
              !holds_triple(q, E("ben"), loves, E("mural"), dec));
    s.require("in March, Ben did, by inertia from what he said began in January 2025", holds_triple(q, E("ben"), loves, E("mural"), mar));
    s.require("Ana's knowing Ben, attested at grade C, is not read under a layer admitting B and above", !holds_triple(q, E("ana"), linked::iri_of(c, "relation", "knows"), E("ben"), dec));
    s.require("the reading says what decided it", holds_triple(q, dec, sy::iri(linked::ns::prov + "wasDerivedFrom"), linked::iri_of(c, "attestation", "a1"), {}));
    s.require("the readings are not read back as the corpus", linked::same(c, linked::read(q).corpus).holds());
  }

  // protocols
  {
    protocols::Reader pub;
    pub.id = "anyone";
    const auto v = protocols::view(c, pub, T("2027-07-10T00:00:00Z"));
    const auto e = linked::publish(v);
    s.require("the public's view written, Ben's winter conversation withheld", !e.refused && e.text.find("/item/i2") == std::string::npos && e.withheld > 0);
    const auto back2 = linked::read_trig(e.text);
    s.require("what is written of a view reads back as that view", back2.faults.empty() && linked::same(v.corpus, back2.corpus).holds());
    protocols::Reader fam;
    fam.id = "cousin"; fam.roles = {"family"};
    const auto vf = protocols::view(c, fam, T("2027-07-10T00:00:00Z"));
    const auto ef = linked::publish(vf);
    s.require("a family member sees it, and that view, which its protocol forbids to export, is refused whole", ef.refused && ef.text.empty() &&
              ef.notices == std::vector<std::string>{"TK Family", "TK Seasonal"});
    Corpus d = c;
    d.protocols[1].exportable = true;
    const auto ed = linked::publish(protocols::view(d, fam, T("2027-07-10T00:00:00Z")));
    s.require("once export is allowed, its notices travel with what is written", !ed.refused && ed.text.find("\"TK Seasonal\"") != std::string::npos);
  }
  return s.done();
}
