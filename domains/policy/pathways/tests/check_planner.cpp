#include "common.hpp"

#include <random>

namespace {
void signal_value(Suite& s) {
  const auto m = tiger();
  const auto info = information(m);
  s.check("abstain without learning", info.blind.score.mean, 0);
  s.check("two independent signals", info.adaptive.score.mean + 2.975, 1e-12);
  s.check("net information", info.value - 2.975, 1e-12);
  s.check("oracle", info.perfect_loss + 10, 1e-12);
  s.check("perfect information", info.perfect_value - 10, 1e-12);
  const auto r = solve(m);
  s.require("three efficient trades", r.plans.size() == 3);
  const auto a = r.best().value();
  s.check("two wrong reports", a.score.failure - .0225, 1e-14);
  s.check("spend", a.score.mean_spend - 2, 1e-14);
  s.require("path budget", a.score.peak_spend == 2);
  s.require("first decision is shared", a.rule->action == 1);
  s.require("listen twice", a.rule->after[0]->action == 1 && a.rule->after[1]->action == 1);
  s.require("agree on left", a.rule->after[0]->after[0]->action == 2);
  s.require("agree on right", a.rule->after[1]->after[1]->action == 1);
  s.require("conflicting readings", a.rule->after[0]->after[1]->action == 0 && a.rule->after[1]->after[0]->action == 0);
  // A fully contingent optimum can open after one pair of confirming
  // reports. Its conditional risk there exceeds the unconditional cap.
  const auto b = r.best(.012).value();
  s.check("one side protected", b.score.failure - .01125, 1e-14);
  // The second reading is needed on just one first-signal branch.
  s.check("selective second report", b.score.mean_spend - 1.5, 1e-14);
  s.check("cross-history risk allocation", b.score.mean + .9875, 1e-12);
  auto rounded = std::nextafter(b.score.worst_failure, 0.);
  s.check("roundoff at a binding cap", r.best(rounded)->score.risk - b.score.risk, 0);
  s.check("strict cap opt-in", r.best(rounded, 0)->score.risk, 0);
  s.require("invalid tolerance", rejected([&] { r.best(.1, -.1); }));
  s.check("no breach", r.best(0)->score.risk, 0);
  auto constrained = m;
  constrained.budget = 1;
  s.check("budget blocks two tests", solve(constrained).best()->score.risk, 0);
  constrained = m;
  constrained.stages[0].risk = {.1, .5, .4};
  s.require("information under changed filtration", rejected([&] { information(constrained); }));
  s.require("invalid cap", rejected([&] { r.best(-.01); }));
}

void tyche_comparison(Suite& s) {
  // Compare a preposterior decision table with a two-stage policy, both
  // with three states, three acts, one optional noisy observation.
  const Values prior{.3, .2, .5};
  const tyche::decision::Table t{{}, {}, {{5, -6, 2}, {-7, 10, 8}, {8, 0, -3}}};
  const Test test{{"a", "b"}, {{.9, .1}, {.2, .8}, {.3, .7}}};
  const auto tx = tyche::decision::evsi(t, prior, test);
  Stage respond;
  for (auto y : t.u) {
    for (auto& v : y)
      v = -v;
    respond.actions.push_back({"act", 0, 0, 0, y, {}, {}});
  }
  auto observe = hold(3);
  observe.observation = test;
  Model m{prior, {{{hold(3), observe}, {}}, respond}, {}, 0, 0};
  auto r = information(m);
  s.check("Tyche prior", r.blind.score.mean + tx.prior_value, 1e-13);
  s.check("Tyche EVSI", r.value - tx.evsi, 1e-13);
  s.check("Tyche EVPI", r.perfect_value - tyche::decision::evpi(t, prior), 1e-13);
  s.require("signals useful", r.value > .1 && r.value < r.perfect_value);
  m.stages[0].actions[1].loss = Values(3, .1);
  s.check("explicit monitoring charge", information(m).value - tx.evsi + .1, 1e-12);
  m.stages[0].actions[1].loss = Values(3, 99);
  s.require("decline costly test", information(m).adaptive.rule->action == 0);
}

void enumerate(Suite& s) {
  // Exhaust all mappings of three signals to three second-stage actions.
  // The four hidden futures are never legal conditioning variables.
  std::mt19937 rng(721);
  std::uniform_real_distribution<double> u(0, 1);
  for (int trial = 0; trial < 12; ++trial) {
    const Values prior{.15, .25, .25, .35};
    auto observe = hold(4);
    Test test{{"u", "v", "w"}, {}};
    for (int i = 0; i < 4; ++i) {
      const double a = u(rng), b = (1 - a) * u(rng);
      test.likelihood.push_back({a, b, 1 - a - b});
      observe.loss[i] = u(rng);
    }
    observe.observation = test;
    Stage respond;
    for (int j = 0; j < 3; ++j) {
      auto action = hold(4);
      for (std::size_t i = 0; i < 4; ++i) {
        action.loss[i] = 5 * u(rng) + (j == 0 ? 3 : 0);
        action.breach.push_back(j != 0 && u(rng) < .5);
      }
      respond.actions.push_back(action);
    }
    const Model m{prior, {{{observe}, {}}, respond}, {}, 0, 0};
    const auto r = solve(m);
    for (double cap : {0., .2, .4, .6, 1.}) {
      double best = INFINITY;
      for (int option = 0; option < 27; ++option) {
        int code = option;
        double failure = 0, cost = 0;
        for (std::size_t y = 0; y < 3; ++y) {
          const auto& act = respond.actions[code % 3];
          code /= 3;
          for (std::size_t i = 0; i < 4; ++i) {
            const double p = prior[i] * test.likelihood[i][y];
            failure += p * act.breach[i];
            cost += p * (observe.loss[i] + act.loss[i]);
          }
        }
        if (failure <= cap * (1 + 1e-14)) best = std::min(best, cost);
      }
      s.check("exhaustive policy", r.best(cap).value().score.risk - best, 2e-12);
    }
  }
}

void validation(Suite& s) {
  auto m = tiger();
  s.require("no stages", rejected([] { solve({{1}, {}, {}, 0, 0}); }));
  s.require("zero limit", rejected([&] { solve(m, {0, 1, 1}); }));
  s.require("node cap", rejected<std::length_error>([&] { solve(m, {1, 100, 10}); }));
  s.require("combination cap", rejected<std::length_error>([&] { solve(m, {100, 1, 10}); }));
  s.require("frontier cap", rejected<std::length_error>([&] { solve(m, {100, 100, 1}); }));
  m.stages[0].actions[0].loss[0] = NAN;
  s.require("nonfinite loss", rejected([&] { solve(m); }));
  m = tiger();
  m.stages[0].actions[0].breach = {true};
  s.require("breach shape", rejected([&] { solve(m); }));
  m = tiger();
  m.initial_mode = 1;
  s.require("infeasible mode", solve(m).plans.empty());
  s.require("no information benchmark", rejected([&] { information(m); }));
  m = tiger();
  for (auto& a : m.stages[2].actions)
    a.breach = {true, true};
  s.require("no feasible service guarantee", !solve(m).best(.8));
  // With two independent very rare false readings, an otherwise
  // reasonable rule can have a positive risk too small to represent.
  auto observe = hold(1);
  observe.observation = {{"rare", "usual"}, {{1e-200, 1}}};
  auto unsafe = hold(1);
  unsafe.breach = {true};
  unsafe.loss = {-1};
  const Model tiny{{1}, {{{observe}, {}}, {{observe}, {}}, {{hold(1), unsafe}, {}}}, {}, 0, 0};
  s.require("no spurious zero risk", rejected<std::overflow_error>([&] { solve(tiny); }));
}
} // namespace
int main() {
  Suite s;
  signal_value(s);
  tyche_comparison(s);
  enumerate(s);
  validation(s);
  return s.done();
}
