// A law and the world it governs, as data: what scrutiny reads before anything is computed (ADR 0211).
//
// The world is a society of kinds (persons, firms, offices: whatever a law addresses), each with the conduct open to it, what each
// conduct is worth to it with no law, how its worth depends on what the others do (interactions), its disposition to comply (a
// scruple, the cost to it of acting unlawfully whether or not it is caught) and how it revises its conduct. An authority enforces
// with a declared capacity: the probability that an unlawful act is detected is that capacity over the mass acting unlawfully, at most
// one and at least a declared floor, so that enforcement is swamped when many break the law (Sah 1991; Kleiman 2009). That one
// nonlinearity is enough for a law to admit several regimes of conduct, compliance and widespread breach, and for which one a society
// reaches to depend on where it starts.
//
// The law is open terms, each with the readings it admits and who holds each (a court, an agency, the regulated, the drafters); rules,
// each governing one conduct of one kind under the readings it names (`when`), permitting or prohibiting it, with what it transfers to
// whoever acts so, what it sanctions on detection, and named quantities it carries per unit of the conduct (relief paid, revenue,
// hours); and the interpretive arguments for readings with the ranking of their kinds, read by apodeixis's grounded semantics when an
// interpretive strategy asks which readings are admissible.
//
// A variant of a law is the law with amendments applied, each an operation with its own words: fix a term to one reading (the text
// settles it), add a reading (a new ambiguity), drop a rule, add a rule, set a rule's value. Variants are data, so that they can be
// declared, compared and, later, searched (the domain's planned `evolution`).
//
// Remark. Nothing here is any jurisdiction's. A kind, a rule or a reading means what its declaration says; every number is declared,
// and a scrutiny report says that its conclusions hold of the declarations.
//
// Source: R. K. Sah, "Social osmosis and patterns of crime", J. Polit. Econ. 99 (1991) 1272–1295; M. A. R. Kleiman, When Brute Force
// Fails, Princeton 2009, ch. 3 (enforcement swamping and tipping); R. Cooter, "Expressive law and economics", J. Legal Stud. 27 (1998)
// 585–608 (the cost of acting unlawfully apart from sanction); H. L. A. Hart, The Concept of Law, Oxford 1961, ch. 7 (open texture).

#pragma once

#include <nomos/games/populations.hpp>

#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace legislation::scrutiny {

namespace detail {
inline void require(bool ok, const std::string& what) {
  if (!ok) throw std::invalid_argument("legislation::scrutiny: " + what);
}
inline std::string fixed(double x, int digits = 2) {
  std::ostringstream o;
  o.setf(std::ios::fixed);
  o.precision(digits);
  o << x;
  return o.str();
}
}  // namespace detail

using nomos::games::populations::Profile;
using nomos::games::populations::Protocol;

// ---- The world --------------------------------------------------------------------------------------------------------------------

struct Kind {
  std::string id, label;
  double mass = 1;                   // its relative size: weights what is measured, not how it revises
  std::vector<std::string> actions;  // the conduct open to it
  std::vector<double> base;          // each conduct's worth to it with no law and no interaction
  double scruple = 0;                // the cost to it of acting unlawfully, detected or not
  Protocol protocol = Protocol::logit;
  double rate = 1;                   // how fast it revises
};

// payoff(kind, action) += weight × (the share of `other_kind` doing `other_action`)
struct Interaction {
  std::string kind, action, other_kind, other_action;
  double weight = 0;
  std::string note;
};

struct Enforcement {
  double capacity = std::numeric_limits<double>::infinity();  // in the units of mass: how much unlawful conduct it can pursue
  double floor = 0;                                            // detection never below this
};

struct World {
  std::string id;
  std::vector<Kind> kinds;
  std::vector<Interaction> interactions;
  Enforcement enforcement;
  double eta = 0.05;  // the logit's noise level, for kinds that revise by logit

  std::size_t kind(const std::string& id) const {
    for (std::size_t k = 0; k < kinds.size(); k++)
      if (kinds[k].id == id) return k;
    detail::require(false, "no kind " + id);
    return 0;
  }
  std::size_t action(std::size_t k, const std::string& a) const {
    for (std::size_t i = 0; i < kinds[k].actions.size(); i++)
      if (kinds[k].actions[i] == a) return i;
    detail::require(false, kinds[k].id + " has no conduct " + a);
    return 0;
  }
  void check() const {
    detail::require(!kinds.empty(), "a world with at least one kind");
    for (const auto& k : kinds) {
      detail::require(!k.actions.empty(), k.id + " has some conduct open to it");
      detail::require(k.base.size() == k.actions.size(), k.id + " gives a worth for each of its conduct");
      detail::require(k.mass > 0 && k.rate > 0, k.id + " has a positive mass and rate");
    }
    for (const auto& i : interactions) action(kind(i.kind), i.action), action(kind(i.other_kind), i.other_action);
    detail::require(enforcement.capacity >= 0 && enforcement.floor >= 0 && enforcement.floor <= 1, "a capacity not negative, a floor in [0, 1]");
  }
};

// The conduct in place at some time, or any declared start: a share of each kind in each conduct.
struct History {
  std::string id, label;
  Profile state;
};

// ---- The law ----------------------------------------------------------------------------------------------------------------------

struct Term {
  std::string id, text;
  std::vector<std::string> readings;
  std::vector<std::string> holders;  // for each reading, who holds it (empty: undeclared)
};

struct Rule {
  std::string id, provision, text;
  std::string kind, action;                                // the conduct it governs
  std::vector<std::pair<std::string, std::string>> when;  // (term, reading): it applies only under these readings
  bool prohibits = false;
  double transfer = 0;                                     // to whoever acts so, per unit, while it applies
  double sanction = 0;                                     // on detection, where it prohibits
  std::map<std::string, double> quantities;                // carried per unit of the conduct while it applies
};

struct Argument {
  std::string id, term, reading, canon, text;  // an argument for a reading, of a kind (text, purpose, system, history, precedent, …)
};

struct Law {
  std::string id, title;
  std::vector<Term> terms;
  std::vector<Rule> rules;
  std::vector<Argument> arguments;
  std::vector<std::pair<std::string, std::string>> canon_order;  // (weaker kind, stronger kind)
  std::vector<std::pair<std::string, std::string>> undercuts;    // (attacking argument, attacked argument)

  std::size_t term(const std::string& id) const {
    for (std::size_t t = 0; t < terms.size(); t++)
      if (terms[t].id == id) return t;
    detail::require(false, "the law has no term " + id);
    return 0;
  }
  std::size_t reading(std::size_t t, const std::string& r) const {
    for (std::size_t i = 0; i < terms[t].readings.size(); i++)
      if (terms[t].readings[i] == r) return i;
    detail::require(false, "the term " + terms[t].id + " has no reading " + r);
    return 0;
  }
  // Strict: every reading a rule or an argument names is one its term admits. A variant's law is checked loosely, since fixing a term
  // leaves rules and arguments naming readings the text no longer admits, which then bear on nothing.
  void check(const World& w, bool strict = true) const {
    for (const auto& t : terms) {
      detail::require(!t.readings.empty(), "the term " + t.id + " admits at least one reading");
      detail::require(t.holders.empty() || t.holders.size() == t.readings.size(), "a holder for every reading of " + t.id + ", or none");
    }
    for (const auto& r : rules) {
      w.action(w.kind(r.kind), r.action);
      for (const auto& [t, x] : r.when) strict ? (void)reading(term(t), x) : (void)term(t);
      detail::require(r.sanction >= 0, "a sanction is not negative");
    }
    for (const auto& a : arguments) strict ? (void)reading(term(a.term), a.reading) : (void)term(a.term);
  }
};

// ---- Amendments and variants ------------------------------------------------------------------------------------------------------

struct Amendment {
  enum class Op { fix, add_reading, drop, add, set };
  Op op = Op::fix;
  std::string target;  // a term (fix, add_reading) or a rule (drop, set)
  std::string value;   // the reading (fix, add_reading), or the field set (set): transfer, sanction, prohibits, quantity:<name>
  double number = 0;   // the value set
  Rule rule;           // the rule added
  std::string words;   // what the amendment says, in words
};

inline std::string word(Amendment::Op o) {
  switch (o) {
    case Amendment::Op::fix: return "fix";
    case Amendment::Op::add_reading: return "add_reading";
    case Amendment::Op::drop: return "drop";
    case Amendment::Op::add: return "add";
    case Amendment::Op::set: return "set";
  }
  return "fix";
}

struct Variant {
  std::string id, label;
  std::vector<Amendment> amendments;
};

// The law with a variant's amendments applied in order. Fixing a term keeps only that reading: rules conditioned on another reading
// of it never apply, and arguments for other readings are kept (they argue for what the text now excludes) but bear on nothing.
inline Law apply(Law law, const Variant& v) {
  for (const auto& a : v.amendments) {
    switch (a.op) {
      case Amendment::Op::fix: {
        auto& t = law.terms[law.term(a.target)];
        const std::size_t r = law.reading(law.term(a.target), a.value);
        t.readings = {t.readings[r]};
        if (!t.holders.empty()) t.holders = {"the text, as amended (" + v.id + ")"};
        break;
      }
      case Amendment::Op::add_reading: {
        auto& t = law.terms[law.term(a.target)];
        for (const auto& r : t.readings) detail::require(r != a.value, "the term " + t.id + " already admits " + a.value);
        t.readings.push_back(a.value);
        if (!t.holders.empty()) t.holders.push_back("introduced by " + v.id);
        break;
      }
      case Amendment::Op::drop: {
        bool found = false;
        for (std::size_t i = 0; i < law.rules.size(); i++)
          if (law.rules[i].id == a.target) law.rules.erase(law.rules.begin() + static_cast<long>(i)), found = true;
        detail::require(found, "no rule " + a.target + " to drop");
        break;
      }
      case Amendment::Op::add:
        for (const auto& r : law.rules) detail::require(r.id != a.rule.id, "a rule " + a.rule.id + " already stands");
        law.rules.push_back(a.rule);
        break;
      case Amendment::Op::set: {
        Rule* r = nullptr;
        for (auto& x : law.rules)
          if (x.id == a.target) r = &x;
        detail::require(r != nullptr, "no rule " + a.target + " to amend");
        if (a.value == "transfer") r->transfer = a.number;
        else if (a.value == "sanction") r->sanction = a.number;
        else if (a.value == "prohibits") r->prohibits = a.number != 0;
        else if (a.value.rfind("quantity:", 0) == 0) r->quantities[a.value.substr(9)] = a.number;
        else detail::require(false, "a rule has no field " + a.value);
        break;
      }
    }
  }
  return law;
}

}  // namespace legislation::scrutiny
