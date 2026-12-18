#include "test.hpp"
#include "../examples/models.hpp"

int main() {
  Suite s;
  auto phases = tin_bismuth::assessed().phases;
  auto obs = tin_bismuth::data();
  Real t = obs.temperature;
  auto x = .4L;
  auto e = equilibrium(Section(phases, t), x);
  s.require("three-phase tangent", e.contacts.size() == 3 && e.extremes.size() == 2);
  s.require("latent plateau replaces derivative", !response(e));
  auto h = enthalpy_range(e);
  auto eutectic = equilibrium(Section(phases, t), obs.x_liquid);
  auto heat = enthalpy_range(eutectic);
  s.check("Tammann triangle", h.high - h.low - (heat.high - heat.low) * (x - obs.x_left) / (obs.x_liquid - obs.x_left),
          1e-7);
  auto outside = enthalpy_range(equilibrium(Section(phases, t), .1L));
  s.check("outside the Tammann triangle", outside.high - outside.low, 1e-9);
  for (auto& p : e.extremes) {
    s.check("endpoint heat recovered", at_enthalpy(e, p.average.enthalpy).average.enthalpy - p.average.enthalpy, 1e-10);
    s.check("G closure at invariant", p.average.enthalpy - t * p.average.entropy - e.lower_bound, 1e-8);
  }
  auto target = std::lerp(h.low, h.high, .61L);
  auto selected = at_enthalpy(e, target);
  s.require("all phases present inside plateau", selected.portions.size() == 3);
  s.check("selected enthalpy", selected.average.enthalpy - target, 1e-9);
  Real feed = 0, total = 0;
  for (auto& q : selected.portions) {
    feed += q.contact.x * q.fraction;
    total += q.fraction;
  }
  s.check("selected composition", feed - x, 1e-13);
  s.check("selected fractions", total - 1, 1e-13);
  auto result = from_enthalpy(phases, x, target, {320, 590});
  s.check("temperature from plateau", result.state.temperature - t, 1e-8);
  s.check("latent heat residual", result.residual, 1e-7);
  s.require("plateau phase count", result.selected.portions.size() == 3);
  auto endpoint = from_enthalpy(phases, 0, tin_bismuth::solid.cp * (505.078L - standard_K) + 3000, {350, 580});
  s.check("pure fusion plateau", endpoint.state.temperature - 505.078L, 1e-8);
  s.check("pure melt fraction", endpoint.selected.portions.back().fraction - 3000.L / 7168, 1e-10);
  auto at = [&](Real temperature) { return equilibrium(Section(phases, temperature), .2L); };
  Real dt = .001L;
  auto a = at(430), b = at(430 + dt), c = at(430 - dt);
  auto rates = response(a).value();
  auto& u = b.extremes[0];
  auto& v = c.extremes[0];
  s.require("phase redistribution increases Cp", rates.heat_capacity > a.extremes[0].average.heat_capacity);
  s.check("equilibrium Cp from dH/dT", rates.heat_capacity - (u.average.enthalpy - v.average.enthalpy) / (2 * dt), 1e-5);
  s.check("T times dS/dT", rates.heat_capacity - 430 * (u.average.entropy - v.average.entropy) / (2 * dt), 1e-5);
  s.check("tie slope rate", *rates.slope_rate - (*b.slope - *c.slope) / (2 * dt), 1e-7);
  for (Index j = 0; j < 2; ++j) {
    s.check("tie composition rate", rates.dx_dT[j] - (u.portions[j].contact.x - v.portions[j].contact.x) / (2 * dt), 1e-9);
    s.check("phase fraction rate", rates.dfraction_dT[j] - (u.portions[j].fraction - v.portions[j].fraction) / (2 * dt),
            1e-9);
  }
  s.check("fraction rate balance", rates.dfraction_dT[0] + rates.dfraction_dT[1], 1e-14);
  for (Real temperature : {370, 430, 520}) {
    auto forward = at(temperature).extremes[0].average.enthalpy;
    auto inverse = from_enthalpy(phases, .2L, forward, {350, 570});
    s.check("temperature round trip", inverse.state.temperature - temperature, 1e-8);
    s.check("sensible heat residual", inverse.residual, 1e-7);
  }
  auto solid = equilibrium(Section({Compound{0, {}}, Compound{.5L, {10}}, Compound{1, {0}}}, t), .4L);
  s.check("immobile line compounds", response(solid)->heat_capacity, 1e-13);
  auto trace = equilibrium(Section({Solution{{}, {}, {{1e6L}}}}, t), .45L);
  s.require("trace split response withheld", !response(trace));
  rejects<std::domain_error>(s, "outside latent interval", [&] { at_enthalpy(e, h.low - .1L); });
  rejects(s, "nonfinite enthalpy", [&] { at_enthalpy(e, nan_real); });
  rejects(s, "invalid temperature bracket", [&] { from_enthalpy(phases, x, target, {470, 330}); });
  rejects<std::domain_error>(s, "outside heat bracket", [&] { from_enthalpy(phases, x, -4e5L, {350, 550}); });
  rejects(s, "empty equilibrium", [] { enthalpy_range(Equilibrium{}); });
  rejects(s, "corrupted equilibrium", [&] {
    e.extremes[0].average.enthalpy = nan_real;
    enthalpy_range(e);
  });
  return s.done();
}
