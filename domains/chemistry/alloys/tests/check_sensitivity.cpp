#include "test.hpp"
#include "../examples/models.hpp"
#include <chemistry/alloys/sensitivity.hpp>

int main() {
  Suite s;
  // A direction perturbing the Sn-rich endmember model and two
  // temperature-dependent liquid interactions simultaneously.
  Model direction{Solution{{}, {320, .3L, -.1L}, {}}, Solution{{}, {}, {{120, -.3L, .5L}, {-50, .17L, .4L}}}, Solution{}};
  auto phases = tin_bismuth::assessed().phases;
  auto perturb = [&](Real amount) {
    auto result = phases;
    auto add = [&](Term& v, Term d) {
      v.h += amount * d.h;
      v.s += amount * d.s;
      v.cp += amount * d.cp;
    };
    add(std::get<Solution>(result[0]).b, std::get<Solution>(direction[0]).b);
    for (Index i = 0; i < 2; ++i)
      add(std::get<Solution>(result[1]).interaction[i], std::get<Solution>(direction[1]).interaction[i]);
    return result;
  };
  Real h = 1e-4L;
  auto up = perturb(h), down = perturb(-h);
  auto at = [](const Model& m, Real t) { return equilibrium(Section(m, t), .2L); };
  for (Real t : {430, 520}) {
    auto e = at(phases, t), p = at(up, t), q = at(down, t);
    auto rates = sensitivity(e, direction).value();
    auto& a = p.extremes[0];
    auto& b = q.extremes[0];
    auto diff = [&](Real a, Real b) { return (a - b) / (2 * h); };
    s.check("envelope derivative", rates.gibbs - diff(a.average.gibbs, b.average.gibbs), 2e-7);
    s.check("redistributed enthalpy", rates.enthalpy - diff(a.average.enthalpy, b.average.enthalpy), 2e-6);
    s.check("entropy sensitivity", rates.entropy - diff(a.average.entropy, b.average.entropy), 1e-8);
    s.check("slope sensitivity", *rates.slope - diff(*p.slope, *q.slope), 2e-6);
    for (Index i = 0; i < a.portions.size(); ++i) {
      s.check("phase fraction derivative", rates.fractions[i] - diff(a.portions[i].fraction, b.portions[i].fraction),
              1e-9);
      s.check("tie composition derivative", rates.compositions[i] - diff(a.portions[i].contact.x, b.portions[i].contact.x),
              1e-9);
    }
  }
  auto liquidus = [](const Model& m) { return boundary(m, 1, .2L, {410, 510}); };
  auto triple = [](const Model& m) { return invariant(m, 0, 1, 2, {380, 450}, {-5000, 10000}); };
  auto a = temperature_shift(liquidus(phases), direction);
  auto b = temperature_shift(triple(phases), direction);
  s.check("liquidus perturbation", *a - (liquidus(up).temperature - liquidus(down).temperature) / (2 * h), 2e-8);
  s.check("eutectic perturbation", *b - (triple(up).temperature - triple(down).temperature) / (2 * h), 2e-8);
  s.require("withhold singular enthalpy derivative", !sensitivity(at(phases, 411.95L), direction));
  auto cusp = boundary(phases, 1, tin_bismuth::data().x_liquid, {390, 460});
  s.require("withhold cusp derivative", !temperature_shift(cusp, direction));
  Model offset(3, Solution{{113}, {113}, {}});
  s.check("uniform energy shift", sensitivity(at(phases, 430), offset)->gibbs - 113, 1e-11);
  s.check("common reference drops out of liquidus", *temperature_shift(liquidus(phases), offset), 1e-11);
  s.check("common reference drops out of eutectic", *temperature_shift(triple(phases), offset), 1e-11);
  Model lines{Compound{0, {}}, Compound{1, {}}};
  auto fixed = equilibrium(Section(lines, 400), .3L);
  Model changes{Compound{0, {10}}, Compound{1, {20}}};
  s.check("fixed phase derivative", sensitivity(fixed, changes)->enthalpy - 13, 1e-11);
  rejects(s, "inconsistent derivative model", [&] { sensitivity(at(phases, 430), changes); });
  rejects<std::domain_error>(s, "inverse melting rejected", [] {
    Term below{-9000, -9000.L / 420};
    calibrate({420, .1L, .5L, .9L}, below, below);
  });
  return s.done();
}
