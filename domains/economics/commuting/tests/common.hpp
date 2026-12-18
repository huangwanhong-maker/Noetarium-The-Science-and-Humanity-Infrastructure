#pragma once

#include <economics/commuting/equilibrium.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace economics::commuting;
using calx::verification::Suite;

template <class F> bool rejected(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}

// Two skill groups and a rectangular market. The second group never
// resides at home 1. Some employed groups do not use all workplaces.
inline City example() {
  return {{1.3, .85, 1., 1.45},
          {.17, .29, .20, .32},
          {.75, 0., 1.25},
          {{Table::from_rows({{45, 11, 9, 0}, {13, 26, 5, 17}, {4, 0, 23, 9}}), 1.1, .35, 4.0, 1.6},
           {Table::from_rows({{7, 28, 11, 21}, {0, 0, 0, 0}, {8, 23, 17, 5}}), .72, .25, 3.3, .7}}};
}

inline Scenario project(const City& b) {
  auto s = unchanged(b);
  s.productivity_hat = {1.1, .97, 1.06, .92};
  s.stock_hat = {1.2, .92, 1.01};
  s.amenity_hat = Table::from_rows({{.93, 1.1, 1.02}, {1.1, .9, .95}});
  s.commute_hat[0](0, 1) = .94;
  s.commute_hat[0](1, 0) = 1.06;
  s.commute_hat[1](2, 1) = .9;
  s.commute_hat[1](0, 2) = 1.12;
  return s;
}
} // namespace
