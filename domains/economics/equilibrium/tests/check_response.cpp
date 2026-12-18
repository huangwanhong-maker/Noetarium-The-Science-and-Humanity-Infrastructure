#include "common.hpp"

namespace {
// Independent construction of an intermediate economy on the path. The
// baseline here has positive duties, so a short negative step is admissible.
Scenario fraction(const Benchmark& b, const Scenario& shock, double h) {
  auto s = shock;
  for (double& v : s.labour_hat)
    v = std::pow(v, h);
  for (double& v : s.productivity_hat.a)
    v = std::pow(v, h);
  for (auto& m : s.transport_hat)
    for (double& v : m.a)
      v = std::pow(v, h);
  for (std::size_t k = 0; k < b.sectors(); ++k)
    for (std::size_t i = 0; i < s.tariff[k].a.size(); ++i) {
      const double start = 1 + b.tariff[k].a[i];
      auto& v = s.tariff[k].a[i];
      v = start * std::pow((1 + v) / start, h) - 1;
    }
  s.transfer_scale = 1 + h * (s.transfer_scale - 1);
  return s;
}

void differencing(Suite& s) {
  const auto b = economy();
  auto shock = disruption(b);
  shock.transfer_scale = .25;
  shock.tariff[1](1, 0) = .19;
  constexpr double h = 1.e-4;
  const auto d = local_response(b, shock);
  const auto upper = simulate(b, fraction(b, shock, h), {.tolerance = 2e-14});
  const auto lower = simulate(b, fraction(b, shock, -h), {.tolerance = 2e-14});
  const auto central = [&](Vector a, const Vector& z, bool logs = true) {
    for (std::size_t i = 0; i < a.size(); ++i)
      a[i] = (logs ? std::log(a[i] / z[i]) : a[i] - z[i]) / (2 * h);
    return a;
  };
  s.check("log wages", distance(d.wage, central(upper.wage_hat, lower.wage_hat)), 2e-9);
  s.check("cost of living", distance(d.consumer_price, central(upper.consumer_price_hat, lower.consumer_price_hat)), 2e-9);
  s.check("real wages", distance(d.real_wage, central(upper.real_wage_hat, lower.real_wage_hat)), 2e-9);
  s.check("consumption per worker",
          distance(d.real_consumption, central(upper.real_consumption_hat, lower.real_consumption_hat)), 2e-9);
  s.check("input prices", distance(d.price.a, central(upper.price_hat.a, lower.price_hat.a)), 2e-9);
  s.check("producer costs", distance(d.cost.a, central(upper.cost_hat.a, lower.cost_hat.a)), 2e-9);
  s.check("gross output", distance(d.output.a, central(upper.output_hat.a, lower.output_hat.a)), 2e-9);
  s.check("energy purchases", distance(d.purchases[0].a, central(upper.purchases[0].a, lower.purchases[0].a, false)),
          2e-7);
  s.check("manufactures purchases", distance(d.purchases[1].a, central(upper.purchases[1].a, lower.purchases[1].a, false)),
          2e-7);
  s.check("linearized joint residual", d.residual, 1e-13);
  const auto half = local_response(b, fraction(b, shock, .5));
  s.check("homogeneity of log response", half.real_consumption[0] * 2 - d.real_consumption[0], 1e-13);
  s.check("homogeneity of level response", half.purchases[1](0, 1) * 2 - d.purchases[1](0, 1), 1e-12);
  const auto c = simulate(b, fraction(b, shock, .1));
  const auto a = simulate(b, fraction(b, shock, .05));
  const double error = std::abs(std::log(c.real_consumption_hat[0]) - .1 * d.real_consumption[0]);
  const double smaller = std::abs(std::log(a.real_consumption_hat[0]) - .05 * d.real_consumption[0]);
  s.require("quadratic remainder", error / smaller > 3.8 && error / smaller < 4.2);
}

void symmetric(Suite& s) {
  const auto b = pair_market();
  auto costs = unchanged(b);
  const auto z = local_response(b, costs);
  s.check("neutral income", distance(z.real_consumption, {0, 0}), 0);
  s.check("neutral trade", distance(z.purchases[0].a, {0, 0, 0, 0}), 0);
  costs.transport_hat[0].a = {1, std::exp(1.), std::exp(1.), 1};
  const auto c = local_response(b, costs);
  s.check("symmetric wage response", distance(c.wage, {0, 0}), 1e-13);
  s.check("CES price derivative equals import share", distance(c.consumer_price, {.3, .3}), 1e-13);
  s.check("real consumption response", distance(c.real_consumption, {-.3, -.3}), 1e-13);
  s.check("import response", c.purchases[0](1, 0) + 4 * .7 * 30, 1e-11);
  s.check("domestic substitution", c.purchases[0](1, 1) - 4 * .7 * 30, 1e-11);
  auto duties = unchanged(b);
  duties.tariff[0].a = {0, std::exp(1.) - 1, std::exp(1.) - 1, 0};
  const auto t = local_response(b, duties);
  s.check("symmetric tariff initially offset by rebates", distance(t.real_consumption, {0, 0}), 1e-13);
  s.check("tariff price incidence", distance(t.real_wage, {-.3, -.3}), 1e-13);
  s.check("aggregate purchases grow by duty", total(t.purchases[0].a) - 60, 1e-11);
  auto supply = unchanged(b);
  supply.productivity_hat.a = {1.2, 1.2};
  const auto g = local_response(b, supply);
  s.check("real output response to common productivity", g.output(0, 0) - std::log(1.2), 1e-13);
  s.check("common productivity preserves money shares", distance(g.purchases[0].a, {0, 0, 0, 0}), 1e-11);
  auto closed = b;
  closed.purchases[0].a = {100, 0, 0, 100};
  s.require("disconnected elasticity", rejects<std::runtime_error>([&] { local_response(closed, costs); }));
  costs.transport_hat.clear();
  s.require("bad direction", rejects([&] { local_response(b, costs); }));
}
} // namespace

int main() {
  Suite s;
  differencing(s);
  symmetric(s);
  return s.done();
}
