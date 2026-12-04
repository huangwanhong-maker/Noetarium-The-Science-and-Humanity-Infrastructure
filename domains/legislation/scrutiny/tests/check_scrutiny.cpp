// Checks of legislation/scrutiny: a law and its variants read under declared strategies of emergence, measured into declared spaces and
// compared only as their algebra licenses (ADR 0211).
//
// Semantics by hand on the invented relief on tips: under each reading the rules that apply, a prohibition prevailing, the detection a
// swamped authority manages, the payoffs. Amendments: a term fixed, a rule's penalty set, a rule dropped, a duplicate refused, strict
// and loose checks. Strategies: declared readings; argued readings with and without a ranking of kinds; conventions among interpreters
// with their shares; a work's own strategy registered; the pure equilibria agreeing with the regimes dynamics finds; the history in
// place reaching compliance and the relabelled one widespread breach. Measures by hand: an amount, who is reached, likeness respected
// (L ∧ T), the ladder of breach, payoffs by Pareto. The scrutiny of the invented act: its standings, pivots and turns on history; fixing
// the text leaving an enforcement problem that heavier penalties close; the covering relation and frontier; loopholes exactly the
// relabelling conduct; Propositions 1 to 3; the frontier under another set order; the digest recomputed and changed. Refusals.

#include <legislation/scrutiny/examples.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

using namespace legislation::scrutiny;
namespace ex = legislation::scrutiny::examples;

namespace {
using State = std::vector<double>;

template <class F>
bool refused(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

std::size_t variant(const Report& R, const std::string& id) {
  for (std::size_t i = 0; i < R.assessment.alternatives.size(); i++)
    if (R.assessment.alternatives[i].id == id) return i;
  return 999;
}
std::size_t criterion(const Report& R, const std::string& id) {
  for (std::size_t i = 0; i < R.assessment.criteria.size(); i++)
    if (R.assessment.criteria[i].id == id) return i;
  return 999;
}
const he::CriterionSummary& summary(const Report& R, const std::string& v, const std::string& c) { return *R.evaluation.summary(variant(R, v), criterion(R, c)); }

std::set<std::string> frontier(const Report& R) {
  std::set<std::string> f;
  for (auto i : R.evaluation.frontier) f.insert(R.assessment.alternatives[i].id);
  return f;
}
std::set<std::pair<std::string, std::string>> covers(const Report& R) {
  std::set<std::pair<std::string, std::string>> c;
  for (auto [a, b] : R.evaluation.covers) c.insert({R.assessment.alternatives[a].id, R.assessment.alternatives[b].id});
  return c;
}
std::set<std::string> loopholes(const Report& R) {
  std::set<std::string> s;
  for (const auto& h : R.loopholes) s.insert(R.assessment.alternatives[h.variant].id + " | " + h.reading + " | " + h.kind + " " + h.action);
  return s;
}
Profile vertex(const World& w, const std::vector<std::string>& actions) {
  Profile p;
  for (std::size_t k = 0; k < w.kinds.size(); k++) {
    State s(w.kinds[k].actions.size(), 0.0);
    s[w.action(k, actions[k])] = 1;
    p.push_back(s);
  }
  return p;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const World w = ex::tip_relief_world();
  const Law act = ex::tip_relief_act();
  const Interpretation narrow{0, 0}, broad{1, 1};  // [voluntary only][listed], [service charges too][any tipped]

  {
    const auto e = effects(w, act, narrow);
    const auto& sc = e[w.kind("restaurants")][1];
    const auto& pt = e[w.kind("others")][1];
    const auto& hb = e[w.kind("tipped")][1];
    s.require("narrowly read, relief claimed on a service charge or on pay called tips is unlawful (R2b, R3b), the staff's relief lawful (R1)",
              !sc.lawful && sc.sanction == 2 && sc.transfer == 0.6 && sc.rules == std::vector<std::string>{"R2b"} && !pt.lawful && hb.lawful && hb.transfer == 1.2);
    const auto b = effects(w, act, broad);
    s.require("broadly read, both are lawful and relieved (R2a, R3a)", b[1][1].lawful && b[1][1].rules == std::vector<std::string>{"R2a"} && b[2][1].lawful &&
                                                                         b[2][1].quantities.at("relief") == 1.0);
    const auto all = vertex(w, {"hold below", "service charge", "pay as tips"});
    const double d = detection(w, e, all);
    const auto f = payoffs(w, e, all);
    s.require("one capacity spread over 2.5 of unlawful mass detects 0.16; the payoffs by hand: 0.38 to a relabelling restaurant, 0.28 to an employer",
              std::abs(d - 0.16) < 1e-12 && std::abs(f[1][1] - 0.38) < 1e-12 && std::abs(f[2][1] - 0.28) < 1e-12, std::to_string(d));
    World tight = w;
    tight.enforcement.capacity = 0.01;
    s.require("detection never below its floor, and one where nothing is unlawful", std::abs(detection(tight, e, all) - 0.05) < 1e-12 &&
                                                                                        detection(w, e, vertex(w, {"hold below", "voluntary tips", "wages"})) == 1);
  }

  {
    const auto vs = ex::tip_relief_variants();
    const Law closed = apply(act, vs[4]);
    s.require("fixing both terms leaves one interpretation, under which neither broad rule applies", interpretations(closed) == 1 &&
                                                                                                     effects(w, closed, {0, 0})[1][1].rules == std::vector<std::string>{"R2b"});
    const Law heavier = apply(act, vs[5]);
    bool doubled = false;
    for (const auto& r : heavier.rules) doubled = doubled || (r.id == "R3b" && r.sanction == 4);
    s.require("a penalty set by amendment; a credit drops four rules and adds five", doubled && apply(act, vs[6]).rules.size() == act.rules.size() - 4 + 5);
    Variant dup{"dup", "", {Amendment{Amendment::Op::add, "", "", 0, act.rules[0], ""}}};
    Variant bad{"bad", "", {Amendment{Amendment::Op::fix, "tip", "gratuity", 0, {}, ""}}};
    Variant twice{"twice", "", {Amendment{Amendment::Op::add_reading, "tip", "voluntary only", 0, {}, ""}}};
    Law typo = act;
    typo.rules[1].when = {{"tip", "service charge"}};
    s.require("refusals: a rule already standing, a reading a term does not admit, a reading twice; strictly, a rule naming a reading not admitted",
              refused([&] { apply(act, dup); }) && refused([&] { apply(act, bad); }) && refused([&] { apply(act, twice); }) && refused([&] { typo.check(w); }) &&
                  !refused([&] { closed.check(w, false); }));
  }

  {
    s.require("declared: four interpretations of the act", Declared().readings(act).size() == 4);
    const auto open = Argued().readings(act);
    Law ranked = act;
    ranked.canon_order = {{"text", "purpose"}, {"text", "system"}};
    const auto fixed = Argued().readings(ranked);
    s.require("argued: with the kinds unranked no argument is decisive (four readings); with text below purpose and system, one, narrow",
              open.size() == 4 && fixed.size() == 1 && fixed[0].choice == narrow && fixed[0].how.find("fixed") != std::string::npos, fixed.empty() ? "" : fixed[0].how);
    const auto conv = Conventional().readings(act);
    double total = 0;
    for (const auto& r : conv) total += r.share;
    Conventional lean;
    lean.canon_weight = {{"purpose", 1.5}};
    double vol = 0;
    for (const auto& r : lean.readings(act))
      if (r.choice[0] == 0) vol += r.share;
    s.require("conventional: with equal weights every combination is a convention, the shares (18/19)², the start at each term's balance reaching none; weighing purpose more draws most to it",
              conv.size() == 4 && std::abs(total - (18.0 / 19) * (18.0 / 19)) < 1e-9 && vol > 0.6 && vol < 1, std::to_string(total) + ", " + std::to_string(vol));
    auto S = Strategies::standard();
    S.interpretive["first"] = [](const Settings&) {
      struct First : InterpretiveStrategy {
        std::string name() const override { return "first"; }
        std::string describe() const override { return "the first reading of every term"; }
        std::vector<Reading> readings(const Law& law) const override { return {Reading{Interpretation(law.terms.size(), 0), "first", 1}}; }
      };
      return std::make_shared<First>();
    };
    s.require("a work's own strategy registered beside the standard ones", S.make_interpretive("first")->readings(act).size() == 1 &&
                                                                               refused([&] { S.make_conduct("oracle"); }));
  }

  {
    const auto e = effects(w, act, narrow);
    const auto eq = Equilibria().regimes(w, e, {});
    Dynamics dyn;
    dyn.draws = 32;
    const auto rg = dyn.regimes(w, e, ex::tip_relief_histories());
    std::size_t matched = 0;
    for (const auto& r : rg) {
      Profile p = r.state;
      for (auto& st : p) {
        const std::size_t m = static_cast<std::size_t>(std::max_element(st.begin(), st.end()) - st.begin());
        std::fill(st.begin(), st.end(), 0.0), st[m] = 1;
      }
      for (const auto& q : eq) matched += nomos::games::populations::distance(p, q.state) == 0;
    }
    s.require("narrowly read: three pure equilibria, and the regimes the dynamics finds are exactly they", eq.size() == 3 && rg.size() == 3 && matched == 3,
              std::to_string(eq.size()) + " and " + std::to_string(rg.size()));
    std::string in_place, relabelled;
    for (const auto& r : rg) {
      for (const auto& h : r.histories) (h == "in place" ? in_place : relabelled) = detail::print_state(w, r.state);
    }
    s.require("the history in place reaches compliance; the relabelled one, widespread breach", in_place.find("wages 1.0000") != std::string::npos &&
                                                                                                  relabelled.find("pay as tips 0.99") != std::string::npos, relabelled);
  }

  {
    const auto e = effects(w, act, broad);
    const auto x = vertex(w, {"hold below", "service charge", "pay as tips"});
    const auto C = ex::tip_relief_criteria(w);
    const Situation sit{w, act, broad, e, x};
    auto get = [&](const std::string& id) {
      for (const auto& c : C)
        if (c.id == id) return std::make_pair(c.measure->value(sit), c.measure->space());
      return std::make_pair(he::Value{}, he::SpacePtr{});
    };
    const auto [cost, cs] = get("cost");
    const auto [un, us] = get("unintended");
    const auto [in, is] = get("intended");
    const auto [al, as] = get("alike");
    const auto [br, bs] = get("breach");
    s.require("broadly read with everyone relabelling: relief 1.2 + 0.6 + 2.0 = 3.8; relief reaching restaurants and others besides the staff intended",
              std::abs(cost.number - 3.8) < 1e-9 && us->print(un) == "{restaurants, others}" && is->print(in) == "{tipped}", us->print(un));
    s.require("likeness respected: the staff and restaurants relieved alike (1.2), others apart (1.0): {tipped restaurants | others}; no breach",
              as->print(al) == "{tipped restaurants | others}" && bs->print(br) == "none", as->print(al));
    const auto en = effects(w, act, narrow);
    const auto [br2, bs2] = std::make_pair(C[4].measure->value(Situation{w, act, narrow, en, x}), C[4].measure->space());
    const auto y = vertex(w, {"hold below", "voluntary tips", "pay as tips"});
    s.require("narrowly read the same conduct is widespread breach (2.5 of 3.5); employers alone, 2 of 3.5, still widespread",
              bs2->print(br2) == "widespread" && bs2->print(C[4].measure->value(Situation{w, act, narrow, en, y})) == "widespread");
    const auto& wp = *C[6].measure->space();
    const auto a = C[6].measure->value(Situation{w, act, broad, e, x}), b = C[6].measure->value(Situation{w, act, broad, e, vertex(w, {"hold below", "voluntary tips", "wages"})});
    s.require("payoffs by Pareto's order: everyone relabelling is better for both employers and the same for the staff", wp.holds("le", {b, a}).value_or(false) &&
                                                                                                                             !wp.holds("le", {a, b}).value_or(true));
  }

  auto S = ex::tip_relief();
  const auto R = scrutinise(S);
  {
    const auto un = summary(R, "enacted", "unintended");
    s.require("as enacted, relief reaching kinds not intended is arguable, turns on both terms and on history; reaching the staff is clear",
              un.standing == "arguable" && un.pivots == std::vector<std::string>{"occupation", "tip"} && un.turns_on_history &&
                  summary(R, "enacted", "intended").standing == "clear");
    s.require("both terms fixed and the cliff tapered: still arguable, turning on history alone (the text closed, the enforcement swamped)",
              summary(R, "closed", "unintended").standing == "arguable" && summary(R, "closed", "unintended").pivots.empty() &&
                  summary(R, "closed", "unintended").turns_on_history && summary(R, "closed", "breach").standing == "arguable");
    s.require("with the penalties doubled too: clear, one regime, no breach", summary(R, "closed, heavier", "unintended").standing == "clear" &&
                                                                                 !summary(R, "closed, heavier", "unintended").turns_on_history &&
                                                                                 summary(R, "closed, heavier", "breach").standing == "clear");
    s.require("like earners treated alike: untenable as enacted, clear under the credit", summary(R, "enacted", "alike").standing == "untenable" &&
                                                                                           summary(R, "credit", "alike").standing == "clear");
    const auto cv = covers(R);
    s.require("covers: as enacted below each single fix; taper below both fixed, below both fixed with heavier penalties",
              cv.count({"enacted", "no service charges"}) && cv.count({"enacted", "listed"}) && cv.count({"taper", "closed"}) && cv.count({"closed", "closed, heavier"}) &&
                  cv.size() == 4);
    s.require("the frontier: each single fix, both fixed with heavier penalties, and the credit", frontier(R) == std::set<std::string>{"no service charges", "listed", "closed, heavier", "credit"});
    const auto* p = R.evaluation.pair(variant(R, "closed, heavier"), variant(R, "credit"));
    s.require("the heavier closing and the credit are incomparable: cheaper and on purpose against alike and nobody worse off by breach", p &&
                                                                                                                                          p->relation == he::Relation::incomparable &&
                                                                                                                                          p->a_better == std::vector<std::string>{"cost", "unintended"} &&
                                                                                                                                          p->b_better == std::vector<std::string>{"alike"});
    const std::set<std::string> want{
        "enacted | [tip=voluntary only] [occupation=any tipped] | others pay as tips",
        "enacted | [tip=service charges too] [occupation=listed] | restaurants service charge",
        "enacted | [tip=service charges too] [occupation=any tipped] | restaurants service charge",
        "enacted | [tip=service charges too] [occupation=any tipped] | others pay as tips",
        "no service charges | [tip=voluntary only] [occupation=any tipped] | others pay as tips",
        "listed | [tip=service charges too] [occupation=listed] | restaurants service charge",
        "taper | [tip=voluntary only] [occupation=any tipped] | others pay as tips",
        "taper | [tip=service charges too] [occupation=listed] | restaurants service charge",
        "taper | [tip=service charges too] [occupation=any tipped] | restaurants service charge",
        "taper | [tip=service charges too] [occupation=any tipped] | others pay as tips",
    };
    bool staff_not = true;
    for (const auto& h : R.examined)
      if (h.kind == "tipped") staff_not = staff_not && !h.improves;
    s.require("loopholes: exactly the relabelling the broad readings make lawful; the staff's own relief examined and not one (closing it loses the intended reach)",
              loopholes(R) == want && staff_not, std::to_string(R.loopholes.size()) + " of " + std::to_string(R.examined.size()) + " examined");
  }

  {
    // Proposition 3: fixing a term to one of its readings keeps a subset of the outcomes, under the declared strategy.
    const std::size_t a = variant(R, "no service charges"), b = variant(R, "enacted");
    bool subset = true, hoare = true, smyth = true, clearer = true;
    for (std::size_t c = 0; c < R.assessment.criteria.size(); c++) {
      const auto& sa = *R.evaluation.summary(a, c);
      const auto& sb = *R.evaluation.summary(b, c);
      for (const auto& v : sa.values) subset = subset && std::find(sb.values.begin(), sb.values.end(), v) != sb.values.end();
      const auto& sp = *R.assessment.criteria[c].space;
      if (R.assessment.criteria[c].compared) {
        hoare = hoare && he::below(sp, sa.values, sb.values, he::SetOrder::best);
        smyth = smyth && he::below(sp, sb.values, sa.values, he::SetOrder::worst);
      }
      if (sb.standing == "clear" || sb.standing == "untenable") clearer = clearer && sa.standing == sb.standing;
    }
    s.require("Proposition 3: excluding service charges keeps a subset of the outcomes; below in the best order, above in the worst; no standing made less clear",
              subset && hoare && smyth && clearer);
  }

  {
    // Proposition 1: the cost carried by x ↦ x³ + 7 into an ordinal scale changes nothing that is reported.
    auto T = ex::tip_relief();
    const auto base = T.criteria[0].measure;
    T.criteria[0].measure = std::make_shared<Custom>(std::make_shared<he::RealSpace>("cost, transformed", he::Scale::ordinal, "index"),
                                                     [base](const Situation& x) { return he::Value::real(std::pow(base->value(x).number, 3) + 7); }, "x³ + 7 of the cost");
    const auto Q = scrutinise(T);
    bool same = frontier(Q) == frontier(R) && covers(Q) == covers(R) && loopholes(Q) == loopholes(R);
    for (std::size_t i = 0; i < R.evaluation.pairs.size(); i++) same = same && R.evaluation.pairs[i].relation == Q.evaluation.pairs[i].relation;
    s.require("Proposition 1: the cost carried by an order-isomorphism onto an ordinal scale leaves every relation, the frontier, the covers and the loopholes",
              same && Q.digest != R.digest);
    // Proposition 2: at least as good as is transitive.
    const std::size_t n = R.assessment.alternatives.size();
    auto ge = [&](std::size_t a, std::size_t b) {
      const auto* p = R.evaluation.pair(a, b);
      return p && (p->relation == he::Relation::greater || p->relation == he::Relation::equivalent);
    };
    bool transitive = true;
    for (std::size_t a = 0; a < n; a++)
      for (std::size_t b = 0; b < n; b++)
        for (std::size_t c = 0; c < n; c++)
          if (a != b && b != c && a != c && ge(a, b) && ge(b, c)) transitive = transitive && ge(a, c);
    s.require("Proposition 2: 'at least as good as' among the seven variants is transitive", transitive);
  }

  {
    auto T = ex::tip_relief();
    for (auto& c : T.criteria)
      if (c.id == "alike") c.order = he::SetOrder::worst;
    T.loopholes = false;
    const auto Q = scrutinise(T);
    s.require("with likeness judged by its worst outcomes, the heavier closing rises above each single fix: the frontier is the heavier closing and the credit",
              frontier(Q) == std::set<std::string>{"closed, heavier", "credit"});
    auto U = ex::tip_relief();
    U.law.canon_order = {{"text", "purpose"}, {"text", "system"}};
    U.interpretation = std::make_shared<Argued>();
    U.loopholes = false;
    const auto V = scrutinise(U);
    s.require("read as the ranked arguments direct, the act has one reading, and relief reaching kinds not intended still turns on history",
              V.outcomes[0].words == "[tip=voluntary only] [occupation=listed]" && summary(V, "enacted", "unintended").turns_on_history &&
                  summary(V, "enacted", "unintended").pivots.empty());
  }

  {
    const auto R2 = scrutinise(ex::tip_relief());
    auto T = ex::tip_relief();
    T.world.enforcement.capacity = 0.5;
    T.loopholes = false;
    const auto R3 = scrutinise(T);
    s.require("the digest: 64 hexadecimal digits, the same when recomputed, another when the authority's capacity changes",
              R.digest.size() == 64 && R2.digest == R.digest && R3.digest != R.digest);
  }

  {
    auto T = ex::tip_relief();
    T.criteria.clear();
    auto U = ex::tip_relief();
    U.criteria[0].threshold = "{tipped}";
    auto V = ex::tip_relief();
    V.criteria[0].measure = nullptr;
    MeasureDecl entropy;
    entropy.kind = "entropy";
    s.require("refusals: no criterion; a threshold not a value of its space; a criterion without a measure; an unknown measure",
              refused([&] { scrutinise(T); }) && refused([&] { scrutinise(U); }) && refused([&] { scrutinise(V); }) &&
                  refused([&] { make_measure("x", w, entropy); }));
  }

  return s.done();
}
