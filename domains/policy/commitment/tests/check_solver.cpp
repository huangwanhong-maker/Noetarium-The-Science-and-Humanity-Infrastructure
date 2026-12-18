#include "common.hpp"

namespace {
void minimax(Suite& s) {
  auto p = game();
  const auto discrete = solve(p);
  s.check("best deterministic cost", score(discrete) - 3., 1.e-10);
  s.require("choose B", discrete.best->rules.size() == 1 && discrete.best->rules[0].second->action == 1);
  s.check("pure numerical lower bound", discrete.lower_bound - 3., 1.e-10);
  s.require("needs integrality branches", discrete.branches == 3);
  const auto mixed = solve(p, Choice::lottery);
  s.check("two-action saddle", score(mixed) - 2., 1.e-10);
  s.check("adversary indifferent left", mixed.best->audit.loss.by_scenario[0] - 2., 1.e-10);
  s.check("adversary indifferent right", mixed.best->audit.loss.by_scenario[1] - 2., 1.e-10);
  s.check("root relaxation recorded", discrete.relaxation->audit.loss.adverse.value - score(mixed), 1.e-10);
  s.require("two-point lottery", mixed.best->rules.size() == 2);
  double a = 0;
  for (const auto& [w, r] : mixed.best->rules)
    if (r->action == 0) a += w;
  s.check("choose A with probability one third", a - 1. / 3, 1.e-10);
  s.check("mixed numerical lower bound", mixed.lower_bound - 2., 1.e-10);
  const auto unfavorable = pa::choose(0);
  const auto fixed_rule = replay(p, unfavorable);
  s.check("nominal benchmark", fixed_rule.loss.nominal - 3., 0.);
  s.check("single-prior stress", fixed_rule.loss.adverse.value - 6., 1.e-11);
  s.check("law witness", fixed_rule.loss.adverse.weights.at(1) - 1., 1.e-11);
  // Even a nominally impossible scenario must be handled.
  p.model.prior = {1., 0.};
  s.check("zero nominal mass still admitted", score(solve(p)) - 3., 1.e-10);
  p.laws = fixed(p.model.prior);
  s.check("prior equality removes stress", score(solve(p)), 1.e-10);
  p.laws = fixed(Values{0., 1.});
  s.check("nominal law need not satisfy restrictions", score(solve(p)), 1.e-10);
  for (auto& a : p.model.stages.front().actions)
    for (double& x : a.loss)
      x -= 1.e8;
  p.laws = Laws(2);
  s.check("signed objective with large common base", score(solve(p, Choice::lottery)) + 1.e8 - 2., 1.e-7);
}

void protections(Suite& s) {
  auto p = game();
  // Each deterministic allocation leaves one group entirely unserved.
  const Guard first{"A", .6, {{{0., 0.}, {1., 1.}}}, Accumulation::any};
  const Guard second{"B", .6, {{{1., 1.}, {0., 0.}}}, Accumulation::any};
  p.guards = {first, second};
  const auto search = solve(p);
  s.require("no pure plan meets both limits", !search.best && bool(search.relaxation));
  const auto mixed = solve(p, Choice::lottery).best.value();
  s.check("first limit binds", mixed.audit.guards[0].adverse.value - .6, 1.e-10);
  s.check("second limit slack", mixed.audit.guards[1].adverse.value - .4, 1.e-10);
  s.check("constrained minimax mixture", mixed.audit.loss.adverse.value - 2.4, 1.e-10);
  s.require("conditional component guard failure", !replay(p, mixed.rules.front().second).satisfies(p.guards));
  s.require("unconditional robustness", mixed.audit.satisfies(p.guards, 1.e-9));
  p.guards[0].cap = .35;
  s.require("contradictory guard caps", !solve(p, Choice::lottery).best);
  const Guard disparity{"A minus B", -.2, {{{-1., -1.}, {1., 1.}}}};
  p.guards = {disparity};
  const auto fair = solve(p, Choice::lottery).best.value();
  s.check("signed group disparity", fair.audit.guards[0].adverse.value + .2, 1.e-10);
  s.check("asymmetric rule", fair.audit.loss.adverse.value - 3.6, 1.e-10);
  p.guards = {Guard{"A", .5, {{{0., 1.}, {1., 0.}}}, Accumulation::any}};
  const auto authorized = solve(p, Choice::lottery);
  s.check("guard adversary can differ from objective", score(authorized) - 3., 1.e-10);
  const auto audit = replay(p, pa::choose(0));
  s.check("guard probability one", audit.guards[0].adverse.value - 1., 1.e-10);
}
void support(Suite& s) {
  auto p = game();
  auto& actions = p.model.stages[0].actions;
  actions.front().breach = {false, true};
  actions.back().breach = {true, false};
  p.laws = fixed(Values{1., 0.});
  p.guards = {any_breach(p.model, 0.)};
  s.require("excluded scenario cannot force a breach", solve(p).best->rules.at(0).second->action == 0);
  p.laws = Laws(2);
  s.require("no policy avoids breach in both scenarios", !solve(p, Choice::lottery).best);
  auto receive = act({0.});
  receive.observation = {{"usual", "rare"}, {{1. - 1.e-12, 1.e-12}}};
  auto ignore = act({0.});
  ignore.breach = {true};
  pa::Model m{{1.}, {{{receive}, {}}, {{ignore, act({1.})}, {}}}, {}};
  Problem rare{m, fixed(m.prior), {any_breach(m, 0.)}};
  const auto decision = solve(rare);
  const auto rule = decision.best->rules.front().second;
  s.require("zero cap excludes violations at rare signal", rule->after[0]->action == 1 && rule->after[1]->action == 1);
  s.check("no missed rare breach", decision.best->audit.guards[0].adverse.value, 0.);
  const auto failed = pa::choose(0, {pa::choose(1), pa::choose(0)});
  s.check("rare breach remains observable", replay(rare, failed).guards.at(0).adverse.value - 1.e-12, 1.e-22);
}
void errors(Suite& s) {
  auto p = game();
  auto invalid = [&](auto change) {
    auto copy = p;
    change(copy);
    return refuses([&] { solve(copy); });
  };
  s.require("nested risk cannot be silently ignored", invalid([](auto& q) { q.model.settlement.radius = .1; }));
  s.require("nested tail model refused", invalid([](auto& q) { q.model.stages[0].risk = {0., .5, 1.}; }));
  s.require("law dimension mismatch", invalid([](auto& q) { q.laws = Laws(3); }));
  s.require("contradictory law bounds", invalid([](auto& q) {
              q.laws.limit(0, .7, .8);
              q.laws.limit(1, .7, .8);
            }));
  s.require("negative action mass", refuses([&] { replay(p, Lottery{{-.1, pa::choose(0)}}); }));
  s.require("unnormalized lottery", refuses([&] { replay(p, Lottery{{.8, pa::choose(1)}}); }));
  s.require("missing action", refuses([&] { replay(p, pa::Rule{}); }));
  s.require("invalid rule index", refuses([&] { replay(p, pa::choose(2)); }));
  s.require("action past horizon", refuses([&] { replay(p, pa::choose(1, {pa::choose(0)})); }));
  s.require("empty guard", invalid([](auto& q) { q.guards.push_back({}); }));
  p.guards = {any_breach(p.model, .5)};
  s.require("duplicate guard", invalid([](auto& q) { q.guards.push_back(q.guards[0]); }));
  s.require("invalid event cap", invalid([](auto& q) { q.guards[0].cap = 1.1; }));
  s.require("invalid event", invalid([](auto& q) { q.guards[0].values[0][0][1] = .2; }));
  s.require("missing scenario", invalid([](auto& q) { q.guards[0].values[0][0].pop_back(); }));
  s.require("missing action", invalid([](auto& q) { q.guards[0].values[0].pop_back(); }));
  s.require("invalid sequence limit", refuses([&] { solve(p, Choice::deterministic, {0}); }));
  auto exhausted = [&](Limits cap) { return refuses<std::length_error>([&] { solve(p, Choice::deterministic, cap); }); };
  s.require("sequence cap", exhausted({.sequences = 1}));
  s.require("outcome cap", exhausted({.entries = 3}));
  s.require("tableau cap", exhausted({.tableau = 1}));
  s.require("branch or cut cap", exhausted({.masters = 1}));
  s.require("replay cap", exhausted({.visits = 1}));
}
} // namespace
int main() {
  Suite s;
  minimax(s);
  protections(s);
  support(s);
  errors(s);
  return s.done();
}
