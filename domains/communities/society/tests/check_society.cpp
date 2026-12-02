// Checks of a society read across records, formed from the catalogue of forms: a host founded by its keeper; for every kind the
// catalogue offers, a resident's petition from the form's template examined with no finding, admitted by the registrar, founded in a
// record of its own and verified against the host's (the whole procedure of thesmos's decision 0017, for each form); within the
// community so formed, a working group formed as of right by two members, three levels deep; a working group forming nothing; the
// forest read from the records with each birth verified, its depth, its memberships, a group known only from a register, a birth that
// does not verify named; the records read as a derivation of the grammar of formation; a person who was no founder declared by the
// office of status and entering; the forest read at a later turn, where a group formed for a term has ended with no act added.

#include <communities/forms/forms.hpp>
#include <communities/society/society.hpp>

#include <calx/verification/check.hpp>

#include <fstream>
#include <map>
#include <memory>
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
using Holders = std::vector<std::pair<std::string, std::string>>;

namespace {
std::string slurp(const std::string& path) {
  std::ifstream in(path);
  std::stringstream s;
  s << in.rdbuf();
  return s.str();
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
Act act(std::string author, std::string kind, long long turn, std::map<std::string, std::string> fields = {}) {
  Act a;
  a.author = std::move(author), a.kind = std::move(kind), a.turn = turn, a.fields = std::move(fields);
  return a;
}
const char* kPersons = R"({"id": "keeper", "kind": "person"}, {"id": "ana", "kind": "person"}, {"id": "ben", "kind": "person"}, {"id": "cy", "kind": "person"})";

// A petition from a form's template, consented to by its other founders; the reason of the first refusal, or nothing.
std::string petition(State& up, const std::string& id, const std::string& kind, const std::string& name, const std::string& charter, const Holders& holders, long long turn) {
  Act a = act(holders.front().first, "request", turn, {{"type", "formation"}, {"id", id}, {"kind", kind}, {"name", name}, {"charter", charter}});
  a.holders = holders;
  if (const auto o = ch::step(up, a); !o.admitted) return "petition: " + o.reason;
  for (std::size_t k = 1; k < holders.size(); k++)
    if (holders[k].first != holders.front().first)
      if (const auto o = ch::step(up, act(holders[k].first, "attest", turn, {{"formation", id}})); !o.admitted) return "consent: " + o.reason;
  return {};
}
// The group a certificate founds, in a record of its own from an empty registry, authored by the upstream group.
std::unique_ptr<State> born(const State& up, const std::string& name, const std::string& charter, std::string* why = nullptr) {
  const auto cert = ch::certificate(up, name);
  if (!cert) {
    if (why) *why = "no certificate";
    return nullptr;
  }
  auto s = std::make_unique<State>(Parties{}, cn::read(charter));
  Act f = act(cert->within, "found", 0,
              {{"community", name}, {"formed within", cert->within}, {"certificate", ch::written(*cert)},
               {"parties", std::string("[") + kPersons + R"(, {"id": ")" + cert->within + R"(", "kind": "group"}, {"id": ")" + name + R"(", "kind": "group"}])"}});
  f.holders = cert->holders;
  const auto o = ch::step(*s, f);
  if (!o.admitted) {
    if (why) *why = o.reason;
    return nullptr;
  }
  return s;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const std::string root = COMMUNITIES_DATA;
  const forms::Catalogue catalogue = forms::read(slurp(root + "/forms/data/catalogue.json"));

  // The host, founded by its keeper from an empty registry; three residents.
  State host(Parties{}, cn::read(slurp(root + "/forms/data/host.json")));
  {
    Act f = act("keeper", "found", 0, {{"community", "host"}, {"parties", std::string("[") + kPersons + R"(, {"id": "host", "kind": "group"}])"}});
    f.holders = {{"keeper", "registrar"}};
    ch::step(host, f);
    for (const char* p : {"ana", "ben", "cy"}) ch::step(host, act(p, "join", 1, {{"position", "resident"}}));
  }

  // ---- 1. Every form, from petition to verified birth ----
  std::map<std::string, std::unique_ptr<State>> records;
  std::map<std::string, std::string> charters;
  {
    std::size_t formed = 0, wanted = 0;
    std::string first;
    for (const auto& f : catalogue.forms) {
      if (f.root) continue;
      wanted++;
      const std::string name = "the " + f.kind, id = "f-" + f.kind;
      const std::string charter = forms::instantiate(slurp(root + "/" + f.charter), name);
      const Holders holders = forms::first_holders(f, "ana", {"ben"});
      std::string why = petition(host, id, f.kind, name, charter, holders, 2);
      if (why.empty()) {
        const auto ex = ch::examine(host, host.items.at(id), host.petitions.at(id));
        if (!ex.complete()) why = "examination: " + (ex.findings.empty() ? "awaiting " + ex.awaiting.front() : ex.findings.front());
      }
      if (why.empty())
        if (const auto o = ch::step(host, act("keeper", "answer", 2, {{"id", id}, {"outcome", "admitted"}})); !o.admitted) why = "admission: " + o.reason;
      std::unique_ptr<State> group;
      if (why.empty()) group = born(host, name, charter, &why);
      if (why.empty())
        if (const auto v = thesmos::crossings::verify_birth(host, *group); !v.holds()) why = "birth: " + v.reason;
      if (why.empty()) {
        formed++, charters[name] = charter;
        ch::step(host, act("keeper", "report", 2, {{"formed", name}, {"status", "founded"}}));
        records[name] = std::move(group);
      } else if (first.empty())
        first = f.kind + ": " + why;
    }
    s.require("for each of the eleven kinds the catalogue offers below the host, a resident's petition from the form's template is examined with no finding, admitted by the "
              "registrar, founded in a record of its own from its certificate, and its birth is verified against the host's record",
              wanted == 11 && formed == wanted && host.formed.size() == 11, std::to_string(formed) + " of " + std::to_string(wanted) + (first.empty() ? "" : "; first: " + first));
  }
  if (!records.count("the community")) return s.done();

  // ---- 2. A group within a group within the host ----
  State& community = *records.at("the community");
  const forms::Form& wg = *catalogue.find("working group");
  const std::string task_charter = forms::instantiate(slurp(root + "/" + wg.charter), "the indexers", "To index the library by the end of the term.");
  const std::string asked = petition(community, "w-1", "working group", "the indexers", task_charter, {{"ana", "convener"}, {"ben", "member"}}, 1);
  std::string why;
  std::unique_ptr<State> indexers = born(community, "the indexers", task_charter, &why);
  {
    const bool by_rule = asked.empty() && community.formed.count("the indexers") && community.formed.at("the indexers").by == "rule";
    const auto verified = indexers ? thesmos::crossings::verify_birth(community, *indexers) : apodeixis::kernel::Verdict::no("born", why);
    Act deeper = act("ana", "request", 1, {{"type", "formation"}, {"id", "x-1"}, {"kind", "working group"}, {"name", "a deeper group"}, {"charter", task_charter}});
    deeper.holders = {{"ana", "convener"}};
    const auto none = indexers ? ch::step(*indexers, deeper) : ch::Outcome{};
    // The community's charter says that upstream also reports for its office of status: the host, which holds no position in the
    // community, reports there that the group was founded.
    const auto reported = ch::step(community, act("host", "report", 1, {{"formed", "the indexers"}, {"status", "founded"}}));
    const auto stranger = ch::step(community, act("the commons", "report", 1, {{"formed", "the indexers"}, {"status", "ended"}}));
    s.require("within the community two members form a working group as of right: the record admits it by rule at the second founder's consent, the group is founded three levels "
              "deep under the host and verified against the community's record, and it carries its term; a working group forms nothing within itself; the host, from which "
              "the community takes reports for its office of status, reports the founding there, and a group outside its upstream chain reports nothing",
              by_rule && indexers && verified.holds() && indexers->origin.lineage == std::vector<std::string>{"host", "the community"} && indexers->origin.term == 60 && !none.admitted &&
                  has(none.reason, "declares no formation") && reported.admitted && community.formed.at("the indexers").status == "founded" && !stranger.admitted,
              asked + " | " + why + " | " + verified.reason + " | " + none.reason + " | " + reported.reason + " | " + stranger.reason);
  }
  if (!indexers) return s.done();

  // ---- 3. The society read across the records ----
  {
    std::vector<const State*> all = {&host, indexers.get()};
    for (const auto& [name, r] : records) all.push_back(r.get());
    const society::Society read = society::read(all);
    const society::Group* top = read.find("host");
    const society::Group* mid = read.find("the community");
    const society::Group* leaf = read.find("the indexers");
    std::size_t verified = 0;
    for (const auto& g : read.groups) verified += g.verified;
    bool ana_twice = false, ben_member = false;
    for (const auto& m : read.memberships) {
      ana_twice = ana_twice || (m.party == "ana" && m.group == "the indexers" && m.position == "convener");
      ben_member = ben_member || (m.party == "ben" && m.group == "the community" && m.position == "member");
    }
    s.require("the records read as one forest: the host its root, eleven groups formed within it and one within the community, every birth verified, the depth two; each group with "
              "its kind and its members, a person holding positions in several groups at once",
              read.faults.empty() && read.roots == std::vector<std::string>{"host"} && read.groups.size() == 13 && read.groups.front().name == "host" && top && top->formed.size() == 11 &&
                  mid && mid->kind == "community" && mid->within == "host" && mid->formed == std::vector<std::string>{"the indexers"} && leaf && leaf->depth() == 2 && leaf->kind == "working group" &&
                  verified == 12 && read.depth == 2 && ana_twice && ben_member,
              std::to_string(read.groups.size()) + " groups, " + std::to_string(verified) + " verified, depth " + std::to_string(read.depth) +
                  (read.faults.empty() ? "" : "; " + read.faults.front()));
    const auto steps = society::derivation(read, all);
    bool one = false, two = false;
    for (const auto& step : steps) {
      one = one || step == "host ⊢ community(the community) ← ana as steward, ben as member (by office)";
      two = two || step == "the community ⊢ working group(the indexers) ← ana as convener, ben as member (by rule)";
    }
    s.require("the records read as a derivation in the grammar of formation, one step for each group formed, with its first holders and how it was admitted",
              steps.size() == 12 && one && two, steps.empty() ? "" : steps.back());

    // With the community's record left out, the working group's birth cannot be verified, and the community is known from the register alone.
    std::vector<const State*> partial = {&host, indexers.get()};
    const society::Society gap = society::read(partial);
    const society::Group* known = gap.find("the community");
    const society::Group* orphan = gap.find("the indexers");
    // A founding that carries another group's certificate under this group's name does not verify.
    ch::Certificate forged = *ch::certificate(host, "the commons");
    forged.group = "the forgery";
    State fake(Parties{}, cn::read(forms::instantiate(charters.at("the commons"), "the forgery")));
    forged.charter = ch::charter_digest(fake.rules);
    Act f = act("host", "found", 0, {{"community", "the forgery"}, {"formed within", "host"}, {"certificate", ch::written(forged)},
                                     {"parties", std::string("[") + kPersons + R"(, {"id": "host", "kind": "group"}])"}});
    f.holders = forged.holders;
    const auto founded = ch::step(fake, f);
    std::vector<const State*> with_fake = {&host, &fake};
    const society::Society doubted = society::read(with_fake);
    s.require("a group whose own record is not given is listed from its upstream register, and a group whose upstream record is not given says so; a record that was founded on "
              "another group's certificate is read, and its birth is named as not verified",
              known && !known->recorded && known->status == "founded" && known->members.size() == 2 && orphan && !orphan->verified && has(orphan->fault, "is not given") &&
                  founded.admitted && doubted.find("the forgery") && !doubted.find("the forgery")->verified && doubted.faults.size() == 1 && has(doubted.faults.front(), "the forgery"),
              (orphan ? orphan->fault : std::string("no orphan")) + " | " + founded.reason + " | " + (doubted.faults.empty() ? std::string() : doubted.faults.front()));
  }

  // ---- 4. A person who was no founder enters ----
  {
    State& group = *records.at("the community");
    const auto unknown = ch::step(group, act("dee", "say", 2));
    const auto by_member = ch::step(group, act("ben", "report", 2, {{"parties", R"([{"id": "dee", "kind": "person"}])"}}));
    const auto declared = ch::step(group, act("ana", "report", 2, {{"parties", R"([{"id": "dee", "kind": "person"}])"}}));
    const auto enters = ch::step(group, act("dee", "join", 2, {{"position", "visitor"}}));
    const auto admitted = ch::step(group, act("ana", "admit", 2, {{"position", "member"}, {"whom", "dee"}}));
    s.require("a person who was no founder is unknown to the group's record until its office of status declares the party, as the node that hosts the record knows it; no other "
              "member declares parties; the person then enters as a visitor and is admitted as a member",
              !unknown.admitted && has(unknown.reason, "unknown") && !by_member.admitted && has(by_member.reason, "office of status") && declared.admitted && enters.admitted &&
                  admitted.admitted && group.holds("dee", "member") && group.declared.count("dee"),
              unknown.reason + " | " + by_member.reason + " | " + declared.reason + " | " + enters.reason + " | " + admitted.reason);
  }

  // ---- 5. The forest read at a later turn ----
  {
    // The working group was formed for a term of 60 rounds and no act follows its founding. Read at its last act it stands; read on a
    // copy settled past its term (thesmos's `settled`), it has ended, and its record is as it was.
    const std::size_t acts = indexers->acts.size();
    const State at_term = ch::settled(*indexers, 60), past_term = ch::settled(*indexers, 61);
    const State& community = *records.at("the community");
    const society::Society now = society::read({&host, &community, indexers.get()});
    const society::Society last = society::read({&host, &community, &at_term});
    const society::Society later = society::read({&host, &community, &past_term});
    const society::Group *a = now.find("the indexers"), *b = last.find("the indexers"), *c = later.find("the indexers");
    s.require("a society is read at each record's reading turn: a working group formed for a term of sixty rounds stands at its last act and in the last round of its term, "
              "and on a copy settled to the round after it has ended, its birth still verified and no act added to its record",
              a && b && c && a->status == "standing" && b->status == "standing" && c->status == "ended" && c->verified && later.faults.empty() &&
                  indexers->acts.size() == acts && ch::reading_turn(*indexers) < 60 && later.find("the community")->status == "standing",
              (a ? a->status : std::string("none")) + " | " + (b ? b->status : std::string("none")) + " | " + (c ? c->status : std::string("none")));
  }
  return s.done();
}
