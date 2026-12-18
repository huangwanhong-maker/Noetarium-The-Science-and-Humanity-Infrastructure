#include "common.hpp"
#include <ecology/foodweb/interactions.hpp>
#include <ecology/foodweb/stability.hpp>

namespace {
FeedingModel web() {
  return {matrix(3, {0, 7, 2, 0, 1, 5, 0, 0, 0}),
          {100, 30, 8},
          matrix(3, {0, .7, .6, 0, .5, .8, 0, 0, 0}),
          {0, .2, .65},
          {-.25, -.15, -.08}};
}
// Nonlinear flux equation in the original biomass coordinates.
Vector rhs(const FeedingModel& model, const Vector& other, const Vector& biomass) {
  auto v = other;
  Vector x(3);
  for (std::size_t i = 0; i < 3; ++i) {
    x[i] = biomass[i] / model.biomass[i];
    v[i] += model.other_slope[i] * (biomass[i] - model.biomass[i]);
  }
  for (std::size_t j = 0; j < 3; ++j) {
    double baseline = 0, scaled = 0;
    for (std::size_t h = 0; h < 3; ++h) {
      baseline += model.feeding(h, j);
      scaled += model.feeding(h, j) * x[h];
    }
    if (baseline == 0) continue;
    const double correction = 1 + model.saturation[j] * (scaled / baseline - 1);
    for (std::size_t i = 0; i < 3; ++i) {
      const double flux = model.feeding(i, j) * x[i] * x[j] / correction;
      v[i] -= flux;
      v[j] += model.efficiency(i, j) * flux;
    }
  }
  return v;
}
void derivative(Suite& s) {
  const auto m = web();
  const auto a = linearize(m);
  s.check("required reference fluxes", error(a.other_net, {9, .6, -5.2}), 1e-13);
  s.check("balances at declared biomasses", norm(rhs(m, a.other_net, m.biomass)), 1e-13);
  double derivative = 0;
  for (std::size_t j = 0; j < 3; ++j) {
    auto minus = m.biomass, plus = m.biomass;
    const double h = 1.e-5 * m.biomass[j];
    plus[j] += h;
    minus[j] -= h;
    const auto high = rhs(m, a.other_net, plus), low = rhs(m, a.other_net, minus);
    for (std::size_t i = 0; i < 3; ++i)
      derivative = std::max(derivative, std::abs((high[i] - low[i]) / (2 * h) - a.jacobian(i, j)));
  }
  s.check("all Jacobian entries with shared prey and cannibalism", derivative, 1e-10);

  FeedingModel chain{matrix(2, {0, 10, 0, 0}), {100, 20}, matrix(2, {0, .5, 0, 0}), {0, 0}, {-.2, -.4}};
  s.check("bilinear feeding", error(linearize(chain).jacobian.a, {-.3, -.5, .05, -.15}), 1e-13);
  chain.saturation[1] = 1;
  s.check("full saturation removes prey derivative", error(linearize(chain).jacobian.a, {-.2, -.5, 0, -.15}), 1e-13);
  chain.efficiency(0, 1) = 1;
  s.check("efficient consumption conserves transfer",
          norm(calx::linalg::multiply(calx::linalg::transpose(linearize(chain).jacobian + matrix(2, {.2, 0, 0, .4})),
                                      Vector{1, 1})),
          1e-13);
  const FeedingModel self{matrix(1, {4}), {2}, matrix(1, {.25}), {.5}, {0}};
  s.check("cannibalism loses only unassimilated fraction", linearize(self).other_net[0] - 3, 0);
  s.check("cannibalism derivative includes both roles", linearize(self).jacobian(0, 0) + 2.25, 1e-13);
}

void glv(Suite& s) {
  ecology::communities::GlvSystem system{2, {3, -1}, {-1, -.5, 1, -.5}};
  const auto e = ecology::communities::glv_interior_equilibrium(system);
  s.require("existing positive GLV equilibrium", e.feasible);
  const auto j = glv_jacobian(system, e.x_star);
  s.check("GLV local derivative", error(j.a, {-2, -1, 2, -1}), 1e-12);
  const auto relative = relative_jacobian(j, {1, 10});
  s.check("relative abundance coordinates", error(relative.a, {-2, -10, .2, -1}), 1e-12);
  s.check("same asymptotic rate", stability(relative).abscissa - stability(j).abscissa, 1e-13);
  s.require("coordinate dependent reactivity", stability(relative).reactivity > 0 && stability(j).reactivity < 0);
  s.require("reject nonequilibrium", rejects([&] { glv_jacobian(system, {2, 3}); }));
  s.require("reject zero state", rejects([&] { glv_jacobian(system, {0, 2}); }));
  s.require("reject bad tolerance", rejects([&] { glv_jacobian(system, e.x_star, -1); }));
  system.A.resize(2);
  s.require("malformed GLV", rejects([&] { glv_jacobian(system, e.x_star); }));
}

void invalid(Suite& s) {
  const auto bad = [](auto edit) {
    auto m = web();
    edit(m);
    return rejects([&] { linearize(m); });
  };
  s.require("zero biomass", bad([](auto& m) { m.biomass[1] = 0; }));
  s.require("missing rates", bad([](auto& m) { m.other_slope.pop_back(); }));
  s.require("nonfinite slope", bad([](auto& m) { m.other_slope[0] = missing; }));
  s.require("negative saturation", bad([](auto& m) { m.saturation[0] = -.1; }));
  s.require("excess saturation", bad([](auto& m) { m.saturation[0] = 1.1; }));
  s.require("excess efficiency", bad([](auto& m) { m.efficiency(0, 2) = 2; }));
  s.require("wrong efficiency dimensions", bad([](auto& m) { m.efficiency = Matrix(2); }));
  s.require("invalid biomass scaling", rejects([] { relative_jacobian(Matrix(2), {1, 0}); }));
}
} // namespace

int main() {
  Suite s;
  derivative(s);
  glv(s);
  invalid(s);
  return s.done();
}
