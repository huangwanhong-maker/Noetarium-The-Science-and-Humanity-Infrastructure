// The society's record of events: every group's chronicle and behaviour journal read as one record, in one order, sealed (ADR 0207).
//
// A group keeps two series of its own (thesmos's decision 0008): its chronicle, the acts it admitted, each sealed; and its behaviour
// journal, every episode of conduct a node saw there, each followed by its outcome (the seal of the act it constituted, the reason that
// act was refused, or that it constituted none). Neither series knows the others' groups. This module reads the series of several groups
// as one record of the society's events:
//
//   an event is an admitted act (merged with the episode that constituted it, where there was one), a request refused (an episode whose
//     act the group refused: the chronicle keeps nothing of it, the journal its reason), or an observation (an episode that constituted
//     no act: a reading, a run, a call to a model);
//   it is attended by its author, its group, every participant one of its fields names (a party or a group), a founding's first
//     holders, the group whose formation it admitted, the upstream group of a group it founds, and every party whose positions in the
//     group it changed, named or not (so that no relation changes at an event its two ends do not attend: the axiom A1 of the event
//     complex, the design note of 2026-11-04, §1.5);
//   the order is a merge of the groups' own orders: each group's series in its own order (its journal's, the acts constituted by no
//     episode placed by their places in the chronicle), the groups' next events taken by the node's instant, the one clock they share
//     (each group's turns are its own: a node keeps a clock of rounds for each group), by turn only where an instant is missing, then by
//     the groups' ranks; and a group formed within another taken only after the act that admitted it.
//
// Proposition E1: every admitted act of every record given appears once, every episode of every journal given once, an act and the
// episode that constituted it as one event. Proposition E2: the record keeps each group's own order and every crossing (a group's events
// after the act of its upstream group that admitted it). Proposition E3: the record does not depend on the order in which the groups'
// series are given (groups are ranked depth first from their roots, by name), so that its head is a function of the series alone, and a
// change to any act or episode changes it.
//
// The record is sealed as archeion seals any journal: one entry for each event, its canonical text in the entry, so that the record's
// head names the whole and a Merkle root of the events' digests proves each one's inclusion. The seal adds no authority: each event's
// seal is its group's, and the record says only how the society's series stand together.
//
// The replay. Where a source gives the parties its record was opened with and its founding constitution, its acts are put again to a
// fresh state one by one (thesmos's step), each act's seal compared with the chronicle's, and the positions before and after compared:
// that is how an act's affected parties, the positions it left each with and the recognitions it set are found. Without them the record
// still stands, without what the replay finds, and says so.

#pragma once

#include <thesmos/chronicle/chronicle.hpp>
#include <thesmos/chronicle/conduct.hpp>

#include <archeion/fixity/journal.hpp>
#include <archeion/fixity/sha256.hpp>

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace communities::events {

namespace ch = thesmos::chronicle;
namespace fx = archeion::fixity;

struct Source {
  const ch::State* state = nullptr;                                 // a group's chronicle, as folded
  const ch::Conduct* conduct = nullptr;                             // its behaviour journal, if kept
  const thesmos::kernel::Parties* parties = nullptr;                // the parties its record was opened with, for the replay
  const thesmos::constitutions::Constitution* founding = nullptr;   // its founding constitution, for the replay
};

struct Attendant {
  std::string who, role;  // role: author, group, holder, named:<field>, formed, upstream, affected
  bool operator==(const Attendant&) const = default;
};

struct Event {
  std::size_t index = 0;          // its place in the society's record, from 0
  std::string group;
  std::string source;             // act (admitted), refused, observed
  std::size_t place = 0;          // an act's place in its chronicle, from 1; else 0
  std::size_t entry = 0;          // its episode's entry in its journal, from 1; else 0
  long long turn = 0;
  std::string when, kind, force, author, reason;
  std::string seal;               // an act's seal in its chronicle
  std::string episode;            // its episode's seal in its journal
  std::string operation, provider, model, bearer;  // from its episode
  std::vector<Attendant> attendants;               // the author first, then the group, then the rest
  std::map<std::string, std::string> fields;        // an act's fields, those short enough to show (the episode's seal left out)
  std::map<std::string, std::vector<std::string>> wrote;  // party -> the positions it holds in the group after the act, for each it changed
  std::map<std::string, std::string> recognitions;        // group -> the level at which this group recognises it after the act, where changed
  std::string digest;             // SHA-256 of its canonical text
  bool admitted() const { return source == "act"; }
  const Attendant* attendant(const std::string& who) const {
    for (const auto& a : attendants)
      if (a.who == who) return &a;
    return nullptr;
  }
};

struct Record {
  std::vector<Event> events;
  std::vector<std::string> groups;                 // depth first from the roots, by name
  std::map<std::string, std::string> kinds;        // participant -> person, organisation, operative or group
  std::map<std::string, std::string> controllers;  // operative -> the party that controls it
  std::map<std::string, std::string> within;       // group -> the group it was formed within, as the records say
  fx::Journal journal;                             // an entry for each event, in order
  std::string root;                                // the Merkle root of the events' digests, hex
  std::vector<std::string> faults, notes;
  bool replayed = true;                            // whether every source was replayed
  std::string head() const { return journal.head(); }
};

namespace detail {

// The fields of a canonical text written as thesmos writes it (key:length:value;), each key with its values in order.
inline std::map<std::string, std::vector<std::string>> fields_of(const std::string& text) {
  std::map<std::string, std::vector<std::string>> out;
  std::size_t k = 0;
  while (k < text.size()) {
    const std::size_t c1 = text.find(':', k);
    if (c1 == std::string::npos) break;
    const std::size_t c2 = text.find(':', c1 + 1);
    if (c2 == std::string::npos) break;
    std::size_t n = 0;
    try {
      n = static_cast<std::size_t>(std::stoull(text.substr(c1 + 1, c2 - c1 - 1)));
    } catch (...) {
      break;
    }
    if (c2 + 1 + n > text.size()) break;
    out[text.substr(k, c1 - k)].push_back(text.substr(c2 + 1, n));
    k = c2 + 1 + n + 1;  // the value and its ';'
  }
  return out;
}
inline std::string first(const std::map<std::string, std::vector<std::string>>& f, const std::string& k) {
  const auto it = f.find(k);
  return it == f.end() || it->second.empty() ? std::string() : it->second.front();
}
inline long long number(const std::string& s) {
  try {
    return s.empty() ? 0 : std::stoll(s);
  } catch (...) {
    return 0;
  }
}

inline std::string canonical(const Event& e) {
  using thesmos::acts::detail::put;
  std::string s;
  put(s, "group", e.group), put(s, "source", e.source), put(s, "place", std::to_string(e.place)), put(s, "entry", std::to_string(e.entry));
  put(s, "turn", std::to_string(e.turn)), put(s, "when", e.when), put(s, "kind", e.kind), put(s, "author", e.author);
  put(s, "seal", e.seal), put(s, "episode", e.episode), put(s, "reason", e.reason);
  for (const auto& a : e.attendants) put(s, "attendant", a.who + "\x1e" + a.role);
  for (const auto& [p, ps] : e.wrote) {
    std::string v = p;
    for (const auto& x : ps) v += "\x1e" + x;
    put(s, "wrote", v);
  }
  for (const auto& [g, level] : e.recognitions) put(s, "recognition", g + "\x1e" + level);
  return s;
}

inline void attend(Event& e, const std::string& who, const std::string& role) {
  if (who.empty() || e.attendant(who)) return;
  e.attendants.push_back({who, role});
}

inline std::set<std::string> held(const ch::State& s, const std::string& party) {
  std::set<std::string> out;
  for (const auto& [key, since] : s.positions)
    if (key.first == party) out.insert(key.second);
  return out;
}

// What the replay finds of one act.
struct Found {
  std::map<std::string, std::vector<std::string>> wrote;
  std::map<std::string, std::string> recognitions;
  std::set<std::string> known;  // the parties known after the act
};

inline std::vector<Found> replay(const Source& src, std::string& fault) {
  const ch::State& s = *src.state;
  std::vector<Found> out;
  ch::State t(*src.parties, *src.founding);
  for (std::size_t k = 0; k < s.acts.size(); k++) {
    std::set<std::string> touched;
    for (const auto& [key, since] : t.positions) touched.insert(key.first);
    const auto before = t.positions;
    const auto rec_before = t.recognitions;
    const auto o = ch::step(t, s.acts[k]);
    if (!o.admitted || t.journal.entries.size() != k + 1 || t.journal.entries.back().seal != s.journal.entries[k].seal) {
      fault = "the replay of " + s.community + " does not seal as recorded at act " + std::to_string(k + 1) + (o.admitted ? "" : ": " + o.reason);
      return out;
    }
    for (const auto& [key, since] : t.positions) touched.insert(key.first);
    Found f;
    for (const auto& p : touched) {
      std::set<std::string> a, b;
      for (const auto& [key, since] : before)
        if (key.first == p) a.insert(key.second);
      b = held(t, p);
      if (a != b) f.wrote[p] = {b.begin(), b.end()};
    }
    for (const auto& [g, level] : t.recognitions) {
      const auto it = rec_before.find(g);
      if (it == rec_before.end() || it->second != level) f.recognitions[g] = level;
    }
    for (const auto& [g, level] : rec_before)
      if (!t.recognitions.count(g)) f.recognitions[g] = "none";
    for (const auto& [id, p] : t.parties.all()) f.known.insert(id);
    out.push_back(std::move(f));
  }
  return out;
}

struct Sequence {
  std::string group;
  std::vector<Event> events;
  std::size_t next = 0;
};

// An instant of the node's clock (ISO 8601), as against a turn written in its place (thesmos's padded turn: digits alone).
inline bool is_instant(const std::string& w) { return w.find('-') != std::string::npos || w.find('T') != std::string::npos; }

inline std::string kind_word(thesmos::kernel::Kind k) { return k == thesmos::kernel::Kind::community ? "group" : std::string(thesmos::kernel::word(k)); }

}  // namespace detail

// The society's record from the groups' series.
inline Record read(const std::vector<Source>& sources) {
  Record out;
  std::map<std::string, const Source*> by_group;
  for (const auto& src : sources) {
    if (!src.state) continue;
    const std::string g = src.state->community;
    if (by_group.count(g)) {
      out.faults.push_back("two records are given for the group " + g);
      continue;
    }
    by_group[g] = &src;
  }
  // Groups: those given, those their registers name, and the upstream groups their origins name.
  std::set<std::string> groups;
  for (const auto& [g, src] : by_group) {
    groups.insert(g);
    for (const auto& [name, f] : src->state->formed) groups.insert(name), out.within[name] = g;
    if (src->state->origin.formed) groups.insert(src->state->origin.within), out.within[g] = src->state->origin.within;
  }
  for (const auto& g : groups) out.kinds[g] = "group";
  for (const auto& [g, src] : by_group)
    for (const auto& [id, p] : src->state->parties.all()) {
      if (groups.count(id)) continue;
      const std::string k = detail::kind_word(p.kind);
      if (k == "group") {
        out.kinds[id] = "group";
        continue;
      }
      out.kinds.emplace(id, k);
      if (!p.controller.empty()) out.controllers.emplace(id, p.controller);
    }
  // Ranks: depth first from the roots (a group whose upstream group is not among the groups), children by name.
  {
    std::map<std::string, std::vector<std::string>> children;
    std::vector<std::string> roots;
    for (const auto& g : groups) {
      const auto it = out.within.find(g);
      if (it != out.within.end() && groups.count(it->second) && it->second != g) children[it->second].push_back(g);
      else roots.push_back(g);
    }
    std::set<std::string> seen;
    std::vector<std::string> stack(roots.rbegin(), roots.rend());
    while (!stack.empty()) {
      const std::string g = stack.back();
      stack.pop_back();
      if (!seen.insert(g).second) continue;
      out.groups.push_back(g);
      auto& c = children[g];
      std::sort(c.begin(), c.end());
      for (auto it = c.rbegin(); it != c.rend(); ++it) stack.push_back(*it);
    }
    for (const auto& g : groups)
      if (!seen.count(g)) out.groups.push_back(g);  // within a cycle of upstream claims: kept, by name
  }
  std::map<std::string, std::size_t> rank;
  for (std::size_t k = 0; k < out.groups.size(); k++) rank[out.groups[k]] = k;

  // Each group's series, in its own order.
  std::map<std::string, detail::Sequence> seqs;
  std::size_t epistemic = 0;
  for (const auto& [g, src] : by_group) {
    const ch::State& s = *src->state;
    std::vector<detail::Found> found;
    if (src->parties && src->founding) {
      std::string fault;
      found = detail::replay(*src, fault);
      if (!fault.empty()) out.faults.push_back(fault), out.replayed = false;
    } else {
      out.replayed = false;
      out.notes.push_back("the record of " + g + " was given without its founding and first parties: what its acts changed is not read");
    }
    std::set<std::string> known;
    for (const auto& [id, p] : s.parties.all()) known.insert(id);
    for (const auto& x : groups) known.insert(x);
    std::map<std::size_t, std::string> formed_at;  // act index -> the group whose formation it admitted
    for (const auto& [name, f] : s.formed) formed_at[f.place] = name;
    auto act_event = [&](std::size_t k) {
      const auto& a = s.acts[k];
      Event e;
      e.group = g, e.source = "act", e.place = k + 1, e.turn = a.turn, e.when = ch::detail::instant(a), e.kind = a.kind, e.author = a.author;
      e.seal = s.journal.entries[k].seal;
      const std::string ground = k < s.readings.size() ? s.readings[k].kind : a.kind;
      if (const auto f = thesmos::acts::force_of(ground)) e.force = std::string(thesmos::acts::word(*f));
      detail::attend(e, a.author, "author");
      detail::attend(e, g, "group");
      for (const auto& [party, position] : a.holders) detail::attend(e, party, "holder");
      const std::set<std::string>& names = k < found.size() ? found[k].known : known;
      for (const auto& [field, v] : a.fields) {
        if (field == "episode") continue;
        if (v.size() <= 160) e.fields[field] = v;
        if (names.count(v) || groups.count(v)) detail::attend(e, v, "named:" + field);
      }
      if (const auto it = formed_at.find(k); it != formed_at.end()) detail::attend(e, it->second, "formed");
      if (k == 0 && s.origin.formed) detail::attend(e, s.origin.within, "upstream");
      if (k < found.size()) {
        e.wrote = found[k].wrote, e.recognitions = found[k].recognitions;
        for (const auto& [p, ps] : e.wrote) detail::attend(e, p, "affected");
      }
      if (a.has("episode")) e.episode = a.field("episode");
      return e;
    };
    // The journal's episodes, each constituting an act (its place) or none; then the two chains merged: an episode that constituted an
    // act is that act, the journal's order and the chronicle's are kept, and where neither decides (an episode that constituted no act
    // beside an act no episode constituted) the earlier instant goes first.
    detail::Sequence q;
    q.group = g;
    std::map<std::string, std::size_t> place_of;
    for (std::size_t k = 0; k < s.acts.size(); k++) place_of[s.journal.entries[k].seal] = k;
    struct Item {
      Event e;
      long long place = -1;  // the act it constituted, or −1
    };
    std::vector<Item> items;
    std::vector<char> constituted(s.acts.size(), 0);
    if (src->conduct) {
      const auto& J = src->conduct->journal.entries;
      for (std::size_t k = 0; k < J.size(); k++) {
        if (J[k].what == "epistemic" || J[k].what == "reasoning") {
          epistemic++;
          continue;
        }
        if (J[k].what != "episode") continue;
        const auto f = detail::fields_of(J[k].about);
        const std::string d = J[k].seal;
        std::string what;
        if (k + 1 < J.size() && J[k + 1].what == "outcome" && J[k + 1].about.rfind("episode:" + d + "\x1e", 0) == 0)
          what = J[k + 1].about.substr(("episode:" + d + "\x1e").size());
        Item it;
        if (what.rfind("seal:", 0) == 0 && place_of.count(what.substr(5)) && !constituted[place_of.at(what.substr(5))]) {
          it.place = static_cast<long long>(place_of.at(what.substr(5)));
          constituted[static_cast<std::size_t>(it.place)] = 1;
        } else {
          Event& e = it.e;
          e.group = g, e.source = what.rfind("refused:", 0) == 0 ? "refused" : "observed";
          if (e.source == "refused") e.reason = what.substr(8);
          e.turn = detail::number(detail::first(f, "turn")), e.when = J[k].when, e.author = detail::first(f, "party");
          const std::string act = detail::first(f, "feature.act");
          e.kind = !act.empty() ? act : detail::first(f, "operation");
          // What it was about, as its episode names it (ADR 0210): the holding and the item, kept among its fields, which no seal covers.
          if (const std::string h = detail::first(f, "holding"); !h.empty()) e.fields["holding"] = h;
          if (const std::string x = detail::first(f, "item"); !x.empty()) e.fields["item"] = x;
          detail::attend(e, e.author, "author");
          detail::attend(e, g, "group");
        }
        it.e.entry = k + 1, it.e.episode = d;
        it.e.operation = detail::first(f, "operation"), it.e.provider = detail::first(f, "provider"), it.e.model = detail::first(f, "model"),
        it.e.bearer = detail::first(f, "bearer");
        items.push_back(std::move(it));
      }
    }
    std::size_t i = 0, a = 0;
    while (i < items.size() || a < s.acts.size()) {
      if (i < items.size() && items[i].place >= 0 && static_cast<std::size_t>(items[i].place) == a) {  // the episode and its act, one event
        Event e = act_event(a);
        e.entry = items[i].e.entry, e.episode = items[i].e.episode, e.operation = items[i].e.operation, e.provider = items[i].e.provider,
        e.model = items[i].e.model, e.bearer = items[i].e.bearer;
        q.events.push_back(std::move(e));
        i++, a++;
      } else if (a < s.acts.size() && !constituted[a] && (i >= items.size() || items[i].place >= 0 || ch::detail::instant(s.acts[a]) <= items[i].e.when)) {
        q.events.push_back(act_event(a++));  // an act no episode constituted, before the next constituted act or a later episode
      } else if (i < items.size() && items[i].place < 0) {
        q.events.push_back(std::move(items[i++].e));
      } else if (i < items.size()) {  // an episode naming an act out of the chronicle's order: kept as observed, its act in its own place
        out.faults.push_back("the journal of " + g + " names act " + std::to_string(items[i].place + 1) + " out of the chronicle's order");
        constituted[static_cast<std::size_t>(items[i].place)] = 0;
        items[i].place = -1, items[i].e.group = g, items[i].e.source = "observed";
        detail::attend(items[i].e, g, "group");
      } else {
        out.faults.push_back("the chronicle of " + g + " holds an act its journal names and the record could not place");
        break;
      }
    }
    seqs[g] = std::move(q);
  }
  if (epistemic) out.notes.push_back(std::to_string(epistemic) + " entries of epistemic behaviour are kept in their journals and are not events of the record");

  // The merge: the head of least instant (turn where an instant is missing), then rank; a group formed within another waits for the act
  // that admitted it.
  std::map<std::string, std::size_t> waits_for;  // group -> the place (from 1) in its upstream's chronicle of the act that admitted it
  for (const auto& [g, src] : by_group) {
    const auto& o = src->state->origin;
    if (!o.formed || !by_group.count(o.within)) continue;
    const auto& reg = by_group.at(o.within)->state->formed;
    if (const auto it = reg.find(g); it != reg.end()) waits_for[g] = it->second.place + 1;
  }
  std::map<std::string, std::size_t> acts_done;  // group -> the greatest place of its acts taken so far
  auto ready = [&](const std::string& g) {
    const auto it = waits_for.find(g);
    return it == waits_for.end() || acts_done[out.within.at(g)] >= it->second;
  };
  auto before = [&](const Event& a, const Event& b) {
    const bool ia = detail::is_instant(a.when), ib = detail::is_instant(b.when);
    if (ia && ib) {
      if (a.when != b.when) return a.when < b.when;
    } else if (a.turn != b.turn)
      return a.turn < b.turn;  // turns are each group's own clock: compared only where an instant is missing
    return rank.at(a.group) < rank.at(b.group);
  };
  for (;;) {
    const Event* best = nullptr;
    std::string from;
    bool any = false;
    for (const auto& g : out.groups) {
      const auto it = seqs.find(g);
      if (it == seqs.end() || it->second.next >= it->second.events.size()) continue;
      any = true;
      if (!ready(g)) continue;
      const Event& head = it->second.events[it->second.next];
      if (!best || before(head, *best)) best = &head, from = g;
    }
    if (!any) break;
    if (!best) {  // every remaining group waits: an upstream record that never reaches its admission
      for (const auto& g : out.groups)
        if (seqs.count(g) && seqs[g].next < seqs[g].events.size() && waits_for.count(g)) {
          out.faults.push_back("the group " + g + " waits for an act of " + out.within.at(g) + " that its record does not hold");
          waits_for.erase(g);
          break;
        }
      continue;
    }
    Event e = *best;
    seqs[from].next++;
    if (e.place) acts_done[from] = std::max(acts_done[from], e.place);
    e.index = out.events.size();
    const std::string text = detail::canonical(e);
    e.digest = fx::sha256_hex(text);
    // The journal's instants never go back: an event placed by its group's order, whose own instant is earlier, is entered at the last.
    const std::string at = out.journal.entries.empty() || out.journal.entries.back().when <= e.when ? e.when : out.journal.entries.back().when;
    out.journal.append(fx::Entry{at, e.author, e.kind, text, {}, {}});
    out.events.push_back(std::move(e));
  }
  std::vector<std::string> digests;
  for (const auto& e : out.events) digests.push_back(e.digest);
  out.root = fx::hex(fx::merkle_root(digests));
  return out;
}

// The events that concern a participant, a group, a kind or a span of turns (each group's own), in the record's order (empty arguments
// ask nothing).
inline std::vector<const Event*> select(const Record& r, const std::string& who, const std::string& group, const std::string& kind, long long from = -1, long long to = -1) {
  std::vector<const Event*> out;
  for (const auto& e : r.events) {
    if (!who.empty() && !e.attendant(who)) continue;
    if (!group.empty() && e.group != group) continue;
    if (!kind.empty() && e.kind != kind) continue;
    if (from >= 0 && e.turn < from) continue;
    if (to >= 0 && e.turn > to) continue;
    out.push_back(&e);
  }
  return out;
}

// A reader's view of the record: the events whose source is among ``sources``, and every event whose author is among ``authors`` (a
// reader's own requests and observations, and those of the operatives the reader controls), in the record's order and numbered again
// from 0. For the groups in ``hidden``, whose holders the reader may not see, an event keeps no positions it wrote and no attendant as a
// holder or as affected. The groups, kinds, controllers and what was formed within what are kept, and the head and root are the whole
// record's, so that a view names the record it was taken from.
//
// Remark. A view that keeps every admitted act and hides no group carries every relation: what it leaves out (refused requests and
// observations) writes no position and sets no recognition, so Propositions S1 to S3 hold of its spacetime (checked in
// tests/check_events.cpp). Its faces are fewer: a meeting at an event left out is not a meeting of the view.
inline Record shown(const Record& r, const std::set<std::string>& sources, const std::set<std::string>& authors = {},
                    const std::set<std::string>& hidden = {}) {
  Record out;
  out.groups = r.groups, out.kinds = r.kinds, out.controllers = r.controllers, out.within = r.within;
  out.journal = r.journal, out.root = r.root, out.faults = r.faults, out.notes = r.notes, out.replayed = r.replayed;
  for (const auto& e : r.events) {
    if (!sources.count(e.source) && !authors.count(e.author)) continue;
    Event x = e;
    x.index = out.events.size();
    if (hidden.count(e.group)) {
      x.wrote.clear();
      std::erase_if(x.attendants, [](const Attendant& a) { return a.role == "holder" || a.role == "affected"; });
    }
    out.events.push_back(std::move(x));
  }
  return out;
}

}  // namespace communities::events
