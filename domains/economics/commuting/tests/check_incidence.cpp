#include "common.hpp"
#include <economics/commuting/incidence.hpp>

namespace {
Target mix(const City& b) {
  Target t(b);
  t.wage = {.3, -.2, .4, -.1};
  t.rent = {-.22, .33, .45};
  t.residents = {-.12, .1, .4};
  t.jobs = {.27, -.2, -.27, .1};
  t.welfare = {.55, .45};
  return t;
}

void adjoint(Suite& s) {
  const auto b = example();
  auto a = project(b);
  a.commute_hat[0](1, 1) = 0;
  const Equilibrium eq(b, a);
  const auto t = mix(b);
  const auto g = gradient(eq, t);
  s.check("adjoint equations", g.residual, 2.e-14);
  const auto effect = [&](auto edit) {
    const auto f = [&](double h) {
      auto u = b;
      auto z = a;
      edit(u, z, h);
      return value(Equilibrium(u, z), t);
    };
    return (f(2.e-5) - f(-2.e-5)) / 4.e-5;
  };
  for (std::size_t j = 0; j < b.workplaces(); ++j) {
    s.check("labour productivity gradient",
            g.shock.productivity[j] - effect([&](City&, Scenario& z, double h) { z.productivity_hat[j] *= std::exp(h); }),
            3.e-9);
    s.check("benchmark wage gradient", g.wage[j] - effect([&](City& u, Scenario&, double h) { u.wage[j] *= std::exp(h); }),
            3.e-9);
    s.check("inverse labour demand gradient",
            g.inverse_demand[j] - effect([&](City& u, Scenario&, double h) { u.inverse_demand[j] += h; }), 3.e-9);
  }
  for (std::size_t i = 0; i < b.homes(); ++i) {
    s.check("stock gradient",
            g.shock.stock[i] - effect([&](City&, Scenario& z, double h) { z.stock_hat[i] *= std::exp(h); }), 3.e-9);
    if (b.supply[i])
      s.check("supply gradient", g.supply[i] - effect([&](City& u, Scenario&, double h) { u.supply[i] += h; }), 3.e-9);
  }
  double count_error = 0, route_error = 0, amenity_error = 0;
  for (std::size_t k = 0; k < b.groups.size(); ++k) {
    s.check("worker efficiency gradient",
            g.efficiency[k] - effect([&](City& u, Scenario&, double h) { u.groups[k].efficiency *= std::exp(h); }), 3.e-9);
    s.check("housing share gradient",
            g.housing_share[k] - effect([&](City& u, Scenario&, double h) { u.groups[k].housing_share += h; }), 3.e-9);
    s.check("job scale gradient",
            g.job_scale[k] - effect([&](City& u, Scenario&, double h) { u.groups[k].job_scale += h; }), 3.e-9);
    s.check("home scale gradient",
            g.home_scale[k] - effect([&](City& u, Scenario&, double h) { u.groups[k].home_scale += h; }), 3.e-9);
    for (std::size_t i = 0; i < b.homes(); ++i) {
      const double v = effect([&](City&, Scenario& z, double h) { z.amenity_hat(k, i) *= std::exp(h); });
      amenity_error = std::max(amenity_error, std::abs(g.shock.amenity(k, i) - v));
      for (std::size_t j = 0; j < b.workplaces(); ++j) {
        const double c = effect([&](City& u, Scenario&, double h) { u.groups[k].workers(i, j) *= std::exp(h); });
        const double x = effect([&](City&, Scenario& z, double h) { z.commute_hat[k](i, j) *= std::exp(h); });
        count_error = std::max(count_error, std::abs(g.counts[k](i, j) - c));
        route_error = std::max(route_error, std::abs(g.shock.commute[k](i, j) - x));
      }
    }
  }
  s.check("every count recalibrated", count_error, 3e-9);
  s.check("route multipliers including closure", route_error, 3e-9);
  s.check("group amenities", amenity_error, 3e-9);
  s.check("closed route log multiplier inactive", g.shock.commute[0](1, 1), 0.);
  s.require("closed route counts still affect calibration", std::abs(g.counts[0](1, 1)) > 1.e-3);
  double size = 0;
  for (const auto& m : g.counts)
    size += std::accumulate(m.a.begin(), m.a.end(), 0.);
  s.check("common scale of counts has zero effect", size, 2e-13);
  s.check("wage units cancel", std::accumulate(g.wage.begin(), g.wage.end(), 0.), 2e-13);
  s.check("uniform amenity change affects utility alone",
          std::accumulate(g.shock.amenity.a.begin(), g.shock.amenity.a.end(), 0.) - 1., 2e-13);
}

void directional(Suite& s) {
  const auto b = example();
  const auto z = project(b);
  const Equilibrium eq(b, z);
  auto d = zero_direction(b);
  d.productivity[2] = .07;
  d.stock[1] = -.02;
  d.amenity(1, 2) = .19;
  d.commute[0](2, 2) = -.31;
  d.commute[1](2, 2) = .27;
  const auto r = eq.response(d);
  const auto target = mix(b);
  const auto a = gradient(eq, target).shock;
  const double first = .07 * a.productivity[2] - .02 * a.stock[1] + .19 * a.amenity(1, 2) - .31 * a.commute[0](2, 2) +
                       .27 * a.commute[1](2, 2);
  double second = 0;
  for (std::size_t j = 0; j < b.workplaces(); ++j)
    second += target.wage[j] * r.wage[j] + target.jobs[j] * r.accounts.jobs[j] / eq.outcome().accounts.jobs[j];
  for (std::size_t i = 0; i < b.homes(); ++i)
    second +=
        target.rent[i] * r.rent[i] + target.residents[i] * r.accounts.residents[i] / eq.outcome().accounts.residents[i];
  for (std::size_t g = 0; g < 2; ++g)
    second += target.welfare[g] * r.welfare[g];
  s.check("forward-adjoint duality", first - second, 1.e-14);
  s.check("linearized clearance", r.residual, 1.e-14);
  const auto evaluate = [&](double h) {
    auto u = z;
    u.productivity_hat[2] *= std::exp(.07 * h);
    u.stock_hat[1] *= std::exp(-.02 * h);
    u.amenity_hat(1, 2) *= std::exp(.19 * h);
    u.commute_hat[0](2, 2) *= std::exp(-.31 * h);
    u.commute_hat[1](2, 2) *= std::exp(.27 * h);
    return Equilibrium(b, u).outcome();
  };
  const double h = 2.e-5;
  const auto lo = evaluate(-h), hi = evaluate(h);
  double err = 0;
  for (std::size_t k = 0; k < 2; ++k) {
    s.check("population derivative vanishes", r.accounts.population[k], 1.e-12);
    for (std::size_t p = 0; p < 12; ++p) {
      const auto flow = (hi.groups[k].flow.a[p] - lo.groups[k].flow.a[p]) / (2 * h);
      err = std::max(err, std::abs(flow - r.flow[k].a[p]));
    }
  }
  s.check("joint shock effect on every flow", err, 4e-8);
  s.check("housing budget derivative",
          (hi.accounts.rent_bill[0] - lo.accounts.rent_bill[0]) / (2 * h) - r.accounts.rent_bill[0], 2e-8);
  s.check("physical supply derivative", std::log(hi.housing_hat[1] / lo.housing_hat[1]) / (2 * h) - r.housing[1], 2e-9);
  s.check("effective labour derivative", (hi.accounts.labour[1] - lo.accounts.labour[1]) / (2 * h) - r.accounts.labour[1],
          2e-8);
}

void limits(Suite& s) {
  auto b = example();
  b.groups[1].home_scale = 0;
  const auto z = project(b);
  const auto t = mix(b);
  const Equilibrium eq(b, z);
  const auto zero = gradient(eq, t);
  const auto v = [&](double h, double c) {
    auto next = b;
    next.groups[1].home_scale = h;
    next.groups[1].workers(2, 3) *= std::exp(c);
    return value(Equilibrium(next, z), t);
  };
  const double h = 5.e-5;
  s.check("fixed-home boundary derivative", (-3 * v(0, 0) + 4 * v(h, 0) - v(2 * h, 0)) / (2 * h) - zero.home_scale[1],
          2.e-9);
  s.check("fixed-home composition derivative", (v(0, h) - v(0, -h)) / (2 * h) - zero.counts[1](2, 3), 2.e-9);
  b.groups[1].home_scale = 1.e-10;
  const auto near = gradient(Equilibrium(b, z), t);
  s.check("continuous home elasticity derivative", near.home_scale[1] - zero.home_scale[1], 2e-11);
  s.check("stable composition near zero mobility", near.counts[1](2, 3) - zero.counts[1](2, 3), 2e-11);
}

void modes(Suite& s) {
  auto b = example();
  const auto t = mix(b);
  auto z = project(b);
  std::vector<Mode> a(2, {b.groups[0].workers, unchanged(b).commute_hat[0]});
  for (std::size_t p = 0; p < 12; ++p) {
    a[0].workers.a[p] *= .4;
    a[1].workers.a[p] *= .6;
  }
  a[0].utility_hat(0, 1) = 1.3;
  a[1].utility_hat(0, 1) = .93;
  a[1].utility_hat(1, 0) = 0.;
  a[0].utility_hat(2, 2) = a[1].utility_hat(2, 2) = 0.;
  const auto solve = [&](const std::vector<Mode>& inputs, double scale) {
    const auto c = mode_choice(inputs, scale, 4.);
    auto city = b;
    auto shock = z;
    city.groups[0].workers = c.workers;
    shock.commute_hat[0] = c.commute_hat;
    return Equilibrium(city, shock);
  };
  const auto e = solve(a, 5.);
  const auto at = mode_gradient(e, t, 0, a, 5.);
  constexpr double h = 2.e-5;
  s.check("mode scale derivative", at.mode_scale - (value(solve(a, 5. + h), t) - value(solve(a, 5. - h), t)) / (2 * h),
          1e-9);
  double count = 0, gain = 0;
  for (std::size_t k = 0; k < 2; ++k)
    for (std::size_t p = 0; p < 12; ++p) {
      const auto v = [&](double r, double c) {
        auto changed = a;
        changed[k].utility_hat.a[p] *= std::exp(r);
        changed[k].workers.a[p] *= std::exp(c);
        return value(solve(changed, 5.), t);
      };
      count = std::max(count, std::abs((v(0, h) - v(0, -h)) / (2 * h) - at.counts[k].a[p]));
      gain = std::max(gain, std::abs((v(h, 0) - v(-h, 0)) / (2 * h) - at.utility[k].a[p]));
    }
  s.check("mode count includes changing composition", count, 1e-9);
  s.check("mode utility derivative", gain, 1e-9);
  s.check("closed mode utility derivative", at.utility[1](1, 0), 0.);
  s.require("closed mode count changes calibration", std::abs(at.counts[1](1, 0)) > 1.e-5);
  s.require("different utility aggregation refused", rejected([&] { mode_gradient(e, t, 0, a, 6.); }));
  a[0].workers(0, 0) *= 2.;
  s.require("inconsistent mode counts refused", rejected([&] { mode_gradient(e, t, 0, a, 5.); }));
}

void uncertainty(Suite& s) {
  const City b{{1., 1.}, {0., 0.}, {1.}, {{Table::from_rows({{30., 70.}}), 1., .3, 2., 0.}}};
  auto a = unchanged(b);
  a.commute_hat[0](0, 1) = .8;
  const Equilibrium eq(b, a);
  Target t(b);
  t.welfare[0] = 1.;
  // Exact differentiation of log[(C1+.64 C2)/(C1+C2)] / 2.
  const double x = .5 * (1. / 74.8 - 1. / 100) * 3.;
  const double y = .5 * (.64 / 74.8 - 1. / 100) * 2.;
  auto se = count_uncertainty(eq, t, {Table::from_rows({{3., 2.}})});
  s.check("first count effect", se.effects[0](0, 0) - x, 1e-15);
  s.check("second count effect", se.effects[0](0, 1) - y, 1e-15);
  s.check("independent cells", se.independent - std::hypot(x, y), 1e-15);
  s.check("upper bound with errors in opposition", se.maximum - (x - y), 1e-15);
  s.check("lower bound with errors aligned", se.minimum - std::abs(x + y), 1e-15);
  s.check("common relative error can cancel", count_uncertainty(eq, t, {Table::from_rows({{3., 7.}})}).minimum, 1e-15);
  const auto u = example();
  const Equilibrium city(u, project(u));
  auto errors = Tables(2, Table(3, 4));
  errors[1](1, 1) = 1;
  s.require("uncertain structural absence refused", rejected([&] { count_uncertainty(city, mix(u), errors); }));
  s.require("negative se rejected", rejected([&] { count_uncertainty(eq, t, {Table::from_rows({{-1., 1.}})}); }));
  s.require("empty se tables rejected", rejected([&] { count_uncertainty(eq, t, {}); }));
  s.require("incompatible target rejected", rejected([&] { gradient(eq, mix(u)); }));
  auto d = zero_direction(u);
  d.commute[1](1, 1) = 1;
  s.require("no tangent for absent link", rejected([&] { city.response(d); }));
  d.commute[1](1, 1) = 0;
  d.stock[0] = NAN;
  s.require("nonfinite tangent refused", rejected([&] { city.response(d); }));
  t.jobs[0] = INFINITY;
  s.require("nonfinite objective refused", rejected([&] { value(eq, t); }));
}
} // namespace
int main() {
  Suite s;
  adjoint(s);
  directional(s);
  limits(s);
  modes(s);
  uncertainty(s);
  return s.done();
}
