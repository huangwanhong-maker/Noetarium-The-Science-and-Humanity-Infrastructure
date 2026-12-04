// Access by protocol and consent (ADR 0215): what a reader may see of a corpus, at an instant, for a use.
//
// A corpus of language is held for those it came from before it is held for anyone else. Protocols are set by an authority (a
// community, a family, an archive) on items, materials and entities: an audience (the public, members in declared roles, the
// keepers), an embargo, the months in which something may be seen, how precisely a place may be shown (exactly, as an H3 cell of
// a resolution, or not at all), whether it may leave the corpus, and the notices it carries (the labels of Local Contexts among
// them: Anderson and Christen 2013, "Chuck a copyright on it": dilemmas of digital return and the possibilities for Traditional
// Knowledge licenses and labels, Museum Anthropology Review 7, 105–126). Consent is a person's: given for scopes (keeping in the
// archive, research, the public, the map), for the items they produced or some of them, and withdrawn at a time; the CARE
// principles ask that it be the person's to give and to take back (Carroll et al. 2020, The CARE Principles for Indigenous Data
// Governance, Data Science Journal 19, 43).
//
// A reader's view is the corpus with what they may not see removed and every place shown no more precisely than allowed:
//
//   audience   public: anyone; members: a reader holding one of the protocol's roles (any role when it names none); keepers:
//              keepers only. Keepers see whatever an audience, an embargo or a season closes, as custodians;
//   embargo    closed to all but keepers until its end; season: open to all but keepers only in its months;
//   consent    an item a person produced is seen for a use only under a consent of theirs covering the use and the item and not
//              withdrawn by then; consent binds keepers too. Its place is shown only where the consent covers the map;
//   place      exact, an H3 cell's centre with the cell's mean edge length as its uncertainty, or hidden; the most restrictive of
//              the item's protocol and its consent;
//   cascade    an attestation is seen only with its item (or, of no item, with both its ends), a material only when every item
//              anchoring it is seen and its own protocol allows, a mention's entity only when the entity is seen.
//
// Every rule is a restriction, so a view is monotone in the reader: more roles, or keepership, never shows less (checked on random
// corpora). What is withheld is listed by id with its reason, so that the absence is said.

#pragma once

#include <linguistics/corpus/corpus.hpp>

#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linguistics::protocols {

using corpus::Corpus;
using corpus::Protocol;

struct Reader {
  std::string id;
  std::set<std::string> roles;
  bool keeper = false;
  std::string use = "public";  // archive, research, public, map
};

struct View {
  Corpus corpus;
  std::map<std::string, std::string> withheld;  // id → why
  std::map<std::string, std::string> places;    // id → how its place is shown (exact, cell:R, hidden)
  std::vector<std::string> notices;             // the notices of what is shown, each once
  bool exportable = true;                       // every part shown may leave the corpus
};

// The mean edge length of an H3 cell at each resolution, in metres (Uber H3's table of cell statistics, resolutions 0–15).
inline double h3_edge_m(int resolution) {
  static const double km[] = {1107.712591, 418.6760055, 158.2446558, 59.81085794, 22.6063794, 8.544408276, 3.229482772, 1.220629759,
                              0.461354684, 0.174375668, 0.065907807, 0.024910561, 0.009415526, 0.003559893, 0.001348575, 0.000509713};
  return km[std::clamp(resolution, 0, 15)] * 1000;
}

inline int month_of(double t) { return std::atoi(iso_utc(t).substr(5, 2).c_str()); }

// How a place may be shown under a rule, "exact", "cell:R" or "hidden"; the more restrictive of two.
inline int precision_rank(const std::string& p) {
  if (p == "hidden") return 100;
  if (p.rfind("cell:", 0) == 0) return 50 - std::atoi(p.substr(5).c_str());  // a coarser cell is more restrictive
  return 0;
}
inline std::string stricter(const std::string& a, const std::string& b) { return precision_rank(a) >= precision_rank(b) ? a : b; }

inline Place shown(const Place& p, const std::string& how) {
  if (!p.known || how == "exact") return p;
  if (how == "hidden") return {};
  const int r = std::atoi(how.substr(5).c_str());
  Place c = centre(cell(p, r));
  c.radius_m = h3_edge_m(r);
  return c;
}

// Why a protocol closes something to a reader at t, or empty when it does not.
inline std::string closed_by(const Protocol* p, const Reader& r, double t) {
  if (!p) return {};
  if (!r.keeper) {
    if (p->audience == "keepers") return "protocol " + p->id + ": keepers only";
    if (p->audience == "members") {
      bool member = false;
      if (p->roles.empty()) member = !r.roles.empty();
      for (const auto& x : p->roles) member |= r.roles.count(x) > 0;
      if (!member) return "protocol " + p->id + ": members in its roles only";
    }
    if (p->embargo.known && t < p->embargo.end) return "protocol " + p->id + ": under embargo until " + iso_utc(p->embargo.end);
    if (!p->months.empty() && std::find(p->months.begin(), p->months.end(), month_of(t)) == p->months.end())
      return "protocol " + p->id + ": not seen in this month";
  }
  return {};
}

struct ConsentReading {
  bool needed = false;   // the item has a person among its producers
  bool given = true;     // every such person's consent covers the use and the item at t
  bool map = true;       // and the map
  std::string why;
};

inline ConsentReading consent(const Corpus& c, const corpus::Item& i, const std::string& use, double t) {
  ConsentReading out;
  for (const auto& p : i.producers) {
    const auto* e = c.entity(p.entity);
    if (!e || !c.schema.beneath(e->kind, "person")) continue;
    out.needed = true;
    bool use_ok = false, map_ok = false;
    for (const auto& k : c.consents) {
      if (k.person != p.entity) continue;
      if (!k.items.empty() && std::find(k.items.begin(), k.items.end(), i.id) == k.items.end()) continue;
      if (k.given.known && t < k.given.start) continue;
      if (k.withdrawn.known && t >= k.withdrawn.start) continue;
      use_ok |= k.scopes.count(use) > 0;
      map_ok |= k.scopes.count("map") > 0;
    }
    if (!use_ok && out.given) { out.given = false; out.why = "no consent of " + p.entity + " covers " + use + " now"; }
    out.map = out.map && map_ok;
  }
  return out;
}

// The view of a corpus a reader has at t.
inline View view(const Corpus& c, const Reader& r, double t) {
  View v;
  Corpus& d = v.corpus;
  d.id = c.id;
  d.name = c.name;
  d.schema = c.schema;
  d.protocols = c.protocols;
  std::set<std::string> notices;
  const auto note = [&](const Protocol* p) {
    if (!p) return;
    for (const auto& n : p->notices) notices.insert(n);
    v.exportable = v.exportable && p->exportable;
  };
  std::set<std::string> seen_entities, seen_items;
  for (const auto& e : c.entities) {
    const Protocol* p = c.protocol(e.protocol);
    const auto why = closed_by(p, r, t);
    if (!why.empty()) { v.withheld[e.id] = why; continue; }
    auto x = e;
    const std::string how = p ? p->place : "exact";
    x.place = shown(e.place, how);
    if (e.place.known) v.places[e.id] = how;
    note(p);
    d.entities.push_back(x);
    seen_entities.insert(e.id);
  }
  // a declared language travels with the entity that bears its id: withheld with it, shown with it, and shown when no entity
  // bears its id (its lexicon and grammar are then the corpus's own and carry no protocol)
  for (const auto& l : c.languages) {
    if (c.entity(l.id) && !seen_entities.count(l.id)) continue;  // withheld for the reason its entity was, already listed under the same id
    d.languages.push_back(l);
  }
  for (const auto& i : c.items) {
    const Protocol* p = c.protocol(i.protocol);
    auto why = closed_by(p, r, t);
    const auto k = consent(c, i, r.use, t);
    if (why.empty() && k.needed && !k.given) why = k.why;
    if (why.empty())
      for (const auto& pr : i.producers)
        if (!seen_entities.count(pr.entity)) { why = "its producer " + pr.entity + " is withheld"; break; }
    if (!why.empty()) { v.withheld[i.id] = why; continue; }
    auto x = i;
    std::string how = p ? p->place : "exact";
    if (k.needed && !k.map) how = "hidden";
    x.place = shown(i.place, how);
    if (i.place.known) v.places[i.id] = how;
    for (auto& m : x.mentions)
      if (!m.entity.empty() && !seen_entities.count(m.entity)) m.entity.clear();
    note(p);
    d.items.push_back(x);
    seen_items.insert(i.id);
  }
  // materials: seen when their protocol allows and every item anchoring them is seen
  std::map<std::string, std::vector<std::string>> anchored;
  for (const auto& i : c.items)
    for (const auto& a : i.anchors) anchored[a.material].push_back(i.id);
  for (const auto& m : c.materials) {
    const Protocol* p = c.protocol(m.protocol);
    auto why = closed_by(p, r, t);
    if (why.empty())
      for (const auto& id : anchored[m.id])
        if (!seen_items.count(id)) { why = "it carries the withheld item " + id; break; }
    if (!why.empty()) { v.withheld[m.id] = why; continue; }
    note(p);
    d.materials.push_back(m);
  }
  std::set<std::string> seen_materials;
  for (const auto& m : d.materials) seen_materials.insert(m.id);
  for (auto& i : d.items) {
    std::vector<materials::Anchor> kept;
    for (const auto& a : i.anchors)
      if (seen_materials.count(a.material)) kept.push_back(a);
    i.anchors = kept;
  }
  for (const auto& a : c.attestations) {
    std::string why;
    if (!a.item.empty() && !seen_items.count(a.item)) why = "its item " + a.item + " is withheld";
    else if (!seen_entities.count(a.subject) || !seen_entities.count(a.object)) why = "an end of it is withheld";
    else if (!a.holder.empty() && !seen_entities.count(a.holder)) why = "its holder is withheld";
    if (!why.empty()) { v.withheld[a.id] = why; continue; }
    d.attestations.push_back(a);
  }
  if (r.keeper)
    for (const auto& k : c.consents) d.consents.push_back(k);
  v.notices.assign(notices.begin(), notices.end());
  return v;
}

// Whether one view shows everything another does: every id the smaller holds is held by the larger.
inline bool within(const View& small, const View& large) {
  std::set<std::string> ids;
  for (const auto& e : large.corpus.entities) ids.insert(e.id);
  for (const auto& e : large.corpus.items) ids.insert(e.id);
  for (const auto& e : large.corpus.materials) ids.insert(e.id);
  for (const auto& e : large.corpus.attestations) ids.insert(e.id);
  std::set<std::string> langs;
  for (const auto& l : large.corpus.languages) langs.insert(l.id);
  for (const auto& l : small.corpus.languages) if (!langs.count(l.id)) return false;
  for (const auto& e : small.corpus.entities) if (!ids.count(e.id)) return false;
  for (const auto& e : small.corpus.items) if (!ids.count(e.id)) return false;
  for (const auto& e : small.corpus.materials) if (!ids.count(e.id)) return false;
  for (const auto& e : small.corpus.attestations) if (!ids.count(e.id)) return false;
  return true;
}

}  // namespace linguistics::protocols
