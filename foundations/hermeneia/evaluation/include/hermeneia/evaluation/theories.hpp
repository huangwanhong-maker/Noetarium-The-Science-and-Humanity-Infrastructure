// Theories of spaces: the laws an operation needs before it may be used, stated as first-order sentences and checked on the space.
//
// A theory is a name, the theories it includes, the names a space must declare for it to apply (le, meet, …), and laws: sentences in
// apodeixis's notation (syntax/reader.hpp), for instance
//
//   forall x, y, z. (le(x, y) & le(y, z) -> le(x, z))
//
// where eq is identity of values (for numbers, equality within a relative tolerance, so that rounding does not refute associativity)
// and a free name that no quantifier binds is a constant of the space (top, bottom, zero). The registry holds the theories evaluation
// needs (preorder, partial order, total order, the semilattices, lattice, bounded, distributive, Boolean, an ordered commutative
// monoid) and takes any other: a theory is data, and a space that declares its names can be checked against it.
//
// A law is checked by Tarski's definition (Enderton 2001, §2.2) on the space's own values: every assignment of its elements when they
// are few enough to list and the assignments few enough to try, otherwise assignments drawn from them or from the space's sample. The
// standing of a theory on a space is then one of
//
//   verified          every assignment tried and every law true: a theorem about this finite space
//   by construction   the space claims it with a theorem as grounds, and no assignment tried refutes it
//   sampled           no claim, and no counterexample among the assignments tried: evidence, not a theorem
//   refuted           a counterexample, printed (a claim by construction that a counterexample refutes is reported as false)
//   undeclared        the space does not declare an operation the theory speaks of
//
// and only the first two establish a theory, so that an operation licensed by it may be used (licence.hpp). The checks are a model
// checker on finite structures; the two may be compared, since a finite space's tables are a structure apodeixis evaluates directly
// (semantics/structure.hpp), and the checks do so.

#pragma once

#include <hermeneia/evaluation/spaces.hpp>
#include <hermeneia/kernel/package.hpp>

#include <apodeixis/syntax/formula.hpp>
#include <apodeixis/syntax/reader.hpp>

#include <calx/random/stream.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace hermeneia::evaluation {

using Verdict = kernel::Verdict;

struct Theory {
  std::string name;
  std::vector<std::string> includes;
  std::vector<std::string> needs;  // names the space must declare
  std::vector<std::string> laws;   // sentences, all of which must be true
  std::string source;
};

class Registry {
 public:
  void add(Theory t) {
    detail::require(!t.name.empty(), "a theory needs a name");
    for (const auto& inc : t.includes) detail::require(theories_.count(inc) > 0, "theory " + t.name + " includes " + inc + ", which is not registered");
    for (const auto& law : t.laws) {
      auto p = apodeixis::syntax::parse_formula(law);
      detail::require(p.ok, "law of " + t.name + " is not a formula: " + law + " (" + p.error + ")");
    }
    order_.push_back(t.name);
    theories_[t.name] = std::move(t);
  }
  const Theory* find(const std::string& name) const {
    auto it = theories_.find(name);
    return it == theories_.end() ? nullptr : &it->second;
  }
  const std::vector<std::string>& names() const { return order_; }
  // The theory with everything it includes: its laws and needs, each once, in the order of inclusion.
  std::vector<std::string> laws_of(const std::string& name) const {
    std::vector<std::string> out;
    collect(name, out, true);
    return out;
  }
  std::vector<std::string> needs_of(const std::string& name) const {
    std::vector<std::string> out;
    collect(name, out, false);
    return out;
  }
  // Whether holding `a` means holding `b`: b is a or among what a includes, step by step.
  bool entails(const std::string& a, const std::string& b) const {
    if (a == b) return true;
    const Theory* t = find(a);
    if (!t) return false;
    for (const auto& inc : t->includes)
      if (entails(inc, b)) return true;
    return false;
  }

  static const Registry& standard() {
    static const Registry r = [] {
      Registry s;
      const std::string dp = "Davey and Priestley, Introduction to Lattices and Order (2002)";
      s.add({"preorder", {}, {"le"}, {"forall x. le(x, x)", "forall x, y, z. (le(x, y) & le(y, z) -> le(x, z))"}, dp + ", 1.2"});
      s.add({"partial_order", {"preorder"}, {"le"}, {"forall x, y. (le(x, y) & le(y, x) -> eq(x, y))"}, dp + ", 1.2"});
      s.add({"total_order", {"partial_order"}, {"le"}, {"forall x, y. (le(x, y) \\/ le(y, x))"}, dp + ", 1.3"});
      s.add({"meet_semilattice", {"partial_order"}, {"le", "meet"},
             {"forall x, y. (le(meet(x, y), x) & le(meet(x, y), y))", "forall x, y, z. (le(z, x) & le(z, y) -> le(z, meet(x, y)))"}, dp + ", 2.1"});
      s.add({"join_semilattice", {"partial_order"}, {"le", "join"},
             {"forall x, y. (le(x, join(x, y)) & le(y, join(x, y)))", "forall x, y, z. (le(x, z) & le(y, z) -> le(join(x, y), z))"}, dp + ", 2.1"});
      s.add({"lattice", {"meet_semilattice", "join_semilattice"}, {"le", "meet", "join"}, {}, dp + ", 2.4"});
      s.add({"bounded_lattice", {"lattice"}, {"le", "meet", "join", "top", "bottom"}, {"forall x. (le(bottom, x) & le(x, top))"}, dp + ", 2.11"});
      s.add({"distributive_lattice", {"lattice"}, {"le", "meet", "join"}, {"forall x, y, z. eq(meet(x, join(y, z)), join(meet(x, y), meet(x, z)))"}, dp + ", 4.4"});
      s.add({"boolean_algebra", {"bounded_lattice", "distributive_lattice"}, {"le", "meet", "join", "top", "bottom", "comp"},
             {"forall x. (eq(meet(x, comp(x)), bottom) & eq(join(x, comp(x)), top))"}, dp + ", 4.15"});
      s.add({"ordered_commutative_monoid", {"partial_order"}, {"le", "plus", "zero"},
             {"forall x, y, z. eq(plus(plus(x, y), z), plus(x, plus(y, z)))", "forall x, y. eq(plus(x, y), plus(y, x))", "forall x. eq(plus(x, zero), x)",
              "forall x, y, z. (le(x, y) -> le(plus(x, z), plus(y, z)))"},
             "Fuchs, Partially Ordered Algebraic Systems (1963), ch. I"});
      return s;
    }();
    return r;
  }

 private:
  void collect(const std::string& name, std::vector<std::string>& out, bool laws) const {
    const Theory* t = find(name);
    detail::require(t != nullptr, "no theory named " + name);
    for (const auto& inc : t->includes) collect(inc, out, laws);
    for (const auto& x : laws ? t->laws : t->needs)
      if (std::find(out.begin(), out.end(), x) == out.end()) out.push_back(x);
  }
  std::map<std::string, Theory> theories_;
  std::vector<std::string> order_;
};

enum class Standing { verified, by_construction, sampled, refuted, undeclared };

inline std::string word(Standing s) {
  switch (s) {
    case Standing::verified: return "verified";
    case Standing::by_construction: return "by construction";
    case Standing::sampled: return "sampled";
    case Standing::refuted: return "refuted";
    case Standing::undeclared: return "undeclared";
  }
  return "undeclared";
}
inline bool establishes(Standing s) { return s == Standing::verified || s == Standing::by_construction; }

struct TheoryCheck {
  std::string theory;
  Standing standing = Standing::undeclared;
  std::size_t examined = 0;    // assignments tried
  std::string law;             // the law refuted, if any
  std::string counterexample;  // the assignment that refutes it, printed in the space's own words
  std::string grounds;         // the claim's theorem, when there is one
  std::string reason;
};

struct CheckOptions {
  std::size_t list_limit = 256;     // list the elements when there are at most this many
  std::size_t budget = 2000000;     // try every assignment of a law when there are at most this many
  std::size_t draws = 20000;        // otherwise draw this many assignments
  std::size_t sample = 48;          // values drawn from a space too large to list
  std::uint64_t seed = 20261204;
  double tolerance = 1e-9;          // relative tolerance of eq on numbers
};

// ---- Tarski's definition on a space's values --------------------------------------------------------------------------------------

namespace detail {

using apodeixis::syntax::Formula;
using apodeixis::syntax::Kind;
using apodeixis::syntax::Term;

struct Undefined {
  std::string what;
};

class Evaluator {
 public:
  Evaluator(const Space& s, const std::vector<Value>& domain, double tol) : s_(s), domain_(domain), tol_(tol) {}

  Value term(const Term& t, const std::map<std::string, Value>& g) const {
    if (t.is_name()) {
      auto it = g.find(t.name);
      if (it != g.end()) return it->second;
    }
    std::vector<Value> args;
    for (const auto& a : t.args) args.push_back(term(a, g));
    auto v = s_.apply(t.name, args);
    if (!v) throw Undefined{t.name + " is not defined" + (args.empty() ? std::string() : " at its arguments")};
    if (!s_.contains(*v)) throw Undefined{t.name + " leaves the space"};
    return *v;
  }

  bool equal(const Value& a, const Value& b) const {
    if (a.kind == Value::Kind::number && b.kind == Value::Kind::number)
      return std::abs(a.number - b.number) <= tol_ * std::max({1.0, std::abs(a.number), std::abs(b.number)});
    if (a.kind == Value::Kind::tuple && b.kind == Value::Kind::tuple && a.parts.size() == b.parts.size()) {
      for (std::size_t i = 0; i < a.parts.size(); i++)
        if (!equal(a.parts[i], b.parts[i])) return false;
      return true;
    }
    return a == b;
  }

  bool formula(const Formula& f, std::map<std::string, Value>& g) const {
    switch (f->kind) {
      case Kind::top: return true;
      case Kind::bottom: return false;
      case Kind::atom: {
        std::vector<Value> args;
        for (const auto& a : f->args) args.push_back(term(a, g));
        if (f->name == "eq") {
          if (args.size() != 2) throw Undefined{"eq takes two arguments"};
          return equal(args[0], args[1]);
        }
        auto h = s_.holds(f->name, args);
        if (!h) throw Undefined{f->name + " is not declared"};
        return *h;
      }
      case Kind::negation: return !formula(f->sub[0], g);
      case Kind::conjunction: return formula(f->sub[0], g) && formula(f->sub[1], g);
      case Kind::disjunction: return formula(f->sub[0], g) || formula(f->sub[1], g);
      case Kind::implication: return !formula(f->sub[0], g) || formula(f->sub[1], g);
      case Kind::equivalence: return formula(f->sub[0], g) == formula(f->sub[1], g);
      case Kind::forall:
      case Kind::exists: {
        const bool all = f->kind == Kind::forall;
        auto saved = g.find(f->name) != g.end() ? std::optional<Value>(g[f->name]) : std::nullopt;
        bool result = all;
        for (const auto& v : domain_) {
          g[f->name] = v;
          const bool b = formula(f->sub[0], g);
          if (all && !b) {
            result = false;
            break;
          }
          if (!all && b) {
            result = true;
            break;
          }
        }
        if (saved) g[f->name] = *saved;
        else g.erase(f->name);
        return result;
      }
      default: throw Undefined{"a modal or dyadic formula has no meaning in a space of values"};
    }
  }

 private:
  const Space& s_;
  const std::vector<Value>& domain_;
  double tol_;
};

// The leading universal variables of a law and what they quantify.
inline std::pair<std::vector<std::string>, Formula> peel(Formula f) {
  std::vector<std::string> vars;
  while (f->kind == Kind::forall) {
    vars.push_back(f->name);
    f = f->sub[0];
  }
  return {vars, f};
}

struct LawResult {
  bool refuted = false;
  bool exhaustive = true;
  std::size_t examined = 0;
  std::string counterexample;
};

inline LawResult check_law(const Space& s, const std::string& law, const std::vector<Value>& domain, bool listed, const CheckOptions& o) {
  LawResult out;
  out.exhaustive = listed;
  const auto [vars, body] = peel(apodeixis::syntax::formula(law));
  Evaluator ev(s, domain, o.tolerance);
  const std::size_t n = domain.size(), k = vars.size();
  double total = 1;
  for (std::size_t i = 0; i < k; i++) total *= static_cast<double>(n);
  std::map<std::string, Value> g;
  auto show = [&](const std::string& extra) {
    std::string t;
    for (const auto& v : vars) t += (t.empty() ? "" : ", ") + v + " = " + s.print(g[v]);
    return t + extra;
  };
  auto try_one = [&]() {
    out.examined++;
    try {
      if (!ev.formula(body, g)) {
        out.refuted = true;
        out.counterexample = show("");
      }
    } catch (const Undefined& u) {
      out.refuted = true;
      out.counterexample = show(" (" + u.what + ")");
    }
    return out.refuted;
  };
  if (n == 0) return out;
  if (total <= static_cast<double>(o.budget)) {
    std::vector<std::size_t> idx(k, 0);
    while (true) {
      for (std::size_t i = 0; i < k; i++) g[vars[i]] = domain[idx[i]];
      if (try_one()) return out;
      // the last variable fastest, so that the first counterexample found is the least in the order of the variables
      std::size_t i = k;
      while (i > 0 && ++idx[i - 1] == n) idx[--i] = 0;
      if (i == 0) break;
    }
  } else {
    out.exhaustive = false;
    calx::random::Stream rng(o.seed, 0x4C415753u, static_cast<std::uint32_t>(law.size()), 4);
    for (std::size_t d = 0; d < o.draws; d++) {
      for (std::size_t i = 0; i < k; i++) g[vars[i]] = domain[rng.below(n)];
      if (try_one()) return out;
    }
  }
  return out;
}

}  // namespace detail

// The standing of a theory on a space. `memo` keeps each law's result across the theories of one profile.
inline TheoryCheck check(const Space& s, const std::string& theory, const Registry& reg = Registry::standard(), const CheckOptions& o = {},
                         std::map<std::string, detail::LawResult>* memo = nullptr) {
  TheoryCheck out;
  out.theory = theory;
  for (const auto& need : reg.needs_of(theory))
    if (!s.declares(need)) {
      out.standing = Standing::undeclared;
      out.reason = s.id() + " declares no " + need;
      return out;
    }
  for (const auto& c : s.claims())
    if (reg.entails(c.theory, theory)) {
      out.grounds = c.grounds;
      break;
    }
  auto listed = s.elements(o.list_limit);
  const std::vector<Value> domain = listed ? *listed : s.sample(o.sample, o.seed);
  bool exhaustive = listed.has_value();
  for (const auto& law : reg.laws_of(theory)) {
    detail::LawResult r;
    if (memo && memo->count(law)) r = memo->at(law);
    else {
      r = detail::check_law(s, law, domain, listed.has_value(), o);
      if (memo) (*memo)[law] = r;
    }
    out.examined += r.examined;
    exhaustive = exhaustive && r.exhaustive;
    if (r.refuted) {
      out.standing = Standing::refuted;
      out.law = law;
      out.counterexample = r.counterexample;
      out.reason = "fails at " + r.counterexample + (out.grounds.empty() ? "" : "; the claim by construction is false");
      return out;
    }
  }
  if (exhaustive) {
    out.standing = Standing::verified;
    out.reason = "every law holds at every assignment of the " + std::to_string(domain.size()) + " elements";
  } else if (!out.grounds.empty()) {
    out.standing = Standing::by_construction;
    out.reason = "claimed by construction; no counterexample among " + std::to_string(out.examined) + " assignments tried";
  } else {
    out.standing = Standing::sampled;
    out.reason = "no counterexample among " + std::to_string(out.examined) + " assignments tried, and no claim: not established";
  }
  return out;
}

// What a space is known to hold: the standing of every registered theory whose names it declares.
struct Profile {
  std::string space;
  std::map<std::string, TheoryCheck> checks;

  bool has(const std::string& theory) const {
    auto it = checks.find(theory);
    return it != checks.end() && establishes(it->second.standing);
  }
  const TheoryCheck* find(const std::string& theory) const {
    auto it = checks.find(theory);
    return it == checks.end() ? nullptr : &it->second;
  }
  // The theories established, in the registry's order.
  std::vector<std::string> established(const Registry& reg = Registry::standard()) const {
    std::vector<std::string> out;
    for (const auto& n : reg.names())
      if (has(n)) out.push_back(n);
    return out;
  }
};

inline Profile profile(const Space& s, const Registry& reg = Registry::standard(), const CheckOptions& o = {}) {
  Profile p;
  p.space = s.id();
  std::map<std::string, detail::LawResult> memo;
  for (const auto& name : reg.names()) p.checks[name] = check(s, name, reg, o, &memo);
  return p;
}

// The profile as a verdict on one theory, for callers that speak in verdicts.
inline Verdict verdict(const Profile& p, const std::string& theory) {
  const std::string claim = p.space + " is a " + theory;
  const TheoryCheck* c = p.find(theory);
  if (!c) return Verdict::unknown(claim, "the theory was not checked");
  Verdict v = c->standing == Standing::refuted ? Verdict::no(claim, c->reason, c->examined)
              : establishes(c->standing)       ? Verdict::yes(claim, c->reason, c->examined)
                                               : Verdict::unknown(claim, c->reason, c->examined);
  v.with("standing", word(c->standing));
  if (!c->grounds.empty()) v.with("grounds", c->grounds);
  if (!c->counterexample.empty()) v.with("counterexample", c->counterexample);
  return v;
}

}  // namespace hermeneia::evaluation
