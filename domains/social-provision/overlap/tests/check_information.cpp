#include "common.hpp"
#include <social_provision/overlap/information.hpp>

int main() {
  Suite s;
  auto u = sample({.4, .5});
  auto y = u.event(3);
  for (double err : {0., .005, .05, .12, .15, .2, .3, .5}) {
    auto q = diameter(u, y, {{u.event(1, 2), err}});
    near(s, "overlap up to twice error", q.width, std::min(.4, 2 * err));
    s.require("witnesses feasible", u.accepts(q.first) && u.accepts(q.second));
    auto middle = q.common_reading.front();
    Laws w = u;
    w.observe(u.event(1, 2), std::max(0., middle - err), std::min(1., middle + err));
    near(s, "sharp residual width", bounds(w, y).width(), q.width);
  }
  near(s, "empty design", diameter(u, y, {}).width, .4);
  near(s, "duplicate reports", diameter(u, y, {{u.event(1)}, {u.event(1)}}).width, .4);
  near(s, "signed objective", diameter(u, {1, -1, -1, 1}, {}).width, 1.6);
  Laws t(2);
  auto target = Values{0, .5, .5, 1};
  std::vector<Measurement> menu = {{t.event(1)}, {t.event(2)}, {target, .1}};
  auto empty = design(t, target, menu, {2, 2, 3}, 1);
  near(s, "cost ceiling binds", empty.unresolved.width, 1.);
  auto one = design(t, target, menu, {2, 2, 3}, 3);
  near(s, "noisy composite", one.unresolved.width, .2);
  s.require("best feasible survey", one.cost == 3 && one.chosen == std::vector<std::size_t>{2} && one.evaluated == 4);
  auto two = design(t, target, menu, {2, 2, 3}, 4);
  near(s, "combined exact marginals", two.unresolved.width, 0.);
  s.require("both items", two.chosen == std::vector<std::size_t>{0, 1} && two.evaluated == 5);
  auto tie = design(t, target, {{target}, {target}}, {5, 1}, 5);
  s.require("lower cost tie", tie.chosen == std::vector<std::size_t>{1});
  std::vector<Measurement> many(40, {y});
  s.require("prune expensive subsets", design(t, y, many, std::vector<unsigned>(40, ~0u), ~0u).evaluated == 41);
  rejects(s, "cost missing", [&] { design(u, y, menu, {1}, 1); });
  rejects(s, "unpriced question", [&] { design(u, y, menu, {0, 1, 2}, 2); });
  rejects(s, "unknown score length", [&] { diameter(u, y, {{{1, 0}}}); });
  rejects(s, "invalid error", [&] { diameter(u, y, {{y, nan_value}}); });
  return s.done();
}
