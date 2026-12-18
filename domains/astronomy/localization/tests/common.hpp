#pragma once
#include <calx/verification/check.hpp>
#include <astronomy/localization/followup.hpp>
#include <array>
#include <random>

namespace {
using namespace astronomy::localization;
using calx::verification::Suite;
template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
[[maybe_unused]] Coverage face(Index n) { return Coverage(std::array{Cell::nested(0, n)}); }
[[maybe_unused]] std::vector<Tile> sample() {
  std::vector<Tile> t;
  for (Index n = 0; n < 12; n++) {
    const auto c = Cell::nested(0, n);
    if (n == 1) {
      for (unsigned k = 0; k < 4; ++k)
        t.push_back({c.child(k), k < 2 ? .5 / c.area() : 0., Distance(0, 1)});
    } else if (n == 2)
      t.push_back({c, .25 / c.area()});
    else
      t.push_back({c, n ? 0 : .5 / c.area(), Distance(3, .5)});
  }
  return t;
}
} // namespace
