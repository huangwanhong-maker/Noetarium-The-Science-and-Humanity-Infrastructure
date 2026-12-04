// Checks of hermeneia::evaluation: theories checked on spaces (verified, by construction, sampled, refuted, undeclared, with the
// counterexample), the families of spaces (finite algebras, reals on a scale, subsets, partitions, products, lexicographic products,
// opposites), the agreement of the checker with apodeixis's evaluation of finite structures, licensed operations and their refusals,
// assessments (standings, pivots, history, comparisons by tiers, the frontier and the covering relation), Proposition 1 (invariance
// under an order-isomorphism) and Proposition 2 (the overall relation is a preorder, on random assessments), and admission.

#include <hermeneia/evaluation/evaluation.hpp>

#include <apodeixis/semantics/structure.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <string>
#include <vector>

using namespace hermeneia::evaluation;

namespace {

std::shared_ptr<FiniteSpace> diamond() {  // M3: bottom < a, b, c < top
  return FiniteSpace::from_covers("M3", {"bottom", "a", "b", "c", "top"},
                                  {{"bottom", "a"}, {"bottom", "b"}, {"bottom", "c"}, {"a", "top"}, {"b", "top"}, {"c", "top"}});
}

// The finite space's tables as an apodeixis structure, so that apodeixis's own evaluator can judge the same laws.
apodeixis::semantics::Structure structure(const FiniteSpace& s) {
  apodeixis::semantics::Structure st;
  const std::size_t n = s.size();
  st.size = n;
  auto& le = st.predicates["le"];
  le.arity = 2, le.holds.assign(n * n, 0);
  auto& eq = st.predicates["eq"];
  eq.arity = 2, eq.holds.assign(n * n, 0);
  for (std::size_t a = 0; a < n; a++)
    for (std::size_t b = 0; b < n; b++) {
      const auto i = apodeixis::semantics::detail::tuple_index({a, b}, n);
      le.holds[i] = *s.holds("le", {Value::at(a), Value::at(b)});
      eq.holds[i] = a == b;
    }
  for (const std::string op : {"meet", "join"}) {
    auto& t = st.functions[op];
    t.arity = 2, t.values.assign(n * n, 0);
    for (std::size_t a = 0; a < n; a++)
      for (std::size_t b = 0; b < n; b++) t.values[apodeixis::semantics::detail::tuple_index({a, b}, n)] = s.apply(op, {Value::at(a), Value::at(b)})->element;
  }
  return st;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const auto& reg = Registry::standard();

  // ---- 1. The registry ---------------------------------------------------------------------------------------------------------
  {
    s.require("the standard registry holds ten theories, a Boolean algebra entailing a partial order and a lattice not a total order",
              reg.names().size() == 10 && reg.entails("boolean_algebra", "partial_order") && reg.entails("distributive_lattice", "lattice") &&
                  !reg.entails("lattice", "total_order"));
    const auto laws = reg.laws_of("lattice");
    s.require("a lattice's laws are its semilattices' and a partial order's, each once (7 laws)", laws.size() == 7, std::to_string(laws.size()));
    bool refused = false;
    try {
      Registry r;
      r.add({"broken", {}, {"le"}, {"forall x. le(x,"}, ""});
    } catch (const std::invalid_argument& e) {
      refused = std::string(e.what()).find("not a formula") != std::string::npos;
    }
    s.require("a theory whose law is not a formula is refused, saying so", refused);
  }

  // ---- 2. Finite spaces ----------------------------------------------------------------------------------------------------------
  const auto levels = FiniteSpace::chain("levels", {"low", "medium", "high"});
  const auto P_levels = profile(*levels);
  s.require("a chain of three levels: a total order, a bounded distributive lattice, each verified on every assignment",
            P_levels.find("total_order")->standing == Standing::verified && P_levels.find("distributive_lattice")->standing == Standing::verified &&
                P_levels.has("bounded_lattice") && !P_levels.has("boolean_algebra"),
            word(P_levels.find("boolean_algebra")->standing));

  const auto names = FiniteSpace::nominal("kinds", {"tax", "grant", "loan"});
  const auto P_names = profile(*names);
  s.require("a nominal space declares no order: every order theory undeclared",
            P_names.find("preorder")->standing == Standing::undeclared && P_names.find("preorder")->reason.find("declares no le") != std::string::npos);

  {
    auto bad = std::make_shared<FiniteSpace>("loose", std::vector<std::string>{"a", "b", "c"});
    bad->set_relation("le", {{1, 1, 0}, {0, 1, 1}, {0, 0, 1}});
    const auto c = check(*bad, "preorder");
    s.require("a relation not transitive is refuted as a preorder at x = a, y = b, z = c", c.standing == Standing::refuted && c.counterexample == "x = a, y = b, z = c",
              c.counterexample);
    bad->add_claim({"preorder", "asserted without proof"});
    const auto d = check(*bad, "preorder");
    s.require("a claim by construction that a counterexample refutes is reported as false", d.standing == Standing::refuted && d.reason.find("claim by construction is false") != std::string::npos,
              d.reason);
  }

  const auto M3 = diamond();
  const auto P_M3 = profile(*M3);
  s.require("M3 is a bounded lattice and is not distributive; the counterexample is three atoms",
            P_M3.has("bounded_lattice") && P_M3.find("distributive_lattice")->standing == Standing::refuted &&
                P_M3.find("distributive_lattice")->counterexample == "x = a, y = b, z = c",
            P_M3.find("distributive_lattice")->counterexample);
  {
    const auto N5 = FiniteSpace::from_covers("N5", {"0", "a", "b", "c", "1"}, {{"0", "a"}, {"a", "b"}, {"b", "1"}, {"0", "c"}, {"c", "1"}});
    const auto P = profile(*N5);
    s.require("N5 is a lattice and is not distributive", P.has("lattice") && P.find("distributive_lattice")->standing == Standing::refuted);
    auto vee = std::make_shared<FiniteSpace>("V", std::vector<std::string>{"o", "p", "q"});
    vee->set_relation("le", {{1, 1, 1}, {0, 1, 0}, {0, 0, 1}});
    const auto missing = vee->derive_lattice();
    const auto Q = profile(*vee);
    s.require("a poset with two maximal elements has no join of them: no lattice operations derived, a partial order verified",
              missing.has_value() && Q.has("partial_order") && Q.find("lattice")->standing == Standing::undeclared);
  }

  // ---- 3. The checker against apodeixis's evaluator ----------------------------------------------------------------------------
  {
    const auto st = structure(*M3);
    bool agree = true;
    std::string where;
    for (const std::string theory : {"preorder", "partial_order", "lattice", "distributive_lattice", "total_order"}) {
      bool all = true;
      for (const auto& law : reg.laws_of(theory)) all = all && apodeixis::semantics::evaluate(st, apodeixis::syntax::formula(law));
      const bool ours = establishes(check(*M3, theory).standing);
      if (all != ours) agree = false, where = theory;
    }
    s.require("on M3 the checker and apodeixis's Tarski evaluation of the tabulated structure agree on five theories", agree, where);
  }

  // ---- 4. Reals, subsets, partitions ------------------------------------------------------------------------------------------
  const auto money = std::make_shared<RealSpace>("money", Scale::ratio, "EUR", true);
  const auto score = std::make_shared<RealSpace>("score", Scale::ordinal);
  {
    const auto Pm = profile(*money);
    const auto Ps = profile(*score);
    s.require("additive money: a total order and an ordered commutative monoid by construction, no counterexample in the sample",
              Pm.find("total_order")->standing == Standing::by_construction && Pm.find("ordered_commutative_monoid")->standing == Standing::by_construction &&
                  Pm.find("total_order")->examined > 0);
    s.require("an ordinal score declares no addition: the monoid undeclared, the order by construction",
              Ps.find("ordered_commutative_monoid")->standing == Standing::undeclared && Ps.has("total_order"));
    bool refused = false;
    try {
      RealSpace bad("bad", Scale::ordinal, "", true);
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("an ordinal quantity declared additive is refused", refused);
  }
  const auto groups = std::make_shared<SubsetSpace>("groups", std::vector<std::string>{"w", "x", "y", "z"});
  {
    const auto P = profile(*groups);
    s.require("the subsets of four points: a Boolean algebra verified on all 16, with its grounds",
              P.find("boolean_algebra")->standing == Standing::verified && !P.find("boolean_algebra")->grounds.empty() &&
                  P.find("total_order")->standing == Standing::refuted);
    const auto p = groups->parse("{x, z}");
    s.require("a subset read and printed back", p && groups->print(*p) == "{x, z}");
  }
  const auto classes = std::make_shared<PartitionSpace>("classes", std::vector<std::string>{"p", "q", "r", "s"});
  {
    const auto P = profile(*classes);
    const auto five = PartitionSpace("five", {"1", "2", "3", "4", "5"}).elements(100);
    s.require("partitions of four: 15 elements, a bounded lattice verified, not distributive; of five, 52 (Bell's numbers)",
              classes->elements(100)->size() == 15 && P.find("bounded_lattice")->standing == Standing::verified &&
                  P.find("distributive_lattice")->standing == Standing::refuted && five && five->size() == 52);
    const auto a = classes->parse("{p q | r | s}"), b = classes->parse("{p | q r | s}");
    s.require("the join of {p q | r | s} and {p | q r | s} is {p q r | s}, their meet the discrete partition",
              a && b && classes->print(*classes->apply("join", {*a, *b})) == "{p q r | s}" && classes->print(*classes->apply("meet", {*a, *b})) == "{p | q | r | s}");
  }

  // ---- 5. Products, lexicographic products, opposites -------------------------------------------------------------------------
  {
    const auto small = std::make_shared<SubsetSpace>("pair", std::vector<std::string>{"u", "v"});
    const ProductSpace prod("levels×pair", {levels, small});
    const auto P = profile(prod);
    s.require("levels × subsets of two: a lattice verified, not a total order (an incomparable pair found)",
              P.has("lattice") && P.find("total_order")->standing == Standing::refuted && !P.find("total_order")->counterexample.empty());
    const LexicographicSpace lex("levels,levels", {levels, levels});
    s.require("the lexicographic product of two chains is a total order", check(lex, "total_order").standing == Standing::verified);
    const OppositeSpace opp("levels-reversed", levels);
    const auto Po = profile(opp);
    const auto c = compare(opp, Po, Value::at(0), Value::at(2));
    s.require("the opposite of a chain is a chain with low above high", Po.has("total_order") && c.licensed && c.relation == Relation::greater);
  }

  // ---- 6. Licensed operations --------------------------------------------------------------------------------------------------
  {
    const auto c = compare(*names, P_names, Value::at(0), Value::at(1));
    s.require("a comparison on a nominal space is refused, naming the preorder it lacks", !c.licensed && c.reason.find("needs preorder") != std::string::npos, c.reason);
    const auto e1 = envelope(*levels, P_levels, {Value::at(2), Value::at(0), Value::at(2)});
    s.require("on a chain the envelope is an interval [low, high]", e1.kind == "interval" && e1.meet == Value::at(0) && e1.join == Value::at(2));
    const auto e2 = envelope(*M3, P_M3, {Value::at(1), Value::at(2)});
    s.require("on M3 the envelope of {a, b} is bounded by bottom and top, both values minimal and maximal",
              e2.kind == "bounds" && M3->print(*e2.meet) == "bottom" && M3->print(*e2.join) == "top" && e2.minimal.size() == 2 && e2.maximal.size() == 2);
    const auto e3 = envelope(*names, P_names, {Value::at(0), Value::at(1)});
    s.require("on a nominal space the envelope is the set of values itself", e3.kind == "set" && e3.values.size() == 2 && e3.minimal.empty());
    const std::vector<Value> A = {Value::at(0), Value::at(2)}, B = {Value::at(1)};
    const auto best = compare_sets(*levels, P_levels, A, B, SetOrder::best), worst = compare_sets(*levels, P_levels, A, B, SetOrder::worst),
               both = compare_sets(*levels, P_levels, A, B, SetOrder::both);
    s.require("{low, high} against {medium}: above in its best (Hoare), below in its worst (Smyth), incomparable in both (Egli–Milner)",
              best.relation == Relation::greater && worst.relation == Relation::less && both.relation == Relation::incomparable);
    const auto Ps = profile(*score);
    const auto no_sum = sum(*score, Ps, {Value::real(1), Value::real(2)});
    const auto yes_sum = sum(*money, profile(*money), {Value::real(1.5), Value::real(2.25)});
    s.require("a sum of ordinal scores is refused; a sum of money is 3.75", !no_sum.licensed && yes_sum.licensed && yes_sum.value.number == 3.75, no_sum.reason);
  }

  // ---- 7. An assessment ---------------------------------------------------------------------------------------------------------
  // Three alternatives, each under readings of one open term t (narrow, broad); B has two regimes under its broad reading.
  // Criteria: safety in levels (tier 0, threshold medium); who is excluded (subsets, fewer better); cost (ordinal score, lower
  // better); a descriptive classification (nominal, not compared); and a nominal criterion declared compared, which must be refused.
  auto build = [&](double (*f)(double)) {
    Assessment A;
    for (const std::string id : {"A", "B", "C"}) {
      Alternative alt;
      alt.id = id;
      alt.readings = {{"t=narrow", {{"t", "narrow"}}, "declared"}, {"t=broad", {{"t", "broad"}}, "declared"}};
      alt.regimes = {{{"r0", 1, ""}}, {{"r0", 1, ""}}};
      A.alternatives.push_back(alt);
    }
    A.alternatives[1].regimes[1] = {{"r0", 0.6, ""}, {"r1", 0.4, ""}};
    const auto kinds = FiniteSpace::nominal("kinds", {"tax", "grant"});
    A.criteria = {{"safety", "keep the place safe", "the legislature", levels, Better::greater, SetOrder::both, Value::at(1), 0, true},
                  {"excluded", "exclude no one who needs access", "an advocate", groups, Better::lesser, SetOrder::both, std::nullopt, 1, true},
                  {"cost", "keep enforcement cheap", "the treasury", score, Better::lesser, SetOrder::both, std::nullopt, 1, true},
                  {"kind", "what instrument it is", "the analyst", kinds, Better::greater, SetOrder::both, std::nullopt, 1, false}};
    auto put = [&](std::size_t a, std::size_t r, std::size_t g, std::size_t c, Value v) { A.cells.push_back({a, r, g, c, v, "test"}); };
    // A: safety medium under both readings, excludes {w} under broad; cost 2.
    put(0, 0, 0, 0, Value::at(1)), put(0, 1, 0, 0, Value::at(1));
    put(0, 0, 0, 1, Value::subset({})), put(0, 1, 0, 1, Value::subset({0}));
    put(0, 0, 0, 2, Value::real(f(2))), put(0, 1, 0, 2, Value::real(f(2)));
    // B: safety medium under narrow, and under broad high or low by regime; excludes nothing; cost 1.
    put(1, 0, 0, 0, Value::at(1)), put(1, 1, 0, 0, Value::at(2)), put(1, 1, 1, 0, Value::at(0));
    for (std::size_t r = 0; r < 2; r++) put(1, r, 0, 1, Value::subset({})), put(1, r, 0, 2, Value::real(f(1)));
    put(1, 1, 1, 1, Value::subset({})), put(1, 1, 1, 2, Value::real(f(1)));
    // C: safety medium both; excludes {w, x}; cost 3. Dominated by A on every criterion.
    put(2, 0, 0, 0, Value::at(1)), put(2, 1, 0, 0, Value::at(1));
    put(2, 0, 0, 1, Value::subset({0, 1})), put(2, 1, 0, 1, Value::subset({0, 1}));
    put(2, 0, 0, 2, Value::real(f(3))), put(2, 1, 0, 2, Value::real(f(3)));
    for (std::size_t a = 0; a < 3; a++)
      for (std::size_t r = 0; r < 2; r++)
        for (std::size_t g = 0; g < A.alternatives[a].regimes[r].size(); g++) put(a, r, g, 3, Value::at(a == 1 ? 1 : 0));
    return A;
  };
  const auto A = build([](double x) { return x; });
  const auto R = evaluate(A);
  s.require("A's safety is clear, B's arguable (low in one regime), C's clear",
            R.summary(0, 0)->standing == "clear" && R.summary(1, 0)->standing == "arguable" && R.summary(2, 0)->standing == "clear");
  s.require("the open term t is a pivot of A's exclusion and B's safety, not of A's safety; B's safety turns on history",
            R.summary(0, 0)->pivots.empty() && R.summary(0, 1)->pivots == std::vector<std::string>{"t"} &&
                R.summary(1, 0)->pivots == std::vector<std::string>{"t"} && R.summary(1, 0)->turns_on_history && !R.summary(0, 0)->turns_on_history);
  {
    const auto* AC = R.pair(0, 2);
    const auto* AB = R.pair(0, 1);
    s.require("A and C are equivalent in safety (tier 0); A is better on exclusion and cost, so A dominates C, decided at tier 1",
              AC->relation == Relation::greater && AC->tier == std::size_t{1} && AC->a_better.size() == 2, word(AC->relation));
    s.require("A and B are incomparable at tier 0: safety {medium} against {low, medium, high} in Egli–Milner order (B's best is "
              "better, its worst worse), and the report says so",
              AB->relation == Relation::incomparable && AB->tier == std::size_t{0} && !AB->incomparable.empty(),
              word(AB->relation) + " " + std::to_string(AB->incomparable.size()));
    s.require("the frontier is {A, B}; the covering relation has C below A only",
              R.frontier == std::vector<std::size_t>{0, 1} && R.covers == std::vector<std::pair<std::size_t, std::size_t>>{{2, 0}});
  }
  {
    auto A2 = A;
    A2.criteria[3].compared = true;
    const auto R2 = evaluate(A2);
    bool found = false;
    for (const auto& r : R2.refused) found = found || r.find("kind cannot rank") != std::string::npos;
    s.require("a nominal criterion declared compared is refused as a ranking, and leaves A and C, equivalent at tier 0, incomparable at tier 1",
              found && R2.pair(0, 2)->relation == Relation::incomparable && R2.pair(0, 2)->tier == std::size_t{1});
  }
  {
    auto A3 = A;
    A3.criteria[1].tier = 0, A3.criteria[0].tier = 1;
    const auto R3 = evaluate(A3);
    s.require("with exclusion first, B (excluding no one) is better than A, decided at tier 0", R3.pair(1, 0)->relation == Relation::greater && R3.pair(1, 0)->tier == std::size_t{0});
  }

  // ---- 8. Proposition 1: invariance under an order-isomorphism ------------------------------------------------------------------
  {
    const auto Acubed = build([](double x) { return x * x * x - 10; });
    const auto Rc = evaluate(Acubed);
    bool same = Rc.frontier == R.frontier && Rc.covers == R.covers;
    for (std::size_t i = 0; i < R.pairs.size(); i++) same = same && R.pairs[i].relation == Rc.pairs[i].relation && R.pairs[i].per_criterion == Rc.pairs[i].per_criterion;
    s.require("Proposition 1: costs carried by x ↦ x³ − 10 (strictly increasing) leave every relation, the frontier and the covers unchanged", same);
  }

  // ---- 9. Proposition 2: a preorder, on random assessments ----------------------------------------------------------------------
  {
    calx::random::Stream rng(7, 1, 2, 3);
    bool transitive = true;
    std::size_t triples = 0;
    for (int round = 0; round < 150 && transitive; round++) {
      Assessment X;
      const std::size_t n = 5;
      for (std::size_t a = 0; a < n; a++) {
        Alternative alt;
        alt.id = "a" + std::to_string(a);
        alt.readings = {{"r", {}, ""}};
        alt.regimes = {{{"g0", 0.5, ""}, {"g1", 0.5, ""}}};
        X.alternatives.push_back(alt);
      }
      X.criteria = {{"c0", "", "", levels, Better::greater, static_cast<SetOrder>(rng.below(4)), std::nullopt, rng.below(2), true},
                    {"c1", "", "", groups, Better::lesser, static_cast<SetOrder>(rng.below(4)), std::nullopt, rng.below(2), true},
                    {"c2", "", "", M3, Better::greater, static_cast<SetOrder>(rng.below(4)), std::nullopt, rng.below(2), true}};
      for (std::size_t a = 0; a < n; a++)
        for (std::size_t g = 0; g < 2; g++) {
          X.cells.push_back({a, 0, g, 0, Value::at(rng.below(3)), ""});
          std::vector<std::size_t> m;
          for (std::size_t i = 0; i < 4; i++)
            if (rng.uniform() < 0.4) m.push_back(i);
          X.cells.push_back({a, 0, g, 1, Value::subset(m), ""});
          X.cells.push_back({a, 0, g, 2, Value::at(rng.below(5)), ""});
        }
      const auto Rx = evaluate(X);
      auto atleast = [&](std::size_t a, std::size_t b) {
        if (a == b) return true;
        const auto r = Rx.pair(a, b)->relation;
        return r == Relation::greater || r == Relation::equivalent;
      };
      for (std::size_t a = 0; a < n; a++)
        for (std::size_t b = 0; b < n; b++)
          for (std::size_t c = 0; c < n; c++)
            if (atleast(a, b) && atleast(b, c)) {
              triples++;
              if (!atleast(a, c)) transitive = false;
            }
    }
    s.require("Proposition 2: on 150 random assessments over a chain, a Boolean algebra and M3, with random set orders and tiers, "
              "'at least as good as' is transitive",
              transitive && triples > 0, std::to_string(triples));
  }

  // ---- 10. Admission into hermeneia's semantic spaces ---------------------------------------------------------------------------
  {
    const auto a1 = admit(*levels, P_levels);
    const auto a2 = admit(*names, P_names);
    const auto a3 = admit(*money, profile(*money));
    s.require("a chain is admitted as an order space, a nominal space as a discrete one, money on a sample of its values",
              a1.admitted && a1.space.family == hermeneia::spaces::CarrierFamily::order_lattice && a2.admitted &&
                  a2.space.family == hermeneia::spaces::CarrierFamily::discrete_set && a3.admitted &&
                  a3.admission_verdict.piece("carrier").find("sample") != std::string_view::npos);
    const auto v = verdict(P_M3, "distributive_lattice");
    s.require("a profile speaks as a verdict: M3 is not a distributive lattice, with its counterexample", v.fails() && v.piece("counterexample") == "x = a, y = b, z = c");
  }

  return s.done();
}
