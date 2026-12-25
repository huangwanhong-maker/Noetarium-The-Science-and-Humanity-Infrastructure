#include <calx/verification/check.hpp>
#include <philosophy/logic/logic.hpp>

int main() {
  using namespace philosophy::logic;
  calx::verification::Suite s;

  const auto p = var("p"), q = var("q"), r = var("r");

  // 1. Classical propositional tautologies, Modus Ponens, Contraposition & non-entailment
  {
    s.require("Law of Excluded Middle (p v ~p) is a tautology", is_tautology(lor(p, lnot(p))));
    s.require("Double Negation Equivalence ~~p <=> p", logically_equivalent(lnot(lnot(p)), p));
    s.require("Contraposition (p -> q) <=> (~q -> ~p)",
              logically_equivalent(implies(p, q), implies(lnot(q), lnot(p))));
    s.require("Modus Ponens: {p, p -> q} |= q", entails({p, implies(p, q)}, q));
    s.require("Hypothetical Syllogism: {p -> q, q -> r} |= (p -> r)",
              entails({implies(p, q), implies(q, r)}, implies(p, r)));
    s.require("Affirming the Consequent is invalid: {q, p -> q} |/= p",
              !entails({q, implies(p, q)}, p));
  }

  // 2. Minimal Inconsistent Subsets (MUS) extraction
  {
    // Premises: [0]: p, [1]: p -> q, [2]: ~q, [3]: r (irrelevant atom)
    // Unique MUS must be {0, 1, 2} (excludes irrelevant premise 3)
    const auto muses = minimal_inconsistent_subsets({p, implies(p, q), lnot(q), r});
    s.require("MUS extraction isolates exact minimal conflict {0,1,2} excluding irrelevant r",
              muses.size() == 1 && muses[0].size() == 3 &&
              muses[0][0] == 0 && muses[0][1] == 1 && muses[0][2] == 2);
  }

  // 3. ASPIC+ structured argumentation attack induction (Rebuttal, Undercut, Undermine)
  {
    // Arg 0: Tweety is a bird -> defeasible rule d_fly => flies (ordinary premise: bird)
    // Arg 1: Tweety is a penguin -> strict exception undercuts d_fly => ~flies
    // Arg 2: Witness report => ~bird (undermines Arg 0's ordinary premise)
    const auto bird = var("bird"), flies = var("flies");
    const std::vector<StructuredArgument> args = {
        {"A0_fly",       {bird}, "d_fly", flies,       ""},
        {"A1_penguin",   {},     "",      lnot(flies), "d_fly"},
        {"A2_not_bird",  {},     "",      lnot(bird),  ""},
    };
    const auto sys = induce_aspic_framework(args);
    bool has_rebut = false, has_undercut = false, has_undermine = false;
    for (const auto& atk : sys.attacks) {
      if (atk.attacker == 1 && atk.target == 0 && atk.kind == AttackKind::Rebuttal)  has_rebut = true;
      if (atk.attacker == 1 && atk.target == 0 && atk.kind == AttackKind::Undercut)  has_undercut = true;
      if (atk.attacker == 2 && atk.target == 0 && atk.kind == AttackKind::Undermine) has_undermine = true;
    }
    s.require("ASPIC+ induces exact Rebuttal, Undercut, and Undermine attacks",
              has_rebut && has_undercut && has_undermine);
    // Strict/unattacked A1 and A2 survive in the grounded extension; A0 is defeated!
    bool a0_in = false, a1_in = false, a2_in = false;
    for (std::size_t idx : sys.grounded_in) {
      if (idx == 0) a0_in = true;
      if (idx == 1) a1_in = true;
      if (idx == 2) a2_in = true;
    }
    s.require("ASPIC+ grounded semantics accepts unattacked A1 & A2 and defeats A0",
              !a0_in && a1_in && a2_in);
  }

  return s.done();
}
