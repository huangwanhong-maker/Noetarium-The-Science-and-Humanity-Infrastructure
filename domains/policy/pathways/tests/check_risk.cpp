#include "common.hpp"
#include <policy/robustness/uncertainty.hpp>

#include <random>

namespace {
void examples(Suite& s) {
  const Values p{.25, .5, .25}, loss{-1, 4, 10};
  const auto c = conditional(p, loss, {.1, .4, .5});
  s.check("mass moved", c.adverse.at(2) - .35, 1e-14);
  s.check("lowest reduced", c.adverse[0] - .15, 1e-14);
  s.check("split quantile", c.tail[1] - .125, 1e-14);
  s.check("highest tail", c.tail[2] - .875, 1e-14);
  s.check("mixed loss", c.value - .5 * (5.35 + 9.25), 1e-14);
  s.check("all mass", conditional(p, loss, {1, 1, .5}).value - 10, 1e-14);
  s.check("tiny fraction", conditional(p, loss, {0, 1e-12, 1}).value - 10, 1e-14);
  s.check("fixed expectation", conditional(p, loss).value - 4.25, 1e-14);
  s.check("zero support excluded", conditional(Values{.5, .5, 0}, loss, {1, .01, 1}).value - 4, 0);
  s.check("constant", conditional(p, Values(3, -3), {.2, .7, .3}).value + 3, 1e-14);
  const Values rare{1e-20, 1}, extreme{-1e22, 1};
  s.check("full tail keeps rare losses", conditional(rare, extreme, {0, 1, 1}).value + 99, 1e-12);
  s.check("tiny TV shift", conditional(rare, extreme, {5e-21}).value + 49, 1e-12);
  s.check("radius one reaches worst outcome", conditional(rare, extreme, {1}).value - 1, 0);
  for (auto option : std::array{Risk{-.1, 1, 0}, Risk{0, 0, 0}, Risk{0, .1, 2}, Risk{NAN, 1, 1}})
    s.require("invalid risk", rejected([&] { conditional(p, loss, option); }));
  s.require("invalid masses", rejected([&] { conditional(Values{.1, .1, .1}, loss); }));
  s.require("missing branch", rejected([&] { conditional(Values{1}, loss); }));
  s.require("no outcomes", rejected([] { conditional({}, {}); }));
  s.require("invalid loss", rejected([] { conditional(Values{1}, Values{INFINITY}); }));
}

void independent(Suite& s) {
  // Compare the O(n log n) greedy law with separate LPs for the tail
  // and for expectation. Each optimum must be attained by the same law.
  namespace robust = policy::robustness;
  std::mt19937 rng(44204);
  std::uniform_real_distribution<double> u(0, 1);
  for (int trial = 0; trial < 14; ++trial) {
    Values p(2 + trial % 7), x(p.size());
    for (auto& v : p)
      v = .01 + u(rng);
    const double sum = total(p);
    for (auto& v : p)
      v /= sum;
    for (auto& v : x)
      v = u(rng) * 30 - 11;
    const Risk r{u(rng) * .5, .1 + .9 * u(rng), u(rng)};
    const auto result = conditional(p, x, r);
    robust::Weights w(p.size());
    w.variation = robust::Variation{p, r.radius};
    const auto mean = robust::attainable(w, x).upper.value;
    const auto tail = robust::worst_tail(w, x, r.fraction).mean;
    s.check("LP robust mixed", result.value - std::lerp(mean, tail, r.mix), 1e-8);
    s.check("LP mean", std::inner_product(x.begin(), x.end(), result.adverse.begin(), 0.) - mean, 1e-8);
    s.check("LP expected shortfall", std::inner_product(x.begin(), x.end(), result.tail.begin(), 0.) - tail, 1e-8);
    s.check("unit effective law", total(result.weights) - 1, 1e-13);
    double tv = 0, violation = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
      tv += std::abs(p[i] - result.adverse[i]) / 2;
      violation = std::max(violation, r.fraction * result.tail[i] - result.adverse[i]);
    }
    s.require("TV witness feasible", tv <= r.radius + 1e-12 && violation <= 1e-12);
  }
}

void observations(Suite& s) {
  const Test t{{"missing", "low", "high"}, {{0, .8, .2}, {0, .3, .7}}};
  const Values p{.4, .6};
  auto r = readings(p, t);
  s.require("positive branches indexed", r.size() == 2 && r[0].signal == 1 && r[1].signal == 2);
  s.check("predictive law", r[0].probability - .5, 1e-14);
  s.check("low posterior", r[0].posterior[0] - .64, 1e-14);
  s.check("high posterior", r[1].posterior[0] - .16, 1e-14);
  s.check("Bayes martingale", r[0].probability * r[0].posterior[1] + r[1].probability * r[1].posterior[1] - .6, 1e-14);
  s.require("uninformative", readings(p, {}).front().posterior == p);
  s.require("wrong rows", rejected([&] { readings(Values{1}, t); }));
  s.require("missing names", rejected([&] { readings(p, Test{{}, {{1}, {1}}}); }));
  s.require("repeated signals", rejected([&] { readings(p, Test{{"x", "x"}, {{0, 1}, {1, 0}}}); }));
  s.require("bad signal", rejected([&] { readings(p, Test{{"x"}, {{1}, {.8}}}); }));
}
} // namespace
int main() {
  Suite s;
  examples(s);
  independent(s);
  observations(s);
  return s.done();
}
