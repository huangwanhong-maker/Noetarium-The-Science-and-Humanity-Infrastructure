#include "common.hpp"

#include <array>
#include <random>

namespace {
using Ends = std::array<double, 2>;
struct Outcomes {
  Ends loss{}, first{}, second{};
};
double high(Ends values) { return std::max(values[0], values[1]); }

// The marginals of two binary hazards are both one half. Fixing their
// co-occurrence to x gives joint law (x, .5-x, .5-x, x), x in [1/8,3/8].
// The extremes of this segment maximize every expected outcome.
constexpr double laws[2][4] = {{.125, .375, .375, .125}, {.375, .125, .125, .375}};

Problem draw(std::mt19937& rng) {
  pa::Test t{{"quiet", "unclear", "warning"}, {}};
  for (int i = 0; i < 4; ++i) {
    const auto a = 1 + rng() % 5;
    const auto b = 1 + rng() % (7 - a);
    t.likelihood.push_back({a * .125, b * .125, (8 - a - b) * .125});
  }
  Guard g{"first", .35, {{}}, Accumulation::any};
  Guard h{"second", .4, {{}}, Accumulation::any};
  pa::Stage choices;
  for (int a = 0; a < 3; ++a) {
    auto& x = g.values[0].emplace_back();
    auto& y = h.values[0].emplace_back();
    Values loss;
    for (int i = 0; i < 4; ++i) {
      loss.push_back(double(rng() % 33) - 16.);
      x.push_back(a && rng() % 2);
      y.push_back(a && rng() % 2);
    }
    choices.actions.push_back(act(loss));
  }
  Laws priors(4);
  priors.constraints = {{{1, 1, 0, 0}, .5, .5}, {{1, 0, 1, 0}, .5, .5}, {{0, 0, 0, 1}, .125, .375}};
  return announce({pa::Model{Values(4, .25), {choices}, {}}, priors, {g, h}}, t);
}

std::vector<Outcomes> enumerate(const Problem& p) {
  const auto& L = p.model.stages[0].actions[0].observation.likelihood;
  std::vector<Outcomes> all;
  for (int i = 0; i < 27; ++i) {
    const int acts[] = {i % 3, (i / 3) % 3, i / 9};
    auto& result = all.emplace_back();
    for (int q = 0; q < 2; ++q)
      for (int s = 0; s < 4; ++s)
        for (int y = 0; y < 3; ++y) {
          const auto w = laws[q][s] * L[s][y];
          const auto a = acts[y];
          result.loss[q] += w * p.model.stages[1].actions[a].loss[s];
          result.first[q] += w * p.guards[0].values[1][a][s];
          result.second[q] += w * p.guards[1].values[1][a][s];
        }
  }
  return all;
}

// Two adverse laws and no guards. The unconstrained minimax point
// is either a pure rule or on a segment crossing the equal-loss line.
double pairwise(const std::vector<Outcomes>& all) {
  double best = INFINITY;
  for (auto a : all) {
    best = std::min(best, high(a.loss));
    const auto d = a.loss[0] - a.loss[1];
    for (auto b : all) {
      const auto e = b.loss[0] - b.loss[1];
      if (!(d < 0 && e > 0)) continue;
      const double fraction = e / (e - d);
      const double value = fraction * a.loss[0] + (1 - fraction) * b.loss[0];
      best = std::min(best, value);
    }
  }
  return best;
}
void compare(Suite& s) {
  std::mt19937 rng(781935);
  std::size_t mixed = 0, branched = 0;
  for (int trial = 0; trial < 42; ++trial) {
    auto p = draw(rng);
    const auto all = enumerate(p);
    double pure = INFINITY, guarded = INFINITY;
    for (const auto& a : all) {
      pure = std::min(pure, high(a.loss));
      if (high(a.first) <= p.guards[0].cap && high(a.second) <= p.guards[1].cap) guarded = std::min(guarded, high(a.loss));
    }
    const auto r = solve(p);
    branched += r.branches > 1;
    s.check("robust service-constrained value", score(r) - guarded, 1.e-7);
    s.check("deterministic branch bounds", r.lower_bound - guarded, 1.e-7);
    s.require("all service guards", r.best->audit.satisfies(p.guards, 1.e-9));
    s.require("LP bounds the discrete optimum", r.relaxation->audit.loss.adverse.value <= guarded + 1.e-7);
    s.require("replayed relaxation feasible", r.relaxation->audit.satisfies(p.guards, 1.e-9));
    p.guards.clear();
    const auto free = solve(p);
    const auto expected = pairwise(all);
    s.check("unrestricted pure objective", score(free) - pure, 1.e-7);
    s.check("two-law convex hull", free.relaxation->audit.loss.adverse.value - expected, 1.e-7);
    if (expected < pure - 1.e-7) ++mixed;
  }
  s.require("strict advantage of lotteries represented", mixed > 0);
  s.require("integrality handled by branching", branched > 0);
}
} // namespace
int main() {
  Suite s;
  compare(s);
  return s.done();
}
