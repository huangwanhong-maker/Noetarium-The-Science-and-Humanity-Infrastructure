#include "common.hpp"

namespace {
void nested(Suite& s) {
  auto observe = hold(4);
  observe.observation = {{"a", "b"}, {{1, 0}, {1, 0}, {0, 1}, {0, 1}}};
  const Action outcome{"finish", 0, 0, 0, {0, 0, 0, 100}, {false, false, false, true}, {}};
  const Risk tail{0, .5, 1};
  Model m{Values(4, .25), {{{observe}, tail}, {{outcome}, {}}}, tail, 0, 0};
  const auto rule = choose(0, {choose(0), choose(0)});
  auto r = audit(m, rule);
  s.check("pooled nominal", r.score.mean - 25, 0);
  s.check("nested shortfall", r.score.risk - 100, 0);
  s.check("flat shortfall", pooled(r, tail).value - 50, 0);
  s.check("risk weighting separate from failure", r.score.worst_failure - .25, 1e-14);
  s.require("both histories", r.visits.size() == 3 && r.leaves.size() == 4);
  s.check("nominal terminal mass", r.leaves.back().probability - .25, 0);
  s.check("adverse path mass", r.leaves.back().risk_weight - 1, 0);
  m.stages[0].risk = m.settlement = {.1, 1, 0};
  r = audit(m, rule);
  s.check("rectangular worst mean", r.score.risk - 36, 1e-12);
  s.check("rectangular worst failure", r.score.worst_failure - .36, 1e-12);
  policy::robustness::Weights laws(4);
  laws.variation = policy::robustness::Variation{m.prior, .1};
  const auto fixed = stress_prior(r, laws);
  s.check("committed prior worst mean", fixed.mean_loss.upper.value - 35, 1e-11);
  s.check("committed prior best mean", fixed.mean_loss.lower.value - 15, 1e-11);
  s.check("committed prior worst failure", fixed.failure.upper.value - .35, 1e-12);
  s.check("root loss equals audit", solve(m).best()->score.risk - r.score.risk, 0);
  m.stages[1].actions[0].breach = {true, false, false, false};
  r = audit(m, rule);
  s.check("adversaries disagree", r.leaves.front().failure_weight - r.leaves.front().risk_weight - .16, 1e-13);
  // Without the signal both adversaries get only the settlement TV ball.
  auto hidden = blind(m);
  s.check("one prior without revelation", solve(hidden).best()->score.risk - 35, 1e-12);
}
void replay(Suite& s) {
  auto m = tiger();
  m.stages[0].risk = {.15, .5, .25};
  m.stages[1].risk = {.07, .3, .1};
  m.settlement = {.01, .4, .2};
  const auto rule = choose(1, {choose(1, {choose(2), choose(0)}), choose(1, {choose(0), choose(1)})});
  const auto r = audit(m, rule);
  s.require("complete tree", r.visits.size() == 7 && r.leaves.size() == 8);
  s.require("history and budget", r.visits[2].signals == History{0, 0} && r.visits[2].available == 0);
  s.check("twice-confirmed posterior", r.visits[2].posterior[0] - .7225 / .745, 1e-13);
  s.check("posterior remains ambiguous", r.visits[3].posterior[0] - .5, 1e-13);
  double p = 0, q = 0, w = 0, mean = 0, risk = 0, bad = 0, fail = 0;
  for (const auto& leaf : r.leaves) {
    p += leaf.probability;
    q += leaf.risk_weight;
    w += leaf.failure_weight;
    mean += leaf.probability * leaf.loss;
    risk += leaf.risk_weight * leaf.loss;
    bad += leaf.probability * leaf.failed;
    fail += leaf.failure_weight * leaf.failed;
  }
  s.check("probability sums", p - 1, 1e-13);
  s.check("risk sums", q - 1, 1e-13);
  s.check("service sums", w - 1, 1e-13);
  s.check("reconstruct mean", r.score.mean - mean, 1e-13);
  s.check("reconstruct nested risk", r.score.risk - risk, 1e-12);
  s.check("reconstruct probability", r.score.failure - bad, 1e-13);
  s.check("reconstruct worst probability", r.score.worst_failure - fail, 1e-13);
  const auto x = stress_prior(r, policy::robustness::Weights(2));
  s.check("sensor noise integrated", x.conditional_failure[0] - .0225, 1e-13);
  s.check("total includes monitoring", x.conditional_loss[1] + 2.975, 1e-13);
  s.require("posterior dimension", rejected([&] { stress_prior(r, policy::robustness::Weights(1)); }));
  s.require("no support", rejected([&] { stress_prior(r, policy::robustness::Weights(3)); }));
  s.require("unreachable id", rejected([&] { audit(m, choose(100)); }));
  s.require("missing response", rejected([&] { audit(m, choose(1, {nullptr, choose(0)})); }));
  s.require("wrong arity", rejected([&] { audit(m, choose(1)); }));
  s.require("audit cap", rejected<std::length_error>([&] { audit(m, rule, 2); }));
  m.budget = 1;
  s.require("budget on second test", rejected([&] { audit(m, rule); }));
}
void failure_event(Suite& s) {
  // The service event is counted once even when breached repeatedly.
  Action a = hold(2);
  a.breach = {true, false};
  Model m{{.3, .7}, {{{a}, {}}, {{a}, {}}}, {}, 0, 0};
  const auto r = solve(m).best().value();
  s.check("repeated event", r.score.failure - .3, 1e-14);
  m.stages[0].actions[0].observation = {{"none", "true"}, {{0, 1}, {0, 1}}};
  const auto rule = solve(m).best()->rule;
  s.require("impossible branch omitted", !rule->after[0] && rule->after[1]);
  s.require("audit follows only reachable history", audit(m, rule).visits.size() == 2);
  m.stages[0].actions[0].observation.likelihood[0] = {.1, .9};
  s.require("newly reachable branch requires rule", rejected([&] { audit(m, rule); }));
}
} // namespace
int main() {
  Suite s;
  nested(s);
  replay(s);
  failure_event(s);
  return s.done();
}
