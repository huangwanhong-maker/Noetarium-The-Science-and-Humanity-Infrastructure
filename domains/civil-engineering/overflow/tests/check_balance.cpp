#include "common.hpp"

namespace {
void mixing(Suite& s) {
  const Facility f{20, 4, {10, 20}};
  const auto equal = passive(f, {{5, 2, 1000, 2}});
  close(s, "steady volume", equal.stored.m3, 10.);
  close(s, "one residence time", equal.stored.kg, 10 + 10 * std::exp(-1.));
  close(s, "pumped excess", equal.transferred.kg, 20 - 10 * std::exp(-1.));
  s.require("constant level balance", balanced(equal, f));
  const auto increase = passive(f, {{5, 4, 1000, 2}});
  close(s, "doubled volume", increase.stored.m3, 20);
  close(s, "doubled volume halves original excess", increase.stored.kg, 25);
  close(s, "new mass transferred", increase.transferred.kg, 15);
  const auto near = passive(f, {{5, 2 + 1e-12, 1000, 2}});
  close(s, "continuous at balanced flow", near.stored.kg, equal.stored.kg, 1e-10);
  const auto decrease = passive(f, {{5, 1, 1000, 2}});
  close(s, "drain to half volume", decrease.stored.m3, 5);
  close(s, "halved volume quarters original excess", decrease.stored.kg, 7.5);
  const auto empty = passive(f, {{10, 1, 1000, 3}});
  close(s, "drains within block", empty.stored.kg, 0.);
  close(s, "all flow transferred", empty.transferred.m3, 20);
  close(s, "initial and accepted mass transferred", empty.transferred.kg, 30.);
  const auto dry = passive(f, {{.7, 0, 9000, 2}});
  close(s, "no phantom mass in dry period", dry.inflow.kg, 0.);
  close(s, "dry drawdown", dry.transferred.kg, 2.8);
  close(s, "constant concentration during drawdown", dry.stored.kg / dry.stored.m3, 2);
  const auto stagnant = passive(f, {{60, 1, 100, 0}});
  close(s, "remaining capacity", stagnant.admitted.m3, 10.);
  close(s, "untransferred load remains in storage", stagnant.stored.kg, 21.);
  close(s, "bypass mass", stagnant.bypassed.kg, 5);
  close(s, "uniform bypass rate", stagnant.peak_bypass_m3_s, 50. / 60);
  const auto direct = passive({0, 3}, {{2, 4, 250, 2}});
  close(s, "zero storage permits direct transfer", direct.admitted.m3, 4);
  close(s, "direct load", direct.transferred.kg, 1);
  close(s, "zero storage excess", direct.bypassed.kg, 1);
  const auto blocked = passive({10, 0}, {{2, 4, 250, 2}});
  close(s, "inlet closed", blocked.admitted.m3, 0);
  const auto scale = passive({100, 1}, {{100, 1, 1, 0}});
  close(s, "mg/L times cubic metres to kg", scale.admitted.kg, .1);
}
void refine(Suite& s) {
  // Repeating a constant admission rate through a threshold-free block
  // must give the exact same final state even across an emptying time.
  const Facility f{200, 10, {35, 4.7}};
  const Event e{{7, 4, 50, .3}, {10, 1.5, 300, 1.5}, {5, 3.1, 400, 7}, {12, 2, 100, 8}, {2, 8, 180, .5}};
  const auto single = passive(f, e);
  Event many;
  for (const auto& b : e)
    for (int j = 0; j < 1000; ++j)
      many.push_back({b.seconds / 1000, b.flow_m3_s, b.concentration_mg_l, b.pump_m3_s});
  const auto split = passive(f, many);
  close(s, "subdivision water", split.transferred.m3, single.transferred.m3, 1e-9);
  close(s, "subdivision mass", split.transferred.kg, single.transferred.kg, 1e-10);
  close(s, "subdivision final mass", split.stored.kg, single.stored.kg, 1e-10);
  s.require("subdivision substep balances", balanced(split, f));
  const auto pulse = passive({1, 1, {1, 1}}, {{1, 1e-16, 1000, 1}});
  close(s, "very small inflow survives near drain", pulse.stored.m3, 1e-16, 1e-30);
  close(s, "no chemical loss near drain", pulse.stored.kg, 1e-16, 1e-30);
}
void inputs(Suite& s) {
  const Event e{{1, 3, 2, 1}};
  const Facility f{1, 3};
  rejects(s, "negative volume", [&] { replay(f, e, {-1}); });
  rejects(s, "exceeds capacity", [&] { replay(f, e, {2.01}); });
  rejects(s, "exceeds flow", [&] { replay({6, 6}, e, {3.01}); });
  rejects(s, "exceeds inlet", [&] { replay({6, 1}, e, {1.01}); });
  rejects(s, "wrong length", [&] { replay(f, e, {}); });
  rejects(s, "infinite schedule", [&] { replay(f, e, {INFINITY}); });
  rejects(s, "empty record", [&] { passive(f, {}); });
  rejects(s, "nonpositive duration", [&] { passive(f, {{0, 0, 0, 1}}); });
  rejects(s, "invalid signal", [&] { passive(f, {{1, 0, 0, 1, NAN}}); });
  rejects(s, "negative flow", [&] { passive(f, {{1, -.1, 0, 1}}); });
  rejects(s, "negative pump", [&] { passive(f, {{1, 0, 0, -.1}}); });
  rejects(s, "negative concentration", [&] { passive(f, {{1, 0, -1, 1}}); });
  rejects(s, "negative tank", [&] { passive({-1, 3}, e); });
  rejects(s, "overfilled", [&] { passive({1, 3, {2, 1}}, e); });
  rejects(s, "mass without water", [&] { passive({1, 3, {0, 3}}, e); });
  rejects<std::overflow_error>(s, "unrepresentable input", [&] { passive(f, {{1e200, 1e200, 1, 1}}); });
}
} // namespace
int main() {
  Suite s;
  mixing(s);
  refine(s);
  inputs(s);
  return s.done();
}
