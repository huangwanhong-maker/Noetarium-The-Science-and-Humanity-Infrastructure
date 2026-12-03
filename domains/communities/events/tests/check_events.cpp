// Checks of the society's record of events and its spin-labelled spacetime (ADR 0207).
//
// A society made the whole way: a host founded by its keeper, whose residents hold their place for a term of three turns; residents
// entering through episodes of conduct, one directly; a request refused (a party the host does not know), a request by an operative
// with no mandate refused, a reading observed; a community petitioned for within the host, consented to, admitted by the registrar and
// founded in a record of its own from its certificate; within it a working group formed as of right; a refusal and a reading there; and
// a report of the registrar's at turn 6 whose settlement ends the residents' places, none of them named. Checked on it: the record's
// events (Proposition E1: every act once, every episode once, an act with the episode that constituted it as one event), its order
// (E2: each group's own order, each group after the act that admitted it), its seal independent of the order the records are given and
// changed by one more episode (E3), the attendants (the group formed attending its admission, the upstream group its founding, the
// residents whose places ended attending the report that ended them, unnamed), the selection of a party's events; the spacetime's faces
// one for each meeting, every event that joins two read back from its spins (S1), relations that change only at admitted acts (S2), the
// network after every event carrying exactly the positions each group's record gives (S3), and a group's defect in an atom exactly when
// an odd number of its links carry it. Then E1–E3 and S1–S3 on random societies of several groups, each on a clock of turns of its own.

#include <communities/events/record.hpp>
#include <communities/events/spacetime.hpp>
#include <communities/forms/forms.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace communities;
using thesmos::acts::Act;
using thesmos::chronicle::State;
using thesmos::kernel::Parties;
namespace ch = thesmos::chronicle;
namespace cn = thesmos::constitutions;
namespace js = symploke::jsonld;
namespace ev = communities::events;
namespace mt = morphe::topology;
using Holders = std::vector<std::pair<std::string, std::string>>;

namespace {
std::string slurp(const std::string& path) {
  std::ifstream in(path);
  std::stringstream s;
  s << in.rdbuf();
  return s.str();
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
int clock_ = 0;
std::string tick() {
  char b[40];
  const int n = clock_++;
  std::snprintf(b, sizeof b, "2026-12-03T%02d:%02d:%02dZ", 10 + n / 3600, (n / 60) % 60, n % 60);
  return b;
}
Act act(std::string author, std::string kind, long long turn, std::map<std::string, std::string> fields = {}) {
  Act a;
  a.author = std::move(author), a.kind = std::move(kind), a.turn = turn, a.fields = std::move(fields), a.when = tick();
  return a;
}
thesmos::behaviour::Episode ep(const std::string& party, const std::string& group, const std::string& operation, const std::string& kind, long long turn) {
  thesmos::behaviour::Episode e;
  e.party = party, e.community = group, e.node = "test-node", e.operation = operation, e.kind = kind.empty() ? "conduct" : "request", e.turn = turn;
  if (!kind.empty()) e.features["act"] = kind;
  return e;
}
const char* kPersons =
    R"({"id": "keeper", "kind": "person"}, {"id": "ana", "kind": "person"}, {"id": "ben", "kind": "person"}, {"id": "cy", "kind": "person"}, {"id": "bot", "kind": "operative", "controller": "ana", "provider": "a provider"})";
std::string parties_with(const std::vector<std::string>& groups) {
  std::string p = std::string("[") + kPersons;
  for (const auto& g : groups) p += R"(, {"id": ")" + g + R"(", "kind": "group"})";
  return p + "]";
}
// A petition, consented to by its other founders; the reason of the first refusal, or nothing.
std::string petition(State& up, const std::string& id, const std::string& kind, const std::string& name, const std::string& charter, const Holders& holders, long long turn) {
  Act a = act(holders.front().first, "request", turn, {{"type", "formation"}, {"id", id}, {"kind", kind}, {"name", name}, {"charter", charter}});
  a.holders = holders;
  if (const auto o = ch::step(up, a); !o.admitted) return "petition: " + o.reason;
  for (std::size_t k = 1; k < holders.size(); k++)
    if (holders[k].first != holders.front().first)
      if (const auto o = ch::step(up, act(holders[k].first, "attest", turn, {{"formation", id}})); !o.admitted) return "consent: " + o.reason;
  return {};
}
// The group a certificate founds, in a record of its own from an empty registry.
std::unique_ptr<State> born(const State& up, const std::string& name, const cn::Constitution& founding, std::string* why) {
  const auto cert = ch::certificate(up, name);
  if (!cert) return *why = "no certificate", nullptr;
  auto s = std::make_unique<State>(Parties{}, founding);
  Act f = act(cert->within, "found", 0, {{"community", name}, {"formed within", cert->within}, {"certificate", ch::written(*cert)}, {"parties", parties_with({cert->within, name})}});
  f.holders = cert->holders;
  if (const auto o = ch::step(*s, f); !o.admitted) return *why = o.reason, nullptr;
  return s;
}
// The positions each party holds in a group after its first `n` acts, by a fresh fold.
std::map<std::string, std::set<std::string>> held_after(const ev::Source& src, std::size_t n) {
  State t(*src.parties, *src.founding);
  for (std::size_t k = 0; k < n; k++) ch::step(t, src.state->acts[k]);
  std::map<std::string, std::set<std::string>> out;
  for (const auto& [key, since] : t.positions) out[key.first].insert(key.second);
  return out;
}

struct Checked {
  bool e1 = true, e2 = true, s1 = true, s2 = true, s3 = true, faces = true;
  std::string why;
};
void fail(Checked& c, bool& which, const std::string& why) {
  if (which && c.why.empty()) c.why = why;
  which = false;
}

// E1, E2, the faces, S1, S2 and S3 on a record and its spacetime; S3 at every cut, or at `cuts` cuts drawn by `rng`.
Checked check_all(const std::vector<ev::Source>& sources, const ev::Record& r, const ev::Spacetime& S, calx::random::Stream* rng = nullptr, int cuts = 0) {
  Checked c;
  // E1.
  std::size_t acts = 0, episodes = 0, unconstituted = 0;
  std::map<std::string, int> seen_seal, seen_episode;
  for (const auto& src : sources) {
    acts += src.state->acts.size();
    if (!src.conduct) continue;
    const auto& J = src.conduct->journal.entries;
    for (std::size_t k = 0; k < J.size(); k++)
      if (J[k].what == "episode") {
        episodes++;
        if (!(k + 1 < J.size() && has(J[k + 1].about, "\x1eseal:"))) unconstituted++;
      }
  }
  for (const auto& e : r.events) {
    if (!e.seal.empty()) seen_seal[e.seal]++;
    if (!e.episode.empty()) seen_episode[e.episode]++;
  }
  if (r.events.size() != acts + unconstituted) fail(c, c.e1, "events " + std::to_string(r.events.size()) + " for " + std::to_string(acts) + " acts and " + std::to_string(unconstituted) + " episodes with no act");
  for (const auto& src : sources) {
    for (const auto& en : src.state->journal.entries)
      if (seen_seal[en.seal] != 1) fail(c, c.e1, "an act of " + src.state->community + " is not in the record once");
    if (src.conduct)
      for (const auto& en : src.conduct->journal.entries)
        if (en.what == "episode" && seen_episode[en.seal] != 1) fail(c, c.e1, "an episode of " + src.state->community + " is not in the record once");
  }
  (void)episodes;
  // E2.
  std::map<std::string, std::size_t> last_place, last_entry;
  for (const auto& e : r.events) {
    if (e.place) {
      if (e.place <= last_place[e.group]) fail(c, c.e2, "acts of " + e.group + " out of their order");
      last_place[e.group] = e.place;
    }
    if (e.entry) {
      if (e.entry <= last_entry[e.group]) fail(c, c.e2, "episodes of " + e.group + " out of their order");
      last_entry[e.group] = e.entry;
    }
  }
  for (const auto& src : sources) {
    const auto& o = src.state->origin;
    if (!o.formed) continue;
    long long admitted = -1, first = -1;
    for (const auto& e : r.events) {
      if (e.group == o.within && e.place && src.state && e.attendant(src.state->community) && e.attendant(src.state->community)->role == "formed") admitted = static_cast<long long>(e.index);
      if (e.group == src.state->community && first < 0) first = static_cast<long long>(e.index);
    }
    if (admitted >= 0 && first >= 0 && first < admitted) fail(c, c.e2, src.state->community + " is in the record before the act that admitted it");
  }
  // The faces: one for each meeting before the moment.
  std::size_t meetings = 0;
  for (const auto& p : S.encounters.pairs) meetings += p.meetings.size() - 1;  // each pair's last meeting is the moment
  if (S.W.lenses.size() != meetings) fail(c, c.faces, "faces are not the meetings");
  // S1.
  for (std::size_t v = 0; v < r.events.size(); v++) {
    const auto& e = r.events[v];
    if (e.attendants.size() < 2) continue;
    const auto d = ev::decode_event(S, v);
    bool ok = d.consistent && d.kind == e.kind && d.outcome == (e.source == "act" ? "admitted" : e.source) && d.group == e.group && d.force == e.force &&
              d.roles.size() == e.attendants.size();
    for (const auto& a : e.attendants) ok = ok && d.roles.count(a.who) && d.roles.at(a.who) == a.role;
    if (!ok) fail(c, c.s1, "event " + std::to_string(v) + " (" + e.kind + " in " + e.group + ") is not read back from its spins");
  }
  // S2.
  for (std::size_t p = 0; p < S.encounters.pairs.size(); p++) {
    const auto& pr = S.encounters.pairs[p];
    for (std::size_t k = 1; k + 1 < pr.meetings.size(); k++) {
      const auto& e = r.events[pr.meetings[k]];
      if (e.admitted()) continue;
      for (const auto& atom : S.decode(mt::jump(S.W, S.spins, p, k)))
        if (atom.rfind("→", 0) == 0 || atom.rfind("←", 0) == 0) fail(c, c.s2, "a relation changed at a " + e.source + " event: " + atom);
    }
  }
  // S3.
  std::vector<std::size_t> at;
  if (rng && cuts > 0 && !r.events.empty())
    for (int k = 0; k < cuts; k++) at.push_back(static_cast<std::size_t>(rng->below(r.events.size())));
  else
    for (std::size_t v = 0; v < r.events.size(); v++) at.push_back(v);
  for (std::size_t v : at) {
    const auto net = S.after(v);
    std::map<std::string, std::size_t> acts_up_to;
    for (std::size_t k = 0; k <= v; k++)
      if (r.events[k].place) acts_up_to[r.events[k].group] = std::max(acts_up_to[r.events[k].group], r.events[k].place);
    std::map<std::pair<std::string, std::string>, std::set<std::string>> linked;  // (party, group) -> →holds atoms
    for (const auto& l : net.links) {
      const std::string &a = S.participants[l.a].name, &b = S.participants[l.b].name;
      auto& into = linked[{a, b}];
      for (const auto& atom : S.decode(l.spin))
        if (atom.rfind("→holds=", 0) == 0) into.insert(atom.substr(std::string("→holds=").size()));
    }
    for (const auto& src : sources) {
      const std::string g = src.state->community;
      const auto want = held_after(src, acts_up_to[g]);
      for (const auto& [party, ps] : want) {
        const auto it = linked.find({party, g});
        if (it == linked.end() || it->second != ps) fail(c, c.s3, "after event " + std::to_string(v) + ", " + party + " in " + g + " is not linked with its positions");
      }
      for (const auto& [key, ps] : linked)
        if (key.second == g && !ps.empty() && !want.count(key.first)) fail(c, c.s3, "after event " + std::to_string(v) + ", " + key.first + " is linked to " + g + " with positions it does not hold");
    }
  }
  return c;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const std::string root = COMMUNITIES_DATA;
  const forms::Catalogue catalogue = forms::read(slurp(root + "/forms/data/catalogue.json"));
  js::Json hd = js::parse(slurp(root + "/forms/data/host.json"));
  hd.get("boundary")->get("resident")->set("term", js::Json::num(3, "3"));
  const std::string host_text = js::dump(hd);
  const cn::Constitution host_founding = cn::read(host_text);
  const Parties none;

  // ---- The worked society ----
  State host(none, host_founding);
  ch::Conduct hostc, commc;
  std::string why;
  {
    Act f = act("keeper", "found", 0, {{"community", "host"}, {"parties", parties_with({"host"})}});
    f.holders = {{"keeper", "registrar"}};
    if (const auto o = ch::step(host, f); !o.admitted) why = "founding: " + o.reason;
    for (const char* p : {"ana", "ben"})
      if (const auto c = ch::constitute(host, hostc, ep(p, "host", "act", "join", 1), act(p, "join", 1, {{"position", "resident"}})); !c.admitted) why = std::string(p) + " joins: " + c.reason;
    ch::step(host, act("cy", "join", 1, {{"position", "resident"}}));
    ch::constitute(host, hostc, ep("dee", "host", "act", "join", 1), act("dee", "join", 1, {{"position", "resident"}}));
    ch::constitute(host, hostc, ep("bot", "host", "act", "join", 1), act("bot", "join", 1, {{"position", "resident"}}));
    ch::observe(hostc, ep("ben", "host", "read", "", 1), tick());
  }
  const forms::Form& cf = *catalogue.find("community");
  const std::string comm_text = forms::instantiate(slurp(root + "/" + cf.charter), "the community");
  const cn::Constitution comm_founding = cn::read(comm_text);
  if (why.empty()) why = petition(host, "f-1", "community", "the community", comm_text, forms::first_holders(cf, "ana", {"ben"}), 2);
  if (why.empty())
    if (const auto o = ch::constitute(host, hostc, ep("keeper", "host", "act", "answer", 2), act("keeper", "answer", 2, {{"id", "f-1"}, {"outcome", "admitted"}})); !o.admitted)
      why = "admission: " + o.reason;
  std::unique_ptr<State> community = why.empty() ? born(host, "the community", comm_founding, &why) : nullptr;
  const forms::Form& wg = *catalogue.find("working group");
  const std::string wg_text = forms::instantiate(slurp(root + "/" + wg.charter), "the indexers", "To index the library by the end of the term.");
  const cn::Constitution wg_founding = cn::read(wg_text);
  std::unique_ptr<State> indexers;
  if (community) {
    ch::constitute(*community, commc, ep("cy", "the community", "act", "admit", 1), act("cy", "admit", 1, {{"party", "cy"}, {"position", "member"}}));
    if (why.empty()) why = petition(*community, "w-1", "working group", "the indexers", wg_text, {{"ana", "convener"}, {"ben", "member"}}, 1);
    if (why.empty()) indexers = born(*community, "the indexers", wg_founding, &why);
    ch::observe(commc, ep("ana", "the community", "read", "", 1), tick());
  }
  if (why.empty())
    if (const auto o = ch::step(host, act("keeper", "report", 6, {{"formed", "the community"}, {"status", "founded"}})); !o.admitted) why = "report: " + o.reason;
  if (!why.empty() || !community || !indexers) {
    s.require("the worked society is made: a host, a community petitioned for and born, a working group formed within it", false, why);
    return s.done();
  }
  s.require("the worked society is made: a host, a community petitioned for, admitted and born from its certificate, a working group formed within it as of right", true);

  const std::vector<ev::Source> sources = {{&host, &hostc, &none, &host_founding}, {community.get(), &commc, &none, &comm_founding}, {indexers.get(), nullptr, &none, &wg_founding}};
  const ev::Record r = ev::read(sources);
  s.require("the society's record is read from the three groups' series and replayed act by act, every replayed act sealing as recorded", r.faults.empty() && r.replayed,
            r.faults.empty() ? std::string() : r.faults.front());
  s.require("its groups are ranked depth first from the root: the host, the community, the indexers",
            r.groups == std::vector<std::string>{"host", "the community", "the indexers"}, r.groups.empty() ? "" : r.groups.front());
  const ev::Spacetime S = ev::build(r);
  const Checked c = check_all(sources, r, S);
  s.require("Proposition E1: every admitted act of the three chronicles is in the record once, every episode of the two journals once, an act and the episode "
            "that constituted it as one event (" + std::to_string(r.events.size()) + " events)",
            c.e1, c.why);
  s.require("Proposition E2: each group's acts and episodes in their own order, the community after the registrar's admission of it, the indexers after the "
            "community's",
            c.e2, c.why);
  {
    const ev::Event *refused = nullptr, *by_bot = nullptr, *read = nullptr, *admission = nullptr, *founding = nullptr, *report = nullptr;
    for (const auto& e : r.events) {
      if (e.source == "refused" && e.author == "dee") refused = &e;
      if (e.source == "refused" && e.author == "bot") by_bot = &e;
      if (e.source == "observed" && e.group == "host") read = &e;
      if (e.group == "host" && e.kind == "answer") admission = &e;
      if (e.group == "the community" && e.place == 1) founding = &e;
      if (e.group == "host" && e.kind == "report") report = &e;
    }
    s.require("a request the host refused (a party it does not know asking to enter) is an event of the record, of kind join, with its reason; so is an "
              "operative's request with no mandate; a reading is an observed event",
              refused && refused->kind == "join" && !refused->reason.empty() && by_bot && !by_bot->reason.empty() && read && read->kind == "read",
              refused ? refused->reason : "no refused event");
    s.require("the registrar's admission is attended by the group it admitted (formed), the community's founding by the host that founds it and by its first holders",
              admission && admission->attendant("the community") && admission->attendant("the community")->role == "formed" && founding && founding->attendant("host") &&
                  founding->attendant("ana") && founding->attendant("ana")->role == "holder",
              admission ? std::to_string(admission->attendants.size()) : "no admission");
    bool affected = report != nullptr;
    for (const char* p : {"ana", "ben", "cy"})
      affected = affected && report->attendant(p) && report->attendant(p)->role == "affected" && report->wrote.count(p) && report->wrote.at(p).empty();
    s.require("the registrar's report at turn 6 settles the residents' term of three turns: ana, ben and cy, none of them named, attend it as affected, each left "
              "holding nothing",
              affected, report ? std::to_string(report->wrote.size()) + " parties written" : "no report");
    const auto mine = ev::select(r, "ana", "", "");
    bool all_ana = !mine.empty();
    for (const auto* e : mine) all_ana = all_ana && e->attendant("ana");
    s.require("a party's events are selected from the record in its order: ana attends " + std::to_string(mine.size()), all_ana && mine.size() < r.events.size());
  }
  {
    const std::vector<ev::Source> reversed(sources.rbegin(), sources.rend());
    const ev::Record r2 = ev::read(reversed);
    ch::Conduct more = hostc;
    ch::observe(more, ep("cy", "host", "read", "", 6), tick());
    const ev::Record r3 = ev::read({{&host, &more, &none, &host_founding}, sources[1], sources[2]});
    bool prefix = r3.events.size() == r.events.size() + 1;
    for (std::size_t k = 0; prefix && k < r.events.size(); k++) prefix = r3.events[k].digest == r.events[k].digest;
    s.require("Proposition E3: the record read from the series given in the reverse order has the same head and root; one more reading in the host's journal "
              "changes the head, the events before it unchanged",
              r2.head() == r.head() && r2.root == r.root && r3.head() != r.head() && prefix && archeion::fixity::verify(r.journal).holds());
  }
  s.require("the spacetime: a face for each meeting before the moment (" + std::to_string(S.W.lenses.size()) + " faces over " + std::to_string(S.participants.size()) +
                " participants, χ = " + std::to_string(S.euler()) + ", a code of " + std::to_string(S.atoms.size()) + " atoms)",
            c.faces && S.W.cw.faces.size() == S.W.lenses.size());
  s.require("Proposition S1: every event that joins two participants is read back from the spins of the faces it opens: its kind, outcome, force and group, and "
            "each attendant's role",
            c.s1, c.why);
  s.require("Proposition S2: along every pair, the relation atoms change only at admitted acts: a refused request or a reading leaves them as they were", c.s2, c.why);
  s.require("Proposition S3: after every event, the links between a party and a group carry exactly the positions the group's record gives at that point, and "
            "every holder is linked",
            c.s3, c.why);
  {
    // Defects: at every cut, the host's defect holds →holds=resident exactly when an odd number of its links carry it; and the defect is the
    // boundary of the spins on the host's segment (morphe's Proposition 2).
    bool parity = true, boundary = true;
    const auto bd = mt::boundary(S.encounters, S.W, S.spins, S.atoms.size());
    const auto atom = std::find(S.atoms.begin(), S.atoms.end(), "→holds=resident");
    const std::size_t a = static_cast<std::size_t>(atom - S.atoms.begin());
    std::size_t odd = 0;
    for (std::size_t v = 0; v < r.events.size(); v++) {
      const auto net = S.after(v);
      for (const auto& n : net.nodes) {
        boundary = boundary && n.defect == bd[n.segment];
        if (S.participants[n.participant].name != "host" || atom == S.atoms.end()) continue;
        std::size_t carrying = 0;
        for (const auto& l : net.links)
          if ((l.a == n.participant || l.b == n.participant) && std::binary_search(l.spin.begin(), l.spin.end(), a)) carrying++;
        const bool in = std::binary_search(n.defect.begin(), n.defect.end(), a);
        parity = parity && in == (carrying % 2 == 1);
        odd += in;
      }
    }
    s.require("a node's defect is the boundary of the spins on its segment at every cut; the host's defect holds →holds=resident exactly when an odd number of its "
              "links carry it (" + std::to_string(odd) + " cuts odd)",
              atom != S.atoms.end() && parity && boundary);
  }

  {
    // A reader's view: the admitted acts and ben's own requests and readings. Its head is the whole record's; it keeps every act, so its
    // spacetime satisfies S1, S2 and S3; it holds no refusal or reading but ben's. With the host's holders hidden, no link to the host
    // carries a position and no host event writes one.
    const ev::Record v = ev::shown(r, {"act"}, {"ben"});
    std::size_t acts = 0, bens = 0;
    bool only = true;
    for (const auto& e : r.events) acts += e.source == "act", bens += e.source != "act" && e.author == "ben";
    for (std::size_t k = 0; k < v.events.size(); k++) only = only && v.events[k].index == k && (v.events[k].source == "act" || v.events[k].author == "ben");
    const ev::Spacetime SV = ev::build(v);
    const Checked cv = check_all(sources, v, SV);
    s.require("a reader's view (every admitted act, and ben's own " + std::to_string(bens) + " request or reading): numbered again, its head the whole "
                  "record's, its spacetime a face for each meeting with S1, S2 and S3",
              v.events.size() == acts + bens && bens > 0 && only && v.head() == r.head() && v.root == r.root && cv.faces && cv.s1 && cv.s2 && cv.s3,
              cv.faces && cv.s1 && cv.s2 && cv.s3 ? std::string() : cv.why);  // E1 counts the whole record's episodes, which a view leaves out
    const ev::Record h = ev::shown(r, {"act", "refused", "observed"}, {}, {"host"});
    const ev::Spacetime SH = ev::build(h);
    bool none_held = true, other_held = false;
    for (const auto& e : h.events)
      if (e.group == "host") {
        none_held = none_held && e.wrote.empty();
        for (const auto& a : e.attendants) none_held = none_held && a.role != "holder" && a.role != "affected";
      }
    for (std::size_t f = 0; f < SH.W.lenses.size(); f++)
      for (const auto& atom : SH.decode(SH.spins[f])) {
        if (atom.rfind("→holds=", 0) == 0 || atom.rfind("←holds=", 0) == 0) {
          const auto& pr = SH.encounters.pairs[SH.W.lenses[f].pair];
          const bool host_pair = SH.participants[pr.a].name == "host" || SH.participants[pr.b].name == "host";
          none_held = none_held && !host_pair;
          other_held = other_held || !host_pair;
        }
      }
    s.require("with the host's holders hidden from the reader, no host event writes a position or names a holder, and no face to the host carries one; the "
              "community's positions are still carried",
              h.events.size() == r.events.size() && none_held && other_held);
  }

  // ---- Random societies: several groups, each on a clock of turns of its own ----
  {
    calx::random::Stream rng(20261203, 7, 0, 0);
    Checked all;
    bool e3 = true, faults = true;
    std::string first;
    const std::vector<std::string> persons = {"keeper", "ana", "ben", "cy", "bot", "dee"};
    for (int trial = 0; trial < 25; trial++) {
      const std::size_t G = 1 + rng.below(3);
      std::vector<std::unique_ptr<State>> groups;
      std::vector<ch::Conduct> conducts(G);
      std::vector<long long> turns(G, 0);
      for (std::size_t g = 0; g < G; g++) {
        const std::string name = "g" + std::to_string(g);
        groups.push_back(std::make_unique<State>(none, host_founding));
        Act f = act("keeper", "found", 0, {{"community", name}, {"parties", parties_with({name})}});
        f.holders = {{"keeper", "registrar"}};
        ch::step(*groups.back(), f);
      }
      const std::size_t steps = 10 + rng.below(30);
      for (std::size_t k = 0; k < steps; k++) {
        const std::size_t g = rng.below(G);
        turns[g] += static_cast<long long>(rng.below(3));
        const std::string name = "g" + std::to_string(g);
        const std::string who = persons[rng.below(persons.size())];
        const std::uint64_t what = rng.below(6);
        Act a = what == 0 ? act(who, "leave", turns[g], {{"position", "all"}}) : what == 1 ? act(who, "leave", turns[g], {{"position", "resident"}})
                                                                                          : act(who, "join", turns[g], {{"position", "resident"}});
        if (what == 5) ch::observe(conducts[g], ep(who, name, "read", "", turns[g]), tick());
        else if (rng.below(3)) ch::constitute(*groups[g], conducts[g], ep(who, name, "act", a.kind, turns[g]), a);
        else ch::step(*groups[g], a);
      }
      std::vector<ev::Source> src;
      for (std::size_t g = 0; g < G; g++) src.push_back({groups[g].get(), &conducts[g], &none, &host_founding});
      const ev::Record rr = ev::read(src);
      faults = faults && rr.faults.empty() && rr.replayed;
      const ev::Record rv = ev::read(std::vector<ev::Source>(src.rbegin(), src.rend()));
      e3 = e3 && rv.head() == rr.head() && rv.root == rr.root;
      const ev::Spacetime SS = ev::build(rr);
      const Checked c2 = check_all(src, rr, SS, &rng, 6);
      for (auto [flag, mine] : std::vector<std::pair<bool*, bool>>{{&all.e1, c2.e1}, {&all.e2, c2.e2}, {&all.s1, c2.s1}, {&all.s2, c2.s2}, {&all.s3, c2.s3}, {&all.faces, c2.faces}})
        *flag = *flag && mine;
      if (first.empty()) first = c2.why;
    }
    s.require("on 25 random societies of one to three groups, each on its own clock of turns: every series replayed and read without fault, E1 and E2", faults && all.e1 && all.e2, first);
    s.require("... E3: the same head and root whatever the order in which the groups' series are given", e3);
    s.require("... a face for each meeting, S1 (every event read back from its spins), S2 (relations change only at admitted acts) and S3 (the network after "
              "an event is the groups' positions there)",
              all.faces && all.s1 && all.s2 && all.s3, first);
  }
  return s.done();
}
