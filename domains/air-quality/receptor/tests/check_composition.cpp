#include "common.hpp"
#include <air_quality/receptor/composition.hpp>
#include <array>
#include <calx/random/stream.hpp>

namespace {
using Record = std::vector<Interval>;

void exact(Suite& s) {
  const Composition variable(r({{.2}, {.6}}), r({{.4}, {.8}}), {{0, 1}, {0, 1}});
  // If the total is 10 and measured marker is 5, x_1 in [2.5,7.5]
  // since .2x+.6(10-x) <= 5 <= .4x+.8(10-x).
  const auto a = variable.support(Record{{5, 5}}, Values{1, 0}, {10, 10}).value();
  s.check("variable composition lower", a.lower.value - 2.5, 1e-12);
  s.check("variable composition upper", a.upper->value - 7.5, 1e-12);
  s.check("joint lower marker attribution", a.lower.assigned(0, 0) - .5, 1e-12);
  s.check("joint upper marker attribution", a.upper->assigned(0, 0) - 3., 1e-12);
  const auto loose = variable.support(Record{{4.5, 5.5}}, Values{3, 0}, {10, 10}).value();
  s.check("uncertainty widens lower", loose.lower.value - 3.75, 1e-12);
  s.check("uncertainty widens upper", loose.upper->value - 26.25, 1e-12);
  s.require("infeasible intervals", !variable.support(Record{{0, 1}}, Values{1, 0}, {10, 10}));
  const auto invisible = variable.support(Record{{}}, Values{0, 1});
  s.require("feasible but unbounded", invisible && !invisible->upper);
  const auto missing = variable.support(Record{{0, 1}}, Values{1, 1});
  s.check("one-sided detection limit", missing->upper->value - 5, 1e-12);

  // The two assigned species exhaust the source. Lower-only information
  // for one and upper-only information for the other share the same mass.
  const Composition closure(r({{.4, .2}}), r({{.8, .6}}), {{1, 1}});
  const auto point = closure.support(Record{{2, 2}, {3, 3}}, Values{1}).value();
  s.check("mass closure lower", point.lower.value - 5, 1e-12);
  s.check("mass closure upper", point.upper->value - 5, 1e-12);
  s.require("closure and upper limits conflict", !closure.support(Record{{0, 2}, {0, 3}}, Values{1}, {5.1, 10}));
  const auto open = closure.support(Record{{2, 2}, {}}, Values{1}).value();
  s.check("unobserved second species lower", open.lower.value - 2.5, 1e-12);
  s.check("unobserved second species upper", open.upper->value - 5, 1e-12);
  const Panel y(r({{2, 3}, {-1, 3}}), r({{1, 2}, {.5, 1}}));
  s.check("exact slack", closure.minimum_slack(y, 0).value, 1e-13);
  s.check("negative observation with zero total", closure.minimum_slack(y, 1, {0, 0}).value - 3, 1e-13);
  const Composition equal(r({{.5, .5}}), r({{.5, .5}}), {{1, 1}});
  const auto slack = equal.minimum_slack(y, 0);
  s.check("Chebyshev center slack", slack.value - 1. / 3, 1e-12);
  s.check("Chebyshev center mass", slack.contributions[0] - 14. / 3, 1e-12);
  const auto unobserved = equal.minimum_slack(Panel(r({{2, NAN}}), r({{.5, 0}}), {true, false}), 0);
  s.check("minimum slack ignores missing cells", unobserved.value, 1e-12);
  s.check("minimum slack missing witness", unobserved.contributions[0] - 4, 1e-12);
}

void property(Suite& s) {
  calx::random::Stream rng(2025, 3, 0, 0);
  bool contains = true;
  double error = 0;
  for (int trial = 0; trial < 120; ++trial) {
    const auto a = rng.uniform(.15, .45), b = rng.uniform(.55, .85);
    const auto mass = rng.uniform(.1, 100.), x = rng.uniform() * mass, y = a * x + b * (mass - x);
    const auto f = r({{a, 1 - a}, {b, 1 - b}});
    auto lo = f, hi = f;
    for (auto& z : lo.a)
      z -= .05;
    for (auto& z : hi.a)
      z += .05;
    const auto range =
        Composition(lo, hi, {{1, 1}, {1, 1}}).support(Record{{y, y}, {mass - y, mass - y}}, Values{1, 0}).value();
    contains &= range.lower.value <= x + 1e-10 && x <= range.upper->value + 1e-10;
    const auto width = .05 * mass / (b - a);
    error = std::max({error, std::abs(range.lower.value - std::max(0., x - width)),
                      std::abs(range.upper->value - std::min(mass, x + width))});
  }
  s.require("120 random profiles contain true source contributions", contains);
  s.check("120 analytical intervals", error, 1e-10);
}

void invalid(Suite& s) {
  const Composition a(r({{.5}}), r({{.5}}), {{0, 1}});
  s.require("missing fractions", refused([] { Composition(r({{.1}}), r({{.2}}), {}); }));
  s.require("reversed profile", refused([] { Composition(r({{.3}}), r({{.2}}), {{0, 1}}); }));
  s.require("excess represented mass", refused([] { Composition(r({{.4, .7}}), r({{.5, .8}}), {{0, 1}}); }));
  s.require("impossible minimum mass", refused([] { Composition(r({{.3}}), r({{.5}}), {{.6, 1}}); }));
  s.require("bad interval", refused([&] { a.support(Record{{3, 2}}, Values{1}); }));
  s.require("bad total", refused([&] { a.support(Record{{3, 3}}, Values{1}, {1, NAN}); }));
  s.require("no tracer", refused([&] { a.support(Record{}, Values{1}); }));
  s.require("wrong target", refused([&] { a.support(Record{{}}, Values{1, 2}); }));
  s.require("wrong sample", refused([&] { a.minimum_slack(Panel(r({{2}}), r({{1}})), 1); }));
}
} // namespace
int main() {
  Suite s;
  exact(s);
  property(s);
  invalid(s);
  return s.done();
}
