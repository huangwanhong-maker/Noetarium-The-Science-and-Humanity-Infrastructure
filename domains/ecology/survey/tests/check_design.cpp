#include "common.hpp"

namespace {
void choices(Suite& s) {
  const Frame a{{{{1., 0.}}}, {{{0., .6}}}};
  const Frame b{{{{.1, 0.}}}, {{{0., .6}}}};
  const Menu menus(2, {{{0}, 0}, {{1}, 1}, {{1, 2}, 2}});
  const auto f = species(2);
  const auto optimistic = allocate({a}, f, menus, 1);
  const auto robust = allocate({a, b}, f, menus, 1);
  s.require("nominal site", optimistic.optimum->plan[0].plots == 1);
  s.require("robust site", robust.optimum->plan[1].plots == 1);
  close(s, "worst nominal", optimistic.optimum->worst, 1.);
  close(s, "robust value", robust.optimum->worst, .6);
  s.require("within budget", robust.within_budget == 3 && robust.feasible == 3);
  const auto repeat = allocate({a, b}, f, menus, 2);
  s.require("revisiting efficient", repeat.optimum->plan[1].visits == 2);
  close(s, "two attempts", repeat.optimum->worst, .84);
  const auto protected_plan = allocate({a, b}, f, menus, 2, {.10, .50});
  s.require("floors", protected_plan.feasible == 1);
  close(s, "both required", protected_plan.optimum->worst, .7);
  close(s, "scenario average", protected_plan.optimum->average, 1.15);
  const auto none = allocate({a, b}, f, menus, 2, {.11, .50});
  s.require("infeasible plan", !none.optimum && none.within_budget == 6);
  const auto weighted = allocate({a, b}, {{{0}, 10}, {{1}, 1}}, menus, 1);
  s.require("weights", weighted.optimum->plan[0].plots == 1);
  const Menu tied{{{{1, 2}, 2}, {{1}, 1}}};
  s.require("cheapest tie", allocate({{{{{1}}}}}, species(1), tied, 2).optimum->cost == 1);
  s.require("empty affordable set", !allocate({{{{{1}}}}}, species(1), tied, 0).optimum);
  const auto free = allocate({a}, f, menus, 0);
  close(s, "no travel", free.optimum->average, 0);
  rejects(s, "empty options", [&] { allocate({a}, f, {{}, menus[1]}, 1); });
  rejects(s, "scenario mismatch", [&] { allocate({a, Frame{{{{1, 0}}}}}, f, menus, 1); });
  rejects(s, "aligned columns", [&] { allocate({a, Frame{{{{1, 0, 0}}}, {{{1, 1, 1}}}}}, f, menus, 1); });
  rejects(s, "aligned sites", [&] { allocate({a, Frame{{{{1, 0}}, {{1, 0}}}, {{{1, 1}}}}}, f, menus, 1); });
  rejects(s, "zero scenarios", [&] { allocate({}, f, menus, 1); });
  rejects(s, "bad quota", [&] { allocate({a}, f, {{{{2}, 1}}, menus[1]}, 1); });
  rejects(s, "bad floors", [&] { allocate({a}, f, menus, 1, {1}); });
  rejects(s, "unknown probability", [&] { allocate({a}, f, menus, 1, {1, NAN}); });
  rejects<std::length_error>(s, "search limit", [&] { allocate({a}, f, menus, 1, {}, 2); });
}
} // namespace
int main() {
  Suite s;
  choices(s);
  return s.done();
}
