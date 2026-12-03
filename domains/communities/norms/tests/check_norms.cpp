// Checks of a society's norms read from its record, its charter one model of them (ADR 0210, proposed).
//
// A commons founded on the domain's preset (a steward, two reviewers, four contributors, a visitor, and a party known to it that holds no
// position) lives through forty-four turns in two phases, every attempt made through an episode of conduct so that what the commons
// refused is kept in its behaviour journal:
//   - contributors report every turn and consult the shelf; the steward, who may report, never does;
//   - the visitor tries to report every turn of the first phase and is refused (the choice rules give reports to contributors and the
//     steward); the outsider tries to consult the shelf and is refused (the norms of access give it to any position);
//   - the reviewers acknowledge every turn, which anyone may; a contributor acknowledges three times, and a reviewer files a claim against
//     each the next turn;
//   - between the phases a bill gives visitors reports; in the second phase the visitor reports every fourth turn.
// Checked on it: what each event carries (the positions its author held just before it, membership, the parties a claim is directed at);
// the charter read as carriers (who may report, consult and deposit as constraints; "anyone may" stating none; duties and norms that
// bind roles listed as unread); two versions of the charter, the second in force from the event after the act that adopted the bill;
// the fold as enforcer (no carrier of any version is ever violated by an act done, the refused requests alone carrying the visitor's
// and the outsider's dispositions, nomos's P1); the first version's rule on reports enforced, pressed against conduct and written and
// followed; and two rules-in-use confirmed by a holdout that no one declared: reports by contributors (inside the rule that also allows
// the steward), and acknowledgements by reviewers (unwritten: a custom, and a tacit norm once claims are declared to answer a breach).
// Then an operative's event carrying the positions of the party that answers for it, and a charter that is read only at its end.

#include <communities/norms/norms.hpp>

#include <calx/verification/check.hpp>

#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using thesmos::acts::Act;
using thesmos::chronicle::State;
using thesmos::kernel::Kind;
using thesmos::kernel::Parties;
namespace ch = thesmos::chronicle;
namespace cn = thesmos::constitutions;
namespace js = symploke::jsonld;
namespace ev = communities::events;
namespace nm = communities::norms;
namespace nn = nomos::norms;

namespace {
std::string slurp(const std::string& path) {
  std::ifstream in(path);
  std::stringstream s;
  s << in.rdbuf();
  return s.str();
}
int clock_ = 0;
std::string tick() {
  char b[40];
  const int n = clock_++;
  std::snprintf(b, sizeof b, "2026-12-04T%02d:%02d:%02dZ", n / 3600, (n / 60) % 60, n % 60);
  return b;
}
Act act(std::string author, std::string kind, long long turn, std::map<std::string, std::string> fields = {}) {
  Act a;
  a.author = std::move(author), a.kind = std::move(kind), a.turn = turn, a.fields = std::move(fields), a.when = tick();
  return a;
}
struct Commons {
  Parties parties;
  cn::Constitution founding;
  State state;
  ch::Conduct conduct;
  std::vector<std::string> faults;  // acts expected to be admitted that were refused, or refused that were admitted
  long long refused = 0;
  Commons(Parties p, cn::Constitution c) : parties(p), founding(c), state(std::move(p), std::move(c)) {}
  // An attempt through an episode of conduct; `expect` says whether it should be admitted.
  void attempt(Act a, bool expect = true) {
    thesmos::behaviour::Episode e;
    e.party = a.author, e.community = state.community, e.node = "test-node", e.operation = "act", e.kind = "request", e.turn = a.turn;
    e.features["act"] = a.kind;
    if (a.has("holding")) e.holdings.insert(a.field("holding"));
    const std::string what = a.author + " " + a.kind + " at " + std::to_string(a.turn);
    const auto o = ch::constitute(state, conduct, e, std::move(a));
    if (!o.admitted) refused++;
    if (o.admitted != expect) faults.push_back(what + (o.admitted ? " admitted" : ": " + o.reason));
  }
};
bool has(const nn::Profile& p, const std::string& mark) { return p.marked(mark); }
std::string marks(const nn::Profile& p) {
  std::string t;
  for (const auto& m : p.marks) t += (t.empty() ? "" : ", ") + m;
  return t;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const std::string preset = slurp(std::string(COMMUNITIES_DATA) + "/presets/data/commons.json");
  const js::Json doc = js::parse(preset);
  const cn::Constitution commons = cn::read(doc);

  Parties ps;
  for (const char* p : {"sam", "rae", "ivo", "ana", "ben", "cy", "dee", "vic", "out"}) ps.add({p, Kind::person});
  Commons c(ps, commons);
  {
    Act f = act("sam", "found", 0);
    f.holders = {{"sam", "steward"}, {"rae", "reviewer"}, {"ivo", "reviewer"}};
    c.attempt(f);
  }
  const std::vector<std::string> contributors = {"ana", "ben", "cy", "dee"};
  for (const auto& p : contributors) c.attempt(act(p, "join", 0, {{"position", "contributor"}}));
  c.attempt(act("vic", "join", 0, {{"position", "visitor"}}));
  int claims = 0;
  std::map<long long, std::string> breach = {{5, "ana"}, {12, "ben"}, {30, "cy"}};
  auto turn_of_conduct = [&](long long t, bool second) {
    for (const auto& p : contributors) c.attempt(act(p, "report", t, {{"matter", "the catalogue"}}));
    c.attempt(act("sam", "say", t));
    if (!second) c.attempt(act("vic", "report", t, {{"matter", "the catalogue"}}), false);
    else if (t % 4 == 0) c.attempt(act("vic", "report", t, {{"matter", "the catalogue"}}));
    for (const char* r : {"rae", "ivo"}) c.attempt(act(r, "acknowledge", t));
    if (breach.count(t)) c.attempt(act(breach[t], "acknowledge", t));
    if (breach.count(t - 1)) c.attempt(act("rae", "claim", t, {{"id", "k" + std::to_string(++claims)}, {"against", breach[t - 1]}}));
    for (const char* p : {"ana", "ben"}) c.attempt(act(p, "consult", t, {{"holding", "shelf"}}));
    if (t % 2 == 0) c.attempt(act("out", "consult", t, {{"holding", "shelf"}}), false);
  };
  for (long long t = 1; t <= 20; t++) turn_of_conduct(t, false);
  // The bill: visitors may report.
  {
    js::Json next = doc;
    const js::Patched p = js::patch(next, js::parse(R"([{"op": "add", "path": "/choice/-", "value": {"who": "visitor", "may": ["report"]}}])"));
    next = p.value;
    const std::string bill = js::dump(js::diff(c.state.rules.source, next, false));
    c.attempt(act("sam", "propose", 21, {{"id", "b1"}, {"level", "collective choice"}, {"title", "Visitors report"}, {"change.patch", bill}}));
    for (const char* v : {"sam", "rae", "ivo"}) c.attempt(act(v, "vote", 21, {{"id", "b1"}, {"value", "yes"}}));
    c.attempt(act("sam", "amend", 24, {{"id", "b1"}}));
  }
  for (long long t = 25; t <= 44; t++) turn_of_conduct(t, true);
  s.require("the commons lived through its forty-four turns as written: every attempt admitted or refused as expected", c.faults.empty(),
            c.faults.empty() ? "" : c.faults.front() + " (" + std::to_string(c.faults.size()) + " in all)");

  const ev::Source src{&c.state, &c.conduct, &c.parties, &c.founding};
  const ev::Record record = ev::read({src});
  const nm::Reading reading = nm::read_record(record);

  // ---- 1. The record as nomos reads it ----
  {
    const nn::Event *join = nullptr, *report = nullptr, *refused = nullptr, *outsider = nullptr, *claim = nullptr;
    for (const auto& e : reading.record.events) {
      if (!join && e.actor == "ana" && e.has("kind", "join")) join = &e;
      if (!report && e.actor == "ana" && e.has("kind", "report")) report = &e;
      if (!refused && e.actor == "vic" && e.refused()) refused = &e;
      if (!outsider && e.actor == "out" && e.refused()) outsider = &e;
      if (!claim && e.has("kind", "claim")) claim = &e;
    }
    s.require("an event for each of the record's, at the same index, done, refused or observed as the record says",
              reading.record.events.size() == record.events.size() && reading.positions_read && reading.record.events[7].index == 7 &&
                  static_cast<long long>(std::count_if(reading.record.events.begin(), reading.record.events.end(), [](const nn::Event& e) { return e.refused(); })) == c.refused);
    s.require("the author's positions are those held just before the act: ana joins holding none, and reports as a contributor",
              join && join->value("member") == "no" && !join->features.count("position") && report && report->has("position", "contributor") && report->value("member") == "yes" &&
                  report->value("author kind") == "person" && report->value("group") == c.state.community);
    s.require("a refused request carries the positions of its author (the visitor) and the outsider's carries none; a claim is directed at whom it is against",
              refused && refused->has("position", "visitor") && refused->has("kind", "report") && outsider && outsider->value("member") == "no" && outsider->value("holding") == "shelf" &&
                  claim && std::count(claim->targets.begin(), claim->targets.end(), "ana") == 1);
  }

  // ---- 2. The charter as carriers ----
  {
    const nm::Carried k = nm::carriers_of(commons, "commons");
    auto find = [&](const std::string& id) -> const nn::Carrier* {
      for (const auto& x : k.carriers)
        if (x.id == id) return &x;
      return nullptr;
    };
    const nn::Carrier* report = find("commons · choice · report");
    const nn::Carrier* say = find("commons · choice · say");
    const nn::Carrier* consult = find("commons · access · consult · shelf");
    const nn::Carrier* deposit = find("commons · access · deposit · shelf");
    bool duty = false, role = false;
    for (const auto& u : k.unread) duty = duty || (u.find("must answer") != std::string::npos && u.find("duty") != std::string::npos), role = role || u.find("role") != std::string::npos;
    s.require("who may report is a constraint (where the group is the commons and the kind report, the position is contributor or steward), in the words of the choice rules",
              report && report->readings.size() == 1 && report->readings[0].required.feature == "position" &&
                  report->readings[0].required.values == std::set<std::string>{"contributor", "steward"} && report->text.find("contributor may report") != std::string::npos);
    s.require("what anyone may do states no constraint; consulting the shelf asks a position, depositing to it a contributor",
              !say && consult && consult->readings[0].required.feature == "member" && *consult->readings[0].required.values.begin() == "yes" && deposit &&
                  *deposit->readings[0].required.values.begin() == "contributor");
    s.require("a duty called for by another act, and norms binding the custodian or the depositor, are listed as unread with their reasons", duty && role);
  }

  // ---- 3. The order: versions, rules-in-form, rules-in-use ----
  const nm::Order order = nm::read(record, {src});
  {
    std::size_t amend_index = 0;
    for (const auto& e : record.events)
      if (e.kind == "amend" && e.admitted()) amend_index = e.index;
    s.require("two versions of the charter: the founding's, and the bill's from the event after the act that adopted it",
              order.versions.size() == 2 && order.versions[0].from == 0 && order.versions[0].until == static_cast<long long>(amend_index) + 1 &&
                  order.versions[1].from == static_cast<long long>(amend_index) + 1 && order.versions[1].place > 0);
    const nm::Rule *v1 = nullptr, *v2 = nullptr, *consult = nullptr;
    long long violated = 0, profiled = 0;
    for (const auto& r : order.form) {
      if (r.carrier.id.find("choice · report (version 1") != std::string::npos) v1 = &r;
      if (r.carrier.id.find("choice · report (version 2") != std::string::npos) v2 = &r;
      if (!consult && r.carrier.id.find("access · consult · shelf") != std::string::npos) consult = &r;
      for (const auto& p : r.profiles) violated += p.violations, profiled++;
    }
    s.require("the fold as enforcer: no act done violates any carrier of either version (" + std::to_string(profiled) + " constraints profiled)", violated == 0 && profiled > 20);
    s.require("the first version's rule on reports: 80 done, every one complying, the visitor's 20 attempts refused; enforced, pressed against conduct, written and followed",
              v1 && v1->profiles.size() == 1 && v1->profiles[0].applicable == 80 && v1->profiles[0].refused_violating == 20 && has(v1->profiles[0], "enforced") &&
                  has(v1->profiles[0], "pressed against conduct") && has(v1->profiles[0], "written and followed"),
              v1 ? marks(v1->profiles[0]) : "no rule");
    s.require("the second version allows the visitor, whose reports are now done; its compliance alone cannot tell the visitor's change of conduct from the rule's (P1: only the refusals did)",
              v2 && v2->profiles[0].refused == 0 && v2->profiles[0].applicable == 85 && v2->profiles[0].violations == 0 &&
                  v2->carrier.readings[0].required.values.count("visitor"));
    s.require("the shelf consulted by any position: the outsider's ten attempts refused, enforced", consult && consult->profiles[0].refused_violating == 10 && consult->profiles[0].enforced,
              consult ? std::to_string(consult->profiles[0].refused_violating) : "no rule");
    const nm::Use *reports = nullptr, *acks = nullptr;
    for (const auto& u : order.use) {
      if (u.found.constraint.situation.holds([] {
            nn::Event e;
            e.features = {{"group", {"commons"}}, {"kind", {"report"}}};
            return e;
          }()) &&
          u.found.constraint.situation.all.size() == 2 && u.found.constraint.required.feature == "position" && u.found.constraint.required.values == std::set<std::string>{"contributor"})
        reports = &u;
      if (u.found.constraint.situation.all.size() == 2 && u.found.constraint.required.values == std::set<std::string>{"reviewer"} &&
          std::count_if(u.found.constraint.situation.all.begin(), u.found.constraint.situation.all.end(), [](const nn::Literal& l) { return l.value == "acknowledge"; }) == 1)
        acks = &u;
    }
    s.require("a rule-in-use no one declared, confirmed on the second half: reports are made by contributors, inside the rule that also allows the steward",
              reports && reports->standing == "inside a rule" && has(reports->profile, "inside a rule") && !reports->profile.written,
              reports ? reports->standing + "; " + marks(reports->profile) : "not found");
    s.require("and acknowledgements by reviewers, which anyone may make: unwritten, broken three times and unanswered in this reading, a custom",
              acks && acks->standing == "unwritten" && acks->profile.violations == 3 && has(acks->profile, "custom"), acks ? marks(acks->profile) : "not found");
    nm::Options with;
    with.levels.response = nn::Response{nn::Pattern{{"kind", "claim"}}, true, 40};
    const nm::Order answered = nm::read(record, {src}, with);
    const nm::Use* acks2 = nullptr;
    for (const auto& u : answered.use)
      if (acks && u.found.constraint.id == acks->found.constraint.id) acks2 = &u;
    s.require("with claims declared to answer a breach, each of the three answered by a claim against its maker and no compliant act so: a tacit norm",
              acks2 && acks2->profile.violations_answered == 3 && acks2->profile.compliant_answered == 0 && has(acks2->profile, "tacit norm") && !has(acks2->profile, "custom"),
              acks2 ? marks(acks2->profile) : "not found");
  }

  // ---- 4. An operative, and a charter read at its end ----
  {
    ev::Record r;
    r.groups = {"g"};
    r.kinds = {{"g", "group"}, {"pat", "person"}, {"pat/agent", "operative"}};
    r.controllers = {{"pat/agent", "pat"}};
    r.replayed = true;
    ev::Event f;
    f.group = "g", f.source = "act", f.kind = "found", f.author = "pat", f.wrote = {{"pat", {"steward"}}};
    ev::Event a;
    a.group = "g", a.source = "act", a.kind = "report", a.author = "pat/agent", a.index = 1;
    r.events = {f, a};
    const nm::Reading x = nm::read_record(r);
    s.require("an operative's act carries the positions of the party that answers for it, and its own kind",
              x.record.events[1].has("position", "steward") && x.record.events[1].value("author kind") == "operative" && x.record.events[0].value("member") == "no");
    const ev::Source bare{&c.state, &c.conduct, nullptr, nullptr};
    std::vector<std::string> notes;
    const auto vs = nm::versions(record, {bare}, &notes);
    s.require("a charter given without its founding is read as it stands at the end, one version, and said so",
              vs.size() == 1 && vs[0].digest == order.versions[1].digest && notes.size() == 1);
  }
  return s.done();
}
