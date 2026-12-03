// Checks of ventures: value made together, divided at the venture by its method and then down the groups by each group's own charter.
//
// Groups are founded from the catalogue's community form, their members persons, an operative and other groups, each charter given a
// division in its payoff part. Checked: a group's own division (retain, weights by position, an operative's part to the person who
// answers for it); a value carried down two levels; a group declaring no division keeping what reaches it; a part held for a group whose
// record is not given; a division that does not read; the Shapley value by dividends and by worths, against nomos's Shapley value on
// random games, with its efficiency, symmetry and null players; two groups that are members of each other, solved exactly where they
// retain and refused, the class named, where they pass all among themselves; Propositions V1 (conservation), V2 (locality) and V3
// (linearity) on random societies of groups; and contributions read from posted work.

#include <communities/forms/forms.hpp>
#include <communities/ventures/ventures.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <nomos/games/claims.hpp>

#include <cmath>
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
using ventures::Rational;
namespace ch = thesmos::chronicle;
namespace cn = thesmos::constitutions;
namespace js = symploke::jsonld;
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
R q(long long a, long long b = 1) { return R(morphe::arithmetic::Integer(a), morphe::arithmetic::Integer(b)); }
long long between(calx::random::Stream& r, long long lo, long long hi) { return lo + static_cast<long long>(r.below(static_cast<std::uint64_t>(hi - lo + 1))); }
R at(const std::map<std::string, R>& m, const std::string& k) {
  const auto it = m.find(k);
  return it == m.end() ? R(0) : it->second;
}

std::string kTemplate;
const char* kPeople = R"({"id": "ana", "kind": "person"}, {"id": "ben", "kind": "person"}, {"id": "cy", "kind": "person"}, {"id": "dee", "kind": "person"}, {"id": "eve", "kind": "person"}, {"id": "bot", "kind": "operative", "controller": "ben", "provider": "a provider"})";

// The community form named `name`, with `division` (a JSON object's text, or empty for none) as its payoff's division.
std::string charter(const std::string& name, const std::string& division) {
  js::Json doc = js::parse(forms::instantiate(kTemplate, name));
  js::Json payoff = js::Json::object();
  payoff.set("returns", js::parse(R"({"basis": "acknowledgement"})"));
  if (!division.empty()) payoff.set("division", js::parse(division));
  doc.set("payoff", payoff);
  return js::dump(doc);
}
// A group founded from an empty registry with its holders; the other groups named among the holders declared as groups.
std::unique_ptr<State> found(const std::string& name, const std::string& division, const Holders& holders, const std::vector<std::string>& groups = {}, std::string* why = nullptr) {
  auto s = std::make_unique<State>(Parties{}, cn::read(charter(name, division)));
  std::string parties = std::string("[") + kPeople + R"(, {"id": ")" + name + R"(", "kind": "group"})";
  for (const auto& g : groups) parties += R"(, {"id": ")" + g + R"(", "kind": "group"})";
  parties += "]";
  Act f;
  f.author = holders.front().first, f.kind = "found", f.turn = 0, f.fields = {{"community", name}, {"parties", parties}};
  f.holders = holders;
  const auto o = ch::step(*s, f);
  if (!o.admitted) {
    if (why) *why = o.reason;
    return nullptr;
  }
  return s;
}
ventures::Venture venture(const std::string& id, R value, std::vector<ventures::Contribution> cs, std::string method = "proportional") {
  ventures::Venture v;
  v.id = id, v.value = value, v.contributions = std::move(cs), v.method = std::move(method);
  return v;
}
std::string show(const std::map<std::string, R>& m) {
  std::string out;
  for (const auto& [k, v] : m) out += (out.empty() ? "" : ", ") + k + " " + v.str();
  return out;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const std::string root = COMMUNITIES_DATA;
  kTemplate = slurp(root + "/forms/data/community.json");

  // ---- 1. One group's own division ----
  std::string why;
  auto studio = found("studio", R"({"retain": "1/10", "by": "position", "weights": {"steward": 2, "member": 1}})",
                      {{"ana", "steward"}, {"ben", "member"}, {"bot", "member"}}, {}, &why);
  if (!studio) {
    s.require("a group with a division in its payoff part is founded from the community form", false, why);
    return s.done();
  }
  {
    const auto r = ventures::rule_of(*studio);
    const auto d = ventures::divide(venture("v1", q(100), {{"studio", "the exhibition", q(1)}}), {studio.get()});
    s.require("a group's division is read from its charter's payoff part, which its admission leaves as written: retain 1/10, by position with weights 2 and 1",
              r.declared && r.fault.empty() && r.retain == q(1, 10) && r.by == "position" && r.weights.at("steward") == q(2), r.fault);
    s.require("a value of 100 reaching the studio: 10 kept in its common fund, 90 divided 2 : 1 : 1 by position; the operative's quarter goes to ben, who answers for it, "
              "so ana and ben each receive 45 and the operative nothing",
              d.ok() && at(d.retained, "studio") == q(10) && at(d.received, "ana") == q(45) && at(d.received, "ben") == q(45) && !d.received.count("bot") && d.settled() == q(100),
              d.refused + " / " + show(d.received));
    bool traced = false;
    for (const auto& h : d.hops) traced = traced || (h.from == "studio" && h.to == "ben" && has(h.why, "an operative's part") && h.amount == q(45, 2));
    s.require("each hop says why: the operative's part to ben is a hop of its own, 45/2, marked as an operative's part", traced);
  }

  // ---- 2. Down two levels, and the venture's methods ----
  auto guild = found("guild", R"({"by": "equal"})", {{"cy", "steward"}, {"studio", "member"}}, {"studio"}, &why);
  if (!guild) {
    s.require("a group whose member is another group is founded", false, why);
    return s.done();
  }
  {
    const auto d = ventures::divide(venture("v2", q(80), {{"guild", "the catalogue", q(3)}, {"dee", "the photographs", q(1)}}), {studio.get(), guild.get()});
    s.require("80 divided 3 : 1 between the guild and dee; the guild divides its 60 equally between cy and the studio; the studio keeps 3 of its 30 and divides 27: "
              "dee 20, cy 30, ana 27/2, ben 27/2, the studio's fund 3, adding to 80",
              d.ok() && at(d.at_venture, "guild") == q(60) && at(d.received, "dee") == q(20) && at(d.received, "cy") == q(30) && at(d.received, "ana") == q(27, 2) &&
                  at(d.received, "ben") == q(27, 2) && at(d.retained, "studio") == q(3) && at(d.reaching, "studio") == q(30) && d.settled() == q(80),
              d.refused + " / " + show(d.received));
    auto eq = venture("v3", q(90), {{"ana", "a", q(5)}, {"cy", "b", q(1)}, {"dee", "c", q(0)}}, "equal");
    auto sh = venture("v4", q(90), {{"ana", "a"}, {"cy", "b"}}, "shares");
    sh.shares = {{"ana", q(1)}, {"cy", q(2)}};
    const auto de = ventures::divide(eq, {}), ds = ventures::divide(sh, {});
    s.require("by equal each contributor receives alike, a measure of nothing included (30 each); by shares the declared weights 1 : 2 give 30 and 60",
              de.ok() && at(de.received, "dee") == q(30) && at(de.received, "ana") == q(30) && ds.ok() && at(ds.received, "cy") == q(60), de.refused + " / " + ds.refused);
    auto bad = venture("v5", q(10), {{"ana", "a"}}, "shares");
    bad.shares = {{"zed", q(1)}};
    const auto db = ventures::divide(bad, {});
    const auto dm = ventures::divide(venture("v6", q(10), {{"ana", "a"}}, "lottery"), {});
    s.require("a share declared for one who did not contribute, and a method not named, are refused with the reason", !db.ok() && has(db.refused, "zed") && !dm.ok() && has(dm.refused, "lottery"),
              db.refused + " / " + dm.refused);
  }

  // ---- 3. No division, a record not given, a division that does not read ----
  {
    auto plain = found("plain", "", {{"eve", "steward"}, {"dee", "member"}});
    auto broken = found("broken", R"({"retain": "3/2"})", {{"eve", "steward"}});
    auto host = found("host", R"({"by": "equal"})", {{"ana", "steward"}, {"absent", "member"}}, {"absent"});
    const auto d1 = ventures::divide(venture("v7", q(12), {{"plain", "x"}}), {plain.get()});
    const auto d2 = ventures::divide(venture("v8", q(12), {{"broken", "x"}}), {broken.get()});
    const auto d3 = ventures::divide(venture("v9", q(12), {{"host", "x"}}), {host.get()});
    s.require("a group whose charter declares no division keeps all that reaches it in its common fund, and the reading says so", d1.ok() && at(d1.retained, "plain") == q(12) && d1.received.empty() &&
              !d1.notes.empty() && has(d1.notes.front(), "declares no division"));
    s.require("a division retaining 3/2 does not read: the group keeps what reaches it, and the reading names the fault",
              d2.ok() && at(d2.retained, "broken") == q(12) && !d2.notes.empty() && has(d2.notes.front(), "outside [0, 1]"));
    s.require("a member that is a group whose record is not given has its part held for it", d3.ok() && at(d3.held, "absent") == q(6) && at(d3.received, "ana") == q(6) && d3.settled() == q(12),
              show(d3.held));
  }

  // ---- 4. The Shapley value ----
  {
    auto byd = venture("v10", q(26), {{"ana", "a"}, {"ben", "b"}, {"cy", "c"}}, "shapley");
    byd.dividends = {{{"ana"}, q(10)}, {{"ben"}, q(10)}, {{"ana", "ben"}, q(6)}};
    auto byw = venture("v11", q(26), {{"ana", "a"}, {"ben", "b"}, {"cy", "c"}}, "shapley");
    byw.worths = {{{"ana"}, q(10)}, {{"ben"}, q(10)}, {{"ana", "ben"}, q(26)}};
    const auto d1 = ventures::divide(byd, {}), d2 = ventures::divide(byw, {});
    s.require("by dividends, a synergy of 6 between ana and ben is shared by those two alone: 13 each, and cy, who adds nothing, receives nothing",
              d1.ok() && at(d1.received, "ana") == q(13) && at(d1.received, "ben") == q(13) && !d1.received.count("cy"), d1.refused + " / " + show(d1.received));
    s.require("the same game given by worths, coalitions not listed worth what their best listed part is worth, gives the same division", d2.ok() && d2.received == d1.received,
              d2.refused + " / " + show(d2.received));
    calx::random::Stream g(20261203, 1, 0, 0);
    double worst = 0;
    bool efficient = true, symmetric = true;
    for (int trial = 0; trial < 60; trial++) {
      const int n = 2 + static_cast<int>(between(g, 0, 4));
      std::vector<std::string> players;
      for (int i = 0; i < n; i++) players.push_back("p" + std::to_string(i));
      std::vector<double> dw(std::size_t{1} << n, 0.0);
      std::vector<std::pair<ventures::Coalition, R>> worths;
      // A worth for every coalition, as a sum of non-negative dividends so that no one's value is negative; p0 and p1 symmetric.
      std::vector<long long> div(std::size_t{1} << n, 0);
      for (std::size_t S = 1; S < div.size(); S++) div[S] = static_cast<long long>(between(g, 0, 9));
      for (std::size_t S = 1; S < div.size(); S++) {
        std::size_t swapped = S & ~std::size_t{3};
        if (S & 1) swapped |= 2;
        if (S & 2) swapped |= 1;
        if (swapped < S) div[S] = div[swapped];
      }
      for (std::size_t S = 1; S < div.size(); S++) {
        long long w = 0;
        for (std::size_t T = S; T > 0; T = (T - 1) & S) w += div[T];
        dw[S] = static_cast<double>(w);
        ventures::Coalition c;
        for (int i = 0; i < n; i++)
          if (S >> i & 1) c.push_back(players[i]);
        worths.push_back({c, q(w)});
      }
      const auto exact = ventures::shapley(players, {}, worths);
      const auto approx = nomos::games::shapley(static_cast<std::size_t>(n), [&](std::uint32_t S) { return dw[S]; });
      R sum(0);
      for (int i = 0; i < n; i++) {
        const R& x = exact.at(players[i]);
        sum = sum + x;
        worst = std::max(worst, std::fabs(x.numerator().to_double() / x.denominator().to_double() - approx[i]));
      }
      efficient = efficient && sum == q(static_cast<long long>(dw.back()));
      symmetric = symmetric && exact.at("p0") == exact.at("p1");
    }
    s.require("on 60 random games of two to six players the exact Shapley value by Möbius inversion agrees with nomos's to 1e-9, is efficient exactly, and gives two "
              "symmetric players the same",
              worst < 1e-9 && efficient && symmetric, "worst " + std::to_string(worst));
    auto neg = venture("v12", q(10), {{"ana", "a"}, {"ben", "b"}}, "shapley");
    neg.dividends = {{{"ana"}, q(5)}, {{"ana", "ben"}, q(-4)}};
    const auto dn = ventures::divide(neg, {});
    s.require("a game that gives a contributor a negative value is refused: a venture divides no debt", !dn.ok() && has(dn.refused, "negative"), dn.refused);
  }

  // ---- 5. Groups that are members of each other ----
  {
    auto a = found("alpha", R"({"retain": "1/2", "by": "shares", "shares": {"beta": 1}})", {{"ana", "steward"}, {"beta", "member"}}, {"beta"});
    auto b = found("beta", R"({"retain": "1/2", "by": "shares", "shares": {"alpha": 1}})", {{"ben", "steward"}, {"alpha", "member"}}, {"alpha"});
    const auto d = ventures::divide(venture("v13", q(100), {{"alpha", "x"}}), {a.get(), b.get()});
    s.require("alpha and beta, each a member of the other and each passing half to the other: what reaches them is s (I − Q)⁻¹, 400/3 and 200/3, and their funds keep "
              "200/3 and 100/3, adding to 100 exactly",
              d.ok() && at(d.reaching, "alpha") == q(400, 3) && at(d.reaching, "beta") == q(200, 3) && at(d.retained, "alpha") == q(200, 3) && at(d.retained, "beta") == q(100, 3) &&
                  d.settled() == q(100),
              d.refused + " / " + show(d.reaching));
    auto c = found("gamma", R"({"by": "shares", "shares": {"delta": 1}})", {{"ana", "steward"}, {"delta", "member"}}, {"delta"});
    auto e = found("delta", R"({"by": "shares", "shares": {"gamma": 1}})", {{"ben", "steward"}, {"gamma", "member"}}, {"gamma"});
    const auto dc = ventures::divide(venture("v14", q(100), {{"gamma", "x"}}), {c.get(), e.get()});
    s.require("gamma and delta passing all they receive to each other make a closed class: the division is refused and the class named, nothing divided",
              !dc.ok() && has(dc.refused, "gamma") && has(dc.refused, "delta") && dc.received.empty(), dc.refused);
  }

  // ---- 6. Propositions V1, V2 and V3 on random societies ----
  {
    calx::random::Stream g(73, 2, 0, 0);
    const std::vector<std::string> people = {"ana", "ben", "cy", "dee", "eve", "bot"};
    int societies = 0, conserved = 0, local = 0, linear = 0, founded_all = 0;
    std::string first;
    for (int trial = 0; trial < 40; trial++) {
      const int k = 3 + static_cast<int>(between(g, 0, 5));
      std::vector<std::string> names;
      for (int i = 0; i < k; i++) names.push_back("g" + std::to_string(i));
      // Members: groups of later index (so the graph of groups has no cycle), and persons or the operative.
      std::vector<Holders> holders(k);
      std::vector<std::string> divisions(k);
      for (int i = 0; i < k; i++) {
        holders[i].push_back({people[between(g, 0, 4)], "steward"});
        for (int j = i + 1; j < k; j++)
          if (g.uniform() < 0.35) holders[i].push_back({names[j], "member"});
        for (const auto& p : people)
          if (g.uniform() < 0.3 && p != holders[i].front().first) holders[i].push_back({p, "member"});
        const double u = g.uniform();
        const std::string retain = std::vector<std::string>{"0", "1/10", "1/3", "1"}[between(g, 0, 3)];
        if (u < 0.15) divisions[i] = "";
        else if (u < 0.5) divisions[i] = R"({"retain": ")" + retain + R"(", "by": "equal"})";
        else if (u < 0.8) divisions[i] = R"({"retain": ")" + retain + R"(", "by": "position", "weights": {"steward": )" + std::to_string(between(g, 1, 3)) + R"(, "member": 1}})";
        else {
          std::string sh;
          for (const auto& [p, pos] : holders[i]) sh += (sh.empty() ? "" : ", ") + std::string("\"") + p + "\": " + std::to_string(between(g, 0, 4));
          divisions[i] = R"({"retain": ")" + retain + R"(", "by": "shares", "shares": {)" + sh + "}}";
        }
      }
      std::vector<std::unique_ptr<State>> states;
      std::vector<const State*> recs;
      bool ok = true;
      for (int i = 0; i < k && ok; i++) {
        auto st = found(names[i], divisions[i], holders[i], names, &why);
        if (!st) ok = false, first = first.empty() ? names[i] + ": " + why : first;
        else recs.push_back(st.get()), states.push_back(std::move(st));
      }
      if (!ok) continue;
      founded_all++;
      std::vector<ventures::Contribution> cs;
      for (int i = 0; i < k; i++)
        if (g.uniform() < 0.5) cs.push_back({names[i], "work", q(static_cast<long long>(between(g, 1, 5)))});
      cs.push_back({people[between(g, 0, 5)], "work", q(static_cast<long long>(between(g, 1, 5)))});
      const R a = q(static_cast<long long>(between(g, 1, 1000)), static_cast<long long>(between(g, 1, 7)));
      const R b = q(static_cast<long long>(between(g, 1, 1000)), 3);
      const auto da = ventures::divide(venture("a", a, cs), recs), db = ventures::divide(venture("b", b, cs), recs), dab = ventures::divide(venture("ab", a + b, cs), recs);
      if (!da.ok() || !db.ok() || !dab.ok()) {
        if (first.empty()) first = da.refused + db.refused + dab.refused;
        continue;
      }
      societies++;
      conserved += da.settled() == a && db.settled() == b && dab.settled() == a + b && !da.received.count("bot");
      // V2: what each group passes to each party, over what reaches it, is the fraction its charter declares (an operative's to ben).
      bool loc = true;
      for (const auto& st : states) {
        const R reach = at(da.reaching, st->community);
        if (reach.is_zero()) continue;
        const auto r = ventures::rule_of(*st);
        std::map<std::string, R> want, got;
        if (r.declared) {
          for (const auto& [p, f] : ventures::fractions(*st, r)) want[p == "bot" ? "ben" : p] = at(want, p == "bot" ? "ben" : p) + f;
          R kept = R(1);
          for (const auto& [p, f] : want) kept = kept - f;
          if (!kept.is_zero()) want[st->community] = kept;
        } else
          want[st->community] = R(1);
        for (const auto& h : da.hops)
          if (h.from == st->community) got[h.to] = at(got, h.to) + h.amount / reach;
        loc = loc && want == got;
      }
      local += loc;
      bool lin = true;
      for (auto m : {&ventures::Division::received, &ventures::Division::retained, &ventures::Division::held}) {
        std::set<std::string> keys;
        for (const auto& [kk, v] : dab.*m) keys.insert(kk);
        for (const auto& [kk, v] : da.*m) keys.insert(kk);
        for (const auto& [kk, v] : db.*m) keys.insert(kk);
        for (const auto& kk : keys) lin = lin && at(dab.*m, kk) == at(da.*m, kk) + at(db.*m, kk);
      }
      linear += lin;
    }
    s.require("random societies of three to eight groups, persons and an operative are founded and divided (at least 30 of 40)", societies >= 30 && founded_all == societies,
              std::to_string(societies) + " divided, " + std::to_string(founded_all) + " founded; " + first);
    s.require("Proposition V1: on every random society what the persons, the funds and the parts held receive adds to the value exactly, and no operative holds anything",
              conserved == societies, std::to_string(conserved) + " of " + std::to_string(societies));
    s.require("Proposition V2: on every random society each group passes to each member, over what reaches it, exactly the fraction its own charter declares", local == societies,
              std::to_string(local) + " of " + std::to_string(societies));
    s.require("Proposition V3: on every random society the division of a + b is the division of a plus the division of b, party by party, fund by fund", linear == societies,
              std::to_string(linear) + " of " + std::to_string(societies));
  }

  // ---- 6b. A group funding what was formed within it ----
  {
    auto bakery = found("bakery", R"({"retain": "1/10", "by": "shares", "shares": {"ana": 1, "ben": 1, "ovens": 2, "old ovens": 5}})", {{"ana", "steward"}, {"ben", "member"}});
    auto ovens = found("ovens", R"({"by": "equal"})", {{"ana", "steward"}, {"ben", "member"}});
    thesmos::chronicle::State::Formed standing, gone;
    standing.name = "ovens", standing.kind = "working group", standing.status = "founded";
    gone.name = "old ovens", gone.kind = "working group", gone.status = "ended";
    bakery->formed["ovens"] = standing, bakery->formed["old ovens"] = gone;
    const auto d = ventures::divide(venture("v16", q(100), {{"bakery", "bread", q(3)}, {"cy", "flour", q(1)}}), {bakery.get(), ovens.get()});
    s.require("a division by shares may name a group formed within the group, which holds no position there, and not one that has ended: of the bakery's 75, "
              "15/2 is kept, 135/8 goes to ana and to ben and 135/4 to the ovens, which divides it equally; ana and ben each receive 135/4, cy 25",
              d.ok() && at(d.reaching, "ovens") == q(135, 4) && at(d.received, "ana") == q(135, 4) && at(d.received, "ben") == q(135, 4) && at(d.received, "cy") == q(25) &&
                  at(d.retained, "bakery") == q(15, 2) && !d.reaching.count("old ovens") && d.settled() == q(100),
              d.refused + " / " + show(d.received) + " / " + show(d.reaching));
  }

  // ---- 7. Contributions read from posted work ----
  {
    State st = *studio;
    thesmos::work::Item done, open;
    done.id = "w1", done.kind = "section";
    thesmos::work::Taking t;
    t.commitment = "c1", t.taker = "ana", t.accepted = true;
    done.takings.push_back(t);
    thesmos::work::Review rv;
    rv.by = "ben", rv.verdict = "adopt";
    done.reviews.push_back(rv);
    open.id = "w2", open.kind = "section";
    t.commitment = "c2", t.taker = "cy", t.accepted = false;
    open.takings.push_back(t);
    st.work_items["w1"] = done, st.work_items["w2"] = open;
    ventures::Reading r;
    r.reviewer = q(1, 4);
    const auto cs = ventures::from_work(st, r);
    const auto d = ventures::divide(venture("v15", q(50), cs), {});
    s.require("contributions read from posted work: the accepted section's taker counts 1 and its reviewer 1/4, the item not accepted nothing; 50 divides as 40 and 10",
              cs.size() == 2 && d.ok() && at(d.received, "ana") == q(40) && at(d.received, "ben") == q(10) && !d.received.count("cy"), d.refused + " / " + show(d.received));
  }
  return s.done();
}
