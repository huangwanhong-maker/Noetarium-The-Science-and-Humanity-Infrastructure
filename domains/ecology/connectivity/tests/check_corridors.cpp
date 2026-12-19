#include "passage_checks.hpp"
#include <ecology/connectivity/corridors.hpp>

namespace {
void touches(Suite& s) {
  auto p = loop();
  auto success = passage(p, 0).value();
  near(s, "repeat visits do not multiply contact", *contact(p, 0, std::array<std::size_t, 1>{0}), 1);
  s.require("origin revisited", success.visits[0] > 1);
  near(s, "goal contact", *contact(p, 0, std::array<std::size_t, 1>{1}), 1);
  near(s, "empty set", *contact(p, 0, {}), 0);
  p.start = {.5, .5};
  const double reached = 1 - std::pow(.6, 4);
  near(s, "blocked origins removed from mass", *contact(p, 0, std::array<std::size_t, 2>{0, 0}), reached / (1 + reached));
  p.deadline = 0;
  near(s, "blocked initial success", *contact(p, 0, std::array<std::size_t, 1>{1}), 1);
  p.start = {1, 0};
  s.require("no arrival for conditioning", !contact(p, 0, {}));
  reject(s, "unknown contact", [&] { contact(p, 0, std::array<std::size_t, 1>{2}); });
  Passage split{{1, 0, 0}, {1, 2}, {{0, 1, .45, 1}, {0, 2, .55, 1}}, 1};
  near(s, "do not redirect blocked moves", *contact(split, .5, std::array<std::size_t, 1>{1}), .45);
}

Crossing chain(double a, double b) { return {{{1, 0, 0}, {2}, {{0, 1, 1, a}, {1, 2, 1, b}}, 2}, 1}; }
void choice(Suite& s) {
  const auto x = chain(10, 3), y = chain(1, 3);
  std::vector<Improvement> menu = {{{1}, 1, 1}, {{2}, 1, 1}};
  auto q = compare_corridors({x, y}, menu, 1);
  s.require("budget includes baseline", q.plans.size() == 3 && q.plans[0].spent == 0);
  s.require("floor chooses the uniform gain", q.plans[q.robust].mask == 2);
  s.require("regret chooses large first-scenario gain", q.plans[q.minimax].mask == 1);
  near(s, "worst shortfall", q.plans[q.minimax].regret, 2);
  near(s, "uniform floor", q.plans[q.robust].floor, 3);
  near(s, "maximum feasible in first scenario", q.best_gain[0], 10);
  near(s, "maximum feasible in second scenario", q.best_gain[1], 3);
  q = compare_corridors({x, y}, menu, 2);
  s.require("both policies when budget suffices", q.plans[q.minimax].mask == 3 && q.minimax == q.robust);
  near(s, "combined gain", q.plans[q.minimax].gain[0], 13);
  near(s, "third site improves both paths", q.plans[q.minimax].gain[1], 4);
  auto none = compare_corridors({x, y}, menu, 0);
  s.require("empty action if too expensive", none.plans.size() == 1 && none.plans[0].mask == 0);
  auto tie = compare_corridors({chain(2, 2)}, {{{1}, 1, 2}, {{2}, 1, 1}}, 2);
  s.require("cost tiebreak", tie.plans[tie.robust].mask == 2 && tie.robust == tie.minimax);
  auto all = compare_corridors({chain(0, 0)}, menu, 2);
  s.require("no gain no spending", all.robust == 0 && all.minimax == 0);
}

void repeated(Suite& s) {
  auto p = loop();
  // Entry discount acts on every self-loop, not just the first encounter.
  for (double beta : {0., .1, .7, 2.})
    for (double relief : {.2, .7, 1.}) {
      auto q = compare_corridors({{p, beta}}, {{{0}, relief, 1}}, 1);
      auto raw = [&](double cost) {
        double a = .6 * std::exp(-beta * cost);
        return .4 * std::exp(-2 * beta) * (1 + a + a * a + a * a * a);
      };
      near(s, "geometric sum over four arrival times", q.plans[1].gain[0], std::log(raw(1 - relief) / raw(1)));
      const auto x = passage(p, beta).value();
      s.require("first order lower bound by convexity", q.plans[1].gain[0] + 1e-12 >= beta * relief * x.traversals[0]);
    }
}

void bad(Suite& s) {
  auto p = chain(1, 1);
  reject(s, "no scenarios", [] { compare_corridors({}, {}, 1); });
  reject(s, "overlap", [&] { compare_corridors({p}, {{{0, 1}, .3, 1}, {{1, 2}, .2, 1}}, 1); });
  reject(s, "empty treatment", [&] { compare_corridors({p}, {{{}, .2, 1}}, 1); });
  reject(s, "out of range", [&] { compare_corridors({p}, {{{3}, .2, 1}}, 1); });
  reject(s, "bad discount", [&] { compare_corridors({p}, {{{1}, 1.01, 1}}, 1); });
  reject(s, "nonfinite reduction", [&] { compare_corridors({p}, {{{1}, invalid, 1}}, 1); });
  reject(s, "map sizes", [&] { compare_corridors({p, {loop(), 1}}, {}, 1); });
  reject<std::length_error>(s, "too many actions", [&] { compare_corridors({p}, std::vector<Improvement>(21), 1); });
  p.proposal.deadline = 1;
  reject<std::domain_error>(s, "unreachable relative gain", [&] { compare_corridors({p}, {}, 0); });
}
} // namespace
int main() {
  Suite s;
  touches(s);
  choice(s);
  repeated(s);
  bad(s);
  return s.done();
}
