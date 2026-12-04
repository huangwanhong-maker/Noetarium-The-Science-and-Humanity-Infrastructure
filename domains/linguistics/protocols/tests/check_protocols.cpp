// Checks of linguistics/protocols on a corpus made for them (every person and item invented): each rule of audience, embargo,
// season, consent and place worked on its own item; the cascade to materials and attestations; notices and export; and, on 400
// random corpora and pairs of readers, that a view never shows less to a reader holding more roles or keepership.

#include <linguistics/protocols/protocols.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::corpus;
using namespace linguistics::protocols;

namespace {

double T(const std::string& s) { return read_when(s).start; }

bool has(const View& v, const std::string& id) {
  for (const auto& e : v.corpus.entities) if (e.id == id) return true;
  for (const auto& e : v.corpus.items) if (e.id == id) return true;
  for (const auto& e : v.corpus.materials) if (e.id == id) return true;
  for (const auto& e : v.corpus.attestations) if (e.id == id) return true;
  return false;
}

const Item* item_in(const View& v, const std::string& id) {
  for (const auto& e : v.corpus.items) if (e.id == id) return &e;
  return nullptr;
}

Corpus made() {
  Corpus c;
  c.id = "protocols";
  c.schema = default_schema();
  for (const char* p : {"ana", "ben"}) {
    Entity e;
    e.id = p; e.kind = "person"; e.name = p;
    c.entities.push_back(e);
  }
  Entity mural;
  mural.id = "mural"; mural.kind = "artwork"; mural.name = "a mural"; mural.place = at(-37.815, 144.965, 2);
  c.entities.push_back(mural);
  Entity en;
  en.id = "en"; en.kind = "language"; en.name = "English";
  c.entities.push_back(en);
  const auto proto = [&](std::string id, std::string audience) {
    Protocol p;
    p.id = id; p.audience = audience; p.authority = "the family";
    c.protocols.push_back(p);
    return c.protocols.size() - 1;
  };
  proto("open", "public");
  c.protocols[proto("family", "members")].roles = {"family"};
  proto("keepers", "keepers");
  c.protocols[proto("embargo", "public")].embargo = read_when("2030-01-01");
  c.protocols[proto("winter", "public")].months = {6, 7, 8};
  c.protocols[proto("cell", "public")].place = "cell:8";
  auto& no = c.protocols[proto("noexport", "public")];
  no.exportable = false;
  no.notices = {"TK Attribution", "TK Non-Commercial"};
  const auto item = [&](std::string id, std::string protocol, std::string by = "ana") {
    Item i;
    i.id = id; i.kind = "utterance"; i.text = "I love this art."; i.languages = {"en"};
    i.producers = {{by, "speaker"}};
    i.when = read_when("2026-12-05T10:00:00Z");
    i.place = at(-37.81502, 144.96502, 5);
    i.protocol = protocol;
    c.items.push_back(i);
  };
  item("i.open", "open");
  item("i.family", "family");
  item("i.keepers", "keepers");
  item("i.embargo", "embargo");
  item("i.winter", "winter");
  item("i.cell", "cell");
  item("i.noexport", "noexport");
  item("i.ben", "open", "ben");
  Consent k;
  k.id = "k.ana"; k.person = "ana"; k.scopes = {"archive", "research", "public", "map"}; k.given = read_when("2026-12-01");
  c.consents.push_back(k);
  Consent b;
  b.id = "k.ben"; b.person = "ben"; b.scopes = {"archive", "public"}; b.given = read_when("2026-12-01"); b.withdrawn = read_when("2027-03-01");
  c.consents.push_back(b);
  materials::Material m;
  m.id = "rec.family"; m.media_type = "audio/wav"; m.sha256 = archeion::fixity::sha256_hex("x"); m.descriptor.medium = materials::Medium::audio;
  m.descriptor.duration_s = 3;
  c.materials.push_back(m);
  materials::Selector whole;
  c.items[1].anchors = {{"rec.family", whole}};
  Attestation a;
  a.id = "a.family"; a.relation = "loves"; a.subject = "ana"; a.object = "mural"; a.holder = "ana"; a.basis = Basis::self_report; a.item = "i.family";
  c.attestations.push_back(a);
  a.id = "a.open"; a.item = "i.open";
  c.attestations.push_back(a);
  return c;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const Corpus c = made();
  s.require("the corpus made for the checks has no faults", faults(c).empty(), join_faults(faults(c)));
  const double dec = T("2026-12-10T00:00:00Z"), jul = T("2027-07-10T00:00:00Z"), later = T("2031-07-10T00:00:00Z");
  Reader pub;
  pub.id = "anyone";
  Reader fam;
  fam.id = "cousin"; fam.roles = {"family"};
  Reader keeper;
  keeper.id = "keeper"; keeper.keeper = true;

  {
    const auto v = view(c, pub, dec);
    s.require("the public sees what is open", has(v, "i.open") && has(v, "a.open"));
    s.require("not what is for the family, its recording or its attestation", !has(v, "i.family") && !has(v, "rec.family") && !has(v, "a.family"));
    s.require("and the reason is said", v.withheld.at("i.family") == "protocol family: members in its roles only" && v.withheld.at("rec.family") == "it carries the withheld item i.family");
    s.require("not what is for keepers", !has(v, "i.keepers"));
    s.require("not what is under embargo, until 2030", !has(v, "i.embargo") && has(view(c, pub, later), "i.embargo"));
    s.require("not what is seen only in winter (June to August), in December", !has(v, "i.winter") && has(view(c, pub, jul), "i.winter"));
  }
  {
    const auto v = view(c, fam, dec);
    s.require("a member of the family sees the family's item, its recording and its attestation", has(v, "i.family") && has(v, "rec.family") && has(v, "a.family"));
    s.require("but not what is for keepers", !has(v, "i.keepers"));
    const auto k = view(c, keeper, dec);
    s.require("a keeper sees what audience, embargo and season close", has(k, "i.keepers") && has(k, "i.embargo") && has(k, "i.winter") && has(k, "i.family"));
  }
  {
    s.require("Ben's item seen while his consent stands", has(view(c, pub, dec), "i.ben"));
    s.require("and not after he withdrew it, not even by a keeper", !has(view(c, pub, jul), "i.ben") && !has(view(c, keeper, jul), "i.ben"));
    s.require("his consent does not cover the map: the place of his item is hidden", item_in(view(c, pub, dec), "i.ben") && !item_in(view(c, pub, dec), "i.ben")->place.known);
    Reader researcher;
    researcher.use = "research";
    s.require("his consent does not cover research: not seen for it", !has(view(c, researcher, dec), "i.ben") && has(view(c, researcher, dec), "i.open"));
  }
  {
    const auto v = view(c, pub, dec);
    const Item* i = item_in(v, "i.cell");
    const Place truth = c.item("i.cell")->place;
    s.require("a place shown as its H3 cell of resolution 8", i && i->place.known && i->place == shown(truth, "cell:8") && v.places.at("i.cell") == "cell:8");
    s.require("its centre is not the place, and lies within a cell's reach of it", i->place.lat_deg != truth.lat_deg && distance_m(i->place, truth) < 1.1 * h3_edge_m(8),
              std::to_string(distance_m(i->place, truth)));
    s.require("its uncertainty the cell's mean edge, 461 m", std::abs(i->place.radius_m - 461.354684) < 1e-6);
    s.require("an exact place shown exactly", item_in(v, "i.open")->place == c.item("i.open")->place);
    s.require("the stricter of two rules: hidden over a cell, a coarser cell over a finer", stricter("cell:8", "hidden") == "hidden" && stricter("cell:9", "cell:7") == "cell:7");
    s.require("a protocol forbidding export makes the view not exportable, its notices carried", !v.exportable && v.notices == std::vector<std::string>{"TK Attribution", "TK Non-Commercial"});
  }

  // monotone in the reader, on random corpora
  {
    calx::random::Stream r(20261205, 0x50524f54u, 1, 0);
    const std::vector<std::string> roles = {"a", "b", "c"}, audiences = {"public", "members", "keepers"};
    std::size_t pairs = 0, held = 0;
    for (int trial = 0; trial < 400; trial++) {
      Corpus d = made();
      d.protocols.clear();
      for (int p = 0; p < 4; p++) {
        Protocol x;
        x.id = "p" + std::to_string(p);
        x.audience = audiences[r.below(3)];
        for (const auto& ro : roles)
          if (r.uniform() < 0.4) x.roles.push_back(ro);
        if (r.uniform() < 0.3) x.months = {static_cast<int>(1 + r.below(12))};
        if (r.uniform() < 0.2) x.embargo = read_when("2027");
        d.protocols.push_back(x);
      }
      for (auto& i : d.items) i.protocol = r.uniform() < 0.2 ? "" : "p" + std::to_string(r.below(4));
      for (auto& e : d.entities) e.protocol = r.uniform() < 0.7 ? "" : "p" + std::to_string(r.below(4));
      d.materials[0].protocol = r.uniform() < 0.5 ? "" : "p" + std::to_string(r.below(4));
      Reader a, b;
      for (const auto& ro : roles)
        if (r.uniform() < 0.5) a.roles.insert(ro);
      b.roles = a.roles;
      for (const auto& ro : roles)
        if (r.uniform() < 0.5) b.roles.insert(ro);
      a.keeper = r.uniform() < 0.2;
      b.keeper = a.keeper || r.uniform() < 0.3;
      const double t = T("2026-01-15") + r.uniform() * 3 * 365 * 86400;
      pairs++;
      held += within(view(d, a, t), view(d, b, t));
    }
    s.require("on 400 random corpora, more roles or keepership never show less", held == pairs, std::to_string(held) + " of " + std::to_string(pairs));
  }
  {
    // a declared language travels with its entity: withheld with it, its lexicon and grammar never reaching a reader its protocol excludes
    Corpus d = c;
    Entity tl;
    tl.id = "telari"; tl.kind = "language"; tl.name = "Telari"; tl.protocol = "family";
    d.entities.push_back(tl);
    languages::Language L;
    L.id = "telari"; L.name = "Telari";
    d.languages.push_back(L);
    languages::Language M;
    M.id = "loose"; M.name = "a language no entity bears";
    d.languages.push_back(M);
    const auto lang_in = [](const View& v, const std::string& id) {
      return std::any_of(v.corpus.languages.begin(), v.corpus.languages.end(), [&](const languages::Language& x) { return x.id == id; });
    };
    const auto vp = view(d, pub, dec), vf = view(d, fam, dec);
    s.require("Telari's declaration withheld from the public with its entity, and the reason said",
              !lang_in(vp, "telari") && vp.withheld.count("telari") && vp.withheld.at("telari") == "protocol family: members in its roles only");
    s.require("shown to the family; a language no entity bears is shown to both", lang_in(vf, "telari") && lang_in(vp, "loose") && lang_in(vf, "loose"));
    s.require("and the public's view lies within the family's, languages included", within(vp, vf) && !within(vf, vp));
  }
  return s.done();
}
