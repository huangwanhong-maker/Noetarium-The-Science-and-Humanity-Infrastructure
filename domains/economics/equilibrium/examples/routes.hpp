#pragma once

#include <economics/equilibrium/counterfactual.hpp>

namespace routes_example {
using namespace economics::equilibrium;

// Two regions and two sectors (energy, manufactures). Monetary purchases
// are at purchaser prices, with the initial duties included.
inline Benchmark economy() {
  Benchmark b{{Matrix(2), Matrix(2)}, {Matrix(2), Matrix(2)}, {Matrix(2), Matrix(2)}, {4, 6}};
  b.purchases[0].a = {80, 25, 20, 65};
  b.purchases[1].a = {120, 30, 50, 100};
  b.tariff[0].a = {0, .04, .08, 0};
  b.tariff[1].a = {0, .10, .05, 0};
  b.inputs[0].a = {.12, .20, .08, .25};
  b.inputs[1].a = {.18, .25, .10, .15};
  return b;
}

inline Scenario disruption(const Benchmark& b) {
  auto s = unchanged(b);
  // Less productive electricity in region 0, higher costs on a damaged
  // route, a duty reduction at its destination and a smaller workforce.
  s.productivity_hat(0, 0) = .93;
  s.transport_hat[0](0, 1) = 1.2;
  s.tariff[0](0, 1) = .01;
  s.labour_hat[1] = .98;
  return s;
}
} // namespace routes_example
