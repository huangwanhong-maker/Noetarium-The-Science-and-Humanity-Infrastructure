#include "common.hpp"

int main() {
  Suite s;
  for (unsigned i = 0; i <= 8; ++i)
    for (unsigned j = 0; j <= 8; ++j) {
      const double a = i / 8., b = j / 8.;
      auto m = sample({a, b});
      auto joint = bounds(m, m.event(3));
      auto lo = std::max(0., a + b - 1), hi = std::min(a, b);
      near(s, "Frechet lower", joint.lower.value, lo);
      near(s, "Frechet upper", joint.upper.value, hi);
      s.require("attaining distributions", m.accepts(joint.lower.mass) && m.accepts(joint.upper.mass));
      near(s, "exclusive event at lower", mean(joint.lower.mass, m.event(1, 2)), a - lo);
      s.require("independence feasible", m.accepts(independent({a, b})));
      if (j > 0) {
        auto c = conditional(m, m.event(1), m.event(2));
        near(s, "conditional low", c.lower.value, lo / b);
        near(s, "conditional high", c.upper.value, hi / b);
      }
    }
  auto m = sample({.4, .3});
  m.observe(m.event(3), .1, .2);
  auto b = bounds(m, m.event(0, 3));
  near(s, "neither low", b.lower.value, .4);
  near(s, "neither high", b.upper.value, .5);
  auto cond = conditional(m, m.event(1), m.event(0, 2));
  near(s, "conditional complement", cond.lower.value, .2 / .7);
  near(s, "conditional complement high", cond.upper.value, .3 / .7);
  m.observe(m.event(3), .25);
  rejects<std::domain_error>(s, "inconsistent reports", [&] { bounds(m, m.event(1)); });
  auto p = sample({.4, 0.});
  rejects<std::domain_error>(s, "conditioning impossible", [&] { conditional(p, p.event(1), p.event(2)); });
  Laws u(2);
  u.observe(Values{0, -.5, 0, .5}, 0.);
  auto v = conditional(u, u.event(2), u.event(1));
  near(s, "possible but not required", v.lower.value, .5);
  near(s, "invariant composition", v.upper.value, .5);
  near(s, "conditioning mass can vanish", bounds(u, u.event(1)).lower.value, 0.);
  rejects(s, "zero dimensions", [] { Laws none(0); });
  rejects(s, "dense table ceiling", [] { Laws large(31); });
  rejects(s, "contradictory masks", [&] { u.event(1, 1); });
  rejects(s, "unknown bit", [&] { u.event(4); });
  rejects(s, "nonfinite rates", [&] { u.observe(u.event(1), nan_value); });
  rejects(s, "reversed bounds", [&] { u.observe(u.event(1), .7, .3); });
  rejects(s, "mismatched shape", [&] { u.observe({1, 0}, .3); });
  rejects(s, "nonfinite objective", [&] { bounds(u, {nan_value, 0, 0, 0}); });
  rejects(s, "nonnumeric event", [&] { conditional(u, u.event(1), {0, 1, .5, 1}); });
  rejects(s, "invalid tolerance", [&] { u.accepts({}, -1); });
  rejects(s, "negative marginal", [] { independent({.2, -1.}); });
  rejects(s, "unaligned contrast", [] { contrast({0}, {1, 0}); });
  s.require("invalid entries", !u.accepts({0, 0, nan_value, 1}) && !u.accepts({-.25, 0, 0, 1.25}));
  return s.done();
}
