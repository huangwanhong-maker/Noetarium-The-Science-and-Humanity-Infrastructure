#include "common.hpp"
#include <policy/pathways/capacity.hpp>

namespace {
Infrastructure example() {
  // A first period survey can discriminate the two pressure trajectories.
  // Subsequent expansion is irreversible. A moderate rise is still served
  // by the initial level.
  return {{.6, .4},
          {{10, 0, 0}, {30, 4, 7}},
          {{{0, 8}, 1, 0, 1, false, Monitor{4, 1, 1, 1, 1}, {}}, {{5, 25}, 1, 0, 1, false, {}, {}}},
          5,
          {}};
}
void baseline(Suite& s) {
  auto project = example();
  const auto model = capacity_model(project);
  const auto info = information(model);
  s.check("blind holds", info.blind.score.mean - 6, 1e-13);
  s.check("observing", info.adaptive.score.mean - 3.8, 1e-13);
  s.check("free oracle", info.perfect_loss - 2.8, 1e-13);
  s.check("net information", info.value - 2.2, 1e-13);
  s.check("perfect value", info.perfect_value - 3.2, 1e-13);
  s.check("mean resources", info.adaptive.score.mean_spend - 2.6, 1e-13);
  s.require("peak resources", info.adaptive.score.peak_spend == 5);
  const auto report = audit(model, info.adaptive.rule);
  s.check("no failure", report.score.failure, 0);
  s.require("observe then act", report.visits.size() == 3 && report.visits[0].action == 1 &&
                                    report.visits[1].action == 0 && report.visits[2].action == 1 &&
                                    report.visits[2].available == 4);
  s.require("no downgrade", model.stages[1].actions.size() == 3 && model.stages[1].actions[2].from == 1 &&
                                model.stages[1].actions[2].to == 1);
  project.budget = 4;
  auto search = solve(capacity_model(project));
  s.check("cannot pay both", search.best()->score.mean - 6, 1e-13);
  s.check("failure-constrained investment", search.best(.2)->score.mean - 7, 1e-13);
  project.budget = 3;
  s.require("service cap infeasible", !solve(capacity_model(project)).best(.3));
  project = example();
  project.periods[1].delayed = true;
  search = solve(capacity_model(project));
  s.check("too late to react", search.best()->score.mean - 6, 1e-13);
  s.require("install before exposure", search.best(.2)->rule->action == 2);
  project = example();
  project.periods[1].discount = .5;
  s.check("discounted expenditure", solve(capacity_model(project)).best()->score.mean - 2.4, 1e-13);
  project.periods[0].monitor->specificity = .5;
  project.periods[0].monitor->sensitivity = .5;
  s.check("uninformative test declined", information(capacity_model(project)).value, 1e-13);
}
void irreversible(Suite& s) {
  auto p = example();
  p.periods[0].monitor.reset();
  p.periods[1].pressure = {50, 50};
  p.levels.push_back({50, 3, 2});
  p.budget = 7;
  auto m = capacity_model(p);
  auto r = solve(m);
  s.require("required staging", r.best()->rule->action == 1 && r.best()->rule->after[0]->action == 3);
  s.check("both expansions", r.best()->score.mean - 9, 1e-13);
  s.require("wrong mode", rejected([&] { audit(m, choose(1, {choose(0)})); }));
  p.periods[1].delayed = true;
  s.require("lead time makes objective impossible", !solve(capacity_model(p)).best(.99));
  p.budget = 6;
  p.periods[1].delayed = false;
  s.require("missing capital", !solve(capacity_model(p)).best(.99));
  p.periods[1].failure_margin = 20;
  s.check("pressure equals margin", solve(capacity_model(p)).best()->score.failure, 0);
}
void invalid(Suite& s) {
  auto test = [](auto change) {
    auto x = example();
    change(x);
    return rejected([&] { capacity_model(x); });
  };
  s.require("bad level order", test([](auto& p) { p.levels[1].allowance = 7; }));
  s.require("initial investment", test([](auto& p) { p.levels[0].cost = 1; }));
  s.require("negative upgrade", test([](auto& p) { p.levels[1].cost = -1; }));
  s.require("bad pressure", test([](auto& p) { p.periods[0].pressure[0] = NAN; }));
  s.require("unknown pressure", test([](auto& p) { p.periods[1].pressure.clear(); }));
  s.require("negative margin", test([](auto& p) { p.periods[0].failure_margin = -1; }));
  s.require("negative discount", test([](auto& p) { p.periods[1].discount = -1; }));
  s.require("invalid sensitivity", test([](auto& p) { p.periods[0].monitor->sensitivity = -1; }));
  s.require("late monitor", test([](auto& p) { p.periods[1].monitor = p.periods[0].monitor; }));
  auto x = example();
  x.levels[1].spend = std::numeric_limits<Units>::max();
  s.require("charge overflow", rejected<std::overflow_error>([&] { capacity_model(x); }));
}
} // namespace
int main() {
  Suite s;
  baseline(s);
  irreversible(s);
  invalid(s);
  return s.done();
}
