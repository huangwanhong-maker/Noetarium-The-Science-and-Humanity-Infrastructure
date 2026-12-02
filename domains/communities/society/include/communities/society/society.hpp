// A society read across records: the groups, which of them was formed within which, and who holds what in each.
//
// A group's own record says what it was formed within (its founding's certificate) and what was formed within it (its register). Given
// the records of several groups, this module reads the forest they make (the design record of 2026-12-02, *Groups At Every Scale*,
// Definition G4): every group with its kind, its upstream chain, its standing and its members; every birth verified against the
// upstream record where that record is given (thesmos's Proposition 49); the groups a register names whose own record was not given;
// and the memberships, among which a party that is itself a group makes a group a member of another. The relation "formed within" is a
// forest; memberships are a graph over it.
//
// Each record is read at its reading turn (thesmos's `reading_turn`): the turn of its last act, or, for a copy settled to a later turn
// (`settled`), that turn. Rounds pass with no act, and a group formed for a term ends when its term has passed: a society read between
// acts is read on copies settled to the turns at which its records stand.
//
// The records also read as a derivation in the grammar of formation (Definition G6): one step for each group formed, its upstream group
// the left side, its kind and first holders the right.

#pragma once

#include <thesmos/crossings/crossings.hpp>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace communities::society {

using thesmos::chronicle::State;

struct Group {
  std::string name, kind, within;
  std::vector<std::string> lineage;                          // its upstream chain, root first
  std::string status;                                        // standing or ended, from its own record at its reading turn; else admitted, founded or ended, as its upstream register says
  bool recorded = false;                                     // whether its own record was given
  bool verified = false;                                     // whether its birth was verified against its upstream record
  std::string fault;                                         // why its birth could not be verified, where it was formed within another
  std::vector<std::pair<std::string, std::string>> members;  // (party, position), from its own record
  std::vector<std::string> formed;                           // the groups formed within it, by its register
  long long acts = 0, open_petitions = 0, stalls = 0;
  long long depth() const { return static_cast<long long>(lineage.size()); }
};

struct Membership {
  std::string party, group, position;
  bool of_group = false;  // whether the party is itself a group of this society
};

struct Society {
  std::vector<Group> groups;  // every root before what was formed within it, depth first
  std::vector<std::string> roots;
  std::vector<Membership> memberships;
  std::vector<std::string> faults;
  long long depth = 0;
  const Group* find(const std::string& name) const {
    for (const auto& g : groups)
      if (g.name == name) return &g;
    return nullptr;
  }
};

inline Society read(const std::vector<const State*>& records) {
  Society out;
  std::map<std::string, Group> by_name;
  std::map<std::string, const State*> record_of;
  for (const State* s : records) {
    if (!s) continue;
    if (record_of.count(s->community)) {
      out.faults.push_back("two records are given for the group " + s->community);
      continue;
    }
    record_of[s->community] = s;
    Group g;
    g.name = s->community, g.kind = s->rules.order, g.recorded = true, g.acts = static_cast<long long>(s->acts.size());
    const long long now = thesmos::chronicle::reading_turn(*s);
    g.status = thesmos::chronicle::ended(*s, now) ? "ended" : "standing";
    if (s->origin.formed) g.within = s->origin.within, g.lineage = s->origin.lineage, g.kind = g.kind.empty() ? s->origin.kind : g.kind;
    for (const auto& [key, since] : s->positions) g.members.push_back(key);
    for (const auto& [name, f] : s->formed) g.formed.push_back(name);
    for (const auto& [id, item] : s->items) g.open_petitions += item.type == "formation" && (item.status == "open" || item.status == "returned" || item.status == "review");
    g.stalls = static_cast<long long>(thesmos::chronicle::stalls(*s, now).size());
    by_name[g.name] = std::move(g);
  }
  // The groups a register names whose own record was not given.
  for (const auto& [name, s] : record_of)
    for (const auto& [child, f] : s->formed)
      if (!by_name.count(child)) {
        Group g;
        g.name = child, g.kind = f.kind, g.within = name, g.status = f.status;
        g.lineage = s->origin.lineage, g.lineage.push_back(name);
        g.members = f.holders;
        by_name[child] = std::move(g);
      }
  // Births verified against the upstream record.
  for (auto& [name, g] : by_name) {
    if (!g.recorded || g.within.empty()) continue;
    const auto up = record_of.find(g.within);
    if (up == record_of.end()) {
      g.fault = "the record of " + g.within + ", within which it was formed, is not given";
      continue;
    }
    const auto v = thesmos::crossings::verify_birth(*up->second, *record_of.at(name));
    g.verified = v.holds();
    if (!g.verified) g.fault = v.reason, out.faults.push_back("the birth of " + name + " is not verified: " + v.reason);
  }
  // Depth first from the roots.
  std::map<std::string, std::vector<std::string>> below;
  for (const auto& [name, g] : by_name)
    if (!g.within.empty() && by_name.count(g.within)) below[g.within].push_back(name);
  std::set<std::string> seen;
  const std::function<void(const std::string&)> visit = [&](const std::string& name) {
    if (!seen.insert(name).second) return;
    out.groups.push_back(by_name.at(name));
    out.depth = std::max(out.depth, out.groups.back().depth());
    for (const auto& child : below[name]) visit(child);
  };
  for (const auto& [name, g] : by_name)
    if (g.within.empty() || !by_name.count(g.within)) out.roots.push_back(name), visit(name);
  for (const auto& g : out.groups)
    for (const auto& [party, position] : g.members) out.memberships.push_back({party, g.name, position, by_name.count(party) > 0});
  return out;
}

// The derivation the records show in the grammar of formation: one step for each group formed within another, root first, written
// "upstream ⊢ kind(name) ← party as position, …".
inline std::vector<std::string> derivation(const Society& s, const std::vector<const State*>& records) {
  std::map<std::string, const State*> record_of;
  for (const State* r : records)
    if (r) record_of[r->community] = r;
  std::vector<std::string> out;
  for (const auto& g : s.groups) {
    if (g.within.empty()) continue;
    std::string step = g.within + " ⊢ " + g.kind + "(" + g.name + ")";
    const auto up = record_of.find(g.within);
    if (up != record_of.end())
      if (const auto f = up->second->formed.find(g.name); f != up->second->formed.end()) {
        std::string holders;
        for (const auto& [party, position] : f->second.holders) holders += (holders.empty() ? "" : ", ") + party + " as " + position;
        step += " ← " + holders + " (by " + f->second.by + ")";
      }
    out.push_back(std::move(step));
  }
  return out;
}

}  // namespace communities::society
