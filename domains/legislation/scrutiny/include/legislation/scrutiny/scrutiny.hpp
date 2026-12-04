// Scrutiny: a law and its variants, read under the strategies of emergence declared, measured into declared spaces, and compared only
// as those spaces license (ADR 0211).
//
// A scrutiny declares a world, a law, the variants to compare (each the law with amendments), the histories conduct may start from,
// the criteria (each a measure with its space, who declared it and for what purpose, which way is better, how its sets of outcomes are
// compared, a threshold, a tier, whether it ranks) and one strategy for each stage of emergence. For every variant, every reading the
// interpretive strategy yields, and every regime the conduct strategy yields under it, every criterion is measured. What is reported:
//
//   - each criterion's outcomes for each variant as an envelope in its own space, with its standing against the threshold (clear,
//     arguable, untenable), the open terms whose reading alone changes it (pivots), and whether it turns on history (differs across
//     regimes of one reading): hermeneia's evaluation;
//   - each pair of variants related on each compared criterion and overall, lexicographically by tier and by dominance within a tier,
//     incomparability kept; the variants no other is better than (the frontier) and the covering relation: the selection basis on
//     which an evolutionary legislation would act, which is a partial order and not a score;
//   - loopholes: conduct the law makes lawful and pays, chosen in some regime, whose counterfactual closing (the law's transfers and
//     quantities withdrawn from that conduct alone, and conduct allowed to settle again) makes some criterion of the law's purpose better
//     and none worse or incomparable. Closing may displace conduct elsewhere; the regimes after closing are what is compared;
//   - the digest (SHA-256, archeion) of a canonical text of what was declared and what was found, so that a report can be sealed and
//     recomputed.
//
// Proposition 1 (invariance). Every relation, standing, frontier and loophole is unchanged when the values of any criterion are carried
// by an order-isomorphism of its space (hermeneia's Proposition 1), so on an ordinal scale nothing depends on the numbers chosen.
// Proposition 2. The overall relation is a preorder on the variants (hermeneia's Proposition 2).
// Proposition 3 (readings and orders). If one variant's outcomes are a subset of another's on a criterion (as when an amendment fixes a
// term to one of its readings and conduct is otherwise unchanged), it is at most as good in the best (Hoare) order and at least as good
// in the worst (Smyth) order; in the Egli–Milner order neither follows. Fixing a term can therefore only make a standing clearer:
// arguable becomes clear or untenable, never the reverse (the theory note, scrutiny.md §5).
//
// Remark. A scrutiny is computed from its declarations. Its conclusions are about the declared world and the declared strategies, and a
// report says so; it is evidence for a deliberation, not a verdict on a law.

#pragma once

#include <legislation/scrutiny/emergence.hpp>
#include <legislation/scrutiny/measures.hpp>

#include <archeion/fixity/sha256.hpp>

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace legislation::scrutiny {

struct Criterion {
  std::string id, purpose, declared_by;
  MeasurePtr measure;
  he::Better better = he::Better::greater;
  he::SetOrder order = he::SetOrder::both;
  std::optional<std::string> threshold;  // in the space's own notation
  std::size_t tier = 0;
  bool compared = true;
  bool of_purpose = false;  // a criterion of the law's own purpose, by which a loophole is judged
  std::optional<MeasureDecl> declared;  // the declaration the measure was made from, where it was (so the scrutiny can be written out)
};

// A criterion from a declared measure, keeping the declaration.
inline Criterion criterion(const World& w, std::string id, std::string purpose, std::string declared_by, const MeasureDecl& d, he::Better better,
                           he::SetOrder order = he::SetOrder::both, std::optional<std::string> threshold = std::nullopt, std::size_t tier = 0,
                           bool compared = true, bool of_purpose = false) {
  Criterion c;
  c.measure = make_measure(id, w, d);
  c.id = std::move(id), c.purpose = std::move(purpose), c.declared_by = std::move(declared_by);
  c.better = better, c.order = order, c.threshold = std::move(threshold), c.tier = tier, c.compared = compared, c.of_purpose = of_purpose;
  c.declared = d;
  return c;
}

struct Scrutiny {
  World world;
  Law law;
  std::vector<Variant> variants;  // none: the law as enacted
  std::vector<History> histories;
  std::vector<Criterion> criteria;
  std::shared_ptr<const InterpretiveStrategy> interpretation;  // none: declared
  std::shared_ptr<const ConductStrategy> conduct;               // none: dynamics
  bool loopholes = true;
  double chosen = 0.5;  // a conduct is chosen in a regime when its kind's share in it is at least this
  he::CheckOptions check;
};

struct Outcome {
  std::size_t variant = 0;
  Reading reading;
  std::string words;
  Effects effects;
  std::vector<Regime> regimes;
  std::vector<std::vector<he::Value>> values;  // per regime, per criterion
};

struct Closure {
  std::string criterion;
  std::vector<he::Value> before, after;
  std::optional<he::Relation> relation;  // after against before, "above" meaning better; nothing where not licensed
  std::string reason;
};

struct Loophole {
  std::size_t variant = 0, outcome = 0;
  std::string reading, kind, action;
  std::vector<std::string> rules;
  std::vector<std::size_t> regimes;  // where it is chosen
  std::vector<Closure> closures;
  bool improves = false;
  std::string words;
};

struct Report {
  he::Assessment assessment;
  he::Report evaluation;
  std::vector<Law> laws;  // each variant's law
  std::vector<Outcome> outcomes;
  std::vector<Loophole> examined;   // every lawful, paid conduct chosen in some regime, with what closing it does
  std::vector<Loophole> loopholes;  // those whose closing makes the law's purpose better and none of it worse
  std::string interpretation, conduct;
  std::vector<std::string> notes;
  std::string canonical, digest;

  const Outcome* outcome(std::size_t variant, const std::string& words) const {
    for (const auto& o : outcomes)
      if (o.variant == variant && o.words == words) return &o;
    return nullptr;
  }
};

namespace detail {
inline std::string print_state(const World& w, const Profile& x) {
  std::string s;
  for (std::size_t k = 0; k < x.size(); k++) {
    s += (k ? "; " : "") + w.kinds[k].id + ":";
    for (std::size_t a = 0; a < x[k].size(); a++) s += (a ? "," : "") + std::string(" ") + w.kinds[k].actions[a] + " " + fixed(x[k][a], 4);
  }
  return s;
}

inline std::vector<he::Value> measure_all(const World& w, const Law& law, const Interpretation& r, const Effects& e, const std::vector<Regime>& regimes,
                                          const Criterion& c) {
  std::vector<he::Value> out;
  for (const auto& g : regimes) out.push_back(c.measure->value(Situation{w, law, r, e, g.state}));
  return out;
}
}  // namespace detail

inline Report scrutinise(const Scrutiny& S) {
  S.world.check();
  S.law.check(S.world);
  detail::require(!S.criteria.empty(), "at least one criterion");
  for (const auto& c : S.criteria) detail::require(c.measure != nullptr, "the criterion " + c.id + " has a measure");
  const auto interp = S.interpretation ? S.interpretation : std::make_shared<Declared>();
  const auto conduct = S.conduct ? S.conduct : std::make_shared<Dynamics>();
  const auto variants = S.variants.empty() ? std::vector<Variant>{Variant{"enacted", "as enacted", {}}} : S.variants;

  Report R;
  R.interpretation = interp->name() + ": " + interp->describe();
  R.conduct = conduct->name() + ": " + conduct->describe();
  auto& A = R.assessment;
  for (const auto& c : S.criteria) {
    he::Criterion hc;
    hc.id = c.id, hc.purpose = c.purpose, hc.declared_by = c.declared_by, hc.space = c.measure->space();
    hc.better = c.better, hc.order = c.order, hc.tier = c.tier, hc.compared = c.compared;
    if (c.threshold) {
      auto v = hc.space->parse(*c.threshold);
      detail::require(v.has_value(), "the threshold of " + c.id + " is not a value of " + hc.space->id());
      hc.threshold = *v;
    }
    A.criteria.push_back(hc);
  }

  for (std::size_t vi = 0; vi < variants.size(); vi++) {
    const Law L = apply(S.law, variants[vi]);
    L.check(S.world, false);
    R.laws.push_back(L);
    const auto readings = interp->readings(L);
    detail::require(!readings.empty(), "the interpretive strategy leaves no reading of " + variants[vi].id);
    he::Alternative alt;
    alt.id = variants[vi].id, alt.label = variants[vi].label;
    for (std::size_t ri = 0; ri < readings.size(); ri++) {
      Outcome o;
      o.variant = vi, o.reading = readings[ri], o.words = words(L, readings[ri].choice);
      o.effects = effects(S.world, L, readings[ri].choice);
      o.regimes = conduct->regimes(S.world, o.effects, S.histories);
      detail::require(!o.regimes.empty(), "the conduct strategy finds no regime for " + variants[vi].id + " under " + o.words);
      alt.readings.push_back(he::Reading{o.words, choices(L, readings[ri].choice), readings[ri].how});
      std::vector<he::Regime> regs;
      for (std::size_t gi = 0; gi < o.regimes.size(); gi++) regs.push_back(he::Regime{"regime " + std::to_string(gi + 1), o.regimes[gi].share, o.regimes[gi].how});
      alt.regimes.push_back(regs);
      o.values.assign(o.regimes.size(), {});
      for (std::size_t ci = 0; ci < S.criteria.size(); ci++) {
        const auto vs = detail::measure_all(S.world, L, readings[ri].choice, o.effects, o.regimes, S.criteria[ci]);
        for (std::size_t gi = 0; gi < vs.size(); gi++) {
          o.values[gi].push_back(vs[gi]);
          A.cells.push_back(he::Cell{vi, ri, gi, ci, vs[gi], o.regimes[gi].how});
        }
      }
      R.outcomes.push_back(std::move(o));
    }
    A.alternatives.push_back(alt);
  }
  R.evaluation = he::evaluate(A, he::Registry::standard(), S.check);

  // Loopholes, by counterfactual closing.
  std::map<const he::Space*, he::Profile> profiles;
  auto profile_of = [&](const he::SpacePtr& sp) -> const he::Profile& {
    auto it = profiles.find(sp.get());
    if (it == profiles.end()) it = profiles.emplace(sp.get(), he::profile(*sp, he::Registry::standard(), S.check)).first;
    return it->second;
  };
  bool any_purpose = false;
  for (const auto& c : S.criteria) any_purpose = any_purpose || c.of_purpose;
  if (S.loopholes && !any_purpose) R.notes.push_back("no criterion is declared of the law's purpose, so no loophole is judged");
  if (S.loopholes && any_purpose) {
    for (std::size_t oi = 0; oi < R.outcomes.size(); oi++) {
      const auto& o = R.outcomes[oi];
      const Law& L = R.laws[o.variant];
      for (std::size_t k = 0; k < S.world.kinds.size(); k++)
        for (std::size_t a = 0; a < S.world.kinds[k].actions.size(); a++) {
          const auto& c = o.effects[k][a];
          if (!c.lawful || (c.transfer == 0 && c.quantities.empty())) continue;
          std::vector<std::size_t> where;
          for (std::size_t g = 0; g < o.regimes.size(); g++)
            if (o.regimes[g].state[k][a] >= S.chosen) where.push_back(g);
          if (where.empty()) continue;
          Loophole h;
          h.variant = o.variant, h.outcome = oi, h.reading = o.words, h.kind = S.world.kinds[k].id, h.action = S.world.kinds[k].actions[a];
          h.rules = c.rules, h.regimes = where;
          const Effects closed = without(o.effects, k, a);
          const auto after = conduct->regimes(S.world, closed, S.histories);
          bool up = false, down = false;
          for (std::size_t ci = 0; ci < S.criteria.size(); ci++) {
            const auto& cr = S.criteria[ci];
            if (!cr.of_purpose) continue;
            Closure cl;
            cl.criterion = cr.id;
            for (const auto& row : o.values) cl.before.push_back(row[ci]);
            cl.after = detail::measure_all(S.world, L, o.reading.choice, closed, after, cr);
            const auto sc = he::compare_sets(*cr.measure->space(), profile_of(cr.measure->space()), cl.after, cl.before, cr.order);
            if (!sc.licensed) {
              cl.reason = sc.reason;
              down = true;  // what cannot be compared is not shown better
            } else {
              cl.relation = he::detail::orient(sc.relation, cr.better);
              up = up || *cl.relation == he::Relation::greater;
              down = down || *cl.relation == he::Relation::less || *cl.relation == he::Relation::incomparable;
            }
            h.closures.push_back(cl);
          }
          h.improves = up && !down;
          std::string better;
          for (const auto& cl : h.closures)
            if (cl.relation && *cl.relation == he::Relation::greater) better += (better.empty() ? "" : ", ") + cl.criterion;
          h.words = h.kind + " doing " + h.action + " is lawful under " + h.reading + " and paid by " + std::to_string(h.rules.size()) + " rule(s); " +
                    (h.improves ? "closing it makes " + better + " better and nothing of the law's purpose worse"
                                : "closing it does not make the law's purpose better without making some of it worse or incomparable: no loophole by the law's purpose");
          if (h.improves) R.loopholes.push_back(h);
          R.examined.push_back(std::move(h));
        }
    }
  }

  // The canonical text and its digest.
  std::string t = "noetarium.scrutiny/1\nworld " + S.world.id + "\nlaw " + S.law.id + "\ninterpretation " + interp->name() + "\nconduct " + conduct->name() + "\n";
  for (const auto& c : S.criteria) t += "criterion " + c.id + " in " + c.measure->space()->describe() + "\n";
  for (const auto& o : R.outcomes) {
    t += "variant " + variants[o.variant].id + " reading " + o.words + "\n";
    for (std::size_t g = 0; g < o.regimes.size(); g++) {
      t += "  regime " + std::to_string(g + 1) + " " + detail::print_state(S.world, o.regimes[g].state) + "\n";
      for (std::size_t ci = 0; ci < S.criteria.size(); ci++) t += "    " + S.criteria[ci].id + " = " + S.criteria[ci].measure->space()->print(o.values[g][ci]) + "\n";
    }
  }
  for (const auto& h : R.examined) t += "examined " + variants[h.variant].id + " " + h.reading + " " + h.kind + " " + h.action + (h.improves ? " improves" : " does not improve") + "\n";
  R.canonical = t;
  R.digest = archeion::fixity::sha256_hex(t);
  R.notes.push_back("every conclusion holds of the declared world, law, criteria and strategies; it is evidence for deliberation, not a verdict");
  return R;
}

}  // namespace legislation::scrutiny
