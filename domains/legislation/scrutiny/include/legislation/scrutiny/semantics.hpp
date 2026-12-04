// What a law means for conduct under one reading of its open terms: each conduct's standing (lawful or not), what it is paid and what
// it risks, the quantities it carries, and the rules that say so; and the game a society plays under it (ADR 0211).
//
// Under an interpretation ι (a reading of each open term), a rule applies when every reading it names is ι's. The effects on a
// conduct are those of the rules that apply to it: transfers and quantities add; it is unlawful when any rule that applies prohibits
// it (a prohibition prevails, as in thesmos's norms of access), and its sanction is the largest of theirs. The payoff of a conduct at a
// profile x is
//
//     π_ka(x) = base_ka + Σ interactions w · x_qb + transfer_ka − [unlawful_ka] (scruple_k + sanction_ka · d(x)),
//     d(x)   = min(1, max(floor, capacity / Σ_{k, a unlawful} m_k x_ka)),
//
// so that one shared capacity of enforcement is spread over all unlawful conduct (d = 1 where none is unlawful or the capacity is
// unbounded). The semantics is a function: a law and an interpretation determine the game, and nothing else enters it.

#pragma once

#include <legislation/scrutiny/law.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace legislation::scrutiny {

using Interpretation = std::vector<std::size_t>;  // a reading of each term, by index

struct Conduct {
  bool lawful = true;
  double transfer = 0, sanction = 0;
  std::map<std::string, double> quantities;
  std::vector<std::string> rules;  // the rules that apply to it
};
using Effects = std::vector<std::vector<Conduct>>;  // per kind, per conduct

inline std::size_t interpretations(const Law& law) {
  std::size_t n = 1;
  for (const auto& t : law.terms) n *= t.readings.size();
  return n;
}

inline Interpretation decode(const Law& law, std::size_t index) {
  Interpretation i(law.terms.size(), 0);
  for (std::size_t t = law.terms.size(); t-- > 0;) {
    const std::size_t n = law.terms[t].readings.size();
    i[t] = index % n, index /= n;
  }
  return i;
}

inline std::vector<std::pair<std::string, std::string>> choices(const Law& law, const Interpretation& i) {
  std::vector<std::pair<std::string, std::string>> out;
  for (std::size_t t = 0; t < law.terms.size(); t++) out.push_back({law.terms[t].id, law.terms[t].readings[i[t]]});
  return out;
}

inline std::string words(const Law& law, const Interpretation& i) {
  if (law.terms.empty()) return "(no open terms)";
  std::string s;
  for (const auto& [t, r] : choices(law, i)) s += (s.empty() ? "" : " ") + std::string("[") + t + "=" + r + "]";
  return s;
}

inline bool applies(const Law& law, const Rule& r, const Interpretation& i) {
  for (const auto& [t, x] : r.when) {
    const std::size_t k = law.term(t);
    bool kept = false;
    for (std::size_t j = 0; j < law.terms[k].readings.size(); j++) kept = kept || law.terms[k].readings[j] == x;
    if (!kept || law.terms[k].readings[i[k]] != x) return false;  // a reading the term no longer admits never holds
  }
  return true;
}

inline Effects effects(const World& w, const Law& law, const Interpretation& i) {
  detail::require(i.size() == law.terms.size(), "a reading of every term");
  Effects e(w.kinds.size());
  for (std::size_t k = 0; k < w.kinds.size(); k++) e[k].assign(w.kinds[k].actions.size(), Conduct{});
  for (const auto& r : law.rules) {
    if (!applies(law, r, i)) continue;
    auto& c = e[w.kind(r.kind)][w.action(w.kind(r.kind), r.action)];
    c.transfer += r.transfer;
    for (const auto& [q, v] : r.quantities) c.quantities[q] += v;
    if (r.prohibits) c.lawful = false, c.sanction = std::max(c.sanction, r.sanction);
    c.rules.push_back(r.id);
  }
  return e;
}

inline double unlawful_mass(const World& w, const Effects& e, const Profile& x) {
  double m = 0;
  for (std::size_t k = 0; k < w.kinds.size(); k++)
    for (std::size_t a = 0; a < x[k].size(); a++)
      if (!e[k][a].lawful) m += w.kinds[k].mass * x[k][a];
  return m;
}

inline double detection(const World& w, const Effects& e, const Profile& x) {
  const double m = unlawful_mass(w, e, x);
  if (!std::isfinite(w.enforcement.capacity) || m <= 0) return 1;
  return std::min(1.0, std::max(w.enforcement.floor, w.enforcement.capacity / m));
}

inline nomos::games::populations::Payoffs payoffs(const World& w, const Effects& e, const Profile& x) {
  nomos::games::populations::Payoffs f(w.kinds.size());
  const double d = detection(w, e, x);
  for (std::size_t k = 0; k < w.kinds.size(); k++) {
    f[k] = w.kinds[k].base;
    for (std::size_t a = 0; a < f[k].size(); a++) {
      f[k][a] += e[k][a].transfer;
      if (!e[k][a].lawful) f[k][a] -= w.kinds[k].scruple + e[k][a].sanction * d;
    }
  }
  for (const auto& in : w.interactions) {
    const std::size_t k = w.kind(in.kind), q = w.kind(in.other_kind);
    f[k][w.action(k, in.action)] += in.weight * x[q][w.action(q, in.other_action)];
  }
  return f;
}

inline nomos::games::populations::Game game(const World& w, const Effects& e) {
  return [w, e](const Profile& x) { return payoffs(w, e, x); };
}

inline nomos::games::populations::Revision revision(const World& w) {
  nomos::games::populations::Revision r;
  for (const auto& k : w.kinds) r.protocols.push_back(k.protocol), r.rates.push_back(k.rate);
  r.eta = w.eta;
  return r;
}

// The effects with one conduct's legal consequences withdrawn: no transfer, no quantities, lawful or not as it was. A counterfactual
// closing of what the law gives that conduct, for loopholes.
inline Effects without(Effects e, std::size_t k, std::size_t a) {
  e[k][a].transfer = 0;
  e[k][a].quantities.clear();
  e[k][a].rules.clear();
  return e;
}

}  // namespace legislation::scrutiny
