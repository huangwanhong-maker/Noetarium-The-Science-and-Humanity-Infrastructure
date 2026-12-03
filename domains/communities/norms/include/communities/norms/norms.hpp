// A society's norms read from its record, its charters one model of them among others (ADR 0210, proposed).
//
// A norm is a constraint on what agents do that their own conduct keeps in place; a charter is a constraint symbolised, written in
// words, adopted and, where a fold enforces it, kept by refusal (nomos's decision 0021). This module reads a society of groups in
// those terms, on nomos's `norms`:
//
//   the record     the society's record of events (ADR 0207) as nomos reads a record: each event with its author, its turn, whether
//                  it was done, refused or only observed, the parties it was directed at, and its features: its group and kind, the
//                  kind of its author, the positions its author held in the group just before it (its own, and those of the party that
//                  answers for it: the fold judges an operative by both), whether the author held any, its force, the holding or
//                  object it names, the provider of the operative behind it;
//   the charter    each group's charter read as carriers: its choice rules, kind by kind (who may make a kind of act, who must never
//                  make it), and its norms of access, aim by aim and holding by holding, each a constraint on one act; every version
//                  of the charter in force over its span of the record, the version changing at the act that amended it (read by a
//                  fresh fold of the group's acts, thesmos's step). What a constraint on one act cannot state (a duty called for by
//                  another act and due within a term, a norm decided against another by specificity, a norm binding a role or a party
//                  named) is listed as unread with the reason, and is left to thesmos's own measures;
//   rules-in-form  the profile of each carrier's constraints in the record (regular, enforced, pressed, in time, its marks);
//   rules-in-use   the constraints the record confirms that no one declared to it (nomos's discovery, with a holdout and Holm's
//                  adjustment), each profiled against every carrier: written as such, inside a rule, broader than a rule, or unwritten.
//
// Remark (the fold as enforcer). Every act a group admits complies with the choice rules in force when it was made, since the fold
// refuses every other (thesmos's chronicle). A profile of a choice rule therefore shows no violation among acts done, and, by nomos's
// Proposition P1, its compliance says nothing of the agents' dispositions toward it: only the requests the group refused, which the
// behaviour journal keeps, carry them. A society that keeps no journal shows its charter enforced and nothing more. This is checked.
//
// Remark (what is not a norm here). A regularity whose requirement is as common where it does not apply (marked "as common
// elsewhere"), and one never broken, are reported as regularities and not as norms: nomos's profile asserts no norm it cannot show.

#pragma once

#include <communities/events/record.hpp>

#include <nomos/norms/discovery.hpp>
#include <nomos/norms/levels.hpp>

#include <thesmos/chronicle/chronicle.hpp>
#include <thesmos/statements/statements.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace communities::norms {

namespace nn = nomos::norms;
namespace ev = communities::events;
namespace cn = thesmos::constitutions;
namespace ch = thesmos::chronicle;
namespace ho = thesmos::holdings;

// ---- The record ----------------------------------------------------------------------------------------------------------------------

struct Reading {
  nn::Record record;            // an event for each of the society's, at the same index
  bool positions_read = true;   // whether the authors' positions were read (every source replayed)
  std::vector<std::string> notes;
};

inline Reading read_record(const ev::Record& r) {
  Reading out;
  out.positions_read = r.replayed;
  if (!r.replayed) out.notes.push_back("the society's record was not replayed in full: the positions authors held are read only where its acts say what they changed");
  std::map<std::string, std::map<std::string, std::set<std::string>>> held;  // group -> party -> positions held
  for (const auto& e : r.events) {
    nn::Event x;
    x.actor = e.author, x.time = e.turn;
    x.outcome = e.source == "act" ? "done" : e.source == "refused" ? "refused" : "observed";
    auto& f = x.features;
    f["group"] = {e.group};
    if (!e.kind.empty()) f["kind"] = {e.kind};
    const auto k = r.kinds.find(e.author);
    f["author kind"] = {k == r.kinds.end() ? std::string("unknown") : k->second};
    std::set<std::string> positions;
    if (const auto g = held.find(e.group); g != held.end()) {
      if (const auto p = g->second.find(e.author); p != g->second.end()) positions.insert(p->second.begin(), p->second.end());
      if (const auto c = r.controllers.find(e.author); c != r.controllers.end())
        if (const auto p = g->second.find(c->second); p != g->second.end()) positions.insert(p->second.begin(), p->second.end());
    }
    if (!positions.empty()) f["position"] = positions;
    f["member"] = {positions.empty() ? "no" : "yes"};
    if (!e.force.empty()) f["force"] = {e.force};
    for (const char* key : {"holding", "object", "type"})
      if (const auto it = e.fields.find(key); it != e.fields.end() && !it->second.empty()) f[key] = {it->second};
    if (!e.provider.empty()) f["provider"] = {e.provider};
    for (const auto& a : e.attendants)
      if (a.who != e.author && a.who != e.group && (a.role.rfind("named:", 0) == 0 || a.role == "affected")) x.targets.push_back(a.who);
    out.record.add(std::move(x));
    if (e.admitted())
      for (const auto& [party, ps] : e.wrote) held[e.group][party] = std::set<std::string>(ps.begin(), ps.end());
  }
  return out;
}

// ---- The charter as carriers ---------------------------------------------------------------------------------------------------------

struct Carried {
  std::vector<nn::Carrier> carriers;
  std::vector<std::string> models;  // for each carrier: "choice rules" or "norms of access"
  std::vector<std::string> unread;  // what was not read as a constraint on one act, and why
};

namespace detail {

inline nn::Constraint constraint(const std::string& group, const std::string& kind, const std::string& holding, nn::Requirement req) {
  nn::Constraint c;
  c.situation.all = {{"group", group}, {"kind", kind}};
  if (!holding.empty()) c.situation.all.push_back({"holding", holding});
  c.situation.normalise();
  c.required = std::move(req);
  c.id = c.text();
  return c;
}

inline std::string joined(const std::vector<std::string>& v, const std::string& sep) {
  std::string out;
  for (const auto& x : v) out += (out.empty() ? "" : sep) + x;
  return out;
}

// The feature and value an attribute of the norms of access binds, where it binds one: a position, a kind of party, or any position.
inline bool attribute_literal(const ho::Attribute& a, std::string& feature, std::string& value) {
  switch (a.who) {
    case ho::Who::position: feature = "position", value = a.value; return true;
    case ho::Who::kind: feature = "author kind", value = a.value == "community" ? "group" : a.value; return true;
    case ho::Who::member: feature = "member", value = "yes"; return true;
    default: return false;
  }
}

}  // namespace detail

// A charter read as carriers, in force over the record from the event `from` up to (not including) `until` (−1: to the end).
inline Carried carriers_of(const cn::Constitution& c, const std::string& group, long long from = 0, long long until = -1, const std::string& version = {}) {
  Carried out;
  const std::string tag = version.empty() ? std::string() : " (" + version + ")";
  // Choice rules, kind by kind: who may (or must) make a kind, and who must never.
  std::map<std::string, std::set<std::string>> may, never;
  std::map<std::string, std::vector<std::string>> words;
  for (const auto& s : thesmos::statements::of(c)) {
    if (s.deontic == "must never") never[s.aim].insert(s.attribute);
    else may[s.aim].insert(s.attribute);
    words[s.aim].push_back(s.text());
    if (s.deontic == "must" && !s.trigger.empty())
      out.unread.push_back(group + ": \"" + s.text() + "\" is a duty called for by another act and due within a term, measured by thesmos's norms and not as a constraint on one act");
  }
  std::set<std::string> kinds;
  for (const auto& [k, _] : may) kinds.insert(k);
  for (const auto& [k, _] : never) kinds.insert(k);
  for (const auto& k : kinds) {
    nn::Carrier carrier;
    carrier.id = group + " · choice · " + k + tag;
    carrier.text = detail::joined(words[k], " ");
    carrier.from = from, carrier.until = until;
    if (may.count(k) && !may[k].count("anyone"))
      carrier.readings.push_back(detail::constraint(group, k, {}, nn::Requirement{"position", may[k], false}));
    if (never.count(k)) {
      if (never[k].count("anyone")) out.unread.push_back(group + ": no one may make " + k + ", which no constraint on who makes it states");
      else carrier.readings.push_back(detail::constraint(group, k, {}, nn::Requirement{"position", never[k], true}));
    }
    if (carrier.readings.empty()) continue;  // "anyone may": no constraint
    out.carriers.push_back(std::move(carrier));
    out.models.push_back("choice rules");
  }
  // Norms of access, aim by aim and object by object.
  struct Group {
    std::map<std::string, std::set<std::string>> permitted;  // feature -> values
    std::vector<const ho::Norm*> forbidding, all;
    bool anyone = false;
  };
  std::map<std::pair<std::string, std::string>, Group> by;  // (aim, holding or "") -> norms
  for (const auto& n : c.holdings.norms) {
    const std::string aim(ho::word(n.aim));
    if (n.object.over == ho::Over::kind) {
      out.unread.push_back(group + ": \"" + ho::text(n) + "\" binds a kind of holding, which an act names by its holding");
      continue;
    }
    if (n.deontic == ho::Deontic::must) {
      out.unread.push_back(group + ": \"" + ho::text(n) + "\" is a duty with no act that calls for it");
      continue;
    }
    Group& g = by[{aim, n.object.over == ho::Over::holding ? n.object.value : std::string()}];
    g.all.push_back(&n);
    std::string feature, value;
    if (n.attribute.who == ho::Who::anyone) {
      if (n.permits()) g.anyone = true;
      else out.unread.push_back(group + ": \"" + ho::text(n) + "\" forbids everyone, which no constraint on who acts states");
      continue;
    }
    if (!detail::attribute_literal(n.attribute, feature, value)) {
      out.unread.push_back(group + ": \"" + ho::text(n) + "\" binds a role or a party named, which an act's features do not carry");
      continue;
    }
    if (n.permits()) g.permitted[feature].insert(value);
    else g.forbidding.push_back(&n);
    if (!n.conditions.none()) out.unread.push_back(group + ": \"" + ho::text(n) + "\" is read without its conditions (a mandate, a quota, a need, purposes or transmission)");
  }
  for (const auto& [key, g] : by) {
    const auto& [aim, holding] = key;
    nn::Carrier carrier;
    carrier.id = group + " · access · " + aim + (holding.empty() ? "" : " · " + holding) + tag;
    std::vector<std::string> texts;
    for (const ho::Norm* n : g.all) texts.push_back(ho::text(*n));
    carrier.text = detail::joined(texts, " ");
    carrier.from = from, carrier.until = until;
    if (!g.anyone && g.permitted.size() == 1) {
      const auto& [feature, values] = *g.permitted.begin();
      carrier.readings.push_back(detail::constraint(group, aim, holding, nn::Requirement{feature, values, false}));
    } else if (!g.anyone && g.permitted.size() > 1) {
      out.unread.push_back(group + ": who may " + aim + (holding.empty() ? "" : " the " + holding) + " is a choice among features (positions and kinds of party), which one requirement does not state");
    }
    for (const ho::Norm* n : g.forbidding) {
      if (!g.permitted.empty() || g.anyone) {
        out.unread.push_back(group + ": \"" + ho::text(*n) + "\" is decided against a permission by specificity, which one requirement does not state");
        continue;
      }
      std::string feature, value;
      detail::attribute_literal(n->attribute, feature, value);
      carrier.readings.push_back(detail::constraint(group, aim, holding, nn::Requirement{feature, {value}, true}));
    }
    if (carrier.readings.empty()) continue;
    out.carriers.push_back(std::move(carrier));
    out.models.push_back("norms of access");
  }
  return out;
}

// ---- Versions of the charters over the record ------------------------------------------------------------------------------------------

struct Version {
  std::string group;
  long long from = 0, until = -1;   // indexes of the society's record
  std::size_t place = 0;            // the place in the group's chronicle of the act that made it the charter in force; 0 at the founding
  std::string digest;               // of what the carriers read: the choice rules' statements and the norms of access in words
  cn::Constitution rules;
};

namespace detail {

inline std::string reading_digest(const cn::Constitution& c) {
  std::string t;
  for (const auto& s : thesmos::statements::of(c)) t += s.text() + "\n";
  for (const auto& n : c.holdings.norms) t += ho::text(n) + "\n";
  return archeion::fixity::sha256_hex(t);
}

}  // namespace detail

// The versions of each group's charter over the society's record: at its founding, and after every act that changed what its carriers
// read. An amending act is judged under the version it amends; the new version is in force from the next event of the society's record.
inline std::vector<Version> versions(const ev::Record& r, const std::vector<ev::Source>& sources, std::vector<std::string>* notes = nullptr) {
  std::vector<Version> out;
  for (const auto& src : sources) {
    if (!src.state) continue;
    const std::string g = src.state->community;
    std::map<std::size_t, long long> index;  // place -> index in the society's record
    long long first = -1;
    for (const auto& e : r.events) {
      if (e.group != g) continue;
      if (first < 0) first = static_cast<long long>(e.index);
      if (e.place) index[e.place] = static_cast<long long>(e.index);
    }
    if (first < 0) first = 0;
    if (!src.parties || !src.founding) {
      if (notes) notes->push_back("the charter of " + g + " is read as it stands at the end of its record, without its founding: its amendments are not read");
      out.push_back(Version{g, first, -1, 0, detail::reading_digest(src.state->rules), src.state->rules});
      continue;
    }
    ch::State t(*src.parties, *src.founding);
    Version v{g, first, -1, 0, detail::reading_digest(t.rules), t.rules};
    for (std::size_t k = 0; k < src.state->acts.size(); k++) {
      ch::step(t, src.state->acts[k]);
      const std::string d = detail::reading_digest(t.rules);
      if (d == v.digest) continue;
      const auto at = index.find(k + 1);
      const long long next = at == index.end() ? v.from : at->second + 1;
      v.until = next;
      out.push_back(v);
      v = Version{g, next, -1, k + 1, d, t.rules};
    }
    out.push_back(std::move(v));
  }
  return out;
}

// ---- Rules-in-form and rules-in-use --------------------------------------------------------------------------------------------------

struct Options {
  nn::Options levels;
  nn::Search search;
  bool discover = true;
  Options() {
    search.situation_features = {"group", "kind", "author kind", "member", "holding"};
    search.requirement_features = {"position", "author kind", "member"};
  }
};

struct Rule {
  nn::Carrier carrier;
  std::string group, model;
  std::vector<nn::Profile> profiles;  // one for each of its readings
};

struct Use {
  nn::Found found;
  nn::Profile profile;
  std::string standing;  // written as such, inside a rule, broader than a rule, unwritten
  std::string carrier;   // the carrier it stands in that relation to, if any
};

struct Order {
  Reading reading;
  std::vector<Version> versions;
  std::vector<Rule> form;
  std::vector<Use> use;
  std::vector<std::string> unread, notes;
  std::vector<nn::Carrier> carriers() const {
    std::vector<nn::Carrier> out;
    for (const auto& r : form) out.push_back(r.carrier);
    return out;
  }
};

inline Order read(const ev::Record& r, const std::vector<ev::Source>& sources, const Options& o = {}) {
  Order out;
  out.reading = read_record(r);
  out.notes = out.reading.notes;
  out.versions = versions(r, sources, &out.notes);
  std::set<std::string> unread;
  std::size_t n = 0;
  std::map<std::string, std::size_t> count;  // versions per group
  for (const auto& v : out.versions) count[v.group]++;
  std::map<std::string, std::size_t> seen;
  for (const auto& v : out.versions) {
    const std::size_t which = ++seen[v.group];
    const std::string tag = count[v.group] > 1 ? "version " + std::to_string(which) + (v.place ? ", from act " + std::to_string(v.place) : ", at the founding") : std::string();
    const Carried c = carriers_of(v.rules, v.group, v.from, v.until, tag);
    for (std::size_t k = 0; k < c.carriers.size(); k++) out.form.push_back(Rule{c.carriers[k], v.group, c.models[k], {}});
    for (const auto& u : c.unread) unread.insert(u);
    n += c.carriers.size();
  }
  out.unread.assign(unread.begin(), unread.end());
  const auto carriers = out.carriers();
  for (auto& rule : out.form) {
    // A carrier's readings are profiled where it was in force: the events outside its span are left out by a record cut to the span.
    nn::Record span;
    for (const auto& e : out.reading.record.events)
      if (rule.carrier.in_force_at(e.index)) span.events.push_back(e);
    std::vector<nn::Carrier> mine = {rule.carrier};
    for (const auto& c : rule.carrier.readings) rule.profiles.push_back(nn::profile(span, c, mine, o.levels));
  }
  if (o.discover) {
    // Group by group: each group's events alone, its situations found among them and then bound to the group, so that a constraint found
    // is a rule of that group's conduct and is compared with that group's charter (Holm's adjustment is made within each group).
    nn::Search search = o.search;
    std::erase(search.situation_features, std::string("group"));
    for (const auto& g : r.groups) {
      nn::Record mine;
      for (const auto& e : out.reading.record.events)
        if (e.has("group", g)) mine.events.push_back(e);
      if (mine.events.empty()) continue;
      for (auto f : nn::discover(mine, search)) {
      if (!f.confirmed) continue;
      f.constraint.situation.all.push_back({"group", g});
      f.constraint.situation.normalise();
      f.constraint.id = f.constraint.text();
      Use u;
      u.found = f;
      u.profile = nn::profile(out.reading.record, f.constraint, carriers, o.levels);
      u.standing = "unwritten";
      int best = 0;  // same 3, narrower 2, broader 1
      for (const auto& link : u.profile.carriers) {
        if (link.in_force <= 0) continue;  // a carrier never in force where the constraint applied
        const int rank = link.relation == nn::Relation::same ? 3 : link.relation == nn::Relation::narrower ? 2 : link.relation == nn::Relation::broader ? 1 : 0;
        if (rank > best) best = rank, u.carrier = link.carrier;
      }
      u.standing = best == 3 ? "written as such" : best == 2 ? "inside a rule" : best == 1 ? "broader than a rule" : "unwritten";
      out.use.push_back(std::move(u));
      }
    }
  }
  return out;
}

}  // namespace communities::norms
