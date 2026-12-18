#include "common.hpp"

namespace {
void groups(Suite& s) {
  const Stratum group{{{1, .3}, {1, .1}, {3, .2}}, {{4, .3}, {5, .5}}};
  Study unrestricted({group});
  close(s, "Frechet lower", unrestricted.common().lower, .4);
  close(s, "Frechet upper", unrestricted.common().upper, .6);
  close(s, "selection ignores weight units", Study({{group.control, group.offer, 27}}).common().lower, .4);
  close(s, "minimum preserved with arbitrary ordering", mean(unrestricted).lower.value, 2.25);
  auto capped = group;
  capped.caps.lost = .07;
  close(s, "control only cap", Study({capped}).common().lower, .53);
  capped.caps.added = .25;
  close(s, "offer only cap", Study({capped}).common().lower, .55);
  capped.caps.added = .19;
  rejects<std::domain_error>(s, "impossible switching cap", [&] { Study v({capped}); });
  auto down = group;
  std::swap(down.control, down.offer);
  down.caps.added = 0;
  close(s, "negative monotonicity", Study({down}).common().lower, .6);
  capped = group;
  capped.caps.lost = 0;
  auto reversed = mean(Study({down}));
  auto classical = mean(Study({capped}));
  close(s, "reverse lower", reversed.lower.value, -classical.upper.value);
  close(s, "reverse upper", reversed.upper.value, -classical.lower.value);
  const auto global = Study({group}, {.45, .5});
  close(s, "aggregate floor", global.common().lower, .45);
  close(s, "aggregate ceiling", global.common().upper, .5);
  rejects<std::domain_error>(s, "contradictory floor", [&] { Study v({group}, {.61, .8}); });
  const Study no_target({Stratum{{}, {{1, .6}}}});
  close(s, "empty selected control", no_target.common().upper, 0.);
  rejects<std::domain_error>(s, "undefined effect", [&] { mean(no_target); });
  const Study possible({Stratum{{{-2, .3}}, {{3, .5}}}});
  close(s, "possible empty target", possible.common().lower, 0.);
  close(s, "positive mass still possible", mean(possible).lower.value, 5.);
  s.require("endpoint uses positive common mass", mean(possible).lower.fraction > 0);
}

void pooling(Suite& s) {
  // Common masses lie in [.2,.6] and [.4,.7]. Effects differ.
  const Stratum a{{{0, .6}}, {{1, .6}}}, b{{{0, .7}}, {{5, .7}}};
  const Study study({a, b});
  const auto y = mean(study);
  close(s, "small gains get more weight at lower endpoint", y.lower.value, 2.6);
  close(s, "larger gains get more weight at upper endpoint", y.upper.value, 3.7 / .9);
  close(s, "lower endpoint mix A", y.lower.local[0], .6);
  close(s, "lower endpoint mix B", y.lower.local[1], .4);
  close(s, "upper endpoint mix A", y.upper.local[0], .2);
  close(s, "upper endpoint mix B", y.upper.local[1], .7);
  close(s, "allocation reaches denominator", selected(study, y.upper), y.upper.fraction);
  const Study floor({a, b}, {.575, 1});
  const auto tight = mean(floor);
  close(s, "interior aggregate floor min", tight.lower.value, (.6 + 5 * .55) / 1.15);
  close(s, "interior aggregate floor max", tight.upper.value, (.45 + 5 * .7) / 1.15);
  close(s, "floor witness", tight.upper.fraction, .575);
  const auto ceiling = mean(Study({a, b}, {.3, .37}));
  close(s, "ceiling interior min", ceiling.lower.value, (.34 + 5 * .4) / .74);
  close(s, "ceiling interior max", ceiling.upper.value, (.2 + 5 * .54) / .74);
  auto weighted = a;
  weighted.weight = 3;
  const auto large = mean(Study({weighted, b}));
  close(s, "externally standardized lower", large.lower.value, (3 * .6 + 5 * .4) / (3 * .6 + .4));
  close(s, "externally standardized upper", large.upper.value, (3 * .2 + 5 * .7) / (3 * .2 + .7));
  const Stratum c{{{0, .6}}, {{20, .2}, {0, .4}}}, d{{{0, .4}}, {{5, .4}}, 1, {0, 0}};
  const auto interior = mean(Study({c, d}));
  close(s, "optimum at nontrivial kink", interior.lower.local[0], .4);
  close(s, "lower at kink", interior.lower.value, 2.5);
  const auto ties = mean(Study({a, a}, {.54, .54}));
  close(s, "tied marginal pieces", ties.lower.value, 1);
  close(s, "exact aggregate overlap", ties.upper.fraction, .54);
}

void invalid(Suite& s) {
  rejects(s, "empty study", [] { Study v(std::vector<Stratum>{}); });
  rejects(s, "mass over one", [] { Study v({Stratum{{{1, .7}, {3, .4}}, {{2, 1}}}}); });
  rejects(s, "negative atom weight", [] { Study v({Stratum{{{1, -.2}}, {{2, 1}}}}); });
  rejects(s, "infinite selected outcome", [] { Study v({Stratum{{{INFINITY, 1}}, {{2, 1}}}}); });
  rejects(s, "missing population weight", [] { Study v({Stratum{{{1, .5}}, {{2, 1}}, 0}}); });
  rejects(s, "invalid caps", [] { Study v({Stratum{{{1, .5}}, {{2, 1}}, 1, {NAN, 1}}}); });
  rejects(s, "reversed overlap", [] { Study v({Stratum{{{1, .5}}, {{2, 1}}}}, {.8, .7}); });
  rejects(s, "missing observations", [] { Study::plugin({}); });
  rejects(s, "empty assigned arm", [] { Study::plugin({{{0, {}}, {1, {1}}}}); });
  rejects(s, "selected exceed assignments", [] { Study::plugin({{{1, {0, 1}}, {2, {3}}}}); });
  rejects(s, "unknown nonselected outcome supplied as NA", [] { Study::plugin({{{1, {NAN}}, {2, {3}}}}); });
}
} // namespace
int main() {
  Suite s;
  groups(s);
  pooling(s);
  invalid(s);
  return s.done();
}
