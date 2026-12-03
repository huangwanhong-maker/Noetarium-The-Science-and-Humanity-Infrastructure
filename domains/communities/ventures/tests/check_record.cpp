// Checks of ventures paid as acts (record.hpp, ADR 0209). Groups are founded from the catalogue's community form, each charter given a
// fund (a metered holding in loaves), norms by which any position deposits into it and the steward withdraws from it for the division,
// and a payoff part declaring the fund, the method of apportionment, a division and the ventures it hosts. Every deposit and withdrawal
// is put to the fold, which admits it under those norms; the ledger is read back from the records.
//
// - The bakery's tranche of 100 loaves: 10 kept, 45 to the ovens, and 45 split equally between ana and ben (a quarter is the operative
//   bot's, paid to ben, who answers for it): 22½ each, the unit left decided by name and the tie named. The ovens receive their 45 and
//   divide them equally between cy and dee. The units stand exactly: 10 kept, 90 with persons.
// - Paid but not received: in transit, and the units still stand.
// - Contributions are counted when they were accepted before the tranche: the first tranche goes wholly to ben, the second is shared
//   with cy, whose work was accepted between them. Read without the replay, both are shared, and the ledger says so.
// - The law in force when a value arrives: dee leaves the ovens between two receipts, and the second is cy's alone.
// - Adams cannot apportion one loaf among three: the arrival is not apportioned and the loaf is kept; a fund in another unit is named.
// - On random societies of nested groups, paid in full by their stewards: every tranche settled, the ledger clean, the units conserved
//   (W1). Under Hamilton every part within quota, and each person's loaves within the bound of W2 of the exact division of ventures.hpp.
// - Each of seven departures planted alone on a settled society is the only fault found, and the units still stand (W3).

#include <communities/forms/forms.hpp>
#include <communities/ventures/record.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace communities;
using thesmos::acts::Act;
using thesmos::chronicle::State;
using thesmos::kernel::Parties;
using ventures::Rational;
namespace ch = thesmos::chronicle;
namespace cn = thesmos::constitutions;
namespace js = symploke::jsonld;
namespace vn = communities::ventures;
using Holders = std::vector<std::pair<std::string, std::string>>;
using R = Rational;

namespace {
std::string slurp(const std::string& path) {
  std::ifstream in(path);
  std::stringstream s;
  s << in.rdbuf();
  return s.str();
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
long long between(calx::random::Stream& r, long long lo, long long hi) { return lo + static_cast<long long>(r.below(static_cast<std::uint64_t>(hi - lo + 1))); }

std::string kTemplate;
std::vector<std::string> kPersons = {"ana", "ben", "cy", "dee", "eve", "fay", "gil", "hal", "ida", "jo"};

const char* kWork = R"({"kinds": {"baking": {"posted by": ["steward"], "taken by": "commit", "eligible": {"who": "member"}, "review": {"by": "none"}, "accepted by": "steward"}}})";

// The community form named `name`, with a fund in `unit`, a jar beside it, the norms of the fund, and `payoff` as its payoff part.
std::string charter(const std::string& name, const std::string& payoff, const std::string& unit = "loaves", bool work = false) {
  js::Json doc = js::parse(forms::instantiate(kTemplate, name));
  js::Json p = js::parse(payoff);
  p.set("returns", js::parse(R"({"basis": "acknowledgement"})"));
  doc.set("payoff", p);
  doc.get("holdings")->set("till", js::parse(R"({"kind": "fund", "unit": ")" + unit + R"(", "quantity": 0, "custodian": "steward"})"));
  doc.get("holdings")->set("jar", js::parse(R"({"kind": "fund", "unit": ")" + unit + R"(", "quantity": 0, "custodian": "steward"})"));
  for (const char* n : {R"({"id": "value deposited", "who": "any position", "may": "deposit", "object": "till"})",
                        R"({"id": "the division paid", "who": "steward", "may": "withdraw", "object": "till", "for": ["division"]})",
                        R"({"id": "the jar filled", "who": "any position", "may": "deposit", "object": "jar"})"})
    doc.get("access")->get("norms")->items.push_back(js::parse(n));
  if (work) doc.set("work", js::parse(kWork));
  return js::dump(doc);
}

struct G {
  std::string name, steward;
  cn::Constitution founding;
  State s;
  long long turn = 1;
  G(std::string n, std::string st, cn::Constitution c) : name(std::move(n)), steward(std::move(st)), founding(c), s(Parties{}, std::move(c)) {}
};
const Parties kOpened;

Act act(std::string author, std::string kind, long long turn, std::map<std::string, std::string> fields = {}) {
  Act a;
  a.author = std::move(author), a.kind = std::move(kind), a.turn = turn, a.fields = std::move(fields);
  return a;
}

// A group founded with its holders; the groups named among them declared as groups, every person and the operative bot declared.
G found(const std::string& name, const std::string& payoff, const Holders& holders, const std::vector<std::string>& groups = {}, const std::string& unit = "loaves",
        bool work = false, std::string* why = nullptr) {
  G g(name, holders.front().first, cn::read(charter(name, payoff, unit, work)));
  std::string parties = "[";
  for (const auto& p : kPersons) parties += R"({"id": ")" + p + R"(", "kind": "person"}, )";
  parties += R"({"id": "bot", "kind": "operative", "controller": "ben", "provider": "a provider"}, {"id": ")" + name + R"(", "kind": "group"})";
  for (const auto& o : groups) parties += R"(, {"id": ")" + o + R"(", "kind": "group"})";
  parties += "]";
  Act f = act(holders.front().first, "found", 0, {{"community", name}, {"parties", parties}});
  f.holders = holders;
  const auto o = ch::step(g.s, f);
  if (!o.admitted && why) *why = o.reason;
  return g;
}
// An act put to a group's fold; its seal, or empty when refused (the reason in `why`).
std::string put(G& g, const Act& a, std::string* why = nullptr) {
  const auto o = ch::step(g.s, a);
  if (!o.admitted) {
    if (why) *why = o.reason;
    return {};
  }
  return g.s.journal.entries.back().seal;
}
std::string tranche(G& g, const std::string& venture, long long n, std::string* why = nullptr) {
  return put(g, act(g.steward, "deposit", g.turn++, {{"holding", "till"}, {"amount", std::to_string(n)}, {"venture", venture}}), why);
}
std::string pay(G& g, const std::string& to, long long n, const std::string& realised, std::string* why = nullptr) {
  return put(g, act(g.steward, "withdraw", g.turn++, {{"holding", "till"}, {"amount", std::to_string(n)}, {"to", to}, {"purpose", "division"}, {"realised", realised}}), why);
}
std::string receive(G& g, const std::string& from, long long n, const std::string& paid, std::string* why = nullptr) {
  return put(g, act(g.steward, "deposit", g.turn++, {{"holding", "till"}, {"amount", std::to_string(n)}, {"from", from}, {"paid", paid}}), why);
}
std::vector<vn::Book> books(std::vector<G*> gs, bool replay = true) {
  std::vector<vn::Book> out;
  for (G* g : gs) out.push_back({&g->s, replay ? &kOpened : nullptr, replay ? &g->founding : nullptr});
  return out;
}
long long part(const vn::Arrival& x, const std::string& payee) {
  for (const auto& [p, n] : x.parts)
    if (p == payee) return n;
  return 0;
}
const vn::Arrival* arrival_at(const vn::Ledger& l, const std::string& group, std::size_t nth = 0) {
  for (const auto& x : l.arrivals)
    if (x.group == group && nth-- == 0) return &x;
  return nullptr;
}
std::string faults(const vn::Ledger& l) {
  std::string out;
  for (const auto& f : l.faults) out += (out.empty() ? "" : " | ") + f.kind + ": " + f.text;
  return out;
}
bool balanced(const vn::Ledger& l) {
  for (const auto& w : l.standing)
    if (!w.balanced()) return false;
  return !l.standing.empty();
}

// Every due paid by the payer's steward, every payment to a group whose record is given received by its steward, until nothing moves.
void settle(std::map<std::string, G*>& gs, int skew = 0) {
  for (int round = 0; round < 12; round++) {
    std::vector<vn::Book> bs;
    for (auto& [n, g] : gs) bs.push_back({&g->s, &kOpened, &g->founding});
    const auto l = vn::ledger(bs);
    bool moved = false;
    for (const auto& d : l.dues)
      if (d.due > d.paid) pay(*gs.at(d.payer), d.payee, d.due - d.paid, d.tranche), moved = true;
    for (const auto& p : l.payments)
      if (p.status == "in transit") receive(*gs.at(p.to), p.group, p.amount + (skew-- > 0 ? 1 : 0), p.seal), moved = true;
    if (!moved) return;
  }
}
}  // namespace

int main() {
  calx::verification::Suite s;
  kTemplate = slurp(std::string(COMMUNITIES_DATA) + "/forms/data/community.json");
  std::string why;

  // ---- 1. A worked tranche ----
  G bakery = found("the bakery",
                   R"({"fund": "till", "apportion": "hamilton", "division": {"retain": "1/10", "by": "equal"},
                       "ventures": {"loaves": {"method": "shares", "shares": {"ana": 1, "bot": 1, "the ovens": 2}, "retain": "1/10"}}})",
                   {{"ana", "steward"}, {"ben", "member"}, {"bot", "member"}, {"the ovens", "member"}}, {"the ovens"}, "loaves", false, &why);
  G ovens = found("the ovens", R"({"fund": "till", "division": {"by": "equal"}})", {{"cy", "steward"}, {"dee", "member"}}, {}, "loaves", false, &why);
  if (bakery.s.journal.entries.empty() || ovens.s.journal.entries.empty()) {
    s.require("groups with a fund and ventures in their payoff part are founded from the community form", false, why);
    return s.done();
  }
  {
    const auto declared = vn::declared_venture(bakery.s, "loaves");
    const auto payoff = vn::payoff_of(bakery.s);
    s.require("a group's payoff part declares its fund, its apportionment and the ventures it hosts, read as written",
              payoff.fund == "till" && payoff.apportion == vn::Apportioner::hamilton && declared && declared->fault.empty() && declared->method == "shares" &&
                  declared->retain == R(morphe::arithmetic::Integer(1), morphe::arithmetic::Integer(10)) && declared->contributors.size() == 3,
              declared ? declared->fault : std::string("no venture"));
  }
  const std::string t1 = tranche(bakery, "loaves", 100, &why);
  {
    const auto l = vn::ledger(books({&bakery, &ovens}));
    const vn::Arrival* x = arrival_at(l, "the bakery");
    s.require("the tranche of 100 loaves deposited into the bakery's till naming the venture is admitted by the fold and read as a tranche", !t1.empty() && x && x->tranche == t1 && x->amount == 100, why);
    s.require("it is apportioned by Hamilton: 10 kept, 45 to the ovens, and the operative's quarter to ben, who answers for it; ana and ben have 22½ each, the unit left goes "
              "to ana by name, and the tie is named",
              x && x->kept == 10 && part(*x, "the ovens") == 45 && part(*x, "ana") == 23 && part(*x, "ben") == 22 && part(*x, "bot") == 0 && x->tied.size() == 2 && x->method == "hamilton",
              faults(l));
    s.require("before anything is paid, the 90 loaves are owed and the units stand: 100 = 10 kept + 90 owed",
              l.standing.size() == 1 && l.standing[0].owed == 90 && l.standing[0].kept == 10 && l.standing[0].balanced() && l.clean(), faults(l));
  }
  const std::string p_ana = pay(bakery, "ana", 23, t1), p_ben = pay(bakery, "ben", 22, t1, &why), p_ovens = pay(bakery, "the ovens", 45, t1);
  {
    const auto l = vn::ledger(books({&bakery, &ovens}));
    std::string transit;
    for (const auto& p : l.payments)
      if (p.to == "the ovens") transit = p.status;
    s.require("the steward's withdrawals to ana, ben and the ovens, for the purpose of the division, are admitted; the ovens' 45 are in transit until the ovens record them",
              !p_ana.empty() && !p_ben.empty() && !p_ovens.empty() && transit == "in transit" && l.standing[0].in_transit == 45 && l.standing[0].with_parties == 45 &&
                  l.standing[0].owed == 0 && l.standing[0].balanced(),
              why + " / " + faults(l));
  }
  receive(ovens, "the bakery", 45, p_ovens, &why);
  {
    const auto l = vn::ledger(books({&bakery, &ovens}));
    const vn::Arrival* y = arrival_at(l, "the ovens");
    s.require("the ovens record the 45 in their own till naming the payment; they divide them by their own law, equally: cy 23 and dee 22", y && y->from == "the bakery" && part(*y, "cy") == 23 && part(*y, "dee") == 22,
              why + " / " + faults(l));
    pay(ovens, "cy", 23, t1), pay(ovens, "dee", 22, t1);
    const auto m = vn::ledger(books({&bakery, &ovens}));
    const auto& w = m.standing[0];
    s.require("paid in full, the units stand exactly: 10 kept by the bakery, ana 23, ben 22, cy 23, dee 22 (W1), the tranche settled and nothing at fault",
              w.settled() && w.balanced() && w.kept_by.at("the bakery") == 10 && w.parties.at("ana") == 23 && w.parties.at("ben") == 22 && w.parties.at("cy") == 23 &&
                  w.parties.at("dee") == 22 && m.clean() && m.replayed,
              faults(m));
  }

  // ---- 2. Contributions accepted before the tranche ----
  {
    G shop = found("the shop", R"({"fund": "till", "ventures": {"bread": {"method": "proportional", "work": {"kinds": ["baking"]}}}})",
                   {{"ana", "steward"}, {"ben", "member"}, {"cy", "member"}}, {}, "loaves", true, &why);
    long long& t = shop.turn;
    put(shop, act("ana", "request", t++, {{"id", "w1"}, {"work", "baking"}}));
    put(shop, act("ana", "request", t++, {{"id", "w2"}, {"work", "baking"}}));
    put(shop, act("ben", "commit", t++, {{"id", "c1"}, {"item", "w1"}}));
    put(shop, act("ben", "deliver", t++, {{"id", "c1"}, {"artefact", "a batch"}}));
    const std::string ok1 = put(shop, act("ana", "accept", t++, {{"id", "c1"}}), &why);
    tranche(shop, "bread", 60);
    put(shop, act("cy", "commit", t++, {{"id", "c2"}, {"item", "w2"}}));
    put(shop, act("cy", "deliver", t++, {{"id", "c2"}, {"artefact", "another batch"}}));
    put(shop, act("ana", "accept", t++, {{"id", "c2"}}));
    tranche(shop, "bread", 60);
    const auto l = vn::ledger(books({&shop}));
    const vn::Arrival *a = arrival_at(l, "the shop", 0), *b = arrival_at(l, "the shop", 1);
    s.require("contributions are read from the posted work accepted before each tranche: the first 60 go to ben alone, the second are shared with cy, 30 and 30",
              !ok1.empty() && a && b && part(*a, "ben") == 60 && part(*a, "cy") == 0 && part(*b, "ben") == 30 && part(*b, "cy") == 30 && l.replayed, why + " / " + faults(l));
    const auto m = vn::ledger(books({&shop}, false));
    const vn::Arrival* c = arrival_at(m, "the shop", 0);
    bool said = false;
    for (const auto& n : m.notes) said = said || has(n, "not replayed");
    s.require("read without the replay, the first tranche is shared as well, and the ledger says it was read under the law at the end", c && part(*c, "cy") == 30 && !m.replayed && said);
  }

  // ---- 3. The law in force when the value arrives ----
  {
    G host = found("the host", R"({"fund": "till", "ventures": {"v": {"method": "shares", "shares": {"the crew": 1}}}})", {{"ana", "steward"}, {"the crew", "member"}}, {"the crew"});
    G crew = found("the crew", R"({"fund": "till", "division": {"by": "equal"}})", {{"cy", "steward"}, {"dee", "member"}});
    const std::string a = tranche(host, "v", 10), b = tranche(host, "v", 10);
    const std::string pa = pay(host, "the crew", 10, a), pb = pay(host, "the crew", 10, b);
    receive(crew, "the host", 10, pa);
    const std::string left = put(crew, act("dee", "leave", crew.turn++, {{"position", "member"}}), &why);
    receive(crew, "the host", 10, pb);
    const auto l = vn::ledger(books({&host, &crew}));
    const vn::Arrival *x = arrival_at(l, "the crew", 0), *y = arrival_at(l, "the crew", 1);
    s.require("each receipt is divided by the law in force when it arrives: before dee leaves the crew, cy and dee have 5 each; after, cy has all 10",
              !left.empty() && x && y && part(*x, "dee") == 5 && part(*x, "cy") == 5 && part(*y, "cy") == 10 && part(*y, "dee") == 0, why + " / " + faults(l));
  }

  // ---- 4. What cannot be apportioned, and another unit ----
  {
    G few = found("the few", R"({"fund": "till", "ventures": {"v": {"method": "equal", "contributors": ["ana", "ben", "cy"], "apportion": "adams"}}})", {{"ana", "steward"}, {"ben", "member"}, {"cy", "member"}});
    tranche(few, "v", 1);
    const auto l = vn::ledger(books({&few}));
    s.require("Adams cannot give each of three contributors a unit from one loaf: the arrival is not apportioned, its loaf kept, and the ledger says so",
              l.count("not apportioned") == 1 && l.arrivals.size() == 1 && l.arrivals[0].kept == 1 && balanced(l), faults(l));
    G host = found("the payer", R"({"fund": "till", "ventures": {"v": {"method": "shares", "shares": {"the mint": 1}}}})", {{"ana", "steward"}, {"the mint", "member"}}, {"the mint"});
    G mint = found("the mint", R"({"fund": "till"})", {{"cy", "steward"}}, {}, "coins");
    const std::string t = tranche(host, "v", 4), p = pay(host, "the mint", 4, t);
    receive(mint, "the payer", 4, p);
    const auto m = vn::ledger(books({&host, &mint}));
    s.require("a receipt into a fund kept in another unit is named, and a group declaring no division keeps what it receives", m.count("unit differs") == 1 && m.faults.size() == 1 &&
                                                                                                                                    arrival_at(m, "the mint") && arrival_at(m, "the mint")->kept == 4,
              faults(m));
  }

  // ---- 5. Random societies paid in full (W1, W2) ----
  calx::random::Stream r(20261203, 209, 1, 0);
  struct Society {
    std::vector<G> gs;
    std::vector<int> parent, depth;
    std::map<std::string, R> shares;
    std::vector<std::string> tranches;
  };
  auto make = [&](int trial) {
    Society so;
    const int n = static_cast<int>(between(r, 1, 5));
    so.parent.assign(n, -1), so.depth.assign(n, 0);
    for (int i = 1; i < n; i++) so.parent[i] = static_cast<int>(between(r, 0, i - 1)), so.depth[i] = so.depth[so.parent[i]] + 1;
    auto name = [&](int i) { return "g" + std::to_string(trial) + "-" + std::to_string(i); };
    for (int i = 0; i < n; i++) {
      Holders h{{kPersons[static_cast<std::size_t>(between(r, 0, 9))], "steward"}};
      std::set<std::string> taken{h[0].first};
      for (int k = 0, m = static_cast<int>(between(r, 1, 3)); k < m; k++) {
        std::string p = between(r, 0, 5) == 0 ? "bot" : kPersons[static_cast<std::size_t>(between(r, 0, 9))];
        if (taken.insert(p).second) h.push_back({p, "member"});
      }
      std::vector<std::string> kids;
      for (int j = i + 1; j < n; j++)
        if (so.parent[j] == i) kids.push_back(name(j)), h.push_back({name(j), "member"});
      const char* retain[] = {"0", "1/10", "1/4"};
      std::string division = between(r, 0, 1) ? R"({"by": "equal", "retain": ")" : R"({"by": "position", "weights": {"steward": 2, "member": 1}, "retain": ")";
      division += std::string(retain[between(r, 0, 2)]) + "\"}";
      std::string payoff = R"({"fund": "till", "division": )" + division;
      if (i == 0) {
        std::string sh;
        for (const auto& [p, pos] : h)
          if (between(r, 0, 2) > 0 || sh.empty()) {
            const long long w = between(r, 1, 4);
            sh += (sh.empty() ? "" : ", ") + std::string("\"") + p + "\": " + std::to_string(w);
            so.shares[p] = R(w);
          }
        payoff += R"(, "ventures": {"v": {"method": "shares", "shares": {)" + sh + "}}}";
      }
      payoff += "}";
      so.gs.push_back(found(name(i), payoff, h, kids));
    }
    for (int k = 0, m = static_cast<int>(between(r, 1, 3)); k < m; k++) so.tranches.push_back(tranche(so.gs[0], "v", between(r, 1, 400)));
    return so;
  };
  auto index = [](Society& so) {
    std::map<std::string, G*> m;
    for (auto& g : so.gs) m[g.name] = &g;
    return m;
  };
  auto all_books = [](Society& so) {
    std::vector<vn::Book> bs;
    for (auto& g : so.gs) bs.push_back({&g.s, &kOpened, &g.founding});
    return bs;
  };
  std::vector<Society> settled;
  {
    bool admitted = true, clean = true, conserved = true, quota = true, bound = true;
    std::string seen;
    for (int trial = 0; trial < 60; trial++) {
      Society so = make(trial);
      for (const auto& t : so.tranches) admitted = admitted && !t.empty();
      auto m = index(so);
      settle(m);
      const auto l = vn::ledger(all_books(so));
      clean = clean && l.clean() && l.replayed;
      if (!l.clean() && seen.empty()) seen = faults(l);
      for (const auto& w : l.standing) conserved = conserved && w.balanced() && w.settled();
      for (const auto& x : l.arrivals) {
        nomos::allocation::Apportionment a;
        for (const auto& [p, q] : x.quota) a.quota.push_back(q), a.parts.push_back(part(x, p));
        a.quota.push_back(x.kept_quota), a.parts.push_back(x.kept);
        quota = quota && nomos::allocation::within_quota(a);
      }
      // W2 against the exact division, tranche by tranche: a person paid by groups at depths d receives within Σ (d + 1) of its exact part.
      std::vector<const State*> recs;
      for (auto& g : so.gs) recs.push_back(&g.s);
      std::map<std::string, int> depth_of;
      for (std::size_t i = 0; i < so.gs.size(); i++) depth_of[so.gs[i].name] = so.depth[i];
      for (const auto& w : l.standing) {
        vn::Venture v;
        v.id = "v", v.value = R(w.amount), v.method = "shares", v.shares = so.shares;
        for (const auto& [p, x] : so.shares) v.contributions.push_back({p, "a share", R(1)});
        const auto d = vn::divide(v, recs);
        std::map<std::string, long long> slack;
        for (const auto& p : l.payments)
          if (p.tranche == w.tranche && !depth_of.count(p.to)) slack[p.to] += depth_of.at(p.group) + 1;
        for (const auto& [person, exact] : d.received) {
          const auto got = w.parties.count(person) ? w.parties.at(person) : 0;
          const R diff = R(got) - exact, limit(slack.count(person) ? slack.at(person) : 1);
          bound = bound && diff < limit && R(0) - diff < limit;
        }
      }
      settled.push_back(std::move(so));
    }
    s.require("on 60 random societies of up to five nested groups, every tranche, payment and receipt is admitted by the fold under the groups' own norms of access", admitted);
    s.require("paid in full by their stewards, every ledger is clean and replayed", clean, seen);
    s.require("every tranche settled, its units conserved exactly in funds and with persons (W1)", conserved);
    s.require("under Hamilton every part of every arrival lies within one unit of its exact share (W2)", quota);
    s.require("each person's loaves lie within Σ (d + 1) of the exact division of ventures.hpp, d the depth of each group that paid it (W2)", bound);
  }

  // ---- 6. Departures planted (W3) ----
  {
    const std::string bogus(64, 'a');
    int found_alone = 0, tried = 0;
    std::string missed;
    for (std::size_t k = 0; k < settled.size(); k++) {
      for (int plant = 0; plant < 7; plant++) {
        Society so = settled[k];
        G& host = so.gs[0];
        G& last = so.gs.back();
        const std::string t = so.tranches.front();
        put(host, act(host.steward, "deposit", host.turn++, {{"holding", "till"}, {"amount", "20"}}));  // a plain deposit, naming no venture
        std::string kind;
        bool done = false;
        if (plant == 0) {  // a payment beyond what is due
          for (const auto& p : vn::ledger(all_books(so)).payments)
            if (!done && p.group == host.name && p.tranche == t) done = !pay(host, p.to, 1, t).empty();
          kind = "overpaid";
        } else if (plant == 1)
          done = !pay(host, "jo", 1, t).empty() && !so.shares.count("jo"), kind = "not due";
        else if (plant == 2)
          done = !pay(host, "ana", 1, bogus).empty(), kind = "no tranche";
        else if (plant == 3)
          done = !receive(last, host.name, 1, bogus).empty(), kind = "no payment";
        else if (plant == 4) {
          for (const auto& p : vn::ledger(all_books(so)).payments)
            if (!done && p.status == "received") {
              G* g = nullptr;
              for (auto& x : so.gs)
                if (x.name == p.to) g = &x;
              done = !receive(*g, p.group, p.amount, p.seal).empty();
            }
          kind = "received twice";
        } else if (plant == 5)
          done = !put(host, act(host.steward, "deposit", host.turn++, {{"holding", "jar"}, {"amount", "3"}, {"venture", "v"}})).empty(), kind = "not its fund";
        else
          done = !tranche(host, "cakes", 5).empty(), kind = "undeclared venture";
        if (!done) continue;
        tried++;
        const auto l = vn::ledger(all_books(so));
        if (l.faults.size() == 1 && l.faults[0].kind == kind && balanced(l)) found_alone++;
        else if (missed.empty()) missed = kind + " -> " + faults(l);
      }
    }
    s.require("each of seven departures planted alone on a settled society (an overpayment, a payment to one owed nothing, a payment from no tranche, a receipt of no payment, a "
              "payment received twice, a venture deposited outside the fund, a tranche of an undeclared venture) is the only fault found, and the units still stand (W3)",
              tried > 300 && found_alone == tried, std::to_string(found_alone) + " of " + std::to_string(tried) + "; " + missed);
    Society so = settled.back();
    so.tranches.push_back(tranche(so.gs[0], "v", 50));
    std::map<std::string, G*> m = index(so);
    const bool nested = so.gs.size() > 1;
    settle(m, 1);
    const auto l = vn::ledger(all_books(so));
    s.require("a receipt that records a loaf more than its payment is named, the units standing with the discrepancy counted",
              !nested || (l.count("amount differs") == 1 && l.faults.size() == 1 && balanced(l)), faults(l));
  }
  return s.done();
}
