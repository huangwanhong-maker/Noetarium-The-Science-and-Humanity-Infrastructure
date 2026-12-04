// Assessments: alternatives evaluated under criteria, each criterion in its own space, with every way the evaluation branches kept.
//
// An assessment holds alternatives (laws, versions of a law, policies, readings of a text: whatever is evaluated), and for each the
// readings under which it was taken and, under each reading, the regimes that emerged (conduct settling one way or another, from
// different histories). A cell is the value one criterion takes at one (alternative, reading, regime). Criteria are declared, each with
// its purpose, who declared it, the space its values live in, which way is better in that space's order, the set order by which its
// outcomes are compared (licence.hpp), optionally a threshold (to be met at least as well as), its tier (criteria of tier 0 are
// compared before those of tier 1, as constitutional constraints before policy aims), and whether it is compared at all (a descriptive
// criterion, a classification say, is summarised and never ranks anything).
//
// The report says, per alternative and criterion:
//
//   - the values and their envelope, as far as the space licenses one;
//   - the standing, when there is a threshold: clear if met at every cell, arguable if at some, untenable if at none (the words of
//     tekmerion's construal, ADR 0126);
//   - the pivots: each open term whose reading, the others held fixed, changes the outcomes;
//   - whether it turns on history: some reading under which the regimes that emerge differ on it;
//
// and, between alternatives: the relation on each compared criterion under its set order, oriented so that "below" means worse, and
// overall the lexicographic product of the tiers, each tier the product (dominance) order of its criteria. Then the alternatives no
// other dominates (the frontier) and the covering relation of the order (its Hasse diagram). Nothing is summed, weighed or averaged:
// where the criteria disagree the alternatives are incomparable, and the report says on which criteria each is better.
//
// Proposition 1 (soundness of the summaries). Every envelope, standing and comparison the report gives is determined by the order
// relation among cell values (and, for an envelope's meet and join, the lattice operations): it is invariant under every isomorphism
// of the criteria's spaces. Proof: each is defined by quantifiers over cells and the relation le (licence.hpp). ∎
//
// Proposition 2. The overall relation is a preorder on the alternatives. Proof: Hoare's, Smyth's and Egli–Milner's set orders are
// preorders (licence.hpp); "every" is transitive on nonempty sets but not reflexive on a set of inequivalent values, so an alternative
// is taken to be at least as good as itself by identity, and two distinct alternatives with the same spread outcomes are incomparable
// under "every". The product of preorders is a preorder, and so is a lexicographic product of preorders. ∎ The checks hold it on
// random assessments.

#pragma once

#include <hermeneia/evaluation/licence.hpp>

#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace hermeneia::evaluation {

struct Reading {
  std::string id;
  std::vector<std::pair<std::string, std::string>> choices;  // (open term, the reading taken of it)
  std::string how;  // how the reading came to be taken (declared, ranked by source, settled by an interpreter's dynamics, …)
};

struct Regime {
  std::string id;
  double share = 0;  // the share of histories that end in it, where an engine says
  std::string description;
};

struct Alternative {
  std::string id;
  std::string label;
  std::vector<Reading> readings;
  std::vector<std::vector<Regime>> regimes;  // per reading
};

enum class Better { greater, lesser };

struct Criterion {
  std::string id;
  std::string purpose;
  std::string declared_by;
  SpacePtr space;
  Better better = Better::greater;
  SetOrder order = SetOrder::both;
  std::optional<Value> threshold;
  std::size_t tier = 0;
  bool compared = true;
};

struct Cell {
  std::size_t alternative = 0, reading = 0, regime = 0, criterion = 0;
  Value value;
  std::string provenance;
};

struct Assessment {
  std::vector<Alternative> alternatives;
  std::vector<Criterion> criteria;
  std::vector<Cell> cells;
};

struct CriterionSummary {
  std::size_t alternative = 0, criterion = 0;
  std::vector<Value> values;
  Envelope envelope;
  std::string standing;  // "clear", "arguable", "untenable", or "" when there is no threshold
  std::size_t met = 0, cells = 0;
  std::vector<std::string> pivots;
  bool turns_on_history = false;
  std::vector<std::string> notes;
};

struct PairComparison {
  std::size_t a = 0, b = 0;
  Relation relation = Relation::incomparable;  // a against b, "below" meaning worse
  std::vector<std::optional<Relation>> per_criterion;  // nothing where the criterion is not compared or not licensed
  std::optional<std::size_t> tier;                     // the tier that decided, when one did
  std::vector<std::string> a_better, b_better, incomparable, refused;
};

struct Report {
  std::vector<Profile> profiles;  // one per space, in the order criteria first name them
  std::vector<CriterionSummary> summaries;
  std::vector<PairComparison> pairs;  // every ordered pair a ≠ b
  std::vector<std::size_t> frontier;
  std::vector<std::pair<std::size_t, std::size_t>> covers;  // (worse, better), nothing strictly between
  std::vector<std::string> refused;
  std::vector<std::string> notes;

  const CriterionSummary* summary(std::size_t a, std::size_t c) const {
    for (const auto& s : summaries)
      if (s.alternative == a && s.criterion == c) return &s;
    return nullptr;
  }
  const PairComparison* pair(std::size_t a, std::size_t b) const {
    for (const auto& p : pairs)
      if (p.a == a && p.b == b) return &p;
    return nullptr;
  }
};

namespace detail {
inline std::vector<Value> sorted_set(std::vector<Value> vs) {
  std::sort(vs.begin(), vs.end());
  vs.erase(std::unique(vs.begin(), vs.end()), vs.end());
  return vs;
}
inline Relation orient(Relation r, Better b) { return b == Better::greater ? r : reverse(r); }
}  // namespace detail

inline Report evaluate(const Assessment& A, const Registry& reg = Registry::standard(), const CheckOptions& o = {}) {
  Report R;
  const std::size_t nA = A.alternatives.size(), nC = A.criteria.size();
  // Profiles, one per space.
  std::vector<std::size_t> profile_of(nC, 0);
  std::vector<const Space*> seen;
  for (std::size_t c = 0; c < nC; c++) {
    const auto& cr = A.criteria[c];
    detail::require(cr.space != nullptr, "criterion " + cr.id + " has no space");
    auto it = std::find(seen.begin(), seen.end(), cr.space.get());
    if (it == seen.end()) {
      seen.push_back(cr.space.get());
      R.profiles.push_back(profile(*cr.space, reg, o));
      profile_of[c] = R.profiles.size() - 1;
    } else {
      profile_of[c] = static_cast<std::size_t>(it - seen.begin());
    }
    if (cr.threshold && !cr.space->contains(*cr.threshold)) R.refused.push_back("criterion " + cr.id + ": its threshold is not a value of " + cr.space->id());
  }
  // Cells by (alternative, criterion) and by (alternative, reading, criterion).
  std::map<std::pair<std::size_t, std::size_t>, std::vector<Value>> by_ac;
  std::map<std::tuple<std::size_t, std::size_t, std::size_t>, std::vector<Value>> by_arc;
  for (const auto& cell : A.cells) {
    detail::require(cell.alternative < nA && cell.criterion < nC, "a cell names an alternative or criterion that is not declared");
    const auto& alt = A.alternatives[cell.alternative];
    detail::require(cell.reading < alt.readings.size(), "a cell names a reading that " + alt.id + " does not have");
    detail::require(cell.reading < alt.regimes.size() && cell.regime < alt.regimes[cell.reading].size(), "a cell names a regime that is not declared");
    const auto& cr = A.criteria[cell.criterion];
    detail::require(cr.space->contains(cell.value), "criterion " + cr.id + " has a value outside its space " + cr.space->id() + ": " + cr.space->print(cell.value));
    by_ac[{cell.alternative, cell.criterion}].push_back(cell.value);
    by_arc[{cell.alternative, cell.reading, cell.criterion}].push_back(cell.value);
  }
  // Summaries.
  for (std::size_t a = 0; a < nA; a++)
    for (std::size_t c = 0; c < nC; c++) {
      const auto& cr = A.criteria[c];
      const auto& sp = *cr.space;
      const auto& prof = R.profiles[profile_of[c]];
      CriterionSummary S;
      S.alternative = a, S.criterion = c;
      S.values = by_ac[{a, c}];
      S.cells = S.values.size();
      S.envelope = envelope(sp, prof, S.values);
      if (cr.threshold && sp.contains(*cr.threshold)) {
        if (!prof.has("preorder")) {
          S.notes.push_back(detail::missing(prof, "preorder", "a threshold"));
        } else {
          bool incomparable = false;
          for (const auto& v : S.values) {
            const bool ok = cr.better == Better::greater ? detail::le(sp, *cr.threshold, v) : detail::le(sp, v, *cr.threshold);
            S.met += ok;
            if (!ok && !detail::le(sp, *cr.threshold, v) && !detail::le(sp, v, *cr.threshold)) incomparable = true;
          }
          S.standing = S.cells == 0 ? "" : S.met == S.cells ? "clear" : S.met > 0 ? "arguable" : "untenable";
          if (incomparable) S.notes.push_back("some outcomes are incomparable with the threshold, and are counted as not meeting it");
        }
      }
      const auto& alt = A.alternatives[a];
      // History: a reading whose regimes differ on the criterion.
      for (std::size_t r = 0; r < alt.readings.size(); r++)
        if (detail::sorted_set(by_arc[{a, r, c}]).size() > 1) S.turns_on_history = true;
      // Pivots: two readings differing in one term alone, with different outcomes.
      std::set<std::string> pivots;
      for (std::size_t r1 = 0; r1 < alt.readings.size(); r1++)
        for (std::size_t r2 = r1 + 1; r2 < alt.readings.size(); r2++) {
          const auto& x = alt.readings[r1].choices;
          const auto& y = alt.readings[r2].choices;
          std::map<std::string, std::string> mx(x.begin(), x.end()), my(y.begin(), y.end());
          if (mx.size() != my.size()) continue;
          std::vector<std::string> differ;
          bool same_terms = true;
          for (const auto& [t, v] : mx) {
            auto it = my.find(t);
            if (it == my.end()) same_terms = false;
            else if (it->second != v) differ.push_back(t);
          }
          if (!same_terms || differ.size() != 1) continue;
          if (detail::sorted_set(by_arc[{a, r1, c}]) != detail::sorted_set(by_arc[{a, r2, c}])) pivots.insert(differ[0]);
        }
      S.pivots.assign(pivots.begin(), pivots.end());
      R.summaries.push_back(std::move(S));
    }
  for (std::size_t c = 0; c < nC; c++) {
    const auto& cr = A.criteria[c];
    if (cr.compared && !R.profiles[profile_of[c]].has("preorder"))
      R.refused.push_back("criterion " + cr.id + " cannot rank alternatives: " + detail::missing(R.profiles[profile_of[c]], "preorder", "a comparison"));
  }
  // Pairs.
  std::size_t tiers = 0;
  for (const auto& cr : A.criteria) tiers = std::max(tiers, cr.tier + 1);
  for (std::size_t a = 0; a < nA; a++)
    for (std::size_t b = 0; b < nA; b++) {
      if (a == b) continue;
      PairComparison P;
      P.a = a, P.b = b;
      P.per_criterion.assign(nC, std::nullopt);
      for (std::size_t c = 0; c < nC; c++) {
        const auto& cr = A.criteria[c];
        if (!cr.compared) continue;
        const auto sc = compare_sets(*cr.space, R.profiles[profile_of[c]], by_ac[{a, c}], by_ac[{b, c}], cr.order);
        if (!sc.licensed) {
          P.refused.push_back(cr.id + ": " + sc.reason);
          continue;
        }
        const Relation r = detail::orient(sc.relation, cr.better);
        P.per_criterion[c] = r;
        if (r == Relation::greater) P.a_better.push_back(cr.id);
        if (r == Relation::less) P.b_better.push_back(cr.id);
        if (r == Relation::incomparable) P.incomparable.push_back(cr.id);
      }
      P.relation = Relation::equivalent;
      for (std::size_t t = 0; t < tiers; t++) {
        bool up = false, down = false, cross = false, any = false;
        for (std::size_t c = 0; c < nC; c++) {
          const auto& cr = A.criteria[c];
          if (!cr.compared || cr.tier != t) continue;
          any = true;
          if (!P.per_criterion[c]) {
            cross = true;  // a compared criterion that cannot be compared leaves the pair unordered on it
            continue;
          }
          const Relation r = *P.per_criterion[c];
          up = up || r == Relation::greater;
          down = down || r == Relation::less;
          cross = cross || r == Relation::incomparable;
        }
        if (!any) continue;
        if (cross || (up && down)) {
          P.relation = Relation::incomparable, P.tier = t;
          break;
        }
        if (up) {
          P.relation = Relation::greater, P.tier = t;
          break;
        }
        if (down) {
          P.relation = Relation::less, P.tier = t;
          break;
        }
      }
      R.pairs.push_back(std::move(P));
    }
  // Frontier and covers.
  auto worse = [&](std::size_t a, std::size_t b) {
    const auto* p = R.pair(a, b);
    return p && p->relation == Relation::less;
  };
  for (std::size_t a = 0; a < nA; a++) {
    bool dominated = false;
    for (std::size_t b = 0; b < nA && !dominated; b++) dominated = b != a && worse(a, b);
    if (!dominated) R.frontier.push_back(a);
  }
  for (std::size_t a = 0; a < nA; a++)
    for (std::size_t b = 0; b < nA; b++) {
      if (a == b || !worse(a, b)) continue;
      bool between = false;
      for (std::size_t c = 0; c < nA && !between; c++) between = c != a && c != b && worse(a, c) && worse(c, b);
      if (!between) R.covers.push_back({a, b});
    }
  return R;
}

}  // namespace hermeneia::evaluation
