// The society's event spacetime: its record of events as a 2-complex whose faces carry spins, each event's details encoded in the spins
// of the faces it opens (ADR 0207; morphe's decision 0023).
//
// The complex. The record (record.hpp) is a record of encounters: its events in order; the participants (every party and every group)
// present at each, its attendants; and a pair for each two participants that attend one event together, meeting at every event both
// attend. Closed at the moment it is read (every participant present, every pair meeting), its worldline complex (morphe) has the events
// and the moment as vertices, each participant's segments between consecutive events it attends as edges, and as faces the lenses,
// each the life of a pair's relation between two consecutive meetings. This is the design note of 2026-11-04 read for a society:
// participants are its couplings, a pair's relation its primitive, an event a vertex. Participants are ordered parties first, by name,
// then groups depth first, so that in a pair of a party and a group the party is first.
//
// The spins. By morphe's Proposition 1 each face begins at one meeting and every meeting before the moment begins one face. A face's spin
// is a set of atoms of the society's code (an element of ℤ₂^N, N the number of atoms, which also indexes a character of it), the union of
//   what its opening event was, as it concerns the pair:  kind=<its kind>, outcome=<admitted, refused or observed>, force=<the force of
//     its kind, for an act>, in=<its group>, first=<the first participant's role at it>, second=<the second's>;
//   what the pair's relation was after it, until the next meeting, each atom directed from the first participant (→) or from the second
//     (←): holds=<a position the one holds in the other, a group>, within (the one was formed within the other), recognises=<the level
//     at which the one recognises the other>, controls (the one controls the other, an operative).
// The code is the set of atoms the faces use, sorted, so that a spin decodes without any table but the code itself.
//
// Proposition S1 (faithfulness): every event that joins at least two participants is recovered from the spins of the faces it opens: its
// kind, outcome, force and group from any of them, and each attendant's role from the faces it shares with the others. An event with one
// attendant opens no face; such events are counted (`unpaired`) and kept on their vertices.
// Proposition S2 (no change without an event): along a pair, the relation atoms change only at meetings that are admitted acts; a refused
// request or an observation leaves them as they were (the jump at it has no relation atom).
// Proposition S3 (the network of a moment is the state of the society): cut after any event of the record, the links between a party and
// a group carry, as →holds atoms, exactly the positions the party holds in the group after the group's last act up to the cut; and every
// party holding a position there is linked to its group. This follows from the attendance of every affected party (record.hpp): a
// relation changes only at an event its two ends attend, so the last face of the pair opened at or before t carries it.
// The defect of a node (morphe's Proposition 2) is the ⊕ of its links' spins: at a group, for instance, the atom →holds=member is in the
// defect exactly when an odd number of its links carry it. The spins are a 2-cycle (a spin foam whose Gauss law holds at every edge)
// exactly when every network is admissible; a society's record need not be one, and the defects say where and in which atoms it is not.
//
// Remark. The design note of 2026-11-04 holds that spins are modes of a primitive's state under the symmetry of its dynamics, and that an
// event's category is a rule (its §3). Here, at the infrastructure's request, the spins encode the record's details: a labelling, faithful
// and exact, on which the modes, the amplitudes and the selection rules of that note can later be computed. What is built is kinematic.

#pragma once

#include <communities/events/record.hpp>

#include <morphe/topology/spins.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace communities::events {

namespace mt = morphe::topology;

struct Participant {
  std::string name, kind;  // person, organisation, operative or group
};

struct Spacetime {
  std::vector<Participant> participants;
  std::map<std::string, std::size_t> index;      // participant -> its place
  mt::Encounters encounters;                     // closed at its moment
  mt::WorldlineComplex W;
  std::vector<std::string> atoms;                // the code
  std::vector<mt::Spin> spins;                   // a spin for each face (W.lenses)
  std::vector<long long> turn;                   // each vertex's turn, its group's own; the moment's is the last event's
  std::vector<std::string> when;                 // each vertex's instant; the moment's is the last event's
  std::map<std::pair<std::size_t, std::size_t>, std::string> role_of;  // (vertex, participant) -> its role there
  std::vector<std::vector<std::size_t>> opened_at;                     // vertex -> the faces its meetings open
  std::vector<std::size_t> unpaired;             // events (vertices) with one attendant
  std::size_t moment = 0;                        // the last vertex
  long long euler() const { return static_cast<long long>(W.cw.vertices) - static_cast<long long>(W.cw.edges.size()) + static_cast<long long>(W.cw.faces.size()); }
  std::vector<std::string> decode(const mt::Spin& s) const {
    std::vector<std::string> out;
    for (std::size_t a : s) out.push_back(atoms.at(a));
    return out;
  }
  // The spin network just after the event v of the record (the cut between v and the next vertex).
  mt::SpinNetwork after(std::size_t v) const {
    if (v >= moment) throw std::invalid_argument("communities::events: the record has no event " + std::to_string(v));
    return mt::cut(encounters, W, spins, atoms.size(), v);
  }
  // The last event at or before an instant (the node's clock, which the groups share), or −1 where none.
  long long event_at(const std::string& instant) const {
    long long v = -1;
    for (std::size_t k = 0; k < moment; k++)
      if (!when[k].empty() && when[k] <= instant) v = static_cast<long long>(k);
    return v;
  }
};

namespace detail {
inline std::string outcome_word(const Event& e) { return e.source == "act" ? "admitted" : e.source; }
}  // namespace detail

inline Spacetime build(const Record& r) {
  Spacetime S;
  // Participants: parties first by name, then groups in the record's order.
  std::set<std::string> named;
  for (const auto& e : r.events)
    for (const auto& a : e.attendants) named.insert(a.who);
  std::vector<std::string> parties, groups;
  for (const auto& n : named) {
    const auto it = r.kinds.find(n);
    if (it != r.kinds.end() && it->second == "group") continue;
    parties.push_back(n);
  }
  for (const auto& g : r.groups)
    if (named.count(g)) groups.push_back(g);
  for (const auto& n : named)
    if (r.kinds.count(n) && r.kinds.at(n) == "group" && std::find(groups.begin(), groups.end(), n) == groups.end()) groups.push_back(n);
  for (const auto& p : parties) S.index[p] = S.participants.size(), S.participants.push_back({p, r.kinds.count(p) ? r.kinds.at(p) : "party"});
  for (const auto& g : groups) S.index[g] = S.participants.size(), S.participants.push_back({g, "group"});
  const std::size_t P = S.participants.size();

  // The record of encounters.
  mt::Encounters E;
  E.participants = P;
  std::map<std::pair<std::size_t, std::size_t>, std::size_t> pair_of;
  for (const auto& e : r.events) {
    const std::size_t v = E.present.size();
    std::vector<std::size_t> here;
    for (const auto& a : e.attendants) {
      here.push_back(S.index.at(a.who));
      S.role_of[{v, S.index.at(a.who)}] = a.role;
    }
    std::sort(here.begin(), here.end());
    for (std::size_t i = 0; i < here.size(); i++)
      for (std::size_t j = i + 1; j < here.size(); j++) {
        const auto key = std::make_pair(here[i], here[j]);
        auto it = pair_of.find(key);
        if (it == pair_of.end()) it = pair_of.emplace(key, E.pairs.size()).first, E.pairs.push_back({here[i], here[j], {}});
        E.pairs[it->second].meetings.push_back(v);
      }
    if (here.size() < 2) S.unpaired.push_back(v);
    E.present.push_back(std::move(here));
    S.turn.push_back(e.turn), S.when.push_back(e.when);
  }
  S.encounters = mt::closed(E);
  S.moment = r.events.size();
  S.turn.push_back(r.events.empty() ? 0 : r.events.back().turn), S.when.push_back(r.events.empty() ? std::string() : r.events.back().when);
  S.W = mt::worldline_complex(S.encounters);

  // The relations as they stand after each event, carried in the record's order.
  std::map<std::pair<std::string, std::string>, std::set<std::string>> holds;  // (party, group) -> positions
  std::set<std::pair<std::string, std::string>> within;                        // (group, the group it was formed within)
  std::map<std::pair<std::string, std::string>, std::string> recognises;       // (group, group) -> level
  auto relation = [&](const std::string& x, const std::string& y, std::set<std::string>& into, const char* dir) {
    if (const auto it = holds.find({x, y}); it != holds.end())
      for (const auto& p : it->second) into.insert(std::string(dir) + "holds=" + p);
    if (within.count({x, y})) into.insert(std::string(dir) + "within");
    if (const auto it = recognises.find({x, y}); it != recognises.end() && it->second != "none") into.insert(std::string(dir) + "recognises=" + it->second);
    if (const auto it = r.controllers.find(y); it != r.controllers.end() && it->second == x) into.insert(std::string(dir) + "controls");
  };
  std::vector<std::set<std::string>> face_atoms(S.W.lenses.size());
  S.opened_at.assign(S.encounters.present.size(), {});
  std::map<std::size_t, std::size_t> meeting_k;  // pair -> meetings seen so far
  for (std::size_t v = 0; v < r.events.size(); v++) {
    const Event& e = r.events[v];
    for (const auto& [p, ps] : e.wrote) holds[{p, e.group}] = {ps.begin(), ps.end()};
    for (const auto& a : e.attendants)
      if (a.role == "formed") within.insert({a.who, e.group});
    for (const auto& [g, level] : e.recognitions) recognises[{e.group, g}] = level;
    if (e.place == 1)
      if (const auto it = r.within.find(e.group); it != r.within.end()) within.insert({e.group, it->second});
    const auto& here = S.encounters.present[v];
    for (std::size_t i = 0; i < here.size(); i++)
      for (std::size_t j = i + 1; j < here.size(); j++) {
        const std::size_t p = pair_of.at({here[i], here[j]});
        const std::size_t k = meeting_k[p]++;
        const std::size_t f = mt::opened(S.W, p, k);
        S.opened_at[v].push_back(f);
        auto& A = face_atoms[f];
        A.insert("kind=" + e.kind), A.insert("outcome=" + detail::outcome_word(e)), A.insert("in=" + e.group);
        if (!e.force.empty()) A.insert("force=" + e.force);
        A.insert("first=" + S.role_of.at({v, here[i]})), A.insert("second=" + S.role_of.at({v, here[j]}));
        const std::string& x = S.participants[here[i]].name;
        const std::string& y = S.participants[here[j]].name;
        relation(x, y, A, "→");
        relation(y, x, A, "←");
      }
  }
  std::set<std::string> code;
  for (const auto& A : face_atoms) code.insert(A.begin(), A.end());
  S.atoms.assign(code.begin(), code.end());
  std::map<std::string, std::size_t> atom_of;
  for (std::size_t a = 0; a < S.atoms.size(); a++) atom_of[S.atoms[a]] = a;
  S.spins.resize(face_atoms.size());
  for (std::size_t f = 0; f < face_atoms.size(); f++) {
    for (const auto& x : face_atoms[f]) S.spins[f].push_back(atom_of.at(x));
    std::sort(S.spins[f].begin(), S.spins[f].end());
  }
  return S;
}

// An event read back from the spins of the faces it opens (Proposition S1): its kind, outcome, force and group, and each attendant's
// role; empty where it opens no face or where the faces disagree.
struct Decoded {
  std::string kind, outcome, force, group;
  std::map<std::string, std::string> roles;
  bool consistent = true;
};
inline Decoded decode_event(const Spacetime& S, std::size_t v) {
  Decoded d;
  auto take = [&](std::string& into, const std::string& value) {
    if (into.empty()) into = value;
    else if (into != value) d.consistent = false;
  };
  for (std::size_t f : S.opened_at.at(v)) {
    const auto& pr = S.encounters.pairs[S.W.lenses[f].pair];
    {
      std::string kind, outcome, force, group, first, second;
      for (const auto& atom : S.decode(S.spins[f])) {
        const auto eq = atom.find('=');
        const std::string key = atom.substr(0, eq), value = eq == std::string::npos ? std::string() : atom.substr(eq + 1);
        if (key == "kind") kind = value;
        else if (key == "outcome") outcome = value;
        else if (key == "force") force = value;
        else if (key == "in") group = value;
        else if (key == "first") first = value;
        else if (key == "second") second = value;
      }
      take(d.kind, kind), take(d.outcome, outcome), take(d.group, group);
      if (!force.empty()) take(d.force, force);
      take(d.roles[S.participants[pr.a].name], first), take(d.roles[S.participants[pr.b].name], second);
    }
  }
  return d;
}

}  // namespace communities::events
