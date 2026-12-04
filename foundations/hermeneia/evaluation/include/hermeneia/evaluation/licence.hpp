// Licensed operations: what may be said of values, each only where the space's established theories license it.
//
// Every operation here names the theory it needs and refuses, with the reason, when the space's profile does not establish it:
//
//   compare        two values                         a preorder
//   envelope       what a set of values spans         nothing (the set itself); with a preorder its minimal and maximal elements;
//                                                     with a lattice also their meet and join; with a total order an interval
//   compare_sets   two sets of values                 a preorder, and a declared set order (below)
//   sum            values added                       an ordered commutative monoid (declared additive, on a ratio scale or above)
//
// A criterion's outcomes form a set, not a value, wherever an evaluation does not fix them: a law under several readings, conduct
// that may settle into several regimes. Two such sets are compared by one of the orders of the powerdomains (Plotkin 1976; Smyth
// 1978; Abramsky and Jung 1994, §6.2), declared by whoever declares the criterion:
//
//   best    Hoare     A ⊑ B  iff every a ∈ A lies below some b ∈ B      (B's best outcomes cover A's)
//   worst   Smyth     A ⊑ B  iff every b ∈ B lies above some a ∈ A      (B's worst outcomes are no worse than A's)
//   both    Egli–Milner, the two together
//   every   certain   A ⊑ B  iff every a ∈ A lies below every b ∈ B
//
// Each is a preorder on the finite nonempty sets when ≤ is one, so a comparison of alternatives built from them is a preorder too.
//
// Remark. Nothing here averages, weighs or adds values unless the space declares it may: everything else is said through the order,
// and so is unchanged by every order-isomorphism of the space (every admissible transformation of an ordinal scale): meaningful in
// the sense of Suppes and Zinnes (1963) whatever scale the values were measured on.

#pragma once

#include <hermeneia/evaluation/theories.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace hermeneia::evaluation {

enum class Relation { less, greater, equivalent, incomparable };

inline std::string word(Relation r) {
  switch (r) {
    case Relation::less: return "below";
    case Relation::greater: return "above";
    case Relation::equivalent: return "equivalent";
    case Relation::incomparable: return "incomparable";
  }
  return "incomparable";
}
inline Relation reverse(Relation r) { return r == Relation::less ? Relation::greater : r == Relation::greater ? Relation::less : r; }

enum class SetOrder { best, worst, both, every };

inline std::string word(SetOrder o) {
  switch (o) {
    case SetOrder::best: return "best (Hoare)";
    case SetOrder::worst: return "worst (Smyth)";
    case SetOrder::both: return "both (Egli–Milner)";
    case SetOrder::every: return "every (certain)";
  }
  return "both (Egli–Milner)";
}

namespace detail {
inline std::string missing(const Profile& p, const std::string& theory, const std::string& what) {
  const TheoryCheck* c = p.find(theory);
  return what + " needs " + theory + ", which " + p.space + " does not establish (" + (c ? word(c->standing) + (c->reason.empty() ? "" : ": " + c->reason) : "not checked") + ")";
}
inline bool le(const Space& s, const Value& a, const Value& b) { return s.holds("le", {a, b}).value_or(false); }
}  // namespace detail

struct Comparison {
  bool licensed = false;
  Relation relation = Relation::incomparable;
  std::string reason;
};

inline Comparison compare(const Space& s, const Profile& p, const Value& a, const Value& b) {
  if (!p.has("preorder")) return {false, Relation::incomparable, detail::missing(p, "preorder", "a comparison")};
  const bool ab = detail::le(s, a, b), ba = detail::le(s, b, a);
  return {true, ab && ba ? Relation::equivalent : ab ? Relation::less : ba ? Relation::greater : Relation::incomparable, ""};
}

struct Envelope {
  std::string kind;            // "set", "antichains", "bounds" or "interval"
  std::vector<Value> values;   // the distinct values
  std::vector<Value> minimal;  // with a preorder: those with nothing strictly below them among the values
  std::vector<Value> maximal;
  std::optional<Value> meet, join;  // with a lattice: the greatest lower and least upper bounds of the values (with a total order,
                                    // the least and greatest values)
  std::string licence;              // the theory that licensed the kind
};

inline Envelope envelope(const Space& s, const Profile& p, const std::vector<Value>& vs) {
  Envelope e;
  e.values = distinct(vs);
  e.kind = "set";
  e.licence = "none";
  if (e.values.empty() || !p.has("preorder")) return e;
  for (const auto& v : e.values) {
    bool below = false, above = false;
    for (const auto& w : e.values) {
      if (w == v) continue;
      below = below || (detail::le(s, w, v) && !detail::le(s, v, w));
      above = above || (detail::le(s, v, w) && !detail::le(s, w, v));
    }
    if (!below) e.minimal.push_back(v);
    if (!above) e.maximal.push_back(v);
  }
  e.kind = "antichains";
  e.licence = "preorder";
  if (p.has("lattice")) {
    Value m = e.values[0], j = e.values[0];
    bool ok = true;
    for (std::size_t i = 1; i < e.values.size() && ok; i++) {
      auto mm = s.apply("meet", {m, e.values[i]});
      auto jj = s.apply("join", {j, e.values[i]});
      ok = mm && jj;
      if (ok) m = *mm, j = *jj;
    }
    if (ok) e.meet = m, e.join = j, e.kind = "bounds", e.licence = "lattice";
  }
  if (p.has("total_order")) {
    e.kind = "interval";
    e.licence = "total_order";
    e.meet = e.minimal.front();
    e.join = e.maximal.front();
  }
  return e;
}

struct SetComparison {
  bool licensed = false;
  Relation relation = Relation::incomparable;
  std::string reason;
};

inline bool below(const Space& s, const std::vector<Value>& A, const std::vector<Value>& B, SetOrder o) {
  auto hoare = [&] {
    for (const auto& a : A) {
      bool found = false;
      for (const auto& b : B) found = found || detail::le(s, a, b);
      if (!found) return false;
    }
    return true;
  };
  auto smyth = [&] {
    for (const auto& b : B) {
      bool found = false;
      for (const auto& a : A) found = found || detail::le(s, a, b);
      if (!found) return false;
    }
    return true;
  };
  switch (o) {
    case SetOrder::best: return hoare();
    case SetOrder::worst: return smyth();
    case SetOrder::both: return hoare() && smyth();
    case SetOrder::every:
      for (const auto& a : A)
        for (const auto& b : B)
          if (!detail::le(s, a, b)) return false;
      return true;
  }
  return false;
}

inline SetComparison compare_sets(const Space& s, const Profile& p, const std::vector<Value>& A, const std::vector<Value>& B, SetOrder o) {
  if (!p.has("preorder")) return {false, Relation::incomparable, detail::missing(p, "preorder", "a comparison of outcomes")};
  if (A.empty() || B.empty()) return {false, Relation::incomparable, "a comparison of outcomes needs at least one outcome on each side"};
  const bool ab = below(s, A, B, o), ba = below(s, B, A, o);
  return {true, ab && ba ? Relation::equivalent : ab ? Relation::less : ba ? Relation::greater : Relation::incomparable, ""};
}

struct Sum {
  bool licensed = false;
  Value value;
  std::string reason;
};

inline Sum sum(const Space& s, const Profile& p, const std::vector<Value>& vs) {
  if (!p.has("ordered_commutative_monoid")) return {false, {}, detail::missing(p, "ordered_commutative_monoid", "a sum")};
  auto acc = s.apply("zero", {});
  for (const auto& v : vs) {
    if (!acc) break;
    acc = s.apply("plus", {*acc, v});
  }
  if (!acc) return {false, {}, "an addition left the space"};
  return {true, *acc, ""};
}

}  // namespace hermeneia::evaluation
