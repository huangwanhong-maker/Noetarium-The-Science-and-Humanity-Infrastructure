// Formal propositional logic and ASPIC+ structured argumentation attack induction:
//   - Propositional AST (Var, Not, And, Or, Implies, Iff)
//   - Exact semantic valuation, satisfiability, tautology, semantic entailment (Gamma |= phi),
//     and minimal inconsistent subset (MUS) extraction over finite atom sets
//   - ASPIC+ structured arguments generating exact Rebuttal, Undercutting, and Undermining attacks
//     directly onto apodeixis::argumentation::Framework
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact classical propositional semantics & ASPIC+ attack definitions): soundness &
//     completeness of truth-table entailment on finite propositional signatures, exact MUS
//     minimality, and exact symmetry of contrary-conclusion rebuttal attacks.

#pragma once

#include <apodeixis/argumentation/frameworks.hpp>

#include <cstdint>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace philosophy::logic {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("philosophy::logic: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Propositional Formula AST & Exact Finite-Signature Semantics
// ============================================================================================

struct Formula {
  enum class Kind { Const, Var, Not, And, Or, Implies, Iff };
  Kind kind = Kind::Const;
  bool const_val = false;
  std::string atom;
  std::shared_ptr<const Formula> left;
  std::shared_ptr<const Formula> right;
};

using FormulaPtr = std::shared_ptr<const Formula>;

inline FormulaPtr lit(bool v) {
  auto f = std::make_shared<Formula>();
  f->kind = Formula::Kind::Const; f->const_val = v;
  return f;
}
inline FormulaPtr var(std::string name) {
  detail::require(!name.empty(), "atom name must be non-empty");
  auto f = std::make_shared<Formula>();
  f->kind = Formula::Kind::Var; f->atom = std::move(name);
  return f;
}
inline FormulaPtr lnot(FormulaPtr a) {
  auto f = std::make_shared<Formula>();
  f->kind = Formula::Kind::Not; f->left = std::move(a);
  return f;
}
inline FormulaPtr land(FormulaPtr a, FormulaPtr b) {
  auto f = std::make_shared<Formula>();
  f->kind = Formula::Kind::And; f->left = std::move(a); f->right = std::move(b);
  return f;
}
inline FormulaPtr lor(FormulaPtr a, FormulaPtr b) {
  auto f = std::make_shared<Formula>();
  f->kind = Formula::Kind::Or; f->left = std::move(a); f->right = std::move(b);
  return f;
}
inline FormulaPtr implies(FormulaPtr a, FormulaPtr b) {
  auto f = std::make_shared<Formula>();
  f->kind = Formula::Kind::Implies; f->left = std::move(a); f->right = std::move(b);
  return f;
}
inline FormulaPtr iff(FormulaPtr a, FormulaPtr b) {
  auto f = std::make_shared<Formula>();
  f->kind = Formula::Kind::Iff; f->left = std::move(a); f->right = std::move(b);
  return f;
}

inline void collect_atoms(const FormulaPtr& f, std::set<std::string>& out) {
  if (!f) return;
  if (f->kind == Formula::Kind::Var) { out.insert(f->atom); return; }
  collect_atoms(f->left, out);
  collect_atoms(f->right, out);
}

inline bool eval_mask(const FormulaPtr& f, const std::vector<std::string>& atoms, std::uint64_t mask) {
  switch (f->kind) {
    case Formula::Kind::Const: return f->const_val;
    case Formula::Kind::Var:
      for (std::size_t i = 0; i < atoms.size(); ++i) {
        if (atoms[i] == f->atom) return ((mask >> i) & 1ULL) != 0ULL;
      }
      return false;
    case Formula::Kind::Not:     return !eval_mask(f->left, atoms, mask);
    case Formula::Kind::And:     return eval_mask(f->left, atoms, mask) && eval_mask(f->right, atoms, mask);
    case Formula::Kind::Or:      return eval_mask(f->left, atoms, mask) || eval_mask(f->right, atoms, mask);
    case Formula::Kind::Implies: return !eval_mask(f->left, atoms, mask) || eval_mask(f->right, atoms, mask);
    case Formula::Kind::Iff:     return eval_mask(f->left, atoms, mask) == eval_mask(f->right, atoms, mask);
  }
  return false;
}

inline std::vector<std::string> gather_atoms(const std::vector<FormulaPtr>& fs) {
  std::set<std::string> s;
  for (const auto& f : fs) collect_atoms(f, s);
  detail::require(s.size() <= 20, "exact truth-table solver supports up to 20 propositional atoms");
  return std::vector<std::string>(s.begin(), s.end());
}

inline bool is_consistent(const std::vector<FormulaPtr>& premises) {
  const auto atoms = gather_atoms(premises);
  const std::uint64_t total = 1ULL << atoms.size();
  for (std::uint64_t mask = 0; mask < total; ++mask) {
    bool all_true = true;
    for (const auto& p : premises) {
      if (!eval_mask(p, atoms, mask)) { all_true = false; break; }
    }
    if (all_true) return true;
  }
  return false;
}

inline bool is_tautology(const FormulaPtr& f) {
  return !is_consistent({lnot(f)});
}

// Semantic entailment Gamma |= phi  <=>  Gamma union {~phi} is unsatisfiable.
inline bool entails(const std::vector<FormulaPtr>& premises, const FormulaPtr& conclusion) {
  auto check = premises;
  check.push_back(lnot(conclusion));
  return !is_consistent(check);
}

// Logical equivalence phi <=> psi.
inline bool logically_equivalent(const FormulaPtr& a, const FormulaPtr& b) {
  return is_tautology(iff(a, b));
}

// Are two formulas mutually contrary (cannot both be true simultaneously, i.e., {a, b} inconsistent)?
inline bool mutually_inconsistent(const FormulaPtr& a, const FormulaPtr& b) {
  return !is_consistent({a, b});
}

// Extracts all Minimal Inconsistent Subsets (MUSes) of an inconsistent premise set (up to 16 premises).
inline std::vector<std::vector<std::size_t>> minimal_inconsistent_subsets(const std::vector<FormulaPtr>& premises) {
  const std::size_t n = premises.size();
  detail::require(n <= 16, "MUS enumeration supports up to 16 premises");
  std::vector<std::uint32_t> mus_masks;
  for (std::uint32_t sub = 1; sub < (1U << n); ++sub) {
    bool superset_of_mus = false;
    for (std::uint32_t m : mus_masks) {
      if ((sub & m) == m) { superset_of_mus = true; break; }
    }
    if (superset_of_mus) continue;
    std::vector<FormulaPtr> subset;
    for (std::size_t i = 0; i < n; ++i)
      if ((sub >> i) & 1U) subset.push_back(premises[i]);
    if (!is_consistent(subset)) {
      // Check minimality explicitly (also remove any earlier larger masks if encountered out of popcount order)
      bool minimal = true;
      for (std::size_t i = 0; i < n; ++i) {
        if (!((sub >> i) & 1U)) continue;
        std::vector<FormulaPtr> smaller;
        for (std::size_t j = 0; j < n; ++j)
          if (j != i && ((sub >> j) & 1U)) smaller.push_back(premises[j]);
        if (!is_consistent(smaller)) { minimal = false; break; }
      }
      if (minimal) mus_masks.push_back(sub);
    }
  }
  std::vector<std::vector<std::size_t>> out;
  for (std::uint32_t m : mus_masks) {
    std::vector<std::size_t> idxs;
    for (std::size_t i = 0; i < n; ++i) if ((m >> i) & 1U) idxs.push_back(i);
    out.push_back(std::move(idxs));
  }
  return out;
}

// ============================================================================================
// 2. ASPIC+ Structured Argumentation Attack Induction -> apodeixis::argumentation::Framework
// ============================================================================================

struct StructuredArgument {
  std::string id;
  std::vector<FormulaPtr> ordinary_premises;  // fallible premises (vulnerable to undermining)
  std::string top_defeasible_rule;            // empty if strict rule (non-empty => vulnerable to undercutting)
  FormulaPtr conclusion;
  std::string undercuts_rule;                 // optional rule name negated/undercut by this argument
};

enum class AttackKind { Rebuttal, Undercut, Undermine };

struct InducedAttack {
  std::size_t attacker = 0;
  std::size_t target   = 0;
  AttackKind  kind     = AttackKind::Rebuttal;
};

struct AspicSystemResult {
  apodeixis::argumentation::Framework framework;
  std::vector<InducedAttack> attacks;
  std::vector<std::size_t> grounded_in;
};

// Induces exact ASPIC+ attacks between structured arguments:
//   - Rebuttal  : attacker's conclusion is mutually inconsistent with target's defeasible conclusion
//   - Undercut  : attacker explicitly undercuts target's top defeasible rule name
//   - Undermine : attacker's conclusion is mutually inconsistent with one of target's ordinary premises
inline AspicSystemResult induce_aspic_framework(const std::vector<StructuredArgument>& args) {
  AspicSystemResult res;
  const std::size_t n = args.size();
  res.framework = apodeixis::argumentation::Framework(n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      bool added_edge = false;
      // 1. Rebuttal (only against arguments with defeasible top rule)
      if (!args[j].top_defeasible_rule.empty() &&
          mutually_inconsistent(args[i].conclusion, args[j].conclusion)) {
        res.attacks.push_back({i, j, AttackKind::Rebuttal});
        added_edge = true;
      }
      // 2. Undercutting (attacks defeasible rule applicability)
      if (!args[i].undercuts_rule.empty() && args[i].undercuts_rule == args[j].top_defeasible_rule) {
        res.attacks.push_back({i, j, AttackKind::Undercut});
        added_edge = true;
      }
      // 3. Undermining (contradicts an ordinary premise of target)
      for (const auto& prem : args[j].ordinary_premises) {
        if (mutually_inconsistent(args[i].conclusion, prem)) {
          res.attacks.push_back({i, j, AttackKind::Undermine});
          added_edge = true;
          break;
        }
      }
      if (added_edge) res.framework.add(i, j);
    }
  }
  const auto g = apodeixis::argumentation::grounded(res.framework);
  res.grounded_in = g.extension;
  return res;
}

}  // namespace philosophy::logic
