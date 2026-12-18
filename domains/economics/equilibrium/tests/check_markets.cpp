#include "common.hpp"
#include <random>

namespace {
void closed_forms(Suite& s) {
  const auto b = pair_market();
  auto scenario = unchanged(b);
  scenario.transport_hat[0].a = {1, 1.2, 1.2, 1};
  const auto x = simulate(b, scenario);
  const auto denominator = .7 + .3 * std::pow(1.2, -4);
  s.check("symmetry preserves wage", distance(x.wage_hat, {1, 1}), 1e-12);
  s.check("symmetric price index", x.price_hat(0, 0) - std::pow(denominator, -.25), 1e-12);
  s.check("home share", x.purchases[0](0, 0) / 100 - .7 / denominator, 1e-12);
  s.check("home share welfare formula", x.real_consumption_hat[1] - std::pow(x.purchases[0](1, 1) / 70, -.25), 1e-12);
  s.check("no tariff transfer for iceberg costs", total(x.duty), 0);

  auto taxed = unchanged(b);
  taxed.tariff[0].a = {0, .2, .2, 0};
  const auto t = simulate(b, taxed);
  const auto foreign = .3 * std::pow(1.2, -4) / denominator;
  s.check("same price under symmetric tariff", distance(x.price_hat.a, t.price_hat.a), 1e-11);
  s.check("tariff rebate feedback", t.budget[0] - 100 / (1 - foreign * .2 / 1.2), 1e-9);
  s.require("rebate changes consumption", t.real_consumption_hat[0] > x.real_consumption_hat[0]);
  s.check("net sales exhaust labour", t.sales(0, 0) - 100, 1e-9);

  auto io = pair_market();
  for (auto& g : io.inputs)
    g(0, 0) = .4;
  auto productive = unchanged(io);
  productive.productivity_hat.a = {1.1, 1.1};
  const auto y = simulate(io, productive);
  s.check("production network amplifies productivity", y.price_hat(0, 0) - std::pow(1.1, -1 / .6), 1e-12);
  s.check("real output gain", y.output_hat(0, 0) - std::pow(1.1, 1 / .6), 1e-12);
  s.check("common productivity leaves shares alone", distance(y.purchases[0].a, io.purchases[0].a), 1e-9);
  auto workers = unchanged(io);
  workers.labour_hat = {1.2, 1.2};
  const auto z = simulate(io, workers);
  s.check("uniform labour growth raises output", z.output_hat(0, 0) - 1.2, 1e-11);
  s.check("uniform labour growth preserves per capita consumption", z.real_consumption_hat[0] - 1, 1e-11);
  s.check("numeraire fixes world labour income", z.wage_hat[1] - 1 / 1.2, 1e-11);

  const auto low = pair_market(1e-12);
  s.check("Cobb-Douglas limit", simulate(low, scenario).consumer_price_hat[0] - std::pow(1.2, .3), 1e-12);
}

void reference(Suite& s) {
  const auto b = economy();
  const auto shock = disruption(b);
  const auto x = simulate(b, shock);
  s.check("SciPy wages", distance(x.wage_hat, {.98672014670468, 1.03537385697856}), 1e-10);
  s.check("SciPy prices",
          distance(x.price_hat.a, {1.06780495721905, 1.02103302711525, 1.08569282269328, 1.03878917911937}), 1e-10);
  s.check("SciPy costs", distance(x.cost_hat.a, {1.0740251795399, 1.01103230298017, 1.04459989071897, 1.0482483107307}),
          1e-10);
  s.check("SciPy constant-price output",
          distance(x.output_hat.a, {.82776530951344, 1.07522739867419, 1.1013168377088, .88002946637347}), 1e-10);
  s.check("SciPy purchases",
          distance(x.spending.a, {100.42518093083461, 170.65994548038904, 89.91636358669263, 130.887329950305}), 1e-8);
  s.check("SciPy sales",
          distance(x.sales.a, {92.49443553372795, 160.09865505786365, 96.08266429467123, 136.17700689093402}), 1e-8);
  s.check("SciPy tariffs", distance(x.duty, {3.66565849325459, 3.37039967776984}), 1e-9);
  s.check("SciPy real consumption", distance(x.real_consumption_hat, {.95302336481429, .98351385751232}), 1e-10);
  s.check("SciPy sector zero trade",
          distance(x.purchases[0].a, {78.49508936093332, 14.13933963452257, 21.93009156990129, 75.77702395217004}), 1e-8);
  s.check("SciPy sector one trade",
          distance(x.purchases[1].a, {127.79459289744473, 35.53446837646081, 42.86535258294431, 95.3528615738442}), 1e-8);
  s.require("market residual and iterations", x.residual < 1e-11 && x.iterations > 0);
  s.check("continuation recovers same prices", distance(simulate(b, shock, {.steps = 5}).price_hat.a, x.price_hat.a),
          1e-10);
  auto scaled = b;
  for (auto& m : scaled.purchases)
    for (double& v : m.a)
      v *= 1e5;
  s.check("currency scale invariance", distance(x.wage_hat, simulate(scaled, shock).wage_hat), 1e-10);
  auto balanced = shock;
  balanced.transfer_scale = 0;
  const auto y = simulate(b, balanced);
  s.check("balance closure", distance(y.transfer, {0, 0}), 0);
  s.check("imports and exports balance net of duties",
          y.purchases[0](0, 1) / 1.01 + y.purchases[1](0, 1) / 1.10 - y.purchases[0](1, 0) / 1.08 -
              y.purchases[1](1, 0) / 1.05,
          1e-8);
}

void identities(Suite& s) {
  std::mt19937 gen(351);
  std::uniform_real_distribution<double> u;
  double production = 0, income = 0, preferences = 0, closure = 0, normalization = 0, roundtrip = 0;
  for (int r = 0; r < 32; ++r) {
    constexpr std::size_t n = 3, k = 3;
    Benchmark b{Routes(k, Matrix(n)), Routes(k, Matrix(n)), std::vector<Matrix>(n, Matrix(k)), {2., 4., 7.}};
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
        for (std::size_t h = 0; h < k; ++h) {
          b.purchases[h](i, j) = i == j ? 100 : 10 * u(gen);
          b.tariff[h](i, j) = i == j ? 0 : .2 * u(gen);
          b.inputs[i](j, h) = .1 * u(gen);
        }
    auto d = unchanged(b);
    for (auto& m : d.transport_hat)
      for (double& v : m.a)
        v = .9 + .25 * u(gen);
    for (auto& m : d.tariff)
      for (double& v : m.a)
        v *= .5 + u(gen);
    for (double& v : d.productivity_hat.a)
      v = .85 + .3 * u(gen);
    for (double& v : d.labour_hat)
      v = .97 + .06 * u(gen);
    const auto base = calibrate(b);
    const auto x = simulate(b, d);
    Benchmark new_b{x.purchases, d.tariff, b.inputs, b.elasticity};
    const auto after = calibrate(new_b);
    production = std::max(production, distance(after.value_added, x.value_added));
    income = std::max(income, distance(after.budget, x.budget));
    preferences = std::max(preferences, distance(after.final_share.a, base.final_share.a));
    closure = std::max(closure, distance(after.transfer, base.transfer));
    normalization = std::max(normalization, std::abs(total(after.value_added) - total(base.value_added)));
    auto undo = d;
    for (auto& m : undo.transport_hat)
      for (double& v : m.a)
        v = 1 / v;
    for (double& v : undo.productivity_hat.a)
      v = 1 / v;
    for (double& v : undo.labour_hat)
      v = 1 / v;
    undo.tariff = b.tariff;
    const auto restored = simulate(new_b, undo);
    for (std::size_t h = 0; h < k; ++h)
      roundtrip = std::max(roundtrip, distance(b.purchases[h].a, restored.purchases[h].a));
  }
  s.check("recovered factor market clearing", production, 5e-8);
  s.check("recovered household budgets", income, 5e-8);
  s.check("fixed preferences after recalibration", preferences, 1e-10);
  s.check("recovered net transfers", closure, 5e-8);
  s.check("global numeraire", normalization, 5e-8);
  s.check("reversing shocks recovers 32 purchase systems", roundtrip, 1e-7);
}

void invalid(Suite& s) {
  auto b = economy();
  auto d = disruption(b);
  const auto problem = [&](auto edit) {
    auto copy = d;
    edit(copy);
    return rejects([&] { simulate(b, copy); });
  };
  s.require("workforce length", problem([](auto& c) { c.labour_hat.pop_back(); }));
  s.require("nonpositive productivity", problem([](auto& c) { c.productivity_hat(0, 0) = 0; }));
  s.require("negative workforce", problem([](auto& c) { c.labour_hat[0] = -1; }));
  s.require("negative scale", problem([](auto& c) { c.transfer_scale = -1; }));
  s.require("undefined transport", problem([](auto& c) { c.transport_hat[0](0, 1) = nan_value; }));
  s.require("zero transport", problem([](auto& c) { c.transport_hat[0](0, 1) = 0.; }));
  s.require("missing tariff", problem([](auto& c) { c.tariff.clear(); }));
  s.require("invalid solve tolerance", rejects([&] { simulate(b, d, {.tolerance = infinity}); }));
  s.require("iteration budget", rejects<std::runtime_error>([&] { simulate(b, d, {.max_iterations = 1}); }));
  s.require("no continuation path", rejects([&] { simulate(b, d, {.steps = 0}); }));
  auto split = pair_market();
  split.purchases[0].a = {100, 0, 0, 100};
  s.require("unidentified relative wages", rejects<std::runtime_error>([&] { simulate(split, unchanged(split)); }));
  b.purchases[0](0, 1) = 0;
  s.check("no support extrapolation", simulate(b, d).purchases[0](0, 1), 0);
}
} // namespace

int main() {
  Suite s;
  closed_forms(s);
  reference(s);
  identities(s);
  invalid(s);
  return s.done();
}
