#include "common.hpp"

namespace {
void causal(Suite& s) {
  const Event e{{1, 1, 40, 0, 40}, {1, 1, 40, 0, 40}, {1, 1, 1000, 0, 1000}};
  const Facility f{2, 1};
  const Rule r{100, .5, 2, 1};
  const auto a = control(f, e, r);
  close(s, "no observation during first interval opens inlet", a.steps[0].admitted.m3, 1);
  close(s, "one block delay withholds tank space", a.steps[1].admitted.m3, 0);
  close(s, "reservation expires", a.steps[2].admitted.m3, 1);
  close(s, "fixed reserve captures pulse", a.admitted.kg, 1.04);
  auto revised = e;
  revised.back().concentration_mg_l = 0;
  revised.back().reading_mg_l = 0;
  close(s, "future revision leaves previous admission unchanged", control(f, revised, r).steps[1].admitted.m3, 0.);
  close(s, "future revision leaves final admission unchanged", control(f, revised, r).steps[2].admitted.m3, 1.);
  revised = e;
  revised[0].reading_mg_l.reset();
  close(s, "lost signal opens inlet", control(f, revised, r).admitted.kg, .08);
  revised = e;
  revised[0].reading_mg_l = 100.;
  close(s, "at threshold opens inlet", control(f, revised, r).admitted.kg, .08);
  revised = e;
  revised[0].concentration_mg_l = 10000;
  close(s, "accounting concentrations do not leak into control", control(f, revised, r).steps[1].admitted.m3, 0);
  close(s, "greater lag misses pulse", control(f, e, {100, .5, 2, 2}).admitted.kg, .08);
  close(s, "default rule passive", control(f, e, {}).admitted.kg, passive(f, e).admitted.kg);
  const auto pump = control({3, 5}, {{1, 3, 10, 0, 10}, {1, 3, 20, 1, 20}, {1, 0, 0, 2}}, {100, 1, 5});
  close(s, "prior storage above target still permits pump flow", pump.steps[1].admitted.m3, 1);
  s.require("pumped rule balanced", balanced(pump, {3, 5}));
  rejects(s, "leaking target signal", [&] { control(f, e, {10, 1, 5, 0}); });
  rejects(s, "invalid reserve", [&] { control(f, e, {1, 1.1, 1}); });
  rejects(s, "invalid threshold", [&] { control(f, e, {-1, .5, 1}); });
  rejects(s, "invalid horizon", [&] { control(f, e, {10, 1, -1}); });
}
void training(Suite& s) {
  const Facility f{2, 1};
  const Event early{{1, 1, 50, 0, 50}, {1, 1, 100, 0, 100}};
  const Event late{{1, 1, 50, 0, 50}, {1, 1, 50, 0, 50}, {1, 1, 1000, 0, 1000}};
  const Rule r{100, .5, 2};
  const std::vector<Case> events{{f, early}, {f, late}};
  const auto fit = train(events, {{}, r, r});
  s.require("tie input order", fit.index == 1 && fit.feasible == 3);
  close(s, "training kg", fit.mean_captured_kg, .55);
  close(s, "training average volume", fit.mean_volume_m3, 1.5);
  close(s, "training worst ratio", fit.minimum_volume_ratio, .5);
  close(s, "nominal advantage", fit.minimum_mean_advantage_kg, .425);
  const auto robust = train(events, {{}, r}, 0, .5);
  close(s, "adversarial signs", robust.minimum_mean_advantage_kg, .1375);
  s.require("pessimistic choice", train(events, {{}, r}, 0, .8).index == 0);
  rejects(s, "invalid uncertainty", [&] { train(events, {r}, 0, 1.1); });
  s.require("constrained policy", train(events, {{}, r}, .51).index == 0);
  s.require("inclusive floor", train(events, {{}, r}, .5).index == 1);
  s.require("weight alters training", train({{f, early, 11}, {f, late}}, {{}, r}).index == 0);
  const auto tie = train({{f, {{1, 1, 0, 0, 0}, {1, 1, 0, 0, 0}}}}, {r, {}});
  s.require("equally clean ties favor water", tie.index == 1);
  const auto dry = train({{f, {{1, 0, 10, 0}}}}, {r}, 1);
  close(s, "no captured water makes volume constraint vacuous", dry.minimum_volume_ratio, 1);
  rejects<std::domain_error>(s, "infeasible grid", [&] { train(events, {r}, .8); });
  rejects(s, "empty grid", [&] { train(events, {}); });
  rejects(s, "empty sample", [&] { train({}, {r}); });
  rejects(s, "invalid ratio", [&] { train(events, {r}, 1.2); });
  rejects(s, "zero weight", [&] { train({{f, early, 0}}, {r}); });
}
} // namespace
int main() {
  Suite s;
  causal(s);
  training(s);
  return s.done();
}
