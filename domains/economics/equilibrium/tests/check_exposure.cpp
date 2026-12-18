#include "common.hpp"
#include <economics/equilibrium/exposure.hpp>

namespace {
double projected(const Benchmark& b, const Scenario& s, const Vector& weights) {
  const auto v = local_response(b, s).real_consumption;
  return std::inner_product(v.begin(), v.end(), weights.begin(), 0.);
}

void directions(Suite& s) {
  const auto b = economy();
  const Vector weights{.8, -.3};
  const auto a = exposure(b, weights);
  const auto e = std::exp(1.);
  double route = 0, duty = 0, productivity = 0, labour = 0;
  for (std::size_t i = 0; i < 2; ++i) {
    auto workforce = unchanged(b);
    workforce.labour_hat[i] = e;
    labour = std::max(labour, std::abs(projected(b, workforce, weights) - a.labour[i]));
    for (std::size_t g = 0; g < 2; ++g) {
      auto efficiency = unchanged(b);
      efficiency.productivity_hat(i, g) = e;
      productivity = std::max(productivity, std::abs(projected(b, efficiency, weights) - a.productivity(i, g)));
      for (std::size_t j = 0; j < 2; ++j) {
        auto costs = unchanged(b);
        costs.transport_hat[g](i, j) = e;
        route = std::max(route, std::abs(projected(b, costs, weights) - a.transport[g](i, j)));
        auto policy = unchanged(b);
        if (i != j) policy.tariff[g](i, j) = (1 + b.tariff[g](i, j)) * e - 1;
        duty = std::max(duty, std::abs(projected(b, policy, weights) - a.gross_tariff[g](i, j)));
      }
    }
  }
  auto transfers = unchanged(b);
  transfers.transfer_scale = 2;
  s.check("adjoint residual", a.residual, 1e-13);
  s.check("all transport directions", route, 1e-12);
  s.check("all admissible duties", duty, 1e-12);
  s.check("productivity incidences", productivity, 1e-12);
  s.check("labour incidences", labour, 1e-12);
  s.check("transfer multiplier", projected(b, transfers, weights) - a.transfers, 1e-12);
  s.check("common labour scaling leaves individual consumption fixed", total(a.labour), 1e-12);

  auto shock = disruption(b);
  shock.transfer_scale = .6;
  const double net = std::log(.93) * a.productivity(0, 0) + std::log(1.2) * a.transport[0](0, 1) +
                     std::log(1.01 / 1.04) * a.gross_tariff[0](0, 1) + std::log(.98) * a.labour[1] - .4 * a.transfers;
  s.check("adjoint projection of joint shock", net - projected(b, shock, weights), 1e-12);
  constexpr double h = 1.e-4;
  auto scenario = unchanged(b);
  scenario.transport_hat[1](0, 1) = std::exp(h);
  const auto plus = simulate(b, scenario);
  scenario.transport_hat[1](0, 1) = std::exp(-h);
  const auto minus = simulate(b, scenario);
  double numerical = 0;
  for (std::size_t i = 0; i < 2; ++i)
    numerical += weights[i] * std::log(plus.real_consumption_hat[i] / minus.real_consumption_hat[i]) / (2 * h);
  s.check("nonlinear route finite difference", numerical - a.transport[1](0, 1), 1e-8);
}

void identities(Suite& s) {
  auto b = pair_market();
  const auto a = exposure(b, {.5, .5});
  s.check("symmetric international losses", a.transport[0](1, 0) + .15, 1e-12);
  s.check("symmetric domestic losses", a.transport[0](0, 0) + .35, 1e-12);
  s.check("all routes equal one unit of productivity", total(a.transport[0].a) + 1, 1e-12);
  s.check("no first order tariff loss globally", distance(a.gross_tariff[0].a, {0, 0, 0, 0}), 1e-12);
  const auto difference = exposure(b, {1, -1});
  s.check("common productivity cancels in difference", total(difference.productivity.a), 1e-12);
  s.check("common route effect cancels in difference", total(difference.transport[0].a), 1e-12);
  auto missing = economy();
  missing.purchases[0](0, 1) = 0;
  const auto x = exposure(missing, {1, 0});
  s.check("empty route transport", x.transport[0](0, 1), 0);
  s.check("empty route tariff", x.gross_tariff[0](0, 1), 0);
  s.require("missing region weights", rejects([&] { exposure(b, {1}); }));
  s.require("nonfinite weights", rejects([&] { exposure(b, {1, infinity}); }));
  b.purchases[0].a = {100, 0, 0, 100};
  s.require("unidentified exposures", rejects<std::runtime_error>([&] { exposure(b, {0, 0}); }));
}
} // namespace

int main() {
  Suite s;
  directions(s);
  identities(s);
  return s.done();
}
