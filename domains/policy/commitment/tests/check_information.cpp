#include "common.hpp"
#include <policy/commitment/regret.hpp>

#include <policy/pathways/audit.hpp>

namespace {
void information(Suite& s) {
  auto p = game();
  const pa::Test test{{"left", "right"}, {{.8, .2}, {.2, .8}}};
  const auto with = announce(p, test);
  const auto oracle = reveal_scenario(with);
  s.check("report under unknown law", score(solve(with)) - 1.2, 1.e-10);
  s.check("lottery after report", score(solve(with, Choice::lottery)) - 1., 1.e-10);
  s.check("report can be hidden", score(solve(suppress_reports(with))) - 3., 1.e-10);
  s.check("perfect information", score(solve(oracle)), 1.e-10);
  s.check("perfect information with lottery", score(solve(oracle, Choice::lottery)), 1.e-10);
  p.laws = fixed(p.model.prior);
  const tyche::decision::Table table{{"A", "B"}, {"left", "right"}, {{0., -6.}, {-3., 0.}}};
  const auto tyche = tyche::decision::evsi(table, p.model.prior, test);
  const auto sample = score(solve(p)) - score(solve(announce(p, test)));
  const auto perfect = score(solve(p)) - score(solve(reveal_scenario(p)));
  s.check("Tyche EVSI", sample - tyche.evsi, 1.e-10);
  s.check("Tyche EVPI", perfect - tyche::decision::evpi(table, p.model.prior), 1.e-10);
  s.require("ordered information values", sample > 0 && perfect > sample);

  // An uninformative public coin can convexify deterministic decisions.
  // Its value vanishes for an agency already able to randomize.
  p.laws = Laws(2);
  const auto coin = announce(p, pa::Test{{"yes", "no"}, {{1. / 3, 2. / 3}, {1. / 3, 2. / 3}}});
  s.check("coin as public randomization", score(solve(coin)) - 2., 1.e-10);
  s.check("independent coin has no lottery value", score(solve(coin, Choice::lottery)) - score(solve(p, Choice::lottery)),
          1.e-10);
}
void histories(Suite& s) {
  auto first = act({0., 0.}, "initial screening");
  first.observation = {{"a", "b", "uncertain", "impossible"}, {{.25, 0, .75, 0}, {0, .25, .75, 0}}};
  auto confirm = act({1., 1.}, "confirmation", 1);
  confirm.observation = {{"a", "b"}, {{1., 0.}, {0., 1.}}};
  const pa::Stage step{{act({0., 0.}, "skip"), confirm}, {}};
  const pa::Stage deploy{{act({0., 10.}, "A"), act({10., 0.}, "B")}, {}};
  pa::Model m{{.6, .4}, {{{first}, {}}, step, deploy}, {}, 0, 1};
  Problem p{m, Laws(2)};
  const auto r = solve(p);
  const auto& result = r.best.value();
  const auto rule = result.rules.front().second;
  s.check("pay for confirmation only after ambiguous result", score(r) - .75, 1.e-10);
  s.require("screening rule", rule->after.size() == 4 && rule->after[0]->action == 0 && rule->after[1]->action == 0 &&
                                  rule->after[2]->action == 1 && !rule->after[3]);
  s.require("perfect recall", rule->after[0]->after[0]->action == 0 && rule->after[1]->after[0]->action == 1);
  s.check("average spend", result.audit.spend.nominal - .75, 1.e-10);
  s.check("adverse spend", result.audit.spend.adverse.value - .75, 1.e-10);
  s.require("pathwise spend", result.audit.peak_spend == 1);
  const auto external = pa::audit(m, rule);
  s.check("same nominal loss as pathways replay", external.score.mean - result.audit.loss.nominal, 1.e-10);
  s.check("same spend as pathways replay", external.score.mean_spend - result.audit.spend.nominal, 1.e-10);
  const auto stressed = pa::stress_prior(external, p.laws);
  s.check("stress a fixed rule independently", stressed.mean_loss.upper.value - score(r), 1.e-10);
  p.model.budget = 0;
  s.require("out-of-budget rule rejected", refuses([&] { replay(p, rule); }));
  s.check("no budget for confirmation", score(solve(p)) - 7.5, 1.e-10);
  p.model.prior = {1., 0.};
  p.model.budget = 1;
  s.check("plan covers off-nominal report", score(solve(p)) - .75, 1.e-10);
  const auto incomplete = pa::choose(0, {rule->after[0], {}, rule->after[2], {}});
  s.require("off-nominal incompleteness detected", refuses([&] { replay(p, incomplete); }));
}
void budget(Suite& s) {
  auto lock = act({-100., -100.}, "lock");
  lock.to = 1;
  auto keep = act({0., 0.}, "stay");
  auto finish = act({5., 5.}, "finish", 2);
  auto stranded = act({0., 0.}, "unaffordable", 3);
  stranded.from = 1;
  Problem p{pa::Model{{.5, .5}, {{{lock, keep}, {}}, {{finish, stranded}, {}}}, {}, 0, 2}, Laws(2)};
  const auto r = solve(p);
  s.check("cannot exploit a stranded mode", score(r) - 5., 1.e-10);
  s.require("compatible mode", r.best.value().rules.front().second->action == 1);
  s.require("wrong mode on replay", refuses([&] { replay(p, pa::choose(0, {pa::choose(0)})); }));
  p.model.budget = 1;
  s.require("no complete trajectory feasible", !solve(p).best);
  p.model.initial_mode = 42;
  s.require("no first action feasible", !solve(p).best);
}
void accumulation(Suite& s) {
  auto a = act({1., 2.});
  a.breach = {true, false};
  auto b = act({2., 3.});
  b.breach = {true, false};
  pa::Model m{{.25, .75}, {{{a}, {}}, {{b}, {}}}, {}};
  Problem p{m, fixed(m.prior), {any_breach(m, .25)}};
  auto count = p.guards[0];
  count.aggregation = Accumulation::sum;
  count.name = "number of breaches";
  count.cap = 1.;
  p.guards.push_back(count);
  const auto r = solve(p);
  s.check("any event counted once", r.best->audit.guards[0].adverse.value - .25, 1.e-10);
  s.check("additive burden counts both", r.best->audit.guards[1].adverse.value - .5, 1.e-10);
  s.check("guards preserved under initial report", score(solve(reveal_scenario(p))) - score(r), 1.e-10);
  p.guards.back().cap = .4;
  s.require("binding count infeasible", !solve(p).best);
}
void opportunity_cost(Suite& s) {
  auto p = game();
  p.model.stages[0].actions[0].loss = {9., 2.};
  p.model.stages[0].actions[1].loss = {10., 0.};
  const auto oracle = regret(p);
  s.require("statewise oracle", oracle.benchmark == Values{9., 0.});
  s.check("best absolute cost", score(solve(p)) - 9., 1.e-10);
  const auto minimax = solve(oracle.problem);
  s.check("best opportunity cost", score(minimax) - 1., 1.e-10);
  s.check("choice differs under regret", replay(p, minimax.best->rules).loss.adverse.value - 10., 1.e-10);
  s.check("regret with lottery", score(solve(oracle.problem, Choice::lottery)) - 2. / 3., 1.e-10);
  auto bridge = act({2., -1.}, "bridge", 1);
  bridge.to = 1;
  auto wide = act({1., 10.}, "wide", 2);
  wide.from = 1;
  auto narrow = act({7., 5.}, "narrow", 1);
  narrow.from = 1;
  auto middle = act({4., 6.}, "middle", 1);
  p.model = {p.model.prior, {{{bridge, act({0., 0.})}, {}}, {{wide, narrow, middle}, {}}}, {}, 0, 2};
  const auto limited = regret(p);
  s.require("oracle respects modes and budget", limited.benchmark == Values{4., 4.});
  p.model.budget = 3;
  const auto extra = regret(p);
  s.require("capacity opens another path", extra.benchmark == Values{3., 4.});
  const auto clairvoyant = pa::information(p.model);
  s.check("pathways independent oracle", clairvoyant.perfect_loss - 3.5, 1.e-10);
  s.check("revelation eliminates regret", score(solve(reveal_scenario(extra.problem))), 1.e-10);
  s.require("oracle state limit", refuses<std::length_error>([&] { regret(p, 1); }));
  p.model.budget = 0;
  s.require("no complete oracle path", refuses([&] { regret(p); }));
}
void rectangularity(Suite& s) {
  auto risk = act({0., 0., 0., 100.}, "risk");
  risk.observation = {{"first pair", "second pair"}, {{1., 0.}, {1., 0.}, {0., 1.}, {0., 1.}}};
  auto insure = risk;
  insure.loss.assign(4, 35.5);
  const Values prior(4, .25);
  pa::Model m{prior, {{{risk, insure}, {}}, {{act(Values(4))}, {}}}, {}};
  Problem p{m, Laws(4)};
  p.laws.variation = policy::robustness::Variation{prior, .1};
  const auto r = solve(p);
  s.check("one adverse prior", score(r) - 35., 1.e-10);
  s.require("single prior prefers risk", r.best->rules.front().second->action == 0);
  s.check("coarsening an irrelevant report", score(solve(suppress_reports(p))) - score(r), 1.e-10);
  m.stages.front().risk.radius = .1;
  m.settlement.radius = .1;
  const auto risk_rule = r.best->rules.front().second;
  s.check("local stress compounds across two levels", pa::audit(m, risk_rule).score.risk - 36., 1.e-10);
  const auto nested = pa::solve(m).best().value();
  s.require("rectangular model buys insurance", nested.rule->action == 1);
  s.check("rectangular objective", nested.score.risk - 35.5, 1.e-10);
}
} // namespace
int main() {
  Suite s;
  information(s);
  histories(s);
  budget(s);
  accumulation(s);
  rectangularity(s);
  opportunity_cost(s);
  return s.done();
}
