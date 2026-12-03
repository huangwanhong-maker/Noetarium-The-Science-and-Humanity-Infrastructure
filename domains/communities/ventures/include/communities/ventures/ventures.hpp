// Ventures: value made together, divided where it was made and then by each group's own law, down to the persons who answer for it.
//
// A venture is a work to which several parties contributed: persons, operatives, and groups, which are parties too. When it realises a
// value (a declared amount in a declared unit), the value is divided in two stages.
//
//   1. At the venture, among its contributors, by the venture's declared method:
//        equal         each contributor alike
//        proportional  in proportion to the measures of their contributions (an accepted delivery, hours, a share of the text)
//        shares        by weights the contributors declared, an agreement
//        shapley       by the Shapley value of a declared cooperative game among the contributors, given either by its Harsanyi
//                      dividends (the surplus each coalition makes beyond what its parts make) or by the worth of coalitions. The
//                      Shapley value gives each player the dividends of the coalitions it belongs to, split equally within each
//                      (Harsanyi 1963), so a synergy between two contributors is shared by those two and by no one else.
//      Under shapley the game measures what each contributes; the value realised is divided in proportion to the Shapley value.
//
//   2. Down the groups. What reaches a group is divided by the group's own charter: its payoff part's division (one of Ostrom's payoff
//      rules), which no fold reads and which a group amends by a bill like any other part:
//
//        "payoff": {"division": {"retain": "1/10", "by": "position", "weights": {"steward": 2, "member": 1}}}
//
//      retain     the share kept in the group's common fund, a rational in [0, 1] (0 when not written)
//      by         equal (each party holding any position, once), position (the sum of the declared weights of the positions a party
//                 holds; a position not weighted counts nothing), shares (declared weights by party: a party holding a position, or a
//                 group formed within this one that has not ended, which is no member of it but which it may fund)
//      A group whose charter declares no division keeps all that reaches it in its common fund: no division is presumed for a group,
//      since how it spends what it holds is its own decision. A member that is a group whose record is given divides in turn by its own
//      charter; an operative's part goes to the party that answers for it (its origin under control, thesmos's kernel), since an operative
//      holds no account of its own; a group named whose record is not given has its part held for it.
//
// Proposition V1 (conservation). Let the groups reached be the transient states and the persons, the common funds and the parts held the
// absorbing states of a chain whose rows are the fractions each group passes. When no set of groups passes all it receives among
// themselves (no closed class), I − Q is invertible and what reaches the groups is s (I − Q)⁻¹, s what reaches them directly; what the
// persons, the funds and the parts held receive adds to the value exactly. When a closed class exists the value would circulate without
// end; the division is refused and the class named. (Kemeny and Snell, Finite Markov Chains, 1960, Theorem 3.2.1.)
//
// Proposition V2 (locality). What a group passes to each of its members, over what reaches it, is the fraction its own charter declares:
// a group's law governs what reaches it and nothing else.
//
// Proposition V3 (linearity). The division of two values together is the sum of their divisions, whatever the order in which ventures
// are settled; with the method and the records fixed, the division is linear in the value.
//
// All amounts are exact rationals (morphe). The division is a reading of the records under their declared rules; paying it is an act of
// whatever circulation the groups use, and is not done here.

#pragma once

#include <thesmos/chronicle/chronicle.hpp>

#include <morphe/algebra/field_matrix.hpp>
#include <morphe/arithmetic/rational.hpp>
#include <morphe/combinatorics/mobius.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace communities::ventures {

using morphe::arithmetic::Rational;
using thesmos::chronicle::State;
using Json = symploke::jsonld::Json;
using Coalition = std::vector<std::string>;

struct Contribution {
  std::string party, what;  // who contributed, and what (an artefact, a work item)
  Rational measure{1};      // its measure, read by the proportional method
};

struct Venture {
  std::string id, unit;
  Rational value{0};
  std::vector<Contribution> contributions;
  std::string method = "proportional";                          // equal, proportional, shares, shapley
  std::map<std::string, Rational> shares;                       // shares: weights declared by party
  std::vector<std::pair<Coalition, Rational>> dividends, worths;  // shapley: the game, by dividends or by worths (one of the two)
};

// A group's division as its charter declares it.
struct Rule {
  bool declared = false;
  Rational retain{0};
  std::string by = "equal";  // equal, position, shares
  std::map<std::string, Rational> weights;  // by position: a weight for each position named; by shares: for each party named
  std::string fault;         // why the declaration does not read; a rule that does not read is not applied
};

struct Hop {
  std::string from, to, why;  // from the venture or a group, to a party, a group, a fund or a part held
  Rational amount{0};
};

struct Division {
  std::string refused;                         // why no division was made (a closed class, a rule that does not read), else empty
  std::map<std::string, Rational> at_venture;  // stage one: what each contributor's part is
  std::map<std::string, Rational> received;    // what reaches each party that is not a group: persons, organisations
  std::map<std::string, Rational> retained;    // what each group keeps in its common fund
  std::map<std::string, Rational> held;        // what is held for a group whose record was not given
  std::map<std::string, Rational> reaching;    // what reaches each group, from the venture and from the groups it is a member of
  std::vector<Hop> hops;
  std::vector<std::string> notes;
  bool ok() const { return refused.empty(); }
  Rational settled() const {
    Rational t(0);
    for (const auto* m : {&received, &retained, &held})
      for (const auto& [k, v] : *m) t = t + v;
    return t;
  }
};

namespace detail {
inline Rational number(const Json& j, const std::string& what) {
  if (j.is_number()) return Rational::parse(j.lexical.empty() ? std::to_string(static_cast<long long>(j.number)) : j.lexical);
  if (j.is_string()) return Rational::parse(j.text);
  throw std::invalid_argument(what + " is not a number");
}
inline void add(std::map<std::string, Rational>& m, const std::string& k, const Rational& v) {
  auto it = m.find(k);
  if (it == m.end()) m.emplace(k, v);
  else it->second = it->second + v;
}
}  // namespace detail

// ---- A group's division, read from its charter --------------------------------------------------------------------------------------

inline Rule rule_of(const State& g) {
  Rule r;
  const Json& doc = g.rules.source;
  const Json* payoff = doc.is_object() ? doc.get("payoff") : nullptr;
  const Json* d = payoff && payoff->is_object() ? payoff->get("division") : nullptr;
  if (!d) return r;
  r.declared = true;
  try {
    if (!d->is_object()) throw std::invalid_argument("the division is not an object");
    if (const Json* x = d->get("retain")) r.retain = detail::number(*x, "retain");
    if (r.retain < Rational(0) || r.retain > Rational(1)) throw std::invalid_argument("retain lies outside [0, 1]");
    if (const Json* x = d->get("by")) {
      if (!x->is_string()) throw std::invalid_argument("by is not a word");
      r.by = x->text;
    }
    if (r.by != "equal" && r.by != "position" && r.by != "shares") throw std::invalid_argument("by is " + r.by + ", not equal, position or shares");
    const Json* w = d->get(r.by == "shares" ? "shares" : "weights");
    if (r.by != "equal") {
      if (!w || !w->is_object()) throw std::invalid_argument("by " + r.by + " needs its " + std::string(r.by == "shares" ? "shares" : "weights"));
      for (const auto& [name, v] : w->members) {
        r.weights[name] = detail::number(v, "the weight of " + name);
        if (r.weights[name] < Rational(0)) throw std::invalid_argument("the weight of " + name + " is negative");
      }
    }
  } catch (const std::exception& e) {
    r.fault = e.what();
  }
  return r;
}

// The fractions a group passes to its members under its rule: each member party with its fraction of what reaches the group (summing to
// 1 − retain), and why. Parties holding no position receive nothing, save a group formed within it named by shares. Where the weights add
// to nothing, all is retained.
inline std::vector<std::pair<std::string, Rational>> fractions(const State& g, const Rule& r, std::string* why = nullptr) {
  std::vector<std::pair<std::string, Rational>> out;
  if (!r.declared || !r.fault.empty()) return out;
  std::map<std::string, Rational> weight;
  for (const auto& [key, since] : g.positions) {
    const auto& [party, position] = key;
    if (party == g.community) continue;
    if (r.by == "equal") weight[party] = Rational(1);
    else if (r.by == "position") {
      const auto it = r.weights.find(position);
      if (it != r.weights.end()) detail::add(weight, party, it->second);
    } else {
      const auto it = r.weights.find(party);
      if (it != r.weights.end()) weight[party] = it->second;
    }
  }
  // By shares, a group formed within this one and not ended may be named though it holds no position here: its register is part of
  // this group's own record, and a group may fund what it formed.
  if (r.by == "shares")
    for (const auto& [name, f] : g.formed)
      if (f.status != "ended" && !weight.count(name))
        if (const auto it = r.weights.find(name); it != r.weights.end()) weight[name] = it->second;
  Rational total(0);
  for (const auto& [p, w] : weight) total = total + w;
  if (total.is_zero()) {
    if (why) *why = "no member's weight under its division";
    return out;
  }
  const Rational passed = Rational(1) - r.retain;
  for (const auto& [p, w] : weight)
    if (!w.is_zero()) out.emplace_back(p, passed * w / total);
  if (why) *why = "by " + r.by;
  return out;
}

// ---- Stage one: the venture's own method --------------------------------------------------------------------------------------------

// The Shapley value of a game among `players`: from dividends directly (any number of players), or from worths by Möbius inversion on
// the subsets (at most 20 players), a coalition not listed being worth the most of the listed coalitions it contains (what its parts
// can make, it can make). Each dividend is split equally among the coalition's members.
inline std::map<std::string, Rational> shapley(const std::vector<std::string>& players, const std::vector<std::pair<Coalition, Rational>>& dividends,
                                               const std::vector<std::pair<Coalition, Rational>>& worths) {
  std::map<std::string, std::size_t> place;
  for (std::size_t k = 0; k < players.size(); k++) place[players[k]] = k;
  auto mask_of = [&](const Coalition& c) {
    std::uint32_t m = 0;
    for (const auto& p : c) {
      const auto it = place.find(p);
      if (it == place.end()) throw std::invalid_argument("the coalition names " + p + ", who did not contribute");
      m |= std::uint32_t{1} << it->second;
    }
    if (m == 0) throw std::invalid_argument("an empty coalition is declared");
    return m;
  };
  std::map<std::string, Rational> phi;
  for (const auto& p : players) phi[p] = Rational(0);
  if (!dividends.empty()) {
    for (const auto& [c, d] : dividends) {
      std::set<std::string> members(c.begin(), c.end());
      if (members.size() != c.size()) throw std::invalid_argument("a coalition names a party twice");
      mask_of(c);
      const Rational each = d / Rational(static_cast<long long>(members.size()));
      for (const auto& p : members) phi[p] = phi[p] + each;
    }
    return phi;
  }
  if (players.size() > 20) throw std::invalid_argument("a game by worths takes at most 20 contributors; give its dividends instead");
  const std::size_t N = std::size_t{1} << players.size();
  std::vector<Rational> f(N, Rational(0));
  std::vector<char> listed(N, 0);
  for (const auto& [c, w] : worths) {
    const auto m = mask_of(c);
    if (listed[m]) throw std::invalid_argument("a coalition's worth is declared twice");
    f[m] = w, listed[m] = 1;
  }
  for (std::size_t S = 1; S < N; S++)  // the closure: a coalition is worth at least what a listed coalition within it is worth
    if (!listed[S]) {
      Rational best(0);
      for (std::size_t T = (S - 1) & S; T > 0; T = (T - 1) & S)
        if (listed[T] && f[T] > best) best = f[T];
      f[S] = best;
    }
  const auto g = morphe::combinatorics::subset_mobius(f);
  for (std::size_t S = 1; S < N; S++) {
    if (g[S].is_zero()) continue;
    const Rational each = g[S] / Rational(static_cast<long long>(__builtin_popcountll(S)));
    for (std::size_t i = 0; i < players.size(); i++)
      if (S >> i & 1) phi[players[i]] = phi[players[i]] + each;
  }
  return phi;
}

// What each contributor's part of the venture's value is, by its method; throws with the reason where the method cannot be applied.
inline std::map<std::string, Rational> at_venture(const Venture& v) {
  if (v.contributions.empty()) throw std::invalid_argument("the venture names no contribution");
  if (v.value < Rational(0)) throw std::invalid_argument("the venture's value is negative");
  std::vector<std::string> players;
  std::map<std::string, Rational> measure;
  for (const auto& c : v.contributions) {
    if (c.party.empty()) throw std::invalid_argument("a contribution names no party");
    if (c.measure < Rational(0)) throw std::invalid_argument("a contribution's measure is negative");
    if (!measure.count(c.party)) players.push_back(c.party);
    detail::add(measure, c.party, c.measure);
  }
  std::map<std::string, Rational> weight;
  if (v.method == "equal")
    for (const auto& p : players) weight[p] = Rational(1);
  else if (v.method == "proportional")
    weight = measure;
  else if (v.method == "shares") {
    for (const auto& [p, w] : v.shares) {
      if (!measure.count(p)) throw std::invalid_argument("a share is declared for " + p + ", who did not contribute");
      if (w < Rational(0)) throw std::invalid_argument("the share of " + p + " is negative");
      weight[p] = w;
    }
  } else if (v.method == "shapley") {
    if (v.dividends.empty() == v.worths.empty()) throw std::invalid_argument("a game is given by its dividends or by its worths, one of the two");
    weight = shapley(players, v.dividends, v.worths);
    for (const auto& [p, w] : weight)
      if (w < Rational(0)) throw std::invalid_argument("the game gives " + p + " a negative value; a venture divides no debt");
  } else
    throw std::invalid_argument("the method is " + v.method + ", not equal, proportional, shares or shapley");
  Rational total(0);
  for (const auto& [p, w] : weight) total = total + w;
  if (total.is_zero()) throw std::invalid_argument("the contributors' weights add to nothing");
  std::map<std::string, Rational> out;
  for (const auto& p : players)
    if (weight.count(p) && !weight.at(p).is_zero()) out[p] = v.value * weight.at(p) / total;
  return out;
}

// ---- Stage two: down the groups -----------------------------------------------------------------------------------------------------

// The venture's value divided, first by its method and then by the charters of the groups it reaches. `records` are the groups' records
// (each at its reading turn); the parties of every record are read together to know who is an operative and who answers for it.
inline Division divide(const Venture& v, const std::vector<const State*>& records) {
  Division out;
  std::map<std::string, const State*> group;
  thesmos::kernel::Parties parties;
  for (const State* s : records) {
    if (!s) continue;
    if (group.count(s->community)) {
      out.refused = "two records are given for the group " + s->community;
      return out;
    }
    group[s->community] = s;
    for (const auto& [id, p] : s->parties.all())
      if (!parties.has(id)) parties.add(p);
  }
  try {
    out.at_venture = at_venture(v);
  } catch (const std::exception& e) {
    out.refused = e.what();
    return out;
  }
  auto is_group_named = [&](const std::string& id) { return parties.has(id) && parties.at(id).kind == thesmos::kernel::Kind::community; };
  // Where a part sent to a party goes: a group with its record (transient), an operative's origin, a part held, or the party itself.
  struct Target {
    std::string node, why;  // "g:" a group, "p:" a party, "h:" held for a group
  };
  std::function<Target(const std::string&)> target = [&](const std::string& id) -> Target {
    if (group.count(id)) return {"g:" + id, ""};
    if (parties.has(id) && parties.at(id).kind == thesmos::kernel::Kind::operative) {
      const std::string o = thesmos::kernel::origin(parties, id);
      if (o != id) {
        Target t = target(o);
        t.why = "an operative's part, to " + o + ", who answers for it";
        return t;
      }
      return {"p:" + id, "an operative that answers to no one declared keeps its part"};
    }
    if (is_group_named(id)) return {"h:" + id, "held for a group whose record is not given"};
    return {"p:" + id, ""};
  };
  // The graph of groups: for each group reached, its passes.
  struct Pass {
    std::string node, party, why;
    Rational fraction;
  };
  std::map<std::string, std::vector<Pass>> passes;  // group -> passes (to groups, parties, held), excluding its fund
  std::map<std::string, Rational> keep;             // group -> fraction kept in its fund
  std::vector<std::string> order;                   // groups reached, in the order first reached
  std::set<std::string> reached;
  std::function<void(const std::string&)> reach = [&](const std::string& g) {
    if (!reached.insert(g).second) return;
    order.push_back(g);
    const State& s = *group.at(g);
    const Rule r = rule_of(s);
    if (!r.fault.empty()) {
      out.notes.push_back("the division of " + g + " does not read (" + r.fault + "); all that reaches it is kept in its fund");
      keep[g] = Rational(1);
      return;
    }
    if (!r.declared) {
      out.notes.push_back(g + " declares no division; what reaches it is kept in its common fund");
      keep[g] = Rational(1);
      return;
    }
    std::string why;
    const auto fr = fractions(s, r, &why);
    Rational passed(0);
    for (const auto& [party, f] : fr) {
      const Target t = target(party);
      passes[g].push_back({t.node, party, why + (t.why.empty() ? "" : "; " + t.why), f});
      passed = passed + f;
      if (t.node.rfind("g:", 0) == 0) reach(t.node.substr(2));
    }
    keep[g] = Rational(1) - passed;
    if (fr.empty()) out.notes.push_back(g + ": " + why + "; what reaches it is kept in its fund");
  };
  // Stage one's parts, sent to their targets.
  std::map<std::string, Rational> direct;  // group -> what reaches it from the venture
  for (const auto& [party, amount] : out.at_venture) {
    const Target t = target(party);
    out.hops.push_back({"venture " + v.id, t.node.substr(2), "by " + v.method + (t.why.empty() ? "" : "; " + t.why), amount});
    if (t.node[0] == 'g') detail::add(direct, t.node.substr(2), amount), reach(t.node.substr(2));
    else if (t.node[0] == 'h') detail::add(out.held, t.node.substr(2), amount);
    else detail::add(out.received, t.node.substr(2), amount);
  }
  if (order.empty()) return out;
  // Whether the groups' graph has a cycle; if not, propagate in a topological order, else solve s (I − Q)⁻¹ exactly.
  std::map<std::string, std::size_t> at;
  for (std::size_t k = 0; k < order.size(); k++) at[order[k]] = k;
  const std::size_t n = order.size();
  std::vector<std::vector<std::pair<std::size_t, Rational>>> edges(n);
  for (const auto& [g, ps] : passes)
    for (const auto& p : ps)
      if (p.node[0] == 'g') edges[at.at(g)].emplace_back(at.at(p.node.substr(2)), p.fraction);
  std::vector<int> indegree(n, 0);
  for (const auto& es : edges)
    for (const auto& [j, f] : es) indegree[j]++;
  std::vector<std::size_t> topo;
  {
    std::vector<int> d = indegree;
    std::vector<std::size_t> ready;
    for (std::size_t k = 0; k < n; k++)
      if (d[k] == 0) ready.push_back(k);
    while (!ready.empty()) {
      const std::size_t k = ready.back();
      ready.pop_back();
      topo.push_back(k);
      for (const auto& [j, f] : edges[k])
        if (--d[j] == 0) ready.push_back(j);
    }
  }
  std::vector<Rational> total(n, Rational(0));
  for (const auto& [g, a] : direct) total[at.at(g)] = a;
  if (topo.size() == n) {
    for (const std::size_t k : topo)
      for (const auto& [j, f] : edges[k]) total[j] = total[j] + total[k] * f;
  } else {
    morphe::algebra::FieldMatrix<Rational> M = morphe::algebra::FieldMatrix<Rational>::identity(n);  // I − Q
    for (std::size_t k = 0; k < n; k++)
      for (const auto& [j, f] : edges[k]) M(k, j) = M(k, j) - f;
    try {
      const auto inv = M.inverse();
      std::vector<Rational> s = total;
      for (std::size_t j = 0; j < n; j++) {
        Rational x(0);
        for (std::size_t k = 0; k < n; k++)
          if (!s[k].is_zero()) x = x + s[k] * inv(k, j);
        total[j] = x;
      }
    } catch (const std::domain_error&) {
      // A closed class: groups from which nothing leaves the groups. Name those that reach no fund, party or part held.
      std::vector<char> exits(n, 0);
      for (std::size_t k = 0; k < n; k++) {
        if (!keep[order[k]].is_zero()) exits[k] = 1;
        for (const auto& p : passes[order[k]])
          if (p.node[0] != 'g') exits[k] = 1;
      }
      for (bool changed = true; changed;) {
        changed = false;
        for (std::size_t k = 0; k < n; k++)
          if (!exits[k])
            for (const auto& [j, f] : edges[k])
              if (exits[j]) exits[k] = 1, changed = true;
      }
      std::string names;
      for (std::size_t k = 0; k < n; k++)
        if (!exits[k]) names += (names.empty() ? "" : ", ") + order[k];
      out.refused = "the groups " + names + " pass all they receive among themselves, so the value would circulate without end";
      out.hops.clear(), out.received.clear(), out.held.clear();
      return out;
    }
  }
  for (std::size_t k = 0; k < n; k++) {
    const std::string& g = order[k];
    out.reaching[g] = total[k];
    if (total[k].is_zero()) continue;
    if (!keep[g].is_zero()) {
      const Rational kept = total[k] * keep[g];
      detail::add(out.retained, g, kept);
      out.hops.push_back({g, g, "kept in its common fund", kept});
    }
    for (const auto& p : passes[g]) {
      const Rational a = total[k] * p.fraction;
      out.hops.push_back({g, p.node.substr(2), p.why, a});
      if (p.node[0] == 'p') detail::add(out.received, p.node.substr(2), a);
      else if (p.node[0] == 'h') detail::add(out.held, p.node.substr(2), a);
    }
  }
  return out;
}

// ---- Contributions read from a record -----------------------------------------------------------------------------------------------

// Contributions read from a group's posted work (thesmos's decision 0012): each accepted taking of an item a contribution of its taker,
// and each review of such an item one of its reviewer, measured by the declared weight of the role (a role weighted nothing is left out).
// Items are those of the kinds named, or those named, or every item when neither is given.
struct Reading {
  Rational taker{1}, reviewer{0};
  std::set<std::string> kinds, items;
};

inline std::vector<Contribution> from_work(const State& s, const Reading& r = {}) {
  std::vector<Contribution> out;
  for (const auto& [id, item] : s.work_items) {
    if (!r.items.empty() && !r.items.count(id)) continue;
    if (!r.kinds.empty() && !r.kinds.count(item.kind)) continue;
    bool any = false;
    for (const auto& t : item.takings)
      if (t.accepted) {
        any = true;
        if (!r.taker.is_zero()) out.push_back({t.taker, id, r.taker});
      }
    if (any && !r.reviewer.is_zero())
      for (const auto& rv : item.reviews) out.push_back({rv.by, id + " (review)", r.reviewer});
  }
  return out;
}

}  // namespace communities::ventures
