#include "common.hpp"
#include <social_provision/overlap/regret.hpp>

int main() {
  Suite s;
  auto u = sample({.5, .5});
  Values together = u.event(3), apart = u.event(2, 1);
  std::vector<Values> choices{together, apart, Values(4, 0)};
  auto p = minimax(u, choices);
  near(s, "half overlap", p.probabilities[0], .5);
  near(s, "half opposite", p.probabilities[1], .5);
  near(s, "dominated action absent", p.probabilities[2], 0.);
  near(s, "optimal mixed", p.lower, .25);
  near(s, "sharp regret", p.worst.value, .25);
  near(s, "single choice", regret(u, choices, {1, 0, 0}).value, .5);
  auto r = minimax(u, {together, together});
  near(s, "identical score regret", r.worst.value, 0.);
  Laws binary(1);
  const std::vector<Values> equal{{.9, .9}, {.9, .9}};
  for (double e : {-9e-10, 9e-10}) {
    const Values rounded{.5, .5 + e};
    auto same = regret(binary, equal, rounded);
    s.check("rounded probabilities preserve zero regret", std::abs(same.value), 1e-15);
    auto mixed = regret(binary, {{0, 0}, {1, 1}}, rounded);
    s.check("normalize within input tolerance", std::abs(mixed.value - .5 / (1 + e)), 1e-15);
  }
  rejects(s, "rounding tolerance exceeded", [&] { regret(binary, equal, {.5, .500000002}); });
  auto a = sample({.3, .4});
  auto plan = minimax(a, {together, apart});
  // At p11=0 the cost of choosing overlap is .4. At .3 the reverse gap is .2.
  near(s, "asymmetric indifference", plan.probabilities[0], 1. / 3.);
  near(s, "asymmetric value", plan.lower, .4 / 3);
  a.observe(a.event(3), .27, .29);
  near(s, "uniformly better", minimax(a, {together, apart}).probabilities[0], 1.);
  for (unsigned k = 2; k <= 8; ++k) {
    Laws m(3);
    std::vector<Values> v;
    for (unsigned j = 0; j < k; ++j)
      v.push_back(m.event(j, 7 ^ j));
    auto x = minimax(m, v);
    for (double z : x.probabilities)
      near(s, "symmetry", z, 1. / k);
    near(s, "omitted pattern leaves no gap", x.lower, 1 - 1. / k);
    s.require("regret mass", m.accepts(x.worst.mass));
  }
  rejects(s, "empty menu", [&] { minimax(u, {}); });
  rejects(s, "negative score", [&] { minimax(u, {contrast(together, apart)}); });
  rejects(s, "negative lottery", [&] { regret(u, choices, {1, .1, -.1}); });
  rejects(s, "invalid lottery", [&] { regret(u, choices, {0, 0, .3}); });
  rejects(s, "invalid gap", [&] { minimax(u, choices, nan_value); });
  rejects<std::runtime_error>(s, "no unresolved return", [&] { minimax(u, choices, 1e-7, 1); });
  return s.done();
}
